//------------------------------------------------------------
// Name: CloudObjectJsonDeserializer.cpp
//
// Description: CloudObjectJsonDeserializer class implementation
// Copyright (c) 2026, Leica Geosystems.  All rights reserved.
//------------------------------------------------------------

#include "Cloud/Model/Persistence/CloudObjectJsonDeserializer.h"
#include "Cloud/Model/Persistence/CloudObjectSerializationConstants.h"
#include "Cloud/Model/CloudObject.h"

#include "Helpers/Json.h"

#include "Base/Logger.h"

#include <fstream>

namespace Hexagon::Orion::Cloud::Model::Persistence
{
	namespace CloudObjectJsonDeserializer
	{
		void CloudObjectFromJson(CloudObject &cloudObject, const nlohmann::json& json)
		{
			Helpers::Json::Reader reader{ json };

			// Deserialize CloudObject base fields
			cloudObject.SetId(reader.ReadObjectThrow<Base::Uuid>(kId));
			cloudObject.SetLocalId(reader.ReadObjectThrow<Base::Uuid>(kLocalId));
			cloudObject.SetOriginalId(reader.ReadObjectThrow<Base::Uuid>(kOriginalId));
			cloudObject.SetModificationTime(reader.ReadObjectThrow<uint64_t>(kModificationTime));
			cloudObject.SetCascadeModificationTime(reader.ReadObjectThrow<uint64_t>(kCascadeModificationTime));
			cloudObject.SetName(reader.ReadObjectThrow<std::string>(kName));
			cloudObject.SetDescription(reader.ReadObjectThrow<std::string>(kDescription));
			cloudObject.SetOwner(reader.ReadObjectThrow<std::string>(kOwner));
			cloudObject.SetVisible(reader.ReadObjectThrow<bool>(kIsVisible));
			cloudObject.SetDeleted(reader.ReadObjectThrow<bool>(kIsDeleted));
			cloudObject.SetHasLocalModifications(reader.ReadObjectThrow<bool>(kHasLocalModifications));
			cloudObject.SetCustomMetadataVersion(reader.ReadObjectThrow<int>(kCustomMetadataVersion));
			cloudObject.SetCustomMetadataId(reader.ReadObjectThrow<Base::Uuid>(kCustomMetadataId));

			// Deserialize remote IDs
			if (auto remoteIdsJson = reader.ReadObject(kRemoteIds))
			{
				for (const auto &[owner, uuidJson] : remoteIdsJson->items())
				{
					cloudObject.SetRemoteId(owner, Base::Uuid(uuidJson.get<std::string>()));
				}
			}
		}
	} // namespace CloudObjectJsonDeserializer
} // namespace Hexagon::Orion::Cloud::Model::Persistence
