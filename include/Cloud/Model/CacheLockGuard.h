//------------------------------------------------------------
// Name: CacheLockGuard.h
//
// Description: CacheLockGuard class header
// Copyright (c) 2025, Leica Geosystems.  All rights reserved.
//------------------------------------------------------------

#ifndef __HEXAGON_ORION_CLOUD_MODEL_CACHE_LOCK_GUARD_H__
#define __HEXAGON_ORION_CLOUD_MODEL_CACHE_LOCK_GUARD_H__

#include "Cloud/Model/CacheManager.h"
#include "SynchronizationFramework.h"

namespace Hexagon::Orion::Cloud::Model
{
	class CacheLockGuard
	{
	public:
		CacheLockGuard()
			: m_locked(false)
		{
			auto &framework = SynchronizationFramework::GetInstance();
			auto &cacheManager = framework.GetCacheManager();
			cacheManager.Lock();
			m_locked = true;
		}

		~CacheLockGuard()
		{
			if (m_locked)
			{
				auto &framework = SynchronizationFramework::GetInstance();
				auto &cacheManager = framework.GetCacheManager();
				cacheManager.Unlock(false);
			}
		}

		void Unlock(bool commit)
		{
			if (m_locked)
			{
				auto &framework = SynchronizationFramework::GetInstance();
				auto &cacheManager = framework.GetCacheManager();
				cacheManager.Unlock(commit);
				m_locked = false;
			}
		}

	private:
		bool m_locked;
	};
}

#endif // __HEXAGON_ORION_CLOUD_MODEL_CACHE_LOCK_GUARD_H__
