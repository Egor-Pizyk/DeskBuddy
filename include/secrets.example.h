// Скопируй в include/secrets.h и заполни. Сам secrets.h в git не попадает.
#pragma once

// Сеть 2,4 ГГц. Пустое имя: робот работает без Wi-Fi.
#define WIFI_SSID ""
#define WIFI_PASSWORD ""

// Пароль для прошивки по воздуху. Пустой: OTA выключена.
#define OTA_PASSWORD ""

// Секрет для POST /api/status, его шлют хуки Claude Code. Пустой: приём выключен.
// Создать: openssl rand -hex 16
#define STATUS_SECRET ""
