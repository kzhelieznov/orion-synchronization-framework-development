//------------------------------------------------------------
// Name: TagLoaderFactory.cpp
//
// Description: TagLoaderFactory class implementation
// Copyright (c) 2026, Leica Geosystems.  All rights reserved.
//------------------------------------------------------------

#include "Cloud/Model/TagLoaderFactory.h"
#include "Cloud/Model/LabelAnnotationTagLoader.h"
#include "Cloud/Model/MeasurementAnnotationTagLoader.h"
#include "Base/Logger.h"

namespace Hexagon::Orion::Cloud::Model
{
	TagLoader::Ptr TagLoaderFactory::Create(NodeType type)
	{
		switch (type)
		{
			case NodeType::LabelAnnotation:
				return LabelAnnotationTagLoader::Create();

			case NodeType::MeasurementAnnotation:
				return MeasurementAnnotationTagLoader::Create();

			case NodeType::LimitingBoxAnnotation:
				Base::Logger::Log(Base::LogLevel::Warning,
					"[TagLoaderFactory] Limiting Boxes will be stored as separate objects not tags");
				return nullptr;

			default:
				Base::Logger::Log(Base::LogLevel::Warning,
					"[TagLoaderFactory] No loader available for node type");
				return nullptr;
		}
	}
}
