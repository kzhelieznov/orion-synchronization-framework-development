//------------------------------------------------------------
// Name: CloudTagCategoryDeserializer.h
//
// Description: Deserializer for CloudTagCategory objects from JSON text files
// Copyright (c) 2026, Leica Geosystems.  All rights reserved.
//------------------------------------------------------------
#pragma once

#include "ICloudObjectDeserializer.h"

namespace Hexagon::Orion::Cloud::Model::Persistence
{
	class CloudTagCategoryDeserializer : public ICloudObjectDeserializer
	{
	public:
		using Ptr = std::shared_ptr<CloudTagCategoryDeserializer>;

		CloudTagCategoryDeserializer() = default;
		~CloudTagCategoryDeserializer() override = default;

		static Ptr Create();

		// ICloudObjectDeserializer interface
		std::shared_ptr<CloudObject> DeserializeFromFile(const std::filesystem::path &filePath) override;
		std::shared_ptr<CloudObject> DeserializeFromString(const std::string &jsonString) override;

	private:
		CloudTagCategoryDeserializer(const CloudTagCategoryDeserializer&) = delete;
		CloudTagCategoryDeserializer &operator=(const CloudTagCategoryDeserializer&) = delete;
	};
}
