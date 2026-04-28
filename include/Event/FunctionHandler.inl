//------------------------------------------------------------
// Name: FunctionHandler.inl
//
// Description: header for FunctionHandler class
// Copyright (c) 2025, Leica Geosystems.  All rights reserved.
//------------------------------------------------------------

#ifndef __HEXAGON_ORION_EVENT_FUNCTIONHANDLER_INL__
#define __HEXAGON_ORION_EVENT_FUNCTIONHANDLER_INL__

#include "Event/FunctionHandler.h"

namespace Hexagon::Orion::Event
{
	template <class RetT, class... ParamTs >
	FunctionHandler<RetT, ParamTs...>::FunctionHandler(RetT(*memberFunctionToCall)(ParamTs...))
	{
		m_function = [memberFunctionToCall](ParamTs... args)
		{
			return (*memberFunctionToCall)(args...);
		};
	}

	template <class RetT, class... ParamTs >
	FunctionHandler<RetT, ParamTs...>::FunctionHandler(Function functionToCall)
		: m_function(functionToCall)
	{
	}

	template <class RetT, class... ParamTs >
	void FunctionHandler<RetT, ParamTs...>::OnEvent(ParamTs... args)
	{
		m_function(std::forward<ParamTs>(args)...);
	}

	template <class RetT, class... ParamTs >
	bool FunctionHandler<RetT, ParamTs...>::IsBoundToSameFunctionAs(Handler<ParamTs...>* pHandler2)
	{
		if (!Handler<ParamTs...>::IsSametype(pHandler2))
		{
			return false;
		}

		// they are the same type so we can safely cast to this class type
		FunctionHandler<RetT, ParamTs...>* pHandlerCasted = dynamic_cast<FunctionHandler<RetT, ParamTs...>*>(pHandler2);
		if (!pHandlerCasted)
		{
			// error, should never happen
			return false;
		}

		return GetFunctionPtr<0>(m_function) == GetFunctionPtr<0>(pHandlerCasted->m_function);
	}
}


#endif //__HEXAGON_ORION_EVENT_FUNCTIONHANDLER_INL__
