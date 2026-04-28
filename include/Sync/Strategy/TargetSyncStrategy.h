//------------------------------------------------------------
// Name: TargetSyncStrategy.h
//
// Description: Header for TargetSyncStrategy class
// Copyright (c) 2026, Leica Geosystems.  All rights reserved.
//------------------------------------------------------------

#ifndef __HEXAGON_ORION_SYNC_TARGET_SYNC_STRATEGY_H__
#define __HEXAGON_ORION_SYNC_TARGET_SYNC_STRATEGY_H__

#include "Sync/Strategy/SyncStrategy.h"

#include <memory>

namespace Hexagon::Orion::Sync
{
	class SyncTransaction;
	class TransactionSetup;

	class TargetSyncStrategy : public SyncStrategy
	{
	public:
		using Ptr = std::shared_ptr<TargetSyncStrategy>;
		virtual ~TargetSyncStrategy();

		static Ptr Create(std::shared_ptr<TransactionSetup> transactionSetup);

		void Sync(SyncTransaction &transaction, const SyncSettings &settings) override;

	private:
		TargetSyncStrategy(std::shared_ptr<TransactionSetup> transactionSetup);
		TargetSyncStrategy(const TargetSyncStrategy&) = delete;
		TargetSyncStrategy &operator=(const TargetSyncStrategy&) = delete;

		struct Impl;
		std::unique_ptr<Impl> m_pImpl;
	};
}

#endif // __HEXAGON_ORION_SYNC_TARGET_SYNC_STRATEGY_H__
