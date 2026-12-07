#pragma once
// RemoteConsole: ห่อ Serial จริง (ยังพิมพ์ออก USB ตามเดิม) และ "ดักเก็บ" ข้อความที่พิมพ์ไว้ได้
// เอาไว้ส่งผลของคำสั่งกลับขึ้นเว็บ เหมือนดูใน Serial Monitor
//
// *** ต้อง #include ไฟล์นี้เป็นลำดับสุดท้ายของ #include ทั้งหมดในไฟล์ .cpp ***
// เพราะท้ายไฟล์มี  #define Serial Console  ทำให้ Serial.printf/println เดิมทุกจุดถูกดักโดยไม่ต้องแก้โค้ด
#include <Arduino.h>

class RemoteConsole : public Stream {
 public:
  using Print::write;

  void begin(unsigned long baud) {
    if (!mu_) mu_ = xSemaphoreCreateMutex();
    hw_.begin(baud);
  }

  // --- ส่วนที่ทำตัวเป็น Serial (อ่านจาก Serial จริง) ---
  int available() override { return hw_.available(); }
  int read() override { return hw_.read(); }
  int peek() override { return hw_.peek(); }
  size_t write(uint8_t c) override { return write(&c, 1); }
  size_t write(const uint8_t *buf, size_t n) override {
    size_t w = hw_.write(buf, n);
    if (capOn_ && mu_ && xSemaphoreTake(mu_, pdMS_TO_TICKS(20)) == pdTRUE) {
      for (size_t i = 0; i < n; i++) feed((char)buf[i]);
      xSemaphoreGive(mu_);
    }
    return w;
  }

  // --- ดักข้อความ ---
  // บรรทัดที่ขึ้นต้นด้วยข้อความที่ลงทะเบียนไว้ (ช่อง 0-3) จะไม่ถูกเก็บ ใช้กรองบรรทัดที่พิมพ์ถี่ ๆ
  void skipPrefix(int slot, const char *prefix) {
    if (slot >= 0 && slot < 4) skip_[slot] = prefix;
  }
  void captureStart() {
    if (!mu_) return;
    xSemaphoreTake(mu_, portMAX_DELAY);
    cap_ = "";
    line_ = "";
    capOn_ = true;
    xSemaphoreGive(mu_);
  }
  String captureTake() {
    String s;
    if (!mu_) return s;
    xSemaphoreTake(mu_, portMAX_DELAY);
    capOn_ = false;
    s = cap_;
    cap_ = "";
    line_ = "";
    xSemaphoreGive(mu_);
    return s;
  }

 private:
  static const size_t CAP_MAX = 1400;
  static const size_t CAPTURE_LINE_MAX = 400;

  void feed(char c) {
    if (c == '\r') return;
    if (c == '\n') { endLine(); return; }
    if (line_.length() < CAPTURE_LINE_MAX) line_ += c;
  }
  void endLine() {
    if (line_.length()) {
      bool skip = false;
      for (int i = 0; i < 4; i++)
        if (skip_[i] && line_.startsWith(skip_[i])) skip = true;
      if (!skip && cap_.length() + line_.length() + 1 <= CAP_MAX) {
        cap_ += line_;
        cap_ += '\n';
      }
    }
    line_ = "";
  }

  HardwareSerial &hw_ = Serial;      // ยังเป็น Serial จริงอยู่ตรงนี้ (macro ถูกประกาศท้ายไฟล์)
  SemaphoreHandle_t mu_ = nullptr;
  volatile bool capOn_ = false;
  String cap_, line_;
  const char *skip_[4] = {nullptr, nullptr, nullptr, nullptr};
};

static RemoteConsole Console;

#undef Serial
#define Serial Console
