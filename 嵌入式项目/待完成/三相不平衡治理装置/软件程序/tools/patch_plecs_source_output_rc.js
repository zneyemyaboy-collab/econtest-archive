const fs = require("fs");

const target = process.argv[2];
if (!target) {
  throw new Error("Usage: node tools/patch_plecs_source_output_rc.js <model.plecs> [Lsrc] [Csrc_filter] [Rsrc_filter_damp] [SrcKpV] [SrcRdamp]");
}

const nextValues = {
  Lsrc: process.argv[3] || "0.0022",
  Csrc_filter: process.argv[4] || "2.2e-6",
  Rsrc_filter_damp: process.argv[5] || "4.7",
  SrcKpV: process.argv[6] || "-0.04",
  SrcRdamp: process.argv[7] || "1.2",
};

function replaceOnce(text, oldText, newText, label) {
  const count = text.split(oldText).length - 1;
  if (count !== 1) throw new Error(`${label}: expected one match, found ${count}`);
  return text.replace(oldText, newText);
}

function replaceVar(text, name, value) {
  const re = new RegExp(`${name}\\s*=\\s*[^;\\n]+;`);
  let count = 0;
  const next = text.replace(re, () => {
    count += 1;
    return `${name} = ${value};`;
  });
  if (count === 1) return next;
  if (count > 1) throw new Error(`${name}: expected one replacement, got ${count}`);
  const insertAfter = "SrcRdamp";
  const insertRe = new RegExp(`(${insertAfter}\\s*=\\s*[^;\\n]+;)`);
  let inserted = 0;
  const withInsert = text.replace(insertRe, (m) => {
    inserted += 1;
    return `${m}\\n${name} = ${value};`;
  });
  if (inserted !== 1) throw new Error(`${name}: could not insert after ${insertAfter}`);
  return withInsert;
}

function resistor(name, x, y) {
  return `    Component {
      Type          Resistor
      Name          "${name}"
      Show          on
      Position      [${x}, ${y}]
      Direction     right
      Flipped       off
      LabelPosition south
      Parameter {
        Variable      "R"
        Value         "Rsrc_filter_damp"
        Show          off
      }
    }
`;
}

function capacitor(name, x, y) {
  return `    Component {
      Type          Capacitor
      Name          "${name}"
      Show          on
      Position      [${x}, ${y}]
      Direction     right
      Flipped       off
      LabelPosition south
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
}

function ground(name, x, y) {
  return `    Component {
      Type          Ground
      Name          "${name}"
      Show          off
      Position      [${x}, ${y}]
      Direction     right
      Flipped       off
      LabelPosition south
    }
`;
}

let text = fs.readFileSync(target, "utf8").replace(/\r\n/g, "\n");
if (text.includes('Name          "RsrcOutDampA"')) {
  throw new Error("Source output RC filter already exists; refusing to patch twice.");
}

for (const [name, value] of Object.entries(nextValues)) {
  text = replaceVar(text, name, value);
}

const components =
  resistor("RsrcOutDampA", 1295, 105) +
  capacitor("CsrcOutA", 1205, 105) +
  ground("GND_SrcOutA", 1125, 105) +
  resistor("RsrcOutDampB", 1265, 255) +
  capacitor("CsrcOutB", 1175, 255) +
  ground("GND_SrcOutB", 1095, 255) +
  resistor("RsrcOutDampC", 1295, 415) +
  capacitor("CsrcOutC", 1205, 415) +
  ground("GND_SrcOutC", 1125, 415);

text = replaceOnce(
  text,
  `    Component {
      Type          Ammeter
      Name          "is_a"`,
  `${components}    Component {
      Type          Ammeter
      Name          "is_a"`,
  "insert source output RC components"
);

text = replaceOnce(
  text,
  `    Connection {
      Type          Wire
      SrcComponent  "Rga"
      SrcTerminal   2
      DstComponent  "is_a"
      DstTerminal   1
    }
`,
  `    Connection {
      Type          Wire
      SrcComponent  "Rga"
      SrcTerminal   2
      Points        [1410, 180]
      Branch {
        DstComponent  "is_a"
        DstTerminal   1
      }
      Branch {
        Points        [1410, 105]
        DstComponent  "RsrcOutDampA"
        DstTerminal   1
      }
    }
`,
  "branch A source output RC"
);

text = replaceOnce(
  text,
  `    Connection {
      Type          Wire
      SrcComponent  "Rgb"
      SrcTerminal   2
      DstComponent  "is_b"
      DstTerminal   1
    }
`,
  `    Connection {
      Type          Wire
      SrcComponent  "Rgb"
      SrcTerminal   2
      Points        [1410, 255]
      Branch {
        DstComponent  "is_b"
        DstTerminal   1
      }
      Branch {
        DstComponent  "RsrcOutDampB"
        DstTerminal   1
      }
    }
`,
  "branch B source output RC"
);

text = replaceOnce(
  text,
  `    Connection {
      Type          Wire
      SrcComponent  "Rgc"
      SrcTerminal   2
      DstComponent  "is_c"
      DstTerminal   1
    }
`,
  `    Connection {
      Type          Wire
      SrcComponent  "Rgc"
      SrcTerminal   2
      Points        [1410, 335]
      Branch {
        DstComponent  "is_c"
        DstTerminal   1
      }
      Branch {
        Points        [1410, 415]
        DstComponent  "RsrcOutDampC"
        DstTerminal   1
      }
    }
`,
  "branch C source output RC"
);

const filterConnections = `    Connection {
      Type          Wire
      SrcComponent  "RsrcOutDampA"
      SrcTerminal   2
      DstComponent  "CsrcOutA"
      DstTerminal   1
    }
    Connection {
      Type          Wire
      SrcComponent  "CsrcOutA"
      SrcTerminal   2
      DstComponent  "GND_SrcOutA"
      DstTerminal   1
    }
    Connection {
      Type          Wire
      SrcComponent  "RsrcOutDampB"
      SrcTerminal   2
      DstComponent  "CsrcOutB"
      DstTerminal   1
    }
    Connection {
      Type          Wire
      SrcComponent  "CsrcOutB"
      SrcTerminal   2
      DstComponent  "GND_SrcOutB"
      DstTerminal   1
    }
    Connection {
      Type          Wire
      SrcComponent  "RsrcOutDampC"
      SrcTerminal   2
      DstComponent  "CsrcOutC"
      DstTerminal   1
    }
    Connection {
      Type          Wire
      SrcComponent  "CsrcOutC"
      SrcTerminal   2
      DstComponent  "GND_SrcOutC"
      DstTerminal   1
    }
`;

text = replaceOnce(
  text,
  `    Connection {
      Type          Wire
      SrcComponent  "Rga"
      SrcTerminal   2`,
  `${filterConnections}    Connection {
      Type          Wire
      SrcComponent  "Rga"
      SrcTerminal   2`,
  "insert source output RC connections"
);

fs.writeFileSync(target, text, "utf8");
console.log(`Patched source output damped RC filter into ${target}`);
console.log(JSON.stringify(nextValues, null, 2));
