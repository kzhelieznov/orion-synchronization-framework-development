//------------------------------------------------------------
// Name: CreateLabelAnnotationParser.h
//
// Description: CreateLabelAnnotationParser header
// Copyright (c) 2026, Leica Geosystems.  All rights reserved.
//------------------------------------------------------------
#ifndef __HEXAGON_ORION_CLOUD_PARSER_CREATE_LABEL_ANNOTATION_PARSER_H__
#define __HEXAGON_ORION_CLOUD_PARSER_CREATE_LABEL_ANNOTATION_PARSER_H__

#include "Cloud/Model/Node.h"
#include "IResponseParser.h"

namespace Hexagon::Orion::Cloud::Parser
{
	class CreateLabelAnnotationParser : public IResponseParser
	{
	public:
		using Ptr = std::shared_ptr<CreateLabelAnnotationParser>;

		~CreateLabelAnnotationParser() override;

		static Ptr Create();

		Model::Node::Ptr Parse(const std::string &response) override;

	private:
		CreateLabelAnnotationParser();
		CreateLabelAnnotationParser(const CreateLabelAnnotationParser &) = delete;
		CreateLabelAnnotationParser &operator=(const CreateLabelAnnotationParser &) = delete;

		struct Impl;
		std::unique_ptr<Impl> m_pImpl;
	};
}

#endif // __HEXAGON_ORION_CLOUD_PARSER_CREATE_LABEL_ANNOTATION_PARSER_H__
