//------------------------------------------------------------
// Name: CloudTagFieldLabelDeserializer.h
//
// Description: Deserializer for CloudTagFieldLabel objects from JSON text files
// Copyright (c) 2026, Leica Geosystems.  All rights reserved.
//------------------------------------------------------------
#pragma once

#include "ICloudObjectDeserializer.h"

namespace Hexagon::Orion::Cloud::Model::Persistence
{
	class CloudTagFieldLabelDeserializer : public ICloudObjectDeserializer
	{
	public:
		using Ptr = std::shared_ptr<CloudTagFieldLabelDeserializer>;

		CloudTagFieldLabelDeserializer() = default;
		~CloudTagFieldLabelDeserializer() override = default;

		static Ptr Create();

		// ICloudObjectDeserializer interface
		std::shared_ptr<CloudObject> DeserializeFromFile(const std::filesystem::path &filePath) override;
		std::shared_ptr<CloudObject> DeserializeFromString(const std::string &jsonString) override;

	private:
		CloudTagFieldLabelDeserializer(const CloudTagFieldLabelDeserializer&) = delete;
		CloudTagFieldLabelDeserializer &operator=(const CloudTagFieldLabelDeserializer&) = delete;
	};
}
