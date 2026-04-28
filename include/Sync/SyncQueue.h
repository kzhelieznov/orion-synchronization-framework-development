//------------------------------------------------------------
// Name: SyncQueue.h
//
// Description: Header for SyncQueue class
// Copyright (c) 2025, Leica Geosystems.  All rights reserved.
//------------------------------------------------------------

#ifndef __HEXAGON_ORION_SYNC_SYNC_QUEUE_H__
#define __HEXAGON_ORION_SYNC_SYNC_QUEUE_H__

#include "Base/Uuid.h"
#include "SyncTask.h"
#include <memory>

namespace Hexagon::Orion::Sync
{
	class SyncQueue
	{
	public:
		using Ptr = std::shared_ptr<SyncQueue>;
		~SyncQueue();

		static Ptr Create(const std::string &name);

		bool ContainsTaskForObject(const Base::Uuid &objectId) const;
		void Enqueue(SyncTask::Ptr task);
		void Cancel();
		void Wait();

	private:
		SyncQueue(const SyncQueue &) = delete;
		SyncQueue &operator=(const SyncQueue &) = delete;
		SyncQueue(const std::string &name);

		struct Impl;
		std::unique_ptr<Impl> m_pImpl;
	};
}

#endif // __HEXAGON_ORION_SYNC_SYNC_QUEUE_H__
