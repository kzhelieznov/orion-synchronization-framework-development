//------------------------------------------------------------
// Name: ObjectIndexSerializer.h
//
// Description: Serializer for CloudBundle objects to JSON text files
// Copyright (c) 2025, Leica Geosystems.  All rights reserved.
//------------------------------------------------------------
#ifndef __HEXAGON_ORION_CLOUD_MODEL_PERSISTENCE_OBJECT_INDEX_SERIALIZER_H__
#define __HEXAGON_ORION_CLOUD_MODEL_PERSISTENCE_OBJECT_INDEX_SERIALIZER_H__

#include "Base/Uuid.h"
#include "Cloud/Model/CloudObject.h"
#include <memory>
#include <unordered_map>

namespace Hexagon::Orion::Cloud::Model::Persistence
{
	class ObjectIndexSerializer
	{
	public:
		using Ptr = std::shared_ptr<ObjectIndexSerializer>;

		ObjectIndexSerializer();
		~ObjectIndexSerializer();

		static Ptr Create();

		bool Serialize(const std::unordered_map<Base::Uuid, Model::CloudObject::Ptr> &objects, const std::filesystem::path &filePath);

	private:
		ObjectIndexSerializer(const ObjectIndexSerializer&) = delete;
		ObjectIndexSerializer &operator=(const ObjectIndexSerializer&) = delete;

		struct Impl;
		std::unique_ptr<Impl> m_pImpl;
	};
}

#endif // __HEXAGON_ORION_CLOUD_MODEL_PERSISTENCE_OBJECT_INDEX_SERIALIZER_H__
