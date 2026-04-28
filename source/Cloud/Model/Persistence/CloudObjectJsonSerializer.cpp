//------------------------------------------------------------
// Name: CloudCommonJsonSerializer.cpp
//
// Description: CloudCommonJsonSerializer class implementation
// Copyright (c) 2026, Leica Geosystems.  All rights reserved.
//------------------------------------------------------------

#include "Cloud/Model/Persistence/CloudObjectJsonSerializer.h"
#include "Cloud/Model/Persistence/CloudObjectSerializationConstants.h"
#include "Cloud/Model/CloudObject.h"

#include "Helpers/Json.h"

#include "Base/Logger.h"

#include <fstream>

namespace Hexagon::Orion::Cloud::Model::Persistence
{
	namespace CloudObjectJsonSerializer
	{
		nlohmann::json CloudObjectToJson(const CloudObject &cloudObject)
		{
			nlohmann::json jsonObject;
			jsonObject[kType] = static_cast<int>(cloudObject.GetType());
			jsonObject[kId] = cloudObject.GetId().ToString();
			jsonObject[kLocalId] = cloudObject.GetLocalId().ToString();
			jsonObject[kOriginalId] = cloudObject.GetOriginalId().ToString();
			jsonObject[kModificationTime] = cloudObject.GetModificationTime();
			jsonObject[kCascadeModificationTime] = cloudObject.GetCascadeModificationTime();
			jsonObject[kName] = cloudObject.GetName();
			jsonObject[kDescription] = cloudObject.GetDescription();
			jsonObject[kOwner] = cloudObject.GetOwner();
			jsonObject[kIsVisible] = cloudObject.IsVisible();
			jsonObject[kIsDeleted] = cloudObject.IsDeleted();
			jsonObject[kHasLocalModifications] = cloudObject.HasLocalModifications();
			jsonObject[kCustomMetadataVersion] = cloudObject.GetCustomMetadataVersion();
			jsonObject[kCustomMetadataId] = cloudObject.GetCustomMetadataId().ToString();

			// Serialize remote IDs
			nlohmann::json remoteIds = nlohmann::json::object();
			for (const auto &[owner, uuid] : cloudObject.GetRemoteIds())
			{
				remoteIds[owner] = uuid.ToString();
			}
			jsonObject[kRemoteIds] = remoteIds;

			return jsonObject;
		}
	} // namespace CloudObjectJsonSerializer
} // namespace Hexagon::Orion::Cloud::Model::Persistence
