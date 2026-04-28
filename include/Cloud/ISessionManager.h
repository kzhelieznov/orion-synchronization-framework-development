//------------------------------------------------------------
// Name: ISessionManager.h
//
// Description: Header for ISessionManager interface
// Copyright (c) 2025, Leica Geosystems.  All rights reserved.
//------------------------------------------------------------
#ifndef __HEXAGON_ORION_CLOUD_ISESSION_MANAGER_H__
#define __HEXAGON_ORION_CLOUD_ISESSION_MANAGER_H__

#include <bridgesdk/core/CloudSessionManager.h>
#include <memory>

#include "ConnectionParameters.h"

namespace Hexagon::Orion::Cloud
{

	enum class CloudConnectionState
	{
			Disconnected,
			Connected,
			ConnectionInProgress,
			Error
	};

	struct TokenData
	{
		std::string accessToken;
		std::string refreshToken;
		uint64_t refreshTokenExpirationTime;
		uint64_t accessTokenExpirationTime;
	};

	class ISessionManager
	{
	public:
		using Ptr = std::unique_ptr<ISessionManager>;
		virtual ~ISessionManager() = default;

		virtual SESSION_OBJ GetSession() = 0;

		virtual void Connect(ConnectionParameters::Ptr parameters) = 0;
		virtual void Reconnect() = 0;
		virtual void Disconnect() = 0;

		virtual TokenData GetTokenData() const = 0;
		virtual bool RefreshTokens() = 0;

		//virtual CloudConnectionState CurrentState() const = 0;
		virtual bool IsConnected() const = 0;
		virtual bool HasError() const = 0;
	};

}

#endif // __HEXAGON_ORION_CLOUD_ISESSION_MANAGER_H__
