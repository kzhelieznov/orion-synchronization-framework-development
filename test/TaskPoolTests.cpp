//------------------------------------------------------------
// Name: TaskPoolTests.cpp
//
// Description: Unit tests for TaskPool 
// Copyright (c) 2025, Leica Geosystems.  All rights reserved.
//------------------------------------------------------------


#include <Base/Task.h>
#include <Base/TaskPool.h>
#include <gtest/gtest.h>

using namespace std::chrono_literals;
using namespace Hexagon::Orion;

class TestTask : public Base::Task
{
public:
	TestTask(std::vector<int>& res, int priority)
		: Base::Task(priority)
		, res(res)
	{
	}

	void Execute() override
	{
		std::this_thread::sleep_for(100ms);
		if (!IsCanceled())
		{
			res.push_back(GetPriority());
		}
	}

	void Pause() override
	{
		// pause not supported
		Cancel();
	}

	std::vector<int>& res;
};

class OrderTestTask : public Base::Task
{
public:
	explicit OrderTestTask(std::vector<int>& res, int index)
		: Base::Task(0)
		, res(res)
		, index(index)
	{
	}

	void Execute() override
	{
		std::this_thread::sleep_for(100ms);
		if (!IsCanceled())
		{
			res.push_back(index);
		}
	}

	void Pause() override
	{
		// pause not supported
		Cancel();
	}

	std::vector<int>& res;
	int index;
};

TEST(TaskPoolTest, EnsurePriorities)
{
	Base::TaskPool pool("TaskPool", 1);

	std::vector<int> expected{ 0, 3, 7, 11, 19, INT32_MAX };
	std::vector<Base::Task::Ptr> tasks;

	std::vector<int> res;

	for (auto i = expected.rbegin(), end = expected.rend(); i != end; ++i) 
	{
		tasks.push_back(std::make_shared<TestTask>(res, *i));
	}

	pool.AddTasks(tasks);

	std::this_thread::sleep_for(1s);

	EXPECT_EQ(res, expected);
}

TEST(TaskPoolTest, EnsurePrioritiesEnforcement)
{
	Base::TaskPool pool("TaskPool", 1);

	std::vector<int> expected{ 0 };
	std::vector<Base::Task::Ptr> tasks;

	std::vector<int> res;

	for (auto i = expected.rbegin(), end = expected.rend(); i != end; ++i)
	{
		tasks.push_back(std::make_shared<TestTask>(res, *i));
	}

	pool.AddTask(std::make_shared<TestTask>(res, INT32_MAX));
	std::this_thread::sleep_for(50ms);
	pool.AddTasks(tasks);

	std::this_thread::sleep_for(1s);

	EXPECT_EQ(res, expected);
}

TEST(TaskPoolTest, EnsureOrder)
{
	Base::TaskPool pool("TaskPool", 1);

	std::vector<int> expected{ 1, 2, 3, 4, 5, 6, 7, 8, 9 };
	std::vector<Base::Task::Ptr> tasks;

	std::vector<int> res;

	for (auto i = expected.cbegin(), end = expected.cend(); i != end; ++i)
	{
		std::this_thread::sleep_for(1ms);
		tasks.push_back(std::make_shared<OrderTestTask>(res, *i));
	}

	pool.AddTasks(tasks);

	std::this_thread::sleep_for(1s);

	EXPECT_EQ(res, expected);
}

TEST(TaskPoolTest, CancelQueue)
{
	// given
	Base::TaskPool pool("TaskPool", 2);
	std::vector<int> res;

	for (int i = 0; i < 3; ++i)
	{
		pool.AddTask(std::make_shared<TestTask>(res, 0));
	}

	// when
	std::this_thread::sleep_for(1ms);
	pool.Cancel();
	std::this_thread::sleep_for(500ms);

	// then
	EXPECT_TRUE(res.empty());
}
