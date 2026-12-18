const fs=require('fs');
const p=process.argv[2];
const s=fs.readFileSync(p,'utf8');
function blocks(header){let out=[],idx=0;while(true){let st=s.indexOf(header,idx);if(st<0)break;let d=0,ins=false,esc=false,end=-1;for(let i=st;i<s.length;i++){let ch=s[i];if(ins){if(esc)esc=false;else if(ch==='\\')esc=true;else if(ch==='"')ins=false;continue;}if(ch==='"')ins=true;else if(ch==='{')d++;else if(ch==='}'){d--;if(d===0){end=i+1;break;}}}out.push(s.slice(st,end));idx=end;}return out;}
let rows=[];
for(const b of blocks('    Component {')){let name=(b.match(/^\s+Name\s+(?:base64\s+)?"([^"]+)"/m)||[])[1];let type=(b.match(/^\s+Type\s+([^\s]+)/m)||[])[1];let pos=(b.match(/^\s+Position\s+\[([^\]]+)\]/m)||[])[1];let dir=(b.match(/^\s+Direction\s+(\w+)/m)||[])[1];if(!name||!pos)continue;let [x,y]=pos.split(',').map(v=>parseFloat(v.trim()));if(x>=1050&&x<=1800&&y>=80&&y<=470)rows.push({name,type,x,y,dir});}
rows.sort((a,b)=>a.y-b.y||a.x-b.x);
for(const r of rows) console.log(`${String(r.y).padStart(5)} ${String(r.x).padStart(5)} ${r.type.padEnd(18)} ${r.name.padEnd(18)} ${r.dir}`);
