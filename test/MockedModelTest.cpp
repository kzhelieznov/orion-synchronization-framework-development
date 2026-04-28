//------------------------------------------------------------
// Name: ModelTest.h
//
// Description:
// Copyright (c) 2025, Leica Geosystems.  All rights reserved.
//------------------------------------------------------------

#include "MockSessionManager.h"
#include "MockGraphQLManager.h"
#include "TestHelpers.h"

#include <Configuration/ConfigurationManager.h>
#include <Cloud/Model/CloudBundle.h>
#include <Cloud/Model/CloudJob.h>
#include <Cloud/Model/CloudScan.h>
#include <Cloud/Model/CloudSetup.h>
#include <Cloud/GraphQLManager.h>
#include <Cloud/SessionManager.h>
#include <SynchronizationFramework.h>

#include <gtest/gtest.h>

using namespace Hexagon::Orion;

class MockedModelTest : public testing::Test
{
public:
	void SetUp()
	{
		auto &framework = SynchronizationFramework::GetInstance();
		framework.SetGraphQLManager(Cloud::MockGraphQLManager::Create());
		framework.SetSessionManager(Cloud::MockSessionManager::Create());
		auto &graphQLManager = static_cast<Cloud::MockGraphQLManager &>(framework.GetGraphQLManager());

		remoteJobId = Base::Uuid::Random();
		remoteSetupId = Base::Uuid::Random();

		Configuration::ConfigurationManager &cm = framework.GetConfigurationManager();

		projectFolder.SetId(graphQLManager.GetProjectRootId());
		projectId = graphQLManager.GetProjectId();
		projectRootId = graphQLManager.GetProjectRootId();
		sceneId = graphQLManager.GetSceneId();
		try
		{
			cm.SetCloudJob(sceneId);
		}
		catch (const std::exception &e)
		{
			FAIL() << "Error: " << e.what();
		}
	}

	void TearDown()
	{
		/*auto &framework = SynchronizationFramework::GetInstance();
		auto &sm = framework.GetSessionManager();
		auto session = sm.GetSession();
		ASSERT_NE(session, nullptr);
		auto result = session->Delete(projectFolder);
		ASSERT_EQ(result, CSL::RetrieveStatus::RetrieveStatus_Successful);
		 */

		auto &framework = SynchronizationFramework::GetInstance();
		framework.SetGraphQLManager(Cloud::GraphQLManager::Create());
		framework.SetSessionManager(Cloud::SessionManager::Create());
	}

	std::string GetOwnerIdentifier() const
	{
		return Cloud::Model::CloudJob::CreateOwnerIdentifier(scannerSerialNumber, remoteJobId);
	}

	Base::Uuid projectId;
	Base::Uuid projectRootId;
	Base::Uuid remoteJobId;
	Base::Uuid remoteSetupId;
	Base::Uuid sceneId;
	CSL::CloudFolder projectFolder;
	const std::string scannerSerialNumber = "BLK360-123456";
};

TEST_F(MockedModelTest, BasicModelVerification)
{
	auto &framework = SynchronizationFramework::GetInstance();
	auto &cm = framework.GetConfigurationManager();
	auto &cloudCache = framework.GetCacheManager();
	Cloud::Model::CloudJob::Ptr job = nullptr;
	Cloud::Model::CloudSetup::Ptr setup = nullptr;
	Cloud::Model::CloudScan::Ptr scan = nullptr;

	{
		::Test::Helpers::CacheLocker locker(true);
		job = std::make_shared<Cloud::Model::CloudJob>();
		std::cout << "Create job" << std::endl;
		job->AssignRemoteJob(remoteJobId, scannerSerialNumber);
		job->SetName("Job001");
		job->SetLocalId(sceneId);
		job->SetProjectId(projectId);
		job->SetProjectRootFolderId(projectRootId);
		job->SetSceneRootId(sceneId);
		job->SetId(sceneId);
		ASSERT_TRUE(job->Store());
		cloudCache.Store(job);

		ASSERT_NE(job, nullptr);

		setup = std::make_shared<Cloud::Model::CloudSetup>();
		setup->SetOwner(GetOwnerIdentifier());
		setup->SetLocalId(Base::Uuid::Random());
		setup->SetRemoteId(GetOwnerIdentifier(), remoteSetupId);
		setup->SetParentJobId(job->GetLocalId());
		setup->SetName("Setup 001");
		setup->SetPosition({1.0, 1.0, 1.0});
		ASSERT_TRUE(setup->Store());
		ASSERT_NE(setup, nullptr);
		cloudCache.Store(setup);

		scan = std::make_shared<Cloud::Model::CloudScan>();
		scan->SetLocalId(Base::Uuid::Random());
		scan->SetOwner(GetOwnerIdentifier());
		scan->SetRemoteId(GetOwnerIdentifier(), remoteSetupId);
		scan->SetName("Scan 001");
		scan->SetParentSetupId(setup->GetLocalId());
		if (!scan->Store())
		{
			std::cout << "Error: Scan not stored in the cloud" << std::endl;
			//return;
		}
		cloudCache.Store(scan);
	}

	auto loadedJob = Cloud::Model::CloudJob::Load(job->GetId());
	ASSERT_NE(loadedJob, nullptr);
	ASSERT_EQ(loadedJob->GetRemoteJobIds().size(), 1);
	EXPECT_NE(loadedJob->GetRemoteJobIds().find(remoteJobId), loadedJob->GetRemoteJobIds().end());

	auto loadedSetup = Cloud::Model::CloudSetup::Load(setup->GetId());
	ASSERT_NE(loadedSetup, nullptr);
	EXPECT_EQ(setup->GetName(), loadedSetup->GetName());
	EXPECT_EQ(loadedSetup->GetOwnedRemoteId(), remoteSetupId);

	loadedSetup->Remove();
}

TEST_F(MockedModelTest, BasicBundleVerification)
{
	auto &framework = SynchronizationFramework::GetInstance();
	auto &cm = framework.GetConfigurationManager();
	auto &cloudCache = framework.GetCacheManager();
	Cloud::Model::CloudJob::Ptr job = nullptr;
	Cloud::Model::CloudSetup::Ptr setup = nullptr;
	Cloud::Model::CloudSetup::Ptr setup2 = nullptr;
	Cloud::Model::CloudBundle::Ptr bundle = nullptr;

	{
		::Test::Helpers::CacheLocker locker(true);
		job = std::make_shared<Cloud::Model::CloudJob>();
		std::cout << "Create job" << std::endl;
		job->AssignRemoteJob(remoteJobId, scannerSerialNumber);
		job->SetName("Job001");
		job->SetProjectId(projectId);
		job->SetProjectRootFolderId(projectRootId);
		job->SetId(sceneId);
		job->SetLocalId(sceneId);
		job->SetSceneRootId(sceneId);
		ASSERT_TRUE(job->Store());
		ASSERT_NE(job, nullptr);
		cloudCache.Store(job);

		setup = std::make_shared<Cloud::Model::CloudSetup>();
		setup->SetLocalId(Base::Uuid::Random());
		setup->SetOwner(GetOwnerIdentifier());
		setup->SetRemoteId(GetOwnerIdentifier(), remoteSetupId);
		setup->SetParentJobId(job->GetLocalId());
		setup->SetName("Setup 001");
		setup->SetPosition({1.0, 1.0, 1.0});
		ASSERT_TRUE(setup->Store());
		ASSERT_NE(setup, nullptr);
		cloudCache.Store(setup);

		setup2 = std::make_shared<Cloud::Model::CloudSetup>();
		setup2->SetLocalId(Base::Uuid::Random());
		setup2->SetOwner(GetOwnerIdentifier());
		setup2->SetRemoteId(GetOwnerIdentifier(), Base::Uuid::Random());
		setup2->SetParentJobId(job->GetLocalId());
		setup2->SetName("Setup 002");
		setup2->SetPosition({2.0, 2.0, 2.0});
		ASSERT_TRUE(setup2->Store());
		ASSERT_NE(setup2, nullptr);
		cloudCache.Store(setup2);

		bundle = std::make_shared<Cloud::Model::CloudBundle>();
		bundle->SetName("Bundle 001");
		bundle->SetLocalId(Base::Uuid::Random());
		bundle->SetParentJobId(job->GetLocalId());
		bundle->AddSetup(setup->GetLocalId());
		bundle->AddSetup(setup2->GetLocalId());
		ASSERT_TRUE(bundle->Store());
		ASSERT_NE(bundle, nullptr);
		cloudCache.Store(bundle);

		setup->SetParentBundleId(bundle->GetLocalId());
		setup2->SetParentBundleId(bundle->GetLocalId());
		ASSERT_TRUE(setup->Store());
		ASSERT_TRUE(setup2->Store());
	}
	// FIXME: Setups in cache will not be updated...

	auto loadedJob = Cloud::Model::CloudJob::Load(job->GetLocalId());
	ASSERT_NE(loadedJob, nullptr);
	ASSERT_EQ(loadedJob->GetRemoteJobIds().size(), 1);
	EXPECT_NE(loadedJob->GetRemoteJobIds().find(remoteJobId), loadedJob->GetRemoteJobIds().end());

	auto loadedSetup = Cloud::Model::CloudSetup::Load(setup->GetId());
	ASSERT_NE(loadedSetup, nullptr);
	EXPECT_EQ(setup->GetName(), loadedSetup->GetName());
	EXPECT_EQ(loadedSetup->GetOwnedRemoteId(), remoteSetupId);
	EXPECT_EQ(loadedSetup->GetParentBundleId(), bundle->GetLocalId());

	auto loadedSetup2 = Cloud::Model::CloudSetup::Load(setup2->GetId());
	ASSERT_NE(loadedSetup2, nullptr);
	EXPECT_EQ(setup2->GetName(), loadedSetup2->GetName());
	EXPECT_EQ(loadedSetup2->GetOwnedRemoteId(), setup2->GetOwnedRemoteId());
	EXPECT_EQ(loadedSetup2->GetParentBundleId(), bundle->GetLocalId());

	auto loadedBundle = Cloud::Model::CloudBundle::Load(bundle->GetId());
	ASSERT_NE(loadedBundle, nullptr);
	EXPECT_EQ(loadedBundle->GetName(), bundle->GetName());
	EXPECT_EQ(loadedBundle->GetParentJobId(), job->GetLocalId());
	ASSERT_EQ(loadedBundle->GetSetupIds().size(), 2);
	EXPECT_EQ(loadedBundle->GetSetupIds().at(0), setup->GetLocalId());
	EXPECT_EQ(loadedBundle->GetSetupIds().at(1), setup2->GetLocalId());

	//loadedSetup->Remove();
}

