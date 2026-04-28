//------------------------------------------------------------
// Name: SynchronizationFrameworkTest.h
//
// Description: Integration test for Synchronization Framework
// Copyright (c) 2025, Leica Geosystems.  All rights reserved.
//------------------------------------------------------------

#include "AuthManagerFactory.h"
#include "Base/Uuid.h"
#include "Cloud/IGraphQLManager.h"
#include "DataModel/DataTypes.h"
#include "IAuthManager.h"
#include "TestHelpers.h"

#include <Configuration/ConfigurationManager.h>
#include <Cloud/GraphQLManager.h>
#include <Cloud/Model/CloudBundle.h>
#include <Cloud/Model/CloudJob.h>
#include <Cloud/Model/CacheManager.h>
#include <Cloud/Model/CloudScan.h>
#include <Cloud/Model/CloudSetup.h>
#include <Cloud/SessionManager.h>
#include <Cloud/UploadDelegate.h>
#include <Cloud/UploadMultipleArtifactsStrategy.h>
#include <Cloud/UploadSingleAssetStrategy.h>
#include <Event/EventHandler.h>
#include <Helpers/Encoding.h>
#include <Sync/ScanPointCloudType.h>
#include <Sync/SyncManager.h>
#include <Sync/SyncSettings.h>
#include <SynchronizationFramework.h>

#include <chrono>
#include <filesystem>
#include <fstream>
#include <future>
#include <gtest/gtest.h>
#include <memory>
#include <thread>
#include <ranges>
#include <unordered_map>

#define DEBUG_STATE_TIMEOUT 600

using namespace Hexagon::Orion;

namespace
{
	const std::vector<uint8_t> ThumbnailData = {
		0xFF, 0xD8, // SOI (Start of Image)
		0xFF, 0xE0, 0x00, 0x10, 0x4A, 0x46, 0x49, 0x46, 0x00, 0x01, 0x01, 0x00, 0x00, 0x01, 0x00, 0x01, 0x00, 0x00, // APP0
		0xFF, 0xDB, 0x00, 0x43, 0x00, 0x08, 0x06, 0x06, 0x07, 0x06, 0x05, 0x08, 0x07, 0x07, 0x07, 0x09, 0x09, 0x08, 0x0A, 0x0C, 0x14,
		0x0D, 0x0C, 0x0B, 0x0B, 0x0C, 0x19, 0x12, 0x13, 0x0F, 0x14, 0x1D, 0x1A, 0x1F, 0x1E, 0x1D, 0x1A, 0x1C, 0x1C, 0x20, 0x24, 0x2E,
		0x27, 0x20, 0x22, 0x2C, 0x23, 0x1C, 0x1C, 0x28, 0x37, 0x29, 0x2C, 0x30, 0x31, 0x34, 0x34, 0x34, 0x1F, 0x27, 0x39, 0x3D, 0x38,
		0x32, 0x3C, 0x2E, 0x33, 0x34, 0x32, // DQT (Quantization Table)
		0xFF, 0xC0, 0x00, 0x0B, 0x08, 0x01, 0x00, 0x01, 0x00, 0x01, 0x01, 0x11, 0x00, // SOF0 (Start of Frame, 256x256)
		0xFF, 0xC4, 0x00, 0x1F, 0x00, 0x00, 0x01, 0x05, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
		0x00, 0x01, 0x02, 0x03, 0x04, 0x05, 0x06, 0x07, 0x08, 0x09, 0x0A, 0x0B, // DHT (Huffman Table)
		0xFF, 0xDA, 0x00, 0x08, 0x01, 0x01, 0x00, 0x00, 0x3F, 0x00, // SOS (Start of Scan)
		0x00, 0xFF, 0xD9 // EOI (End of Image)
	};

	constexpr auto kHspcFileName = "tree.hspc.pack";

	static uint64_t GetTimestamp()
	{
		return std::chrono::duration_cast<std::chrono::milliseconds>(
			std::chrono::system_clock::now().time_since_epoch()).count();
	}

	void VerifyBundle(const Cloud::Model::CloudBundle::Ptr &bundle,
			  const Cloud::Model::CloudBundle::Ptr &expectedBundle,
			  const Cloud::Model::CloudSetup::Ptr &setupFromOld,
			  const Cloud::Model::CloudSetup::Ptr &setupToOld)
	{
		auto &framework = SynchronizationFramework::GetInstance();
		auto &cache = framework.GetCacheManager();
		ASSERT_NE(bundle, nullptr);
		EXPECT_EQ(bundle->GetName(), expectedBundle->GetName());
		EXPECT_FALSE(bundle->GetId().IsNull());
		EXPECT_FALSE(bundle->GetLocalId().IsNull());
		const auto &setupIds = bundle->GetSetupIds();
		ASSERT_EQ(setupIds.size(), 2);
		auto setupFrom = cache.LookUpByRemoteId(setupFromOld->GetOwnedRemoteId());
		ASSERT_NE(setupFrom, nullptr);
		auto setupTo = cache.LookUpByRemoteId(setupToOld->GetOwnedRemoteId());
		ASSERT_NE(setupTo, nullptr);
		auto it = std::find(setupIds.begin(), setupIds.end(), setupFrom->GetLocalId());
		EXPECT_NE(it, setupIds.end());
		it = std::find(setupIds.begin(), setupIds.end(), setupTo->GetLocalId());
		EXPECT_NE(it, setupIds.end());
		const auto &links = bundle->GetLinks();
		ASSERT_EQ(links.size(), 1);
		EXPECT_EQ(links[0].m_setupFrom, setupFrom->GetOriginalId());
		EXPECT_EQ(links[0].m_setupTo, setupTo->GetOriginalId());
		EXPECT_EQ(links[0].m_linkType, Cloud::Model::CloudBundle::Link::Type::ICPChecked);
		EXPECT_EQ(links[0].m_quality, 1.0);
		EXPECT_FALSE(links[0].m_locked);
		EXPECT_EQ(links[0].m_offset, Helpers::Math::Matrix4d{1.0});
	}

	void VerifyScan(const Cloud::Model::CloudScan::Ptr &scan,
			const Cloud::Model::CloudSetup::Ptr &setup)
	{
		ASSERT_NE(scan, nullptr);
		EXPECT_EQ(scan->GetParentSetupId(),
			  setup->GetLocalId()) << "Scan parent setup ID does not match expected setup ID. Remote ID is: " << setup->GetOwnedRemoteId().ToString();
		EXPECT_FALSE(scan->GetScanDataAssetId().IsNull());
		const auto &scanIds = setup->GetScanIds();
		EXPECT_FALSE(std::find(scanIds.cbegin(), scanIds.cend(), scan->GetLocalId()) == scanIds.cend());
	}

	void VerifySetupInBundle(const Cloud::Model::CloudSetup::Ptr &setup,
				 const Cloud::Model::CloudSetup::Ptr &expectedSetup,
				 const Cloud::Model::CloudBundle::Ptr &parentBundle = nullptr)
	{
		auto &framework = SynchronizationFramework::GetInstance();
		auto &cache = framework.GetCacheManager();
		ASSERT_NE(setup, nullptr);
		EXPECT_EQ(setup->GetName(), expectedSetup->GetName());
		EXPECT_EQ(setup->GetParentBundleId(), parentBundle ? parentBundle->GetLocalId() : Base::Uuid::Null());
		EXPECT_FALSE(setup->GetId().IsNull());
		const auto &scanIds = setup->GetScanIds();
		ASSERT_FALSE(scanIds.empty());
		for (const auto &scanId : scanIds)
		{
			auto cachedScan = std::dynamic_pointer_cast<Cloud::Model::CloudScan>(cache.LookUp(scanId));
			ASSERT_NE(cachedScan, nullptr);
			const auto loadedScan = Cloud::Model::CloudScan::Load(cachedScan->GetId());
			ASSERT_NE(loadedScan, nullptr);
			VerifyScan(loadedScan, setup);
			VerifyScan(cachedScan, setup);
		}
	}
}

class SynchronizationFrameworkTest : public testing::Test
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
		auto &gm = framework.GetGraphQLManager();
		auto &sm = framework.GetSessionManager();
		auto &cache = framework.GetCacheManager();

		remoteJobId = Base::Uuid::Random();
		//remoteSetupId = Base::Uuid::Random();
		auto session = sm.GetSession();
		ASSERT_NE(session, nullptr);

		CSL::CloudFolder root;
		root.SetFolderType(CSL::FolderType::FolderType_Root);
		auto result = session->CreateFolder("OrionTest", root, projectFolder);
		ASSERT_EQ(result, CSL::FileUploadStatus::FileUploadStatus_UploadCompleted);

		Configuration::ConfigurationManager &cm = framework.GetConfigurationManager();
		projectId = projectFolder.GetProjectId();
		auto scene = gm.CreateScene(projectId, "Job001");
		ASSERT_TRUE(scene != nullptr);
		cloudJobId = scene->GetId();
		ASSERT_FALSE(cloudJobId.IsNull());
		cm.SetCloudJob(cloudJobId);

		testDir = std::filesystem::temp_directory_path() / "OrionTest";
		persistentTestDir = testDir / "Persistent";
		if (std::filesystem::exists(testDir))
		{
			ASSERT_TRUE(std::filesystem::remove_all(testDir));
		}
		ASSERT_TRUE(std::filesystem::create_directories(testDir));
		cm.SetCacheStoragePath(testDir);
		cm.SetPersistentStoragePath(persistentTestDir);
		cm.SetPersistentBinariesPath(testDir);
		tmpfileOut = testDir / "ModelTestDownload.zip";
		tmpfileIn = testDir / "ModelTestUpload.zip";

		auto job = Cloud::Model::CloudJob::Load(cloudJobId);
		ASSERT_NE(job, nullptr);
		std::cout << "Create job" << std::endl;
		job->AssignRemoteJob(remoteJobId, scannerSerialNumber);
		job->SetLocalId(cloudJobId);
		job->SetName(std::string{"Job001"});
		job->SetProjectId(projectId);
		job->SetProjectRootFolderId(projectFolder.GetId());
		ASSERT_TRUE(job->Store());
		{
			::Test::Helpers::CacheLocker locker(true);
			cache.Store(job);
		}
		std::cout << "Set up completed" << std::endl;
	}

	void TearDown()
	{
		auto &framework = SynchronizationFramework::GetInstance();
		auto &sm = framework.GetSessionManager();
		auto &syncManager = framework.GetSyncManager();
		syncManager.WaitForQueues();
		syncManager.DeInit();
		WaitForStatus(Sync::SyncState::NotStarted);
		std::filesystem::remove_all(testDir);
		auto session = sm.GetSession();
		ASSERT_NE(session, nullptr);
		auto result = session->Delete(projectFolder);
		ASSERT_EQ(result, CSL::RetrieveStatus::RetrieveStatus_Successful);
	}

	void CreateTestFile()
	{
		std::string tmp(1024*128, 'a');
		std::ofstream tmpfile(tmpfileIn);
		tmpfile << tmp;
		tmpfile.close();
		checksum = Helpers::Encoding::Md5Checksum(tmpfileIn);
	}

	std::string CreatePointCloudFile(const std::filesystem::path &filePath, unsigned size = 1024, char fillChar = 'x')
	{
		std::string tmp(size, fillChar);
		std::ofstream tmpfile(filePath);
		tmpfile << tmp;
		tmpfile.close();
		return Helpers::Encoding::Md5Checksum(filePath);
	}

	Cloud::Model::CloudSetup::Ptr CreateSetup(const std::string &name)
	{
		auto setup = std::make_shared<Cloud::Model::CloudSetup>();
		setup->SetLocalId(Base::Uuid::Random());
		setup->SetOwner(GetOwnerIdentifier());
		setup->SetRemoteId(GetOwnerIdentifier(), Base::Uuid::Random());
		setup->SetParentJobId(Cloud::Model::GetModelId(cloudJobId));
		setup->SetName(name);
		setup->SetPosition({1.0, 1.0, 1.0});
		setup->SetRotation({0.0, 0.0, 0.0});
		setup->SetScale({0.0, 0.0, 0.0});
		return setup;
	}

	Cloud::Model::CloudScan::Ptr CreateScan(const Base::Uuid &parentSetupRemoteId, bool withDefaultPointCloud = true)
	{
		auto scan = std::make_shared<Cloud::Model::CloudScan>();
		//scan->SetRemoteId(Base::Uuid::Random());
		//scan->SetName("Scan 001");
		scan->SetLocalId(Base::Uuid::Random());
		scan->SetParentSetupId(Cloud::Model::GetModelId(parentSetupRemoteId));
		scan->SetOwner(GetOwnerIdentifier());
		if (withDefaultPointCloud)
		{
			CreateTestFile();
			Cloud::Model::CloudScan::PointCloud lwpo = {
				.m_containerType = Cloud::Model::CloudScan::PointCloudContainerType::LWPO,
				.m_files = { {
					.m_size = std::filesystem::file_size(tmpfileIn),
					.m_referencedAsset = Base::Uuid::Null(),
					.m_localFileReference = tmpfileIn,
					.m_checksum = "" } }
			};
			scan->AddOrUpdatePointCloud(lwpo);
		}
		return scan;
	}

	Cloud::Model::CloudBundle::Ptr CreateBundle(const std::string &name)
	{
		auto bundle = std::make_shared<Cloud::Model::CloudBundle>();
		bundle->SetLocalId(Base::Uuid::Random());
		bundle->SetOwner(GetOwnerIdentifier());
		bundle->SetRemoteId(GetOwnerIdentifier(), Base::Uuid::Random());
		bundle->SetName(name);
		bundle->SetParentJobId(Cloud::Model::GetModelId(cloudJobId));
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

	void OpenProject(bool clearTestDir = false)
	{
		auto &framework = SynchronizationFramework::GetInstance();
		std::filesystem::remove_all(persistentTestDir);
		if (clearTestDir)
		{
			std::filesystem::remove_all(testDir);
		}
		auto &cache = framework.GetCacheManager();
		::Test::Helpers::CacheLocker locker(false);
		cache.Clear();
		framework.OpenProject(cloudJobId);
	}

	void WaitForStatus(Sync::SyncState status)
	{
		using namespace std::chrono_literals;
		auto &framework = SynchronizationFramework::GetInstance();
		auto &sm = framework.GetSyncManager();

		auto startConnectionTime = std::chrono::system_clock::now();
		// wait for
		std::cout << "Waiting for status " << static_cast<int>(status) << std::endl;
		while (!(sm.GetSyncState() == status))
		{
			std::this_thread::sleep_for(100ms);
			if (sm.GetSyncState() == Sync::SyncState::Failure)
			{
				FAIL() << "Synchronization failed";
				return;
			}

			if (std::chrono::duration_cast<std::chrono::seconds>(std::chrono::system_clock::now() - startConnectionTime).count() > DEBUG_STATE_TIMEOUT)
			{
				throw std::runtime_error("Sync start timed out");
			}
		}
		std::cout << "Status " << static_cast<int>(status) << " reached" << std::endl;
	}

	using PointCloudGetter = const Cloud::Model::CloudScan::PointCloud & (Cloud::Model::CloudScan::*)() const;
	inline PointCloudGetter GetPointCloudData(Sync::ScanPointCloudType pointCloudType)
	{
		static const std::unordered_map<Sync::ScanPointCloudType, PointCloudGetter>
		pointCloudGetter = {
			{Sync::ScanPointCloudType::LWPO, &Cloud::Model::CloudScan::GetLwpo},
			{Sync::ScanPointCloudType::HSPC, &Cloud::Model::CloudScan::GetHspc},
			{Sync::ScanPointCloudType::E57, &Cloud::Model::CloudScan::GetE57},
			{Sync::ScanPointCloudType::RAW, &Cloud::Model::CloudScan::GetRaw}
		};

		auto it = pointCloudGetter.find(pointCloudType);
		if (it != pointCloudGetter.end())
		{
			return it->second;
		}

		return nullptr;
	}

	void OnUploadStarted()
	{
		std::cout << "Upload started" << std::endl;
	}

	void OnUploadError(const std::string &message)
	{
		std::cout << "Upload error: " << message << std::endl;
	}

	void OnUploadComplete(std::vector<Cloud::UploadDelegate::UploadedFileData> &&uploadedFiles,
			      Cloud::Model::CloudScan::Ptr scan,
			      Sync::ScanPointCloudType pointCloudType)
	{
		//scanAssetId = assetId;
		auto &framework = SynchronizationFramework::GetInstance();
		auto &graphQLManager = framework.GetGraphQLManager();
		auto &cloudCache = framework.GetCacheManager();

		if (scan)
		{
			try
			{
				auto &scanObject = static_cast<Cloud::Model::CloudScan &>(*scan);
				auto pointCloudGetter = GetPointCloudData(pointCloudType);

				auto pointCloud = (scanObject.*pointCloudGetter)();
				pointCloud.m_files.clear();
				for (const auto &fileData : uploadedFiles)
				{
					std::filesystem::path filePath = std::get<0>(fileData);
					pointCloud.m_files.push_back({
						.m_size = std::filesystem::file_size(filePath),
						.m_referencedAsset = std::get<1>(fileData),
						.m_localFileReference = filePath,
						.m_checksum = Helpers::Encoding::Md5Checksum(filePath) });
				}
				pointCloud.m_isFinalized = true;
				scanObject.AddOrUpdatePointCloud(pointCloud);
				//scanObject.SetScanDataAssetId(assetId);
				if (!scanObject.Store())
				{
					FAIL() << "Failed to store scan object";
				}
				else
				{
					std::cout << "Upload completed successfully. Scan data asset ID: " << scanObject.GetScanDataAssetId().ToString() << std::endl;
				}
			}
			catch (const std::exception &e)
			{
				FAIL() << "Upload completion failed: " << e.what();
			}
		}
		else
		{
			FAIL() << "Related object not found for upload complete event";
		}
	}

	std::pair<Cloud::UploadMultipleArtifactsStrategy::DataType, Cloud::UploadMultipleArtifactsStrategy::ArtifactType>
	GetArtifactDetails(Sync::ScanPointCloudType pointCloudType)
	{
		const static std::unordered_map<Sync::ScanPointCloudType,
		std::pair<Cloud::UploadMultipleArtifactsStrategy::DataType,
		Cloud::UploadMultipleArtifactsStrategy::ArtifactType>> artifactDetails = {
			{Sync::ScanPointCloudType::LWPO,
				{Cloud::UploadMultipleArtifactsStrategy::DataType::SubSampledPointCloud,
					Cloud::UploadMultipleArtifactsStrategy::ArtifactType::LWPO}},
			{Sync::ScanPointCloudType::HSPC,
				{Cloud::UploadMultipleArtifactsStrategy::DataType::SubSampledPointCloud,
					Cloud::UploadMultipleArtifactsStrategy::ArtifactType::HSPC}},
			{Sync::ScanPointCloudType::E57,
			 {Cloud::UploadMultipleArtifactsStrategy::DataType::PointCloud,
				 Cloud::UploadMultipleArtifactsStrategy::ArtifactType::E57}},
			{Sync::ScanPointCloudType::RAW,
			 {Cloud::UploadMultipleArtifactsStrategy::DataType::PointCloud,
				 Cloud::UploadMultipleArtifactsStrategy::ArtifactType::Raw}}
		};

		const auto it = artifactDetails.find(pointCloudType);
		if (it != artifactDetails.cend())
		{
			return it->second;
		}
		throw std::runtime_error("Unsupported point cloud type for upload");
	}

	void UploadTestFile(const Base::Uuid &assetFolderId,
			    Cloud::Model::CloudScan::Ptr scan,
			    Sync::ScanPointCloudType pointCloudType,
			    const std::vector<std::filesystem::path> &filesToUpload)
	{
		std::atomic<bool>uploadCompleted = false;
		auto &framework = SynchronizationFramework::GetInstance();
		auto &gm = framework.GetGraphQLManager();
		auto [dataType, artifactType] = GetArtifactDetails(pointCloudType);
		auto uploadDelegate = gm.Upload(Cloud::UploadMultipleArtifactsStrategy::Create(dataType, artifactType),
						assetFolderId,
						filesToUpload,
						scan->GetScanDataAssetId());
		try
		{	std::function<void(void)> onUploadStarted = [this]()
			{
				OnUploadStarted();
			};
			std::function<void(std::string)> onUploadError = [this](std::string msg)
			{
				OnUploadError(msg);
			};
			std::function<void(std::vector<Cloud::UploadDelegate::UploadedFileData> &&)> onUploadCompleted = [this, &uploadCompleted, scan, pointCloudType](std::vector<Cloud::UploadDelegate::UploadedFileData> &&uploadedFiles)
			{
				OnUploadComplete(std::move(uploadedFiles), scan, pointCloudType);
				uploadCompleted = true;
			};
			uploadDelegate->UploadStarted += Event::EventHandler::Bind(onUploadStarted);
			uploadDelegate->UploadError += Event::EventHandler::Bind(onUploadError);
			uploadDelegate->UploadCompleted += Event::EventHandler::Bind(onUploadCompleted);
		}
		catch (const std::exception &e)
		{
			std::cout << "Upload failed with exception: " << e.what() << std::endl;
			FAIL();
		}
		using namespace std::chrono_literals;
		std::future<bool> uploadResult = std::async(std::launch::async, [this, uploadDelegate, &uploadCompleted]()
		{
			auto startTime = std::chrono::system_clock::now();
			uploadDelegate->Start();
			while (!uploadCompleted)
			{
				std::this_thread::sleep_for(100ms);
				auto elapsed = std::chrono::system_clock::now() - startTime;
				if (uploadDelegate->HasError() || (std::chrono::duration_cast<std::chrono::seconds>(elapsed).count() > 120))
				{
					return false;
				}
			}
			return true;
		});

		ASSERT_TRUE(uploadResult.get());
		ASSERT_FALSE(scanAssetId.IsNull());
	}

	[[maybe_unused]] std::vector<std::filesystem::path> AddOrUpdatePointCloudLwpo(Cloud::Model::CloudScan::Ptr scan, 
		const std::filesystem::path &dataDir, 
		std::unordered_map<std::string, std::string> &outLwpoChecksums,
		unsigned size = 1024)
	{
		Cloud::Model::CloudScan::PointCloud lwpo = {
			.m_containerType = Cloud::Model::CloudScan::PointCloudContainerType::LWPO,
			.m_files = {}
		};
		
		std::vector<std::filesystem::path> files;
		files.reserve(4);

		for (auto &&lwpoPart : { "mask", "validity", "intensity", "range" })
		{
			files.push_back(dataDir / lwpoPart);
			const auto& lwpoFile = files.back();

			auto checksum = CreatePointCloudFile(lwpoFile, size, (size % 1024) + 'a');
			lwpo.m_files.push_back({
				.m_size = std::filesystem::file_size(lwpoFile),
				.m_referencedAsset = Base::Uuid::Null(),
				.m_localFileReference = lwpoFile,
				.m_checksum = checksum});
			outLwpoChecksums[lwpoPart] = checksum;
			
			++size;
		}
		scan->AddOrUpdatePointCloud(lwpo);

		return files;
	}

	[[maybe_unused]] std::vector<std::filesystem::path> AddOrUpdatePointCloudLwpo(Cloud::Model::CloudScan::Ptr scan, const std::filesystem::path &dataDir)
	{
		std::unordered_map<std::string, std::string> dummy;
		return AddOrUpdatePointCloudLwpo(scan, dataDir, dummy);
	}

	void UploadJobThumbnail(Cloud::Model::CloudJob::Ptr cloudJob)
	{
		std::filesystem::path jobAssetsDir = testDir / remoteJobId.ToString();
		std::filesystem::path jobThumbnailPath = jobAssetsDir / "job_thumbnail.jpg";
		auto &framework = SynchronizationFramework::GetInstance();
		auto &gm = framework.GetGraphQLManager();
		std::atomic<bool>uploadCompleted = false;
		ASSERT_TRUE(std::filesystem::create_directories(jobAssetsDir));
		{
			std::ofstream thumbnailFile(jobThumbnailPath, std::ios::binary);
			thumbnailFile.write(reinterpret_cast<const char *>(ThumbnailData.data()), ThumbnailData.size());
		}

		auto uploadDelegate = gm.Upload(Cloud::UploadSingleAssetStrategy::Create(),
						cloudJob->GetAssetsFolderId(remoteJobId),
						std::vector<std::filesystem::path>{jobThumbnailPath},
						Base::Uuid::Null());
		try
		{	std::function<void(void)> onUploadStarted = [this]()
			{
				std::cout << "Job thumbnail upload started" << std::endl;
			};
			std::function<void(std::string)> onUploadError = [this](std::string msg)
			{
				FAIL() << "Job thumbnail upload error: " << msg << std::endl;
			};
			std::function<void(std::vector<Cloud::UploadDelegate::UploadedFileData> &&)> onUploadCompleted = [this, cloudJob, jobThumbnailPath, &uploadCompleted](std::vector<Cloud::UploadDelegate::UploadedFileData> &&uploadedFiles)
			{
				const auto assetId = std::get<1>(uploadedFiles.front());
				std::cout << "Job thumbnail upload completed with asset ID: " << assetId.ToString() << std::endl;
				Cloud::Model::ThumbnailProperties thumbnailProperties;
				thumbnailProperties.m_id = assetId;
				thumbnailProperties.m_name = jobThumbnailPath.filename().string();
				thumbnailProperties.m_lastModificationTime = GetTimestamp();
				thumbnailProperties.m_isSynchronized = true;
				cloudJob->SetThumbnail(remoteJobId, thumbnailProperties);
				cloudJob->SetModificationTime(GetTimestamp());
				ASSERT_TRUE(cloudJob->Store());
				uploadCompleted.store(true);
			};
			uploadDelegate->UploadStarted += Event::EventHandler::Bind(onUploadStarted);
			uploadDelegate->UploadError += Event::EventHandler::Bind(onUploadError);
			uploadDelegate->UploadCompleted += Event::EventHandler::Bind(onUploadCompleted);
		}
		catch (const std::exception &e)
		{
			std::cout << "Upload failed with exception: " << e.what() << std::endl;
			FAIL();
		}
		using namespace std::chrono_literals;
		std::future<bool> uploadResult = std::async(std::launch::async, [this, uploadDelegate, &uploadCompleted]()
		{
			auto startTime = std::chrono::system_clock::now();
			uploadDelegate->Start();
			while (!uploadCompleted.load())
			{
				std::this_thread::sleep_for(100ms);
				auto elapsed = std::chrono::system_clock::now() - startTime;
				if (uploadDelegate->HasError() || (std::chrono::duration_cast<std::chrono::seconds>(elapsed).count() > 30))
				{
					return false;
				}
			}
			return true;
		});

		ASSERT_TRUE(uploadResult.get());
	}

	void UploadSetupThumbnail(Cloud::Model::CloudSetup::Ptr cloudSetup)
	{
		std::filesystem::path jobAssetsDir = testDir / remoteJobId.ToString();
		std::filesystem::path setupAssetsDir = jobAssetsDir / cloudSetup->GetOwnedRemoteId().ToString();
		std::filesystem::path setupThumbnailPath = setupAssetsDir / "setup_thumbnail.jpg";
		auto &framework = SynchronizationFramework::GetInstance();
		auto &gm = framework.GetGraphQLManager();
		std::atomic<bool>uploadCompleted = false;
		if (!std::filesystem::exists(jobAssetsDir))
		{
			ASSERT_TRUE(std::filesystem::create_directories(jobAssetsDir));
		}
		if (!std::filesystem::exists(setupAssetsDir))
		{
			ASSERT_TRUE(std::filesystem::create_directories(setupAssetsDir));
		}
		{
			std::ofstream thumbnailFile(setupThumbnailPath, std::ios::binary);
			thumbnailFile.write(reinterpret_cast<const char *>(ThumbnailData.data()), ThumbnailData.size());
		}

		auto uploadDelegate = gm.Upload(Cloud::UploadSingleAssetStrategy::Create(),
						cloudSetup->GetAssetFolderId(),
						std::vector<std::filesystem::path>{setupThumbnailPath},
						Base::Uuid::Null());
		try
		{	std::function<void(void)> onUploadStarted = [this]()
			{
				std::cout << "Setup thumbnail upload started" << std::endl;
			};
			std::function<void(std::string)> onUploadError = [this](std::string msg)
			{
				FAIL() << "Setup thumbnail upload error: " << msg << std::endl;
			};
			std::function<void(std::vector<Cloud::UploadDelegate::UploadedFileData> &&)> onUploadCompleted = [this, cloudSetup, setupThumbnailPath, &uploadCompleted](std::vector<Cloud::UploadDelegate::UploadedFileData> &&uploadedFiles)
			{
				const auto assetId = std::get<1>(uploadedFiles.front());
				std::cout << "Setup thumbnail upload completed with asset ID: " << assetId.ToString() << std::endl;
				Cloud::Model::ThumbnailProperties thumbnailProperties;
				thumbnailProperties.m_id = assetId;
				thumbnailProperties.m_name = setupThumbnailPath.filename().string();
				thumbnailProperties.m_lastModificationTime = GetTimestamp();
				thumbnailProperties.m_isSynchronized = true;
				cloudSetup->SetThumbnailProperties(thumbnailProperties);
				cloudSetup->SetModificationTime(GetTimestamp());
				ASSERT_TRUE(cloudSetup->Store());
				uploadCompleted.store(true);
			};
			uploadDelegate->UploadStarted += Event::EventHandler::Bind(onUploadStarted);
			uploadDelegate->UploadError += Event::EventHandler::Bind(onUploadError);
			uploadDelegate->UploadCompleted += Event::EventHandler::Bind(onUploadCompleted);
		}
		catch (const std::exception &e)
		{
			std::cout << "Upload failed with exception: " << e.what() << std::endl;
			FAIL();
		}
		using namespace std::chrono_literals;
		std::future<bool> uploadResult = std::async(std::launch::async, [this, uploadDelegate, &uploadCompleted]()
		{
			auto startTime = std::chrono::system_clock::now();
			uploadDelegate->Start();
			while (!uploadCompleted.load())
			{
				std::this_thread::sleep_for(100ms);
				auto elapsed = std::chrono::system_clock::now() - startTime;
				if (uploadDelegate->HasError() || (std::chrono::duration_cast<std::chrono::seconds>(elapsed).count() > 30))
				{
					return false;
				}
			}
			return true;
		});

		ASSERT_TRUE(uploadResult.get());
	}

	std::string GetOwnerIdentifier() const
	{
		return Cloud::Model::CloudJob::CreateOwnerIdentifier(scannerSerialNumber, remoteJobId);
	}

	static inline IAuthManager::Ptr authManager;
	Base::Uuid projectId;
	Base::Uuid remoteJobId;
	Base::Uuid cloudJobId;
	Base::Uuid scanAssetId;
	std::string scannerSerialNumber = "RTC360-123456";
	CSL::CloudFolder projectFolder;
	std::filesystem::path tmpfileIn;
	std::filesystem::path tmpfileOut;
	std::filesystem::path downloadResultPath;
	std::filesystem::path testDir;
	std::filesystem::path persistentTestDir;
	std::string checksum;
};

TEST_F(SynchronizationFrameworkTest, TestSynchronizationFromLocalToCloud)
{
	auto settings = Sync::SyncSettings::Create();
	auto &framework = SynchronizationFramework::GetInstance();
	auto &sm = framework.GetSyncManager();
	auto &cache = framework.GetCacheManager();

	auto setup = CreateSetup("Setup 001");
	auto scan = CreateScan(setup->GetLocalId());
	auto job =  std::static_pointer_cast<Cloud::Model::CloudJob>(cache.LookUp(cloudJobId));
	ASSERT_NE(job, nullptr);
	job->AddSetup(setup->GetLocalId());
	setup->AddScan(scan->GetLocalId());
	{
		::Test::Helpers::CacheLocker locker(true);
		sm.UpdateObject(job);
		sm.UpdateObject(setup);
		sm.UpdateObject(scan);
	}
	sm.Init(settings);
	WaitForStatus(Sync::SyncState::InProgress);
	WaitForStatus(Sync::SyncState::Completed);
	sm.WaitForQueues();
	sm.DeInit();
	WaitForStatus(Sync::SyncState::NotStarted);

	auto loadedSetup = cache.LookUpByRemoteId(setup->GetOwnedRemoteId());
	ASSERT_NE(loadedSetup, nullptr);
	EXPECT_EQ(setup->GetName(), loadedSetup->GetName());
	EXPECT_FALSE(loadedSetup->GetId().IsNull());
	const auto &scanIds = setup->GetScanIds();
	ASSERT_FALSE(scanIds.empty());

	auto cachedScan = cache.LookUp(scanIds[0]);
	auto loadedScan = Cloud::Model::CloudScan::Load(cachedScan->GetId());
	ASSERT_NE(loadedScan, nullptr);
	EXPECT_EQ(loadedScan->GetParentSetupId(), loadedSetup->GetLocalId());
	EXPECT_FALSE(loadedScan->GetScanDataAssetId().IsNull());
}

TEST_F(SynchronizationFrameworkTest, TestSynchronizationFromLocalToCloudSetupDuplicate)
{
	auto settings = Sync::SyncSettings::Create();
	auto &framework = SynchronizationFramework::GetInstance();
	auto &sm = framework.GetSyncManager();
	auto &cache = framework.GetCacheManager();

	auto setup = CreateSetup("Setup 001");
	auto scan = CreateScan(setup->GetLocalId());
	auto job =  std::static_pointer_cast<Cloud::Model::CloudJob>(cache.LookUp(cloudJobId));
	ASSERT_NE(job, nullptr);
	job->AddSetup(setup->GetLocalId());
	setup->AddScan(scan->GetLocalId());
	{
		::Test::Helpers::CacheLocker locker(true);
		sm.UpdateObject(job);
		sm.UpdateObject(setup);
		sm.UpdateObject(scan);
	}
	sm.Init(settings);
	WaitForStatus(Sync::SyncState::InProgress);
	WaitForStatus(Sync::SyncState::Completed);
	sm.WaitForQueues();
	auto newDuplicateSetup = cache.LookUpByRemoteId(setup->GetOwnedRemoteId());
	ASSERT_NE(newDuplicateSetup, nullptr);
	newDuplicateSetup->SetId(Base::Uuid::Null());
	{
		::Test::Helpers::CacheLocker locker(true);
		sm.UpdateObject(newDuplicateSetup);
	}
	sm.NotifyDataModified();
	WaitForStatus(Sync::SyncState::InProgress);
	WaitForStatus(Sync::SyncState::Completed);
	sm.WaitForQueues();
	sm.DeInit();
	WaitForStatus(Sync::SyncState::NotStarted);

	auto loadedJob = std::static_pointer_cast<Cloud::Model::CloudJob>(cache.LookUp(job->GetId()));
	ASSERT_NE(loadedJob, nullptr);
	EXPECT_EQ(loadedJob->GetSetupIds().size(), 1);

	auto loadedSetup = cache.LookUpByRemoteId(setup->GetOwnedRemoteId());
	ASSERT_NE(loadedSetup, nullptr);
	EXPECT_EQ(setup->GetName(), loadedSetup->GetName());
	EXPECT_FALSE(loadedSetup->GetId().IsNull());
	const auto &scanIds = setup->GetScanIds();
	ASSERT_FALSE(scanIds.empty());

	auto cachedScan = cache.LookUp(scanIds[0]);
	auto loadedScan = Cloud::Model::CloudScan::Load(cachedScan->GetId());
	ASSERT_NE(loadedScan, nullptr);
	EXPECT_EQ(loadedScan->GetParentSetupId(), loadedSetup->GetLocalId());
	EXPECT_FALSE(loadedScan->GetScanDataAssetId().IsNull());
}


TEST_F(SynchronizationFrameworkTest, TestSynchronizationFromCloudToLocal)
{
	auto &framework = SynchronizationFramework::GetInstance();
	auto &sm = framework.GetSyncManager();
	auto &cache = framework.GetCacheManager();
	auto settings = Sync::SyncSettings::Create();
	Cloud::Model::CloudJob::Ptr job = nullptr;
	Cloud::Model::CloudSetup::Ptr setup = nullptr;
	Cloud::Model::CloudScan::Ptr scan = nullptr;

	sm.Init(settings);
	WaitForStatus(Sync::SyncState::InProgress);
	WaitForStatus(Sync::SyncState::Completed);

	{
		::Test::Helpers::CacheLocker locker(true);
		setup = CreateSetup("Setup 001");
		setup->SetOwner(GetOwnerIdentifier());
		setup->SetRemoteId(GetOwnerIdentifier(), Base::Uuid::Random());
		setup->SetModificationTime(GetTimestamp());
		setup->SetParentJobId(cloudJobId);
		setup->SetVisible(true);
		ASSERT_TRUE(setup->Store());
		cache.Store(setup);

		ASSERT_FALSE(setup->GetId().IsNull());
		ASSERT_FALSE(setup->GetAssetFolderId().IsNull());
		job = std::static_pointer_cast<Cloud::Model::CloudJob>(cache.LookUp(cloudJobId));
		ASSERT_NE(job, nullptr);
		job->AddSetup(setup->GetLocalId());
		ASSERT_TRUE(job->Store());

		scan = CreateScan(setup->GetLocalId());
		scan->SetOwner(GetOwnerIdentifier());
		scan->SetModificationTime(GetTimestamp());
		scan->SetRemoteId(GetOwnerIdentifier(), Base::Uuid::Random());
		scan->SetParentSetupId(setup->GetLocalId());
		setup->AddScan(scan->GetLocalId());
		//scan->SetScanDataAssetId(scanAssetId);
		ASSERT_TRUE(scan->Store());
		ASSERT_FALSE(scan->GetScanDataAssetId().IsNull());
		scanAssetId = scan->GetScanDataAssetId();
		cache.Store(scan);
		cache.Store(setup);
	}

	CreateTestFile();
	UploadTestFile(setup->GetAssetFolderId(), scan, Sync::ScanPointCloudType::LWPO, { tmpfileIn });
	ASSERT_FALSE(scanAssetId.IsNull());

	std::this_thread::sleep_for(std::chrono::seconds(1));

	//scan->SetScanDataAssetId(scanAssetId);
	//ASSERT_TRUE(scan->Store());

	sm.NotifyDataModified();
	WaitForStatus(Sync::SyncState::InProgress);
	WaitForStatus(Sync::SyncState::Completed);
	sm.WaitForQueues();
	sm.DeInit();
	WaitForStatus(Sync::SyncState::NotStarted);

	OpenProject();

	sm.Init(settings);
	WaitForStatus(Sync::SyncState::InProgress);
	WaitForStatus(Sync::SyncState::Completed);
	sm.WaitForQueues();
	sm.DeInit();
	WaitForStatus(Sync::SyncState::NotStarted);

	auto loadedJob = std::static_pointer_cast<Cloud::Model::CloudJob>(cache.LookUp(cloudJobId));
	ASSERT_NE(loadedJob, nullptr);
	ASSERT_EQ(loadedJob->GetSetupIds().size(), 1);

	auto loadedSetup = cache.LookUp(loadedJob->GetSetupIds()[0]);
	ASSERT_NE(loadedSetup, nullptr);
	EXPECT_EQ(setup->GetName(), loadedSetup->GetName());
	EXPECT_FALSE(loadedSetup->GetId().IsNull());
	const auto &scanIds = std::static_pointer_cast<Cloud::Model::CloudSetup>(loadedSetup)->GetScanIds();
	ASSERT_FALSE(scanIds.empty());

	auto loadedScan = cache.LookUp(scanIds[0]);
	ASSERT_NE(loadedScan, nullptr);
	EXPECT_EQ(std::static_pointer_cast<Cloud::Model::CloudScan>(loadedScan)->GetParentSetupId(), loadedSetup->GetLocalId());
	EXPECT_FALSE(std::static_pointer_cast<Cloud::Model::CloudScan>(loadedScan)->GetScanDataAssetId().IsNull());

	ASSERT_NO_THROW(std::static_pointer_cast<Cloud::Model::CloudScan>(loadedScan)->GetLwpo());
	const auto &loadedPointCloud = std::static_pointer_cast<Cloud::Model::CloudScan>(loadedScan)->GetLwpo();
	ASSERT_EQ(loadedPointCloud.m_files.size(), 1);
	EXPECT_EQ(loadedPointCloud.m_files[0].m_localFileReference.filename(), tmpfileIn.filename());

	EXPECT_EQ(loadedPointCloud.m_files[0].m_checksum, checksum);
	EXPECT_TRUE(loadedPointCloud.m_isSynchronized);
}


TEST_F(SynchronizationFrameworkTest, TestSynchronizationBundleL2C)
{
	auto &framework = SynchronizationFramework::GetInstance();
	auto &sm = framework.GetSyncManager();
	auto &cache = framework.GetCacheManager();
	auto settings = Sync::SyncSettings::Create();

	auto setup1 = CreateSetup("Setup 001");
	auto scan1 = CreateScan(setup1->GetLocalId());
	setup1->AddScan(scan1->GetLocalId());
	auto setup2 = CreateSetup("Setup 002");
	auto scan2 = CreateScan(setup2->GetLocalId());
	setup2->AddScan(scan2->GetLocalId());
	auto bundle = CreateBundle("Bundle 001");

	bundle->AddSetup(setup1->GetLocalId());
	std::cout << "[Debug] Adding setup1 to bundle: " << setup1->GetLocalId().ToString() << std::endl;
	bundle->AddSetup(setup2->GetLocalId());
	std::cout << "[Debug] Adding setup2 to bundle: " << setup2->GetLocalId().ToString() << std::endl;
	Cloud::Model::CloudBundle::Link link;
	link.m_setupFrom = setup1->GetOwnedRemoteId();
	link.m_setupTo = setup2->GetOwnedRemoteId();
	link.m_offset = Helpers::Math::Matrix4d{1.0};
	link.m_locked = false;
	link.m_linkType = Cloud::Model::CloudBundle::Link::Type::ICPChecked;
	link.m_quality = 1.0;
	for (const auto &id : bundle->GetSetupIds())
	{
		std::cout << "[Debug] Setup in bundle: " << id.ToString() << std::endl;
	}
	bundle->AddLink(link);
	auto job =  std::static_pointer_cast<Cloud::Model::CloudJob>(cache.LookUp(cloudJobId));
	ASSERT_NE(job, nullptr);
	job->AddBundle(bundle->GetLocalId());
	{
		::Test::Helpers::CacheLocker locker(true);
		sm.UpdateObject(job);
		sm.UpdateObject(bundle);
		sm.UpdateObject(setup1);
		sm.UpdateObject(setup2);
		sm.UpdateObject(scan1);
		sm.UpdateObject(scan2);
	}
	sm.Init(settings);
	WaitForStatus(Sync::SyncState::InProgress);
	WaitForStatus(Sync::SyncState::Completed);
	sm.WaitForQueues();
	sm.DeInit();
	WaitForStatus(Sync::SyncState::NotStarted);

	auto loadedBundle = std::dynamic_pointer_cast<Cloud::Model::CloudBundle>(cache.LookUpByRemoteId(bundle->GetOwnedRemoteId()));
	ASSERT_TRUE(loadedBundle);

	auto loadedSetup1 = std::dynamic_pointer_cast<Cloud::Model::CloudSetup>(cache.LookUpByRemoteId(setup1->GetOwnedRemoteId()));
	ASSERT_NE(loadedSetup1, nullptr);
	EXPECT_EQ(setup1->GetName(), loadedSetup1->GetName());
	EXPECT_EQ(loadedSetup1->GetParentBundleId(), loadedBundle->GetLocalId());
	EXPECT_FALSE(loadedSetup1->GetId().IsNull());
	const auto &scanIds1 = loadedSetup1->GetScanIds();
	ASSERT_FALSE(scanIds1.empty());

	auto loadedSetup2 = std::dynamic_pointer_cast<Cloud::Model::CloudSetup>(cache.LookUpByRemoteId(setup2->GetOwnedRemoteId()));
	ASSERT_NE(loadedSetup1, nullptr);
	EXPECT_EQ(setup2->GetName(), loadedSetup2->GetName());
	EXPECT_EQ(loadedSetup2->GetParentBundleId(), loadedBundle->GetLocalId());
	EXPECT_FALSE(loadedSetup2->GetId().IsNull());
	const auto &scanIds2 = loadedSetup2->GetScanIds();
	ASSERT_FALSE(scanIds2.empty());

	auto cachedScan1 = cache.LookUp(scanIds1[0]);
	ASSERT_NE(cachedScan1, nullptr);
	auto loadedScan1 = Cloud::Model::CloudScan::Load(cachedScan1->GetId());
	ASSERT_NE(loadedScan1, nullptr);
	EXPECT_EQ(loadedScan1->GetParentSetupId(), loadedSetup1->GetLocalId());
	EXPECT_FALSE(loadedScan1->GetScanDataAssetId().IsNull());

	auto cachedScan2 = cache.LookUp(scanIds2[0]);
	ASSERT_NE(cachedScan2, nullptr);
	auto loadedScan2 = Cloud::Model::CloudScan::Load(cachedScan2->GetId());
	ASSERT_NE(loadedScan2, nullptr);
	EXPECT_EQ(loadedScan2->GetParentSetupId(), loadedSetup2->GetLocalId());
	EXPECT_FALSE(loadedScan2->GetScanDataAssetId().IsNull());

	ASSERT_NE(loadedBundle, nullptr);
	EXPECT_EQ(loadedBundle->GetName(), bundle->GetName());
	EXPECT_FALSE(loadedBundle->GetId().IsNull());
	const auto &setupIds = loadedBundle->GetSetupIds();
	ASSERT_EQ(setupIds.size(), 2);
	auto it = std::find(setupIds.begin(), setupIds.end(), loadedSetup1->GetLocalId());
	EXPECT_NE(it, setupIds.end());
	it = std::find(setupIds.begin(), setupIds.end(), loadedSetup2->GetLocalId());
	EXPECT_NE(it, setupIds.end());
	const auto &links = loadedBundle->GetLinks();
	ASSERT_EQ(links.size(), 1);
	EXPECT_EQ(links[0].m_setupFrom, loadedSetup1->GetOriginalId());
	EXPECT_EQ(links[0].m_setupTo, loadedSetup2->GetOriginalId());
	EXPECT_EQ(links[0].m_linkType, Cloud::Model::CloudBundle::Link::Type::ICPChecked);
	EXPECT_EQ(links[0].m_quality, 1.0);
	EXPECT_FALSE(links[0].m_locked);
	EXPECT_EQ(links[0].m_offset, Helpers::Math::Matrix4d{1.0});
}

TEST_F(SynchronizationFrameworkTest, TestSynchronizationBundleC2L)
{
	auto &framework = SynchronizationFramework::GetInstance();
	auto &sm = framework.GetSyncManager();
	auto &cache = framework.GetCacheManager();
	auto settings = Sync::SyncSettings::Create();

	//sm.Init(settings);
	//WaitForStatus(Sync::SyncState::InProgress);
	//WaitForStatus(Sync::SyncState::Completed);
	Cloud::Model::CloudJob::Ptr job = nullptr;
	Cloud::Model::CloudSetup::Ptr setup1 = nullptr;
	Cloud::Model::CloudSetup::Ptr setup2 = nullptr;
	Cloud::Model::CloudBundle::Ptr bundle = nullptr;
	{
		::Test::Helpers::CacheLocker locker(true);
		bundle = CreateBundle("Bundle 001");
		bundle->SetParentJobId(cloudJobId);
		bundle->SetOwner(GetOwnerIdentifier());
		bundle->SetRemoteId(GetOwnerIdentifier(), Base::Uuid::Random());
		ASSERT_TRUE(bundle->Store());
		cache.Store(bundle);
		setup1 = CreateSetup("Setup 001");
		setup1->SetParentBundleId(bundle->GetLocalId());
		setup1->SetModificationTime(GetTimestamp());
		ASSERT_TRUE(setup1->Store());
		cache.Store(setup1);
		ASSERT_FALSE(setup1->GetId().IsNull());
		ASSERT_FALSE(setup1->GetAssetFolderId().IsNull());
		setup2 = CreateSetup("Setup 002");
		setup2->SetParentBundleId(bundle->GetLocalId());
		setup2->SetModificationTime(GetTimestamp());
		ASSERT_TRUE(setup2->Store());
		cache.Store(setup2);
		ASSERT_FALSE(setup2->GetId().IsNull());
		ASSERT_FALSE(setup2->GetAssetFolderId().IsNull());
		bundle->AddSetup(setup1->GetLocalId());
		bundle->AddSetup(setup2->GetLocalId());

		Cloud::Model::CloudBundle::Link link;
		link.m_setupFrom = setup1->GetId();
		link.m_setupTo = setup2->GetId();
		link.m_offset = Helpers::Math::Matrix4d{1.0};
		link.m_locked = false;
		link.m_linkType = Cloud::Model::CloudBundle::Link::Type::ICPChecked;
		link.m_quality = 1.0;
		bundle->AddLink(link);
		ASSERT_TRUE(bundle->Store());
		setup1->SetParentBundleId(bundle->GetLocalId());
		setup2->SetParentBundleId(bundle->GetLocalId());
		ASSERT_TRUE(setup1->Store());
		ASSERT_TRUE(setup2->Store());
		cache.Store(bundle);
		cache.Store(setup1);
		cache.Store(setup2);

		job =  std::static_pointer_cast<Cloud::Model::CloudJob>(cache.LookUp(cloudJobId));
		ASSERT_NE(job, nullptr);
		job->AddBundle(bundle->GetLocalId());
		ASSERT_TRUE(job->Store());
		cache.Store(job);
	}
	/*UploadTestFile(setup->GetAssetFolderId());
	ASSERT_FALSE(scanAssetId.IsNull());

	auto scan = CreateScan(setup->GetOwnedRemoteId());
	scan->SetModificationTime(GetTimestamp());
	scan->SetRemoteId(Base::Uuid::Random());
	scan->SetParentSetupId(setup->GetId());
	//scan->SetScanDataAssetId(scanAssetId);
	scan->Store();

	std::this_thread::sleep_for(std::chrono::seconds(1));
	scan->SetScanDataAssetId(scanAssetId);
	scan->Store();

	sm.NotifyDataModified();
	WaitForStatus(Sync::SyncState::InProgress);
	WaitForStatus(Sync::SyncState::Completed);
	sm.WaitForQueues();
	sm.DeInit();
	WaitForStatus(Sync::SyncState::NotStarted);
*/
	OpenProject();
	sm.Init(settings);
	WaitForStatus(Sync::SyncState::InProgress);
	WaitForStatus(Sync::SyncState::Completed);
	sm.WaitForQueues();
	sm.DeInit();

	auto loadedBundle = std::dynamic_pointer_cast<Cloud::Model::CloudBundle>(cache.LookUpByRemoteId(bundle->GetId()));
	ASSERT_NE(loadedBundle, nullptr);

	auto loadedSetup1 = std::dynamic_pointer_cast<Cloud::Model::CloudSetup>(cache.LookUpByRemoteId(setup1->GetId()));
	ASSERT_NE(loadedSetup1, nullptr);
	EXPECT_EQ(setup1->GetName(), loadedSetup1->GetName());
	EXPECT_EQ(loadedSetup1->GetParentBundleId(), loadedBundle->GetLocalId());
	EXPECT_FALSE(loadedSetup1->GetId().IsNull());

	auto loadedSetup2 = std::dynamic_pointer_cast<Cloud::Model::CloudSetup>(cache.LookUpByRemoteId(setup2->GetId()));
	ASSERT_NE(loadedSetup2, nullptr);
	EXPECT_EQ(setup2->GetName(), loadedSetup2->GetName());
	EXPECT_EQ(loadedSetup2->GetParentBundleId(), loadedBundle->GetLocalId());
	EXPECT_FALSE(loadedSetup2->GetId().IsNull());

	EXPECT_EQ(loadedBundle->GetName(), bundle->GetName());
	EXPECT_FALSE(loadedBundle->GetId().IsNull());
	const auto &setupIds = loadedBundle->GetSetupIds();
	ASSERT_EQ(setupIds.size(), 2);
	auto it = std::find(setupIds.begin(), setupIds.end(), loadedSetup1->GetLocalId());
	EXPECT_NE(it, setupIds.end());
	it = std::find(setupIds.begin(), setupIds.end(), loadedSetup2->GetLocalId());
	EXPECT_NE(it, setupIds.end());
	const auto &links = loadedBundle->GetLinks();
	ASSERT_EQ(links.size(), 1);
	EXPECT_EQ(links[0].m_setupFrom, loadedSetup1->GetOriginalId());
	EXPECT_EQ(links[0].m_setupTo, loadedSetup2->GetOriginalId());
	EXPECT_EQ(links[0].m_linkType, Cloud::Model::CloudBundle::Link::Type::ICPChecked);
	EXPECT_EQ(links[0].m_quality, 1.0);
	EXPECT_FALSE(links[0].m_locked);
	EXPECT_EQ(links[0].m_offset, Helpers::Math::Matrix4d{1.0});


	//const auto &scanIds = std::static_pointer_cast<Cloud::Model::CloudSetup>(loadedSetup)->GetScanIds();
	//ASSERT_FALSE(scanIds.empty());

	/*auto loadedScan = cache.LookUp(scanIds[0]);
	ASSERT_NE(loadedScan, nullptr);
	EXPECT_EQ(std::static_pointer_cast<Cloud::Model::CloudScan>(loadedScan)->GetParentSetupId(), loadedSetup->GetId());
	EXPECT_FALSE(std::static_pointer_cast<Cloud::Model::CloudScan>(loadedScan)->GetScanDataAssetId().IsNull());

	ASSERT_NO_THROW(std::static_pointer_cast<Cloud::Model::CloudScan>(loadedScan)->GetLwpo());
	const auto &loadedPointCloud = std::static_pointer_cast<Cloud::Model::CloudScan>(loadedScan)->GetLwpo();
	ASSERT_EQ(loadedPointCloud.m_files.size(), 1);
	EXPECT_EQ(loadedPointCloud.m_files[0].m_localFileReference.filename(), tmpfileIn.filename());

	EXPECT_EQ(loadedPointCloud.m_files[0].m_checksum, checksum);
	EXPECT_TRUE(loadedPointCloud.m_isSynchronized);*/
}

TEST_F(SynchronizationFrameworkTest, TestSynchronizationLinkExistingSetupsL2C)
{
	auto &framework = SynchronizationFramework::GetInstance();
	auto &sm = framework.GetSyncManager();
	auto &cache = framework.GetCacheManager();
	auto settings = Sync::SyncSettings::Create();

	auto setup1 = CreateSetup("Setup 001");
	auto scan1 = CreateScan(setup1->GetLocalId());
	setup1->AddScan(scan1->GetLocalId());
	auto setup2 = CreateSetup("Setup 002");
	auto scan2 = CreateScan(setup2->GetLocalId());
	setup2->AddScan(scan2->GetLocalId());

	auto job =  std::static_pointer_cast<Cloud::Model::CloudJob>(cache.LookUp(cloudJobId));
	ASSERT_NE(job, nullptr);
	job->AddSetup(setup1->GetLocalId());
	job->AddSetup(setup2->GetLocalId());
	job->SetModificationTime(GetTimestamp());
	sm.Init(settings);
	WaitForStatus(Sync::SyncState::Completed);
	{
		::Test::Helpers::CacheLocker locker(true);
		sm.UpdateObject(job);
		sm.UpdateObject(setup1);
		sm.UpdateObject(setup2);
		sm.UpdateObject(scan1);
		sm.UpdateObject(scan2);
	}

	sm.WaitForQueues();
	sm.NotifyDataModified();
	WaitForStatus(Sync::SyncState::InProgress);
	WaitForStatus(Sync::SyncState::Completed);
	{
		auto loadedSetup1 = std::dynamic_pointer_cast<Cloud::Model::CloudSetup>(cache.LookUpByRemoteId(setup1->GetOwnedRemoteId()));
		ASSERT_NE(loadedSetup1, nullptr);
		EXPECT_EQ(setup1->GetName(), loadedSetup1->GetName());
		EXPECT_TRUE(loadedSetup1->GetParentBundleId().IsNull());
		EXPECT_FALSE(loadedSetup1->GetId().IsNull());
		const auto &scanIds1 = loadedSetup1->GetScanIds();
		ASSERT_FALSE(scanIds1.empty());

		auto loadedSetup2 = std::dynamic_pointer_cast<Cloud::Model::CloudSetup>(cache.LookUpByRemoteId(setup2->GetOwnedRemoteId()));
		ASSERT_NE(loadedSetup1, nullptr);
		EXPECT_EQ(setup2->GetName(), loadedSetup2->GetName());
		EXPECT_TRUE(loadedSetup2->GetParentBundleId().IsNull());
		EXPECT_FALSE(loadedSetup2->GetId().IsNull());
		const auto &scanIds2 = loadedSetup2->GetScanIds();
		ASSERT_FALSE(scanIds2.empty());

		auto cachedScan1 = cache.LookUp(scanIds1[0]);
		ASSERT_NE(cachedScan1, nullptr);
		auto loadedScan1 = Cloud::Model::CloudScan::Load(cachedScan1->GetId());
		ASSERT_NE(loadedScan1, nullptr);
		EXPECT_EQ(loadedScan1->GetParentSetupId(), loadedSetup1->GetLocalId());
		EXPECT_FALSE(loadedScan1->GetScanDataAssetId().IsNull());

		auto cachedScan2 = cache.LookUp(scanIds2[0]);
		ASSERT_NE(cachedScan2, nullptr);
		auto loadedScan2 = Cloud::Model::CloudScan::Load(cachedScan2->GetId());
		ASSERT_NE(loadedScan2, nullptr);
		EXPECT_EQ(loadedScan2->GetParentSetupId(), loadedSetup2->GetLocalId());
		EXPECT_FALSE(loadedScan2->GetScanDataAssetId().IsNull());
	}

	job = std::static_pointer_cast<Cloud::Model::CloudJob>(cache.LookUp(cloudJobId));
	job->RemoveSetup(setup1->GetLocalId());
	job->RemoveSetup(setup2->GetLocalId());
	job->SetModificationTime(GetTimestamp());
	auto bundle = CreateBundle("Bundle 001");
	bundle->AddSetup(setup1->GetLocalId());
	std::cout << "[Debug] Adding setup1 to bundle: " << setup1->GetOwnedRemoteId().ToString() << std::endl;
	bundle->AddSetup(setup2->GetLocalId());
	std::cout << "[Debug] Adding setup2 to bundle: " << setup2->GetOwnedRemoteId().ToString() << std::endl;
	Cloud::Model::CloudBundle::Link link;
	link.m_setupFrom = setup1->GetOwnedRemoteId();
	link.m_setupTo = setup2->GetOwnedRemoteId();
	link.m_offset = Helpers::Math::Matrix4d{1.0};
	link.m_locked = false;
	link.m_linkType = Cloud::Model::CloudBundle::Link::Type::ICPChecked;
	link.m_quality = 1.0;
	for (const auto &id : bundle->GetSetupIds())
	{
		std::cout << "[Debug] Setup in bundle: " << id.ToString() << std::endl;
	}
	bundle->AddLink(link);
	job->AddBundle(bundle->GetLocalId());
	job->SetModificationTime(GetTimestamp());
	{
		::Test::Helpers::CacheLocker locker(true);
		sm.UpdateObject(job);
		sm.UpdateObject(bundle);
	}
	sm.NotifyDataModified();
	WaitForStatus(Sync::SyncState::InProgress);
	WaitForStatus(Sync::SyncState::Completed);
	sm.WaitForQueues();
	sm.DeInit();
	WaitForStatus(Sync::SyncState::NotStarted);

	{
		auto loadedBundle = std::dynamic_pointer_cast<Cloud::Model::CloudBundle>(cache.LookUpByRemoteId(bundle->GetOwnedRemoteId()));
		ASSERT_NE(loadedBundle, nullptr);

		auto loadedSetup1 = std::dynamic_pointer_cast<Cloud::Model::CloudSetup>(cache.LookUpByRemoteId(setup1->GetOwnedRemoteId()));
		ASSERT_NE(loadedSetup1, nullptr);
		EXPECT_EQ(setup1->GetName(), loadedSetup1->GetName());
		EXPECT_EQ(loadedSetup1->GetParentBundleId(), loadedBundle->GetLocalId());
		EXPECT_FALSE(loadedSetup1->GetId().IsNull());
		const auto &scanIds1 = loadedSetup1->GetScanIds();
		ASSERT_FALSE(scanIds1.empty());

		auto loadedSetup2 = std::dynamic_pointer_cast<Cloud::Model::CloudSetup>(cache.LookUpByRemoteId(setup2->GetOwnedRemoteId()));
		ASSERT_NE(loadedSetup1, nullptr);
		EXPECT_EQ(setup2->GetName(), loadedSetup2->GetName());
		EXPECT_EQ(loadedSetup2->GetParentBundleId(), loadedBundle->GetLocalId());
		EXPECT_FALSE(loadedSetup2->GetId().IsNull());
		const auto &scanIds2 = loadedSetup2->GetScanIds();
		ASSERT_FALSE(scanIds2.empty());

		auto cachedScan1 = cache.LookUp(scanIds1[0]);
		ASSERT_NE(cachedScan1, nullptr);
		auto loadedScan1 = Cloud::Model::CloudScan::Load(cachedScan1->GetId());
		ASSERT_NE(loadedScan1, nullptr);
		EXPECT_EQ(loadedScan1->GetParentSetupId(), loadedSetup1->GetLocalId());
		EXPECT_FALSE(loadedScan1->GetScanDataAssetId().IsNull());

		auto cachedScan2 = cache.LookUp(scanIds2[0]);
		ASSERT_NE(cachedScan2, nullptr);
		auto loadedScan2 = Cloud::Model::CloudScan::Load(cachedScan2->GetId());
		ASSERT_NE(loadedScan2, nullptr);
		EXPECT_EQ(loadedScan2->GetParentSetupId(), loadedSetup2->GetLocalId());
		EXPECT_FALSE(loadedScan2->GetScanDataAssetId().IsNull());

		EXPECT_EQ(loadedBundle->GetName(), bundle->GetName());
		EXPECT_FALSE(loadedBundle->GetId().IsNull());
		const auto &setupIds = loadedBundle->GetSetupIds();
		ASSERT_EQ(setupIds.size(), 2);
		auto it = std::find(setupIds.begin(), setupIds.end(), loadedSetup1->GetLocalId());
		EXPECT_NE(it, setupIds.end());
		it = std::find(setupIds.begin(), setupIds.end(), loadedSetup2->GetLocalId());
		EXPECT_NE(it, setupIds.end());
		const auto &links = loadedBundle->GetLinks();
		ASSERT_EQ(links.size(), 1);
		EXPECT_EQ(links[0].m_setupFrom, loadedSetup1->GetOriginalId());
		EXPECT_EQ(links[0].m_setupTo, loadedSetup2->GetOriginalId());
		EXPECT_EQ(links[0].m_linkType, Cloud::Model::CloudBundle::Link::Type::ICPChecked);
		EXPECT_EQ(links[0].m_quality, 1.0);
		EXPECT_FALSE(links[0].m_locked);
		EXPECT_EQ(links[0].m_offset, Helpers::Math::Matrix4d{1.0});
	}
}

TEST_F(SynchronizationFrameworkTest, TestSynchronizationLinkExistingSetupsC2L)
{
	auto &framework = SynchronizationFramework::GetInstance();
	auto &sm = framework.GetSyncManager();
	auto &cache = framework.GetCacheManager();
	auto settings = Sync::SyncSettings::Create();

	/*sm.Init(settings);
	sm.NotifyDataModified();
	WaitForStatus(Sync::SyncState::InProgress);
	WaitForStatus(Sync::SyncState::Completed);*/
	Cloud::Model::CloudJob::Ptr job = nullptr;
	Cloud::Model::CloudSetup::Ptr setup1 = nullptr;
	Cloud::Model::CloudSetup::Ptr setup2 = nullptr;
	Cloud::Model::CloudScan::Ptr scan1 = nullptr;
	Cloud::Model::CloudScan::Ptr scan2 = nullptr;
	Cloud::Model::CloudBundle::Ptr bundle = nullptr;

	{
		::Test::Helpers::CacheLocker locker(true);
		setup1 = CreateSetup("Setup 001");
		setup1->SetModificationTime(GetTimestamp());
		ASSERT_TRUE(setup1->Store());
		ASSERT_FALSE(setup1->GetId().IsNull());
		ASSERT_FALSE(setup1->GetAssetFolderId().IsNull());
		setup2 = CreateSetup("Setup 002");
		setup2->SetModificationTime(GetTimestamp());
		ASSERT_TRUE(setup2->Store());
		ASSERT_FALSE(setup2->GetId().IsNull());
		ASSERT_FALSE(setup2->GetAssetFolderId().IsNull());
		cache.Store(setup1);
		cache.Store(setup2);

		job =  std::static_pointer_cast<Cloud::Model::CloudJob>(cache.LookUp(cloudJobId));
		ASSERT_NE(job, nullptr);
		std::cout << "Adding setup " << setup1->GetId().ToString() << " to job " << std::endl;
		std::cout << "Adding setup " << setup2->GetId().ToString() << " to job " << std::endl;
		job->AddSetup(setup1->GetLocalId());
		job->AddSetup(setup2->GetLocalId());
		ASSERT_TRUE(job->Store());
		scan1 = CreateScan(setup1->GetLocalId());
		scan1->SetModificationTime(GetTimestamp());
		scan1->SetOwner(GetOwnerIdentifier());
		scan1->SetRemoteId(GetOwnerIdentifier(), Base::Uuid::Random());
		scan1->SetParentSetupId(setup1->GetLocalId());
		setup1->AddScan(scan1->GetLocalId());
		//scan->SetScanDataAssetId(scanAssetId);
		ASSERT_TRUE(scan1->Store());
		cache.Store(scan1);

		scan2 = CreateScan(setup2->GetLocalId());
		scan2->SetModificationTime(GetTimestamp());
		scan2->SetOwner(GetOwnerIdentifier());
		scan2->SetRemoteId(GetOwnerIdentifier(), Base::Uuid::Random());
		scan2->SetParentSetupId(setup2->GetLocalId());
		setup2->AddScan(setup2->GetLocalId());
		//scan->SetScanDataAssetId(scanAssetId);
		ASSERT_TRUE(scan2->Store());
		cache.Store(scan2);

		ASSERT_TRUE(setup1->Store());
		ASSERT_TRUE(setup2->Store());
		cache.Store(setup1);
		cache.Store(setup2);
		ASSERT_TRUE(job->Store());
		cache.Store(job);
		std::cout << "Created scan" << scan1->GetId().ToString() << std::endl;
		std::cout << "Created scan" << scan2->GetId().ToString() << std::endl;
	}

	/*sm.NotifyDataModified();*/
	OpenProject();
	sm.Init(settings);
	WaitForStatus(Sync::SyncState::InProgress);
	WaitForStatus(Sync::SyncState::Completed);
	sm.WaitForQueues();

	//sm.DeInit();
	//WaitForStatus(Sync::SyncState::NotStarted);

	{
		auto loadedSetup1 = std::dynamic_pointer_cast<Cloud::Model::CloudSetup>(cache.LookUpByRemoteId(setup1->GetId()));
		ASSERT_NE(loadedSetup1, nullptr);
		EXPECT_EQ(setup1->GetName(), loadedSetup1->GetName());
		EXPECT_TRUE(loadedSetup1->GetParentBundleId().IsNull());
		EXPECT_FALSE(loadedSetup1->GetId().IsNull());

		auto loadedSetup2 = std::dynamic_pointer_cast<Cloud::Model::CloudSetup>(cache.LookUpByRemoteId(setup2->GetId()));
		ASSERT_NE(loadedSetup2, nullptr);
		EXPECT_EQ(setup2->GetName(), loadedSetup2->GetName());
		EXPECT_TRUE(loadedSetup2->GetParentBundleId().IsNull());
		EXPECT_FALSE(loadedSetup2->GetId().IsNull());
		setup1 = loadedSetup1;
		setup2 = loadedSetup2;
	}

	job = std::static_pointer_cast<Cloud::Model::CloudJob>(cache.LookUp(cloudJobId));
	job->RemoveSetup(setup1->GetLocalId());
	job->RemoveSetup(setup2->GetLocalId());

	bundle = CreateBundle("Bundle 001");
	bundle->SetOwner(GetOwnerIdentifier());
	bundle->SetRemoteId(GetOwnerIdentifier(), Base::Uuid::Random());
	ASSERT_TRUE(bundle->Store());

	{
		::Test::Helpers::CacheLocker locker(true);
		bundle->AddSetup(setup1->GetLocalId());
		bundle->AddSetup(setup2->GetLocalId());
		Cloud::Model::CloudBundle::Link link;
		link.m_setupFrom = setup1->GetOriginalId();
		link.m_setupTo = setup2->GetOriginalId();
		link.m_offset = Helpers::Math::Matrix4d{1.0};
		link.m_locked = false;
		link.m_linkType = Cloud::Model::CloudBundle::Link::Type::ICPChecked;
		link.m_quality = 1.0;
		bundle->AddLink(link);
		ASSERT_TRUE(bundle->Store());
		cache.Store(bundle);
		setup1->SetParentBundleId(bundle->GetLocalId());
		setup2->SetParentBundleId(bundle->GetLocalId());
		ASSERT_TRUE(setup1->Store());
		ASSERT_TRUE(setup2->Store());
		job->AddBundle(bundle->GetLocalId());
		ASSERT_TRUE(job->Store());
		cache.Erase(bundle->GetLocalId());
	}

	sm.NotifyDataModified();
	WaitForStatus(Sync::SyncState::InProgress);
	WaitForStatus(Sync::SyncState::Completed);
	sm.WaitForQueues();
	sm.DeInit();
	WaitForStatus(Sync::SyncState::NotStarted);

	{
		auto loadedBundle = std::dynamic_pointer_cast<Cloud::Model::CloudBundle>(cache.LookUpByRemoteId(bundle->GetId()));

		auto loadedSetup1 = std::dynamic_pointer_cast<Cloud::Model::CloudSetup>(cache.LookUpByRemoteId(setup1->GetId()));
		ASSERT_NE(loadedSetup1, nullptr);
		EXPECT_EQ(setup1->GetName(), loadedSetup1->GetName());
		EXPECT_EQ(loadedSetup1->GetParentBundleId(), loadedBundle->GetLocalId());
		EXPECT_FALSE(loadedSetup1->GetId().IsNull());

		auto loadedSetup2 = std::dynamic_pointer_cast<Cloud::Model::CloudSetup>(cache.LookUpByRemoteId(setup2->GetId()));
		ASSERT_NE(loadedSetup2, nullptr);
		EXPECT_EQ(setup2->GetName(), loadedSetup2->GetName());
		EXPECT_EQ(loadedSetup2->GetParentBundleId(), loadedBundle->GetLocalId());
		EXPECT_FALSE(loadedSetup2->GetId().IsNull());

		ASSERT_NE(loadedBundle, nullptr);
		EXPECT_EQ(loadedBundle->GetName(), bundle->GetName());
		EXPECT_FALSE(loadedBundle->GetId().IsNull());
		const auto &setupIds = loadedBundle->GetSetupIds();
		ASSERT_EQ(setupIds.size(), 2);
		auto it = std::find(setupIds.begin(), setupIds.end(), loadedSetup1->GetLocalId());
		EXPECT_NE(it, setupIds.end());
		it = std::find(setupIds.begin(), setupIds.end(), loadedSetup2->GetLocalId());
		EXPECT_NE(it, setupIds.end());
		const auto &links = loadedBundle->GetLinks();
		ASSERT_EQ(links.size(), 1);
		EXPECT_EQ(links[0].m_setupFrom, loadedSetup1->GetOriginalId());
		EXPECT_EQ(links[0].m_setupTo, loadedSetup2->GetOriginalId());
		EXPECT_EQ(links[0].m_linkType, Cloud::Model::CloudBundle::Link::Type::ICPChecked);
		EXPECT_EQ(links[0].m_quality, 1.0);
		EXPECT_FALSE(links[0].m_locked);
		EXPECT_EQ(links[0].m_offset, Helpers::Math::Matrix4d{1.0});
	}
}

TEST_F(SynchronizationFrameworkTest, TestSynchronizationMoveSetupBetweenBundlesL2C)
{
	auto &framework = SynchronizationFramework::GetInstance();
	auto &sm = framework.GetSyncManager();
	auto &cache = framework.GetCacheManager();
	auto settings = Sync::SyncSettings::Create();

	std::vector<Cloud::Model::CloudSetup::Ptr> setups;
	std::vector<Cloud::Model::CloudScan::Ptr> scans;
	std::vector<Cloud::Model::CloudBundle::Ptr> bundles;
	auto job =  std::static_pointer_cast<Cloud::Model::CloudJob>(cache.LookUp(cloudJobId));
	ASSERT_NE(job, nullptr);
	{
		::Test::Helpers::CacheLocker locker(true);
		for (const auto &name : { "Setup 001", "Setup 002", "Setup 003", "Setup 004" })
		{
			setups.emplace_back(CreateSetup(name));
			scans.emplace_back(CreateScan(setups.back()->GetLocalId()));
			setups.back()->AddScan(scans.back()->GetLocalId());
			sm.UpdateObject(setups.back());
			sm.UpdateObject(scans.back());
		}

		for (const auto &name : { "Bundle 001", "Bundle 002" })
		{
			bundles.emplace_back(CreateBundle(name));
			auto &bundle = bundles.back();
			auto &setup1 = setups[(bundles.size() - 1) * 2];
			auto &setup2 = setups[(bundles.size() - 1) * 2 + 1];
			bundle->AddSetup(setup1->GetLocalId());
			bundle->AddSetup(setup2->GetLocalId());
			auto link = CreateLink(setup1->GetOwnedRemoteId(),
					       setup2->GetOwnedRemoteId());
			bundle->AddLink(link);
			job->AddBundle(bundle->GetLocalId());
			sm.UpdateObject(bundle);
		}
		sm.UpdateObject(job);
	}

	std::cout << "STEP 1: Synchronize setups and bundles to the cloud" << std::endl;
	sm.Init(settings);
	WaitForStatus(Sync::SyncState::InProgress);
	WaitForStatus(Sync::SyncState::Completed);
	sm.WaitForQueues();

	std::cout << "STEP 2: Verify loaded bundles and setups" << std::endl;
	{
		int index = 0;
		for (auto &bundle : bundles)
		{
			auto &setup1 = setups[index * 2];
			auto &setup2 = setups[index * 2 + 1];
			auto cachedBundle = std::dynamic_pointer_cast<Cloud::Model::CloudBundle>(cache.LookUpByRemoteId(bundle->GetOwnedRemoteId()));
			ASSERT_NE(cachedBundle, nullptr);
			auto loadedBundle = Cloud::Model::CloudBundle::Load(cachedBundle->GetId());
			VerifyBundle(loadedBundle, bundle, setup1, setup2);
			VerifyBundle(cachedBundle, bundle, setup1, setup2);

			auto cachedSetup1 = std::dynamic_pointer_cast<Cloud::Model::CloudSetup>(cache.LookUpByRemoteId(setup1->GetOwnedRemoteId()));
			ASSERT_NE(cachedSetup1, nullptr);
			auto loadedSetup1 = Cloud::Model::CloudSetup::Load(cachedSetup1->GetId());
			ASSERT_NE(loadedSetup1, nullptr);
			VerifySetupInBundle(loadedSetup1, setup1, loadedBundle);
			VerifySetupInBundle(cachedSetup1, setup1, cachedBundle);
			setup1 = cachedSetup1;

			auto cachedSetup2 = std::dynamic_pointer_cast<Cloud::Model::CloudSetup>(cache.LookUpByRemoteId(setup2->GetOwnedRemoteId()));
			ASSERT_NE(cachedSetup2, nullptr);
			auto loadedSetup2 = Cloud::Model::CloudSetup::Load(cachedSetup2->GetId());
			ASSERT_NE(loadedSetup2, nullptr);
			VerifySetupInBundle(loadedSetup2, setup2, loadedBundle);
			VerifySetupInBundle(cachedSetup2, setup2, cachedBundle);
			setup2 = cachedSetup2;

			bundle = cachedBundle;
			++index;
		}
	}


	std::cout << "STEP 3: Move setups between bundles" << std::endl;
	{
		bundles[0]->RemoveLink(bundles[0]->GetLinks()[0]);
		bundles[0]->RemoveSetup(setups[1]->GetLocalId());
		setups[1]->SetParentBundleId(Base::Uuid::Null());
		bundles[0]->SetModificationTime(GetTimestamp());
		bundles[1]->AddSetup(setups[1]->GetLocalId());
		auto link = CreateLink(setups[1]->GetOriginalId(), setups[2]->GetOriginalId());
		bundles[1]->AddLink(link);
		setups[1]->SetParentBundleId(bundles[1]->GetLocalId());
		setups[1]->SetModificationTime(GetTimestamp());
		bundles[1]->SetModificationTime(GetTimestamp());
		auto customCachedSetup1 = std::dynamic_pointer_cast<Cloud::Model::CloudSetup>(cache.LookUpByRemoteId(setups[1]->GetOwnedRemoteId()));
		ASSERT_NE(customCachedSetup1, nullptr);
		ASSERT_EQ(customCachedSetup1->GetScanIds().size(), 1);
		{
			::Test::Helpers::CacheLocker locker(true);
			sm.UpdateObject(setups[1]);
			sm.UpdateObject(bundles[0]);
			sm.UpdateObject(bundles[1]);
		}

		// Make sure full synchronization cycle passes after modifications
		WaitForStatus(Sync::SyncState::Completed);
		sm.NotifyDataModified();
		WaitForStatus(Sync::SyncState::InProgress);
		WaitForStatus(Sync::SyncState::Completed);
		sm.WaitForQueues();

		{
			auto cachedBundle = std::dynamic_pointer_cast<Cloud::Model::CloudBundle>(cache.LookUpByRemoteId(bundles[0]->GetOriginalId()));
			ASSERT_FALSE(cachedBundle);
			auto loadedBundle = Cloud::Model::CloudBundle::Load(bundles[0]->GetId());
			ASSERT_FALSE(loadedBundle);
		}

		{
			auto cachedBundle = std::dynamic_pointer_cast<Cloud::Model::CloudBundle>(cache.LookUpByRemoteId(bundles[1]->GetOriginalId()));
			ASSERT_NE(cachedBundle, nullptr);
			auto loadedBundle = Cloud::Model::CloudBundle::Load(cachedBundle->GetId());
			ASSERT_NE(loadedBundle, nullptr);
			std::cout << "[Debug] Veryfing links in bundle: " << bundles[1]->GetName() << std::endl;
			for (const auto &bundle : { loadedBundle, cachedBundle })
			{
				ASSERT_NE(bundle, nullptr);
				EXPECT_EQ(bundle->GetName(), bundle->GetName());
				EXPECT_FALSE(bundle->GetId().IsNull());
				const auto &setupIds = bundle->GetSetupIds();
				ASSERT_EQ(setupIds.size(), 3);
				auto it = std::find(setupIds.cbegin(), setupIds.cend(), setups[1]->GetLocalId());
				EXPECT_NE(it, setupIds.end());
				it = std::find(setupIds.cbegin(), setupIds.cend(), setups[2]->GetLocalId());
				EXPECT_NE(it, setupIds.cend());
				it = std::find(setupIds.cbegin(), setupIds.cend(), setups[3]->GetLocalId());
				EXPECT_NE(it, setupIds.cend());
				ASSERT_EQ(bundle->GetLinks().size(), 2);
				const auto &links = bundle->GetLinks();

				std::unordered_map<Base::Uuid, Base::Uuid> expectedLinks =
				{
					{setups[2]->GetOriginalId(), setups[3]->GetOriginalId()},
					{setups[1]->GetOriginalId(), setups[2]->GetOriginalId()}
				};

				for (const auto &link : links)
				{
					const auto &it = expectedLinks.find(link.m_setupFrom);
					ASSERT_TRUE(it != expectedLinks.end());
					EXPECT_EQ(it->second, link.m_setupTo);
					expectedLinks.erase(it);
				}

				EXPECT_EQ(expectedLinks.size(), 0);
			}

			for (auto i = 1; i < setups.size(); ++i)
			{
				auto cachedSetup = std::dynamic_pointer_cast<Cloud::Model::CloudSetup>(cache.LookUpByRemoteId(setups[i]->GetOriginalId()));
				auto loadedSetup = Cloud::Model::CloudSetup::Load(cachedSetup->GetId());
				std::cout << "Verifying setup: " << setups[i]->GetName() << std::endl;
				VerifySetupInBundle(loadedSetup, setups[i], loadedBundle);
				VerifySetupInBundle(cachedSetup, setups[i], cachedBundle);
			}
		}

	}
	sm.WaitForQueues();
	sm.DeInit();
	WaitForStatus(Sync::SyncState::NotStarted);
}

TEST_F(SynchronizationFrameworkTest, TestSynchronizationMoveSetupBetweenBundlesC2L)
{
	auto &framework = SynchronizationFramework::GetInstance();
	auto &sm = framework.GetSyncManager();
	auto &cache = framework.GetCacheManager();
	auto settings = Sync::SyncSettings::Create();

	std::vector<Cloud::Model::CloudSetup::Ptr> setups;
	std::vector<Cloud::Model::CloudScan::Ptr> scans;
	std::vector<Cloud::Model::CloudBundle::Ptr> bundles;

	/*sm.Init(settings);
	sm.NotifyDataModified();
	WaitForStatus(Sync::SyncState::InProgress);
	WaitForStatus(Sync::SyncState::Completed);*/

	for (const auto &name : { "Bundle 001", "Bundle 002" })
	{
		auto bundle = CreateBundle(name);
		ASSERT_TRUE(bundle->Store());
		bundles.emplace_back(bundle);
	}

	{
		::Test::Helpers::CacheLocker locker(true);
		for (const auto &name : { "Setup 001", "Setup 002", "Setup 003", "Setup 004" })
		{
			auto setup = CreateSetup(name);
			ASSERT_TRUE(setup->Store());
			ASSERT_FALSE(setup->GetId().IsNull());
			ASSERT_FALSE(setup->GetAssetFolderId().IsNull());
			cache.Store(setup);
			setups.emplace_back(setup);
			auto scan = CreateScan(setup->GetLocalId());
			ASSERT_TRUE(scan->Store());
			ASSERT_FALSE(scan->GetId().IsNull());
			ASSERT_FALSE(scan->GetScanDataAssetId().IsNull());
			setup->AddScan(scan->GetLocalId());
			setup->AddScan(scan->GetLocalId());
			cache.Store(scan);
			ASSERT_TRUE(setup->Store());
			cache.Store(setup);
			scans.emplace_back(scan);
		}

		for (auto i=0; i < bundles.size(); ++i)
		{
			auto &bundle = bundles[i];
			bundle->AddSetup(setups[i * 2]->GetLocalId());
			bundle->AddSetup(setups[i * 2 + 1]->GetLocalId());
			auto link = CreateLink(setups[i * 2]->GetId(), setups[i * 2 + 1]->GetId());
			bundle->AddLink(link);
			ASSERT_TRUE(bundle->Store());
			cache.Store(bundle);
			setups[i * 2]->SetParentBundleId(bundle->GetLocalId());
			setups[i * 2 + 1]->SetParentBundleId(bundle->GetLocalId());
			ASSERT_TRUE(setups[i * 2]->Store());
			ASSERT_TRUE(setups[i * 2 + 1]->Store());
			cache.Store(setups[i * 2]);
			cache.Store(setups[i * 2 + 1]);
		}
	}

	std::cout << "STEP 1: Synchronize setups and bundles local model" << std::endl;
	//sm.WaitForQueues();

	// Make sure full synchronization cycle passes after modifications
	OpenProject();
	sm.Init(settings);
	WaitForStatus(Sync::SyncState::InProgress);
	WaitForStatus(Sync::SyncState::Completed);
	sm.WaitForQueues();

	std::cout << "STEP 2: Verify loaded bundles and setups" << std::endl;
	{
		int index = 0;
		for (auto &bundle : bundles)
		{
			auto &setup1 = setups[index * 2];
			auto &setup2 = setups[index * 2 + 1];
			auto cachedBundle = std::dynamic_pointer_cast<Cloud::Model::CloudBundle>(cache.LookUpByRemoteId(bundle->GetId()));
			ASSERT_NE(cachedBundle, nullptr);
			auto loadedBundle = Cloud::Model::CloudBundle::Load(cachedBundle->GetId());
			ASSERT_NE(loadedBundle, nullptr);
			VerifyBundle(loadedBundle, bundle, setup1, setup2);
			VerifyBundle(cachedBundle, bundle, setup1, setup2);

			auto cachedSetup1 = std::dynamic_pointer_cast<Cloud::Model::CloudSetup>(cache.LookUpByRemoteId(setup1->GetOwnedRemoteId()));
			setup1->SetId(cachedSetup1->GetId());
			auto loadedSetup1 = Cloud::Model::CloudSetup::Load(setup1->GetId());
			VerifySetupInBundle(loadedSetup1, setup1, loadedBundle);
			VerifySetupInBundle(cachedSetup1, setup1, cachedBundle);
			setup1 = cachedSetup1;

			auto cachedSetup2 = std::dynamic_pointer_cast<Cloud::Model::CloudSetup>(cache.LookUpByRemoteId(setup2->GetOwnedRemoteId()));
			setup2->SetId(cachedSetup2->GetId());
			auto loadedSetup2 = Cloud::Model::CloudSetup::Load(setup2->GetId());
			VerifySetupInBundle(loadedSetup2, setup2, loadedBundle);
			VerifySetupInBundle(cachedSetup2, setup2, cachedBundle);
			setup2 = cachedSetup2;

			bundle = cachedBundle;
			++index;
		}
	}


	std::cout << "STEP 3: Move setups between bundles" << std::endl;
	{
		bundles[0]->RemoveLink(bundles[0]->GetLinks()[0]);
		bundles[0]->RemoveSetup(setups[1]->GetLocalId());
		setups[1]->SetParentBundleId(Base::Uuid::Null());
		bundles[0]->SetModificationTime(GetTimestamp());
		bundles[1]->AddSetup(setups[1]->GetLocalId());
		auto link = CreateLink(setups[1]->GetId(), setups[2]->GetId());
		bundles[1]->AddLink(link);
		setups[1]->SetParentBundleId(bundles[1]->GetLocalId());
		setups[1]->SetModificationTime(GetTimestamp());
		bundles[1]->SetModificationTime(GetTimestamp());

		ASSERT_TRUE(bundles[0]->Store());
		ASSERT_TRUE(bundles[1]->Store());
		ASSERT_TRUE(setups[1]->Store());
	}

	// Make sure full synchronization cycle passes after modifications
	WaitForStatus(Sync::SyncState::Completed);
	sm.NotifyDataModified();
	WaitForStatus(Sync::SyncState::InProgress);
	WaitForStatus(Sync::SyncState::Completed);
	sm.WaitForQueues();

	{
		{
			auto cachedBundle = std::dynamic_pointer_cast<Cloud::Model::CloudBundle>(cache.LookUp(bundles[0]->GetLocalId()));
			ASSERT_FALSE(cachedBundle);
			auto loadedBundle = Cloud::Model::CloudBundle::Load(bundles[0]->GetId());
			ASSERT_FALSE(loadedBundle);
		}

		{
			auto cachedBundle = std::dynamic_pointer_cast<Cloud::Model::CloudBundle>(cache.LookUp(bundles[1]->GetLocalId()));
			auto loadedBundle = Cloud::Model::CloudBundle::Load(cachedBundle->GetId());
			for (const auto &bundle : { loadedBundle, cachedBundle })
			{
				ASSERT_NE(bundle, nullptr);
				EXPECT_EQ(bundle->GetName(), bundle->GetName());
				EXPECT_FALSE(bundle->GetId().IsNull());
				const auto &setupIds = bundle->GetSetupIds();
				ASSERT_EQ(setupIds.size(), 3);
				auto it = std::find(setupIds.cbegin(), setupIds.cend(), setups[1]->GetLocalId());
				EXPECT_NE(it, setupIds.end());
				it = std::find(setupIds.cbegin(), setupIds.cend(), setups[2]->GetLocalId());
				EXPECT_NE(it, setupIds.cend());
				it = std::find(setupIds.cbegin(), setupIds.cend(), setups[3]->GetLocalId());
				EXPECT_NE(it, setupIds.cend());
				ASSERT_EQ(bundle->GetLinks().size(), 2);
				const auto &links = bundle->GetLinks();

				std::unordered_map<Base::Uuid, Base::Uuid> expectedLinks =
				{
					{setups[2]->GetOriginalId(), setups[3]->GetOriginalId()},
					{setups[1]->GetOriginalId(), setups[2]->GetOriginalId()}
				};

				for (const auto &link : links)
				{
					const auto &it = expectedLinks.find(link.m_setupFrom);
					ASSERT_TRUE(it != expectedLinks.end());
					EXPECT_EQ(it->second, link.m_setupTo);
					expectedLinks.erase(it);
				}

				EXPECT_EQ(expectedLinks.size(), 0);
			}

			{
				auto cachedSetup = std::dynamic_pointer_cast<Cloud::Model::CloudSetup>(cache.LookUp(setups[0]->GetLocalId()));
				ASSERT_NE(cachedSetup, nullptr);
				auto loadedSetup = Cloud::Model::CloudSetup::Load(cachedSetup->GetId());
				ASSERT_NE(loadedSetup, nullptr);

				EXPECT_EQ(cachedSetup->GetParentBundleId(), Base::Uuid::Null());
				EXPECT_EQ(loadedSetup->GetParentBundleId(), Base::Uuid::Null());
			}

			for (auto i = 1; i < setups.size(); ++i)
			{
				auto cachedSetup = std::dynamic_pointer_cast<Cloud::Model::CloudSetup>(cache.LookUp(setups[i]->GetLocalId()));
				ASSERT_NE(cachedSetup, nullptr);
				auto loadedSetup = Cloud::Model::CloudSetup::Load(cachedSetup->GetId());
				ASSERT_NE(loadedSetup, nullptr);
				std::cout << "Verifying setup: " << setups[i]->GetName() << std::endl;
				VerifySetupInBundle(loadedSetup, setups[i], loadedBundle);
				VerifySetupInBundle(cachedSetup, setups[i], cachedBundle);
			}
		}
	}

	sm.DeInit();
	sm.WaitForQueues();
	sm.NotifyDataModified();
	WaitForStatus(Sync::SyncState::NotStarted);
}


TEST_F(SynchronizationFrameworkTest, TestSynchronizationRemoveSetupInTheMiddleOfBundleL2C)
{
	auto &framework = SynchronizationFramework::GetInstance();
	auto &sm = framework.GetSyncManager();
	auto &cache = framework.GetCacheManager();
	auto settings = Sync::SyncSettings::Create();

	std::vector<Cloud::Model::CloudSetup::Ptr> setups;
	std::vector<Cloud::Model::CloudScan::Ptr> scans;
	auto job = std::static_pointer_cast<Cloud::Model::CloudJob>(cache.LookUp(cloudJobId));
	Cloud::Model::CloudBundle::Ptr bundle = CreateBundle("Bundle 001");
	{
		::Test::Helpers::CacheLocker locker(true);
		for (const auto &name : { "Setup 001", "Setup 002", "Setup 003", "Setup 004", "Setup 005" })
		{
			setups.emplace_back(CreateSetup(name));
			scans.emplace_back(CreateScan(setups.back()->GetLocalId()));
			setups.back()->AddScan(scans.back()->GetLocalId());
			bundle->AddSetup(setups.back()->GetLocalId());
			sm.UpdateObject(setups.back());
			sm.UpdateObject(scans.back());
		}

		for (auto i = 0; i < setups.size() - 1; ++i)
		{
			auto link = CreateLink(setups[i]->GetOwnedRemoteId(), setups[i + 1]->GetOwnedRemoteId());
			bundle->AddLink(link);
		}
		sm.UpdateObject(bundle);
		job->AddBundle(bundle->GetLocalId());
		sm.UpdateObject(job);
	}


	std::cout << "STEP 1: Synchronize setups and bundles to the cloud" << std::endl;
	sm.Init(settings);
	WaitForStatus(Sync::SyncState::InProgress);
	WaitForStatus(Sync::SyncState::Completed);
	sm.WaitForQueues();

	std::cout << "STEP 2: Verify loaded bundles and setups" << std::endl;
	{
		auto cachedBundle = std::dynamic_pointer_cast<Cloud::Model::CloudBundle>(cache.LookUpByRemoteId(bundle->GetOwnedRemoteId()));
		ASSERT_NE(cachedBundle, nullptr);
		auto loadedBundle = Cloud::Model::CloudBundle::Load(cachedBundle->GetId());

		for (auto &setup : setups)
		{
			auto cachedSetup = std::dynamic_pointer_cast<Cloud::Model::CloudSetup>(cache.LookUpByRemoteId(setup->GetOwnedRemoteId()));
			setup = cachedSetup;
		}

		for (auto &testBundle : { loadedBundle, cachedBundle })
		{
			ASSERT_NE(testBundle, nullptr);
			EXPECT_EQ(testBundle->GetName(), bundle->GetName());
			EXPECT_FALSE(testBundle->GetId().IsNull());
			const auto &setupIds = testBundle->GetSetupIds();
			ASSERT_EQ(setupIds.size(), 5);
			for (const auto &setup : setups)
			{
				auto it = std::find(setupIds.begin(), setupIds.end(), setup->GetLocalId());
				EXPECT_NE(it, setupIds.end());
			}
			const auto &links = testBundle->GetLinks();
			ASSERT_EQ(links.size(), 4);
			for (auto i=0; i < links.size(); ++i)
			{
				std::cout << "Setup from owner ID: " << setups[i]->GetOwnedRemoteId().ToString() << std::endl;
				std::cout << "Setup to owner ID: " << setups[i + 1]->GetOwnedRemoteId().ToString() << std::endl;
				EXPECT_EQ(links[i].m_setupFrom, setups[i]->GetOriginalId());
				EXPECT_EQ(links[i].m_setupTo, setups[i + 1]->GetOriginalId());
				EXPECT_EQ(links[i].m_linkType, Cloud::Model::CloudBundle::Link::Type::ICPChecked);
				EXPECT_EQ(links[i].m_quality, 1.0);
				EXPECT_FALSE(links[i].m_locked);
				EXPECT_EQ(links[i].m_offset, Helpers::Math::Matrix4d{1.0});
			}
			for (auto &setup : setups)
			{
				auto loadedSetup = Cloud::Model::CloudSetup::Load(setup->GetId());
				ASSERT_NE(loadedSetup, nullptr);
				auto cachedSetup = std::dynamic_pointer_cast<Cloud::Model::CloudSetup>(cache.LookUpByRemoteId(setup->GetOwnedRemoteId()));
				ASSERT_NE(cachedSetup, nullptr);
				VerifySetupInBundle(loadedSetup, setup, testBundle);
				VerifySetupInBundle(cachedSetup, setup, testBundle);
				setup = cachedSetup;

			}
		}
		bundle = cachedBundle;
	}

	{
		std::cout << "STEP 3: Remove setup in the middle of bundles" << std::endl;

		auto &setupToRemove = setups[2];
		std::vector<Cloud::Model::CloudBundle::Link> linksToRemove;
		for (const auto &link : bundle->GetLinks())
		{
			if (link.m_setupFrom == setupToRemove->GetOriginalId() || link.m_setupTo == setupToRemove->GetOriginalId())
			{
				linksToRemove.emplace_back(link);
			}
		}
		ASSERT_EQ(linksToRemove.size(), 2);
		for (const auto &link : linksToRemove)
		{
			bundle->RemoveLink(link);
		}
		auto linkToMove = bundle->GetLinks().back();
		bundle->RemoveLink(linkToMove);
		bundle->RemoveSetup(setupToRemove->GetLocalId());
		bundle->RemoveSetup(Cloud::Model::GetModelId(linkToMove.m_setupFrom));
		bundle->RemoveSetup(Cloud::Model::GetModelId(linkToMove.m_setupTo));

		job->AddSetup(setupToRemove->GetLocalId());
		setupToRemove->SetParentBundleId(Base::Uuid::Null());
		setupToRemove->SetModificationTime(GetTimestamp());
		bundle->SetModificationTime(GetTimestamp());
		ASSERT_EQ(bundle->GetLinks().size(), 1);
		ASSERT_EQ(bundle->GetSetupIds().size(), 2);


		auto secondBundle = CreateBundle("Bundle 002");
		{
			::Test::Helpers::CacheLocker locker(true);
			for (auto index = 3; index < setups.size(); ++index)
			{
				auto &setup = setups[index];
				secondBundle->AddSetup(setup->GetLocalId());
				//secondBundle->AddSetup(setup->GetOwnedRemoteId());
				//setup->SetParentBundleId(secondBundle->GetOwnedRemoteId());
				setup->SetModificationTime(GetTimestamp());
				sm.UpdateObject(setup);
			}
			secondBundle->AddLink(linkToMove);
			secondBundle->SetModificationTime(GetTimestamp());

			auto job = std::static_pointer_cast<Cloud::Model::CloudJob>(cache.LookUp(cloudJobId));
			job->AddBundle(secondBundle->GetLocalId());
			job->SetModificationTime(GetTimestamp());
			sm.UpdateObject(setupToRemove);
			sm.UpdateObject(bundle);
			sm.UpdateObject(secondBundle);
			sm.UpdateObject(job);
		}
	}

	sm.NotifyDataModified();
	WaitForStatus(Sync::SyncState::InProgress);
	WaitForStatus(Sync::SyncState::Completed);
	sm.WaitForQueues();

	{
		std::cout << "STEP 4: Verify bundles content" << std::endl;
		job = std::static_pointer_cast<Cloud::Model::CloudJob>(cache.LookUp(cloudJobId));
		ASSERT_EQ(job->GetBundleIds().size(), 2);
		int it = 0;
		for (const auto &bundleId : job->GetBundleIds())
		{
			std::cout << "Processing bundle:  " << bundleId.ToString() << std::endl;
			auto cachedBundle = std::dynamic_pointer_cast<Cloud::Model::CloudBundle>(cache.LookUp(bundleId));
			ASSERT_NE(cachedBundle, nullptr);
			auto loadedBundle = Cloud::Model::CloudBundle::Load(cachedBundle->GetId());
			ASSERT_NE(loadedBundle, nullptr);
			for (const auto &testBundle : { loadedBundle, cachedBundle })
			{
				std::cout << "Testing setup ids" << std::endl;
				const auto &setupIds = testBundle->GetSetupIds();
				ASSERT_EQ(setupIds.size(), 2);
				for (const auto &setupId : setupIds)
				{
					auto cachedSetup = std::dynamic_pointer_cast<Cloud::Model::CloudSetup>(cache.LookUp(setupId));
					ASSERT_NE(cachedSetup, nullptr);
					auto loadedSetup = Cloud::Model::CloudSetup::Load(cachedSetup->GetId());
					ASSERT_NE(loadedSetup, nullptr);
					const auto it = std::find_if(setups.cbegin(), setups.cend(),
						[&](const Cloud::Model::CloudSetup::Ptr &s) { return s->GetLocalId() == setupId; });
					ASSERT_NE(it, setups.cend());
					VerifySetupInBundle(cachedSetup, *it, testBundle);
					VerifySetupInBundle(loadedSetup, *it, testBundle);
				}
			}

		}
	}

	sm.WaitForQueues();
	sm.DeInit();
	WaitForStatus(Sync::SyncState::NotStarted);
}

TEST_F(SynchronizationFrameworkTest, TestSynchronizationRemoveSetupInTheMiddleOfBundleC2L)
{
	auto &framework = SynchronizationFramework::GetInstance();
	auto &sm = framework.GetSyncManager();
	auto &cache = framework.GetCacheManager();
	auto settings = Sync::SyncSettings::Create();
	Cloud::Model::CloudJob::Ptr job = nullptr;

	std::vector<Cloud::Model::CloudSetup::Ptr> setups;
	std::vector<Cloud::Model::CloudScan::Ptr> scans;
	/*sm.Init(settings);
	sm.NotifyDataModified();
	WaitForStatus(Sync::SyncState::InProgress);
	WaitForStatus(Sync::SyncState::Completed);*/


	Cloud::Model::CloudBundle::Ptr bundle = CreateBundle("Bundle 001");
	{
		::Test::Helpers::CacheLocker locker(true);
		ASSERT_TRUE(bundle->Store());
		cache.Store(bundle);

		for (const auto &name : { "Setup 001", "Setup 002", "Setup 003", "Setup 004", "Setup 005" })
		{
			auto setup = CreateSetup(name);
			setup->SetParentBundleId(bundle->GetLocalId());
			ASSERT_TRUE(setup->Store());
			ASSERT_FALSE(setup->GetId().IsNull());
			ASSERT_FALSE(setup->GetAssetFolderId().IsNull());
			cache.Store(setup);
			setups.emplace_back(setup);
			auto scan = CreateScan(setup->GetLocalId());
			ASSERT_TRUE(scan->Store());
			ASSERT_FALSE(scan->GetId().IsNull());
			ASSERT_FALSE(scan->GetScanDataAssetId().IsNull());
			setup->AddScan(scan->GetLocalId());
			cache.Store(scan);
			scans.emplace_back(scan);
			bundle->AddSetup(setup->GetLocalId());
			cache.Store(setup);
		}
		for (auto i = 0; i < setups.size() - 1; ++i)
		{
			auto link = CreateLink(setups[i]->GetId(), setups[i + 1]->GetId());
			bundle->AddLink(link);
		}
		ASSERT_TRUE(bundle->Store());
		cache.Store(bundle);
		job =  std::static_pointer_cast<Cloud::Model::CloudJob>(cache.LookUp(cloudJobId));
		job->AddBundle(bundle->GetLocalId());
		ASSERT_TRUE(job->Store());
		cache.Store(job);
	}
	ASSERT_EQ(job->GetBundleIds().size(), 1);

	std::cout << "STEP 1: Synchronize setups and bundles from cloud to local model" << std::endl;
	//sm.WaitForQueues();

	OpenProject();
	sm.Init(settings);
	sm.NotifyDataModified();
	WaitForStatus(Sync::SyncState::InProgress);
	WaitForStatus(Sync::SyncState::Completed);
	sm.WaitForQueues();

	job =  std::static_pointer_cast<Cloud::Model::CloudJob>(cache.LookUp(cloudJobId));
	ASSERT_EQ(job->GetBundleIds().size(), 1);
	{
		std::cout << "STEP 2: Verify loaded bundles and setups" << std::endl;
		{
			for (const auto &setup : setups)
			{
				setup->SetLocalId(cache.GetLocalIdByRemoteId(setup->GetId()));
				ASSERT_FALSE(setup->GetLocalId().IsNull());
			}

			auto cachedBundle = std::dynamic_pointer_cast<Cloud::Model::CloudBundle>(cache.LookUpByRemoteId(bundle->GetId()));
			auto loadedBundle = Cloud::Model::CloudBundle::Load(cachedBundle->GetId());

			for (auto &testBundle : { loadedBundle, cachedBundle })
			{
				ASSERT_NE(testBundle, nullptr);
				EXPECT_EQ(testBundle->GetName(), bundle->GetName());
				EXPECT_FALSE(testBundle->GetId().IsNull());
				const auto &setupIds = testBundle->GetSetupIds();
				ASSERT_EQ(setupIds.size(), 5);
				for (const auto &setup : setups)
				{
					auto it = std::find(setupIds.begin(), setupIds.end(), setup->GetLocalId());
					EXPECT_NE(it, setupIds.end());
				}
				const auto &links = testBundle->GetLinks();
				ASSERT_EQ(links.size(), 4);
				for (auto i=0; i < links.size(); ++i)
				{
					EXPECT_EQ(links[i].m_setupFrom, setups[i]->GetOriginalId());
					EXPECT_EQ(links[i].m_setupTo, setups[i + 1]->GetOriginalId());
					EXPECT_EQ(links[i].m_linkType, Cloud::Model::CloudBundle::Link::Type::ICPChecked);
					EXPECT_EQ(links[i].m_quality, 1.0);
					EXPECT_FALSE(links[i].m_locked);
					EXPECT_EQ(links[i].m_offset, Helpers::Math::Matrix4d{1.0});
				}
				for (auto &setup : setups)
				{
					auto cachedSetup = std::dynamic_pointer_cast<Cloud::Model::CloudSetup>(cache.LookUpByRemoteId(setup->GetOwnedRemoteId()));
					ASSERT_NE(cachedSetup, nullptr);
					auto loadedSetup = Cloud::Model::CloudSetup::Load(cachedSetup->GetId());
					ASSERT_NE(loadedSetup, nullptr);
					VerifySetupInBundle(loadedSetup, setup, testBundle);
					VerifySetupInBundle(cachedSetup, setup, testBundle);
					setup = cachedSetup;
				}
			}
			bundle = cachedBundle;
		}
	}
	job =  std::static_pointer_cast<Cloud::Model::CloudJob>(cache.LookUp(cloudJobId));
	ASSERT_EQ(job->GetBundleIds().size(), 1);
	// FIXME: Hack for missing locks in HxDR
	sm.NotifyDataModified();
	WaitForStatus(Sync::SyncState::InProgress);
	WaitForStatus(Sync::SyncState::Completed);
	sm.WaitForQueues();
	job =  std::static_pointer_cast<Cloud::Model::CloudJob>(cache.LookUp(cloudJobId));
	ASSERT_EQ(job->GetBundleIds().size(), 1);
	{
		std::cout << "STEP 3: Remove setup in the middle of bundles" << std::endl;
		{
			::Test::Helpers::CacheLocker locker(true);

			bundle = std::dynamic_pointer_cast<Cloud::Model::CloudBundle>(cache.LookUpByRemoteId(bundle->GetOwnedRemoteId()));
			ASSERT_NE(bundle, nullptr);

			for (auto &setup : setups)
			{
				setup = std::dynamic_pointer_cast<Cloud::Model::CloudSetup>(cache.LookUpByRemoteId(setup->GetOwnedRemoteId()));
				ASSERT_NE(setup, nullptr);
			}

			auto &setupToRemove = setups[2];
			std::vector<Cloud::Model::CloudBundle::Link> linksToRemove;
			for (const auto &link : bundle->GetLinks())
			{
				if (link.m_setupFrom == setupToRemove->GetOriginalId() || link.m_setupTo == setupToRemove->GetOriginalId())
				{
					linksToRemove.emplace_back(link);
				}
			}
			ASSERT_EQ(linksToRemove.size(), 2);
			for (const auto &link : linksToRemove)
			{
				bundle->RemoveLink(link);
			}
			auto linkToMove = bundle->GetLinks().back();
			bundle->RemoveLink(linkToMove);
			bundle->RemoveSetup(setupToRemove->GetLocalId());
			bundle->RemoveSetup(Cloud::Model::GetModelId(linkToMove.m_setupFrom));
			bundle->RemoveSetup(Cloud::Model::GetModelId(linkToMove.m_setupTo));

			setupToRemove->SetParentBundleId(Base::Uuid::Null());
			ASSERT_TRUE(setupToRemove->Store());
			ASSERT_TRUE(bundle->Store());
			job = std::static_pointer_cast<Cloud::Model::CloudJob>(cache.LookUp(cloudJobId));
			job->AddSetup(setupToRemove->GetLocalId());
			ASSERT_TRUE(job->Store());

			auto secondBundle = CreateBundle("Bundle 002");
			ASSERT_TRUE(secondBundle->Store());
			cache.Store(secondBundle);
			for (auto index = 3; index < setups.size(); ++index)
			{
				auto &setup = setups[index];
				secondBundle->AddSetup(setup->GetLocalId());
				setup->SetParentBundleId(secondBundle->GetLocalId());
				ASSERT_TRUE(setup->Store());
			}
			secondBundle->AddLink(linkToMove);
			ASSERT_TRUE(secondBundle->Store());
			job->AddBundle(secondBundle->GetLocalId());
			ASSERT_TRUE(job->Store());
			ASSERT_EQ(job->GetBundleIds().size(), 2);
			cache.Erase(secondBundle->GetLocalId());
		}

		sm.NotifyDataModified();
		WaitForStatus(Sync::SyncState::InProgress);
		WaitForStatus(Sync::SyncState::Completed);
		sm.WaitForQueues();

		std::cout << "STEP 4: Verify bundles content" << std::endl;
		auto job = std::static_pointer_cast<Cloud::Model::CloudJob>(cache.LookUp(cloudJobId));
		ASSERT_EQ(job->GetBundleIds().size(), 2);

		int it = 0;
		for (const auto &bundleId : job->GetBundleIds())
		{
			auto cachedBundle = std::dynamic_pointer_cast<Cloud::Model::CloudBundle>(cache.LookUp(bundleId));
			ASSERT_NE(cachedBundle, nullptr);
			auto loadedBundle = Cloud::Model::CloudBundle::Load(cachedBundle->GetId());
			ASSERT_NE(loadedBundle, nullptr);
			for (const auto &testBundle : { loadedBundle, cachedBundle })
			{
				const auto &setupIds = testBundle->GetSetupIds();
				ASSERT_EQ(setupIds.size(), 2);
				for (const auto &setupId : setupIds)
				{
					auto cachedSetup = std::dynamic_pointer_cast<Cloud::Model::CloudSetup>(cache.LookUp(setupId));
					ASSERT_NE(cachedSetup, nullptr);
					auto loadedSetup = Cloud::Model::CloudSetup::Load(cachedSetup->GetId());
					ASSERT_NE(loadedSetup, nullptr);
					const auto it = std::find_if(setups.cbegin(), setups.cend(),
						[&](const Cloud::Model::CloudSetup::Ptr &s) { return s->GetLocalId() == setupId; });
					ASSERT_NE(it, setups.cend());
					VerifySetupInBundle(cachedSetup, *it, testBundle);
					VerifySetupInBundle(loadedSetup, *it, testBundle);
				}
			}

		}
	}
	sm.DeInit();
	sm.WaitForQueues();
	sm.NotifyDataModified();
	WaitForStatus(Sync::SyncState::NotStarted);
}


TEST_F(SynchronizationFrameworkTest, TestThumbnailSynchronizationFromLocalToCloud)
{
	auto settings = Sync::SyncSettings::Create();
	auto &framework = SynchronizationFramework::GetInstance();
	auto &sm = framework.GetSyncManager();
	auto &cache = framework.GetCacheManager();

	auto setup = CreateSetup("Setup 001");
	auto scan = CreateScan(setup->GetLocalId());
	setup->AddScan(scan->GetLocalId());
	auto job =  std::static_pointer_cast<Cloud::Model::CloudJob>(cache.LookUp(cloudJobId));
	ASSERT_NE(job, nullptr);
	job->AddSetup(setup->GetLocalId());
	std::filesystem::path jobAssetsDir = testDir / remoteJobId.ToString();
	std::filesystem::path jobThumbnailPath = jobAssetsDir / "job_thumbnail.jpg";
	std::filesystem::path setupAssetsDir = jobAssetsDir / setup->GetOwnedRemoteId().ToString();
	std::filesystem::path setupThumbnailPath = setupAssetsDir / "setup_thumbnail.jpg";
	ASSERT_TRUE(std::filesystem::create_directory(jobAssetsDir));
	ASSERT_TRUE(std::filesystem::create_directory(setupAssetsDir));
	{
		std::ofstream thumbnailFile(jobThumbnailPath, std::ios::binary);
		thumbnailFile.write(reinterpret_cast<const char *>(ThumbnailData.data()), ThumbnailData.size());
	}
	{
		std::ofstream thumbnailFile(setupThumbnailPath, std::ios::binary);
		thumbnailFile.write(reinterpret_cast<const char *>(ThumbnailData.data()), ThumbnailData.size());
	}

	Cloud::Model::ThumbnailProperties setupThumbnail;
	setupThumbnail.m_name = setupThumbnailPath.filename().string();
	setupThumbnail.m_lastModificationTime = GetTimestamp();
	setup->SetThumbnailProperties(setupThumbnail);

	{
		::Test::Helpers::CacheLocker locker(true);
		sm.UpdateObject(job);
		sm.UpdateObject(setup);
		sm.UpdateObject(scan);
	}
	sm.Init(settings);
	WaitForStatus(Sync::SyncState::InProgress);
	WaitForStatus(Sync::SyncState::Completed);
	sm.WaitForQueues();
	job = std::static_pointer_cast<Cloud::Model::CloudJob>(cache.LookUp(cloudJobId));
	Cloud::Model::ThumbnailProperties jobThumbnail;
	jobThumbnail.m_name = jobThumbnailPath.filename().string();
	jobThumbnail.m_lastModificationTime = GetTimestamp();
	job->SetThumbnail(remoteJobId, jobThumbnail);
	job->SetModificationTime(GetTimestamp());
	{
		::Test::Helpers::CacheLocker locker(true);
		sm.UpdateObject(job);
	}
	sm.NotifyDataModified();
	WaitForStatus(Sync::SyncState::InProgress);
	WaitForStatus(Sync::SyncState::Completed);
	sm.WaitForQueues();
	sm.DeInit();
	WaitForStatus(Sync::SyncState::NotStarted);

	auto loadedJob = std::static_pointer_cast<Cloud::Model::CloudJob>(cache.LookUp(job->GetLocalId()));
	ASSERT_NE(loadedJob, nullptr);
	try
	{
		const auto &thumbnailProperties = loadedJob->GetThumbnail(remoteJobId);
		EXPECT_EQ(thumbnailProperties.m_name, jobThumbnail.m_name);
		EXPECT_TRUE(thumbnailProperties.m_lastModificationTime > jobThumbnail.m_lastModificationTime);
		EXPECT_FALSE(thumbnailProperties.m_id.IsNull());
		EXPECT_TRUE(thumbnailProperties.m_isSynchronized);
	}
	catch (const std::runtime_error &e)
	{
		FAIL() << "Failed to get job thumbnail: " << e.what();
	}
	auto loadedSetup = cache.LookUpByRemoteId(setup->GetOwnedRemoteId());
	ASSERT_NE(loadedSetup, nullptr);
	EXPECT_EQ(setup->GetName(), loadedSetup->GetName());
	EXPECT_FALSE(loadedSetup->GetId().IsNull());
	const auto &scanIds = setup->GetScanIds();
	ASSERT_FALSE(scanIds.empty());
	{
		const auto &thumbnailProperties = std::static_pointer_cast<Cloud::Model::CloudSetup>(loadedSetup)->GetThumbnailProperties();
		EXPECT_EQ(thumbnailProperties.m_name, setupThumbnail.m_name);
		EXPECT_TRUE(thumbnailProperties.m_lastModificationTime > setupThumbnail.m_lastModificationTime);
		EXPECT_FALSE(thumbnailProperties.m_id.IsNull());
		EXPECT_TRUE(thumbnailProperties.m_isSynchronized);
	}
}

TEST_F(SynchronizationFrameworkTest, TestThumbnailSynchronizationFromCloudToLocal)
{
	auto &framework = SynchronizationFramework::GetInstance();
	auto &sm = framework.GetSyncManager();
	auto &cache = framework.GetCacheManager();
	auto settings = Sync::SyncSettings::Create();
	Cloud::Model::CloudJob::Ptr job = nullptr;
	Cloud::Model::CloudSetup::Ptr setup = nullptr;
	Cloud::Model::CloudScan::Ptr scan = nullptr;

	/*sm.Init(settings);
	WaitForStatus(Sync::SyncState::InProgress);
	WaitForStatus(Sync::SyncState::Completed);*/
	{
		::Test::Helpers::CacheLocker locker(true);
		setup = CreateSetup("Setup 001");
		setup->SetOwner(GetOwnerIdentifier());
		setup->SetRemoteId(GetOwnerIdentifier(), Base::Uuid::Random());
		setup->SetModificationTime(GetTimestamp());
		setup->SetParentJobId(cloudJobId);
		setup->SetVisible(true);
		ASSERT_TRUE(setup->Store());
		cache.Store(setup);


		ASSERT_FALSE(setup->GetId().IsNull());
		ASSERT_FALSE(setup->GetAssetFolderId().IsNull());

		job = std::static_pointer_cast<Cloud::Model::CloudJob>(cache.LookUp(cloudJobId));
		ASSERT_NE(job, nullptr);
		job->AddSetup(setup->GetLocalId());
		job->SetModificationTime(GetTimestamp());
		ASSERT_TRUE(job->Store());
		UploadJobThumbnail(job);
		UploadSetupThumbnail(setup);

		scan = CreateScan(setup->GetLocalId());
		scan->SetModificationTime(GetTimestamp());
		scan->SetOwner(GetOwnerIdentifier());
		scan->SetRemoteId(GetOwnerIdentifier(), Base::Uuid::Random());
		scan->SetParentSetupId(setup->GetLocalId());
		ASSERT_TRUE(scan->Store());
		cache.Store(scan);
		cache.Store(job);
	}

	OpenProject();
	sm.Init(settings);

	sm.NotifyDataModified();
	WaitForStatus(Sync::SyncState::InProgress);
	WaitForStatus(Sync::SyncState::Completed);
	sm.WaitForQueues();
	sm.DeInit();
	WaitForStatus(Sync::SyncState::NotStarted);

	auto loadedJob = std::static_pointer_cast<Cloud::Model::CloudJob>(cache.LookUp(job->GetLocalId()));
	ASSERT_NE(loadedJob, nullptr);
	try
	{
		const auto &thumbnailProperties = loadedJob->GetThumbnail(remoteJobId);
		EXPECT_FALSE(thumbnailProperties.m_name.empty());
		EXPECT_TRUE(thumbnailProperties.m_lastModificationTime > 0);
		EXPECT_FALSE(thumbnailProperties.m_id.IsNull());
		EXPECT_TRUE(thumbnailProperties.m_isSynchronized);
	}
	catch (const std::runtime_error &e)
	{
		FAIL() << "Failed to get job thumbnail: " << e.what();
	}
	auto loadedSetup = cache.LookUpByRemoteId(setup->GetOwnedRemoteId());
	ASSERT_NE(loadedSetup, nullptr);
	EXPECT_EQ(setup->GetName(), loadedSetup->GetName());
	EXPECT_FALSE(loadedSetup->GetId().IsNull());
	EXPECT_FALSE(loadedSetup->GetLocalId().IsNull());
	{
		const auto &thumbnailProperties = std::static_pointer_cast<Cloud::Model::CloudSetup>(loadedSetup)->GetThumbnailProperties();
		EXPECT_FALSE(thumbnailProperties.m_name.empty());
		EXPECT_TRUE(thumbnailProperties.m_lastModificationTime > 0);
		EXPECT_FALSE(thumbnailProperties.m_id.IsNull());
		EXPECT_TRUE(thumbnailProperties.m_isSynchronized);
	}
}

TEST_F(SynchronizationFrameworkTest, TestSynchronizationOfMultiplePointCloudsL2C)
{
	auto settings = Sync::SyncSettings::Create();
	auto &framework = SynchronizationFramework::GetInstance();
	auto &sm = framework.GetSyncManager();
	auto &cache = framework.GetCacheManager();

	auto setup = CreateSetup("Setup 001");
	auto scan = CreateScan(setup->GetLocalId(), false);
	auto dataDir = testDir / setup->GetOwnedRemoteId().ToString();
	std::filesystem::create_directories(dataDir);
	
	AddOrUpdatePointCloudLwpo(scan, dataDir);

	{
		auto hspcFile = dataDir / kHspcFileName;
		auto checksum = CreatePointCloudFile(hspcFile);
		Cloud::Model::CloudScan::PointCloud hspc = {
			.m_containerType = Cloud::Model::CloudScan::PointCloudContainerType::HSPC,
			.m_files = { {
				.m_size = std::filesystem::file_size(hspcFile),
				.m_referencedAsset = Base::Uuid::Null(),
				.m_localFileReference = hspcFile,
				.m_checksum = checksum } }
		};
		scan->AddOrUpdatePointCloud(hspc);
	}
	auto job =  std::static_pointer_cast<Cloud::Model::CloudJob>(cache.LookUp(cloudJobId));
	ASSERT_NE(job, nullptr);
	job->AddSetup(setup->GetLocalId());
	job->SetModificationTime(GetTimestamp());
	setup->AddScan(scan->GetLocalId());
	{
		::Test::Helpers::CacheLocker locker(true);
		sm.UpdateObject(job);
		sm.UpdateObject(setup);
		sm.UpdateObject(scan);
	}
	settings->SetSyncHspc(true);
	sm.Init(settings);
	WaitForStatus(Sync::SyncState::InProgress);
	WaitForStatus(Sync::SyncState::Completed);
	sm.WaitForQueues();
	sm.DeInit();
	WaitForStatus(Sync::SyncState::NotStarted);

	auto loadedSetup = cache.LookUpByRemoteId(setup->GetOwnedRemoteId());
	ASSERT_NE(loadedSetup, nullptr);
	EXPECT_EQ(setup->GetName(), loadedSetup->GetName());
	EXPECT_FALSE(loadedSetup->GetId().IsNull());
	const auto &scanIds = setup->GetScanIds();
	ASSERT_FALSE(scanIds.empty());

	auto cachedScan = std::static_pointer_cast<Cloud::Model::CloudScan>(cache.LookUp(scanIds[0]));
	auto loadedScan = Cloud::Model::CloudScan::Load(cachedScan->GetId());
	ASSERT_NE(loadedScan, nullptr);
	EXPECT_EQ(loadedScan->GetParentSetupId(), loadedSetup->GetLocalId());
	EXPECT_FALSE(loadedScan->GetScanDataAssetId().IsNull());
	{
		ASSERT_NO_THROW(loadedScan->GetLwpo());
		auto &lwpo = loadedScan->GetLwpo();
		EXPECT_EQ(lwpo.m_isFinalized, true);
		EXPECT_EQ(lwpo.m_files.size(), 4);
		auto &hspc = loadedScan->GetHspc();
		EXPECT_EQ(hspc.m_isFinalized, true);
		EXPECT_EQ(hspc.m_files.size(), 1);
	}
	{
		ASSERT_NO_THROW(cachedScan->GetLwpo());
		auto &lwpo = cachedScan->GetLwpo();
		EXPECT_EQ(lwpo.m_isFinalized, true);
		EXPECT_EQ(lwpo.m_isSynchronized, true);
		EXPECT_EQ(lwpo.m_files.size(), 4);
		auto &hspc = cachedScan->GetHspc();
		EXPECT_EQ(hspc.m_isFinalized, true);
		EXPECT_EQ(hspc.m_isSynchronized, true);
		EXPECT_EQ(hspc.m_files.size(), 1);
	}
}

TEST_F(SynchronizationFrameworkTest, TestSynchronizationOfMultiplePointCloudsSingleUploadL2C)
{
	auto settings = Sync::SyncSettings::Create();
	auto &framework = SynchronizationFramework::GetInstance();
	auto &sm = framework.GetSyncManager();
	auto &cache = framework.GetCacheManager();

	auto setup = CreateSetup("Setup 001");
	auto scan = CreateScan(setup->GetLocalId(), false);
	auto dataDir = testDir / setup->GetOwnedRemoteId().ToString();
	std::filesystem::create_directories(dataDir);
	
	AddOrUpdatePointCloudLwpo(scan, dataDir);

	{
		auto hspcFile = dataDir / kHspcFileName;
		auto checksum = CreatePointCloudFile(hspcFile);
		Cloud::Model::CloudScan::PointCloud hspc = {
			.m_containerType = Cloud::Model::CloudScan::PointCloudContainerType::HSPC,
			.m_files = { {
				.m_size = std::filesystem::file_size(hspcFile),
				.m_referencedAsset = Base::Uuid::Null(),
				.m_localFileReference = hspcFile,
				.m_checksum = checksum } }
		};
		scan->AddOrUpdatePointCloud(hspc);
	}
	auto job =  std::static_pointer_cast<Cloud::Model::CloudJob>(cache.LookUp(cloudJobId));
	ASSERT_NE(job, nullptr);
	job->AddSetup(setup->GetLocalId());
	job->SetModificationTime(GetTimestamp());
	setup->AddScan(scan->GetLocalId());
	{
		::Test::Helpers::CacheLocker locker(true);
		sm.UpdateObject(job);
		sm.UpdateObject(setup);
		sm.UpdateObject(scan);
	}
	settings->SetSyncLwpo(false);
	settings->SetSyncHspc(true);
	sm.Init(settings);
	WaitForStatus(Sync::SyncState::InProgress);
	WaitForStatus(Sync::SyncState::Completed);
	sm.WaitForQueues();
	sm.DeInit();
	WaitForStatus(Sync::SyncState::NotStarted);

	auto loadedSetup = cache.LookUpByRemoteId(setup->GetOwnedRemoteId());
	ASSERT_NE(loadedSetup, nullptr);
	EXPECT_EQ(setup->GetName(), loadedSetup->GetName());
	EXPECT_FALSE(loadedSetup->GetId().IsNull());
	const auto &scanIds = setup->GetScanIds();
	ASSERT_FALSE(scanIds.empty());

	auto cachedScan = std::static_pointer_cast<Cloud::Model::CloudScan>(cache.LookUp(scanIds[0]));
	auto loadedScan = Cloud::Model::CloudScan::Load(cachedScan->GetId());
	ASSERT_NE(loadedScan, nullptr);
	EXPECT_EQ(loadedScan->GetParentSetupId(), loadedSetup->GetLocalId());
	EXPECT_FALSE(loadedScan->GetScanDataAssetId().IsNull());
	{
		ASSERT_NO_THROW(loadedScan->GetLwpo());
		auto &lwpo = loadedScan->GetLwpo();
		EXPECT_EQ(lwpo.m_isFinalized, false);
		EXPECT_EQ(lwpo.m_files.size(), 4);
		auto &hspc = loadedScan->GetHspc();
		EXPECT_EQ(hspc.m_isFinalized, true);
		EXPECT_EQ(hspc.m_files.size(), 1);
	}
	{
		ASSERT_NO_THROW(cachedScan->GetLwpo());
		auto &lwpo = cachedScan->GetLwpo();
		EXPECT_EQ(lwpo.m_isFinalized, false);
		EXPECT_EQ(lwpo.m_isSynchronized, false);
		EXPECT_EQ(lwpo.m_files.size(), 4);
		auto &hspc = cachedScan->GetHspc();
		EXPECT_EQ(hspc.m_isFinalized, true);
		EXPECT_EQ(hspc.m_isSynchronized, true);
		EXPECT_EQ(hspc.m_files.size(), 1);
	}
}

TEST_F(SynchronizationFrameworkTest, TestSynchronizationOfMultiplePointCloudsC2L)
{
	auto &framework = SynchronizationFramework::GetInstance();
	auto &sm = framework.GetSyncManager();
	auto &cache = framework.GetCacheManager();
	auto settings = Sync::SyncSettings::Create();
	Cloud::Model::CloudJob::Ptr job = nullptr;
	Cloud::Model::CloudSetup::Ptr setup = nullptr;
	Cloud::Model::CloudScan::Ptr scan = nullptr;

	sm.Init(settings);
	WaitForStatus(Sync::SyncState::InProgress);
	WaitForStatus(Sync::SyncState::Completed);
	{
		::Test::Helpers::CacheLocker locker(true);
		setup = CreateSetup("Setup 001");
		setup->SetOwner(GetOwnerIdentifier());
		setup->SetRemoteId(GetOwnerIdentifier(), Base::Uuid::Random());
		setup->SetModificationTime(GetTimestamp());
		setup->SetParentJobId(cloudJobId);
		setup->SetVisible(true);
		ASSERT_TRUE(setup->Store());
		cache.Store(setup);

		ASSERT_FALSE(setup->GetId().IsNull());
		ASSERT_FALSE(setup->GetAssetFolderId().IsNull());
		job = std::static_pointer_cast<Cloud::Model::CloudJob>(cache.LookUp(cloudJobId));
		ASSERT_NE(job, nullptr);
		job->AddSetup(setup->GetLocalId());
		ASSERT_TRUE(job->Store());

		scan = CreateScan(setup->GetLocalId(), false);
		scan->SetOwner(GetOwnerIdentifier());
		scan->SetModificationTime(GetTimestamp());
		scan->SetRemoteId(GetOwnerIdentifier(), Base::Uuid::Random());
		scan->SetParentSetupId(setup->GetLocalId());
		setup->AddScan(scan->GetLocalId());
		//scan->SetScanDataAssetId(scanAssetId);
		ASSERT_TRUE(scan->Store());
		ASSERT_FALSE(scan->GetScanDataAssetId().IsNull());
		scanAssetId = scan->GetScanDataAssetId();
		cache.Store(scan);
		cache.Store(setup);
	}

	auto dataDir = testDir / "UploadQueue";
	std::filesystem::create_directories(dataDir);

	UploadTestFile(setup->GetAssetFolderId(), scan, Sync::ScanPointCloudType::LWPO, AddOrUpdatePointCloudLwpo(scan, dataDir));

	{
		auto hspcFile = dataDir / kHspcFileName;
		auto checksum = CreatePointCloudFile(hspcFile);
		Cloud::Model::CloudScan::PointCloud hspc = {
			.m_containerType = Cloud::Model::CloudScan::PointCloudContainerType::HSPC,
			.m_files = { {
				.m_size = std::filesystem::file_size(hspcFile),
				.m_referencedAsset = Base::Uuid::Null(),
				.m_localFileReference = hspcFile,
				.m_checksum = checksum } }
		};
		scan->AddOrUpdatePointCloud(hspc);
		UploadTestFile(setup->GetAssetFolderId(), scan, Sync::ScanPointCloudType::HSPC, { hspcFile });
	}

	ASSERT_FALSE(scanAssetId.IsNull());

	std::this_thread::sleep_for(std::chrono::seconds(1));

	//scan->SetScanDataAssetId(scanAssetId);
	//ASSERT_TRUE(scan->Store());

	sm.NotifyDataModified();
	WaitForStatus(Sync::SyncState::InProgress);
	WaitForStatus(Sync::SyncState::Completed);
	sm.WaitForQueues();
	sm.DeInit();
	WaitForStatus(Sync::SyncState::NotStarted);

	OpenProject();

	settings->SetSyncHspc(true);
	sm.Init(settings);
	WaitForStatus(Sync::SyncState::InProgress);
	WaitForStatus(Sync::SyncState::Completed);
	sm.WaitForQueues();
	sm.DeInit();
	WaitForStatus(Sync::SyncState::NotStarted);

	auto loadedJob = std::static_pointer_cast<Cloud::Model::CloudJob>(cache.LookUp(cloudJobId));
	ASSERT_NE(loadedJob, nullptr);
	ASSERT_EQ(loadedJob->GetSetupIds().size(), 1);

	auto loadedSetup = cache.LookUp(loadedJob->GetSetupIds()[0]);
	ASSERT_NE(loadedSetup, nullptr);
	EXPECT_EQ(setup->GetName(), loadedSetup->GetName());
	EXPECT_FALSE(loadedSetup->GetId().IsNull());
	const auto &scanIds = std::static_pointer_cast<Cloud::Model::CloudSetup>(loadedSetup)->GetScanIds();
	ASSERT_FALSE(scanIds.empty());

	auto loadedScan = std::static_pointer_cast<Cloud::Model::CloudScan>(cache.LookUp(scanIds[0]));
	ASSERT_NE(loadedScan, nullptr);
	EXPECT_EQ(loadedScan->GetParentSetupId(), loadedSetup->GetLocalId());
	EXPECT_FALSE(loadedScan->GetScanDataAssetId().IsNull());

	{
		ASSERT_NO_THROW(loadedScan->GetLwpo());
		const auto &loadedPointCloud = loadedScan->GetLwpo();
		ASSERT_EQ(loadedPointCloud.m_files.size(), 4);
		EXPECT_TRUE(loadedPointCloud.m_isSynchronized);
		EXPECT_TRUE(loadedPointCloud.m_isFinalized);
	}
	{
		ASSERT_NO_THROW(loadedScan->GetHspc());
		const auto &loadedPointCloud = loadedScan->GetHspc();
		ASSERT_EQ(loadedPointCloud.m_files.size(), 1);
		EXPECT_TRUE(loadedPointCloud.m_isSynchronized);
		EXPECT_TRUE(loadedPointCloud.m_isFinalized);
	}
}


TEST_F(SynchronizationFrameworkTest, TestSynchronizationOfMultiplePointCloudsSingleDownloadC2L)
{
	auto &framework = SynchronizationFramework::GetInstance();
	auto &sm = framework.GetSyncManager();
	auto &cache = framework.GetCacheManager();
	auto settings = Sync::SyncSettings::Create();
	Cloud::Model::CloudJob::Ptr job = nullptr;
	Cloud::Model::CloudSetup::Ptr setup = nullptr;
	Cloud::Model::CloudScan::Ptr scan = nullptr;

	sm.Init(settings);
	WaitForStatus(Sync::SyncState::InProgress);
	WaitForStatus(Sync::SyncState::Completed);
	{
		::Test::Helpers::CacheLocker locker(true);
		setup = CreateSetup("Setup 001");
		setup->SetOwner(GetOwnerIdentifier());
		setup->SetRemoteId(GetOwnerIdentifier(), Base::Uuid::Random());
		setup->SetModificationTime(GetTimestamp());
		setup->SetParentJobId(cloudJobId);
		setup->SetVisible(true);
		ASSERT_TRUE(setup->Store());
		cache.Store(setup);

		ASSERT_FALSE(setup->GetId().IsNull());
		ASSERT_FALSE(setup->GetAssetFolderId().IsNull());
		job = std::static_pointer_cast<Cloud::Model::CloudJob>(cache.LookUp(cloudJobId));
		ASSERT_NE(job, nullptr);
		job->AddSetup(setup->GetLocalId());
		ASSERT_TRUE(job->Store());

		scan = CreateScan(setup->GetLocalId(), false);
		scan->SetOwner(GetOwnerIdentifier());
		scan->SetModificationTime(GetTimestamp());
		scan->SetRemoteId(GetOwnerIdentifier(), Base::Uuid::Random());
		scan->SetParentSetupId(setup->GetLocalId());
		setup->AddScan(scan->GetLocalId());
		//scan->SetScanDataAssetId(scanAssetId);
		ASSERT_TRUE(scan->Store());
		ASSERT_FALSE(scan->GetScanDataAssetId().IsNull());
		scanAssetId = scan->GetScanDataAssetId();
		cache.Store(scan);
		cache.Store(setup);
	}

	auto dataDir = testDir / "UploadQueue";
	std::filesystem::create_directories(dataDir);

	UploadTestFile(setup->GetAssetFolderId(), scan, Sync::ScanPointCloudType::LWPO, AddOrUpdatePointCloudLwpo(scan, dataDir));
	
	{
		auto hspcFile = dataDir / kHspcFileName;
		auto checksum = CreatePointCloudFile(hspcFile);
		Cloud::Model::CloudScan::PointCloud hspc = {
			.m_containerType = Cloud::Model::CloudScan::PointCloudContainerType::HSPC,
			.m_files = { {
				.m_size = std::filesystem::file_size(hspcFile),
				.m_referencedAsset = Base::Uuid::Null(),
				.m_localFileReference = hspcFile,
				.m_checksum = checksum } }
		};
		scan->AddOrUpdatePointCloud(hspc);
		UploadTestFile(setup->GetAssetFolderId(), scan, Sync::ScanPointCloudType::HSPC, { hspcFile });
	}

	ASSERT_FALSE(scanAssetId.IsNull());

	std::this_thread::sleep_for(std::chrono::seconds(1));

	//scan->SetScanDataAssetId(scanAssetId);
	//ASSERT_TRUE(scan->Store());

	sm.NotifyDataModified();
	WaitForStatus(Sync::SyncState::InProgress);
	WaitForStatus(Sync::SyncState::Completed);
	sm.WaitForQueues();
	sm.DeInit();
	WaitForStatus(Sync::SyncState::NotStarted);

	OpenProject();

	settings->SetSyncHspc(true);
	settings->SetSyncLwpo(false);
	sm.Init(settings);
	WaitForStatus(Sync::SyncState::InProgress);
	WaitForStatus(Sync::SyncState::Completed);
	sm.WaitForQueues();
	sm.DeInit();
	WaitForStatus(Sync::SyncState::NotStarted);

	auto loadedJob = std::static_pointer_cast<Cloud::Model::CloudJob>(cache.LookUp(cloudJobId));
	ASSERT_NE(loadedJob, nullptr);
	ASSERT_EQ(loadedJob->GetSetupIds().size(), 1);

	auto loadedSetup = cache.LookUp(loadedJob->GetSetupIds()[0]);
	ASSERT_NE(loadedSetup, nullptr);
	EXPECT_EQ(setup->GetName(), loadedSetup->GetName());
	EXPECT_FALSE(loadedSetup->GetId().IsNull());
	const auto &scanIds = std::static_pointer_cast<Cloud::Model::CloudSetup>(loadedSetup)->GetScanIds();
	ASSERT_FALSE(scanIds.empty());

	auto loadedScan = std::static_pointer_cast<Cloud::Model::CloudScan>(cache.LookUp(scanIds[0]));
	ASSERT_NE(loadedScan, nullptr);
	EXPECT_EQ(loadedScan->GetParentSetupId(), loadedSetup->GetLocalId());
	EXPECT_FALSE(loadedScan->GetScanDataAssetId().IsNull());

	{
		ASSERT_NO_THROW(loadedScan->GetLwpo());
		const auto &loadedPointCloud = loadedScan->GetLwpo();
		ASSERT_EQ(loadedPointCloud.m_files.size(), 4);
		EXPECT_FALSE(loadedPointCloud.m_isSynchronized);
		EXPECT_TRUE(loadedPointCloud.m_isFinalized);
	}
	{
		ASSERT_NO_THROW(loadedScan->GetHspc());
		const auto &loadedPointCloud = loadedScan->GetHspc();
		ASSERT_EQ(loadedPointCloud.m_files.size(), 1);
		EXPECT_TRUE(loadedPointCloud.m_isSynchronized);
		EXPECT_TRUE(loadedPointCloud.m_isFinalized);
	}
}

TEST_F(SynchronizationFrameworkTest, TestPointCloudReuploadedAfterFinalizedFlagRemoved)
{
	auto settings = Sync::SyncSettings::Create();
	auto &framework = SynchronizationFramework::GetInstance();
	auto &sm = framework.GetSyncManager();
	auto &cache = framework.GetCacheManager();

	// ================================================================
	// PHASE 1: Upload point cloud (LWPO + HSPC) and finalize
	// ================================================================
	auto setup = CreateSetup("Setup 001");
	auto scan = CreateScan(setup->GetLocalId(), false);
	auto dataDir = testDir / setup->GetOwnedRemoteId().ToString();
	std::filesystem::create_directories(dataDir);

	const auto setupRemoteId = setup->GetOwnedRemoteId();

	std::unordered_map<std::string, std::string> originalLwpoChecksums;
	std::string originalHspcChecksum;

	AddOrUpdatePointCloudLwpo(scan, dataDir, originalLwpoChecksums, 1024);
	{
		auto hspcFile = dataDir / kHspcFileName;
		originalHspcChecksum = CreatePointCloudFile(hspcFile, 1024, 'X');
		Cloud::Model::CloudScan::PointCloud hspc = {
			.m_containerType = Cloud::Model::CloudScan::PointCloudContainerType::HSPC,
			.m_files = { {
				.m_size = std::filesystem::file_size(hspcFile),
				.m_referencedAsset = Base::Uuid::Null(),
				.m_localFileReference = hspcFile,
				.m_checksum = checksum } }
		};
		scan->AddOrUpdatePointCloud(hspc);
	}

	auto job = std::static_pointer_cast<Cloud::Model::CloudJob>(cache.LookUp(cloudJobId));
	ASSERT_NE(job, nullptr);
	job->AddSetup(setup->GetLocalId());
	job->SetModificationTime(GetTimestamp());
	setup->AddScan(scan->GetLocalId());
	{
		::Test::Helpers::CacheLocker locker(true);
		sm.UpdateObject(job);
		sm.UpdateObject(setup);
		sm.UpdateObject(scan);
	}

	settings->SetSyncHspc(true);
	sm.Init(settings);
	WaitForStatus(Sync::SyncState::InProgress);
	WaitForStatus(Sync::SyncState::Completed);
	sm.WaitForQueues();

	// Verify Phase 1: finalized and synchronized
	setup = std::dynamic_pointer_cast<Cloud::Model::CloudSetup>(cache.LookUpByRemoteId(setupRemoteId));
	ASSERT_NE(setup, nullptr);
	{
		const auto &scanIds = setup->GetScanIds();
		ASSERT_FALSE(scanIds.empty());
		auto cachedScan = std::static_pointer_cast<Cloud::Model::CloudScan>(cache.LookUp(scanIds[0]));
		ASSERT_NE(cachedScan, nullptr);

		EXPECT_TRUE(cachedScan->GetLwpo().m_isFinalized);
		EXPECT_TRUE(cachedScan->GetLwpo().m_isSynchronized);
		EXPECT_TRUE(cachedScan->GetHspc().m_isFinalized);
		EXPECT_TRUE(cachedScan->GetHspc().m_isSynchronized);
	}

	std::cout << "PHASE 1 completed: initial upload finalized" << std::endl;

	// ================================================================
	// PHASE 2: Remove finalized flag, update files, and re-sync
	// ================================================================
	{
		const auto &scanIds = setup->GetScanIds();
		ASSERT_FALSE(scanIds.empty());
		scan = std::static_pointer_cast<Cloud::Model::CloudScan>(cache.LookUp(scanIds[0]));
		ASSERT_NE(scan, nullptr);
	}

	std::unordered_map<std::string, std::string> updatedLwpoChecksums;
	std::string updatedHspcChecksum;

	AddOrUpdatePointCloudLwpo(scan, dataDir, updatedLwpoChecksums, 2048);
	{
		auto hspcFile = dataDir / kHspcFileName;
		updatedHspcChecksum = CreatePointCloudFile(hspcFile, 2048, 'Y');
		Cloud::Model::CloudScan::PointCloud hspc = {
			.m_containerType = Cloud::Model::CloudScan::PointCloudContainerType::HSPC,
			.m_files = { {
				.m_size = std::filesystem::file_size(hspcFile),
				.m_referencedAsset = Base::Uuid::Null(),
				.m_localFileReference = hspcFile,
				.m_checksum = updatedHspcChecksum } }
		};
		scan->AddOrUpdatePointCloud(hspc);
	}

	scan->SetModificationTime(GetTimestamp());
	{
		::Test::Helpers::CacheLocker locker(true);
		ASSERT_TRUE(scan->Store());
		sm.UpdateObject(scan);
	}

	sm.NotifyDataModified();
	WaitForStatus(Sync::SyncState::InProgress);
	WaitForStatus(Sync::SyncState::Completed);
	sm.WaitForQueues();
	sm.DeInit();
	WaitForStatus(Sync::SyncState::NotStarted);

	std::cout << "PHASE 2 completed: unfinalized upload triggered" << std::endl;

	// ================================================================
	// PHASE 3: Re-download from cloud and verify updated data
	// ================================================================
	OpenProject();

	settings->SetSyncHspc(true);
	sm.Init(settings);
	WaitForStatus(Sync::SyncState::InProgress);
	WaitForStatus(Sync::SyncState::Completed);
	sm.WaitForQueues();
	sm.DeInit();
	WaitForStatus(Sync::SyncState::NotStarted);

	// Cloud data should now match the UPDATED (Phase 2) content
	setup = std::dynamic_pointer_cast<Cloud::Model::CloudSetup>(cache.LookUpByRemoteId(setupRemoteId));
	ASSERT_NE(setup, nullptr);
	{
		const auto &scanIds = setup->GetScanIds();
		ASSERT_FALSE(scanIds.empty());
		auto loadedScan = std::static_pointer_cast<Cloud::Model::CloudScan>(cache.LookUp(scanIds[0]));
		ASSERT_NE(loadedScan, nullptr);

		// LWPO should have updated checksums
		const auto &downloadedLwpo = loadedScan->GetLwpo();
		ASSERT_EQ(downloadedLwpo.m_files.size(), 4);
		for (const auto &file : downloadedLwpo.m_files)
		{
			const auto filename = file.m_localFileReference.filename().string();
			auto checksumIt = updatedLwpoChecksums.find(filename);
			ASSERT_NE(checksumIt, updatedLwpoChecksums.end())
				<< "Unexpected downloaded LWPO file: " << filename;
			EXPECT_EQ(file.m_checksum, checksumIt->second)
				<< "Downloaded LWPO file " << filename << " checksum should match updated version";
		}

		// HSPC should have updated checksum
		const auto &downloadedHspc = loadedScan->GetHspc();
		ASSERT_EQ(downloadedHspc.m_files.size(), 1);
		EXPECT_EQ(downloadedHspc.m_files[0].m_checksum, updatedHspcChecksum)
			<< "Downloaded HSPC checksum should match updated version";
	}

	std::cout << "Test completed: unfinalized point cloud was re-uploaded successfully" << std::endl;
}

TEST_F(SynchronizationFrameworkTest, TestAddVisibleArtifactsToSceneLeaf)
{
	using FileRepresentation = Hexagon::Orion::Cloud::Model::FileRepresentation;

	auto settings = Sync::SyncSettings::Create();
	auto &framework = SynchronizationFramework::GetInstance();
	auto &sm = framework.GetSyncManager();
	auto &cache = framework.GetCacheManager();

	auto job = std::static_pointer_cast<Cloud::Model::CloudJob>(cache.LookUp(cloudJobId));
	ASSERT_NE(job, nullptr);

	const auto pointCloudFile = std::invoke([&] () -> FileRepresentation {
		const auto p = std::filesystem::path(); // ("/path/to/tree.hspc.pack");
		if (std::filesystem::exists(p))
		{
			return { .m_size = std::filesystem::file_size(p), .m_referencedAsset = Base::Uuid::Null(), .m_localFileReference = p, .m_checksum = Helpers::Encoding::Md5Checksum(p) };
		}
		else // Mock point cloud file
		{
			auto hspcFile = testDir / kHspcFileName;
			auto checksum = CreatePointCloudFile(hspcFile);
			return { .m_size = std::filesystem::file_size(hspcFile), .m_referencedAsset = Base::Uuid::Null(), .m_localFileReference = hspcFile, .m_checksum = checksum };
		}
	});

	auto setupHspc = CreateSetup("Setup HSPC");
	auto scanHspc = CreateScan(setupHspc->GetLocalId(), false);
	scanHspc->SetName("Scan HSPC");
	Cloud::Model::CloudScan::PointCloud hspc = {
		.m_containerType = Cloud::Model::CloudScan::PointCloudContainerType::HSPC,
		.m_files = { pointCloudFile }
	};
	scanHspc->AddOrUpdatePointCloud(hspc);

	job->AddSetup(setupHspc->GetLocalId());
	setupHspc->AddScan(scanHspc->GetLocalId());
	{
		::Test::Helpers::CacheLocker locker(true);
		sm.UpdateObject(job);
		sm.UpdateObject(setupHspc);
		sm.UpdateObject(scanHspc);
	}

	settings->SetSyncLwpo(false);
	settings->SetSyncHspc(true);
	sm.Init(settings);
	WaitForStatus(Sync::SyncState::InProgress);
	WaitForStatus(Sync::SyncState::Completed);
	sm.WaitForQueues();
	sm.DeInit();
	WaitForStatus(Sync::SyncState::NotStarted);

	auto loadedSetup = std::dynamic_pointer_cast<Cloud::Model::CloudSetup>(cache.LookUpByRemoteId(setupHspc->GetOwnedRemoteId()));
	ASSERT_NE(loadedSetup, nullptr);

	const auto &scanIds = loadedSetup->GetScanIds();
	ASSERT_FALSE(scanIds.empty());

	auto cachedScan = cache.LookUp(scanIds[0]);
	auto loadedScan = Cloud::Model::CloudScan::Load(cachedScan->GetId());
	ASSERT_NE(loadedScan, nullptr);
	EXPECT_TRUE(loadedScan->IsVisible());
}

TEST_F(SynchronizationFrameworkTest, TestDeleteSetupFromCloudAndSyncIt)
{
	auto settings = Sync::SyncSettings::Create();
	auto &framework = SynchronizationFramework::GetInstance();
	auto &sm = framework.GetSyncManager();
	auto &cache = framework.GetCacheManager();

	const auto removeSetupFromCloud=
		[&](const Base::Uuid &localSetupId)
	{
		auto job = std::static_pointer_cast<Cloud::Model::CloudJob>(cache.LookUp(cloudJobId));
		auto setup = std::dynamic_pointer_cast<Cloud::Model::CloudSetup>(cache.LookUp(localSetupId));
		ASSERT_TRUE(job && setup);

		// Dont notify cache about changes, only cloud
		ASSERT_TRUE(setup->Remove());
		ASSERT_TRUE(job->Store());
	};

	auto job = std::static_pointer_cast<Cloud::Model::CloudJob>(cache.LookUp(cloudJobId));
	ASSERT_NE(job, nullptr);

	auto setupToRemoveFirst = CreateSetup("setupToRemoveFirst");
	auto scan1 = CreateScan(setupToRemoveFirst->GetLocalId());
	scan1->SetName("ScanThatShoudBeAutomaticalyRemoved");

	auto setupToRemoveSecond = CreateSetup("setupToRemoveSecond");
	auto scan2 = CreateScan(setupToRemoveSecond->GetLocalId());
	scan2->SetName("ScanThatShoudBeAutomaticalyRemoved");

	setupToRemoveFirst->AddScan(scan1->GetLocalId());
	setupToRemoveSecond->AddScan(scan2->GetLocalId());
	job->AddSetup(setupToRemoveFirst->GetLocalId());
	job->AddSetup(setupToRemoveSecond->GetLocalId());
	job->SetModificationTime(GetTimestamp());

	{
		::Test::Helpers::CacheLocker locker(true);
		sm.UpdateObject(job);
		sm.UpdateObject(setupToRemoveFirst);
		sm.UpdateObject(scan1);
		sm.UpdateObject(setupToRemoveSecond);
		sm.UpdateObject(scan2);
	}

	sm.Init(settings);
	WaitForStatus(Sync::SyncState::InProgress);
	WaitForStatus(Sync::SyncState::Completed);
	sm.WaitForQueues();
	sm.DeInit();
	WaitForStatus(Sync::SyncState::NotStarted);

	removeSetupFromCloud(setupToRemoveFirst->GetLocalId());

	sm.Init(settings);
	sm.NotifyDataModified();
	WaitForStatus(Sync::SyncState::InProgress);
	WaitForStatus(Sync::SyncState::Completed);
	sm.WaitForQueues();
	sm.DeInit();
	WaitForStatus(Sync::SyncState::NotStarted);

	{
		const auto loadedSetupAfterDelete = cache.LookUp(setupToRemoveFirst->GetLocalId());
		EXPECT_FALSE(loadedSetupAfterDelete);

		const auto removedSetupLocalId = cache.GetLocalIdByRemoteId(setupToRemoveFirst->GetOwnedRemoteId());
		ASSERT_EQ(removedSetupLocalId, Base::Uuid::Null());

		const auto loadedJob = std::dynamic_pointer_cast<Cloud::Model::CloudJob>(cache.LookUp(job->GetLocalId()));
		ASSERT_TRUE(loadedJob);

		const auto &setupIds = loadedJob->GetSetupIds();
		EXPECT_EQ(setupIds.size(), 1);
		EXPECT_TRUE(std::find(setupIds.begin(), setupIds.end(), setupToRemoveFirst->GetLocalId()) == setupIds.end());
	}

	removeSetupFromCloud(setupToRemoveSecond->GetLocalId());

	sm.Init(settings);
	sm.NotifyDataModified();
	WaitForStatus(Sync::SyncState::InProgress);
	WaitForStatus(Sync::SyncState::Completed);
	sm.WaitForQueues();
	sm.DeInit();
	WaitForStatus(Sync::SyncState::NotStarted);

	{
		const auto loadedSetupAfterDelete = cache.LookUp(setupToRemoveSecond->GetLocalId());
		EXPECT_FALSE(loadedSetupAfterDelete);

		const auto removedSetupLocalId = cache.GetLocalIdByRemoteId(setupToRemoveSecond->GetOwnedRemoteId());
		ASSERT_EQ(removedSetupLocalId, Base::Uuid::Null());

		const auto loadedJob = std::dynamic_pointer_cast<Cloud::Model::CloudJob>(cache.LookUp(job->GetLocalId()));
		ASSERT_TRUE(loadedJob);

		const auto &setupIds = loadedJob->GetSetupIds();
		EXPECT_EQ(setupIds.size(), 0);
		EXPECT_TRUE(std::find(setupIds.begin(), setupIds.end(), setupToRemoveFirst->GetLocalId()) == setupIds.end());
		EXPECT_TRUE(std::find(setupIds.begin(), setupIds.end(), setupToRemoveSecond->GetLocalId()) == setupIds.end());
	}
}

TEST_F(SynchronizationFrameworkTest, TestDeleteScanFromCloudAndSyncIt)
{
	auto settings = Sync::SyncSettings::Create();
	auto &framework = SynchronizationFramework::GetInstance();
	auto &sm = framework.GetSyncManager();
	auto &cache = framework.GetCacheManager();
	auto &graphQLManager = framework.GetGraphQLManager();

	const auto removeScanFromCloud =
		[&](const Base::Uuid &localSetupId, const Base::Uuid &localScanId)
	{
		auto job = std::static_pointer_cast<Cloud::Model::CloudJob>(cache.LookUp(cloudJobId));
		auto setup = std::dynamic_pointer_cast<Cloud::Model::CloudSetup>(cache.LookUp(localSetupId));
		auto scan = std::dynamic_pointer_cast<Cloud::Model::CloudScan>(cache.LookUp(localScanId));
		ASSERT_TRUE(job && setup && scan);

		// Dont notify cache about changes, only cloud
		ASSERT_TRUE(scan->Remove());
		ASSERT_TRUE(setup->Store());
	};

	auto job = std::static_pointer_cast<Cloud::Model::CloudJob>(cache.LookUp(cloudJobId));
	ASSERT_NE(job, nullptr);

	auto setup = CreateSetup("SetupForScanDelete");
	auto scanToRemoveFirst = CreateScan(setup->GetLocalId());
	scanToRemoveFirst->SetName("ScanToDeleteFirst");
	scanToRemoveFirst->SetRemoteId(setup->GetOwner(), Base::Uuid::Random());
	auto scanToRemoveSecond = CreateScan(setup->GetLocalId());
	scanToRemoveSecond->SetName("ScanToDeleteSecond");
	scanToRemoveSecond->SetRemoteId(setup->GetOwner(), Base::Uuid::Random());

	setup->AddScan(scanToRemoveFirst->GetLocalId());
	setup->AddScan(scanToRemoveSecond->GetLocalId());
	job->AddSetup(setup->GetLocalId());
	job->SetModificationTime(GetTimestamp());

	{
		::Test::Helpers::CacheLocker locker(true);
		sm.UpdateObject(job);
		sm.UpdateObject(setup);
		sm.UpdateObject(scanToRemoveFirst);
		sm.UpdateObject(scanToRemoveSecond);
	}

	sm.Init(settings);
	WaitForStatus(Sync::SyncState::InProgress);
	WaitForStatus(Sync::SyncState::Completed);
	sm.WaitForQueues();
	sm.DeInit();
	WaitForStatus(Sync::SyncState::NotStarted);

	removeScanFromCloud(setup->GetLocalId(), scanToRemoveFirst->GetLocalId());

	sm.Init(settings);
	sm.NotifyDataModified();
	WaitForStatus(Sync::SyncState::InProgress);
	WaitForStatus(Sync::SyncState::Completed);
	sm.WaitForQueues();
	sm.DeInit();
	WaitForStatus(Sync::SyncState::NotStarted);

	// Check remove of first scan
	{
		const auto loadedScanAfterDelete = cache.LookUp(scanToRemoveFirst->GetLocalId());
		EXPECT_FALSE(loadedScanAfterDelete);

		const auto removedScanLocalId = cache.GetLocalIdByRemoteId(scanToRemoveFirst->GetOwnedRemoteId());
		ASSERT_EQ(removedScanLocalId, Base::Uuid::Null());

		const auto loadedSetup = std::dynamic_pointer_cast<Cloud::Model::CloudSetup>(cache.LookUp(setup->GetLocalId()));
		ASSERT_TRUE(loadedSetup);

		const auto &scanIds = loadedSetup->GetScanIds();
		EXPECT_EQ(scanIds.size(), 1);
		EXPECT_TRUE(std::find(scanIds.begin(), scanIds.end(), scanToRemoveFirst->GetLocalId()) == scanIds.end());
	}
	// Check that the second scan still exists after deleting the first scan
	{
		const auto loadedScanAfterFirstDelete = cache.LookUp(scanToRemoveSecond->GetLocalId());
		EXPECT_TRUE(loadedScanAfterFirstDelete);

		const auto remainingScanLocalId = cache.GetLocalIdByRemoteId(scanToRemoveSecond->GetOwnedRemoteId());
		EXPECT_EQ(remainingScanLocalId, scanToRemoveSecond->GetLocalId());

		const auto loadedSetup = std::dynamic_pointer_cast<Cloud::Model::CloudSetup>(cache.LookUp(setup->GetLocalId()));
		ASSERT_TRUE(loadedSetup);

		const auto &scanIds = loadedSetup->GetScanIds();
		EXPECT_EQ(scanIds.size(), 1);
		EXPECT_TRUE(std::find(scanIds.begin(), scanIds.end(), scanToRemoveSecond->GetLocalId()) != scanIds.end());
	}

	removeScanFromCloud(setup->GetLocalId(), scanToRemoveSecond->GetLocalId());

	sm.Init(settings);
	sm.NotifyDataModified();
	WaitForStatus(Sync::SyncState::InProgress);
	WaitForStatus(Sync::SyncState::Completed);
	sm.WaitForQueues();
	sm.DeInit();
	WaitForStatus(Sync::SyncState::NotStarted);

	{
		const auto loadedScanAfterDelete = cache.LookUp(scanToRemoveSecond->GetLocalId());
		EXPECT_FALSE(loadedScanAfterDelete);

		const auto removedScanLocalId = cache.GetLocalIdByRemoteId(scanToRemoveSecond->GetOwnedRemoteId());
		ASSERT_EQ(removedScanLocalId, Base::Uuid::Null());

		const auto loadedSetup = std::dynamic_pointer_cast<Cloud::Model::CloudSetup>(cache.LookUp(setup->GetLocalId()));
		ASSERT_FALSE(loadedSetup);
	}
}

TEST_F(SynchronizationFrameworkTest, TestDeleteBundleFromCloudAndSyncIt)
{
	auto settings = Sync::SyncSettings::Create();
	auto &framework = SynchronizationFramework::GetInstance();
	auto &sm = framework.GetSyncManager();
	auto &cache = framework.GetCacheManager();

	const auto removeBundleFromCloud =
		[&](const Base::Uuid &localBundleId)
	{
		auto job = std::static_pointer_cast<Cloud::Model::CloudJob>(cache.LookUp(cloudJobId));
		auto bundle = std::dynamic_pointer_cast<Cloud::Model::CloudBundle>(cache.LookUp(localBundleId));
		ASSERT_TRUE(job && bundle);

		// Dont notify cache about changes, only cloud
		ASSERT_TRUE(bundle->Remove());
		ASSERT_TRUE(job->Store());
	};

	auto job = std::static_pointer_cast<Cloud::Model::CloudJob>(cache.LookUp(cloudJobId));
	ASSERT_NE(job, nullptr);

	// Create first bundle with 2 setups and scans
	auto bundle1 = CreateBundle("Bundle1");
	auto setup1Bundle1 = CreateSetup("Setup1Bundle1");
	auto setup2Bundle1 = CreateSetup("Setup2Bundle1");
	auto scan1ForSetup1Bundle1 = CreateScan(setup1Bundle1->GetLocalId());
	scan1ForSetup1Bundle1->SetName("Scan1ForSetup1Bundle1");
	auto scan1ForSetup2Bundle1 = CreateScan(setup2Bundle1->GetLocalId());
	scan1ForSetup2Bundle1->SetName("Scan1ForSetup2Bundle1");
	setup1Bundle1->AddScan(scan1ForSetup1Bundle1->GetLocalId());
	setup2Bundle1->AddScan(scan1ForSetup2Bundle1->GetLocalId());
	bundle1->AddSetup(setup1Bundle1->GetLocalId());
	bundle1->AddSetup(setup2Bundle1->GetLocalId());
	auto linkBundle1 = CreateLink(setup1Bundle1->GetOwnedRemoteId(), setup2Bundle1->GetOwnedRemoteId());
	bundle1->AddLink(linkBundle1);

	// Create second bundle with 2 setups and scans
	auto bundle2 = CreateBundle("Bundle2");
	auto setup1Bundle2 = CreateSetup("Setup1Bundle2");
	auto setup2Bundle2 = CreateSetup("Setup2Bundle2");
	auto scan1ForSetup1Bundle2 = CreateScan(setup1Bundle2->GetLocalId());
	scan1ForSetup1Bundle2->SetName("Scan1ForSetup1Bundle2");
	auto scan1ForSetup2Bundle2 = CreateScan(setup2Bundle2->GetLocalId());
	scan1ForSetup2Bundle2->SetName("Scan1ForSetup2Bundle2");
	setup1Bundle2->AddScan(scan1ForSetup1Bundle2->GetLocalId());
	setup2Bundle2->AddScan(scan1ForSetup2Bundle2->GetLocalId());
	bundle2->AddSetup(setup1Bundle2->GetLocalId());
	bundle2->AddSetup(setup2Bundle2->GetLocalId());
	auto linkBundle2 = CreateLink(setup1Bundle2->GetOwnedRemoteId(), setup2Bundle2->GetOwnedRemoteId());
	bundle2->AddLink(linkBundle2);

	job->AddBundle(bundle1->GetLocalId());
	job->AddBundle(bundle2->GetLocalId());
	job->SetModificationTime(GetTimestamp());

	{
		::Test::Helpers::CacheLocker locker(true);
		sm.UpdateObject(job);
		sm.UpdateObject(bundle1);
		sm.UpdateObject(setup1Bundle1);
		sm.UpdateObject(setup2Bundle1);
		sm.UpdateObject(scan1ForSetup1Bundle1);
		sm.UpdateObject(scan1ForSetup2Bundle1);
		sm.UpdateObject(bundle2);
		sm.UpdateObject(setup1Bundle2);
		sm.UpdateObject(setup2Bundle2);
		sm.UpdateObject(scan1ForSetup1Bundle2);
		sm.UpdateObject(scan1ForSetup2Bundle2);
	}

	sm.Init(settings);
	WaitForStatus(Sync::SyncState::InProgress);
	WaitForStatus(Sync::SyncState::Completed);
	sm.WaitForQueues();
	sm.DeInit();
	WaitForStatus(Sync::SyncState::NotStarted);

	removeBundleFromCloud(bundle1->GetLocalId());

	sm.Init(settings);
	sm.NotifyDataModified();
	WaitForStatus(Sync::SyncState::InProgress);
	WaitForStatus(Sync::SyncState::Completed);
	sm.WaitForQueues();
	sm.DeInit();
	WaitForStatus(Sync::SyncState::NotStarted);

	// Check that bundle1 and its setups are removed, but bundle2 and its setups are NOT removed
	{
		const auto loadedBundle1AfterDelete = cache.LookUp(bundle1->GetLocalId());
		EXPECT_FALSE(loadedBundle1AfterDelete);

		const auto removedBundle1LocalId = cache.GetLocalIdByRemoteId(bundle1->GetOwnedRemoteId());
		ASSERT_EQ(removedBundle1LocalId, Base::Uuid::Null());

		const auto loadedSetup1Bundle1 = cache.LookUp(setup1Bundle1->GetLocalId());
		EXPECT_FALSE(loadedSetup1Bundle1);
		const auto loadedSetup2Bundle1 = cache.LookUp(setup2Bundle1->GetLocalId());
		EXPECT_FALSE(loadedSetup2Bundle1);

		const auto loadedScan1Setup1Bundle1 = cache.LookUp(scan1ForSetup1Bundle1->GetLocalId());
		EXPECT_FALSE(loadedScan1Setup1Bundle1);
		const auto loadedScan1Setup2Bundle1 = cache.LookUp(scan1ForSetup2Bundle1->GetLocalId());
		EXPECT_FALSE(loadedScan1Setup2Bundle1);

		const auto loadedBundle2 = cache.LookUp(bundle2->GetLocalId());
		EXPECT_TRUE(loadedBundle2);

		const auto loadedSetup1Bundle2 = cache.LookUp(setup1Bundle2->GetLocalId());
		EXPECT_TRUE(loadedSetup1Bundle2);
		const auto loadedSetup2Bundle2 = cache.LookUp(setup2Bundle2->GetLocalId());
		EXPECT_TRUE(loadedSetup2Bundle2);

		const auto loadedScan1Setup1Bundle2 = cache.LookUp(scan1ForSetup1Bundle2->GetLocalId());
		EXPECT_TRUE(loadedScan1Setup1Bundle2);
		const auto loadedScan1Setup2Bundle2 = cache.LookUp(scan1ForSetup2Bundle2->GetLocalId());
		EXPECT_TRUE(loadedScan1Setup2Bundle2);

		const auto loadedJob = std::dynamic_pointer_cast<Cloud::Model::CloudJob>(cache.LookUp(job->GetLocalId()));
		ASSERT_TRUE(loadedJob);

		const auto &bundleIds = loadedJob->GetBundleIds();
		EXPECT_EQ(bundleIds.size(), 1);
		EXPECT_EQ(bundleIds[0], bundle2->GetLocalId());
	}

	removeBundleFromCloud(bundle2->GetLocalId());

	sm.Init(settings);
	sm.NotifyDataModified();
	WaitForStatus(Sync::SyncState::InProgress);
	WaitForStatus(Sync::SyncState::Completed);
	sm.WaitForQueues();
	sm.DeInit();
	WaitForStatus(Sync::SyncState::NotStarted);

	// Check that bundle2 and its setups are removed
	{
		const auto loadedBundle2AfterDelete = cache.LookUp(bundle2->GetLocalId());
		EXPECT_FALSE(loadedBundle2AfterDelete);

		const auto removedBundle2LocalId = cache.GetLocalIdByRemoteId(bundle2->GetOwnedRemoteId());
		ASSERT_EQ(removedBundle2LocalId, Base::Uuid::Null());

		const auto loadedSetup1Bundle2 = cache.LookUp(setup1Bundle2->GetLocalId());
		EXPECT_FALSE(loadedSetup1Bundle2);
		const auto loadedSetup2Bundle2 = cache.LookUp(setup2Bundle2->GetLocalId());
		EXPECT_FALSE(loadedSetup2Bundle2);

		const auto loadedScan1Setup1Bundle2 = cache.LookUp(scan1ForSetup1Bundle2->GetLocalId());
		EXPECT_FALSE(loadedScan1Setup1Bundle2);
		const auto loadedScan1Setup2Bundle2 = cache.LookUp(scan1ForSetup2Bundle2->GetLocalId());
		EXPECT_FALSE(loadedScan1Setup2Bundle2);

		const auto loadedJob = std::dynamic_pointer_cast<Cloud::Model::CloudJob>(cache.LookUp(job->GetLocalId()));
		ASSERT_TRUE(loadedJob);

		const auto &bundleIds = loadedJob->GetBundleIds();
		EXPECT_EQ(bundleIds.size(), 0);
	}
}

TEST_F(SynchronizationFrameworkTest, TestDeleteSetupUsingIsDeletedFlag)
{
	auto settings = Sync::SyncSettings::Create();
	auto &framework = SynchronizationFramework::GetInstance();
	auto &sm = framework.GetSyncManager();
	auto &cache = framework.GetCacheManager();

	auto job = std::static_pointer_cast<Cloud::Model::CloudJob>(cache.LookUp(cloudJobId));
	ASSERT_NE(job, nullptr);

	auto setupToDelete = CreateSetup("setupToDelete");
	auto scan = CreateScan(setupToDelete->GetLocalId());
	scan->SetName("ScanInSetupToDelete");

	setupToDelete->AddScan(scan->GetLocalId());
	job->AddSetup(setupToDelete->GetLocalId());
	job->SetModificationTime(GetTimestamp());

	{
		::Test::Helpers::CacheLocker locker(true);
		sm.UpdateObject(job);
		sm.UpdateObject(setupToDelete);
		sm.UpdateObject(scan);
	}

	sm.Init(settings);
	WaitForStatus(Sync::SyncState::InProgress);
	WaitForStatus(Sync::SyncState::Completed);
	sm.WaitForQueues();
	sm.DeInit();
	WaitForStatus(Sync::SyncState::NotStarted);

	// Verify setup was created
	{
		::Test::Helpers::CacheLocker locker(true);

		auto loadedSetup = cache.LookUp(setupToDelete->GetLocalId());
		ASSERT_TRUE(loadedSetup);
		EXPECT_FALSE(loadedSetup->IsDeleted());
		EXPECT_FALSE(loadedSetup->GetId().IsNull());

		loadedSetup->SetDeleted(true);
		sm.UpdateObject(loadedSetup);
	}

	sm.Init(settings);
	sm.NotifyDataModified();
	WaitForStatus(Sync::SyncState::InProgress);
	WaitForStatus(Sync::SyncState::Completed);
	sm.WaitForQueues();
	sm.DeInit();
	WaitForStatus(Sync::SyncState::NotStarted);

	{
		const auto loadedSetupAfterDelete = cache.LookUp(setupToDelete->GetLocalId());
		EXPECT_FALSE(loadedSetupAfterDelete);

		const auto removedSetupLocalId = cache.GetLocalIdByRemoteId(setupToDelete->GetOwnedRemoteId());
		EXPECT_EQ(removedSetupLocalId, Base::Uuid::Null());

		const auto loadedJob = std::dynamic_pointer_cast<Cloud::Model::CloudJob>(cache.LookUp(job->GetLocalId()));
		ASSERT_TRUE(loadedJob);

		const auto &setupIds = loadedJob->GetSetupIds();
		EXPECT_TRUE(std::find(setupIds.begin(), setupIds.end(), setupToDelete->GetLocalId()) == setupIds.end());

		// Verify scan was also removed
		const auto loadedScan = cache.LookUp(scan->GetLocalId());
		EXPECT_FALSE(loadedScan);
	}
}

TEST_F(SynchronizationFrameworkTest, TestDeleteScanUsingIsDeletedFlag)
{
	auto settings = Sync::SyncSettings::Create();
	auto &framework = SynchronizationFramework::GetInstance();
	auto &sm = framework.GetSyncManager();
	auto &cache = framework.GetCacheManager();

	auto job = std::static_pointer_cast<Cloud::Model::CloudJob>(cache.LookUp(cloudJobId));
	ASSERT_NE(job, nullptr);

	auto setup = CreateSetup("setupForScanDelete");
	auto scanToDeleteFirst = CreateScan(setup->GetLocalId());
	scanToDeleteFirst->SetName("scanToDeleteFirst");
	scanToDeleteFirst->SetRemoteId(setup->GetOwner(), Base::Uuid::Random());
	auto scanToDeleteSecond = CreateScan(setup->GetLocalId());
	scanToDeleteSecond->SetName("scanToDeleteSecond");
	scanToDeleteSecond->SetRemoteId(setup->GetOwner(), Base::Uuid::Random());

	setup->AddScan(scanToDeleteFirst->GetLocalId());
	scanToDeleteFirst->SetParentSetupId(setup->GetLocalId());
	setup->AddScan(scanToDeleteSecond->GetLocalId());
	scanToDeleteSecond->SetParentSetupId(setup->GetLocalId());
	job->AddSetup(setup->GetLocalId());
	setup->SetParentJobId(job->GetLocalId());
	job->SetModificationTime(GetTimestamp());

	{
		::Test::Helpers::CacheLocker locker(true);
		sm.UpdateObject(job);
		sm.UpdateObject(setup);
		sm.UpdateObject(scanToDeleteFirst);
		sm.UpdateObject(scanToDeleteSecond);
	}

	sm.Init(settings);
	WaitForStatus(Sync::SyncState::InProgress);
	WaitForStatus(Sync::SyncState::Completed);
	sm.WaitForQueues();
	sm.DeInit();
	WaitForStatus(Sync::SyncState::NotStarted);

	// Verify scans were created and mark first scan for deletion
	{
		::Test::Helpers::CacheLocker locker(true);

		auto loadedScanFirst = cache.LookUp(scanToDeleteFirst->GetLocalId());
		ASSERT_TRUE(loadedScanFirst);
		EXPECT_FALSE(loadedScanFirst->IsDeleted());
		EXPECT_FALSE(loadedScanFirst->GetId().IsNull());

		auto loadedScanSecond = cache.LookUp(scanToDeleteSecond->GetLocalId());
		ASSERT_TRUE(loadedScanSecond);
		EXPECT_FALSE(loadedScanSecond->IsDeleted());
		EXPECT_FALSE(loadedScanSecond->GetId().IsNull());

		loadedScanFirst->SetDeleted(true);
		sm.UpdateObject(loadedScanFirst);
	}

	// Delete first scan
	sm.Init(settings);
	sm.NotifyDataModified();
	WaitForStatus(Sync::SyncState::InProgress);
	WaitForStatus(Sync::SyncState::Completed);
	sm.WaitForQueues();
	sm.DeInit();
	WaitForStatus(Sync::SyncState::NotStarted);

	// Verify first scan deleted, second scan and setup remain
	{
		const auto loadedScanAfterDelete = cache.LookUp(scanToDeleteFirst->GetLocalId());
		EXPECT_FALSE(loadedScanAfterDelete);

		const auto removedScanLocalId = cache.GetLocalIdByRemoteId(scanToDeleteFirst->GetOwnedRemoteId());
		EXPECT_EQ(removedScanLocalId, Base::Uuid::Null());

		const auto loadedScanSecond = cache.LookUp(scanToDeleteSecond->GetLocalId());
		ASSERT_TRUE(loadedScanSecond);
		EXPECT_FALSE(loadedScanSecond->GetId().IsNull());

		const auto loadedSetup = std::dynamic_pointer_cast<Cloud::Model::CloudSetup>(cache.LookUp(setup->GetLocalId()));
		ASSERT_TRUE(loadedSetup);
		EXPECT_FALSE(loadedSetup->GetId().IsNull());

		const auto &scanIds = loadedSetup->GetScanIds();
		EXPECT_EQ(scanIds.size(), 1);
		EXPECT_TRUE(std::find(scanIds.begin(), scanIds.end(), scanToDeleteFirst->GetLocalId()) == scanIds.end());
		EXPECT_TRUE(std::find(scanIds.begin(), scanIds.end(), scanToDeleteSecond->GetLocalId()) != scanIds.end());
	}

	// Mark second scan for deletion
	{
		::Test::Helpers::CacheLocker locker(true);

		auto loadedScanSecond = cache.LookUp(scanToDeleteSecond->GetLocalId());
		ASSERT_TRUE(loadedScanSecond);

		loadedScanSecond->SetDeleted(true);
		sm.UpdateObject(loadedScanSecond);
	}

	// Delete second scan
	sm.Init(settings);
	sm.NotifyDataModified();
	WaitForStatus(Sync::SyncState::InProgress);
	WaitForStatus(Sync::SyncState::Completed);
	sm.WaitForQueues();
	sm.DeInit();
	WaitForStatus(Sync::SyncState::NotStarted);

	// Verify second scan deleted and setup also deleted
	{
		const auto loadedScanAfterDelete = cache.LookUp(scanToDeleteSecond->GetLocalId());
		EXPECT_FALSE(loadedScanAfterDelete);

		// FIXME
		// const auto removedScanLocalId = cache.GetLocalIdByRemoteId(scanToDeleteSecond->GetOwnedRemoteId());
		// EXPECT_EQ(removedScanLocalId, Base::Uuid::Null());
	}
}

TEST_F(SynchronizationFrameworkTest, TestDeleteBundleUsingIsDeletedFlag)
{
	auto settings = Sync::SyncSettings::Create();
	auto &framework = SynchronizationFramework::GetInstance();
	auto &sm = framework.GetSyncManager();
	auto &cache = framework.GetCacheManager();

	auto job = std::static_pointer_cast<Cloud::Model::CloudJob>(cache.LookUp(cloudJobId));
	ASSERT_NE(job, nullptr);

	// Create first bundle with 2 setups and 1 scan per setup
	auto bundle1 = CreateBundle("Bundle1");
	auto setup1Bundle1 = CreateSetup("Setup1Bundle1");
	auto setup2Bundle1 = CreateSetup("Setup2Bundle1");
	auto scan1Setup1Bundle1 = CreateScan(setup1Bundle1->GetLocalId());
	scan1Setup1Bundle1->SetName("Scan1Setup1Bundle1");
	auto scan1Setup2Bundle1 = CreateScan(setup2Bundle1->GetLocalId());
	scan1Setup2Bundle1->SetName("Scan1Setup2Bundle1");

	job->AddBundle(bundle1->GetLocalId());

	bundle1->AddSetup(setup1Bundle1->GetLocalId());
	setup1Bundle1->SetParentBundleId(bundle1->GetLocalId());
	bundle1->AddSetup(setup2Bundle1->GetLocalId());
	setup2Bundle1->SetParentBundleId(bundle1->GetLocalId());
	bundle1->AddLink(CreateLink(setup1Bundle1->GetOwnedRemoteId(), setup2Bundle1->GetOwnedRemoteId()));

	setup1Bundle1->AddScan(scan1Setup1Bundle1->GetLocalId());
	setup2Bundle1->AddScan(scan1Setup2Bundle1->GetLocalId());

	// Create second bundle with 2 setups and 1 scan per setup
	auto bundle2 = CreateBundle("Bundle2");
	auto setup1Bundle2 = CreateSetup("Setup1Bundle2");
	auto setup2Bundle2 = CreateSetup("Setup2Bundle2");
	auto scan1Setup1Bundle2 = CreateScan(setup1Bundle2->GetLocalId());
	scan1Setup1Bundle2->SetName("Scan1Setup1Bundle2");
	auto scan1Setup2Bundle2 = CreateScan(setup2Bundle2->GetLocalId());
	scan1Setup2Bundle2->SetName("Scan1Setup2Bundle2");

	job->AddBundle(bundle2->GetLocalId());

	bundle2->AddSetup(setup1Bundle2->GetLocalId());
	setup1Bundle2->SetParentBundleId(bundle2->GetLocalId());
	bundle2->AddSetup(setup2Bundle2->GetLocalId());
	setup2Bundle2->SetParentBundleId(bundle2->GetLocalId());
	bundle2->AddLink(CreateLink(setup1Bundle2->GetOwnedRemoteId(), setup2Bundle2->GetOwnedRemoteId()));

	setup1Bundle2->AddScan(scan1Setup1Bundle2->GetLocalId());
	setup2Bundle2->AddScan(scan1Setup2Bundle2->GetLocalId());

	job->SetModificationTime(GetTimestamp());

	{
		::Test::Helpers::CacheLocker locker(true);
		sm.UpdateObject(job);
		sm.UpdateObject(bundle1);
		sm.UpdateObject(setup1Bundle1);
		sm.UpdateObject(setup2Bundle1);
		sm.UpdateObject(scan1Setup1Bundle1);
		sm.UpdateObject(scan1Setup2Bundle1);
		sm.UpdateObject(bundle2);
		sm.UpdateObject(setup1Bundle2);
		sm.UpdateObject(setup2Bundle2);
		sm.UpdateObject(scan1Setup1Bundle2);
		sm.UpdateObject(scan1Setup2Bundle2);
	}

	sm.Init(settings);
	WaitForStatus(Sync::SyncState::InProgress);
	WaitForStatus(Sync::SyncState::Completed);
	sm.WaitForQueues();
	sm.DeInit();
	WaitForStatus(Sync::SyncState::NotStarted);

	// Verify bundles were created
	{
		::Test::Helpers::CacheLocker locker(true);

		auto loadedBundle1 = cache.LookUp(bundle1->GetLocalId());
		ASSERT_TRUE(loadedBundle1);
		EXPECT_FALSE(loadedBundle1->IsDeleted());
		EXPECT_FALSE(loadedBundle1->GetId().IsNull());

		auto loadedBundle2 = cache.LookUp(bundle2->GetLocalId());
		ASSERT_TRUE(loadedBundle2);
		EXPECT_FALSE(loadedBundle2->IsDeleted());
		EXPECT_FALSE(loadedBundle2->GetId().IsNull());

		loadedBundle1->SetDeleted(true);
		sm.UpdateObject(loadedBundle1);
	}

	// Delete first bundle
	sm.Init(settings);
	sm.NotifyDataModified();
	WaitForStatus(Sync::SyncState::InProgress);
	WaitForStatus(Sync::SyncState::Completed);
	sm.WaitForQueues();
	sm.DeInit();
	WaitForStatus(Sync::SyncState::NotStarted);

	// Verify bundle1 deleted with its setups and scans, bundle2 remains
	{
		const auto loadedBundle1AfterDelete = cache.LookUp(bundle1->GetLocalId());
		EXPECT_FALSE(loadedBundle1AfterDelete);

		const auto removedBundle1LocalId = cache.GetLocalIdByRemoteId(bundle1->GetOwnedRemoteId());
		EXPECT_EQ(removedBundle1LocalId, Base::Uuid::Null());

		const auto loadedSetup1Bundle1 = cache.LookUp(setup1Bundle1->GetLocalId());
		EXPECT_FALSE(loadedSetup1Bundle1);
		const auto loadedSetup2Bundle1 = cache.LookUp(setup2Bundle1->GetLocalId());
		EXPECT_FALSE(loadedSetup2Bundle1);

		const auto loadedScan1Setup1Bundle1 = cache.LookUp(scan1Setup1Bundle1->GetLocalId());
		EXPECT_FALSE(loadedScan1Setup1Bundle1);
		const auto loadedScan1Setup2Bundle1 = cache.LookUp(scan1Setup2Bundle1->GetLocalId());
		EXPECT_FALSE(loadedScan1Setup2Bundle1);

		// Verify bundle2 and its children still exist
		const auto loadedBundle2 = cache.LookUp(bundle2->GetLocalId());
		ASSERT_TRUE(loadedBundle2);
		EXPECT_FALSE(loadedBundle2->GetId().IsNull());

		const auto loadedSetup1Bundle2 = cache.LookUp(setup1Bundle2->GetLocalId());
		ASSERT_TRUE(loadedSetup1Bundle2);
		EXPECT_FALSE(loadedSetup1Bundle2->GetId().IsNull());

		const auto loadedSetup2Bundle2 = cache.LookUp(setup2Bundle2->GetLocalId());
		ASSERT_TRUE(loadedSetup2Bundle2);
		EXPECT_FALSE(loadedSetup2Bundle2->GetId().IsNull());

		const auto loadedScan1Setup1Bundle2 = cache.LookUp(scan1Setup1Bundle2->GetLocalId());
		ASSERT_TRUE(loadedScan1Setup1Bundle2);
		EXPECT_FALSE(loadedScan1Setup1Bundle2->GetId().IsNull());

		const auto loadedScan1Setup2Bundle2 = cache.LookUp(scan1Setup2Bundle2->GetLocalId());
		ASSERT_TRUE(loadedScan1Setup2Bundle2);
		EXPECT_FALSE(loadedScan1Setup2Bundle2->GetId().IsNull());

		const auto loadedJob = std::dynamic_pointer_cast<Cloud::Model::CloudJob>(cache.LookUp(job->GetLocalId()));
		ASSERT_TRUE(loadedJob);

		const auto &bundleIds = loadedJob->GetBundleIds();
		EXPECT_EQ(bundleIds.size(), 1);
		EXPECT_TRUE(std::find(bundleIds.begin(), bundleIds.end(), bundle1->GetLocalId()) == bundleIds.end());
		EXPECT_TRUE(std::find(bundleIds.begin(), bundleIds.end(), bundle2->GetLocalId()) != bundleIds.end());
	}

	// Mark second bundle for deletion
	{
		::Test::Helpers::CacheLocker locker(true);

		auto loadedBundle2 = cache.LookUp(bundle2->GetLocalId());
		ASSERT_TRUE(loadedBundle2);

		loadedBundle2->SetDeleted(true);
		sm.UpdateObject(loadedBundle2);
	}

	// Delete second bundle
	sm.Init(settings);
	sm.NotifyDataModified();
	WaitForStatus(Sync::SyncState::InProgress);
	WaitForStatus(Sync::SyncState::Completed);
	sm.WaitForQueues();
	sm.DeInit();
	WaitForStatus(Sync::SyncState::NotStarted);

	// Verify bundle2 deleted with its setups and scans
	{
		const auto loadedBundle2AfterDelete = cache.LookUp(bundle2->GetLocalId());
		EXPECT_FALSE(loadedBundle2AfterDelete);

		const auto removedBundle2LocalId = cache.GetLocalIdByRemoteId(bundle2->GetOwnedRemoteId());
		EXPECT_EQ(removedBundle2LocalId, Base::Uuid::Null());

		const auto loadedSetup1Bundle2 = cache.LookUp(setup1Bundle2->GetLocalId());
		EXPECT_FALSE(loadedSetup1Bundle2);
		const auto loadedSetup2Bundle2 = cache.LookUp(setup2Bundle2->GetLocalId());
		EXPECT_FALSE(loadedSetup2Bundle2);

		const auto loadedScan1Setup1Bundle2 = cache.LookUp(scan1Setup1Bundle2->GetLocalId());
		EXPECT_FALSE(loadedScan1Setup1Bundle2);
		const auto loadedScan1Setup2Bundle2 = cache.LookUp(scan1Setup2Bundle2->GetLocalId());
		EXPECT_FALSE(loadedScan1Setup2Bundle2);

		const auto loadedJob = std::dynamic_pointer_cast<Cloud::Model::CloudJob>(cache.LookUp(job->GetLocalId()));
		ASSERT_TRUE(loadedJob);

		const auto &bundleIds = loadedJob->GetBundleIds();
		EXPECT_EQ(bundleIds.size(), 0);
	}
}

TEST_F(SynchronizationFrameworkTest, TestBundleSplitWhenSetupsDeletedFromMiddle)
{
	auto &framework = SynchronizationFramework::GetInstance();
	auto &sm = framework.GetSyncManager();
	auto &cache = framework.GetCacheManager();
	auto settings = Sync::SyncSettings::Create();

	std::vector<Cloud::Model::CloudSetup::Ptr> setups;
	std::vector<Cloud::Model::CloudScan::Ptr> scans;
	auto job = std::static_pointer_cast<Cloud::Model::CloudJob>(cache.LookUp(cloudJobId));
	Cloud::Model::CloudBundle::Ptr bundle = CreateBundle("Bundle 001");

	// STEP 1: Create 7 setups with sequential links (1->2->3->4->5->6->7)
	{
		::Test::Helpers::CacheLocker locker(true);
		for (int i = 1; i <= 7; ++i)
		{
			std::string name = "Setup 00" + std::to_string(i);
			setups.emplace_back(CreateSetup(name));
			scans.emplace_back(CreateScan(setups.back()->GetLocalId()));
			setups.back()->AddScan(scans.back()->GetLocalId());
			bundle->AddSetup(setups.back()->GetLocalId());
			sm.UpdateObject(setups.back());
			sm.UpdateObject(scans.back());
		}

		// Create 6 links: 1->2, 2->3, 3->4, 4->5, 5->6, 6->7
		for (size_t i = 0; i < setups.size() - 1; ++i)
		{
			auto link = CreateLink(setups[i]->GetOwnedRemoteId(), setups[i + 1]->GetOwnedRemoteId());
			bundle->AddLink(link);
		}

		sm.UpdateObject(bundle);
		job->AddBundle(bundle->GetLocalId());
		sm.UpdateObject(job);
	}

	std::cout << "STEP 1: Synchronize initial bundle with 7 setups to cloud" << std::endl;
	sm.Init(settings);
	WaitForStatus(Sync::SyncState::InProgress);
	WaitForStatus(Sync::SyncState::Completed);
	sm.WaitForQueues();

	// Verify initial state
	{
		auto cachedBundle = std::dynamic_pointer_cast<Cloud::Model::CloudBundle>(cache.LookUpByRemoteId(bundle->GetOwnedRemoteId()));
		ASSERT_NE(cachedBundle, nullptr);
		EXPECT_EQ(cachedBundle->GetSetupIds().size(), 7);
		EXPECT_EQ(cachedBundle->GetLinks().size(), 6);
		bundle = cachedBundle;

		for (auto &setup : setups)
		{
			auto cachedSetup = std::dynamic_pointer_cast<Cloud::Model::CloudSetup>(cache.LookUpByRemoteId(setup->GetOwnedRemoteId()));
			setup = cachedSetup;
		}
	}

	// STEP 2: Remove 2 and 5 setups. 
	// In result we should have bundle(3->4), bundle(6->7) and setup1 attached to job
	{
		::Test::Helpers::CacheLocker locker(true);

		auto &setupToRemove1 = setups[1];
		auto &setupToRemove2 = setups[4];

		std::cout << "STEP 2: Removing setup at index 1: " << setupToRemove1->GetName() << std::endl;
		std::cout << "STEP 2: Removing setup at index 4: " << setupToRemove2->GetName() << std::endl;

		setupToRemove1->SetDeleted(true);
		setupToRemove2->SetDeleted(true);

		sm.UpdateObject(setupToRemove1);
		sm.UpdateObject(setupToRemove2);
	}

	sm.NotifyDataModified();
	WaitForStatus(Sync::SyncState::InProgress);
	WaitForStatus(Sync::SyncState::Completed);
	sm.WaitForQueues();

	// STEP 3: Verify bundle adjustment result
	std::cout << "STEP 3: Verifying bundle split results" << std::endl;
	{
		job = std::static_pointer_cast<Cloud::Model::CloudJob>(cache.LookUp(cloudJobId));
		ASSERT_NE(job, nullptr);

		const auto &jobBundleIds = job->GetBundleIds();

		auto jobSetupIdRange = job->GetSetupIds() | std::views::filter(
														[&](const auto &localId)
														{
															const auto obj = std::dynamic_pointer_cast<Cloud::Model::CloudSetup>(cache.LookUp(localId));
															if (!obj || !obj->GetParentBundleId().IsNull())
															{
																return false;
															}
															return true;
														}
													);
		const auto jobSetupIds = std::vector(jobSetupIdRange.begin(), jobSetupIdRange.end());

		EXPECT_EQ(jobBundleIds.size(), 2);
		EXPECT_EQ(jobSetupIds.size(), 1);

		// Verify Setup 001 is attached directly to job
		auto setup1 = std::dynamic_pointer_cast<Cloud::Model::CloudSetup>(cache.LookUpByRemoteId(setups[0]->GetOwnedRemoteId()));
		ASSERT_NE(setup1, nullptr);
		EXPECT_EQ(setup1->GetParentBundleId(), Base::Uuid::Null());
		EXPECT_TRUE(std::find(jobSetupIds.begin(), jobSetupIds.end(), setup1->GetLocalId()) != jobSetupIds.end());

		// Verify the two bundles
		std::vector<Cloud::Model::CloudBundle::Ptr> newBundles;
		for (const auto &bundleId : jobBundleIds)
		{
			auto bundlePtr = std::dynamic_pointer_cast<Cloud::Model::CloudBundle>(cache.LookUp(bundleId));
			ASSERT_NE(bundlePtr, nullptr);
			newBundles.push_back(bundlePtr);
		}

		// Sort bundles by their first setup to ensure consistent ordering
		std::sort(
			newBundles.begin(),
			newBundles.end(),
			[&cache](const Cloud::Model::CloudBundle::Ptr &a, const Cloud::Model::CloudBundle::Ptr &b)
			{
				auto setupIdA = a->GetSetupIds().front();
				auto setupIdB = b->GetSetupIds().front();
				auto setupA = cache.LookUp(setupIdA);
				auto setupB = cache.LookUp(setupIdB);
				return setupA->GetName() < setupB->GetName();
			}
		);

		// First bundle should contain setups 3 and 4 (indices 2, 3)
		{
			auto &bundle1 = newBundles[0];
			const auto &setupIds = bundle1->GetSetupIds();
			const auto &links = bundle1->GetLinks();

			EXPECT_EQ(setupIds.size(), 2);
			EXPECT_EQ(links.size(), 1);

			// Verify setups 3 and 4 are in this bundle
			auto setup3 = std::dynamic_pointer_cast<Cloud::Model::CloudSetup>(cache.LookUpByRemoteId(setups[2]->GetOwnedRemoteId()));
			auto setup4 = std::dynamic_pointer_cast<Cloud::Model::CloudSetup>(cache.LookUpByRemoteId(setups[3]->GetOwnedRemoteId()));

			ASSERT_NE(setup3, nullptr);
			ASSERT_NE(setup4, nullptr);

			EXPECT_EQ(setup3->GetParentBundleId(), bundle1->GetLocalId());
			EXPECT_EQ(setup4->GetParentBundleId(), bundle1->GetLocalId());

			// Verify link: 3->4
			EXPECT_EQ(links[0].m_setupFrom, setup3->GetOriginalId());
			EXPECT_EQ(links[0].m_setupTo, setup4->GetOriginalId());
		}

		// Second bundle should contain setups 6 and 7 (indices 5, 6)
		{
			auto &bundle2 = newBundles[1];
			const auto &setupIds = bundle2->GetSetupIds();
			const auto &links = bundle2->GetLinks();

			EXPECT_EQ(setupIds.size(), 2);
			EXPECT_EQ(links.size(), 1);

			// Verify setups 6 and 7 are in this bundle
			auto setup6 = std::dynamic_pointer_cast<Cloud::Model::CloudSetup>(cache.LookUpByRemoteId(setups[5]->GetOwnedRemoteId()));
			auto setup7 = std::dynamic_pointer_cast<Cloud::Model::CloudSetup>(cache.LookUpByRemoteId(setups[6]->GetOwnedRemoteId()));

			ASSERT_NE(setup6, nullptr);
			ASSERT_NE(setup7, nullptr);

			EXPECT_EQ(setup6->GetParentBundleId(), bundle2->GetLocalId());
			EXPECT_EQ(setup7->GetParentBundleId(), bundle2->GetLocalId());

			// Verify link: 6->7
			EXPECT_EQ(links[0].m_setupFrom, setup6->GetOriginalId());
			EXPECT_EQ(links[0].m_setupTo, setup7->GetOriginalId());
		}
	}

	sm.WaitForQueues();
	sm.DeInit();
	WaitForStatus(Sync::SyncState::NotStarted);
}

TEST_F(SynchronizationFrameworkTest, TestBundleDeletionWhenOnlyOneSetupRemains)
{
	auto &framework = SynchronizationFramework::GetInstance();
	auto &sm = framework.GetSyncManager();
	auto &cache = framework.GetCacheManager();
	auto settings = Sync::SyncSettings::Create();

	std::vector<Cloud::Model::CloudSetup::Ptr> setups;
	std::vector<Cloud::Model::CloudScan::Ptr> scans;
	auto job = std::static_pointer_cast<Cloud::Model::CloudJob>(cache.LookUp(cloudJobId));
	Cloud::Model::CloudBundle::Ptr bundle = CreateBundle("Bundle 001");

	// Create 2 setups with 1 link
	{
		::Test::Helpers::CacheLocker locker(true);
		for (int i = 1; i <= 2; ++i)
		{
			std::string name = "Setup 00" + std::to_string(i);
			setups.emplace_back(CreateSetup(name));
			scans.emplace_back(CreateScan(setups.back()->GetLocalId()));
			setups.back()->AddScan(scans.back()->GetLocalId());
			bundle->AddSetup(setups.back()->GetLocalId());
			sm.UpdateObject(setups.back());
			sm.UpdateObject(scans.back());
		}

		auto link = CreateLink(setups[0]->GetOwnedRemoteId(), setups[1]->GetOwnedRemoteId());
		bundle->AddLink(link);

		sm.UpdateObject(bundle);
		job->AddBundle(bundle->GetLocalId());
		sm.UpdateObject(job);
	}

	std::cout << "STEP 1: Synchronize initial bundle with 2 setups to cloud" << std::endl;
	sm.Init(settings);
	WaitForStatus(Sync::SyncState::InProgress);
	WaitForStatus(Sync::SyncState::Completed);
	sm.WaitForQueues();

	// Update cached references
	{
		auto cachedBundle = std::dynamic_pointer_cast<Cloud::Model::CloudBundle>(cache.LookUpByRemoteId(bundle->GetOwnedRemoteId()));
		ASSERT_NE(cachedBundle, nullptr);
		bundle = cachedBundle;

		for (auto &setup : setups)
		{
			auto cachedSetup = std::dynamic_pointer_cast<Cloud::Model::CloudSetup>(cache.LookUpByRemoteId(setup->GetOwnedRemoteId()));
			setup = cachedSetup;
		}
	}

	// Remove one setup, leaving only one
	{
		::Test::Helpers::CacheLocker locker(true);
		auto &setupToRemove = setups[1];
		std::cout << "STEP 2: Removing " << setupToRemove->GetName() << std::endl;

		setupToRemove->SetDeleted(true);
		sm.UpdateObject(setupToRemove);
	}

	sm.NotifyDataModified();
	WaitForStatus(Sync::SyncState::InProgress);
	WaitForStatus(Sync::SyncState::Completed);
	sm.WaitForQueues();

	// Verify bundle was deleted and remaining setup attached to job
	std::cout << "STEP 3: Verifying bundle deletion" << std::endl;
	{
		job = std::static_pointer_cast<Cloud::Model::CloudJob>(cache.LookUp(cloudJobId));
		ASSERT_NE(job, nullptr);

		const auto &jobBundleIds = job->GetBundleIds();

		auto jobSetupIdRange = job->GetSetupIds() | std::views::filter(
														[&](const auto &localId)
														{
															const auto obj = std::dynamic_pointer_cast<Cloud::Model::CloudSetup>(cache.LookUp(localId));
															if (!obj || !obj->GetParentBundleId().IsNull())
															{
																return false;
															}
															return true;
														}
													);
		const auto jobSetupIds = std::vector(jobSetupIdRange.begin(), jobSetupIdRange.end());

		// Bundle should be deleted
		EXPECT_EQ(jobBundleIds.size(), 0);

		// Remaining setup should be attached directly to job
		EXPECT_EQ(jobSetupIds.size(), 1);

		auto remainingSetup = std::dynamic_pointer_cast<Cloud::Model::CloudSetup>(cache.LookUpByRemoteId(setups[0]->GetOwnedRemoteId()));
		ASSERT_NE(remainingSetup, nullptr);
		EXPECT_EQ(remainingSetup->GetParentBundleId(), Base::Uuid::Null());
		EXPECT_TRUE(std::find(jobSetupIdRange.begin(), jobSetupIdRange.end(), remainingSetup->GetLocalId()) != jobSetupIdRange.end());
	}

	sm.WaitForQueues();
	sm.DeInit();
	WaitForStatus(Sync::SyncState::NotStarted);
}

TEST_F(SynchronizationFrameworkTest, TestBundleNoSplitWhenFirstSetupDeleted)
{
	auto &framework = SynchronizationFramework::GetInstance();
	auto &sm = framework.GetSyncManager();
	auto &cache = framework.GetCacheManager();
	auto settings = Sync::SyncSettings::Create();

	std::vector<Cloud::Model::CloudSetup::Ptr> setups;
	std::vector<Cloud::Model::CloudScan::Ptr> scans;
	auto job = std::static_pointer_cast<Cloud::Model::CloudJob>(cache.LookUp(cloudJobId));
	Cloud::Model::CloudBundle::Ptr bundle = CreateBundle("Bundle 001");

	// Create 3 setups with sequential links (1->2->3)
	{
		::Test::Helpers::CacheLocker locker(true);
		for (int i = 1; i <= 3; ++i)
		{
			std::string name = "Setup 00" + std::to_string(i);
			setups.emplace_back(CreateSetup(name));
			scans.emplace_back(CreateScan(setups.back()->GetLocalId()));
			setups.back()->AddScan(scans.back()->GetLocalId());
			bundle->AddSetup(setups.back()->GetLocalId());
			sm.UpdateObject(setups.back());
			sm.UpdateObject(scans.back());
		}

		for (size_t i = 0; i < setups.size() - 1; ++i)
		{
			auto link = CreateLink(setups[i]->GetOwnedRemoteId(), setups[i + 1]->GetOwnedRemoteId());
			bundle->AddLink(link);
		}

		sm.UpdateObject(bundle);
		job->AddBundle(bundle->GetLocalId());
		sm.UpdateObject(job);
	}

	std::cout << "STEP 1: Synchronize initial bundle with 3 setups" << std::endl;
	sm.Init(settings);
	WaitForStatus(Sync::SyncState::InProgress);
	WaitForStatus(Sync::SyncState::Completed);
	sm.WaitForQueues();

	// Update cached references
	{
		auto cachedBundle = std::dynamic_pointer_cast<Cloud::Model::CloudBundle>(cache.LookUpByRemoteId(bundle->GetOwnedRemoteId()));
		ASSERT_NE(cachedBundle, nullptr);
		bundle = cachedBundle;

		for (auto &setup : setups)
		{
			auto cachedSetup = std::dynamic_pointer_cast<Cloud::Model::CloudSetup>(cache.LookUpByRemoteId(setup->GetOwnedRemoteId()));
			setup = cachedSetup;
		}
	}

	// Remove first setup
	{
		::Test::Helpers::CacheLocker locker(true);
		auto &setupToRemove = setups[0];
		std::cout << "STEP 2: Removing first setup: " << setupToRemove->GetName() << std::endl;

		setupToRemove->SetDeleted(true);
		sm.UpdateObject(setupToRemove);
	}

	sm.NotifyDataModified();
	WaitForStatus(Sync::SyncState::InProgress);
	WaitForStatus(Sync::SyncState::Completed);
	sm.WaitForQueues();

	// Verify bundle remains with 2 setups, no split
	std::cout << "STEP 3: Verifying no bundle split occurred" << std::endl;
	{
		job = std::static_pointer_cast<Cloud::Model::CloudJob>(cache.LookUp(cloudJobId));
		ASSERT_NE(job, nullptr);

		const auto &jobBundleIds = job->GetBundleIds();

		// Should still have 1 bundle
		EXPECT_EQ(jobBundleIds.size(), 1);

		auto remainingBundle = std::dynamic_pointer_cast<Cloud::Model::CloudBundle>(cache.LookUp(jobBundleIds[0]));
		ASSERT_NE(remainingBundle, nullptr);

		const auto &setupIds = remainingBundle->GetSetupIds();
		const auto &links = remainingBundle->GetLinks();

		EXPECT_EQ(setupIds.size(), 2);
		EXPECT_EQ(links.size(), 1);

		// Verify setups 2 and 3 remain in bundle
		auto setup2 = std::dynamic_pointer_cast<Cloud::Model::CloudSetup>(cache.LookUpByRemoteId(setups[1]->GetOwnedRemoteId()));
		auto setup3 = std::dynamic_pointer_cast<Cloud::Model::CloudSetup>(cache.LookUpByRemoteId(setups[2]->GetOwnedRemoteId()));

		ASSERT_NE(setup2, nullptr);
		ASSERT_NE(setup3, nullptr);

		EXPECT_EQ(setup2->GetParentBundleId(), remainingBundle->GetLocalId());
		EXPECT_EQ(setup3->GetParentBundleId(), remainingBundle->GetLocalId());

		// Verify link 2->3
		EXPECT_EQ(links[0].m_setupFrom, setup2->GetOriginalId());
		EXPECT_EQ(links[0].m_setupTo, setup3->GetOriginalId());
	}

	sm.WaitForQueues();
	sm.DeInit();
	WaitForStatus(Sync::SyncState::NotStarted);
}

TEST_F(SynchronizationFrameworkTest, TestBundleNoSplitWhenLastSetupDeleted)
{
	auto &framework = SynchronizationFramework::GetInstance();
	auto &sm = framework.GetSyncManager();
	auto &cache = framework.GetCacheManager();
	auto settings = Sync::SyncSettings::Create();

	std::vector<Cloud::Model::CloudSetup::Ptr> setups;
	std::vector<Cloud::Model::CloudScan::Ptr> scans;
	auto job = std::static_pointer_cast<Cloud::Model::CloudJob>(cache.LookUp(cloudJobId));
	Cloud::Model::CloudBundle::Ptr bundle = CreateBundle("Bundle 001");

	// Create 3 setups with sequential links (1->2->3)
	{
		::Test::Helpers::CacheLocker locker(true);
		for (int i = 1; i <= 3; ++i)
		{
			std::string name = "Setup 00" + std::to_string(i);
			setups.emplace_back(CreateSetup(name));
			scans.emplace_back(CreateScan(setups.back()->GetLocalId()));
			setups.back()->AddScan(scans.back()->GetLocalId());
			bundle->AddSetup(setups.back()->GetLocalId());
			sm.UpdateObject(setups.back());
			sm.UpdateObject(scans.back());
		}

		for (size_t i = 0; i < setups.size() - 1; ++i)
		{
			auto link = CreateLink(setups[i]->GetOwnedRemoteId(), setups[i + 1]->GetOwnedRemoteId());
			bundle->AddLink(link);
		}

		sm.UpdateObject(bundle);
		job->AddBundle(bundle->GetLocalId());
		sm.UpdateObject(job);
	}

	std::cout << "STEP 1: Synchronize initial bundle with 3 setups" << std::endl;
	sm.Init(settings);
	WaitForStatus(Sync::SyncState::InProgress);
	WaitForStatus(Sync::SyncState::Completed);
	sm.WaitForQueues();

	// Update cached references
	{
		auto cachedBundle = std::dynamic_pointer_cast<Cloud::Model::CloudBundle>(cache.LookUpByRemoteId(bundle->GetOwnedRemoteId()));
		ASSERT_NE(cachedBundle, nullptr);
		bundle = cachedBundle;

		for (auto &setup : setups)
		{
			auto cachedSetup = std::dynamic_pointer_cast<Cloud::Model::CloudSetup>(cache.LookUpByRemoteId(setup->GetOwnedRemoteId()));
			setup = cachedSetup;
		}
	}

	// Remove last setup
	{
		::Test::Helpers::CacheLocker locker(true);
		auto &setupToRemove = setups[2];
		std::cout << "STEP 2: Removing last setup: " << setupToRemove->GetName() << std::endl;

		setupToRemove->SetDeleted(true);
		sm.UpdateObject(setupToRemove);
	}

	sm.NotifyDataModified();
	WaitForStatus(Sync::SyncState::InProgress);
	WaitForStatus(Sync::SyncState::Completed);
	sm.WaitForQueues();

	// Verify bundle remains with 2 setups, no split
	std::cout << "STEP 3: Verifying no bundle split occurred" << std::endl;
	{
		job = std::static_pointer_cast<Cloud::Model::CloudJob>(cache.LookUp(cloudJobId));
		ASSERT_NE(job, nullptr);

		const auto &jobBundleIds = job->GetBundleIds();

		// Should still have 1 bundle
		EXPECT_EQ(jobBundleIds.size(), 1) << "Bundle should remain after deleting last setup";

		auto remainingBundle = std::dynamic_pointer_cast<Cloud::Model::CloudBundle>(cache.LookUp(jobBundleIds[0]));
		ASSERT_NE(remainingBundle, nullptr);

		const auto &setupIds = remainingBundle->GetSetupIds();
		const auto &links = remainingBundle->GetLinks();

		EXPECT_EQ(setupIds.size(), 2) << "Bundle should have 2 remaining setups";
		EXPECT_EQ(links.size(), 1) << "Bundle should have 1 remaining link";

		// Verify setups 1 and 2 remain in bundle
		auto setup1 = std::dynamic_pointer_cast<Cloud::Model::CloudSetup>(cache.LookUpByRemoteId(setups[0]->GetOwnedRemoteId()));
		auto setup2 = std::dynamic_pointer_cast<Cloud::Model::CloudSetup>(cache.LookUpByRemoteId(setups[1]->GetOwnedRemoteId()));

		ASSERT_NE(setup1, nullptr);
		ASSERT_NE(setup2, nullptr);

		EXPECT_EQ(setup1->GetParentBundleId(), remainingBundle->GetLocalId());
		EXPECT_EQ(setup2->GetParentBundleId(), remainingBundle->GetLocalId());

		// Verify link 1->2
		EXPECT_EQ(links[0].m_setupFrom, setup1->GetOriginalId());
		EXPECT_EQ(links[0].m_setupTo, setup2->GetOriginalId());
	}

	sm.WaitForQueues();
	sm.DeInit();
	WaitForStatus(Sync::SyncState::NotStarted);
}

TEST_F(SynchronizationFrameworkTest, TestBundleDeletionWhenNoLinksPresent)
{
	auto &framework = SynchronizationFramework::GetInstance();
	auto &sm = framework.GetSyncManager();
	auto &cache = framework.GetCacheManager();
	auto settings = Sync::SyncSettings::Create();

	std::vector<Cloud::Model::CloudSetup::Ptr> setups;
	std::vector<Cloud::Model::CloudScan::Ptr> scans;
	auto job = std::static_pointer_cast<Cloud::Model::CloudJob>(cache.LookUp(cloudJobId));
	Cloud::Model::CloudBundle::Ptr bundle = CreateBundle("Bundle 001");

	// Create 2 setups but no links
	{
		::Test::Helpers::CacheLocker locker(true);
		for (int i = 1; i <= 2; ++i)
		{
			std::string name = "Setup 00" + std::to_string(i);
			setups.emplace_back(CreateSetup(name));
			scans.emplace_back(CreateScan(setups.back()->GetLocalId()));
			setups.back()->AddScan(scans.back()->GetLocalId());
			bundle->AddSetup(setups.back()->GetLocalId());
			sm.UpdateObject(setups.back());
			sm.UpdateObject(scans.back());
		}

		// no links added

		sm.UpdateObject(bundle);
		job->AddBundle(bundle->GetLocalId());
		sm.UpdateObject(job);
	}

	std::cout << "STEP 1: Synchronize bundle with 2 setups but no links" << std::endl;
	sm.Init(settings);
	WaitForStatus(Sync::SyncState::InProgress);
	WaitForStatus(Sync::SyncState::Completed);
	sm.WaitForQueues();

	// Verify bundle was deleted and setups attached to job
	std::cout << "STEP 2: Verifying bundle deletion and setups attached to job" << std::endl;
	{
		job = std::static_pointer_cast<Cloud::Model::CloudJob>(cache.LookUp(cloudJobId));
		ASSERT_NE(job, nullptr);

		const auto &jobBundleIds = job->GetBundleIds();
		const auto &jobSetupIds = job->GetSetupIds();

		// Bundle should be deleted
		EXPECT_EQ(jobBundleIds.size(), 0);

		// Both setups should be attached directly to job
		EXPECT_EQ(jobSetupIds.size(), 2);

		// Verify both setups have null parent bundle
		for (const auto &setupPtr : setups)
		{
			auto setup = std::dynamic_pointer_cast<Cloud::Model::CloudSetup>(cache.LookUpByRemoteId(setupPtr->GetOwnedRemoteId()));
			ASSERT_NE(setup, nullptr);
			EXPECT_EQ(setup->GetParentBundleId(), Base::Uuid::Null());
			EXPECT_TRUE(std::find(jobSetupIds.begin(), jobSetupIds.end(), setup->GetLocalId()) != jobSetupIds.end());
		}
	}

	sm.WaitForQueues();
	sm.DeInit();
	WaitForStatus(Sync::SyncState::NotStarted);
}

TEST_F(SynchronizationFrameworkTest, TestBundleWithCircularLinks_Synchronization_SetupRemove)
{
	auto &framework = SynchronizationFramework::GetInstance();
	auto &sm = framework.GetSyncManager();
	auto &cache = framework.GetCacheManager();
	auto settings = Sync::SyncSettings::Create();

	std::vector<Cloud::Model::CloudSetup::Ptr> setups;
	std::vector<Cloud::Model::CloudScan::Ptr> scans;
	auto job = std::static_pointer_cast<Cloud::Model::CloudJob>(cache.LookUp(cloudJobId));
	Cloud::Model::CloudBundle::Ptr bundle = CreateBundle("Bundle 001");

	// Create 4 setups with circular links (1->2->3->4->1)
	{
		::Test::Helpers::CacheLocker locker(true);
		for (int i = 1; i <= 4; ++i)
		{
			std::string name = "Setup 00" + std::to_string(i);
			setups.emplace_back(CreateSetup(name));
			scans.emplace_back(CreateScan(setups.back()->GetLocalId()));
			setups.back()->AddScan(scans.back()->GetLocalId());
			bundle->AddSetup(setups.back()->GetLocalId());
			sm.UpdateObject(setups.back());
			sm.UpdateObject(scans.back());
		}

		// Create circular links: 1->2->3->4->1
		for (size_t i = 0; i < setups.size(); ++i)
		{
			size_t nextIndex = (i + 1) % setups.size();
			auto link = CreateLink(setups[i]->GetOwnedRemoteId(), setups[nextIndex]->GetOwnedRemoteId());
			bundle->AddLink(link);
		}

		sm.UpdateObject(bundle);
		job->AddBundle(bundle->GetLocalId());
		sm.UpdateObject(job);
	}

	std::cout << "STEP 1: Synchronize bundle with circular links" << std::endl;
	sm.Init(settings);
	WaitForStatus(Sync::SyncState::InProgress);
	WaitForStatus(Sync::SyncState::Completed);
	sm.WaitForQueues();

	// Verify circular links are handled correctly
	{
		auto cachedBundle = std::dynamic_pointer_cast<Cloud::Model::CloudBundle>(cache.LookUpByRemoteId(bundle->GetOwnedRemoteId()));
		ASSERT_NE(cachedBundle, nullptr);

		const auto &setupIds = cachedBundle->GetSetupIds();
		const auto &links = cachedBundle->GetLinks();

		EXPECT_EQ(setupIds.size(), 4);
		EXPECT_EQ(links.size(), 4);

		// Verify all setups are still in the bundle
		std::vector<Cloud::Model::CloudSetup::Ptr> cachedSetups;
		for (auto &setup : setups)
		{
			auto cachedSetup = std::dynamic_pointer_cast<Cloud::Model::CloudSetup>(cache.LookUpByRemoteId(setup->GetOwnedRemoteId()));
			ASSERT_NE(cachedSetup, nullptr);
			EXPECT_EQ(cachedSetup->GetParentBundleId(), cachedBundle->GetLocalId());

			cachedSetups.push_back(cachedSetup);
		}

		// Verify circular link structure is preserved
		std::unordered_map<Base::Uuid, Base::Uuid> linkMap;
		for (const auto &link : links)
		{
			linkMap[link.m_setupFrom] = link.m_setupTo;
		}

		EXPECT_EQ(linkMap.size(), 4);

		// Follow the chain to verify it's circular
		auto currentId = cachedSetups[0]->GetOriginalId();
		std::unordered_set<Base::Uuid> visited;
		int steps = 0;

		while (steps < 5 && linkMap.contains(currentId))
		{
			visited.insert(currentId);
			currentId = linkMap[currentId];
			steps++;

			if (currentId == cachedSetups[0]->GetOriginalId() && steps > 0)
			{
				std::cout << "Circular link detected after " << steps << " steps" << std::endl;
				break;
			}
		}

		EXPECT_EQ(steps, 4);
		EXPECT_EQ(visited.size(), 4);

		bundle = cachedBundle;
		setups = cachedSetups;
	}

	// STEP 2: Remove one setup from circular chain
	{
		::Test::Helpers::CacheLocker locker(true);
		auto &setupToRemove = setups[1]; // Remove setup 2, breaking 1->2->3->4->1
		std::cout << "STEP 2: Removing setup from circular chain: " << setupToRemove->GetName() << std::endl;

		setupToRemove->SetDeleted(true);
		sm.UpdateObject(setupToRemove);
	}

	sm.NotifyDataModified();
	WaitForStatus(Sync::SyncState::InProgress);
	WaitForStatus(Sync::SyncState::Completed);
	sm.WaitForQueues();

	// Verify bundle adjustment after breaking circular link
	std::cout << "STEP 3: Verifying bundle after breaking circular link" << std::endl;
	{
		job = std::static_pointer_cast<Cloud::Model::CloudJob>(cache.LookUp(cloudJobId));
		ASSERT_NE(job, nullptr);

		const auto &jobBundleIds = job->GetBundleIds();

		// After removing one setup from circle, remaining chain should still form a bundle
		ASSERT_EQ(jobBundleIds.size(), 1);

		auto remainingBundle = std::dynamic_pointer_cast<Cloud::Model::CloudBundle>(cache.LookUp(jobBundleIds[0]));
		ASSERT_NE(remainingBundle, nullptr);

		const auto &setupIds = remainingBundle->GetSetupIds();
		ASSERT_EQ(setupIds.size(), 3);

		const auto &links = remainingBundle->GetLinks();
		ASSERT_EQ(links.size(), 2);

		std::unordered_set<Base::Uuid> linkIds;
		linkIds.emplace(links[0].m_setupFrom);
		linkIds.emplace(links[0].m_setupTo);
		linkIds.emplace(links[1].m_setupFrom);
		linkIds.emplace(links[1].m_setupTo);

		// 3->4 4->1 (3, 4, 1) ids
		EXPECT_FALSE(linkIds.contains(Base::Uuid::Null()));
		EXPECT_EQ(linkIds.size(), 3);
	}

	sm.WaitForQueues();
	sm.DeInit();
	WaitForStatus(Sync::SyncState::NotStarted);
}

TEST_F(SynchronizationFrameworkTest, TestBundleWithCircularLinks_Synchronization_TwoSetupsRemove)
{
	auto &framework = SynchronizationFramework::GetInstance();
	auto &sm = framework.GetSyncManager();
	auto &cache = framework.GetCacheManager();
	auto settings = Sync::SyncSettings::Create();

	std::vector<Cloud::Model::CloudSetup::Ptr> setups;
	std::vector<Cloud::Model::CloudScan::Ptr> scans;
	auto job = std::static_pointer_cast<Cloud::Model::CloudJob>(cache.LookUp(cloudJobId));
	Cloud::Model::CloudBundle::Ptr bundle = CreateBundle("Bundle 001");

	// Create 4 setups with circular links (1->2->3->4->5->6->1)
	{
		::Test::Helpers::CacheLocker locker(true);
		for (int i = 1; i <= 6; ++i)
		{
			std::string name = "Setup 00" + std::to_string(i);
			setups.emplace_back(CreateSetup(name));
			scans.emplace_back(CreateScan(setups.back()->GetLocalId()));
			setups.back()->AddScan(scans.back()->GetLocalId());
			bundle->AddSetup(setups.back()->GetLocalId());
			sm.UpdateObject(setups.back());
			sm.UpdateObject(scans.back());
		}

		// Create circular links: 1->2->3->4->5->6->1
		for (size_t i = 0; i < setups.size(); ++i)
		{
			size_t nextIndex = (i + 1) % setups.size();
			auto link = CreateLink(setups[i]->GetOwnedRemoteId(), setups[nextIndex]->GetOwnedRemoteId());
			bundle->AddLink(link);
		}

		sm.UpdateObject(bundle);
		job->AddBundle(bundle->GetLocalId());
		sm.UpdateObject(job);
	}

	std::cout << "STEP 1: Synchronize bundle with circular links" << std::endl;
	sm.Init(settings);
	WaitForStatus(Sync::SyncState::InProgress);
	WaitForStatus(Sync::SyncState::Completed);
	sm.WaitForQueues();

	// Verify circular links are handled correctly
	{
		auto cachedBundle = std::dynamic_pointer_cast<Cloud::Model::CloudBundle>(cache.LookUpByRemoteId(bundle->GetOwnedRemoteId()));
		ASSERT_NE(cachedBundle, nullptr);

		const auto &setupIds = cachedBundle->GetSetupIds();
		const auto &links = cachedBundle->GetLinks();

		EXPECT_EQ(setupIds.size(), 6);
		EXPECT_EQ(links.size(), 6);

		// Verify all setups are still in the bundle
		std::vector<Cloud::Model::CloudSetup::Ptr> cachedSetups;
		for (auto &setup : setups)
		{
			auto cachedSetup = std::dynamic_pointer_cast<Cloud::Model::CloudSetup>(cache.LookUpByRemoteId(setup->GetOwnedRemoteId()));
			ASSERT_NE(cachedSetup, nullptr);
			EXPECT_EQ(cachedSetup->GetParentBundleId(), cachedBundle->GetLocalId());

			cachedSetups.push_back(cachedSetup);
		}

		// Verify circular link structure is preserved
		std::unordered_map<Base::Uuid, Base::Uuid> linkMap;
		for (const auto &link : links)
		{
			linkMap[link.m_setupFrom] = link.m_setupTo;
		}

		EXPECT_EQ(linkMap.size(), 6);

		// Follow the chain to verify it's circular
		auto currentId = cachedSetups[0]->GetOriginalId();
		std::unordered_set<Base::Uuid> visited;
		int steps = 0;

		while (steps < 6 && linkMap.contains(currentId))
		{
			visited.insert(currentId);
			currentId = linkMap[currentId];
			steps++;

			if (currentId == cachedSetups[0]->GetOriginalId() && steps > 0)
			{
				std::cout << "Circular link detected after " << steps << " steps" << std::endl;
				break;
			}
		}

		EXPECT_EQ(steps, 6);
		EXPECT_EQ(visited.size(), 6);

		bundle = cachedBundle;
		setups = cachedSetups;
	}

	// STEP 2: Remove one setup from circular chain
	// Remove 2 5
	{
		::Test::Helpers::CacheLocker locker(true);
		std::cout << "STEP 2: Removing setup from circular chain" << std::endl;

		auto &setupToRemove1 = setups[1]; 
		auto &setupToRemove2 = setups[4]; 

		setupToRemove1->SetDeleted(true);
		setupToRemove2->SetDeleted(true);

		sm.UpdateObject(setupToRemove1);
		sm.UpdateObject(setupToRemove2);
	}

	sm.NotifyDataModified();
	WaitForStatus(Sync::SyncState::InProgress);
	WaitForStatus(Sync::SyncState::Completed);
	sm.WaitForQueues();

	// Verify bundle adjustment after breaking circular link
	// Expected remaining links 6->1 3->4
	std::cout << "STEP 3: Verifying bundle after breaking circular link" << std::endl;
	{
		job = std::static_pointer_cast<Cloud::Model::CloudJob>(cache.LookUp(cloudJobId));
		ASSERT_NE(job, nullptr);

		const auto &jobBundleIds = job->GetBundleIds();

		// After removing two setups from circle, circle split on two chains
		ASSERT_EQ(jobBundleIds.size(), 2);

		for (const auto &cloudBundleId : jobBundleIds)
		{
			auto remainingBundle = std::dynamic_pointer_cast<Cloud::Model::CloudBundle>(cache.LookUp(cloudBundleId));
			ASSERT_NE(remainingBundle, nullptr);

			const auto &setupIds = remainingBundle->GetSetupIds();
			ASSERT_EQ(setupIds.size(), 2);

			const auto &links = remainingBundle->GetLinks();
			ASSERT_EQ(links.size(), 1);

			std::unordered_set<Base::Uuid> ids;
			for (const auto &setupId : setupIds)
			{
				const auto cloudSetup = cache.LookUp(setupId);
				ASSERT_TRUE(cloudSetup);

				ids.emplace(cloudSetup->GetOriginalId());
			}

			ids.emplace(links[0].m_setupFrom);
			ids.emplace(links[0].m_setupTo);

			EXPECT_FALSE(ids.contains(Base::Uuid::Null()));
			EXPECT_EQ(ids.size(), 2);
		}
	}

	sm.WaitForQueues();
	sm.DeInit();
	WaitForStatus(Sync::SyncState::NotStarted);
}

TEST_F(SynchronizationFrameworkTest, TestBundleSwapedLinks)
{
	auto &framework = SynchronizationFramework::GetInstance();
	auto &sm = framework.GetSyncManager();
	auto &cache = framework.GetCacheManager();
	auto settings = Sync::SyncSettings::Create();

	std::vector<Cloud::Model::CloudSetup::Ptr> setups;
	std::vector<Cloud::Model::CloudScan::Ptr> scans;
	auto job = std::static_pointer_cast<Cloud::Model::CloudJob>(cache.LookUp(cloudJobId));
	Cloud::Model::CloudBundle::Ptr bundle = CreateBundle("Bundle 001");

	// STEP 1: Create 7 setups with sequential, but swaped links (1->2 3->2 3->4 5->4 5->6 7->6)
	{
		::Test::Helpers::CacheLocker locker(true);
		for (int i = 1; i <= 7; ++i)
		{
			std::string name = "Setup 00" + std::to_string(i);
			setups.emplace_back(CreateSetup(name));
			scans.emplace_back(CreateScan(setups.back()->GetLocalId()));
			setups.back()->AddScan(scans.back()->GetLocalId());
			bundle->AddSetup(setups.back()->GetLocalId());
			sm.UpdateObject(setups.back());
			sm.UpdateObject(scans.back());
		}

		for (size_t i = 0; i < setups.size() - 1; ++i)
		{
			auto setupA = setups[i];
			auto setupB = setups[i + 1];
			if (i % 2 == 1)
			{
				std::swap(setupA, setupB);
			}

			auto link = CreateLink(setupA->GetOwnedRemoteId(), setupB->GetOwnedRemoteId());
			bundle->AddLink(link);
		}

		sm.UpdateObject(bundle);
		job->AddBundle(bundle->GetLocalId());
		sm.UpdateObject(job);
	}

	std::cout << "STEP 1: Synchronize initial bundle with 7 setups to cloud" << std::endl;
	sm.Init(settings);
	WaitForStatus(Sync::SyncState::InProgress);
	WaitForStatus(Sync::SyncState::Completed);
	sm.WaitForQueues();

	// Verify links
	{
		auto cachedBundle = std::dynamic_pointer_cast<Cloud::Model::CloudBundle>(cache.LookUpByRemoteId(bundle->GetOwnedRemoteId()));
		ASSERT_TRUE(cachedBundle);
		auto links = cachedBundle->GetLinks();
		ASSERT_EQ(links.size(), 6);
		ASSERT_EQ(cachedBundle->GetSetupIds().size(), 7);

		std::vector<Cloud::Model::CloudSetup::Ptr> cachedSetups;
		for (auto &cachedSetupId : cachedBundle->GetSetupIds())
		{
			auto cachedSetup = std::dynamic_pointer_cast<Cloud::Model::CloudSetup>(cache.LookUp(cachedSetupId));
			ASSERT_NE(cachedSetup, nullptr);
			EXPECT_EQ(cachedSetup->GetParentBundleId(), cachedBundle->GetLocalId());

			cachedSetups.push_back(cachedSetup);
		}

		std::unordered_map<Base::Uuid, int> repeatCount;

		for (const auto &link : links)
		{
			repeatCount[link.m_setupFrom] += 1;
			repeatCount[link.m_setupTo] += 1;
		}

		EXPECT_EQ(repeatCount.size(), 7);
		EXPECT_EQ(repeatCount[cachedSetups[0]->GetOriginalId()], 1); 
		EXPECT_EQ(repeatCount[cachedSetups[1]->GetOriginalId()], 2); 
		EXPECT_EQ(repeatCount[cachedSetups[2]->GetOriginalId()], 2); 
		EXPECT_EQ(repeatCount[cachedSetups[3]->GetOriginalId()], 2); 
		EXPECT_EQ(repeatCount[cachedSetups[4]->GetOriginalId()], 2); 
		EXPECT_EQ(repeatCount[cachedSetups[5]->GetOriginalId()], 2); 
		EXPECT_EQ(repeatCount[cachedSetups[6]->GetOriginalId()], 1); 
	}
}

TEST_F(SynchronizationFrameworkTest, TestBundleSwapedLinksCircular)
{
	auto &framework = SynchronizationFramework::GetInstance();
	auto &sm = framework.GetSyncManager();
	auto &cache = framework.GetCacheManager();
	auto settings = Sync::SyncSettings::Create();

	std::vector<Cloud::Model::CloudSetup::Ptr> setups;
	std::vector<Cloud::Model::CloudScan::Ptr> scans;
	auto job = std::static_pointer_cast<Cloud::Model::CloudJob>(cache.LookUp(cloudJobId));
	Cloud::Model::CloudBundle::Ptr bundle = CreateBundle("Bundle 001");

	// STEP 1: Create 7 setups with sequential, but swaped links (1->2 3->2 3->4 5->4 5->6 7->6 1->7)
	{
		::Test::Helpers::CacheLocker locker(true);
		for (int i = 1; i <= 7; ++i)
		{
			std::string name = "Setup 00" + std::to_string(i);
			setups.emplace_back(CreateSetup(name));
			scans.emplace_back(CreateScan(setups.back()->GetLocalId()));
			setups.back()->AddScan(scans.back()->GetLocalId());
			bundle->AddSetup(setups.back()->GetLocalId());
			sm.UpdateObject(setups.back());
			sm.UpdateObject(scans.back());
		}

		for (size_t i = 0; i < setups.size() - 1; ++i)
		{
			auto setupA = setups[i];
			auto setupB = setups[i + 1];
			if (i % 2 == 1)
			{
				std::swap(setupA, setupB);
			}

			auto link = CreateLink(setupA->GetOwnedRemoteId(), setupB->GetOwnedRemoteId());
			bundle->AddLink(link);
		}

		auto link = CreateLink(setups[0]->GetOwnedRemoteId(), setups[6]->GetOwnedRemoteId());
		bundle->AddLink(link);

		sm.UpdateObject(bundle);
		job->AddBundle(bundle->GetLocalId());
		sm.UpdateObject(job);
	}

	std::cout << "STEP 1: Synchronize initial bundle with 7 setups to cloud" << std::endl;
	sm.Init(settings);
	WaitForStatus(Sync::SyncState::InProgress);
	WaitForStatus(Sync::SyncState::Completed);
	sm.WaitForQueues();

	// Verify links
	{
		auto cachedBundle = std::dynamic_pointer_cast<Cloud::Model::CloudBundle>(cache.LookUpByRemoteId(bundle->GetOwnedRemoteId()));
		ASSERT_TRUE(cachedBundle);
		auto links = cachedBundle->GetLinks();
		ASSERT_EQ(links.size(), 7);
		ASSERT_EQ(cachedBundle->GetSetupIds().size(), 7);

		std::vector<Cloud::Model::CloudSetup::Ptr> cachedSetups;
		for (auto &cachedSetupId : cachedBundle->GetSetupIds())
		{
			auto cachedSetup = std::dynamic_pointer_cast<Cloud::Model::CloudSetup>(cache.LookUp(cachedSetupId));
			ASSERT_NE(cachedSetup, nullptr);
			EXPECT_EQ(cachedSetup->GetParentBundleId(), cachedBundle->GetLocalId());

			cachedSetups.push_back(cachedSetup);
		}

		std::unordered_map<Base::Uuid, int> repeatCount;

		for (const auto &link : links)
		{
			repeatCount[link.m_setupFrom] += 1;
			repeatCount[link.m_setupTo] += 1;
		}

		EXPECT_EQ(repeatCount.size(), 7);
		EXPECT_EQ(repeatCount[cachedSetups[0]->GetOriginalId()], 2); 
		EXPECT_EQ(repeatCount[cachedSetups[1]->GetOriginalId()], 2); 
		EXPECT_EQ(repeatCount[cachedSetups[2]->GetOriginalId()], 2); 
		EXPECT_EQ(repeatCount[cachedSetups[3]->GetOriginalId()], 2); 
		EXPECT_EQ(repeatCount[cachedSetups[4]->GetOriginalId()], 2); 
		EXPECT_EQ(repeatCount[cachedSetups[5]->GetOriginalId()], 2); 
		EXPECT_EQ(repeatCount[cachedSetups[6]->GetOriginalId()], 2); 
	}
}

TEST_F(SynchronizationFrameworkTest, TestBundleDuplicatedLinks)
{
	auto &framework = SynchronizationFramework::GetInstance();
	auto &sm = framework.GetSyncManager();
	auto &cache = framework.GetCacheManager();
	auto settings = Sync::SyncSettings::Create();

	std::vector<Cloud::Model::CloudSetup::Ptr> setups;
	std::vector<Cloud::Model::CloudScan::Ptr> scans;
	auto job = std::static_pointer_cast<Cloud::Model::CloudJob>(cache.LookUp(cloudJobId));
	Cloud::Model::CloudBundle::Ptr bundle = CreateBundle("Bundle 001");

	// STEP 1: Create 7 setups with sequential, but swaped links (1->2 2->3 3->4 1->4 | 1->2 3->2 4->1)
	{
		::Test::Helpers::CacheLocker locker(true);
		for (int i = 1; i <= 4; ++i)
		{
			std::string name = "Setup 00" + std::to_string(i);
			setups.emplace_back(CreateSetup(name));
			scans.emplace_back(CreateScan(setups.back()->GetLocalId()));
			setups.back()->AddScan(scans.back()->GetLocalId());
			bundle->AddSetup(setups.back()->GetLocalId());
			sm.UpdateObject(setups.back());
			sm.UpdateObject(scans.back());
		}

		for (size_t i = 0; i < setups.size() - 1; ++i)
		{
			auto setupA = setups[i];
			auto setupB = setups[i + 1];
			if (i % 2 == 1)
			{
				std::swap(setupA, setupB);
			}

			auto link = CreateLink(setupA->GetOwnedRemoteId(), setupB->GetOwnedRemoteId());
			bundle->AddLink(link);
		}

		bundle->AddLink(CreateLink(setups[0]->GetOwnedRemoteId(), setups[3]->GetOwnedRemoteId()));

		bundle->AddLink(CreateLink(setups[0]->GetOwnedRemoteId(), setups[1]->GetOwnedRemoteId()));
		bundle->AddLink(CreateLink(setups[2]->GetOwnedRemoteId(), setups[1]->GetOwnedRemoteId()));
		bundle->AddLink(CreateLink(setups[3]->GetOwnedRemoteId(), setups[0]->GetOwnedRemoteId()));

		sm.UpdateObject(bundle);
		job->AddBundle(bundle->GetLocalId());
		sm.UpdateObject(job);
	}

	std::cout << "STEP 1: Synchronize initial bundle with 3 setups to cloud" << std::endl;
	sm.Init(settings);
	WaitForStatus(Sync::SyncState::InProgress);
	WaitForStatus(Sync::SyncState::Completed);
	sm.WaitForQueues();

	// Verify links
	{
		auto cachedBundle = std::dynamic_pointer_cast<Cloud::Model::CloudBundle>(cache.LookUpByRemoteId(bundle->GetOwnedRemoteId()));
		ASSERT_TRUE(cachedBundle);
		auto links = cachedBundle->GetLinks();
		ASSERT_EQ(links.size(), 4);
		ASSERT_EQ(cachedBundle->GetSetupIds().size(), 4);

		std::vector<Cloud::Model::CloudSetup::Ptr> cachedSetups;
		for (auto &cachedSetupId : cachedBundle->GetSetupIds())
		{
			auto cachedSetup = std::dynamic_pointer_cast<Cloud::Model::CloudSetup>(cache.LookUp(cachedSetupId));
			ASSERT_NE(cachedSetup, nullptr);
			EXPECT_EQ(cachedSetup->GetParentBundleId(), cachedBundle->GetLocalId());

			cachedSetups.push_back(cachedSetup);
		}

		std::unordered_map<Base::Uuid, int> repeatCount;

		for (const auto &link : links)
		{
			repeatCount[link.m_setupFrom] += 1;
			repeatCount[link.m_setupTo] += 1;
		}

		EXPECT_EQ(repeatCount.size(), 4);
		EXPECT_EQ(repeatCount[cachedSetups[0]->GetOriginalId()], 2); 
		EXPECT_EQ(repeatCount[cachedSetups[1]->GetOriginalId()], 2); 
		EXPECT_EQ(repeatCount[cachedSetups[2]->GetOriginalId()], 2); 
		EXPECT_EQ(repeatCount[cachedSetups[3]->GetOriginalId()], 2); 
	}
}

// Verifies that a bundle with a link whose parameters changed (quality, offset, linkType, locked)
// is synchronized to the cloud after the change
TEST_F(SynchronizationFrameworkTest, TestLinkParameterChangeTriggersSync)
{
	auto &framework = SynchronizationFramework::GetInstance();
	auto &sm = framework.GetSyncManager();
	auto &cache = framework.GetCacheManager();
	auto settings = Sync::SyncSettings::Create();

	auto setup1 = CreateSetup("Setup 001");
	auto scan1 = CreateScan(setup1->GetLocalId());
	setup1->AddScan(scan1->GetLocalId());
	auto setup2 = CreateSetup("Setup 002");
	auto scan2 = CreateScan(setup2->GetLocalId());
	setup2->AddScan(scan2->GetLocalId());

	auto job = std::static_pointer_cast<Cloud::Model::CloudJob>(cache.LookUp(cloudJobId));
	ASSERT_TRUE(job);

	auto bundle = CreateBundle("Bundle 001");
	bundle->AddSetup(setup1->GetLocalId());
	bundle->AddSetup(setup2->GetLocalId());
	auto link = CreateLink(setup1->GetOwnedRemoteId(), setup2->GetOwnedRemoteId());
	bundle->AddLink(link);
	job->AddBundle(bundle->GetLocalId());
	job->SetModificationTime(GetTimestamp());

	sm.Init(settings);
	WaitForStatus(Sync::SyncState::Completed);
	{
		::Test::Helpers::CacheLocker locker(true);
		sm.UpdateObject(job);
		sm.UpdateObject(setup1);
		sm.UpdateObject(setup2);
		sm.UpdateObject(scan1);
		sm.UpdateObject(scan2);
		sm.UpdateObject(bundle);
	}
	sm.NotifyDataModified();
	WaitForStatus(Sync::SyncState::InProgress);
	WaitForStatus(Sync::SyncState::Completed);
	sm.WaitForQueues();

	auto cachedBundle = std::dynamic_pointer_cast<Cloud::Model::CloudBundle>(cache.LookUpByRemoteId(bundle->GetOwnedRemoteId()));
	ASSERT_TRUE(cachedBundle);

	// Load the uploaded bundle from cloud, verify initial parameters
	{
		auto loadedBundle = Cloud::Model::CloudBundle::Load(cachedBundle->GetId());
		ASSERT_TRUE(loadedBundle);
		const auto &links = loadedBundle->GetLinks();
		ASSERT_EQ(links.size(), 1);
		EXPECT_EQ(links[0].m_quality, 1.0);
		EXPECT_FALSE(links[0].m_locked);
		EXPECT_EQ(links[0].m_linkType, Cloud::Model::CloudBundle::Link::Type::ICPChecked);
		EXPECT_EQ(links[0].m_offset, Helpers::Math::Matrix4d{1.0});
	}

	// Modify link parameters
	{
		Cloud::Model::CloudBundle::Link changedLink = cachedBundle->GetLinks()[0];
		changedLink.m_quality = 0.5;
		changedLink.m_locked = true;
		changedLink.m_linkType = Cloud::Model::CloudBundle::Link::Type::Manual;
		changedLink.m_offset = Helpers::Math::Matrix4d{2.0};

		cachedBundle->ClearLinks();
		cachedBundle->AddLink(changedLink);
		cachedBundle->SetModificationTime(GetTimestamp());

		::Test::Helpers::CacheLocker locker(true);
		sm.UpdateObject(cachedBundle);
	}

	sm.NotifyDataModified();
	WaitForStatus(Sync::SyncState::InProgress);
	WaitForStatus(Sync::SyncState::Completed);
	sm.WaitForQueues();
	sm.DeInit();
	WaitForStatus(Sync::SyncState::NotStarted);

	cachedBundle = std::dynamic_pointer_cast<Cloud::Model::CloudBundle>(cache.LookUpByRemoteId(bundle->GetOwnedRemoteId()));
	ASSERT_TRUE(cachedBundle);

	// Re-load from cloud and verify the changed parameters were persisted
	{
		auto loadedBundle = Cloud::Model::CloudBundle::Load(cachedBundle->GetId());
		ASSERT_TRUE(loadedBundle);
		const auto &links = loadedBundle->GetLinks();
		ASSERT_EQ(links.size(), 1);
		EXPECT_EQ(links[0].m_quality, 0.5);
		EXPECT_TRUE(links[0].m_locked);
		EXPECT_EQ(links[0].m_linkType, Cloud::Model::CloudBundle::Link::Type::Manual);
		EXPECT_EQ(links[0].m_offset, Helpers::Math::Matrix4d{2.0});
	}
}

TEST_F(SynchronizationFrameworkTest, TestControlPointSynchronizationFromLocalToCloud)
{
	auto settings = Sync::SyncSettings::Create();
	auto &framework = SynchronizationFramework::GetInstance();
	auto &sm = framework.GetSyncManager();
	auto &cache = framework.GetCacheManager();

	auto job = std::static_pointer_cast<Cloud::Model::CloudJob>(cache.LookUp(cloudJobId));
	ASSERT_NE(job, nullptr);

	const auto controlPointId1 = Base::Uuid::Random();
	const auto controlPointId2 = Base::Uuid::Random();

	std::vector<Cloud::Model::ControlPointData> controlPoints
	{
		Cloud::Model::ControlPointData
		{
			.m_id = controlPointId1,
			.m_position = Helpers::Math::Vector3d{ 10.0, 20.0, 30.0 },
			.m_name = "Control Point 1"
		},
		Cloud::Model::ControlPointData
		{
			.m_id = controlPointId2,
			.m_position = Helpers::Math::Vector3d{ 40.0, 50.0, 60.0 },
			.m_name = "Control Point 2"
		}
	};

	job->SetControlPoints(controlPoints);
	job->SetModificationTime(GetTimestamp());

	{
		::Test::Helpers::CacheLocker locker(true);
		sm.UpdateObject(job);
	}

	// Synchronize to cloud
	sm.Init(settings);
	WaitForStatus(Sync::SyncState::InProgress);
	WaitForStatus(Sync::SyncState::Completed);
	sm.WaitForQueues();
	sm.DeInit();
	WaitForStatus(Sync::SyncState::NotStarted);

	// Verify control points were synchronized
	auto loadedJob = std::static_pointer_cast<Cloud::Model::CloudJob>(cache.LookUp(cloudJobId));
	ASSERT_NE(loadedJob, nullptr);

	const auto &syncedControlPoints = loadedJob->GetControlPoints();
	ASSERT_EQ(syncedControlPoints.size(), 2);

	EXPECT_TRUE(std::any_of(syncedControlPoints.begin(), syncedControlPoints.end(),
		[&](const auto &controlPoint) { return controlPoint.m_id == controlPointId1; }));
	EXPECT_TRUE(std::any_of(syncedControlPoints.begin(), syncedControlPoints.end(),
		[&](const auto &controlPoint) { return controlPoint.m_id == controlPointId2; }));
}

TEST_F(SynchronizationFrameworkTest, TestControlPointSynchronizationFromCloudToLocal)
{
	auto settings = Sync::SyncSettings::Create();
	auto &framework = SynchronizationFramework::GetInstance();
	auto &sm = framework.GetSyncManager();
	auto &cache = framework.GetCacheManager();

	auto job = std::static_pointer_cast<Cloud::Model::CloudJob>(cache.LookUp(cloudJobId));
	ASSERT_NE(job, nullptr);

	const auto controlPointId1 = Base::Uuid::Random();
	const auto controlPointId2 = Base::Uuid::Random();
	const auto controlPointId3 = Base::Uuid::Random();

	std::vector<Cloud::Model::ControlPointData> controlPoints
	{
		Cloud::Model::ControlPointData{
			.m_id = controlPointId1,
			.m_position = Helpers::Math::Vector3d{ 100.0, 200.0, 300.0 },
			.m_name = "Cloud Control Point 1"
		},
		Cloud::Model::ControlPointData{
			.m_id = controlPointId2,
			.m_position = Helpers::Math::Vector3d{ 400.0, 500.0, 600.0 },
			.m_name = "Cloud Control Point 2"
		},
		Cloud::Model::ControlPointData{
			.m_id = controlPointId3,
			.m_position = Helpers::Math::Vector3d{ 700.0, 800.0, 900.0 },
			.m_name = "Cloud Control Point 3"
		}
	};

	job->SetControlPoints(controlPoints);
	job->SetModificationTime(GetTimestamp());

	{
		::Test::Helpers::CacheLocker locker(true);
		sm.UpdateObject(job);
	}

	// First sync to cloud
	sm.Init(settings);
	WaitForStatus(Sync::SyncState::InProgress);
	WaitForStatus(Sync::SyncState::Completed);
	sm.WaitForQueues();
	sm.DeInit();
	WaitForStatus(Sync::SyncState::NotStarted);

	// Clear local cache to simulate cloud-to-local sync
	OpenProject();

	// Sync from cloud to local
	sm.Init(settings);
	WaitForStatus(Sync::SyncState::InProgress);
	WaitForStatus(Sync::SyncState::Completed);
	sm.WaitForQueues();
	sm.DeInit();
	WaitForStatus(Sync::SyncState::NotStarted);

	// Verify control points were synchronized from cloud
	auto loadedJob = std::static_pointer_cast<Cloud::Model::CloudJob>(cache.LookUp(cloudJobId));
	ASSERT_NE(loadedJob, nullptr);

	const auto &syncedControlPoints = loadedJob->GetControlPoints();
	ASSERT_EQ(syncedControlPoints.size(), 3);

	EXPECT_TRUE(std::any_of(syncedControlPoints.begin(), syncedControlPoints.end(),
		[&](const auto &controlPoint) { return controlPoint.m_id == controlPointId1; }));
	EXPECT_TRUE(std::any_of(syncedControlPoints.begin(), syncedControlPoints.end(),
		[&](const auto &controlPoint) { return controlPoint.m_id == controlPointId2; }));
	EXPECT_TRUE(std::any_of(syncedControlPoints.begin(), syncedControlPoints.end(),
		[&](const auto &controlPoint) { return controlPoint.m_id == controlPointId3; }));
}

TEST_F(SynchronizationFrameworkTest, TestControlPointRemoveUsingSet)
{
	auto settings = Sync::SyncSettings::Create();
	auto &framework = SynchronizationFramework::GetInstance();
	auto &sm = framework.GetSyncManager();
	auto &cache = framework.GetCacheManager();

	auto job = std::static_pointer_cast<Cloud::Model::CloudJob>(cache.LookUp(cloudJobId));
	ASSERT_NE(job, nullptr);

	const auto controlPointId1 = Base::Uuid::Random();
	const auto controlPointId2 = Base::Uuid::Random();
	const auto controlPointId3 = Base::Uuid::Random();

	std::vector<Cloud::Model::ControlPointData> initialControlPoints
	{
		Cloud::Model::ControlPointData
		{
			.m_id = controlPointId1,
			.m_position = Helpers::Math::Vector3d{ 10.0, 20.0, 30.0 },
			.m_name = "Control Point 1"
		},
		Cloud::Model::ControlPointData
		{
			.m_id = controlPointId2,
			.m_position = Helpers::Math::Vector3d{ 40.0, 50.0, 60.0 },
			.m_name = "Control Point 2"
		},
		Cloud::Model::ControlPointData
		{
			.m_id = controlPointId3,
			.m_position = Helpers::Math::Vector3d{ 70.0, 80.0, 90.0 },
			.m_name = "Control Point 3"
		}
	};

	job->SetControlPoints(initialControlPoints);
	job->SetModificationTime(GetTimestamp());

	{
		::Test::Helpers::CacheLocker locker(true);
		sm.UpdateObject(job);
	}

	sm.Init(settings);
	WaitForStatus(Sync::SyncState::InProgress);
	WaitForStatus(Sync::SyncState::Completed);
	sm.WaitForQueues();
	sm.DeInit();
	WaitForStatus(Sync::SyncState::NotStarted);

	job = std::static_pointer_cast<Cloud::Model::CloudJob>(cache.LookUp(cloudJobId));
	ASSERT_NE(job, nullptr);
	EXPECT_TRUE(job->GetControlPointDeferredRemove().empty());
	EXPECT_EQ(job->GetControlPoints().size(), 3);

	{
		auto controlPoints = job->GetControlPoints();
		controlPoints.erase(std::remove_if(controlPoints.begin(), controlPoints.end(),
			[&](const auto &controlPoint) { return controlPoint.m_id == controlPointId2; }), controlPoints.end());

		job->SetControlPoints(controlPoints);
		EXPECT_EQ(job->GetControlPoints().size(), 2);
		EXPECT_EQ(job->GetControlPointDeferredRemove().size(), 1);
		EXPECT_TRUE(job->GetControlPointDeferredRemove().contains(controlPointId2));
	}

	{
		auto &controlPoints = job->GetControlPoints();
		EXPECT_TRUE(std::find_if(controlPoints.begin(), controlPoints.end(),
			[&](const auto &controlPoint) { return controlPoint.m_id == controlPointId1; }) != controlPoints.end());
		EXPECT_TRUE(std::find_if(controlPoints.begin(), controlPoints.end(),
			[&](const auto &controlPoint) { return controlPoint.m_id == controlPointId2; }) == controlPoints.end());
		EXPECT_TRUE(std::find_if(controlPoints.begin(), controlPoints.end(),
			[&](const auto &controlPoint) { return controlPoint.m_id == controlPointId3; }) != controlPoints.end());
	}

	job->SetModificationTime(GetTimestamp());

	{
		::Test::Helpers::CacheLocker locker(true);
		sm.UpdateObject(job);
	}

	sm.Init(settings);
	WaitForStatus(Sync::SyncState::InProgress);
	WaitForStatus(Sync::SyncState::Completed);
	sm.WaitForQueues();
	sm.DeInit();
	WaitForStatus(Sync::SyncState::NotStarted);

	job = std::static_pointer_cast<Cloud::Model::CloudJob>(cache.LookUp(cloudJobId));
	ASSERT_NE(job, nullptr);
	EXPECT_TRUE(job->GetControlPointDeferredRemove().empty());
	EXPECT_EQ(job->GetControlPoints().size(), 2);

	auto cloudJob = Cloud::Model::CloudJob::Load(cloudJobId);
	ASSERT_NE(cloudJob, nullptr);
	EXPECT_EQ(cloudJob->GetControlPoints().size(), 2);

	const auto &cloudControlPoints = cloudJob->GetControlPoints();
	EXPECT_TRUE(std::find_if(cloudControlPoints.begin(), cloudControlPoints.end(),
		[&](const auto &controlPoint) { return controlPoint.m_id == controlPointId1; }) != cloudControlPoints.end());
	EXPECT_TRUE(std::find_if(cloudControlPoints.begin(), cloudControlPoints.end(),
		[&](const auto &controlPoint) { return controlPoint.m_id == controlPointId2; }) == cloudControlPoints.end());
	EXPECT_TRUE(std::find_if(cloudControlPoints.begin(), cloudControlPoints.end(),
		[&](const auto &controlPoint) { return controlPoint.m_id == controlPointId3; }) != cloudControlPoints.end());

	sm.Init(settings);
	WaitForStatus(Sync::SyncState::InProgress);
	WaitForStatus(Sync::SyncState::Completed);
	sm.WaitForQueues();
	sm.DeInit();
	WaitForStatus(Sync::SyncState::NotStarted);

	job = std::static_pointer_cast<Cloud::Model::CloudJob>(cache.LookUp(cloudJobId));
	EXPECT_EQ(job->GetControlPoints().size(), 2);

	job->SetControlPoints({});
	EXPECT_TRUE(job->GetControlPoints().empty());

	job->SetModificationTime(GetTimestamp());

	{
		::Test::Helpers::CacheLocker locker(true);
		sm.UpdateObject(job);
	}

	sm.Init(settings);
	WaitForStatus(Sync::SyncState::InProgress);
	WaitForStatus(Sync::SyncState::Completed);
	sm.WaitForQueues();
	sm.DeInit();
	WaitForStatus(Sync::SyncState::NotStarted);

	cloudJob = Cloud::Model::CloudJob::Load(cloudJobId);
	ASSERT_NE(cloudJob, nullptr);
	EXPECT_TRUE(cloudJob->GetControlPoints().empty());
}

TEST_F(SynchronizationFrameworkTest, TestControlPointRemove)
{
	auto settings = Sync::SyncSettings::Create();
	auto &framework = SynchronizationFramework::GetInstance();
	auto &sm = framework.GetSyncManager();
	auto &cache = framework.GetCacheManager();

	auto job = std::static_pointer_cast<Cloud::Model::CloudJob>(cache.LookUp(cloudJobId));
	ASSERT_NE(job, nullptr);

	const auto controlPointId1 = Base::Uuid::Random();
	const auto controlPointId2 = Base::Uuid::Random();
	const auto controlPointId3 = Base::Uuid::Random();

	std::vector<Cloud::Model::ControlPointData> initialControlPoints
	{
		Cloud::Model::ControlPointData
		{
			.m_id = controlPointId1,
			.m_position = Helpers::Math::Vector3d{ 10.0, 20.0, 30.0 },
			.m_name = "Control Point 1"
		},
		Cloud::Model::ControlPointData
		{
			.m_id = controlPointId2,
			.m_position = Helpers::Math::Vector3d{ 40.0, 50.0, 60.0 },
			.m_name = "Control Point 2"
		},
		Cloud::Model::ControlPointData
		{
			.m_id = controlPointId3,
			.m_position = Helpers::Math::Vector3d{ 70.0, 80.0, 90.0 },
			.m_name = "Control Point 3"
		}
	};

	job->SetControlPoints(initialControlPoints);
	job->SetModificationTime(GetTimestamp());

	{
		::Test::Helpers::CacheLocker locker(true);
		sm.UpdateObject(job);
	}

	sm.Init(settings);
	WaitForStatus(Sync::SyncState::InProgress);
	WaitForStatus(Sync::SyncState::Completed);
	sm.WaitForQueues();
	sm.DeInit();
	WaitForStatus(Sync::SyncState::NotStarted);

	job = std::static_pointer_cast<Cloud::Model::CloudJob>(cache.LookUp(cloudJobId));
	ASSERT_NE(job, nullptr);
	EXPECT_TRUE(job->GetControlPointDeferredRemove().empty());
	EXPECT_EQ(job->GetControlPoints().size(), 3);

	job->RemoveControlPoint(controlPointId2);
	EXPECT_EQ(job->GetControlPoints().size(), 2);
	EXPECT_EQ(job->GetControlPointDeferredRemove().size(), 1);
	EXPECT_TRUE(job->GetControlPointDeferredRemove().contains(controlPointId2));

	auto &controlPoints = job->GetControlPoints();
	EXPECT_TRUE(std::find_if(controlPoints.begin(), controlPoints.end(),
		[&](const auto &controlPoint) { return controlPoint.m_id == controlPointId1; }) != controlPoints.end());
	EXPECT_TRUE(std::find_if(controlPoints.begin(), controlPoints.end(),
		[&](const auto &controlPoint) { return controlPoint.m_id == controlPointId2; }) == controlPoints.end());
	EXPECT_TRUE(std::find_if(controlPoints.begin(), controlPoints.end(),
		[&](const auto &controlPoint) { return controlPoint.m_id == controlPointId3; }) != controlPoints.end());

	job->SetModificationTime(GetTimestamp());

	{
		::Test::Helpers::CacheLocker locker(true);
		sm.UpdateObject(job);
	}

	sm.Init(settings);
	WaitForStatus(Sync::SyncState::InProgress);
	WaitForStatus(Sync::SyncState::Completed);
	sm.WaitForQueues();
	sm.DeInit();
	WaitForStatus(Sync::SyncState::NotStarted);

	job = std::static_pointer_cast<Cloud::Model::CloudJob>(cache.LookUp(cloudJobId));
	ASSERT_NE(job, nullptr);
	EXPECT_TRUE(job->GetControlPointDeferredRemove().empty());
	EXPECT_EQ(job->GetControlPoints().size(), 2);

	auto cloudJob = Cloud::Model::CloudJob::Load(cloudJobId);
	ASSERT_NE(cloudJob, nullptr);
	EXPECT_EQ(cloudJob->GetControlPoints().size(), 2);

	const auto &cloudControlPoints = cloudJob->GetControlPoints();
	EXPECT_TRUE(std::find_if(cloudControlPoints.begin(), cloudControlPoints.end(),
		[&](const auto &controlPoint) { return controlPoint.m_id == controlPointId1; }) != cloudControlPoints.end());
	EXPECT_TRUE(std::find_if(cloudControlPoints.begin(), cloudControlPoints.end(),
		[&](const auto &controlPoint) { return controlPoint.m_id == controlPointId2; }) == cloudControlPoints.end());
	EXPECT_TRUE(std::find_if(cloudControlPoints.begin(), cloudControlPoints.end(),
		[&](const auto &controlPoint) { return controlPoint.m_id == controlPointId3; }) != cloudControlPoints.end());

	sm.Init(settings);
	WaitForStatus(Sync::SyncState::InProgress);
	WaitForStatus(Sync::SyncState::Completed);
	sm.WaitForQueues();
	sm.DeInit();
	WaitForStatus(Sync::SyncState::NotStarted);

	job = std::static_pointer_cast<Cloud::Model::CloudJob>(cache.LookUp(cloudJobId));
	EXPECT_EQ(job->GetControlPoints().size(), 2);

	job->RemoveControlPoint(controlPointId1);
	job->RemoveControlPoint(controlPointId2);
	job->RemoveControlPoint(controlPointId3);
	EXPECT_TRUE(job->GetControlPoints().empty());

	job->SetModificationTime(GetTimestamp());

	{
		::Test::Helpers::CacheLocker locker(true);
		sm.UpdateObject(job);
	}

	sm.Init(settings);
	WaitForStatus(Sync::SyncState::InProgress);
	WaitForStatus(Sync::SyncState::Completed);
	sm.WaitForQueues();
	sm.DeInit();
	WaitForStatus(Sync::SyncState::NotStarted);

	cloudJob = Cloud::Model::CloudJob::Load(cloudJobId);
	ASSERT_NE(cloudJob, nullptr);
	EXPECT_TRUE(cloudJob->GetControlPoints().empty());
}

TEST_F(SynchronizationFrameworkTest, TestControlPointMerge)
{
	auto settings = Sync::SyncSettings::Create();
	auto &framework = SynchronizationFramework::GetInstance();
	auto &sm = framework.GetSyncManager();
	auto &cache = framework.GetCacheManager();

	auto job = std::static_pointer_cast<Cloud::Model::CloudJob>(cache.LookUp(cloudJobId));
	ASSERT_NE(job, nullptr);

	// STEP 1: Create initial baseline job and sync to cloud
	std::vector<Cloud::Model::ControlPointData> initialControlPoints
	{
		Cloud::Model::ControlPointData
		{
			.m_id = Base::Uuid::Random(),
			.m_position = Helpers::Math::Vector3d{ 0.0, 0.0, 0.0 },
			.m_name = "Initial Control Point"
		}
	};

	const auto initialControlPointId = initialControlPoints[0].m_id;
	job->SetControlPoints(initialControlPoints);
	job->SetModificationTime(GetTimestamp());

	{
		::Test::Helpers::CacheLocker locker(true);
		sm.UpdateObject(job);
	}

	sm.Init(settings);
	WaitForStatus(Sync::SyncState::InProgress);
	WaitForStatus(Sync::SyncState::Completed);
	sm.WaitForQueues();
	sm.DeInit();
	WaitForStatus(Sync::SyncState::NotStarted);

	// STEP 2: Simulate Client A syncing control points by modifying cloud directly
	const auto controlPointA1 = Base::Uuid::Random();
	const auto controlPointA2 = Base::Uuid::Random();

	{
		auto cloudJob = Cloud::Model::CloudJob::Load(cloudJobId);
		ASSERT_NE(cloudJob, nullptr);
		
		auto cloudControlPoints = cloudJob->GetControlPoints();
		cloudControlPoints.push_back(Cloud::Model::ControlPointData
		{
			.m_id = controlPointA1,
			.m_position = Helpers::Math::Vector3d{ 10.0, 20.0, 30.0 },
			.m_name = "Client A Control Point 1"
		});
		cloudControlPoints.push_back(Cloud::Model::ControlPointData
		{
			.m_id = controlPointA2,
			.m_position = Helpers::Math::Vector3d{ 40.0, 50.0, 60.0 },
			.m_name = "Client A Control Point 2"
		});
		cloudJob->SetControlPoints(std::move(cloudControlPoints));
		cloudJob->SetModificationTime(GetTimestamp());
		ASSERT_TRUE(cloudJob->Store());
	}

	// STEP 3: Simulate Client B - adds control points locally without syncing first
	const auto controlPointB1 = Base::Uuid::Random();
	const auto controlPointB2 = Base::Uuid::Random();

	{
		job = std::static_pointer_cast<Cloud::Model::CloudJob>(cache.LookUp(cloudJobId));
		ASSERT_NE(job, nullptr);

		auto clientBControlPoints = job->GetControlPoints();
		ASSERT_EQ(clientBControlPoints.size(), 1);

		clientBControlPoints.push_back(Cloud::Model::ControlPointData
		{
			.m_id = controlPointB1,
			.m_position = Helpers::Math::Vector3d{ 100.0, 200.0, 300.0 },
			.m_name = "Client B Control Point 1"
		});
		clientBControlPoints.push_back(Cloud::Model::ControlPointData
		{
			.m_id = controlPointB2,
			.m_position = Helpers::Math::Vector3d{ 400.0, 500.0, 600.0 },
			.m_name = "Client B Control Point 2"
		});
		job->SetControlPoints(std::move(clientBControlPoints));
		job->SetModificationTime(GetTimestamp());

		{
			::Test::Helpers::CacheLocker locker(true);
			sm.UpdateObject(job);
		}
	}

	// STEP 4: Client B syncs
	sm.Init(settings);
	WaitForStatus(Sync::SyncState::InProgress);
	WaitForStatus(Sync::SyncState::Completed);
	sm.WaitForQueues();
	sm.DeInit();
	WaitForStatus(Sync::SyncState::NotStarted);

	// STEP 5: Verify all control points are present
	job = std::static_pointer_cast<Cloud::Model::CloudJob>(cache.LookUp(cloudJobId));
	ASSERT_NE(job, nullptr);

	const auto &finalControlPoints = job->GetControlPoints();

	// Should have all 5 control points: Initial + A1 + A2 + B1 + B2
	EXPECT_EQ(finalControlPoints.size(), 5);

	// Verify initial control point is present
	EXPECT_TRUE(std::any_of(finalControlPoints.begin(), finalControlPoints.end(),
		[&](const auto &controlPoint) { return controlPoint.m_id == initialControlPointId; }));

	// Verify Client A's control points are present
	EXPECT_TRUE(std::any_of(finalControlPoints.begin(), finalControlPoints.end(),
		[&](const auto &controlPoint) { return controlPoint.m_id == controlPointA1; }));
	EXPECT_TRUE(std::any_of(finalControlPoints.begin(), finalControlPoints.end(),
		[&](const auto &controlPoint) { return controlPoint.m_id == controlPointA2; }));

	// Verify Client B's control points are present
	EXPECT_TRUE(std::any_of(finalControlPoints.begin(), finalControlPoints.end(),
		[&](const auto &controlPoint) { return controlPoint.m_id == controlPointB1; }));
	EXPECT_TRUE(std::any_of(finalControlPoints.begin(), finalControlPoints.end(),
		[&](const auto &controlPoint) { return controlPoint.m_id == controlPointB2; }));

	// Verify control point names are correct
	auto controlPointA1It = std::find_if(finalControlPoints.begin(), finalControlPoints.end(),
		[&](const auto &controlPoint) { return controlPoint.m_id == controlPointA1; });
	ASSERT_NE(controlPointA1It, finalControlPoints.end());
	EXPECT_EQ(controlPointA1It->m_name, "Client A Control Point 1");

	auto controlPointB1It = std::find_if(finalControlPoints.begin(), finalControlPoints.end(),
		[&](const auto &controlPoint) { return controlPoint.m_id == controlPointB1; });
	ASSERT_NE(controlPointB1It, finalControlPoints.end());
	EXPECT_EQ(controlPointB1It->m_name, "Client B Control Point 1");
}

TEST_F(SynchronizationFrameworkTest, TestTargetRemoveUsingSet)
{
	auto settings = Sync::SyncSettings::Create();
	auto &framework = SynchronizationFramework::GetInstance();
	auto &sm = framework.GetSyncManager();
	auto &cache = framework.GetCacheManager();

	auto job = std::static_pointer_cast<Cloud::Model::CloudJob>(cache.LookUp(cloudJobId));
	ASSERT_NE(job, nullptr);

	auto setup = CreateSetup("Setup With Targets For Test");
	auto scan = CreateScan(setup->GetLocalId());
	setup->AddScan(scan->GetLocalId());

	const auto targetId1 = Base::Uuid::Random();
	const auto targetId2 = Base::Uuid::Random();
	const auto targetId3 = Base::Uuid::Random();

	std::unordered_map<Base::Uuid, Cloud::Model::TargetData> targets
	{
		{
			targetId1,
			Cloud::Model::TargetData
			{
				.m_name = "Target 1",
				.m_controlPointId = Base::Uuid::Null(),
			}
		},
		{
			targetId2,
			Cloud::Model::TargetData
			{
				.m_name = "Target 2",
				.m_controlPointId = Base::Uuid::Null()
			}
		},
		{
			targetId3,
			Cloud::Model::TargetData
			{
				.m_name = "Target 3",
				.m_controlPointId = Base::Uuid::Null()
			}
		}
	};

	setup->SetTargets(std::move(targets));
	setup->SetModificationTime(GetTimestamp());

	job->AddSetup(setup->GetLocalId());
	job->SetModificationTime(GetTimestamp());

	{
		::Test::Helpers::CacheLocker locker(true);
		sm.UpdateObject(job);
		sm.UpdateObject(setup);
		sm.UpdateObject(scan);
	}

	sm.Init(settings);
	WaitForStatus(Sync::SyncState::InProgress);
	WaitForStatus(Sync::SyncState::Completed);
	sm.WaitForQueues();
	sm.DeInit();
	WaitForStatus(Sync::SyncState::NotStarted);

	auto loadedSetup = std::static_pointer_cast<Cloud::Model::CloudSetup>(
		cache.LookUpByRemoteId(setup->GetOwnedRemoteId()));

	ASSERT_NE(loadedSetup, nullptr);
	ASSERT_EQ(loadedSetup->GetTargets().size(), 3);

	{
		auto cloudSetup = Cloud::Model::CloudSetup::Load(loadedSetup->GetId());
		ASSERT_NE(cloudSetup, nullptr);

		auto modifiedTargets = cloudSetup->GetTargets();
		modifiedTargets.erase(targetId1);
		modifiedTargets.erase(targetId2);

		cloudSetup->SetTargets(std::move(modifiedTargets));
		cloudSetup->SetModificationTime(GetTimestamp());
		ASSERT_TRUE(cloudSetup->Store());
	}

	sm.Init(settings);
	WaitForStatus(Sync::SyncState::InProgress);
	WaitForStatus(Sync::SyncState::Completed);
	sm.WaitForQueues();
	sm.DeInit();
	WaitForStatus(Sync::SyncState::NotStarted);

	// Verify setup has only 1 target (target 3) after cloud sync
	// Verify job control points are properly cleaned up:
	//   - control point 1 removed
	//   - control point 2 removed
	//   - control point 3 remains
	{
		job = std::static_pointer_cast<Cloud::Model::CloudJob>(
			cache.LookUp(cloudJobId));

		ASSERT_NE(job, nullptr);
		ASSERT_EQ(job->GetSetupIds().size(), 1);

		setup = std::static_pointer_cast<Cloud::Model::CloudSetup>(
			cache.LookUp(job->GetSetupIds().front()));

		ASSERT_NE(setup, nullptr);

		const auto &targets = setup->GetTargets();
		EXPECT_EQ(targets.size(), 1);
		EXPECT_FALSE(targets.contains(targetId1));
		EXPECT_FALSE(targets.contains(targetId2));
		EXPECT_TRUE(targets.contains(targetId3));
		EXPECT_EQ(targets.at(targetId3).m_controlPointId, Base::Uuid::Null());

		setup->SetTargets({});
		setup->SetModificationTime(GetTimestamp());
		ASSERT_TRUE(setup->Store());
	}

	sm.Init(settings);
	WaitForStatus(Sync::SyncState::InProgress);
	WaitForStatus(Sync::SyncState::Completed);
	sm.WaitForQueues();
	sm.DeInit();
	WaitForStatus(Sync::SyncState::NotStarted);

	job = std::static_pointer_cast<Cloud::Model::CloudJob>(
		cache.LookUp(cloudJobId));

	ASSERT_NE(job, nullptr);
	ASSERT_EQ(job->GetSetupIds().size(), 1);

	setup = std::static_pointer_cast<Cloud::Model::CloudSetup>(
		cache.LookUp(job->GetSetupIds().front()));

	ASSERT_NE(setup, nullptr);
	EXPECT_TRUE(setup->GetTargets().empty());
}

TEST_F(SynchronizationFrameworkTest, TestTargetRemove)
{
	auto settings = Sync::SyncSettings::Create();
	auto &framework = SynchronizationFramework::GetInstance();
	auto &sm = framework.GetSyncManager();
	auto &cache = framework.GetCacheManager();

	auto job = std::static_pointer_cast<Cloud::Model::CloudJob>(cache.LookUp(cloudJobId));
	ASSERT_NE(job, nullptr);

	auto setup = CreateSetup("Setup With Targets");
	auto scan = CreateScan(setup->GetLocalId());
	setup->AddScan(scan->GetLocalId());

	const auto targetId1 = Base::Uuid::Random();
	const auto targetId2 = Base::Uuid::Random();
	const auto targetId3 = Base::Uuid::Random();

	std::unordered_map<Base::Uuid, Cloud::Model::TargetData> initialTargets
	{
		{
			targetId1,
			Cloud::Model::TargetData
			{
				.m_name = "Target 1",
				.m_controlPointId = Base::Uuid::Null()
			}
		},
		{
			targetId2,
			Cloud::Model::TargetData
			{
				.m_name = "Target 2",
				.m_controlPointId = Base::Uuid::Null()
			}
		},
		{
			targetId3,
			Cloud::Model::TargetData
			{
				.m_name = "Target 3",
				.m_controlPointId = Base::Uuid::Null()
			}
		}
	};

	setup->SetTargets(std::move(initialTargets));
	setup->SetModificationTime(GetTimestamp());
	job->AddSetup(setup->GetLocalId());
	job->SetModificationTime(GetTimestamp());

	{
		::Test::Helpers::CacheLocker locker(true);
		sm.UpdateObject(job);
		sm.UpdateObject(setup);
		sm.UpdateObject(scan);
	}

	sm.Init(settings);
	WaitForStatus(Sync::SyncState::InProgress);
	WaitForStatus(Sync::SyncState::Completed);
	sm.WaitForQueues();
	sm.DeInit();
	WaitForStatus(Sync::SyncState::NotStarted);

	setup = std::static_pointer_cast<Cloud::Model::CloudSetup>(
		cache.LookUpByRemoteId(setup->GetOwnedRemoteId()));
	ASSERT_NE(setup, nullptr);
	EXPECT_EQ(setup->GetTargets().size(), 3);

	setup->RemoveTarget(targetId2);
	EXPECT_EQ(setup->GetTargets().size(), 2);

	const auto &targets = setup->GetTargets();
	EXPECT_TRUE(targets.contains(targetId1));
	EXPECT_FALSE(targets.contains(targetId2));
	EXPECT_TRUE(targets.contains(targetId3));

	setup->SetModificationTime(GetTimestamp());

	{
		::Test::Helpers::CacheLocker locker(true);
		sm.UpdateObject(setup);
	}

	sm.Init(settings);
	WaitForStatus(Sync::SyncState::InProgress);
	WaitForStatus(Sync::SyncState::Completed);
	sm.WaitForQueues();
	sm.DeInit();
	WaitForStatus(Sync::SyncState::NotStarted);

	setup = std::static_pointer_cast<Cloud::Model::CloudSetup>(
		cache.LookUpByRemoteId(setup->GetOwnedRemoteId()));
	ASSERT_NE(setup, nullptr);
	EXPECT_EQ(setup->GetTargets().size(), 2);

	{
		const auto &finalTargets = setup->GetTargets();
		EXPECT_TRUE(finalTargets.contains(targetId1));
		EXPECT_FALSE(finalTargets.contains(targetId2));
		EXPECT_TRUE(finalTargets.contains(targetId3));
	}

	setup->RemoveTarget(targetId1);
	setup->RemoveTarget(targetId2);
	setup->RemoveTarget(targetId3);

	setup->SetModificationTime(GetTimestamp());

	{
		::Test::Helpers::CacheLocker locker(true);
		sm.UpdateObject(setup);
	}

	sm.Init(settings);
	WaitForStatus(Sync::SyncState::InProgress);
	WaitForStatus(Sync::SyncState::Completed);
	sm.WaitForQueues();
	sm.DeInit();
	WaitForStatus(Sync::SyncState::NotStarted);

	setup = std::static_pointer_cast<Cloud::Model::CloudSetup>(
		cache.LookUpByRemoteId(setup->GetOwnedRemoteId()));
	ASSERT_NE(setup, nullptr);
	EXPECT_TRUE(setup->GetTargets().empty());

	{
		const auto &finalTargets = setup->GetTargets();
		EXPECT_FALSE(finalTargets.contains(targetId1));
		EXPECT_FALSE(finalTargets.contains(targetId2));
		EXPECT_FALSE(finalTargets.contains(targetId3));
	}
}

TEST_F(SynchronizationFrameworkTest, TestTargetLastWriteWinsLocalWins)
{
	auto settings = Sync::SyncSettings::Create();
	auto &framework = SynchronizationFramework::GetInstance();
	auto &sm = framework.GetSyncManager();
	auto &cache = framework.GetCacheManager();

	auto job = std::static_pointer_cast<Cloud::Model::CloudJob>(cache.LookUp(cloudJobId));
	ASSERT_NE(job, nullptr);

	auto setup = CreateSetup("Conflict Setup Local Wins");
	auto scan = CreateScan(setup->GetLocalId());
	setup->AddScan(scan->GetLocalId());

	const auto targetIdA = Base::Uuid::Random();
	const auto targetIdB = Base::Uuid::Random();

	setup->SetTargets({
		{ targetIdA, Cloud::Model::TargetData{ .m_name = "Target A" } },
		{ targetIdB, Cloud::Model::TargetData{ .m_name = "Target B" } }
	});
	setup->SetModificationTime(GetTimestamp());
	job->AddSetup(setup->GetLocalId());
	job->SetModificationTime(GetTimestamp());

	{
		::Test::Helpers::CacheLocker locker(true);
		sm.UpdateObject(job);
		sm.UpdateObject(setup);
		sm.UpdateObject(scan);
	}

	sm.Init(settings);
	WaitForStatus(Sync::SyncState::InProgress);
	WaitForStatus(Sync::SyncState::Completed);
	sm.WaitForQueues();
	sm.DeInit();
	WaitForStatus(Sync::SyncState::NotStarted);

	auto loadedSetup = std::static_pointer_cast<Cloud::Model::CloudSetup>(
		cache.LookUpByRemoteId(setup->GetOwnedRemoteId()));
	ASSERT_NE(loadedSetup, nullptr);
	ASSERT_EQ(loadedSetup->GetTargets().size(), 2);

	const auto localOnlyTargetId = Base::Uuid::Random();

	loadedSetup->AddOrUpdateTarget(localOnlyTargetId, Cloud::Model::TargetData{ .m_name = "Local Only Target D" });
	loadedSetup->RemoveTarget(targetIdA);
	loadedSetup->SetModificationTime(GetTimestamp());

	{
		::Test::Helpers::CacheLocker locker(true);
		sm.UpdateObject(loadedSetup);
	}

	sm.Init(settings);
	WaitForStatus(Sync::SyncState::InProgress);
	WaitForStatus(Sync::SyncState::Completed);
	sm.WaitForQueues();
	sm.DeInit();
	WaitForStatus(Sync::SyncState::NotStarted);

	auto freshSetup = std::static_pointer_cast<Cloud::Model::CloudSetup>(
		cache.LookUpByRemoteId(setup->GetOwnedRemoteId()));
	ASSERT_NE(freshSetup, nullptr);

	auto finalCloudSetup = Cloud::Model::CloudSetup::Load(freshSetup->GetId());
	ASSERT_NE(finalCloudSetup, nullptr);

	const auto &cloudTargets = finalCloudSetup->GetTargets();
	EXPECT_EQ(cloudTargets.size(), 2);
	EXPECT_FALSE(cloudTargets.contains(targetIdA));
	EXPECT_TRUE(cloudTargets.contains(targetIdB));
	EXPECT_TRUE(cloudTargets.contains(localOnlyTargetId));

	const auto &localTargets = freshSetup->GetTargets();
	EXPECT_EQ(localTargets.size(), 2);
	EXPECT_FALSE(localTargets.contains(targetIdA));
	EXPECT_TRUE(localTargets.contains(targetIdB));
	EXPECT_TRUE(localTargets.contains(localOnlyTargetId));
}

TEST_F(SynchronizationFrameworkTest, TestTargetLastWriteWinsCloudWins)
{
	auto settings = Sync::SyncSettings::Create();
	auto &framework = SynchronizationFramework::GetInstance();
	auto &sm = framework.GetSyncManager();
	auto &cache = framework.GetCacheManager();

	auto job = std::static_pointer_cast<Cloud::Model::CloudJob>(cache.LookUp(cloudJobId));
	ASSERT_NE(job, nullptr);

	auto setup = CreateSetup("Conflict Setup Cloud Wins");
	auto scan = CreateScan(setup->GetLocalId());
	setup->AddScan(scan->GetLocalId());

	const auto targetIdA = Base::Uuid::Random();
	const auto targetIdB = Base::Uuid::Random();

	setup->SetTargets({
		{
			targetIdA,
			Cloud::Model::TargetData
			{
				.m_name = "Target A"
			}
		},
		{
			targetIdB,
			Cloud::Model::TargetData
			{
				.m_name = "Target B"
			}
		}
	});
	setup->SetModificationTime(GetTimestamp());
	job->AddSetup(setup->GetLocalId());
	job->SetModificationTime(GetTimestamp());

	{
		::Test::Helpers::CacheLocker locker(true);
		sm.UpdateObject(job);
		sm.UpdateObject(setup);
		sm.UpdateObject(scan);
	}

	sm.Init(settings);
	WaitForStatus(Sync::SyncState::InProgress);
	WaitForStatus(Sync::SyncState::Completed);
	sm.WaitForQueues();
	sm.DeInit();
	WaitForStatus(Sync::SyncState::NotStarted);

	auto loadedSetup = std::static_pointer_cast<Cloud::Model::CloudSetup>(
		cache.LookUpByRemoteId(setup->GetOwnedRemoteId()));
	ASSERT_NE(loadedSetup, nullptr);
	ASSERT_EQ(loadedSetup->GetTargets().size(), 2);

	const auto cloudOnlyTargetId = Base::Uuid::Random();

	{
		auto cloudSetup = Cloud::Model::CloudSetup::Load(loadedSetup->GetId());
		ASSERT_NE(cloudSetup, nullptr);

		cloudSetup->AddOrUpdateTarget(cloudOnlyTargetId, Cloud::Model::TargetData{ .m_name = "Cloud Only Target D" });
		cloudSetup->RemoveTarget(targetIdA);

		cloudSetup->SetModificationTime(GetTimestamp());
		ASSERT_TRUE(cloudSetup->Store());
	}

	OpenProject();

	sm.Init(settings);
	WaitForStatus(Sync::SyncState::InProgress);
	WaitForStatus(Sync::SyncState::Completed);
	sm.WaitForQueues();
	sm.DeInit();
	WaitForStatus(Sync::SyncState::NotStarted);

	auto finalLocalSetup = std::dynamic_pointer_cast<Cloud::Model::CloudSetup>(
		cache.LookUpByRemoteId(setup->GetOwnedRemoteId()));
	ASSERT_NE(finalLocalSetup, nullptr);

	const auto &localTargets = finalLocalSetup->GetTargets();
	EXPECT_EQ(localTargets.size(), 2);
	EXPECT_FALSE(localTargets.contains(targetIdA));
	EXPECT_TRUE(localTargets.contains(targetIdB));
	EXPECT_TRUE(localTargets.contains(cloudOnlyTargetId));
}

TEST_F(SynchronizationFrameworkTest, TestControlPointTargetSync)
{
	auto settings = Sync::SyncSettings::Create();
	auto &framework = SynchronizationFramework::GetInstance();
	auto &sm = framework.GetSyncManager();
	auto &cache = framework.GetCacheManager();

	auto job = std::static_pointer_cast<Cloud::Model::CloudJob>(cache.LookUp(cloudJobId));
	ASSERT_NE(job, nullptr);

	const auto controlPointId1 = Base::Uuid::Random();
	const auto controlPointId2 = Base::Uuid::Random();
	const auto controlPointId3 = Base::Uuid::Random();

	std::vector<Cloud::Model::ControlPointData> controlPoints
	{
		Cloud::Model::ControlPointData
		{
			.m_id = controlPointId1,
			.m_position = Helpers::Math::Vector3d{ 10.0, 20.0, 30.0 },
			.m_name = "Control Point 1"
		},
		Cloud::Model::ControlPointData
		{
			.m_id = controlPointId2,
			.m_position = Helpers::Math::Vector3d{ 40.0, 50.0, 60.0 },
			.m_name = "Control Point 2"
		},
		Cloud::Model::ControlPointData
		{
			.m_id = controlPointId3,
			.m_position = Helpers::Math::Vector3d{ 70.0, 80.0, 90.0 },
			.m_name = "Control Point 3"
		}
	};

	job->SetControlPoints(controlPoints);

	auto setup = CreateSetup("Setup With Targets For Test");
	auto scan = CreateScan(setup->GetLocalId());
	setup->AddScan(scan->GetLocalId());

	const auto targetId1 = Base::Uuid::Random();
	const auto targetId2 = Base::Uuid::Random();
	const auto targetId3 = Base::Uuid::Random();

	std::unordered_map<Base::Uuid, Cloud::Model::TargetData> targets
	{
		{
			targetId1,
			Cloud::Model::TargetData
			{
				.m_name = "Target 1",
				.m_controlPointId = controlPointId1
			}
		},
		{
			targetId2,
			Cloud::Model::TargetData
			{
				.m_name = "Target 2",
				.m_controlPointId = controlPointId2
			}
		},
		{
			targetId3,
			Cloud::Model::TargetData
			{
				.m_name = "Target 3",
				.m_controlPointId = controlPointId3
			}
		}
	};

	setup->SetTargets(std::move(targets));
	setup->SetModificationTime(GetTimestamp());

	job->AddSetup(setup->GetLocalId());
	job->SetModificationTime(GetTimestamp());

	{
		::Test::Helpers::CacheLocker locker(true);
		sm.UpdateObject(job);
		sm.UpdateObject(setup);
		sm.UpdateObject(scan);
	}

	sm.Init(settings);
	WaitForStatus(Sync::SyncState::InProgress);
	WaitForStatus(Sync::SyncState::Completed);
	sm.WaitForQueues();
	sm.DeInit();
	WaitForStatus(Sync::SyncState::NotStarted);

	job = std::static_pointer_cast<Cloud::Model::CloudJob>(cache.LookUp(cloudJobId));
	ASSERT_NE(job, nullptr);

	job->RemoveControlPoint(controlPointId2);
	job->RemoveControlPoint(controlPointId1);
	job->SetModificationTime(GetTimestamp());

	{
		::Test::Helpers::CacheLocker locker(true);
		sm.UpdateObject(job);
	}

	sm.Init(settings);
	WaitForStatus(Sync::SyncState::InProgress);
	WaitForStatus(Sync::SyncState::Completed);
	sm.WaitForQueues();
	sm.DeInit();
	WaitForStatus(Sync::SyncState::NotStarted);

	{
		job = std::static_pointer_cast<Cloud::Model::CloudJob>(
			cache.LookUp(cloudJobId));

		ASSERT_NE(job, nullptr);
		ASSERT_EQ(job->GetSetupIds().size(), 1);
		EXPECT_EQ(job->GetControlPoints()[0].m_id, controlPointId3);

		setup = std::static_pointer_cast<Cloud::Model::CloudSetup>(
			cache.LookUp(job->GetSetupIds().front()));

		ASSERT_NE(setup, nullptr);

		const auto &targets = setup->GetTargets();
		EXPECT_EQ(targets.size(), 3);

		EXPECT_TRUE(targets.find(targetId1)->second.m_controlPointId == Base::Uuid::Null());
		EXPECT_TRUE(targets.find(targetId2)->second.m_controlPointId == Base::Uuid::Null());
		EXPECT_TRUE(targets.find(targetId3)->second.m_controlPointId == controlPointId3);
	}
}
