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