//------------------------------------------------------------
// Name: CustomMetadataManager.h
//
// Description: Common custom metadata Load/Store/Update operations
// Copyright (c) 2026, Leica Geosystems.  All rights reserved.
//------------------------------------------------------------
#ifndef __HEXAGON_ORION_CLOUD_CUSTOM_METADATA_MANAGER_H__
#define __HEXAGON_ORION_CLOUD_CUSTOM_METADATA_MANAGER_H__

#include "Cloud/Model/CustomMetadata/CustomMetadataFactory.h"
#include "Cloud/Model/Node.h"

#include <memory>

namespace Hexagon::Orion::Cloud::Model
{
	class CloudObject;
}

namespace Hexagon::Orion::Cloud::Model::CustomMetadata
{
	class CustomMetadataManager
	{
		using Ptr = std::shared_ptr<CustomMetadataManager>;
	public:
		~CustomMetadataManager();

		/// Create a CustomMetadataManager for the given concrete Cloud* type.
		/// Uses CustomMetadataFactory<T> to resolve the serializer, deserializer,
		/// NodeType, log tag, and GetNodeDetails function at compile time.
		template<typename CloudType>
		static Ptr Create()
		{
			using Factory = CustomMetadataFactory<CloudType>;
			return Ptr(new CustomMetadataManager(
				Factory::CreateSerializer(),
				Factory::CreateDeserializer(),
				Factory::GetNodeDetailsFn(),
				Factory::GetNodeType(),
				Factory::GetLogTag()));
		}

		/// Deserialize custom metadata from a CustomMetadataNode into a CloudObject.
		bool Load(const Node &node, CloudObject &object);

		/// Create new custom metadata in the cloud for the given object.
		bool Store(CloudObject &object);

		/// Update existing custom metadata for the given object.
		/// Falls back to version-rewriting logic if the first attempt fails.
		bool Update(CloudObject &object);

		/// Calls Store if no custom metadata ID exists, Update otherwise.
		bool StoreOrUpdate(CloudObject &object);

	private:
		CustomMetadataManager(std::shared_ptr<ICustomMetadataSerializer> serializer,
				      std::shared_ptr<ICustomMetadataDeserializer> deserializer,
				      GetNodeDetailsFn getNodeDetailsFn,
				      NodeType nodeType,
				      const char *logTag);
		CustomMetadataManager(const CustomMetadataManager &) = delete;
		CustomMetadataManager &operator=(const CustomMetadataManager &) = delete;

		struct Impl;
		std::unique_ptr<Impl> m_pImpl;
	};
}

#endif // __HEXAGON_ORION_CLOUD_CUSTOM_METADATA_MANAGER_H__
