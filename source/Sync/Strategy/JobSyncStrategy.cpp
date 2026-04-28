//------------------------------------------------------------
// Name: JobSyncStrategy.cpp
//
// Description: JobSyncStrategy class implementation
// Copyright (c) 2025, Leica Geosystems.  All rights reserved.
//------------------------------------------------------------

#include "Sync/Strategy/JobSyncStrategy.h"

#include "Base/Uuid.h"

#include "Cloud/Model/CloudJob.h"
#include "Configuration/ConfigurationManager.h"

#include "Sync/Strategy/BundleSyncStrategy.h"
#include "Sync/Strategy/SetupSyncStrategy.h"
#include "Sync/Strategy/TargetSyncStrategy.h"
#include "Sync/Strategy/SyncStrategy.h"
#include "Sync/SyncTransaction.h"
#include "Sync/ThumbnailDownloadTask.h"
#include "Sync/ThumbnailUploadTask.h"
#include "Sync/SyncManager.h"

#include "Sync/TransactionObject/TransactionJob.h"
#include "Sync/TransactionObject/TransactionObject.h"
#include "Sync/TransactionObject/TransactionSetup.h"
#include "Sync/TransactionObject/TransactionBundle.h"

#include "SynchronizationFramework.h"

#include <memory>
#include <unordered_set>

namespace Hexagon::Orion::Sync
{
	struct JobSyncStrategy::Impl
	{
		Impl(TransactionJob::Ptr transactionJob)
			: m_transactionJob(transactionJob)
		{
		}

		void ScheduleThumbnailUpload(
			SyncTransaction &transaction, const Sync::SyncSettings &settings, const Cloud::Model::CloudJob &cloudJob, const Base::Uuid &remoteJobId
		)
		{
			auto &framework = SynchronizationFramework::GetInstance();
			auto &configurationManager = framework.GetConfigurationManager();
			// FIXME: Add helper for getting path for specific job with remote ID
			auto thumbnailPath = configurationManager.GetCacheStoragePath();
			try
			{
				const auto &thumbnailProperties = cloudJob.GetThumbnail(remoteJobId);
				if (thumbnailProperties.m_name.empty())
				{
					return;
				}
				thumbnailPath /= std::filesystem::path(remoteJobId.ToString()) / thumbnailProperties.m_name;
				auto uploadTask = ThumbnailUploadTask::Create(cloudJob.GetLocalId(), cloudJob.GetAssetsFolderId(remoteJobId), remoteJobId, thumbnailPath, -10000);
				transaction.AddUploadTask(uploadTask);
			}
			catch (const std::exception &e)
			{
				Base::Logger::Log(Base::LogLevel::Error, "[JobSyncStrategy] Failed to get thumbnail properties for job {}: {}", cloudJob.GetName(), e.what());
			}
		}

		void ScheduleThumbnailDownload(
			SyncTransaction &transaction, const Sync::SyncSettings &settings, const Cloud::Model::CloudJob &cloudJob, const Base::Uuid &remoteJobId
		)
		{
			auto &framework = SynchronizationFramework::GetInstance();
			auto &configurationManager = framework.GetConfigurationManager();
			// FIXME: Add helper for getting path for specific job with remote ID
			auto thumbnailPath = configurationManager.GetCacheStoragePath();
			try
			{
				const auto &thumbnailProperties = cloudJob.GetThumbnail(remoteJobId);
				if (thumbnailProperties.m_name.empty() || thumbnailProperties.m_id.IsNull())
				{
					return;
				}
				thumbnailPath /= std::filesystem::path(remoteJobId.ToString()) / ""; // / thumbnailProperties.m_name;
				auto downloadTask = ThumbnailDownloadTask::Create(
					cloudJob.GetId(),
					cloudJob.GetAssetsFolderId(remoteJobId),
					thumbnailProperties.m_id,
					remoteJobId,
					thumbnailPath,
					-10000
				);
				transaction.AddDownloadTask(downloadTask);
			}
			catch (const std::exception &e)
			{
				Base::Logger::Log(Base::LogLevel::Error, "[JobSyncStrategy] Failed to get thumbnail properties for job {}: {}", cloudJob.GetName(), e.what());
			}
		}

		void SyncThumbnail(
			SyncTransaction &transaction, const SyncSettings &settings, const Cloud::Model::CloudJob &cloudJob, const Cloud::Model::CloudJob &localJob
		)
		{
			const auto &remoteJobIds = cloudJob.GetRemoteJobIds();
			if (remoteJobIds.size() != localJob.GetRemoteJobIds().size())
			{
				Base::Logger::Log(
					Base::LogLevel::Error,
					"[JobSyncStrategy] Remote job IDs count mismatch, cloud: {}, local: {}. Not everything will be synchronized.",
					remoteJobIds.size(),
					localJob.GetRemoteJobIds().size()
				);
			}

			for (const auto &jobId : remoteJobIds)
			{
				try
				{
					auto cloudJobThumbnailProperties = cloudJob.GetThumbnail(jobId);
					auto localJobThumbnailProperties = localJob.GetThumbnail(jobId);
					if (cloudJobThumbnailProperties.m_lastModificationTime > localJobThumbnailProperties.m_lastModificationTime)
					{
						ScheduleThumbnailDownload(transaction, settings, cloudJob, jobId);
					}
					else if (cloudJobThumbnailProperties.m_lastModificationTime < localJobThumbnailProperties.m_lastModificationTime)
					{
						ScheduleThumbnailUpload(transaction, settings, localJob, jobId);
					}
				}
				catch (const std::exception &e)
				{
					Base::Logger::Log(Base::LogLevel::Error, "[JobSyncStrategy] Failed to synchronize thumbnail for job {}: {}", jobId.ToString(), e.what());
				}
			}
		}

		void ScheduleSyncForJob(SyncTransaction &transaction, const SyncSettings &settings, TransactionJob &transactionJob)
		{
			auto &framework = SynchronizationFramework::GetInstance();
			const auto &syncManager = framework.GetSyncManager();

			if (syncManager.HasTaskInQueue(transactionJob.GetRelevantObject().GetLocalId()))
			{
				Base::Logger::Log(
					Base::LogLevel::Info,
					"[JobSyncStrategy] Job[{}] has pending tasks and will be skipped",
					transactionJob.GetRelevantObject().GetLocalId().ToString()
				);
				return;
			}

			if (transactionJob.IsLocalObjectNotSet())
			{
				const auto &remoteJobIds = transactionJob.GetRelevantObject().GetRemoteJobIds();
				for (const auto &remoteJobId : remoteJobIds)
				{
					ScheduleThumbnailDownload(transaction, settings, transactionJob.GetRelevantObject(), remoteJobId);
				}
			}
			else if (transactionJob.IsCloudObjectNotSet())
			{
				const auto &remoteJobIds = transactionJob.GetRelevantObject().GetRemoteJobIds();
				for (const auto &remoteJobId : remoteJobIds)
				{
					ScheduleThumbnailUpload(transaction, settings, transactionJob.GetRelevantObject(), remoteJobId);
				}
			}
			else
			{
				using enum TransactionObjectFreshness;
				switch (transactionJob.GetFreshness())
				{
				case CloudNewer:
				case LocalNewer:
				{
					const auto cloudObject = transactionJob.GetOrLoadCloudObject();
					const auto localObject = transactionJob.GetLocalObject();
					if (cloudObject && localObject)
					{
						SyncThumbnail(transaction, settings, *cloudObject, *localObject);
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

		std::optional<std::vector<Cloud::Model::ControlPointData>> MergeControlPoints()
		{
			Cloud::Model::CloudJob::CPtr jobOld = nullptr;

			if (m_transactionJob->GetFreshness() == TransactionObjectFreshness::CloudNewer)
			{
				jobOld = m_transactionJob->GetLocalObject();
			}
			else if (m_transactionJob->GetFreshness() == TransactionObjectFreshness::LocalNewer)
			{
				jobOld = m_transactionJob->GetOrLoadCloudObject();
			}

			bool isUpdatedControlPoints = false;

			const auto& relevantJob = m_transactionJob->GetRelevantObject();
			auto controlPoints = relevantJob.GetControlPoints();

			if (jobOld)
			{
				std::unordered_set<Base::Uuid> existingControlPointIds;
				for (const auto& controlPoint : controlPoints)
				{
					existingControlPointIds.insert(controlPoint.m_id);
				}

				const size_t oldControlPointsSize = controlPoints.size();

				const auto& oldControlPoints = jobOld->GetControlPoints();
				for (const auto& oldControlPoint : oldControlPoints)
				{
					if (!existingControlPointIds.contains(oldControlPoint.m_id))
					{
						controlPoints.push_back(oldControlPoint);
					}
				}

				const size_t newControlPointsSize = controlPoints.size();
				isUpdatedControlPoints |= newControlPointsSize != oldControlPointsSize;
			}

			const std::unordered_set<Base::Uuid>& deferredRemove = relevantJob.GetControlPointDeferredRemove();
			if (!deferredRemove.empty())
			{
				controlPoints.erase(
					std::remove_if(controlPoints.begin(), controlPoints.end(),
						[&deferredRemove](const auto &controlPoint) {
							return deferredRemove.contains(controlPoint.m_id);
						}),
					controlPoints.end()
				);

				isUpdatedControlPoints = true;
			}

			return isUpdatedControlPoints
				? std::make_optional(controlPoints)
				: std::nullopt;
		}

		void Sync(SyncTransaction &transaction, const SyncSettings &settings)
		{
			Base::Logger::Log(Base::LogLevel::Debug, "[JobSyncStrategy] Starting job synchronization: {}", m_transactionJob->GetRelevantObject().GetId().ToString());

			using enum TransactionObjectFreshness;
			TransactionObjectFreshness freshness = m_transactionJob->GetFreshness();

			bool isWantSyncTargets = false;

			if (freshness != Equal)
			{
				auto newControlPoints = MergeControlPoints();
				if (newControlPoints)
				{
					m_transactionJob->ChangeRelevantObject(
					[newControlPoints = std::move(*newControlPoints)](Cloud::Model::CloudJob &relevantJob) mutable
					{
						relevantJob.SetControlPointsRaw(std::move(newControlPoints));
						relevantJob.ClearControlPointDeferredRemovals();
					});

					isWantSyncTargets = true;
				}
			}

			ScheduleSyncForJob(transaction, settings, *m_transactionJob);

			for (const auto &transactionChild : m_transactionJob->GetChildren())
			{
				if (const auto transactionSetup = std::dynamic_pointer_cast<TransactionSetup>(transactionChild))
				{
					transaction.AddSyncStrategy(SetupSyncStrategy::Create(transactionSetup));

					if (isWantSyncTargets || transactionSetup->GetFreshness() != Equal)
					{
						transaction.AddSyncStrategy(TargetSyncStrategy::Create(transactionSetup));
					}
				}
				else if (const auto transactionBundle = std::dynamic_pointer_cast<TransactionBundle>(transactionChild))
				{
					transaction.AddSyncStrategy(BundleSyncStrategy::Create(transactionBundle));
				}
			}
		}

	private:
		TransactionJob::Ptr m_transactionJob;
	};

	JobSyncStrategy::JobSyncStrategy(TransactionJob::Ptr transactionJob)
		: m_pImpl(std::make_unique<Impl>(transactionJob))
	{
	}

	JobSyncStrategy::~JobSyncStrategy() = default;

	JobSyncStrategy::Ptr JobSyncStrategy::Create(TransactionJob::Ptr transactionJob)
	{
		return Ptr(new JobSyncStrategy(transactionJob));
	}

	void JobSyncStrategy::Sync(SyncTransaction &transaction, const SyncSettings &settings)
	{
		m_pImpl->Sync(transaction, settings);
	}
} // namespace Hexagon::Orion::Sync
