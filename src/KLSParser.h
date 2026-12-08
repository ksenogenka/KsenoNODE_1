#pragma once

#include <Arduino.h>

#include "AppManifest.h"

class KLSParser
{
public:

    static bool parse(
        const String &path,
        AppManifest &manifest,
        String &error
    );

private:

    static bool parseHeaderLine(
        const String &line,
        AppManifest &manifest,
        String &error
    );

    static bool parseDevices(
        const String &value,
        AppManifest &manifest,
        String &error
    );

    static bool addPermissionByName(
        const String &name,
        AppManifest &manifest
    );

    static String trim(
        const String &value
    );

    static String uppercase(
        String value
    );

    static bool isKLSPath(
        const String &path
    );
};