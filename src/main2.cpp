/*
 * ============================================================================
 *  COAL MINE SAFETY MONITORING SYSTEM  -  ESP32-S3 N16R8
 *  EDUCATIONAL PROTOTYPE ONLY.
 *  This is NOT a certified safety device. Never use it in a real underground
 *  mine or in any explosive / flammable atmosphere.
 * ============================================================================
 *
 *  Sensors / outputs (GPIO numbers are fixed - do not change them)
 *  ---------------------------------------------------------------
 *   MQ-5 gas sensor   AO -> GPIO 4  (1k + 2k divider)   [raw value, uncalibrated]
 *                     DO -> GPIO 5  (1k + 2k divider)   [used for gas detection]
 *   HC-SR04           TRIG -> GPIO 10
 *                     ECHO -> GPIO 11 (1k + 2k divider)
 *   DHT11             DATA -> GPIO 7
 *   SSD1306 OLED I2C  SDA -> GPIO 8, SCL -> GPIO 9
 *   Buzzer module     I/O -> GPIO 12   (idle = HIGH, gas/temp/humidity beeps = plain
 *                                       ON/OFF, object heartbeat = PWM tone)
 *
 *  Alerts (priority 1 = highest)
 *  -----------------------------
 *   1. GAS DETECTED     -> 4 beeps
 *   2. TEMP WARNING     -> 3 beeps   (temperature > limit)
 *   3. HUMIDITY ALERT   -> 3 beeps   (humidity    > limit)
 *   4. OBJECT DETECTED  -> hospital-style HEARTBEAT beeps while the object is
 *                          inside the warning range (closer = faster).
 *                          Stops as soon as the object leaves the range.
 *
 *  Web dashboard
 *  -------------
 *   The ESP32 hosts the dashboard itself:
 *     http://<ESP32-IP>/             -> dashboard page (see dashboard_html.h)
 *     http://<ESP32-IP>/api/status   -> live JSON data
 *   The dashboard only DISPLAYS data. The buzzer is controlled only here.
 *
 *  Program structure (everything is non-blocking, no long delay() calls)
 *  ---------------------------------------------------------------------
 *   loop():  read sensors -> checkAlerts() -> updateBuzzer() -> updateOLED()
 *            -> handle web requests -> print serial status
 * ============================================================================
 */

#include <Arduino.h>
#include <Wire.h>
#include <WiFi.h>
#include <WebServer.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <DHT.h>

#include "dashboard_html.h"   // the web page (HTML + CSS + JavaScript) stored in flash

// ============================================================================
//  1. USER SETTINGS  (the part you may edit)
// ============================================================================

// ---------- Wi-Fi --------------------------------------------------------
const char *WIFI_SSID     = "YOUR_WIFI_SSID";       // <-- your router name
const char *WIFI_PASSWORD = "YOUR_WIFI_PASSWORD";   // <-- your router password
const unsigned long WIFI_CONNECT_TIMEOUT_MS = 15000UL;  // how long to try the router

// If the router connection fails, the ESP32 can create its OWN Wi-Fi network.
const bool  ENABLE_AP_FALLBACK = true;              // true = allow access-point mode
const bool FORCE_AP_MODE      = true;              // true = skip the router, always use AP
const char *AP_SSID            = "CoalMine-Monitor";  // name of the ESP32's own network
const char *AP_PASSWORD        = "SET_A_UNIQUE_PASSWORD"; // Replace locally before using AP mode; do not commit the real value.
const uint8_t AP_CHANNEL       = 1;                   // 2.4 GHz channel supported by all Wi-Fi clients
const uint8_t AP_MAX_CONNECTIONS = 4;
const IPAddress AP_IP(192, 168, 4, 1);
const IPAddress AP_GATEWAY(192, 168, 4, 1);
const IPAddress AP_SUBNET(255, 255, 255, 0);

// ---------- Alert limits -------------------------------------------------
const float OBJECT_LIMIT_CM     = 10.0f;   // object alert when distance <= this
const float TEMP_LIMIT_C        = 30.0f;   // temperature alert when temp  >  this
const float HUMIDITY_LIMIT_PCT  = 30.0f;   // humidity alert when humidity >  this

// ---------- MQ-5 digital output (DO) logic -------------------------------
// Most MQ-5 modules use an LM393 comparator: DO = LOW when gas is ABOVE the
// threshold you set with the blue potentiometer (the "DO" LED turns ON), and
// DO = HIGH when the air is clean.  So the default is LOW.
// If YOUR module behaves the opposite way, change this to HIGH.
const int GAS_DO_ACTIVE_LEVEL = LOW;

// MQ-5 heater needs time to warm up. During warm-up the DO pin is unreliable,
// so gas alerts are ignored. Set to 0 to disable warm-up.
const unsigned long GAS_WARMUP_MS = 20000UL;
// Number of consecutive 100 ms samples needed to confirm / clear a gas alert
// (prevents flickering when the gas level is right at the threshold).
const uint8_t GAS_CONFIRM_SAMPLES = 3;

// ---------- Buzzer timing ------------------------------------------------
const unsigned long BEEP_ON_MS     = 250UL;   // one beep: buzzer ON  time
const unsigned long BEEP_OFF_MS    = 250UL;   // one beep: buzzer OFF time
const unsigned long PATTERN_GAP_MS = 400UL;   // pause between two different patterns

// ---------- Object alert: hospital heartbeat sound -----------------------
const uint16_t OBJECT_MIN_BPM = 100;          // heart rate at the edge of the warning range
const uint16_t OBJECT_MAX_BPM = 180;          // heart rate when the object is very close
const unsigned long OBJECT_BEEP_DURATION_MS = 120UL;   // length of ONE heartbeat "beep"

// The heartbeat beep is made by sending a real frequency (PWM tone) to the
// buzzer pin. This is what makes it LOUD and clear instead of a weak "tick".
//   true  = send a tone (use this if you only heard weak "tick tick" before)
//   false = plain ON/OFF like before (use this ONLY if your buzzer has its own
//           built-in oscillator and the plain ON/OFF already sounds loud)
const bool     USE_TONE_FOR_HEARTBEAT = true;
// Tone pitch in Hz. Small piezo buzzers are loudest around 2000-3000 Hz.
//   ~1000 Hz = closest to the real hospital monitor pitch (quieter)
//   ~2000 Hz = good balance (default)
//   ~2700 Hz = usually the loudest for a small piezo
const uint16_t HEARTBEAT_TONE_HZ      = 2000;

// ============================================================================
//  2. FIXED HARDWARE PINS  (match your wiring - do not change)
// ============================================================================
const uint8_t PIN_MQ5_AO   = 4;    // analog output  (through divider)
const uint8_t PIN_MQ5_DO   = 5;    // digital output (through divider)
const uint8_t PIN_TRIG     = 10;   // HC-SR04 trigger
const uint8_t PIN_ECHO     = 11;   // HC-SR04 echo (through divider)
const uint8_t PIN_DHT      = 7;    // DHT11 data
const uint8_t PIN_OLED_SDA = 8;    // I2C SDA
const uint8_t PIN_OLED_SCL = 9;    // I2C SCL
const uint8_t PIN_BUZZER   = 12;   // buzzer module, LOW-level trigger

const uint8_t BUZZER_ON_LEVEL  = LOW;
const uint8_t BUZZER_OFF_LEVEL = HIGH;

// PWM (LEDC) settings used only for the heartbeat tone
const uint8_t BUZZER_LEDC_CHANNEL  = 0;   // only used by older ESP32 Arduino core (2.x)
const uint8_t BUZZER_LEDC_RES_BITS = 8;

// ============================================================================
//  3. OTHER CONSTANTS
// ============================================================================
const uint8_t  OLED_WIDTH   = 128;
const uint8_t  OLED_HEIGHT  = 64;
const uint8_t  OLED_ADDR    = 0x3C;     // if the OLED is not found, try 0x3D

const unsigned long ULTRASONIC_INTERVAL_MS = 100UL;
const unsigned long DHT_INTERVAL_MS        = 2500UL;   // Stay above the DHT library's 2 s minimum read interval
const unsigned long GAS_INTERVAL_MS        = 100UL;
const unsigned long OLED_INTERVAL_MS       = 250UL;
const unsigned long SERIAL_INTERVAL_MS     = 1000UL;

const unsigned long ECHO_TIMEOUT_US = 15000UL;   // ~2.5 m max range, blocks <= 15 ms
const uint8_t DIST_MAX_FAILS = 3;                // failed reads in a row before "N/A"
const uint8_t DHT_MAX_FAILS  = 3;

// ---------- Alert table (index = priority, 0 is the highest) -------------
enum AlertId : uint8_t { ALERT_GAS = 0, ALERT_TEMP = 1, ALERT_HUMIDITY = 2, ALERT_OBJECT = 3 };
const uint8_t ALERT_TOTAL = 4;

const uint8_t       ALERT_BEEPS[ALERT_TOTAL]     = {4, 3, 3, 2};
const char *const   ALERT_KEYS[ALERT_TOTAL]      = {"GAS", "TEMP", "HUMIDITY", "OBJECT"};
// While an alert stays active its beep pattern repeats after this time.
const unsigned long ALERT_REPEAT_MS[ALERT_TOTAL] = {8000UL, 10000UL, 10000UL, 10000UL};

// ============================================================================
//  4. GLOBAL OBJECTS AND STATE
// ============================================================================
Adafruit_SSD1306 display(OLED_WIDTH, OLED_HEIGHT, &Wire, -1);
DHT              dht(PIN_DHT, DHT11);
WebServer        server(80);

bool oledOk = false;

// ---- Latest sensor data ----
float   distanceCm = 0;     bool distanceValid = false;   uint8_t distFailCount = 0;
float   temperatureC = 0;   bool tempValid = false;
float   humidityPct = 0;    bool humValid = false;        uint8_t dhtFailCount = 0;
bool    gasDetected = false;        // confirmed gas alarm (after debounce, never true in warm-up)
bool    gasWarmup = true;           // true while the MQ-5 is warming up
uint8_t gasCounter = 0;             // debounce counter
int     gasDoLevel = HIGH;          // raw level read from the DO pin (debug)
int     gasRaw = 0;                 // raw 12-bit AO reading (0-4095, NOT ppm)
unsigned long gasWarmupStart = 0;

// ---- Alert state ----
bool          alertActive[ALERT_TOTAL]    = {false, false, false, false};  // condition is true now
bool          alertDue[ALERT_TOTAL]       = {false, false, false, false};  // waiting for its beeps
unsigned long alertLastStart[ALERT_TOTAL] = {0, 0, 0, 0};                  // when its beeps last started
int8_t        mainAlert = -1;           // highest-priority active alert, -1 = none
uint8_t       alertCount = 0;           // how many alerts are active at once

// ---- Buzzer pattern state ----
bool          buzzerPatternActive = false;  // a beep pattern is currently running
bool          buzzerPinOn = false;          // buzzer is sounding right now
bool          buzzerToneActive = false;     // the PWM tone generator currently owns the buzzer pin
int8_t        buzzerSource = -1;            // alert that owns the running pattern
int8_t        buzzerLastSource = -1;        // last alert whose pattern was started
uint8_t       beepsLeft = 0;
unsigned long buzzerPhaseStart = 0;
unsigned long lastPatternEnd = 0;
uint32_t      buzzerSeq = 0;                // increases every time a pattern starts

// ---- Network info ----
String ipText    = "0.0.0.0";
String wifiMode  = "OFFLINE";   // "STA" (router), "AP" (own network) or "OFFLINE"

// ---- Timers ----
unsigned long lastUltrasonicMs = 0, lastDhtMs = 0, lastGasMs = 0, lastOledMs = 0, lastSerialMs = 0;
char lastOledSignature[64] = "";

// ============================================================================
//  5. SMALL HELPER FUNCTIONS
// ============================================================================

const char *boolText(bool v) { return v ? "true" : "false"; }

// The ESP32 Arduino core changed its PWM (LEDC) functions in version 3.x.
// This check makes the code work with BOTH the old (2.x) and the new (3.x) core.
#if defined(ESP_ARDUINO_VERSION_MAJOR) && (ESP_ARDUINO_VERSION_MAJOR >= 3)
  #define BUZZER_CORE_V3 1
#else
  #define BUZZER_CORE_V3 0
#endif

// Start sending the heartbeat tone (PWM, 50 % duty) to the buzzer pin.
void buzzerToneStart() {
  if (buzzerToneActive) return;
#if BUZZER_CORE_V3
  ledcAttach(PIN_BUZZER, HEARTBEAT_TONE_HZ, BUZZER_LEDC_RES_BITS);
  ledcWriteTone(PIN_BUZZER, HEARTBEAT_TONE_HZ);
#else
  ledcSetup(BUZZER_LEDC_CHANNEL, HEARTBEAT_TONE_HZ, BUZZER_LEDC_RES_BITS);
  ledcAttachPin(PIN_BUZZER, BUZZER_LEDC_CHANNEL);
  ledcWriteTone(BUZZER_LEDC_CHANNEL, HEARTBEAT_TONE_HZ);
#endif
  buzzerToneActive = true;
}

// Stop the tone and give the pin back to normal digital control (idle = HIGH = silent).
void buzzerToneStop() {
  if (!buzzerToneActive) return;
#if BUZZER_CORE_V3
  ledcWriteTone(PIN_BUZZER, 0);
  ledcDetach(PIN_BUZZER);
#else
  ledcWriteTone(BUZZER_LEDC_CHANNEL, 0);
  ledcDetachPin(PIN_BUZZER);
#endif
  pinMode(PIN_BUZZER, OUTPUT);
  digitalWrite(PIN_BUZZER, BUZZER_OFF_LEVEL);
  buzzerToneActive = false;
}

// Turn the buzzer ON or OFF.
//  - Object heartbeat beeps  -> a real tone (PWM frequency) so it is loud and clear
//  - All other alerts        -> plain ON/OFF exactly as before
void buzzerSet(bool on) {
  bool wantTone = on && USE_TONE_FOR_HEARTBEAT && (buzzerSource == ALERT_OBJECT);

  if (wantTone) {
    buzzerToneStart();
  } else {
    buzzerToneStop();                                   // does nothing if no tone is running
    digitalWrite(PIN_BUZZER, on ? BUZZER_ON_LEVEL : BUZZER_OFF_LEVEL);
  }
  buzzerPinOn = on;
}

// ============================================================================
//  6. SENSOR FUNCTIONS
// ============================================================================

// ---- HC-SR04: measure distance in cm. Stores the result in distanceCm. ----
void readUltrasonicDistance() {
  // 10 microsecond trigger pulse
  digitalWrite(PIN_TRIG, LOW);
  delayMicroseconds(4);
  digitalWrite(PIN_TRIG, HIGH);
  delayMicroseconds(10);
  digitalWrite(PIN_TRIG, LOW);

  // Measure how long the echo pin stays HIGH (0 = timeout / no echo)
  unsigned long duration = pulseIn(PIN_ECHO, HIGH, ECHO_TIMEOUT_US);
  float cm = duration * 0.0343f / 2.0f;   // speed of sound: 0.0343 cm/us, there and back

  if (duration == 0 || cm > 400.0f) {     // timeout or impossible value
    if (distFailCount < 255) distFailCount++;
    if (distFailCount >= DIST_MAX_FAILS) distanceValid = false;   // show "N/A"
    return;
  }
  distanceCm = cm;
  distanceValid = true;
  distFailCount = 0;
}

// ---- DHT11: read temperature (C) and humidity (%). Invalid reads are ignored. ----
void readTemperatureHumidity() {
  float t = dht.readTemperature();
  float h = dht.readHumidity();

  bool bad = isnan(t) || isnan(h) || t < -20.0f || t > 80.0f || h < 0.0f || h > 100.0f;
  if (bad) {
    if (dhtFailCount < 255) dhtFailCount++;
    Serial.println(F("[DHT11] Invalid reading - check wiring on GPIO 7"));
    if (dhtFailCount >= DHT_MAX_FAILS) { tempValid = false; humValid = false; }  // show "N/A"
    return;
  }
  temperatureC = t;
  humidityPct = h;
  tempValid = true;
  humValid = true;
  dhtFailCount = 0;
}

// ---- MQ-5: use the digital output (DO). AO is only kept as an uncalibrated raw value. ----
// void readGasSensor() {
//   gasDoLevel = digitalRead(PIN_MQ5_DO);
//   gasRaw = analogRead(PIN_MQ5_AO);

//   // Warm-up: ignore the sensor for the first GAS_WARMUP_MS milliseconds
//   gasWarmup = (GAS_WARMUP_MS > 0) && (millis() - gasWarmupStart < GAS_WARMUP_MS);
//   if (gasWarmup) {
//     gasCounter = 0;
//     gasDetected = false;
//     return;
//   }

//   bool gasNow = (gasDoLevel == GAS_DO_ACTIVE_LEVEL);

//   // Debounce: count up while gas is seen, count down while it is not
//   if (gasNow) { if (gasCounter < GAS_CONFIRM_SAMPLES) gasCounter++; }
//   else        { if (gasCounter > 0) gasCounter--; }

//   if (gasCounter >= GAS_CONFIRM_SAMPLES) gasDetected = true;
//   else if (gasCounter == 0)              gasDetected = false;
// }//

// ============================================================================
//  7. ALERT LOGIC
// ============================================================================

// Decides which alerts are active, tracks rising / falling edges and
// asks the buzzer to play a pattern when an alert starts or repeats.
void checkAlerts() {
  unsigned long now = millis();

  bool newActive[ALERT_TOTAL];
  newActive[ALERT_GAS]      = gasDetected;                                   // already false in warm-up
  newActive[ALERT_TEMP]     = tempValid && (temperatureC > TEMP_LIMIT_C);
  newActive[ALERT_HUMIDITY] = humValid  && (humidityPct  > HUMIDITY_LIMIT_PCT);
  newActive[ALERT_OBJECT]   = distanceValid && (distanceCm <= OBJECT_LIMIT_CM);

  alertCount = 0;
  mainAlert = -1;

  for (uint8_t i = 0; i < ALERT_TOTAL; i++) {
    if (newActive[i] && !alertActive[i]) {          // alert just STARTED
      alertDue[i] = true;                           // -> play its beeps once
      Serial.printf("[ALERT] %s alert STARTED\n", ALERT_KEYS[i]);
    }
    if (!newActive[i] && alertActive[i]) {          // alert just CLEARED
      alertDue[i] = false;
      Serial.printf("[ALERT] %s alert CLEARED\n", ALERT_KEYS[i]);
    }
    alertActive[i] = newActive[i];

    // Alert still active: repeat the beeps every ALERT_REPEAT_MS
    if (alertActive[i] && !alertDue[i] && (now - alertLastStart[i] >= ALERT_REPEAT_MS[i])) {
      alertDue[i] = true;
    }

    if (alertActive[i]) {
      alertCount++;
      if (mainAlert < 0) mainAlert = i;             // first one found = highest priority
    }
  }
}

// ============================================================================
//  8. BUZZER PATTERNS  (non-blocking state machine)
// ============================================================================

// Start the beep pattern that belongs to one alert.
void startPattern(uint8_t alertId) {
  buzzerSource = alertId;
  buzzerLastSource = alertId;
  buzzerPatternActive = true;
  buzzerPhaseStart = millis();
  alertDue[alertId] = false;                  // it is being served now
  alertLastStart[alertId] = millis();
  buzzerSeq++;
  buzzerSet(true);
  if (alertId == ALERT_OBJECT) {
    beepsLeft = 0;
    Serial.printf("[BUZZER] OBJECT heartbeat started (%u-%u BPM, %lu ms beep, %s %u Hz)\n",
                  OBJECT_MIN_BPM, OBJECT_MAX_BPM, OBJECT_BEEP_DURATION_MS,
                  USE_TONE_FOR_HEARTBEAT ? "tone" : "plain ON/OFF, tone setting",
                  (unsigned)HEARTBEAT_TONE_HZ);
  } else {
    beepsLeft = ALERT_BEEPS[alertId];
    Serial.printf("[BUZZER] %s pattern: %u beeps\n", ALERT_KEYS[alertId], ALERT_BEEPS[alertId]);
  }
}

void updateBuzzer() {
  unsigned long now = millis();

  // ---- Step 1: advance the pattern that is currently playing ----
  if (buzzerPatternActive && buzzerSource == ALERT_OBJECT) {
    if (alertActive[ALERT_OBJECT]) {
      if (buzzerPinOn && now - buzzerPhaseStart >= OBJECT_BEEP_DURATION_MS) {
        buzzerSet(false);                     // end of one heartbeat beep
        buzzerPhaseStart = now;
      } else if (!buzzerPinOn) {
        // The closer the object, the faster the heart rate (map distance -> BPM)
        long distanceTenths = (long)(distanceCm * 10.0f + 0.5f);
        distanceTenths = constrain(distanceTenths, 0L, (long)(OBJECT_LIMIT_CM * 10.0f));
        long bpm = map(distanceTenths, 0L, (long)(OBJECT_LIMIT_CM * 10.0f),
                       (long)OBJECT_MAX_BPM, (long)OBJECT_MIN_BPM);
        unsigned long beatIntervalMs = 60000UL / (unsigned long)bpm;
        // Time to wait in silence = full beat interval minus the beep length
        unsigned long silenceMs = (beatIntervalMs > OBJECT_BEEP_DURATION_MS)
                                    ? (beatIntervalMs - OBJECT_BEEP_DURATION_MS) : 0UL;
        if (now - buzzerPhaseStart >= silenceMs) {
          buzzerSet(true);                    // next heartbeat beep
          buzzerPhaseStart = now;
        }
      }
    } else {
      // Object left the warning range -> stop the heartbeat completely
      buzzerSet(false);
      buzzerPatternActive = false;
      buzzerSource = -1;
      lastPatternEnd = now;
      Serial.println(F("[BUZZER] OBJECT heartbeat stopped"));
    }
  } else if (buzzerPatternActive) {
    if (buzzerPinOn) {
      if (now - buzzerPhaseStart >= BEEP_ON_MS) {         // end of one beep
        buzzerSet(false);
        buzzerPhaseStart = now;
        beepsLeft--;
        if (beepsLeft == 0) {                              // pattern finished
          buzzerPatternActive = false;
          buzzerSource = -1;
          lastPatternEnd = now;
        }
      }
    } else {
      if (now - buzzerPhaseStart >= BEEP_OFF_MS) {        // end of the pause -> next beep
        buzzerSet(true);
        buzzerPhaseStart = now;
      }
    }
  }

  // ---- Step 2: start a waiting pattern (highest priority first) ----
  for (uint8_t i = 0; i < ALERT_TOTAL; i++) {
    if (!alertDue[i]) continue;

    if (!buzzerPatternActive) {
      if (now - lastPatternEnd >= PATTERN_GAP_MS) startPattern(i);
    } else if (i < (uint8_t)buzzerSource) {
      // A MORE important alert interrupts a less important pattern.
      uint8_t interrupted = (uint8_t)buzzerSource;
      buzzerSet(false);
      if (alertActive[interrupted]) alertDue[interrupted] = true;   // replay it later
      startPattern(i);
    }
    break;   // only look at the highest-priority waiting alert
  }
}

// ============================================================================
//  9. OLED DISPLAY
// ============================================================================

// Print text horizontally centered at row y.
void drawCentered(const char *text, int y, uint8_t size) {
  int16_t x1, y1;
  uint16_t w, h;
  display.setTextSize(size);
  display.getTextBounds(text, 0, y, &x1, &y1, &w, &h);
  display.setCursor((OLED_WIDTH - (int)w) / 2, y);
  display.print(text);
}

// Alert layout: inverted title bar, one detail line, two big lines.
void drawAlertScreen(const char *title, const char *detail, const char *big1, const char *big2) {
  display.clearDisplay();

  display.fillRect(0, 0, OLED_WIDTH, 13, SSD1306_WHITE);   // white title bar
  display.setTextColor(SSD1306_BLACK);
  display.setTextSize(1);
  display.setCursor(2, 3);
  display.print(title);
  if (alertCount > 1) {                                    // e.g. "+2" = two more alerts active
    char extra[8];
    snprintf(extra, sizeof(extra), "+%u", alertCount - 1);
    display.setCursor(OLED_WIDTH - 2 - (int)strlen(extra) * 6, 3);
    display.print(extra);
  }

  display.setTextColor(SSD1306_WHITE);
  drawCentered(detail, 17, 1);
  drawCentered(big1, 29, 2);
  drawCentered(big2, 46, 2);
  display.display();
}

// Normal layout: title + status + all live values.
void drawNormalScreen(int d, int t, int h) {
  char line[28];
  display.clearDisplay();
  display.setTextColor(SSD1306_WHITE);

  drawCentered("COAL MINE SAFETY", 0, 1);
  drawCentered("MONITORING SYSTEM", 8, 1);
  display.drawFastHLine(0, 17, OLED_WIDTH, SSD1306_WHITE);

  display.setTextSize(1);
  display.setCursor(2, 20);  display.print("STATUS: SAFE");

  if (d >= 0) snprintf(line, sizeof(line), "Distance: %d cm", d);
  else        snprintf(line, sizeof(line), "Distance: N/A");
  display.setCursor(2, 28);  display.print(line);

  if (t > -900) snprintf(line, sizeof(line), "Temp: %d C", t);
  else          snprintf(line, sizeof(line), "Temp: N/A");
  display.setCursor(2, 36);  display.print(line);

  if (h > -900) snprintf(line, sizeof(line), "Humidity: %d %%", h);
  else          snprintf(line, sizeof(line), "Humidity: N/A");
  display.setCursor(2, 44);  display.print(line);

  display.setCursor(2, 52);
  display.print(gasWarmup ? "Gas: WARMING UP" : "Gas: NORMAL");
  display.display();
}

// Redraws only when something visible changed -> no flicker.
void updateOLED() {
  if (!oledOk) return;
  unsigned long now = millis();
  if (now - lastOledMs < OLED_INTERVAL_MS) return;
  lastOledMs = now;

  int d = distanceValid ? (int)lroundf(distanceCm)   : -1;
  int t = tempValid     ? (int)lroundf(temperatureC) : -999;
  int h = humValid      ? (int)lroundf(humidityPct)  : -999;

  // "Signature" of everything that is on screen. Same signature = nothing to redraw.
  char sig[64];
  snprintf(sig, sizeof(sig), "%d|%u|%d|%d|%d|%d", (int)mainAlert, alertCount, d, t, h, (int)gasWarmup);
  if (strcmp(sig, lastOledSignature) == 0) return;
  strcpy(lastOledSignature, sig);

  char line[28];
  switch (mainAlert) {
    case ALERT_GAS:
      drawAlertScreen("GAS DETECTED!", "MQ-5 ALERT", "EVACUATE", "AREA");
      break;
    case ALERT_TEMP:
      snprintf(line, sizeof(line), "Temperature: %d C", t);
      drawAlertScreen("TEMP WARNING!", line, "LIMIT", "EXCEEDED");
      break;
    case ALERT_HUMIDITY:
      snprintf(line, sizeof(line), "Humidity: %d %%", h);
      drawAlertScreen("HUMIDITY ALERT!", line, "LIMIT", "EXCEEDED");
      break;
    case ALERT_OBJECT:
      snprintf(line, sizeof(line), "Distance: %d cm", d);
      drawAlertScreen("OBJECT DETECTED", line, "WARNING:", "NEAR");
      break;
    default:
      drawNormalScreen(d, t, h);
      break;
  }
}

// Simple two-line message used while booting.
void showBootMessage(const char *line1, const char *line2) {
  if (!oledOk) return;
  display.clearDisplay();
  display.setTextColor(SSD1306_WHITE);
  drawCentered("COAL MINE SAFETY", 0, 1);
  drawCentered("MONITORING SYSTEM", 8, 1);
  display.drawFastHLine(0, 17, OLED_WIDTH, SSD1306_WHITE);
  drawCentered(line1, 28, 1);
  drawCentered(line2, 42, 1);
  display.display();
}

// ============================================================================
//  10. WI-FI AND WEB SERVER
// ============================================================================

void setupWiFi() {
  bool connected = false;

  bool ssidIsPlaceholder = (strcmp(WIFI_SSID, "YOUR_WIFI_SSID") == 0);
  if (!FORCE_AP_MODE && !ssidIsPlaceholder) {
    Serial.printf("[WiFi] Connecting to \"%s\" ", WIFI_SSID);
    showBootMessage("Connecting Wi-Fi...", WIFI_SSID);
    WiFi.mode(WIFI_STA);
    WiFi.setAutoReconnect(true);
    WiFi.begin(WIFI_SSID, WIFI_PASSWORD);

    unsigned long start = millis();
    while (WiFi.status() != WL_CONNECTED && millis() - start < WIFI_CONNECT_TIMEOUT_MS) {
      delay(250);                      // OK here: this runs only once at start-up
      Serial.print(".");
    }
    Serial.println();
    connected = (WiFi.status() == WL_CONNECTED);
  } else if (ssidIsPlaceholder && !FORCE_AP_MODE) {
    Serial.println(F("[WiFi] SSID is still the placeholder - edit WIFI_SSID in main.cpp"));
  }

  if (connected) {
    WiFi.setSleep(false);              // lower latency for the dashboard
    wifiMode = "STA";
    ipText = WiFi.localIP().toString();
    Serial.println(F("[WiFi] Connected to router."));
  } else if (ENABLE_AP_FALLBACK) {
    WiFi.mode(WIFI_OFF);
    delay(100);
    bool modeOk = WiFi.mode(WIFI_AP);
    WiFi.setSleep(false);
    bool configOk = WiFi.softAPConfig(AP_IP, AP_GATEWAY, AP_SUBNET);
    bool apStarted = modeOk && WiFi.softAP(AP_SSID, AP_PASSWORD, AP_CHANNEL, false, AP_MAX_CONNECTIONS);
    if (!apStarted) {
      WiFi.softAPdisconnect(true);
      WiFi.mode(WIFI_OFF);
      delay(100);
      modeOk = WiFi.mode(WIFI_AP);
      WiFi.setSleep(false);
      configOk = WiFi.softAPConfig(AP_IP, AP_GATEWAY, AP_SUBNET);
      apStarted = modeOk && WiFi.softAP(AP_SSID, AP_PASSWORD, AP_CHANNEL, false, AP_MAX_CONNECTIONS);
    }
    if (apStarted) {
      wifiMode = "AP";
      ipText = WiFi.softAPIP().toString();
      Serial.printf("[WiFi] Access point \"%s\" started on channel %u.\n", AP_SSID, AP_CHANNEL);
      Serial.printf("[WiFi] Connect with the configured AP password and open http://%s/\n", ipText.c_str());
    } else {
      wifiMode = "OFFLINE";
      ipText = "0.0.0.0";
      Serial.printf("[WiFi] Failed to start access point (mode=%s, config=%s, start=%s).\n",
                    modeOk ? "OK" : "FAILED", configOk ? "OK" : "FAILED", apStarted ? "OK" : "FAILED");
    }
  } else {
    wifiMode = "OFFLINE";
    ipText = "0.0.0.0";
    Serial.println(F("[WiFi] Offline - dashboard not available."));
  }
}

// GET /  -> send the dashboard page stored in flash (PROGMEM)
void handleRoot() {
  server.send_P(200, "text/html; charset=utf-8", DASHBOARD_HTML);
}

void handleCaptivePortalProbe() {
  server.sendHeader("Location", "/", true);
  server.send(302, "text/plain", "Redirecting to dashboard");
}

// GET /api/status -> live data as JSON.  "null" means: no valid reading (shown as N/A).
void handleStatus() {
  char dist[12], temp[12], hum[12];
  if (distanceValid) snprintf(dist, sizeof(dist), "%.1f", distanceCm);   else strcpy(dist, "null");
  if (tempValid)     snprintf(temp, sizeof(temp), "%.1f", temperatureC); else strcpy(temp, "null");
  if (humValid)      snprintf(hum,  sizeof(hum),  "%.1f", humidityPct);  else strcpy(hum,  "null");

  const char *mainKey = (mainAlert >= 0)        ? ALERT_KEYS[mainAlert]        : "NONE";
  const char *buzzKey = (buzzerLastSource >= 0) ? ALERT_KEYS[buzzerLastSource] : "NONE";
  unsigned buzzBeeps  = (buzzerLastSource >= 0) ? ALERT_BEEPS[buzzerLastSource] : 0;

  char json[760];
  snprintf(json, sizeof(json),
    "{\"distance\":%s,\"temperature\":%s,\"humidity\":%s,"
    "\"gasDetected\":%s,\"gasWarmup\":%s,\"gasRaw\":%d,"
    "\"objectDetected\":%s,\"tempAlert\":%s,\"humidityAlert\":%s,"
    "\"buzzerActive\":%s,\"buzzerPinOn\":%s,\"buzzerSource\":\"%s\",\"buzzerBeeps\":%u,\"buzzerSeq\":%lu,"
    "\"mainAlert\":\"%s\",\"alertCount\":%u,\"status\":\"%s\","
    "\"limits\":{\"objectCm\":%.0f,\"tempC\":%.0f,\"humidityPct\":%.0f},"
    "\"wifiMode\":\"%s\",\"ip\":\"%s\",\"uptime\":%lu}",
    dist, temp, hum,
    boolText(gasDetected), boolText(gasWarmup), gasRaw,
    boolText(alertActive[ALERT_OBJECT]), boolText(alertActive[ALERT_TEMP]), boolText(alertActive[ALERT_HUMIDITY]),
    boolText(buzzerPatternActive), boolText(buzzerPinOn), buzzKey, buzzBeeps, (unsigned long)buzzerSeq,
    mainKey, (unsigned)alertCount, (alertCount > 0) ? "WARNING" : "SAFE",
    OBJECT_LIMIT_CM, TEMP_LIMIT_C, HUMIDITY_LIMIT_PCT,
    wifiMode.c_str(), ipText.c_str(), (unsigned long)(millis() / 1000UL));

  server.sendHeader("Cache-Control", "no-store");
  server.send(200, "application/json", json);
}

void handleNotFound() {
  server.send(404, "text/plain", "Not found");
}

void setupWebServer() {
  server.on("/", HTTP_GET, handleRoot);
  server.on("/api/status", HTTP_GET, handleStatus);
  server.on("/generate_204", HTTP_GET, handleCaptivePortalProbe);
  server.on("/hotspot-detect.html", HTTP_GET, handleCaptivePortalProbe);
  server.on("/connecttest.txt", HTTP_GET, handleCaptivePortalProbe);
  server.onNotFound(handleNotFound);
  server.begin();
  Serial.println(F("[WEB] HTTP server started on port 80"));
}

// ============================================================================
//  11. SERIAL DEBUG OUTPUT
// ============================================================================
void printSerialStatus() {
  char d[12], t[12], h[12];
  if (distanceValid) snprintf(d, sizeof(d), "%.1f", distanceCm);   else strcpy(d, "N/A");
  if (tempValid)     snprintf(t, sizeof(t), "%.0f", temperatureC); else strcpy(t, "N/A");
  if (humValid)      snprintf(h, sizeof(h), "%.0f", humidityPct);  else strcpy(h, "N/A");

  Serial.printf("[DATA] Dist=%s cm | Temp=%s C | Hum=%s %% | MQ5 DO=%d AO=%d%s | Gas=%s | Alerts G%d T%d H%d O%d | Main=%s | Buzzer=%s | %s %s\n",
                d, t, h, gasDoLevel, gasRaw, gasWarmup ? " (warm-up)" : "",
                gasDetected ? "DETECTED" : "normal",
                alertActive[ALERT_GAS], alertActive[ALERT_TEMP], alertActive[ALERT_HUMIDITY], alertActive[ALERT_OBJECT],
                (mainAlert >= 0) ? ALERT_KEYS[mainAlert] : "NONE",
                buzzerPinOn ? "ON" : "OFF",
                wifiMode.c_str(), ipText.c_str());
}

// ============================================================================
//  12. setup()  - runs once after power-up
// ============================================================================
void setup() {
  Serial.begin(115200);
  delay(500);
  Serial.println();
  Serial.println(F("=== Coal Mine Safety Monitoring System (educational prototype) ==="));

  // ---- Buzzer: start in the OFF state (HIGH) ----
  pinMode(PIN_BUZZER, OUTPUT);
  buzzerSet(false);

  // ---- Sensor pins ----
  pinMode(PIN_TRIG, OUTPUT);
  digitalWrite(PIN_TRIG, LOW);
  pinMode(PIN_ECHO, INPUT);
  pinMode(PIN_MQ5_DO, INPUT);
  analogReadResolution(12);
  analogSetPinAttenuation(PIN_MQ5_AO, ADC_11db);
  dht.begin();

  // ---- OLED ----
  Wire.begin(PIN_OLED_SDA, PIN_OLED_SCL);
  Wire.setClock(400000);
  oledOk = display.begin(SSD1306_SWITCHCAPVCC, OLED_ADDR);
  if (!oledOk) {
    Serial.println(F("[OLED] SSD1306 not found! Check SDA=GPIO8, SCL=GPIO9, address 0x3C/0x3D."));
  }
  showBootMessage("Starting...", "Please wait");

  // ---- Wi-Fi + web server ----
  setupWiFi();
  setupWebServer();

  Serial.println(F("--------------------------------------------------"));
  if (wifiMode != "OFFLINE") {
    Serial.print(F("Open the dashboard in your browser:  http://"));
    Serial.println(ipText);
  }
  Serial.println(F("--------------------------------------------------"));

  if (oledOk) {
    showBootMessage(wifiMode == "AP" ? "Wi-Fi: own network" : (wifiMode == "STA" ? "Wi-Fi: connected" : "Wi-Fi: offline"),
                    ipText.c_str());
    delay(2500);                       // show the IP address (start-up only)
  }

  gasWarmupStart = millis();           // MQ-5 warm-up starts now
  Serial.println(F("[SYSTEM] Monitoring started."));
}

// ============================================================================
//  13. loop()  - runs forever, never blocks for long
// ============================================================================
void loop() {
  unsigned long now = millis();

  // 1) Read the sensors at their own pace
  if (now - lastUltrasonicMs >= ULTRASONIC_INTERVAL_MS) { lastUltrasonicMs = now; readUltrasonicDistance(); }
  if (now - lastDhtMs >= DHT_INTERVAL_MS)               { lastDhtMs = now;        readTemperatureHumidity(); }
  //if (now - lastGasMs >= GAS_INTERVAL_MS)               { lastGasMs = now;        readGasSensor(); }

  // 2) Decide which alerts are active
  checkAlerts();

  // 3) Outputs: buzzer pattern + OLED screen
  updateBuzzer();
  updateOLED();

  // 4) Answer web requests (dashboard page and /api/status)
  server.handleClient();

  // 5) Debug output once per second
  if (now - lastSerialMs >= SERIAL_INTERVAL_MS) { lastSerialMs = now; printSerialStatus(); }

  delay(1);   // 1 ms - lets the Wi-Fi stack breathe, does not block anything important
}