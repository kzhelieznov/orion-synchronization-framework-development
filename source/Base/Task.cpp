//------------------------------------------------------------
// Name: Task.cpp
//
// Description: implementation for Task class
// Copyright (c) 2025, Leica Geosystems.  All rights reserved.
//------------------------------------------------------------

#include "Base/Task.h"

#include <atomic>

namespace Hexagon::Orion::Base
{
	struct Task::Impl
	{
		Impl(int priority)
			: m_canceled(false)
			, m_paused(false)
			, m_priority(priority)
			, m_creationTime(std::chrono::system_clock::now())
		{
		}

		~Impl() = default;

		void Cancel()
		{
			m_canceled = true;
		}

		bool IsCanceled() const
		{
			return m_canceled;
		}

		int GetPriority() const
		{
			return m_priority;
		}

		std::chrono::time_point<std::chrono::system_clock> GetCreationTime() const
		{
			return m_creationTime;
		}

		void Pause()
		{
			m_paused = true;
		}

		void Resume()
		{
			m_paused = false;
		}

		bool IsPaused() const
		{
			return m_paused;
		}

	private:
		std::atomic_bool m_canceled;
		std::atomic_bool m_paused;
		const int m_priority;
		const std::chrono::time_point<std::chrono::system_clock> m_creationTime;
	};

	Task::Task(int priority)
		: m_pImpl(new Impl(priority))
	{
	}

	Task::~Task() = default;

	void Task::Cancel()
	{
		m_pImpl->Cancel();
	}

	void Task::Pause()
	{
		m_pImpl->Pause();
	}

	void Task::Resume()
	{
		m_pImpl->Resume();
	}

	bool Task::IsCanceled() const
	{
		return m_pImpl->IsCanceled();
	}

	bool Task::IsPaused() const
	{
		return m_pImpl->IsPaused();
	}

	int Task::GetPriority() const
	{
		return m_pImpl->GetPriority();
	}

	std::chrono::time_point<std::chrono::system_clock> Task::GetCreationTime() const
	{
		return m_pImpl->GetCreationTime();
	}

}
