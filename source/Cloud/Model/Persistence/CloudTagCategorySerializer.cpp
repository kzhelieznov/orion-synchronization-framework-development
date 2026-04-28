//------------------------------------------------------------
// Name: CloudTagCategorySerializer.cpp
//
// Description: CloudTagCategorySerializer class implementation
// Copyright (c) 2026, Leica Geosystems.  All rights reserved.
//------------------------------------------------------------

#include "Cloud/Model/Persistence/CloudTagCategorySerializer.h"
#include "Cloud/Model/Persistence/CloudObjectJsonSerializer.h"
#include "Cloud/Model/Persistence/CloudObjectSerializationConstants.h"
#include "Cloud/Model/CloudTagCategory.h"

#include "Helpers/Json.h"

#include "Base/Logger.h"

#include <fstream>

namespace Hexagon::Orion::Cloud::Model::Persistence
{
	namespace
	{
		nlohmann::json TagCategoryValueToJson(const TagCategoryValue &value)
		{
			nlohmann::json jsonObject;
			jsonObject[kId] = Helpers::Json::ToJson(value.m_id);
			jsonObject[kValue] = Helpers::Json::ToJson(value.m_value);
			jsonObject[kColor] = Helpers::Json::ToJson(value.m_color);
			return jsonObject;
		}
	}

	CloudTagCategorySerializer::Ptr CloudTagCategorySerializer::Create()
	{
		return std::make_shared<CloudTagCategorySerializer>();
	}

	std::string CloudTagCategorySerializer::SerializeToString(const CloudObject &cloudObject)
	{
		nlohmann::json jsonObject = CloudObjectJsonSerializer::CloudObjectToJson(cloudObject);

		const auto &cloudTagCategory = static_cast<const CloudTagCategory &>(cloudObject);

		jsonObject[kProjectId] = Helpers::Json::ToJson(cloudTagCategory.GetProjectId());
		jsonObject[kPriority] = Helpers::Json::ToJson(cloudTagCategory.GetPriority());
		jsonObject[kValues] = Helpers::Json::ToJsonArray(cloudTagCategory.GetValues(), TagCategoryValueToJson);

		return jsonObject.dump(4);
	}

	bool CloudTagCategorySerializer::SerializeToFile(const CloudObject &cloudObject, const std::filesystem::path &filePath)
	{
		try
		{
			std::string jsonString = SerializeToString(cloudObject);
			std::ofstream file(filePath);
			if (!file.is_open())
			{
				Base::Logger::Log(Base::LogLevel::Error, "Failed to open file for writing: {}", filePath.string());
				return false;
			}
			file << jsonString;
			file.close();
			return true;
		}
		catch (const std::exception &e)
		{
			Base::Logger::Log(Base::LogLevel::Error, "Failed to serialize CloudScan to file: {}", e.what());
			return false;
		}
	}
}
