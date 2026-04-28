//------------------------------------------------------------
// Name: SyncCloudTransaction.h
//
// Description: Header for SyncCloudTransaction class
// Copyright (c) 2025, Leica Geosystems.  All rights reserved.
//------------------------------------------------------------
#ifndef __HEXAGON_ORION_SYNC_SYNC_CLOUD_TRANSACTION_H__
#define __HEXAGON_ORION_SYNC_SYNC_CLOUD_TRANSACTION_H__

#include "Cloud/Model/CloudObject.h"

#include <memory>

namespace Hexagon::Orion::Sync
{
	class SyncCloudTransaction
	{
	public:
		using Ptr = std::shared_ptr<SyncCloudTransaction>;
		virtual ~SyncCloudTransaction();

		static Ptr Create();

		void Begin();
		void Commit();
		void Rollback();
		void AddObjectsToCloudTransaction(Cloud::Model::CloudObject::Ptr object);
		void UpdateObjectInTransaction(Cloud::Model::CloudObject::Ptr object);
	private:
		SyncCloudTransaction();
		SyncCloudTransaction(const SyncCloudTransaction&) = delete;
		SyncCloudTransaction &operator=(const SyncCloudTransaction&) = delete;

		struct Impl;
		std::unique_ptr<Impl> m_pImpl;
	};
}

#endif // __HEXAGON_ORION_SYNC_SYNC_CLOUD_TRANSACTION_H__
