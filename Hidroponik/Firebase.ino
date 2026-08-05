// Mengatur kredensial dan memulai koneksi ke Firebase Realtime Database
void initFirebase() {
  config.api_key = API_KEY;
  config.database_url = DATABASE_URL;
  config.token_status_callback = tokenStatusCallback;

  Firebase.reconnectNetwork(true);
  fbdo.setBSSLBufferSize(4096, 1024);

  Serial.print("Sign up anonymous user... ");
  if (Firebase.signUp(&config, &auth, "", "")) {
    Serial.println("berhasil");
  } else {
    Serial.printf("gagal: %s\n", config.signer.signupError.message.c_str());
  }

  Firebase.begin(&config, &auth);
}

// Mengirim data sensor & status terkini ke Firebase (node /realtime)
void sendRealtimeData() {
  if (!Firebase.ready()) {
    Serial.println("⏳ Firebase belum ready, skip kirim data");   // ← tambahan sementara
    return;
  }

  DateTime now = rtc.now();
  timestamp = now.unixtime();

  bool valveNutrisiAktif = digitalRead(VALVE_NUT_A) == HIGH;
  bool valveAirAktif = digitalRead(VALVE_WATER) == HIGH;

  FirebaseJson json;

  json.set("temp", valTemp);
  json.set("voltPH", volts0);
  json.set("ph", valPH);
  json.set("voltTDS", volts1);
  json.set("tds", valTDS);
  json.set("tdsMin", tdsMin);
  json.set("tdsMax", tdsMax);
  json.set("statusNutrisi", isInjecting ? "Menambah" : (isWaitingMix ? "Mixing" : "Ideal"));
  json.set("ts", timestamp);
  json.set("dist", distance);
  json.set("vol", volWater);
  json.set("fase", faseToString(faseState));
  json.set("valveNtr", valveNutrisiAktif ? "ON" : "OFF");
  json.set("valveWtr", valveAirAktif ? "ON" : "OFF");
  json.set("date", formatTimestamp(timestamp));

  if (!Firebase.setJSON(fbdo, "/realtime", json)) {
    Serial.print(F("Failed to send realtime data: "));
    Serial.println(fbdo.errorReason().c_str());
  }else {
    Serial.println("✅ Berhasil kirim data realtime");   // ← tambahan sementara
  }
}

// Simpan histori ke Firebase setiap 10 menit (dipanggil dari Hidroponik.ino)
void sendHistoryData() {
  if (!Firebase.ready()) return;

  FirebaseJson histJson;
  histJson.set("ph", valPH);
  histJson.set("tds", valTDS);
  histJson.set("temp", valTemp);
  histJson.set("vol", volWater);
  histJson.set("ts", timestamp);
  histJson.set("date", formatTimestamp(timestamp));

  String path = "/history/" + String(timestamp);

  if (!Firebase.setJSON(fbdo, path.c_str(), histJson)) {
    Serial.print(F("Failed to send history data: "));
    Serial.println(fbdo.errorReason().c_str());
  } else {
    Serial.println(F("History data saved."));
  }
}

