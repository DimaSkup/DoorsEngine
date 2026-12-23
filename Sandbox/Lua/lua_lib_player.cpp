/**********************************************************************************\

    ******     ******    ******   ******    ********
    **    **  **    **  **    **  **    **  **    **
    **    **  **    **  **    **  **    **  **
    **    **  **    **  **    **  **    **  ********
    **    **  **    **  **    **  ******          **
    **    **  **    **  **    **  **  ***   **    **
    ******     ******    ******   **    **  ********

    Name:     lua_lib_player.h
    Desc:     a library for using in Lua to work with the player
    Created:  23.12.2026 by DimaSkup
\**********************************************************************************/
#include "../Common/pch.h"
#include "lua_lib_player.h"
#include <ECS/Entity/entity_mgr.h>


// the library name
static const char* s_LibName = "player";

//---------------------------------------------------------
// turn on/off the player's running mode
//---------------------------------------------------------
static int SetRunning(lua_State* L)
{
    assert(L);
    const bool bRunning = (bool)luaL_checkinteger(L, 1);
    ECS::g_EnttMgr.playerSys_.SetIsRunning(bRunning);

    return 0;   // number of results
}

//---------------------------------------------------------
// the library functions
//---------------------------------------------------------
static const struct luaL_Reg s_LibFunx[] =
{
    { "SetRunning", SetRunning },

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
void LuaLoadPlayerLib(lua_State* L)
{
    luaL_requiref(L, s_LibName, LibRequire, 1);
    lua_pop(L, 1);      // pop the library from the stack
}

