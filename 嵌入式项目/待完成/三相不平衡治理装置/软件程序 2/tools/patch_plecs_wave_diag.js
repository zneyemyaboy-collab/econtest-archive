const fs = require("fs");

const target = process.argv[2];
if (!target) {
  throw new Error("Usage: node tools/patch_plecs_wave_diag.js <model.plecs>");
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

function fromBlock(name, tag, x, y) {
  return `    Component {
      Type          From
      Name          "${name}"
      Show          off
      Position      [${x}, ${y}]
      Direction     right
      Flipped       off
      LabelPosition west
      Parameter {
        Variable      "Tag"
        Value         "${tag}"
        Show          off
      }
      Parameter {
        Variable      "Visibility"
        Value         "1"
        Show          off
      }
    }
`;
}

let text = fs.readFileSync(target, "utf8").replace(/\r\n/g, "\n");
if (text.includes('Name          "F_uaDiag"')) {
  throw new Error("Wave diagnostics already exist; refusing to patch twice.");
}

for (const name of ["MuxRms", "CMD_Meas", "DemuxMeas"]) {
  text = replaceBlockByName(text, name, (block) => setPlainParameterValue(block, "Width", "15"));
}

text = replaceBlockByName(text, "RefAmp_Unbalance", (block) => {
  block = setPlainParameterValue(block, "NumInputs", "15");
  block = setPlainParameterValue(block, "NumOutputs", "15");
  let output = parameterValue(block, "OutputFcn");
  output = output.replace(
    'float rUc = InputSignal(0,8);\n\n// 用三相负载电流 RMS 平均值估算平衡电源电流峰值参考。',
    'float rUc = InputSignal(0,8);\nfloat ua_inst = InputSignal(0,9);\nfloat ub_inst = InputSignal(0,10);\nfloat uc_inst = InputSignal(0,11);\nfloat isa_inst = InputSignal(0,12);\nfloat isb_inst = InputSignal(0,13);\nfloat isc_inst = InputSignal(0,14);\n\n// 用三相负载电流 RMS 平均值估算平衡电源电流峰值参考。'
  );
  output = output.replace(
    "OutputSignal(0,8) = P_total;",
    [
      "OutputSignal(0,8) = P_total;",
      "OutputSignal(0,9) = ua_inst;",
      "OutputSignal(0,10) = ub_inst;",
      "OutputSignal(0,11) = uc_inst;",
      "OutputSignal(0,12) = isa_inst;",
      "OutputSignal(0,13) = isb_inst;",
      "OutputSignal(0,14) = isc_inst;",
    ].join("\n")
  );
  if (!output.includes("ua_inst") || !output.includes("OutputSignal(0,14)")) {
    throw new Error("Could not update RefAmp_Unbalance OutputFcn");
  }
  return setParameterValue(block, "OutputFcn", output);
});

const diagComponents =
  fromBlock("F_uaDiag", "ua", 1470, 1050) +
  fromBlock("F_ubDiag", "ub", 1470, 1075) +
  fromBlock("F_ucDiag", "uc", 1470, 1100) +
  fromBlock("F_isaDiag", "isa", 1470, 1125) +
  fromBlock("F_isbDiag", "isb", 1470, 1150) +
  fromBlock("F_iscDiag", "isc", 1470, 1175);

text = replaceOnce(
  text,
  `    Component {
      Type          CScript
      Name          "RefAmp_Unbalance"`,
  diagComponents + `    Component {
      Type          CScript
      Name          "RefAmp_Unbalance"`,
  "insert diagnostic From blocks"
);

const diagConnections = `    Connection {
      Type          Signal
      SrcComponent  "F_uaDiag"
      SrcTerminal   1
      DstComponent  "MuxRms"
      DstTerminal   11
    }
    Connection {
      Type          Signal
      SrcComponent  "F_ubDiag"
      SrcTerminal   1
      DstComponent  "MuxRms"
      DstTerminal   12
    }
    Connection {
      Type          Signal
      SrcComponent  "F_ucDiag"
      SrcTerminal   1
      DstComponent  "MuxRms"
      DstTerminal   13
    }
    Connection {
      Type          Signal
      SrcComponent  "F_isaDiag"
      SrcTerminal   1
      DstComponent  "MuxRms"
      DstTerminal   14
    }
    Connection {
      Type          Signal
      SrcComponent  "F_isbDiag"
      SrcTerminal   1
      DstComponent  "MuxRms"
      DstTerminal   15
    }
    Connection {
      Type          Signal
      SrcComponent  "F_iscDiag"
      SrcTerminal   1
      DstComponent  "MuxRms"
      DstTerminal   16
    }
`;

text = replaceOnce(
  text,
  `    Connection {
      Type          Signal
      SrcComponent  "MuxRms"
      SrcTerminal   1
      DstComponent  "RefAmp_Unbalance"
      DstTerminal   1
    }
`,
  diagConnections + `    Connection {
      Type          Signal
      SrcComponent  "MuxRms"
      SrcTerminal   1
      DstComponent  "RefAmp_Unbalance"
      DstTerminal   1
    }
`,
  "insert diagnostic MuxRms connections"
);

fs.writeFileSync(target, text, "utf8");
console.log(`Patched wave diagnostics into ${target}`);
