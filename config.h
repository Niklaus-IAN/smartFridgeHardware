/*
 * Configuration file for Smart Fridge ESP32
 *
 * IMPORTANT: Fill in your credentials before uploading!
 */

#ifndef CONFIG_H
#define CONFIG_H

// ============================================
// WiFi Credentials
// ============================================
#define WIFI_SSID "YOUR_WIFI_SSID"         // Replace with your WiFi name
#define WIFI_PASSWORD "YOUR_WIFI_PASSWORD" // Replace with your WiFi password

// ============================================
// Firebase Credentials
// ============================================
// Get these from Firebase Console > Project Settings > General
#define API_KEY "YOUR_FIREBASE_API_KEY"

// Get this from Firebase Console > Realtime Database
// Format: https://your-project-id-default-rtdb.firebaseio.com/
#define DATABASE_URL "YOUR_DATABASE_URL"

// ============================================
// GPIO Pin Configuration
// ============================================
#define RELAY_PIN 2         // GPIO pin connected to relay (default: GPIO 2)
#define TEMP_SENSOR_PIN 4   // GPIO pin for temperature sensor (default: GPIO 4)
#define LED_PIN LED_BUILTIN // Built-in LED for status indication

// ============================================
// Example Configuration (DELETE THIS AFTER FILLING ABOVE)
// ============================================
/*
 * EXAMPLE - Replace with your actual values:
 *
 * #define WIFI_SSID "MyHomeWiFi"
 * #define WIFI_PASSWORD "MySecurePassword123"
 * #define API_KEY "AIzaSyAbCdEfGhIjKlMnOpQrStUvWxYz1234567"
 * #define DATABASE_URL
 * "https://smart-fridge-12345-default-rtdb.firebaseio.com/"
 */

#endif
