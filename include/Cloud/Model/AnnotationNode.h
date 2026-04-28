//------------------------------------------------------------
// Name: AnnotationNode.h
//
// Description: Header for AnnotationNode base class
// Copyright (c) 2026, Leica Geosystems.  All rights reserved.
//------------------------------------------------------------
#ifndef __HEXAGON_ORION_CLOUD_MODEL_ANNOTATION_NODE_H__
#define __HEXAGON_ORION_CLOUD_MODEL_ANNOTATION_NODE_H__

#include "Node.h"
#include "Helpers/MathTypes.h"

#include <string>
#include <vector>

namespace Hexagon::Orion::Cloud::Model
{
	struct AnnotationFileData
	{
		Base::Uuid id;
		Base::Uuid originalId;
		std::string fileName;
		std::string mediaType;
		std::string path;
		std::string uploadUrl;
		std::string visualizablePath;
	};

	struct AnnotationLinkData
	{
		std::string link;
	};

	struct AnnotationCategoryData
	{
		enum class CategoryType {
			PredefinedList,
			Text
		};
		CategoryType categoryType;
		Base::Uuid categoryId;
		std::string categoryName;
		std::string color;
		int priority;
		std::string value;
	};

	struct AnnotationLookAt
	{
		double pitch = 0.0;
		double distance = 0.0;
		Helpers::Math::Vector3d ref {0.0};
		double roll = 0.0;
		double yaw = 0.0;
	};

	class AnnotationNode : public Node
	{
	public:
		~AnnotationNode() override = default;

		const std::string &GetTitle() const
		{
			return m_title;
		}

		void SetTitle(const std::string &title)
		{
			m_title = title;
		}

		const std::string &GetDescription() const
		{
			return m_description;
		}
		void SetDescription(const std::string &description)
		{
			m_description = description;
		}

		const AnnotationLookAt &GetLookAt() const
		{
			return m_lookAt;
		}

		void SetLookAt(const AnnotationLookAt &lookAt)
		{
			m_lookAt = lookAt;
		}

		const std::string &GetThumbnailPath() const
		{
			return m_thumbnailPath;
		}
		void SetThumbnailPath(const std::string &thumbnailPath)
		{
			m_thumbnailPath = thumbnailPath;
		}

		const std::vector<AnnotationFileData> &GetFiles() const
		{
			return m_files;
		}
		void SetFiles(std::vector<AnnotationFileData> &&files)
		{
			m_files = std::move(files);
		}
		void AddFile(AnnotationFileData &&file)
		{
			m_files.emplace_back(std::move(file));
		}

		const std::vector<AnnotationLinkData> &GetLinks() const
		{
			return m_links;
		}
		void SetLinks(std::vector<AnnotationLinkData> &&links)
		{
			m_links = std::move(links);
		}
		void AddLink(AnnotationLinkData &&link)
		{
			m_links.emplace_back(std::move(link));
		}

		const std::vector<AnnotationCategoryData> &GetCategories() const
		{
			return m_categories;
		}

		void SetCategories(std::vector<AnnotationCategoryData> &&categories)
		{
			m_categories = std::move(categories);
		}

		void AddCategory(AnnotationCategoryData &&category)
		{
			m_categories.emplace_back(std::move(category));
		}

	protected:
		AnnotationNode() = default;

		void CloneInternal(Node &other) override
		{
			Node::CloneInternal(other);
			auto &annotationNode = static_cast<AnnotationNode &>(other);
			annotationNode.m_title = m_title;
			annotationNode.m_description = m_description;
			annotationNode.m_lookAt = m_lookAt;
			annotationNode.m_thumbnailPath = m_thumbnailPath;
			annotationNode.m_files = m_files;
			annotationNode.m_links = m_links;
			annotationNode.m_categories = m_categories;
		}

	private:
		std::string m_title;
		std::string m_description;
		AnnotationLookAt m_lookAt;
		std::string m_thumbnailPath;
		std::vector<AnnotationFileData> m_files;
		std::vector<AnnotationLinkData> m_links;
		std::vector<AnnotationCategoryData> m_categories;
	};
}

#endif // __HEXAGON_ORION_CLOUD_MODEL_ANNOTATION_NODE_H__
