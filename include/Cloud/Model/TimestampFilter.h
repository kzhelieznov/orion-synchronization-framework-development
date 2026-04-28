//------------------------------------------------------------
// Name: TimestampFilter.h
//
// Description: Header for TimestampFilter class
// Copyright (c) 2025, Leica Geosystems.  All rights reserved.
//------------------------------------------------------------
#ifndef __HEXAGON_ORION_CLOUD_TIMESTAMP_FILTER_H__
#define __HEXAGON_ORION_CLOUD_TIMESTAMP_FILTER_H__

#include "Node.h"
#include <vector>

namespace Hexagon::Orion::Cloud
{
	using Node = Model::Node;
	class TimestampFilter : public Model::INodeVisitor
	{
		using Ptr = std::shared_ptr<TimestampFilter>;
	public:
		explicit TimestampFilter(uint64_t timestamp) : m_timestamp(timestamp) {}
		~TimestampFilter() = default;

		void Visit(const Node &node) override
		{
			if (node.GetCommonData().modificationTime > m_timestamp)
			{
				m_filterResult.emplace_back(&node);
			}
		}

		const std::vector<const Node *> &GetResult() const
		{
			return m_filterResult;
		}

	private:

		TimestampFilter(const TimestampFilter&) = delete;
		TimestampFilter &operator=(const TimestampFilter&) = delete;

		uint64_t m_timestamp;
		std::vector<const Node *> m_filterResult;
	};
}

#endif // __HEXAGON_ORION_CLOUD_TIMESTAMP_FILTER_H__
