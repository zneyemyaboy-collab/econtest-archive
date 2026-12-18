const fs = require("fs");

const target =
  process.argv[2] ||
  "C:\\Users\\liaoliusheng\\Desktop\\电力电子主拓扑仿真\\三相不平衡治理装置_75V三线逆变源.plecs";

function replaceOnce(text, oldText, newText, label) {
  const count = text.split(oldText).length - 1;
  if (count !== 1) throw new Error(`${label}: expected one match, found ${count}`);
  return text.replace(oldText, newText);
}

let text = fs.readFileSync(target, "utf8").replace(/\r\n/g, "\n");

if (text.includes('Name          "RsnubS2"')) {
  throw new Error("RsnubS2 already exists; refusing to patch twice.");
}

text = text.replace(/Csw_snub = [^;]+;\\n/, "Csw_snub = 10e-9;\\nRsw_snub = 100;\\n");

text = replaceOnce(
  text,
  `      Name          "CsnubS2"
      Show          on
      Position      [1170, 380]`,
  `      Name          "CsnubS2"
      Show          on
      Position      [1170, 410]`,
  "move CsnubS2"
);

text = replaceOnce(
  text,
  `      Name          "CsnubS3"
      Show          on
      Position      [1340, 375]`,
  `      Name          "CsnubS3"
      Show          on
      Position      [1340, 405]`,
  "move CsnubS3"
);

const rSnubComponents = `    Component {
      Type          Resistor
      Name          "RsnubS2"
      Show          on
      Position      [1170, 350]
      Direction     down
      Flipped       off
      LabelPosition west
      Parameter {
        Variable      "R"
        Value         "Rsw_snub"
        Show          off
      }
    }
    Component {
      Type          Resistor
      Name          "RsnubS3"
      Show          on
      Position      [1340, 345]
      Direction     down
      Flipped       off
      LabelPosition east
      Parameter {
        Variable      "R"
        Value         "Rsw_snub"
        Show          off
      }
    }
`;

text = replaceOnce(
  text,
  `    Component {
      Type          Step
      Name          "Step_BC_Load"`,
  rSnubComponents + `    Component {
      Type          Step
      Name          "Step_BC_Load"`,
  "insert snubber resistors"
);

text = replaceOnce(
  text,
  `          DstComponent  "CsnubS2"
          DstTerminal   1`,
  `          DstComponent  "RsnubS2"
          DstTerminal   1`,
  "B phase top branch to RsnubS2"
);

text = replaceOnce(
  text,
  `          DstComponent  "CsnubS3"
          DstTerminal   1`,
  `          DstComponent  "RsnubS3"
          DstTerminal   1`,
  "C phase top branch to RsnubS3"
);

const seriesConnections = `    Connection {
      Type          Wire
      SrcComponent  "RsnubS2"
      SrcTerminal   2
      DstComponent  "CsnubS2"
      DstTerminal   1
    }
    Connection {
      Type          Wire
      SrcComponent  "RsnubS3"
      SrcTerminal   2
      DstComponent  "CsnubS3"
      DstTerminal   1
    }
`;

text = replaceOnce(
  text,
  `    Connection {
      Type          Signal
      SrcComponent  "F_iLaR1"`,
  seriesConnections + `    Connection {
      Type          Signal
      SrcComponent  "F_iLaR1"`,
  "insert snubber series connections"
);

fs.writeFileSync(target, text, "utf8");
console.log(`Patched switch RC snubbers in ${target}`);
