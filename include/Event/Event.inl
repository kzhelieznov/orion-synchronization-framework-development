//------------------------------------------------------------
// Name: Event.inl
//
// Description: header for Event class
// Copyright (c) 2025, Leica Geosystems.  All rights reserved.
//------------------------------------------------------------

#ifndef __HEXAGON_ORION_EVENT_EVENT_INL__
#define __HEXAGON_ORION_EVENT_EVENT_INL__

#include "Event/Event.h"

#include <algorithm>

namespace Hexagon::Orion::Event
{
	template <class OwnerT, class RetT, class... ParamTs>
	void Event< OwnerT, RetT(ParamTs...) >::Clear()
	{
		m_eventHandlers.clear();
	}

	template <class OwnerT, class RetT, class... ParamTs>
	void Event< OwnerT, RetT(ParamTs...) >::NotifyHandlers(ParamTs... args)
	{
		decltype(m_eventHandlers.begin()) i;
		std::shared_ptr<Handler<ParamTs...>> handler;

		{
			std::lock_guard lock_(m_mutex);
			i = m_eventHandlers.begin();
		}

		for (;;)
		{
			{
				std::lock_guard lock_(m_mutex);
				for (;;)
				{
					if (i == m_eventHandlers.end())
					{
						return; // end of list reached, exit dispatch
					}
					if ((handler = *i)) // copy handler pointer
					{
						++i;
						break; // break loop to dispatch event to handler
					}
					i = m_eventHandlers.erase(i); // erase empty node
				}
			}
			// invoke lock free
			handler->OnEvent(std::forward<ParamTs>(args)...);
		}
	}

	template <class OwnerT, class RetT, class... ParamTs>
	Event< OwnerT, RetT(ParamTs...) >::~Event()
	{
		for (auto handler : m_eventHandlers)
		{
			if (handler)
			{
				handler->EventDestroyed(this);
			}
		}
	}

	template <class OwnerT, class RetT, class... ParamTs>
	void Event< OwnerT, RetT(ParamTs...) >::operator()(ParamTs... args)
	{
		NotifyHandlers(args...);
	}

	template <class OwnerT, class RetT, class... ParamTs>
	bool Event< OwnerT, RetT(ParamTs...) >::HasHandlers()
	{
		std::lock_guard lock_(m_mutex);
		return std::count_if(m_eventHandlers.begin(), m_eventHandlers.end(), [](auto &&p) { return p; }) > 0;
	}

	template <class OwnerT, class RetT, class... ParamTs>
	Event< OwnerT, RetT(ParamTs...) >& Event< OwnerT, RetT(ParamTs...) >::operator +=(std::shared_ptr<Handler<ParamTs...> > pHandlerToAdd)
	{
		std::lock_guard lock_(m_mutex);
		for (auto i = m_eventHandlers.begin(); i != m_eventHandlers.end(); ++i)
		{
			if (!(*i))
			{
				// reuse empty slot to avoid excessive allocation in some edge cases
				*i = pHandlerToAdd;
				return *this;
			}
		}
		// keep all functions
		m_eventHandlers.push_back(pHandlerToAdd);
		return *this;
	}

	template <class OwnerT, class RetT, class... ParamTs>
	Event< OwnerT, RetT(ParamTs...) >& Event< OwnerT, RetT(ParamTs...) >::operator -=(std::shared_ptr<Handler<ParamTs...> > pHandlerToRemove)
	{
		std::lock_guard lock_(m_mutex);
		if (!pHandlerToRemove)
		{
			return *this;  // a null passed, so nothing to do
		}
		for (auto i = m_eventHandlers.begin(); i != m_eventHandlers.end(); ++i)
		{
			if (pHandlerToRemove->IsBoundToSameFunctionAs((*i).get()))
			{
				*i = nullptr; // entry will be erased upon next dispatch or resued upon add
				break;
			}
		}
		return *this;
	}
}

#endif //__HEXAGON_ORION_EVENT_EVENT_INL__
