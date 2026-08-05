#include <ArduinoJson.h>
#include <Arduino.h>
#include <Preferences.h>
#include <WiFi.h>
#include <Adafruit_ADS1X15.h>
#include <RTClib.h>
#include <Wire.h>
#include <OneWire.h>
#include <DallasTemperature.h>
#include <LiquidCrystal_I2C.h>
#include <ESPAsyncWebServer.h>
#include <AsyncMQTT_ESP32.h>
#include <Ticker.h>
#include <FirebaseESP32.h>
#include <addons/TokenHelper.h>
#include <addons/RTDBHelper.h>
#include "Pins.h"

// Didefinisikan juga di sini (bukan cuma di Sensor.ino) karena Arduino selalu
// menggabungkan Hidroponik.ino LEBIH DULU sebelum file .ino lainnya — kalau
// hanya didefinisikan di Sensor.ino, setup() di bawah ini belum bisa "melihat"
// nilainya saat dikompilasi. Nilainya harus selalu sama dengan yang di Sensor.ino.
#define FILTER_SAMPLES 17

// ─── State logika kontrol otomatis (pengisian nutrisi & air) ───
unsigned long lastNutrientAction = 0;
bool isInjecting = false;
bool isWaitingMix = false;
bool isAutoMode = true;

// ─── Flag penyebab pompa air ON ─────────────────────────────────────────────
bool isFilling = false;       // true = pompa air sedang ON
bool isFillingCrisis = false; // true = penyebabnya air kritis (<15%)
bool isFillingDilute = false; // true = penyebabnya TDS tinggi (pengenceran)

// Debounce pompa air — pompa tidak OFF sebelum kondisi stabil 5 detik
unsigned long fillingOffTimer = 0;
bool fillingOffPending = false;
const unsigned long FILLING_OFF_DELAY = 5000; // 5 detik

// Jeda setelah pengenceran selesai — tunggu air tercampur dulu
bool isWaitingDiluteMix = false;
unsigned long diluteMixTimer = 0;
const unsigned long DILUTE_MIX_WAIT = 60000; // 60 detik

// Pulse tetap untuk pengisian pengenceran — durasi ON tidak lagi menunggu
// pembacaan TDS (tidak akurat saat air masih mengalir), tapi dibatasi waktu
// tetap seperti pola pompa nutrisi. TDS dicek ulang setelah jeda mixing di atas.
unsigned long diluteFillStartTime = 0;
const unsigned long DILUTE_PULSE_DURATION = 15000; // 15 detik

// Jeda stabilisasi TDS setelah nutrisi selesai — tunggu 10 menit sebelum pengenceran boleh jalan
bool isWaitingTdsStable = false;
unsigned long tdsStableTimer = 0;
const unsigned long TDS_STABLE_WAIT = 600000; // 10 menit

// ─── Jeda pemanasan sistem setelah boot — otomatisasi tidak boleh bertindak ───
// sebelum ini lewat, apa pun nilai sensornya. Lapisan pengaman terhadap
// pembacaan awal yang belum tentu stabil (buffer filter baru terisi, dsb).
unsigned long systemStartTime = 0;
const unsigned long WARMUP_PERIOD = 20000; // 20 detik setelah setup() selesai

void onMQTTMessage(char* topic, char* payload, AsyncMqttClientMessageProperties properties, size_t len, size_t index, size_t total);
void publishRealtime();
void sendRealtimeData();
void sendHistoryData();
void resetPHFilter();
void resetTDSFilter();

unsigned long pulseDuration = 10000;
unsigned long mixingWait = 90000;

Preferences prefs;
AsyncWebServer server(80);
Adafruit_ADS1115 ads;
LiquidCrystal_I2C lcd(0x27, 20, 4);
RTC_DS3231 rtc;

AsyncMqttClient mqttClient;
TimerHandle_t mqttReconnectTimer;

OneWire ds(TEMP);
DallasTemperature ds18b20(&ds);

const char* MQTT_HOST = "broker.emqx.io";
uint16_t MQTT_PORT = 1883;
String mqttTopicCmd = "hydroponic/iqbal/cmd";
String mqttTopicStatus = "hydroponic/iqbal/status";

#define API_KEY "AIzaSyC4CLgeNeXs0XABMKTB2XCYq-6c0AYuoDg"
#define DATABASE_URL "melon-hydro-monitor-default-rtdb.asia-southeast1.firebasedatabase.app"
#define PROVISIONING_TOKEN "hK9mXz3pQwR7vLt2Yn8cJf5B"

FirebaseData fbdo;
FirebaseAuth auth;
FirebaseConfig config;

enum FaseState {
  FASE_AWAL,
  FASE_BERBUNGA,
  FASE_PEMBESARAN_BUAH
};

FaseState faseState = FASE_AWAL;

String statusValveNutrisi = "OFF";
String statusValveAir = "OFF";

// === WIFI AUTHENTICATION ===
String SSID_STA = "Hydroponic";
String PASSWORD_STA = "";

int16_t adc0, adc1;
float volts0, volts1, valTemp, valPH, phTarget;
int valTDS, tdsMin = 700, tdsMax = 900, volWater = 100, distance, distEmpty = 18, distFuel = 6;

unsigned long lastReadSensor = 0;
unsigned long lastLCDUpdate = 0;
unsigned long lastCheckSensor = 0;
unsigned long lastRealtimeUpdate = 0;
unsigned long lastHistoryUpdate = 0;
const unsigned long HISTORY_INTERVAL = 600000; // simpan histori tiap 10 menit

#define ArrayLength 20

float ph4Voltage = 3.87, ph7Voltage = 3.60, ph10Voltage = 3.32, kValueTds = 1.728, tdsFactor = 0.5;
unsigned long timestamp;

// ─── Relay gantian pH <-> TDS setiap 11 detik (mencegah polarisasi elektroda) ───
unsigned long lastSwitchTime = 0;
bool isReadingPH = true;

void setup(void) {
  initSerial();
  initPin();

  mqttReconnectTimer = xTimerCreate("mqttTimer", pdMS_TO_TICKS(2000), pdFALSE, (void*)0,
                                    reinterpret_cast<TimerCallbackFunction_t>(connectToMQTT));
  initConfig();
  initLCD();
  initADC();
  initWiFi();
  initWebServer();
  initMQTT();
  connectToWiFi();
  Serial.println("Menunggu WiFi terhubung...");
unsigned long wifiWaitStart = millis();
while (WiFi.status() != WL_CONNECTED && millis() - wifiWaitStart < 15000) {
  delay(200);
  Serial.print(".");
}
Serial.println();

if (WiFi.status() == WL_CONNECTED) {
  Serial.println("WiFi berhasil terhubung sebelum lanjut.");
} else {
  Serial.println("⚠ WiFi belum terhubung setelah 15 detik, lanjut tetap (NTP/Firebase mungkin gagal).");
}
  initRTC();       // Setelah WiFi konek agar NTP sync berhasil
  initFirebase();

  lcdPrintCenter(2, "Inisialisasi Sensor");
  lcd.setCursor(0, 3);

  valTemp = getTemp();

  // Kalibrasi awal pH — relay mode pH (jeda 4 detik agar elektroda settling dulu)
  digitalWrite(RELAY_SENSOR, HIGH);
  resetPHFilter();
  delay(4000);
  int countPH = 0;
  while (countPH < FILTER_SAMPLES) {  // isi penuh buffer (17 sampel), bukan cuma 10
    lcd.print("-");
    valPH = getPH();
    countPH++;
    delay(500);
  }

  // Kalibrasi awal TDS — relay mode TDS
  digitalWrite(RELAY_SENSOR, LOW);
  resetTDSFilter();
  delay(1500);
  lcd.setCursor(0, 3);  // reset kursor supaya tidak menyambung dari dash pH (cegah luber >20 kolom)
  int countTDS = 0;
  while (countTDS < FILTER_SAMPLES) {  // isi penuh buffer (17 sampel), bukan cuma 10
    lcd.print("-");
    valTDS = getTDS(valTemp);
    countTDS++;
    delay(500);
  }

  // Balik ke pH, mulai siklus gantian normal
  digitalWrite(RELAY_SENSOR, HIGH);
  resetPHFilter();
  isReadingPH = true;
  lastSwitchTime = millis();

  lcdClear(2);
  lcdClear(3);

  systemStartTime = millis();  // mulai hitung jeda pemanasan dari sini
}

void loop(void) {
  unsigned long currentMillis = millis();
  handleSerial();

  // --- PRIORITAS 1: KIRIM STATUS KE APP/WEB (MQTT) ---
  if (currentMillis - lastRealtimeUpdate >= 2000) {
    lastRealtimeUpdate = currentMillis;
    publishRealtime();
  }

  // --- PRIORITAS 2: RELAY pH <-> TDS (gantian penuh tiap 11 detik) ---
  if (currentMillis - lastSwitchTime >= 11000) {
    isReadingPH = !isReadingPH;
    lastSwitchTime = currentMillis;
    digitalWrite(RELAY_SENSOR, isReadingPH ? HIGH : LOW);

    // Buang sisa data filter dari mode sebelumnya — mencegah nilai transisi
    // (saat probe baru saja dapat/putus daya) ikut tercampur ke pembacaan baru.
    if (isReadingPH) {
      resetPHFilter();
    } else {
      resetTDSFilter();
    }
  }

  // Waktu settling SEBELUM pembacaan mulai dipercaya dan direkam ke filter.
  // pH diberi jeda lebih panjang karena elektroda kaca butuh waktu lebih lama
  // untuk stabil kembali setiap kali baru dapat daya, dibanding probe TDS.
  unsigned long settleDelay = isReadingPH ? 4000 : 1500;

  if (currentMillis - lastSwitchTime >= settleDelay) {
    if (currentMillis - lastReadSensor >= 200) {
      if (isReadingPH) {
        valPH = getPH();
      } else {
        valTDS = getTDS(valTemp);
      }
      lastReadSensor = currentMillis;
    }
  }

  // Suhu, jarak & LCD tidak lewat relay — tetap update tiap 1 detik terus-menerus
  if (currentMillis - lastLCDUpdate >= 1000) {
    lastLCDUpdate = currentMillis;
    valTemp = getTemp();
    getDistance();
    volWater = persenAir(distance);
    updateLCD();
  }

  // --- PRIORITAS 3: LOGIKA OTOMATIS (kontrol pengisian air & nutrisi) ---
  bool systemWarmedUp = (currentMillis - systemStartTime >= WARMUP_PERIOD);

  if (isAutoMode && systemWarmedUp) {

    // ── Kontrol Air ──────────────────────────────────────────────────────────
    if (!isFilling) {

      // Kondisi 1: Air kritis — nyalakan pompa, tidak peduli TDS
      if (volWater < 15) {
        isFilling = true;
        isFillingCrisis = true;
        isFillingDilute = false;
        fillingOffPending = false;
        digitalWrite(VALVE_WATER, HIGH);
        statusValveAir = "ON";
        Serial.printf("Air kritis (%d%%), pompa air ON.\n", volWater);
      }
      // Kondisi 2: TDS terlalu tinggi — nyalakan untuk pengenceran (pulsa tetap)
      else if (valTDS > tdsMax && volWater < 95 && !isWaitingDiluteMix && !isWaitingTdsStable) {
        isFilling = true;
        isFillingCrisis = false;
        isFillingDilute = true;
        fillingOffPending = false;
        diluteFillStartTime = currentMillis;
        digitalWrite(VALVE_WATER, HIGH);
        statusValveAir = "ON";
        Serial.printf("TDS tinggi (%d ppm), pengenceran ON (pulsa %lu detik).\n", valTDS, DILUTE_PULSE_DURATION / 1000);
      }
    }

    if (isFilling) {
      bool kondisiOff = false;

      if (isFillingCrisis) {
        kondisiOff = (volWater >= 95);
      } else if (isFillingDilute) {
        // Berhenti berdasarkan durasi pulsa tetap ATAU volume sudah aman —
        // BUKAN lagi menunggu valTDS <= tdsMax, karena pembacaan TDS saat
        // air masih mengalir tidak representatif (belum tercampur merata).
        // TDS yang sebenarnya baru dicek ulang setelah jeda mixing selesai.
        kondisiOff = (currentMillis - diluteFillStartTime >= DILUTE_PULSE_DURATION) || (volWater >= 95);
      }

      if (kondisiOff) {
        if (!fillingOffPending) {
          fillingOffPending = true;
          fillingOffTimer = currentMillis;
        }
        if (currentMillis - fillingOffTimer >= FILLING_OFF_DELAY) {
          isFilling = false;
          isFillingCrisis = false;

          if (isFillingDilute) {
            isFillingDilute = false;
            isWaitingDiluteMix = true;
            diluteMixTimer = currentMillis;
            Serial.printf("Pengenceran selesai, jeda mixing %lu detik.\n", DILUTE_MIX_WAIT / 1000);
          }

          fillingOffPending = false;
          digitalWrite(VALVE_WATER, LOW);
          statusValveAir = "OFF";
          Serial.printf("Pompa air OFF: vol %d%%, TDS %d ppm.\n", volWater, valTDS);
        }
      } else {
        fillingOffPending = false;
      }
    }

    if (isWaitingDiluteMix && (currentMillis - diluteMixTimer >= DILUTE_MIX_WAIT)) {
      isWaitingDiluteMix = false;
      Serial.println("Jeda mixing selesai, siap cek TDS lagi.");
    }

    // ── Kontrol Nutrisi (Injeksi pulsa) ─────────────────────────────────────
    if (valTDS < tdsMin && !isInjecting && !isWaitingMix) {
      digitalWrite(VALVE_NUT_A, HIGH);
      digitalWrite(VALVE_NUT_B, HIGH);
      isInjecting = true;
      lastNutrientAction = currentMillis;
    }

    if (isInjecting && (currentMillis - lastNutrientAction >= pulseDuration)) {
      digitalWrite(VALVE_NUT_A, LOW);
      digitalWrite(VALVE_NUT_B, LOW);
      isInjecting = false;
      isWaitingMix = true;
      lastNutrientAction = currentMillis;
    }

    if (isWaitingMix && (currentMillis - lastNutrientAction >= mixingWait)) {
      isWaitingMix = false;
      isWaitingTdsStable = true;
      tdsStableTimer = currentMillis;
      Serial.println("Mixing selesai, tunggu 10 menit stabilisasi TDS sebelum pengenceran.");
    }

    if (isWaitingTdsStable && (currentMillis - tdsStableTimer >= TDS_STABLE_WAIT)) {
      isWaitingTdsStable = false;
      Serial.println("TDS stabil, pengenceran boleh jalan jika diperlukan.");
    }
  }

  // --- PRIORITAS 4: KIRIM KE FIREBASE (Realtime) ---
  if (currentMillis - lastCheckSensor >= 5000) {
    lastCheckSensor = currentMillis;
    sendRealtimeData();
  }

  // --- PRIORITAS 5: SIMPAN HISTORI KE FIREBASE (tiap 10 menit) ---
  if (currentMillis - lastHistoryUpdate >= HISTORY_INTERVAL) {
    lastHistoryUpdate = currentMillis;
    sendHistoryData();
  }
}

