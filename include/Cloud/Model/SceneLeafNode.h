//------------------------------------------------------------
// Name: SceneLeafNode.h
//
// Description: Header for SceneLeafNode class
// Copyright (c) 2025, Leica Geosystems.  All rights reserved.
//------------------------------------------------------------
#ifndef __HEXAGON_ORION_CLOUD_MODEL_SCENE_LEAF_NODE_H__
#define __HEXAGON_ORION_CLOUD_MODEL_SCENE_LEAF_NODE_H__

#include "SceneNode.h"

namespace Hexagon::Orion::Cloud::Model
{
	class SceneLeafNode : public SceneNode
	{
	public:
		using Ptr = std::unique_ptr<SceneLeafNode>;
		~SceneLeafNode() = default;

		static Ptr Create()
		{
			return Ptr(new SceneLeafNode);
		}

		Node::Ptr Clone() override
		{
			auto newNode = SceneLeafNode::Create();
			CloneInternal(*newNode.get());
			return newNode;
		}

		const Base::Uuid &GetAssetReferenceId() const
		{
			return m_sceneLeafData.assetRefId;
		}

		const Base::Uuid &GetAssetId() const
		{
			return m_sceneLeafData.assetId;
		}

		const Base::Uuid &GetGroupedAssetId() const
		{
			return m_sceneLeafData.groupedAssetId;
		}

		void SetAssetReferenceId(const Base::Uuid &assetRefId)
		{
			m_sceneLeafData.assetRefId = assetRefId;
		}

		void SetAssetId(const Base::Uuid &assetId)
		{
			m_sceneLeafData.assetId = assetId;
		}

		void SetGroupedAssetId(const Base::Uuid &groupedAssetId)
		{
			m_sceneLeafData.groupedAssetId = groupedAssetId;
		}
	protected:
		void CloneInternal(Node &other) override
		{
			auto &otherSceneNode = static_cast<SceneLeafNode &>(other);
			otherSceneNode.m_sceneLeafData = m_sceneLeafData;
			SceneNode::CloneInternal(other);
		}
	private:
		SceneLeafNode() = default;
		SceneLeafNode(const SceneLeafNode&) = delete;
		SceneLeafNode &operator=(const SceneLeafNode&) = delete;

		struct SceneLeafData
		{
			Base::Uuid assetRefId;
			Base::Uuid assetId;
			Base::Uuid groupedAssetId;
		};
		SceneLeafData m_sceneLeafData;
	};
}

#endif // __HEXAGON_ORION_CLOUD_MODEL_SCENE_LEAF_NODE_H__
