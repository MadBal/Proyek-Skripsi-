// Memuat seluruh konfigurasi tersimpan (WiFi, kalibrasi, fase, dll.) dari NVS
void initConfig() {
  loadWiFiConfig(SSID_STA, PASSWORD_STA);
  loadConfig();
}

void saveWiFiConfig(String ssid, String pass) {
  prefs.begin("config", false);
  prefs.putString("ssid", ssid);
  prefs.putString("pass", pass);
  prefs.end();
}

void loadWiFiConfig(String &ssid, String &pass) {
  prefs.begin("config", true);
  ssid = prefs.getString("ssid", "Hydroponic");
  pass = prefs.getString("pass", "");
  prefs.end();
}

void savePHConfig(float ph4Voltage, float ph7Voltage, float ph10Voltage) {
  prefs.begin("config", false);
  prefs.putFloat("ph4Voltage", ph4Voltage);
  prefs.putFloat("ph7Voltage", ph7Voltage);
  prefs.putFloat("ph10Voltage", ph10Voltage);
  prefs.end();
}

void saveTDSConfig(float kValueTds) {
  prefs.begin("config", false);
  prefs.putFloat("kValueTds", kValueTds);
  prefs.end();
}

// Menyimpan fase pertumbuhan & memperbarui ambang batas TDS sesuai fase
void saveFaseConfig(String fase) {
  prefs.begin("config", false);

  if (fase == "FASE AWAL") {
    tdsMin = 700;
    tdsMax = 900;
  } else if (fase == "FASE BERBUNGA") {
    tdsMin = 900;
    tdsMax = 1300;
  } else if (fase == "FASE PEMBESARAN BUAH") {
    tdsMin = 1300;
    tdsMax = 1700;
  }

  prefs.putString("fase", fase);
  prefs.putInt("tdsMin", tdsMin);
  prefs.putInt("tdsMax", tdsMax);
  prefs.end(); // tutup NVS dulu sebelum panggil fungsi lain

  publishRealtime(); // baru kirim data setelah NVS tertutup
  Serial.println("Konfigurasi Fase Berhasil Disimpan & Dikirim");
}

void saveTdsConfig(int setTdsMin, int setTdsMax) {
  prefs.begin("config", false);
  prefs.putInt("tdsMin", setTdsMin);
  prefs.putInt("tdsMax", setTdsMax);
  prefs.end();
}

void saveDistConfig(int setDistEmpty, int setDistFuel) {
  prefs.begin("config", false);
  prefs.putInt("distEmpty", setDistEmpty);
  prefs.putInt("distFuel", setDistFuel);
  prefs.end();
}

void savePulseConfig(unsigned long setPulseDuration, unsigned long setMixingWait) {
  prefs.begin("config", false);
  prefs.putULong("pulseDur", setPulseDuration);
  prefs.putULong("mixWait", setMixingWait);
  prefs.end();
}

void loadConfig() {
  prefs.begin("config", true);
  String fase = prefs.getString("fase", "FASE AWAL");
  tdsMin = prefs.getInt("tdsMin", tdsMin);
  tdsMax = prefs.getInt("tdsMax", tdsMax);
  distEmpty = prefs.getInt("distEmpty", distEmpty);
  distFuel = prefs.getInt("distFuel", distFuel);
  ph4Voltage = prefs.getFloat("ph4Voltage", ph4Voltage);
  ph7Voltage = prefs.getFloat("ph7Voltage", ph7Voltage);
  ph10Voltage = prefs.getFloat("ph10Voltage", ph10Voltage);
  kValueTds = prefs.getFloat("kValueTds", kValueTds);
  faseState = stringToFase(fase);
  pulseDuration = prefs.getULong("pulseDur", pulseDuration);
  mixingWait = prefs.getULong("mixWait", mixingWait);
  prefs.end();
}

