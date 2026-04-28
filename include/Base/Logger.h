//------------------------------------------------------------
// Name: Logger.h
//
// Description: header for Logger class
// Copyright (c) 2025, Leica Geosystems.  All rights reserved.
//------------------------------------------------------------

#ifndef __HEXAGON_ORION_BASE_LOGGER_H__
#define __HEXAGON_ORION_BASE_LOGGER_H__

#include <format>
#include <iostream>
#include <memory>
#include <mutex>
#include <string>

namespace Hexagon::Orion::Base
{
	enum class LogLevel
	{
		Info,
		Warning,
		Error,
		Debug
	};
	class ILogger
	{
	public:
		using Ptr = std::unique_ptr<ILogger>;
		virtual ~ILogger() = default;
		virtual void Log(LogLevel level, const std::string &message) = 0;
	};

	class Logger
	{
	public:
		static void SetLogger(ILogger::Ptr &&logger)
		{
			m_logger = std::move(logger);
		}

		template<typename... Args>
		static void Log(LogLevel level, const std::string &format, Args&&... args)
		{
			std::lock_guard lock(m_logMutex);
			if (m_logger)
			{
				std::string message = std::vformat(format, std::make_format_args(args...));
				m_logger->Log(level, message);
			}
		}
	private:
		static std::unique_ptr<ILogger> m_logger;
		static std::mutex m_logMutex;
	};

	class StdOutLogger : public ILogger
	{
	public:
		void Log(LogLevel level, const std::string &message)
		{
			constexpr auto maxLevelLength = 11;
			std::string output;
			output.reserve(maxLevelLength + message.size());
			switch (level)
			{
				case LogLevel::Info:
					output += "INFO: ";
					break;
				case LogLevel::Warning:
					output += "WARNING: ";
					break;
				case LogLevel::Error:
					output += "ERROR: ";
					break;
				default:
					output += "DEBUG: ";
					break;
			}
			output += message;

			std::cout << output << std::endl;
		}
	};
}

#endif //__HEXAGON_ORION_BASE_LOGGER_H__
