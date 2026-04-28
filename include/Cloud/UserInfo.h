//------------------------------------------------------------
// Name: UserInfo.h
//
// Description: UserInfo struct
// Copyright (c) 2025, Leica Geosystems.  All rights reserved.
//------------------------------------------------------------
#ifndef __HEXAGON_ORION_CLOUD_USER_INFO_H__
#define __HEXAGON_ORION_CLOUD_USER_INFO_H__

#include "Base/Uuid.h"
#include <string>

namespace Hexagon::Orion::Cloud
{
	struct UserInfo
	{
		Base::Uuid userId;
		std::string userName;
	};
}

#endif // __HEXAGON_ORION_CLOUD_USER_INFO_H__