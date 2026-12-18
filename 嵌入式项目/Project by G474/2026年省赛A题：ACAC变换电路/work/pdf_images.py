# -*- coding: utf-8 -*-
"""从 论文.pdf 中按流扫描提取内嵌图像（不依赖第三方 PDF 库）。"""
import re, zlib, os, io

src = r"论文.pdf"
outdir = os.path.join("work", "paper_imgs")
os.makedirs(outdir, exist_ok=True)
data = open(src, "rb").read()
print("pdf bytes:", len(data))

# 找到所有 obj 的起点
obj_positions = [(m.start(), int(m.group(1))) for m in re.finditer(rb"(\d+)\s+0\s+obj", data)]
print("objects:", len(obj_positions))

found = 0
for i, (pos, num) in enumerate(obj_positions):
    end = obj_positions[i + 1][0] if i + 1 < len(obj_positions) else len(data)
    chunk = data[pos:end]
    if b"/Image" not in chunk:
        continue
    s = chunk.find(b"stream")
    if s < 0:
        continue
    head = chunk[:s]
    # stream 起始：跳过 stream 后的 EOL
    p = s + len(b"stream")
    if chunk[p:p + 2] == b"\r\n":
        p += 2
    elif chunk[p:p + 1] in (b"\n", b"\r"):
        p += 1
    e = chunk.find(b"endstream", p)
    if e < 0:
        continue
    raw = chunk[p:e]

    def num_of(key):
        m = re.search(key.encode() + rb"\s+(\d+)", head)
        return int(m.group(1)) if m else None

    w, h = num_of("/Width"), num_of("/Height")
    bpc = num_of("/BitsPerComponent") or 8
    filt = re.search(rb"/Filter\s*/(\w+)", head)
    filt = filt.group(1).decode() if filt else "none"
    cs = re.search(rb"/ColorSpace\s*/(\w+)", head)
    cs = cs.group(1).decode() if cs else "?"
    if w is None or h is None:
        continue
    body = raw.rstrip(b"\r\n")
    if filt == "DCTDecode":
        fn = os.path.join(outdir, "img_%04d_obj%s.jpg" % (found, num))
        open(fn, "wb").write(body)
        print("JPG", fn, w, "x", h, len(body), cs)
        found += 1
    elif filt == "FlateDecode":
        try:
            dec = zlib.decompress(body)
        except Exception as ex:
            print("inflate fail obj", num, ex)
            continue
        try:
            from PIL import Image
            if cs == "DeviceRGB":
                im = Image.frombytes("RGB", (w, h), dec[:w * h * 3])
            elif cs == "DeviceGray":
                im = Image.frombytes("L", (w, h), dec[:w * h])
            elif cs == "DeviceCMYK":
                im = Image.frombytes("CMYK", (w, h), dec[:w * h * 4]).convert("RGB")
            else:
                print("skip colorspace", cs, "obj", num)
                continue
            fn = os.path.join(outdir, "img_%04d_obj%s.png" % (found, num))
            im.save(fn)
            print("PNG", fn, w, "x", h, cs)
            found += 1
        except Exception as ex:
            print("flate img fail obj", num, ex)
    else:
        print("skip filter", filt, "obj", num, w, "x", h, len(body))

print("extracted:", found)
