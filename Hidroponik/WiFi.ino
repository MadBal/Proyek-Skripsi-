// Mengatur mode dan parameter koneksi Wi-Fi sebelum terhubung
void initWiFi() {
  WiFi.mode(WIFI_AP_STA);
  WiFi.setAutoReconnect(true);
  WiFi.setSleep(false);
  WiFi.setTxPower(WIFI_POWER_19_5dBm);
  WiFi.onEvent(WiFiEvent);
}

void connectToWiFi() {
  Serial.println(SSID_STA);
  Serial.println(PASSWORD_STA);

  WiFi.begin(SSID_STA, PASSWORD_STA);
}

// Menangani perubahan status koneksi Wi-Fi (terhubung, terputus, dll.)
void WiFiEvent(WiFiEvent_t event) {
  switch (event) {

    case ARDUINO_EVENT_WIFI_READY:
      Serial.println(F("WiFi ready"));
      break;

    case ARDUINO_EVENT_WIFI_STA_START:
      Serial.println(F("WiFi STA starting"));
      break;

    case ARDUINO_EVENT_WIFI_STA_CONNECTED:
      Serial.println(F("WiFi STA connected"));
      break;

    case ARDUINO_EVENT_WIFI_STA_GOT_IP6:
    case ARDUINO_EVENT_WIFI_STA_GOT_IP:
      Serial.println(F("WiFi connected"));
      Serial.print(F("IP address: "));
      Serial.println(WiFi.localIP());
      connectToMQTT();
      break;

    case ARDUINO_EVENT_WIFI_STA_LOST_IP:
      Serial.println(F("WiFi lost IP"));
      WiFi.reconnect();
      break;

    case ARDUINO_EVENT_WIFI_STA_DISCONNECTED:
      Serial.println(F("WiFi lost connection"));
      xTimerStop(mqttReconnectTimer, 0);
      break;

    default:
      break;
  }
}

