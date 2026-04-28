//------------------------------------------------------------
// Name: CreateAnnotationCategoryParser.h
//
// Description: CreateAnnotationCategoryParser header
// Copyright (c) 2026, Leica Geosystems.  All rights reserved.
//------------------------------------------------------------

#ifndef __HEXAGON_ORION_CLOUD_PARSER_CREATE_ANNOTATION_CATEGORY_PARSER_H__
#define __HEXAGON_ORION_CLOUD_PARSER_CREATE_ANNOTATION_CATEGORY_PARSER_H__

#include "Cloud/Model/Node.h"
#include "IResponseParser.h"

namespace Hexagon::Orion::Cloud::Parser
{
	class CreateAnnotationCategoryParser : public IResponseParser
	{
	public:
		using Ptr = std::shared_ptr<CreateAnnotationCategoryParser>;

		~CreateAnnotationCategoryParser() override;

		static Ptr Create();

		Model::Node::Ptr Parse(const std::string &response) override;

	private:
		CreateAnnotationCategoryParser();
		CreateAnnotationCategoryParser(const CreateAnnotationCategoryParser &) = delete;
		CreateAnnotationCategoryParser &operator=(const CreateAnnotationCategoryParser &) = delete;

		struct Impl;
		std::unique_ptr<Impl> m_pImpl;
	};
}

#endif // __HEXAGON_ORION_CLOUD_PARSER_CREATE_ANNOTATION_CATEGORY_PARSER_H__
