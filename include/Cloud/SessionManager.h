//------------------------------------------------------------
// Name: SessionManager.h
//
// Description: Header for SessionManager class
// Copyright (c) 2025, Leica Geosystems.  All rights reserved.
//------------------------------------------------------------
#ifndef __HEXAGON_ORION_CLOUD_SESSION_MANAGER_H__
#define __HEXAGON_ORION_CLOUD_SESSION_MANAGER_H__

#include <bridgesdk/core/CloudSessionManager.h>
#include "Event/Event.h"
#include "ISessionManager.h"
#include <memory>

namespace Hexagon::Orion::Cloud
{
	class SessionManager : public ISessionManager
	{
	public:
		using Ptr = std::unique_ptr<SessionManager>;
		~SessionManager();

		static Ptr Create();

		SESSION_OBJ GetSession() override;

		void Connect(ConnectionParameters::Ptr parameters) override;
		void Reconnect() override;
		void Disconnect() override;

		TokenData GetTokenData() const override;
		bool RefreshTokens() override;

		//CloudConnectionState CurrentState() const override;
		bool IsConnected() const override;
		bool HasError() const override;

		// Events
		Event::Event<SessionManager, void(void)> OnConnected;
		Event::Event<SessionManager, void(void)> OnDisconnected;
		Event::Event<SessionManager, void(std::string)> OnError;
		Event::Event<SessionManager, void(std::string, std::string)> OnTokenRefreshed;
	private:
		SessionManager();

		struct Impl;
		std::unique_ptr<Impl> m_pImpl;
	};

}

#endif // __HEXAGON_ORION_CLOUD_SESSION_MANAGER_H__
