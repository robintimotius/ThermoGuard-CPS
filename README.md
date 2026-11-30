# ThermoGuard-CPS

**Sistem Monitoring dan Proteksi Ruang Server Berbasis Cyber-Physical System (CPS) Menggunakan ESP32 dan MQTT**

Proyek mata kuliah **Sistem Siber Fisis — Kelompok 2**. ThermoGuard memantau suhu, kelembapan, dan estimasi parameter gas dari sensor MQ-2, kemudian mengendalikan aktuator secara **lokal** pada ESP32. Telemetri dipublikasikan melalui **MQTT** dan dapat dipantau melalui dashboard web.

**Demo dashboard:** https://thermoguard-cps-kel2.vercel.app/

> **Status kelengkapan repository:** Firmware ESP32 serta panduan operasi berasal dari berkas proyek yang sudah tersedia. **Source code frontend dashboard yang dipasang di Vercel belum disertakan**; folder `frontend/` saat ini adalah petunjuk penempatan, **bukan kode website yang sudah bisa dibangun**. Foto rangkaian, identitas anggota, hasil eksperimen, dan bukti pengujian juga perlu dilengkapi oleh tim.

## 1. Tujuan

- Memantau kondisi lingkungan ruang server secara real-time.
- Menjalankan respons peringatan dan pengendalian ventilasi pada ESP32, termasuk saat koneksi MQTT terputus.
- Mengirim telemetri sensor dan aktuator ke dashboard.
- Menyimpan sementara maksimal **30 sampel telemetri di RAM** saat tidak dapat mengirim ke broker, lalu mengirim ulang setelah tersambung kembali. Buffer RAM bukan penyimpanan permanen.

## 2. Komponen dan teknologi

| Kategori | Teknologi / perangkat |
| --- | --- |
| Mikrokontroler | ESP32 |
| Sensor suhu/kelembapan | DHT22 |
| Sensor gas | MQ-2 (estimasi asap, LPG, dan CO menggunakan kurva dalam firmware) |
| Masukan setpoint | Potensiometer pada GPIO 35 |
| Aktuator | Servo ventilasi, buzzer, LED hijau/kuning/merah |
| Komunikasi | Wi-Fi, MQTT (PubSubClient) |
| Broker lokal | Eclipse Mosquitto |
| Akses dashboard | Web dashboard dideploy ke Vercel; konfigurasi yang disediakan menggunakan Cloudflare Tunnel untuk WebSocket |
| Firmware | Arduino IDE / Arduino framework untuk ESP32 |

**Catatan:** Estimasi konsentrasi gas dari satu MQ-2 adalah pendekatan eksperimental; tidak setara dengan alat ukur gas tersertifikasi. ThermoGuard adalah purwarupa pendidikan, bukan perangkat keselamatan kebakaran yang tersertifikasi.

## 3. Arsitektur singkat

```mermaid
flowchart LR
    S1[Sensor DHT22] --> E[ESP32: sensor + logika proteksi]
    S2[Sensor MQ-2] --> E
    P[Potensiometer] --> E
    E --> A[LED, buzzer, servo]
    E <-->|Wi-Fi / MQTT| M[Mosquitto di laptop]
    M <-->|WebSocket melalui tunnel saat dipakai| W[Dashboard web di Vercel]
```

Kontrol aktuator dilakukan **di perangkat**, sehingga tidak bergantung pada browser untuk menilai kondisi. Rincian ada di [docs/ARSITEKTUR.md](docs/ARSITEKTUR.md).

## 4. Cara kerja kondisi proteksi

| Kondisi | Pemicu utama firmware | Servo | LED | Buzzer |
| --- | --- | --- | --- | --- |
| **NORMAL** | Kondisi tidak memenuhi Warning / Critical | 0° | Hijau | Mati |
| **WARNING** | Suhu melebihi setpoint; estimasi asap melewati ambang Warning; atau pembacaan DHT22 tidak valid | 45° | Kuning | Bunyi berkedip |
| **CRITICAL** | Suhu minimal setpoint + 7 °C; atau estimasi asap melewati ambang Critical | 90° | Merah | Menyala |

Setpoint awal adalah **35 °C**, dapat diatur melalui potensiometer dalam rentang **30–50 °C**. Ambang asap awal untuk Warning adalah **5000 ppm (estimasi)**; Critical menggunakan sedikitnya **25000 ppm (estimasi)**. Firmware juga memakai konfirmasi perubahan status dan hysteresis untuk mengurangi perpindahan status yang terlalu cepat. Lihat [docs/ARSITEKTUR.md](docs/ARSITEKTUR.md) untuk kondisi detail.

## 5. Susunan folder

```text
ThermoGuard-CPS-GitHub/
├── README.md
├── .gitignore
├── firmware/
│   └── ThermoGuard_ESP32/
│       ├── ThermoGuard_ESP32.ino
│       └── secrets.example.h
├── frontend/
│   └── README.md              # Source website belum diterima
├── config/
│   └── mosquitto.demo.conf
├── examples/
│   ├── sample-telemetry.json
│   └── sample-config.json
├── docs/
│   ├── ARSITEKTUR.md
│   ├── GITHUB.md
│   ├── HARDWARE.md
│   ├── SETUP.md
│   ├── MQTT_API.md
│   ├── PENGUJIAN.md
│   ├── KEAMANAN.md
│   └── PANDUAN_ASLI_DISANITASI.txt
├── assets/
│   └── README.md
└── CONTRIBUTING.md
```

## 6. Instalasi singkat

1. Instal **Arduino IDE**, dukungan board **ESP32 by Espressif Systems**, dan library **PubSubClient**, **DHT sensor library**, **Adafruit Unified Sensor** (dependensi yang umum untuk DHT), serta **ESP32Servo**.
2. Salin `firmware/ThermoGuard_ESP32/secrets.example.h` menjadi `secrets.h` **di folder yang sama**; isi nama Wi-Fi, kata sandi, dan IPv4 lokal laptop yang menjalankan Mosquitto. **Jangan commit** `secrets.h`.
3. Buka `firmware/ThermoGuard_ESP32/ThermoGuard_ESP32.ino`, pilih board dan port ESP32, lalu upload.
4. Jalankan Mosquitto pada laptop di jaringan yang sama dengan ESP32; gunakan contoh konfigurasi lokal pada folder `config/` **hanya untuk pengujian terisolasi**.
5. Cek data melalui `mosquitto_sub` pada topik `thermoguard/#`. Untuk dashboard web Vercel, ikuti konfigurasi WebSocket/Tunnel yang didokumentasikan pada [docs/SETUP.md](docs/SETUP.md).
6. Lakukan pemanasan sensor MQ-2 di udara bersih sesuai prosedur pengujian sebelum memulai demonstrasi.

Panduan lengkap Windows: **[docs/SETUP.md](docs/SETUP.md)**. Untuk mengunggah proyek ini, baca **[docs/GITHUB.md](docs/GITHUB.md)**.

## 7. MQTT

| Topik | Arah | Peran |
| --- | --- | --- |
| `thermoguard/telemetry` | ESP32 → broker | Data sensor, mode, nilai setpoint, aktuator, metadata buffer |
| `thermoguard/config` | broker → ESP32 | Konfigurasi mode dan ambang melalui JSON |
| `thermoguard/sync` | broker → ESP32 | Meminta pengiriman ulang buffer saat tersambung |

Lihat [docs/MQTT_API.md](docs/MQTT_API.md) dan contoh JSON di folder `examples/`.

## 8. Bukti implementasi dan pengujian

Tim perlu menambahkan foto sistem fisik, skema wiring yang telah diverifikasi, screenshot dashboard, serta hasil nyata pengujian **NORMAL/WARNING/CRITICAL**, **putus Wi-Fi**, dan **koneksi kembali/replay buffer**. **Tidak ada hasil uji yang diklaim lulus tanpa rekaman/observasi dari tim.** Format tabel pengujian disediakan di [docs/PENGUJIAN.md](docs/PENGUJIAN.md).

## 9. Tim pengembang

**Kelompok 2 — Mata Kuliah Sistem Siber Fisis**

1. Dafinda Syakilla		    (24/544479/PA/23129)
2. Muhammad Irfan P.P.		(24/536019/PA/22744)
3. Muhammad Yazid Zidane	(24/543728/PA/23104)
4. Robin Timotius E.G		(24/534459/PA/22666)


## 10. Keamanan

Konfigurasi jaringan, kata sandi Wi-Fi, dan informasi sensitif dipisahkan dari source code untuk menjaga keamanan sistem.
Komunikasi data menggunakan protokol MQTT melalui broker Mosquitto. Konfigurasi koneksi anonim hanya digunakan untuk keperluan demonstrasi dan pengujian pada jaringan tepercaya. Untuk pengembangan lebih lanjut, keamanan sistem dapat ditingkatkan melalui autentikasi, pembatasan akses, dan enkripsi TLS.

ThermoGuard-CPS dikembangkan sebagai proyek akademik dan purwarupa sistem monitoring serta proteksi ruang server. Informasi selengkapnya dapat dilihat pada [docs/KEAMANAN.md](docs/KEAMANAN.md).
