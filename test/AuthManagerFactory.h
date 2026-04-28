//------------------------------------------------------------
// Name: AuthManagerFactory.h
//
// Description: Header for AuthManagerFactory class
// Copyright (c) 2025, Leica Geosystems.  All rights reserved.
//------------------------------------------------------------

#ifndef __HEXAGON_ORION_TEST_AUTH_MANAGER_FACTORY_H__
#define __HEXAGON_ORION_TEST_AUTH_MANAGER_FACTORY_H__

#include "IAuthManager.h"

class AuthManagerFactory
{
public:
	static IAuthManager::Ptr Create();
};

#endif // __HEXAGON_ORION_TEST_AUTH_MANAGER_FACTORY_H__
