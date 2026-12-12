# MQTT dan HTTPS API

| Topic | Arah | Kegunaan |
|---|---|---|
| `thermoguard/telemetry` | ESP32 → broker | JSON sensor, setpoint, aktuator, buffer/replay |
| `thermoguard/config` | broker → ESP32 | Pengaturan setpoint, threshold dan interval |
| `thermoguard/sync` | broker → ESP32 | Permintaan replay buffer |

Broker TCP 1883, WebSocket lokal 9001, WSS 443 via tunnel aman. Contoh [telemetri](../examples/sample-telemetry.json) dan [konfigurasi](../examples/sample-config.json) yang sudah tersedia pada repo tetap digunakan. `id` identitas boot+sequence, `ts` epoch ms, suhu/kelembapan, smoke/lpg/co estimasi ppm, setpoint, setpointMode, smokeThreshold, configId opsional, bufferCount, replay, actuators (servo/buzzer/led), telegramSent (selalu false dari ESP32). MQTT payload tidak memuat status FSM eksplisit; dashboard menafsirkannya dari data aktuator dan parameter.

Config: `setpointMode` potentiometer/manual, `manualSetpoint` 0–80 °C, `smokeThreshold` 10–100000, `sampleIntervalMs` 1000–60000, `configId` opsional. Potensiometer fisik 30–50 °C. Ambang kritis smoke dinamis max(25000, 4 × threshold). Contoh:
```bash
mosquitto_pub -h localhost -t thermoguard/config -m '{"setpointMode":"manual","manualSetpoint":35,"smokeThreshold":5000,"sampleIntervalMs":2500}'
```
Jangan gunakan broker publik anonim.

## HTTPS ingest
`POST /api/ingest`, header `Content-Type: application/json`, `x-ingest-source: server-01`, `Authorization: Bearer <token>`. Token harus sesuai `INGEST_SOURCES`, perangkat di allowlist. Contoh [sample-ingest.json](../examples/sample-ingest.json). Field eventId, deviceId, ts atau occurredAt (tepat satu), temperature, humidity, smoke, setpoint, status, eventType, source, replay, actuators. Event: DEVICE_BOOT, STATE_CHANGE, TELEMETRY, BUFFER_SYNC. Payload HTTPS tidak mengirim LPG atau CO karena schema backend yang ada tidak menerima field tersebut. Gunakan timestamp saat pengujian. HTTP 200/201 dianggap berhasil oleh firmware, tetapi 200 dapat berarti duplikat atau logging tidak aktif; periksa response dan history.

`GET /api/logs` menyediakan riwayat; `/api/logging` mengelola pencatatan dan `/api/settings` pengaturan cloud sesuai frontend. Lihat [frontend README](../frontend/README.md) untuk detail endpoint.
