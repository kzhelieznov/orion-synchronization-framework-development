//------------------------------------------------------------
// Name: TestConnectionParameters.h
//
// Description: TestConnectionParameters class header
// Copyright (c) 2025, Leica Geosystems.  All rights reserved.
//------------------------------------------------------------

#ifndef __HEXAGON_ORION_TEST_CONNECTION_PARAMETERS_H__
#define __HEXAGON_ORION_TEST_CONNECTION_PARAMETERS_H__

#include "Cloud/ConnectionParameters.h"

namespace Hexagon::Orion::Test
{
	class TestConnectionParameters : public Cloud::ConnectionParameters
	{
	public:
		using Ptr = std::shared_ptr<TestConnectionParameters>;

		static Ptr Create();

		~TestConnectionParameters() override;

		// Getters - return predefined constants
		const std::string &GetClientId() const override;
		const std::string &GetClientSecret() const override;
		const std::string &GetClientPort() const override;
		const std::string &GetTokenEndPoint() const override;
		const std::string &GetAuthEndPoint() const override;
		const std::string &GetLogoutUrl() const override;
		const std::string &GetHostUri() const override;
		const std::string &GetHxDREndPoint() const override;
		const std::string &GetClientName() const override;
		const std::string &GetRedirectUrl() const override;
		const std::string &GetRefreshToken() const override;
		const std::string &GetAccessToken() const override;
		const bool &GetEnableSilentLogin() const override;
		bool GetEnableBridgeSDKLogger() const override;

		// Setters - do nothing
		void SetClientId(const std::string &value) override;
		void SetClientSecret(const std::string &value) override;
		void SetClientPort(const std::string &value) override;
		void SetTokenEndPoint(const std::string &value) override;
		void SetAuthEndPoint(const std::string &value) override;
		void SetLogoutUrl(const std::string &value) override;
		void SetHostUri(const std::string &value) override;
		void SetHxDREndPoint(const std::string &value) override;
		void SetClientName(const std::string &value) override;
		void SetRedirectUrl(const std::string &value) override;
		void SetRefreshToken(const std::string &value) override;
		void SetAccessToken(const std::string &value) override;
		void SetEnableSilentLogin(bool value) override;
		void SetEnableBridgeSDKLogger(bool value) override;

	private:
		TestConnectionParameters();
	};
}

#endif // __HEXAGON_ORION_TEST_CONNECTION_PARAMETERS_H__
