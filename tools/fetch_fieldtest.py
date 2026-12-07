#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
fetch_fieldtest.py : ดึงข้อมูล field test จาก NETPIE Feed แล้วสรุป metric สำหรับรายงาน

รัน (PowerShell, จากโฟลเดอร์โปรเจกต์ ProjectEmbeded):
    python tools\fetch_fieldtest.py `
        --start "2026-12-07 00:25" --hours 24 `
        --event "2026-12-07 09:23=gateway reboot (Discord upload)" `
        --event "2026-12-07 16:54=Gateway OTA" `
        --event "2026-12-07 16:58=Node OTA" `
        --exclude "2026-12-07 09:31,2026-12-07 09:48"

ถ้าไม่ระบุ --event หรือ --exclude สคริปต์จะใช้ค่าเริ่มต้นของรอบ Field Test 24 ชม.
(7 ธ.ค. 2026 00:25 ถึง 8 ธ.ค. 2026 00:25 เวลาไทย UTC+7) โดยอัตโนมัติ
หากต้องการปิดค่าเริ่มต้นให้ใช้ --no-default-events หรือ --no-default-excludes

เวลาทุกค่าเป็นเวลาไทย (UTC+7) ถ้าไม่ระบุ --tz
อ่าน Client ID / Token จากตัวแปรสภาพแวดล้อม NETPIE_CLIENT_ID / NETPIE_TOKEN หรือจากไฟล์ .env.local
(ค่าเริ่มต้น: data/drywiseversion2/.env.local หรือ .env.local) ไม่พิมพ์ token ออกหน้าจอ
ต้องใช้ Credential ของ gateway ตัวเดียวกับที่เว็บใช้ และ Device ต้องมีสิทธิ์อ่าน Feed

ผลลัพธ์ (โฟลเดอร์ --out, ค่าเริ่มต้น out/fieldtest):
    raw_long.csv  ข้อมูลดิบทุกจุด (ts_ms, time_local, attr, value)
    wide.csv      รวมเป็นแถวต่อเวลา
    summary.json  ตัวเลขสรุป
    report.md     สรุปเป็นภาษาไทยพร้อมตารางช่องว่าง/เหตุการณ์/PDR รายช่วง
    overview.png  กราฟ (ถ้าใส่ --plots และมี matplotlib)

วิเคราะห์ซ้ำโดยไม่ต้องต่อเน็ต (เช่น เปลี่ยนช่วง --exclude):
    python tools\fetch_fieldtest.py --load-raw out\fieldtest\raw_long.csv

ข้อจำกัดสำคัญ (อ่านก่อนเอาตัวเลขไปลงรายงาน)
  * Feed เก็บเฉพาะฟิลด์ทั้ง 12 ตัวตาม Schema (t_c rh w_g rain_raw lost bmp_t_c hist_min
    pressure_hpa dp1h_hpa dp3h_hpa p_rain lux) ไม่มี seq / rain / rack_pos / ai_test
    จึงนับ PDR จาก seq ตรง ๆ ไม่ได้ สคริปต์ใช้ตัวนับ `lost` ของ gateway แทน และแยกช่วงตามการรีบูตของ gateway
  * ข้อมูลที่เห็นคือข้อมูลที่ gateway ส่งขึ้น NETPIE สำเร็จ แพ็กเก็ตที่ gateway รับแต่ MQTT หลุด
    หรือช่วงที่ gateway ดับ จะไม่อยู่ใน Feed
  * ช่วง --exclude (เช่น Fake AI 09:31–09:48) ถูกตัดออกเฉพาะการวิเคราะห์ AI (`p_rain`) เท่านั้น
    ไม่ตัดข้อมูลเซนเซอร์อื่นออก
  * ตัวเลขที่ได้ควรสุ่มเทียบกับกราฟใน NETPIE Dashboard ก่อนนำไปลงรายงาน
"""
import argparse
import csv
import json
import os
import statistics
import time
from datetime import datetime, timedelta, timezone
from urllib import error, request

# คงฟิลด์ทั้ง 12 ตัวตาม NETPIE Device Schema เท่านั้น (ไม่เพิ่มฟิลด์ที่ Feed ไม่ได้เก็บ)
FIELDS = [
    "t_c", "rh", "w_g", "rain_raw", "lost", "bmp_t_c", "hist_min",
    "pressure_hpa", "dp1h_hpa", "dp3h_hpa", "p_rain", "lux",
]
RAIN_ON, RAIN_OFF = 2500, 3000        # เกณฑ์เซนเซอร์ฝนใน gateway (ยิ่งต่ำยิ่งเปียก)
P_ON, P_OFF = 0.31, 0.15              # เกณฑ์ AI ใน gateway
NOMINAL_S = 5.0                       # gateway ส่งข้อมูลทุก ~5 วินาที (ตามแพ็กเก็ตจาก node)
DEFAULT_ENV_FILES = ["data/drywiseversion2/.env.local", ".env.local"]

# ค่าเริ่มต้นของช่วง Field Test 24 ชม. (เริ่ม 00:25 เผื่อจากเวลาเริ่มเก็บจริง ~00:20:15)
DEFAULT_START = "2026-12-07 00:25"
DEFAULT_HOURS = 24.0
DEFAULT_EVENTS = [
    "2026-12-07 09:23=gateway reboot (Discord upload)",
    "2026-12-07 16:54=Gateway OTA",
    "2026-12-07 16:58=Node OTA",
]
DEFAULT_EXCLUDES = [
    "2026-12-07 09:31,2026-12-07 09:48",
]

# รัศมีเวลาที่ใช้จับคู่เหตุการณ์รีบูตของ gateway กับจุดข้อมูล/ช่องว่างจริง (±5 นาที)
REBOOT_SNAP_MS = 5 * 60 * 1000


# ---------------------------------------------------------------- เวลา
def parse_local(s, tz):
    s = s.strip().replace("T", " ")
    dt = datetime.fromisoformat(s)
    if dt.tzinfo is None:
        dt = dt.replace(tzinfo=tz)
    return int(dt.timestamp() * 1000)


def fmt_t(ms, tz, with_date=True):
    dt = datetime.fromtimestamp(ms / 1000.0, tz)
    return dt.strftime("%Y-%m-%d %H:%M:%S" if with_date else "%H:%M:%S")


def fmt_dur(sec):
    sec = int(round(sec))
    h, r = divmod(sec, 3600)
    m, s = divmod(r, 60)
    if h:
        return "%d ชม. %d นาที %d วินาที" % (h, m, s)
    if m:
        return "%d นาที %d วินาที" % (m, s)
    return "%d วินาที" % s


# ---------------------------------------------------------------- credential
def load_env_file(path):
    out = {}
    try:
        with open(path, encoding="utf-8") as f:
            for line in f:
                line = line.strip()
                if not line or line.startswith("#") or "=" not in line:
                    continue
                k, v = line.split("=", 1)
                out[k.strip()] = v.strip().strip('"').strip("'")
    except OSError:
        pass
    return out


def get_credentials(env_path):
    cid = os.environ.get("NETPIE_CLIENT_ID")
    tok = os.environ.get("NETPIE_TOKEN")
    if cid and tok:
        return cid, tok
    paths = [env_path] if env_path else DEFAULT_ENV_FILES
    for p in paths:
        if p and os.path.exists(p):
            e = load_env_file(p)
            if e.get("NETPIE_CLIENT_ID") and e.get("NETPIE_TOKEN"):
                return e["NETPIE_CLIENT_ID"], e["NETPIE_TOKEN"]
    return None, None


# ---------------------------------------------------------------- ดึงข้อมูล
def query_feed(api_base, cid, token, start_ms, end_ms, attrs, limit, retries=3):
    body = {
        "start_absolute": int(start_ms),
        "end_absolute": int(end_ms),
        "metrics": [{
            "name": cid,
            "tags": {"attr": attrs},
            "group_by": [{"name": "tag", "tags": ["attr"]}],
            "limit": limit,
        }],
    }
    url = api_base.rstrip("/") + "/feed/api/v1/datapoints/query"
    data = json.dumps(body).encode("utf-8")
    last = None
    for attempt in range(retries):
        req = request.Request(url, data=data, method="POST", headers={
            "Authorization": "Device %s:%s" % (cid, token),
            "Content-Type": "application/json",
        })
        try:
            with request.urlopen(req, timeout=60) as resp:
                return json.loads(resp.read().decode("utf-8"))
        except error.HTTPError as e:
            msg = e.read().decode("utf-8", "replace")[:300]
            if e.code in (400, 401, 403, 404):
                raise SystemExit("NETPIE Feed ตอบ HTTP %d (ไม่ลองซ้ำ): %s\n"
                                 "เช็ก Client ID/Token ของ gateway, สิทธิ์ Read Feed, และ Schema ที่ตั้งไว้" % (e.code, msg))
            last = "HTTP %d %s" % (e.code, msg)
        except (error.URLError, TimeoutError, OSError) as e:
            last = str(e)
        time.sleep(2 * (attempt + 1))
    raise SystemExit("ดึงข้อมูลไม่สำเร็จหลังลอง %d ครั้ง: %s" % (retries, last))


def parse_feed(resp):
    """คืน {attr: [(ts_ms, value), ...]} จากรูปแบบ KairosDB ของ NETPIE Feed"""
    out = {}
    for q in resp.get("queries", []):
        for res in q.get("results", []):
            attr = None
            tags = res.get("tags") or {}
            a = tags.get("attr")
            if isinstance(a, list) and a:
                attr = a[0]
            elif isinstance(a, str):
                attr = a
            if attr is None:
                continue
            for pair in res.get("values", []):
                try:
                    out.setdefault(attr, []).append((int(pair[0]), float(pair[1])))
                except (TypeError, ValueError, IndexError):
                    continue
    return out


def fetch_all(api_base, cid, token, start_ms, end_ms, chunk_min, limit, log):
    series = {a: {} for a in FIELDS}
    t = start_ms
    n_req = 0
    near_limit = 0
    while t < end_ms:
        t2 = min(t + chunk_min * 60 * 1000, end_ms)
        resp = query_feed(api_base, cid, token, t, t2, FIELDS, limit)
        n_req += 1
        got = parse_feed(resp)
        for a, pts in got.items():
            if len(pts) >= limit:
                near_limit += 1
            if a in series:
                for ts, v in pts:
                    series[a][ts] = v
        log("  ดึงแล้ว %s ถึง %s (%d จุดรวม)" % (
            fmt_t(t, TZ), fmt_t(t2, TZ, False), sum(len(p) for p in got.values())))
        t = t2
    if near_limit:
        log("คำเตือน: %d ช่วง/ฟิลด์ได้จำนวนจุดถึง limit (%d) ข้อมูลอาจถูกตัด ลองลด --chunk-min" % (near_limit, limit))
    return {a: sorted(d.items()) for a, d in series.items()}, n_req


# ---------------------------------------------------------------- ไฟล์
def write_raw(series, path, tz):
    with open(path, "w", newline="", encoding="utf-8-sig") as f:
        w = csv.writer(f)
        w.writerow(["ts_ms", "time_local", "attr", "value"])
        for a in FIELDS:
            for ts, v in series.get(a, []):
                w.writerow([ts, fmt_t(ts, tz), a, repr(v)])


def read_raw(path):
    series = {a: [] for a in FIELDS}
    with open(path, newline="", encoding="utf-8-sig") as f:
        for row in csv.DictReader(f):
            a = row["attr"]
            if a in series:
                series[a].append((int(row["ts_ms"]), float(row["value"])))
    return {a: sorted(p) for a, p in series.items()}


def write_wide(series, path, tz):
    rows = {}
    for a, pts in series.items():
        for ts, v in pts:
            rows.setdefault(ts, {})[a] = v
    with open(path, "w", newline="", encoding="utf-8-sig") as f:
        w = csv.writer(f)
        w.writerow(["ts_ms", "time_local"] + FIELDS)
        for ts in sorted(rows):
            w.writerow([ts, fmt_t(ts, tz)] + [rows[ts].get(a, "") for a in FIELDS])


# ---------------------------------------------------------------- วิเคราะห์
def stats(vals):
    if not vals:
        return None
    return {
        "n": len(vals),
        "min": min(vals),
        "max": max(vals),
        "mean": statistics.fmean(vals),
        "sd": statistics.pstdev(vals) if len(vals) > 1 else 0.0,
    }


def in_windows(ts, wins):
    return any(a <= ts < b for a, b in wins)


def find_gaps(ts_list, start_ms, end_ms, gap_ms):
    gaps = []
    if not ts_list:
        return [(start_ms, end_ms)]
    if ts_list[0] - start_ms > gap_ms:
        gaps.append((start_ms, ts_list[0]))
    for a, b in zip(ts_list, ts_list[1:]):
        if b - a > gap_ms:
            gaps.append((a, b))
    if end_ms - ts_list[-1] > gap_ms:
        gaps.append((ts_list[-1], end_ms))
    return gaps


def episodes_below(points, low, high):
    """ช่วงที่ค่าต่ำกว่า low จนกว่าจะสูงกว่า high (hysteresis แบบเซนเซอร์ฝน) คืน [(เริ่ม, จบ, ค่าต่ำสุด)]"""
    eps, cur = [], None
    for ts, v in points:
        if cur is None and v < low:
            cur = [ts, ts, v]
        elif cur is not None:
            cur[1] = ts
            cur[2] = min(cur[2], v)
            if v > high:
                eps.append(tuple(cur))
                cur = None
    if cur is not None:
        eps.append(tuple(cur))
    return eps


def episodes_above(points, thr, merge_ms):
    eps, cur = [], None
    for ts, v in points:
        if v >= thr:
            if cur is not None and ts - cur[1] <= merge_ms:
                cur[1] = ts
                cur[2] = max(cur[2], v)
            else:
                if cur is not None:
                    eps.append(tuple(cur))
                cur = [ts, ts, v]
    if cur is not None:
        eps.append(tuple(cur))
    return eps


def is_gateway_reboot_event(txt):
    """ระบุว่า event นี้เป็นการรีบูตของ gateway หรือไม่ (ไม่รวม Node OTA/node reboot)"""
    low = txt.lower()
    is_gw = ("gateway" in low) or ("gw" in low)
    is_reboot = ("reboot" in low) or ("รีบูต" in low) or ("ota" in low) or ("reset" in low)
    return is_gw and is_reboot


def compute_pdr_segments(lost_pts, events, gap_ms):
    """
    แยกช่วงคำนวณ PDR ตามรอบการรีบูตของ Gateway เพราะตัวนับ `lost` อยู่ใน RAM
    และเริ่มนับใหม่จาก 0 หลัง Gateway รีบูต

    แหล่งจุดแบ่งช่วง:
      1) ค่า `lost` ลดลง (v < prev) ในข้อมูลจริง
      2) เหตุการณ์รีบูตของ Gateway จาก --event (เช่น gateway reboot, Gateway OTA)
         โดยจะจับคู่กับจุด `lost` ลดลง หรือช่องว่างข้อมูลที่ใกล้ที่สุดภายใน ±5 นาที
         เพื่อให้แยกช่วงได้แม้ `lost` จะเป็น 0 ก่อนรีบูต
    """
    if not lost_pts:
        return [], [], 0.0, 0, None

    # 1) หาจุดที่ lost ลดลงจริง
    drop_indices = []
    for i in range(1, len(lost_pts)):
        if lost_pts[i][1] < lost_pts[i - 1][1]:
            drop_indices.append(i)
    lost_resets = [lost_pts[i][0] for i in drop_indices]

    # 2) รวบรวมจุดแบ่งช่วง (index ใน lost_pts -> รายการเหตุผล)
    split_map = {}

    def add_split(idx, reason):
        if 0 < idx < len(lost_pts):
            split_map.setdefault(idx, [])
            if reason not in split_map[idx]:
                split_map[idx].append(reason)

    # จับคู่ event รีบูตของ gateway กับจุดแบ่งที่เหมาะสมที่สุด
    matched_drops = set()
    for ets, txt in sorted(events):
        if not is_gateway_reboot_event(txt):
            continue
        # ก) ถ้ามีจุด lost ลดลงใกล้ event ภายใน ±REBOOT_SNAP_MS ใช้จุดนั้น
        near_drops = [i for i in drop_indices if abs(lost_pts[i][0] - ets) <= REBOOT_SNAP_MS]
        if near_drops:
            best_i = min(near_drops, key=lambda i: abs(lost_pts[i][0] - ets))
            matched_drops.add(best_i)
            add_split(best_i, "%s (พบ lost รีเซ็ต)" % txt)
            continue
        # ข) ถ้า lost เป็น 0 ก่อนรีบูต หาช่องว่างที่ใหญ่ที่สุดใกล้ event (> 15 วินาที หรือ > gap_ms)
        best_gap_i, best_gap_dt = None, 0
        for i in range(1, len(lost_pts)):
            a, b = lost_pts[i - 1][0], lost_pts[i][0]
            if a <= ets + REBOOT_SNAP_MS and b >= ets - REBOOT_SNAP_MS:
                dt = b - a
                if dt > max(15000, min(gap_ms, 30000)) and dt > best_gap_dt:
                    best_gap_dt = dt
                    best_gap_i = i
        if best_gap_i is not None:
            add_split(best_gap_i, "%s (แยกหลังช่องว่าง)" % txt)
            continue
        # ค) ถ้าไม่มีช่องว่างชัดเจน ให้แบ่งที่จุดแรกที่มี ts >= ets
        for i, (ts, _) in enumerate(lost_pts):
            if ts >= ets:
                add_split(i, txt)
                break

    # เพิ่มจุด lost ลดลงที่ไม่ได้ตรงกับ event ใด ๆ
    for i in drop_indices:
        if i not in matched_drops:
            add_split(i, "ตรวจพบตัวนับ lost รีเซ็ต")

    # รวมจุดแบ่งที่อยู่ชิดกันมาก (ไม่ให้เกิดช่วงย่อยที่ซ้ำซ้อน)
    sorted_idx = sorted(split_map)
    boundaries = [0] + sorted_idx + [len(lost_pts)]

    segments = []
    total_lost = 0.0
    total_delivered = 0
    prev_seg_last_v = None

    for seg_no in range(len(boundaries) - 1):
        i0, i1 = boundaries[seg_no], boundaries[seg_no + 1]
        pts = lost_pts[i0:i1]
        if not pts:
            continue

        delivered = len(pts)
        v_first = pts[0][1]
        v_last = pts[-1][1]

        # คำนวณจำนวน lost ภายในช่วงนี้
        # - ช่วงแรก (seg_no == 0): นับเฉพาะส่วนที่เพิ่มขึ้นภายในช่วงทดสอบ (ไม่รวมค่าสะสมก่อน 00:25)
        # - ช่วงถัดไปหลังรีบูต: lost เริ่มจาก 0 หลังบูต ถ้ารีเซ็ตจริงให้นับรวม v_first ด้วย
        pos_deltas = sum(max(0.0, b - a) for (_, a), (_, b) in zip(pts, pts[1:]))
        if seg_no == 0:
            lost_seg = pos_deltas
            reason = "เริ่มต้นช่วงทดสอบ"
        else:
            reason = "; ".join(split_map.get(i0, ["หลัง gateway รีบูต"]))
            if prev_seg_last_v is None or prev_seg_last_v == 0 or v_first < prev_seg_last_v:
                lost_seg = v_first + pos_deltas
            else:
                # กรณีไม่ได้รีเซ็ตจริง (ค่า lost เดินต่อจากช่วงก่อน)
                lost_seg = pos_deltas

        denom = delivered + lost_seg
        pdr_seg = (delivered / denom) if denom > 0 else None

        segments.append({
            "segment": seg_no + 1,
            "start_ts": pts[0][0],
            "end_ts": pts[-1][0],
            "duration_s": max(0.0, (pts[-1][0] - pts[0][0]) / 1000.0),
            "delivered": delivered,
            "lost_start": v_first,
            "lost_end": v_last,
            "lost": lost_seg,
            "pdr": pdr_seg,
            "reason": reason,
        })
        total_lost += lost_seg
        total_delivered += delivered
        prev_seg_last_v = v_last

    overall_denom = total_delivered + total_lost
    overall_pdr = (total_delivered / overall_denom) if overall_denom > 0 else None
    return segments, lost_resets, total_lost, total_delivered, overall_pdr


def analyze(series, start_ms, end_ms, gap_s, excl, events):
    S = {}
    hb_set = set(ts for ts, _ in series.get("lost", [])) | set(ts for ts, _ in series.get("rain_raw", []))
    hb = sorted(hb_set)
    if not hb:
        raise SystemExit("ไม่พบข้อมูลฟิลด์ lost/rain_raw ในช่วงเวลาที่ระบุ (ช่วงเวลาผิด, Schema ไม่ได้เก็บ, หรือ ttl หมดแล้ว)")
    end_eff = min(end_ms, int(time.time() * 1000)) if end_ms > time.time() * 1000 else end_ms
    window_s = max(1.0, (end_eff - start_ms) / 1000.0)
    gap_ms = int(gap_s * 1000)
    gaps = find_gaps(hb, start_ms, end_eff, gap_ms)
    downtime_s = sum(max(0.0, (b - a) / 1000.0 - NOMINAL_S) for a, b in gaps)
    S["window_s"] = window_s
    S["points"] = len(hb)
    S["expected_points"] = int(window_s / NOMINAL_S)
    S["feed_ratio"] = len(hb) / max(1, S["expected_points"])
    S["downtime_s"] = downtime_s
    S["availability"] = max(0.0, 1.0 - downtime_s / window_s)
    S["gaps"] = gaps
    S["first_ts"], S["last_ts"] = hb[0], hb[-1]

    # PDR แยกช่วงตามการรีบูตของ gateway
    lost_pts = series.get("lost", [])
    pdr_segments, resets, lost_total, delivered_basis, pdr_overall = compute_pdr_segments(
        lost_pts, events, gap_ms
    )
    S["pdr_segments"] = pdr_segments
    S["lost_total"] = lost_total
    S["lost_resets"] = resets
    S["pdr_node_gw"] = pdr_overall
    S["delivered_basis"] = delivered_basis if lost_pts else len(hb)

    # hist_min ลดลง = ประวัติความกดต่อเนื่องขาด (gateway ดับ/รีบูตนานเกิน ~12 นาที) หรือมีรีบูต
    hm = series.get("hist_min", [])
    hm_drops = [ts for (_, a), (ts, b) in zip(hm, hm[1:]) if b < a]
    S["hist_drops"] = hm_drops
    S["hist_max"] = max((v for _, v in hm), default=None)

    # ความครบของเซนเซอร์เทียบกับแพ็กเก็ตที่ส่งขึ้น (ฟิลด์ที่อ่านพลาดจะไม่ถูกส่ง)
    def miss(attr):
        pts = series.get(attr, [])
        if not pts:
            return None
        common = len(set(ts for ts, _ in pts) & hb_set)
        if common < 0.5 * len(pts):
            return "timestamp ไม่ตรงกับแพ็กเก็ตหลัก"
        return max(0, len(hb) - common)

    S["dht_missing"] = {"t_c": miss("t_c"), "rh": miss("rh")}

    # สถิติเซนเซอร์: ใช้ข้อมูลเต็มช่วง (ไม่ตัดช่วง --exclude ของ Fake AI ออก)
    S["sensor"] = {
        a: stats([v for _, v in series.get(a, [])])
        for a in ["t_c", "rh", "w_g", "bmp_t_c", "pressure_hpa", "lux", "rain_raw"]
    }

    rr = series.get("rain_raw", [])
    S["rain_episodes"] = episodes_below(rr, RAIN_ON, RAIN_OFF)

    # การวิเคราะห์ AI: ยกเว้นช่วง --exclude (Fake AI) เฉพาะส่วนนี้
    pr_all = series.get("p_rain", [])
    pr = [(ts, v) for ts, v in pr_all if not in_windows(ts, excl)]
    S["p_all_n"] = len(pr_all)
    S["p_excluded_n"] = len(pr_all) - len(pr)
    S["p_stats"] = stats([v for _, v in pr])
    S["p_first_ts"] = pr_all[0][0] if pr_all else None
    S["p_coverage"] = len(pr_all) / len(hb) if hb else 0.0
    S["p_above_on"] = sum(1 for _, v in pr if v >= P_ON)
    S["p_below_off"] = sum(1 for _, v in pr if v < P_OFF)
    S["p_episodes"] = episodes_above(pr, P_ON, 180000)
    S["excl"] = excl
    S["events"] = events
    return S


# ---------------------------------------------------------------- รายงาน
def f2(x, d=2):
    return "–" if x is None else ("%.*f" % (d, x))


def build_report(S, start_ms, end_ms, tz, gap_s):
    L = []
    L.append("# สรุปข้อมูล Field Test (ดึงจาก NETPIE Feed)\n")
    L.append("ช่วงที่วิเคราะห์: %s ถึง %s (เวลาไทย UTC+7) รวม %s\n" % (
        fmt_t(start_ms, tz), fmt_t(start_ms + int(S["window_s"] * 1000), tz), fmt_dur(S["window_s"])))
    L.append("จุดข้อมูลแรก/สุดท้ายใน Feed: %s / %s\n" % (fmt_t(S["first_ts"], tz), fmt_t(S["last_ts"], tz)))
    L.append("> ตัวเลขนี้คำนวณจากข้อมูลที่ gateway ส่งขึ้น NETPIE สำเร็จเท่านั้น (12 ฟิลด์ตาม Schema) "
             "ให้สุ่มเทียบกับกราฟใน NETPIE Dashboard ก่อนนำไปลงรายงาน\n")

    L.append("## Metric หลัก\n")
    L.append("| Metric | ค่า | วิธีคำนวณ |")
    L.append("|---|---|---|")
    L.append("| Availability ของข้อมูล (uptime) | **%.2f %%** | 1 − (เวลาที่ไม่มีข้อมูลต่อเนื่องเกิน %d วินาที ÷ ช่วงทดสอบ) ช่องว่างทั้งหมด %d ช่วง รวม %s |" % (
        S["availability"] * 100, gap_s, len(S["gaps"]), fmt_dur(S["downtime_s"])))
    pdr = S["pdr_node_gw"]
    L.append("| PDR node → gateway (รวมแบบถ่วงน้ำหนักจาก %d ช่วง) | **%s** | รวมแพ็กเก็ตที่ส่งขึ้น Feed %d ÷ (ส่งขึ้น Feed + ผลรวม `lost` แยกตามรอบรีบูต %.0f) ดูรายละเอียดรายช่วงด้านล่าง |" % (
        len(S["pdr_segments"]),
        "–" if pdr is None else "%.2f %%" % (pdr * 100),
        S["delivered_basis"], S["lost_total"]))
    L.append("| อัตราจุดข้อมูลที่ขึ้น Feed | %.2f %% | %d จุด ÷ %d จุดที่คาดไว้ (ช่วงทดสอบ ÷ %.0f วินาที) รวมความสูญเสียทุกขั้นและเวลาที่ gateway/node ดับ |" % (
        S["feed_ratio"] * 100, S["points"], S["expected_points"], NOMINAL_S))
    dm = S["dht_missing"]
    L.append("| DHT22 อ่านพลาด | t_c: %s จุด, rh: %s จุด | แพ็กเก็ตที่ไม่มีฟิลด์นั้น (gateway ไม่ส่งฟิลด์ที่ NaN) |" % (
        "–" if dm["t_c"] is None else dm["t_c"], "–" if dm["rh"] is None else dm["rh"]))
    L.append("| AI พร้อมทำนาย (มี `p_rain`) | %.2f %% ของแพ็กเก็ต | `p_rain` ถูกส่งเมื่อ `ai_ready` = true เท่านั้น เริ่มปรากฏ %s |" % (
        S["p_coverage"] * 100, fmt_t(S["p_first_ts"], tz) if S["p_first_ts"] else "ไม่พบ"))
    L.append("")

    # ตาราง PDR แยกช่วงตามการรีบูตของ Gateway
    L.append("## PDR แยกช่วงตามการรีบูตของ Gateway\n")
    L.append("เนื่องจากตัวนับ `lost` อยู่ใน RAM ของ gateway และเริ่มนับใหม่จาก 0 ทุกครั้งที่ gateway รีบูต "
             "จึงแยกคำนวณ PDR เป็นรายช่วงโดยไม่นำค่าสะสมมาปนข้ามรอบ:\n")
    if S["pdr_segments"]:
        L.append("| ช่วง | เริ่ม | จบ | ระยะเวลา | จุดที่ส่งขึ้น Feed | `lost` (เริ่ม→จบ) | แพ็กเก็ตที่หายช่วงนี้ | PDR | หมายเหตุจุดเริ่มช่วง |")
        L.append("|---|---|---|---|---|---|---|---|---|")
        for seg in S["pdr_segments"]:
            pdr_s = "–" if seg["pdr"] is None else "**%.2f %%**" % (seg["pdr"] * 100)
            L.append("| %d | %s | %s | %s | %d | %.0f → %.0f | %.0f | %s | %s |" % (
                seg["segment"],
                fmt_t(seg["start_ts"], tz),
                fmt_t(seg["end_ts"], tz),
                fmt_dur(seg["duration_s"]),
                seg["delivered"],
                seg["lost_start"],
                seg["lost_end"],
                seg["lost"],
                pdr_s,
                seg["reason"],
            ))
    else:
        L.append("ไม่มีข้อมูลฟิลด์ `lost` สำหรับคำนวณ PDR")
    L.append("")

    L.append("## ช่องว่างของข้อมูล (ไม่มีจุดข้อมูลเกิน %d วินาที)\n" % gap_s)
    if S["gaps"]:
        L.append("| # | เริ่ม | จบ | ระยะเวลา | เหตุการณ์ที่บันทึกไว้ใกล้ช่วงนี้ |")
        L.append("|---|---|---|---|---|")
        for i, (a, b) in enumerate(S["gaps"], 1):
            near = [txt for ets, txt in S["events"] if a - 180000 <= ets <= b + 180000]
            L.append("| %d | %s | %s | %s | %s |" % (
                i, fmt_t(a, tz), fmt_t(b, tz), fmt_dur((b - a) / 1000.0),
                "; ".join(near) if near else "–"))
    else:
        L.append("ไม่พบช่องว่างเกินเกณฑ์")
    L.append("")

    if S["lost_resets"] or S["hist_drops"]:
        L.append("## ร่องรอยการรีบูตของ gateway จากข้อมูลดิบ\n")
        if S["lost_resets"]:
            L.append("- ตัวนับ `lost` ลดลง (รีเซ็ต) ที่: " + ", ".join(fmt_t(t, tz) for t in S["lost_resets"]))
        if S["hist_drops"]:
            L.append("- `hist_min` (ประวัติความกดต่อเนื่อง) ลดลงที่: " + ", ".join(fmt_t(t, tz) for t in S["hist_drops"]))
        L.append("- หมายเหตุ: ถ้า `lost` เป็น 0 ก่อนรีบูต จะตรวจไม่เห็นจากการลดลงของตัวนับ สคริปต์จึงใช้เหตุการณ์รีบูตของ gateway จาก `--event` ร่วมในการแยกช่วง PDR")
        L.append("")

    if S["events"]:
        L.append("## เหตุการณ์ที่บันทึกไว้ (จาก --event)\n")
        for ets, txt in sorted(S["events"]):
            L.append("- %s : %s" % (fmt_t(ets, tz), txt))
        L.append("")

    L.append("## สถิติเซนเซอร์ (ไม่ตัดช่วง Fake AI ออก)\n")
    L.append("| ฟิลด์ | จำนวนจุด | ต่ำสุด | สูงสุด | เฉลี่ย | SD |")
    L.append("|---|---|---|---|---|---|")
    for a in ["t_c", "rh", "bmp_t_c", "pressure_hpa", "lux", "w_g", "rain_raw"]:
        s = S["sensor"].get(a)
        if s:
            L.append("| %s | %d | %s | %s | %s | %s |" % (
                a, s["n"], f2(s["min"]), f2(s["max"]), f2(s["mean"]), f2(s["sd"])))
        else:
            L.append("| %s | 0 | – | – | – | – |" % a)
    L.append("")

    L.append("## เซนเซอร์ฝน (เกณฑ์: เปียกเมื่อ raw < %d จนกว่า raw > %d)\n" % (RAIN_ON, RAIN_OFF))
    if S["rain_episodes"]:
        L.append("| # | เริ่ม | จบ | ต่ำสุดของ raw |")
        L.append("|---|---|---|---|")
        for i, (a, b, m) in enumerate(S["rain_episodes"], 1):
            L.append("| %d | %s | %s | %.0f |" % (i, fmt_t(a, tz), fmt_t(b, tz), m))
    else:
        L.append("ไม่พบช่วงที่เซนเซอร์ฝนเปียกในช่วงทดสอบ")
    L.append("")

    L.append("## AI ทำนายฝน (`p_rain`)\n")
    if S["excl"]:
        L.append("ตัดช่วงค่าจำลอง (`fake`) ออกจากสถิติ AI เท่านั้น (ไม่ตัดข้อมูลเซนเซอร์): " + "; ".join(
            "%s ถึง %s" % (fmt_t(a, tz), fmt_t(b, tz, False)) for a, b in S["excl"]) +
            " (ตัดไป %d จุด)\n" % S["p_excluded_n"])
    else:
        L.append("**ไม่ได้ระบุ --exclude:** ถ้ามีช่วงที่ใช้คำสั่ง `fake` สถิติข้างล่างจะปนค่าจำลอง (ฟิลด์ `ai_test` ไม่ถูกเก็บใน Feed)\n")
    ps = S["p_stats"]
    if ps:
        L.append("- จำนวนจุดที่ใช้คำนวณ: %d | ต่ำสุด %.3f | สูงสุด %.3f | เฉลี่ย %.3f | SD %.3f" % (
            ps["n"], ps["min"], ps["max"], ps["mean"], ps["sd"]))
        L.append("- จุดที่ p ≥ %.2f (เกณฑ์เข้าที่ร่ม): %d จุด | p < %.2f (เกณฑ์ออกไปตาก): %d จุด" % (
            P_ON, S["p_above_on"], P_OFF, S["p_below_off"]))
        if S["p_episodes"]:
            L.append("- ช่วงที่ p ≥ %.2f (รวมช่วงที่ห่างกันไม่เกิน 3 นาที):" % P_ON)
            for a, b, m in S["p_episodes"]:
                L.append("  - %s ถึง %s สูงสุด %.3f" % (fmt_t(a, tz), fmt_t(b, tz, False), m))
        else:
            L.append("- ไม่มีช่วงที่ p ถึงเกณฑ์เข้าที่ร่ม (ในข้อมูลจริง)")
    else:
        L.append("ไม่มีข้อมูล `p_rain` ที่ใช้ได้")
    L.append("")

    L.append("## ข้อจำกัดของ Availability และ PDR (สำหรับใส่ในรายงาน)\n")
    L.append("**ข้อจำกัดของ Availability (uptime):**")
    L.append("- วัดจากข้อมูลที่ gateway ส่งขึ้น NETPIE Feed สำเร็จเท่านั้น ไม่สามารถแยกได้โดยตรงว่าช่วงที่ข้อมูลขาดเกิดจาก gateway ดับ, Wi-Fi/hotspot หลุด, MQTT หลุด หรือ node หยุดส่ง (เนื่องจาก gateway ส่งข้อมูลขึ้น cloud เฉพาะเมื่อได้รับแพ็กเก็ตจาก node)")
    L.append("- ช่วงที่ข้อมูลขาดจากการอัปโหลดโค้ดหรืออัปเดตเฟิร์มแวร์โดยผู้ทดสอบเอง (เช่น อัปโหลดโค้ด Discord, Gateway OTA, Node OTA) เป็นการขัดจังหวะที่ตั้งใจ ควรระบุแยกออกจากความล้มเหลวของระบบจริงในรายงาน")
    L.append("- หาก NETPIE Feed มีการจำกัดโควตาหรือสุ่มเก็บข้อมูลไม่ครบทุกแพ็กเก็ต ค่า Availability และอัตราจุดข้อมูลที่ขึ้น Feed จะต่ำกว่าความเป็นจริง ควรสุ่มเทียบกับกราฟใน NETPIE Dashboard")
    L.append("")
    L.append("**ข้อจำกัดของ PDR (node → gateway):**")
    L.append("- ฟิลด์ `seq` ไม่ได้ถูกเก็บไว้ใน NETPIE Feed Schema (เก็บเฉพาะ 12 ฟิลด์หลัก) จึงไม่สามารถคำนวณ PDR จากหมายเลขลำดับ `seq` โดยตรงได้ ต้องประมาณจากตัวนับ `lost` ของ gateway แทน")
    L.append("- ตัวนับ `lost` เก็บอยู่ใน RAM ของ gateway และรีเซ็ตเป็น 0 ทุกครั้งที่ gateway รีบูต จึงต้องแยกคำนวณ PDR เป็นรายช่วงตามรอบการรีบูต (ไม่นำค่ามาสะสมข้ามรอบโดยไม่แยก)")
    L.append("- แพ็กเก็ตที่สูญหายในช่วงที่ gateway ดับ, กำลังรีบูต หรือช่วงที่ Wi-Fi/MQTT หลุดจนข้อมูลไม่ได้ส่งขึ้น Feed จะไม่ถูกสะท้อนในตัวนับ `lost` หรือจำนวนจุดใน Feed")
    L.append("- เมื่อ node รีบูต (เช่น Node OTA) ค่า `seq` จะเริ่มนับใหม่ที่ 1 ซึ่ง gateway รับมือกรณี `m.seq <= lastSeq` โดยไม่เพิ่มค่า `lost` ทำให้ช่วงที่ node รีบูตไม่ถูกนับเป็นแพ็กเก็ตหายในตัวนับ `lost`")
    return "\n".join(L) + "\n"


def make_plot(series, S, path, tz, excl):
    try:
        import matplotlib
        matplotlib.use("Agg")
        import matplotlib.pyplot as plt
        import matplotlib.dates as mdates
    except Exception:
        print("ข้ามกราฟ: ไม่มี matplotlib (pip install matplotlib)")
        return False

    def xy(a):
        pts = series.get(a, [])
        return [datetime.fromtimestamp(t / 1000.0, tz) for t, _ in pts], [v for _, v in pts]

    fig, ax = plt.subplots(5, 1, figsize=(11, 12), sharex=True)
    # 1) จำนวนจุดต่อนาที (12 = ครบ)
    hb = sorted(set(t for t, _ in series.get("lost", [])) | set(t for t, _ in series.get("rain_raw", [])))
    per_min = {}
    for t in hb:
        per_min[t // 60000] = per_min.get(t // 60000, 0) + 1
    if per_min:
        ks = sorted(per_min)
        ax[0].bar([datetime.fromtimestamp(k * 60, tz) for k in ks],
                  [per_min[k] for k in ks], width=1 / 1440.0, color="#2a7")
    ax[0].axhline(60.0 / NOMINAL_S, color="gray", ls="--", lw=0.8)
    ax[0].set_ylabel("points / min")
    ax[0].set_title("Data points per minute (12 = complete)")
    for a, b in S["gaps"]:
        for k in ax:
            k.axvspan(datetime.fromtimestamp(a / 1000.0, tz),
                      datetime.fromtimestamp(b / 1000.0, tz), color="red", alpha=0.12)
    # เส้นประแสดงเหตุการณ์สำคัญ (--event)
    for ets, txt in sorted(S.get("events", [])):
        dt_ev = datetime.fromtimestamp(ets / 1000.0, tz)
        for k in ax:
            k.axvline(dt_ev, color="#1f77b4", ls=":", lw=1.0, alpha=0.75)
        ax[0].text(dt_ev, ax[0].get_ylim()[1] * 0.96, " " + txt,
                   rotation=90, va="top", ha="left", fontsize=7, color="#1f77b4")

    x, y = xy("t_c"); ax[1].plot(x, y, lw=0.7, color="#d55", label="t_c")
    x, y = xy("rh"); ax2 = ax[1].twinx(); ax2.plot(x, y, lw=0.7, color="#35c", label="rh")
    ax[1].set_ylabel("temp (C)"); ax2.set_ylabel("RH (%)")
    x, y = xy("pressure_hpa"); ax[2].plot(x, y, lw=0.8, color="#555"); ax[2].set_ylabel("pressure (hPa)")
    x, y = xy("rain_raw"); ax[3].plot(x, y, lw=0.7, color="#37a")
    ax[3].axhline(RAIN_ON, color="r", ls="--", lw=0.8); ax[3].axhline(RAIN_OFF, color="g", ls="--", lw=0.8)
    ax[3].set_ylabel("rain_raw")
    x, y = xy("p_rain"); ax[4].plot(x, y, lw=0.8, color="#a3a")
    ax[4].axhline(P_ON, color="r", ls="--", lw=0.8); ax[4].axhline(P_OFF, color="g", ls="--", lw=0.8)
    for a, b in excl:
        ax[4].axvspan(datetime.fromtimestamp(a / 1000.0, tz),
                      datetime.fromtimestamp(b / 1000.0, tz), color="orange", alpha=0.3)
    ax[4].set_ylabel("p_rain"); ax[4].set_ylim(0, 1)
    ax[4].xaxis.set_major_formatter(mdates.DateFormatter("%d %H:%M", tz=tz))
    fig.autofmt_xdate()
    fig.tight_layout()
    fig.savefig(path, dpi=110)
    plt.close(fig)
    return True


# ---------------------------------------------------------------- main
TZ = timezone(timedelta(hours=7))


def main():
    global TZ
    ap = argparse.ArgumentParser(description="ดึงและสรุปข้อมูล field test จาก NETPIE Feed")
    ap.add_argument("--start", default=DEFAULT_START,
                    help="เวลาเริ่ม (เวลาไทย) เช่น \"%s\"" % DEFAULT_START)
    ap.add_argument("--end", help="เวลาจบ ถ้าไม่ระบุใช้ start + --hours")
    ap.add_argument("--hours", type=float, default=DEFAULT_HOURS)
    ap.add_argument("--tz", type=float, default=7.0, help="ส่วนต่างจาก UTC เป็นชั่วโมง (ค่าเริ่มต้น 7)")
    ap.add_argument("--out", default=os.path.join("out", "fieldtest"))
    ap.add_argument("--env", help="path ของไฟล์ .env.local")
    ap.add_argument("--api-base", default="https://ds.netpie.io")
    ap.add_argument("--chunk-min", type=int, default=60, help="ดึงทีละกี่นาที (ค่าเริ่มต้น 60)")
    ap.add_argument("--limit", type=int, default=20000, help="จำนวนจุดสูงสุดต่อคำขอ")
    ap.add_argument("--gap-s", type=float, default=30.0, help="ถือว่าข้อมูลขาดเมื่อเงียบเกินกี่วินาที")
    ap.add_argument("--exclude", action="append", default=[],
                    help="\"เริ่ม,จบ\" ช่วงค่าจำลองที่ตัดออกจากสถิติ AI เท่านั้น (ใส่ซ้ำได้; ถ้าไม่ใส่ใช้ค่าเริ่มต้น)")
    ap.add_argument("--no-default-excludes", action="store_true",
                    help="ไม่ใช้ช่วง --exclude เริ่มต้น (Fake AI 09:31–09:48)")
    ap.add_argument("--event", action="append", default=[],
                    help="\"เวลา=ข้อความ\" เหตุการณ์ที่ต้องการให้แสดงในรายงาน (ใส่ซ้ำได้; ถ้าไม่ใส่ใช้ค่าเริ่มต้น)")
    ap.add_argument("--no-default-events", action="store_true",
                    help="ไม่ใช้รายการ --event เริ่มต้น")
    ap.add_argument("--load-raw", help="อ่านจาก raw_long.csv แทนการดึงจากเน็ต")
    ap.add_argument("--plots", action="store_true")
    args = ap.parse_args()

    TZ = timezone(timedelta(hours=args.tz))
    start_ms = parse_local(args.start, TZ)
    end_ms = parse_local(args.end, TZ) if args.end else start_ms + int(args.hours * 3600 * 1000)
    if end_ms <= start_ms:
        raise SystemExit("เวลาจบต้องหลังเวลาเริ่ม")

    raw_excludes = args.exclude if args.exclude else ([] if args.no_default_excludes else DEFAULT_EXCLUDES)
    excl = []
    for e in raw_excludes:
        try:
            a, b = e.split(",", 1)
            excl.append((parse_local(a, TZ), parse_local(b, TZ)))
        except ValueError:
            raise SystemExit("รูปแบบ --exclude ไม่ถูกต้อง: %r (ต้องเป็น \"เริ่ม,จบ\")" % e)

    raw_events = args.event if args.event else ([] if args.no_default_events else DEFAULT_EVENTS)
    events = []
    for e in raw_events:
        if "=" not in e:
            raise SystemExit("รูปแบบ --event ไม่ถูกต้อง: %r (ต้องเป็น \"เวลา=ข้อความ\")" % e)
        a, txt = e.split("=", 1)
        events.append((parse_local(a, TZ), txt.strip()))

    os.makedirs(args.out, exist_ok=True)
    log = print

    if args.load_raw:
        series = read_raw(args.load_raw)
        log("อ่านจาก %s" % args.load_raw)
    else:
        cid, tok = get_credentials(args.env)
        if not cid:
            raise SystemExit("ไม่พบ NETPIE_CLIENT_ID / NETPIE_TOKEN (ตั้งตัวแปรสภาพแวดล้อม หรือระบุ --env path\\to\\.env.local)")
        now_ms = int(time.time() * 1000)
        fetch_end = min(end_ms, now_ms)
        log("ดึง %s ถึง %s จาก %s (Client ID %s...)" % (
            fmt_t(start_ms, TZ), fmt_t(fetch_end, TZ), args.api_base, cid[:6]))
        series, n_req = fetch_all(args.api_base, cid, tok, start_ms, fetch_end, args.chunk_min, args.limit, log)
        log("ส่งคำขอ %d ครั้ง" % n_req)
        write_raw(series, os.path.join(args.out, "raw_long.csv"), TZ)
        write_wide(series, os.path.join(args.out, "wide.csv"), TZ)

    # ตัดข้อมูลนอกช่วงที่ขอ (กรณี --load-raw จากช่วงกว้างกว่า)
    series = {a: [(t, v) for t, v in pts if start_ms <= t < end_ms] for a, pts in series.items()}
    S = analyze(series, start_ms, end_ms, args.gap_s, excl, events)
    rep = build_report(S, start_ms, end_ms, TZ, args.gap_s)
    with open(os.path.join(args.out, "report.md"), "w", encoding="utf-8") as f:
        f.write(rep)

    def enc(o):
        if isinstance(o, tuple):
            return list(o)
        raise TypeError

    summ = {k: v for k, v in S.items() if k not in ("events",)}
    with open(os.path.join(args.out, "summary.json"), "w", encoding="utf-8") as f:
        json.dump(summ, f, ensure_ascii=False, indent=2, default=enc)
    if args.plots:
        if make_plot(series, S, os.path.join(args.out, "overview.png"), TZ, excl):
            log("บันทึกกราฟ overview.png")
    print()
    print(rep)
    log("บันทึกไฟล์ไว้ที่ %s" % os.path.abspath(args.out))


if __name__ == "__main__":
    main()
