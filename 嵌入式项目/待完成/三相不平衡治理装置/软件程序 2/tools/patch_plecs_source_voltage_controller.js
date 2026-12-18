const fs = require("fs");

const target = process.argv[2];
if (!target) {
  throw new Error("Usage: node tools/patch_plecs_source_voltage_controller.js <model.plecs>");
}

function encodePlecsBase64Value(value) {
  const base64 = Buffer.from(value, "utf8").toString("base64");
  const chunks = base64.match(/.{1,76}/g) || [""];
  return chunks
    .map((chunk, index) => `${index === 0 ? "        Value         base64 " : ""}"${chunk}"`)
    .join("\n");
}

function replaceOnce(text, oldText, newText, label) {
  const count = text.split(oldText).length - 1;
  if (count !== 1) throw new Error(`${label}: expected one match, found ${count}`);
  return text.replace(oldText, newText);
}

let text = fs.readFileSync(target, "utf8").replace(/\r\n/g, "\n");

if (text.includes('Name          "Src_Volt_Ctrl"')) {
  throw new Error("Src_Volt_Ctrl already exists; refusing to patch twice.");
}

if (!text.includes("SrcKpV")) {
  text = replaceOnce(
    text,
    "Csw_snub = 10e-9;\\nRsw_snub = 100;\\n",
    "Csw_snub = 10e-9;\\nRsw_snub = 100;\\nSrcKpV = 0.20;\\nSrcRdamp = 0.05;\\n",
    "source controller init variables"
  );
}

const outputCode = `float duty_a0 = InputSignal(0,0);
float duty_b0 = InputSignal(0,1);
float duty_c0 = InputSignal(0,2);
float ua = InputSignal(0,3);
float ub = InputSignal(0,4);
float uc = InputSignal(0,5);
float isa = InputSignal(0,6);
float isb = InputSignal(0,7);
float isc = InputSignal(0,8);
float vhalf = InputSignal(0,9);
float kp = InputSignal(0,10);
float rdamp = InputSignal(0,11);

if (vhalf < 1.0f) vhalf = 37.5f;

float uref_a = (duty_a0 - 0.5f) * 2.0f * vhalf;
float uref_b = (duty_b0 - 0.5f) * 2.0f * vhalf;
float uref_c = (duty_c0 - 0.5f) * 2.0f * vhalf;

float ma = (uref_a + kp * (uref_a - ua) - rdamp * isa) / vhalf;
float mb = (uref_b + kp * (uref_b - ub) - rdamp * isb) / vhalf;
float mc = (uref_c + kp * (uref_c - uc) - rdamp * isc) / vhalf;

if (ma >  0.95f) ma =  0.95f;
if (ma < -0.95f) ma = -0.95f;
if (mb >  0.95f) mb =  0.95f;
if (mb < -0.95f) mb = -0.95f;
if (mc >  0.95f) mc =  0.95f;
if (mc < -0.95f) mc = -0.95f;

OutputSignal(0,0) = 0.5f * (ma + 1.0f);
OutputSignal(0,1) = 0.5f * (mb + 1.0f);
OutputSignal(0,2) = 0.5f * (mc + 1.0f);`;

const sourceControllerComponents = `    Component {
      Type          From
      Name          "F_uaSrc"
      Show          off
      Position      [2080, 1210]
      Direction     right
      Flipped       off
      LabelPosition west
      Parameter {
        Variable      "Tag"
        Value         "ua"
        Show          off
      }
      Parameter {
        Variable      "Visibility"
        Value         "1"
        Show          off
      }
    }
    Component {
      Type          From
      Name          "F_ubSrc"
      Show          off
      Position      [2080, 1245]
      Direction     right
      Flipped       off
      LabelPosition west
      Parameter {
        Variable      "Tag"
        Value         "ub"
        Show          off
      }
      Parameter {
        Variable      "Visibility"
        Value         "1"
        Show          off
      }
    }
    Component {
      Type          From
      Name          "F_ucSrc"
      Show          off
      Position      [2080, 1280]
      Direction     right
      Flipped       off
      LabelPosition west
      Parameter {
        Variable      "Tag"
        Value         "uc"
        Show          off
      }
      Parameter {
        Variable      "Visibility"
        Value         "1"
        Show          off
      }
    }
    Component {
      Type          From
      Name          "F_isaSrc"
      Show          off
      Position      [2080, 1315]
      Direction     right
      Flipped       off
      LabelPosition west
      Parameter {
        Variable      "Tag"
        Value         "isa"
        Show          off
      }
      Parameter {
        Variable      "Visibility"
        Value         "1"
        Show          off
      }
    }
    Component {
      Type          From
      Name          "F_isbSrc"
      Show          off
      Position      [2080, 1350]
      Direction     right
      Flipped       off
      LabelPosition west
      Parameter {
        Variable      "Tag"
        Value         "isb"
        Show          off
      }
      Parameter {
        Variable      "Visibility"
        Value         "1"
        Show          off
      }
    }
    Component {
      Type          From
      Name          "F_iscSrc"
      Show          off
      Position      [2080, 1385]
      Direction     right
      Flipped       off
      LabelPosition west
      Parameter {
        Variable      "Tag"
        Value         "isc"
        Show          off
      }
      Parameter {
        Variable      "Visibility"
        Value         "1"
        Show          off
      }
    }
    Component {
      Type          Constant
      Name          "Const_VsrcHalf"
      Show          off
      Position      [2080, 1420]
      Direction     right
      Flipped       off
      LabelPosition west
      Frame         [-10, -10; 10, 10]
      Parameter {
        Variable      "Value"
        Value         "Vsrc_half"
        Show          off
      }
      Parameter {
        Variable      "DataType"
        Value         "10"
        Show          off
      }
    }
    Component {
      Type          Constant
      Name          "Const_SrcKpV"
      Show          off
      Position      [2080, 1455]
      Direction     right
      Flipped       off
      LabelPosition west
      Frame         [-10, -10; 10, 10]
      Parameter {
        Variable      "Value"
        Value         "SrcKpV"
        Show          off
      }
      Parameter {
        Variable      "DataType"
        Value         "10"
        Show          off
      }
    }
    Component {
      Type          Constant
      Name          "Const_SrcRdamp"
      Show          off
      Position      [2080, 1490]
      Direction     right
      Flipped       off
      LabelPosition west
      Frame         [-10, -10; 10, 10]
      Parameter {
        Variable      "Value"
        Value         "SrcRdamp"
        Show          off
      }
      Parameter {
        Variable      "DataType"
        Value         "10"
        Show          off
      }
    }
    Component {
      Type          SignalMux
      Name          "MuxSrcCtrl"
      Show          off
      Position      [2225, 1345]
      Direction     right
      Flipped       off
      LabelPosition south
      Parameter {
        Variable      "Width"
        Value         "12"
        Show          off
      }
    }
    Component {
      Type          CScript
      Name          "Src_Volt_Ctrl"
      Show          on
      Position      [2345, 1345]
      Direction     up
      Flipped       off
      LabelPosition south
      Parameter {
        Variable      "DialogGeometry"
        Value         "[120 120 980 720]"
        Show          off
      }
      Parameter {
        Variable      "NumInputs"
        Value         "12"
        Show          off
      }
      Parameter {
        Variable      "NumOutputs"
        Value         "3"
        Show          off
      }
      Parameter {
        Variable      "NumContStates"
        Value         "0"
        Show          off
      }
      Parameter {
        Variable      "NumDiscStates"
        Value         "0"
        Show          off
      }
      Parameter {
        Variable      "NumZCSignals"
        Value         "0"
        Show          off
      }
      Parameter {
        Variable      "DirectFeedthrough"
        Value         "1"
        Show          off
      }
      Parameter {
        Variable      "Ts"
        Value         "1/20000"
        Show          off
      }
      Parameter {
        Variable      "TerminalBasedSampleTimes"
        Value         "1"
        Show          off
      }
      Parameter {
        Variable      "Parameters"
        Value         ""
        Show          off
      }
      Parameter {
        Variable      "LangStandard"
        Value         "2"
        Show          off
      }
      Parameter {
        Variable      "GnuExtensions"
        Value         "1"
        Show          off
      }
      Parameter {
        Variable      "RuntimeCheck"
        Value         "2"
        Show          off
      }
      Parameter {
        Variable      "HighlightLevel"
        Value         "0"
        Show          off
      }
      Parameter {
        Variable      "Declarations"
        Value         ""
        Show          off
      }
      Parameter {
        Variable      "StartFcn"
        Value         ""
        Show          off
      }
      Parameter {
        Variable      "OutputFcn"
${encodePlecsBase64Value(outputCode)}
        Show          off
      }
      Parameter {
        Variable      "UpdateFcn"
        Value         ""
        Show          off
      }
      Parameter {
        Variable      "DerivativesFcn"
        Value         ""
        Show          off
      }
      Parameter {
        Variable      "TerminateFcn"
        Value         ""
        Show          off
      }
    }
    Component {
      Type          SignalDemux
      Name          "DemuxSrcDuty"
      Show          off
      Position      [2445, 1345]
      Direction     right
      Flipped       on
      LabelPosition south
      Parameter {
        Variable      "Width"
        Value         "3"
        Show          off
      }
    }
`;

text = replaceOnce(
  text,
  `    Component {
      Type          TriangleGenerator
      Name          "SrcTri"`,
  sourceControllerComponents + `    Component {
      Type          TriangleGenerator
      Name          "SrcTri"`,
  "insert source voltage controller components"
);

text = replaceOnce(
  text,
  `    Connection {
      Type          Signal
      SrcComponent  "SrcDuty_A"
      SrcTerminal   1
      DstComponent  "SrcRel_A"
      DstTerminal   1
    }
    Connection {
      Type          Signal
      SrcComponent  "SrcDuty_B"
      SrcTerminal   1
      DstComponent  "SrcRel_B"
      DstTerminal   1
    }
    Connection {
      Type          Signal
      SrcComponent  "SrcDuty_C"
      SrcTerminal   1
      DstComponent  "SrcRel_C"
      DstTerminal   1
    }`,
  `    Connection {
      Type          Signal
      SrcComponent  "SrcDuty_A"
      SrcTerminal   1
      Points        [2185, 1010; 2185, 1285]
      DstComponent  "MuxSrcCtrl"
      DstTerminal   2
    }
    Connection {
      Type          Signal
      SrcComponent  "SrcDuty_B"
      SrcTerminal   1
      Points        [2170, 1085; 2170, 1295]
      DstComponent  "MuxSrcCtrl"
      DstTerminal   3
    }
    Connection {
      Type          Signal
      SrcComponent  "SrcDuty_C"
      SrcTerminal   1
      Points        [2155, 1165; 2155, 1305]
      DstComponent  "MuxSrcCtrl"
      DstTerminal   4
    }
    Connection {
      Type          Signal
      SrcComponent  "F_uaSrc"
      SrcTerminal   1
      DstComponent  "MuxSrcCtrl"
      DstTerminal   5
    }
    Connection {
      Type          Signal
      SrcComponent  "F_ubSrc"
      SrcTerminal   1
      DstComponent  "MuxSrcCtrl"
      DstTerminal   6
    }
    Connection {
      Type          Signal
      SrcComponent  "F_ucSrc"
      SrcTerminal   1
      DstComponent  "MuxSrcCtrl"
      DstTerminal   7
    }
    Connection {
      Type          Signal
      SrcComponent  "F_isaSrc"
      SrcTerminal   1
      DstComponent  "MuxSrcCtrl"
      DstTerminal   8
    }
    Connection {
      Type          Signal
      SrcComponent  "F_isbSrc"
      SrcTerminal   1
      DstComponent  "MuxSrcCtrl"
      DstTerminal   9
    }
    Connection {
      Type          Signal
      SrcComponent  "F_iscSrc"
      SrcTerminal   1
      DstComponent  "MuxSrcCtrl"
      DstTerminal   10
    }
    Connection {
      Type          Signal
      SrcComponent  "Const_VsrcHalf"
      SrcTerminal   1
      DstComponent  "MuxSrcCtrl"
      DstTerminal   11
    }
    Connection {
      Type          Signal
      SrcComponent  "Const_SrcKpV"
      SrcTerminal   1
      DstComponent  "MuxSrcCtrl"
      DstTerminal   12
    }
    Connection {
      Type          Signal
      SrcComponent  "Const_SrcRdamp"
      SrcTerminal   1
      DstComponent  "MuxSrcCtrl"
      DstTerminal   13
    }
    Connection {
      Type          Signal
      SrcComponent  "MuxSrcCtrl"
      SrcTerminal   1
      DstComponent  "Src_Volt_Ctrl"
      DstTerminal   1
    }
    Connection {
      Type          Signal
      SrcComponent  "Src_Volt_Ctrl"
      SrcTerminal   2
      DstComponent  "DemuxSrcDuty"
      DstTerminal   1
    }
    Connection {
      Type          Signal
      SrcComponent  "DemuxSrcDuty"
      SrcTerminal   2
      Points        [2470, 1330; 2470, 1015]
      DstComponent  "SrcRel_A"
      DstTerminal   1
    }
    Connection {
      Type          Signal
      SrcComponent  "DemuxSrcDuty"
      SrcTerminal   3
      Points        [2485, 1345; 2485, 1090]
      DstComponent  "SrcRel_B"
      DstTerminal   1
    }
    Connection {
      Type          Signal
      SrcComponent  "DemuxSrcDuty"
      SrcTerminal   4
      Points        [2500, 1360; 2500, 1170]
      DstComponent  "SrcRel_C"
      DstTerminal   1
    }`,
  "reroute source duty through controller"
);

fs.writeFileSync(target, text, "utf8");
console.log(`Patched source voltage controller in ${target}`);
