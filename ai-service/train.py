import json
from datetime import datetime

import joblib
import numpy as np
import pandas as pd
from sklearn.ensemble import RandomForestClassifier
from sklearn.linear_model import LogisticRegression
from sklearn.metrics import (accuracy_score, confusion_matrix, f1_score, precision_score, recall_score, roc_auc_score)

from sklearn.multioutput import MultiOutputClassifier
from sklearn.pipeline import make_pipeline
from sklearn.preprocessing import StandardScaler

from config import (DATA_PATH, FEATURES, METRICS_PATH, MODEL_DIR, MODEL_PATH, RAIN_MM_THRESHOLD, SLOTS, TARGETS)
from features import build_features, build_labels, positive_proba #ham ho tro tinh dac trung va nhan cho mo hinh, xay dung proba de tinh xac suat mua cho moi khung gio

TEST_FRACTION = 0.20      # 20% THOI GIAN CUOI dung de kiem tra
GAP_HOURS = 30            # chua khoang trong giua train va test (nhan nhin toi ~30 gio tuong lai) de tranh ro ri du lieu


def load_clean(path):
    df = pd.read_csv(path, parse_dates=["time"]).sort_values("time").drop_duplicates("time")
    # dam bao chuoi gio LIEN TUC (thieu gio nao thi them dong NaN roi noi suy)
    full = pd.date_range(df["time"].min(), df["time"].max(), freq="h")
    df = df.set_index("time").reindex(full).rename_axis("time").reset_index()
    n_gap = int(df["temp"].isna().sum())
    df[["temp", "humi"]] = df[["temp", "humi"]].interpolate(limit=3, limit_direction="both")
    df["precip"] = df["precip"].fillna(0.0)
    print(f"Du lieu: {len(df)} gio ({df['time'].min()} -> {df['time'].max()}), o thieu da bu: {n_gap}")
    return df


def evaluate(name, Y_true, proba):
    """Tinh chi so cho tung khung. Y_true: (n,4) 0/1; proba: (n,4) xac suat mua."""
    pred = (proba >= 0.5).astype(int)
    rows = {}
    for i, s in enumerate(SLOTS):
        y, p, pr = Y_true[:, i], pred[:, i], proba[:, i]
        tn, fp, fn, tp = confusion_matrix(y, p, labels=[0, 1]).ravel()
        rows[s["key"]] = {
            "ty_le_mua_thuc_te": round(float(y.mean()), 4),
            "accuracy": round(float(accuracy_score(y, p)), 4),
            "baseline_luon_doan_khong_mua": round(float(1 - y.mean()), 4),
            "precision": round(float(precision_score(y, p, zero_division=0)), 4),
            "recall": round(float(recall_score(y, p, zero_division=0)), 4),
            "f1": round(float(f1_score(y, p, zero_division=0)), 4),
            "roc_auc": round(float(roc_auc_score(y, pr)), 4) if len(np.unique(y)) == 2 else None,
            "tn_fp_fn_tp": [int(tn), int(fp), int(fn), int(tp)],
        }
    rows["TRUNG_BINH"] = {
        "accuracy": round(float(np.mean([rows[s["key"]]["accuracy"] for s in SLOTS])), 4),
        "f1": round(float(np.mean([rows[s["key"]]["f1"] for s in SLOTS])), 4),
    }
    print(f"\n=== {name} (tren tap KIEM TRA) ===")
    print(f"{'Khung':<8}{'mua thuc':>9}{'acc':>8}{'baseline':>10}{'prec':>8}{'recall':>8}{'F1':>8}{'AUC':>8}")
    for s in SLOTS:
        r = rows[s["key"]]
        auc = f"{r['roc_auc']:.3f}" if r["roc_auc"] is not None else "  -  "
        print(f"{s['key']:<8}{r['ty_le_mua_thuc_te']:>9.3f}{r['accuracy']:>8.3f}{r['baseline_luon_doan_khong_mua']:>10.3f}"
              f"{r['precision']:>8.3f}{r['recall']:>8.3f}{r['f1']:>8.3f}{auc:>8}")
    print(f"{'TB':<8}{'':>9}{rows['TRUNG_BINH']['accuracy']:>8.3f}{'':>10}{'':>8}{'':>8}{rows['TRUNG_BINH']['f1']:>8.3f}")
    return rows


def main():
    MODEL_DIR.mkdir(parents=True, exist_ok=True)
    df = load_clean(DATA_PATH)

    # ---- Dac trung + nhan ----
    X = build_features(df)
    Y = build_labels(df)
    data = pd.concat([df[["time"]], X, Y], axis=1).dropna().reset_index(drop=True)
    print(f"Sau khi bo dong thieu (dau chuoi thieu dac trung tre, cuoi chuoi thieu tuong lai): {len(data)} mau")

    # ---- Chia THEO THOI GIAN (khong xao tron ngau nhien) ----
    n = len(data)
    i_test = int(n * (1 - TEST_FRACTION))
    train = data.iloc[: i_test - GAP_HOURS]
    test = data.iloc[i_test:]
    print(f"Train: {len(train)} mau ({train['time'].min():%Y-%m-%d} -> {train['time'].max():%Y-%m-%d})")
    print(f"Test : {len(test)} mau ({test['time'].min():%Y-%m-%d} -> {test['time'].max():%Y-%m-%d})")
    X_tr, Y_tr = train[FEATURES], train[TARGETS].astype(int).to_numpy()
    X_te, Y_te = test[FEATURES], test[TARGETS].astype(int).to_numpy()
    print("Ty le mua trong tap train:", {s["key"]: round(float(v), 3) for s, v in zip(SLOTS, Y_tr.mean(axis=0))})

    # ---- Mo hinh 1: Random Forest (mo hinh chinh) ----
    rf = RandomForestClassifier(
        n_estimators=100, max_depth=10, min_samples_leaf=50,
        class_weight="balanced_subsample", n_jobs=-1, random_state=42)
    rf.fit(X_tr, Y_tr)

    # ---- Mo hinh 2: Logistic Regression (doi chieu) ----
    lr = MultiOutputClassifier(make_pipeline(
        StandardScaler(), LogisticRegression(max_iter=2000, class_weight="balanced")))
    lr.fit(X_tr, Y_tr)

    m_rf = evaluate("Random Forest", Y_te, positive_proba(rf, X_te))
    m_lr = evaluate("Logistic Regression", Y_te, positive_proba(lr, X_te))

    imp = sorted(zip(FEATURES, rf.feature_importances_), key=lambda t: -t[1])
    print("\nDo quan trong cua dac trung (Random Forest):")
    for name, v in imp:
        print(f"  {name:<12}{v:.3f}")

    better = "Random Forest" if m_rf["TRUNG_BINH"]["f1"] >= m_lr["TRUNG_BINH"]["f1"] else "Logistic Regression"
    print(f"\nF1 trung binh: RF={m_rf['TRUNG_BINH']['f1']:.3f} | LR={m_lr['TRUNG_BINH']['f1']:.3f} -> tot hon: {better}")

    # ---- Luu mo hinh chinh (Random Forest, theo proposal) + chi so ----
    bundle = {
        "name": "RandomForest",
        "model": rf,
        "features": FEATURES,
        "targets": TARGETS,
        "rain_mm_threshold": RAIN_MM_THRESHOLD,
        "trained_at": datetime.now().isoformat(timespec="seconds"),
        "train_period": [str(train["time"].min()), str(train["time"].max())],
    }
    joblib.dump(bundle, MODEL_PATH, compress=3)
    METRICS_PATH.write_text(json.dumps({
        "random_forest": m_rf, "logistic_regression": m_lr,
        "feature_importance": {k: round(float(v), 4) for k, v in imp},
        "n_train": len(train), "n_test": len(test),
        "test_period": [str(test["time"].min()), str(test["time"].max())],
        "rain_mm_threshold": RAIN_MM_THRESHOLD,
    }, ensure_ascii=False, indent=2), encoding="utf-8")
    size_mb = MODEL_PATH.stat().st_size / 1e6
    print(f"\nDa luu mo hinh: {MODEL_PATH} ({size_mb:.1f} MB) va {METRICS_PATH}")


if __name__ == "__main__":
    main()