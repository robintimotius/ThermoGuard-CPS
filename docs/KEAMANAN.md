# Catatan Keamanan & Privasi

Repo ini disiapkan agar **tidak mempublikasikan** SSID, password, dan IP laptop dari firmware asli. Kredensial diisi pada `secrets.h` yang masuk `.gitignore`.

1. **Ganti password Wi-Fi atau password lain yang pernah dibagikan** jika proyek akan dibuat publik; menghapus secret dari file publik tidak menghapus risiko kebocoran di tempat sebelumnya.
2. Broker contoh memakai `allow_anonymous true` dan binding LAN. Penggunaan contoh ini **hanya untuk demo dalam jaringan terisolasi**.
3. Jangan tunnel port WebSocket Mosquitto anonim ke alamat publik. Gunakan autentikasi MQTT, pengaturan ACL topik, TLS/WSS yang benar, dan pembatasan endpoint; pastikan frontend mendukungnya.
4. Jangan commit token bot Telegram, operator key, `.env`, kredensial backend, atau database.
5. Topik `thermoguard/config` mengubah parameter proteksi pada ESP32. Hanya pengguna/sistem tepercaya yang boleh mempublikasikan konfigurasi; lakukan validasi tambahan sebelum penggunaan nyata.
6. MQ-2 dan kurva PPM pada firmware adalah prototipe pembelajaran. Sistem bukan pengganti alarm keselamatan atau sistem proteksi ruang server tersertifikasi.
7. Sebelum repo dipublikasikan, gunakan `git grep -n -E '(PASSWORD|TOKEN|API_KEY|SECRET)'` untuk memeriksa isi **secara manual**; nama placeholder juga bisa muncul dan tidak selalu berarti secret.

Untuk deployment sesungguhnya, tim perlu melakukan audit keamanan terpisah untuk backend, dashboard, WebSocket, logging terpusat, serta layanan notifikasi.
