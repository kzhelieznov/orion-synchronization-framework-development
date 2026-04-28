//------------------------------------------------------------
// Name: JobMetadataDeserializer.h
//
// Description: Header for JobMetadataDeserializer class
// Copyright (c) 2025, Leica Geosystems.  All rights reserved.
//------------------------------------------------------------
#ifndef __HEXAGON_ORION_CLOUD_CUSTOM_METADATA_JOB_CUSTOM_METADATA_DESERIALIZER_H__
#define __HEXAGON_ORION_CLOUD_CUSTOM_METADATA_JOB_CUSTOM_METADATA_DESERIALIZER_H__

#include "ICustomMetadataDeserializer.h"
#include <memory>

namespace Hexagon::Orion::Cloud::Model
{
	class CloudObject;
}

namespace Hexagon::Orion::Cloud::Model::CustomMetadata
{
	class JobMetadataDeserializer : public ICustomMetadataDeserializer
	{
		using Ptr = std::shared_ptr<JobMetadataDeserializer>;
	public:
		~JobMetadataDeserializer();

		static Ptr Create();

		void Deserialize(CloudObject &destination, const std::vector<uint8_t> &jsonData) override;

	private:
		JobMetadataDeserializer();
		JobMetadataDeserializer(const JobMetadataDeserializer&) = delete;
		JobMetadataDeserializer &operator=(const JobMetadataDeserializer&) = delete;

		struct Impl;
		std::unique_ptr<Impl> m_pImpl;
	};
}


#endif // __HEXAGON_ORION_CLOUD_CUSTOM_METADATA_JOB_CUSTOM_METADATA_SERIALIZER_H__

