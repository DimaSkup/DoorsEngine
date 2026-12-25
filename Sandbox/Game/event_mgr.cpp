/**********************************************************************************\

    ******     ******    ******   ******    ********
    **    **  **    **  **    **  **    **  **    **
    **    **  **    **  **    **  **    **  **
    **    **  **    **  **    **  **    **  ********
    **    **  **    **  **    **  ******          **
    **    **  **    **  **    **  **  ***   **    **
    ******     ******    ******   **    **  ********

    Filename: event_mgr.cpp
    Desc:     implementation of functional for events registration,
              binding listeners to events, and triggering events

    Created:  19.04.2026 by DimaSkup
\**********************************************************************************/
#include "../Common/pch.h"
#include "../Lua/lua_stuff.h"
#include "event_mgr.h"
#include <timer.h>
#pragma warning (disable : 4996)



//---------------------------------------------------------
// static stuff
//---------------------------------------------------------
Event EventMgr::s_EventsQueue_[EventMgr::MAX_EVENTS];
static unsigned int head = 0;    // a head of the queue (ring buffer)
static unsigned int tail = 0;    // a tail of the queue (ring buffer)
static cvector<Event> s_DelayedEvents;

//***************************************************************************************
// GAME EVENT IMPLEMENTATION
//***************************************************************************************

//---------------------------------------------------------
// default constructor
//---------------------------------------------------------
GameEvent::GameEvent()
{
    memset(listeners_, 0, sizeof(listeners_));
}

//---------------------------------------------------------
// Desc:  bind a listener (a Lua-function) for this event
//---------------------------------------------------------
void GameEvent::AddListener(const char* funcName)
{
    assert(funcName && funcName[0] != '\0');
    assert(strlen(funcName) < MAX_LEN_EVENT_LISTENER_NAME);

    const int numListeners = GetNumListeners();

    if (numListeners >= MAX_NUM_LISTENERS)
    {
        LogErr(LOG, "can't bind one more listener for event (not enought slots, max: %d)", MAX_NUM_LISTENERS);
        return;
    }

    strcpy(listeners_[numListeners].name, funcName);
}

//---------------------------------------------------------
// Desc:  unbind a listener (Lua-function) from this event
//---------------------------------------------------------
void GameEvent::RemoveListener(const char* funcName)
{
    assert(funcName && funcName[0] != '\0');

    const int numListeners = GetNumListeners();

    for (int i = 0; i < numListeners; ++i)
    {
        if (strcmp(listeners_[i].name, funcName) == 0)
        {
            // swap & pop
            listeners_[i] = listeners_[numListeners - 1];
            memset(&listeners_[numListeners-1], 0, sizeof(FuncName));
            return;
        }
    }
}

//---------------------------------------------------------
// Desc:  this event has happened so notify all its listeners (call Lua-functions) 
// Args:  pData - data for listeners (can be NULL if no data is needed)
//---------------------------------------------------------
void GameEvent::Notify(const EventData* pData)
{
    for (int i = 0; i < GetNumListeners(); ++i)
    {
        assert(listeners_[i].name[0] != '\0');
        LuaCall(listeners_[i].name);
    }
}

//---------------------------------------------------------
// Desc:  get the current number of listeners to this event
//---------------------------------------------------------
int GameEvent::GetNumListeners() const
{
    int count = 0;

    for (int i = 0; i < MAX_NUM_LISTENERS; ++i)
        count += (listeners_[i].name[0] != '\0');

    return count;
}

//***************************************************************************************
// EVENTS MANAGER IMPLEMENTATION
//***************************************************************************************

//---------------------------------------------------------
// constructor
//---------------------------------------------------------
EventMgr::EventMgr() : nextEventId_(INVALID_EVENT_ID)
{
    static_assert(MAX_EVENTS % 2 == 0);

    // register a "dummy" event (so it will have ID == 0)
    Subscribe("dummy", "DummyEventListeners");
}

//---------------------------------------------------------
// Desc:  get an index of a game event by input name
//---------------------------------------------------------
index EventMgr::GetIdxByName(const char* eventName) const
{
    assert(eventName && eventName[0] != '\0');

    // start from 1 to skip the "dummy" event by index 0
    for (index i = 1; i < eventNames_.size(); ++i)
    {
        if (strcmp(eventNames_[i].name, eventName) == 0)
            return i;
    }
    return 0;
}

//---------------------------------------------------------
// Desc:  get an index to game event by input id
// Ret:   0 if no event by such ID (index to the "dummy" event)
//---------------------------------------------------------
index EventMgr::GetIdxById(const EventID id) const
{
    const index idx = ids_.get_idx(id);
    if (ids_.is_valid_index(idx) && ids_[idx] == id)
        return idx;
    return 0;
}

//---------------------------------------------------------
// Desc:  return an ID of event by input name, if there is
//        no event by this name we return an ID of "dummy" event
//---------------------------------------------------------
EventID EventMgr::GetEventIdByName(const char* eventName) const
{
    return ids_[GetIdxByName(eventName)];
}

//---------------------------------------------------------
// Desc:  return a name of event by input ID, if there is
//        no event by this id we return a name of "dummy" event
//---------------------------------------------------------
const char* EventMgr::GetEventNameById(const EventID id) const
{
    return eventNames_[GetIdxById(id)].name;
}

//---------------------------------------------------------
// Desc:  1. if there is no event by input name yet, we create it
//        2. bind a listener to event (listener is represented by name of Lua-function)
// 
// Ret:   identifier of event
//---------------------------------------------------------
EventID EventMgr::Subscribe(const char* eventName, const char* luaListenerName)
{
	assert(eventName && eventName[0] != '\0');
	assert(strlen(eventName) < MAX_LEN_EVENT_NAME);
	

    EventID eventId = INVALID_EVENT_ID;
    GameEvent* pEvent = nullptr;
    const index idx = GetIdxByName(eventName);

    // if we currently have no event by input name...
    if (idx == 0)
    {
        // create a new event
        eventId = nextEventId_++;
        ids_.push_back(eventId);
        events_.push_back(GameEvent());
        pEvent = &events_.back();

        // setup a name
        eventNames_.push_back(EventName());
        char* name = eventNames_.back().name;
        strcpy(name, eventName);
    }
    else
    {
        eventId = ids_[idx];
        pEvent = &events_[idx];
    }

    assert(pEvent);
    pEvent->AddListener(luaListenerName);
    return eventId;
}

//---------------------------------------------------------
// Desc:  1. unbind a listener (Lua-function) from event by name
//        2. if the event has 0 listeners after it - we remove it
//---------------------------------------------------------
void EventMgr::Unsubscribe(const char* eventName, const char* luaListenerName)
{
    assert(eventName && eventName[0] != '\0');

    const index idx = GetIdxByName(eventName);
    if (idx == 0)
    {
        LogErr(LOG, "no event by name: %s", eventName);
        return;
    }

    events_[idx].RemoveListener(luaListenerName);

    // remove this event if no listeners left
    if (events_[idx].GetNumListeners() == 0)
    {
        eventNames_.erase(idx);
        ids_.erase(idx);
        events_.erase(idx);
    }
}

//---------------------------------------------------------
// Desc:  trigger an event by id
// NOTE:  if pData == nullptr, we have no data for this event, so it's ok
//---------------------------------------------------------
void EventMgr::TriggerEvent(const EventID id, const EventData* pData)
{
    const index idx = GetIdxById(id);
    pEventData_ = pData;                // store a ptr to the data so we will be able to get it from the Lua-script
    events_[idx].Notify(pData);         // notify all the listeners
}

//---------------------------------------------------------
// return an array of all the currently delayed events
//---------------------------------------------------------
cvector<Event>& EventMgr::GetDelayedEvents()
{
    return s_DelayedEvents;
}

//---------------------------------------------------------
// Desc:  get the next event (if we have any) from the events queue
// Ret:   nullptr if there are no events left
//---------------------------------------------------------
const Event* EventMgr::GetNextEvent()
{
    // if there are no pending events, do nothing
    if (head == tail)
        return nullptr;

    Event* pEvent = &s_EventsQueue_[head];
    head = (head + 1) & (MAX_EVENTS - 1);

    return pEvent;
}

//---------------------------------------------------------
// Desc: push a new event (by ID) into the events queue (so later we will handle them)
// NOTE:  pData - can be NULL (if related event doesn't require any specific data)
//---------------------------------------------------------
void EventMgr::PostEvent(const EventID id, const float delay, const EventData* pData)
{
    assert(((tail + 1) & (MAX_EVENTS - 1)) != head);    // prevent head rewriting
    assert(delay >= 0.0f);

    Event* e = nullptr;

    // no delay, execute event immediately
    if (delay <= 0.0f)
    {
        // add to the end of the events bus
        e = &s_EventsQueue_[tail];
        memset(e, 0, sizeof(Event));
        tail = (tail + 1) & (MAX_EVENTS - 1);
    }

    // have some delay...
    else
    {
        s_DelayedEvents.push_back(Event());
        e = &s_DelayedEvents.back();
        memset(e, 0, sizeof(Event));

        e->dispatchTime = g_Timer.GetGameTime() + delay;
    }

    e->id = id;

    // if have some adittional
    if (pData)
        memcpy(&(e->data), pData, sizeof(EventData));
}

//---------------------------------------------------------
// Desc: push a new event (by name) into the events queue (so later we will handle them)
// NOTE:  pData - can be NULL (if related event doesn't require any specific data)
//---------------------------------------------------------
void EventMgr::PostEvent(const char* eventName, const float delay, const EventData* pData)
{
    const EventID id = GetEventIdByName(eventName);
    if (id == INVALID_EVENT_ID)
    {
        LogErr(LOG, "no event by name: %s", eventName);
        return;
    }

    PostEvent(id, delay, pData);
}

//---------------------------------------------------------
// clear all the not handled events from the queue 
// (we do it, for instance, when load another game level)
//---------------------------------------------------------
void EventMgr::ClearEventsQueue()
{
    head = 0;
    tail = 0;
    memset(&s_EventsQueue_, 0, sizeof(s_EventsQueue_));
}
