//------------------------------------------------------------
// Name: ClassFunctionHandler.inl
//
// Description: header for ClassFunctionHandler class
// Copyright (c) 2025, Leica Geosystems.  All rights reserved.
//------------------------------------------------------------

#ifndef __HEXAGON_ORION_EVENT_CLASSFUNCTIONHANDLER_INL__
#define __HEXAGON_ORION_EVENT_CLASSFUNCTIONHANDLER_INL__

#include "Event/ClassFunctionHandler.h"
#include "Event/FunctionHandler.h"

namespace Hexagon::Orion::Event
{
	template <class RetT, class U, class... ParamTs >
	ClassFunctionHandler<RetT, U, ParamTs...>::ClassFunctionHandler(RetT(U::*memberFunctionToCall)(ParamTs...), U* thisPtr)
		: m_callerInstance(thisPtr)
	{
		m_function = [thisPtr, memberFunctionToCall](ParamTs... args)
		{
			return (thisPtr->*memberFunctionToCall)(std::forward<ParamTs>(args)...);
		};
	};

	template <class RetT, class U, class... ParamTs >
	void ClassFunctionHandler<RetT, U, ParamTs...>::OnEvent(ParamTs... args)
	{
		m_function(std::forward<ParamTs>(args)...);
	}

	template <class RetT, class U, class... ParamTs >
	bool ClassFunctionHandler<RetT, U, ParamTs...>::IsBoundToSameFunctionAs(Handler<ParamTs...>* pHandler2)
	{
		if (!Handler<ParamTs...>::IsSametype(pHandler2))
		{
			return false;
		}

		// they are the same type so we can safely cast to this class type
		ClassFunctionHandler<RetT, U, ParamTs...>* pHandlerCasted = dynamic_cast<ClassFunctionHandler<RetT, U, ParamTs...>*>(pHandler2);
		if (!pHandlerCasted)
		{
			// error, should never happen
			return false;
		}

		return this->m_callerInstance == pHandlerCasted->m_callerInstance && GetFunctionPtr<0>(m_function) == GetFunctionPtr<0>(pHandlerCasted->m_function);
	}
}


#endif //__HEXAGON_ORION_EVENT_CLASSFUNCTIONHANDLER_INL__
