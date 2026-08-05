// Menyediakan halaman web lokal untuk kalibrasi & konfigurasi awal via browser
bool isAuthorized(AsyncWebServerRequest *request) {
  if (!request->hasHeader("X-Auth-Token")) {
    request->send(401, "text/plain", "Unauthorized: token hilang");
    return false;
  }
  String token = request->getHeader("X-Auth-Token")->value();
  if (token != PROVISIONING_TOKEN) {
    request->send(401, "text/plain", "Unauthorized: token salah");
    return false;
  }
  return true;
}

void initWebServer() {
  server.on("/saveWiFi", HTTP_POST, [](AsyncWebServerRequest *request) {
    if (!isAuthorized(request)) return;
    String ssid, pass, ip;

    if (request->hasParam("ssid", true)) {
      ssid = request->getParam("ssid", true)->value();
    }
    if (request->hasParam("pass", true)) {
      pass = request->getParam("pass", true)->value();
    }

    saveWiFiConfig(ssid, pass);

    request->send(200, "text/plain", "Data disimpan. ESP akan restart...");
    static Ticker restartTicker;
    restartTicker.once_ms(1000, []() {
      ESP.restart();
    });
  });

  server.on("/savePH", HTTP_POST, [](AsyncWebServerRequest *request) {
    if (!isAuthorized(request)) return;
    if (request->hasParam("ph4", true)) {
      ph4Voltage = request->getParam("ph4", true)->value().toFloat();
    }
    if (request->hasParam("ph7", true)) {
      ph7Voltage = request->getParam("ph7", true)->value().toFloat();
    }
    if (request->hasParam("ph10", true)) {
      ph10Voltage = request->getParam("ph10", true)->value().toFloat();
    }

    savePHConfig(ph4Voltage, ph7Voltage, ph10Voltage);

    request->send(200, "text/plain", "Data Kalibrasi pH sudah disimpan.");
  });

  server.on("/saveTDS", HTTP_POST, [](AsyncWebServerRequest *request) {
    if (!isAuthorized(request)) return;
    if (request->hasParam("tds", true)) {
      kValueTds = request->getParam("tds", true)->value().toFloat();
    }

    saveTDSConfig(kValueTds);

    request->send(200, "text/plain", "Data Kalibrasi TDS sudah disimpan.");
  });

  server.on("/syncTime", HTTP_GET, [](AsyncWebServerRequest *request) {
    if (!isAuthorized(request)) return;
    syncRtcFromNTP();
    request->send(200, "text/plain", "syncRtcFromNTP");
  });

  server.begin();
}

