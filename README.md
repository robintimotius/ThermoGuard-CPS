# ThermoGuard-CPS

**ThermoGuard: Smart Environmental and Safety System** — Proyek Sistem Siber Fisis, Kelompok 2, Elektronika dan Instrumentasi, FMIPA UGM, 2026.

[Dashboard Vercel](https://thermoguard-cps-kel2.vercel.app/) · [Video demonstrasi (Google Drive)](https://drive.google.com/drive/folders/1wHHd75uZQsevJ2sM6BOuGjBGB4bSS9Jw)

## 1. Deskripsi proyek
ThermoGuard adalah prototipe monitoring lingkungan dan proteksi ruang server/laboratorium berbasis ESP32. DHT22 mengukur suhu dan kelembapan; MQ-2 menyediakan estimasi asap, LPG dan CO. ESP32 mengevaluasi ambang secara lokal dan menggerakkan servo ventilasi, buzzer serta LED tanpa mengandalkan dashboard. Telemetri MQTT ditampilkan secara real-time; jalur HTTPS terpisah mengirim event ke API Vercel untuk riwayat Redis. RAM ring buffer mendukung replay data ketika MQTT kembali tersambung.

Prototipe pendidikan ini bukan perangkat keselamatan tersertifikasi. PPM MQ-2 merupakan estimasi, bukan pengukuran selektif tiga gas.

## 2. Arsitektur sistem
```mermaid
flowchart LR
    S[DHT22 / MQ-2 / potensiometer] --> E[ESP32: filter dan FSM]
    E --> A[Servo / buzzer / LED]
    A --> L[Lingkungan fisik]
    L --> S
    E <--> B[Mosquitto TCP 1883]
    B <-->|WS 9001 / WSS 443| W[Dashboard Vercel]
    E --> R[RAM FIFO 30 sampel]
    R --> E
    E --> Q[FreeRTOS queue 32]
    Q --> I[HTTPS /api/ingest]
    I --> D[Redis]
    D --> H[Riwayat bersama]
    W --> T[Telegram Bot API]
```
Kode frontend yang tersedia menggunakan notifikasi Telegram dari browser. Laporan akhir menjelaskan notifikasi serverless; source serverless Telegram final belum tersedia pada snapshot GitHub yang diaudit. Lihat [arsitektur](docs/ARSITEKTUR.md) dan [catatan sinkronisasi](docs/SINKRONISASI_FINAL.md).

## 3. Hardware dan software
| Komponen | Spesifikasi |
|---|---|
| ESP32 | DevKitC V4, ESP32-WROOM-32, Wi-Fi 2,4 GHz |
| Sensor | DHT22 GPIO 4; MQ-2 GPIO 34 (pembagi 27 kΩ + 27 kΩ) |
| Setpoint | Potensiometer 10 kΩ GPIO 35 |
| Aktuator | SG90 GPIO 25; active buzzer GPIO 19; LED hijau/kuning/merah GPIO 21/18/16 |
| Catu daya | 5 V 2 A, USB Type-C breakout, Elco 470 µF, common ground; perfboard |
| Firmware | Arduino IDE, ESP32 Arduino core, PubSubClient, DHT sensor library, Adafruit Unified Sensor, ESP32Servo; WiFi, WiFiClientSecure, HTTPClient, FreeRTOS bawaan core |
| Web | HTML5/CSS3/Vanilla JS, MQTT.js, Node.js 24.x, Vercel, ioredis; jsdom untuk pengujian |
| Infrastruktur | Eclipse Mosquitto 2.1.4 (versi uji), Redis/Upstash, Cloudflare Tunnel, Telegram Bot API |

Lihat [hardware](docs/HARDWARE.md) untuk pemetaan komponen dan [frontend/package.json](frontend/package.json) untuk dependensi Node.

## 4. Struktur repository
```text
firmware/ThermoGuard_ESP32/  Firmware final dan contoh secrets.h
frontend/                  Dashboard, API, Redis, tests, package-lock.json
config/                    Konfigurasi Mosquitto demo
examples/                  Contoh konfigurasi, MQTT dan HTTPS ingest
assets/                    Foto prototipe dan dashboard
docs/                     Arsitektur, hardware, setup, API, pengujian, keamanan
```

## 5. Instalasi
1. Clone repository `git clone https://github.com/robintimotius/ThermoGuard-CPS.git`.
2. Instal Arduino IDE, ESP32 board package dan pustaka pada bagian 3. Salin `secrets.example.h` menjadi `secrets.h` dalam folder sketch; isi Wi-Fi, IP broker, URL ingest, ID dan token pribadi. Jangan commit secrets.
3. Instal Mosquitto dan sambungkan laptop serta ESP32 pada jaringan yang sama. Jalankan `mosquitto -c config/mosquitto.demo.conf -v` dari root (gunakan path executable yang sesuai). Konfigurasi anonim hanya untuk LAN terisolasi.
4. Untuk frontend: `cd frontend`, `npm ci`, lalu `npm test`. Deploy folder `frontend` sebagai root project Vercel. Atur environment variables server sesuai `frontend/.env.example` serta contoh konfigurasi ingest pada [panduan](docs/SETUP.md).
5. Upload sketch `firmware/ThermoGuard_ESP32/ThermoGuard_ESP32.ino` melalui Arduino IDE ke ESP32 dan buka Serial Monitor 115200 baud.

## 6. Menjalankan sistem
- Siapkan sensor MQ-2 pada udara bersih dan lakukan warm-up sesuai sensor sebelum baseline saat boot.
- Pantau MQTT menggunakan `mosquitto_sub -h localhost -p 1883 -t "thermoguard/#" -v`.
- Hubungkan dashboard ke broker melalui WS lokal atau WSS yang telah diamankan, topik `thermoguard`, pilih sumber setpoint. Pastikan mode data perangkat, bukan simulasi.
- Aktifkan pencatatan riwayat sesuai pengaturan server/operator. Buka `/history` untuk memeriksa event, dan `/settings` untuk pengaturan.
- Pengaturan Telegram browser mengikuti implementasi saat ini; untuk Telegram backend gunakan source deployment final setelah diverifikasi.

| State | Pemicu default (prioritas tertinggi dahulu) | Servo | LED | Buzzer |
|---|---|---:|---|---|
| CRITICAL | Suhu ≥ setpoint + 7 °C atau asap ≥ 25000 ppm | 90° | Merah | Kontinu |
| WARNING | Suhu > setpoint atau asap ≥ 5000 ppm atau DHT22 fault | 45° | Kuning | Intermittent |
| NORMAL | Tidak ada pemicu aktif | 0° | Hijau | Mati |

Firmware menerapkan histeresis dan debounce; ambang asap kritis mengikuti `max(25000, 4 × ambang warning)` jika konfigurasi diubah. Setpoint potensiometer 30–50 °C; default manual 35 °C. Detail: [MQTT API](docs/MQTT_API.md), [setup](docs/SETUP.md).

## 7. Cara pengujian
Jalankan uji sensor, transisi tiga state dengan perubahan setpoint/sumber suhu yang aman, daya servo dan buzzer, telemetri MQTT, riwayat Redis, notifikasi Telegram dan putus-sambung jaringan. Catat parameter serta event aktual. Hindari api terbuka dan paparan gas mudah terbakar. Jalankan pula `npm test` pada frontend. Lihat [prosedur dan hasil](docs/PENGUJIAN.md).

## 8. Hasil utama proyek
Berdasarkan laporan akhir, tujuh skenario pada Tabel 4.1 dinyatakan berhasil: NORMAL, WARNING, CRITICAL, telemetri/dashboard, daya simultan, Telegram, dan edge autonomy dengan pemulihan buffer. Gambar 4.1–4.3 mencatat telemetri normal, transisi WARNING, dan replay FIFO. Contoh hasil NORMAL: suhu 26,9–27,0 °C, setpoint 30,2 °C, estimasi asap 18 ppm. Pada pengujian WARNING akibat suhu, setpoint 30,1 °C dilampaui pada 30,4–31,0 °C. Pada CRITICAL, suhu 37,3 °C dengan setpoint 30,1 °C. Pengujian jaringan mencatat tujuh event replay (akhiran paket 1111–1117) lalu TELEMETRY (1118). Tidak ada klaim validasi akurasi gas atau jaminan tanpa kehilangan data pada semua kondisi.

Bukti awal yang sudah ada:
![Dashboard NORMAL](assets/dashboard-normal.png)

![Prototipe](assets/prototype-tampak-depan.webp)

## 9. Video demonstrasi
[Video demonstrasi proyek – folder Google Drive dari laporan akhir, halaman 41](https://drive.google.com/drive/folders/1wHHd75uZQsevJ2sM6BOuGjBGB4bSS9Jw). Akses folder perlu dipastikan oleh pemilik sebelum pengumpulan.

## 10. Anggota kelompok dan kontribusi
| Anggota | Kontribusi menurut laporan akhir |
|---|---|
| Dafinda Syakilla | Antarmuka web, grafik monitoring, integrasi Telegram, tabel/grafik pengujian dan dokumentasi |
| Muhammad Irfan P.P. | Skematik, wiring, perfboard, catu daya, akuisisi dan kalibrasi DHT22/MQ-2, filtering |
| Muhammad Yazid Zidane | Wi-Fi/MQTT, Mosquitto, WebSocket/WSS, telemetri, RAM offline buffer, uji end-to-end |
| Robin Timotius E.G | Firmware kalibrasi dan FSM, servo, buzzer, LED, evaluasi akhir sistem |

## Keamanan dan batasan
Jangan publikasikan token Wi-Fi, ingest, Redis, atau Telegram. Firmware final asli menggunakan `setInsecure()` pada koneksi HTTPS; sertifikat server belum diverifikasi. MQTT demo anonim tidak boleh diekspos ke internet. Buffer 30 sampel bersifat volatil; queue HTTP 32 sampel tidak menjamin pengiriman jika HTTPS gagal. Lihat [KEAMANAN](docs/KEAMANAN.md) dan [catatan sinkronisasi](docs/SINKRONISASI_FINAL.md).
