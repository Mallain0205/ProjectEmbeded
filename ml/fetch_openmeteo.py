#!/usr/bin/env python3
"""
ดึงข้อมูลรายชั่วโมงย้อนหลังจาก Open-Meteo Historical Weather API (/v1/archive)
แล้วบันทึกเป็น CSV สำหรับเทรนโมเดลทำนายฝน

ตัวแปรที่ดึง (รายชั่วโมง):
  temperature_2m, relative_humidity_2m, surface_pressure, precipitation
หมายเหตุ
  - precipitation ที่เวลา T คือฝนรวมของ "ชั่วโมงก่อนหน้า T" (ตามเอกสาร Open-Meteo)
  - ข้อมูล archive เป็น reanalysis (ความละเอียดราว 9-10 กม.) ไม่ใช่ค่าจากเกจวัดฝนจริง
  - ข้อมูลล่าสุดใน archive จะมาช้าประมาณ 5 วัน จึงตั้งค่าเริ่มต้นให้จบที่ "วันนี้ - 7 วัน"
  - ใช้ timezone Asia/Bangkok เพื่อให้ "ชั่วโมงของวัน" ตรงกับเวลาท้องถิ่น

ตัวอย่าง
  python fetch_openmeteo.py --lat 13.75 --lon 100.50
  python fetch_openmeteo.py --lat 14.07 --lon 100.60 --years 4 --out data/pathum.csv
"""
import argparse
import os
import sys
import time
from datetime import date, timedelta

import pandas as pd
import requests

URL = "https://archive-api.open-meteo.com/v1/archive"
HOURLY = ["temperature_2m", "relative_humidity_2m", "surface_pressure", "precipitation"]


def date_chunks(start: date, end: date, days: int = 365):
    cur = start
    while cur <= end:
        nxt = min(cur + timedelta(days=days - 1), end)
        yield cur, nxt
        cur = nxt + timedelta(days=1)


def fetch_chunk(lat, lon, start, end, tz, retries=4):
    params = {
        "latitude": lat,
        "longitude": lon,
        "start_date": start.isoformat(),
        "end_date": end.isoformat(),
        "hourly": ",".join(HOURLY),
        "timezone": tz,
    }
    last_err = None
    for attempt in range(retries):
        try:
            r = requests.get(URL, params=params, timeout=60)
            if r.status_code == 200:
                return r.json()
            last_err = f"HTTP {r.status_code}: {r.text[:200]}"
            if r.status_code not in (429, 500, 502, 503, 504):
                break  # error แบบแก้ด้วยการลองซ้ำไม่ได้ (เช่น พารามิเตอร์ผิด)
        except requests.RequestException as e:
            last_err = str(e)
        time.sleep(5 * (2 ** attempt))
    raise RuntimeError(f"ดึงข้อมูล {start} ถึง {end} ไม่สำเร็จ: {last_err}")


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--lat", type=float, default=13.75, help="ละติจูด (ค่าเริ่มต้น: กรุงเทพฯ ตอนกลาง ควรเปลี่ยนเป็นพิกัดที่ติดตั้งจริง)")
    ap.add_argument("--lon", type=float, default=100.50, help="ลองจิจูด")
    ap.add_argument("--years", type=float, default=3.0, help="จำนวนปีย้อนหลัง (ใช้เมื่อไม่ระบุ --start)")
    ap.add_argument("--start", type=str, default=None, help="วันเริ่ม YYYY-MM-DD")
    ap.add_argument("--end", type=str, default=None, help="วันจบ YYYY-MM-DD (ค่าเริ่มต้น: วันนี้ - 7 วัน)")
    ap.add_argument("--tz", type=str, default="Asia/Bangkok")
    ap.add_argument("--out", type=str, default="data/openmeteo_hourly.csv")
    args = ap.parse_args()

    end = date.fromisoformat(args.end) if args.end else date.today() - timedelta(days=7)
    start = date.fromisoformat(args.start) if args.start else end - timedelta(days=int(args.years * 365))
    if start >= end:
        sys.exit("วันเริ่มต้องน้อยกว่าวันจบ")

    print(f"ดึงข้อมูล lat={args.lat} lon={args.lon} {start} -> {end} (tz={args.tz})")
    frames = []
    for a, b in date_chunks(start, end):
        print(f"  {a} -> {b} ...", end=" ", flush=True)
        j = fetch_chunk(args.lat, args.lon, a, b, args.tz)
        units = j.get("hourly_units", {})
        if units.get("surface_pressure") not in (None, "hPa") or units.get("precipitation") not in (None, "mm"):
            print(f"\n  คำเตือน: หน่วยไม่ตรงที่คาด {units}")
        df = pd.DataFrame(j["hourly"])
        df["time"] = pd.to_datetime(df["time"])
        frames.append(df)
        print(f"{len(df)} แถว")
        time.sleep(0.5)  # สุภาพกับ API ฟรี

    df = pd.concat(frames, ignore_index=True).drop_duplicates("time").sort_values("time")
    df = df.dropna(how="all", subset=HOURLY)

    os.makedirs(os.path.dirname(args.out) or ".", exist_ok=True)
    df.to_csv(args.out, index=False)

    rain_pct = 100.0 * (df["precipitation"] > 0.1).mean()
    print("\nสรุปข้อมูล")
    print(f"  แถว: {len(df)}  ช่วงเวลา: {df['time'].min()} -> {df['time'].max()}")
    print(f"  ค่าว่างต่อคอลัมน์: {df[HOURLY].isna().sum().to_dict()}")
    print(f"  ชั่วโมงที่ฝน > 0.1 mm: {rain_pct:.1f}%")
    print(f"  ความกดผิวพื้น: {df['surface_pressure'].min():.1f} - {df['surface_pressure'].max():.1f} hPa")
    print(f"บันทึกแล้วที่ {args.out}")


if __name__ == "__main__":
    main()
