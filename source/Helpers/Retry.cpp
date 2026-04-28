//------------------------------------------------------------
// Name: Retry.cpp
//
// Description: Retry utility implementation
// Copyright (c) 2026, Leica Geosystems.  All rights reserved.
//------------------------------------------------------------

#include "Helpers/Retry.h"
#include "Configuration/ConfigurationManager.h"
#include "SynchronizationFramework.h"

namespace Hexagon::Orion::Helpers
{
	bool Retry(const std::function<bool()> &operation)
	{
		auto &framework = SynchronizationFramework::GetInstance();
		auto &configurationManager = framework.GetConfigurationManager();
		return Retry(operation,
			     configurationManager.GetNumberOfRetries(),
			     configurationManager.GetRetryInterval());
	}
}
