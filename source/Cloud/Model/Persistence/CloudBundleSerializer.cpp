//------------------------------------------------------------
// Name: CloudBundleSerializer.cpp
//
// Description: CloudBundleSerializer class implementation
// Copyright (c) 2025, Leica Geosystems.  All rights reserved.
//------------------------------------------------------------

#include "Cloud/Model/Persistence/CloudBundleSerializer.h"
#include "Cloud/Model/Persistence/CloudObjectSerializationConstants.h"
#include "Cloud/Model/CloudBundle.h"
#include "Base/Logger.h"
#include <nlohmann/json.hpp>
#include <fstream>

namespace Hexagon::Orion::Cloud::Model::Persistence
{
	CloudBundleSerializer::Ptr CloudBundleSerializer::Create()
	{
		return std::make_shared<CloudBundleSerializer>();
	}

	std::string CloudBundleSerializer::SerializeToString(const CloudObject &cloudObject)
	{
		const auto &cloudBundle = static_cast<const CloudBundle &>(cloudObject);
		nlohmann::json jsonObject;

		// Serialize CloudObject base fields
		jsonObject[kType] = static_cast<int>(cloudBundle.GetType());
		jsonObject[kId] = cloudBundle.GetId().ToString();
		jsonObject[kLocalId] = cloudBundle.GetLocalId().ToString();
		jsonObject[kOriginalId] = cloudBundle.GetOriginalId().ToString();
		jsonObject[kModificationTime] = cloudBundle.GetModificationTime();
		jsonObject[kCascadeModificationTime] = cloudBundle.GetCascadeModificationTime();
		jsonObject[kName] = cloudBundle.GetName();
		jsonObject[kDescription] = cloudBundle.GetDescription();
		jsonObject[kOwner] = cloudBundle.GetOwner();
		jsonObject[kIsVisible] = cloudBundle.IsVisible();
		jsonObject[kIsDeleted] = cloudBundle.IsDeleted();
		jsonObject[kHasLocalModifications] = cloudBundle.HasLocalModifications();
		jsonObject[kCustomMetadataVersion] = cloudBundle.GetCustomMetadataVersion();
		jsonObject[kCustomMetadataId] = cloudBundle.GetCustomMetadataId().ToString();

		// Serialize remote IDs
		nlohmann::json remoteIds = nlohmann::json::object();
		for (const auto &[owner, uuid] : cloudBundle.GetRemoteIds())
		{
			remoteIds[owner] = uuid.ToString();
		}
		jsonObject[kRemoteIds] = remoteIds;

		// Serialize CloudBundle-specific fields
		jsonObject[kJobId] = cloudBundle.GetParentJobId().ToString();

		// Serialize setup IDs
		nlohmann::json setupIds = nlohmann::json::array();
		for (const auto &setupId : cloudBundle.GetSetupIds())
		{
			setupIds.push_back(setupId.ToString());
		}
		jsonObject[kSetupIds] = setupIds;

		// Serialize links
		nlohmann::json linksArray = nlohmann::json::array();
		for (const auto &link : cloudBundle.GetLinks())
		{
			nlohmann::json linkJson;
			linkJson[kSetupFrom] = link.m_setupFrom.ToString();
			linkJson[kSetupTo] = link.m_setupTo.ToString();
			linkJson[kLinkType] = static_cast<int>(link.m_linkType);
			linkJson[kQuality] = link.m_quality;
			linkJson[kLocked] = link.m_locked;

			// Serialize offset matrix
			nlohmann::json offsetArray = nlohmann::json::array();
			for (int i = 0; i < 4; ++i)
			{
				nlohmann::json row = nlohmann::json::array();
				for (int k = 0; k < 4; ++k)
				{
					row.push_back(link.m_offset[i][k]);
				}
				offsetArray.push_back(row);
			}
			linkJson[kOffset] = offsetArray;

			linksArray.push_back(linkJson);
		}
		jsonObject[kLinks] = linksArray;

		jsonObject[kRequiresAdjustment] = cloudBundle.GetRequiresAdjustment();

		// Serialize thumbnail properties
		const auto &thumbnail = cloudBundle.GetThumbnailProperties();
		jsonObject[kThumbnailProperties] = {
			{kId, thumbnail.m_id.ToString()},
			{kName, thumbnail.m_name},
			{kLastModificationTime, thumbnail.m_lastModificationTime}
		};

		return jsonObject.dump(4); // Pretty print with 4 spaces
	}

	bool CloudBundleSerializer::SerializeToFile(const CloudObject &cloudObject, const std::filesystem::path &filePath)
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
			Base::Logger::Log(Base::LogLevel::Error, "Failed to serialize CloudBundle to file: {}", e.what());
			return false;
		}
	}
}
