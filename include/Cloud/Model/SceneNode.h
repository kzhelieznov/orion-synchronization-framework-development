//------------------------------------------------------------
// Name: SceneNode.h
//
// Description: Header for SceneNode class
// Copyright (c) 2025, Leica Geosystems.  All rights reserved.
//------------------------------------------------------------
#ifndef __HEXAGON_ORION_CLOUD_MODEL_SCENE_NODE_H__
#define __HEXAGON_ORION_CLOUD_MODEL_SCENE_NODE_H__

#include "Base/Uuid.h"
#include "Helpers/MathTypes.h"
#include "Node.h"

#include <cstdint>
#include <memory>
#include <string>

namespace Hexagon::Orion::Cloud::Model
{
	struct Transformation
	{
		Helpers::Math::Vector3d position;
		Helpers::Math::Vector3d rotation;
		Helpers::Math::Vector3d scale;
	};

	struct Thumbnail
	{
		Base::Uuid uuid;
		std::string location;
		uint64_t signatureValidityTime;
	};

	class SceneNode : public Node
	{
	public:
		using Ptr = std::unique_ptr<SceneNode>;
		~SceneNode() = default;

		static Ptr Create()
		{
			return Ptr(new SceneNode);
		}

		Node::Ptr Clone() override
		{
			auto newNode = SceneNode::Create();
			CloneInternal(*newNode.get());
			return newNode;
		}

		const uint64_t GetCreationTime() const
		{
			return m_sceneData.nodeData.creationTime;
		}

		const Base::Uuid &GetEditorId() const
		{
			return m_sceneData.nodeData.editorId;
		}

		const Base::Uuid &GetCreatorId() const
		{
			return m_sceneData.nodeData.creatorId;
		}

		const Base::Uuid &GetParentNodeId() const
		{
			return m_sceneData.nodeData.parentNodeId;
		}

		NodeType GetParentNodeType() const
		{
			return m_sceneData.nodeData.parentType;
		}

		const Base::Uuid &GetParentSceneId() const
		{
			return m_sceneData.nodeData.parentSceneId;
		}

		const Transformation &GetTransformation() const
		{
			return m_sceneData.nodeData.transformation;
		}

		const Thumbnail &GetThumbnail() const
		{
			return m_sceneData.thumbnail;
		}

		bool IsVisible() const
		{
			return m_sceneData.nodeData.visible;
		}

		void SetCreationTime(uint64_t timestamp)
		{
			m_sceneData.nodeData.creationTime = timestamp;
		}

		void SetEditorId(const Base::Uuid &uuid)
		{
			m_sceneData.nodeData.editorId = uuid;
		}

		void SetCreatorId(const Base::Uuid &uuid)
		{
			m_sceneData.nodeData.creatorId = uuid;
		}

		void SetTransformation(const Transformation &transformation)
		{
			m_sceneData.nodeData.transformation = transformation;
		}

		void SetThumbnail(const Thumbnail &thumbnail)
		{
			m_sceneData.thumbnail = thumbnail;
		}

		void SetParentNodeId(const Base::Uuid &parentId)
		{
			m_sceneData.nodeData.parentNodeId = parentId;
		}

		void SetParentNodeType(NodeType parentType)
		{
			m_sceneData.nodeData.parentType = parentType;
		}

		void SetParentScene(const Base::Uuid &parentId)
		{
			m_sceneData.nodeData.parentSceneId = parentId;
		}

		void SetVisible(bool visible)
		{
			m_sceneData.nodeData.visible = visible;
		}
	protected:
		SceneNode() = default;
		void CloneInternal(Node &other) override
		{
			auto &otherSceneNode = static_cast<SceneNode&>(other);
			otherSceneNode.m_sceneData = m_sceneData;
			Node::CloneInternal(other);
		}
	private:
		SceneNode(const SceneNode&) = delete;
		SceneNode &operator=(const SceneNode&) = delete;

		struct SceneNodeData
		{
			uint64_t creationTime;
			Base::Uuid editorId;
			Base::Uuid creatorId;
			Base::Uuid parentNodeId;
			Base::Uuid parentSceneId;
			NodeType parentType;
			Transformation transformation;
			bool visible;
		};

		struct SceneData
		{
			SceneNodeData nodeData;
			Thumbnail thumbnail;
		};
		SceneData m_sceneData;
	};
}

#endif // __HEXAGON_ORION_CLOUD_MODEL_SCENE_NODE_H__
