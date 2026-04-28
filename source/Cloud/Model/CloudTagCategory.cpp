//------------------------------------------------------------
// Name: CloudTagCategory.cpp
//
// Description: CloudTagCategory class implementation
// Copyright (c) 2026, Leica Geosystems.  All rights reserved.
//------------------------------------------------------------

#include "Cloud/Model/CloudTagCategory.h"
#include "Cloud/Model/AnnotationCategoryNode.h"
#include "Cloud/Model/CategoryValueNode.h"
#include "Cloud/GraphQLManager.h"
#include "Cloud/SessionManager.h"
#include "Configuration/ConfigurationManager.h"
#include "SynchronizationFramework.h"

#include "Base/Logger.h"

namespace Hexagon::Orion::Cloud::Model
{
	CloudTagCategory::CloudTagCategory() : CloudObject(DataModel::DataType::TagCategory)
	{
	}

	bool CloudTagCategory::Load()
	{
		auto &framework = SynchronizationFramework::GetInstance();
		auto &graphQLManager = framework.GetGraphQLManager();
		auto &configurationManager = framework.GetConfigurationManager();
		auto projectId = configurationManager.GetCurrentProjectId();
		Base::Logger::Log(Base::LogLevel::Warning, "[CloudTagCategory] Loading tag field directly is very inefficient");;
		if (auto node = graphQLManager.GetAnnotationCategories(projectId))
		{
			for (const auto &child : node->GetChildren())
			{
				if (child && child->GetType() == NodeType::AnnotationCategory && child->GetId() == GetId())
				{
					return LoadFromNode(*child);
				}
			}
		}
		return false;
	}

	bool CloudTagCategory::LoadFromNode(const Node &node)
	{
		if (node.GetType() != NodeType::AnnotationCategory)
		{
			Base::Logger::Log(Base::LogLevel::Error, "[CloudTagCategory] LoadFromNode: expected AnnotationCategory node, got different type");
			return false;
		}

		SetLocalId(GetModelId(node.GetId()));
		SetOriginalId(node.GetId());
		SetModificationTime(node.GetModificationTime());
		SetName(node.GetName());

		const auto &categoryNode = static_cast<const AnnotationCategoryNode &>(node);
		SetPriority(categoryNode.GetPriority());

		m_values.clear();
		for (const auto &child : node.GetChildren())
		{
			if (!child || child->GetType() != NodeType::CategoryValue)
			{
				continue;
			}

			const auto &valueNode = static_cast<const CategoryValueNode &>(*child);
			TagCategoryValue value;
			value.m_id = valueNode.GetId();
			value.m_value = valueNode.GetValue();
			value.m_color = valueNode.GetColor();
			m_values.push_back(value);
		}

		OnLoad();
		return true;
	}

	CloudTagCategory::Ptr CloudTagCategory::Load(const Base::Uuid &objectId)
	{
		auto tagCategory = std::make_shared<CloudTagCategory>();
		tagCategory->SetId(objectId);
		return tagCategory->Load() ? tagCategory : nullptr;
	}

	CloudObject::LoadedObjects CloudTagCategory::DeepLoad()
	{
		Base::Logger::Log(Base::LogLevel::Info, "[CloudTagCategory] DeepLoad is not implemented for this type");
		return {};
	}

	bool CloudTagCategory::Store()
	{
		if (GetProjectId().IsNull())
		{
			Base::Logger::Log(Base::LogLevel::Error, "[CloudTagCategory] Cannot store tag category without project ID");
			return false;
		}

		auto &framework = SynchronizationFramework::GetInstance();
		auto &graphQLManager = framework.GetGraphQLManager();

		std::vector<CategoryValue> categoryValues;
		for (const auto &value : m_values)
		{
			categoryValues.push_back({value.m_id, value.m_value, value.m_color});
		}

		auto processResult = [this](const Node *node) -> bool
		{
			if (!node)
			{
				Base::Logger::Log(Base::LogLevel::Error,
					"[CloudTagCategory] Failed to create category: " + GetName());
				return false;
			}

			// The response contains a container node with the category as a child
			if (node->GetChildren().size() != 1)
			{
				Base::Logger::Log(Base::LogLevel::Error,
					"[CloudTagCategory] Unexpected response structure when creating category: " + GetName());
				return false;
			}

			if (node->GetChildren().front()->GetType() != NodeType::AnnotationCategory)
			{
				Base::Logger::Log(Base::LogLevel::Error,
					"[CloudTagCategory] Unexpected node type in response when creating category: " + GetName());
				return false;
			}

			const auto &annotationCategoryNode = static_cast<const AnnotationCategoryNode &>(*node->GetChildren().front());
			SetId(annotationCategoryNode.GetId());
			SetOriginalId(annotationCategoryNode.GetId());
			SetPriority(annotationCategoryNode.GetPriority());
			SetModificationTime(annotationCategoryNode.GetModificationTime());
			m_values.clear();
			m_values.reserve(annotationCategoryNode.GetChildren().size());
			for (const auto &valueChild : annotationCategoryNode.GetChildren())
			{
				if (valueChild->GetType() != NodeType::CategoryValue)
				{
					Base::Logger::Log(Base::LogLevel::Error,
						"[CloudTagCategory] Unexpected node type in category values response when creating category: " + GetName());
					return false;
				}
				const auto &valueNode = static_cast<const CategoryValueNode &>(*valueChild);
				TagCategoryValue value;
				value.m_id = valueNode.GetId();
				value.m_value = valueNode.GetValue();
				value.m_color = valueNode.GetColor();
				m_values.push_back(value);
			}
			return true;
		};

		if (GetId().IsNull())
		{
			auto node = graphQLManager.CreateAnnotationCategory(
				GetProjectId(),
				GetName(),
				m_priority,
				categoryValues);

			if (!processResult(node.get()))
			{
				return false;
			}

		}
		else
		{
			auto node = graphQLManager.UpdateAnnotationCategory(
				GetId(),
				GetName(),
				m_priority,
				categoryValues);

			if (!processResult(node.get()))
			{
				return false;
			}
		}

		return true;
	}

	bool CloudTagCategory::Remove()
	{
		auto &framework = SynchronizationFramework::GetInstance();
		auto &graphQLManager = framework.GetGraphQLManager();

		if (auto result = graphQLManager.DeleteAnnotationCategory(GetId()))
		{
			return true;
		}
		return false;
	}
}
