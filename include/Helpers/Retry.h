//------------------------------------------------------------
// Name: Retry.h
//
// Description: Reusable retry utility
// Copyright (c) 2026, Leica Geosystems.  All rights reserved.
//------------------------------------------------------------
#ifndef __HEXAGON_ORION_HELPERS_RETRY_H__
#define __HEXAGON_ORION_HELPERS_RETRY_H__

#include "Base/Logger.h"

#include <chrono>
#include <functional>
#include <thread>

namespace Hexagon::Orion::Helpers
{
	/// Executes the given operation, retrying up to \p numberOfRetries times
	/// with \p interval sleep between attempts. Returns true on first success.
	/// The operation callable must return bool (true = success).
	inline bool Retry(const std::function<bool()> &operation,
			  int numberOfRetries,
			  std::chrono::milliseconds interval)
	{
		for (int attempt = 0; attempt <= numberOfRetries; ++attempt)
		{
			if (operation())
			{
				return true;
			}

			if (attempt < numberOfRetries)
			{
				Base::Logger::Log(Base::LogLevel::Warning,
					"[Retry] Attempt {}/{} failed, retrying in {} ms",
					attempt + 1, numberOfRetries + 1, interval.count());
				std::this_thread::sleep_for(interval);
			}
		}
		return false;
	}

	/// Convenience overload that reads retry parameters from ConfigurationManager.
	bool Retry(const std::function<bool()> &operation);
}

#endif // __HEXAGON_ORION_HELPERS_RETRY_H__
