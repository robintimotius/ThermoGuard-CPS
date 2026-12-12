#include <Arduino.h>
#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <HTTPClient.h>
#include <PubSubClient.h>
#include <DHT.h>
#include <ESP32Servo.h>
#include <math.h>
#include <limits.h>
#include <time.h>
#include <sys/time.h>

// ============================================================
// THERMOGUARD CPS - ESP32 (MQTT Lokal + Async HTTPS Ingest Vercel)
// Revisi: Potensiometer resolusi 0.1 C menggunakan Temporal Median
// 7-frame (280 ms) untuk menolak lonjakan Wi-Fi tanpa delay kunci.
// ============================================================

// Konfigurasi lokal (salin secrets.example.h menjadi secrets.h).
#include "secrets.h"
const char* MQTT_BASE_TOPIC = "thermoguard";

String topicTelemetry;
String topicConfig;
String topicSync;

// ============================================================
// KONFIGURASI PIN
// ============================================================

#define BUZZER_PIN       19
#define MQ2_PIN          34
#define POT_PIN          35

#define POT_INSTALLED       1
#define USE_MQ2_DIVIDER_27K 1

const float FIXED_SETPOINT = 35.0f;
const float POT_MIN_SETPOINT = 30.0f;
const float POT_MAX_SETPOINT = 50.0f;
const unsigned long POT_READ_INTERVAL_MS = 40;
const int POT_HISTORY_LEN = 7;
const float POT_EMA_ALPHA = 0.25f;
const float POT_SETPOINT_DEADBAND_C = 0.12f;

#define DHT_PIN           4
#define DHTTYPE       DHT22

#define SERVO_PIN        25

#define LED_GREEN_PIN    21
#define LED_YELLOW_PIN   18
#define LED_RED_PIN      16

// ============================================================
// THRESHOLD GAS & KALIBRASI MQ-2
// ============================================================

const int SMOKE_WARNING  = 5000;
const int SMOKE_CRITICAL = 25000;

#define RL_VALUE 1.0f
#define MQ2_VCC  5.0f
#define RO_CLEAN_AIR_FACTOR 9.83f

const float RO_FALLBACK = 4.50f;
float roActive = RO_FALLBACK;

const float SMOKE_MAX_RISE_PER_SEC = 3500.0f;
const float SMOKE_MAX_FALL_PER_SEC = 2200.0f;

const float LPG_MAX_RISE_PER_SEC   = 1500.0f;
const float LPG_MAX_FALL_PER_SEC   = 1000.0f;

const float CO_MAX_RISE_PER_SEC    = 8000.0f;
const float CO_MAX_FALL_PER_SEC    = 5000.0f;

const float MQ2_ADC_ALPHA = 0.25f;

const float LPGCurve[3]   = { 2.3f, 0.21f, -0.47f };
const float COCurve[3]    = { 2.3f, 0.72f, -0.34f };
const float SmokeCurve[3] = { 2.3f, 0.53f, -0.44f };

// ============================================================
// INTERVAL & DEBOUNCE
// ============================================================

unsigned long sampleIntervalMs = 2500;
const unsigned long DHT_INTERVAL_MS = 2000;
const unsigned long FAST_EVAL_INTERVAL_MS = 100;
const unsigned long STATE_CONFIRM_MS = 250;
const unsigned long SMOKE_WARNING_CONFIRM_MS = 1000;
const unsigned long STATE_RECOVERY_MS = 2000;
const float TEMP_HYSTERESIS_C = 0.5f;
const unsigned long WIFI_RETRY_MS = 10000;
const unsigned long MQTT_RETRY_MS = 5000;
const uint8_t DHT_MAX_CONSECUTIVE_FAILS = 3;
const unsigned long DHT_STALE_MS = 6500;

// ============================================================
// INISIALISASI OBJEK
// ============================================================

WiFiClient wifiClient;
PubSubClient mqttClient(wifiClient);

DHT dht(DHT_PIN, DHTTYPE);
Servo ventServo;

// ============================================================
// SYSTEM STATE & KONFIGURASI AKTIF (FSM)
// ============================================================

enum SystemState {
  STATE_NORMAL,
  STATE_WARNING,
  STATE_CRITICAL
};

SystemState evaluateTemperatureState(SystemState previous, bool hasReading,
                                     bool fresh, float temp, float setpoint);
unsigned long getConfirmationMs(SystemState from, SystemState to,
                                bool dhtFault, bool tempWarning);
const char* stateName(SystemState state);

SystemState currentState = STATE_NORMAL;
SystemState candidateState = STATE_NORMAL;
unsigned long candidateSince = 0;
bool stateInitialized = false;
SystemState temperatureState = STATE_NORMAL;
unsigned long candidateConfirmMs = STATE_CONFIRM_MS;

bool reasonDhtFault = false;
bool reasonTempWarning = false;
bool reasonTempCritical = false;
bool reasonSmokeWarning = false;
bool reasonSmokeCritical = false;

SystemState lastServoState = STATE_CRITICAL;
SystemState lastPublishedState = STATE_NORMAL;

bool usePotentiometer = (POT_INSTALLED == 1);
float manualSetpointC = FIXED_SETPOINT;
int activeSmokeThreshold = SMOKE_WARNING;
String activeConfigId = "";
bool configNeedsAck = false;
bool immediatePublishNeeded = false;
bool potPublishNeeded = false;

char bootId[24];
uint32_t sampleSeq = 0;

// ============================================================
// STRUKTUR SAMPEL, RING BUFFER & ANTREAN ASYNC VERCEL
// ============================================================

struct TelemetrySample {
  char id[32];
  uint64_t ts;
  float temperature;
  float humidity;
  int smoke;
  int lpg;
  int co;
  float setpoint;
  bool isPotMode;
  int smokeThreshold;
  int servo;
  bool buzzer;
  bool isReplay;
  char led[8];
  char status[12];
  char eventType[16];
};

const int OFFLINE_BUFFER_MAX = 30;
TelemetrySample offlineBuffer[OFFLINE_BUFFER_MAX];
int offlineHead = 0;
int offlineTail = 0;
int offlineCount = 0;
bool syncRequested = false;

QueueHandle_t vercelQueue = nullptr;
TaskHandle_t vercelTaskHandle = nullptr;

// ============================================================
// VARIABEL SENSOR & WAKTU
// ============================================================

unsigned long lastSensorRead = 0;
unsigned long lastDhtRead = 0;
unsigned long lastFastEval = 0;
unsigned long lastImmediatePublish = 0;
unsigned long lastPotPublish = 0;
unsigned long lastWiFiAttempt = 0;
unsigned long lastMQTTAttempt = 0;
unsigned long lastPotRead = 0;
unsigned long lastHttpTimeSync = 0;

int potHistory[POT_HISTORY_LEN];
int potHistoryIdx = 0;
float potFilteredADC = 0.0f;
int potRawADC = -1;
bool potFilterInitialized = false;

float mq2FilteredADC = 0.0f;
bool mq2FilterInitialized = false;

float smoothedSmokePPM = 18.0f;
float smoothedLpgPPM = 4.0f;
float smoothedCoPPM = 32.0f;
bool gasFilterInitialized = false;

wl_status_t lastWiFiStatus = WL_IDLE_STATUS;

float temperature = NAN;
float humidity = NAN;
float lastValidTemp = 25.0f;
float lastValidHum = 50.0f;
float warningSetpoint = FIXED_SETPOINT;

bool dhtValid = false;
bool dhtHasValidReading = false;
uint8_t dhtFailCount = 0;
unsigned long lastDhtValidAt = 0;

int mq2Raw = 0;
int smokePPM = 0;
int lpgPPM = 0;
int coPPM = 0;

int currentServoAngle = 0;
bool currentBuzzerOn = false;

// ============================================================
// SINKRONISASI WAKTU (EPOCH MILIDETIK)
// ============================================================

uint64_t getEpochMillis() {
  struct timeval tv;
  if (gettimeofday(&tv, nullptr) == 0 && tv.tv_sec > 1700000000) {
    return (uint64_t)tv.tv_sec * 1000ULL + (uint64_t)(tv.tv_usec / 1000ULL);
  }
  return 0;
}

void syncTimeFromHTTP() {
  WiFiClient client;
  client.setTimeout(2);
  if (!client.connect("www.google.com", 80)) {
    return;
  }

  client.print("HEAD / HTTP/1.1\r\nHost: www.google.com\r\nConnection: close\r\n\r\n");

  unsigned long start = millis();
  while (client.connected() && !client.available() && millis() - start < 2000) {
    delay(10);
  }

  while (client.available()) {
    String line = client.readStringUntil('\n');
    line.trim();
    if (line.startsWith("Date: ")) {
      String dateStr = line.substring(6);
      struct tm tmInfo = {0};
      if (strptime(dateStr.c_str(), "%a, %d %b %Y %H:%M:%S", &tmInfo) != nullptr) {
        setenv("TZ", "UTC0", 1);
        tzset();
        time_t epochSec = mktime(&tmInfo);
        if (epochSec > 1700000000) {
          struct timeval tv = { .tv_sec = epochSec, .tv_usec = 0 };
          settimeofday(&tv, nullptr);
          Serial.printf("[TIME] Sinkronisasi jam HTTP berhasil: %ld\n", (long)epochSec);
        }
      }
      break;
    }
  }
  client.stop();
}

// ============================================================
// HELPER PARSING JSON DARI DASHBOARD (/config & /sync)
// ============================================================

bool extractJsonString(const String& json, const char* key, String& out) {
  String pattern = String("\"") + key + "\"";
  int idx = json.indexOf(pattern);
  if (idx < 0) return false;
  int colon = json.indexOf(':', idx + pattern.length());
  if (colon < 0) return false;
  int q1 = json.indexOf('"', colon + 1);
  if (q1 < 0) return false;
  int q2 = json.indexOf('"', q1 + 1);
  if (q2 < 0) return false;
  out = json.substring(q1 + 1, q2);
  return true;
}

bool extractJsonNumber(const String& json, const char* key, float& out) {
  String pattern = String("\"") + key + "\"";
  int idx = json.indexOf(pattern);
  if (idx < 0) return false;
  int colon = json.indexOf(':', idx + pattern.length());
  if (colon < 0) return false;
  int pos = colon + 1;
  while (pos < (int)json.length() && (json[pos] == ' ' || json[pos] == '\t')) {
    pos++;
  }
  if (pos >= (int)json.length()) return false;
  char* endPtr = nullptr;
  float val = strtof(json.c_str() + pos, &endPtr);
  if (endPtr == json.c_str() + pos || !isfinite(val)) return false;
  out = val;
  return true;
}

void mqttCallback(char* topic, byte* payload, unsigned int length) {
  String msg;
  msg.reserve(length + 1);
  for (unsigned int i = 0; i < length; i++) {
    msg += (char)payload[i];
  }

  String topicStr(topic);
  Serial.printf("[MQTT] Pesan masuk [%s]: %s\n", topic, msg.c_str());

  if (topicStr == topicConfig) {
    String cfgId, spMode;
    float manSp = 0.0f, smokeTh = 0.0f, intervalVal = 0.0f;

    if (extractJsonString(msg, "configId", cfgId) && cfgId.length() > 0) {
      activeConfigId = cfgId;
    }

    if (extractJsonString(msg, "setpointMode", spMode)) {
      if (spMode == "potentiometer" && POT_INSTALLED == 1) {
        usePotentiometer = true;
        potFilterInitialized = false;
      } else if (spMode == "manual") {
        usePotentiometer = false;
      }
    }

    if (extractJsonNumber(msg, "manualSetpoint", manSp)) {
      if (manSp >= 0.0f && manSp <= 80.0f) {
        manualSetpointC = roundf(manSp * 10.0f) / 10.0f;
        if (!usePotentiometer) {
          warningSetpoint = manualSetpointC;
        }
      }
    }

    if (extractJsonNumber(msg, "smokeThreshold", smokeTh)) {
      if (smokeTh >= 10.0f && smokeTh <= 100000.0f) {
        activeSmokeThreshold = (int)roundf(smokeTh);
      }
    }

    if (extractJsonNumber(msg, "sampleIntervalMs", intervalVal)) {
      if (intervalVal >= 1000.0f && intervalVal <= 60000.0f) {
        sampleIntervalMs = (unsigned long)intervalVal;
      }
    }

    configNeedsAck = true;
    Serial.printf("[CONFIG] Aktif: id=%s, mode=%s, sp=%.1f, smokeTh=%d, interval=%lu ms\n",
                  activeConfigId.c_str(),
                  usePotentiometer ? "potentiometer" : "manual",
                  warningSetpoint,
                  activeSmokeThreshold,
                  sampleIntervalMs);
  } else if (topicStr == topicSync) {
    syncRequested = true;
    Serial.println("[SYNC] Permintaan replay buffer diterima dari dashboard.");
  }
}

// ============================================================
// PERHITUNGAN & FILTER BERTAHAP MQ-2 (SMOKE, LPG, CO)
// ============================================================

float mqResistanceFromFilteredADC(float filteredAdc) {
  float vPin34 = (filteredAdc / 4095.0f) * 3.3f;
  float vAO = vPin34;
#if USE_MQ2_DIVIDER_27K == 1
  vAO = vPin34 * 2.0f;
#endif

  if (vAO < 0.02f) vAO = 0.02f;
  if (vAO > (MQ2_VCC - 0.05f)) vAO = MQ2_VCC - 0.05f;

  return RL_VALUE * (MQ2_VCC - vAO) / vAO;
}

int estimateGasPPM(float ratio, const float curve[3]) {
  if (!isfinite(ratio) || ratio <= 0.0f) {
    return 0;
  }
  float exponent = ((log10f(ratio) - curve[1]) / curve[2]) + curve[0];
  float ppm = powf(10.0f, exponent);
  if (!isfinite(ppm) || ppm <= 0.0f) return 0;
  if (ppm > 150000.0f) return 150000;
  return (int)roundf(ppm);
}

float applyGasSlewFilter(float currentVal, float targetVal, float maxRisePerSec, float maxFallPerSec, float dtSec) {
  float diff = targetVal - currentVal;
  if (diff > 0.0f) {
    float maxStepUp = maxRisePerSec * dtSec;
    float step = diff * 0.15f;
    if (step > maxStepUp) step = maxStepUp;
    if (step < 1.0f && diff > 1.0f) step = fminf(diff, 1.0f);
    return currentVal + step;
  } else if (diff < 0.0f) {
    float maxStepDown = maxFallPerSec * dtSec;
    float step = diff * 0.08f;
    if (step < -maxStepDown) step = -maxStepDown;
    if (step > -1.0f && diff < -1.0f) step = fmaxf(diff, -1.0f);
    return currentVal + step;
  }
  return currentVal;
}

void calibrateMQ2Baseline() {
  Serial.println("[MQ2] Mengambil baseline udara bersih...");
  float sumAdc = 0.0f;
  const int samples = 30;

  for (int i = 0; i < samples; ++i) {
    uint32_t subTotal = 0;
    for (int j = 0; j < 16; ++j) {
      subTotal += analogRead(MQ2_PIN);
      delayMicroseconds(200);
    }
    sumAdc += (float)(subTotal / 16);
    delay(40);
  }

  float avgAdc = sumAdc / samples;
  mq2Raw = (int)roundf(avgAdc);
  mq2FilteredADC = avgAdc;
  mq2FilterInitialized = true;

  float rsClean = mqResistanceFromFilteredADC(avgAdc);
  float candidateRo = rsClean / RO_CLEAN_AIR_FACTOR;

  if (isfinite(candidateRo) && candidateRo >= 0.2f && candidateRo <= 50.0f) {
    roActive = candidateRo;
  } else {
    roActive = RO_FALLBACK;
  }

  float cleanRatio = rsClean / roActive;
  smoothedSmokePPM = (float)estimateGasPPM(cleanRatio, SmokeCurve);
  smoothedLpgPPM   = (float)estimateGasPPM(cleanRatio, LPGCurve);
  smoothedCoPPM    = (float)estimateGasPPM(cleanRatio, COCurve);
  gasFilterInitialized = true;

  Serial.printf("[MQ2] Baseline siap: ADC=%.0f, Rs=%.2f kOhm, RO=%.3f kOhm | Smoke=%.0f, LPG=%.0f, CO=%.0f ppm\n",
                avgAdc, rsClean, roActive, smoothedSmokePPM, smoothedLpgPPM, smoothedCoPPM);
}

float readFilteredMQResistance() {
  uint32_t total = 0;
  for (int i = 0; i < 16; ++i) {
    total += analogRead(MQ2_PIN);
    delayMicroseconds(200);
  }
  mq2Raw = (int)(total / 16);

  if (!mq2FilterInitialized) {
    mq2FilteredADC = (float)mq2Raw;
    mq2FilterInitialized = true;
  } else {
    mq2FilteredADC += MQ2_ADC_ALPHA * ((float)mq2Raw - mq2FilteredADC);
  }

  return mqResistanceFromFilteredADC(mq2FilteredADC);
}

// ============================================================
// KONEKSI WI-FI & MQTT
// ============================================================

void maintainWiFi(unsigned long now) {
  wl_status_t status = WiFi.status();

  if (status != lastWiFiStatus) {
    if (status == WL_CONNECTED) {
      Serial.print("[WiFi] Terhubung! IP ESP32: ");
      Serial.println(WiFi.localIP());
      configTime(0, 0, "pool.ntp.org", "time.google.com", "time.cloudflare.com");
    } else {
      Serial.printf("[WiFi] Belum terhubung (status=%d)\n", (int)status);
    }
    lastWiFiStatus = status;
  }

  if (status != WL_CONNECTED && now - lastWiFiAttempt >= WIFI_RETRY_MS) {
    lastWiFiAttempt = now;
    Serial.println("[WiFi] Mencoba koneksi ulang...");
    WiFi.reconnect();
  }
}

void maintainMQTT(unsigned long now) {
  if (WiFi.status() != WL_CONNECTED) {
    return;
  }

  if (mqttClient.connected()) {
    mqttClient.loop();
    return;
  }

  if (now - lastMQTTAttempt < MQTT_RETRY_MS) {
    return;
  }

  lastMQTTAttempt = now;

  String clientId = "ThermoGuard-ESP32-";
  clientId += String((uint32_t)ESP.getEfuseMac(), HEX);

  Serial.print("[MQTT] Menghubungkan ke broker ... ");

  if (mqttClient.connect(clientId.c_str())) {
    Serial.println("BERHASIL!");
    mqttClient.subscribe(topicConfig.c_str(), 1);
    mqttClient.subscribe(topicSync.c_str(), 1);
    if (offlineCount > 0) {
      syncRequested = true;
    }
  } else {
    Serial.printf("GAGAL (state=%d), akan dicoba kembali.\n", mqttClient.state());
  }
}

// ============================================================
// POTENSIOMETER (GPIO 35) - RESOLUSI 0.1 C + TEMPORAL MEDIAN
// ============================================================

int readPotCleanADC() {
  const int N = 32;
  int buf[N];
  for (int i = 0; i < N; ++i) {
    buf[i] = analogRead(POT_PIN);
    delayMicroseconds(100);
  }
  for (int i = 1; i < N; ++i) {
    int key = buf[i];
    int j = i - 1;
    while (j >= 0 && buf[j] > key) {
      buf[j + 1] = buf[j];
      j--;
    }
    buf[j + 1] = key;
  }
  uint32_t sum = 0;
  for (int i = 8; i < N - 8; ++i) {
    sum += (uint32_t)buf[i];
  }
  return (int)(sum / (N - 16));
}

int getTemporalMedianADC(int newSample) {
  potHistory[potHistoryIdx] = newSample;
  potHistoryIdx = (potHistoryIdx + 1) % POT_HISTORY_LEN;

  int sorted[POT_HISTORY_LEN];
  for (int i = 0; i < POT_HISTORY_LEN; ++i) {
    sorted[i] = potHistory[i];
  }
  for (int i = 1; i < POT_HISTORY_LEN; ++i) {
    int key = sorted[i];
    int j = i - 1;
    while (j >= 0 && sorted[j] > key) {
      sorted[j + 1] = sorted[j];
      j--;
    }
    sorted[j + 1] = key;
  }
  return sorted[POT_HISTORY_LEN / 2];
}

void updatePotSetpoint(unsigned long now) {
  if (!usePotentiometer || POT_INSTALLED == 0) {
    warningSetpoint = manualSetpointC;
    return;
  }

  if (potFilterInitialized && now - lastPotRead < POT_READ_INTERVAL_MS) {
    return;
  }

  lastPotRead = now;
  potRawADC = readPotCleanADC();

  if (!potFilterInitialized) {
    for (int i = 0; i < POT_HISTORY_LEN; ++i) {
      potHistory[i] = potRawADC;
    }
    potHistoryIdx = 0;
    potFilteredADC = (float)potRawADC;
    potFilterInitialized = true;
    warningSetpoint = POT_MIN_SETPOINT +
      (POT_MAX_SETPOINT - POT_MIN_SETPOINT) * (potFilteredADC / 4095.0f);
    warningSetpoint = roundf(warningSetpoint * 10.0f) / 10.0f;
    Serial.printf("[POT] Awal ADC=%d, setpoint=%.1f C\n", potRawADC, warningSetpoint);
    return;
  }

  // Ambil median dari 7 frame (280 ms) untuk menolak dip tegangan akibat burst Wi-Fi
  int medianADC = getTemporalMedianADC(potRawADC);
  potFilteredADC += POT_EMA_ALPHA * ((float)medianADC - potFilteredADC);

  float candidate = POT_MIN_SETPOINT +
    (POT_MAX_SETPOINT - POT_MIN_SETPOINT) * (potFilteredADC / 4095.0f);

  if (fabsf(candidate - warningSetpoint) >= POT_SETPOINT_DEADBAND_C) {
    warningSetpoint = roundf(candidate * 10.0f) / 10.0f;
    potPublishNeeded = true;
    Serial.printf("[POT] ADC=%d, setpoint=%.1f C\n", potRawADC, warningSetpoint);
  }
}

// ============================================================
// PEMBACAAN DHT22 & KONTROL AKTUATOR CEPAT + HISTERESIS (FSM)
// ============================================================

void updateDHTSensor(unsigned long now) {
  if (lastDhtRead != 0 && now - lastDhtRead < DHT_INTERVAL_MS) {
    return;
  }
  lastDhtRead = now;

  float t = dht.readTemperature();
  float h = dht.readHumidity();

  dhtValid = isfinite(t) && isfinite(h);

  if (dhtValid) {
    if (dhtFailCount > 0 || !dhtHasValidReading) {
      Serial.printf("[DHT22] Data valid: %.1f C, %.1f %%RH\n", t, h);
    }
    dhtFailCount = 0;
    dhtHasValidReading = true;
    lastDhtValidAt = millis();
    temperature = t;
    humidity = h;
    lastValidTemp = t;
    lastValidHum = h;
  } else {
    if (dhtFailCount < 255) dhtFailCount++;
    Serial.printf("[DHT22] Gagal baca (%u/%u), sumber data: %s\n",
                  (unsigned)dhtFailCount, (unsigned)DHT_MAX_CONSECUTIVE_FAILS,
                  dhtHasValidReading ? "nilai terakhir (STALE)" : "BELUM ADA DATA VALID");
  }
}

bool isDhtFresh(unsigned long now) {
  return dhtHasValidReading && dhtValid &&
         (now - lastDhtValidAt < DHT_STALE_MS);
}

bool isDhtFault(unsigned long now) {
  return !dhtHasValidReading ||
         dhtFailCount >= DHT_MAX_CONSECUTIVE_FAILS ||
         (now - lastDhtValidAt >= DHT_STALE_MS);
}

SystemState evaluateTemperatureState(SystemState previous, bool hasReading,
                                     bool fresh, float temp, float setpoint) {
  if (!hasReading) return STATE_NORMAL;
  const float critical = setpoint + 7.0f;
  SystemState next = STATE_NORMAL;
  if (temp >= critical ||
      (previous == STATE_CRITICAL && temp >= critical - TEMP_HYSTERESIS_C)) {
    next = STATE_CRITICAL;
  } else if (temp > setpoint ||
             (previous >= STATE_WARNING && temp >= setpoint - TEMP_HYSTERESIS_C)) {
    next = STATE_WARNING;
  }
  if (!fresh && next < previous) return previous;
  return next;
}

unsigned long getConfirmationMs(SystemState from, SystemState to,
                                bool dhtFault, bool tempWarning) {
  if (to < from) return STATE_RECOVERY_MS;
  if (to == STATE_WARNING && !dhtFault && !tempWarning) {
    return SMOKE_WARNING_CONFIRM_MS;
  }
  return STATE_CONFIRM_MS;
}

const char* stateName(SystemState state) {
  switch (state) {
    case STATE_CRITICAL: return "CRITICAL";
    case STATE_WARNING: return "WARNING";
    default: return "NORMAL";
  }
}

void logStateReasons() {
  Serial.printf("[REASON] DHT_FAULT=%d TEMP_WARN=%d TEMP_CRIT=%d SMOKE_WARN=%d SMOKE_CRIT=%d\n",
                reasonDhtFault, reasonTempWarning, reasonTempCritical,
                reasonSmokeWarning, reasonSmokeCritical);
}

void updateActuators(unsigned long now) {
  digitalWrite(LED_GREEN_PIN,  currentState == STATE_NORMAL   ? HIGH : LOW);
  digitalWrite(LED_YELLOW_PIN, currentState == STATE_WARNING  ? HIGH : LOW);
  digitalWrite(LED_RED_PIN,    currentState == STATE_CRITICAL ? HIGH : LOW);

  currentBuzzerOn =
    currentState == STATE_CRITICAL ||
    (currentState == STATE_WARNING && (now / 500) % 2 == 0);

  digitalWrite(BUZZER_PIN, currentBuzzerOn ? HIGH : LOW);

  if (currentState != lastServoState) {
    currentServoAngle =
      currentState == STATE_NORMAL ? 0 :
      currentState == STATE_WARNING ? 45 :
      90;

    ventServo.write(currentServoAngle);
    lastServoState = currentState;

    Serial.printf("[SERVO] Posisi target: %d derajat\n", currentServoAngle);
  }
}

void evaluateStateAndActuators(unsigned long now) {
  float rs = readFilteredMQResistance();
  float ratio = rs / roActive;

  int rawSmokePPM = estimateGasPPM(ratio, SmokeCurve);
  int rawLpgPPM   = estimateGasPPM(ratio, LPGCurve);
  int rawCoPPM    = estimateGasPPM(ratio, COCurve);

  if (!gasFilterInitialized) {
    smoothedSmokePPM = (float)rawSmokePPM;
    smoothedLpgPPM   = (float)rawLpgPPM;
    smoothedCoPPM    = (float)rawCoPPM;
    gasFilterInitialized = true;
  } else {
    float dtSec = FAST_EVAL_INTERVAL_MS / 1000.0f;
    smoothedSmokePPM = applyGasSlewFilter(smoothedSmokePPM, (float)rawSmokePPM, SMOKE_MAX_RISE_PER_SEC, SMOKE_MAX_FALL_PER_SEC, dtSec);
    smoothedLpgPPM   = applyGasSlewFilter(smoothedLpgPPM,   (float)rawLpgPPM,   LPG_MAX_RISE_PER_SEC,   LPG_MAX_FALL_PER_SEC,   dtSec);
    smoothedCoPPM    = applyGasSlewFilter(smoothedCoPPM,    (float)rawCoPPM,    CO_MAX_RISE_PER_SEC,    CO_MAX_FALL_PER_SEC,    dtSec);
  }

  smokePPM = (int)roundf(smoothedSmokePPM);
  lpgPPM   = (int)roundf(smoothedLpgPPM);
  coPPM    = (int)roundf(smoothedCoPPM);

  int smokeWarnTrigger = (currentState >= STATE_WARNING)
    ? (int)(activeSmokeThreshold * 0.85f)
    : activeSmokeThreshold;

  int baseSmokeCritical = (activeSmokeThreshold * 4 > SMOKE_CRITICAL)
    ? (activeSmokeThreshold * 4)
    : SMOKE_CRITICAL;

  int smokeCritTrigger = (currentState == STATE_CRITICAL)
    ? (int)(baseSmokeCritical * 0.85f)
    : baseSmokeCritical;

  temperatureState = evaluateTemperatureState(temperatureState,
      dhtHasValidReading, isDhtFresh(now), lastValidTemp, warningSetpoint);

  reasonDhtFault = isDhtFault(now);
  reasonTempWarning = temperatureState >= STATE_WARNING;
  reasonTempCritical = temperatureState == STATE_CRITICAL;
  reasonSmokeWarning = smokePPM >= smokeWarnTrigger;
  reasonSmokeCritical = smokePPM >= smokeCritTrigger;

  const bool critical = reasonTempCritical || reasonSmokeCritical;
  const bool warning = reasonDhtFault || reasonTempWarning || reasonSmokeWarning;

  SystemState measuredState = critical ? STATE_CRITICAL :
                              warning ? STATE_WARNING : STATE_NORMAL;

  if (!stateInitialized) {
    stateInitialized = true;
    currentState = measuredState;
    candidateState = measuredState;
    candidateSince = now;
    Serial.printf("[STATE] INIT -> %s\n", stateName(currentState));
    logStateReasons();
  } else {
    const unsigned long requiredMs = getConfirmationMs(currentState,
        measuredState, reasonDhtFault, reasonTempWarning);

    if (measuredState != candidateState || requiredMs != candidateConfirmMs) {
      candidateState = measuredState;
      candidateConfirmMs = requiredMs;
      candidateSince = now;
    }

    if (candidateState != currentState &&
        now - candidateSince >= candidateConfirmMs) {
      Serial.printf("[STATE] %s -> %s\n", stateName(currentState),
                    stateName(candidateState));
      currentState = candidateState;
      logStateReasons();
    }
  }

  updateActuators(now);

  if (currentState != lastPublishedState) {
    immediatePublishNeeded = true;
  }
}

void logSensorSummary() {
  const char* name = stateName(currentState);
  const char* dhtStatus = !dhtHasValidReading ? "NO_DATA" :
                         isDhtFresh(millis()) ? "VALID" : "STALE";

  Serial.printf(
    "[DATA] Temp=%.1f C, RH=%.1f %%, Set=%.1f C (%s), "
    "Smoke~%d/%d, LPG~%d, CO~%d (ADC=%d), Status=%s, Servo=%d, DHT=%s, Fail=%u\n",
    lastValidTemp,
    lastValidHum,
    warningSetpoint,
    usePotentiometer ? "potentiometer" : "manual",
    smokePPM,
    activeSmokeThreshold,
    lpgPPM,
    coPPM,
    mq2Raw,
    name,
    currentServoAngle,
    dhtStatus,
    (unsigned)dhtFailCount
  );
  logStateReasons();
}

// ============================================================
// BUFFER, MQTT LOKAL & ASYNC HTTPS VERCEL (CORE 0 TASK)
// ============================================================

void pushOfflineBuffer(const TelemetrySample& s) {
  offlineBuffer[offlineHead] = s;
  offlineHead = (offlineHead + 1) % OFFLINE_BUFFER_MAX;
  if (offlineCount == OFFLINE_BUFFER_MAX) {
    offlineTail = (offlineTail + 1) % OFFLINE_BUFFER_MAX;
  } else {
    offlineCount++;
  }
}

bool sendSampleMQTT(const TelemetrySample& s, bool isReplay, int remainingBuffer) {
  if (!mqttClient.connected()) return false;

  char configPart[96] = "";
  if (activeConfigId.length() > 0) {
    snprintf(configPart, sizeof(configPart), ",\"configId\":\"%s\"", activeConfigId.c_str());
  }

  char payload[512];
  snprintf(
    payload,
    sizeof(payload),
    "{\"id\":\"%s\","
    "\"ts\":%llu,"
    "\"temperature\":%.1f,"
    "\"humidity\":%.1f,"
    "\"smoke\":%d,"
    "\"lpg\":%d,"
    "\"co\":%d,"
    "\"setpoint\":%.1f,"
    "\"setpointMode\":\"%s\","
    "\"smokeThreshold\":%d"
    "%s,"
    "\"bufferCount\":%d,"
    "\"replay\":%s,"
    "\"actuators\":{\"servo\":%d,\"buzzer\":%s,\"led\":\"%s\"},"
    "\"telegramSent\":false}",
    s.id,
    s.ts,
    s.temperature,
    s.humidity,
    s.smoke,
    s.lpg,
    s.co,
    s.setpoint,
    s.isPotMode ? "potentiometer" : "manual",
    s.smokeThreshold,
    configPart,
    remainingBuffer,
    isReplay ? "true" : "false",
    s.servo,
    s.buzzer ? "true" : "false",
    s.led
  );

  if (mqttClient.publish(topicTelemetry.c_str(), payload)) {
    Serial.print("[MQTT] Terkirim: ");
    Serial.println(payload);
    return true;
  }
  return false;
}

bool sendSampleVercelBlocking(const TelemetrySample& s) {
  if (WiFi.status() != WL_CONNECTED) return false;

  float safeTemp = constrain(s.temperature, -40.0f, 80.0f);
  float safeHum  = constrain(s.humidity, 0.0f, 100.0f);
  int   safeSmoke = constrain(s.smoke, 0, 100000);
  float safeSet  = constrain(s.setpoint, 0.0f, 80.0f);
  int   safeServo = constrain(s.servo, 0, 180);
  const char* evType = s.isReplay ? "BUFFER_SYNC" : s.eventType;

  char payload[384];
  snprintf(
    payload,
    sizeof(payload),
    "{\"eventId\":\"%s\","
    "\"deviceId\":\"%s\","
    "\"ts\":%llu,"
    "\"temperature\":%.1f,"
    "\"humidity\":%.1f,"
    "\"smoke\":%d,"
    "\"setpoint\":%.1f,"
    "\"status\":\"%s\","
    "\"eventType\":\"%s\","
    "\"source\":\"device\","
    "\"replay\":%s,"
    "\"actuators\":{\"servo\":%d,\"buzzer\":%s,\"led\":\"%s\"}}",
    s.id,
    INGEST_SOURCE_ID,
    s.ts,
    safeTemp,
    safeHum,
    safeSmoke,
    safeSet,
    s.status,
    evType,
    s.isReplay ? "true" : "false",
    safeServo,
    s.buzzer ? "true" : "false",
    s.led
  );

  WiFiClientSecure secureClient;
  secureClient.setInsecure();

  HTTPClient http;
  http.setTimeout(3500);
  http.setReuse(false);

  if (!http.begin(secureClient, VERCEL_INGEST_URL)) {
    Serial.println("[INGEST] Gagal inisialisasi koneksi HTTPS.");
    return false;
  }

  http.addHeader("Content-Type", "application/json");
  http.addHeader("x-ingest-source", INGEST_SOURCE_ID);
  String authHeader = String("Bearer ") + INGEST_TOKEN;
  http.addHeader("Authorization", authHeader);

  int httpCode = http.POST((uint8_t*)payload, strlen(payload));
  if (httpCode > 0) {
    String resp = http.getString();
    Serial.printf("[INGEST] HTTP %d: %s\n", httpCode, resp.c_str());
    http.end();
    return (httpCode == 200 || httpCode == 201);
  } else {
    Serial.printf("[INGEST] Error HTTP: %s\n", http.errorToString(httpCode).c_str());
    http.end();
    return false;
  }
}

void vercelIngestTask(void* parameter) {
  TelemetrySample item;
  for (;;) {
    if (xQueueReceive(vercelQueue, &item, portMAX_DELAY) == pdTRUE) {
      if (WiFi.status() == WL_CONNECTED) {
        sendSampleVercelBlocking(item);
      }
      vTaskDelay(pdMS_TO_TICKS(10));
    }
  }
}

void enqueueVercelSample(const TelemetrySample& s) {
  if (vercelQueue == nullptr) return;
  if (xQueueSend(vercelQueue, &s, 0) != pdTRUE) {
    TelemetrySample dropped;
    xQueueReceive(vercelQueue, &dropped, 0);
    xQueueSend(vercelQueue, &s, 0);
  }
}

void flushOfflineBuffer() {
  if (!mqttClient.connected() || offlineCount == 0) {
    syncRequested = false;
    return;
  }

  while (offlineCount > 0 && mqttClient.connected()) {
    TelemetrySample s = offlineBuffer[offlineTail];
    s.isReplay = true;
    int nextCount = offlineCount - 1;
    if (sendSampleMQTT(s, true, nextCount)) {
      enqueueVercelSample(s);
      offlineTail = (offlineTail + 1) % OFFLINE_BUFFER_MAX;
      offlineCount = nextCount;
      delay(5);
    } else {
      break;
    }
  }
  syncRequested = false;
}

TelemetrySample buildCurrentSample(bool isStateChange) {
  sampleSeq++;
  TelemetrySample s;
  snprintf(s.id, sizeof(s.id), "%s-%lu", bootId, (unsigned long)sampleSeq);
  s.ts = getEpochMillis();
  s.temperature = lastValidTemp;
  s.humidity = lastValidHum;
  s.smoke = smokePPM;
  s.lpg = lpgPPM;
  s.co = coPPM;
  s.setpoint = warningSetpoint;
  s.isPotMode = usePotentiometer;
  s.smokeThreshold = activeSmokeThreshold;
  s.servo = currentServoAngle;
  s.buzzer = currentBuzzerOn;
  s.isReplay = false;

  const char* ledColor =
    currentState == STATE_NORMAL ? "green" :
    currentState == STATE_WARNING ? "yellow" :
    "red";
  strcpy(s.led, ledColor);
  strcpy(s.status, stateName(currentState));

  if (sampleSeq == 1) {
    strcpy(s.eventType, "DEVICE_BOOT");
  } else if (isStateChange) {
    strcpy(s.eventType, "STATE_CHANGE");
  } else {
    strcpy(s.eventType, "TELEMETRY");
  }
  return s;
}

void publishPotUpdateMQTT() {
  if (!mqttClient.connected()) return;
  uint64_t tsMillis = getEpochMillis();
  if (tsMillis == 0) return;

  TelemetrySample s = buildCurrentSample(false);
  sendSampleMQTT(s, false, offlineCount);
}

void publishTelemetry() {
  uint64_t tsMillis = getEpochMillis();
  if (tsMillis == 0) {
    if (WiFi.status() == WL_CONNECTED && millis() - lastHttpTimeSync >= 5000) {
      lastHttpTimeSync = millis();
      syncTimeFromHTTP();
      tsMillis = getEpochMillis();
    }
    if (tsMillis == 0) {
      Serial.println("[TIME] Menunggu sinkronisasi jam NTP/HTTP...");
      return;
    }
  }

  bool isStateChange = (currentState != lastPublishedState);
  TelemetrySample s = buildCurrentSample(isStateChange);
  lastPublishedState = currentState;

  if (WiFi.status() == WL_CONNECTED) {
    if (offlineCount > 0 && mqttClient.connected()) {
      flushOfflineBuffer();
    }
    bool mqttOk = sendSampleMQTT(s, false, offlineCount);
    enqueueVercelSample(s);

    if (!mqttOk && !mqttClient.connected()) {
      pushOfflineBuffer(s);
    }
  } else {
    pushOfflineBuffer(s);
    Serial.printf("[BUFFER] Offline, sampel disimpan (%d/%d)\n", offlineCount, OFFLINE_BUFFER_MAX);
  }
}

// ============================================================
// SETUP
// ============================================================

void setup() {
  Serial.begin(115200);
  delay(300);

  uint32_t chipHex = (uint32_t)(ESP.getEfuseMac() & 0xFFFF);
  uint32_t randHex = (uint32_t)(esp_random() & 0xFFFF);
  snprintf(bootId, sizeof(bootId), "boot-%04x%04x", (unsigned int)chipHex, (unsigned int)randHex);

  topicTelemetry = String(MQTT_BASE_TOPIC) + "/telemetry";
  topicConfig    = String(MQTT_BASE_TOPIC) + "/config";
  topicSync      = String(MQTT_BASE_TOPIC) + "/sync";

  Serial.println();
  Serial.println("=== ThermoGuard CPS ===");

  pinMode(LED_GREEN_PIN, OUTPUT);
  pinMode(LED_YELLOW_PIN, OUTPUT);
  pinMode(LED_RED_PIN, OUTPUT);
  pinMode(BUZZER_PIN, OUTPUT);

  digitalWrite(LED_GREEN_PIN, LOW);
  digitalWrite(LED_YELLOW_PIN, LOW);
  digitalWrite(LED_RED_PIN, LOW);
  digitalWrite(BUZZER_PIN, LOW);

  analogReadResolution(12);
  analogSetPinAttenuation(MQ2_PIN, ADC_11db);
  analogSetPinAttenuation(POT_PIN, ADC_11db);

  dht.begin();

  ESP32PWM::allocateTimer(0);
  ventServo.setPeriodHertz(50);
  ventServo.attach(SERVO_PIN, 500, 2400);

  currentServoAngle = 0;
  ventServo.write(currentServoAngle);
  lastServoState = STATE_NORMAL;

  WiFi.mode(WIFI_STA);
  WiFi.setAutoReconnect(true);

  Serial.print("[WiFi] Menghubungkan ke SSID: ");
  Serial.println(WIFI_SSID);
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);

  configTime(0, 0, "pool.ntp.org", "time.google.com", "time.cloudflare.com");
  lastWiFiAttempt = millis();

  mqttClient.setServer(MQTT_SERVER, MQTT_PORT);
  mqttClient.setCallback(mqttCallback);
  mqttClient.setSocketTimeout(1);
  mqttClient.setKeepAlive(15);
  mqttClient.setBufferSize(1024);

  vercelQueue = xQueueCreate(32, sizeof(TelemetrySample));
  xTaskCreatePinnedToCore(
    vercelIngestTask,
    "VercelIngest",
    8192,
    nullptr,
    1,
    &vercelTaskHandle,
    0
  );

  calibrateMQ2Baseline();

  unsigned long now = millis();
  updatePotSetpoint(now);
  updateDHTSensor(now);
  now = millis();
  evaluateStateAndActuators(now);
  lastFastEval = now;
  logSensorSummary();
  lastSensorRead = now;
  lastPublishedState = currentState;

  Serial.println("[SYSTEM] Local FSM + Async Vercel Ingest aktif.");
}

// ============================================================
// LOOP
// ============================================================

void loop() {
  unsigned long now = millis();

  updatePotSetpoint(now);
  updateDHTSensor(now);
  now = millis();
  if (now - lastFastEval >= FAST_EVAL_INTERVAL_MS) {
    lastFastEval = now;
    evaluateStateAndActuators(now);
  }

  maintainWiFi(millis());
  maintainMQTT(millis());
  if (syncRequested) {
    flushOfflineBuffer();
  }
  now = millis();

  if (immediatePublishNeeded && WiFi.status() == WL_CONNECTED && (now - lastImmediatePublish >= 250)) {
    immediatePublishNeeded = false;
    potPublishNeeded = false;
    lastImmediatePublish = now;
    lastSensorRead = now;
    logSensorSummary();
    publishTelemetry();
  }

  // Kirim pembaruan instan ke dashboard saat potensio digeser >= 0.12 C
  if (potPublishNeeded && (now - lastPotPublish >= 150)) {
    potPublishNeeded = false;
    lastPotPublish = now;
    publishPotUpdateMQTT();
  }

  if (configNeedsAck && mqttClient.connected()) {
    configNeedsAck = false;
    publishTelemetry();
  }

  if (now - lastSensorRead >= sampleIntervalMs) {
    lastSensorRead = now;
    logSensorSummary();
    publishTelemetry();
  }

  delay(2);
}