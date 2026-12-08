#pragma once

#include <Arduino.h>

extern "C"
{
#include <lua.h>
}

#include "AppManifest.h"
#include "AppContext.h"

class LuaApp
{
public:

    LuaApp();

    ~LuaApp();

    /*
     * Инициализация уже готового manifest.
     */
    bool init(
        const AppManifest &manifest
    );

    /*
     * Запуск приложения.
     */
    bool run();

    /*
     * Остановка.
     */
    void exit();

    /*
     * Пока заглушки.
     */
    void pause();
    void resume();

    /*
     * Информация.
     */
    const AppManifest &getManifest() const;

    AppContext *getContext();

    lua_State *getLuaState();

    /*
     * Состояние.
     */
    bool isInitialized() const;
    bool isRunning() const;
    bool isPaused() const;

private:

    AppManifest appManifest;

    AppContext context;

    bool initialized;

    bool createLuaVM();
    void destroyLuaVM();

    void registerLuaAPI();

    bool checkScriptPath();
};