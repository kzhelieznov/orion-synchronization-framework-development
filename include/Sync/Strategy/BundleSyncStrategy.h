//------------------------------------------------------------
// Name: BundleSyncStrategy.h
//
// Description: Header for BundleSyncStrategy class
// Copyright (c) 2025, Leica Geosystems.  All rights reserved.
//------------------------------------------------------------
#ifndef __HEXAGON_ORION_SYNC_BUNDLE_SYNC_STRATEGY_H__
#define __HEXAGON_ORION_SYNC_BUNDLE_SYNC_STRATEGY_H__

#include "Sync/Strategy/SyncStrategy.h"

#include <memory>

namespace Hexagon::Orion::Sync
{
	class SyncTransaction;
	class TransactionBundle;

	class BundleSyncStrategy : public SyncStrategy
	{
	public:
		using Ptr = std::shared_ptr<BundleSyncStrategy>;
		virtual ~BundleSyncStrategy();

		static Ptr Create(std::shared_ptr<TransactionBundle> transactionBundle);

		void Sync(SyncTransaction &transaction, const SyncSettings &settings) override;

	private:
		BundleSyncStrategy(std::shared_ptr<TransactionBundle> transactionBundle);
		BundleSyncStrategy(const BundleSyncStrategy&) = delete;
		BundleSyncStrategy &operator=(const BundleSyncStrategy&) = delete;

		struct Impl;
		std::unique_ptr<Impl> m_pImpl;
	};
}

#endif // __HEXAGON_ORION_SYNC_BUNDLE_SYNC_STRATEGY_H__
