#pragma once

#include <stdint.h>

enum AppPermission : uint32_t
{
    APP_PERM_NONE       = 0,

    APP_PERM_TFT        = 1UL << 0,

    APP_PERM_RTC_READ   = 1UL << 1,
    APP_PERM_RTC_WRITE  = 1UL << 2,

    APP_PERM_AUDIO      = 1UL << 3,

    APP_PERM_SD_READ    = 1UL << 4,
    APP_PERM_SD_WRITE   = 1UL << 5,

    APP_PERM_WIFI       = 1UL << 6,
    APP_PERM_BLUETOOTH  = 1UL << 7,

    APP_PERM_IR         = 1UL << 8,
    APP_PERM_RFID       = 1UL << 9,
    APP_PERM_NRF24      = 1UL << 10,
    APP_PERM_LORA       = 1UL << 11,

    APP_PERM_GPIO       = 1UL << 12
};

inline bool hasPermission(
    uint32_t permissions,
    AppPermission permission
)
{
    return (permissions & permission) != 0;
}