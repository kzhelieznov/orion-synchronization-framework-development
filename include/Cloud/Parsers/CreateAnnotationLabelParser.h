//------------------------------------------------------------
// Name: CreateAnnotationLabelParser.h
//
// Description: CreateAnnotationLabelParser header
// Copyright (c) 2026, Leica Geosystems.  All rights reserved.
//------------------------------------------------------------

#ifndef __HEXAGON_ORION_CLOUD_PARSER_CREATE_ANNOTATION_LABEL_PARSER_H__
#define __HEXAGON_ORION_CLOUD_PARSER_CREATE_ANNOTATION_LABEL_PARSER_H__

#include "Cloud/Model/Node.h"
#include "IResponseParser.h"

namespace Hexagon::Orion::Cloud::Parser
{
	class CreateAnnotationLabelParser : public IResponseParser
	{
	public:
		using Ptr = std::shared_ptr<CreateAnnotationLabelParser>;

		~CreateAnnotationLabelParser() override;

		static Ptr Create();

		Model::Node::Ptr Parse(const std::string &response) override;

	private:
		CreateAnnotationLabelParser();
		CreateAnnotationLabelParser(const CreateAnnotationLabelParser &) = delete;
		CreateAnnotationLabelParser &operator=(const CreateAnnotationLabelParser &) = delete;

		struct Impl;
		std::unique_ptr<Impl> m_pImpl;
	};
}

#endif // __HEXAGON_ORION_CLOUD_PARSER_CREATE_ANNOTATION_LABEL_PARSER_H__
