//------------------------------------------------------------
// Name: CategoryValueNode.h
//
// Description: Header for CategoryValueNode class
// Copyright (c) 2026, Leica Geosystems.  All rights reserved.
//------------------------------------------------------------
#ifndef __HEXAGON_ORION_CLOUD_MODEL_CATEGORY_VALUE_NODE_H__
#define __HEXAGON_ORION_CLOUD_MODEL_CATEGORY_VALUE_NODE_H__

#include "Node.h"

#include <string>

namespace Hexagon::Orion::Cloud::Model
{
	class CategoryValueNode : public Node
	{
	public:
		using Ptr = std::unique_ptr<CategoryValueNode>;
		~CategoryValueNode() = default;

		static Ptr Create()
		{
			return Ptr(new CategoryValueNode);
		}

		Node::Ptr Clone() override
		{
			auto newNode = CategoryValueNode::Create();
			CloneInternal(*newNode.get());
			return newNode;
		}

		const std::string &GetValue() const
		{
			return m_value;
		}

		const std::string &GetColor() const
		{
			return m_color;
		}

		void SetValue(const std::string &value)
		{
			m_value = value;
		}

		void SetColor(const std::string &color)
		{
			m_color = color;
		}

	protected:
		CategoryValueNode()
		{
			SetType(NodeType::CategoryValue);
		}

		void CloneInternal(Node &other) override
		{
			Node::CloneInternal(other);
			auto &valueNode = static_cast<CategoryValueNode &>(other);
			valueNode.m_value = m_value;
			valueNode.m_color = m_color;
		}

	private:
		std::string m_value;
		std::string m_color;
	};
}

#endif // __HEXAGON_ORION_CLOUD_MODEL_CATEGORY_VALUE_NODE_H__
