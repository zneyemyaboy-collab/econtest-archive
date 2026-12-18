# -*- coding: utf-8 -*-
import io

p = r"work\make_report.py"
s = io.open(p, encoding="utf-8").read()
before = s
NB = "\u00a0"
s = s.replace("95.1 W", "95.1" + NB + "W")
s = s.replace("19.9 W", "19.9" + NB + "W")
io.open(p, "w", encoding="utf-8", newline="").write(s)
print("changed:", before != s)
