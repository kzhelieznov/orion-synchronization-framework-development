//------------------------------------------------------------
// Name: TagLoader.h
//
// Description: TagLoader base class header
// Copyright (c) 2026, Leica Geosystems.  All rights reserved.
//------------------------------------------------------------

#ifndef __HEXAGON_ORION_CLOUD_MODEL_TAG_LOADER_H__
#define __HEXAGON_ORION_CLOUD_MODEL_TAG_LOADER_H__

#include "CloudTag.h"
#include "AnnotationNode.h"

#include <memory>

namespace Hexagon::Orion::Cloud::Model
{
	class TagLoader
	{
	public:
		using Ptr = std::shared_ptr<TagLoader>;

		virtual ~TagLoader();

		TagLoader(const TagLoader &) = delete;
		TagLoader &operator=(const TagLoader &) = delete;

		virtual bool Load(CloudTag &tag, const Node &node);

	protected:
		TagLoader();

	private:
		struct Impl;
		std::unique_ptr<Impl> m_pImpl;
	};
}

#endif // __HEXAGON_ORION_CLOUD_MODEL_TAG_LOADER_H__
