# Catatan sinkronisasi final — 12 Desember 2026

Pembaruan berdasarkan kode_tes_1.ino dan Laporan Akhir Proyek Sistem Siber Fisis yang diberikan, dibandingkan dengan repository main. Firmware diganti dengan kode terlampir, hanya deklarasi konfigurasi jaringan/ingest dipindahkan ke secrets.h (template disediakan); logika sensor, kontrol, buffer dan komunikasi dipertahankan. Frontend existing tidak diganti karena source deployment final tidak disertakan.

## Hal yang perlu dikonfirmasi sebelum pengumpulan
- Laporan menyebut notifikasi Telegram melalui Vercel serverless (hlm. 11, 24, 37). Source main `frontend/api/ingest.js` hanya menyimpan event; `frontend/assets/js/app.js` menjalankan Telegram dari browser. Ambil source serverless final dari pemilik/deployment apabila ada, lalu integrasikan dan uji. Jangan menyatakan implementasi backend tersebut tersedia di GitHub sampai benar-benar terunggah.
- Payload HTTPS saat ini tidak memuat LPG/CO (schema API menolak field tambahan). Telegram laporan memuat parameter ini; verifikasi jalur notifikasi final.
- Source `calibrateMQ2Baseline()` melakukan kalibrasi saat setup; klaim preheating non-blocking belum boleh dianggap terverifikasi tanpa uji khusus.
- Gunakan konfigurasi `INGEST_SOURCES` yang memetakan ID server-01 ke perangkat server-01, atau sesuaikan source ID firmware. Contoh env bawaan repo menggunakan broker-main; mapping harus disesuaikan.
- Kredensial asli tidak dipublikasikan; rotasi bila diperlukan. `setInsecure()` dan broker anonim harus diperbaiki sebelum penggunaan selain demonstrasi terisolasi.
- Video berasal dari halaman 41 laporan; izin akses belum diverifikasi. Pengujian fisik, kompilasi firmware dan npm test belum dijalankan ulang pada paket pembaruan.
- Foto dan dokumentasi yang sudah ada tetap dipertahankan. Hasil Bab 4 diringkas secara eksplisit sebagai hasil laporan, bukan hasil tes baru.
