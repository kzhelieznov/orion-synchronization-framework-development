//------------------------------------------------------------
// Name: ObjectIndexDeserializer.cpp
//
// Description: ObjectIndexDeserializer class implementation
// Copyright (c) 2025, Leica Geosystems.  All rights reserved.
//------------------------------------------------------------

#include "Cloud/Model/Persistence/CloudBundleDeserializer.h"
#include "Cloud/Model/Persistence/CloudJobDeserializer.h"
#include "Cloud/Model/Persistence/CloudTagDeserializer.h"
#include "Cloud/Model/Persistence/CloudTagCategoryDeserializer.h"
#include "Cloud/Model/Persistence/CloudTagFieldLabelDeserializer.h"
#include "Cloud/Model/Persistence/CloudScanDeserializer.h"
#include "Cloud/Model/Persistence/CloudSetupDeserializer.h"
#include "Cloud/Model/Persistence/ICloudObjectDeserializer.h"
#include "Cloud/Model/Persistence/ObjectIndexDeserializer.h"
#include "Cloud/Model/Persistence/CloudObjectSerializationConstants.h"
#include "Base/Logger.h"
#include <nlohmann/json.hpp>
#include <fstream>

namespace Hexagon::Orion::Cloud::Model::Persistence
{
	struct ObjectIndexDeserializer::Impl
	{
		Impl()
		{
			m_deserializersMap[DataModel::DataType::Bundle] = CloudBundleDeserializer::Create();
			m_deserializersMap[DataModel::DataType::Job] = CloudJobDeserializer::Create();
			m_deserializersMap[DataModel::DataType::Tag] = CloudTagDeserializer::Create();
			m_deserializersMap[DataModel::DataType::TagCategory] = CloudTagCategoryDeserializer::Create();
			m_deserializersMap[DataModel::DataType::TagFieldLabel] = CloudTagFieldLabelDeserializer::Create();
			m_deserializersMap[DataModel::DataType::Setup] = CloudSetupDeserializer::Create();
			m_deserializersMap[DataModel::DataType::Scan] = CloudScanDeserializer::Create();
		}

		ICloudObjectDeserializer::Ptr GetDeserializerForType(DataModel::DataType dataType)
		{
			auto it = m_deserializersMap.find(dataType);
			if (it != m_deserializersMap.end())
			{
				return it->second;
			}
			return nullptr;
		}

		bool Deserialize(const std::filesystem::path &filePath, std::unordered_map<Base::Uuid, Model::CloudObject::Ptr> &objects)
		{
			const std::filesystem::path inputDir = filePath.parent_path();

			std::string indexData;
			if (!Load(filePath, indexData))
			{
				Base::Logger::Log(Base::LogLevel::Error, "Failed to load index file: {}", filePath.string());
				return false;
			}

			nlohmann::json jsonObject = nlohmann::json::parse(indexData);
			if (!jsonObject.contains(kData))
			{
				Base::Logger::Log(Base::LogLevel::Error, "Index file does not contain 'data' field: {}", filePath.string());
				return false;
			}
			for (const auto &item : jsonObject[kData])
			{
				const std::string idStr = item[kId].get<std::string>();
				const Base::Uuid objectId(idStr);
				const DataModel::DataType typeStr = static_cast<DataModel::DataType>(item[kType].get<int>());
				ICloudObjectDeserializer::Ptr deserializer = GetDeserializerForType(typeStr);
				if (!deserializer)
				{
					Base::Logger::Log(Base::LogLevel::Error, "No deserializer found for object type: {}", static_cast<int>(typeStr));
					objects.clear();
					return false;
				}
				const std::filesystem::path objectFilePath = inputDir / (idStr + ".json");
				Model::CloudObject::Ptr cloudObject = deserializer->DeserializeFromFile(objectFilePath);
				if (!cloudObject)
				{
					Base::Logger::Log(Base::LogLevel::Error, "Failed to deserialize object from file: {}", objectFilePath.string());
					objects.clear();
					return false;
				}
				objects[objectId] = cloudObject;
			}
			return true;
		}

		bool Load(const std::filesystem::path &indexFilePath, std::string &jsonString)
		{
			try
			{
				if (!std::filesystem::exists(indexFilePath))
				{
					Base::Logger::Log(Base::LogLevel::Error, "Index file does not exist: {}", indexFilePath.string());
					return false;
				}
				std::ifstream file(indexFilePath);
				if (!file.is_open())
				{
					Base::Logger::Log(Base::LogLevel::Error, "Failed to open index file for reading: {}", indexFilePath.string());
					return false;
				}
				jsonString.assign((std::istreambuf_iterator<char>(file)), std::istreambuf_iterator<char>());
				file.close();
				return true;
			}
			catch (const std::exception &e)
			{
				Base::Logger::Log(Base::LogLevel::Error, "Failed to load index file: {}", e.what());
				return false;
			}
		}
	private:
		std::unordered_map<DataModel::DataType, ICloudObjectDeserializer::Ptr> m_deserializersMap;
	};

	ObjectIndexDeserializer::ObjectIndexDeserializer() : m_pImpl(std::make_unique<Impl>())
	{
	}

	ObjectIndexDeserializer::~ObjectIndexDeserializer() = default;

	ObjectIndexDeserializer::Ptr ObjectIndexDeserializer::Create()
	{
		return Ptr(new ObjectIndexDeserializer);
	}

	bool ObjectIndexDeserializer::Deserialize(const std::filesystem::path &filePath, std::unordered_map<Base::Uuid, Model::CloudObject::Ptr> &objects)
	{
		return m_pImpl->Deserialize(filePath, objects);
	}
}
