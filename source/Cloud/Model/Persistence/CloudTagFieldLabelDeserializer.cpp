//------------------------------------------------------------
// Name: CloudTagFieldLabelDeserializer.cpp
//
// Description: CloudTagCategoryDeserializer class implementation
// Copyright (c) 2026, Leica Geosystems.  All rights reserved.
//------------------------------------------------------------

#include "Cloud/Model/Persistence/CloudTagFieldLabelDeserializer.h"
#include "Cloud/Model/Persistence/CloudObjectJsonDeserializer.h"
#include "Cloud/Model/Persistence/CloudObjectSerializationConstants.h"
#include "Cloud/Model/CloudTagFieldLabel.h"

#include "Helpers/Json.h"

#include "Base/Logger.h"

#include <fstream>

namespace Hexagon::Orion::Cloud::Model::Persistence
{
	CloudTagFieldLabelDeserializer::Ptr CloudTagFieldLabelDeserializer::Create()
	{
		return std::make_shared<CloudTagFieldLabelDeserializer>();
	}

	std::shared_ptr<CloudObject> CloudTagFieldLabelDeserializer::DeserializeFromString(const std::string &jsonString)
	{
		try
		{
			nlohmann::json jsonObject = nlohmann::json::parse(jsonString);

			// Create new CloudTagFieldLabel object
			auto cloudTagFieldLabel = CloudObjectJsonDeserializer::CloudObjectFromJson<CloudTagFieldLabel>(jsonObject);

			Helpers::Json::Reader reader{ jsonObject };

			cloudTagFieldLabel->SetProjectId(reader.ReadObjectThrow<Base::Uuid>(kProjectId));
			cloudTagFieldLabel->SetPriority(reader.ReadObjectThrow<int>(kPriority));

			return cloudTagFieldLabel;
		}
		catch (const std::exception &e)
		{
			Base::Logger::Log(Base::LogLevel::Error, "Failed to deserialize CloudTagFieldLabel: {}", e.what());
			return nullptr;
		}
	}

	std::shared_ptr<CloudObject> CloudTagFieldLabelDeserializer::DeserializeFromFile(const std::filesystem::path &filePath)
	{
		try
		{
			std::ifstream file(filePath);
			if (!file.is_open())
			{
				Base::Logger::Log(Base::LogLevel::Error, "Failed to open file for reading: {}", filePath.string());
				return nullptr;
			}
			std::string jsonString((std::istreambuf_iterator<char>(file)), std::istreambuf_iterator<char>());
			file.close();
			return DeserializeFromString(jsonString);
		}
		catch (const std::exception &e)
		{
			Base::Logger::Log(Base::LogLevel::Error, "Failed to deserialize CloudTagFieldLabel from file: {}", e.what());
			return nullptr;
		}
	}
}
