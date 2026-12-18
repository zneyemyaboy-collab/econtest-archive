# -*- coding: utf-8 -*-
"""在报告 docx 里搜桥臂/驱动/接线相关的文字，定位 E/A 与实物桥臂的对应关系。"""
import re, sys, zipfile

KEYS = ['桥臂', '驱动', '接线', '端子', 'Q1', 'Q2', 'Q3', 'Q4', 'E1', 'A1',
        '上管', '下管', '排线', 'PC8', 'PC9', 'PA8', 'PA9', 'HRTIM']

def dump_docx(path):
    with zipfile.ZipFile(path) as z:
        xml = z.read('word/document.xml').decode('utf-8', 'ignore')
    # 段落级切分，保留段落边界
    paras = re.split(r'</w:p>', xml)
    out = []
    for p in paras:
        txt = re.sub(r'<[^>]+>', '', p)
        txt = txt.replace('&amp;', '&').replace('&lt;', '<').replace('&gt;', '>')
        txt = txt.strip()
        if txt:
            out.append(txt)
    return out

for path in sys.argv[1:]:
    print('=' * 20, path)
    for i, p in enumerate(dump_docx(path)):
        if any(k in p for k in KEYS):
            print('[%d] %s' % (i, p[:400]))
