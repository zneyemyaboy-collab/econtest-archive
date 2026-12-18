const fs = require("fs");

const target = process.argv[2];
if (!target) throw new Error("Usage: node extract_cscripts.js <model.plecs>");

function blockRanges(text, header) {
  const ranges = [];
  let index = 0;
  while (true) {
    const start = text.indexOf(header, index);
    if (start < 0) break;
    let depth = 0;
    let inString = false;
    let escaped = false;
    let end = -1;
    for (let i = start; i < text.length; i += 1) {
      const ch = text[i];
      if (inString) {
        if (escaped) escaped = false;
        else if (ch === "\\") escaped = true;
        else if (ch === "\"") inString = false;
      } else if (ch === "\"") inString = true;
      else if (ch === "{") depth += 1;
      else if (ch === "}") {
        depth -= 1;
        if (depth === 0) {
          end = i + 1;
          break;
        }
      }
    }
    if (end < 0) throw new Error(`Unclosed block at ${start}`);
    ranges.push(text.slice(start, end));
    index = end;
  }
  return ranges;
}

function decodeGroup(raw) {
  return [...raw.matchAll(/"((?:\\.|[^"\\])*)"/g)]
    .map((match) => match[1])
    .join("")
    .replace(/\\n/g, "\n")
    .replace(/\\r/g, "\r")
    .replace(/\\t/g, "\t")
    .replace(/\\"/g, "\"")
    .replace(/\\\\/g, "\\");
}

function field(block, variable) {
  const params = blockRanges(block, "      Parameter {");
  for (const param of params) {
    if (!param.includes(`Variable      "${variable}"`)) continue;
    const match = param.match(/^\s+Value\s+(base64\s+)?/m);
    if (!match) return "";
    const raw = decodeGroup(param.slice(match.index + match[0].length));
    return match[1] ? Buffer.from(raw, "base64").toString("utf8") : raw;
  }
  return "";
}

const text = fs.readFileSync(target, "utf8");
for (const block of blockRanges(text, "    Component {").filter((item) => /Type\s+CScript/.test(item))) {
  const name = field(block, "Name") || block.match(/^\s+Name\s+"([^"]+)"/m)?.[1] || "unnamed";
  console.log(`===== ${name} =====`);
  for (const key of ["Declarations", "StartFcn", "OutputFcn"]) {
    console.log(`--- ${key} ---`);
    console.log(field(block, key));
  }
}
