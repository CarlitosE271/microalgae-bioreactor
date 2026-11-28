//Es necesario mencionar que el código se creó con QWEN


#include <WiFi.h>
#include <HTTPClient.h>
#include <OneWire.h>
#include <DallasTemperature.h>

// === Credenciales ===
// WIFI_SSID, WIFI_PASSWORD y SCRIPT_URL se definen en config.h, que no se sube a GitHub.
// Para compilar: copia config.example.h como config.h y llena tus datos.
#include "config.h"


// === Pines ===
#define TEMP_PIN      15   // DS18B20
#define MQ135_PIN     34   // MQ-135
#define LDR_PIN       32   // Fotoresistencia


// === MQ-135 ===
const float R0 = 68.0;
const float RL = 10.0;
const float A_CO2 = 116.60, B_CO2 = -2.77;
const float A_NH3 = 37.59, B_NH3 = -2.43;


// === Temporizadores ===
const unsigned long TIEMPO_MAX_WIFI = 30000; // ms para conectar antes de reiniciar
unsigned long ultimoEnvio = 0;
const long intervaloEnvio = 5000; // Cada 5 segundos


// === Sensores ===
OneWire oneWire(TEMP_PIN);
DallasTemperature sensors(&oneWire);




void conectarWiFi() {
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  Serial.print("📡 Conectando a WiFi");
  unsigned long inicioIntento = millis();  // el plazo cuenta desde este intento, no desde el encendido
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
    if (millis() - inicioIntento > TIEMPO_MAX_WIFI) { // Reiniciar si no conecta en 30 s
      ESP.restart();
    }
  }
  Serial.println("\n✅ WiFi conectado");
}


float leerTemperatura() {
  sensors.requestTemperatures();
  return sensors.getTempCByIndex(0);
}


int leerLuminosidad() {
  return analogRead(LDR_PIN);
}


void leerGases(float &co2, float &nh3) {
  int val = analogRead(MQ135_PIN);
  float V = (val / 4095.0) * 3.3;
  float Rs = RL * (3.3 - V) / V;
  float ratio = Rs / R0;
  co2 = (ratio > 0) ? A_CO2 * pow(ratio, B_CO2) : 0;
  nh3 = (ratio > 0) ? A_NH3 * pow(ratio, B_NH3) : 0;
}


void enviarDatos(float temp, int lux, float co2, float nh3) {
  if (WiFi.status() != WL_CONNECTED) {
    conectarWiFi();
  }


  HTTPClient http;
  http.begin(SCRIPT_URL);
  http.addHeader("Content-Type", "application/json");


  String json = "{\"temperatura\":" + String(temp, 1) +
                ",\"luminosidad\":" + String(lux) +
                ",\"co2\":" + String(co2, 1) +
                ",\"nh3\":" + String(nh3, 1) + "}";


  int code = http.POST(json);
  if (code == 200) {
    Serial.println(" Datos enviados");
  } else {
    Serial.print(" Error HTTP: "); Serial.println(code);
  }
  http.end();
}




void setup() {
  Serial.begin(115200);
  sensors.begin();


  Serial.println("\n Iniciando sistema de sensores...");
  conectarWiFi();


  // Precalentar MQ-135 (sin bloquear, solo mensaje)
  Serial.println(" Precalentando MQ-135 (2 min)...");
  delay(120000); // Solo en setup, y sin relé → seguro
  Serial.println(" Listo para monitoreo continuo");
}


void loop() {
  float temp = leerTemperatura();
  int lux = leerLuminosidad();
  float co2, nh3;
  leerGases(co2, nh3);


  Serial.print(" Temp: "); Serial.print(temp, 1);
  Serial.print(" |  Lux: "); Serial.print(lux);
  Serial.print(" |  CO2: "); Serial.print(co2, 1);
  Serial.print(" |  NH3: "); Serial.print(nh3, 1);
  Serial.println(" ppm");


  if (temp != DEVICE_DISCONNECTED_C) {
    if (millis() - ultimoEnvio >= intervaloEnvio) {
      enviarDatos(temp, lux, co2, nh3);
      ultimoEnvio = millis();
    }
  }


  delay(1000); // Pequeño delay para no saturar
}

