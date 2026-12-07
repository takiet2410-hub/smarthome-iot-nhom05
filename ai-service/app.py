"""
Microservice Flask cho ID 13: nhan so lieu DHT22 -> tra du bao mua 4 khung gio.
Chay:  python app.py        (lang nghe http://127.0.0.1:5000)
"""
from datetime import timedelta

import joblib
import numpy as np
import pandas as pd
from flask import Flask, jsonify, request

from config import (FEATURES, HISTORY_TOLERANCE_MIN, LAGS_H, MODEL_PATH, SLOTS, VN_TZ)
from features import hours_to_next_start, positive_proba, time_features

app = Flask(__name__)
app.json.ensure_ascii = False          # tra tieng Viet co dau, khong bi ma hoa \uXXXX

if not MODEL_PATH.exists():
    raise SystemExit(f"Chua co mo hinh o {MODEL_PATH}. Hay chay: python download_data.py  roi  python train.py")
bundle = joblib.load(MODEL_PATH)
model = bundle["model"]


def parse_time(v, default=None):
    """Doc chuoi thoi gian ISO bat ky (ke ca dang Supabase tra ve) -> Timestamp co mui gio, quy ve gio Viet Nam."""
    if v in (None, ""):
        return default
    try:
        return pd.to_datetime(v, utc=True).tz_convert(VN_TZ)
    except Exception:
        raise ValueError(f"Thoi gian khong hop le: {v!r}")


def number(body, key, lo, hi):
    v = body.get(key)
    if isinstance(v, bool) or not isinstance(v, (int, float)) or not np.isfinite(v):
        raise ValueError(f"'{key}' phai la so")
    if not (lo <= v <= hi):
        raise ValueError(f"'{key}'={v} nam ngoai khoang hop le [{lo}, {hi}]")
    return float(v)


def lag_deltas(history, ref_time, temp, humi):
    """Voi moi k trong LAGS_H: tim ban ghi gan moc (ref_time - k gio) nhat; neu lech <= dung sai thi tinh muc thay doi."""
    dtemp, dhumi, found = {}, {}, 0
    if not history:
        return dtemp, dhumi, found
    rows = []
    for h in history:
        try:
            rows.append((parse_time(h["t"]), float(h["temp"]), float(h["humi"])))
        except (KeyError, TypeError, ValueError):
            continue                      # bo qua ban ghi hong
    if not rows:
        return dtemp, dhumi, found
    hist = pd.DataFrame(rows, columns=["t", "temp", "humi"])
    for k in LAGS_H:
        target = ref_time - timedelta(hours=k)
        diff = (hist["t"] - target).abs()
        i = diff.idxmin()
        if diff[i] <= timedelta(minutes=HISTORY_TOLERANCE_MIN):
            dtemp[k] = temp - hist.at[i, "temp"]
            dhumi[k] = humi - hist.at[i, "humi"]
            found += 1
    return dtemp, dhumi, found


@app.get("/health")
def health():
    return jsonify({"status": "ok", "model": bundle["name"], "trained_at": bundle["trained_at"],
                    "train_period": bundle["train_period"], "features": bundle["features"]})


@app.post("/predict")
def predict():
    body = request.get_json(silent=True)
    if not isinstance(body, dict):
        return jsonify({"loi": "Can gui JSON (Content-Type: application/json)"}), 400
    try:
        temp = number(body, "temp", -10, 60)
        humi = number(body, "humi", 0, 100)
        now = parse_time(body.get("timestamp"), default=pd.Timestamp.now(tz=VN_TZ))
        ref = parse_time(body.get("reading_time"), default=now)
        dt, dh, found = lag_deltas(body.get("history"), ref, temp, humi)
    except ValueError as e:
        return jsonify({"loi": str(e)}), 400

    # Thoi gian dung de du bao: lam tron xuong gio (khop voi luc huan luyen: moi dong la mot moc gio)
    base = now.floor("h")
    hs, hc, ms, mc = time_features(base.hour, base.month)
    row = {"temp": temp, "humi": humi,
           "hour_sin": float(hs), "hour_cos": float(hc), "month_sin": float(ms), "month_cos": float(mc)}
    for k in LAGS_H:
        row[f"dtemp_{k}h"] = float(dt.get(k, 0.0))     # thieu lich su -> coi nhu khong doi
        row[f"dhumi_{k}h"] = float(dh.get(k, 0.0))
    X = pd.DataFrame([row], columns=FEATURES)
    proba = positive_proba(model, X)[0]

    forecast = []
    for p, s in zip(proba, SLOTS):
        start = base + timedelta(hours=int(hours_to_next_start(base.hour, s["start"])))
        forecast.append({
            "khung": s["key"], "nhan": s["label"], "gio": f"{s['start']:02d}-{s['end']:02d}",
            "ngay": "hôm nay" if start.date() == base.date() else "ngày mai",
            "bat_dau": start.isoformat(),
            "mua": bool(p >= 0.5), "xac_suat": round(float(p), 3),
        })
    forecast.sort(key=lambda f: f["bat_dau"])           # theo thu tu thoi gian tu bay gio

    return jsonify({
        "du_bao": forecast,
        "dau_vao": {"temp": temp, "humi": humi, "thoi_diem_du_bao": base.isoformat(),
                    "thoi_diem_do": ref.isoformat()},
        "lich_su": "day_du" if found == len(LAGS_H) else ("thieu" if found == 0 else "mot_phan"),
        "model": bundle["name"], "trained_at": bundle["trained_at"],
    })


if __name__ == "__main__":
    # 127.0.0.1: chi may nay goi duoc (Node-RED chay cung may). Khong dung debug=True khi demo.
    app.run(host="127.0.0.1", port=5000)