//------------------------------------------------------------
// Name: CloudTagCategoryDeserializer.cpp
//
// Description: CloudTagCategoryDeserializer class implementation
// Copyright (c) 2026, Leica Geosystems.  All rights reserved.
//------------------------------------------------------------

#include "Cloud/Model/Persistence/CloudTagCategoryDeserializer.h"
#include "Cloud/Model/Persistence/CloudObjectJsonDeserializer.h"
#include "Cloud/Model/Persistence/CloudObjectSerializationConstants.h"
#include "Cloud/Model/CloudTagCategory.h"

#include "Helpers/Json.h"

#include "Base/Logger.h"

#include <fstream>

namespace Hexagon::Orion::Cloud::Model::Persistence
{
	using Reader = Helpers::Json::Reader;

	namespace
	{
		TagCategoryValue TagCategoryValueFromJson(const Reader &reader)
		{
			TagCategoryValue value;
			value.m_id = reader.ReadObjectThrow<Base::Uuid>(kId);
			value.m_value = reader.ReadObjectThrow<std::string>(kValue);
			value.m_color = reader.ReadObjectThrow<std::string>(kColor);
			return value;
		}
	}

	CloudTagCategoryDeserializer::Ptr CloudTagCategoryDeserializer::Create()
	{
		return std::make_shared<CloudTagCategoryDeserializer>();
	}

	std::shared_ptr<CloudObject> CloudTagCategoryDeserializer::DeserializeFromString(const std::string &jsonString)
	{
		try
		{
			nlohmann::json jsonObject = nlohmann::json::parse(jsonString);

			auto cloudTagCategory = CloudObjectJsonDeserializer::CloudObjectFromJson<CloudTagCategory>(jsonObject);

			Reader reader{ jsonObject };

			cloudTagCategory->SetProjectId(reader.ReadObjectThrow<Base::Uuid>(kProjectId));
			cloudTagCategory->SetPriority(reader.ReadObjectThrow<int>(kPriority));
			cloudTagCategory->SetValues(
				reader.ReadArrayObjectThrow<TagCategoryValue>(kValues, TagCategoryValueFromJson));

			return cloudTagCategory;
		}
		catch (const std::exception &e)
		{
			Base::Logger::Log(Base::LogLevel::Error, "Failed to deserialize CloudTagCategory: {}", e.what());
			return nullptr;
		}
	}

	std::shared_ptr<CloudObject> CloudTagCategoryDeserializer::DeserializeFromFile(const std::filesystem::path &filePath)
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
			Base::Logger::Log(Base::LogLevel::Error, "Failed to deserialize CloudTagCategory from file: {}", e.what());
			return nullptr;
		}
	}
}
