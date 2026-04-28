//------------------------------------------------------------
// Name: Task.h
//
// Description: header for Task class
// Copyright (c) 2025, Leica Geosystems.  All rights reserved.
//------------------------------------------------------------

#ifndef __HEXAGON_ORION_BASE_TASK_H__
#define __HEXAGON_ORION_BASE_TASK_H__

#include <memory>
#include <chrono>

namespace Hexagon::Orion::Base
{
	class Task
	{
	public:
		typedef std::shared_ptr<Task> Ptr;

		Task(int priority = 0);
		virtual ~Task();

		virtual void Execute() = 0;

		virtual void Cancel();

		virtual void Pause();

		virtual void Resume();

		bool IsCanceled() const;

		bool IsPaused() const;

		int GetPriority() const;

		std::chrono::time_point<std::chrono::system_clock> GetCreationTime() const;

	private:
		struct Impl;
		const std::unique_ptr<Impl> m_pImpl;
	};

}

#endif //__HEXAGON_ORION_BASE_TASK_H__
