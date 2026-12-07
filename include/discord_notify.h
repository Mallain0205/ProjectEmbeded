#pragma once
// discord_notify.h  แจ้งเตือน Discord ผ่าน webhook (M6)
//
// วางไว้ที่ include/discord_notify.h และ #include ใน src/gateway/main.cpp "ก่อน" remote_console.h
// (ไฟล์นี้ใช้ Serial จริงของบอร์ด ไม่ผ่าน Console ที่ดักผลคำสั่ง เพราะพิมพ์จาก notify_task คนละ task กับ loop())
//
// การทำงาน
//   - loop() เรียก notifySend()/notifyf() ซึ่งแค่ใส่ข้อความลงคิว (ไม่แตะเครือข่าย จึงไม่หน่วง loop/servo)
//   - notify_task (ปักที่ core 0, priority 1 ต่ำกว่า act_task) ดึงจากคิวแล้วทำ HTTPS POST ไป webhook
//   - cooldown ต่อประเภทเหตุการณ์ (ตาราง NOTIFY_COOLDOWN_MS) กันข้อความรัวตอนค่าเซนเซอร์กระพริบ
//   - Wi-Fi หลุด: ถือข้อความไว้รอสูงสุด DISCORD_WIFI_WAIT_MS ถ้าไม่กลับมาก็ทิ้ง (นับใน discordFail)
//   - 429 (rate limit): รอตาม Retry-After แล้วลองใหม่  4xx อื่น (เช่น 401/404 = webhook ผิด/ถูกลบ): ไม่ลองซ้ำ
//   - TLS ใช้ setInsecure() = ไม่ตรวจใบรับรอง (ต้นแบบ ต้องระบุในรายงาน ถ้าทำ E5 ให้เปลี่ยนเป็น setCACert)
// ข้อจำกัด: notifySend()/notifyf() เรียกจาก task เดียว (loop) เท่านั้น ไม่มี mutex
#include <Arduino.h>
#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <HTTPClient.h>
#include <stdarg.h>
#include <string.h>
#include "secrets.h"

#ifndef DISCORD_WEBHOOK_URL
#define DISCORD_WEBHOOK_URL ""     // secrets.h เก่าที่ยังไม่มีบรรทัดนี้ -> ปิดการแจ้งเตือน ไม่ให้ build ล้ม
#endif

#define DISCORD_TEXT_MAX       480        // ไบต์ (ภาษาไทย 3 ไบต์/ตัว ~150 ตัวอักษร) Discord จำกัด 2000 ตัวอักษร
#define DISCORD_QUEUE_LEN      6
#define DISCORD_STACK_BYTES    10240      // TLS handshake กิน stack เยอะ ดูค่า "stack เหลือต่ำสุด" ในบรรทัด DISCORD: แล้วลดได้
#define DISCORD_MIN_HEAP       40000      // ต้องมีก้อน heap ว่างต่อเนื่องอย่างน้อยเท่านี้ถึงจะเริ่ม TLS (ค่าประมาณ ยังไม่ได้วัดบนบอร์ด)
#define DISCORD_WIFI_WAIT_MS   60000UL
#define DISCORD_TRIES          3

enum NotifyEvt : uint8_t {
  NE_BOOT = 0, NE_RAIN, NE_AI, NE_SHADE, NE_SUN, NE_ESTOP, NE_NODE_OFF, NE_NODE_ON, NE_TEST, NE_COUNT
};

// 0 = ไม่หน่วง (เหตุการณ์ที่ต้องรู้ทุกครั้ง หรือมี state machine กันกระพริบอยู่แล้ว)
static const uint32_t NOTIFY_COOLDOWN_MS[NE_COUNT] = {
  0,         // NE_BOOT
  60000UL,   // NE_RAIN
  60000UL,   // NE_AI
  60000UL,   // NE_SHADE
  60000UL,   // NE_SUN
  0,         // NE_ESTOP (สั่ง/ปล่อย)
  0,         // NE_NODE_OFF (มีเกณฑ์ 30 วินาทีกันกระพริบแล้ว)
  0,         // NE_NODE_ON
  0,         // NE_TEST
};

struct DiscordMsg { char text[DISCORD_TEXT_MAX]; };

static QueueHandle_t discordQ = nullptr;
static uint32_t discordLastMs[NE_COUNT];
static bool     discordSentOnce[NE_COUNT];
static volatile uint32_t discordOk = 0;        // ส่งสำเร็จ (200/204)
static volatile uint32_t discordFail = 0;      // ส่งไม่สำเร็จหลังลองครบ
static volatile uint32_t discordCooled = 0;    // ถูกข้ามเพราะ cooldown
static volatile uint32_t discordDropped = 0;   // ถูกทิ้งเพราะคิวเต็ม
static volatile int      discordLastCode = 0;
static volatile uint32_t discordLastMsOk = 0;  // เวลา (ms) ที่ใช้ POST ครั้งล่าสุด (ใช้เป็น metric latency)

static bool discordStarts(const char *s, const char *prefix) {
  return strncmp(s, prefix, strlen(prefix)) == 0;
}

// true = URL ดูเหมือน webhook จริง (ไม่ใช่ค่าตัวอย่าง xxxx/yyyy ในไฟล์ example)
static bool discordConfigured() {
  const char *u = DISCORD_WEBHOOK_URL;
  return (discordStarts(u, "https://discord.com/api/webhooks/") ||
          discordStarts(u, "https://discordapp.com/api/webhooks/")) &&
         strstr(u, "xxxx/yyyy") == nullptr;
}

// ตัดตัวอักษร UTF-8 ที่ถูกตัดครึ่งท้ายสตริงทิ้ง (เกิดเมื่อข้อความยาวเกินบัฟเฟอร์)
static void utf8Trim(char *s) {
  size_t n = strlen(s);
  if (n == 0) return;
  size_t i = n;
  while (i > 0 && ((uint8_t)s[i - 1] & 0xC0) == 0x80) i--;   // ถอยผ่านไบต์ต่อ ไปหาไบต์นำ
  if (i == 0) return;
  uint8_t lead = (uint8_t)s[i - 1];
  size_t need = lead >= 0xF0 ? 4 : (lead >= 0xE0 ? 3 : (lead >= 0xC0 ? 2 : 1));
  if (n - (i - 1) < need) s[i - 1] = 0;
}

// สร้าง JSON {"content": "..."} เอง (ไม่พึ่ง ArduinoJson) UTF-8 ส่งผ่านตรง ๆ
// allowed_mentions.parse = [] กัน @everyone/@here/@role ในข้อความทำให้เด้งเตือนคนทั้งเซิร์ฟเวอร์
static void discordJson(const char *text, String &out) {
  out = "{\"allowed_mentions\":{\"parse\":[]},\"content\":\"";
  for (const char *p = text; *p; p++) {
    uint8_t c = (uint8_t)*p;
    switch (c) {
      case '"':  out += "\\\""; break;
      case '\\': out += "\\\\"; break;
      case '\n': out += "\\n";  break;
      case '\t': out += "\\t";  break;
      default:
        if (c >= 0x20) out += (char)c;     // ตัวควบคุมอื่นทิ้ง
    }
  }
  out += "\"}";
}

// คืนรหัส HTTP (204 = สำเร็จ, 429 = rate limit, <0 = ต่อไม่ได้) เรียกจาก notify_task เท่านั้น (บล็อกได้หลายวินาที)
static int discordPost(const char *text, uint32_t *retryMs) {
  *retryMs = 0;
  WiFiClientSecure client;
  client.setInsecure();
  HTTPClient http;
  http.setConnectTimeout(5000);
  http.setTimeout(8000);
  const char *keys[] = {"Retry-After"};
  http.collectHeaders(keys, 1);
  if (!http.begin(client, DISCORD_WEBHOOK_URL)) return -1;
  http.addHeader("Content-Type", "application/json; charset=utf-8");
  String body;
  discordJson(text, body);
  int code = http.POST(body);
  if (code == 429 && http.hasHeader("Retry-After")) {
    float s = http.header("Retry-After").toFloat();
    if (s > 0) *retryMs = (uint32_t)(s * 1000.0f) + 200;
  }
  http.end();
  return code;
}

static void discordTask(void *) {
  DiscordMsg m;
  for (;;) {
    if (xQueueReceive(discordQ, &m, portMAX_DELAY) != pdTRUE) continue;
    bool done = false;
    int code = 0;
    uint32_t t0 = millis();
    for (int attempt = 0; attempt < DISCORD_TRIES && !done; attempt++) {
      while (WiFi.status() != WL_CONNECTED && (uint32_t)(millis() - t0) < DISCORD_WIFI_WAIT_MS)
        vTaskDelay(pdMS_TO_TICKS(1000));
      if (WiFi.status() != WL_CONNECTED) { code = -100; break; }       // Wi-Fi ไม่กลับมา
      size_t big = ESP.getMaxAllocHeap();
      if (big < DISCORD_MIN_HEAP) {
        Serial.printf("DISCORD: heap ว่างต่อเนื่อง %u < %u ข้าม TLS รอบนี้\n", (unsigned)big, (unsigned)DISCORD_MIN_HEAP);
        code = -101;
        vTaskDelay(pdMS_TO_TICKS(2000));
        continue;
      }
      uint32_t retryMs = 0;
      uint32_t t1 = millis();
      code = discordPost(m.text, &retryMs);
      uint32_t dt = (uint32_t)(millis() - t1);
      discordLastCode = code;
      if (code == 200 || code == 204) {
        discordOk++;
        discordLastMsOk = dt;
        done = true;
        Serial.printf("DISCORD: ส่งแล้ว (HTTP %d, %lu ms, stack เหลือต่ำสุด %u ไบต์)\n",
                      code, (unsigned long)dt, (unsigned)uxTaskGetStackHighWaterMark(nullptr));
      } else if (code == 429) {
        if (retryMs == 0 || retryMs > 10000UL) retryMs = 3000UL;
        Serial.printf("DISCORD: ถูก rate limit (429) รอ %lu ms\n", (unsigned long)retryMs);
        vTaskDelay(pdMS_TO_TICKS(retryMs));
      } else if (code >= 400 && code < 500) {
        Serial.printf("DISCORD: HTTP %d ลองซ้ำไม่ช่วย (webhook ผิดหรือถูกลบ? สร้างใหม่แล้วใส่ secrets.h)\n", code);
        break;
      } else {
        Serial.printf("DISCORD: ส่งไม่สำเร็จ code=%d (%s) ลองใหม่\n", code,
                      code < 0 ? HTTPClient::errorToString(code).c_str() : "เซิร์ฟเวอร์ตอบผิดปกติ");
        vTaskDelay(pdMS_TO_TICKS(2000));
      }
    }
    if (!done) {
      discordFail++;
      Serial.printf("DISCORD: ทิ้งข้อความ (code ล่าสุด %d): %.60s...\n", code, m.text);
    }
  }
}

static void notifyBegin() {
  if (!discordConfigured()) {
    Serial.println("DISCORD: ยังไม่ได้ตั้ง DISCORD_WEBHOOK_URL ใน include/secrets.h (หรือยังเป็นค่าตัวอย่าง) จึงปิดการแจ้งเตือน");
    return;
  }
  discordQ = xQueueCreate(DISCORD_QUEUE_LEN, sizeof(DiscordMsg));
  if (!discordQ) { Serial.println("DISCORD: สร้างคิวไม่สำเร็จ"); return; }
  xTaskCreatePinnedToCore(discordTask, "notify_task", DISCORD_STACK_BYTES, nullptr, 1, nullptr, 0);
  Serial.println("DISCORD: พร้อม (notify_task)");
}

// ใส่ข้อความลงคิว คืน true ถ้าเข้าคิว (false = ปิดอยู่ / ติด cooldown / คิวเต็ม)
static bool notifySend(NotifyEvt evt, const char *text) {
  if (!discordQ) return false;
  uint32_t now = millis();
  uint32_t cd = NOTIFY_COOLDOWN_MS[evt];
  if (cd && discordSentOnce[evt] && (uint32_t)(now - discordLastMs[evt]) < cd) {
    discordCooled++;
    return false;
  }
  DiscordMsg m;
  strlcpy(m.text, text, sizeof(m.text));
  utf8Trim(m.text);
  if (xQueueSend(discordQ, &m, 0) != pdTRUE) {
    discordDropped++;
    return false;
  }
  discordSentOnce[evt] = true;
  discordLastMs[evt] = now;
  return true;
}

static bool notifyf(NotifyEvt evt, const char *fmt, ...) __attribute__((format(printf, 2, 3)));
static bool notifyf(NotifyEvt evt, const char *fmt, ...) {
  char buf[DISCORD_TEXT_MAX];
  va_list ap;
  va_start(ap, fmt);
  vsnprintf(buf, sizeof(buf), fmt, ap);
  va_end(ap);
  return notifySend(evt, buf);
}
