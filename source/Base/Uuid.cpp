//------------------------------------------------------------
// Name: Uuid.cpp
//
// Description: implementation for Uuid function
// Copyright (c) 2025, Leica Geosystems.  All rights reserved.
//------------------------------------------------------------

#include "Base/Uuid.h"

#include <boost/functional/hash.hpp>
#include <boost/uuid/uuid_generators.hpp>
#include <boost/uuid/uuid_io.hpp>
#include <boost/uuid/random_generator.hpp>

namespace std
{
	ostream &operator<<(ostream &stream, const Hexagon::Orion::Base::Uuid &uuid)
	{
		stream << static_cast<string>(uuid);
		return stream;
	}
}

namespace Hexagon::Orion::Base
{
	Uuid::Uuid()
		: m_data()
	{
	}

	Uuid::Uuid(const Uuid& other)
		: m_data(other.m_data)
	{

	}


	Uuid::Uuid(const std::string& txt)
	{
		if (txt.empty())
		{
			boost::uuids::nil_generator ngen;
			m_data = ngen();
		}
		else
		{
			boost::uuids::string_generator sgen;
			m_data = sgen(txt);
		}
	}

	Uuid::Uuid(const boost::uuids::uuid& uuid)
		: m_data(uuid)
	{

	}

	Uuid::Uuid(const std::uint8_t (&data)[16])
	{
		std::memcpy(m_data.data, data, 16);
	}

	Uuid Uuid::Random()
	{
		boost::uuids::random_generator randomGenerator;

		return Uuid(randomGenerator());
	}

	const Uuid &Uuid::Null()
	{
		static boost::uuids::nil_generator ngen;
		static Uuid retVal = Uuid(ngen());
		return retVal;
	}

	bool Uuid::IsNull() const
	{
		return m_data.is_nil();
	}

	std::string Uuid::ToString() const
	{
		return boost::uuids::to_string(m_data);
	}

	bool Uuid::operator != (const Uuid& other) const
	{
		return m_data != other.m_data;
	}

	bool Uuid::operator == (const Uuid& other) const
	{
		return m_data == other.m_data;
	}

	bool Uuid::operator < (const Uuid& other) const
	{
		return m_data < other.m_data;
	}

	Uuid& Uuid::operator = (const Uuid& other)
	{
		m_data = other.m_data;

		return *this;
	}

	Uuid& Uuid::operator = (const std::string& rhs)
	{
		boost::uuids::string_generator sgen;

		m_data = sgen(rhs);

		return *this;
	}

	Uuid::operator bool() const
	{
		return IsNull() ? false : true;
	}

	Uuid::operator std::string() const
	{
		return boost::uuids::to_string(m_data);
	}

	std::size_t Uuid::Hash() const
	{
		boost::hash<boost::uuids::uuid> hasher;
		return hasher(m_data);
	}

	uint8_t* Uuid::Data()
	{
		return m_data.data;
	}

	const uint8_t* Uuid::Data() const
	{
		return m_data.begin();
	}

	std::size_t Uuid::Size() const
	{
		return m_data.size();
	}

}
