#include <WiFi.h>
#include <HTTPClient.h>
#include <HTTPUpdate.h>
#include <WiFiClientSecure.h>
#include "version.h"   // FIRMWARE_VERSION dibuat otomatis oleh GitHub Actions

// ---------- PENGATURAN ----------
const char* ssid     = "MAKER 2026";
const char* password = "Makerdotindo2026";

const char* versionURL  = "https://raw.githubusercontent.com/refanrustoniputra-mats/Belajar-OTA/main/version.txt";
const char* firmwareURL = "https://raw.githubusercontent.com/refanrustoniputra-mats/Belajar-OTA/main/firmware.bin";

const unsigned long INTERVAL_BACA_SENSOR = 5UL * 1000UL;        // baca sensor tiap 5 detik
const unsigned long INTERVAL_CEK_UPDATE  = 1UL * 60UL * 1000UL; // cek OTA tiap 1 menit (demo)

// Batas simulasi (bisa diubah)
const float BATAS_KERING     = 50.0;  // tanah < 50%  -> Kering
const float BATAS_BASAH      = 70.0;  // tanah > 70%  -> Basah
const float BATAS_AIR_RENDAH = 30.0;  // air < 30%    -> peringatan
// --------------------------------

// Data sensor dummy
float kelembapanTanah = 55.0;  // %
float levelAir        = 80.0;  // %
float suhuUdara       = 29.0;  // °C
float kelembapanUdara = 65.0;  // %

unsigned long waktuBaca = 0;
unsigned long waktuCek  = 0;

// Geser nilai sedikit secara acak, tahan di batas min-max
float geser(float nilai, float langkah, float minimum, float maksimum) {
  float perubahan = random(-100, 101) / 100.0 * langkah;
  nilai += perubahan;
  if (nilai < minimum) nilai = minimum;
  if (nilai > maksimum) nilai = maksimum;
  return nilai;
}

void bacaSensorDummy() {
  kelembapanTanah = geser(kelembapanTanah, 6.0, 10.0, 95.0);
  levelAir        = geser(levelAir,       10.0,  5.0, 100.0); // langkah lebih besar agar peringatan cepat terlihat
  suhuUdara       = geser(suhuUdara,       0.8, 24.0, 36.0);
  kelembapanUdara = geser(kelembapanUdara, 2.0, 40.0, 95.0);
}

// Klasifikasi kelembapan tanah
const char* klasifikasiTanah(float nilai) {
  if (nilai < BATAS_KERING) return "Kering";
  if (nilai <= BATAS_BASAH) return "Normal";
  return "Basah";
}

// Rekomendasi penyiraman
const char* rekomendasiSiram(float nilai) {
  if (nilai < BATAS_KERING) return "Penyiraman diperlukan";
  if (nilai <= BATAS_BASAH) return "Penyiraman tidak diperlukan";
  return "Penyiraman tidak diperlukan (tanah sudah basah)";
}

void tampilkanData() {
  Serial.println("=================================");
  Serial.print("Firmware           : V");
  Serial.println(FIRMWARE_VERSION);
  Serial.println("---------------------------------");
  Serial.printf("Kelembapan tanah   : %.1f %%\n", kelembapanTanah);
  Serial.printf("Level air penampung: %.1f %%\n", levelAir);
  Serial.printf("Suhu udara         : %.1f C\n", suhuUdara);
  Serial.printf("Kelembapan udara   : %.1f %%\n", kelembapanUdara);
  Serial.println("---------------------------------");
  Serial.printf("Kondisi tanah      : %s\n", klasifikasiTanah(kelembapanTanah));
  Serial.printf("Rekomendasi        : %s\n", rekomendasiSiram(kelembapanTanah));
  if (levelAir < BATAS_AIR_RENDAH) {
    Serial.println("PERINGATAN         : Level air penampung RENDAH!");
  }
  Serial.println("=================================");
}

void lakukanUpdate() {
  WiFiClientSecure client;
  client.setInsecure();

  Serial.println("Mendownload firmware.bin...");
  httpUpdate.rebootOnUpdate(true);

  // "?t=" membantu menghindari cache lama dari GitHub
  String url = String(firmwareURL) + "?t=" + String(millis());
  t_httpUpdate_return hasil = httpUpdate.update(client, url);

  switch (hasil) {
    case HTTP_UPDATE_FAILED:
      Serial.printf("Update GAGAL (%d): %s\n",
                    httpUpdate.getLastError(),
                    httpUpdate.getLastErrorString().c_str());
      break;
    case HTTP_UPDATE_NO_UPDATES:
      Serial.println("Tidak ada update.");
      break;
    case HTTP_UPDATE_OK:
      Serial.println("Update BERHASIL, restart...");
      break;
  }
}

void cekVersiTerbaru() {
  Serial.println("[OTA] Mengecek versi terbaru di GitHub...");

  WiFiClientSecure client;
  client.setInsecure();

  HTTPClient http;
  String url = String(versionURL) + "?t=" + String(millis());
  http.begin(client, url);
  int kode = http.GET();

  if (kode == 200) {
    String versiTerbaru = http.getString();
    versiTerbaru.trim();
    http.end();

    Serial.print("[OTA] Versi di GitHub: V");
    Serial.println(versiTerbaru);

    if (versiTerbaru != FIRMWARE_VERSION) {
      Serial.println("[OTA] Ada update baru! Mulai update...");
      lakukanUpdate();
    } else {
      Serial.println("[OTA] Firmware sudah yang terbaru.");
    }
  } else {
    Serial.printf("[OTA] Gagal cek versi, kode: %d\n", kode);
    http.end();
  }
}

void setup() {
  Serial.begin(115200);
  delay(1000);

  Serial.println();
  Serial.print("Menghubungkan ke WiFi");
  WiFi.begin(ssid, password);
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.println();
  Serial.print("WiFi terhubung, IP: ");
  Serial.println(WiFi.localIP());

  Serial.print("Versi firmware: V");
  Serial.println(FIRMWARE_VERSION);

  randomSeed(esp_random());

  cekVersiTerbaru();
  waktuCek = millis();
}

void loop() {
  if (millis() - waktuBaca >= INTERVAL_BACA_SENSOR) {
    waktuBaca = millis();
    bacaSensorDummy();
    tampilkanData();
  }

  if (millis() - waktuCek >= INTERVAL_CEK_UPDATE) {
    waktuCek = millis();
    if (WiFi.status() == WL_CONNECTED) {
      cekVersiTerbaru();
    } else {
      Serial.println("[OTA] WiFi terputus, skip cek update.");
    }
  }
}
