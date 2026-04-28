//------------------------------------------------------------
// Name: SceneNodeFactory.h
//
// Description: Header for SceneNodeFactory class
// Copyright (c) 2025, Leica Geosystems.  All rights reserved.
//------------------------------------------------------------
#ifndef __HEXAGON_ORION_CLOUD_MODEL_SCENE_NODE_FACTORY_H__
#define __HEXAGON_ORION_CLOUD_MODEL_SCENE_NODE_FACTORY_H__

#include "SceneNode.h"
#include "SceneLeafNode.h"
#include "SceneRootNode.h"

namespace Hexagon::Orion::Cloud::Model
{
	class SceneNodeFactory
	{
	public:
		static std::unique_ptr<Node> Create(const std::string &typeName)
		{
			if (typeName == "SceneLeafNodeOutput")
			{
				auto node = SceneLeafNode::Create();
				node->SetType(NodeType::SceneLeafNode);
				return node;
			}
			else if (typeName == "SceneGroupNodeOutput")
			{
				auto node = SceneNode::Create();
				node->SetType(NodeType::SceneGroupNode);
				return node;
			}
			else if (typeName == "SceneRootNodeOutput")
			{
				auto node = SceneRootNode::Create();
				node->SetType(NodeType::SceneRootNode);
				return node;
			}
			// TODO: Return error node
			return nullptr;
		}
	private:
		SceneNodeFactory() = delete;
	};
}

#endif // __HEXAGON_ORION_CLOUD_MODEL_SCENE_NODE_FACTORY_H__
