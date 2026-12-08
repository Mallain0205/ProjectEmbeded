# DryWise: ราวตากผ้าหมุนหนีฝน (Prototype)

โน๊ตโปรเจกต์ Embedded System (CEDT) Final Project 2026
อัปเดตล่าสุด: 8 ธ.ค. 2026 (อังคาร) วันนำเสนอและวันส่งงาน — **แก้ servo ได้แล้ว** (สาเหตุคือช่อง Vin บน breadboard ไม่จ่ายไฟ ไม่ใช่โค้ด) ติดตะเกียบ + load cell เข้ากับ servo แล้ว ปิดลูปฝน/AI → servo และ e-stop ทดสอบผ่านแล้ว (ข้อ 2.16.1) Field test 24 ชม. เสร็จแล้วและดึงข้อมูลมาแล้ว, จองคิวนำเสนอแล้ว, ตรวจ Git/secrets (M8) แล้ว, แก้เว็บแล้ว, ส่ง peer evaluation แล้ว, ร่างรายงานและทำสไลด์แล้ว **ทดสอบ failure (Wi-Fi หลุด/ถอดเซนเซอร์/ไฟดับ), Discord ครบทุกประเภท, `fake off`, ฝนแห้ง→ออกตาก, ตรวจผ้า และทางตัดไฟ (ถอดสายจัมพ์ V+) ผ่านแล้ว** (ดูรายการงานที่เหลือที่ข้อ 4.3.1 และ Embedded Depth ที่ข้อ 4.12)

---

## 0. กำหนดการและบทลงโทษ

| วันที่ | งาน | สถานะ |
|---|---|---|
| 24 ต.ค. | Group + topic registration | ✅ |
| 30 ต.ค. | Proposal (1–2 หน้า) | ✅ ส่งแล้ว |
| 20 พ.ย. | Checkpoint video (≤2 นาที) | ✅ ส่งแล้ว |
| **อังคาร 8 ธ.ค. 23:59** | ส่งสไลด์ (✅ ทำแล้ว), รายงาน PDF ≤10 หน้า (✅ ร่างแล้ว), วิดีโอ 3–5 นาที (☐ ลิงก์), โค้ด + ลิงก์ Git (✅ ตรวจ M8 แล้ว), peer evaluation (✅) | ◐ (grace period ถึง 06:00 วันที่ 9 ธ.ค. หลังจากนั้น −5 คะแนน/วัน) |
| อังคาร 8 ธ.ค. | นำเสนอ 10 นาที (รวมเดโมสด) + Q&A | ✅ จองคิวใน booking sheet แล้ว (เอา hotspot ไปเอง) |

- milestone ที่ขาดหรือส่งช้าเกิน 24 ชม. หัก −2 คะแนนต่อครั้ง
- เงื่อนไขขั้นต่ำ M1–M8 ข้อไหนขาด หัก −2 คะแนนต่อข้อ

---

## 1. สรุปสถานะปัจจุบัน

สัญลักษณ์: ✅ ทำแล้ว / ◐ ทำบางส่วนหรือยังต้องยืนยัน / ☐ ยังไม่ทำ

| ส่วนงาน | สถานะ | หมายเหตุ |
|---|---|---|
| หัวข้อ DryWise, Proposal, Checkpoint video | ✅ | ส่งครบแล้ว |
| PlatformIO โปรเจกต์เดียว 2 env (node / gateway) | ✅ | บอร์ด ESP32 DevKit ปกติ 2 ตัว (`esp32dev`) เพิ่ม env `gateway_ota` / `node_ota` สำหรับอัปโหลดผ่าน Wi-Fi (ข้อ 2.18 ยังไม่ได้ทดสอบ) |
| Node: DHT22 -> ESP-NOW (มี node_id, seq) | ✅ | |
| Node: Load cell 1 kg + HX711 ตรวจ "มีผ้า/ไม่มีผ้า" | ◐ | ทำงานบนโต๊ะแล้ว (ผ้าทำให้ค่าดิบลดราว 37,000 count, นอยส์ sd ~19–38 count) **8 ธ.ค.: ติดเข้ากับ servo + ตะเกียบแล้ว และตั้ง `t` / `p` ใหม่บนโครงจริงแล้ว** (ยังไม่ได้บันทึกตัวเลขหลังติดตั้ง และยังไม่ได้ทดสอบแขวน/เอาผ้าออก 20 ครั้ง ข้อ 2.11, 4.3.1) |
| Gateway: เซนเซอร์ฝน + MQTT ไป NETPIE | ✅ | ทดสอบแล้วว่าแห้ง/เปียกตรวจเจอ (ยังไม่ได้เก็บตัวเลขเป็น metric ข้อ 2.13) |
| Gateway: BMP280 + ประวัติความกด 3 ชม. เก็บลง NVS + NTP | ✅ | ประวัติข้ามการรีบูตได้ และจัดการช่องว่าง 8.1 วันที่บอร์ดดับได้ถูกต้องบนบอร์ดจริง (ข้อ 2.12, 2.14) |
| NETPIE Dashboard + Device Schema + กราฟย้อนหลัง | ✅ | ต้องเพิ่ม `p_rain` ใน Schema (ข้อ 2.5) |
| **โมเดล AI ทำนายฝน (เทรนจากข้อมูล Open-Meteo จริง)** | ✅ | รันแล้ว 2 รอบ แบ่งแบบบล็อก ROC-AUC 0.799 ใช้เป็นต้นแบบ ความกดช่วยน้อย (ข้อ 4.6) |
| **AI บน gateway (`rain_ai.h` + `main.cpp`)** | ✅ | รันบนบอร์ดและเก็บข้อมูลจริงครบ 24 ชม. แล้ว; `fake rh=90 hour=16:30` ได้ p = 89% (ข้อ 2.14) |
| Replay ข้อมูลฝนสำหรับเดโม (ป้อนฟีเจอร์ชั่วโมงก่อนฝนตกจริง) | ✅ | ใช้คำสั่ง `fake rh=90 hour=16:30` สั่งจากเว็บผ่าน `/api/cmd` ได้แล้ว (ข้อ 2.14) |
| เซนเซอร์แสง (ชนิดที่ 5 ของ M1) | ✅ | BH1750 ที่ **gateway** ต่อและทดสอบแล้ว (I2C ร่วม BMP280) อ่านได้ ~70 lux ในห้อง ส่งฟิลด์ `lux` และเว็บแสดง `lux` แล้ว (เลิกใช้ `light_raw` / KY-018) node ไม่ต้องแก้ ยังไม่ได้ตั้งเกณฑ์ "แสงพอ" ในลอจิก (ข้อ 2.15, 2.16) |
| **Servo + กลไกราว + e-stop (M2, M4, M7)** | ✅ | MG996R แบบ **360° หมุนต่อเนื่อง** คุมด้วยทิศทาง + เวลา (กางออก `write(1)` **820 ms** / หุบเข้าร่ม `write(179)` **810 ms** ได้ ~90° ตอนไม่มีโหลด) มีตัวแปรตำแหน่ง `rackPos` หุบเองเมื่อเซนเซอร์ฝนเปียก และสั่งด้วยคำ (`sun` `shade` `auto` `estop` ...) **8 ธ.ค.: หมุนได้แล้ว** อาการเดิมที่เคยสงสัยโค้ดหรือไฟไม่พอ สาเหตุจริงคือ **ช่อง Vin ที่ขอบ breadboard ไม่จ่ายไฟ** โค้ดไม่ผิด ติดตะเกียบ + load cell แล้ว ทดสอบสลับ `sun`/`shade` ซ้ำ, ฝน (ทิชชู่เปียก) → หุบ, `fake` (AI) → หุบ + Discord, e-stop กลางทาง → `estop` และ `sync` หลัง release ผ่านหมด (ข้อ 2.16.1) **ยังเหลือ:** ตัดไฟ servo ด้วยมือ/ปุ่ม e-stop จริง, ทดสอบ failure, ยังเป็น open-loop (ไม่มี feedback ตำแหน่ง ตรวจติดขัดไม่ได้) |
| **Discord แจ้งเตือน (M6)** | ✅ | **ใช้งานได้ครบ (ทดสอบ 7–8 ธ.ค.)** ข้อความที่ยืนยันแล้ว: เริ่มทำงาน (บอกสาเหตุรีบูต), AI ทำนายฝน (ติดป้ายค่าจำลอง), ราวเข้าที่ร่ม, ราวออกไปตาก (สั่งมือ/โหมดอัตโนมัติ), E-STOP + ปล่อย e-stop, `discord test` ผู้ใช้แจ้งว่าครบทุกฟังก์ชัน (ข้อ 2.10) เหลือแค่เก็บภาพหน้าจอเป็นหลักฐานและค่า stack/heap ถ้ามีเวลา |
| **คอนโซลสั่งงานระยะไกล (แทน Serial Monitor)** | ✅ | สั่งได้ทั้ง gateway และ node จากหน้าเว็บ ผลลัพธ์ขึ้นเป็นล็อก ใช้ตอนบอร์ดต่อ power bank ไม่ต่อคอม ผู้ใช้ทดสอบแล้วใช้งานได้ (ข้อ 2.17) ยังไม่ได้บันทึกผลทดสอบรายคำสั่ง |
| **OTA: อัปโหลดโค้ดผ่าน Wi-Fi (gateway + node)** | ◐ | **เขียนโค้ดแล้วทั้งสองบอร์ด (7 ธ.ค.)** ใช้ `ArduinoOTA` (host `drywise-gw.local` / `drywise-node.local`) และให้ node ต่อ hotspot ตัวเดียวกับ gateway (ESP-NOW ตามช่องของ hotspot เอง) **อัปโหลดลงบอร์ดแล้วทั้งสองตัว ผู้ใช้แจ้งว่าใช้ได้ (7 ธ.ค. gateway ~16:54–16:57, node ~16:58–17:00)** ยังเหลือยืนยัน `info` (`ch=` ตรงกัน) และทดสอบอัปโหลดผ่าน Wi-Fi จริง (ตารางทดสอบข้อ 2.18) รอบแรกต้องอัปโหลดผ่าน USB ก่อน ผู้ใช้ตัดสินใจอัปโหลดระหว่าง field test โดยยอมรับช่องว่างของข้อมูล (ข้อ 2.18, 4.3) |
| FreeRTOS tasks / ISR / TLS (E1/E2/E5) | ☐ | ตอนนี้ใช้ queue + Arduino loop |
| เว็บ Next.js + TypeScript | ✅ | แก้ `types.ts`, แสดง `p_rain` เฉพาะตอน `ai_ready`, และเปลี่ยนคอมเมนต์เกณฑ์เป็น 15%/31% เรียบร้อยแล้ว (ข้อ 2.14) |
| Deploy Vercel | ☐ | ทางเลือก ตัดทิ้งไม่ทำรอบนี้ |
| Git: commit ของทุกคน + ไม่มี secrets | ✅ | ตรวจ Git/secrets (M8) และให้ทุกคนมี commit เรียบร้อยแล้ว (เหลือ push โค้ดล่าสุดหลังแก้ servo) |
| Field test ต่อเนื่อง ≥24 ชม. | ✅ | **ทำเสร็จแล้วและดึงข้อมูลมาแล้ว (8 ธ.ค.)** ด้วย `tools/fetch_fieldtest.py` (มีเหตุการณ์ gateway รีบูต ~09:23, ช่วง `fake` ~09:31–09:48, และอัปโหลด OTA ~16:54/16:58 บันทึกไว้ในข้อ 4.3) |
| Metrics ≥3 อย่างด้วยข้อมูลจริง | ✅ | มีผลโมเดล AI + PDR + Uptime/Availability จาก field test ครบ 3 อย่างแล้ว (เก็บ latency / ความแม่นยำเซนเซอร์เพิ่มได้ถ้ามีเวลา ข้อ 6) |
| รายงาน ≤10 หน้า, สไลด์, วิดีโอ 3–5 นาที, peer evaluation, จองคิวนำเสนอ | ◐ | ✅ จองคิวนำเสนอแล้ว, ✅ peer evaluation แล้ว, ✅ ร่างรายงานแล้ว, ✅ ทำสไลด์แล้ว — **เหลือเติมผลล่าสุดลงรายงาน/สไลด์ และถ่ายวิดีโอ 3–5 นาที** |

เซนเซอร์ที่ใช้งานได้แล้วมี **5 ชนิด** (DHT22 + load cell ที่ node, ฝน + BMP280 + BH1750 ที่ gateway) ครบตามเกณฑ์ M1

**เส้นทางวิกฤตที่เหลือ (ขาดแล้วโดนหักหรือเสียคะแนนก้อนใหญ่)**
1. **Actuator + ปิดลูป AI -> actuator (M2, M4)** พร้อม e-stop/timeout (M7) ✅ ทำงานแล้ว (8 ธ.ค.) servo หมุนบน gateway, ติดตะเกียบ + load cell แล้ว, ฝน/AI/e-stop ทดสอบผ่าน (ข้อ 2.16.1) เหลือแค่ทางตัดไฟมือ/ทดสอบ failure และบอกข้อจำกัดในรายงาน
2. **Discord (M6)** ✅ ใช้งานได้ครบทุกประเภทแล้ว (8 ธ.ค.)
3. **เซนเซอร์แสง (M1)** ✅ ทำแล้ว (BH1750 ทดสอบแล้ว เซนเซอร์ครบ 5 ชนิด)
4. **Git (M8):** ✅ ตรวจแล้ว (commit ของทุกคน และไม่มี secrets)
5. **Field test ≥24 ชม.** ✅ ทำเสร็จและดึงข้อมูลมาแล้ว และ **metrics ≥3 อย่าง** ✅ ครบแล้ว
6. **ชุดส่งงานวันที่ 8 ธ.ค.:** เหลือถ่ายวิดีโอ 3–5 นาที, เติมผลจริงลงรายงาน (PDF ≤10 หน้า) และสไลด์, push โค้ดล่าสุด + ลิงก์ Git แล้วส่งก่อน 23:59 (รายการเต็มข้อ 4.3.1)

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
| ปุ่ม e-stop | GPIO26 (INPUT_PULLUP, ISR) **ยังไม่มีปุ่ม ตอนนี้ใช้ปุ่มบนเว็บแทน** โค้ดมี `ESTOP_BTN_PIN` (-1 = ปิด) ตั้งเป็น 26 เมื่อมีปุ่ม |
| Servo MG996R (แบบ 360°) | signal (ส้ม/เหลือง) -> **GPIO13 (D13)**, V+ (แดง) -> **ไฟ 5 V แยก** (power bank หรืออแดปเตอร์ 5 V ≥ 2 A) **ไม่ผ่านบอร์ด**, GND (น้ำตาล) -> GND ของแหล่งไฟ และ **ต้องต่อ GND ร่วมกับบอร์ด**, ตัวเก็บประจุ 1000 µF 16 V คร่อม V+/GND ใกล้ servo (ขายาว = +) (ดูข้อ 2.16) |
| BH1750 (GY-302) | VCC -> 3V3, GND -> GND, SDA -> GPIO21, SCL -> GPIO22 (ร่วมกับ BMP280), ADDR ลอย (0x23) (ดูข้อ 2.15) |

ข้อควรระวัง
- GPIO25/26 บน node (HX711) กับบน gateway (DO ฝน / e-stop) เป็นคนละบอร์ด ไม่ชนกัน
- ใช้ขา ADC1 เท่านั้นสำหรับ analog (ADC2 ใช้ไม่ได้เมื่อเปิด Wi-Fi)
- ไฟ servo: **แยกจากบอร์ด** (ตัดสินใจใหม่ แทนแผนเดิมที่ใช้ขา Vin) ใช้ power bank หรืออแดปเตอร์ 5 V ≥ 2 A จ่ายตรงให้ servo ต่อ GND ร่วมกับบอร์ด ห้ามต่อ + ของแหล่งไฟเข้า Vin/3V3 ของบอร์ด บอร์ดใช้ไฟจาก USB ตามปกติ (ดูข้อ 2.16, 4.11)
- แผ่นฝนกัดกร่อนถ้าเปียกค้าง ตอนทดสอบใช้น้ำไม่กี่หยดแล้วเช็ดแห้งทุกครั้ง
- `WIFI_CH` ใน node ต้องตรงกับ channel ที่ gateway พิมพ์ตอนต่อ Wi-Fi (ตอนนี้ hotspot ใช้ channel 1) ถ้าเปลี่ยน hotspot หรือเปิดปิดใหม่ ให้เช็กอีกครั้ง (node รุ่น OTA ในข้อ 2.18 ตามช่องของ hotspot เอง `WIFI_CH` เป็นแค่ช่องสำรอง)

### 2.3 โครงสร้างโปรเจกต์ PlatformIO

```
ProjectEmbeded/
├─ platformio.ini
├─ .gitignore
├─ include/
│  ├─ messages.h           <- มี CmdMsg/ReplyMsg/CMD_KEY เพิ่ม (ข้อ 2.17)
│  ├─ remote_console.h     <- ดักข้อความ Serial ส่งกลับเว็บ ต้อง include เป็นไฟล์สุดท้าย (ข้อ 2.17)
│  ├─ discord_notify.h     <- แจ้งเตือน Discord ผ่านคิว + notify_task ต้อง include ก่อน remote_console.h (ข้อ 2.10)
(โฟลเดอร์ tools/ แยกจาก src)  tools/fetch_fieldtest.py  <- ดึงและสรุปข้อมูล field test จาก NETPIE Feed (ข้อ 2.5.1)
│  ├─ secrets.h            <- ห้าม commit
│  └─ secrets.example.h
├─ src/
│  ├─ node/main.cpp
│  ├─ gateway/main.cpp
│  └─ servotest/main.cpp   <- (เดิม) ทดสอบ servo แบบมุม ใช้กับ MG996R 360° ไม่ได้ ใช้คำสั่ง `jog` ใน gateway แทน (ข้อ 2.16)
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
    claws/BH1750
upload_port = COM6
monitor_port = COM6
monitor_filters = send_on_enter
monitor_echo = yes
monitor_eol = LF

[env:servotest]
build_src_filter = -<*> +<servotest/>
upload_port = COM3
monitor_port = COM3
monitor_filters = send_on_enter
monitor_echo = yes
monitor_eol = LF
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

> หมายเหตุ 7 ธ.ค.: โค้ดในข้อนี้เป็นชุดก่อนเพิ่มคอนโซลระยะไกล ชุดปัจจุบันของ `messages.h`, `src/node/main.cpp`, `src/gateway/main.cpp`, `include/remote_console.h`, `include/discord_notify.h` และไฟล์เว็บ (`route.ts`, `CommandConsole.tsx`, `page.tsx`) อยู่ในซิปที่สร้างจากข้อ 2.17 ให้ยึดไฟล์ในโปรเจกต์จริงเป็นหลัก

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

**include/rain_ai.h** (ตัวห่อโมเดล: ประกอบฟีเจอร์ + hysteresis ไม่พึ่ง Arduino ทดสอบบนคอมได้)
```cpp
#pragma once
// ตัวห่อโมเดลทำนายฝน (ไม่พึ่ง Arduino จึงทดสอบบนคอมได้)
//  1) predict()  ประกอบฟีเจอร์ตามลำดับเดียวกับตอนเทรน แล้วเรียก rain_predict() จาก rain_model.h
//  2) step()     แปลงความน่าจะเป็นเป็นคำแนะนำ "ควรเข้าที่ร่มหรือไม่" แบบ hysteresis
// ต้องใช้คู่กับ rain_model.h ที่สร้างจาก ml/train_rain_model.py (ไม่ใช้ --use-rain-now)
#include <stdint.h>
#include <math.h>
#include "rain_model.h"

#ifndef RAIN_AI_PI
#define RAIN_AI_PI 3.14159265358979f
#endif

// ลำดับฟีเจอร์ที่เทรน: dp1h, dp3h, t_c, rh, hour_sin, hour_cos
static_assert(RAIN_N_FEATURES == 6, "rain_model.h ต้องมี 6 ฟีเจอร์ (dp1h, dp3h, t_c, rh, hour_sin, hour_cos)");

class RainAi {
 public:
  // on/off = เกณฑ์ความน่าจะเป็น, offHoldMs = ต้องต่ำกว่า off ต่อเนื่องนานเท่านี้ถึงจะออกไปตาก
  void begin(float on, float off, uint32_t offHoldMs) {
    on_ = on;
    off_ = off;
    offHoldMs_ = offHoldMs;
    advice_ = false;
    timing_ = false;
    since_ = 0;
  }

  // hourLocal = ชั่วโมงเวลาท้องถิ่น 0-24 (ทศนิยมได้ เช่น 14.5 = 14:30)
  // คืน false ถ้าฟีเจอร์ตัวใดเป็น NaN
  bool predict(float dp1h, float dp3h, float t_c, float rh, float hourLocal, float *pOut) const {
    if (pOut == nullptr) return false;
    if (isnan(dp1h) || isnan(dp3h) || isnan(t_c) || isnan(rh) || isnan(hourLocal)) return false;
    const float a = 2.0f * RAIN_AI_PI * hourLocal / 24.0f;
    const float x[RAIN_N_FEATURES] = {dp1h, dp3h, t_c, rh, sinf(a), cosf(a)};
    const float p = rain_predict(x);
    if (isnan(p)) return false;
    *pOut = p;
    return true;
  }

  // เรียกทุกครั้งที่ทำนาย (หรือไม่มีผลทำนาย) คืนค่าคำแนะนำปัจจุบัน (true = ควรอยู่ที่ร่ม)
  //  - ฝนตกจริง (rainWet)      -> อยู่ที่ร่มทันที
  //  - p >= on                 -> เข้าที่ร่มทันที
  //  - p < off หรือไม่มีผลทำนาย -> เริ่มนับเวลา ต้องต่อเนื่องครบ offHoldMs ถึงจะออกไปตาก
  //  - off <= p < on           -> คงสถานะเดิม (รีเซ็ตตัวจับเวลา)
  bool step(uint32_t nowMs, bool pValid, float p, bool rainWet) {
    const bool valid = pValid && !isnan(p);
    if (rainWet || (valid && p >= on_)) {
      advice_ = true;
      timing_ = false;
      return advice_;
    }
    const bool low = !valid || p < off_;
    if (low) {
      if (advice_) {
        if (!timing_) {
          timing_ = true;
          since_ = nowMs;
        } else if ((uint32_t)(nowMs - since_) >= offHoldMs_) {
          advice_ = false;
          timing_ = false;
        }
      }
    } else {
      timing_ = false;
    }
    return advice_;
  }

  bool advice() const { return advice_; }
  float on() const { return on_; }
  float off() const { return off_; }

 private:
  float on_ = 0.5f, off_ = 0.25f;
  uint32_t offHoldMs_ = 600000UL;
  bool advice_ = false;
  bool timing_ = false;
  uint32_t since_ = 0;
};
```

**src/gateway/main.cpp** (เซนเซอร์ฝน + BMP280 + ประวัติความกดเก็บลง NVS + NTP + AI ทำนายฝน + MQTT + BH1750 + servo MG996R 360° (`act_task`, ตัวแปร `rackPos`) + รับคำสั่งจากเว็บ/Serial)
ถ้าไม่มี `include/rain_model.h` โค้ดนี้คอมไพล์ได้ แต่ปิดส่วน AI (`HAVE_RAIN_MODEL 0`)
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
#include <BH1750.h>
#include <math.h>
#include "messages.h"
#include "secrets.h"
#include "servo_pwm.h"      // PwmServo (LEDC ตรง ไม่ใช้ ESP32Servo)

// ---------- โมเดลทำนายฝน (ถ้าไม่มี include/rain_model.h จะคอมไพล์ได้ แต่ปิดส่วน AI) ----------
#if defined(__has_include)
#  if __has_include("rain_model.h")
#    include "rain_ai.h"
#    define HAVE_RAIN_MODEL 1
#  endif
#endif
#ifndef HAVE_RAIN_MODEL
#  define HAVE_RAIN_MODEL 0
#endif

// ---------- เซนเซอร์ฝน ----------
#define RAIN_AO_PIN 35      // AO ของโมดูลฝน (ADC1)
#define RAIN_DO_PIN 25      // DO (เตรียมไว้ทำ ISR)
#define RAIN_DEBUG  0       // 1 = พิมพ์ค่าดิบทุก 1 วินาที ใช้ตอน calibrate
// ค่า raw ยิ่งต่ำยิ่งเปียก (ปรับตามผล calibrate)
#define RAIN_ON_BELOW   2500   // ต่ำกว่านี้ = ฝน
#define RAIN_OFF_ABOVE  3000   // สูงกว่านี้ = แห้ง (ช่องว่างกันค่ากระพริบ)

// ---------- BMP280 (I2C) ----------
#define I2C_SDA   21
#define I2C_SCL   22
#define BMP_DEBUG 0         // 1 = พิมพ์ค่าความกดทุก 10 วินาที
#define CLEAR_HIST_ON_BOOT 0   // ตั้งเป็น 1 แล้วอัปโหลดครั้งเดียวเพื่อล้างประวัติใน NVS (แล้วเปลี่ยนกลับเป็น 0)

// ---------- BH1750 (I2C ร่วมกับ BMP280: SDA 21 / SCL 22) ----------
#define LUX_ADDR  0x23      // ADDR ลอย/ต่อ GND = 0x23, ต่อ 3V3 = 0x5C
#define LUX_DEBUG 1         // 1 = พิมพ์ค่า lux ทุก 2 วินาที ใช้ตอนเทสเซนเซอร์แสง

// ---------- ราวหมุน: servo MG996R แบบ 360° (หมุนต่อเนื่อง) ----------
#define SERVO_PIN          13       // D13
#define SERVO_US_MIN       1000     // พัลส์ของ write(0)   (ตรงกับที่ทดสอบ attach(pin, 1000, 2000))
#define SERVO_US_MAX       2000     // พัลส์ของ write(180)
#define SERVO_CMD_STOP     90       // หยุด (ถ้า servo ค่อย ๆ ไหลตอนสั่งหยุด ให้ปรับค่านี้)
#define SERVO_CMD_OPEN     1        // กางออกไปตากแดด (sun)
#define SERVO_CMD_CLOSE    179      // หุบเข้าที่ร่ม (shade)
#define SERVO_OPEN_MS      820      // เวลาหมุนกางออก ~90° (วัดจริง 8 ธ.ค. ตอนไม่มีโหลด ปรับใหม่เมื่อมีโหลด)
#define SERVO_CLOSE_MS     810      // เวลาหมุนหุบเข้าร่ม ~90° (วัดจริงตอนไม่มีโหลด)
#define SERVO_SETTLE_MS    300      // รอหลังสั่งหยุด ก่อนหยุดส่งสัญญาณ
#define SERVO_JOG_MAX_MS   2000     // คำสั่ง jog หมุนได้นานสุดเท่านี้
#define MANUAL_HOLD_MS     (10UL * 60UL * 1000UL)   // สั่งมือแล้วลืม: ครบเวลานี้กลับไปโหมดอัตโนมัติ
#define RACK_USE_AI        1        // 1 = โหมดอัตโนมัติใช้คำแนะนำ AI ด้วย / 0 = ใช้เซนเซอร์ฝนอย่างเดียว
#define ESTOP_BTN_PIN      -1       // ยังไม่มีปุ่ม = -1 / เมื่อมีปุ่มตั้งเป็น 26 (ต่อปุ่มระหว่างขากับ GND)

// ---------- AI ทำนายฝน ----------
#define AI_DEBUG        1                          // 1 = พิมพ์ผลทำนายทุกครั้ง
#define AI_PERIOD_MS    60000UL                    // ทำนายทุก 1 นาที
#define AI_OFF_HOLD_MS  (10UL * 60UL * 1000UL)     // ต้องต่ำกว่า OFF ต่อเนื่องนานเท่านี้ถึงจะออกไปตาก
#define NODE_FRESH_MS   30000UL                    // ค่า t/rh จาก node ต้องใหม่กว่านี้
#define FAKE_MS         (15UL * 60UL * 1000UL)     // ค่าจำลองสำหรับทดสอบ/เดโมมีอายุเท่านี้
#define TZ_OFFSET_S     (7 * 3600)                 // เวลาไทย UTC+7 (ไม่มี DST) ใช้คำนวณชั่วโมงของวัน
// ชดเชยค่า DHT22 ก่อนป้อนโมเดล (ค่าที่ใช้ = ค่าที่อ่านได้ + offset) ตั้งหลังเทียบกับ Open-Meteo
#define DHT_T_OFFSET    0.0f                       // เช่น DHT22 อ่านสูงไป 1.0 °C ให้ตั้ง -1.0
#define DHT_RH_OFFSET   0.0f

Adafruit_BMP280 bmp;        // ใช้ Wire
bool  bmpOk = false;
float pressureHpa = NAN;
float bmpTempC = NAN;

BH1750 lightMeter;
bool  luxOk = false;
float luxVal = NAN;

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

// ---------- สถานะ AI ----------
#if HAVE_RAIN_MODEL
RainAi rainAi;
#endif
bool     aiReady = false;       // true = ทำนายได้ในรอบล่าสุด
float    aiP = NAN;             // ความน่าจะเป็นที่ฝนจะตกในชั่วโมงถัดไป
bool     aiAdvice = false;      // คำแนะนำจาก AI (hysteresis)
uint32_t aiUs = 0;              // เวลาที่ rain_predict() ใช้ (ไมโครวินาที)
float    lastD1 = NAN, lastD3 = NAN, lastT = NAN, lastRh = NAN, lastHour = NAN;   // ฟีเจอร์ล่าสุด (ไว้พิมพ์)

// ค่าล่าสุดจาก node (ใช้เป็นฟีเจอร์ t_c, rh)
float    nodeT = NAN, nodeRh = NAN;
uint32_t nodeMs = 0;

// ค่าจำลองสำหรับทดสอบ/เดโม (สั่งผ่าน Serial: fake <dp1h> <dp3h> [rh])
bool     fakeOn = false;
float    fakeDp1 = NAN, fakeDp3 = NAN, fakeRh = NAN;
uint32_t fakeUntil = 0;

// ---------- ราวหมุน (servo MG996R แบบ 360° หมุนต่อเนื่อง) ----------
// servo แบบนี้ write() คือทิศทาง/ความเร็ว ไม่ใช่มุม และไม่มี feedback ตำแหน่งราวจึงจำด้วยตัวแปร rackPos
//   กางออก (sun)       = write(SERVO_CMD_OPEN)  นาน SERVO_OPEN_MS แล้วหยุด
//   หุบเข้าร่ม (shade) = write(SERVO_CMD_CLOSE) นาน SERVO_CLOSE_MS แล้วหยุด
// ลำดับความสำคัญ: e-stop > สั่งมือ (หมดอายุ 10 นาที) > อัตโนมัติ (ฝนเปียกหรือ AI แนะนำ -> shade มิฉะนั้น sun)
// ถ้าอยู่ตำแหน่งที่ต้องการแล้วจะไม่หมุนซ้ำ servo ถูกขับใน act_task แยก จึงไม่ค้างตอน loop() รอ Wi-Fi/MQTT
enum RackPos : uint8_t { POS_SUN = 0, POS_SHADE = 1, POS_UNKNOWN = 2 };

volatile uint8_t  rackPos         = POS_SUN;   // ตำแหน่งราวตอนนี้: กางออก/อยู่ร่ม (act_task เป็นคนเปลี่ยน)
volatile uint8_t  rackWant        = POS_SUN;   // ตำแหน่งที่ต้องการ (rackDecide/rackCommand ตั้ง)
volatile bool     rackMoving      = false;
volatile bool     rackEstop       = false;     // latch จนกว่าจะสั่ง release
volatile bool     rackForce       = false;     // true = สั่งมือ: หมุนแม้ตำแหน่งยังไม่แน่นอน
volatile bool     rackManual      = false;
volatile uint8_t  rackManualWant  = POS_SUN;
volatile uint32_t rackManualUntil = 0;
volatile uint8_t  rackJog         = 0;         // 1 = หมุนทิศกาง, 2 = ทิศหุบ (ไว้ปรับเวลา ไม่เปลี่ยนตัวแปรตำแหน่ง)
volatile uint32_t rackJogMs       = 0;

const char *posName(uint8_t p) {
  return p == POS_SUN ? "sun" : (p == POS_SHADE ? "shade" : "unknown");
}

// ค่าที่ส่งขึ้น cloud (rack_pos): sun / shade / moving / estop / unknown
const char *rackPosStr() {
  if (rackEstop)   return "estop";
  if (rackMoving)  return "moving";
  return posName(rackPos);
}

// จำตำแหน่งไว้ใน NVS เพื่อให้รีบูตแล้วยังรู้ว่าราวอยู่ที่ไหน
// ก่อนเริ่มหมุนจะเขียน unknown ไว้ก่อน ถ้าไฟดับ/รีเซ็ตกลางทาง รีบูตแล้วจะรู้ว่าตำแหน่งไม่แน่นอน
void rackSavePos(uint8_t v) {
  Preferences p;
  p.begin("rack", false);
  p.putUChar("pos", v);
  p.end();
}

// หมุนด้วยเวลา: 0 = หมุนครบ, 1 = ถูก e-stop ขัดจังหวะ, -1 = เริ่มส่งสัญญาณไม่ได้
static int rackDrive(PwmServo &sv, int cmd, uint32_t ms) {
  if (!sv.attach(SERVO_PIN, SERVO_US_MIN, SERVO_US_MAX)) return -1;
  sv.write(cmd);
  uint32_t t0 = millis();
  int result = 0;
  while (millis() - t0 < ms) {
    if (rackEstop) { result = 1; break; }
    vTaskDelay(pdMS_TO_TICKS(5));
  }
  sv.write(SERVO_CMD_STOP);
  vTaskDelay(pdMS_TO_TICKS(SERVO_SETTLE_MS));
  sv.detach();                           // หยุดส่งสัญญาณ ไม่ให้ servo กินกระแสค้างหรือค่อย ๆ ไหล
  return result;
}

void actTask(void *) {
  PwmServo sv;
  for (;;) {
    // 1) e-stop: ไม่หมุนอะไรทั้งนั้น
    if (rackEstop) {
      rackJog = 0;
      vTaskDelay(pdMS_TO_TICKS(20));
      continue;
    }

    // 2) jog: หมุนตามเวลาที่สั่งเพื่อปรับเทียบ ไม่เปลี่ยนตัวแปรตำแหน่ง
    uint8_t jog = rackJog;
    if (jog) {
      uint32_t ms = rackJogMs;
      rackJog = 0;
      Serial.printf("RACK: jog %s %lu ms\n", jog == 1 ? "sun" : "shade", (unsigned long)ms);
      rackMoving = true;
      rackDrive(sv, jog == 1 ? SERVO_CMD_OPEN : SERVO_CMD_CLOSE, ms);
      rackMoving = false;
      Serial.println("RACK: jog เสร็จ (ตัวแปรตำแหน่งไม่เปลี่ยน ถ้าตำแหน่งจริงต่างไป สั่ง sync sun|shade)");
      continue;
    }

    // 3) หมุนไปตำแหน่งที่ต้องการ (เฉพาะตอนตำแหน่งปัจจุบันรู้แน่ หรือถูกสั่งมือ)
    uint8_t want = rackWant, cur = rackPos;
    if (want != cur && (cur != POS_UNKNOWN || rackForce)) {
      bool toSun = (want == POS_SUN);
      uint32_t ms = toSun ? SERVO_OPEN_MS : SERVO_CLOSE_MS;
      Serial.printf("RACK: %s -> %s (หมุน %lu ms)\n", posName(cur), posName(want), (unsigned long)ms);
      rackSavePos(POS_UNKNOWN);
      rackMoving = true;
      int r = rackDrive(sv, toSun ? SERVO_CMD_OPEN : SERVO_CMD_CLOSE, ms);
      rackMoving = false;
      rackForce = false;
      if (r == 0) {
        rackPos = want;
        rackSavePos(want);
        Serial.printf("RACK: ถึงแล้ว pos=%s\n", posName(want));
      } else if (r == 1) {
        rackPos = POS_UNKNOWN;
        Serial.println("RACK: ถูก e-stop ขัดจังหวะ ตำแหน่งไม่แน่นอน (หลัง release ให้ sync sun|shade หรือสั่ง sun/shade เพื่อหมุนเต็มเวลา)");
      } else {
        rackSavePos(cur);
        Serial.println("RACK: เริ่มส่งสัญญาณ servo ไม่ได้ จะลองใหม่ใน 2 วินาที");
        vTaskDelay(pdMS_TO_TICKS(2000));
      }
      continue;
    }
    vTaskDelay(pdMS_TO_TICKS(20));
  }
}

// ตัดสินว่าราวควรอยู่ที่ไหน (เรียกใน loop() ทุก 500 ms หลังอ่านเซนเซอร์ฝน)
void rackDecide() {
  uint32_t now = millis();
  if (rackManual && (int32_t)(now - rackManualUntil) >= 0) {
    rackManual = false;
    Serial.println("RACK: โหมดมือหมดเวลา กลับไปโหมดอัตโนมัติ");
  }
  if (rackManual) {
    rackWant = rackManualWant;
    return;
  }
  bool wantShade = rainState;                 // เซนเซอร์ฝนเปียก: เข้าที่ร่มทันที ไม่ผ่านโมเดล AI
#if RACK_USE_AI
  wantShade = wantShade || aiAdvice;          // หรือ AI แนะนำ (ออกไปตากต้องรอ hysteresis 10 นาทีของ AI)
#endif
  uint8_t want = wantShade ? POS_SHADE : POS_SUN;
  static uint8_t lastWant = 255;
  if (want != lastWant) {
    lastWant = want;
    if (want != rackPos)
      Serial.printf("RACK: อัตโนมัติ ต้องการ %s (rain=%d ai=%d)\n", posName(want), (int)rainState, (int)aiAdvice);
  }
  rackWant = want;
}

void rackPrintStatus() {
  Serial.printf("RACK: pos=%s want=%s mode=%s moving=%d estop=%d | กาง %d/%lums หุบ %d/%lums\n",
                posName(rackPos), posName(rackWant),
                rackEstop ? "estop" : (rackManual ? "manual" : "auto"),
                (int)rackMoving, (int)rackEstop,
                SERVO_CMD_OPEN, (unsigned long)SERVO_OPEN_MS, SERVO_CMD_CLOSE, (unsigned long)SERVO_CLOSE_MS);
}

// คำสั่ง (Serial หรือ NETPIE @msg):
//   sun | open        กางออกไปตาก (โหมดมือ 10 นาที แล้วกลับอัตโนมัติ)
//   shade | close     หุบเข้าที่ร่ม (โหมดมือ 10 นาที)
//   auto              กลับโหมดอัตโนมัติทันที
//   estop | stop      หยุดทันที (latch)       release   ปล่อย e-stop
//   sync sun|shade    ตั้งตัวแปรตำแหน่งให้ตรงของจริง โดยไม่หมุน
//   jog sun|shade <ms> หมุนตามเวลา (50-SERVO_JOG_MAX_MS) ไว้ปรับเวลา ไม่เปลี่ยนตัวแปรตำแหน่ง
//   rack | status     ดูสถานะ
// คืน true ถ้าเป็นคำสั่งของราว
bool rackCommand(String c) {
  c.replace("\"", "");
  c.trim();
  c.toLowerCase();
  String a = c, b = "", d = "";
  int i = c.indexOf(' ');
  if (i >= 0) { a = c.substring(0, i); b = c.substring(i + 1); b.trim(); }
  int j = b.indexOf(' ');
  if (j >= 0) { d = b.substring(j + 1); d.trim(); b = b.substring(0, j); }

  if (a == "sun" || a == "open" || a == "shade" || a == "close") {
    uint8_t want = (a == "shade" || a == "close") ? POS_SHADE : POS_SUN;
    if (rackEstop) {
      Serial.println("CMD: ปฏิเสธ (e-stop อยู่) สั่ง release ก่อน");
      return true;
    }
    if (rackPos == want)
      Serial.printf("CMD: %s (อยู่ตำแหน่งนี้แล้ว ไม่หมุนซ้ำ ถ้าของจริงไม่ตรงให้ sync หรือ jog) โหมดมือ %lu นาที\n",
                    posName(want), (unsigned long)(MANUAL_HOLD_MS / 60000UL));
    else if (rackPos == POS_UNKNOWN)
      Serial.printf("CMD: %s (ตำแหน่งไม่แน่นอน จะหมุนเต็มเวลา) โหมดมือ %lu นาที\n",
                    posName(want), (unsigned long)(MANUAL_HOLD_MS / 60000UL));
    else
      Serial.printf("CMD: %s (โหมดมือ %lu นาที)\n", posName(want), (unsigned long)(MANUAL_HOLD_MS / 60000UL));
    rackManualWant = want;
    rackManualUntil = millis() + MANUAL_HOLD_MS;
    rackWant = want;
    rackForce = true;
    rackManual = true;
    return true;
  }
  if (a == "auto") {
    rackManual = false;
    Serial.println("CMD: auto");
    return true;
  }
  if (a == "estop" || a == "stop") {
    rackEstop = true;
    Serial.println("CMD: estop (สั่ง release เพื่อปล่อย)");
    return true;
  }
  if (a == "release") {
    rackEstop = false;
    Serial.println("CMD: release");
    return true;
  }
  if (a == "sync") {
    if (rackMoving) { Serial.println("CMD: sync ปฏิเสธ (กำลังหมุน)"); return true; }
    if (b != "sun" && b != "shade") { Serial.println("usage: sync sun | sync shade"); return true; }
    uint8_t p = (b == "shade") ? POS_SHADE : POS_SUN;
    rackPos = p;
    rackWant = p;
    rackManual = false;
    rackSavePos(p);
    Serial.printf("CMD: sync pos=%s (ไม่ได้หมุน)\n", posName(p));
    return true;
  }
  if (a == "jog") {
    long ms = d.toInt();
    if (rackEstop || rackMoving || rackJog) { Serial.println("CMD: jog ปฏิเสธ (e-stop/กำลังหมุน)"); return true; }
    if ((b != "sun" && b != "shade") || ms < 50) { Serial.println("usage: jog sun <ms> | jog shade <ms>  เช่น jog sun 300"); return true; }
    if (ms > (long)SERVO_JOG_MAX_MS) ms = SERVO_JOG_MAX_MS;
    rackJogMs = (uint32_t)ms;
    rackJog = (b == "sun") ? 1 : 2;
    return true;
  }
  if (a == "rack" || a == "status") {
    rackPrintStatus();
    return true;
  }
  return false;
}

void IRAM_ATTR onEstopIsr() { rackEstop = true; }

void rackBegin() {
  Preferences p;
  p.begin("rack", false);
  bool had = p.isKey("pos");
  uint8_t v = p.getUChar("pos", POS_SUN);
  p.end();
  if (v > POS_UNKNOWN) v = POS_SUN;
  rackPos = v;
  rackWant = (v == POS_UNKNOWN) ? (uint8_t)POS_SUN : v;
  if (!had)
    Serial.println("RACK: ครั้งแรก สมมติว่าราวอยู่ตำแหน่งกางออก (sun) ถ้าจริง ๆ อยู่ที่ร่ม สั่ง sync shade");
  else if (v == POS_UNKNOWN)
    Serial.println("RACK: ตำแหน่งไม่แน่นอน (รีบูต/e-stop กลางทางครั้งก่อน) โหมดอัตโนมัติจะไม่หมุนจนกว่าจะสั่ง sync sun|shade หรือ sun/shade");
  else
    Serial.printf("RACK: เริ่มที่ %s\n", posName(v));
#if ESTOP_BTN_PIN >= 0
  pinMode(ESTOP_BTN_PIN, INPUT_PULLUP);
  attachInterrupt(digitalPinToInterrupt(ESTOP_BTN_PIN), onEstopIsr, FALLING);
#endif
  xTaskCreate(actTask, "act_task", 6144, nullptr, 2, nullptr);
}

// ข้อความจาก NETPIE (@msg/#): ใช้เฉพาะ payload ไม่สนชื่อ topic
void onMqttMsg(char *topic, uint8_t *payload, unsigned int len) {
  String s;
  for (unsigned int i = 0; i < len && i < 32; i++) s += (char)payload[i];
  Serial.printf("MQTT msg [%s] %s\n", topic, s.c_str());
  if (!rackCommand(s)) Serial.printf("CMD: ไม่รู้จัก '%s' (ใช้ sun|shade|auto|estop|release)\n", s.c_str());
}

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
  configTime(TZ_OFFSET_S, 0, "pool.ntp.org", "time.google.com");   // time() ยังเป็น UTC, localtime_r ได้เวลาไทย
  started = true;
  Serial.println("NTP: เริ่มซิงก์เวลา");
}

// ชั่วโมงเวลาท้องถิ่น 0-24 (ทศนิยมได้) คืน NAN ถ้ายังไม่ซิงก์เวลา
float hourLocal() {
  if (!timeValid()) return NAN;
  time_t now = time(nullptr);
  struct tm t;
  localtime_r(&now, &t);
  return t.tm_hour + t.tm_min / 60.0f + t.tm_sec / 3600.0f;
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

// ---------- BH1750 ----------
bool initLux() {
  if (lightMeter.begin(BH1750::CONTINUOUS_HIGH_RES_MODE, LUX_ADDR, &Wire)) {
    Serial.printf("BH1750 OK addr=0x%02X\n", LUX_ADDR);
    return true;
  }
  Serial.println("BH1750 not found (เช็ก SDA=21 SCL=22 VCC=3V3 GND และ ADDR ลอย)");
  return false;
}

// เรียกทุก ~2 วินาที
void updateLux() {
  static int fails = 0;
  float l = lightMeter.readLightLevel();
  if (l < 0 || l > 120000) {           // อ่านพลาด (ไลบรารีคืนค่าติดลบ)
    if (++fails >= 5) {
      luxOk = false;
      luxVal = NAN;
      fails = 0;
      Serial.println("BH1750: อ่านพลาดต่อเนื่อง จะลองเริ่มใหม่ทุก 30 วินาที");
    }
    return;
  }
  fails = 0;
  luxVal = l;
}

// คำสั่ง Serial เพิ่มเติม: scan | lux | คำสั่งราว (sun shade auto estop release sync jog rack)
bool handleExtraSerial(const String &cmd) {
  if (rackCommand(cmd)) return true;
  if (cmd == "scan") {
    Serial.println("--- I2C scan (ควรเห็น 0x23 และ 0x76) ---");
    int found = 0;
    for (uint8_t a = 1; a < 127; a++) {
      Wire.beginTransmission(a);
      if (Wire.endTransmission() == 0) { Serial.printf("พบ 0x%02X\n", a); found++; }
    }
    Serial.printf("--- จบ พบ %d อุปกรณ์ ---\n", found);
    return true;
  }
  if (cmd == "lux") {
    Serial.printf("lux=%.1f ok=%d\n", luxVal, (int)luxOk);
    return true;
  }
  return false;
}

// ---------- AI ทำนายฝน ----------
// เรียกทุก AI_PERIOD_MS (และทันทีหลังสั่ง fake) ประกอบฟีเจอร์ -> rain_predict() -> hysteresis
void aiTick() {
#if HAVE_RAIN_MODEL
  uint32_t now = millis();
  if (fakeOn && (int32_t)(now - fakeUntil) >= 0) {
    fakeOn = false;
    Serial.println("AI: ค่าจำลอง (fake) หมดเวลา กลับไปใช้ค่าจริง");
  }

  float d1 = fakeOn ? fakeDp1 : histDelta(3600);
  float d3 = fakeOn ? fakeDp3 : histDelta(10800);
  bool fresh = (nodeMs != 0) && ((uint32_t)(now - nodeMs) <= NODE_FRESH_MS);
  float t  = fresh ? nodeT + DHT_T_OFFSET : NAN;
  float rh = fresh ? nodeRh + DHT_RH_OFFSET : NAN;
  if (fakeOn && !isnan(fakeRh)) rh = fakeRh;
  float h = hourLocal();

  float p = NAN;
  uint32_t t0 = micros();
  bool ok = rainAi.predict(d1, d3, t, rh, h, &p);
  aiUs = micros() - t0;

  aiReady = ok;
  aiP = ok ? p : NAN;
  aiAdvice = rainAi.step(now, ok, p, rainState);
  lastD1 = d1; lastD3 = d3; lastT = t; lastRh = rh; lastHour = h;

#if AI_DEBUG
  if (ok) {
    Serial.printf("AI%s p=%.3f (ON %.2f OFF %.2f) advice=%d | dp1h=%.2f dp3h=%.2f t=%.1f rh=%.1f hour=%.2f | %u us\n",
                  fakeOn ? " [FAKE]" : "", p, rainAi.on(), rainAi.off(), (int)aiAdvice,
                  d1, d3, t, rh, h, (unsigned)aiUs);
  } else {
    Serial.printf("AI ยังไม่พร้อม: dp1h=%s dp3h=%s node=%s time=%s | advice=%d\n",
                  isnan(d1) ? "ยังไม่มี" : "ok", isnan(d3) ? "ยังไม่มี" : "ok",
                  fresh ? "ok" : "ไม่มีข้อมูลใหม่", isnan(h) ? "ยังไม่ซิงก์" : "ok", (int)aiAdvice);
  }
#endif
#endif
}

#if HAVE_RAIN_MODEL
// แยกคำจากข้อความ (คั่นด้วยช่องว่าง)
static int splitWords(const String &s, String *out, int maxN) {
  int n = 0, i = 0, len = s.length();
  while (i < len && n < maxN) {
    while (i < len && s[i] == ' ') i++;
    if (i >= len) break;
    int j = i;
    while (j < len && s[j] != ' ') j++;
    out[n++] = s.substring(i, j);
    i = j;
  }
  return n;
}
#endif

// คำสั่งทาง Serial: ai | fake <dp1h> <dp3h> [rh] | fake off
void handleSerial() {
  if (!Serial.available()) return;
  String cmd = Serial.readStringUntil('\n');
  cmd.trim();
  if (cmd.length() == 0) return;
  if (handleExtraSerial(cmd)) return;
#if HAVE_RAIN_MODEL
  String w[5];
  int n = splitWords(cmd, w, 5);
  if (w[0] == "ai") {
    Serial.printf("AI ล่าสุด: ready=%d p=%.3f advice=%d | dp1h=%.2f dp3h=%.2f t=%.1f rh=%.1f hour=%.2f | fake=%d\n",
                  (int)aiReady, aiP, (int)aiAdvice, lastD1, lastD3, lastT, lastRh, lastHour, (int)fakeOn);
  } else if (w[0] == "fake") {
    if (n >= 2 && w[1] == "off") {
      fakeOn = false;
      Serial.println("fake: ปิดแล้ว");
      aiTick();
    } else if (n >= 3) {
      fakeDp1 = w[1].toFloat();
      fakeDp3 = w[2].toFloat();
      fakeRh = (n >= 4) ? w[3].toFloat() : NAN;
      fakeOn = true;
      fakeUntil = millis() + FAKE_MS;
      Serial.printf("fake: dp1h=%.2f dp3h=%.2f rh=%s นาน %lu นาที (ข้อมูลที่ส่งขึ้น cloud จะติด ai_test=true)\n",
                    fakeDp1, fakeDp3, n >= 4 ? w[3].c_str() : "ตามจริง", (unsigned long)(FAKE_MS / 60000UL));
      aiTick();
    } else {
      Serial.println("usage: fake <dp1h> <dp3h> [rh]  เช่น fake -1.5 -3.0 85   หรือ fake off");
    }
  } else {
    Serial.println("คำสั่ง: ai = ดูผลทำนายล่าสุด | fake <dp1h> <dp3h> [rh] = ป้อนค่าจำลอง | fake off");
  }
#else
  Serial.println("ยังไม่มี include/rain_model.h จึงปิดส่วน AI");
#endif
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
    mqtt.subscribe("@msg/#");        // คำสั่งจากเว็บ/dashboard (sun, shade, auto, estop, release)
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
  Wire.begin(I2C_SDA, I2C_SCL);   // I2C ใช้ร่วม BMP280 + BH1750
  bmpOk = initBmp();
  luxOk = initLux();
  rackBegin();

#if HAVE_RAIN_MODEL
  rainAi.begin(RAIN_P_ON, RAIN_P_OFF, AI_OFF_HOLD_MS);
  Serial.printf("AI: โหลดโมเดลแล้ว ON=%.2f OFF=%.2f (ทำนายทุก %lu วินาที พิมพ์ ai หรือ fake ได้)\n",
                RAIN_P_ON, RAIN_P_OFF, (unsigned long)(AI_PERIOD_MS / 1000UL));
#else
  Serial.println("AI: ไม่มี include/rain_model.h (ปิดส่วนทำนาย)");
#endif

  WiFi.mode(WIFI_STA);
  connectWifi();

  mqtt.setServer("broker.netpie.io", 1883);
  mqtt.setBufferSize(1024);
  mqtt.setCallback(onMqttMsg);

  q = xQueueCreate(10, sizeof(Msg));
  if (esp_now_init() != ESP_OK) Serial.println("ESP-NOW init failed");
  esp_now_register_recv_cb(onRecv);
}

void loop() {
  connectWifi();
  startNtp();
  connectMqtt();
  mqtt.loop();
  handleSerial();

  static bool ntpReported = false;
  if (!ntpReported && timeValid()) {
    ntpReported = true;
    time_t nowT = time(nullptr);
    struct tm lt;
    localtime_r(&nowT, &lt);
    Serial.printf("NTP OK epoch=%ld เวลาไทย %02d:%02d:%02d\n", (long)nowT, lt.tm_hour, lt.tm_min, lt.tm_sec);
    histDump();
  }

  static uint32_t lastRain = 0, lastRainDbg = 0, lastBmp = 0, lastBmpTry = 0, lastAi = 0;
  (void)lastRainDbg;   // ใช้เมื่อเปิด RAIN_DEBUG
  uint32_t now = millis();

  if (now - lastRain >= 500) {          // เซนเซอร์ฝนทุก 500 ms
    lastRain = now;
    updateRain();
    rackDecide();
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

  if (luxOk) {                           // BH1750 ทุก 2 วินาที
    static uint32_t lastLux = 0;
    if (now - lastLux >= 2000) {
      lastLux = now;
      updateLux();
#if LUX_DEBUG
      Serial.printf("BH1750 lux=%.1f\n", luxVal);
#endif
    }
  } else {                               // ไม่เจอ -> ลองใหม่ทุก 30 วินาที
    static uint32_t lastLuxTry = 0;
    if (now - lastLuxTry >= 30000) { lastLuxTry = now; luxOk = initLux(); }
  }

  if (now - lastAi >= AI_PERIOD_MS) {   // ทำนายฝนทุก 1 นาที
    lastAi = now;
    aiTick();
  }

  Msg m;
  if (xQueueReceive(q, &m, 100 / portTICK_PERIOD_MS)) {
    // นับแพ็กเก็ตที่หายจากช่องว่างของ seq (ใช้คำนวณ PDR)
    static uint32_t lastSeq = 0, lost = 0;
    if (m.seq <= lastSeq) lastSeq = 0;   // node รีบูต
    if (lastSeq && m.seq > lastSeq + 1) lost += m.seq - lastSeq - 1;
    lastSeq = m.seq;

    // เก็บ t/rh ล่าสุดจาก node ไว้เป็นฟีเจอร์ของ AI (ใช้เมื่อทั้งสองค่าอ่านได้)
    if (!isnan(m.t_c) && !isnan(m.rh)) {
      nodeT = m.t_c;
      nodeRh = m.rh;
      nodeMs = millis();
    }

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

#if HAVE_RAIN_MODEL
    d["ai_ready"] = aiReady;                      // p_rain ใน Shadow ใช้ได้เมื่อ ai_ready = true เท่านั้น
    d["ai_test"]  = fakeOn;                       // true = กำลังป้อนค่าจำลอง (ข้อมูลช่วงนี้ไม่ใช่ของจริง)
    if (aiReady) {
      d["p_rain"] = roundf(aiP * 1000.0f) / 1000.0f;
      d["ai_us"]  = (int)aiUs;
    }
#endif
    d["shade_advice"] = rainState || aiAdvice;    // คำแนะนำให้ราวอยู่ที่ร่ม (ฝนจริง หรือ AI)
    if (luxOk && !isnan(luxVal)) d["lux"] = roundf(luxVal * 10.0f) / 10.0f;
    d["rack_pos"]  = rackPosStr();                // sun / shade / moving / estop / unknown
    d["rack_mode"] = rackEstop ? "estop" : (rackManual ? "manual" : "auto");

    char buf[768];
    serializeJson(doc, buf);
    Serial.println(buf);
    if (mqtt.connected()) mqtt.publish("@shadow/data/update", buf);
  }
}
```

หมายเหตุ
- ประวัติความกดเก็บเป็นคู่ (เวลา, ความกด) ลง NVS ทุก 5 นาที `histDelta()` คิดตามเวลาจริง ตัวอย่างที่ไม่ใกล้เวลาเป้าหมาย (ภายใน ±6 นาที) จะไม่ถูกใช้ ไม่เดาค่า
- `dp1h_ok` / `dp3h_ok` บอกว่า `dp*_hpa` ใน Shadow สดหรือค้าง `ai_ready` บอกว่า `p_rain` สดหรือค้าง (Shadow เก็บฟิลด์เดิมไว้ถ้าหยุดส่ง)
- `RAIN_DEBUG` และ `BMP_DEBUG` ตั้งเป็น 0 เป็นค่าเริ่มต้นเพื่อให้เห็นบรรทัด AI ชัด เปิดกลับได้ที่ต้นไฟล์
- ตอนนี้ใช้ t/rh จากแพ็กเก็ตล่าสุดของ node ใด ๆ เหมาะกับ node เดียว ถ้าเพิ่ม node ต้องปรับ
- gateway ส่งข้อมูลขึ้น cloud เฉพาะตอนที่ node ส่งแพ็กเก็ตมา ถ้า node ดับ ฝั่ง cloud จะไม่เห็นข้อมูลของ gateway ด้วย
- อัปโหลดโค้ดปกติ (`-t upload`) ไม่แตะ NVS อย่าใช้ `erase` และอย่าเปิด `CLEAR_HIST_ON_BOOT` ถ้าไม่ต้องการล้างประวัติ
- `lost` เป็นตัวนับใน RAM เริ่มใหม่เมื่อ gateway รีบูต คิด packet delivery rate ต่อรอบที่ไม่รีบูต
- ถ้า DHT22 อ่านพลาด ไม่ส่งฟิลด์นั้น (ไม่ส่ง `null`) เพราะ schema ที่ประกาศ `type: number` อาจปฏิเสธ `null`
- **servo 360° (ข้อ 2.16):** ขับใน `act_task` แยก (priority 2) ไม่ค้างตอน `loop()` รอ Wi-Fi/MQTT servo แบบนี้คุมทิศทาง/เวลา ไม่ใช่มุม จึงมีตัวแปร `rackPos` (`sun`/`shade`/`unknown`) จำตำแหน่ง ไม่สั่งซ้ำถ้าอยู่ตำแหน่งนั้นแล้ว กาง = `write(1)` นาน 820 ms หุบ = `write(179)` นาน 810 ms หยุด = `write(90)` แล้ว `detach()`
- ลำดับตัดสิน: e-stop > สั่งมือ (หมดอายุ 10 นาที) > อัตโนมัติ (`rainState || aiAdvice` -> `shade` มิฉะนั้น `sun`) `rackDecide()` เรียกทุก 500 ms หลังอ่านเซนเซอร์ฝน ตั้ง `RACK_USE_AI 0` ถ้าอยากใช้เซนเซอร์ฝนอย่างเดียว
- **ใหม่:** BH1750 ใช้ I2C ร่วมกับ BMP280 (`Wire.begin` เรียกครั้งเดียวใน `setup()`) ส่งฟิลด์ `lux` ถ้าอ่านพลาดต่อเนื่อง 5 ครั้งจะหยุดส่งและลองเริ่มใหม่ทุก 30 วินาที มี `LUX_DEBUG` (1 = พิมพ์ lux ทุก 2 วินาที) ไว้ทดสอบ ตั้งเป็น 0 เมื่อไม่ใช้
- gateway subscribe `@msg/#` อ่านเฉพาะ payload เป็นคำสั่งเดียวกับ Serial (`sun` `shade` `auto` `estop` `release`) ส่ง `rack_pos` (`sun`/`shade`/`moving`/`estop`/`unknown`) และ `rack_mode` ขึ้น Shadow บัฟเฟอร์ JSON 768 และ MQTT 1024
- คำสั่ง Serial: `scan` (สแกน I2C ควรเห็น 0x23 กับ 0x76), `lux`, และคำสั่งราว `sun`/`open`, `shade`/`close`, `auto`, `estop`/`stop`, `release`, `sync sun|shade` (ตั้งตัวแปรตำแหน่งให้ตรงของจริงโดยไม่หมุน), `jog sun|shade <ms>` (หมุนตามเวลาเพื่อปรับเทียบ ไม่เปลี่ยนตัวแปรตำแหน่ง), `rack`/`status`
- ตำแหน่งราวเก็บใน NVS (namespace `rack` คีย์ `pos`) ก่อนเริ่มหมุนจะเขียน `unknown` ไว้ก่อน ถ้ารีบูต/ไฟดับ/e-stop กลางทาง ตัวแปรเป็น `unknown` โหมดอัตโนมัติจะไม่หมุนจนกว่าจะสั่ง `sync` หรือ `sun`/`shade` (หมุนเต็มเวลา) การบูตครั้งแรกสมมติว่าอยู่ `sun`
- ตรวจ syntax และจำลองลอจิก `act_task`/`rackDecide`/`rackCommand` บนคอมด้วย stub (ใช้ `servo_pwm.h` จริง): ฝนมา -> หุบ, ฝนค้าง -> ไม่หมุนซ้ำ, ฝนหยุด -> กาง, สั่งมือซ้ำตำแหน่งเดิมไม่หมุน, e-stop กลางทาง -> `unknown`, `sync`, `jog` พัลส์ที่ได้ ~1005 / 1500 / 1994 µs **ยังไม่ได้ build ด้วย PlatformIO จริงและยังไม่ได้รันบนบอร์ด**

**ขั้นตอนอัปโหลด**
1. ก๊อป `ml/out/rain_model.h` ไปไว้ที่ `include/` พร้อม `include/rain_ai.h` (ถ้าไม่มี `rain_model.h` ส่วน AI จะถูกปิด)
2. อัปโหลด gateway ก่อน: `pio run -e gateway -t upload` แล้วเปิด `pio device monitor -e gateway` ดู `WiFi OK, channel=N`
3. ใส่ N ใน `WIFI_CH` ของ node
4. อัปโหลด node: `pio run -e node -t upload` ดู `send=ok` ทุก 5 วินาที และฝั่ง gateway เห็น JSON
5. ถ้าแก้ `messages.h` ต้องอัปโหลดทั้งสองบอร์ดใหม่
6. เพิ่ม `claws/BH1750` ใน env gateway และวาง `include/servo_pwm.h` (ไม่ใช้ ESP32Servo ดูข้อ 2.16) ก่อน build แล้วต่อไฟ servo แยกตามข้อ 2.16 ก่อนอัปโหลด gateway ตัวใหม่ node ไม่ต้องอัปโหลดใหม่ เพราะ `messages.h` ไม่เปลี่ยน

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
    "dp3h_hpa":     { "type": "number", "operation": { "store": { "ttl": "30d" } } },
    "p_rain":       { "type": "number", "operation": { "store": { "ttl": "30d" } } },
    "lux":          { "type": "number", "operation": { "store": { "ttl": "7d" } } }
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

#### 2.5.1 สคริปต์ดึงและสรุปข้อมูล field test (`tools/fetch_fieldtest.py`)

**สถานะ:** ✅ เขียนและปรับปรุงเสร็จแล้ว (ตั้งค่าเริ่มต้นช่วง 7 ธ.ค. 00:25–8 ธ.ค. 00:25, แยกช่วง PDR ตามการรีบูตของ gateway, ยกเว้นช่วง Fake AI เฉพาะ `p_rain`) และ **รันดึงข้อมูลจริงจาก NETPIE Feed เรียบร้อยแล้ว (8 ธ.ค.)**

```powershell
# จากโฟลเดอร์ ProjectEmbeded (อ่าน NETPIE_CLIENT_ID/NETPIE_TOKEN จาก data\drywiseversion2\.env.local หรือตัวแปรสภาพแวดล้อม)
python tools\fetch_fieldtest.py `
  --start "2026-12-07 00:25" --hours 24 `
  --event "2026-12-07 09:23=gateway reboot (Discord upload)" `
  --event "2026-12-07 16:54=Gateway OTA" `
  --event "2026-12-07 16:58=Node OTA" `
  --exclude "2026-12-07 09:31,2026-12-07 09:48" --plots
# วิเคราะห์ซ้ำโดยไม่ต่อเน็ต: python tools\fetch_fieldtest.py --load-raw out\fieldtest\raw_long.csv
```
ผลลัพธ์อยู่ใน `out\fieldtest\`: `raw_long.csv`, `wide.csv`, `summary.json`, `report.md`, `overview.png` (ต้องมี matplotlib)

| Metric ในรายงาน | คำนวณอย่างไร | ข้อจำกัด |
|---|---|---|
| Availability (uptime) ของข้อมูล | 1 − เวลาที่ไม่มีข้อมูลต่อเนื่องเกิน 30 วินาที ÷ ช่วงทดสอบ ใช้จุดข้อมูลของ `lost`/`rain_raw` (ส่งทุกแพ็กเก็ต) | วัดสิ่งที่ขึ้น NETPIE เท่านั้น แยกไม่ได้ว่า gateway ดับหรือ Wi-Fi/MQTT หลุด |
| PDR node → gateway | จุดที่ขึ้น Feed ÷ (จุดที่ขึ้น Feed + ผลรวมส่วนเพิ่มของ `lost`) แยกช่วงคำนวณตามการรีบูตของ gateway | **`seq` ไม่ได้ถูกเก็บใน Feed** จึงนับจาก `seq` ตรง ๆ ไม่ได้ ต้องพึ่งตัวนับ `lost` ของ gateway แพ็กเก็ตที่หายตอน gateway ดับ/MQTT หลุดไม่ถูกนับ |
| อัตราจุดข้อมูลที่ขึ้น Feed | จุดจริง ÷ (ช่วงทดสอบ ÷ 5 วินาที) | รวมความสูญเสียทุกขั้นและเวลาที่ gateway ดับ |
| DHT22 อ่านพลาด | แพ็กเก็ตที่ไม่มี `t_c`/`rh` (gateway ไม่ส่งฟิลด์ที่เป็น NaN) | ต้องมี timestamp ตรงกับแพ็กเก็ตหลัก |
| AI พร้อมทำนาย + สถิติ `p_rain` | จุดที่มี `p_rain` (ส่งเมื่อ `ai_ready`) ตัดช่วง `--exclude` ออกเฉพาะส่วน AI | `ai_test` ไม่ถูกเก็บใน Feed จึงต้องระบุช่วง `fake` เองด้วย `--exclude` |
| เซนเซอร์ฝน | ช่วงที่ `rain_raw` < 2500 จนกว่า > 3000 | – |

**ข้อควรระวัง:** ตัวเลขทั้งหมดต้องสุ่มเทียบกับกราฟใน NETPIE Dashboard ก่อนใส่รายงาน ถ้า Feed เก็บไม่ครบทุกแพ็กเก็ต (โควตา/สุ่ม) ตัวเลข Availability จะต่ำกว่าความจริง ช่วงที่ขัดจังหวะเอง (อัปโหลดโค้ด/รีบูต) ต้องแยกจากความล้มเหลวของระบบในรายงาน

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
const NUMERIC_FIELDS = ["w_g", "t_c", "rh", "lux"] as const;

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

**lib/types.ts:** ใช้ของเดิมได้ แต่ **ลบ `light_raw`** (เลิกใช้ KY-018 ค่าแสงมาเป็น `lux` จาก BH1750) และเพิ่มฟิลด์
```ts
  rain_raw?: number;  // เซนเซอร์ฝน ค่าดิบ 0-4095 (ยิ่งต่ำยิ่งเปียก)
  lost?: number;
  sim?: number;       // 1 = ข้อมูลจำลอง (ไม่ใช้แล้ว)
  cloth?: boolean;    // true = มีผ้าบนราว
  bmp_t_c?: number;   // อุณหภูมิจาก BMP280
  hist_min?: number;  // นาทีของประวัติความกดที่สะสมแล้ว
  dp1h_hpa?: number;  // ความกดเปลี่ยนใน 1 ชม.
  dp3h_hpa?: number;  // ความกดเปลี่ยนใน 3 ชม.
  dp1h_ok?: boolean;  // true = dp1h_hpa เป็นค่าสด (ไม่ใช่ค่าเก่าค้างใน Shadow)
  dp3h_ok?: boolean;
  ai_ready?: boolean;     // true = p_rain สด
  ai_test?: boolean;      // true = ค่าจำลอง (คำสั่ง fake)
  ai_us?: number;         // เวลาทำนาย (µs)
  shade_advice?: boolean; // ฝนจริงหรือ AI แนะนำให้อยู่ที่ร่ม
  lux?: number;           // BH1750 (gateway)
  rack_pos?: "sun" | "shade" | "moving" | "estop" | "unknown"; // ตำแหน่งราว (unknown = หยุดกลางทางจาก e-stop/รีบูต ต้องสั่ง sync)
  rack_mode?: "auto" | "manual" | "estop";
```

**ปุ่มสั่งราวบนเว็บ (ข้อ 2.16):** เพิ่ม `app/api/cmd/route.ts` (ส่งคำสั่งไป gateway ผ่าน NETPIE) และ `components/RackControls.tsx` (ปุ่ม ออกไปตาก / เข้าที่ร่ม / อัตโนมัติ / E-STOP / ปล่อย) แล้วเรียก `<RackControls rackPos={r?.rack_pos} rackMode={r?.rack_mode} />` ใน `page.tsx` พร้อมการ์ดแสดง `lux`

**แก้ app/page.tsx เล็กน้อย (✅ ทำแล้ว)**
- `const STALE_MS = 15000;` (node ส่งทุก 5 วินาที)
- `series` กรองค่าที่ไม่ใช่ตัวเลขออกก่อนส่งให้ Sparkline
- การ์ดความสว่างแสดงค่า `lux` (หน่วย lux ป้าย BH1750) ขึ้น "ไม่มี BH1750" เมื่อไม่มี `lux` (ลบฟังก์ชัน `lightLabel` ที่แปลง raw เป็น % แล้ว)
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

### 2.7 วิธีรันเว็บ: ไม่รันบนบอร์ด (ตัดสินใจแล้ว) / Vercel เป็นทางเลือก (ตัดทิ้งรอบนี้)

**ตัดสินใจแล้ว: ไม่รันเว็บบนบอร์ด**
- Next.js ต้องมี Node.js ESP32 รันไม่ได้
- บอร์ดต้องเอา CPU/RAM ไปรับ ESP-NOW, รัน AI, คุม servo ตามข้อกำหนด safety, ส่ง MQTT และส่ง Discord
- AI ยังรันบนบอร์ดได้ตามแผน: gateway รันโมเดลแล้วใส่ผล (`p_rain`, `rack_pos`) ลง JSON ส่งขึ้น NETPIE เว็บแค่ดึงมาแสดง

**ทางเลือกที่มี:** ใช้เว็บ Next.js บน **localhost** + **NETPIE Dashboard** เป็นตัวสำรอง (ตัด Deploy Vercel ออกรอบนี้)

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
| node `send=ok` แต่ gateway ไม่รับ | `WIFI_CH` ไม่ตรงกับ channel ของ hotspot (node รุ่น OTA ข้อ 2.18: ดูว่า `wifi=1` และ `ch=` ตรงกับ gateway ไหม) |
| MQTT `rc=5` | Client ID/Token/Secret ผิดหรือสลับ |
| คำเตือน `Pin is not configured as analog channel` ตอนบอร์ดบูต | มาจากบรรทัด `analogSetPinAttenuation(...)` ที่เรียกก่อน `analogRead` ครั้งแรก ไม่กระทบการทำงาน ลบบรรทัดนั้นออก (ลบจากโค้ดในโน้ตนี้แล้ว) |
| อัปโหลดแล้วขึ้น `No more data to read from the serial port` ตอน `Hard resetting` | โค้ดมักลงครบแล้ว แต่พอร์ต USB สะดุดตอนรีเซ็ต ให้เปิด `pio device monitor` ดูว่าบอร์ดบูตปกติ ถ้าไม่ปกติ เปลี่ยนสาย/พอร์ต USB, ใส่ `upload_speed = 115200`, ปิดโปรแกรมที่จับ COM ค้างอยู่ |
| เลข COM สลับหลังเสียบ-ถอด | ถอดบอร์ดอื่นออก ดู Device Manager แล้วแก้ `upload_port` / `monitor_port` ให้ตรง เพื่อไม่ให้อัปโค้ดผิดบอร์ด |
| node/gateway ข้อมูลหยุดไหลหลังแก้ `messages.h` | ขนาดแพ็กเก็ตไม่ตรงกัน (gateway ทิ้งแพ็กเก็ตเงียบ ๆ) อัปโหลดทั้งสองบอร์ดใหม่ |
| HX711 ขึ้น `HX711 not ready` | เช็ก VCC (3V3), GND, DT -> GPIO25, SCK -> GPIO26 และสายหลวม |
| ค่าดิบ HX711 ค้างที่ 8388607 หรือ −8388608 | ค่าเต็มสเกล มักเกิดจากสายสัญญาณหลุด/ต่อผิด (E+/E−/A+/A−) |
| baseline ของ load cell เปลี่ยนเป็นหมื่น count หลังขยับกลไก | ปกติ ให้พิมพ์ `t` (ไม่มีผ้า) แล้ว `p` (แขวนผ้า) ใหม่ทุกครั้งที่ขยับกลไกหรือยึด load cell ใหม่ |
| `BMP280 not found` | เช็ก SDA=GPIO21, SCL=GPIO22, VCC=3V3, GND, address (0x76/0x77) และดูข้อ 2.12 |
| Serial ขึ้น `AI ยังไม่พร้อม: dp1h=ยังไม่มี dp3h=ยังไม่มี` | ปกติหลังบอร์ดเพิ่งบูตหรือเพิ่งกลับมา ต้องสะสมประวัติความกดให้มีตัวอย่างอายุใกล้ 1 ชม. / 3 ชม. (ข้อ 2.14) อย่าถอดไฟ ถ้าบอร์ดดับเกิน ~12 นาที ประวัติต่อเนื่องจะนับใหม่ |
| คำสั่ง `fake` แล้ว `ai_ready` ไม่เป็น true | ต้องมี node ส่งข้อมูลอยู่ (ค่า t/rh ต้องใหม่กว่า 30 วินาที) และ NTP ซิงก์แล้ว |
| ตัวอักษรเพี้ยน () ที่ต้นบางบรรทัดของ Serial Monitor | พบเป็นครั้งคราว (ประมาณ 3 ครั้งใน ~30 บรรทัดที่เก็บไว้) ข้อมูลที่ส่งขึ้น cloud ไม่เสีย (`seq` ต่อเนื่อง `lost` = 0) สงสัยสาย/พอร์ต USB-Serial ลองเปลี่ยนสายสั้นแบบมีขาข้อมูลและพอร์ตอื่น ถ้ามีบอร์ดรีเซ็ตหรือ brownout ด้วยให้เช็กไฟ |
| คอนโซลเว็บสั่ง gateway แล้ว Serial ไม่ขึ้น `MQTT msg [...]` | REST `PUT /v2/device/message?topic=cmd` อาจไม่ถึง gateway ที่ใช้ credential เดียวกัน ลอง Publish Message จาก NETPIE Dashboard ถ้าอันนั้นขึ้นแต่ REST ไม่ขึ้น ให้สร้าง Device NETPIE ตัวที่สองให้เว็บใช้ (ตอนนี้ใช้งานได้ ไม่ต้องทำ) |
| คอนโซลสั่ง node แล้วขึ้น "node ไม่ตอบ" | `WIFI_CH` ไม่ตรงกับ channel ที่ gateway พิมพ์, `CMD_KEY` สองบอร์ดไม่ตรง, ยังไม่ได้อัปโหลดโค้ดใหม่ทั้งสองบอร์ด, หรือ node ยังไม่เคยส่งข้อมูลมา gateway (gateway จำ MAC จากแพ็กเก็ตล่าสุดของ node) |
| build แล้ว `Serial` ทำงานเพี้ยน/หา `Console` ไม่เจอ | `#include "remote_console.h"` ต้องอยู่ท้ายสุดของ `#include` ทั้งหมด เพราะมี `#define Serial Console` |
| servo ไม่หมุนทั้งที่ต่อ power bank (7 ธ.ค.) | **แก้แล้ว (8 ธ.ค.)** สาเหตุคือ **ช่อง Vin ที่ขอบ breadboard ไม่จ่ายไฟ** servo จึงไม่ได้รับไฟ โค้ด (`servo_pwm.h`, `act_task`) ไม่ผิด ที่เคยสงสัยโค้ดนั้นผิด วิธีแยกสาเหตุที่ได้ผล: สั่ง `jog sun 820` / `jog shade 810` แล้วย้ายสายไฟ servo ไปช่อง/แถวอื่นของ breadboard บทเรียน: ถ้า servo ไม่หมุน เช็กว่าขั้ว V+ ได้ไฟจริง (มัลติมิเตอร์หรือเสียบ LED) ก่อนสงสัยโค้ด |
| สั่ง `fake off` แล้ว `shade_advice` ยังเป็น true อีกพักหนึ่ง ราวไม่หมุนออกทันที (8 ธ.ค.) | **เป็นผลของ hysteresis** ใน `rain_ai.h` (เข้าร่มทันที ออกตากต้องรอ p ต่ำต่อเนื่อง 10 นาที) ที่ค่าจำลองทำให้ advice เป็น true แก้ใน `main.cpp`: ตอน `fake off` และตอน fake หมดเวลา เรียก `rainAi.begin(...)` ล้างคำแนะนำ/ตัวจับเวลา แล้ว `aiTick()` ตัดสินจาก p จริงทันที (ถ้า p จริง ≥ 0.31 หรือเซนเซอร์ฝนเปียก advice ยังเป็น true ตามจริง) **แก้โค้ดแล้ว ยังไม่ได้ยืนยันบนบอร์ด** (ข้อ 4.3.1 ข้อ A) |
| Discord: `DISCORD: ยังไม่ได้ตั้ง DISCORD_WEBHOOK_URL` | `secrets.h` ไม่มีบรรทัดนี้หรือยังเป็นค่าตัวอย่าง `xxxx/yyyy` |
| Discord: `HTTP 401/404` | webhook ผิดหรือถูกลบ สร้างใหม่แล้วใส่ `secrets.h` (โค้ดไม่ลองซ้ำเพราะไม่ช่วย) |
| Discord: `heap ว่างต่อเนื่อง ... ข้าม TLS` | ก้อน heap ว่างน้อยกว่า `DISCORD_MIN_HEAP` ดูค่าจริงจาก `info` แล้วปรับค่า (ค่า 40000 เป็นค่าประมาณ) |
| Discord: `429` | โดน rate limit โค้ดรอตาม `Retry-After` เอง ถ้าเกิดบ่อยแปลว่าเหตุการณ์รัว ให้เพิ่ม cooldown |
| `discord test` แล้วไม่เห็นผลบนเว็บ | ผลพิมพ์ลง Serial จริงเท่านั้น รอ ~10 วินาทีแล้วสั่ง `discord` ดูตัวนับ `ok` |

**ล้าง Shadow (PowerShell)**
```powershell
$id    = "ใส่ Client ID ของ gateway"
$token = "ใส่ Token ของ gateway"
Invoke-RestMethod -Method Post -Uri "https://api.netpie.io/v2/device/shadow/data" -Headers @{Authorization="Device ${id}:${token}"} -ContentType "application/json" -Body '{"data":{}}'
```
(POST = overwrite ตามเอกสาร NETPIE) หลังล้าง ข้อมูลจริงจาก gateway จะเข้ามาใน 5 วินาที อย่าส่ง Token ในแชตหรือแคปหน้าจอที่มีค่าจริง

### 2.10 Discord แจ้งเตือน (M6)

ใช้ **Discord webhook** ไม่ต้องมีบอท ไม่ต้อง OAuth gateway ส่ง HTTPS POST ไปที่ URL ของ webhook โดยตรง

**สถานะ 7 ธ.ค.: โค้ดจริงอัปโหลดลงบอร์ดแล้วและส่งข้อความเข้า Discord ได้** (ตัวอย่างโค้ดด้านล่างเป็นแนวคิดเดิม ไม่ได้ใช้แล้ว ให้ใช้ `include/discord_notify.h` แทน)

**ไฟล์และการต่อเข้ากับ gateway**
- `include/discord_notify.h` เป็นตัวส่ง: `loop()` เรียก `notifySend()` / `notifyf()` ซึ่งแค่ใส่ข้อความลงคิว (6 ช่อง ช่องละ 480 ไบต์) ไม่แตะเครือข่าย ส่วน `notify_task` (core 0, priority 1, stack 10 KB) ดึงจากคิวแล้ว POST แบบ HTTPS (`setInsecure()` = ไม่ตรวจใบรับรอง ต้องระบุในรายงานว่าเป็นต้นแบบ) ใช้ `Serial` จริง ไม่ผ่านคอนโซลดักผล
- `src/gateway/main.cpp`: `#include "discord_notify.h"` **ก่อน** `remote_console.h`; `notifyBegin()` ใน `setup()`; `notifyWatch()` ถูกเรียกทุก 500 ms หลัง `rackDecide()` แล้วเทียบสถานะกับรอบก่อน ส่งเฉพาะตอนเปลี่ยน; มีคำสั่ง `discord` (ดูตัวนับ) และ `discord test` (ส่งข้อความทดสอบ)
- `secrets.h`: `DISCORD_WEBHOOK_URL` ถ้ายังเป็นค่าตัวอย่าง `xxxx/yyyy` หรือไม่มีบรรทัดนี้ โค้ดจะปิดการแจ้งเตือนเองโดยไม่ทำให้ build ล้ม

| เหตุการณ์ (`NotifyEvt`) | ส่งเมื่อ | cooldown |
|---|---|---|
| `NE_BOOT` | บอร์ดบูต (บอกสาเหตุ: เสียบไฟ/watchdog/brownout/panic ฯลฯ) | ไม่มี |
| `NE_RAIN` | เซนเซอร์ฝนเปลี่ยนเป็นเปียก (บอกว่าราวจะทำอะไร: เข้าที่ร่ม / e-stop อยู่ / โหมดมือ / ตำแหน่งไม่แน่นอน) | 60 วินาที |
| `NE_AI` | AI แนะนำเข้าที่ร่มขณะที่เซนเซอร์ยังแห้ง (ติดป้าย "ค่าจำลอง" ถ้าอยู่ในโหมด `fake`) | 60 วินาที |
| `NE_SHADE` / `NE_SUN` | ราว**หมุนถึงตำแหน่งจริง** (ไม่ส่งตอน `sync` เพราะไม่ได้หมุน) | 60 วินาที ต่อชนิด |
| `NE_ESTOP` | สั่ง/ปล่อย e-stop | ไม่มี |
| `NE_NODE_OFF` / `NE_NODE_ON` | node เงียบเกิน 30 วินาที / กลับมา | ไม่มี |
| `NE_TEST` | คำสั่ง `discord test` | ไม่มี |

**กลไกกันพลาด:** รอ Wi-Fi สูงสุด 60 วินาทีแล้วทิ้ง, ลองซ้ำสูงสุด 3 ครั้ง, 429 รอตาม `Retry-After`, 4xx อื่นไม่ลองซ้ำ (webhook ผิด/ถูกลบ), ข้าม TLS ถ้าก้อน heap ว่างต่อเนื่อง < 40 000 ไบต์, ใส่ `allowed_mentions.parse = []` กัน `@everyone` เด้งทั้งเซิร์ฟเวอร์, ตัดข้อความกลางตัวอักษร UTF-8 ให้ถูกต้อง ตัวนับ `discordOk/Fail/Cooled/Dropped` และเวลา POST ล่าสุด (`discordLastMsOk`) ใช้เป็น metric ได้

**ผลตรวจโค้ด (7 ธ.ค. อ่านโค้ดเท่านั้น ทดสอบ `utf8Trim` และการสร้าง JSON บนเครื่องคอมแล้วผ่าน ไม่ได้ build จริงและไม่ได้รันบนบอร์ด):** ไม่พบจุดที่ทำให้ build ล้มหรือคุม servo ช้าลง ข้อสังเกตที่ควรจัดการ

| ข้อ | เรื่อง | ระดับ |
|---|---|---|
| 1 | ~~`route.ts` ยังไม่อนุญาต `discord` / `discord test`~~ **แก้แล้วและทดสอบแล้ว (7 ธ.ค.)** (ดูข้อ 2.17) | จบแล้ว |
| 2 | `DISCORD_MIN_HEAP = 40000` เป็นค่าประมาณ ยังไม่เคยวัด ถ้า heap จริงหลังต่อ Wi-Fi + MQTT ต่ำกว่านี้ จะไม่มีข้อความออกเลย (ขึ้น `DISCORD: heap ว่างต่อเนื่อง ... ข้าม TLS`) แนะนำเพิ่ม `ESP.getMaxAllocHeap()` ในคำสั่ง `info` เพื่อดูค่าจริงก่อน | ควรทำก่อนเดโม |
| 3 | cooldown 60 วินาทีของ `NE_SHADE`/`NE_SUN` ทำให้ข้อความที่สองของชนิดเดียวกันภายใน 1 นาทีหาย Discord อาจค้างที่ "ออกไปตากแล้ว" ทั้งที่ราวกลับเข้าที่ร่มแล้ว | น้อย ยอมรับได้ หรือตั้ง 0 ถ้าไม่กลัวรัว |
| 4 | ผลของ `discord test` ('DISCORD: ส่งแล้ว ...') พิมพ์ลง Serial จริงจาก `notify_task` จึง**ไม่ขึ้นในล็อกเว็บ** ให้รอ ~10 วินาทีแล้วสั่ง `discord` ดูตัวนับ `ok` แทน | ข้อควรรู้ |
| 5 | บรรทัด `DISCORD: ทิ้งข้อความ ... %.60s` อาจตัดตัวอักษรไทยกลางตัวใน Serial (เพี้ยนเฉพาะบนจอ ไม่กระทบข้อความที่ส่ง) | เล็กน้อย |
| 6 | TLS กิน heap และอาจทำ heap แตกเป็นชิ้น ต้องดูว่าบอร์ดเดินต่อเนื่องได้เป็นชั่วโมงหลังเปิดใช้ (ดู `info` และ `heap=`) | ทดสอบหลังอัปโหลด |

**ผลทดสอบบนบอร์ดจริง (7 ธ.ค. จากภาพหน้าจอ Discord ที่ผู้ใช้ส่งมา เวลาในช่องเป็นเวลาที่ข้อความเข้า):**

| เวลา | ข้อความ | ยืนยันอะไร |
|---|---|---|
| ~09:23 | "ทดสอบ DryWise 🔔" | webhook ใช้ได้ (จาก PowerShell) |
| ~09:23 | "🟢 DryWise gateway เริ่มทำงาน (สาเหตุ: เสียบไฟ/เปิดเครื่อง \| ราว: sun \| AI: พร้อม)" | `NE_BOOT` ทำงาน, โค้ดโหลดโมเดล AI ได้ และข้อความนี้เป็นหลักฐานเวลาที่ gateway รีบูต |
| ~09:31 | "🤖 AI ทำนายว่าฝนอาจตกใน 1 ชั่วโมงข้างหน้า (โอกาส 89% เกณฑ์เข้าที่ร่ม 31%) [ค่าจำลองเพื่อเดโม ไม่ใช่เซนเซอร์จริง] ราวกำลังเข้าที่ร่ม" | `NE_AI` ทำงาน, ป้ายค่าจำลองขึ้นถูกต้อง, คำสั่ง `fake rh=90 hour=16:30` จากเว็บถึง gateway และ AI ทำนายได้ |
| ~09:31 | "☂️ ราวเข้าที่ร่มแล้ว" | `NE_SHADE` ทำงาน (ส่งเมื่อ `act_task` หมุนครบเวลา ไม่ใช่หลักฐานว่า servo หมุนจริง เพราะไม่มี feedback ตำแหน่ง) |

ทดสอบ `/api/cmd` ใน `localhost:3000` ผ่านครบ 3 อัน: `fake rh=90 hour=16:30` → `ok: true`, `discord` → `ok: true`, `fake rh=abc` → 400

**ลำดับทดสอบ (สถานะ 7 ธ.ค. — อัปเดต 8 ธ.ค.: ข้อ 4–8 ที่เขียนว่ายังไม่ได้ทำ ทำแล้วและผู้ใช้แจ้งว่าใช้งานได้ครบทุกประเภท ดูข้อความที่ได้รับในข้อ 4.3.1):** (1) ✅ ทดสอบ webhook ด้วย PowerShell (2) ใส่ URL ใน `secrets.h` ✅ (3) ✅ อัปโหลดแล้ว ข้อความ "🟢 เริ่มทำงาน" ขึ้น ยังไม่ได้ตรวจบรรทัด `DISCORD: พร้อม (notify_task)` ใน Serial (4) `discord test` แล้ว `discord` ดู `ok` และดูค่า stack เหลือต่ำสุดในบรรทัด `DISCORD: ส่งแล้ว` (ต่ำกว่า ~1500 ไบต์ให้เพิ่ม `DISCORD_STACK_BYTES`) **ยังไม่ได้ทำ** (5) หยดน้ำที่เซนเซอร์ฝน → ข้อความ ฝน/ราวเข้าที่ร่ม/ออกไปตาก **ยังไม่ได้ทำ** (ส่วน AI + เข้าที่ร่มผ่านแล้วด้วย `fake`) (6) ถอดไฟ node → ข้อความ node ออฟไลน์ภายใน ~30 วินาที **ยังไม่ได้ทำ** (7) `estop` / `release` **ยังไม่ได้ทำ** (8) ปิด hotspot แล้วเปิด ข้อความต้องไม่ค้างเกิน 60 วินาที **ยังไม่ได้ทำ** ข้อ 4–8 ทำได้เลยตอนนี้เพราะ field test จบแล้ว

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

**โค้ดฝั่ง gateway (ตัวอย่างแนวคิดเดิม ไม่ได้ใช้แล้ว)**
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
- WiFi channel ของ hotspot เปลี่ยนได้เอง (เคยเป็น 1 แล้วเป็น 11) ถ้าข้อมูลจาก node หยุดมา ให้เช็ก `WIFI_CH` ใน node เทียบกับ `channel=` ที่ gateway พิมพ์ (node รุ่น OTA ข้อ 2.18 ไม่ต้อง: สั่ง `info` ดู `ch=` และ `wifi=` ของทั้งสองบอร์ดแทน)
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
| ESP-NOW node -> gateway | `lost` = 0 ใน log ที่ตรวจ (ช่วงสั้น) | ✅ ดึงข้อมูล field test 24 ชม. คำนวณ PDR แล้ว; เหลือเก็บเวลา sensor -> dashboard (เสริม) |

### 2.14 AI ทำนายฝนบน gateway (รันบนบอร์ดและเก็บข้อมูลจริงแล้ว)

ไฟล์: `include/rain_ai.h` (ใหม่), `src/gateway/main.cpp` (แทนที่), `include/rain_model.h` (จาก `ml/out/`) โค้ดเต็มอยู่ในข้อ 2.4

**ทำงานอย่างไร**
- ทุก 1 นาที ประกอบฟีเจอร์ `dp1h, dp3h, t_c, rh, hour_sin, hour_cos` จาก `histDelta()` (BMP280 + NVS), ค่า DHT22 ล่าสุดจาก node (ต้องใหม่กว่า 30 วินาที) และเวลาท้องถิ่น UTC+7 จาก NTP แล้วเรียก `rain_predict()`
- ทำนายเมื่อครบเงื่อนไขเท่านั้น: มี `dp1h` และ `dp3h`, ซิงก์เวลาแล้ว, มี t/rh สด ถ้าไม่ครบ `ai_ready = false` และไม่เดาค่า
- คำแนะนำ (hysteresis): `p ≥ RAIN_P_ON` (0.31) เข้าที่ร่มทันที, `p < RAIN_P_OFF` (0.15) ต้องต่ำต่อเนื่อง 10 นาทีถึงจะออกไปตาก, ระหว่างสองเกณฑ์คงสถานะเดิม, เซนเซอร์ฝนเปียกเข้าที่ร่มทันที, ไม่มีผลทำนายนานเกิน 10 นาทีไม่ค้างที่ร่ม
- `shade_advice = rainState || aiAdvice` เป็นคำแนะนำที่ `rackDecide()` ใช้สั่งราวในโหมดอัตโนมัติ (ยังไม่ได้ทดสอบกับกลไกจริง)
- ชั่วโมงของวันบนบอร์ดเป็นทศนิยม (14.75) ส่วนตอนเทรนเป็นชั่วโมงเต็ม เป็นการประมาณ

**ฟิลด์ JSON ใหม่**

| ฟิลด์ | ความหมาย |
|---|---|
| `ai_ready` | true = ทำนายได้ในรอบล่าสุด (`p_rain` ใน Shadow ใช้ได้เมื่อเป็น true เท่านั้น) |
| `p_rain` | ความน่าจะเป็นฝนในชั่วโมงถัดไป 0–1 |
| `shade_advice` | ฝนจริงหรือ AI แนะนำให้อยู่ที่ร่ม |
| `ai_test` | true = กำลังป้อนค่าจำลองด้วย `fake` (ข้อมูลช่วงนั้นไม่ใช่ของจริง) |
| `ai_us` | เวลาที่ `rain_predict()` ใช้ (ไมโครวินาที) ใช้เป็น metric ของ E7 |

**คำสั่ง Serial ของ gateway** (ต้องมี `monitor_filters = send_on_enter` ใน env gateway)

| คำสั่ง | ทำอะไร |
|---|---|
| `ai` | แสดงผลทำนายและฟีเจอร์ล่าสุด |
| `fake <dp1h> <dp3h> [rh] [t] [hour]` | ป้อนค่าจำลอง **นาน 15 นาที** (นับใหม่ทุกครั้งที่สั่ง) ใส่ `-` = ช่องนั้นใช้ค่าจริง, ใส่ชื่อได้ เช่น `fake rh=90 hour=16:30`, `hour` เป็น `16.5` หรือ `16:30` ช่องที่ไม่ได้ระบุใช้ค่าจริง ข้อมูลที่ส่งขึ้น cloud จะติด `ai_test = true` |
| `fake off` | ยกเลิก |

**สิ่งที่ทดสอบแล้ว**

| ที่ไหน | ผล |
|---|---|
| บนคอม (ข้อมูลโมเดลจำลอง ไม่ใช่โมเดลจริง) | `predict()` ตรงกับ sklearn (ต่างกัน ~1e-7) และ state machine ผ่านทุกเงื่อนไข (NaN, เข้าที่ร่มทันที, รอครบ 10 นาที, รีเซ็ตตัวจับเวลา, ฝนจริง, ไม่มีผลทำนาย, ข้ามจุดล้นของ `millis()`) ตรวจ syntax กับชุดจำลองของ Arduino ทั้งแบบมีและไม่มี `rain_model.h` |
| บนบอร์ดจริง (4 ธ.ค. 2026 21:08 น. เวลาไทย) | โหลดโมเดลได้ `ON=0.31 OFF=0.15`; NTP ถูกต้อง (`hour=21.18` ตรงกับเวลาจริง); ประวัติใน NVS มี 25 ค่า: 16 ค่าเก่าอายุ ~8.1 วัน (26 พ.ย. 16:10–17:29) กับ 9 ค่าใหม่ต่อเนื่อง 42 นาที แสดงว่าบอร์ดดับราว 8 วัน โค้ดจัดการถูกต้อง (`hist_min = 42`, `dp1h_ok`/`dp3h_ok = false`) ข้อความ `AI ยังไม่พร้อม` บอกสาเหตุถูก |
| บนบอร์ดจริง: คำสั่ง `fake -1.5 -3.0 85` | `ai_ready = true`, `ai_test = true`, `p_rain = 0.017`, `shade_advice = false`, `ai_us = 441` ผ่านทั้งสายถึง NETPIE |
| บนบอร์ดจริง 7 ธ.ค. ~09:31: `fake rh=90 hour=16:30` สั่งจากเว็บผ่าน `/api/cmd` | AI ทำนาย **p = 89%** (เกิน ON 31%) → `NE_AI` แจ้ง Discord และราวสั่งเข้าที่ร่ม (`NE_SHADE`) ผลทำนายออกมาได้แปลว่า `dp1h`, `dp3h`, `t` ค่าจริงและ NTP ครบ (ช่องที่ไม่ได้ `fake` ใช้ค่าจริง) |
| Field test 24 ชม. (7–8 ธ.ค.) | ✅ เก็บข้อมูลจริงครบและดึงจาก NETPIE Feed แล้ว |

**เครื่องมือตรวจ:** `ml/check_point.py` แสดง p ของโมเดลสำหรับอินพุตชุดหนึ่ง (ต้องตรงกับที่บอร์ดพิมพ์ ถ้าไม่ตรงแสดงว่าการประกอบฟีเจอร์บนบอร์ดผิด) ผลเมื่อเปลี่ยนทีละฟีเจอร์ และเทียบกับช่วงข้อมูลที่ใช้เทรน
```powershell
cd C:\Embedded\Project\ProjectEmbeded\ml
.venv\Scripts\python.exe check_point.py -1.5 -3.0 30.1 85 21.18
```

**ค่าจำลอง (`fake`) อยู่นานแค่ไหน และ AI ทำนายเมื่อไร**
- **อยู่ 15 นาทีนับจากคำสั่ง `fake` ล่าสุด** (`FAKE_MS`) สั่ง `fake` ซ้ำ = นับใหม่ `fake off` = ยกเลิกทันที รีบูตบอร์ด = หายเพราะเก็บใน RAM การหมดเวลาถูกตรวจในรอบ AI (ทุก 60 วินาที) จึงอาจช้าได้ถึง ~1 นาที แล้ว Serial พิมพ์ `AI: ค่าจำลอง (fake) หมดเวลา กลับไปใช้ค่าจริง` และ `ai_test` กลับเป็น false ในแพ็กเก็ตถัดไป (เช่น สั่งตอน 09:31 จะหมดราว 09:46–09:47)
- **`fake` จำลองเฉพาะช่องที่ระบุ** ช่องอื่นยังเป็นค่าจริง (เช่น `fake rh=90 hour=16:30` ใช้ `dp1h`, `dp3h`, `t` จริง)
- **AI ทำนายทุก 60 วินาที** (`AI_PERIOD_MS`) และทำนายทันทีหลังสั่ง `fake` / `fake off` ต้องมีครบ: `dp1h`, `dp3h` (ประวัติความกดอายุใกล้ 1 ชม./3 ชม. ±6 นาที ไม่ขาดเกิน 12 นาที), `t`/`rh` จาก node ที่ใหม่ไม่เกิน 30 วินาที และ NTP ซิงก์แล้ว ไม่ครบ = `ai_ready=false` ค่าจริงที่ส่งขึ้น Shadow คือ `p_rain` (อัปเดตทุก 5 วินาทีตามแพ็กเก็ต node แต่ค่าเปลี่ยนทุก 60 วินาที) ดูค่าล่าสุดด้วยคำสั่ง `ai` ซึ่งแสดง `fake=0/1`
- **หลังหมดเวลา `fake` / `fake off` (แก้ 8 ธ.ค.):** เดิม hysteresis ทำให้ `shade_advice` ค้าง true ต่อ ≥10 นาทีหลัง `fake` (ต้องมี `p < 0.15` ต่อเนื่อง 10 นาทีถึงจะออกตาก) ตอนนี้ `fake off` และการหมดเวลา fake เรียก `rainAi.begin(...)` ล้างคำแนะนำและตัวจับเวลา แล้วทำนายใหม่ทันที ถ้า p จริง < 0.31 ราวออกไปตากทันที (โหมดมือ/e-stop ยังมีลำดับความสำคัญเหนืออัตโนมัติตามเดิม) ถ้า p จริง ≥ 0.31 หรือเซนเซอร์ฝนเปียกอยู่ ก็ยังอยู่ที่ร่มตามจริง **แก้ในโค้ดแล้ว ยังไม่ได้ยืนยันบนบอร์ด** ส่วนการใช้งานปกติ (ไม่ใช่ fake) hysteresis 10 นาทีทำงานตามเดิม
- ข้อมูลช่วงที่ `ai_test = true` **ไม่ใช่ผลจริง** ต้องตัดออกจากการคำนวณ metric ของ AI และ `rack_pos` ช่วงนั้น และถ้าใช้ในเดโมต้องบอกตรง ๆ ว่าเป็นการจำลอง (replay)

**สถานะการทำเดโม AI (7 ธ.ค.):** ฝั่งเฟิร์มแวร์ขยาย `fake` ให้ป้อน `t` และ `hour` แล้วและทดสอบผ่าน (`fake rh=90 hour=16:30` → p = 89%) ใช้คำสั่งนี้เป็นเดโมได้เลย แต่ต้องบอกในรายงานว่าเป็นการจำลองไม่ใช่ฝนจริง

**ฝั่งเว็บที่ต้องแก้ (✅ ทำแล้ว)**
- ✅ `lib/types.ts` เพิ่ม `ai_ready`, `ai_test`, `ai_us`, `shade_advice`
- ✅ `app/page.tsx` เปลี่ยนเกณฑ์แถบโอกาสฝนจาก 0.6/0.3 เป็น `const RAIN_HIGH = 0.31;` และ `const RAIN_LOW = 0.15;` พร้อมเปลี่ยนคอมเมนต์เกณฑ์เป็น 15%/31%
- ✅ แสดง `p_rain` เฉพาะเมื่อ `r?.ai_ready` เป็น true
- ✅ ป้ายเตือนค่าจำลองเมื่อ `r?.ai_test` เป็น true

### 2.15 เซนเซอร์แสง (ชนิดที่ 5 ของ M1) ตัดสินใจซื้อ BH1750

**สถานะ:** ✅ ต่อและทดสอบบนบอร์ดแล้ว (~70 lux ในห้อง) ส่งฟิลด์ `lux` และเว็บแสดง `lux` แล้ว **ต่อที่ gateway ไม่ใช่ node** (node ไม่ต้องแก้และไม่ต้องอัปโหลดใหม่)

**เลือก BH1750 (โมดูล GY-302 / GY-30 หรือที่ขายเป็น BH1750FVI)** BH1750FVI เป็นชื่อรุ่นเต็มของชิปตัวเดียวกัน ใช้แทนกันได้

| เรื่อง | รายละเอียด |
|---|---|
| ข้อดี | ให้ค่าเป็น lux, ต่อ I2C ร่วมกับ BMP280 ได้ (SDA GPIO21 / SCL GPIO22) ไม่ใช้ขา ADC, โค้ดสั้น |
| address | 0x23 (ADDR ลอย/ต่อ GND) หรือ 0x5C (ต่อ ADDR เข้า 3V3) ไม่ชน BMP280 (0x76) |
| ไฟ | ต่อ 3V3 เสมอ (ชิปใช้ 2.4–3.6 V โมดูลส่วนใหญ่มี regulator และ pull-up มาให้) |
| ข้อจำกัด | วัด 1–65,535 lx ตามสเปกทั่วไป ความคลาดเคลื่อนราว ±20% (ตามเอกสารของโมดูล GY-302) แสงแดดจ้าอาจเต็มสเกล ซึ่งพอสำหรับการตัดสินว่า "แสงพอให้ตากไหม" |

**ต่อสาย:** VCC -> 3V3, GND -> GND, SDA -> GPIO21, SCL -> GPIO22 (เส้นเดียวกับ BMP280), ADDR ปล่อยลอย
**ตรวจ:** สแกน I2C (โค้ดในข้อ 2.12) ควรเห็น `0x23` และ `0x76`
**ติดตั้ง:** อยู่ที่ gateway ใกล้ราว ชี้ขึ้นฟ้า ได้รับแสงเท่ากับผ้า ไม่อยู่ในกล่องปิดมิดหรือที่ร่ม กันน้ำด้วยแผ่นพลาสติกใสบางหรือหลังคาเล็ก (แสงจะลดลง ให้ตั้งเกณฑ์จากค่าที่วัดจริง)
**ใช้ทำอะไร:** เงื่อนไข "แสงพอ" ในลอจิกออกไปตาก (ข้อ 4.7) และเป็นเซนเซอร์ชนิดที่ 5 ของ M1 เก็บค่า lux ตลอดวัน (เช้า/เที่ยง/เย็น/ฟ้าครึ้ม/กลางคืน) แล้วค่อยเลือกเกณฑ์

### 2.16 Servo MG996R 360° + ปุ่มสั่งบนเว็บ + BH1750 บน gateway (ใช้งานได้แล้ว 8 ธ.ค. ผลทดสอบดูข้อ 2.16.1)

**สถานะ (8 ธ.ค.):** BH1750 ต่อและทดสอบแล้ว (~70 lux ในห้อง) ส่วน servo เปลี่ยนมาใช้แบบ **360° หมุนต่อเนื่อง** ตามไฟล์สรุป `MG996R_360_Servo_Control_Summary.md` โค้ดใน gateway เขียนตามนั้น และ **ทดสอบบน gateway จริงแล้ว หมุนได้** (ผลในข้อ 2.16.1) ที่เคยสงสัยว่าโค้ดผิดหรือไฟไม่พอ สาเหตุจริงคือช่อง Vin บน breadboard ไม่จ่ายไฟ ข้อความเก่าในข้อนี้เรื่อง "ยังไม่ได้ build/รัน" และ "วินิจฉัยว่าไฟไม่พอจาก USB/Vin" เป็นประวัติการแก้ปัญหา ส่วนที่ยังไม่ได้ทำคือ ทางตัดไฟ servo ด้วยมือ/ปุ่ม e-stop จริง และการทดสอบ failure

**ขอบเขต:** servo และ BH1750 อยู่ที่ **gateway** ทั้งคู่ node ไม่ต้องแก้ ไม่ต้องอัปโหลดใหม่ และ `messages.h` ไม่เปลี่ยน ปุ่ม e-stop จริงยังไม่มี ใช้คำสั่ง `estop` ทาง Serial/เว็บแทน

**servo 360° ต่างจากแบบมุมอย่างไร:** `write()` ใช้คุมทิศทาง/ความเร็ว ไม่ใช่มุม และไม่มี feedback ตำแหน่งราวจึงรู้จาก "ตัวแปรที่จำไว้ + เวลาที่หมุน" เท่านั้น

| การกระทำ | คำสั่งที่ส่ง | เวลา | หมายเหตุ |
|---|---|---|---|
| กางออกไปตากแดด (`sun`) | `write(1)` | 820 ms | `SERVO_CMD_OPEN`, `SERVO_OPEN_MS` |
| หุบเข้าที่ร่ม (`shade`) | `write(179)` | 810 ms | `SERVO_CMD_CLOSE`, `SERVO_CLOSE_MS` |
| หยุด | `write(90)` | | `SERVO_CMD_STOP` แล้ว `detach()` ถ้า servo ค่อย ๆ ไหลตอนสั่งหยุด ให้ปรับค่านี้ |

`attach(pin, 1000, 2000)` ทำให้พัลส์จริงประมาณ 1005 µs (`write(1)`), 1500 µs (หยุด), 1994 µs (`write(179)`) เวลา 820/810 ms เป็นค่าที่วัดได้ ~90° ตอนไม่มีโหลด (8 ธ.ค.) เป็นค่าเฉพาะ servo และกลไกตัวนั้น เมื่อใส่กลไก/ผ้าจริงต้องเช็กซ้ำ (ทดสอบสลับ sun/shade กับโหลดจริงแล้วไม่พบปัญหา ข้อ 2.16.1)

**ต่อสาย (gateway)**

| อุปกรณ์ | ขา |
|---|---|
| MG996R signal (ส้ม/เหลือง) | GPIO13 (D13) |
| MG996R V+ (แดง) | **ไฟ 5 V แยก** (power bank หรืออแดปเตอร์ 5 V ≥ 2 A) ไม่ผ่านบอร์ด |
| MG996R GND (น้ำตาล) | GND ของแหล่งไฟ **และ GND ของบอร์ด (ต้องร่วมกัน)** |
| ตัวเก็บประจุ 1000 µF 16 V | คร่อม V+/GND ใกล้ servo (ขายาว = +, ขาสั้นมีแถบ = −) |
| บอร์ด gateway | ไฟจาก USB (คอมหรือ power bank) ตามปกติ |
| BH1750 VCC / GND / SDA / SCL / ADDR | 3V3 / GND / GPIO21 / GPIO22 / ลอย (ร่วมสาย I2C กับ BMP280) |

**อาการเดิมและสาเหตุ (วินิจฉัยจากอาการ ยังไม่ได้วัดแรงดัน):** เสียบ V+/GND/D13 ของ servo กับบอร์ดแล้วอัปโหลดโค้ดไม่ได้ ถอดแล้วอัปได้ สั่งแล้วโค้ดบอกว่าทำงานแต่ servo ไม่หมุน สักพักบอร์ดไม่ตอบทั้ง Serial และปุ่ม EN ต้องถอด USB รอ ~10 วินาที ไฟ LED ที่ D13 ตอน sweep ก็ไม่ติด สรุปว่า **ไฟไม่พอ**: MG996R กินกระแสเป็นแอมป์ตอนเริ่มหมุน/รับโหลด แต่ USB ของคอมให้ได้ราว 0.5 A และขา Vin ก็ดึงจาก USB เดียวกัน แรงดันตกจนบอร์ดค้าง/รีเซ็ต ไม่น่าเป็นที่ขา D13 เสีย สิ่งที่ควรเช็กเพิ่มถ้ายังไม่หมุนหลังแยกไฟ: GND ร่วมกับบอร์ดหรือยัง (ไม่ร่วม = สัญญาณไม่มีจุดอ้างอิง servo ไม่ขยับ), แรงดันที่ขั้ว servo ได้ 5 V จริงไหม, และบั๊ก ESP32Servo ด้านล่าง

**ข้อควรระวังเรื่องไฟ servo**
- ห้ามต่อ + ของแหล่งไฟเข้า Vin/3V3 หรือขาอื่นของบอร์ด บอร์ดใช้ไฟจาก USB อย่างเดียว
- อแดปเตอร์ที่เป็นหัวแจ็ค **อย่าเสียบสายจัมพ์เข้ารูแจ็ค** (หลวม ไฟตก ช็อตได้) ใช้ตัวแปลง DC jack ตัวเมียแบบมีขั้วสกรู หรือตัดปลอกสาย (ถอดปลั๊กก่อน ตรวจขั้วด้วยมัลติมิเตอร์หรือ LED + ตัวต้านทาน 220 Ω ก่อนต่อ servo)
- ตรวจให้แน่ว่าอแดปเตอร์เป็น 5 V ถ้าเป็น 9/12 V ห้ามต่อ MG996R (ทน 4.8–7.2 V)
- power bank บางรุ่นตัดไฟเองเมื่อกระแสต่ำ ถ้าบอร์ดดับเองระหว่าง field test ให้ใช้รุ่นที่มีโหมด always-on หรือใช้อแดปเตอร์แทน
- โค้ดส่งสัญญาณให้ servo เฉพาะตอนหมุนและ `detach()` หลังหยุด ไม่ส่งพัลส์ค้าง

**ลอจิกของ `act_task` / `rackDecide` (gateway)**
- ตัวแปรหลัก `rackPos` = `sun` (กางออก) / `shade` (อยู่ร่ม) / `unknown` และ `rackWant` = ตำแหน่งที่ต้องการ `act_task` หมุนเมื่อ `rackWant != rackPos` เท่านั้น (ไม่สั่งซ้ำ ไม่หมุนเลยทุกครั้ง)
- ลำดับตัดสิน: e-stop > สั่งมือ (หมดอายุ 10 นาทีแล้วกลับอัตโนมัติ) > อัตโนมัติ
- อัตโนมัติ: เซนเซอร์ฝนเปียก (`rainState`) หรือ AI แนะนำ (`aiAdvice`, ปิดได้ด้วย `RACK_USE_AI 0`) -> `shade` มิฉะนั้น `sun` เช่น ฝนติด + อยู่ `sun` -> หุบเข้าร่มแล้วอัปเดต `rackPos = shade` ทันทีที่หมุนครบ การออกไปตากต่อจากฝนใช้ hysteresis 10 นาทีของ `rain_ai.h`
- ก่อนเริ่มหมุนเขียน `unknown` ลง NVS ถ้าหมุนเสร็จจึงเขียนตำแหน่งจริง ถ้ารีบูต/e-stop กลางทาง `rackPos` เป็น `unknown` โหมดอัตโนมัติจะไม่หมุนจนกว่าจะสั่ง `sync sun|shade` (ตั้งให้ตรงของจริง) หรือสั่ง `sun`/`shade` (หมุนเต็มเวลา)
- การหมุนแต่ละครั้งสั้น (≤ ~0.75 วินาที) จึงมีการจำกัดเวลาในตัว ไม่ขับต่อเนื่อง e-stop ตัดการหมุนได้ภายใน ~5 ms
- e-stop เป็น latch จนกว่าจะสั่ง `release` ระหว่าง e-stop คำสั่ง `sun`/`shade` ถูกปฏิเสธ
- ยังไม่ได้ใส่เงื่อนไข "เข้าที่ร่มเฉพาะเมื่อมีผ้า" และ "แสงพอให้ตาก" (มีค่า `lux` แล้ว รอตั้งเกณฑ์)
- ลำดับ "สั่งมือชนะอัตโนมัติ" แปลว่าระหว่างโหมดมือ 10 นาที ถ้าสั่ง `sun` แล้วฝนตก ราวจะไม่หุบเอง (ถ้าอยากให้ฝนชนะเสมอ ต้องแก้ `rackDecide()`)

**คำสั่ง** (พิมพ์ใน Serial หรือส่งผ่าน NETPIE `@msg`)

| คำสั่ง | ความหมาย |
|---|---|
| `sun` หรือ `open` | กางออกไปตาก (โหมดมือ 10 นาที) |
| `shade` หรือ `close` | หุบเข้าที่ร่ม (โหมดมือ 10 นาที) |
| `auto` | กลับโหมดอัตโนมัติทันที |
| `estop` หรือ `stop` / `release` | หยุดทันที (latch) / ปล่อย |
| `sync sun` / `sync shade` | ตั้งตัวแปรตำแหน่งให้ตรงของจริง **โดยไม่หมุน** (Serial เท่านั้น ปุ่มเว็บยังไม่มี) |
| `jog sun 300` / `jog shade 300` | หมุนตามเวลา (50–2000 ms) ไว้ปรับเวลา ไม่เปลี่ยนตัวแปรตำแหน่ง (Serial เท่านั้น) |
| `rack` หรือ `status` | ดูสถานะ (`pos` `want` `mode` `moving` `estop` และค่ากาง/หุบที่ตั้งไว้) |

#### 2.16.1 ผลทดสอบ servo บน gateway (8 ธ.ค. จากที่ผู้ใช้แจ้ง ยังไม่ได้บันทึกตัวเลข/เวลาเป็นตาราง)

**การวัดเวลา (ตอนไม่มีโหลด)** ล็อกคอนโซลเวลา 03:12–03:17: `jog sun 820` และ `jog shade 810` ทำซ้ำหลายรอบ ได้มุมประมาณ **90° พอดี** จึงตั้ง `SERVO_OPEN_MS = 820`, `SERVO_CLOSE_MS = 810` (เดิม 740/750) คำสั่ง `jog` พิมพ์ว่า "ตัวแปรตำแหน่งไม่เปลี่ยน" ตามที่ออกแบบ

| # | ทดสอบ | ผล |
|---|---|---|
| 1 | `jog` ตอนไม่มีโหลด ปรับเวลา | ✅ หมุนได้ ~90° ที่ 820/810 ms (สาเหตุที่ก่อนหน้านี้ไม่หมุน = ช่อง Vin บน breadboard ไม่จ่ายไฟ) |
| 2 | ติดตะเกียบ + load cell แล้ว `sync sun` และสั่ง `shade` / `sun` สลับหลายรอบ | ✅ ใช้งานได้ตามคาด (ผู้ใช้แจ้งผ่านโดยรวม ยังไม่ได้จดจำนวนรอบ/ความเพี้ยนสะสม) |
| 3 | เซนเซอร์ฝน → `auto` → ราวหุบ (ใช้ทิชชู่เปียก) | ✅ หุบเข้าที่ร่มเอง ส่วนการออกไปตากหลังแห้ง + hysteresis 10 นาที ยังไม่ได้บันทึกผล |
| 4 | AI → servo: `fake -1.5 -3.0 90 27 16:30` | ✅ `shade_advice` = true ราวหุบ Discord แจ้ง ผ่านแล้ว (ค่าจำลอง ไม่ใช่ฝนจริง ต้องบอกในรายงาน) |
| 5 | `fake off` | พบว่า `shade_advice` ค้าง true อีกพัก ราวหมุนออกช้า → **แก้โค้ดแล้ว** (ข้อ 2.14, 2.9) ยังไม่ได้ยืนยันบนบอร์ด |
| 6 | e-stop กลางทาง: `shade` แล้ว `estop` ทันที → `release` → `sync` | ✅ ผ่านแล้ว `rack_pos` เป็น `estop` และตำแหน่งต้อง `sync` ใหม่ตามออกแบบ (หลักฐาน M7) |
| 7 | ตั้ง load cell ใหม่บนโครงจริง (`t`, `p`) | ✅ ตั้งเรียบร้อย (ยังไม่ได้จดตัวเลขก่อน/หลัง และค่าที่ตำแหน่ง sun กับ shade) |
| 8 | แยกน้ำออกจากอิเล็กทรอนิกส์ | ✅ ผู้ใช้จัดแล้ว ตอนเทสต์ฝนใช้ทิชชู่เปียกแตะเซนเซอร์ ไม่มีน้ำถึงบอร์ด |

**ข้อสังเกตสำหรับรายงาน:** (ก) servo เป็น open-loop ไม่มี feedback ตำแหน่ง จึงตรวจไม่ได้ว่าราวไปถึงจริงหรือติดขัด (ข) ฝนที่ใช้ทดสอบคือทิชชู่เปียก ไม่ใช่ฝนจริง (ค) ผล AI → servo มาจากค่าจำลอง (`fake`) ไม่ใช่การทำนายจากข้อมูลจริงล้วน ๆ (ง) e-stop บนเว็บพึ่ง Wi-Fi/NETPIE


**ข้อจำกัดที่ต้องบอกในรายงาน**
- ไม่มี feedback ตำแหน่ง ความคลาดเคลื่อนสะสมตามโหลด แรงเสียดทาน แรงดันไฟ และแรงเฉื่อยหลังหยุด ควรมีที่กั้น/สวิตช์ปลายทางอย่างน้อยด้านหนึ่งเพื่อ "โฮมมิ่ง" (หมุนจนชนแล้วตั้ง `sync`) และ**ตรวจไม่ได้ว่าราวติดขัดจริง** ถ้าจะตรวจต้องมีการวัดกระแสหรือ limit switch
- e-stop บนเว็บพึ่ง Wi-Fi และ NETPIE ถ้าเน็ตหลุดจะสั่งหยุดไม่ได้ ต้องมีทางตัดไฟ servo ด้วยมือ (ถอดสาย V+ หรือสวิตช์ในสาย 5 V) และ**ยังไม่ทราบว่าเกณฑ์ M7 ของวิชานับ e-stop บนเว็บไหม** ควรถามผู้สอน/TA
- ช่องทางสั่งจากเว็บ (REST `PUT /v2/device/message?topic=cmd`) ใช้งานได้แล้ว (ข้อ 2.17)
- `/api/cmd` ไม่มีการยืนยันตัวตน นอกจากตั้ง `CMD_PIN` ใน env (ถ้าเปิดใช้ ต้องให้หน้าเว็บส่ง header `x-cmd-pin` เอง)

**ขั้นตอนทดสอบ (ตามลำดับ)**
1. **ทดสอบไฟก่อน (ถอดสายสัญญาณ):** ต่อ servo กับไฟ 5 V แยก + ตัวเก็บประจุ + GND ร่วมกับบอร์ด ยังไม่เสียบสายสัญญาณ servo ต้องนิ่ง ไม่ร้อน ถ้าจะแยกว่าโค้ด/ขา D13 ปกติ ให้ต่อ LED + ตัวต้านทาน 220 Ω ที่ D13 เทียบ GND แล้วดูว่าสว่างเปลี่ยนเป็นช่วง ๆ ตอนสั่งหมุน
2. ถอดแขน/ตะเกียบออก อัปโหลด gateway พิมพ์ `rack` ดูสถานะ จากนั้น `jog sun 300` / `jog shade 300` ดูว่าหมุนถูกทิศ ถ้าทิศกลับ ให้สลับค่า `SERVO_CMD_OPEN` / `SERVO_CMD_CLOSE` แล้วปรับ `SERVO_OPEN_MS` / `SERVO_CLOSE_MS` จนหมุนได้มุมที่ต้องการ ถ้า servo ค่อย ๆ ไหลตอนหยุด ปรับ `SERVO_CMD_STOP`
3. ตั้งราวให้อยู่ตำแหน่งกางจริง แล้วพิมพ์ `sync sun` จากนั้นลอง `shade` / `sun` / `auto` / `estop` / `release` ดู log `RACK:` และดูว่าไม่หมุนซ้ำเมื่อสั่งตำแหน่งเดิม
4. ต่อ BH1750 (ทำแล้ว) พิมพ์ `scan` ต้องเห็น 0x23 และ 0x76 พิมพ์ `lux` แล้วบังแสง/ส่องไฟมือถือ ค่าต้องเปลี่ยน
5. ทดสอบช่องทางสั่ง (PowerShell ใช้ `$id` `$token` ของ gateway):
```powershell
Invoke-RestMethod -Method Put -Uri "https://api.netpie.io/v2/device/message?topic=cmd" -Headers @{Authorization="Device ${id}:${token}"} -ContentType "text/plain" -Body "shade"
```
   ใน Serial ควรเห็น `MQTT msg [@msg/cmd] shade`
6. ทดสอบเซนเซอร์ฝน: พิมพ์ `auto` แล้วหยดน้ำ -> `rain` เป็น true -> ราวหุบเข้าที่ร่ม (`RACK: sun -> shade`) แห้งแล้วออกไปตากหลัง hysteresis
7. ทดสอบ e-stop กลางทาง: สั่ง `shade` แล้วพิมพ์ `estop` ทันที -> `rack_pos` ต้องเป็น `estop` หลัง `release` ตัวแปรเป็น `unknown` ต้อง `sync` ใหม่
8. ค่อยต่อปุ่มบนเว็บ (ไฟล์ด้านล่าง) และเทสต์ e-stop/release จากเว็บ

**ทำไมไม่ใช้ไลบรารี ESP32Servo:** ทดสอบจริงแล้วกับ `madhephaestus/ESP32Servo` 6.0.0 + core 3.3.13 ได้ error `Pin 13 is already attached to LEDC` และ `PWM channel failed to configure` servo ไม่ขยับ (เป็นบั๊กเรียก `ledcAttachChannel` ซ้ำ) จึงเขียน `include/servo_pwm.h` ขับ servo ผ่าน LEDC ของ core โดยตรง (50 Hz, 14 บิต) ไม่ต้องลงไลบรารี ตรวจแล้วว่า duty ถูกต้อง (90° = 1228, 0° = 409, 180° = 2048) และ attach/detach เท่ากัน ยังไม่ได้ทดสอบกับ servo จริง (เมื่อใช้กับ servo 360° `write(1)` = ~1005 µs, `write(90)` = ~1500 µs, `write(179)` = ~1994 µs) หมายเหตุ: ไฟล์สรุป `MG996R_360_Servo_Control_Summary.md` ทดสอบด้วย ESP32Servo แล้วหมุนได้ แต่ gateway ยังใช้ `servo_pwm.h` เพื่อไม่เพิ่ม dependency และเลี่ยงบั๊กข้างต้น ถ้าจะสลับกลับไปใช้ ESP32Servo ต้องเปลี่ยนแค่ `PwmServo` เป็น `Servo` และ `attach()`

**ไฟล์ใหม่: include/servo_pwm.h** (ใช้ร่วมกันทั้ง gateway และ servotest)
```cpp
#pragma once
#include <Arduino.h>

// ขับ servo (50 Hz) ผ่าน LEDC ของ arduino-esp32 โดยตรง ไม่ใช้ไลบรารี ESP32Servo
// เหตุผล: ESP32Servo 6.0.0 + core 3.3.x เรียก ledcAttachChannel ซ้ำ ได้ error
//   "Pin 13 is already attached to LEDC" และ servo ไม่ขยับ
// ใช้งาน: PwmServo sv; sv.attach(pin, 500, 2500); sv.write(90); sv.detach();
// ก่อน write() ครั้งแรกจะไม่มีพัลส์ออกที่ขา (ขาเป็น LOW) จึงไม่กระชาก
class PwmServo {
 public:
  bool attach(int pin, int usMin = 500, int usMax = 2500) {
    if (attached_) return true;
    pin_ = pin;
    usMin_ = usMin;
    usMax_ = usMax;
    if (!ledcAttach(pin_, FREQ_HZ, RES_BITS)) {
      Serial.printf("PwmServo: ledcAttach ขา %d ล้มเหลว\n", pin_);
      return false;
    }
    attached_ = true;
    return true;
  }

  // deg = 0..180
  void write(int deg) {
    deg = constrain(deg, 0, 180);
    writeUs(usMin_ + (long)(usMax_ - usMin_) * deg / 180);
  }

  void writeUs(long us) {
    if (!attached_) return;
    us = constrain(us, usMin_, usMax_);
    uint32_t duty = (uint32_t)(((uint64_t)us * (1UL << RES_BITS)) / PERIOD_US);
    ledcWrite(pin_, duty);
  }

  // หยุดส่งสัญญาณและดึงขาลง LOW
  void detach() {
    if (!attached_) return;
    ledcDetach(pin_);
    pinMode(pin_, OUTPUT);
    digitalWrite(pin_, LOW);
    attached_ = false;
  }

  bool attached() const { return attached_; }

 private:
  static const uint32_t FREQ_HZ   = 50;
  static const uint8_t  RES_BITS  = 14;       // 16384 ระดับต่อ 20 ms ~ 1.2 us ต่อระดับ
  static const uint32_t PERIOD_US = 20000;
  int  pin_ = -1;
  int  usMin_ = 500, usMax_ = 2500;
  bool attached_ = false;
};
```

**ไฟล์เดิม: src/servotest/main.cpp** (ทดสอบ servo แบบ**มุม** ใช้กับ MG996R 360° ไม่ได้ เพราะ `write()` ของ 360° คือทิศทาง/ความเร็ว ไม่ใช่มุม เก็บไว้อ้างอิง ปัจจุบันใช้คำสั่ง `jog` ใน gateway ทดสอบแทน)
```cpp
// servotest: ทดสอบ MG996R เปล่า ๆ บนบอร์ด gateway (ยังไม่ติดกลไก/ผ้า)
// ใช้ดู 3 อย่าง: (1) บอร์ดรีเซ็ต/brownout ไหมตอน servo หมุน (2) หมุนได้ราบรื่นไหม (3) หามุม SUN/SHADE ที่ต้องการ
// คำสั่งทาง Serial Monitor (พิมพ์แล้ว Enter):
//   a <องศา>   หมุนช้า ๆ ไปมุมที่ระบุ เช่น  a 40   a 140
//   sweep      หมุนไป-กลับ 40 <-> 140 สามรอบ
//   off        หยุดส่งสัญญาณ (detach)
#include <Arduino.h>
#include "servo_pwm.h"

#define SERVO_PIN  13      // D13
#define US_MIN     500
#define US_MAX     2500
#define MIN_DEG    10
#define MAX_DEG    170
#define STEP_MS    25      // 1 องศาต่อก้าว

PwmServo sv;
bool attached = false;
int  deg = 90;             // มุมที่ "คิดว่า" servo อยู่ตอนเปิดเครื่อง (ครั้งแรกอาจกระชากไปมุมนี้ ถอดแขน/ตะเกียบออกก่อน)

void moveTo(int target) {
  target = constrain(target, MIN_DEG, MAX_DEG);
  if (!attached) {
    sv.attach(SERVO_PIN, US_MIN, US_MAX);
    sv.write(deg);
    attached = true;
    delay(300);
  }
  while (deg != target) {
    deg += (target > deg) ? 1 : -1;
    sv.write(deg);
    delay(STEP_MS);
  }
  delay(700);              // รอให้นิ่ง
  sv.detach();             // หยุดส่งสัญญาณ ไม่ให้ servo กินกระแสค้าง
  attached = false;
  Serial.printf("ถึง %d องศา\n", deg);
}

void setup() {
  Serial.begin(115200);
  delay(1000);
  Serial.println("servotest พร้อม: a <องศา> | sweep | off");
  Serial.println("ถ้าเห็น 'Brownout detector was triggered' หรือบอร์ดรีเซ็ตเองตอน servo หมุน = ไฟไม่พอ (ดูหมายเหตุเรื่องไฟ servo)");
}

void loop() {
  if (!Serial.available()) return;
  String cmd = Serial.readStringUntil('\n');
  cmd.trim();
  if (cmd.startsWith("a ")) {
    moveTo(cmd.substring(2).toInt());
  } else if (cmd == "sweep") {
    for (int i = 0; i < 3; i++) { moveTo(40); moveTo(140); }
  } else if (cmd == "off") {
    if (attached) { sv.detach(); attached = false; }
    Serial.println("หยุดส่งสัญญาณแล้ว");
  } else if (cmd.length()) {
    Serial.println("คำสั่ง: a <องศา> | sweep | off");
  }
}
```

**ไฟล์ใหม่ (เว็บ): app/api/cmd/route.ts**
```ts
import { NextResponse } from "next/server";

export const dynamic = "force-dynamic";

// ส่งคำสั่งไปที่ gateway ผ่าน NETPIE (REST: PUT /v2/device/message?topic=cmd)
// gateway subscribe "@msg/#" และอ่านเฉพาะ payload (sun | shade | auto | estop | release)
const NETPIE_MSG_URL = "https://api.netpie.io/v2/device/message";
const ALLOWED = new Set(["sun", "shade", "auto", "estop", "release"]);

export async function POST(req: Request) {
  const id = process.env.NETPIE_CLIENT_ID;
  const token = process.env.NETPIE_TOKEN;
  if (!id || !token) {
    return NextResponse.json(
      { error: "ยังไม่ได้ตั้ง NETPIE_CLIENT_ID / NETPIE_TOKEN ใน .env.local" },
      { status: 500 },
    );
  }

  // ถ้าจะ deploy ขึ้น Vercel ให้ตั้ง CMD_PIN ใน env เพื่อไม่ให้ใครก็ได้สั่งราวได้
  const pin = process.env.CMD_PIN;
  if (pin && req.headers.get("x-cmd-pin") !== pin) {
    return NextResponse.json({ error: "unauthorized" }, { status: 401 });
  }

  let cmd = "";
  try {
    const body = (await req.json()) as { cmd?: unknown };
    cmd = typeof body.cmd === "string" ? body.cmd : "";
  } catch {
    return NextResponse.json({ error: "body ต้องเป็น JSON" }, { status: 400 });
  }
  if (!ALLOWED.has(cmd)) {
    return NextResponse.json({ error: "คำสั่งไม่ถูกต้อง" }, { status: 400 });
  }

  try {
    const res = await fetch(`${NETPIE_MSG_URL}?topic=cmd`, {
      method: "PUT",
      headers: {
        Authorization: `Device ${id}:${token}`,
        "Content-Type": "text/plain",
      },
      body: cmd,
      cache: "no-store",
    });
    if (!res.ok) {
      return NextResponse.json(
        { error: `NETPIE ตอบ ${res.status}` },
        { status: 502 },
      );
    }
    return NextResponse.json({ ok: true, cmd });
  } catch {
    return NextResponse.json({ error: "เชื่อมต่อ NETPIE ไม่ได้" }, { status: 502 });
  }
}
```

**ไฟล์ใหม่ (เว็บ): components/RackControls.tsx**
```tsx
"use client";

import { useState } from "react";

type Cmd = "sun" | "shade" | "auto" | "estop" | "release";

type Props = {
  rackPos?: string;   // sun | shade | moving | estop | unknown (จาก Shadow: rack_pos)
  rackMode?: string;  // auto | manual | estop (จาก Shadow: rack_mode)
};

const BUTTONS: { cmd: Cmd; label: string }[] = [
  { cmd: "sun", label: "ออกไปตาก" },
  { cmd: "shade", label: "เข้าที่ร่ม" },
  { cmd: "auto", label: "อัตโนมัติ" },
  { cmd: "release", label: "ปล่อย e-stop" },
];

export default function RackControls({ rackPos, rackMode }: Props) {
  const [busy, setBusy] = useState(false);
  const [msg, setMsg] = useState("");

  async function send(cmd: Cmd) {
    setBusy(true);
    setMsg("");
    try {
      const res = await fetch("/api/cmd", {
        method: "POST",
        headers: { "Content-Type": "application/json" },
        body: JSON.stringify({ cmd }),
      });
      const data = (await res.json()) as { ok?: boolean; error?: string };
      setMsg(res.ok ? `ส่งคำสั่ง ${cmd} แล้ว` : data.error ?? "ส่งไม่สำเร็จ");
    } catch {
      setMsg("ส่งไม่สำเร็จ");
    } finally {
      setBusy(false);
    }
  }

  return (
    <section style={{ display: "grid", gap: 12 }}>
      <div>
        ราว: <b>{rackPos ?? "—"}</b> · โหมด: <b>{rackMode ?? "—"}</b>
      </div>
      <div style={{ display: "flex", gap: 8, flexWrap: "wrap" }}>
        {BUTTONS.map((b) => (
          <button key={b.cmd} disabled={busy} onClick={() => send(b.cmd)}>
            {b.label}
          </button>
        ))}
        <button
          disabled={busy}
          onClick={() => send("estop")}
          style={{ background: "#c62828", color: "#fff", fontWeight: 700 }}
        >
          E-STOP
        </button>
      </div>
      {msg && <small>{msg}</small>}
    </section>
  );
}
```

### 2.17 คอนโซลสั่งงานระยะไกล: สั่งได้ทั้ง gateway และ node โดยไม่ต่อคอม (ใช้งานได้แล้ว)

**เป้าหมาย:** ตอนนี้บอร์ดต่อ power bank ไม่ได้ต่อคอม จึงต้องสั่งคำสั่งแบบที่เคยพิมพ์ใน Serial Monitor ได้จากที่อื่น (เช่น `t`, `p`, `r`, `s`, `info` ของ node และ `sun`, `shade`, `jog`, `fake` ของ gateway) และเห็นผลลัพธ์กลับมา โค้ดชุดนี้สร้างด้วย Claude (ต้องประกาศในรายงาน) แล้วผู้ใช้ทดสอบเองว่าใช้งานได้

```
เว็บ (คอนโซล) --POST /api/cmd--> NETPIE @msg/cmd  --> gateway  (รันคำสั่งเอง)
                                 NETPIE @msg/node --> gateway --ESP-NOW--> node (รันคำสั่ง)
ผลลัพธ์: node --ESP-NOW--> gateway --> Shadow (reply_id, reply_from, reply_cmd, reply) --> เว็บ
```

**หลักการ:** `include/remote_console.h` ห่อ `Serial` จริง (ยังพิมพ์ออก USB ตามเดิม) แล้วดักเก็บทุกบรรทัดที่ `Serial.printf/println` พิมพ์ระหว่างรันคำสั่ง ส่งกลับขึ้นเว็บ ท้ายไฟล์มี `#define Serial Console` จึงไม่ต้องแก้ `Serial.printf` เดิมสักจุด (ต้อง include เป็นไฟล์สุดท้าย) ทั้ง gateway และ node แยกเป็นฟังก์ชันรันคำสั่งตัวเดียว ใช้ร่วมกันทั้งทาง Serial และทางระยะไกล คำสั่งเดิมทั้งหมดใช้ได้เหมือนเดิม

| ไฟล์ | ทำอะไร |
|---|---|
| `include/messages.h` | `Msg` เดิม (25 ไบต์ ไม่เปลี่ยน) + `CmdMsg` (71 ไบต์) / `ReplyMsg` (202 ไบต์) + `CMD_KEY` แยกจาก `Msg` ด้วยขนาดและไบต์แรก (`0xC1` / `0xC2`) |
| `include/remote_console.h` | ห่อ Serial ให้ดักข้อความได้ (บัฟเฟอร์ ~1400 ไบต์, กรองบรรทัดถี่ ๆ เช่น `BH1750 lux=` และบรรทัด JSON ด้วย `skipPrefix`) |
| `include/secrets.example.h` | เพิ่ม `CMD_KEY` (ใส่ค่าสุ่มของตัวเองใน `secrets.h` ทั้งสองบอร์ดใช้ค่าเดียวกัน) |
| `src/node/main.cpp`, `src/gateway/main.cpp` | เพิ่มรับคำสั่ง/ตอบกลับ, คำสั่งใหม่ `info` `reboot` (ทั้งสองบอร์ด) และ `help` (gateway) gateway ส่งต่อคำสั่ง node ผ่าน ESP-NOW ไปยัง MAC ของ node ล่าสุดที่ส่งข้อมูลมา |
| `web/app/api/cmd/route.ts` | รับ `{target, cmd}` ตรวจ allowlist + PIN แล้วส่งเข้า NETPIE (`topic=cmd` ของ gateway, `topic=node` ของ node) |
| `web/components/CommandConsole.tsx`, `web/app/page.tsx` | ปุ่มลัด + ช่องพิมพ์ + ล็อกคำตอบ + ปุ่ม E-STOP ที่เห็นตลอด หน้าเว็บดึง `reply_*` ทุกรอบ |

**การตั้งค่า:** `secrets.h` เพิ่ม `#define CMD_KEY 0x........UL` (ค่าสุ่มของตัวเอง) / `.env.local` ตั้ง `CMD_PIN=...` (บน Vercel **จำเป็น** ไม่งั้น API ปฏิเสธทุกคำสั่ง) / `lib/types.ts` เพิ่ม `reply?: string; reply_id?: number; reply_from?: string; reply_cmd?: string;`

**คำสั่งที่เว็บส่งได้ (allowlist ใน `route.ts`)**
- gateway: `sun open shade close auto estop stop release rack status sync sun|shade jog sun|shade <ms> scan lux ai info help reboot fake off fake <dp1h> <dp3h> [rh]`
- node: `t p r s x c<กรัม> info help reboot`
- **`route.ts` แก้แล้วและทดสอบแล้ว (7 ธ.ค.)**: เพิ่ม `discord`, `discord test` และ `fake` ที่รับ 1–5 ค่า (เรียงตำแหน่ง, ข้ามช่องด้วย `-`, ใส่ชื่อ `dp1h dp3h rh t hour`, `hour` แบบ `16:30`) และปฏิเสธคำสั่งยาวเกิน 63 ตัวอักษร (firmware รับได้ 63) ผลทดสอบผ่าน: `fake rh=90 hour=16:30` → ok, `discord` → ok, `fake rh=abc` → 400 firmware ตรวจช่วงค่าอีกชั้น (เช่น `rh` ต้อง 0–100)

**สถานะ:** ✅ ผู้ใช้ทดสอบแล้วใช้งานได้ (7 ธ.ค.) ยังไม่ได้บันทึกว่าทดสอบครบทุกคำสั่งหรือไม่ และยังไม่ได้วัด latency ของคำสั่ง (เว็บ poll ทุก 2 วินาที คาดว่าเห็นผลใน ~2–4 วินาที) ใช้ช่วย debug servo ได้โดยไม่ต้องต่อคอม (`rack`, `jog sun 300`, `jog shade 300`)

**ข้อจำกัด (ต้องเขียนในรายงาน)**
- ใช้ได้เฉพาะตอน gateway ต่อ Wi-Fi + NETPIE ได้ ถ้าเน็ตหลุด สั่งอะไรไม่ได้ รวมถึง E-STOP บนเว็บ ต้องมีสวิตช์ตัดไฟ servo ด้วยมือ (ข้อ 4.9) และยังไม่ทราบว่าเกณฑ์ M7 นับ e-stop บนเว็บไหม
- รองรับ node เดียว (gateway จำ MAC ของ node ที่ส่งข้อมูลมาล่าสุด) ถ้าเพิ่ม node ต้องเพิ่มการเลือกปลายทาง
- ความปลอดภัยระดับต้นแบบ: ESP-NOW ไม่เข้ารหัส ใช้เพียง `CMD_KEY` กันแพ็กเก็ตมั่ว ๆ ฝั่งเว็บมี PIN + allowlist (ไม่ปล่อยข้อความอิสระถึงบอร์ด)
- ผลลัพธ์ยาวสุดราว 700 ไบต์ต่อคำสั่ง (ที่เกินถูกตัด) node ตอบได้สูงสุด 4 แพ็กเก็ต
- `s` ของ node ใช้ ~10 วินาที ระหว่างนั้น node ไม่ส่งข้อมูลเซนเซอร์ (`lost` อาจเพิ่ม) ถือว่าปกติ แต่ไม่ควรสั่งระหว่างเก็บ metric
- `reboot` ของ gateway รีเซ็ตตัวนับ `lost` และ uptime ถ้าดับเกิน ~12 นาที ประวัติความกดจะนับต่อเนื่องใหม่
- power bank บางรุ่นตัดไฟอัตโนมัติเมื่อกระแสต่ำ ถ้าบอร์ดดับเองให้ใช้รุ่นที่มีโหมดกระแสต่ำ/always-on
- อัปโหลดโค้ดผ่าน Wi-Fi (OTA) เขียนโค้ดไว้แล้ว ดูข้อ 2.18 (รอบแรกยังต้องต่อสาย)

### 2.18 OTA: อัปโหลดโค้ดผ่าน Wi-Fi ทั้ง gateway และ node (อัปโหลดลงบอร์ดแล้ว ใช้ได้ตามผู้ใช้แจ้ง ยังเหลือทดสอบ OTA ผ่าน Wi-Fi)

**สถานะ (7 ธ.ค.):** เขียนโค้ดและเพิ่ม env แล้ว และ **อัปโหลดลงทั้งสองบอร์ดแล้ว ผู้ใช้แจ้งว่าใช้ได้** (gateway ขึ้นการเชื่อมต่อ ~16:54–16:57, node ~16:58–17:00) ส่วนการอัปโหลดผ่าน Wi-Fi จริง (แถว 4–5) และการเทียบ `ch=` (แถว 3) ยังไม่ได้บันทึกผล อย่านับ OTA เป็น ✅ เต็มจนกว่าจะทดสอบตามตารางท้ายข้อ ไฟล์ที่เตรียมไว้: `gateway_main_with_ota.cpp` (แทน `src/gateway/main.cpp`) และ `node_main_with_ota.cpp` (แทน `src/node/main.cpp`) แก้จากไฟล์ `main.cpp` / `main_1.cpp` ที่ผู้ใช้ส่งมา โค้ดตัวอย่างในข้อ 2.4 เป็นรุ่นก่อน OTA

**เหตุผล:** ต้องแก้ servo และใส่ Embedded depth ซ้ำหลายรอบ ไม่อยากถอด/เสียบสายและขยับกลไกทุกครั้ง ผู้ใช้ตัดสินใจอัปโหลดระหว่าง field test โดยยอมรับว่าข้อมูลจะขาดช่วงสั้น ๆ (ต้องบันทึกในข้อ 4.3 ตารางเหตุการณ์)

**สิ่งที่แก้ในโค้ด**

| บอร์ด | การแก้ |
|---|---|
| gateway | เพิ่ม `#include <ArduinoOTA.h>` + บล็อก OTA (host `drywise-gw`) + เรียก `otaTick()` ต้น `loop()` เริ่ม OTA เองเมื่อ Wi-Fi ต่อแล้ว ตอนเริ่มอัปโหลดตั้ง `rackEstop = true` เพื่อหยุด servo ก่อนเขียนแฟลช ถ้าอัปโหลดล้มเหลวคืนค่า e-stop เดิม |
| node | เพิ่ม `#include "secrets.h"` + `ArduinoOTA` ต่อ Wi-Fi ด้วย `WIFI_SSID`/`WIFI_PASS` (รอสูงสุด 10 วินาทีตอนบูต) host `drywise-node` ถ้าหลุดจะลองต่อใหม่ทุก 30 วินาทีโดยไม่บล็อก loop **peer ของ ESP-NOW เปลี่ยนเป็น `channel = 0`** (ตามช่องปัจจุบัน) เพราะต่อ hotspot ตัวเดียวกับ gateway ช่องจึงตรงกันเอง `WIFI_CH` เหลือเป็นช่องสำรองตอนต่อ Wi-Fi ไม่ได้ และคำสั่ง `info` ของ node เพิ่ม `wifi=` กับแสดง `ch=` จริง |

**ที่ต้องตั้ง**
1. `include/secrets.h` เพิ่ม `#define OTA_PASS "รหัสที่ตั้งเอง"` (ใช้ร่วมกันสองบอร์ด ห้าม commit; ถ้าลืม build จะหยุดพร้อมข้อความเตือน)
2. `platformio.ini` เพิ่มท้ายไฟล์:
```ini
[env:node_ota]
extends = env:node
upload_protocol = espota
upload_port = drywise-node.local
upload_flags = --auth=${sysenv.OTA_PASS}

[env:gateway_ota]
extends = env:gateway
upload_protocol = espota
upload_port = drywise-gw.local
upload_flags = --auth=${sysenv.OTA_PASS}
```
3. ไม่ต้องเพิ่ม `lib_deps` (`ArduinoOTA` และ `ESPmDNS` มากับ core)

**วิธีใช้ (PowerShell)**
```powershell
# รอบแรก: ผ่าน USB (env เดิม; node = COM5, gateway = COM3 ตาม platformio.ini)
pio run -e gateway -t upload
pio run -e node -t upload

# รอบถัดไป: ผ่าน Wi-Fi (ตั้งรหัสให้ตรงกับ OTA_PASS ใน secrets.h ในหน้าต่างเทอร์มินัลเดียวกัน)
$env:OTA_PASS = "รหัสที่ตั้งเอง"
pio run -e gateway_ota -t upload
pio run -e node_ota -t upload
```
สองคำสั่งหลังจะ build แล้วอัปโหลดลงบอร์ดให้เลย ไม่ต้องทำอะไรเพิ่ม **เมื่อ** (1) บอร์ดนั้นเคยลงเฟิร์มแวร์รุ่น OTA ผ่าน USB แล้ว (2) บอร์ดทั้งสองและคอมอยู่ hotspot เดียวกัน และ hotspot ไม่กัน client ถึงกัน (3) `$env:OTA_PASS` ตรงกับ `OTA_PASS` ในโค้ด (ตัวแปรนี้อยู่เฉพาะหน้าต่างเทอร์มินัลนั้น เปิดใหม่ต้องตั้งซ้ำ) (4) ไฟล์ซอร์สที่ build เป็นรุ่นที่มี OTA ถ้า `.local` หาไม่เจอบน Windows ให้ใช้ IP จากบรรทัด `OTA: พร้อม ... ip=...` ใน Serial ใส่ใน `upload_port` แทน

**ข้อจำกัดและความเสี่ยง (ใส่ในรายงาน)**
- ครั้งแรกต้องใช้ USB และการอัปโหลดทำให้บอร์ดรีบูต: `seq` ของ node และ `lost`/uptime ของ gateway เริ่มนับใหม่ (gateway รับมือ `seq` ย้อนกลับได้ แต่ PDR ต้องแยกคำนวณเป็นช่วง) ค่า baseline ของ load cell และประวัติความกดอยู่ใน NVS ไม่หาย
- `ArduinoOTA` ใช้รหัสผ่านยืนยันตัวตนเท่านั้น ไม่เข้ารหัสไฟล์ที่ส่ง (ระดับต้นแบบ เหมือน ESP-NOW ที่ไม่เข้ารหัส) ไม่นับเป็น E5
- ถ้า Flash ใกล้เต็มช่อง OTA (ราว 1.25 MB ในตารางพาร์ทิชันปกติ แต่ยังไม่เคยดูตัวเลขจริง) อัปโหลดผ่าน Wi-Fi จะล้มเหลว ให้ดู `Flash: x%` ตอน build ก่อน และถ้าเพิ่ม E5 (TLS บน MQTT) ต้องเช็กซ้ำ
- ช่วงที่ hotspot ล่ม บอร์ดที่ต่อ Wi-Fi ไม่ได้จะสแกนหาช่อง ทำให้ ESP-NOW ส่งพลาดชั่วคราว ถ้า OTA ไม่ตอบหลังสัญญาณหลุด-กลับมา ให้รีบูตบอร์ดนั้นหนึ่งครั้ง
- ระหว่างอัปโหลด OTA ไปที่ node ตัว node หยุดส่งข้อมูล (`lost` เพิ่ม) และ gateway ไม่มีการแจ้ง Discord เรื่อง OTA โดยเฉพาะ (อาจเห็น node ออฟไลน์/กลับมา)
- gateway ระหว่าง OTA จะหยุด servo ด้วย e-stop แบบชั่วคราว ถ้าอัปโหลดสำเร็จบอร์ดรีบูตและยึดตำแหน่งที่เก็บใน NVS ตามปกติ

**ดู log (Serial monitor)**

```powershell
pio device monitor -e gateway   # COM3
pio device monitor -e node      # COM5 (เปิดอีกหน้าต่างเทอร์มินัล ดูสองบอร์ดพร้อมกันได้)
```
- ต้องเสียบ USB กับคอม ออกจาก monitor ด้วย Ctrl+C พิมพ์คำสั่งแล้วกด Enter (ตั้ง `send_on_enter` ไว้แล้ว)
- พอร์ต COM เปิดได้ทีละโปรแกรม ถ้าจะอัปโหลดผ่าน USB ให้ปิด monitor ก่อน หรือใช้ `pio run -e gateway -t upload -t monitor` ให้เปิด monitor ต่อทันที
- **อัปโหลดผ่าน OTA ได้ขณะเปิด USB monitor ค้างไว้** (USB ใช้ดู log และจ่ายไฟ) จะเห็นบรรทัด `OTA: เริ่มอัปโหลด` / `OTA: เสร็จ` และข้อความบูตใหม่
- Serial ผ่าน Wi-Fi ไม่มี ถ้าไม่ต่อคอมให้ใช้คอนโซลเว็บ (ข้อ 2.17) เช่น `info` `rack` ซึ่งเห็นได้เฉพาะผลลัพธ์ของคำสั่ง ไม่เห็นล็อกตอนบูตหรือข้อความ OTA
- ถ้าต้องการ IP ของบอร์ดตอนไม่ได้ต่อคอม ดูจากรายชื่ออุปกรณ์ที่ต่ออยู่ในหน้าตั้งค่า hotspot ของมือถือ

**ตารางทดสอบ (กรอกผลจริง)**

| # | ทดสอบ | ผลที่ควรเห็น | สถานะ |
|---|---|---|---|
| 1 | ใส่ `OTA_PASS` + env ใหม่ + วางไฟล์ซอร์ส แล้ว `pio run -e gateway` และ `-e node` | build ผ่าน และจด `Flash: x%` ของทั้งสอง | ✅ อัปโหลดได้ (ผู้ใช้แจ้ง) ยังไม่ได้จดตัวเลข `Flash: x%` |
| 2 | อัปโหลดผ่าน USB ทั้งสองบอร์ด (จดเวลาลงข้อ 4.3) | gateway: `OTA: พร้อม host=drywise-gw.local ip=...` / node: `WiFi OK ch=...` แล้ว `OTA: พร้อม` | ✅ ผู้ใช้แจ้งว่าใช้ได้: gateway ~16:54–16:57, node ~16:58–17:00 (7 ธ.ค.) |
| 3 | สั่ง `info` ทั้งสองบอร์ด (ผ่านคอนโซลเว็บได้) | `wifi=1` และ `ch=` ของ node ตรงกับ gateway ข้อมูล node ยังเข้า gateway ต่อเนื่อง | ☐ |
| 4 | `pio run -e gateway_ota -t upload` โดยแก้ข้อความ Serial หนึ่งบรรทัด | อัปโหลดสำเร็จ บอร์ดรีบูตและขึ้นข้อความใหม่ | ☐ |
| 5 | `pio run -e node_ota -t upload` เช่นเดียวกัน | อัปโหลดสำเร็จ node กลับมาส่งข้อมูล | ☐ |
| 6 | (ไม่บังคับ) สลับ hotspot/เปิดปิด hotspot แล้วดู `ch=` | node ตามช่องใหม่เองโดยไม่ต้องแฟลช | ☐ |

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
- สไลด์นำเสนอ (✅ ทำแล้ว เหลือเติมผลล่าสุด)
- รายงาน PDF ≤10 หน้า (ไม่นับปก สารบัญ คำนำ เอกสารอ้างอิง ภาคผนวก) ภาษาไทยหรืออังกฤษ (✅ ร่างแล้ว เหลือเติมผลล่าสุดและ export PDF)
- วิดีโอ 3–5 นาที อัปโหลด YouTube/Facebook/TikTok แล้วส่งลิงก์ (☐)
- โค้ด (ไฟล์ archive) + ลิงก์ Git repo ที่เปิดจากอินเทอร์เน็ตได้ ห้าม commit รหัส Wi-Fi / API key / token (✅ ตรวจ M8 แล้ว เหลือ push โค้ดล่าสุด)
- Peer evaluation (ทุกคนส่งแยก) (✅)
- ในรายงานต้องประกาศการใช้ AI tools และอ้างอิงโค้ด/ไลบรารีที่ใช้

---

## 4. สิ่งที่ต้องทำต่อ

### 4.1 ของที่ต้องใช้เพิ่ม (BOM ที่เหลือ)

มีแล้ว: ESP32 ×2, DHT22, เซนเซอร์ฝน, Load cell 1 kg + HX711, BMP280, BH1750

| อุปกรณ์ | จำนวน | ใช้ทำอะไร | หมายเหตุ |
|---|---|---|---|
| สายจั๊มเปอร์, breadboard 2 อัน, สาย USB ที่ส่งข้อมูลได้ | ตามต้องการ | ต่อวงจร | |
| ตาชั่งดิจิทัลครัว | 1 | เก็บ metric ความแม่นยำ (ไม่บังคับแล้ว สำหรับตรวจ มี/ไม่มีผ้า) | |
| สเปรย์ขวดเล็ก + ถาดรองน้ำ | 1 | จำลองฝนที่เซนเซอร์ฝน | |
| ผ้าทดสอบ (ผ้าเช็ดหน้าผืนเล็ก ทนกว่าทิชชู่) | หลายชิ้น | ตรวจ มี/ไม่มีผ้า | |

ของในส่วนกลไก/servo **พักไว้เป็นตัวเลือก** (ข้อ 4.10, 4.11): servo MG996R (แบบ 360°), แหล่งไฟ servo แยก (power bank / อแดปเตอร์ 5 V ≥ 2 A + ตัวแปลง DC jack แบบขั้วสกรู), ตัวเก็บประจุ 1000 µF 16 V (ไม่บังคับแต่ควรมี), ปุ่มกด e-stop, แผ่นฐาน, น็อต/สกรู, เทปกาว/กาว, เคเบิลไทร์, ตะเกียบ, หลังคาจำลองที่ร่ม

ตัดออกจากรายการแล้ว: adapter 5 V 3 A (ไม่จำเป็นสำหรับโหลดเบา), relay KY-019 (ใช้แทน servo/e-stop ไม่ได้), turntable bearing (เพิ่มทีหลังถ้าตะเกียบแกว่ง)

ทางเลือก: กล่องกันน้ำ IP65 ×2 (ถ้าทำ field test กลางแจ้ง), ESP32 + HX711 สำรอง, node ตัวที่สอง (ดูข้อ 4.5)

ซอฟต์แวร์/บริการที่ต้องเพิ่ม: Discord server + webhook (✅), Python (scikit-learn/TensorFlow) สำหรับเทรนโมเดล (✅), (ทางเลือก) บัญชี Vercel (ตัดทิ้ง)

### 4.2 งานที่เหลือ เรียงตามความสำคัญ

**P0: ขาดแล้วโดนหักหรือเสียคะแนนก้อนใหญ่**

| # | งาน | เกี่ยวกับ | หมายเหตุ |
|---|---|---|---|
| 1 | Actuator (servo หรือทางเลือกอื่น) + โค้ดควบคุม + e-stop + timeout | M2, M4, M7 | ✅ servo หมุนบน gateway, ติดตะเกียบ + load cell แล้ว, ฝน/AI(fake)/e-stop ทดสอบผ่าน (ข้อ 2.16.1) เหลือทางตัดไฟมือ/ปุ่ม e-stop จริง + failure test |
| 2 | Discord webhook + `notify_task` | M6 | ✅ ใช้งานได้ครบทุกประเภท (ข้อ 2.10) |
| 3 | เซนเซอร์แสง (BH1750) + ส่งฟิลด์ `lux` | M1 | ✅ ทำแล้ว ต่อ/ทดสอบแล้ว (~70 lux ในห้อง) เว็บแสดง `lux` แล้ว (ข้อ 2.15) |
| 4 | Git: ทุกคน commit, ตรวจ `.gitignore` ไม่มี secrets | M8 | ✅ ตรวจแล้ว (เหลือ push โค้ดล่าสุดหลังแก้ servo) |
| 5 | Field test ต่อเนื่อง ≥24 ชม. | Field Testing | ✅ ทำเสร็จแล้วและดึงข้อมูลมาแล้ว (8 ธ.ค.) |
| 6 | รายงาน ≤10 หน้า, สไลด์, วิดีโอ 3–5 นาที, peer evaluation, จองคิว | ส่งงาน/นำเสนอ | ◐ ✅ จองคิวแล้ว, ✅ peer eval แล้ว, ✅ ร่างรายงานแล้ว, ✅ ทำสไลด์แล้ว — เหลือถ่ายวิดีโอ 3–5 นาที และเติมผลจริงลงรายงาน/สไลด์ให้จบ |

**P1: ได้คะแนนเพิ่มชัดเจน**

| # | งาน | หมายเหตุ |
|---|---|---|
| 7 | Metrics ≥3 อย่างด้วยข้อมูลจริง | ✅ ครบ 3 อย่างแล้ว (AI + PDR + Uptime/Availability) เก็บ latency/ความแม่นยำเซนเซอร์เพิ่มได้ถ้ามีเวลา (ข้อ 6) |
| 8 | ทดสอบ failure ตามเอกสารข้อ 6 | ◐ ✅ Wi-Fi หลุดแล้วกลับ, ✅ ถอดเซนเซอร์, ✅ ไฟดับแล้วเปิดใหม่ (ผลข้อ 4.3.1) ☐ servo ติดขัด (open-loop ตรวจไม่ได้) |
| 9 | แก้ฝั่งเว็บ (types, เกณฑ์ 0.31/0.15, ai_ready) และเพิ่ม `p_rain` ใน Schema | ✅ ทำแล้ว (ข้อ 2.14) |
| 10 | Replay ข้อมูลฝนจริงสำหรับเดโมของ AI | ✅ ใช้ `fake rh=90 hour=16:30` ได้แล้ว (ข้อ 2.14) |
| 11 | Embedded depth ให้ได้หลายข้อ: ISR ฝน/e-stop (E2), แยก FreeRTOS tasks (E1), MQTT TLS พอร์ต 1884 (E5) | ☐ ตอนนี้ได้ E7 เป็นหลัก ที่เหลือทำเฉพาะถ้าเหลือเวลาหลังแก้ servo ผ่าน |

**P2: ถ้ามีเวลา:** ตั้งเกณฑ์ตรวจผ้าใหม่หลังขึ้นโครง (ข้อ 2.11), heartbeat ของ gateway, ACK/retry (E4), node ตัวที่สอง (ข้อ 4.5), Deploy Vercel (ข้อ 2.7)

### 4.3 งานที่เหลือ เรียงจากง่ายไปยาก (อัปเดต อังคาร 8 ธ.ค.)

**บริบท:** ส่งงานอังคาร 8 ธ.ค. 23:59 (grace ถึง 06:00 วันที่ 9 แล้วหัก −5 คะแนน/วัน) นำเสนอวันเดียวกัน field test เสร็จสิ้นและดึงข้อมูลมาแล้ว

**บันทึกเหตุการณ์ระหว่าง field test (ใช้เขียนรายงาน ตรวจเวลาจริงกับข้อมูลของตัวเองอีกที เวลาด้านล่างอ่านจากข้อความ Discord):**

| เวลา (7 ธ.ค.) | เหตุการณ์ | ผลต่อ field test |
|---|---|---|
| ~09:23 | อัปโหลดโค้ด Discord ลง gateway → gateway รีบูต (Discord ขึ้นสาเหตุ "เสียบไฟ/เปิดเครื่อง") | node ยังทำงานต่อ ผู้ใช้แจ้งว่าข้อมูลยังต่อเนื่อง แต่ gateway หยุดไปช่วงอัปโหลด/รีบูต ให้ดูช่องว่างของ `seq` และเวลาในข้อมูลที่ดึงจาก NETPIE เพื่อรายงานเวลาที่ขาดจริง ตัวนับ `lost` และ uptime ของ gateway เริ่มนับใหม่จากจุดนี้ ประวัติความกดใน NVS ยังอยู่ (ขาดไม่เกิน 12 นาที) |
| ~09:31–~09:47 | ค่าจำลอง AI (`fake rh=90 hour=16:30`) นาน 15 นาที ราวสั่งเข้าที่ร่ม | `ai_test = true` ช่วงนี้ ห้ามนับ `p_rain` และ `rack_pos` เป็นผลจริง และราวอาจค้างที่ร่มต่ออีก ≥10 นาทีตาม hysteresis |
| 7 ธ.ค. ~16:54–16:57 (gateway), ~16:58–17:00 (node) | อัปโหลดเฟิร์มแวร์รุ่น OTA รอบแรกผ่าน USB ทั้ง gateway และ node (ข้อ 2.18) ผู้ใช้ตัดสินใจอัปโหลดระหว่าง field test | gateway และ node รีบูต `seq` ของ node และ `lost`/uptime ของ gateway เริ่มนับใหม่ ข้อมูลขาดตามเวลาที่อัปโหลด ใส่ `--event` ของ `fetch_fieldtest.py` สองรายการ คือ 16:54 gateway และ 16:58 node และแยกช่วงนี้ออกจากความล้มเหลวของระบบ |

**ระดับ 1: ง่าย (ทำเสร็จครบแล้ว)**

| # | งาน | เกี่ยวกับ | หมายเหตุ |
|---|---|---|---|
| 1 | ✅ จองคิวนำเสนอใน booking sheet | นำเสนอ | **ทำแล้ว** |
| 2 | ✅ ตรวจ Git/secrets | M8 | **ทำแล้ว** ตรวจ `.gitignore`/secrets และให้ทุกคนมี commit แล้ว |
| 3 | ✅ เว็บ: `lib/types.ts` + `page.tsx` | ข้อ 2.14 / 2.17 | **ทำแล้ว** `types.ts`, แสดง `p_rain` เฉพาะตอน `ai_ready`, เปลี่ยนคอมเมนต์เกณฑ์เป็น 15%/31% |
| 4 | ✅ Peer evaluation (ทุกคนส่งแยกคนละฉบับ) | ส่งงาน | **ทำแล้ว** |
| 5 | ✅ สคริปต์ดึงข้อมูล field test | Metrics | **ทำแล้ว** `tools/fetch_fieldtest.py` รันดึงข้อมูลจริงแล้ว |

**ระดับ 2: ปานกลาง**

| # | งาน | เกี่ยวกับ | หมายเหตุ |
|---|---|---|---|
| 6 | ✅ ร่างรายงาน ≤10 หน้า | ส่งงาน | **ร่างแล้ว** — เหลือเติมผลจริงจาก field test (`report.md`), ผล servo, และผล failure test แล้ว export PDF |
| 7 | ✅ ดึงข้อมูล field test 24 ชม. | Metrics, Field Testing | **ทำแล้ว** |
| 8 | ✅ Metrics ≥3 อย่างด้วยข้อมูลจริง | Metrics | **ครบ 3 อย่างแล้ว** (PDR + Uptime/Availability + AI precision/recall) — เก็บเสริม (DHT22 เทียบอ้างอิง, ตรวจผ้า 20 ครั้ง, เซนเซอร์ฝน 10 ครั้ง, latency) ได้ถ้ามีเวลา |
| 9 | ✅ สไลด์นำเสนอ 10 นาที (รวมเดโมสด) | นำเสนอ | **ทำแล้ว** — เหลือเติมผล servo/failure ล่าสุดและซ้อมพูด |
| 10 | ◐ **ทดสอบ failure (จดขั้นตอน + ผล)** | Test plan | ✅ ทำแล้ว 3 จาก 4 (Wi-Fi หลุด, ถอดเซนเซอร์, ไฟดับ) ผลในข้อ 4.3.1 เหลือ servo ติดขัด (ข้อจำกัดของ open-loop) |

**ระดับ 3: ค่อนข้างยาก**

| # | งาน | เกี่ยวกับ | หมายเหตุ |
|---|---|---|---|
| 11 | ✅ **Discord (M6): ใช้งานได้ครบทุกประเภท** | M6 | ✅ เริ่มทำงาน, AI, ราวเข้าที่ร่ม/ออกไปตาก, e-stop/release, `discord test` ผ่าน (8 ธ.ค.) เหลือเก็บภาพหน้าจอเป็นหลักฐานในรายงาน |
| 12 | ✅ Replay ของ AI สำหรับเดโม | ข้อ 2.14 | **ใช้ได้แล้ว** `fake rh=90 hour=16:30` สั่งจากเว็บ → p = 89% → Discord แจ้ง → ราวสั่งเข้าที่ร่ม |

**ระดับ 4: ยากและเสี่ยงที่สุด (เส้นทางวิกฤต — งานหลักที่เหลือตอนนี้)**

| # | งาน | เกี่ยวกับ | หมายเหตุ |
|---|---|---|---|
| 13 | ✅ ปิดลูปฝน/AI → servo + e-stop/timeout | M2, M4, M7 | **ทำแล้ว (8 ธ.ค.)** ฝน (ทิชชู่เปียก) → หุบ, `fake` (AI) → หุบ + Discord, e-stop กลางทาง → `estop` / `sync` ผ่านทั้งหมด (ข้อ 2.16.1) เหลือแค่ยืนยันการออกตากหลังฝนแห้ง (hysteresis 10 นาที) และ `fake off` หลังแก้โค้ด |
| 14 | ✅ **แก้ servo ที่ไม่หมุน** | M2, M4, M7 | **แก้แล้ว (8 ธ.ค.)** สาเหตุ: ช่อง Vin ที่ขอบ breadboard ไม่จ่ายไฟ (ไม่ใช่โค้ด ไม่ใช่ `servo_pwm.h`) หลังเปลี่ยนช่อง `jog sun 820` / `jog shade 810` หมุน ~90° ตั้งเวลาใหม่ในโค้ดแล้ว ไม่ต้องสลับไปใช้ ESP32Servo |
| 15 | ◐ กลไกราวแบบเล็กที่สุด + ทางตัดไฟ servo (และปุ่ม e-stop จริงถ้ามีเวลา) | M7 | ✅ ตะเกียบ + load cell ติดกับแขน servo แล้ว และแยกน้ำจากอิเล็กทรอนิกส์แล้ว **ยังเหลือ:** ทางตัดไฟ servo ด้วยมือ (ถอดสาย V+ ได้ หรือต่อปุ่มที่มีอยู่เป็น e-stop ที่ GPIO26 ตั้ง `ESTOP_BTN_PIN 26`) และถามผู้สอนว่า M7 นับ e-stop บนเว็บไหม |
| 16 | ☐ วิดีโอ 3–5 นาที | ส่งงาน | พึ่งลำดับ 11, 13, 14 ถ้า servo ไม่ทัน ถ่ายส่วนที่ทำงานจริงและบอกตรง ๆ ในวิดีโอ/รายงาน |
| 17 | ☐ Embedded depth เพิ่ม (E2 ISR ฝน/e-stop เป็นข้อที่ง่ายสุด, E1 แยก tasks, E5 TLS) | Embedded Depth | ทำเฉพาะถ้าเหลือเวลาหลังลำดับ 14–16 เสร็จ เสี่ยงกระทบ servo |

### 4.3.1 สิ่งที่เหลือ ณ ตอนนี้ (หลัง servo + ปิดลูปผ่านแล้ว 8 ธ.ค.)

| ลำดับ | งาน | หมายเหตุ |
|---|---|---|
| A | ✅ อัปโหลด `main.cpp` ล่าสุด (820/810 ms + แก้ `fake off`) แล้วทดสอบ | **ผ่านแล้ว (8 ธ.ค.)** ทำงานปกติครบ |
| B | ✅ ยืนยันฝนแห้ง → ราวออกไปตากหลัง hysteresis 10 นาที (โหมด `auto`) | **ผ่านแล้ว (8 ธ.ค.)** ทำงานปกติครบ |
| C | ◐ ทดสอบ failure (ข้อ 10) | **ทำแล้ว 3 จาก 4** ดูตารางผลด้านล่าง เหลือ servo ติดขัด (open-loop ตรวจติดขัดไม่ได้ ให้จดเป็นข้อจำกัดและโชว์ e-stop แทน) |
| D | ✅ Discord ครบทุกประเภท | **ผ่านแล้ว (8 ธ.ค.)** ดูรายการข้อความด้านล่าง เหลือเก็บภาพหน้าจอเป็นหลักฐานในรายงาน และ (ไม่บังคับ) ดู stack/`maxblk` |
| E | ✅ ตรวจผ้า (load cell บนโครงจริง) | **ผ่านแล้ว (8 ธ.ค.)** วัดได้ว่ามีผ้า/ไม่มีผ้า ยังไม่ได้จดจำนวนครั้งที่ถูก/ผิด (ถ้าเคยนับ 20 ครั้ง ให้เติมเป็นตัวเลข metric ในรายงาน) |
| F | ✅ ทางตัดไฟ servo ด้วยมือ | **มีทางเดียว: ถอดสายจัมพ์ V+ ของ servo** (ไม่มีสวิตช์/ปุ่ม) ต้องเขียนในรายงานตรง ๆ และยังเหลือถามผู้สอนว่า M7 นับ e-stop บนเว็บไหม |
| G | ☐ วิดีโอ 3–5 นาที | ถ่ายตามโครงข้อ 3: ฝน (ทิชชู่) → servo หุบ → Discord → dashboard, AI `fake` (บอกว่าเป็นการจำลอง), e-stop |
| H | ☐ เติมผลลงรายงาน/สไลด์ | ผล servo (ข้อ 2.16.1), `report.md` ของ field test, ผลทดสอบ failure, ข้อจำกัด (open-loop, ทิชชู่แทนฝนจริง, fake = จำลอง, e-stop เว็บพึ่ง Wi-Fi, `setInsecure()` ของ Discord, OTA ไม่เข้ารหัส), ประกาศ AI tools (Claude), อ้างอิง Open-Meteo/ไลบรารี, สาเหตุ servo (ไฟ/breadboard) เป็นบทเรียน |
| I | ☐ Push Git + เช็ก secrets ซ้ำ + สร้าง archive โค้ด | ต้องไม่มี `secrets.h` (มี `OTA_PASS`, `CMD_KEY`, webhook), `.env.local` |
| J | ☐ ซ้อมเดโมและเตรียมก่อนนำเสนอ | `sync sun/shade` ให้ตรงของจริง, `fake off`, `auto`, เอา hotspot + วิดีโอสำรองไปเอง, ปิด `LUX_DEBUG`/`AI_DEBUG` ถ้าอยากให้ล็อกคอนโซลอ่านง่าย |
| K | ☐ บันทึกตารางทดสอบ OTA ข้อ 3–6 (ข้อ 2.18) | ถ้าอัปโหลดผ่าน Wi-Fi สำเร็จแล้วให้เติมผลลงตาราง |
| L | ☐ (ถ้าเหลือเวลา) Embedded depth เพิ่ม | ISR ปุ่ม e-stop (E2) ง่ายสุดถ้าต่อปุ่มแล้ว เสี่ยงกระทบ servo จึงทำหลังทุกข้อข้างบนเสร็จ |

**ผลทดสอบ failure (8 ธ.ค. ผู้ใช้แจ้ง ยังไม่ได้จดเวลาและตัวเลข)**

| ทดสอบ | ผล |
|---|---|
| Wi-Fi/hotspot หลุดแล้วกลับ | ✅ บอร์ดกลับมาทำงานปกติเอง |
| ถอดเซนเซอร์ออก | ระบบไม่ค้าง เซนเซอร์ไม่ส่งค่ามา ค่าบน dashboard **ค้างเป็นค่าเดิมก่อนถอด** (เพราะ Shadow เก็บค่าเดิมไว้ตามข้อ 2.5 gateway ไม่ส่งฟิลด์ที่เป็น NaN) เสียบกลับแล้วอ่านค่าได้ปกติ **ยังไม่ทราบว่าตรวจ `ai_ready = false` แล้วหรือไม่** (ควรเป็น false เมื่อ t/rh เก่าเกิน 30 วินาที ข้อ 2.14) |
| ไฟ gateway ดับแล้วเปิดใหม่ | ✅ บอร์ดรีบูตและกลับมาทำงานปกติ |
| servo ติดขัด | ☐ ไม่ได้ทดสอบ servo เป็น open-loop ไม่มีเซนเซอร์กระแส/limit switch ตรวจไม่ได้ว่าติดขัด หยุดได้ด้วย timeout ในตัว (หมุนครั้งละ ≤ ~0.82 วินาที) และ e-stop |

**ข้อจำกัดที่เจอจาก failure test (ใส่รายงาน):** ถ้าเซนเซอร์ตัวใดหลุด ค่าบน dashboard จะค้างเป็นค่าเก่าโดยไม่มีสัญญาณบอกว่าเก่า (มี flag ความสดเฉพาะ `dp1h_ok` / `dp3h_ok` / `ai_ready`) ปรับปรุงต่อได้โดยเพิ่ม flag/เวลาล่าสุดต่อฟิลด์หรือให้เว็บตรวจ `timestamp` ของ Shadow

**ข้อความ Discord ที่ได้รับระหว่างทดสอบ 8 ธ.ค. (เวลาตามที่ Discord แสดง 3:53 / 4:01 / 4:11 / 4:19 / 4:34)**

| ข้อความ | ยืนยันอะไร |
|---|---|
| ☀️ ราวออกไปตากแล้ว (สั่งมือ) | `NE_SUN` โหมดมือ |
| ☂️ ราวเข้าที่ร่มแล้ว / (สั่งมือ) | `NE_SHADE` |
| ☀️ ราวออกไปตากแล้ว (โหมดอัตโนมัติ: ไม่มีฝนและ AI ไม่แนะนำให้อยู่ร่มแล้ว) | `NE_SUN` อัตโนมัติ ข้อความบอกเหตุผล และยืนยันว่า `fake off` / ฝนแห้ง → ออกตากได้ |
| 🤖 AI ทำนายว่าฝนอาจตกใน 1 ชั่วโมงข้างหน้า (โอกาส 53% เกณฑ์ 31%) [ค่าจำลองเพื่อเดโม] | `NE_AI` ติดป้ายค่าจำลองถูกต้อง |
| 🟢 DryWise gateway เริ่มทำงาน (สาเหตุ: รีบูตด้วยซอฟต์แวร์ ...) | `NE_BOOT` บอกสาเหตุรีบูตได้ถูกต้อง |
| 🛑 E-STOP: ราวหยุดทันที (ตำแหน่ง: shade) / ✅ ปล่อย e-stop แล้ว | `NE_ESTOP` สั่งและปล่อย |
| 🔔 ทดสอบ Discord จาก DryWise gateway (เปิดมาแล้ว 1086 วินาที) | `discord test` |

หมายเหตุ: รายการข้อความที่ผู้ใช้ส่งมาไม่มีข้อความ "ตรวจพบฝนที่เซนเซอร์" (`NE_RAIN`) และ "node ออฟไลน์/กลับมา" (`NE_NODE_OFF/ON`) ซึ่งผู้ใช้แจ้งว่าทดสอบแล้ว ถ้าอยากใช้เป็นหลักฐานในรายงาน ให้แคปหน้าจอข้อความสองประเภทนี้เพิ่ม



**ตัดทิ้ง ไม่ทำรอบนี้:** node ตัวที่สอง, Deploy Vercel, ACK/retry (E4)

**จุดตัดสินใจ:** ถ้าแก้ servo แล้วยังไม่หมุนภายในเวลาที่ตั้งไว้ก่อนคิวนำเสนอ ให้เปลี่ยนเป็นแผนสำรองข้อ 4.9 ทันที แล้วโชว์ลอจิกผ่าน Serial/คอนโซลและ dashboard (`rack_pos` ที่เปลี่ยน) พร้อมบอกข้อจำกัดตรง ๆ

### 4.4 แผนตามวัน (ถึง 8 ธ.ค.)

| วัน | งาน |
|---|---|
| **จันทร์ 7 ธ.ค. (ทำเสร็จแล้ว)** | ✅ จองคิว, Git/secrets, เว็บ, peer evaluation, สคริปต์ดึงข้อมูล, ร่างรายงาน, ทำสไลด์, Discord + `fake` ใหม่, อัปโหลด OTA |
| **อังคาร 8 ธ.ค. ตี 1 (ทำเสร็จแล้ว)** | ✅ field test ครบ 24 ชม. และดึงข้อมูลเก็บเรียบร้อย |
| **อังคาร 8 ธ.ค. เช้า (ทำแล้วส่วนใหญ่)** | ✅ แก้ servo (14) + กลไกราว (15 ส่วนใหญ่) + ปิดลูปฝน/AI/e-stop (13) · ◐ ทดสอบ Discord ประเภทที่เหลือ (11), ทดสอบ failure (10), metrics เสริม (8) ยังไม่ได้ทำ ดูข้อ 4.3.1 |
| **อังคาร 8 ธ.ค. บ่าย–เย็น** | 3. ถ่ายวิดีโอ 3–5 นาที (16) อัปโหลดเอาลิงก์<br>4. เติมผลจริงลงรายงาน (export PDF ≤10 หน้า) และสไลด์<br>5. Push โค้ดล่าสุดขึ้น Git + เช็ก secrets ซ้ำ + สร้าง archive โค้ด<br>6. ซ้อมเดโม, นำเสนอตามคิวที่จอง (เอา hotspot และวิดีโอสำรองไปเอง), **ส่งงานครบทุกชิ้นก่อน 23:59** |

**ถ้าเวลาไม่พอ ตัดตามลำดับ:** E1/E2/E5 เพิ่ม -> metrics เสริม **ห้ามตัด:** ชุดส่งงาน (รายงาน, สไลด์, วิดีโอ, โค้ด + Git) และพยายามปิดลูป servo (M2, M4, M7) ให้ได้อย่างน้อยแบบเล็กที่สุด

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

#### สถานะและสคริปต์ใน `ml/` (รันกับข้อมูลจริงแล้ว 2 รอบ)

| ไฟล์ | หน้าที่ |
|---|---|
| `ml/fetch_openmeteo.py` | ดึงข้อมูลรายชั่วโมง (`temperature_2m`, `relative_humidity_2m`, `surface_pressure`, `precipitation`) จาก Open-Meteo Historical Weather API (`/v1/archive`) ย้อนหลัง 3 ปี เขตเวลา Asia/Bangkok บันทึกเป็น CSV |
| `ml/train_rain_model.py` | สร้างฟีเจอร์ แบ่งข้อมูลเป็นบล็อก 7 วัน สุ่มแจกเข้า train/val/test (ให้ทุกฤดูอยู่ในทุกชุด; มี `--split chrono` ถ้าอยากแบ่งตามเวลา) เทรน MLP (16, 8) เทียบ baseline เลือกเกณฑ์ ON/OFF จาก validation ตามเป้าหมาย (`--select precision` ค่าเริ่มต้น precision ≥ 0.5, หรือ `--select alarms` จำกัดชั่วโมงที่เตือนต่อวัน) จำลองลอจิกเข้า/ออกที่ร่มแยกตามฤดู ทำตาราง ablation ของฟีเจอร์ และ export `rain_model.h` + `report.md` + `metrics.json` |
| `ml/check_point.py` | ตรวจว่าโมเดลให้ p เท่าไรกับฟีเจอร์ชุดหนึ่ง (เทียบกับค่าที่บอร์ดพิมพ์) ดูผลเมื่อเปลี่ยนทีละฟีเจอร์ และเทียบกับช่วงข้อมูลที่ใช้เทรน |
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

**ผลลัพธ์ใน `ml/out/`:** `rain_model.h` (น้ำหนัก + `rain_predict()` + `RAIN_P_ON` / `RAIN_P_OFF`), `report.md` (ตารางเทียบ baseline, ผลแยกตามฤดู, จำลองลอจิกควบคุม เซนเซอร์ฝนอย่างเดียว vs เซนเซอร์ฝน + AI, ผลที่แต่ละเกณฑ์, ความสำคัญฟีเจอร์ และ ablation วางลงรายงานได้), `metrics.json`, `model.joblib`, กราฟ PR/calibration

**ผลรอบที่สอง (แบ่งแบบบล็อก 7 วัน ข้อมูลจริง 26,300 ชั่วโมง 22 พ.ย. 2023 – 21 พ.ย. 2026) ใช้ผลชุดนี้เป็นหลัก**

| ชุด | แถว | สัดส่วนฝนชั่วโมงถัดไป | ฤดูฝน (สัดส่วนฝน) | แล้ง/หนาว (สัดส่วนฝน) |
|---|---|---|---|---|
| train | 18,236 | 0.150 | 8,733 (0.252) | 9,503 (0.056) |
| val | 4,032 | 0.146 | 2,163 (0.248) | 1,869 (0.028) |
| test | 4,032 | 0.137 | 2,352 (0.204) | 1,680 (0.042) |

เกณฑ์ที่เลือกจาก validation (`--select precision`, เป้าหมาย precision ≥ 0.5): **ON = 0.31, OFF = 0.15** ที่ validation ได้ precision 0.508, recall 0.551, เตือน 3.8 ชม./วัน baseline if-else: `dp3h < −0.5` และ `rh > 60`

| ผลบนชุด test | Precision | Recall | F1 | PR-AUC | ROC-AUC |
|---|---|---|---|---|---|
| โมเดล MLP (ทุกชั่วโมง) | 0.406 | 0.519 | 0.456 | 0.390 | 0.799 |
| if-else (ทุกชั่วโมง) | 0.191 | 0.374 | 0.253 | - | - |
| persistence (ตอนนี้ตก = ชั่วโมงหน้าตก) | 0.534 | 0.535 | 0.535 | - | - |
| **โมเดล เฉพาะชั่วโมงที่ "ตอนนี้ยังไม่ตก"** (n = 3,480, ฝนเริ่มตก 256 ครั้ง) | **0.252** | **0.379** | 0.303 | 0.201 | 0.765 |
| if-else เฉพาะกลุ่มเดียวกัน | 0.097 | 0.324 | 0.149 | - | - |

สัดส่วนฝนเริ่มตกในกลุ่ม "ยังไม่ตก" = 0.074 (PR-AUC ของการเดาสุ่ม ≈ ค่านี้) จึงใช้แถวหนาเป็นตัวเลขหลักในรายงาน เพราะตัวเลขรวมถูกดันขึ้นจากชั่วโมงที่ฝนกำลังตกอยู่แล้ว

| ตามฤดู (test, ที่ ON = 0.31) | สัดส่วนฝน | Precision | Recall | เตือน (ชม./วัน) | Precision / Recall (ยังไม่ตก) |
|---|---|---|---|---|---|
| ฤดูฝน (พ.ค.–ต.ค.) | 0.204 | 0.419 | 0.548 | 6.4 | 0.260 / 0.407 |
| แล้ง/หนาว (พ.ย.–เม.ย.) | 0.042 | 0.303 | 0.324 | 1.1 | 0.191 / 0.225 |

**จำลองลอจิกควบคุมราวบนชุด test (ทั้งหมด)**

| ลอจิก | ราวอยู่ใต้ร่ม | เข้าที่ร่ม/วัน | ครอบคลุมฝนชั่วโมงหน้า | ครอบคลุมฝนที่กำลังจะเริ่มตก | ใต้ร่มแต่ชั่วโมงหน้าไม่ตก |
|---|---|---|---|---|---|
| เซนเซอร์ฝนอย่างเดียว | 13.7% | 1.53 | 53.5% | 0% | 46.6% |
| AI อย่างเดียว | 26.2% | 0.72 | 61.0% | 46.9% | 68.2% |
| เซนเซอร์ฝน + AI (ตามแผน) | 30.5% | 1.18 | 75.3% | 46.9% | 66.2% |

เพิ่ม AI ทำให้ครอบคลุมฝนชั่วโมงหน้าเพิ่มจาก 53.5% เป็น 75.3% และเริ่มป้องกันฝนที่กำลังจะมาได้ แลกกับราวอยู่ใต้ร่มนานขึ้นกว่า 2 เท่า (ผ้าแห้งช้าลง) และเตือนเกินราว 2 ใน 3 ของชั่วโมงใต้ร่ม ฤดูแล้งเตือนผิดสัดส่วนสูงกว่า (78% ของชั่วโมงใต้ร่มไม่มีฝนชั่วโมงหน้า)

**Ablation (เทรนซ้ำ 5 seed, PR-AUC เฉพาะ "ยังไม่ตก", ค่าเฉลี่ย ± SD)**

| ชุดฟีเจอร์ | PR-AUC | อ่านผล |
|---|---|---|
| ครบทุกฟีเจอร์ | 0.211 ± 0.013 | จุดอ้างอิง |
| ไม่มีความกด (dp1h, dp3h) | 0.201 ± 0.012 | ต่างกัน 0.010 ≈ 1 SD สรุปไม่ได้ว่า BMP280 ช่วย (ไม่ได้แปลว่าไม่ช่วย) |
| ไม่มีเวลาของวัน | 0.144 ± 0.035 | ลดลงชัด |
| ไม่มี DHT22 (t_c, rh) | 0.137 ± 0.045 | ลดลงชัด |
| ความกดอย่างเดียว | 0.065 ± 0.004 | ต่ำกว่าเดาสุ่ม (0.074) |
| เวลาของวันอย่างเดียว | 0.109 ± 0.038 | เล็กน้อยและแกว่ง |

ความสำคัญของฟีเจอร์ (validation): `rh` 0.288, `hour_sin` 0.283, `hour_cos` 0.275, `t_c` 0.129, `dp1h` 0.050, `dp3h` 0.039 **สรุปสำหรับรายงาน:** โมเดลได้ความสามารถส่วนใหญ่จากความชื้น อุณหภูมิ และเวลาของวัน ส่วนความกดเพิ่มให้ในระดับที่อยู่ในช่วงความผันผวน BMP280 ยังเป็นเซนเซอร์ที่นับตามเกณฑ์ M1 และข้อมูลความกดที่เก็บไว้ก็มีประโยชน์ แต่ห้ามอ้างว่ามันทำให้ทำนายฝนแม่นขึ้น

**ผลรอบแรก (แบ่งตามเวลา 28 พ.ย.) ไว้เทียบ:** ROC-AUC 0.805 (ใกล้เคียงรอบสอง จึงไม่น่ามีการรั่วของข้อมูลจากวิธีแบ่งบล็อก); ที่ ON = 0.08 recall 0.840 แต่เตือนบ่อยเกินไป (สัดส่วนฝนของ val 8% ทำให้เลือกเกณฑ์ต่ำเกินไป) จึงเปลี่ยนวิธีแบ่งและวิธีเลือกเกณฑ์

**ใส่ใน gateway:** ทำแล้ว (ข้อ 2.14) ตัวแปรหลัก: `rain_model.h` ใน `include/`, `rain_ai.h`, ชั่วโมงท้องถิ่นจาก NTP (UTC+7), ทำนายเฉพาะเมื่อ `dp1h`, `dp3h`, t/rh ครบ, ใช้ ON/OFF จาก header (0.31 / 0.15)

**ข้อจำกัดที่ต้องเขียนในรายงาน**
- ข้อมูลเทรนเป็น reanalysis ไม่ใช่เกจวัดฝน และไม่ใช่ข้อมูลจากเซนเซอร์ของเราเอง
- DHT22 บนบอร์ดมักอ่านอุณหภูมิสูง/ความชื้นต่ำกว่าอากาศจริงเล็กน้อย (domain shift) ควรเทียบกับข้อมูลที่เก็บเองใน NETPIE
- ประเมินแยกเฉพาะชั่วโมงที่ "ตอนนี้ยังไม่ตก" (กรณีที่ต้องทำนายล่วงหน้าจริง) เพราะรวมทั้งหมดจะดูดีเกินจริงจากฝนที่ตกต่อเนื่อง
- การแบ่งแบบบล็อกทำให้ train/test มาจากช่วงเวลาปะปนกัน ผลไม่ใช่การทำนายอนาคตจริง ถ้าต้องการเช็กแบบนั้น ให้รันซ้ำด้วย `--split chrono` และรายงานทั้งสองแบบ
- ช่วงทดสอบจริง (ปลาย พ.ย.–ธ.ค.) เป็นฤดูแล้ง/หนาว ให้ดูแถวฤดูแล้งในตารางแยกตามฤดู
- ตอนเดโมจำลองฝนด้วยสเปรย์ + replay และต้องบอกตรง ๆ ในรายงาน
- ตัวเลขความแม่นยำของ AI วัดบนชุด test ของข้อมูล Open-Meteo ไม่ใช่ข้อมูลที่เก็บเอง ถ้าจะให้ตรงเกณฑ์ "AI accuracy บนข้อมูลทดสอบของเราเอง" ควรเพิ่มผลจากข้อมูลจริงของเราใน NETPIE (เช่น replay)
- ค่า `ai_us` (441 µs) เป็นเวลาเรียก `rain_predict()` พร้อม sin/cos หนึ่งครั้งบน ESP32 วัดซ้ำหลายครั้งก่อนใส่รายงาน

### 4.7 ลอจิกควบคุม

ที่ทำแล้วใน `rain_ai.h` (ส่งเป็น `shade_advice`) และที่ยังต้องต่อเข้ากับ actuator

- เซนเซอร์ฝนเปียก -> อยู่ที่ร่มทันที (ไม่ผ่านโมเดล ตอนนี้ตรวจแบบ polling ทุก 500 ms ยังไม่ใช่ ISR)
- P(ฝน) ≥ `RAIN_P_ON` (0.31 จากสคริปต์เทรน) -> เข้าที่ร่มทันที
- P < `RAIN_P_OFF` (0.15) หรือไม่มีผลทำนาย ต่อเนื่อง 10 นาที -> ออกไปตาก (ไม่ใช้ "ไม่มีผ้า/แสงพอ" ตอนนี้ แสงพอจะเพิ่มเมื่อมีเซนเซอร์แสง)
- ระหว่าง OFF กับ ON -> คงสถานะเดิม
- (ยังไม่ทำ) เข้าที่ร่มเฉพาะเมื่อมีผ้าบนราว (`cloth` = true)
- e-stop: ปุ่มบนเว็บ (latch, `release` เพื่อปล่อย) เขียนแล้ว ยังไม่ได้ทดสอบ / (ยังไม่ทำ) ปุ่มจริงแบบ ISR มี hook `ESTOP_BTN_PIN` เตรียมไว้ (ตอนนี้ -1 ปิดอยู่เพราะยังไม่มีปุ่ม)
- servo 360° หมุนด้วยเวลา (กาง `write(1)` 820 ms / หุบ `write(179)` 810 ms) จำตำแหน่งในตัวแปร `rackPos` (เก็บ NVS) ไม่สั่งซ้ำถ้าอยู่ตำแหน่งนั้นแล้ว หมุนเป็นช่วงสั้นจึงมีการจำกัดเวลาในตัว e-stop ตัดการหมุนได้ เขียนแล้วใน `act_task` ยังไม่ได้ทดสอบกับ servo จริงบน gateway (ตรวจไม่ได้ว่าติดขัดจริง ดูข้อ 2.16) (M7)
- ลำดับตัดสินของราว: e-stop > สั่งมือ (หมดอายุ 10 นาที) > อัตโนมัติ (ฝนเปียกหรือ AI แนะนำ -> `shade`)

### 4.8 ฟิลด์ JSON ที่ gateway ส่งขึ้น NETPIE

| ฟิลด์ | ที่มา | สถานะ |
|---|---|---|
| `node_id`, `seq`, `lost` | node / gateway | ✅ |
| `t_c`, `rh` | DHT22 (node) | ✅ |
| `w_g` (กรัมโดยประมาณ), `cloth` | load cell (node) | ✅ |
| `rain`, `rain_raw` | เซนเซอร์ฝน (gateway) | ✅ |
| `pressure_hpa`, `bmp_t_c`, `hist_min`, `dp1h_hpa`, `dp3h_hpa`, `dp1h_ok`, `dp3h_ok` | BMP280 (gateway) | ✅ (`dp*_hpa` มีเมื่อสะสมครบเวลา) |
| `ai_ready`, `ai_test`, `p_rain`, `ai_us`, `shade_advice` | AI (gateway) | ✅ ส่งแล้ว (`p_rain` มีเมื่อ `ai_ready` เป็น true) |
| `lux` | BH1750 (gateway) | ✅ ทดสอบแล้ว (~70 lux ในห้อง) เว็บแสดงแล้ว |
| `rack_pos` (`"sun"` / `"shade"` / `"moving"` / `"estop"` / `"unknown"`) | servo | ✅ ทดสอบแล้ว (8 ธ.ค. เปลี่ยนตามการสั่ง/e-stop) |
| `rack_mode` (`"auto"` / `"manual"` / `"estop"`) | servo | ✅ ใช้งานแล้ว (e-stop ทดสอบผ่าน) |
| `reply_id`, `reply_from`, `reply_cmd`, `reply` | คอนโซลระยะไกล (ข้อ 2.17) | ✅ ใช้งานได้ (ผู้ใช้ทดสอบ) |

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
| ฮาร์ดแวร์ actuator ยังไม่เสร็จใน 3 วัน | ทำกลไกแบบเล็กที่สุดก่อน (ตะเกียบติดแขน servo, ไม่ต้องรวม load cell) ให้ปิดลูปกับเซนเซอร์ฝนก่อน แล้วค่อยต่อ AI ถ้าติดจริงให้ใช้ actuator อื่นที่นับตามเกณฑ์ (ข้อ 4.10) |
| gateway ดับระหว่าง field test | จ่ายไฟจากที่ชาร์จ/power bank ที่ไม่ถูกถอด ตรวจ `contiguous`/`hist_min` ใน Shadow ว่าไม่รีเซ็ต เตรียมวัดเวลาที่เริ่มและจบ |
| ไฟ servo ไม่พอ (อัปโหลดไม่ได้/บอร์ดค้าง/ servo ไม่หมุน — เคยเกิดเมื่อใช้ไฟจาก USB/Vin) | แยกไฟ servo: power bank/อแดปเตอร์ 5 V ≥ 2 A จ่ายตรงให้ servo + ตัวเก็บประจุ 1000 µF ใกล้ servo + **GND ร่วมกับบอร์ด** ห้ามต่อ + ของแหล่งไฟเข้าบอร์ด (ดูข้อ 2.16) |
| e-stop บนเว็บพึ่ง Wi-Fi/NETPIE ถ้าเน็ตหลุดสั่งหยุดไม่ได้ | เตรียมทางตัดไฟ servo ด้วยมือ (สวิตช์ในสาย 5 V) และติดปุ่มจริงที่ GPIO26 ถ้ามีเวลา (ตั้ง `ESTOP_BTN_PIN`) ถามผู้สอนว่า M7 นับ e-stop บนเว็บไหม |
| อัปโหลดโค้ด/รีบูต/ถอดไฟบอร์ดระหว่าง field test ทำให้ uptime และ `lost` รีเซ็ต | รอจนครบ 24 ชม. แล้วดึงข้อมูลก่อน รวมการแก้เฟิร์มแวร์ไว้อัปโหลดรอบเดียว ถ้าจำเป็นต้องขัดจังหวะ จดเวลาไว้ในรายงาน |
| servo ไม่หมุนจนใกล้เวลาส่ง | ตั้งจุดตัดสินใจตามคิวนำเสนอ (ข้อ 4.3) แล้วใช้แผนสำรอง: โชว์ลอจิกผ่าน `rack_pos`/คอนโซล + วิดีโอส่วนที่ทำงานจริง บอกข้อจำกัดตรง ๆ |
| คอนโซลระยะไกลถูกใช้โดยคนที่ไม่ได้รับอนุญาต (ถ้า deploy ขึ้น Vercel) | ตั้ง `CMD_PIN` (บังคับบน Vercel), allowlist คำสั่งใน `route.ts`, ไม่ commit `CMD_KEY`/`CMD_PIN` |
| Discord (TLS) กิน heap/ทำ heap แตกเป็นชิ้นจนบอร์ดไม่เสถียร | โค้ดข้าม TLS เองถ้าก้อน heap ว่าง < `DISCORD_MIN_HEAP` (ยังไม่เคยวัดค่านี้) เพิ่ม `maxblk` ใน `info` ตรวจหลังอัปโหลด และให้บอร์ดเดินอย่างน้อยหลายชั่วโมงก่อนเดโมจริง ถ้าไม่เสถียร ปิดการแจ้งเตือนด้วยการลบ URL ใน `secrets.h` (ระบบอื่นยังทำงานปกติ) |
| OTA อัปโหลดไม่ผ่าน (Flash เต็มช่อง OTA, hotspot กันอุปกรณ์คุยกัน, `.local` หาไม่เจอบน Windows, hotspot หลุดแล้ว OTA ไม่ตอบ) | ดู `Flash: x%` ตอน build, ใช้ IP จาก Serial แทน `.local`, รีบูตบอร์ดนั้นหนึ่งครั้งหลัง hotspot กลับมา, สำรองด้วย USB (node = COM5, gateway = COM3) (ข้อ 2.18) |

### 4.10 ตัวเลือกที่ยังไม่ตัดสินใจ (เก็บไว้ก่อน)

| เรื่อง | ตัวเลือก | หมายเหตุ |
|---|---|---|
| กลไก servo + ตะเกียบ | (ก) servo -> load cell -> ตะเกียบ (ผ้าแขวนบนตะเกียบ) หรือ (ข) servo -> ตะเกียบ -> load cell ที่ปลายตะเกียบ (แม่นกว่า ผ้าไม่ขึ้นกับจุดแขวน) | ดูข้อ 4.11 |
| ไฟ servo | ที่ชาร์จมือถือ/power bank 5 V ≥ 2 A / อแดปเตอร์ 5 V / MB102 breadboard power module / ใช้ไฟบอร์ดตรง (เสี่ยงรีเซ็ต) | **เลือกใหม่: ไฟ 5 V แยกจากบอร์ด** (power bank หรืออแดปเตอร์ 5 V ≥ 2 A) ต่อ GND ร่วม เพราะเคยลองใช้ไฟจาก USB/Vin แล้วบอร์ดค้าง (ข้อ 2.16) |
| เกณฑ์ตรวจผ้า | ตั้งใหม่หลังติดตั้งกับโครงจริง (ข้อ 2.11) | |
| Deploy Vercel | NETPIE dashboard อย่างเดียว / เว็บ localhost / เว็บบน Vercel | ตัด Deploy Vercel รอบนี้ ใช้ localhost + NETPIE Dashboard (ข้อ 2.7) |
| Node ตัวที่สอง | node จริง (3 คะแนน) / node จำลอง (2 คะแนน) | ตัดทิ้งรอบนี้ (ข้อ 4.5) |
| รัน AI บน gateway | TFLite Micro / MLP เขียน forward pass เอง | ใช้ MLP forward pass เองใน `rain_model.h` (ข้อ 4.6) |
| TLS ของ Discord | `setInsecure()` (ต้นแบบ ต้องระบุในรายงาน) / `setCACert` (ถ้าทำ E5) | ข้อ 2.10 |
| วิธีอัปโหลดโค้ด | USB / OTA ผ่าน Wi-Fi | **เลือก OTA ทั้งสองบอร์ด** (รอบแรกผ่าน USB แล้ว) ข้อ 2.18 |
| Actuator ถ้า servo ไม่ทัน | ทางเลือกอื่นที่นับเป็น actuator ตามเกณฑ์ (เช่น มอเตอร์ DC, ปั๊ม, solenoid) | ระบุไว้ในเกณฑ์ M2 |
| เซนเซอร์แสง | BH1750 (แนะนำ) / KY-018 (ที่มีอยู่) | **เลือก BH1750 ต่อที่ gateway** (ต่อและทดสอบแล้ว) ข้อ 2.15, 2.16 |
| Replay ของ AI ตอนเดโม | ป้อนฟีเจอร์ผ่านคำสั่ง `fake` / เดโมเฉพาะเซนเซอร์ฝน (หยดน้ำ) | ใช้ `fake rh=90 hour=16:30` ได้แล้ว ข้อ 2.14 |

### 4.11 แนวทาง servo ที่เคยคิดไว้ (โค้ดเขียนแล้วดูข้อ 2.16 ส่วนกลไกยังไม่ได้ทำ)

- servo MG996R แบบ 360° (เฟืองโลหะ) วางให้แกนตั้งตรงขึ้นบน ตะเกียบติดกับแขน servo กวาดในแนวระนาบ ราวมี 2 ตำแหน่ง (นอกชายคา / ใต้ที่ร่ม) ตำแหน่งกำหนดจากเวลาที่หมุน (ไม่มี feedback) ควรมีที่กั้น/สวิตช์ปลายทางเพื่อโฮมมิ่ง
- load cell แท่งอยู่ระหว่างแขน servo กับตะเกียบ (ลูกศรชี้ลง ปลายยึดฝั่ง servo ปลายอิสระฝั่งตะเกียบ) ปลายยึดต้องแข็ง (น็อต ไม่ใช่เทปนุ่ม) ปลายอิสระต้องลอย เผื่อสายหย่อน แขวนผ้าตำแหน่งเดิมทุกครั้ง
- ชั่ง/ตรวจผ้าเฉพาะตอน servo หยุดนิ่ง รอ 1–2 วินาทีหลังหมุนเสร็จ gateway เป็นคนตัดสินว่าค่าจาก node ใช้ได้ไหม
- ไฟ servo: แยกจากบอร์ด ต่อ GND ร่วมกัน ใส่ตัวเก็บประจุ 1000 µF ใกล้ servo (ขายาว = +) ห้ามจ่ายจาก USB ของแล็ปท็อปหรือขา Vin (**อัปเดต: เคยเลือกใช้ไฟจากขา Vin แต่เกิดบอร์ดค้าง/อัปโหลดไม่ได้ จึงเปลี่ยนเป็นไฟแยก ดูข้อ 2.16**); MB102 จ่ายได้จำกัด (~0.7 A) ตั้ง jumper ที่ 5 V
- โค้ด: ขับ PWM ตรงผ่าน LEDC (`include/servo_pwm.h` เลิกใช้ ESP32Servo เพราะบั๊กกับ core 3.3.x ดูข้อ 2.16) สั่งทิศทาง + เวลาแบบ servo 360° แล้ว `detach()` หลังหยุด e-stop ผ่านตัวแปร (ISR ถ้ามีปุ่ม)
- ทดสอบตามลำดับ: servo เปล่า + ไฟแยก (ดู brownout) -> ปรับเวลา/ทิศด้วย `jog` -> ติดตะเกียบ/load cell/ผ้า -> อ่านค่าตอนหยุดเทียบก่อน–หลังหมุน -> เทียบค่าที่สองตำแหน่ง
- relay ใช้แทน servo หรือ e-stop ไม่ได้ (เปิด/ปิดอย่างเดียว ไม่นับเป็น actuator เอง)

### 4.12 Embedded Depth: ตัวเลือกที่ทำได้ตอนนี้ และเหตุที่ตัด E4

**ข้อควรรู้ก่อน:** โน้ตนี้นิยามไว้แค่ E1, E2, E4, E5, E7 (E3 มีแค่ชื่อในลำดับการตัด ไม่มีคำอธิบาย) **ไม่มีรายการ E ทั้งหมดของวิชา** จึงไม่รู้ว่าข้ออื่นที่ระบบมีอยู่แล้ว (เช่น OTA, เก็บสถานะใน NVS ข้ามรีบูต, รายงานสาเหตุรีบูต, คอนโซลระยะไกล) เข้าเกณฑ์ข้อไหนหรือไม่ ให้เทียบกับเอกสารเกณฑ์ของวิชาก่อนตัดสินใจ คะแนนตามเกณฑ์ที่จดไว้: ข้อละ 2 คะแนน ข้อที่ทำได้ไม่สมบูรณ์ได้ 1 คะแนน เลือก 5 ข้อ

**สถานะ ณ 8 ธ.ค.:** E7 ✅ (2), E1 ◐, E5 ◐, E2 ☐, E4 ☐ ถ้านับ ✅ = 2 และ ◐ = 1 จะได้ราว 4 จาก 10 (ประมาณเอง ไม่ใช่เกณฑ์ทางการ ◐ ของ E5 ที่มีแค่ secrets แยกไฟล์ อาจไม่ได้คะแนน)

| ข้อ | ทำอะไร | ต้องทำเพิ่ม | ฮาร์ดแวร์ใหม่ | ความเสี่ยง | แนะนำ |
|---|---|---|---|---|---|
| **E2 Interrupt** | ISR e-stop ที่ GPIO26 (ฮุกมีแล้วใน `main.cpp`: `onEstopIsr`, `ESTOP_BTN_PIN`) | ตั้ง `ESTOP_BTN_PIN 26` แล้วอัปโหลด ใช้ **สายจัมพ์แตะ GND แทนปุ่ม** (ขาเป็น `INPUT_PULLUP` จึงไม่ลอย) ถ้าเกณฑ์ต้องการ semaphore/task notify ให้เปลี่ยน ISR จากตั้งตัวแปรเป็น `xSemaphoreGiveFromISR` ได้ ข้อความ Discord e-stop ออกเองจากเดิม เสริมได้อีกตัว: ISR จาก DO ของเซนเซอร์ฝน (GPIO25 ถ้าสาย DO ต่ออยู่และ DO เปลี่ยนค่าเมื่อทิชชู่เปียก ปรับความไวที่ตัวต้านทานปรับค่าบนโมดูล) | ไม่ต้องซื้อ | ต่ำ (ไม่แตะลอจิกหลัก) | ✅ **ทำก่อน** ราว 20–30 นาทีรวมทดสอบ |
| **E1 RTOS** | ทำให้เห็นหลักฐานว่าแยก tasks จริงและมีเหตุผลของ priority | เพิ่ม task/stack/priority/core ลงในคำสั่ง `info` (`uxTaskGetStackHighWaterMark`) และเขียนเหตุผล: `act_task` (2) สูงกว่า `notify_task` (1) เพื่อไม่ให้ TLS handshake ของ Discord ทำให้ servo ช้า ตอนนี้มี 2 tasks + 2 queue ส่วนการแยก `rx_task`/`ai_task` เพิ่มเสี่ยง race (ตัวแปร `hist[]`, `aiAdvice` ใช้ร่วมกับ `loop()` ต้องใส่ mutex) | ไม่ต้องซื้อ | ต่ำ (ถ้าแค่ `info` + เอกสาร) / กลาง-สูง (ถ้าแยก task เพิ่ม) | ✅ ทำแบบเบา ไม่แยกเพิ่มตอนนี้ |
| **E5 Security** | MQTT over TLS พอร์ต 1884 | เปลี่ยน `net` เป็น `WiFiClientSecure` + `mqtt.setServer(..., 1884)` ใช้ `setCACert` (ต้องหา root CA ของ NETPIE) หรือ `setInsecure()` (เข้ารหัสแต่ไม่ตรวจเซิร์ฟเวอร์ ต้องบอกในรายงาน อาจได้คะแนนไม่เต็ม) **ข้อควรระวัง:** TLS เก็บ heap ค้างตลอดการเชื่อมต่อ และ Discord มีเกณฑ์ข้าม TLS เมื่อ heap ต่ำ (`DISCORD_MIN_HEAP` 40000) ถ้า heap หมดจะเสียการแจ้งเตือน (M6) ต้องดู `info` (free heap) ก่อน/หลัง และเช็ก `Flash: x%` ของ OTA | ไม่ต้องซื้อ | กลาง (กระทบ M5/M6 ถ้า heap ไม่พอ) | ◐ ทำถ้า heap เหลือพอ ทดสอบนาน ๆ ก่อนเดโม ถ้าไม่เสถียรย้อนกลับ 1883 |
| **E4 Reliable comm** | ACK/retry ระหว่าง node → gateway | **เวอร์ชันเบา (ประมาณจากโน้ต ไม่ได้เห็นโค้ด node ปัจจุบัน):** node ส่งแบบ unicast ไป MAC ของ gateway แทน broadcast + `esp_now_register_send_cb` ดูสถานะ + ลองซ้ำ 2–3 ครั้งด้วย `seq` เดิม + นับ `retry` แสดงใน `info` เป็นการ ACK ระดับ MAC ไม่ต้องเปลี่ยน `messages.h` ส่วน "buffer เมื่อเน็ตหลุด" ที่ gateway ต้องเพิ่มคิวเก็บ/ส่งซ้ำ ไม่แนะนำตอนนี้ | ไม่ต้องซื้อ | กลาง (แก้ node ซึ่งอยู่ในเส้นทางข้อมูลหลัก) | ◐ ทำหลัง E2 ถ้าเวลาเหลือ ได้อย่างมากแบบไม่สมบูรณ์ |
| E7 On-device AI | ✅ มีแล้ว | วัด `ai_us` ซ้ำหลายครั้ง (ตอนนี้บันทึก 441 µs ครั้งเดียว) | – | – | เตรียมหลักฐาน |

**เหตุที่ตัด E4 (โน้ตบันทึกแค่ "ตัดทิ้ง ไม่ทำรอบนี้" และลำดับการตัด node 2 → E4 → E3 → E5 ไม่ได้เขียนเหตุผลละเอียดไว้ ที่เหลือคือข้อสรุปจากโครงสร้างงาน ไม่ใช่เหตุผลที่บันทึกไว้)**
- เป็นข้อที่ **ไปแตะเส้นทางข้อมูลหลักที่ field test กำลังเก็บอยู่** (node → gateway → NETPIE) และเวอร์ชันเต็มต้องเปลี่ยนรูปแบบแพ็กเก็ต (`messages.h`) ซึ่งโน้ตเตือนไว้ว่าถ้าสองบอร์ดไม่ตรงกัน gateway จะทิ้งแพ็กเก็ตเงียบ ๆ ข้อมูลหยุดไหล
- ส่วน "buffer เมื่อเน็ตหลุด" ต้องมีคิว/พื้นที่เก็บใน RAM หรือ NVS พร้อมเวลา และส่งย้อนหลัง ซึ่งเป็นงานใหญ่สุดของข้อนี้
- เวลาจำกัด และงานขั้นต่ำ M2, M4, M7 (servo, ปิดลูป, e-stop) ขาดแล้วโดนหัก −2 ต่อข้อ ส่วน E เป็นคะแนนเพิ่ม จึงเอา E ที่เสี่ยงน้อยกว่าก่อน (E7 ที่ทำแล้ว, E1/E2/E5)
- ผลที่ได้จริง: มี `seq` + `lost` + PDR จาก field test อยู่แล้ว ซึ่งเป็น "การตรวจจับการสูญหาย" แต่ยังไม่มี "การกู้คืน (retry)" จึงยังไม่นับเป็น E4

**ลำดับที่แนะนำ (ถ้าเหลือเวลา):** (1) ถ่ายวิดีโอหลักของระบบที่ทำงานอยู่ตอนนี้ก่อน (2) E2 ตามด้วยถ่ายคลิปสั้นแตะสายจัมพ์ e-stop (3) E1 แบบเบา (4) E5 หรือ E4 เวอร์ชันเบา เลือกอย่างใดอย่างหนึ่งเมื่อมีเวลาเหลือชัดเจนและต้องทดสอบนานพอ ก่อนส่งงานให้ push โค้ดและเช็ก secrets อีกรอบ

---

## 5. เช็กลิสต์เงื่อนไขขั้นต่ำและ Embedded Depth

| ข้อ | เป้าหมาย | สถานะ |
|---|---|---|
| M1 | เซนเซอร์ ≥5 ชนิด (node ≥2, gateway ≥2): load cell, DHT22 / ฝน, BMP280, เซนเซอร์แสง | ✅ ใช้งานได้ 5 ชนิด (load cell + DHT22 ที่ node, ฝน + BMP280 + BH1750 ที่ gateway) |
| M2 | Actuator ≥1 (เช่น servo) | ✅ servo MG996R 360° หมุนบน gateway ได้ ติดตะเกียบ + load cell แล้ว (8 ธ.ค. ข้อ 2.16.1) |
| M3 | Node -> Gateway | ✅ ESP-NOW |
| M4 | AI closed loop (ทำนายฝน -> actuator) | ✅ AI รันบน gateway → `shade_advice` → `rackDecide()` → servo หมุนราวเข้าที่ร่ม ทดสอบแล้วด้วย `fake` (ค่าจำลอง) และเซนเซอร์ฝน (ทิชชู่เปียก) ต้องบอกในรายงานตรง ๆ ว่าเป็นการจำลอง |
| M5 | Cloud + Dashboard | ✅ ขึ้น NETPIE dashboard, เว็บ Next.js และตั้ง Schema ให้เก็บข้อมูลอนุกรมเวลาแล้ว |
| M6 | Notification: Discord webhook (LINE Notify ปิดบริการแล้ว) | ✅ ใช้งานได้ครบทุกประเภทบนบอร์ดจริง (ข้อ 2.10) |
| M7 | Safety: DC เท่านั้น, timeout, e-stop, แยกน้ำจากอิเล็กทรอนิกส์, แบตมี protection | ◐ ✅ DC เท่านั้น, ✅ timeout (หมุนครั้งละ ≤ ~0.82 วินาที), ✅ e-stop บนเว็บ ทดสอบกลางทางแล้ว, ✅ แยกน้ำแล้ว **เหลือ:** ทางตัดไฟมือ/ปุ่มจริง, เช็กว่าแบตมี protection (power bank), ถามผู้สอนว่า M7 นับ e-stop บนเว็บไหม |
| M8 | Git ของทุกคน | ✅ ตรวจแล้ว |
| Scalability | `node_id` ในข้อความ (1 คะแนน) / node จำลอง (2) / node จริง 2 ตัว (3) | ✅ ระดับ 1 |

Embedded Depth เลือก 5 ข้อ (แต่ละข้อ 2 คะแนน ต้องเดโมและอธิบายได้ ข้อที่ทำได้ไม่สมบูรณ์ได้ 1 คะแนน)

| ข้อ | ทำอย่างไร | สถานะ |
|---|---|---|
| E1 RTOS | gateway แยก 4 tasks (`rx_task`, `ai_task`, `act_task`, `notify_task`) ผ่าน queue/semaphore พร้อมเหตุผลของ priority | ◐ (มี `act_task` priority 2 + `notify_task` core 0 priority 1 stack 10 KB + queue `q`/`qr` แล้ว ส่วน rx/AI/เซนเซอร์ยังอยู่ใน `loop()` ดูทางเลือกข้อ 4.12) |
| E2 Interrupt | ISR ฝน (DO) และ e-stop -> semaphore | ☐ (ตอนนี้ polling ทุก 500 ms มี hook ISR e-stop ใน `ESTOP_BTN_PIN` ปิดอยู่ (-1) ตั้งเป็น 26 แล้วใช้สายจัมพ์แตะ GND แทนปุ่มได้ ดูข้อ 4.12) |
| E5 Security | MQTT over TLS (พอร์ต 1884) + secrets แยกไฟล์ใน .gitignore | ◐ (secrets แยกไฟล์แล้ว) |
| E7 On-device AI | โมเดลรันบน gateway | ✅ รันบนบอร์ดแล้ว (`rain_predict()` ~441 µs) พร้อมเดโมด้วย `fake rh=90 hour=16:30` |
| E4 Reliable comm | ACK/retry ระหว่าง node-gateway + buffer เมื่อเน็ตหลุด | ☐ (มี seq/lost แล้ว ตัดออกรอบนี้ เหตุผลและทางเลือกเวอร์ชันเบาข้อ 4.12) |

---

## 6. Metrics, Test plan และรายงาน

**Metrics:** เกณฑ์ต้องวัดอย่างน้อย 3 อย่างจากรายการนี้ด้วยข้อมูลจริง และบอกวิธีวัด (ควรวัดซ้ำและรายงาน mean/min/max)

| Metric | วิธีวัด | สถานะ |
|---|---|---|
| AI precision/recall | ชุด test ของ Open-Meteo (ข้อ 4.6) ที่ ON = 0.31 และเฉพาะกลุ่ม "ยังไม่ตก" | ✅ มีแล้ว |
| Packet delivery rate node -> gateway | จาก `lost` แยกตามรอบรีบูตใน field test (`tools/fetch_fieldtest.py`) | ✅ ดึงข้อมูลแล้ว |
| Uptime / Availability | จาก field test 24 ชม. (`tools/fetch_fieldtest.py`) | ✅ ดึงข้อมูลแล้ว |
| End-to-end latency | sensor -> dashboard (หรือ sensor -> actuator) จับเวลาจาก timestamp ซ้ำหลายครั้ง | ☐ (เสริมถ้ามีเวลา) |
| ความแม่นยำเซนเซอร์เทียบเครื่องอ้างอิง | DHT22 เทียบเทอร์โมมิเตอร์/ไฮโกรมิเตอร์; BMP280 เทียบแอป/เครื่องวัดความกดจริง; ตรวจผ้า 20 ครั้ง | ☐ (เสริมถ้ามีเวลา) |
| เวลาทำนายบนบอร์ด (เพิ่มเติม ไม่อยู่ในรายการเกณฑ์) | `ai_us` ใน Shadow/Serial วัดหลายครั้ง | ◐ 441 µs ครั้งเดียว |

**Test plan:**
- **ปกติ:** หยดน้ำ/สเปรย์ที่เซนเซอร์ฝน -> ราวเข้าที่ร่ม -> Discord แจ้ง -> dashboard เปลี่ยน; ฝนหยุด -> ออกไปตากหลัง 10 นาที
- **Edge:** แผ่นฝนเปียกค้าง, ผ้าหนักเบาต่างกัน, ผ้าเอาออกกลางทาง, `fake` ค่า dp ติดลบแรง
- **Failure (ทำและบันทึกขั้นตอน + ผลให้ครบ):** Wi-Fi/hotspot หลุดแล้วกลับ (บอร์ดต้อง reconnect เอง), ถอด DHT22 หรือ BMP280 (ระบบต้องไม่ค้าง และ `ai_ready` ต้องเป็น false), ไฟ gateway ดับแล้วเปิดใหม่ (ประวัติต้องกลับมา และข้อมูลต่อได้เอง), servo ติดขัด (ต้องหยุดตาม timeout และแจ้งเตือน)

**รายงาน/ส่งงาน:** ระบุบทบาทสมาชิกทุกคน, ประกาศ AI tools ที่ใช้ (เช่น Claude), อ้างอิงโค้ด/ไลบรารีและแหล่งข้อมูล (Open-Meteo, ERA5), เทียบกับงานที่มีอยู่แล้ว, ห้าม commit รหัส Wi-Fi/API key/token/URL ของ Discord webhook ผลที่ใส่ได้ทันที: ตารางผลโมเดลและ ablation (ข้อ 4.6), ลอจิกควบคุมเซนเซอร์ฝนอย่างเดียว vs เซนเซอร์ฝน + AI, ข้อจำกัดที่ระบุไว้, ผลทดสอบเซนเซอร์ (ข้อ 2.13), และผล field test 24 ชม. จาก `out/fieldtest/report.md`

---

## 7. ภาคผนวก: NETPIE API ที่ใช้

| งาน | Endpoint |
|---|---|
| อ่าน Shadow | GET `https://api.netpie.io/v2/device/shadow/data` header `Authorization: Device ClientID:Token` |
| เขียนทับ Shadow | POST endpoint เดียวกัน body `{"data": {...}}` |
| ดึงข้อมูลอนุกรมเวลา | POST `https://ds.netpie.io/feed/api/v1/datapoints/query` (รูปแบบ KairosDB, `metrics[0].name` = Client ID, `tags.attr` = ชื่อฟิลด์) |
| MQTT | `broker.netpie.io` พอร์ต 1883 (ธรรมดา) / 1884 (TLS) username = Token, password = Secret, client id = Client ID |

ชื่อเมนูบนหน้าเว็บ NETPIE อาจต่างจากที่เขียน ให้ยึดหน้าจอจริงเป็นหลัก