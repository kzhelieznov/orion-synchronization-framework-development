//------------------------------------------------------------
// Name: ScanUploadTask.cpp
//
// Description: Implementation for ScanUploadTask class
// Copyright (c) 2025, Leica Geosystems.  All rights reserved.
//------------------------------------------------------------

#include "Base/Logger.h"
#include "Cloud/Model/CacheLockGuard.h"
#include "Cloud/Model/CacheManager.h"
#include "Cloud/Model/CloudScan.h"
#include "Cloud/UploadDelegate.h"
#include "Cloud/UploadMultipleArtifactsStrategy.h"
#include "Configuration/ConfigurationManager.h"
#include "Event/EventHandler.h"
#include "Helpers/Encoding.h"
#include "Sync/ScanPointCloudType.h"
#include "Sync/ScanUploadTask.h"
#include "Sync/SyncCloudTransaction.h"
#include "Sync/SyncManager.h"
#include "SynchronizationFramework.h"
#include <condition_variable>
#include <mutex>
#include <thread>

namespace Hexagon::Orion::Sync
{
	// Definition of the private implementation struct

	class CloudTransactionException : public std::runtime_error
	{
	public:
		CloudTransactionException(const std::string &message)
			: std::runtime_error(message)
		{
		}
	};

	struct ScanUploadTask::Impl
	{
		Impl(ScanUploadTask &owner,
		     const Base::Uuid &assetFolderId,
		     const Base::Uuid &assetId,
		     const std::vector<std::filesystem::path> &&files,
		     ScanPointCloudType pointCloudType)
			: m_owner(owner)
			, m_assetFolderId(assetFolderId)
			, m_assetId(assetId)
			, m_pointCloudType(pointCloudType)
			, m_files(std::move(files))
		{
		}

		~Impl()
		{
			m_binder.reset();
		}

		void OnUploadStarted()
		{
			Base::Logger::Log(Base::LogLevel::Info, "[ScanUploadTask] Upload of {} started", m_assetId.ToString());
		}

		void OnUploadError(std::string message)
		{
			std::lock_guard lock(m_taskMutex);
			m_hasError = true;
			m_completionCv.notify_all();
		}

		using PointCloudGetter = const Cloud::Model::CloudScan::PointCloud & (Cloud::Model::CloudScan::*)() const;
		inline PointCloudGetter GetPointCloudData()
		{
			static const std::unordered_map<ScanPointCloudType, PointCloudGetter>
			pointCloudGetter = { 	{ScanPointCloudType::LWPO, &Cloud::Model::CloudScan::GetLwpo},
						{ScanPointCloudType::HSPC, &Cloud::Model::CloudScan::GetHspc},
						{ScanPointCloudType::E57, &Cloud::Model::CloudScan::GetE57},
						{ScanPointCloudType::RAW, &Cloud::Model::CloudScan::GetRaw}
			};

			auto it = pointCloudGetter.find(m_pointCloudType);
			if (it != pointCloudGetter.end())
			{
				return it->second;
			}

			return nullptr;
		}

		void OnUploadComplete(std::vector<Cloud::UploadDelegate::UploadedFileData> &&uploadedFiles)
		{
			auto &framework = SynchronizationFramework::GetInstance();
			auto &graphQLManager = framework.GetGraphQLManager();
			auto &cloudCache = framework.GetCacheManager();
			if (uploadedFiles.empty())
			{
				Base::Logger::Log(Base::LogLevel::Warning, "[ScanUploadTask] Upload completed but no files were uploaded!");
				return;
			}
			Base::Logger::Log(Base::LogLevel::Info, "[ScanUploadTask] Upload of {} completed", m_assetId.ToString());

			auto retries = 3;
			while (retries-- > 0)
			{
				try
				{
					Cloud::Model::CacheLockGuard cacheLockGuard;
					auto cloudTransaction = SyncCloudTransaction::Create();

					if (auto scan = cloudCache.LookUp(m_owner.GetRelatedObjectId()))
					{
						try
						{
							cloudTransaction->AddObjectsToCloudTransaction(scan);
						}
						catch (const std::exception &e)
						{
							throw CloudTransactionException(e.what());
						}
						auto &scanObject = static_cast<Cloud::Model::CloudScan &>(*scan);
						auto &configManager = framework.GetConfigurationManager();
						const auto cachePath = configManager.GetCacheStoragePath();

						Base::Logger::Log(Base::LogLevel::Info, "[ScanUploadTask] Marking scan {} redundant {}",
								  scanObject.GetId().ToString(), m_assetId.ToString());

						auto pointCloudGetter = GetPointCloudData();
						auto pointCloud = (scanObject.*pointCloudGetter)();
						pointCloud.m_files.clear();
						pointCloud.m_files.reserve(uploadedFiles.size());
						bool hasVisiblePointClouds = false;
						for (const auto &[name, assetId, groupedAssetId] : uploadedFiles)
						{
							const std::filesystem::path relative_path = std::filesystem::relative(name, cachePath);
							Cloud::Model::FileRepresentation singleFile
							{
								.m_size = std::filesystem::file_size(name),
								.m_referencedAsset = assetId,
								.m_localFileReference = relative_path,
								.m_checksum = m_fileChecksums[std::filesystem::path(name).filename().string()],
								.m_visible = m_pointCloudType == ScanPointCloudType::HSPC
							};
							hasVisiblePointClouds = hasVisiblePointClouds || singleFile.m_visible;
							pointCloud.m_files.emplace_back(singleFile);
						}
						pointCloud.m_isSynchronized = true;
						pointCloud.m_isFinalized = true;
						scanObject.SetVisible(hasVisiblePointClouds);
						scanObject.AddOrUpdatePointCloud(pointCloud);

						if (scanObject.Store() && scanObject.Store()) // wprkaround for setting visibility flag
						{
							cloudTransaction->Commit();
							cloudCache.Store(scan);
							cacheLockGuard.Unlock(true);
						}
						else
						{
							cloudTransaction->Rollback();
							Base::Logger::Log(Base::LogLevel::Warning, "[ScanUploadTask] Update of scan {} and asset ID: {} failed!",
									  scanObject.GetId().ToString(), m_assetId.ToString());
							continue;
						}
						break;
					}
					else
					{
						Base::Logger::Log(Base::LogLevel::Warning, "[ScanUploadTask] Related object not found in local data base!");
					}
				}
				catch (const CloudTransactionException &e)
				{
					Base::Logger::Log(Base::LogLevel::Warning, "[ScanUploadTask] Cloud transaction failed: {}, retrying", e.what());
					// FIXME: Update this logic
					std::this_thread::sleep_for(std::chrono::seconds(60));
				}
			}
			std::lock_guard lock(m_taskMutex);
			m_complete = true;
			m_completionCv.notify_all();
		}

		std::pair<Cloud::UploadMultipleArtifactsStrategy::DataType, Cloud::UploadMultipleArtifactsStrategy::ArtifactType>
		GetArtifactDetails(Sync::ScanPointCloudType pointCloudType)
		{
			const static std::unordered_map<ScanPointCloudType,
			std::pair<Cloud::UploadMultipleArtifactsStrategy::DataType,
			Cloud::UploadMultipleArtifactsStrategy::ArtifactType>> artifactDetails = {
				{ScanPointCloudType::LWPO,
					{Cloud::UploadMultipleArtifactsStrategy::DataType::SubSampledPointCloud,
						Cloud::UploadMultipleArtifactsStrategy::ArtifactType::LWPO}},
				{ScanPointCloudType::HSPC,
					{Cloud::UploadMultipleArtifactsStrategy::DataType::SubSampledPointCloud,
						Cloud::UploadMultipleArtifactsStrategy::ArtifactType::HSPC}},
				{ScanPointCloudType::E57,
				 {Cloud::UploadMultipleArtifactsStrategy::DataType::PointCloud,
					 Cloud::UploadMultipleArtifactsStrategy::ArtifactType::E57}},
				{ScanPointCloudType::RAW,
				 {Cloud::UploadMultipleArtifactsStrategy::DataType::PointCloud,
					 Cloud::UploadMultipleArtifactsStrategy::ArtifactType::Raw}}
			};

			const auto it = artifactDetails.find(pointCloudType);
			if (it != artifactDetails.cend())
			{
				return it->second;
			}
			throw std::runtime_error("Unsupported point cloud type for upload");
		}

		void Execute()
		{
			auto &framework = SynchronizationFramework::GetInstance();
			auto &graphQLManager = framework.GetGraphQLManager();

			// FIXME: Use different strategy depending on point cloud type
			auto [dataType, artifactType] = GetArtifactDetails(m_pointCloudType);
			m_uploadDelegate = graphQLManager.Upload(Cloud::UploadMultipleArtifactsStrategy::Create(dataType, artifactType),
								 m_assetFolderId,
								 m_files,
								 m_assetId);

			m_binder = std::make_unique<Event::Binder>();
			m_binder->Bind(m_uploadDelegate->UploadStarted, &Impl::OnUploadStarted, this);
			m_binder->Bind(m_uploadDelegate->UploadError, &Impl::OnUploadError, this);
			m_binder->Bind(m_uploadDelegate->UploadCompleted, &Impl::OnUploadComplete, this);

			try
			{
				m_uploadDelegate->Start();
				// TODO: Make sure it will complete before "Upload Completed" event and make it cancelable
				for (const auto &file : m_files)
				{
					auto checksum = Helpers::Encoding::Md5Checksum(file);
					m_fileChecksums[file.filename().string()] = checksum;
				}
			}
			catch (const std::exception &e)
			{
				Base::Logger::Log(Base::LogLevel::Warning, "[ScanUploadTask] Upload failed with exception: {}", e.what());
				m_hasError = true;
			}
			{
				std::unique_lock lock(m_taskMutex);
				while (!(m_complete || m_hasError || m_owner.IsCanceled()))
				{
					m_completionCv.wait_for(lock, std::chrono::seconds(1));
				}
			}
			if (m_complete)
			{
				auto &syncManager = framework.GetSyncManager();
				syncManager.NewData.NotifyHandlers();
			}
			m_binder.reset();
		}

		void Cancel()
		{
			if (m_uploadDelegate)
			{
				m_uploadDelegate->Cancel();
			}
			std::lock_guard lock(m_taskMutex);
			m_completionCv.notify_all();
		}

		void Pause()
		{
			// TODO: Pause/resume is not supported by the BridgeSDK
		}

		void Resume()
		{
			// TODO: Pause/resume is not supported by the BridgeSDK
		}

	private:
		ScanUploadTask &m_owner;
		Base::Uuid m_assetFolderId;
		Base::Uuid m_assetId;
		ScanPointCloudType m_pointCloudType;
		std::vector<std::filesystem::path> m_files;
		std::map<std::string, std::string> m_fileChecksums;
		Cloud::UploadDelegate::Ptr m_uploadDelegate;
		std::unique_ptr<Event::Binder> m_binder;
		std::condition_variable m_completionCv;
		std::mutex m_taskMutex;
		bool m_complete = false;
		bool m_hasError = false;
	};

	// Constructor
	ScanUploadTask::ScanUploadTask(const Base::Uuid &relatedObjectId,
				       const Base::Uuid &assetFolderId,
				       const Base::Uuid &assetId,
				       const std::vector<std::filesystem::path> &&files,
				       ScanPointCloudType pointCloudType,
				       int priority)
		: SyncTask(relatedObjectId, priority)
		, m_pImpl(std::make_unique<Impl>(*this, assetFolderId, assetId, std::move(files), pointCloudType))
	{
	}

	// Destructor
	ScanUploadTask::~ScanUploadTask() = default;

	// Create method
	ScanUploadTask::Ptr ScanUploadTask::Create(const Base::Uuid &relatedObjectId,
						   const Base::Uuid &assetFolderId,
						   const Base::Uuid &assetId,
						   const std::vector<std::filesystem::path> &&files,
						   ScanPointCloudType pointCloudType,
						   int priority)
	{
		return Ptr(new ScanUploadTask(relatedObjectId, assetFolderId, assetId, std::move(files), pointCloudType, priority));
	}

	// Execute method
	void ScanUploadTask::Execute()
	{
		m_pImpl->Execute();
	}

	// Cancel method
	void ScanUploadTask::Cancel()
	{
		Task::Cancel();
		m_pImpl->Cancel();
	}

	void ScanUploadTask::Pause()
	{
		m_pImpl->Pause();
	}

	void ScanUploadTask::Resume()
	{
		m_pImpl->Resume();
	}

}
