const fs = require("fs");

const target = process.argv[2];
if (!target) {
  throw new Error("Usage: node tools/patch_plecs_comp_ctrl_source_template.js <model.plecs>");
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
  const paramText = hit.text;
  const valueStart = paramText.indexOf("        Value");
  const showStart = paramText.indexOf("        Show", valueStart);
  if (valueStart < 0 || showStart < 0) throw new Error(`Could not locate Value/Show for ${variable}`);
  const newParam =
    paramText.slice(0, valueStart) +
    encodePlecsBase64Value(value) +
    "\n" +
    paramText.slice(showStart);
  return block.slice(0, hit.start) + newParam + block.slice(hit.end);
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

let text = fs.readFileSync(target, "utf8").replace(/\r\n/g, "\n");

if (text.includes('Name          "SrcTpl_A"')) {
  throw new Error("SrcTpl_A already exists; refusing to patch twice.");
}

text = replaceBlockByName(text, "MuxCtrl", (block) =>
  replaceOnce(block, 'Value         "13"', 'Value         "16"', "MuxCtrl width")
);

const templateComponents = `    Component {
      Type          SineGenerator
      Name          "SrcTpl_A"
      Show          off
      Position      [465, 1035]
      Direction     right
      Flipped       off
      LabelPosition south
      Parameter {
        Variable      "Amplitude"
        Value         "Vpk"
        Show          off
      }
      Parameter {
        Variable      "Bias"
        Value         "0"
        Show          off
      }
      Parameter {
        Variable      "Frequency"
        Value         "w0"
        Show          off
      }
      Parameter {
        Variable      "Phase"
        Value         "0"
        Show          off
      }
      Parameter {
        Variable      "Units"
        Value         "1"
        Show          off
      }
    }
    Component {
      Type          SineGenerator
      Name          "SrcTpl_B"
      Show          off
      Position      [465, 1070]
      Direction     right
      Flipped       off
      LabelPosition south
      Parameter {
        Variable      "Amplitude"
        Value         "Vpk"
        Show          off
      }
      Parameter {
        Variable      "Bias"
        Value         "0"
        Show          off
      }
      Parameter {
        Variable      "Frequency"
        Value         "w0"
        Show          off
      }
      Parameter {
        Variable      "Phase"
        Value         "-2*pi/3"
        Show          off
      }
      Parameter {
        Variable      "Units"
        Value         "1"
        Show          off
      }
    }
    Component {
      Type          SineGenerator
      Name          "SrcTpl_C"
      Show          off
      Position      [465, 1105]
      Direction     right
      Flipped       off
      LabelPosition south
      Parameter {
        Variable      "Amplitude"
        Value         "Vpk"
        Show          off
      }
      Parameter {
        Variable      "Bias"
        Value         "0"
        Show          off
      }
      Parameter {
        Variable      "Frequency"
        Value         "w0"
        Show          off
      }
      Parameter {
        Variable      "Phase"
        Value         "2*pi/3"
        Show          off
      }
      Parameter {
        Variable      "Units"
        Value         "1"
        Show          off
      }
    }
`;

text = replaceOnce(
  text,
  `    Component {
      Type          CScript
      Name          "Comp_Ctrl"`,
  templateComponents + `    Component {
      Type          CScript
      Name          "Comp_Ctrl"`,
  "insert source template generators"
);

const templateConnections = `    Connection {
      Type          Signal
      SrcComponent  "SrcTpl_A"
      SrcTerminal   1
      Points        [610, 1035; 610, 905]
      DstComponent  "MuxCtrl"
      DstTerminal   15
    }
    Connection {
      Type          Signal
      SrcComponent  "SrcTpl_B"
      SrcTerminal   1
      Points        [620, 1070; 620, 915]
      DstComponent  "MuxCtrl"
      DstTerminal   16
    }
    Connection {
      Type          Signal
      SrcComponent  "SrcTpl_C"
      SrcTerminal   1
      Points        [630, 1105; 630, 925]
      DstComponent  "MuxCtrl"
      DstTerminal   17
    }
`;

text = replaceOnce(
  text,
  `    Connection {
      Type          Signal
      SrcComponent  "MuxCtrl"
      SrcTerminal   1
      DstComponent  "Comp_Ctrl"
      DstTerminal   1
    }`,
  templateConnections + `    Connection {
      Type          Signal
      SrcComponent  "MuxCtrl"
      SrcTerminal   1
      DstComponent  "Comp_Ctrl"
      DstTerminal   1
    }`,
  "insert source template connections"
);

text = replaceBlockByName(text, "Comp_Ctrl", (block) => {
  let start = parameterValue(block, "StartFcn");
  let output = parameterValue(block, "OutputFcn");

  block = setPlainParameterValue(block, "NumInputs", "16");
  start = replaceOnce(start, "float Kp = 9.0f;", "float Kp = 3.0f;", "QPR Kp");
  start = replaceOnce(start, "float Kr = 600.0f;", "float Kr = 220.0f;", "QPR Kr");

  output = replaceOnce(
    output,
    "float Iref_amp = InputSignal(0,9);\nfloat Vbus = InputSignal(0,10);\nfloat enable = InputSignal(0,11);\nfloat Vpk_in = InputSignal(0,12);",
    "float Iref_amp = InputSignal(0,9);\nfloat Vbus = InputSignal(0,10);\nfloat enable = InputSignal(0,11);\nfloat Vpk_in = InputSignal(0,12);\nfloat uref_a = InputSignal(0,13);\nfloat uref_b = InputSignal(0,14);\nfloat uref_c = InputSignal(0,15);",
    "source template inputs"
  );

  output = replaceOnce(
    output,
    "float uc_c = 0.0f;\nfloat half = 1.0f;",
    "float uc_c = 0.0f;\nfloat ubase_a = 0.0f;\nfloat ubase_b = 0.0f;\nfloat ubase_c = 0.0f;\nfloat half = 1.0f;",
    "template state vars"
  );

  output = replaceOnce(
    output,
    "    isa_ref = g * ua;\n    isb_ref = g * ub;\n    isc_ref = g * uc;",
    "    ubase_a = uref_a;\n    ubase_b = uref_b;\n    ubase_c = uref_c;\n    if ((fabsf(ubase_a) + fabsf(ubase_b) + fabsf(ubase_c)) < 1.0f) {\n        ubase_a = ua;\n        ubase_b = ub;\n        ubase_c = uc;\n    }\n    isa_ref = g * ubase_a;\n    isb_ref = g * ubase_b;\n    isc_ref = g * ubase_c;",
    "source current references"
  );

  output = replaceOnce(
    output,
    "    ua_c = QPR_Update(&QPR_a, ica_ref, ica) + ua;\n    ub_c = QPR_Update(&QPR_b, icb_ref, icb) + ub;\n    uc_c = QPR_Update(&QPR_c, icc_ref, icc) + uc;",
    "    float ic_lim = 4.5f;\n    if (ica_ref >  ic_lim) ica_ref =  ic_lim;\n    if (ica_ref < -ic_lim) ica_ref = -ic_lim;\n    if (icb_ref >  ic_lim) icb_ref =  ic_lim;\n    if (icb_ref < -ic_lim) icb_ref = -ic_lim;\n    if (icc_ref >  ic_lim) icc_ref =  ic_lim;\n    if (icc_ref < -ic_lim) icc_ref = -ic_lim;\n\n    ua_c = QPR_Update(&QPR_a, ica_ref, ica) + ua;\n    ub_c = QPR_Update(&QPR_b, icb_ref, icb) + ub;\n    uc_c = QPR_Update(&QPR_c, icc_ref, icc) + uc;",
    "compensation current reference limit"
  );

  block = setParameterValue(block, "StartFcn", start);
  block = setParameterValue(block, "OutputFcn", output);
  return block;
});

fs.writeFileSync(target, text, "utf8");
console.log(`Patched Comp_Ctrl source templates in ${target}`);
