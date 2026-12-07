#pragma once
#include <stdint.h>

// คีย์ร่วมของคำสั่งระยะไกล (ตั้งค่าจริงใน secrets.h ทั้งสองบอร์ดต้องใช้ค่าเดียวกัน)
#if __has_include("secrets.h")
#  include "secrets.h"
#endif
#ifndef CMD_KEY
#  define CMD_KEY 0xD17E0001UL   // ค่าเริ่มต้น ควรตั้งใน secrets.h ให้เป็นค่าของตัวเอง
#endif

// ---------- ข้อมูลเซนเซอร์ node -> gateway (ไม่เปลี่ยน, 25 ไบต์) ----------
typedef struct __attribute__((packed)) {
  char     node_id[8];
  uint32_t seq;
  float    w_g;     // น้ำหนักโดยประมาณ (g) -1 = ไม่มี HX711
  float    t_c;     // อุณหภูมิ (C)
  float    rh;      // ความชื้น (%)
  uint8_t  cloth;   // 1 = มีผ้า, 0 = ไม่มีผ้า, 255 = ไม่ทราบ
} Msg;

// ---------- คำสั่งระยะไกล ----------
// แยกจาก Msg ด้วยขนาดและไบต์แรก (Msg ขึ้นต้นด้วยตัวอักษร node_id จึงไม่ชน 0xC1/0xC2)
#define MSG_CMD         0xC1
#define MSG_REPLY       0xC2
#define CMD_TEXT_MAX    64      // ความยาวคำสั่งสูงสุด (รวม \0)
#define REPLY_CHUNK     192     // ข้อความตอบกลับต่อ 1 แพ็กเก็ต (ESP-NOW รับได้ไม่เกิน 250 ไบต์)

// gateway -> node
typedef struct __attribute__((packed)) {
  uint8_t  magic;               // MSG_CMD
  uint32_t key;                 // CMD_KEY
  uint16_t id;                  // เลขคำสั่ง (ใช้จับคู่คำตอบ)
  char     text[CMD_TEXT_MAX];
} CmdMsg;                       // 71 ไบต์

// node -> gateway (ตอบได้หลายชิ้น)
typedef struct __attribute__((packed)) {
  uint8_t  magic;               // MSG_REPLY
  uint32_t key;
  uint16_t id;                  // ตรงกับ CmdMsg.id
  uint8_t  idx;                 // ชิ้นที่ (เริ่มที่ 0)
  uint8_t  total;               // จำนวนชิ้นทั้งหมด
  uint8_t  len;                 // ไบต์ที่ใช้ใน text
  char     text[REPLY_CHUNK];
} ReplyMsg;                     // 202 ไบต์
