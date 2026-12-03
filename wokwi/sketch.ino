// Monitoramento inteligente de motor - ESP32 + MQTT (Wokwi)
// Sensores: DHT22 (temperatura), potenciômetro 1 (vibração simulada), potenciômetro 2 (corrente simulada)

#include <WiFi.h>
#include <PubSubClient.h>
#include "DHTesp.h"

// WI-FI
const char* WIFI_SSID = "Wokwi-GUEST";
const char* WIFI_PASS = "";

// MQTT
const char* MQTT_BROKER = "broker.hivemq.com";
const int   MQTT_PORT   = 1883;
// Sufixo único para não misturar com mensagens de outras pessoas no broker público
const char* MQTT_TOPIC  = "iot-rec-q4x7/motor01/telemetria";
const char* MOTOR_ID    = "MOTOR_01";

// Pinos
const int PIN_DHT  = 15;  // DHT22
const int PIN_VIB  = 34;  // Potenciômetro 1: vibração
const int PIN_CORR = 35;  // Potenciômetro 2: corrente

// Simulação
const float VIB_MAX  = 10.0;  // mm/s
const float CORR_MAX = 20.0;  // A

const unsigned long INTERVALO_MS = 5000;

DHTesp dht;
WiFiClient wifiClient;
PubSubClient mqtt(wifiClient);
unsigned long ultimoEnvio = 0;

void conectaWiFi() {
  Serial.print("Conectando ao Wi-Fi");
  WiFi.begin(WIFI_SSID, WIFI_PASS, 6);
  while (WiFi.status() != WL_CONNECTED) {
    delay(300);
    Serial.print(".");
  }
  Serial.println(" conectado!");
}

void conectaMQTT() {
  while (!mqtt.connected()) {
    Serial.print("Conectando ao broker MQTT... ");
    String clientId = "esp32-motor01-" + String(random(0xffff), HEX);
    if (mqtt.connect(clientId.c_str())) {
      Serial.println("ok");
    } else {
      Serial.print("falhou, rc=");
      Serial.print(mqtt.state());
      Serial.println(" (nova tentativa em 3 s)");
      delay(3000);
    }
  }
}

String agoraISO() {
  struct tm t;
  if (!getLocalTime(&t, 1000)) return "sem-hora";
  char buf[25];
  strftime(buf, sizeof(buf), "%Y-%m-%dT%H:%M:%S", &t);
  return String(buf);
}

void setup() {
  Serial.begin(115200);
  dht.setup(PIN_DHT, DHTesp::DHT22);
  pinMode(PIN_VIB, INPUT);
  pinMode(PIN_CORR, INPUT);

  conectaWiFi();
  configTime(-3 * 3600, 0, "pool.ntp.org");  // horário brasilia
  mqtt.setServer(MQTT_BROKER, MQTT_PORT);
}

void loop() {
  if (WiFi.status() != WL_CONNECTED) conectaWiFi();
  if (!mqtt.connected()) conectaMQTT();
  mqtt.loop();

  if (millis() - ultimoEnvio >= INTERVALO_MS) {
    ultimoEnvio = millis();

    TempAndHumidity leitura = dht.getTempAndHumidity();
    if (isnan(leitura.temperature)) {
      Serial.println("Falha ao ler o DHT22, pulando esta leitura.");
      return;
    }

    float temperatura = leitura.temperature;
    float vibracao = analogRead(PIN_VIB)  * VIB_MAX  / 4095.0;
    float corrente = analogRead(PIN_CORR) * CORR_MAX / 4095.0;

    char payload[200];
    snprintf(payload, sizeof(payload),
             "{\"motor_id\":\"%s\",\"temperatura\":%.1f,\"vibracao\":%.1f,\"corrente\":%.1f,\"timestamp\":\"%s\"}",
             MOTOR_ID, temperatura, vibracao, corrente, agoraISO().c_str());

    bool ok = mqtt.publish(MQTT_TOPIC, payload);
    Serial.print(ok ? "Publicado: " : "Falha ao publicar: ");
    Serial.println(payload);
  }
}
