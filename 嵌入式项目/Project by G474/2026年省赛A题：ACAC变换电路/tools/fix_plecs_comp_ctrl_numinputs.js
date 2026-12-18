const fs = require("fs");

const target = process.argv[2];
if (!target) {
  throw new Error("Usage: node tools/fix_plecs_comp_ctrl_numinputs.js <model.plecs>");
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

function replaceCompCtrlNumInputs(block) {
  const params = blockRanges(block, "      Parameter {");
  const hit = params.find((param) => param.text.includes('Variable      "NumInputs"'));
  if (!hit) throw new Error("Comp_Ctrl NumInputs parameter not found");
  const nextParam = hit.text.replace('Value         "13"', 'Value         "16"');
  if (nextParam === hit.text) {
    if (hit.text.includes('Value         "16"')) return block;
    throw new Error("Comp_Ctrl NumInputs is neither 13 nor 16");
  }
  return block.slice(0, hit.start) + nextParam + block.slice(hit.end);
}

let text = fs.readFileSync(target, "utf8").replace(/\r\n/g, "\n");
const blocks = blockRanges(text, "    Component {");
const hit = blocks.find((block) => nameOf(block.text) === "Comp_Ctrl");
if (!hit) throw new Error("Comp_Ctrl component not found");

const nextBlock = replaceCompCtrlNumInputs(hit.text);
text = text.slice(0, hit.start) + nextBlock + text.slice(hit.end);
fs.writeFileSync(target, text, "utf8");
console.log(`Comp_Ctrl NumInputs is 16 in ${target}`);
