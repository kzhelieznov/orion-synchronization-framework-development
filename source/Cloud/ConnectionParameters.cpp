//------------------------------------------------------------
// Name: ConnectionParameters.cpp
//
// Description: ConnectionParameters class implementation
// Copyright (c) 2025, Leica Geosystems.  All rights reserved.
//------------------------------------------------------------

#include "Cloud/ConnectionParameters.h"

namespace Hexagon::Orion::Cloud
{
	struct ConnectionParameters::Impl
	{
		std::string m_clientId;
		std::string m_clientSecret;
		std::string m_clientPort;
		std::string m_tokenEndPoint;
		std::string m_authEndPoint;
		std::string m_logoutUrl;
		std::string m_hostUri;
		std::string m_hxDREndPoint;
		std::string m_clientName;
		std::string m_redirectUrl;
		std::string m_refreshToken;
		std::string m_accessToken;
		bool m_enableSilentLogin;
		bool m_enableBridgeSDKLogger = false;

		// Getters
		const std::string &GetClientId() const { return m_clientId; }
		const std::string &GetClientSecret() const { return m_clientSecret; }
		const std::string &GetClientPort() const { return m_clientPort; }
		const std::string &GetTokenEndPoint() const { return m_tokenEndPoint; }
		const std::string &GetAuthEndPoint() const { return m_authEndPoint; }
		const std::string &GetLogoutUrl() const { return m_logoutUrl; }
		const std::string &GetHostUri() const { return m_hostUri; }
		const std::string &GetHxDREndPoint() const { return m_hxDREndPoint; }
		const std::string &GetClientName() const { return m_clientName; }
		const std::string &GetRedirectUrl() const { return m_redirectUrl; }
		const std::string &GetRefreshToken() const { return m_refreshToken; }
		const std::string &GetAccessToken() const { return m_accessToken; }
		const bool &GetEnableSilentLogin() const { return m_enableSilentLogin; }
		bool GetEnableBridgeSDKLogger() const { return m_enableBridgeSDKLogger; }

		// Setters
		void SetClientId(const std::string &value) { m_clientId = value; }
		void SetClientSecret(const std::string &value) { m_clientSecret = value; }
		void SetClientPort(const std::string &value) { m_clientPort = value; }
		void SetTokenEndPoint(const std::string &value) { m_tokenEndPoint = value; }
		void SetAuthEndPoint(const std::string &value) { m_authEndPoint = value; }
		void SetLogoutUrl(const std::string &value) { m_logoutUrl = value; }
		void SetHostUri(const std::string &value) { m_hostUri = value; }
		void SetHxDREndPoint(const std::string &value) { m_hxDREndPoint = value; }
		void SetClientName(const std::string &value) { m_clientName = value; }
		void SetRedirectUrl(const std::string &value) { m_redirectUrl = value; }
		void SetRefreshToken(const std::string &value) { m_refreshToken = value; }
		void SetAccessToken(const std::string &value) { m_accessToken = value; }
		void SetEnableSilentLogin(bool value) { m_enableSilentLogin = value; }
		void SetEnableBridgeSDKLogger(bool value) { m_enableBridgeSDKLogger = value; }
	};

	ConnectionParameters::ConnectionParameters() : m_pImpl(std::make_unique<Impl>())
	{
	}

	ConnectionParameters::~ConnectionParameters() = default;

	ConnectionParameters::Ptr ConnectionParameters::Create()
	{
		return Ptr(new ConnectionParameters);
	}

	// Getters
	const std::string &ConnectionParameters::GetClientId() const
	{
		return m_pImpl->GetClientId();
	}

	const std::string &ConnectionParameters::GetClientSecret() const
	{
		return m_pImpl->GetClientSecret();
	}

	const std::string &ConnectionParameters::GetClientPort() const
	{
		return m_pImpl->GetClientPort();
	}

	const std::string &ConnectionParameters::GetTokenEndPoint() const
	{
		return m_pImpl->GetTokenEndPoint();
	}

	const std::string &ConnectionParameters::GetAuthEndPoint() const
	{
		return m_pImpl->GetAuthEndPoint();
	}

	const std::string &ConnectionParameters::GetLogoutUrl() const
	{
		return m_pImpl->GetLogoutUrl();
	}

	const std::string &ConnectionParameters::GetHostUri() const
	{
		return m_pImpl->GetHostUri();
	}

	const std::string &ConnectionParameters::GetHxDREndPoint() const
	{
		return m_pImpl->GetHxDREndPoint();
	}

	const std::string &ConnectionParameters::GetClientName() const
	{
		return m_pImpl->GetClientName();
	}

	const std::string &ConnectionParameters::GetRedirectUrl() const
	{
		return m_pImpl->GetRedirectUrl();
	}

	const std::string &ConnectionParameters::GetRefreshToken() const
	{
		return m_pImpl->GetRefreshToken();
	}

	const std::string &ConnectionParameters::GetAccessToken() const
	{
		return m_pImpl->GetAccessToken();
	}

	const bool &ConnectionParameters::GetEnableSilentLogin() const
	{
		return m_pImpl->GetEnableSilentLogin();
	}

	bool ConnectionParameters::GetEnableBridgeSDKLogger() const
	{
		return m_pImpl->GetEnableBridgeSDKLogger();
	}

	// Setters
	void ConnectionParameters::SetClientId(const std::string &value)
	{
		m_pImpl->SetClientId(value);
	}

	void ConnectionParameters::SetClientSecret(const std::string &value)
	{
		m_pImpl->SetClientSecret(value);
	}

	void ConnectionParameters::SetClientPort(const std::string &value)
	{
		m_pImpl->SetClientPort(value);
	}

	void ConnectionParameters::SetTokenEndPoint(const std::string &value)
	{
		m_pImpl->SetTokenEndPoint(value);
	}

	void ConnectionParameters::SetAuthEndPoint(const std::string &value)
	{
		m_pImpl->SetAuthEndPoint(value);
	}

	void ConnectionParameters::SetLogoutUrl(const std::string &value)
	{
		m_pImpl->SetLogoutUrl(value);
	}

	void ConnectionParameters::SetHostUri(const std::string &value)
	{
		m_pImpl->SetHostUri(value);
	}

	void ConnectionParameters::SetHxDREndPoint(const std::string &value)
	{
		m_pImpl->SetHxDREndPoint(value);
	}

	void ConnectionParameters::SetClientName(const std::string &value)
	{
		m_pImpl->SetClientName(value);
	}

	void ConnectionParameters::SetRedirectUrl(const std::string &value)
	{
		m_pImpl->SetRedirectUrl(value);
	}

	void ConnectionParameters::SetRefreshToken(const std::string &value)
	{
		m_pImpl->SetRefreshToken(value);
	}

	void ConnectionParameters::SetAccessToken(const std::string &value)
	{
		m_pImpl->SetAccessToken(value);
	}

	void ConnectionParameters::SetEnableSilentLogin(bool value)
	{
		m_pImpl->SetEnableSilentLogin(value);
	}

	void ConnectionParameters::SetEnableBridgeSDKLogger(bool value)
	{
		m_pImpl->SetEnableBridgeSDKLogger(value);
	}
}
