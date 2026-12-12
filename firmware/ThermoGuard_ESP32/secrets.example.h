#pragma once
// Salin sebagai secrets.h; isi hanya di komputer lokal.
const char* WIFI_SSID = "YOUR_WIFI_SSID";
const char* WIFI_PASSWORD = "YOUR_WIFI_PASSWORD";
const char* MQTT_SERVER = "192.168.1.10";
const uint16_t MQTT_PORT = 1883;
const char* VERCEL_INGEST_URL = "https://YOUR_PROJECT.vercel.app/api/ingest";
// ID ini dipakai sebagai source header sekaligus deviceId oleh firmware.
const char* INGEST_SOURCE_ID = "server-01";
const char* INGEST_TOKEN = "REPLACE_WITH_RANDOM_SECRET_AT_LEAST_32_CHARS";
