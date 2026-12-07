from datetime import timedelta, timezone
from pathlib import Path

BASE_DIR = Path(__file__).resolve().parent
DATA_PATH = BASE_DIR / "data" / "raw" / "hcmc_hourly.csv"
MODEL_DIR = BASE_DIR / "model"
MODEL_PATH = MODEL_DIR / "rain_model.joblib"
METRICS_PATH = MODEL_DIR / "metrics.json"

#Dia diem lay nguon du lieu
LATITUDE, LONGITUDE = 10.823, 106.6296  # Ho Chi Minh City
OPEN_METEO_TIMEZONE = "Asia/Bangkok" 
VN_TZ = timezone(timedelta(hours=7))  # UTC+7
DEFAULT_START_DATE = "2015-01-01"    # Default start date for data download

#Dinh nghia nhan~
RAIN_MM_THRESHOLD = 0.5  # LUONG MUA >= 0.5mm duoc xem la co mua

# 4 khung gio theo mua: 0-6h, 6-12h, 12-18h, 18-24h, start la gio bat dau khung
SLOTS = [
    {"key": "Sang", "label": "Sáng", "start": 6, "end": 12},
    {"key": "Chieu", "label": "Chiều", "start": 12, "end": 18},
    {"key": "Toi", "label": "Tối", "start": 18, "end": 24},
    {"key": "Dem", "label": "Đêm", "start": 0, "end": 6}
]
#list comprehension de tao ra cac ten cot du lieu mua theo tung khung gio
TARGETS = [f"rain_{s['key']}" for s in SLOTS]  # rain_Sang, rain_Chieu, rain_Toi, rain_Dem  


#Dac trung dau vao cua mo hinh
#danh sach cac moc do tre
LAGS_H = [1,3,6] # muc thay doi du lieu so voi 1,3,6 gio truoc (Nam theo cac khung gio trong ngay)
FEATURES = (
    ["temp", "humi"]
    + [f"dtemp_{k}h" for k in LAGS_H]
    + [f"dhumi_{k}h" for k in LAGS_H]
    + ["hour_sin", "hour_cos", "month_sin", "month_cos"]
) #list ['temp', 'humi', 'dtemp_1h', 'dtemp_3h', 'dtemp_6h', 'dhumi_1h', 'dhumi_3h', 'dhumi_6h', 'hour_sin', 'hour_cos', 'month_sin', 'month_cos'] 12 ten cot

HISTORY_TOLERANCE_MIN = 30
# tim ban ghi nam gan moc k gio truoc nhat, neu k = 1, neu co ban ghi 13:20 <= 13:30 thi lay ban ghi.