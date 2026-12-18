const fs = require("fs");

const target = process.argv[2];
if (!target) {
  throw new Error("Usage: node tools/patch_plecs_remove_wave_diag.js <model.plecs>");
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
  const nextParam = hit.text.slice(0, valueStart) + encodePlecsBase64Value(value) + "\n" + hit.text.slice(showStart);
  return block.slice(0, hit.start) + nextParam + block.slice(hit.end);
}

function setPlainParameterValue(block, variable, value) {
  const params = blockRanges(block, "      Parameter {");
  const hit = params.find((param) => param.text.includes(`Variable      "${variable}"`));
  if (!hit) throw new Error(`Parameter ${variable} not found`);
  const next = hit.text.replace(/        Value\s+(?:base64\s+)?"[^"]+"/, `        Value         "${value}"`);
  if (next === hit.text) throw new Error(`Could not update plain Value for ${variable}`);
  return block.slice(0, hit.start) + next + block.slice(hit.end);
}

function replaceBlockByName(text, name, transform) {
  const blocks = blockRanges(text, "    Component {");
  const hit = blocks.find((block) => nameOf(block.text) === name);
  if (!hit) throw new Error(`Component ${name} not found`);
  return text.slice(0, hit.start) + transform(hit.text) + text.slice(hit.end);
}

function removeBlocksByNames(text, names) {
  const remove = new Set(names);
  const blocks = blockRanges(text, "    Component {").reverse();
  for (const block of blocks) {
    if (remove.has(nameOf(block.text))) {
      text = text.slice(0, block.start) + text.slice(block.end);
    }
  }
  return text;
}

function removeConnectionsTouching(text, names) {
  const blocks = blockRanges(text, "    Connection {").reverse();
  for (const block of blocks) {
    if (names.some((name) => block.text.includes(`SrcComponent  "${name}"`) || block.text.includes(`DstComponent  "${name}"`))) {
      text = text.slice(0, block.start) + text.slice(block.end);
    }
  }
  return text;
}

let text = fs.readFileSync(target, "utf8").replace(/\r\n/g, "\n");

const diagNames = ["F_uaDiag", "F_ubDiag", "F_ucDiag", "F_isaDiag", "F_isbDiag", "F_iscDiag"];
text = removeConnectionsTouching(text, diagNames);
text = removeBlocksByNames(text, diagNames);

for (const name of ["MuxRms", "CMD_Meas", "DemuxMeas"]) {
  text = replaceBlockByName(text, name, (block) => setPlainParameterValue(block, "Width", "9"));
}

text = replaceBlockByName(text, "RefAmp_Unbalance", (block) => {
  block = setPlainParameterValue(block, "NumInputs", "9");
  block = setPlainParameterValue(block, "NumOutputs", "9");
  let output = parameterValue(block, "OutputFcn");
  output = output.replace(/float ua_inst[\s\S]*?float isc_inst = InputSignal\(0,14\);\n\n/, "");
  output = output.replace(/\nOutputSignal\(0,9\)[\s\S]*?OutputSignal\(0,14\) = isc_inst;/, "");
  return setParameterValue(block, "OutputFcn", output);
});

fs.writeFileSync(target, text, "utf8");
console.log(`Removed wave diagnostics from ${target}`);
