//------------------------------------------------------------
// Name: ICustomMetadataSerializer.h
//
// Description: Header for ICustomMetadataSerializer class
// Copyright (c) 2025, Leica Geosystems.  All rights reserved.
//------------------------------------------------------------
#ifndef __HEXAGON_ORION_CLOUD_MODEL_CUSTOM_MEDATADA_SERIALIZER_INTERFACE_H__
#define __HEXAGON_ORION_CLOUD_MODEL_CUSTOM_MEDATADA_SERIALIZER_INTERFACE_H__

#include <memory>

namespace Hexagon::Orion::Cloud::Model
{
    class CloudObject;
}

namespace Hexagon::Orion::Cloud::Model::CustomMetadata
{
    class ICustomMetadataSerializer
    {
	using Ptr = std::shared_ptr<ICustomMetadataSerializer>;
    public:
	virtual ~ICustomMetadataSerializer() = default;

	virtual std::string Serialize(const CloudObject &cloudObject) = 0;
    };
}


#endif // __HEXAGON_ORION_CLOUD_PARSER_CREATE_MUTATION_H__

