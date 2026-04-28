//------------------------------------------------------------
// Name: SyncStrategy.h
//
// Description: Header for SyncStrategy class
// Copyright (c) 2025, Leica Geosystems.  All rights reserved.
//------------------------------------------------------------
#ifndef __HEXAGON_ORION_SYNC_SYNC_STRATEGY_H__
#define __HEXAGON_ORION_SYNC_SYNC_STRATEGY_H__

#include <memory>

namespace Hexagon::Orion::Sync
{
	class SyncSettings;
	class SyncTransaction;
	class SyncStrategy
	{
	public:
		using Ptr = std::shared_ptr<SyncStrategy>;
		virtual ~SyncStrategy() = default;

		virtual void Sync(SyncTransaction &transaction, const SyncSettings &settings) = 0;
	};
}

#endif // __HEXAGON_ORION_SYNC_SYNC_STRATEGY_H__
