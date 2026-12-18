const fs = require("fs");

const target = process.argv[2];
const wanted = process.argv[3];
if (!target || !wanted) {
  throw new Error("Usage: node tools/print_plecs_cscript.js <model.plecs> <CScriptName>");
}

const text = fs.readFileSync(target, "utf8");

function blockRanges(source, header) {
  const ranges = [];
  let index = 0;
  while (true) {
    const start = source.indexOf(header, index);
    if (start < 0) break;
    let depth = 0;
    let inString = false;
    let escaped = false;
    let end = -1;
    for (let i = start; i < source.length; i++) {
      const ch = source[i];
      if (inString) {
        if (escaped) escaped = false;
        else if (ch === "\\") escaped = true;
        else if (ch === '"') inString = false;
        continue;
      }
      if (ch === '"') inString = true;
      else if (ch === "{") depth++;
      else if (ch === "}") {
        depth--;
        if (depth === 0) {
          end = i + 1;
          break;
        }
      }
    }
    ranges.push(source.slice(start, end));
    index = end;
  }
  return ranges;
}

function nameOf(block) {
  const match = block.match(/^\s+Name\s+(?:base64\s+)?"([^"]+)"/m);
  return match ? match[1] : "";
}

function decodePlecsQuoted(raw) {
  return [...raw.matchAll(/"((?:\\.|[^"\\])*)"/g)]
    .map((m) => m[1])
    .join("")
    .replace(/\\n/g, "\n")
    .replace(/\\r/g, "\r")
    .replace(/\\"/g, '"')
    .replace(/\\\\/g, "\\");
}

function parameterValue(block, variable) {
  for (const param of blockRanges(block, "      Parameter {")) {
    if (!param.includes(`Variable      "${variable}"`)) continue;
    const raw = param.slice(param.indexOf("Value"));
    const value = decodePlecsQuoted(raw);
    return /^\s*Value\s+base64\b/m.test(raw) ? Buffer.from(value, "base64").toString("utf8") : value;
  }
  return "";
}

const block = blockRanges(text, "    Component {").find((candidate) => nameOf(candidate) === wanted);
if (!block) throw new Error(`CScript ${wanted} not found`);

for (const key of ["Declarations", "StartFcn", "OutputFcn", "UpdateFcn"]) {
  const value = parameterValue(block, key);
  if (value) {
    console.log(`--- ${key} ---`);
    console.log(value);
  }
}
