# Tasbih Digital — Hitung Dzikir + Target Harian (ESP32 + OLED + Motor Getar)

Pernah dzikir kehitungannya hilang di tengah jalan? Alat kecil ini menghitung
dzikirmu sampai target harian tercapai — tiap tombol ditekan, angka di OLED
bertambah satu dan motor bergetar sebentar. Hitungan tersimpan walau alat
dimatikan, dan getar panjang menandai target tercapai.

Video penjelasan (60 detik):
https://youtube.com/shorts/gOIcoLzmV58

## Komponen

| Bagian | Keterangan |
|---|---|
| ESP32 DevKit | Otak alat, hitung + simpan |
| 2x tombol tekan | Tombol hitung dan tombol target/reset (aktif LOW) |
| OLED SSD1306 128x64 | Tampilkan hitungan, target, dan progress (I2C, alamat 0x3C) |
| Motor getar 3V | Coin vibration motor, getar tiap tekan + getar panjang saat target tercapai |
| Transistor 2N2222 | Saklar motor (NPN, basis via resistor 1k dari GPIO18) |
| Dioda 1N4148 | Flyback paralel motor (anoda ke kolektor, katoda ke 3V3) |
| Resistor 1k | Resistor basis transistor |

## Wiring

| Dari | Ke |
|---|---|
| Tombol hitung | ESP32 GPIO15 → GND |
| Tombol target | ESP32 GPIO4 → GND |
| OLED SDA | ESP32 GPIO21 |
| OLED SCL | ESP32 GPIO22 |
| OLED VCC | ESP32 3V3 |
| OLED GND | GND |
| GPIO18 → resistor 1k | Basis 2N2222 |
| Kolektor 2N2222 | Motor getar (−) |
| Motor getar (+) | 3V3 |
| Emitor 2N2222 | GND |
| Dioda 1N4148 anoda | Kolektor 2N2222 |
| Dioda 1N4148 katoda | 3V3 |
| Semua GND | Digabung |

Skema lengkap: [schematic.png](schematic.png)

## Cara kerja

1. Tekan tombol hitung: angka bertambah satu, OLED menampilkan hitungan besar
   beserta target dan progress bar, motor bergetar singkat 80 ms.
2. Tombol hitung memakai debounce 50 ms supaya satu tekanan hanya dihitung
   sekali, dan kedua tombol aktif LOW (INPUT_PULLUP, tanpa resistor luar).
3. Begitu hitungan mencapai target harian, motor bergetar panjang 3 kali
   (300 ms) sebagai penanda — hanya sekali per target.
4. Tekan singkat tombol target: hitungan kembali ke nol.
5. Tekan lama tombol target (≥ 2 detik): target harian berganti siklis
   33 → 100 → 500 → 1000 → 33.
6. Hitungan dan target disimpan di Preferences ESP32 (namespace `tasbih`),
   jadi tidak hilang saat alat dimatikan.

## Konfigurasi

Ubah di bagian atas sketch `TasbihDigitalDzikirOled.ino`:

- `TARGET_AWAL` (100) — target harian saat pertama kali dipakai.
- `DAFTAR_TARGET` (`{33, 100, 500, 1000}`) — pilihan target saat tombol
  target ditekan lama.
- `WAKTU_TEKAN_LAMA_MS` (2000) — ambang tekan lama tombol target.
- `GETAR_SINGKAT_MS` (80) dan `GETAR_PANJANG_MS` (300) — durasi getar.

## Library yang dipakai

- Adafruit SSD1306 2.5.18 (tampilan OLED)
- Adafruit GFX Library 2.0.0
- Adafruit BusIO 1.17.4

File ZIP library ada di folder [`libraries/`](libraries/) — ekstrak ke folder
libraries Arduino bila belum terpasang.

## Hasil compile (terverifikasi)

- Board: ESP32 DevKit (`esp32:esp32:esp32`, ESP32 core 4.0.0, arduino-cli 1.6.0)
- Sketch: 317.709 byte (24% dari maksimum 1.310.720 byte)
- RAM: 24.592 byte (7% dari maksimum 327.680 byte)
