// Kontrolog BSP example 10: send the readings to your own Node-RED server over WiFi (HTTP POST
// with JSON), and receive the state of OUT1 in the answer.
//
// Import flow.json (this folder) in Node-RED: menu > Import. It has an "http in" node on
// POST /kontrolog that shows the data in the debug panel and answers {"out1": 0 or 1}; change
// "out1" in the flow (or in a dashboard) to switch OUT1 of the Kontrolog.
// Body sent every minute: {"ID":"<MAC>","in1":..,"in2":..,"vbat":..,"out1":..}
// Set your WiFi network, the address of the Node-RED server and, when the flow uses it, the HTTP
// basic authentication (Node-RED settings.js > httpNodeAuth) below.
// Board: change the include to <KontrologMax.h> for a Kontrolog MAX.
#include <KontrologMini.h>
#include <WiFi.h>
#include <HTTPClient.h>

const char *WIFI_SSID      = "YOUR_WIFI_NETWORK";
const char *WIFI_PASSWORD  = "YOUR_WIFI_PASSWORD";
const char *NODERED_URL    = "http://192.168.1.10:1880/kontrolog";  // Server and path of the http in node
const char *NODERED_USER   = "";                                    // Empty: no authentication
const char *NODERED_PASS   = "";
const uint32_t PERIOD_MS   = 60000;

String mac;

void connect_wifi() {
  if (WiFi.status() == WL_CONNECTED)
    return;
  Serial.printf("WiFi: connecting to %s\n", WIFI_SSID);
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  for (int i = 0; (i < 40) && (WiFi.status() != WL_CONNECTED); i++)
    delay(500);
  if (WiFi.status() == WL_CONNECTED)
    Serial.printf("WiFi: connected, IP %s\n", WiFi.localIP().toString().c_str());
}

void add_value(String &json, const char *label, float value, int decimals = 2) {
  if (isnan(value))                     // NTC input without sensor
    return;
  json += ",\"";
  json += label;
  json += "\":";
  json += String(value, decimals);
}

void setup() {
  Serial.begin(115200);
  board_init();
  mac = WiFi.macAddress();
  mac.replace(":", "");
  Serial.printf("%s: Node-RED client %s\n", BOARD_NAME, mac.c_str());
}

void loop() {
  static uint32_t last = 0;
  if ((last != 0) && (millis() - last < PERIOD_MS))
    return;
  last = millis();

  connect_wifi();
  if (WiFi.status() != WL_CONNECTED)
    return;

  String json = "{\"ID\":\"" + mac + "\"";
  add_value(json, "in1", kl_ntc10k_celsius(board_analog_average(1)));
  add_value(json, "in2", kl_ntc10k_celsius(board_analog_average(2)));
  add_value(json, "vbat", kl_supply_volts(board_analog_average(BOARD_AIN_VDC)));
  add_value(json, "out1", board_output_get(1) ? 1 : 0, 0);
  json += '}';

  HTTPClient http;
  http.begin(NODERED_URL);
  if (strlen(NODERED_USER) > 0)
    http.setAuthorization(NODERED_USER, NODERED_PASS);
  http.addHeader("Content-Type", "application/json");
  int code = http.POST(json);
  String answer = (code == 200) ? http.getString() : "";
  http.end();
  Serial.printf("POST %s -> %d %s\n", json.c_str(), code, answer.c_str());
  board_led_rgb(code == 200 ? BOARD_RGB_GREEN : BOARD_RGB_RED);

  // Answer {"out1":1}: a small search instead of a JSON library
  int pos = answer.indexOf("\"out1\"");
  if (pos >= 0) {
    pos = answer.indexOf(':', pos);
    if (pos > 0) {
      bool on = answer.substring(pos + 1).toFloat() != 0;
      board_output_set(1, on);
      Serial.printf("OUT1 %s\n", on ? "on" : "off");
    }
  }
  delay(200);
  board_led_rgb(BOARD_RGB_OFF);
}
