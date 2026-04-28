//------------------------------------------------------------
// Name: CustomDocumentsOutputParser.h
//
// Description: Header for CustomDocumentsOutputParser class
// Copyright (c) 2026, Leica Geosystems.  All rights reserved.
//------------------------------------------------------------
#ifndef __HEXAGON_ORION_CLOUD_PARSERS_CUSTOM_DOCUMENTS_OUTPUT_PARSER_H__
#define __HEXAGON_ORION_CLOUD_PARSERS_CUSTOM_DOCUMENTS_OUTPUT_PARSER_H__

#include "IInternalParser.h"

#include <memory>

namespace Hexagon::Orion::Cloud::Parser
{
	class CustomDocumentsOutputParser : public IInternalParser
	{
	public:
		using Ptr = std::shared_ptr<CustomDocumentsOutputParser>;

		~CustomDocumentsOutputParser() override;

		static Ptr Create();

		Model::Node &Parse(const nlohmann::json &jsonObject, Model::Node &node) override;

	private:
		CustomDocumentsOutputParser();

		struct Impl;
		std::unique_ptr<Impl> m_pImpl;
	};
}

#endif // __HEXAGON_ORION_CLOUD_PARSERS_CUSTOM_DOCUMENTS_OUTPUT_PARSER_H__
