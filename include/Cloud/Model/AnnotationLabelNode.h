//------------------------------------------------------------
// Name: AnnotationLabelNode.h
//
// Description: Header for AnnotationLabelNode class
// Copyright (c) 2026, Leica Geosystems.  All rights reserved.
//------------------------------------------------------------
#ifndef __HEXAGON_ORION_CLOUD_MODEL_ANNOTATION_LABEL_NODE_H__
#define __HEXAGON_ORION_CLOUD_MODEL_ANNOTATION_LABEL_NODE_H__

#include "Node.h"

#include <string>

namespace Hexagon::Orion::Cloud::Model
{
	class AnnotationLabelNode : public Node
	{
	public:
		using Ptr = std::unique_ptr<AnnotationLabelNode>;
		~AnnotationLabelNode() = default;

		static Ptr Create()
		{
			return Ptr(new AnnotationLabelNode);
		}

		Node::Ptr Clone() override
		{
			auto newNode = AnnotationLabelNode::Create();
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
		AnnotationLabelNode()
		{
			SetType(NodeType::AnnotationLabel);
		}

		void CloneInternal(Node &other) override
		{
			Node::CloneInternal(other);
			auto &labelNode = static_cast<AnnotationLabelNode &>(other);
			labelNode.m_priority = m_priority;
		}

	private:
		int m_priority = 0;
	};
}

#endif // __HEXAGON_ORION_CLOUD_MODEL_ANNOTATION_LABEL_NODE_H__
