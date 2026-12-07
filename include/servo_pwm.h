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
