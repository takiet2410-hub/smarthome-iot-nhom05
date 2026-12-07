# tao cac dac trung va nhan cho xay dung mo hinh"
import numpy as np
import pandas as pd

from config import FEATURES, LAGS_H, RAIN_MM_THRESHOLD, SLOTS

def time_features(hour, month):
    """Ma hoa gio (0-23) va thang (1-12) thanh 2 dac trung sin/cos"""
    """neu de nhu logic binh thuong thi mo hinh se thay 1 gio cach 24h 23 don vi"""
    """ Dung vay de mo hinh hieu tinh chu ky hon"""
    hour = np.asarray(hour, dtype = float)
    month = np.asanyarray(month, dtype = float)
    h = 2 * np.pi * hour / 24.0
    m = 2 * np.pi * (month - 1) / 12.0
    return np.sin(h), np.cos(h), np.sin(m), np.cos(m)


def build_features(df):
    """df: Dataframe chua cot time, temp, humi, precip"""
    """Trong do cot time (datetime moi dong la 1 gio lien tuc)"""
    """Ham nay tra ve Dataframe chua cac dac trung cho mo hinh (co NaN o dau chuooi)"""
    out = pd.DataFrame(index=df.index)
    out["temp"] = df["temp"]
    out["humi"] = df["humi"]
    for k in LAGS_H:
        out[f"dtemp_{k}h"] = df["temp"] - df["temp"].shift(k) #Nhiet do bay gio - nhiet do k gio truoc
        out[f"dhumi_{k}h"] = df["humi"] - df["humi"].shift(k) #Do am bay gio - do am k gio truoc
    hs, hc, ms, mc = time_features(df["time"].dt.hour, df["time"].dt.month) # convert hour, month sang dac trung sin/cos
    out["hour_sin"], out["hour_cos"], out["month_sin"], out["month_cos"] = hs, hc, ms, mc
    return out[FEATURES] #tra ve cac cot dac trung theo thu tu trong FEATURES

def hours_to_next_start(hour, start):
    ### So gio tu 'hour' (gio hien tai) toi lan bat dau ke tiep
    ### cua khung gio bat dau 'start' khac.
    return ((start - np.asarray(hour)-1) % 24) + 1

def build_labels(df):
    """
    Nhan cho tung khung: 1 neu khung ke tiep co mua, 0 neu khong mua, NaN neu chua co du du lieu tuong lai

    Quy uoc: tren open meteo, tong luong mua precip trong khung h la tong luong mua cua gio truoc do (h-1 -> h)
    Vi vay khung bat dau luc gio j (vd 6h) thi se bao gom cac moc j+1, j+2, .. j+6 (7-12h)
    """
    precip = df["precip"].to_numpy(dtype=float)
    n = len(df)
    idx = np.arange(n)
    hours = df["time"].dt.hour.to_numpy()
    cs = np.concatenate([[0.0], np.cumsum(precip)])  # cs[i] = tong luong mua tu 0 -> i-1

    labels = {}
    for s in SLOTS:
        j = idx + hours_to_next_start(hours, s["start"])  # index cua gio bat dau khung ke tiep
        valid = (j + 6) <= (n -1)
        lab = np.full(n, np.nan)
        jj = j[valid]
        total = cs[jj + 7] - cs[jj + 1] # tong precip[jj+1 ... jj+6]
        lab[valid] = (total >= RAIN_MM_THRESHOLD).astype(float) # 1 neu co mua, 0 neu khong mua
        labels[f"rain_{s['key']}"] = lab
    return pd.DataFrame(labels, index=df.index)

def positive_proba(model, X):
    """Xac suat mua (lop 1) cho moi khung  -> mang (so_dong, so_khung). Dung duoc cho RandomForest da dau ra va MultiOutputClassifier."""
    probs = model.predict_proba(X)          # danh sach: moi khung mot mang (so_dong, so_lop)
    cols = []
    for i, p in enumerate(probs):
        classes = list(model.classes_[i])
        cols.append(p[:, classes.index(1)] if 1 in classes else np.zeros(len(X)))
    return np.column_stack(cols)