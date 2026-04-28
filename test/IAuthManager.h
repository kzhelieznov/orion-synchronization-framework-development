//------------------------------------------------------------
// Name: IAuthManager.h
//
// Description: AuthManager interface definition
// Copyright (c) 2025, Leica Geosystems.  All rights reserved.
//------------------------------------------------------------

#ifndef __HEXAGON_ORION_TEST_IAUTHMANAGER_H__
#define __HEXAGON_ORION_TEST_IAUTHMANAGER_H__

#include <memory>

class IAuthManager
{
public:
	using Ptr = std::shared_ptr<IAuthManager>;
	virtual ~IAuthManager() = default;
	virtual void Login() = 0;
	virtual void WaitForConnection() = 0;
	virtual void Logout() = 0;
};

#endif // __HEXAGON_ORION_TEST_IAUTHMANAGER_H__
