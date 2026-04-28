//------------------------------------------------------------
// Name: TagLoaderFactory.h
//
// Description: TagLoaderFactory class header
// Copyright (c) 2026, Leica Geosystems.  All rights reserved.
//------------------------------------------------------------

#ifndef __HEXAGON_ORION_CLOUD_MODEL_TAG_LOADER_FACTORY_H__
#define __HEXAGON_ORION_CLOUD_MODEL_TAG_LOADER_FACTORY_H__

#include "TagLoader.h"
#include "Node.h"

namespace Hexagon::Orion::Cloud::Model
{
	class TagLoaderFactory
	{
	public:
		TagLoaderFactory() = delete;

		static TagLoader::Ptr Create(NodeType type);
	};
}

#endif // __HEXAGON_ORION_CLOUD_MODEL_TAG_LOADER_FACTORY_H__
