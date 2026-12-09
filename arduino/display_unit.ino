#include <ESP8266WiFi.h>
#include <PubSubClient.h>
#include <Wire.h>
#include <LiquidCrystal_I2C.h>

/* ================= WIFI ================= */
#define WIFI_SSID "YOUR_WIFI_SSID"
#define WIFI_PASS "YOUR_WIFI_PASS"

/* ================= MQTT ================= */
#define MQTT_BROKER "YOUR_MQTT_BROKER"
#define MQTT_PORT 1883
#define MQTT_USER "YOUR_MQTT_USER"
#define MQTT_PASS "YOUR_MQTT_PASS"

#define ALERT_TOPIC "fruitguard/alert_status"
#define T1_TOPIC "fruitguard/chamber1/temperature"
#define H1_TOPIC "fruitguard/chamber1/humidity"
#define T2_TOPIC "fruitguard/chamber2/temperature"
#define H2_TOPIC "fruitguard/chamber2/humidity"

/* ================= HARDWARE ================= */
#define BUZZER_PIN D5
LiquidCrystal_I2C lcd(0x27, 16, 2);

WiFiClient espClient;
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

    if (client.connect("FruitGuard_LCD", MQTT_USER, MQTT_PASS)) {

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
  client.setKeepAlive(60);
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