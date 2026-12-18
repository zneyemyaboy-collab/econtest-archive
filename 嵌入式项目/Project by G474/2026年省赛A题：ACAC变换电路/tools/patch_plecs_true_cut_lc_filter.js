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

function replaceOnce(text, oldText, newText, label) {
  const count = text.split(oldText).length - 1;
  if (count !== 1) {
    throw new Error(`${label}: expected one match, found ${count}`);
  }
  return text.replace(oldText, newText);
}

function removeComponentByName(text, name) {
  const blocks = blockRanges(text, "    Component {");
  const hit = blocks.find((block) => nameOf(block.text) === name);
  if (!hit) return text;
  return text.slice(0, hit.start) + text.slice(hit.end);
}

let text = fs.readFileSync(target, "utf8").replace(/\r\n/g, "\n");

text = removeComponentByName(text, "RbcBypassB");
text = removeComponentByName(text, "RbcBypassC");
text = text.replace("Rbc_off = 1e5;\\n", "");

if (text.includes('Name          "CsrcFiltA"')) {
  throw new Error("CsrcFiltA already exists; refusing to patch twice.");
}

text = text.replace(/Lsrc = [^;]+;\\n/, "Lsrc = 1e-3;\\n");
text = replaceOnce(
  text,
  "Rsrc_sw = 0.02;\\n",
  "Rsrc_sw = 0.02;\\nCsrc_filter = 4.7e-6;\\n",
  "insert Csrc_filter init"
);

const filterComponents = `    Component {
      Type          Capacitor
      Name          "CsrcFiltA"
      Show          on
      Position      [1090, 250]
      Direction     down
      Flipped       off
      LabelPosition west
      Parameter {
        Variable      "C"
        Value         "Csrc_filter"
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
      Name          "CsrcFiltB"
      Show          on
      Position      [1170, 330]
      Direction     down
      Flipped       off
      LabelPosition west
      Parameter {
        Variable      "C"
        Value         "Csrc_filter"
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
      Name          "CsrcFiltC"
      Show          on
      Position      [1340, 410]
      Direction     down
      Flipped       off
      LabelPosition east
      Parameter {
        Variable      "C"
        Value         "Csrc_filter"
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
  filterComponents + `    Component {
      Type          Step
      Name          "Step_BC_Load"`,
  "insert source filter capacitors"
);

text = replaceOnce(
  text,
  `      Branch {
        Points        [1140, 180]
        Branch {
          DstComponent  "S1"
          DstTerminal   2
        }
        Branch {
          DstComponent  "is_a"
          DstTerminal   2
        }
      }`,
  `      Branch {
        Points        [1140, 180]
        Branch {
          DstComponent  "S1"
          DstTerminal   2
        }
        Branch {
          DstComponent  "is_a"
          DstTerminal   2
        }
        Branch {
          Points        [1090, 180; 1090, 220]
          DstComponent  "CsrcFiltA"
          DstTerminal   1
        }
      }`,
  "A phase filter top node"
);

text = replaceOnce(
  text,
  `        Branch {
          DstComponent  "is_b"
          DstTerminal   2
        }
        Branch {
          Points        [1170, 255; 1170, 350]
          DstComponent  "RbcBypassB"
          DstTerminal   2
        }`,
  `        Branch {
          DstComponent  "is_b"
          DstTerminal   2
        }
        Branch {
          Points        [1170, 255; 1170, 300]
          DstComponent  "CsrcFiltB"
          DstTerminal   1
        }`,
  "B phase replace bypass top with filter top"
);

text = replaceOnce(
  text,
  `        Branch {
          DstComponent  "is_c"
          DstTerminal   2
        }
        Branch {
          Points        [1340, 335; 1340, 345]
          DstComponent  "RbcBypassC"
          DstTerminal   2
        }`,
  `        Branch {
          DstComponent  "is_c"
          DstTerminal   2
        }
        Branch {
          Points        [1340, 335; 1340, 380]
          DstComponent  "CsrcFiltC"
          DstTerminal   1
        }`,
  "C phase replace bypass top with filter top"
);

text = replaceOnce(
  text,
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
        DstComponent  "RbcBypassB"
        DstTerminal   1
      }
    }`,
  `    Connection {
      Type          Wire
      SrcComponent  "S2"
      SrcTerminal   1
      DstComponent  "iLb"
      DstTerminal   1
    }`,
  "restore B phase true cut switch output"
);

text = replaceOnce(
  text,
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
        DstComponent  "RbcBypassC"
        DstTerminal   1
      }
    }`,
  `    Connection {
      Type          Wire
      SrcComponent  "S3"
      SrcTerminal   1
      DstComponent  "iLc"
      DstTerminal   1
    }`,
  "restore C phase true cut switch output"
);

text = replaceOnce(
  text,
  `      Branch {
        Points        [1295, 565]
        DstComponent  "R3"
        DstTerminal   1
      }`,
  `      Branch {
        Points        [1295, 565]
        DstComponent  "R3"
        DstTerminal   1
      }
      Branch {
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
      }`,
  "source filter neutral returns"
);

fs.writeFileSync(target, text, "utf8");
console.log(`Patched true-cut LC source filter in ${target}`);
