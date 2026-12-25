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
#include "../Game/game.h"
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
    Game->GetECS()->playerSys_.SetIsRunning(bRunning);

    return 0;   // number of results
}

//---------------------------------------------------------
// setup movement direction for the player
//---------------------------------------------------------
static int SetMoveDir(lua_State* L)
{
    assert(L);
    const float dirX = (float)luaL_checknumber(L, 1);
    const float dirY = (float)luaL_checknumber(L, 2);
    const float dirZ = (float)luaL_checknumber(L, 3);

    Game->GetECS()->playerSys_.SetMoveDir({ dirX, dirY, dirZ });
    return 0;   // number of results;
}

//---------------------------------------------------------
// try to jump
//---------------------------------------------------------
static int Jump(lua_State* L)
{
    assert(L);
    Game->GetECS()->playerSys_.Move(ECS::ePlayerState::JUMP);
    return 0;   // number of results;
}

//---------------------------------------------------------
// register the library functions
//---------------------------------------------------------
static const struct luaL_Reg s_LibFunx[] =
{
    { "SetRunning", SetRunning },
    { "SetMoveDir", SetMoveDir },
    { "Jump", Jump },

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

