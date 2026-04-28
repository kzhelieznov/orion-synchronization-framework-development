//------------------------------------------------------------
// Name: CloudTagDeserializer.h
//
// Description: Deserializer for CloudTag objects from JSON text files
// Copyright (c) 2026, Leica Geosystems.  All rights reserved.
//------------------------------------------------------------
#pragma once

#include "ICloudObjectDeserializer.h"

namespace Hexagon::Orion::Cloud::Model::Persistence
{
	class CloudTagDeserializer : public ICloudObjectDeserializer
	{
	public:
		using Ptr = std::shared_ptr<CloudTagDeserializer>;

		CloudTagDeserializer() = default;
		~CloudTagDeserializer() override = default;

		static Ptr Create();

		// ICloudObjectDeserializer interface
		std::shared_ptr<CloudObject> DeserializeFromFile(const std::filesystem::path &filePath) override;
		std::shared_ptr<CloudObject> DeserializeFromString(const std::string &jsonString) override;

	private:
		CloudTagDeserializer(const CloudTagDeserializer&) = delete;
		CloudTagDeserializer &operator=(const CloudTagDeserializer&) = delete;
	};
}
