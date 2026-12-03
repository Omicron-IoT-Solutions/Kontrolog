// Kontrolog BSP example 08: publish to Ubidots over WiFi with the HTTP API (HTTPS), and control
// OUT1 from a Ubidots dashboard.
//
// Every minute the sketch posts in1, in2 (NTC temperature, C), vbat (supply, V) and out1 to the
// device "kontrolog-<MAC>" (created by Ubidots on the first post), then reads the last value of
// the variable "relay1" of the same device and sets OUT1 (0 = off, any other value = on).
// Create "relay1" in the device and add a switch widget for it to the dashboard.
//
// Set your WiFi network and your Ubidots token below (Ubidots > API Credentials).
// Do not share or publish the sketch with your token in it.
// The Kontrolog firmware (No-Code) publishes through the Kontrolog Ubidots functions instead.
// Board: change the include to <KontrologMax.h> for a Kontrolog MAX.
#include <KontrologMini.h>
#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <HTTPClient.h>
#include "ubidots_ca.h"                 // Root certificates of the Ubidots servers

const char *WIFI_SSID      = "YOUR_WIFI_NETWORK";
const char *WIFI_PASSWORD  = "YOUR_WIFI_PASSWORD";
const char *UBIDOTS_TOKEN  = "YOUR_UBIDOTS_TOKEN";
const char *UBIDOTS_API    = "https://industrial.api.ubidots.com/api/v1.6/devices/";
const uint32_t PERIOD_MS   = 60000;

WiFiClientSecure tls;
String device;                          // Device label: kontrolog-<MAC>

void connect_wifi() {
  if (WiFi.status() == WL_CONNECTED)
    return;
  Serial.printf("WiFi: connecting to %s", WIFI_SSID);
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  for (int i = 0; (i < 40) && (WiFi.status() != WL_CONNECTED); i++) {
    board_led_rgb(i % 2 ? BOARD_RGB_BLUE : BOARD_RGB_OFF);   // Blue blinking while connecting
    delay(500);
    Serial.print('.');
  }
  board_led_rgb(BOARD_RGB_OFF);
  Serial.println(WiFi.status() == WL_CONNECTED ? " connected, IP " + WiFi.localIP().toString() : " failed");
}

// One "label": value pair of the JSON body; NTC inputs without sensor (NAN) are left out
void add_value(String &json, const char *label, float value, int decimals = 2) {
  if (isnan(value))
    return;
  if (json.length() > 1)
    json += ',';
  json += '"';
  json += label;
  json += "\":";
  json += String(value, decimals);
}

bool publish() {
  String json = "{";
  add_value(json, "in1", kl_ntc10k_celsius(board_analog_average(1)));
  add_value(json, "in2", kl_ntc10k_celsius(board_analog_average(2)));
  add_value(json, "vbat", kl_supply_volts(board_analog_average(BOARD_AIN_VDC)));
  add_value(json, "out1", board_output_get(1) ? 1 : 0, 0);
  json += '}';

  HTTPClient http;
  http.begin(tls, String(UBIDOTS_API) + device);
  http.addHeader("Content-Type", "application/json");
  http.addHeader("X-Auth-Token", UBIDOTS_TOKEN);
  int code = http.POST(json);
  http.end();
  Serial.printf("POST %s -> %d\n", json.c_str(), code);
  return (code == 200) || (code == 201);
}

// Last value of a variable of the device: true and the value, or false (no variable, no value, error)
bool read_last_value(const char *variable, float &value) {
  HTTPClient http;
  http.begin(tls, String(UBIDOTS_API) + device + "/" + variable + "/lv");
  http.addHeader("X-Auth-Token", UBIDOTS_TOKEN);
  int code = http.GET();
  String body = (code == 200) ? http.getString() : "";
  http.end();
  if ((code != 200) || (body.length() == 0) || (body == "null"))
    return false;
  value = body.toFloat();
  return true;
}

void setup() {
  Serial.begin(115200);
  board_init();
  tls.setCACert(ubidots_ca_bundle);
  String mac = WiFi.macAddress();       // AA:BB:CC:DD:EE:FF -> kontrolog-aabbccddeeff
  mac.replace(":", "");
  mac.toLowerCase();
  device = "kontrolog-" + mac;
  Serial.printf("%s: Ubidots device %s\n", BOARD_NAME, device.c_str());
}

void loop() {
  static uint32_t last = 0;
  if ((last != 0) && (millis() - last < PERIOD_MS))
    return;
  last = millis();

  connect_wifi();
  if (WiFi.status() != WL_CONNECTED)
    return;
  board_led_rgb(publish() ? BOARD_RGB_GREEN : BOARD_RGB_RED);

  float relay;
  if (read_last_value("relay1", relay)) {
    board_output_set(1, relay != 0);
    Serial.printf("relay1 = %g -> OUT1 %s\n", relay, relay != 0 ? "on" : "off");
  }
  delay(200);
  board_led_rgb(BOARD_RGB_OFF);
}
