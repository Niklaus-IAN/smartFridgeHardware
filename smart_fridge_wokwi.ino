/*
 * Smart Fridge ESP32 Firmware - Wokwi Compatible Version
 *
 * This code connects an ESP32 to Firebase Realtime Database
 * to control a relay (fridge compressor) and monitor temperature.
 *
 * Hardware Requirements:
 * - ESP32 Development Board
 * - Relay Module (5V or 3.3V compatible) - simulated with LED
 * - DHT22 Temperature/Humidity Sensor
 *
 * Author: Smart Fridge IoT Project
 * Date: December 2025
 */

#include <DHT.h>
#include <FirebaseESP32.h>
#include <WiFi.h>

// WiFi credentials - UPDATE THESE FOR YOUR NETWORK
#define WIFI_SSID "Wokwi-GUEST"
#define WIFI_PASSWORD ""

// Firebase credentials - Smart Fridge Project
// API Key from Firebase Console
#define API_KEY "AIzaSyBZAiQNIiLE4HnTuVhY2P7EIER1jO_kB58"
// Database URL from Firebase Realtime Database
#define DATABASE_URL "https://smartfridgeapp-94e85-default-rtdb.firebaseio.com"

// Pin definitions
#define RELAY_PIN 5
#define TEMP_SENSOR_PIN 4
#define LED_PIN 2

// DHT sensor setup
DHT dht(TEMP_SENSOR_PIN, DHT22);

// Firebase objects
FirebaseData firebaseData;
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
void updateTemperature();
void controlRelay(bool state);
void checkPowerState();

void setup() {
  Serial.begin(115200);
  Serial.println("\n\n=== Smart Fridge ESP32 Starting ===");

  // Initialize GPIO pins
  pinMode(RELAY_PIN, OUTPUT);
  pinMode(LED_PIN, OUTPUT);
  digitalWrite(RELAY_PIN, LOW); // Relay OFF initially
  digitalWrite(LED_PIN, LOW);

  // Initialize DHT22 sensor
  dht.begin();
  Serial.println("DHT22 sensor initialized");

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
    checkPowerState();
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
    Serial.printf("✗ Firebase authentication failed: %s\n",
                  config.signer.signupError.message.c_str());
  }

  // Initialize Firebase
  Firebase.begin(&config, &auth);
  Firebase.reconnectWiFi(true);

  Serial.println("✓ Firebase initialized");

  // Wait for Firebase to be ready
  delay(1000);

  // Set initial power state to false
  if (Firebase.ready() &&
      Firebase.setBool(firebaseData, "/fridge/power", false)) {
    Serial.println("✓ Firebase connected successfully");
  } else {
    Serial.println("✗ Firebase initial connection test failed");
    Serial.println("Reason: " + firebaseData.errorReason());
  }

  // Read initial power state
  if (Firebase.ready() && Firebase.getBool(firebaseData, "/fridge/power")) {
    powerState = firebaseData.boolData();
    controlRelay(powerState);
    Serial.printf("Initial power state: %s\n", powerState ? "ON" : "OFF");
  }
}

void checkPowerState() {
  // Check for power state changes from Firebase
  if (Firebase.ready() && signupOK) {
    if (Firebase.getBool(firebaseData, "/fridge/power")) {
      bool newPowerState = firebaseData.boolData();

      if (newPowerState != powerState) {
        Serial.println("\n=== Power State Changed ===");
        Serial.printf("Old: %s -> New: %s\n", powerState ? "ON" : "OFF",
                      newPowerState ? "ON" : "OFF");
        powerState = newPowerState;
        controlRelay(powerState);
      }
    } else {
      Serial.println("Failed to read power state from Firebase");
      Serial.println("Reason: " + firebaseData.errorReason());
    }
  }
}

void updateTemperature() {
  float temp = dht.readTemperature();
  float humidity = dht.readHumidity();

  if (isnan(temp) || isnan(humidity)) {
    Serial.println("Failed to read from DHT sensor!");
    return;
  }

  Serial.printf("Temperature: %.1f°C, Humidity: %.1f%%\n", temp, humidity);

  currentTemperature = temp;

  // Upload to Firebase
  if (Firebase.ready() && signupOK) {
    if (Firebase.setFloat(firebaseData, "/fridge/temperature",
                          currentTemperature)) {
      Serial.println("✓ Temperature uploaded to Firebase");
    } else {
      Serial.printf("✗ Temperature upload failed: %s\n",
                    firebaseData.errorReason().c_str());
    }

    // Upload humidity too
    if (Firebase.setFloat(firebaseData, "/fridge/humidity", humidity)) {
      Serial.println("✓ Humidity uploaded to Firebase");
    }
  }
}

void controlRelay(bool state) {
  digitalWrite(RELAY_PIN, state ? HIGH : LOW);

  Serial.println("=================================");
  Serial.printf("🔌 RELAY: %s\n", state ? "ON (COOLING)" : "OFF");
  Serial.println("=================================");
}
