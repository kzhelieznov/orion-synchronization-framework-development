//------------------------------------------------------------
// Name: TransactionAccess.cpp
//
// Description: TransactionAccess class implementation
// Copyright (c) 2025, Leica Geosystems.  All rights reserved.
//------------------------------------------------------------

#include "Cloud/Model/CloudObject.h"
#include "Cloud/Model/CacheStorage.h"
#include "Cloud/Model/TransactionAccess.h"

#include <unordered_set>

namespace Hexagon::Orion::Cloud::Model
{
	struct TransactionAccess::Impl
	{
		Impl(CacheStorage::Ptr storage) : m_storage(storage)
		{
		}


		std::shared_ptr<CloudObject> LookUp(const Base::Uuid &objectId) const
		{
			auto it = m_objects.find(objectId);
			if (it != m_objects.end())
			{
				return it->second;
			}
			return m_storage->LookUp(objectId);
		}

		std::shared_ptr<CloudObject> LookUpByRemoteId(const Base::Uuid &objectId) const
		{
			auto it = m_remoteToLocalIdMap.find(objectId);
			if (it != m_remoteToLocalIdMap.end())
			{
				return LookUp(it->second);
			}
			return m_storage->LookUpByRemoteId(objectId);
		}

		Base::Uuid GetLocalIdByRemoteId(const Base::Uuid &remoteId) const
		{
			auto it = m_remoteToLocalIdMap.find(remoteId);
			if (it != m_remoteToLocalIdMap.end())
			{
				return it->second;
			}
			return m_storage->GetLocalIdByRemoteId(remoteId);
		}

		void Store(std::shared_ptr<CloudObject> object)
		{
			m_objects[object->GetLocalId()] = object;
			if (!object->GetId().IsNull())
			{
				m_remoteToLocalIdMap[object->GetId()] = object->GetLocalId();
			}
			if (!object->GetOriginalId().IsNull())
			{
				m_remoteToLocalIdMap[object->GetOriginalId()] = object->GetLocalId();
			}
			for (const auto &[owner, remoteId] : object->GetRemoteIds())
			{
				if (!remoteId.IsNull())
				{
					m_remoteToLocalIdMap[remoteId] = object->GetLocalId();
				}
			}
		}

		void Erase(const Base::Uuid &objectId)
		{
			m_erasedObjects.insert(objectId);
		}

		void BulkUpdate(const std::vector<std::shared_ptr<CloudObject>> &objects)
		{
			for (const auto &object : objects)
			{
				Store(object);
			}
		}

		void Clear()
		{
			m_objects.clear();
			m_remoteToLocalIdMap.clear();
			m_storage->Clear();
		}

		void Merge()
		{
			for (const auto &[objectId, object] : m_objects)
			{
				m_storage->Store(object);
			}
			for (const auto &objectId : m_erasedObjects)
			{
				m_storage->Erase(objectId);
			}
		}

		void Dump() const
		{
			m_storage->Dump();
		}

		void Load()
		{
			m_storage->Load();
		}

		CacheSnapshot::Ptr CreateSnapshot() const
		{
			return m_storage->CreateSnapshot();
		}

	private:
		CacheStorage::Ptr m_storage;
		std::unordered_map<Base::Uuid, std::shared_ptr<CloudObject>> m_objects;
		std::unordered_map<Base::Uuid, Base::Uuid> m_remoteToLocalIdMap;
		std::unordered_set<Base::Uuid> m_erasedObjects;
	};

	TransactionAccess::TransactionAccess(CacheStorage::Ptr storage)
		: m_pImpl(std::make_unique<Impl>(storage))
	{
	}

	TransactionAccess::~TransactionAccess() = default;

	TransactionAccess::Ptr TransactionAccess::Create(CacheStorage::Ptr storage)
	{
		return Ptr(new TransactionAccess(storage));
	}

	std::shared_ptr<CloudObject> TransactionAccess::LookUp(const Base::Uuid &objectId) const
	{
		return m_pImpl->LookUp(objectId);
	}

	std::shared_ptr<CloudObject> TransactionAccess::LookUpByRemoteId(const Base::Uuid &objectId) const
	{
		return m_pImpl->LookUpByRemoteId(objectId);
	}

	Base::Uuid TransactionAccess::GetLocalIdByRemoteId(const Base::Uuid &remoteId) const
	{
		return m_pImpl->GetLocalIdByRemoteId(remoteId);
	}

	void TransactionAccess::Store(std::shared_ptr<CloudObject> object)
	{
		m_pImpl->Store(object);
	}

	void TransactionAccess::Erase(const Base::Uuid &objectId)
	{
		m_pImpl->Erase(objectId);
	}

	void TransactionAccess::BulkUpdate(const std::vector<std::shared_ptr<CloudObject>> &objects)
	{
		m_pImpl->BulkUpdate(objects);
	}

	void TransactionAccess::Clear()
	{
		m_pImpl->Clear();
	}

	void TransactionAccess::Merge()
	{
		m_pImpl->Merge();
	}

	void TransactionAccess::Dump() const
	{
		m_pImpl->Dump();
	}

	void TransactionAccess::Load()
	{
		m_pImpl->Load();
	}

	CacheSnapshot::Ptr TransactionAccess::CreateSnapshot() const
	{
		return m_pImpl->CreateSnapshot();
	}
}
