//------------------------------------------------------------
// Name: SetupSyncStrategy.cpp
//
// Description: SetupSyncStrategy class implementation
// Copyright (c) 2025, Leica Geosystems.  All rights reserved.
//------------------------------------------------------------

#include "Base/Logger.h"
#include "Base/Uuid.h"
#include "Cloud/Model/CloudJob.h"
#include "Cloud/Model/CloudSetup.h"
#include "Configuration/ConfigurationManager.h"
#include "Sync/Strategy/ScanSyncStrategy.h"
#include "Sync/Strategy/SetupSyncStrategy.h"
#include "Sync/Strategy/SyncStrategy.h"
#include "Sync/Strategy/TargetSyncStrategy.h"
#include "Sync/SyncTransaction.h"
#include "Sync/SyncManager.h"
#include "Sync/ThumbnailDownloadTask.h"
#include "Sync/ThumbnailUploadTask.h"
#include "Sync/TransactionObject/TransactionJob.h"
#include "Sync/TransactionObject/TransactionObject.h"
#include "Sync/TransactionObject/TransactionSetup.h"
#include "Sync/TransactionObject/TransactionScan.h"
#include "SynchronizationFramework.h"

#include <memory>
#include <stdexcept>

namespace Hexagon::Orion::Sync
{
	namespace
	{
		constexpr unsigned kTimestampComparisonPrecision = 5;
	}
	struct SetupSyncStrategy::Impl
	{
		Impl(TransactionSetup::Ptr transactionSetup)
			: m_transactionSetup(transactionSetup)
		{
		}

		const TransactionJob::Ptr GetParentTransactionJob() const
		{
			TransactionJob::Ptr parentTransactionJob = nullptr;

			if (const auto transactionJob = std::dynamic_pointer_cast<TransactionJob>(m_transactionSetup->GetParent()))
			{
				parentTransactionJob = transactionJob;
			}
			else if (m_transactionSetup->GetParent())
			{
				if (const auto transactionJob = std::dynamic_pointer_cast<TransactionJob>(m_transactionSetup->GetParent()->GetParent()))
				{
					parentTransactionJob = transactionJob;
				}
			}

			if (!parentTransactionJob)
			{
				throw std::runtime_error("[SetupSyncStrategy] Can not get parent transaction job");
			}

			return parentTransactionJob;
		}

		void ScheduleThumbnailUpload(SyncTransaction &transaction, const Sync::SyncSettings &settings, const Cloud::Model::CloudSetup &cloudSetup, const Cloud::Model::CloudJob &parentJob)
		{
			auto &framework = SynchronizationFramework::GetInstance();
			auto &configurationManager = framework.GetConfigurationManager();
			// FIXME: Add helper for getting path for specific job with remote ID
			auto thumbnailPath = configurationManager.GetCacheStoragePath();
			try
			{
				const auto &thumbnailProperties = cloudSetup.GetThumbnailProperties();
				if (thumbnailProperties.m_name.empty())
				{
					return;
				}
				thumbnailPath /= std::filesystem::path(parentJob.GetRemoteId(cloudSetup.GetOwner())) / cloudSetup.GetOwnedRemoteId().ToString() / thumbnailProperties.m_name;
				auto uploadTask = ThumbnailUploadTask::Create(
									      cloudSetup.GetLocalId(),
									      cloudSetup.GetAssetFolderId(),
								      parentJob.GetRemoteId(cloudSetup.GetOwner()),
									      thumbnailPath, -10000);
				transaction.AddUploadTask(uploadTask);
			}
			catch (const std::exception &e)
			{
				Base::Logger::Log(Base::LogLevel::Error, "[SetupSyncStrategy] Failed to get thumbnail properties for setup {}: {}", cloudSetup.GetName(), e.what());
			}
		}

		void ScheduleThumbnailDownload(SyncTransaction &transaction, const Sync::SyncSettings &settings, const Cloud::Model::CloudSetup &cloudSetup, const Cloud::Model::CloudJob &parentJob)
		{
			auto &framework = SynchronizationFramework::GetInstance();
			auto &configurationManager = framework.GetConfigurationManager();
			// FIXME: Add helper for getting path for specific job with remote ID
			auto thumbnailPath = configurationManager.GetCacheStoragePath();
			try
			{
				const auto &thumbnailProperties = cloudSetup.GetThumbnailProperties();
				if (thumbnailProperties.m_name.empty() || thumbnailProperties.m_id.IsNull())
				{
					return;
				}
				thumbnailPath /= std::filesystem::path(parentJob.GetRemoteId(cloudSetup.GetOwner()).ToString()) / cloudSetup.GetOwnedRemoteId().ToString() / ""; // / thumbnailProperties.m_name;
				auto downloadTask = ThumbnailDownloadTask::Create(
										  cloudSetup.GetId(),
										  cloudSetup.GetAssetFolderId(),
										  thumbnailProperties.m_id,
										  parentJob.GetRemoteId(cloudSetup.GetOwner()),
										  thumbnailPath, -10000);
				transaction.AddDownloadTask(downloadTask);

			}
			catch (const std::exception &e)
			{
				Base::Logger::Log(Base::LogLevel::Error, "[SetupSyncStrategy] Failed to get thumbnail properties for setup {}: {}", cloudSetup.GetName(), e.what());
			}
		}

		void SyncThumbnail(SyncTransaction &transaction,
				   const SyncSettings &settings,
				   const Cloud::Model::CloudSetup &cloudSetup,
				   const Cloud::Model::CloudSetup &localSetup,
				   const Cloud::Model::CloudJob &parentJob)
		{
			auto cloudSetupThumbnailProperties = cloudSetup.GetThumbnailProperties();
			auto localSetupThumbnailProperties = localSetup.GetThumbnailProperties();
			if (cloudSetupThumbnailProperties.m_lastModificationTime > localSetupThumbnailProperties.m_lastModificationTime)
			{
				ScheduleThumbnailDownload(transaction, settings, cloudSetup, parentJob);

			}
			else if (cloudSetupThumbnailProperties.m_lastModificationTime < localSetupThumbnailProperties.m_lastModificationTime)
			{
				ScheduleThumbnailUpload(transaction, settings, localSetup, parentJob);
			}
		}

		void ScheduleSyncForSetup(
			SyncTransaction &transaction, const SyncSettings &settings, TransactionSetup &transactionSetup, const TransactionJob &parentTransactionJob
		)
		{
			auto &framework = SynchronizationFramework::GetInstance();
			const auto &syncManager = framework.GetSyncManager();

			const auto &parentJob = parentTransactionJob.GetRelevantObject();

			if (syncManager.HasTaskInQueue(transactionSetup.GetRelevantObject().GetLocalId()))
			{
				Base::Logger::Log(
					Base::LogLevel::Info,
					"[SetupSyncStrategy] Setup[{}] has pending tasks and will be skipped",
					transactionSetup.GetRelevantObject().GetLocalId().ToString()
				);
				return;
			}

			if (transactionSetup.IsLocalObjectNotSet())
			{
				ScheduleThumbnailDownload(transaction, settings, transactionSetup.GetRelevantObject(), parentJob);
			}
			else if (transactionSetup.IsCloudObjectNotSet())
			{
				ScheduleThumbnailUpload(transaction, settings, transactionSetup.GetRelevantObject(), parentJob);
			}
			else
			{
				using enum TransactionObjectFreshness;
				switch (transactionSetup.GetFreshness())
				{
				case CloudNewer:
				case LocalNewer:
				{
					const auto cloudObject = transactionSetup.GetOrLoadCloudObject();
					const auto localObject = transactionSetup.GetLocalObject();
					if (cloudObject && localObject)
					{
						SyncThumbnail(transaction, settings, *cloudObject, *localObject, parentJob);
					}
					break;
				}
				case Equal:
				{
					break;
				}
				}
			}
		}

		void Sync(SyncTransaction &transaction, const SyncSettings &settings)
		{
			const auto parentTransactionJob = GetParentTransactionJob();

			if (m_transactionSetup->GetTransactionAction() == TransactionObjectAction::Remove)
			{
				if (const auto transactionParent = m_transactionSetup->GetParent())
				{
					transactionParent->SetTransactionAction(TransactionObjectAction::Save);
				}

				for (const auto &transactionChild : m_transactionSetup->GetChildren())
				{
					transactionChild->SetTransactionAction(TransactionObjectAction::Remove);
				}
			}
			else
			{
				ScheduleSyncForSetup(transaction, settings, *m_transactionSetup, *parentTransactionJob);
			}
			

			for (const auto &transactionChild : m_transactionSetup->GetChildren())
			{
				if (const auto transactionScan = std::dynamic_pointer_cast<TransactionScan>(transactionChild))
				{
					transaction.AddSyncStrategy(ScanSyncStrategy::Create(transactionScan));
				}
			}
		}

	private:
		TransactionSetup::Ptr m_transactionSetup;
	};

	SetupSyncStrategy::SetupSyncStrategy(
		TransactionSetup::Ptr transactionSetup
	)
		: m_pImpl(std::make_unique<Impl>(transactionSetup))
	{
	}

	SetupSyncStrategy::~SetupSyncStrategy() = default;

	SetupSyncStrategy::Ptr SetupSyncStrategy::Create(
		TransactionSetup::Ptr transactionSetup
	)
	{
		return Ptr(new SetupSyncStrategy(transactionSetup));
	}

	void SetupSyncStrategy::Sync(SyncTransaction &transaction, const SyncSettings &settings)
	{
		m_pImpl->Sync(transaction, settings);
	}
}

