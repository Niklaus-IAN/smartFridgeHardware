/*
 * Smart Fridge ESP32 - Wokwi Web Version with Firebase
 *
 * This version works on wokwi.com and connects to Firebase
 * Use this to test the full integration with your Flutter app
 */

#include <ArduinoJson.h>
#include <DHT.h>
#include <HTTPClient.h>
#include <WiFi.h>

// WiFi credentials
#define WIFI_SSID "Wokwi-GUEST"
#define WIFI_PASSWORD ""

// Firebase credentials
#define FIREBASE_HOST "smartfridgeapp-94e85-default-rtdb.firebaseio.com"
#define FIREBASE_AUTH "AIzaSyBZAiQNIiLE4HnTuVhY2P7EIER1jO_kB58"

// Pin definitions
#define RELAY_PIN 5
#define TEMP_SENSOR_PIN 4
#define LED_PIN 2

// DHT sensor setup
DHT dht(TEMP_SENSOR_PIN, DHT22);

// State variables
bool powerState = false;
float currentTemperature = 0.0;
float currentHumidity = 0.0;
unsigned long lastTempUpdate = 0;
unsigned long lastPowerCheck = 0;
const unsigned long TEMP_UPDATE_INTERVAL = 10000; // 10 seconds
const unsigned long POWER_CHECK_INTERVAL = 3000;  // 3 seconds

void setup() {
  Serial.begin(115200);
  delay(100);

  Serial.println("\n\n=== Smart Fridge ESP32 with Firebase ===");

  // Initialize GPIO pins
  pinMode(RELAY_PIN, OUTPUT);
  pinMode(LED_PIN, OUTPUT);
  digitalWrite(RELAY_PIN, LOW);
  digitalWrite(LED_PIN, LOW);

  Serial.println("✓ GPIO pins initialized");

  // Initialize DHT22 sensor
  dht.begin();
  Serial.println("✓ DHT22 sensor initialized");

  // Connect to WiFi
  setupWiFi();

  // Initialize Firebase
  if (WiFi.status() == WL_CONNECTED) {
    initializeFirebase();
  }

  Serial.println("\n=== Setup Complete ===\n");
}

void loop() {
  // Update temperature periodically
  if (millis() - lastTempUpdate >= TEMP_UPDATE_INTERVAL) {
    readAndUploadTemperature();
    lastTempUpdate = millis();
  }

  // Check power state from Firebase
  if (millis() - lastPowerCheck >= POWER_CHECK_INTERVAL) {
    checkPowerState();
    lastPowerCheck = millis();
  }

  // Blink LED to show we're alive
  static unsigned long lastBlink = 0;
  if (millis() - lastBlink >= 1000) {
    digitalWrite(LED_PIN, !digitalRead(LED_PIN));
    lastBlink = millis();
  }
}

void setupWiFi() {
  Serial.print("Connecting to WiFi: ");
  Serial.println(WIFI_SSID);

  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);

  int attempts = 0;
  while (WiFi.status() != WL_CONNECTED && attempts < 20) {
    delay(500);
    Serial.print(".");
    attempts++;
  }

  if (WiFi.status() == WL_CONNECTED) {
    Serial.println("\n✓ WiFi Connected!");
    Serial.print("IP Address: ");
    Serial.println(WiFi.localIP());
  } else {
    Serial.println("\n✗ WiFi Connection Failed!");
  }
}

void initializeFirebase() {
  Serial.println("\nInitializing Firebase connection...");

  // Set initial power state to false
  String url = "https://" + String(FIREBASE_HOST) +
               "/fridge/power.json?auth=" + String(FIREBASE_AUTH);

  HTTPClient http;
  http.begin(url);
  http.addHeader("Content-Type", "application/json");

  int httpCode = http.PUT("false");

  if (httpCode > 0) {
    Serial.println("✓ Firebase initialized successfully");
    Serial.printf("Response code: %d\n", httpCode);
  } else {
    Serial.println("✗ Firebase initialization failed");
    Serial.printf("Error: %s\n", http.errorToString(httpCode).c_str());
  }

  http.end();
}

void readAndUploadTemperature() {
  float temp = dht.readTemperature();
  float humidity = dht.readHumidity();

  if (isnan(temp) || isnan(humidity)) {
    Serial.println("✗ Failed to read from DHT sensor!");
    return;
  }

  currentTemperature = temp;
  currentHumidity = humidity;

  Serial.println("\n--- Sensor Reading ---");
  Serial.printf("Temperature: %.1f°C\n", temp);
  Serial.printf("Humidity: %.1f%%\n", humidity);
  Serial.println("---------------------");

  // Upload to Firebase
  if (WiFi.status() == WL_CONNECTED) {
    uploadToFirebase("temperature", temp);
    uploadToFirebase("humidity", humidity);
  }
}

void uploadToFirebase(String path, float value) {
  String url = "https://" + String(FIREBASE_HOST) + "/fridge/" + path +
               ".json?auth=" + String(FIREBASE_AUTH);

  HTTPClient http;
  http.begin(url);
  http.addHeader("Content-Type", "application/json");

  int httpCode = http.PUT(String(value));

  if (httpCode > 0) {
    Serial.printf("✓ %s uploaded to Firebase\n", path.c_str());
  } else {
    Serial.printf("✗ %s upload failed: %s\n", path.c_str(),
                  http.errorToString(httpCode).c_str());
  }

  http.end();
}

void checkPowerState() {
  if (WiFi.status() != WL_CONNECTED)
    return;

  String url = "https://" + String(FIREBASE_HOST) +
               "/fridge/power.json?auth=" + String(FIREBASE_AUTH);

  HTTPClient http;
  http.begin(url);

  int httpCode = http.GET();

  if (httpCode > 0) {
    String payload = http.getString();
    bool newPowerState = (payload == "true");

    if (newPowerState != powerState) {
      Serial.println("\n=== Power State Changed ===");
      Serial.printf("Old: %s -> New: %s\n", powerState ? "ON" : "OFF",
                    newPowerState ? "ON" : "OFF");
      powerState = newPowerState;
      controlRelay(powerState);
    }
  }

  http.end();
}

void controlRelay(bool state) {
  digitalWrite(RELAY_PIN, state ? HIGH : LOW);

  Serial.println("\n=================================");
  Serial.printf("🔌 RELAY: %s\n", state ? "ON (COOLING)" : "OFF");
  Serial.println("=================================\n");
}
