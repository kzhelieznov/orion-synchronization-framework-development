//------------------------------------------------------------
// Name: ParsersTests.h
//
// Description: Parser tests
// Copyright (c) 2025, Leica Geosystems.  All rights reserved.
//------------------------------------------------------------

#include <Base/Converters.h>
#include <Base/Uuid.h>
#include <Cloud/Model/AnnotationCategoryNode.h>
#include <Cloud/Model/AnnotationLabelNode.h>
#include <Cloud/Model/CategoryValueNode.h>
#include <Cloud/Model/ErrorNode.h>
#include <Cloud/Model/LockNode.h>
#include <Cloud/Model/ResultNode.h>
#include <Cloud/Model/SceneNode.h>
#include <Cloud/Model/SceneRootNode.h>
#include <Cloud/Model/ProjectSceneNode.h>
#include <Cloud/Parsers/AnnotationCategoriesQueryParser.h>
#include <Cloud/Parsers/CreateAnnotationCategoryParser.h>
#include <Cloud/Parsers/CreateAnnotationLabelParser.h>
#include <Cloud/Parsers/LabelAnnotationOutputParser.h>
#include <Cloud/Parsers/MeasurementAnnotationOutputParser.h>
#include <Cloud/Parsers/LimitingBoxAnnotationOutputParser.h>
#include <Cloud/Model/LabelAnnotationNode.h>
#include <Cloud/Model/MeasurementAnnotationNode.h>
#include <Cloud/Model/LimitingBoxAnnotationNode.h>
#include <Cloud/Parsers/CreateLockParser.h>
#include <Cloud/Parsers/CreateMutationParser.h>
#include <Cloud/Parsers/CreateCustomMetadataParser.h>
#include <Cloud/Parsers/DeleteMutationParser.h>
#include <Cloud/Parsers/DeleteWithIdAsResultParser.h>
#include <Cloud/Parsers/ModificationQueryParser.h>
#include <Cloud/Parsers/GetProjectScenesParser.h>
#include <Cloud/Parsers/ReleaseLockParser.h>
#include <Cloud/Parsers/SceneDetailsQueryParser.h>
#include <Cloud/Parsers/SceneLocksParser.h>
#include <Cloud/Parsers/SceneNodeDetailsQueryParser.h>
#include <Cloud/Parsers/UpdateMutationParser.h>
#include <Cloud/Parsers/UpdateCustomMetadataParser.h>
#include "TestHelpers.h"
#include <Helpers/MathTypes.h>
#include <gtest/gtest.h>
#include <nlohmann/json.hpp>

#include <stdexcept>
#include <vector>

using namespace Hexagon::Orion;
using namespace Hexagon::Orion::Cloud;

namespace
{
	std::vector<Parser::IResponseParser::Ptr> GetParsers()
	{
		return {
			static_pointer_cast<Parser::IResponseParser>(Parser::CreateMutationParser::Create()),
			static_pointer_cast<Parser::IResponseParser>(Parser::DeleteMutationParser::Create()),
			static_pointer_cast<Parser::IResponseParser>(Parser::ModificationQueryParser::Create()),
			static_pointer_cast<Parser::IResponseParser>(Parser::SceneDetailsQueryParser::Create()),
			static_pointer_cast<Parser::IResponseParser>(Parser::SceneNodeDetailsQueryParser::Create()),
			static_pointer_cast<Parser::IResponseParser>(Parser::UpdateMutationParser::Create())
		};
	}
	Model::Node *FindNodeByType(const Model::Node::ChildrenList &list, Model::NodeType type)
	{
		for (const auto &node : list)
		{
			if (node->GetType() == type)
			{
				return node.get();
			}
		}
		return nullptr;
	}

	Model::Node *FindNodeById(const Model::Node::ChildrenList &list, const Base::Uuid &id)
	{
		for (const auto &node : list)
		{
			if (node->GetId() == id)
			{
				return node.get();
			}
		}
		return nullptr;
	}


	struct NodeDescription
	{
		NodeDescription(Cloud::Model::NodeType type, const Base::Uuid &id) : type(type), id(id)
		{
		}

		NodeDescription(Cloud::Model::NodeType type, const Base::Uuid &id, const Base::Uuid &originalId, const std::string &name,
				uint64_t modifiedAt, uint64_t cascadeModifiedAt, bool defaultVersion,
				const std::vector<NodeDescription> &children = {})
			: type(type)
			, id(id)
			, originalId(originalId)
			, name(name)
			, modifiedAt(modifiedAt)
			, cascadeModifiedAt(cascadeModifiedAt)
			, defaultVersion(defaultVersion)
			, children(children)
		{
		}
		NodeDescription(Cloud::Model::NodeType type, const std::string &id, const std::string &originalId, const std::string &name,
				uint64_t modifiedAt, uint64_t cascadeModifiedAt, bool defaultVersion,
				const std::vector<NodeDescription> &children = {})
			: type(type)
			, id(Base::Uuid(id))
			, originalId(Base::Uuid(originalId))
			, name(name)
			, modifiedAt(modifiedAt)
			, cascadeModifiedAt(cascadeModifiedAt)
			, defaultVersion(defaultVersion)
			, children(children)
		{
		}
		Cloud::Model::NodeType type;
		Base::Uuid id;
		Base::Uuid originalId;
		std::string name;
		uint64_t modifiedAt = 0;
		uint64_t cascadeModifiedAt = 0;
		bool defaultVersion = true;
		std::vector<NodeDescription> children;
	};

	void VerifyNodeRecursively(const Model::Node::ChildrenList &nodeChildren, const NodeDescription &expected)
	{
		auto parsedData = FindNodeById(nodeChildren, expected.id);
		if (!parsedData)
		{
			std::cout << "Node not found by id: " << expected.id << std::endl;
		}
		ASSERT_NE(parsedData, nullptr);
		EXPECT_EQ(parsedData->GetType(), expected.type);
		EXPECT_EQ(parsedData->GetName(), expected.name);
		EXPECT_EQ(parsedData->GetOriginalId(), expected.originalId);
		EXPECT_EQ(parsedData->GetModificationTime(), expected.modifiedAt);
		EXPECT_EQ(parsedData->GetCascadeModificationTime(), expected.cascadeModifiedAt);
		EXPECT_EQ(parsedData->IsDefault(), expected.defaultVersion);
		const auto &parsedChildren = parsedData->GetChildren();
		if (parsedChildren.size() != expected.children.size())
		{
			std::cout << "Expected Id size mismatch: " << expected.id << std::endl;
		}
		ASSERT_EQ(parsedChildren.size(), expected.children.size());
		for (const auto &expectedChild : expected.children)
		{
			VerifyNodeRecursively(parsedChildren, expectedChild);
		}
	}

	void VerifyNodeTree(const Model::Node::ChildrenList &nodeChildren, const std::vector<NodeDescription> &expectedData)
	{
		for (const auto &expected : expectedData)
		{
			VerifyNodeRecursively(nodeChildren, expected);
		}
	}
}

TEST(ParserTests, CreateMutationParserTest)
{
	const std::string response = R"({"data":{"createMutation":{"id":"a95f3d6e-1742-4e64-ac41-6345bba12926","originalId":"a95f3d6e-1742-4e64-ac41-6345bba12926","defaultVersion":true,"name":"Job001","createdAt":"2025-03-20T08:27:38.319Z","modifiedAt":"2025-03-20T08:27:38.319Z","lock":null,"rootNode":
	    {"id":"532332ea-46d6-49aa-8b46-623e6b8336f7","originalId":"532332ea-46d6-49aa-8b46-623e6b8336f7","defaultVersion":true,"lock":null}}}})";
	auto parser = Parser::CreateMutationParser::Create();
	auto result = parser->Parse(response);
	ASSERT_NE(result, nullptr);
	EXPECT_EQ(result->GetId(), Base::Uuid("a95f3d6e-1742-4e64-ac41-6345bba12926"));
	EXPECT_EQ(result->GetOriginalId(),  Base::Uuid("a95f3d6e-1742-4e64-ac41-6345bba12926"));
	EXPECT_EQ(result->IsDefault(), true);
	EXPECT_EQ(result->GetName(), "Job001");
	EXPECT_FALSE(result->GetLock().has_value());
	const auto modificationTime = Base::Converters::ToTimestamp("2025-03-20T08:27:38.319Z");
	EXPECT_EQ(result->GetModificationTime(), modificationTime);
	ASSERT_EQ(result->GetChildren().size(), 1);
	const auto &rootNode = result->GetChildren()[0];
	EXPECT_EQ(rootNode->GetId(), Base::Uuid("532332ea-46d6-49aa-8b46-623e6b8336f7"));
	EXPECT_EQ(rootNode->GetModificationTime(), modificationTime);
	EXPECT_EQ(rootNode->GetOriginalId(), Base::Uuid("532332ea-46d6-49aa-8b46-623e6b8336f7"));
	EXPECT_EQ(rootNode->IsDefault(), true);
	EXPECT_FALSE(rootNode->GetLock().has_value());
}

TEST(ParserTests, CreateMutationParserEmptyVersionDataTest)
{
	const std::string response = R"({"data":{"createMutation":{"id":"a95f3d6e-1742-4e64-ac41-6345bba12926","name":"Job001","createdAt":"2025-03-20T08:27:38.319Z","modifiedAt":"2025-03-20T08:27:38.319Z","rootNode":
	    {"id":"532332ea-46d6-49aa-8b46-623e6b8336f7"}}}})";
	auto parser = Parser::CreateMutationParser::Create();
	auto result = parser->Parse(response);
	ASSERT_NE(result, nullptr);
	EXPECT_EQ(result->GetId(), Base::Uuid("a95f3d6e-1742-4e64-ac41-6345bba12926"));
	EXPECT_EQ(result->GetOriginalId(), Base::Uuid());
	EXPECT_EQ(result->IsDefault(), true);
	EXPECT_EQ(result->GetName(), "Job001");
	const auto modificationTime = Base::Converters::ToTimestamp("2025-03-20T08:27:38.319Z");
	EXPECT_EQ(result->GetModificationTime(), modificationTime);
	ASSERT_EQ(result->GetChildren().size(), 1);
	const auto &rootNode = result->GetChildren()[0];
	EXPECT_EQ(rootNode->GetId(), Base::Uuid("532332ea-46d6-49aa-8b46-623e6b8336f7"));
	EXPECT_EQ(rootNode->GetModificationTime(), modificationTime);
	EXPECT_EQ(rootNode->GetOriginalId(), Base::Uuid());
	EXPECT_EQ(rootNode->IsDefault(), true);
}

TEST(ParserTests, CreateMutationWithOriginalIdParserTest)
{
	const std::string response = R"({"data":{"createMutation":{"id":"a95f3d6e-1742-4e64-ac41-6345bba12926","originalId":"d6b7ed7e-68d4-44e8-a630-acd9a836c6d1","defaultVersion":false,"name":"Job001","createdAt":"2025-03-20T08:27:38.319Z","modifiedAt":"2025-03-20T08:27:38.319Z","lock":{"id":"541d9520-cd7b-4167-ac54-bb19e82489dc","name":"mylock","transactionLock":true,"owner":{"id":"feedbabe-cafe-beef-face-deadbeefbabe"}},"rootNode":
	    {"id":"532332ea-46d6-49aa-8b46-623e6b8336f7","originalId":"532332ea-46d6-49aa-8b46-623e6b8336f7","defaultVersion":true,"lock":{"id":"541d9520-cd7b-4167-ac54-bb19e82489dc","name":"mylock","transactionLock":true,"owner":{"id":"feedbabe-cafe-beef-face-deadbeefbabe"}}}}}})";
	auto parser = Parser::CreateMutationParser::Create();
	auto result = parser->Parse(response);
	ASSERT_NE(result, nullptr);
	EXPECT_EQ(result->GetId(), Base::Uuid("a95f3d6e-1742-4e64-ac41-6345bba12926"));
	EXPECT_EQ(result->GetName(), "Job001");
	EXPECT_EQ(result->GetOriginalId(), Base::Uuid("d6b7ed7e-68d4-44e8-a630-acd9a836c6d1"));
	EXPECT_EQ(result->IsDefault(), false);
	auto lock = result->GetLock();
	ASSERT_TRUE(lock.has_value());
	EXPECT_EQ(lock->id, Base::Uuid("541d9520-cd7b-4167-ac54-bb19e82489dc"));
	EXPECT_EQ(lock->name, "mylock");
	EXPECT_EQ(lock->transactionLock, true);
	EXPECT_EQ(lock->owner, Base::Uuid("feedbabe-cafe-beef-face-deadbeefbabe"));
	const auto modificationTime = Base::Converters::ToTimestamp("2025-03-20T08:27:38.319Z");
	EXPECT_EQ(result->GetModificationTime(), modificationTime);
	ASSERT_EQ(result->GetChildren().size(), 1);
	const auto &rootNode = result->GetChildren()[0];
	EXPECT_EQ(rootNode->GetId(), Base::Uuid("532332ea-46d6-49aa-8b46-623e6b8336f7"));
	EXPECT_EQ(rootNode->GetModificationTime(), modificationTime);
	EXPECT_EQ(rootNode->GetOriginalId(), Base::Uuid("532332ea-46d6-49aa-8b46-623e6b8336f7"));
	EXPECT_EQ(rootNode->IsDefault(), true);
	lock = rootNode->GetLock();
	ASSERT_TRUE(lock.has_value());
	EXPECT_EQ(lock->id, Base::Uuid("541d9520-cd7b-4167-ac54-bb19e82489dc"));
	EXPECT_EQ(lock->name, "mylock");
	EXPECT_EQ(lock->transactionLock, true);
	EXPECT_EQ(lock->owner, Base::Uuid("feedbabe-cafe-beef-face-deadbeefbabe"));
}

TEST(ParserTests, CreateMutationParserFailureTest)
{
	const std::string response = R"(
 {
   "data": {
     "createMutation": {
       "__typename": "ErrorOperationNotAllowedOutput",
       "message": "[Error:403] User aaf9a32f-d526-4983-b94f-2d560ee64c89 does not have access to scene a95f3d6e-1742-4e64-ac41-6345bba12926"
     }
   }
 }
	)";
	auto parser = Parser::CreateMutationParser::Create();
	auto result = parser->Parse(response);
	ASSERT_NE(result, nullptr);
	ASSERT_EQ(result->GetType(), Model::NodeType::Error);
}


TEST(ParserTests, AllParsersErrorTest)
{
	const std::string response = R"({"errors":{"message": "Mocked error"}})";
	for (auto &&parser : GetParsers())
	{
		auto result = parser->Parse(response);
		ASSERT_NE(result, nullptr);
		ASSERT_EQ(result->GetType(), Model::NodeType::Error);
		const auto errorNode = dynamic_cast<Model::ErrorNode *>(result.get());
		ASSERT_NE(errorNode, nullptr);
		EXPECT_EQ(errorNode->GetMessage(), "Mocked error");
	}
}

TEST(ParserTests, AllParsersInvalidInputTest)
{
	const std::string response = R"(garbage)";
	for (auto &&parser : GetParsers())
	{
		auto result = parser->Parse(response);
		ASSERT_NE(result, nullptr);
		ASSERT_EQ(result->GetType(), Model::NodeType::Error);
		const auto errorNode = dynamic_cast<Model::ErrorNode *>(result.get());
		ASSERT_NE(errorNode, nullptr);
		EXPECT_FALSE(errorNode->GetMessage().empty());
	}
}

TEST(ParserTests, DeleteMutationParserTest)
{
	std::string response = R"(
		{"data":{"deleteMutation":{"success":true}}}
	)";
	auto parser = Parser::DeleteMutationParser::Create();
	auto result = parser->Parse(response);
	ASSERT_NE(result, nullptr);
	ASSERT_EQ(result->GetType(), Model::NodeType::Result);
	auto resultNode = dynamic_cast<Model::ResultNode *>(result.get());
	ASSERT_NE(resultNode, nullptr);
	EXPECT_EQ(resultNode->GetResult(), Model::Result::Success);
	response = R"(
		{"data":{"deleteMutation":{"success":false}}}
	)";
	result = parser->Parse(response);
	ASSERT_NE(result, nullptr);
	ASSERT_EQ(result->GetType(), Model::NodeType::Result);
	resultNode = dynamic_cast<Model::ResultNode *>(result.get());
	ASSERT_NE(resultNode, nullptr);
	EXPECT_EQ(resultNode->GetResult(), Model::Result::Fail);
}

TEST(ParserTests, DeleteMutationParserFailureTest)
{
	const std::string response = R"(
 {
   "data": {
     "deleteMutation": {
       "__typename": "ErrorOperationNotAllowedOutput",
       "message": "[Error:403] User aaf9a32f-d526-4983-b94f-2d560ee64c89 does not have access to scene a95f3d6e-1742-4e64-ac41-6345bba12926"
     }
   }
 }
	)";
	auto parser = Parser::DeleteMutationParser::Create();
	auto result = parser->Parse(response);
	ASSERT_NE(result, nullptr);
	ASSERT_EQ(result->GetType(), Model::NodeType::Error);
}

TEST(ParserTests, SceneNodeQueryTest)
{
	const std::string response = R"(
	   {"data":{"sceneNode":{"__typename":"SceneGroupNodeOutput","id":"d6b7ed7e-68d4-44e8-a630-acd9a836c6d1","originalId":"d6b7ed7e-68d4-44e8-a630-acd9a836c6d1","name":"Setup 001","defaultVersion":true,"lock":null,"annotations":{"__typename":"AnnotationsOutput","labelAnnotations":[],"limitingBoxAnnotations":[],"measurementAnnotations":[]},"childNodes":[],"createdAt":"2025-03-20T10:39:21.733Z","createdBy":{"id":"aaf9a32f-d526-4983-b94f-2d560ee64c89"},"modifiedAt":"2025-03-20T10:39:21.733Z","modifiedBy":{"id":"aaf9a32f-d526-4983-b94f-2d560ee64c89"},"parentNode":{"__typename":"SceneRootNodeOutput","id":"44b71eef-6ad8-4e74-9bd4-72d4cae632aa","originalId":"44b71eef-6ad8-4e74-9bd4-72d4cae632aa","defaultVersion":true,"lock":null,"scene":{"id":"e2afbe28-d46c-4c63-a10a-54025933f0d0"}},"scene":{"id":"e2afbe28-d46c-4c63-a10a-54025933f0d0"},"transformation":{"position":{"x":1,"y":1,"z":1},"rotation":{"x":0,"y":0,"z":0},"scale":{"x":0,"y":0,"z":0}},"visible":true}}}
	)";
	auto parser = Parser::SceneNodeDetailsQueryParser::Create();
	auto result = parser->Parse(response);
	ASSERT_NE(result, nullptr);
	EXPECT_EQ(result->GetId(), Base::Uuid("d6b7ed7e-68d4-44e8-a630-acd9a836c6d1"));
	EXPECT_EQ(result->GetOriginalId(), Base::Uuid("d6b7ed7e-68d4-44e8-a630-acd9a836c6d1"));
	EXPECT_EQ(result->IsDefault(), true);
	EXPECT_FALSE(result->GetLock().has_value());
	EXPECT_EQ(result->GetName(), "Setup 001");
	const auto modificationTime = Base::Converters::ToTimestamp("2025-03-20T10:39:21.733Z");
	EXPECT_EQ(result->GetModificationTime(), modificationTime);
	ASSERT_EQ(result->GetChildren().size(), 0);
	auto groupNode = dynamic_cast<Model::SceneNode *>(result.get());
	ASSERT_NE(groupNode, nullptr);
	EXPECT_TRUE(groupNode->IsVisible());
	EXPECT_EQ(groupNode->GetCreationTime(), modificationTime);
	EXPECT_EQ(groupNode->GetParentNodeId(), Base::Uuid("44b71eef-6ad8-4e74-9bd4-72d4cae632aa"));
	EXPECT_EQ(groupNode->GetParentSceneId(), Base::Uuid("e2afbe28-d46c-4c63-a10a-54025933f0d0"));
	EXPECT_EQ(groupNode->GetCreatorId(), Base::Uuid("aaf9a32f-d526-4983-b94f-2d560ee64c89"));
	EXPECT_EQ(groupNode->GetEditorId(), Base::Uuid("aaf9a32f-d526-4983-b94f-2d560ee64c89"));
	EXPECT_EQ(groupNode->GetTransformation().position, Helpers::Math::Vector3d{1.0});
	EXPECT_EQ(groupNode->GetTransformation().rotation, Helpers::Math::Vector3d{0.0});
	EXPECT_EQ(groupNode->GetTransformation().scale, Helpers::Math::Vector3d{0.0});
	EXPECT_FALSE(groupNode->GetLock().has_value());
}

TEST(ParserTests, SceneNodeInTransactionQueryTest)
{
	const std::string response = R"(
    {"data":{"sceneNode":{"__typename":"SceneGroupNodeOutput","id":"d6b7ed7e-68d4-44e8-a630-acd9a836c6d1","originalId":"aaf9a32f-d526-4983-b94f-2d560ee64c89","name":"Setup 001","defaultVersion":false,"lock":{"id":"541d9520-cd7b-4167-ac54-bb19e82489dc","name":"mylock","transactionLock":true,"owner":{"id":"feedbabe-cafe-beef-face-deadbeefbabe"}},"annotations":{"__typename":"AnnotationsOutput","labelAnnotations":[],"limitingBoxAnnotations":[],"measurementAnnotations":[]},"childNodes":[],"createdAt":"2025-03-20T10:39:21.733Z","createdBy":{"id":"aaf9a32f-d526-4983-b94f-2d560ee64c89"},"modifiedAt":"2025-03-20T10:39:21.733Z","modifiedBy":{"id":"aaf9a32f-d526-4983-b94f-2d560ee64c89"},"parentNode":{"__typename":"SceneRootNodeOutput","id":"44b71eef-6ad8-4e74-9bd4-72d4cae632aa","originalId":"a95f3d6e-1742-4e64-ac41-6345bba12926","defaultVersion":false,"lock":{"id":"541d9520-cd7b-4167-ac54-bb19e82489dc","name":"mylock","transactionLock":true,"owner":{"id":"feedbabe-cafe-beef-face-deadbeefbabe"}},"scene":{"id":"e2afbe28-d46c-4c63-a10a-54025933f0d0"}},"scene":{"id":"e2afbe28-d46c-4c63-a10a-54025933f0d0"},"transformation":{"position":{"x":1,"y":1,"z":1},"rotation":{"x":0,"y":0,"z":0},"scale":{"x":0,"y":0,"z":0}},"visible":true}}}
 )";
	auto parser = Parser::SceneNodeDetailsQueryParser::Create();
	auto result = parser->Parse(response);
	ASSERT_NE(result, nullptr);
	EXPECT_EQ(result->GetId(), Base::Uuid("d6b7ed7e-68d4-44e8-a630-acd9a836c6d1"));
	EXPECT_EQ(result->GetOriginalId(), Base::Uuid("aaf9a32f-d526-4983-b94f-2d560ee64c89"));
	EXPECT_EQ(result->IsDefault(), false);
	EXPECT_EQ(result->GetName(), "Setup 001");
	const auto modificationTime = Base::Converters::ToTimestamp("2025-03-20T10:39:21.733Z");
	EXPECT_EQ(result->GetModificationTime(), modificationTime);
	ASSERT_EQ(result->GetChildren().size(), 0);
	auto lock = result->GetLock();
	ASSERT_TRUE(lock.has_value());
	EXPECT_EQ(lock->id, Base::Uuid("541d9520-cd7b-4167-ac54-bb19e82489dc"));
	EXPECT_EQ(lock->name, "mylock");
	EXPECT_EQ(lock->transactionLock, true);
	EXPECT_EQ(lock->owner, Base::Uuid("feedbabe-cafe-beef-face-deadbeefbabe"));
	auto groupNode = dynamic_cast<Model::SceneNode *>(result.get());
	ASSERT_NE(groupNode, nullptr);
	EXPECT_TRUE(groupNode->IsVisible());
	EXPECT_EQ(groupNode->GetCreationTime(), modificationTime);
	EXPECT_EQ(groupNode->GetParentNodeId(), Base::Uuid("44b71eef-6ad8-4e74-9bd4-72d4cae632aa"));
	EXPECT_EQ(groupNode->GetParentSceneId(), Base::Uuid("e2afbe28-d46c-4c63-a10a-54025933f0d0"));
	EXPECT_EQ(groupNode->GetCreatorId(), Base::Uuid("aaf9a32f-d526-4983-b94f-2d560ee64c89"));
	EXPECT_EQ(groupNode->GetEditorId(), Base::Uuid("aaf9a32f-d526-4983-b94f-2d560ee64c89"));
	EXPECT_EQ(groupNode->GetTransformation().position, Helpers::Math::Vector3d{1.0});
	EXPECT_EQ(groupNode->GetTransformation().rotation, Helpers::Math::Vector3d{0.0});
	EXPECT_EQ(groupNode->GetTransformation().scale, Helpers::Math::Vector3d{0.0});
	lock = groupNode->GetLock();
	ASSERT_TRUE(lock.has_value());
	EXPECT_EQ(lock->id, Base::Uuid("541d9520-cd7b-4167-ac54-bb19e82489dc"));
	EXPECT_EQ(lock->name, "mylock");
	EXPECT_EQ(lock->transactionLock, true);
	EXPECT_EQ(lock->owner, Base::Uuid("feedbabe-cafe-beef-face-deadbeefbabe"));
}

TEST(ParserTests, SceneNodeQueryFailureTest)
{
	const std::string response = R"(
 {
   "data": {
     "sceneNode": {
       "__typename": "ErrorOperationNotAllowedOutput",
       "message": "[Error:403] User aaf9a32f-d526-4983-b94f-2d560ee64c89 does not have access to scene d6b7ed7e-68d4-44e8-a630-acd9a836c6d1"
     }
   }
 }
	)";
	auto parser = Parser::SceneNodeDetailsQueryParser::Create();
	auto result = parser->Parse(response);
	ASSERT_NE(result, nullptr);
	ASSERT_EQ(result->GetType(), Model::NodeType::Error);
}

TEST(ParserTests, SceneQueryTests)
{
	const std::string response = R"(
	{"data":{"scene":{"id":"6b96b13a-a729-4098-87b6-2e7b893342a9","name":"Job001","createdAt":"2025-03-20T10:44:10.535Z","createdBy":{"id":"aaf9a32f-d526-4983-b94f-2d560ee64c89"},"modifiedAt":"2025-03-20T10:44:10.535Z","modifiedBy":{"id":"aaf9a32f-d526-4983-b94f-2d560ee64c89"},"thumbnail":null,"type":"GENERIC","project":{"id":"01fc1a74-e455-453e-aa52-f360bb151555","name":"Orion-Test","rootFolder":{"id":"f08614ed-430a-4b10-a910-b182706979d5"}},"rootNode":{"annotations":{"__typename":"AnnotationsOutput","labelAnnotations":[],"limitingBoxAnnotations":[],"measurementAnnotations":[]},"id":"a2194049-260c-4965-a8f4-1c38e8f5f335","originalId":"a2194049-260c-4965-a8f4-1c38e8f5f335","lock":null,"childNodes":[{"__typename":"SceneGroupNodeOutput","id":"157fb97a-78cd-4883-92a9-f8fa71a59994","originalId":"157fb97a-78cd-4883-92a9-f8fa71a59994","defaultVersion":true,"lock":null,"childNodes":[]}],"version":1,"defaultVersion":true}}}}
	)";
	auto parser = Parser::SceneDetailsQueryParser::Create();
	auto result = parser->Parse(response);
	ASSERT_NE(result, nullptr);
	EXPECT_EQ(result->GetId(), Base::Uuid("6b96b13a-a729-4098-87b6-2e7b893342a9"));
	EXPECT_EQ(result->GetName(), "Job001");
	const auto modificationTime = Base::Converters::ToTimestamp("2025-03-20T10:44:10.535Z");
	EXPECT_EQ(result->GetModificationTime(), modificationTime);
	const auto &children = result->GetChildren();
	ASSERT_EQ(children.size(), 2);
	auto rootNode = dynamic_cast<Model::SceneRootNode *>(FindNodeByType(children, Model::NodeType::SceneRootNode));
	ASSERT_NE(rootNode, nullptr);
	EXPECT_EQ(rootNode->GetVersion(), 1);
	EXPECT_EQ(rootNode->GetDefaultVersion(), true);
	EXPECT_FALSE(rootNode->GetLock().has_value());
	EXPECT_EQ(rootNode->GetSceneId(), Base::Uuid("6b96b13a-a729-4098-87b6-2e7b893342a9"));
	EXPECT_EQ(rootNode->GetId(), Base::Uuid("a2194049-260c-4965-a8f4-1c38e8f5f335"));
	EXPECT_EQ(rootNode->GetOriginalId(), Base::Uuid("a2194049-260c-4965-a8f4-1c38e8f5f335"));
	EXPECT_EQ(rootNode->IsDefault(), true);
	EXPECT_EQ(rootNode->GetModificationTime(), modificationTime);
	ASSERT_EQ(rootNode->GetChildren().size(), 1);
	EXPECT_EQ(rootNode->GetChildren().at(0)->GetId(), Base::Uuid("157fb97a-78cd-4883-92a9-f8fa71a59994"));
	EXPECT_EQ(rootNode->GetChildren().at(0)->GetOriginalId(), Base::Uuid("157fb97a-78cd-4883-92a9-f8fa71a59994"));
	EXPECT_EQ(rootNode->GetChildren().at(0)->IsDefault(), true);
	EXPECT_FALSE(rootNode->GetChildren().at(0)->GetLock().has_value());
	auto projectNode = FindNodeByType(children, Model::NodeType::Project);
	ASSERT_NE(projectNode, nullptr);
	EXPECT_EQ(projectNode->GetId(), Base::Uuid("01fc1a74-e455-453e-aa52-f360bb151555"));
	EXPECT_EQ(projectNode->GetName(), "Orion-Test");
	auto projectRootNode = FindNodeByType(projectNode->GetChildren(), Model::NodeType::Folder);
	ASSERT_NE(projectRootNode, nullptr);
	EXPECT_EQ(projectRootNode->GetId(), Base::Uuid("f08614ed-430a-4b10-a910-b182706979d5"));
}

TEST(ParserTests, SceneInTransactionQueryTests)
{
	const std::string response = R"(
	{"data":{"scene":{"id":"6b96b13a-a729-4098-87b6-2e7b893342a9","name":"Job001","createdAt":"2025-03-20T10:44:10.535Z","createdBy":{"id":"aaf9a32f-d526-4983-b94f-2d560ee64c89"},"modifiedAt":"2025-03-20T10:44:10.535Z","modifiedBy":{"id":"aaf9a32f-d526-4983-b94f-2d560ee64c89"},"thumbnail":null,"type":"GENERIC","project":{"id":"01fc1a74-e455-453e-aa52-f360bb151555","name":"Orion-Test","rootFolder":{"id":"f08614ed-430a-4b10-a910-b182706979d5"}},"rootNode":{"annotations":{"__typename":"AnnotationsOutput","labelAnnotations":[],"limitingBoxAnnotations":[],"measurementAnnotations":[]},"id":"a2194049-260c-4965-a8f4-1c38e8f5f335","originalId":"d6b7ed7e-68d4-44e8-a630-acd9a836c6d1","childNodes":[{"__typename":"SceneGroupNodeOutput","id":"157fb97a-78cd-4883-92a9-f8fa71a59994","childNodes":[]}],"version":2,"defaultVersion":false,"lock":{"id":"541d9520-cd7b-4167-ac54-bb19e82489dc","name":"mylock","transactionLock":true,"owner":{"id":"feedbabe-cafe-beef-face-deadbeefbabe"}}}}}}
	)";
	auto parser = Parser::SceneDetailsQueryParser::Create();
	auto result = parser->Parse(response);
	ASSERT_NE(result, nullptr);
	EXPECT_EQ(result->GetId(), Base::Uuid("6b96b13a-a729-4098-87b6-2e7b893342a9"));
	EXPECT_EQ(result->GetName(), "Job001");
	const auto modificationTime = Base::Converters::ToTimestamp("2025-03-20T10:44:10.535Z");
	EXPECT_EQ(result->GetModificationTime(), modificationTime);
	const auto &children = result->GetChildren();
	ASSERT_EQ(children.size(), 2);
	auto rootNode = dynamic_cast<Model::SceneRootNode *>(FindNodeByType(children, Model::NodeType::SceneRootNode));
	ASSERT_NE(rootNode, nullptr);
	EXPECT_EQ(rootNode->GetVersion(), 2);
	EXPECT_EQ(rootNode->GetDefaultVersion(), false);
	EXPECT_EQ(rootNode->GetSceneId(), Base::Uuid("6b96b13a-a729-4098-87b6-2e7b893342a9"));
	EXPECT_EQ(rootNode->GetId(), Base::Uuid("a2194049-260c-4965-a8f4-1c38e8f5f335"));
	EXPECT_EQ(rootNode->GetOriginalId(), Base::Uuid("d6b7ed7e-68d4-44e8-a630-acd9a836c6d1"));
	EXPECT_EQ(rootNode->IsDefault(), false);
	EXPECT_EQ(rootNode->GetModificationTime(), modificationTime);
	ASSERT_EQ(rootNode->GetChildren().size(), 1);
	EXPECT_EQ(rootNode->GetChildren().at(0)->GetId(), Base::Uuid("157fb97a-78cd-4883-92a9-f8fa71a59994"));
	auto projectNode = FindNodeByType(children, Model::NodeType::Project);
	ASSERT_NE(projectNode, nullptr);
	EXPECT_EQ(projectNode->GetId(), Base::Uuid("01fc1a74-e455-453e-aa52-f360bb151555"));
	EXPECT_EQ(projectNode->GetName(), "Orion-Test");
	auto projectRootNode = FindNodeByType(projectNode->GetChildren(), Model::NodeType::Folder);
	ASSERT_NE(projectRootNode, nullptr);
	EXPECT_EQ(projectRootNode->GetId(), Base::Uuid("f08614ed-430a-4b10-a910-b182706979d5"));
}

TEST(ParserTests, SceneQueryFailureTest)
{
	const std::string response = R"(
 {
   "data": {
     "sceneNode": {
       "__typename": "ErrorOperationNotAllowedOutput",
       "message": "[Error:403] User aaf9a32f-d526-4983-b94f-2d560ee64c89 does not have access to scene 157fb97a-78cd-4883-92a9-f8fa71a59994"
     }
   }
 }
	)";
	auto parser = Parser::SceneDetailsQueryParser::Create();
	auto result = parser->Parse(response);
	ASSERT_NE(result, nullptr);
	ASSERT_EQ(result->GetType(), Model::NodeType::Error);
}

TEST(ParserTests, ModificationQueryTest)
{
	const std::string response = R"(
		{"data":{"scene":{"__typename":"SceneOutput","id":"33a48734-9584-435b-9932-f4ee0490a67f","modifiedAt":"2025-05-12T11:55:54.846Z","rootNode":{"id":"76659c3b-8b2f-4e81-993e-78012343a7d3","originalId":"76659c3b-8b2f-4e81-993e-78012343a7d3","defaultVersion":true,"lock":null,"annotations":{},"childNodes":[{"id":"78f1c7e7-a3b5-42bc-97f3-c490f32b4878","originalId":"78f1c7e7-a3b5-42bc-97f3-c490f32b4878","defaultVersion":true,"lock":null,"modifiedAt":"2025-05-12T11:46:03.809Z","annotations":{},"childNodes":[{"id":"ee8464a4-6940-4894-bca1-0860890750a1","originalId":"ee8464a4-6940-4894-bca1-0860890750a1","defaultVersion":true,"lock":null,"modifiedAt":"2025-05-12T11:47:25.226Z","annotations":{}}]}]}}}}
	)";
	auto parser = Parser::ModificationQueryParser::Create();
	auto scene = parser->Parse(response);
	ASSERT_NE(scene, nullptr);
	ASSERT_EQ(scene->GetType(), Model::NodeType::Scene);
	
	const auto &children = scene->GetChildren();
	ASSERT_EQ(children.size(), 1);
	const auto &rootNode = children.front();
	ASSERT_NE(rootNode, nullptr);
	ASSERT_EQ(rootNode->GetType(), Model::NodeType::SceneRootNode);

	EXPECT_EQ(rootNode->GetId(), Base::Uuid("76659c3b-8b2f-4e81-993e-78012343a7d3"));
	EXPECT_EQ(rootNode->GetOriginalId(), Base::Uuid("76659c3b-8b2f-4e81-993e-78012343a7d3"));
	EXPECT_EQ(rootNode->IsDefault(), true);
	EXPECT_FALSE(rootNode->GetLock().has_value());
	EXPECT_EQ(rootNode->GetModificationTime(), Base::Converters::ToTimestamp("2025-05-12T11:55:54.846Z"));
	ASSERT_EQ(rootNode->GetChildren().size(), 1);
	const auto &groupNode = rootNode->GetChildren()[0];
	EXPECT_EQ(groupNode->GetId(), Base::Uuid("78f1c7e7-a3b5-42bc-97f3-c490f32b4878"));
	EXPECT_EQ(groupNode->GetOriginalId(), Base::Uuid("78f1c7e7-a3b5-42bc-97f3-c490f32b4878"));
	EXPECT_EQ(groupNode->IsDefault(), true);
	EXPECT_FALSE(groupNode->GetLock().has_value());
	EXPECT_EQ(groupNode->GetModificationTime(), Base::Converters::ToTimestamp("2025-05-12T11:46:03.809Z"));
	ASSERT_EQ(groupNode->GetChildren().size(), 1);
	const auto &leafNode = groupNode->GetChildren()[0];
	EXPECT_EQ(leafNode->GetId(), Base::Uuid("ee8464a4-6940-4894-bca1-0860890750a1"));
	EXPECT_EQ(leafNode->GetOriginalId(), Base::Uuid("ee8464a4-6940-4894-bca1-0860890750a1"));
	EXPECT_EQ(leafNode->IsDefault(), true);
	EXPECT_FALSE(leafNode->GetLock().has_value());
	EXPECT_EQ(leafNode->GetModificationTime(), Base::Converters::ToTimestamp("2025-05-12T11:47:25.226Z"));
}

TEST(ParserTests, ModificationQueryWithAnnotationsTest)
{
	const std::string response = R"(
		{"data":{"scene":{"__typename":"SceneOutput","id":"33a48734-9584-435b-9932-f4ee0490a67f","modifiedAt":"2025-05-12T11:55:54.846Z","rootNode":{"id":"76659c3b-8b2f-4e81-993e-78012343a7d3","originalId":"76659c3b-8b2f-4e81-993e-78012343a7d3","defaultVersion":true,"lock":null,"annotations":{"labelAnnotations":[{"id":"aaa11111-1111-1111-1111-111111111111","modifiedAt":"2025-05-12T12:00:00.000Z"}],"limitingBoxAnnotations":[{"id":"bbb22222-2222-2222-2222-222222222222","modifiedAt":"2025-05-12T12:01:00.000Z"}],"measurementAnnotations":[{"id":"ccc33333-3333-3333-3333-333333333333","modifiedAt":"2025-05-12T12:02:00.000Z"}]},"childNodes":[{"id":"78f1c7e7-a3b5-42bc-97f3-c490f32b4878","originalId":"78f1c7e7-a3b5-42bc-97f3-c490f32b4878","defaultVersion":true,"lock":null,"modifiedAt":"2025-05-12T11:46:03.809Z","annotations":{"labelAnnotations":[{"id":"ddd44444-4444-4444-4444-444444444444","modifiedAt":"2025-05-12T12:03:00.000Z"}],"limitingBoxAnnotations":[],"measurementAnnotations":[{"id":"eee55555-5555-5555-5555-555555555555","modifiedAt":"2025-05-12T12:04:00.000Z"}]},"childNodes":[{"id":"ee8464a4-6940-4894-bca1-0860890750a1","originalId":"ee8464a4-6940-4894-bca1-0860890750a1","defaultVersion":true,"lock":null,"modifiedAt":"2025-05-12T11:47:25.226Z","annotations":{"labelAnnotations":[],"limitingBoxAnnotations":[{"id":"fff66666-6666-6666-6666-666666666666","modifiedAt":"2025-05-12T12:05:00.000Z"}],"measurementAnnotations":[]}}]}]}}}}
	)";
	
	auto parser = Parser::ModificationQueryParser::Create();
	auto scene = parser->Parse(response);
	ASSERT_NE(scene, nullptr);
	ASSERT_EQ(scene->GetType(), Model::NodeType::Scene);
	
	const auto &children = scene->GetChildren();
	ASSERT_EQ(children.size(), 1);
	const auto &rootNode = children.front();
	ASSERT_NE(rootNode, nullptr);
	ASSERT_EQ(rootNode->GetType(), Model::NodeType::SceneRootNode);
	EXPECT_EQ(rootNode->GetId(), Base::Uuid("76659c3b-8b2f-4e81-993e-78012343a7d3"));
	EXPECT_EQ(rootNode->GetOriginalId(), Base::Uuid("76659c3b-8b2f-4e81-993e-78012343a7d3"));
	EXPECT_EQ(rootNode->IsDefault(), true);
	EXPECT_FALSE(rootNode->GetLock().has_value());

	// Verify rootNode annotations: 1 label + 1 limitingBox + 1 measurement + 1 childNode = 4 children
	const auto &rootChildren = rootNode->GetChildren();
	ASSERT_EQ(rootChildren.size(), 4);
	auto rootLabel = FindNodeByType(rootChildren, Model::NodeType::LabelAnnotation);
	ASSERT_NE(rootLabel, nullptr);
	EXPECT_EQ(rootLabel->GetId(), Base::Uuid("aaa11111-1111-1111-1111-111111111111"));
	EXPECT_EQ(rootLabel->GetModificationTime(), Base::Converters::ToTimestamp("2025-05-12T12:00:00.000Z"));
	auto rootLimitingBox = FindNodeByType(rootChildren, Model::NodeType::LimitingBoxAnnotation);
	ASSERT_NE(rootLimitingBox, nullptr);
	EXPECT_EQ(rootLimitingBox->GetId(), Base::Uuid("bbb22222-2222-2222-2222-222222222222"));
	EXPECT_EQ(rootLimitingBox->GetModificationTime(), Base::Converters::ToTimestamp("2025-05-12T12:01:00.000Z"));
	auto rootMeasurement = FindNodeByType(rootChildren, Model::NodeType::MeasurementAnnotation);
	ASSERT_NE(rootMeasurement, nullptr);
	EXPECT_EQ(rootMeasurement->GetId(), Base::Uuid("ccc33333-3333-3333-3333-333333333333"));
	EXPECT_EQ(rootMeasurement->GetModificationTime(), Base::Converters::ToTimestamp("2025-05-12T12:02:00.000Z"));

	// Verify groupNode (childNode of rootNode)
	auto groupNode = FindNodeById(rootChildren, Base::Uuid("78f1c7e7-a3b5-42bc-97f3-c490f32b4878"));
	ASSERT_NE(groupNode, nullptr);
	EXPECT_EQ(groupNode->GetType(), Model::NodeType::SceneGroupNode);
	EXPECT_EQ(groupNode->GetOriginalId(), Base::Uuid("78f1c7e7-a3b5-42bc-97f3-c490f32b4878"));
	EXPECT_EQ(groupNode->IsDefault(), true);
	EXPECT_FALSE(groupNode->GetLock().has_value());
	EXPECT_EQ(groupNode->GetModificationTime(), Base::Converters::ToTimestamp("2025-05-12T11:46:03.809Z"));

	// Verify groupNode annotations: 1 label + 1 measurement + 1 childNode = 3 children
	const auto &groupChildren = groupNode->GetChildren();
	ASSERT_EQ(groupChildren.size(), 3);
	auto groupLabel = FindNodeByType(groupChildren, Model::NodeType::LabelAnnotation);
	ASSERT_NE(groupLabel, nullptr);
	EXPECT_EQ(groupLabel->GetId(), Base::Uuid("ddd44444-4444-4444-4444-444444444444"));
	EXPECT_EQ(groupLabel->GetModificationTime(), Base::Converters::ToTimestamp("2025-05-12T12:03:00.000Z"));
	auto groupMeasurement = FindNodeByType(groupChildren, Model::NodeType::MeasurementAnnotation);
	ASSERT_NE(groupMeasurement, nullptr);
	EXPECT_EQ(groupMeasurement->GetId(), Base::Uuid("eee55555-5555-5555-5555-555555555555"));
	EXPECT_EQ(groupMeasurement->GetModificationTime(), Base::Converters::ToTimestamp("2025-05-12T12:04:00.000Z"));

	// Verify leafNode (childNode of groupNode)
	auto leafNode = FindNodeById(groupChildren, Base::Uuid("ee8464a4-6940-4894-bca1-0860890750a1"));
	ASSERT_NE(leafNode, nullptr);
	EXPECT_EQ(leafNode->GetType(), Model::NodeType::SceneLeafNode);
	EXPECT_EQ(leafNode->GetOriginalId(), Base::Uuid("ee8464a4-6940-4894-bca1-0860890750a1"));
	EXPECT_EQ(leafNode->IsDefault(), true);
	EXPECT_FALSE(leafNode->GetLock().has_value());
	EXPECT_EQ(leafNode->GetModificationTime(), Base::Converters::ToTimestamp("2025-05-12T11:47:25.226Z"));

	// Verify leafNode annotations: 1 limitingBox = 1 child
	const auto &leafChildren = leafNode->GetChildren();
	ASSERT_EQ(leafChildren.size(), 1);
	auto leafLimitingBox = FindNodeByType(leafChildren, Model::NodeType::LimitingBoxAnnotation);
	ASSERT_NE(leafLimitingBox, nullptr);
	EXPECT_EQ(leafLimitingBox->GetId(), Base::Uuid("fff66666-6666-6666-6666-666666666666"));
	EXPECT_EQ(leafLimitingBox->GetModificationTime(), Base::Converters::ToTimestamp("2025-05-12T12:05:00.000Z"));
}

TEST(ParserTests, ModificationInTransactionQueryTest)
{
	const std::string response = R"(
	{"data":{"scene":{"__typename":"SceneOutput","id":"33a48734-9584-435b-9932-f4ee0490a67f","modifiedAt":"2025-05-12T11:55:54.846Z","rootNode":{"id":"f69d473d-5d53-48fe-8a38-294e52aaf44d","originalId":"76659c3b-8b2f-4e81-993e-78012343a7d3","defaultVersion":false,"lock":{"id":"541d9520-cd7b-4167-ac54-bb19e82489dc","name":"mylock","transactionLock":true,"owner":{"id":"feedbabe-cafe-beef-face-deadbeefbabe"}},"annotations":{},"childNodes":[{"id":"17545c1e-74ba-4232-9804-0c28bf4c7436","originalId":"78f1c7e7-a3b5-42bc-97f3-c490f32b4878","defaultVersion":false,"lock":{"id":"541d9520-cd7b-4167-ac54-bb19e82489dc","name":"mylock","transactionLock":true,"owner":{"id":"feedbabe-cafe-beef-face-deadbeefbabe"}},"modifiedAt":"2025-05-12T11:46:03.809Z","annotations":{},"childNodes":[{"id":"14c9c340-87cc-49c5-8a68-7e89ffcc47f2","originalId":"ee8464a4-6940-4894-bca1-0860890750a1","defaultVersion":false,"lock":{"id":"541d9520-cd7b-4167-ac54-bb19e82489dc","name":"mylock","transactionLock":true,"owner":{"id":"feedbabe-cafe-beef-face-deadbeefbabe"}},"modifiedAt":"2025-05-12T11:47:25.226Z","annotations":{}}]}]}}}}
	)";
	
	auto parser = Parser::ModificationQueryParser::Create();
	auto scene = parser->Parse(response);
	ASSERT_NE(scene, nullptr);
	ASSERT_EQ(scene->GetType(), Model::NodeType::Scene);
	
	const auto &children = scene->GetChildren();
	ASSERT_EQ(children.size(), 1);
	const auto &rootNode = children.front();
	ASSERT_NE(rootNode, nullptr);
	ASSERT_EQ(rootNode->GetType(), Model::NodeType::SceneRootNode);
	EXPECT_EQ(rootNode->GetId(), Base::Uuid("f69d473d-5d53-48fe-8a38-294e52aaf44d"));
	EXPECT_EQ(rootNode->GetOriginalId(), Base::Uuid("76659c3b-8b2f-4e81-993e-78012343a7d3"));
	EXPECT_EQ(rootNode->IsDefault(), false);
	auto lock = rootNode->GetLock();
	ASSERT_TRUE(lock.has_value());
	EXPECT_EQ(lock->id, Base::Uuid("541d9520-cd7b-4167-ac54-bb19e82489dc"));
	EXPECT_EQ(lock->name, "mylock");
	EXPECT_EQ(lock->transactionLock, true);
	EXPECT_EQ(lock->owner, Base::Uuid("feedbabe-cafe-beef-face-deadbeefbabe"));
	EXPECT_EQ(rootNode->GetModificationTime(), Base::Converters::ToTimestamp("2025-05-12T11:55:54.846Z"));
	ASSERT_EQ(rootNode->GetChildren().size(), 1);
	const auto &groupNode = rootNode->GetChildren()[0];
	EXPECT_EQ(groupNode->GetId(), Base::Uuid("17545c1e-74ba-4232-9804-0c28bf4c7436"));
	EXPECT_EQ(groupNode->GetOriginalId(), Base::Uuid("78f1c7e7-a3b5-42bc-97f3-c490f32b4878"));
	EXPECT_EQ(groupNode->IsDefault(), false);
	lock = groupNode->GetLock();
	ASSERT_TRUE(lock.has_value());
	EXPECT_EQ(lock->id, Base::Uuid("541d9520-cd7b-4167-ac54-bb19e82489dc"));
	EXPECT_EQ(lock->name, "mylock");
	EXPECT_EQ(lock->transactionLock, true);
	EXPECT_EQ(lock->owner, Base::Uuid("feedbabe-cafe-beef-face-deadbeefbabe"));
	EXPECT_EQ(groupNode->GetModificationTime(), Base::Converters::ToTimestamp("2025-05-12T11:46:03.809Z"));
	ASSERT_EQ(groupNode->GetChildren().size(), 1);
	const auto &leafNode = groupNode->GetChildren()[0];
	EXPECT_EQ(leafNode->GetId(), Base::Uuid("14c9c340-87cc-49c5-8a68-7e89ffcc47f2"));
	EXPECT_EQ(leafNode->GetOriginalId(), Base::Uuid("ee8464a4-6940-4894-bca1-0860890750a1"));
	EXPECT_EQ(leafNode->IsDefault(), false);
	lock = leafNode->GetLock();
	ASSERT_TRUE(lock.has_value());
	EXPECT_EQ(lock->id, Base::Uuid("541d9520-cd7b-4167-ac54-bb19e82489dc"));
	EXPECT_EQ(lock->name, "mylock");
	EXPECT_EQ(lock->transactionLock, true);
	EXPECT_EQ(lock->owner, Base::Uuid("feedbabe-cafe-beef-face-deadbeefbabe"));
	EXPECT_EQ(leafNode->GetModificationTime(), Base::Converters::ToTimestamp("2025-05-12T11:47:25.226Z"));
}


TEST(ParserTests, ModificationQueryFailureTest)
{
	const std::string response = R"(
	{
		"data": {
			"scene": {
				"__typename": "ErrorOperationNotAllowedOutput",
				"message": "[Error:403] User aaf9a32f-d526-4983-b94f-2d560ee64c89 does not have access to scene 9e9d6451-439d-482a-8aaa-7aca40563594"
			}
		}
	})";
	
	auto parser = Parser::ModificationQueryParser::Create();
	auto scene = parser->Parse(response);
	ASSERT_NE(scene, nullptr);
	ASSERT_EQ(scene->GetType(), Model::NodeType::Error);
}

TEST(ParserTests, CustomMetaDataCreationTest)
{
	const std::string response = R"(
 {
   "data": {
     "createCustomDocument": {
       "id": "24c9079d-e922-4a39-950d-133a918a6629",
       "createdAt": "2025-05-26T08:09:50.208Z",
       "parentId": "f8be4614-bb34-4ab4-b978-ec77a8f79cea",
       "parentType": "SCENE",
       "version": 1,
       "document": {
	 "result": true
       }
     }
   }
 }
	)";
	auto parser = Parser::CreateCustomMetadataParser::Create();
	auto result = parser->Parse(response);
	ASSERT_NE(result, nullptr);
	EXPECT_EQ(result->GetId(), Base::Uuid("24c9079d-e922-4a39-950d-133a918a6629"));
}

TEST(ParserTests, CustomMetaDataCreationFailureTest)
{
	const std::string response = R"(
 {
   "data": {
     "createCustomDocument": {
       "__typename": "ErrorOperationNotAllowedOutput",
       "message": "[Error:403] User aaf9a32f-d526-4983-b94f-2d560ee64c89 does not have access to scene e8be4614-bb34-4ab4-b978-ec77a8f79cea"
     }
   }
 }
	)";
	auto parser = Parser::CreateCustomMetadataParser::Create();
	auto result = parser->Parse(response);
	ASSERT_NE(result, nullptr);
	ASSERT_EQ(result->GetType(), Model::NodeType::Error);
}

TEST(ParserTests, CustomMetaDataUpdateTest)
{
	const std::string response = R"(
 {
   "data": {
     "updateCustomDocument": {
       "id": "24c9079d-e922-4a39-950d-133a918a6629",
       "createdAt": "2025-05-26T08:09:50.208Z",
       "parentId": "f8be4614-bb34-4ab4-b978-ec77a8f79cea",
       "parentType": "SCENE",
       "version": 2,
       "document": {
	 "result": false
       }
     }
   }
 }
	)";
	auto parser = Parser::UpdateCustomMetadataParser::Create();
	auto result = parser->Parse(response);
	ASSERT_NE(result, nullptr);
	EXPECT_EQ(result->GetId(), Base::Uuid("24c9079d-e922-4a39-950d-133a918a6629"));
}

TEST(ParserTests, CustomMetaDataUpdateFailureTest)
{
	const std::string response = R"(
 {
   "data": {
     "updateCustomDocument": {
       "__typename": "ErrorConcurrentModificationOutput",
       "message": "The version of the document does not match the version of the query!"
     }
   }
 }
	)";
	auto parser = Parser::UpdateCustomMetadataParser::Create();
	auto result = parser->Parse(response);
	ASSERT_NE(result, nullptr);
	ASSERT_EQ(result->GetType(), Model::NodeType::Error);
}

TEST(ParserTests, CustomMetaDataDeleteTest)
{
	const std::string response = R"(
 {
   "data": {
     "deleteWithIdResult": {
       "id": "24c9079d-e922-4a39-950d-133a918a6629"
     }
   }
 }
	)";
	auto parser = Parser::DeleteWithIdAsResultParser::Create();
	auto result = parser->Parse(response);
	ASSERT_NE(result, nullptr);
	ASSERT_EQ(result->GetType(), Model::NodeType::Result);
	const auto &resultNode = static_cast<Model::ResultNode &>(*result.get());
	EXPECT_EQ(resultNode.GetResult(), Model::Result::Success);
}

TEST(ParserTests, CustomMetaDataDeleteFailureTest)
{
	const std::string response = R"(
 {
   "data": {
     "deleteWithIdResult": {
       "__typename": "ErrorResourceNotFoundOutput",
       "message": "[Error:404] Parent for custom document 24c9079d-e922-4a39-950d-133a918a6629 was not found"
     }
   }
 }
	)";
	auto parser = Parser::DeleteWithIdAsResultParser::Create();
	auto result = parser->Parse(response);
	ASSERT_NE(result, nullptr);
	ASSERT_EQ(result->GetType(), Model::NodeType::Error);
}

TEST(ParserTests, GetProjectScenesParserTest)
{
	const std::string response = R"(
	{
		"data": {
			"project": {
				"name": "SomeName",
				"id": "00000000-1dff-4f73-8806-c81c19973ac9"
			},
			"scenes": {
				"__typename": "ScenesOutput",
				"contents": [
					{
						"id": "fdab87e2-1dff-4f73-8806-c81c19973ac9",
						"modifiedAt": "2025-09-09T09:49:50.942Z",
						"type": "SWARM_SCANNING",
						"name": "CloudJob",
						"rootNode": {
							"childNodes": [],
							"id": "d69f6758-f7fe-4a9e-bfb5-01942012437f"
						}
					}
				]
			}
		}
	}
	)";
	auto parser = Parser::GetProjectScenesParser::Create();
	auto result = parser->Parse(response);
	ASSERT_NE(result, nullptr);
	const auto &children = result->GetChildren();
	ASSERT_EQ(children.size(), 1);
	const auto child = dynamic_cast<Model::ProjectSceneNode*>(children[0].get());
	EXPECT_EQ(child->GetId(), Base::Uuid("fdab87e2-1dff-4f73-8806-c81c19973ac9"));
	EXPECT_EQ(child->GetName(), "CloudJob");
	ASSERT_EQ(child->GetProjectSceneType(), Model::ProjectSceneType::SwarmScanning);

	ASSERT_EQ(result->GetId(), Base::Uuid("00000000-1dff-4f73-8806-c81c19973ac9"));
	ASSERT_EQ(result->GetName(), "SomeName");
}

TEST(ParserTests, GetProjectScenesParserNoScenesDataTest)
{
	const std::string response = R"({"data":{
	"project": {"name": "SomeName", "id": "00000000-1dff-4f73-8806-c81c19973ac9" },
	"scenes":{"__typename":"ScenesOutput","contents":[]}}})";
	auto parser = Parser::GetProjectScenesParser::Create();
	auto result = parser->Parse(response);
	ASSERT_NE(result, nullptr);
	EXPECT_EQ(result->GetType(), Model::NodeType::Project);
	const auto &children = result->GetChildren();
	ASSERT_EQ(children.size(), 0);
}

TEST(ParserTests, GetProjectScenesParserIncompleteProjectInfo)
{
	const std::string response = R"({"data":{
	"project": { },
	"scenes":{"__typename":"ScenesOutput","contents":[]}}})";
	auto parser = Parser::GetProjectScenesParser::Create();
	auto result = parser->Parse(response);
	ASSERT_NE(result, nullptr);
	ASSERT_EQ(result->GetType(), Model::NodeType::Error);
}

TEST(ParserTests, GetProjectScenesParserNoScenesDataNoEmptyArrayTest)
{
	const std::string response = R"({"data":{
	"project": {"name": "SomeName", "id": "00000000-1dff-4f73-8806-c81c19973ac9" },
	"scenes":{"__typename":"ScenesOutput","contents":[{}]}}})";
	auto parser = Parser::GetProjectScenesParser::Create();
	auto result = parser->Parse(response);
	ASSERT_NE(result, nullptr);
	EXPECT_EQ(result->GetType(), Model::NodeType::Project);
	const auto &children = result->GetChildren();
	ASSERT_EQ(children.size(), 0);
	ASSERT_EQ(result->GetId(), Base::Uuid("00000000-1dff-4f73-8806-c81c19973ac9"));
	ASSERT_EQ(result->GetName(), "SomeName");
}


TEST(ParserTests, GetProjectScenesParserFailureTest)
{
	const std::string response = R"(
 {
   "data": {
     "project": {
       "__typename": "ErrorOperationNotAllowedOutput",
       "message": "[Error:403] User aaf9a32f-d526-4983-b94f-2d560ee64c89 does not have access to scene 9e9d6451-439d-482a-8aaa-7aca40563594"
     }
   }
 }
	)";
	auto parser = Parser::GetProjectScenesParser::Create();
	auto result = parser->Parse(response);
	ASSERT_NE(result, nullptr);
	ASSERT_EQ(result->GetType(), Model::NodeType::Error);
}

TEST(ParserTests, GetProjectScenesComplexText)
{
	const auto response = Hexagon::Orion::Test::Helpers::ReadTextFile("data/GetProjectScenesComplexTest.json");

	auto parser = Parser::GetProjectScenesParser::Create();
	auto result = parser->Parse(response);
	ASSERT_NE(result, nullptr);
	EXPECT_EQ(result->GetType(), Model::NodeType::Project);
	const auto &children = result->GetChildren();
	ASSERT_EQ(children.size(), 32);
}

TEST(ParserTests, SceneLocksTests)
{
	const std::string response = R"(
{
  "data": {
    "sceneLocks": {
      "__typename": "SceneLocksOutput",
      "sceneLocks": [
	{
	  "id": "fcfd246b-f3fb-437b-8a8a-368b6be37baa",
	  "name": "moja_transakcja",
	  "transactionLock": true,
	  "owner": {
	    "id": "aaf9a32f-d526-4983-b94f-2d560ee64c89"
	  },
	  "operationScopes": [
	    "ALL"
	  ],
	  "modifiedAt": "2025-12-03T04:48:09.283Z",
	  "ownerRestriction": "DEFAULT_VERSIONS",
	  "sceneNodes": [
	    {
	      "__typename": "SceneLeafNodeOutput",
	      "id": "eeb46508-2b36-4a52-bcd6-83eb5eef4feb",
	      "name": "",
	      "originalId": "eeb46508-2b36-4a52-bcd6-83eb5eef4feb",
	      "cascadeModifiedAt": "2025-12-03T04:48:09.207Z",
	      "modifiedAt": "2025-11-14T12:47:28.091Z",
	      "defaultVersion": true,
	      "customDocuments": {
		"contents": [
		  {
		    "id": "05c03a95-6177-4876-be4a-2724426b8098",
		    "version": 4
		  }
		] 
	      }
	    },
	    {
	      "__typename": "SceneGroupNodeOutput",
	      "id": "02a139fd-d2a2-4561-9faf-3b0c8d49da0e",
	      "name": "Setup 001",
	      "originalId": "02a139fd-d2a2-4561-9faf-3b0c8d49da0e",
	      "modifiedAt": "2025-11-14T12:52:38.740Z",
	      "cascadeModifiedAt": "2025-12-03T04:48:09.207Z",
	      "defaultVersion": true,
	      "customDocuments": {
			  "contents": [
			      {
			   "id": "b4bc8c98-0067-4c0f-9bfd-1810ac5a963c",
			   "version": 15
			      }
			  ]
	      },
	      "childNodes": [
		{
		  "__typename": "SceneLeafNodeOutput",
		  "id": "1fbbbab1-c7cf-4080-9890-9feb1dddadfb",
		  "name": "",
		  "originalId": "1fbbbab1-c7cf-4080-9890-9feb1dddadfb",
		  "cascadeModifiedAt": "2025-12-03T04:48:09.207Z",
		  "modifiedAt": "2025-11-14T12:47:31.698Z",
		  "defaultVersion": true,
		  "customDocuments": {
			    "contents": [
			      {
				"id": "a9641e51-227d-4a7c-bce7-f352447725f9",
				"version": 4
			      }
			    ]
		  }
		}
	      ]
	    },
	    {
	      "__typename": "SceneLeafNodeOutput",
	      "id": "1fbbbab1-c7cf-4080-9890-9feb1dddadfb",
	      "name": "",
	      "originalId": "1fbbbab1-c7cf-4080-9890-9feb1dddadfb",
	      "cascadeModifiedAt": "2025-12-03T04:48:09.207Z",
	      "modifiedAt": "2025-11-14T12:47:31.698Z",
	      "defaultVersion": true,
	      "customDocuments": {
		      "contents": [
			{
			  "id": "a9641e51-227d-4a7c-bce7-f352447725f9",
			  "version": 4
			}
		      ]
	      }
	    },
	    {
	      "__typename": "SceneGroupNodeOutput",
	      "id": "8a3a5544-5ec0-4261-841c-4ffd4d881d49",
	      "name": "Setup 002",
	      "originalId": "8a3a5544-5ec0-4261-841c-4ffd4d881d49",
	      "modifiedAt": "2025-11-14T12:52:39.080Z",
	      "cascadeModifiedAt": "2025-12-03T04:48:09.207Z",
	      "defaultVersion": true,
	      "customDocuments": {
			"contents": [
			  {
			    "id": "5de0c56c-1801-4eb3-bd36-7acfeee6a08e",
			    "version": 13
			  }
			]
	      },
	      "childNodes": [
		{
		  "__typename": "SceneLeafNodeOutput",
		  "id": "eeb46508-2b36-4a52-bcd6-83eb5eef4feb",
		  "name": "",
		  "originalId": "eeb46508-2b36-4a52-bcd6-83eb5eef4feb",
		  "cascadeModifiedAt": "2025-12-03T04:48:09.207Z",
		  "modifiedAt": "2025-11-14T12:47:28.091Z",
		  "defaultVersion": true,
		  "customDocuments": {
		    "contents": [
		      {
			"id": "05c03a95-6177-4876-be4a-2724426b8098",
			"version": 4
		      }
		    ]
		  }
		}
	      ]
	    },
	    {
	      "__typename": "SceneGroupNodeOutput",
	      "id": "4e5c0240-bb27-430b-853d-6daf95906ba4",
	      "name": "Bundle 001",
	      "originalId": "4e5c0240-bb27-430b-853d-6daf95906ba4",
	      "modifiedAt": "2025-11-14T12:52:09.046Z",
	      "cascadeModifiedAt": "2025-12-03T04:48:09.207Z",
	      "defaultVersion": true,
	      "customDocuments": {
		      "contents": [
			{
			  "id": "6a110d4b-24a2-4515-9807-5cbcfde422b1",
			  "version": 1
			}
		      ]
	      },
	      "childNodes": [
		{
		  "__typename": "SceneGroupNodeOutput",
		  "id": "02a139fd-d2a2-4561-9faf-3b0c8d49da0e",
		  "name": "Setup 001",
		  "originalId": "02a139fd-d2a2-4561-9faf-3b0c8d49da0e",
		  "defaultVersion": true,
		  "cascadeModifiedAt": "2025-12-03T04:48:09.207Z",
		  "modifiedAt": "2025-11-14T12:52:38.740Z",
		  "customDocuments": {
			"contents": [
			  {
			    "id": "b4bc8c98-0067-4c0f-9bfd-1810ac5a963c",
			    "version": 15
			  }
			]
		  },
		  "childNodes": [
		    {
		      "__typename": "SceneLeafNodeOutput",
		      "id": "1fbbbab1-c7cf-4080-9890-9feb1dddadfb",
		      "name": "",
		      "originalId": "1fbbbab1-c7cf-4080-9890-9feb1dddadfb",
		      "cascadeModifiedAt": "2025-12-03T04:48:09.207Z",
		      "modifiedAt": "2025-11-14T12:47:31.698Z",
		      "defaultVersion": true,
		      "customDocuments": {
			    "contents": [
			      {
				"id": "a9641e51-227d-4a7c-bce7-f352447725f9",
				"version": 4
			      }
			    ]
		      }
		    }
		  ]
		},
		{
		  "__typename": "SceneGroupNodeOutput",
		  "id": "8a3a5544-5ec0-4261-841c-4ffd4d881d49",
		  "name": "Setup 002",
		  "originalId": "8a3a5544-5ec0-4261-841c-4ffd4d881d49",
		  "defaultVersion": true,
		  "cascadeModifiedAt": "2025-12-03T04:48:09.207Z",
		  "modifiedAt": "2025-11-14T12:52:39.080Z",
		  "customDocuments": {
			"contents": [
			  {
			    "id": "5de0c56c-1801-4eb3-bd36-7acfeee6a08e",
			    "version": 13
			  }
			]
		  },
		  "childNodes": [
		    {
		      "__typename": "SceneLeafNodeOutput",
		      "id": "eeb46508-2b36-4a52-bcd6-83eb5eef4feb",
		      "name": "",
		      "originalId": "eeb46508-2b36-4a52-bcd6-83eb5eef4feb",
		      "cascadeModifiedAt": "2025-12-03T04:48:09.207Z",
		      "modifiedAt": "2025-11-14T12:47:28.091Z",
		      "defaultVersion": true,
		      "customDocuments": {
			    "contents": [
			      {
				"id": "05c03a95-6177-4876-be4a-2724426b8098",
				"version": 4
			      }
			    ]
		      }
		    }
		  ]
		}
	      ]
	    },
	    {
	      "__typename": "SceneGroupNodeOutput",
	      "id": "ccf6767e-b7ca-43ba-ae30-47b6c1840afc",
	      "name": "Bundle 001",
	      "originalId": "4e5c0240-bb27-430b-853d-6daf95906ba4",
	      "modifiedAt": "2025-12-03T04:48:09.062Z",
	      "cascadeModifiedAt": "2025-12-03T04:48:09.207Z",
	      "defaultVersion": false,
	      "customDocuments": {
			"contents": [
			  {
			    "id": "09fa99d6-6030-40dc-a7a4-4861e49b09e8",
			    "version": 1
			  }
			]
	      },
	      "childNodes": [
		{
		  "__typename": "SceneGroupNodeOutput",
		  "id": "fcd6ea35-0d16-4d46-8dc2-8aa0d2ab1a01",
		  "name": "Setup 001",
		  "originalId": "02a139fd-d2a2-4561-9faf-3b0c8d49da0e",
		  "defaultVersion": false,
		  "cascadeModifiedAt": "2025-12-03T04:48:09.207Z",
		  "modifiedAt": "2025-12-03T04:48:09.062Z",
		  "customDocuments": {
		    "contents": [
		      {
			"id": "cba2e7cb-db53-42f5-9efe-8eac35e13d6a",
			"version": 1
		      }
		    ]
		  },
		  "childNodes": [
		    {
		      "__typename": "SceneLeafNodeOutput",
		      "id": "7abcac9b-4a30-4907-9b7f-a4ddb7116728",
		      "name": "",
		      "originalId": "1fbbbab1-c7cf-4080-9890-9feb1dddadfb",
		      "cascadeModifiedAt": "2025-12-03T04:48:09.207Z",
		      "modifiedAt": "2025-12-03T04:48:09.062Z",
		      "defaultVersion": false,
		      "customDocuments": {
			    "contents": [
			      {
				"id": "bf3ce054-71e8-4a35-8f04-319ff6f470bc",
				"version": 1
			      }
			    ]
		      }
		    }
		  ]
		},
		{
		  "__typename": "SceneGroupNodeOutput",
		  "id": "f34f3f77-f62b-4445-a073-6bfcf279bc36",
		  "name": "Setup 002",
		  "originalId": "8a3a5544-5ec0-4261-841c-4ffd4d881d49",
		  "defaultVersion": false,
		  "cascadeModifiedAt": "2025-12-03T04:48:09.207Z",
		  "modifiedAt": "2025-12-03T04:48:09.062Z",
		  "customDocuments": {
		    "contents": [
		      {
			"id": "c0b8ee59-78c7-4cc0-b028-db3b97a5409e",
			"version": 1
		      }
		    ]
		  },
		  "childNodes": [
		    {
		      "__typename": "SceneLeafNodeOutput",
		      "id": "e25f286e-41d4-40d9-adda-63a732fbe52c",
		      "name": "",
		      "originalId": "eeb46508-2b36-4a52-bcd6-83eb5eef4feb",
		      "cascadeModifiedAt": "2025-12-03T04:48:09.207Z",
		      "modifiedAt": "2025-12-03T04:48:09.062Z",
		      "defaultVersion": false,
		      "customDocuments": {
			"contents": [
			  {
			    "id": "0d8ce7dd-ddab-4298-a7e6-312533ba85e8",
			    "version": 1
			  }
			]
		      }
		    }
		  ]
		}
	      ]
	    },
	    {
	      "__typename": "SceneGroupNodeOutput",
	      "id": "fcd6ea35-0d16-4d46-8dc2-8aa0d2ab1a01",
	      "name": "Setup 001",
	      "originalId": "02a139fd-d2a2-4561-9faf-3b0c8d49da0e",
	      "modifiedAt": "2025-12-03T04:48:09.062Z",
	      "cascadeModifiedAt": "2025-12-03T04:48:09.207Z",
	      "defaultVersion": false,
	      "customDocuments": {
		"contents": [
		  {
		    "id": "cba2e7cb-db53-42f5-9efe-8eac35e13d6a",
		    "version": 1
		  }
		]
	      },
	      "childNodes": [
		{
		  "__typename": "SceneLeafNodeOutput",
		  "id": "7abcac9b-4a30-4907-9b7f-a4ddb7116728",
		  "name": "",
		  "originalId": "1fbbbab1-c7cf-4080-9890-9feb1dddadfb",
		  "cascadeModifiedAt": "2025-12-03T04:48:09.207Z",
		  "modifiedAt": "2025-12-03T04:48:09.062Z",
		  "defaultVersion": false,
		  "customDocuments": {
		    "contents": [
		      {
			"id": "bf3ce054-71e8-4a35-8f04-319ff6f470bc",
			"version": 1
		      }
		    ]
		  }
		}
	      ]
	    },
	    {
	      "__typename": "SceneGroupNodeOutput",
	      "id": "f34f3f77-f62b-4445-a073-6bfcf279bc36",
	      "name": "Setup 002",
	      "originalId": "8a3a5544-5ec0-4261-841c-4ffd4d881d49",
	      "modifiedAt": "2025-12-03T04:48:09.062Z",
	      "cascadeModifiedAt": "2025-12-03T04:48:09.207Z",
	      "defaultVersion": false,
	      "customDocuments": {
		      "contents": [
			{
			  "id": "c0b8ee59-78c7-4cc0-b028-db3b97a5409e",
			  "version": 1
			}
		      ]
	      },
	      "childNodes": [
		{
		  "__typename": "SceneLeafNodeOutput",
		  "id": "e25f286e-41d4-40d9-adda-63a732fbe52c",
		  "name": "",
		  "originalId": "eeb46508-2b36-4a52-bcd6-83eb5eef4feb",
		  "cascadeModifiedAt": "2025-12-03T04:48:09.207Z",
		  "modifiedAt": "2025-12-03T04:48:09.062Z",
		  "defaultVersion": false,
		  "customDocuments": {
			  "contents": [
			    {
			      "id": "0d8ce7dd-ddab-4298-a7e6-312533ba85e8",
			      "version": 1
			    }
			  ]
		  }
		}
	      ]
	    },
	    {
	      "__typename": "SceneLeafNodeOutput",
	      "id": "e25f286e-41d4-40d9-adda-63a732fbe52c",
	      "name": "",
	      "originalId": "eeb46508-2b36-4a52-bcd6-83eb5eef4feb",
	      "cascadeModifiedAt": "2025-12-03T04:48:09.207Z",
	      "modifiedAt": "2025-12-03T04:48:09.062Z",
	      "defaultVersion": false,
	      "customDocuments": {
		  "contents": [
		    {
		      "id": "0d8ce7dd-ddab-4298-a7e6-312533ba85e8",
		      "version": 1
		    }
		  ]
	       }
	    },
	    {
	      "__typename": "SceneLeafNodeOutput",
	      "id": "7abcac9b-4a30-4907-9b7f-a4ddb7116728",
	      "name": "",
	      "originalId": "1fbbbab1-c7cf-4080-9890-9feb1dddadfb",
	      "cascadeModifiedAt": "2025-12-03T04:48:09.207Z",
	      "modifiedAt": "2025-12-03T04:48:09.062Z",
	      "defaultVersion": false,
	      "customDocuments": {
		      "contents": [
			{
			  "id": "bf3ce054-71e8-4a35-8f04-319ff6f470bc",
			  "version": 1
			}
		      ]
	      }
	    }
	  ]
	}
      ]
    }
  }
}
)";
	auto parser = Parser::SceneLocksParser::Create();
	auto result = parser->Parse(response);
	ASSERT_NE(result, nullptr);
	EXPECT_EQ(result->GetType(), Cloud::Model::NodeType::LocksContainer);
	const auto &children = result->GetChildren();
	ASSERT_EQ(children.size(), 1);
	ASSERT_EQ(children[0]->GetType(), Cloud::Model::NodeType::SceneLock);
	const auto sceneLock = dynamic_cast<Cloud::Model::LockNode *>(children[0].get());
	ASSERT_NE(sceneLock, nullptr);
	EXPECT_EQ(sceneLock->GetId(), Base::Uuid("fcfd246b-f3fb-437b-8a8a-368b6be37baa"));
	EXPECT_EQ(sceneLock->GetName(), "moja_transakcja");
	EXPECT_TRUE(sceneLock->IsTransactionLock());
	EXPECT_EQ(sceneLock->GetOwnerId(), Base::Uuid("aaf9a32f-d526-4983-b94f-2d560ee64c89"));
	EXPECT_EQ(sceneLock->GetOperationScopes(), std::set<Cloud::Model::LockNode::OperationScope>{ Cloud::Model::LockNode::OperationScope::All });
	EXPECT_EQ(sceneLock->GetModificationTime(), Base::Converters::ToTimestamp("2025-12-03T04:48:09.283Z"));
	EXPECT_EQ(sceneLock->GetOwnerRestriction(), Cloud::Model::LockNode::OwnerRestriction::DefaultVersions);
	{
		const auto &sceneNodes = sceneLock->GetChildren();

		const std::vector<NodeDescription> expectedData
		{
			{
				Model::NodeType::SceneLeafNode,
				Base::Uuid("eeb46508-2b36-4a52-bcd6-83eb5eef4feb"),
				Base::Uuid("eeb46508-2b36-4a52-bcd6-83eb5eef4feb"),
				"",
				Base::Converters::ToTimestamp("2025-11-14T12:47:28.091Z"),
				Base::Converters::ToTimestamp("2025-12-03T04:48:09.207Z"),
				true,
				{
					{
						Model::NodeType::CustomMetadata,
						Base::Uuid("05c03a95-6177-4876-be4a-2724426b8098")
					}
				}
			},
			{
				Model::NodeType::SceneGroupNode,
				Base::Uuid("02a139fd-d2a2-4561-9faf-3b0c8d49da0e"),
				Base::Uuid("02a139fd-d2a2-4561-9faf-3b0c8d49da0e"),
				"Setup 001",
				Base::Converters::ToTimestamp("2025-11-14T12:52:38.740Z"),
				Base::Converters::ToTimestamp("2025-12-03T04:48:09.207Z"),
				true,
				{
					{
						Model::NodeType::SceneLeafNode,
						Base::Uuid("1fbbbab1-c7cf-4080-9890-9feb1dddadfb"),
						Base::Uuid("1fbbbab1-c7cf-4080-9890-9feb1dddadfb"),
						"",
						Base::Converters::ToTimestamp("2025-11-14T12:47:31.698Z"),
						Base::Converters::ToTimestamp("2025-12-03T04:48:09.207Z"),
						true,
						{
							{
								Model::NodeType::CustomMetadata,
								Base::Uuid("a9641e51-227d-4a7c-bce7-f352447725f9")
							}
						}
					},
					{
						Model::NodeType::CustomMetadata,
						Base::Uuid("b4bc8c98-0067-4c0f-9bfd-1810ac5a963c")
					}
				}
			},
			{
				Model::NodeType::SceneLeafNode,
				Base::Uuid("1fbbbab1-c7cf-4080-9890-9feb1dddadfb"),
				Base::Uuid("1fbbbab1-c7cf-4080-9890-9feb1dddadfb"),
				"",
				Base::Converters::ToTimestamp("2025-11-14T12:47:31.698Z"),
				Base::Converters::ToTimestamp("2025-12-03T04:48:09.207Z"),
				true,
				{
					{
						Model::NodeType::CustomMetadata,
						Base::Uuid("a9641e51-227d-4a7c-bce7-f352447725f9")
					}
				}
			},
			{
				Model::NodeType::SceneGroupNode,
				Base::Uuid("8a3a5544-5ec0-4261-841c-4ffd4d881d49"),
				Base::Uuid("8a3a5544-5ec0-4261-841c-4ffd4d881d49"),
				"Setup 002",
				Base::Converters::ToTimestamp("2025-11-14T12:52:39.080Z"),
				Base::Converters::ToTimestamp("2025-12-03T04:48:09.207Z"),
				true,
				{
					{
						Model::NodeType::SceneLeafNode,
						Base::Uuid("eeb46508-2b36-4a52-bcd6-83eb5eef4feb"),
						Base::Uuid("eeb46508-2b36-4a52-bcd6-83eb5eef4feb"),
						"",
						Base::Converters::ToTimestamp("2025-11-14T12:47:28.091Z"),
						Base::Converters::ToTimestamp("2025-12-03T04:48:09.207Z"),
						true,
						{
							{
								Model::NodeType::CustomMetadata,
								Base::Uuid("05c03a95-6177-4876-be4a-2724426b8098")
							}
						}
					},
					{
						Model::NodeType::CustomMetadata,
						Base::Uuid("5de0c56c-1801-4eb3-bd36-7acfeee6a08e")
					}
				}
			},
			{
				Model::NodeType::SceneGroupNode,
				Base::Uuid("ccf6767e-b7ca-43ba-ae30-47b6c1840afc"),
				Base::Uuid("4e5c0240-bb27-430b-853d-6daf95906ba4"),
				"Bundle 001",
				Base::Converters::ToTimestamp("2025-12-03T04:48:09.062Z"),
				Base::Converters::ToTimestamp("2025-12-03T04:48:09.207Z"),
				false,
				{
					{
						Model::NodeType::SceneGroupNode,
						Base::Uuid("fcd6ea35-0d16-4d46-8dc2-8aa0d2ab1a01"),
						Base::Uuid("02a139fd-d2a2-4561-9faf-3b0c8d49da0e"),
						"Setup 001",
						Base::Converters::ToTimestamp("2025-12-03T04:48:09.062Z"),
						Base::Converters::ToTimestamp("2025-12-03T04:48:09.207Z"),
						false,
						{
							{
								Model::NodeType::SceneLeafNode,
								Base::Uuid("7abcac9b-4a30-4907-9b7f-a4ddb7116728"),
								Base::Uuid("1fbbbab1-c7cf-4080-9890-9feb1dddadfb"),
								"",
								Base::Converters::ToTimestamp("2025-12-03T04:48:09.062Z"),
								Base::Converters::ToTimestamp("2025-12-03T04:48:09.207Z"),
								false,
								{
									{
										Model::NodeType::CustomMetadata,
										Base::Uuid("bf3ce054-71e8-4a35-8f04-319ff6f470bc")
									}
								}
							},
							{
								Model::NodeType::CustomMetadata,
								Base::Uuid("cba2e7cb-db53-42f5-9efe-8eac35e13d6a")
							}
						}
					},
					{
						Model::NodeType::SceneGroupNode,
						Base::Uuid("f34f3f77-f62b-4445-a073-6bfcf279bc36"),
						Base::Uuid("8a3a5544-5ec0-4261-841c-4ffd4d881d49"),
						"Setup 002",
						Base::Converters::ToTimestamp("2025-12-03T04:48:09.062Z"),
						Base::Converters::ToTimestamp("2025-12-03T04:48:09.207Z"),
						false,
						{
							{
								Model::NodeType::SceneLeafNode,
								Base::Uuid("e25f286e-41d4-40d9-adda-63a732fbe52c"),
								Base::Uuid("eeb46508-2b36-4a52-bcd6-83eb5eef4feb"),
								"",
								Base::Converters::ToTimestamp("2025-12-03T04:48:09.062Z"),
								Base::Converters::ToTimestamp("2025-12-03T04:48:09.207Z"),
								false,
								{
									{
										Model::NodeType::CustomMetadata,
										Base::Uuid("0d8ce7dd-ddab-4298-a7e6-312533ba85e8")
									}
								}
							},
							{
								Model::NodeType::CustomMetadata,
								Base::Uuid("c0b8ee59-78c7-4cc0-b028-db3b97a5409e")
							}
						}
					},
					{
						Model::NodeType::CustomMetadata,
						Base::Uuid("09fa99d6-6030-40dc-a7a4-4861e49b09e8")
					}
				}
			},
			{
				Model::NodeType::SceneGroupNode,
				Base::Uuid("4e5c0240-bb27-430b-853d-6daf95906ba4"),
				Base::Uuid("4e5c0240-bb27-430b-853d-6daf95906ba4"),
				"Bundle 001",
				Base::Converters::ToTimestamp("2025-11-14T12:52:09.046Z"),
				Base::Converters::ToTimestamp("2025-12-03T04:48:09.207Z"),
				true,
				{
					{
						Model::NodeType::SceneGroupNode,
						Base::Uuid("02a139fd-d2a2-4561-9faf-3b0c8d49da0e"),
						Base::Uuid("02a139fd-d2a2-4561-9faf-3b0c8d49da0e"),
						"Setup 001",
						Base::Converters::ToTimestamp("2025-11-14T12:52:38.740Z"),
						Base::Converters::ToTimestamp("2025-12-03T04:48:09.207Z"),
						true,
						{
							{
								Model::NodeType::SceneLeafNode,
								Base::Uuid("1fbbbab1-c7cf-4080-9890-9feb1dddadfb"),
								Base::Uuid("1fbbbab1-c7cf-4080-9890-9feb1dddadfb"),
								"",
								Base::Converters::ToTimestamp("2025-11-14T12:47:31.698Z"),
								Base::Converters::ToTimestamp("2025-12-03T04:48:09.207Z"),
								true,
								{
									{
										Model::NodeType::CustomMetadata,
										Base::Uuid("a9641e51-227d-4a7c-bce7-f352447725f9")
									}
								}
							},
							{
								Model::NodeType::CustomMetadata,
								Base::Uuid("b4bc8c98-0067-4c0f-9bfd-1810ac5a963c")
							}
						},
					},
					{
						Model::NodeType::SceneGroupNode,
						Base::Uuid("8a3a5544-5ec0-4261-841c-4ffd4d881d49"),
						Base::Uuid("8a3a5544-5ec0-4261-841c-4ffd4d881d49"),
						"Setup 002",
						Base::Converters::ToTimestamp("2025-11-14T12:52:39.080Z"),
						Base::Converters::ToTimestamp("2025-12-03T04:48:09.207Z"),
						true,
						{
							{
								Model::NodeType::SceneLeafNode,
								Base::Uuid("eeb46508-2b36-4a52-bcd6-83eb5eef4feb"),
								Base::Uuid("eeb46508-2b36-4a52-bcd6-83eb5eef4feb"),
								"",
								Base::Converters::ToTimestamp("2025-11-14T12:47:28.091Z"),
								Base::Converters::ToTimestamp("2025-12-03T04:48:09.207Z"),
								true,
								{
									{
										Model::NodeType::CustomMetadata,
										Base::Uuid("05c03a95-6177-4876-be4a-2724426b8098")
									}
								}
							},
							{
								Model::NodeType::CustomMetadata,
								Base::Uuid("5de0c56c-1801-4eb3-bd36-7acfeee6a08e")
							}
						}
					},
					{
						Model::NodeType::CustomMetadata,
						Base::Uuid("6a110d4b-24a2-4515-9807-5cbcfde422b1")
					}
				}
			},
			{
				Model::NodeType::SceneGroupNode,
				Base::Uuid("fcd6ea35-0d16-4d46-8dc2-8aa0d2ab1a01"),
				Base::Uuid("02a139fd-d2a2-4561-9faf-3b0c8d49da0e"),
				"Setup 001",
				Base::Converters::ToTimestamp("2025-12-03T04:48:09.062Z"),
				Base::Converters::ToTimestamp("2025-12-03T04:48:09.207Z"),
				false,
				{
					{
						Model::NodeType::SceneLeafNode,
						Base::Uuid("7abcac9b-4a30-4907-9b7f-a4ddb7116728"),
						Base::Uuid("1fbbbab1-c7cf-4080-9890-9feb1dddadfb"),
						"",
						Base::Converters::ToTimestamp("2025-12-03T04:48:09.062Z"),
						Base::Converters::ToTimestamp("2025-12-03T04:48:09.207Z"),
						false,
						{
							{
								Model::NodeType::CustomMetadata,
								Base::Uuid("bf3ce054-71e8-4a35-8f04-319ff6f470bc")
							}
						}
					},
					{
						Model::NodeType::CustomMetadata,
						Base::Uuid("cba2e7cb-db53-42f5-9efe-8eac35e13d6a")
					}
				}
			},
			{
				Model::NodeType::SceneGroupNode,
				Base::Uuid("f34f3f77-f62b-4445-a073-6bfcf279bc36"),
				Base::Uuid("8a3a5544-5ec0-4261-841c-4ffd4d881d49"),
				"Setup 002",
				Base::Converters::ToTimestamp("2025-12-03T04:48:09.062Z"),
				Base::Converters::ToTimestamp("2025-12-03T04:48:09.207Z"),
				false,
				{
					{
						Model::NodeType::SceneLeafNode,
						Base::Uuid("e25f286e-41d4-40d9-adda-63a732fbe52c"),
						Base::Uuid("eeb46508-2b36-4a52-bcd6-83eb5eef4feb"),
						"",
						Base::Converters::ToTimestamp("2025-12-03T04:48:09.062Z"),
						Base::Converters::ToTimestamp("2025-12-03T04:48:09.207Z"),
						false,
						{
							{
								Model::NodeType::CustomMetadata,
								Base::Uuid("0d8ce7dd-ddab-4298-a7e6-312533ba85e8")
							}
						}
					},
					{
						Model::NodeType::CustomMetadata,
						Base::Uuid("c0b8ee59-78c7-4cc0-b028-db3b97a5409e")
					}
				}

			},
			{
				Model::NodeType::SceneLeafNode,
				Base::Uuid("e25f286e-41d4-40d9-adda-63a732fbe52c"),
				Base::Uuid("eeb46508-2b36-4a52-bcd6-83eb5eef4feb"),
				"",
				Base::Converters::ToTimestamp("2025-12-03T04:48:09.062Z"),
				Base::Converters::ToTimestamp("2025-12-03T04:48:09.207Z"),
				false,
				{
					{
						Model::NodeType::CustomMetadata,
						Base::Uuid("0d8ce7dd-ddab-4298-a7e6-312533ba85e8")
					}
				}
			},
			{
				Model::NodeType::SceneLeafNode,
				Base::Uuid("7abcac9b-4a30-4907-9b7f-a4ddb7116728"),
				Base::Uuid("1fbbbab1-c7cf-4080-9890-9feb1dddadfb"),
				"",
				Base::Converters::ToTimestamp("2025-12-03T04:48:09.062Z"),
				Base::Converters::ToTimestamp("2025-12-03T04:48:09.207Z"),
				false,
				{
					{
						Model::NodeType::CustomMetadata,
						Base::Uuid("bf3ce054-71e8-4a35-8f04-319ff6f470bc")
					}
				}
			}
		};

		VerifyNodeTree(sceneNodes, expectedData);
	}
}

TEST(ParserTests, SceneLocksErrorTest)
{
	const std::string response = R"(
{
  "errors": [
    {
      "message": "You can not access the requested resource.",
      "extensions": {
	"code": "ACCESS_DENIED",
	"gateway": "1.24.7"
      },
      "path": [
	"sceneLocks"
      ]
    }
  ],
  "data": null
}
)";

	auto parser = Parser::SceneLocksParser::Create();
	auto result = parser->Parse(response);
	ASSERT_NE(result, nullptr);
	EXPECT_EQ(result->GetType(), Cloud::Model::NodeType::Error);
}

TEST(ParserTests, ReleaseLockParserTest)
{
	const std::string response = R"(
	{
	  "data": {
	    "releaseLock": {
	      "id": "fcfd246b-f3fb-437b-8a8a-368b6be37baa"
	    }
	  }
	})";
	auto parser = Parser::ReleaseLockParser::Create();
	auto result = parser->Parse(response);
	ASSERT_NE(result, nullptr);
	EXPECT_EQ(result->GetType(), Cloud::Model::NodeType::Result);
	const auto resultNode = dynamic_cast<Cloud::Model::ResultNode *>(result.get());
	ASSERT_NE(resultNode, nullptr);
	EXPECT_EQ(resultNode->GetId(), Base::Uuid("fcfd246b-f3fb-437b-8a8a-368b6be37baa"));
	EXPECT_EQ(resultNode->GetResult(), Cloud::Model::Result::Success);

}

TEST(ParserTests, ReleaseLockMissingErrorTest)
{
	const std::string response = R"(
	 {
	   "data": {
	     "releaseLock": {
	       "__typename": "ErrorResourceNotFoundOutput",
	       "message": "[Error:404] Scene lock with ID fcfd246b-f3fb-437b-8a8a-368b6be37baa not found"
	     }
	   }
	 })";
	auto parser = Parser::ReleaseLockParser::Create();
	auto result = parser->Parse(response);
	ASSERT_NE(result, nullptr);
	EXPECT_EQ(result->GetType(), Cloud::Model::NodeType::Error);
	auto errorNode = dynamic_cast<Cloud::Model::ErrorNode *>(result.get());
	ASSERT_NE(errorNode, nullptr);
	EXPECT_EQ(errorNode->GetMessage(), "[Error:404] Scene lock with ID fcfd246b-f3fb-437b-8a8a-368b6be37baa not found");
}

TEST(ParserTests, ReleaseLockAuthErrorTest)
{
	const std::string response = R"(
	  {
	    "errors": [
	      {
		"message": "The DRAuthenticatedUser does not have a user uuid.",
		"extensions": {
		  "code": "INTERNAL_SERVER_ERROR",
		  "gateway": "1.24.7"
		},
		"path": [
		  "releaseLock"
		]
	      }
	    ],
	    "data": null
	  })";
	auto parser = Parser::ReleaseLockParser::Create();
	auto result = parser->Parse(response);
	ASSERT_NE(result, nullptr);
	EXPECT_EQ(result->GetType(), Cloud::Model::NodeType::Error);
}

TEST(ParserTests, SceneLocksEmptyTest)
{
	const std::string response = R"(
	{
	  "data": {
	    "sceneLocks": {
	      "__typename": "SceneLocksOutput",
	      "sceneLocks": []
	    }
	  }
	}
)";

	auto parser = Parser::SceneLocksParser::Create();
	auto result = parser->Parse(response);
	ASSERT_NE(result, nullptr);
	EXPECT_EQ(result->GetType(), Cloud::Model::NodeType::LocksContainer);
	const auto &children = result->GetChildren();
	ASSERT_EQ(children.size(), 0);
}

TEST(ParserTests, CreateSceneLockTest)
{
	const std::string response = R"(
	{
	  "data": {
	    "createLock": {
	      "id": "aa2fb534-b828-442c-abd5-588479ecaa2b",
	      "name": "moja_transakcja",
	      "transactionLock": true,
	      "owner": {
		"id": "aaf9a32f-d526-4983-b94f-2d560ee64c89"
	      },
	      "operationScopes": [
		"ALL"
	      ],
	      "modifiedAt": "2025-12-15T13:02:54.538Z",
	      "ownerRestriction": "DEFAULT_VERSIONS",
	      "sceneNodes": [
		{
		  "__typename": "SceneLeafNodeOutput",
		  "id": "eeb46508-2b36-4a52-bcd6-83eb5eef4feb",
		  "name": "",
		  "originalId": "eeb46508-2b36-4a52-bcd6-83eb5eef4feb",
		  "cascadeModifiedAt": "2025-12-15T13:02:54.538Z",
		  "modifiedAt": "2025-11-14T12:47:28.091Z",
		  "defaultVersion": true
		},
		{
		  "__typename": "SceneGroupNodeOutput",
		  "id": "02a139fd-d2a2-4561-9faf-3b0c8d49da0e",
		  "name": "Setup 001",
		  "originalId": "02a139fd-d2a2-4561-9faf-3b0c8d49da0e",
		  "modifiedAt": "2025-11-14T12:52:38.740Z",
		  "cascadeModifiedAt": "2025-12-15T13:02:54.538Z",
		  "defaultVersion": true,
		  "childNodes": [
		    {
		      "__typename": "SceneLeafNodeOutput",
		      "id": "1fbbbab1-c7cf-4080-9890-9feb1dddadfb",
		      "name": "",
		      "originalId": "1fbbbab1-c7cf-4080-9890-9feb1dddadfb",
		      "cascadeModifiedAt": "2025-12-15T13:02:54.538Z",
		      "modifiedAt": "2025-11-14T12:47:31.698Z",
		      "defaultVersion": true
		    }
		  ]
		},
		{
		  "__typename": "SceneLeafNodeOutput",
		  "id": "1fbbbab1-c7cf-4080-9890-9feb1dddadfb",
		  "name": "",
		  "originalId": "1fbbbab1-c7cf-4080-9890-9feb1dddadfb",
		  "cascadeModifiedAt": "2025-12-15T13:02:54.538Z",
		  "modifiedAt": "2025-11-14T12:47:31.698Z",
		  "defaultVersion": true
		},
		{
		  "__typename": "SceneGroupNodeOutput",
		  "id": "8a3a5544-5ec0-4261-841c-4ffd4d881d49",
		  "name": "Setup 002",
		  "originalId": "8a3a5544-5ec0-4261-841c-4ffd4d881d49",
		  "modifiedAt": "2025-11-14T12:52:39.080Z",
		  "cascadeModifiedAt": "2025-12-15T13:02:54.538Z",
		  "defaultVersion": true,
		  "childNodes": [
		    {
		      "__typename": "SceneLeafNodeOutput",
		      "id": "eeb46508-2b36-4a52-bcd6-83eb5eef4feb",
		      "name": "",
		      "originalId": "eeb46508-2b36-4a52-bcd6-83eb5eef4feb",
		      "cascadeModifiedAt": "2025-12-15T13:02:54.538Z",
		      "modifiedAt": "2025-11-14T12:47:28.091Z",
		      "defaultVersion": true
		    }
		  ]
		},
		{
		  "__typename": "SceneGroupNodeOutput",
		  "id": "4e5c0240-bb27-430b-853d-6daf95906ba4",
		  "name": "Bundle 001",
		  "originalId": "4e5c0240-bb27-430b-853d-6daf95906ba4",
		  "modifiedAt": "2025-11-14T12:52:09.046Z",
		  "cascadeModifiedAt": "2025-12-15T13:02:54.538Z",
		  "defaultVersion": true,
		  "childNodes": [
		    {
		      "__typename": "SceneGroupNodeOutput",
		      "id": "02a139fd-d2a2-4561-9faf-3b0c8d49da0e",
		      "name": "Setup 001",
		      "originalId": "02a139fd-d2a2-4561-9faf-3b0c8d49da0e",
		      "defaultVersion": true,
		      "cascadeModifiedAt": "2025-12-15T13:02:54.538Z",
		      "modifiedAt": "2025-11-14T12:52:38.740Z",
		      "childNodes": [
			{
			  "__typename": "SceneLeafNodeOutput",
			  "id": "1fbbbab1-c7cf-4080-9890-9feb1dddadfb",
			  "name": "",
			  "originalId": "1fbbbab1-c7cf-4080-9890-9feb1dddadfb",
			  "cascadeModifiedAt": "2025-12-15T13:02:54.538Z",
			  "modifiedAt": "2025-11-14T12:47:31.698Z",
			  "defaultVersion": true
			}
		      ]
		    },
		    {
		      "__typename": "SceneGroupNodeOutput",
		      "id": "8a3a5544-5ec0-4261-841c-4ffd4d881d49",
		      "name": "Setup 002",
		      "originalId": "8a3a5544-5ec0-4261-841c-4ffd4d881d49",
		      "defaultVersion": true,
		      "cascadeModifiedAt": "2025-12-15T13:02:54.538Z",
		      "modifiedAt": "2025-11-14T12:52:39.080Z",
		      "childNodes": [
			{
			  "__typename": "SceneLeafNodeOutput",
			  "id": "eeb46508-2b36-4a52-bcd6-83eb5eef4feb",
			  "name": "",
			  "originalId": "eeb46508-2b36-4a52-bcd6-83eb5eef4feb",
			  "cascadeModifiedAt": "2025-12-15T13:02:54.538Z",
			  "modifiedAt": "2025-11-14T12:47:28.091Z",
			  "defaultVersion": true
			}
		      ]
		    }
		  ]
		},
		{
		  "__typename": "SceneGroupNodeOutput",
		  "id": "07f132e5-20c7-4b73-8be1-195e7c2cc8fc",
		  "name": "Bundle 001",
		  "originalId": "4e5c0240-bb27-430b-853d-6daf95906ba4",
		  "modifiedAt": "2025-12-15T13:02:54.419Z",
		  "cascadeModifiedAt": "2025-12-15T13:02:54.538Z",
		  "defaultVersion": false,
		  "childNodes": [
		    {
		      "__typename": "SceneGroupNodeOutput",
		      "id": "990b84c9-802f-4ca1-a0db-dd653ecb6750",
		      "name": "Setup 001",
		      "originalId": "02a139fd-d2a2-4561-9faf-3b0c8d49da0e",
		      "defaultVersion": false,
		      "cascadeModifiedAt": "2025-12-15T13:02:54.538Z",
		      "modifiedAt": "2025-12-15T13:02:54.419Z",
		      "childNodes": [
			{
			  "__typename": "SceneLeafNodeOutput",
			  "id": "20df2973-3d0d-494a-a172-c25a5697dad5",
			  "name": "",
			  "originalId": "1fbbbab1-c7cf-4080-9890-9feb1dddadfb",
			  "cascadeModifiedAt": "2025-12-15T13:02:54.538Z",
			  "modifiedAt": "2025-12-15T13:02:54.419Z",
			  "defaultVersion": false
			}
		      ]
		    },
		    {
		      "__typename": "SceneGroupNodeOutput",
		      "id": "11b8ffa7-3de1-49d5-8399-33138d5b6a52",
		      "name": "Setup 002",
		      "originalId": "8a3a5544-5ec0-4261-841c-4ffd4d881d49",
		      "defaultVersion": false,
		      "cascadeModifiedAt": "2025-12-15T13:02:54.538Z",
		      "modifiedAt": "2025-12-15T13:02:54.419Z",
		      "childNodes": [
			{
			  "__typename": "SceneLeafNodeOutput",
			  "id": "ab226adc-abcb-4697-bf0b-302a10e4805c",
			  "name": "",
			  "originalId": "eeb46508-2b36-4a52-bcd6-83eb5eef4feb",
			  "cascadeModifiedAt": "2025-12-15T13:02:54.538Z",
			  "modifiedAt": "2025-12-15T13:02:54.419Z",
			  "defaultVersion": false
			}
		      ]
		    }
		  ]
		},
		{
		  "__typename": "SceneLeafNodeOutput",
		  "id": "ab226adc-abcb-4697-bf0b-302a10e4805c",
		  "name": "",
		  "originalId": "eeb46508-2b36-4a52-bcd6-83eb5eef4feb",
		  "cascadeModifiedAt": "2025-12-15T13:02:54.538Z",
		  "modifiedAt": "2025-12-15T13:02:54.419Z",
		  "defaultVersion": false
		},
		{
		  "__typename": "SceneGroupNodeOutput",
		  "id": "990b84c9-802f-4ca1-a0db-dd653ecb6750",
		  "name": "Setup 001",
		  "originalId": "02a139fd-d2a2-4561-9faf-3b0c8d49da0e",
		  "modifiedAt": "2025-12-15T13:02:54.419Z",
		  "cascadeModifiedAt": "2025-12-15T13:02:54.538Z",
		  "defaultVersion": false,
		  "childNodes": [
		    {
		      "__typename": "SceneLeafNodeOutput",
		      "id": "20df2973-3d0d-494a-a172-c25a5697dad5",
		      "name": "",
		      "originalId": "1fbbbab1-c7cf-4080-9890-9feb1dddadfb",
		      "cascadeModifiedAt": "2025-12-15T13:02:54.538Z",
		      "modifiedAt": "2025-12-15T13:02:54.419Z",
		      "defaultVersion": false
		    }
		  ]
		},
		{
		  "__typename": "SceneGroupNodeOutput",
		  "id": "11b8ffa7-3de1-49d5-8399-33138d5b6a52",
		  "name": "Setup 002",
		  "originalId": "8a3a5544-5ec0-4261-841c-4ffd4d881d49",
		  "modifiedAt": "2025-12-15T13:02:54.419Z",
		  "cascadeModifiedAt": "2025-12-15T13:02:54.538Z",
		  "defaultVersion": false,
		  "childNodes": [
		    {
		      "__typename": "SceneLeafNodeOutput",
		      "id": "ab226adc-abcb-4697-bf0b-302a10e4805c",
		      "name": "",
		      "originalId": "eeb46508-2b36-4a52-bcd6-83eb5eef4feb",
		      "cascadeModifiedAt": "2025-12-15T13:02:54.538Z",
		      "modifiedAt": "2025-12-15T13:02:54.419Z",
		      "defaultVersion": false
		    }
		  ]
		},
		{
		  "__typename": "SceneLeafNodeOutput",
		  "id": "20df2973-3d0d-494a-a172-c25a5697dad5",
		  "name": "",
		  "originalId": "1fbbbab1-c7cf-4080-9890-9feb1dddadfb",
		  "cascadeModifiedAt": "2025-12-15T13:02:54.538Z",
		  "modifiedAt": "2025-12-15T13:02:54.419Z",
		  "defaultVersion": false
		}
	      ]
	    }
	  }
	})";
	auto parser = Parser::CreateLockParser::Create();
	auto result = parser->Parse(response);
	ASSERT_NE(result, nullptr);
	EXPECT_EQ(result->GetType(), Cloud::Model::NodeType::LocksContainer);
	const auto &children = result->GetChildren();
	ASSERT_EQ(children.size(), 1);
	auto sceneLock = dynamic_cast<Cloud::Model::LockNode *>(children[0].get());
	ASSERT_NE(sceneLock, nullptr);
	EXPECT_EQ(sceneLock->GetId(), Base::Uuid("aa2fb534-b828-442c-abd5-588479ecaa2b"));
	EXPECT_EQ(sceneLock->GetName(), "moja_transakcja");
	EXPECT_EQ(sceneLock->IsTransactionLock(), true);
	EXPECT_EQ(sceneLock->GetOwnerId(), Base::Uuid("aaf9a32f-d526-4983-b94f-2d560ee64c89"));
	EXPECT_EQ(sceneLock->GetOperationScopes().size(), 1);
	EXPECT_EQ(sceneLock->GetOperationScopes(), std::set<Cloud::Model::LockNode::OperationScope>{Cloud::Model::LockNode::OperationScope::All});
	EXPECT_EQ(sceneLock->GetOwnerRestriction(), Cloud::Model::LockNode::OwnerRestriction::DefaultVersions);

	const std::vector<NodeDescription> expectedData
	{
		{
			Model::NodeType::SceneLeafNode,
			Base::Uuid("eeb46508-2b36-4a52-bcd6-83eb5eef4feb"),
			Base::Uuid("eeb46508-2b36-4a52-bcd6-83eb5eef4feb"),
			"",
			Base::Converters::ToTimestamp("2025-11-14T12:47:28.091Z"),
			Base::Converters::ToTimestamp("2025-12-15T13:02:54.538Z"),
			true,
			{}
		},
		{
			Model::NodeType::SceneGroupNode,
			Base::Uuid("02a139fd-d2a2-4561-9faf-3b0c8d49da0e"),
			Base::Uuid("02a139fd-d2a2-4561-9faf-3b0c8d49da0e"),
			"Setup 001",
			Base::Converters::ToTimestamp("2025-11-14T12:52:38.740Z"),
			Base::Converters::ToTimestamp("2025-12-15T13:02:54.538Z"),
			true,
			{
				{
					Model::NodeType::SceneLeafNode,
					Base::Uuid("1fbbbab1-c7cf-4080-9890-9feb1dddadfb"),
					Base::Uuid("1fbbbab1-c7cf-4080-9890-9feb1dddadfb"),
					"",
					Base::Converters::ToTimestamp("2025-11-14T12:47:31.698Z"),
					Base::Converters::ToTimestamp("2025-12-15T13:02:54.538Z"),
					true,
					{}
				}
			}
		},
		{
			Model::NodeType::SceneLeafNode,
			Base::Uuid("1fbbbab1-c7cf-4080-9890-9feb1dddadfb"),
			Base::Uuid("1fbbbab1-c7cf-4080-9890-9feb1dddadfb"),
			"",
			Base::Converters::ToTimestamp("2025-11-14T12:47:31.698Z"),
			Base::Converters::ToTimestamp("2025-12-15T13:02:54.538Z"),
			true
		},
		{
			Model::NodeType::SceneGroupNode,
			Base::Uuid("8a3a5544-5ec0-4261-841c-4ffd4d881d49"),
			Base::Uuid("8a3a5544-5ec0-4261-841c-4ffd4d881d49"),
			"Setup 002",
			Base::Converters::ToTimestamp("2025-11-14T12:52:39.080Z"),
			Base::Converters::ToTimestamp("2025-12-15T13:02:54.538Z"),
			true,
			{
				{
					Model::NodeType::SceneLeafNode,
					Base::Uuid("eeb46508-2b36-4a52-bcd6-83eb5eef4feb"),
					Base::Uuid("eeb46508-2b36-4a52-bcd6-83eb5eef4feb"),
					"",
					Base::Converters::ToTimestamp("2025-11-14T12:47:28.091Z"),
					Base::Converters::ToTimestamp("2025-12-15T13:02:54.538Z"),
					true,
					{}
				}
			}
		},
		{
			Model::NodeType::SceneGroupNode,
			Base::Uuid("07f132e5-20c7-4b73-8be1-195e7c2cc8fc"),
			Base::Uuid("4e5c0240-bb27-430b-853d-6daf95906ba4"),
			"Bundle 001",
			Base::Converters::ToTimestamp("2025-12-15T13:02:54.419Z"),
			Base::Converters::ToTimestamp("2025-12-15T13:02:54.538Z"),
			false,
			{
				{
					Model::NodeType::SceneGroupNode,
					Base::Uuid("990b84c9-802f-4ca1-a0db-dd653ecb6750"),
					Base::Uuid("02a139fd-d2a2-4561-9faf-3b0c8d49da0e"),
					"Setup 001",
					Base::Converters::ToTimestamp("2025-12-15T13:02:54.419Z"),
					Base::Converters::ToTimestamp("2025-12-15T13:02:54.538Z"),
					false,
					{
						{
							Model::NodeType::SceneLeafNode,
							Base::Uuid("20df2973-3d0d-494a-a172-c25a5697dad5"),
							Base::Uuid("1fbbbab1-c7cf-4080-9890-9feb1dddadfb"),
							"",
							Base::Converters::ToTimestamp("2025-12-15T13:02:54.419Z"),
							Base::Converters::ToTimestamp("2025-12-15T13:02:54.538Z"),
							false,
							{}
						}
					}
				},
				{
					Model::NodeType::SceneGroupNode,
					Base::Uuid("11b8ffa7-3de1-49d5-8399-33138d5b6a52"),
					Base::Uuid("8a3a5544-5ec0-4261-841c-4ffd4d881d49"),
					"Setup 002",
					Base::Converters::ToTimestamp("2025-12-15T13:02:54.419Z"),
					Base::Converters::ToTimestamp("2025-12-15T13:02:54.538Z"),
					false,
					{
						{
							Model::NodeType::SceneLeafNode,
							Base::Uuid("ab226adc-abcb-4697-bf0b-302a10e4805c"),
							Base::Uuid("eeb46508-2b36-4a52-bcd6-83eb5eef4feb"),
							"",
							Base::Converters::ToTimestamp("2025-12-15T13:02:54.419Z"),
							Base::Converters::ToTimestamp("2025-12-15T13:02:54.538Z"),
							false,
							{}
						}
					}
				},
			}
		},
		{
			Model::NodeType::SceneGroupNode,
			Base::Uuid("4e5c0240-bb27-430b-853d-6daf95906ba4"),
			Base::Uuid("4e5c0240-bb27-430b-853d-6daf95906ba4"),
			"Bundle 001",
			Base::Converters::ToTimestamp("2025-11-14T12:52:09.046Z"),
			Base::Converters::ToTimestamp("2025-12-15T13:02:54.538Z"),
			true,
			{
				{
					Model::NodeType::SceneGroupNode,
					Base::Uuid("02a139fd-d2a2-4561-9faf-3b0c8d49da0e"),
					Base::Uuid("02a139fd-d2a2-4561-9faf-3b0c8d49da0e"),
					"Setup 001",
					Base::Converters::ToTimestamp("2025-11-14T12:52:38.740Z"),
					Base::Converters::ToTimestamp("2025-12-15T13:02:54.538Z"),
					true,
					{
						{
							Model::NodeType::SceneLeafNode,
							Base::Uuid("1fbbbab1-c7cf-4080-9890-9feb1dddadfb"),
							Base::Uuid("1fbbbab1-c7cf-4080-9890-9feb1dddadfb"),
							"",
							Base::Converters::ToTimestamp("2025-11-14T12:47:31.698Z"),
							Base::Converters::ToTimestamp("2025-12-15T13:02:54.538Z"),
							true,
							{}
						}
					}
				},
				{
					Model::NodeType::SceneGroupNode,
					Base::Uuid("8a3a5544-5ec0-4261-841c-4ffd4d881d49"),
					Base::Uuid("8a3a5544-5ec0-4261-841c-4ffd4d881d49"),
					"Setup 002",
					Base::Converters::ToTimestamp("2025-11-14T12:52:39.080Z"),
					Base::Converters::ToTimestamp("2025-12-15T13:02:54.538Z"),
					true,
					{
						{
							Model::NodeType::SceneLeafNode,
							Base::Uuid("eeb46508-2b36-4a52-bcd6-83eb5eef4feb"),
							Base::Uuid("eeb46508-2b36-4a52-bcd6-83eb5eef4feb"),
							"",
							Base::Converters::ToTimestamp("2025-11-14T12:47:28.091Z"),
							Base::Converters::ToTimestamp("2025-12-15T13:02:54.538Z"),
							true,
							{}
						}
					}
				}
			}
		},
		{
			Model::NodeType::SceneGroupNode,
			Base::Uuid("990b84c9-802f-4ca1-a0db-dd653ecb6750"),
			Base::Uuid("02a139fd-d2a2-4561-9faf-3b0c8d49da0e"),
			"Setup 001",
			Base::Converters::ToTimestamp("2025-12-15T13:02:54.419Z"),
			Base::Converters::ToTimestamp("2025-12-15T13:02:54.538Z"),
			false,
			{
				{
					Model::NodeType::SceneLeafNode,
					Base::Uuid("20df2973-3d0d-494a-a172-c25a5697dad5"),
					Base::Uuid("1fbbbab1-c7cf-4080-9890-9feb1dddadfb"),
					"",
					Base::Converters::ToTimestamp("2025-12-15T13:02:54.419Z"),
					Base::Converters::ToTimestamp("2025-12-15T13:02:54.538Z"),
					false,
					{}
				}
			}
		},
		{
			Model::NodeType::SceneGroupNode,
			Base::Uuid("11b8ffa7-3de1-49d5-8399-33138d5b6a52"),
			Base::Uuid("8a3a5544-5ec0-4261-841c-4ffd4d881d49"),
			"Setup 002",
			Base::Converters::ToTimestamp("2025-12-15T13:02:54.419Z"),
			Base::Converters::ToTimestamp("2025-12-15T13:02:54.538Z"),
			false,
			{
				{
					Model::NodeType::SceneLeafNode,
					Base::Uuid("ab226adc-abcb-4697-bf0b-302a10e4805c"),
					Base::Uuid("eeb46508-2b36-4a52-bcd6-83eb5eef4feb"),
					"",
					Base::Converters::ToTimestamp("2025-12-15T13:02:54.419Z"),
					Base::Converters::ToTimestamp("2025-12-15T13:02:54.538Z"),
					false,
					{}
				}
			}
		},
		{
			Model::NodeType::SceneLeafNode,
			Base::Uuid("ab226adc-abcb-4697-bf0b-302a10e4805c"),
			Base::Uuid("eeb46508-2b36-4a52-bcd6-83eb5eef4feb"),
			"",
			Base::Converters::ToTimestamp("2025-12-15T13:02:54.419Z"),
			Base::Converters::ToTimestamp("2025-12-15T13:02:54.538Z"),
			false,
			{}
		},
		{
			Model::NodeType::SceneLeafNode,
			Base::Uuid("20df2973-3d0d-494a-a172-c25a5697dad5"),
			Base::Uuid("1fbbbab1-c7cf-4080-9890-9feb1dddadfb"),
			"",
			Base::Converters::ToTimestamp("2025-12-15T13:02:54.419Z"),
			Base::Converters::ToTimestamp("2025-12-15T13:02:54.538Z"),
			false,
			{}
		}
	};
	VerifyNodeTree(sceneLock->GetChildren(), expectedData);
}

TEST(ParserTests, CreateSceneLockNotFoundErrorTest)
{
	const std::string response = R"(
	{
	  "data": {
	    "createLock": {
	      "__typename": "ErrorResourceNotFoundOutput",
	      "message": "[Error:404] Nodes with ids HashSet(4d5c0240-bb27-430b-853d-6daf95906ba4) were not found."
	    }
	  }
	}
)";
	auto parser = Parser::CreateLockParser::Create();
	auto result = parser->Parse(response);
	ASSERT_NE(result, nullptr);
	EXPECT_EQ(result->GetType(), Cloud::Model::NodeType::Error);
	auto errorNode = dynamic_cast<Cloud::Model::ErrorNode *>(result.get());
	ASSERT_NE(errorNode, nullptr);
	EXPECT_EQ(errorNode->GetMessage(), "[Error:404] Nodes with ids HashSet(4d5c0240-bb27-430b-853d-6daf95906ba4) were not found.");
}

TEST(ParserTests, CreateSceneLockAuthErrorTest)
{
	const std::string response = R"(
	{
	  "errors": [
	    {
	      "message": "The DRAuthenticatedUser does not have a user uuid.",
	      "extensions": {
		"code": "INTERNAL_SERVER_ERROR",
		"gateway": "1.24.7"
	      },
	      "path": [
		"createLock"
	      ]
	    }
	  ],
	  "data": null
	}
)";
	auto parser = Parser::CreateLockParser::Create();
	auto result = parser->Parse(response);
	ASSERT_NE(result, nullptr);
	EXPECT_EQ(result->GetType(), Cloud::Model::NodeType::Error);
	auto errorNode = dynamic_cast<Cloud::Model::ErrorNode *>(result.get());
	ASSERT_NE(errorNode, nullptr);
}

TEST(ParserTests, CreateSceneLockSingleTest)
{
	const std::string response = R"(
	 {
	   "data": {
	     "createLock": {
	       "id": "065427fd-340e-4efe-a196-1ecfdfa129b2",
	       "name": "simple_lock",
	       "transactionLock": false,
	       "owner": {
		 "id": "aaf9a32f-d526-4983-b94f-2d560ee64c89"
	       },
	       "operationScopes": [
		 "ALL"
	       ],
	       "modifiedAt": "2025-12-16T05:47:30.055Z",
	       "ownerRestriction": "FULL",
	       "sceneNodes": [
		 {
		   "__typename": "SceneGroupNodeOutput",
		   "id": "02a139fd-d2a2-4561-9faf-3b0c8d49da0e",
		   "name": "Setup 001",
		   "originalId": "02a139fd-d2a2-4561-9faf-3b0c8d49da0e",
		   "modifiedAt": "2025-11-14T12:52:38.740Z",
		   "cascadeModifiedAt": "2025-12-16T05:47:30.055Z",
		   "defaultVersion": true,
		   "customDocuments": {
			  "contents": [
			    {
				"id": "4c561468-f108-4a05-a469-d9c3c8c344c2",
				"version": 13
			    }
			  ]
		    },
		   "childNodes": [
		     {
		       "__typename": "SceneLeafNodeOutput",
		       "id": "1fbbbab1-c7cf-4080-9890-9feb1dddadfb",
		       "name": "",
		       "originalId": "1fbbbab1-c7cf-4080-9890-9feb1dddadfb",
		       "cascadeModifiedAt": "2025-12-16T05:47:30.055Z",
		       "modifiedAt": "2025-11-14T12:47:31.698Z",
		       "defaultVersion": true,
		       "customDocuments": {
				"contents": [
				  {
				    "id": "a9641e51-227d-4a7c-bce7-f352447725f9",
				    "version": 4
				  }
				]
		       }
		     }
		   ]
		 },
		 {
		   "__typename": "SceneLeafNodeOutput",
		   "id": "1fbbbab1-c7cf-4080-9890-9feb1dddadfb",
		   "name": "",
		   "originalId": "1fbbbab1-c7cf-4080-9890-9feb1dddadfb",
		   "cascadeModifiedAt": "2025-12-16T05:47:30.055Z",
		   "modifiedAt": "2025-11-14T12:47:31.698Z",
		   "defaultVersion": true,
		   "customDocuments": {
			"contents": [
			  {
			    "id": "a9641e51-227d-4a7c-bce7-f352447725f9",
			    "version": 4
			  }
			]
		   }
		 }
	       ]
	     }
	   }
	 }
	)";
	auto parser = Parser::CreateLockParser::Create();
	auto result = parser->Parse(response);
	ASSERT_NE(result, nullptr);
	EXPECT_EQ(result->GetType(), Cloud::Model::NodeType::LocksContainer);
	const auto &children = result->GetChildren();
	ASSERT_EQ(children.size(), 1);
	auto sceneLock = dynamic_cast<Cloud::Model::LockNode *>(children[0].get());
	ASSERT_NE(sceneLock, nullptr);
	EXPECT_EQ(sceneLock->GetId(), Base::Uuid("065427fd-340e-4efe-a196-1ecfdfa129b2"));
	EXPECT_EQ(sceneLock->GetName(), "simple_lock");
	EXPECT_EQ(sceneLock->IsTransactionLock(), false);
	EXPECT_EQ(sceneLock->GetOwnerId(), Base::Uuid("aaf9a32f-d526-4983-b94f-2d560ee64c89"));
	EXPECT_EQ(sceneLock->GetOperationScopes().size(), 1);
	EXPECT_EQ(sceneLock->GetOperationScopes(), std::set<Cloud::Model::LockNode::OperationScope>{Cloud::Model::LockNode::OperationScope::All});
	EXPECT_EQ(sceneLock->GetOwnerRestriction(), Cloud::Model::LockNode::OwnerRestriction::Full);

	const std::vector<NodeDescription> expectedData
	{
		{
			Model::NodeType::SceneGroupNode,
			Base::Uuid("02a139fd-d2a2-4561-9faf-3b0c8d49da0e"),
			Base::Uuid("02a139fd-d2a2-4561-9faf-3b0c8d49da0e"),
			"Setup 001",
			Base::Converters::ToTimestamp("2025-11-14T12:52:38.740Z"),
			Base::Converters::ToTimestamp("2025-12-16T05:47:30.055Z"),
			true,
			{
				{
					Model::NodeType::SceneLeafNode,
					Base::Uuid("1fbbbab1-c7cf-4080-9890-9feb1dddadfb"),
					Base::Uuid("1fbbbab1-c7cf-4080-9890-9feb1dddadfb"),
					"",
					Base::Converters::ToTimestamp("2025-11-14T12:47:31.698Z"),
					Base::Converters::ToTimestamp("2025-12-16T05:47:30.055Z"),
					true,
					{
						{
							Model::NodeType::CustomMetadata,
							Base::Uuid("a9641e51-227d-4a7c-bce7-f352447725f9")
						}
					}
				},
				{
					Model::NodeType::CustomMetadata,
					Base::Uuid("4c561468-f108-4a05-a469-d9c3c8c344c2")
				}
			}
		},
		{
			Model::NodeType::SceneLeafNode,
			Base::Uuid("1fbbbab1-c7cf-4080-9890-9feb1dddadfb"),
			Base::Uuid("1fbbbab1-c7cf-4080-9890-9feb1dddadfb"),
			"",
			Base::Converters::ToTimestamp("2025-11-14T12:47:31.698Z"),
			Base::Converters::ToTimestamp("2025-12-16T05:47:30.055Z"),
			true,
			{
				{
					Model::NodeType::CustomMetadata,
					Base::Uuid("a9641e51-227d-4a7c-bce7-f352447725f9")
				}
			}
		}
	};
	VerifyNodeTree(sceneLock->GetChildren(), expectedData);
}

TEST(ParserTests, AddToSceneLockTest)
{
	const std::string response = R"(
	 {
	   "data": {
	     "createLock": {
	       "id": "065427fd-340e-4efe-a196-1ecfdfa129b2",
	       "name": "simple_lock",
	       "transactionLock": false,
	       "owner": {
		 "id": "aaf9a32f-d526-4983-b94f-2d560ee64c89"
	       },
	       "operationScopes": [
		 "ALL"
	       ],
	       "modifiedAt": "2025-12-16T06:13:22.998Z",
	       "ownerRestriction": "FULL",
	       "sceneNodes": [
		 {
		   "__typename": "SceneLeafNodeOutput",
		   "id": "eeb46508-2b36-4a52-bcd6-83eb5eef4feb",
		   "name": "",
		   "originalId": "eeb46508-2b36-4a52-bcd6-83eb5eef4feb",
		   "cascadeModifiedAt": "2025-12-16T06:13:22.998Z",
		   "modifiedAt": "2025-11-14T12:47:28.091Z",
		   "defaultVersion": true,
		   "customDocuments": {
		     "contents": [
		       {
			 "id": "a9641e51-227d-4a7c-bce7-f352447725f9",
			 "version": 4
		       }
		     ]
		   }
		 },
		 {
		   "__typename": "SceneGroupNodeOutput",
		   "id": "8a3a5544-5ec0-4261-841c-4ffd4d881d49",
		   "name": "Setup 002",
		   "originalId": "8a3a5544-5ec0-4261-841c-4ffd4d881d49",
		   "modifiedAt": "2025-11-14T12:52:39.080Z",
		   "cascadeModifiedAt": "2025-12-16T06:13:22.998Z",
		   "defaultVersion": true,
		   "customDocuments": {
			 "contents": [
			   {
			     "id": "5de0c56c-1801-4eb3-bd36-7acfeee6a08e",
			     "version": 14
			   }
			 ]
		   },
		   "childNodes": [
		     {
		       "__typename": "SceneLeafNodeOutput",
		       "id": "eeb46508-2b36-4a52-bcd6-83eb5eef4feb",
		       "name": "",
		       "originalId": "eeb46508-2b36-4a52-bcd6-83eb5eef4feb",
		       "cascadeModifiedAt": "2025-12-16T06:13:22.998Z",
		       "modifiedAt": "2025-11-14T12:47:28.091Z",
		       "defaultVersion": true,
		       "customDocuments": {
			     "contents": [
			       {
				 "id": "a9641e51-227d-4a7c-bce7-f352447725f9",
				 "version": 4
			       }
			     ]
		       }
		     }
		   ]
		 },
		 {
		   "__typename": "SceneGroupNodeOutput",
		   "id": "02a139fd-d2a2-4561-9faf-3b0c8d49da0e",
		   "name": "Setup 001",
		   "originalId": "02a139fd-d2a2-4561-9faf-3b0c8d49da0e",
		   "modifiedAt": "2025-11-14T12:52:38.740Z",
		   "cascadeModifiedAt": "2025-12-16T05:47:30.055Z",
		   "defaultVersion": true,
		   "customDocuments": {
			 "contents": [
			   {
			     "id": "4c561468-f108-4a05-a469-d9c3c8c344c2",
			     "version": 13
			   }
			 ]
		   },
		   "childNodes": [
		     {
		       "__typename": "SceneLeafNodeOutput",
		       "id": "1fbbbab1-c7cf-4080-9890-9feb1dddadfb",
		       "name": "",
		       "originalId": "1fbbbab1-c7cf-4080-9890-9feb1dddadfb",
		       "cascadeModifiedAt": "2025-12-16T05:47:30.055Z",
		       "modifiedAt": "2025-11-14T12:47:31.698Z",
		       "defaultVersion": true,
		       "customDocuments": {
			     "contents": [
			       {
				 "id": "bbda34ad-4252-4540-89f8-9722506bdba9",
				 "version": 4
			       }
			     ]
		       }
		     }
		   ]
		 },
		 {
		   "__typename": "SceneLeafNodeOutput",
		   "id": "1fbbbab1-c7cf-4080-9890-9feb1dddadfb",
		   "name": "",
		   "originalId": "1fbbbab1-c7cf-4080-9890-9feb1dddadfb",
		   "cascadeModifiedAt": "2025-12-16T05:47:30.055Z",
		   "modifiedAt": "2025-11-14T12:47:31.698Z",
		   "defaultVersion": true,
		   "customDocuments": {
			     "contents": [
			       {
				 "id": "bbda34ad-4252-4540-89f8-9722506bdba9",
				 "version": 4
			       }
			     ]
		   }
		 }
	       ]
	     }
	   }
	 }
	)";
	auto parser = Parser::CreateLockParser::Create();
	auto result = parser->Parse(response);
	ASSERT_NE(result, nullptr);
	EXPECT_EQ(result->GetType(), Cloud::Model::NodeType::LocksContainer);
	const auto &children = result->GetChildren();
	ASSERT_EQ(children.size(), 1);
	auto sceneLock = dynamic_cast<Cloud::Model::LockNode *>(children[0].get());
	ASSERT_NE(sceneLock, nullptr);
	EXPECT_EQ(sceneLock->GetId(), Base::Uuid("065427fd-340e-4efe-a196-1ecfdfa129b2"));
	EXPECT_EQ(sceneLock->GetName(), "simple_lock");
	EXPECT_EQ(sceneLock->IsTransactionLock(), false);
	EXPECT_EQ(sceneLock->GetOwnerId(), Base::Uuid("aaf9a32f-d526-4983-b94f-2d560ee64c89"));
	EXPECT_EQ(sceneLock->GetOperationScopes().size(), 1);
	EXPECT_EQ(sceneLock->GetOperationScopes(), std::set<Cloud::Model::LockNode::OperationScope>{Cloud::Model::LockNode::OperationScope::All});
	EXPECT_EQ(sceneLock->GetOwnerRestriction(), Cloud::Model::LockNode::OwnerRestriction::Full);

	const std::vector<NodeDescription> expectedData
	{
		{
			Model::NodeType::SceneLeafNode,
			Base::Uuid("eeb46508-2b36-4a52-bcd6-83eb5eef4feb"),
			Base::Uuid("eeb46508-2b36-4a52-bcd6-83eb5eef4feb"),
			"",
			Base::Converters::ToTimestamp("2025-11-14T12:47:28.091Z"),
			Base::Converters::ToTimestamp("2025-12-16T06:13:22.998Z"),
			true,
			{
				{
					Model::NodeType::CustomMetadata,
					Base::Uuid("a9641e51-227d-4a7c-bce7-f352447725f9")
				}
			}
		},
		{
			Model::NodeType::SceneGroupNode,
			Base::Uuid("02a139fd-d2a2-4561-9faf-3b0c8d49da0e"),
			Base::Uuid("02a139fd-d2a2-4561-9faf-3b0c8d49da0e"),
			"Setup 001",
			Base::Converters::ToTimestamp("2025-11-14T12:52:38.740Z"),
			Base::Converters::ToTimestamp("2025-12-16T05:47:30.055Z"),
			true,
			{
				{
					Model::NodeType::SceneLeafNode,
					Base::Uuid("1fbbbab1-c7cf-4080-9890-9feb1dddadfb"),
					Base::Uuid("1fbbbab1-c7cf-4080-9890-9feb1dddadfb"),
					"",
					Base::Converters::ToTimestamp("2025-11-14T12:47:31.698Z"),
					Base::Converters::ToTimestamp("2025-12-16T05:47:30.055Z"),
					true,
					{
						{
							Model::NodeType::CustomMetadata,
							Base::Uuid("bbda34ad-4252-4540-89f8-9722506bdba9")
						}
					}
				},
				{
					Model::NodeType::CustomMetadata,
					Base::Uuid("4c561468-f108-4a05-a469-d9c3c8c344c2")
				}
			}
		},
		{
			Model::NodeType::SceneLeafNode,
			Base::Uuid("1fbbbab1-c7cf-4080-9890-9feb1dddadfb"),
			Base::Uuid("1fbbbab1-c7cf-4080-9890-9feb1dddadfb"),
			"",
			Base::Converters::ToTimestamp("2025-11-14T12:47:31.698Z"),
			Base::Converters::ToTimestamp("2025-12-16T05:47:30.055Z"),
			true,
			{
				{
					Model::NodeType::CustomMetadata,
					Base::Uuid("bbda34ad-4252-4540-89f8-9722506bdba9")
				}
			}
		},
		{
			Model::NodeType::SceneGroupNode,
			Base::Uuid("8a3a5544-5ec0-4261-841c-4ffd4d881d49"),
			Base::Uuid("8a3a5544-5ec0-4261-841c-4ffd4d881d49"),
			"Setup 002",
			Base::Converters::ToTimestamp("2025-11-14T12:52:39.080Z"),
			Base::Converters::ToTimestamp("2025-12-16T06:13:22.998Z"),
			true,
			{
				{
					Model::NodeType::SceneLeafNode,
					Base::Uuid("eeb46508-2b36-4a52-bcd6-83eb5eef4feb"),
					Base::Uuid("eeb46508-2b36-4a52-bcd6-83eb5eef4feb"),
					"",
					Base::Converters::ToTimestamp("2025-11-14T12:47:28.091Z"),
					Base::Converters::ToTimestamp("2025-12-16T06:13:22.998Z"),
					true,
					{
						{
							Model::NodeType::CustomMetadata,
							Base::Uuid("a9641e51-227d-4a7c-bce7-f352447725f9")
						}
					}
				},
				{
					Model::NodeType::CustomMetadata,
					Base::Uuid("5de0c56c-1801-4eb3-bd36-7acfeee6a08e")
				}
			}
		}
	};
	VerifyNodeTree(sceneLock->GetChildren(), expectedData);
}

TEST(ParserTests, CreateAnnotationCategoryParserTest)
{
	const std::string response = R"({"data":{"createOrUpdateCategory":{"id":"c61e574a-2733-4ebf-97a6-e9c8459ed2be","name":"audio","priority":2,"values":[{"color":"#00beef","id":"bc59305f-8dff-40fd-bb60-6cd3a8d0539d","value":"AudioAnnotation1"},{"color":"#00cafe","id":"0861cbb8-b09d-4a58-bbab-3f954c45f1fe","value":"AudioAnnotation2"},{"color":"#00babe","id":"094e1daf-24a6-4c22-9abc-2eb31635abee","value":"AudioAnnotation3"}]}}})";

	auto parser = Parser::CreateAnnotationCategoryParser::Create();
	auto result = parser->Parse(response);

	ASSERT_NE(result, nullptr);
	ASSERT_EQ(result->GetChildren().size(), 1);

	const auto &categoryNode = result->GetChildren()[0];
	ASSERT_EQ(categoryNode->GetType(), Model::NodeType::AnnotationCategory);
	EXPECT_EQ(categoryNode->GetId(), Base::Uuid("c61e574a-2733-4ebf-97a6-e9c8459ed2be"));
	EXPECT_EQ(categoryNode->GetName(), "audio");

	auto *category = static_cast<Model::AnnotationCategoryNode *>(categoryNode.get());
	EXPECT_EQ(category->GetPriority(), 2);

	// Verify values (CategoryValueNode children)
	const auto &values = categoryNode->GetChildren();
	ASSERT_EQ(values.size(), 3);

	auto *value1 = static_cast<Model::CategoryValueNode *>(values[0].get());
	EXPECT_EQ(value1->GetId(), Base::Uuid("bc59305f-8dff-40fd-bb60-6cd3a8d0539d"));
	EXPECT_EQ(value1->GetValue(), "AudioAnnotation1");
	EXPECT_EQ(value1->GetColor(), "#00beef");

	auto *value2 = static_cast<Model::CategoryValueNode *>(values[1].get());
	EXPECT_EQ(value2->GetId(), Base::Uuid("0861cbb8-b09d-4a58-bbab-3f954c45f1fe"));
	EXPECT_EQ(value2->GetValue(), "AudioAnnotation2");
	EXPECT_EQ(value2->GetColor(), "#00cafe");

	auto *value3 = static_cast<Model::CategoryValueNode *>(values[2].get());
	EXPECT_EQ(value3->GetId(), Base::Uuid("094e1daf-24a6-4c22-9abc-2eb31635abee"));
	EXPECT_EQ(value3->GetValue(), "AudioAnnotation3");
	EXPECT_EQ(value3->GetColor(), "#00babe");
}

TEST(ParserTests, CreateAnnotationCategoryParserErrorTest)
{
	const std::string response = R"(
	{
		"data": {
			"createOrUpdateCategory": {
				"__typename": "ErrorOperationNotAllowedOutput",
				"message": "[Error:403] User does not have permission to create annotation category"
			}
		}
	}
	)";

	auto parser = Parser::CreateAnnotationCategoryParser::Create();
	auto result = parser->Parse(response);

	ASSERT_NE(result, nullptr);
	ASSERT_EQ(result->GetType(), Model::NodeType::Error);
	const auto errorNode = dynamic_cast<Model::ErrorNode *>(result.get());
	ASSERT_NE(errorNode, nullptr);
	EXPECT_FALSE(errorNode->GetMessage().empty());
}

TEST(ParserTests, CreateAnnotationCategoryParserMalformedDataTest)
{
	const std::string response = R"(garbage)";

	auto parser = Parser::CreateAnnotationCategoryParser::Create();
	auto result = parser->Parse(response);

	ASSERT_NE(result, nullptr);
	ASSERT_EQ(result->GetType(), Model::NodeType::Error);
	const auto errorNode = dynamic_cast<Model::ErrorNode *>(result.get());
	ASSERT_NE(errorNode, nullptr);
	EXPECT_FALSE(errorNode->GetMessage().empty());
}

TEST(ParserTests, CreateAnnotationCategoryParserErrorsFieldTest)
{
	const std::string response = R"({"errors":{"message": "Category creation failed"}})";

	auto parser = Parser::CreateAnnotationCategoryParser::Create();
	auto result = parser->Parse(response);

	ASSERT_NE(result, nullptr);
	ASSERT_EQ(result->GetType(), Model::NodeType::Error);
	const auto errorNode = dynamic_cast<Model::ErrorNode *>(result.get());
	ASSERT_NE(errorNode, nullptr);
	EXPECT_EQ(errorNode->GetMessage(), "Category creation failed");
}

TEST(ParserTests, CreateAnnotationLabelParserTest)
{
	const std::string response = R"({"data":{"createOrUpdateLabel":{"id":"756b6e1d-77f9-40e5-b9f0-3c6244f3ffa1","name":"video","priority":1}}})";

	auto parser = Parser::CreateAnnotationLabelParser::Create();
	auto result = parser->Parse(response);

	ASSERT_NE(result, nullptr);
	ASSERT_EQ(result->GetChildren().size(), 1);

	const auto &labelNode = result->GetChildren()[0];
	ASSERT_EQ(labelNode->GetType(), Model::NodeType::AnnotationLabel);
	EXPECT_EQ(labelNode->GetId(), Base::Uuid("756b6e1d-77f9-40e5-b9f0-3c6244f3ffa1"));
	EXPECT_EQ(labelNode->GetName(), "video");

	auto *label = static_cast<Model::AnnotationLabelNode *>(labelNode.get());
	EXPECT_EQ(label->GetPriority(), 1);

	// Labels should have no children (no values)
	EXPECT_EQ(labelNode->GetChildren().size(), 0);
}

TEST(ParserTests, CreateAnnotationLabelParserErrorTest)
{
	const std::string response = R"(
	{
		"data": {
			"createOrUpdateLabel": {
				"__typename": "ErrorOperationNotAllowedOutput",
				"message": "[Error:403] User does not have permission to create annotation label"
			}
		}
	}
	)";

	auto parser = Parser::CreateAnnotationLabelParser::Create();
	auto result = parser->Parse(response);

	ASSERT_NE(result, nullptr);
	ASSERT_EQ(result->GetType(), Model::NodeType::Error);
	const auto errorNode = dynamic_cast<Model::ErrorNode *>(result.get());
	ASSERT_NE(errorNode, nullptr);
	EXPECT_FALSE(errorNode->GetMessage().empty());
}

TEST(ParserTests, CreateAnnotationLabelParserMalformedDataTest)
{
	const std::string response = R"(garbage)";

	auto parser = Parser::CreateAnnotationLabelParser::Create();
	auto result = parser->Parse(response);

	ASSERT_NE(result, nullptr);
	ASSERT_EQ(result->GetType(), Model::NodeType::Error);
	const auto errorNode = dynamic_cast<Model::ErrorNode *>(result.get());
	ASSERT_NE(errorNode, nullptr);
	EXPECT_FALSE(errorNode->GetMessage().empty());
}

TEST(ParserTests, CreateAnnotationLabelParserErrorsFieldTest)
{
	const std::string response = R"({"errors":{"message": "Label creation failed"}})";

	auto parser = Parser::CreateAnnotationLabelParser::Create();
	auto result = parser->Parse(response);

	ASSERT_NE(result, nullptr);
	ASSERT_EQ(result->GetType(), Model::NodeType::Error);
	const auto errorNode = dynamic_cast<Model::ErrorNode *>(result.get());
	ASSERT_NE(errorNode, nullptr);
	EXPECT_EQ(errorNode->GetMessage(), "Label creation failed");
}

TEST(ParserTests, AnnotationCategoriesQueryParserTest)
{
	const std::string response = R"({"data":{"annotationCategories":{"__typename":"AnnotationCategoriesOutput","categories":[{"id":"19300f65-97b3-4005-916d-3710a5e1d0c8","name":"audio","priority":2,"values":[{"color":"#00beef","id":"6833495e-e61c-46c6-b1d0-ab773610fc70","value":"AudioAnnotation1"},{"color":"#00cafe","id":"07e4b692-a8f7-451e-b8d9-d829c7b3bef9","value":"AudioAnnotation2"},{"color":"#00babe","id":"3273e4f6-88d4-47d0-a325-fad1a80b2379","value":"AudioAnnotation3"}]},{"id":"f8e671d3-a866-44c7-8289-228494852fc2","name":"note","priority":3},{"id":"932beddb-530b-4dd5-94e4-12b42d3a850d","name":"photo","priority":2},{"id":"cf9f9f6a-f34c-4a69-ae61-3aba259ab357","name":"video","priority":1,"values":[{"color":"#00dead","id":"e13ec031-3529-41bf-bbac-aacaa00b45f3","value":"VideoAnnotation1"},{"color":"#00face","id":"d5662e41-e998-43e0-921d-4ee737e5efb4","value":"VideoAnnotation2"},{"color":"#00babe","id":"ca21fd45-75cd-4678-aa7c-d290625a35b2","value":"VideoAnnotation3"}]}]}}})";

	auto parser = Parser::AnnotationCategoriesQueryParser::Create();
	auto result = parser->Parse(response);

	ASSERT_NE(result, nullptr);
	ASSERT_EQ(result->GetType(), Model::NodeType::AnnotationCategoriesContainer);

	// Should have 4 children (2 categories with values, 2 labels without values)
	const auto &children = result->GetChildren();
	ASSERT_EQ(children.size(), 4);

	// First child: "audio" category with 3 values
	auto *audioCategory = static_cast<Model::AnnotationCategoryNode *>(children[0].get());
	ASSERT_EQ(audioCategory->GetType(), Model::NodeType::AnnotationCategory);
	EXPECT_EQ(audioCategory->GetId(), Base::Uuid("19300f65-97b3-4005-916d-3710a5e1d0c8"));
	EXPECT_EQ(audioCategory->GetName(), "audio");
	EXPECT_EQ(audioCategory->GetPriority(), 2);
	ASSERT_EQ(audioCategory->GetChildren().size(), 3);

	auto *audioValue1 = static_cast<Model::CategoryValueNode *>(audioCategory->GetChildren()[0].get());
	EXPECT_EQ(audioValue1->GetId(), Base::Uuid("6833495e-e61c-46c6-b1d0-ab773610fc70"));
	EXPECT_EQ(audioValue1->GetValue(), "AudioAnnotation1");
	EXPECT_EQ(audioValue1->GetColor(), "#00beef");

	// Second child: "note" label (no values)
	auto *noteLabel = static_cast<Model::AnnotationLabelNode *>(children[1].get());
	ASSERT_EQ(noteLabel->GetType(), Model::NodeType::AnnotationLabel);
	EXPECT_EQ(noteLabel->GetId(), Base::Uuid("f8e671d3-a866-44c7-8289-228494852fc2"));
	EXPECT_EQ(noteLabel->GetName(), "note");
	EXPECT_EQ(noteLabel->GetPriority(), 3);
	EXPECT_EQ(noteLabel->GetChildren().size(), 0);

	// Third child: "photo" label (no values)
	auto *photoLabel = static_cast<Model::AnnotationLabelNode *>(children[2].get());
	ASSERT_EQ(photoLabel->GetType(), Model::NodeType::AnnotationLabel);
	EXPECT_EQ(photoLabel->GetId(), Base::Uuid("932beddb-530b-4dd5-94e4-12b42d3a850d"));
	EXPECT_EQ(photoLabel->GetName(), "photo");
	EXPECT_EQ(photoLabel->GetPriority(), 2);
	EXPECT_EQ(photoLabel->GetChildren().size(), 0);

	// Fourth child: "video" category with 3 values
	auto *videoCategory = static_cast<Model::AnnotationCategoryNode *>(children[3].get());
	ASSERT_EQ(videoCategory->GetType(), Model::NodeType::AnnotationCategory);
	EXPECT_EQ(videoCategory->GetId(), Base::Uuid("cf9f9f6a-f34c-4a69-ae61-3aba259ab357"));
	EXPECT_EQ(videoCategory->GetName(), "video");
	EXPECT_EQ(videoCategory->GetPriority(), 1);
	ASSERT_EQ(videoCategory->GetChildren().size(), 3);

	auto *videoValue1 = static_cast<Model::CategoryValueNode *>(videoCategory->GetChildren()[0].get());
	EXPECT_EQ(videoValue1->GetId(), Base::Uuid("e13ec031-3529-41bf-bbac-aacaa00b45f3"));
	EXPECT_EQ(videoValue1->GetValue(), "VideoAnnotation1");
	EXPECT_EQ(videoValue1->GetColor(), "#00dead");
}

TEST(ParserTests, AnnotationCategoriesQueryParserEmptyTest)
{
	const std::string response = R"({"data":{"annotationCategories":{"__typename":"AnnotationCategoriesOutput","categories":[]}}})";

	auto parser = Parser::AnnotationCategoriesQueryParser::Create();
	auto result = parser->Parse(response);

	ASSERT_NE(result, nullptr);
	ASSERT_EQ(result->GetType(), Model::NodeType::AnnotationCategoriesContainer);
	EXPECT_EQ(result->GetChildren().size(), 0);
}

TEST(ParserTests, AnnotationCategoriesQueryParserErrorTest)
{
	const std::string response = R"(
	{
		"data": {
			"annotationCategories": {
				"__typename": "ErrorOperationNotAllowedOutput",
				"message": "[Error:403] User does not have permission to query annotation categories"
			}
		}
	}
	)";

	auto parser = Parser::AnnotationCategoriesQueryParser::Create();
	auto result = parser->Parse(response);

	ASSERT_NE(result, nullptr);
	ASSERT_EQ(result->GetType(), Model::NodeType::Error);
	const auto errorNode = dynamic_cast<Model::ErrorNode *>(result.get());
	ASSERT_NE(errorNode, nullptr);
	EXPECT_FALSE(errorNode->GetMessage().empty());
}

TEST(ParserTests, AnnotationCategoriesQueryParserMalformedDataTest)
{
	const std::string response = R"(garbage)";

	auto parser = Parser::AnnotationCategoriesQueryParser::Create();
	auto result = parser->Parse(response);

	ASSERT_NE(result, nullptr);
	ASSERT_EQ(result->GetType(), Model::NodeType::Error);
	const auto errorNode = dynamic_cast<Model::ErrorNode *>(result.get());
	ASSERT_NE(errorNode, nullptr);
	EXPECT_FALSE(errorNode->GetMessage().empty());
}

TEST(ParserTests, AnnotationCategoriesQueryParserErrorsFieldTest)
{
	const std::string response = R"({"errors":{"message": "Failed to fetch annotation categories"}})";

	auto parser = Parser::AnnotationCategoriesQueryParser::Create();
	auto result = parser->Parse(response);

	ASSERT_NE(result, nullptr);
	ASSERT_EQ(result->GetType(), Model::NodeType::Error);
	const auto errorNode = dynamic_cast<Model::ErrorNode *>(result.get());
	ASSERT_NE(errorNode, nullptr);
	EXPECT_EQ(errorNode->GetMessage(), "Failed to fetch annotation categories");
}

TEST(ParserTests, LabelAnnotationOutputParserFullDataTest)
{
	const std::string jsonString = R"({
		"id": "fe6a0d7a-8cae-42c3-a7e8-eac66363a257",
		"originalId": "ab123456-7890-abcd-ef01-234567890abc",
		"modifiedAt": "2026-02-18T07:04:49.163Z",
		"categories": [
			{
				"categoryId": "d92736ff-71b1-4d1f-aea4-d26f22b797e9",
				"categoryName": "IssueType",
				"color": "#ff0000",
				"priority": 1,
				"value": "Critical"
			},
			{
				"categoryId": "28f54690-bdf1-42f8-b472-acf4f0ca0c6d",
				"categoryName": "Notes",
				"color": null,
				"priority": 3,
				"value": "Needs attention"
			}
		],
		"createdAt": "2026-02-18T07:04:49.163Z",
		"createdBy": { "id": "aaf9a32f-d526-4983-b94f-2d560ee64c89" },
		"customDocuments": { "contents": [] },
		"data": {
			"lookAt": {
				"pitch": 25,
				"distance": 50,
				"ref": { "x": 50, "y": 60, "z": 70 },
				"roll": 10.5,
				"yaw": 135
			},
			"position": { "x": 100.5, "y": 200.75, "z": 300.25 }
		},
		"description": "Test annotation description.",
		"files": [
			{
				"fileName": "report.pdf",
				"id": "ddc0acf9-b79c-4228-bc6c-0da604d93c37",
				"originalId": "aabb0011-2233-4455-6677-8899aabbccdd",
				"mediaType": "application/pdf",
				"path": "/downloads/report.pdf",
				"uploadUrl": "https://example.com/upload/report.pdf",
				"visualizablePath": "/visualize/report.pdf"
			},
			{
				"fileName": "data.csv",
				"id": "39689288-ca32-43b6-ac9a-dc21f30a3fad",
				"originalId": "ccdd0011-2233-4455-6677-8899aabbccdd",
				"mediaType": "text/csv",
				"path": "/downloads/data.csv",
				"uploadUrl": "https://example.com/upload/data.csv",
				"visualizablePath": null
			}
		],
		"links": [
			{ "link": "https://www.example.com/doc1" },
			{ "link": "https://support.example.com/article/123" }
		],
		"modifiedBy": { "id": "aaf9a32f-d526-4983-b94f-2d560ee64c89" },
		"thumbnailPath": "/thumbnails/thumb.jpg",
		"title": "Full Annotation Test"
	})";

	auto jsonObject = nlohmann::json::parse(jsonString);
	auto node = Model::LabelAnnotationNode::Create();
	auto parser = Parser::LabelAnnotationOutputParser::Create();
	parser->Parse(jsonObject, *node);

	// Verify ID and type
	EXPECT_EQ(node->GetId(), Base::Uuid("fe6a0d7a-8cae-42c3-a7e8-eac66363a257"));
	EXPECT_EQ(node->GetOriginalId(), Base::Uuid("ab123456-7890-abcd-ef01-234567890abc"));
	EXPECT_EQ(node->GetType(), Model::NodeType::LabelAnnotation);

	// Verify common fields
	EXPECT_EQ(node->GetTitle(), "Full Annotation Test");
	EXPECT_EQ(node->GetDescription(), "Test annotation description.");
	EXPECT_EQ(node->GetThumbnailPath(), "/thumbnails/thumb.jpg");

	// Verify position (label-specific)
	EXPECT_DOUBLE_EQ(node->GetPosition().x, 100.5);
	EXPECT_DOUBLE_EQ(node->GetPosition().y, 200.75);
	EXPECT_DOUBLE_EQ(node->GetPosition().z, 300.25);

	// Verify lookAt
	const auto &lookAt = node->GetLookAt();
	EXPECT_DOUBLE_EQ(lookAt.pitch, 25.0);
	EXPECT_DOUBLE_EQ(lookAt.distance, 50.0);
	EXPECT_DOUBLE_EQ(lookAt.roll, 10.5);
	EXPECT_DOUBLE_EQ(lookAt.yaw, 135.0);
	EXPECT_DOUBLE_EQ(lookAt.ref.x, 50.0);
	EXPECT_DOUBLE_EQ(lookAt.ref.y, 60.0);
	EXPECT_DOUBLE_EQ(lookAt.ref.z, 70.0);

	// Verify files
	ASSERT_EQ(node->GetFiles().size(), 2);
	EXPECT_EQ(node->GetFiles()[0].fileName, "report.pdf");
	EXPECT_EQ(node->GetFiles()[0].id.ToString(), "ddc0acf9-b79c-4228-bc6c-0da604d93c37");
	EXPECT_EQ(node->GetFiles()[0].originalId.ToString(), "aabb0011-2233-4455-6677-8899aabbccdd");
	EXPECT_EQ(node->GetFiles()[0].mediaType, "application/pdf");
	EXPECT_EQ(node->GetFiles()[0].path, "/downloads/report.pdf");
	EXPECT_EQ(node->GetFiles()[0].uploadUrl, "https://example.com/upload/report.pdf");
	EXPECT_EQ(node->GetFiles()[0].visualizablePath, "/visualize/report.pdf");
	EXPECT_EQ(node->GetFiles()[1].fileName, "data.csv");
	EXPECT_EQ(node->GetFiles()[1].id.ToString(), "39689288-ca32-43b6-ac9a-dc21f30a3fad");
	EXPECT_EQ(node->GetFiles()[1].originalId.ToString(), "ccdd0011-2233-4455-6677-8899aabbccdd");
	EXPECT_EQ(node->GetFiles()[1].mediaType, "text/csv");
	EXPECT_EQ(node->GetFiles()[1].visualizablePath, "");

	// Verify links
	ASSERT_EQ(node->GetLinks().size(), 2);
	EXPECT_EQ(node->GetLinks()[0].link, "https://www.example.com/doc1");
	EXPECT_EQ(node->GetLinks()[1].link, "https://support.example.com/article/123");

	// Verify categories
	ASSERT_EQ(node->GetCategories().size(), 2);
	EXPECT_EQ(node->GetCategories()[0].categoryId.ToString(), "d92736ff-71b1-4d1f-aea4-d26f22b797e9");
	EXPECT_EQ(node->GetCategories()[0].categoryName, "IssueType");
	EXPECT_EQ(node->GetCategories()[0].color, "#ff0000");
	EXPECT_EQ(node->GetCategories()[0].priority, 1);
	EXPECT_EQ(node->GetCategories()[0].value, "Critical");
	EXPECT_EQ(node->GetCategories()[1].categoryId.ToString(), "28f54690-bdf1-42f8-b472-acf4f0ca0c6d");
	EXPECT_EQ(node->GetCategories()[1].categoryName, "Notes");
	EXPECT_EQ(node->GetCategories()[1].color, "");
	EXPECT_EQ(node->GetCategories()[1].priority, 3);
	EXPECT_EQ(node->GetCategories()[1].value, "Needs attention");
}

TEST(ParserTests, LabelAnnotationOutputParserMinimalDataTest)
{
	const std::string jsonString = R"({
		"id": "aaaa1111-2222-3333-4444-555566667777",
		"title": "Minimal Annotation",
		"data": {
			"lookAt": {
				"pitch": 0,
				"distance": 1,
				"ref": { "x": 0, "y": 0, "z": 0 },
				"roll": 0,
				"yaw": 0
			},
			"position": { "x": 0, "y": 0, "z": 0 }
		}
	})";

	auto jsonObject = nlohmann::json::parse(jsonString);
	auto node = Model::LabelAnnotationNode::Create();
	auto parser = Parser::LabelAnnotationOutputParser::Create();
	parser->Parse(jsonObject, *node);

	EXPECT_EQ(node->GetId(), Base::Uuid("aaaa1111-2222-3333-4444-555566667777"));
	EXPECT_EQ(node->GetTitle(), "Minimal Annotation");
	EXPECT_EQ(node->GetDescription(), "");
	EXPECT_EQ(node->GetThumbnailPath(), "");
	EXPECT_TRUE(node->GetFiles().empty());
	EXPECT_TRUE(node->GetLinks().empty());
	EXPECT_TRUE(node->GetCategories().empty());
	EXPECT_DOUBLE_EQ(node->GetPosition().x, 0.0);
	EXPECT_DOUBLE_EQ(node->GetPosition().y, 0.0);
	EXPECT_DOUBLE_EQ(node->GetPosition().z, 0.0);
}

TEST(ParserTests, LabelAnnotationOutputParserMissingIdThrowsTest)
{
	const std::string jsonString = R"({
		"title": "No ID Annotation",
		"data": {
			"lookAt": {
				"pitch": 0,
				"distance": 1,
				"ref": { "x": 0, "y": 0, "z": 0 },
				"roll": 0,
				"yaw": 0
			},
			"position": { "x": 1, "y": 2, "z": 3 }
		}
	})";

	auto jsonObject = nlohmann::json::parse(jsonString);
	auto node = Model::LabelAnnotationNode::Create();
	auto parser = Parser::LabelAnnotationOutputParser::Create();
	EXPECT_THROW(parser->Parse(jsonObject, *node), std::runtime_error);
}

TEST(ParserTests, LabelAnnotationOutputParserMissingFileIdThrowsTest)
{
	const std::string jsonString = R"({
		"id": "bbbb1111-2222-3333-4444-555566667777",
		"title": "Bad File Annotation",
		"data": {
			"lookAt": {
				"pitch": 0,
				"distance": 1,
				"ref": { "x": 0, "y": 0, "z": 0 },
				"roll": 0,
				"yaw": 0
			},
			"position": { "x": 1, "y": 2, "z": 3 }
		},
		"files": [
			{ "fileName": "orphan.pdf", "path": "/downloads/orphan.pdf" }
		]
	})";

	auto jsonObject = nlohmann::json::parse(jsonString);
	auto node = Model::LabelAnnotationNode::Create();
	auto parser = Parser::LabelAnnotationOutputParser::Create();
	EXPECT_THROW(parser->Parse(jsonObject, *node), std::runtime_error);
}

TEST(ParserTests, LabelAnnotationOutputParserMissingCategoryIdThrowsTest)
{
	const std::string jsonString = R"({
		"id": "cccc1111-2222-3333-4444-555566667777",
		"title": "Bad Category Annotation",
		"data": {
			"lookAt": {
				"pitch": 0,
				"distance": 1,
				"ref": { "x": 0, "y": 0, "z": 0 },
				"roll": 0,
				"yaw": 0
			},
			"position": { "x": 1, "y": 2, "z": 3 }
		},
		"categories": [
			{ "categoryName": "NoCategoryId", "value": "test" }
		]
	})";

	auto jsonObject = nlohmann::json::parse(jsonString);
	auto node = Model::LabelAnnotationNode::Create();
	auto parser = Parser::LabelAnnotationOutputParser::Create();
	EXPECT_THROW(parser->Parse(jsonObject, *node), std::runtime_error);
}

TEST(ParserTests, LabelAnnotationOutputParserMalformedLookAtThrowsTest)
{
	const std::string jsonString = R"({
		"id": "dddd1111-2222-3333-4444-555566667777",
		"title": "Bad LookAt Annotation",
		"data": {
			"lookAt": {
				"pitch": 25
			},
			"position": { "x": 1, "y": 2, "z": 3 }
		}
	})";

	auto jsonObject = nlohmann::json::parse(jsonString);
	auto node = Model::LabelAnnotationNode::Create();
	auto parser = Parser::LabelAnnotationOutputParser::Create();
	EXPECT_THROW(parser->Parse(jsonObject, *node), std::runtime_error);
}

TEST(ParserTests, LabelAnnotationOutputParserEmptyJsonObjectTest)
{
	auto jsonObject = nlohmann::json::object();
	auto node = Model::LabelAnnotationNode::Create();
	auto parser = Parser::LabelAnnotationOutputParser::Create();
	EXPECT_THROW(parser->Parse(jsonObject, *node), std::runtime_error);
}

TEST(ParserTests, LabelAnnotationOutputParserNoPositionTest)
{
	const std::string jsonString = R"({
		"id": "eeee1111-2222-3333-4444-555566667777",
		"title": "No Position Annotation",
		"data": {
			"lookAt": {
				"pitch": 10,
				"distance": 20,
				"ref": { "x": 1, "y": 2, "z": 3 },
				"roll": 5,
				"yaw": 45
			}
		}
	})";

	auto jsonObject = nlohmann::json::parse(jsonString);
	auto node = Model::LabelAnnotationNode::Create();
	auto parser = Parser::LabelAnnotationOutputParser::Create();
	parser->Parse(jsonObject, *node);

	EXPECT_EQ(node->GetId(), Base::Uuid("eeee1111-2222-3333-4444-555566667777"));
	EXPECT_EQ(node->GetTitle(), "No Position Annotation");
	EXPECT_DOUBLE_EQ(node->GetPosition().x, 0.0);
	EXPECT_DOUBLE_EQ(node->GetPosition().y, 0.0);
	EXPECT_DOUBLE_EQ(node->GetPosition().z, 0.0);
}

TEST(ParserTests, LabelAnnotationOutputParserNullThumbnailTest)
{
	const std::string jsonString = R"({
		"id": "ffff1111-2222-3333-4444-555566667777",
		"title": "Null Thumbnail",
		"thumbnailPath": null,
		"data": {
			"lookAt": {
				"pitch": 0,
				"distance": 1,
				"ref": { "x": 0, "y": 0, "z": 0 },
				"roll": 0,
				"yaw": 0
			},
			"position": { "x": 0, "y": 0, "z": 0 }
		}
	})";

	auto jsonObject = nlohmann::json::parse(jsonString);
	auto node = Model::LabelAnnotationNode::Create();
	auto parser = Parser::LabelAnnotationOutputParser::Create();
	parser->Parse(jsonObject, *node);

	EXPECT_EQ(node->GetThumbnailPath(), "");
}

TEST(ParserTests, LabelAnnotationOutputParserNullCategoryColorTest)
{
	const std::string jsonString = R"({
		"id": "aabb1111-2222-3333-4444-555566667777",
		"title": "Null Color Category",
		"data": {
			"lookAt": {
				"pitch": 0,
				"distance": 1,
				"ref": { "x": 0, "y": 0, "z": 0 },
				"roll": 0,
				"yaw": 0
			},
			"position": { "x": 0, "y": 0, "z": 0 }
		},
		"categories": [
			{
				"categoryId": "11112222-3333-4444-5555-666677778888",
				"categoryName": "Label",
				"color": null,
				"priority": 1,
				"value": "Some Value"
			}
		]
	})";

	auto jsonObject = nlohmann::json::parse(jsonString);
	auto node = Model::LabelAnnotationNode::Create();
	auto parser = Parser::LabelAnnotationOutputParser::Create();
	parser->Parse(jsonObject, *node);

	ASSERT_EQ(node->GetCategories().size(), 1);
	EXPECT_EQ(node->GetCategories()[0].color, "");
	EXPECT_EQ(node->GetCategories()[0].categoryName, "Label");
	EXPECT_EQ(node->GetCategories()[0].value, "Some Value");
}

// ============================================================
// MeasurementAnnotationOutputParser Tests
// ============================================================

TEST(ParserTests, MeasurementAnnotationOutputParserFullDataTest)
{
	const std::string jsonString = R"({
		"id": "9c33e3cf-0bb0-4007-83ab-7f903c32e388",
		"originalId": "11223344-aabb-ccdd-eeff-001122334455",
		"modifiedAt": "2026-02-23T12:56:46.996Z",
		"categories": [
			{
				"categoryId": "d92736ff-71b1-4d1f-aea4-d26f22b797e9",
				"categoryName": "Accuracy",
				"color": "#00ff00",
				"priority": 2,
				"value": "High"
			}
		],
		"createdAt": "2026-02-23T12:56:46.996Z",
		"createdBy": { "id": "aaf9a32f-d526-4983-b94f-2d560ee64c89" },
		"customDocuments": { "contents": [] },
		"data": {
			"lookAt": {
				"pitch": 15,
				"distance": 5,
				"ref": { "x": 1, "y": 2, "z": 3 },
				"roll": 0,
				"yaw": 45
			},
			"measurementType": "AREA",
			"points": [
				{ "x": 10, "y": 20, "z": 30 },
				{ "x": 40, "y": 50, "z": 60 },
				{ "x": 70, "y": 80, "z": 90 }
			]
		},
		"description": "Distance measurement from point A to point B",
		"files": [
			{
				"fileName": "measurement_data.csv",
				"id": "50b50315-50c8-47a8-912f-d91b1c8fda17",
				"originalId": "eeff0011-2233-4455-6677-8899aabbccdd",
				"mediaType": "text/csv",
				"path": "/downloads/measurement_data.csv",
				"uploadUrl": "https://example.com/upload/measurement.csv",
				"visualizablePath": "/visualize/measurement_data.csv"
			}
		],
		"links": [
			{ "link": "https://www.example.com/measurements" }
		],
		"modifiedBy": { "id": "aaf9a32f-d526-4983-b94f-2d560ee64c89" },
		"thumbnailPath": "/thumbnails/measurement.jpg",
		"title": "Measurement Annotation 1"
	})";

	auto jsonObject = nlohmann::json::parse(jsonString);
	auto node = Model::MeasurementAnnotationNode::Create();
	auto parser = Parser::MeasurementAnnotationOutputParser::Create();
	parser->Parse(jsonObject, *node);

	// Verify ID and type
	EXPECT_EQ(node->GetId(), Base::Uuid("9c33e3cf-0bb0-4007-83ab-7f903c32e388"));
	EXPECT_EQ(node->GetOriginalId(), Base::Uuid("11223344-aabb-ccdd-eeff-001122334455"));
	EXPECT_EQ(node->GetType(), Model::NodeType::MeasurementAnnotation);

	// Verify common fields
	EXPECT_EQ(node->GetTitle(), "Measurement Annotation 1");
	EXPECT_EQ(node->GetDescription(), "Distance measurement from point A to point B");
	EXPECT_EQ(node->GetThumbnailPath(), "/thumbnails/measurement.jpg");

	// Verify measurement-specific: points
	ASSERT_EQ(node->GetPoints().size(), 3);
	EXPECT_DOUBLE_EQ(node->GetPoints()[0].x, 10.0);
	EXPECT_DOUBLE_EQ(node->GetPoints()[0].y, 20.0);
	EXPECT_DOUBLE_EQ(node->GetPoints()[0].z, 30.0);
	EXPECT_DOUBLE_EQ(node->GetPoints()[1].x, 40.0);
	EXPECT_DOUBLE_EQ(node->GetPoints()[1].y, 50.0);
	EXPECT_DOUBLE_EQ(node->GetPoints()[1].z, 60.0);
	EXPECT_DOUBLE_EQ(node->GetPoints()[2].x, 70.0);
	EXPECT_DOUBLE_EQ(node->GetPoints()[2].y, 80.0);
	EXPECT_DOUBLE_EQ(node->GetPoints()[2].z, 90.0);

	// Verify measurement type
	EXPECT_EQ(node->GetMeasurementType(), "AREA");

	// Verify lookAt
	const auto &lookAt = node->GetLookAt();
	EXPECT_DOUBLE_EQ(lookAt.pitch, 15.0);
	EXPECT_DOUBLE_EQ(lookAt.distance, 5.0);
	EXPECT_DOUBLE_EQ(lookAt.roll, 0.0);
	EXPECT_DOUBLE_EQ(lookAt.yaw, 45.0);
	EXPECT_DOUBLE_EQ(lookAt.ref.x, 1.0);
	EXPECT_DOUBLE_EQ(lookAt.ref.y, 2.0);
	EXPECT_DOUBLE_EQ(lookAt.ref.z, 3.0);

	// Verify files
	ASSERT_EQ(node->GetFiles().size(), 1);
	EXPECT_EQ(node->GetFiles()[0].fileName, "measurement_data.csv");
	EXPECT_EQ(node->GetFiles()[0].id.ToString(), "50b50315-50c8-47a8-912f-d91b1c8fda17");
	EXPECT_EQ(node->GetFiles()[0].originalId.ToString(), "eeff0011-2233-4455-6677-8899aabbccdd");
	EXPECT_EQ(node->GetFiles()[0].mediaType, "text/csv");
	EXPECT_EQ(node->GetFiles()[0].visualizablePath, "/visualize/measurement_data.csv");

	// Verify links
	ASSERT_EQ(node->GetLinks().size(), 1);
	EXPECT_EQ(node->GetLinks()[0].link, "https://www.example.com/measurements");

	// Verify categories
	ASSERT_EQ(node->GetCategories().size(), 1);
	EXPECT_EQ(node->GetCategories()[0].categoryId.ToString(), "d92736ff-71b1-4d1f-aea4-d26f22b797e9");
	EXPECT_EQ(node->GetCategories()[0].categoryName, "Accuracy");
	EXPECT_EQ(node->GetCategories()[0].color, "#00ff00");
	EXPECT_EQ(node->GetCategories()[0].priority, 2);
	EXPECT_EQ(node->GetCategories()[0].value, "High");
}

TEST(ParserTests, MeasurementAnnotationOutputParserMinimalDataTest)
{
	const std::string jsonString = R"({
		"id": "aaaa2222-3333-4444-5555-666677778888",
		"title": "Minimal Measurement",
		"data": {
			"lookAt": {
				"pitch": 0,
				"distance": 1,
				"ref": { "x": 0, "y": 0, "z": 0 },
				"roll": 0,
				"yaw": 0
			},
			"points": [
				{ "x": 5, "y": 10, "z": 15 }
			],
			"measurementType": "DISTANCE"
		}
	})";

	auto jsonObject = nlohmann::json::parse(jsonString);
	auto node = Model::MeasurementAnnotationNode::Create();
	auto parser = Parser::MeasurementAnnotationOutputParser::Create();
	parser->Parse(jsonObject, *node);

	EXPECT_EQ(node->GetId(), Base::Uuid("aaaa2222-3333-4444-5555-666677778888"));
	EXPECT_EQ(node->GetTitle(), "Minimal Measurement");
	EXPECT_EQ(node->GetDescription(), "");
	EXPECT_TRUE(node->GetFiles().empty());
	EXPECT_TRUE(node->GetLinks().empty());
	EXPECT_TRUE(node->GetCategories().empty());
	ASSERT_EQ(node->GetPoints().size(), 1);
	EXPECT_DOUBLE_EQ(node->GetPoints()[0].x, 5.0);
	EXPECT_DOUBLE_EQ(node->GetPoints()[0].y, 10.0);
	EXPECT_DOUBLE_EQ(node->GetPoints()[0].z, 15.0);
	EXPECT_EQ(node->GetMeasurementType(), "DISTANCE");
}

TEST(ParserTests, MeasurementAnnotationOutputParserMissingIdThrowsTest)
{
	const std::string jsonString = R"({
		"title": "No ID",
		"data": {
			"lookAt": { "pitch": 0, "distance": 1, "ref": { "x": 0, "y": 0, "z": 0 }, "roll": 0, "yaw": 0 },
			"points": [{ "x": 1, "y": 2, "z": 3 }],
			"measurementType": "DISTANCE"
		}
	})";

	auto jsonObject = nlohmann::json::parse(jsonString);
	auto node = Model::MeasurementAnnotationNode::Create();
	auto parser = Parser::MeasurementAnnotationOutputParser::Create();
	EXPECT_THROW(parser->Parse(jsonObject, *node), std::runtime_error);
}

TEST(ParserTests, MeasurementAnnotationOutputParserMissingFileIdThrowsTest)
{
	const std::string jsonString = R"({
		"id": "bbbb2222-3333-4444-5555-666677778888",
		"title": "Bad File",
		"data": {
			"lookAt": { "pitch": 0, "distance": 1, "ref": { "x": 0, "y": 0, "z": 0 }, "roll": 0, "yaw": 0 },
			"points": [{ "x": 1, "y": 2, "z": 3 }],
			"measurementType": "DISTANCE"
		},
		"files": [{ "fileName": "orphan.csv" }]
	})";

	auto jsonObject = nlohmann::json::parse(jsonString);
	auto node = Model::MeasurementAnnotationNode::Create();
	auto parser = Parser::MeasurementAnnotationOutputParser::Create();
	EXPECT_THROW(parser->Parse(jsonObject, *node), std::runtime_error);
}

TEST(ParserTests, MeasurementAnnotationOutputParserMissingCategoryIdThrowsTest)
{
	const std::string jsonString = R"({
		"id": "cccc2222-3333-4444-5555-666677778888",
		"title": "Bad Category",
		"data": {
			"lookAt": { "pitch": 0, "distance": 1, "ref": { "x": 0, "y": 0, "z": 0 }, "roll": 0, "yaw": 0 },
			"points": [{ "x": 1, "y": 2, "z": 3 }],
			"measurementType": "DISTANCE"
		},
		"categories": [{ "categoryName": "NoCategoryId", "value": "test" }]
	})";

	auto jsonObject = nlohmann::json::parse(jsonString);
	auto node = Model::MeasurementAnnotationNode::Create();
	auto parser = Parser::MeasurementAnnotationOutputParser::Create();
	EXPECT_THROW(parser->Parse(jsonObject, *node), std::runtime_error);
}

TEST(ParserTests, MeasurementAnnotationOutputParserMalformedLookAtThrowsTest)
{
	const std::string jsonString = R"({
		"id": "dddd2222-3333-4444-5555-666677778888",
		"title": "Bad LookAt",
		"data": {
			"lookAt": { "pitch": 25 },
			"points": [{ "x": 1, "y": 2, "z": 3 }],
			"measurementType": "DISTANCE"
		}
	})";

	auto jsonObject = nlohmann::json::parse(jsonString);
	auto node = Model::MeasurementAnnotationNode::Create();
	auto parser = Parser::MeasurementAnnotationOutputParser::Create();
	EXPECT_THROW(parser->Parse(jsonObject, *node), std::runtime_error);
}

TEST(ParserTests, MeasurementAnnotationOutputParserEmptyJsonObjectTest)
{
	auto jsonObject = nlohmann::json::object();
	auto node = Model::MeasurementAnnotationNode::Create();
	auto parser = Parser::MeasurementAnnotationOutputParser::Create();
	EXPECT_THROW(parser->Parse(jsonObject, *node), std::runtime_error);
}

TEST(ParserTests, MeasurementAnnotationOutputParserNoPointsTest)
{
	const std::string jsonString = R"({
		"id": "eeee2222-3333-4444-5555-666677778888",
		"title": "No Points",
		"data": {
			"lookAt": { "pitch": 0, "distance": 1, "ref": { "x": 0, "y": 0, "z": 0 }, "roll": 0, "yaw": 0 },
			"measurementType": "DISTANCE"
		}
	})";

	auto jsonObject = nlohmann::json::parse(jsonString);
	auto node = Model::MeasurementAnnotationNode::Create();
	auto parser = Parser::MeasurementAnnotationOutputParser::Create();
	parser->Parse(jsonObject, *node);

	EXPECT_EQ(node->GetId(), Base::Uuid("eeee2222-3333-4444-5555-666677778888"));
	EXPECT_TRUE(node->GetPoints().empty());
	EXPECT_EQ(node->GetMeasurementType(), "DISTANCE");
}

TEST(ParserTests, MeasurementAnnotationOutputParserMalformedPointThrowsTest)
{
	const std::string jsonString = R"({
		"id": "ffff2222-3333-4444-5555-666677778888",
		"title": "Bad Point",
		"data": {
			"lookAt": { "pitch": 0, "distance": 1, "ref": { "x": 0, "y": 0, "z": 0 }, "roll": 0, "yaw": 0 },
			"points": [{ "x": 1 }],
			"measurementType": "DISTANCE"
		}
	})";

	auto jsonObject = nlohmann::json::parse(jsonString);
	auto node = Model::MeasurementAnnotationNode::Create();
	auto parser = Parser::MeasurementAnnotationOutputParser::Create();
	EXPECT_THROW(parser->Parse(jsonObject, *node), std::runtime_error);
}

// ============================================================
// LimitingBoxAnnotationOutputParser Tests
// ============================================================

TEST(ParserTests, LimitingBoxAnnotationOutputParserFullDataTest)
{
	const std::string jsonString = R"({
		"id": "bfd85534-7ce7-4f06-91fc-c5f6c45b9dc1",
		"originalId": "55667788-99aa-bbcc-ddee-ff0011223344",
		"modifiedAt": "2026-02-23T15:17:45.793Z",
		"categories": [
			{
				"categoryId": "aabb1122-3344-5566-7788-99aabbccddee",
				"categoryName": "Floor",
				"color": "#0000ff",
				"priority": 1,
				"value": "Ground"
			},
			{
				"categoryId": "ccdd1122-3344-5566-7788-99aabbccddee",
				"categoryName": "Region",
				"color": null,
				"priority": 2,
				"value": "North Wing"
			}
		],
		"createdAt": "2026-02-23T15:17:45.793Z",
		"createdBy": { "id": "aaf9a32f-d526-4983-b94f-2d560ee64c89" },
		"customDocuments": { "contents": [] },
		"data": {
			"lookAt": {
				"pitch": 30,
				"distance": 100,
				"ref": { "x": 100, "y": 50, "z": 15 },
				"roll": 0,
				"yaw": 90
			},
			"maxX": 50,
			"maxY": 20,
			"maxZ": 30,
			"minX": -50,
			"minY": -20,
			"minZ": 0,
			"offset": { "x": 100, "y": 50, "z": 0 },
			"rotation": { "x": 0, "y": 45, "z": 0 }
		},
		"description": "Clipping box for corridor section",
		"files": [
			{
				"fileName": "floor_plan.pdf",
				"id": "11223344-5566-7788-99aa-bbccddeeff00",
				"originalId": "ffeeddcc-bbaa-9988-7766-554433221100",
				"mediaType": "application/pdf",
				"path": "/downloads/floor_plan.pdf",
				"uploadUrl": "https://example.com/upload/floor_plan.pdf",
				"visualizablePath": "/visualize/floor_plan.pdf"
			}
		],
		"links": [
			{ "link": "https://www.example.com/floorplans" }
		],
		"modifiedBy": { "id": "aaf9a32f-d526-4983-b94f-2d560ee64c89" },
		"thumbnailPath": null,
		"title": "Limit Box Annotation 2"
	})";

	auto jsonObject = nlohmann::json::parse(jsonString);
	auto node = Model::LimitingBoxAnnotationNode::Create();
	auto parser = Parser::LimitingBoxAnnotationOutputParser::Create();
	parser->Parse(jsonObject, *node);

	// Verify ID and type
	EXPECT_EQ(node->GetId(), Base::Uuid("bfd85534-7ce7-4f06-91fc-c5f6c45b9dc1"));
	EXPECT_EQ(node->GetOriginalId(), Base::Uuid("55667788-99aa-bbcc-ddee-ff0011223344"));
	EXPECT_EQ(node->GetType(), Model::NodeType::LimitingBoxAnnotation);

	// Verify common fields
	EXPECT_EQ(node->GetTitle(), "Limit Box Annotation 2");
	EXPECT_EQ(node->GetDescription(), "Clipping box for corridor section");
	EXPECT_EQ(node->GetThumbnailPath(), "");

	// Verify bounds - min
	EXPECT_DOUBLE_EQ(node->GetMin().x, -50.0);
	EXPECT_DOUBLE_EQ(node->GetMin().y, -20.0);
	EXPECT_DOUBLE_EQ(node->GetMin().z, 0.0);

	// Verify bounds - max
	EXPECT_DOUBLE_EQ(node->GetMax().x, 50.0);
	EXPECT_DOUBLE_EQ(node->GetMax().y, 20.0);
	EXPECT_DOUBLE_EQ(node->GetMax().z, 30.0);

	// Verify bounds - offset
	EXPECT_DOUBLE_EQ(node->GetOffset().x, 100.0);
	EXPECT_DOUBLE_EQ(node->GetOffset().y, 50.0);
	EXPECT_DOUBLE_EQ(node->GetOffset().z, 0.0);

	// Verify bounds - rotation
	EXPECT_DOUBLE_EQ(node->GetRotation().x, 0.0);
	EXPECT_DOUBLE_EQ(node->GetRotation().y, 45.0);
	EXPECT_DOUBLE_EQ(node->GetRotation().z, 0.0);

	// Verify lookAt
	const auto &lookAt = node->GetLookAt();
	EXPECT_DOUBLE_EQ(lookAt.pitch, 30.0);
	EXPECT_DOUBLE_EQ(lookAt.distance, 100.0);
	EXPECT_DOUBLE_EQ(lookAt.roll, 0.0);
	EXPECT_DOUBLE_EQ(lookAt.yaw, 90.0);
	EXPECT_DOUBLE_EQ(lookAt.ref.x, 100.0);
	EXPECT_DOUBLE_EQ(lookAt.ref.y, 50.0);
	EXPECT_DOUBLE_EQ(lookAt.ref.z, 15.0);

	// Verify files
	ASSERT_EQ(node->GetFiles().size(), 1);
	EXPECT_EQ(node->GetFiles()[0].fileName, "floor_plan.pdf");
	EXPECT_EQ(node->GetFiles()[0].id.ToString(), "11223344-5566-7788-99aa-bbccddeeff00");
	EXPECT_EQ(node->GetFiles()[0].originalId.ToString(), "ffeeddcc-bbaa-9988-7766-554433221100");
	EXPECT_EQ(node->GetFiles()[0].mediaType, "application/pdf");
	EXPECT_EQ(node->GetFiles()[0].visualizablePath, "/visualize/floor_plan.pdf");

	// Verify links
	ASSERT_EQ(node->GetLinks().size(), 1);
	EXPECT_EQ(node->GetLinks()[0].link, "https://www.example.com/floorplans");

	// Verify categories
	ASSERT_EQ(node->GetCategories().size(), 2);
	EXPECT_EQ(node->GetCategories()[0].categoryId.ToString(), "aabb1122-3344-5566-7788-99aabbccddee");
	EXPECT_EQ(node->GetCategories()[0].categoryName, "Floor");
	EXPECT_EQ(node->GetCategories()[0].color, "#0000ff");
	EXPECT_EQ(node->GetCategories()[1].categoryId.ToString(), "ccdd1122-3344-5566-7788-99aabbccddee");
	EXPECT_EQ(node->GetCategories()[1].color, "");
	EXPECT_EQ(node->GetCategories()[1].value, "North Wing");
}

TEST(ParserTests, LimitingBoxAnnotationOutputParserMinimalDataTest)
{
	const std::string jsonString = R"({
		"id": "aabb3333-4444-5555-6666-777788889999",
		"title": "Minimal Limit Box",
		"data": {
			"lookAt": {
				"pitch": 0,
				"distance": 1,
				"ref": { "x": 0, "y": 0, "z": 0 },
				"roll": 0,
				"yaw": 0
			},
			"minX": 0, "minY": 0, "minZ": 0,
			"maxX": 10, "maxY": 10, "maxZ": 10,
			"offset": { "x": 5, "y": 5, "z": 5 },
			"rotation": { "x": 0, "y": 0, "z": 0 }
		}
	})";

	auto jsonObject = nlohmann::json::parse(jsonString);
	auto node = Model::LimitingBoxAnnotationNode::Create();
	auto parser = Parser::LimitingBoxAnnotationOutputParser::Create();
	parser->Parse(jsonObject, *node);

	EXPECT_EQ(node->GetId(), Base::Uuid("aabb3333-4444-5555-6666-777788889999"));
	EXPECT_EQ(node->GetTitle(), "Minimal Limit Box");
	EXPECT_EQ(node->GetDescription(), "");
	EXPECT_TRUE(node->GetFiles().empty());
	EXPECT_TRUE(node->GetLinks().empty());
	EXPECT_TRUE(node->GetCategories().empty());

	EXPECT_DOUBLE_EQ(node->GetMin().x, 0.0);
	EXPECT_DOUBLE_EQ(node->GetMax().x, 10.0);
	EXPECT_DOUBLE_EQ(node->GetOffset().x, 5.0);
	EXPECT_DOUBLE_EQ(node->GetRotation().x, 0.0);
}

TEST(ParserTests, LimitingBoxAnnotationOutputParserMissingIdThrowsTest)
{
	const std::string jsonString = R"({
		"title": "No ID",
		"data": {
			"lookAt": { "pitch": 0, "distance": 1, "ref": { "x": 0, "y": 0, "z": 0 }, "roll": 0, "yaw": 0 },
			"minX": 0, "minY": 0, "minZ": 0,
			"maxX": 10, "maxY": 10, "maxZ": 10,
			"offset": { "x": 0, "y": 0, "z": 0 },
			"rotation": { "x": 0, "y": 0, "z": 0 }
		}
	})";

	auto jsonObject = nlohmann::json::parse(jsonString);
	auto node = Model::LimitingBoxAnnotationNode::Create();
	auto parser = Parser::LimitingBoxAnnotationOutputParser::Create();
	EXPECT_THROW(parser->Parse(jsonObject, *node), std::runtime_error);
}

TEST(ParserTests, LimitingBoxAnnotationOutputParserMissingFileIdThrowsTest)
{
	const std::string jsonString = R"({
		"id": "bbbb3333-4444-5555-6666-777788889999",
		"title": "Bad File",
		"data": {
			"lookAt": { "pitch": 0, "distance": 1, "ref": { "x": 0, "y": 0, "z": 0 }, "roll": 0, "yaw": 0 },
			"minX": 0, "minY": 0, "minZ": 0,
			"maxX": 10, "maxY": 10, "maxZ": 10,
			"offset": { "x": 0, "y": 0, "z": 0 },
			"rotation": { "x": 0, "y": 0, "z": 0 }
		},
		"files": [{ "fileName": "orphan.pdf" }]
	})";

	auto jsonObject = nlohmann::json::parse(jsonString);
	auto node = Model::LimitingBoxAnnotationNode::Create();
	auto parser = Parser::LimitingBoxAnnotationOutputParser::Create();
	EXPECT_THROW(parser->Parse(jsonObject, *node), std::runtime_error);
}

TEST(ParserTests, LimitingBoxAnnotationOutputParserMissingCategoryIdThrowsTest)
{
	const std::string jsonString = R"({
		"id": "cccc3333-4444-5555-6666-777788889999",
		"title": "Bad Category",
		"data": {
			"lookAt": { "pitch": 0, "distance": 1, "ref": { "x": 0, "y": 0, "z": 0 }, "roll": 0, "yaw": 0 },
			"minX": 0, "minY": 0, "minZ": 0,
			"maxX": 10, "maxY": 10, "maxZ": 10,
			"offset": { "x": 0, "y": 0, "z": 0 },
			"rotation": { "x": 0, "y": 0, "z": 0 }
		},
		"categories": [{ "categoryName": "NoCategoryId", "value": "test" }]
	})";

	auto jsonObject = nlohmann::json::parse(jsonString);
	auto node = Model::LimitingBoxAnnotationNode::Create();
	auto parser = Parser::LimitingBoxAnnotationOutputParser::Create();
	EXPECT_THROW(parser->Parse(jsonObject, *node), std::runtime_error);
}

TEST(ParserTests, LimitingBoxAnnotationOutputParserMalformedLookAtThrowsTest)
{
	const std::string jsonString = R"({
		"id": "dddd3333-4444-5555-6666-777788889999",
		"title": "Bad LookAt",
		"data": {
			"lookAt": { "pitch": 25 },
			"minX": 0, "minY": 0, "minZ": 0,
			"maxX": 10, "maxY": 10, "maxZ": 10,
			"offset": { "x": 0, "y": 0, "z": 0 },
			"rotation": { "x": 0, "y": 0, "z": 0 }
		}
	})";

	auto jsonObject = nlohmann::json::parse(jsonString);
	auto node = Model::LimitingBoxAnnotationNode::Create();
	auto parser = Parser::LimitingBoxAnnotationOutputParser::Create();
	EXPECT_THROW(parser->Parse(jsonObject, *node), std::runtime_error);
}

TEST(ParserTests, LimitingBoxAnnotationOutputParserEmptyJsonObjectTest)
{
	auto jsonObject = nlohmann::json::object();
	auto node = Model::LimitingBoxAnnotationNode::Create();
	auto parser = Parser::LimitingBoxAnnotationOutputParser::Create();
	EXPECT_THROW(parser->Parse(jsonObject, *node), std::runtime_error);
}

TEST(ParserTests, LimitingBoxAnnotationOutputParserMalformedOffsetThrowsTest)
{
	const std::string jsonString = R"({
		"id": "eeee3333-4444-5555-6666-777788889999",
		"title": "Bad Offset",
		"data": {
			"lookAt": { "pitch": 0, "distance": 1, "ref": { "x": 0, "y": 0, "z": 0 }, "roll": 0, "yaw": 0 },
			"minX": 0, "minY": 0, "minZ": 0,
			"maxX": 10, "maxY": 10, "maxZ": 10,
			"offset": { "x": 5 },
			"rotation": { "x": 0, "y": 0, "z": 0 }
		}
	})";

	auto jsonObject = nlohmann::json::parse(jsonString);
	auto node = Model::LimitingBoxAnnotationNode::Create();
	auto parser = Parser::LimitingBoxAnnotationOutputParser::Create();
	EXPECT_THROW(parser->Parse(jsonObject, *node), std::runtime_error);
}

TEST(ParserTests, LimitingBoxAnnotationOutputParserMalformedRotationThrowsTest)
{
	const std::string jsonString = R"({
		"id": "ffff3333-4444-5555-6666-777788889999",
		"title": "Bad Rotation",
		"data": {
			"lookAt": { "pitch": 0, "distance": 1, "ref": { "x": 0, "y": 0, "z": 0 }, "roll": 0, "yaw": 0 },
			"minX": 0, "minY": 0, "minZ": 0,
			"maxX": 10, "maxY": 10, "maxZ": 10,
			"offset": { "x": 0, "y": 0, "z": 0 },
			"rotation": { "y": 45 }
		}
	})";

	auto jsonObject = nlohmann::json::parse(jsonString);
	auto node = Model::LimitingBoxAnnotationNode::Create();
	auto parser = Parser::LimitingBoxAnnotationOutputParser::Create();
	EXPECT_THROW(parser->Parse(jsonObject, *node), std::runtime_error);
}

TEST(ParserTests, LimitingBoxAnnotationOutputParserNoBoundsTest)
{
	const std::string jsonString = R"({
		"id": "aabb4444-5555-6666-7777-888899990000",
		"title": "No Bounds",
		"data": {
			"lookAt": { "pitch": 0, "distance": 1, "ref": { "x": 0, "y": 0, "z": 0 }, "roll": 0, "yaw": 0 }
		}
	})";

	auto jsonObject = nlohmann::json::parse(jsonString);
	auto node = Model::LimitingBoxAnnotationNode::Create();
	auto parser = Parser::LimitingBoxAnnotationOutputParser::Create();
	parser->Parse(jsonObject, *node);

	EXPECT_EQ(node->GetId(), Base::Uuid("aabb4444-5555-6666-7777-888899990000"));
	EXPECT_DOUBLE_EQ(node->GetMin().x, 0.0);
	EXPECT_DOUBLE_EQ(node->GetMin().y, 0.0);
	EXPECT_DOUBLE_EQ(node->GetMin().z, 0.0);
	EXPECT_DOUBLE_EQ(node->GetMax().x, 0.0);
	EXPECT_DOUBLE_EQ(node->GetMax().y, 0.0);
	EXPECT_DOUBLE_EQ(node->GetMax().z, 0.0);
}

// ============================================================
// Malformed data tests for all annotation output parsers
// ============================================================

TEST(ParserTests, LabelAnnotationOutputParserArrayInsteadOfObjectTest)
{
	auto jsonObject = nlohmann::json::array({1, 2, 3});
	auto node = Model::LabelAnnotationNode::Create();
	auto parser = Parser::LabelAnnotationOutputParser::Create();
	EXPECT_ANY_THROW(parser->Parse(jsonObject, *node));
}

TEST(ParserTests, LabelAnnotationOutputParserIdWrongTypeTest)
{
	const std::string jsonString = R"({
		"id": 12345,
		"title": "Wrong ID type",
		"data": {
			"lookAt": { "pitch": 0, "distance": 1, "ref": { "x": 0, "y": 0, "z": 0 }, "roll": 0, "yaw": 0 },
			"position": { "x": 0, "y": 0, "z": 0 }
		}
	})";

	auto jsonObject = nlohmann::json::parse(jsonString);
	auto node = Model::LabelAnnotationNode::Create();
	auto parser = Parser::LabelAnnotationOutputParser::Create();
	EXPECT_ANY_THROW(parser->Parse(jsonObject, *node));
}

TEST(ParserTests, LabelAnnotationOutputParserPositionWrongTypeTest)
{
	const std::string jsonString = R"({
		"id": "11112222-3333-4444-5555-666677778888",
		"title": "Position as string",
		"data": {
			"lookAt": { "pitch": 0, "distance": 1, "ref": { "x": 0, "y": 0, "z": 0 }, "roll": 0, "yaw": 0 },
			"position": "not an object"
		}
	})";

	auto jsonObject = nlohmann::json::parse(jsonString);
	auto node = Model::LabelAnnotationNode::Create();
	auto parser = Parser::LabelAnnotationOutputParser::Create();
	EXPECT_ANY_THROW(parser->Parse(jsonObject, *node));
}

TEST(ParserTests, LabelAnnotationOutputParserFilesWrongTypeTest)
{
	const std::string jsonString = R"({
		"id": "22223333-4444-5555-6666-777788889999",
		"title": "Files as string",
		"data": {
			"lookAt": { "pitch": 0, "distance": 1, "ref": { "x": 0, "y": 0, "z": 0 }, "roll": 0, "yaw": 0 },
			"position": { "x": 0, "y": 0, "z": 0 }
		},
		"files": "not an array"
	})";

	auto jsonObject = nlohmann::json::parse(jsonString);
	auto node = Model::LabelAnnotationNode::Create();
	auto parser = Parser::LabelAnnotationOutputParser::Create();
	parser->Parse(jsonObject, *node);

	EXPECT_TRUE(node->GetFiles().empty());
}

TEST(ParserTests, LabelAnnotationOutputParserCategoriesWrongTypeTest)
{
	const std::string jsonString = R"({
		"id": "33334444-5555-6666-7777-888899990000",
		"title": "Categories as string",
		"data": {
			"lookAt": { "pitch": 0, "distance": 1, "ref": { "x": 0, "y": 0, "z": 0 }, "roll": 0, "yaw": 0 },
			"position": { "x": 0, "y": 0, "z": 0 }
		},
		"categories": "not an array"
	})";

	auto jsonObject = nlohmann::json::parse(jsonString);
	auto node = Model::LabelAnnotationNode::Create();
	auto parser = Parser::LabelAnnotationOutputParser::Create();
	parser->Parse(jsonObject, *node);

	EXPECT_TRUE(node->GetCategories().empty());
}

TEST(ParserTests, LabelAnnotationOutputParserLookAtRefWrongTypeTest)
{
	const std::string jsonString = R"({
		"id": "44445555-6666-7777-8888-999900001111",
		"title": "LookAt ref is string",
		"data": {
			"lookAt": { "pitch": 0, "distance": 1, "ref": "not an object", "roll": 0, "yaw": 0 },
			"position": { "x": 0, "y": 0, "z": 0 }
		}
	})";

	auto jsonObject = nlohmann::json::parse(jsonString);
	auto node = Model::LabelAnnotationNode::Create();
	auto parser = Parser::LabelAnnotationOutputParser::Create();
	EXPECT_ANY_THROW(parser->Parse(jsonObject, *node));
}

TEST(ParserTests, LabelAnnotationOutputParserPositionPartialFieldsThrowsTest)
{
	const std::string jsonString = R"({
		"id": "55556666-7777-8888-9999-000011112222",
		"title": "Partial position",
		"data": {
			"lookAt": { "pitch": 0, "distance": 1, "ref": { "x": 0, "y": 0, "z": 0 }, "roll": 0, "yaw": 0 },
			"position": { "x": 10 }
		}
	})";

	auto jsonObject = nlohmann::json::parse(jsonString);
	auto node = Model::LabelAnnotationNode::Create();
	auto parser = Parser::LabelAnnotationOutputParser::Create();
	EXPECT_THROW(parser->Parse(jsonObject, *node), std::runtime_error);
}

TEST(ParserTests, MeasurementAnnotationOutputParserArrayInsteadOfObjectTest)
{
	auto jsonObject = nlohmann::json::array({1, 2, 3});
	auto node = Model::MeasurementAnnotationNode::Create();
	auto parser = Parser::MeasurementAnnotationOutputParser::Create();
	EXPECT_ANY_THROW(parser->Parse(jsonObject, *node));
}

TEST(ParserTests, MeasurementAnnotationOutputParserIdWrongTypeTest)
{
	const std::string jsonString = R"({
		"id": 99999,
		"title": "Wrong ID type",
		"data": {
			"lookAt": { "pitch": 0, "distance": 1, "ref": { "x": 0, "y": 0, "z": 0 }, "roll": 0, "yaw": 0 },
			"points": [{ "x": 1, "y": 2, "z": 3 }],
			"measurementType": "DISTANCE"
		}
	})";

	auto jsonObject = nlohmann::json::parse(jsonString);
	auto node = Model::MeasurementAnnotationNode::Create();
	auto parser = Parser::MeasurementAnnotationOutputParser::Create();
	EXPECT_ANY_THROW(parser->Parse(jsonObject, *node));
}

TEST(ParserTests, MeasurementAnnotationOutputParserPointsWrongTypeTest)
{
	const std::string jsonString = R"({
		"id": "aaaa1111-bbbb-2222-cccc-333344445555",
		"title": "Points as string",
		"data": {
			"lookAt": { "pitch": 0, "distance": 1, "ref": { "x": 0, "y": 0, "z": 0 }, "roll": 0, "yaw": 0 },
			"points": "not an array",
			"measurementType": "DISTANCE"
		}
	})";

	auto jsonObject = nlohmann::json::parse(jsonString);
	auto node = Model::MeasurementAnnotationNode::Create();
	auto parser = Parser::MeasurementAnnotationOutputParser::Create();
	parser->Parse(jsonObject, *node);

	EXPECT_TRUE(node->GetPoints().empty());
}

TEST(ParserTests, MeasurementAnnotationOutputParserMeasurementTypeWrongTypeTest)
{
	const std::string jsonString = R"({
		"id": "bbbb1111-cccc-2222-dddd-333344445555",
		"title": "Type as number",
		"data": {
			"lookAt": { "pitch": 0, "distance": 1, "ref": { "x": 0, "y": 0, "z": 0 }, "roll": 0, "yaw": 0 },
			"points": [{ "x": 1, "y": 2, "z": 3 }],
			"measurementType": 42
		}
	})";

	auto jsonObject = nlohmann::json::parse(jsonString);
	auto node = Model::MeasurementAnnotationNode::Create();
	auto parser = Parser::MeasurementAnnotationOutputParser::Create();
	EXPECT_ANY_THROW(parser->Parse(jsonObject, *node));
}

TEST(ParserTests, MeasurementAnnotationOutputParserFilesWrongTypeTest)
{
	const std::string jsonString = R"({
		"id": "cccc1111-dddd-2222-eeee-333344445555",
		"title": "Files as number",
		"data": {
			"lookAt": { "pitch": 0, "distance": 1, "ref": { "x": 0, "y": 0, "z": 0 }, "roll": 0, "yaw": 0 },
			"points": [{ "x": 1, "y": 2, "z": 3 }],
			"measurementType": "DISTANCE"
		},
		"files": 123
	})";

	auto jsonObject = nlohmann::json::parse(jsonString);
	auto node = Model::MeasurementAnnotationNode::Create();
	auto parser = Parser::MeasurementAnnotationOutputParser::Create();
	parser->Parse(jsonObject, *node);

	EXPECT_TRUE(node->GetFiles().empty());
}

TEST(ParserTests, MeasurementAnnotationOutputParserLookAtRefWrongTypeTest)
{
	const std::string jsonString = R"({
		"id": "dddd1111-eeee-2222-ffff-333344445555",
		"title": "LookAt ref is array",
		"data": {
			"lookAt": { "pitch": 0, "distance": 1, "ref": [0, 0, 0], "roll": 0, "yaw": 0 },
			"points": [{ "x": 1, "y": 2, "z": 3 }],
			"measurementType": "DISTANCE"
		}
	})";

	auto jsonObject = nlohmann::json::parse(jsonString);
	auto node = Model::MeasurementAnnotationNode::Create();
	auto parser = Parser::MeasurementAnnotationOutputParser::Create();
	EXPECT_ANY_THROW(parser->Parse(jsonObject, *node));
}

TEST(ParserTests, LimitingBoxAnnotationOutputParserArrayInsteadOfObjectTest)
{
	auto jsonObject = nlohmann::json::array({"a", "b"});
	auto node = Model::LimitingBoxAnnotationNode::Create();
	auto parser = Parser::LimitingBoxAnnotationOutputParser::Create();
	EXPECT_ANY_THROW(parser->Parse(jsonObject, *node));
}

TEST(ParserTests, LimitingBoxAnnotationOutputParserIdWrongTypeTest)
{
	const std::string jsonString = R"({
		"id": true,
		"title": "Wrong ID type",
		"data": {
			"lookAt": { "pitch": 0, "distance": 1, "ref": { "x": 0, "y": 0, "z": 0 }, "roll": 0, "yaw": 0 },
			"minX": 0, "minY": 0, "minZ": 0,
			"maxX": 10, "maxY": 10, "maxZ": 10,
			"offset": { "x": 0, "y": 0, "z": 0 },
			"rotation": { "x": 0, "y": 0, "z": 0 }
		}
	})";

	auto jsonObject = nlohmann::json::parse(jsonString);
	auto node = Model::LimitingBoxAnnotationNode::Create();
	auto parser = Parser::LimitingBoxAnnotationOutputParser::Create();
	EXPECT_ANY_THROW(parser->Parse(jsonObject, *node));
}

TEST(ParserTests, LimitingBoxAnnotationOutputParserMinValuesWrongTypeTest)
{
	const std::string jsonString = R"({
		"id": "aaaa4444-bbbb-5555-cccc-666677778888",
		"title": "Min as strings",
		"data": {
			"lookAt": { "pitch": 0, "distance": 1, "ref": { "x": 0, "y": 0, "z": 0 }, "roll": 0, "yaw": 0 },
			"minX": "not a number", "minY": 0, "minZ": 0,
			"maxX": 10, "maxY": 10, "maxZ": 10,
			"offset": { "x": 0, "y": 0, "z": 0 },
			"rotation": { "x": 0, "y": 0, "z": 0 }
		}
	})";

	auto jsonObject = nlohmann::json::parse(jsonString);
	auto node = Model::LimitingBoxAnnotationNode::Create();
	auto parser = Parser::LimitingBoxAnnotationOutputParser::Create();
	EXPECT_ANY_THROW(parser->Parse(jsonObject, *node));
}

TEST(ParserTests, LimitingBoxAnnotationOutputParserOffsetAsArrayTest)
{
	const std::string jsonString = R"({
		"id": "bbbb4444-cccc-5555-dddd-666677778888",
		"title": "Offset as array",
		"data": {
			"lookAt": { "pitch": 0, "distance": 1, "ref": { "x": 0, "y": 0, "z": 0 }, "roll": 0, "yaw": 0 },
			"minX": 0, "minY": 0, "minZ": 0,
			"maxX": 10, "maxY": 10, "maxZ": 10,
			"offset": [0, 0, 0],
			"rotation": { "x": 0, "y": 0, "z": 0 }
		}
	})";

	auto jsonObject = nlohmann::json::parse(jsonString);
	auto node = Model::LimitingBoxAnnotationNode::Create();
	auto parser = Parser::LimitingBoxAnnotationOutputParser::Create();
	EXPECT_ANY_THROW(parser->Parse(jsonObject, *node));
}

TEST(ParserTests, LimitingBoxAnnotationOutputParserRotationAsStringTest)
{
	const std::string jsonString = R"({
		"id": "cccc4444-dddd-5555-eeee-666677778888",
		"title": "Rotation as string",
		"data": {
			"lookAt": { "pitch": 0, "distance": 1, "ref": { "x": 0, "y": 0, "z": 0 }, "roll": 0, "yaw": 0 },
			"minX": 0, "minY": 0, "minZ": 0,
			"maxX": 10, "maxY": 10, "maxZ": 10,
			"offset": { "x": 0, "y": 0, "z": 0 },
			"rotation": "not an object"
		}
	})";

	auto jsonObject = nlohmann::json::parse(jsonString);
	auto node = Model::LimitingBoxAnnotationNode::Create();
	auto parser = Parser::LimitingBoxAnnotationOutputParser::Create();
	EXPECT_ANY_THROW(parser->Parse(jsonObject, *node));
}

TEST(ParserTests, LimitingBoxAnnotationOutputParserDataWrongTypeTest)
{
	const std::string jsonString = R"({
		"id": "dddd4444-eeee-5555-ffff-666677778888",
		"title": "Data as string",
		"data": "not an object"
	})";

	auto jsonObject = nlohmann::json::parse(jsonString);
	auto node = Model::LimitingBoxAnnotationNode::Create();
	auto parser = Parser::LimitingBoxAnnotationOutputParser::Create();
	EXPECT_NO_THROW(parser->Parse(jsonObject, *node));
}

TEST(ParserTests, LimitingBoxAnnotationOutputParserLookAtDistanceWrongTypeTest)
{
	const std::string jsonString = R"({
		"id": "eeee4444-ffff-5555-aaaa-666677778888",
		"title": "Distance as string",
		"data": {
			"lookAt": { "pitch": 0, "distance": "far", "ref": { "x": 0, "y": 0, "z": 0 }, "roll": 0, "yaw": 0 },
			"minX": 0, "minY": 0, "minZ": 0,
			"maxX": 10, "maxY": 10, "maxZ": 10,
			"offset": { "x": 0, "y": 0, "z": 0 },
			"rotation": { "x": 0, "y": 0, "z": 0 }
		}
	})";

	auto jsonObject = nlohmann::json::parse(jsonString);
	auto node = Model::LimitingBoxAnnotationNode::Create();
	auto parser = Parser::LimitingBoxAnnotationOutputParser::Create();
	EXPECT_ANY_THROW(parser->Parse(jsonObject, *node));
}
