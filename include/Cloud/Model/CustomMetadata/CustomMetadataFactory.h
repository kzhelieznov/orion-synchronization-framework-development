//------------------------------------------------------------
// Name: CustomMetadataFactory.h
//
// Description: Compile-time factory for custom metadata
//              serializers/deserializers
// Copyright (c) 2026, Leica Geosystems.  All rights reserved.
//------------------------------------------------------------
#ifndef __HEXAGON_ORION_CLOUD_CUSTOM_METADATA_FACTORY_H__
#define __HEXAGON_ORION_CLOUD_CUSTOM_METADATA_FACTORY_H__

#include "ICustomMetadataSerializer.h"
#include "ICustomMetadataDeserializer.h"
#include "Cloud/IGraphQLManager.h"
#include "Cloud/Model/Node.h"

#include <memory>

namespace Hexagon::Orion::Cloud::Model
{
	class CloudJob;
	class CloudSetup;
	class CloudScan;
	class CloudBundle;
	class CloudTag;
}

namespace Hexagon::Orion::Cloud::Model::CustomMetadata
{
	using GetNodeDetailsFn = std::unique_ptr<Node>(IGraphQLManager::*)(const Base::Uuid &) const;

	/// Primary template — intentionally undefined.
	/// Using an unsupported type will produce a compile-time error.
	template<typename T>
	struct CustomMetadataFactory;

	template<>
	struct CustomMetadataFactory<CloudJob>
	{
		static std::shared_ptr<ICustomMetadataSerializer> CreateSerializer();
		static std::shared_ptr<ICustomMetadataDeserializer> CreateDeserializer();
		static constexpr GetNodeDetailsFn GetNodeDetailsFn()
		{
			return &IGraphQLManager::GetSceneDetails;
		}
		static constexpr NodeType GetNodeType()
		{
			return NodeType::Scene;
		}
		static constexpr const char *GetLogTag()
		{
			return "[CloudJob]";
		}
	};

	template<>
	struct CustomMetadataFactory<CloudSetup>
	{
		static std::shared_ptr<ICustomMetadataSerializer> CreateSerializer();
		static std::shared_ptr<ICustomMetadataDeserializer> CreateDeserializer();
		static constexpr GetNodeDetailsFn GetNodeDetailsFn()
		{
			return &IGraphQLManager::GetSceneNodeDetails;
		}
		static constexpr NodeType GetNodeType()
		{
			return NodeType::SceneGroupNode;
		}
		static constexpr const char *GetLogTag()
		{
			return "[CloudSetup]";
		}
	};

	template<>
	struct CustomMetadataFactory<CloudScan>
	{
		static std::shared_ptr<ICustomMetadataSerializer> CreateSerializer();
		static std::shared_ptr<ICustomMetadataDeserializer> CreateDeserializer();
		static constexpr GetNodeDetailsFn GetNodeDetailsFn()
		{
			return &IGraphQLManager::GetSceneNodeDetails;
		}
		static constexpr NodeType GetNodeType()
		{
			return NodeType::SceneLeafNode;
		}
		static constexpr const char *GetLogTag()
		{
			return "[CloudScan]";
		}
	};

	template<>
	struct CustomMetadataFactory<CloudBundle>
	{
		static std::shared_ptr<ICustomMetadataSerializer> CreateSerializer();
		static std::shared_ptr<ICustomMetadataDeserializer> CreateDeserializer();
		static constexpr GetNodeDetailsFn GetNodeDetailsFn()
		{
			return &IGraphQLManager::GetSceneNodeDetails;
		}
		static constexpr NodeType GetNodeType()
		{
			return NodeType::SceneGroupNode;
		}
		static constexpr const char *GetLogTag()
		{
			return "[CloudBundle]";
		}
	};

	template<>
	struct CustomMetadataFactory<CloudTag>
	{
		static std::shared_ptr<ICustomMetadataSerializer> CreateSerializer();
		static std::shared_ptr<ICustomMetadataDeserializer> CreateDeserializer();
		static constexpr GetNodeDetailsFn GetNodeDetailsFn()
		{
			return nullptr;
		}
		static constexpr NodeType GetNodeType()
		{
			return NodeType::LabelAnnotation;
		}
		static constexpr const char *GetLogTag()
		{
			return "[CloudTag]";
		}
	};
}

#endif // __HEXAGON_ORION_CLOUD_CUSTOM_METADATA_FACTORY_H__
