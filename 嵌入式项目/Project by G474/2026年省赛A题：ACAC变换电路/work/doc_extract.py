import struct, sys, io
p = r"C:\Users\liaoliusheng\Downloads\电力电子工程实训报告（模板）.doc"
data = open(p,'rb').read()
assert data[:8] == bytes.fromhex('D0CF11E0A1B11AE1')
ssz = 1 << struct.unpack_from('<H', data, 30)[0]
msz = 1 << struct.unpack_from('<H', data, 32)[0]
nfat = struct.unpack_from('<I', data, 44)[0]
dirs = struct.unpack_from('<I', data, 48)[0]
cutoff = struct.unpack_from('<I', data, 56)[0]
minifat_start = struct.unpack_from('<I', data, 60)[0]
difat = [struct.unpack_from('<I', data, 76+4*i)[0] for i in range(109)]
def sect(n): 
    off = 512 + n*ssz
    return data[off:off+ssz]
# build FAT
fat = []
for s in difat[:nfat]:
    if s >= 0xFFFFFFFA: break
    b = sect(s)
    fat += list(struct.unpack_from('<%dI'%(ssz//4), b, 0))
def chain(start):
    out=[]; s=start
    while s < 0xFFFFFFFA and len(out) < 200000:
        out.append(s); s = fat[s] if s < len(fat) else 0xFFFFFFFE
    return out
def read_stream(start, size):
    buf = b''.join(sect(s) for s in chain(start))
    return buf[:size]
# directory
db = b''.join(sect(s) for s in chain(dirs))
ents = {}
for i in range(len(db)//128):
    e = db[i*128:(i+1)*128]
    nlen = struct.unpack_from('<H', e, 64)[0]
    if nlen < 2: continue
    name = e[:nlen-2].decode('utf-16-le', 'ignore')
    typ = e[66]; start = struct.unpack_from('<I', e, 116)[0]
    size = struct.unpack_from('<I', e, 120)[0]
    ents[name] = (typ, start, size)
print("streams:", {k:(v[0],v[2]) for k,v in ents.items()})
# mini FAT
mf_b = b''.join(sect(s) for s in chain(minifat_start)) if minifat_start < 0xFFFFFFFA else b''
minifat = list(struct.unpack_from('<%dI'%(len(mf_b)//4), mf_b, 0)) if mf_b else []
ministream_start = ents.get('Root Entry')
root_b = b''.join(sect(s) for s in chain(ministream_start[1])) if ministream_start else b''
def read_any(name):
    typ, start, size = ents[name]
    if size < cutoff and name != 'Root Entry':
        out=b''; s=start
        while s < 0xFFFFFFFA:
            out += root_b[s*msz:(s+1)*msz]; s = minifat[s] if s < len(minifat) else 0xFFFFFFFE
        return out[:size]
    return read_stream(start, size)
wd = read_any('WordDocument')
flags = struct.unpack_from('<H', wd, 0x0A)[0]
tbl_name = '1Table' if (flags & 0x0200) else '0Table'
tbl = read_any(tbl_name)
print("nFib=%d flags=0x%04X table=%s len(wd)=%d len(tbl)=%d" % (struct.unpack_from('<H',wd,2)[0], flags, tbl_name, len(wd), len(tbl)))
fcClx, lcbClx = struct.unpack_from('<II', wd, 0x01A2)
print("fcClx=%d lcbClx=%d" % (fcClx, lcbClx))
clx = tbl[fcClx:fcClx+lcbClx]
# skip Prc entries
i = 0
while i < len(clx) and clx[i] == 1:
    cb = struct.unpack_from('<h', clx, i+1)[0]; i += 3 + cb
assert clx[i] == 2, "no Pcdt at %d (%02X)" % (i, clx[i])
lcb = struct.unpack_from('<I', clx, i+1)[0]
plc = clx[i+5:i+5+lcb]
n = (len(plc)-4)//12
cps = list(struct.unpack_from('<%dI'%(n+1), plc, 0))
texts = []
for k in range(n):
    off = 4*(n+1) + 8*k
    fc = struct.unpack_from('<I', plc, off+2)[0]
    comp = (fc & 0x40000000) != 0
    fc = fc & 0x3FFFFFFF
    nch = cps[k+1]-cps[k]
    if comp:
        raw = wd[fc//2: fc//2+nch]
        texts.append(raw.decode('cp936','replace'))
    else:
        raw = wd[fc: fc+2*nch]
        texts.append(raw.decode('utf-16-le','replace'))
full = ''.join(texts)
open(r"C:\Users\liaoliusheng\Desktop\嵌入式项目\Project by G474\2026年省赛A题：ACAC变换电路\work\template_raw.txt","w",encoding="utf-8").write(full)
print("chars=%d pieces=%d" % (len(full), n))
print("---- first 1500 chars ----")
print(full[:1500])
