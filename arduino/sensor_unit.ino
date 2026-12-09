#include <ESP8266WiFi.h>
#include <PubSubClient.h>
#include <DHT.h>
#include <WiFiClientSecure.h>

/* ---------------- USER CONFIG ---------------- */
String chamber = "chamber1";   // CHANGE ONLY THIS (chamber1, chamber2, ...)
const char* ssid       = "YOUR_SSID";
const char* password   = "YOUR_PASSWORD";

const char* mqttServer = "nirbanmqtt.onrender.com";
const int   mqttPort   = 443;
/* --------------------------------------------- */

#define DHTPIN   D5
#define MQ2PIN   D7
#define DHTTYPE  DHT22


/* ================= NIRBANMQTT LINK =================
   NirbanMQTT accepts MQTT over a secure WebSocket (port 443). This small class carries
   PubSubClient's bytes over that connection, so no extra library is needed. */
class WebSocketLink : public Client {
 public:
  int connect(IPAddress, uint16_t) override { return 0; }   // a host name is needed
  int connect(const char* host, uint16_t port) override {
    stop();
    net.setInsecure();            // encrypted, server certificate not checked
    net.setTimeout(15000);
    if (!net.connect(host, port)) return 0;
    net.print(String("GET / HTTP/1.1\r\nHost: ") + host +
              "\r\nUpgrade: websocket\r\nConnection: Upgrade\r\nSec-WebSocket-Version: 13"
              "\r\nSec-WebSocket-Key: RnJ1aXRHdWFyZERldmljZQ==\r\nSec-WebSocket-Protocol: mqtt\r\n\r\n");
    if (net.readStringUntil('\n').indexOf("101") < 0) { stop(); return 0; }
    while (net.readStringUntil('\n').length() > 1) {}        // skip the other headers
    return 1;
  }

  using Print::write;
  size_t write(uint8_t byte) override { return write(&byte, 1); }
  size_t write(const uint8_t* data, size_t size) override {
    for (size_t sent = 0; sent < size;) {
      uint8_t part = size - sent > 120 ? 120 : size - sent;
      if (!sendFrame(0x82, data + sent, part)) return 0;
      sent += part;
    }
    return size;
  }

  int available() override {
    while (remaining == 0 && net.available() >= 2) {
      uint8_t first = net.read(), second = net.read();
      uint32_t length = second & 0x7F;
      if (length == 126) {
        uint8_t extra[2];
        if (net.readBytes(extra, 2) != 2) { stop(); return 0; }
        length = (extra[0] << 8) | extra[1];
      } else if (length == 127) { stop(); return 0; }
      uint8_t type = first & 0x0F;
      if (type <= 2) { remaining = length; continue; }       // data
      uint8_t body[125];
      if (type == 8 || length > 120 || net.readBytes(body, length) != length) { stop(); return 0; }
      if (type == 9) sendFrame(0x8A, body, length);          // answer a ping
    }
    int ready = net.available();
    return ready < (int)remaining ? ready : (int)remaining;
  }
  int read() override {
    if (available() <= 0) return -1;
    remaining--;
    return net.read();
  }
  int read(uint8_t* buffer, size_t size) override {
    size_t count = 0;
    while (count < size && available() > 0) buffer[count++] = read();
    return count;
  }
  int peek() override { return available() > 0 ? net.peek() : -1; }
  void flush() override { net.flush(); }
  void stop() override { net.stop(); remaining = 0; }
  uint8_t connected() override { return net.connected(); }
  operator bool() override { return net.connected(); }

 private:
  bool sendFrame(uint8_t type, const uint8_t* data, uint8_t size) {
    uint8_t frame[126] = {type, uint8_t(0x80 | size), 0, 0, 0, 0};   // all-zero mask key
    memcpy(frame + 6, data, size);
    return net.write(frame, size + 6) == size_t(size + 6);
  }
  WiFiClientSecure net;
  uint32_t remaining = 0;
};

WebSocketLink espClient;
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

    String clientId = "FruitGuard_" + chamber + "_" + String(ESP.getChipId(), HEX);

    if (client.connect(clientId.c_str())) {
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
  client.setKeepAlive(30);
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
                   String(temperature).c_str(), true);   // kept by the broker

    client.publish(("fruitguard/" + chamber + "/humidity").c_str(),
                   String(humidity).c_str(), true);   // kept by the broker

    client.publish(("fruitguard/" + chamber + "/ethylene").c_str(),
                   String(ethylene).c_str(), true);   // kept by the broker
  }

  delay(3000);   // publish interval
}
