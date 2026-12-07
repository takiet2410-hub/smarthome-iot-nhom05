import argparse
import time
from datetime import date, timedelta

import pandas as pd
import requests

from config import DATA_PATH, DEFAULT_START_DATE, LATITUDE, LONGITUDE, OPEN_METEO_TIMEZONE

URL = "https://archive-api.open-meteo.com/v1/archive"

def fetch_range(start, end, retries=4):
    params = {
        "latitude": LATITUDE,
        "longitude": LONGITUDE,
        "start_date": start,
        "end_date": end,
        "hourly": "temperature_2m,relativehumidity_2m,precipitation",
        "timezone": OPEN_METEO_TIMEZONE,
    }
    for attempt in range(1, retries + 1):
        r = requests.get(URL, params=params, timeout = 60)
        if r.status_code == 200:
            h = r.json()["hourly"]
            return pd.DataFrame({
                "time": h["time"],
                "temp": h["temperature_2m"],
                "humi": h["relativehumidity_2m"],
                "precip": h["precipitation"],
            })
        wait = 5 * attempt
        print(f"  Loi {r.status_code}: {r.text[:200]} -> thu lai sau {wait}s ({attempt}/{retries})")
        time.sleep(wait)
    raise RuntimeError(f"Khong tai duoc du lieu {start} -> {end}")

def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--start", default=DEFAULT_START_DATE)
    ap.add_argument("--end", default=None, help = "mac dinh: lay 7 ngay truoc, du lieu luu tre")
    args = ap.parse_args()

    start = date.fromisoformat(args.start)
    end = date.fromisoformat(args.end) if args.end else date.today() - timedelta(days=7)

    frames = []
    for year in range(start.year, end.year + 1): # tai theo tung nam
        a = max(start, date(year, 1, 1))
        b = min(end, date(year, 12, 31))

        print(f"Tai {a} -> {b} ...")
        frames.append(fetch_range(a.isoformat(), b.isoformat()))
        time.sleep(1) 

    df = pd.concat(frames, ignore_index=True)
    df["time"] = pd.to_datetime(df["time"])
    df = df.sort_values("time").drop_duplicates("time")
    DATA_PATH.parent.mkdir(parents=True, exist_ok=True)
    df.to_csv(DATA_PATH, index=False)
    print(f"Da luu {len(df)} dong ({df['time'].min()} -> {df['time'].max()}) vao {DATA_PATH}")
    print("So o thieu du lieu moi cot:\n", df.isna().sum().to_string())

if __name__ == "__main__":
    main()