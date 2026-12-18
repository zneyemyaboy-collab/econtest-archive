const fs = require("fs");

const target = process.argv[2];
if (!target) {
  throw new Error("Usage: node tools/patch_plecs_source_lc_filter.js <model.plecs>");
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

function resistor(name, x, y) {
  return `    Component {
      Type          Resistor
      Name          "${name}"
      Show          on
      Position      [${x}, ${y}]
      Direction     down
      Flipped       off
      LabelPosition east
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
}

function ground(name, x, y) {
  return `    Component {
      Type          Ground
      Name          "${name}"
      Show          off
      Position      [${x}, ${y}]
      Direction     up
      Flipped       off
      LabelPosition south
    }
`;
}

let text = fs.readFileSync(target, "utf8").replace(/\r\n/g, "\n");
if (text.includes('Name          "RsrcFiltA"')) {
  throw new Error("Source LC filter already exists; refusing to patch twice.");
}

if (!text.includes("Csrc_filter")) {
  text = replaceRequired(text, /Lsrc\s*=\s*[^;\n]+;/, "Lsrc = 0.0015;", "Lsrc");
  text = replaceOnce(
    text,
    "SrcKpV = -0.02;\\nSrcRdamp = 3.0;\\n",
    [
      "SrcKpV = 0.0;",
      "SrcRdamp = 0.25;",
      "Csrc_filter = 3.3e-6;",
      "Rsrc_filter_damp = 2.2;",
      "",
    ].join("\\n"),
    "insert source filter variables"
  );
} else {
  text = replaceRequired(text, /SrcKpV\s*=\s*[^;\n]+;/, "SrcKpV = 0.0;", "SrcKpV");
  text = replaceRequired(text, /SrcRdamp\s*=\s*[^;\n]+;/, "SrcRdamp = 0.25;", "SrcRdamp");
  text = replaceRequired(text, /Lsrc\s*=\s*[^;\n]+;/, "Lsrc = 0.0015;", "Lsrc");
  text = replaceRequired(text, /Csrc_filter\s*=\s*[^;\n]+;/, "Csrc_filter = 3.3e-6;", "Csrc_filter");
}

const filterComponents =
  resistor("RsrcFiltA", 1505, 210) +
  capacitor("CsrcFiltA", 1505, 285) +
  ground("GND_SrcFiltA", 1505, 365) +
  resistor("RsrcFiltB", 1555, 285) +
  capacitor("CsrcFiltB", 1555, 360) +
  ground("GND_SrcFiltB", 1555, 440) +
  resistor("RsrcFiltC", 1605, 365) +
  capacitor("CsrcFiltC", 1605, 440) +
  ground("GND_SrcFiltC", 1605, 520);

text = replaceOnce(
  text,
  `    Component {
      Type          Goto
      Name          "Goto"`,
  filterComponents + `    Component {
      Type          Goto
      Name          "Goto"`,
  "insert source filter components"
);

text = replaceOnce(
  text,
  `    Connection {
      Type          Wire
      SrcComponent  "LsrcA"
      SrcTerminal   2
      DstComponent  "Rga"
      DstTerminal   1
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
        DstComponent  "RsrcFiltA"
        DstTerminal   1
      }
    }
`,
  "branch A filter node"
);

text = replaceOnce(
  text,
  `    Connection {
      Type          Wire
      SrcComponent  "Rgb"
      SrcTerminal   1
      DstComponent  "LsrcB"
      DstTerminal   2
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
        DstComponent  "RsrcFiltB"
        DstTerminal   1
      }
    }
`,
  "branch B filter node"
);

text = replaceOnce(
  text,
  `    Connection {
      Type          Wire
      SrcComponent  "Rgc"
      SrcTerminal   1
      DstComponent  "LsrcC"
      DstTerminal   2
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
        DstComponent  "RsrcFiltC"
        DstTerminal   1
      }
    }
`,
  "branch C filter node"
);

const filterConnections = `    Connection {
      Type          Wire
      SrcComponent  "RsrcFiltA"
      SrcTerminal   2
      DstComponent  "CsrcFiltA"
      DstTerminal   1
    }
    Connection {
      Type          Wire
      SrcComponent  "CsrcFiltA"
      SrcTerminal   2
      DstComponent  "GND_SrcFiltA"
      DstTerminal   1
    }
    Connection {
      Type          Wire
      SrcComponent  "RsrcFiltB"
      SrcTerminal   2
      DstComponent  "CsrcFiltB"
      DstTerminal   1
    }
    Connection {
      Type          Wire
      SrcComponent  "CsrcFiltB"
      SrcTerminal   2
      DstComponent  "GND_SrcFiltB"
      DstTerminal   1
    }
    Connection {
      Type          Wire
      SrcComponent  "RsrcFiltC"
      SrcTerminal   2
      DstComponent  "CsrcFiltC"
      DstTerminal   1
    }
    Connection {
      Type          Wire
      SrcComponent  "CsrcFiltC"
      SrcTerminal   2
      DstComponent  "GND_SrcFiltC"
      DstTerminal   1
    }
`;

text = replaceOnce(
  text,
  `    Connection {
      Type          Wire
      SrcComponent  "RsrcLeakB"
      SrcTerminal   2`,
  filterConnections + `    Connection {
      Type          Wire
      SrcComponent  "RsrcLeakB"
      SrcTerminal   2`,
  "insert source filter connections"
);

fs.writeFileSync(target, text, "utf8");
console.log(`Patched damped source LC filter into ${target}`);
