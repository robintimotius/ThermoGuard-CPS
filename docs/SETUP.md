# Panduan Menjalankan ThermoGuard-CPS (Windows)

Panduan ini mengadaptasi dua file yang tersedia dari kelompok. Perintah dan nama folder dapat perlu disesuaikan menurut laptop yang dipakai.

## A. Persiapan

1. Pasang **Arduino IDE** dengan board package **ESP32** dan library **PubSubClient**, **DHT sensor library**, **Adafruit Unified Sensor**, dan **ESP32Servo**.
2. Sambungkan ESP32 dan laptop broker ke jaringan Wi-Fi/hotspot **yang sama**.
3. Buka `cmd`, jalankan `ipconfig`. Cari **IPv4 Wi-Fi laptop**, bukan alamat adapter virtual seperti WSL/Hyper-V.
4. Salin `firmware/ThermoGuard_ESP32/secrets.example.h` menjadi `firmware/ThermoGuard_ESP32/secrets.h`, lalu isi:
   - `WIFI_SSID` nama Wi-Fi sendiri;
   - `WIFI_PASSWORD` password Wi-Fi sendiri;
   - `MQTT_SERVER` IPv4 Wi-Fi laptop (misalnya `192.168.1.10`).
5. **Jangan** mengunggah `secrets.h` atau kredensial Vercel/Telegram/operator ke GitHub.

## B. Jalankan broker Mosquitto untuk demo LAN

Dari terminal pada folder root repository:

```bat
"C:\Program Files\mosquitto\mosquitto.exe" -c "config\mosquitto.demo.conf" -v
```

Contoh di atas mengikuti lokasi instalasi standar pada Windows. Jika port 1883 sedang dipakai oleh service Mosquitto, hentikan service tersebut secara sengaja atau sesuaikan konfigurasi (jangan mematikan layanan penting tanpa memeriksa).

> **Keamanan:** File contoh ini menggunakan `allow_anonymous true`, hanya tepat untuk uji di jaringan terisolasi. Port 9001 tidak boleh dibuka ke internet tanpa autentikasi dan pembatasan akses. Lihat [KEAMANAN.md](KEAMANAN.md).

## C. Upload firmware ESP32

1. Buka `firmware/ThermoGuard_ESP32/ThermoGuard_ESP32.ino` di Arduino IDE.
2. Pilih board ESP32 yang sesuai dan COM port perangkat.
3. Upload, kemudian buka **Serial Monitor 115200 baud**.
4. Setelah pemanasan awal MQ-2 sesuai SOP (panduan awal tim menyebut **2–3 menit** di udara bersih), reset/tekan **EN** untuk menangkap baseline udara bersih sebelum pengujian. Waktu warm-up sensor yang memadai perlu divalidasi menurut perangkat sensor yang digunakan.
5. Pastikan pesan Wi-Fi tersambung, koneksi broker berhasil, dan paket telemetri mulai terkirim.

## D. Periksa paket MQTT

Buka terminal lain:

```bat
"C:\Program Files\mosquitto\mosquitto_sub.exe" -h localhost -p 1883 -t "thermoguard/#" -v
```

Contoh pesan terdapat pada folder `examples/`.

## E. Akses website dashboard

Website publik: https://thermoguard-cps-kel2.vercel.app/

Dokumen asli tim menggunakan **Cloudflare Quick Tunnel** untuk menghubungkan WebSocket Mosquitto dari laptop ke dashboard web:

```powershell
cloudflared tunnel --url http://localhost:9001
```

Kemudian pada menu pengaturan dashboard, isi hostname acak `.trycloudflare.com` (tanpa skema URL), protokol **WSS**, port **443**, path **/mqtt**, topik dasar **thermoguard**, sumber setpoint **Potensiometer ESP32**, dan ambang asap **5000** sebagaimana panduan tim.

**Peringatan sangat penting:** Bila Mosquitto menggunakan `allow_anonymous true`, menjalankan tunnel ini berpotensi membuat broker dapat diakses pihak lain melalui URL publik. **Jangan jalankan konfigurasi anonim + tunnel untuk pemakaian umum**. Untuk demo singkat hanya gunakan data uji dan pertimbangkan autentikasi dan kebijakan akses sebelum menyalakan tunnel.

Website dapat berada pada mode **simulasi**; pastikan status koneksi dan data aktual sebelum menyebutnya terhubung perangkat sungguhan.

## F. Mode lokal

Panduan asli menyebut menjalankan `python -m http.server 8080` di folder website lalu membuka `http://localhost:8080`. Cara itu **hanya mungkin setelah source/static build frontend tersedia di komputer**. Implementasi dashboard dapat memerlukan layanan backend tambahan untuk fitur tertentu. Kode frontend saat ini **belum tersedia** dalam repository starter ini.

## G. Jika tidak tersambung

- Tidak ada Wi-Fi: cek SSID/password dan daya ESP32.
- Tidak ada MQTT: cek IP Wi-Fi laptop, port 1883, firewall, dan log Mosquitto. `localhost` **tidak bisa** dipakai sebagai alamat broker dari ESP32.
- Port terpakai: pastikan tidak ada instance Mosquitto kedua.
- Dashboard menulis simulasi / MQTT offline: cek host WebSocket, jenis protokol, port, path, dan status broker/tunnel.
- Data gas tidak berubah: periksa tegangan output analog MQ-2 dan GPIO 34 **dengan aman**, pembagi tegangan, ground bersama, serta tahap warm-up dan baseline.
- Waktu telemetri kosong: cek akses NTP/HTTP; firmware membutuhkan waktu epoch untuk mempublikasikan paket.
