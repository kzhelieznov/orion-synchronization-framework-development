//------------------------------------------------------------
// Name: AnnotationCategoryOutputParser.cpp
//
// Description: AnnotationCategoryOutputParser implementation
// Copyright (c) 2026, Leica Geosystems.  All rights reserved.
//------------------------------------------------------------

#include "Cloud/Parsers/AnnotationCategoryOutputParser.h"
#include "Cloud/Parsers/CommonKeys.h"
#include "Cloud/Model/AnnotationCategoryNode.h"
#include "Cloud/Model/CategoryValueNode.h"
#include "Base/Uuid.h"

#include "nlohmann/json.hpp"

namespace Hexagon::Orion::Cloud::Parser
{
	using Node = Model::Node;

	struct AnnotationCategoryOutputParser::Impl
	{
		Impl() = default;

		Node &Parse(const nlohmann::json &object, Node &node)
		{
			auto categoryNode = Model::AnnotationCategoryNode::Create();

			if (object.contains(kIdKey))
			{
				categoryNode->SetId(Base::Uuid(object[kIdKey].get<std::string>()));
			}

			if (object.contains(kNameKey))
			{
				categoryNode->SetName(object[kNameKey].get<std::string>());
			}

			if (object.contains(kPriorityKey))
			{
				categoryNode->SetPriority(object[kPriorityKey].get<int>());
			}

			if (object.contains(kValuesKey) && object[kValuesKey].is_array())
			{
				for (const auto &valueObj : object[kValuesKey])
				{
					auto valueNode = Model::CategoryValueNode::Create();

					if (valueObj.contains(kIdKey))
					{
						valueNode->SetId(Base::Uuid(valueObj[kIdKey].get<std::string>()));
					}

					if (valueObj.contains(kValueKey))
					{
						valueNode->SetValue(valueObj[kValueKey].get<std::string>());
					}

					if (valueObj.contains(kColorKey))
					{
						valueNode->SetColor(valueObj[kColorKey].get<std::string>());
					}

					categoryNode->AddChild(std::move(valueNode));
				}
			}

			node.AddChild(std::move(categoryNode));
			return node;
		}
	};

	AnnotationCategoryOutputParser::AnnotationCategoryOutputParser()
		: m_pImpl(std::make_unique<Impl>())
	{
	}

	AnnotationCategoryOutputParser::~AnnotationCategoryOutputParser() = default;

	AnnotationCategoryOutputParser::Ptr AnnotationCategoryOutputParser::Create()
	{
		return Ptr(new AnnotationCategoryOutputParser());
	}

	Model::Node &AnnotationCategoryOutputParser::Parse(const nlohmann::json &object, Model::Node &node)
	{
		return m_pImpl->Parse(object, node);
	}
}
