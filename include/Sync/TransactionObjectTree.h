//------------------------------------------------------------
// Name: TransactionObjectTree.h
//
// Description: Header for TransactionObjectTree class
// Copyright (c) 2026, Leica Geosystems.  All rights reserved.
//------------------------------------------------------------
#ifndef __HEXAGON_ORION_SYNC_TRANSACTION_OBJECT_TREE_H__
#define __HEXAGON_ORION_SYNC_TRANSACTION_OBJECT_TREE_H__

#include "Sync/TransactionObject/TransactionBundle.h"
#include "Sync/TransactionObject/TransactionJob.h"
#include "Sync/TransactionObject/TransactionSetup.h"

#include <memory>

namespace Hexagon::Orion::Sync
{
	class SyncTransaction;

	class TransactionObjectTree
	{
	public:
		using Ptr = std::unique_ptr<TransactionObjectTree>;

		~TransactionObjectTree();

		static Ptr Create(SyncTransaction &transaction);

		[[nodiscard]] TransactionJob::Ptr GetRootTransactionJob() const;
		[[nodiscard]] TransactionObject::Ptr GetTransactionObjectByAnyId(const Base::Uuid &objectId);

		void ProcessObjectActions(SyncTransaction &transaction);

		TransactionBundle::Ptr CreateNewTransactionBundle(SyncTransaction &transaction, TransactionJob::Ptr transactionParentJob);

	private:
		TransactionObjectTree(SyncTransaction &transaction);
		TransactionObjectTree(const TransactionObjectTree &) = delete;
		TransactionObjectTree &operator=(const TransactionObjectTree &) = delete;

		struct Impl;
		std::unique_ptr<Impl> m_pImpl;
	};
}

#endif // __HEXAGON_ORION_SYNC_TRANSACTION_OBJECT_TREE_H__
