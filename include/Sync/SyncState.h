//------------------------------------------------------------
// Name: SyncState.h
//
// Description: SyncState enum class
// Copyright (c) 2025, Leica Geosystems.  All rights reserved.
//------------------------------------------------------------

#ifndef __HEXAGON_ORION_SYNC_SYNC_STATE_H__
#define __HEXAGON_ORION_SYNC_SYNC_STATE_H__

namespace Hexagon::Orion::Sync
{
	enum class SyncState
	{
		NotStarted,
		InProgress,
		Completed,
		Failure
	};
}

#endif // __HEXAGON_ORION_SYNC_SYNC_STATE_H__
