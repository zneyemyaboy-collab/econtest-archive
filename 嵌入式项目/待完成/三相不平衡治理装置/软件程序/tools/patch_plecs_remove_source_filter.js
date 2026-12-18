const fs = require("fs");

const target = process.argv[2];
if (!target) {
  throw new Error("Usage: node tools/patch_plecs_remove_source_filter.js <model.plecs>");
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

function connectionTouches(block, names) {
  for (const name of names) {
    if (block.includes(`SrcComponent  "${name}"`) || block.includes(`DstComponent  "${name}"`)) {
      return true;
    }
  }
  return false;
}

function removeConnectionsTouching(text, names) {
  const blocks = blockRanges(text, "    Connection {").reverse();
  for (const block of blocks) {
    if (connectionTouches(block.text, names)) {
      text = text.slice(0, block.start) + text.slice(block.end);
    }
  }
  return text;
}

function replaceConnection(text, srcName, dstName, replacement) {
  const blocks = blockRanges(text, "    Connection {");
  const hit = blocks.find((block) => block.text.includes(`SrcComponent  "${srcName}"`) && block.text.includes(`DstComponent  "${dstName}"`));
  if (!hit) throw new Error(`Connection ${srcName} -> ${dstName} not found`);
  return text.slice(0, hit.start) + replacement + text.slice(hit.end);
}

let text = fs.readFileSync(target, "utf8").replace(/\r\n/g, "\n");

const filterNames = [
  "RsrcFiltA",
  "CsrcFiltA",
  "GND_SrcFiltA",
  "RsrcFiltB",
  "CsrcFiltB",
  "GND_SrcFiltB",
  "RsrcFiltC",
  "CsrcFiltC",
  "GND_SrcFiltC",
];

text = replaceConnection(
  text,
  "LsrcA",
  "Rga",
  `    Connection {
      Type          Wire
      SrcComponent  "LsrcA"
      SrcTerminal   2
      DstComponent  "Rga"
      DstTerminal   1
    }
`
);

text = replaceConnection(
  text,
  "LsrcB",
  "Rgb",
  `    Connection {
      Type          Wire
      SrcComponent  "LsrcB"
      SrcTerminal   2
      DstComponent  "Rgb"
      DstTerminal   1
    }
`
);

text = replaceConnection(
  text,
  "LsrcC",
  "Rgc",
  `    Connection {
      Type          Wire
      SrcComponent  "LsrcC"
      SrcTerminal   2
      DstComponent  "Rgc"
      DstTerminal   1
    }
`
);

text = removeConnectionsTouching(text, filterNames);
text = removeBlocksByNames(text, filterNames);

fs.writeFileSync(target, text, "utf8");
console.log(`Removed source filter branches from ${target}`);
