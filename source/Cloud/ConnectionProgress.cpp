//------------------------------------------------------------
// Name: ConnectionProgress.cpp
//
// Description: ConnectionProgress class implementation
// Copyright (c) 2025, Leica Geosystems.  All rights reserved.
//------------------------------------------------------------
#include "Cloud/ConnectionProgress.h"

#if TARGET_OS_IOS
#include "Platform/iOS/Helpers.h"
#endif // TARGET_OS_IOS

namespace Hexagon::Orion::Cloud
{
	// -----------------------------------------------------------------------------
	//                          AUTHENTICATION EVENTS
	// -----------------------------------------------------------------------------
	void ConnectionProgress::OnAuthenticationProcessInitiated()
	{
		if (authStartedCallback)
		{
			authStartedCallback();
		}
	}

	void ConnectionProgress::OnAuthenticationProcessComplete(CSL::AuthenticationStatus status, const std::string& message)
	{
		if (authCompleteCallback)
		{
			authCompleteCallback(status, message);
		}
	}

	void ConnectionProgress::StatusInfo(CSL::AuthenticationStatus status)
	{
		if (authStatusChangeCallback)
		{
			authStatusChangeCallback(status);
		}
	}

	void ConnectionProgress::OnSessionTokensRefreshed(const std::string &refreshToken, const std::string &accessToken)
	{
		if (sessionTokenRefreshedCallback)
		{
			sessionTokenRefreshedCallback(refreshToken, accessToken);
		}
	}

	void ConnectionProgress::RegisterAuthenticationStartedCallback(AuthenticationStartedCallback callback)
	{
		authStartedCallback = callback;
	}

	void ConnectionProgress::RegisterAuthenticationCompleteCallback(AuthenticationCompleteCallback callback)
	{
		authCompleteCallback = callback;
	}

	void ConnectionProgress::RegisterAuthenticationStatusChangeCallback(AuthenticationStatusChangeCallback callback)
	{
		authStatusChangeCallback = callback;
	}

	void ConnectionProgress::RegisterSessionTokenRefreshedCallback(SessionTokenRefreshedCallback callback)
	{
		sessionTokenRefreshedCallback = callback;
	}


#if TARGET_OS_IOS
	void ConnectionProgress::OpenURL(const char *url)
	{
		Platform::Helpers::OpenURL(url);
	}
#endif // TARGET_OS_IOS
}
