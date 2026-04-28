//------------------------------------------------------------
// Name: Logger.cpp
//
// Description: implementation for Logger class
// Copyright (c) 2025, Leica Geosystems.  All rights reserved.
//------------------------------------------------------------

#include "Base/Logger.h"

namespace Hexagon::Orion::Base
{
	std::unique_ptr<ILogger> Logger::m_logger = nullptr;
	std::mutex Logger::m_logMutex {};
}
