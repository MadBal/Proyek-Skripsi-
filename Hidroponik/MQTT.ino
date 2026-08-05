#include <Arduino.h>

// Mendaftarkan fungsi callback MQTT (connect, disconnect, pesan masuk)
void initMQTT() {
  mqttClient.onConnect(onMqttConnect);
  mqttClient.onDisconnect(onMQTTDisconnect);
  mqttClient.onMessage(onMQTTMessage);
  mqttClient.setServer(MQTT_HOST, MQTT_PORT);
}

void connectToMQTT() {
  Serial.println(F("Connecting to MQTT..."));
  mqttClient.connect();
}

void onMqttConnect(bool sessionPresent) {
  Serial.println(F("Connected to MQTT broker."));
  mqttClient.subscribe(mqttTopicCmd.c_str(), 1);
  Serial.println(F("Subscribed to topic cmd"));
}

void onMQTTDisconnect(AsyncMqttClientDisconnectReason reason) {
  (void)reason;
  Serial.println(F("Disconnected from MQTT."));
  if (WiFi.isConnected()) {
    xTimerStart(mqttReconnectTimer, 0);
  }
}

// Menangani perintah masuk dari aplikasi (format JSON) via topik MQTT "cmd"
void onMQTTMessage(char* topic, char* payload, AsyncMqttClientMessageProperties properties, size_t len, size_t index, size_t total) {
  String message = "";
  for (size_t i = 0; i < len; i++) {
    message += (char)payload[i];
  }

  Serial.print("Pesan Masuk: ");
  Serial.println(message);

  JsonDocument data;
  DeserializationError error = deserializeJson(data, message);

  if (!error) {
    String cmd = data["cmd"];

    // A. Logika Mode Sistem
    if (cmd == "set_auto") {
      isAutoMode = true;
      isFilling = false;
      isFillingCrisis = false;
      isFillingDilute = false;

      digitalWrite(VALVE_WATER, LOW);
      digitalWrite(VALVE_NUT_A, LOW);
      digitalWrite(VALVE_NUT_B, LOW);

      statusValveAir = "OFF";
      statusValveNutrisi = "OFF";

      Serial.println("Masuk AUTO: semua valve dimatikan (reset).");
      publishRealtime();
    }
    else if (cmd == "set_manual") {
      isAutoMode = false;
      isFilling = false;
      isFillingCrisis = false;
      isFillingDilute = false;
      Serial.println("MODE: MANUAL");
      publishRealtime();
    }

    // B. Logika Pilih Fase
    else if (cmd == "fase" || cmd == "_setFase") {
      if (data.containsKey("fase")) {
        String fs = data["fase"].as<String>();
        saveFaseConfig(fs);
        if (fs == "FASE AWAL") faseState = FASE_AWAL;
        else if (fs == "FASE BERBUNGA") faseState = FASE_BERBUNGA;
        else if (fs == "FASE PEMBESARAN BUAH") faseState = FASE_PEMBESARAN_BUAH;
        Serial.print("Fase Diperbarui: ");
        Serial.println(fs);
      }
      if (data.containsKey("tdsMin")) tdsMin = data["tdsMin"].as<int>();
      if (data.containsKey("tdsMax")) tdsMax = data["tdsMax"].as<int>();
    }

    // C. Logika Ambang Batas TDS
    else if (cmd == "tds") {
      tdsMin = data["tdsMin"].as<int>();
      tdsMax = data["tdsMax"].as<int>();
      saveTdsConfig(tdsMin, tdsMax);
      Serial.println("Threshold TDS Diperbarui");
    }

    // D. Logika Jarak Tandon
    else if (cmd == "distance") {
      distEmpty = data["distEmpty"].as<int>();
      distFuel = data["distFull"].as<int>(); // nama variabel internal "distFuel", key JSON tetap "distFull"
      saveDistConfig(distEmpty, distFuel);
      Serial.println("Kapasitas Tandon Diperbarui");
    }

    // E. Konfigurasi Durasi Pompa Nutrisi & Jeda Pencampuran
    else if (cmd == "pulse") {
      pulseDuration = data["pulseDuration"].as<unsigned long>();
      mixingWait = data["mixingWait"].as<unsigned long>();
      savePulseConfig(pulseDuration, mixingWait);
      Serial.printf("Pulse: %lums, Mixing: %lums\n", pulseDuration, mixingWait);
    }

    // F. Logika Valve Manual
    else if (cmd == "manual_valve") {
      if (!isAutoMode) {
        String type = data["type"];
        String state = data["state"];
        if (type == "nutrisi") {
          digitalWrite(VALVE_NUT_A, (state == "ON" ? HIGH : LOW));
          digitalWrite(VALVE_NUT_B, (state == "ON" ? HIGH : LOW));
          statusValveNutrisi = state;
        } else if (type == "air") {
          digitalWrite(VALVE_WATER, (state == "ON" ? HIGH : LOW));
          statusValveAir = state;
          isFilling = (state == "ON");
          isFillingCrisis = false;
          isFillingDilute = false;
        }
      }
    }

    publishRealtime();

  } else {
    if (message.indexOf("set_auto") >= 0) {
      isAutoMode = true;
      isFilling = false;
      isFillingCrisis = false;
      isFillingDilute = false;
    }
    else if (message.indexOf("set_manual") >= 0) {
      isAutoMode = false;
      isFilling = false;
      isFillingCrisis = false;
      isFillingDilute = false;
    }
    publishRealtime();
  }
}

// Mengirim status sistem terkini ke broker MQTT untuk ditampilkan aplikasi
void publishRealtime() {
  DateTime now = rtc.now();

  bool vNtr = (digitalRead(VALVE_NUT_A) == HIGH);
  bool vWtr = (digitalRead(VALVE_WATER) == HIGH);

  JsonDocument data;
  data["temp"] = valTemp;
  data["ph"] = valPH;
  data["tds"] = valTDS;
  data["vol"] = volWater;
  data["dist"] = distance;

  data["isAutoMode"] = isAutoMode;
  data["fase"] = faseState;
  data["tdsMin"] = tdsMin;
  data["tdsMax"] = tdsMax;
  data["statusValveNutrisi"] = statusValveNutrisi;
  data["statusValveAir"] = statusValveAir;
  data["distEmpty"] = distEmpty;
  data["distFull"] = distFuel; // key JSON keluar tetap "distFull" agar konsisten dengan aplikasi
  data["pulseDuration"] = pulseDuration;
  data["mixingWait"] = mixingWait;

  data["valveNtr"] = vNtr ? "ON" : "OFF";
  data["valveWtr"] = vWtr ? "ON" : "OFF";
  data["date"] = formatTimestamp(now.unixtime());

  String payload;
  serializeJson(data, payload);

  mqttClient.publish(mqttTopicStatus.c_str(), 1, true, payload.c_str());
  Serial.println(F("MQTT: Data Status Terkirim"));
}

