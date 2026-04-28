//------------------------------------------------------------
// Name: SceneRootNode.h
//
// Description: Header for SceneRootNode class
// Copyright (c) 2025, Leica Geosystems.  All rights reserved.
//------------------------------------------------------------
#ifndef __HEXAGON_ORION_CLOUD_MODEL_SCENE_ROOT_NODE_H__
#define __HEXAGON_ORION_CLOUD_MODEL_SCENE_ROOT_NODE_H__

#include "SceneNode.h"

namespace Hexagon::Orion::Cloud::Model
{
	class SceneRootNode : public Node
	{
	public:
		using Ptr = std::unique_ptr<SceneRootNode>;
		~SceneRootNode() = default;

		static Ptr Create()
		{
			return Ptr(new SceneRootNode);
		}

		Node::Ptr Clone() override
		{
			auto newNode = SceneRootNode::Create();
			CloneInternal(*newNode.get());
			return newNode;
		}

		int GetVersion() const
		{
			return m_sceneData.version;
		}

		bool GetDefaultVersion() const
		{
			return m_sceneData.defaultVersion;
		}

		const Base::Uuid &GetSceneId() const
		{
			return m_sceneData.sceneId;
		}

		void SetSceneId(const std::string &sceneId)
		{
			m_sceneData.sceneId = sceneId;
		}

		void SetVersion(int version)
		{
			m_sceneData.version = version;
		}

		void SetDefaultVersion(bool defaultVersion)
		{
			m_sceneData.defaultVersion = defaultVersion;
		}
	protected:
		void CloneInternal(Node &other) override
		{
			auto &otherSceneNode = static_cast<SceneRootNode &>(other);
			otherSceneNode.m_sceneData = m_sceneData;
			Node::CloneInternal(other);
		}
	private:
		SceneRootNode() = default;
		SceneRootNode(const SceneRootNode&) = delete;
		SceneRootNode &operator=(const SceneRootNode&) = delete;

		struct SceneRootData
		{
			int version;
			bool defaultVersion;
			Base::Uuid sceneId;
		};
		SceneRootData m_sceneData;
	};
}

#endif // __HEXAGON_ORION_CLOUD_MODEL_SCENE_ROOT_NODE_H__
