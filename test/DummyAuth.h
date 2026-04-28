//------------------------------------------------------------
// Name: DummyAuth.h
//
// Description: DummyAuth implementation
// Copyright (c) 2025, Leica Geosystems.  All rights reserved.
//------------------------------------------------------------

#ifndef __HEXAGON_ORION_TEST_DUMMY_AUTH_H__
#define __HEXAGON_ORION_TEST_DUMMY_AUTH_H__

#include "IAuthManager.h"

class DummyAuth : public IAuthManager
{
public:
	void Login() override
	{
	}
	void WaitForConnection() override
	{
	}
	void Logout() override
	{
	}
};

#endif // __HEXAGON_ORION_TEST_DUMMY_AUTH_H__
