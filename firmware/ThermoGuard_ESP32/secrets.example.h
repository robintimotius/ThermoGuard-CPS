#pragma once
// CONTOH SAJA — duplikasi menjadi secrets.h, lalu isi nilai asli di komputer sendiri.
// Jangan unggah secrets.h ke GitHub.
const char* WIFI_SSID = "NAMA_WIFI_ANDA";
const char* WIFI_PASSWORD = "PASSWORD_WIFI_ANDA";
// Gunakan IPv4 LAN laptop pada jaringan Wi-Fi yang sama dengan ESP32.
// Jangan gunakan IP virtual WSL/Hyper-V atau alamat localhost untuk ESP32.
const char* MQTT_SERVER = "192.168.1.10";
const uint16_t MQTT_PORT = 1883;
