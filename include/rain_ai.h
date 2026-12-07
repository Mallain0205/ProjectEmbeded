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
