//------------------------------------------------------------
// Name: UploadThumbnailParser.cpp
//
// Description: UploadThumbnailParser class implementation
// Copyright (c) 2025, Leica Geosystems.  All rights reserved.
//------------------------------------------------------------

#include "Base/Converters.h"
#include "Cloud/Model/ErrorNode.h"
#include "Cloud/Model/ThumbnailNode.h"
#include "Cloud/Parsers/UploadThumbnailToAnnotationParser.h"
#include "Cloud/Parsers/CommonKeys.h"
#include <nlohmann/json.hpp>


namespace Hexagon::Orion::Cloud::Parser
{
	namespace
	{
		constexpr auto kUploadThumbnailKey = "uploadThumbnail";
	}
	using Node = Model::Node;
	struct UploadThumbnailParser::Impl
	{
		Impl()
		{

		}

		Node::Ptr Parse(const std::string &response)
		{
			using json = nlohmann::json;

			try
			{
				const auto jsonData = json::parse(response);

				if (jsonData.contains(kErrorsKey))
				{
					const auto &errors = jsonData[kErrorsKey];
					if (errors.contains(kMessageKey))
					{
						throw Model::RequestError(errors[kMessageKey].get<std::string>());
					}
					else
					{
						throw Model::RequestError("Unknown request error");
					}
				}
				const auto &responseData = jsonData[kDataKey];
				const auto &output = responseData[kUploadThumbnailKey];
				if (!output.contains(kUploadUrlKey))
				{
					if (output.contains(kMessageKey))
					{
						throw Model::RequestError(output[kMessageKey].get<std::string>());
					}
					else
					{
						throw Model::RequestError("Unknown request error");
					}
				}

				std::string location = output[kPathKey].get<std::string>();
				std::string uploadUrl = output[kUploadUrlKey].get<std::string>();
				auto node = Model::ThumbnailNode::Create(location, uploadUrl);

				return node;
			}
			catch (const std::exception &e)
			{
				return Model::ErrorNode::Create(e.what());
			}
		}
	private:

	};

	UploadThumbnailParser::UploadThumbnailParser() : m_pImpl(std::make_unique<Impl>())
	{
	}

	UploadThumbnailParser::~UploadThumbnailParser() = default;

	UploadThumbnailParser::Ptr UploadThumbnailParser::Create()
	{
		return Ptr(new UploadThumbnailParser());
	}

	Node::Ptr UploadThumbnailParser::Parse(const std::string &response)
	{
		return m_pImpl->Parse(response);
	}
}
