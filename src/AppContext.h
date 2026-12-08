#pragma once

#include <Arduino.h>

extern "C"
{
#include <lua.h>
}

#include "AppManifest.h"

struct AppContext
{
    lua_State *lua;

    AppManifest *manifest;

    bool running;
    bool paused;

    AppContext()
    {
        lua = nullptr;
        manifest = nullptr;

        running = false;
        paused = false;
    }

    bool hasPermission(
        AppPermission permission
    ) const
    {
        if (!manifest)
            return false;

        return manifest->hasPermission(
            permission
        );
    }

    bool canReadFile(
        const String &path
    ) const
    {
        if (!manifest)
            return false;

        return manifest->canAccessPath(
            path,
            false
        );
    }

    bool canWriteFile(
        const String &path
    ) const
    {
        if (!manifest)
            return false;

        return manifest->canAccessPath(
            path,
            true
        );
    }
};