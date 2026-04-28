//------------------------------------------------------------
// Name: CreateThumbnailParser.cpp
//
// Description: CreateThumbnailParser class implementation
// Copyright (c) 2025, Leica Geosystems.  All rights reserved.
//------------------------------------------------------------

#include "Base/Converters.h"
#include "Cloud/Model/ErrorNode.h"
#include "Cloud/Model/ThumbnailNode.h"
#include "Cloud/Parsers/CreateThumbnailParser.h"
#include "Cloud/Parsers/CommonKeys.h"
#include <nlohmann/json.hpp>


namespace Hexagon::Orion::Cloud::Parser
{
	namespace
	{
		constexpr auto kCreateMutationKey = "createThumbnail";
	}
	using Node = Model::Node;
	struct CreateThumbnailParser::Impl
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
				const auto &output = responseData[kCreateMutationKey];
				if (!output.contains(kIdKey))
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


				Base::Uuid thumbnailId(output[kIdKey].get<std::string>());
				std::string thumbnailLocation = output[kThumbnailLocationKey].get<std::string>();
				std::string uploadUrl = output[kUploadUrlKey].get<std::string>();
				uint64_t signatureValidityTime = Base::Converters::ToTimestamp(output[kThumbnailSignatureValidityKey].get<std::string>());
				auto thumbnailNode = Model::ThumbnailNode::Create(thumbnailLocation, uploadUrl, signatureValidityTime);
				thumbnailNode->SetId(thumbnailId);

				return thumbnailNode;
			}
			catch (const std::exception &e)
			{
				return Model::ErrorNode::Create(e.what());
			}
		}
	private:

	};

	CreateThumbnailParser::CreateThumbnailParser() : m_pImpl(std::make_unique<Impl>())
	{
	}

	CreateThumbnailParser::~CreateThumbnailParser() = default;

	CreateThumbnailParser::Ptr CreateThumbnailParser::Create()
	{
		return Ptr(new CreateThumbnailParser());
	}

	Node::Ptr CreateThumbnailParser::Parse(const std::string &response)
	{
		return m_pImpl->Parse(response);
	}
}
