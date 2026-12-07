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
const uint32_t GAP_MAX_S      = 8UL * 60UL;        // ช่องว่างที่ยังนับว่าประวัติต่อเนื่อง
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