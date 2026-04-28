//------------------------------------------------------------
// Name: CacheManager.h
//
// Description: Header for CacheManager class
// Copyright (c) 2025, Leica Geosystems.  All rights reserved.
//------------------------------------------------------------
#ifndef __HEXAGON_ORION_CLOUD_CACHE_MANAGER_H__
#define __HEXAGON_ORION_CLOUD_CACHE_MANAGER_H__

#include "Base/Uuid.h"
#include "Cloud/Model/CacheSnapshot.h"
#include "Cloud/Model/CacheStorage.h"
#include "DataModel/DataTypes.h"
#include "ICacheAccess.h"

#include <filesystem>
#include <functional>
#include <memory>
#include <unordered_map>
#include <vector>

namespace Hexagon::Orion::Cloud::Model
{
	class CloudObject;

	class CacheManager
	{
	public:
		using Ptr = std::unique_ptr<CacheManager>;
		virtual ~CacheManager();

		static Ptr Create();

		void Lock();
		void Unlock(bool doMerge = false);

		//void Dump();
		void Load();

		void Clear();

		std::shared_ptr<CloudObject> LookUp(const Base::Uuid &objectId);
		std::shared_ptr<CloudObject> LookUpByRemoteId(const Base::Uuid &objectId);
		Base::Uuid GetLocalIdByRemoteId(const Base::Uuid &remoteId);
		void Store(std::shared_ptr<CloudObject> object);
		void Erase(const Base::Uuid &objectId);
		void BulkUpdate(const std::vector<std::shared_ptr<CloudObject>> &objects);
		CacheSnapshot::Ptr CreateSnapshot();

	private:
		CacheManager();
		CacheManager(const CacheManager&) = delete;
		CacheManager &operator=(const CacheManager&) = delete;

		struct Impl;
		std::unique_ptr<Impl> m_pImpl;
	};
}

#endif // __HEXAGON_ORION_CLOUD_CACHE_MANAGER_H__
