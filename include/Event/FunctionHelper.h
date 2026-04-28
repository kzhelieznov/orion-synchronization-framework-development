//------------------------------------------------------------
// Name: FunctionHelper.h
//
// Description: header for FunctionHelper class
// Copyright (c) 2025, Leica Geosystems.  All rights reserved.
//------------------------------------------------------------

#ifndef __HEXAGON_ORION_EVENTS_FUNCTIONHELPER_H__
#define __HEXAGON_ORION_EVENTS_FUNCTIONHELPER_H__

#include <cstddef>
#include <functional>
#include <memory>
#include <vector>

namespace Hexagon::Orion::Event
{
	template <const size_t _UniqueId, typename _Res, typename... _ArgTypes>
	struct FunctionHelper
	{
	public:
		typedef std::function<_Res(_ArgTypes...)> function_type;

		static void Bind(function_type&& f)
		{
			Instance().m_fn.swap(f);
		}

		static void Bind(const function_type& f)
		{
			Instance().m_fn = f;
		}

		static _Res Invoke(_ArgTypes... args)
		{
			return Instance().m_fn(std::forward<_ArgTypes>(args)...);
		}

		typedef decltype(&FunctionHelper::Invoke) pointer_type;
		static pointer_type Ptr()
		{
			return &Invoke;
		}

	private:
		static FunctionHelper& Instance()
		{
			static FunctionHelper inst;
			return inst;
		}

		FunctionHelper() {}

		function_type m_fn;
	};

	template <const size_t _UniqueId, typename _Res, typename... _ArgTypes>
	typename FunctionHelper<_UniqueId, _Res, _ArgTypes...>::pointer_type
	GetFunctionPtr(const std::function<_Res(_ArgTypes...)>& f)
	{
		FunctionHelper<_UniqueId, _Res, _ArgTypes...>::Bind(f);
		return FunctionHelper<_UniqueId, _Res, _ArgTypes...>::Ptr();
	}

}

#endif //__HEXAGON_ORION_EVENTS_FUNCTIONHELPER_H__
