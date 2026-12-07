
#include <Arduino.h>
#include <ESP32Servo.h>

Servo myServo;

const int servoPin = 13;

// ปรับค่าตาม Servo จริง
const int STOP = 90;
const int CW = 1;
const int CCW = 179;

void setup() {
  Serial.begin(115200);

  myServo.setPeriodHertz(50);
  myServo.attach(servoPin, 1000, 2000);

  myServo.write(STOP);
  delay(1000);
}

void loop() {
  // หมุนไปทางหนึ่ง 500 ms
  myServo.write(CW);
  delay(740);

  // หยุด
  myServo.write(STOP);
  delay(2000);

  // หมุนกลับ 500 ms
  myServo.write(CCW);
  delay(750);

  // หยุด
  myServo.write(STOP);
  delay(2000);
}
