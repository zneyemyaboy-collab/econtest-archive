const fs = require("fs");

const target =
  process.argv[2] ||
  "C:\\Users\\liaoliusheng\\Desktop\\电力电子主拓扑仿真\\三相不平衡治理装置_75V三线逆变源.plecs";

function replaceOnce(text, oldText, newText, label) {
  const count = text.split(oldText).length - 1;
  if (count !== 1) {
    throw new Error(`${label}: expected one match, found ${count}`);
  }
  return text.replace(oldText, newText);
}

let text = fs.readFileSync(target, "utf8").replace(/\r\n/g, "\n");

if (text.includes('Name          "RbcBypassB"')) {
  throw new Error("RbcBypassB already exists; refusing to patch twice.");
}

text = replaceOnce(
  text,
  "Rsrc_sw = 0.02;\\n",
  "Rsrc_sw = 0.02;\\nRbc_off = 1e5;\\n",
  "initialization command"
);

const bypassComponents = `    Component {
      Type          Resistor
      Name          "RbcBypassB"
      Show          on
      Position      [1170, 380]
      Direction     down
      Flipped       off
      LabelPosition west
      Parameter {
        Variable      "R"
        Value         "Rbc_off"
        Show          off
      }
    }
    Component {
      Type          Resistor
      Name          "RbcBypassC"
      Show          on
      Position      [1340, 375]
      Direction     down
      Flipped       off
      LabelPosition east
      Parameter {
        Variable      "R"
        Value         "Rbc_off"
        Show          off
      }
    }
`;

text = replaceOnce(
  text,
  `    Component {
      Type          Step
      Name          "Step_BC_Load"`,
  bypassComponents + `    Component {
      Type          Step
      Name          "Step_BC_Load"`,
  "insert bypass resistor components"
);

text = replaceOnce(
  text,
  `      Branch {
        Points        [1215, 255]
        Branch {
          DstComponent  "S2"
          DstTerminal   2
        }
        Branch {
          DstComponent  "is_b"
          DstTerminal   2
        }
      }`,
  `      Branch {
        Points        [1215, 255]
        Branch {
          DstComponent  "S2"
          DstTerminal   2
        }
        Branch {
          DstComponent  "is_b"
          DstTerminal   2
        }
        Branch {
          Points        [1170, 255; 1170, 350]
          DstComponent  "RbcBypassB"
          DstTerminal   2
        }
      }`,
  "B phase top bypass node"
);

text = replaceOnce(
  text,
  `      Branch {
        Points        [1295, 335]
        Branch {
          DstComponent  "S3"
          DstTerminal   2
        }
        Branch {
          DstComponent  "is_c"
          DstTerminal   2
        }
      }`,
  `      Branch {
        Points        [1295, 335]
        Branch {
          DstComponent  "S3"
          DstTerminal   2
        }
        Branch {
          DstComponent  "is_c"
          DstTerminal   2
        }
        Branch {
          Points        [1340, 335; 1340, 345]
          DstComponent  "RbcBypassC"
          DstTerminal   2
        }
      }`,
  "C phase top bypass node"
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
        DstComponent  "RbcBypassB"
        DstTerminal   1
      }
    }`,
  "B phase lower bypass node"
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
        DstComponent  "RbcBypassC"
        DstTerminal   1
      }
    }`,
  "C phase lower bypass node"
);

fs.writeFileSync(target, text, "utf8");
console.log(`Patched dynamic load damping in ${target}`);
