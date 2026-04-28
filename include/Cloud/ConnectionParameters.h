//------------------------------------------------------------
// Name: ConnectionParameters.h
//
// Description: ConnectionParameters class header
// Copyright (c) 2025, Leica Geosystems.  All rights reserved.
//------------------------------------------------------------

#ifndef __HEXAGON_ORION_CLOUD_CONNECTION_PARAMETERS_H__
#define __HEXAGON_ORION_CLOUD_CONNECTION_PARAMETERS_H__

#include <memory>
#include <string>

namespace Hexagon::Orion::Cloud
{
	class ConnectionParameters
	{
	public:
		using Ptr = std::shared_ptr<ConnectionParameters>;

		static Ptr Create();

		virtual ~ConnectionParameters();

		// Getters
		virtual const std::string &GetClientId() const;
		virtual const std::string &GetClientSecret() const;
		virtual const std::string &GetClientPort() const;
		virtual const std::string &GetTokenEndPoint() const;
		virtual const std::string &GetAuthEndPoint() const;
		virtual const std::string &GetLogoutUrl() const;
		virtual const std::string &GetHostUri() const;
		virtual const std::string &GetHxDREndPoint() const;
		virtual const std::string &GetClientName() const;
		virtual const std::string &GetRedirectUrl() const;
		virtual const std::string &GetRefreshToken() const;
		virtual const std::string &GetAccessToken() const;
		virtual const bool &GetEnableSilentLogin() const;
		virtual bool GetEnableBridgeSDKLogger() const;

		// Setters
		virtual void SetClientId(const std::string &value);
		virtual void SetClientSecret(const std::string &value);
		virtual void SetClientPort(const std::string &value);
		virtual void SetTokenEndPoint(const std::string &value);
		virtual void SetAuthEndPoint(const std::string &value);
		virtual void SetLogoutUrl(const std::string &value);
		virtual void SetHostUri(const std::string &value);
		virtual void SetHxDREndPoint(const std::string &value);
		virtual void SetClientName(const std::string &value);
		virtual void SetRedirectUrl(const std::string &value);
		virtual void SetRefreshToken(const std::string &value);
		virtual void SetAccessToken(const std::string &value);
		virtual void SetEnableSilentLogin(bool value);
		virtual void SetEnableBridgeSDKLogger(bool value);

	protected:
		struct Impl;
		std::unique_ptr<Impl> m_pImpl;

		ConnectionParameters();
	};
}

#endif // __HEXAGON_ORION_CLOUD_CONNECTION_PARAMETERS_H__
