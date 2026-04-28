//------------------------------------------------------------
// Name: BridgeSDKLogger.h
//
// Description: BridgeSDKLogger class header
// Copyright (c) 2026, Leica Geosystems.  All rights reserved.
//------------------------------------------------------------

#ifndef __HEXAGON_ORION_CLOUD_BRIDGE_SDK_LOGGER_H__
#define __HEXAGON_ORION_CLOUD_BRIDGE_SDK_LOGGER_H__

#include <bridgesdk/core/LogHandler.h>

namespace Hexagon::Orion::Cloud
{

class BridgeSDKLogger : public CSL::ILogger
{
public:
    BridgeSDKLogger() = default;
    ~BridgeSDKLogger() override = default;

    void Log(const char *pcMessage) override;
};

} // namespace Hexagon::Orion::Cloud

#endif // __HEXAGON_ORION_CLOUD_BRIDGE_SDK_LOGGER_H__
