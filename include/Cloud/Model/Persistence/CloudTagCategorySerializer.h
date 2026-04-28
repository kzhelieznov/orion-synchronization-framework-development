//------------------------------------------------------------
// Name: CloudTagCategorySerializer.h
//
// Description: Serializer for CloudTagCategory objects to JSON text files
// Copyright (c) 2026, Leica Geosystems.  All rights reserved.
//------------------------------------------------------------
#pragma once

#include "ICloudObjectSerializer.h"

namespace Hexagon::Orion::Cloud::Model::Persistence
{
	class CloudTagCategorySerializer : public ICloudObjectSerializer
	{
	public:
		using Ptr = std::shared_ptr<CloudTagCategorySerializer>;

		CloudTagCategorySerializer() = default;
		~CloudTagCategorySerializer() override = default;

		static Ptr Create();

		// ICloudObjectSerializer interface
		bool SerializeToFile(const CloudObject &cloudObject, const std::filesystem::path &filePath) override;
		std::string SerializeToString(const CloudObject &cloudObject) override;

	private:
		CloudTagCategorySerializer(const CloudTagCategorySerializer&) = delete;
		CloudTagCategorySerializer &operator=(const CloudTagCategorySerializer&) = delete;
	};
}
