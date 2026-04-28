//------------------------------------------------------------
// Name: CloudTagFieldLabel.cpp
//
// Description: CloudTagFieldLabel class implementation
// Copyright (c) 2026, Leica Geosystems.  All rights reserved.
//------------------------------------------------------------

#include "Cloud/Model/CloudTagFieldLabel.h"
#include "Cloud/Model/AnnotationLabelNode.h"
#include "Cloud/GraphQLManager.h"
#include "Cloud/SessionManager.h"
#include "Configuration/ConfigurationManager.h"
#include "SynchronizationFramework.h"

#include "Base/Logger.h"

namespace Hexagon::Orion::Cloud::Model
{
	CloudTagFieldLabel::CloudTagFieldLabel() : CloudObject(DataModel::DataType::TagFieldLabel)
	{
	}

	bool CloudTagFieldLabel::Load()
	{
		auto &framework = SynchronizationFramework::GetInstance();
		auto &graphQLManager = framework.GetGraphQLManager();
		auto &configurationManager = framework.GetConfigurationManager();
		auto projectId = configurationManager.GetCurrentProjectId();
		Base::Logger::Log(Base::LogLevel::Warning, "[CloudTagFieldLabel] Loading tag field directly is very inefficient");;
		if (auto node = graphQLManager.GetAnnotationCategories(projectId))
		{
			for (const auto &child : node->GetChildren())
			{
				if (child && child->GetType() == NodeType::AnnotationLabel && child->GetId() == GetId())
				{
					return LoadFromNode(*child);
				}
			}
		}
		return false;
	}

	bool CloudTagFieldLabel::LoadFromNode(const Node &node)
	{
		if (node.GetType() != NodeType::AnnotationLabel)
		{
			Base::Logger::Log(Base::LogLevel::Error, "[CloudTagFieldLabel] LoadFromNode: expected AnnotationLabel node, got different type");
			return false;
		}

		SetLocalId(GetModelId(node.GetId()));
		SetOriginalId(node.GetId());
		SetModificationTime(node.GetModificationTime());
		SetName(node.GetName());

		const auto &labelNode = static_cast<const AnnotationLabelNode &>(node);
		SetPriority(labelNode.GetPriority());

		OnLoad();
		return true;
	}

	CloudTagFieldLabel::Ptr CloudTagFieldLabel::Load(const Base::Uuid &objectId)
	{
		auto tagFieldLabel = std::make_shared<CloudTagFieldLabel>();
		tagFieldLabel->SetId(objectId);
		return tagFieldLabel->Load() ? tagFieldLabel : nullptr;
	}

	CloudObject::LoadedObjects CloudTagFieldLabel::DeepLoad()
	{
		Base::Logger::Log(Base::LogLevel::Info, "[CloudTagFieldLabel] DeepLoad is not implemented for this type");
		return {};
	}

	bool CloudTagFieldLabel::Store()
	{
		if (GetProjectId().IsNull())
		{
			Base::Logger::Log(Base::LogLevel::Error, "[CloudTagFieldLabel] Cannot store tag field label without project ID");
			return false;
		}

		auto &framework = SynchronizationFramework::GetInstance();
		auto &graphQLManager = framework.GetGraphQLManager();

		auto processResult = [this](const Node *node) -> bool
		{
			if (!node)
			{
				Base::Logger::Log(Base::LogLevel::Error,
					"[CloudTagFieldLabel] Failed to store field label: " + GetName());
				return false;
			}

			if (node->GetChildren().size() != 1)
			{
				Base::Logger::Log(Base::LogLevel::Error,
					"[CloudTagFieldLabel] Unexpected response structure when storing field label: " + GetName());
				return false;
			}

			if (node->GetChildren().front()->GetType() != NodeType::AnnotationLabel)
			{
				Base::Logger::Log(Base::LogLevel::Error,
					"[CloudTagFieldLabel] Unexpected node type in response when storing field label: " + GetName());
				return false;
			}

			const auto &labelNode = static_cast<const AnnotationLabelNode &>(*node->GetChildren().front());
			SetId(labelNode.GetId());
			SetOriginalId(labelNode.GetId());
			SetPriority(labelNode.GetPriority());
			return true;
		};

		if (GetId().IsNull())
		{
			auto node = graphQLManager.CreateAnnotationLabel(
				GetProjectId(),
				GetName(),
				m_priority);

			if (!processResult(node.get()))
			{
				return false;
			}
		}
		else
		{
			auto node = graphQLManager.UpdateAnnotationLabel(
				GetId(),
				GetName(),
				m_priority);

			if (!processResult(node.get()))
			{
				return false;
			}
		}

		return true;
	}

	bool CloudTagFieldLabel::Remove()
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
