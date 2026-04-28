//------------------------------------------------------------
// Name: TaskPool.cpp
//
// Description: implementation for TaskPool class
// Copyright (c) 2025, Leica Geosystems.  All rights reserved.
//------------------------------------------------------------


#include "Base/TaskPool.h"

#include <condition_variable>
#include <mutex>
#include <pthread.h>
#include <queue>
#include <set>
#include <vector>

namespace Hexagon::Orion::Base
{
	namespace
	{
		void SetCurrentThreadName(const std::string &name)
		{
			// FIXME: Support all platforms
#if __APPLE__
			pthread_setname_np(name.c_str());
#endif
		}
	}

	struct TaskPool::Impl
	{
		struct TaskOrderingComparator
		{
			bool operator()(const Task::Ptr &lhs, const Task::Ptr &rhs) const
			{
				if (lhs->GetPriority() != rhs->GetPriority())
				{
					return lhs->GetPriority() > rhs->GetPriority();
				}

				return lhs->GetCreationTime() > rhs->GetCreationTime();
			}
		};

		explicit Impl(const std::string &name, unsigned int numThreads)
				: count(0)
				, finished(false)
				, joined(false)
		{
			for (auto i = 0u; i < std::max(1u, numThreads); ++i)
			{
				auto threadName = name + ((numThreads > 1) ? ("." + std::to_string(i)) : std::string());
				threads.emplace_back(std::bind(&Impl::Run, this, threadName));
			}
		}

		~Impl()
		{
			if (!joined)
			{
				count = 0;
				Join();
				Shutdown();
			}
		}

		void Shutdown()
		{
			std::lock_guard lk(mutexQueue);
			cvWaitForTask.notify_all();
			cvWaitForAllTasksExecuted.notify_all();
			finished = true;
			threads.clear();
		}

		void Cancel()
		{
			std::lock_guard lk(mutexQueue);
			for (auto &task : running)
			{
				task->Cancel();
			}
			while (!queue.empty())
			{
				auto task = queue.top();
				queue.pop();
				--count;
				task->Cancel();
			}
		}

		bool IsEmptyOrCanceled() const
		{
			std::unique_lock lk(mutexQueue);
			for (auto &task : running)
			{
				if (!task->IsCanceled())
				{
					return false;
				}
			}
			return count == 0;
		}

		void Join()
		{
			{
				std::lock_guard lk(mutexQueue);
				finished = true;
				cvWaitForTask.notify_all();
				cvWaitForAllTasksExecuted.notify_all();
			}

			if (!std::atomic_exchange(&joined, true))
			{
				for (auto &thread : threads)
				{
					if (thread.joinable())
					{
						thread.join();
					}
				}
			}
		}

		void AddTask(Task::Ptr task)
		{
			std::lock_guard lk(mutexQueue);
			EmplaceTask(task);
			cvWaitForTask.notify_one();
		}

		void AddTasks(std::vector<Task::Ptr> tasks)
		{
			std::lock_guard lk(mutexQueue);
			for (auto &task : tasks)
			{
				EmplaceTask(task);
			}
			cvWaitForTask.notify_one();
		}

		void EmplaceTask(Task::Ptr task)
		{
			queue.emplace(task);
			++count;
			for (auto &t : running)
			{
				// cancel all running task with lower priority to ensure that higher priority task will be executed
				// as soon as possible
				if (t->GetPriority() > task->GetPriority())
				{
					t->Pause();
				}
			}
		}

		void Execute() noexcept
		{
			Task::Ptr task;
			{
				std::unique_lock lk(mutexQueue);
				cvWaitForTask.wait(lk, [this]() { return finished || !queue.empty(); });
				if (queue.empty())
				{
					return;
				}

				running.insert(task = queue.top());
				queue.pop();
				--count;
			}

			// execute without lock
			//try
			{
				if (task)
				{
					if (task->IsPaused())
					{
						task->Resume();
					}
					else
					{
						task->Execute();
					}
				}
			}
			/*catch(const std::exception& e)
			{
				ES_LOG_ERROR_NO_THROW("Uncaught exception while executing task %s! Error: %s", boost::core::demangle(typeid(*task).name()).c_str(), e.what());
				DEBUG_BREAK();
			}
			catch(...)
			{
				ES_LOG_ERROR_NO_THROW("Uncaught unknown exception while executing task %s!", boost::core::demangle(typeid(*task).name()).c_str());
				DEBUG_BREAK();
			}*/

			{
				std::lock_guard lk(mutexQueue);
				running.erase(task);
				if (queue.empty())
				{
					cvWaitForAllTasksExecuted.notify_all();
				}
			}
		}

		void Run(const std::string &name) noexcept
		{
			SetCurrentThreadName(name);
			while (!finished || count > 0)
			{
				Execute();
			}
		}

		void Wait()
		{
			std::unique_lock lk(mutexQueue);
			cvWaitForAllTasksExecuted.wait(lk, [this]()
			{
				return finished || (queue.empty() && running.empty());
			});
		}

		unsigned int GetSize()
		{
			return static_cast<unsigned int>(threads.size());
		}
	private:
		std::vector<std::thread> threads;

		mutable std::mutex mutexQueue;
		std::condition_variable cvWaitForTask;
		std::condition_variable cvWaitForAllTasksExecuted;

		std::priority_queue<Task::Ptr, std::vector<Task::Ptr>, TaskOrderingComparator> queue;
		std::set<Task::Ptr> running;
		std::atomic_uint count;

		std::atomic_bool finished;
		std::atomic_bool joined;
	};

	TaskPool::TaskPool(const std::string &name, unsigned int numThreads)
		: m_pImpl(new Impl(name, numThreads))
	{
	}

	TaskPool::~TaskPool() = default;

	TaskPool::Ptr TaskPool::Create(const std::string &name, unsigned int numThreads)
	{
		return std::make_shared<TaskPool>(name, numThreads);
	}

	void TaskPool::Shutdown()
	{
		m_pImpl->Shutdown();
	}

	void TaskPool::Cancel()
	{
		m_pImpl->Cancel();
	}

	bool TaskPool::IsEmptyOrCanceled() const
	{
		return m_pImpl->IsEmptyOrCanceled();
	}

	void TaskPool::Join()
	{
		m_pImpl->Join();
	}

	void TaskPool::AddTask(Task::Ptr task)
	{
		m_pImpl->AddTask(task);
	}

	void TaskPool::AddTasks(std::vector<Task::Ptr> tasks)
	{
		m_pImpl->AddTasks(tasks);
	}

	void TaskPool::Wait()
	{
		m_pImpl->Wait();
	}

	unsigned int TaskPool::GetSize() const
	{
		return m_pImpl->GetSize();
	}
}

