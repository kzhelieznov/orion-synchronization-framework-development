//------------------------------------------------------------
// Name: ReadOnlyAccess.h
//
// Description: ReadOnlyAccess class header
// Copyright (c) 2025, Leica Geosystems.  All rights reserved.
//------------------------------------------------------------
#ifndef __HEXAGON_ORION_CLOUD_MODEL_READ_ONLY_ACCESS_H__
#define __HEXAGON_ORION_CLOUD_MODEL_READ_ONLY_ACCESS_H__

#include "Cloud/Model/ICacheAccess.h"

#include <memory>

namespace Hexagon::Orion::Cloud::Model
{
	class CacheStorage;
	class CacheSnapshot;

	class ReadOnlyAccess : public ICacheAccess
	{
	public:
		using Ptr = std::shared_ptr<ReadOnlyAccess>;

		static Ptr Create(std::shared_ptr<CacheStorage> storage);

		virtual ~ReadOnlyAccess();

		std::shared_ptr<CloudObject> LookUp(const Base::Uuid &objectId) const override;
		std::shared_ptr<CloudObject> LookUpByRemoteId(const Base::Uuid &objectId) const override;
		Base::Uuid GetLocalIdByRemoteId(const Base::Uuid &remoteId) const override;
		void Store(std::shared_ptr<CloudObject> object) override;
		void Erase(const Base::Uuid &objectId) override;
		void BulkUpdate(const std::vector<std::shared_ptr<CloudObject>> &objects) override;
		void Clear() override;
		void Merge() override;
		void Dump() const override;
		void Load() override;
		std::shared_ptr<CacheSnapshot> CreateSnapshot() const override;

	private:
		ReadOnlyAccess(std::shared_ptr<CacheStorage> storage);
		ReadOnlyAccess(const ReadOnlyAccess&) = delete;
		ReadOnlyAccess &operator=(const ReadOnlyAccess&) = delete;

		struct Impl;
		std::unique_ptr<Impl> m_pImpl;
	};
}

#endif // __HEXAGON_ORION_CLOUD_MODEL_READ_ONLY_ACCESS_H__
