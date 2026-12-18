# -*- coding: utf-8 -*-
import docx
d = docx.Document(r"电力电子工程实训报告.docx")
print("tables:", len(d.tables))
for i, t in enumerate(d.tables):
    print(i, "rows=", len(t.rows), "cols=", len(t.columns), "|", " / ".join(c.text for c in t.rows[0].cells))
    for r in t.rows[1:]:
        print("    ", " | ".join(c.text for c in r.cells))
