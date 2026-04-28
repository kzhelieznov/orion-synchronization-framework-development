//------------------------------------------------------------
// Name: Json.h
//
// Description: Header for Json
// Copyright (c) 2026, Leica Geosystems.  All rights reserved.
//------------------------------------------------------------

#ifndef __HEXAGON_ORION_HELPERS_JSON_H__
#define __HEXAGON_ORION_HELPERS_JSON_H__

#include "Helpers/MathTypes.h"

#include <nlohmann/json.hpp>

#include <format>
#include <string>
#include <vector>
#include <optional>
#include <span>
#include <stdexcept>
#include <string_view>
#include <type_traits>
#include <filesystem>
#include <unordered_map>
#include <unordered_set>

namespace Hexagon::Orion::Base
{
	class Uuid;
	class Vertex;
}

namespace Hexagon::Orion::Helpers::Json
{
	class JsonException final : public std::runtime_error
	{
	public:

		explicit JsonException(const std::string& message, std::string&& field)
			: std::runtime_error(message)
			, m_field(std::move(field))
		{}

		std::string_view GetField() const noexcept
		{
			return m_field;
		}

	private:
	
		std::string m_field;
	};

	class Reader
	{
	public:

		enum class ErrorFlow
		{
			Skip,
			Interrupt,
		};

		Reader(const nlohmann::json &json)
			: m_json(json)
		{}

		template <typename T>
		std::optional<T> ReadObject(const std::string_view name) const noexcept
		{
			if (std::optional<nlohmann::json> json = ReadObject(name))
			{
				Reader reader{ *json };
				return reader.Read<T>();
			}

			return std::nullopt;
		}

		std::optional<nlohmann::json> ReadObject(const std::string_view name) const noexcept
		{
			const auto it = m_json.get().find(name);

			return it == m_json.get().end()
				? std::nullopt
				: std::make_optional(*it);
		}

		template <typename T, ErrorFlow ERROR_FLOW = ErrorFlow::Interrupt, typename Func>
		std::optional<std::vector<T>> ReadArrayObject(const std::string_view name, Func &&func) const noexcept
		{
			if (std::optional<nlohmann::json> json = ReadObject(name))
			{
				Reader reader{ *json };
				return reader.ReadArray<T, ERROR_FLOW>(std::forward<Func>(func));
			}

			return std::nullopt;
		}

		template <typename T, ErrorFlow ERROR_FLOW = ErrorFlow::Interrupt, typename Func>
		std::optional<std::unordered_set<T>> ReadSetObject(const std::string_view name, Func &&func) const noexcept
		{
			if (std::optional<nlohmann::json> json = ReadObject(name))
			{
				Reader reader{ *json };
				return reader.ReadSet<T, ERROR_FLOW>(std::forward<Func>(func));
			}

			return std::nullopt;
		}

		template <typename KeyT, typename ValT, ErrorFlow ERROR_FLOW = ErrorFlow::Interrupt, typename Func>
		std::optional<std::unordered_map<KeyT, ValT>> ReadAssocMapObject(const std::string_view name, Func &&func) const noexcept
		{
			if (std::optional<nlohmann::json> json = ReadObject(name))
			{
				Reader reader{ *json };
				return reader.ReadAssocMap<KeyT, ValT, ERROR_FLOW>(std::forward<Func>(func));
			}

			return std::nullopt;
		}

		template <typename T>
		std::optional<T> Read() const noexcept
		{
			std::optional<T> res = std::nullopt;
			ReadImpl(res);
			return res;
		}

		template <typename T>
		static std::optional<T> ReadStatic(const Reader& reader) noexcept
		{
			return reader.Read<T>();
		}

		template <typename T, ErrorFlow ERROR_FLOW = ErrorFlow::Interrupt, typename Func>
		std::optional<std::vector<T>> ReadArray(Func &&func) const noexcept
		{
			if (m_json.get().empty())
			{
				return {};
			}

			if (!m_json.get().is_array())
			{
				return std::nullopt;
			}

			std::vector<T> res;
			res.reserve(m_json.get().size());

			bool isAnyParsed = false;
			for (const nlohmann::json& json : m_json.get())
			{
				Reader reader{ json };

				std::optional<T> value = (func)(reader);
				if (!value)
				{
					if (ERROR_FLOW == ErrorFlow::Interrupt)
					{
						return std::nullopt;
					}
					else
					{
						continue;
					}
				}

				res.push_back(std::move(*value));
				isAnyParsed = true;
			}

			if (!isAnyParsed)
			{
				return std::nullopt;
			}

			return res;
		}

		template <typename T, ErrorFlow ERROR_FLOW = ErrorFlow::Interrupt, typename Func>
		std::vector<T> ReadArrayThrow(Func &&func) const
		{
			if (m_json.get().empty())
			{
				return {};
			}

			if (!m_json.get().is_array())
			{
				throw JsonException("Expected an array", "");
			}

			std::vector<T> res;
			res.reserve(m_json.get().size());

			bool isAnyParsed = false;
			for (const nlohmann::json& json : m_json.get())
			{
				Reader reader{ json };

				try
				{
					T value = (func)(reader);
					res.push_back(std::move(value));

					isAnyParsed = true;
				}
				catch (const JsonException &)
				{
					if (ERROR_FLOW == ErrorFlow::Interrupt)
					{
						throw;
					}
					else
					{
						continue;
					}
				}
			}

			if (!isAnyParsed)
			{
				throw JsonException("Failed to parse any items in array", "");
			}

			return res;
		}

		template <typename T, ErrorFlow ERROR_FLOW = ErrorFlow::Interrupt, typename Func>
		std::optional<std::unordered_set<T>> ReadSet(Func &&func) const noexcept
		{
			if (m_json.get().empty())
			{
				return {};
			}

			if (!m_json.get().is_array())
			{
				return std::nullopt;
			}

			std::unordered_set<T> res;
			res.reserve(m_json.get().size());

			bool isAnyParsed = false;
			for (const nlohmann::json& json : m_json.get())
			{
				Reader reader{ json };

				std::optional<T> value = (func)(reader);
				if (!value)
				{
					if (ERROR_FLOW == ErrorFlow::Interrupt)
					{
						return std::nullopt;
					}
					else
					{
						continue;
					}
				}

				res.insert(std::move(*value));
				isAnyParsed = true;
			}

			if (!isAnyParsed)
			{
				return std::nullopt;
			}

			return res;
		}

		template <typename T, ErrorFlow ERROR_FLOW = ErrorFlow::Interrupt, typename Func>
		std::unordered_set<T> ReadSetThrow(Func &&func) const
		{
			if (m_json.get().empty())
			{
				return {};
			}

			if (!m_json.get().is_array())
			{
				throw JsonException("Expected an array", "");
			}

			std::unordered_set<T> res;
			res.reserve(m_json.get().size());

			bool isAnyParsed = false;
			for (const nlohmann::json& json : m_json.get())
			{
				Reader reader{ json };

				try
				{
					T value = (func)(reader);
					res.insert(std::move(value));

					isAnyParsed = true;
				}
				catch (const JsonException &)
				{
					if (ERROR_FLOW == ErrorFlow::Interrupt)
					{
						throw;
					}
					else
					{
						continue;
					}
				}
			}

			if (!isAnyParsed)
			{
				throw JsonException("Failed to parse any items in set", "");
			}

			return res;
		}

		template <typename KeyT, typename ValT, ErrorFlow ERROR_FLOW = ErrorFlow::Interrupt, typename Func>
		std::optional<std::unordered_map<KeyT, ValT>> ReadAssocMap(Func &&func) const noexcept
		{
			if (m_json.get().empty())
			{
				return {};
			}

			if (!m_json.get().is_object())
			{
				return std::nullopt;
			}

			std::unordered_map<KeyT, ValT> res;
			res.reserve(m_json.get().size());

			bool isAnyParsed = false;
			for (auto &[key, val] : m_json.get().items())
			{
				Reader reader{ val };

				std::optional<std::pair<KeyT, ValT>> value = (func)(key, reader);
				if (!value)
				{
					if (ERROR_FLOW == ErrorFlow::Interrupt)
					{
						return std::nullopt;
					}
					else
					{
						continue;
					}
				}

				res.insert(std::move(*value));
				isAnyParsed = true;
			}

			if (!isAnyParsed)
			{
				return std::nullopt;
			}

			return res;
		}

		template <typename KeyT, typename ValT, ErrorFlow ERROR_FLOW = ErrorFlow::Interrupt, typename Func>
		std::unordered_map<KeyT, ValT> ReadAssocMapThrow(Func &&func) const
		{
			if (m_json.get().empty())
			{
				return {};
			}

			if (!m_json.get().is_object())
			{
				throw JsonException("Expected an object", "");
			}

			std::unordered_map<KeyT, ValT> res;
			res.reserve(m_json.get().size());

			bool isAnyParsed = false;
			for (auto &[key, val] : m_json.get().items())
			{
				Reader reader{ val };

				try
				{
					std::pair<KeyT, ValT> value = (func)(key, reader);
					res.insert(std::move(value));

					isAnyParsed = true;
				}
				catch (const JsonException &)
				{
					if (ERROR_FLOW == ErrorFlow::Interrupt)
					{
						throw;
					}
					else
					{
						continue;
					}
				}
			}

			if (!isAnyParsed)
			{
				throw JsonException("Failed to parse any items in associative map", "");
			}

			return res;
		}

		template <typename T>
		T ReadObjectThrow(const std::string_view name) const
		{
			if (std::optional<T> result = ReadObject<T>(name))
			{
				return *result;
			}

			throw JsonException(std::format("Failed to read object: {}", name), std::string(name));
		}

		nlohmann::json ReadObjectThrow(const std::string_view name) const
		{
			if (std::optional<nlohmann::json> json = ReadObject(name))
			{
				return *json;
			}

			throw JsonException(std::format("Failed to read object: {}", name), std::string(name));
		}

		template <typename T, ErrorFlow ERROR_FLOW = ErrorFlow::Interrupt, typename Func>
		std::vector<T> ReadArrayObjectThrow(const std::string_view name, Func &&func) const
		{
			if (std::optional<nlohmann::json> json = ReadObject(name))
			{
				Reader reader{ *json };

				try
				{
					return reader.ReadArrayThrow<T, ERROR_FLOW>(std::forward<Func>(func));
				}
				catch (const JsonException &exc)
				{
					throw JsonException(exc.what(), std::string(name));
				}
			}

			throw JsonException(std::format("Failed to read array object: {}", name), std::string(name));
		}

		template <typename T, ErrorFlow ERROR_FLOW = ErrorFlow::Interrupt, typename Func>
		std::unordered_set<T> ReadSetObjectThrow(const std::string_view name, Func &&func) const
		{
			if (std::optional<nlohmann::json> json = ReadObject(name))
			{
				Reader reader{ *json };

				try
				{
					return reader.ReadSetThrow<T, ERROR_FLOW>(std::forward<Func>(func));
				}
				catch (const JsonException &exc)
				{
					throw JsonException(exc.what(), std::string(name));
				}
			}

			throw JsonException(std::format("Failed to read set object: {}", name), std::string(name));
		}

		template <typename KeyT, typename ValT, ErrorFlow ERROR_FLOW = ErrorFlow::Interrupt, typename Func>
		std::unordered_map<KeyT, ValT> ReadAssocMapObjectThrow(const std::string_view name, Func &&func) const
		{
			if (std::optional<nlohmann::json> json = ReadObject(name))
			{
				Reader reader{ *json };

				try
				{
					return reader.ReadAssocMapThrow<KeyT, ValT, ERROR_FLOW>(std::forward<Func>(func));
				}
				catch (const JsonException &exc)
				{
					throw JsonException(exc.what(), std::string(name));
				}
			}

			throw JsonException(std::format("Failed to read associative map object: {}", name), std::string(name));
		}

		template <typename T>
		T ReadThrow() const
		{
			if (std::optional<T> result = Read<T>())
			{
				return *result;
			}

			throw JsonException("Failed to read value", "");
		}

	private:

		template <typename T>
		constexpr static bool is_number = std::is_unsigned_v<T> || (std::is_signed_v<T> && !std::is_floating_point_v<T>);

		template <typename T, std::enable_if_t<std::is_floating_point_v<T>>* = nullptr>
		void ReadImpl(std::optional<T> &out) const noexcept
		{
			if (m_json.get().is_number())
			{
				out = m_json.get().get<T>();
			}
		}

		template <typename T, std::enable_if_t<is_number<T>>* = nullptr>
		void ReadImpl(std::optional<T> &out) const noexcept
		{
			if (m_json.get().is_number())
			{
				out = m_json.get().get<T>();
			}
		}

		template <typename T, std::enable_if_t<std::is_enum_v<T>>* = nullptr>
		void ReadImpl(std::optional<T> &out) const noexcept
		{
			if (m_json.get().is_number())
			{
				using InnerT = std::underlying_type_t<T>;
				out = static_cast<T>(m_json.get().get<InnerT>());
			}
		}

		void ReadImpl(std::optional<bool> &out) const noexcept;
		void ReadImpl(std::optional<std::string> &out) const noexcept;
		void ReadImpl(std::optional<Helpers::Math::Vector3d> &out) const noexcept;
		void ReadImpl(std::optional<Helpers::Math::Matrix4f> &out) const noexcept;
		void ReadImpl(std::optional<Helpers::Math::Matrix4d> &out) const noexcept;
		void ReadImpl(std::optional<Base::Uuid> &out) const noexcept;
		void ReadImpl(std::optional<Base::Vertex> &out) const noexcept;

	private:

		std::reference_wrapper<const nlohmann::json> m_json;
	};

	template <typename T, std::enable_if_t<!std::is_enum_v<T>>* = nullptr>
	[[nodiscard]] nlohmann::json ToJson(const T &obj)
	{
		return obj;
	}

	template <typename T, std::enable_if_t<std::is_enum_v<T>>* = nullptr>
	[[nodiscard]] nlohmann::json ToJson(const T &obj)
	{
		using InnerT = std::underlying_type_t<T>;
		return static_cast<InnerT>(obj);
	}

	[[nodiscard]] nlohmann::json ToJson(const Helpers::Math::Vector3d &vec3Obj);
	[[nodiscard]] nlohmann::json ToJson(const Helpers::Math::Matrix4f &matrixObj);
	[[nodiscard]] nlohmann::json ToJson(const Helpers::Math::Matrix4d &matrixObj);
	[[nodiscard]] nlohmann::json ToJson(const Base::Uuid &uuidObj);
	[[nodiscard]] nlohmann::json ToJson(const Base::Vertex &vertexObj);
	[[nodiscard]] nlohmann::json ToJson(const std::filesystem::path &fsPathObj);

	template <typename T, typename Func = decltype(ToJson<T>)>
	[[nodiscard]] nlohmann::json ToJsonArray(const std::span<const T> objs, Func &&funcToJson = ToJson<T>)
	{
		nlohmann::json::array_t jsons = nlohmann::json::array();
		jsons.reserve(objs.size());

		for (const T& obj : objs)
		{
			jsons.push_back((funcToJson)(obj));
		}

		return jsons;
	}

	template <typename T, typename Func = decltype(ToJson<T>)>
	[[nodiscard]] nlohmann::json ToJsonArray(const std::vector<T> &objs, Func &&funcToJson = ToJson<T>)
	{
		return ToJsonArray(std::span<const T>{ objs }, std::forward<Func>(funcToJson));
	}

	template <typename T, typename Func = decltype(ToJson<T>)>
	[[nodiscard]] nlohmann::json ToJsonSet(const std::unordered_set<T> &objs, Func &&funcToJson = ToJson<T>)
	{
		nlohmann::json::array_t jsons = nlohmann::json::array();

		for (const T& obj : objs)
		{
			jsons.push_back((funcToJson)(obj));
		}

		return jsons;
	}

	template <typename T, typename Func = decltype(ToJson<T>)>
	[[nodiscard]] nlohmann::json ToJsonAssocMap(const std::unordered_map<std::string, T> &objs, Func &&funcToJson = ToJson<T>)
	{
		nlohmann::json::object_t json = nlohmann::json::object();

		for (const auto& [key, val] : objs)
		{
			json[key] = (funcToJson)(val);
		}

		return json;
	}

	template <typename T, typename Func = decltype(ToJson<T>)>
	[[nodiscard]] nlohmann::json ToJsonAssocMap(const std::unordered_map<Base::Uuid, T> &objs, Func &&funcToJson = ToJson<T>)
	{
		nlohmann::json::object_t json = nlohmann::json::object();

		for (const auto& [key, val] : objs)
		{
			json[key.ToString()] = (funcToJson)(val);
		}

		return json;
	}
}

#endif // __HEXAGON_ORION_HELPERS_JSON_H__
