//------------------------------------------------------------
// Name: AnnotationCreateMutationParser.h
//
// Description: AnnotationCreateMutationParser header - common parser
//              for annotation mutation responses
// Copyright (c) 2026, Leica Geosystems.  All rights reserved.
//------------------------------------------------------------

#ifndef __HEXAGON_ORION_CLOUD_PARSER_ANNOTATION_CREATE_MUTATION_PARSER_H__
#define __HEXAGON_ORION_CLOUD_PARSER_ANNOTATION_CREATE_MUTATION_PARSER_H__

#include "Cloud/Model/Node.h"
#include "Cloud/Parsers/IInternalParser.h"
#include "Cloud/Parsers/IResponseParser.h"

#include <memory>
#include <string>
#include <functional>

namespace Hexagon::Orion::Cloud::Parser
{
	class AnnotationCreateMutationParser : public IResponseParser
	{
	public:
		using Ptr = std::shared_ptr<AnnotationCreateMutationParser>;
		using NodeFactory = std::function<Model::Node::Ptr()>;
		using InternalParserFactory = std::function<std::shared_ptr<IInternalParser>()>;

		static Ptr Create(const std::string &responseKey, NodeFactory nodeFactory, InternalParserFactory parserFactory);

		~AnnotationCreateMutationParser();

		Model::Node::Ptr Parse(const std::string &response) override;

	private:
		AnnotationCreateMutationParser(const std::string &responseKey, NodeFactory nodeFactory, InternalParserFactory parserFactory);

		struct Impl;
		std::unique_ptr<Impl> m_pImpl;
	};
}

#endif // __HEXAGON_ORION_CLOUD_PARSER_ANNOTATION_CREATE_MUTATION_PARSER_H__
