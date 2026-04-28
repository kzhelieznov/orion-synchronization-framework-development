//------------------------------------------------------------
// Name: AnnotationLabelOutputParser.cpp
//
// Description: AnnotationLabelOutputParser implementation
// Copyright (c) 2026, Leica Geosystems.  All rights reserved.
//------------------------------------------------------------

#include "Cloud/Parsers/AnnotationLabelOutputParser.h"
#include "Cloud/Parsers/CommonKeys.h"
#include "Cloud/Model/AnnotationLabelNode.h"
#include "Base/Uuid.h"

#include "nlohmann/json.hpp"

namespace Hexagon::Orion::Cloud::Parser
{
	using Node = Model::Node;

	struct AnnotationLabelOutputParser::Impl
	{
		Impl() = default;

		Node &Parse(const nlohmann::json &object, Node &node)
		{
			auto labelNode = Model::AnnotationLabelNode::Create();

			if (object.contains(kIdKey))
			{
				labelNode->SetId(Base::Uuid(object[kIdKey].get<std::string>()));
			}

			if (object.contains(kNameKey))
			{
				labelNode->SetName(object[kNameKey].get<std::string>());
			}

			if (object.contains(kPriorityKey))
			{
				labelNode->SetPriority(object[kPriorityKey].get<int>());
			}

			node.AddChild(std::move(labelNode));
			return node;
		}
	};

	AnnotationLabelOutputParser::AnnotationLabelOutputParser()
		: m_pImpl(std::make_unique<Impl>())
	{
	}

	AnnotationLabelOutputParser::~AnnotationLabelOutputParser() = default;

	AnnotationLabelOutputParser::Ptr AnnotationLabelOutputParser::Create()
	{
		return Ptr(new AnnotationLabelOutputParser());
	}

	Model::Node &AnnotationLabelOutputParser::Parse(const nlohmann::json &object, Model::Node &node)
	{
		return m_pImpl->Parse(object, node);
	}
}
