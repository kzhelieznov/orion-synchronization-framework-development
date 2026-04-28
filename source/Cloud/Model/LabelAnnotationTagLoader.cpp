//------------------------------------------------------------
// Name: LabelAnnotationTagLoader.cpp
//
// Description: LabelAnnotationTagLoader class implementation
// Copyright (c) 2026, Leica Geosystems.  All rights reserved.
//------------------------------------------------------------

#include "Cloud/Model/LabelAnnotationTagLoader.h"
#include "Cloud/Model/LabelAnnotationNode.h"
#include "Base/Logger.h"

namespace Hexagon::Orion::Cloud::Model
{
	struct LabelAnnotationTagLoader::Impl
	{
		bool Load(TagLoader &owner, CloudTag &tag, const Node &node)
		{
			if (node.GetType() != NodeType::LabelAnnotation)
			{
				Base::Logger::Log(Base::LogLevel::Error,
					"[LabelAnnotationTagLoader] Node is not a LabelAnnotation");
				return false;
			}

			if (!owner.TagLoader::Load(tag, node))
			{
				return false;
			}

			const auto &annotationNode = static_cast<const LabelAnnotationNode &>(node);
			tag.SetPosition(annotationNode.GetPosition());

			return true;
		}
	};

	LabelAnnotationTagLoader::LabelAnnotationTagLoader()
		: m_pImpl(std::make_unique<Impl>())
	{
	}

	LabelAnnotationTagLoader::Ptr LabelAnnotationTagLoader::Create()
	{
		return Ptr(new LabelAnnotationTagLoader());
	}

	bool LabelAnnotationTagLoader::Load(CloudTag &tag, const Node &node)
	{
		return m_pImpl->Load(*this, tag, node);
	}
}
