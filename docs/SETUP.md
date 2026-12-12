# Instalasi, konfigurasi dan penggunaan

## Persiapan perangkat
- Instal Arduino IDE, board package ESP32 by Espressif, PubSubClient, DHT sensor library, Adafruit Unified Sensor, ESP32Servo. Versi library pada perangkat uji belum dicatat; gunakan versi kompatibel dan dokumentasikan versi setelah build berhasil. Untuk USB CP210x instal driver bila COM tidak muncul.
- Rakit menurut [HARDWARE](HARDWARE.md). Gunakan pembagi tegangan MQ-2, common ground, adaptor 5 V 2 A serta kapasitor 470 µF. Periksa tegangan sebelum menyambungkan GPIO.
- Salin `firmware/ThermoGuard_ESP32/secrets.example.h` menjadi `secrets.h`. Atur SSID/password, IPv4 Wi-Fi laptop broker (lihat `ipconfig`), port 1883, URL `/api/ingest`, source ID dan token. ID source juga dipakai sebagai deviceId oleh firmware.

## Broker dan firmware
Dari root repository:
```bash
mosquitto -c config/mosquitto.demo.conf -v
mosquitto_sub -h localhost -p 1883 -t 'thermoguard/#' -v
```
Pada Windows gunakan executable di `C:\Program Files\mosquitto\` bila belum masuk PATH. Pastikan tidak ada konflik port; izinkan koneksi LAN sesuai firewall. Konfigurasi demo anonim hanya untuk jaringan terisolasi.

Buka sketch `ThermoGuard_ESP32.ino` di Arduino IDE, pilih ESP32 Dev Module/board yang sesuai dan port COM, compile/upload, buka Serial Monitor 115200. Pastikan MQ-2 sudah stabil di udara bersih sebelum reset yang memicu kalibrasi baseline. Validasi NTP/HTTP time sync, MQTT, dan log `[INGEST] HTTP 200/201`. Jangan gunakan sensor belum terkalibrasi untuk keputusan keselamatan nyata.

## Frontend dan backend
```bash
cd frontend
npm ci
npm test
```
Node.js 24.x sesuai `package.json`. Untuk antarmuka statis lokal (fitur API tidak berjalan): `python -m http.server 8080` dari `frontend`, buka `http://localhost:8080`. Untuk backend, deploy project dengan root directory `frontend` di Vercel (atau jalankan lingkungan Vercel development yang dikonfigurasi). `frontend/.env.example` merupakan template, tidak boleh berisi secret nyata.

Atur environment server: `UPSTASH_REDIS_REST_URL`, `UPSTASH_REDIS_REST_TOKEN` (atau alias KV), `LOG_CURSOR_SECRET`, `LOG_CONTROL_KEY` masing-masing secret independen, `INGEST_SOURCES`, `LOG_RETENTION_DAYS`, `INGEST_RATE_LIMIT_PER_MINUTE`. Untuk fitur settings yang membutuhkan Redis TCP, atur `REDIS_URL` sesuai konfigurasi deployment. Contoh source mapping yang cocok dengan firmware:
```json
{"server-01":{"token":"REPLACE_WITH_RANDOM_SECRET_AT_LEAST_32_CHARS","devices":["server-01"],"source":"device"}}
```
Ganti token contoh dengan nilai acak sungguhan dan sama persis pada `INGEST_TOKEN`. Tidak boleh menaruh env pada JavaScript publik. Contoh payload HTTPS: [sample-ingest.json](../examples/sample-ingest.json); sesuaikan `ts` dengan epoch saat uji (retensi 7 hari secara default).

## Dashboard, MQTT dan Telegram
Buka dashboard, pilih `/settings`: broker host LAN dengan WS port 9001 untuk halaman HTTP lokal; untuk HTTPS Vercel gunakan WSS port 443 via tunnel yang diamankan dengan autentikasi dan ACL. Topik dasar `thermoguard`, path `/mqtt` sesuai konfigurasi, setpoint potensiometer atau manual. Jangan expose broker anonim. Pastikan mode perangkat, bukan simulasi. `/history` untuk data Redis; aktifkan logging dengan operator key jika diperlukan.

Pada frontend snapshot GitHub, Telegram memerlukan dashboard aktif serta pengaturan Bot Token dan Chat ID lokal; tombol tes menguji pengiriman manual. Backend Telegram yang dijelaskan laporan belum tersedia dalam snapshot. Jangan memakai token nyata pada demo publik. Untuk deployment final, sinkronkan source serverless yang benar dan simpan token di server.

## Troubleshooting
| Gejala | Pemeriksaan |
|---|---|
| Port COM tidak tampil | Driver CP210x, kabel data, Device Manager |
| Wi-Fi/MQTT gagal | SSID/password, IP LAN, port, firewall, broker |
| Dashboard offline | WS/WSS, path, autentikasi, tunnel; nonaktifkan mode simulasi saat verifikasi |
| HTTP 401/403 | Source ID, bearer token dan device ID harus sesuai mapping server |
| HTTP 400/410 | Validasi schema, waktu epoch, retensi dan range sensor |
| HTTP 503 | Environment Redis/logging dan koneksi database |
| Reset servo/buzzer | Catu eksternal dan common ground; periksa wiring |
| Data offline tidak pulih | Periksa waktu valid, kapasitas buffer, replay, dan HTTP ingest; kegagalan HTTPS tidak dijamin retry |
