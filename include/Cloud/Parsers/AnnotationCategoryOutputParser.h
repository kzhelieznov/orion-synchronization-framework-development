//------------------------------------------------------------
// Name: AnnotationCategoryOutputParser.h
//
// Description: AnnotationCategoryOutputParser header
// Copyright (c) 2026, Leica Geosystems.  All rights reserved.
//------------------------------------------------------------

#ifndef __HEXAGON_ORION_CLOUD_PARSER_ANNOTATION_CATEGORY_OUTPUT_PARSER_H__
#define __HEXAGON_ORION_CLOUD_PARSER_ANNOTATION_CATEGORY_OUTPUT_PARSER_H__

#include "Cloud/Model/Node.h"
#include "IInternalParser.h"

namespace Hexagon::Orion::Cloud::Parser
{
	class AnnotationCategoryOutputParser : public IInternalParser
	{
	public:
		using Ptr = std::shared_ptr<AnnotationCategoryOutputParser>;

		~AnnotationCategoryOutputParser() override;

		static Ptr Create();

		Model::Node &Parse(const nlohmann::json &object, Model::Node &node) override;

	private:
		AnnotationCategoryOutputParser();
		AnnotationCategoryOutputParser(const AnnotationCategoryOutputParser &) = delete;
		AnnotationCategoryOutputParser &operator=(const AnnotationCategoryOutputParser &) = delete;

		struct Impl;
		std::unique_ptr<Impl> m_pImpl;
	};
}

#endif // __HEXAGON_ORION_CLOUD_PARSER_ANNOTATION_CATEGORY_OUTPUT_PARSER_H__
