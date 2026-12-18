from pathlib import Path
import re

from docx import Document
from docx.enum.section import WD_SECTION
from docx.enum.table import WD_TABLE_ALIGNMENT, WD_CELL_VERTICAL_ALIGNMENT
from docx.enum.text import WD_ALIGN_PARAGRAPH
from docx.oxml import OxmlElement
from docx.oxml.ns import qn
from docx.shared import Inches, Pt, RGBColor


ROOT = Path(r"C:\Users\liaoliusheng\Desktop\电力电子主拓扑仿真")
SOURCE = ROOT / "PLECS电赛电源类备赛经验文档.md"
OUTPUT = ROOT / "PLECS电赛电源类备赛经验文档_修订版.docx"

BLUE = RGBColor(46, 116, 181)
DARK_BLUE = RGBColor(31, 77, 120)
INK = RGBColor(20, 28, 38)
MUTED = RGBColor(92, 103, 115)
LIGHT_BLUE = "E8EEF5"
LIGHT_GRAY = "F4F6F9"
BORDER = "B8C2CC"

CONTENT_WIDTH_DXA = 9360
TABLE_INDENT_DXA = 120


def set_run_font(run, size=None, bold=None, color=None, font="Calibri", east_asia="Microsoft YaHei"):
    run.font.name = font
    rpr = run._element.get_or_add_rPr()
    rfonts = rpr.rFonts
    if rfonts is None:
        rfonts = OxmlElement("w:rFonts")
        rpr.append(rfonts)
    rfonts.set(qn("w:ascii"), font)
    rfonts.set(qn("w:hAnsi"), font)
    rfonts.set(qn("w:eastAsia"), east_asia)
    if size is not None:
        run.font.size = Pt(size)
    if bold is not None:
        run.bold = bold
    if color is not None:
        run.font.color.rgb = color


def set_style_font(style, size, color=None, bold=None, font="Calibri", east_asia="Microsoft YaHei"):
    style.font.name = font
    style._element.rPr.rFonts.set(qn("w:ascii"), font)
    style._element.rPr.rFonts.set(qn("w:hAnsi"), font)
    style._element.rPr.rFonts.set(qn("w:eastAsia"), east_asia)
    style.font.size = Pt(size)
    if color is not None:
        style.font.color.rgb = color
    if bold is not None:
        style.font.bold = bold


def paragraph_bottom_border(paragraph, color=BORDER, size="10"):
    ppr = paragraph._p.get_or_add_pPr()
    pbdr = ppr.find(qn("w:pBdr"))
    if pbdr is None:
        pbdr = OxmlElement("w:pBdr")
        ppr.append(pbdr)
    bottom = OxmlElement("w:bottom")
    bottom.set(qn("w:val"), "single")
    bottom.set(qn("w:sz"), size)
    bottom.set(qn("w:space"), "4")
    bottom.set(qn("w:color"), color)
    pbdr.append(bottom)


def shade_cell(cell, fill):
    tcpr = cell._tc.get_or_add_tcPr()
    shd = tcpr.find(qn("w:shd"))
    if shd is None:
        shd = OxmlElement("w:shd")
        tcpr.append(shd)
    shd.set(qn("w:fill"), fill)


def set_cell_margins(cell, top=80, bottom=80, start=120, end=120):
    tcpr = cell._tc.get_or_add_tcPr()
    mar = tcpr.find(qn("w:tcMar"))
    if mar is None:
        mar = OxmlElement("w:tcMar")
        tcpr.append(mar)
    for tag, value in [("top", top), ("bottom", bottom), ("start", start), ("end", end)]:
        node = mar.find(qn(f"w:{tag}"))
        if node is None:
            node = OxmlElement(f"w:{tag}")
            mar.append(node)
        node.set(qn("w:w"), str(value))
        node.set(qn("w:type"), "dxa")


def set_table_geometry(table, widths):
    table.alignment = WD_TABLE_ALIGNMENT.LEFT
    table.autofit = False
    tbl = table._tbl
    tblpr = tbl.tblPr
    tblw = tblpr.find(qn("w:tblW"))
    if tblw is None:
        tblw = OxmlElement("w:tblW")
        tblpr.append(tblw)
    tblw.set(qn("w:w"), str(sum(widths)))
    tblw.set(qn("w:type"), "dxa")
    tblind = tblpr.find(qn("w:tblInd"))
    if tblind is None:
        tblind = OxmlElement("w:tblInd")
        tblpr.append(tblind)
    tblind.set(qn("w:w"), str(TABLE_INDENT_DXA))
    tblind.set(qn("w:type"), "dxa")

    grid = tbl.tblGrid
    if grid is None:
        grid = OxmlElement("w:tblGrid")
        tbl.append(grid)
    for child in list(grid):
        grid.remove(child)
    for width in widths:
        col = OxmlElement("w:gridCol")
        col.set(qn("w:w"), str(width))
        grid.append(col)

    for row in table.rows:
        for idx, cell in enumerate(row.cells):
            cell.width = Inches(widths[idx] / 1440)
            tcw = cell._tc.get_or_add_tcPr().find(qn("w:tcW"))
            if tcw is None:
                tcw = OxmlElement("w:tcW")
                cell._tc.get_or_add_tcPr().append(tcw)
            tcw.set(qn("w:w"), str(widths[idx]))
            tcw.set(qn("w:type"), "dxa")
            cell.vertical_alignment = WD_CELL_VERTICAL_ALIGNMENT.CENTER
            set_cell_margins(cell)


def add_cell_text(cell, text, bold=False, color=INK, size=10.5):
    cell.text = ""
    p = cell.paragraphs[0]
    p.paragraph_format.space_before = Pt(0)
    p.paragraph_format.space_after = Pt(0)
    p.paragraph_format.line_spacing = 1.2
    run = p.add_run(text)
    set_run_font(run, size=size, bold=bold, color=color)


def add_callout(doc, title, body):
    table = doc.add_table(rows=1, cols=1)
    set_table_geometry(table, [CONTENT_WIDTH_DXA])
    cell = table.cell(0, 0)
    shade_cell(cell, LIGHT_GRAY)
    p = cell.paragraphs[0]
    p.paragraph_format.space_after = Pt(4)
    r = p.add_run(title)
    set_run_font(r, size=10.5, bold=True, color=DARK_BLUE)
    p2 = cell.add_paragraph()
    p2.paragraph_format.space_before = Pt(0)
    p2.paragraph_format.space_after = Pt(0)
    p2.paragraph_format.line_spacing = 1.25
    r2 = p2.add_run(body)
    set_run_font(r2, size=10.5, color=INK)
    doc.add_paragraph().paragraph_format.space_after = Pt(2)


def add_phase_table(doc):
    rows = [
        ("阶段", "产出", "验收", "高频坑点"),
        ("入门", "最小 Buck 模型", "Vout / IL / duty 同屏可解释", "参考地、初值、步长"),
        ("拓扑", "3 个开环模板", "负载阶跃 + 占空比扫参", "理想源与理想 L 冲突"),
        ("闭环", "电压环 + 电流环模型", "超调、稳态误差、恢复时间", "采样周期与 PWM 更新不同步"),
        ("实战", "一题一模型一验收表", "指标拆解、截图、调参记录", "只仿真“能跑”，不仿真“达标”"),
    ]
    table = doc.add_table(rows=len(rows), cols=4)
    set_table_geometry(table, [1400, 2350, 2900, 2710])
    for r_idx, row in enumerate(rows):
        for c_idx, text in enumerate(row):
            cell = table.cell(r_idx, c_idx)
            if r_idx == 0:
                shade_cell(cell, LIGHT_BLUE)
                add_cell_text(cell, text, bold=True, color=DARK_BLUE, size=10)
            else:
                add_cell_text(cell, text, bold=(c_idx == 0), size=9.8)
    doc.add_paragraph().paragraph_format.space_after = Pt(2)


def add_video_table(doc):
    rows = [
        ("先看场景", "B 站 UP 主 / 视频", "建议学到什么程度"),
        (
            "零基础入门",
            "放鹤科技：《PLECS教程》手把手教你学习PLECS仿真软件\nhttps://www.bilibili.com/video/BV1r54y187T7/",
            "跟着搭出第一个能运行的模型；会改仿真时间、看 Scope、改参数。",
        ),
        (
            "DC-DC 开环",
            "放鹤科技：《Plecs实战》Buck降压变换器开环控制\nhttps://www.bilibili.com/video/BV1nv411H7ZN/",
            "自己复现 Buck 开环；能解释 duty、Vout、IL 纹波之间的关系。",
        ),
        (
            "Boost / Buck-Boost 闭环",
            "放鹤科技：《Plecs实战》Boost升压变换器-电压闭环控制；Buck-Boost C-Script 电压闭环\nhttps://www.bilibili.com/video/BV1nv411g7CR/",
            "知道闭环信号怎么走；能看懂参考值、误差、控制器、PWM、功率级、反馈。",
        ),
        (
            "PR 控制 / 逆变 / 并网",
            "_zgj：PLECS视频教程76、78、81、85 等控制专题\nhttps://www.bilibili.com/video/BV1tR4y1V7X7/",
            "APF、逆变、并网题优先看；看完至少画出控制框图和采样周期。",
        ),
        (
            "软件选型 / 小白补课",
            "达尔闻：初学者如何选电路仿真软件？附 PLECS 小白上手指南\nhttps://www.bilibili.com/video/BV1xa411S7Yj/",
            "只用来判断工具边界；不要把时间耗在软件横向比较上。",
        ),
        (
            "长课补基础",
            "电力电子与新能源就业：PLECS软件教程，从零基础到精通，手把手教学",
            "假期补基础可以看；比赛冲刺期按需查，不建议整套刷完再动手。",
        ),
    ]
    table = doc.add_table(rows=len(rows), cols=3)
    set_table_geometry(table, [1450, 4450, 3460])
    for r_idx, row in enumerate(rows):
        for c_idx, text in enumerate(row):
            cell = table.cell(r_idx, c_idx)
            if r_idx == 0:
                shade_cell(cell, LIGHT_BLUE)
                add_cell_text(cell, text, bold=True, color=DARK_BLUE, size=9.7)
            else:
                add_cell_text(cell, text, bold=(c_idx == 0), size=9.2)
    note = doc.add_paragraph()
    note.paragraph_format.space_before = Pt(2)
    note.paragraph_format.space_after = Pt(6)
    run = note.add_run("注：B 站标题和播放量会变化；队内执行时按 UP 主名 + 视频标题搜索，能找到同系列即可。")
    set_run_font(run, size=9.5, color=MUTED)


def add_action_checklist(doc):
    tasks = [
        "安装并打开 PLECS，确认能运行 demo。",
        "建立一个最小 Buck 模型。",
        "保存参数表和关键波形截图。",
        "完成 Buck/Boost/Buck-Boost 三个开环模板。",
        "每个模板做一次负载阶跃和占空比扫参。",
        "完成一个电压单环闭环模型。",
        "完成一个电流内环或双环模型。",
        "为每个模型写清楚信号单位、方向和参考地。",
        "整理至少一份赛题实战仿真报告。",
        "建立团队模型库，比赛前反复演练调用流程。",
    ]
    table = doc.add_table(rows=len(tasks) + 1, cols=2)
    set_table_geometry(table, [720, 8640])
    shade_cell(table.cell(0, 0), LIGHT_BLUE)
    shade_cell(table.cell(0, 1), LIGHT_BLUE)
    add_cell_text(table.cell(0, 0), "完成", bold=True, color=DARK_BLUE, size=10)
    add_cell_text(table.cell(0, 1), "行动项", bold=True, color=DARK_BLUE, size=10)
    for i, task in enumerate(tasks, start=1):
        add_cell_text(table.cell(i, 0), "□", size=12)
        table.cell(i, 0).paragraphs[0].alignment = WD_ALIGN_PARAGRAPH.CENTER
        add_cell_text(table.cell(i, 1), task, size=10.3)


def add_model_template(doc):
    rows = [
        ("模型名称", ""),
        ("赛题/拓扑", ""),
        ("目标指标", ""),
        ("关键参数", "输入电压；输出电压；额定功率；开关频率；电感；电容；负载；控制周期。"),
        ("观测信号", "输出电压；电感/网侧电流；占空比/PWM；误差信号；保护信号。"),
        ("扫参记录", "负载变化；占空比变化；L/C 变化；控制参数变化。"),
        ("验收结论", "是否稳定；是否达标；主要风险；下一步实物调试注意事项。"),
    ]
    table = doc.add_table(rows=len(rows) + 1, cols=2)
    set_table_geometry(table, [2100, 7260])
    shade_cell(table.cell(0, 0), LIGHT_BLUE)
    shade_cell(table.cell(0, 1), LIGHT_BLUE)
    add_cell_text(table.cell(0, 0), "字段", bold=True, color=DARK_BLUE, size=10)
    add_cell_text(table.cell(0, 1), "记录内容", bold=True, color=DARK_BLUE, size=10)
    for i, (label, value) in enumerate(rows, start=1):
        add_cell_text(table.cell(i, 0), label, bold=True, size=10.2)
        add_cell_text(table.cell(i, 1), value or " ", size=10.2)


def setup_document():
    doc = Document()
    section = doc.sections[0]
    section.page_width = Inches(8.5)
    section.page_height = Inches(11)
    section.top_margin = Inches(1)
    section.bottom_margin = Inches(1)
    section.left_margin = Inches(1)
    section.right_margin = Inches(1)
    section.header_distance = Inches(0.492)
    section.footer_distance = Inches(0.492)

    styles = doc.styles
    normal = styles["Normal"]
    set_style_font(normal, 11, color=INK)
    normal.paragraph_format.space_before = Pt(0)
    normal.paragraph_format.space_after = Pt(6)
    normal.paragraph_format.line_spacing = 1.25

    for name, size, color, before, after in [
        ("Heading 1", 16, BLUE, 18, 10),
        ("Heading 2", 13, BLUE, 14, 7),
        ("Heading 3", 12, DARK_BLUE, 10, 5),
    ]:
        style = styles[name]
        set_style_font(style, size, color=color, bold=True)
        style.paragraph_format.space_before = Pt(before)
        style.paragraph_format.space_after = Pt(after)
        style.paragraph_format.line_spacing = 1.2
        style.paragraph_format.keep_with_next = True

    for name in ["List Bullet", "List Number"]:
        style = styles[name]
        set_style_font(style, 10.8, color=INK)
        style.paragraph_format.left_indent = Inches(0.375)
        style.paragraph_format.first_line_indent = Inches(-0.188)
        style.paragraph_format.space_after = Pt(4)
        style.paragraph_format.line_spacing = 1.25

    header = section.header.paragraphs[0]
    header.text = ""
    header.alignment = WD_ALIGN_PARAGRAPH.RIGHT
    r = header.add_run("PLECS 电赛电源类备赛经验文档")
    set_run_font(r, size=9, color=MUTED)

    footer = section.footer.paragraphs[0]
    footer.text = ""
    footer.alignment = WD_ALIGN_PARAGRAPH.CENTER
    r = footer.add_run("NUEDC Power Electronics · PLECS Simulation Guide")
    set_run_font(r, size=9, color=MUTED)
    return doc


def add_title_block(doc):
    p = doc.add_paragraph()
    p.paragraph_format.space_before = Pt(4)
    p.paragraph_format.space_after = Pt(6)
    r = p.add_run("NUEDC POWER ELECTRONICS · PLECS GUIDE")
    set_run_font(r, size=9, bold=True, color=BLUE)

    title = doc.add_paragraph()
    title.paragraph_format.space_before = Pt(0)
    title.paragraph_format.space_after = Pt(6)
    title.paragraph_format.line_spacing = 1.05
    r = title.add_run("基于 PLECS 的电力电子仿真备赛经验文档")
    set_run_font(r, size=24, bold=True, color=INK)

    sub = doc.add_paragraph()
    sub.paragraph_format.space_after = Pt(12)
    r = sub.add_run("面向全国大学生电子设计竞赛电源类赛题 · 从入门建模到闭环控制与赛题实战")
    set_run_font(r, size=12, color=MUTED)

    meta = doc.add_table(rows=3, cols=2)
    set_table_geometry(meta, [1900, 7460])
    for i, (label, value) in enumerate([
        ("受众", "有电路基础、PLECS 零基础或刚入门的本科生"),
        ("用途", "队内培训、备赛路线规划、模型库建设、赛前复盘"),
        ("核心原则", "没复现模型就不算看完视频；没扫参数就不算完成模板；没截图复盘就不算备赛资产"),
    ]):
        shade_cell(meta.cell(i, 0), LIGHT_BLUE)
        add_cell_text(meta.cell(i, 0), label, bold=True, color=DARK_BLUE, size=10)
        add_cell_text(meta.cell(i, 1), value, size=10.3)

    rule = doc.add_paragraph()
    paragraph_bottom_border(rule, color="7DA7D9", size="14")
    rule.paragraph_format.space_after = Pt(10)

    add_callout(
        doc,
        "队内用法",
        "看视频只是入口。每看完一条教程，都要留下模型文件、参数表、启动/稳态/扰动截图和一段自己的波形解释；否则只是把视频播放了一遍。",
    )


def add_markdown_paragraph(doc, line, style=None):
    p = doc.add_paragraph(style=style)
    p.paragraph_format.keep_together = False
    r = p.add_run(line)
    set_run_font(r, size=11 if style is None else 10.8, color=INK)
    return p


def render_markdown_body(doc, text):
    lines = text.splitlines()
    skip_special = None
    in_action = False
    in_template = False
    for raw in lines:
        line = raw.strip()
        if not line:
            continue
        if line == "---":
            continue
        if line.startswith("# "):
            continue
        if line.startswith("## 8. 行动清单"):
            doc.add_heading("8. 行动清单", level=1)
            add_action_checklist(doc)
            in_action = True
            in_template = False
            continue
        if line.startswith("## 9. 建模记录模板"):
            doc.add_heading("9. 建模记录模板", level=1)
            p = add_markdown_paragraph(doc, "每次仿真建议按下面格式记录，避免赛前模型很多但无法复用。")
            p.paragraph_format.keep_with_next = True
            add_model_template(doc)
            in_template = True
            in_action = False
            continue
        if line.startswith("## "):
            in_action = False
            in_template = False
            title = line[3:].strip()
            doc.add_heading(title, level=1)
            if title.startswith("2. 四阶段学习路线"):
                add_phase_table(doc)
            if title.startswith("6. B 站视频学习路线"):
                add_video_table(doc)
            continue
        if in_action:
            continue
        if in_template:
            continue
        if line.startswith("### "):
            doc.add_heading(line[4:].strip(), level=2)
            continue
        if re.match(r"^\d+\.\s+", line):
            item = re.sub(r"^\d+\.\s+", "", line)
            add_markdown_paragraph(doc, item, style="List Number")
            continue
        if line.startswith("- [ ]"):
            continue
        if line.startswith("- "):
            add_markdown_paragraph(doc, line[2:].strip(), style="List Bullet")
            continue
        add_markdown_paragraph(doc, line)


def main():
    source_text = SOURCE.read_text(encoding="utf-8")
    doc = setup_document()
    add_title_block(doc)
    render_markdown_body(doc, source_text)

    # Preset audit invariants encoded by construction:
    # US Letter, 1 inch margins, compact_reference_guide body/heading/list spacing,
    # fixed DXA table geometry with 120 DXA table indent and matching tcW values.
    doc.save(OUTPUT)
    print(OUTPUT)


if __name__ == "__main__":
    main()
