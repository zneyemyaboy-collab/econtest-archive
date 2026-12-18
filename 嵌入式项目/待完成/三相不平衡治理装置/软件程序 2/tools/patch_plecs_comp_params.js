const fs = require("fs");

const target = process.argv[2];
const kp = process.argv[3];
const kr = process.argv[4];
const iclim = process.argv[5];
if (!target || !kp || !kr || !iclim) {
  throw new Error("Usage: node tools/patch_plecs_comp_params.js <model.plecs> <Kp> <Kr> <IcLim>");
}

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
    for (let i = start; i < text.length; i++) {
      const ch = text[i];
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
    if (end < 0) throw new Error(`Unclosed block at ${start}`);
    ranges.push({ start, end, text: text.slice(start, end) });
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
    if (!param.text.includes(`Variable      "${variable}"`)) continue;
    const raw = param.text.slice(param.text.indexOf("Value"));
    const value = decodePlecsQuoted(raw);
    return /^\s*Value\s+base64\b/m.test(raw) ? Buffer.from(value, "base64").toString("utf8") : value;
  }
  return "";
}

function encodePlecsBase64Value(value) {
  const base64 = Buffer.from(value, "utf8").toString("base64");
  const chunks = base64.match(/.{1,76}/g) || [""];
  return chunks
    .map((chunk, index) => `${index === 0 ? "        Value         base64 " : ""}"${chunk}"`)
    .join("\n");
}

function setParameterValue(block, variable, value) {
  const params = blockRanges(block, "      Parameter {");
  const hit = params.find((param) => param.text.includes(`Variable      "${variable}"`));
  if (!hit) throw new Error(`Parameter ${variable} not found`);
  const valueStart = hit.text.indexOf("        Value");
  const showStart = hit.text.indexOf("        Show", valueStart);
  const nextParam = hit.text.slice(0, valueStart) + encodePlecsBase64Value(value) + "\n" + hit.text.slice(showStart);
  return block.slice(0, hit.start) + nextParam + block.slice(hit.end);
}

let text = fs.readFileSync(target, "utf8").replace(/\r\n/g, "\n");
const components = blockRanges(text, "    Component {");
const hit = components.find((block) => nameOf(block.text) === "Comp_Ctrl");
if (!hit) throw new Error("Comp_Ctrl not found");

let start = parameterValue(hit.text, "StartFcn");
let output = parameterValue(hit.text, "OutputFcn");

function replaceOne(source, regex, replacement, label) {
  let count = 0;
  const next = source.replace(regex, () => {
    count++;
    return replacement;
  });
  if (count !== 1) throw new Error(`${label}: expected one replacement, got ${count}`);
  return next;
}

start = replaceOne(start, /float Kp = [^;]+;/, `float Kp = ${kp}f;`, "Kp");
start = replaceOne(start, /float Kr = [^;]+;/, `float Kr = ${kr}f;`, "Kr");
output = replaceOne(output, /float ic_lim = [^;]+;/, `float ic_lim = ${iclim}f;`, "ic_lim");

let nextBlock = setParameterValue(hit.text, "StartFcn", start);
nextBlock = setParameterValue(nextBlock, "OutputFcn", output);
text = text.slice(0, hit.start) + nextBlock + text.slice(hit.end);
fs.writeFileSync(target, text, "utf8");
console.log(`Patched Comp_Ctrl Kp=${kp}, Kr=${kr}, IcLim=${iclim} in ${target}`);
