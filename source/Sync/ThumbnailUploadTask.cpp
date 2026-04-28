
//------------------------------------------------------------
// Name: ThumbnailUploadTask.cpp
//
// Description: Implementation for ThumbnailUploadTask class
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
#include "Cloud/UploadSingleAssetStrategy.h"
#include "Cloud/UploadDelegate.h"
#include "Event/EventHandler.h"
#include "Helpers/Encoding.h"
#include "Sync/SyncManager.h"
#include "Sync/ThumbnailUploadTask.h"
#include "SynchronizationFramework.h"
#include <condition_variable>
#include <mutex>

namespace Hexagon::Orion::Sync
{
	// Definition of the private implementation struct
	struct ThumbnailUploadTask::Impl
	{
		Impl(ThumbnailUploadTask &owner,
		     const Base::Uuid &assetFolderId,
		     const Base::Uuid &ownerRemoteId,
		     const std::filesystem::path thumbnailPath)
			: m_owner(owner)
			, m_assetFolderId(assetFolderId)
			, m_ownerRemoteId(ownerRemoteId)
			, m_thumbnailPath(thumbnailPath)
		{
		}

		~Impl()
		{
			m_binder.reset();
		}

		void OnUploadStarted()
		{
			Base::Logger::Log(Base::LogLevel::Info, "[ThumbnailUploadTask] Upload of {} started", m_thumbnailPath.string());
		}

		void OnUploadError(std::string message)
		{
			std::lock_guard lock(m_taskMutex);
			m_hasError = true;
			m_completionCv.notify_all();
		}

		void OnUploadComplete(std::vector<Cloud::UploadDelegate::UploadedFileData> &&uploadedFiles)
		{
			auto &framework = SynchronizationFramework::GetInstance();
			auto &graphQLManager = framework.GetGraphQLManager();
			auto &cloudCache = framework.GetCacheManager();

			if (uploadedFiles.empty())
			{
				Base::Logger::Log(Base::LogLevel::Warning, "[ThumbnailUploadTask] No files were uploaded.");
				return;
			}

			if (uploadedFiles.size() > 1)
			{
				Base::Logger::Log(Base::LogLevel::Warning, "[ThumbnailUploadTask] More than one file was uploaded. Only the first will be processed.");
			}

			Cloud::Model::CacheLockGuard cacheLockGuard;

			const auto &thumbnailFile = uploadedFiles.front();

			if (auto thumbnailOwner = cloudCache.LookUp(m_owner.GetRelatedObjectId()))
			{
				Base::Logger::Log(Base::LogLevel::Info, "[ThumbnailUploadTask] Thumbnail upload completed for {}",
						  thumbnailOwner->GetName());
				Cloud::Model::ThumbnailProperties thumbnailProperties;
				thumbnailProperties.m_id = std::get<1>(thumbnailFile);
				thumbnailProperties.m_name = m_thumbnailPath.filename().string();
				thumbnailProperties.m_lastModificationTime = std::chrono::duration_cast<std::chrono::milliseconds>(
					std::chrono::system_clock::now().time_since_epoch())
					.count();
				thumbnailProperties.m_isSynchronized = true;
				switch (thumbnailOwner->GetType())
				{
					case DataModel::DataType::Job:
					{
						auto job = std::static_pointer_cast<Cloud::Model::CloudJob>(thumbnailOwner);
						try
						{
							job->SetThumbnail(m_ownerRemoteId, thumbnailProperties);
							
							cloudCache.Store(job);
						}
						catch (const std::runtime_error &e)
						{
							Base::Logger::Log(Base::LogLevel::Warning, "[ThumbnailUploadTask] Failed to get thumbnail properties: {}", e.what());
						}
						break;
					}
					case DataModel::DataType::Setup:
					{
						auto setup = std::static_pointer_cast<Cloud::Model::CloudSetup>(thumbnailOwner);
						setup->SetThumbnailProperties(thumbnailProperties);
						cloudCache.Store(setup);
						break;
					}
					case DataModel::DataType::Bundle:
					{
						auto bundle = std::static_pointer_cast<Cloud::Model::CloudBundle>(thumbnailOwner);
						bundle->SetThumbnailProperties(thumbnailProperties);
						cloudCache.Store(bundle);
						break;
					}
					default:
						Base::Logger::Log(Base::LogLevel::Warning, "[ThumbnailUploadTask] Unsupported thumbnail owner type");
						break;
				}
				cacheLockGuard.Unlock(true);
			}
			else
			{
				Base::Logger::Log(Base::LogLevel::Warning, "[ThumbnailUploadTask] Related object not found in local data base!");
			}
			std::lock_guard lock(m_taskMutex);
			m_complete = true;
			m_completionCv.notify_all();
		}

		void Execute()
		{
			auto &framework = SynchronizationFramework::GetInstance();
			auto &graphQLManager = framework.GetGraphQLManager();

			m_uploadDelegate = graphQLManager.Upload(Cloud::UploadSingleAssetStrategy::Create(),
								 m_assetFolderId,
								 {m_thumbnailPath},
								 Base::Uuid::Null());

			m_binder = std::make_unique<Event::Binder>();
			m_binder->Bind(m_uploadDelegate->UploadStarted, &Impl::OnUploadStarted, this);
			m_binder->Bind(m_uploadDelegate->UploadError, &Impl::OnUploadError, this);
			m_binder->Bind(m_uploadDelegate->UploadCompleted, &Impl::OnUploadComplete, this);

			try
			{
				m_uploadDelegate->Start();
			}
			catch (const std::exception &e)
			{
				Base::Logger::Log(Base::LogLevel::Warning, "[ThumbnailUploadTask] Upload failed with exception: {}", e.what());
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
		ThumbnailUploadTask &m_owner;
		Base::Uuid m_assetFolderId;
		Base::Uuid m_ownerRemoteId;
		std::filesystem::path m_thumbnailPath;
		Cloud::UploadDelegate::Ptr m_uploadDelegate;
		std::unique_ptr<Event::Binder> m_binder;
		std::condition_variable m_completionCv;
		std::mutex m_taskMutex;
		std::string m_checksum;
		bool m_complete = false;
		bool m_hasError = false;
	};

	// Constructor
	ThumbnailUploadTask::ThumbnailUploadTask(const Base::Uuid &relatedObjectId,
						 const Base::Uuid &assetFolderId,
						 const Base::Uuid &ownerRemoteId,
						 const std::filesystem::path thumbnailPath,
						 int priority)
		: SyncTask(relatedObjectId, priority)
	, m_pImpl(std::make_unique<Impl>(*this, assetFolderId, ownerRemoteId, thumbnailPath))
	{
	}

	// Destructor
	ThumbnailUploadTask::~ThumbnailUploadTask() = default;

	// Create method
	ThumbnailUploadTask::Ptr ThumbnailUploadTask::Create(const Base::Uuid &relatedObjectId,
							     const Base::Uuid &assetFolderId,
							     const Base::Uuid &ownerRemoteId,
							     const std::filesystem::path thumbnailPath,
							     int priority)
	{
		return Ptr(new ThumbnailUploadTask(relatedObjectId, assetFolderId, ownerRemoteId, thumbnailPath, priority));
	}

	// Execute method
	void ThumbnailUploadTask::Execute()
	{
		m_pImpl->Execute();
	}

	// Cancel method
	void ThumbnailUploadTask::Cancel()
	{
		Task::Cancel();
		m_pImpl->Cancel();
	}

	void ThumbnailUploadTask::Pause()
	{
		m_pImpl->Pause();
	}

	void ThumbnailUploadTask::Resume()
	{
		m_pImpl->Resume();
	}

}
