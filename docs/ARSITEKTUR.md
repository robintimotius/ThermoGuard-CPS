# Arsitektur Sistem ThermoGuard-CPS

## Skema fungsional

```mermaid
flowchart TB
  subgraph FISIK[Physical layer]
    T[DHT22: suhu dan kelembapan]
    G[MQ-2: resistansi sensitif gas]
    P[Potensiometer: setpoint]
    L[LED hijau, kuning, merah]
    B[Buzzer]
    V[Servo ventilasi]
  end
  subgraph EDGE[Cyber-physical controller]
    E[ESP32: filtering + state machine]
    R[RAM ring buffer, maks. 30 sampel]
  end
  subgraph NETWORK[Cyber / monitoring]
    M[Broker Mosquitto: MQTT]
    W[Dashboard web Vercel]
  end
  T --> E
  G --> E
  P --> E
  E --> L
  E --> B
  E --> V
  E --> R
  E <-->|Wi-Fi, TCP port 1883| M
  M <-->|WebSocket; WSS via Cloudflare Tunnel saat dipakai| W
```

**Pemisahan fungsi:** Respons proteksi LED, buzzer, dan servo berasal dari *state machine* ESP32. Dashboard digunakan untuk menampilkan data dan mengirim parameter konfigurasi. Ketika MQTT terputus, kontrol lokal tetap berlangsung; telemetri ditampung sementara dalam RAM sampai kapasitasnya penuh. Pemutusan daya menghilangkan isi buffer RAM.

## Kondisi dan ambang pada firmware

- Setpoint awal 35,0 °C, atau dinamis dari potensiometer (30–50 °C).
- **NORMAL:** tidak memenuhi kondisi WARNING atau CRITICAL.
- **WARNING:** sensor DHT22 tidak valid, suhu **lebih besar dari** setpoint, atau estimasi asap >= ambang Warning (`activeSmokeThreshold`, awal 5000).
- **CRITICAL:** suhu valid **>= setpoint + 7 °C**, atau estimasi asap >= ambang Critical. Batas awal Critical adalah **maksimum dari 25000 dan 4 × ambang Warning**.
- Ada waktu konfirmasi perubahan keadaan sebesar 250 ms dan hysteresis pelepasan asap sebesar 85% dari ambang terkait berdasarkan keadaan saat ini.
- Respons output: NORMAL (servo 0°, hijau, buzzer mati); WARNING (servo 45°, kuning, buzzer berkedip); CRITICAL (servo 90°, merah, buzzer aktif).

**Keterbatasan ilmiah:** MQ-2 yang sama digunakan untuk mengestimasi asap, LPG, dan CO dengan kurva yang ditetapkan dalam firmware. Nilai PPM merupakan estimasi berbasis model, **bukan pembacaan independen tiga sensor**. Untuk klaim akurasi dibutuhkan kalibrasi dan validasi terpisah.

## Urutan aliran data

1. ESP32 membaca DHT22, MQ-2, dan potensiometer.
2. Sinyal MQ-2 dan potensiometer melewati filtering; MQ-2 menggunakan baseline saat boot.
3. ESP32 menghitung keadaan dan menggerakkan aktuator.
4. ESP32 membuat JSON telemetri; interval default 2500 ms atau ketika keadaan berubah.
5. Jika koneksi MQTT tersedia, JSON dikirim ke `thermoguard/telemetry`.
6. Jika koneksi terputus, hingga 30 sampel disimpan di RAM; setelah tersambung, buffer dapat dikirim ulang dengan flag `replay: true`.
7. Dashboard membaca telemetri via broker dan menampilkan monitoring; detail pemrosesan web/backend perlu didokumentasikan setelah source frontend tersedia.

**Fitur dashboard publik yang terlihat** antara lain monitoring temperatur, kelembapan, setpoint, estimasi gas, aktuator, grafik/riwayat, simulasi, dan kontrol logging. Implementasi internal logging/Telegram tidak dapat diaudit dari file ESP32 yang tersedia saja.
