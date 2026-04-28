//------------------------------------------------------------
// Name: ClassFunctionHandler.h
//
// Description: header for ClassFunctionHandler class
// Copyright (c) 2025, Leica Geosystems.  All rights reserved.
//------------------------------------------------------------

#ifndef __HEXAGON_ORION_EVENT_CLASSFUNCTIONHANDLER_H__
#define __HEXAGON_ORION_EVENT_CLASSFUNCTIONHANDLER_H__

#include "Event/Handler.h"

#include <functional>

namespace Hexagon::Orion::Event
{
	template <class RetT, class U, class... ParamTs >
	class ClassFunctionHandler : public Handler<ParamTs...>
	{
	public:
		using Function = std::function<RetT(ParamTs...)>;

		ClassFunctionHandler(RetT(U::*memberFunctionToCall)(ParamTs...), U* thisPtr);

		virtual void OnEvent(ParamTs... args);

		virtual bool IsBoundToSameFunctionAs(Handler<ParamTs...>* pHandler2);

	private:
		U* m_callerInstance;
		Function m_function;
	};
}

#include "Event/ClassFunctionHandler.inl"

#endif //__HEXAGON_ORION_EVENT_CLASSFUNCTIONHANDLER_H__
