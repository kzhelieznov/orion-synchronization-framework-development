//------------------------------------------------------------
// Name: ProjectSceneNode.h
//
// Description: Header for ProjectSceneNode class
// Copyright (c) 2025, Leica Geosystems.  All rights reserved.
//------------------------------------------------------------
#ifndef __HEXAGON_ORION_CLOUD_MODEL_PROJECT_SCENE_NODE_H__
#define __HEXAGON_ORION_CLOUD_MODEL_PROJECT_SCENE_NODE_H__

#include "Node.h"
#include "Base/Uuid.h"

#include <memory>
#include <string>

namespace Hexagon::Orion::Cloud::Model
{
	enum class ProjectSceneType
	{
		SwarmScanning,
		Alignment,
		Generic
	};

	class ProjectSceneNode : public Node
	{
	public:
		using Ptr = std::unique_ptr<ProjectSceneNode>;
		~ProjectSceneNode() = default;

		static Ptr Create()
		{
			return Ptr(new ProjectSceneNode);
		}

		Node::Ptr Clone() override
		{
			auto newNode = ProjectSceneNode::Create();
			CloneInternal(*newNode.get());
			return newNode;
		}

		ProjectSceneType GetProjectSceneType() const
		{
			return m_projectSceneData.type;
		}

		void SetProjectSceneType(ProjectSceneType type)
		{
			m_projectSceneData.type = type;
		}

		void SetProjectSceneType(const std::string &type)
		{
			if (type == "GENERIC")
			{
				SetProjectSceneType(ProjectSceneType::Generic);
			}
			else if (type == "ALIGNMENT")
			{
				SetProjectSceneType(ProjectSceneType::Alignment);
			}
			if (type == "SWARM_SCANNING")
			{
				SetProjectSceneType(ProjectSceneType::SwarmScanning);
			}
		}

	protected:
		ProjectSceneNode()
		{
			SetType(NodeType::Scene);
		}

		void CloneInternal(Node &other) override
		{
			auto &otherProjectSceneNode = static_cast<ProjectSceneNode&>(other);
			otherProjectSceneNode.m_projectSceneData = m_projectSceneData;
			Node::CloneInternal(other);
		}

	private:
		ProjectSceneNode(const ProjectSceneNode&) = delete;
		ProjectSceneNode &operator=(const ProjectSceneNode&) = delete;

		struct ProjectSceneData
		{
			ProjectSceneType type = ProjectSceneType::Generic;
		};
		ProjectSceneData m_projectSceneData;
	};
}

#endif // __HEXAGON_ORION_CLOUD_MODEL_PROJECT_SCENE_NODE_H__
