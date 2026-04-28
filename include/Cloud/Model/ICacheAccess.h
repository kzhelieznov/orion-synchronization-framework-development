//------------------------------------------------------------
// Name: ICacheAccess.h
//
// Description: Interface for cache access helpers used by CloudModelCache
// Copyright (c) 2025, Leica Geosystems.  All rights reserved.
//------------------------------------------------------------
#ifndef __HEXAGON_ORION_CLOUD_MODEL_I_CACHE_ACCESS_H__
#define __HEXAGON_ORION_CLOUD_MODEL_I_CACHE_ACCESS_H__

#include "Base/Uuid.h"

#include <memory>
#include <vector>

namespace Hexagon::Orion::Cloud::Model
{
	class CloudObject;
	class CacheSnapshot;

	class ICacheAccess
	{
	public:
		using Ptr = std::shared_ptr<ICacheAccess>;

		virtual ~ICacheAccess() = default;

		virtual std::shared_ptr<CloudObject> LookUp(const Base::Uuid &objectId) const = 0;
		virtual std::shared_ptr<CloudObject> LookUpByRemoteId(const Base::Uuid &objectId) const = 0;
		virtual Base::Uuid GetLocalIdByRemoteId(const Base::Uuid &remoteId) const = 0;
		virtual void Store(std::shared_ptr<CloudObject> object) = 0;
		virtual void Erase(const Base::Uuid &objectId) = 0;
		virtual void BulkUpdate(const std::vector<std::shared_ptr<CloudObject>> &objects) = 0;
		virtual void Clear() = 0;
		virtual void Merge() = 0;
		virtual void Dump() const = 0;
		virtual void Load() = 0;
		virtual std::shared_ptr<CacheSnapshot> CreateSnapshot() const = 0;
	};
}

#endif // __HEXAGON_ORION_CLOUD_MODEL_I_CACHE_ACCESS_H__
