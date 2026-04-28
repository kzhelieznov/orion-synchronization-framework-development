//------------------------------------------------------------
// Name: ObjectIndexDeserializer.h
//
// Description: Header for ObjectIndexDeserializer
// Copyright (c) 2025, Leica Geosystems.  All rights reserved.
//------------------------------------------------------------
#ifndef __HEXAGON_ORION_CLOUD_MODEL_PERSISTENCE_OBJECT_INDEX_DESERIALIZER_H__
#define __HEXAGON_ORION_CLOUD_MODEL_PERSISTENCE_OBJECT_INDEX_DESERIALIZER_H__

#include "Base/Uuid.h"
#include "Cloud/Model/CloudObject.h"
#include <memory>
#include <unordered_map>

namespace Hexagon::Orion::Cloud::Model::Persistence
{
	class ObjectIndexDeserializer
	{
	public:
		using Ptr = std::shared_ptr<ObjectIndexDeserializer>;

		ObjectIndexDeserializer();
		~ObjectIndexDeserializer();

		static Ptr Create();

		bool Deserialize(const std::filesystem::path &filePath, std::unordered_map<Base::Uuid, Model::CloudObject::Ptr> &objects);

	private:
		ObjectIndexDeserializer(const ObjectIndexDeserializer&) = delete;
		ObjectIndexDeserializer &operator=(const ObjectIndexDeserializer&) = delete;

		struct Impl;
		std::unique_ptr<Impl> m_pImpl;
	};
}

#endif // __HEXAGON_ORION_CLOUD_MODEL_PERSISTENCE_OBJECT_INDEX_DESERIALIZER_H__
