// Tasbih Digital — hitung dzikir + target harian
// Tombol hitung + OLED SSD1306 + motor getar + ESP32.
// Setiap tekan tombol hitung menambah angka satu, OLED menampilkan hitungan
// dan progress ke target harian, motor bergetar sebentar tiap tekan dan
// bergetar panjang saat target tercapai. Hitungan dan target tersimpan di
// Preferences sehingga tidak hilang saat alat dimatikan.
// Tombol target: tekan singkat = reset hitungan ke nol,
// tekan lama (>= 2 detik) = ganti target (33 -> 100 -> 500 -> 1000 -> 33).
//
// Wiring:
//   Tombol hitung  -> GPIO15 -> GND (aktif LOW, INPUT_PULLUP)
//   Tombol target  -> GPIO4  -> GND (aktif LOW, INPUT_PULLUP)
//   OLED SSD1306   -> SDA GPIO21, SCL GPIO22, alamat I2C 0x3C
//   Motor getar 3V -> kolektor 2N2222; basis 2N2222 via resistor 1k -> GPIO18
//                     emitor 2N2222 -> GND; dioda 1N4148 paralel motor
//                     (katoda ke 3V3, anoda ke kolektor)

#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <Preferences.h>

// ---------------- Konfigurasi pin ----------------
const uint8_t PIN_TOMBOL_HITUNG = 15;  // tombol hitung dzikir
const uint8_t PIN_TOMBOL_TARGET = 4;   // tombol reset / ganti target
const uint8_t PIN_MOTOR_GETAR = 18;    // basis transistor 2N2222
const uint8_t PIN_OLED_SDA = 21;       // SDA I2C OLED
const uint8_t PIN_OLED_SCL = 22;       // SCL I2C OLED

// ---------------- Konfigurasi OLED ----------------
const uint8_t OLED_ALAMAT_I2C = 0x3C;
const uint8_t OLED_LEBAR = 128;
const uint8_t OLED_TINGGI = 64;

// ---------------- Konfigurasi waktu (milidetik) ----------------
const unsigned long WAKTU_DEBOUNCE_MS = 50;      // debounce tombol
const unsigned long WAKTU_TEKAN_LAMA_MS = 2000;  // ambang tekan lama
const unsigned long GETAR_SINGKAT_MS = 80;       // getar tiap tekan
const unsigned long GETAR_PANJANG_MS = 300;      // getar saat target tercapai
const uint8_t JUMLAH_GETAR_TARGET = 3;           // getar panjang 3 kali

// ---------------- Target harian ----------------
const uint16_t DAFTAR_TARGET[] = {33, 100, 500, 1000};
const uint8_t JUMLAH_TARGET = 4;
const uint16_t TARGET_AWAL = 100;

Adafruit_SSD1306 oled(OLED_LEBAR, OLED_TINGGI, &Wire, -1);
Preferences preferensi;

uint32_t hitungan = 0;
uint16_t targetHarian = TARGET_AWAL;
uint8_t indeksTarget = 1;  // 100 ada di posisi 1 pada DAFTAR_TARGET
bool sudahRayakanTarget = false;

// Keadaan tombol hitung (debounce)
bool keadaanHitungTerakhir = HIGH;
bool keadaanHitungStabil = HIGH;
unsigned long waktuHitungTerakhirBerubah = 0;

// Keadaan tombol target (debounce + tekan lama)
bool keadaanTargetTerakhir = HIGH;
bool keadaanTargetStabil = HIGH;
unsigned long waktuTargetTerakhirBerubah = 0;
unsigned long waktuTargetMulaiDitekan = 0;
bool tekanLamaSudahDiproses = false;

void setup() {
  pinMode(PIN_TOMBOL_HITUNG, INPUT_PULLUP);
  pinMode(PIN_TOMBOL_TARGET, INPUT_PULLUP);
  pinMode(PIN_MOTOR_GETAR, OUTPUT);
  digitalWrite(PIN_MOTOR_GETAR, LOW);

  Wire.begin(PIN_OLED_SDA, PIN_OLED_SCL);
  if (!oled.begin(SSD1306_SWITCHCAPVCC, OLED_ALAMAT_I2C)) {
    // OLED tidak ditemukan: alat tetap menghitung, tanpa tampilan.
    while (true) {
      delay(1000);
    }
  }
  oled.setTextColor(SSD1306_WHITE);

  // Muat hitungan dan target yang tersimpan
  preferensi.begin("tasbih", false);
  hitungan = preferensi.getUInt("hitungan", 0);
  targetHarian = preferensi.getUShort("target", TARGET_AWAL);
  preferensi.end();

  // Samakan indeks target dengan target yang tersimpan
  for (uint8_t i = 0; i < JUMLAH_TARGET; i++) {
    if (DAFTAR_TARGET[i] == targetHarian) {
      indeksTarget = i;
      break;
    }
  }
  sudahRayakanTarget = (hitungan >= targetHarian);

  tampilkanLayar();
}

void loop() {
  prosesTombolHitung();
  prosesTombolTarget();
}

// ---------------- Tombol hitung ----------------
void prosesTombolHitung() {
  bool bacaan = digitalRead(PIN_TOMBOL_HITUNG);
  if (bacaan != keadaanHitungTerakhir) {
    waktuHitungTerakhirBerubah = millis();
    keadaanHitungTerakhir = bacaan;
  }
  if (millis() - waktuHitungTerakhirBerubah < WAKTU_DEBOUNCE_MS) {
    return;
  }
  if (bacaan == keadaanHitungStabil) {
    return;
  }
  keadaanHitungStabil = bacaan;
  if (bacaan == LOW) {  // tombol baru ditekan
    tambahHitungan();
  }
}

void tambahHitungan() {
  hitungan++;
  simpanHitungan();
  getar(GETAR_SINGKAT_MS);
  if (hitungan >= targetHarian && !sudahRayakanTarget) {
    sudahRayakanTarget = true;
    rayakanTarget();
  }
  tampilkanLayar();
}

// ---------------- Tombol target ----------------
void prosesTombolTarget() {
  bool bacaan = digitalRead(PIN_TOMBOL_TARGET);
  if (bacaan != keadaanTargetTerakhir) {
    waktuTargetTerakhirBerubah = millis();
    keadaanTargetTerakhir = bacaan;
  }
  if (millis() - waktuTargetTerakhirBerubah < WAKTU_DEBOUNCE_MS) {
    return;
  }
  if (bacaan == keadaanTargetStabil) {
    // Sambil tombol masih ditekan, cek ambang tekan lama
    if (bacaan == LOW && !tekanLamaSudahDiproses &&
        millis() - waktuTargetMulaiDitekan >= WAKTU_TEKAN_LAMA_MS) {
      tekanLamaSudahDiproses = true;
      gantiTargetBerikutnya();
    }
    return;
  }
  keadaanTargetStabil = bacaan;
  if (bacaan == LOW) {  // tombol baru ditekan
    waktuTargetMulaiDitekan = millis();
    tekanLamaSudahDiproses = false;
  } else {  // tombol dilepas: tekan singkat = reset hitungan
    if (!tekanLamaSudahDiproses) {
      resetHitungan();
    }
  }
}

void resetHitungan() {
  hitungan = 0;
  sudahRayakanTarget = false;
  simpanHitungan();
  getar(GETAR_SINGKAT_MS);
  tampilkanLayar();
}

void gantiTargetBerikutnya() {
  indeksTarget = (indeksTarget + 1) % JUMLAH_TARGET;
  targetHarian = DAFTAR_TARGET[indeksTarget];
  sudahRayakanTarget = (hitungan >= targetHarian);
  simpanTarget();
  getar(GETAR_SINGKAT_MS);
  tampilkanLayar();
}

// ---------------- Motor getar ----------------
void getar(unsigned long durasiMs) {
  digitalWrite(PIN_MOTOR_GETAR, HIGH);
  delay(durasiMs);
  digitalWrite(PIN_MOTOR_GETAR, LOW);
}

void rayakanTarget() {
  for (uint8_t i = 0; i < JUMLAH_GETAR_TARGET; i++) {
    getar(GETAR_PANJANG_MS);
    delay(GETAR_PANJANG_MS);
  }
}

// ---------------- Penyimpanan ----------------
void simpanHitungan() {
  preferensi.begin("tasbih", false);
  preferensi.putUInt("hitungan", hitungan);
  preferensi.end();
}

void simpanTarget() {
  preferensi.begin("tasbih", false);
  preferensi.putUShort("target", targetHarian);
  preferensi.end();
}

// ---------------- Tampilan OLED ----------------
void tampilkanLayar() {
  oled.clearDisplay();

  // Baris 1: label kecil
  oled.setTextSize(1);
  oled.setCursor(0, 0);
  oled.print("DZIKIR HARI INI");

  // Baris 2: hitungan besar
  oled.setTextSize(3);
  oled.setCursor(0, 14);
  oled.print(hitungan);

  // Baris 3: target + persen
  oled.setTextSize(1);
  oled.setCursor(0, 42);
  oled.print("Target: ");
  oled.print(targetHarian);
  uint8_t persen = 0;
  if (targetHarian > 0) {
    persen = (uint8_t)min(100UL, hitungan * 100UL / targetHarian);
  }
  oled.print("  ");
  oled.print(persen);
  oled.print("%");

  // Baris 4: progress bar
  uint8_t lebarBar = (uint8_t)(126UL * persen / 100UL);
  oled.drawRect(0, 54, 127, 8, SSD1306_WHITE);
  oled.fillRect(1, 55, lebarBar, 6, SSD1306_WHITE);

  oled.display();
}
