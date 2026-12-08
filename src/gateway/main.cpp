#include <Arduino.h>
#include <WiFi.h>
#include <Wire.h>
#include <Preferences.h>
#include <time.h>
#include <esp_now.h>
#include <PubSubClient.h>
#include <ArduinoJson.h>
#include <Adafruit_BMP280.h>
#include <BH1750.h>          // ใช้แค่เทียบค่ากับ driver ที่เขียนเอง (LUX_LIB_COMPARE)
#include <math.h>
#include <freertos/event_groups.h>
#include <freertos/semphr.h>
#include "messages.h"
#include "secrets.h"
#include "servo_pwm.h"      // PwmServo (LEDC ตรง ไม่ใช้ ESP32Servo)
#include <esp_system.h>      // esp_reset_reason() ใช้บอกสาเหตุรีบูตในข้อความ Discord
#include <ArduinoOTA.h>      // อัปโหลดโค้ดผ่าน Wi-Fi (OTA)
#include "discord_notify.h"   // แจ้งเตือน Discord (ต้องอยู่ก่อน remote_console.h)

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

#include "remote_console.h"   // ต้องอยู่หลัง #include ทั้งหมด (มี #define Serial Console ท้ายไฟล์)

// ---------- เซนเซอร์ฝน ----------
#define RAIN_AO_PIN 35      // AO ของโมดูลฝน (ADC1)
#define RAIN_DO_PIN 25      // DO ของโมดูลฝน -> ISR ปลุก sense_task ให้อ่านทันที (E2)
#define RAIN_DO_ISR 1       // 1 = ใช้ ISR ของสาย DO / 0 = ปิด (ถ้าไม่ได้ต่อสาย DO)
#define RAIN_DEBUG  0       // 1 = พิมพ์ค่าดิบทุก 1 วินาที ใช้ตอน calibrate
#define SENSE_PERIOD_MS 500 // timer สำรองของ sense_task: อ่าน AO ทุกเท่านี้แม้ไม่มี interrupt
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
#define LUX_LIB_COMPARE 1   // 1 = คำสั่ง lux แสดงค่าจากไลบรารี BH1750 เทียบกับ driver ที่เขียนเอง (E8)

// ---------- ราวหมุน: servo MG996R แบบ 360° (หมุนต่อเนื่อง) ----------
#define SERVO_PIN          13       // D13
#define SERVO_US_MIN       1000     // พัลส์ของ write(0)   (ตรงกับที่ทดสอบ attach(pin, 1000, 2000))
#define SERVO_US_MAX       2000     // พัลส์ของ write(180)
#define SERVO_CMD_STOP     90       // หยุด (ถ้า servo ค่อย ๆ ไหลตอนสั่งหยุด ให้ปรับค่านี้)
#define SERVO_CMD_OPEN     1        // กางออกไปตากแดด (sun)
#define SERVO_CMD_CLOSE    179      // หุบเข้าที่ร่ม (shade)
#define SERVO_OPEN_MS      820      // เวลาหมุนกางออก ~90° (วัดจริง 8 ธ.ค. ตอนไม่มีโหลด ปรับใหม่เมื่อติดตะเกียบ+load cell)
#define SERVO_CLOSE_MS     810      // เวลาหมุนหุบเข้าร่ม ~90° (วัดจริงตอนไม่มีโหลด)
#define SERVO_SETTLE_MS    300      // รอหลังสั่งหยุด ก่อนหยุดส่งสัญญาณ
#define SERVO_JOG_MAX_MS   2000     // คำสั่ง jog หมุนได้นานสุดเท่านี้
#define MANUAL_HOLD_MS     (10UL * 60UL * 1000UL)   // สั่งมือแล้วลืม: ครบเวลานี้กลับไปโหมดอัตโนมัติ
#define RACK_USE_AI        1        // 1 = โหมดอัตโนมัติใช้คำแนะนำ AI ด้วย / 0 = ใช้เซนเซอร์ฝนอย่างเดียว
#define ESTOP_BTN_PIN      26       // ปุ่ม e-stop (หรือสายจัมพ์แตะ GND) ขา INPUT_PULLUP, -1 = ปิด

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

BH1750 lightMeter;          // ไลบรารี ใช้เฉพาะคำสั่ง lux เพื่อเทียบค่า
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

// ค่าจำลองสำหรับทดสอบ/เดโม (สั่งผ่าน Serial: fake <dp1h> <dp3h> [rh] [t] [hour] ดู execCommand)
// ฟีเจอร์ที่เป็น NAN = ใช้ค่าจริง
bool     fakeOn = false;
float    fakeDp1 = NAN, fakeDp3 = NAN, fakeRh = NAN, fakeT = NAN, fakeHour = NAN;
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
volatile uint8_t  rackArrived     = 0xFF;      // act_task ตั้งเป็นตำแหน่งที่เพิ่งหมุนถึงจริง ๆ (ไม่รวม sync) notifyWatch() อ่านแล้วเคลียร์เป็น 0xFF

// ---------- FreeRTOS (E1) + ISR แบบ deferred (E2) ----------
// task         priority  ทำอะไร                              ตื่นเมื่อ
// sense_task   3 สูงสุด  รับ e-stop, อ่านฝน + rackDecide()     semaphore จาก ISR (e-stop/DO ฝน) หรือ timeout 500 ms
// act_task     2         หมุน servo                            event group (EV_CMD คำสั่งใหม่/jog, EV_ESTOP)
// loopTask     1         Wi-Fi/MQTT/BMP280/BH1750/AI/ส่งข้อมูล  วนตาม Arduino loop()
// notify_task  1 core 0  ส่ง Discord (HTTPS/TLS ช้า)            queue ของ discord_notify.h
// เหตุผล: ความปลอดภัย (e-stop) และการตรวจฝนต้องมาก่อน, servo ต้องไม่ถูก TLS handshake ของ Discord หรือ MQTT ใน loop() ทำให้ช้า
// ISR ทำแค่ตั้ง flag + xSemaphoreGiveFromISR แล้วออก งานจริงทำใน sense_task (deferred processing) ไม่มีการวน poll
#define EV_ESTOP  BIT0                 // มีการสั่ง e-stop (ปลุก act_task / ขัดการหมุนทันที)
#define EV_CMD    BIT1                 // ตำแหน่งที่ต้องการเปลี่ยน / jog / release
EventGroupHandle_t rackEv   = nullptr;
SemaphoreHandle_t  senseSem = nullptr; // binary semaphore: ISR -> sense_task
TaskHandle_t actTaskH = nullptr, senseTaskH = nullptr;
volatile bool     estopIrq = false, rainIrq = false;   // ISR บอก sense_task ว่าใครปลุก
volatile uint32_t estopIsrN = 0, rainIsrN = 0;         // นับจำนวนครั้งที่ ISR ทำงาน (ดูในคำสั่ง tasks)

static inline void rackKick()  { if (rackEv) xEventGroupSetBits(rackEv, EV_CMD); }
static inline void rackEstopNow() {
  rackEstop = true;
  if (rackEv) xEventGroupSetBits(rackEv, EV_ESTOP);
}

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
  // รอครบเวลาหมุน หรือจนกว่าจะมี EV_ESTOP (ไม่วนเช็กตัวแปร: task หลับจนเกิดเหตุการณ์ใดเหตุการณ์หนึ่ง)
  xEventGroupClearBits(rackEv, EV_ESTOP);               // ล้างบิตเก่าก่อน แล้วเช็ก flag กันพลาดช่วงระหว่างนี้
  int result = 0;
  if (rackEstop) {
    result = 1;
  } else {
    EventBits_t b = xEventGroupWaitBits(rackEv, EV_ESTOP, pdFALSE, pdFALSE, pdMS_TO_TICKS(ms));
    if ((b & EV_ESTOP) || rackEstop) result = 1;
  }
  sv.write(SERVO_CMD_STOP);
  vTaskDelay(pdMS_TO_TICKS(SERVO_SETTLE_MS));
  sv.detach();                           // หยุดส่งสัญญาณ ไม่ให้ servo กินกระแสค้างหรือค่อย ๆ ไหล
  return result;
}

// ทำงานที่ค้างอยู่ 1 อย่าง: คืน true ถ้าทำอะไรไป (ให้เช็กซ้ำ), false = ไม่มีงานแล้ว (กลับไปหลับรอ event group)
static bool actStep(PwmServo &sv) {
    // 1) e-stop: ไม่หมุนอะไรทั้งนั้น
    if (rackEstop) {
      rackJog = 0;
      return false;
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
      return true;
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
        rackArrived = want;
        Serial.printf("RACK: ถึงแล้ว pos=%s\n", posName(want));
      } else if (r == 1) {
        rackPos = POS_UNKNOWN;
        Serial.println("RACK: ถูก e-stop ขัดจังหวะ ตำแหน่งไม่แน่นอน (หลัง release ให้ sync sun|shade หรือสั่ง sun/shade เพื่อหมุนเต็มเวลา)");
      } else {
        rackSavePos(cur);
        Serial.println("RACK: เริ่มส่งสัญญาณ servo ไม่ได้ จะลองใหม่ใน 2 วินาที");
        vTaskDelay(pdMS_TO_TICKS(2000));
      }
      return true;
    }
    return false;
}

void actTask(void *) {
  PwmServo sv;
  for (;;) {
    // หลับจนมีเหตุการณ์ (คำสั่งใหม่ / e-stop) ไม่ใช้ CPU ระหว่างรอ แล้วล้างบิตที่ได้
    xEventGroupWaitBits(rackEv, EV_ESTOP | EV_CMD, pdTRUE, pdFALSE, portMAX_DELAY);
    while (actStep(sv)) { }              // ทำจนไม่มีงานค้าง (เช่น ระหว่างหมุนมีคำสั่งใหม่เข้ามา)
  }
}

// ตั้งตำแหน่งที่ต้องการ และปลุก act_task เฉพาะตอนค่าเปลี่ยน
static void rackSetWant(uint8_t w) {
  if (rackWant != w) { rackWant = w; rackKick(); }
}

// ตัดสินว่าราวควรอยู่ที่ไหน (เรียกใน sense_task หลังอ่านเซนเซอร์ฝน: ทุก 500 ms หรือทันทีเมื่อ ISR ปลุก)
void rackDecide() {
  uint32_t now = millis();
  if (rackManual && (int32_t)(now - rackManualUntil) >= 0) {
    rackManual = false;
    Serial.println("RACK: โหมดมือหมดเวลา กลับไปโหมดอัตโนมัติ");
  }
  if (rackManual) {
    rackSetWant(rackManualWant);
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
  rackSetWant(want);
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
    rackKick();                                  // ปลุก act_task (event group)
    return true;
  }
  if (a == "auto") {
    rackManual = false;
    Serial.println("CMD: auto");
    if (senseSem) xSemaphoreGive(senseSem);      // ให้ sense_task ตัดสินใหม่ทันที ไม่ต้องรอรอบ 500 ms
    return true;
  }
  if (a == "estop" || a == "stop") {
    rackEstopNow();
    Serial.println("CMD: estop (สั่ง release เพื่อปล่อย)");
    return true;
  }
  if (a == "release") {
    rackEstop = false;
    Serial.println("CMD: release");
    rackKick();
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
    if (senseSem) xSemaphoreGive(senseSem);      // ให้ sense_task ตัดสินใหม่ทันทีจากตำแหน่งที่ sync
    return true;
  }
  if (a == "jog") {
    long ms = d.toInt();
    if (rackEstop || rackMoving || rackJog) { Serial.println("CMD: jog ปฏิเสธ (e-stop/กำลังหมุน)"); return true; }
    if ((b != "sun" && b != "shade") || ms < 50) { Serial.println("usage: jog sun <ms> | jog shade <ms>  เช่น jog sun 300"); return true; }
    if (ms > (long)SERVO_JOG_MAX_MS) ms = SERVO_JOG_MAX_MS;
    rackJogMs = (uint32_t)ms;
    rackJog = (b == "sun") ? 1 : 2;
    rackKick();
    return true;
  }
  if (a == "rack" || a == "status") {
    rackPrintStatus();
    return true;
  }
  return false;
}

// ---------- ISR (E2): ทำงานสั้นที่สุด แค่บอกว่าใครปลุก แล้วให้ semaphore ปลุก sense_task ----------
void IRAM_ATTR onEstopIsr() {
  estopIrq = true;
  estopIsrN = estopIsrN + 1;
  BaseType_t woke = pdFALSE;
  xSemaphoreGiveFromISR(senseSem, &woke);
  if (woke) portYIELD_FROM_ISR();      // sense_task priority สูงกว่า task ที่โดนขัด -> สลับไปทำทันทีหลังออกจาก ISR
}

void IRAM_ATTR onRainDoIsr() {
  rainIrq = true;
  rainIsrN = rainIsrN + 1;
  BaseType_t woke = pdFALSE;
  xSemaphoreGiveFromISR(senseSem, &woke);
  if (woke) portYIELD_FROM_ISR();
}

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
  rackEv   = xEventGroupCreate();
  senseSem = xSemaphoreCreateBinary();
  xTaskCreate(actTask, "act_task", 6144, nullptr, 2, &actTaskH);
  rackKick();                          // ให้ act_task เช็กงานครั้งแรก
}

// ---------- สถานะของ node ที่ gateway รู้ (สำหรับส่งคำสั่งกลับ) ----------
// สมมติว่ามี node เดียว: MAC ล่าสุดที่ส่งข้อมูลเซนเซอร์มา คือ node ที่คำสั่งจะถูกส่งไปหา
uint8_t nodeMac[6] = {0};
volatile bool haveNodeMac = false;
uint32_t nodePktMs = 0;              // เวลา (millis) ที่ได้แพ็กเก็ตเซนเซอร์จาก node ล่าสุด
QueueHandle_t qr;                    // คิวคำตอบจาก node (ReplyMsg)
volatile uint32_t rebootAt = 0;      // != 0 = รีบูตเมื่อ millis() ถึงเวลานี้

void onRecv(const esp_now_recv_info_t *info, const uint8_t *data, int len) {
  if (len == (int)sizeof(Msg)) {                         // ข้อมูลเซนเซอร์ (เหมือนเดิม)
    memcpy(nodeMac, info->src_addr, 6);
    haveNodeMac = true;
    Msg m;
    memcpy(&m, data, len);
    xQueueSend(q, &m, 0);
  } else if (len == (int)sizeof(ReplyMsg) && data[0] == MSG_REPLY) {   // คำตอบของคำสั่งที่ส่งไปหา node
    ReplyMsg r;
    memcpy(&r, data, len);
    if (r.key == (uint32_t)CMD_KEY) xQueueSend(qr, &r, 0);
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

// ---------- sense_task (E1 + E2): งาน deferred ของ ISR + อ่านฝน + ตัดสินตำแหน่งราว ----------
// หลับรอ senseSem: ISR ให้มา = ตื่นทันที, ไม่มี interrupt = timeout ทุก SENSE_PERIOD_MS (timer สำรองของค่า AO)
void senseTask(void *) {
  for (;;) {
    xSemaphoreTake(senseSem, pdMS_TO_TICKS(SENSE_PERIOD_MS));

    if (estopIrq) {                    // ISR ของปุ่ม/สายจัมพ์ e-stop
      estopIrq = false;
      if (!rackEstop) {
        rackEstopNow();                // ตั้ง EV_ESTOP -> act_task หยุดหมุนทันที
        Serial.printf("ESTOP: GPIO%d ถูกแตะ GND (ISR -> semaphore -> sense_task -> event group -> act_task) สั่ง release เพื่อปล่อย\n",
                      ESTOP_BTN_PIN);
      }
    }

    if (rainIrq) {                     // ISR ของสาย DO: อ่าน AO ทันทีไม่ต้องรอรอบ 500 ms
      rainIrq = false;
      static int lastDo = -1;
      int lvl = digitalRead(RAIN_DO_PIN);
      if (lvl != lastDo) {             // พิมพ์เฉพาะตอนระดับเปลี่ยนจริง กัน DO กระพริบแล้วพิมพ์รัว
        lastDo = lvl;
        Serial.printf("RAIN: DO=%d (%s) ISR ปลุกให้อ่านเซนเซอร์ทันที\n", lvl, lvl == LOW ? "เปียก" : "แห้ง");
      }
    }

    updateRain();                      // ใช้ AO + hysteresis เป็นตัวตัดสิน (DO ใช้แค่ปลุกให้เร็ว)
    rackDecide();
  }
}

// เรียกท้าย setup(): สร้าง sense_task แล้วค่อยเปิด interrupt (semaphore ต้องมีก่อน ISR ทำงาน)
void senseBegin() {
  xTaskCreatePinnedToCore(senseTask, "sense_task", 5120, nullptr, 3, &senseTaskH, 1);
#if ESTOP_BTN_PIN >= 0
  pinMode(ESTOP_BTN_PIN, INPUT_PULLUP);
  attachInterrupt(digitalPinToInterrupt(ESTOP_BTN_PIN), onEstopIsr, FALLING);
#endif
#if RAIN_DO_ISR
  pinMode(RAIN_DO_PIN, INPUT_PULLUP);  // pull-up กันขาลอยถ้าถอดสาย DO (ไม่งั้น interrupt รัว)
  attachInterrupt(digitalPinToInterrupt(RAIN_DO_PIN), onRainDoIsr, CHANGE);
#endif
  Serial.printf("RTOS: sense_task(p3) act_task(p2) loop(p1) notify_task(p1) | ISR e-stop=GPIO%d rainDO=%s\n",
                ESTOP_BTN_PIN, RAIN_DO_ISR ? "GPIO25" : "ปิด");
}

// คำสั่ง tasks: แสดง task, priority, stack ที่เหลือต่ำสุด (หลักฐาน E1) และจำนวนครั้งที่ ISR ทำงาน (E2)
static void printTask(const char *name, TaskHandle_t h) {
  if (h == nullptr) { Serial.printf("  %-12s ไม่พบ\n", name); return; }
  Serial.printf("  %-12s prio=%u stack_free_min=%u B\n", name,
                (unsigned)uxTaskPriorityGet(h), (unsigned)uxTaskGetStackHighWaterMark(h));
}

void printTasks() {
  Serial.println("TASKS (priority สูง = สำคัญกว่า):");
  printTask("sense_task", senseTaskH);
  printTask("act_task", actTaskH);
  printTask("loopTask", xTaskGetHandle("loopTask"));
  printTask("notify_task", xTaskGetHandle("notify_task"));
  Serial.printf("ISR: estop=%lu rain_do=%lu | event bits=0x%02X\n",
                (unsigned long)estopIsrN, (unsigned long)rainIsrN,
                (unsigned)(rackEv ? xEventGroupGetBits(rackEv) : 0));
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

// ---------- BH1750: driver เขียนเอง (E8) คุยผ่าน I2C ด้วย Wire ตรง ๆ ไม่ใช้ไลบรารี ----------
// คำสั่ง 1 ไบต์ตาม datasheet: 0x01 Power On, 0x07 Reset (ล้าง data register), 0x10 วัดต่อเนื่องความละเอียดสูง (1 lx, ~120 ms/ครั้ง)
// อ่านผล: ขอ 2 ไบต์ (MSB ก่อน) -> raw 16 บิต -> lux = raw / 1.2 (ค่า MTreg ตั้งต้น 69)
#define BH1750_POWER_ON   0x01
#define BH1750_RESET      0x07
#define BH1750_CONT_HRES  0x10

static bool bhWrite(uint8_t addr, uint8_t cmd) {
  Wire.beginTransmission(addr);
  Wire.write(cmd);
  return Wire.endTransmission() == 0;  // 0 = อุปกรณ์ตอบ ACK
}

bool bhBegin(uint8_t addr) {
  if (!bhWrite(addr, BH1750_POWER_ON)) return false;
  bhWrite(addr, BH1750_RESET);          // reset ใช้ได้เฉพาะตอน power on
  if (!bhWrite(addr, BH1750_CONT_HRES)) return false;
  delay(180);                           // การวัดครั้งแรกของโหมด H-res ใช้สูงสุด 180 ms
  return true;
}

// คืนค่า lux หรือ -1 ถ้าอ่านไม่ได้
float bhReadLux(uint8_t addr) {
  if (Wire.requestFrom((int)addr, 2) != 2) return -1.0f;
  uint8_t hi = Wire.read();             // อ่านแยกบรรทัด ให้ลำดับ MSB -> LSB แน่นอน
  uint8_t lo = Wire.read();
  uint16_t raw = ((uint16_t)hi << 8) | lo;
  return raw / 1.2f;
}

bool initLux() {
  if (bhBegin(LUX_ADDR)) {
    Serial.printf("BH1750 OK addr=0x%02X (driver เขียนเอง)\n", LUX_ADDR);
    return true;
  }
  Serial.println("BH1750 not found (เช็ก SDA=21 SCL=22 VCC=3V3 GND และ ADDR ลอย)");
  return false;
}

// เรียกทุก ~2 วินาที
void updateLux() {
  static int fails = 0;
  float l = bhReadLux(LUX_ADDR);
  if (l < 0 || l > 120000) {           // อ่านพลาด (driver คืน -1)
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

// คำสั่ง Serial เพิ่มเติม: scan | lux | discord | discord test | info | reboot | คำสั่งราว (sun shade auto estop release sync jog rack)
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
  if (cmd == "lux") {                     // E8: ค่าจาก driver ที่เขียนเอง (เทียบกับไลบรารีถ้าเปิด LUX_LIB_COMPARE)
    float mine = luxOk ? bhReadLux(LUX_ADDR) : -1.0f;
    Serial.printf("lux driver(เขียนเอง)=%.1f ok=%d", mine, (int)luxOk);
#if LUX_LIB_COMPARE
    static bool libOk = false;
    if (!libOk) libOk = lightMeter.begin(BH1750::CONTINUOUS_HIGH_RES_MODE, LUX_ADDR, &Wire);   // ส่งโหมดเดียวกัน (0x10)
    if (libOk) Serial.printf(" | ไลบรารี=%.1f", lightMeter.readLightLevel());
    else       Serial.printf(" | ไลบรารี: begin ไม่สำเร็จ");
#endif
    Serial.printf("\n");
    return true;
  }
  if (cmd == "tasks") {                   // E1/E2: tasks, priority, stack, จำนวน ISR
    printTasks();
    return true;
  }
  if (cmd == "discord" || cmd == "discord test") {
    if (cmd == "discord test") {
      bool q = notifyf(NE_TEST, "🔔 ทดสอบ Discord จาก DryWise gateway (เปิดมาแล้ว %lu วินาที)", (unsigned long)(millis() / 1000UL));
      Serial.printf("DISCORD: %s\n", q ? "ข้อความเข้าคิวแล้ว ดูผลที่บรรทัด 'DISCORD: ส่งแล้ว' (ใช้เวลาหลายวินาทีเพราะ TLS)"
                                        : "ไม่ได้เข้าคิว (ยังไม่ได้ตั้ง webhook ใน secrets.h หรือคิวเต็ม)");
    } else {
      Serial.printf("DISCORD: webhook=%s ส่งสำเร็จ=%lu ล้มเหลว=%lu ข้าม(cooldown)=%lu ทิ้ง(คิวเต็ม)=%lu code ล่าสุด=%d เวลา POST ล่าสุด=%lu ms\n",
                    discordConfigured() ? "ตั้งแล้ว" : "ยังไม่ได้ตั้ง", (unsigned long)discordOk, (unsigned long)discordFail,
                    (unsigned long)discordCooled, (unsigned long)discordDropped, (int)discordLastCode, (unsigned long)discordLastMsOk);
    }
    return true;
  }
  if (cmd == "info") {                    // สถานะทั่วไป (ไว้เช็กตอนไม่ได้ต่อคอม)
    char mac[18] = "-";
    if (haveNodeMac)
      snprintf(mac, sizeof(mac), "%02X:%02X:%02X:%02X:%02X:%02X",
               nodeMac[0], nodeMac[1], nodeMac[2], nodeMac[3], nodeMac[4], nodeMac[5]);
    long nodeAge = nodePktMs ? (long)((millis() - nodePktMs) / 1000UL) : -1;
    Serial.printf("INFO gateway: up=%lus heap=%u rssi=%d ch=%d mqtt=%d ntp=%d | node_mac=%s node_pkt=%lds ก่อน | rack=%s mode=%s | discord=%s ok=%lu fail=%lu\n",
                  (unsigned long)(millis() / 1000UL), (unsigned)ESP.getFreeHeap(), (int)WiFi.RSSI(), (int)WiFi.channel(),
                  (int)mqtt.connected(), (int)timeValid(), mac, nodeAge, rackPosStr(),
                  rackEstop ? "estop" : (rackManual ? "manual" : "auto"),
                  discordConfigured() ? "on" : "off", (unsigned long)discordOk, (unsigned long)discordFail);
    printTasks();
    return true;
  }
  if (cmd == "reboot") {
    Serial.println("REBOOT: gateway จะรีบูตใน 2.5 วินาที (ตัวนับ lost จะรีเซ็ต)");
    rebootAt = millis() + 2500;
    return true;
  }
  if (cmd == "help") {
    Serial.println("gateway: sun|shade|auto|estop|release|sync sun|shade|jog sun|shade <ms>|rack|status|scan|lux|tasks|ai|fake <dp1h> <dp3h> [rh] [t] [hour]|fake off|discord|discord test|info|reboot");
    Serial.println("node (ส่งไป node): t|p|c<กรัม>|r|s|x|info|reboot");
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
    rainAi.begin(RAIN_P_ON, RAIN_P_OFF, AI_OFF_HOLD_MS);   // ล้างคำแนะนำ/ตัวจับเวลาที่ได้จากค่าจำลอง ให้ step() ตัดสินจาก p จริงรอบนี้เลย
    Serial.println("AI: ค่าจำลอง (fake) หมดเวลา กลับไปใช้ค่าจริง");
  }

  float d1 = (fakeOn && !isnan(fakeDp1)) ? fakeDp1 : histDelta(3600);
  float d3 = (fakeOn && !isnan(fakeDp3)) ? fakeDp3 : histDelta(10800);
  bool fresh = (nodeMs != 0) && ((uint32_t)(now - nodeMs) <= NODE_FRESH_MS);
  float t  = fresh ? nodeT + DHT_T_OFFSET : NAN;
  float rh = fresh ? nodeRh + DHT_RH_OFFSET : NAN;
  if (fakeOn && !isnan(fakeRh)) rh = fakeRh;      // ค่าจำลองใช้ตรง ๆ ไม่บวก DHT_*_OFFSET
  if (fakeOn && !isnan(fakeT))  t  = fakeT;
  float h = (fakeOn && !isnan(fakeHour)) ? fakeHour : hourLocal();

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

// ---- ตัวช่วยอ่านอาร์กิวเมนต์ของคำสั่ง fake ----
// อ่านเลขทศนิยมแบบเข้มงวด: ต้องเป็นเลขทั้งสตริง ไม่รับ nan/inf
static bool parseFloatArg(const char *s, float *out) {
  if (s == nullptr || *s == 0) return false;
  char *end = nullptr;
  double v = strtod(s, &end);
  if (end == s || *end != 0 || isnan(v) || fabs(v) > 1e30) return false;   // ไม่รับ nan/inf
  *out = (float)v;
  return true;
}

// ชั่วโมงของวัน: "14.5" หรือ "14:30" (= 14.5)
static bool parseHourArg(const char *s, float *out) {
  const char *c = (s != nullptr) ? strchr(s, ':') : nullptr;
  if (c == nullptr) return parseFloatArg(s, out);
  char *e1 = nullptr;
  long h = strtol(s, &e1, 10);
  if (e1 == s || e1 != c || h < 0 || h > 23) return false;
  char *e2 = nullptr;
  long m = strtol(c + 1, &e2, 10);
  if (e2 == c + 1 || *e2 != 0 || m < 0 || m > 59) return false;
  *out = (float)h + (float)m / 60.0f;
  return true;
}

// ลำดับค่าของ fake (ตำแหน่งแบบไม่ใส่ชื่อ): dp1h dp3h rh t hour
static const char *const FAKE_NAMES[5] = {"dp1h", "dp3h", "rh", "t", "hour"};
static const float FAKE_LO[5] = {-20.0f, -30.0f,   0.0f, -10.0f,  0.0f};
static const float FAKE_HI[5] = { 20.0f,  30.0f, 100.0f,  60.0f, 23.9999f};

static int fakeKeyIndex(const char *k, size_t len) {
  for (int i = 0; i < 5; i++)
    if (strlen(FAKE_NAMES[i]) == len && strncmp(FAKE_NAMES[i], k, len) == 0) return i;
  return -1;
}

static const char *fakeStr(char *buf, size_t n, float v, const char *fmt) {
  if (isnan(v)) return "ตามจริง";
  snprintf(buf, n, fmt, v);
  return buf;
}
#endif

// รันคำสั่งของ gateway 1 คำสั่ง (ใช้ร่วมกันทั้ง Serial และคำสั่งระยะไกลจากเว็บ)
// ai | fake <dp1h> <dp3h> [rh] | fake off | + คำสั่งราว/สถานะใน handleExtraSerial
void execCommand(String cmd) {
  cmd.replace("\"", "");
  cmd.trim();
  if (cmd.length() == 0) return;
  if (handleExtraSerial(cmd)) return;
#if HAVE_RAIN_MODEL
  String w[8];
  int n = splitWords(cmd, w, 8);
  if (w[0] == "ai") {
    Serial.printf("AI ล่าสุด: ready=%d p=%.3f advice=%d | dp1h=%.2f dp3h=%.2f t=%.1f rh=%.1f hour=%.2f | fake=%d\n",
                  (int)aiReady, aiP, (int)aiAdvice, lastD1, lastD3, lastT, lastRh, lastHour, (int)fakeOn);
  } else if (w[0] == "fake") {
    // fake <dp1h> <dp3h> [rh] [t] [hour]     เรียงตามนี้ ใส่ "-" = ช่องนั้นใช้ค่าจริง
    // fake dp1h=-1.5 rh=90 t=27 hour=16:30   หรือใส่ชื่อเอง (เรียงอะไรก็ได้ ข้ามช่องที่ไม่อยากจำลอง)
    // hour = ชั่วโมงเวลาไทย 14.5 หรือ 14:30   fake off = ยกเลิก
    if (n >= 2 && w[1] == "off") {
      fakeOn = false;
      rainAi.begin(RAIN_P_ON, RAIN_P_OFF, AI_OFF_HOLD_MS);   // ล้างคำแนะนำจากค่าจำลอง ให้ AI จริงตัดสินใหม่ทันที (ไม่ต้องรอ hysteresis 10 นาที)
      Serial.println("fake: ปิดแล้ว");
      aiTick();
    } else if (n >= 2) {
      float v[5] = {NAN, NAN, NAN, NAN, NAN};
      bool bad = false;
      int pos = 0;
      for (int k = 1; k < n && !bad; k++) {
        const char *tok = w[k].c_str();
        const char *eq = strchr(tok, '=');
        int idx;
        const char *val;
        if (eq != nullptr) {
          idx = fakeKeyIndex(tok, (size_t)(eq - tok));
          val = eq + 1;
          if (idx < 0) { Serial.printf("fake: ไม่รู้จักชื่อ '%s' (ใช้ dp1h dp3h rh t hour)\n", tok); bad = true; break; }
        } else {
          if (pos >= 5) { Serial.println("fake: ใส่ค่าเกิน 5 ตัว (dp1h dp3h rh t hour)"); bad = true; break; }
          idx = pos++;
          val = tok;
        }
        if (strcmp(val, "-") == 0) continue;
        float x = NAN;
        bool ok = (idx == 4) ? parseHourArg(val, &x) : parseFloatArg(val, &x);
        if (!ok) { Serial.printf("fake: อ่านค่า %s ไม่ได้ ('%s')\n", FAKE_NAMES[idx], val); bad = true; break; }
        if (x < FAKE_LO[idx] || x > FAKE_HI[idx]) {
          Serial.printf("fake: %s=%.2f อยู่นอกช่วงที่รับ (%.1f ถึง %.1f)\n", FAKE_NAMES[idx], x, FAKE_LO[idx], FAKE_HI[idx]);
          bad = true;
          break;
        }
        v[idx] = x;
      }
      bool any = false;
      for (int i = 0; i < 5; i++) if (!isnan(v[i])) any = true;
      if (!bad && !any) { Serial.println("fake: ต้องระบุอย่างน้อย 1 ค่า (ไม่ใช่ - ทั้งหมด)"); bad = true; }
      if (!bad) {
        fakeDp1 = v[0]; fakeDp3 = v[1]; fakeRh = v[2]; fakeT = v[3]; fakeHour = v[4];
        fakeOn = true;
        fakeUntil = millis() + FAKE_MS;
        char b[5][16];
        Serial.printf("fake: dp1h=%s dp3h=%s rh=%s t=%s hour=%s นาน %lu นาที (ข้อมูลที่ส่งขึ้น cloud จะติด ai_test=true)\n",
                      fakeStr(b[0], 16, fakeDp1, "%.2f"), fakeStr(b[1], 16, fakeDp3, "%.2f"),
                      fakeStr(b[2], 16, fakeRh, "%.1f"),  fakeStr(b[3], 16, fakeT, "%.1f"),
                      fakeStr(b[4], 16, fakeHour, "%.2f"), (unsigned long)(FAKE_MS / 60000UL));
        aiTick();
      }
    } else {
      Serial.println("usage: fake <dp1h> <dp3h> [rh] [t] [hour]  เช่น fake -1.5 -3.0 90 27 16:30  | ข้ามช่อง: fake -1.5 -3.0 - - 16:30  | ใส่ชื่อ: fake rh=90 hour=16:30 | fake off");
    }
  } else {
    Serial.println("คำสั่งไม่รู้จัก: พิมพ์ help ดูรายการ (ai | fake <dp1h> <dp3h> [rh] [t] [hour] | fake off | ...)");
  }
#else
  Serial.println("ยังไม่มี include/rain_model.h จึงปิดส่วน AI");
#endif
}

void handleSerial() {
  if (!Serial.available()) return;
  String cmd = Serial.readStringUntil('\n');
  cmd.trim();
  if (cmd.length() == 0) return;
  execCommand(cmd);
}

// ---------- คำสั่งระยะไกล: เว็บ -> NETPIE @msg -> gateway [-> ESP-NOW -> node] ----------
// topic ลงท้าย /node = ส่งต่อให้ node, อย่างอื่น (เช่น @msg/cmd) = คำสั่งของ gateway เอง
// ผลลัพธ์ = ทุกบรรทัดที่ Serial จะพิมพ์ในช่วงที่ดักไว้ ส่งกลับขึ้น Shadow เป็น reply_id / reply_from / reply_cmd / reply
#define REPLY_MAX_BYTES        700
#define NODE_REPLY_TIMEOUT_MS  15000UL    // คำสั่ง s ของ node ใช้ ~10 วินาที

static bool     gwReplyPending = false;   // กำลังดักผลคำสั่งของ gateway อยู่
static uint32_t gwReplyEnd = 0;
static String   gwReplyCmd;
static uint32_t replyId = 0;

static bool     nodeWait = false;         // รอคำตอบจาก node
static uint16_t nodeCmdId = 0, nodeWaitId = 0;
static uint32_t nodeWaitEnd = 0;
static uint8_t  nodeNextIdx = 0;
static String   nodeReplyBuf, nodeReplyCmd;

// ส่งผลขึ้น Shadow (ฟิลด์ reply* ไม่ชนกับข้อมูลเซนเซอร์ เพราะ Shadow merge ทีละฟิลด์)
void publishReply(const char *from, const String &cmd, String text) {
  if (!mqtt.connected()) return;
  if (text.length() == 0) text = "(ไม่มีข้อความตอบกลับ)";
  if (text.length() > REPLY_MAX_BYTES) {
    unsigned cut = REPLY_MAX_BYTES;
    while (cut > 0 && (((uint8_t)text[cut]) & 0xC0) == 0x80) cut--;   // ไม่ตัดกลางตัวอักษร UTF-8
    text = text.substring(0, cut) + "\n...(ตัด)";
  }
  JsonDocument doc;
  JsonObject d = doc["data"].to<JsonObject>();
  d["reply_id"]   = ++replyId;
  d["reply_from"] = from;
  d["reply_cmd"]  = cmd;
  d["reply"]      = text;
  String out;
  serializeJson(doc, out);
  mqtt.publish("@shadow/data/update", out.c_str());
}

void flushGwReply() {
  String t = Serial.captureTake();
  publishReply("gateway", gwReplyCmd, t);
  gwReplyPending = false;
}

void sendToNode(const String &cmd) {
  if (nodeWait) {                                        // คำสั่งก่อนหน้ายังไม่จบ
    publishReply("node", nodeReplyCmd, nodeReplyBuf.length() ? nodeReplyBuf : String("(ถูกแทนที่ด้วยคำสั่งใหม่ก่อนได้คำตอบ)"));
    nodeWait = false;
  }
  if (!haveNodeMac) {
    publishReply("node", cmd, "gateway ยังไม่เคยได้รับแพ็กเก็ตจาก node (ยังไม่รู้ MAC) รอสักครู่แล้วลองใหม่");
    return;
  }
  if (cmd.length() >= CMD_TEXT_MAX) {
    publishReply("node", cmd, "คำสั่งยาวเกินไป");
    return;
  }
  if (!esp_now_is_peer_exist(nodeMac)) {
    esp_now_peer_info_t p = {};
    memcpy(p.peer_addr, nodeMac, 6);
    p.channel = 0;                                       // 0 = ใช้ช่องเดียวกับ Wi-Fi ที่เชื่อมอยู่
    p.ifidx = WIFI_IF_STA;
    p.encrypt = false;
    if (esp_now_add_peer(&p) != ESP_OK) {
      publishReply("node", cmd, "เพิ่ม peer ของ node ไม่สำเร็จ");
      return;
    }
  }
  CmdMsg c = {};
  c.magic = MSG_CMD;
  c.key = (uint32_t)CMD_KEY;
  c.id = ++nodeCmdId;
  strlcpy(c.text, cmd.c_str(), sizeof(c.text));
  nodeReplyBuf = "";
  nodeReplyCmd = cmd;
  nodeNextIdx = 0;
  if (esp_now_send(nodeMac, (uint8_t *)&c, sizeof(c)) != ESP_OK) {
    publishReply("node", cmd, "ส่งคำสั่งไป node ไม่สำเร็จ (ESP-NOW)");
    return;
  }
  nodeWait = true;
  nodeWaitId = c.id;
  nodeWaitEnd = millis() + NODE_REPLY_TIMEOUT_MS;
  Serial.printf("NODE: ส่งคำสั่ง '%s' id=%u แล้ว รอคำตอบ\n", cmd.c_str(), (unsigned)c.id);
}

void handleRemote(bool toNode, String cmd) {
  cmd.replace("\"", "");
  cmd.trim();
  if (cmd.length() == 0) return;
  if (gwReplyPending) flushGwReply();                    // คำสั่งก่อนหน้ายังดักอยู่ ส่งผลออกไปก่อน
  if (toNode) { sendToNode(cmd); return; }

  Serial.printf("[REMOTE] %s\n", cmd.c_str());           // echo ลง Serial จริง (ก่อนเริ่มดัก)
  Serial.captureStart();
  gwReplyCmd = cmd;
  execCommand(cmd);
  // คำสั่งที่สั่งให้ servo หมุนจะพิมพ์ผลต่อภายหลัง (act_task) จึงดักนานกว่า
  bool slow = cmd.startsWith("jog") || cmd.startsWith("sun") || cmd.startsWith("shade") ||
              cmd.startsWith("open") || cmd.startsWith("close");
  gwReplyEnd = millis() + (slow ? 3200UL : 700UL);
  gwReplyPending = true;
}

// ข้อความจาก NETPIE (@msg/#)
void onMqttMsg(char *topic, uint8_t *payload, unsigned int len) {
  String s;
  for (unsigned int i = 0; i < len && i < (unsigned)(CMD_TEXT_MAX - 1); i++) s += (char)payload[i];
  bool toNode = String(topic).endsWith("/node");
  Serial.printf("MQTT msg [%s] %s\n", topic, s.c_str());
  handleRemote(toNode, s);                               // ไม่พิมพ์/ส่งผลใน callback ให้ loop() จัดการต่อ
}

// เรียกใน loop(): ส่งผลของ gateway เมื่อครบช่วงดัก, ประมวลผลคำตอบจาก node, ตรวจ timeout, รีบูต
void handleRemoteTimers() {
  uint32_t now = millis();
  if (gwReplyPending && (int32_t)(now - gwReplyEnd) >= 0) flushGwReply();

  ReplyMsg r;
  while (xQueueReceive(qr, &r, 0) == pdTRUE) {
    if (!nodeWait || r.id != nodeWaitId) continue;       // คำตอบเก่า/ไม่ได้รอ
    if (r.idx != nodeNextIdx) nodeReplyBuf += "\n[ขาดบางส่วน]";
    uint8_t n = r.len > REPLY_CHUNK ? REPLY_CHUNK : r.len;
    nodeReplyBuf.concat(r.text, n);
    nodeNextIdx = r.idx + 1;
    if ((int)r.idx + 1 >= (int)r.total) {
      publishReply("node", nodeReplyCmd, nodeReplyBuf);
      nodeWait = false;
    }
  }
  if (nodeWait && (int32_t)(now - nodeWaitEnd) >= 0) {
    publishReply("node", nodeReplyCmd,
                 nodeReplyBuf.length() ? nodeReplyBuf + "\n[ได้ไม่ครบ]"
                                       : String("node ไม่ตอบภายใน 15 วินาที (ปิดอยู่ / ช่อง Wi-Fi ไม่ตรง / CMD_KEY ไม่ตรง / ยังไม่ได้อัปโหลดโค้ดใหม่)"));
    nodeWait = false;
  }

  if (rebootAt && (int32_t)(now - rebootAt) >= 0) ESP.restart();
}

// ---------- แจ้งเตือน Discord (M6) ----------
// notifyWatch() เทียบสถานะกับรอบก่อน แล้วส่งข้อความเฉพาะตอน "เปลี่ยน" (ไม่ส่งซ้ำทุกรอบ)
// ตัว cooldown ต่อประเภทอยู่ใน discord_notify.h ส่วนการส่งจริงทำใน notify_task
#define NODE_OFFLINE_MS 30000UL           // node เงียบเกินนี้ = ถือว่าออฟไลน์
static char nodeIdStr[9] = "";            // node_id ล่าสุด (ไว้ใส่ในข้อความ)

static const char *resetReasonStr() {
  switch (esp_reset_reason()) {
    case ESP_RST_POWERON:  return "เสียบไฟ/เปิดเครื่อง";
    case ESP_RST_EXT:      return "กดปุ่ม EN";
    case ESP_RST_SW:       return "รีบูตด้วยซอฟต์แวร์";
    case ESP_RST_PANIC:    return "โปรแกรมพัง (panic)";
    case ESP_RST_INT_WDT:
    case ESP_RST_TASK_WDT:
    case ESP_RST_WDT:      return "watchdog";
    case ESP_RST_BROWNOUT: return "ไฟตก (brownout)";
    default:               return "ไม่ทราบ";
  }
}

// ตอนนี้ถ้ามีเหตุให้เข้าที่ร่ม ราวจะทำอะไร (ให้ตรงกับ rackDecide()/actTask() จริง)
static const char *shadeOutcome() {
  if (rackEstop)                                 return "แต่ e-stop อยู่ ราวไม่ขยับ";
  if (rackPos == POS_SHADE)                      return "ราวอยู่ที่ร่มแล้ว";
  if (rackManual && rackManualWant != POS_SHADE) return "แต่อยู่โหมดมือ (สั่ง sun) ราวไม่เข้าที่ร่มเอง";
  if (rackPos == POS_UNKNOWN && !rackManual)     return "แต่ตำแหน่งราวไม่แน่นอน ราวไม่ขยับเอง (ต้อง sync)";
  return "ราวกำลังเข้าที่ร่ม";
}

static void notifyWatch() {
  static bool first = true;
  static bool prevRain = false, prevAdvice = false, prevEstop = false, nodeOffSent = false;
  uint32_t now = millis();
  bool advice = aiAdvice;
  bool estop = rackEstop;

  if (first) {                            // รอบแรก แค่จำสถานะ ไม่ส่งอะไร
    first = false;
    prevRain = rainState; prevAdvice = advice; prevEstop = estop;
    return;
  }

  // 1) ตรวจพบฝนที่เซนเซอร์
  if (rainState && !prevRain)
    notifyf(NE_RAIN, "🌧️ ตรวจพบฝนที่เซนเซอร์ (rain_raw=%d) %s", rainRaw, shadeOutcome());
  prevRain = rainState;

  // 2) AI แนะนำให้เข้าที่ร่ม (ขอบขึ้น) ถ้าเป็นเพราะฝนจริงอยู่แล้วข้อความข้างบนครอบคลุมแล้ว
#if HAVE_RAIN_MODEL
  if (advice && !prevAdvice && !rainState && aiReady)
    notifyf(NE_AI, "🤖 AI ทำนายว่าฝนอาจตกใน 1 ชั่วโมงข้างหน้า (โอกาส %.0f%% เกณฑ์เข้าที่ร่ม %.0f%%)%s %s",
            aiP * 100.0f, rainAi.on() * 100.0f, fakeOn ? " [ค่าจำลองเพื่อเดโม ไม่ใช่เซนเซอร์จริง]" : "", shadeOutcome());
#endif
  prevAdvice = advice;
  (void)prevAdvice;                       // ไม่ได้ใช้เมื่อไม่มี rain_model.h

  // 3) ราวหมุนถึงตำแหน่งจริง (ไม่นับ sync เพราะไม่ได้หมุน)
  uint8_t arr = rackArrived;
  if (arr != 0xFF) {
    rackArrived = 0xFF;
    if (arr == POS_SHADE) {
      notifyf(NE_SHADE, "☂️ ราวเข้าที่ร่มแล้ว%s", rackManual ? " (สั่งมือ)" : "");
    } else if (arr == POS_SUN) {
#if RACK_USE_AI
      const char *why = "โหมดอัตโนมัติ: ไม่มีฝนและ AI ไม่แนะนำให้อยู่ร่มแล้ว";
#else
      const char *why = "โหมดอัตโนมัติ: ไม่มีฝนแล้ว";
#endif
      notifyf(NE_SUN, "☀️ ราวออกไปตากแล้ว (%s)", rackManual ? "สั่งมือ" : why);
    }
  }

  // 4) e-stop สั่ง/ปล่อย (servo ติดขัดตรวจเองไม่ได้ ไม่มีเซนเซอร์กระแส/limit switch)
  if (estop != prevEstop) {
    if (estop)
      notifyf(NE_ESTOP, "🛑 E-STOP: ราวหยุดทันที (ตำแหน่ง: %s) สั่ง release เพื่อปล่อย",
              rackMoving ? "กำลังหมุนอยู่ ตำแหน่งจะไม่แน่นอน" : posName(rackPos));
    else
      notifyf(NE_ESTOP, "✅ ปล่อย e-stop แล้ว (ตำแหน่งราว: %s)", posName(rackPos));
    prevEstop = estop;
  }

  // 5) node เงียบ/กลับมา (เริ่มนับหลังเคยได้แพ็กเก็ตอย่างน้อย 1 ครั้ง)
  bool offline = (nodePktMs != 0) && ((uint32_t)(now - nodePktMs) > NODE_OFFLINE_MS);
  if (offline && !nodeOffSent) {
    nodeOffSent = true;
    notifyf(NE_NODE_OFF, "⚠️ node %s ไม่ส่งข้อมูลมา %lu วินาทีแล้ว (ไฟดับ? ช่อง Wi-Fi เปลี่ยน?)",
            nodeIdStr[0] ? nodeIdStr : "?", (unsigned long)((uint32_t)(now - nodePktMs) / 1000UL));
  } else if (!offline && nodeOffSent) {
    nodeOffSent = false;
    notifyf(NE_NODE_ON, "✅ node %s กลับมาออนไลน์", nodeIdStr[0] ? nodeIdStr : "?");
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
    mqtt.subscribe("@msg/#");        // คำสั่งจากเว็บ/dashboard (sun, shade, auto, estop, release)
  } else {
    Serial.printf("MQTT failed rc=%d\n", mqtt.state());
    delay(2000);
  }
}

// ---------- OTA: อัปโหลดโค้ดผ่าน Wi-Fi (เฉพาะ gateway) ----------
#ifndef OTA_PASS
#error "ใส่ #define OTA_PASS \"รหัสผ่าน\" ใน include/secrets.h (ห้าม commit)"
#endif
#define OTA_HOSTNAME "drywise-gw"
static bool otaStarted = false;
static bool otaPrevEstop = false;

static void otaBegin() {
  ArduinoOTA.setHostname(OTA_HOSTNAME);
  ArduinoOTA.setPassword(OTA_PASS);
  ArduinoOTA.onStart([]() {
    otaPrevEstop = rackEstop;
    rackEstopNow();                       // หยุด servo ก่อนเริ่มเขียนแฟลช (ปลุก act_task ผ่าน event group)
    Serial.println("OTA: เริ่มอัปโหลด (หยุด servo)");
  });
  ArduinoOTA.onEnd([]() { Serial.println("OTA: เสร็จ กำลังรีบูต"); });
  ArduinoOTA.onError([](ota_error_t e) {
    rackEstop = otaPrevEstop;             // อัปโหลดล้มเหลว: คืนสถานะ e-stop เดิม
    rackKick();
    Serial.printf("OTA: error %u\n", (unsigned)e);
  });
  ArduinoOTA.begin();
  otaStarted = true;
  Serial.printf("OTA: พร้อม host=%s.local ip=%s\n", OTA_HOSTNAME, WiFi.localIP().toString().c_str());
}

// เรียกใน loop(): เริ่ม OTA เมื่อ Wi-Fi ต่อแล้ว แล้วคอยรับ
static void otaTick() {
  if (WiFi.status() != WL_CONNECTED) return;
  if (!otaStarted) otaBegin();
  ArduinoOTA.handle();
}

void setup() {
  Serial.begin(115200);
  delay(1000);
  Serial.skipPrefix(0, "BH1750 lux=");     // บรรทัดที่พิมพ์ถี่ ไม่ต้องเอาไปปนในผลคำสั่ง
  Serial.skipPrefix(1, "{\"data\"");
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
  mqtt.setBufferSize(1536);
  mqtt.setCallback(onMqttMsg);

  q = xQueueCreate(10, sizeof(Msg));
  qr = xQueueCreate(6, sizeof(ReplyMsg));
  replyId = esp_random() & 0xFFFFF;   // เริ่มคนละเลขทุกครั้งที่บูต เว็บจะได้แยกคำตอบเก่า/ใหม่ได้
  if (esp_now_init() != ESP_OK) Serial.println("ESP-NOW init failed");
  esp_now_register_recv_cb(onRecv);

  notifyBegin();
  notifyf(NE_BOOT, "🟢 DryWise gateway เริ่มทำงาน (สาเหตุ: %s | ราว: %s | AI: %s)", resetReasonStr(), posName(rackPos),
#if HAVE_RAIN_MODEL
          "พร้อม"
#else
          "ปิด (ไม่มี rain_model.h)"
#endif
          );
  senseBegin();                       // sense_task + เปิด ISR e-stop/DO ฝน (E1/E2)
}

void loop() {
  connectWifi();
  otaTick();
  startNtp();
  connectMqtt();
  mqtt.loop();
  handleSerial();
  handleRemoteTimers();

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

  if (now - lastRain >= 500) {          // อ่านฝน + rackDecide() ย้ายไป sense_task แล้ว ที่นี่แค่ตรวจสถานะเพื่อแจ้ง Discord
    lastRain = now;
    notifyWatch();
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
    nodePktMs = millis();
    size_t idn = sizeof(m.node_id);
    if (idn > sizeof(nodeIdStr) - 1) idn = sizeof(nodeIdStr) - 1;
    memcpy(nodeIdStr, m.node_id, idn);
    nodeIdStr[idn] = 0;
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