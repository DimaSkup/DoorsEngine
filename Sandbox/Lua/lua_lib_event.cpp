/**********************************************************************************\

    ******     ******    ******   ******    ********
    **    **  **    **  **    **  **    **  **    **
    **    **  **    **  **    **  **    **  **
    **    **  **    **  **    **  **    **  ********
    **    **  **    **  **    **  ******          **
    **    **  **    **  **    **  **  ***   **    **
    ******     ******    ******   **    **  ********

    Name:     lua_lib_event.cpp
    Desc:     a library for using in Lua to work with events
    Created:  25.12.2026 by DimaSkup
\**********************************************************************************/
#include "../Common/pch.h"
#include "lua_lib_event.h"
#include "../Game/game.h"
#include "../Game/event_mgr.h"


// the library name
static const char* s_LibName = "event";

//---------------------------------------------------------
// return 1 integer related to the game event which are currently handled
//---------------------------------------------------------
static int GetInt(lua_State* L)
{
    assert(L);
    const EventData* pData = Game->GetEventMgr()->GetEventData();
    assert(pData);

    lua_pushinteger(L, pData->ix);
    return 1;   // number of results
}

//---------------------------------------------------------
// return 3 floats (vec3) related to the game event which are currently handled
// (for instance: move player towards some direction in 3d space - use 3d vector)
//---------------------------------------------------------
static int GetVec3(lua_State* L)
{
    assert(L);
    const EventData* pData = Game->GetEventMgr()->GetEventData();
    assert(pData);

    lua_pushnumber(L, pData->fx);
    lua_pushnumber(L, pData->fy);
    lua_pushnumber(L, pData->fz);
    return 3;   // number of results
}

//---------------------------------------------------------
// the library functions
//---------------------------------------------------------
static const struct luaL_Reg s_LibFunx[] =
{
    { "GetInt", GetInt },
    { "GetVec3", GetVec3 },

    {NULL, NULL}
};

//---------------------------------------------------------
// create the lib
//---------------------------------------------------------
static int LibRequire(lua_State* L)
{
    assert(L);
    luaL_newlib(L, s_LibFunx);
    return 1;   // number of results
}

//---------------------------------------------------------
// register the lib for the input Lua-state
//---------------------------------------------------------
void LuaLoadEventLib(lua_State* L)
{
    assert(L);
    luaL_requiref(L, s_LibName, LibRequire, 1);
    lua_pop(L, 1);  // pop the library from the stack
}
