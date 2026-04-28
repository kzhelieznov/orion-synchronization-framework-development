//------------------------------------------------------------
// Name: SyncThread.h
//
// Description: Header for SyncThread class
// Copyright (c) 2025, Leica Geosystems.  All rights reserved.
//------------------------------------------------------------

#ifndef __HEXAGON_ORION_SYNC_SYNC_THREAD_H__
#define __HEXAGON_ORION_SYNC_SYNC_THREAD_H__

#include "Cloud/Model/CloudObject.h"
#include "SyncSettings.h"
#include "SyncState.h"
#include <memory>

namespace Hexagon::Orion::Sync
{
	class SyncThread
	{
	public:
		using Ptr = std::shared_ptr<SyncThread>;
		~SyncThread();

		static Ptr Create();

		void UpdateObject(Cloud::Model::CloudObject::Ptr object);
		void OnSourceConnected();
		void OnSourceDisconnected();
		void OnDataModified();
		void Start(SyncSettings::Ptr settings);;
		void Stop();
		SyncState GetSyncState() const;
	private:
		SyncThread(const SyncThread &) = delete;
		SyncThread &operator=(const SyncThread &) = delete;
		SyncThread();

		struct Impl;
		std::unique_ptr<Impl> m_pImpl;
	};
}

#endif // __HEXAGON_ORION_SYNC_SYNC_THREAD_H__
