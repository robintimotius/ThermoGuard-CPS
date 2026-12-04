# ThermoGuard-CPS

**Sistem Monitoring dan Proteksi Ruang Server Berbasis Cyber-Physical System (CPS) Menggunakan ESP32 dan MQTT**

Proyek mata kuliah **Sistem Siber Fisis — Kelompok 2**. ThermoGuard memantau suhu, kelembapan, dan estimasi parameter gas dari sensor MQ-2, kemudian mengendalikan aktuator secara **lokal** pada ESP32. Telemetri dipublikasikan melalui **MQTT** dan dapat dipantau melalui dashboard web.

**Demo dashboard:** https://thermoguard-cps-kel2.vercel.app/

> **Status Proyek:** ThermoGuard-CPS telah direalisasikan dalam bentuk purwarupa fisik yang terintegrasi dengan dashboard monitoring berbasis web. Repository ini mencakup firmware ESP32, source code frontend dan backend, konfigurasi MQTT, dokumentasi arsitektur, panduan pengoperasian, serta dokumentasi implementasi dan pengujian.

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

## 5. Susunan Folder

```text
ThermoGuard-CPS/
├── README.md
├── CONTRIBUTING.md
├── firmware/
│   └── ThermoGuard_ESP32/
│       ├── ThermoGuard_ESP32.ino
│       └── secrets.example.h
├── frontend/
│   ├── api/
│   ├── assets/
│   ├── examples/
│   ├── server/
│   ├── tests/
│   ├── index.html
│   ├── history.html
│   ├── settings.html
│   ├── package.json
│   ├── package-lock.json
│   ├── vercel.json
│   └── README.md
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
└── assets/
    ├── prototype-rangkaian.webp
    ├── prototype-tampak-depan.webp
    ├── dashboard-normal.png
    └── README.md
```

Dokumentasi pengembangan dashboard tersedia pada [frontend/README.md](frontend/README.md).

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

## 8. Bukti Implementasi dan Pengujian

Purwarupa ThermoGuard-CPS telah direalisasikan dalam bentuk perangkat fisik yang terintegrasi dengan dashboard monitoring berbasis web melalui komunikasi MQTT.

### 8.1 Implementasi Perangkat Keras

Perangkat keras ThermoGuard-CPS terdiri dari ESP32, sensor DHT22, sensor MQ-2, potensiometer, LED indikator, buzzer, dan motor servo yang dirangkai dalam sebuah enclosure.

<p align="center">
  <img src="assets/prototype-rangkaian.webp" width="300">
  <img src="assets/prototype-tampak-depan.webp" width="450">
</p>

<p align="center">
  <i>Gambar 1. Rangkaian internal dan tampak depan purwarupa ThermoGuard-CPS.</i>
</p>

ESP32 berfungsi sebagai pengendali utama untuk membaca data sensor, menentukan kondisi proteksi, serta mengendalikan aktuator secara lokal.

### 8.2 Implementasi Dashboard Monitoring

Dashboard ThermoGuard-CPS menampilkan data suhu, kelembapan, estimasi konsentrasi gas, setpoint suhu, status proteksi, serta informasi koneksi MQTT secara real-time.

<p align="center">
  <img src="assets/dashboard-normal.png" width="900">
</p>

<p align="center">
  <i>Gambar 2. Tampilan dashboard ThermoGuard-CPS pada kondisi NORMAL.</i>
</p>

Dashboard dapat diakses melalui:

**https://thermoguard-cps-kel2.vercel.app/**

### 8.3 Hasil Pengamatan Sistem

Pengamatan dilakukan pada 4 Desember 2026 terhadap purwarupa ThermoGuard-CPS dalam kondisi beroperasi.

| Parameter | Hasil Pengamatan |
| --- | --- |
| Suhu ruang | 26,9 °C |
| Kelembapan | 59,8% |
| Setpoint suhu | 30,2 °C |
| Estimasi asap | 18 ppm |
| Estimasi LPG | 4 ppm |
| Estimasi karbon monoksida | 32 ppm |
| Ambang batas asap Warning | 5000 ppm |
| LED indikator | Hijau |
| Target posisi servo | 0° |
| Target buzzer | Nonaktif |
| Koneksi MQTT | Online |
| Offline buffer | 0 sampel |
| Status sistem | **NORMAL** |

### 8.4 Analisis Hasil Pengamatan

Berdasarkan hasil pengamatan, suhu ruang sebesar 26,9 °C berada di bawah setpoint sebesar 30,2 °C. Estimasi konsentrasi asap sebesar 18 ppm juga berada di bawah ambang batas Warning sebesar 5000 ppm.

Sistem menampilkan status NORMAL yang konsisten dengan indikator LED hijau pada perangkat fisik. Dashboard menunjukkan koneksi MQTT aktif serta menampilkan data telemetri sistem.

Hasil pengamatan tersebut mendukung dokumentasi integrasi antara perangkat fisik, komunikasi MQTT, dan dashboard monitoring sebagai implementasi Cyber-Physical System (CPS).

Dokumentasi pengujian WARNING, CRITICAL, serta respons ketika koneksi terputus perlu dilengkapi secara terpisah.

Rincian pengujian dapat dilihat pada [docs/PENGUJIAN.md](docs/PENGUJIAN.md).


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
