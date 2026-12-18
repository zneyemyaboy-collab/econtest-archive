# -*- coding: utf-8 -*-
"""生成实训报告用的结构框图（PNG）。字号按 14 cm 版面宽度取 34/32 px，打印约 8~9 pt。"""
import math, os
from PIL import Image, ImageDraw, ImageFont

FD = r"C:\Windows\Fonts\simhei.ttf"
OUT = os.path.dirname(os.path.abspath(__file__))
INK = (25, 25, 25)


def F(sz):
    return ImageFont.truetype(FD, sz)


def ctext(d, cx, cy, s, f, fill=INK):
    b = d.textbbox((0, 0), s, font=f)
    d.text((cx - (b[2] - b[0]) / 2 - b[0], cy - (b[3] - b[1]) / 2 - b[1]), s, font=f, fill=fill)


def box(d, x, y, w, h, lines, f, fill=(255, 255, 255), outline=INK, r=10, lw=4, lh=1.55, tcolor=INK):
    d.rounded_rectangle([x, y, x + w, y + h], radius=r, fill=fill, outline=outline, width=lw)
    step = f.size * lh
    y0 = y + h / 2 - (len(lines) - 1) * step / 2
    for i, s in enumerate(lines):
        if s:
            ctext(d, x + w / 2, y0 + i * step, s, f, tcolor)


def head(d, x, y, ang, color=INK, size=20):
    pts = [(x, y),
           (x - size * math.cos(ang - 0.42), y - size * math.sin(ang - 0.42)),
           (x - size * math.cos(ang + 0.42), y - size * math.sin(ang + 0.42))]
    d.polygon(pts, fill=color)


def line(d, pts, w=4, color=INK, dash=None):
    if not dash:
        d.line(pts, fill=color, width=w, joint="curve")
        return
    for i in range(len(pts) - 1):
        (x1, y1), (x2, y2) = pts[i], pts[i + 1]
        L = math.hypot(x2 - x1, y2 - y1)
        n = max(1, int(round(L / (2 * dash))))
        for k in range(n):
            t0, t1 = k * 2 * dash, min(L, k * 2 * dash + dash)
            d.line([x1 + (x2 - x1) * t0 / L, y1 + (y2 - y1) * t0 / L,
                    x1 + (x2 - x1) * t1 / L, y1 + (y2 - y1) * t1 / L], fill=color, width=w)


def arrow(d, pts, w=4, color=INK, dash=None, size=20):
    line(d, pts, w=w, color=color, dash=dash)
    (xa, ya), (xb, yb) = pts[-2], pts[-1]
    head(d, xb, yb, math.atan2(yb - ya, xb - xa), color=color, size=size)


# ------------------------------------------------------------------ 图 2-1
def fig1():
    W, H = 1760, 750
    img = Image.new("RGB", (W, H), "white")
    d = ImageDraw.Draw(img)
    fb, fc = F(34), F(33)

    bw, bh, gap, m, top = 250, 120, 40, 28, 30
    labels = [
        ["电 网", "24 V/50 Hz"],
        ["升压电感", "2×1 mH"],
        ["单相全桥", "PWM 整流"],
        ["直流母线", "3080 μF"],
        ["三相", "逆变桥"],
        ["LC 滤波", "18 Ω 负载"],
    ]
    xs = [m + i * (bw + gap) for i in range(6)]
    for i, lb in enumerate(labels):
        box(d, xs[i], top, bw, bh, lb, fb, fill=(238, 244, 252))
        if i < 5:
            arrow(d, [(xs[i] + bw + 4, top + bh / 2), (xs[i + 1] - 4, top + bh / 2)])

    cy, ch = 320, 210
    box(d, 28, cy, W - 56, ch, [
        "STM32G474VETx 控制器（170 MHz，HRTIM 六单元 20 kHz 载波）",
        "20 kHz 单一控制中断链：采样换算 → 四层保护 → SOGI 锁相",
        "→ 整流双闭环 / 逆变准 PR + SVPWM → 动态采样点更新",
    ], fc, fill=(253, 246, 234), lh=1.75)

    for i, txt in ((0, "Us、Is"), (3, "Udc"), (5, "Uab/Ubc")):
        x = xs[i] + bw / 2 + 45
        arrow(d, [(x, top + bh + 4), (x, cy - 6)], w=4, dash=16)
        ctext(d, x - 80, top + bh + 45, txt, fb)
    for i, txt in ((2, "PWM"), (4, "PWM（F/D）")):
        x = xs[i] + bw / 2 - 55
        arrow(d, [(x, cy - 6), (x, top + bh + 6)], w=4)
        ctext(d, x + 82, top + bh + 45, txt, fb)

    box(d, 28, 600, 470, 120, ["5 按键 + 128×160 LCD", "10 Hz 差分刷新"], fb, fill=(238, 250, 238))
    arrow(d, [(505, 665), (700, 536)], w=4, dash=16)
    ctext(d, 660, 620, "按键/显示", fb)
    return img


# ------------------------------------------------------------------ 图 2-2
def fig2():
    W, H = 1760, 790
    img = Image.new("RGB", (W, H), "white")
    d = ImageDraw.Draw(img)
    f = F(33)

    bw, gap = 520, 60
    xs = [30, 30 + bw + gap, 30 + 2 * (bw + gap)]
    ytop, htop = 30, 340
    box(d, xs[0], ytop, bw, htop, [
        "电压外环",
        "Udc*→(+)→PI→ip*",
        "kp=0.35，ki=15",
        "10 ms 块平均反馈",
        "100 Hz 脉动陷零",
        "60 V/s 斜坡软启动",
    ], f, fill=(238, 244, 252))
    box(d, xs[1], ytop, bw, htop, [
        "电流基准合成",
        "iq* = ip*·tanφ",
        "i* = ip*cosθ+iq*sinθ",
        "圆限幅 |i*| ≤ 7 A",
        "PF 0.20 ~ 1.00 可调",
        "θ：SOGI 锁相角",
    ], f, fill=(238, 250, 238))
    box(d, xs[2], ytop, bw, htop, [
        "电流内环（准 PR）",
        "i*→(+)→准PR→(+)",
        "→×1/Udc→全桥→L",
        "Kp=15 Kr=1000 wc=10",
        "3/5/7 次并联 Kr=300",
        "穿越 1.26 kHz，PM 38°",
    ], f, fill=(238, 244, 252))

    ym = ytop + htop + 6
    for i in range(2):
        arrow(d, [(xs[i] + bw + 4, ytop + htop / 2), (xs[i + 1] - 4, ytop + htop / 2)])

    my, mh = 470, 100
    box(d, 30, my, 470, mh, ["Udc 反馈（块平均）"], f, fill=(248, 248, 248))
    box(d, 560, my, 560, mh, ["SOGI 锁相（Us）"], f, fill=(248, 248, 248))
    box(d, 1190, my, 520, mh, ["电网电压前馈 Us"], f, fill=(248, 248, 248))
    arrow(d, [(265, my - 4), (265, ym + 4)], w=4)
    arrow(d, [(840, my - 4), (840, ym + 4)], w=4)
    arrow(d, [(1450, my - 4), (1450, ym + 4)], w=4)

    box(d, 560, 640, 1150, 110, [
        "被控对象：L = 2 mH（2×1 mH 分置上下线）",
        "等效环路含 1.5 拍数字延迟（75 μs），反馈量 Is",
    ], F(31), fill=(255, 252, 240))
    return img


if __name__ == "__main__":
    for name, fn in (("fig2_1.png", fig1), ("fig2_2.png", fig2)):
        im = fn()
        p = os.path.join(OUT, name)
        im.save(p, dpi=(300, 300))
        print("saved", p, im.size)
