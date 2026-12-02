#include <Arduino.h>
#include <Wire.h>
#include <WiFi.h>
#include <PubSubClient.h>
#include <DHT.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include "model.h"

// --- Configuration matérielle ---
#define DHTPIN 4          // Capteur temperature salle (DHT22) -> GPIO4
#define DHTTYPE DHT22
#define PIN_COOLING 2     // Ventilateur / Refroidissement -> GPIO2
#define PIN_ALARM   5     // Alarme / LED rouge -> GPIO5
#define PIN_CELL_POT 36   // Potentiometre temperature cellule -> GPIO36 (VP)

// --- Configuration ecran OLED SSD1306 ---
#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, -1);

DHT dht(DHTPIN, DHTTYPE);

// --- Configuration Wi-Fi & MQTT (Couche Fog / Cloud) ---
const char* WIFI_SSID     = "Wokwi-GUEST";
const char* WIFI_PASSWORD = "";
const char* MQTT_BROKER   = "broker.hivemq.com";
const int   MQTT_PORT     = 1883;
const char* MQTT_TOPIC    = "thermoguard/edge/telemetry";

WiFiClient espClient;
PubSubClient mqttClient(espClient);

// --- Statistiques de reference extraites de scaler_edge (Colab / final_dataset_std.csv) ---
struct ScalerParams {
  float mean;
  float std;
};

constexpr ScalerParams SCALER_EDGE_STATS[4] = {
  { 0.098991f, 1.057168f}, // T_MEAS-0
  {-0.087069f, 1.065133f}, // T_celCC-0
  { 0.048131f, 1.074762f}, // P_ac-0
  {-0.282886f, 0.823123f}  // T_out-0
};

// --- Structure partagee protegee par Mutex ---
struct TelemetryData {
  float temp_c;         // Temperature salle (°C)
  float temp_cell_c;    // Temperature cellule / charge (°C)
  float t_meas_std;     // Variable 0 (echelle final_dataset_std.csv)
  float t_cel_std;      // Variable 1 (echelle final_dataset_std.csv)
  float p_ac_std;       // Variable 2 (echelle final_dataset_std.csv)
  float t_out_std;      // Variable 3 (echelle final_dataset_std.csv)
  int prediction;       // 0 = Normal, 1 = Anomalie thermique
  float inference_us;   // Temps d'inference en microsecondes
  bool mqtt_connected;  // Etat connexion MQTT
  bool valid;
};

TelemetryData g_data = {25.0f, 25.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0, 0.0f, false, false};
SemaphoreHandle_t xDataMutex = NULL;

// Instance du classifieur TinyML genere par micromlgen
Eloquent::ML::Port::RandomForest rf_edge;

// Conversion physique (°C) -> valeur normalisee compatible avec final_dataset_std.csv
// Ex: 20..26 °C -> ~[-1.0 .. +0.5] (Normal), > 29 °C -> > 1.2 (Anomalie)
float mapTempToStandardScale(float temp_c) {
  return (temp_c - 24.0f) / 4.0f;
}

// --- Tache 1 : Acquisition et preparation des variables Edge ---
void TaskReadSensors(void *pvParameters) {
  (void) pvParameters;
  for (;;) {
    float temp_c = dht.readTemperature();
    if (isnan(temp_c) || temp_c < -40.0f || temp_c > 80.0f) {
      temp_c = 25.0f;
    }

    // Lecture potentiometre (0..4095 -> 15.0..45.0 °C)
    int adc_cell = analogRead(PIN_CELL_POT);
    float temp_cell_c = 15.0f + (adc_cell / 4095.0f) * 30.0f;

    float f_t_meas = mapTempToStandardScale(temp_c);
    float f_t_cel  = mapTempToStandardScale(temp_cell_c);

    // P_ac negatif en cas de forte chaleur pour correspondre au seuil d'anomalie Colab
    float f_p_ac   = ((f_t_meas > 1.2f) || (f_t_cel > 1.2f)) ? -0.5f : 0.4f;
    float f_t_out  = SCALER_EDGE_STATS[3].mean;

    if (xSemaphoreTake(xDataMutex, pdMS_TO_TICKS(50)) == pdTRUE) {
      g_data.temp_c      = temp_c;
      g_data.temp_cell_c = temp_cell_c;
      g_data.t_meas_std  = f_t_meas;
      g_data.t_cel_std   = f_t_cel;
      g_data.p_ac_std    = f_p_ac;
      g_data.t_out_std   = f_t_out;
      g_data.valid       = true;
      xSemaphoreGive(xDataMutex);
    }

    vTaskDelay(pdMS_TO_TICKS(2000));
  }
}

// --- Tache 2 : Inference TinyML locale (Edge) ---
void TaskTinyMLInference(void *pvParameters) {
  (void) pvParameters;
  float features[4];

  for (;;) {
    bool has_data = false;

    if (xSemaphoreTake(xDataMutex, pdMS_TO_TICKS(50)) == pdTRUE) {
      if (g_data.valid) {
        features[0] = g_data.t_meas_std;
        features[1] = g_data.t_cel_std;
        features[2] = g_data.p_ac_std;
        features[3] = g_data.t_out_std;
        has_data = true;
      }
      xSemaphoreGive(xDataMutex);
    }

    if (has_data) {
      uint32_t t0 = micros();
      int pred = rf_edge.predict(features);
      uint32_t t1 = micros();

      if (xSemaphoreTake(xDataMutex, pdMS_TO_TICKS(50)) == pdTRUE) {
        g_data.prediction   = pred;
        g_data.inference_us = (float)(t1 - t0);
        xSemaphoreGive(xDataMutex);
      }
    }

    vTaskDelay(pdMS_TO_TICKS(500));
  }
}

// --- Tache 3 : Actionnement local, Affichage OLED & Supervision Serie ---
void TaskCoolingAndDisplay(void *pvParameters) {
  (void) pvParameters;
  for (;;) {
    TelemetryData local_copy;
    bool ok = false;

    if (xSemaphoreTake(xDataMutex, pdMS_TO_TICKS(50)) == pdTRUE) {
      local_copy = g_data;
      ok = g_data.valid;
      xSemaphoreGive(xDataMutex);
    }

    if (ok) {
      bool is_anomaly = (local_copy.prediction == 1);
      digitalWrite(PIN_COOLING, is_anomaly ? HIGH : LOW);
      digitalWrite(PIN_ALARM,   is_anomaly ? HIGH : LOW);

      display.clearDisplay();
      display.setTextColor(SSD1306_WHITE);
      display.setTextSize(1);

      display.setCursor(0, 0);
      display.println("ThermoGuard AIoT Edge");
      display.drawLine(0, 10, 128, 10, SSD1306_WHITE);

      display.setCursor(0, 14);
      display.printf("T_Salle : %.1f C", local_copy.temp_c);

      display.setCursor(0, 24);
      display.printf("T_Cell  : %.1f C", local_copy.temp_cell_c);

      display.setCursor(0, 34);
      display.printf("Inf IA  : %.0f us", local_copy.inference_us);

      display.setCursor(0, 44);
      display.printf("MQTT    : %s", local_copy.mqtt_connected ? "ONLINE" : "OFFLINE");

      display.setCursor(0, 54);
      if (is_anomaly) {
        display.print("ETAT: [!] ANOMALIE");
      } else {
        display.print("ETAT: [OK] NORMAL");
      }
      display.display();

      Serial.printf("[EDGE] Etat: %s | T_Salle: %.1f C | T_Cell: %.1f C | Inf: %.1f us | MQTT: %s\n",
                    is_anomaly ? "ANOMALIE" : "NORMAL",
                    local_copy.temp_c,
                    local_copy.temp_cell_c,
                    local_copy.inference_us,
                    local_copy.mqtt_connected ? "ONLINE" : "OFFLINE");
    }

    vTaskDelay(pdMS_TO_TICKS(1000));
  }
}

// --- Tache 4 : Communication Wi-Fi & MQTT vers Fog / Cloud ---
void TaskMqttTelemetry(void *pvParameters) {
  (void) pvParameters;

  WiFi.mode(WIFI_STA);
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);

  mqttClient.setServer(MQTT_BROKER, MQTT_PORT);

  for (;;) {
    bool wifi_ok = (WiFi.status() == WL_CONNECTED);
    bool mqtt_ok = false;

    if (wifi_ok) {
      if (!mqttClient.connected()) {
        String clientId = "ThermoGuard-ESP32-" + String(random(1000, 9999));
        mqtt_ok = mqttClient.connect(clientId.c_str());
      } else {
        mqtt_ok = true;
      }

      if (mqtt_ok) {
        mqttClient.loop();

        TelemetryData local_copy;
        bool has_data = false;

        if (xSemaphoreTake(xDataMutex, pdMS_TO_TICKS(50)) == pdTRUE) {
          local_copy = g_data;
          has_data = g_data.valid;
          xSemaphoreGive(xDataMutex);
        }

        if (has_data) {
          char payload[256];
          snprintf(payload, sizeof(payload),
                   "{\"tier\":\"edge\",\"temp_room_c\":%.2f,\"temp_cell_c\":%.2f,"
                   "\"t_meas_std\":%.3f,\"t_cel_std\":%.3f,\"prediction\":%d,"
                   "\"state\":\"%s\",\"inference_us\":%.1f}",
                   local_copy.temp_c,
                   local_copy.temp_cell_c,
                   local_copy.t_meas_std,
                   local_copy.t_cel_std,
                   local_copy.prediction,
                   (local_copy.prediction == 1) ? "ANOMALIE" : "NORMAL",
                   local_copy.inference_us);

          mqttClient.publish(MQTT_TOPIC, payload);
        }
      }
    }

    if (xSemaphoreTake(xDataMutex, pdMS_TO_TICKS(50)) == pdTRUE) {
      g_data.mqtt_connected = mqtt_ok;
      xSemaphoreGive(xDataMutex);
    }

    vTaskDelay(pdMS_TO_TICKS(3000));
  }
}

void setup() {
  Serial.begin(115200);
  pinMode(PIN_COOLING, OUTPUT);
  pinMode(PIN_ALARM, OUTPUT);
  digitalWrite(PIN_COOLING, LOW);
  digitalWrite(PIN_ALARM, LOW);

  dht.begin();

  if (!display.begin(SSD1306_SWITCHCAPVCC, 0x3C)) {
    Serial.println("Erreur initialisation OLED SSD1306 !");
  } else {
    display.clearDisplay();
    display.setTextSize(1);
    display.setTextColor(SSD1306_WHITE);
    display.setCursor(10, 25);
    display.println("ThermoGuard Boot...");
    display.display();
  }

  xDataMutex = xSemaphoreCreateMutex();
  if (xDataMutex == NULL) {
    Serial.println("Erreur creation Mutex !");
    while (true) {}
  }

  xTaskCreatePinnedToCore(TaskReadSensors,       "ReadSensors",   4096, NULL, 2, NULL, 1);
  xTaskCreatePinnedToCore(TaskTinyMLInference,   "TinyML_Edge",   4096, NULL, 3, NULL, 1);
  xTaskCreatePinnedToCore(TaskCoolingAndDisplay, "Display_Log",   4096, NULL, 1, NULL, 0);
  xTaskCreatePinnedToCore(TaskMqttTelemetry,     "MqttTelemetry", 6144, NULL, 1, NULL, 0);
}

void loop() {
  vTaskDelay(pdMS_TO_TICKS(1000));
}