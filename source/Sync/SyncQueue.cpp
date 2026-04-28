//------------------------------------------------------------
// Name: SyncQueue.cpp
//
// Description: Implementation of SyncQueue class
// Copyright (c) 2025, Leica Geosystems.  All rights reserved.
//------------------------------------------------------------

#include "Base/TaskPool.h"
#include "Sync/SyncQueue.h"

#include <unordered_map>

namespace Hexagon::Orion::Sync
{

	struct SyncQueue::Impl
	{
		Impl(SyncQueue &owner, const std::string &name)
			: m_owner(owner)
			, m_taskPool(Base::TaskPool::Create(name, 1))
		{

		}

		~Impl()
		{
			m_taskPool->Join();
		}

		void Enqueue(SyncTask::Ptr task)
		{
			std::lock_guard lock(m_queueMutex);
			m_enqueuedObjects[task->GetRelatedObjectId()] += 1;
			task->SetPostMortemCallback([this](const Base::Uuid &objectId)
			{
				std::lock_guard lock(m_queueMutex);

				m_enqueuedObjects[objectId] -= 1;
				if (m_enqueuedObjects[objectId] == 0)
				{
					m_enqueuedObjects.erase(objectId);
				}
			});
			m_taskPool->AddTask(task);
		}

		bool ContainsTaskForObject(const Base::Uuid &objectId) const
		{
			std::lock_guard lock(m_queueMutex);
			return m_enqueuedObjects.contains(objectId) && m_enqueuedObjects.at(objectId) > 0;
		}

		void Cancel()
		{
			m_taskPool->Cancel();
		}

		void Wait()
		{
			m_taskPool->Wait();
		}

	private:
		SyncQueue &m_owner;
		Base::TaskPool::Ptr m_taskPool;
		std::unordered_map<Base::Uuid, size_t> m_enqueuedObjects;
		mutable std::mutex m_queueMutex;
	};

	SyncQueue::SyncQueue(const std::string &name) : m_pImpl(std::make_unique<Impl>(*this, name))
	{
	}

	SyncQueue::~SyncQueue() = default;

	SyncQueue::Ptr SyncQueue::Create(const std::string &name)
	{
		return Ptr(new SyncQueue(name));
	}

	bool SyncQueue::ContainsTaskForObject(const Base::Uuid &objectId) const
	{
		return m_pImpl->ContainsTaskForObject(objectId);
	}

	void SyncQueue::Enqueue(SyncTask::Ptr task)
	{
		m_pImpl->Enqueue(task);
	}

	void SyncQueue::Cancel()
	{
		m_pImpl->Cancel();
	}

	void SyncQueue::Wait()
	{
		m_pImpl->Wait();
	}
}
