# Arsitektur ThermoGuard-CPS

```mermaid
flowchart TB
 subgraph F[Physical layer]
 T[DHT22 GPIO 4]
 G[MQ-2 GPIO 34]
 P[Potensiometer GPIO 35]
 A[Servo / buzzer / LED]
 end
 subgraph E[Edge layer]
 C[ESP32 Core 1: akuisisi, filter, FSM, MQTT]
 R[Ring buffer FIFO: 30 sampel]
 Q[FreeRTOS queue: 32 sampel]
 U[Core 0: HTTPS ingest]
 end
 subgraph B[Cyber layer]
 M[Mosquitto TCP 1883 / WS 9001]
 W[Web dashboard / WSS 443]
 I[Vercel API ingest]
 D[Redis]
 H[History]
 N[Telegram API dari browser - kode GitHub]
 end
 T --> C
 G --> C
 P --> C
 C --> A
 C <--> R
 C <--> M
 M <--> W
 C --> Q --> U --> I --> D --> H
 W --> N
```

## Akuisisi dan pengolahan
- DHT22: pembacaan 2000 ms, fault setelah 3 kegagalan berurutan atau data stale >6500 ms sesuai logika kode.
- MQ-2: 12-bit ADC, pembagi tegangan, kalibrasi 30 sampel dengan rata-rata 16 ADC; RL 1 kΩ; Ro=Rs/9,83, rentang valid 0,2–50 kΩ, fallback 4,50 kΩ. EMA alpha 0,25; kurva logaritmik; slew-rate smoke 3500 ppm/s naik, 2200 turun. Estimasi LPG/CO bukan pengukuran independen.
- Potensiometer: 40 ms, trimmed mean 32 pembacaan (buang 8 tertinggi dan 8 terendah), temporal median 7 frame, EMA alpha 0,25, deadband 0,12 °C.
- FSM dievaluasi dengan target interval 100 ms; suhu hysteresis 0,5 °C, smoke pelepasan 85% ambang, konfirmasi 250 ms, warning asap 1000 ms, pemulihan 2000 ms. Prioritas CRITICAL > WARNING > NORMAL; output 90°/45°/0° dan LED merah/kuning/hijau.
- Ambang smoke kritis `max(25000, 4 * activeSmokeThreshold)`; suhu kritis setpoint + 7 °C. Buzzer WARNING berdenyut 500 ms, CRITICAL kontinu.

## Jalur data
1. MQTT telemetry setiap 2500 ms secara default, dengan pengiriman tambahan saat perubahan state, konfigurasi atau potensiometer. Waktu epoch valid dibutuhkan.
2. MQTT config menerima perubahan setpoint, threshold, interval; sync meminta replay.
3. Sampel tertunda masuk RAM FIFO 30; ketika penuh data tertua ditimpa. Setelah MQTT pulih, replay MQTT dan antrean HTTPS menggunakan timestamp asli. Kehilangan daya menghapus buffer.
4. Core 0 mengirim event HTTPS melalui queue 32; saat queue penuh item tertua dibuang. HTTP yang gagal tidak otomatis diretry oleh task tersebut. Pengiriman ke Redis bukan jaminan delivery setiap sampel.
5. Server `/api/ingest` memvalidasi token/sumber/perangkat, payload dan timestamp sebelum pencatatan Redis; `/history` mengambil data dari backend. Logging bergantung pada konfigurasi server.
6. Pada snapshot repository, Telegram dikirim oleh `frontend/assets/js/app.js` dari browser ketika state live berubah ke CRITICAL. Laporan halaman 11, 24, 37 menggambarkan serverless Telegram; implementasi serverless final harus disinkronkan dari deployment.

Referensi: laporan akhir Bab 2–3, Gambar 2.1–2.2 dan firmware terlampir.
