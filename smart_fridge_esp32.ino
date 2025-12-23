/*
 * Smart Fridge ESP32 Firmware
 * 
 * This code connects an ESP32 to Firebase Realtime Database
 * to control a relay (fridge compressor) and monitor temperature.
 * 
 * Hardware Requirements:
 * - ESP32 Development Board
 * - Relay Module (5V or 3.3V compatible)
 * - DHT22 Temperature/Humidity Sensor OR DS18B20 Temperature Sensor
 * - Jumper wires
 * 
 * Author: Smart Fridge IoT Project
 * Date: December 2025
 */

#include <WiFi.h>
#include <Firebase_ESP_Client.h>
#include "addons/TokenHelper.h"
#include "addons/RTDBHelper.h"
#include "config.h"

// Uncomment the sensor you're using
#define USE_DHT22  // DHT22 sensor (temperature + humidity)
// #define USE_DS18B20  // DS18B20 sensor (temperature only, waterproof)

#ifdef USE_DHT22
  #include <DHT.h>
  DHT dht(TEMP_SENSOR_PIN, DHT22);
#endif

#ifdef USE_DS18B20
  #include <OneWire.h>
  #include <DallasTemperature.h>
  OneWire oneWire(TEMP_SENSOR_PIN);
  DallasTemperature sensors(&oneWire);
#endif

// Firebase objects
FirebaseData fbdo;
FirebaseAuth auth;
FirebaseConfig config;

// State variables
bool powerState = false;
float currentTemperature = 0.0;
unsigned long lastTempUpdate = 0;
const unsigned long TEMP_UPDATE_INTERVAL = 10000; // 10 seconds
bool signupOK = false;

// Function prototypes
void setupWiFi();
void setupFirebase();
void streamCallback(FirebaseStream data);
void streamTimeoutCallback(bool timeout);
void updateTemperature();
void controlRelay(bool state);

void setup() {
  Serial.begin(115200);
  Serial.println("\n\n=== Smart Fridge ESP32 Starting ===");
  
  // Initialize GPIO pins
  pinMode(RELAY_PIN, OUTPUT);
  pinMode(LED_PIN, OUTPUT);
  digitalWrite(RELAY_PIN, LOW);  // Relay OFF initially
  digitalWrite(LED_PIN, LOW);
  
  // Initialize temperature sensor
  #ifdef USE_DHT22
    dht.begin();
    Serial.println("DHT22 sensor initialized");
  #endif
  
  #ifdef USE_DS18B20
    sensors.begin();
    Serial.println("DS18B20 sensor initialized");
  #endif
  
  // Connect to WiFi
  setupWiFi();
  
  // Setup Firebase
  setupFirebase();
  
  Serial.println("Setup complete!");
}

void loop() {
  // Update temperature periodically
  if (millis() - lastTempUpdate >= TEMP_UPDATE_INTERVAL) {
    updateTemperature();
    lastTempUpdate = millis();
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
    Serial.println("Please check your credentials in config.h");
  }
}

void setupFirebase() {
  Serial.println("\nConfiguring Firebase...");
  
  // Assign the API key
  config.api_key = API_KEY;
  
  // Assign the Realtime Database URL
  config.database_url = DATABASE_URL;
  
  // Sign up (anonymous authentication)
  if (Firebase.signUp(&config, &auth, "", "")) {
    Serial.println("✓ Firebase authentication successful");
    signupOK = true;
  } else {
    Serial.printf("✗ Firebase authentication failed: %s\n", config.signer.signupError.message.c_str());
  }
  
  // Assign the callback function for token generation
  config.token_status_callback = tokenStatusCallback;
  
  Firebase.begin(&config, &auth);
  Firebase.reconnectWiFi(true);
  
  // Start streaming the power state
  if (!Firebase.RTDB.beginStream(&fbdo, "/fridge/power")) {
    Serial.printf("Stream begin error: %s\n", fbdo.errorReason().c_str());
  } else {
    Serial.println("✓ Firebase stream started");
    Firebase.RTDB.setStreamCallback(&fbdo, streamCallback, streamTimeoutCallback);
  }
  
  // Read initial power state
  if (Firebase.RTDB.getBool(&fbdo, "/fridge/power")) {
    if (fbdo.dataType() == "boolean") {
      powerState = fbdo.boolData();
      controlRelay(powerState);
      Serial.printf("Initial power state: %s\n", powerState ? "ON" : "OFF");
    }
  }
}

void streamCallback(FirebaseStream data) {
  Serial.println("\n=== Firebase Stream Update ===");
  Serial.printf("Path: %s\n", data.dataPath().c_str());
  Serial.printf("Type: %s\n", data.dataType().c_str());
  
  if (data.dataType() == "boolean") {
    bool newPowerState = data.boolData();
    Serial.printf("New power state: %s\n", newPowerState ? "ON" : "OFF");
    
    if (newPowerState != powerState) {
      powerState = newPowerState;
      controlRelay(powerState);
    }
  }
}

void streamTimeoutCallback(bool timeout) {
  if (timeout) {
    Serial.println("Stream timeout, resuming...");
  }
  
  if (!fbdo.httpConnected()) {
    Serial.printf("Error: %s\n", fbdo.errorReason().c_str());
  }
}

void updateTemperature() {
  float temp = 0.0;
  
  #ifdef USE_DHT22
    temp = dht.readTemperature();
    float humidity = dht.readHumidity();
    
    if (isnan(temp) || isnan(humidity)) {
      Serial.println("Failed to read from DHT sensor!");
      return;
    }
    
    Serial.printf("Temperature: %.1f°C, Humidity: %.1f%%\n", temp, humidity);
  #endif
  
  #ifdef USE_DS18B20
    sensors.requestTemperatures();
    temp = sensors.getTempCByIndex(0);
    
    if (temp == DEVICE_DISCONNECTED_C) {
      Serial.println("Failed to read from DS18B20 sensor!");
      return;
    }
    
    Serial.printf("Temperature: %.1f°C\n", temp);
  #endif
  
  currentTemperature = temp;
  
  // Upload to Firebase
  if (Firebase.ready() && signupOK) {
    if (Firebase.RTDB.setFloat(&fbdo, "/fridge/temperature", currentTemperature)) {
      Serial.println("✓ Temperature u1ploaded to Firebase");
    } else {
      Serial.printf("✗ Temperature upload failed: %s\n", fbdo.errorReason().c_str());
    }
  }
}

void controlRelay(bool state) {
  digitalWrite(RELAY_PIN, state ? HIGH : LOW);
  digitalWrite(LED_PIN, state ? HIGH : LOW);
  
  Serial.println("=================================");
  Serial.printf("🔌 RELAY: %s\n", state ? "ON (COOLING)" : "OFF");
  Serial.println("=================================");
}
