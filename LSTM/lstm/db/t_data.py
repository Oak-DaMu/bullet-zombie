import csv
import os
import random
from datetime import datetime, timedelta

random.seed(42)

CSV_PATH = "InfluxDB.csv"

# 数据参数
TOTAL_ROWS = 1000       # 总数据量
SEQ_LEN = 20            # 输入窗口长度
STRIDE = 20             # 滑动步长

DAY_START = datetime(2024, 1, 1, 6, 0, 0)

# 生成连续的1000个分钟时间点
timestamps = [
    DAY_START + timedelta(minutes=i)
    for i in range(TOTAL_ROWS)
]

rows = []

for i, timestamp in enumerate(timestamps):
    hhmmss = timestamp.strftime("%H%M%S")

    minute_of_day = timestamp.hour * 60 + timestamp.minute

    # 生成光照数值
    base_light = 300 + 600 * (
        1 - abs(12 * 60 - minute_of_day) / (6 * 60)
    )

    light_value = round(
        max(0, min(1000, base_light + random.gauss(0, 60))),
        1
    )

    # 默认标签全部补0
    label_0 = 0
    label_1 = 0
    label_2 = 0

    # 每20条生成一次标签
    if i >= SEQ_LEN and (i - SEQ_LEN) % STRIDE == 0:
        label_0 = random.randint(0, 1)
        label_1 = random.randint(0, 1)
        label_2 = random.randint(0, 1)

    rows.append({
        "time_hhmmss": hhmmss,
        "light_value": light_value,
        "label_0（垃圾）": label_0,
        "label_1（普通）": label_1,
        "label_2（稀有）": label_2,
    })

if os.path.exists(CSV_PATH):
    print(f"检测到已有文件 {CSV_PATH}，将覆盖写入。")

fieldnames = [
    "time_hhmmss",
    "light_value",
    "label_0（垃圾）",
    "label_1（普通）",
    "label_2（稀有）",
]

with open(
    CSV_PATH,
    "w",
    newline="",
    encoding="utf-8-sig"
) as f:
    writer = csv.DictWriter(f, fieldnames=fieldnames)
    writer.writeheader()
    writer.writerows(rows)

# 第21、41、61……981条是标签，共49个
label_count = (TOTAL_ROWS - SEQ_LEN) // STRIDE + 1

print(f"已生成 {len(rows)} 条数据 -> {CSV_PATH}")
print(f"前 {SEQ_LEN} 条标签已补0")
print(f"可生成 {label_count} 个完整训练样本")