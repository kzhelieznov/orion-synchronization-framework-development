//------------------------------------------------------------
// Name: CloudAuth.cpp
//
// Description: CloudAuth class implementation
// Copyright (c) 2025, Leica Geosystems.  All rights reserved.
//------------------------------------------------------------

#include <Cloud/SessionManager.h>
#include "CloudAuth.h"
#include "SynchronizationFramework.h"
#include "TestConnectionParameters.h"

#include <chrono>
#include <thread>

using namespace Hexagon::Orion;

CloudAuth::~CloudAuth()
{
	Logout();
}

void CloudAuth::Login()
{
	auto &framework = SynchronizationFramework::GetInstance();
	auto &sm = framework.GetSessionManager();
	sm.Connect(::Hexagon::Orion::Test::TestConnectionParameters::Create());
}

void CloudAuth::WaitForConnection()
{
	using namespace std::chrono_literals;

	auto &framework = SynchronizationFramework::GetInstance();
	auto &sm = framework.GetSessionManager();
	auto startConnectionTime = std::chrono::system_clock::now();
	while (!(sm.IsConnected() || sm.HasError()))
	{
		std::this_thread::sleep_for(100ms);
		if (std::chrono::duration_cast<std::chrono::seconds>(std::chrono::system_clock::now() - startConnectionTime).count() > 30)
		{
			throw std::runtime_error("Cloud connection timed out");
		}
	}
	if (sm.HasError())
	{
		throw std::runtime_error("Cloud connection failure");
	}
}
void CloudAuth::Logout()
{
	auto &framework = SynchronizationFramework::GetInstance();
	auto &sm = framework.GetSessionManager();
	sm.Disconnect();
}
