#define BLYNK_TEMPLATE_ID "TMPL3P-N5QXOw"
#define BLYNK_TEMPLATE_NAME "SaveethaHackyyy"
// #define BLYNK_AUTH_TOKEN "KhPQQhunvv-3bZ-g4uBIdV5pGA2WOvkq"

#include <WiFi.h>
#include <BlynkSimpleEsp32.h>
#include "DHT.h"
#include <math.h>

// ===== BLYNK CREDENTIALS =====
char auth[] = "KhPQQhunvv-3bZ-g4uBIdV5pGA2WOvkq";
// char ssid[] = "YOUR_WIFI";
// char pass[] = "YOUR_PASSWORD";
char ssid[] = "Wokwi-GUEST";
char pass[] = "";

// ===== DHT Sensors =====
#define DHTPIN_PRODUCT 4
#define DHTPIN_ENV 5
#define DHTTYPE DHT22

DHT dht_product(DHTPIN_PRODUCT, DHTTYPE);
DHT dht_env(DHTPIN_ENV, DHTTYPE);

// ===== LED PINS =====
#define LED_SAFE     18
#define LED_WARNING  19
#define LED_CRITICAL 21
#define LED_FAILURE  22

// ===== Temperature Settings =====
float T_set = 2.0;

float safeMargin  = 1.0;
float warnMargin  = 3.0;
float worstMargin = 6.0;

float upperSafe, lowerSafe;
float upperWorst, lowerWorst;

// ===== Timing =====
unsigned long lastRead = 0;
const int READ_INTERVAL = 10000;

// ===== Variables =====
float currentTemp = 0, prevTemp = 0;
float envTemp = 25;
float rate = 0;
float k = 0;

float t_upper = NAN;
float t_lower = NAN;
float t_left  = NAN;

String status = "SAFE";
String prevStatus = "";
String mode   = "NONE";
String action = "IDLE";

// ===== Smoothing =====
float alpha = 0.7;

// ===== LED FUNCTION =====
void updateLEDs(String status) {
  digitalWrite(LED_SAFE, LOW);
  digitalWrite(LED_WARNING, LOW);
  digitalWrite(LED_CRITICAL, LOW);
  digitalWrite(LED_FAILURE, LOW);

  if (status == "SAFE") digitalWrite(LED_SAFE, HIGH);
  else if (status == "WARNING") digitalWrite(LED_WARNING, HIGH);
  else if (status == "CRITICAL") digitalWrite(LED_CRITICAL, HIGH);
  else if (status == "FAILURE") digitalWrite(LED_FAILURE, HIGH);
}

void setup() {
  Serial.begin(115200);

  Blynk.begin(auth, ssid, pass);

  dht_product.begin();
  dht_env.begin();

  pinMode(LED_SAFE, OUTPUT);
  pinMode(LED_WARNING, OUTPUT);
  pinMode(LED_CRITICAL, OUTPUT);
  pinMode(LED_FAILURE, OUTPUT);

  upperSafe  = T_set + safeMargin;
  lowerSafe  = T_set - safeMargin;
  upperWorst = T_set + worstMargin;
  lowerWorst = T_set - worstMargin;

  Serial.println("=== Smart Cold Chain System Started ===");
}

void loop() {
  Blynk.run();

  if (millis() - lastRead > READ_INTERVAL) {
    lastRead = millis();

    // ===== Read Sensors =====
    prevTemp = currentTemp;
    float rawTemp = dht_product.readTemperature();
    envTemp = dht_env.readTemperature();

    if (isnan(rawTemp) || isnan(envTemp)) {
      Serial.println("Sensor Error!");
      return;
    }

    // ===== Smoothing =====
    currentTemp = alpha * rawTemp + (1 - alpha) * prevTemp;

    // ===== Rate =====
    rate = (currentTemp - prevTemp) / (READ_INTERVAL / 1000.0);

    // ===== Immediate Failure =====
    if (currentTemp >= upperWorst || currentTemp <= lowerWorst) {
      status = "FAILURE";
      mode = "NONE";
      t_left = 0;
    }
    else {

      // ===== Calculate k =====
      float denom = (currentTemp - envTemp);
      float numer = (prevTemp - envTemp);

      if (denom != 0 && numer != 0) {
        k = (1.0 / (READ_INTERVAL / 1000.0)) * log(numer / denom);
      } else {
        k = 0;
      }

      // ===== Reset =====
      t_upper = NAN;
      t_lower = NAN;

      // ===== EXP MODEL =====
      if (abs(k) > 0.00001) {

        float r_upper = (currentTemp - envTemp) / (upperSafe - envTemp);
        float r_lower = (currentTemp - envTemp) / (lowerSafe - envTemp);

        if (r_upper > 1) {
          float t = (1.0 / k) * log(r_upper) / 60.0;
          if (t > 0) t_upper = t;
        }

        if (r_lower > 1) {
          float t = (1.0 / k) * log(r_lower) / 60.0;
          if (t > 0) t_lower = t;
        }

        mode = "EXP";
      }

      // ===== LINEAR =====
      if (isnan(t_upper) && isnan(t_lower)) {

        if (abs(rate) > 0.0001) {
          mode = "LIN";

          float t_up  = (upperSafe - currentTemp) / rate / 60.0;
          float t_low = (lowerSafe - currentTemp) / rate / 60.0;

          if (t_up > 0)  t_upper = t_up;
          if (t_low > 0) t_lower = t_low;
        }
        else {
          mode = "STABLE";
          t_left = INFINITY;
        }
      }

      // ===== Final t_left =====
      if (mode != "STABLE") {
        if (isnan(t_upper) && isnan(t_lower)) t_left = INFINITY;
        else if (isnan(t_upper)) t_left = t_lower;
        else if (isnan(t_lower)) t_left = t_upper;
        else t_left = min(t_upper, t_lower);
      }

      // ===== Clamp negative =====
      if (!isnan(t_left) && t_left < 0) {
        t_left = INFINITY;
      }

      // ===== Status =====
      if (mode == "STABLE") status = "SAFE";
      else if (t_left <= 10) status = "CRITICAL";
      else if (t_left <= 30) status = "WARNING";
      else status = "SAFE";
    }

    // ===== ACTION =====
    if (status == "CRITICAL" || status == "WARNING") {
      if (currentTemp > T_set) action = "COOLER ON";
      else action = "HEATER ON";
    }
    else if (status == "SAFE") action = "IDLE";
    else action = "EMERGENCY";

    // ===== LED =====
    updateLEDs(status);

    // ===== BLYNK SEND =====
    Blynk.virtualWrite(V0, currentTemp);
    Blynk.virtualWrite(V1, envTemp);

    if (isinf(t_left)) Blynk.virtualWrite(V2, -1);
    else Blynk.virtualWrite(V2, t_left);

    Blynk.virtualWrite(V3, status);
    Blynk.virtualWrite(V4, action);

    // ===== EVENTS (NO SPAM) =====
    if (status != prevStatus) {

      if (status == "CRITICAL") {
        Blynk.logEvent("critical_alert");
      }
      else if (status == "WARNING") {
        Blynk.logEvent("warning_alert");
      }
      else if (status == "FAILURE") {
        Blynk.logEvent("failure_alert");
      }

      prevStatus = status;
    }

    // ===== SERIAL =====
    Serial.print("Temp: "); Serial.print(currentTemp);
    Serial.print(" | Env: "); Serial.print(envTemp);

    Serial.print(" | Time Left: ");
    if (isinf(t_left)) Serial.print("INF");
    else Serial.print(t_left);

    Serial.print(" | Status: "); Serial.print(status);
    Serial.print(" | Action: "); Serial.println(action);
  }
}