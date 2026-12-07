#!/usr/bin/env python3
"""
เทรนโมเดลทำนาย "ฝนจะตกในชั่วโมงถัดไปหรือไม่" จากข้อมูล Open-Meteo (ดึงด้วย fetch_openmeteo.py)
แล้ว export เป็นไฟล์ C header สำหรับรันบน ESP32 (forward pass ภาษา C ไม่ต้องใช้ไลบรารีเสริม)

ฟีเจอร์ (ต้องหาได้จากเซนเซอร์/เวลาบนบอร์ด)
  dp1h      ความกดเปลี่ยนใน 1 ชม. (hPa)       <- BMP280 + ประวัติใน NVS
  dp3h      ความกดเปลี่ยนใน 3 ชม. (hPa)       <- BMP280 + ประวัติใน NVS
  t_c       อุณหภูมิ (C)                       <- DHT22
  rh        ความชื้นสัมพัทธ์ (%)               <- DHT22
  hour_sin, hour_cos  ชั่วโมงของวัน (เวลาท้องถิ่น) <- NTP
  (ทางเลือก --use-rain-now) rain_now = ฝนในชั่วโมงที่ผ่านมา <- เซนเซอร์ฝน

label: precipitation ของชั่วโมงถัดไป > --rain-threshold (mm)

การแบ่งข้อมูล (--split)
  blocks (ค่าเริ่มต้น)  แบ่งเป็นบล็อกละ --block-days วัน แล้วสุ่มแจกบล็อกเข้า train/val/test ในทุก ๆ 20 บล็อก
                        เพื่อให้ทุกฤดูอยู่ในทุกชุด (เกณฑ์ตัดสินที่เลือกจาก val จะไม่ลำเอียงไปทางฤดูใดฤดูหนึ่ง)
  chrono                แบ่งตามเวลาเรียงต่อกัน (train เก่าสุด -> test ใหม่สุด) ผลจะขึ้นกับฤดูของแต่ละชุด

การเลือกเกณฑ์ตัดสิน (--select)
  precision (ค่าเริ่มต้น)  เกณฑ์ต่ำสุดที่ precision บน validation >= --target-precision (ได้ recall สูงสุดภายใต้เงื่อนไขนี้)
  alarms                   เกณฑ์ต่ำสุดที่ชั่วโมงที่เตือนต่อวันไม่เกิน --max-alarm-hours
  f1                       เกณฑ์ที่ F1 สูงสุด (วิธีเดิม)

ผลพ่วงในรายงาน: จำลองลอจิกเข้า/ออกที่ร่ม (hysteresis) แยกตามฤดู, ablation ของฟีเจอร์ (เทรนซ้ำหลาย seed)

ข้อควรระวัง (ต้องเขียนในรายงาน)
  - ข้อมูลเทรนเป็น reanalysis ไม่ใช่ค่าจากเกจฝนและไม่ใช่ค่าจากเซนเซอร์ของเราเอง
  - DHT22 บนบอร์ดมักอ่านอุณหภูมิสูง/ความชื้นต่ำกว่าอากาศจริงเล็กน้อย (domain shift)
  - ไม่ใช้ความกดสัมบูรณ์เป็นฟีเจอร์ เพราะค่าจาก BMP280 กับกริด 9 กม. ต่างกันได้ 1-2 hPa

ตัวอย่าง
  python train_rain_model.py
  python train_rain_model.py --select alarms --max-alarm-hours 4
  python train_rain_model.py --split chrono --no-ablation
"""
import argparse
import json
import os
import sys

import numpy as np
import pandas as pd
from sklearn.inspection import permutation_importance
from sklearn.metrics import (accuracy_score, average_precision_score, brier_score_loss,
                             f1_score, precision_score, recall_score, roc_auc_score)
from sklearn.neural_network import MLPClassifier
from sklearn.pipeline import Pipeline
from sklearn.preprocessing import StandardScaler

BASE_FEATURES = ["dp1h", "dp3h", "t_c", "rh", "hour_sin", "hour_cos"]
RAINY_MONTHS = (5, 6, 7, 8, 9, 10)   # พ.ค.-ต.ค. = ฤดูฝน, พ.ย.-เม.ย. = ฤดูแล้ง/หนาว


# ------------------------------------------------------------------ ข้อมูล
def build_dataset(csv_path, rain_threshold):
    df = pd.read_csv(csv_path, parse_dates=["time"]).sort_values("time")
    df = df.drop_duplicates("time").set_index("time").asfreq(pd.Timedelta(hours=1))  # ช่องว่างกลายเป็น NaN

    p = df["surface_pressure"]
    feat = pd.DataFrame(index=df.index)
    feat["dp1h"] = p - p.shift(1)
    feat["dp3h"] = p - p.shift(3)
    feat["t_c"] = df["temperature_2m"]
    feat["rh"] = df["relative_humidity_2m"]
    hour = df.index.hour + df.index.minute / 60.0       # เวลาท้องถิ่นตาม timezone ที่ขอจาก API
    feat["hour_sin"] = np.sin(2 * np.pi * hour / 24.0)
    feat["hour_cos"] = np.cos(2 * np.pi * hour / 24.0)

    # precipitation ที่เวลา T = ฝนรวมของชั่วโมงก่อนหน้า T
    rain = (df["precipitation"] > rain_threshold).astype(float).where(df["precipitation"].notna())
    feat["rain_now"] = rain                  # ฝนใน 1 ชม. ที่ผ่านมา (ใช้ประเมิน/เป็นฟีเจอร์ถ้าเลือก)
    data = feat[BASE_FEATURES + ["rain_now"]].copy()
    data["y"] = rain.shift(-1)               # ฝนในชั่วโมงถัดไป
    return data.dropna()


def assign_split(index, mode, block_days, seed, fr_train=0.70, fr_val=0.15):
    n = len(index)
    if mode == "chrono":
        i1, i2 = int(n * fr_train), int(n * (fr_train + fr_val))
        lab = np.array(["train"] * i1 + ["val"] * (i2 - i1) + ["test"] * (n - i2), dtype=object)
        return pd.Series(lab, index=index)
    hours = np.asarray((index - index[0]) / pd.Timedelta(hours=1)).astype(int)
    blk = hours // (24 * block_days)
    nb = int(blk.max()) + 1
    rng = np.random.default_rng(seed)
    group = 20                                  # 20 บล็อกต่อกลุ่ม: ~14 train, 3 val, 3 test (สุ่มลำดับในกลุ่ม)
    lab_of_block = np.empty(nb, dtype=object)
    for g0 in range(0, nb, group):
        ids = np.arange(g0, min(g0 + group, nb))
        m = len(ids)
        n_val = int(round(m * fr_val))
        n_test = int(round(m * (1 - fr_train - fr_val)))
        for k, b in enumerate(rng.permutation(ids)):
            lab_of_block[b] = "test" if k < n_test else ("val" if k < n_test + n_val else "train")
    return pd.Series(lab_of_block[blk], index=index)


def season_mask(index):
    return np.asarray(index.month.isin(RAINY_MONTHS))      # True = ฤดูฝน


# ------------------------------------------------------------------ เมตริก
def clf_metrics(y, pred, prob=None):
    y = np.asarray(y).astype(int)
    pred = np.asarray(pred).astype(int)
    m = {
        "n": int(len(y)),
        "positives": int(y.sum()),
        "precision": float(precision_score(y, pred, zero_division=0)),
        "recall": float(recall_score(y, pred, zero_division=0)),
        "f1": float(f1_score(y, pred, zero_division=0)),
        "accuracy": float(accuracy_score(y, pred)),
    }
    if prob is not None and len(np.unique(y)) > 1:
        m["roc_auc"] = float(roc_auc_score(y, prob))
        m["pr_auc"] = float(average_precision_score(y, prob))
        m["brier"] = float(brier_score_loss(y, prob))
    return m


def prf(y, pred):
    y = np.asarray(y).astype(int)
    pred = np.asarray(pred).astype(bool)
    tp = int((pred & (y == 1)).sum())
    fp = int((pred & (y == 0)).sum())
    fn = int((~pred & (y == 1)).sum())
    pr = tp / (tp + fp) if tp + fp else 0.0
    rc = tp / (tp + fn) if tp + fn else 0.0
    f1 = 2 * pr * rc / (pr + rc) if pr + rc else 0.0
    return pr, rc, f1


def best_rule(train):
    """baseline แบบ if-else: ความกดลด 3 ชม. มากกว่าเกณฑ์ และความชื้นสูงกว่าเกณฑ์"""
    best = None
    y = train["y"].astype(int).values
    for dp in (-0.5, -1.0, -1.5, -2.0, -3.0):
        for rh in (60, 70, 75, 80, 85, 90):
            pred = ((train["dp3h"] < dp) & (train["rh"] > rh)).astype(int).values
            f1 = f1_score(y, pred, zero_division=0)
            if best is None or f1 > best[0]:
                best = (f1, dp, rh)
    return {"dp3h_below": best[1], "rh_above": best[2], "train_f1": float(best[0])}


def rule_predict(df, rule):
    return ((df["dp3h"] < rule["dp3h_below"]) & (df["rh"] > rule["rh_above"])).astype(int).values


def select_threshold(y, p, mode, target_precision, max_alarm_hours, min_alarms=30):
    """เลือกเกณฑ์ ON จากชุด validation ตามเป้าหมายการใช้งาน (ข้ามเกณฑ์ที่เตือนน้อยกว่า min_alarms ครั้ง เพราะ precision ไม่น่าเชื่อถือ)"""
    y = np.asarray(y).astype(int)
    rows = []
    for t in np.round(np.arange(0.02, 0.96, 0.01), 2):
        pred = p >= t
        if pred.sum() < min_alarms:
            continue
        pr, rc, f1 = prf(y, pred)
        rows.append({"thr": float(t), "precision": pr, "recall": rc, "f1": f1,
                     "alarm_hours_per_day": float(24.0 * pred.mean())})
    if not rows:
        return {"thr": 0.5, "precision": 0.0, "recall": 0.0, "f1": 0.0, "alarm_hours_per_day": 0.0,
                "mode": "default", "fallback": True}
    fallback = False
    if mode == "precision":
        ok = [r for r in rows if r["precision"] >= target_precision]
    elif mode == "alarms":
        ok = [r for r in rows if r["alarm_hours_per_day"] <= max_alarm_hours]
    else:
        ok = []
    if mode in ("precision", "alarms") and not ok:
        fallback = True            # เป้าหมายเป็นไปไม่ได้บน validation -> ใช้ F1 สูงสุดแทน
    if ok:
        best = min(ok, key=lambda r: r["thr"])     # เกณฑ์ต่ำสุดที่ผ่านเงื่อนไข = recall สูงสุด
        used = mode
    else:
        best = max(rows, key=lambda r: r["f1"])
        used = "f1"
    out = dict(best)
    out["mode"] = used
    out["fallback"] = fallback
    return out


# ------------------------------------------------------------------ จำลองลอจิกควบคุม
def sim_state(times, p, on, off):
    """จำลองเข้า/ออกที่ร่มแบบ hysteresis ไล่ตามเวลา รีเซ็ตเมื่อข้อมูลไม่ต่อเนื่อง"""
    idx = pd.DatetimeIndex(times)
    gap = np.r_[True, np.diff(idx.values) != np.timedelta64(1, "h")]
    state = np.zeros(len(p), dtype=int)
    cur = 0
    for i in range(len(p)):
        if gap[i]:
            cur = 0
        if p[i] >= on:
            cur = 1
        elif p[i] < off:
            cur = 0
        state[i] = cur
    return state, gap


def controller_summary(state, gap, y, rain_now, mask=None):
    y = np.asarray(y).astype(int)
    rain_now = np.asarray(rain_now).astype(int)
    prev = np.r_[0, state[:-1]]
    entry = (state == 1) & ((prev == 0) | gap)
    if mask is None:
        mask = np.ones(len(state), dtype=bool)
    s, yy, rn, en = state[mask], y[mask], rain_now[mask], entry[mask]
    n = int(mask.sum())
    out = {"n": n, "shade_pct": 100.0 * float(s.mean()) if n else 0.0,
           "entries_per_day": float(en.sum()) / (n / 24.0) if n else 0.0}
    out["cover_next_rain"] = float(s[yy == 1].mean()) if (yy == 1).any() else float("nan")
    on = (yy == 1) & (rn == 0)
    out["cover_onset"] = float(s[on].mean()) if on.any() else float("nan")
    out["wasted_pct"] = 100.0 * float((yy[s == 1] == 0).mean()) if (s == 1).any() else 0.0
    return out


# ------------------------------------------------------------------ โมเดล
def make_pipe(seed):
    return Pipeline([
        ("sc", StandardScaler()),
        ("mlp", MLPClassifier(hidden_layer_sizes=(16, 8), activation="relu", alpha=1e-3,
                              learning_rate_init=1e-3, max_iter=500, early_stopping=True,
                              n_iter_no_change=15, random_state=seed)),
    ])


def train_model(Xtr, ytr, Xva, yva, restarts, seed):
    best = None
    for k in range(restarts):
        pipe = make_pipe(seed + k)
        pipe.fit(Xtr, ytr)
        score = average_precision_score(yva, pipe.predict_proba(Xva)[:, 1])
        print(f"  restart {k + 1}/{restarts}: val PR-AUC = {score:.4f}")
        if best is None or score > best[0]:
            best = (score, pipe)
    return best[1]


def numpy_forward(Xraw, scaler, mlp):
    a = (np.asarray(Xraw, dtype=np.float64) - scaler.mean_) / scaler.scale_
    for W, b in zip(mlp.coefs_[:-1], mlp.intercepts_[:-1]):
        a = np.maximum(a @ W + b, 0.0)
    z = a @ mlp.coefs_[-1] + mlp.intercepts_[-1]
    return 1.0 / (1.0 + np.exp(-z.ravel()))


# ------------------------------------------------------------------ ablation
def run_ablation(configs, tr, va, te, seeds, args):
    results = []
    yte = te["y"].astype(int).values
    m0 = (te["rain_now"] == 0).values
    for name, feats in configs:
        rows = []
        for k in range(seeds):
            pipe = make_pipe(args.seed + 100 + k)
            pipe.fit(tr[feats], tr["y"].astype(int).values)
            p_va = pipe.predict_proba(va[feats])[:, 1]
            p_te = pipe.predict_proba(te[feats])[:, 1]
            sel = select_threshold(va["y"].astype(int).values, p_va, args.select,
                                   args.target_precision, args.max_alarm_hours)
            pr, rc, _ = prf(yte[m0], p_te[m0] >= sel["thr"])
            rows.append({"pr_all": average_precision_score(yte, p_te),
                         "pr_onset": average_precision_score(yte[m0], p_te[m0]),
                         "roc_onset": roc_auc_score(yte[m0], p_te[m0]),
                         "prec": pr, "rec": rc})
        agg = {k: (float(np.mean([r[k] for r in rows])), float(np.std([r[k] for r in rows]))) for k in rows[0]}
        results.append({"name": name, "features": feats, "seeds": seeds, "agg": agg})
        print(f"  {name:28s} PR-AUC(ไม่ตกตอนนี้) = {agg['pr_onset'][0]:.3f} ± {agg['pr_onset'][1]:.3f}")
    return results


# ------------------------------------------------------------------ export C header
def c_array(name, values, per_line=8):
    vals = [f"{float(v):.9g}f" for v in np.asarray(values).ravel()]
    rows = []
    for i in range(0, len(vals), per_line):
        rows.append("  " + ", ".join(vals[i:i + per_line]))
    return f"static const float {name}[{len(vals)}] = {{\n" + ",\n".join(rows) + "\n};\n"


def export_header(path, names, scaler, mlp, on, off, meta):
    n_in = len(names)
    coefs, inter = mlp.coefs_, mlp.intercepts_
    maxw = max([n_in] + [W.shape[1] for W in coefs[:-1]])
    out = []
    out.append("// สร้างอัตโนมัติโดย ml/train_rain_model.py (อย่าแก้ด้วยมือ)")
    out.append(f"// {meta}")
    out.append(f"// ลำดับฟีเจอร์ที่ต้องส่งเข้า rain_predict(): {', '.join(names)}")
    out.append("#pragma once")
    out.append("#include <math.h>\n")
    out.append(f"#define RAIN_N_FEATURES {n_in}")
    out.append(f"#define RAIN_P_ON  {on:.2f}f   // ความน่าจะเป็นที่ควรสั่ง 'เข้าที่ร่ม' (เลือกจากชุด validation ตามเป้าหมายใน report.md)")
    out.append(f"#define RAIN_P_OFF {off:.2f}f   // ต่ำกว่านี้ถึงจะ 'ออกไปตาก' (hysteresis)\n")
    out.append(c_array("RAIN_MEAN", scaler.mean_))
    out.append(c_array("RAIN_SCALE", scaler.scale_))
    for k, (W, b) in enumerate(zip(coefs, inter)):
        out.append(c_array(f"RAIN_W{k}", W))   # เก็บแบบ [เข้า][ออก] -> index = i * OUT + j
        out.append(c_array(f"RAIN_B{k}", b))
    out.append("static inline float rain_predict(const float *x) {")
    out.append(f"  float buf0[{maxw}], buf1[{maxw}];")
    out.append("  float *cur = buf0, *nxt = buf1;")
    out.append("  for (int i = 0; i < RAIN_N_FEATURES; i++) cur[i] = (x[i] - RAIN_MEAN[i]) / RAIN_SCALE[i];")
    for k, W in enumerate(coefs[:-1]):
        i_n, o_n = W.shape
        out.append(f"  for (int j = 0; j < {o_n}; j++) {{")
        out.append(f"    float s = RAIN_B{k}[j];")
        out.append(f"    for (int i = 0; i < {i_n}; i++) s += cur[i] * RAIN_W{k}[i * {o_n} + j];")
        out.append("    nxt[j] = s > 0.0f ? s : 0.0f;")
        out.append("  }")
        out.append("  { float *t = cur; cur = nxt; nxt = t; }")
    last = len(coefs) - 1
    out.append(f"  float z = RAIN_B{last}[0];")
    out.append(f"  for (int i = 0; i < {coefs[-1].shape[0]}; i++) z += cur[i] * RAIN_W{last}[i];")
    out.append("  return 1.0f / (1.0f + expf(-z));")
    out.append("}")
    with open(path, "w", encoding="utf-8") as f:
        f.write("\n".join(out) + "\n")


# ------------------------------------------------------------------ main
def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--csv", default="data/openmeteo_hourly.csv")
    ap.add_argument("--out", default="out")
    ap.add_argument("--rain-threshold", type=float, default=0.1, help="mm ต่อชั่วโมงที่ถือว่าฝนตก (ข้อมูลเก็บละเอียด 0.1 mm ใช้ 0.05 ถ้าจะนับชั่วโมงที่ฝน 0.1 mm)")
    ap.add_argument("--use-rain-now", action="store_true", help="ใช้ 'ฝนในชั่วโมงที่ผ่านมา' เป็นฟีเจอร์ด้วย")
    ap.add_argument("--split", choices=["blocks", "chrono"], default="blocks")
    ap.add_argument("--block-days", type=int, default=7, help="ขนาดบล็อก (วัน) เมื่อใช้ --split blocks")
    ap.add_argument("--select", choices=["precision", "alarms", "f1"], default="precision", help="วิธีเลือกเกณฑ์ ON")
    ap.add_argument("--target-precision", type=float, default=0.5, help="precision ขั้นต่ำบน validation (เมื่อ --select precision)")
    ap.add_argument("--max-alarm-hours", type=float, default=6.0, help="ชั่วโมงที่เตือนสูงสุดต่อวัน (เมื่อ --select alarms)")
    ap.add_argument("--off-ratio", type=float, default=0.5, help="OFF = ON x ค่านี้ (hysteresis)")
    ap.add_argument("--restarts", type=int, default=5, help="จำนวนครั้งที่เทรนด้วย seed ต่างกัน (เลือกตัวที่ดีสุดบน validation)")
    ap.add_argument("--ablation-seeds", type=int, default=5, help="จำนวน seed ต่อชุดฟีเจอร์ในตาราง ablation")
    ap.add_argument("--no-ablation", action="store_true", help="ข้ามตาราง ablation")
    ap.add_argument("--seed", type=int, default=42)
    ap.add_argument("--plots", action="store_true", help="บันทึกกราฟ PR curve / calibration (ต้องมี matplotlib)")
    args = ap.parse_args()

    if not os.path.exists(args.csv):
        sys.exit(f"ไม่พบ {args.csv} ให้รัน fetch_openmeteo.py ก่อน")
    os.makedirs(args.out, exist_ok=True)

    data = build_dataset(args.csv, args.rain_threshold)
    if len(data) < 2000:
        sys.exit(f"ข้อมูลน้อยเกินไป ({len(data)} แถว) ควรมีอย่างน้อยหลายพันชั่วโมง")
    split = assign_split(data.index, args.split, args.block_days, args.seed)
    tr, va, te = data[split == "train"], data[split == "val"], data[split == "test"]
    names = list(BASE_FEATURES) + (["rain_now"] if args.use_rain_now else [])

    print(f"ข้อมูลใช้ได้ {len(data)} แถว ({data.index[0].date()} .. {data.index[-1].date()}) | วิธีแบ่ง: {args.split}")
    split_info = {}
    for nm, d in (("train", tr), ("val", va), ("test", te)):
        rainy = season_mask(d.index)
        split_info[nm] = {"n": len(d), "pos_rate": float(d["y"].mean()),
                          "rainy_n": int(rainy.sum()), "dry_n": int((~rainy).sum()),
                          "rainy_pos": float(d["y"][rainy].mean()) if rainy.any() else float("nan"),
                          "dry_pos": float(d["y"][~rainy].mean()) if (~rainy).any() else float("nan")}
        s = split_info[nm]
        print(f"  {nm:5s} {s['n']:6d} แถว | สัดส่วนฝนชั่วโมงถัดไป {s['pos_rate']:.3f} | "
              f"ฤดูฝน {s['rainy_n']} แถว ({s['rainy_pos']:.3f}) | แล้ง/หนาว {s['dry_n']} แถว ({s['dry_pos']:.3f})")

    Xtr, ytr = tr[names], tr["y"].astype(int).values
    Xva, yva = va[names], va["y"].astype(int).values
    Xte, yte = te[names], te["y"].astype(int).values

    # ---- baseline
    rule = best_rule(tr)
    print(f"baseline if-else: dp3h < {rule['dp3h_below']} และ rh > {rule['rh_above']} (train F1 {rule['train_f1']:.3f})")

    # ---- โมเดลหลัก
    print("เทรนโมเดล MLP (16, 8) ...")
    pipe = train_model(Xtr, ytr, Xva, yva, args.restarts, args.seed)
    scaler, mlp = pipe.named_steps["sc"], pipe.named_steps["mlp"]
    p_va = pipe.predict_proba(Xva)[:, 1]
    p_te = pipe.predict_proba(Xte)[:, 1]

    sel = select_threshold(yva, p_va, args.select, args.target_precision, args.max_alarm_hours)
    on = round(sel["thr"], 2)
    off = round(max(0.02, on * args.off_ratio), 2)
    print(f"เกณฑ์ที่เลือกจาก validation (วิธี {sel['mode']}{' (ใช้แทนเพราะเป้าหมายเป็นไปไม่ได้)' if sel['fallback'] else ''}): "
          f"ON={on} OFF={off} | val precision {sel['precision']:.3f} recall {sel['recall']:.3f} "
          f"เตือน {sel['alarm_hours_per_day']:.1f} ชม./วัน")

    # ---- ประเมินบน test
    results = {
        "model": clf_metrics(yte, (p_te >= on).astype(int), p_te),
        "baseline_rule": clf_metrics(yte, rule_predict(te, rule)),
        "baseline_persistence": clf_metrics(yte, te["rain_now"].astype(int).values),
    }
    m0 = (te["rain_now"] == 0).values
    onset = {
        "n": int(m0.sum()),
        "onset_events": int(yte[m0].sum()),
        "model": clf_metrics(yte[m0], (p_te[m0] >= on).astype(int), p_te[m0]),
        "baseline_rule": clf_metrics(yte[m0], rule_predict(te[m0], rule)),
    }
    thr_table = []
    for t in (0.1, 0.2, 0.3, 0.4, 0.5, 0.6, 0.7):
        pr_, rc_, _ = prf(yte, p_te >= t)
        thr_table.append({"threshold": t, "precision": pr_, "recall": rc_,
                          "alarm_hours_per_day": float(24.0 * (p_te >= t).mean())})

    # ---- จำลองลอจิกควบคุม (แยกตามฤดู)
    ai_state, gap = sim_state(te.index, p_te, on, off)
    rn = te["rain_now"].astype(int).values
    states = {
        "เซนเซอร์ฝนอย่างเดียว (ไม่มี AI)": np.asarray(rn),
        "AI อย่างเดียว": ai_state,
        "เซนเซอร์ฝน + AI (ตามแผน)": np.maximum(ai_state, rn),
    }
    rainy_te = season_mask(te.index)
    ctrl = {}
    for sname, smask in (("ทั้งหมด", None), ("ฤดูฝน (พ.ค.-ต.ค.)", rainy_te), ("แล้ง/หนาว (พ.ย.-เม.ย.)", ~rainy_te)):
        ctrl[sname] = {k: controller_summary(v, gap, yte, rn, smask) for k, v in states.items()}

    # ---- ผลตามฤดู ที่เกณฑ์ที่เลือก
    season_tab = {}
    for sname, smask in (("ฤดูฝน (พ.ค.-ต.ค.)", rainy_te), ("แล้ง/หนาว (พ.ย.-เม.ย.)", ~rainy_te)):
        if smask.sum() == 0:
            continue
        pr_, rc_, f1_ = prf(yte[smask], p_te[smask] >= on)
        mm = smask & m0
        pr0, rc0, _ = prf(yte[mm], p_te[mm] >= on) if mm.any() else (0.0, 0.0, 0.0)
        season_tab[sname] = {"n": int(smask.sum()), "pos_rate": float(yte[smask].mean()),
                             "precision": pr_, "recall": rc_, "f1": f1_,
                             "onset_precision": pr0, "onset_recall": rc0,
                             "alarm_hours_per_day": float(24.0 * (p_te[smask] >= on).mean())}

    imp = permutation_importance(pipe, Xva, yva, scoring="average_precision", n_repeats=5,
                                 random_state=args.seed)
    importance = sorted(zip(names, imp.importances_mean), key=lambda x: -x[1])

    # ---- ablation
    ablation = None
    if not args.no_ablation:
        print(f"ablation: เทรนซ้ำ {args.ablation_seeds} seed ต่อชุดฟีเจอร์ ...")
        configs = [("ครบทุกฟีเจอร์", names),
                   ("ไม่มีความกด (dp1h, dp3h)", [f for f in names if f not in ("dp1h", "dp3h")]),
                   ("ไม่มีเวลาของวัน", [f for f in names if not f.startswith("hour_")]),
                   ("ไม่มี DHT22 (t_c, rh)", [f for f in names if f not in ("t_c", "rh")]),
                   ("ความกดอย่างเดียว", ["dp1h", "dp3h"]),
                   ("เวลาของวันอย่างเดียว", ["hour_sin", "hour_cos"])]
        ablation = run_ablation(configs, tr, va, te, args.ablation_seeds, args)

    # ---- ตรวจว่า forward pass แบบ numpy (เหมือนโค้ด C) ตรงกับ sklearn
    ref = pipe.predict_proba(Xva)[:, 1]
    diff = float(np.max(np.abs(numpy_forward(Xva.values, scaler, mlp) - ref)))
    print(f"ตรวจ forward pass เทียบ sklearn: ผลต่างสูงสุด {diff:.2e}")
    if diff > 1e-6:
        sys.exit("forward pass ไม่ตรงกับ sklearn (ไม่ควรเกิดขึ้น) หยุดการ export")

    # ---- export
    meta = (f"เทรนจาก {args.csv} ({len(data)} แถว, แบ่ง {args.split}) ฟีเจอร์ {len(names)} ตัว "
            f"val PR-AUC {average_precision_score(yva, p_va):.3f} เลือกเกณฑ์วิธี {sel['mode']}")
    export_header(os.path.join(args.out, "rain_model.h"), names, scaler, mlp, on, off, meta)

    summary = {"features": names, "split": args.split, "split_info": split_info,
               "selection": sel, "thresholds": {"on": on, "off": off}, "rule": rule,
               "test": results, "test_not_raining_now": onset, "threshold_table_test": thr_table,
               "controller_test": ctrl, "season_test": season_tab,
               "importance": {k: float(v) for k, v in importance},
               "ablation": ablation}
    with open(os.path.join(args.out, "metrics.json"), "w", encoding="utf-8") as f:
        json.dump(summary, f, ensure_ascii=False, indent=2)
    try:
        import joblib
        joblib.dump(pipe, os.path.join(args.out, "model.joblib"))
    except Exception as e:  # ไม่บังคับ
        print("บันทึก model.joblib ไม่ได้:", e)

    write_report(os.path.join(args.out, "report.md"), args, data, split_info, names, rule, sel, on, off,
                 results, onset, thr_table, ctrl, season_tab, importance, ablation)
    if args.plots:
        make_plots(args.out, yte, p_te, te, rule)

    print("\nผลบนชุด test")
    for k, v in results.items():
        print(f"  {k:22s} P={v['precision']:.3f} R={v['recall']:.3f} F1={v['f1']:.3f}"
              + (f" PR-AUC={v['pr_auc']:.3f} ROC-AUC={v['roc_auc']:.3f}" if "pr_auc" in v else ""))
    print("ลอจิกควบคุม (ทั้งหมดใน test): ราวอยู่ใต้ร่ม % | เข้าที่ร่มต่อวัน | ครอบคลุมฝนที่กำลังจะเริ่มตก")
    for k, v in ctrl["ทั้งหมด"].items():
        print(f"  {k:34s} {v['shade_pct']:5.1f}% | {v['entries_per_day']:.2f} | {v['cover_onset']:.2f}")
    print(f"เก็บผลไว้ที่ {args.out}/ : rain_model.h, metrics.json, report.md, model.joblib")
    print("นำ rain_model.h ไปไว้ที่ include/ ของโปรเจกต์ PlatformIO")


def write_report(path, args, data, split_info, names, rule, sel, on, off, results, onset, thr_table,
                 ctrl, season_tab, importance, ablation):
    def row(name, m):
        extra = f"{m['pr_auc']:.3f} | {m['roc_auc']:.3f}" if "pr_auc" in m else "- | -"
        return f"| {name} | {m['precision']:.3f} | {m['recall']:.3f} | {m['f1']:.3f} | {extra} |"

    L = []
    L.append("# ผลการเทรนโมเดลทำนายฝน (สร้างอัตโนมัติ)\n")
    L.append(f"- ข้อมูล: `{args.csv}` ใช้ได้ {len(data)} แถว (รายชั่วโมง) {data.index[0].date()} ถึง {data.index[-1].date()}")
    if args.split == "blocks":
        L.append(f"- วิธีแบ่ง: **บล็อก** ละ {args.block_days} วัน สุ่มแจกเข้า train/val/test (~70/15/15) ในทุก ๆ 20 บล็อก ให้ทุกฤดูอยู่ในทุกชุด "
                 "(ชั่วโมงที่ติดกับรอยต่อของบล็อกอาจมีข้อมูลซ้อนเล็กน้อย เพราะฟีเจอร์ใช้ความกดย้อนหลัง 3 ชม.)")
    else:
        L.append("- วิธีแบ่ง: **ตามเวลาเรียงต่อกัน** (train เก่าสุด -> test ใหม่สุด) ผลจึงขึ้นกับฤดูของแต่ละชุด")
    L.append("")
    L.append("| ชุด | แถว | สัดส่วนฝนชั่วโมงถัดไป | แถวฤดูฝน (สัดส่วนฝน) | แถวแล้ง/หนาว (สัดส่วนฝน) |")
    L.append("|---|---|---|---|---|")
    for nm in ("train", "val", "test"):
        s = split_info[nm]
        L.append(f"| {nm} | {s['n']} | {s['pos_rate']:.3f} | {s['rainy_n']} ({s['rainy_pos']:.3f}) | {s['dry_n']} ({s['dry_pos']:.3f}) |")
    L.append("")
    L.append(f"- ฟีเจอร์: {', '.join(names)}")
    L.append(f"- label: ฝนในชั่วโมงถัดไป > {args.rain_threshold} mm")
    meaning = {"precision": f"ต่ำสุดที่ precision บน validation >= {args.target_precision}",
               "alarms": f"ต่ำสุดที่ชั่วโมงเตือนไม่เกิน {args.max_alarm_hours} ชม./วัน บน validation",
               "f1": "F1 สูงสุดบน validation"}[sel["mode"]]
    L.append(f"- เกณฑ์ตัดสิน: ON = **{on}**, OFF = **{off}** (วิธี: {meaning}"
             + (" ; เป้าหมายที่ตั้งไว้เป็นไปไม่ได้บน validation จึงใช้ F1 สูงสุดแทน" if sel["fallback"] else "") + ")")
    L.append(f"  - บน validation ที่เกณฑ์นี้: precision {sel['precision']:.3f}, recall {sel['recall']:.3f}, เตือน {sel['alarm_hours_per_day']:.1f} ชม./วัน")
    L.append(f"- baseline if-else: ความกดลดใน 3 ชม. < {rule['dp3h_below']} hPa และความชื้น > {rule['rh_above']}%\n")

    L.append("## ผลบนชุด test ทั้งหมด\n")
    L.append("| วิธี | Precision | Recall | F1 | PR-AUC | ROC-AUC |")
    L.append("|---|---|---|---|---|---|")
    L.append(row("โมเดล MLP", results["model"]))
    L.append(row("if-else (ความกด + ความชื้น)", results["baseline_rule"]))
    L.append(row("persistence (ตอนนี้ตก = ชั่วโมงหน้าตก)", results["baseline_persistence"]))
    L.append(f"\n## เฉพาะชั่วโมงที่ \"ตอนนี้ยังไม่มีฝน\" (กรณีที่ต้องทำนายล่วงหน้า, n = {onset['n']}, ฝนเริ่มตก = {onset['onset_events']})\n")
    L.append("| วิธี | Precision | Recall | F1 | PR-AUC | ROC-AUC |")
    L.append("|---|---|---|---|---|---|")
    L.append(row("โมเดล MLP", onset["model"]))
    L.append(row("if-else", onset["baseline_rule"]))
    L.append(f"\nสัดส่วนฝนเริ่มตกในกลุ่มนี้ = {onset['onset_events'] / max(onset['n'], 1):.3f} (PR-AUC ของการเดาสุ่ม ≈ ค่านี้)")

    L.append("\n## ผลแยกตามฤดู (ชุด test ที่เกณฑ์ ON ที่เลือก)\n")
    L.append("| ฤดู | แถว | สัดส่วนฝน | Precision | Recall | เตือน (ชม./วัน) | Precision (ยังไม่ตกตอนนี้) | Recall (ยังไม่ตกตอนนี้) |")
    L.append("|---|---|---|---|---|---|---|---|")
    for k, v in season_tab.items():
        L.append(f"| {k} | {v['n']} | {v['pos_rate']:.3f} | {v['precision']:.3f} | {v['recall']:.3f} | "
                 f"{v['alarm_hours_per_day']:.1f} | {v['onset_precision']:.3f} | {v['onset_recall']:.3f} |")

    L.append("\n## จำลองลอจิกควบคุมราว (ชุด test, hysteresis ON/OFF ตามข้างบน)\n")
    L.append("คำอธิบาย: \"ครอบคลุมฝนที่กำลังจะเริ่มตก\" = สัดส่วนของชั่วโมงที่ฝนเริ่มตก (ตอนนี้ยังไม่ตก) ที่ราวอยู่ใต้ร่มอยู่แล้วก่อนฝนมา "
             "เซนเซอร์ฝนอย่างเดียวจะเป็น 0 เสมอตามนิยาม ส่วน \"ใต้ร่มที่ชั่วโมงหน้าไม่ตก\" คือความสิ้นเปลืองจากการเตือนเกิน\n")
    for sname, d in ctrl.items():
        L.append(f"**{sname}**\n")
        L.append("| ลอจิก | ราวอยู่ใต้ร่ม (% ของเวลา) | เข้าที่ร่มต่อวัน | ครอบคลุมฝนชั่วโมงหน้า | ครอบคลุมฝนที่กำลังจะเริ่มตก | ใต้ร่มที่ชั่วโมงหน้าไม่ตก (%) |")
        L.append("|---|---|---|---|---|---|")
        for k, v in d.items():
            L.append(f"| {k} | {v['shade_pct']:.1f} | {v['entries_per_day']:.2f} | {v['cover_next_rain']:.3f} | "
                     f"{v['cover_onset']:.3f} | {v['wasted_pct']:.1f} |")
        L.append("")

    L.append("## ผลที่แต่ละเกณฑ์ตัดสิน (ชุด test, ใช้วิเคราะห์เท่านั้น ห้ามใช้เลือกเกณฑ์)\n")
    L.append("| เกณฑ์ P | Precision | Recall | เตือน (ชม./วัน) |")
    L.append("|---|---|---|---|")
    for t in thr_table:
        L.append(f"| {t['threshold']:.1f} | {t['precision']:.3f} | {t['recall']:.3f} | {t['alarm_hours_per_day']:.1f} |")

    L.append("\n## ความสำคัญของฟีเจอร์ (permutation importance บน validation, วัดจาก PR-AUC ที่ลดลง)\n")
    L.append("| ฟีเจอร์ | ความสำคัญ |")
    L.append("|---|---|")
    for k, v in importance:
        L.append(f"| {k} | {v:.4f} |")

    if ablation:
        L.append(f"\n## Ablation: ฟีเจอร์แต่ละกลุ่มช่วยแค่ไหน (เทรนซ้ำ {ablation[0]['seeds']} seed, ชุด test, ค่าเฉลี่ย ± ส่วนเบี่ยงเบนมาตรฐาน)\n")
        L.append("PR-AUC (ทั้งหมด) คิดจากชุด test ทั้งหมด ส่วนคอลัมน์อื่นคิดเฉพาะชั่วโมงที่ \"ตอนนี้ยังไม่มีฝน\" โดย Precision/Recall ใช้เกณฑ์ที่เลือกจาก validation ด้วยวิธีเดียวกับโมเดลหลัก\n")
        L.append("| ชุดฟีเจอร์ | PR-AUC (ทั้งหมด) | PR-AUC (ยังไม่ตก) | ROC-AUC (ยังไม่ตก) | Precision | Recall |")
        L.append("|---|---|---|---|---|---|")
        for a in ablation:
            g = a["agg"]
            f = lambda k: f"{g[k][0]:.3f} ± {g[k][1]:.3f}"
            L.append(f"| {a['name']} | {f('pr_all')} | {f('pr_onset')} | {f('roc_onset')} | {f('prec')} | {f('rec')} |")
        L.append("\nหมายเหตุ: แถวที่ Recall ≈ 1.000 และ Precision ≈ สัดส่วนฝนของกลุ่ม คือชุดฟีเจอร์ที่แทบไม่มีความสามารถทำนาย (เป้าหมาย precision เป็นไปไม่ได้บน validation จึงใช้เกณฑ์ที่ทำนายฝนเกือบทุกชั่วโมง) ให้ดู PR-AUC / ROC-AUC เป็นหลัก ค่า PR-AUC ของการเดาสุ่ม ≈ สัดส่วนฝนในกลุ่มนั้น")
        L.append("\nวิธีอ่าน: ถ้าความต่างระหว่างสองแถวเล็กกว่าส่วนเบี่ยงเบน (±) อย่าสรุปว่าฟีเจอร์นั้นช่วยหรือไม่ช่วย "
                 "แถว \"ไม่มีความกด\" เทียบกับ \"ครบทุกฟีเจอร์\" บอกว่า BMP280 เพิ่มอะไรให้โมเดลจริง ๆ")

    L.append("\n## ข้อจำกัดที่ต้องระบุในรายงาน\n")
    L.append("- ข้อมูลเทรนเป็น reanalysis (ความละเอียดราว 9-10 กม.) ไม่ใช่ค่าจากเกจวัดฝนหรือเซนเซอร์ของเรา")
    L.append("- ค่า DHT22 บนบอร์ดต่างจากอากาศจริงเล็กน้อย โมเดลจึงอาจแม่นน้อยลงเมื่อใช้งานจริง ควรเทียบกับข้อมูลที่เก็บเองใน NETPIE")
    L.append("- ความกดอากาศสัมบูรณ์ของ BMP280 กับ Open-Meteo ต่างกันได้ 1-2 hPa จึงใช้เฉพาะค่าที่เปลี่ยนไป (dp1h, dp3h)")
    L.append("- การแบ่งแบบบล็อกทำให้ train/test มาจากช่วงเวลาปะปนกัน ผลจึงไม่ใช่การทำนายอนาคตจริง ถ้าต้องการเช็กแบบนั้น ให้รันซ้ำด้วย `--split chrono`")
    L.append("- ช่วงทดสอบจริง (ปลาย พ.ย.-ธ.ค.) เป็นฤดูแล้ง/หนาว ฝนน้อยกว่าฤดูฝน ให้ดูแถวฤดูแล้งในตารางแยกตามฤดู และต้องจำลองฝนตอนเดโม")
    with open(path, "w", encoding="utf-8") as f:
        f.write("\n".join(L) + "\n")


def make_plots(outdir, y, p, te, rule):
    try:
        import matplotlib
        matplotlib.use("Agg")
        import matplotlib.pyplot as plt
        from sklearn.calibration import calibration_curve
        from sklearn.metrics import precision_recall_curve
    except Exception as e:
        print("ข้ามการวาดกราฟ:", e)
        return
    pr, rc, _ = precision_recall_curve(y, p)
    plt.figure(figsize=(5, 4))
    plt.plot(rc, pr, label="MLP")
    rp = rule_predict(te, rule)
    plt.scatter([recall_score(y, rp, zero_division=0)], [precision_score(y, rp, zero_division=0)],
                color="red", label="if-else")
    plt.xlabel("Recall"); plt.ylabel("Precision"); plt.legend(); plt.title("PR curve (test)")
    plt.tight_layout(); plt.savefig(os.path.join(outdir, "pr_curve.png"), dpi=150); plt.close()
    frac, mean = calibration_curve(y, p, n_bins=10, strategy="quantile")
    plt.figure(figsize=(5, 4))
    plt.plot(mean, frac, marker="o"); plt.plot([0, 1], [0, 1], "--", color="gray")
    plt.xlabel("Predicted probability"); plt.ylabel("Observed rain fraction"); plt.title("Calibration (test)")
    plt.tight_layout(); plt.savefig(os.path.join(outdir, "calibration.png"), dpi=150); plt.close()


if __name__ == "__main__":
    main()
