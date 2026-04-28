//------------------------------------------------------------
// Name: CloudAuth.h
//
// Description: Header for CloudAuth class
// Copyright (c) 2025, Leica Geosystems.  All rights reserved.
//------------------------------------------------------------

#ifndef __HEXAGON_ORION_TEST_CLOUD_AUTH_H__
#define __HEXAGON_ORION_TEST_CLOUD_AUTH_H__

#include "IAuthManager.h"

class CloudAuth : public IAuthManager
{
public:
	CloudAuth() = default;
	~CloudAuth();
	void Login() override;
	void WaitForConnection() override;
	void Logout() override;
};

#endif // __HEXAGON_ORION_TEST_CLOUD_AUTH_H__

