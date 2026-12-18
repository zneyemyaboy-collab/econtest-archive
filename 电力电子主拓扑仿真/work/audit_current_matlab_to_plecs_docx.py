from pathlib import Path
import sys
import zipfile
from xml.etree import ElementTree as ET

from docx import Document


DOCX = Path(sys.argv[1]) if len(sys.argv) > 1 else Path(
    r"C:\Users\liaoliusheng\Desktop\MATLAB到PLECS电力电子仿真学习经验.docx"
)
NS = {"w": "http://schemas.openxmlformats.org/wordprocessingml/2006/main"}

doc = Document(DOCX)
text = "\n".join(p.text for p in doc.paragraphs)

with zipfile.ZipFile(DOCX) as zf:
    names = zf.namelist()
    document_xml = zf.read("word/document.xml").decode("utf-8")
    header_footer_text = ""
    for name in names:
        if name.startswith("word/header") or name.startswith("word/footer"):
            root = ET.fromstring(zf.read(name))
            header_footer_text += "".join(t.text or "" for t in root.findall(".//w:t", NS))

root = ET.fromstring(document_xml)
non_black_colors = []
for color in root.findall(".//w:color", NS):
    val = color.attrib.get(f"{{{NS['w']}}}val", "")
    if val and val.lower() not in ("000000", "auto"):
        non_black_colors.append(val)

bad_fonts = []
for rf in root.findall(".//w:rFonts", NS):
    vals = {k.split("}")[-1]: v for k, v in rf.attrib.items()}
    for key in ("ascii", "hAnsi", "eastAsia", "cs"):
        val = vals.get(key)
        if val and val != "SimSun":
            bad_fonts.append((key, val))

list_like = []
for p in doc.paragraphs:
    stripped = p.text.strip()
    if stripped.startswith(("-", "*", "1.", "2.", "3.", "4.", "5.")):
        list_like.append(stripped)

print("exists", DOCX.exists())
print("bytes", DOCX.stat().st_size)
print("paragraphs", len(doc.paragraphs))
print("tables", len(doc.tables))
print("headings", sum(1 for p in doc.paragraphs if p.style.name.startswith("Heading")))
print("has_matlab_simulink", "MATLAB/Simulink" in text)
print("has_plecs", "PLECS" in text)
print("has_single_phase", "单相" in text)
print("has_three_phase", "三相" in text)
print("has_power_contest", "电源赛题" in text or "电赛" in text)
print("has_video_up", all(name in text for name in ("硬件光阴", "西瓜粥西瓜粥", "Sophon-One", "小老老师", "微电探索家", "放鹤科技", "_zgj")))
print("header_footer_empty", header_footer_text == "")
print("non_black_colors_count", len(non_black_colors), non_black_colors[:10])
print("bad_fonts_count", len(bad_fonts), bad_fonts[:10])
print("list_like_count", len(list_like), list_like[:5])
