//------------------------------------------------------------
// Name: ThumbnailProperties.h
//
// Description: Header for ErrorNode class
// Copyright (c) 2025, Leica Geosystems.  All rights reserved.
//------------------------------------------------------------
#ifndef __HEXAGON_ORION_CLOUD_MODEL_THUMBNAIL_PROPERTIES_H__
#define __HEXAGON_ORION_CLOUD_MODEL_THUMBNAIL_PROPERTIES_H__

#include <string>
#include <Base/Uuid.h>

namespace Hexagon::Orion::Cloud::Model
{
	struct ThumbnailProperties
	{
		Base::Uuid m_id = Base::Uuid::Null();
		std::string m_name = "";
		uint64_t m_lastModificationTime = 0;
		bool m_isSynchronized = false;
	};
}

#endif // __HEXAGON_ORION_CLOUD_MODEL_THUMBNAIL_PROPERTIES_H__
