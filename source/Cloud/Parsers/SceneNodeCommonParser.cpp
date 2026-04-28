//------------------------------------------------------------
// Name: SceneNodeCommonParser.cpp
//
// Description: SceneNodeCommonParser implementation
// Copyright (c) 2025, Leica Geosystems.  All rights reserved.
//------------------------------------------------------------

#include "Base/Converters.h"
#include "Cloud/Model/CustomMetadataNode.h"
#include "Cloud/Model/ErrorNode.h"
#include "Cloud/Model/LabelAnnotationNode.h"
#include "Cloud/Model/LimitingBoxAnnotationNode.h"
#include "Cloud/Model/MeasurementAnnotationNode.h"
#include "Cloud/Model/SceneNodeFactory.h"
#include "Cloud/Parsers/CustomDocumentsOutputParser.h"
#include "Cloud/Parsers/LabelAnnotationOutputParser.h"
#include "Cloud/Parsers/LimitingBoxAnnotationOutputParser.h"
#include "Cloud/Parsers/MeasurementAnnotationOutputParser.h"
#include "Cloud/Parsers/SceneNodeCommonParser.h"
#include "Cloud/Parsers/CommonKeys.h"
#include <nlohmann/json.hpp>

namespace Hexagon::Orion::Cloud::Parser
{
	using Node = Model::Node;
	using NodeType = Model::NodeType;

	struct SceneNodeCommonParser::Impl
	{
		Impl() = default;

		inline void SetLockData(const nlohmann::json &object, Node &node)
		{
			if (object.contains(kLockKey))
			{
				const auto &lockData = object[kLockKey];
				if (lockData.is_null())
				{
					return;
				}
				Node::Lock lock;
				if (lockData.contains(kIdKey))
				{
					lock.id = lockData[kIdKey].get<std::string>();
				}
				if (lockData.contains(kNameKey))
				{
					lock.name = lockData[kNameKey].get<std::string>();
				}
				if (lockData.contains(kTransactionLockKey))
				{
					lock.transactionLock = lockData[kTransactionLockKey].get<bool>();
				}
				if (lockData.contains(kOwnerKey))
				{
					const auto &lockOwner = lockData[kOwnerKey];
					if (lockOwner.is_null())
					{
						return;
					}
					if (lockOwner.contains(kIdKey))
					{
						lock.owner = lockOwner[kIdKey].get<std::string>();
					}
				}
				node.SetLock(lock);
			}
		}

		inline void ParseAnnotations(Node &node, const nlohmann::json &annotations)
		{
			const auto &labels = annotations[kLabelAnnotationsKey];
			const auto &limitingBoxes = annotations[kLimitingBoxAnnotationsKey];
			const auto &measurements = annotations[kMeasurementAnnotationsKey];

			// Parse label annotations using LabelAnnotationOutputParser
			if (labels.is_array())
			{
				auto labelParser = LabelAnnotationOutputParser::Create();
				for (const auto &annotation : labels)
				{
					auto labelAnnotationNode = Model::LabelAnnotationNode::Create();
					labelParser->Parse(annotation, *labelAnnotationNode);
					node.AddChild(std::move(labelAnnotationNode));
				}
			}

			// Parse measurement annotations using MeasurementAnnotationOutputParser
			if (measurements.is_array())
			{
				auto measurementParser = MeasurementAnnotationOutputParser::Create();
				for (const auto &annotation : measurements)
				{
					auto measurementAnnotationNode = Model::MeasurementAnnotationNode::Create();
					measurementParser->Parse(annotation, *measurementAnnotationNode);
					node.AddChild(std::move(measurementAnnotationNode));
				}
			}

			// Parse limiting box annotations using LimitingBoxAnnotationOutputParser
			if (limitingBoxes.is_array())
			{
				auto limitingBoxParser = LimitingBoxAnnotationOutputParser::Create();
				for (const auto &annotation : limitingBoxes)
				{
					auto limitingBoxAnnotationNode = Model::LimitingBoxAnnotationNode::Create();
					limitingBoxParser->Parse(annotation, *limitingBoxAnnotationNode);
					node.AddChild(std::move(limitingBoxAnnotationNode));
				}
			}
		}

		Node &Parse(const nlohmann::json &object, Node &node)
		{
			if (!object.contains(kIdKey))
			{
				if (object.contains(kMessageKey))
				{
					throw Model::RequestError(object[kMessageKey].get<std::string>());
				}
				else
				{
					throw Model::RequestError("SceneNodeCommonParser: Missing id key");
				}
			}
			node.SetId(object[kIdKey].get<std::string>());
			if (object.contains(kNameKey))
			{
				node.SetName(object[kNameKey].get<std::string>());
			}
			if (object.contains(kModifiedAtKey))
			{
				node.SetModificationTime(Base::Converters::ToTimestamp(object[kModifiedAtKey].get<std::string>()));
			}
			if (object.contains(kModifiedByKey) && object[kModifiedByKey].contains(kIdKey))
			{
				node.SetLastEditorId(object[kModifiedByKey][kIdKey].get<std::string>());
			}
			if (object.contains(kCreatedAtKey))
			{
				node.SetCreationTime(Base::Converters::ToTimestamp(object[kCreatedAtKey].get<std::string>()));
			}
			if (object.contains(kCreatedByKey) && object[kCreatedByKey].contains(kIdKey))
			{
				node.SetCreatorId(object[kCreatedByKey][kIdKey].get<std::string>());
			}
			if (object.contains(kOriginalIdKey))
			{
				node.SetOriginalId(object[kOriginalIdKey].get<std::string>());
			}
			if (object.contains(kCascadeModifiedAtKey))
			{
				node.SetCascadeModificationTime(Base::Converters::ToTimestamp(object[kCascadeModifiedAtKey].get<std::string>()));
			}
			if (object.contains(kDefaultVersionKey))
			{
				node.SetDefault(object[kDefaultVersionKey].get<bool>());
			}
			if (object.contains(kCustomDocumentsKey))
			{
				auto customDocumentParser = CustomDocumentsOutputParser::Create();
				customDocumentParser->Parse(object[kCustomDocumentsKey], node);
			}
			if (object.contains(kAnnotationsKey))
			{
				ParseAnnotations(node, object[kAnnotationsKey]);
			}
			SetLockData(object, node);
			if (object.contains(kChildNodesKey))
			{
				const auto &childNodes = object[kChildNodesKey];
				if (childNodes.is_array())
				{
					for (const auto &innerScene : childNodes)
					{
						if (innerScene.empty())
						{
							continue;
						}
						auto sceneNode = Model::SceneNodeFactory::Create(innerScene[kTypeNameKey]);
						if (!sceneNode)
						{
							continue;
						}
						Parse(innerScene, *sceneNode);
						if (innerScene.contains(kAnnotationsKey))
						{
							ParseAnnotations(*sceneNode, innerScene[kAnnotationsKey]);
						}
						node.AddChild(std::move(sceneNode));
					}
				}
			}
			return node;
		}
	};

	SceneNodeCommonParser::SceneNodeCommonParser()
		: m_pImpl(std::make_unique<Impl>())
	{
	}

	SceneNodeCommonParser::~SceneNodeCommonParser() = default;

	SceneNodeCommonParser::Ptr SceneNodeCommonParser::Create()
	{
		return Ptr(new SceneNodeCommonParser());
	}

	Model::Node &SceneNodeCommonParser::Parse(const nlohmann::json &object, Model::Node &node)
	{
		return m_pImpl->Parse(object, node);
	}
}
