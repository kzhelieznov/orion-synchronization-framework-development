//------------------------------------------------------------
// Name: ScanSyncStrategy.cpp
//
// Description: ScanSyncStrategy class implementation
// Copyright (c) 2025, Leica Geosystems.  All rights reserved.
//------------------------------------------------------------

#include "Base/Logger.h"
#include "Base/Uuid.h"
#include "Cloud/Model/CloudScan.h"
#include "Cloud/Model/CloudSetup.h"
#include "Configuration/ConfigurationManager.h"
#include "Helpers/Encoding.h"
#include "Sync/ScanDownloadTask.h"
#include "Sync/ScanPointCloudType.h"
#include "Sync/ScanUploadTask.h"
#include "Sync/Strategy/ScanSyncStrategy.h"
#include "Sync/SyncSettings.h"
#include "Sync/SyncManager.h"
#include "Sync/SyncTransaction.h"
#include "Sync/TransactionObject/TransactionObject.h"
#include "Sync/TransactionObject/TransactionScan.h"
#include "Sync/TransactionObject/TransactionSetup.h"
#include "SynchronizationFramework.h"

#include <filesystem>
#include <memory>
#include <stdexcept>

namespace Hexagon::Orion::Sync
{
	struct ScanSyncStrategy::Impl
	{
		using SyncDecistionFunction = bool (Sync::SyncSettings::*)() const;
		using PointCloudGetter = const Cloud::Model::CloudScan::PointCloud & (Cloud::Model::CloudScan::*)() const;
		using SyncCloudTypePriorityTuple = std::tuple<SyncDecistionFunction, PointCloudGetter, ScanPointCloudType, int>;
		const std::vector<SyncCloudTypePriorityTuple> &GetPointCloudData()
		{
			static const std::vector<SyncCloudTypePriorityTuple>
			syncCloudTypePriority = {
				std::make_tuple(&Sync::SyncSettings::GetSyncLwpo, &Cloud::Model::CloudScan::GetLwpo,
						ScanPointCloudType::LWPO, 0),
				std::make_tuple(&Sync::SyncSettings::GetSyncHspc, &Cloud::Model::CloudScan::GetHspc,
						ScanPointCloudType::HSPC, 1000),
				std::make_tuple(&Sync::SyncSettings::GetSyncE57, &Cloud::Model::CloudScan::GetE57,
						ScanPointCloudType::E57, 2000),
				std::make_tuple(&Sync::SyncSettings::GetSyncRaw, &Cloud::Model::CloudScan::GetRaw,
						ScanPointCloudType::RAW, 3000)
			};

			return syncCloudTypePriority;
		}

		Impl(TransactionScan::Ptr transactionScan)
			: m_transactionScan(transactionScan)
		{
		}

		inline const Cloud::Model::CloudScan::PointCloud *TryGetPointCloud(const SyncSettings &settings,
										   const Cloud::Model::CloudScan &scanObject,
										   const SyncDecistionFunction &syncDecision,
										   const PointCloudGetter &getter) const
		{
			try
			{
				if (!(settings.*syncDecision)())
				{
					return nullptr;
				}

				return &(scanObject.*getter)();
			}
			catch (const std::runtime_error &)
			{
				return nullptr;
			}
		}

		inline const Cloud::Model::CloudScan::PointCloud *TryGetLocalPointCloud(
											const SyncSettings &settings,
											const TransactionScan &transactionScan,
											const SyncDecistionFunction &syncDecision,
											const PointCloudGetter &getter) const
		{
			const auto localScan = transactionScan.GetLocalObject();
			if (!localScan)
			{
				return nullptr;
			}

			return TryGetPointCloud(settings, *localScan, syncDecision, getter);
		}

		inline const Cloud::Model::CloudScan::PointCloud *TryGetCloudPointCloud(const SyncSettings &settings,
											TransactionScan &transactionScan,
											const SyncDecistionFunction &syncDecision,
											const PointCloudGetter &getter) const
		{
			const auto cloudScan = transactionScan.GetOrLoadCloudObject();
			if (!cloudScan)
			{
				return nullptr;
			}

			return TryGetPointCloud(settings, *cloudScan, syncDecision, getter);
		}

		inline bool IsLocalPointCloudRedundant(const TransactionScan &transactionScan, const Cloud::Model::CloudScan::PointCloud &localPointCloud)
		{
			auto &framework = SynchronizationFramework::GetInstance();
			const auto &configurationManager = framework.GetConfigurationManager();

			if (localPointCloud.m_files.empty())
			{
				return true;
			}
			if (localPointCloud.m_isSynchronized)
			{
				return true; // LWPO is already synchronized
			}
			for (const auto &file : localPointCloud.m_files)
			{
				const auto &filePath = file.m_localFileReference;
				const auto fullPath = filePath.is_absolute() ? filePath
															 : configurationManager.GetPersistentBinariesPathForPointCloud(
																   transactionScan.GetRelevantObject().GetScanOrSetupOwnedRemoteId(),
																   localPointCloud.m_containerType
															   ) / filePath;

				if (!std::filesystem::exists(fullPath))
				{
					return false; // If any file does not exist, it is not redundant
				}
				if (std::filesystem::file_size(fullPath) != file.m_size)
				{
					return false; // If file size does not match, it is not redundant
				}
				if (Helpers::Encoding::Md5Checksum(fullPath) != file.m_checksum)
				{
					return false; // If file checksum does not match, it is not redundant
				}
			}
			return true;
		}

		inline bool IsConsistent(const Cloud::Model::CloudScan::PointCloud &localPointCloud,
					 const Cloud::Model::CloudScan::PointCloud &cloudPointCloud)
		{
			if (localPointCloud.m_files.size() != cloudPointCloud.m_files.size())
			{
				Base::Logger::Log(Base::LogLevel::Debug,
						  "[ScanSyncStrategy] Point cloud file count mismatch: local has {}, cloud has {}",
						  localPointCloud.m_files.size(), cloudPointCloud.m_files.size());

				return false;
			}
			for (size_t i = 0; i < localPointCloud.m_files.size(); ++i)
			{
				size_t j = 0;
				for (j = 0; j < cloudPointCloud.m_files.size(); ++j)
				{
					const auto &localFile = localPointCloud.m_files[i];
					const auto &cloudFile = cloudPointCloud.m_files[j];
					if (localFile.m_referencedAsset == cloudFile.m_referencedAsset && localFile.m_localFileReference.filename() == cloudFile.m_localFileReference.filename())
					{
						if (localFile.m_size != cloudFile.m_size ||
						    localFile.m_checksum != cloudFile.m_checksum)
						{
							Base::Logger::Log(Base::LogLevel::Debug,
									  "[ScanSyncStrategy] Point cloud file mismatch for asset {} ({}): local size {}, cloud size {}; local checksum {}, cloud checksum {}",
									  localFile.m_localFileReference.filename().string(),
									  localFile.m_referencedAsset.ToString(),
									  localFile.m_size, cloudFile.m_size,
									  localFile.m_checksum, cloudFile.m_checksum);
							return false;
						}
						break;
					}
				}
				if (j == cloudPointCloud.m_files.size())
				{
					Base::Logger::Log(Base::LogLevel::Debug,
							  "[ScanSyncStrategy] No matching cloud file found for local asset {} ({})",
							  localPointCloud.m_files[i].m_localFileReference.filename().string(),
							  localPointCloud.m_files[i].m_referencedAsset.ToString());
					return false; // No matching file found
				}
			}
			return true;
		}

		inline bool IsAllLocalPointCloudsSynchronized(const SyncSettings &settings, const TransactionScan &transactionScan)
		{
			const auto localScan = transactionScan.GetLocalObject();
			if (!localScan)
			{
				return false;
			}

			bool isAllLocalPointCloudsSynchronized = true;
			bool anyPointCloudExists = false;
			for (const auto &[syncDecision, pointCloudGetter, containerType, priority] : GetPointCloudData())
			{
				const auto *localPointCloud = TryGetPointCloud(settings, *localScan, syncDecision, pointCloudGetter);
				if (!localPointCloud)
				{
					continue;
				}

				anyPointCloudExists = true;
				if (!localPointCloud->m_isSynchronized)
				{
					isAllLocalPointCloudsSynchronized = false;
					break;
				}
			}
			return isAllLocalPointCloudsSynchronized && anyPointCloudExists;
		}

		void ScheduleUploadForPointCloud(
			SyncTransaction &transaction,
			const Cloud::Model::CloudScan::PointCloud &localPointCloud,
			const Cloud::Model::CloudScan &relevantScan,
			const Cloud::Model::CloudSetup &parentSetup,
			ScanPointCloudType containerType,
			int priority
		)
		{
			auto &framework = SynchronizationFramework::GetInstance();
			const auto &configurationManager = framework.GetConfigurationManager();
			const auto storagePath = configurationManager.GetCacheStoragePath();

			Base::Logger::Log(
				Base::LogLevel::Info,
				"[ScanSyncStrategy] Creating upload task for scan {} of setup {}",
				relevantScan.GetLocalId().ToString(),
				parentSetup.GetName()
			);

			std::vector<std::filesystem::path> files;
			files.reserve(localPointCloud.m_files.size());
			std::transform(
				localPointCloud.m_files.cbegin(),
				localPointCloud.m_files.cend(),
				std::back_inserter(files),
				[&storagePath](const Cloud::Model::FileRepresentation &file) { return storagePath / file.m_localFileReference; }
			);

			auto uploadTask = ScanUploadTask::Create(
				relevantScan.GetLocalId(),
				parentSetup.GetAssetFolderId(),
				relevantScan.GetScanDataAssetId(),
				std::move(files),
				containerType,
				priority
			);

			transaction.AddUploadTask(uploadTask);
		}

		void ScheduleDownloadForPointCloud(
			SyncTransaction &transaction,
			const Cloud::Model::CloudScan::PointCloud &cloudPointCloud,
			const Cloud::Model::CloudScan &relevantScan,
			const Cloud::Model::CloudSetup &parentSetup,
			ScanPointCloudType containerType,
			int priority
		)
		{
			auto &framework = SynchronizationFramework::GetInstance();
			const auto &configurationManager = framework.GetConfigurationManager();

			Base::Logger::Log(
				Base::LogLevel::Info,
				"[ScanSyncStrategy] Creating download task for scan {} of setup {}",
				relevantScan.GetLocalId().ToString(),
				parentSetup.GetName()
			);

			std::vector<Base::Uuid> fileIds;
			fileIds.reserve(cloudPointCloud.m_files.size());
			std::transform(
				cloudPointCloud.m_files.cbegin(),
				cloudPointCloud.m_files.cend(),
				std::back_inserter(fileIds),
				[](const Cloud::Model::FileRepresentation &file) { return file.m_referencedAsset; }
			);

			const auto downloadPath =
				configurationManager.GetIncomingBinariesPathForPointCloud(relevantScan.GetScanOrSetupOwnedRemoteId(), cloudPointCloud.m_containerType) / "";
			if (!std::filesystem::exists(downloadPath))
			{
				std::filesystem::create_directories(downloadPath);
			}

			auto downloadTask = ScanDownloadTask::Create(
				relevantScan.GetLocalId(),
				parentSetup.GetAssetFolderId(),
				relevantScan.GetScanDataAssetId(),
				fileIds,
				downloadPath,
				containerType,
				priority
			);

			transaction.AddDownloadTask(downloadTask);
		}

		bool TryMarkRelevantScanAsSynchronized(
			TransactionScan &transactionScan,
			const Cloud::Model::CloudScan::PointCloud &localPointCloud,
			const Cloud::Model::CloudScan::PointCloud &cloudPointCloud
		)
		{
			if (!IsConsistent(localPointCloud, cloudPointCloud) || !IsLocalPointCloudRedundant(transactionScan, localPointCloud))
			{
				return false;
			}

			transactionScan.ChangeRelevantObject([&cloudPointCloud](Cloud::Model::CloudScan &scan)
			{
				auto updated = cloudPointCloud;
				updated.m_isSynchronized = true;
				scan.AddOrUpdatePointCloud(updated);
			}, TransactionObject::PolicySaveToCacheOnly);

			return true;
		}

		void ScheduleUploadForAllPointClouds(
			SyncTransaction &transaction,
			const Sync::SyncSettings &settings,
			TransactionScan &transactionScan,
			const Cloud::Model::CloudSetup &parentSetup,
			bool force
		)
		{
			const Cloud::Model::CloudScan &relevantScan = transactionScan.GetRelevantObject();

			for (const auto &[syncDecision, pointCloudGetter, containerType, priority] : GetPointCloudData())
			{
				const auto *localPointCloud = TryGetLocalPointCloud(settings, transactionScan, syncDecision, pointCloudGetter);
				if (!localPointCloud)
				{
					continue;
				}

				if (!force)
				{
					const auto *cloudPointCloud = TryGetCloudPointCloud(settings, transactionScan, syncDecision, pointCloudGetter);
					if (cloudPointCloud)
					{
						if (IsConsistent(*localPointCloud, *cloudPointCloud))
						{
							Base::Logger::Log(
								Base::LogLevel::Info,
								"[ScanSyncStrategy] Skipping upload task creation for scan {} of setup {}: data is consistent with cloud",
								relevantScan.GetLocalId().ToString(),
								parentSetup.GetName()
							);
							continue;
						}
					}
					else
					{
						Base::Logger::Log(
							Base::LogLevel::Info,
							"[ScanSyncStrategy] Could not retrieve cloud point cloud data for scan {} of setup {}. Proceeding with upload.",
							relevantScan.GetLocalId().ToString(),
							parentSetup.GetName()
						);
					}
				}

				ScheduleUploadForPointCloud(transaction, *localPointCloud, relevantScan, parentSetup, containerType, priority);
			}
		}

		void ScheduleDownloadForAllPointClouds(
			SyncTransaction &transaction,
			const Sync::SyncSettings &settings,
			TransactionScan &transactionScan,
			const Cloud::Model::CloudSetup &parentSetup,
			bool force
		)
		{
			const auto &relevantScan = transactionScan.GetRelevantObject();

			if (!force && IsAllLocalPointCloudsSynchronized(settings, transactionScan))
			{
				Base::Logger::Log(
					Base::LogLevel::Info,
					"[ScanSyncStrategy] Skipping download task creation for scan {} of setup {}: data is redundant",
					relevantScan.GetLocalId().ToString(),
					parentSetup.GetName()
				);
				return;
			}

			for (const auto &[syncDecision, pointCloudGetter, containerType, priority] : GetPointCloudData())
			{
				const auto *cloudPointCloud = TryGetCloudPointCloud(settings, transactionScan, syncDecision, pointCloudGetter);
				if (!cloudPointCloud)
				{
					continue;
				}

				if (!force)
				{
					const auto *localPointCloud = TryGetLocalPointCloud(settings, transactionScan, syncDecision, pointCloudGetter);
					if (localPointCloud)
					{
						if (TryMarkRelevantScanAsSynchronized(transactionScan, *localPointCloud, *cloudPointCloud))
						{
							Base::Logger::Log(
								Base::LogLevel::Info,
								"[ScanSyncStrategy] Skipping download task creation for scan {} of setup {}: data is redundant",
								relevantScan.GetLocalId().ToString(),
								parentSetup.GetName()
							);
							continue;
						}
					}
					else
					{
						Base::Logger::Log(
							Base::LogLevel::Info,
							"[ScanSyncStrategy] Could not retrieve point cloud data for scan {} of setup {}. Proceeding with download.",
							relevantScan.GetLocalId().ToString(),
							parentSetup.GetName()
						);
					}
				}

				ScheduleDownloadForPointCloud(transaction, *cloudPointCloud, relevantScan, parentSetup, containerType, priority);
			}
		}

		void ScheduleSyncOfAllPointClouds(
			SyncTransaction &transaction, const Sync::SyncSettings &settings, TransactionScan &transactionScan, const Cloud::Model::CloudSetup &parentSetup
		)
		{
			const auto &relevantScan = transactionScan.GetRelevantObject();

			if (IsAllLocalPointCloudsSynchronized(settings, transactionScan))
			{
				return;
			}

			for (const auto &[syncDecision, pointCloudGetter, containerType, priority] : GetPointCloudData())
			{
				const auto *localPointCloud = TryGetLocalPointCloud(settings, transactionScan, syncDecision, pointCloudGetter);
				const auto *cloudPointCloud = TryGetCloudPointCloud(settings, transactionScan, syncDecision, pointCloudGetter);

				if (!localPointCloud || !cloudPointCloud)
				{
					continue;
				}

				if (localPointCloud->m_isSynchronized)
				{
					continue;
				}

				if (cloudPointCloud->m_isFinalized) // Schedule download
				{
					if (!TryMarkRelevantScanAsSynchronized(transactionScan, *localPointCloud, *cloudPointCloud))
					{
						ScheduleDownloadForPointCloud(transaction, *cloudPointCloud, relevantScan, parentSetup, containerType, priority);
					}
				}
				else // Schedule upload
				{
					ScheduleUploadForPointCloud(transaction, *localPointCloud, relevantScan, parentSetup, containerType, priority);
				}
			}
		}

		void ScheduleSyncForScan(
			SyncTransaction &transaction, const Sync::SyncSettings &settings, TransactionScan &transactionScan, const TransactionSetup &parentTransactionSetup
		)
		{
			auto &framework = SynchronizationFramework::GetInstance();
			const auto &syncManager = framework.GetSyncManager();

			if (syncManager.HasTaskInQueue(transactionScan.GetRelevantObject().GetLocalId()))
			{
				Base::Logger::Log(
					Base::LogLevel::Info,
					"[ScanSyncStrategy] Scan[{}] has pending tasks and will be skipped",
					transactionScan.GetRelevantObject().GetLocalId().ToString()
				);
				return;
			}

			const auto &parentSetup = parentTransactionSetup.GetRelevantObject();

			if (transactionScan.IsLocalObjectNotSet())
			{
				ScheduleDownloadForAllPointClouds(transaction, settings, transactionScan, parentSetup, false);
			}
			else if (transactionScan.IsCloudObjectNotSet())
			{
				ScheduleUploadForAllPointClouds(transaction, settings, transactionScan, parentSetup, true);
			}
			else
			{
				ScheduleSyncOfAllPointClouds(transaction, settings, transactionScan, parentSetup);
			}
		}

		void RestoreLocalSynchronizationFlagForPointClouds(const SyncSettings &settings, TransactionScan &transactionScan)
		{
			const auto localObject = transactionScan.GetLocalObject();
			if (!localObject)
			{
				return;
			}

			for (const auto &[syncDecision, pointCloudGetter, containerType, priority] : GetPointCloudData())
			{
				const auto *localPointCloud = TryGetPointCloud(settings, *localObject, syncDecision, pointCloudGetter);
				const auto *relevantPointCloud = TryGetPointCloud(settings, transactionScan.GetRelevantObject(), syncDecision, pointCloudGetter);

				if (!localPointCloud || !relevantPointCloud)
				{
					continue;
				}

				const bool isSynchronized = localPointCloud->m_isSynchronized;

				if (relevantPointCloud->m_isSynchronized != isSynchronized)
				{
					transactionScan.ChangeRelevantObject([isSynchronized, relevantPointCloud](Cloud::Model::CloudScan &relevantScan){
						auto newRelevantPointCloud = *relevantPointCloud;
						newRelevantPointCloud.m_isSynchronized = isSynchronized;
						relevantScan.AddOrUpdatePointCloud(newRelevantPointCloud);
					}, TransactionObject::PolicySaveToCacheOnly);
				}
			}
		}

		void Sync(SyncTransaction &transaction, const SyncSettings &settings)
		{
			auto parentTransactionSetup = std::dynamic_pointer_cast<TransactionSetup>(m_transactionScan->GetParent());
			if (!parentTransactionSetup)
			{
				throw std::runtime_error("[ScanSyncStrategy] Bad parent transaction setup");
			}

			RestoreLocalSynchronizationFlagForPointClouds(settings, *m_transactionScan);

			if (m_transactionScan->GetTransactionAction() == TransactionObjectAction::Remove)
			{
				parentTransactionSetup->SetTransactionAction(TransactionObjectAction::Save);
			}
			else
			{
				ScheduleSyncForScan(transaction, settings, *m_transactionScan, *parentTransactionSetup);
			}
		}

	private:
		TransactionScan::Ptr m_transactionScan;
	};

	ScanSyncStrategy::ScanSyncStrategy(TransactionScan::Ptr transactionScan)
		: m_pImpl(std::make_unique<Impl>(transactionScan))
	{
	}

	ScanSyncStrategy::~ScanSyncStrategy() = default;

	ScanSyncStrategy::Ptr ScanSyncStrategy::Create(TransactionScan::Ptr transactionScan)
	{
		return Ptr(new ScanSyncStrategy(transactionScan));
	}

	void ScanSyncStrategy::Sync(SyncTransaction &transaction, const SyncSettings &settings)
	{
		m_pImpl->Sync(transaction, settings);
	}
}
