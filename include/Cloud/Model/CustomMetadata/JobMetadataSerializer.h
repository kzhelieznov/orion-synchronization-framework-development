//------------------------------------------------------------
// Name: JobMetadataSerializer.h
//
// Description: Header for JobMetadataSerializer class
// Copyright (c) 2025, Leica Geosystems.  All rights reserved.
//------------------------------------------------------------
#ifndef __HEXAGON_ORION_CLOUD_CUSTOM_METADATA_JOB_CUSTOM_METADATA_SERIALIZER_H__
#define __HEXAGON_ORION_CLOUD_CUSTOM_METADATA_JOB_CUSTOM_METADATA_SERIALIZER_H__

#include "ICustomMetadataSerializer.h"
#include <memory>

namespace Hexagon::Orion::Cloud::Model
{
	class CloudObject;
}

namespace Hexagon::Orion::Cloud::Model::CustomMetadata
{
	class JobMetadataSerializer : public ICustomMetadataSerializer
	{
		using Ptr = std::shared_ptr<JobMetadataSerializer>;
	public:
		~JobMetadataSerializer();

		static Ptr Create();

		std::string Serialize(const CloudObject &cloudObject) override;

	private:
		JobMetadataSerializer();
		JobMetadataSerializer(const JobMetadataSerializer&) = delete;
		JobMetadataSerializer &operator=(const JobMetadataSerializer&) = delete;

		struct Impl;
		std::unique_ptr<Impl> m_pImpl;
	};
}


#endif // __HEXAGON_ORION_CLOUD_CUSTOM_METADATA_JOB_CUSTOM_METADATA_SERIALIZER_H__

