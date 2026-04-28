//------------------------------------------------------------
// Name: CacheStorage.h
//
// Description: CacheStorage class header
// Copyright (c) 2025, Leica Geosystems.  All rights reserved.
//------------------------------------------------------------

#ifndef __HEXAGON_ORION_CLOUD_MODEL_CACHE_STORAGE_H__
#define __HEXAGON_ORION_CLOUD_MODEL_CACHE_STORAGE_H__

#include "Base/Uuid.h"
#include "Cloud/Model/CacheSnapshot.h"
#include "DataModel/DataTypes.h"

#include <filesystem>
#include <memory>
#include <vector>

namespace Hexagon::Orion::Cloud::Model
{
	class CloudObject;
	class ReadOnlyAccess;
	class TransactionAccess;

	class CacheStorage
	{
	public:
		friend class ReadOnlyAccess;
		friend class TransactionAccess;
		friend class CacheSnapshot;

		using Ptr = std::shared_ptr<CacheStorage>;

		static Ptr Create();

		CacheStorage();
		virtual ~CacheStorage();

	protected:
		std::shared_ptr<CloudObject> LookUp(const Base::Uuid &objectId) const;
		std::shared_ptr<CloudObject> LookUpByRemoteId(const Base::Uuid &remoteId) const;
		Base::Uuid GetLocalIdByRemoteId(const Base::Uuid &remoteId) const;

		void Store(std::shared_ptr<CloudObject> object);
		void Erase(const Base::Uuid &objectId);
		//void BulkUpdate(const std::vector<std::shared_ptr<CloudObject>> &objects);
		void Clear();

		void Dump() const;
		void Load();

		CacheSnapshot::Ptr CreateSnapshot() const;

	private:
		struct Impl;
		std::unique_ptr<Impl> m_pImpl;
	};
}

#endif // __HEXAGON_ORION_CLOUD_MODEL_CACHE_STORAGE_H__
