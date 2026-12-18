"""Python 3.9+. Check the archived snapshot, optionally restoring missing release files."""
import argparse,csv,hashlib,sys,zipfile
from pathlib import Path,PurePosixPath
root=Path(__file__).resolve().parent.parent
index=root/'索引'
def sha(path):
 h=hashlib.sha256()
 with path.open('rb') as f:
  for part in iter(lambda:f.read(1024*1024),b''):h.update(part)
 return h.hexdigest()
def safe(path):
 rel=PurePosixPath(path)
 if rel.is_absolute() or '..' in rel.parts or ':' in path or '\\' in path:raise ValueError(path)
 dst=(root/path).resolve()
 if not dst.is_relative_to(root) or dst==root:raise ValueError(path)
 return dst
def run():
 ap=argparse.ArgumentParser(description='校验本地归档。可从已下载的 ZIP 补回缺少的文件，不覆盖现有文件。')
 ap.add_argument('--assets',type=Path,help='存放 16 个发布附件的目录')
 ap.add_argument('--restore',action='store_true',help='从已校验的配套 ZIP 恢复缺少的文件')
 opts=ap.parse_args()
 if opts.restore and not opts.assets:ap.error('恢复时请使用 --assets 指定附件目录')
 with (index/'归档清单.csv').open(encoding='utf-8-sig',newline='') as f:
  files={r['相对路径']:r for r in csv.DictReader(f)}
 if opts.assets:
  for line in (index/'SHA256SUMS.txt').read_text(encoding='ascii').splitlines():
   expected,name=line.split('  ')
   asset=opts.assets/name
   if not asset.is_file() or sha(asset)!=expected:sys.exit('附件缺少或校验失败 '+name)
   if opts.restore and name.endswith('.zip'):
    with zipfile.ZipFile(asset) as z:
     for e in z.infolist():
      r=files[e.filename]
      if r['位置']!=name:sys.exit('附件路径不匹配 '+e.filename)
      dst=safe(e.filename)
      if dst.exists():continue
      data=z.read(e)
      if hashlib.sha256(data).hexdigest()!=r['SHA256']:sys.exit('解压校验失败 '+e.filename)
      dst.parent.mkdir(parents=True,exist_ok=True)
      with dst.open('xb') as w:w.write(data)
  print('16 个发布附件校验通过')
 total=bad=0
 for p,r in files.items():
  if r['位置']!='main' and not opts.restore:continue
  total+=1;f=safe(p)
  if not f.is_file() or f.stat().st_size!=int(r['字节']) or sha(f)!=r['SHA256']:
   bad+=1;print('缺失或内容不同',p)
 print('已核对',total,'个文件，异常',bad,'个')
 return 1 if bad else 0
if __name__=='__main__':sys.exit(run())
