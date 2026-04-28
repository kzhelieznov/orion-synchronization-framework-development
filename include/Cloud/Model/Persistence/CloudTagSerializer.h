//------------------------------------------------------------
// Name: CloudTagSerializer.h
//
// Description: Serializer for CloudTag objects to JSON text files
// Copyright (c) 2026, Leica Geosystems.  All rights reserved.
//------------------------------------------------------------
#pragma once

#include "ICloudObjectSerializer.h"

namespace Hexagon::Orion::Cloud::Model::Persistence
{
	class CloudTagSerializer : public ICloudObjectSerializer
	{
	public:
		using Ptr = std::shared_ptr<CloudTagSerializer>;

		CloudTagSerializer() = default;
		~CloudTagSerializer() override = default;

		static Ptr Create();

		// ICloudObjectSerializer interface
		bool SerializeToFile(const CloudObject &cloudObject, const std::filesystem::path &filePath) override;
		std::string SerializeToString(const CloudObject &cloudObject) override;

	private:
		CloudTagSerializer(const CloudTagSerializer&) = delete;
		CloudTagSerializer &operator=(const CloudTagSerializer&) = delete;
	};
}
