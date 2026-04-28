//------------------------------------------------------------
// Name: Handler.h
//
// Description: header for Handler class
// Copyright (c) 2025, Leica Geosystems.  All rights reserved.
//------------------------------------------------------------

#ifndef __HEXAGON_ORION_EVENT_HANDLER_H__
#define __HEXAGON_ORION_EVENT_HANDLER_H__

namespace Hexagon::Orion::Event
{
	template <class... ParamTs >
	class Handler
	{
	public:

		virtual bool IsBoundToSameFunctionAs(Handler<ParamTs...>*) = 0;

		virtual void OnEvent(ParamTs...) = 0;

		virtual bool IsSametype(Handler<ParamTs...>* pHandler2);

		virtual void EventDestroyed(void *evt);
	};

}

#include "Event/Handler.inl"

#endif //__HEXAGON_ORION_EVENT_HANDLER_H__
