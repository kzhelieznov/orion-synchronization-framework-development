//------------------------------------------------------------
// Name: Comparison.h
//
// Description: Header for comparison helpers
// Copyright (c) 2025, Leica Geosystems.  All rights reserved.
//------------------------------------------------------------
#ifndef __HEXAGON_ORION_HELPERS_COMPARISON_H__
#define __HEXAGON_ORION_HELPERS_COMPARISON_H__

#include <cstdint>
#include <cstdlib>

namespace Hexagon::Orion::Helpers::Comparison
{
	inline bool TimestampGreaterThan(uint64_t lhs, uint64_t rhs, unsigned precision = 0)
	{
		if (llabs(static_cast<int64_t>(lhs) - static_cast<int64_t>(rhs)) <= precision)
		{
			return false;
		}
		return lhs > rhs;
	}

	inline bool TimestampLessThan(uint64_t lhs, uint64_t rhs, unsigned precision = 0)
	{
		if (llabs(static_cast<int64_t>(lhs) - static_cast<int64_t>(rhs)) <= precision)
		{
			return false;
		}
		return lhs < rhs;
	}
}


#endif // __HEXAGON_ORION_HELPERS_COMPARISON_H__

