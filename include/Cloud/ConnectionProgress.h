//------------------------------------------------------------
// Name: ConnectionProgress.h
//
// Description: Header for ConnectionProgress class
// Copyright (c) 2025, Leica Geosystems.  All rights reserved.
//------------------------------------------------------------
#ifndef HEXAGON_ORION_CLOUD_CONNECTION_PROGRESS_H
#define HEXAGON_ORION_CLOUD_CONNECTION_PROGRESS_H

#include "AbstractProgress.h"

#include <functional>

namespace Hexagon::Orion::Cloud
{
	class ConnectionProgress : public AbstractProgress
	{
	public:
		// -----------------------------------------------------------------------------
		//                          AUTHENTICATION EVENTS
		// -----------------------------------------------------------------------------
		using AuthenticationStartedCallback = std::function<void()>;
		using AuthenticationCompleteCallback = std::function<void(CSL::AuthenticationStatus, const std::string&)>;
		using AuthenticationStatusChangeCallback = std::function<void(CSL::AuthenticationStatus)>;
		using SessionTokenRefreshedCallback = std::function<void(const std::string&, const std::string&)>;

		void OnAuthenticationProcessInitiated() override;
		void OnAuthenticationProcessComplete(CSL::AuthenticationStatus status, const std::string& message) override;
		void OnSessionTokensRefreshed(const std::string &refreshToken, const std::string &accessToken) override;
		void StatusInfo(CSL::AuthenticationStatus status) override;
#if TARGET_OS_IOS
		void OpenURL(const char *) override;
#endif // TARGET_OS_IOS
		void RegisterAuthenticationStartedCallback(AuthenticationStartedCallback callback);
		void RegisterAuthenticationCompleteCallback(AuthenticationCompleteCallback callback);
		void RegisterAuthenticationStatusChangeCallback(AuthenticationStatusChangeCallback callback);
		void RegisterSessionTokenRefreshedCallback(SessionTokenRefreshedCallback callback);

		AuthenticationStartedCallback authStartedCallback;
		AuthenticationCompleteCallback authCompleteCallback;
		AuthenticationStatusChangeCallback authStatusChangeCallback;
		SessionTokenRefreshedCallback sessionTokenRefreshedCallback;
	};
}
#endif // HEXAGON_ORION_CLOUD_CONNECTION_PROGRESS_H
