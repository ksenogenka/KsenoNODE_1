#include "LuaHardwareDriver.h"

#include "AppContext.h"
#include "AppPermissions.h"

#include <Arduino.h>
#include <SD.h>
#include <TFT_eSPI.h>
#include <RTClib.h>

#include <lauxlib.h>
#include <lualib.h>

/*
 * Эти объекты реально создаются в main.cpp.
 * Здесь мы только сообщаем компилятору,
 * что они существуют.
 */

extern TFT_eSPI tft;
extern RTC_DS1307 rtc;

/*
 * WavePlayer объявлен и создан в main.cpp.
 *
 * Нам нужно знать хотя бы интерфейс методов,
 * которые используем.
 */

class WavePlayer
{
public:
    void playWAV(const char *path);
};

extern WavePlayer sound;

/*
 * Эта функция также находится в main.cpp.
 */

extern int Dialog_message(
    const String title,
    const String message,
    int num_of_selections,
    const String sel1,
    const String sel2,
    const String sel3
);


/*
 * ============================================================
 *                  APP CONTEXT
 * ============================================================
 *
 * Lua 5.1 не имеет lua_getextraspace(),
 * поэтому связываем lua_State и AppContext
 * через registry.
 */

static char contextRegistryKey;


static void setAppContext(
    lua_State *L,
    AppContext *context
)
{
    lua_pushlightuserdata(
        L,
        (void *)&contextRegistryKey
    );

    lua_pushlightuserdata(
        L,
        (void *)context
    );

    lua_settable(
        L,
        LUA_REGISTRYINDEX
    );
}


static AppContext *getAppContext(
    lua_State *L
)
{
    lua_pushlightuserdata(
        L,
        (void *)&contextRegistryKey
    );

    lua_gettable(
        L,
        LUA_REGISTRYINDEX
    );

    AppContext *context =
        (AppContext *)lua_touserdata(
            L,
            -1
        );

    lua_pop(L, 1);

    return context;
}


/*
 * ============================================================
 *                       TFT
 * ============================================================
 */

static int lua_tft_clear(
    lua_State *L
)
{
    AppContext *ctx = getAppContext(L);

    if (!ctx ||
        !ctx->hasPermission(APP_PERM_TFT))
    {
        return luaL_error(
            L,
            "TFT permission denied"
        );
    }

    uint16_t color = TFT_BLACK;

    if (lua_gettop(L) >= 1)
    {
        color =
            (uint16_t)luaL_checkinteger(
                L,
                1
            );
    }

    tft.fillScreen(color);

    return 0;
}


static int lua_tft_text(
    lua_State *L
)
{
    AppContext *ctx = getAppContext(L);

    if (!ctx ||
        !ctx->hasPermission(APP_PERM_TFT))
    {
        return luaL_error(
            L,
            "TFT permission denied"
        );
    }

    int16_t x =
        (int16_t)luaL_checkinteger(L, 1);

    int16_t y =
        (int16_t)luaL_checkinteger(L, 2);

    const char *text =
        luaL_checkstring(L, 3);

    tft.setCursor(x, y);
    tft.print(text);

    return 0;
}


static int lua_tft_pixel(
    lua_State *L
)
{
    AppContext *ctx = getAppContext(L);

    if (!ctx ||
        !ctx->hasPermission(APP_PERM_TFT))
    {
        return luaL_error(
            L,
            "TFT permission denied"
        );
    }

    int16_t x =
        (int16_t)luaL_checkinteger(L, 1);

    int16_t y =
        (int16_t)luaL_checkinteger(L, 2);

    uint16_t color =
        (uint16_t)luaL_checkinteger(L, 3);

    tft.drawPixel(
        x,
        y,
        color
    );

    return 0;
}


static int lua_tft_rect(
    lua_State *L
)
{
    AppContext *ctx = getAppContext(L);

    if (!ctx ||
        !ctx->hasPermission(APP_PERM_TFT))
    {
        return luaL_error(
            L,
            "TFT permission denied"
        );
    }

    int x =
        luaL_checkinteger(L, 1);

    int y =
        luaL_checkinteger(L, 2);

    int w =
        luaL_checkinteger(L, 3);

    int h =
        luaL_checkinteger(L, 4);

    uint16_t color =
        (uint16_t)luaL_checkinteger(L, 5);

    tft.drawRect(
        x,
        y,
        w,
        h,
        color
    );

    return 0;
}


/*
 * ============================================================
 *                       RTC
 * ============================================================
 */

static int lua_rtc_now(
    lua_State *L
)
{
    AppContext *ctx = getAppContext(L);

    if (!ctx ||
        !ctx->hasPermission(APP_PERM_RTC_READ))
    {
        return luaL_error(
            L,
            "RTC_READ permission denied"
        );
    }

    DateTime now = rtc.now();

    /*
     * Возвращаем Lua table:
     *
     * {
     *     year = ...,
     *     month = ...,
     *     day = ...,
     *     hour = ...,
     *     minute = ...,
     *     second = ...
     * }
     */

    lua_newtable(L);

    lua_pushinteger(L, now.year());
    lua_setfield(L, -2, "year");

    lua_pushinteger(L, now.month());
    lua_setfield(L, -2, "month");

    lua_pushinteger(L, now.day());
    lua_setfield(L, -2, "day");

    lua_pushinteger(L, now.hour());
    lua_setfield(L, -2, "hour");

    lua_pushinteger(L, now.minute());
    lua_setfield(L, -2, "minute");

    lua_pushinteger(L, now.second());
    lua_setfield(L, -2, "second");

    return 1;
}


static int lua_rtc_set(
    lua_State *L
)
{
    AppContext *ctx = getAppContext(L);

    if (!ctx ||
        !ctx->hasPermission(APP_PERM_RTC_WRITE))
    {
        return luaL_error(
            L,
            "RTC_WRITE permission denied"
        );
    }

    int year =
        luaL_checkinteger(L, 1);

    int month =
        luaL_checkinteger(L, 2);

    int day =
        luaL_checkinteger(L, 3);

    int hour =
        luaL_checkinteger(L, 4);

    int minute =
        luaL_checkinteger(L, 5);

    int second =
        luaL_optinteger(L, 6, 0);

    rtc.adjust(
        DateTime(
            year,
            month,
            day,
            hour,
            minute,
            second
        )
    );

    return 0;
}


/*
 * ============================================================
 *                       AUDIO
 * ============================================================
 */

static int lua_sound_play(
    lua_State *L
)
{
    AppContext *ctx = getAppContext(L);

    if (!ctx ||
        !ctx->hasPermission(APP_PERM_AUDIO))
    {
        return luaL_error(
            L,
            "AUDIO permission denied"
        );
    }

    const char *path =
        luaL_checkstring(L, 1);

    String filePath = path;

    if (!ctx->canReadFile(filePath))
    {
        return luaL_error(
            L,
            "Audio file access denied"
        );
    }

    if (!SD.exists(filePath))
    {
        return luaL_error(
            L,
            "Audio file not found"
        );
    }

    sound.playWAV(
        filePath.c_str()
    );

    return 0;
}


/*
 * ============================================================
 *                       DIALOG
 * ============================================================
 */

static int lua_dialog_show(
    lua_State *L
)
{
    AppContext *ctx = getAppContext(L);

    /*
     * Dialog пока считается системным API.
     * Отдельного permission для него нет.
     */

    if (!ctx)
    {
        return luaL_error(
            L,
            "Invalid application context"
        );
    }

    const char *title =
        luaL_checkstring(L, 1);

    const char *message =
        luaL_checkstring(L, 2);

    int result =
        Dialog_message(
            String(title),
            String(message),
            0,
            "",
            "",
            ""
        );

    lua_pushinteger(
        L,
        result
    );

    return 1;
}


/*
 * ============================================================
 *                       FILE
 * ============================================================
 */

static int lua_file_exists(
    lua_State *L
)
{
    AppContext *ctx = getAppContext(L);

    if (!ctx ||
        !ctx->hasPermission(APP_PERM_SD_READ))
    {
        return luaL_error(
            L,
            "SD_READ permission denied"
        );
    }

    const char *path =
        luaL_checkstring(L, 1);

    String filePath = path;

    if (!ctx->canReadFile(filePath))
    {
        luaL_error(
            L,
            "File access denied"
        );
    }

    lua_pushboolean(
        L,
        SD.exists(filePath)
    );

    return 1;
}


static int lua_file_read(
    lua_State *L
)
{
    AppContext *ctx = getAppContext(L);

    if (!ctx ||
        !ctx->hasPermission(APP_PERM_SD_READ))
    {
        return luaL_error(
            L,
            "SD_READ permission denied"
        );
    }

    const char *path =
        luaL_checkstring(L, 1);

    String filePath = path;

    if (!ctx->canReadFile(filePath))
    {
        return luaL_error(
            L,
            "File access denied"
        );
    }

    File file =
        SD.open(
            filePath,
            FILE_READ
        );

    if (!file)
    {
        return luaL_error(
            L,
            "Cannot open file"
        );
    }

    String content =
        file.readString();

    file.close();

    lua_pushlstring(
        L,
        content.c_str(),
        content.length()
    );

    return 1;
}


static int lua_file_write(
    lua_State *L
)
{
    AppContext *ctx = getAppContext(L);

    if (!ctx ||
        !ctx->hasPermission(APP_PERM_SD_WRITE))
    {
        return luaL_error(
            L,
            "SD_WRITE permission denied"
        );
    }

    const char *path =
        luaL_checkstring(L, 1);

    const char *data =
        luaL_checkstring(L, 2);

    String filePath = path;

    if (!ctx->canWriteFile(filePath))
    {
        return luaL_error(
            L,
            "File write access denied"
        );
    }

    File file =
        SD.open(
            filePath,
            FILE_WRITE
        );

    if (!file)
    {
        return luaL_error(
            L,
            "Cannot open file for writing"
        );
    }

    size_t written =
        file.print(data);

    file.close();

    lua_pushboolean(
        L,
        written == strlen(data)
    );

    return 1;
}


/*
 * ============================================================
 *                  REGISTRATION HELPERS
 * ============================================================
 */

static void registerTFT(
    lua_State *L
)
{
    lua_newtable(L);

    lua_pushcfunction(
        L,
        lua_tft_clear
    );
    lua_setfield(
        L,
        -2,
        "clear"
    );

    lua_pushcfunction(
        L,
        lua_tft_text
    );
    lua_setfield(
        L,
        -2,
        "text"
    );

    lua_pushcfunction(
        L,
        lua_tft_pixel
    );
    lua_setfield(
        L,
        -2,
        "pixel"
    );

    lua_pushcfunction(
        L,
        lua_tft_rect
    );
    lua_setfield(
        L,
        -2,
        "rect"
    );

    lua_setglobal(
        L,
        "tft"
    );
}


static void registerRTC(
    lua_State *L
)
{
    lua_newtable(L);

    lua_pushcfunction(
        L,
        lua_rtc_now
    );
    lua_setfield(
        L,
        -2,
        "now"
    );

    lua_pushcfunction(
        L,
        lua_rtc_set
    );
    lua_setfield(
        L,
        -2,
        "set"
    );

    lua_setglobal(
        L,
        "rtc"
    );
}


static void registerSound(
    lua_State *L
)
{
    lua_newtable(L);

    lua_pushcfunction(
        L,
        lua_sound_play
    );
    lua_setfield(
        L,
        -2,
        "play"
    );

    lua_setglobal(
        L,
        "sound"
    );
}


static void registerDialog(
    lua_State *L
)
{
    lua_newtable(L);

    lua_pushcfunction(
        L,
        lua_dialog_show
    );
    lua_setfield(
        L,
        -2,
        "show"
    );

    lua_setglobal(
        L,
        "dialog"
    );
}


static void registerFile(
    lua_State *L
)
{
    lua_newtable(L);

    lua_pushcfunction(
        L,
        lua_file_exists
    );
    lua_setfield(
        L,
        -2,
        "exists"
    );

    lua_pushcfunction(
        L,
        lua_file_read
    );
    lua_setfield(
        L,
        -2,
        "read"
    );

    lua_pushcfunction(
        L,
        lua_file_write
    );
    lua_setfield(
        L,
        -2,
        "write"
    );

    lua_setglobal(
        L,
        "file"
    );
}


/*
 * ============================================================
 *                  MAIN REGISTRATION
 * ============================================================
 */

void registerLuaFunctions(
    lua_State *L,
    AppContext *context
)
{
    if (!L || !context)
        return;

    setAppContext(
        L,
        context
    );

    registerTFT(L);
    registerRTC(L);
    registerSound(L);
    registerDialog(L);
    registerFile(L);

    Serial.println(
        "LuaHardwareDriver: API registered"
    );
}