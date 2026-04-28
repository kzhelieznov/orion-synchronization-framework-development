//------------------------------------------------------------
// Name: TestConnectionParameters.cpp
//
// Description: TestConnectionParameters class implementation
// Copyright (c) 2025, Leica Geosystems.  All rights reserved.
//------------------------------------------------------------

#include "TestConnectionParameters.h"

namespace
{
	const std::string kClientId = "6sk80viova31k97g86s5pe842p";
	const std::string kClientSecret = "1hfsqjrvd4nce8ibgkcc3n8h79sggiprj7runq4ba7nlqb3h6enh";
	const std::string kClientPort = "3012";
	const std::string kTokenEndPoint = "https://hxdr-uat-dr-userpool-cgn.auth.eu-west-1.amazoncognito.com/oauth2/token";
	const std::string kAuthEndPoint = "https://hxdr-uat-dr-userpool-cgn.auth.eu-west-1.amazoncognito.com/oauth2/authorize";
	const std::string kLogoutUrl = "https://hxdr-uat-dr-userpool-cgn.auth.eu-west-1.amazoncognito.com/logout";
	const std::string kHostUri = "https://uat-hxdr.com/";
	const std::string kHxDREndPoint = "https://uat-hxdr.com/";
	const std::string kClientName = "Orion Synchronization Framework";
	const std::string kRedirectUrl = "";
	const std::string kRefreshToken = "";
	const std::string kAccessToken = "";
	const bool kEnableSilentLogin = false;
	const bool kEnableBridgeSDKLogger = false;
}

namespace Hexagon::Orion::Test
{
	TestConnectionParameters::TestConnectionParameters()
	{
	}

	TestConnectionParameters::~TestConnectionParameters() = default;

	TestConnectionParameters::Ptr TestConnectionParameters::Create()
	{
		return Ptr(new TestConnectionParameters);
	}

	// Getters - return predefined constants
	const std::string &TestConnectionParameters::GetClientId() const
	{
		return kClientId;
	}

	const std::string &TestConnectionParameters::GetClientSecret() const
	{
		return kClientSecret;
	}

	const std::string &TestConnectionParameters::GetClientPort() const
	{
		return kClientPort;
	}

	const std::string &TestConnectionParameters::GetTokenEndPoint() const
	{
		return kTokenEndPoint;
	}

	const std::string &TestConnectionParameters::GetAuthEndPoint() const
	{
		return kAuthEndPoint;
	}

	const std::string &TestConnectionParameters::GetLogoutUrl() const
	{
		return kLogoutUrl;
	}

	const std::string &TestConnectionParameters::GetHostUri() const
	{
		return kHostUri;
	}

	const std::string &TestConnectionParameters::GetHxDREndPoint() const
	{
		return kHxDREndPoint;
	}

	const std::string &TestConnectionParameters::GetClientName() const
	{
		return kClientName;
	}

	const std::string &TestConnectionParameters::GetRedirectUrl() const
	{
		return kRedirectUrl;
	}

	const std::string &TestConnectionParameters::GetRefreshToken() const
	{
		return kRefreshToken;
	}

	const std::string &TestConnectionParameters::GetAccessToken() const
	{
		return kAccessToken;
	}

	const bool &TestConnectionParameters::GetEnableSilentLogin() const
	{
		return kEnableSilentLogin;
	}

	bool TestConnectionParameters::GetEnableBridgeSDKLogger() const
	{
		return kEnableBridgeSDKLogger;
	}

	// Setters - do nothing
	void TestConnectionParameters::SetClientId(const std::string &value)
	{
		// Do nothing
	}

	void TestConnectionParameters::SetClientSecret(const std::string &value)
	{
		// Do nothing
	}

	void TestConnectionParameters::SetClientPort(const std::string &value)
	{
		// Do nothing
	}

	void TestConnectionParameters::SetTokenEndPoint(const std::string &value)
	{
		// Do nothing
	}

	void TestConnectionParameters::SetAuthEndPoint(const std::string &value)
	{
		// Do nothing
	}

	void TestConnectionParameters::SetLogoutUrl(const std::string &value)
	{
		// Do nothing
	}

	void TestConnectionParameters::SetHostUri(const std::string &value)
	{
		// Do nothing
	}

	void TestConnectionParameters::SetHxDREndPoint(const std::string &value)
	{
		// Do nothing
	}

	void TestConnectionParameters::SetClientName(const std::string &value)
	{
		// Do nothing
	}

	void TestConnectionParameters::SetRedirectUrl(const std::string &value)
	{
		// Do nothing
	}

	void TestConnectionParameters::SetRefreshToken(const std::string &value)
	{
		// Do nothing
	}

	void TestConnectionParameters::SetAccessToken(const std::string &value)
	{
		// Do nothing
	}

	void TestConnectionParameters::SetEnableSilentLogin(bool value)
	{
		// Do nothing
	}

	void TestConnectionParameters::SetEnableBridgeSDKLogger(bool value)
	{
		// Do nothing
	}
}
