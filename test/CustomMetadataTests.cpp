//------------------------------------------------------------
// Name: CustomMetadataTests.cpp
//
// Description: Tests for custom metadata requests in the HxDR
// Copyright (c) 2025, Leica Geosystems.  All rights reserved.
//------------------------------------------------------------

#include "AuthManagerFactory.h"
#include "IAuthManager.h"
#include "TestHelpers.h"

#include <Configuration/ConfigurationManager.h>
#include <Cloud/GraphQLManager.h>
#include <Cloud/Model/CustomMetadataNode.h>
#include <Cloud/Model/Node.h>
#include <Cloud/Model/CloudJob.h>
#include <Cloud/Model/CloudScan.h>
#include <Cloud/Model/CloudSetup.h>
#include <Cloud/SessionManager.h>
#include <Cloud/UploadDelegate.h>
#include <Event/EventHandler.h>
#include <SynchronizationFramework.h>

#include <chrono>
#include <fstream>
#include <future>
#include <gtest/gtest.h>
#include <nlohmann/json.hpp>
#include <thread>

using namespace Hexagon::Orion;

namespace
{
	constexpr auto kCustomMetadataPayload =
	R"(
	{
			"result": true,
			"message": "Custom metadata created successfully",
			"array": [ "item1", "item2", "item3" ],
			"nested": {
				"key1": "value1",
				"key2": "value2"
			}
	}
	)";

	void VerifyCustomMetadataContent(const Cloud::Model::CustomMetadataNode &cmdNode)
	{
		auto object = nlohmann::json::from_bson(cmdNode.GetDocument());
		ASSERT_TRUE(object.contains("result"));
		EXPECT_TRUE(object["result"].get<bool>());
		ASSERT_TRUE(object.contains("message"));
		EXPECT_EQ(object["message"].get<std::string>(), "Custom metadata created successfully");
		ASSERT_TRUE(object.contains("array"));
		ASSERT_TRUE(object["array"].is_array());
		EXPECT_EQ(object["array"].size(), 3);
		ASSERT_TRUE(object.contains("nested"));
		ASSERT_TRUE(object["nested"].is_object());
		ASSERT_TRUE(object["nested"].contains("key1"));
		EXPECT_EQ(object["nested"]["key1"].get<std::string>(), "value1");
		ASSERT_TRUE(object["nested"].contains("key2"));
		EXPECT_EQ(object["nested"]["key2"].get<std::string>(), "value2");
	}
}

class CustomMetadataTests : public testing::Test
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
		auto &gm = framework.GetGraphQLManager();

		remoteJobId = Base::Uuid::Random();
		remoteSetupId = Base::Uuid::Random();
		auto session = sm.GetSession();
		ASSERT_NE(session, nullptr);

		CSL::CloudFolder root;
		root.SetFolderType(CSL::FolderType::FolderType_Root);
		auto result = session->CreateFolder("OrionTest", root, projectFolder);
		ASSERT_EQ(result, CSL::FileUploadStatus::FileUploadStatus_UploadCompleted);

		Configuration::ConfigurationManager &cm = framework.GetConfigurationManager();
		projectId = projectFolder.GetProjectId();
		rootId = projectFolder.GetId();
		auto scene = gm.CreateScene(projectId, "Job001");
		ASSERT_NE(scene, nullptr);
		cloudJobId = scene->GetId();
		ASSERT_FALSE(cloudJobId.IsNull());
		{
			Hexagon::Orion::Test::Helpers::CacheLocker locker(true);
			framework.OpenProject(cloudJobId);
		}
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

	void FindCustomMetadata(const Cloud::Model::Node::Ptr &node, std::vector<Cloud::Model::CustomMetadataNode *> &customMetadataNodes)
	{
		if (node->GetType() == Cloud::Model::NodeType::CustomMetadata)
		{
			customMetadataNodes.push_back(static_cast<Cloud::Model::CustomMetadataNode *>(node.get()));
		}
		for (const auto &child : node->GetChildren())
		{
			FindCustomMetadata(child, customMetadataNodes);
		}
	}

	static inline IAuthManager::Ptr authManager;
	Base::Uuid projectId;
	Base::Uuid cloudJobId;
	Base::Uuid remoteJobId;
	Base::Uuid remoteSetupId;
	Base::Uuid scanAssetId;
	Base::Uuid rootId;
	CSL::CloudFolder projectFolder;
};

TEST_F(CustomMetadataTests, BasicVerification)
{
	constexpr auto serialNumber = "RTC360-123456";
	auto &framework = SynchronizationFramework::GetInstance();
	auto &sm = framework.GetSessionManager();
	auto &cm = framework.GetConfigurationManager();
	auto &gm = framework.GetGraphQLManager();
	auto &cache = framework.GetCacheManager();

	auto session = sm.GetSession();
	::Test::Helpers::CacheLocker locker(true);
	std::vector<Cloud::Model::CustomMetadataNode *> customMetadataNodes;
	ASSERT_NE(session, nullptr);

	auto job = Cloud::Model::CloudJob::Load(cloudJobId);
	ASSERT_NE(job, nullptr);
	std::cout << "Create job" << std::endl;
	job->AssignRemoteJob(remoteJobId, serialNumber);
	job->SetLocalId(cloudJobId);
	job->SetName("Job001");
	job->SetProjectId(projectId);
	job->SetProjectRootFolderId(rootId);
	ASSERT_TRUE(job->Store());
	ASSERT_NE(job, nullptr);
	cache.Store(job);
	
	const auto ownerIdentifier = Cloud::Model::CloudJob::CreateOwnerIdentifier(serialNumber, remoteJobId);
	auto sceneCMD = gm.CreateCustomMetadata(job->GetId(), Cloud::Model::NodeType::Scene,
						kCustomMetadataPayload);
	ASSERT_NE(sceneCMD, nullptr);
	auto sceneWitchCMD = gm.GetSceneDetails(job->GetId());
	ASSERT_NE(sceneWitchCMD, nullptr);
	FindCustomMetadata(sceneWitchCMD, customMetadataNodes);
	ASSERT_FALSE(customMetadataNodes.empty());
	auto cmdNode = customMetadataNodes.back();
	ASSERT_NE(cmdNode, nullptr);

	EXPECT_EQ(cmdNode->GetVersion(), 1);
	EXPECT_EQ(cmdNode->GetParentId(), job->GetId());
	EXPECT_EQ(cmdNode->GetParentType(), "SCENE");
	VerifyCustomMetadataContent(*cmdNode);

	auto setup = std::make_shared<Cloud::Model::CloudSetup>();
	setup->SetOwner(ownerIdentifier);
	setup->SetLocalId(Base::Uuid::Random());
	setup->SetRemoteId(ownerIdentifier, remoteSetupId);
	setup->SetParentJobId(job->GetLocalId());
	setup->SetName("Setup 001");
	setup->SetPosition({1.0, 1.0, 1.0});
	ASSERT_TRUE(setup->Store());
	ASSERT_NE(setup, nullptr);
	cache.Store(setup);

	auto groupNodeCmd = gm.CreateCustomMetadata(setup->GetId(), Cloud::Model::NodeType::SceneGroupNode,
						    kCustomMetadataPayload);
	ASSERT_NE(groupNodeCmd, nullptr);
	auto sceneGroupNodeWithCMD = gm.GetSceneNodeDetails(setup->GetId());
	ASSERT_NE(sceneGroupNodeWithCMD, nullptr);
	customMetadataNodes.clear();
	FindCustomMetadata(sceneGroupNodeWithCMD, customMetadataNodes);
	ASSERT_FALSE(customMetadataNodes.empty());
	cmdNode = customMetadataNodes.back();
	ASSERT_NE(cmdNode, nullptr);

	EXPECT_EQ(cmdNode->GetVersion(), 1);
	EXPECT_EQ(cmdNode->GetParentId(), setup->GetId());
	EXPECT_EQ(cmdNode->GetParentType(), "SCENE_NODE");
	VerifyCustomMetadataContent(*cmdNode);

	auto scan = std::make_shared<Cloud::Model::CloudScan>();
	scan->SetLocalId(Base::Uuid::Random());
	scan->SetOwner(ownerIdentifier);
	scan->SetRemoteId(ownerIdentifier, remoteSetupId);
	scan->SetName("Scan 001");
	scan->SetParentSetupId(setup->GetLocalId());
	ASSERT_TRUE(scan->Store());

	auto leafNodeCmd = gm.CreateCustomMetadata(scan->GetId(), Cloud::Model::NodeType::SceneGroupNode,
						    kCustomMetadataPayload);
	ASSERT_NE(leafNodeCmd, nullptr);
	auto sceneLeafNodeWithCMD = gm.GetSceneNodeDetails(scan->GetId());
	ASSERT_NE(sceneLeafNodeWithCMD, nullptr);
	customMetadataNodes.clear();
	FindCustomMetadata(sceneLeafNodeWithCMD, customMetadataNodes);
	ASSERT_FALSE(customMetadataNodes.empty());
	cmdNode = customMetadataNodes.back();
	ASSERT_NE(cmdNode, nullptr);

	EXPECT_EQ(cmdNode->GetVersion(), 1);
	EXPECT_EQ(cmdNode->GetParentId(), scan->GetId());
	EXPECT_EQ(cmdNode->GetParentType(), "SCENE_NODE");
	VerifyCustomMetadataContent(*cmdNode);
}


