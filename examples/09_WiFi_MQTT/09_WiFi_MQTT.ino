// Kontrolog BSP example 09: publish over WiFi with MQTT and control OUT1 with a subscription.
// Needs the PubSubClient library (Nick O'Leary): Arduino IDE > Library Manager > "PubSubClient";
// PlatformIO: lib_deps = knolleary/PubSubClient.
//
// Every minute the sketch publishes {"in1":..,"in2":..,"vbat":..,"out1":..} to TOPIC_DATA and
// sets OUT1 with every message received on TOPIC_RELAY ("0" = off, any other number = on).
// Set up for Ubidots (user = token, device "kontrolog-<MAC>", variable "relay1"); for another
// broker (Mosquitto, HiveMQ, Node-RED with aedes...) change the server, user and topics.
// Plain MQTT on port 1883: the data and the token travel unencrypted. Do not share or publish the
// sketch with your token in it.
// Board: change the include to <KontrologMax.h> for a Kontrolog MAX.
#include <KontrologMini.h>
#include <WiFi.h>
#include <PubSubClient.h>

const char *WIFI_SSID      = "YOUR_WIFI_NETWORK";
const char *WIFI_PASSWORD  = "YOUR_WIFI_PASSWORD";
const char *MQTT_SERVER    = "industrial.api.ubidots.com";
const uint16_t MQTT_PORT   = 1883;
const char *MQTT_USER      = "YOUR_UBIDOTS_TOKEN";      // Ubidots: the token; other brokers: user
const char *MQTT_PASSWORD  = "";                        // Ubidots: any text
const uint32_t PERIOD_MS   = 60000;

WiFiClient net;
PubSubClient mqtt(net);
String device, topic_data, topic_relay;

// Message received on a subscribed topic
void on_message(char *topic, byte *payload, unsigned int length) {
  char text[16];
  length = min(length, (unsigned int)sizeof(text) - 1);
  memcpy(text, payload, length);
  text[length] = 0;
  if (topic_relay == topic) {
    bool on = atof(text) != 0;
    board_output_set(1, on);
    Serial.printf("%s = %s -> OUT1 %s\n", topic, text, on ? "on" : "off");
  }
}

bool connect() {
  if (WiFi.status() != WL_CONNECTED) {
    Serial.printf("WiFi: connecting to %s\n", WIFI_SSID);
    WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
    for (int i = 0; (i < 40) && (WiFi.status() != WL_CONNECTED); i++)
      delay(500);
    if (WiFi.status() != WL_CONNECTED)
      return false;
    Serial.printf("WiFi: connected, IP %s\n", WiFi.localIP().toString().c_str());
  }
  if (!mqtt.connected()) {
    // The client id must be unique on the broker: the device label (MAC) is
    if (!mqtt.connect(device.c_str(), MQTT_USER, MQTT_PASSWORD)) {
      Serial.printf("MQTT: connection failed, state %d\n", mqtt.state());
      return false;
    }
    mqtt.subscribe(topic_relay.c_str());
    Serial.printf("MQTT: connected to %s, subscribed to %s\n", MQTT_SERVER, topic_relay.c_str());
  }
  return true;
}

void add_value(String &json, const char *label, float value, int decimals = 2) {
  if (isnan(value))                     // NTC input without sensor
    return;
  if (json.length() > 1)
    json += ',';
  json += '"';
  json += label;
  json += "\":";
  json += String(value, decimals);
}

void setup() {
  Serial.begin(115200);
  board_init();
  String mac = WiFi.macAddress();
  mac.replace(":", "");
  mac.toLowerCase();
  device = "kontrolog-" + mac;
  topic_data = "/v1.6/devices/" + device;                 // Ubidots topics
  topic_relay = "/v1.6/devices/" + device + "/relay1/lv";
  mqtt.setServer(MQTT_SERVER, MQTT_PORT);
  mqtt.setCallback(on_message);
  Serial.printf("%s: MQTT client %s\n", BOARD_NAME, device.c_str());
}

void loop() {
  static uint32_t last = 0;
  if (!connect()) {
    board_led_rgb(BOARD_RGB_RED);
    delay(5000);                        // Retry later
    return;
  }
  mqtt.loop();                          // Keeps the connection and receives messages

  if ((last == 0) || (millis() - last >= PERIOD_MS)) {
    last = millis();
    String json = "{";
    add_value(json, "in1", kl_ntc10k_celsius(board_analog_average(1)));
    add_value(json, "in2", kl_ntc10k_celsius(board_analog_average(2)));
    add_value(json, "vbat", kl_supply_volts(board_analog_average(BOARD_AIN_VDC)));
    add_value(json, "out1", board_output_get(1) ? 1 : 0, 0);
    json += '}';
    bool ok = mqtt.publish(topic_data.c_str(), json.c_str());
    Serial.printf("publish %s %s\n", json.c_str(), ok ? "ok" : "failed");
    board_led_rgb(ok ? BOARD_RGB_GREEN : BOARD_RGB_RED);
    delay(200);
    board_led_rgb(BOARD_RGB_OFF);
  }
}
