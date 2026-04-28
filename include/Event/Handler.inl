//------------------------------------------------------------
// Name: Handler.inl
//
// Description: header for Handler class
// Copyright (c) 2025, Leica Geosystems.  All rights reserved.
//------------------------------------------------------------

#ifndef __HEXAGON_ORION_EVENT_HANDLER_INL__
#define __HEXAGON_ORION_EVENT_HANDLER_INL__

#include "Event/Handler.h"

#include <typeinfo>

namespace Hexagon::Orion::Event
{
	template <class... ParamTs>
	bool Handler<ParamTs...>::IsSametype(Handler<ParamTs...>* pHandler2)
	{
		if (!pHandler2 ||  // a null pointer can never be the same as one that points to an actual handler
			typeid(*this) != typeid(*pHandler2))
		{
			return false;
		}
		return true;
	}

	template <class... ParamTs>
	void Handler<ParamTs...>::EventDestroyed(void *evt)
	{}
}

#endif //__HEXAGON_ORION_EVENT_HANDLER_INL__
