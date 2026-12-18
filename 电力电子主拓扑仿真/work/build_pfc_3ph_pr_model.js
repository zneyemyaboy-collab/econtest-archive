#!/usr/bin/env node
/*
 * Assemble an independent PLECS model from the two canonical donors.
 *
 * Donors are read-only:
 *   - 单相整流器_电流闭环PF可调.plecs: PFC plant and voltage/current double loop
 *   - 三相逆变PR控制.plecs: three-phase bridge, alpha-beta PR voltage loop, SVPWM
 *
 * This is a deterministic, block-level assembly rather than a raw whole-file
 * concatenation. It renames imported inverter blocks/tags, removes both donor
 * DC-side fixtures, joins the physical DC rails, and creates a single 14-channel
 * top-level Output vector.
 */

"use strict";

const fs = require("fs");
const path = require("path");

const root = String.raw`C:\Users\liaoliusheng\Desktop\电力电子主拓扑仿真`;
const pfcSource = path.join(root, "单相整流器_电流闭环PF可调.plecs");
const invSource = path.join(root, "三相逆变PR控制.plecs");
const target = path.join(root, "单相PFC整流_三相三线PR逆变_星形负载.plecs");
const overwrite = process.argv.includes("--overwrite");

function fail(message) {
  throw new Error(message);
}

function ensure(condition, message) {
  if (!condition) fail(message);
}

function escapeRegex(value) {
  return value.replace(/[.*+?^${}()|[\]\\]/g, "\\$&");
}

// Extract PLECS brace blocks while respecting quoted strings and escaped quotes.
function ranges(text, header) {
  const result = [];
  let searchIndex = 0;
  while (true) {
    const start = text.indexOf(header, searchIndex);
    if (start < 0) break;
    let depth = 0;
    let inString = false;
    let escaped = false;
    let end = -1;
    for (let i = start; i < text.length; i += 1) {
      const ch = text[i];
      if (inString) {
        if (escaped) escaped = false;
        else if (ch === "\\") escaped = true;
        else if (ch === '"') inString = false;
        continue;
      }
      if (ch === '"') inString = true;
      else if (ch === "{") depth += 1;
      else if (ch === "}") {
        depth -= 1;
        if (depth === 0) {
          end = i + 1;
          while (text[end] === "\r" || text[end] === "\n") end += 1;
          break;
        }
      }
    }
    ensure(end > 0, `Unclosed ${header} block at offset ${start}`);
    result.push({ start, end, text: text.slice(start, end) });
    searchIndex = end;
  }
  return result;
}

function nameInfo(block) {
  const match = block.match(/^\s+Name\s+(base64\s+)?"([^"]+)"/m);
  ensure(match, "Component without a readable Name field");
  return { name: match[2], base64: Boolean(match[1]) };
}

function typeOf(block) {
  const match = block.match(/^\s+Type\s+([^\s]+)/m);
  ensure(match, "Component without a readable Type field");
  return match[1];
}

function componentRecords(schematic) {
  return ranges(schematic, "    Component {").map((item) => ({
    ...item,
    ...nameInfo(item.text),
    type: typeOf(item.text),
  }));
}

function connectionReferences(block) {
  const refs = [];
  for (const match of block.matchAll(/^\s*(?:SrcComponent|DstComponent)\s+(?:base64\s+)?"([^"]+)"/gm)) {
    refs.push(match[1]);
  }
  return refs;
}

function connectionSource(block) {
  const match = block.match(/^\s*SrcComponent\s+(?:base64\s+)?"([^"]+)"\s*\r?\n\s*SrcTerminal\s+(\d+)/m);
  return match ? { component: match[1], terminal: Number(match[2]) } : null;
}

function referencesAny(block, names) {
  return connectionReferences(block).some((name) => names.has(name));
}

function replaceParameter(block, variable, value) {
  const pattern = new RegExp(
    `(Variable\\s+"${escapeRegex(variable)}"\\s+Value\\s+)(?:base64\\s+)?"[^"]*"`,
    "m",
  );
  ensure(pattern.test(block), `Missing parameter ${variable}`);
  return block.replace(pattern, `$1"${value}"`);
}

function replacePosition(block, x, y) {
  const pattern = /(^\s*Position\s+)\[[^\]]+\]/m;
  ensure(pattern.test(block), "Missing Position field");
  return block.replace(pattern, `$1[${x}, ${y}]`);
}

function shiftCoordinates(block, xOffset) {
  const shiftList = (raw) => raw.replace(/(-?\d+(?:\.\d+)?),\s*(-?\d+(?:\.\d+)?)/g, (_m, x, y) => {
    const shiftedX = Number(x) + xOffset;
    return `${Number.isInteger(shiftedX) ? shiftedX : shiftedX}, ${y}`;
  });
  return block
    .replace(/(^\s*(?:Position|Points)\s+)\[([^\]]+)\]/gm, (_m, prefix, coords) => `${prefix}[${shiftList(coords)}]`)
    .replace(/(^\s*Location\s+)\[([^\]]+)\]/gm, (_m, prefix, coords) => `${prefix}[${shiftList(coords)}]`);
}

function replaceComponentReferences(block, nameMap) {
  let result = block;
  for (const [oldName, newName] of nameMap) {
    const escaped = escapeRegex(oldName);
    const pattern = new RegExp(
      `(^\\s*(?:SrcComponent|DstComponent|Component)\\s+)(?:base64\\s+)?"${escaped}"`,
      "gm",
    );
    result = result.replace(pattern, `$1"${newName}"`);
  }
  return result;
}

function renameComponentBlock(block, newName) {
  const pattern = /(^\s*Name\s+)(?:base64\s+)?"[^"]+"/m;
  ensure(pattern.test(block), "Cannot rename component with no Name field");
  return block.replace(pattern, `$1"${newName}"`);
}

function prefixGotoFromTag(block) {
  const type = typeOf(block);
  if (type !== "Goto" && type !== "From") return block;
  const pattern = /(Variable\s+"Tag"\s+Value\s+)"([^"]+)"/m;
  ensure(pattern.test(block), "Goto/From block without Tag");
  return block.replace(pattern, (_m, prefix, tag) => `${prefix}"inv_${tag}"`);
}

function makeComponent(type, name, x, y, width) {
  return `    Component {\n` +
    `      Type          ${type}\n` +
    `      Name          "${name}"\n` +
    `      Show          on\n` +
    `      Position      [${x}, ${y}]\n` +
    `      Direction     right\n` +
    `      Flipped       off\n` +
    `      LabelPosition south\n` +
    `      Parameter {\n` +
    `        Variable      "Width"\n` +
    `        Value         "${width}"\n` +
    `        Show          off\n` +
    `      }\n` +
    `    }\n`;
}

function makeStep(name, x, y, time, before, after) {
  return `    Component {\n` +
    `      Type          Step\n` +
    `      Name          "${name}"\n` +
    `      Show          on\n` +
    `      Position      [${x}, ${y}]\n` +
    `      Direction     right\n` +
    `      Flipped       off\n` +
    `      LabelPosition south\n` +
    `      Parameter {\n        Variable      "Time"\n        Value         "${time}"\n        Show          off\n      }\n` +
    `      Parameter {\n        Variable      "Before"\n        Value         "${before}"\n        Show          off\n      }\n` +
    `      Parameter {\n        Variable      "After"\n        Value         "${after}"\n        Show          off\n      }\n` +
    `      Parameter {\n        Variable      "DataType"\n        Value         "10"\n        Show          off\n      }\n` +
    `    }\n`;
}

function makeTransferFunction(name, x, y, numerator, denominator) {
  return `    Component {\n` +
    `      Type          TransferFunction\n` +
    `      Name          "${name}"\n` +
    `      Show          on\n` +
    `      Position      [${x}, ${y}]\n` +
    `      Direction     right\n` +
    `      Flipped       off\n` +
    `      LabelPosition south\n` +
    `      Frame         [-30, -15; 30, 15]\n` +
    `      Parameter {\n        Variable      "Numerator"\n        Value         "${numerator}"\n        Show          off\n      }\n` +
    `      Parameter {\n        Variable      "Denominator"\n        Value         "${denominator}"\n        Show          off\n      }\n` +
    `      Parameter {\n        Variable      "X0"\n        Value         "0"\n        Show          off\n      }\n` +
    `    }\n`;
}

function makeProduct(name, x, y) {
  return `    Component {\n` +
    `      Type          Product\n` +
    `      Name          "${name}"\n` +
    `      Show          on\n` +
    `      Position      [${x}, ${y}]\n` +
    `      Direction     up\n` +
    `      Flipped       off\n` +
    `      LabelPosition south\n` +
    `      Parameter {\n        Variable      "IconShape"\n        Value         "1"\n        Show          off\n      }\n` +
    `      Parameter {\n        Variable      "Inputs"\n        Value         "**"\n        Show          off\n      }\n` +
    `      Parameter {\n        Variable      "DataType"\n        Value         "11"\n        Show          off\n      }\n` +
    `      Parameter {\n        Variable      "DataTypeOverflowMode"\n        Value         "1"\n        Show          off\n      }\n` +
    `    }\n`;
}

function connection(type, source, sourceTerminal, body) {
  return `    Connection {\n` +
    `      Type          ${type}\n` +
    `      SrcComponent  "${source}"\n` +
    `      SrcTerminal   ${sourceTerminal}\n` +
    body +
    `    }\n`;
}

function directSignal(source, sourceTerminal, destination, destinationTerminal, points = "") {
  const pointText = points ? `      Points        [${points}]\n` : "";
  return connection(
    "Signal",
    source,
    sourceTerminal,
    `${pointText}      DstComponent  "${destination}"\n      DstTerminal   ${destinationTerminal}\n`,
  );
}

function annotation(text, x, y) {
  return `    Annotation {\n      Name          "${text}"\n      Position      [${x}, ${y}]\n    }\n`;
}

ensure(fs.existsSync(pfcSource), `Missing PFC donor: ${pfcSource}`);
ensure(fs.existsSync(invSource), `Missing inverter donor: ${invSource}`);
ensure(overwrite || !fs.existsSync(target), `Target already exists; rerun with --overwrite after preserving the desired baseline: ${target}`);

let pfcText = fs.readFileSync(pfcSource, "utf8");
const invText = fs.readFileSync(invSource, "utf8");

// Re-derive all primary parameters for this combined nominal case.
pfcText = pfcText.replace(/^\s*Name\s+"[^"]+"/m, '  Name          "PFC_3ph_PR_3wire_Y"');
pfcText = pfcText.replace(/^\s*TimeSpan\s+"[^"]+"/m, '  TimeSpan      "0.8"');
pfcText = pfcText.replace(/^\s*MaxStep\s+"[^"]+"/m, '  MaxStep       "5e-6"');
pfcText = pfcText.replace(/^\s*FixedStep\s+"[^"]+"/m, '  FixedStep     "5e-6"');
pfcText = pfcText.replace(
  /^\s*InitializationCommands\s+"[^"]*"/m,
  '  InitializationCommands "Vs_rms=220; f0=50; w0=2*pi*f0; L_boost=10e-3; C_dc=5e-3; Vdc_ref=400; phi_pf_deg=0; fsw=10000; Kp_v=0.4; Ki_v=4; Im_max=50; Kp_i=60; Kr_i=4000; Vll_rms=220; Vph_rms=Vll_rms/sqrt(3); Rph=18; L_inv=1e-3; C_inv=220e-6; fsw_inv=20000; Ts_inv=50e-6; t_inv_start=0.25; T_inv_ramp=0.08;"',
);

const pfcSchematicInfo = ranges(pfcText, "  Schematic {");
const invSchematicInfo = ranges(invText, "  Schematic {");
ensure(pfcSchematicInfo.length === 1, "Expected exactly one PFC top-level schematic");
ensure(invSchematicInfo.length === 1, "Expected exactly one inverter top-level schematic");
const pfcSchematic = pfcSchematicInfo[0].text;
const invSchematic = invSchematicInfo[0].text;

const pfcComponents = componentRecords(pfcSchematic);
const invComponents = componentRecords(invSchematic);
const pfcConnections = ranges(pfcSchematic, "    Connection {").map((item) => item.text);
const invConnections = ranges(invSchematic, "    Connection {").map((item) => item.text);

const pfcByName = new Map(pfcComponents.map((component) => [component.name, component]));
const invByName = new Map(invComponents.map((component) => [component.name, component]));
for (const required of ["FETD", "FETD1", "FETD2", "FETD3", "C1", "Vm1", "R1", "Mux_out", "Out_all"]) {
  ensure(pfcByName.has(required), `PFC donor lacks ${required}`);
}
for (const required of ["FETD", "FETD1", "FETD2", "FETD3", "FETD4", "FETD5", "Vdc", "C", "R4", "S1", "S2", "S3", "L1", "L2", "L3", "R1", "R2", "R3", "C1", "C2", "C3", "SVPWM", "Demux"]) {
  ensure(invByName.has(required), `Inverter donor lacks ${required}`);
}

const excludedInv = new Set(["Vdc", "C", "R4", "S1", "S2", "S3"]);
const selectedInvComponents = invComponents.filter((component) => !excludedInv.has(component.name));

const specialNames = new Map();
for (const component of selectedInvComponents) {
  if (component.type === "PlecsProbe") {
    if (!specialNames.has("voltageProbe")) specialNames.set("voltageProbe", component.name);
    else specialNames.set("currentProbe", component.name);
  }
}
ensure(specialNames.has("voltageProbe") && specialNames.has("currentProbe"), "Expected voltage/current probe vectors");

const nameMap = new Map();
const usedNames = new Set(pfcComponents.map((component) => component.name));
for (let index = 0; index < selectedInvComponents.length; index += 1) {
  const component = selectedInvComponents[index];
  let suffix;
  if (component.name === specialNames.get("voltageProbe")) suffix = "Uabc";
  else if (component.name === specialNames.get("currentProbe")) suffix = "Iabc";
  else suffix = component.name.replace(/\\n/g, "_").replace(/[^A-Za-z0-9_]/g, "_");
  let candidate = `inv_${suffix}`;
  let ordinal = 2;
  while (usedNames.has(candidate)) {
    candidate = `inv_${suffix}_${ordinal}`;
    ordinal += 1;
  }
  usedNames.add(candidate);
  nameMap.set(component.name, candidate);
}

function importedName(oldName) {
  const value = nameMap.get(oldName);
  ensure(value, `No imported name mapping for ${oldName}`);
  return value;
}

function tuneImportedComponent(record) {
  let block = record.text;
  block = replaceComponentReferences(block, nameMap);
  block = renameComponentBlock(block, importedName(record.name));
  block = prefixGotoFromTag(block);
  block = shiftCoordinates(block, 1000);

  if (["L1", "L2", "L3"].includes(record.name)) block = replaceParameter(block, "L", "L_inv");
  if (["R1", "R2", "R3"].includes(record.name)) block = replaceParameter(block, "R", "Rph");
  if (["C1", "C2", "C3"].includes(record.name)) block = replaceParameter(block, "C", "C_inv");
  if (["Va_target1", "Vb_target2", "Vc_target3"].includes(record.name)) {
    block = replaceParameter(block, "Amplitude", "Vph_rms*sqrt(2)");
    block = replaceParameter(block, "Frequency", "w0");
  }
  if (record.name === "Triangular Wave") block = replaceParameter(block, "f", "fsw_inv");
  if (record.type === "CScript") block = replaceParameter(block, "Ts", "Ts_inv");
  if (["PR Crtl_alpha", "PR Crtl_beta"].includes(record.name)) {
    block = block.replace(/float Kp = 0\.2f;\\n/g, "float Kp = 0.03f;\\n");
    block = block.replace(/float Kr = 40\.0f;\\n/g, "float Kr = 6.0f;\\n");
  }
  return block;
}

const importedComponentBlocks = selectedInvComponents.map(tuneImportedComponent);

function tuneImportedConnection(block) {
  return shiftCoordinates(replaceComponentReferences(block, nameMap), 1000);
}

function isSource(block, component, terminal) {
  const source = connectionSource(block);
  return source && source.component === component && source.terminal === terminal;
}

const importedConnectionBlocks = invConnections
  .filter((block) => !referencesAny(block, excludedInv))
  // The star point and phase-output wires are recreated so the capacitance and
  // the R load share one floating three-wire star point without ManualSwitches.
  .filter((block) => !isSource(block, "R1", 1))
  .filter((block) => !isSource(block, "C3", 2))
  .filter((block) => !isSource(block, specialNames.get("voltageProbe"), 1))
  .filter((block) => !isSource(block, specialNames.get("currentProbe"), 1))
  .filter((block) => !isSource(block, "SVPWM", 2))
  .filter((block) => !isSource(block, "Va_target1", 1))
  .filter((block) => !isSource(block, "Vb_target2", 1))
  .filter((block) => !isSource(block, "Vc_target3", 1))
  .map(tuneImportedConnection);

function isPfcBusConnection(block) {
  return isSource(block, "FETD", 1) || isSource(block, "FETD2", 2);
}

const pfcComponentBlocks = pfcComponents
  .filter((component) => component.name !== "R1")
  .map((component) => {
    let block = component.text;
    if (component.name === "Out_all") {
      block = replaceParameter(block, "Width", "14");
      block = replacePosition(block, 2780, 650);
    }
    return block;
  });

const pfcConnectionBlocks = pfcConnections
  .filter((block) => !isPfcBusConnection(block))
  .filter((block) => !referencesAny(block, new Set(["R1"])))
  .filter((block) => !(isSource(block, "Mux_out", 1) && block.includes('DstComponent  "Out_all"')));

const names = {
  pfcUpper: "FETD",
  pfcLower: "FETD2",
  pfcUpperMate: "FETD1",
  pfcLowerMate: "FETD3",
  pfcCap: "C1",
  pfcMeter: "Vm1",
  invQAH: importedName("FETD"),
  invQBH: importedName("FETD1"),
  invQAL: importedName("FETD2"),
  invQBL: importedName("FETD3"),
  invQCH: importedName("FETD4"),
  invQCL: importedName("FETD5"),
  invVdcMeter: importedName("Vm4"),
  invL1: importedName("L1"),
  invL2: importedName("L2"),
  invL3: importedName("L3"),
  invR1: importedName("R1"),
  invR2: importedName("R2"),
  invR3: importedName("R3"),
  invC1: importedName("C1"),
  invC2: importedName("C2"),
  invC3: importedName("C3"),
  invVmLL: importedName("Vm5"),
  invUabc: importedName(specialNames.get("voltageProbe")),
  invIabc: importedName(specialNames.get("currentProbe")),
  invUabcGoto: importedName("Goto12"),
  invIabcGoto: importedName("Goto13"),
  invPwm: importedName("SVPWM"),
  invPwmDemux: importedName("Demux"),
  invPwmScope: importedName("Scope4"),
  invVaRef: importedName("Va_target1"),
  invVbRef: importedName("Vb_target2"),
  invVcRef: importedName("Vc_target3"),
  invRefMux: importedName("Mux16"),
};

const outputComponents = [
  makeComponent("SignalDemux", "pfc_out_demux", 1140, 720, 5),
  makeComponent("SignalDemux", "inv_out_u_demux", 2520, 590, 3),
  makeComponent("SignalDemux", "inv_out_i_demux", 2520, 635, 3),
  makeComponent("SignalDemux", "inv_out_d_demux", 2520, 680, 3),
  makeComponent("SignalMux", "Mux_all", 2700, 650, 14),
  makeStep("inv_ref_start", 1120, 980, "t_inv_start", "0", "1"),
  makeTransferFunction("inv_ref_ramp", 1230, 980, "[1]", "[T_inv_ramp 1]"),
  makeProduct("inv_ref_prod_a", 1300, 795),
  makeProduct("inv_ref_prod_b", 1300, 860),
  makeProduct("inv_ref_prod_c", 1300, 920),
];

const customPowerConnections = [
  connection("Wire", names.pfcUpper, 1,
    `      Points        [240, 55]\n` +
    `      Branch {\n        Points        [375, 55]\n        DstComponent  "${names.pfcUpperMate}"\n        DstTerminal   1\n      }\n` +
    `      Branch {\n        Points        [455, 55]\n        DstComponent  "${names.pfcCap}"\n        DstTerminal   1\n      }\n` +
    `      Branch {\n        Points        [580, 55]\n        DstComponent  "${names.pfcMeter}"\n        DstTerminal   1\n      }\n` +
    `      Branch {\n        Points        [1550, 55]\n` +
    `        Branch {\n          Points        [1550, 40]\n          DstComponent  "${names.invQAH}"\n          DstTerminal   1\n        }\n` +
    `        Branch {\n          Points        [1685, 40]\n          DstComponent  "${names.invQBH}"\n          DstTerminal   1\n        }\n` +
    `        Branch {\n          Points        [1825, 40]\n          DstComponent  "${names.invQCH}"\n          DstTerminal   1\n        }\n` +
    `        Branch {\n          Points        [1325, 55; 1325, 215]\n          DstComponent  "${names.invVdcMeter}"\n          DstTerminal   1\n        }\n` +
    `      }\n`),
  connection("Wire", names.pfcLower, 2,
    `      Points        [240, 325]\n` +
    `      Branch {\n        Points        [375, 325]\n        DstComponent  "${names.pfcLowerMate}"\n        DstTerminal   2\n      }\n` +
    `      Branch {\n        Points        [455, 325]\n        DstComponent  "${names.pfcCap}"\n        DstTerminal   2\n      }\n` +
    `      Branch {\n        Points        [580, 325]\n        DstComponent  "${names.pfcMeter}"\n        DstTerminal   2\n      }\n` +
    `      Branch {\n        Points        [1550, 475]\n` +
    `        Branch {\n          DstComponent  "${names.invQAL}"\n          DstTerminal   2\n        }\n` +
    `        Branch {\n          Points        [1685, 475]\n          DstComponent  "${names.invQBL}"\n          DstTerminal   2\n        }\n` +
    `        Branch {\n          Points        [1825, 475]\n          DstComponent  "${names.invQCL}"\n          DstTerminal   2\n        }\n` +
    `        Branch {\n          Points        [1325, 475; 1325, 290]\n          DstComponent  "${names.invVdcMeter}"\n          DstTerminal   2\n        }\n` +
    `      }\n`),
  connection("Wire", names.invL1, 2,
    `      Points        [1960, 180]\n` +
    `      Branch {\n        DstComponent  "${names.invVmLL}"\n        DstTerminal   1\n      }\n` +
    `      Branch {\n        DstComponent  "${names.invC1}"\n        DstTerminal   1\n      }\n` +
    `      Branch {\n        Points        [2130, 180]\n        DstComponent  "${names.invR1}"\n        DstTerminal   2\n      }\n`),
  connection("Wire", names.invL2, 2,
    `      Points        [2010, 255]\n` +
    `      Branch {\n        DstComponent  "${names.invVmLL}"\n        DstTerminal   2\n      }\n` +
    `      Branch {\n        DstComponent  "${names.invC2}"\n        DstTerminal   1\n      }\n` +
    `      Branch {\n        Points        [2180, 255]\n        DstComponent  "${names.invR2}"\n        DstTerminal   2\n      }\n`),
  connection("Wire", names.invL3, 2,
    `      Points        [2060, 335]\n` +
    `      Branch {\n        DstComponent  "${names.invC3}"\n        DstTerminal   1\n      }\n` +
    `      Branch {\n        Points        [2230, 335]\n        DstComponent  "${names.invR3}"\n        DstTerminal   2\n      }\n`),
  connection("Wire", names.invR1, 1,
    `      Points        [2130, 505; 2180, 505]\n` +
    `      Branch {\n        DstComponent  "${names.invR2}"\n        DstTerminal   1\n      }\n` +
    `      Branch {\n        Points        [2230, 505]\n        DstComponent  "${names.invR3}"\n        DstTerminal   1\n      }\n` +
    `      Branch {\n        Points        [1960, 505]\n        DstComponent  "${names.invC1}"\n        DstTerminal   2\n      }\n` +
    `      Branch {\n        Points        [2010, 505]\n        DstComponent  "${names.invC2}"\n        DstTerminal   2\n      }\n` +
    `      Branch {\n        Points        [2060, 505]\n        DstComponent  "${names.invC3}"\n        DstTerminal   2\n      }\n`),
];

const customSignalConnections = [
  // Let the PFC settle first, then apply a first-order soft-start to all
  // three reference phases. This prevents 220 V line-line feedforward from
  // saturating while the DC link is still near the 311 V initial condition.
  directSignal("inv_ref_start", 1, "inv_ref_ramp", 1),
  directSignal(names.invVaRef, 1, "inv_ref_prod_a", 2),
  directSignal(names.invVbRef, 1, "inv_ref_prod_b", 2),
  directSignal(names.invVcRef, 1, "inv_ref_prod_c", 2),
  connection("Signal", "inv_ref_ramp", 2,
    `      Points        [1260, 980]\n` +
    `      Branch {\n        Points        [1260, 795]\n        DstComponent  "inv_ref_prod_a"\n        DstTerminal   3\n      }\n` +
    `      Branch {\n        Points        [1260, 860]\n        DstComponent  "inv_ref_prod_b"\n        DstTerminal   3\n      }\n` +
    `      Branch {\n        Points        [1260, 920]\n        DstComponent  "inv_ref_prod_c"\n        DstTerminal   3\n      }\n`),
  directSignal("inv_ref_prod_a", 1, names.invRefMux, 2),
  directSignal("inv_ref_prod_b", 1, names.invRefMux, 3),
  directSignal("inv_ref_prod_c", 1, names.invRefMux, 4),
  // Preserve inverter control feedback while exposing the same vectors to Output.
  connection("Signal", names.invUabc, 1,
    `      Points        [2440, 350]\n` +
    `      Branch {\n        DstComponent  "${names.invUabcGoto}"\n        DstTerminal   1\n      }\n` +
    `      Branch {\n        Points        [2440, 590; 2520, 590]\n        DstComponent  "inv_out_u_demux"\n        DstTerminal   1\n      }\n`),
  connection("Signal", names.invIabc, 1,
    `      Points        [2440, 430]\n` +
    `      Branch {\n        DstComponent  "${names.invIabcGoto}"\n        DstTerminal   1\n      }\n` +
    `      Branch {\n        Points        [2440, 635; 2520, 635]\n        DstComponent  "inv_out_i_demux"\n        DstTerminal   1\n      }\n`),
  connection("Signal", names.invPwm, 2,
    `      Points        [1980, 660]\n` +
    `      Branch {\n        DstComponent  "${names.invPwmDemux}"\n        DstTerminal   1\n      }\n` +
    `      Branch {\n        Points        [1980, 580]\n        DstComponent  "${names.invPwmScope}"\n        DstTerminal   1\n      }\n` +
    `      Branch {\n        Points        [1980, 680; 2520, 680]\n        DstComponent  "inv_out_d_demux"\n        DstTerminal   1\n      }\n`),
  directSignal("Mux_out", 1, "pfc_out_demux", 1, "1060, 600; 1060, 720"),
  directSignal("pfc_out_demux", 2, "Mux_all", 2),
  directSignal("pfc_out_demux", 3, "Mux_all", 3),
  directSignal("pfc_out_demux", 4, "Mux_all", 4),
  directSignal("pfc_out_demux", 5, "Mux_all", 5),
  directSignal("pfc_out_demux", 6, "Mux_all", 6),
  directSignal("inv_out_u_demux", 2, "Mux_all", 7),
  directSignal("inv_out_u_demux", 3, "Mux_all", 8),
  directSignal("inv_out_u_demux", 4, "Mux_all", 9),
  directSignal("inv_out_i_demux", 2, "Mux_all", 10),
  directSignal("inv_out_i_demux", 3, "Mux_all", 11),
  directSignal("inv_out_i_demux", 4, "Mux_all", 12),
  directSignal("inv_out_d_demux", 2, "Mux_all", 13),
  directSignal("inv_out_d_demux", 3, "Mux_all", 14),
  directSignal("inv_out_d_demux", 4, "Mux_all", 15),
  directSignal("Mux_all", 1, "Out_all", 1),
];

const preservedAnnotations = [
  ...ranges(pfcSchematic, "    Annotation {").map((item) => item.text),
  ...ranges(pfcSchematic, "    RectangleAnnotation {").map((item) => item.text),
];

const newAnnotations = [
  annotation("Single-phase active PFC rectifier: voltage outer loop + PR current inner loop", 80, 20),
  annotation("400 V DC link: no external DC source; Cdc initial condition = input peak for ideal-model startup", 360, 20),
  annotation("Three-phase two-level inverter: alpha-beta PR voltage loop, SVPWM, 20 kHz; reference soft-start after DC-link settling", 1460, 20),
  annotation("Three-wire Y load: Rph = 18 ohm per phase; star point is intentionally floating", 1980, 550),
  annotation("Output vector: us, is, vdc, iref, pfc_m, vaN, vbN, vcN, ia, ib, ic, da, db, dc", 2380, 760),
  annotation("Library donors: PWM_Rect_CC [PFC plant/control] + three-phase PR inverter [bridge/PR/SVPWM]", 90, 850),
];

let schematicHeader = pfcSchematic.slice(0, pfcSchematic.indexOf("    Component {"));
schematicHeader = schematicHeader.replace(/(^\s*Location\s+)\[[^\]]+\]/m, "$1[0, 0; 2900, 1050]");
const rebuiltSchematic = [
  schematicHeader,
  ...pfcComponentBlocks,
  ...importedComponentBlocks,
  ...outputComponents,
  ...pfcConnectionBlocks,
  ...importedConnectionBlocks,
  ...customPowerConnections,
  ...customSignalConnections,
  ...preservedAnnotations,
  ...newAnnotations,
  "  }\n",
].join("");

const finalText = pfcText.slice(0, pfcSchematicInfo[0].start) + rebuiltSchematic + pfcText.slice(pfcSchematicInfo[0].end);

ensure(!/Type\s+DCVoltageSource/.test(finalText), "Unexpected DC voltage source survived assembly");
ensure(!/SrcComponent\s+"R1"\s*\r?\n\s*SrcTerminal\s+1[\s\S]{0,250}DstComponent\s+"R1"/.test(finalText), "Unexpected original PFC load wiring survived");
ensure(/Name\s+"Mux_all"/.test(finalText) && /Value\s+"14"/.test(finalText), "Missing 14-channel output interface");
ensure(/Name\s+"inv_SVPWM"/.test(finalText), "Missing imported SVPWM");

fs.writeFileSync(target, finalText, "utf8");
console.log(JSON.stringify({
  target,
  pfcComponents: pfcComponentBlocks.length,
  importedInverterComponents: importedComponentBlocks.length,
  outputChannels: 14,
  excludedInverterFixtures: [...excludedInv],
}, null, 2));
