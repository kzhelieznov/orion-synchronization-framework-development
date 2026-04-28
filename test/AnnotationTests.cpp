//------------------------------------------------------------
// Name: AnnotationTests.cpp
//
// Description: AnnotationTests class implementation
// Copyright (c) 2026, Leica Geosystems.  All rights reserved.
//------------------------------------------------------------

#include "AuthManagerFactory.h"
#include "IAuthManager.h"
#include "TestHelpers.h"

#include <Configuration/ConfigurationManager.h>
#include <Cloud/GraphQLManager.h>
#include <Cloud/Model/AnnotationCategoryNode.h>
#include <Cloud/Model/AnnotationLabelNode.h>
#include <Cloud/Model/CacheManager.h>
#include <Cloud/Model/CategoryValueNode.h>
#include <Cloud/Model/CloudJob.h>
#include <Cloud/Model/CloudScan.h>
#include <Cloud/Model/CloudSetup.h>
#include <Cloud/Model/LabelAnnotationNode.h>
#include <Cloud/Model/LimitingBoxAnnotationNode.h>
#include <Cloud/Model/MeasurementAnnotationNode.h>
#include <Cloud/SessionManager.h>
#include <Helpers/MathTypes.h>
#include <SynchronizationFramework.h>

#include <filesystem>
#include <gtest/gtest.h>

using namespace Hexagon::Orion;

namespace Hexagon::Orion::Test
{
	struct TestCategoryData
	{
		Base::Uuid id;
		std::string name;
		int priority = 0;
		std::vector<Cloud::CategoryValue> values;
	};

	struct TestLabelData
	{
		Base::Uuid id;
		std::string name;
		int priority = 0;
	};

	struct TestAnnotationData
	{
		Base::Uuid id;
		std::string title;
		std::string description;
		Cloud::AnnotationLookAtData lookAt;
		std::vector<Cloud::LinkData> links;
		std::vector<Cloud::AnnotationFile> files;
		std::vector<Cloud::AnnotationCategory> categories;
	};

	struct TestLabelAnnotationData : TestAnnotationData
	{
		::Helpers::Math::Vector3d position {0.0};
	};

	struct TestMeasurementAnnotationData : TestAnnotationData
	{
		::Helpers::Math::Vector3d points {0.0};
	};

	struct TestLimitBoxAnnotationData : TestAnnotationData
	{
		Cloud::LimitBoxData limitBox;
	};

	class AnnotationTests : public testing::Test
	{
	public:
		void SetUp() override
		{
			m_authManager = AuthManagerFactory::Create();
			m_authManager->Login();
			m_authManager->WaitForConnection();

			auto &framework = SynchronizationFramework::GetInstance();
			auto &sm = framework.GetSessionManager();
			auto &gm = framework.GetGraphQLManager();
			auto &cache = framework.GetCacheManager();

			m_remoteJobId = Base::Uuid::Random();
			m_remoteSetupId = Base::Uuid::Random();
			m_remoteScanId = Base::Uuid::Random();

			auto session = sm.GetSession();
			ASSERT_NE(session, nullptr);

			// Create project folder in cloud
			CSL::CloudFolder root;
			root.SetFolderType(CSL::FolderType::FolderType_Root);
			auto result = session->CreateFolder("OrionTest", root, m_projectFolder);
			ASSERT_EQ(result, CSL::FileUploadStatus::FileUploadStatus_UploadCompleted);

			Configuration::ConfigurationManager &cm = framework.GetConfigurationManager();
			m_projectId = m_projectFolder.GetProjectId();
			m_projectRootId = m_projectFolder.GetId();

			// Create scene in cloud
			auto scene = gm.CreateScene(m_projectId, "AnnotationTestJob");
			ASSERT_NE(scene, nullptr);
			m_sceneId = scene->GetId();
			ASSERT_FALSE(m_sceneId.IsNull());

			// Create test directories
			m_testDir = std::filesystem::temp_directory_path() / "OrionTest";
			m_persistentTestDir = m_testDir / "Persistent";
			m_binariesTestDir = m_testDir;
			if (std::filesystem::exists(m_testDir))
			{
				std::filesystem::remove_all(m_testDir);
			}
			std::filesystem::create_directories(m_testDir);
			std::filesystem::create_directories(m_persistentTestDir);

			// Configure paths
			cm.SetCacheStoragePath(m_testDir);
			cm.SetPersistentStoragePath(m_persistentTestDir);
			cm.SetPersistentBinariesPath(m_binariesTestDir);
			cm.SetCloudJob(m_sceneId);

			// Create CloudJob -> CloudSetup -> CloudScan structure
			{
				::Test::Helpers::CacheLocker locker(true);

				// Create CloudJob
				m_job = Cloud::Model::CloudJob::Load(m_sceneId);
				ASSERT_NE(m_job, nullptr);
				m_job->AssignRemoteJob(m_remoteJobId, kScannerSerialNumber);
				m_job->SetName("AnnotationTestJob");
				m_job->SetLocalId(m_sceneId);
				m_job->SetProjectId(m_projectId);
				m_job->SetProjectRootFolderId(m_projectRootId);
				ASSERT_TRUE(m_job->Store());
				cache.Store(m_job);

				// Create CloudSetup
				m_setup = std::make_shared<Cloud::Model::CloudSetup>();
				m_setup->SetLocalId(Base::Uuid::Random());
				m_setup->SetOwner(GetOwnerIdentifier());
				m_setup->SetRemoteId(GetOwnerIdentifier(), m_remoteSetupId);
				m_setup->SetParentJobId(m_job->GetLocalId());
				m_setup->SetName("AnnotationTestSetup");
				m_setup->SetPosition({1.0, 2.0, 3.0});
				m_setup->SetRotation({0.0, 0.0, 0.0});
				m_setup->SetScale({1.0, 1.0, 1.0});
				ASSERT_TRUE(m_setup->Store());
				cache.Store(m_setup);

				// Create CloudScan
				m_scan = std::make_shared<Cloud::Model::CloudScan>();
				m_scan->SetLocalId(Base::Uuid::Random());
				m_scan->SetOwner(GetOwnerIdentifier());
				m_scan->SetRemoteId(GetOwnerIdentifier(), m_remoteScanId);
				m_scan->SetName("AnnotationTestScan");
				m_scan->SetParentSetupId(m_setup->GetLocalId());
				ASSERT_TRUE(m_scan->Store());
				cache.Store(m_scan);
			}
		}

		void TearDown() override
		{
			// Remove test directories
			std::filesystem::remove_all(m_testDir);

			// Delete project folder from cloud
			auto &framework = SynchronizationFramework::GetInstance();
			auto &sm = framework.GetSessionManager();
			auto session = sm.GetSession();
			ASSERT_NE(session, nullptr);
			auto result = session->Delete(m_projectFolder);
			ASSERT_EQ(result, CSL::RetrieveStatus::RetrieveStatus_Successful);

			m_authManager->Logout();
		}

	protected:
		static constexpr auto kScannerSerialNumber = "BLK360-123456";

		std::string GetOwnerIdentifier() const
		{
			return Cloud::Model::CloudJob::CreateOwnerIdentifier(kScannerSerialNumber, m_remoteJobId.ToString());
		}

		Cloud::IGraphQLManager &GetGraphQLManager()
		{
			return SynchronizationFramework::GetInstance().GetGraphQLManager();
		}

		std::unique_ptr<Cloud::Model::Node> CreateAnnotationCategory(const TestCategoryData &data)
		{
			return GetGraphQLManager().CreateAnnotationCategory(m_projectId, data.name, data.priority, data.values);
		}

		std::unique_ptr<Cloud::Model::Node> CreateAnnotationLabel(const TestLabelData &data)
		{
			return GetGraphQLManager().CreateAnnotationLabel(m_projectId, data.name, data.priority);
		}

		std::unique_ptr<Cloud::Model::Node> CreateLabelAnnotation(const Base::Uuid &parentId, const TestLabelAnnotationData &data)
		{
			return GetGraphQLManager().CreateLabelAnnotation(
				parentId, data.title, data.description, data.links, data.position, data.lookAt, data.files, data.categories);
		}

		std::unique_ptr<Cloud::Model::Node> UpdateLabelAnnotation(const Base::Uuid &annotationId, const TestLabelAnnotationData &data)
		{
			return GetGraphQLManager().UpdateLabelAnnotation(
				annotationId, data.title, data.description, data.links, data.position, data.lookAt, data.files, data.categories);
		}

		std::unique_ptr<Cloud::Model::Node> CreateMeasurementAnnotation(const Base::Uuid &parentId, const TestMeasurementAnnotationData &data)
		{
			return GetGraphQLManager().CreateMeasurementAnnotation(
				parentId, data.title, data.description, data.links, data.points, data.lookAt, data.files, data.categories);
		}

		std::unique_ptr<Cloud::Model::Node> UpdateMeasurementAnnotation(const Base::Uuid &annotationId, const TestMeasurementAnnotationData &data)
		{
			return GetGraphQLManager().UpdateMeasurementAnnotation(
				annotationId, data.title, data.description, data.links, data.points, data.lookAt, data.files, data.categories);
		}

		std::unique_ptr<Cloud::Model::Node> CreateLimitBoxAnnotation(const Base::Uuid &parentId, const TestLimitBoxAnnotationData &data)
		{
			return GetGraphQLManager().CreateLimitBoxAnnotation(
				parentId, data.title, data.description, data.links, data.limitBox, data.lookAt, data.files, data.categories);
		}

		std::unique_ptr<Cloud::Model::Node> UpdateLimitBoxAnnotation(const Base::Uuid &annotationId, const TestLimitBoxAnnotationData &data)
		{
			return GetGraphQLManager().UpdateLimitBoxAnnotation(
				annotationId, data.title, data.description, data.links, data.limitBox, data.lookAt, data.files, data.categories);
		}

		std::unique_ptr<Cloud::Model::Node> DeleteAnnotation(const Base::Uuid &annotationId)
		{
			return GetGraphQLManager().DeleteAnnotation(annotationId);
		}

		std::unique_ptr<Cloud::Model::Node> DeleteAnnotationCategory(const Base::Uuid &categoryId)
		{
			return GetGraphQLManager().DeleteAnnotationCategory(categoryId);
		}

		void VerifyCategory(const TestCategoryData &expected, const Cloud::Model::Node &node)
		{
			ASSERT_EQ(node.GetType(), Cloud::Model::NodeType::AnnotationCategory);
			EXPECT_EQ(node.GetName(), expected.name);

			auto &categoryNode = static_cast<const Cloud::Model::AnnotationCategoryNode &>(node);
			EXPECT_EQ(categoryNode.GetPriority(), expected.priority);
			ASSERT_EQ(categoryNode.GetChildren().size(), expected.values.size());

			for (const auto &expectedValue : expected.values)
			{
				bool found = false;
				for (const auto &valueChild : categoryNode.GetChildren())
				{
					auto &valueNode = static_cast<const Cloud::Model::CategoryValueNode &>(*valueChild);
					if (valueNode.GetValue() == expectedValue.value)
					{
						found = true;
						EXPECT_EQ(valueNode.GetColor(), expectedValue.color);
						break;
					}
				}
				EXPECT_TRUE(found) << "Category '" << expected.name
					<< "' missing value '" << expectedValue.value << "'";
			}
		}

		void VerifyLabel(const TestLabelData &expected, const Cloud::Model::Node &node)
		{
			ASSERT_EQ(node.GetType(), Cloud::Model::NodeType::AnnotationLabel);
			EXPECT_EQ(node.GetName(), expected.name);

			auto &labelNode = static_cast<const Cloud::Model::AnnotationLabelNode &>(node);
			EXPECT_EQ(labelNode.GetPriority(), expected.priority);
			EXPECT_EQ(labelNode.GetChildren().size(), 0);
		}

		void CreateCategories(std::vector<TestCategoryData> &categories)
		{
			for (auto &category : categories)
			{
				auto node = CreateAnnotationCategory(category);
				ASSERT_NE(node, nullptr) << "Failed to create category: " << category.name;
				ASSERT_EQ(node->GetChildren().size(), 1);

				const auto &child = *node->GetChildren()[0];
				category.id = child.GetId();
				EXPECT_FALSE(category.id.IsNull());

				auto &categoryNode = static_cast<const Cloud::Model::AnnotationCategoryNode &>(child);
				for (size_t i = 0; i < category.values.size() && i < categoryNode.GetChildren().size(); ++i)
				{
					category.values[i].id = categoryNode.GetChildren()[i]->GetId();
				}

				VerifyCategory(category, child);
			}
		}

		void CreateLabels(std::vector<TestLabelData> &labels)
		{
			for (auto &label : labels)
			{
				auto node = CreateAnnotationLabel(label);
				ASSERT_NE(node, nullptr) << "Failed to create label: " << label.name;
				ASSERT_EQ(node->GetChildren().size(), 1);

				const auto &child = *node->GetChildren()[0];
				label.id = child.GetId();
				EXPECT_FALSE(label.id.IsNull());

				VerifyLabel(label, child);
			}
		}

		void BackfillCategoryIds(TestCategoryData &expected, const Cloud::Model::Node &node)
		{
			expected.id = node.GetId();
			auto &categoryNode = static_cast<const Cloud::Model::AnnotationCategoryNode &>(node);
			for (auto &expectedValue : expected.values)
			{
				for (const auto &valueChild : categoryNode.GetChildren())
				{
					auto &valueNode = static_cast<const Cloud::Model::CategoryValueNode &>(*valueChild);
					if (valueNode.GetValue() == expectedValue.value)
					{
						expectedValue.id = valueNode.GetId();
						break;
					}
				}
			}
		}

		void VerifyCategoriesAndLabels(
			const std::vector<TestCategoryData> &expectedCategories,
			const std::vector<TestLabelData> &expectedLabels,
			const Cloud::Model::Node &rootNode)
		{
			const auto &children = rootNode.GetChildren();
			ASSERT_EQ(children.size(), expectedCategories.size() + expectedLabels.size());

			for (const auto &expected : expectedCategories)
			{
				bool found = false;
				for (const auto &child : children)
				{
					if (child->GetId() == expected.id)
					{
						found = true;
						VerifyCategory(expected, *child);
						break;
					}
				}
				EXPECT_TRUE(found) << "Category '" << expected.name << "' not found";
			}

			for (const auto &expected : expectedLabels)
			{
				bool found = false;
				for (const auto &child : children)
				{
					if (child->GetId() == expected.id)
					{
						found = true;
						VerifyLabel(expected, *child);
						break;
					}
				}
				EXPECT_TRUE(found) << "Label '" << expected.name << "' not found";
			}
		}

		void VerifyCategoriesAndLabels(
			const std::vector<TestCategoryData> &expectedCategories,
			const std::vector<TestLabelData> &expectedLabels)
		{
			auto allNode = GetGraphQLManager().GetAnnotationCategories(m_projectId);
			ASSERT_NE(allNode, nullptr);
			ASSERT_EQ(allNode->GetType(), Cloud::Model::NodeType::AnnotationCategoriesContainer);
			VerifyCategoriesAndLabels(expectedCategories, expectedLabels, *allNode);
		}

		void VerifyAnnotation(const TestAnnotationData &expected, const Cloud::Model::AnnotationNode &node, bool isReadOnly = false)
		{
			EXPECT_EQ(node.GetTitle(), expected.title);
			EXPECT_EQ(node.GetDescription(), expected.description);

			// Outside of transaction originalId must equal id
			EXPECT_EQ(node.GetOriginalId(), node.GetId());

			// Verify lookAt
			const auto &lookAt = node.GetLookAt();
			EXPECT_DOUBLE_EQ(lookAt.yaw, expected.lookAt.yaw);
			EXPECT_DOUBLE_EQ(lookAt.roll, expected.lookAt.roll);
			EXPECT_DOUBLE_EQ(lookAt.pitch, expected.lookAt.pitch);
			EXPECT_DOUBLE_EQ(lookAt.distance, expected.lookAt.distance);
			EXPECT_DOUBLE_EQ(lookAt.ref.x, expected.lookAt.ref.x);
			EXPECT_DOUBLE_EQ(lookAt.ref.y, expected.lookAt.ref.y);
			EXPECT_DOUBLE_EQ(lookAt.ref.z, expected.lookAt.ref.z);

			// Verify files by name
			ASSERT_EQ(node.GetFiles().size(), expected.files.size());
			for (const auto &expectedFile : expected.files)
			{
				bool found = false;
				for (const auto &file : node.GetFiles())
				{
					if (file.fileName == expectedFile.name)
					{
						found = true;
						// Outside of transaction originalId must equal id
						EXPECT_FALSE(file.id.IsNull()) << "File id is null for: " << file.fileName;
						EXPECT_EQ(file.originalId, file.id) << "File originalId mismatch for: " << file.fileName;
						EXPECT_EQ(file.fileName, expectedFile.name) << "File name mismatch";
						//EXPECT_FALSE(file.mediaType.empty()) << "File mediaType is empty for: " << file.fileName;
						EXPECT_FALSE(file.path.empty()) << "File path is empty for: " << file.fileName;
						if (!isReadOnly)
						{
							EXPECT_FALSE(file.uploadUrl.empty()) << "File uploadUrl is empty for: " << file.fileName;
						}
						//EXPECT_FALSE(file.visualizablePath.empty()) << "File visualizablePath is empty for: " << file.fileName;
						break;
					}
				}
				EXPECT_TRUE(found) << "Missing file: " << expectedFile.name;
			}

			// Verify links
			ASSERT_EQ(node.GetLinks().size(), expected.links.size());
			for (size_t i = 0; i < expected.links.size(); ++i)
			{
				EXPECT_EQ(node.GetLinks()[i].link, expected.links[i].link);
			}

			// Verify categories by categoryId and value
			ASSERT_EQ(node.GetCategories().size(), expected.categories.size());
			for (const auto &expectedCat : expected.categories)
			{
				bool found = false;
				for (const auto &cat : node.GetCategories())
				{
					if (cat.categoryId == expectedCat.categoryId)
					{
						found = true;
						EXPECT_EQ(cat.value, expectedCat.value);
						break;
					}
				}
				EXPECT_TRUE(found) << "Missing category with value: " << expectedCat.value;
			}
		}

		void VerifyLabelAnnotation(const TestLabelAnnotationData &expected, const Cloud::Model::LabelAnnotationNode &node, bool isReadOnly = false)
		{
			VerifyAnnotation(expected, node, isReadOnly);

			const auto &pos = node.GetPosition();
			EXPECT_DOUBLE_EQ(pos.x, expected.position.x);
			EXPECT_DOUBLE_EQ(pos.y, expected.position.y);
			EXPECT_DOUBLE_EQ(pos.z, expected.position.z);
		}

		void VerifyMeasurementAnnotation(const TestMeasurementAnnotationData &expected, const Cloud::Model::MeasurementAnnotationNode &node, bool isReadOnly = false)
		{
			VerifyAnnotation(expected, node, isReadOnly);

			ASSERT_FALSE(node.GetPoints().empty());
			const auto &point = node.GetPoints()[0];
			EXPECT_DOUBLE_EQ(point.x, expected.points.x);
			EXPECT_DOUBLE_EQ(point.y, expected.points.y);
			EXPECT_DOUBLE_EQ(point.z, expected.points.z);
		}

		void VerifyLimitBoxAnnotation(const TestLimitBoxAnnotationData &expected, const Cloud::Model::LimitingBoxAnnotationNode &node, bool isReadOnly = false)
		{
			VerifyAnnotation(expected, node, isReadOnly);

			const auto &bounds = node.GetBounds();
			EXPECT_DOUBLE_EQ(bounds.min.x, expected.limitBox.min.x);
			EXPECT_DOUBLE_EQ(bounds.min.y, expected.limitBox.min.y);
			EXPECT_DOUBLE_EQ(bounds.min.z, expected.limitBox.min.z);
			EXPECT_DOUBLE_EQ(bounds.max.x, expected.limitBox.max.x);
			EXPECT_DOUBLE_EQ(bounds.max.y, expected.limitBox.max.y);
			EXPECT_DOUBLE_EQ(bounds.max.z, expected.limitBox.max.z);
			EXPECT_DOUBLE_EQ(bounds.offset.x, expected.limitBox.offset.x);
			EXPECT_DOUBLE_EQ(bounds.offset.y, expected.limitBox.offset.y);
			EXPECT_DOUBLE_EQ(bounds.offset.z, expected.limitBox.offset.z);
			EXPECT_DOUBLE_EQ(bounds.rotation.x, expected.limitBox.rotation.x);
			EXPECT_DOUBLE_EQ(bounds.rotation.y, expected.limitBox.rotation.y);
			EXPECT_DOUBLE_EQ(bounds.rotation.z, expected.limitBox.rotation.z);
		}

		const Cloud::Model::Node *FindAnnotationInScene(
			const Base::Uuid &rootNodeId,
			Cloud::Model::NodeType annotationType,
			const Base::Uuid &annotationId)
		{
			m_lastSceneNode = GetGraphQLManager().GetSceneNodeDetails(rootNodeId);
			if (!m_lastSceneNode) return nullptr;

			const Cloud::Model::Node *result = nullptr;
			std::function<void(const Cloud::Model::Node &)> search = [&](const Cloud::Model::Node &node)
			{
				if (node.GetType() == annotationType && node.GetId() == annotationId)
				{
					result = &node;
				}
				for (const auto &child : node.GetChildren())
				{
					search(*child);
				}
			};
			search(*m_lastSceneNode);
			return result;
		}

		IAuthManager::Ptr m_authManager;
		CSL::CloudFolder m_projectFolder;

		std::filesystem::path m_testDir;
		std::filesystem::path m_persistentTestDir;
		std::filesystem::path m_binariesTestDir;

		Base::Uuid m_projectId;
		Base::Uuid m_projectRootId;
		Base::Uuid m_remoteJobId;
		Base::Uuid m_remoteSetupId;
		Base::Uuid m_remoteScanId;
		Base::Uuid m_sceneId;

		Cloud::Model::CloudJob::Ptr m_job;
		Cloud::Model::CloudSetup::Ptr m_setup;
		Cloud::Model::CloudScan::Ptr m_scan;

		// Holds the scene node tree alive so FindAnnotationInScene can return raw pointers
		std::unique_ptr<Cloud::Model::Node> m_lastSceneNode;
	};

	TEST_F(AnnotationTests, TestAnnotationCategoriesAndLabelsCreation)
	{
		// ============================================================
		// Create categories and labels
		// ============================================================

		std::vector<TestCategoryData> categories = {
			{.name = "video", .priority = 1,
			 .values = {{ Base::Uuid::Random(), "VideoAnnotation1", "#00dead" },
				    { Base::Uuid::Random(), "VideoAnnotation2", "#00face" },
				    { Base::Uuid::Random(), "VideoAnnotation3", "#00babe" }}},
			{.name = "audio", .priority = 2,
			 .values = {{ Base::Uuid::Random(), "AudioAnnotation1", "#00beef" },
				    { Base::Uuid::Random(), "AudioAnnotation2", "#00cafe" },
				    { Base::Uuid::Random(), "AudioAnnotation3", "#00babe" }}}
		};

		std::vector<TestLabelData> labels = {
			{.name = "videoLabel", .priority = 1},
			{.name = "photoLabel", .priority = 2},
			{.name = "noteLabel",  .priority = 3}
		};

		CreateCategories(categories);
		CreateLabels(labels);

		// ============================================================
		// Verify all categories and labels
		// ============================================================

		VerifyCategoriesAndLabels(categories, labels);

		// ============================================================
		// Update category - test CategoryValue update logic:
		// - Existing ID: Update value with new data
		// - Null ID: Add new CategoryValue (server generates ID)
		// - Missing ID: Delete the value
		// ============================================================

		auto &videoCategory = categories[0];
		Base::Uuid videoValue1Id = videoCategory.values[0].id;

		videoCategory.name = "videoUpdated";
		videoCategory.priority = 10;
		videoCategory.values = {
			{ videoValue1Id, "UpdatedVideoAnnotation1", "#ff0000" },
			{ Base::Uuid::Null(), "NewVideoAnnotation", "#00ff00" }
		};

		auto updatedCategoryNode = GetGraphQLManager().UpdateAnnotationCategory(
			videoCategory.id, videoCategory.name, videoCategory.priority, videoCategory.values);
		ASSERT_NE(updatedCategoryNode, nullptr);
		ASSERT_EQ(updatedCategoryNode->GetChildren().size(), 1);

		BackfillCategoryIds(videoCategory, *updatedCategoryNode->GetChildren()[0]);

		// ============================================================
		// Update label
		// ============================================================

		auto &videoLabel = labels[0];
		videoLabel.name = "videoLabelUpdated";
		videoLabel.priority = 100;

		auto updatedLabelNode = GetGraphQLManager().UpdateAnnotationLabel(
			videoLabel.id, videoLabel.name, videoLabel.priority);
		ASSERT_NE(updatedLabelNode, nullptr);

		// ============================================================
		// Verify updated state via GetAnnotationCategories
		// ============================================================

		VerifyCategoriesAndLabels(categories, labels);

		// ============================================================
		// Delete audio category and photo label
		// ============================================================

		ASSERT_NE(DeleteAnnotationCategory(categories[1].id), nullptr);
		categories.erase(categories.begin() + 1);

		ASSERT_NE(DeleteAnnotationCategory(labels[1].id), nullptr);
		labels.erase(labels.begin() + 1);

		// ============================================================
		// Verify final structure matches mutated expected data
		// ============================================================

		VerifyCategoriesAndLabels(categories, labels);
	}

	TEST_F(AnnotationTests, TestLabelAnnotationCreateAndUpdate)
	{
		for (const auto rootNodeId : { m_job->GetSceneRootId(), m_setup->GetId(), m_scan->GetId() })
		{
			ASSERT_FALSE(rootNodeId.IsNull()) << "Could not find scene node";

			const std::vector<Cloud::AnnotationFile> commonFiles = {
				{ Base::Uuid::Null(), "test_document.pdf" },
				{ Base::Uuid::Null(), "test_image.jpg" }
			};

			// ============================================================
			// Create label annotations for the scene root node
			// ============================================================

			std::vector<TestLabelAnnotationData> annotations = {
				{{.title = "Annotation 1", .description = "Description for annotation 1",
						.lookAt = {.ref = {1.0, 2.0, 3.0}, .yaw = 45.0, .roll = 0.0, .pitch = 15.0, .distance = 5.0},
					.files = commonFiles},
					.position = {10.0, 20.0, 30.0}},
				{{.title = "Annotation 2", .description = "Description for annotation 2",
						.lookAt = {.ref = {5.0, 6.0, 7.0}, .yaw = 90.0, .roll = 10.0, .pitch = 30.0, .distance = 10.0},
					.files = commonFiles},
					.position = {50.0, 60.0, 70.0}},
				{{.title = "Annotation 3", .description = "Description for annotation 3",
						.lookAt = {.ref = {10.0, 20.0, 30.0}, .yaw = 180.0, .roll = 5.0, .pitch = 45.0, .distance = 15.0},
					.files = commonFiles},
					.position = {100.0, 200.0, 300.0}}
			};

			for (auto &annotation : annotations)
			{
				auto node = CreateLabelAnnotation(rootNodeId, annotation);
				ASSERT_NE(node, nullptr);
				EXPECT_FALSE(node->GetId().IsNull());
				annotation.id = node->GetId();
				VerifyLabelAnnotation(annotation, static_cast<const Cloud::Model::LabelAnnotationNode &>(*node));
			}

			// ============================================================
			// Update the created label annotations
			// ============================================================

			annotations[0].title = "Updated Annotation 1";
			annotations[0].description = "Updated description for annotation 1";
			annotations[0].position = {15.0, 25.0, 35.0};
			annotations[0].lookAt = {.ref = {1.5, 2.5, 3.5}, .yaw = 50.0, .roll = 5.0, .pitch = 20.0, .distance = 7.0};

			annotations[1].title = "Updated Annotation 2";
			annotations[1].description = "Updated description for annotation 2";
			annotations[1].position = {55.0, 65.0, 75.0};
			annotations[1].lookAt = {.ref = {5.5, 6.5, 7.5}, .yaw = 95.0, .roll = 15.0, .pitch = 35.0, .distance = 12.0};

			annotations[2].description = "Only description updated for annotation 3";

			for (const auto &annotation : annotations)
			{
				auto updatedNode = UpdateLabelAnnotation(annotation.id, annotation);
				ASSERT_NE(updatedNode, nullptr);
				EXPECT_EQ(updatedNode->GetId(), annotation.id);
				VerifyLabelAnnotation(annotation, static_cast<const Cloud::Model::LabelAnnotationNode &>(*updatedNode));
			}

			// ============================================================
			// Verify annotations exist in scene and match expected data
			// ============================================================
			for (const auto &annotation : annotations)
			{
				auto *foundNode = FindAnnotationInScene(rootNodeId, Cloud::Model::NodeType::LabelAnnotation, annotation.id);
				ASSERT_NE(foundNode, nullptr) << annotation.title << " not found in scene";
				VerifyLabelAnnotation(annotation, static_cast<const Cloud::Model::LabelAnnotationNode &>(*foundNode), true);
			}

			// ============================================================
			// Delete annotations and verify they are removed
			// ============================================================
			for (const auto &annotation : annotations)
			{
				auto deleteResult = DeleteAnnotation(annotation.id);
				ASSERT_NE(deleteResult, nullptr) << "DeleteAnnotation failed for " << annotation.title;
			}

			for (const auto &annotation : annotations)
			{
				EXPECT_EQ(FindAnnotationInScene(rootNodeId, Cloud::Model::NodeType::LabelAnnotation, annotation.id), nullptr)
				<< annotation.title << " should have been deleted";
			}
		}
	}

	TEST_F(AnnotationTests, TestLabelAnnotationWithCategoriesCreateAndUpdate)
	{
		for (const auto rootNodeId : { m_job->GetSceneRootId(), m_setup->GetId(), m_scan->GetId() })
		{
			ASSERT_FALSE(rootNodeId.IsNull()) << "Could not find scene node";

			// ============================================================
			// Create multiple annotation categories and labels
			// ============================================================

			std::vector<TestCategoryData> categories = {
				{.name = "IssueType", .priority = 1,
						.values = {{ Base::Uuid::Null(), "Critical", "#ff0000" },
							{ Base::Uuid::Null(), "Warning", "#ffaa00" },
							{ Base::Uuid::Null(), "Info", "#0000ff" }}},
				{.name = "Priority", .priority = 2,
						.values = {{ Base::Uuid::Null(), "High", "#ff0000" },
							{ Base::Uuid::Null(), "Medium", "#ffff00" },
							{ Base::Uuid::Null(), "Low", "#00ff00" }}},
				{.name = "Status", .priority = 3,
						.values = {{ Base::Uuid::Null(), "Open", "#0000ff" },
							{ Base::Uuid::Null(), "InProgress", "#ffaa00" },
							{ Base::Uuid::Null(), "Resolved", "#00ff00" },
							{ Base::Uuid::Null(), "Closed", "#888888" }}}
			};

			std::vector<TestLabelData> labels = {
				{.name = "AssignedTo", .priority = 1},
				{.name = "DueDate",    .priority = 2},
				{.name = "Notes",      .priority = 3}
			};

			CreateCategories(categories);
			CreateLabels(labels);

			// ============================================================
			// Create label annotation with ALL fields filled
			// ============================================================

			TestLabelAnnotationData annotationData = {
				{.title = "Full Annotation Test with Multiple Categories",
						.description = "This is a comprehensive test annotation with multiple annotation categories (IssueType, Priority, Status) and multiple annotation labels (AssignedTo, DueDate, Notes).",
						.lookAt = {.ref = {50.0, 60.0, 70.0}, .yaw = 135.0, .roll = 10.5, .pitch = 25.0, .distance = 50.0},
						.links = {{"https://www.example.com/documentation/annotation-guide.pdf"},
							{"https://support.hexagon.com/kb/article/12345"},
							{"https://github.com/hexagon/project/issues/42"}},
						.files = {{Base::Uuid::Null(), "site_inspection_report.pdf"},
							{Base::Uuid::Null(), "measurement_data.csv"},
							{Base::Uuid::Null(), "photo_evidence.jpg"}},
						.categories = {{categories[0].id, "Critical"}, {categories[1].id, "High"}, {categories[2].id, "Open"},
							{labels[0].id, "John Smith"}, {labels[1].id, "2026-03-15"},
							{labels[2].id, "Needs immediate attention - structural issue detected"}}},
					.position = {100.5, 200.75, 300.25}
			};

			auto annotationNode = CreateLabelAnnotation(rootNodeId, annotationData);
			ASSERT_NE(annotationNode, nullptr);
			EXPECT_FALSE(annotationNode->GetId().IsNull());
			annotationData.id = annotationNode->GetId();
			VerifyLabelAnnotation(annotationData, static_cast<const Cloud::Model::LabelAnnotationNode &>(*annotationNode));

			// ============================================================
			// Update the annotation with modified data
			// ============================================================

			annotationData.title = "Updated Full Annotation Test with Multiple Categories";
			annotationData.description = "This annotation has been updated with new position, links, files, and modified category/label values.";
			annotationData.lookAt = {.ref = {75.0, 85.0, 95.0}, .yaw = 180.0, .roll = 15.0, .pitch = 30.0, .distance = 75.0};
			annotationData.links = {{"https://www.example.com/updated-documentation.pdf"},
				{"https://support.hexagon.com/kb/article/67890"}};
			annotationData.files = {{Base::Uuid::Null(), "updated_report.pdf"},
				{Base::Uuid::Null(), "new_measurements.xlsx"}};
			annotationData.categories = {{categories[0].id, "Warning"}, {categories[1].id, "Medium"}, {categories[2].id, "InProgress"},
				{labels[0].id, "Jane Doe"}, {labels[1].id, "2026-04-01"},
				{labels[2].id, "Issue being investigated - updated status to in progress"}};
			annotationData.position = {150.0, 250.0, 350.0};

			auto updatedAnnotationNode = UpdateLabelAnnotation(annotationData.id, annotationData);
			ASSERT_NE(updatedAnnotationNode, nullptr);
			EXPECT_EQ(updatedAnnotationNode->GetId(), annotationData.id);
			VerifyLabelAnnotation(annotationData, static_cast<const Cloud::Model::LabelAnnotationNode &>(*updatedAnnotationNode));

			// ============================================================
			// Verify the annotation exists in scene and matches expected data
			// ============================================================
			auto *foundNode = FindAnnotationInScene(rootNodeId, Cloud::Model::NodeType::LabelAnnotation, annotationData.id);
			ASSERT_NE(foundNode, nullptr) << "Updated annotation not found in scene";
			VerifyLabelAnnotation(annotationData, static_cast<const Cloud::Model::LabelAnnotationNode &>(*foundNode), true);

			// ============================================================
			// Delete annotation and verify it is removed
			// ============================================================
			auto deleteAnnotationResult = DeleteAnnotation(annotationData.id);
			ASSERT_NE(deleteAnnotationResult, nullptr) << "DeleteAnnotation failed";

			EXPECT_EQ(FindAnnotationInScene(rootNodeId, Cloud::Model::NodeType::LabelAnnotation, annotationData.id), nullptr)
			<< "Annotation should have been deleted but was still found in scene";

			// ============================================================
			// Clean up: Delete all created annotation categories and labels
			// ============================================================
			for (const auto &category : categories)
			{
				ASSERT_NE(DeleteAnnotationCategory(category.id), nullptr);
			}
			for (const auto &label : labels)
			{
				ASSERT_NE(DeleteAnnotationCategory(label.id), nullptr);
			}
		}
	}

	TEST_F(AnnotationTests, TestMeasurementAnnotationCreateAndUpdate)
	{
		for (const auto rootNodeId : { m_job->GetSceneRootId(), m_setup->GetId(), m_scan->GetId() })
		{
			ASSERT_FALSE(rootNodeId.IsNull()) << "Could not find sene node";

			const std::vector<Cloud::AnnotationFile> commonFiles = {
				{ Base::Uuid::Null(), "measurement_data.csv" }
			};

			// ============================================================
			// Create measurement annotations for the scene root node
			// ============================================================

			std::vector<TestMeasurementAnnotationData> annotations = {
				{{.title = "Measurement Annotation 1", .description = "Distance measurement from point A to point B",
						.lookAt = {.ref = {1.0, 2.0, 3.0}, .yaw = 45.0, .roll = 0.0, .pitch = 15.0, .distance = 5.0},
					.files = commonFiles},
					.points = {10.0, 20.0, 30.0}},
				{{.title = "Measurement Annotation 2", .description = "Area measurement for floor section",
						.lookAt = {.ref = {5.0, 6.0, 7.0}, .yaw = 90.0, .roll = 10.0, .pitch = 30.0, .distance = 10.0},
					.files = commonFiles},
					.points = {50.0, 60.0, 70.0}},
				{{.title = "Measurement Annotation 3", .description = "Height measurement for wall section",
						.lookAt = {.ref = {10.0, 20.0, 30.0}, .yaw = 180.0, .roll = 5.0, .pitch = 45.0, .distance = 15.0},
					.files = commonFiles},
					.points = {100.0, 200.0, 300.0}}
			};

			for (auto &annotation : annotations)
			{
				auto node = CreateMeasurementAnnotation(rootNodeId, annotation);
				ASSERT_NE(node, nullptr);
				EXPECT_FALSE(node->GetId().IsNull());
				annotation.id = node->GetId();
				VerifyMeasurementAnnotation(annotation, static_cast<const Cloud::Model::MeasurementAnnotationNode &>(*node));
			}

			// ============================================================
			// Update the created measurement annotations
			// ============================================================

			annotations[0].title = "Updated Measurement Annotation 1";
			annotations[0].description = "Updated distance measurement";
			annotations[0].points = {15.0, 25.0, 35.0};
			annotations[0].lookAt = {.ref = {1.5, 2.5, 3.5}, .yaw = 50.0, .roll = 5.0, .pitch = 20.0, .distance = 7.0};

			annotations[1].title = "Updated Measurement Annotation 2";
			annotations[1].description = "Updated area measurement";
			annotations[1].points = {55.0, 65.0, 75.0};
			annotations[1].lookAt = {.ref = {5.5, 6.5, 7.5}, .yaw = 95.0, .roll = 15.0, .pitch = 35.0, .distance = 12.0};

			annotations[2].description = "Only description updated for measurement annotation 3";

			for (const auto &annotation : annotations)
			{
				auto updatedNode = UpdateMeasurementAnnotation(annotation.id, annotation);
				ASSERT_NE(updatedNode, nullptr);
				EXPECT_EQ(updatedNode->GetId(), annotation.id);
				VerifyMeasurementAnnotation(annotation, static_cast<const Cloud::Model::MeasurementAnnotationNode &>(*updatedNode));
			}

			// ============================================================
			// Verify annotations exist in scene
			// ============================================================
			for (const auto &annotation : annotations)
			{
				auto *foundNode = FindAnnotationInScene(rootNodeId, Cloud::Model::NodeType::MeasurementAnnotation, annotation.id);
				ASSERT_NE(foundNode, nullptr) << annotation.title << " not found in scene";
				VerifyMeasurementAnnotation(annotation, static_cast<const Cloud::Model::MeasurementAnnotationNode &>(*foundNode), true);
			}

			// ============================================================
			// Delete annotations and verify they are removed
			// ============================================================
			for (const auto &annotation : annotations)
			{
				auto deleteResult = DeleteAnnotation(annotation.id);
				ASSERT_NE(deleteResult, nullptr) << "DeleteAnnotation failed for " << annotation.title;
			}

			for (const auto &annotation : annotations)
			{
				EXPECT_EQ(FindAnnotationInScene(rootNodeId, Cloud::Model::NodeType::MeasurementAnnotation, annotation.id), nullptr)
				<< annotation.title << " should have been deleted";
			}
		}
	}

	TEST_F(AnnotationTests, TestLimitingBoxAnnotationCreateAndUpdate)
	{
		for (const auto rootNodeId : { m_job->GetSceneRootId(), m_setup->GetId(), m_scan->GetId() })
		{
			ASSERT_FALSE(rootNodeId.IsNull()) << "Could not find scene node";

			// ============================================================
			// Create limiting box annotations for the scene root node
			// ============================================================

			std::vector<TestLimitBoxAnnotationData> annotations = {
				{{.title = "Limit Box Annotation 1", .description = "Clipping box for room section A",
					.lookAt = {.ref = {0.0, 0.0, 0.0}, .yaw = 45.0, .roll = 0.0, .pitch = 15.0, .distance = 25.0}},
						.limitBox = {.min = {-10.0, -10.0, -10.0}, .max = {10.0, 10.0, 10.0},
							.offset = {0.0, 0.0, 0.0}, .rotation = {0.0, 0.0, 0.0}}},
				{{.title = "Limit Box Annotation 2", .description = "Clipping box for corridor section",
					.lookAt = {.ref = {100.0, 50.0, 15.0}, .yaw = 90.0, .roll = 0.0, .pitch = 30.0, .distance = 100.0}},
						.limitBox = {.min = {-50.0, -20.0, 0.0}, .max = {50.0, 20.0, 30.0},
							.offset = {100.0, 50.0, 0.0}, .rotation = {0.0, 45.0, 0.0}}},
				{{.title = "Limit Box Annotation 3", .description = "Clipping box for entire floor",
					.lookAt = {.ref = {0.0, 0.0, 25.0}, .yaw = 180.0, .roll = 0.0, .pitch = 45.0, .distance = 200.0}},
						.limitBox = {.min = {0.0, 0.0, 0.0}, .max = {200.0, 150.0, 50.0},
							.offset = {-100.0, -75.0, 0.0}, .rotation = {0.0, 0.0, 15.0}}}
			};

			for (auto &annotation : annotations)
			{
				auto node = CreateLimitBoxAnnotation(rootNodeId, annotation);
				ASSERT_NE(node, nullptr);
				EXPECT_FALSE(node->GetId().IsNull());
				annotation.id = node->GetId();
				VerifyLimitBoxAnnotation(annotation, static_cast<const Cloud::Model::LimitingBoxAnnotationNode &>(*node));
			}

			// ============================================================
			// Update the created limiting box annotations
			// ============================================================

			annotations[0].title = "Updated Limit Box Annotation 1";
			annotations[0].description = "Updated clipping box for expanded room section";
			annotations[0].limitBox = {.min = {-15.0, -15.0, -15.0}, .max = {15.0, 15.0, 15.0},
				.offset = {5.0, 5.0, 0.0}, .rotation = {0.0, 30.0, 0.0}};
			annotations[0].lookAt = {.ref = {5.0, 5.0, 0.0}, .yaw = 60.0, .roll = 5.0, .pitch = 20.0, .distance = 35.0};

			annotations[1].title = "Updated Limit Box Annotation 2";
			annotations[1].description = "Updated clipping box for extended corridor";
			annotations[1].limitBox = {.min = {-60.0, -25.0, -5.0}, .max = {60.0, 25.0, 35.0},
				.offset = {100.0, 50.0, 0.0}, .rotation = {0.0, 90.0, 0.0}};
			annotations[1].lookAt = {.ref = {100.0, 50.0, 15.0}, .yaw = 135.0, .roll = 0.0, .pitch = 25.0, .distance = 120.0};

			annotations[2].description = "Only description updated for floor clipping box";

			for (const auto &annotation : annotations)
			{
				auto updatedNode = UpdateLimitBoxAnnotation(annotation.id, annotation);
				ASSERT_NE(updatedNode, nullptr);
				EXPECT_EQ(updatedNode->GetId(), annotation.id);
				VerifyLimitBoxAnnotation(annotation, static_cast<const Cloud::Model::LimitingBoxAnnotationNode &>(*updatedNode));
			}

			// ============================================================
			// Verify annotations exist in scene
			// ============================================================
			for (const auto &annotation : annotations)
			{
				auto *foundNode = FindAnnotationInScene(rootNodeId, Cloud::Model::NodeType::LimitingBoxAnnotation, annotation.id);
				ASSERT_NE(foundNode, nullptr) << annotation.title << " not found in scene";
				VerifyLimitBoxAnnotation(annotation, static_cast<const Cloud::Model::LimitingBoxAnnotationNode &>(*foundNode), true);
			}

			// ============================================================
			// Delete annotations and verify they are removed
			// ============================================================
			for (const auto &annotation : annotations)
			{
				auto deleteResult = DeleteAnnotation(annotation.id);
				ASSERT_NE(deleteResult, nullptr) << "DeleteAnnotation failed for " << annotation.title;
			}

			for (const auto &annotation : annotations)
			{
				EXPECT_EQ(FindAnnotationInScene(rootNodeId, Cloud::Model::NodeType::LimitingBoxAnnotation, annotation.id), nullptr)
				<< annotation.title << " should have been deleted";
			}
		}
	}

	TEST_F(AnnotationTests, TestMeasurementAnnotationWithCategoriesCreateAndUpdate)
	{
		for (const auto rootNodeId : { m_job->GetSceneRootId(), m_setup->GetId(), m_scan->GetId() })
		{
			ASSERT_FALSE(rootNodeId.IsNull()) << "Could not find scene node";

			// ============================================================
			// Create multiple annotation categories and labels
			// ============================================================

			std::vector<TestCategoryData> categories = {
				{.name = "MeasurementType", .priority = 1,
						.values = {{ Base::Uuid::Null(), "Distance", "#ff0000" },
							{ Base::Uuid::Null(), "Area", "#00ff00" },
							{ Base::Uuid::Null(), "Volume", "#0000ff" }}},
				{.name = "Accuracy", .priority = 2,
						.values = {{ Base::Uuid::Null(), "High", "#00ff00" },
							{ Base::Uuid::Null(), "Medium", "#ffff00" },
							{ Base::Uuid::Null(), "Low", "#ff0000" }}}
			};

			std::vector<TestLabelData> labels = {
				{.name = "MeasuredBy", .priority = 1},
				{.name = "Unit",       .priority = 2}
			};

			CreateCategories(categories);
			CreateLabels(labels);

			// ============================================================
			// Create measurement annotation with ALL fields filled
			// ============================================================

			TestMeasurementAnnotationData annotationData = {
				{.title = "Full Measurement Test with Categories",
						.description = "Comprehensive measurement annotation with categories and labels.",
						.lookAt = {.ref = {10.0, 20.0, 30.0}, .yaw = 90.0, .roll = 5.0, .pitch = 20.0, .distance = 15.0},
						.links = {{"https://www.example.com/measurement-guide.pdf"},
							{"https://support.hexagon.com/kb/article/99999"}},
						.files = {{Base::Uuid::Null(), "measurement_export.csv"},
							{Base::Uuid::Null(), "measurement_screenshot.png"}},
						.categories = {{categories[0].id, "Distance"}, {categories[1].id, "High"},
							{labels[0].id, "John Smith"}, {labels[1].id, "meters"}}},
					.points = {100.0, 200.0, 300.0}
			};

			auto annotationNode = CreateMeasurementAnnotation(rootNodeId, annotationData);
			ASSERT_NE(annotationNode, nullptr);
			EXPECT_FALSE(annotationNode->GetId().IsNull());
			annotationData.id = annotationNode->GetId();
			VerifyMeasurementAnnotation(annotationData, static_cast<const Cloud::Model::MeasurementAnnotationNode &>(*annotationNode));

			// ============================================================
			// Update the annotation with modified data
			// ============================================================

			annotationData.title = "Updated Measurement with Categories";
			annotationData.description = "Updated measurement annotation with modified categories and labels.";
			annotationData.lookAt = {.ref = {15.0, 25.0, 35.0}, .yaw = 120.0, .roll = 10.0, .pitch = 30.0, .distance = 20.0};
			annotationData.links = {{"https://www.example.com/updated-measurement-guide.pdf"}};
			annotationData.files = {{Base::Uuid::Null(), "updated_measurement.csv"}};
			annotationData.categories = {{categories[0].id, "Area"}, {categories[1].id, "Medium"},
				{labels[0].id, "Jane Doe"}, {labels[1].id, "square meters"}};
			annotationData.points = {150.0, 250.0, 350.0};

			auto updatedNode = UpdateMeasurementAnnotation(annotationData.id, annotationData);
			ASSERT_NE(updatedNode, nullptr);
			EXPECT_EQ(updatedNode->GetId(), annotationData.id);
			VerifyMeasurementAnnotation(annotationData, static_cast<const Cloud::Model::MeasurementAnnotationNode &>(*updatedNode));

			// ============================================================
			// Verify the annotation exists in scene and matches expected data
			// ============================================================
			auto *foundNode = FindAnnotationInScene(rootNodeId, Cloud::Model::NodeType::MeasurementAnnotation, annotationData.id);
			ASSERT_NE(foundNode, nullptr) << "Updated measurement annotation not found in scene";
			VerifyMeasurementAnnotation(annotationData, static_cast<const Cloud::Model::MeasurementAnnotationNode &>(*foundNode), true);

			// ============================================================
			// Delete annotation and verify it is removed
			// ============================================================
			auto deleteResult = DeleteAnnotation(annotationData.id);
			ASSERT_NE(deleteResult, nullptr) << "DeleteAnnotation failed";

			EXPECT_EQ(FindAnnotationInScene(rootNodeId, Cloud::Model::NodeType::MeasurementAnnotation, annotationData.id), nullptr)
			<< "Measurement annotation should have been deleted but was still found in scene";

			// ============================================================
			// Clean up: Delete all created annotation categories and labels
			// ============================================================
			for (const auto &category : categories)
			{
				ASSERT_NE(DeleteAnnotationCategory(category.id), nullptr);
			}
			for (const auto &label : labels)
			{
				ASSERT_NE(DeleteAnnotationCategory(label.id), nullptr);
			}
		}
	}

	TEST_F(AnnotationTests, TestLimitingBoxAnnotationWithCategoriesCreateAndUpdate)
	{
		for (const auto rootNodeId : { m_job->GetSceneRootId(), m_setup->GetId(), m_scan->GetId() })
		{
			ASSERT_FALSE(rootNodeId.IsNull()) << "Could not find scene node";

			// ============================================================
			// Create multiple annotation categories and labels
			// ============================================================

			std::vector<TestCategoryData> categories = {
				{.name = "ClipPurpose", .priority = 1,
						.values = {{ Base::Uuid::Null(), "Isolation", "#ff0000" },
							{ Base::Uuid::Null(), "Inspection", "#00ff00" },
							{ Base::Uuid::Null(), "Export", "#0000ff" }}},
				{.name = "Floor", .priority = 2,
						.values = {{ Base::Uuid::Null(), "Ground", "#888888" },
							{ Base::Uuid::Null(), "First", "#aaaaaa" },
							{ Base::Uuid::Null(), "Second", "#cccccc" }}}
			};

			std::vector<TestLabelData> labels = {
				{.name = "CreatedFor", .priority = 1},
				{.name = "Region",    .priority = 2}
			};

			CreateCategories(categories);
			CreateLabels(labels);

			// ============================================================
			// Create limiting box annotation with ALL fields filled
			// ============================================================

			TestLimitBoxAnnotationData annotationData = {
				{.title = "Full Limit Box Test with Categories",
						.description = "Comprehensive clipping box annotation with categories and labels.",
						.lookAt = {.ref = {50.0, 50.0, 10.0}, .yaw = 90.0, .roll = 0.0, .pitch = 30.0, .distance = 80.0},
						.links = {{"https://www.example.com/clipping-guide.pdf"},
							{"https://support.hexagon.com/kb/article/55555"}},
						.files = {{Base::Uuid::Null(), "floor_plan.pdf"},
							{Base::Uuid::Null(), "clip_region_screenshot.png"}},
						.categories = {{categories[0].id, "Inspection"}, {categories[1].id, "Ground"},
							{labels[0].id, "Site Engineer"}, {labels[1].id, "Building A - West Wing"}}},
					.limitBox = {.min = {-25.0, -15.0, 0.0}, .max = {25.0, 15.0, 30.0},
						.offset = {50.0, 50.0, 0.0}, .rotation = {0.0, 30.0, 0.0}}
			};

			auto annotationNode = CreateLimitBoxAnnotation(rootNodeId, annotationData);
			ASSERT_NE(annotationNode, nullptr);
			EXPECT_FALSE(annotationNode->GetId().IsNull());
			annotationData.id = annotationNode->GetId();
			VerifyLimitBoxAnnotation(annotationData, static_cast<const Cloud::Model::LimitingBoxAnnotationNode &>(*annotationNode));

			// ============================================================
			// Update the annotation with modified data
			// ============================================================

			annotationData.title = "Updated Limit Box with Categories";
			annotationData.description = "Updated clipping box annotation with modified categories and labels.";
			annotationData.lookAt = {.ref = {60.0, 60.0, 15.0}, .yaw = 135.0, .roll = 5.0, .pitch = 25.0, .distance = 100.0};
			annotationData.links = {{"https://www.example.com/updated-clipping-guide.pdf"}};
			annotationData.files = {{Base::Uuid::Null(), "updated_floor_plan.pdf"}};
			annotationData.categories = {{categories[0].id, "Export"}, {categories[1].id, "First"},
				{labels[0].id, "Project Manager"}, {labels[1].id, "Building A - East Wing"}};
			annotationData.limitBox = {.min = {-30.0, -20.0, -5.0}, .max = {30.0, 20.0, 35.0},
				.offset = {60.0, 60.0, 0.0}, .rotation = {0.0, 45.0, 0.0}};

			auto updatedNode = UpdateLimitBoxAnnotation(annotationData.id, annotationData);
			ASSERT_NE(updatedNode, nullptr);
			EXPECT_EQ(updatedNode->GetId(), annotationData.id);
			VerifyLimitBoxAnnotation(annotationData, static_cast<const Cloud::Model::LimitingBoxAnnotationNode &>(*updatedNode));

			// ============================================================
			// Verify the annotation exists in scene and matches expected data
			// ============================================================
			auto *foundNode = FindAnnotationInScene(rootNodeId, Cloud::Model::NodeType::LimitingBoxAnnotation, annotationData.id);
			ASSERT_NE(foundNode, nullptr) << "Updated limit box annotation not found in scene";
			VerifyLimitBoxAnnotation(annotationData, static_cast<const Cloud::Model::LimitingBoxAnnotationNode &>(*foundNode), true);

			// ============================================================
			// Delete annotation and verify it is removed
			// ============================================================
			auto deleteResult = DeleteAnnotation(annotationData.id);
			ASSERT_NE(deleteResult, nullptr) << "DeleteAnnotation failed";

			EXPECT_EQ(FindAnnotationInScene(rootNodeId, Cloud::Model::NodeType::LimitingBoxAnnotation, annotationData.id), nullptr)
			<< "Limit box annotation should have been deleted but was still found in scene";

			// ============================================================
			// Clean up: Delete all created annotation categories and labels
			// ============================================================
			for (const auto &category : categories)
			{
				ASSERT_NE(DeleteAnnotationCategory(category.id), nullptr);
			}
			for (const auto &label : labels)
			{
				ASSERT_NE(DeleteAnnotationCategory(label.id), nullptr);
			}
		}
	}

	// TODO: Test original ID of annotation and annotation files in transaction when they are supported by HxDR
}
