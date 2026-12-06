#include <Arduino.h>
#include <Wire.h>
#include <WiFi.h>
#include <PubSubClient.h>
#include <DHT.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <math.h>
#include "thermoguard_model.h"
#include "test_data.h"

// Modele: RandomForestRegressor compact (10 arbres)
// Entrees: Tin, Tout, RHin, debit_air_proxy (m3/h)
// IMPORTANT: debit d'air = proxy virtuel du potentiometre.

// ---------------- Broches Wokwi ----------------
#define DHT_IN_PIN 4
#define DHT_OUT_PIN 25
#define DHT_TYPE DHT22
#define AIRFLOW_PIN      36       // Potentiometre SIG -> GPIO36 / VP
#define PIN_COOLING      2        // LED bleue
#define PIN_ALARM        5        // LED rouge
#define SCREEN_WIDTH     128
#define SCREEN_HEIGHT    64

// ---------------- Seuils de demonstration ----------------
// Ces seuils sont des regles de demonstration, pas une politique
const float COOLING_MARGIN_C = 0.8f;
const float ALARM_TEMP_C = 30.0f;
const float ALARM_HUMIDITY_PCT = 75.0f;

// ---------------- Wi-Fi / MQTT ----------------
const char* WIFI_SSID = "Wokwi-GUEST";
const char* WIFI_PASSWORD = "";
const char* MQTT_BROKER = "broker.hivemq.com";
const int MQTT_PORT = 1883;
// Remplacer equipeXX par l'identifiant reel de votre equipe.
const char* MQTT_TOPIC = "thermoguard/edge/telemetry";

DHT dhtInside(DHT_IN_PIN, DHT_TYPE);
DHT dhtOutside(DHT_OUT_PIN, DHT_TYPE);
Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, -1);

WiFiClient wifiClient;
PubSubClient mqttClient(wifiClient);

struct TelemetryData {
  float tempInside;
  float tempOutside;
  float humidityInside;
  float airflowM3h;
  float predictedSetpoint;
  bool sensorOk;
  bool mqttConnected;
  bool alarm;
  bool cooling;
};

TelemetryData data = {NAN, NAN, NAN, NAN, NAN, false, false, false, false};
SemaphoreHandle_t dataMutex = nullptr;
bool oledReady = false;

// ---------------- Utilitaires ----------------
float readAirflowM3h() {
  // ADC 0..4095 -> debit virtuel 100..1000 m3/h
  int adc = analogRead(AIRFLOW_PIN);
  adc = constrain(adc, 0, 4095);
  return 100.0f + ((float)adc / 4095.0f) * 900.0f;
}

float predictSetpoint(float tin, float tout, float rh, float airflow) {
  // L'ordre doit rester identique a celui de l'entrainement Python.
  const float features[4] = {tin, tout, rh, airflow};
  return thermoguard_predict(features);
}

bool copyTelemetry(TelemetryData &out) {
  if (dataMutex == nullptr) return false;
  if (xSemaphoreTake(dataMutex, pdMS_TO_TICKS(100)) != pdTRUE) return false;
  out = data;
  xSemaphoreGive(dataMutex);
  return true;
}

// ---------------- Evaluation Edge avec test_data.h ----------------
// Lancer depuis le Moniteur Serie en envoyant la lettre T.
// Les 1500 echantillons sont evalues localement sur l'ESP32.
void runEdgeTest() {
  Serial.println();
  Serial.println(F("========== TEST EDGE THERMOGUARD =========="));
  Serial.printf("Nombre d'echantillons: %u\n", (unsigned int)TEST_DATA_COUNT);

  double sumAbsError = 0.0;
  double sumSquaredError = 0.0;
  float minAbsError = 100000.0f;
  float maxAbsError = 0.0f;
  const uint32_t startUs = micros();

  for (uint16_t i = 0; i < TEST_DATA_COUNT; i++) {
    const ThermoGuardTestSample &s = TEST_DATA[i];
    const float x[4] = {
      s.temperature_interieure_C,
      s.temperature_exterieure_C,
      s.humidite_interieure_pct,
      s.debit_air_m3_h
    };
    const float predicted = thermoguard_predict(x);
    const float error = predicted - s.consigne_reference_C;
    const float absError = fabsf(error);

    sumAbsError += absError;
    sumSquaredError += (double)error * (double)error;
    if (absError < minAbsError) minAbsError = absError;
    if (absError > maxAbsError) maxAbsError = absError;

    if (i < 5) {
      Serial.printf("Ech. %u | cible=%.3f C | prediction=%.3f C | erreur=%.3f C\n",
                    (unsigned int)i, s.consigne_reference_C, predicted, error);
    }
  }

  const uint32_t elapsedUs = micros() - startUs;
  const float mae = (float)(sumAbsError / TEST_DATA_COUNT);
  const float rmse = sqrtf((float)(sumSquaredError / TEST_DATA_COUNT));
  const float avgInferenceUs = (float)elapsedUs / (float)TEST_DATA_COUNT;

  Serial.println(F("-------------- RESULTATS EDGE --------------"));
  Serial.printf("MAE                 : %.5f C\n", mae);
  Serial.printf("RMSE                : %.5f C\n", rmse);
  Serial.printf("Erreur absolue min  : %.5f C\n", minAbsError);
  Serial.printf("Erreur absolue max  : %.5f C\n", maxAbsError);
  Serial.printf("Temps total         : %.3f ms\n", elapsedUs / 1000.0f);
  Serial.printf("Latence moyenne     : %.2f us/echantillon\n", avgInferenceUs);
  Serial.println(F("Attention: cible synthetique de reference, pas optimum physique valide."));
  Serial.println(F("============================================"));
}

// ---------------- Tache 1 : lecture capteurs + inference ----------------
void TaskReadSensors(void* pv) {
  (void)pv;
  for (;;) {
    const float ti = dhtInside.readTemperature();
    const float hi = dhtInside.readHumidity();
    const float te = dhtOutside.readTemperature();
    const float airflow = readAirflowM3h();

    const bool ok = !isnan(ti) && !isnan(hi) && !isnan(te) &&
                    ti >= -40.0f && ti <= 80.0f &&
                    te >= -40.0f && te <= 80.0f &&
                    hi >= 0.0f && hi <= 100.0f;

    float setpoint = NAN;
    bool cooling = false;
    bool alarm = false;

    if (ok) {
      setpoint = predictSetpoint(ti, te, hi, airflow);
      // Regle de demonstration utilisant la consigne predite.
      cooling = ti > (setpoint + COOLING_MARGIN_C);
      // Alarme independante: seuils fixes de demonstration.
      alarm = (ti >= ALARM_TEMP_C) || (hi >= ALARM_HUMIDITY_PCT);
    }

    if (dataMutex != nullptr &&
        xSemaphoreTake(dataMutex, pdMS_TO_TICKS(100)) == pdTRUE) {
      data.tempInside = ti;
      data.tempOutside = te;
      data.humidityInside = hi;
      data.airflowM3h = airflow;
      data.predictedSetpoint = setpoint;
      data.sensorOk = ok;
      data.cooling = cooling;
      data.alarm = alarm;
      xSemaphoreGive(dataMutex);
    }

    vTaskDelay(pdMS_TO_TICKS(2500)); // Intervalle prudent pour DHT22
  }
}

// ---------------- Tache 2 : OLED + LEDs ----------------
void TaskDisplay(void* pv) {
  (void)pv;
  for (;;) {
    TelemetryData d;
    if (copyTelemetry(d)) {
      digitalWrite(PIN_COOLING, d.sensorOk && d.cooling ? HIGH : LOW);
      digitalWrite(PIN_ALARM, d.sensorOk && d.alarm ? HIGH : LOW);

      if (oledReady) {
        display.clearDisplay();
        display.setTextColor(SSD1306_WHITE);
        display.setTextSize(1);
        display.setCursor(0, 0);
        display.println(F("ThermoGuard AIoT"));
        display.drawLine(0, 10, 127, 10, SSD1306_WHITE);

        if (d.sensorOk) {
          display.setCursor(0, 12);
          display.print(F("Tin: ")); display.print(d.tempInside, 1); display.println(F(" C"));
          display.setCursor(0, 22);
          display.print(F("Tout: ")); display.print(d.tempOutside, 1); display.println(F(" C"));
          display.setCursor(0, 32);
          display.print(F("RH: ")); display.print(d.humidityInside, 1); display.println(F(" %"));
          display.setCursor(0, 42);
          display.print(F("Air*: ")); display.print(d.airflowM3h, 0); display.println(F(" m3/h"));
          display.setCursor(0, 52);
          display.print(F("Consigne IA: ")); display.print(d.predictedSetpoint, 1); display.println(F("C"));
        } else {
          display.setCursor(0, 25);
          display.println(F("Erreur lecture DHT22"));
          display.setCursor(0, 38);
          display.println(F("Verifier GPIO 4/15"));
        }
        display.display();
      }

      Serial.printf("[EDGE] Tin=%.1f C | Tout=%.1f C | RH=%.1f %% | Air*=%.0f m3/h | Consigne=%.2f C | Cooling=%s | Alarm=%s | MQTT=%s\n",
        d.tempInside, d.tempOutside, d.humidityInside, d.airflowM3h,
        d.predictedSetpoint,
        d.cooling ? "ON" : "OFF",
        d.alarm ? "ON" : "OFF",
        d.mqttConnected ? "ONLINE" : "OFFLINE");
    }
    vTaskDelay(pdMS_TO_TICKS(1000));
  }
}

// ---------------- Tache 3 : Wi-Fi / MQTT ----------------
void TaskMqtt(void* pv) {
  (void)pv;
  WiFi.mode(WIFI_STA);
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  mqttClient.setServer(MQTT_BROKER, MQTT_PORT);
  mqttClient.setBufferSize(384);

  for (;;) {
    bool connected = false;
    if (WiFi.status() == WL_CONNECTED) {
      if (!mqttClient.connected()) {
        const String clientId = "ThermoGuard-ESP32-" +
                                String((uint32_t)ESP.getEfuseMac(), HEX);
        connected = mqttClient.connect(clientId.c_str());
      } else {
        connected = true;
      }

      if (connected) {
        mqttClient.loop();
        TelemetryData d;
        if (copyTelemetry(d) && d.sensorOk) {
         
char payload[320];

snprintf(payload, sizeof(payload),
  "{\"temp_room_c\":%.2f,\"temp_cell_c\":%.2f,"
  "\"rh_pct\":%.2f,\"airflow_m3h\":%.1f,"
  "\"predicted_setpoint\":%.2f,\"cooling\":%s,\"alarm\":%s}",
  d.tempInside,
  d.tempOutside,
  d.humidityInside,
  d.airflowM3h,
  d.predictedSetpoint,
  d.cooling ? "true" : "false",
  d.alarm ? "true" : "false"
);

// Envoyer une seule fois
bool published = mqttClient.publish(MQTT_TOPIC, payload);

Serial.printf("[MQTT] Publish: %s | Payload: %s\n",
              published ? "OK" : "FAILED", payload);

        }
      }
    }

    if (dataMutex != nullptr &&
        xSemaphoreTake(dataMutex, pdMS_TO_TICKS(100)) == pdTRUE) {
      data.mqttConnected = connected;
      xSemaphoreGive(dataMutex);
    }
    vTaskDelay(pdMS_TO_TICKS(3000));
  }
}

// ---------------- Arduino setup / loop ----------------
void setup() {
  Serial.begin(115200);
  delay(200);
  Serial.println();
  Serial.println(F("Boot ThermoGuard AIoT - ESP32 Edge"));
  Serial.println(F("Envoyer T dans le Moniteur Serie pour evaluer test_data.h"));

  analogReadResolution(12);
  pinMode(PIN_COOLING, OUTPUT);
  pinMode(PIN_ALARM, OUTPUT);
  digitalWrite(PIN_COOLING, LOW);
  digitalWrite(PIN_ALARM, LOW);

  dhtInside.begin();
  dhtOutside.begin();
  delay(2000);

  Wire.begin(21, 22);
  oledReady = display.begin(SSD1306_SWITCHCAPVCC, 0x3C);
  if (!oledReady) {
    Serial.println(F("ERREUR: OLED SSD1306 non initialise"));
  } else {
    display.clearDisplay();
    display.setTextSize(1);
    display.setTextColor(SSD1306_WHITE);
    display.setCursor(0, 25);
    display.println(F("ThermoGuard Boot..."));
    display.display();
  }

  dataMutex = xSemaphoreCreateMutex();
  if (dataMutex == nullptr) {
    Serial.println(F("ERREUR: creation Mutex"));
    while (true) delay(1000);
  }

  xTaskCreatePinnedToCore(TaskReadSensors, "ReadSensors", 4096, nullptr, 2, nullptr, 1);
  xTaskCreatePinnedToCore(TaskDisplay, "Display", 4096, nullptr, 1, nullptr, 1);
  xTaskCreatePinnedToCore(TaskMqtt, "MQTT", 6144, nullptr, 1, nullptr, 0);
}

void loop() {
  // Moniteur Serie: envoyer T pour lancer l'evaluation locale des 1500 lignes.
  if (Serial.available() > 0) {
    const char command = (char)Serial.read();
    if (command == 'T' || command == 't') {
      runEdgeTest();
    }
  }
  vTaskDelay(pdMS_TO_TICKS(50));
}
