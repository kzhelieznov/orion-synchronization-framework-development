//------------------------------------------------------------
// Name: SyncManager.h
//
// Description: Header for SyncManager class
// Copyright (c) 2025, Leica Geosystems.  All rights reserved.
//------------------------------------------------------------

#ifndef __HEXAGON_ORION_SYNC_SYNC_MANAGER_H__
#define __HEXAGON_ORION_SYNC_SYNC_MANAGER_H__

#include "Event/Event.h"
#include "Cloud/Model/CloudObject.h"
#include "SyncSettings.h"
#include "SyncState.h"
#include "SyncTask.h"
#include <memory>

namespace Hexagon::Orion::Sync
{
	class SyncManager
	{
	public:
		using Ptr = std::unique_ptr<SyncManager>;
		~SyncManager();

		static Ptr Create();

		void Init(SyncSettings::Ptr settings);
		void DeInit();

		bool HasTaskInQueue(const Base::Uuid &relatedObjectId) const;
		void AddDownloadTask(SyncTask::Ptr task);
		void AddUploadTask(SyncTask::Ptr task);
		void UpdateObject(Cloud::Model::CloudObject::Ptr object);
		SyncState GetSyncState() const;
		void WaitForQueues();
		void NotifyDataModified();

		Event::Event<SyncManager, void()> NewData;
	private:
		SyncManager();
		SyncManager(const SyncManager&) = delete;
		SyncManager &operator=(const SyncManager&) = delete;

		struct Impl;
		std::unique_ptr<Impl> m_pImpl;
	};
}

#endif //__HEXAGON_ORION_SYNC_SYNC_MANAGER_H__
