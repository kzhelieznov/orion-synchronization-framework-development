//------------------------------------------------------------
// Name: CacheSnapshot.h
//
// Description: Header for CacheSnapshot class
// Copyright (c) 2026, Leica Geosystems.  All rights reserved.
//------------------------------------------------------------
#ifndef __HEXAGON_ORION_CLOUD_CACHE_SNAPSHOT_H__
#define __HEXAGON_ORION_CLOUD_CACHE_SNAPSHOT_H__

#include "Base/Uuid.h"
#include <memory>

namespace Hexagon::Orion::Cloud::Model
{
	class CacheStorage;
	class CloudObject;

	class CacheSnapshot
	{
	public:
		friend CacheStorage;

		using Ptr = std::shared_ptr<CacheSnapshot>;
		virtual ~CacheSnapshot();

		std::shared_ptr<CloudObject> LookUp(const Base::Uuid &objectId) const;
		std::shared_ptr<CloudObject> LookUpByRemoteId(const Base::Uuid &remoteId) const;
		Base::Uuid GetLocalIdByRemoteId(const Base::Uuid &remoteId) const;

	private:
		static CacheSnapshot::Ptr Create(std::shared_ptr<CacheStorage> storage);

		CacheSnapshot(std::shared_ptr<CacheStorage> storage);

		struct Impl;
		std::unique_ptr<Impl> m_pImpl;
	};
} // namespace Hexagon::Orion::Cloud::Model

#endif // __HEXAGON_ORION_CLOUD_CACHE_SNAPSHOT_H__
