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
#include <Cloud/Model/CloudBundle.h>
#include <Cloud/Model/CloudJob.h>
#include <Cloud/Model/CloudScan.h>
#include <Cloud/Model/CloudSetup.h>
#include <Cloud/Model/CloudTag.h>
#include <Cloud/Model/CloudTagCategory.h>
#include <Cloud/Model/CloudTagFieldLabel.h>
#include <Cloud/Model/LockNode.h>
#include <Cloud/Model/SceneRootNode.h>
#include <Cloud/Model/SceneNode.h>
#include <Cloud/Model/ThumbnailNode.h>
#include <Cloud/DownloadMultipleArtifactsStrategy.h>
#include <Cloud/DownloadMultipleAssetsStrategy.h>
#include <Cloud/SessionManager.h>
#include <Cloud/UploadDelegate.h>
#include <Cloud/UploadMultipleArtifactsStrategy.h>
#include <Cloud/UploadMultipleAssetsStrategy.h>
#include <Event/EventHandler.h>
#include <SynchronizationFramework.h>


#include <algorithm>
#include <atomic>
#include <chrono>
#include <ctime>
#include <fstream>
#include <future>
#include <gtest/gtest.h>
#include <iomanip>
#include <random>
#include <set>
#include <thread>
#include <tuple>

using namespace Hexagon::Orion;

namespace
{
	constexpr std::size_t kDefaultArtifactFileSize = 1024;
	constexpr std::size_t kLargeArtifactFileSize = 100 * 1024 * 1024;
	constexpr auto kCancelDelayBeforeCancel = std::chrono::seconds(3);
	constexpr auto kCancelWaitTimeout = std::chrono::seconds(3);
	constexpr auto kUploadWaitTimeout = std::chrono::seconds(60);
	constexpr auto kPostCancelSettleTime = std::chrono::seconds(1);
	constexpr auto kPostStartSettleTime = std::chrono::seconds(3);
	constexpr auto kPollInterval = std::chrono::milliseconds(50);
	constexpr auto kUploadPollInterval = std::chrono::milliseconds(100);

	const std::vector<std::string> kArtifactFileNames = {"validity", "range", "intensity", "color"};

	const std::vector<uint8_t> kTestImage = {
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

}

class ModelTest : public testing::Test
{
public:
	struct ArtifactData
	{
		std::filesystem::path filePath;
		Base::Uuid artifactId;
		Base::Uuid groupedAssetId;
	};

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

		testOutputPath = std::filesystem::temp_directory_path() / "OrionTest";
		if (std::filesystem::exists(testOutputPath))
		{
			ASSERT_TRUE(std::filesystem::remove_all(testOutputPath));
		}
		ASSERT_TRUE(std::filesystem::create_directories(testOutputPath));

		CSL::CloudFolder root;
		root.SetFolderType(CSL::FolderType::FolderType_Root);
		auto result = session->CreateFolder("OrionTest", root, projectFolder);
		ASSERT_EQ(result, CSL::FileUploadStatus::FileUploadStatus_UploadCompleted);

		Configuration::ConfigurationManager &cm = framework.GetConfigurationManager();
		projectId = projectFolder.GetProjectId();
		rootId = projectFolder.GetId();
		auto scene = gm.CreateScene(projectId, "Job001");
		cloudJobId = scene->GetId();
		ASSERT_NE(scene, nullptr);
		ASSERT_FALSE(scene->GetId().IsNull());
		{
			Hexagon::Orion::Test::Helpers::CacheLocker locker(false);
			framework.OpenProject(scene->GetId());
		}
		cm.SetCacheStoragePath(testOutputPath);
		cm.SetPersistentBinariesPath(testOutputPath);
		tmpfileOut = testOutputPath / "ModelTestOut" / "";
		std::filesystem::create_directory(tmpfileOut);
		tmpfileIn = testOutputPath / "ModelTestUpload.zip";
	}

	void TearDown()
	{
		auto &framework = SynchronizationFramework::GetInstance();
		auto &sm = framework.GetSessionManager();
		std::filesystem::remove_all(testOutputPath);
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
	}

	std::filesystem::path CreateArtifactTestFile(const std::string &fileName, std::size_t size = 1024, bool randomContent = false)
	{
		std::filesystem::path filePath = testOutputPath / fileName;
		std::ofstream tmpfile(filePath, std::ios::binary);
		if (randomContent)
		{
			std::mt19937 rng(std::random_device{}());
			std::uniform_int_distribution<int> dist(0, 255);
			constexpr std::size_t chunkSize = 4096;
			std::vector<char> buffer(chunkSize);
			std::size_t remaining = size;
			while (remaining > 0)
			{
				auto toWrite = std::min(remaining, chunkSize);
				for (std::size_t i = 0; i < toWrite; ++i)
				{
					buffer[i] = static_cast<char>(dist(rng));
				}
				tmpfile.write(buffer.data(), static_cast<std::streamsize>(toWrite));
				remaining -= toWrite;
			}
		}
		else
		{
			std::string tmp(size, 'b');
			tmpfile << tmp;
		}
		tmpfile.close();
		return filePath;
	}

	void OnUploadStarted()
	{
		std::cout << "Upload started" << std::endl;
	}

	void OnUploadError(const std::string &message)
	{
		std::cout << "Upload error: " << message << std::endl;
	}

	void OnUploadComplete(std::vector<Cloud::UploadDelegate::UploadedFileData> &&uploadedFiles)
	{
		const auto &uploadedFile = uploadedFiles.front();
		Base::Uuid assetId = std::get<1>(uploadedFile);
		std::cout << "Upload complete, asset id: " << assetId << std::endl;
		subfileId = assetId;
	}

	void OnArtifactUploadComplete(std::vector<Cloud::UploadDelegate::UploadedFileData> &&uploadedFiles)
	{
		for (const auto &uploadedFile : uploadedFiles)
		{
			std::string fileName = std::get<0>(uploadedFile);
			Base::Uuid artifactId = std::get<1>(uploadedFile);
			Base::Uuid groupedAssetId = std::get<2>(uploadedFile);
			uploadedArtifacts.emplace_back(ArtifactData{fileName, artifactId, groupedAssetId});
		}
	}

	void OnDownloadStarted()
	{
		std::cout << "Download started" << std::endl;
	}

	void OnDownloadError(const std::string &message)
	{
		std::cout << "Download error: " << message << std::endl;
	}

	void OnDownloadComplete(std::vector<Cloud::DownloadDelegate::DownloadedFileData> &&downloadedFiles)
	{
		auto &[fileName, assetId, groupedAssetId] = downloadedFiles.at(0);
		downloadResultPath = fileName;
	}

	void OnArtifactDownloadComplete(std::vector<Cloud::DownloadDelegate::DownloadedFileData> &&downloadedFiles)
	{
		for (const auto &[reportedPath, assetId, groupedAssetId] : downloadedFiles)
		{
			ASSERT_FALSE(assetId.IsNull());
			ASSERT_FALSE(groupedAssetId.IsNull());
			std::filesystem::path filePath(reportedPath);
			{
				if (!std::filesystem::exists(filePath))
				{
					filePath = filePath.parent_path();
					if (!std::filesystem::exists(filePath))
					{
						std::cout << "Downloaded file or folder does not exist: " << reportedPath << std::endl;
						continue;
					}
					if (std::filesystem::is_directory(filePath))
					{
						for (const auto &entry : std::filesystem::directory_iterator(filePath))
						{
							downloadedArtifacts.emplace_back(ArtifactData{entry.path(), assetId, groupedAssetId});
						}
					}
				}
				else
				{
					downloadedArtifacts.emplace_back(ArtifactData{filePath, assetId, groupedAssetId});
				}
			}
		}
	}

	struct SetupParams
	{
		std::string name;
		Helpers::Math::Vector3d position;
		Base::Uuid remoteId;
	};

	struct TagParams
	{
		Base::Uuid parentId;
		std::string name;
		std::string description;
		Helpers::Math::Vector3d position;
		Helpers::Math::Vector3d cameraPosition;
	};

	struct AttachmentParams
	{
		std::string localFileReference;
		std::string mimeType;
		Cloud::Model::AttachmentType type;
	};

	Cloud::Model::CloudJob::Ptr PrepareTestJob(const std::string &jobName, const char *serialNumber = "RTC360-123456")
	{
		auto job = Cloud::Model::CloudJob::Load(cloudJobId);
		EXPECT_NE(job, nullptr);
		if (!job) return nullptr;
		job->AssignRemoteJob(remoteJobId, serialNumber);
		job->SetName(jobName);
		job->SetProjectId(projectId);
		job->SetProjectRootFolderId(rootId);
		return job;
	}

	Cloud::Model::CloudSetup::Ptr CreateTestSetup(const Cloud::Model::CloudJob::Ptr &job,
						       const SetupParams &params = {},
						       const char *serialNumber = "RTC360-123456")
	{
		const auto ownerIdentifier = Cloud::Model::CloudJob::CreateOwnerIdentifier(serialNumber, remoteJobId);
		auto setup = std::make_shared<Cloud::Model::CloudSetup>();
		setup->SetLocalId(Base::Uuid::Random());
		setup->SetOwner(ownerIdentifier);
		setup->SetRemoteId(ownerIdentifier, params.remoteId);
		setup->SetParentJobId(job->GetLocalId());
		setup->SetName(params.name);
		setup->SetPosition(params.position);
		return setup;
	}

	Cloud::Model::CloudTag::Ptr CreateTestTag(const TagParams &params,
						  const std::vector<AttachmentParams> &attachments = {})
	{
		auto tag = std::make_shared<Cloud::Model::CloudTag>();
		tag->SetParentId(params.parentId);
		tag->SetName(params.name);
		tag->SetDescription(params.description);
		tag->SetPosition(params.position);
		tag->SetCameraPosition(params.cameraPosition);

		for (const auto &a : attachments)
		{
			Cloud::Model::TagAttachment attachment;
			attachment.m_fileReference.m_localFileReference = a.localFileReference;
			attachment.m_MIMEType = a.mimeType;
			attachment.m_attachmentType = a.type;
			tag->AddAttachment(attachment);
		}

		return tag;
	}

	Cloud::Model::CloudTag::Ptr LoadTestTag(const Base::Uuid &tagId, const Base::Uuid &parentId)
	{
		auto tag = std::make_shared<Cloud::Model::CloudTag>();
		tag->SetId(tagId);
		tag->SetParentId(parentId);
		EXPECT_TRUE(tag->Load());
		return tag;
	}

	void VerifyTag(const Cloud::Model::CloudTag::Ptr &tag, const TagParams &expected)
	{
		EXPECT_EQ(tag->GetName(), expected.name);
		EXPECT_EQ(tag->GetDescription(), expected.description);
		EXPECT_DOUBLE_EQ(tag->GetPosition().x, expected.position.x);
		EXPECT_DOUBLE_EQ(tag->GetPosition().y, expected.position.y);
		EXPECT_DOUBLE_EQ(tag->GetPosition().z, expected.position.z);
		EXPECT_DOUBLE_EQ(tag->GetCameraPosition().x, expected.cameraPosition.x);
		EXPECT_DOUBLE_EQ(tag->GetCameraPosition().y, expected.cameraPosition.y);
		EXPECT_DOUBLE_EQ(tag->GetCameraPosition().z, expected.cameraPosition.z);
		EXPECT_FALSE(tag->GetCustomMetadataId().IsNull());
	}

	void VerifyTagAttachments(const Cloud::Model::CloudTag::Ptr &tag,
				  const std::vector<AttachmentParams> &expected)
	{
		const auto &actual = tag->GetAttachments();
		ASSERT_EQ(actual.size(), expected.size());
		for (const auto &exp : expected)
		{
			auto it = std::find_if(actual.begin(), actual.end(),
				[&exp](const Cloud::Model::TagAttachment &a)
				{
					return a.m_attachmentType == exp.type && a.m_MIMEType == exp.mimeType;
				});
			EXPECT_NE(it, actual.end())
				<< "Expected attachment not found: type=" << static_cast<int>(exp.type)
				<< " mimeType=" << exp.mimeType;
			if (it != actual.end())
			{
				EXPECT_FALSE(it->m_uuid.IsNull())
					<< "Attachment uuid is null for mimeType=" << exp.mimeType;
			}
		}
	}

	Cloud::Model::CloudTag::Ptr FindLoadedTag(const Cloud::Model::CloudObject::LoadedObjects &loadedObjects,
						const std::string &tagName)
	{
		for (const auto &obj : loadedObjects)
		{
			auto tag = std::dynamic_pointer_cast<Cloud::Model::CloudTag>(obj);
			if (tag && tag->GetName() == tagName)
			{
				return tag;
			}
		}
		return nullptr;
	}

	void VerifyDeepLoadedTags(const Cloud::Model::CloudObject::LoadedObjects &loadedObjects,
				   const std::vector<TagParams> &expectedParams,
				   const std::vector<std::vector<AttachmentParams>> &expectedAttachments)
	{
		ASSERT_EQ(loadedObjects.size(), expectedParams.size());
		for (size_t i = 0; i < expectedParams.size(); ++i)
		{
			auto tag = FindLoadedTag(loadedObjects, expectedParams[i].name);
			ASSERT_NE(tag, nullptr) << "Tag not found in DeepLoad results: " << expectedParams[i].name;
			VerifyTag(tag, expectedParams[i]);
			if (i < expectedAttachments.size())
			{
				VerifyTagAttachments(tag, expectedAttachments[i]);
			}
		}
	}


	std::tuple<Cloud::Model::CloudJob::Ptr, Cloud::Model::CloudSetup::Ptr, Cloud::Model::CloudScan::Ptr>
	PrepareScanStructure()
	{
		auto &framework = SynchronizationFramework::GetInstance();
		auto &cache = framework.GetCacheManager();
		constexpr auto serialNumber = "RTC360-123456";

		Cloud::Model::CloudJob::Ptr job = nullptr;
		Cloud::Model::CloudSetup::Ptr setup = nullptr;
		Cloud::Model::CloudScan::Ptr scan = nullptr;

		::Test::Helpers::CacheLocker locker(true);
		job = Cloud::Model::CloudJob::Load(cloudJobId);
		std::cout << "Create job" << std::endl;
		job->AssignRemoteJob(remoteJobId, serialNumber);
		job->SetName("Job001");
		job->SetProjectId(projectId);
		job->SetProjectRootFolderId(rootId);
		EXPECT_TRUE(job->Store());
		EXPECT_NE(job, nullptr);
		cache.Store(job);

		const auto ownerIdentifier = Cloud::Model::CloudJob::CreateOwnerIdentifier(serialNumber, remoteJobId);
		setup = std::make_shared<Cloud::Model::CloudSetup>();
		setup->SetLocalId(Base::Uuid::Random());
		setup->SetOwner(ownerIdentifier);
		setup->SetRemoteId(ownerIdentifier, remoteSetupId);
		setup->SetParentJobId(job->GetLocalId());
		setup->SetName("Setup 001");
		setup->SetPosition({1.0, 1.0, 1.0});
		EXPECT_TRUE(setup->Store());
		EXPECT_NE(setup, nullptr);
		cache.Store(setup);

		scan = std::make_shared<Cloud::Model::CloudScan>();
		scan->SetLocalId(Base::Uuid::Random());
		scan->SetOwner(ownerIdentifier);
		scan->SetRemoteId(ownerIdentifier, remoteSetupId);
		scan->SetName("Scan 001");
		scan->SetParentSetupId(setup->GetLocalId());
		EXPECT_TRUE(scan->Store());
		scanAssetId = scan->GetScanDataAssetId();
		cache.Store(scan);

		return {job, setup, scan};
	}

	std::vector<std::filesystem::path> CreateArtifactFiles(std::size_t fileSize = kDefaultArtifactFileSize, bool randomContent = false)
	{
		std::vector<std::filesystem::path> files;
		files.reserve(kArtifactFileNames.size());
		for (const auto &name : kArtifactFileNames)
		{
			files.emplace_back(CreateArtifactTestFile(name, fileSize, randomContent));
		}
		return files;
	}

	Cloud::UploadDelegate::Ptr CreateArtifactUploadDelegate(
		const Cloud::Model::CloudSetup::Ptr &setup,
		const Cloud::Model::CloudScan::Ptr &scan,
		const std::vector<std::filesystem::path> &artifactFiles)
	{
		auto &framework = SynchronizationFramework::GetInstance();
		auto &gm = framework.GetGraphQLManager();
		return gm.Upload(Cloud::UploadMultipleArtifactsStrategy::Create(
					 Cloud::UploadMultipleArtifactsStrategy::DataType::SubSampledPointCloud,
					 Cloud::UploadMultipleArtifactsStrategy::ArtifactType::LWPO),
				 setup->GetAssetFolderId(),
				 artifactFiles,
				 scan->GetScanDataAssetId());
	}

	struct UploadEventState
	{
		std::atomic<bool> started{false};
		std::atomic<bool> completed{false};
		std::atomic<bool> canceled{false};
		std::atomic<bool> hasError{false};
	};

	void BindUploadEvents(Cloud::UploadDelegate::Ptr &delegate,
			      UploadEventState &state,
			      std::function<void(std::vector<Cloud::UploadDelegate::UploadedFileData> &&)> onCompleted = nullptr,
			      std::function<void(void)> onCanceled = nullptr)
	{
		std::function<void(void)> onUploadStarted = [&state]()
		{
			std::cout << "Upload started" << std::endl;
			state.started = true;
		};
		std::function<void(std::string)> onUploadError = [&state](std::string msg)
		{
			std::cout << "Upload error: " << msg << std::endl;
			state.hasError = true;
		};
		std::function<void(std::vector<Cloud::UploadDelegate::UploadedFileData> &&)> onUploadCompleted =
			[this, &state, onCompleted](std::vector<Cloud::UploadDelegate::UploadedFileData> &&uploadedFiles)
		{
			OnArtifactUploadComplete(std::move(uploadedFiles));
			state.completed = true;
			if (onCompleted) onCompleted(std::move(uploadedFiles));
		};
		std::function<void(void)> onUploadCanceled = [&state, onCanceled]()
		{
			std::cout << "Upload canceled" << std::endl;
			state.canceled = true;
			if (onCanceled) onCanceled();
		};
		delegate->UploadStarted += Event::EventHandler::Bind(onUploadStarted);
		delegate->UploadError += Event::EventHandler::Bind(onUploadError);
		delegate->UploadCompleted += Event::EventHandler::Bind(onUploadCompleted);
		delegate->UploadCanceled += Event::EventHandler::Bind(onUploadCanceled);
	}

	static constexpr std::size_t DownloadCancelFileSize = 5 * 1024 * 1024;
	static constexpr auto DownloadWaitTimeout = std::chrono::seconds(300);
	static constexpr auto DownloadkPollInterval = std::chrono::milliseconds(100);

	struct DownloadEventState
	{
		std::atomic<bool> started{false};
		std::atomic<bool> completed{false};
		std::atomic<bool> canceled{false};
		std::atomic<bool> hasError{false};
	};

	std::vector<Base::Uuid> UploadArtifactsAndWait(
		const Cloud::Model::CloudSetup::Ptr &setup,
		const Cloud::Model::CloudScan::Ptr &scan,
		const std::vector<std::filesystem::path> &artifactFiles)
	{
		auto uploadDelegate = CreateArtifactUploadDelegate(setup, scan, artifactFiles);
		UploadEventState uploadState;
		BindUploadEvents(uploadDelegate, uploadState);
		uploadDelegate->Start();

		using namespace std::chrono_literals;
		auto startTime = std::chrono::steady_clock::now();
		while (!uploadState.completed && !uploadState.hasError)
		{
			std::this_thread::sleep_for(kUploadPollInterval);
			auto elapsed = std::chrono::duration_cast<std::chrono::seconds>(
				std::chrono::steady_clock::now() - startTime).count();
			if (elapsed > kUploadWaitTimeout.count())
			{
				break;
			}
		}

		std::vector<Base::Uuid> artifactIds;
		artifactIds.reserve(uploadedArtifacts.size());
		for (const auto &artifact : uploadedArtifacts)
		{
			artifactIds.emplace_back(artifact.artifactId);
		}
		return artifactIds;
	}

	Cloud::DownloadDelegate::Ptr CreateArtifactDownloadDelegate(
		const Cloud::Model::CloudSetup::Ptr &setup,
		const std::vector<Base::Uuid> &artifactIds)
	{
		auto &framework = SynchronizationFramework::GetInstance();
		auto &gm = framework.GetGraphQLManager();
		auto artifactsOutputPath = testOutputPath / "ArtifactsDownload" / "";
		std::filesystem::create_directories(artifactsOutputPath);
		return gm.Download(Cloud::DownloadMultipleArtifactsStrategy::Create(true),
				   setup->GetAssetFolderId(),
				   scanAssetId,
				   artifactIds,
				   artifactsOutputPath);
	}

	void BindDownloadEvents(Cloud::DownloadDelegate::Ptr &delegate,
				DownloadEventState &state,
				std::function<void(std::vector<Cloud::DownloadDelegate::DownloadedFileData> &&)> onCompleted = nullptr,
				std::function<void(void)> onCanceled = nullptr)
	{
		std::function<void(void)> onDownloadStarted = [&state]()
		{
			std::cout << "Download started" << std::endl;
			state.started = true;
		};
		std::function<void(std::string)> onDownloadError = [&state](std::string msg)
		{
			std::cout << "Download error: " << msg << std::endl;
			state.hasError = true;
		};
		std::function<void(std::vector<Cloud::DownloadDelegate::DownloadedFileData> &&)> onDownloadCompleted =
			[this, &state, onCompleted](std::vector<Cloud::DownloadDelegate::DownloadedFileData> &&downloadedFiles)
		{
			OnArtifactDownloadComplete(std::move(downloadedFiles));
			state.completed = true;
			if (onCompleted) onCompleted(std::move(downloadedFiles));
		};
		std::function<void(void)> onDownloadCanceled = [&state, onCanceled]()
		{
			std::cout << "Download canceled" << std::endl;
			state.canceled = true;
			if (onCanceled) onCanceled();
		};
		delegate->DownloadStarted += Event::EventHandler::Bind(onDownloadStarted);
		delegate->DownloadError += Event::EventHandler::Bind(onDownloadError);
		delegate->DownloadCompleted += Event::EventHandler::Bind(onDownloadCompleted);
		delegate->DownloadCanceled += Event::EventHandler::Bind(onDownloadCanceled);
	}

	static inline IAuthManager::Ptr authManager;
	Base::Uuid projectId;
	Base::Uuid remoteJobId;
	Base::Uuid remoteSetupId;
	Base::Uuid scanAssetId;
	Base::Uuid rootId;
	Base::Uuid subfileId;
	Base::Uuid cloudJobId;
	CSL::CloudFolder projectFolder;
	std::filesystem::path tmpfileIn;
	std::filesystem::path tmpfileOut;
	std::filesystem::path downloadResultPath;
	std::filesystem::path testOutputPath;
	std::vector<ArtifactData> uploadedArtifacts;
	std::vector<ArtifactData> downloadedArtifacts;
};

TEST_F(ModelTest, BasicModelVerification)
{
	auto &framework = SynchronizationFramework::GetInstance();
	auto &sm = framework.GetSessionManager();
	auto &cm = framework.GetConfigurationManager();
	auto &cache = framework.GetCacheManager();
	auto &gm = framework.GetGraphQLManager();
	constexpr auto serialNumber = "RTC360-123456";
	Cloud::Model::CloudJob::Ptr job = nullptr;
	Cloud::Model::CloudSetup::Ptr setup = nullptr;
	Cloud::Model::CloudScan::Ptr scan = nullptr;

	auto session = sm.GetSession();
	ASSERT_NE(session, nullptr);

	{
		::Test::Helpers::CacheLocker locker(true);
		job = Cloud::Model::CloudJob::Load(cloudJobId);
		std::cout << "Create job" << std::endl;
		job->AssignRemoteJob(remoteJobId, serialNumber);
		job->SetName("Job001");
		job->SetProjectId(projectId);
		job->SetProjectRootFolderId(rootId);
		ASSERT_TRUE(job->Store());
		ASSERT_NE(job, nullptr);
		cache.Store(job);

		const auto ownerIdentifier = Cloud::Model::CloudJob::CreateOwnerIdentifier(serialNumber, remoteJobId);
		setup = std::make_shared<Cloud::Model::CloudSetup>();
		setup->SetLocalId(Base::Uuid::Random());
		setup->SetOwner(ownerIdentifier);
		setup->SetRemoteId(ownerIdentifier, remoteSetupId);
		setup->SetParentJobId(job->GetLocalId());
		setup->SetName("Setup 001");
		setup->SetPosition({1.0, 1.0, 1.0});
		ASSERT_TRUE(setup->Store());
		ASSERT_NE(setup, nullptr);
		cache.Store(setup);

		scan = std::make_shared<Cloud::Model::CloudScan>();
		scan->SetLocalId(Base::Uuid::Random());
		scan->SetOwner(ownerIdentifier);
		scan->SetRemoteId(ownerIdentifier, remoteSetupId);
		scan->SetName("Scan 001");
		scan->SetParentSetupId(setup->GetLocalId());
		if (!scan->Store())
		{
			std::cout << "Error: Scan not stored in the cloud" << std::endl;
			return;
		}
		scanAssetId = scan->GetScanDataAssetId();
		cache.Store(scan);
	}

	CreateTestFile();
	auto uploadDelegate = gm.Upload(Cloud::UploadMultipleAssetsStrategy::Create(),
					setup->GetAssetFolderId(),
					std::vector<std::filesystem::path>{tmpfileIn},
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
		std::function<void(std::vector<Cloud::UploadDelegate::UploadedFileData> &&)> onUploadCompleted = [this](std::vector<Cloud::UploadDelegate::UploadedFileData> &&uploadedFiles)
		{
			OnUploadComplete(std::move(uploadedFiles));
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
	std::future<bool> uploadResult = std::async(std::launch::async, [this, uploadDelegate]()
	{
		auto startTime = std::chrono::system_clock::now();
		uploadDelegate->Start();
		while (subfileId.IsNull())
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
	ASSERT_FALSE(scanAssetId.IsNull());

	auto downloadDelegate = gm.Download(Cloud::DownloadMultipleAssetsStrategy::Create(),
					    setup->GetAssetFolderId(),
					    scanAssetId,
					    {{subfileId}},
					    tmpfileOut);
	try
	{	std::function<void(void)> onDownloadStarted = [this]()
		{
			OnDownloadStarted();
		};
		std::function<void(std::string)> onDownloadError = [this](std::string msg)
		{
			OnDownloadError(msg);
		};
		std::function<void(std::vector<Cloud::DownloadDelegate::DownloadedFileData> &&)> onDownloadCompleted = [this](std::vector<Cloud::DownloadDelegate::DownloadedFileData> &&downloadedFiles)
		{
			OnDownloadComplete(std::move(downloadedFiles));
		};
		downloadDelegate->DownloadStarted += Event::EventHandler::Bind(onDownloadStarted);
		downloadDelegate->DownloadError += Event::EventHandler::Bind(onDownloadError);
		downloadDelegate->DownloadCompleted += Event::EventHandler::Bind(onDownloadCompleted);
	}
	catch (const std::exception &e)
	{
		std::cout << "Download failed with exception: " << e.what() << std::endl;
		FAIL();
	}
	using namespace std::chrono_literals;
	std::future<bool> downloadResult = std::async(std::launch::async, [this, downloadDelegate]()
	{
		auto startTime = std::chrono::system_clock::now();
		downloadDelegate->Start();
		while (downloadResultPath.empty())
		{
			std::this_thread::sleep_for(100ms);
			auto elapsed = std::chrono::system_clock::now() - startTime;
			if (downloadDelegate->HasError() || (std::chrono::duration_cast<std::chrono::seconds>(elapsed).count() > 300))
			{
				return false;
			}
		}
		return true;
	});
	ASSERT_TRUE(downloadResult.get());
	EXPECT_EQ(tmpfileOut.string() + tmpfileIn.filename().string(), downloadResultPath.string());

	auto loadedJob = Cloud::Model::CloudJob::Load(job->GetId());
	ASSERT_NE(loadedJob, nullptr);

	// FIXME: Test custom metadata
	//EXPECT_EQ(loadedJob->GetRemoteJobIds(), job->GetRemoteJobIds());

	auto loadedSetup = Cloud::Model::CloudSetup::Load(setup->GetId());
	ASSERT_NE(loadedSetup, nullptr);
	EXPECT_EQ(setup->GetName(), loadedSetup->GetName());
	EXPECT_EQ(setup->GetParentJobId(), job->GetLocalId());
	EXPECT_EQ(loadedSetup->GetOwnedRemoteId(), remoteSetupId);

	auto loadedScan = Cloud::Model::CloudScan::Load(scan->GetId());
	ASSERT_NE(loadedScan, nullptr);
	EXPECT_EQ(loadedScan->GetParentSetupId(), loadedSetup->GetLocalId());
	EXPECT_EQ(loadedScan->GetScanDataAssetId(), scan->GetScanDataAssetId());

	//loadedSetup->Remove();
}

TEST_F(ModelTest, BundleTest)
{
	auto &framework = SynchronizationFramework::GetInstance();
	auto &sm = framework.GetSessionManager();
	auto &cm = framework.GetConfigurationManager();
	auto &cache = framework.GetCacheManager();
	auto &gm = framework.GetGraphQLManager();
	constexpr auto serialNumber = "RTC360-123456";
	Cloud::Model::CloudJob::Ptr job = nullptr;
	Cloud::Model::CloudSetup::Ptr setup = nullptr;
	Cloud::Model::CloudSetup::Ptr setup2 = nullptr;
	Cloud::Model::CloudBundle::Ptr bundle = nullptr;

	auto session = sm.GetSession();
	ASSERT_NE(session, nullptr);

	{
		::Test::Helpers::CacheLocker locker(true);
		job = Cloud::Model::CloudJob::Load(cloudJobId);
		std::cout << "Create job" << std::endl;
		job->AssignRemoteJob(remoteJobId, serialNumber);
		job->SetName("Job001");
		job->SetProjectId(projectId);
		job->SetProjectRootFolderId(rootId);
		ASSERT_TRUE(job->Store());
		ASSERT_NE(job, nullptr);
		cache.Store(job);

		const auto ownerIdentifier = Cloud::Model::CloudJob::CreateOwnerIdentifier(serialNumber, remoteJobId);
		setup = std::make_shared<Cloud::Model::CloudSetup>();
		setup->SetLocalId(Base::Uuid::Random());
		setup->SetOwner(ownerIdentifier);
		setup->SetRemoteId(ownerIdentifier, remoteSetupId);
		setup->SetParentJobId(job->GetLocalId());
		setup->SetName("Setup 001");
		setup->SetPosition({1.0, 1.0, 1.0});
		ASSERT_TRUE(setup->Store());
		ASSERT_NE(setup, nullptr);
		cache.Store(setup);

		setup2 = std::make_shared<Cloud::Model::CloudSetup>();
		setup2->SetLocalId(Base::Uuid::Random());
		setup2->SetOwner(ownerIdentifier);
		setup2->SetRemoteId(ownerIdentifier, Base::Uuid::Random());
		setup2->SetParentJobId(job->GetLocalId());
		setup2->SetName("Setup 002");
		setup2->SetPosition({2.0, 2.0, 2.0});
		ASSERT_TRUE(setup2->Store());
		ASSERT_NE(setup2, nullptr);
		cache.Store(setup2);

		bundle = std::make_shared<Cloud::Model::CloudBundle>();
		bundle->SetLocalId(Base::Uuid::Random());
		bundle->SetName("Bundle 001");
		// FIXME: We are the owner of bundle
		//bundle->SetOwner(ownerIdentifier);
		bundle->SetParentJobId(job->GetLocalId());
		bundle->AddSetup(setup->GetLocalId());
		bundle->AddSetup(setup2->GetLocalId());
		ASSERT_TRUE(bundle->Store());
		ASSERT_NE(bundle, nullptr);
		cache.Store(bundle);

		setup->SetParentBundleId(bundle->GetLocalId());
		setup2->SetParentBundleId(bundle->GetLocalId());
		ASSERT_TRUE(setup->Store());
		ASSERT_TRUE(setup2->Store());
		cache.Store(setup);
		cache.Store(setup2);
	}

	auto loadedJob = Cloud::Model::CloudJob::Load(job->GetId());
	ASSERT_NE(loadedJob, nullptr);

	// FIXME: Test custom metadata
	//EXPECT_EQ(loadedJob->GetRemoteJobIds(), job->GetRemoteJobIds());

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
	auto it = std::find(loadedBundle->GetSetupIds().begin(), loadedBundle->GetSetupIds().end(), setup->GetLocalId());
	ASSERT_NE(it, loadedBundle->GetSetupIds().end());
	it = std::find(loadedBundle->GetSetupIds().begin(), loadedBundle->GetSetupIds().end(), setup2->GetLocalId());
	ASSERT_NE(it, loadedBundle->GetSetupIds().end());

	//loadedSetup->Remove();
}

TEST_F(ModelTest, ThumbnailTest)
{
	auto &framework = SynchronizationFramework::GetInstance();
	auto &sm = framework.GetSessionManager();
	auto &cm = framework.GetConfigurationManager();
	auto &cache = framework.GetCacheManager();
	auto &gm = framework.GetGraphQLManager();
	Cloud::Model::CloudJob::Ptr job = nullptr;

	auto session = sm.GetSession();
	ASSERT_NE(session, nullptr);

	{
		::Test::Helpers::CacheLocker locker(true);
		job = std::make_shared<Cloud::Model::CloudJob>();
		std::cout << "Create job" << std::endl;
		job->AssignRemoteJob(remoteJobId, "RTC360-123456");
		job->SetName("Job001");
		job->SetProjectId(projectId);
		job->SetProjectRootFolderId(rootId);
		ASSERT_TRUE(job->Store());
		ASSERT_NE(job, nullptr);
		cache.Store(job);
	}

	// Test only thumbnail creation for project and scene
	std::filesystem::path thumbnailPath = std::filesystem::temp_directory_path() / "thumbnail.jpg";
	{
		std::ofstream thumbnailFile(thumbnailPath, std::ios::binary);
		thumbnailFile.write(reinterpret_cast<const char *>(kTestImage.data()), kTestImage.size());
	}
	auto node = gm.CreateThumbnail(job->GetProjectId(), Cloud::Model::NodeType::Project, thumbnailPath);
	ASSERT_NE(node, nullptr);
	ASSERT_EQ(node->GetType(), Cloud::Model::NodeType::Thumbnail);
	auto thumbnailNode = static_cast<Cloud::Model::ThumbnailNode *>(node.get());
	auto location = thumbnailNode->GetLocation();
	{
/*		std::filesystem::path downloadPath = std::filesystem::temp_directory_path() / "thumbnail_download.jpg";
		ASSERT_TRUE(gm.DownloadThumbnail(downloadPath, thumbnailNode->GetLocation()));
		ASSERT_TRUE(std::filesystem::exists(downloadPath));
		std::ifstream downloadedFile(downloadPath, std::ios::binary);
		std::vector<uint8_t> downloadedData((std::istreambuf_iterator<char>(downloadedFile)), std::istreambuf_iterator<char>());
		ASSERT_EQ(downloadedData.size(), kTestImage.size());
		ASSERT_EQ(downloadedData, kTestImage);*/
	}
	std::cout << "Thumbnail location: " << thumbnailNode->GetLocation() << std::endl;
	//std::cout << "Thumbnail url: " << thumbnailNode->GetUploadUrl() << std::endl;
	//std::cout << "Thumbnail time: " << thumbnailNode->GetSignatureValidityTime() << std::endl;

	node = gm.CreateThumbnail(job->GetId(), Cloud::Model::NodeType::Scene, thumbnailPath);
	ASSERT_NE(node, nullptr);
	ASSERT_EQ(node->GetType(), Cloud::Model::NodeType::Thumbnail);
	thumbnailNode = static_cast<Cloud::Model::ThumbnailNode *>(node.get());
	//auto location = thumbnailNode->GetLocation();
	auto thumbnailId = thumbnailNode->GetId();
	//auto thumbnailValidityTime = thumbnailNode->GetSignatureValidityTime();
	//std::cout << "Thumbnail location: " << thumbnailNode->GetLocation() << std::endl;
	//std::cout << "Thumbnail url: " << thumbnailNode->GetUploadUrl() << std::endl;
	//std::cout << "Thumbnail time: " << thumbnailNode->GetSignatureValidityTime() << std::endl;
	location = thumbnailNode->GetLocation();
	{
		std::filesystem::path downloadPath = std::filesystem::temp_directory_path() / "thumbnail_download.jpg";
		ASSERT_TRUE(gm.DownloadThumbnail(downloadPath, thumbnailNode->GetLocation()));
		ASSERT_TRUE(std::filesystem::exists(downloadPath));
		std::ifstream downloadedFile(downloadPath, std::ios::binary);
		std::vector<uint8_t> downloadedData((std::istreambuf_iterator<char>(downloadedFile)), std::istreambuf_iterator<char>());
		ASSERT_EQ(downloadedData.size(), kTestImage.size());
		ASSERT_EQ(downloadedData, kTestImage);
	}

	node = gm.GetSceneDetails(job->GetId());
	ASSERT_NE(node, nullptr);
	ASSERT_EQ(node->GetType(), Cloud::Model::NodeType::Scene);

	auto sceneNode = static_cast<Cloud::Model::SceneNode *>(node.get());
	auto &thumbnail = sceneNode->GetThumbnail();

	EXPECT_FALSE(thumbnail.location.empty());
	EXPECT_EQ(thumbnail.uuid, thumbnailId);
}

TEST_F(ModelTest, GetProjectsTest)
{
	auto &framework = SynchronizationFramework::GetInstance();
	auto &sm = framework.GetSessionManager();
	auto &cm = framework.GetConfigurationManager();
	auto &cache = framework.GetCacheManager();
	auto &gm = framework.GetGraphQLManager();
	Cloud::Model::CloudJob::Ptr job = nullptr;

	auto session = sm.GetSession();
	ASSERT_NE(session, nullptr);

	{
		::Test::Helpers::CacheLocker locker(true);
		job = std::make_shared<Cloud::Model::CloudJob>();
		std::cout << "Create job" << std::endl;
		job->AssignRemoteJob(remoteJobId, "RTC360-123456");
		job->SetName("Job001");
		job->SetProjectId(projectId);
		job->SetProjectRootFolderId(rootId);
		ASSERT_TRUE(job->Store());
		ASSERT_NE(job, nullptr);
		cache.Store(job);
	}

	const auto projects = gm.GetProjects();
	ASSERT_FALSE(projects.empty());
	const auto projectIt = std::find_if(projects.cbegin(), projects.cend(),
					    [this](const Cloud::ProjectInfo &info) { return info.projectId == projectId; } );
	ASSERT_NE(projectIt, projects.cend());
	const auto sceneIt = std::find_if(projectIt->scenes.cbegin(), projectIt->scenes.cend(),
					  [this, job](const Cloud::SceneInfo &info) { return info.sceneId == job->GetId(); } );
	EXPECT_NE(sceneIt, projectIt->scenes.cend());

	auto projectSceneNode = (*sceneIt).projectSceneType;
	EXPECT_EQ( (*sceneIt).projectSceneType, Cloud::ProjectSceneType::SwarmScanning);
}

TEST_F(ModelTest, ArtifactsTest)
{
	auto &framework = SynchronizationFramework::GetInstance();
	auto &sm = framework.GetSessionManager();
	auto &cm = framework.GetConfigurationManager();
	auto &cache = framework.GetCacheManager();
	auto &gm = framework.GetGraphQLManager();
	constexpr auto serialNumber = "RTC360-123456";
	Cloud::Model::CloudJob::Ptr job = nullptr;
	Cloud::Model::CloudSetup::Ptr setup = nullptr;
	Cloud::Model::CloudScan::Ptr scan = nullptr;

	auto session = sm.GetSession();
	ASSERT_NE(session, nullptr);

	{
		::Test::Helpers::CacheLocker locker(true);
		job = Cloud::Model::CloudJob::Load(cloudJobId);
		std::cout << "Create job" << std::endl;
		job->AssignRemoteJob(remoteJobId, serialNumber);
		job->SetName("Job001");
		job->SetProjectId(projectId);
		job->SetProjectRootFolderId(rootId);
		ASSERT_TRUE(job->Store());
		ASSERT_NE(job, nullptr);
		cache.Store(job);

		const auto ownerIdentifier = Cloud::Model::CloudJob::CreateOwnerIdentifier(serialNumber, remoteJobId);
		setup = std::make_shared<Cloud::Model::CloudSetup>();
		setup->SetLocalId(Base::Uuid::Random());
		setup->SetOwner(ownerIdentifier);
		setup->SetRemoteId(ownerIdentifier, remoteSetupId);
		setup->SetParentJobId(job->GetLocalId());
		setup->SetName("Setup 001");
		setup->SetPosition({1.0, 1.0, 1.0});
		ASSERT_TRUE(setup->Store());
		ASSERT_NE(setup, nullptr);
		cache.Store(setup);

		scan = std::make_shared<Cloud::Model::CloudScan>();
		scan->SetLocalId(Base::Uuid::Random());
		scan->SetOwner(ownerIdentifier);
		scan->SetRemoteId(ownerIdentifier, remoteSetupId);
		scan->SetName("Scan 001");
		scan->SetParentSetupId(setup->GetLocalId());
		if (!scan->Store())
		{
			std::cout << "Error: Scan not stored in the cloud" << std::endl;
			return;
		}
		scanAssetId = scan->GetScanDataAssetId();
		cache.Store(scan);
	}

	std::vector<std::filesystem::path> artifactFiles;
	artifactFiles.emplace_back(CreateArtifactTestFile("validity"));
	artifactFiles.emplace_back(CreateArtifactTestFile("range"));
	artifactFiles.emplace_back(CreateArtifactTestFile("intensity"));
	artifactFiles.emplace_back(CreateArtifactTestFile("color"));

	auto uploadDelegate = gm.Upload(Cloud::UploadMultipleArtifactsStrategy::Create(Cloud::UploadMultipleArtifactsStrategy::DataType::SubSampledPointCloud,
										       Cloud::UploadMultipleArtifactsStrategy::ArtifactType::LWPO),
					setup->GetAssetFolderId(),
					artifactFiles,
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
		std::function<void(std::vector<Cloud::UploadDelegate::UploadedFileData> &&)> onUploadCompleted = [this](std::vector<Cloud::UploadDelegate::UploadedFileData> &&uploadedFiles)
		{
			OnArtifactUploadComplete(std::move(uploadedFiles));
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
	std::future<bool> uploadResult = std::async(std::launch::async, [this, uploadDelegate]()
	{
		auto startTime = std::chrono::system_clock::now();
		uploadDelegate->Start();
		while (uploadedArtifacts.size() != 4)
		{
			std::this_thread::sleep_for(100ms);
			auto elapsed = std::chrono::system_clock::now() - startTime;
			if (uploadDelegate->HasError() || (std::chrono::duration_cast<std::chrono::seconds>(elapsed).count() > 60))
			{
				return false;
			}
		}
		return true;
	});

	ASSERT_TRUE(uploadResult.get());
	ASSERT_EQ(uploadedArtifacts.size(), artifactFiles.size());
	std::vector<Base::Uuid> artifactIds;
	for (auto i = 0; i < artifactFiles.size(); ++i)
	{
		EXPECT_FALSE(uploadedArtifacts[i].filePath.empty());
		EXPECT_FALSE(uploadedArtifacts[i].artifactId.IsNull());
		EXPECT_EQ(uploadedArtifacts[i].groupedAssetId, scanAssetId);
		artifactIds.emplace_back(uploadedArtifacts[i].artifactId);
	}

	auto artifactsOutputPath = testOutputPath / "ArtifactsDownload" / "";
	std::filesystem::create_directories(artifactsOutputPath);

	auto downloadDelegate = gm.Download(Cloud::DownloadMultipleArtifactsStrategy::Create(true),
					    setup->GetAssetFolderId(),
					    scanAssetId,
					    artifactIds,
					    artifactsOutputPath);
	try
	{	std::function<void(void)> onDownloadStarted = [this]()
		{
			OnDownloadStarted();
		};
		std::function<void(std::string)> onDownloadError = [this](std::string msg)
		{
			OnDownloadError(msg);
		};
		std::function<void(std::vector<Cloud::DownloadDelegate::DownloadedFileData> &&)> onDownloadCompleted = [this](std::vector<Cloud::DownloadDelegate::DownloadedFileData> &&downloadedFiles)
		{
			OnArtifactDownloadComplete(std::move(downloadedFiles));
		};
		downloadDelegate->DownloadStarted += Event::EventHandler::Bind(onDownloadStarted);
		downloadDelegate->DownloadError += Event::EventHandler::Bind(onDownloadError);
		downloadDelegate->DownloadCompleted += Event::EventHandler::Bind(onDownloadCompleted);
	}
	catch (const std::exception &e)
	{
		std::cout << "Download failed with exception: " << e.what() << std::endl;
		FAIL();
	}
	using namespace std::chrono_literals;
	std::future<bool> downloadResult = std::async(std::launch::async, [this, downloadDelegate]()
	{
		auto startTime = std::chrono::system_clock::now();
		downloadDelegate->Start();
		while (downloadedArtifacts.size() != 4)
		{
			std::this_thread::sleep_for(100ms);
			auto elapsed = std::chrono::system_clock::now() - startTime;
			if (downloadDelegate->HasError() || (std::chrono::duration_cast<std::chrono::seconds>(elapsed).count() > 300))
			{
				return false;
			}
		}
		return true;
	});
	ASSERT_TRUE(downloadResult.get());
	ASSERT_EQ(downloadedArtifacts.size(), artifactFiles.size());
}

TEST_F(ModelTest, ArtifactUploadCancelTest)
{
	auto &framework = SynchronizationFramework::GetInstance();
	auto &sm = framework.GetSessionManager();

	auto session = sm.GetSession();
	ASSERT_NE(session, nullptr);

	auto [job, setup, scan] = PrepareScanStructure();
	ASSERT_NE(job, nullptr);
	ASSERT_NE(setup, nullptr);
	ASSERT_NE(scan, nullptr);

	auto artifactFiles = CreateArtifactFiles(kLargeArtifactFileSize);
	auto uploadDelegate = CreateArtifactUploadDelegate(setup, scan, artifactFiles);

	UploadEventState eventState;
	std::atomic<std::chrono::steady_clock::time_point> cancelTimePoint{};
	std::atomic<bool> cancelIssued{false};
	std::atomic<long long> cancelToCompletionMs{-1};

	BindUploadEvents(uploadDelegate, eventState, nullptr,
		[&cancelIssued, &cancelTimePoint, &cancelToCompletionMs]()
		{
			auto completionTime = std::chrono::steady_clock::now();
			if (cancelIssued)
			{
				auto interval = std::chrono::duration_cast<std::chrono::milliseconds>(
					completionTime - cancelTimePoint.load()).count();
				cancelToCompletionMs = interval;
				std::cout << "[ArtifactUploadCancelTest] UploadCanceled handler invoked "
					  << interval << " ms after Cancel()" << std::endl;
			}
			else
			{
				std::cout << "[ArtifactUploadCancelTest] UploadCanceled handler invoked "
					     "before Cancel() was issued" << std::endl;
			}
		});

	using namespace std::chrono_literals;
	std::future<void> uploadFuture = std::async(std::launch::async,
		[uploadDelegate, &cancelTimePoint, &cancelIssued]()
	{
		uploadDelegate->Start();
		std::this_thread::sleep_for(kCancelDelayBeforeCancel);

		auto cancelStart = std::chrono::steady_clock::now();
		cancelTimePoint = cancelStart;
		auto cancelWallClock = std::chrono::system_clock::now();
		auto cancelTimeT = std::chrono::system_clock::to_time_t(cancelWallClock);
		std::cout << "[ArtifactUploadCancelTest] Calling Cancel() at "
			  << std::put_time(std::localtime(&cancelTimeT), "%Y-%m-%d %H:%M:%S")
			  << " (steady_clock ms since epoch: "
			  << std::chrono::duration_cast<std::chrono::milliseconds>(
				 cancelStart.time_since_epoch()).count()
			  << ")" << std::endl;
		uploadDelegate->Cancel();
		cancelIssued = true;
	});

	uploadFuture.wait();

	auto waitStart = std::chrono::steady_clock::now();
	while (!eventState.canceled && !eventState.completed && !uploadDelegate->HasError())
	{
		std::this_thread::sleep_for(kPollInterval);
		auto elapsed = std::chrono::duration_cast<std::chrono::seconds>(
			std::chrono::steady_clock::now() - waitStart).count();
		if (elapsed > kCancelWaitTimeout.count())
		{
			FAIL() << "Upload was not cancelled within " << kCancelWaitTimeout.count() << " seconds";
		}
	}

	EXPECT_TRUE(eventState.canceled) << "UploadCanceled event was not received after Cancel()";
	EXPECT_FALSE(eventState.completed) << "UploadCompleted should not fire when cancelled";
	EXPECT_GE(cancelToCompletionMs.load(), 0) << "Cancel-to-completion interval was not measured";
	std::cout << "[ArtifactUploadCancelTest] Cancel-to-Canceled interval: "
		  << cancelToCompletionMs.load() << " ms" << std::endl;
	EXPECT_LT(uploadedArtifacts.size(), artifactFiles.size())
		<< "All artifacts were uploaded before cancel could take effect";
}

TEST_F(ModelTest, ArtifactUploadCancelBeforeStartTest)
{
	auto &framework = SynchronizationFramework::GetInstance();
	auto &sm = framework.GetSessionManager();

	auto session = sm.GetSession();
	ASSERT_NE(session, nullptr);

	auto [job, setup, scan] = PrepareScanStructure();
	ASSERT_NE(job, nullptr);
	ASSERT_NE(setup, nullptr);
	ASSERT_NE(scan, nullptr);

	auto artifactFiles = CreateArtifactFiles();
	auto uploadDelegate = CreateArtifactUploadDelegate(setup, scan, artifactFiles);

	UploadEventState eventState;
	BindUploadEvents(uploadDelegate, eventState);

	std::cout << "[ArtifactUploadCancelBeforeStartTest] Calling Cancel() before Start()" << std::endl;
	uploadDelegate->Cancel();

	EXPECT_TRUE(eventState.canceled) << "UploadCanceled event should fire immediately when cancelled before start";

	uploadDelegate->Start();

	using namespace std::chrono_literals;
	std::this_thread::sleep_for(kPostStartSettleTime);

	EXPECT_FALSE(eventState.completed) << "UploadCompleted should not fire after cancellation before start";
	EXPECT_TRUE(eventState.canceled) << "UploadCanceled event should have been received";
}

TEST_F(ModelTest, ArtifactUploadCancelAfterCompletionTest)
{
	auto &framework = SynchronizationFramework::GetInstance();
	auto &sm = framework.GetSessionManager();

	auto session = sm.GetSession();
	ASSERT_NE(session, nullptr);

	auto [job, setup, scan] = PrepareScanStructure();
	ASSERT_NE(job, nullptr);
	ASSERT_NE(setup, nullptr);
	ASSERT_NE(scan, nullptr);

	auto artifactFiles = CreateArtifactFiles();
	auto uploadDelegate = CreateArtifactUploadDelegate(setup, scan, artifactFiles);

	UploadEventState eventState;
	BindUploadEvents(uploadDelegate, eventState);

	using namespace std::chrono_literals;
	std::future<bool> uploadResult = std::async(std::launch::async, [&eventState, uploadDelegate]()
	{
		auto startTime = std::chrono::steady_clock::now();
		uploadDelegate->Start();
		while (!eventState.completed)
		{
			std::this_thread::sleep_for(kUploadPollInterval);
			auto elapsed = std::chrono::duration_cast<std::chrono::seconds>(
				std::chrono::steady_clock::now() - startTime).count();
			if (elapsed > kUploadWaitTimeout.count())
			{
				return false;
			}
		}
		return true;
	});

	ASSERT_TRUE(uploadResult.get()) << "Upload did not complete within " << kUploadWaitTimeout.count() << " seconds";
	EXPECT_TRUE(eventState.completed) << "UploadCompleted event should have been received";
	EXPECT_EQ(uploadedArtifacts.size(), artifactFiles.size())
		<< "All artifacts should have been uploaded";

	std::cout << "[ArtifactUploadCancelAfterCompletionTest] Calling Cancel() after upload completed" << std::endl;
	uploadDelegate->Cancel();

	std::this_thread::sleep_for(kPostCancelSettleTime);

	EXPECT_FALSE(eventState.canceled) << "UploadCanceled should not fire when cancelled after completion";
}

TEST_F(ModelTest, ArtifactDownloadCancelTest)
{
	auto &framework = SynchronizationFramework::GetInstance();
	auto &sm = framework.GetSessionManager();

	auto session = sm.GetSession();
	ASSERT_NE(session, nullptr);

	auto [job, setup, scan] = PrepareScanStructure();
	ASSERT_NE(job, nullptr);
	ASSERT_NE(setup, nullptr);
	ASSERT_NE(scan, nullptr);

	auto artifactFiles = CreateArtifactFiles(DownloadCancelFileSize, true);
	auto artifactIds = UploadArtifactsAndWait(setup, scan, artifactFiles);
	ASSERT_EQ(artifactIds.size(), kArtifactFileNames.size()) << "Upload must succeed before testing download cancel";

	downloadedArtifacts.clear();
	auto downloadDelegate = CreateArtifactDownloadDelegate(setup, artifactIds);

	DownloadEventState eventState;
	std::atomic<std::chrono::steady_clock::time_point> cancelTimePoint{};
	std::atomic<bool> cancelIssued{false};
	std::atomic<long long> cancelToCompletionMs{-1};

	BindDownloadEvents(downloadDelegate, eventState, nullptr,
		[&cancelIssued, &cancelTimePoint, &cancelToCompletionMs]()
		{
			auto completionTime = std::chrono::steady_clock::now();
			if (cancelIssued)
			{
				auto interval = std::chrono::duration_cast<std::chrono::milliseconds>(
					completionTime - cancelTimePoint.load()).count();
				cancelToCompletionMs = interval;
				std::cout << "[ArtifactDownloadCancelTest] DownloadCanceled handler invoked "
					  << interval << " ms after Cancel()" << std::endl;
			}
			else
			{
				std::cout << "[ArtifactDownloadCancelTest] DownloadCanceled handler invoked "
					     "before Cancel() was issued" << std::endl;
			}
		});

	using namespace std::chrono_literals;
	std::future<void> downloadFuture = std::async(std::launch::async,
		[downloadDelegate, &cancelTimePoint, &cancelIssued]()
	{
		downloadDelegate->Start();
		std::this_thread::sleep_for(1s);

		auto cancelStart = std::chrono::steady_clock::now();
		cancelTimePoint = cancelStart;
		auto cancelWallClock = std::chrono::system_clock::now();
		auto cancelTimeT = std::chrono::system_clock::to_time_t(cancelWallClock);
		std::cout << "[ArtifactDownloadCancelTest] Calling Cancel() at "
			  << std::put_time(std::localtime(&cancelTimeT), "%Y-%m-%d %H:%M:%S")
			  << " (steady_clock ms since epoch: "
			  << std::chrono::duration_cast<std::chrono::milliseconds>(
				 cancelStart.time_since_epoch()).count()
			  << ")" << std::endl;
		downloadDelegate->Cancel();
		cancelIssued = true;
	});

	downloadFuture.wait();

	auto waitStart = std::chrono::steady_clock::now();
	while (!eventState.canceled && !eventState.completed && !downloadDelegate->HasError())
	{
		std::this_thread::sleep_for(kPollInterval);
		auto elapsed = std::chrono::duration_cast<std::chrono::seconds>(
			std::chrono::steady_clock::now() - waitStart).count();
		if (elapsed > kCancelWaitTimeout.count())
		{
			FAIL() << "Download was not cancelled within " << kCancelWaitTimeout.count() << " seconds";
		}
	}

	EXPECT_TRUE(eventState.canceled) << "DownloadCanceled event was not received after Cancel()";
	EXPECT_FALSE(eventState.completed) << "DownloadCompleted should not fire when cancelled";
	EXPECT_GE(cancelToCompletionMs.load(), 0) << "Cancel-to-completion interval was not measured";
	std::cout << "[ArtifactDownloadCancelTest] Cancel-to-Canceled interval: "
		  << cancelToCompletionMs.load() << " ms" << std::endl;
	EXPECT_LT(downloadedArtifacts.size(), artifactFiles.size())
		<< "All artifacts were downloaded before cancel could take effect";
}

TEST_F(ModelTest, ArtifactDownloadCancelBeforeStartTest)
{
	auto &framework = SynchronizationFramework::GetInstance();
	auto &sm = framework.GetSessionManager();

	auto session = sm.GetSession();
	ASSERT_NE(session, nullptr);

	auto [job, setup, scan] = PrepareScanStructure();
	ASSERT_NE(job, nullptr);
	ASSERT_NE(setup, nullptr);
	ASSERT_NE(scan, nullptr);

	auto artifactFiles = CreateArtifactFiles();
	auto artifactIds = UploadArtifactsAndWait(setup, scan, artifactFiles);
	ASSERT_EQ(artifactIds.size(), kArtifactFileNames.size()) << "Upload must succeed before testing download cancel";

	downloadedArtifacts.clear();
	auto downloadDelegate = CreateArtifactDownloadDelegate(setup, artifactIds);

	DownloadEventState eventState;
	BindDownloadEvents(downloadDelegate, eventState);

	std::cout << "[ArtifactDownloadCancelBeforeStartTest] Calling Cancel() before Start()" << std::endl;
	downloadDelegate->Cancel();

	EXPECT_TRUE(eventState.canceled) << "DownloadCanceled event should fire immediately when cancelled before start";

	downloadDelegate->Start();

	using namespace std::chrono_literals;
	std::this_thread::sleep_for(kPostStartSettleTime);

	EXPECT_FALSE(eventState.completed) << "DownloadCompleted should not fire after cancellation before start";
	EXPECT_TRUE(eventState.canceled) << "DownloadCanceled event should have been received";
}

TEST_F(ModelTest, ArtifactDownloadCancelAfterCompletionTest)
{
	auto &framework = SynchronizationFramework::GetInstance();
	auto &sm = framework.GetSessionManager();

	auto session = sm.GetSession();
	ASSERT_NE(session, nullptr);

	auto [job, setup, scan] = PrepareScanStructure();
	ASSERT_NE(job, nullptr);
	ASSERT_NE(setup, nullptr);
	ASSERT_NE(scan, nullptr);

	auto artifactFiles = CreateArtifactFiles();
	auto artifactIds = UploadArtifactsAndWait(setup, scan, artifactFiles);
	ASSERT_EQ(artifactIds.size(), kArtifactFileNames.size()) << "Upload must succeed before testing download cancel";

	downloadedArtifacts.clear();
	auto downloadDelegate = CreateArtifactDownloadDelegate(setup, artifactIds);

	DownloadEventState eventState;
	BindDownloadEvents(downloadDelegate, eventState);

	using namespace std::chrono_literals;
	std::future<bool> downloadResult = std::async(std::launch::async, [&eventState, downloadDelegate]()
	{
		auto startTime = std::chrono::steady_clock::now();
		downloadDelegate->Start();
		while (!eventState.completed)
		{
			std::this_thread::sleep_for(DownloadkPollInterval);
			auto elapsed = std::chrono::duration_cast<std::chrono::seconds>(
				std::chrono::steady_clock::now() - startTime).count();
			if (elapsed > DownloadWaitTimeout.count())
			{
				return false;
			}
		}
		return true;
	});

	ASSERT_TRUE(downloadResult.get()) << "Download did not complete within " << DownloadWaitTimeout.count() << " seconds";
	EXPECT_TRUE(eventState.completed) << "DownloadCompleted event should have been received";
	EXPECT_EQ(downloadedArtifacts.size(), artifactFiles.size())
		<< "All artifacts should have been downloaded";

	std::cout << "[ArtifactDownloadCancelAfterCompletionTest] Calling Cancel() after download completed" << std::endl;
	downloadDelegate->Cancel();

	std::this_thread::sleep_for(kPostCancelSettleTime);

	EXPECT_FALSE(eventState.canceled) << "DownloadCanceled should not fire when cancelled after completion";
}

/*
TEST_F(ModelTest, CascadeModificationTest)
{
	auto &framework = SynchronizationFramework::GetInstance();
	auto &sm = framework.GetSessionManager();
	auto &cm = framework.GetConfigurationManager();
	auto &cache = framework.GetCacheManager();
	auto &gm = framework.GetGraphQLManager();
	constexpr auto serialNumber = "RTC360-123456";

	auto session = sm.GetSession();
	ASSERT_NE(session, nullptr);

	auto job = Cloud::Model::CloudJob::Load(cloudJobId);
	std::cout << "Create job" << std::endl;
	job->AssignRemoteJob(remoteJobId, serialNumber);
	job->SetName("Job001");
	job->SetProjectId(projectId);
	job->SetProjectRootFolderId(rootId);
	ASSERT_TRUE(job->Store());
	ASSERT_NE(job, nullptr);
	cache.Store(job);

	const auto ownerIdentifier = Cloud::Model::CloudJob::CreateOwnerIdentifier(serialNumber, remoteJobId);
	auto setup = std::make_shared<Cloud::Model::CloudSetup>();
	setup->SetLocalId(Base::Uuid::Random());
	setup->SetOwner(ownerIdentifier);
	setup->SetRemoteId(ownerIdentifier, remoteSetupId);
	setup->SetParentJobId(job->GetLocalId());
	setup->SetName("Setup 001");
	setup->SetPosition({1.0, 1.0, 1.0});
	ASSERT_TRUE(setup->Store());
	ASSERT_NE(setup, nullptr);
	cache.Store(setup);

	auto setup2 = std::make_shared<Cloud::Model::CloudSetup>();
	setup2->SetLocalId(Base::Uuid::Random());
	setup2->SetOwner(ownerIdentifier);
	setup2->SetRemoteId(ownerIdentifier, Base::Uuid::Random());
	setup2->SetParentJobId(job->GetLocalId());
	setup2->SetName("Setup 002");
	setup2->SetPosition({2.0, 2.0, 2.0});
	ASSERT_TRUE(setup2->Store());
	ASSERT_NE(setup2, nullptr);
	cache.Store(setup2);

	auto bundle = std::make_shared<Cloud::Model::CloudBundle>();
	bundle->SetLocalId(Base::Uuid::Random());
	bundle->SetName("Bundle 001");
	// FIXME: We are the owner of bundle
	//bundle->SetOwner(serialNumber);
	bundle->SetParentJobId(job->GetLocalId());
	bundle->AddSetup(setup->GetLocalId());
	bundle->AddSetup(setup2->GetLocalId());
	ASSERT_TRUE(bundle->Store());
	ASSERT_NE(bundle, nullptr);
	cache.Store(bundle);

	setup->SetParentBundleId(bundle->GetLocalId());
	setup2->SetParentBundleId(bundle->GetLocalId());
	ASSERT_TRUE(setup->Store());
	ASSERT_TRUE(setup2->Store());
	cache.Store(setup);
	cache.Store(setup2);

	auto loadedJob = Cloud::Model::CloudJob::Load(job->GetId());
	ASSERT_NE(loadedJob, nullptr);

	// FIXME: Test custom metadata
	//EXPECT_EQ(loadedJob->GetRemoteJobIds(), job->GetRemoteJobIds());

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
	auto it = std::find(loadedBundle->GetSetupIds().begin(), loadedBundle->GetSetupIds().end(), setup->GetLocalId());
	ASSERT_NE(it, loadedBundle->GetSetupIds().end());
	it = std::find(loadedBundle->GetSetupIds().begin(), loadedBundle->GetSetupIds().end(), setup2->GetLocalId());
	ASSERT_NE(it, loadedBundle->GetSetupIds().end());

	loadedJob = Cloud::Model::CloudJob::Load(job->GetId());
	loadedSetup = Cloud::Model::CloudSetup::Load(setup->GetId());
	loadedSetup2 = Cloud::Model::CloudSetup::Load(setup2->GetId());
	loadedBundle = Cloud::Model::CloudBundle::Load(bundle->GetId());
	ASSERT_NE(loadedJob, nullptr);
	ASSERT_NE(loadedSetup, nullptr);
	ASSERT_NE(loadedSetup2, nullptr);
	ASSERT_NE(loadedBundle, nullptr);
	EXPECT_LT(loadedJob->GetModificationTime(), loadedJob->GetCascadeModificationTime());
}
*/

TEST_F(ModelTest, TransactionTest)
{
	auto &framework = SynchronizationFramework::GetInstance();
	auto &sm = framework.GetSessionManager();
	auto &cm = framework.GetConfigurationManager();
	auto &cache = framework.GetCacheManager();
	auto &gm = framework.GetGraphQLManager();
	constexpr auto serialNumber = "RTC360-123456";
	Cloud::Model::CloudJob::Ptr job = nullptr;
	Cloud::Model::CloudSetup::Ptr setup = nullptr;
	Cloud::Model::CloudSetup::Ptr setup2 = nullptr;
	Cloud::Model::CloudBundle::Ptr bundle = nullptr;

	auto session = sm.GetSession();
	ASSERT_NE(session, nullptr);

	{
		::Test::Helpers::CacheLocker locker(true);
		job = Cloud::Model::CloudJob::Load(cloudJobId);
		std::cout << "Create job" << std::endl;
		job->AssignRemoteJob(remoteJobId, serialNumber);
		job->SetName("Job001");
		job->SetProjectId(projectId);
		job->SetProjectRootFolderId(rootId);
		ASSERT_TRUE(job->Store());
		ASSERT_NE(job, nullptr);
		cache.Store(job);

		const auto ownerIdentifier = Cloud::Model::CloudJob::CreateOwnerIdentifier(serialNumber, remoteJobId);
		setup = std::make_shared<Cloud::Model::CloudSetup>();
		setup->SetLocalId(Base::Uuid::Random());
		setup->SetOwner(ownerIdentifier);
		setup->SetRemoteId(ownerIdentifier, remoteSetupId);
		setup->SetParentJobId(job->GetLocalId());
		setup->SetName("Setup 001");
		setup->SetPosition({1.0, 1.0, 1.0});
		ASSERT_TRUE(setup->Store());
		ASSERT_NE(setup, nullptr);
		cache.Store(setup);

		setup2 = std::make_shared<Cloud::Model::CloudSetup>();
		setup2->SetLocalId(Base::Uuid::Random());
		setup2->SetOwner(ownerIdentifier);
		setup2->SetRemoteId(ownerIdentifier, Base::Uuid::Random());
		setup2->SetParentJobId(job->GetLocalId());
		setup2->SetName("Setup 002");
		setup2->SetPosition({2.0, 2.0, 2.0});
		ASSERT_TRUE(setup2->Store());
		ASSERT_NE(setup2, nullptr);
		cache.Store(setup2);

		bundle = std::make_shared<Cloud::Model::CloudBundle>();
		bundle->SetLocalId(Base::Uuid::Random());
		bundle->SetName("Bundle 001");
		// FIXME: We are the owner of bundle
		//bundle->SetOwner(ownerIdentifier);
		bundle->SetParentJobId(job->GetLocalId());
		bundle->AddSetup(setup->GetLocalId());
		bundle->AddSetup(setup2->GetLocalId());
		ASSERT_TRUE(bundle->Store());
		ASSERT_NE(bundle, nullptr);
		cache.Store(bundle);

		setup->SetParentBundleId(bundle->GetLocalId());
		setup2->SetParentBundleId(bundle->GetLocalId());
		ASSERT_TRUE(setup->Store());
		ASSERT_TRUE(setup2->Store());
		cache.Store(setup);
		cache.Store(setup2);
	}

	auto loadedJob = Cloud::Model::CloudJob::Load(job->GetId());
	ASSERT_NE(loadedJob, nullptr);

	// FIXME: Test custom metadata
	//EXPECT_EQ(loadedJob->GetRemoteJobIds(), job->GetRemoteJobIds());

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
	auto it = std::find(loadedBundle->GetSetupIds().begin(), loadedBundle->GetSetupIds().end(), setup->GetLocalId());
	ASSERT_NE(it, loadedBundle->GetSetupIds().end());
	it = std::find(loadedBundle->GetSetupIds().begin(), loadedBundle->GetSetupIds().end(), setup2->GetLocalId());
	ASSERT_NE(it, loadedBundle->GetSetupIds().end());
	{
		auto transactionNode = gm.StartTransaction("RollbackTransaction", {{loadedSetup->GetId(), loadedSetup2->GetId()}});
		ASSERT_NE(transactionNode, nullptr);
		ASSERT_EQ(transactionNode->GetType(), Cloud::Model::NodeType::LocksContainer);
		const auto &transactionChildren = transactionNode->GetChildren();
		ASSERT_EQ(transactionChildren.size(), 1);
		const auto lockNode = dynamic_cast<Cloud::Model::LockNode *>(transactionChildren.front().get());
		ASSERT_NE(lockNode, nullptr);
		EXPECT_FALSE(lockNode->GetId().IsNull());
		EXPECT_EQ(lockNode->GetName(), "RollbackTransaction");
		EXPECT_TRUE(lockNode->IsTransactionLock());
		EXPECT_EQ(lockNode->GetChildren().size(), 4);
		auto sceneLocks = gm.ListLocks(job->GetId());
		ASSERT_NE(sceneLocks, nullptr);
		ASSERT_EQ(sceneLocks->GetType(), Cloud::Model::NodeType::LocksContainer);
		const auto &sceneLockChildren = sceneLocks->GetChildren();
		ASSERT_EQ(sceneLockChildren.size(), 1);
		const auto sceneLockNode = dynamic_cast<Cloud::Model::LockNode *>(sceneLockChildren.front().get());
		ASSERT_NE(sceneLockNode, nullptr);
		EXPECT_EQ(sceneLockNode->GetId(), lockNode->GetId());
		EXPECT_EQ(sceneLockNode->GetName(), lockNode->GetName());
		EXPECT_TRUE(sceneLockNode->IsTransactionLock());
		EXPECT_EQ(sceneLockNode->GetChildren().size(), lockNode->GetChildren().size());
		auto rollbackResult = gm.RollbackTransaction(lockNode->GetId());
		ASSERT_NE(rollbackResult, nullptr);
		ASSERT_EQ(rollbackResult->GetType(), Cloud::Model::NodeType::Result);
		EXPECT_EQ(rollbackResult->GetId(), lockNode->GetId());
	}
	{
		auto transactionNode = gm.StartTransaction("AddLock", {{loadedSetup->GetId()}});
		ASSERT_NE(transactionNode, nullptr);
		ASSERT_EQ(transactionNode->GetType(), Cloud::Model::NodeType::LocksContainer);
		const auto &transactionChildren = transactionNode->GetChildren();
		ASSERT_EQ(transactionChildren.size(), 1);
		auto lockNode = dynamic_cast<Cloud::Model::LockNode *>(transactionChildren.front().get());
		ASSERT_NE(lockNode, nullptr);
		EXPECT_FALSE(lockNode->GetId().IsNull());
		EXPECT_EQ(lockNode->GetName(), "AddLock");
		EXPECT_TRUE(lockNode->IsTransactionLock());
		EXPECT_EQ(lockNode->GetChildren().size(), 2);
		auto addLockNode = gm.AddToSceneLock(lockNode->GetId(), {{loadedSetup2->GetId()}});
		ASSERT_NE(addLockNode, nullptr);
		ASSERT_EQ(addLockNode->GetType(), Cloud::Model::NodeType::LocksContainer);
		const auto &addLockChildren = addLockNode->GetChildren();
		ASSERT_EQ(addLockChildren.size(), 1);
		lockNode = dynamic_cast<Cloud::Model::LockNode *>(addLockChildren.front().get());
		auto sceneLocks = gm.ListLocks(job->GetId());
		ASSERT_NE(sceneLocks, nullptr);
		ASSERT_EQ(sceneLocks->GetType(), Cloud::Model::NodeType::LocksContainer);
		const auto &sceneLockChildren = sceneLocks->GetChildren();
		ASSERT_EQ(sceneLockChildren.size(), 1);
		const auto sceneLockNode = dynamic_cast<Cloud::Model::LockNode *>(sceneLockChildren.front().get());
		ASSERT_NE(sceneLockNode, nullptr);
		EXPECT_EQ(sceneLockNode->GetId(), lockNode->GetId());
		EXPECT_EQ(sceneLockNode->GetName(), lockNode->GetName());
		EXPECT_TRUE(sceneLockNode->IsTransactionLock());
		EXPECT_EQ(sceneLockNode->GetChildren().size(), lockNode->GetChildren().size());
		auto rollbackResult = gm.RollbackTransaction(lockNode->GetId());
		ASSERT_NE(rollbackResult, nullptr);
		ASSERT_EQ(rollbackResult->GetType(), Cloud::Model::NodeType::Result);
		EXPECT_EQ(rollbackResult->GetId(), lockNode->GetId());
	}
	{
		auto createLockNode = gm.CreateLock("SimpleLock", {{loadedSetup->GetId(), loadedSetup2->GetId()}});
		ASSERT_NE(createLockNode, nullptr);
		ASSERT_EQ(createLockNode->GetType(), Cloud::Model::NodeType::LocksContainer);
		const auto &containerChildren = createLockNode->GetChildren();
		ASSERT_EQ(containerChildren.size(), 1);
		const auto lockNode = dynamic_cast<Cloud::Model::LockNode *>(containerChildren.front().get());
		ASSERT_NE(lockNode, nullptr);
		EXPECT_FALSE(lockNode->GetId().IsNull());
		EXPECT_EQ(lockNode->GetName(), "SimpleLock");
		EXPECT_FALSE(lockNode->IsTransactionLock());
		EXPECT_EQ(lockNode->GetChildren().size(), 2);
		auto sceneLocks = gm.ListLocks(job->GetId());
		ASSERT_NE(sceneLocks, nullptr);
		ASSERT_EQ(sceneLocks->GetType(), Cloud::Model::NodeType::LocksContainer);
		const auto &sceneLockChildren = sceneLocks->GetChildren();
		ASSERT_EQ(sceneLockChildren.size(), 1);
		const auto sceneLockNode = dynamic_cast<Cloud::Model::LockNode *>(sceneLockChildren.front().get());
		ASSERT_NE(sceneLockNode, nullptr);
		EXPECT_EQ(sceneLockNode->GetId(), lockNode->GetId());
		EXPECT_EQ(sceneLockNode->GetName(), lockNode->GetName());
		EXPECT_FALSE(sceneLockNode->IsTransactionLock());
		EXPECT_EQ(sceneLockNode->GetChildren().size(), lockNode->GetChildren().size());
		auto releaseResult = gm.ReleaseLock(lockNode->GetId());
		ASSERT_NE(releaseResult, nullptr);
		ASSERT_EQ(releaseResult->GetType(), Cloud::Model::NodeType::Result);
		EXPECT_EQ(releaseResult->GetId(), lockNode->GetId());
	}
	{
		auto transactionNode = gm.StartTransaction("CommitTransaction", {{loadedSetup->GetId()}});
		ASSERT_NE(transactionNode, nullptr);
		ASSERT_EQ(transactionNode->GetType(), Cloud::Model::NodeType::LocksContainer);
		const auto &transactionChildren = transactionNode->GetChildren();
		ASSERT_EQ(transactionChildren.size(), 1);
		const auto lockNode = dynamic_cast<Cloud::Model::LockNode *>(transactionChildren.front().get());
		ASSERT_NE(lockNode, nullptr);
		EXPECT_FALSE(lockNode->GetId().IsNull());
		EXPECT_EQ(lockNode->GetName(), "CommitTransaction");
		EXPECT_TRUE(lockNode->IsTransactionLock());
		const auto &lockChildren = lockNode->GetChildren();
		EXPECT_EQ(lockChildren.size(), 2);
		Base::Uuid newId;
		for (const auto &child : lockChildren)
		{
			if (child->GetOriginalId() == loadedSetup->GetId() && child->GetId() != loadedSetup->GetId())
			{
				newId = child->GetId();
			}
		}
		ASSERT_FALSE(newId.IsNull());
		auto commitResult = gm.CommitTransaction(lockNode->GetId());
		ASSERT_NE(commitResult, nullptr);
		ASSERT_EQ(commitResult->GetType(), Cloud::Model::NodeType::Result);
		EXPECT_EQ(commitResult->GetId(), lockNode->GetId());

		auto updatedSetup = Cloud::Model::CloudSetup::Load(newId);
		ASSERT_NE(updatedSetup, nullptr);
		EXPECT_EQ(updatedSetup->GetName(), loadedSetup->GetName());
		EXPECT_EQ(updatedSetup->GetOwnedRemoteId(), loadedSetup->GetOwnedRemoteId());
		EXPECT_EQ(updatedSetup->GetParentBundleId(), loadedSetup->GetParentBundleId());
	}
}

TEST_F(ModelTest, TransactionExperiments)
{
	auto &framework = SynchronizationFramework::GetInstance();
	auto &sm = framework.GetSessionManager();
	auto &cm = framework.GetConfigurationManager();
	auto &cache = framework.GetCacheManager();
	auto &gm = framework.GetGraphQLManager();
	constexpr auto serialNumber = "RTC360-123456";
	Cloud::Model::CloudJob::Ptr job = nullptr;
	Cloud::Model::CloudSetup::Ptr setup = nullptr;
	Cloud::Model::CloudSetup::Ptr setup2 = nullptr;
	Cloud::Model::CloudBundle::Ptr bundle = nullptr;

	auto session = sm.GetSession();
	ASSERT_NE(session, nullptr);

	{
		::Test::Helpers::CacheLocker locker(true);
		job = Cloud::Model::CloudJob::Load(cloudJobId);
		std::cout << "Create job" << std::endl;
		job->AssignRemoteJob(remoteJobId, serialNumber);
		job->SetName("Job001");
		job->SetProjectId(projectId);
		job->SetProjectRootFolderId(rootId);
		ASSERT_TRUE(job->Store());
		ASSERT_NE(job, nullptr);
		cache.Store(job);

		const auto ownerIdentifier = Cloud::Model::CloudJob::CreateOwnerIdentifier(serialNumber, remoteJobId);
		setup = std::make_shared<Cloud::Model::CloudSetup>();
		setup->SetLocalId(Base::Uuid::Random());
		setup->SetOwner(ownerIdentifier);
		setup->SetRemoteId(ownerIdentifier, remoteSetupId);
		setup->SetParentJobId(job->GetLocalId());
		setup->SetName("Setup 001");
		setup->SetPosition({1.0, 1.0, 1.0});
		ASSERT_TRUE(setup->Store());
		ASSERT_NE(setup, nullptr);
		cache.Store(setup);

		setup2 = std::make_shared<Cloud::Model::CloudSetup>();
		setup2->SetLocalId(Base::Uuid::Random());
		setup2->SetOwner(ownerIdentifier);
		setup2->SetRemoteId(ownerIdentifier, Base::Uuid::Random());
		setup2->SetParentJobId(job->GetLocalId());
		setup2->SetName("Setup 002");
		setup2->SetPosition({2.0, 2.0, 2.0});
		ASSERT_TRUE(setup2->Store());
		ASSERT_NE(setup2, nullptr);
		cache.Store(setup2);

		bundle = std::make_shared<Cloud::Model::CloudBundle>();
		bundle->SetLocalId(Base::Uuid::Random());
		bundle->SetName("Bundle 001");
		// FIXME: We are the owner of bundle
		//bundle->SetOwner(serialNumber);
		bundle->SetParentJobId(job->GetLocalId());
		bundle->AddSetup(setup->GetLocalId());
		bundle->AddSetup(setup2->GetLocalId());
		ASSERT_TRUE(bundle->Store());
		ASSERT_NE(bundle, nullptr);
		cache.Store(bundle);

		setup->SetParentBundleId(bundle->GetLocalId());
		setup2->SetParentBundleId(bundle->GetLocalId());
		ASSERT_TRUE(setup->Store());
		ASSERT_TRUE(setup2->Store());
		cache.Store(setup);
		cache.Store(setup2);
	}

	auto loadedJob = Cloud::Model::CloudJob::Load(job->GetId());
	ASSERT_NE(loadedJob, nullptr);

	// FIXME: Test custom metadata
	//EXPECT_EQ(loadedJob->GetRemoteJobIds(), job->GetRemoteJobIds());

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
	auto it = std::find(loadedBundle->GetSetupIds().begin(), loadedBundle->GetSetupIds().end(), setup->GetLocalId());
	ASSERT_NE(it, loadedBundle->GetSetupIds().end());
	it = std::find(loadedBundle->GetSetupIds().begin(), loadedBundle->GetSetupIds().end(), setup2->GetLocalId());
	ASSERT_NE(it, loadedBundle->GetSetupIds().end());
	{
		auto transactionNode = gm.StartTransaction("RollbackTransaction", {{loadedSetup->GetId(), loadedSetup2->GetId()}});
		ASSERT_NE(transactionNode, nullptr);
		ASSERT_EQ(transactionNode->GetType(), Cloud::Model::NodeType::LocksContainer);
		const auto &transactionChildren = transactionNode->GetChildren();
		ASSERT_EQ(transactionChildren.size(), 1);
		const auto lockNode = dynamic_cast<Cloud::Model::LockNode *>(transactionChildren.front().get());
		ASSERT_NE(lockNode, nullptr);
		EXPECT_FALSE(lockNode->GetId().IsNull());
		EXPECT_EQ(lockNode->GetName(), "RollbackTransaction");
		EXPECT_TRUE(lockNode->IsTransactionLock());
		EXPECT_EQ(lockNode->GetChildren().size(), 4);
		auto sceneLocks = gm.ListLocks(job->GetId());
		ASSERT_NE(sceneLocks, nullptr);
		ASSERT_EQ(sceneLocks->GetType(), Cloud::Model::NodeType::LocksContainer);
		const auto &sceneLockChildren = sceneLocks->GetChildren();
		ASSERT_EQ(sceneLockChildren.size(), 1);
		const auto sceneLockNode = dynamic_cast<Cloud::Model::LockNode *>(sceneLockChildren.front().get());
		ASSERT_NE(sceneLockNode, nullptr);
		EXPECT_EQ(sceneLockNode->GetId(), lockNode->GetId());
		EXPECT_EQ(sceneLockNode->GetName(), lockNode->GetName());
		EXPECT_TRUE(sceneLockNode->IsTransactionLock());
		EXPECT_EQ(sceneLockNode->GetChildren().size(), lockNode->GetChildren().size());
		auto rollbackResult = gm.RollbackTransaction(lockNode->GetId());
		ASSERT_NE(rollbackResult, nullptr);
		ASSERT_EQ(rollbackResult->GetType(), Cloud::Model::NodeType::Result);
		EXPECT_EQ(rollbackResult->GetId(), lockNode->GetId());
	}
	{
		auto transactionNode = gm.StartTransaction("AddLock", {{loadedSetup->GetId()}});
		ASSERT_NE(transactionNode, nullptr);
		ASSERT_EQ(transactionNode->GetType(), Cloud::Model::NodeType::LocksContainer);
		const auto &transactionChildren = transactionNode->GetChildren();
		ASSERT_EQ(transactionChildren.size(), 1);
		auto lockNode = dynamic_cast<Cloud::Model::LockNode *>(transactionChildren.front().get());
		ASSERT_NE(lockNode, nullptr);
		EXPECT_FALSE(lockNode->GetId().IsNull());
		EXPECT_EQ(lockNode->GetName(), "AddLock");
		EXPECT_TRUE(lockNode->IsTransactionLock());
		EXPECT_EQ(lockNode->GetChildren().size(), 2);
		auto addLockNode = gm.AddToSceneLock(lockNode->GetId(), {{loadedSetup2->GetId()}});
		ASSERT_NE(addLockNode, nullptr);
		ASSERT_EQ(addLockNode->GetType(), Cloud::Model::NodeType::LocksContainer);
		const auto &addLockChildren = addLockNode->GetChildren();
		ASSERT_EQ(addLockChildren.size(), 1);
		lockNode = dynamic_cast<Cloud::Model::LockNode *>(addLockChildren.front().get());
		auto sceneLocks = gm.ListLocks(job->GetId());
		ASSERT_NE(sceneLocks, nullptr);
		ASSERT_EQ(sceneLocks->GetType(), Cloud::Model::NodeType::LocksContainer);
		const auto &sceneLockChildren = sceneLocks->GetChildren();
		ASSERT_EQ(sceneLockChildren.size(), 1);
		const auto sceneLockNode = dynamic_cast<Cloud::Model::LockNode *>(sceneLockChildren.front().get());
		ASSERT_NE(sceneLockNode, nullptr);
		EXPECT_EQ(sceneLockNode->GetId(), lockNode->GetId());
		EXPECT_EQ(sceneLockNode->GetName(), lockNode->GetName());
		EXPECT_TRUE(sceneLockNode->IsTransactionLock());
		EXPECT_EQ(sceneLockNode->GetChildren().size(), lockNode->GetChildren().size());
		auto rollbackResult = gm.RollbackTransaction(lockNode->GetId());
		ASSERT_NE(rollbackResult, nullptr);
		ASSERT_EQ(rollbackResult->GetType(), Cloud::Model::NodeType::Result);
		EXPECT_EQ(rollbackResult->GetId(), lockNode->GetId());
	}
	{
		auto createLockNode = gm.CreateLock("SimpleLock", {{loadedSetup->GetId(), loadedSetup2->GetId()}});
		ASSERT_NE(createLockNode, nullptr);
		ASSERT_EQ(createLockNode->GetType(), Cloud::Model::NodeType::LocksContainer);
		const auto &containerChildren = createLockNode->GetChildren();
		ASSERT_EQ(containerChildren.size(), 1);
		const auto lockNode = dynamic_cast<Cloud::Model::LockNode *>(containerChildren.front().get());
		ASSERT_NE(lockNode, nullptr);
		EXPECT_FALSE(lockNode->GetId().IsNull());
		EXPECT_EQ(lockNode->GetName(), "SimpleLock");
		EXPECT_FALSE(lockNode->IsTransactionLock());
		EXPECT_EQ(lockNode->GetChildren().size(), 2);
		auto sceneLocks = gm.ListLocks(job->GetId());
		ASSERT_NE(sceneLocks, nullptr);
		ASSERT_EQ(sceneLocks->GetType(), Cloud::Model::NodeType::LocksContainer);
		const auto &sceneLockChildren = sceneLocks->GetChildren();
		ASSERT_EQ(sceneLockChildren.size(), 1);
		const auto sceneLockNode = dynamic_cast<Cloud::Model::LockNode *>(sceneLockChildren.front().get());
		ASSERT_NE(sceneLockNode, nullptr);
		EXPECT_EQ(sceneLockNode->GetId(), lockNode->GetId());
		EXPECT_EQ(sceneLockNode->GetName(), lockNode->GetName());
		EXPECT_FALSE(sceneLockNode->IsTransactionLock());
		EXPECT_EQ(sceneLockNode->GetChildren().size(), lockNode->GetChildren().size());
		auto releaseResult = gm.ReleaseLock(lockNode->GetId());
		ASSERT_NE(releaseResult, nullptr);
		ASSERT_EQ(releaseResult->GetType(), Cloud::Model::NodeType::Result);
		EXPECT_EQ(releaseResult->GetId(), lockNode->GetId());
	}
	{
		auto transactionNode = gm.StartTransaction("CommitTransaction", {{loadedSetup->GetId()}});
		ASSERT_NE(transactionNode, nullptr);
		ASSERT_EQ(transactionNode->GetType(), Cloud::Model::NodeType::LocksContainer);
		const auto &transactionChildren = transactionNode->GetChildren();
		ASSERT_EQ(transactionChildren.size(), 1);
		const auto lockNode = dynamic_cast<Cloud::Model::LockNode *>(transactionChildren.front().get());
		ASSERT_NE(lockNode, nullptr);
		EXPECT_FALSE(lockNode->GetId().IsNull());
		EXPECT_EQ(lockNode->GetName(), "CommitTransaction");
		EXPECT_TRUE(lockNode->IsTransactionLock());
		const auto &lockChildren = lockNode->GetChildren();
		EXPECT_EQ(lockChildren.size(), 2);
		Base::Uuid newId;
		for (const auto &child : lockChildren)
		{
			if (child->GetOriginalId() == loadedSetup->GetId() && child->GetId() != loadedSetup->GetId())
			{
				newId = child->GetId();
			}
		}
		ASSERT_FALSE(newId.IsNull());
		auto commitResult = gm.CommitTransaction(lockNode->GetId());
		ASSERT_NE(commitResult, nullptr);
		ASSERT_EQ(commitResult->GetType(), Cloud::Model::NodeType::Result);
		EXPECT_EQ(commitResult->GetId(), lockNode->GetId());

		auto updatedSetup = Cloud::Model::CloudSetup::Load(newId);
		ASSERT_NE(updatedSetup, nullptr);
		EXPECT_EQ(updatedSetup->GetName(), loadedSetup->GetName());
		EXPECT_EQ(updatedSetup->GetOwnedRemoteId(), loadedSetup->GetOwnedRemoteId());
		EXPECT_EQ(updatedSetup->GetParentBundleId(), loadedSetup->GetParentBundleId());
	}
}

TEST_F(ModelTest, CloudTagAsChildOfCloudJob)
{
	auto &framework = SynchronizationFramework::GetInstance();
	auto &cache = framework.GetCacheManager();

	auto job = PrepareTestJob("TagTestJob");
	ASSERT_NE(job, nullptr);
	ASSERT_TRUE(job->Store());
	{
		::Test::Helpers::CacheLocker locker(true);
		cache.Store(job);
	}
	ASSERT_FALSE(job->GetSceneRootId().IsNull());

	// Create and store a CloudTag under the job (SceneRootNode)
	const TagParams jobTagParams = {.parentId = job->GetLocalId(), .name = "JobTag", .description = "Tag under job",
		 .position = {10.0, 20.0, 30.0}, .cameraPosition = {1.0, 2.0, 3.0}};
	const std::vector<AttachmentParams> jobTagAttachments = {
		{.localFileReference = "test_document.pdf", .mimeType = "application/pdf", .type = Cloud::Model::AttachmentType::Document},
		{.localFileReference = "test_image.jpg", .mimeType = "image/jpeg", .type = Cloud::Model::AttachmentType::Picture},
		{.localFileReference = "test_video.mp4", .mimeType = "video/mp4", .type = Cloud::Model::AttachmentType::Video}};
	auto tag = CreateTestTag(jobTagParams, jobTagAttachments);
	ASSERT_TRUE(tag->Store());
	ASSERT_FALSE(tag->GetId().IsNull());

	// Load the tag back and verify
	auto loadedTag = LoadTestTag(tag->GetId(), job->GetLocalId());
	VerifyTag(loadedTag, jobTagParams);
	VerifyTagAttachments(loadedTag, jobTagAttachments);

	// Update the tag and verify the update persists
	const TagParams updatedJobTagParams = {.parentId = job->GetLocalId(), .name = "UpdatedJobTag", .description = "Tag under job",
		 .position = {11.0, 22.0, 33.0}, .cameraPosition = {4.0, 5.0, 6.0}};
	tag->SetName(updatedJobTagParams.name);
	tag->SetPosition(updatedJobTagParams.position);
	tag->SetCameraPosition(updatedJobTagParams.cameraPosition);
	ASSERT_TRUE(tag->Store());

	auto reloadedTag = LoadTestTag(tag->GetId(), job->GetLocalId());
	VerifyTag(reloadedTag, updatedJobTagParams);
	VerifyTagAttachments(reloadedTag, jobTagAttachments);

	// Cleanup and verify removal
	ASSERT_TRUE(tag->Remove());
	auto removedTag = std::make_shared<Cloud::Model::CloudTag>();
	removedTag->SetId(tag->GetId());
	removedTag->SetParentId(job->GetLocalId());
	EXPECT_FALSE(removedTag->Load());
}

TEST_F(ModelTest, CloudTagAsChildOfCloudSetup)
{
	auto &framework = SynchronizationFramework::GetInstance();
	auto &cache = framework.GetCacheManager();

	auto job = PrepareTestJob("TagTestJob");
	ASSERT_NE(job, nullptr);

	auto setup = CreateTestSetup(job, {.name = "TagTestSetup", .position = {1.0, 1.0, 1.0}, .remoteId = remoteSetupId});
	ASSERT_TRUE(job->Store());
	{
		::Test::Helpers::CacheLocker locker(true);
		cache.Store(job);
		ASSERT_TRUE(setup->Store());
		cache.Store(setup);
	}
	ASSERT_FALSE(setup->GetId().IsNull());

	// Create and store a CloudTag under the setup (SceneGroupNode)
	const TagParams setupTagParams = {.parentId = setup->GetLocalId(), .name = "SetupTag", .description = "Tag under setup",
		 .position = {50.0, 60.0, 70.0}, .cameraPosition = {5.0, 6.0, 7.0}};
	const std::vector<AttachmentParams> setupTagAttachments = {
		{.localFileReference = "test_audio.mp3", .mimeType = "audio/mpeg", .type = Cloud::Model::AttachmentType::Audio},
		{.localFileReference = "test_notes.txt", .mimeType = "text/plain", .type = Cloud::Model::AttachmentType::Text}};
	auto tag = CreateTestTag(setupTagParams, setupTagAttachments);
	ASSERT_TRUE(tag->Store());
	ASSERT_FALSE(tag->GetId().IsNull());

	// Load the tag back and verify
	auto loadedTag = LoadTestTag(tag->GetId(), setup->GetLocalId());
	VerifyTag(loadedTag, setupTagParams);
	VerifyTagAttachments(loadedTag, setupTagAttachments);

	// Update the tag and verify the update persists
	const TagParams updatedSetupTagParams = {.parentId = setup->GetId(), .name = "UpdatedSetupTag", .description = "Tag under setup",
		 .position = {55.0, 66.0, 77.0}, .cameraPosition = {15.0, 16.0, 17.0}};
	tag->SetName(updatedSetupTagParams.name);
	tag->SetPosition(updatedSetupTagParams.position);
	tag->SetCameraPosition(updatedSetupTagParams.cameraPosition);
	ASSERT_TRUE(tag->Store());

	auto reloadedTag = LoadTestTag(tag->GetId(), setup->GetLocalId());
	VerifyTag(reloadedTag, updatedSetupTagParams);
	VerifyTagAttachments(reloadedTag, setupTagAttachments);

	// Cleanup and verify removal
	ASSERT_TRUE(tag->Remove());
	auto removedTag = std::make_shared<Cloud::Model::CloudTag>();
	removedTag->SetId(tag->GetId());
	removedTag->SetParentId(setup->GetLocalId());
	EXPECT_FALSE(removedTag->Load());
}

TEST_F(ModelTest, MultipleCloudTagsPerJobAndSetup)
{
	auto &framework = SynchronizationFramework::GetInstance();
	auto &cache = framework.GetCacheManager();

	auto job = PrepareTestJob("MultiTagTestJob");
	ASSERT_NE(job, nullptr);

	auto setup = CreateTestSetup(job, {.name = "MultiTagTestSetup", .position = {1.0, 1.0, 1.0}, .remoteId = remoteSetupId});
	ASSERT_TRUE(job->Store());
	{
		::Test::Helpers::CacheLocker locker(true);
		cache.Store(job);
		ASSERT_TRUE(setup->Store());
		cache.Store(setup);
	}

	// Create multiple tags under job (SceneRootNode)
	std::vector<Cloud::Model::CloudTag::Ptr> jobTags;
	std::vector<TagParams> jobTagParams;
	std::vector<std::vector<AttachmentParams>> jobTagAttachments;
	for (int i = 0; i < 3; ++i)
	{
		TagParams params = {.parentId = job->GetLocalId(),
			 .name = "JobTag_" + std::to_string(i),
			 .description = "Job tag number " + std::to_string(i),
			 .position = {10.0 * i, 20.0 * i, 30.0 * i},
			 .cameraPosition = {1.0 * i, 2.0 * i, 3.0 * i}};
		std::vector<AttachmentParams> attachments = {
			{.localFileReference = "image_" + std::to_string(i) + ".png",
			 .mimeType = "image/png",
			 .type = Cloud::Model::AttachmentType::Picture}};
		auto tag = CreateTestTag(params, attachments);
		ASSERT_TRUE(tag->Store());
		ASSERT_FALSE(tag->GetId().IsNull());
		jobTags.push_back(tag);
		jobTagParams.push_back(params);
		jobTagAttachments.push_back(attachments);
	}

	// Create multiple tags under setup (SceneGroupNode)
	std::vector<Cloud::Model::CloudTag::Ptr> setupTags;
	std::vector<TagParams> setupTagParams;
	std::vector<std::vector<AttachmentParams>> setupTagAttachments;
	for (int i = 0; i < 2; ++i)
	{
		TagParams params = {.parentId = setup->GetLocalId(),
			 .name = "SetupTag_" + std::to_string(i),
			 .description = "Setup tag number " + std::to_string(i),
			 .position = {50.0 + i, 60.0 + i, 70.0 + i},
			 .cameraPosition = {5.0 + i, 6.0 + i, 7.0 + i}};
		std::vector<AttachmentParams> attachments = {
			{.localFileReference = "document_" + std::to_string(i) + ".pdf",
			 .mimeType = "application/pdf",
			 .type = Cloud::Model::AttachmentType::Document}};
		auto tag = CreateTestTag(params, attachments);
		ASSERT_TRUE(tag->Store());
		ASSERT_FALSE(tag->GetId().IsNull());
		setupTags.push_back(tag);
		setupTagParams.push_back(params);
		setupTagAttachments.push_back(attachments);
	}

	// Verify all job tags can be loaded independently
	for (int i = 0; i < 3; ++i)
	{
		auto loadedTag = LoadTestTag(jobTags[i]->GetId(), job->GetLocalId());
		VerifyTag(loadedTag, jobTagParams[i]);
		VerifyTagAttachments(loadedTag, jobTagAttachments[i]);
	}

	// Verify all setup tags can be loaded independently
	for (int i = 0; i < 2; ++i)
	{
		auto loadedTag = LoadTestTag(setupTags[i]->GetId(), setup->GetLocalId());
		VerifyTag(loadedTag, setupTagParams[i]);
		VerifyTagAttachments(loadedTag, setupTagAttachments[i]);
	}

	// Verify tag IDs are all distinct
	std::set<std::string> allIds;
	for (const auto &tag : jobTags)
	{
		allIds.insert(tag->GetId().ToString());
	}
	for (const auto &tag : setupTags)
	{
		allIds.insert(tag->GetId().ToString());
	}
	EXPECT_EQ(allIds.size(), 5);

	// Cleanup and verify removal
	for (const auto &tag : jobTags)
	{
		ASSERT_TRUE(tag->Remove());
		auto removedTag = std::make_shared<Cloud::Model::CloudTag>();
		removedTag->SetId(tag->GetId());
		removedTag->SetParentId(job->GetLocalId());
		EXPECT_FALSE(removedTag->Load());
	}
	for (const auto &tag : setupTags)
	{
		ASSERT_TRUE(tag->Remove());
		auto removedTag = std::make_shared<Cloud::Model::CloudTag>();
		removedTag->SetId(tag->GetId());
		removedTag->SetParentId(setup->GetLocalId());
		EXPECT_FALSE(removedTag->Load());
	}
}

TEST_F(ModelTest, CloudTagWithFieldsAndCategories)
{
	auto &framework = SynchronizationFramework::GetInstance();
	auto &cache = framework.GetCacheManager();

	auto job = PrepareTestJob("FieldsCategoriesTagTestJob");
	ASSERT_NE(job, nullptr);
	ASSERT_TRUE(job->Store());
	{
		::Test::Helpers::CacheLocker locker(true);
		cache.Store(job);
	}

	// Create tag categories using CloudTagCategory
	auto category1 = std::make_shared<Cloud::Model::CloudTagCategory>();
	category1->SetProjectId(projectId);
	category1->SetName("Priority");
	category1->SetPriority(1);
	category1->AddValue({Base::Uuid::Null(), "High", "#FF0000"});
	category1->AddValue({Base::Uuid::Null(), "Medium", "#FFFF00"});
	category1->AddValue({Base::Uuid::Null(), "Low", "#00FF00"});
	ASSERT_TRUE(category1->Store());
	ASSERT_FALSE(category1->GetId().IsNull());
	ASSERT_EQ(category1->GetValues().size(), 3);

	auto category2 = std::make_shared<Cloud::Model::CloudTagCategory>();
	category2->SetProjectId(projectId);
	category2->SetName("Status");
	category2->SetPriority(2);
	category2->AddValue({Base::Uuid::Null(), "Open", "#0000FF"});
	category2->AddValue({Base::Uuid::Null(), "Closed", "#808080"});
	ASSERT_TRUE(category2->Store());
	ASSERT_FALSE(category2->GetId().IsNull());
	ASSERT_EQ(category2->GetValues().size(), 2);

	// Create field labels using CloudTagFieldLabel
	auto fieldLabel1 = std::make_shared<Cloud::Model::CloudTagFieldLabel>();
	fieldLabel1->SetProjectId(projectId);
	fieldLabel1->SetName("Inspector");
	fieldLabel1->SetPriority(1);
	ASSERT_TRUE(fieldLabel1->Store());
	ASSERT_FALSE(fieldLabel1->GetId().IsNull());

	auto fieldLabel2 = std::make_shared<Cloud::Model::CloudTagFieldLabel>();
	fieldLabel2->SetProjectId(projectId);
	fieldLabel2->SetName("Notes");
	fieldLabel2->SetPriority(2);
	ASSERT_TRUE(fieldLabel2->Store());
	ASSERT_FALSE(fieldLabel2->GetId().IsNull());

	// Create a tag with categories and fields
	const TagParams categorizedTagParams = {.parentId = job->GetLocalId(), .name = "CategorizedTag",
		 .description = "Tag with categories and fields",
		 .position = {100.0, 200.0, 300.0}, .cameraPosition = {10.0, 20.0, 30.0}};
	const std::vector<AttachmentParams> categorizedTagAttachments = {
		{.localFileReference = "measurement_data.bin",
		 .mimeType = "application/octet-stream",
		 .type = Cloud::Model::AttachmentType::Measurement}};
	auto tag = CreateTestTag(categorizedTagParams, categorizedTagAttachments);

	// Assign category values and fields before storing
	const auto &category1Values = category1->GetValues();
	ASSERT_FALSE(category1Values.empty());
	tag->AddCategory(category1->GetId(), category1Values[0].m_value);

	const auto &category2Values = category2->GetValues();
	ASSERT_FALSE(category2Values.empty());
	tag->AddCategory(category2->GetId(), category2Values[1].m_value);

	Cloud::Model::TagField field1;
	field1.m_fieldLabelId = fieldLabel1->GetId();
	field1.m_value = "John Doe";
	tag->AddTagField(field1);

	Cloud::Model::TagField field2;
	field2.m_fieldLabelId = fieldLabel2->GetId();
	field2.m_value = "Crack observed on north wall";
	tag->AddTagField(field2);

	ASSERT_TRUE(tag->Store());

	// Load the tag back and verify
	auto loadedTag = LoadTestTag(tag->GetId(), job->GetLocalId());
	VerifyTag(loadedTag, categorizedTagParams);
	VerifyTagAttachments(loadedTag, categorizedTagAttachments);

	// Verify categories were loaded with correct assignments
	ASSERT_EQ(loadedTag->GetCategories().size(), 2);
	const auto &loadedCategories = loadedTag->GetCategories();
	auto hasCategory = [&loadedCategories](const Base::Uuid &categoryId, const std::string &value) {
		return std::any_of(loadedCategories.begin(), loadedCategories.end(),
				   [&](const auto &c) { return c.first == categoryId && c.second == value; });
	};
	EXPECT_TRUE(hasCategory(category1->GetId(), category1Values[0].m_value));
	EXPECT_TRUE(hasCategory(category2->GetId(), category2Values[1].m_value));

	// Verify tag fields were loaded with correct values
	ASSERT_EQ(loadedTag->GetTagFields().size(), 2);
	const auto &loadedFields = loadedTag->GetTagFields();
	auto hasField = [&loadedFields](const Base::Uuid &fieldLabelId, const std::string &value) {
		return std::any_of(loadedFields.begin(), loadedFields.end(),
				   [&](const auto &f) { return f.m_fieldLabelId == fieldLabelId && f.m_value == value; });
	};
	EXPECT_TRUE(hasField(fieldLabel1->GetId(), "John Doe"));
	EXPECT_TRUE(hasField(fieldLabel2->GetId(), "Crack observed on north wall"));

	// Cleanup and verify removal
	ASSERT_TRUE(tag->Remove());
	auto removedTag = std::make_shared<Cloud::Model::CloudTag>();
	removedTag->SetId(tag->GetId());
	removedTag->SetParentId(job->GetLocalId());
	EXPECT_FALSE(removedTag->Load());
}

TEST_F(ModelTest, DeepLoadCloudJobWithTags)
{
	auto &framework = SynchronizationFramework::GetInstance();
	auto &cache = framework.GetCacheManager();

	auto job = PrepareTestJob("DeepLoadJobTagsTest");
	ASSERT_NE(job, nullptr);
	ASSERT_TRUE(job->Store());
	{
		::Test::Helpers::CacheLocker locker(true);
		cache.Store(job);
	}

	std::cout << "Creating and storing 3 tags under the job" << std::endl;
	std::vector<TagParams> tagParams;
	std::vector<std::vector<AttachmentParams>> tagAttachments;
	std::vector<Cloud::Model::CloudTag::Ptr> tags;
	for (int i = 0; i < 3; ++i)
	{
		TagParams params = {.parentId = job->GetLocalId(),
			 .name = "DeepJobTag_" + std::to_string(i),
			 .description = "Deep load job tag " + std::to_string(i),
			 .position = {10.0 * i, 20.0 * i, 30.0 * i},
			 .cameraPosition = {1.0 * i, 2.0 * i, 3.0 * i}};
		std::vector<AttachmentParams> attachments = {
			{.localFileReference = "deep_img_" + std::to_string(i) + ".png",
			 .mimeType = "image/png",
			 .type = Cloud::Model::AttachmentType::Picture}};
		auto tag = CreateTestTag(params, attachments);
		ASSERT_TRUE(tag->Store());
		ASSERT_FALSE(tag->GetId().IsNull());
		tags.push_back(tag);
		tagParams.push_back(params);
		tagAttachments.push_back(attachments);
	}

	std::cout << "Calling CloudJob::DeepLoad and verifying result count" << std::endl;
	auto loadedObjects = Cloud::Model::CloudJob::DeepLoad(cloudJobId);
	ASSERT_EQ(loadedObjects.size(), 4); // job + 3 tags

	auto loadedJob = std::dynamic_pointer_cast<Cloud::Model::CloudJob>(loadedObjects[0]);
	ASSERT_NE(loadedJob, nullptr);
	EXPECT_EQ(loadedJob->GetName(), "DeepLoadJobTagsTest");

	std::cout << "Verifying all deep-loaded tags match expected data" << std::endl;
	Cloud::Model::CloudObject::LoadedObjects loadedTags(loadedObjects.begin() + 1, loadedObjects.end());
	VerifyDeepLoadedTags(loadedTags, tagParams, tagAttachments);

	for (const auto &originalTag : tags)
	{
		auto found = FindLoadedTag(loadedTags, originalTag->GetName());
		ASSERT_NE(found, nullptr) << "Original tag not found: " << originalTag->GetName();
		EXPECT_EQ(found->GetId(), originalTag->GetId());
	}

	std::cout << "Removing tag[1] ('" << tagParams[1].name << "')" << std::endl;
	ASSERT_TRUE(tags[1]->Remove());

	std::cout << "Verifying removed tag is no longer present in DeepLoad results" << std::endl;
	auto loadedAfterRemoval = Cloud::Model::CloudJob::DeepLoad(cloudJobId);
	ASSERT_EQ(loadedAfterRemoval.size(), 3); // job + 2 tags
	EXPECT_EQ(FindLoadedTag(loadedAfterRemoval, tagParams[1].name), nullptr);

	std::cout << "Verifying remaining tags are still valid after removal" << std::endl;
	auto remaining0 = FindLoadedTag(loadedAfterRemoval, tagParams[0].name);
	ASSERT_NE(remaining0, nullptr);
	VerifyTag(remaining0, tagParams[0]);
	VerifyTagAttachments(remaining0, tagAttachments[0]);

	auto remaining2 = FindLoadedTag(loadedAfterRemoval, tagParams[2].name);
	ASSERT_NE(remaining2, nullptr);
	VerifyTag(remaining2, tagParams[2]);
	VerifyTagAttachments(remaining2, tagAttachments[2]);
}

TEST_F(ModelTest, DeepLoadCloudSetupWithTags)
{
	auto &framework = SynchronizationFramework::GetInstance();
	auto &cache = framework.GetCacheManager();

	auto job = PrepareTestJob("DeepLoadSetupTagsTest");
	ASSERT_NE(job, nullptr);

	auto setup = CreateTestSetup(job, {.name = "DeepLoadTagsSetup", .position = {1.0, 2.0, 3.0}, .remoteId = remoteSetupId});
	ASSERT_TRUE(job->Store());
	{
		::Test::Helpers::CacheLocker locker(true);
		cache.Store(job);
		ASSERT_TRUE(setup->Store());
		cache.Store(setup);
	}
	ASSERT_FALSE(setup->GetId().IsNull());

	std::cout << "Creating and storing 3 tags under the setup" << std::endl;
	std::vector<TagParams> tagParams;
	std::vector<std::vector<AttachmentParams>> tagAttachments;
	std::vector<Cloud::Model::CloudTag::Ptr> tags;
	for (int i = 0; i < 3; ++i)
	{
		TagParams params = {.parentId = setup->GetLocalId(),
			 .name = "DeepSetupTag_" + std::to_string(i),
			 .description = "Deep load setup tag " + std::to_string(i),
			 .position = {100.0 + i, 200.0 + i, 300.0 + i},
			 .cameraPosition = {10.0 + i, 20.0 + i, 30.0 + i}};
		std::vector<AttachmentParams> attachments = {
			{.localFileReference = "deep_doc_" + std::to_string(i) + ".pdf",
			 .mimeType = "application/pdf",
			 .type = Cloud::Model::AttachmentType::Document}};
		auto tag = CreateTestTag(params, attachments);
		ASSERT_TRUE(tag->Store());
		ASSERT_FALSE(tag->GetId().IsNull());
		tags.push_back(tag);
		tagParams.push_back(params);
		tagAttachments.push_back(attachments);
	}

	std::cout << "Calling CloudSetup::DeepLoad and verifying result count" << std::endl;
	auto loadedObjects = Cloud::Model::CloudSetup::DeepLoad(setup->GetId());
	ASSERT_EQ(loadedObjects.size(), 4); // setup + 3 tags

	auto loadedSetup = std::dynamic_pointer_cast<Cloud::Model::CloudSetup>(loadedObjects[0]);
	ASSERT_NE(loadedSetup, nullptr);
	EXPECT_EQ(loadedSetup->GetName(), "DeepLoadTagsSetup");

	std::cout << "Verifying all deep-loaded tags match expected data" << std::endl;
	Cloud::Model::CloudObject::LoadedObjects loadedTags(loadedObjects.begin() + 1, loadedObjects.end());
	VerifyDeepLoadedTags(loadedTags, tagParams, tagAttachments);

	for (const auto &originalTag : tags)
	{
		auto found = FindLoadedTag(loadedTags, originalTag->GetName());
		ASSERT_NE(found, nullptr) << "Original tag not found: " << originalTag->GetName();
		EXPECT_EQ(found->GetId(), originalTag->GetId());
	}

	std::cout << "Removing tag[1] ('" << tagParams[1].name << "')" << std::endl;
	ASSERT_TRUE(tags[1]->Remove());

	std::cout << "Verifying removed tag is no longer present in DeepLoad results" << std::endl;
	auto loadedAfterRemoval = Cloud::Model::CloudSetup::DeepLoad(setup->GetId());
	ASSERT_EQ(loadedAfterRemoval.size(), 3); // setup + 2 tags
	EXPECT_EQ(FindLoadedTag(loadedAfterRemoval, tagParams[1].name), nullptr);

	std::cout << "Verifying remaining tags are still valid after removal" << std::endl;
	auto remaining0 = FindLoadedTag(loadedAfterRemoval, tagParams[0].name);
	ASSERT_NE(remaining0, nullptr);
	VerifyTag(remaining0, tagParams[0]);
	VerifyTagAttachments(remaining0, tagAttachments[0]);

	auto remaining2 = FindLoadedTag(loadedAfterRemoval, tagParams[2].name);
	ASSERT_NE(remaining2, nullptr);
	VerifyTag(remaining2, tagParams[2]);
	VerifyTagAttachments(remaining2, tagAttachments[2]);
}

TEST_F(ModelTest, DeepLoadJobTagsAfterModification)
{
	auto &framework = SynchronizationFramework::GetInstance();
	auto &cache = framework.GetCacheManager();

	auto job = PrepareTestJob("ModifyJobTagsTest");
	ASSERT_NE(job, nullptr);
	ASSERT_TRUE(job->Store());
	{
		::Test::Helpers::CacheLocker locker(true);
		cache.Store(job);
	}

	std::cout << "Creating 2 tags under the job with initial attachments" << std::endl;
	auto tag1 = CreateTestTag(
		{.parentId = job->GetLocalId(), .name = "Tag1", .description = "First tag",
		 .position = {1.0, 2.0, 3.0}, .cameraPosition = {10.0, 20.0, 30.0}},
		{{.localFileReference = "photo.jpg", .mimeType = "image/jpeg", .type = Cloud::Model::AttachmentType::Picture},
		 {.localFileReference = "report.pdf", .mimeType = "application/pdf", .type = Cloud::Model::AttachmentType::Document}});
	ASSERT_TRUE(tag1->Store());

	auto tag2 = CreateTestTag(
		{.parentId = job->GetLocalId(), .name = "Tag2", .description = "Second tag",
		 .position = {4.0, 5.0, 6.0}, .cameraPosition = {40.0, 50.0, 60.0}},
		{{.localFileReference = "video.mp4", .mimeType = "video/mp4", .type = Cloud::Model::AttachmentType::Video}});
	ASSERT_TRUE(tag2->Store());

	std::cout << "Verifying initial state via DeepLoad" << std::endl;
	auto loaded = Cloud::Model::CloudJob::DeepLoad(cloudJobId);
	ASSERT_EQ(loaded.size(), 3); // job + 2 tags
	auto deepTag1 = FindLoadedTag(loaded, "Tag1");
	ASSERT_NE(deepTag1, nullptr);
	VerifyTagAttachments(deepTag1, {
		{.localFileReference = "photo.jpg", .mimeType = "image/jpeg", .type = Cloud::Model::AttachmentType::Picture},
		{.localFileReference = "report.pdf", .mimeType = "application/pdf", .type = Cloud::Model::AttachmentType::Document}});

	std::cout << "Modifying tag1: rename, update position, remove document attachment, add audio attachment" << std::endl;
	tag1->SetName("Tag1_Modified");
	tag1->SetDescription("Updated first tag");
	tag1->SetPosition({11.0, 22.0, 33.0});
	tag1->SetCameraPosition({110.0, 220.0, 330.0});

	auto tag1Attachments = tag1->GetAttachments();
	std::vector<Cloud::Model::TagAttachment> filteredAttachments;
	for (const auto &a : tag1Attachments)
	{
		if (a.m_attachmentType != Cloud::Model::AttachmentType::Document)
		{
			filteredAttachments.push_back(a);
		}
	}
	Cloud::Model::TagAttachment audioAttachment;
	audioAttachment.m_fileReference.m_localFileReference = "recording.mp3";
	audioAttachment.m_MIMEType = "audio/mpeg";
	audioAttachment.m_attachmentType = Cloud::Model::AttachmentType::Audio;
	filteredAttachments.push_back(audioAttachment);
	tag1->SetAttachments(filteredAttachments);
	ASSERT_TRUE(tag1->Store());

	std::cout << "Modifying tag2: replace all attachments with two new ones" << std::endl;
	Cloud::Model::TagAttachment textAttachment;
	textAttachment.m_fileReference.m_localFileReference = "notes.txt";
	textAttachment.m_MIMEType = "text/plain";
	textAttachment.m_attachmentType = Cloud::Model::AttachmentType::Text;

	Cloud::Model::TagAttachment measurementAttachment;
	measurementAttachment.m_fileReference.m_localFileReference = "scan.e57";
	measurementAttachment.m_MIMEType = "application/octet-stream";
	measurementAttachment.m_attachmentType = Cloud::Model::AttachmentType::Measurement;

	tag2->SetAttachments({textAttachment, measurementAttachment});
	tag2->SetName("Tag2_Modified");
	tag2->SetDescription("Replaced attachments");
	ASSERT_TRUE(tag2->Store());

	std::cout << "Verifying modifications via DeepLoad" << std::endl;
	auto loadedAfterMod = Cloud::Model::CloudJob::DeepLoad(cloudJobId);
	ASSERT_EQ(loadedAfterMod.size(), 3); // job + 2 tags

	auto modTag1 = FindLoadedTag(loadedAfterMod, "Tag1_Modified");
	ASSERT_NE(modTag1, nullptr);
	VerifyTag(modTag1, {.parentId = job->GetSceneRootId(), .name = "Tag1_Modified", .description = "Updated first tag",
		.position = {11.0, 22.0, 33.0}, .cameraPosition = {110.0, 220.0, 330.0}});
	VerifyTagAttachments(modTag1, {
		{.localFileReference = "photo.jpg", .mimeType = "image/jpeg", .type = Cloud::Model::AttachmentType::Picture},
		{.localFileReference = "recording.mp3", .mimeType = "audio/mpeg", .type = Cloud::Model::AttachmentType::Audio}});

	auto modTag2 = FindLoadedTag(loadedAfterMod, "Tag2_Modified");
	ASSERT_NE(modTag2, nullptr);
	VerifyTag(modTag2, {.parentId = job->GetSceneRootId(), .name = "Tag2_Modified", .description = "Replaced attachments",
		.position = {4.0, 5.0, 6.0}, .cameraPosition = {40.0, 50.0, 60.0}});
	VerifyTagAttachments(modTag2, {
		{.localFileReference = "notes.txt", .mimeType = "text/plain", .type = Cloud::Model::AttachmentType::Text},
		{.localFileReference = "scan.e57", .mimeType = "application/octet-stream", .type = Cloud::Model::AttachmentType::Measurement}});

	EXPECT_EQ(FindLoadedTag(loadedAfterMod, "Tag1"), nullptr);
	EXPECT_EQ(FindLoadedTag(loadedAfterMod, "Tag2"), nullptr);
}

TEST_F(ModelTest, DeepLoadSetupTagsAfterAttachmentModification)
{
	auto &framework = SynchronizationFramework::GetInstance();
	auto &cache = framework.GetCacheManager();

	auto job = PrepareTestJob("ModifySetupTagsTest");
	ASSERT_NE(job, nullptr);

	auto setup = CreateTestSetup(job, {.name = "ModifyTagsSetup", .position = {1.0, 1.0, 1.0}, .remoteId = remoteSetupId});
	ASSERT_TRUE(job->Store());
	{
		::Test::Helpers::CacheLocker locker(true);
		cache.Store(job);
		ASSERT_TRUE(setup->Store());
		cache.Store(setup);
	}
	ASSERT_FALSE(setup->GetId().IsNull());

	std::cout << "Creating 3 tags under the setup" << std::endl;
	auto tagA = CreateTestTag(
		{.parentId = setup->GetLocalId(), .name = "TagA", .description = "Tag with one attachment",
		 .position = {10.0, 20.0, 30.0}, .cameraPosition = {1.0, 2.0, 3.0}},
		{{.localFileReference = "img.png", .mimeType = "image/png", .type = Cloud::Model::AttachmentType::Picture}});
	ASSERT_TRUE(tagA->Store());

	auto tagB = CreateTestTag(
		{.parentId = setup->GetLocalId(), .name = "TagB", .description = "Tag with two attachments",
		 .position = {40.0, 50.0, 60.0}, .cameraPosition = {4.0, 5.0, 6.0}},
		{{.localFileReference = "doc1.pdf", .mimeType = "application/pdf", .type = Cloud::Model::AttachmentType::Document},
		 {.localFileReference = "doc2.pdf", .mimeType = "application/pdf", .type = Cloud::Model::AttachmentType::Document}});
	ASSERT_TRUE(tagB->Store());

	auto tagC = CreateTestTag(
		{.parentId = setup->GetLocalId(), .name = "TagC", .description = "Tag with no attachments",
		 .position = {70.0, 80.0, 90.0}, .cameraPosition = {7.0, 8.0, 9.0}});
	ASSERT_TRUE(tagC->Store());

	std::cout << "Verifying initial state via DeepLoad" << std::endl;
	auto loaded = Cloud::Model::CloudSetup::DeepLoad(setup->GetId());
	ASSERT_EQ(loaded.size(), 4); // setup + 3 tags
	ASSERT_NE(FindLoadedTag(loaded, "TagA"), nullptr);
	ASSERT_NE(FindLoadedTag(loaded, "TagB"), nullptr);
	ASSERT_NE(FindLoadedTag(loaded, "TagC"), nullptr);

	std::cout << "Modifying tagA: adding a second attachment" << std::endl;
	Cloud::Model::TagAttachment newAttachment;
	newAttachment.m_fileReference.m_localFileReference = "extra.jpg";
	newAttachment.m_MIMEType = "image/jpeg";
	newAttachment.m_attachmentType = Cloud::Model::AttachmentType::Picture;
	tagA->AddAttachment(newAttachment);
	ASSERT_TRUE(tagA->Store());

	std::cout << "Modifying tagB: removing one of two attachments" << std::endl;
	auto tagBAttachments = tagB->GetAttachments();
	ASSERT_EQ(tagBAttachments.size(), 2);
	tagBAttachments.erase(tagBAttachments.begin()); // remove first attachment
	tagB->SetAttachments(tagBAttachments);
	tagB->SetDescription("Removed one attachment");
	ASSERT_TRUE(tagB->Store());

	std::cout << "Modifying tagC: adding attachment to previously empty tag" << std::endl;
	Cloud::Model::TagAttachment videoAttachment;
	videoAttachment.m_fileReference.m_localFileReference = "clip.mp4";
	videoAttachment.m_MIMEType = "video/mp4";
	videoAttachment.m_attachmentType = Cloud::Model::AttachmentType::Video;
	tagC->AddAttachment(videoAttachment);
	tagC->SetName("TagC_WithVideo");
	ASSERT_TRUE(tagC->Store());

	std::cout << "Verifying state after modifications via DeepLoad" << std::endl;
	auto loadedAfterMod = Cloud::Model::CloudSetup::DeepLoad(setup->GetId());
	ASSERT_EQ(loadedAfterMod.size(), 4); // setup + 3 tags

	auto modTagB = FindLoadedTag(loadedAfterMod, "TagB");
	ASSERT_NE(modTagB, nullptr);
	VerifyTag(modTagB, {.parentId = setup->GetId(), .name = "TagB", .description = "Removed one attachment",
		.position = {40.0, 50.0, 60.0}, .cameraPosition = {4.0, 5.0, 6.0}});
	VerifyTagAttachments(modTagB, {
		{.localFileReference = "doc2.pdf", .mimeType = "application/pdf", .type = Cloud::Model::AttachmentType::Document}});

	std::cout << "Removing tagB entirely" << std::endl;
	ASSERT_TRUE(tagB->Remove());

	std::cout << "Verifying final state via DeepLoad" << std::endl;
	auto loadedAfterRemoval = Cloud::Model::CloudSetup::DeepLoad(setup->GetId());
	ASSERT_EQ(loadedAfterRemoval.size(), 3); // setup + 2 tags (tagB removed)

	auto modTagA = FindLoadedTag(loadedAfterRemoval, "TagA");
	ASSERT_NE(modTagA, nullptr);
	VerifyTag(modTagA, {.parentId = setup->GetId(), .name = "TagA", .description = "Tag with one attachment",
		.position = {10.0, 20.0, 30.0}, .cameraPosition = {1.0, 2.0, 3.0}});
	VerifyTagAttachments(modTagA, {
		{.localFileReference = "img.png", .mimeType = "image/png", .type = Cloud::Model::AttachmentType::Picture},
		{.localFileReference = "extra.jpg", .mimeType = "image/jpeg", .type = Cloud::Model::AttachmentType::Picture}});

	EXPECT_EQ(FindLoadedTag(loadedAfterRemoval, "TagB"), nullptr);

	auto modTagC = FindLoadedTag(loadedAfterRemoval, "TagC_WithVideo");
	ASSERT_NE(modTagC, nullptr);
	VerifyTag(modTagC, {.parentId = setup->GetId(), .name = "TagC_WithVideo", .description = "Tag with no attachments",
		.position = {70.0, 80.0, 90.0}, .cameraPosition = {7.0, 8.0, 9.0}});
	VerifyTagAttachments(modTagC, {
		{.localFileReference = "clip.mp4", .mimeType = "video/mp4", .type = Cloud::Model::AttachmentType::Video}});
}

TEST_F(ModelTest, CloudTagFieldLabelTest)
{
	// Create field label
	std::cout << "Creating field label 'Inspector'" << std::endl;
	auto label = std::make_shared<Cloud::Model::CloudTagFieldLabel>();
	label->SetProjectId(projectId);
	label->SetName("Inspector");
	label->SetPriority(1);
	ASSERT_TRUE(label->Store());
	ASSERT_FALSE(label->GetId().IsNull());

	// Load and verify created label
	std::cout << "Loading and verifying created field label" << std::endl;
	auto loaded = Cloud::Model::CloudTagFieldLabel::Load(label->GetId());
	ASSERT_NE(loaded, nullptr);
	EXPECT_EQ(loaded->GetName(), "Inspector");
	EXPECT_EQ(loaded->GetPriority(), 1);

	// Update name and priority
	std::cout << "Updating field label name and priority" << std::endl;
	label->SetName("Lead Inspector");
	label->SetPriority(5);
	ASSERT_TRUE(label->Store());

	// Load and verify updated label
	std::cout << "Loading and verifying updated field label" << std::endl;
	auto loadedAfterUpdate = Cloud::Model::CloudTagFieldLabel::Load(label->GetId());
	ASSERT_NE(loadedAfterUpdate, nullptr);
	EXPECT_EQ(loadedAfterUpdate->GetName(), "Lead Inspector");
	EXPECT_EQ(loadedAfterUpdate->GetPriority(), 5);

	// Create a second label to verify independence
	std::cout << "Creating second field label 'Notes'" << std::endl;
	auto label2 = std::make_shared<Cloud::Model::CloudTagFieldLabel>();
	label2->SetProjectId(projectId);
	label2->SetName("Notes");
	label2->SetPriority(2);
	ASSERT_TRUE(label2->Store());
	ASSERT_FALSE(label2->GetId().IsNull());

	auto loadedLabel2 = Cloud::Model::CloudTagFieldLabel::Load(label2->GetId());
	ASSERT_NE(loadedLabel2, nullptr);
	EXPECT_EQ(loadedLabel2->GetName(), "Notes");
	EXPECT_EQ(loadedLabel2->GetPriority(), 2);

	// Verify first label is still intact after creating second
	auto loadedLabel1Again = Cloud::Model::CloudTagFieldLabel::Load(label->GetId());
	ASSERT_NE(loadedLabel1Again, nullptr);
	EXPECT_EQ(loadedLabel1Again->GetName(), "Lead Inspector");
	EXPECT_EQ(loadedLabel1Again->GetPriority(), 5);

	// Remove first label and verify it's gone
	std::cout << "Removing first field label" << std::endl;
	ASSERT_TRUE(label->Remove());
	auto removedLabel = Cloud::Model::CloudTagFieldLabel::Load(label->GetId());
	EXPECT_EQ(removedLabel, nullptr);

	// Verify second label still exists after removing first
	std::cout << "Verifying second field label still exists" << std::endl;
	auto loadedLabel2AfterRemoval = Cloud::Model::CloudTagFieldLabel::Load(label2->GetId());
	ASSERT_NE(loadedLabel2AfterRemoval, nullptr);
	EXPECT_EQ(loadedLabel2AfterRemoval->GetName(), "Notes");
	EXPECT_EQ(loadedLabel2AfterRemoval->GetPriority(), 2);

	// Remove second label and verify it's gone
	std::cout << "Removing second field label" << std::endl;
	ASSERT_TRUE(label2->Remove());
	auto removedLabel2 = Cloud::Model::CloudTagFieldLabel::Load(label2->GetId());
	EXPECT_EQ(removedLabel2, nullptr);
}

TEST_F(ModelTest, CloudTagCategoryTest)
{
	// Create category with values
	std::cout << "Creating category 'Priority' with 3 values" << std::endl;
	auto category = std::make_shared<Cloud::Model::CloudTagCategory>();
	category->SetProjectId(projectId);
	category->SetName("Priority");
	category->SetPriority(1);
	category->AddValue({Base::Uuid::Null(), "High", "#FF0000"});
	category->AddValue({Base::Uuid::Null(), "Medium", "#FFFF00"});
	category->AddValue({Base::Uuid::Null(), "Low", "#00FF00"});
	ASSERT_TRUE(category->Store());
	ASSERT_FALSE(category->GetId().IsNull());

	// Load and verify created category
	std::cout << "Loading and verifying created category" << std::endl;
	auto loaded = Cloud::Model::CloudTagCategory::Load(category->GetId());
	ASSERT_NE(loaded, nullptr);
	EXPECT_EQ(loaded->GetName(), "Priority");
	EXPECT_EQ(loaded->GetPriority(), 1);
	ASSERT_EQ(loaded->GetValues().size(), 3);
	EXPECT_EQ(loaded->GetValues()[0].m_value, "High");
	EXPECT_EQ(loaded->GetValues()[0].m_color, "#FF0000");
	EXPECT_FALSE(loaded->GetValues()[0].m_id.IsNull());
	EXPECT_EQ(loaded->GetValues()[1].m_value, "Medium");
	EXPECT_EQ(loaded->GetValues()[1].m_color, "#FFFF00");
	EXPECT_EQ(loaded->GetValues()[2].m_value, "Low");
	EXPECT_EQ(loaded->GetValues()[2].m_color, "#00FF00");

	// Update: rename category, change priority
	std::cout << "Updating category name and priority" << std::endl;
	category->SetName("Severity");
	category->SetPriority(10);
	ASSERT_TRUE(category->Store());

	auto loadedAfterRename = Cloud::Model::CloudTagCategory::Load(category->GetId());
	ASSERT_NE(loadedAfterRename, nullptr);
	EXPECT_EQ(loadedAfterRename->GetName(), "Severity");
	EXPECT_EQ(loadedAfterRename->GetPriority(), 10);
	ASSERT_EQ(loadedAfterRename->GetValues().size(), 3);

	// Update: add a new value
	std::cout << "Adding a new category value 'Critical'" << std::endl;
	category->AddValue({Base::Uuid::Null(), "Critical", "#800000"});
	ASSERT_TRUE(category->Store());

	auto loadedAfterAdd = Cloud::Model::CloudTagCategory::Load(category->GetId());
	ASSERT_NE(loadedAfterAdd, nullptr);
	ASSERT_EQ(loadedAfterAdd->GetValues().size(), 4);
	auto hasCritical = std::any_of(loadedAfterAdd->GetValues().begin(), loadedAfterAdd->GetValues().end(),
		[](const Cloud::Model::TagCategoryValue &v) { return v.m_value == "Critical" && v.m_color == "#800000"; });
	EXPECT_TRUE(hasCritical);

	// Update: remove a value (remove "Medium" by rebuilding the values list without it)
	std::cout << "Removing category value 'Medium'" << std::endl;
	std::vector<Cloud::Model::TagCategoryValue> updatedValues;
	for (const auto &v : loadedAfterAdd->GetValues())
	{
		if (v.m_value != "Medium")
		{
			updatedValues.push_back(v);
		}
	}
	category->SetValues(updatedValues);
	ASSERT_TRUE(category->Store());

	auto loadedAfterRemoveValue = Cloud::Model::CloudTagCategory::Load(category->GetId());
	ASSERT_NE(loadedAfterRemoveValue, nullptr);
	ASSERT_EQ(loadedAfterRemoveValue->GetValues().size(), 3);
	auto hasMedium = std::any_of(loadedAfterRemoveValue->GetValues().begin(), loadedAfterRemoveValue->GetValues().end(),
		[](const Cloud::Model::TagCategoryValue &v) { return v.m_value == "Medium"; });
	EXPECT_FALSE(hasMedium);

	// Update: modify existing value color (change "High" from red to orange)
	std::cout << "Modifying value 'High' color" << std::endl;
	auto modValues = loadedAfterRemoveValue->GetValues();
	for (auto &v : modValues)
	{
		if (v.m_value == "High")
		{
			v.m_color = "#FFA500";
		}
	}
	category->SetValues(modValues);
	ASSERT_TRUE(category->Store());

	auto loadedAfterModify = Cloud::Model::CloudTagCategory::Load(category->GetId());
	ASSERT_NE(loadedAfterModify, nullptr);
	auto hasOrangeHigh = std::any_of(loadedAfterModify->GetValues().begin(), loadedAfterModify->GetValues().end(),
		[](const Cloud::Model::TagCategoryValue &v) { return v.m_value == "High" && v.m_color == "#FFA500"; });
	EXPECT_TRUE(hasOrangeHigh);

	// Create a second category to verify independence
	std::cout << "Creating second category 'Status'" << std::endl;
	auto category2 = std::make_shared<Cloud::Model::CloudTagCategory>();
	category2->SetProjectId(projectId);
	category2->SetName("Status");
	category2->SetPriority(2);
	category2->AddValue({Base::Uuid::Null(), "Open", "#0000FF"});
	category2->AddValue({Base::Uuid::Null(), "Closed", "#808080"});
	ASSERT_TRUE(category2->Store());
	ASSERT_FALSE(category2->GetId().IsNull());

	// Remove first category and verify it's gone
	std::cout << "Removing first category" << std::endl;
	ASSERT_TRUE(category->Remove());
	auto removedCategory = Cloud::Model::CloudTagCategory::Load(category->GetId());
	EXPECT_EQ(removedCategory, nullptr);

	// Verify second category still exists
	std::cout << "Verifying second category still exists" << std::endl;
	auto loadedCategory2 = Cloud::Model::CloudTagCategory::Load(category2->GetId());
	ASSERT_NE(loadedCategory2, nullptr);
	EXPECT_EQ(loadedCategory2->GetName(), "Status");
	EXPECT_EQ(loadedCategory2->GetPriority(), 2);
	ASSERT_EQ(loadedCategory2->GetValues().size(), 2);
	EXPECT_EQ(loadedCategory2->GetValues()[0].m_value, "Open");
	EXPECT_EQ(loadedCategory2->GetValues()[1].m_value, "Closed");
}

TEST_F(ModelTest, DeepLoadJobWithCategoriesAndFieldLabels)
{
	auto &framework = SynchronizationFramework::GetInstance();
	auto &cache = framework.GetCacheManager();

	auto job = PrepareTestJob("DeepLoadCategoriesFieldLabelsTest");
	ASSERT_NE(job, nullptr);
	ASSERT_TRUE(job->Store());
	{
		::Test::Helpers::CacheLocker locker(true);
		cache.Store(job);
	}

	// Create categories
	std::cout << "Creating categories" << std::endl;
	auto category1 = std::make_shared<Cloud::Model::CloudTagCategory>();
	category1->SetProjectId(projectId);
	category1->SetName("Priority");
	category1->SetPriority(1);
	category1->AddValue({Base::Uuid::Null(), "High", "#FF0000"});
	category1->AddValue({Base::Uuid::Null(), "Low", "#00FF00"});
	ASSERT_TRUE(category1->Store());
	ASSERT_FALSE(category1->GetId().IsNull());

	auto category2 = std::make_shared<Cloud::Model::CloudTagCategory>();
	category2->SetProjectId(projectId);
	category2->SetName("Status");
	category2->SetPriority(2);
	category2->AddValue({Base::Uuid::Null(), "Open", "#0000FF"});
	category2->AddValue({Base::Uuid::Null(), "Closed", "#808080"});
	ASSERT_TRUE(category2->Store());
	ASSERT_FALSE(category2->GetId().IsNull());

	// Create field labels
	std::cout << "Creating field labels" << std::endl;
	auto fieldLabel1 = std::make_shared<Cloud::Model::CloudTagFieldLabel>();
	fieldLabel1->SetProjectId(projectId);
	fieldLabel1->SetName("Inspector");
	fieldLabel1->SetPriority(1);
	ASSERT_TRUE(fieldLabel1->Store());
	ASSERT_FALSE(fieldLabel1->GetId().IsNull());

	auto fieldLabel2 = std::make_shared<Cloud::Model::CloudTagFieldLabel>();
	fieldLabel2->SetProjectId(projectId);
	fieldLabel2->SetName("Notes");
	fieldLabel2->SetPriority(2);
	ASSERT_TRUE(fieldLabel2->Store());
	ASSERT_FALSE(fieldLabel2->GetId().IsNull());

	// Create a tag under the job
	std::cout << "Creating a tag under the job" << std::endl;
	TagParams tagParams = {.parentId = job->GetLocalId(), .name = "TestTag",
		.description = "Tag for deep load test",
		.position = {1.0, 2.0, 3.0}, .cameraPosition = {4.0, 5.0, 6.0}};
	auto tag = CreateTestTag(tagParams);
	ASSERT_TRUE(tag->Store());
	ASSERT_FALSE(tag->GetId().IsNull());

	// DeepLoad and verify all objects are returned
	std::cout << "Calling DeepLoad and verifying results" << std::endl;
	auto loadedObjects = Cloud::Model::CloudJob::DeepLoad(cloudJobId);
	ASSERT_FALSE(loadedObjects.empty());

	// First element should be the job itself
	auto loadedJob = std::dynamic_pointer_cast<Cloud::Model::CloudJob>(loadedObjects.front());
	ASSERT_NE(loadedJob, nullptr);
	EXPECT_EQ(loadedJob->GetName(), "DeepLoadCategoriesFieldLabelsTest");

	// Find categories in loaded objects
	std::cout << "Verifying categories in DeepLoad results" << std::endl;
	std::vector<std::shared_ptr<Cloud::Model::CloudTagCategory>> loadedCategories;
	for (const auto &obj : loadedObjects)
	{
		auto cat = std::dynamic_pointer_cast<Cloud::Model::CloudTagCategory>(obj);
		if (cat)
		{
			loadedCategories.push_back(cat);
		}
	}
	ASSERT_EQ(loadedCategories.size(), 2);

	auto findCategory = [&loadedCategories](const std::string &name) -> std::shared_ptr<Cloud::Model::CloudTagCategory>
	{
		for (const auto &cat : loadedCategories)
		{
			if (cat->GetName() == name) return cat;
		}
		return nullptr;
	};

	auto loadedCat1 = findCategory("Priority");
	ASSERT_NE(loadedCat1, nullptr);
	EXPECT_EQ(loadedCat1->GetPriority(), 1);
	ASSERT_EQ(loadedCat1->GetValues().size(), 2);
	EXPECT_EQ(loadedCat1->GetValues()[0].m_value, "High");
	EXPECT_EQ(loadedCat1->GetValues()[1].m_value, "Low");

	auto loadedCat2 = findCategory("Status");
	ASSERT_NE(loadedCat2, nullptr);
	EXPECT_EQ(loadedCat2->GetPriority(), 2);
	ASSERT_EQ(loadedCat2->GetValues().size(), 2);
	EXPECT_EQ(loadedCat2->GetValues()[0].m_value, "Open");
	EXPECT_EQ(loadedCat2->GetValues()[1].m_value, "Closed");

	// Find field labels in loaded objects
	std::cout << "Verifying field labels in DeepLoad results" << std::endl;
	std::vector<std::shared_ptr<Cloud::Model::CloudTagFieldLabel>> loadedFieldLabels;
	for (const auto &obj : loadedObjects)
	{
		auto fl = std::dynamic_pointer_cast<Cloud::Model::CloudTagFieldLabel>(obj);
		if (fl)
		{
			loadedFieldLabels.push_back(fl);
		}
	}
	ASSERT_EQ(loadedFieldLabels.size(), 2);

	auto findFieldLabel = [&loadedFieldLabels](const std::string &name) -> std::shared_ptr<Cloud::Model::CloudTagFieldLabel>
	{
		for (const auto &fl : loadedFieldLabels)
		{
			if (fl->GetName() == name) return fl;
		}
		return nullptr;
	};

	auto loadedFL1 = findFieldLabel("Inspector");
	ASSERT_NE(loadedFL1, nullptr);
	EXPECT_EQ(loadedFL1->GetPriority(), 1);

	auto loadedFL2 = findFieldLabel("Notes");
	ASSERT_NE(loadedFL2, nullptr);
	EXPECT_EQ(loadedFL2->GetPriority(), 2);

	// Verify tag is also present
	std::cout << "Verifying tag in DeepLoad results" << std::endl;
	auto loadedTag = FindLoadedTag(loadedObjects, "TestTag");
	ASSERT_NE(loadedTag, nullptr);
	VerifyTag(loadedTag, tagParams);

	// Remove one category and one field label, then verify DeepLoad reflects changes
	std::cout << "Removing category 'Priority' and field label 'Inspector'" << std::endl;
	ASSERT_TRUE(category1->Remove());
	ASSERT_TRUE(fieldLabel1->Remove());

	std::cout << "Verifying DeepLoad after removals" << std::endl;
	auto loadedAfterRemoval = Cloud::Model::CloudJob::DeepLoad(cloudJobId);
	ASSERT_FALSE(loadedAfterRemoval.empty());

	std::vector<std::shared_ptr<Cloud::Model::CloudTagCategory>> remainingCategories;
	std::vector<std::shared_ptr<Cloud::Model::CloudTagFieldLabel>> remainingFieldLabels;
	for (const auto &obj : loadedAfterRemoval)
	{
		if (auto cat = std::dynamic_pointer_cast<Cloud::Model::CloudTagCategory>(obj))
		{
			remainingCategories.push_back(cat);
		}
		else if (auto fl = std::dynamic_pointer_cast<Cloud::Model::CloudTagFieldLabel>(obj))
		{
			remainingFieldLabels.push_back(fl);
		}
	}

	ASSERT_EQ(remainingCategories.size(), 1);
	EXPECT_EQ(remainingCategories[0]->GetName(), "Status");

	ASSERT_EQ(remainingFieldLabels.size(), 1);
	EXPECT_EQ(remainingFieldLabels[0]->GetName(), "Notes");

	// Verify tag is still present after category/label removal
	std::cout << "Verifying tag still present after removals" << std::endl;
	auto tagAfterRemoval = FindLoadedTag(loadedAfterRemoval, "TestTag");
	ASSERT_NE(tagAfterRemoval, nullptr);
	VerifyTag(tagAfterRemoval, tagParams);
}
