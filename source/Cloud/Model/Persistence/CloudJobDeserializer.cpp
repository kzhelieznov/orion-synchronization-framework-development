//------------------------------------------------------------
// Name: CloudJobDeserializer.cpp
//
// Description: CloudJobDeserializer class implementation
// Copyright (c) 2025, Leica Geosystems.  All rights reserved.
//------------------------------------------------------------

#include "Base/Logger.h"
#include "Helpers/Json.h"

#include "Cloud/Model/Persistence/CloudJobDeserializer.h"
#include "Cloud/Model/Persistence/CloudObjectSerializationConstants.h"
#include "Cloud/Model/CloudJob.h"
#include "Cloud/Model/ControlPointData.h"

#include <fstream>
#include <unordered_set>

namespace Hexagon::Orion::Cloud::Model::Persistence
{
	static ControlPointData ControlPointDataFromJsonThrow(const Helpers::Json::Reader &reader)
	{
		ControlPointData res;

		res.m_id = reader.ReadObjectThrow<Base::Uuid>(kId);
		res.m_name = reader.ReadObjectThrow<std::string>(kControlPointName);
		res.m_position = reader.ReadObjectThrow<Helpers::Math::Vector3d>(kControlPointPosition);

		return res;
	}

	CloudJobDeserializer::Ptr CloudJobDeserializer::Create()
	{
		return std::make_shared<CloudJobDeserializer>();
	}

	std::shared_ptr<CloudObject> CloudJobDeserializer::DeserializeFromString(const std::string &jsonString)
	{
		try
		{
			nlohmann::json jsonObject = nlohmann::json::parse(jsonString);

			// Create new CloudJob object
			auto cloudJob = std::make_shared<CloudJob>();

			// Deserialize CloudObject base fields
			cloudJob->SetId(Base::Uuid(jsonObject[kId].get<std::string>()));
			cloudJob->SetLocalId(Base::Uuid(jsonObject[kLocalId].get<std::string>()));
			cloudJob->SetOriginalId(Base::Uuid(jsonObject[kOriginalId].get<std::string>()));
			cloudJob->SetModificationTime(jsonObject[kModificationTime].get<uint64_t>());
			cloudJob->SetCascadeModificationTime(jsonObject[kCascadeModificationTime].get<uint64_t>());
			cloudJob->SetName(jsonObject[kName].get<std::string>());
			//cloudJob->SetDescription(jsonObject[kDescription].get<std::string>());
			cloudJob->SetOwner(jsonObject[kOwner].get<std::string>());
			cloudJob->SetVisible(jsonObject[kIsVisible].get<bool>());
			cloudJob->SetDeleted(jsonObject[kIsDeleted].get<bool>());
			cloudJob->SetHasLocalModifications(jsonObject[kHasLocalModifications].get<bool>());
			cloudJob->SetCustomMetadataVersion(jsonObject[kCustomMetadataVersion].get<int>());
			cloudJob->SetCustomMetadataId(Base::Uuid(jsonObject[kCustomMetadataId].get<std::string>()));

			// Deserialize remote IDs
			if (jsonObject.contains(kRemoteIds))
			{
				for (auto &[owner, uuidStr] : jsonObject[kRemoteIds].items())
				{
					cloudJob->SetRemoteId(owner, Base::Uuid(uuidStr.get<std::string>()));
				}
			}

			// Deserialize CloudJob-specific fields
			cloudJob->SetProjectId(Base::Uuid(jsonObject[kProjectId].get<std::string>()));
			cloudJob->SetSceneRootId(Base::Uuid(jsonObject[kSceneRootId].get<std::string>()));
			cloudJob->SetProjectRootFolderId(Base::Uuid(jsonObject[kProjectRootFolderId].get<std::string>()));

			// Deserialize remote job properties
			if (jsonObject.contains(kRemoteJobs))
			{
				for (const auto &remoteJobJson : jsonObject[kRemoteJobs])
				{
					Base::Uuid remoteJobId(remoteJobJson[kJobId].get<std::string>());
					JobProperties properties;
					properties.m_name = remoteJobJson[kName].get<std::string>();
					properties.m_description = remoteJobJson[kDescription].get<std::string>();
					properties.m_scannerSerialNumber = remoteJobJson[kScannerSerialNumber].get<std::string>();
					properties.m_folderId = Base::Uuid(remoteJobJson[kFolderId].get<std::string>());

					if (remoteJobJson.contains(kThumbnail))
					{
						const auto &thumbnail = remoteJobJson[kThumbnail];
						properties.m_thumbnail.m_id = Base::Uuid(thumbnail[kId].get<std::string>());
						properties.m_thumbnail.m_name = thumbnail[kName].get<std::string>();
						properties.m_thumbnail.m_lastModificationTime = thumbnail[kLastModificationTime].get<uint64_t>();
					}

					properties.m_locationAddress = remoteJobJson[kLocationAddress].get<std::string>();
					properties.m_locationGeopoint.x = remoteJobJson[kLocationGeopoint][kX].get<double>();
					properties.m_locationGeopoint.y = remoteJobJson[kLocationGeopoint][kY].get<double>();
					properties.m_hasGeoreferencingData = remoteJobJson[kHasGeoreferencingData].get<bool>();

					cloudJob->AssignRemoteJob(remoteJobId, properties.m_scannerSerialNumber);
					cloudJob->SetRemoteJobProperties(remoteJobId, properties);
				}
			}

			// Deserialize setup IDs
			if (jsonObject.contains(kSetupIds))
			{
				for (const auto &setupIdStr : jsonObject[kSetupIds])
				{
					cloudJob->AddSetup(Base::Uuid(setupIdStr.get<std::string>()));
				}
			}

			// Deserialize bundle IDs
			if (jsonObject.contains(kBundleIds))
			{
				for (const auto &bundleIdStr : jsonObject[kBundleIds])
				{
					cloudJob->AddBundle(Base::Uuid(bundleIdStr.get<std::string>()));
				}
			}

			// Deserialize tag IDs
			if (jsonObject.contains(kTagIds))
			{
				for (const auto &tagIdStr : jsonObject[kTagIds])
				{
					cloudJob->AddTag(Base::Uuid(tagIdStr.get<std::string>()));
				}
			}

			// Deserialize tag category IDs
			if (jsonObject.contains(kTagCategoryIds))
			{
				for (const auto &tagCategoryIdStr : jsonObject[kTagCategoryIds])
				{
					cloudJob->AddTagCategory(Base::Uuid(tagCategoryIdStr.get<std::string>()));
				}
			}

			// Deserialize tag field label IDs
			if (jsonObject.contains(kTagFieldLabelIds))
			{
				for (const auto &tagFieldLabelIdStr : jsonObject[kTagFieldLabelIds])
				{
					cloudJob->AddTagFieldLabel(Base::Uuid(tagFieldLabelIdStr.get<std::string>()));
				}
			}

			Helpers::Json::Reader reader{ jsonObject };
			std::vector<ControlPointData> controlPoints = reader
				.ReadArrayObjectThrow<ControlPointData>(kControlPoints, ControlPointDataFromJsonThrow);

			cloudJob->SetControlPoints(std::move(controlPoints));

			std::unordered_set<Base::Uuid> deferredRemove = reader
				.ReadSetObject<Base::Uuid>(kControlPointDeferredRemove, Helpers::Json::Reader::ReadStatic<Base::Uuid>)
				.value_or(std::unordered_set<Base::Uuid>{});

			cloudJob->SetControlPointDeferredRemove(std::move(deferredRemove));

			// Deserialize origin
			if (jsonObject.contains(kOrigin))
			{
				const auto &originJson = jsonObject[kOrigin];
				Helpers::Math::Vector3d origin;
				origin.x = originJson[kX].get<double>();
				origin.y = originJson[kY].get<double>();
				origin.z = originJson[kZ].get<double>();
				cloudJob->SetOrigin(origin);
			}

			return cloudJob;
		}
		catch (const std::exception &e)
		{
			Base::Logger::Log(Base::LogLevel::Error, "Failed to deserialize CloudJob: {}", e.what());
			return nullptr;
		}
	}

	std::shared_ptr<CloudObject> CloudJobDeserializer::DeserializeFromFile(const std::filesystem::path &filePath)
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
			Base::Logger::Log(Base::LogLevel::Error, "Failed to deserialize CloudJob from file: {}", e.what());
			return nullptr;
		}
	}
}
