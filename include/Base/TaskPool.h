//------------------------------------------------------------
// Name: TaskPool.h
//
// Description: header for TaskPool class
// Copyright (c) 2025, Leica Geosystems.  All rights reserved.
//------------------------------------------------------------

#ifndef __HEXAGON_ORION_BASE_TASK_POOL_H__
#define __HEXAGON_ORION_BASE_TASK_POOL_H__

#include "Base/Task.h"

#include <memory>
#include <string>
#include <thread>


namespace Hexagon::Orion::Base
{
	class TaskPool
	{
	public:
		typedef std::shared_ptr<TaskPool> Ptr;

		// Constructs a new task pool and always create at least one thread
		explicit TaskPool(const std::string &name, unsigned int numThreads = std::thread::hardware_concurrency());

		// Create new shared_ptr task pool and always create at least one threads.
		static Ptr Create(const std::string &name, unsigned int numThreads = std::thread::hardware_concurrency());

		// Waits for any currently running tasks to finish then joins all owned threads.
		virtual ~TaskPool();

		// Adds task to the pool and execute as soon as thread becomes free.
		void AddTask(Task::Ptr task);

		// Adds tasks to the pool and execute as soon as thread becomes free.
		void AddTasks(std::vector<Task::Ptr> tasks);

		// Shuts down the task pool, all outstanding requests are carried
		// out and then all threads exit
		void Shutdown();

		// Waits for a shutdown to complete.
		void Join();

		// Cancel all threads.
		void Cancel();

		// Returns true if task queue is empty and all running tasks are in canceled state
		bool IsEmptyOrCanceled() const;

		// Waits until all pending tasks are executed
		void Wait();

		/**
		 * Returns pool size (equal to passed in contructor).
		 */
		unsigned int GetSize() const;

	private:
		struct Impl;
		const std::unique_ptr<Impl> m_pImpl;
	};
}

#endif //__HEXAGON_ORION_BASE_TASK_POOL_H__
