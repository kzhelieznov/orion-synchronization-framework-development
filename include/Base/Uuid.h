//------------------------------------------------------------
// Name: Uuid.h
//
// Description: header for Uuid class
// Copyright (c) 2025, Leica Geosystems.  All rights reserved.
//------------------------------------------------------------

#ifndef __HEXAGON_ORION_TOOLS_UUID_H__
#define __HEXAGON_ORION_TOOLS_UUID_H__

#include <boost/uuid/uuid.hpp>
#include <string>

namespace Hexagon::Orion::Base
{
	class Uuid
	{
	public:
		Uuid();
		Uuid(const Uuid& other);
		Uuid(const std::string& txt);
		Uuid(const boost::uuids::uuid& uuid);
		explicit Uuid(const std::uint8_t (&data)[16]);

		static Uuid Random();

		static const Uuid &Null();

		bool IsNull() const;

		std::string ToString() const;

		std::size_t Hash() const;

		std::size_t Size() const;

		uint8_t* Data();

		const uint8_t* Data() const;

		explicit operator bool() const;

		operator std::string() const;

		bool operator != (Uuid const& other) const;

		bool operator == (Uuid const& other) const;

		bool operator < (Uuid const& other) const;

		Uuid& operator = (Uuid const& other);

		Uuid& operator =(const std::string& rhs);

	private:
		boost::uuids::uuid m_data;
	};
}

namespace std 
{
	template <>
	struct hash<Hexagon::Orion::Base::Uuid>
	{
		std::size_t operator()(const Hexagon::Orion::Base::Uuid& k) const
		{
			return k.Hash();
		}
	};

	ostream &operator<<(ostream &stream, const Hexagon::Orion::Base::Uuid &uuid);
}


#endif //__HEXAGON_ORION_TOOLS_UUID_H__
