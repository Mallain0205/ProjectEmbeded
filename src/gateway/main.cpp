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
  mqtt.setBufferSize(768);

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

    char buf[512];
    serializeJson(doc, buf);
    Serial.println(buf);
    if (mqtt.connected()) mqtt.publish("@shadow/data/update", buf);
  }
}
