#include <Arduino.h>
#include <WiFi.h>
#include <esp_now.h>
#include <esp_wifi.h>
#include <DHT.h>
#include <Preferences.h>
#include <math.h>
#include "HX711.h"
#include "messages.h"
#include "secrets.h"        // WIFI_SSID / WIFI_PASS / OTA_PASS (ไฟล์เดียวกับ gateway ห้าม commit)
#include <ArduinoOTA.h>      // อัปโหลดโค้ดผ่าน Wi-Fi (OTA)
#include "remote_console.h"   // ต้องอยู่หลัง #include ทั้งหมด (มี #define Serial Console ท้ายไฟล์)

#define DHT_PIN 27
#define HX_DT   25
#define HX_SCK  26
#define WIFI_CH 6   // ต้องตรงกับ channel ที่ gateway พิมพ์ออกมา

// broadcast ไปก่อน ภายหลังค่อยเปลี่ยนเป็น MAC จริงของ gateway
uint8_t GW_MAC[] = {0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF};

// ---------- ค่าตั้งต้นของการตรวจผ้า ----------
// ค่าดิบของ HX711 "ลดลง" เมื่อมีน้ำหนัก (ที่วัดได้: ว่าง ~427000, มีผ้า ~390000)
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

// ---------- คำสั่งระยะไกล (gateway -> node ผ่าน ESP-NOW) ----------
uint8_t gwMac[6] = {0};              // เรียนรู้จากแพ็กเก็ตคำสั่งตัวแรก
volatile bool haveGwMac = false;
QueueHandle_t cq;                    // คิวคำสั่งจาก callback -> loop
bool rebootRequested = false;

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

// รันคำสั่ง 1 คำสั่ง (ใช้ร่วมกันทั้ง Serial และคำสั่งระยะไกล)
void runCommand(String cmd) {
  cmd.replace("\"", "");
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

  } else if (cmd == "info") {                    // สถานะทั่วไป (ไว้เช็กตอนไม่ได้ต่อคอม)
    Serial.printf("INFO node: up=%lus heap=%u hx=%d baseline=%s signal=%.0f cpg=%.0f cloth=%d seq=%u ch=%d wifi=%d gw=%s\n",
                  (unsigned long)(millis() / 1000UL), (unsigned)ESP.getFreeHeap(), (int)hxOk,
                  haveBaseline ? "มี" : "ไม่มี", signalCounts, countsPerG, (int)clothPresent,
                  (unsigned)seq, (int)WiFi.channel(), (int)(WiFi.status() == WL_CONNECTED), haveGwMac ? "รู้จัก" : "ยังไม่รู้จัก");

  } else if (cmd == "reboot") {
    Serial.println("REBOOT: node จะรีบูตใน 1 วินาที");
    rebootRequested = true;

  } else {
    Serial.println("คำสั่ง: t=ไม่มีผ้า(ตั้ง baseline) | p=แขวนผ้าแล้ว(วัดสัญญาณ) | c<กรัม> | r=ดูค่า | s=สถิติ(~10 วิ) | x=ล้าง | info | reboot");
  }
}

void handleSerial() {
  if (!Serial.available()) return;
  String cmd = Serial.readStringUntil('\n');
  cmd.trim();
  if (cmd.length() == 0) return;
  runCommand(cmd);
  if (rebootRequested) { delay(500); ESP.restart(); }
}

// ---------- รับคำสั่ง / ตอบกลับผ่าน ESP-NOW ----------
// callback รันใน Wi-Fi task: ห้ามรันคำสั่งที่นี่ (บางคำสั่งบล็อกนานหลายวินาที) แค่ตรวจแล้วโยนเข้าคิว
void onNodeRecv(const esp_now_recv_info_t *info, const uint8_t *data, int len) {
  if (len != (int)sizeof(CmdMsg) || data[0] != MSG_CMD) return;
  CmdMsg c;
  memcpy(&c, data, sizeof(c));
  if (c.key != (uint32_t)CMD_KEY) return;               // คีย์ไม่ตรง ทิ้ง
  memcpy(gwMac, info->src_addr, 6);                     // จำ MAC ของ gateway ไว้ตอบกลับ
  haveGwMac = true;
  xQueueSend(cq, &c, 0);
}

void sendReply(uint16_t id, String text) {
  if (!haveGwMac) return;
  if (!esp_now_is_peer_exist(gwMac)) {
    esp_now_peer_info_t p = {};
    memcpy(p.peer_addr, gwMac, 6);
    p.channel = 0;   // 0 = ใช้ช่องปัจจุบัน (ตาม AP)
    p.ifidx = WIFI_IF_STA;
    p.encrypt = false;
    if (esp_now_add_peer(&p) != ESP_OK) return;
  }
  if (text.length() == 0) text = "(ไม่มีข้อความตอบกลับ)";
  const size_t MAXB = (size_t)REPLY_CHUNK * 4;           // ตอบได้สูงสุด 4 ชิ้น
  if (text.length() > MAXB) {
    size_t cut = MAXB;
    while (cut > 0 && (((uint8_t)text[cut]) & 0xC0) == 0x80) cut--;   // ไม่ตัดกลางตัวอักษร UTF-8
    text = text.substring(0, cut);
  }
  size_t total = (text.length() + REPLY_CHUNK - 1) / REPLY_CHUNK;
  for (size_t i = 0; i < total; i++) {
    ReplyMsg r = {};
    r.magic = MSG_REPLY;
    r.key = (uint32_t)CMD_KEY;
    r.id = id;
    r.idx = (uint8_t)i;
    r.total = (uint8_t)total;
    size_t off = i * REPLY_CHUNK;
    size_t n = text.length() - off;
    if (n > REPLY_CHUNK) n = REPLY_CHUNK;
    r.len = (uint8_t)n;
    memcpy(r.text, text.c_str() + off, n);
    esp_now_send(gwMac, (uint8_t *)&r, sizeof(r));
    delay(10);                                           // เว้นนิดให้คิวส่งของ ESP-NOW ไม่ล้น
  }
}

void handleRemoteCmd() {
  CmdMsg c;
  if (xQueueReceive(cq, &c, 0) != pdTRUE) return;
  c.text[CMD_TEXT_MAX - 1] = 0;
  String cmd = String(c.text);
  Serial.printf("[REMOTE] %s\n", cmd.c_str());           // echo ลง Serial จริง (ยังไม่ได้ดักเก็บ)
  Serial.captureStart();
  runCommand(cmd);
  String out = Serial.captureTake();
  sendReply(c.id, out);
  if (rebootRequested) { delay(300); ESP.restart(); }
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

// ---------- Wi-Fi + OTA (node ต่อ hotspot ตัวเดียวกับ gateway) ----------
// ต่อ AP เดียวกัน = ช่อง (channel) ตรงกันเอง ESP-NOW จึงใช้ช่องของ AP โดยไม่ต้องล็อก WIFI_CH
// WIFI_CH ใช้เป็นช่องสำรองเฉพาะตอนต่อ Wi-Fi ไม่ได้เท่านั้น
#ifndef OTA_PASS
#error "ใส่ #define OTA_PASS \"รหัสผ่าน\" ใน include/secrets.h (ห้าม commit)"
#endif
#define OTA_HOSTNAME "drywise-node"
static bool otaStarted = false;
static uint32_t lastWifiTry = 0;

static void otaBegin() {
  ArduinoOTA.setHostname(OTA_HOSTNAME);
  ArduinoOTA.setPassword(OTA_PASS);
  ArduinoOTA.onStart([]() { Serial.println("OTA: เริ่มอัปโหลด"); });
  ArduinoOTA.onEnd([]() { Serial.println("OTA: เสร็จ กำลังรีบูต"); });
  ArduinoOTA.onError([](ota_error_t e) { Serial.printf("OTA: error %u\n", (unsigned)e); });
  ArduinoOTA.begin();
  otaStarted = true;
  Serial.printf("OTA: พร้อม host=%s.local ip=%s ch=%d\n", OTA_HOSTNAME,
                WiFi.localIP().toString().c_str(), (int)WiFi.channel());
}

// เรียกครั้งเดียวใน setup() ก่อน esp_now_init()
static void wifiBegin() {
  WiFi.mode(WIFI_STA);
  WiFi.begin(WIFI_SSID, WIFI_PASS);
  lastWifiTry = millis();
  uint32_t t0 = millis();
  while (WiFi.status() != WL_CONNECTED && millis() - t0 < 10000UL) delay(250);
  if (WiFi.status() == WL_CONNECTED) {
    Serial.printf("WiFi OK ch=%d ip=%s (ESP-NOW ใช้ช่องนี้)\n", (int)WiFi.channel(),
                  WiFi.localIP().toString().c_str());
  } else {
    WiFi.disconnect();
    esp_wifi_set_promiscuous(true);
    esp_wifi_set_channel(WIFI_CH, WIFI_SECOND_CHAN_NONE);
    esp_wifi_set_promiscuous(false);
    Serial.printf("WiFi ต่อไม่ได้ ใช้ช่องสำรอง WIFI_CH=%d และลองใหม่ทุก 30 วินาที\n", WIFI_CH);
  }
}

// เรียกต้น loop(): รับ OTA เมื่อต่อ Wi-Fi อยู่ ถ้าหลุดจะลองต่อใหม่ทุก 30 วินาที (ไม่บล็อก)
static void wifiTick() {
  if (WiFi.status() == WL_CONNECTED) {
    if (!otaStarted) otaBegin();
    ArduinoOTA.handle();
    return;
  }
  if (millis() - lastWifiTry >= 30000UL) {
    lastWifiTry = millis();
    WiFi.begin(WIFI_SSID, WIFI_PASS);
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

  wifiBegin();

  cq = xQueueCreate(3, sizeof(CmdMsg));
  if (esp_now_init() != ESP_OK) Serial.println("ESP-NOW init failed");
  esp_now_register_recv_cb(onNodeRecv);
  esp_now_peer_info_t peer = {};
  memcpy(peer.peer_addr, GW_MAC, 6);
  peer.channel = 0;   // 0 = ใช้ช่องปัจจุบัน (ตาม AP)
  peer.encrypt = false;
  esp_now_add_peer(&peer);
}

void loop() {
  wifiTick();
  handleSerial();
  handleRemoteCmd();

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