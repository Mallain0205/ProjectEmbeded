# DryWise: สั่งงาน gateway + node ระยะไกล (แทน Serial Monitor)

```
เว็บ (คอนโซล) --POST /api/cmd--> NETPIE @msg/cmd  --> gateway  (รันคำสั่งเอง)
                                 NETPIE @msg/node --> gateway --ESP-NOW--> node (รันคำสั่ง)
ผลลัพธ์: node --ESP-NOW--> gateway --> Shadow (reply_id, reply_from, reply_cmd, reply) --> เว็บ
```

ทุกบรรทัดที่ `Serial.printf/println` พิมพ์ระหว่างรันคำสั่ง จะถูกดักเก็บ (`include/remote_console.h`) แล้วส่งกลับขึ้นเว็บ ไม่ต้องแก้ `Serial.printf` เดิมสักจุด

## ไฟล์
| ไฟล์ | ทำอะไร |
|---|---|
| `include/messages.h` | `Msg` เดิม (ไม่เปลี่ยน) + `CmdMsg` / `ReplyMsg` + `CMD_KEY` |
| `include/remote_console.h` | ห่อ Serial ให้ดักข้อความได้ (include เป็นไฟล์สุดท้าย) |
| `include/secrets.example.h` | เพิ่ม `CMD_KEY` (ใส่ค่าของตัวเองใน `secrets.h`) |
| `src/node/main.cpp` | จาก `main_1.cpp` + รับคำสั่ง/ตอบกลับ, คำสั่งใหม่ `info` `reboot` |
| `src/gateway/main.cpp` | จาก `main.cpp` + `execCommand` / ส่งต่อไป node / ส่งผลขึ้น Shadow, คำสั่งใหม่ `info` `reboot` `help` |
| `web/app/api/cmd/route.ts` | รับ `{target, cmd}` ตรวจ allowlist + PIN แล้วส่งเข้า NETPIE |
| `web/components/CommandConsole.tsx` | ปุ่มลัด + ช่องพิมพ์ + ล็อกคำตอบ + E-STOP |
| `web/app/page.tsx` | จาก `page.tsx` + ดึง `reply_*` ทุกรอบ + วาง `<CommandConsole/>` |

## ขั้นตอน
1. `secrets.h` เพิ่ม `#define CMD_KEY 0x........UL` (ค่าสุ่มของตัวเอง ใช้ค่าเดียวกันทั้งสองบอร์ด — ไฟล์เดียวใช้ร่วมกันอยู่แล้ว)
2. คัดลอกไฟล์ใน `include/` และ `src/` ไปทับของเดิม แล้วอัปโหลด **ทั้งสองบอร์ด** (ต่อสายครั้งสุดท้าย)
3. เว็บ: คัดลอกไฟล์ใน `web/` ไปทับ, เพิ่มใน `lib/types.ts`
   ```ts
   reply?: string;
   reply_id?: number;
   reply_from?: string;
   reply_cmd?: string;
   ```
   ตั้ง `CMD_PIN=...` ใน `.env.local` (บน Vercel **จำเป็น** ไม่งั้น API ปฏิเสธ) แล้วรีสตาร์ต `npm run dev`
4. ถอดสาย USB ต่อ power bank ให้ทั้ง gateway และ node (servo ใช้ไฟ 5 V แยกตามเดิม)

## ทดสอบตามลำดับ (ยังไม่เคยรันบนบอร์ดจริง)
1. ยังต่อคอมอยู่: พิมพ์ `info` ใน Serial ของแต่ละบอร์ด ต้องทำงานเหมือนเดิม และ `rack` / `r` ยังใช้ได้
2. **ลิงก์ที่ยังไม่ยืนยัน:** เปิดคอนโซลเว็บ เลือก `gateway` กด `info` ถ้า Serial ของ gateway ขึ้น `MQTT msg [...]` แปลว่า REST `PUT /v2/device/message?topic=cmd` ถึง gateway
   ถ้าไม่ขึ้น: ลองส่งด้วยปุ่ม Publish Message บน NETPIE Dashboard (topic `cmd`) ถ้าอันนั้นขึ้นแต่ REST ไม่ขึ้น ให้สร้าง Device NETPIE ตัวที่สองสำหรับเว็บ (โน้ตข้อ 2.16 ระบุไว้ว่ายังไม่ได้ยืนยันเรื่องนี้)
3. กด `info` แล้วต้องเห็นคำตอบในล็อกภายใน ~2–4 วินาที (เว็บ poll ทุก 2 วินาที)
4. เลือก `node` กด `info` / `r` ต้องได้คำตอบ ถ้า "node ไม่ตอบภายใน 15 วินาที" เช็ก `WIFI_CH` ตรงกับ channel ที่ gateway พิมพ์, `CMD_KEY` ตรงกัน, อัปโหลดโค้ดใหม่ทั้งสองบอร์ดแล้ว
5. `s` บน node ใช้ ~10 วินาที (คำสั่งนี้อ่าน HX711 100 ครั้ง) ระหว่างนั้น node ไม่ส่งข้อมูลเซนเซอร์ — ปกติ
6. ทดสอบ `shade` / `sun` / `estop` / `release` จากเว็บ แล้วดู `rack_pos` เปลี่ยนใน dashboard

## คำสั่งที่เว็บส่งได้ (allowlist ใน route.ts)
- gateway: `sun open shade close auto estop stop release rack status sync sun|shade jog sun|shade <ms> scan lux ai info help reboot fake off fake <dp1h> <dp3h> [rh]`
- node: `t p r s x c<กรัม> info help reboot`

## ข้อจำกัดที่ต้องรู้
- ใช้ได้เฉพาะตอน gateway ต่อ Wi-Fi + NETPIE ได้ (ถ้าเน็ตหลุด สั่งอะไรไม่ได้รวมถึง e-stop บนเว็บ) ควรมีสวิตช์ตัดไฟ servo ด้วยมือ ตามโน้ตข้อ 2.16 / 4.9
- สมมติว่ามี node เดียว (gateway จำ MAC ของ node ล่าสุดที่ส่งข้อมูลมา) ถ้าเพิ่ม node ต้องเพิ่มการเลือกปลายทาง
- ความปลอดภัยเป็นระดับต้นแบบ: ESP-NOW ไม่เข้ารหัส ใช้เพียง `CMD_KEY` กันแพ็กเก็ตมั่ว ๆ และเว็บมี PIN + allowlist
- คำตอบมาทาง Shadow สูงสุด ~700 ไบต์ต่อคำสั่ง (ยาวกว่านั้นถูกตัด) และ node ตอบได้สูงสุด 4 แพ็กเก็ต
- `reboot` ของ gateway รีเซ็ตตัวนับ `lost` และถ้าดับเกิน ~12 นาที ประวัติความกดจะนับต่อเนื่องใหม่ (ปกติ reboot ใช้ไม่ถึง 1 นาที)
- power bank บางรุ่นตัดไฟอัตโนมัติเมื่อกระแสต่ำ (ESP32 กินไม่มาก) ถ้าบอร์ดดับเอง ให้ใช้รุ่นที่มีโหมดกระแสต่ำ/always-on
- อัปโหลดโค้ดครั้งถัดไปยังต้องต่อสาย (ยังไม่ได้ทำ OTA)
