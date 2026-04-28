//------------------------------------------------------------
// Name: AnnotationCategoriesQueryParser.h
//
// Description: AnnotationCategoriesQueryParser header
// Copyright (c) 2026, Leica Geosystems.  All rights reserved.
//------------------------------------------------------------

#ifndef __HEXAGON_ORION_CLOUD_PARSER_ANNOTATION_CATEGORIES_QUERY_PARSER_H__
#define __HEXAGON_ORION_CLOUD_PARSER_ANNOTATION_CATEGORIES_QUERY_PARSER_H__

#include "Cloud/Model/Node.h"
#include "IResponseParser.h"

namespace Hexagon::Orion::Cloud::Parser
{
	class AnnotationCategoriesQueryParser : public IResponseParser
	{
	public:
		using Ptr = std::shared_ptr<AnnotationCategoriesQueryParser>;

		~AnnotationCategoriesQueryParser() override;

		static Ptr Create();

		Model::Node::Ptr Parse(const std::string &response) override;

	private:
		AnnotationCategoriesQueryParser();
		AnnotationCategoriesQueryParser(const AnnotationCategoriesQueryParser &) = delete;
		AnnotationCategoriesQueryParser &operator=(const AnnotationCategoriesQueryParser &) = delete;

		struct Impl;
		std::unique_ptr<Impl> m_pImpl;
	};
}

#endif // __HEXAGON_ORION_CLOUD_PARSER_ANNOTATION_CATEGORIES_QUERY_PARSER_H__
