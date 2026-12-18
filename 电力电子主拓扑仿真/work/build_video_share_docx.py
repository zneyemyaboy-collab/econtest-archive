from pathlib import Path

from docx import Document
from docx.enum.text import WD_ALIGN_PARAGRAPH
from docx.oxml import OxmlElement
from docx.oxml.ns import qn
from docx.shared import Inches, Pt, RGBColor


ROOT = Path(r"C:\Users\liaoliusheng\Desktop\电力电子主拓扑仿真")
SOURCE = ROOT / "PLECS电赛电源类备赛经验文档_视频分享版.md"
OUTPUT = ROOT / "PLECS电赛电源类备赛经验文档_视频分享版.docx"

BLUE = RGBColor(46, 116, 181)
DARK_BLUE = RGBColor(31, 77, 120)
INK = RGBColor(30, 35, 42)
MUTED = RGBColor(95, 101, 110)


def set_run_font(run, size=None, bold=None, italic=None, color=None, font="Calibri", east_asia="Microsoft YaHei"):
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
    if italic is not None:
        run.italic = italic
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


def setup_doc():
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

    normal = doc.styles["Normal"]
    set_style_font(normal, 11, color=INK)
    normal.paragraph_format.space_before = Pt(0)
    normal.paragraph_format.space_after = Pt(8)
    normal.paragraph_format.line_spacing = 1.333

    h1 = doc.styles["Heading 1"]
    set_style_font(h1, 16, color=BLUE, bold=True)
    h1.paragraph_format.space_before = Pt(18)
    h1.paragraph_format.space_after = Pt(10)
    h1.paragraph_format.line_spacing = 1.2
    h1.paragraph_format.keep_with_next = True

    h2 = doc.styles["Heading 2"]
    set_style_font(h2, 13, color=BLUE, bold=True)
    h2.paragraph_format.space_before = Pt(12)
    h2.paragraph_format.space_after = Pt(6)
    h2.paragraph_format.line_spacing = 1.2
    h2.paragraph_format.keep_with_next = True

    header = section.header.paragraphs[0]
    header.text = ""
    header.alignment = WD_ALIGN_PARAGRAPH.RIGHT
    r = header.add_run("PLECS 学习视频分享稿")
    set_run_font(r, size=9, color=MUTED)

    footer = section.footer.paragraphs[0]
    footer.text = ""
    footer.alignment = WD_ALIGN_PARAGRAPH.CENTER
    r = footer.add_run("面向电赛电源类新手 · 视频先行 · 边看边做")
    set_run_font(r, size=9, color=MUTED)
    return doc


def add_title(doc, title):
    kicker = doc.add_paragraph()
    kicker.paragraph_format.space_before = Pt(24)
    kicker.paragraph_format.space_after = Pt(8)
    kicker.alignment = WD_ALIGN_PARAGRAPH.CENTER
    r = kicker.add_run("学习经验分享")
    set_run_font(r, size=10.5, bold=True, color=BLUE)

    p = doc.add_paragraph()
    p.paragraph_format.space_before = Pt(0)
    p.paragraph_format.space_after = Pt(10)
    p.paragraph_format.line_spacing = 1.08
    p.alignment = WD_ALIGN_PARAGRAPH.CENTER
    r = p.add_run(title)
    set_run_font(r, size=24, bold=True, color=INK)

    sub = doc.add_paragraph()
    sub.paragraph_format.space_before = Pt(0)
    sub.paragraph_format.space_after = Pt(22)
    sub.alignment = WD_ALIGN_PARAGRAPH.CENTER
    r = sub.add_run("少一点术语堆叠，多一点跟做路径；先看视频跑起来，再慢慢补理论。")
    set_run_font(r, size=11.5, color=MUTED)


def add_para(doc, text, style=None):
    p = doc.add_paragraph(style=style)
    p.paragraph_format.line_spacing = 1.333 if style is None else 1.2
    p.paragraph_format.space_after = Pt(8 if style is None else 6)
    r = p.add_run(text)
    set_run_font(r, size=11, color=INK)


def build():
    text = SOURCE.read_text(encoding="utf-8")
    lines = [line.rstrip() for line in text.splitlines()]
    doc = setup_doc()
    title_done = False
    for raw in lines:
        line = raw.strip()
        if not line:
            continue
        if line.startswith("# "):
            if not title_done:
                add_title(doc, line[2:].strip())
                title_done = True
            continue
        if line.startswith("## "):
            doc.add_heading(line[3:].strip(), level=1)
            continue
        if line.startswith("### "):
            doc.add_heading(line[4:].strip(), level=2)
            continue
        add_para(doc, line)

    doc.save(OUTPUT)
    print(OUTPUT)


if __name__ == "__main__":
    build()
