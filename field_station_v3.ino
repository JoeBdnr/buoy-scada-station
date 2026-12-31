#include <Wire.h>
#include <WiFi.h>
#include <PubSubClient.h>
#include <Adafruit_AHTX0.h>
#include <secrets.h>

const char* BROKER_IP = "10.0.0.59";     // laptop's IPv4 address

const int MOISTURE_PIN = 34, RELAY_PIN = 26;
const int DRY = 2500, WET = 800;

Adafruit_AHTX0 aht;
WiFiClient wifi;
PubSubClient mqtt(wifi);
bool pumpOn = false, manualMode = false, manualPump = false;
unsigned long lastRead = 0, lastTry = 0;

// runs when a command arrives
void onCommand(char* topic, byte* payload, unsigned int length) {
  String t = topic, msg;
  for (unsigned int i = 0; i < length; i++) msg += (char)payload[i];

  if (t == "station1/cmd/mode") {
    if (msg == "MANUAL" && !manualMode) manualPump = pumpOn;  // no sudden change
    manualMode = (msg == "MANUAL");
  }
  if (t == "station1/cmd/pump" && manualMode) manualPump = (msg == "1");
}

void setup() {
  Serial.begin(115200);
  pinMode(RELAY_PIN, OUTPUT);
  digitalWrite(RELAY_PIN, LOW);
  Wire.begin(21, 22);
  if (!aht.begin()) {
    Serial.println("AHT21 not found");
    while (true) delay(10);
  }
  WiFi.begin(WIFI_NAME, WIFI_PASS);
  mqtt.setServer(BROKER_IP, 1883);
  mqtt.setCallback(onCommand);
}

void loop() {
  // reconnect every 5 s if needed
  if (WiFi.status() == WL_CONNECTED && !mqtt.connected() && millis() - lastTry > 5000) {
    lastTry = millis();
    if (mqtt.connect("station1", "esp32", MQTT_PASS, "station1/status", 0, true, "0"))
      mqtt.subscribe("station1/cmd/#");
  }
  mqtt.loop();

  if (WiFi.status() != WL_CONNECTED || !mqtt.connected()) manualMode = false;  // failsafe

  int moisture = constrain(map(analogRead(MOISTURE_PIN), DRY, WET, 0, 100), 0, 100);
  if (manualMode) pumpOn = manualPump;
  else if (moisture > 50) pumpOn = true;
  else if (moisture < 10) pumpOn = false;
  digitalWrite(RELAY_PIN, pumpOn ? HIGH : LOW);

  if (millis() - lastRead >= 2000) {
    lastRead = millis();
    sensors_event_t hum, temp;
    aht.getEvent(&hum, &temp);
    if (mqtt.connected()) {
      mqtt.publish("station1/status", "1", true);
      mqtt.publish("station1/temperature", String(temp.temperature, 1).c_str());
      mqtt.publish("station1/humidity", String(hum.relative_humidity, 1).c_str());
      mqtt.publish("station1/moisture", String(moisture).c_str());
      mqtt.publish("station1/pump", pumpOn ? "1" : "0");
      mqtt.publish("station1/mode", manualMode ? "MANUAL" : "AUTO");
    }
    Serial.println(mqtt.connected() ? "Published" : "Offline, running in Auto");
  }
}