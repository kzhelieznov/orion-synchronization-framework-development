//------------------------------------------------------------
// Name: EventHandler.inl
//
// Description: header for EventHandler class
// Copyright (c) 2025, Leica Geosystems.  All rights reserved.
//------------------------------------------------------------

#ifndef __HEXAGON_ORION_EVENT_EVENTHANDLER_INL__
#define __HEXAGON_ORION_EVENT_EVENTHANDLER_INL__

#include "Event/EventHandler.h"

namespace Hexagon::Orion::Event
{
	template <class RetT, class U, class... ParamTs>
	std::shared_ptr< ClassFunctionHandler<RetT, U, ParamTs...> > EventHandler::Bind(RetT(U::*memberFunctionToCall)(ParamTs...), U* thisPtr)
	{
		return std::shared_ptr< ClassFunctionHandler<RetT, U, ParamTs...> >(new ClassFunctionHandler<RetT, U, ParamTs...>(memberFunctionToCall, thisPtr));
	}

	template <class RetT, class... ParamTs>
	std::shared_ptr< FunctionHandler<RetT, ParamTs...> > EventHandler::Bind(RetT(*functionToCall)(ParamTs...))
	{
		return std::shared_ptr<FunctionHandler<RetT, ParamTs...> >(new FunctionHandler<RetT, ParamTs...>(functionToCall));
	}

	template <class RetT, class... ParamTs>
	std::shared_ptr< FunctionHandler<RetT, ParamTs...> > EventHandler::Bind(std::function<RetT(ParamTs...)> functionToCall)
	{
		return std::shared_ptr<FunctionHandler<RetT, ParamTs...> >(new FunctionHandler<RetT, ParamTs...>(functionToCall));
	}
}

#endif //__HEXAGON_ORION_EVENT_EVENTHANDLER_INL__
