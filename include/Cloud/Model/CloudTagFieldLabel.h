//------------------------------------------------------------
// Name: CloudTagFieldLabel.h
//
// Description: Header for CloudTagFieldLabel class
// Copyright (c) 2026, Leica Geosystems.  All rights reserved.
//------------------------------------------------------------

#ifndef __HEXAGON_ORION_CLOUD_MODEL_CLOUD_TAG_FIELD_LABEL_H__
#define __HEXAGON_ORION_CLOUD_MODEL_CLOUD_TAG_FIELD_LABEL_H__

#include "CloudObject.h"

#include <memory>
#include <string>

namespace Hexagon::Orion::Cloud::Model
{
	class CloudTagFieldLabel : public CloudObject
	{
	public:
		using Ptr = std::shared_ptr<CloudTagFieldLabel>;

		CloudTagFieldLabel();

		const Base::Uuid &GetProjectId() const
		{
			return m_projectId;
		}

		void SetProjectId(const Base::Uuid &projectId)
		{
			m_projectId = projectId;
		}

		static Ptr Load(const Base::Uuid &objectId);
		bool Load() override;
		bool LoadFromNode(const Node &node) override;
		LoadedObjects DeepLoad() override;
		bool Store() override;
		bool Remove() override;
		CloudObject::Ptr Clone() override
		{
			auto newTagFieldLabel = std::make_shared<CloudTagFieldLabel>();
			CloneInternal(newTagFieldLabel);
			return newTagFieldLabel;
		}

		int GetPriority() const
		{
			return m_priority;
		}

		void SetPriority(int priority)
		{
			m_priority = priority;
		}

	protected:
		void CloneInternal(CloudObject::Ptr object) override
		{
			CloudObject::CloneInternal(object);
			auto &tagFieldLabel = static_cast<CloudTagFieldLabel &>(*object);
			tagFieldLabel.m_projectId = m_projectId;
			tagFieldLabel.m_priority = m_priority;
		}

	private:
		CloudTagFieldLabel(const CloudTagFieldLabel &) = delete;
		CloudTagFieldLabel &operator=(const CloudTagFieldLabel &) = delete;

		Base::Uuid m_projectId;
		int m_priority = 0;
	};
}

#endif // __HEXAGON_ORION_CLOUD_MODEL_CLOUD_TAG_FIELD_LABEL_H__
