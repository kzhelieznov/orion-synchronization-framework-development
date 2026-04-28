//------------------------------------------------------------
// Name: Node.h
//
// Description: Header for Node class
// Copyright (c) 2025, Leica Geosystems.  All rights reserved.
//------------------------------------------------------------
#ifndef __HEXAGON_ORION_CLOUD_MODEL_NODE_H__
#define __HEXAGON_ORION_CLOUD_MODEL_NODE_H__

#include "Base/Uuid.h"
#include <cstdint>
#include <memory>
#include <string>
#include <vector>

namespace Hexagon::Orion::Cloud::Model
{
	enum class NodeType
	{
		Project,
		Folder,
		Asset,
		Scene,
		SceneRootNode,
		SceneGroupNode,
		SceneLeafNode,
		SceneLock,
		LabelAnnotation,
		LocksContainer,
		LimitingBoxAnnotation,
		MeasurementAnnotation,
		AnnotationCategory,
		AnnotationLabel,
		AnnotationCategoriesContainer,
		CategoryValue,
		Result,
		Error,
		CustomMetadata,
		Thumbnail,
		Undefined
	};

	class Node;
	class INodeVisitor
	{
	public:
		virtual ~INodeVisitor() = default;
		virtual void Visit(const Node &node) = 0;
	};

	class Node
	{
	public:
		using Ptr = std::unique_ptr<Node>;
		using ChildrenList = std::vector<Ptr>;
		struct Lock
		{
			Base::Uuid id;
			std::string name;
			Base::Uuid owner;
			bool transactionLock;
		};
		virtual ~Node() = default;

		static Ptr Create()
		{
			return Ptr(new Node);
		}

		void AddChild(Ptr &&node)
		{
			m_children.emplace_back(std::move(node));
		}

		virtual void Traverse(INodeVisitor &visitor)
		{
			for (const auto &child : m_children)
			{
				visitor.Visit(*child.get());
				child->Traverse(visitor);
			}
		}

		virtual std::unique_ptr<Node> Clone()
		{
			auto newNode = Create();
			CloneInternal(*newNode.get());
			return newNode;
		}

		const Base::Uuid &GetId() const
		{
			return m_commonData.uuid;
		}

		const Base::Uuid &GetOriginalId() const
		{
			return m_commonData.originalId;
		}

		const std::string &GetName() const
		{
			return m_commonData.name;
		}

		uint64_t GetModificationTime() const
		{
			return m_commonData.modificationTime;
		}

		uint64_t GetCascadeModificationTime() const
		{
			return m_commonData.cascadeModificationTime.value_or(m_commonData.modificationTime);
		}

		uint64_t GetCreationTime() const
		{
			return m_commonData.creationTime;
		}

		const Base::Uuid &GetCreatorId() const
		{
			return m_commonData.creatorId;
		}

		const Base::Uuid &GetLastEditorId() const
		{
			return m_commonData.lastEditorId;
		}

		bool IsDefault() const
		{
			return m_commonData.isDefault;
		}

		const std::optional<Lock> &GetLock() const
		{
			return m_commonData.lock;
		}

		NodeType GetType() const
		{
			return m_commonData.type;
		}

		const ChildrenList &GetChildren() const
		{
			return m_children;
		}

		void SetId(const Base::Uuid &nodeId)
		{
			m_commonData.uuid = nodeId;
		}

		void SetOriginalId(const Base::Uuid &originalId)
		{
			m_commonData.originalId = originalId;
		}

		void SetName(const std::string &name)
		{
			m_commonData.name = name;
		}

		void SetModificationTime(uint64_t modificationTime)
		{
			m_commonData.modificationTime = modificationTime;
		}

		void SetCascadeModificationTime(uint64_t cascadeModificationTime)
		{
			m_commonData.cascadeModificationTime = cascadeModificationTime;
		}

		void SetCreationTime(uint64_t creationTime)
		{
			m_commonData.creationTime = creationTime;
		}

		void SetCreatorId(const Base::Uuid &creatorId)
		{
			m_commonData.creatorId = creatorId;
		}

		void SetLastEditorId(const Base::Uuid &lastEditorId)
		{
			m_commonData.lastEditorId = lastEditorId;
		}

		void SetType(NodeType type)
		{
			m_commonData.type = type;
		}

		void SetDefault(bool isDefault)
		{
			m_commonData.isDefault = isDefault;
		}

		void SetLock(const Lock &lock)
		{
			m_commonData.lock = lock;
		}

	protected:
		Node() = default;
		virtual void CloneInternal(Node &other)
		{
			other.m_commonData = m_commonData;
			for (const auto &child : m_children)
			{
				auto newChild = child->Clone();
				other.AddChild(std::move(newChild));
			}
		}
	private:
		Node(const Node&) = delete;
		Node &operator=(const Node&) = delete;

		struct CommonData
		{
			Base::Uuid uuid;
			Base::Uuid originalId;
			Base::Uuid creatorId;
			Base::Uuid lastEditorId;
			std::string name;
			NodeType type = NodeType::Undefined;
			uint64_t creationTime;
			uint64_t modificationTime;
			std::optional<uint64_t> cascadeModificationTime;
			bool isDefault = true;
			std::optional<Lock> lock;
		};
		CommonData m_commonData;
		ChildrenList m_children;
	};
}

#endif // __HEXAGON_ORION_CLOUD_MODEL_NODE_H__
