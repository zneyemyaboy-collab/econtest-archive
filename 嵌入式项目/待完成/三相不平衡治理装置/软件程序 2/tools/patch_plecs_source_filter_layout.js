const fs = require("fs");

const target = process.argv[2];
if (!target) {
  throw new Error("Usage: node tools/patch_plecs_source_filter_layout.js <model.plecs>");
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

function replaceBlockByName(text, name, transform) {
  const blocks = blockRanges(text, "    Component {");
  const hit = blocks.find((block) => nameOf(block.text) === name);
  if (!hit) throw new Error(`Component ${name} not found`);
  return text.slice(0, hit.start) + transform(hit.text) + text.slice(hit.end);
}

function setPositionDirection(block, position, direction) {
  let next = block.replace(/      Position      \[[^\]]+\]/, `      Position      [${position}]`);
  next = next.replace(/      Direction     \w+/, `      Direction     ${direction}`);
  return next;
}

function replaceOnce(text, oldText, newText, label) {
  const count = text.split(oldText).length - 1;
  if (count !== 1) throw new Error(`${label}: expected one match, found ${count}`);
  return text.replace(oldText, newText);
}

function replaceFirstOf(text, alternatives, newText, label) {
  const hits = alternatives
    .map((oldText) => ({ oldText, count: text.split(oldText).length - 1 }))
    .filter((item) => item.count > 0);
  if (hits.length !== 1 || hits[0].count !== 1) {
    throw new Error(`${label}: expected one matching alternative, got ${JSON.stringify(hits.map((h) => h.count))}`);
  }
  return text.replace(hits[0].oldText, newText);
}

let text = fs.readFileSync(target, "utf8").replace(/\r\n/g, "\n");

const placements = {
  RsrcFiltA: ["1220, 105", "right"],
  CsrcFiltA: ["1300, 105", "right"],
  GND_SrcFiltA: ["1380, 105", "left"],
  RsrcFiltB: ["1220, 225", "right"],
  CsrcFiltB: ["1300, 225", "right"],
  GND_SrcFiltB: ["1380, 225", "left"],
  RsrcFiltC: ["1220, 315", "right"],
  CsrcFiltC: ["1300, 315", "right"],
  GND_SrcFiltC: ["1380, 315", "left"],
};

for (const [name, [position, direction]] of Object.entries(placements)) {
  text = replaceBlockByName(text, name, (block) => setPositionDirection(block, position, direction));
}

text = replaceFirstOf(
  text,
  [
    `    Connection {
      Type          Wire
      SrcComponent  "LsrcA"
      SrcTerminal   2
      Points        [1500, 180]
      Branch {
        DstComponent  "Rga"
        DstTerminal   1
      }
      Branch {
        DstComponent  "RsrcFiltA"
        DstTerminal   1
      }
    }
`,
    `    Connection {
      Type          Wire
      SrcComponent  "LsrcA"
      SrcTerminal   2
      Points        [1500, 180]
      Branch {
        DstComponent  "Rga"
        DstTerminal   1
      }
      Branch {
        Points        [1500, 140]
        DstComponent  "RsrcFiltA"
        DstTerminal   1
      }
    }
`,
  ],
  `    Connection {
      Type          Wire
      SrcComponent  "LsrcA"
      SrcTerminal   2
      Points        [1500, 180]
      Branch {
        DstComponent  "Rga"
        DstTerminal   1
      }
      Branch {
        Points        [1500, 105; 1220, 105]
        DstComponent  "RsrcFiltA"
        DstTerminal   1
      }
    }
`,
  "route A source filter branch upward"
);

text = replaceFirstOf(
  text,
  [
    `    Connection {
      Type          Wire
      SrcComponent  "LsrcB"
      SrcTerminal   2
      Points        [1500, 255]
      Branch {
        DstComponent  "Rgb"
        DstTerminal   1
      }
      Branch {
        DstComponent  "RsrcFiltB"
        DstTerminal   1
      }
    }
`,
    `    Connection {
      Type          Wire
      SrcComponent  "LsrcB"
      SrcTerminal   2
      Points        [1500, 255]
      Branch {
        DstComponent  "Rgb"
        DstTerminal   1
      }
      Branch {
        Points        [1500, 225; 1220, 225]
        DstComponent  "RsrcFiltB"
        DstTerminal   1
      }
    }
`,
  ],
  `    Connection {
      Type          Wire
      SrcComponent  "LsrcB"
      SrcTerminal   2
      Points        [1500, 255]
      Branch {
        DstComponent  "Rgb"
        DstTerminal   1
      }
      Branch {
        Points        [1500, 225; 1220, 225]
        DstComponent  "RsrcFiltB"
        DstTerminal   1
      }
    }
`,
  "route B source filter branch upward"
);

text = replaceFirstOf(
  text,
  [
    `    Connection {
      Type          Wire
      SrcComponent  "LsrcC"
      SrcTerminal   2
      Points        [1500, 335]
      Branch {
        DstComponent  "Rgc"
        DstTerminal   1
      }
      Branch {
        DstComponent  "RsrcFiltC"
        DstTerminal   1
      }
    }
`,
    `    Connection {
      Type          Wire
      SrcComponent  "LsrcC"
      SrcTerminal   2
      Points        [1500, 335]
      Branch {
        DstComponent  "Rgc"
        DstTerminal   1
      }
      Branch {
        Points        [1500, 390]
        DstComponent  "RsrcFiltC"
        DstTerminal   1
      }
    }
`,
  ],
  `    Connection {
      Type          Wire
      SrcComponent  "LsrcC"
      SrcTerminal   2
      Points        [1500, 335]
      Branch {
        DstComponent  "Rgc"
        DstTerminal   1
      }
      Branch {
        Points        [1500, 315; 1220, 315]
        DstComponent  "RsrcFiltC"
        DstTerminal   1
      }
    }
`,
  "route C source filter branch downward"
);

fs.writeFileSync(target, text, "utf8");
console.log(`Repositioned source filter layout in ${target}`);
