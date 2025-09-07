
#include <Arduino.h>
#include <WiFi.h>
#include <WebServer.h>
#include <FS.h>
#include <LittleFS.h>
#include <ESPmDNS.h>
#include <ArduinoJson.h>
#include <Preferences.h>

#define KRAT_VERSION "1.9.8"
#define KRAT_BUILD_DATE "2025-08-25"

static const int PIN_VALVE_HOT  = 17;
static const int PIN_VALVE_COLD = 16;
static const int PIN_VALVE_DRAIN= 18;
static const int PIN_VALVE_FILL = 19;

WebServer server(80);
Preferences prefs;

float g_setpoint = 39.0f;
String g_mode = "mix_control";
bool g_valve_inlet = false;
bool g_valve_drain = false;

float g_t_supply = NAN;
float g_t_tub = NAN;

void serveFile(const char* path, const char* ctype){
  File f = LittleFS.open(path, "r");
  if(!f){ server.send(404, "text/plain", "Not found"); return; }
  server.streamFile(f, ctype);
  f.close();
}

String getBody(){
  if (server.hasArg("plain")) return server.arg("plain");
  return String();
}

void sendState(){
  StaticJsonDocument<512> doc;
  doc["fw"] = KRAT_VERSION;
  doc["mode"] = g_mode;
  doc["setpoint_c"] = g_setpoint;
  if (isfinite(g_t_supply)) doc["t_supply"] = g_t_supply;
  if (isfinite(g_t_tub)) doc["t_tub"] = g_t_tub;
  doc["valve_inlet"] = g_valve_inlet;
  doc["valve_drain"] = g_valve_drain;
  String out; serializeJson(doc, out);
  server.send(200, "application/json", out);
}

void startServer(){
  server.on("/",               [](){ serveFile("/index.html", "text/html"); });
  server.on("/index.html",     [](){ serveFile("/index.html", "text/html"); });
  server.on("/styles.css",     [](){ serveFile("/styles.css", "text/css"); });
  server.on("/app.js",         [](){ serveFile("/app.js", "application/javascript"); });
  server.on("/sw.js",          [](){ serveFile("/sw.js", "application/javascript"); });
  server.on("/manifest.webmanifest", [](){ serveFile("/manifest.webmanifest", "application/manifest+json"); });
  server.on("/logo-krat.png",  [](){ serveFile("/logo-krat.png", "image/png"); });
  server.on("/logo-krat.svg",  [](){ serveFile("/logo-krat.svg", "image/svg+xml"); });

  server.on("/api/state", HTTP_GET, [](){ sendState(); });

  server.on("/api/setpoint", HTTP_POST, [](){
    String body = getBody();
    StaticJsonDocument<256> doc;
    DeserializationError err = deserializeJson(doc, body);
    if (err){ server.send(400, "application/json", "{}"); return; }
    float sp = doc["setpoint"] | g_setpoint;
    g_setpoint = constrain(sp, 10.0f, 45.0f);
    sendState();
  });

  server.on("/api/mode", HTTP_POST, [](){
    String body = getBody();
    StaticJsonDocument<256> doc;
    if (deserializeJson(doc, body)){ server.send(400, "application/json", "{}"); return; }
    String m = doc["mode"] | g_mode;
    if (m != "mix_control" && m != "static_mixer" && m != "manual") m = "mix_control";
    g_mode = m;
    sendState();
  });

  server.on("/api/valve", HTTP_POST, [](){
    String body = getBody();
    StaticJsonDocument<256> doc;
    if (deserializeJson(doc, body)){ server.send(400, "application/json", "{}"); return; }
    const char* id = doc["id"] | "";
    bool on = doc["on"] | false;
    if (String(id) == "valve_inlet"){ g_valve_inlet = on; digitalWrite(PIN_VALVE_COLD, on); }
    else if (String(id) == "valve_drain"){ g_valve_drain = on; digitalWrite(PIN_VALVE_DRAIN, on); }
    sendState();
  });

  server.on("/api/cfg", HTTP_POST, [](){
    String body = getBody();
    prefs.begin("hp", false);
    prefs.putString("cfg", body);
    prefs.end();
    server.send(200, "application/json", "{\"ok\":true}");
  });

  server.onNotFound([](){
    String p = server.uri();
    if (LittleFS.exists(p)) {
      String ct = "text/plain";
      if (p.endsWith(".html")) ct = "text/html";
      else if (p.endsWith(".css")) ct = "text/css";
      else if (p.endsWith(".js"))  ct = "application/javascript";
      else if (p.endsWith(".png")) ct = "image/png";
      else if (p.endsWith(".svg")) ct = "image/svg+xml";
      else if (p.endsWith(".json")) ct = "application/json";
      serveFile(p.c_str(), ct.c_str());
      return;
    }
    serveFile("/index.html", "text/html");
  });

  server.begin();
}

void setup(){
  Serial.begin(115200);
  delay(200);

  pinMode(PIN_VALVE_HOT, OUTPUT);
  pinMode(PIN_VALVE_COLD, OUTPUT);
  pinMode(PIN_VALVE_DRAIN, OUTPUT);
  pinMode(PIN_VALVE_FILL, OUTPUT);
  digitalWrite(PIN_VALVE_HOT, LOW);
  digitalWrite(PIN_VALVE_COLD, LOW);
  digitalWrite(PIN_VALVE_DRAIN, LOW);
  digitalWrite(PIN_VALVE_FILL, LOW);

  if (!LittleFS.begin()){
    Serial.println("LittleFS mount failed");
  }

  WiFi.mode(WIFI_AP);
  WiFi.softAP("heiturpottur", "12345678");

  if (MDNS.begin("heiturpottur")){
    MDNS.addService("http", "tcp", 80);
  }

  startServer();
  Serial.println(String("KRAT Heiturpottur ") + KRAT_VERSION + " ready at http://" + WiFi.softAPIP().toString());
}

void loop(){
  server.handleClient();
}

#include "wifi_provisioner.h"
#include <ESPAsyncWebServer.h>
#include <ArduinoJson.h>

WifiProvisioner wifiProv;
AsyncWebServer server(80);

static void json(AsyncWebServerRequest* req, int code, const String& body) {
  AsyncWebServerResponse* res = req->beginResponse(code, "application/json", body);
  res->addHeader("Cache-Control", "no-store");
  req->send(res);
}

void setup() {
  // ...
  wifiProv.begin("KRAT-HotTub", "hottub123"); // your fallback AP SSID/pass

  // -------- API: scan --------
  server.on("/api/wifi/scan", HTTP_GET, [](AsyncWebServerRequest* req){
    json(req, 200, wifiProv.scanJson());
  });

  // -------- API: status --------
  server.on("/api/wifi/status", HTTP_GET, [](AsyncWebServerRequest* req){
    WifiStatus s = wifiProv.getStatus();
    StaticJsonDocument<256> doc;
    doc["mode"] = s.mode;
    doc["ssid"] = s.ssid;
    doc["ip"] = s.ip;
    doc["rssi"] = s.rssi;
    doc["wl"] = (int)s.wl;
    String out; serializeJson(doc, out);
    json(req, 200, out);
  });

  // -------- API: connect (test only) --------
  server.on("/api/wifi/test", HTTP_POST, nullptr, nullptr,
    [](AsyncWebServerRequest* req, uint8_t* data, size_t len, size_t, size_t){
      StaticJsonDocument<256> doc;
      DeserializationError err = deserializeJson(doc, data, len);
      if (err) { json(req, 400, "{\"ok\":false,\"err\":\"bad_json\"}"); return; }
      String ssid = doc["ssid"] | "";
      String pass = doc["password"] | "";
      bool ok = wifiProv.connectAttempt(ssid, pass, 20000);
      json(req, 200, String("{\"ok\":") + (ok?"true":"false") + "}");
    });

  // -------- API: connect & save --------
  server.on("/api/wifi/connect", HTTP_POST, nullptr, nullptr,
    [](AsyncWebServerRequest* req, uint8_t* data, size_t len, size_t, size_t){
      StaticJsonDocument<256> doc;
      if (deserializeJson(doc, data, len)) { json(req, 400, "{\"ok\":false,\"err\":\"bad_json\"}"); return; }
      String ssid = doc["ssid"] | "";
      String pass = doc["password"] | "";
      bool ok = wifiProv.saveAndReconnect(ssid, pass, 20000);
      json(req, ok?200:500, String("{\"ok\":") + (ok?"true":"false") + "}");
    });

  // -------- API: forget --------
  server.on("/api/wifi/forget", HTTP_DELETE, [](AsyncWebServerRequest* req){
    wifiProv.forget();
    json(req, 200, "{\"ok\":true}");
  });

  server.begin();
}

void loop() {
  wifiProv.loop();
  // ...
}
