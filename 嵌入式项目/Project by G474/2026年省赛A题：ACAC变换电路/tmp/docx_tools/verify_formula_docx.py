from pathlib import Path
from zipfile import ZipFile

from docx import Document
from lxml import etree


DOCX = Path(r"C:\Users\liaoliusheng\Desktop\B5-1组论文_公式大括号版.docx")
FORBIDDEN = (
    "G_QPR,h",
    "Vph,pk",
    "S_I=",
    "Pcond≈",
    "VDDA=VREFINT",
    "u_ca=−(u_ab+u_bc)",
)


with ZipFile(DOCX) as archive:
    bad_member = archive.testzip()
    document_xml = archive.read("word/document.xml")

etree.fromstring(document_xml)
document = Document(DOCX)
omml_count = len(document.element.xpath(".//*[local-name()='oMath']"))
ole_count = len(document.element.xpath(".//*[local-name()='OLEObject']"))
left_brace_count = len(
    document.element.xpath(
        ".//*[local-name()='begChr' and @*[local-name()='val']='{']"
    )
)
plain_text = "\n".join(paragraph.text for paragraph in document.paragraphs)
forbidden_hits = [pattern for pattern in FORBIDDEN if pattern in plain_text]
replacement_character_count = plain_text.count("\ufffd")

print(f"zip_error={bad_member}")
print(f"paragraphs={len(document.paragraphs)} tables={len(document.tables)}")
print(f"omml_count={omml_count} ole_count={ole_count}")
print(f"left_brace_count={left_brace_count}")
print(f"forbidden_hits={forbidden_hits}")
print(f"replacement_characters={replacement_character_count}")

assert bad_member is None
assert omml_count >= 11
assert left_brace_count >= 7
assert not forbidden_hits
assert replacement_character_count == 0
