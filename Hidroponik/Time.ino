bool syncSystemClockFromNTP() {
  if (!WiFi.isConnected()) {
    Serial.println(F("❌ WiFi not connected, skip NTP sync"));
    return false;
  }
  configTime(0, 0, "pool.ntp.org");

  struct tm timeinfo;
  int retry = 0;
  while (!getLocalTime(&timeinfo) && retry < 10) {
    Serial.println(F("❌ Gagal mendapatkan waktu NTP"));
    retry++;
    delay(500);
  }
  if (retry >= 10) return false;

  Serial.println(F("✅ Waktu NTP berhasil didapat:"));
  Serial.println(&timeinfo, "%A, %d %B %Y %H:%M:%S");
  return true;
}

void syncRtcFromNTP() {
  if (!syncSystemClockFromNTP()) return;

  struct tm timeinfo;
  getLocalTime(&timeinfo);
  rtc.adjust(DateTime(
               timeinfo.tm_year + 1900,
               timeinfo.tm_mon + 1,
               timeinfo.tm_mday,
               timeinfo.tm_hour,
               timeinfo.tm_min,
               timeinfo.tm_sec));

  Serial.println(F("⏰ RTC berhasil disinkronkan dengan NTP"));
}

String formatTimestamp(time_t ts) {
  ts += 8 * 3600; // 8 jam (WITA)

  struct tm* tm_info = gmtime(&ts);

  const char* namaBulan[] = {
    "Januari", "Februari", "Maret", "April", "Mei", "Juni",
    "Juli", "Agustus", "September", "Oktober", "November", "Desember"
  };

  const char* namaHari[] = {
    "Minggu", "Senin", "Selasa", "Rabu", "Kamis", "Jumat", "Sabtu"
  };

  char jamStr[9];
  sprintf(jamStr, "%02d:%02d:%02d", tm_info->tm_hour, tm_info->tm_min, tm_info->tm_sec);

  int hari = tm_info->tm_wday;
  int tanggal = tm_info->tm_mday;
  int bulan = tm_info->tm_mon; // 0–11
  int tahun = tm_info->tm_year + 1900;

  String hasil = String(namaHari[hari]) + ", " + String(tanggal) + " " +
                 namaBulan[bulan] + " " + String(tahun) + " " + String(jamStr);

  return hasil;
}