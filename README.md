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

A normal refrigerator or cooling chamber becomes a controlled chamber. A sensing device watches the air inside, the readings travel over MQTT, and the dashboards and an alert device react to them.

```mermaid
flowchart TD
    subgraph CH["Ripening or storage chamber"]
        A(["Temperature, humidity and ethylene"]) --> B["Sensing device (ESP8266)"]
    end
    B -- "Wi-Fi" --> C{{"MQTT broker"}}
    C --> D["Web server (PHP)"]
    D --> H[("Database")]
    D --> E["Dashboards: FruitGuard, PolarPulse, SweetGuard"]
    E --> F{"Within the targets?"}
    F -- "No" --> G["Alert status"]
    G --> C
    C --> I[/"Alert device (ESP8266, LCD and buzzer)"/]

    classDef input fill:#1D4ED8,stroke:#1D4ED8,color:#fff
    classDef process fill:#6D28D9,stroke:#6D28D9,color:#fff
    classDef data fill:#047857,stroke:#047857,color:#fff
    classDef output fill:#B45309,stroke:#B45309,color:#fff
    class A input
    class B,C,D,E,F process
    class H data
    class G,I output
```

## ▶️ Use it

1. Open the live demo and choose an application.
2. Switch the device on: its temperature and humidity appear by themselves. When it is off, the last values it sent are shown.
3. Records you add are saved only in your own browser. The example names are made up.

This GitHub copy reads the readings through the project server at [planeto.in](https://www.planeto.in/backup/index.html), with `backend.js` standing in for the PHP files. The ethylene status and the buzzer alert work on the planeto.in site.

## 🔌 Device code

Add your Wi-Fi and broker details, then upload each sketch in `arduino/` to its device: `sensor_unit.ino` to the sensing device and `display_unit.ino` to the alert device. That is all.

## 🗂️ Directory structure

```text
FruitGuard/
├── index.html              home page
├── backend.js              sensor readings and saved records
├── pages/
│   ├── fruitguard.html     ripening chambers
│   ├── polarpulse.html     medicine storage
│   └── sweetguard.html     cake and sweet storage
├── arduino/
│   ├── sensor_unit.ino     sensing device
│   └── display_unit.ino    alert device
└── README.md
```

---

<div align="center">

Made by **[Nirban Roy](http://www.nirbanroy.com)** and team

</div>
