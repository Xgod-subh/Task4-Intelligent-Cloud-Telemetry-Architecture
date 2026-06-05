#define BLYNK_TEMPLATE_ID "TMPL3sGPJCyAl"
#define BLYNK_TEMPLATE_NAME "Intelligent Cloud Telemetry Architecture"
#define BLYNK_AUTH_TOKEN "M5JY6q2h6LhmJrrXkNvABp0Nb-_pR2By"

#include <WiFi.h>
#include <BlynkSimpleEsp32.h>

char ssid[] = "Wokwi-GUEST";
char pass[] = "";

#define POT_PIN 34

// Thresholds
const float LOW_LIMIT = 1.0;
const float HIGH_LIMIT = 2.8;

// States
enum State {
  NORMAL,
  LOW_VOLTAGE,
  OVER_VOLTAGE
};

State currentState = NORMAL;
State previousState = NORMAL;

// Event Queue
String eventQueue[10];
float voltageQueue[10];
int queueCount = 0;

// Timers
unsigned long wifiCheckTimer = 0;
unsigned long rssiTimer = 0;

float readVoltage() {
  int adc = analogRead(POT_PIN);
  return (adc / 4095.0) * 3.3;
}

// ----------------------------
// Queue Functions
// ----------------------------

void addEvent(String eventName, float voltage) {

  if (queueCount < 10) {

    eventQueue[queueCount] = eventName;
    voltageQueue[queueCount] = voltage;
    queueCount++;
  }

  Blynk.virtualWrite(V5, queueCount);
}

void sendEvent(String eventName, float voltage) {

  Blynk.virtualWrite(V0, eventName);
  Blynk.virtualWrite(V1, voltage);
  Blynk.virtualWrite(V2, eventName);

  Serial.print("EVENT: ");
  Serial.print(eventName);
  Serial.print(" Voltage: ");
  Serial.println(voltage);
}

void syncQueue() {

  if (!Blynk.connected()) return;

  while (queueCount > 0) {

    sendEvent(eventQueue[0], voltageQueue[0]);

    for (int i = 0; i < queueCount - 1; i++) {

      eventQueue[i] = eventQueue[i + 1];
      voltageQueue[i] = voltageQueue[i + 1];
    }

    queueCount--;
  }

  Blynk.virtualWrite(V5, queueCount);
}

// ----------------------------
// WiFi Status
// ----------------------------

void updateWiFiStatus() {

  if (WiFi.status() == WL_CONNECTED) {

    Blynk.virtualWrite(V3, "CONNECTED");

  } else {

    Blynk.virtualWrite(V3, "DISCONNECTED");
  }
}

// ----------------------------
// Setup
// ----------------------------

void setup() {

  Serial.begin(115200);

  Blynk.begin(BLYNK_AUTH_TOKEN, ssid, pass);

  Serial.println("Telemetry System Started");
}

// ----------------------------
// Main Loop
// ----------------------------

void loop() {

  Blynk.run();

  float voltage = readVoltage();

  // Determine State

  if (voltage < LOW_LIMIT) {

    currentState = LOW_VOLTAGE;
  }

  else if (voltage > HIGH_LIMIT) {

    currentState = OVER_VOLTAGE;
  }

  else {

    currentState = NORMAL;
  }

  // State Change Detection

  if (currentState != previousState) {

    String eventName = "";

    if (currentState == LOW_VOLTAGE)
      eventName = "LOW_VOLTAGE";

    else if (currentState == OVER_VOLTAGE)
      eventName = "OVER_VOLTAGE";

    else if (currentState == NORMAL)
      eventName = "RECOVERY";

    // Connected → send immediately
    if (Blynk.connected()) {

      sendEvent(eventName, voltage);

    } else {

      addEvent(eventName, voltage);
    }

    previousState = currentState;
  }

  // WiFi Reconnect Handling

  if (millis() - wifiCheckTimer > 5000) {

    wifiCheckTimer = millis();

    updateWiFiStatus();

    if (Blynk.connected()) {

      syncQueue();
    }
  }

  // RSSI Monitoring

  if (millis() - rssiTimer > 10000) {

    rssiTimer = millis();

    if (WiFi.status() == WL_CONNECTED) {

      int rssi = WiFi.RSSI();

      Blynk.virtualWrite(V4, rssi);
    }
  }
}