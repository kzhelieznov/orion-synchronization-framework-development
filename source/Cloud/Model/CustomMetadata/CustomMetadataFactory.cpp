//------------------------------------------------------------
// Name: CustomMetadataFactory.cpp
//
// Description: CustomMetadataFactory specialization implementations
// Copyright (c) 2026, Leica Geosystems.  All rights reserved.
//------------------------------------------------------------

#include "Cloud/Model/CustomMetadata/CustomMetadataFactory.h"
#include "Cloud/Model/CustomMetadata/JobMetadataSerializer.h"
#include "Cloud/Model/CustomMetadata/JobMetadataDeserializer.h"
#include "Cloud/Model/CustomMetadata/SetupMetadataSerializer.h"
#include "Cloud/Model/CustomMetadata/SetupMetadataDeserializer.h"
#include "Cloud/Model/CustomMetadata/ScanMetadataSerializer.h"
#include "Cloud/Model/CustomMetadata/ScanMetadataDeserializer.h"
#include "Cloud/Model/CustomMetadata/BundleMetadataSerializer.h"
#include "Cloud/Model/CustomMetadata/BundleMetadataDeserializer.h"
#include "Cloud/Model/CustomMetadata/TagMetadataSerializer.h"
#include "Cloud/Model/CustomMetadata/TagMetadataDeserializer.h"

namespace Hexagon::Orion::Cloud::Model::CustomMetadata
{
	std::shared_ptr<ICustomMetadataSerializer> CustomMetadataFactory<CloudJob>::CreateSerializer()
	{
		return JobMetadataSerializer::Create();
	}
	std::shared_ptr<ICustomMetadataDeserializer> CustomMetadataFactory<CloudJob>::CreateDeserializer()
	{
		return JobMetadataDeserializer::Create();
	}

	std::shared_ptr<ICustomMetadataSerializer> CustomMetadataFactory<CloudSetup>::CreateSerializer()
	{
		return SetupMetadataSerializer::Create();
	}
	std::shared_ptr<ICustomMetadataDeserializer> CustomMetadataFactory<CloudSetup>::CreateDeserializer()
	{
		return SetupMetadataDeserializer::Create();
	}

	std::shared_ptr<ICustomMetadataSerializer> CustomMetadataFactory<CloudScan>::CreateSerializer()
	{
		return ScanMetadataSerializer::Create();
	}
	std::shared_ptr<ICustomMetadataDeserializer> CustomMetadataFactory<CloudScan>::CreateDeserializer()
	{
		return ScanMetadataDeserializer::Create();
	}

	std::shared_ptr<ICustomMetadataSerializer> CustomMetadataFactory<CloudBundle>::CreateSerializer()
	{
		return BundleMetadataSerializer::Create();
	}
	std::shared_ptr<ICustomMetadataDeserializer> CustomMetadataFactory<CloudBundle>::CreateDeserializer()
	{
		return BundleMetadataDeserializer::Create();
	}

	std::shared_ptr<ICustomMetadataSerializer> CustomMetadataFactory<CloudTag>::CreateSerializer()
	{
		return TagMetadataSerializer::Create();
	}
	std::shared_ptr<ICustomMetadataDeserializer> CustomMetadataFactory<CloudTag>::CreateDeserializer()
	{
		return TagMetadataDeserializer::Create();
	}
}
