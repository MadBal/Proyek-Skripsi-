void initSerial() {
  Serial.begin(115200);
}

// Menangani perintah debug via Serial Monitor: /syncTime, /restart, /info
void handleSerial() {
  if (Serial.available() > 0) {
    String data = Serial.readStringUntil('\n');
    if (data.equals("/syncTime")) {
      syncRtcFromNTP();
    } else if (data.equals("/restart")) {
      ESP.restart();
    } else if (data.equals("/info")) {
      Serial.printf("Fase: %s, TDS Min: %i, TDS Max: %i\n", faseToString(faseState), tdsMin, tdsMax);
    }
  }
}

