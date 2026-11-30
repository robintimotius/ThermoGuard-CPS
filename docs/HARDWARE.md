# Hardware dan Wiring ThermoGuard-CPS

Daftar GPIO berikut **diambil dari firmware yang dikirim**. Ini bukan verifikasi fisik bahwa pemasangan breadboard/PCB sudah sama; kelompok perlu mencocokkan dengan foto atau diagram rangkaian.

| Komponen | Pin ESP32 menurut firmware | Keterangan |
| --- | --- | --- |
| Sensor MQ-2 analog OUT | GPIO 34 | `USE_MQ2_DIVIDER_27K = 1`; firmware mengasumsikan pembagi 27 kΩ + 27 kΩ pada jalur AO |
| Potensiometer (wiper) | GPIO 35 | Setpoint 30–50 °C, smoothing EMA |
| DHT22 data | GPIO 4 | Input suhu dan kelembapan |
| Servo PWM | GPIO 25 | Target 0° / 45° / 90° |
| LED hijau | GPIO 21 | NORMAL |
| LED kuning | GPIO 18 | WARNING |
| LED merah | GPIO 16 | CRITICAL |
| Buzzer | GPIO 19 | WARNING berkedip / CRITICAL aktif |

## Catatan kelistrikan

- **GPIO ESP32 bukan pin toleran 5 V.** Pastikan AO sensor MQ-2 yang diberi 5 V **tidak melebihi 3,3 V** pada GPIO 34; sesuaikan dan ukur pembagi tegangan dengan multimeter.
- Nilai pembagi yang dinyatakan dalam kode hanya valid jika **benar-benar terpasang** di rangkaian. Jangan mengubah makro tanpa memeriksa hardware.
- Sensor, potensiometer, dan aktuator harus berbagi **GND** yang tepat. Pastikan arus servo tidak membebani regulator mikrokontroler; catu daya servo harus sesuai spesifikasi modul.
- Gunakan resistor pembatas arus LED, wiring DHT22 yang benar (termasuk pull-up jika diperlukan), serta driver yang sesuai bila arus buzzer melebihi kemampuan GPIO.
- Untuk sensor MQ-2, lakukan warm-up/kalibrasi baseline di udara bersih sesuai prosedur yang telah dipakai tim.

## Dokumentasi fisik yang perlu ditambahkan

- Diagram rangkaian hasil akhir (misalnya PNG/PDF dari Fritzing, KiCad, atau sketsa jelas).
- Foto perangkat dari atas dan samping dengan label komponen.
- Daftar komponen/BOM dan kebutuhan catu daya.
- Catatan hasil pemeriksaan voltase pin ADC, jalur GND, dan sumber daya servo.
