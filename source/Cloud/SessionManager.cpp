//------------------------------------------------------------
// Name: SessionManager.cpp
//
// Description: SessionManager class implementation
// Copyright (c) 2025, Leica Geosystems.  All rights reserved.
//------------------------------------------------------------

#include "Base/Converters.h"
#include "Base/Logger.h"
#include "Cloud/ConnectionProgress.h"
#include "Cloud/BridgeSDKLogger.h"
#include "Cloud/SessionManager.h"
#include <filesystem>
#include <iostream>
#include <bridgesdk/core/CloudSessionManager.h>
#include <bridgesdk/core/ICloudSession.h>
#include <bridgesdk/core/RequestTypeDefines.h>

#define BRIDGE_SDK_LICENSE_KEY "Hxgn_LeicaGeoSystems"


namespace Hexagon::Orion::Cloud
{
	struct SessionManager::Impl
	{
		Impl(SessionManager &owner) :
			m_owner(owner),
			m_progress(std::make_shared<Cloud::ConnectionProgress>())
		{
			m_workingDir = std::filesystem::temp_directory_path() / "BridgeSDK";
			m_progress->RegisterAuthenticationCompleteCallback([this](CSL::AuthenticationStatus status, const std::string &message)
									   {
				OnAuthCompleted(status, message);
			});
			m_progress->RegisterAuthenticationStatusChangeCallback([this](CSL::AuthenticationStatus status)
									       {
				OnAuthStatusChange(status);
			});
			m_progress->RegisterAuthenticationStartedCallback([this]()
									  {
				m_connectionState = CloudConnectionState::ConnectionInProgress;
			});
			m_progress->RegisterSessionTokenRefreshedCallback([this](const std::string &refreshToken, const std::string &accessToken)
			{
				m_owner.OnTokenRefreshed.NotifyHandlers(refreshToken, accessToken);
			});
		}

		~Impl()
		{
			CSL::CloudSessionManager::Destroy();
		}

		void Connect(ConnectionParameters::Ptr parameters)
		{
			CSL::CloudServiceType serviceType = CSL::CloudServiceType::HxDR;
			const auto successFile = m_workingDir / "authSuccess.html";
			const auto failureFile = m_workingDir / "authFailure.html";
			if (!std::filesystem::exists(m_workingDir))
			{
				std::filesystem::create_directory(m_workingDir);
			}

			m_params.reset(new REQUEST_PARAMS);
			auto &params = *m_params.get();

			params.Clear();
			params.SetClientId(parameters->GetClientId());
			params.SetClientSecret(parameters->GetClientSecret());
			params.SetClientSuccessFile(successFile.string());
			params.SetClientFailureFile(failureFile.string());
			params.SetClientCommonDir(m_workingDir.string());

			params.SetClientHttpPort(parameters->GetClientPort());
			params.SetTokenEndPoint(parameters->GetTokenEndPoint());
			params.SetAuthEndPoint(parameters->GetAuthEndPoint());
			params.SetLogoutUrl(parameters->GetLogoutUrl());
			params.SetHostUri(parameters->GetHostUri());
//			params.SetHxDREndPoint(kHxDREndPoint);
			params.SetHxDRClientName(parameters->GetClientName());
			const auto &accessToken = parameters->GetAccessToken();
			if (!accessToken.empty())
			{
				params.SetAccessToken(accessToken);
			}
			if (!m_refreshToken.empty())
			{
				params.SetRefreshToken(m_refreshToken);
			}
			else
			{
				params.SetRefreshToken(parameters->GetRefreshToken());
			}

			auto cloudSessionManager = CSL::CloudSessionManager::Get(BRIDGE_SDK_LICENSE_KEY);
			m_session = cloudSessionManager->CreateSession(serviceType);
			if (parameters->GetEnableBridgeSDKLogger())
			{
				if (m_logger = std::make_unique<BridgeSDKLogger>())
				{
					m_session->SetLogger(m_logger.get());
				}
			}

			m_session->SetProgressListener(m_progress);
			CSL::AuthenticationStatus loginStatus = m_session->LogIn(params, m_progress.get());
		}

		void Reconnect()
		{
			if (m_params)
			{
				CSL::AuthenticationStatus loginStatus = m_session->LogIn(*m_params.get(), m_progress.get());
			}
			else
			{
				throw std::runtime_error("[SessionManager] No connection parameters available for reconnect");
			}
		}

		void Disconnect()
		{
			if (m_session)
			{
				m_session->Logout();
				m_connectionState = CloudConnectionState::Disconnected;
				m_refreshToken.clear();
				std::filesystem::remove_all(m_workingDir);
			}
		}

		void OnAuthCompleted(CSL::AuthenticationStatus status, const std::string &message)
		{
			if (status == CSL::AuthenticationStatus::AuthenticationStatus_Authenticated && m_session->IsLoggedIn())
			{
				m_connectionState = CloudConnectionState::Connected;
				m_refreshToken = m_session->GetRefreshToken();
				m_owner.OnConnected.NotifyHandlers();
			}
			else
			{
				m_connectionState = CloudConnectionState::Error;
				m_owner.OnError.NotifyHandlers(message);
			}
		}

		void OnAuthStatusChange(CSL::AuthenticationStatus status)
		{
			//std::cout << "Auth status changed to: " << (int)status << std::endl;
			//m_params.reset();
			const std::unordered_map<CSL::AuthenticationStatus, CloudConnectionState> kStatusCodeMap
			{
				{CSL::AuthenticationStatus::AuthenticationStatus_Authenticated, CloudConnectionState::Connected},
				{CSL::AuthenticationStatus::AuthenticationStatus_ReadyToAuthenticate, CloudConnectionState::ConnectionInProgress},
				{CSL::AuthenticationStatus::AuthenticationStatus_Unauthorized, CloudConnectionState::Error},
				{CSL::AuthenticationStatus::AuthenticationStatus_RequestingAuthenticationCode, CloudConnectionState::ConnectionInProgress},
				{CSL::AuthenticationStatus::AuthenticationStatus_AuthenticationInProgress, CloudConnectionState::ConnectionInProgress},
				{CSL::AuthenticationStatus::AuthenticationStatus_RefreshInProgress, CloudConnectionState::ConnectionInProgress},
				{CSL::AuthenticationStatus::AuthenticationStatus_Denied, CloudConnectionState::Error},
				{CSL::AuthenticationStatus::AuthenticationStatus_TimeExpired, CloudConnectionState::Error},
				{CSL::AuthenticationStatus::AuthenticationStatus_FailedForUnknownReason, CloudConnectionState::Error},
				{CSL::AuthenticationStatus::AuthenticationStatus_Shutdown, CloudConnectionState::Error},
				{CSL::AuthenticationStatus::AuthenticationStatus_AuthenticationCancelledByUser, CloudConnectionState::Disconnected},
				{CSL::AuthenticationStatus::AuthenticationStatus_RequestingAccessToken, CloudConnectionState::ConnectionInProgress},
				{CSL::AuthenticationStatus::AuthenticationStatus_RefreshTokenInvalid, CloudConnectionState::Error},
				{CSL::AuthenticationStatus::AuthenticationStatus_CannotOpenPort, CloudConnectionState::Error},
				{CSL::AuthenticationStatus::AuthenticationStatus_UnableToReachServer, CloudConnectionState::Error},
				{CSL::AuthenticationStatus::AuthenticationStatus_BadInput, CloudConnectionState::Error},
				{CSL::AuthenticationStatus::AuthenticationStatus_InvalidOperation, CloudConnectionState::Error},
				{CSL::AuthenticationStatus::AuthenticationStatus_LogOutSuccess, CloudConnectionState::Disconnected},
				{CSL::AuthenticationStatus::AuthenticationStatus_LogOutFailed,  CloudConnectionState::Disconnected},
				{CSL::AuthenticationStatus::AuthenticationStatus_SessionExpired,  CloudConnectionState::Disconnected},
				{CSL::AuthenticationStatus::AuthenticationStatus_AuthenticationAbortedByUser, CloudConnectionState::Disconnected}
			};

			const auto it = kStatusCodeMap.find(status);
			if (it != kStatusCodeMap.cend())
			{
				m_connectionState = it->second;
			}
		}

		bool IsConnected() const
		{
			return m_connectionState == CloudConnectionState::Connected;
		}

		bool HasError() const
		{
			return m_connectionState == CloudConnectionState::Error;
		}

		SESSION_OBJ GetSession()
		{
			return m_session;
		}

		TokenData GetTokenData() const
		{
			TokenData tokenData;
			if (m_session)
			{
				tokenData.refreshToken = m_session->GetRefreshToken();
				tokenData.refreshTokenExpirationTime = Base::Converters::ToTimestamp(m_session->GetAccessTokenExpiryTime());
				tokenData.accessToken = m_session->GetAccessToken();
				tokenData.accessTokenExpirationTime = Base::Converters::ToTimestamp(m_session->GetAccessTokenExpiryTime());
			}
			else
			{
				throw std::runtime_error("[SessionManager] No active session");
			}

			return tokenData;
		}

		bool RefreshTokens()
		{
			if (m_session)
			{
				std::string message;
				auto result = m_session->RenewTokens(message);
				if (result != CSL::AuthenticationStatus::AuthenticationStatus_Authenticated)
				{
					Base::Logger::Log(Base::LogLevel::Error, "[SessionManager] Failed to refresh tokens: {}", message);
					return false;
				}
				else
				{
					return true;
				}
			}
			Base::Logger::Log(Base::LogLevel::Error, "[SessionManager] Cannot refresh tokens: no active session");
			return false;
		}

	private:
		SESSION_OBJ m_session = nullptr;
		CloudConnectionState m_connectionState = CloudConnectionState::Disconnected;
		std::shared_ptr<Cloud::ConnectionProgress> m_progress;
		std::unique_ptr<REQUEST_PARAMS> m_params = nullptr;
		std::string m_refreshToken;
		std::filesystem::path m_workingDir;
		SessionManager &m_owner;
		std::unique_ptr<BridgeSDKLogger> m_logger;
	};

	SessionManager::~SessionManager() = default;
	SessionManager::SessionManager() : m_pImpl(std::make_unique<Impl>(*this))
	{
	}

	SessionManager::Ptr SessionManager::Create()
	{
		return Ptr(new SessionManager);
	}

	void SessionManager::Connect(ConnectionParameters::Ptr parameters)
	{
		m_pImpl->Connect(parameters);
	}

	void SessionManager::Reconnect()
	{
		m_pImpl->Reconnect();
	}

	void SessionManager::Disconnect()
	{
		m_pImpl->Disconnect();
	}

	bool SessionManager::IsConnected() const
	{
		return m_pImpl->IsConnected();
	}

	bool SessionManager::HasError() const
	{
		return m_pImpl->HasError();
	}

	TokenData SessionManager::GetTokenData() const
	{
		return m_pImpl->GetTokenData();
	}

	bool SessionManager::RefreshTokens()
	{
		return m_pImpl->RefreshTokens();
	}

	SESSION_OBJ SessionManager::GetSession()
	{
		return m_pImpl->GetSession();
	}

}
