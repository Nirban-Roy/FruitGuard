<div align="center">

<img src="https://capsule-render.vercel.app/api?type=waving&color=0:14532d,100:f59e0b&height=180&section=header&text=FruitGuard&fontColor=ffffff&fontSize=42&fontAlignY=35&desc=Multi-Fruit%20Ripening%20Chamber&descAlignY=58" alt="FruitGuard" />

![HTML5](https://img.shields.io/badge/HTML5-E34F26?style=for-the-badge&logo=html5&logoColor=white) ![JavaScript](https://img.shields.io/badge/JavaScript-F7DF1E?style=for-the-badge&logo=javascript&logoColor=black) ![ESP8266](https://img.shields.io/badge/ESP8266-000000?style=for-the-badge&logo=espressif&logoColor=white) ![MQTT](https://img.shields.io/badge/MQTT-660066?style=for-the-badge&logo=mqtt&logoColor=white)

**[🚀 Live demo](https://nirban-roy.github.io/FruitGuard/)**

</div>

FruitGuard turns a refrigerator or cooling chamber into a controlled chamber that ripens several fruits naturally with ethylene, so small businesses do not need carcinogenic calcium carbide. The same refrigeration and monitoring system also serves two more uses.

## ✨ Applications

| Application | What it monitors |
| --- | --- |
| 🍌 **FruitGuard** (main use) | Two ripening chambers: temperature, humidity and ethylene against the targets of each fruit |
| 💊 **PolarPulse** | Medicine storage: trays, patients and dispensing schedule |
| 🍰 **SweetGuard** | Cake and sweet storage: chambers, stock and orders |

## 🏗️ System architecture

A normal refrigerator or cooling chamber becomes a controlled chamber. A sensing device watches the air inside, the readings travel over MQTT, and the dashboards and a display device react to them.

```mermaid
flowchart TD
    subgraph CH["Ripening or storage chamber"]
        A(["Temperature, humidity and ethylene"]) --> B["Sensing device (ESP8266)"]
    end
    B -- "Wi-Fi" --> C{{"NirbanMQTT broker (secure web)"}}
    C --> E["Dashboards: FruitGuard, PolarPulse, SweetGuard"]
    E --> H[("Records in the browser")]
    E --> F{"Within the targets?"}
    F -- "Alert status" --> C
    C --> I[/"Display device (ESP8266, LCD display and buzzer)"/]

    classDef input fill:#1D4ED8,stroke:#1D4ED8,color:#fff
    classDef process fill:#6D28D9,stroke:#6D28D9,color:#fff
    classDef data fill:#047857,stroke:#047857,color:#fff
    classDef output fill:#B45309,stroke:#B45309,color:#fff
    class A input
    class B,C,E,F process
    class H data
    class I output
```

## ▶️ Use it

1. Open the live demo and choose an application. The first connection can take a minute.
2. Switch the sensing device on: its readings appear by themselves.
3. The alert status is sent back to the display device, which shows the readings on its LCD and sounds the buzzer.
4. Records you add are saved only in your own browser. The example names are made up.

## 🔌 Device code

1. In the Arduino IDE add the ESP8266 board package and the libraries **PubSubClient**, **DHT sensor library** (Adafruit) and **LiquidCrystal I2C**.
2. In each sketch, type your Wi-Fi name and password.
3. Upload `sensor_unit.ino` to the sensing device and `display_unit.ino` to the display device. For a second sensing device, change `chamber1` to `chamber2`.

Both devices connect to [NirbanMQTT](https://github.com/Nirban-Roy/NirbanMQTT) by themselves. To use your own broker, deploy that repository and change its address in the two sketches and in `backend.js`.

| Topic | Sent by |
| --- | --- |
| `fruitguard/chamber1/temperature`, `humidity`, `ethylene` (also `chamber2`) | Sensing device |
| `fruitguard/alert_status` | Dashboard, read by the display device |

> The broker is open, so anyone who knows the topic names can read or send these messages.

## 🗂️ Directory structure

```text
FruitGuard/
├── index.html              home page
├── backend.js              MQTT connection and saved records
├── pages/
│   ├── fruitguard.html     ripening chambers
│   ├── polarpulse.html     medicine storage
│   └── sweetguard.html     cake and sweet storage
├── arduino/
│   ├── sensor_unit.ino     sensing device
│   └── display_unit.ino    display device
└── README.md
```

---

<div align="center">

Made by **[Nirban Roy](http://www.nirbanroy.com)** and team

</div>
