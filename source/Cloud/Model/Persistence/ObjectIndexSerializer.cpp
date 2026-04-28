//------------------------------------------------------------
// Name: ObjectIndexSerializer.cpp
//
// Description: ObjectIndexSerializer class implementation
// Copyright (c) 2025, Leica Geosystems.  All rights reserved.
//------------------------------------------------------------

#include "Cloud/Model/Persistence/CloudBundleSerializer.h"
#include "Cloud/Model/Persistence/CloudJobSerializer.h"
#include "Cloud/Model/Persistence/CloudTagSerializer.h"
#include "Cloud/Model/Persistence/CloudTagCategorySerializer.h"
#include "Cloud/Model/Persistence/CloudTagFieldLabelSerializer.h"
#include "Cloud/Model/Persistence/CloudScanSerializer.h"
#include "Cloud/Model/Persistence/CloudSetupSerializer.h"
#include "Cloud/Model/Persistence/ICloudObjectSerializer.h"
#include "Cloud/Model/Persistence/ObjectIndexSerializer.h"
#include "Cloud/Model/Persistence/CloudObjectSerializationConstants.h"
#include <nlohmann/json.hpp>
#include <fstream>

namespace Hexagon::Orion::Cloud::Model::Persistence
{
	struct ObjectIndexSerializer::Impl
	{

		Impl()
		{
			serializerMap[DataModel::DataType::Bundle] = CloudBundleSerializer::Create();
			serializerMap[DataModel::DataType::Job] = CloudJobSerializer::Create();
			serializerMap[DataModel::DataType::Tag] = CloudTagSerializer::Create();
			serializerMap[DataModel::DataType::TagCategory] = CloudTagCategorySerializer::Create();
			serializerMap[DataModel::DataType::TagFieldLabel] = CloudTagFieldLabelSerializer::Create();
			serializerMap[DataModel::DataType::Setup] = CloudSetupSerializer::Create();
			serializerMap[DataModel::DataType::Scan] = CloudScanSerializer::Create();
		}
		~Impl() = default;


		ICloudObjectSerializer::Ptr GetSerializerForType(DataModel::DataType type)
		{
			auto it = serializerMap.find(type);
			if (it != serializerMap.end())
			{
				return it->second;
			}
			return nullptr;
		}

		bool Serialize(const std::unordered_map<Base::Uuid, Model::CloudObject::Ptr> &objects, const std::filesystem::path &filePath)
		{
			const std::filesystem::path outputDir = filePath.parent_path();
			if (!std::filesystem::exists(outputDir))
			{
				if (!std::filesystem::create_directories(outputDir))
				{
					Base::Logger::Log(Base::LogLevel::Error, "[ObjectIndexSerializer] Failed to create output directory: {}", outputDir.string());
					return false;
				}
			}

			nlohmann::json jsonObject;
			nlohmann::json jsonArray = nlohmann::json::array();
			for (const auto &[uuid, objectPtr] : objects)
			{
				auto innerSerializer = GetSerializerForType(objectPtr->GetType());
				if (!innerSerializer)
				{
					Base::Logger::Log(Base::LogLevel::Error, "[ObjectIndexSerializer] No serializer found for object type: {} name: {}", static_cast<int>(objectPtr->GetType()), objectPtr->GetName());
					return false;
				}
				if (!innerSerializer->SerializeToFile(*objectPtr, outputDir / (uuid.ToString() + ".json")))
				{
					Base::Logger::Log(Base::LogLevel::Error, "[ObjectIndexSerializer] Failed to serialize object type: {} name: {}", static_cast<int>(objectPtr->GetType()), objectPtr->GetName());
					return false;
				}
				nlohmann::json objectData;
				objectData[kId] = uuid.ToString();
				objectData[kType] = static_cast<int>(objectPtr->GetType());
				objectData[kName] = objectPtr->GetName();
				jsonArray.push_back(objectData);
			}
			jsonObject[kData] = jsonArray;

			return Write(jsonObject.dump(4), filePath);
		}

		bool Write(const std::string &jsonString, const std::filesystem::path &filePath)
		{
			try
			{
				std::ofstream file(filePath);
				if (!file.is_open())
				{
					Base::Logger::Log(Base::LogLevel::Error, "[ObjectIndexSerializer] Failed to open file for writing: {}", filePath.string());
					return false;
				}
				file << jsonString;
				file.close();
				return true;
			}
			catch (const std::exception &e)
			{
				Base::Logger::Log(Base::LogLevel::Error, "[ObjectIndexSerializer] Failed to serialize index to file: {}", e.what());
				return false;
			}
		}

	private:
		std::unordered_map<DataModel::DataType, ICloudObjectSerializer::Ptr> serializerMap;
	};

	ObjectIndexSerializer::ObjectIndexSerializer() : m_pImpl(std::make_unique<Impl>())
	{
	}

	ObjectIndexSerializer::~ObjectIndexSerializer() = default;

	ObjectIndexSerializer::Ptr ObjectIndexSerializer::Create()
	{
		return Ptr(new ObjectIndexSerializer);
	}

	bool ObjectIndexSerializer::Serialize(const std::unordered_map<Base::Uuid, Model::CloudObject::Ptr> &objects, const std::filesystem::path &filePath)
	{
		return m_pImpl->Serialize(objects, filePath);
	}


}
