import re
import csv
import sys
import os

# Usage:
#   python parse_result.py input.txt [output.csv]
# If output.csv is not provided, it defaults to input basename + ".csv".
if len(sys.argv) < 2:
    print(f"Usage: {sys.argv[0]} INPUT_TXT [OUTPUT_CSV]")
    sys.exit(1)

input_txt = sys.argv[1]
if len(sys.argv) >= 3:
    output_csv = sys.argv[2]
else:
    output_csv = os.path.splitext(input_txt)[0] + ".csv"

kernel_header = None
rows = []

with open(input_txt, "r", encoding="utf-8") as f:
    lines = f.readlines()

i = 0
while i < len(lines):
    line = lines[i].strip()

    # 匹配：K + 数字 + 空格 + Result
    if re.match(r"K\d+\s+Result", line):
        # 解析 kernel 名
        kernel_name = line.split()[0]  # K1, K2, ...

        # 表头（只取一次）
        if kernel_header is None:
            header_fields = [x for x in line.split(",") if x]
            header_fields[0] = "Kernel"
            kernel_header = header_fields

        # 下一行必须是 Value 行
        if i + 1 < len(lines):
            value_line = lines[i + 1].strip()
            if value_line.startswith("Value"):
                values = [x for x in value_line.split(",") if x]
                values[0] = kernel_name
                for index in range(len(values)):
                    values[index] = values[index].strip()
                    if index != 0:  # 非 Kernel 列尝试转换为浮点数
                        try:
                            values[index] = float(values[index])
                        except ValueError:
                            pass
                rows.append(values)
                i += 1  # 跳过 Value 行

    i += 1

# 写 CSV
with open(output_csv, "w", newline="", encoding="utf-8") as f:
    writer = csv.writer(f)
    if kernel_header:
        writer.writerow(kernel_header)
    writer.writerows(rows)

print(f"Parsed {len(rows)} records into {output_csv}")
