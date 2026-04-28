//------------------------------------------------------------
// Name: Event.h
//
// Description: header for Event class
// Copyright (c) 2025, Leica Geosystems.  All rights reserved.
//------------------------------------------------------------

#ifndef __HEXAGON_ORION_EVENT_EVENT_H__
#define __HEXAGON_ORION_EVENT_EVENT_H__

#include "Event/Handler.h"


#include <cstddef>
#include <functional>
#include <memory>
#include <mutex>
#include <list>

namespace Hexagon::Orion::Event
{
	template <class... ParamTs>
	class EventBase
	{
	public:
		virtual EventBase &operator += (std::shared_ptr<Handler<ParamTs...> > pHandlerToAdd) = 0;
		virtual EventBase &operator -= (std::shared_ptr<Handler<ParamTs...> > pHandlerToRemove) = 0;
		virtual std::shared_ptr<EventBase> GetDelegate() { return nullptr; };
	};

	template <class OwnerT, class SigT>
	class Event;

	template <class OwnerT, class RetT, class... ParamTs>
	class Event< OwnerT, RetT(ParamTs...) > : public EventBase<ParamTs...>
	{
		friend OwnerT;

	public:
		Event() = default;
		virtual ~Event();

		using Function = std::function<RetT(ParamTs...)>;

		Event& operator += (std::shared_ptr<Handler<ParamTs...> > pHandlerToAdd) override;

		Event& operator -= (std::shared_ptr<Handler<ParamTs...> > pHandlerToRemove) override;

		virtual void NotifyHandlers(ParamTs... args);

		virtual void Clear();

		virtual bool HasHandlers();

	protected:
		struct Container
		{
			Event m_event;
		};

		Event(const Event& from) = default;
		Event(Event&& from) = default;
		Event& operator=(const Event& from) = default;
		Event& operator=(Event&& from) = default;

		void operator()(ParamTs... args);

	private:
		std::mutex m_mutex;
		std::list<std::shared_ptr<Handler<ParamTs...>>> m_eventHandlers;
	};
}

#include "Event/Event.inl"

#endif //__HEXAGON_ORION_EVENT_EVENT_H__
