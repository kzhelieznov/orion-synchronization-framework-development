//------------------------------------------------------------
// Name: AnnotationCategoryNode.h
//
// Description: Header for AnnotationCategoryNode class
// Copyright (c) 2026, Leica Geosystems.  All rights reserved.
//------------------------------------------------------------
#ifndef __HEXAGON_ORION_CLOUD_MODEL_ANNOTATION_CATEGORY_NODE_H__
#define __HEXAGON_ORION_CLOUD_MODEL_ANNOTATION_CATEGORY_NODE_H__

#include "Node.h"

#include <string>

namespace Hexagon::Orion::Cloud::Model
{
	class AnnotationCategoryNode : public Node
	{
	public:
		using Ptr = std::unique_ptr<AnnotationCategoryNode>;

		~AnnotationCategoryNode() = default;

		static Ptr Create()
		{
			return Ptr(new AnnotationCategoryNode);
		}

		Node::Ptr Clone() override
		{
			auto newNode = AnnotationCategoryNode::Create();
			CloneInternal(*newNode.get());
			return newNode;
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
		AnnotationCategoryNode()
		{
			SetType(NodeType::AnnotationCategory);
		}

		void CloneInternal(Node &other) override
		{
			Node::CloneInternal(other);
			auto &categoryNode = static_cast<AnnotationCategoryNode &>(other);
			categoryNode.m_priority = m_priority;
		}

	private:
		int m_priority = 0;
	};
}

#endif // __HEXAGON_ORION_CLOUD_MODEL_ANNOTATION_CATEGORY_NODE_H__
