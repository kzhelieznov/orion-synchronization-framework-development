//------------------------------------------------------------
// Name: ErrorNode.h
//
// Description: Header for ErrorNode class
// Copyright (c) 2025, Leica Geosystems.  All rights reserved.
//------------------------------------------------------------
#ifndef __HEXAGON_ORION_CLOUD_MODEL_ERROR_NODE_H__
#define __HEXAGON_ORION_CLOUD_MODEL_ERROR_NODE_H__

#include "Node.h"
#include <string>

namespace Hexagon::Orion::Cloud::Model
{

	using RequestError = std::runtime_error;

	class ErrorNode : public Node
	{
	public:
		using Ptr = std::unique_ptr<ErrorNode>;
		~ErrorNode() = default;

		static Ptr Create(const std::string &message)
		{
			return Ptr(new ErrorNode(message));
		}

		Node::Ptr Clone() override
		{
			auto newNode = ErrorNode::Create(m_message);
			CloneInternal(*newNode.get());
			return newNode;
		}

		const std::string &GetMessage() const
		{
			return m_message;
		}

	protected:
		ErrorNode(const std::string &message) : m_message(message)
		{
			SetType(NodeType::Error);
		}
	private:
		ErrorNode(const ErrorNode&) = delete;
		ErrorNode &operator=(const ErrorNode&) = delete;

		const std::string m_message;
	};
}

#endif // __HEXAGON_ORION_CLOUD_MODEL_ERROR_NODE_H__
