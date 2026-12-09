#include <ESP8266WiFi.h>
#include <PubSubClient.h>
#include <WiFiClientSecure.h>
#include <Wire.h>
#include <LiquidCrystal_I2C.h>

/* ================= WIFI ================= */
#define WIFI_SSID "YOUR_WIFI_SSID"
#define WIFI_PASS "YOUR_WIFI_PASS"

/* ================= MQTT ================= */
#define MQTT_BROKER "nirbanmqtt.onrender.com"
#define MQTT_PORT 443

#define ALERT_TOPIC "fruitguard/alert_status"
#define T1_TOPIC "fruitguard/chamber1/temperature"
#define H1_TOPIC "fruitguard/chamber1/humidity"
#define T2_TOPIC "fruitguard/chamber2/temperature"
#define H2_TOPIC "fruitguard/chamber2/humidity"

/* ================= HARDWARE ================= */
#define BUZZER_PIN D5
LiquidCrystal_I2C lcd(0x27, 16, 2);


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

/* ================= DATA ================= */
float t1 = 0.0, h1 = 0.0, t2 = 0.0, h2 = 0.0;
int alertState = 0;

unsigned long lastDisplayUpdate = 0;
int currentChamber = 1;

/* ================= CUSTOM LCD ICONS ================= */
byte thermoIcon[8] = { B00100,B01010,B01010,B01010,B01110,B11111,B11111,B01110 };
byte dropIcon[8]   = { B00100,B00100,B01010,B01010,B10001,B10001,B10001,B01110 };
byte wifiIcon[8]   = { B00000,B01110,B10001,B00100,B01010,B00000,B00100,B00000 };
byte checkIcon[8]  = { B00000,B00001,B00011,B10110,B11100,B01000,B00000,B00000 };

/* ================= SOUNDS ================= */
void iotStartupBeat() {
  tone(BUZZER_PIN, 1047, 100); delay(120);
  tone(BUZZER_PIN, 1319, 100); delay(120);
  tone(BUZZER_PIN, 1568, 250); delay(260);
  noTone(BUZZER_PIN);
}

void networkPrepSound() {
  tone(BUZZER_PIN, 900, 70);  delay(100);
  tone(BUZZER_PIN, 1100, 70); delay(120);
  for (int f = 1200; f <= 1600; f += 50) {
    tone(BUZZER_PIN, f);
    delay(8);
  }
  noTone(BUZZER_PIN);
}

void uiBeep() {
  tone(BUZZER_PIN, 1500, 120); delay(130);
  tone(BUZZER_PIN, 1000, 120); delay(150);
  noTone(BUZZER_PIN);
}

// New Police Siren function
void policeSiren() {
  // Sweep frequency up
  for (int hz = 600; hz < 1200; hz += 15) {
    tone(BUZZER_PIN, hz);
    delay(5);
    yield(); // Keeps the ESP8266 background tasks running
  }
  // Sweep frequency down
  for (int hz = 1200; hz > 600; hz -= 15) {
    tone(BUZZER_PIN, hz);
    delay(5);
    yield();
  }
}

/* ================= SLIDING TEXT ================= */
void slideText(String text) {
  text = "        " + text + "        ";
  for (int i = 0; i <= text.length() - 16; i++) {
    lcd.setCursor(0, 0);
    lcd.print(text.substring(i, i + 16));
    delay(280);
  }
}

/* ================= WIFI ================= */
void connectWiFi() {
  networkPrepSound();

  lcd.clear();
  lcd.setCursor(0,0);
  lcd.write(2);
  lcd.print("Connecting WiFi");

  WiFi.begin(WIFI_SSID, WIFI_PASS);

  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }

  Serial.println("\nWiFi Connected");
  Serial.print("IP: ");
  Serial.println(WiFi.localIP());

  lcd.clear();
  lcd.setCursor(0,0);
  lcd.write(3);
  lcd.print("WiFi Connected");
  uiBeep();
  delay(1200);
}

/* ================= MQTT ================= */
void reconnectMQTT() {

  if (WiFi.status() != WL_CONNECTED) return;

  while (!client.connected()) {

    Serial.print("Connecting to MQTT...");

    lcd.clear();
    lcd.setCursor(0,0);
    lcd.print("Connecting MQTT");

    if (client.connect(("FruitGuard_LCD_" + String(ESP.getChipId(), HEX)).c_str())) {

      Serial.println("Connected!");

      client.subscribe(ALERT_TOPIC);
      client.subscribe(T1_TOPIC);
      client.subscribe(H1_TOPIC);
      client.subscribe(T2_TOPIC);
      client.subscribe(H2_TOPIC);

      lcd.clear();
      lcd.setCursor(0,0);
      lcd.write(3);
      lcd.print("MQTT Online");
      uiBeep();
      delay(1200);

    } else {

      Serial.print("Failed, state=");
      Serial.println(client.state());
      delay(3000);
    }
  }
}

/* ================= MQTT CALLBACK ================= */
void callback(char* topic, byte* payload, unsigned int length) {
  String msg = "";
  for (unsigned int i = 0; i < length; i++)
    msg += (char)payload[i];

  float val = msg.toFloat();

  if (String(topic) == ALERT_TOPIC) alertState = (int)val;
  if (String(topic) == T1_TOPIC) t1 = val;
  if (String(topic) == H1_TOPIC) h1 = val;
  if (String(topic) == T2_TOPIC) t2 = val;
  if (String(topic) == H2_TOPIC) h2 = val;
}

/* ================= LCD DISPLAY ================= */
void showChamber(int ch) {
  lcd.clear();

  lcd.setCursor(2,0);
  lcd.print("Chamber ");
  lcd.print(ch);

  lcd.setCursor(0,1);
  lcd.write(0);

  if (ch == 1) {
    lcd.print(t1,1);
    lcd.print((char)223);
    lcd.print("C ");
    lcd.write(1);
    lcd.print(h1,1);
    lcd.print("%");
  } else {
    lcd.print(t2,1);
    lcd.print((char)223);
    lcd.print("C ");
    lcd.write(1);
    lcd.print(h2,1);
    lcd.print("%");
  }
}

/* ================= SETUP ================= */
void setup() {

  Serial.begin(115200);
  pinMode(BUZZER_PIN, OUTPUT);

  lcd.init();
  lcd.backlight();

  lcd.createChar(0, thermoIcon);
  lcd.createChar(1, dropIcon);
  lcd.createChar(2, wifiIcon);
  lcd.createChar(3, checkIcon);

  iotStartupBeat();
  slideText("MultiFruit Ripening Chamber");

  connectWiFi();

  client.setServer(MQTT_BROKER, MQTT_PORT);
  client.setCallback(callback);
  client.setKeepAlive(30);
  client.setSocketTimeout(5);
}

/* ================= LOOP ================= */
void loop() {

  if (WiFi.status() != WL_CONNECTED) {
    connectWiFi();
  }

  if (!client.connected()) {
    reconnectMQTT();
  }

  client.loop();

  if (millis() - lastDisplayUpdate > 4000) {
    lastDisplayUpdate = millis();
    showChamber(currentChamber);
    currentChamber = (currentChamber == 1) ? 2 : 1;
  }

  // Updated to use the new police siren
  if (alertState == 1) {
    policeSiren();
  } else {
    noTone(BUZZER_PIN);
  }
}