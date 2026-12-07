# DryWise: ราวตากผ้าหมุนหนีฝน (Prototype)

โน๊ตโปรเจกต์ Embedded System (CEDT) Final Project 2026
อัปเดตล่าสุด: 27 พ.ย. 2026 (เหลือเวลา 11 วันถึงวันนำเสนอ 8 ธ.ค.)

---

## 0. กำหนดการและบทลงโทษ

| วันที่ | งาน | สถานะ |
|---|---|---|
| 24 ต.ค. | Group + topic registration | ✅ |
| 30 ต.ค. | Proposal (1–2 หน้า) | ✅ ส่งแล้ว |
| 20 พ.ย. | Checkpoint video (≤2 นาที) | ✅ ส่งแล้ว |
| **อังคาร 8 ธ.ค. 23:59** | ส่งสไลด์, รายงาน PDF ≤10 หน้า, วิดีโอ 3–5 นาที (ลิงก์), โค้ด + ลิงก์ Git, peer evaluation | ☐ (grace period ถึง 06:00 วันที่ 9 ธ.ค. หลังจากนั้น −5 คะแนน/วัน) |
| อังคาร 8 ธ.ค. | นำเสนอ 10 นาที (รวมเดโมสด) + Q&A | ☐ จองคิวใน booking sheet (ลิงก์จะประกาศใน MyCourseVille) และเอา hotspot ไปเอง |

- milestone ที่ขาดหรือส่งช้าเกิน 24 ชม. หัก −2 คะแนนต่อครั้ง
- เงื่อนไขขั้นต่ำ M1–M8 ข้อไหนขาด หัก −2 คะแนนต่อข้อ

---

## 1. สรุปสถานะปัจจุบัน

สัญลักษณ์: ✅ ทำแล้ว / ◐ ทำบางส่วนหรือยังต้องยืนยัน / ☐ ยังไม่ทำ

| ส่วนงาน | สถานะ | หมายเหตุ |
|---|---|---|
| หัวข้อ DryWise, Proposal, Checkpoint video | ✅ | ส่งครบแล้ว |
| PlatformIO โปรเจกต์เดียว 2 env (node / gateway) | ✅ | บอร์ด ESP32 DevKit ปกติ 2 ตัว (`esp32dev`) |
| Node: DHT22 -> ESP-NOW (มี node_id, seq) | ✅ | |
| Node: Load cell 1 kg + HX711 ตรวจ "มีผ้า/ไม่มีผ้า" | ◐ | ทำงานบนโต๊ะแล้ว (ผ้าทำให้ค่าดิบลดราว 37,000 count, นอยส์ sd ~19–38 count) **เกณฑ์สุดท้ายจะตั้งใหม่หลังติดตั้งกับโครง/servo/ตะเกียบ** ดูข้อ 2.11 |
| Gateway: เซนเซอร์ฝน + MQTT ไป NETPIE | ✅ | ทดสอบแล้ว: ตอนแห้ง `rain_raw` ~4095 ตอนเปียกตรวจเจอ (ยังไม่ได้เก็บตัวเลขเป็น metric: ดูข้อ 2.13) |
| NETPIE Dashboard แสดงข้อมูลจาก gateway | ✅ | |
| Gateway: BMP280 + ประวัติความกด 3 ชม. เก็บลง NVS + NTP | ✅ | ทำงานแล้ว ประวัติข้ามการรีบูตได้ (ข้อ 2.12) `dp1h` / `dp3h` เริ่มมีค่าเมื่อสะสมครบเวลา |
| เว็บ Next.js + TypeScript | ◐ | มีโครงหน้าและ `/api/shadow` ดึงจาก NETPIE ฝั่ง server ยืนยันว่าแสดงค่าจริงทั้งหน้า |
| ล้างข้อมูลจำลองเก่าใน Shadow (`light_raw`, `sim`) | ◐ | ตรวจว่าไม่มีฟิลด์ค้าง |
| Device Schema + กราฟย้อนหลัง (เก็บข้อมูลอนุกรมเวลา) | ✅ | ตั้งแล้ว กราฟ `pressure_hpa` มีข้อมูลไหลเข้า ส่วน `dp1h_hpa` / `dp3h_hpa` ว่างจนกว่าจะสะสมครบ 1 / 3 ชม. |
| KY-018 (แสง) | ☐ | |
| Servo + กลไกราว + e-stop | ☐ | **พักไว้ก่อน เก็บเป็นตัวเลือก** (ข้อ 4.10, 4.11) |
| AI ทำนายฝน (รันบน gateway) | ◐ | สคริปต์ดึงข้อมูล Open-Meteo + เทรน + export C header พร้อมแล้ว (โฟลเดอร์ `ml/` ข้อ 4.6) ยังไม่ได้รันกับข้อมูลจริง และยังไม่ได้ใส่ใน gateway |
| Discord แจ้งเตือน (M6) ผ่าน webhook | ☐ | ดูข้อ 2.10 |
| FreeRTOS tasks / ISR / TLS (E1/E2/E5) | ☐ | ตอนนี้ใช้ queue + Arduino loop |
| Deploy Vercel | ☐ | ทางเลือก ยังไม่ตัดสินใจ |
| Git: commit ของทุกคน + ไม่มี secrets | ◐ | |

เซนเซอร์ที่ใช้งานได้แล้วมี **4 ชนิด** (DHT22 + load cell ที่ node, ฝน + BMP280 ที่ gateway) เหลือ KY-018 อีกตัวจะครบ 5 ชนิดตามเกณฑ์ M1

---

## 2. สิ่งที่ทำมาแล้ว

### 2.1 ขอบเขต Prototype

ราวตากผ้าเล็ก 1 ตัว แขนหมุนได้ 2 ตำแหน่ง: **นอกชายคา** (รับแดด) และ **ใต้ที่ร่ม** เมื่อ AI ทำนายว่าฝนจะตกหรือเซนเซอร์ฝนเจอน้ำ servo หมุนแขนเข้าที่ร่มและแจ้งเตือนผ่าน Discord ไม่มีพัดลม ไม่มีมอเตอร์ DC (เพิ่ม node ตัวที่สองภายหลังถ้ามีเวลา เพื่อ Scalability 3 คะแนน)

```
[Sensor Node: ESP32]  --ESP-NOW (JSON: node_id, seq, ...)-->  [Gateway: ESP32]
  - DHT22 (ตอนนี้)                                               - เซนเซอร์ฝน (ตอนนี้)
  - Load cell + HX711 (ภายหลัง)                                  - BMP280, KY-018, servo, AI (ภายหลัง)
                                                                |                        |
                                                     Wi-Fi hotspot + MQTT     Wi-Fi + HTTPS POST
                                                                v                        v
                           NETPIE 2020 (Shadow + Feed)                          Discord (webhook)
                                     |
                       NETPIE Dashboard / เว็บ Next.js
```

### 2.2 การต่อสาย (ESP32 DevKit ปกติ)

**Node**

| อุปกรณ์ | ขาโมดูล -> ESP32 |
|---|---|
| DHT22 | `+` -> 3V3, `out` -> GPIO27, `-` -> GND |
| HX711 | VCC -> **3V3**, GND -> GND, **DT -> GPIO25**, **SCK -> GPIO26** (เปลี่ยนจากแผนเดิม GPIO16/17 เพราะบอร์ดที่ใช้ไม่มีขานี้ให้ใช้) |
| Load cell -> HX711 | แดง -> E+, ดำ -> E−, ขาว -> A−, เขียว -> A+ (สีสายอาจต่างตามรุ่น ถ้าค่าติดลบไม่ต้องสลับสาย) |

**Gateway**

| อุปกรณ์ | ขาโมดูล -> ESP32 |
|---|---|
| เซนเซอร์ฝน | VCC -> **3V3** (ห้ามใช้ 5V), GND -> GND, AO -> GPIO35 (ADC1 input-only), DO -> GPIO25 (เตรียมไว้ทำ ISR) |
| BMP280 (I2C, โมดูล 6 ขา) | VCC -> **3V3**, GND -> GND, **SDA -> GPIO21**, **SCL -> GPIO22**, **CSB -> 3V3** (โหมด I2C), **SDO -> GND** (address 0x76) (ดูข้อ 2.12) |

ขาที่วางแผนไว้สำหรับอุปกรณ์ที่ยังไม่ต่อ (gateway)

| อุปกรณ์ | ขา |
|---|---|
| KY-018 (S) | GPIO34 (ADC1) ไฟ 3V3 |
| ปุ่ม e-stop | GPIO26 (INPUT_PULLUP, ISR) |
| Servo signal | GPIO18 |

ข้อควรระวัง
- GPIO25/26 บน node (HX711) กับบน gateway (DO ฝน / e-stop) เป็นคนละบอร์ด ไม่ชนกัน
- ใช้ขา ADC1 เท่านั้นสำหรับ analog (ADC2 ใช้ไม่ได้เมื่อเปิด Wi-Fi)
- ไฟ servo (ถ้าทำ) ต้องแยกจากบอร์ด ต่อ GND ร่วมกัน (ดูตัวเลือกข้อ 4.11)
- แผ่นฝนกัดกร่อนถ้าเปียกค้าง ตอนทดสอบใช้น้ำไม่กี่หยดแล้วเช็ดแห้งทุกครั้ง
- `WIFI_CH` ใน node ต้องตรงกับ channel ที่ gateway พิมพ์ตอนต่อ Wi-Fi (ตอนนี้ hotspot ใช้ channel 1) ถ้าเปลี่ยน hotspot หรือเปิดปิดใหม่ ให้เช็กอีกครั้ง

### 2.3 โครงสร้างโปรเจกต์ PlatformIO

```
ProjectEmbeded/
├─ platformio.ini
├─ .gitignore
├─ include/
│  ├─ messages.h
│  ├─ secrets.h            <- ห้าม commit
│  └─ secrets.example.h
├─ src/
│  ├─ node/main.cpp
│  └─ gateway/main.cpp
├─ ml/                      <- สคริปต์ Python ดึงข้อมูล Open-Meteo + เทรนโมเดลทำนายฝน (อยู่นอก src/ PlatformIO ไม่ build)
└─ (โฟลเดอร์เว็บ: แนะนำให้ย้ายไปชื่อ web/ แทน data/ ดูหมายเหตุข้อ 2.7)
```

**platformio.ini**
```ini
[platformio]
default_envs = gateway

[env]
platform = https://github.com/pioarduino/platform-espressif32/releases/download/stable/platform-espressif32.zip
board = esp32dev
framework = arduino
monitor_speed = 115200

[env:node]
build_src_filter = -<*> +<node/>
lib_deps =
    adafruit/DHT sensor library
    adafruit/Adafruit Unified Sensor
    bogde/HX711
upload_port = COM5
monitor_port = COM5
monitor_filters = send_on_enter
monitor_echo = yes
monitor_eol = LF

[env:gateway]
build_src_filter = -<*> +<gateway/>
lib_deps =
    knolleary/PubSubClient
    bblanchon/ArduinoJson@^7
    adafruit/Adafruit BMP280 Library
upload_port = COM6
monitor_port = COM6
```

- เปลี่ยน COM5/COM6 ให้ตรงกับบอร์ดจริง (Device Manager -> Ports หรือ PlatformIO -> Devices)
- ใช้ platform pioarduino เพื่อให้ได้ Arduino core 3.x (โค้ดเขียนสำหรับ core นี้)
- `pio` ไม่อยู่ใน PATH ของ PowerShell ปกติ: ใช้ไอคอนปลั๊กไฟที่แถบล่างของ VS Code (PlatformIO: New Terminal) หรือกดปุ่ม PROJECT TASKS -> env -> Upload

**.gitignore**
```
.pio/
.vscode/
include/secrets.h
```

### 2.4 โค้ดปัจจุบัน

**include/messages.h** (มีฟิลด์ `cloth`: อัปโหลดทั้ง node และ gateway ใหม่ทุกครั้งที่แก้ไฟล์นี้ ถ้าขนาดไม่ตรง gateway จะทิ้งแพ็กเก็ตเงียบ ๆ และข้อมูลจะหยุดไหล)
```cpp
#pragma once
#include <stdint.h>

typedef struct __attribute__((packed)) {
  char     node_id[8];
  uint32_t seq;
  float    w_g;     // น้ำหนักโดยประมาณ (g) -1 = ไม่มี HX711
  float    t_c;     // อุณหภูมิ (C)
  float    rh;      // ความชื้น (%)
  uint8_t  cloth;   // 1 = มีผ้า, 0 = ไม่มีผ้า, 255 = ไม่ทราบ
} Msg;
```

**include/secrets.example.h** (copy เป็น secrets.h แล้วใส่ค่าจริง)
```cpp
#pragma once
#define WIFI_SSID  "your-hotspot-name"
#define WIFI_PASS  "your-hotspot-password"
#define NP_CLIENT  "netpie-client-id"
#define NP_TOKEN   "netpie-token"
#define NP_SECRET  "netpie-secret"
#define DISCORD_WEBHOOK_URL "https://discord.com/api/webhooks/xxxx/yyyy"  // เป็นความลับ ห้าม commit
```

**src/node/main.cpp** (DHT22 + HX711 ตรวจมี/ไม่มีผ้า)
```cpp
#include <Arduino.h>
#include <WiFi.h>
#include <esp_now.h>
#include <esp_wifi.h>
#include <DHT.h>
#include <Preferences.h>
#include <math.h>
#include "HX711.h"
#include "messages.h"

#define DHT_PIN 27
#define HX_DT   25
#define HX_SCK  26
#define WIFI_CH 1   // ต้องตรงกับ channel ที่ gateway พิมพ์ออกมา

// broadcast ไปก่อน ภายหลังค่อยเปลี่ยนเป็น MAC จริงของ gateway
uint8_t GW_MAC[] = {0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF};

// ---------- ค่าตั้งต้นของการตรวจผ้า ----------
// ค่าดิบของ HX711 "ลดลง" เมื่อมีน้ำหนัก (ที่วัดได้บนโต๊ะ: ว่าง ~427000, มีผ้า ~390000)
#define DEFAULT_SIGNAL        37000.0f  // ใช้จนกว่าจะพิมพ์ p เพื่อวัดสัญญาณผ้าจริง (count)
#define ON_FRACTION           0.60f     // ค่าลดลง > 60% ของสัญญาณ -> มีผ้า
#define OFF_FRACTION          0.40f     // ค่าลดลง < 40% ของสัญญาณ -> ไม่มีผ้า
#define TRACK_FRACTION        0.15f     // ตาม baseline เมื่อค่าลดลงน้อยกว่าสัดส่วนนี้ของสัญญาณ
#define TRACK_ALPHA           0.02f     // ความเร็วการตาม baseline ต่อรอบ (~1 วินาที)
#define CONFIRM_SAMPLES       3         // ต้องเห็นสถานะใหม่ซ้ำกี่รอบ
#define DEFAULT_COUNTS_PER_G  2150.0f   // ค่าประมาณ ใช้แสดงกรัมโดยประมาณเท่านั้น

DHT dht(DHT_PIN, DHT22);
HX711 scale;
Preferences prefs;
uint32_t seq = 0;

float baseline = 0;                // ค่าดิบตอนไม่มีผ้า
bool  haveBaseline = false;
float signalCounts = DEFAULT_SIGNAL;
float countsPerG = DEFAULT_COUNTS_PER_G;
bool  clothPresent = false;
int   confirmCount = 0;
float lastRaw = 0, lastDrop = 0;
bool  hxOk = false;

bool hxReady() { return scale.wait_ready_timeout(1000); }  // กันค้างตอนไม่มี HX711
float readRaw(int n) { return (float)scale.read_average(n); }

void saveFloat(const char *key, float v) {
  prefs.begin("cloth", false);
  prefs.putFloat(key, v);
  prefs.end();
}

void loadSettings() {
  prefs.begin("cloth", false);
  if (prefs.isKey("base")) { baseline = prefs.getFloat("base"); haveBaseline = true; }
  signalCounts = prefs.getFloat("sig", DEFAULT_SIGNAL);
  countsPerG   = prefs.getFloat("cpg", DEFAULT_COUNTS_PER_G);
  prefs.end();
}

void handleSerial() {
  if (!Serial.available()) return;
  String cmd = Serial.readStringUntil('\n');
  cmd.trim();
  if (cmd.length() == 0) return;

  if (cmd == "t") {                              // ไม่มีผ้า -> ตั้ง baseline
    if (!hxReady()) { Serial.println("HX711 not ready"); return; }
    baseline = readRaw(20);
    haveBaseline = true;
    clothPresent = false; confirmCount = 0;
    saveFloat("base", baseline);
    Serial.printf("BASELINE ok (ว่าง) raw=%.0f\n", baseline);

  } else if (cmd == "p") {                       // แขวนผ้าแล้ว -> วัดสัญญาณผ้า
    if (!haveBaseline) { Serial.println("ทำ t (ไม่มีผ้า) ก่อน"); return; }
    if (!hxReady()) { Serial.println("HX711 not ready"); return; }
    float raw = readRaw(20);
    float sig = baseline - raw;
    if (sig < 500.0f) {
      Serial.println("สัญญาณน้อยเกินไป (<500 count) เช็กว่าแขวนผ้าแล้ว และ load cell ยึดแน่น");
      return;
    }
    signalCounts = sig;
    saveFloat("sig", sig);
    Serial.printf("SIGNAL ok: ผ้าทำให้ค่าลด %.0f count -> ON>%.0f OFF<%.0f\n",
                  sig, ON_FRACTION * sig, OFF_FRACTION * sig);

  } else if (cmd[0] == 'c') {                    // c<กรัม> = ถ้ารู้น้ำหนักของที่แขวนอยู่ (ไม่บังคับ)
    float grams = cmd.substring(1).toFloat();
    if (grams <= 0) { Serial.println("usage: c<grams> เช่น c20"); return; }
    if (!haveBaseline) { Serial.println("ทำ t ก่อน"); return; }
    if (!hxReady()) { Serial.println("HX711 not ready"); return; }
    float drop = baseline - readRaw(20);
    if (drop < 1.0f) { Serial.println("ค่าดิบไม่ได้ลดลง เช็กสายและการวางของ"); return; }
    countsPerG = drop / grams;
    saveFloat("cpg", countsPerG);
    Serial.printf("CAL ok: %.1f count/g\n", countsPerG);

  } else if (cmd == "r") {                       // ดูค่าดิบตอนนี้
    if (!hxReady()) { Serial.println("HX711 not ready"); return; }
    float raw = readRaw(10);
    Serial.printf("raw=%.0f baseline=%.0f drop=%.0f signal=%.0f\n",
                  raw, baseline, baseline - raw, signalCounts);

  } else if (cmd == "s") {                       // สถิติของ drop 20 ครั้ง (ดูนอยส์)
    if (!haveBaseline) { Serial.println("ทำ t ก่อน"); return; }
    if (!hxReady()) { Serial.println("HX711 not ready"); return; }
    const int N = 20;
    float sum = 0, sum2 = 0, mn = 1e9, mx = -1e9;
    for (int i = 0; i < N; i++) {
      float d = baseline - readRaw(5);
      sum += d; sum2 += d * d;
      mn = fminf(mn, d); mx = fmaxf(mx, d);
    }
    float mean = sum / N;
    float sd = sqrtf(fmaxf(0.0f, sum2 / N - mean * mean));
    Serial.printf("N=%d drop mean=%.0f min=%.0f max=%.0f sd=%.1f count\n", N, mean, mn, mx, sd);

  } else if (cmd == "x") {                       // ล้างค่าที่ตั้งไว้
    prefs.begin("cloth", false);
    prefs.clear();
    prefs.end();
    haveBaseline = false;
    signalCounts = DEFAULT_SIGNAL;
    countsPerG = DEFAULT_COUNTS_PER_G;
    clothPresent = false; confirmCount = 0;
    Serial.println("ล้างค่าแล้ว (baseline จะตั้งอัตโนมัติรอบถัดไป โดยสมมติว่าไม่มีผ้า)");

  } else {
    Serial.println("คำสั่ง: t=ไม่มีผ้า(ตั้ง baseline) | p=แขวนผ้าแล้ว(วัดสัญญาณ) | c<กรัม> | r=ดูค่า | s=สถิติ | x=ล้าง");
  }
}

// เรียกประมาณทุก 1 วินาที
void updateCloth() {
  hxOk = hxReady();
  if (!hxOk) return;
  float raw = readRaw(5);
  lastRaw = raw;

  if (!haveBaseline) {                           // ครั้งแรก: สมมติว่าราวว่าง
    baseline = raw;
    haveBaseline = true;
    Serial.println("ตั้ง baseline อัตโนมัติ (สมมติว่าไม่มีผ้า) แนะนำให้พิมพ์ t ตอนว่างจริง");
  }

  float drop = baseline - raw;
  lastDrop = drop;
  float onT  = ON_FRACTION  * signalCounts;
  float offT = OFF_FRACTION * signalCounts;

  bool want = clothPresent;
  if (!clothPresent && drop > onT)      want = true;
  else if (clothPresent && drop < offT) want = false;

  if (want != clothPresent) {
    if (++confirmCount >= CONFIRM_SAMPLES) { clothPresent = want; confirmCount = 0; }
  } else {
    confirmCount = 0;
  }

  // ตามการลอยของค่า เฉพาะตอนไม่มีผ้าและค่าอยู่ใกล้ baseline
  if (!clothPresent && fabsf(drop) < TRACK_FRACTION * signalCounts) {
    baseline += TRACK_ALPHA * (raw - baseline);
  }
}

void setup() {
  Serial.begin(115200);
  delay(1000);
  dht.begin();
  scale.begin(HX_DT, HX_SCK);
  loadSettings();
  Serial.printf("cloth detect: baseline=%s signal=%.0f (พิมพ์คำสั่งใดก็ได้เพื่อดูวิธีใช้)\n",
                haveBaseline ? "จากที่เก็บไว้" : "ยังไม่มี", signalCounts);

  WiFi.mode(WIFI_STA);
  esp_wifi_set_promiscuous(true);
  esp_wifi_set_channel(WIFI_CH, WIFI_SECOND_CHAN_NONE);
  esp_wifi_set_promiscuous(false);

  if (esp_now_init() != ESP_OK) Serial.println("ESP-NOW init failed");
  esp_now_peer_info_t peer = {};
  memcpy(peer.peer_addr, GW_MAC, 6);
  peer.channel = WIFI_CH;
  peer.encrypt = false;
  esp_now_add_peer(&peer);
}

void loop() {
  handleSerial();

  static uint32_t lastCloth = 0, lastSend = 0;
  uint32_t now = millis();

  if (now - lastCloth >= 1000) {
    lastCloth = now;
    updateCloth();
  }

  if (now - lastSend >= 5000) {
    lastSend = now;

    Msg m = {};
    strcpy(m.node_id, "rack01");
    m.seq = ++seq;
    m.t_c = dht.readTemperature();
    m.rh  = dht.readHumidity();
    m.w_g = -1;
    m.cloth = 255;
    if (hxOk && haveBaseline) {
      m.w_g = (lastDrop > 0) ? lastDrop / countsPerG : 0;   // กรัมโดยประมาณ
      m.cloth = clothPresent ? 1 : 0;
    }

    esp_err_t r = esp_now_send(GW_MAC, (uint8_t *)&m, sizeof(m));
    Serial.printf("seq=%u t=%.1f rh=%.1f raw=%.0f drop=%.0f cloth=%u w~%.1fg send=%s\n",
                  m.seq, m.t_c, m.rh, lastRaw, lastDrop, m.cloth, m.w_g,
                  r == ESP_OK ? "ok" : "fail");
  }

  delay(10);
}
```

**src/gateway/main.cpp** (เซนเซอร์ฝน + BMP280 + ประวัติความกดเก็บลง NVS + NTP + MQTT)
```cpp
#include <Arduino.h>
#include <WiFi.h>
#include <Wire.h>
#include <Preferences.h>
#include <time.h>
#include <esp_now.h>
#include <PubSubClient.h>
#include <ArduinoJson.h>
#include <Adafruit_BMP280.h>
#include <math.h>
#include "messages.h"
#include "secrets.h"

// ---------- เซนเซอร์ฝน ----------
#define RAIN_AO_PIN 35      // AO ของโมดูลฝน (ADC1)
#define RAIN_DO_PIN 25      // DO (เตรียมไว้ทำ ISR)
#define RAIN_DEBUG  1       // 1 = พิมพ์ค่าดิบทุก 1 วินาที ใช้ตอน calibrate
// ค่า raw ยิ่งต่ำยิ่งเปียก (ปรับตามผล calibrate)
#define RAIN_ON_BELOW   2500   // ต่ำกว่านี้ = ฝน
#define RAIN_OFF_ABOVE  3000   // สูงกว่านี้ = แห้ง (ช่องว่างกันค่ากระพริบ)

// ---------- BMP280 (I2C) ----------
#define I2C_SDA   21
#define I2C_SCL   22
#define BMP_DEBUG 1         // 1 = พิมพ์ค่าความกดทุก 10 วินาที
#define CLEAR_HIST_ON_BOOT 0   // ตั้งเป็น 1 แล้วอัปโหลดครั้งเดียวเพื่อล้างประวัติใน NVS (แล้วเปลี่ยนกลับเป็น 0)

Adafruit_BMP280 bmp;        // ใช้ Wire
bool  bmpOk = false;
float pressureHpa = NAN;
float bmpTempC = NAN;

// ---------- ประวัติความกด (เก็บลง NVS) ----------
struct HistSample { uint32_t t; float p; };       // t = เวลา epoch (วินาที UTC), p = hPa
const int      HIST_N         = 44;                // เก็บ ~3 ชม. 40 นาที ที่ 5 นาทีต่อค่า
const uint32_t HIST_STEP_MS   = 5UL * 60UL * 1000UL;
const uint32_t GAP_MAX_S      = 12UL * 60UL;       // ช่องว่างที่ยังนับว่าประวัติต่อเนื่อง (ทนการรีบูต 1 ครั้ง)
const uint32_t MATCH_TOL_S    = 6UL * 60UL;        // ตัวอย่างที่ใช้เทียบ ต้องใกล้เวลาเป้าหมายไม่เกินนี้
const uint32_t MIN_VALID_EPOCH = 1700000000UL;     // เวลาที่ต่ำกว่านี้ถือว่ายังไม่ซิงก์ NTP

HistSample hist[HIST_N];
int histCount = 0;          // จำนวนค่าที่มี
int histHead  = 0;          // ตำแหน่งที่จะเขียนถัดไป

struct HistStore { uint32_t magic; uint32_t n; HistSample s[HIST_N]; };
const uint32_t HIST_MAGIC = 0xB0A10001UL;

QueueHandle_t q;
WiFiClient net;
PubSubClient mqtt(net);

int  rainRaw = 4095;
bool rainState = false;

void onRecv(const esp_now_recv_info_t *info, const uint8_t *data, int len) {
  if (len == sizeof(Msg)) {
    Msg m;
    memcpy(&m, data, len);
    xQueueSend(q, &m, 0);
  }
}

// ---------- เวลา (NTP) ----------
bool timeValid() { return time(nullptr) > (time_t)MIN_VALID_EPOCH; }

void startNtp() {
  static bool started = false;
  if (started || WiFi.status() != WL_CONNECTED) return;
  configTime(0, 0, "pool.ntp.org", "time.google.com");
  started = true;
  Serial.println("NTP: เริ่มซิงก์เวลา");
}

// ---------- ฝน ----------
int readRainRaw() {
  long s = 0;
  for (int i = 0; i < 16; i++) { s += analogRead(RAIN_AO_PIN); delay(2); }
  return s / 16;
}

void updateRain() {
  rainRaw = readRainRaw();
  if (!rainState && rainRaw < RAIN_ON_BELOW) rainState = true;
  else if (rainState && rainRaw > RAIN_OFF_ABOVE) rainState = false;
}

// ---------- ประวัติความกด ----------
void histPush(uint32_t t, float p) {
  hist[histHead] = { t, p };
  histHead = (histHead + 1) % HIST_N;
  if (histCount < HIST_N) histCount++;
}

// i = 0 คือตัวอย่างที่เก่าที่สุด, i = histCount-1 คือใหม่ที่สุด
HistSample histAt(int i) {
  int idx = (histHead - histCount + i + 2 * HIST_N) % HIST_N;
  return hist[idx];
}

void histSave() {
  HistStore st;
  memset(&st, 0, sizeof(st));
  st.magic = HIST_MAGIC;
  st.n = histCount;
  for (int i = 0; i < histCount; i++) st.s[i] = histAt(i);
  Preferences prefs;
  prefs.begin("pressure", false);
  prefs.putBytes("hist", &st, sizeof(st));
  prefs.end();
}

void histLoad() {
  Preferences prefs;
  prefs.begin("pressure", false);
  if (prefs.getBytesLength("hist") == sizeof(HistStore)) {
    HistStore st;
    prefs.getBytes("hist", &st, sizeof(st));
    if (st.magic == HIST_MAGIC && st.n <= (uint32_t)HIST_N) {
      histCount = 0;
      histHead = 0;
      for (uint32_t i = 0; i < st.n; i++) histPush(st.s[i].t, st.s[i].p);
      Serial.printf("โหลดประวัติความกดจาก NVS: %d ค่า\n", histCount);
    }
  } else {
    Serial.println("ยังไม่มีประวัติความกดใน NVS");
  }
  prefs.end();
}

void histClearStorage() {
  Preferences prefs;
  prefs.begin("pressure", false);
  prefs.clear();
  prefs.end();
  Serial.println("ล้างประวัติความกดใน NVS แล้ว");
}

// ความกดตอนนี้ ลบ ความกดของตัวอย่างที่ใกล้เวลา (ตอนนี้ - ageS) ที่สุด
// ไม่มีตัวอย่างใกล้พอ (ภายใน MATCH_TOL_S) หรือเวลายังไม่ซิงก์ -> NAN
float histDelta(uint32_t ageS) {
  if (!timeValid() || isnan(pressureHpa) || histCount == 0) return NAN;
  uint32_t now = (uint32_t)time(nullptr);
  if (now < ageS) return NAN;
  uint32_t target = now - ageS;
  int best = -1;
  uint32_t bestDiff = 0xFFFFFFFFUL;
  for (int i = 0; i < histCount; i++) {
    uint32_t t = histAt(i).t;
    uint32_t diff = (t > target) ? (t - target) : (target - t);
    if (diff < bestDiff) { bestDiff = diff; best = i; }
  }
  if (best < 0 || bestDiff > MATCH_TOL_S) return NAN;
  return pressureHpa - histAt(best).p;
}

// จำนวนนาทีที่ประวัติต่อเนื่องจนถึงตอนนี้ (ไม่มีช่องว่างเกิน GAP_MAX_S)
int histContiguousMin() {
  if (!timeValid() || histCount == 0) return 0;
  uint32_t now = (uint32_t)time(nullptr);
  uint32_t prev = now;
  for (int i = histCount - 1; i >= 0; i--) {
    uint32_t t = histAt(i).t;
    if (t > prev) continue;                  // เวลาผิดปกติ ข้าม
    if (prev - t > GAP_MAX_S) break;         // เจอช่องว่าง
    prev = t;
  }
  return (int)((now - prev) / 60);
}

// พิมพ์ตัวอย่างทั้งหมดที่เก็บไว้ (ใช้ดูว่า NVS เก็บอะไรไว้) เรียกตอน NTP ซิงก์แล้ว
void histDump() {
  uint32_t now = (uint32_t)time(nullptr);
  Serial.printf("--- ประวัติความกดที่เก็บไว้ %d ค่า ---\n", histCount);
  for (int i = 0; i < histCount; i++) {
    HistSample s = histAt(i);
    Serial.printf("[%d] %.1f นาทีก่อน  p=%.2f hPa\n", i, (now - s.t) / 60.0f, s.p);
  }
  Serial.println("--- จบ ---");
}

// ---------- BMP280 ----------
bool initBmp() {
  Wire.begin(I2C_SDA, I2C_SCL);
  const uint8_t addrs[] = {0x76, 0x77};              // SDO ต่อ GND = 0x76, ต่อ 3V3 = 0x77
  const uint8_t ids[]   = {0x58, 0x60, 0x56, 0x57};  // BMP280 (0x58/0x56/0x57) หรือ BME280 (0x60)
  for (uint8_t a : addrs) {
    for (uint8_t id : ids) {
      if (bmp.begin(a, id)) {
        bmp.setSampling(Adafruit_BMP280::MODE_NORMAL,
                        Adafruit_BMP280::SAMPLING_X2,     // อุณหภูมิ
                        Adafruit_BMP280::SAMPLING_X16,    // ความกด
                        Adafruit_BMP280::FILTER_X16,
                        Adafruit_BMP280::STANDBY_MS_500);
        Serial.printf("BMP280 OK addr=0x%02X chip=0x%02X\n", a, id);
        return true;
      }
    }
  }
  Serial.println("BMP280 not found (เช็ก SDA=21 SCL=22 VCC=3V3 GND CSB=3V3 SDO=GND)");
  return false;
}

// เรียกทุก ~10 วินาที
void updateBmp() {
  if (!bmpOk) return;
  float p = bmp.readPressure() / 100.0f;   // Pa -> hPa
  float t = bmp.readTemperature();
  if (isnan(p) || p < 300.0f || p > 1100.0f) return;   // อ่านพลาด
  pressureHpa = p;
  bmpTempC = t;

  static float accSum = 0;
  static int   accN = 0;
  static uint32_t lastPush = 0;
  accSum += p; accN++;
  // เก็บลงประวัติทุก 5 นาที (ต้องซิงก์เวลาแล้ว เพื่อให้ตัวอย่างมีเวลาจริง)
  if (millis() - lastPush >= HIST_STEP_MS && accN > 0 && timeValid()) {
    lastPush = millis();
    histPush((uint32_t)time(nullptr), accSum / accN);
    accSum = 0; accN = 0;
    histSave();
    Serial.printf("HIST + p=%.2f n=%d (บันทึกลง NVS แล้ว)\n", p, histCount);
  }
}

// ---------- Wi-Fi / MQTT ----------
void connectWifi() {
  if (WiFi.status() == WL_CONNECTED) return;
  WiFi.begin(WIFI_SSID, WIFI_PASS);
  uint32_t t0 = millis();
  while (WiFi.status() != WL_CONNECTED && millis() - t0 < 15000) delay(500);
  if (WiFi.status() == WL_CONNECTED) {
    Serial.printf("WiFi OK, channel=%d  (เอาไปใส่ WIFI_CH ใน node)\n", WiFi.channel());
    Serial.print("Gateway MAC: ");
    Serial.println(WiFi.macAddress());
  } else {
    Serial.println("WiFi failed");
  }
}

void connectMqtt() {
  if (WiFi.status() != WL_CONNECTED || mqtt.connected()) return;
  if (mqtt.connect(NP_CLIENT, NP_TOKEN, NP_SECRET)) {
    Serial.println("MQTT connected");
  } else {
    Serial.printf("MQTT failed rc=%d\n", mqtt.state());
    delay(2000);
  }
}

void setup() {
  Serial.begin(115200);
  delay(1000);
  pinMode(RAIN_DO_PIN, INPUT);

#if CLEAR_HIST_ON_BOOT
  histClearStorage();
#endif
  histLoad();
  bmpOk = initBmp();

  WiFi.mode(WIFI_STA);
  connectWifi();

  mqtt.setServer("broker.netpie.io", 1883);
  mqtt.setBufferSize(512);

  q = xQueueCreate(10, sizeof(Msg));
  if (esp_now_init() != ESP_OK) Serial.println("ESP-NOW init failed");
  esp_now_register_recv_cb(onRecv);
}

void loop() {
  connectWifi();
  startNtp();
  connectMqtt();
  mqtt.loop();

  static bool ntpReported = false;
  if (!ntpReported && timeValid()) {
    ntpReported = true;
    Serial.printf("NTP OK epoch=%ld\n", (long)time(nullptr));
    histDump();
  }

  static uint32_t lastRain = 0, lastRainDbg = 0, lastBmp = 0, lastBmpTry = 0;
  uint32_t now = millis();

  if (now - lastRain >= 500) {          // เซนเซอร์ฝนทุก 500 ms
    lastRain = now;
    updateRain();
#if RAIN_DEBUG
    if (now - lastRainDbg >= 1000) {
      lastRainDbg = now;
      Serial.printf("rain_raw=%d DO=%d rain=%d\n", rainRaw, digitalRead(RAIN_DO_PIN), rainState);
    }
#endif
  }

  if (bmpOk) {
    if (now - lastBmp >= 10000) {       // BMP280 ทุก 10 วินาที
      lastBmp = now;
      updateBmp();
#if BMP_DEBUG
      Serial.printf("BMP280 p=%.2f hPa T=%.1f C hist=%d contiguous=%dmin dp1h=%.2f dp3h=%.2f\n",
                    pressureHpa, bmpTempC, histCount, histContiguousMin(),
                    histDelta(3600), histDelta(10800));
#endif
    }
  } else if (now - lastBmpTry >= 30000) {   // ลองหา BMP280 ใหม่ทุก 30 วินาที
    lastBmpTry = now;
    bmpOk = initBmp();
  }

  Msg m;
  if (xQueueReceive(q, &m, 100 / portTICK_PERIOD_MS)) {
    // นับแพ็กเก็ตที่หายจากช่องว่างของ seq (ใช้คำนวณ PDR)
    static uint32_t lastSeq = 0, lost = 0;
    if (m.seq <= lastSeq) lastSeq = 0;   // node รีบูต
    if (lastSeq && m.seq > lastSeq + 1) lost += m.seq - lastSeq - 1;
    lastSeq = m.seq;

    JsonDocument doc;
    JsonObject d = doc["data"].to<JsonObject>();
    d["node_id"] = m.node_id;
    d["seq"]     = m.seq;
    d["w_g"]     = m.w_g;
    if (m.cloth != 255) d["cloth"] = (m.cloth == 1);
    // ฟิลด์ที่อ่านพลาดจะไม่ส่ง (ไม่ส่ง null เพื่อไม่ให้ schema ปฏิเสธข้อมูลทั้งก้อน)
    if (!isnan(m.t_c)) d["t_c"] = m.t_c;
    if (!isnan(m.rh))  d["rh"]  = m.rh;
    d["rain"]     = rainState;
    d["rain_raw"] = rainRaw;
    d["lost"]     = lost;

    if (bmpOk && !isnan(pressureHpa)) {
      d["pressure_hpa"] = roundf(pressureHpa * 100.0f) / 100.0f;
      d["bmp_t_c"]      = roundf(bmpTempC * 10.0f) / 10.0f;
    }
    d["hist_min"] = histContiguousMin();          // นาทีที่ประวัติต่อเนื่องจนถึงตอนนี้
    float d1 = histDelta(3600), d3 = histDelta(10800);
    d["dp1h_ok"] = !isnan(d1);                    // บอกว่า dp ใน Shadow "สด" หรือเป็นค่าเก่าค้าง
    d["dp3h_ok"] = !isnan(d3);
    if (!isnan(d1)) d["dp1h_hpa"] = roundf(d1 * 100.0f) / 100.0f;
    if (!isnan(d3)) d["dp3h_hpa"] = roundf(d3 * 100.0f) / 100.0f;

    char buf[400];
    serializeJson(doc, buf);
    Serial.println(buf);
    if (mqtt.connected()) mqtt.publish("@shadow/data/update", buf);
  }
}
```

หมายเหตุ
- ประวัติเป็นคู่ (เวลา, ความกด) บันทึกลง NVS ทุก 5 นาที และ `histDelta()` คิดตามเวลาจริง จึงข้ามการรีบูตได้ `dp1h_hpa` / `dp3h_hpa` จะมีเมื่อมีตัวอย่างที่อายุใกล้ 1 / 3 ชม. (คลาดเคลื่อนได้ ±6 นาที) ไม่เดาค่า
- เปิด `histDump()` ตอน NTP ซิงก์ จะเห็นรายการตัวอย่างทั้งหมดที่เก็บไว้ใน Serial (NVS เปิดดูเป็นไฟล์ไม่ได้)
- `dp1h_ok` / `dp3h_ok` ใน JSON บอกว่า `dp*_hpa` ใน Shadow สดหรือค่าเก่าค้าง (Shadow เก็บฟิลด์เดิมไว้ถ้าหยุดส่ง) ใช้ `hist_min` ประกอบ
- ต้องมีอินเทอร์เน็ตเพื่อซิงก์ NTP ถ้ายังไม่ซิงก์ จะอ่านความกดต่อได้แต่ยังไม่เพิ่มประวัติ
- อัปโหลดโค้ดปกติ (`-t upload`) ไม่แตะ NVS อย่าใช้ `erase` และอย่าเปิด `CLEAR_HIST_ON_BOOT` ถ้าไม่ต้องการล้างประวัติ
- เขียน NVS ทุก 5 นาที (~288 ครั้ง/วัน) ประเมินจากสเปกทั่วไปว่าไม่เป็นปัญหาในช่วงเวลาของงานนี้ (ยังไม่ได้ทดสอบจริง)
- `lost` เป็นตัวนับใน RAM เริ่มใหม่เมื่อ gateway รีบูต คิด packet delivery rate ต่อรอบที่ไม่รีบูต
- ข้อความแรกหลังบูตอาจยังไม่มี `pressure_hpa` (อ่าน BMP280 ครั้งแรกหลังบูตประมาณ 10 วินาที)
- gateway ส่งขึ้น cloud เฉพาะตอนที่ node ส่งแพ็กเก็ตมา ถ้า node ดับ ฝั่ง cloud จะไม่เห็นข้อมูลของ gateway ด้วย (ถ้าต้องการ heartbeat ค่อยเพิ่มภายหลัง)
- เปลี่ยนจากเดิม: ถ้า DHT22 อ่านพลาด ไม่ส่งฟิลด์นั้นแทนการส่ง `null` เพราะ schema ที่ประกาศ `type: number` อาจปฏิเสธ `null`

**ขั้นตอนอัปโหลด**
1. อัปโหลด gateway ก่อน: `pio run -e gateway -t upload` แล้วเปิด `pio device monitor -e gateway` ดู `WiFi OK, channel=N`
2. ใส่ N ใน `WIFI_CH` ของ node
3. อัปโหลด node: `pio run -e node -t upload` ดู `send=ok` ทุก 5 วินาที และฝั่ง gateway เห็น JSON
4. ถ้าแก้ `messages.h` ต้องอัปโหลดทั้งสองบอร์ดใหม่

**Calibrate เซนเซอร์ฝน:** เปิด Serial Monitor ของ gateway ดูค่า `rain_raw` ตอนแห้ง (มัก ~4095) และตอนหยดน้ำ 2–3 หยด (ค่าลดลง) แล้วตั้ง `RAIN_ON_BELOW` ให้อยู่ระหว่างสองค่า และ `RAIN_OFF_ABOVE` สูงกว่าอีกราว 400–500 ถ้าพฤติกรรมกลับกัน ให้กลับเงื่อนไข

### 2.5 NETPIE 2020

- สร้าง Project -> Device `gateway` -> แท็บ Credential ได้ Client ID / Token / Secret ใส่ใน `include/secrets.h`
- Device ที่ต้องมีมีตัวเดียว (gateway) เพราะมีแต่ gateway ที่ต่อ NETPIE
- MQTT: host `broker.netpie.io` พอร์ต **1883** (ไม่เข้ารหัส) และ **1884** (TLS, ใช้ตอนทำ E5) ไม่ใช่ 8883
- topic ส่งข้อมูลเข้า Shadow: `@shadow/data/update` payload `{"data": {...}}`
- โควตาฟรี: 10 devices, 9 ล้านข้อความ/เดือน, 9 dashboards
- Shadow เก็บฟิลด์เดิมไว้ตลอด การส่งครั้งใหม่เขียนทับเฉพาะฟิลด์ที่ส่ง

**Data Source ของ dashboard:** Type = Device, Device = gateway, Privileges = Read Shadow + Read Feed (เพิ่ม Write Shadow/Publish Message ตอนทำปุ่มสั่ง servo)

**Schema สำหรับเก็บข้อมูลอนุกรมเวลา** (แท็บ Schema ของ Device) ตั้งแล้ว ข้อมูลย้อนหลังเริ่มสะสมตั้งแต่ตอนบันทึก schema
```json
{
  "additionalProperties": true,
  "properties": {
    "t_c":          { "type": "number", "operation": { "store": { "ttl": "7d" } } },
    "rh":           { "type": "number", "operation": { "store": { "ttl": "7d" } } },
    "w_g":          { "type": "number", "operation": { "store": { "ttl": "7d" } } },
    "rain_raw":     { "type": "number", "operation": { "store": { "ttl": "7d" } } },
    "lost":         { "type": "number", "operation": { "store": { "ttl": "7d" } } },
    "bmp_t_c":      { "type": "number", "operation": { "store": { "ttl": "7d" } } },
    "hist_min":     { "type": "number", "operation": { "store": { "ttl": "7d" } } },
    "pressure_hpa": { "type": "number", "operation": { "store": { "ttl": "30d" } } },
    "dp1h_hpa":     { "type": "number", "operation": { "store": { "ttl": "30d" } } },
    "dp3h_hpa":     { "type": "number", "operation": { "store": { "ttl": "30d" } } }
  }
}
```
- ใช้ `"additionalProperties": true` เพื่อไม่ให้ฟิลด์อื่น (`node_id`, `seq`, `rain`, `cloth`, `dp1h_ok`, `dp3h_ok`) ถูกปฏิเสธ
- เก็บความกดอากาศนานกว่า (30 วัน) เพื่อใช้เทียบกับข้อมูล Open-Meteo ตอนเทรนและทำรายงาน
- gateway ส่งข้อมูลทุก ~5 วินาที ผมไม่ทราบโควตาการเก็บ Feed ของแผนฟรี ถ้าโดนจำกัดให้ลด `ttl` ของฟิลด์ที่ไม่สำคัญ (เก็บ `pressure_hpa`, `dp1h_hpa`, `dp3h_hpa` ไว้นานสุด)
- ถ้าบันทึก schema แล้วข้อมูลหยุดเข้า Shadow ให้ลบ schema ชั่วคราวเพื่อดูว่า schema เป็นสาเหตุหรือไม่
- กราฟ `dp1h_hpa` / `dp3h_hpa` บน NETPIE ว่างได้จนกว่าจะสะสมประวัติครบ 1 / 3 ชม. (ไม่ใช่ข้อผิดพลาด) และตัวเลขกราฟเริ่มต้น 0-4 เป็นค่าตั้งต้นตอนไม่มีข้อมูล

**ตรวจว่าเก็บจริง** (PowerShell อิงรูปแบบ API ของ NETPIE ถ้าตอบ error ให้ตรวจเอกสาร)
```powershell
$id    = "ใส่ Client ID ของ gateway"
$token = "ใส่ Token ของ gateway"
$body  = @{
  start_relative = @{ value = 30; unit = "minutes" }
  metrics = @(@{ name = $id; tags = @{ attr = @("pressure_hpa") }; limit = 20 })
} | ConvertTo-Json -Depth 6
Invoke-RestMethod -Method Post -Uri "https://ds.netpie.io/feed/api/v1/datapoints/query" -Headers @{Authorization="Device ${id}:${token}"} -ContentType "application/json" -Body $body | ConvertTo-Json -Depth 10
```

### 2.6 เว็บ Next.js (โฟลเดอร์ drywiseversion2)

โครงสร้าง: `app/page.tsx`, `app/layout.tsx`, `app/globals.css`, `app/api/shadow/route.ts`, `components/{icons,MetricCard,Sparkline}.tsx`, `lib/types.ts`, `.env.example`

หลักการ: เบราว์เซอร์เรียก `/api/shadow` ของเราเอง แล้วฝั่งเซิร์ฟเวอร์ถือ Token ไปถาม NETPIE (Token ไม่ถึงเบราว์เซอร์)

**.env.local** (ห้าม commit, ห้ามขึ้นต้นด้วย NEXT_PUBLIC_)
```
NETPIE_CLIENT_ID=Client ID ของ gateway
NETPIE_TOKEN=Token ของ gateway
```

**app/api/shadow/route.ts** (ดึงจาก cloud อย่างเดียว ตัด mock ออก)
```ts
import { NextResponse } from "next/server";
import type { ApiResponse, Reading } from "@/lib/types";

export const dynamic = "force-dynamic";

const NETPIE_SHADOW_URL = "https://api.netpie.io/v2/device/shadow/data";
const NUMERIC_FIELDS = ["w_g", "t_c", "rh", "light_raw"] as const;

function fail(message: string, status: number) {
  return NextResponse.json({ error: message }, { status });
}

// timestamp อาจมาเป็นวินาทีหรือมิลลิวินาที: แปลงเป็นมิลลิวินาทีเสมอ
function toMs(ts: unknown): number {
  if (typeof ts !== "number" || !Number.isFinite(ts)) return Date.now();
  return ts < 1e12 ? ts * 1000 : ts;
}

export async function GET() {
  const id = process.env.NETPIE_CLIENT_ID;
  const token = process.env.NETPIE_TOKEN;
  if (!id || !token) {
    return fail("ยังไม่ได้ตั้ง NETPIE_CLIENT_ID / NETPIE_TOKEN ใน .env.local", 500);
  }

  try {
    const res = await fetch(NETPIE_SHADOW_URL, {
      headers: { Authorization: `Device ${id}:${token}` },
      cache: "no-store",
    });
    if (!res.ok) return fail(`NETPIE ${res.status}`, 502);

    const json = (await res.json()) as {
      data?: Record<string, unknown>;
      timestamp?: unknown;
    };
    const d = json.data;
    if (!d || typeof d.seq !== "number") {
      return fail("ยังไม่มีข้อมูลใน Shadow (gateway อาจยังไม่ส่ง)", 404);
    }

    const data = { ...d } as unknown as Reading;

    // เซนเซอร์ที่อ่านพลาดจะมาเป็น null: ตัดทิ้ง ไม่ให้หน้าเว็บเจอ null
    for (const k of NUMERIC_FIELDS) {
      const v = data[k] as unknown;
      if (typeof v !== "number" || !Number.isFinite(v)) {
        delete (data as Partial<Reading>)[k];
      }
    }

    const body: ApiResponse = {
      source: "netpie",
      timestamp: toMs(json.timestamp),
      data,
    };
    return NextResponse.json(body);
  } catch (e) {
    return fail(e instanceof Error ? e.message : "fetch failed", 502);
  }
}
```

**lib/types.ts:** ใช้ของเดิมได้ แต่แก้ให้ `light_raw` เป็น optional และเพิ่มฟิลด์
```ts
  light_raw?: number; // KY-018 (ยังไม่ต่อ)
  rain_raw?: number;  // เซนเซอร์ฝน ค่าดิบ 0-4095 (ยิ่งต่ำยิ่งเปียก)
  lost?: number;
  sim?: number;       // 1 = ข้อมูลจำลอง (ไม่ใช้แล้ว)
  cloth?: boolean;    // true = มีผ้าบนราว
  bmp_t_c?: number;    // อุณหภูมิจาก BMP280
  hist_min?: number;   // นาทีของประวัติความกดที่สะสมแล้ว
  dp1h_hpa?: number;   // ความกดเปลี่ยนใน 1 ชม.
  dp3h_hpa?: number;   // ความกดเปลี่ยนใน 3 ชม.
  dp1h_ok?: boolean;   // true = dp1h_hpa เป็นค่าสด (ไม่ใช่ค่าเก่าค้างใน Shadow)
  dp3h_ok?: boolean;
```

**แก้ app/page.tsx เล็กน้อย**
- `const STALE_MS = 15000;` (node ส่งทุก 5 วินาที)
- `series` กรองค่าที่ไม่ใช่ตัวเลขออกก่อนส่งให้ Sparkline
- การ์ดความสว่างขึ้น "ไม่มี KY-018" เมื่อไม่มี `light_raw`
- เพิ่ม Tile "เซนเซอร์ฝน" (แสดง `rain` และ `rain_raw`)
- ป้าย "ข้อมูลจำลอง" ขึ้นเมื่อ `source === "mock"` หรือ `r?.sim === 1`
- ปรับ `POLL_MS` เป็น 5000 ได้ (ไม่ได้ข้อมูลใหม่เร็วกว่ารอบที่ node ส่ง)

**วิธีรันเว็บ**
```
cd C:\Embedded\Project\ProjectEmbeded\data\drywiseversion2
node -v          # ต้อง 18.18 ขึ้นไป
npm install
Copy-Item .env.example .env.local   # แล้วใส่ค่าจริง
npm run dev      # เปิด http://localhost:3000
```
แก้ `.env.local` แล้วต้อง Ctrl+C และรัน `npm run dev` ใหม่ ส่วนการแก้ไฟล์ `.tsx` กด Ctrl+S แล้วหน้าเว็บรีเฟรชเอง

**ทดสอบ:** เปิด `http://localhost:3000/api/shadow` ต้องเห็น `"source":"netpie"` และค่าตรงกับ Serial ของ gateway

**หมายเหตุเรื่องโฟลเดอร์:** PlatformIO ใช้ชื่อ `data/` เป็นโฟลเดอร์ไฟล์ระบบของบอร์ด (LittleFS) ถ้าวันหนึ่งสั่ง `uploadfs` มันจะแพ็กทั้งโฟลเดอร์ รวม node_modules แนะนำให้ย้ายเว็บไปเป็น `web/`

### 2.7 วิธีรันเว็บ: ไม่รันบนบอร์ด (ตัดสินใจแล้ว) / Vercel เป็นทางเลือก (ยังไม่ตัดสินใจ)

**ตัดสินใจแล้ว: ไม่รันเว็บบนบอร์ด**
- Next.js ต้องมี Node.js ESP32 รันไม่ได้
- บอร์ดต้องเอา CPU/RAM ไปรับ ESP-NOW, รัน AI, คุม servo ตามข้อกำหนด safety, ส่ง MQTT และส่ง Discord
- AI ยังรันบนบอร์ดได้ตามแผน: gateway รันโมเดลแล้วใส่ผล (`p_rain`, `rack_pos`) ลง JSON ส่งขึ้น NETPIE เว็บแค่ดึงมาแสดง

**ยังไม่ตัดสินใจ: จะ deploy Vercel หรือไม่** (ทางเลือกที่มี)

| ทางเลือก | ข้อดี | ข้อเสีย |
|---|---|---|
| NETPIE Dashboard เป็นหลัก (ใช้อยู่แล้ว) | ไม่ต้องทำอะไรเพิ่ม ขึ้นข้อมูลได้แล้ว | หน้าตาจำกัดกว่าเว็บของเราเอง |
| เว็บ Next.js บน **localhost** (`npm run dev` หรือ `npm run build` + `npm start`) | ไม่ต้องตั้ง Vercel/GitHub เพิ่ม ใช้ตอนเดโมและถ่ายวิดีโอได้ | ต้องเปิดแล็ปท็อปและต่อเน็ตตลอดตอนเดโม คนอื่นเปิดดูไม่ได้ |
| เว็บ Next.js บน **Vercel** | ได้ลิงก์ public เปิดจากมือถือ/เครื่องไหนก็ได้ ใส่ในรายงานได้ | ต้องตั้ง repo/env vars; ใครมีลิงก์ก็เห็นข้อมูลสด (Token ไม่หลุดเพราะอยู่ฝั่ง server) |

แนวทางตัดสินใจ: ถ้าอยากเปิดดูจากมือถือตอน field test หรือใส่ลิงก์ในรายงาน ให้ deploy ถ้าไม่ก็ใช้ localhost + NETPIE dashboard เป็นตัวสำรองได้ โปรเจกต์ไม่จำเป็นต้องพึ่ง Vercel ควรตัดสินใจก่อนเริ่ม field test (~1 ธ.ค.)

### 2.8 Deploy บน Vercel (ทางเลือก ทำเมื่อตัดสินใจใช้)

1. เช็กว่า secrets ไม่ถูก track: `git check-ignore -v include/secrets.h data/drywiseversion2/.env.local` ต้องขึ้น 2 บรรทัด ถ้าเคย commit token หรือ webhook ไปแล้ว ให้สร้างของใหม่ (NETPIE Token / Discord webhook)
2. `npm run build` ในโฟลเดอร์เว็บต้องผ่าน (Vercel ล้มทันทีถ้ามี TypeScript error)
3. push ขึ้น GitHub (`git status` ต้องไม่มี secrets.h, .env.local, node_modules, .pio)
4. vercel.com -> Add New -> Project -> เลือก repo -> **Root Directory** ชี้ไปโฟลเดอร์เว็บ -> ใส่ Environment Variables `NETPIE_CLIENT_ID`, `NETPIE_TOKEN` -> Deploy
5. ทดสอบ `https://<ลิงก์>/api/shadow` และหน้าแรก
6. แก้ env ภายหลังต้อง Redeploy

### 2.9 ปัญหาที่เจอและวิธีแก้

| อาการ | สาเหตุ / วิธีแก้ |
|---|---|
| `pio` is not recognized | ใช้ PlatformIO terminal (ไอคอนปลั๊กไฟ) หรือปุ่ม PROJECT TASKS |
| Node build ล้มเหลว undefined reference to `setup()`/`loop()` | ไม่มีไฟล์ `src/node/main.cpp` (ผิดที่/ชื่อ/นามสกุล .txt) |
| `Device disabled` ตอนเรียก REST | ใช้ข้อความตัวอย่าง `CLIENTID:TOKEN` ต้องใส่ค่าจริงของ gateway |
| ค่าแสง/ป้ายจำลองยังค้างหลังเลิกส่ง | Shadow เก็บฟิลด์เดิม ล้างด้วยคำสั่งข้างล่าง |
| gateway พิมพ์ MAC เป็น 00:00:... | พิมพ์ก่อน Wi-Fi เริ่ม แก้โดยพิมพ์หลัง `connectWifi()` (แก้แล้ว) ไม่กระทบเพราะใช้ broadcast |
| node `send=ok` แต่ gateway ไม่รับ | `WIFI_CH` ไม่ตรงกับ channel ของ hotspot |
| MQTT `rc=5` | Client ID/Token/Secret ผิดหรือสลับ |
| คำเตือน `Pin is not configured as analog channel` ตอนบอร์ดบูต | มาจากบรรทัด `analogSetPinAttenuation(...)` ที่เรียกก่อน `analogRead` ครั้งแรก ไม่กระทบการทำงาน ลบบรรทัดนั้นออก (ลบจากโค้ดในโน้ตนี้แล้ว) |
| อัปโหลดแล้วขึ้น `No more data to read from the serial port` ตอน `Hard resetting` | โค้ดมักลงครบแล้ว แต่พอร์ต USB สะดุดตอนรีเซ็ต ให้เปิด `pio device monitor` ดูว่าบอร์ดบูตปกติ ถ้าไม่ปกติ เปลี่ยนสาย/พอร์ต USB, ใส่ `upload_speed = 115200`, ปิดโปรแกรมที่จับ COM ค้างอยู่ |
| เลข COM สลับหลังเสียบ-ถอด | ถอดบอร์ดอื่นออก ดู Device Manager แล้วแก้ `upload_port` / `monitor_port` ให้ตรง เพื่อไม่ให้อัปโค้ดผิดบอร์ด |
| node/gateway ข้อมูลหยุดไหลหลังแก้ `messages.h` | ขนาดแพ็กเก็ตไม่ตรงกัน (gateway ทิ้งแพ็กเก็ตเงียบ ๆ) อัปโหลดทั้งสองบอร์ดใหม่ |
| HX711 ขึ้น `HX711 not ready` | เช็ก VCC (3V3), GND, DT -> GPIO25, SCK -> GPIO26 และสายหลวม |
| ค่าดิบ HX711 ค้างที่ 8388607 หรือ −8388608 | ค่าเต็มสเกล มักเกิดจากสายสัญญาณหลุด/ต่อผิด (E+/E−/A+/A−) |
| baseline ของ load cell เปลี่ยนเป็นหมื่น count หลังขยับกลไก | ปกติ ให้พิมพ์ `t` (ไม่มีผ้า) แล้ว `p` (แขวนผ้า) ใหม่ทุกครั้งที่ขยับกลไกหรือยึด load cell ใหม่ |
| `BMP280 not found` | เช็ก SDA=GPIO21, SCL=GPIO22, VCC=3V3, GND, address (0x76/0x77) และดูข้อ 2.12 |
| ตัวอักษรเพี้ยน (����) ที่ต้นบางบรรทัดของ Serial Monitor | พบเป็นครั้งคราว (ประมาณ 3 ครั้งใน ~30 บรรทัดที่เก็บไว้) ข้อมูลที่ส่งขึ้น cloud ไม่เสีย (`seq` ต่อเนื่อง `lost` = 0) สงสัยสาย/พอร์ต USB-Serial ลองเปลี่ยนสายสั้นแบบมีขาข้อมูลและพอร์ตอื่น ถ้ามีบอร์ดรีเซ็ตหรือ brownout ด้วยให้เช็กไฟ |

**ล้าง Shadow (PowerShell)**
```powershell
$id    = "ใส่ Client ID ของ gateway"
$token = "ใส่ Token ของ gateway"
Invoke-RestMethod -Method Post -Uri "https://api.netpie.io/v2/device/shadow/data" -Headers @{Authorization="Device ${id}:${token}"} -ContentType "application/json" -Body '{"data":{}}'
```
(POST = overwrite ตามเอกสาร NETPIE) หลังล้าง ข้อมูลจริงจาก gateway จะเข้ามาใน 5 วินาที อย่าส่ง Token ในแชตหรือแคปหน้าจอที่มีค่าจริง

### 2.10 Discord แจ้งเตือน (M6)

ใช้ **Discord webhook** ไม่ต้องมีบอท ไม่ต้อง OAuth gateway ส่ง HTTPS POST ไปที่ URL ของ webhook โดยตรง

**ตั้งค่า**
1. สร้าง Discord server ของกลุ่ม (หรือใช้อันที่มี) แล้วสร้างช่อง เช่น `#drywise-alerts`
2. Server Settings -> Integrations -> Webhooks -> New Webhook (เลือกช่อง) -> Copy Webhook URL (รูปแบบ `https://discord.com/api/webhooks/{id}/{token}`)
3. ใส่ URL ใน `include/secrets.h` เป็น `DISCORD_WEBHOOK_URL` ห้าม commit เพราะใครมี URL นี้ก็โพสต์เข้าช่องได้ ถ้าหลุดให้ลบ webhook แล้วสร้างใหม่

**รูปแบบการส่ง:** POST JSON `{"content": "ข้อความ"}` ไปที่ URL (ข้อความยาวไม่เกิน 2000 ตัวอักษร) ถ้าสำเร็จจะตอบ **204 No Content** ไม่มี body ถ้าโดน rate limit จะตอบ **429** พร้อม `retry_after` ให้ใส่ cooldown ฝั่งบอร์ดและอย่าส่งถี่

**ทดสอบ webhook จาก PowerShell ก่อนเขียนโค้ดบอร์ด** (ใช้ UTF-8 bytes เพื่อให้ภาษาไทยไม่เพี้ยน)
```powershell
$url  = "ใส่ Webhook URL"
$body = [System.Text.Encoding]::UTF8.GetBytes('{"content":"ทดสอบ DryWise"}')
Invoke-RestMethod -Method Post -Uri $url -ContentType "application/json; charset=utf-8" -Body $body
```
ข้อความต้องขึ้นในช่อง Discord (คำสั่งไม่แสดงผลลัพธ์เพราะตอบ 204)

**โค้ดฝั่ง gateway (ตัวอย่าง)**
```cpp
#include <WiFiClientSecure.h>
#include <HTTPClient.h>
#include <ArduinoJson.h>

bool sendDiscord(const char *text) {
  if (WiFi.status() != WL_CONNECTED) return false;
  WiFiClientSecure client;
  client.setInsecure();   // ต้นแบบ: ไม่ตรวจใบรับรอง (ต้องระบุในรายงาน; ถ้าทำ E5 ให้ใช้ setCACert)
  HTTPClient http;
  if (!http.begin(client, DISCORD_WEBHOOK_URL)) return false;
  http.addHeader("Content-Type", "application/json");

  JsonDocument doc;
  doc["content"] = text;
  String body;
  serializeJson(doc, body);

  int code = http.POST(body);
  http.end();
  return code == 204 || code == 200;   // 429 = โดน rate limit
}
```

**ข้อควรระวังในการออกแบบ**
- การทำ HTTPS ใช้เวลาและ RAM มาก (handshake อาจกินเวลาหลายร้อย ms ถึงวินาที) จึงให้ส่งผ่าน **`notify_task` แยก** ที่รับข้อความจาก queue ตั้ง stack ≥ 8 KB เพื่อไม่ให้การแจ้งเตือนทำให้การคุม servo ช้าลง (ข้อนี้ยังเป็นหลักฐานสำหรับ E1)
- ส่งเฉพาะตอนสถานะเปลี่ยน และมี cooldown ต่อประเภทเหตุการณ์ (เช่น ≥60 วินาที) ไม่งั้นข้อความจะรัวตอนค่าเซนเซอร์กระพริบ

**เหตุการณ์ที่ควรแจ้ง**

| เหตุการณ์ | ตัวอย่างข้อความ |
|---|---|
| ระบบเริ่มทำงาน | DryWise gateway เริ่มทำงาน |
| ตรวจพบฝน (ISR) | ตรวจพบฝน ราวกำลังเข้าที่ร่ม |
| AI ทำนายว่าฝนจะตก | โอกาสฝน 72% ราวกำลังเข้าที่ร่ม |
| ราวออกไปตากอีกครั้ง | ฝนหยุดแล้ว ราวออกไปตาก |
| servo ติดขัด / กด e-stop | servo ติดขัด หยุดการทำงาน |
| node ไม่ส่งข้อมูล (เช่น >30 วินาที) / กลับมา | rack01 ไม่ส่งข้อมูล / rack01 กลับมาออนไลน์ |

### 2.11 Load cell + HX711: ตรวจ "มี/ไม่มีผ้า" (บนโต๊ะ ยังไม่ติดโครง)

**เปลี่ยนจุดประสงค์:** ไม่วัดน้ำหนักให้แม่น (ตอนนี้ไม่มีของถ่วง/ตาชั่งเทียบ และลอจิกควบคุมต้องการแค่ว่า "มีผ้าบนราวไหม") แต่ตรวจเป็น มี/ไม่มี จากการที่ค่าดิบของ HX711 ลดลงเมื่อมีน้ำหนัก ตัวเลขกรัมที่แสดงเป็น **ค่าประมาณ** (2,150 count ต่อกรัม จากสเปกทั่วไป ยังไม่ได้สอบเทียบจริง) ใช้โชว์บน dashboard เท่านั้น

**ผลที่วัดได้บนโต๊ะ (load cell 1 kg)**

| รายการ | ค่า |
|---|---|
| ค่าดิบตอนไม่มีผ้า | ~427,000 |
| ค่าดิบตอนมีผ้า | ~390,000 (ลดลงราว **37,000 count**) |
| นอยส์ตอนวัดซ้ำ (sd จากคำสั่ง `s`) | ~19–38 count |
| baseline ตอนว่างข้ามช่วงเวลา/การขยับกลไก | แกว่งตั้งแต่ ~404,000 ถึง ~450,000 (จึงใช้เกณฑ์ค่าดิบตายตัวไม่ได้) |

**หลักการในโค้ด node**
- `t` (ไม่มีผ้า) เก็บค่าดิบเป็น baseline, `p` (แขวนผ้าแล้ว) วัดว่าผ้าทำให้ค่าลดกี่ count แล้วเก็บเป็น "สัญญาณผ้า" (เก็บใน NVS ไม่หายเมื่ออัปโหลดโค้ดใหม่)
- มีผ้าเมื่อค่าลดลง > 60% ของสัญญาณ ไม่มีผ้าเมื่อ < 40% (hysteresis) และต้องเห็นสถานะใหม่ซ้ำ 3 รอบ (~4–5 วินาที)
- ตอนไม่มีผ้า baseline ตามการลอยของค่าช้า ๆ
- ส่ง `cloth` (true/false) และ `w_g` (กรัมโดยประมาณ) ผ่าน ESP-NOW ไป gateway แล้วขึ้น NETPIE

**คำสั่งใน Serial Monitor ของ node** (พิมพ์แล้วกด Enter)

| คำสั่ง | ทำอะไร |
|---|---|
| `t` | ไม่มีผ้า: ตั้ง baseline |
| `p` | แขวนผ้าแล้ว: วัดสัญญาณผ้า (แสดงเกณฑ์ ON/OFF) |
| `c<กรัม>` | (ไม่บังคับ) ถ้ารู้น้ำหนักของที่แขวนอยู่ ตั้ง count/g จริง เช่น `c20` |
| `r` | ดูค่าดิบ, baseline, drop, signal ตอนนี้ |
| `s` | สถิติของ drop 20 ครั้ง (ดูนอยส์) |
| `x` | ล้างค่าที่ตั้งไว้ |

**ติดตั้ง load cell บนโต๊ะ:** ลูกศรบนตัว load cell ชี้ลง, ปลายยึดแน่นกับฐานแข็ง (น็อตตามรูเกลียวของรุ่นที่ได้), ปลายอิสระลอยไม่แตะอะไร, เผื่อสายหย่อน, ห้ามแตะ/ขยับโต๊ะตอนกด `t`/`p`, รออุ่นเครื่อง 5–10 นาที

**ทำต่อหลังขึ้นโครงจริง (ตอนนี้ยังไม่ต้องทำ)**
- ติดตั้ง load cell เข้ากับ servo + ตะเกียบแล้วทำ `t` กับ `p` ใหม่ที่ตำแหน่งแขวนผ้าจริง
- ตรวจว่าที่ตำแหน่ง "นอกชายคา" กับ "ใต้ที่ร่ม" ค่าต่างกันแค่ไหน (ถ้าต่างกันมาก แปลว่าแกนไม่ตั้งตรงหรือสายดึง) และตั้งให้ gateway ใช้ค่า `cloth` เฉพาะตอน servo หยุดนิ่ง ทิ้งค่าช่วงกำลังหมุนและช่วงรอ 1–2 วินาทีหลังหยุด
- ถ้าผ้าทดสอบเบามาก (เช่น ทิชชู่) ต้องให้สัญญาณ `p` สูงกว่าการลอยของ baseline อย่างน้อยหลายเท่า ถ้าไม่ถึงให้เพิ่มจำนวนแผ่น/ใช้ผ้าที่หนักขึ้น/ยึดให้นิ่งขึ้น

**Metric ที่เก็บได้จากส่วนนี้:** ความถูกต้องในการตรวจผ้า (แขวน/เอาออกสลับ 20 ครั้ง นับว่า `cloth` ตรงความจริงกี่ครั้ง) และเวลาตั้งแต่วาง/เอาผ้าออกจนสถานะเปลี่ยน (คาดว่า ~4–5 วินาทีตาม debounce)

**แสดงบนเว็บ (ไม่บังคับ):** เพิ่ม `cloth?: boolean` ใน `Reading` (ทำแล้วในข้อ 2.6) และเพิ่ม Tile ใน `page.tsx`
```tsx
<Tile
  title="ผ้าบนราว"
  icon={<WeightIcon />}
  value={r?.cloth === undefined ? "รอเซนเซอร์" : r.cloth ? "มีผ้า" : "ไม่มีผ้า"}
  muted={r?.cloth === undefined}
/>
```

### 2.12 BMP280: ความกดอากาศ + ประวัติ 3 ชม. เก็บลง NVS (ใช้ทำนายฝน)

**ทำไมต้องมี:** ความกดอากาศที่ลดลงเป็นสัญญาณล่วงหน้าของฝน (เซนเซอร์ฝนรู้หลังฝนตกแล้ว) โมเดล AI ใช้ฟีเจอร์ "ความกดเปลี่ยนใน 1 ชม. และ 3 ชม." จึงต้องสะสมประวัติบนบอร์ด

**การต่อสาย (gateway, I2C) โมดูล 6 ขา**

| ขาบน BMP280 | ESP32 gateway | หมายเหตุ |
|---|---|---|
| VCC | 3V3 | |
| GND | GND | |
| SDA | GPIO21 | |
| SCL | GPIO22 | |
| CSB | 3V3 | ต่อ 3V3 = โหมด I2C (ต่อ GND จะเป็นโหมด SPI และ I2C ใช้ไม่ได้) |
| SDO | GND | กำหนด address = 0x76 (ต่อ 3V3 = 0x77) อย่าปล่อยลอย |

- โค้ดลองทั้ง address 0x76 และ 0x77 และ chip ID 0x58/0x56/0x57 (BMP280) หรือ 0x60 (BME280) ให้เอง ถ้าได้ BME280 ก็ใช้ได้ (ไม่ใช้ค่าความชื้น)
- ไลบรารี `adafruit/Adafruit BMP280 Library` (อยู่ใน `lib_deps` ของ env `gateway` แล้ว)
- **ตำแหน่งติดตั้ง:** ให้อากาศเข้าถึงตัวเซนเซอร์ (กล่องปิดสนิทจะวัดความกดเปลี่ยนไม่ได้ ต้องเจาะรู) ห่างจาก ESP32/regulator ที่ร้อน ไม่โดนลมแรง ห่างจากน้ำ

**ผลทดสอบ (26 พ.ย. 2026, ภายในห้อง, เปิดทิ้งไว้)**

| รายการ | ผลที่เห็น |
|---|---|
| ตรวจพบเซนเซอร์ | `BMP280 OK addr=0x76 chip=0x58` |
| ความกดสัมบูรณ์ | 1005.07–1005.32 hPa (อยู่ในช่วงปกติ) |
| ความนิ่งระยะสั้น | แกว่งราว ±0.02 hPa ภายในไม่กี่นาที ขยับราว 0.1 hPa ในรอบครึ่งชั่วโมง |
| อุณหภูมิจาก BMP280 | 29.7–30.5 °C เทียบ DHT22 29.8–29.9 °C (ต่างกันไม่เกิน ~0.6 °C ตัว BMP280 อยู่ใกล้ ESP32 ที่อุ่น จึงใช้ DHT22 เป็นหลัก) |
| ประวัติสะสม | `hist` เพิ่มทีละ 1 ค่าทุก 5 นาที, `contiguous` นับนาทีต่อเนื่อง |
| ประวัติข้ามการรีบูต | กด EN แล้วขึ้น `โหลดประวัติความกดจาก NVS: 3 ค่า` และ `contiguous=13min` (นับต่อจากเดิม) |
| เวลา NTP | `NTP OK epoch=1795685068` ตรงกับเวลาจริง (26 พ.ย. 2026 ประมาณ 16:24 น. เวลาไทย) |
| การส่งขึ้น cloud | Shadow มี `pressure_hpa`, `bmp_t_c`, `hist_min`, `dp1h_ok`, `dp3h_ok` และ `seq` ต่อเนื่อง `lost` = 0 |

ยังไม่ได้เทียบความกดสัมบูรณ์กับ Open-Meteo `surface_pressure` ของพื้นที่เดียวกัน (คาดว่าต่างกัน 1–2 hPa ซึ่งไม่เป็นปัญหาเพราะโมเดลใช้เฉพาะค่าที่เปลี่ยนไป)

**หลักการเก็บประวัติ (เวอร์ชัน NVS + NTP)**
- ทุก 5 นาที เก็บ (เวลา epoch, ความกดเฉลี่ย) ลง RAM และบันทึกลง NVS ทันที ตอนบูตโหลดกลับมา
- `dp1h` / `dp3h` = ความกดตอนนี้ − ความกดของตัวอย่างที่ใกล้เวลา (ตอนนี้ − 1 หรือ 3 ชม.) ที่สุด ต้องห่างเป้าหมายไม่เกิน 6 นาที ไม่งั้นไม่ส่งค่า (ไม่เดา)
- `hist_min` = จำนวนนาทีที่ประวัติต่อเนื่องจนถึงตอนนี้ (ช่องว่างระหว่างตัวอย่างไม่เกิน 12 นาที `GAP_MAX_S`)
- ส่ง `dp1h_ok` / `dp3h_ok` ทุกครั้งเพื่อบอกว่าค่าใน Shadow สดหรือค้าง
- เวลาที่คาดว่า `dp1h` / `dp3h` จะมีค่า: ราว 1 ชม. และ 3 ชม. หลังมีตัวอย่างแรกในประวัติ (ก่อนหน้านั้นขึ้น `nan` และ `dp*_ok: false` ซึ่งปกติ)

**วิธีดูว่า NVS เก็บอะไรไว้:** NVS เปิดดูเป็นไฟล์ไม่ได้ ดูผ่าน Serial Monitor ของ gateway
- ตอนบูต: `โหลดประวัติความกดจาก NVS: N ค่า` (เปิดมอนิเตอร์ค้างไว้ก่อนกด EN)
- ทุก 10 วินาที: `BMP280 p=... hist=N contiguous=Mmin ...`
- ตอน NTP ซิงก์: `histDump()` พิมพ์ตัวอย่างทั้งหมดและอายุเป็นนาที
- ใน Shadow: `hist_min`
- ล้างประวัติ: ตั้ง `CLEAR_HIST_ON_BOOT 1` อัปโหลดครั้งเดียวแล้วเปลี่ยนกลับเป็น 0

**ข้อควรรู้**
- ความกดอากาศเขตร้อนมีการขึ้นลงตามชั่วโมงของวันอยู่แล้วราว 1–2 hPa ต่อวัน (ประมาณจากความรู้ทั่วไป ยังไม่ได้ยืนยันกับข้อมูลพื้นที่) โมเดลจึงต้องมีฟีเจอร์ "ชั่วโมงของวัน" ด้วย
- ความกดจากเซนเซอร์เป็นความกดที่สถานี (station pressure) จึงตรงกับ `surface_pressure` ของ Open-Meteo มากกว่า `pressure_msl`
- WiFi channel ของ hotspot เปลี่ยนได้เอง (เคยเป็น 1 แล้วเป็น 11) ถ้าข้อมูลจาก node หยุดมา ให้เช็ก `WIFI_CH` ใน node เทียบกับ `channel=` ที่ gateway พิมพ์
- baseline if-else เพื่อเทียบกับโมเดล: "ความกดลด > X hPa ใน 3 ชม. และความชื้นสูง -> เสี่ยงฝน" (สคริปต์ใน `ml/` หาค่า X และเกณฑ์ความชื้นจากข้อมูลให้)

**ถ้า `BMP280 not found`**
- เช็ก SDA/SCL ไม่สลับ, VCC เป็น 3V3, CSB ต่อ 3V3, SDO ต่อ GND
- ลองสแกน I2C ชั่วคราวใน `setup()` ก่อน `initBmp()`
```cpp
  Wire.begin(21, 22);
  for (uint8_t a = 1; a < 127; a++) {
    Wire.beginTransmission(a);
    if (Wire.endTransmission() == 0) Serial.printf("I2C device at 0x%02X\n", a);
  }
```
ถ้าไม่เห็นอุปกรณ์เลย แปลว่าสายหรือไฟมีปัญหา ถ้าเห็น 0x76 หรือ 0x77 แต่ไลบรารีไม่รับ อาจเป็นชิปรุ่นอื่น

### 2.13 สรุปผลทดสอบเซนเซอร์และสิ่งที่ยังต้องเก็บเป็น metric

| เซนเซอร์ | ผลที่ทดสอบแล้ว | สิ่งที่ควรบันทึกเพิ่มเพื่อใส่รายงาน |
|---|---|---|
| DHT22 (node) | ค่าจริง ใกล้เคียง BMP280 (ต่างไม่เกิน ~0.6 °C) | เทียบกับเทอร์โมมิเตอร์/ไฮโกรมิเตอร์อ้างอิง (mean/min/max) |
| Load cell + HX711 (node) | ผ้าทำให้ค่าดิบลดราว 37,000 count นอยส์ sd ~19–38 count ตรวจ มี/ไม่มีผ้าได้บนโต๊ะ | แขวน/เอาผ้าออกสลับ 20 ครั้ง นับว่า `cloth` ตรงความจริงกี่ครั้ง และเวลาที่สถานะเปลี่ยน (หลังขึ้นโครงจริง) |
| เซนเซอร์ฝน (gateway) | แห้ง `rain_raw` ~4095 / เปียกตรวจเจอและขึ้น `rain` ตามจริง (รายงานจากการทดสอบด้วยมือ ยังไม่มีตัวเลข) | หยดน้ำ 10 ครั้ง นับว่าตรวจเจอกี่ครั้ง และเวลาจากหยดน้ำถึง `rain` เป็น true (จับเวลาจาก timestamp ใน Serial) |
| BMP280 (gateway) | ความกดนิ่ง ±0.02 hPa ประวัติข้ามการรีบูต NTP ถูกต้อง | เทียบ `surface_pressure` ของ Open-Meteo พื้นที่เดียวกัน; (ไม่บังคับ) ยกบอร์ดสูง ~1 เมตร ค่าควรลดราว 0.1 hPa |
| ESP-NOW node -> gateway | `lost` = 0 ใน log ที่ตรวจ (ช่วงสั้น) | คำนวณ packet delivery rate จากการรันต่อเนื่องหลายชั่วโมง และเวลา sensor -> dashboard |

---

## 3. Checkpoint: ส่งแล้ว (เก็บไว้ใช้อ้างอิง)

เกณฑ์ที่ใช้คือโชว์ข้อมูลไหลครบ node -> gateway -> cloud -> dashboard ในวิดีโอ ≤2 นาที ผ่านแล้ว

### โครงวิดีโอสุดท้าย (3–5 นาที) ที่ต้องส่งวันที่ 8 ธ.ค.

| เวลา (โดยประมาณ) | เนื้อหา |
|---|---|
| 0:00–0:30 | ปัญหา (ผ้าเปียกซ้ำจากฝน) ผู้ใช้จริง และแนวคิด DryWise |
| 0:30–1:15 | สถาปัตยกรรม: node, gateway, cloud, dashboard, ข้อความ JSON |
| 1:15–2:15 | เดโมระบบจริง: หยดน้ำ/สเปรย์ที่เซนเซอร์ฝน -> servo หมุนราวเข้าที่ร่ม -> Discord แจ้งเตือน -> dashboard เปลี่ยน |
| 2:15–3:00 | AI: ข้อมูลที่ใช้เทรน โมเดล ผลเทียบ baseline และตอนที่ AI สั่งราวเคลื่อนที่ |
| 3:00–3:45 | ผลทดสอบ: metrics (latency, PDR, accuracy), field test, ทดสอบ failure |
| 3:45–4:30 | ข้อจำกัด และสิ่งที่จะพัฒนาต่อ |

### ชุดส่งงานวันที่ 8 ธ.ค. (ผ่าน MyCourseVille)
- สไลด์นำเสนอ
- รายงาน PDF ≤10 หน้า (ไม่นับปก สารบัญ คำนำ เอกสารอ้างอิง ภาคผนวก) ภาษาไทยหรืออังกฤษ
- วิดีโอ 3–5 นาที อัปโหลด YouTube/Facebook/TikTok แล้วส่งลิงก์
- โค้ด (ไฟล์ archive) + ลิงก์ Git repo ที่เปิดจากอินเทอร์เน็ตได้ ห้าม commit รหัส Wi-Fi / API key / token
- Peer evaluation (ทุกคนส่งแยก)
- ในรายงานต้องประกาศการใช้ AI tools และอ้างอิงโค้ด/ไลบรารีที่ใช้

---

## 4. สิ่งที่ต้องทำต่อ

### 4.1 ของที่ต้องใช้เพิ่ม (BOM ที่เหลือ)

มีแล้ว: ESP32 ×2, DHT22, เซนเซอร์ฝน, Load cell 1 kg + HX711, BMP280

| อุปกรณ์ | จำนวน | ใช้ทำอะไร | หมายเหตุ |
|---|---|---|---|
| KY-018 (photoresistor) | 1 | แสงที่ gateway (เซนเซอร์ชนิดที่ 5) | ถ้ายังไม่มี |
| สายจั๊มเปอร์, breadboard 2 อัน, สาย USB ที่ส่งข้อมูลได้ | ตามต้องการ | ต่อวงจร | |
| ตาชั่งดิจิทัลครัว | 1 | เก็บ metric ความแม่นยำ (ไม่บังคับแล้ว สำหรับตรวจ มี/ไม่มีผ้า) | |
| สเปรย์ขวดเล็ก + ถาดรองน้ำ | 1 | จำลองฝนที่เซนเซอร์ฝน | |
| ผ้าทดสอบ (ผ้าเช็ดหน้าผืนเล็ก ทนกว่าทิชชู่) | หลายชิ้น | ตรวจ มี/ไม่มีผ้า | |

ของในส่วนกลไก/servo **พักไว้เป็นตัวเลือก** (ข้อ 4.10, 4.11): servo MG996R, แหล่งไฟ servo (ที่ชาร์จมือถือ 5 V ≥ 2 A หรือ MB102), ตัวเก็บประจุ 470–1000 µF 16 V (ไม่บังคับแต่ควรมี), ปุ่มกด e-stop, แผ่นฐาน, น็อต/สกรู, เทปกาว/กาว, เคเบิลไทร์, ตะเกียบ, หลังคาจำลองที่ร่ม

ตัดออกจากรายการแล้ว: adapter 5 V 3 A (ไม่จำเป็นสำหรับโหลดเบา), relay KY-019 (ใช้แทน servo/e-stop ไม่ได้), turntable bearing (เพิ่มทีหลังถ้าตะเกียบแกว่ง)

ทางเลือก: กล่องกันน้ำ IP65 ×2 (ถ้าทำ field test กลางแจ้ง), ESP32 + HX711 สำรอง, node ตัวที่สอง (ดูข้อ 4.5)

ซอฟต์แวร์/บริการที่ต้องเพิ่ม: Discord server + webhook (ข้อ 2.10), Python (scikit-learn/TensorFlow) สำหรับเทรนโมเดล, ไลบรารี TFLite Micro (หรือเขียน MLP เอง), (ทางเลือก) บัญชี Vercel

### 4.2 งานที่เหลือแยกตามส่วน

**Node (firmware)**
- ตั้งเกณฑ์ตรวจผ้าใหม่หลังติดตั้งกับโครง (ข้อ 2.11)
- (ถ้ามีเวลา) ACK/retry แบบ unicast ไป MAC ของ gateway แทน broadcast (E4)

**Gateway (firmware)**
- ต่อและทดสอบ BMP280 + ประวัติความกด (ข้อ 2.12); เพิ่ม KY-018 (`light_raw`)
- ISR สำหรับเซนเซอร์ฝน (ขา DO) และปุ่ม e-stop แล้วปล่อย semaphore
- แยก FreeRTOS tasks (`rx_task`, `ai_task`, `act_task`, `notify_task`) สื่อสารผ่าน queue/semaphore
- Discord: ส่ง HTTPS POST ไปที่ webhook ผ่าน `notify_task` แยก
- รันโมเดล AI บนบอร์ด แล้วส่ง `p_rain`, `rack_pos` ขึ้น NETPIE
- (ตัวเลือก) ควบคุม servo: หมุนช้า ๆ ทีละองศา, timeout, hysteresis (ข้อ 4.11)
- MQTT over TLS (พอร์ต 1884) สำหรับ E5
- (ทำถ้ามีเวลา) heartbeat ของ gateway เพื่อให้เห็นสถานะแม้ node ดับ และเก็บประวัติความกดลง NVS ให้ข้ามการรีบูต

**AI**
- (สคริปต์พร้อมแล้วใน `ml/` ข้อ 4.6) ดาวน์โหลดข้อมูลรายชั่วโมงย้อนหลังจาก Open-Meteo, สร้างฟีเจอร์และ label, เทรน MLP เล็ก, แปลงเป็น TFLite int8 (หรือ export น้ำหนักเป็นอาร์เรย์ C), ใส่ gateway
- ทำ baseline แบบ if-else และเทียบ precision/recall

**Cloud / เว็บ**
- ตั้ง Device Schema ให้เก็บข้อมูลอนุกรมเวลา (ข้อ 2.5) และทำกราฟย้อนหลังบน dashboard
- ต่อเว็บ Next.js กับข้อมูลจริงให้ครบ (ความกดอากาศ, ผ้าบนราว, โอกาสฝน, ตำแหน่งราว, สถานะฝน)

**ทดสอบ/เอกสาร**
- field test ต่อเนื่อง ≥24 ชม., ทดสอบ failure, วัด metrics (วัดซ้ำและรายงาน mean/min/max), ทำรายงาน/สไลด์/วิดีโอ, จองคิวนำเสนอ, peer evaluation

### 4.3 ทำอะไรเป็นอย่างต่อไป (ลำดับถัดไปทันที)

1. **รันสคริปต์ใน `ml/`:** ดึงข้อมูล Open-Meteo แล้วเทรนรุ่นแรก ดูผลเทียบ baseline และดูเกณฑ์ ON/OFF ที่ได้ (ข้อ 4.6)
2. **ตรวจว่า `dp1h_ok` / `dp3h_ok` เป็น true แล้ว** (ปล่อย gateway ทำงานต่อ อย่า `erase` และอย่าเปิด `CLEAR_HIST_ON_BOOT`)
3. **เก็บ metric ที่ยังไม่ได้บันทึก** (ข้อ 2.13): เซนเซอร์ฝน 10 ครั้ง, ความถูกต้องการตรวจผ้า, เทียบความกดกับ Open-Meteo, packet delivery rate
4. **ตั้ง Discord webhook** และให้ gateway แจ้งเตือนเมื่อเซนเซอร์ฝนตรวจพบน้ำ (ข้อ 2.10)
5. **แยก FreeRTOS tasks + ISR** ของเซนเซอร์ฝนใน gateway
6. ใส่ `rain_model.h` ใน gateway เมื่อเทรนได้แล้ว (ต้องคำนวณชั่วโมงท้องถิ่นจาก NTP ด้วย)
7. เพิ่ม KY-018 (ถ้ามีของ) เพื่อให้เซนเซอร์ครบ 5 ชนิด
8. **ตัดสินใจเรื่องโครง servo/ตะเกียบ** (ตัวเลือกข้อ 4.10, 4.11) ให้เร็ว เพราะต้องมีเวลาทดสอบกลไกและ field test

### 4.4 แผนตามวัน (ถึง 8 ธ.ค.)

| ช่วง | งาน |
|---|---|
| 24–27 พ.ย. | ✅ BMP280 + ประวัติ NVS/NTP, Schema/กราฟ, ทดสอบเซนเซอร์ฝน/load cell; ◐ สคริปต์ Open-Meteo + เทรน (รันกับข้อมูลจริง); ต่อ: Discord + ISR ฝน, KY-018, ยืนยันหน้าเว็บ, ล้าง Shadow |
| 27–30 พ.ย. | ขึ้นโครงราว (servo + ตะเกียบ + ยึด load cell) แล้วตั้งเกณฑ์ผ้าใหม่; e-stop; ทดสอบ servo; แยก FreeRTOS tasks |
| 1–3 ธ.ค. | ใส่โมเดลใน gateway; ต่อ closed loop (ISR ฝน, p_rain, hysteresis, timeout); MQTT TLS; **เริ่ม field test ≥24 ชม. ไม่ช้ากว่า 3 ธ.ค.** |
| 4–6 ธ.ค. | ทดสอบ failure (Wi-Fi หลุด, ถอดเซนเซอร์, ไฟดับ, servo ติดขัด); วัด metrics ซ้ำ; รายงาน/สไลด์/วิดีโอ 3–5 นาที; peer evaluation; จองคิวนำเสนอ |
| 7 ธ.ค. | ซ้อมเดโม แพ็กชุดส่งงาน (โค้ด + ลิงก์ Git + วิดีโอ + รายงาน + สไลด์) |
| 8 ธ.ค. | ส่งงานก่อน 23:59 และนำเสนอ (เตรียม hotspot และวิดีโอสำรอง) |

ระวังเรื่องเวลา: ถ้าสั่งออนไลน์ ให้ดูเวลาส่งก่อน (1–3 วัน) หรือซื้อจากร้านอิเล็กทรอนิกส์ใกล้ตัวเพื่อให้ทัน

### 4.5 ตัวเลือก Scalability (3 คะแนน)

| ระดับ | สิ่งที่ต้องทำ |
|---|---|
| 1 คะแนน | มี `node_id` ในทุกข้อความและโค้ด gateway รองรับหลาย node (**มีแล้ว**) |
| 2 คะแนน | 1 node จริง + อย่างน้อย 2 node จำลองทำงานพร้อมกัน gateway และ dashboard แยกแต่ละ node ได้ (ราคาถูก: จำลองด้วยบอร์ด/โค้ดที่ส่ง `rack02`, `rack03`) |
| 3 คะแนน | อย่างน้อย 2 node จริงทำงานพร้อมกัน (ต้องมี ESP32 + DHT22 + HX711 + load cell อีกชุด) |

ไม่ว่าเลือกระดับไหน ต้องเปลี่ยนชื่อฟิลด์ใน JSON ให้แยก node (เช่น `rack01_w_g`, `rack02_w_g` หรือโครงซ้อน `nodes.rack01.w_g`) และแก้ schema/dashboard/เว็บให้ตรง ไม่งั้นค่าของหลาย node จะเขียนทับกันใน Shadow

### 4.6 AI: ทำนายว่า "ฝนจะตกใน 1 ชั่วโมงข้างหน้าหรือไม่" (M4, E7)

1. ดึงข้อมูลรายชั่วโมงย้อนหลัง 2–3 ปีของพื้นที่ติดตั้งจาก Open-Meteo (ฟรี; ตรวจเอกสารก่อนใช้) ใช้ความกดอากาศผิวพื้น (`surface_pressure`) ความชื้น อุณหภูมิ ปริมาณฝน
2. ฟีเจอร์: ความกดอากาศ, ความกดที่เปลี่ยนใน 1 และ 3 ชม. (ตรงกับ `dp1h_hpa`, `dp3h_hpa` ที่ gateway คำนวณ), ความชื้น, อุณหภูมิ, ชั่วโมงของวัน; label = ฝนในชั่วโมงถัดไป > 0.1 mm
3. เทรน MLP เล็ก ๆ (scikit-learn/Keras) แปลงเป็น TFLite int8 แล้วฝังเป็นอาร์เรย์ C รันด้วย TFLite Micro บน gateway
4. **แผนสำรอง:** ถ้าไลบรารี TFLite Micro ไม่เข้ากับ Arduino-ESP32 core 3.x ให้ export น้ำหนัก MLP เป็นอาร์เรย์ C แล้วเขียน forward pass เองบนบอร์ด (ยังเป็นการรันโมเดลบนอุปกรณ์)
5. BMP280 ต้องสะสมประวัติความกด 3 ชม. ก่อนทำนายได้ ให้เปิดเครื่องทิ้งไว้ก่อนเดโม
6. ฤดูนี้ฝนน้อย: ตอนเดโมจำลองฝนด้วยสเปรย์ที่ raindrop (ทดสอบ ISR) และใช้โหมด replay ป้อนความกดอากาศช่วงก่อนฝนตกจริงให้โมเดล บอกตรง ๆ ในรายงานว่าเป็นการจำลอง
7. ทำ baseline แบบ if-else แล้วเทียบ precision/recall (ใช้ตอบ Q&A ว่าทำไมต้องใช้ AI: เซนเซอร์ฝนรู้หลังฝนตกแล้ว โมเดลทำนายก่อนตก)

#### สถานะและสคริปต์ใน `ml/` (ทำแล้ว ยังไม่ได้รันกับข้อมูลจริง)

| ไฟล์ | หน้าที่ |
|---|---|
| `ml/fetch_openmeteo.py` | ดึงข้อมูลรายชั่วโมง (`temperature_2m`, `relative_humidity_2m`, `surface_pressure`, `precipitation`) จาก Open-Meteo Historical Weather API (`/v1/archive`) ย้อนหลัง 3 ปี เขตเวลา Asia/Bangkok บันทึกเป็น CSV |
| `ml/train_rain_model.py` | สร้างฟีเจอร์ แบ่งข้อมูลตามเวลา (train 70% / val 15% / test 15%) เทรน MLP (16, 8) เทียบ baseline เลือกเกณฑ์ ON/OFF จาก validation และ export `rain_model.h` + `report.md` + `metrics.json` |
| `ml/requirements.txt`, `ml/README.md` | ไลบรารีที่ใช้และขั้นตอนรัน |

**วิธีรัน (PowerShell)**
```powershell
cd C:\Embedded\Project\ProjectEmbeded\ml
python -m venv .venv
.venv\Scripts\python.exe -m pip install -r requirements.txt
.venv\Scripts\python.exe fetch_openmeteo.py --lat 13.75 --lon 100.50
.venv\Scripts\python.exe train_rain_model.py --plots
```
ค่า `--lat/--lon` ตั้งต้นเป็นกรุงเทพฯ ตอนกลาง ให้เปลี่ยนเป็นพิกัดที่ติดตั้งจริง (ข้อมูลเป็นกริดราว 9–10 กม. จึงไม่ต้องเป๊ะ) ข้อมูลล่าสุดของ archive มาช้าราว 5 วัน สคริปต์จึงจบที่ "วันนี้ − 7 วัน"

**ฟีเจอร์ (เรียงตามลำดับที่ต้องส่งเข้า `rain_predict()`)**

| ฟีเจอร์ | มาจากไหนบนบอร์ด |
|---|---|
| `dp1h`, `dp3h` | BMP280 + ประวัติใน NVS (`histDelta(3600)`, `histDelta(10800)`) |
| `t_c`, `rh` | DHT22 (ผ่าน node) |
| `hour_sin`, `hour_cos` | ชั่วโมงเวลาท้องถิ่นจาก NTP: `sin/cos(2π·h/24)` |

label = มีฝน (> 0.1 mm) ในชั่วโมงถัดไป ไม่ใช้ความกดสัมบูรณ์เป็นฟีเจอร์ (BMP280 กับกริดต่างกันได้ 1–2 hPa) และไม่ใช้ `rain_now` ตามค่าเริ่มต้น เพราะ AI ต้องทำนายก่อนฝนตก (ใช้ `--use-rain-now` ถ้าต้องการเทียบ)

**ผลลัพธ์ใน `ml/out/`:** `rain_model.h` (น้ำหนัก + `rain_predict()` + `RAIN_P_ON` / `RAIN_P_OFF`), `report.md` (ตารางเทียบ baseline ผลที่แต่ละเกณฑ์ ความสำคัญฟีเจอร์ วางลงรายงานได้), `metrics.json`, `model.joblib`, กราฟ PR/calibration

**ใส่ใน gateway**
1. ก๊อป `ml/out/rain_model.h` ไปไว้ที่ `include/` แล้ว `#include "rain_model.h"`
2. ตั้งเวลาท้องถิ่น: `configTime(7 * 3600, 0, "pool.ntp.org", "time.google.com")` แล้วอ่านชั่วโมงด้วย `localtime_r` (ประวัติความกดใช้ epoch UTC ไม่กระทบ)
3. ประกอบฟีเจอร์ `float x[RAIN_N_FEATURES] = {dp1h, dp3h, t_c, rh, hour_sin, hour_cos};` แล้ว `float p = rain_predict(x);`
4. ทำนายเฉพาะเมื่อ `dp1h_ok` และ `dp3h_ok` เป็น true และมี `t_c`/`rh` ถ้าไม่ครบ ให้งดทำนาย (ใช้เซนเซอร์ฝน/ISR อย่างเดียว) และไม่ส่ง `p_rain`
5. ใช้ `RAIN_P_ON` / `RAIN_P_OFF` จากไฟล์ที่ export เป็นเกณฑ์ตัดสิน ไม่ใช่ 0.6 / 0.3 ตายตัว (ฝนเป็นเหตุการณ์ที่เกิดไม่บ่อย ความน่าจะเป็นที่โมเดลให้มักต่ำกว่าเกณฑ์ในแผนเดิม)

**สถานะการทดสอบ:** ผมทดสอบแล้วว่าสคริปต์รันจบและ C header ให้ผลตรงกับ sklearn (ต่างกัน < 1e-7) ด้วยข้อมูลจำลองในเครื่องของผู้ช่วย แต่ **ยังไม่ได้รันกับข้อมูล Open-Meteo จริง** (เครือข่ายของผู้ช่วยเข้า Open-Meteo ไม่ได้) ผลความแม่นยำจริงจึงยังไม่รู้ ต้องรันบนเครื่องคุณ

**ข้อจำกัดที่ต้องเขียนในรายงาน**
- ข้อมูลเทรนเป็น reanalysis ไม่ใช่เกจวัดฝน และไม่ใช่ข้อมูลจากเซนเซอร์ของเราเอง
- DHT22 บนบอร์ดมักอ่านอุณหภูมิสูง/ความชื้นต่ำกว่าอากาศจริงเล็กน้อย (domain shift) ควรเทียบกับข้อมูลที่เก็บเองใน NETPIE
- ประเมินแยกเฉพาะชั่วโมงที่ "ตอนนี้ยังไม่ตก" (กรณีที่ต้องทำนายล่วงหน้าจริง) เพราะรวมทั้งหมดจะดูดีเกินจริงจากฝนที่ตกต่อเนื่อง
- ตอนเดโมจำลองฝนด้วยสเปรย์ + replay และต้องบอกตรง ๆ ในรายงาน

### 4.7 ลอจิกควบคุม
- ISR ฝน -> เข้าที่ร่มทันที (ไม่ผ่านโมเดล)
- P(ฝน) ≥ `RAIN_P_ON` (จากสคริปต์เทรน ค่าตั้งต้นในแผนเดิมคือ 0.6) และมีผ้าบนราว (`cloth` = true) -> เข้าที่ร่ม + แจ้งเตือน
- P < `RAIN_P_OFF` (แผนเดิม 0.3) ต่อเนื่อง ~10 นาที ไม่มีฝน และแสงพอ -> ออกไปตาก
- รออย่างน้อย 5 นาทีก่อนสลับตำแหน่งแต่ละครั้ง (hysteresis)
- e-stop ISR -> หยุด servo ทันที
- servo หมุนช้า ๆ ทีละองศา มี timeout ถ้านานเกินกำหนดให้หยุดและแจ้งเตือน (M7)

### 4.8 ฟิลด์ JSON ที่ gateway ส่งขึ้น NETPIE

| ฟิลด์ | ที่มา | สถานะ |
|---|---|---|
| `node_id`, `seq`, `lost` | node / gateway | ✅ |
| `t_c`, `rh` | DHT22 (node) | ✅ |
| `w_g` (กรัมโดยประมาณ), `cloth` | load cell (node) | ✅ |
| `rain`, `rain_raw` | เซนเซอร์ฝน (gateway) | ✅ |
| `pressure_hpa`, `bmp_t_c`, `hist_min`, `dp1h_hpa`, `dp3h_hpa`, `dp1h_ok`, `dp3h_ok` | BMP280 (gateway) | ✅ (`dp*_hpa` มีเมื่อสะสมครบเวลา) |
| `light_raw` | KY-018 | ☐ |
| `p_rain` (0–1), `rack_pos` (`"sun"` / `"shade"`) | AI / servo | ☐ |

### 4.9 ความเสี่ยงและแผนสำรอง

| ความเสี่ยง | แผนสำรอง |
|---|---|
| ของมาช้า | ซื้อร้านใกล้ตัว; ทำ Discord/FreeRTOS/AI ที่ไม่ต้องรอฮาร์ดแวร์ก่อน |
| กลไกราวหมุนไม่เสถียร | ทำราวเล็กและเบามาก (ผ้า ≤300–500 g), ตัวเลือกข้อ 4.11 |
| baseline ของ load cell เปลี่ยนเมื่อขยับกลไก | ใช้เกณฑ์สัมพัทธ์ (ลดลงจาก baseline) และทำ `t`/`p` ใหม่หลังขยับ |
| BMP280 ต้องรอสะสม 3 ชม. หลังรีบูต | เปิดทิ้งไว้ก่อนเดโม; (ภายหลัง) บันทึกประวัติลง NVS |
| TFLite Micro ไม่เข้ากับ core | ใช้ MLP แบบเขียน forward pass เอง |
| ฤดูนี้ไม่มีฝนจริง | จำลองฝนด้วยสเปรย์ + replay ข้อมูลความกด และบอกในรายงาน |
| Wi-Fi มหาวิทยาลัยใช้ไม่ได้ | ใช้ hotspot มือถือ (2.4 GHz) และเตรียมวิดีโอสำรอง |
| เวลาไม่พอ | ตัดตามลำดับ: node ตัวที่สอง (ได้ 2 คะแนนด้วย node จำลองแทน) -> E4 -> E3 -> E5 ห้ามตัด: เซนเซอร์ 5 ชนิด, actuator, AI ที่คุม actuator, cloud + dashboard, Discord, Git ของทุกคน |

### 4.10 ตัวเลือกที่ยังไม่ตัดสินใจ (เก็บไว้ก่อน)

| เรื่อง | ตัวเลือก | หมายเหตุ |
|---|---|---|
| กลไก servo + ตะเกียบ | (ก) servo -> load cell -> ตะเกียบ (ผ้าแขวนบนตะเกียบ) หรือ (ข) servo -> ตะเกียบ -> load cell ที่ปลายตะเกียบ (แม่นกว่า ผ้าไม่ขึ้นกับจุดแขวน) | ดูข้อ 4.11 |
| ไฟ servo | ที่ชาร์จมือถือ 5 V ≥ 2 A / MB102 breadboard power module / ใช้ไฟบอร์ดตรง (เสี่ยงรีเซ็ต) | ทดสอบ brownout ก่อนเลือก |
| เกณฑ์ตรวจผ้า | ตั้งใหม่หลังติดตั้งกับโครงจริง (ข้อ 2.11) | |
| Deploy Vercel | NETPIE dashboard อย่างเดียว / เว็บ localhost / เว็บบน Vercel | ตัดสินใจก่อนเริ่ม field test (ข้อ 2.7) |
| Node ตัวที่สอง | node จริง (3 คะแนน) / node จำลอง (2 คะแนน) | ข้อ 4.5 |
| รัน AI บน gateway | TFLite Micro / MLP เขียน forward pass เอง | ข้อ 4.6 |
| TLS ของ Discord | `setInsecure()` (ต้นแบบ ต้องระบุในรายงาน) / `setCACert` (ถ้าทำ E5) | ข้อ 2.10 |
| Actuator ถ้า servo ไม่ทัน | ทางเลือกอื่นที่นับเป็น actuator ตามเกณฑ์ (เช่น มอเตอร์ DC, ปั๊ม, solenoid) | ระบุไว้ในเกณฑ์ M2 |

### 4.11 แนวทาง servo ที่เคยคิดไว้ (พักไว้)

- servo MG996R (เฟืองโลหะ) วางให้แกนตั้งตรงขึ้นบน ตะเกียบติดกับแขน servo กวาดในแนวระนาบ ราวมี 2 ตำแหน่ง (นอกชายคา / ใต้ที่ร่ม) อย่าตั้งมุมชิดปลายสุดของ servo
- load cell แท่งอยู่ระหว่างแขน servo กับตะเกียบ (ลูกศรชี้ลง ปลายยึดฝั่ง servo ปลายอิสระฝั่งตะเกียบ) ปลายยึดต้องแข็ง (น็อต ไม่ใช่เทปนุ่ม) ปลายอิสระต้องลอย เผื่อสายหย่อน แขวนผ้าตำแหน่งเดิมทุกครั้ง
- ชั่ง/ตรวจผ้าเฉพาะตอน servo หยุดนิ่ง รอ 1–2 วินาทีหลังหมุนเสร็จ gateway เป็นคนตัดสินว่าค่าจาก node ใช้ได้ไหม
- ไฟ servo: แยกจากบอร์ด ต่อ GND ร่วมกัน ใส่ตัวเก็บประจุ 470–1000 µF ใกล้ servo (ขาสั้น = ลบ) ห้ามจ่ายจาก USB ของแล็ปท็อป; MB102 จ่ายได้จำกัด (~0.7 A) ตั้ง jumper ที่ 5 V
- โค้ด: ไลบรารี `madhephaestus/ESP32Servo` หมุนช้า ๆ ทีละองศา `detach()` หลังหมุนเสร็จ timeout และ e-stop ผ่าน ISR
- ทดสอบตามลำดับ: servo เปล่า (ดู brownout) -> ติดตะเกียบ/load cell/ผ้า -> อ่านค่าตอนหยุดเทียบก่อน–หลังหมุน -> เทียบค่าที่สองตำแหน่ง
- relay ใช้แทน servo หรือ e-stop ไม่ได้ (เปิด/ปิดอย่างเดียว ไม่นับเป็น actuator เอง)

---

## 5. เช็กลิสต์เงื่อนไขขั้นต่ำและ Embedded Depth

| ข้อ | เป้าหมาย | สถานะ |
|---|---|---|
| M1 | เซนเซอร์ ≥5 ชนิด (node ≥2, gateway ≥2): load cell, DHT22 / ฝน, BMP280, KY-018 | ◐ ใช้งานได้ 4 ชนิด (load cell + DHT22 ที่ node, ฝน + BMP280 ที่ gateway) เหลือ KY-018 |
| M2 | Actuator ≥1 (เช่น servo) | ☐ (รอตัดสินใจกลไก ข้อ 4.10) |
| M3 | Node -> Gateway | ✅ ESP-NOW |
| M4 | AI closed loop (ทำนายฝน -> actuator) | ☐ |
| M5 | Cloud + Dashboard | ✅ ขึ้น NETPIE dashboard และตั้ง Schema ให้เก็บข้อมูลอนุกรมเวลาแล้ว (ดูกราฟ `pressure_hpa` ได้) |
| M6 | Notification: Discord webhook (LINE Notify ปิดบริการแล้ว) | ☐ |
| M7 | Safety: DC เท่านั้น, timeout, e-stop, แยกน้ำจากอิเล็กทรอนิกส์, แบตมี protection | ☐ |
| M8 | Git ของทุกคน | ◐ |
| Scalability | `node_id` ในข้อความ (1 คะแนน) / node จำลอง (2) / node จริง 2 ตัว (3) | ✅ ระดับ 1 |

Embedded Depth เลือก 5 ข้อ (แต่ละข้อ 2 คะแนน ต้องเดโมและอธิบายได้ ข้อที่ทำได้ไม่สมบูรณ์ได้ 1 คะแนน)

| ข้อ | ทำอย่างไร | สถานะ |
|---|---|---|
| E1 RTOS | gateway แยก 4 tasks (`rx_task`, `ai_task`, `act_task`, `notify_task`) ผ่าน queue/semaphore พร้อมเหตุผลของ priority | ☐ (มี queue แล้ว) |
| E2 Interrupt | ISR ฝน (DO) และ e-stop -> semaphore | ☐ |
| E5 Security | MQTT over TLS (พอร์ต 1884) + secrets แยกไฟล์ใน .gitignore | ◐ (secrets แยกไฟล์แล้ว) |
| E7 On-device AI | โมเดลรันบน gateway | ☐ |
| E4 Reliable comm | ACK/retry ระหว่าง node-gateway + buffer เมื่อเน็ตหลุด | ☐ (มี seq/lost แล้ว) |

---

## 6. Metrics, Test plan และรายงาน

**Metrics (ต้องวัดอย่างน้อย 3 อย่างด้วยข้อมูลจริง และวัดซ้ำรายงาน mean/min/max)**
- Packet delivery rate node -> gateway (คำนวณจาก `lost` กับ `seq`)
- Latency sensor -> dashboard และ ฝนตรวจพบ -> servo เริ่มหมุน
- ความแม่นยำ DHT22/load cell เทียบเครื่องอ้างอิง
- AI precision/recall เทียบ baseline if-else
- Uptime จากการรันต่อเนื่อง

**Test plan:** ปกติ (ฝนจำลองด้วยสเปรย์ -> ราวเข้าที่ร่ม), edge (แผ่นฝนเปียกค้าง, ผ้าหนักเบาต่างกัน), failure (Wi-Fi หลุด, ถอดเซนเซอร์, ไฟดับแล้วกลับมาต้อง recover เอง, servo ติดขัด)

**รายงาน/ส่งงาน:** ระบุบทบาทสมาชิกทุกคน, ประกาศ AI tools ที่ใช้, อ้างอิงโค้ด/ไลบรารี, เทียบกับงานที่มีอยู่แล้ว, ห้าม commit รหัส Wi-Fi/API key/token

---

## 7. ภาคผนวก: NETPIE API ที่ใช้

| งาน | Endpoint |
|---|---|
| อ่าน Shadow | GET `https://api.netpie.io/v2/device/shadow/data` header `Authorization: Device ClientID:Token` |
| เขียนทับ Shadow | POST endpoint เดียวกัน body `{"data": {...}}` |
| ดึงข้อมูลอนุกรมเวลา | POST `https://ds.netpie.io/feed/api/v1/datapoints/query` (รูปแบบ KairosDB, `metrics[0].name` = Client ID, `tags.attr` = ชื่อฟิลด์) |
| MQTT | `broker.netpie.io` พอร์ต 1883 (ธรรมดา) / 1884 (TLS) username = Token, password = Secret, client id = Client ID |

ชื่อเมนูบนหน้าเว็บ NETPIE อาจต่างจากที่เขียน ให้ยึดหน้าจอจริงเป็นหลัก
