/*
 * Smart Fridge ESP32 - Simplified Wokwi Test Version
 *
 * This is a simplified version to test the hardware in Wokwi simulation
 * WITHOUT Firebase - just testing DHT22 sensor and relay control
 *
 * Once this works, we'll add Firebase back in.
 */

#include <DHT.h>
#include <WiFi.h>

// WiFi credentials
#define WIFI_SSID "Wokwi-GUEST"
#define WIFI_PASSWORD ""

// Pin definitions
#define RELAY_PIN 5
#define TEMP_SENSOR_PIN 4
#define LED_PIN 2

// DHT sensor setup
DHT dht(TEMP_SENSOR_PIN, DHT22);

// State variables
bool relayState = false;
float currentTemperature = 0.0;
float currentHumidity = 0.0;
unsigned long lastTempUpdate = 0;
unsigned long lastRelayToggle = 0;
const unsigned long TEMP_UPDATE_INTERVAL = 5000;   // 5 seconds
const unsigned long RELAY_TOGGLE_INTERVAL = 15000; // 15 seconds (for testing)

void setup() {
  Serial.begin(115200);
  delay(100);

  Serial.println("\n\n=== Smart Fridge ESP32 - Simple Test ===");
  Serial.println("Testing hardware without Firebase");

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

  Serial.println("\n=== Setup Complete ===");
  Serial.println("The relay will toggle every 15 seconds for testing");
  Serial.println("Temperature will be read every 5 seconds\n");
}

void loop() {
  // Update temperature periodically
  if (millis() - lastTempUpdate >= TEMP_UPDATE_INTERVAL) {
    readTemperature();
    lastTempUpdate = millis();
  }

  // Toggle relay for testing (every 15 seconds)
  if (millis() - lastRelayToggle >= RELAY_TOGGLE_INTERVAL) {
    relayState = !relayState;
    controlRelay(relayState);
    lastRelayToggle = millis();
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
    Serial.println("Continuing without WiFi...");
  }
}

void readTemperature() {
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
}

void controlRelay(bool state) {
  digitalWrite(RELAY_PIN, state ? HIGH : LOW);

  Serial.println("\n=================================");
  Serial.printf("🔌 RELAY: %s\n", state ? "ON (COOLING)" : "OFF");
  Serial.println("=================================\n");
}
