//------------------------------------------------------------
// Name: CloudTransactionTests.cpp
//
// Description: Functional tests for SyncCloudTransaction (real cloud session)
// Copyright (c) 2025, Leica Geosystems.  All rights reserved.
//------------------------------------------------------------

#include "AuthManagerFactory.h"
#include "IAuthManager.h"
#include "TestHelpers.h"

#include <Cloud/GraphQLManager.h>
#include <Cloud/Model/CacheManager.h>
#include <Cloud/Model/CloudJob.h>
#include <Cloud/Model/CloudObject.h>
#include <Cloud/Model/CloudScan.h>
#include <Cloud/Model/CloudSetup.h>
#include <Cloud/Model/LockNode.h>
#include <Cloud/Model/Node.h>
#include <Cloud/SessionManager.h>
#include <Configuration/ConfigurationManager.h>
#include <Sync/SyncCloudTransaction.h>
#include <SynchronizationFramework.h>

#include <gtest/gtest.h>

using namespace Hexagon::Orion;

class CloudTransactionTest : public testing::Test
{
public:
	void SetUp() override
	{
		authManager = AuthManagerFactory::Create();
		authManager->Login();
		authManager->WaitForConnection();

		auto &framework = SynchronizationFramework::GetInstance();
		auto &gm = framework.GetGraphQLManager();
		auto &sm = framework.GetSessionManager();
		auto &cache = framework.GetCacheManager();
		auto &cm = framework.GetConfigurationManager();

		remoteJobId = Base::Uuid::Random();

		auto session = sm.GetSession();
		ASSERT_NE(session, nullptr);

		CSL::CloudFolder root;
		root.SetFolderType(CSL::FolderType::FolderType_Root);
		auto result = session->CreateFolder("OrionTransactionTest", root, projectFolder);
		ASSERT_EQ(result, CSL::FileUploadStatus::FileUploadStatus_UploadCompleted);

		projectId = projectFolder.GetProjectId();
		auto scene = gm.CreateScene(projectId, "TransactionTestJob");
		ASSERT_NE(scene, nullptr);
		cloudJobId = scene->GetId();
		ASSERT_FALSE(cloudJobId.IsNull());
		cm.SetCloudJob(cloudJobId);

		testDir = std::filesystem::temp_directory_path() / "OrionTransactionTest";
		if (std::filesystem::exists(testDir))
		{
			std::filesystem::remove_all(testDir);
		}
		std::filesystem::create_directories(testDir);
		cm.SetCacheStoragePath(testDir);
		cm.SetPersistentBinariesPath(testDir);

		auto job = Cloud::Model::CloudJob::Load(cloudJobId);
		ASSERT_NE(job, nullptr);
		job->AssignRemoteJob(remoteJobId, scannerSerialNumber);
		job->SetLocalId(cloudJobId);
		job->SetName("TransactionTestJob");
		job->SetProjectId(projectId);
		job->SetProjectRootFolderId(projectFolder.GetId());
		ASSERT_TRUE(job->Store());

		sceneRootId = job->GetSceneRootId();

		{
			::Test::Helpers::CacheLocker locker(true);
			cache.Store(job);

			auto setup = ::Test::Helpers::CreateSetup("Setup 001",
								  Cloud::Model::GetModelId(cloudJobId),
								  GetOwnerIdentifier());
			ASSERT_TRUE(setup->Store());
			cache.Store(setup);
			job->AddSetup(setup->GetLocalId());

			auto scan = ::Test::Helpers::CreateScan("Scan 001",
								setup->GetLocalId(),
								GetOwnerIdentifier());
			ASSERT_TRUE(scan->Store());
			cache.Store(scan);
			setup->AddScan(scan->GetLocalId());
		}
	}

	void TearDown() override
	{
		std::filesystem::remove_all(testDir);

		auto &framework = SynchronizationFramework::GetInstance();
		auto &sm = framework.GetSessionManager();
		auto session = sm.GetSession();
		if (session)
		{
			session->Delete(projectFolder);
		}
		authManager->Logout();
	}

	std::string GetOwnerIdentifier() const
	{
		return Cloud::Model::CloudJob::CreateOwnerIdentifier(scannerSerialNumber, remoteJobId);
	}

	IAuthManager::Ptr authManager;
	CSL::CloudFolder projectFolder;
	Base::Uuid projectId;
	Base::Uuid remoteJobId;
	Base::Uuid cloudJobId;
	Base::Uuid sceneRootId;
	std::filesystem::path testDir;
	const std::string scannerSerialNumber = "BLK360-987654";
};

// Test: When a session is lost and a pending transaction exists, Begin() should
// detect the stale lock held by the current user and roll it back automatically.
// After Begin(), ListLocks() should return no active lock.
TEST_F(CloudTransactionTest, BeginRollsBackStaleTransactionOnSessionLost)
{
	auto &framework = SynchronizationFramework::GetInstance();
	auto &gm = framework.GetGraphQLManager();
	auto &cm = framework.GetConfigurationManager();

	// Simulate a prior session that started a transaction but never committed/rolled back
	// (i.e., "session lost" scenario)
	auto priorTransactionResult = gm.StartTransaction("StaleSyncTransaction", {{ sceneRootId }});
	ASSERT_NE(priorTransactionResult, nullptr);
	ASSERT_EQ(priorTransactionResult->GetType(), Cloud::Model::NodeType::LocksContainer);

	// Verify there IS a pending lock before Begin()
	auto locksBefore = gm.ListLocks(cm.GetCloudJob());
	ASSERT_NE(locksBefore, nullptr);
	ASSERT_EQ(locksBefore->GetType(), Cloud::Model::NodeType::LocksContainer);
	EXPECT_FALSE(locksBefore->GetChildren().empty()) << "Expected a pending lock before Begin()";

	// Now create a new SyncCloudTransaction and call Begin()
	// Begin() should detect the stale lock held by the current user and roll it back
	auto transaction = Sync::SyncCloudTransaction::Create();
	ASSERT_NO_THROW(transaction->Begin());

	// After Begin(), the stale lock should have been rolled back
	// ListLocks() should return no active lock
	auto locksAfter = gm.ListLocks(cm.GetCloudJob());
	ASSERT_NE(locksAfter, nullptr);
	ASSERT_EQ(locksAfter->GetType(), Cloud::Model::NodeType::LocksContainer);
	EXPECT_TRUE(locksAfter->GetChildren().empty()) << "Expected no pending locks after Begin() rolled back the stale transaction";
}
