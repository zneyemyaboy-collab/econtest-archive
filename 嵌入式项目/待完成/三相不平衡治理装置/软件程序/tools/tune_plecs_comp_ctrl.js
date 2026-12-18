const fs = require("fs");

const target = process.argv[2];
if (!target) {
  throw new Error("Usage: node tools/tune_plecs_comp_ctrl.js <model.plecs> [Kp=...] [Kr=...] [IcLim=...] [Lsrc=...] [Csw_snub=...]");
}

const updates = {};
for (const arg of process.argv.slice(3)) {
  const [key, value] = arg.split("=");
  if (!key || value === undefined) throw new Error(`Bad assignment: ${arg}`);
  updates[key] = value;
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
  if (valueStart < 0 || showStart < 0) throw new Error(`Could not locate Value/Show for ${variable}`);
  const nextParam =
    hit.text.slice(0, valueStart) +
    encodePlecsBase64Value(value) +
    "\n" +
    hit.text.slice(showStart);
  return block.slice(0, hit.start) + nextParam + block.slice(hit.end);
}

function replaceBlockByName(text, name, transform) {
  const blocks = blockRanges(text, "    Component {");
  const hit = blocks.find((block) => nameOf(block.text) === name);
  if (!hit) throw new Error(`Component ${name} not found`);
  const next = transform(hit.text);
  return text.slice(0, hit.start) + next + text.slice(hit.end);
}

function replaceRequired(text, regex, replacement, label) {
  let count = 0;
  const next = text.replace(regex, (...args) => {
    count++;
    return typeof replacement === "function" ? replacement(...args) : replacement;
  });
  if (count !== 1) throw new Error(`${label}: expected one replacement, got ${count}`);
  return next;
}

let text = fs.readFileSync(target, "utf8").replace(/\r\n/g, "\n");

if (updates.Lsrc !== undefined) {
  text = replaceRequired(text, /Lsrc\s*=\s*[^;\n]+;/, `Lsrc = ${updates.Lsrc};`, "Lsrc");
}
if (updates.Csw_snub !== undefined) {
  text = replaceRequired(text, /Csw_snub\s*=\s*[^;\n]+;/, `Csw_snub = ${updates.Csw_snub};`, "Csw_snub");
}

text = replaceBlockByName(text, "Comp_Ctrl", (block) => {
  let start = parameterValue(block, "StartFcn");
  let output = parameterValue(block, "OutputFcn");

  if (updates.Kp !== undefined) {
    start = replaceRequired(start, /float Kp\s*=\s*[^;]+;/, `float Kp = ${updates.Kp}f;`, "Kp");
  }
  if (updates.Kr !== undefined) {
    start = replaceRequired(start, /float Kr\s*=\s*[^;]+;/, `float Kr = ${updates.Kr}f;`, "Kr");
  }
  if (updates.IcLim !== undefined) {
    output = replaceRequired(output, /float ic_lim\s*=\s*[^;]+;/, `float ic_lim = ${updates.IcLim}f;`, "IcLim");
  }

  block = setParameterValue(block, "StartFcn", start);
  block = setParameterValue(block, "OutputFcn", output);
  return block;
});

fs.writeFileSync(target, text, "utf8");
console.log(JSON.stringify({ target, updates }, null, 2));
