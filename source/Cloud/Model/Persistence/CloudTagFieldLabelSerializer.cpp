//------------------------------------------------------------
// Name: CloudTagFieldLabelSerializer.cpp
//
// Description: CloudTagFieldLabelSerializer class implementation
// Copyright (c) 2026, Leica Geosystems.  All rights reserved.
//------------------------------------------------------------

#include "Cloud/Model/Persistence/CloudTagFieldLabelSerializer.h"
#include "Cloud/Model/Persistence/CloudObjectJsonSerializer.h"
#include "Cloud/Model/Persistence/CloudObjectSerializationConstants.h"
#include "Cloud/Model/CloudTagFieldLabel.h"

#include "Helpers/Json.h"

#include "Base/Logger.h"

#include <fstream>

namespace Hexagon::Orion::Cloud::Model::Persistence
{
	CloudTagFieldLabelSerializer::Ptr CloudTagFieldLabelSerializer::Create()
	{
		return std::make_shared<CloudTagFieldLabelSerializer>();
	}

	std::string CloudTagFieldLabelSerializer::SerializeToString(const CloudObject &cloudObject)
	{
		nlohmann::json jsonObject = CloudObjectJsonSerializer::CloudObjectToJson(cloudObject);

		const auto &cloudTagFieldLabel = static_cast<const CloudTagFieldLabel &>(cloudObject);

		jsonObject[kProjectId] = Helpers::Json::ToJson(cloudTagFieldLabel.GetProjectId());
		jsonObject[kPriority] = Helpers::Json::ToJson(cloudTagFieldLabel.GetPriority());

		return jsonObject.dump(4);
	}

	bool CloudTagFieldLabelSerializer::SerializeToFile(const CloudObject &cloudObject, const std::filesystem::path &filePath)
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
