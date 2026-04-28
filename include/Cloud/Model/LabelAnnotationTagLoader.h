//------------------------------------------------------------
// Name: LabelAnnotationTagLoader.h
//
// Description: LabelAnnotationTagLoader class header
// Copyright (c) 2026, Leica Geosystems.  All rights reserved.
//------------------------------------------------------------

#ifndef __HEXAGON_ORION_CLOUD_MODEL_LABEL_ANNOTATION_TAG_LOADER_H__
#define __HEXAGON_ORION_CLOUD_MODEL_LABEL_ANNOTATION_TAG_LOADER_H__

#include "TagLoader.h"

#include <memory>

namespace Hexagon::Orion::Cloud::Model
{
	class LabelAnnotationTagLoader : public TagLoader
	{
	public:
		using Ptr = std::shared_ptr<LabelAnnotationTagLoader>;

		~LabelAnnotationTagLoader() override = default;

		static Ptr Create();

		bool Load(CloudTag &tag, const Node &node) override;

	private:
		struct Impl;
		std::unique_ptr<Impl> m_pImpl;

		LabelAnnotationTagLoader();
	};
}

#endif // __HEXAGON_ORION_CLOUD_MODEL_LABEL_ANNOTATION_TAG_LOADER_H__
