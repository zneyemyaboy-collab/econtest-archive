from pathlib import Path
import zipfile
from xml.etree import ElementTree as ET

from docx import Document


ROOT = Path(r"C:\Users\liaoliusheng\Desktop\电力电子主拓扑仿真")
DOCX = ROOT / "MATLAB到PLECS电力电子仿真学习经验.docx"
NS = {"w": "http://schemas.openxmlformats.org/wordprocessingml/2006/main"}

doc = Document(DOCX)
text = "\n".join(p.text for p in doc.paragraphs)

with zipfile.ZipFile(DOCX) as zf:
    names = zf.namelist()
    styles_xml = zf.read("word/styles.xml").decode("utf-8")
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
    for key in ("ascii", "hAnsi", "eastAsia"):
        val = vals.get(key)
        if val and val != "SimSun":
            bad_fonts.append((key, val))

print("exists", DOCX.exists())
print("bytes", DOCX.stat().st_size)
print("paragraphs", len(doc.paragraphs))
print("tables", len(doc.tables))
print("headings", sum(1 for p in doc.paragraphs if p.style.name.startswith("Heading")))
print("has_matlab", "MATLAB/Simulink" in text and "硬件光阴" in text and "西瓜粥西瓜粥" in text and "Sophon-One" in text)
print("has_plecs", "PLECS" in text and "放鹤科技" in text and "_zgj" in text)
print("header_footer_empty", header_footer_text == "")
print("non_black_colors", non_black_colors[:10], "count", len(non_black_colors))
print("bad_fonts", bad_fonts[:10], "count", len(bad_fonts))
print("no_lists_or_tables", len(doc.tables) == 0 and all(not p.text.strip().startswith(("-", "1.", "2.", "3.")) for p in doc.paragraphs))
