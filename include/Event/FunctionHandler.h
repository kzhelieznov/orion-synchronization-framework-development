//------------------------------------------------------------
// Name: FunctionHandler.h
//
// Description: header for FunctionHandler class
// Copyright (c) 2025, Leica Geosystems.  All rights reserved.
//------------------------------------------------------------

#ifndef __HEXAGON_ORION_EVENT_FUNCTIONHANDLER_H__
#define __HEXAGON_ORION_EVENT_FUNCTIONHANDLER_H__

#include "Event/FunctionHelper.h"
#include "Event/Handler.h"

namespace Hexagon::Orion::Event
{
	template <class RetT, class... ParamTs >
	class FunctionHandler : public Handler<ParamTs...>
	{
	public:
		using Function = std::function<RetT(ParamTs...)>;

		FunctionHandler(RetT(*memberFunctionToCall)(ParamTs...));
		FunctionHandler(Function functionToCall);

		void OnEvent(ParamTs... args) override;

		bool IsBoundToSameFunctionAs(Handler<ParamTs...>* pHandler2) override;

	private:
		Function m_function;
	};
}

#include "Event/FunctionHandler.inl"

#endif //__HEXAGON_ORION_EVENT_FUNCTIONHANDLER_H__
