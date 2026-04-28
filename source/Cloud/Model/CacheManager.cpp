//------------------------------------------------------------
// Name: CacheManager.cpp
//
// Description: CacheManager class implementation
// Copyright (c) 2025, Leica Geosystems.  All rights reserved.
//------------------------------------------------------------

#include "Base/TaskPool.h"
#include "Configuration/ConfigurationManager.h"
#include "Cloud/Model/CacheManager.h"
#include "Cloud/GraphQLManager.h"
#include "Cloud/Model/CacheStorage.h"
#include "Cloud/Model/CloudBundle.h"
#include "Cloud/Model/CloudJob.h"
#include "Cloud/Model/CloudSetup.h"
#include "Cloud/Model/CloudScan.h"
#include "Cloud/Model/ReadOnlyAccess.h"
#include "Cloud/Model/TransactionAccess.h"
#include "Cloud/Model/Persistence/ObjectIndexDeserializer.h"
#include "Cloud/Model/Persistence/ObjectIndexSerializer.h"
#include "SynchronizationFramework.h"

#include <mutex>
#include <type_traits>

namespace Hexagon::Orion::Cloud::Model
{
	struct CacheManager::Impl
	{
		Impl()
		: m_storage(CacheStorage::Create())
		, m_cacheAccess(ReadOnlyAccess::Create(m_storage))
		{
		}

		~Impl()
		{
			m_lockHolder.reset();
		}

		void Lock()
		{
			m_lockHolder = std::make_unique<std::unique_lock<std::mutex>>(m_cacheMutex);
			if (!m_isLocked.exchange(true))
			{
				std::lock_guard lock(m_accessMutex);
				m_cacheAccess = TransactionAccess::Create(m_storage);
			}
		}

		void Unlock(bool doMerge)
		{
			if (m_isLocked.exchange(false))
			{
				std::lock_guard lock(m_accessMutex);
				if (doMerge)
				{
					m_cacheAccess->Merge();
					m_cacheAccess->Dump();
				}
				m_cacheAccess = ReadOnlyAccess::Create(m_storage);
			}
			m_lockHolder.reset();
		}


		std::shared_ptr<CloudObject> LookUp(const Base::Uuid &objectId)
		{
			std::lock_guard lock(m_accessMutex);
			return m_cacheAccess->LookUp(objectId);
		}

		std::shared_ptr<CloudObject> LookUpByRemoteId(const Base::Uuid &objectId)
		{
			std::lock_guard lock(m_accessMutex);
			return m_cacheAccess->LookUpByRemoteId(objectId);
		}

		Base::Uuid GetLocalIdByRemoteId(const Base::Uuid &remoteId)
		{
			std::lock_guard lock(m_accessMutex);
			return m_cacheAccess->GetLocalIdByRemoteId(remoteId);
		}

		void Store(std::shared_ptr<CloudObject> object)
		{
			std::lock_guard lock(m_accessMutex);
			m_cacheAccess->Store(object);
		}

		void Erase(const Base::Uuid &objectId)
		{
			std::lock_guard lock(m_accessMutex);
			m_cacheAccess->Erase(objectId);
		}

		void BulkUpdate(const std::vector<std::shared_ptr<CloudObject>> &objects)
		{
			std::lock_guard lock(m_accessMutex);
			m_cacheAccess->BulkUpdate(objects);
		}

		void Clear()
		{
			std::lock_guard lock(m_accessMutex);
			m_cacheAccess->Clear();
		}

		CacheSnapshot::Ptr CreateSnapshot()
		{
			std::lock_guard lock(m_accessMutex);
			return m_cacheAccess->CreateSnapshot();
		}

		void Load()
		{
			std::lock_guard lock(m_accessMutex);
			m_cacheAccess->Load();
		}
	private:
		CacheStorage::Ptr m_storage;
		ICacheAccess::Ptr m_cacheAccess;
		std::mutex m_cacheMutex;
		mutable std::mutex m_accessMutex;
		std::unique_ptr<std::unique_lock<std::mutex>> m_lockHolder;
		std::atomic<bool> m_isLocked{false};
	};

	CacheManager::CacheManager() : m_pImpl(std::make_unique<Impl>())
	{

	}

	CacheManager::~CacheManager() = default;

	CacheManager::Ptr CacheManager::Create()
	{
		return Ptr(new CacheManager());
	}

	void CacheManager::Lock()
	{
		m_pImpl->Lock();
	}

	void CacheManager::Unlock(bool doMerge)
	{
		m_pImpl->Unlock(doMerge);
	}

	std::shared_ptr<CloudObject> CacheManager::LookUp(const Base::Uuid &objectId)
	{
		return m_pImpl->LookUp(objectId);
	}

	std::shared_ptr<CloudObject> CacheManager::LookUpByRemoteId(const Base::Uuid &objectId)
	{
		return m_pImpl->LookUpByRemoteId(objectId);
	}

	Base::Uuid CacheManager::GetLocalIdByRemoteId(const Base::Uuid &remoteId)
	{
		return m_pImpl->GetLocalIdByRemoteId(remoteId);
	}

	void CacheManager::Store(std::shared_ptr<CloudObject> object)
	{
		m_pImpl->Store(object);
	}

	void CacheManager::Erase(const Base::Uuid &objectId)
	{
		m_pImpl->Erase(objectId);
	}

	void CacheManager::BulkUpdate(const std::vector<std::shared_ptr<CloudObject>> &objects)
	{
		m_pImpl->BulkUpdate(objects);
	}

	void CacheManager::Clear()
	{
		m_pImpl->Clear();
	}

	/*void CacheManager::Dump()
	{
		m_pImpl->Dump();
	}*/

	CacheSnapshot::Ptr CacheManager::CreateSnapshot()
	{
		return m_pImpl->CreateSnapshot();
	}

	void CacheManager::Load()
	{
		m_pImpl->Load();
	}
}
