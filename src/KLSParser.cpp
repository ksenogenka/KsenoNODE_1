#include "KLSParser.h"

#include <SD.h>

static const char *KLS_MAGIC = "--[[ KSENONODE APP v1";
static const char *KLS_END   = "]]";

bool KLSParser::parse(
    const String &path,
    AppManifest &manifest,
    String &error
)
{
    manifest.clear();
    error = "";

    /*
     * Проверяем расширение.
     */

    if (!isKLSPath(path))
    {
        error = "File is not a .kls file";
        return false;
    }

    /*
     * Проверяем существование файла.
     */

    if (!SD.exists(path))
    {
        error = "KLS file not found";
        return false;
    }

    File file = SD.open(path, FILE_READ);

    if (!file)
    {
        error = "Cannot open KLS file";
        return false;
    }

    /*
     * Первая строка должна быть:
     *
     * --[[ KSENONODE APP v1
     */

    String line = file.readStringUntil('\n');
    line.trim();

    if (line != KLS_MAGIC)
    {
        file.close();

        error = "Invalid KLS header";
        return false;
    }

    bool headerEnded = false;

    while (file.available())
    {
        line = file.readStringUntil('\n');
        line.trim();

        /*
         * Конец манифеста.
         */

        if (line == KLS_END)
        {
            headerEnded = true;
            break;
        }

        /*
         * Пустые строки внутри заголовка
         * игнорируем.
         */

        if (line.length() == 0)
            continue;

        /*
         * Передаём строку обработчику.
         */

        if (!parseHeaderLine(
                line,
                manifest,
                error))
        {
            file.close();
            return false;
        }
    }

    file.close();

    if (!headerEnded)
    {
        error = "KLS header is not closed";
        return false;
    }

    /*
     * Обязательные поля.
     */

    if (manifest.name.length() == 0)
    {
        error = "Missing field: name";
        return false;
    }

    if (manifest.version.length() == 0)
    {
        error = "Missing field: version";
        return false;
    }

    if (manifest.description.length() == 0)
    {
        error = "Missing field: description";
        return false;
    }

    /*
     * SD_WRITE обязательно должен иметь
     * хотя бы одну storage-папку.
     */

    if (manifest.hasPermission(APP_PERM_SD_WRITE) &&
        manifest.storagePathCount == 0)
    {
        error =
            "SD_WRITE requires storage path";

        return false;
    }

    manifest.scriptPath = path;

    return true;
}


bool KLSParser::parseHeaderLine(
    const String &line,
    AppManifest &manifest,
    String &error
)
{
    int separator = line.indexOf(':');

    if (separator <= 0)
    {
        error =
            "Invalid manifest line: " + line;

        return false;
    }

    String key =
        trim(line.substring(0, separator));

    String value =
        trim(line.substring(separator + 1));

    key = uppercase(key);

    if (key == "NAME")
    {
        manifest.name = value;
    }
    else if (key == "VERSION")
    {
        manifest.version = value;
    }
    else if (key == "DESCRIPTION")
    {
        manifest.description = value;
    }
    else if (key == "DEVICES")
    {
        if (!parseDevices(
                value,
                manifest,
                error))
        {
            return false;
        }
    }
    else if (key == "STORAGE")
    {
        /*
         * storage: /apps/test
         *
         * Можно указать несколько папок:
         *
         * storage: /apps/test,/temp/test
         */

        int start = 0;

        while (start < value.length())
        {
            int comma =
                value.indexOf(',', start);

            String path;

            if (comma == -1)
            {
                path =
                    value.substring(start);

                start = value.length();
            }
            else
            {
                path =
                    value.substring(
                        start,
                        comma
                    );

                start = comma + 1;
            }

            path = trim(path);

            if (path.length() == 0)
                continue;

            if (!manifest.addStoragePath(path))
            {
                error =
                    "Too many storage paths";

                return false;
            }
        }
    }
    else
    {
        /*
         * Неизвестное поле пока считаем ошибкой.
         *
         * Это позволит не пропустить опечатку:
         *
         * descriptin: ...
         */

        error =
            "Unknown manifest field: " + key;

        return false;
    }

    return true;
}


bool KLSParser::parseDevices(
    const String &value,
    AppManifest &manifest,
    String &error
)
{
    int start = 0;

    while (start < value.length())
    {
        int comma =
            value.indexOf(',', start);

        String device;

        if (comma == -1)
        {
            device =
                value.substring(start);

            start = value.length();
        }
        else
        {
            device =
                value.substring(
                    start,
                    comma
                );

            start = comma + 1;
        }

        device = uppercase(trim(device));

        if (device.length() == 0)
            continue;

        if (!addPermissionByName(
                device,
                manifest))
        {
            error =
                "Unknown device permission: " +
                device;

            return false;
        }
    }

    return true;
}


bool KLSParser::addPermissionByName(
    const String &name,
    AppManifest &manifest
)
{
    if (name == "TFT")
    {
        manifest.permissions |= APP_PERM_TFT;
    }
    else if (name == "RTC_READ")
    {
        manifest.permissions |= APP_PERM_RTC_READ;
    }
    else if (name == "RTC_WRITE")
    {
        manifest.permissions |= APP_PERM_RTC_WRITE;
    }
    else if (name == "AUDIO")
    {
        manifest.permissions |= APP_PERM_AUDIO;
    }
    else if (name == "SD_READ")
    {
        manifest.permissions |= APP_PERM_SD_READ;
    }
    else if (name == "SD_WRITE")
    {
        manifest.permissions |= APP_PERM_SD_WRITE;
    }
    else if (name == "WIFI")
    {
        manifest.permissions |= APP_PERM_WIFI;
    }
    else if (name == "BLUETOOTH")
    {
        manifest.permissions |= APP_PERM_BLUETOOTH;
    }
    else if (name == "IR")
    {
        manifest.permissions |= APP_PERM_IR;
    }
    else if (name == "RFID")
    {
        manifest.permissions |= APP_PERM_RFID;
    }
    else if (name == "NRF24")
    {
        manifest.permissions |= APP_PERM_NRF24;
    }
    else if (name == "LORA")
    {
        manifest.permissions |= APP_PERM_LORA;
    }
    else if (name == "GPIO")
    {
        manifest.permissions |= APP_PERM_GPIO;
    }
    else
    {
        return false;
    }

    return true;
}


String KLSParser::trim(
    const String &value
)
{
    String result = value;

    result.trim();

    return result;
}


String KLSParser::uppercase(
    String value
)
{
    value.toUpperCase();

    return value;
}


bool KLSParser::isKLSPath(
    const String &path
)
{
    if (path.length() < 4)
        return false;

    String lower = path;

    lower.toLowerCase();

    return lower.endsWith(".kls");
}