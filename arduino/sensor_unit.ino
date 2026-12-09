#include <ESP8266WiFi.h>
#include <PubSubClient.h>
#include <DHT.h>

/* ---------------- USER CONFIG ---------------- */
String chamber = "chamber1";   // CHANGE ONLY THIS (chamber1, chamber2, ...)
const char* ssid       = "YOUR_SSID";
const char* password   = "YOUR_PASSWORD";

const char* mqttServer = "YOUR_MQTTSERVER";
const int   mqttPort   = 1883;
const char* mqttUser   = "YOUR_MQTTUSER";
const char* mqttPass   = "YOUR_MQTTPASS";
/* --------------------------------------------- */

#define DHTPIN   D5
#define MQ2PIN   D7
#define DHTTYPE  DHT22

WiFiClient espClient;
PubSubClient client(espClient);
DHT dht(DHTPIN, DHTTYPE);

/* ---------- FUNCTIONS ---------- */

void connectWiFi() {
  if (WiFi.status() == WL_CONNECTED) return;

  WiFi.begin(ssid, password);
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
  }
}

void connectMQTT() {
  while (!client.connected()) {

    String clientId = "FruitGuard_" + chamber;

    if (client.connect(clientId.c_str(), mqttUser, mqttPass)) {
      // Connected
    } else {
      delay(2000);
    }
  }
}

/* ---------- SETUP ---------- */

void setup() {
  dht.begin();
  pinMode(MQ2PIN, INPUT);

  connectWiFi();

  client.setServer(mqttServer, mqttPort);
  client.setKeepAlive(60);
  client.setSocketTimeout(5);
}

/* ---------- LOOP ---------- */

void loop() {
  connectWiFi();
  connectMQTT();
  client.loop();

  float temperature = dht.readTemperature();
  float humidity    = dht.readHumidity();
  int   ethylene    = digitalRead(MQ2PIN);

  if (!isnan(temperature) && !isnan(humidity)) {

    client.publish(("fruitguard/" + chamber + "/temperature").c_str(),
                   String(temperature).c_str());

    client.publish(("fruitguard/" + chamber + "/humidity").c_str(),
                   String(humidity).c_str());

    client.publish(("fruitguard/" + chamber + "/ethylene").c_str(),
                   String(ethylene).c_str());
  }

  delay(3000);   // publish interval
}
