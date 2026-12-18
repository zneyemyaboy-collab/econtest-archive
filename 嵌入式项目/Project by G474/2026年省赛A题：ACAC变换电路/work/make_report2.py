# -*- coding: utf-8 -*-
"""生成《电力电子工程实训》报告 docx（三线表 + Word 公式 + 论文原图）。"""
import os
from docx import Document
from docx.shared import Pt, Cm
from docx.enum.text import WD_ALIGN_PARAGRAPH, WD_TAB_ALIGNMENT, WD_TAB_LEADER
from docx.enum.table import WD_TABLE_ALIGNMENT
from docx.oxml.ns import qn, nsdecls
from docx.oxml import OxmlElement, parse_xml

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(HERE)
IMGS = os.path.join(HERE, "paper_imgs")
SONG, HEI, TNR, MATH = "宋体", "黑体", "Times New Roman", "Cambria Math"
BODY_PT = 10.5                       # 五号
H1_PT, H2_PT, H3_PT = 15, 14, 12     # 小三 / 四号 / 小四

TOC_PAGES = {
    "1 设计任务": "3",
    "2 设计思路": "4",
    "  2.1 系统总体结构": "4",
    "  2.2 方案论证": "4",
    "  2.3 整流级双闭环设计": "5",
    "  2.4 逆变级控制设计": "6",
    "  2.5 关键数字实现与保护": "7",
    "  2.6 电路与程序设计": "7",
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


# ----------------------------------------------------------------- 基础排版
def set_font(run, name=SONG, size=BODY_PT, bold=False):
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


def para(doc, text="", size=BODY_PT, bold=False, align=WD_ALIGN_PARAGRAPH.JUSTIFY,
         first_indent=True, space_before=0, space_after=0, line=1.5, name=SONG,
         left_indent=0):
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
    pf.space_before = Pt(8)
    pf.space_after = Pt(4)
    pf.line_spacing = 1.5
    pf.keep_with_next = True
    set_font(p.add_run(text), SONG, H3_PT, True)
    return p


def caption(doc, text, keep_next=False):
    p = doc.add_paragraph()
    pf = p.paragraph_format
    pf.alignment = WD_ALIGN_PARAGRAPH.CENTER
    pf.space_before = Pt(3)
    pf.space_after = Pt(6)
    pf.line_spacing = 1.0
    pf.keep_with_next = keep_next
    set_font(p.add_run(text), SONG, BODY_PT, False)
    return p


def figure(doc, path, width_cm, cap):
    p = doc.add_paragraph()
    pf = p.paragraph_format
    pf.alignment = WD_ALIGN_PARAGRAPH.CENTER
    pf.space_before = Pt(6)
    pf.space_after = Pt(3)
    pf.line_spacing = 1.0
    pf.keep_with_next = True
    p.add_run().add_picture(path, width=Cm(width_cm))
    caption(doc, cap)


# ----------------------------------------------------------------- 公式
def mr(t, up=False):
    sty = '<m:rPr><m:sty m:val="p"/></m:rPr>' if up else ""
    return ('<m:r>' + sty + '<w:rPr><w:rFonts w:ascii="Cambria Math" '
            'w:hAnsi="Cambria Math"/><w:sz w:val="21"/><w:szCs w:val="21"/></w:rPr>'
            '<m:t>' + t + '</m:t></m:r>')


def mfrac(num, den):
    return '<m:f><m:fPr><m:type m:val="bar"/></m:fPr><m:num>%s</m:num><m:den>%s</m:den></m:f>' % (num, den)


def msub(base, s):
    return '<m:sSub><m:e>%s</m:e><m:sub>%s</m:sub></m:sSub>' % (base, s)


def msup(base, s):
    return '<m:sSup><m:e>%s</m:e><m:sup>%s</m:sup></m:sSup>' % (base, s)


def mrad(e):
    return '<m:rad><m:radPr><m:degHide m:val="1"/></m:radPr><m:deg/><m:e>%s</m:e></m:rad>' % e


def equation(doc, inner, number=None):
    p = doc.add_paragraph()
    pf = p.paragraph_format
    pf.alignment = WD_ALIGN_PARAGRAPH.LEFT
    pf.space_before = Pt(6)
    pf.space_after = Pt(6)
    pf.line_spacing = 1.5
    pf.first_line_indent = Pt(0)
    pf.tab_stops.add_tab_stop(Cm(7.6), WD_TAB_ALIGNMENT.CENTER)
    if number:
        pf.tab_stops.add_tab_stop(Cm(15.5), WD_TAB_ALIGNMENT.RIGHT)
    set_font(p.add_run("\t"), SONG, BODY_PT)
    p._p.append(parse_xml('<m:oMath %s>%s</m:oMath>' % (nsdecls("m", "w"), inner)))
    if number:
        set_font(p.add_run("\t（%s）" % number), SONG, BODY_PT)
    return p


# ----------------------------------------------------------------- 三线表
def _border(el_tag, sz):
    e = OxmlElement("w:%s" % el_tag)
    if sz:
        e.set(qn("w:val"), "single")
        e.set(qn("w:sz"), str(sz))
        e.set(qn("w:space"), "0")
        e.set(qn("w:color"), "000000")
    else:
        e.set(qn("w:val"), "none")
        e.set(qn("w:sz"), "0")
        e.set(qn("w:space"), "0")
        e.set(qn("w:color"), "auto")
    return e


def _cell_text(cell, text, bold=False, size=BODY_PT):
    cell.text = ""
    p = cell.paragraphs[0]
    pf = p.paragraph_format
    pf.alignment = WD_ALIGN_PARAGRAPH.CENTER
    pf.space_before = Pt(2)
    pf.space_after = Pt(2)
    pf.line_spacing = 1.0
    pf.first_line_indent = Pt(0)
    set_font(p.add_run(text), SONG, size, bold)


def table(doc, cap, header, rows, widths, size=BODY_PT):
    """三线表：顶线与底线 1.5 磅，表头下横线 0.75 磅，无竖线与其余横线。"""
    caption(doc, cap, keep_next=True)
    t = doc.add_table(rows=1, cols=len(header))
    t.alignment = WD_TABLE_ALIGNMENT.CENTER
    t.autofit = False

    tblPr = t._tbl.tblPr
    for el in tblPr.findall(qn("w:tblBorders")):
        tblPr.remove(el)
    b = OxmlElement("w:tblBorders")
    b.append(_border("top", 12))
    b.append(_border("left", 0))
    b.append(_border("bottom", 12))
    b.append(_border("right", 0))
    b.append(_border("insideH", 0))
    b.append(_border("insideV", 0))
    tblPr.append(b)

    for i, h in enumerate(header):
        _cell_text(t.rows[0].cells[i], h, bold=True, size=size)
    for r in rows:
        cells = t.add_row().cells
        for i, v in enumerate(r):
            _cell_text(cells[i], v, size=size)

    for i, w in enumerate(widths):
        for row in t.rows:
            row.cells[i].width = Cm(w)
    for row in t.rows:
        trpr = row._tr.get_or_add_trPr()
        trpr.append(OxmlElement("w:cantSplit"))

    # 表头下横线
    for cell in t.rows[0].cells:
        tcPr = cell._tc.get_or_add_tcPr()
        tcB = OxmlElement("w:tcBorders")
        tcB.append(_border("bottom", 6))
        tcPr.append(tcB)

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


# ----------------------------------------------------------------- 正文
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

    fp = sec.footer.paragraphs[0]
    fp.paragraph_format.alignment = WD_ALIGN_PARAGRAPH.CENTER
    set_font(fp.add_run("— "), SONG, 9)
    field(fp, "PAGE")
    set_font(fp.add_run(" —"), SONG, 9)

    # ---------------- 封面
    for _ in range(3):
        para(doc, "", first_indent=False)
    p = doc.add_paragraph()
    p.paragraph_format.alignment = WD_ALIGN_PARAGRAPH.CENTER
    p.paragraph_format.space_after = Pt(6)
    set_font(p.add_run("《电力电子工程实训》报告"), SONG, 24, True)
    for _ in range(4):
        para(doc, "", first_indent=False)

    fields = [
        ("项目名称", "单相PWM整流与三相逆变电源系统"),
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

    for _ in range(5):
        para(doc, "", first_indent=False)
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
    para(doc, "本次实训的题目是ACAC变换，也就是把24V/50Hz的工频交流先整流成可调直流母线，"
              "再逆变成三相三线交流。输入侧由隔离调压器供电，整流级要求网侧功率因数在0.20～1.00"
              "之间连续可调，同时电流波形不能有明显畸变；逆变级要求输出三相24V交流，带18Ω星形"
              "负载时电压与电流的波形质量都要满足要求。")
    para(doc, "系统用一片STM32G474VETx控制。六个HRTIM单元共用20kHz载波，采样、保护、锁相、"
              "控制运算与PWM更新都放在同一个20kHz中断里按固定顺序执行，避免多时基不同步带来的"
              "相位误差。全部整定参数集中在main.c的宏定义区，改参数重新编译即可，便于复现。")

    h2(doc, "1.1 设计指标")
    para(doc, "系统的主要指标与最终实测结果列于表1-1，实测值取自第3章的测试记录，测试条件相同。")
    table(doc, "表1-1  系统主要设计指标与实测结果",
          ["项目", "设计指标", "实测结果"],
          [["输入电源", "24V/50Hz，隔离调压", "24.42V/49.5Hz"],
           ["整流级母线电压", "36～55V可调，额定50V", "50.0V，空载带载均稳定"],
           ["整流级功率因数", "0.20～1.00连续可调", "0.9980，PF指令1.00"],
           ["网侧电流THD", "≤5%", "0.24%"],
           ["额定输出功率", "约95W", "95.1W"],
           ["逆变输出线电压", "三相24V", "23.4/24.0/24.1V"],
           ["逆变输出功率因数", "≥0.99", "0.9993"],
           ["保护功能", "过流、过压、采样异常", "四层保护均正确动作"]],
          [3.6, 5.4, 6.0])

    # ---------------- 2 设计思路
    h1(doc, "2 设计思路")
    h2(doc, "2.1 系统总体结构")
    para(doc, "系统结构如图2-1所示。功率通路为交流输入、单相全桥、三相全桥到三相负载："
              "24V/50Hz工频交流经隔离调压后送入单相全桥整流，得到可调直流母线，再由三相全桥"
              "逆变成三相三线交流供给星形负载。辅助电源负责给驱动与控制器供电，电压电流采样"
              "与驱动电路分别挂在两侧桥臂上，所有采样与驱动信号都汇总到MCU。")
    figure(doc, os.path.join(IMGS, "img_0001_obj62.jpg"), 14.6, "图2-1  系统总体结构框图")
    para(doc, "功率通路的主要参数是：升压电感2×1mH分置上下线，环路共2mH；母线电解电容3080μF；"
              "逆变侧每相1mH电感与220μF电容构成LC滤波；负载为18Ω星形。控制器为STM32G474VETx，"
              "主频170MHz，E/A两个HRTIM单元驱动整流全桥，F/D/C三个单元驱动逆变三相。")

    h2(doc, "2.2 方案论证")
    para(doc, "整流级比较了两种方案。二极管整流桥加Boost PFC结构简单、成本低，但功率因数只能"
              "校正到接近1，无法实现超前与滞后方向的连续调节，能量也只能单向流动。单相全桥PWM"
              "整流用四只全控开关配合升压电感，能量可双向流动，电流相位可以任意控制，功率因数"
              "能在容性与感性区间连续调节，谐波特性也好。本设计对功率因数可调有明确要求，"
              "所以选单相全桥PWM整流。")
    para(doc, "逆变级同样比较了两种方案。三相桥加SPWM开环调制实现简单，但母线利用率低，相电压"
              "幅值上限只有Udc/2，输出精度完全依赖母线稳定度。三相桥加SVPWM通过零序注入把线性区"
              "相电压上限提高到Udc/√3，母线利用率提高约15%，再配合LC滤波与αβ坐标系准PR电压闭环，"
              "可以抵抗负载与母线扰动。本设计选后者，同时保留开环前馈模式，用于标定与工况对比。")
    para(doc, "控制器方面，同步旋转坐标系PI需要构造虚拟正交分量，计算量大且动态解耦复杂；"
              "静止坐标系的准PR控制器可以直接对交流量实现基波无静差跟踪，还能按次并联谐振器"
              "定点压制特征谐波。本设计采用准PR方案，谐振带宽wc取10rad/s，兼顾电网频率漂移的"
              "鲁棒性。锁相用二阶广义积分器SOGI，它本身对电网谐波具有带通预滤波作用；功率因数"
              "的调节通过有功与无功电流基准合成实现，不改变锁相环本身的工作状态。")

    h2(doc, "2.3 整流级双闭环设计")
    para(doc, "电流内环的被控对象可以近似为电感，L取2mH。控制量经电网电压前馈与实测母线电压"
              "归一化后输出调制比，即式2-1，其中ui是准PR控制器的输出，Udc取实测母线电压经低通"
              "滤波后的值。环路等效包含1.5拍数字延迟，约75μs。")
    equation(doc, mr("m") + mr("=") +
             mfrac(msub(mr("u"), mr("s")) + mr("−") + msub(mr("u"), mr("i")),
                   msub(mr("U"), mr("dc"))), "2-1")
    para(doc, "基波准PR取Kp=15、Kr=1000、wc=10rad/s，再并联3次、5次、7次三个谐振器，各取"
              "Kr=300、wc=10rad/s，用来压制低次谐波。频域校核得到穿越频率约1.26kHz，相位裕度"
              "38°，增益裕度2.5，并且电感L在2～4mH区间内都满足稳定性要求，换电感不必重新整定。")
    para(doc, "电压外环要处理单相整流固有的100Hz功率脉动。这个脉动如果经外环进入电流基准，"
              "会在网侧电流里产生3次谐波，所以反馈采用10ms定窗块平均，对100Hz及其偶次精确陷零。"
              "外环PI取kp=0.35、ki=15。逆变级经母线归一化后呈恒功率负载特性，增量电阻约−V²/P，"
              "阻尼不足会诱发数Hz级的母线极限环，并在网侧电流上产生间谐波边带；kp=0.35使阻尼比"
              "达到约0.5，25W与50W恒功率负载下仿真均稳定。启动采用60V/s的电压基准斜坡，"
              "消除空载启动过冲。")
    para(doc, "功率因数调节由电流基准合成完成。电压环输出有功电流峰值ip，无功分量按式2-2"
              "由tanφ合成，最终的电流基准按式2-3由锁相角θ合成，并对合成幅值做7A圆限幅。"
              "PF指令下限取0.20，避免tanφ在接近0.05时数值溢出。控制结构如图2-2所示。")
    equation(doc, msub(mr("i"), mr("q")) + mr("=") + msub(mr("i"), mr("p")) +
             mr("tan", up=True) + mr("φ"), "2-2")
    equation(doc, msup(mr("i"), mr("*")) + mr("=") + msub(mr("i"), mr("p")) +
             mr("cos", up=True) + mr("θ") + mr("+") + msub(mr("i"), mr("q")) +
             mr("sin", up=True) + mr("θ"), "2-3")
    figure(doc, os.path.join(IMGS, "img_0002_obj74.jpg"), 13.6, "图2-2  整流级双闭环控制框图")

    h2(doc, "2.4 逆变级控制设计")
    para(doc, "逆变级输出目标为线电压24V，对应相电压峰值19.6V。SVPWM线性区的相电压峰值上限"
              "为0.554Udc，50V母线下约27.7V，考虑到占空比限幅在2%～98%之间，裕量仍然充足。"
              "闭环在αβ静止坐标系对LC电容电压实施准PR控制，Kp=0.03、Kr=6、wc=5rad/s，指令由"
              "基准前馈加PR修正构成。反馈由Uab、Ubc两路线电压重构得到，三线制下零序分量既不可"
              "观测也无需控制。控制结构如图2-3所示。")
    figure(doc, os.path.join(IMGS, "img_0003_obj80.jpg"), 12.6, "图2-3  逆变级控制框图")
    para(doc, "LC滤波器的谐振频率是339Hz，品质因数约8，它构成了闭环谐振增益的上限。频域校核"
              "表明，Kr=6时增益裕度为3.9，Kr=20时只有1.2，Kr取到30会在340Hz附近失稳。因此"
              "稳态残差不能靠继续加大Kr来压，改用逐轴幅值与正交角的微调来补偿两路采样通道的"
              "失配。谐振频率按式2-4计算。")
    equation(doc, msub(mr("f"), mr("r")) + mr("=") +
             mfrac(mr("1"), mr("2") + mr("π") + mrad(mr("L") + mr("C"))) +
             mr("=339Hz", up=True), "2-4")
    para(doc, "软启动为一阶惯性环节，时间常数0.08s。闭环投入前还设了反馈自检：软启动到30%"
              "之后，需要同时满足幅值窗口与两轴相关性为正，才允许投入闭环。这一判据可以拦截"
              "传感器断线、极性反接与假标定三类问题。")

    h2(doc, "2.5 关键数字实现与保护")
    para(doc, "动态ADC采样点。五路ADC由HRTIM的单一触发点同步采样。程序把触发点每拍放在本周期"
              "全部开关沿的最大间隙中点，需要考虑的沿包括周期边界、整流比较值、逆变三相比较值，"
              "最多5个。这样触发点与任一开关沿的距离恒大于5μs，全工况扫描最差也有8μs，从根本上"
              "消除了调制波过零处采样撞开关沿造成的过零畸变与100Hz可闻噪声。")
    para(doc, "死区补偿。死区取值400ns/沿，全桥调制波的补偿理论满值按式2-5计算为0.016，实际"
              "取75%，并以电流基准的符号定向，在±0.3A范围内做线性过渡带防止抖动。逆变侧则按"
              "基准电压估计电感电流相位，对三相逐一补偿。")
    equation(doc, mfrac(mr("2") + msub(mr("t"), mr("d")), msub(mr("T"), mr("sw"))) +
             mr("=0.016", up=True), "2-5")
    para(doc, "保护体系共四层：软件逐拍过流，判据为网侧电流幅值连续两拍超过阈值后封波并锁存；"
              "母线软件过压，阈值58V；ADC与DMA故障即时封波，另配10ms时基的采样活性看门狗；"
              "以及经COMP4比较器送HRTIM的FLT2硬件逐拍过流，响应在百纳秒级。启动路径还包含"
              "母线电压联锁与50%占空比预装载，防止开机瞬间的冲击。")

    h2(doc, "2.6 电路与程序设计")
    h3(doc, "2.6.1 主电路")
    para(doc, "整流桥与逆变桥的开关管都选100V耐压的MOSFET，配隔离驱动。整流级主电路如图2-4"
              "所示，四只开关管构成全桥，升压电感2×1mH分置上下线，母线侧为3080μF电解电容组，"
              "两端经端子接后级。逆变级主电路如图2-5所示，三相各一对桥臂，输出经1mH/220μF"
              "LC滤波后接18Ω星形负载。")
    figure(doc, os.path.join(IMGS, "img_0004_obj95.jpg"), 15.2, "图2-4  整流级主电路原理图")
    figure(doc, os.path.join(IMGS, "img_0005_obj96.jpg"), 15.2, "图2-5  逆变级主电路原理图")
    para(doc, "主电路与滤波元件的主要参数列于表2-1。")
    table(doc, "表2-1  主电路主要参数",
          ["项目", "参数", "说明"],
          [["升压电感", "2×1mH", "分置上下线，环路共2mH"],
           ["母线电容", "3080μF", "电解电容组"],
           ["逆变滤波器", "1mH/220μF", "每相LC，谐振339Hz"],
           ["负载", "18Ω星形", "三相三线"],
           ["网侧电压采样", "47.75∶1", "1.65V中点偏置"],
           ["网侧电流采样", "4.98A/V", "1.65V中点偏置"],
           ["ADC分辨率", "12位，3.3V参考", "LSB约0.806mV"]],
          [4.2, 4.6, 6.2])

    h3(doc, "2.6.2 采样电路")
    para(doc, "采样共五路：网侧电压按47.75∶1衰减，网侧电流按4.98A/V变换，另有母线电压与逆变"
              "两路线电压，五路都以1.65V为中点送入ADC1～ADC5。五路ADC由HRTIM的ADC触发1硬件"
              "同步，DMA循环搬运，上电时自动校准各通道的直流偏置。电压采样电路如图2-6所示，"
              "由分压后经运放缓冲送入ADC；电流采样电路如图2-7所示，由霍尔传感器输出经滤波后"
              "送入ADC。")
    figure(doc, os.path.join(IMGS, "img_0006_obj114.jpg"), 12.0, "图2-6  电压采样电路")
    figure(doc, os.path.join(IMGS, "img_0007_obj115.jpg"), 7.2, "图2-7  电流采样电路")

    h3(doc, "2.6.3 程序设计")
    para(doc, "软件采用前后台结构，程序流程如图2-8所示。后台是单一20kHz控制中断，按时序依次"
              "完成ADC触发与DMA完成、采样换算、四层保护判断、SOGI锁相、整流双闭环、逆变控制与"
              "SVPWM、动态采样点更新。前台主循环跑按键状态机与液晶菜单，采用10Hz差分刷新，"
              "只重绘发生变化的行，不占用控制资源。算法按模块化库组织，准PR、PID、SOGI、SVPWM"
              "与数字滤波器都是独立可复用的模块。")
    figure(doc, os.path.join(IMGS, "img_0008_obj116.jpg"), 9.6, "图2-8  程序流程图")
    para(doc, "人机交互用5个独立按键，上拉输入、低电平有效。按键在主循环内轮询，用20ms稳定"
              "判据消抖，只在按下沿产生一次事件，长按不会重复触发。界面分整流页与逆变页：整流页"
              "显示网侧电压电流、母线电压与功率因数，并提示KEY3启动、KEY4停机、KEY5全停；"
              "逆变页显示目标线电压、三路线电压有效值、母线电压与输出频率，运行中再按一次KEY1"
              "可在开环与闭环之间切换。")
    para(doc, "任一层保护动作后，界面自动跳到故障页并锁存动作现场的完整快照，包括故障名称与"
              "原因、实测值与限值、母线电压与调制比、三相线电压、判定拍数与时间戳；第2页再给出"
              "电流基准、跟踪误差、母线环输出与五路ADC原始码值，用来区分是采样异常、环路饱和"
              "还是功率级故障。按KEY2翻看两页，按KEY5停机并清除可恢复故障。")

    # ---------------- 3 结果分析
    h1(doc, "3 结果分析")
    h2(doc, "3.1 测试方案与仪器")
    para(doc, "整流级带额定负载稳态运行，功率分析仪接在网侧，记录功率因数、THD与功率；通过"
              "按键改变功率因数指令并记录对应的实测值。逆变级带18Ω星形负载，用真有效值万用表"
              "与示波器测量线电压和波形。保护功能逐项人为触发验证。所用仪器见表3-1。")
    table(doc, "表3-1  主要测试仪器",
          ["仪器", "型号", "用途"],
          [["功率分析仪", "—", "功率因数、THD、谐波与功率测量"],
           ["数字示波器", "RIGOL DS2302A", "电压、电流波形观测"],
           ["真有效值万用表", "—", "电压标定与三相平衡度测量"],
           ["隔离调压电源", "—", "24V工频电源"]],
          [4.2, 5.0, 5.8])

    h2(doc, "3.2 整流级实测结果")
    para(doc, "整流级在额定工况下的实测数据见表3-2。功率因数指令为1.00时，实测功率因数为"
              "0.9980，网侧电流THD为0.24%，基波位移角为−0.81°。母线电压在36～55V范围内空载与"
              "带载都保持稳定。功率因数在0.20～1.00范围内连续可调，步进0.01。")
    table(doc, "表3-2  整流级额定工况实测数据",
          ["项目", "指令/条件", "实测值", "说明"],
          [["母线电压", "50V", "50.0V", "36～55V可调，空载带载均稳定"],
           ["功率因数", "PF=1.00", "0.9980", "24.42V/3.90A/95.1W"],
           ["网侧电流THD", "—", "0.24%", "同工况"],
           ["基波位移角", "—", "−0.81°", "功率分析仪谐波页"],
           ["电压THD", "—", "1.76%", "电源侧，决定PF上限"],
           ["PF调节范围", "0.20～1.00", "连续可调", "步进0.01，超前方向"]],
          [3.6, 3.4, 3.2, 4.8])

    h2(doc, "3.3 功率因数损失分解")
    para(doc, "为定位功率因数剩余的0.2%损失，按式3-1把它分解为位移角、电流畸变与电压畸变"
              "三项，结果见表3-3。可以看出位移角的贡献只有0.0001，说明控制环本身已接近理想；"
              "剩下的损失主要来自电源电压自身的畸变与20kHz开关纹波。")
    equation(doc, mr("PF", up=True) + mr("=") + mr("cos", up=True) +
             msub(mr("φ"), mr("1")) + mr("×") +
             mfrac(msub(mr("I"), mr("1")), msub(mr("I"), mr("rms"))) + mr("×") +
             mfrac(msub(mr("V"), mr("1")), msub(mr("V"), mr("rms"))), "3-1")
    table(doc, "表3-3  额定工况功率因数损失分解",
          ["分量", "实测值", "对PF的贡献"],
          [["基波位移角", "−0.81°", "0.9999"],
           ["电压THD", "1.76%", "0.99985"],
           ["电流带内THD", "0.24%", "1.0000"],
           ["20kHz开关纹波电流", "约0.15A", "0.9993"],
           ["仪器精度", "0.1%级", "约±0.001"]],
          [5.2, 5.0, 4.8])

    h2(doc, "3.4 逆变级实测结果")
    para(doc, "逆变级在18Ω星形负载下的实测数据见表3-4。开环模式下三相线电压分别为23.4V、"
              "24.0V、24.1V，经Vll_tag微调居中；单相输出功率因数0.9993，输出电流THD为0.88%，"
              "软启动时间约0.2s且无过冲；开环与闭环可在运行中切换，切换过程没有明显扰动。")
    table(doc, "表3-4  逆变级实测数据",
          ["项目", "条件", "实测值", "说明"],
          [["输出线电压", "目标24V，开环", "23.4/24.0/24.1V", "三相，微调居中后"],
           ["单相输出功率因数", "18Ω星形负载", "0.9993", "23.8V/0.83A/19.9W"],
           ["输出电流THD", "同上", "0.88%", "—"],
           ["软启动时间", "—", "约0.2s", "一阶惯性，无过冲"],
           ["开环闭环切换", "运行中", "无扰动切换", "按键在线切换"]],
          [3.8, 3.6, 4.2, 3.4])

    h2(doc, "3.5 保护与联调测试")
    para(doc, "保护功能的验证结果见表3-5。软件过流保护经多次人为触发都能正确封波并锁存；"
              "母线过压保护在空载启动的过冲事件中被实际拦截；采样看门狗在模拟ADC与DMA异常时"
              "正常封波。两级联调在完成恒功率负载的阻尼整定后，母线不再出现低频振荡。")
    table(doc, "表3-5  联调与保护功能验证",
          ["项目", "条件", "结果", "说明"],
          [["软件过流保护", "阈值10A", "封波锁存", "多次触发均正确"],
           ["母线过压保护", "阈值58V", "封波", "空载启动过冲时拦截"],
           ["采样看门狗", "模拟ADC故障", "封波", "10ms时基"],
           ["两级联调", "整流50V加逆变24V", "母线无低频振荡", "阻尼整定后"]],
          [3.8, 4.4, 3.6, 3.2])

    h2(doc, "3.6 结果分析与讨论")
    para(doc, "整流级的功率因数与电流THD已经接近测量体系的极限。按表3-3的分解，位移角只贡献"
              "0.0001，剩余损失由电源电压自身畸变、20kHz开关纹波与仪器精度三部分构成。电源"
              "电压THD为1.76%，它决定了功率因数的理论上限；开关纹波这一项在换用2×2mH电感后"
              "还可以再减小一半。")
    para(doc, "逆变级开环三相电压的不平衡度约1.6%，主要来自功率器件与滤波元件的一致性差异。"
              "闭环模式的输出精度则取决于两路电压采样通道的一致性，在完成采样通道的同规格化"
              "改造与三旋钮标定后还能进一步收敛。")
    para(doc, "启动过程是系统最脆弱的环节。实测表明，电压基准直接阶跃会使母线峰值冲到60.4V"
              "并触发58V过压保护，加入60V/s斜坡后峰值降到51.2V。启动瞬间如果调制比没有和实测"
              "母线匹配，电感上还会出现远超额定的冲击电流。软启动、母线联锁与饱和限幅三者"
              "在工程上缺一不可。")
    para(doc, "现有方案还有几处不足。升压电感在大电流下饱和，电感量降到1mH以下，限制了低功率"
              "因数工况的THD表现，现已选定2×2mH铁硅铝电感准备更换。整机效率尚未测量，测量时"
              "需要断开母线泄放电阻。母线电容的耐压余量与目标电压的匹配关系，也还需要在后续"
              "实验中复核。")

    # ---------------- 4 总结
    h1(doc, "4 总结")
    h2(doc, "4.1 完成情况")
    para(doc, "本设计完成了功率因数0.20～1.00连续可调的单相PWM整流与三相三线逆变两级变换。"
              "额定工况下实测功率因数0.9980、网侧电流THD0.24%、母线电压稳定于50V；逆变输出"
              "三相线电压24V、输出功率因数0.9993、电流THD0.88%。四层保护与反馈自检机制也都"
              "经过实测验证。")
    h2(doc, "4.2 设计体会")
    para(doc, "调试中体会最深的一点是，数字控制里什么时候采样和采样什么同样重要。把ADC的"
              "触发点动态地放在开关沿最大间隙的中点，比单纯提高采样率更有效地消除了过零畸变，"
              "这一改动对THD的改善在实验中非常直观。")
    para(doc, "静止坐标系下的准PR控制在这样的单相与三相三线场合很省事，既不需要坐标变换，"
              "也不用做解耦，按次并联谐振就能定点压制特征谐波，参数的物理意义清晰。但谐振增益"
              "不能无限往上加，LC谐振点附近的增益裕度是硬约束，稳态残差应该靠采样通道的标定"
              "去解决，而不是靠加大环路增益硬压。")
    para(doc, "保护的设计必须保证可达。阈值如果高于测量通道的量程上限，软件判据就永远不会"
              "成立，保护等于形同虚设；硬件保护与软件使能开关的状态如果不一致，也会在调试中"
              "造成误导。后期排查故障时，先把测量、判定、执行这条链路分段验证清楚，比反复"
              "调整环路参数有效得多。")
    para(doc, "另外，单相整流固有的100Hz脉动与后级恒功率负载的负阻抗特性会共同作用，诱发母线"
              "低频振荡。用块平均把脉动从外环反馈里剔除，用外环比例增益提供阻尼，再用间谐波"
              "边带定位问题，是解决这类问题比较可行的路径。")
    h2(doc, "4.3 改进意见")
    para(doc, "后续可以从五个方面改进。一是更换2×2mH铁硅铝升压电感，改善大电流下的饱和与"
              "低功率因数工况的THD；二是对五路采样通道做同规格化改造并完成三旋钮标定，提高"
              "逆变闭环精度；三是补充N线电流与源电流采样，为四线制与不平衡负载工况扩展功能；"
              "四是完成整机效率、温升与长期稳定性测试；五是把硬件过流保护与软件使能开关的"
              "状态一致化，并纳入上电自检。")

    # ---------------- 参考文献
    h1(doc, "参考文献")
    refs = [
        "[1] 康华光, 陈大钦. 电子技术基础——模拟部分[M]. 5版. 北京: 高等教育出版社, 2005.",
        "[2] 陈坚. 电力电子学——电力电子变换和控制技术[M]. 3版. 北京: 高等教育出版社, 2011.",
        "[3] 徐德鸿. 电力电子系统建模及控制[M]. 北京: 机械工业出版社, 2006.",
        "[4] Zmood D N, Holmes D G. Stationary frame current regulation of PWM inverters with "
        "zero steady-state error[J]. IEEE Transactions on Power Electronics, 2003, 18(3): 814-822.",
        "[5] Teodorescu R, Blaabjerg F, Liserre M, et al. Proportional-resonant controllers and "
        "filters for grid-connected voltage-source converters[J]. IEE Proceedings Electric Power "
        "Applications, 2006, 153(5): 750-762.",
        "[6] STMicroelectronics. RM0440 reference manual: STM32G4 series advanced Arm-based "
        "32-bit MCUs[EB/OL]. https://www.st.com, 2020.",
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
    h3(doc, "附录A  核心程序片段")
    para(doc, "准PR谐振器内核，采用转置直接II型与Tustin离散化。")
    code = [
        "/* 初始化：a = 2/Ts，b0 = 2*Kr*wc*a/a0，fb1 = -a1/a0，fb2 = -a2/a0 */",
        "void QPR_Init(QPR_CTRL *c, float Kp, float Kr, float w0, float wc, float Ts)",
        "{",
        "    float a  = 2.0f / Ts;",
        "    float a0 = a*a + 2.0f*wc*a + w0*w0;",
        "    float a1 = -2.0f*a*a + 2.0f*w0*w0;",
        "    float a2 = a*a - 2.0f*wc*a + w0*w0;",
        "    c->Kp  = Kp;",
        "    c->b0  = 2.0f*Kr*wc*a/a0;",
        "    c->fb1 = -a1/a0;",
        "    c->fb2 = -a2/a0;",
        "    c->z1  = c->z2 = 0.0f;",
        "}",
        "",
        "/* 单拍更新，误差 = 基准 - 反馈，谐振中心增益 = Kp + Kr */",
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

    para(doc, "20kHz控制中断链骨架，节选。", first_indent=True, space_before=6)
    code2 = [
        "static void Control_UpdateISR(void)",
        "{",
        "    ADC_MissionUpdate();                       /* 五路采样换算     */",
        "    if (g_control_ready == 0U) return;",
        "    if (g_power_fault != 0U) { PowerStage_DisableAll(); return; }",
        "    /* 软件逐拍过流、母线过压、采样看门狗               */",
        "    spll_sogi_func(&SOGI_US, Us);              /* SOGI锁相        */",
        "    /* 电压外环：10ms块平均反馈，PI输出有功电流峰值ip  */",
        "    /* 电流基准：ip*cos+i_q*sin，7A圆限幅              */",
        "    /* 电流内环：基波与3/5/7次准PR，m = (Us-ui)/Udc    */",
        "    ACDC_PWM_Out(Is_Ctrl);                     /* 写HRTIM比较值   */",
        "    INV_ControlISR(&INV, udc_div, Uab_inv, Ubc_inv, DC_AC_State);",
        "    ADC_TrigPoint_Update(...);                 /* 动态采样点      */",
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

    h3(doc, "附录B  工程文件说明")
    para(doc, "主控工程为Keil MDK，工程文件为MDK-ARM/G474.uvprojx。核心源文件包括main.c，"
              "负责系统状态机、20kHz中断链与保护；inv.c负责逆变控制与SVPWM；svpwm.c负责矢量"
              "合成；PR.c为准PR谐振器；pfc.c负责SOGI锁相与有效值计算；menu.c为液晶菜单；"
              "adc.c负责五路采样与偏置校准；hrtim_spwm.c负责HRTIM配置与调制波输出。全部整定"
              "参数集中在main.c的宏定义区，并附整定依据注释。")

    out = os.path.join(ROOT, "电力电子工程实训报告.docx")
    doc.save(out)
    print("saved", out)


if __name__ == "__main__":
    build()
