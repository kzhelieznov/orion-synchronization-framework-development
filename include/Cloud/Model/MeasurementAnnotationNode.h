//------------------------------------------------------------
// Name: MeasurementAnnotationNode.h
//
// Description: Header for MeasurementAnnotationNode class
// Copyright (c) 2026, Leica Geosystems.  All rights reserved.
//------------------------------------------------------------
#ifndef __HEXAGON_ORION_CLOUD_MODEL_MEASUREMENT_ANNOTATION_NODE_H__
#define __HEXAGON_ORION_CLOUD_MODEL_MEASUREMENT_ANNOTATION_NODE_H__

#include "AnnotationNode.h"

namespace Hexagon::Orion::Cloud::Model
{
	class MeasurementAnnotationNode : public AnnotationNode
	{
	public:
		using Ptr = std::unique_ptr<MeasurementAnnotationNode>;
		~MeasurementAnnotationNode() override = default;

		static Ptr Create()
		{
			return Ptr(new MeasurementAnnotationNode);
		}

		Node::Ptr Clone() override
		{
			auto newNode = MeasurementAnnotationNode::Create();
			CloneInternal(*newNode.get());
			return newNode;
		}

		const std::vector<Helpers::Math::Vector3d> &GetPoints() const
		{
			return m_points;
		}

		void SetPoints(const std::vector<Helpers::Math::Vector3d> &points)
		{
			m_points = points;
		}

		void AddPoint(const Helpers::Math::Vector3d &point)
		{
			m_points.push_back(point);
		}

		const std::string &GetMeasurementType() const
		{
			return m_measurementType;
		}

		void SetMeasurementType(const std::string &measurementType)
		{
			m_measurementType = measurementType;
		}

	protected:
		MeasurementAnnotationNode()
		{
			SetType(NodeType::MeasurementAnnotation);
		}

		void CloneInternal(Node &other) override
		{
			AnnotationNode::CloneInternal(other);
			auto &annotationNode = static_cast<MeasurementAnnotationNode &>(other);
			annotationNode.m_points = m_points;
			annotationNode.m_measurementType = m_measurementType;
		}

	private:
		std::vector<Helpers::Math::Vector3d> m_points;
		std::string m_measurementType;
	};
}

#endif // __HEXAGON_ORION_CLOUD_MODEL_MEASUREMENT_ANNOTATION_NODE_H__
