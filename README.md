# Smart Fridge ESP32 Firmware

Complete Arduino firmware for ESP32 to control a fridge relay and monitor temperature via Firebase.

---

## 📦 Components Needed

| Component | Quantity | Approx. Price | Purpose |
|-----------|----------|---------------|---------|
| ESP32 DevKit | 1 | $6-10 | Main microcontroller |
| 5V Relay Module | 1 | $2-5 | Controls fridge power |
| DHT22 Sensor | 1 | $5-8 | Temperature & humidity |
| Jumper Wires | 10+ | $2 | Connections |
| Breadboard | 1 | $3 | Prototyping (optional) |
| Micro USB Cable | 1 | $3 | Power & programming |

**Alternative Sensor:** DS18B20 waterproof ($3-5) - temperature only, better for fridges

**Total Cost:** ~$20-30

---

## 🔌 Wiring Diagram

### DHT22 Configuration

```
ESP32                DHT22 Sensor
=====                ============
3.3V    ---------->  VCC (Pin 1)
GPIO 4  ---------->  DATA (Pin 2)
GND     ---------->  GND (Pin 4)

Note: Add a 10kΩ pull-up resistor between VCC and DATA
```

### Relay Module Configuration

```
ESP32                Relay Module
=====                ============
GPIO 2  ---------->  IN (Signal)
5V      ---------->  VCC
GND     ---------->  GND

Relay Module         Fridge/Fan
============         ==========
COM     ---------->  AC Live Wire (from wall)
NO      ---------->  Fridge Power Input
```

### Complete Wiring

```
                    ┌─────────────┐
                    │   ESP32     │
                    │             │
    ┌───────────────┤ GPIO 2      │
    │               │ GPIO 4      ├──────────┐
    │               │ 3.3V        ├────┐     │
    │               │ 5V          ├──┐ │     │
    │               │ GND         ├┐ │ │     │
    │               └─────────────┘│ │ │     │
    │                              │ │ │     │
    │  ┌───────────────────────────┘ │ │     │
    │  │  ┌──────────────────────────┘ │     │
    │  │  │  ┌─────────────────────────┘     │
    │  │  │  │                               │
    ▼  ▼  ▼  ▼                               ▼
┌─────────────┐                      ┌──────────────┐
│ Relay Module│                      │   DHT22      │
│             │                      │              │
│ IN   VCC GND│                      │ VCC DATA GND │
└─────────────┘                      └──────────────┘
      │
      │ Controls
      ▼
┌─────────────┐
│ Fridge/Fan  │
│ Power       │
└─────────────┘
```

---

## ⚠️ Safety Warning

> **DANGER: HIGH VOLTAGE**
> 
> The relay controls mains electricity (110V/220V). Improper wiring can cause:
> - Electric shock
> - Fire hazard
> - Equipment damage
> 
> **Recommendations:**
> 1. Test with a low-voltage device (12V fan) first
> 2. Use a qualified electrician for mains wiring
> 3. Ensure relay is rated for your voltage/current
> 4. Never work on live circuits

---

## 📚 Required Libraries

Install these libraries via Arduino IDE Library Manager:

1. **Firebase ESP Client** by Mobizt
   - `Sketch > Include Library > Manage Libraries`
   - Search: "Firebase ESP Client"
   - Install version 4.x or later

2. **DHT sensor library** by Adafruit (if using DHT22)
   - Search: "DHT sensor library"
   - Also install: "Adafruit Unified Sensor"

3. **DallasTemperature** (if using DS18B20)
   - Search: "DallasTemperature"
   - Also install: "OneWire"

---

## 🔧 Setup Instructions

### Step 1: Configure WiFi and Firebase

1. Open `config.h`
2. Replace these values:
   ```cpp
   #define WIFI_SSID "YourWiFiName"
   #define WIFI_PASSWORD "YourWiFiPassword"
   #define API_KEY "Your-Firebase-API-Key"
   #define DATABASE_URL "https://your-project.firebaseio.com/"
   ```

### Step 2: Get Firebase Credentials

**API Key:**
1. Go to [Firebase Console](https://console.firebase.google.com/)
2. Select your project
3. Click ⚙️ (Settings) > Project Settings
4. Under "Web API Key", copy the key

**Database URL:**
1. In Firebase Console, go to **Realtime Database**
2. Copy the URL at the top (e.g., `https://smart-fridge-abc123-default-rtdb.firebaseio.com/`)

### Step 3: Choose Your Sensor

In `smart_fridge_esp32.ino`, uncomment the sensor you're using:

```cpp
#define USE_DHT22  // For DHT22 sensor
// #define USE_DS18B20  // For DS18B20 sensor
```

### Step 4: Upload to ESP32

1. Connect ESP32 to your computer via USB
2. In Arduino IDE:
   - Select **Board**: "ESP32 Dev Module"
   - Select **Port**: (your ESP32's port)
3. Click **Upload** (→ button)

### Step 5: Monitor Serial Output

1. Open **Tools > Serial Monitor**
2. Set baud rate to **115200**
3. You should see:
   ```
   === Smart Fridge ESP32 Starting ===
   Connecting to WiFi: YourWiFiName
   ✓ WiFi Connected!
   ✓ Firebase authentication successful
   ✓ Firebase stream started
   Initial power state: OFF
   ```

---

## 🧪 Testing

### Test 1: WiFi Connection
- Serial Monitor should show "WiFi Connected!" with an IP address
- If it fails, check SSID and password in `config.h`

### Test 2: Firebase Connection
- Should show "Firebase authentication successful"
- If it fails, verify API_KEY and DATABASE_URL

### Test 3: Relay Control
1. Open your Flutter app
2. Tap the power button
3. ESP32 Serial Monitor should show: "RELAY: ON (COOLING)"
4. You should hear the relay click

### Test 4: Temperature Reading
- Every 10 seconds, Serial Monitor shows: "Temperature: 25.3°C"
- Check Flutter app to see if temperature updates

---

## 🐛 Troubleshooting

### WiFi Won't Connect
- Verify SSID and password (case-sensitive)
- Check if ESP32 is in range
- Try 2.4GHz WiFi (ESP32 doesn't support 5GHz)

### Firebase Authentication Failed
- Check API_KEY is correct (no extra spaces)
- Ensure DATABASE_URL ends with `/`
- Verify Firebase project is active

### Relay Doesn't Click
- Check wiring: GPIO 2 → Relay IN
- Verify relay power: 5V and GND connected
- Test with LED: Replace relay with LED to see if GPIO toggles

### Temperature Shows NaN
- **DHT22**: Check pull-up resistor (10kΩ)
- **DS18B20**: Verify OneWire library is installed
- Check sensor wiring and power

### Stream Timeout Errors
- Check internet connection
- Verify Firebase Database URL is correct
- Ensure Firebase Realtime Database is created (not Firestore)

---

## 📊 Firebase Database Structure

The ESP32 expects this structure:

```json
{
  "fridge": {
    "power": false,
    "temperature": 25.0
  }
}
```

**Create this manually in Firebase Console:**
1. Go to Realtime Database
2. Click **+** to add child
3. Name: `fridge`
4. Add children: `power` (boolean: false), `temperature` (number: 25)

---

## 🔄 How It Works

1. **ESP32 boots** → Connects to WiFi → Authenticates with Firebase
2. **Starts listening** to `/fridge/power` path (real-time stream)
3. **When app toggles power:**
   - Firebase updates `/fridge/power` to `true`
   - ESP32 receives update instantly
   - GPIO 2 goes HIGH → Relay clicks → Fridge turns ON
4. **Every 10 seconds:**
   - ESP32 reads temperature sensor
   - Uploads value to `/fridge/temperature`
   - App displays updated temperature

---

## 📝 Pin Customization

To change pins, edit `config.h`:

```cpp
#define RELAY_PIN 2           // Change to any GPIO (e.g., 5, 18, 19)
#define TEMP_SENSOR_PIN 4     // Change to any GPIO
```

**Safe GPIO pins on ESP32:**
- GPIO 2, 4, 5, 12-19, 21-23, 25-27, 32-33

**Avoid:**
- GPIO 0, 6-11 (boot/flash pins)
- GPIO 34-39 (input only, no pull-up)

---

## 🚀 Next Steps

1. **Test with a fan** before connecting to actual fridge
2. **Add error handling** for sensor failures
3. **Implement OTA updates** for wireless firmware updates
4. **Add more sensors** (door switch, light sensor)
5. **Create alerts** (temperature too high notification)

---

## 📞 Support

If you encounter issues:
1. Check Serial Monitor output
2. Verify all wiring connections
3. Ensure Firebase database structure is correct
4. Test each component individually

**Common fixes solve 90% of issues:**
- Restart ESP32
- Re-upload firmware
- Check Firebase rules (set to public for testing)

---

**Project Status:** ✅ Production Ready

**Last Updated:** December 2025
# smartFridgeHardware
