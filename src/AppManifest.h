#pragma once

#include <Arduino.h>

#include "AppPermissions.h"

class AppManifest
{
public:

    static const uint8_t MAX_STORAGE_PATHS = 4;

    String name;
    String version;
    String description;

    uint32_t permissions;

    String storagePaths[MAX_STORAGE_PATHS];
    uint8_t storagePathCount;

    String scriptPath;

    AppManifest()
    {
        clear();
    }

    void clear()
    {
        name = "";
        version = "";
        description = "";

        permissions = APP_PERM_NONE;

        storagePathCount = 0;

        scriptPath = "";
    }

    bool isValid() const
    {
        return
            name.length() > 0 &&
            version.length() > 0 &&
            description.length() > 0 &&
            scriptPath.length() > 0;
    }

    bool hasPermission(AppPermission permission) const
    {
        return ::hasPermission(
            permissions,
            permission
        );
    }

    bool addStoragePath(const String &path)
    {
        if (storagePathCount >= MAX_STORAGE_PATHS)
            return false;

        if (path.length() == 0)
            return false;

        storagePaths[storagePathCount++] = path;

        return true;
    }

    bool canAccessPath(
        const String &path,
        bool write
    ) const
    {
        /*
         * Сначала проверяем само разрешение SD.
         */

        if (write)
        {
            if (!hasPermission(APP_PERM_SD_WRITE))
                return false;
        }
        else
        {
            if (!hasPermission(APP_PERM_SD_READ))
                return false;
        }

        /*
         * Если storage не указан, приложение
         * не получает доступа к произвольным
         * файлам SD.
         */

        if (storagePathCount == 0)
            return false;

        String normalized = path;

        if (!normalized.startsWith("/"))
            normalized = "/" + normalized;

        while (normalized.indexOf("//") >= 0)
            normalized.replace("//", "/");

        if (normalized.length() > 1 &&
            normalized.endsWith("/"))
        {
            normalized.remove(normalized.length() - 1);
        }

        /*
         * Проверяем, находится ли файл
         * внутри одной из разрешённых папок.
         */

        for (uint8_t i = 0; i < storagePathCount; i++)
        {
            String base = storagePaths[i];

            if (!base.startsWith("/"))
                base = "/" + base;

            while (base.indexOf("//") >= 0)
                base.replace("//", "/");

            if (base.length() > 1 &&
                base.endsWith("/"))
            {
                base.remove(base.length() - 1);
            }

            /*
             * Разрешаем:
             *
             * /apps/test/file.txt
             *
             * если разрешено:
             *
             * /apps/test
             *
             * Но НЕ:
             *
             * /apps/test2/file.txt
             */

            if (normalized == base)
                return true;

            if (normalized.startsWith(base + "/"))
                return true;
        }

        return false;
    }
};