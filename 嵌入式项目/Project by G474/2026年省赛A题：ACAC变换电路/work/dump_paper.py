import docx
d = docx.Document(r"设计报告_2026电赛A题.docx")
out=[]
body = d.element.body
from docx.table import Table
from docx.text.paragraph import Paragraph
for child in body.iterchildren():
    tag = child.tag.split('}')[-1]
    if tag == 'p':
        p = Paragraph(child, d)
        t = p.text.strip()
        if t: out.append(t)
    elif tag == 'tbl':
        tb = Table(child, d)
        out.append("[[TABLE]]")
        for r in tb.rows:
            out.append(" | ".join(c.text.strip().replace("\n"," ") for c in r.cells))
        out.append("[[/TABLE]]")
txt="\n".join(out)
open("work/paper_text.txt","w",encoding="utf-8").write(txt)
print("chars=%d lines=%d" % (len(txt), len(out)))
