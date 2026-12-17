// Juegos en familia para ESP32 por la red local (LAN).
// Se conecta al WiFi de casa y sirve una página con los juegos:
// abre http://familia.local o la IP que aparece en el monitor serie.
#include <WiFi.h>

#include "secrets.h"  // define WIFI_SSID y WIFI_PASS (ver secrets.example.h)

#define LED_BUILTIN 2

#include "games.h"

const unsigned long WIFI_CHECK_INTERVAL = 5000;
unsigned long lastWifiCheck = 0;

void connect_wifi() {
  Serial.println("Conectando al WiFi");
  WiFi.mode(WIFI_STA);
  WiFi.begin(WIFI_SSID, WIFI_PASS);
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.println();
  Serial.print("WiFi conectado. IP: ");
  Serial.println(WiFi.localIP());
}

void setup() {
  Serial.begin(115200);
  pinMode(LED_BUILTIN, OUTPUT);
  digitalWrite(LED_BUILTIN, LOW);
  connect_wifi();
  games::setup();
}

void loop() {
  games::loop();

  unsigned long now = millis();
  if (now - lastWifiCheck >= WIFI_CHECK_INTERVAL) {
    lastWifiCheck = now;
    if (WiFi.status() != WL_CONNECTED) connect_wifi();
  }
}
