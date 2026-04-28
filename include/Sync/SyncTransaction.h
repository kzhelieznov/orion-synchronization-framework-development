//------------------------------------------------------------
// Name: SyncTransaction.h
//
// Description: Header for SyncTransaction class
// Copyright (c) 2025, Leica Geosystems.  All rights reserved.
//------------------------------------------------------------
#ifndef __HEXAGON_ORION_SYNC_SYNC_TRANSACTION_H__
#define __HEXAGON_ORION_SYNC_SYNC_TRANSACTION_H__

#include "Base/Uuid.h"
#include "Cloud/Model/CloudObject.h"
#include "Sync/Strategy/SyncStrategy.h"
#include "Sync/SyncTask.h"
#include "Sync/TransactionObject/TransactionBundle.h"
#include "Sync/TransactionObject/TransactionJob.h"
#include "Sync/TransactionObject/TransactionSetup.h"

#include <memory>

namespace Hexagon::Orion::Sync
{
	class SyncTransaction
	{
	public:
		using Ptr = std::shared_ptr<SyncTransaction>;
		virtual ~SyncTransaction();

		static Ptr Create();

		void Begin();
		void Process(SyncSettings &syncSettings);
		void Commit();
		void Rollback();

		void AddObjectsToCloudTransaction(Cloud::Model::CloudObject::Ptr object);
		void UpdateObjectInTransaction(Cloud::Model::CloudObject::Ptr object);

		void AddDownloadTask(SyncTask::Ptr task);
		void AddUploadTask(SyncTask::Ptr task);

		void AddSyncStrategy(SyncStrategy::Ptr syncStrategy);

		TransactionJob::Ptr GetRootTransactionJob() const;
		TransactionObject::Ptr GetTransactionObjectByAnyId(const Base::Uuid &objectId) const;

		TransactionBundle::Ptr CreateNewTransactionBundle(TransactionJob::Ptr transactionParentJob);

	private:
		SyncTransaction();
		SyncTransaction(const SyncTransaction&) = delete;
		SyncTransaction &operator=(const SyncTransaction&) = delete;

		struct Impl;
		std::unique_ptr<Impl> m_pImpl;
	};
}

#endif // __HEXAGON_ORION_SYNC_SYNC_TRANSACTION_H__
