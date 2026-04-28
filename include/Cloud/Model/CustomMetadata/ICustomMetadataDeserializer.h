//------------------------------------------------------------
// Name: ICustomMetadataDeserializer.h
//
// Description: Header for ICustomMetadataDeserializer class
// Copyright (c) 2025, Leica Geosystems.  All rights reserved.
//------------------------------------------------------------
#ifndef __HEXAGON_ORION_CLOUD_MODEL_CUSTOM_MEDATADA_DESERIALIZER_INTERFACE_H__
#define __HEXAGON_ORION_CLOUD_MODEL_CUSTOM_MEDATADA_DESERIALIZER_INTERFACE_H__

#include <memory>
#include <vector>

namespace Hexagon::Orion::Cloud::Model
{
    class CloudObject;
}

namespace Hexagon::Orion::Cloud::Model::CustomMetadata
{
    class ICustomMetadataDeserializer
    {
	using Ptr = std::shared_ptr<ICustomMetadataDeserializer>;
    public:
	virtual ~ICustomMetadataDeserializer() = default;

	virtual void Deserialize(CloudObject &destination, const std::vector<uint8_t> &jsonData) = 0;
    };
}


#endif // __HEXAGON_ORION_CLOUD_MODEL_CUSTOM_MEDATADA_DESERIALIZER_INTERFACE_H__

