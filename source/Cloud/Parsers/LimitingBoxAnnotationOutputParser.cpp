//------------------------------------------------------------
// Name: LimitingBoxAnnotationOutputParser.cpp
//
// Description: LimitingBoxAnnotationOutputParser implementation
// Copyright (c) 2026, Leica Geosystems.  All rights reserved.
//------------------------------------------------------------

#include "Cloud/Model/LimitingBoxAnnotationNode.h"
#include "Cloud/Parsers/LimitingBoxAnnotationOutputParser.h"
#include "Cloud/Parsers/AnnotationCommonParser.h"
#include "Cloud/Parsers/CommonParsers.h"
#include "Cloud/Parsers/CommonKeys.h"

#include <stdexcept>

namespace Hexagon::Orion::Cloud::Parser
{
	using Node = Model::Node;

	struct LimitingBoxAnnotationOutputParser::Impl
	{
		Impl() = default;

		Node &Parse(const nlohmann::json &annotationData, Node &node)
		{
			auto &annotationNode = static_cast<Model::LimitingBoxAnnotationNode &>(node);

			// Parse common annotation fields (including lookAt)
			auto commonParser = AnnotationCommonParser::Create();
			commonParser->Parse(annotationData, node);

			// Parse limiting box-specific data (min/max, offset, rotation)
			if (annotationData.contains(kDataKey))
			{
				const auto &dataObject = annotationData[kDataKey];

				// Parse min values
				Model::LimitingBoxBounds bounds;
				if (dataObject.contains(kMinXKey) && dataObject.contains(kMinYKey) && dataObject.contains(kMinZKey))
				{
					bounds.min = Helpers::Math::Vector3d{
						dataObject[kMinXKey].get<double>(),
						dataObject[kMinYKey].get<double>(),
						dataObject[kMinZKey].get<double>()
					};
				}

				// Parse max values
				if (dataObject.contains(kMaxXKey) && dataObject.contains(kMaxYKey) && dataObject.contains(kMaxZKey))
				{
					bounds.max = Helpers::Math::Vector3d{
						dataObject[kMaxXKey].get<double>(),
						dataObject[kMaxYKey].get<double>(),
						dataObject[kMaxZKey].get<double>()
					};
				}

				// Parse offset
				if (dataObject.contains(kOffsetKey))
				{
					bounds.offset = ParseVector3d(dataObject[kOffsetKey]);
				}

				// Parse rotation
				if (dataObject.contains(kRotationKey))
				{
					bounds.rotation = ParseVector3d(dataObject[kRotationKey]);
				}

				annotationNode.SetBounds(bounds);
			}

			return node;
		}
	};

	LimitingBoxAnnotationOutputParser::LimitingBoxAnnotationOutputParser()
		: m_pImpl(std::make_unique<Impl>())
	{
	}

	LimitingBoxAnnotationOutputParser::~LimitingBoxAnnotationOutputParser() = default;

	LimitingBoxAnnotationOutputParser::Ptr LimitingBoxAnnotationOutputParser::Create()
	{
		return Ptr(new LimitingBoxAnnotationOutputParser());
	}

	Model::Node &LimitingBoxAnnotationOutputParser::Parse(const nlohmann::json &jsonObject, Model::Node &node)
	{
		return m_pImpl->Parse(jsonObject, node);
	}
}
