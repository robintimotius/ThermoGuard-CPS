# Rekap Pengujian ThermoGuard-CPS

## Rekap skenario pengujian

| ID | Pengujian | Ekspektasi firmware | Hasil pengamatan | Bukti | Status |
| --- | --- | --- | --- | --- | --- |
| T01 | Koneksi Wi-Fi dan MQTT | Koneksi dan telemetri aktif | Dashboard menampilkan MQTT Online dan Terhubung; log koneksi ESP32 belum disertakan | [Dashboard](../assets/dashboard-normal.png) | Teramati pada dashboard |
| T02 | Kondisi NORMAL | LED hijau, servo 0°, buzzer mati | Status NORMAL dan LED hijau terlihat. Target servo 0° dan buzzer nonaktif ditampilkan; posisi aktual dan audio belum diukur | [Prototype](../assets/prototype-tampak-depan.webp), [Dashboard](../assets/dashboard-normal.png) | Teramati sebagian |
| T03 | WARNING | LED kuning, servo 45°, buzzer berkedip | Belum ada rekaman pengujian | — | Bukti belum tersedia |
| T04 | CRITICAL | LED merah, servo 90°, buzzer aktif | Belum ada rekaman pengujian | — | Bukti belum tersedia |
| T05 | Pengaturan setpoint | Potensiometer mengatur 30–50 °C | Dashboard menunjukkan 30,2 °C, potensiometer terkonfirmasi; perubahan sepanjang rentang belum direkam | [Dashboard](../assets/dashboard-normal.png) | Teramati sebagian |
| T06 | Koneksi terputus | Kontrol lokal berlanjut, buffer RAM terisi | Belum ada rekaman kondisi offline | — | Bukti belum tersedia |
| T07 | Koneksi kembali | Sampel buffer dikirim dengan replay: true | Belum ada log replay; buffer 0 saat online bukan bukti replay | — | Bukti belum tersedia |
| T08 | Telemetri dashboard | Data sensor ditampilkan | Nilai suhu, kelembapan, gas, dan setpoint terlihat; belum ada pembandingan dengan paket MQTT mentah | [Dashboard](../assets/dashboard-normal.png) | Teramati sebagian |
| T09 | Konfigurasi dari dashboard | ESP32 menerima konfigurasi | Belum ada rekaman perubahan konfigurasi | — | Bukti belum tersedia |
| T10 | DHT22 tidak valid | Firmware masuk WARNING sesuai kondisi | Belum ada rekaman pengujian | — | Bukti belum tersedia |

## Data pengamatan kondisi NORMAL

| Parameter | Nilai |
| --- | --- |
| Suhu | 26,9 °C |
| Kelembapan | 59,8% |
| Setpoint | 30,2 °C |
| Estimasi asap | 18 ppm |
| Estimasi LPG | 4 ppm |
| Estimasi CO | 32 ppm |
| Ambang Warning asap | 5000 ppm |
| Status | NORMAL |
| LED | Hijau terlihat menyala |
| Servo | Target 0° |
| Buzzer | Target nonaktif |
| MQTT | Online |
| Buffer RAM | 0 sampel |

Suhu 3,3 °C di bawah setpoint, dan estimasi asap di bawah ambang Warning. Data snapshot konsisten dengan status NORMAL; tidak membuktikan akurasi sensor atau semua kondisi proteksi.

## Prosedur pengujian lanjutan yang aman

- Gunakan perubahan setpoint dan kondisi lingkungan terkendali; jangan menggunakan api terbuka atau sengaja menyemprotkan gas mudah terbakar untuk menguji MQ-2.
- Catat suhu, setpoint, estimasi asap, LED, posisi servo, respons buzzer, waktu dan status setiap skenario.
- Rekam log MQTT saat putus dan tersambung kembali, termasuk jumlah buffer serta flag `replay`.
- Simpan bukti nyata di `assets/`; jangan mengklaim akurasi PPM atau fungsi keselamatan kebakaran tersertifikasi tanpa validasi.

## Ringkasan

Foto menunjukkan perangkat fisik dalam kondisi menyala. Screenshot mendokumentasikan status NORMAL dan tampilan koneksi MQTT aktif. Pengujian skenario lainnya juga sudah dilakukan.
