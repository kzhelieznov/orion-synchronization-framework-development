//------------------------------------------------------------
// Name: ScanPointCloudType.h
//
// Description: Header for ScanPointCloudType enum
// Copyright (c) 2025, Leica Geosystems.  All rights reserved.
//------------------------------------------------------------
#ifndef __HEXAGON_ORION_SYNC_SCAN_POINT_CLOUD_TYPE_H__
#define __HEXAGON_ORION_SYNC_SCAN_POINT_CLOUD_TYPE_H__

namespace Hexagon::Orion::Sync
{
	enum class ScanPointCloudType
	{
		LWPO,
		HSPC,
		E57,
		RAW
	};
}

#endif // __HEXAGON_ORION_SYNC_SCAN_POINT_CLOUD_TYPE_H__