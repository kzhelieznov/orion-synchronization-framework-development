//------------------------------------------------------------
// Name: ScanSyncStrategy.h
//
// Description: Header for ScanSyncStrategy class
// Copyright (c) 2025, Leica Geosystems.  All rights reserved.
//------------------------------------------------------------
#ifndef __HEXAGON_ORION_SYNC_SCAN_SYNC_STRATEGY_H__
#define __HEXAGON_ORION_SYNC_SCAN_SYNC_STRATEGY_H__

#include "Sync/Strategy/SyncStrategy.h"

#include <memory>

namespace Hexagon::Orion::Sync
{
	class SyncTransaction;
	class TransactionScan;

	class ScanSyncStrategy : public SyncStrategy
	{
	public:
		using Ptr = std::shared_ptr<ScanSyncStrategy>;
		virtual ~ScanSyncStrategy();

		static Ptr Create(std::shared_ptr<TransactionScan> transactionScan);

		void Sync(SyncTransaction &transaction, const SyncSettings &settings) override;
	private:
		ScanSyncStrategy(std::shared_ptr<TransactionScan> transactionScan);
		ScanSyncStrategy(const ScanSyncStrategy&) = delete;
		ScanSyncStrategy &operator=(const ScanSyncStrategy&) = delete;

		struct Impl;
		std::unique_ptr<Impl> m_pImpl;
	};
}

#endif // __HEXAGON_ORION_SYNC_SCAN_SYNC_STRATEGY_H__
