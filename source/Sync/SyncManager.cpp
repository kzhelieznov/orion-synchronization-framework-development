//------------------------------------------------------------
// Name: SyncManager.cpp
//
// Description: Implementation of SyncManager class
// Copyright (c) 2025, Leica Geosystems.  All rights reserved.
//------------------------------------------------------------

#include "Base/TaskPool.h"
#include "Cloud/Model/CloudObject.h"
#include "Sync/SyncManager.h"
#include "Sync/SyncThread.h"
#include "Sync/SyncQueue.h"


namespace Hexagon::Orion::Sync
{

	struct SyncManager::Impl
	{
		Impl(SyncManager &owner)
			: m_owner(owner)
			, m_syncThread(SyncThread::Create())
			, m_uploadQueue(SyncQueue::Create("Upload Queue"))
			, m_downloadQueue(SyncQueue::Create("Download Queue"))
		{
		}

		~Impl()
		{

		}

		void Init(SyncSettings::Ptr settings)
		{
			m_syncThread->Start(settings);
		}

		void DeInit()
		{
			m_uploadQueue->Cancel();
			m_downloadQueue->Cancel();
			m_syncThread->Stop();
		}

		bool HasTaskInQueue(const Base::Uuid &relatedObjectId) const
		{
			return m_uploadQueue->ContainsTaskForObject(relatedObjectId) || m_downloadQueue->ContainsTaskForObject(relatedObjectId);
		}

		void AddDownloadTask(SyncTask::Ptr task)
		{
			m_downloadQueue->Enqueue(task);
		}

		void AddUploadTask(SyncTask::Ptr task)
		{
			m_uploadQueue->Enqueue(task);
		}

		void UpdateObject(Cloud::Model::CloudObject::Ptr object)
		{
			m_syncThread->UpdateObject(object);
		}

		SyncState GetSyncState() const
		{
			return m_syncThread->GetSyncState();
		}

		void WaitForQueues()
		{
			m_uploadQueue->Wait();
			m_downloadQueue->Wait();
		}

		void NofityDataModified()
		{
			m_syncThread->OnDataModified();
		}
	private:
		SyncManager &m_owner;
		SyncThread::Ptr m_syncThread;
		SyncQueue::Ptr m_uploadQueue;
		SyncQueue::Ptr m_downloadQueue;
	};

	SyncManager::SyncManager() : m_pImpl(std::make_unique<Impl>(*this))
	{
	}

	SyncManager::~SyncManager() = default;

	SyncManager::Ptr SyncManager::Create()
	{
		return Ptr(new SyncManager());
	}

	void SyncManager::Init(SyncSettings::Ptr settings)
	{
		m_pImpl->Init(settings);
	}

	void SyncManager::DeInit()
	{
		m_pImpl->DeInit();
	}

	void SyncManager::AddDownloadTask(SyncTask::Ptr task)
	{
		m_pImpl->AddDownloadTask(task);
	}

	void SyncManager::AddUploadTask(SyncTask::Ptr task)
	{
		m_pImpl->AddUploadTask(task);
	}

	bool SyncManager::HasTaskInQueue(const Base::Uuid &relatedObjectId) const
	{
		return m_pImpl->HasTaskInQueue(relatedObjectId);
	}

	void SyncManager::UpdateObject(Cloud::Model::CloudObject::Ptr object)
	{
		m_pImpl->UpdateObject(object);
	}

	SyncState SyncManager::GetSyncState() const
	{
		return m_pImpl->GetSyncState();
	}

	void SyncManager::WaitForQueues()
	{
		m_pImpl->WaitForQueues();
	}

	void SyncManager::NotifyDataModified()
	{
		m_pImpl->NofityDataModified();
	}
}
