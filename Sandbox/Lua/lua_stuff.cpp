/**********************************************************************************\

    ******     ******    ******   ******    ********
    **    **  **    **  **    **  **    **  **    **
    **    **  **    **  **    **  **    **  **
    **    **  **    **  **    **  **    **  ********
    **    **  **    **  **    **  ******          **
    **    **  **    **  **    **  **  ***   **    **
    ******     ******    ******   **    **  ********

    Name:     lua_stuff.cpp
    Desc:     implementation of functional for work with Lua
    Created:  23.12.2026 by DimaSkup
\**********************************************************************************/
#include "../Common/pch.h"
#include "lua_stuff.h"
#include <stdlib.h>
#include <string.h>
#pragma warning (disable : 4996)


//---------------------------------------------------------
// instantiate a global ptr to LUA state
//---------------------------------------------------------
lua_State* g_pLuaState = nullptr;

//---------------------------------------------------------
// call it when we fucked up during working with Lua
//---------------------------------------------------------
void LuaErr(const char* fmt, ...)
{
    assert(g_pLuaState);

    va_list args;
    va_start(args, fmt);
    vfprintf(stderr, fmt, args);
    fprintf(stderr, "\n");
    va_end(args);
    lua_close(g_pLuaState);
    exit(EXIT_FAILURE);
}

//---------------------------------------------------------
// run a primitive Lua interpreter in the console/terminal
//---------------------------------------------------------
void LuaRunInterpreter()
{
    assert(g_pLuaState);
    lua_State* L = g_pLuaState;

    char buf[256];
    int err = 0;

    while (fgets(buf, sizeof(buf), stdin) != NULL)
    {
        err = luaL_loadstring(L, buf) || lua_pcall(L, 0, 0, 0);
        if (err)
        {
            fprintf(stderr, "%s\n", lua_tostring(L, -1));
            lua_pop(L, 1);          // pop error msg from the stack
        }
    }
}

//---------------------------------------------------------
// initial load / hot reload of all the LUA-scripts
//---------------------------------------------------------
void LoadLuaScripts(const char* levelDirPath)
{
    assert(levelDirPath && levelDirPath[0] != '\0');

    LogMsg(LOG, "load/reload LUA scripts: start");

    int count = 0;
    char buf[128];
    char scriptFilename[128];

    char filepath[128];
    snprintf(filepath, sizeof(filepath), "%s/scripts/scripts.cfg", levelDirPath);

    FILE* fp = fopen(filepath, "r");
    if (!fp)
        LogFatal(LOG, ERR_OPEN_FILE, filepath);

    // skip comments section
    while (fgets(buf, sizeof(buf), fp))
    {
        if (buf[0] != ';')
            break;
    }

    // make sure that we're reading the proper file
    assert(strncmp(buf, "scripts", 7) == 0);


    while (fgets(buf, sizeof(buf), fp))
    {
        // we've done here
        if (buf[0] == '}')
            break;

        count = sscanf(buf, "%s", scriptFilename);
        assert(count == 1);

        // generate a script's path relatively to the working dir
        char fullRelPath[128];
        snprintf(fullRelPath, sizeof(fullRelPath), "%s/scripts/%s", levelDirPath, scriptFilename);


        LuaLoadScript(scriptFilename);
    }

    fclose(fp);
    LogMsg(LOG, "load/reload LUA script: success");
}

//---------------------------------------------------------
// load and "compile" a script by input path (relatively to the scripts directory)
//---------------------------------------------------------
void LuaLoadScript(const char* filepath)
{
    assert(g_pLuaState);
    assert(filepath && filepath[0] != '\0');

    lua_State* L = g_pLuaState;

    const int status = luaL_loadfile(g_pLuaState, filepath);

    if ((status != LUA_OK) || lua_pcall(g_pLuaState, 0, 0, 0))
    {
        const char* errMsg = lua_tostring(g_pLuaState, -1);

        LogErr(LOG, "failed to load a LUA script: %s", filepath);

        switch (status)
        {
        case LUA_ERRSYNTAX:
            LuaErr("Syntax err: %s", errMsg);  // syntax error in the file
            break;
        case LUA_ERRMEM:
            LuaErr("Memory err: %s", errMsg);  // memory allocation error
            break;
        case LUA_ERRFILE:
            LuaErr("File err: %s", errMsg);    // file-related error (can't open/read)
            break;
        default:
            LuaErr("Unknown err: %s", errMsg);
        }
    }
}

//---------------------------------------------------------
// Desc:  call a Lua-function with no arguments and no results 
// Args:  func - name of the function to call
//---------------------------------------------------------
void LuaCall(const char* func)
{
    assert(g_pLuaState);
    assert(func && func[0] != '\0');

    // 1. push function
    lua_getglobal(g_pLuaState, func);

    // 3. call the function
    if (lua_pcall(g_pLuaState, 0, 0, 0) != LUA_OK)  // do the call
    {
        LogErr(LOG, "err calling Lua func '%s': %s", func, lua_tostring(g_pLuaState, -1));
    }

    //LuaErr("err calling Lua func '%s': %s", func, lua_tostring(g_pLuaState, -1));
}

//---------------------------------------------------------
// Desc:  generic call function (call some function from the Lua script)
// Args:  func - name of the function
//        sig  - signature of the function (args + result)
//        ...  - variadic arguments
//---------------------------------------------------------
void LuaCallVa(const char* func, const char* sig, ...)
{
    assert(g_pLuaState);
    assert(func && func[0] != '\0');

    lua_State* L = g_pLuaState;

    va_list va;
    int narg = 0;   // number of arguments
    int nres = 0;   // number of results

    // 1. push function
    lua_getglobal(L, func);

    // 2. pushing arguments (repeat for each arg)
    va_start(va, sig);

    for (; *sig; ++narg)
    {
        // check stack space
        luaL_checkstack(L, 1, "too many args on the Lua stack");

        switch (*sig++)
        {
        case 'd':       // double arg
            lua_pushnumber(L, va_arg(va, double));
            break;

        case 'i':       // integer arg
        {
            int iVal = va_arg(va, int);
            lua_pushinteger(L, iVal);
            break;
        }

        case 's':       // string arg
            lua_pushstring(L, va_arg(va, char*));
            break;

        case '>':       // end of args (in signature it's a separator btw args and results)
            goto endargs;

        default:
            LuaErr("invalid option (%c)", *(sig - 1));
        }
    }
endargs:

    // 3. call the function
    nres = (int)strlen(sig);

    if (lua_pcall(L, narg, nres, 0) != LUA_OK)  // do the call
    {
        LogErr(LOG, "err calling Lua func '%s': %s", func, lua_tostring(L, -1));
        //LuaErr("err calling Lua func '%s': %s", func, lua_tostring(L, -1));
    }

    // 4. get results
    nres = -nres;       // stack index of first result
    while (*sig)
    {
        switch (*sig++)
        {
        case 'd':       // double result
        {
            int isnum;
            double n = lua_tonumberx(L, nres, &isnum);
            if (!isnum)
                LuaErr("wrong result type (double)");

            *va_arg(va, double*) = n;
            break;
        }

        case 'i':       // int result
        {
            int isnum;
            int n = (int)lua_tointegerx(L, nres, &isnum);
            if (!isnum)
                LuaErr("wrong result type (int)");

            *va_arg(va, int*) = n;
            break;
        }

        case 's':       // string result
        {
            const char* s = lua_tostring(L, nres);
            if (s == NULL)
                LuaErr("wrong result type (string)");

            *va_arg(va, const char**) = s;
            break;
        }

        default:
            LuaErr("invalid option (%c)", *(sig - 1));
        }
        nres++;
    }

    va_end(va);
}

//---------------------------------------------------------
// register C/C++ functions
//---------------------------------------------------------
void LuaBind(const char* funcName, lua_CFunction funcPtr)
{
    assert(g_pLuaState);
    assert(funcName && funcName[0] != '\0');
    assert(funcPtr);

    lua_register(g_pLuaState, funcName, funcPtr);
}

//---------------------------------------------------------
// register a bunch of global integers (enumeration values)
//---------------------------------------------------------
void LuaRegEnumeration(const EnumValue* enumArr, const int count)
{
    assert(g_pLuaState);
    assert(enumArr);
    assert(count > 0);

    for (int i = 0; i < count; ++i)
    {
        lua_pushinteger(g_pLuaState, enumArr[i].value);   // value of enumeration field
        lua_setglobal(g_pLuaState, enumArr[i].name);    // key / index / name of global
    }
}
