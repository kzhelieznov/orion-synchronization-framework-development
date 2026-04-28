//------------------------------------------------------------
// Name: SessionManager.h
//
// Description: Header for SessionManager class
// Copyright (c) 2025, Leica Geosystems.  All rights reserved.
//------------------------------------------------------------
#ifndef __HEXAGON_ORION_TEST_MOCK_SESSION_MANAGER_H__
#define __HEXAGON_ORION_TEST_MOCK_SESSION_MANAGER_H__

#include <bridgesdk/core/CloudSessionManager.h>
#include <Cloud/ISessionManager.h>
#include <memory>

namespace Hexagon::Orion::Cloud
{
	class MockSessionManager : public ISessionManager
	{
	public:
		using Ptr = std::unique_ptr<MockSessionManager>;
		~MockSessionManager();

		static Ptr Create();

		SESSION_OBJ GetSession() override;

		void Reconnect() override;
		void Connect(ConnectionParameters::Ptr parameters) override;
		void Disconnect() override;

		TokenData GetTokenData() const override;
		bool RefreshTokens() override;

		//CloudConnectionState CurrentState() const override;
		bool IsConnected() const override;
		bool HasError() const override;

	private:
		MockSessionManager();

		struct Impl;
		std::unique_ptr<Impl> m_pImpl;
	};

}

#endif // __HEXAGON_ORION_TEST_MOCK_SESSION_MANAGER_H__
