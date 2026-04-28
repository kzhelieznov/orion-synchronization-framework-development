//------------------------------------------------------------
// Name: CloudBundleDeserializer.cpp
//
// Description: CloudBundleDeserializer class implementation
// Copyright (c) 2025, Leica Geosystems.  All rights reserved.
//------------------------------------------------------------

#include "Cloud/Model/Persistence/CloudBundleDeserializer.h"
#include "Cloud/Model/Persistence/CloudObjectSerializationConstants.h"
#include "Cloud/Model/CloudBundle.h"
#include "Base/Logger.h"
#include <nlohmann/json.hpp>
#include <fstream>

namespace Hexagon::Orion::Cloud::Model::Persistence
{
	CloudBundleDeserializer::Ptr CloudBundleDeserializer::Create()
	{
		return std::make_shared<CloudBundleDeserializer>();
	}

	std::shared_ptr<CloudObject> CloudBundleDeserializer::DeserializeFromString(const std::string &jsonString)
	{
		try
		{
			nlohmann::json jsonObject = nlohmann::json::parse(jsonString);

			// Create new CloudBundle object
			auto cloudBundle = std::make_shared<CloudBundle>();

			// Deserialize CloudObject base fields
			cloudBundle->SetId(Base::Uuid(jsonObject[kId].get<std::string>()));
			cloudBundle->SetLocalId(Base::Uuid(jsonObject[kLocalId].get<std::string>()));
			cloudBundle->SetOriginalId(Base::Uuid(jsonObject[kOriginalId].get<std::string>()));
			cloudBundle->SetModificationTime(jsonObject[kModificationTime].get<uint64_t>());
			cloudBundle->SetCascadeModificationTime(jsonObject[kCascadeModificationTime].get<uint64_t>());
			cloudBundle->SetName(jsonObject[kName].get<std::string>());
			cloudBundle->SetDescription(jsonObject[kDescription].get<std::string>());
			cloudBundle->SetOwner(jsonObject[kOwner].get<std::string>());
			cloudBundle->SetVisible(jsonObject[kIsVisible].get<bool>());
			cloudBundle->SetDeleted(jsonObject[kIsDeleted].get<bool>());
			cloudBundle->SetHasLocalModifications(jsonObject[kHasLocalModifications].get<bool>());
			cloudBundle->SetCustomMetadataVersion(jsonObject[kCustomMetadataVersion].get<int>());
			cloudBundle->SetCustomMetadataId(Base::Uuid(jsonObject[kCustomMetadataId].get<std::string>()));

			// Deserialize remote IDs
			if (jsonObject.contains(kRemoteIds))
			{
				for (auto &[owner, uuidStr] : jsonObject[kRemoteIds].items())
				{
					cloudBundle->SetRemoteId(owner, Base::Uuid(uuidStr.get<std::string>()));
				}
			}

			// Deserialize CloudBundle-specific fields
			cloudBundle->SetParentJobId(Base::Uuid(jsonObject[kJobId].get<std::string>()));

			// Deserialize setup IDs
			if (jsonObject.contains(kSetupIds))
			{
				for (const auto &setupIdStr : jsonObject[kSetupIds])
				{
					cloudBundle->AddSetup(Base::Uuid(setupIdStr.get<std::string>()));
				}
			}

			// Deserialize links
			if (jsonObject.contains(kLinks))
			{
				for (const auto &linkJson : jsonObject[kLinks])
				{
					CloudBundle::Link link;
					link.m_setupFrom = Base::Uuid(linkJson[kSetupFrom].get<std::string>());
					link.m_setupTo = Base::Uuid(linkJson[kSetupTo].get<std::string>());
					link.m_linkType = static_cast<CloudBundle::Link::Type>(linkJson[kLinkType].get<int>());
					link.m_quality = linkJson[kQuality].get<double>();
					link.m_locked = linkJson[kLocked].get<bool>();

					// Deserialize offset matrix
					if (linkJson.contains(kOffset))
					{
						const auto &offsetArray = linkJson[kOffset];
						for (int i = 0; i < 4; ++i)
						{
							for (int k = 0; k < 4; ++k)
							{
								link.m_offset[i][k] = offsetArray[i][k].get<double>();
							}
						}
					}

					cloudBundle->AddLink(link);
				}
			}

			if (jsonObject.contains(kRequiresAdjustment))
			{
				cloudBundle->SetRequiresAdjustment(jsonObject[kRequiresAdjustment].get<bool>());
			}

			// Deserialize thumbnail properties
			if (jsonObject.contains(kThumbnailProperties))
			{
				ThumbnailProperties thumbnail;
				thumbnail.m_id = Base::Uuid(jsonObject[kThumbnailProperties][kId].get<std::string>());
				thumbnail.m_name = jsonObject[kThumbnailProperties][kName].get<std::string>();
				thumbnail.m_lastModificationTime = jsonObject[kThumbnailProperties][kLastModificationTime].get<uint64_t>();
				cloudBundle->SetThumbnailProperties(thumbnail);
			}

			return cloudBundle;
		}
		catch (const std::exception &e)
		{
			Base::Logger::Log(Base::LogLevel::Error, "Failed to deserialize CloudBundle: {}", e.what());
			return nullptr;
		}
	}

	std::shared_ptr<CloudObject> CloudBundleDeserializer::DeserializeFromFile(const std::filesystem::path &filePath)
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
			Base::Logger::Log(Base::LogLevel::Error, "Failed to deserialize CloudBundle from file: {}", e.what());
			return nullptr;
		}
	}
}
