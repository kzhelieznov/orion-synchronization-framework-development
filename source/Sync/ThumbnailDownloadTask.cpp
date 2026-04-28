//------------------------------------------------------------
// Name: ThumbnailDownloadTask.cpp
//
// Description: Implementation for ThumbnailDownloadTask class
// Copyright (c) 2025, Leica Geosystems.  All rights reserved.
//------------------------------------------------------------

#include "Base/Logger.h"
#include "Cloud/GraphQLManager.h"
#include "Cloud/Model/CacheLockGuard.h"
#include "Cloud/Model/CacheManager.h"
#include "Cloud/Model/CloudBundle.h"
#include "Cloud/Model/CloudJob.h"
#include "Cloud/Model/CloudSetup.h"
#include "Cloud/Model/ResultNode.h"
#include "Cloud/Model/ThumbnailProperties.h"
#include "Cloud/DownloadDelegate.h"
#include "Cloud/DownloadSingleAssetStrategy.h"
#include "Event/EventHandler.h"
#include "Helpers/Encoding.h"
#include "Sync/SyncManager.h"
#include "Sync/ThumbnailDownloadTask.h"
#include "SynchronizationFramework.h"
#include <condition_variable>
#include <mutex>

namespace Hexagon::Orion::Sync
{
	// Definition of the private implementation struct
	struct ThumbnailDownloadTask::Impl
	{
	public:
		Impl(ThumbnailDownloadTask &owner,
		     const Base::Uuid &assetFolderId,
		     const Base::Uuid &thumbnailId,
		     const Base::Uuid &ownerRemoteId,
		     const std::filesystem::path &destination)
			: m_owner(owner)
			, m_assetFolderId(assetFolderId)
			, m_thumbnailId(thumbnailId)
			, m_ownerRemoteId(ownerRemoteId)
			, m_destination(destination)
		{}

		~Impl()
		{
			m_binder.reset();
		}

		void OnDownloadStarted()
		{
			Base::Logger::Log(Base::LogLevel::Info, "[ThumbnailDownloadTask] Download of thumbnail {} started to directory: {}",
					  m_thumbnailId.ToString(), m_destination.string());
		}

		void OnDownloadError(std::string message)
		{
			Base::Logger::Log(Base::LogLevel::Warning, "[ThumbnailDownloadTask] Download error: {}", message);
			std::lock_guard lock(m_taskMutex);
			m_hasError = true;
			m_completionCv.notify_all();
		}

		void OnDownloadComplete(std::vector<Cloud::DownloadDelegate::DownloadedFileData> &&downloadedFiles)
		{
			auto &framework = SynchronizationFramework::GetInstance();
			auto &graphQLManager = framework.GetGraphQLManager();
			auto &cloudCache = framework.GetCacheManager();
			if (downloadedFiles.empty())
			{
				Base::Logger::Log(Base::LogLevel::Warning, "[ThumbnailDownloadTask] No files were downloaded");
				return;
			}
			if (downloadedFiles.size() > 1)
			{
				Base::Logger::Log(Base::LogLevel::Warning, "[ThumbnailDownloadTask] More than one file downloaded, expected only one");
			}

			Cloud::Model::CacheLockGuard cacheLockGuard;
			if (auto thumbnailOwner = cloudCache.LookUp(m_owner.GetRelatedObjectId()))
			{
				Base::Logger::Log(Base::LogLevel::Info, "[ThumbnailDownloadTask] Thumbnail download completed for {}",
						  thumbnailOwner->GetName());
				switch (thumbnailOwner->GetType())
				{
					case DataModel::DataType::Job:
					{
						auto job = std::static_pointer_cast<Cloud::Model::CloudJob>(thumbnailOwner);
						try
						{
							auto thumbnailProperties = job->GetThumbnail(m_ownerRemoteId);
							thumbnailProperties.m_isSynchronized = true;
							job->SetThumbnail(m_ownerRemoteId, thumbnailProperties);
							cloudCache.Store(job);
						}
						catch (const std::runtime_error &e)
						{
							Base::Logger::Log(Base::LogLevel::Warning, "[ThumbnailDownloadTask] Failed to get thumbnail properties: {}", e.what());
						}
						break;
					}
					case DataModel::DataType::Setup:
					{
						auto setup = std::static_pointer_cast<Cloud::Model::CloudSetup>(thumbnailOwner);
						auto thumbnailProperties = setup->GetThumbnailProperties();
						thumbnailProperties.m_isSynchronized = true;
						setup->SetThumbnailProperties(thumbnailProperties);
						cloudCache.Store(setup);
						break;
					}
					case DataModel::DataType::Bundle:
					{
						auto bundle = std::static_pointer_cast<Cloud::Model::CloudBundle>(thumbnailOwner);
						auto thumbnailProperties = bundle->GetThumbnailProperties();
						thumbnailProperties.m_isSynchronized = true;
						bundle->SetThumbnailProperties(thumbnailProperties);
						cloudCache.Store(bundle);
						break;
					}
					default:
						Base::Logger::Log(Base::LogLevel::Warning, "[ThumbnailDownloadTask] Unsupported thumbnail owner type");
						break;
				}
				cacheLockGuard.Unlock(true);
			}
			else
			{
				Base::Logger::Log(Base::LogLevel::Info, "[ThumbnailDownloadTask] Object not found in cache");
			}
			std::lock_guard lock(m_taskMutex);
			m_complete = true;
			m_completionCv.notify_all();
		}

		void Execute()
		{
			auto &framework = SynchronizationFramework::GetInstance();
			auto &graphQLManager = framework.GetGraphQLManager();
			m_downloadDelegate = graphQLManager.Download(Cloud::DownloadSingleAssetStrategy::Create(),
								     m_assetFolderId,
								     m_thumbnailId,
								     {},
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
				Base::Logger::Log(Base::LogLevel::Warning, "[ThumbnailDownloadTask] Download failed with exception: {}", e.what());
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
			Base::Logger::Log(Base::LogLevel::Info, "[ThumbnailDownloadTask] Download task completed for {} from {} to {}",
					  m_thumbnailId.ToString(), m_assetFolderId.ToString(), m_destination.string());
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
		ThumbnailDownloadTask &m_owner;
		Base::Uuid m_assetFolderId;
		Base::Uuid m_thumbnailId;
		Base::Uuid m_ownerRemoteId;

		std::unique_ptr<Event::Binder> m_binder;
		Cloud::DownloadDelegate::Ptr m_downloadDelegate;
		std::filesystem::path m_destination;
		std::condition_variable m_completionCv;
		std::mutex m_taskMutex;
		bool m_complete = false;
		bool m_hasError = false;
	};

	// Constructor
	ThumbnailDownloadTask::ThumbnailDownloadTask(const Base::Uuid &relatedObjectId,
						     const Base::Uuid &assetFolderId,
						     const Base::Uuid &thumbnailId,
						     const Base::Uuid &ownerRemoteId,
						     const std::filesystem::path &destination,
						     int priority)
	: SyncTask(relatedObjectId, priority), m_pImpl(std::make_unique<Impl>(*this,
									      assetFolderId,
									      thumbnailId,
									      ownerRemoteId,
									      destination))

	{
	}

	// Destructor
	ThumbnailDownloadTask::~ThumbnailDownloadTask() = default;

	// Create method
	ThumbnailDownloadTask::Ptr ThumbnailDownloadTask::Create(const Base::Uuid &relatedObjectId,
								 const Base::Uuid &assetFolderId,
								 const Base::Uuid &thumbnailId,
								 const Base::Uuid &ownerRemoteId,
								 const std::filesystem::path &destination,
								 int priority)
	{
		return Ptr(new ThumbnailDownloadTask(relatedObjectId,
						     assetFolderId,
						     thumbnailId,
						     ownerRemoteId,
						     destination,
						     priority));
	}

	// Execute method
	void ThumbnailDownloadTask::Execute()
	{
		m_pImpl->Execute();
	}

	// Cancel method
	void ThumbnailDownloadTask::Cancel()
	{
		Task::Cancel();
		m_pImpl->Cancel();
	}

	// Pause method
	void ThumbnailDownloadTask::Pause()
	{
		m_pImpl->Pause();
	}

	// Resume method
	void ThumbnailDownloadTask::Resume()
	{
		m_pImpl->Resume();
	}
}
