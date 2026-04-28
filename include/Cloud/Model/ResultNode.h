//------------------------------------------------------------
// Name: ResultNode.h
//
// Description: Header for ResultNode class
// Copyright (c) 2025, Leica Geosystems.  All rights reserved.
//------------------------------------------------------------
#ifndef __HEXAGON_ORION_CLOUD_MODEL_RESULT_NODE_H__
#define __HEXAGON_ORION_CLOUD_MODEL_RESULT_NODE_H__

#include "Node.h"
#include <string>

namespace Hexagon::Orion::Cloud::Model
{

	enum class Result
	{
		Fail,
		Success
	};

	class ResultNode : public Node
	{
	public:
		using Ptr = std::unique_ptr<ResultNode>;
		~ResultNode() = default;

		static Ptr Create(bool success)
		{
			return Ptr(new ResultNode(success ? Result::Success : Result::Fail));
		}

		Result GetResult() const
		{
			return m_result;
		}

	protected:
		ResultNode(Result result) : m_result(result)
		{
			SetType(NodeType::Result);
		}
	private:
		ResultNode(const ResultNode&) = delete;
		ResultNode &operator=(const ResultNode&) = delete;

		const Result m_result;
	};
}

#endif // __HEXAGON_ORION_CLOUD_MODEL_RESULT_NODE_H__
