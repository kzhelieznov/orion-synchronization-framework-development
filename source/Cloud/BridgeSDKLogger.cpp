//------------------------------------------------------------
// Name: BridgeSDKLogger.cpp
//
// Description: BridgeSDKLogger class implementation
// Copyright (c) 2026, Leica Geosystems.  All rights reserved.
//------------------------------------------------------------

#include "Cloud/BridgeSDKLogger.h"
#include "Base/Logger.h"

namespace Hexagon::Orion::Cloud
{

void BridgeSDKLogger::Log(const char *pcMessage)
{
    Base::Logger::Log(Base::LogLevel::Info, "[BridgeSDK] {}", pcMessage);
}

} // namespace Hexagon::Orion::Cloud
