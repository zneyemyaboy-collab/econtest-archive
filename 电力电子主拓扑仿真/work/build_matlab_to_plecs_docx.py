from pathlib import Path

from docx import Document
from docx.enum.text import WD_ALIGN_PARAGRAPH
from docx.oxml import OxmlElement
from docx.oxml.ns import qn
from docx.shared import Inches, Pt, RGBColor


ROOT = Path(r"C:\Users\liaoliusheng\Desktop\电力电子主拓扑仿真")
SOURCE = ROOT / "MATLAB到PLECS电力电子仿真学习经验.md"
OUTPUT = ROOT / "MATLAB到PLECS电力电子仿真学习经验.docx"
BLACK = RGBColor(0, 0, 0)
SONG = "SimSun"


def set_run_song_black(run, size=None, bold=None):
    run.font.name = SONG
    rpr = run._element.get_or_add_rPr()
    rfonts = rpr.rFonts
    if rfonts is None:
        rfonts = OxmlElement("w:rFonts")
        rpr.append(rfonts)
    for key in ("ascii", "hAnsi", "eastAsia", "cs"):
        rfonts.set(qn(f"w:{key}"), SONG)
    if size is not None:
        run.font.size = Pt(size)
    if bold is not None:
        run.bold = bold
    run.font.color.rgb = BLACK


def set_style_song_black(style, size, bold=False, before=0, after=0, line=1.25):
    style.font.name = SONG
    if style._element.rPr is None:
        style._element.get_or_add_rPr()
    rfonts = style._element.rPr.rFonts
    if rfonts is None:
        rfonts = OxmlElement("w:rFonts")
        style._element.rPr.append(rfonts)
    for key in ("ascii", "hAnsi", "eastAsia", "cs"):
        rfonts.set(qn(f"w:{key}"), SONG)
    style.font.size = Pt(size)
    style.font.color.rgb = BLACK
    style.font.bold = bold
    style.paragraph_format.space_before = Pt(before)
    style.paragraph_format.space_after = Pt(after)
    style.paragraph_format.line_spacing = line


def clear_header_footer(section):
    for part in (section.header, section.footer):
        for p in part.paragraphs:
            p.text = ""
            p.paragraph_format.space_before = Pt(0)
            p.paragraph_format.space_after = Pt(0)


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
    clear_header_footer(section)

    set_style_song_black(doc.styles["Normal"], 11, before=0, after=8, line=1.35)
    set_style_song_black(doc.styles["Heading 1"], 15, bold=True, before=18, after=8, line=1.25)
    set_style_song_black(doc.styles["Heading 2"], 13, bold=True, before=12, after=6, line=1.25)
    return doc


def add_title(doc, text):
    p = doc.add_paragraph()
    p.alignment = WD_ALIGN_PARAGRAPH.CENTER
    p.paragraph_format.space_before = Pt(18)
    p.paragraph_format.space_after = Pt(16)
    p.paragraph_format.line_spacing = 1.2
    run = p.add_run(text)
    set_run_song_black(run, size=18, bold=True)


def add_para(doc, text):
    p = doc.add_paragraph()
    p.paragraph_format.first_line_indent = Pt(22)
    p.paragraph_format.space_before = Pt(0)
    p.paragraph_format.space_after = Pt(8)
    p.paragraph_format.line_spacing = 1.35
    run = p.add_run(text)
    set_run_song_black(run, size=11, bold=False)


def build():
    doc = setup_doc()
    for raw in SOURCE.read_text(encoding="utf-8").splitlines():
        line = raw.strip()
        if not line:
            continue
        if line.startswith("# "):
            add_title(doc, line[2:].strip())
        elif line.startswith("## "):
            p = doc.add_heading(line[3:].strip(), level=1)
            for run in p.runs:
                set_run_song_black(run, size=15, bold=True)
        elif line.startswith("### "):
            p = doc.add_heading(line[4:].strip(), level=2)
            for run in p.runs:
                set_run_song_black(run, size=13, bold=True)
        else:
            add_para(doc, line)
    for section in doc.sections:
        clear_header_footer(section)
    doc.save(OUTPUT)
    print(OUTPUT)


if __name__ == "__main__":
    build()
