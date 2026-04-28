//------------------------------------------------------------
// Name: LabelAnnotationOutputParser.cpp
//
// Description: LabelAnnotationOutputParser implementation
// Copyright (c) 2026, Leica Geosystems.  All rights reserved.
//------------------------------------------------------------

#include "Cloud/Model/LabelAnnotationNode.h"
#include "Cloud/Parsers/LabelAnnotationOutputParser.h"
#include "Cloud/Parsers/AnnotationCommonParser.h"
#include "Cloud/Parsers/CommonParsers.h"
#include "Cloud/Parsers/CommonKeys.h"

namespace Hexagon::Orion::Cloud::Parser
{
	using Node = Model::Node;

	struct LabelAnnotationOutputParser::Impl
	{
		Impl() = default;

		Node &Parse(const nlohmann::json &annotationData, Node &node)
		{
			auto &annotationNode = static_cast<Model::LabelAnnotationNode &>(node);

			// Parse common annotation fields (id, title, description, files, links, categories, customDocuments, lookAt)
			auto commonParser = AnnotationCommonParser::Create();
			commonParser->Parse(annotationData, annotationNode);

			// Parse data.position - specific to LabelAnnotation
			if (annotationData.contains(kDataKey))
			{
				const auto &dataObject = annotationData[kDataKey];

				if (dataObject.contains(kPositionKey))
				{
					annotationNode.SetPosition(ParseVector3d(dataObject[kPositionKey]));
				}
			}

			return node;
		}
	};

	LabelAnnotationOutputParser::LabelAnnotationOutputParser()
		: m_pImpl(std::make_unique<Impl>())
	{
	}

	LabelAnnotationOutputParser::~LabelAnnotationOutputParser() = default;

	LabelAnnotationOutputParser::Ptr LabelAnnotationOutputParser::Create()
	{
		return Ptr(new LabelAnnotationOutputParser());
	}

	Model::Node &LabelAnnotationOutputParser::Parse(const nlohmann::json &jsonObject, Model::Node &node)
	{
		return m_pImpl->Parse(jsonObject, node);
	}
}
