const fs = require("fs");

const target = process.argv[2];
if (!target) {
  throw new Error("Usage: node tools/inspect_plecs_structure.js <model.plecs>");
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
    if (end < 0) throw new Error(`Unclosed block at ${start}`);
    ranges.push({ start, end, text: source.slice(start, end) });
    index = end;
  }
  return ranges;
}

function nameOf(block) {
  const match = block.match(/^\s+Name\s+(?:base64\s+)?"([^"]+)"/m);
  return match ? match[1] : "";
}

const components = blockRanges(text, "    Component {");
const connections = blockRanges(text, "    Connection {");
const names = components.map((component) => nameOf(component.text)).filter(Boolean);
const nameSet = new Set(names);
const duplicateNames = [...new Set(names.filter((name, index) => names.indexOf(name) !== index))];
const missingReferences = [];

for (const connection of connections) {
  for (const key of ["SrcComponent", "DstComponent"]) {
    const regex = new RegExp(`^\\s+${key}\\s+"([^"\\n]+)"`, "gm");
    for (const match of connection.text.matchAll(regex)) {
      if (!nameSet.has(match[1])) {
        missingReferences.push({ key, name: match[1] });
      }
    }
  }
}

const required = [
  "MuxRms",
  "CMD_Meas",
  "DemuxMeas",
  "F_uaDiag",
  "F_iscDiag",
  "RsrcFiltA",
  "CsrcFiltA",
  "RsrcFiltB",
  "CsrcFiltB",
  "RsrcFiltC",
  "CsrcFiltC",
];

const parameters = {};
for (const match of text.matchAll(/\b(SrcKpV|SrcRdamp|Csrc_filter|Rsrc_filter_damp|Lsrc)\s*=\s*([^;\n]+);/g)) {
  parameters[match[1]] = match[2];
}

const braceBalance = [...text].reduce((acc, ch) => acc + (ch === "{" ? 1 : ch === "}" ? -1 : 0), 0);

console.log(
  JSON.stringify(
    {
      target,
      componentCount: components.length,
      connectionCount: connections.length,
      duplicateNames,
      missingReferences,
      requiredPresent: Object.fromEntries(required.map((name) => [name, nameSet.has(name)])),
      parameters,
      braceBalance,
    },
    null,
    2
  )
);
