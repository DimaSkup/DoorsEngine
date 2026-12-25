/**********************************************************************************\

    ******     ******    ******   ******    ********
    **    **  **    **  **    **  **    **  **    **
    **    **  **    **  **    **  **    **  **
    **    **  **    **  **    **  **    **  ********
    **    **  **    **  **    **  ******          **
    **    **  **    **  **    **  **  ***   **    **
    ******     ******    ******   **    **  ********

    Filename: event_mgr.h
    Desc:     a manager for events;
              here we register events, bind listeners to them, and trigger events

    Created:  11.04.2026 by DimaSkup
\**********************************************************************************/
#pragma once

#include <types.h>
#include <cvector.h>


struct EventData
{
    // the entity that sent/triggered this event
    EntityID senderId;

    // event happened relatively to this entity
    // (for instance: damage/heal/kill this entity)
    EntityID receiverId;

    union {
        struct { int   ix, iy, iz, iw; };
        struct { float fx, fy, fz, fw; };
        struct { char  text[16]; };
    };
};

//---------------------------------------------------------

// make code easier to read...
static const EventData* NO_ADDITIONAL_DATA = nullptr;   // pass it into PostEvent/TriggerEvent if you don't need any additional data for the event
static const float      NO_DELAY = 0.0f;                // trigger this event immediately (on this / next frame)


//---------------------------------------------------------
// an event which we push into the events bus
//---------------------------------------------------------
struct Event
{
    // events can be dispatched immediately or delayed for a specified amount 
    // of time. If a delay is necessary this field is stamped with the time
    // the message should be dispatched
    double dispatchTime;

    // additional data for this event (not required to specify)
    EventData data;

    // unique identifier of this event
    EventID   id;
};

//---------------------------------------------------------
// a container for storing listeners to the event
//---------------------------------------------------------
class GameEvent
{
private:
    struct FuncName
    {
        char name[MAX_LEN_EVENT_LISTENER_NAME];
    };

    static const int MAX_NUM_LISTENERS = 4;

    // names of Lua-functions which are listening to this event
    FuncName listeners_[MAX_NUM_LISTENERS];

public:
    GameEvent();

    void AddListener   (const char* funcName);
    void RemoveListener(const char* funcName);

    void Notify        (const EventData* pData);

    int GetNumListeners() const;
};

//---------------------------------------------------------
// class name:  EventMgr
// desc:        storage for events; functional for events registration,
//              binding listeners to them and triggering events
//---------------------------------------------------------
class EventMgr
{
private:
    cvector<EventName> eventNames_;        // names of registered events
    cvector<EventID>   ids_;               // unique identifiers of registered events
    cvector<GameEvent> events_;            // listeners to the events
    const EventData*   pEventData_;        // a ptr to data of currently handled event, so we can get this data when execute LUA-script (or nullptr if no data for event is passed)                                    
    EventID            nextEventId_;       // used to create a unique ID for each event

    // events queue (a ring buffer)
    static const int MAX_EVENTS = 32;
    static Event s_EventsQueue_[MAX_EVENTS];

public:
    EventMgr();

    cvector<Event>&  GetDelayedEvents();
    const Event*     GetNextEvent();
    void             PostEvent(const EventID eventId, const float delay, const EventData* pData);
    void             PostEvent(const char* eventName, const float delay, const EventData* pData);
                     
    EventID          GetEventIdByName(const char* eventName) const;
    const char*      GetEventNameById(const EventID id) const;
                     
    EventID          Subscribe  (const char* eventName, const char* listenerFuncName);
    void             Unsubscribe(const char* eventName, const char* listenerFuncName);
                     
    void             TriggerEvent(const EventID id, const EventData* pData);
                     
    void             ClearEventsQueue();
    const EventData* GetEventData() const { return pEventData_; }
                 
private:         
    index        GetIdxByName(const char* eventName) const;
    index        GetIdxById(const EventID id) const;
};
