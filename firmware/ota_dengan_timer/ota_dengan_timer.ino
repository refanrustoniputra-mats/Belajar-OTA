#include <FastLED.h>
#include <WiFi.h>
#include <HTTPClient.h>
#include <HTTPUpdate.h>
#include <WiFiClientSecure.h>
#include "version.h"   // FIRMWARE_VERSION dibuat otomatis oleh GitHub Actions

// ---------- PENGATURAN ----------
const char* ssid     = "mikro16";
const char* password = "mikro123";

const char* versionURL  = "https://raw.githubusercontent.com/refanrustoniputra-mats/Belajar-OTA/main/version.txt";
const char* firmwareURL = "https://raw.githubusercontent.com/refanrustoniputra-mats/Belajar-OTA/main/firmware.bin";


#define LED_PIN 48
#define NUM_LEDS 1
#define BRIGHTNESS 50

CRGB leds[NUM_LEDS];

void setup() {
  FastLED.addLeds<WS2812, LED_PIN, GRB>(leds, NUM_LEDS);
  FastLED.setBrightness(BRIGHTNESS);
}

void loop() {
  leds[0] = CRGB::Green;
  FastLED.show();
  delay(1000);

  leds[0] = CRGB::Black;
  FastLED.show();
  delay(1000);
}
