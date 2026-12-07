# ml/ : เทรนโมเดลทำนายฝน (Open-Meteo -> MLP -> C header สำหรับ ESP32)

โฟลเดอร์นี้อยู่นอก `src/` จึงไม่ถูก PlatformIO build

## ขั้นตอน (PowerShell)

```powershell
cd C:\Embedded\Project\ProjectEmbeded\ml
python -m venv .venv
.venv\Scripts\python.exe -m pip install -r requirements.txt

# 1) ดึงข้อมูลรายชั่วโมงย้อนหลัง 3 ปี (เปลี่ยน lat/lon เป็นพิกัดที่ติดตั้งจริง)
.venv\Scripts\python.exe fetch_openmeteo.py --lat 13.75 --lon 100.50

# 2) เทรน + ประเมิน + export
.venv\Scripts\python.exe train_rain_model.py --plots
```

ใช้ `.venv\Scripts\python.exe` ตรง ๆ เพื่อไม่ต้อง activate (กัน PowerShell ติดเรื่อง ExecutionPolicy)

## ตัวเลือกที่ใช้บ่อยของ `train_rain_model.py`

| ตัวเลือก | ความหมาย |
|---|---|
| `--split blocks` (ค่าเริ่มต้น) / `--split chrono` | แบ่งเป็นบล็อก 7 วันแล้วสุ่มแจก (ทุกฤดูอยู่ในทุกชุด) / แบ่งตามเวลาเรียงต่อกัน |
| `--select precision --target-precision 0.5` (ค่าเริ่มต้น) | เลือกเกณฑ์ ON ต่ำสุดที่ precision บน validation ถึงเป้าหมาย |
| `--select alarms --max-alarm-hours 4` | เลือกเกณฑ์ ON ต่ำสุดที่เตือนไม่เกิน 4 ชั่วโมงต่อวัน |
| `--select f1` | วิธีเดิม (F1 สูงสุด) |
| `--off-ratio 0.5` | OFF = ON x 0.5 |
| `--ablation-seeds 5` / `--no-ablation` | จำนวน seed ของตาราง ablation / ข้ามตารางนี้ |
| `--rain-threshold 0.05` | นับชั่วโมงที่ฝน 0.1 mm เป็นฝนด้วย |

## ผลลัพธ์ใน `out/`

| ไฟล์ | คืออะไร |
|---|---|
| `rain_model.h` | น้ำหนักโมเดล + ฟังก์ชัน `rain_predict()` + เกณฑ์ `RAIN_P_ON` / `RAIN_P_OFF` ก๊อปไปไว้ที่ `include/` |
| `report.md` | ตารางผลเทียบ baseline, ผลที่แต่ละเกณฑ์, ความสำคัญของฟีเจอร์ วางลงรายงานได้ |
| `metrics.json` | ตัวเลขทั้งหมดแบบเครื่องอ่านได้ |
| `model.joblib` | โมเดลของ sklearn (ใช้ทดสอบต่อใน Python) |
| `pr_curve.png`, `calibration.png` | กราฟ (เมื่อใส่ `--plots`) |

## ลำดับฟีเจอร์ที่ต้องส่งเข้า `rain_predict()`

`dp1h, dp3h, t_c, rh, hour_sin, hour_cos` (ถ้าเทรนด้วย `--use-rain-now` จะมี `rain_now` ต่อท้าย)

- `dp1h`, `dp3h` = ความกดตอนนี้ลบความกดเมื่อ 1 / 3 ชม. ก่อน (hPa) จาก BMP280 + ประวัติใน NVS
- `t_c`, `rh` = DHT22
- `hour_sin = sin(2*pi*h/24)`, `hour_cos = cos(2*pi*h/24)` โดย h คือชั่วโมงเวลาท้องถิ่น (UTC+7) จาก NTP

## ข้อควรระวัง

- ข้อมูลเทรนเป็น reanalysis ไม่ใช่เกจวัดฝน และไม่ใช่ข้อมูลจากเซนเซอร์ของเรา
- ไม่ใช้ความกดสัมบูรณ์เป็นฟีเจอร์ (BMP280 กับกริด 9 กม. ต่างกันได้ 1-2 hPa)
- เกณฑ์ ON/OFF ที่สคริปต์เลือกมาจาก validation ไม่ใช่ 0.6/0.3 ตายตัว ดู `report.md`
