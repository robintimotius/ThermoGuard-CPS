# MQTT dan Format Data

Topik dasar firmware adalah `thermoguard` dengan broker lokal TCP port **1883**.

| Topic | Arah | Penjelasan |
| --- | --- | --- |
| `thermoguard/telemetry` | ESP32 → broker | Data sensor, setpoint, status aktuator, metadata buffer |
| `thermoguard/config` | broker → ESP32 | Konfigurasi mode setpoint, threshold, interval, ID konfigurasi |
| `thermoguard/sync` | broker → ESP32 | Meminta replay buffer telemetri |

## Contoh telemetri

Lihat [examples/sample-telemetry.json](../examples/sample-telemetry.json). Field yang dikirim menurut kode:

- `id`: gabungan identitas boot dan nomor urut sampel.
- `ts`: epoch **milidetik** ketika waktu telah tersinkronisasi.
- `temperature`, `humidity`: pembacaan valid terakhir DHT22.
- `smoke`, `lpg`, `co`: estimasi PPM dari MQ-2.
- `setpoint`, `setpointMode`, `smokeThreshold`: parameter aktif.
- `configId`: opsional, hanya jika pernah diterima konfigurasi dengan ID tersebut.
- `bufferCount`, `replay`: status buffer dan sampel kirim ulang.
- `actuators.servo`, `actuators.buzzer`, `actuators.led`: keluaran lokal.
- `telegramSent`: dalam firmware terlampir selalu diserialisasi `false`; ini **bukan bukti fungsi pengiriman Telegram** oleh ESP32.

## Contoh perintah konfigurasi

Lihat [examples/sample-config.json](../examples/sample-config.json). Field yang didukung callback: `configId`, `setpointMode` (`potentiometer` atau `manual`), `manualSetpoint`, `smokeThreshold`, `sampleIntervalMs`.

Validasi firmware: setpoint manual 0–80 °C, ambang asap 10–100000, interval sampling 1000–60000 ms. Mode potensiometer hanya aktif jika `POT_INSTALLED = 1`.

Contoh publikasi **untuk uji di jaringan tepercaya** (Mosquitto CLI):

```powershell
mosquitto_pub -h localhost -p 1883 -t thermoguard/config -m '{"setpointMode":"manual","manualSetpoint":35,"smokeThreshold":5000,"sampleIntervalMs":2500}'
```

Perintah pemantauan:

```powershell
mosquitto_sub -h localhost -p 1883 -t "thermoguard/#" -v
```

**Perhatian:** Pada firmware yang tersedia, topik config dapat mengubah parameter proteksi tanpa autentikasi tambahan di firmware. Jangan expose broker anonim ke internet. Tinjau autentikasi dan pembatasan penerbit topik sebelum deployment non-demo.
