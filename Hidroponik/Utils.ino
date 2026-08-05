// Mengatur mode pin (input/output) dan kondisi awal relay/valve
void initPin() {
  // ------------ SETUP PIN MODE ------------
  pinMode(TRIG, OUTPUT);
  pinMode(ECHO, INPUT);
  // BUZZER & BUTTON_1-3: komponen fisik sudah terpasang di perangkat, disiapkan
  // untuk fitur kontrol manual langsung dari alat, namun belum diprogram/dipakai
  // pada versi sistem ini.
  pinMode(BUZZER, OUTPUT);
  pinMode(BUTTON_1, INPUT);
  pinMode(BUTTON_2, INPUT);
  pinMode(BUTTON_3, INPUT);
  pinMode(VALVE_NUT_A, OUTPUT);
  pinMode(VALVE_NUT_B, OUTPUT);
  pinMode(VALVE_WATER, OUTPUT);
  pinMode(RELAY_SENSOR, OUTPUT);
  // ------------ SETUP PIN MODE ------------

  digitalWrite(VALVE_NUT_A, LOW);
  digitalWrite(VALVE_NUT_B, LOW);
  digitalWrite(VALVE_WATER, LOW);
  digitalWrite(RELAY_SENSOR, HIGH); //default PH ON
}

// Konversi teks nama fase menjadi enum FaseState (dipakai internal firmware)
FaseState stringToFase(const String& s) {
  if (s == "FASE AWAL")                 return FASE_AWAL;
  else if (s == "FASE BERBUNGA")        return FASE_BERBUNGA;
  else if (s == "FASE PEMBESARAN BUAH") return FASE_PEMBESARAN_BUAH;
  else return FASE_AWAL;
}

// Konversi enum FaseState menjadi teks nama fase (untuk ditampilkan/dikirim)
const char* faseToString(FaseState s) {
  switch (s) {
    case FASE_AWAL:             return "FASE AWAL";
    case FASE_BERBUNGA:         return "FASE BERBUNGA";
    case FASE_PEMBESARAN_BUAH:  return "FASE PEMBESARAN BUAH";
    default:                    return "FASE AWAL";
  }
}

