//------------------------------------------------------------
// Name: EventHandler.h
//
// Description: header for EventHandler class
// Copyright (c) 2025, Leica Geosystems.  All rights reserved.
//------------------------------------------------------------

#ifndef __HEXAGON_ORION_EVENT_EVENTHANDLER_H__
#define __HEXAGON_ORION_EVENT_EVENTHANDLER_H__

#include "Event/Event.h"
#include "Event/ClassFunctionHandler.h"
#include "Event/FunctionHandler.h"

#include <map>
#include <set>

namespace Hexagon::Orion::Event
{
	class EventHandler
	{
	public:
		template <class RetT, class U, class... ParamTs>
		static std::shared_ptr< ClassFunctionHandler<RetT, U, ParamTs...> > Bind(RetT(U::*memberFunctionToCall)(ParamTs...), U* thisPtr);

		template <class RetT, class... ParamTs>
		static std::shared_ptr< FunctionHandler<RetT, ParamTs...> > Bind(RetT(*functionToCall)(ParamTs...));

		template <class RetT, class... ParamTs>
		static std::shared_ptr< FunctionHandler<RetT, ParamTs...> > Bind(std::function<RetT(ParamTs...)> functionToCall);
	};

	class Binder
	{
	public:
		Binder()
			: m_binderHolder(new BinderHolder{this})
		{
		}

		virtual ~Binder()
		{
			{
				std::lock_guard lock(m_mutex);

				for (auto &&[evt, functions] : m_unbindFunctions)
				{
					for (auto &&function : functions)
					{
						function();
					}
				}
			}
			{
				std::lock_guard lock(m_binderHolder->mutex);
				m_binderHolder->binder = nullptr;
			}
		}

		struct BinderHolder
		{
			BinderHolder(Binder *binder)
				:binder(binder)
			{}

			Binder *binder;
			std::mutex mutex;
		};

		template <class RetT, class... ParamTs >
		class OnDestroyHandler : public ClassFunctionHandler<RetT, Binder, ParamTs...>
		{
		public:
			OnDestroyHandler(RetT(Binder:: *memberFunctionToCall)(ParamTs...), std::shared_ptr<BinderHolder> binderHolder)
				: ClassFunctionHandler<RetT, Binder, ParamTs...>(memberFunctionToCall, binderHolder->binder)
				, m_binderHolder(binderHolder)
			{}

			void EventDestroyed(void *evt)
			{
				if (auto binderHolder = m_binderHolder.lock())
				{
					std::lock_guard lock(binderHolder->mutex);
					if (auto binder = binderHolder->binder)
					{
						binder->OnEventDestroyed(evt);
					}
				}
			}

		private:
			std::weak_ptr<BinderHolder> m_binderHolder;
		};

		template <class RetT, class U, class... ParamTs>
		void Bind(EventBase<ParamTs...> &evt, RetT(U:: *memberFunctionToCall)(ParamTs...), U *thisPtr)
		{
			std::lock_guard lock(m_mutex);

			evt += EventHandler::Bind(memberFunctionToCall, thisPtr);
			m_unbindFunctions[&evt].push_back([&evt, memberFunctionToCall, thisPtr]() {
				evt -= EventHandler::Bind(memberFunctionToCall, thisPtr);
			});

			if (m_connectedEvents.count(&evt) == 0)
			{
				m_connectedEvents.insert(&evt);

				auto destroyHandler = std::make_shared<OnDestroyHandler<RetT, ParamTs...>>(&Binder::Fake<RetT, ParamTs...>, m_binderHolder);
				evt += destroyHandler;
				m_unbindFunctions[&evt].push_back([&evt, destroyHandler]() {
					evt -= destroyHandler;
				});
			}
			if (auto delegateEvent = evt.GetDelegate())
			{
				m_connectedEvents.insert(delegateEvent.get());
				std::weak_ptr<EventBase<ParamTs...>> evtDelegate = delegateEvent;
				m_unbindFunctions[delegateEvent.get()].push_back([evtDelegate, this]() {
					if (auto evt = evtDelegate.lock())
					{
						*evt -= std::make_shared<OnDestroyHandler<RetT, ParamTs...>>(&Binder::Fake<RetT, ParamTs...>, m_binderHolder);
					}
				});
			}
		}

		virtual void OnEventDestroyed(void *evt)
		{
			std::lock_guard lock(m_mutex);
			m_unbindFunctions.erase(evt);
			m_connectedEvents.erase(evt);
		}

		template <class RetT, class... ParamTs>
		RetT Fake(ParamTs...)
		{
		}

	private:
		std::map<void *, std::vector<std::function<void()>>> m_unbindFunctions;
		std::set<void *> m_connectedEvents;
		std::shared_ptr<BinderHolder> m_binderHolder;
		std::mutex m_mutex;
	};
}

#include "Event/EventHandler.inl"

#endif //__HEXAGON_ORION_EVENT_EVENTHANDLER_H__
