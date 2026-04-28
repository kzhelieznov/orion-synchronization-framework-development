//------------------------------------------------------------
// Name: Helpers.h
//
// Description: Header for platform iOS helpers
// Copyright (c) 2025, Leica Geosystems.  All rights reserved.
//------------------------------------------------------------
#ifndef __HEXAGON_ORION_PLATFORM_IOS_HELPERS_H__
#define __HEXAGON_ORION_PLATFORM_IOS_HELPERS_H__

#if TARGET_OS_IOS
namespace Hexagon::Orion::Platform::Helpers
{
    void OpenURL(const char *url);
}
#endif

#endif // __HEXAGON_ORION_PLATFORM_IOS_HELPERS_H__
