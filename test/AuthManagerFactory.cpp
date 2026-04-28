//------------------------------------------------------------
// Name: AuthManagerFactory.cpp
//
// Description: AuthManagerFactory class implementation
// Copyright (c) 2025, Leica Geosystems.  All rights reserved.
//------------------------------------------------------------

#include "AuthManagerFactory.h"
#include "DummyAuth.h"
#if defined(ENABLE_FUNCTIONAL_TESTS)
#include "CloudAuth.h"

IAuthManager::Ptr AuthManagerFactory::Create()
{
	return IAuthManager::Ptr(new CloudAuth);
}
#else

IAuthManager::Ptr AuthManagerFactory::Create()
{
	return IAuthManager::Ptr(new DummyAuth);
}

#endif
