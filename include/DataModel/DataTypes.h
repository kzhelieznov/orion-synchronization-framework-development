//------------------------------------------------------------
// Name: DataTypes.h
//
// Description: DataTypes definition
// Copyright (c) 2025, Leica Geosystems.  All rights reserved.
//------------------------------------------------------------

#ifndef __HEXAGON_ORION_MODEL_DATA_TYPES_H__
#define __HEXAGON_ORION_MODEL_DATA_TYPES_H__

#include "Base/Uuid.h"

namespace Hexagon::Orion::DataModel
{
	enum class DataType
	{
		Job,
		Bundle,
		Setup,
		Scan,
		Tag,
		TagCategory,
		TagFieldLabel,
	};
}

#endif // __HEXAGON_ORION_MODEL_DATA_TYPES_H__
