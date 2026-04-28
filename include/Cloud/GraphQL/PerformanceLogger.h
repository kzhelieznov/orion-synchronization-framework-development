//------------------------------------------------------------
// Name: PerformanceLogger.h
//
// Description: PerformanceLogger class header
// Copyright (c) 2026, Leica Geosystems.  All rights reserved.
//------------------------------------------------------------

#ifndef __HEXAGON_ORION_BASE_PERFORMANCE_LOGGER_H__
#define __HEXAGON_ORION_BASE_PERFORMANCE_LOGGER_H__

#include <chrono>
#include <string>

namespace Hexagon::Orion::Cloud::GraphQL
{
	class PerformanceLogger
	{
	public:
		PerformanceLogger(const std::string &origin, const std::string &query, const std::string &variables, const std::string &response);
		~PerformanceLogger();

	private:
		PerformanceLogger(const PerformanceLogger &) = delete;
		PerformanceLogger &operator=(const PerformanceLogger &) = delete;

		std::chrono::time_point<std::chrono::steady_clock> m_startTime;
		const std::string &m_origin;
		const std::string &m_query;
		const std::string &m_variables;
		const std::string &m_response;
	};
}

#endif // __HEXAGON_ORION_BASE_PERFORMANCE_LOGGER_H__
