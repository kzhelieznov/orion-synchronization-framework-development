//------------------------------------------------------------
// Name: CloudTagCategory.h
//
// Description: Header for CloudTagCategory class
// Copyright (c) 2026, Leica Geosystems.  All rights reserved.
//------------------------------------------------------------

#ifndef __HEXAGON_ORION_CLOUD_MODEL_CLOUD_TAG_CATEGORY_H__
#define __HEXAGON_ORION_CLOUD_MODEL_CLOUD_TAG_CATEGORY_H__

#include "CloudObject.h"

#include <memory>
#include <string>
#include <vector>

namespace Hexagon::Orion::Cloud::Model
{
	struct TagCategoryValue
	{
		Base::Uuid m_id;
		std::string m_value;
		std::string m_color;
	};

	class CloudTagCategory : public CloudObject
	{
	public:
		using Ptr = std::shared_ptr<CloudTagCategory>;

		CloudTagCategory();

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
			auto newTagCategory = std::make_shared<CloudTagCategory>();
			CloneInternal(newTagCategory);
			return newTagCategory;
		}

		int GetPriority() const
		{
			return m_priority;
		}

		void SetPriority(int priority)
		{
			m_priority = priority;
		}

		const std::vector<TagCategoryValue> &GetValues() const
		{
			return m_values;
		}

		void SetValues(const std::vector<TagCategoryValue> &values)
		{
			m_values = values;
		}

		void AddValue(const TagCategoryValue &value)
		{
			m_values.push_back(value);
		}

	protected:
		void CloneInternal(CloudObject::Ptr object) override
		{
			CloudObject::CloneInternal(object);
			auto &tagCategory = static_cast<CloudTagCategory &>(*object);
			tagCategory.m_projectId = m_projectId;
			tagCategory.m_priority = m_priority;
			tagCategory.m_values = m_values;
		}

	private:
		CloudTagCategory(const CloudTagCategory &) = delete;
		CloudTagCategory &operator=(const CloudTagCategory &) = delete;

		Base::Uuid m_projectId;
		int m_priority = 0;
		std::vector<TagCategoryValue> m_values;
	};
}

#endif // __HEXAGON_ORION_CLOUD_MODEL_CLOUD_TAG_CATEGORY_H__
