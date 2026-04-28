//------------------------------------------------------------
// Name: Converters.h
//
// Description: header for Uuid class
// Copyright (c) 2025, Leica Geosystems.  All rights reserved.
//------------------------------------------------------------

#ifndef __HEXAGON_ORION_BASE_CONVERTERS_H__
#define __HEXAGON_ORION_BASE_CONVERTERS_H__

#include <chrono>
#include <ctime>
#include <iostream>
#include <string>

namespace Hexagon::Orion::Base::Converters
{
	inline uint64_t ToTimestamp(const std::string &dateTime)
	{
		int y, mon, d, h, min, s, ms;
		char _;

		std::istringstream ss(dateTime);
		ss >> y >> _ >> mon >> _ >> d >> _ >> h >> _ >> min >> _ >> s >> _ >> ms;
		std::tm time {
			.tm_sec = s,
			.tm_min = min,
			.tm_hour = h,
			.tm_mday = d,
			.tm_mon = mon - 1,
			.tm_year = y - 1900,
		};

		const auto timepoint = std::chrono::system_clock::from_time_t(std::mktime(&time)) + std::chrono::milliseconds(ms);
		return std::chrono::duration_cast<std::chrono::milliseconds>(timepoint.time_since_epoch()).count();
	}
}

#endif //__HEXAGON_ORION_BASE_CONVERTERS_H__
