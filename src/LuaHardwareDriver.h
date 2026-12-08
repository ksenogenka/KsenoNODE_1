#pragma once

extern "C"
{
#include <lua.h>
}

struct AppContext;

/*
 * Регистрирует API KsenoNODE
 * в конкретном Lua VM.
 */
void registerLuaFunctions(
    lua_State *L,
    AppContext *context
);