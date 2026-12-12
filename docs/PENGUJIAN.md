# Pengujian dan hasil final ThermoGuard-CPS

Sumber: Laporan Akhir Proyek Sistem Siber Fisis, Bab 4 (hlm. 17–21) dan Bab 8 (hlm. 30–41). Status berikut adalah hasil yang dilaporkan tim, bukan pengujian ulang yang dilakukan saat pembaruan repository.

| ID | Skenario | Hasil aktual menurut laporan | Status laporan |
|---|---|---|---|
| 1 | NORMAL | LED hijau, buzzer mati; servo 0° pada log | Berhasil |
| 2 | WARNING | LED kuning, buzzer putus-putus; servo 45° | Berhasil |
| 3 | CRITICAL | LED merah, buzzer kontinu; servo 90° | Berhasil |
| 4 | MQTT dan web | Data tampil real-time dan tersimpan di Redis | Berhasil |
| 5 | Daya simultan | Servo dan buzzer bekerja tanpa reset dengan adaptor 5 V 2 A dan 470 µF | Berhasil |
| 6 | Telegram | Pesan diterima setelah transisi CRITICAL | Berhasil |
| 7 | Edge autonomy dan buffer | Aktuator tetap bekerja saat offline; data tertunda tercatat BUFFER_SYNC | Berhasil |

## Data pengamatan dan bukti
| Referensi laporan | Temuan |
|---|---|
| Gambar 4.1, hlm. 19 | NORMAL 26,9–27,0 °C, setpoint 30,2 °C, asap 18 ppm, servo 0°, LED hijau, bufferCount 0 |
| Gambar 4.2, hlm. 20 | NORMAL 29,7–30,0 °C; WARNING 30,4–31,0 °C, setpoint 30,1 °C; servo 45° dan LED kuning |
| Gambar 4.3, hlm. 21 | Replay paket boot-09684eb6-1111 sampai 1117; kembali TELEMETRY pada 1118; kapasitas RAM 30 |
| Gambar 8.4, hlm. 32 | WARNING, estimasi asap 8727 ppm, servo 45° |
| Gambar 8.5, hlm. 33 | CRITICAL, 37,3 °C pada setpoint 30,1 °C, servo 90° |
| Gambar 8.8, hlm. 36 | Riwayat CRITICAL pada Redis |
| Gambar 8.10, hlm. 37 | Bukti notifikasi bot Telegram |

Bukti gambar yang telah tersedia: [dashboard NORMAL](../assets/dashboard-normal.png), [foto perangkat](../assets/prototype-tampak-depan.webp). [Video demonstrasi](https://drive.google.com/drive/folders/1wHHd75uZQsevJ2sM6BOuGjBGB4bSS9Jw) tercantum pada hlm. 41. Tangkapan layar laporan yang mengandung kredensial atau konfigurasi sensitif tidak disalin ke repo publik.

## Prosedur reproduksi
1. Verifikasi rangkaian, warm-up, baseline, koneksi, waktu sistem dan status data perangkat (bukan simulasi).
2. Pada kondisi aman, gunakan penyesuaian setpoint dan sumber panas terkendali untuk memeriksa NORMAL/WARNING/CRITICAL. Catat suhu, setpoint, output LED, posisi servo dan pola buzzer. Jangan gunakan api terbuka atau sengaja melepas gas mudah terbakar.
3. Jalankan `mosquitto_sub -h localhost -p 1883 -t "thermoguard/#" -v` dan bandingkan dengan dashboard serta riwayat. Ukur timestamp antar paket secara terpisah jika ingin menyatakan latensi terukur.
4. Uji daya dengan aktuasi bersamaan, amati reset/tegangan dan perilaku perangkat.
5. Uji notifikasi CRITICAL pada konfigurasi Telegram yang sedang digunakan. Dokumentasikan apakah mekanisme browser atau serverless.
6. Putus Wi-Fi sekitar 20 detik setelah waktu tersinkronisasi, periksa kontrol lokal, sambungkan kembali dan cek `replay:true` serta BUFFER_SYNC di riwayat. Catat jumlah sampel tersimpan/pulih.
7. Uji batas buffer >30 sampel dan restart sebagai skenario keterbatasan, bukan klaim telah dilakukan dalam laporan. Uji juga kegagalan DHT22, HTTPS dan konfigurasi dari dashboard; hasil terpisah belum didokumentasikan lengkap.
8. Jalankan `npm ci` dan `npm test` dari `frontend`. Catat commit, versi dependensi dan hasil tes aktual; belum dijalankan ulang untuk paket ini.

Keterbatasan: hasil dilaporkan pada skala prototipe. Buffer RAM tidak persisten; kegagalan HTTPS/queue penuh dapat kehilangan event. Tidak ada data statistik akurasi sensor atau latensi end-to-end terukur yang dapat disimpulkan dari tabel berhasil saja.
