//------------------------------------------------------------
// Name: ScanDownloadTask.cpp
//
// Description: Implementation for ScanDownloadTask class
// Copyright (c) 2025, Leica Geosystems.  All rights reserved.
//------------------------------------------------------------

#include "Base/Logger.h"
#include "Cloud/GraphQLManager.h"
#include "Cloud/Model/CacheLockGuard.h"
#include "Cloud/Model/CacheManager.h"
#include "Cloud/Model/CloudScan.h"
#include "Cloud/Model/ResultNode.h"
#include "Cloud/DownloadDelegate.h"
#include "Cloud/DownloadMultipleArtifactsStrategy.h"
#include "Event/EventHandler.h"
#include "Helpers/Encoding.h"
#include "Sync/ScanDownloadTask.h"
#include "Sync/ScanPointCloudType.h"
#include "Sync/SyncManager.h"
#include "SynchronizationFramework.h"
#include <condition_variable>
#include <mutex>

namespace Hexagon::Orion::Sync
{
	// Definition of the private implementation struct
	struct ScanDownloadTask::Impl
	{
	public:
		Impl(ScanDownloadTask &owner,
		     const Base::Uuid &assetFolderId,
		     const Base::Uuid &groupedAssetId,
		     const std::vector<Base::Uuid> &fileIds,
		     const std::filesystem::path &destination,
		     ScanPointCloudType containerType)
			: m_owner(owner)
			, m_assetFolderId(assetFolderId)
			, m_groupedAssetId(groupedAssetId)
			, m_fileIds(fileIds)
			, m_destination(destination)
			, m_pointCloudType(containerType)
		{}

		~Impl()
		{
			m_binder.reset();
		}

		void OnDownloadStarted()
		{
			Base::Logger::Log(Base::LogLevel::Info, "[ScanDownloadTask] Download of asset {} from folder {} to {} started",
				m_groupedAssetId.ToString(), m_assetFolderId.ToString(), m_destination.string());
		}

		void OnDownloadError(std::string message)
		{
			Base::Logger::Log(Base::LogLevel::Warning, "[ScanDownloadTask] Download error: {}", message);
			std::lock_guard lock(m_taskMutex);
			m_hasError = true;
			m_completionCv.notify_all();
		}

		using PointCloudGetter = const Cloud::Model::CloudScan::PointCloud & (Cloud::Model::CloudScan::*)() const;
		inline PointCloudGetter GetPointCloudData()
		{
			static const std::unordered_map<ScanPointCloudType, PointCloudGetter>
			pointCloudGetter = {
				{ScanPointCloudType::LWPO, &Cloud::Model::CloudScan::GetLwpo},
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


		void OnDownloadComplete(std::vector<Cloud::DownloadDelegate::DownloadedFileData> &&downloadedFiles)
		{
			auto &framework = SynchronizationFramework::GetInstance();
			auto &graphQLManager = framework.GetGraphQLManager();
			auto &cloudCache = framework.GetCacheManager();
			if (downloadedFiles.empty())
			{
				Base::Logger::Log(Base::LogLevel::Warning, "[ScanDownloadTask] Download completed with no files downloaded");
				std::lock_guard lock(m_taskMutex);
				m_complete = true;
				m_completionCv.notify_all();
				return;
			}
			if (auto scan = cloudCache.LookUp(m_owner.GetRelatedObjectId()))
			{
				Base::Logger::Log(Base::LogLevel::Info, "[ScanDownloadTask] Download completed for scan {}",
						  m_owner.GetRelatedObjectId().ToString());
				auto &scanObject = static_cast<Cloud::Model::CloudScan &>(*scan);

				Cloud::Model::CacheLockGuard cacheLockGuard;
				try
				{
					auto pointCloudGetter = GetPointCloudData();
					auto pointCloud = (scanObject.*pointCloudGetter)();
					for (auto &[fileName, assetId, groupedAssetId] : downloadedFiles)
					{
						auto it = std::find_if(pointCloud.m_files.begin(), pointCloud.m_files.end(),
								       [&assetId](const Cloud::Model::FileRepresentation &file)
								       {
							return assetId == file.m_referencedAsset;
						});
						if (it != pointCloud.m_files.end())
						{
							std::filesystem::path filePath(fileName);
							{
								// NOTE: BridgeSDK extracts the files, but returns path to downloaded file
								if (!std::filesystem::is_regular_file(filePath))
								{
									filePath = std::filesystem::path(fileName) / it->m_localFileReference.filename();
								}
								if (!std::filesystem::exists(filePath))
								{
									filePath = std::filesystem::path(fileName).parent_path() / it->m_localFileReference.filename();
								}
							}
							if (!std::filesystem::exists(filePath))
							{
								OnDownloadError("Downloaded file not found: " + filePath.string());
								return;
							}
							const auto fileSize = std::filesystem::file_size(filePath);
							if (fileSize != it->m_size)
							{
								Base::Logger::Log(Base::LogLevel::Warning,
										  "[ScanDownloadTask] Downloaded file size mismatch for {}: expected {}, got {}",
										  filePath.string(), it->m_size, fileSize);
								OnDownloadError("Downloaded file size mismatch");
								// FIXME: Remove broken file
								return;
							}
							const auto checksum = Helpers::Encoding::Md5Checksum(filePath);
							if (checksum != it->m_checksum)
							{
								Base::Logger::Log(Base::LogLevel::Warning,
										  "[ScanDownloadTask] Downloaded file checksum mismatch for {}: expected {}, got {}",
										  filePath.string(), it->m_checksum, checksum);
								OnDownloadError("Downloaded file checksum mismatch");
								return;
							}
							it->m_localFileReference = filePath;
						}
					}
					pointCloud.m_isSynchronized = true;
					scanObject.AddOrUpdatePointCloud(pointCloud);
				}
				catch (const std::exception &e)
				{
					/*Cloud::Model::CloudScan::PointCloud pointCloud;
					 pointCloud.m_containerType = Cloud::Model::CloudScan::PointCloudContainerType::LWPO;
					 pointCloud.m_files.push_back({std::filesystem::file_size(downloadedFilePath),
					 m_groupedAssetId, downloadedFilePath, checksum});
					 pointCloud.m_isSynchronized = true;
					 scanObject.AddOrUpdatePointCloud(pointCloud);*/
					//Base::Logger::Log(Base::LogLevel::Error, "[ScanDownloadTask] Exception thrown while updating scan point cloud: {}", e.what());
					OnDownloadError("Exception thrown while updating scan point cloud: " + std::string(e.what()));
				}
				//if (scanObject.Store())
				{
					cloudCache.Store(scan);
					cacheLockGuard.Unlock(true);
				}
				/*else
				{
					Base::Logger::Log(Base::LogLevel::Warning, "[ScanDownloadTask] Failed to store scan after download: {}", scanObject.GetId().ToString());
				}*/

			}
			else
			{
				Base::Logger::Log(Base::LogLevel::Info, "[ScanDownloadTask] Scan not found in cache");
			}
			std::lock_guard lock(m_taskMutex);			m_complete = true;
			m_completionCv.notify_all();
		}

		void Execute()
		{
			auto &framework = SynchronizationFramework::GetInstance();
			auto &graphQLManager = framework.GetGraphQLManager();
			m_downloadDelegate = graphQLManager.Download(Cloud::DownloadMultipleArtifactsStrategy::Create(m_pointCloudType == ScanPointCloudType::LWPO),
								     m_assetFolderId,
								     m_groupedAssetId,
								     m_fileIds,
								     m_destination);

			m_binder = std::make_unique<Event::Binder>();
			m_binder->Bind(m_downloadDelegate->DownloadStarted, &Impl::OnDownloadStarted, this);
			m_binder->Bind(m_downloadDelegate->DownloadError, &Impl::OnDownloadError, this);
			m_binder->Bind(m_downloadDelegate->DownloadCompleted, &Impl::OnDownloadComplete, this);

			try
			{
				m_downloadDelegate->Start();
			}
			catch (const std::exception &e)
			{
				Base::Logger::Log(Base::LogLevel::Warning, "[ScanDownloadTask] Download failed with exception: {}", e.what());
				m_hasError = true;
			}
			std::unique_lock lock(m_taskMutex);
			while (!(m_complete || m_hasError || m_owner.IsCanceled()))
			{
				m_completionCv.wait_for(lock, std::chrono::seconds(1));
			}
			if (m_complete)
			{
				auto &syncManager = framework.GetSyncManager();
				syncManager.NewData.NotifyHandlers();
			}
			Base::Logger::Log(Base::LogLevel::Info, "[ScanDownloadTask] Download task completed for {} from {} to {}",
				m_groupedAssetId.ToString(), m_assetFolderId.ToString(), m_destination.string());
			m_binder.reset();
		}

		void Cancel()
		{
			if (m_downloadDelegate)
			{
				m_downloadDelegate->Cancel();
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
		ScanDownloadTask &m_owner;
		Base::Uuid m_assetFolderId;
		Base::Uuid m_groupedAssetId;
		std::vector<Base::Uuid> m_fileIds;
		std::unique_ptr<Event::Binder> m_binder;
		Cloud::DownloadDelegate::Ptr m_downloadDelegate;
		std::filesystem::path m_destination;
		ScanPointCloudType m_pointCloudType;
		std::condition_variable m_completionCv;
		std::mutex m_taskMutex;
		bool m_complete = false;
		bool m_hasError = false;
	};

	// Constructor
	ScanDownloadTask::ScanDownloadTask(const Base::Uuid &relatedObjectId,
					   const Base::Uuid &assetFolderId,
					   const Base::Uuid &groupedAssetId,
					   const std::vector<Base::Uuid> &fileIds,
					   const std::filesystem::path &destination,
					   ScanPointCloudType containerType,
					   int priority)
	: SyncTask(relatedObjectId, priority), m_pImpl(std::make_unique<Impl>(*this,
									      assetFolderId,
									      groupedAssetId,
									      fileIds,
									      destination,
									      containerType))

	{
	}

	// Destructor
	ScanDownloadTask::~ScanDownloadTask() = default;

	// Create method
	ScanDownloadTask::Ptr ScanDownloadTask::Create(const Base::Uuid &relatedObjectId,
						       const Base::Uuid &assetFolderId,
						       const Base::Uuid &groupedAssetId,
						       const std::vector<Base::Uuid> &fileIds,
						       const std::filesystem::path &destination,
						       ScanPointCloudType containerType,
						       int priority)
	{
		return Ptr(new ScanDownloadTask(relatedObjectId,
						assetFolderId,
						groupedAssetId,
						fileIds,
						destination,
						containerType,
						priority));
	}

	// Execute method
	void ScanDownloadTask::Execute()
	{
		m_pImpl->Execute();
	}

	// Cancel method
	void ScanDownloadTask::Cancel()
	{
		Task::Cancel();
		m_pImpl->Cancel();
	}

	// Pause method
	void ScanDownloadTask::Pause()
	{
		m_pImpl->Pause();
	}

	// Resume method
	void ScanDownloadTask::Resume()
	{
		m_pImpl->Resume();
	}
}
