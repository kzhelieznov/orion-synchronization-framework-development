//------------------------------------------------------------
// Name: JobSyncStrategy.h
//
// Description: Header for JobSyncStrategy class
// Copyright (c) 2025, Leica Geosystems.  All rights reserved.
//------------------------------------------------------------
#ifndef __HEXAGON_ORION_SYNC_JOB_SYNC_STRATEGY_H__
#define __HEXAGON_ORION_SYNC_JOB_SYNC_STRATEGY_H__

#include "Sync/Strategy/SyncStrategy.h"

#include <memory>

namespace Hexagon::Orion::Cloud::Model
{
	class CloudJob;
	class CacheSnapshot;
}

namespace Hexagon::Orion::Sync
{
	class SyncTransaction;
	class TransactionJob;

	class JobSyncStrategy : public SyncStrategy
	{
	public:
		using Ptr = std::shared_ptr<JobSyncStrategy>;
		virtual ~JobSyncStrategy();

		static JobSyncStrategy::Ptr Create(std::shared_ptr<TransactionJob> transactionJob);

		void Sync(SyncTransaction &transaction, const SyncSettings &settings) override;
	private:
		JobSyncStrategy(std::shared_ptr<TransactionJob> transactionJob);
		JobSyncStrategy(const JobSyncStrategy&) = delete;
		JobSyncStrategy &operator=(const JobSyncStrategy&) = delete;

		struct Impl;
		std::unique_ptr<Impl> m_pImpl;
	};
}

#endif // __HEXAGON_ORION_SYNC_JOB_SYNC_STRATEGY_H__
