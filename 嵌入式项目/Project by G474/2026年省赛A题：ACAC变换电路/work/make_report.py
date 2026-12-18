# -*- coding: utf-8 -*-
"""生成《电力电子工程实训》报告 docx（按学校模板格式）。"""
import os, sys
from docx import Document
from docx.shared import Pt, Cm, RGBColor
from docx.enum.text import WD_ALIGN_PARAGRAPH, WD_TAB_ALIGNMENT, WD_TAB_LEADER, WD_LINE_SPACING
from docx.enum.table import WD_TABLE_ALIGNMENT
from docx.enum.section import WD_SECTION
from docx.oxml.ns import qn
from docx.oxml import OxmlElement

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(HERE)
SONG, HEI, TNR = "宋体", "黑体", "Times New Roman"
BODY_PT = 10.5          # 五号
H1_PT, H2_PT, H3_PT = 15, 14, 12   # 小三 / 四号 / 小四

# 目录页码（首轮占位，按 PDF 实测回填）
TOC_PAGES = {
    "1 设计任务": "3",
    "2 设计思路": "4",
    "  2.1 系统总体方案与论证": "4",
    "  2.2 整流级双闭环设计与参数计算": "5",
    "  2.3 逆变级控制设计": "6",
    "  2.4 关键数字实现与保护策略": "6",
    "  2.5 电路与程序设计": "7",
    "3 结果分析": "9",
    "  3.1 测试方案与仪器": "9",
    "  3.2 整流级实测结果": "9",
    "  3.3 功率因数损失分解": "10",
    "  3.4 逆变级实测结果": "10",
    "  3.5 保护与联调测试": "10",
    "  3.6 结果分析与讨论": "11",
    "4 总结": "12",
    "参考文献": "13",
    "附录": "14",
}


def set_font(run, name=SONG, size=BODY_PT, bold=False, color=None):
    run.font.name = TNR if name == SONG else name
    run.font.size = Pt(size)
    run.bold = bold
    rpr = run._element.get_or_add_rPr()
    rf = rpr.find(qn("w:rFonts"))
    if rf is None:
        rf = OxmlElement("w:rFonts")
        rpr.append(rf)
    rf.set(qn("w:ascii"), TNR if name == SONG else name)
    rf.set(qn("w:hAnsi"), TNR if name == SONG else name)
    rf.set(qn("w:eastAsia"), name)
    if color is not None:
        run.font.color.rgb = color


def para(doc, text="", size=BODY_PT, bold=False, align=WD_ALIGN_PARAGRAPH.JUSTIFY,
         first_indent=True, space_before=0, space_after=0, line=1.5, name=SONG,
         left_indent=0, tab=None):
    p = doc.add_paragraph()
    pf = p.paragraph_format
    pf.alignment = align
    pf.space_before = Pt(space_before)
    pf.space_after = Pt(space_after)
    if line:
        pf.line_spacing = line
    if first_indent:
        pf.first_line_indent = Pt(size * 2)
    if left_indent:
        pf.left_indent = Cm(left_indent)
    if tab:
        pf.tab_stops.add_tab_stop(Cm(tab[0]), WD_TAB_ALIGNMENT.RIGHT, WD_TAB_LEADER.DOTS)
    if text:
        set_font(p.add_run(text), name, size, bold)
    return p


def h1(doc, text, page_break=True):
    p = doc.add_paragraph()
    pf = p.paragraph_format
    pf.alignment = WD_ALIGN_PARAGRAPH.LEFT
    pf.space_before = Pt(6)
    pf.space_after = Pt(12)
    pf.line_spacing = 1.5
    if page_break:
        pf.page_break_before = True
    pf.keep_with_next = True
    set_font(p.add_run(text), SONG, H1_PT, True)
    return p


def h2(doc, text):
    p = doc.add_paragraph()
    pf = p.paragraph_format
    pf.space_before = Pt(10)
    pf.space_after = Pt(6)
    pf.line_spacing = 1.5
    pf.keep_with_next = True
    set_font(p.add_run(text), SONG, H2_PT, True)
    return p


def h3(doc, text):
    p = doc.add_paragraph()
    pf = p.paragraph_format
    pf.space_before = Pt(6)
    pf.space_after = Pt(3)
    pf.line_spacing = 1.5
    pf.keep_with_next = True
    set_font(p.add_run(text), SONG, H3_PT, True)
    return p


def caption(doc, text, keep_next=False):
    p = doc.add_paragraph()
    pf = p.paragraph_format
    pf.alignment = WD_ALIGN_PARAGRAPH.CENTER
    pf.space_before = Pt(3)
    pf.space_after = Pt(9)
    pf.line_spacing = 1.0
    pf.keep_with_next = keep_next
    set_font(p.add_run(text), SONG, BODY_PT, False)
    return p


def figure(doc, path, width_cm, cap):
    p = doc.add_paragraph()
    p.paragraph_format.alignment = WD_ALIGN_PARAGRAPH.CENTER
    p.paragraph_format.space_before = Pt(9)
    p.paragraph_format.space_after = Pt(3)
    p.paragraph_format.line_spacing = 1.0
    p.add_run().add_picture(path, width=Cm(width_cm))
    caption(doc, cap)


def _cell_text(cell, text, bold=False, size=BODY_PT):
    cell.text = ""
    p = cell.paragraphs[0]
    p.paragraph_format.alignment = WD_ALIGN_PARAGRAPH.CENTER
    p.paragraph_format.space_before = Pt(1)
    p.paragraph_format.space_after = Pt(1)
    p.paragraph_format.line_spacing = 1.0
    p.paragraph_format.first_line_indent = Pt(0)
    set_font(p.add_run(text), SONG, size, bold)


def table(doc, cap, header, rows, widths, size=BODY_PT):
    caption(doc, cap, keep_next=True)
    t = doc.add_table(rows=1, cols=len(header))
    t.style = "Table Grid"
    t.alignment = WD_TABLE_ALIGNMENT.CENTER
    t.autofit = False
    for i, h in enumerate(header):
        _cell_text(t.rows[0].cells[i], h, bold=True, size=size)
    for r in rows:
        cells = t.add_row().cells
        for i, v in enumerate(r):
            _cell_text(cells[i], v, size=size)
    for row in t.rows:
        trpr = row._tr.get_or_add_trPr()
        cant = OxmlElement("w:cantSplit")
        trpr.append(cant)
        for i, w in enumerate(widths):
            row.cells[i].width = Cm(w)
    for i, w in enumerate(widths):
        for row in t.rows:
            row.cells[i].width = Cm(w)
    # 整表不跨页：除末行外的所有段落都与下一段同页
    for row in t.rows[:-1]:
        for cell in row.cells:
            for p in cell.paragraphs:
                p.paragraph_format.keep_with_next = True
    doc.add_paragraph().paragraph_format.space_after = Pt(0)
    return t


def field(paragraph, instr):
    fld = OxmlElement("w:fldSimple")
    fld.set(qn("w:instr"), instr)
    r = OxmlElement("w:r")
    t = OxmlElement("w:t")
    t.text = "1"
    r.append(t)
    fld.append(r)
    paragraph._p.append(fld)


def build():
    doc = Document()
    sec = doc.sections[0]
    sec.page_width, sec.page_height = Cm(21), Cm(29.7)
    sec.top_margin = Cm(2.54)
    sec.bottom_margin = Cm(2.54)
    sec.left_margin = Cm(3.0)
    sec.right_margin = Cm(2.5)
    sec.header_distance = Cm(1.5)
    sec.footer_distance = Cm(1.6)
    sec.different_first_page_header_footer = True

    st = doc.styles["Normal"]
    st.font.name = TNR
    st.font.size = Pt(BODY_PT)
    st.element.rPr.rFonts.set(qn("w:eastAsia"), SONG)

    # 页眉
    hp = sec.header.paragraphs[0]
    hp.paragraph_format.alignment = WD_ALIGN_PARAGRAPH.CENTER
    hp.paragraph_format.space_after = Pt(0)
    set_font(hp.add_run("能源与电气工程学院   电力电子工程实训报告"), SONG, 9)
    pbdr = OxmlElement("w:pBdr")
    bottom = OxmlElement("w:bottom")
    bottom.set(qn("w:val"), "single")
    bottom.set(qn("w:sz"), "6")
    bottom.set(qn("w:space"), "1")
    bottom.set(qn("w:color"), "000000")
    pbdr.append(bottom)
    hp._p.get_or_add_pPr().append(pbdr)

    # 页脚页码
    fp = sec.footer.paragraphs[0]
    fp.paragraph_format.alignment = WD_ALIGN_PARAGRAPH.CENTER
    set_font(fp.add_run("— "), SONG, 9)
    field(fp, "PAGE")
    set_font(fp.add_run(" —"), SONG, 9)

    # ---------------- 封面
    for _ in range(3):
        para(doc, "", first_indent=False, line=1.5)
    p = doc.add_paragraph()
    p.paragraph_format.alignment = WD_ALIGN_PARAGRAPH.CENTER
    p.paragraph_format.space_after = Pt(6)
    set_font(p.add_run("《电力电子工程实训》报告"), SONG, 24, True)
    for _ in range(4):
        para(doc, "", first_indent=False, line=1.5)

    fields = [
        ("项目名称", "单相 PWM 整流与三相逆变电源系统"),
        ("专　　业", "电气工程及其自动化"),
        ("班　　级", "＿＿＿＿＿＿＿＿＿＿"),
        ("学　　号", "＿＿＿＿＿＿＿＿＿＿"),
        ("学生姓名", "＿＿＿＿＿＿＿＿＿＿"),
        ("指导教师", "＿＿＿＿＿＿＿＿＿＿"),
    ]
    for k, v in fields:
        p = doc.add_paragraph()
        pf = p.paragraph_format
        pf.alignment = WD_ALIGN_PARAGRAPH.LEFT
        pf.left_indent = Cm(3.2)
        pf.space_before = Pt(6)
        pf.space_after = Pt(6)
        pf.line_spacing = 1.5
        set_font(p.add_run(k + "："), SONG, 14, False)
        set_font(p.add_run(v), SONG, 14, False)
        if v.startswith("＿"):
            p.add_run().font.underline = True

    for _ in range(5):
        para(doc, "", first_indent=False, line=1.5)
    p = doc.add_paragraph()
    p.paragraph_format.alignment = WD_ALIGN_PARAGRAPH.CENTER
    p.paragraph_format.space_after = Pt(10)
    set_font(p.add_run("能源与电气工程学院"), SONG, 16, True)
    p = doc.add_paragraph()
    p.paragraph_format.alignment = WD_ALIGN_PARAGRAPH.CENTER
    set_font(p.add_run("2026 年 ＿＿ 月 ＿＿ 日"), SONG, 14, False)

    # ---------------- 目录
    h1(doc, "目　　录", page_break=True)
    for k, v in TOC_PAGES.items():
        p = doc.add_paragraph()
        pf = p.paragraph_format
        pf.space_before = Pt(0)
        pf.space_after = Pt(0)
        pf.line_spacing = 1.5
        pf.first_line_indent = Pt(0)
        pf.tab_stops.add_tab_stop(Cm(15.5), WD_TAB_ALIGNMENT.RIGHT, WD_TAB_LEADER.DOTS)
        lead = not k.startswith("  ")
        if not lead:
            pf.left_indent = Cm(0.6)
        set_font(p.add_run(k.strip()), SONG, 12, lead)
        set_font(p.add_run("\t" + v), SONG, 12, False)

    # ---------------- 1 设计任务
    h1(doc, "1 设计任务")
    para(doc, "本设计以“ACAC 变换电路”为题，构建由单相 PWM 整流（AC—DC）与三相两电平逆变"
              "（DC—AC）组成的两级式电能变换装置。前级将 24 V/50 Hz 工频交流经隔离调压后整流为"
              "可控直流母线，并实现网侧单位功率因数运行与功率因数连续可调；后级将直流母线逆变为"
              "三相三线交流，为星形负载供电。两级变换共用一片 STM32G474VETx 控制器与单一 20 kHz "
              "控制中断链，构成完整的“交流—直流—交流”变换通路。")
    para(doc, "设计任务可分解为五个部分：①主电路设计与器件选型；②五路模拟量的采样与调理电路；"
              "③整流级、逆变级的控制算法设计与参数整定；④以 20 kHz 单中断链为核心的数字实现与"
              "保护策略；⑤基于 5 按键与 128×160 液晶屏的人机交互。")

    h2(doc, "1.1 设计指标")
    para(doc, "根据题目要求与器件条件，确定系统的主要设计指标见表 1-1，表中同时给出最终实测结果，"
              "详细测试数据见第 3 章。")
    table(doc, "表 1-1  系统主要设计指标与实测结果",
          ["项目", "设计指标", "实测结果"],
          [["输入电源", "24 V / 50 Hz（隔离调压）", "24.42 V / 49.5 Hz"],
           ["整流级母线电压", "36～55 V 可调，额定 50 V", "50.0 V，空载/带载均稳定"],
           ["整流级功率因数", "0.20～1.00 连续可调", "0.9980（PF=1.00 指令）"],
           ["网侧电流 THD", "≤ 5%", "0.24%"],
           ["额定输出功率", "约 95 W", "95.1 W（24.42 V / 3.90 A）"],
           ["逆变输出线电压", "三相 24 V", "23.4 / 24.0 / 24.1 V"],
           ["逆变输出功率因数", "≥ 0.99", "0.9993"],
           ["保护功能", "过流、过压、采样异常", "四层保护均在实测中正确动作"]],
          [3.4, 5.6, 6.4])

    # ---------------- 2 设计思路
    h1(doc, "2 设计思路")
    h2(doc, "2.1 系统总体方案与论证")
    para(doc, "系统的总体结构如图 2-1 所示。功率通路为：电网 24 V/50 Hz（经隔离调压）→ 升压电感"
              "（2×1 mH 分置于上下线，环路共 2 mH）→ 单相全桥 PWM 整流 → 直流母线（3080 μF）→ "
              "三相两电平逆变桥 → 每相 1 mH/220 μF 的 LC 滤波 → 18 Ω 星形负载。控制核心为 "
              "STM32G474VETx（170 MHz，HRTIM），六个 HRTIM 定时器单元共用 20 kHz 载波：E/A 单元"
              "驱动整流全桥，F/D/C 单元驱动逆变三相。全系统的采样、保护、锁相、两级控制与 PWM "
              "更新均由单一 20 kHz 控制中断链按固定顺序完成，避免了多时基异步带来的相位误差。")
    figure(doc, os.path.join(HERE, "fig2_1.png"), 14.6, "图 2-1  系统总体结构框图")
    para(doc, "两级变换的方案论证如下。")
    para(doc, "（1）整流级。方案一为二极管整流桥加 Boost PFC 电路，结构简单、成本低，但功率因数"
              "只能校正到接近 1，无法实现超前与滞后方向的连续调节，且能量单向流动；方案二为单相"
              "全桥 PWM 整流，四只全控开关配合升压电感，能量可双向流动，电流相位可任意控制，"
              "功率因数能在容性与感性区间连续调节，谐波特性也好。本设计对“功率因数可调”有明确"
              "要求，故选用方案二。")
    para(doc, "（2）逆变级。方案一为三相桥加 SPWM 开环调制，实现简单，但母线利用率低（相电压"
              "幅值上限为 Udc/2），输出精度完全依赖母线稳定度；方案二为三相桥加 SVPWM（min-max "
              "零序注入）、输出 LC 滤波与 αβ 坐标系准 PR 电压闭环，母线利用率提高约 15%（相电压"
              "上限为 Udc/√3），且闭环可抵抗负载与母线扰动。本设计选用方案二，并实现了开环前馈与"
              "闭环两种模式的运行时切换，便于标定与工况选择。")
    para(doc, "（3）电流内环。同步旋转坐标系 PI 控制需要构造虚拟正交分量，计算量大且动态解耦"
              "复杂；静止坐标系准 PR 控制可直接对交流量实现基波无静差跟踪，并能按次并联谐振器"
              "定点压制特征谐波。故电流内环选用准 PR 方案，谐振带宽 wc 取 10 rad/s，以兼顾电网"
              "频率漂移的鲁棒性。")
    para(doc, "（4）锁相与功率因数调节。锁相环采用二阶广义积分器（SOGI）结构，对电网谐波具有"
              "带通预滤波能力；功率因数通过有功、无功电流基准合成（iq = ip·tanφ）实现，不改变"
              "锁相环本身的工作状态，二者相互解耦。")

    h2(doc, "2.2 整流级双闭环设计与参数计算")
    para(doc, "整流级采用电压外环、电流内环的双闭环结构，控制框图如图 2-2 所示。")
    figure(doc, os.path.join(HERE, "fig2_2.png"), 14.6,
           "图 2-2  整流级双闭环控制框图")
    para(doc, "电流内环的被控对象可近似为 1/(sL)（L = 2 mH）。控制量经电网电压前馈与实测母线"
              "电压归一化后输出调制波，即 m = (Us − ui)/Udc，等效环路含 1.5 拍数字延迟（75 μs）。"
              "基波准 PR 取 Kp = 15、Kr = 1000、wc = 10 rad/s，并并联 3、5、7 次谐波谐振器"
              "（Kr = 300、wc = 10 rad/s）。频域校核结果为：穿越频率约 1.26 kHz，相位裕度 38°，"
              "增益裕度 2.5，且在 L = 2～4 mH 区间内均满足稳定性要求。各控制参数汇总见表 2-1。")
    table(doc, "表 2-1  整流级与逆变级主要控制参数",
          ["环节", "参数", "取值"],
          [["准 PR 电流内环", "Kp / Kr / wc", "15 / 1000 / 10 rad·s⁻¹"],
           ["3、5、7 次谐振", "Kr / wc", "300 / 10 rad·s⁻¹"],
           ["电压外环 PI", "kp / ki", "0.35 / 15"],
           ["外环反馈窗", "块平均长度", "10 ms（对 100 Hz 陷零）"],
           ["基准软启动", "电压斜坡", "60 V/s"],
           ["逆变准 PR", "Kp / Kr / wc", "0.03 / 6 / 5 rad·s⁻¹"],
           ["逆变软启动", "一阶惯性时间常数", "0.08 s"],
           ["开关频率", "HRTIM 载波", "20 kHz（单极性倍频）"]],
          [4.4, 4.6, 6.0])
    para(doc, "电压外环的设计需处理单相整流固有的 100 Hz 功率脉动：该脉动若经外环调制进电流基准，"
              "将在网侧电流中产生 3 次谐波。因此外环反馈采用 10 ms 定窗块平均，对 100 Hz 及其偶次"
              "分量精确陷零。外环 PI 取 kp = 0.35、ki = 15。由于后级逆变在经实测母线归一化后呈"
              "恒功率负载特性（增量电阻约 −V²/P ≈ −100 Ω），阻尼不足时会诱发数赫兹级的母线极限环，"
              "并在网侧电流中形成间谐波边带；kp = 0.35 使阻尼比达到约 0.5，经仿真验证 25 W 与 50 W "
              "恒功率负载下均稳定。启动采用 60 V/s 的电压基准斜坡：实测阶跃启动时母线峰值达 60.4 V "
              "会触发 58 V 过压保护，加入斜坡后峰值降至 51.2 V。")
    para(doc, "功率因数调节由电流基准合成完成：电压环输出有功电流峰值 ip，无功分量按 iq = ip·tanφ "
              "合成，电流基准 i* = ip·cosθ + iq·sinθ（θ 为 SOGI 锁相角），并以 √(ip² + iq²) ≤ 7 A "
              "作圆限幅。功率因数指令下限取 0.2，避免 tanφ 在接近 0.05 时数值溢出。")

    h2(doc, "2.3 逆变级控制设计")
    para(doc, "逆变级输出目标为线电压 24 V，对应相电压峰值 19.6 V。SVPWM 线性区上限为相电压峰值"
              "0.554·Udc ≈ 27.7 V（已含占空比 2%～98% 的限幅），50 V 母线下裕量充足。闭环在 αβ "
              "静止坐标系对 LC 滤波电容电压实施准 PR 控制（Kp = 0.03、Kr = 6、wc = 5 rad/s），"
              "指令由基准前馈加 PR 修正构成；反馈由两路线电压 Uab、Ubc 重构（三线制系统的零序分量"
              "既不可观测也无需控制）。")
    para(doc, "LC 滤波器的谐振频率为 339 Hz（Q ≈ 8），它构成了闭环谐振增益的上限：频域校核表明 "
              "Kr = 6 时增益裕度为 3.9，Kr = 20 时仅 1.2，Kr = 30 将在 340 Hz 附近失稳。因此不能"
              "靠提高 Kr 来压缩稳态残差，而改用逐轴幅值与正交角微调（三旋钮标定）来补偿两路采样"
              "通道的幅相失配。软启动为一阶惯性环节 1/(0.08s + 1)。闭环投入前设反馈自检：软启动"
              "到 30% 后需同时满足幅值窗口（基准的 0.5～2 倍）与两轴相关极性为正，方才允许投入，"
              "可拦截传感器断线、极性反接与假标定三类故障。")

    h2(doc, "2.4 关键数字实现与保护策略")
    para(doc, "（1）动态 ADC 采样点。五路 ADC 由 HRTIM 的单一触发点同步采样。程序每拍把触发点"
              "置于本周期全部开关沿（周期边界、整流比较值、逆变三相比较值，至多 5 个）所形成"
              "最大间隙的中点，使触发点与任一开关沿的距离恒大于 5 μs（全工况扫描最差为 8 μs），"
              "从根本上消除了调制波过零处采样撞开关沿所导致的过零畸变与 100 Hz 可闻噪声。")
    para(doc, "（2）死区补偿。死区为 400 ns/沿，全桥调制波的补偿理论满值为 2·td/Tsw = 0.016，"
              "取 75% 实施，并以电流基准的符号定向、设置 ±0.3 A 的线性过渡带防止抖动。逆变侧按"
              "基准电压估计电感电流的相位（iα = vα/R − ωC·vβ），对三相逐相补偿。")
    para(doc, "（3）保护体系。共设四层：①软件逐拍过流，|Is| ≥ 10 A 连续两拍即封波并锁存；"
              "②母线软件过压，阈值 58 V；③ADC/DMA 故障即时封波，并设 10 ms 时基的采样活性"
              "看门狗；④由 COMP4 比较器经 HRTIM FLT2 实现的硬件逐拍过流，响应为百纳秒级。启动"
              "路径中包含母线电压联锁与 50% 占空比预装载，防止开机瞬间的冲击。")
    para(doc, "（4）调制方式。E/A 单元采用中心对齐、两臂互补的单极性倍频调制，桥臂差模电压"
              "为 m·Udc，电感电流纹波的等效频率提高到 40 kHz，在相同电感量下纹波电流约减小一半。")

    h2(doc, "2.5 电路与程序设计")
    h3(doc, "2.5.1 主电路与采样电路")
    para(doc, "主电路与采样电路的主要参数见表 2-2。整流桥与逆变桥的开关管选用 100 V 耐压的 "
              "MOSFET，配隔离驱动；升压电感为 2×1 mH（分置上下线），母线电解电容总容量 3080 μF，"
              "逆变侧每相为 1 mH/220 μF 的 LC 滤波，负载为 18 Ω 星形。")
    para(doc, "采样部分共五路：网侧电压（比例 47.75）、网侧电流（4.98 A/V）、母线电压以及逆变的"
              "两路线电压，均以 1.65 V 为中点送入 ADC1～ADC5；五路 ADC 由 HRTIM 的 ADC 触发 1 "
              "硬件同步，DMA 循环搬运，上电时自动校准各通道的直流偏置。")
    table(doc, "表 2-2  主电路与采样电路主要参数",
          ["项目", "参数", "说明"],
          [["升压电感", "2×1 mH", "分置上下线，环路共 2 mH"],
           ["母线电容", "3080 μF", "电解电容组"],
           ["逆变滤波器", "1 mH / 220 μF", "每相 LC，谐振 339 Hz"],
           ["负载", "18 Ω 星形", "三相三线"],
           ["网侧电压采样", "47.75 : 1", "1.65 V 中点偏置"],
           ["网侧电流采样", "4.98 A/V", "1.65 V 中点偏置"],
           ["ADC 分辨率", "12 位，3.3 V 参考", "LSB ≈ 0.806 mV"]],
          [4.2, 4.6, 6.2])

    h3(doc, "2.5.2 程序设计")
    para(doc, "软件为前后台结构。后台是单一 20 kHz 控制中断链，按时序依次完成：ADC 触发与 DMA "
              "完成→采样换算→四层保护判断→SOGI 锁相→整流双闭环→逆变控制与 SVPWM→动态采样点"
              "更新。前台主循环执行按键状态机与液晶菜单，采用 10 Hz 差分刷新引擎（逐行缓存比对，"
              "只重绘变化的行），不占用控制资源。")
    para(doc, "算法按模块化库组织，准 PR、PID、SOGI、SVPWM、数字滤波器均为独立可复用模块；"
              "全部整定参数以宏定义集中管理，并在注释中写明整定依据，便于复现与后续修改。")
    para(doc, "人机交互由 5 个独立按键（KEY1～KEY5，上拉输入、低电平有效）与 128×160 单色液晶屏"
              "组成。按键在主循环内轮询，用 20 ms 稳定判据消抖，且只在按下沿产生一次事件，因此长按"
              "不会重复触发，抖动也不会造成误动作；多键同按时按固定优先级只响应一个，避免状态冲突。")
    para(doc, "界面分为两级页面。整流页显示网侧电压与电流、母线电压、目标电压和功率因数，并在"
              "屏上给出 KEY3 启动、KEY4 停机、KEY5 全停的操作提示；逆变页显示目标线电压、三路线电压"
              "有效值、母线电压、输出频率与调试量，运行中再按一次 KEY1 即可在开环与闭环之间在线"
              "切换；按 KEY2 在两页之间翻页。")
    para(doc, "任一层保护动作后，界面自动切换到故障页并锁存动作现场的完整快照：故障名称与原因、"
              "实测值与限值、母线电压与调制比、三相线电压、判定拍数与时间戳；第 2 页进一步给出电流"
              "基准、跟踪误差、母线环输出与五路 ADC 原始码值，用于区分“采样异常”“环路饱和”与"
              "“功率级故障”三类情形。按 KEY2 翻看两页，按 KEY5 停机并清除可恢复故障；ADC/DMA 与"
              "硬件过流类故障必须复位单片机才能恢复，以强制排查根因。")

    # ---------------- 3 结果分析
    h1(doc, "3 结果分析")
    h2(doc, "3.1 测试方案与仪器")
    para(doc, "测试所用仪器见表 3-1。测试方法为：整流级带额定负载稳态运行，功率分析仪接于网侧，"
              "记录功率因数、THD 与功率；通过按键改变功率因数指令并记录实测值；逆变级带 18 Ω "
              "星形负载，用万用表与示波器测量线电压与波形；保护功能逐项人为触发验证。")
    table(doc, "表 3-1  主要测试仪器",
          ["仪器", "型号", "用途"],
          [["功率分析仪", "——", "功率因数、THD、谐波与功率测量"],
           ["数字示波器", "RIGOL DS2302A（300 MHz）", "电压、电流波形观测"],
           ["真有效值万用表", "——", "电压标定与三相平衡度测量"],
           ["隔离调压电源", "——", "24 V 工频电源"]],
          [4.2, 5.4, 5.4])

    h2(doc, "3.2 整流级实测结果")
    para(doc, "整流级在额定工况下的实测数据见表 3-2。功率因数指令为 1.00 时，实测功率因数为 "
              "0.9980，网侧电流 THD 为 0.24%，基波位移角为 −0.81°；母线电压在 36～55 V 范围内"
              "空载与带载均保持稳定；功率因数在 0.20～1.00 范围内连续可调，步进 0.01。")
    table(doc, "表 3-2  整流级额定工况实测数据",
          ["项目", "指令/条件", "实测值", "说明"],
          [["母线电压", "50 V", "50.0 V", "36～55 V 可调，空载/带载均稳定"],
           ["功率因数", "PF = 1.00", "0.9980", "24.42 V/3.90 A/95.1 W"],
           ["网侧电流 THD", "—", "0.24%", "同工况"],
           ["基波位移角", "—", "−0.81°", "功率分析仪谐波页"],
           ["电压 THD（电源侧）", "—", "1.76%", "决定 PF 上限的外部因素"],
           ["PF 调节范围", "0.20～1.00", "连续可调", "步进 0.01，超前方向"]],
          [3.8, 3.4, 3.2, 4.6])

    h2(doc, "3.3 功率因数损失分解")
    para(doc, "为定位功率因数剩余的 0.2% 损失，按 PF = cosφ₁·(I₁/Irms)·(V₁/Vrms) 对额定工况"
              "作量化分解，结果见表 3-3。可以看出，位移角贡献仅 0.0001，控制环节已接近理想；"
              "剩余损失主要来自电源电压自身的畸变（外部因素）与 20 kHz 开关纹波。")
    table(doc, "表 3-3  额定工况（24.4 V / 3.9 A / 95 W）功率因数损失分解",
          ["分量", "实测值", "对 PF 的贡献"],
          [["基波位移角 φ₁", "−0.81°", "×0.9999"],
           ["电压 THD", "1.76%", "×0.99985"],
           ["电流带内 THD", "0.24%", "≈×1.0000"],
           ["20 kHz 开关纹波电流", "约 0.15 A（rms）", "×0.9993"],
           ["仪器精度（功率通道 0.1% 级）", "—", "约 ±0.001"]],
          [5.2, 5.0, 4.8])

    h2(doc, "3.4 逆变级实测结果")
    para(doc, "逆变级在 18 Ω 星形负载下的实测数据见表 3-4。开环模式下三相线电压分别为 23.4 V、"
              "24.0 V、24.1 V（经 Vll_tag 微调居中），单相输出功率因数 0.9993，输出电流 THD "
              "0.88%，软启动时间约 0.2 s 且无过冲；开环与闭环可在运行中切换，切换过程无明显扰动。")
    table(doc, "表 3-4  逆变级实测数据",
          ["项目", "条件", "实测值", "说明"],
          [["输出线电压", "目标 24 V，开环", "23.4 / 24.0 / 24.1 V", "三相，微调居中后"],
           ["单相输出功率因数", "18 Ω 星形负载", "0.9993", "23.8 V / 0.83 A / 19.9 W"],
           ["输出电流 THD", "同上", "0.88%", "—"],
           ["软启动时间", "—", "约 0.2 s", "一阶惯性，无过冲"],
           ["开环/闭环切换", "运行中", "正常，无扰动切换", "按键在线切换"]],
          [3.8, 3.6, 4.2, 3.4])

    h2(doc, "3.5 保护与联调测试")
    para(doc, "保护功能的验证结果见表 3-5。软件过流保护经多次人为触发均正确封波并锁存；"
              "母线过压保护在空载启动过冲事件中实际拦截；采样看门狗在模拟 ADC/DMA 异常时正常"
              "封波。两级联调（整流 50 V + 逆变 24 V 满载）在完成恒功率负载阻尼整定后，母线不再"
              "出现低频振荡。")
    table(doc, "表 3-5  联调与保护功能验证",
          ["项目", "条件", "结果", "说明"],
          [["软件过流保护", "阈值 10 A", "正常封波锁存", "多次实测触发均正确动作"],
           ["母线过压保护", "阈值 58 V", "正常封波", "空载启动过冲事件中实际拦截"],
           ["采样看门狗", "模拟 ADC/DMA 异常", "正常封波", "10 ms 时基"],
           ["两级联调", "整流 50 V + 逆变 24 V", "母线无低频振荡", "阻尼整定后"]],
          [3.8, 4.4, 3.6, 3.2])

    h2(doc, "3.6 结果分析与讨论")
    para(doc, "（1）整流级的功率因数与电流 THD 已逼近测量体系的极限。按表 3-3 的分解，位移角"
              "贡献仅 0.0001，剩余损失由电源电压自身畸变、20 kHz 开关纹波与仪器精度三部分构成："
              "电源电压 THD 1.76% 决定了功率因数的理论上限；开关纹波项在换用 2×2 mH 电感后"
              "可再减小一半。")
    para(doc, "（2）逆变级开环三相电压的不平衡度约 1.6%，主要源于功率器件与滤波元件的一致性；"
              "闭环模式的输出精度则取决于两路电压采样通道的一致性，在完成采样通道的同规格化改造"
              "与三旋钮标定后还可进一步收敛。")
    para(doc, "（3）启动过程是系统最脆弱的环节。实测表明，电压基准阶跃会使母线峰值冲到 60.4 V "
              "并触发过压保护，加入 60 V/s 的斜坡后峰值降至 51.2 V；若启动瞬间调制比未与实测母线"
              "匹配，还会在电感上产生远超额定值的冲击电流。因此软启动、母线联锁与饱和限幅"
              "三者在工程上缺一不可。")
    para(doc, "（4）现有方案的不足：升压电感在大电流下饱和（L 降至 1 mH 以下），限制了低功率"
              "因数工况的 THD 表现，已选定 2×2 mH 铁硅铝电感（L(7A) ≥ 1.5 mH）待更换；整机"
              "效率尚未测量，测量时需断开母线泄放电阻；母线电容的耐压余量与目标电压的匹配关系"
              "也需在后续实验中复核。")

    # ---------------- 4 总结
    h1(doc, "4 总结")
    h2(doc, "4.1 完成情况")
    para(doc, "本设计完成了功率因数 0.20～1.00 连续可调的单相 PWM 整流与三相三线逆变的两级"
              "变换。额定工况实测功率因数 0.9980、网侧电流 THD 0.24%、母线电压稳定于 50 V；"
              "逆变输出三相线电压 24 V、输出功率因数 0.9993、电流 THD 0.88%；四层保护与反馈"
              "自检机制均通过实测验证。")
    h2(doc, "4.2 设计体会")
    para(doc, "（1）数字控制中“什么时候采样”与“采样什么”同样重要。把 ADC 触发点动态地放在"
              "开关沿最大间隙的中点，比单纯提高采样率更有效地消除过零畸变与低频噪声，这一改动"
              "对 THD 的改善在实验中非常直观。")
    para(doc, "（2）静止坐标系准 PR 控制在小功率、单相/三相三线的场合具有明显优势：无需坐标"
              "变换与解耦，按次并联谐振即可定点压制特征谐波，参数整定的物理意义清晰。但谐振"
              "增益不能无限提高——LC 谐振点附近的增益裕度是硬约束，稳态残差应通过采样通道的"
              "标定而非环路增益来解决。")
    para(doc, "（3）保护的设计必须“可达”。保护阈值若高于测量通道的量程上限，软件判据就永远"
              "不会成立，保护形同虚设；同理，硬件保护（FLT2）与软件使能开关若不保持一致的"
              "状态，也会在调试中造成误导。调试后期的多次故障排查表明，先把“测量—判定—执行”"
              "整条链路逐段验证清楚，比反复调整环路参数有效得多。")
    para(doc, "（4）单相整流的 100 Hz 脉动与后级恒功率负载的负阻抗特性会共同作用，诱发母线"
              "低频振荡。用块平均把脉动从外环反馈中剔除、用外环比例增益提供阻尼、再用间谐波"
              "边带定位问题，是解决这类问题的有效路径。")
    h2(doc, "4.3 改进意见")
    para(doc, "①更换 2×2 mH 铁硅铝升压电感，改善大电流下的饱和与低功率因数工况的 THD；"
              "②对五路采样通道做同规格化改造并完成三旋钮标定，提高逆变闭环精度；③补充 N 线"
              "电流与源电流采样，为四线制与不平衡负载工况扩展功能；④完成整机效率、温升与长期"
              "稳定性测试；⑤把硬件过流保护（COMP4→FLT2）与软件使能开关的状态一致化，并纳入"
              "上电自检。")

    # ---------------- 参考文献
    h1(doc, "参考文献")
    refs = [
        "[1] 康华光, 陈大钦. 电子技术基础——模拟部分(第五版)[M]. 北京: 高等教育出版社, 2005.",
        "[2] 陈坚. 电力电子学——电力电子变换和控制技术(第三版)[M]. 北京: 高等教育出版社, 2011.",
        "[3] 徐德鸿. 电力电子系统建模及控制[M]. 北京: 机械工业出版社, 2006.",
        "[4] Zmood D N, Holmes D G. Stationary frame current regulation of PWM inverters with "
        "zero steady-state error[J]. IEEE Transactions on Power Electronics, 2003, 18(3): 814-822.",
        "[5] Teodorescu R, Blaabjerg F, Liserre M, et al. Proportional-resonant controllers and "
        "filters for grid-connected voltage-source converters[J]. IEE Proceedings - Electric Power "
        "Applications, 2006, 153(5): 750-762.",
        "[6] STMicroelectronics. RM0440 Reference manual: STM32G4 Series advanced Arm-based 32-bit "
        "MCUs[EB/OL]. https://www.st.com, 2020.",
        "[7] 张卫平. 开关变换器的建模与控制[M]. 北京: 中国电力出版社, 2006.",
    ]
    for r in refs:
        p = doc.add_paragraph()
        pf = p.paragraph_format
        pf.alignment = WD_ALIGN_PARAGRAPH.JUSTIFY
        pf.space_before = Pt(0)
        pf.space_after = Pt(6)
        pf.line_spacing = 1.5
        pf.left_indent = Cm(0.85)
        pf.first_line_indent = Cm(-0.85)
        set_font(p.add_run(r), SONG, BODY_PT)

    # ---------------- 附录
    h1(doc, "附录")
    h3(doc, "附录 A  核心程序片段")
    para(doc, "（1）准 PR 谐振器内核（转置直接 II 型，Tustin 离散化）")
    code = [
        "/* 初始化：b0 = 2*Kr*wc*a/a0，fb1 = -a1/a0，fb2 = -a2/a0，a = 2/Ts */",
        "void QPR_Init(QPR_CTRL *c, float Kp, float Kr, float w0, float wc, float Ts)",
        "{",
        "    float a = 2.0f / Ts;",
        "    float a0 = a*a + 2.0f*wc*a + w0*w0;",
        "    float a1 = -2.0f*a*a + 2.0f*w0*w0;",
        "    float a2 = a*a - 2.0f*wc*a + w0*w0;",
        "    c->Kp = Kp;  c->b0 = 2.0f*Kr*wc*a/a0;",
        "    c->fb1 = -a1/a0;  c->fb2 = -a2/a0;  c->z1 = c->z2 = 0.0f;",
        "}",
        "",
        "/* 单拍更新（误差 = 基准 - 反馈），谐振中心增益 = Kp + Kr */",
        "float QPR_UpdateError(QPR_CTRL *c, float e)",
        "{",
        "    float b0e = c->b0 * e;",
        "    float yr  = b0e + c->z1;",
        "    c->z1 = c->fb1 * yr + c->z2;",
        "    c->z2 = -b0e + c->fb2 * yr;",
        "    return c->Kp * e + yr;",
        "}",
    ]
    for line in code:
        p = doc.add_paragraph()
        pf = p.paragraph_format
        pf.space_before = Pt(0)
        pf.space_after = Pt(0)
        pf.line_spacing = 1.0
        pf.left_indent = Cm(0.6)
        set_font(p.add_run(line), "Consolas", 9)

    para(doc, "（2）20 kHz 控制中断链骨架（节选）", first_indent=True)
    code2 = [
        "void HAL_ADC_ConvCpltCallback(ADC_HandleTypeDef *hadc)",
        "{",
        "    /* ADC1/2/3 全部完成后进入控制链 */",
        "    if (ADC_Frame_Complete()) { Control_UpdateISR(); }",
        "}",
        "",
        "static void Control_UpdateISR(void)",
        "{",
        "    ADC_MissionUpdate();                 /* 五路采样换算        */",
        "    if (g_control_ready == 0U) return;",
        "    if (g_power_fault != 0U) { PowerStage_DisableAll(); return; }",
        "    /* ① 软件逐拍过流（两拍确认） */",
        "    /* ② 母线软件过压              */",
        "    spll_sogi_func(&SOGI_US, Us);        /* SOGI 锁相          */",
        "    /* 电压外环：10 ms 块平均反馈 → PI → 有功电流峰值 ip      */",
        "    /* 电流基准：i* = ip*cos + iq*sin，圆限幅 7 A            */",
        "    /* 电流内环：准 PR（基波 + 3/5/7 次）→ m = (Us-ui)/Udc   */",
        "    ACDC_PWM_Out(Is_Ctrl);               /* 写 HRTIM 比较值    */",
        "    INV_ControlISR(&INV, udc_div, Uab_inv, Ubc_inv, DC_AC_State);",
        "    ADC_TrigPoint_Update(...);           /* 动态采样点         */",
        "}",
    ]
    for line in code2:
        p = doc.add_paragraph()
        pf = p.paragraph_format
        pf.space_before = Pt(0)
        pf.space_after = Pt(0)
        pf.line_spacing = 1.0
        pf.left_indent = Cm(0.6)
        set_font(p.add_run(line), "Consolas", 9)

    h3(doc, "附录 B  工程文件说明")
    para(doc, "主控工程为 Keil MDK（MDK-ARM/G474.uvprojx），核心源文件包括：main.c（状态机、"
              "20 kHz 中断链、保护）、inv.c（逆变控制与 SVPWM）、svpwm.c（矢量合成）、PR.c（准 PR）、"
              "pfc.c（SOGI 锁相与 RMS）、menu.c（液晶菜单）、adc.c（五路采样与偏置校准）、"
              "hrtim_spwm.c（HRTIM 配置与调制波输出）。全部整定参数集中在 main.c 的宏定义区，"
              "并附整定依据注释。")

    out = os.path.join(ROOT, "电力电子工程实训报告.docx")
    doc.save(out)
    print("saved", out)


if __name__ == "__main__":
    build()
