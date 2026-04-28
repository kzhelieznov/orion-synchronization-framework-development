//------------------------------------------------------------
// Name: MeasurementAnnotationTagLoader.cpp
//
// Description: MeasurementAnnotationTagLoader class implementation
// Copyright (c) 2026, Leica Geosystems.  All rights reserved.
//------------------------------------------------------------

#include "Cloud/Model/MeasurementAnnotationTagLoader.h"
#include "Cloud/Model/MeasurementAnnotationNode.h"
#include "Base/Logger.h"

namespace Hexagon::Orion::Cloud::Model
{
	struct MeasurementAnnotationTagLoader::Impl
	{
		bool Load(TagLoader &owner, CloudTag &tag, const Node &node)
		{
			if (node.GetType() != NodeType::MeasurementAnnotation)
			{
				Base::Logger::Log(Base::LogLevel::Error,
					"[MeasurementAnnotationTagLoader] Node is not a MeasurementAnnotation");
				return false;
			}

			if (!owner.TagLoader::Load(tag, node))
			{
				return false;
			}

			const auto &annotationNode = static_cast<const MeasurementAnnotationNode &>(node);

			const auto &points = annotationNode.GetPoints();
			if (!points.empty())
			{
				tag.SetPosition(points.front());
			}

			return true;
		}
	};

	MeasurementAnnotationTagLoader::MeasurementAnnotationTagLoader()
		: m_pImpl(std::make_unique<Impl>())
	{
	}

	MeasurementAnnotationTagLoader::Ptr MeasurementAnnotationTagLoader::Create()
	{
		return Ptr(new MeasurementAnnotationTagLoader());
	}

	bool MeasurementAnnotationTagLoader::Load(CloudTag &tag, const Node &node)
	{
		return m_pImpl->Load(*this, tag, node);
	}
}
