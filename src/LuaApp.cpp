#include "LuaApp.h"
#include "LuaHardwareDriver.h"
#include <SD.h>
#include <lualib.h>
#include <lauxlib.h>

LuaApp::LuaApp()
{
    initialized = false;
}


LuaApp::~LuaApp()
{
    exit();
}


bool LuaApp::init(
    const AppManifest &manifest
)
{
    if (initialized)
    {
        Serial.println(
            "LuaApp: already initialized"
        );

        return false;
    }

    if (!manifest.isValid())
    {
        Serial.println(
            "LuaApp: invalid manifest"
        );

        return false;
    }

    /*
     * Копируем manifest.
     *
     * Поэтому после init() исходный
     * AppManifest может быть уничтожен.
     */

    appManifest = manifest;

    context.manifest = &appManifest;

    context.running = false;
    context.paused = false;

    /*
     * Создаём отдельную Lua VM
     * для этого приложения.
     */

    if (!createLuaVM())
    {
        context.manifest = nullptr;

        return false;
    }

    /*
     * Здесь позже будет регистрация
     * TFT / RTC / SD / AUDIO и т.д.
     */

    registerLuaAPI();

    initialized = true;

    Serial.println(
        "LuaApp initialized"
    );

    Serial.println(
        "  Name: " +
        appManifest.name
    );

    Serial.println(
        "  Version: " +
        appManifest.version
    );

    Serial.println(
        "  Description: " +
        appManifest.description
    );

    Serial.println(
        "  Script: " +
        appManifest.scriptPath
    );

    return true;
}


void LuaApp::destroyLuaVM()
{
    if (context.lua)
    {
        lua_close(
            context.lua
        );

        context.lua = nullptr;
    }
}


bool LuaApp::checkScriptPath()
{
    if (appManifest.scriptPath.length() == 0)
    {
        Serial.println(
            "LuaApp: empty script path"
        );

        return false;
    }

    String path =
        appManifest.scriptPath;

    path.toLowerCase();

    if (!path.endsWith(".kls"))
    {
        Serial.println(
            "LuaApp: script is not .kls"
        );

        return false;
    }

    if (!SD.exists(
            appManifest.scriptPath))
    {
        Serial.println(
            "LuaApp: script not found"
        );

        return false;
    }

    return true;
}


bool LuaApp::run()
{
    if (!initialized)
    {
        Serial.println(
            "LuaApp: not initialized"
        );

        return false;
    }

    if (context.running)
    {
        Serial.println(
            "LuaApp: already running"
        );

        return false;
    }

    if (!checkScriptPath())
        return false;

    context.running = true;
    context.paused = false;

    Serial.println(
        "LuaApp: starting " +
        appManifest.name
    );

    /*
     * Сейчас выполнение блокирующее.
     *
     * В будущем здесь появится scheduler/coroutine.
     */

    int result =
        luaL_dofile(
            context.lua,
            appManifest.scriptPath.c_str()
        );

    if (result != LUA_OK)
    {
        const char *error =
            lua_tostring(
                context.lua,
                -1
            );

        Serial.println(
            "LuaApp: Lua error"
        );

        if (error)
        {
            Serial.println(error);
        }

        lua_pop(
            context.lua,
            1
        );
    }

    context.running = false;
    context.paused = false;

    Serial.println(
        "LuaApp: application finished"
    );

    return result == LUA_OK;
}


void LuaApp::exit()
{
    if (!initialized)
        return;

    Serial.println(
        "LuaApp: exiting " +
        appManifest.name
    );

    context.running = false;
    context.paused = false;

    destroyLuaVM();

    context.manifest = nullptr;

    initialized = false;
}


void LuaApp::pause()
{
    /*
     * Пока НЕ останавливаем Lua.
     *
     * Просто сохраняем состояние,
     * чтобы API класса уже существовал.
     */

    if (!context.running)
        return;

    context.paused = true;
}


void LuaApp::resume()
{
    if (!context.running)
        return;

    context.paused = false;
}


const AppManifest &
LuaApp::getManifest() const
{
    return appManifest;
}


AppContext *
LuaApp::getContext()
{
    return &context;
}


lua_State *
LuaApp::getLuaState()
{
    return context.lua;
}


bool LuaApp::isInitialized() const
{
    return initialized;
}


bool LuaApp::isRunning() const
{
    return context.running;
}


bool LuaApp::isPaused() const
{
    return context.paused;
}


void LuaApp::registerLuaAPI()
{
    if (!context.lua)
        return;

    registerLuaFunctions(
        context.lua,
        &context
    );
}
bool LuaApp::createLuaVM()
{
    context.lua = luaL_newstate();

    if (!context.lua)
    {
        Serial.println(
            "LuaApp: cannot create Lua VM"
        );

        return false;
    }

    /*
     * Даём только безопасные стандартные
     * библиотеки Lua.
     */

    luaopen_base(context.lua);
    luaopen_table(context.lua);
    luaopen_string(context.lua);
    luaopen_math(context.lua);

    return true;
}