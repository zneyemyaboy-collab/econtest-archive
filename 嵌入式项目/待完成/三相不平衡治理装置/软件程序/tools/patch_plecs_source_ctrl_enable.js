const fs = require("fs");

const target = process.argv[2];
if (!target) {
  throw new Error("Usage: node tools/patch_plecs_source_ctrl_enable.js <model.plecs>");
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
  const next = transform(hit.text);
  return text.slice(0, hit.start) + next + text.slice(hit.end);
}

function replaceOnce(text, oldText, newText, label) {
  const count = text.split(oldText).length - 1;
  if (count !== 1) throw new Error(`${label}: expected one match, found ${count}`);
  return text.replace(oldText, newText);
}

function replaceRequired(text, regex, replacement, label) {
  let count = 0;
  const next = text.replace(regex, () => {
    count++;
    return replacement;
  });
  if (count !== 1) throw new Error(`${label}: expected one replacement, got ${count}`);
  return next;
}

let text = fs.readFileSync(target, "utf8").replace(/\r\n/g, "\n");

text = replaceRequired(text, /Lsrc\s*=\s*[^;\n]+;/, "Lsrc = 0.0045;", "Lsrc");
text = replaceRequired(text, /SrcKpV\s*=\s*[^;\n]+;/, "SrcKpV = -0.02;", "SrcKpV");
text = replaceRequired(text, /SrcRdamp\s*=\s*[^;\n]+;/, "SrcRdamp = 3.0;", "SrcRdamp");

text = replaceBlockByName(text, "MuxSrcCtrl", (block) =>
  setPlainParameterValue(block, "Width", "13")
);

text = replaceBlockByName(text, "Src_Volt_Ctrl", (block) => {
  block = setPlainParameterValue(block, "NumInputs", "13");
  let output = parameterValue(block, "OutputFcn");
  output = replaceOnce(
    output,
    "float rdamp = InputSignal(0,11);\n\nif (vhalf < 1.0f) vhalf = 37.5f;",
    "float rdamp = InputSignal(0,11);\nfloat enable = InputSignal(0,12);\n\nif (enable < 0.5f) {\n    kp = 0.0f;\n    rdamp = 0.0f;\n}\nif (vhalf < 1.0f) vhalf = 37.5f;",
    "gate source damping by CompEnable"
  );
  block = setParameterValue(block, "OutputFcn", output);
  return block;
});

const compEnableFrom = `    Component {
      Type          From
      Name          "F_CompEnableSrc"
      Show          off
      Position      [2080, 1525]
      Direction     right
      Flipped       off
      LabelPosition west
      Parameter {
        Variable      "Tag"
        Value         "CompEn"
        Show          off
      }
      Parameter {
        Variable      "Visibility"
        Value         "1"
        Show          off
      }
    }
`;

text = replaceOnce(
  text,
  `    Component {
      Type          SignalMux
      Name          "MuxSrcCtrl"`,
  compEnableFrom + `    Component {
      Type          SignalMux
      Name          "MuxSrcCtrl"`,
  "insert CompEnable From for source controller"
);

text = replaceOnce(
  text,
  `    Connection {
      Type          Signal
      SrcComponent  "Const_SrcRdamp"
      SrcTerminal   1
      DstComponent  "MuxSrcCtrl"
      DstTerminal   13
    }
    Connection {
      Type          Signal
      SrcComponent  "MuxSrcCtrl"`,
  `    Connection {
      Type          Signal
      SrcComponent  "Const_SrcRdamp"
      SrcTerminal   1
      DstComponent  "MuxSrcCtrl"
      DstTerminal   13
    }
    Connection {
      Type          Signal
      SrcComponent  "F_CompEnableSrc"
      SrcTerminal   1
      DstComponent  "MuxSrcCtrl"
      DstTerminal   14
    }
    Connection {
      Type          Signal
      SrcComponent  "MuxSrcCtrl"`,
  "connect CompEnable to source controller"
);

fs.writeFileSync(target, text, "utf8");
console.log(`Patched source controller CompEnable gating in ${target}`);
