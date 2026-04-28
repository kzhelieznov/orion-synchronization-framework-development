//------------------------------------------------------------
// Name: CloudTagFieldLabelSerializer.h
//
// Description: Serializer for CloudTagFieldLabel objects to JSON text files
// Copyright (c) 2026, Leica Geosystems.  All rights reserved.
//------------------------------------------------------------
#pragma once

#include "ICloudObjectSerializer.h"

namespace Hexagon::Orion::Cloud::Model::Persistence
{
	class CloudTagFieldLabelSerializer : public ICloudObjectSerializer
	{
	public:
		using Ptr = std::shared_ptr<CloudTagFieldLabelSerializer>;

		CloudTagFieldLabelSerializer() = default;
		~CloudTagFieldLabelSerializer() override = default;

		static Ptr Create();

		// ICloudObjectSerializer interface
		bool SerializeToFile(const CloudObject &cloudObject, const std::filesystem::path &filePath) override;
		std::string SerializeToString(const CloudObject &cloudObject) override;

	private:
		CloudTagFieldLabelSerializer(const CloudTagFieldLabelSerializer&) = delete;
		CloudTagFieldLabelSerializer &operator=(const CloudTagFieldLabelSerializer&) = delete;
	};
}
