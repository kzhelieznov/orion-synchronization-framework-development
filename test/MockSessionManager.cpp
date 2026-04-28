//------------------------------------------------------------
// Name: MockSessionManager.cpp
//
// Description: MockSessionManager class implementation
// Copyright (c) 2025, Leica Geosystems.  All rights reserved.
//------------------------------------------------------------

#include "MockSessionManager.h"


namespace Hexagon::Orion::Cloud
{
	struct MockSessionManager::Impl
	{
		Impl()
		{
		}

		~Impl()
		{
		}

		void Connect()
		{
		}

		void Reconnect()
		{
		}

		void Disconnect()
		{
		}


		bool IsConnected() const
		{
			return true;
		}

		bool HasError() const
		{
			return false;
		}

		SESSION_OBJ GetSession()
		{
			// TODO: Create bridge SDK session mock
			return m_session;
		}

		TokenData GetTokenData() const
		{
			return TokenData{};
		}

		bool RefreshTokens()
		{
			return true;
		}

	private:
		SESSION_OBJ m_session = nullptr;
	};

	MockSessionManager::~MockSessionManager() = default;
	MockSessionManager::MockSessionManager() : m_pImpl(std::make_unique<Impl>())
	{
	}

	MockSessionManager::Ptr MockSessionManager::Create()
	{
		return Ptr(new MockSessionManager);
	}

	void MockSessionManager::Connect(ConnectionParameters::Ptr parameters)
	{
		m_pImpl->Connect();
	}

	void MockSessionManager::Reconnect()
	{
		m_pImpl->Reconnect();
	}

	void MockSessionManager::Disconnect()
	{
		m_pImpl->Disconnect();
	}

	bool MockSessionManager::IsConnected() const
	{
		return m_pImpl->IsConnected();
	}

	bool MockSessionManager::HasError() const
	{
		return m_pImpl->HasError();
	}

	SESSION_OBJ MockSessionManager::GetSession()
	{
		return m_pImpl->GetSession();
	}

	TokenData MockSessionManager::GetTokenData() const
	{
		return m_pImpl->GetTokenData();
	}

	bool MockSessionManager::RefreshTokens()
	{
		return m_pImpl->RefreshTokens();
	}
}
