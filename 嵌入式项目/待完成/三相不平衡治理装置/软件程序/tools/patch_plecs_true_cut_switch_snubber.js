const fs = require("fs");

const target =
  process.argv[2] ||
  "C:\\Users\\liaoliusheng\\Desktop\\电力电子主拓扑仿真\\三相不平衡治理装置_75V三线逆变源.plecs";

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

function removeComponentByName(text, name) {
  const blocks = blockRanges(text, "    Component {");
  const hit = blocks.find((block) => nameOf(block.text) === name);
  if (!hit) return text;
  return text.slice(0, hit.start) + text.slice(hit.end);
}

function replaceOnce(text, oldText, newText, label) {
  const count = text.split(oldText).length - 1;
  if (count !== 1) throw new Error(`${label}: expected one match, found ${count}`);
  return text.replace(oldText, newText);
}

let text = fs.readFileSync(target, "utf8").replace(/\r\n/g, "\n");

for (const name of ["CsrcFiltA", "CsrcFiltB", "CsrcFiltC"]) {
  text = removeComponentByName(text, name);
}
text = text.replace("Csrc_filter = 4.7e-6;\\n", "");
text = text.replace(/Lsrc = [^;]+;\\n/, "Lsrc = 1e-3;\\n");

if (text.includes('Name          "CsnubS2"')) {
  throw new Error("CsnubS2 already exists; refusing to patch twice.");
}

text = replaceOnce(
  text,
  "Rsrc_sw = 0.02;\\n",
  "Rsrc_sw = 0.02;\\nCsw_snub = 100e-9;\\n",
  "insert Csw_snub init"
);

const snubberComponents = `    Component {
      Type          Capacitor
      Name          "CsnubS2"
      Show          on
      Position      [1170, 380]
      Direction     down
      Flipped       off
      LabelPosition west
      Parameter {
        Variable      "C"
        Value         "Csw_snub"
        Show          off
      }
      Parameter {
        Variable      "v_init"
        Value         "0"
        Show          off
      }
    }
    Component {
      Type          Capacitor
      Name          "CsnubS3"
      Show          on
      Position      [1340, 375]
      Direction     down
      Flipped       off
      LabelPosition east
      Parameter {
        Variable      "C"
        Value         "Csw_snub"
        Show          off
      }
      Parameter {
        Variable      "v_init"
        Value         "0"
        Show          off
      }
    }
`;

text = replaceOnce(
  text,
  `    Component {
      Type          Step
      Name          "Step_BC_Load"`,
  snubberComponents + `    Component {
      Type          Step
      Name          "Step_BC_Load"`,
  "insert switch snubber capacitors"
);

text = text.replace(`        Branch {
          Points        [1090, 180; 1090, 220]
          DstComponent  "CsrcFiltA"
          DstTerminal   1
        }
`, "");

text = replaceOnce(
  text,
  `        Branch {
          DstComponent  "is_b"
          DstTerminal   2
        }
        Branch {
          Points        [1170, 255; 1170, 300]
          DstComponent  "CsrcFiltB"
          DstTerminal   1
        }`,
  `        Branch {
          DstComponent  "is_b"
          DstTerminal   2
        }
        Branch {
          Points        [1170, 255; 1170, 350]
          DstComponent  "CsnubS2"
          DstTerminal   1
        }`,
  "B phase replace filter top with snubber top"
);

text = replaceOnce(
  text,
  `        Branch {
          DstComponent  "is_c"
          DstTerminal   2
        }
        Branch {
          Points        [1340, 335; 1340, 380]
          DstComponent  "CsrcFiltC"
          DstTerminal   1
        }`,
  `        Branch {
          DstComponent  "is_c"
          DstTerminal   2
        }
        Branch {
          Points        [1340, 335; 1340, 345]
          DstComponent  "CsnubS3"
          DstTerminal   1
        }`,
  "C phase replace filter top with snubber top"
);

text = replaceOnce(
  text,
  `    Connection {
      Type          Wire
      SrcComponent  "S2"
      SrcTerminal   1
      DstComponent  "iLb"
      DstTerminal   1
    }`,
  `    Connection {
      Type          Wire
      SrcComponent  "S2"
      SrcTerminal   1
      Points        [1190, 405]
      Branch {
        DstComponent  "iLb"
        DstTerminal   1
      }
      Branch {
        Points        [1170, 410]
        DstComponent  "CsnubS2"
        DstTerminal   2
      }
    }`,
  "B phase snubber lower node"
);

text = replaceOnce(
  text,
  `    Connection {
      Type          Wire
      SrcComponent  "S3"
      SrcTerminal   1
      DstComponent  "iLc"
      DstTerminal   1
    }`,
  `    Connection {
      Type          Wire
      SrcComponent  "S3"
      SrcTerminal   1
      Points        [1315, 405]
      Branch {
        DstComponent  "iLc"
        DstTerminal   1
      }
      Branch {
        Points        [1340, 405]
        DstComponent  "CsnubS3"
        DstTerminal   2
      }
    }`,
  "C phase snubber lower node"
);

text = text.replace(`      Branch {
        Points        [1090, 565; 1090, 280]
        DstComponent  "CsrcFiltA"
        DstTerminal   2
      }
      Branch {
        Points        [1170, 565; 1170, 360]
        DstComponent  "CsrcFiltB"
        DstTerminal   2
      }
      Branch {
        Points        [1340, 565; 1340, 440]
        DstComponent  "CsrcFiltC"
        DstTerminal   2
      }
`, "");

fs.writeFileSync(target, text, "utf8");
console.log(`Patched true-cut switch snubbers in ${target}`);
