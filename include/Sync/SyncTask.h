//------------------------------------------------------------
// Name: SyncTask.h
//
// Description: Header for SyncTask class
// Copyright (c) 2025, Leica Geosystems.  All rights reserved.
//------------------------------------------------------------

#ifndef __HEXAGON_ORION_SYNC_SYNC_TASK_H__
#define __HEXAGON_ORION_SYNC_SYNC_TASK_H__

#include "Base/Task.h"
#include "Base/Uuid.h"
#include <memory>
#include <functional>

namespace Hexagon::Orion::Sync
{
	class SyncTask : public Base::Task
	{
	public:
		using Ptr = std::shared_ptr<SyncTask>;
		~SyncTask();

		const Base::Uuid &GetRelatedObjectId() const;
		void SetPostMortemCallback(std::function<void(const Base::Uuid &)> postMortemCallback);

	protected:
		SyncTask(const Base::Uuid &relatedObjectId, int priority);
	private:
		SyncTask(const SyncTask &) = delete;
		SyncTask &operator=(const SyncTask &) = delete;

		struct Impl;
		std::unique_ptr<Impl> m_pImpl;
	};
}

#endif // __HEXAGON_ORION_SYNC_SYNC_TASK_H__
