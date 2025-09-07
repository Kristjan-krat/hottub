#include "wifi_provisioner.h"

void WifiProvisioner::begin(const String& apSsid, const String& apPass, uint8_t apChannel, bool apHidden) {
  apSsid_ = apSsid; apPass_ = apPass;

  WiFi.mode(WIFI_STA);
  WiFi.setAutoReconnect(true);
  WiFi.persistent(false); // we'll write NVS ourselves
  loadSaved();

  if (savedSsid_.length()) {
    connectWithSaved(15000);
  }
  if (WiFi.status() != WL_CONNECTED) {
    // fallback AP+STA
    WiFi.mode(WIFI_AP_STA);
    WiFi.softAP(apSsid_.c_str(), apPass_.length() ? apPass_.c_str() : nullptr, /*channel*/1, /*hidden*/false);
    apRunning_ = true;
  }
}

void WifiProvisioner::loop() {
  // nothing yet; reserved for futures (e.g., captive portal, watchdog)
}

void WifiProvisioner::loadSaved() {
  prefs_.begin("wifi", true);
  savedSsid_ = prefs_.getString("ssid", "");
  savedPass_ = prefs_.getString("pass", "");
  prefs_.end();
}

void WifiProvisioner::persist(const String& ssid, const String& pass) {
  prefs_.begin("wifi", false);
  prefs_.putString("ssid", ssid);
  prefs_.putString("pass", pass);
  prefs_.end();
  savedSsid_ = ssid; savedPass_ = pass;
}

void WifiProvisioner::connectWithSaved(uint32_t timeoutMs) {
  if (!savedSsid_.length()) return;
  WiFi.mode(WIFI_STA);
  WiFi.begin(savedSsid_.c_str(), savedPass_.c_str());
  uint32_t start = millis();
  while (WiFi.status() != WL_CONNECTED && (millis() - start) < timeoutMs) {
    delay(100);
  }
}

String WifiProvisioner::scanJson() {
  // Active scan
  int n = WiFi.scanNetworks(/*async*/false, /*hidden*/true);
  String out = "[";
  for (int i = 0; i < n; i++) {
    if (i) out += ",";
    out += "{";
    out += "\"ssid\":\"" + String(WiFi.SSID(i)) + "\"";
    out += ",\"rssi\":" + String(WiFi.RSSI(i));
    out += ",\"secure\":" + String(WiFi.encryptionType(i) != WIFI_AUTH_OPEN ? "true":"false");
    out += ",\"bssid\":\"" + String(WiFi.BSSIDstr(i)) + "\"";
    out += ",\"channel\":" + String(WiFi.channel(i));
    out += "}";
  }
  out += "]";
  WiFi.scanDelete();
  return out;
}

WifiStatus WifiProvisioner::getStatus() {
  WifiStatus s;
  wifi_mode_t mode;
  esp_wifi_get_mode(&mode);
  if (mode == WIFI_MODE_AP) s.mode = "AP";
  else if (mode == WIFI_MODE_STA) s.mode = "STA";
  else if (mode == WIFI_MODE_APSTA) s.mode = "AP+STA";
  else s.mode = "DISCONNECTED";

  s.ssid = WiFi.SSID();
  s.ip = (WiFi.status() == WL_CONNECTED) ? WiFi.localIP().toString() : (apRunning_ ? WiFi.softAPIP().toString() : "");
  s.rssi = WiFi.RSSI();
  s.wl = WiFi.status();
  return s;
}

bool WifiProvisioner::connectAttempt(const String& ssid, const String& pass, uint32_t timeoutMs) {
  // Don't persist yet—just try
  if (apRunning_) {
    WiFi.mode(WIFI_AP_STA); // keep AP up during attempt
  } else {
    WiFi.mode(WIFI_STA);
  }
  WiFi.begin(ssid.c_str(), pass.c_str());
  uint32_t start = millis();
  while (WiFi.status() != WL_CONNECTED && (millis() - start) < timeoutMs) {
    delay(150);
  }
  return WiFi.status() == WL_CONNECTED;
}

bool WifiProvisioner::saveAndReconnect(const String& ssid, const String& pass, uint32_t timeoutMs) {
  // Attempt first; if success -> persist and optionally drop AP
  if (!connectAttempt(ssid, pass, timeoutMs)) return false;
  persist(ssid, pass);

  // optional: stop AP after successful STA join
  if (apRunning_) {
    WiFi.mode(WIFI_STA);
    apRunning_ = false;
  }
  return true;
}

void WifiProvisioner::forget() {
  persist("", "");
  WiFi.disconnect(true, true); // erase STA creds from driver, drop connection
  // return to AP for safety
  startAp();
}

void WifiProvisioner::startAp() {
  WiFi.mode(WIFI_AP_STA);
  WiFi.softAP(apSsid_.c_str(), apPass_.length() ? apPass_.c_str() : nullptr);
  apRunning_ = true;
}
