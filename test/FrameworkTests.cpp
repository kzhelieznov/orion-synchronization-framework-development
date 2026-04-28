//------------------------------------------------------------
// Name: ModelTest.h
//
// Description:
// Copyright (c) 2025, Leica Geosystems.  All rights reserved.
//------------------------------------------------------------

#include "AuthManagerFactory.h"
#include "IAuthManager.h"
#include "TestHelpers.h"

#include <Configuration/ConfigurationManager.h>
#include <Cloud/GraphQLManager.h>
#include <Cloud/Model/CloudJob.h>
#include <Cloud/Model/SceneNode.h>
#include <Cloud/SessionManager.h>
#include <Cloud/UploadDelegate.h>
#include <Event/EventHandler.h>
#include <SynchronizationFramework.h>

#include <chrono>
#include <fstream>
#include <future>
#include <gtest/gtest.h>
#include <thread>

using namespace Hexagon::Orion;


class FrameworkTests : public testing::Test
{
public:
	static void SetUpTestSuite()
	{
		authManager = AuthManagerFactory::Create();
		authManager->Login();
		authManager->WaitForConnection();
	}

	static void TearDownTestSuite()
	{
		authManager->Logout();
		authManager.reset();
	}

	void SetUp()
	{
		auto &framework = SynchronizationFramework::GetInstance();
		auto &sm = framework.GetSessionManager();

		auto session = sm.GetSession();
		ASSERT_NE(session, nullptr);

		CSL::CloudFolder root;
		root.SetFolderType(CSL::FolderType::FolderType_Root);
		auto result = session->CreateFolder("OrionTest", root, projectFolder);
		ASSERT_EQ(result, CSL::FileUploadStatus::FileUploadStatus_UploadCompleted);

		Configuration::ConfigurationManager &cm = framework.GetConfigurationManager();
		cm.SetCacheStoragePath(std::filesystem::temp_directory_path());
		cm.SetPersistentBinariesPath(std::filesystem::temp_directory_path());

	}

	void TearDown()
	{
		auto &framework = SynchronizationFramework::GetInstance();
		auto &sm = framework.GetSessionManager();
		auto session = sm.GetSession();
		ASSERT_NE(session, nullptr);
		auto result = session->Delete(projectFolder);
		ASSERT_EQ(result, CSL::RetrieveStatus::RetrieveStatus_Successful);
	}

	static inline IAuthManager::Ptr authManager;
	CSL::CloudFolder projectFolder;
};

TEST_F(FrameworkTests, JoinToCloudAssetsTest)
{
	auto &framework = SynchronizationFramework::GetInstance();
	auto &graphQLManager = framework.GetGraphQLManager();
	auto sceneNode = graphQLManager.CreateScene(projectFolder.GetProjectId(), "TestJob");
	ASSERT_FALSE(sceneNode == nullptr);
	ASSERT_FALSE(sceneNode->GetId().IsNull());
	RemoteInfo remoteInfo {
		.remoteId = Base::Uuid::Random(),
		.remoteName = "Job 001",
		.serialNumber = "RTC360-123456",
		.isActive = true
	};

	{
		Hexagon::Orion::Test::Helpers::CacheLocker locker(false);
		framework.OpenProject(sceneNode->GetId());
	}
	framework.AttachJobs({remoteInfo});

	auto loadedJob = Cloud::Model::CloudJob::Load(sceneNode->GetId());

	EXPECT_EQ(loadedJob->GetRemoteJobIds().size(), 1);
	const auto &properties = loadedJob->GetRemoteJobProperties(remoteInfo.remoteId);
	EXPECT_EQ(properties.m_scannerSerialNumber, remoteInfo.serialNumber);
	ASSERT_FALSE(loadedJob->GetAssetsFolderId(remoteInfo.remoteId).IsNull());
	ASSERT_FALSE(loadedJob->GetCustomMetadataId().IsNull());	
}

TEST_F(FrameworkTests, OpenProjectWithoutTransactionShouldThrow)
{
	auto &framework = SynchronizationFramework::GetInstance();
	auto &graphQLManager = framework.GetGraphQLManager();
	auto sceneNode = graphQLManager.CreateScene(projectFolder.GetProjectId(), "TestJob");
	ASSERT_FALSE(sceneNode == nullptr);
	ASSERT_FALSE(sceneNode->GetId().IsNull());

	EXPECT_ANY_THROW(framework.OpenProject(sceneNode->GetId()));
}
