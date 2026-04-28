//------------------------------------------------------------
// Name: MockupCloudTransactionTests.cpp
//
// Description: Tests for SyncCloudTransaction class
// Copyright (c) 2025, Leica Geosystems.  All rights reserved.
//------------------------------------------------------------

#include "MockGraphQLManager.h"
#include "MockSessionManager.h"
#include "TestHelpers.h"

#include <Cloud/Model/CloudJob.h>
#include <Cloud/Model/CloudScan.h>
#include <Cloud/Model/CloudSetup.h>
#include <Cloud/Model/CacheManager.h>
#include <Cloud/Model/LockNode.h>
#include <Cloud/Model/Node.h>
#include <Cloud/GraphQLManager.h>
#include <Cloud/SessionManager.h>
#include <Configuration/ConfigurationManager.h>
#include <Sync/SyncCloudTransaction.h>
#include <SynchronizationFramework.h>

#include <gtest/gtest.h>

using namespace Hexagon::Orion;

class MockupCloudTransactionTest : public testing::Test
{
public:
	void SetUp() override
	{
		auto &framework = SynchronizationFramework::GetInstance();
		framework.SetGraphQLManager(Cloud::MockGraphQLManager::Create());
		framework.SetSessionManager(Cloud::MockSessionManager::Create());

		auto &graphQLManager = static_cast<Cloud::MockGraphQLManager &>(framework.GetGraphQLManager());
		auto &cm = framework.GetConfigurationManager();
		auto &cache = framework.GetCacheManager();

		remoteJobId = Base::Uuid::Random();
		projectId = graphQLManager.GetProjectId();
		projectRootId = graphQLManager.GetProjectRootId();
		sceneId = graphQLManager.GetSceneId();

		cm.SetCloudJob(sceneId);

		{
			::Test::Helpers::CacheLocker locker(true);

			// Create CloudJob
			job = std::make_shared<Cloud::Model::CloudJob>();
			job->AssignRemoteJob(remoteJobId, scannerSerialNumber);
			job->SetName("Job001");
			job->SetLocalId(sceneId);
			job->SetId(sceneId);
			job->SetProjectId(projectId);
			job->SetProjectRootFolderId(projectRootId);
			job->SetSceneRootId(graphQLManager.GetSceneRootId());
			ASSERT_TRUE(job->Store());
			cache.Store(job);

			// Create CloudSetup with scan
			setup = ::Test::Helpers::CreateSetup("Setup 001", job->GetLocalId(), GetOwnerIdentifier());
			setup->Store();
			cache.Store(setup);
			job->AddSetup(setup->GetLocalId());

			scan = ::Test::Helpers::CreateScan("Scan 001", setup->GetLocalId(), GetOwnerIdentifier());
			scan->Store();
			cache.Store(scan);
			setup->AddScan(scan->GetLocalId());
		}
	}

	void TearDown() override
	{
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
	Base::Uuid sceneId;
	const std::string scannerSerialNumber = "BLK360-999999";

	Cloud::Model::CloudJob::Ptr job;
	Cloud::Model::CloudSetup::Ptr setup;
	Cloud::Model::CloudScan::Ptr scan;
};

// Test: When a session is lost and a pending transaction exists, Begin() should
// detect the stale lock held by the current user and roll it back automatically.
// After Begin(), ListLocks() should return no active lock.
TEST_F(MockupCloudTransactionTest, BeginRollsBackStaleTransactionOnSessionLost)
{
	auto &framework = SynchronizationFramework::GetInstance();
	auto &graphQLManager = framework.GetGraphQLManager();
	auto &cm = framework.GetConfigurationManager();

	// Simulate a prior session that started a transaction but never committed/rolled back
	// (i.e., "session lost" scenario)
	auto priorTransactionResult = graphQLManager.StartTransaction("StaleSyncTransaction", {{ job->GetSceneRootId() }});
	ASSERT_NE(priorTransactionResult, nullptr);
	ASSERT_EQ(priorTransactionResult->GetType(), Cloud::Model::NodeType::LocksContainer);
	auto transactionContainerId = priorTransactionResult->GetId();

	// Verify there IS a pending lock before Begin()
	auto locksBefore = graphQLManager.ListLocks(cm.GetCloudJob());
	ASSERT_NE(locksBefore, nullptr);
	ASSERT_EQ(locksBefore->GetType(), Cloud::Model::NodeType::LocksContainer);
	EXPECT_FALSE(locksBefore->GetChildren().empty()) << "Expected a pending lock before Begin()";
	EXPECT_EQ(locksBefore->GetId(), transactionContainerId)
		<< "ListLocks container ID must match the ID returned by StartTransaction";

	// Now create a new SyncCloudTransaction and call Begin()
	// Begin() should detect the stale lock and roll it back
	auto transaction = Sync::SyncCloudTransaction::Create();
	ASSERT_NO_THROW(transaction->Begin());

	// After Begin(), the stale lock should have been rolled back
	// ListLocks() should return no active lock
	auto locksAfter = graphQLManager.ListLocks(cm.GetCloudJob());
	ASSERT_NE(locksAfter, nullptr);
	ASSERT_EQ(locksAfter->GetType(), Cloud::Model::NodeType::LocksContainer);
	EXPECT_TRUE(locksAfter->GetChildren().empty()) << "Expected no pending locks after Begin() rolled back the stale transaction";
}
