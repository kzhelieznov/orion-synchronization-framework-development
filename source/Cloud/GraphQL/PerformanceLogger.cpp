//------------------------------------------------------------
// Name: PerformanceLogger.cpp
//
// Description: PerformanceLogger class implementation
// Copyright (c) 2026, Leica Geosystems.  All rights reserved.
//------------------------------------------------------------

#include "Base/Logger.h"
#include "Cloud/GraphQL/PerformanceLogger.h"

#include <chrono>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <nlohmann/json.hpp>
#include <sstream>

namespace Hexagon::Orion::Cloud::GraphQL
{
	PerformanceLogger::PerformanceLogger(const std::string &origin, const std::string &query, const std::string &variables, const std::string &response)
	: m_startTime(std::chrono::steady_clock::now())
	, m_origin(origin)
	, m_query(query)
	, m_variables(variables)
	, m_response(response)
	{
	}

	PerformanceLogger::~PerformanceLogger()
	{
		auto endTime = std::chrono::steady_clock::now();
		auto elapsedMs = std::chrono::duration_cast<std::chrono::milliseconds>(endTime - m_startTime).count();

		try
		{
			const auto logPath = std::filesystem::path(std::getenv("HOME")) / "performance.log";
			std::ofstream logFile(logPath, std::ios::app);
			if (!logFile.is_open())
			{
				return;
			}

			auto prettyPrint = [](const std::string &jsonStr) -> std::string
			{
				try
				{
					auto jsonObject = nlohmann::json::parse(jsonStr);
					return jsonObject.dump(4);
				}
				catch (...)
				{
					return jsonStr;
				}
			};

			auto now = std::chrono::system_clock::now();
			auto timeT = std::chrono::system_clock::to_time_t(now);
			std::ostringstream timeStream;
			timeStream << std::put_time(std::localtime(&timeT), "%Y-%m-%d %H:%M:%S");

			logFile << "[" << timeStream.str() << "] "
				<< "[" << m_origin << "] "
				<< "elapsed=" << elapsedMs << " ms" << std::endl
				<< "QUERY: " << std::endl << m_query << std::endl
				<< "VARIABLES: " << std::endl << prettyPrint(m_variables) << std::endl
				<< "RESPONSE:" << std::endl << prettyPrint(m_response) << std::endl
				<< "---" << std::endl;
		}
		catch (const std::exception &e)
		{
			Base::Logger::Log(Base::LogLevel::Warning, "[PerformanceLogger] Failed to write performance log: {}", e.what());
		}
	}

}
