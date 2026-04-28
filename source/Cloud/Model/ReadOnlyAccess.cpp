//------------------------------------------------------------
// Name: ReadOnlyAccess.cpp
//
// Description: ReadOnlyAccess class implementation
// Copyright (c) 2025, Leica Geosystems.  All rights reserved.
//------------------------------------------------------------

#include <Base/Logger.h>
#include "Cloud/Model/ReadOnlyAccess.h"
#include "Cloud/Model/CacheSnapshot.h"
#include "Cloud/Model/CacheStorage.h"

namespace Hexagon::Orion::Cloud::Model
{
	struct ReadOnlyAccess::Impl
	{
		Impl(CacheStorage::Ptr storage) : m_storage(storage)
		{
		}

		std::shared_ptr<CloudObject> LookUp(const Base::Uuid &objectId) const
		{
			return m_storage->LookUp(objectId);
		}

		std::shared_ptr<CloudObject> LookUpByRemoteId(const Base::Uuid &objectId) const
		{
			return m_storage->LookUpByRemoteId(objectId);
		}

		Base::Uuid GetLocalIdByRemoteId(const Base::Uuid &remoteId) const
		{
			return m_storage->GetLocalIdByRemoteId(remoteId);
		}

		void Store(std::shared_ptr<CloudObject> object)
		{
			Base::Logger::Log(Base::LogLevel::Warning, "[ReadOnlyAccess] Store operation is not permitted.");
		}

		void Erase(const Base::Uuid &objectId)
		{
			Base::Logger::Log(Base::LogLevel::Warning, "[ReadOnlyAccess] Erase operation is not permitted.");
		}

		void BulkUpdate(const std::vector<std::shared_ptr<CloudObject>> &objects)
		{
			Base::Logger::Log(Base::LogLevel::Warning, "[ReadOnlyAccess] BulkUpdate operation is not permitted.");
		}

		void Clear()
		{
			Base::Logger::Log(Base::LogLevel::Warning, "[ReadOnlyAccess] Clear operation is not permitted.");
		}

		void Merge()
		{
			Base::Logger::Log(Base::LogLevel::Warning, "[ReadOnlyAccess] Merge operation is not supported.");
		}

		void Dump() const
		{
			m_storage->Dump();
		}

		void Load()
		{
			Base::Logger::Log(Base::LogLevel::Warning, "[ReadOnlyAccess] Load operation is not permitted.");
			throw std::runtime_error("Load operation is not permitted in ReadOnlyAccess");
		}

		CacheSnapshot::Ptr CreateSnapshot() const
		{
			return m_storage->CreateSnapshot();
		}

	private:
		CacheStorage::Ptr m_storage;
	};

	ReadOnlyAccess::ReadOnlyAccess(CacheStorage::Ptr storage)
		: m_pImpl(std::make_unique<Impl>(storage))
	{
	}

	ReadOnlyAccess::~ReadOnlyAccess() = default;

	ReadOnlyAccess::Ptr ReadOnlyAccess::Create(CacheStorage::Ptr storage)
	{
		return Ptr(new ReadOnlyAccess(storage));
	}

	std::shared_ptr<CloudObject> ReadOnlyAccess::LookUp(const Base::Uuid &objectId) const
	{
		return m_pImpl->LookUp(objectId);
	}

	std::shared_ptr<CloudObject> ReadOnlyAccess::LookUpByRemoteId(const Base::Uuid &objectId) const
	{
		return m_pImpl->LookUpByRemoteId(objectId);
	}

	Base::Uuid ReadOnlyAccess::GetLocalIdByRemoteId(const Base::Uuid &remoteId) const
	{
		return m_pImpl->GetLocalIdByRemoteId(remoteId);
	}

	void ReadOnlyAccess::Store(std::shared_ptr<CloudObject> object)
	{
		m_pImpl->Store(object);
	}

	void ReadOnlyAccess::Erase(const Base::Uuid &objectId)
	{
		m_pImpl->Erase(objectId);
	}

	void ReadOnlyAccess::BulkUpdate(const std::vector<std::shared_ptr<CloudObject>> &objects)
	{
		m_pImpl->BulkUpdate(objects);
	}

	void ReadOnlyAccess::Clear()
	{
		m_pImpl->Clear();
	}

	void ReadOnlyAccess::Merge()
	{
		m_pImpl->Merge();
	}

	void ReadOnlyAccess::Dump() const
	{
		m_pImpl->Dump();
	}

	void ReadOnlyAccess::Load()
	{
		m_pImpl->Load();
	}

	CacheSnapshot::Ptr ReadOnlyAccess::CreateSnapshot() const
	{
		return m_pImpl->CreateSnapshot();
	}
}
