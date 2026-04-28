//------------------------------------------------------------
// Name: ModelCacheTest.h
//
// Description:
// Copyright (c) 2025, Leica Geosystems.  All rights reserved.
//------------------------------------------------------------

#include "MockSessionManager.h"
#include "MockGraphQLManager.h"
#include "TestHelpers.h"

#include <Configuration/ConfigurationManager.h>
#include <Cloud/Model/CacheManager.h>
#include <Cloud/Model/CloudBundle.h>
#include <Cloud/Model/CloudJob.h>
#include <Cloud/Model/CloudScan.h>
#include <Cloud/Model/CloudSetup.h>
#include <Cloud/GraphQLManager.h>
#include <Cloud/SessionManager.h>
#include <SynchronizationFramework.h>

#include <gtest/gtest.h>

using namespace Hexagon::Orion;

namespace
{
	void CompareGeneric(const Cloud::Model::CloudObject::Ptr &lhs,
			    const Cloud::Model::CloudObject::Ptr &rhs)
	{
		EXPECT_EQ(lhs->GetId(), rhs->GetId());
		EXPECT_EQ(lhs->GetLocalId(), rhs->GetLocalId());
		EXPECT_EQ(lhs->GetName(), rhs->GetName());
		if (lhs->GetType() != DataModel::DataType::Job)
		{
			EXPECT_EQ(lhs->GetOwnedRemoteId(), rhs->GetOwnedRemoteId());
		}
		EXPECT_EQ(lhs->GetType(), rhs->GetType());
		EXPECT_EQ(lhs->GetModificationTime(), rhs->GetModificationTime());
		EXPECT_EQ(lhs->IsVisible(), rhs->IsVisible());
	}
	void CompareJobs(const Cloud::Model::CloudJob::Ptr &lhs,
			 const Cloud::Model::CloudJob::Ptr &rhs,
			 const Base::Uuid &remoteJobId)
	{
		CompareGeneric(lhs, rhs);
		EXPECT_EQ(lhs->GetRemoteJobIds(), rhs->GetRemoteJobIds());
		EXPECT_EQ(lhs->GetSetupIds(), rhs->GetSetupIds());
		EXPECT_EQ(lhs->GetProjectId(), rhs->GetProjectId());
		EXPECT_EQ(lhs->GetSceneRootId(), rhs->GetSceneRootId());
		EXPECT_EQ(lhs->GetProjectRootFolderId(), rhs->GetProjectRootFolderId());
		EXPECT_EQ(lhs->GetOrigin(), rhs->GetOrigin());
		EXPECT_EQ(lhs->GetTagIds(), rhs->GetTagIds());
		EXPECT_FALSE(lhs->GetAssetsFolderId(remoteJobId).IsNull());
		EXPECT_EQ(lhs->GetAssetsFolderId(remoteJobId), rhs->GetAssetsFolderId(remoteJobId));
		EXPECT_EQ(lhs->GetScannerSerialNumber(remoteJobId), rhs->GetScannerSerialNumber(remoteJobId));
	}
	void CompareSetups(const Cloud::Model::CloudSetup::Ptr &lhs,
			   const Cloud::Model::CloudSetup::Ptr &rhs)
	{
		CompareGeneric(lhs, rhs);
		EXPECT_EQ(lhs->GetScale(), rhs->GetScale());
		EXPECT_EQ(lhs->GetPosition(), rhs->GetPosition());
		EXPECT_EQ(lhs->GetRotation(), rhs->GetRotation());
		EXPECT_EQ(lhs->GetScanIds(), rhs->GetScanIds());
		EXPECT_EQ(lhs->GetParentJobId(), rhs->GetParentJobId());
		EXPECT_EQ(lhs->GetParentBundleId(), rhs->GetParentBundleId());
		EXPECT_EQ(lhs->GetTagIds(), rhs->GetTagIds());
		EXPECT_EQ(lhs->GetAssetFolderId(), rhs->GetAssetFolderId());
	}

	void CompareScans(const Cloud::Model::CloudScan::Ptr &lhs,
			  const Cloud::Model::CloudScan::Ptr &rhs)
	{
		CompareGeneric(lhs, rhs);
		EXPECT_EQ(lhs->GetScanType(), rhs->GetScanType());
		EXPECT_EQ(lhs->GetScannerSettings(), rhs->GetScannerSettings());
		EXPECT_EQ(lhs->GetParentSetupId(), rhs->GetParentSetupId());
		EXPECT_EQ(lhs->GetScanDataAssetId(), rhs->GetScanDataAssetId());
		EXPECT_EQ(lhs->GetPanorama(), rhs->GetPanorama());
		EXPECT_EQ(lhs->GetRawImages(), rhs->GetRawImages());
		EXPECT_EQ(lhs->GetLwpo(), rhs->GetLwpo());
		EXPECT_THROW(lhs->GetRaw(), std::runtime_error);
		EXPECT_THROW(lhs->GetHspc(), std::runtime_error);
		EXPECT_THROW(lhs->GetE57(), std::runtime_error);
	}

	void CompareBundles(const Cloud::Model::CloudBundle::Ptr &lhs,
			    const Cloud::Model::CloudBundle::Ptr &rhs)
	{
		CompareGeneric(lhs, rhs);
		EXPECT_EQ(lhs->GetParentJobId(), rhs->GetParentJobId());
		EXPECT_EQ(lhs->GetSetupIds(), rhs->GetSetupIds());
		ASSERT_EQ(lhs->GetLinks().size(), rhs->GetLinks().size());
		for (size_t i = 0; i < lhs->GetLinks().size(); ++i)
		{
			const auto &leftLink = lhs->GetLinks().at(i);
			const auto &rightLink = rhs->GetLinks().at(i);
			EXPECT_EQ(leftLink.m_setupFrom, rightLink.m_setupFrom);
			EXPECT_EQ(leftLink.m_setupTo, rightLink.m_setupTo);
			EXPECT_EQ(leftLink.m_linkType, rightLink.m_linkType);
			EXPECT_EQ(leftLink.m_quality, rightLink.m_quality);
			EXPECT_EQ(leftLink.m_locked, rightLink.m_locked);
			EXPECT_EQ(leftLink.m_offset, rightLink.m_offset);
		}
	}
}

class ModelCacheTest : public testing::Test
{
public:
	void SetUp()
	{
		auto &framework = SynchronizationFramework::GetInstance();
		framework.SetGraphQLManager(Cloud::MockGraphQLManager::Create());
		framework.SetSessionManager(Cloud::MockSessionManager::Create());
		auto &graphQLManager = static_cast<Cloud::MockGraphQLManager &>(framework.GetGraphQLManager());

		Configuration::ConfigurationManager &cm = framework.GetConfigurationManager();
		auto tempDir = std::filesystem::temp_directory_path() / "OrionModelCacheTest";
		cm.SetCacheStoragePath(tempDir);
		cm.SetPersistentStoragePath(tempDir);
		cm.SetPersistentBinariesPath(tempDir);

		sceneId = graphQLManager.GetSceneId();
		projectId = graphQLManager.GetProjectId();
		projectRootId = graphQLManager.GetProjectRootId();
	}

	void TearDown()
	{
		auto &framework = SynchronizationFramework::GetInstance();
		auto &cm = framework.GetConfigurationManager();
		framework.SetGraphQLManager(Cloud::GraphQLManager::Create());
		framework.SetSessionManager(Cloud::SessionManager::Create());
		std::filesystem::remove_all(cm.GetPersistentStoragePath());
	}

	void ReloadCache()
	{
		auto &framework = SynchronizationFramework::GetInstance();
		auto &cache = framework.GetCacheManager();
		{
			::Test::Helpers::CacheLocker locker(false);
			cache.Clear();
		}
		{
			::Test::Helpers::CacheLocker locker(false);
			cache.Load();
		}
	}

	Cloud::Model::CloudBundle::Ptr CreateBundle(const std::string &name, const std::string &owner)
	{
		auto bundle = std::make_shared<Cloud::Model::CloudBundle>();
		bundle->SetLocalId(Base::Uuid::Random());
		bundle->SetOwner(owner);
		bundle->SetRemoteId(owner, Base::Uuid::Random());
		bundle->SetName(name);
		bundle->SetParentJobId(Cloud::Model::GetModelId(sceneId));
		bundle->SetVisible(true);
		return bundle;
	}

	Cloud::Model::CloudBundle::Link CreateLink(const Base::Uuid &setupFrom,
						   const Base::Uuid &setupTo)
	{
		Cloud::Model::CloudBundle::Link link;
		link.m_setupFrom = setupFrom;
		link.m_setupTo = setupTo;
		link.m_linkType = Cloud::Model::CloudBundle::Link::Type::ICPChecked;
		link.m_quality = 1.0;
		link.m_locked = false;
		link.m_offset = Helpers::Math::Matrix4d{1.0};
		return link;
	}

	Base::Uuid projectId;
	Base::Uuid projectRootId;
	Base::Uuid sceneId;
	const std::string scannerSerialNumber = "BLK360-123456";
};

TEST_F(ModelCacheTest, BasicTest)
{
	auto &framework = SynchronizationFramework::GetInstance();
	auto &cache = framework.GetCacheManager();
	auto &cm = framework.GetConfigurationManager();
	const auto setupLocalId = Base::Uuid::Random();
	const auto scanLocalId = Base::Uuid::Random();
	const auto remoteJobId = Base::Uuid::Random();
	const auto remoteSetupId = Base::Uuid::Random();
	const auto remoteSceneId = Base::Uuid::Random();
	const auto jobAssetsFolderId = Base::Uuid::Random();
	const auto setupAssetsFolderId = Base::Uuid::Random();
	const auto scanDataAssetId = Base::Uuid::Random();
	const auto ownerIdentifier = Cloud::Model::CloudJob::CreateOwnerIdentifier(scannerSerialNumber, remoteJobId);
	Cloud::Model::CloudSetup::Ptr setup = nullptr;
	Cloud::Model::CloudScan::Ptr scan = nullptr;

	auto job = std::make_shared<Cloud::Model::CloudJob>();
	{
		::Test::Helpers::CacheLocker locker(true);
		cm.SetCloudJob(sceneId);
		job->SetId(sceneId);
		job->SetLocalId(sceneId);
		job->AssignRemoteJob(remoteJobId, scannerSerialNumber);
		job->SetName("Job001");
		job->SetProjectId(projectId);
		job->SetProjectRootFolderId(projectRootId);
		job->SetVisible(true);
		job->SetOrigin({1.0, 1.0, 1.0});
		job->SetModificationTime(0xdeadbeef);
		job->AddSetup(setupLocalId);
		job->SetAssetsFolder(remoteJobId, jobAssetsFolderId);
		cache.Store(job);

		setup = std::make_shared<Cloud::Model::CloudSetup>();
		setup->SetId(Base::Uuid::Random());
		setup->SetLocalId(setupLocalId);
		setup->SetOwner(ownerIdentifier);
		setup->SetRemoteId(ownerIdentifier, remoteSetupId);
		setup->SetParentJobId(job->GetLocalId());
		setup->SetName("Setup 001");
		setup->SetPosition({1.0, 1.0, 1.0});
		setup->SetModificationTime(0xfeedbabe);
		setup->SetVisible(true);
		setup->SetAssetFolderId(setupAssetsFolderId);
		setup->AddScan(scanLocalId);
		setup->SetPosition({8.0, 8.0, 8.0});
		setup->SetRotation({4.0, 4.0, 4.0});
		setup->SetScale({2.0, 2.0, 2.0});
		cache.Store(setup);

		scan = std::make_shared<Cloud::Model::CloudScan>();
		const Cloud::Model::CloudScan::PointCloud lwpo = {
			.m_containerType = Cloud::Model::CloudScan::PointCloudContainerType::LWPO,
			.m_planarResolution = { .m_horizontal = 100, .m_vertical = 100 },
			.m_files = {
				{ .m_size = 128 * 1024, .m_referencedAsset = Base::Uuid::Random(), .m_localFileReference = "9acab207-4ad7-4018-b3d9-6849d7fd7e74/intensity", .m_checksum = "25a61e480dfeaf069667b5006e19bab3" },
				{ .m_size = 128 * 1024, .m_referencedAsset = Base::Uuid::Random(), .m_localFileReference = "9acab207-4ad7-4018-b3d9-6849d7fd7e74/color", .m_checksum = "32c44163a7d2604e14ff91628c315ea4" },
				{ .m_size = 128 * 1024, .m_referencedAsset = Base::Uuid::Random(), .m_localFileReference = "9acab207-4ad7-4018-b3d9-6849d7fd7e74/validity", .m_checksum = "60f7d4dabf428b3a6d7d624e3e8f92ef" },
				{ .m_size = 128 * 1024, .m_referencedAsset = Base::Uuid::Random(), .m_localFileReference = "9acab207-4ad7-4018-b3d9-6849d7fd7e74/range", .m_checksum = "5439e53ff10c983e27d09d7174efc0bc" }
			},
			.m_isFinalized = true
		};

		scan->SetId(Base::Uuid::Random());
		scan->SetLocalId(scanLocalId);
		scan->SetOwner(ownerIdentifier);
		scan->SetRemoteId(ownerIdentifier, remoteSetupId);
		scan->SetName("Scan 001");
		scan->SetParentSetupId(setupLocalId);
		scan->SetModificationTime(0xcafebabe);
		scan->SetVisible(true);
		scan->AddOrUpdatePointCloud(lwpo);
		scan->SetScanDataAssetId(scanDataAssetId);
		cache.Store(scan);
	}

	auto jobFromCache = std::static_pointer_cast<Cloud::Model::CloudJob>(cache.LookUp(sceneId));
	ASSERT_NE(jobFromCache, nullptr);
	auto setupFromCache = std::static_pointer_cast<Cloud::Model::CloudSetup>(cache.LookUp(setupLocalId));
	ASSERT_NE(setupFromCache, nullptr);
	auto scanFromCache = std::static_pointer_cast<Cloud::Model::CloudScan>(cache.LookUp(scanLocalId));
	ASSERT_NE(scanFromCache, nullptr);

	CompareJobs(job, jobFromCache, remoteJobId);
	CompareSetups(setup, setupFromCache);
	CompareScans(scan, scanFromCache);

	jobFromCache->SetName("NewName");
	EXPECT_NE(job->GetName(), jobFromCache->GetName());
	jobFromCache->RemoveSetup(setupLocalId);
	EXPECT_NE(job->GetSetupIds(), jobFromCache->GetSetupIds());
	setupFromCache->SetPosition({0.0, 0.0, 0.0});
	EXPECT_NE(setup->GetPosition(), setupFromCache->GetPosition());

	const Cloud::Model::CloudScan::PointCloud newLwpo = {
		.m_containerType = Cloud::Model::CloudScan::PointCloudContainerType::LWPO,
		.m_planarResolution = { .m_horizontal = 100, .m_vertical = 100 },
		.m_files = {
			{ .m_size = 128 * 1024, .m_referencedAsset = Base::Uuid::Random(), .m_localFileReference = "9acab207-4ad7-4018-b3d9-6849d7fd7e74/intensity", .m_checksum = "25a61e480dfeaf069667b5006e19bab3" },
			{ .m_size = 128 * 1024, .m_referencedAsset = Base::Uuid::Random(), .m_localFileReference = "9acab207-4ad7-4018-b3d9-6849d7fd7e74/color", .m_checksum = "32c44163a7d2604e14ff91628c315ea4" },
			{ .m_size = 128 * 1024, .m_referencedAsset = Base::Uuid::Random(), .m_localFileReference = "9acab207-4ad7-4018-b3d9-6849d7fd7e74/validity", .m_checksum = "60f7d4dabf428b3a6d7d624e3e8f92ef" },
			{ .m_size = 128 * 1024, .m_referencedAsset = Base::Uuid::Random(), .m_localFileReference = "9acab207-4ad7-4018-b3d9-6849d7fd7e74/range", .m_checksum = "5439e53ff10c983e27d09d7174efc0bc" }
		},
		.m_isFinalized = true
	};
	scanFromCache->AddOrUpdatePointCloud(newLwpo);
	EXPECT_NE(scan->GetLwpo(), scanFromCache->GetLwpo());
}

TEST_F(ModelCacheTest, PersistencyTest)
{
	auto &framework = SynchronizationFramework::GetInstance();
	auto &cache = framework.GetCacheManager();
	auto &cm = framework.GetConfigurationManager();
	const auto setupLocalId = Base::Uuid::Random();
	const auto scanLocalId = Base::Uuid::Random();
	const auto remoteJobId = Base::Uuid::Random();
	const auto remoteSetupId = Base::Uuid::Random();
	const auto remoteSceneId = Base::Uuid::Random();
	const auto jobAssetsFolderId = Base::Uuid::Random();
	const auto setupAssetsFolderId = Base::Uuid::Random();
	const auto scanDataAssetId = Base::Uuid::Random();
	const auto ownerIdentifier = Cloud::Model::CloudJob::CreateOwnerIdentifier(scannerSerialNumber, remoteJobId);
	Cloud::Model::CloudJob::Ptr job = nullptr;
	Cloud::Model::CloudSetup::Ptr setup = nullptr;
	Cloud::Model::CloudScan::Ptr scan = nullptr;

	{
		::Test::Helpers::CacheLocker locker(true);
		cm.SetCloudJob(sceneId);
		job = std::make_shared<Cloud::Model::CloudJob>();
		job->SetId(sceneId);
		job->SetLocalId(sceneId);
		job->AssignRemoteJob(remoteJobId, scannerSerialNumber);
		job->SetName("Job001");
		job->SetProjectId(projectId);
		job->SetProjectRootFolderId(projectRootId);
		job->SetVisible(true);
		job->SetOrigin({1.0, 1.0, 1.0});
		job->SetModificationTime(0xdeadbeef);
		job->AddSetup(setupLocalId);
		job->SetAssetsFolder(remoteJobId, jobAssetsFolderId);
		cache.Store(job);

		setup = std::make_shared<Cloud::Model::CloudSetup>();
		setup->SetId(Base::Uuid::Random());
		setup->SetLocalId(setupLocalId);
		setup->SetOwner(ownerIdentifier);
		setup->SetRemoteId(ownerIdentifier, remoteSetupId);
		setup->SetParentJobId(job->GetLocalId());
		setup->SetName("Setup 001");
		setup->SetPosition({1.0, 1.0, 1.0});
		setup->SetModificationTime(0xfeedbabe);
		setup->SetVisible(true);
		setup->SetAssetFolderId(setupAssetsFolderId);
		setup->AddScan(scanLocalId);
		setup->SetPosition({8.0, 8.0, 8.0});
		setup->SetRotation({4.0, 4.0, 4.0});
		setup->SetScale({2.0, 2.0, 2.0});
		cache.Store(setup);

		scan = std::make_shared<Cloud::Model::CloudScan>();
		const Cloud::Model::CloudScan::PointCloud lwpo = {
			.m_containerType = Cloud::Model::CloudScan::PointCloudContainerType::LWPO,
			.m_planarResolution = { .m_horizontal = 100, .m_vertical = 100 },
			.m_files = {
				{ .m_size = 128 * 1024, .m_referencedAsset = Base::Uuid::Random(), .m_localFileReference = "9acab207-4ad7-4018-b3d9-6849d7fd7e74/intensity", .m_checksum = "25a61e480dfeaf069667b5006e19bab3" },
				{ .m_size = 128 * 1024, .m_referencedAsset = Base::Uuid::Random(), .m_localFileReference = "9acab207-4ad7-4018-b3d9-6849d7fd7e74/color", .m_checksum = "32c44163a7d2604e14ff91628c315ea4" },
				{ .m_size = 128 * 1024, .m_referencedAsset = Base::Uuid::Random(), .m_localFileReference = "9acab207-4ad7-4018-b3d9-6849d7fd7e74/validity", .m_checksum = "60f7d4dabf428b3a6d7d624e3e8f92ef" },
				{ .m_size = 128 * 1024, .m_referencedAsset = Base::Uuid::Random(), .m_localFileReference = "9acab207-4ad7-4018-b3d9-6849d7fd7e74/range", .m_checksum = "5439e53ff10c983e27d09d7174efc0bc" }
			},
			.m_isFinalized = true
		};

		scan->SetId(Base::Uuid::Random());
		scan->SetLocalId(scanLocalId);
		scan->SetOwner(ownerIdentifier);
		scan->SetRemoteId(ownerIdentifier, remoteSetupId);
		scan->SetName("Scan 001");
		scan->SetParentSetupId(setupLocalId);
		scan->SetModificationTime(0xcafebabe);
		scan->SetVisible(true);
		scan->AddOrUpdatePointCloud(lwpo);
		scan->SetScanDataAssetId(scanDataAssetId);
		cache.Store(scan);

		auto jobFromCache = std::static_pointer_cast<Cloud::Model::CloudJob>(cache.LookUp(sceneId));
		ASSERT_NE(jobFromCache, nullptr);
		auto setupFromCache = std::static_pointer_cast<Cloud::Model::CloudSetup>(cache.LookUp(setupLocalId));
		ASSERT_NE(setupFromCache, nullptr);
		auto scanFromCache = std::static_pointer_cast<Cloud::Model::CloudScan>(cache.LookUp(scanLocalId));
		ASSERT_NE(scanFromCache, nullptr);
	}
	ReloadCache();

	auto jobFromCache = std::static_pointer_cast<Cloud::Model::CloudJob>(cache.LookUp(sceneId));
	ASSERT_NE(jobFromCache, nullptr);
	CompareJobs(job, jobFromCache, remoteJobId);
	auto setupFromCache = std::static_pointer_cast<Cloud::Model::CloudSetup>(cache.LookUp(setupLocalId));
	ASSERT_NE(setupFromCache, nullptr);
	CompareSetups(setup, setupFromCache);
	auto scanFromCache = std::static_pointer_cast<Cloud::Model::CloudScan>(cache.LookUp(scanLocalId));
	ASSERT_NE(scanFromCache, nullptr);
	CompareScans(scan, scanFromCache);

	Cloud::Model::CloudSetup::Ptr setup2 = nullptr;
	Cloud::Model::CloudBundle::Ptr bundle = nullptr;
	{
		::Test::Helpers::CacheLocker locker(true);
		setup2 = std::make_shared<Cloud::Model::CloudSetup>();
		setup2->SetId(Base::Uuid::Random());
		setup2->SetLocalId(Base::Uuid::Random());
		setup2->SetOwner(ownerIdentifier);
		setup2->SetRemoteId(ownerIdentifier, Base::Uuid::Random());
		setup2->SetParentJobId(job->GetLocalId());
		setup2->SetName("Setup 002");
		setup2->SetPosition({8.0, 8.0, 8.0});
		setup2->SetModificationTime(0xfeedbabe);
		setup2->SetVisible(true);
		setup2->SetAssetFolderId(setupAssetsFolderId);
		setup2->AddScan(scanLocalId);
		setup2->SetPosition({16.0, 32.0, 64.0});
		setup2->SetRotation({64.0, 32.0, 8.0});
		setup2->SetScale({1.0, 1.0, 1.0});
		cache.Store(setup2);

		bundle = CreateBundle("Bundle 001", ownerIdentifier);
		bundle->AddSetup(setup->GetLocalId());
		bundle->AddSetup(setup2->GetLocalId());
		bundle->AddLink(CreateLink(setup->GetLocalId(), setup2->GetLocalId()));
		cache.Store(bundle);
	}
	ReloadCache();

	jobFromCache = std::static_pointer_cast<Cloud::Model::CloudJob>(cache.LookUp(sceneId));
	ASSERT_NE(jobFromCache, nullptr);
	CompareJobs(job, jobFromCache, remoteJobId);
	setupFromCache = std::static_pointer_cast<Cloud::Model::CloudSetup>(cache.LookUp(setupLocalId));
	ASSERT_NE(setupFromCache, nullptr);
	CompareSetups(setup, setupFromCache);
	scanFromCache = std::static_pointer_cast<Cloud::Model::CloudScan>(cache.LookUp(scanLocalId));
	ASSERT_NE(scanFromCache, nullptr);
	CompareScans(scan, scanFromCache);
	auto setup2FromCache = std::static_pointer_cast<Cloud::Model::CloudSetup>(cache.LookUp(setup2->GetLocalId()));
	ASSERT_NE(setup2FromCache, nullptr);
	CompareSetups(setup2, setup2FromCache);
	auto bundleFromCache = std::static_pointer_cast<Cloud::Model::CloudBundle>(cache.LookUp(bundle->GetLocalId()));
	ASSERT_NE(bundleFromCache, nullptr);
	CompareBundles(bundle, bundleFromCache);
}
