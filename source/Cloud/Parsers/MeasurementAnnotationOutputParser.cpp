//------------------------------------------------------------
// Name: MeasurementAnnotationOutputParser.cpp
//
// Description: MeasurementAnnotationOutputParser implementation
// Copyright (c) 2026, Leica Geosystems.  All rights reserved.
//------------------------------------------------------------

#include "Cloud/Model/MeasurementAnnotationNode.h"
#include "Cloud/Parsers/MeasurementAnnotationOutputParser.h"
#include "Cloud/Parsers/AnnotationCommonParser.h"
#include "Cloud/Parsers/CommonParsers.h"
#include "Cloud/Parsers/CommonKeys.h"

namespace Hexagon::Orion::Cloud::Parser
{
	using Node = Model::Node;

	struct MeasurementAnnotationOutputParser::Impl
	{
		Impl() = default;

		Node &Parse(const nlohmann::json &annotationData, Node &node)
		{
			auto &annotationNode = static_cast<Model::MeasurementAnnotationNode &>(node);

			// Parse common annotation fields (including lookAt)
			auto commonParser = AnnotationCommonParser::Create();
			commonParser->Parse(annotationData, node);

			// Parse measurement-specific data (points, measurementType)
			if (annotationData.contains(kDataKey))
			{
				const auto &dataObject = annotationData[kDataKey];

				// Parse points array
				if (dataObject.contains(kPointsKey) && dataObject[kPointsKey].is_array())
				{
					for (const auto &point : dataObject[kPointsKey])
					{
						annotationNode.AddPoint(ParseVector3d(point));
					}
				}

				// Parse measurement type
				if (dataObject.contains(kMeasurementTypeKey))
				{
					annotationNode.SetMeasurementType(dataObject[kMeasurementTypeKey].get<std::string>());
				}
			}

			return node;
		}
	};

	MeasurementAnnotationOutputParser::MeasurementAnnotationOutputParser()
		: m_pImpl(std::make_unique<Impl>())
	{
	}

	MeasurementAnnotationOutputParser::~MeasurementAnnotationOutputParser() = default;

	MeasurementAnnotationOutputParser::Ptr MeasurementAnnotationOutputParser::Create()
	{
		return Ptr(new MeasurementAnnotationOutputParser());
	}

	Model::Node &MeasurementAnnotationOutputParser::Parse(const nlohmann::json &jsonObject, Model::Node &node)
	{
		return m_pImpl->Parse(jsonObject, node);
	}
}
