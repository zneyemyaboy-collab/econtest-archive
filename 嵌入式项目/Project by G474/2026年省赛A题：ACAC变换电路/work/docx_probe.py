import docx
d = docx.Document(r"设计报告_2026电赛A题.docx")
n=0
for q in d.paragraphs:
    t=q.text.strip()
    if not t: continue
    st = q.style.name if q.style is not None else "None"
    print("[%s] %s" % (st, t[:120]))
    n+=1
print("---- tables ----")
for i,tb in enumerate(d.tables):
    print("table %d: rows=%d cols=%d | first row: %s" % (i, len(tb.rows), len(tb.columns), " | ".join(c.text.strip()[:20] for c in tb.rows[0].cells)))
