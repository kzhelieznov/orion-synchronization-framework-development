//------------------------------------------------------------
// Name: LimitingBoxAnnotationNode.h
//
// Description: Header for LimitingBoxAnnotationNode class
// Copyright (c) 2026, Leica Geosystems.  All rights reserved.
//------------------------------------------------------------
#ifndef __HEXAGON_ORION_CLOUD_MODEL_LIMITING_BOX_ANNOTATION_NODE_H__
#define __HEXAGON_ORION_CLOUD_MODEL_LIMITING_BOX_ANNOTATION_NODE_H__

#include "AnnotationNode.h"

namespace Hexagon::Orion::Cloud::Model
{
	struct LimitingBoxBounds
	{
		Helpers::Math::Vector3d min {0.0};
		Helpers::Math::Vector3d max {0.0};
		Helpers::Math::Vector3d offset {0.0};
		Helpers::Math::Vector3d rotation {0.0};
	};

	class LimitingBoxAnnotationNode : public AnnotationNode
	{
	public:
		using Ptr = std::unique_ptr<LimitingBoxAnnotationNode>;
		~LimitingBoxAnnotationNode() override = default;

		static Ptr Create()
		{
			return Ptr(new LimitingBoxAnnotationNode);
		}

		Node::Ptr Clone() override
		{
			auto newNode = LimitingBoxAnnotationNode::Create();
			CloneInternal(*newNode.get());
			return newNode;
		}

		const LimitingBoxBounds &GetBounds() const
		{
			return m_bounds;
		}
		void SetBounds(const LimitingBoxBounds &bounds)
		{
			m_bounds = bounds;
		}

		const Helpers::Math::Vector3d &GetMin() const
		{
			return m_bounds.min;
		}
		void SetMin(const Helpers::Math::Vector3d &min)
		{
			m_bounds.min = min;
		}

		const Helpers::Math::Vector3d &GetMax() const
		{
			return m_bounds.max;
		}
		void SetMax(const Helpers::Math::Vector3d &max)
		{
			m_bounds.max = max;
		}

		const Helpers::Math::Vector3d &GetOffset() const
		{
			return m_bounds.offset;
		}
		void SetOffset(const Helpers::Math::Vector3d &offset)
		{
			m_bounds.offset = offset;
		}

		const Helpers::Math::Vector3d &GetRotation() const
		{
			return m_bounds.rotation;
		}
		void SetRotation(const Helpers::Math::Vector3d &rotation)
		{
			m_bounds.rotation = rotation;
		}

	protected:
		LimitingBoxAnnotationNode()
		{
			SetType(NodeType::LimitingBoxAnnotation);
		}

		void CloneInternal(Node &other) override
		{
			AnnotationNode::CloneInternal(other);
			auto &annotationNode = static_cast<LimitingBoxAnnotationNode &>(other);
			annotationNode.m_bounds = m_bounds;
		}

	private:
		LimitingBoxBounds m_bounds;
	};
}

#endif // __HEXAGON_ORION_CLOUD_MODEL_LIMITING_BOX_ANNOTATION_NODE_H__
