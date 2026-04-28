//------------------------------------------------------------
// Name: PersistenceTests.cpp
//
// Description: Tests for object serializers/deserializers
// Copyright (c) 2026, Leica Geosystems.  All rights reserved.
//------------------------------------------------------------

#include <Cloud/Model/CloudTag.h>
#include <Cloud/Model/CloudTagCategory.h>
#include <Cloud/Model/CloudTagFieldLabel.h>
#include <Cloud/Model/Persistence/CloudTagSerializer.h>
#include <Cloud/Model/Persistence/CloudTagDeserializer.h>
#include <Cloud/Model/Persistence/CloudTagCategorySerializer.h>
#include <Cloud/Model/Persistence/CloudTagCategoryDeserializer.h>
#include <Cloud/Model/Persistence/CloudTagFieldLabelSerializer.h>
#include <Cloud/Model/Persistence/CloudTagFieldLabelDeserializer.h>

#include <Base/Uuid.h>

#include <gtest/gtest.h>
#include <nlohmann/json.hpp>

using namespace Hexagon::Orion;
using namespace Hexagon::Orion::Cloud::Model;
using namespace Hexagon::Orion::Cloud::Model::Persistence;

class PersistenceTest : public testing::Test
{
protected:

	TagAttachment CreateAttachment(const std::string &mimeType,
				       AttachmentType type,
				       const std::string &uri = "https://example.com/file",
				       size_t fileSize = 1024)
	{
		TagAttachment attachment;
		attachment.m_uuid = Base::Uuid::Random();
		attachment.m_originalId = Base::Uuid::Random();
		attachment.m_MIMEType = mimeType;
		attachment.m_uri = uri;
		attachment.m_uploadUrl = "https://upload.example.com";
		attachment.m_attachmentType = type;
		attachment.m_fileReference.m_size = fileSize;
		attachment.m_fileReference.m_referencedAsset = Base::Uuid::Random();
		attachment.m_fileReference.m_uri = uri;
		attachment.m_fileReference.m_localFileReference = "/tmp/file";
		attachment.m_fileReference.m_checksum = "checksum";
		attachment.m_fileReference.m_visible = true;
		attachment.m_thumbnail.m_id = Base::Uuid::Random();
		attachment.m_thumbnail.m_name = "thumb.jpg";
		attachment.m_thumbnail.m_lastModificationTime = 500;
		attachment.m_thumbnail.m_isSynchronized = true;
		return attachment;
	}

	CloudTag::TagThumbnail CreateThumbnail()
	{
		CloudTag::TagThumbnail thumbnail;
		thumbnail.m_id = Base::Uuid::Random();
		thumbnail.m_name = "tag_thumb.jpg";
		thumbnail.m_lastModificationTime = 999;
		thumbnail.m_isSynchronized = false;
		thumbnail.m_downloadUrl = "https://example.com/thumb.jpg";
		return thumbnail;
	}

	CloudTag::Ptr CreateTag(const std::string &name = "TestTag",
				const std::vector<TagAttachment> &attachments = {},
				const std::vector<TagCategoryAssignment> &categories = {},
				const std::vector<TagField> &fields = {})
	{
		auto tag = std::make_shared<CloudTag>();
		PopulateBaseFields(*tag, name);
		tag->SetOwnerId(Base::Uuid::Random());
		tag->SetParentId(Base::Uuid::Random());
		tag->SetPosition({1.0, 2.0, 3.0});
		tag->SetCameraPosition({4.0, 5.0, 6.0});

		for (const auto &att : attachments)
			tag->AddAttachment(att);
		tag->SetCategories(categories);
		tag->SetTagFields(fields);

		return tag;
	}

	CloudTagCategory::Ptr CreateCategory(const std::string &name = "Priority",
					     int priority = 5,
					     const std::vector<TagCategoryValue> &values = {})
	{
		auto category = std::make_shared<CloudTagCategory>();
		PopulateBaseFields(*category, name);
		category->SetProjectId(Base::Uuid::Random());
		category->SetPriority(priority);
		category->SetValues(values);
		return category;
	}

	TagCategoryValue CreateCategoryValue(const std::string &value, const std::string &color)
	{
		return {Base::Uuid::Random(), value, color};
	}

	CloudTagFieldLabel::Ptr CreateFieldLabel(const std::string &name = "Inspector",
						 int priority = 3)
	{
		auto fieldLabel = std::make_shared<CloudTagFieldLabel>();
		PopulateBaseFields(*fieldLabel, name);
		fieldLabel->SetProjectId(Base::Uuid::Random());
		fieldLabel->SetPriority(priority);
		return fieldLabel;
	}

	CloudTagSerializer::Ptr tagSerializer = CloudTagSerializer::Create();
	CloudTagDeserializer::Ptr tagDeserializer = CloudTagDeserializer::Create();
	CloudTagCategorySerializer::Ptr categorySerializer = CloudTagCategorySerializer::Create();
	CloudTagCategoryDeserializer::Ptr categoryDeserializer = CloudTagCategoryDeserializer::Create();
	CloudTagFieldLabelSerializer::Ptr fieldLabelSerializer = CloudTagFieldLabelSerializer::Create();
	CloudTagFieldLabelDeserializer::Ptr fieldLabelDeserializer = CloudTagFieldLabelDeserializer::Create();

private:
	void PopulateBaseFields(CloudObject &object, const std::string &name)
	{
		object.SetId(Base::Uuid::Random());
		object.SetLocalId(Base::Uuid::Random());
		object.SetOriginalId(Base::Uuid::Random());
		object.SetModificationTime(1000);
		object.SetCascadeModificationTime(2000);
		object.SetName(name);
		object.SetDescription(name + " description");
		object.SetOwner("owner1");
		object.SetVisible(true);
		object.SetDeleted(false);
		object.SetHasLocalModifications(false);
		object.SetCustomMetadataVersion(1);
		object.SetCustomMetadataId(Base::Uuid::Random());
	}
};

// ---------------------------------------------------------------------------
// CloudTag
// ---------------------------------------------------------------------------

TEST_F(PersistenceTest, CloudTag_SerializeDeserializeRoundTrip)
{
	auto att = CreateAttachment("image/jpeg", AttachmentType::Picture);
	TagField field{Base::Uuid::Random(), "John Doe"};
	auto tag = CreateTag("FullTag",
		{att},
		{{Base::Uuid::Random(), "High"}, {Base::Uuid::Random(), "Open"}},
		{field});
	tag->SetThumbnail(CreateThumbnail());

	std::string json = tagSerializer->SerializeToString(*tag);
	auto result = std::dynamic_pointer_cast<CloudTag>(tagDeserializer->DeserializeFromString(json));

	ASSERT_NE(result, nullptr);
	EXPECT_EQ(result->GetId(), tag->GetId());
	EXPECT_EQ(result->GetName(), "FullTag");
	EXPECT_EQ(result->GetDescription(), "FullTag description");
	EXPECT_EQ(result->GetOwnerId(), tag->GetOwnerId());
	EXPECT_EQ(result->GetParentId(), tag->GetParentId());
	EXPECT_DOUBLE_EQ(result->GetPosition().x, 1.0);
	EXPECT_DOUBLE_EQ(result->GetPosition().y, 2.0);
	EXPECT_DOUBLE_EQ(result->GetPosition().z, 3.0);
	EXPECT_DOUBLE_EQ(result->GetCameraPosition().x, 4.0);
	EXPECT_DOUBLE_EQ(result->GetCameraPosition().y, 5.0);
	EXPECT_DOUBLE_EQ(result->GetCameraPosition().z, 6.0);

	ASSERT_EQ(result->GetAttachments().size(), 1);
	EXPECT_EQ(result->GetAttachments()[0].m_uuid, att.m_uuid);
	EXPECT_EQ(result->GetAttachments()[0].m_MIMEType, "image/jpeg");
	EXPECT_EQ(result->GetAttachments()[0].m_attachmentType, AttachmentType::Picture);
	EXPECT_EQ(result->GetAttachments()[0].m_fileReference.m_size, 1024);
	EXPECT_EQ(result->GetAttachments()[0].m_fileReference.m_checksum, "checksum");
	EXPECT_EQ(result->GetAttachments()[0].m_thumbnail.m_name, "thumb.jpg");

	ASSERT_EQ(result->GetCategories().size(), 2);
	EXPECT_EQ(result->GetCategories()[0].second, "High");
	EXPECT_EQ(result->GetCategories()[1].second, "Open");

	ASSERT_EQ(result->GetTagFields().size(), 1);
	EXPECT_EQ(result->GetTagFields()[0].m_fieldLabelId, field.m_fieldLabelId);
	EXPECT_EQ(result->GetTagFields()[0].m_value, "John Doe");

	EXPECT_EQ(result->GetThumbnail().m_name, "tag_thumb.jpg");
	EXPECT_EQ(result->GetThumbnail().m_downloadUrl, "https://example.com/thumb.jpg");
}

TEST_F(PersistenceTest, CloudTag_MultipleAttachments)
{
	auto tag = CreateTag("MultiAtt", {
		CreateAttachment("image/jpeg", AttachmentType::Picture),
		CreateAttachment("application/pdf", AttachmentType::Document, "https://example.com/doc.pdf", 2048)
	});

	std::string json = tagSerializer->SerializeToString(*tag);
	auto result = std::dynamic_pointer_cast<CloudTag>(tagDeserializer->DeserializeFromString(json));

	ASSERT_NE(result, nullptr);
	ASSERT_EQ(result->GetAttachments().size(), 2);
	EXPECT_EQ(result->GetAttachments()[0].m_attachmentType, AttachmentType::Picture);
	EXPECT_EQ(result->GetAttachments()[1].m_attachmentType, AttachmentType::Document);
	EXPECT_EQ(result->GetAttachments()[1].m_fileReference.m_size, 2048);
}

TEST_F(PersistenceTest, CloudTag_EmptyAttachments)
{
	auto tag = CreateTag("NoAtt");
	std::string json = tagSerializer->SerializeToString(*tag);
	auto result = std::dynamic_pointer_cast<CloudTag>(tagDeserializer->DeserializeFromString(json));

	ASSERT_NE(result, nullptr);
	EXPECT_TRUE(result->GetAttachments().empty());
}

TEST_F(PersistenceTest, CloudTag_EmptyCategories)
{
	auto tag = CreateTag("NoCat", {CreateAttachment("image/png", AttachmentType::Picture)});
	std::string json = tagSerializer->SerializeToString(*tag);
	auto result = std::dynamic_pointer_cast<CloudTag>(tagDeserializer->DeserializeFromString(json));

	ASSERT_NE(result, nullptr);
	EXPECT_TRUE(result->GetCategories().empty());
}

TEST_F(PersistenceTest, CloudTag_EmptyFields)
{
	auto tag = CreateTag("NoFields", {CreateAttachment("image/png", AttachmentType::Picture)});
	std::string json = tagSerializer->SerializeToString(*tag);
	auto result = std::dynamic_pointer_cast<CloudTag>(tagDeserializer->DeserializeFromString(json));

	ASSERT_NE(result, nullptr);
	EXPECT_TRUE(result->GetTagFields().empty());
}

TEST_F(PersistenceTest, CloudTag_AllEmptyArrays)
{
	auto tag = CreateTag("EmptyArrays");
	std::string json = tagSerializer->SerializeToString(*tag);
	auto result = std::dynamic_pointer_cast<CloudTag>(tagDeserializer->DeserializeFromString(json));

	ASSERT_NE(result, nullptr);
	EXPECT_TRUE(result->GetAttachments().empty());
	EXPECT_TRUE(result->GetCategories().empty());
	EXPECT_TRUE(result->GetTagFields().empty());
	EXPECT_EQ(result->GetName(), "EmptyArrays");
}

TEST_F(PersistenceTest, CloudTag_WithoutThumbnail)
{
	auto tag = CreateTag("NoThumb", {
		CreateAttachment("image/jpeg", AttachmentType::Picture)
	});

	std::string json = tagSerializer->SerializeToString(*tag);
	auto result = std::dynamic_pointer_cast<CloudTag>(tagDeserializer->DeserializeFromString(json));

	ASSERT_NE(result, nullptr);
	EXPECT_EQ(result->GetName(), "NoThumb");
	EXPECT_EQ(result->GetParentId(), tag->GetParentId());
	EXPECT_TRUE(result->GetThumbnail().m_id.IsNull());
	EXPECT_TRUE(result->GetThumbnail().m_name.empty());
	EXPECT_TRUE(result->GetThumbnail().m_downloadUrl.empty());
	ASSERT_EQ(result->GetAttachments().size(), 1);
	EXPECT_EQ(result->GetAttachments()[0].m_attachmentType, AttachmentType::Picture);
}

TEST_F(PersistenceTest, CloudTag_MalformedJsonReturnsNull)
{
	EXPECT_EQ(tagDeserializer->DeserializeFromString("not json at all"), nullptr);
}

TEST_F(PersistenceTest, CloudTag_MissingParentIdReturnsNull)
{
	auto tag = CreateTag();
	std::string json = tagSerializer->SerializeToString(*tag);
	auto jsonObj = nlohmann::json::parse(json);
	jsonObj.erase("parentId");
	EXPECT_EQ(tagDeserializer->DeserializeFromString(jsonObj.dump()), nullptr);
}

TEST_F(PersistenceTest, CloudTag_MalformedAttachmentArrayReturnsNull)
{
	auto tag = CreateTag("Broken", {CreateAttachment("image/png", AttachmentType::Picture)});
	std::string json = tagSerializer->SerializeToString(*tag);
	auto jsonObj = nlohmann::json::parse(json);
	jsonObj["attachments"] = "not_an_array";
	EXPECT_EQ(tagDeserializer->DeserializeFromString(jsonObj.dump()), nullptr);
}

TEST_F(PersistenceTest, CloudTag_MalformedCategoryEntryReturnsNull)
{
	auto tag = CreateTag("Broken", {}, {{Base::Uuid::Random(), "High"}});
	std::string json = tagSerializer->SerializeToString(*tag);
	auto jsonObj = nlohmann::json::parse(json);
	jsonObj["categories"] = nlohmann::json::array({{{"valueId", "High"}}});
	EXPECT_EQ(tagDeserializer->DeserializeFromString(jsonObj.dump()), nullptr);
}

TEST_F(PersistenceTest, CloudTag_MalformedPositionReturnsNull)
{
	auto tag = CreateTag();
	std::string json = tagSerializer->SerializeToString(*tag);
	auto jsonObj = nlohmann::json::parse(json);
	jsonObj["position"] = "not_a_vector";
	EXPECT_EQ(tagDeserializer->DeserializeFromString(jsonObj.dump()), nullptr);
}

// ---------------------------------------------------------------------------
// CloudTagCategory
// ---------------------------------------------------------------------------

TEST_F(PersistenceTest, CloudTagCategory_SerializeDeserializeRoundTrip)
{
	auto category = CreateCategory("Priority", 5, {
		CreateCategoryValue("High", "#FF0000"),
		CreateCategoryValue("Medium", "#FFFF00"),
		CreateCategoryValue("Low", "#00FF00")
	});

	std::string json = categorySerializer->SerializeToString(*category);
	auto result = std::dynamic_pointer_cast<CloudTagCategory>(categoryDeserializer->DeserializeFromString(json));

	ASSERT_NE(result, nullptr);
	EXPECT_EQ(result->GetId(), category->GetId());
	EXPECT_EQ(result->GetName(), "Priority");
	EXPECT_EQ(result->GetProjectId(), category->GetProjectId());
	EXPECT_EQ(result->GetPriority(), 5);

	ASSERT_EQ(result->GetValues().size(), 3);
	for (size_t i = 0; i < 3; ++i)
	{
		EXPECT_EQ(result->GetValues()[i].m_id, category->GetValues()[i].m_id);
		EXPECT_EQ(result->GetValues()[i].m_value, category->GetValues()[i].m_value);
		EXPECT_EQ(result->GetValues()[i].m_color, category->GetValues()[i].m_color);
	}
}

TEST_F(PersistenceTest, CloudTagCategory_EmptyValues)
{
	auto category = CreateCategory("EmptyCat", 1);
	std::string json = categorySerializer->SerializeToString(*category);
	auto result = std::dynamic_pointer_cast<CloudTagCategory>(categoryDeserializer->DeserializeFromString(json));

	ASSERT_NE(result, nullptr);
	EXPECT_TRUE(result->GetValues().empty());
	EXPECT_EQ(result->GetName(), "EmptyCat");
	EXPECT_EQ(result->GetPriority(), 1);
}

TEST_F(PersistenceTest, CloudTagCategory_SingleValue)
{
	auto category = CreateCategory("Status", 1, {CreateCategoryValue("Open", "#0000FF")});
	std::string json = categorySerializer->SerializeToString(*category);
	auto result = std::dynamic_pointer_cast<CloudTagCategory>(categoryDeserializer->DeserializeFromString(json));

	ASSERT_NE(result, nullptr);
	ASSERT_EQ(result->GetValues().size(), 1);
	EXPECT_EQ(result->GetValues()[0].m_value, "Open");
	EXPECT_EQ(result->GetValues()[0].m_color, "#0000FF");
}

TEST_F(PersistenceTest, CloudTagCategory_MalformedJsonReturnsNull)
{
	EXPECT_EQ(categoryDeserializer->DeserializeFromString("{broken json"), nullptr);
}

TEST_F(PersistenceTest, CloudTagCategory_MissingProjectIdReturnsNull)
{
	auto category = CreateCategory("Cat", 1, {CreateCategoryValue("V", "#000")});
	std::string json = categorySerializer->SerializeToString(*category);
	auto jsonObj = nlohmann::json::parse(json);
	jsonObj.erase("projectId");
	EXPECT_EQ(categoryDeserializer->DeserializeFromString(jsonObj.dump()), nullptr);
}

TEST_F(PersistenceTest, CloudTagCategory_MissingPriorityReturnsNull)
{
	auto category = CreateCategory("Cat", 1, {CreateCategoryValue("V", "#000")});
	std::string json = categorySerializer->SerializeToString(*category);
	auto jsonObj = nlohmann::json::parse(json);
	jsonObj.erase("priority");
	EXPECT_EQ(categoryDeserializer->DeserializeFromString(jsonObj.dump()), nullptr);
}

TEST_F(PersistenceTest, CloudTagCategory_MalformedValuesArrayReturnsNull)
{
	auto category = CreateCategory("Cat", 1, {CreateCategoryValue("V", "#000")});
	std::string json = categorySerializer->SerializeToString(*category);
	auto jsonObj = nlohmann::json::parse(json);
	jsonObj["values"] = "not_an_array";
	EXPECT_EQ(categoryDeserializer->DeserializeFromString(jsonObj.dump()), nullptr);
}

TEST_F(PersistenceTest, CloudTagCategory_MalformedValueEntryReturnsNull)
{
	auto category = CreateCategory("Cat", 1, {CreateCategoryValue("V", "#000")});
	std::string json = categorySerializer->SerializeToString(*category);
	auto jsonObj = nlohmann::json::parse(json);
	jsonObj["values"] = nlohmann::json::array({
		{{"id", "00000000-0000-0000-0000-000000000001"}, {"value", "High"}}
	});
	EXPECT_EQ(categoryDeserializer->DeserializeFromString(jsonObj.dump()), nullptr);
}

// ---------------------------------------------------------------------------
// CloudTagFieldLabel
// ---------------------------------------------------------------------------

TEST_F(PersistenceTest, CloudTagFieldLabel_SerializeDeserializeRoundTrip)
{
	auto fieldLabel = CreateFieldLabel("Inspector", 3);
	std::string json = fieldLabelSerializer->SerializeToString(*fieldLabel);
	auto result = std::dynamic_pointer_cast<CloudTagFieldLabel>(fieldLabelDeserializer->DeserializeFromString(json));

	ASSERT_NE(result, nullptr);
	EXPECT_EQ(result->GetId(), fieldLabel->GetId());
	EXPECT_EQ(result->GetName(), "Inspector");
	EXPECT_EQ(result->GetDescription(), "Inspector description");
	EXPECT_EQ(result->GetProjectId(), fieldLabel->GetProjectId());
	EXPECT_EQ(result->GetPriority(), 3);
}

TEST_F(PersistenceTest, CloudTagFieldLabel_ZeroPriority)
{
	auto fieldLabel = CreateFieldLabel("Notes", 0);
	std::string json = fieldLabelSerializer->SerializeToString(*fieldLabel);
	auto result = std::dynamic_pointer_cast<CloudTagFieldLabel>(fieldLabelDeserializer->DeserializeFromString(json));

	ASSERT_NE(result, nullptr);
	EXPECT_EQ(result->GetPriority(), 0);
}

TEST_F(PersistenceTest, CloudTagFieldLabel_MalformedJsonReturnsNull)
{
	EXPECT_EQ(fieldLabelDeserializer->DeserializeFromString(""), nullptr);
	EXPECT_EQ(fieldLabelDeserializer->DeserializeFromString("{}not valid"), nullptr);
}

TEST_F(PersistenceTest, CloudTagFieldLabel_MissingProjectIdReturnsNull)
{
	auto fieldLabel = CreateFieldLabel();
	std::string json = fieldLabelSerializer->SerializeToString(*fieldLabel);
	auto jsonObj = nlohmann::json::parse(json);
	jsonObj.erase("projectId");
	EXPECT_EQ(fieldLabelDeserializer->DeserializeFromString(jsonObj.dump()), nullptr);
}

TEST_F(PersistenceTest, CloudTagFieldLabel_MissingPriorityReturnsNull)
{
	auto fieldLabel = CreateFieldLabel();
	std::string json = fieldLabelSerializer->SerializeToString(*fieldLabel);
	auto jsonObj = nlohmann::json::parse(json);
	jsonObj.erase("priority");
	EXPECT_EQ(fieldLabelDeserializer->DeserializeFromString(jsonObj.dump()), nullptr);
}

TEST_F(PersistenceTest, CloudTagFieldLabel_EmptyJsonObjectReturnsNull)
{
	EXPECT_EQ(fieldLabelDeserializer->DeserializeFromString("{}"), nullptr);
}

TEST_F(PersistenceTest, CloudTagFieldLabel_PriorityWrongTypeReturnsNull)
{
	auto fieldLabel = CreateFieldLabel();
	std::string json = fieldLabelSerializer->SerializeToString(*fieldLabel);
	auto jsonObj = nlohmann::json::parse(json);
	jsonObj["priority"] = "not_a_number";
	EXPECT_EQ(fieldLabelDeserializer->DeserializeFromString(jsonObj.dump()), nullptr);
}
