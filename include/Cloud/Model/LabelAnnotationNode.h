//------------------------------------------------------------
// Name: LabelAnnotationNode.h
//
// Description: Header for LabelAnnotationNode class
// Copyright (c) 2026, Leica Geosystems.  All rights reserved.
//------------------------------------------------------------
#ifndef __HEXAGON_ORION_CLOUD_MODEL_LABEL_ANNOTATION_NODE_H__
#define __HEXAGON_ORION_CLOUD_MODEL_LABEL_ANNOTATION_NODE_H__

#include "AnnotationNode.h"

namespace Hexagon::Orion::Cloud::Model
{
	class LabelAnnotationNode : public AnnotationNode
	{
	public:
		using Ptr = std::unique_ptr<LabelAnnotationNode>;
		~LabelAnnotationNode() override = default;

		static Ptr Create()
		{
			return Ptr(new LabelAnnotationNode);
		}

		Node::Ptr Clone() override
		{
			auto newNode = LabelAnnotationNode::Create();
			CloneInternal(*newNode.get());
			return newNode;
		}

		const Helpers::Math::Vector3d &GetPosition() const
		{
			return m_position;
		}

		void SetPosition(const Helpers::Math::Vector3d &position)
		{
			m_position = position;
		}

	protected:
		LabelAnnotationNode()
		{
			SetType(NodeType::LabelAnnotation);
		}

		void CloneInternal(Node &other) override
		{
			AnnotationNode::CloneInternal(other);
			auto &annotationNode = static_cast<LabelAnnotationNode &>(other);
			annotationNode.m_position = m_position;
		}

	private:
		Helpers::Math::Vector3d m_position {0.0};
	};
}

#endif // __HEXAGON_ORION_CLOUD_MODEL_LABEL_ANNOTATION_NODE_H__
