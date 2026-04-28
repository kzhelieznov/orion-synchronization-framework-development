//------------------------------------------------------------
// Name: DeleteWithIdAsResultParser.h
//
// Description: Header for DeleteWithIdAsResultParser class
// Copyright (c) 2026, Leica Geosystems.  All rights reserved.
//------------------------------------------------------------
#ifndef __HEXAGON_ORION_CLOUD_PARSER_DELETE_WITH_ID_AS_RESULT_H__
#define __HEXAGON_ORION_CLOUD_PARSER_DELETE_WITH_ID_AS_RESULT_H__

#include "Cloud/Model/Node.h"
#include "IResponseParser.h"

namespace Hexagon::Orion::Cloud::Parser
{
	class DeleteWithIdAsResultParser : public IResponseParser
	{
		using Ptr = std::shared_ptr<DeleteWithIdAsResultParser>;
	public:
		~DeleteWithIdAsResultParser();

		static Ptr Create();

		Model::Node::Ptr Parse(const std::string &response) override;

	private:
		DeleteWithIdAsResultParser();
		DeleteWithIdAsResultParser(const DeleteWithIdAsResultParser&) = delete;
		DeleteWithIdAsResultParser &operator=(const DeleteWithIdAsResultParser&) = delete;

		struct Impl;
		std::unique_ptr<Impl> m_pImpl;
	};
}


#endif // __HEXAGON_ORION_CLOUD_PARSER_DELETE_WITH_ID_AS_RESULT_H__
