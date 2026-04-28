//------------------------------------------------------------
// Name: SetupSyncStrategy.h
//
// Description: Header for SetupSyncStrategy class
// Copyright (c) 2025, Leica Geosystems.  All rights reserved.
//------------------------------------------------------------
#ifndef __HEXAGON_ORION_SYNC_SETUP_SYNC_STRATEGY_H__
#define __HEXAGON_ORION_SYNC_SETUP_SYNC_STRATEGY_H__

#include "Sync/Strategy/SyncStrategy.h"

#include <memory>

namespace Hexagon::Orion::Sync
{
	class SyncTransaction;
	class TransactionSetup;

	class SetupSyncStrategy : public SyncStrategy
	{
	public:
		using Ptr = std::shared_ptr<SetupSyncStrategy>;
		virtual ~SetupSyncStrategy();

		static Ptr Create(std::shared_ptr<TransactionSetup> transactionSetup);

		void Sync(SyncTransaction &transaction, const SyncSettings &settings) override;

	private:
		SetupSyncStrategy(std::shared_ptr<TransactionSetup> transactionSetup);
		SetupSyncStrategy(const SetupSyncStrategy&) = delete;
		SetupSyncStrategy &operator=(const SetupSyncStrategy&) = delete;

		struct Impl;
		std::unique_ptr<Impl> m_pImpl;
	};
}

#endif // __HEXAGON_ORION_SYNC_SETUP_SYNC_STRATEGY_H__
