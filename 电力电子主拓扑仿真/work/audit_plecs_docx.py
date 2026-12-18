from pathlib import Path
import re
import zipfile

from docx import Document


ROOT = Path(r"C:\Users\liaoliusheng\Desktop\电力电子主拓扑仿真")
DOCX = ROOT / "PLECS电赛电源类备赛经验文档_修订版.docx"

doc = Document(DOCX)
texts = "\n".join(p.text for p in doc.paragraphs)

required = [
    "基于 PLECS 的电力电子仿真备赛经验文档",
    "四阶段学习路线",
    "闭环控制经验",
    "2025 年单相有源电力滤波器",
    "高频避坑清单",
    "B 站视频学习路线",
    "放鹤科技",
    "_zgj",
    "达尔闻",
    "行动清单",
    "建模记录模板",
]

with zipfile.ZipFile(DOCX) as zf:
    document_xml = zf.read("word/document.xml").decode("utf-8")
    styles_xml = zf.read("word/styles.xml").decode("utf-8")

print("exists", DOCX.exists())
print("bytes", DOCX.stat().st_size)
print("paragraphs", len(doc.paragraphs))
print("tables", len(doc.tables))
print("table_rows", [len(t.rows) for t in doc.tables])
print("headings", sum(1 for p in doc.paragraphs if p.style.name.startswith("Heading")))
print("required_text", all(item in texts for item in required))
print("missing", [item for item in required if item not in texts])
print("placeholder_hits", bool(re.search(r"TODO|TBD|\[必填\]|placeholder", texts, re.I)))
print("has_letter_margins", all(x in document_xml for x in ['w:w=\"12240\"', 'w:h=\"15840\"', 'w:top=\"1440\"', 'w:left=\"1440\"']))
print("has_compact_styles", all(x in styles_xml for x in ['w:styleId=\"Heading1\"', 'w:styleId=\"Heading2\"', 'w:line=\"300\"']))
print("fixed_width_tables", document_xml.count('w:w=\"9360\"'))
