#pragma once
#include <Arduino.h>
#include <WiFi.h>
#include <Preferences.h>
#include <esp_wifi.h>

struct WifiStatus {
  String mode;       // "STA", "AP", "AP+STA", "DISCONNECTED"
  String ssid;
  String ip;
  int32_t rssi;      // -dBm
  wl_status_t wl;    // WL_CONNECTED, WL_IDLE_STATUS, etc.
};

class WifiProvisioner {
public:
  void begin(const String& apSsid, const String& apPass = "", uint8_t apChannel = 1, bool apHidden=false);
  void loop();

  // API helpers
  String scanJson();
  WifiStatus getStatus();
  bool connectAttempt(const String& ssid, const String& pass, uint32_t timeoutMs = 20000);
  bool saveAndReconnect(const String& ssid, const String& pass, uint32_t timeoutMs = 20000);
  void forget();
  void startAp(); // force AP

private:
  void loadSaved();
  void persist(const String& ssid, const String& pass);
  void connectWithSaved(uint32_t timeoutMs = 10000);

  Preferences prefs_;
  String savedSsid_, savedPass_;
  String apSsid_, apPass_;
  bool apRunning_ = false;
};
