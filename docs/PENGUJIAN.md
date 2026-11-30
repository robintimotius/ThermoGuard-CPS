# Rencana dan Rekap Pengujian ThermoGuard-CPS

**Status:** Tabel ini adalah **template pengujian**, bukan klaim hasil uji sukses. Isi berdasarkan observasi fisik, serial log, data MQTT, dan screenshot/video yang benar-benar diambil oleh kelompok.

| ID | Pengujian | Ekspektasi dari kode | Hasil nyata | Bukti | Status |
| --- | --- | --- | --- | --- | --- |
| T01 | ESP32 terhubung ke Wi-Fi dan broker MQTT | Ada log koneksi dan telemetri | Belum diisi | Belum ada | Belum diuji pada repository ini |
| T02 | Kondisi NORMAL | Hijau aktif, servo 0°, buzzer mati | Belum diisi | Belum ada | Belum diverifikasi |
| T03 | Kondisi WARNING | Kuning aktif, servo 45°, buzzer berkedip | Belum diisi | Belum ada | Belum diverifikasi |
| T04 | Kondisi CRITICAL | Merah aktif, servo 90°, buzzer aktif | Belum diisi | Belum ada | Belum diverifikasi |
| T05 | Pengaturan setpoint melalui potensiometer | Setpoint berubah halus pada 30–50 °C | Belum diisi | Belum ada | Belum diverifikasi |
| T06 | Wi-Fi/MQTT terputus | Aktuator tetap bekerja lokal; sampel masuk buffer RAM | Belum diisi | Belum ada | Belum diverifikasi |
| T07 | MQTT terhubung kembali | Buffered samples dikirim dengan `replay: true` | Belum diisi | Belum ada | Belum diverifikasi |
| T08 | Dashboard menerima telemetri langsung | Data aktual sesuai paket MQTT, bukan simulasi | Belum diisi | Belum ada | Belum diverifikasi |
| T09 | Update konfigurasi dari dashboard | ESP32 menerima perubahan `config` | Belum diisi | Belum ada | Belum diverifikasi |
| T10 | Sensor DHT22 tidak terbaca | Firmware masuk status WARNING | Belum diisi | Belum ada | Belum diverifikasi |

## Prosedur yang aman

- Gunakan perubahan setpoint dan kondisi lingkungan terkendali; **jangan menggunakan api terbuka atau sengaja menyemprotkan gas mudah terbakar** untuk menguji MQ-2.
- Catat nilai setpoint, suhu, nilai estimasi asap, status, posisi servo, waktu, dan hasil per skenario.
- Pastikan tidak mengklaim akurasi PPM atau keselamatan kebakaran tanpa alat pembanding dan protokol validasi yang sesuai.
- Tambahkan foto/screenshot bukti ke `assets/` dengan nama informatif, misalnya `assets/dashboard-normal.png` dan `assets/uji-warning.jpg` setelah tersedia.

## Ringkasan hasil

_Isi setelah pengujian lengkap: jumlah skenario berhasil, masalah yang ditemukan, perubahan yang dilakukan, dan hasil pengujian ulang._
