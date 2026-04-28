//------------------------------------------------------------
// Name: Json.h
//
// Description: Json helpers implementation
// Copyright (c) 2026, Leica Geosystems.  All rights reserved.
//------------------------------------------------------------

#include "Helpers/Json.h"

#include "Base/Uuid.h"
#include "Base/Vertex.h"

namespace Hexagon::Orion::Helpers::Json
{
	namespace
	{
		template <typename MatrixType>
		void ReadMatrix(const nlohmann::json &jsonObject, std::optional<MatrixType> &out)
		{
			if (!jsonObject.is_array())
			{
				return;
			}

			const int size = (int)MatrixType::length();
			if (jsonObject.size() != size)
			{
				return;
			}

			MatrixType result{};

			int i = 0;
			for (const auto &col : jsonObject)
			{
				if (!col.is_array() || col.size() != size)
				{
					return;
				}

				int j = 0;
				for (const auto &row : col)
				{
					if (!row.is_number())
					{
						return;
					}

					result[i][j] = row.get<typename MatrixType::value_type>();
					j += 1;
				}

				i += 1;
			}

			out = result;
		}

		template <typename MatrixType>
		nlohmann::json ToJsonImpl(const MatrixType &matrixObj)
		{
			const int size = (int)MatrixType::length();
			nlohmann::json::array_t matrix = nlohmann::json::array();
			matrix.reserve(size);

			for (int i = 0; i < size; ++i)
			{
				nlohmann::json::array_t row = nlohmann::json::array();
				row.reserve(size);

				for (int j = 0; j < size; ++j)
				{
					row.push_back(matrixObj[i][j]);
				}

				matrix.push_back(row);
			}

			return matrix;
		}
	}

	namespace Key
	{
		constexpr auto kX = "x";
		constexpr auto kY = "y";
		constexpr auto kZ = "z";

		constexpr auto kTrajectoryTimestamp = "trajectoryTimestamp";
	}

	void Reader::ReadImpl(std::optional<Base::Uuid> &out) const noexcept
	{
		if (m_json.get().is_string())
		{
			out = Base::Uuid(m_json.get().get<std::string>());
		}
	}

	void Reader::ReadImpl(std::optional<Base::Vertex> &out) const noexcept
	{
		std::optional<Helpers::Math::Vector3d> position = Read<Helpers::Math::Vector3d>();
		std::optional<uint64_t> timestamp = ReadObject<uint64_t>(Key::kTrajectoryTimestamp);

		if (!position || !timestamp)
		{
			return;
		}

		out = Base::Vertex{ *position, *timestamp };
	}

	void Reader::ReadImpl(std::optional<bool> &out) const noexcept
	{
		if (m_json.get().is_boolean())
		{
			out = m_json.get().get<bool>();
		}
	}

	void Reader::ReadImpl(std::optional<std::string> &out) const noexcept
	{
		if (m_json.get().is_string())
		{
			out = m_json.get().get<std::string>();
		}
	}

	void Reader::ReadImpl(std::optional<Helpers::Math::Vector3d> &out) const noexcept
	{
		std::optional<double> x = ReadObject<double>(Key::kX);
		std::optional<double> y = ReadObject<double>(Key::kY);
		std::optional<double> z = ReadObject<double>(Key::kZ);

		if (!x || !y || !z)
		{
			return;
		}

		out = Helpers::Math::Vector3d{ *x, *y, *z };
	}

	void Reader::ReadImpl(std::optional<Helpers::Math::Matrix4f> &out) const noexcept
	{
		ReadMatrix(m_json.get(), out);
	}

	void Reader::ReadImpl(std::optional<Helpers::Math::Matrix4d> &out) const noexcept
	{
		ReadMatrix(m_json.get(), out);
	}

	[[nodiscard]] nlohmann::json ToJson(const Helpers::Math::Vector3d &vec3Obj)
	{
		nlohmann::json vec3;
		vec3[Key::kX] = vec3Obj.x;
		vec3[Key::kY] = vec3Obj.y;
		vec3[Key::kZ] = vec3Obj.z;

		return vec3;
	}

	[[nodiscard]] nlohmann::json ToJson(const Helpers::Math::Matrix4f &matrixObj)
	{
		return ToJsonImpl(matrixObj);
	}

	[[nodiscard]] nlohmann::json ToJson(const Helpers::Math::Matrix4d &matrixObj)
	{
		return ToJsonImpl(matrixObj);
	}


	[[nodiscard]] nlohmann::json ToJson(const Base::Uuid &uuidObj)
	{
		return ToJson(uuidObj.ToString());
	}

	[[nodiscard]] nlohmann::json ToJson(const Base::Vertex &vertexObj)
	{
		nlohmann::json vertex = ToJson(vertexObj.GetPosition());
		vertex[Key::kTrajectoryTimestamp] = ToJson(vertexObj.GetTrajectoryTimestamp());

		return vertex;
	}

	[[nodiscard]] nlohmann::json ToJson(const std::filesystem::path &fsPathObj)
	{
		return ToJson(fsPathObj.string());
	}
}
