/**********************************************************************************\

    ******     ******    ******   ******    ********
    **    **  **    **  **    **  **    **  **    **
    **    **  **    **  **    **  **    **  **
    **    **  **    **  **    **  **    **  ********
    **    **  **    **  **    **  ******          **
    **    **  **    **  **    **  **  ***   **    **
    ******     ******    ******   **    **  ********

    Filename: lua_stuff.h
    Desc:     functional for work with Lua
    Created:  23.12.2026 by DimaSkup
\**********************************************************************************/
#pragma once

//---------------------------------------------------------
// include Lua headers and link its libs
//---------------------------------------------------------
extern "C"
{
#include <lua/lua.h>
#include <lua/lauxlib.h>
#include <lua/lualib.h>
}


#ifdef _WIN32
#pragma comment (lib, "../external/lib/lua/liblua55.a")
#endif

//---------------------------------------------------------
// forward declaration (pointer use only)
//---------------------------------------------------------
struct EnumValue;

//---------------------------------------------------------
// FUNCTIONS
//---------------------------------------------------------
void LuaErr(const char* fmt, ...);
void LuaRunInterpreter();

// scripts initialization
void LoadLuaScripts(const char* levelDirPath);
void LuaLoadScript(const char* filepath);

void LuaCall(const char* func);
void LuaCallVa(const char* func, const char* sig, ...);
void LuaBind(const char* funcName, lua_CFunction funcPtr);
void LuaRegEnumeration(const EnumValue* enumArr, const int count);


extern lua_State* g_pLuaState;
