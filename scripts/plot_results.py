"""Regenerate the two grouped bar charts from the C++ experiment CSV."""

import csv
from pathlib import Path
from xml.sax.saxutils import escape


RESULTS = Path(__file__).resolve().parents[1] / "results"
DETECTION_RATES = (70, 85, 95)
FALSE_ALARM_RATES = (0.5, 2, 5)
FALSE_ALARM_LABELS = ("0,5%", "2%", "5%")
COLORS = ("#087C73", "#3560AF", "#9C4C17")


def label(x, y, value, *, size=16, anchor="start", weight=400):
    return (
        f'<text x="{x}" y="{y}" font-size="{size}" text-anchor="{anchor}" '
        f'font-weight="{weight}">{escape(str(value))}</text>'
    )


def chart(rows, column, title, step, filename):
    highest = max(int(row[column]) for row in rows.values())
    maximum = ((highest + step - 1) // step) * step
    bottom = 400
    plot_height = 260
    left = 96
    right = 844
    parts = [
        '<svg xmlns="http://www.w3.org/2000/svg" width="900" height="492" '
        'viewBox="0 0 900 492" role="img" aria-labelledby="title desc">',
        f'<title id="title">{escape(title)}</title>',
        '<desc id="desc">Девять настроек датчика. По три столбца '
        'для каждого значения вероятности обнаружения.</desc>',
        '<rect width="900" height="492" fill="#FFFFFF"/>',
        '<g fill="#17263C" font-family="Arial, sans-serif">',
        label(48, 48, title, size=30, weight=700),
        label(48, 77, "Количество за 100 000 часов на настройку", size=17),
    ]

    for index, (name, color) in enumerate(zip(FALSE_ALARM_LABELS, COLORS)):
        x = 294 + index * 136
        parts.append(f'<rect x="{x}" y="100" width="16" height="16" rx="3" fill="{color}"/>')
        parts.append(label(x + 22, 114, name))

    parts.append(label(48, 114, "Вероятность ложной тревоги", weight=700))
    for tick in range(0, maximum + 1, step):
        y = bottom - plot_height * tick / maximum
        parts.append(f'<path d="M {left} {y} H {right}" stroke="#D9E0EA"/>')
        parts.append(label(left - 10, y + 5, f"{tick:,}".replace(",", " "), anchor="end"))

    for group, detection in enumerate(DETECTION_RATES):
        center = 222 + group * 247
        for index, (rate, color) in enumerate(zip(FALSE_ALARM_RATES, COLORS)):
            count = int(rows[detection, rate][column])
            bar_height = plot_height * count / maximum
            x = center + (index - 1) * 61
            y = bottom - bar_height
            parts.append(f'<rect x="{x - 23}" y="{y:.2f}" width="46" '
                         f'height="{bar_height:.2f}" fill="{color}"/>')
            parts.append(label(x, y - 6, f"{count:,}".replace(",", " "),
                               size=14, anchor="middle", weight=700))
        parts.append(label(center, 430, f"{detection}%", anchor="middle", weight=700))

    parts.append(label(470, 464, "Вероятность обнаружения при проникновении", anchor="middle"))
    parts.append("</g></svg>")
    (RESULTS / filename).write_text("\n".join(parts) + "\n", encoding="utf-8")


def main():
    with (RESULTS / "experiment.csv").open(newline="", encoding="utf-8") as source:
        rows = {
            (float(row["detection_pct"]), float(row["false_alarm_pct"])): row
            for row in csv.DictReader(source)
        }
    chart(rows, "missed", "Пропущенные проникновения", 100, "misses.svg")
    chart(rows, "false_alarms", "Ложные тревоги", 1000, "false-alarms.svg")


if __name__ == "__main__":
    main()
