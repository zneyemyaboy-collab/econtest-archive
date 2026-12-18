from __future__ import annotations

from pathlib import Path

from PIL import Image, ImageDraw, ImageFont


OUTPUT = Path(r"C:\Users\liaoliusheng\Desktop\2026年电赛A题\tmp\docx_tools\program_flowchart.png")
FONT_REGULAR = Path(r"C:\Windows\Fonts\msyh.ttc")
FONT_BOLD = Path(r"C:\Windows\Fonts\msyhbd.ttc")


def font(size: int, bold: bool = False) -> ImageFont.FreeTypeFont:
    return ImageFont.truetype(str(FONT_BOLD if bold else FONT_REGULAR), size)


def centered_text(
    draw: ImageDraw.ImageDraw,
    box: tuple[int, int, int, int],
    text: str,
    text_font: ImageFont.FreeTypeFont,
    fill: str = "#111111",
    spacing: int = 8,
) -> None:
    left, top, right, bottom = box
    bounds = draw.multiline_textbbox((0, 0), text, font=text_font, spacing=spacing, align="center")
    width = bounds[2] - bounds[0]
    height = bounds[3] - bounds[1]
    draw.multiline_text(
        ((left + right - width) / 2, (top + bottom - height) / 2),
        text,
        font=text_font,
        fill=fill,
        spacing=spacing,
        align="center",
    )


def rounded_box(
    draw: ImageDraw.ImageDraw,
    box: tuple[int, int, int, int],
    text: str,
    *,
    fill: str = "#F5F7FA",
    outline: str = "#252525",
    radius: int = 22,
    width: int = 4,
    bold: bool = False,
    size: int = 34,
) -> None:
    draw.rounded_rectangle(box, radius=radius, fill=fill, outline=outline, width=width)
    centered_text(draw, box, text, font(size, bold))


def diamond(
    draw: ImageDraw.ImageDraw,
    center: tuple[int, int],
    half_width: int,
    half_height: int,
    text: str,
) -> None:
    cx, cy = center
    points = [(cx, cy - half_height), (cx + half_width, cy), (cx, cy + half_height), (cx - half_width, cy)]
    draw.polygon(points, fill="#FFF8E7", outline="#252525")
    draw.line(points + [points[0]], fill="#252525", width=4, joint="curve")
    centered_text(draw, (cx - half_width + 25, cy - half_height + 25, cx + half_width - 25, cy + half_height - 25), text, font(31, True))


def arrow(
    draw: ImageDraw.ImageDraw,
    start: tuple[int, int],
    end: tuple[int, int],
    *,
    width: int = 5,
    head: int = 16,
) -> None:
    draw.line([start, end], fill="#303030", width=width)
    x1, y1 = start
    x2, y2 = end
    if abs(x2 - x1) >= abs(y2 - y1):
        sign = 1 if x2 > x1 else -1
        points = [(x2, y2), (x2 - sign * head, y2 - head // 2), (x2 - sign * head, y2 + head // 2)]
    else:
        sign = 1 if y2 > y1 else -1
        points = [(x2, y2), (x2 - head // 2, y2 - sign * head), (x2 + head // 2, y2 - sign * head)]
    draw.polygon(points, fill="#303030")


def main() -> None:
    canvas = Image.new("RGB", (1600, 1300), "white")
    draw = ImageDraw.Draw(canvas)

    rounded_box(draw, (45, 35, 285, 130), "上电 / 复位", fill="#DCE6F1", bold=True, size=35)
    arrow(draw, (285, 82), (340, 82))
    rounded_box(
        draw,
        (340, 25, 930, 140),
        "外设初始化：170 MHz时钟、GPIO、HRTIM\nADC-DMA、LCD、按键与显示",
        fill="#EEF3F8",
        size=29,
    )
    arrow(draw, (930, 82), (985, 82))
    rounded_box(
        draw,
        (985, 25, 1555, 140),
        "ADC零偏校准；初始化SOGI-PLL、母线PI\n整流QPR与三相逆变控制器",
        fill="#EEF3F8",
        size=29,
    )

    draw.rounded_rectangle((40, 205, 740, 1260), radius=26, outline="#6B7280", width=4)
    draw.rounded_rectangle((860, 205, 1560, 1260), radius=26, outline="#6B7280", width=4)
    draw.rectangle((40, 205, 740, 275), fill="#DCE6F1", outline="#6B7280", width=4)
    draw.rectangle((860, 205, 1560, 275), fill="#DCE6F1", outline="#6B7280", width=4)
    centered_text(draw, (40, 205, 740, 275), "主循环（非实时任务）", font(34, True))
    centered_text(draw, (860, 205, 1560, 275), "20 kHz同步控制中断", font(34, True))

    draw.line([(1270, 140), (1270, 175), (800, 175), (800, 240)], fill="#303030", width=5)
    arrow(draw, (800, 240), (390, 310))
    arrow(draw, (800, 240), (1210, 310))

    rounded_box(draw, (105, 310, 675, 440), "VREFINT慢速更新\nADC4/ADC5实际VDDA", size=31)
    arrow(draw, (390, 440), (390, 495))
    rounded_box(draw, (105, 495, 675, 625), "按键扫描、菜单显示\n工作模式与目标值管理", size=31)
    arrow(draw, (390, 625), (390, 680))
    rounded_box(draw, (105, 680, 675, 810), "ADC帧活性看门狗\n故障状态显示与人工复位", size=31)
    draw.line([(390, 810), (390, 865), (75, 865), (75, 375), (105, 375)], fill="#303030", width=5)
    arrow(draw, (75, 375), (105, 375))

    diamond(draw, (1210, 370), 270, 90, "ADC1～ADC3\n本拍均完成？")
    draw.text((1480, 335), "否", font=font(26), fill="#222222")
    arrow(draw, (1480, 370), (1535, 370))
    draw.text((1175, 455), "是", font=font(26), fill="#222222")
    arrow(draw, (1210, 460), (1210, 505))

    rounded_box(draw, (925, 505, 1495, 625), "采样换算、RMS/功率计算\nSOGI-PLL相位跟踪", size=30)
    arrow(draw, (1210, 625), (1210, 670))
    diamond(draw, (1210, 755), 260, 85, "保护条件成立？")
    draw.text((920, 715), "是", font=font(26), fill="#222222")
    draw.text((1175, 835), "否", font=font(26), fill="#222222")
    arrow(draw, (1210, 840), (1210, 880))
    rounded_box(
        draw,
        (915, 880, 1505, 985),
        "整流：母线PI → PF电流基准\n基波及3/5/7次QPR → PFC PWM",
        fill="#EEF3F8",
        size=28,
    )
    arrow(draw, (1210, 985), (1210, 1020))
    rounded_box(
        draw,
        (915, 1020, 1505, 1125),
        "逆变：30/60 Hz基准 → αβ电压QPR\nSVPWM及反馈/饱和状态检查",
        fill="#EEF3F8",
        size=28,
    )
    arrow(draw, (1210, 1125), (1210, 1160))
    rounded_box(draw, (935, 1160, 1485, 1235), "更新动态ADC触发点并返回", size=29)

    rounded_box(
        draw,
        (95, 955, 685, 1105),
        "故障处理：ODISR立即封锁\n全部HRTIM输出；锁存故障码\n并复位控制状态",
        fill="#FBE9E7",
        size=28,
    )
    draw.line([(950, 755), (800, 755), (800, 1030)], fill="#303030", width=5)
    arrow(draw, (800, 1030), (685, 1030))

    OUTPUT.parent.mkdir(parents=True, exist_ok=True)
    canvas.save(OUTPUT, "PNG", optimize=True)
    print(OUTPUT)


if __name__ == "__main__":
    main()
