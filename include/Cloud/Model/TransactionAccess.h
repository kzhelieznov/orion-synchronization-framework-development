//------------------------------------------------------------
// Name: TransactionAccess.h
//
// Description: TransactionAccess class header
// Copyright (c) 2025, Leica Geosystems.  All rights reserved.
//------------------------------------------------------------
#ifndef __HEXAGON_ORION_CLOUD_MODEL_TRANSACTION_ACCESS_H__
#define __HEXAGON_ORION_CLOUD_MODEL_TRANSACTION_ACCESS_H__

#include "Cloud/Model/ICacheAccess.h"

#include <memory>

namespace Hexagon::Orion::Cloud::Model
{
	class CacheStorage;
	class CacheSnapshot;

	class TransactionAccess : public ICacheAccess
	{
	public:
		using Ptr = std::shared_ptr<TransactionAccess>;

		static Ptr Create(std::shared_ptr<CacheStorage> storage);

		virtual ~TransactionAccess();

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
		TransactionAccess(std::shared_ptr<CacheStorage> storage);
		TransactionAccess(const TransactionAccess&) = delete;
		TransactionAccess &operator=(const TransactionAccess&) = delete;

		struct Impl;
		std::unique_ptr<Impl> m_pImpl;
	};
}

#endif // __HEXAGON_ORION_CLOUD_MODEL_TRANSACTION_ACCESS_H__
