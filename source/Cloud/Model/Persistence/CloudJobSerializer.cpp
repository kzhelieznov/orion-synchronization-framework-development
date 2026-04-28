//------------------------------------------------------------
// Name: CloudJobSerializer.cpp
//
// Description: CloudJobSerializer class implementation
// Copyright (c) 2025, Leica Geosystems.  All rights reserved.
//------------------------------------------------------------

#include "Base/Logger.h"
#include "Helpers/Json.h"

#include "Cloud/Model/CloudJob.h"
#include "Cloud/Model/ControlPointData.h"
#include "Cloud/Model/Persistence/CloudJobSerializer.h"
#include "Cloud/Model/Persistence/CloudObjectSerializationConstants.h"

#include <nlohmann/json.hpp>

#include <fstream>

namespace Hexagon::Orion::Cloud::Model::Persistence
{
	static nlohmann::json ToJson(const ControlPointData &data)
	{
		nlohmann::json json;

		json[kId] = Helpers::Json::ToJson(data.m_id.ToString());
		json[kControlPointName] = Helpers::Json::ToJson(data.m_name);
		json[kControlPointPosition] = Helpers::Json::ToJson(data.m_position);

		return json;
	}

	CloudJobSerializer::Ptr CloudJobSerializer::Create()
	{
		return std::make_shared<CloudJobSerializer>();
	}

	std::string CloudJobSerializer::SerializeToString(const CloudObject &cloudObject)
	{
		const auto &cloudJob = static_cast<const CloudJob &>(cloudObject);
		nlohmann::json jsonObject;

		// Serialize CloudObject base fields
		jsonObject[kType] = static_cast<int>(cloudJob.GetType());
		jsonObject[kId] = cloudJob.GetId().ToString();
		jsonObject[kLocalId] = cloudJob.GetLocalId().ToString();
		jsonObject[kOriginalId] = cloudJob.GetOriginalId().ToString();
		jsonObject[kModificationTime] = cloudJob.GetModificationTime();
		jsonObject[kCascadeModificationTime] = cloudJob.GetCascadeModificationTime();
		jsonObject[kName] = cloudJob.GetName();
		//jsonObject[kDescription] = cloudJob.GetDescription();
		jsonObject[kOwner] = cloudJob.GetOwner();
		jsonObject[kIsVisible] = cloudJob.IsVisible();
		jsonObject[kIsDeleted] = cloudJob.IsDeleted();
		jsonObject[kHasLocalModifications] = cloudJob.HasLocalModifications();
		jsonObject[kCustomMetadataVersion] = cloudJob.GetCustomMetadataVersion();
		jsonObject[kCustomMetadataId] = cloudJob.GetCustomMetadataId().ToString();

		// Serialize remote IDs
		nlohmann::json remoteIds = nlohmann::json::object();
		for (const auto &[owner, uuid] : cloudJob.GetRemoteIds())
		{
			remoteIds[owner] = uuid.ToString();
		}
		jsonObject[kRemoteIds] = remoteIds;

		// Serialize CloudJob-specific fields
		jsonObject[kProjectId] = cloudJob.GetProjectId().ToString();
		jsonObject[kSceneRootId] = cloudJob.GetSceneRootId().ToString();
		jsonObject[kProjectRootFolderId] = cloudJob.GetProjectRootFolderId().ToString();

		// Serialize remote job properties
		nlohmann::json remoteJobsArray = nlohmann::json::array();
		for (const auto &remoteJobId : cloudJob.GetRemoteJobIds())
		{
			try
			{
				const auto &properties = cloudJob.GetRemoteJobProperties(remoteJobId);
				nlohmann::json remoteJobJson;
				remoteJobJson[kJobId] = remoteJobId.ToString();
				remoteJobJson[kName] = properties.m_name;
				remoteJobJson[kDescription] = properties.m_description;
				remoteJobJson[kScannerSerialNumber] = properties.m_scannerSerialNumber;
				remoteJobJson[kFolderId] = properties.m_folderId.ToString();

				nlohmann::json thumbnail;
				thumbnail[kId] = properties.m_thumbnail.m_id.ToString();
				thumbnail[kName] = properties.m_thumbnail.m_name;
				thumbnail[kLastModificationTime] = properties.m_thumbnail.m_lastModificationTime;
				remoteJobJson[kThumbnail] = thumbnail;

				remoteJobJson[kLocationAddress] = properties.m_locationAddress;
				nlohmann::json locationGeopoint;
				locationGeopoint[kX] = properties.m_locationGeopoint.x;
				locationGeopoint[kY] = properties.m_locationGeopoint.y;
				remoteJobJson[kLocationGeopoint] = locationGeopoint;
				remoteJobJson[kHasGeoreferencingData] = properties.m_hasGeoreferencingData;

				remoteJobsArray.push_back(remoteJobJson);
			}
			catch (const std::exception &e)
			{
				Base::Logger::Log(Base::LogLevel::Warning, "Failed to serialize remote job {}: {}", remoteJobId.ToString(), e.what());
			}
		}
		jsonObject[kRemoteJobs] = remoteJobsArray;

		// Serialize setup IDs
		nlohmann::json setupIds = nlohmann::json::array();
		for (const auto &setupId : cloudJob.GetSetupIds())
		{
			setupIds.push_back(setupId.ToString());
		}
		jsonObject[kSetupIds] = setupIds;

		// Serialize bundle IDs
		nlohmann::json bundleIds = nlohmann::json::array();
		for (const auto &bundleId : cloudJob.GetBundleIds())
		{
			bundleIds.push_back(bundleId.ToString());
		}
		jsonObject[kBundleIds] = bundleIds;

		// Serialize tag IDs
		nlohmann::json tagIds = nlohmann::json::array();
		for (const auto &tagId : cloudJob.GetTagIds())
		{
			tagIds.push_back(tagId.ToString());
		}
		jsonObject[kTagIds] = tagIds;

		// Serialize tag category IDs
		nlohmann::json tagCategoryIds = nlohmann::json::array();
		for (const auto &tagCategoryId : cloudJob.GetTagCategoryIds())
		{
			tagCategoryIds.push_back(tagCategoryId.ToString());
		}
		jsonObject[kTagCategoryIds] = tagCategoryIds;

		// Serialize tag field label IDs
		nlohmann::json tagFieldLabelIds = nlohmann::json::array();
		for (const auto &tagFieldLabelId : cloudJob.GetTagFieldLabelIds())
		{
			tagFieldLabelIds.push_back(tagFieldLabelId.ToString());
		}
		jsonObject[kTagFieldLabelIds] = tagFieldLabelIds;

		// Serialize origin
		const auto &origin = cloudJob.GetOrigin();
		nlohmann::json originJson;
		originJson[kX] = origin.x;
		originJson[kY] = origin.y;
		originJson[kZ] = origin.z;
		jsonObject[kOrigin] = originJson;

		jsonObject[kControlPoints] = Helpers::Json::ToJsonArray(cloudJob.GetControlPoints(), ToJson);
		jsonObject[kControlPointDeferredRemove] = Helpers::Json::ToJsonSet(cloudJob.GetControlPointDeferredRemove());

		return jsonObject.dump(4);
	}

	bool CloudJobSerializer::SerializeToFile(const CloudObject &cloudObject, const std::filesystem::path &filePath)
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
			Base::Logger::Log(Base::LogLevel::Error, "Failed to serialize CloudJob to file: {}", e.what());
			return false;
		}
	}
}
