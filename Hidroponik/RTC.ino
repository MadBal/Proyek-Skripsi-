// Inisialisasi modul RTC; sinkronisasi ulang dari NTP jika RTC kehilangan daya
void initRTC() {
  // ------------ SETUP RTC ------------
  if (!rtc.begin()) {
    Serial.println(F("RTC module is NOT found"));
    return;
  }
  syncSystemClockFromNTP();   
  if (rtc.lostPower()) {
    Serial.println(F("⚠ RTC kehilangan daya, sync ulang dari NTP..."));
    syncRtcFromNTP();
  } else {
    Serial.println(F("✅ RTC OK"));
  }
  // ------------ SETUP RTC ------------
}

