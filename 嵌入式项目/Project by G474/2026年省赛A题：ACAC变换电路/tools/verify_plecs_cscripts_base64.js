const fs = require("fs");
const os = require("os");
const path = require("path");
const childProcess = require("child_process");

const target = process.argv[2];
if (!target) {
  throw new Error("Usage: node tools/verify_plecs_cscripts_base64.js <file.plecs>");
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
    ranges.push(text.slice(start, end));
    index = end;
  }
  return ranges;
}

function decodeQuotedGroup(raw) {
  const quoted = [...raw.matchAll(/"((?:\\.|[^"\\])*)"/g)].map((m) => m[1]);
  return quoted
    .join("")
    .replace(/\\n/g, "\n")
    .replace(/\\r/g, "\r")
    .replace(/\\"/g, '"')
    .replace(/\\\\/g, "\\");
}

function decodePlecsValue(raw) {
  const isBase64 = /^\s*Value\s+base64\b/m.test(raw);
  const value = decodeQuotedGroup(raw);
  return isBase64 ? Buffer.from(value, "base64").toString("utf8") : value;
}

function nameOf(block) {
  const match = block.match(/^\s+Name\s+(base64\s+)?"([^"]+)"/m);
  if (!match) return "";
  const name = match[2];
  return match[1] ? Buffer.from(name, "base64").toString("utf8") : name;
}

function typeOf(block) {
  const match = block.match(/^\s+Type\s+([^\r\n]+)/m);
  return match ? match[1].trim() : "";
}

function parameterValue(block, variable) {
  const params = blockRanges(block, "      Parameter {");
  for (const param of params) {
    if (!param.includes(`Variable      "${variable}"`)) continue;
    const valueIndex = param.indexOf("Value");
    if (valueIndex < 0) return "";
    return decodePlecsValue(param.slice(valueIndex));
  }
  return "";
}

const text = fs.readFileSync(target, "utf8");
const cscripts = blockRanges(text, "    Component {")
  .filter((block) => typeOf(block) === "CScript")
  .map((block) => ({
    name: nameOf(block),
    declarations: parameterValue(block, "Declarations"),
    start: parameterValue(block, "StartFcn"),
    output: parameterValue(block, "OutputFcn"),
  }));

const gcc =
  "C:\\Users\\liaoliusheng\\AppData\\Local\\Microsoft\\WinGet\\Packages\\BrechtSanders.WinLibs.POSIX.UCRT_Microsoft.Winget.Source_8wekyb3d8bbwe\\mingw64\\bin\\gcc.exe";
const tempDir = fs.mkdtempSync(path.join(os.tmpdir(), "plecs-cscript-"));

const results = [];
for (const script of cscripts) {
  const safeName = script.name.replace(/[^a-zA-Z0-9_]/g, "_") || "CScript";
  const cPath = path.join(tempDir, `${safeName}.c`);
  const cSource = `
#include <math.h>
float input[64];
float output[64];
float Vpk = 33.941125f;
#define InputSignal(a,b) (input[(b)])
#define OutputSignal(a,b) (output[(b)])
${script.declarations}
void plecs_start(void) {
${script.start}
}
void plecs_output(void) {
${script.output}
}
`;
  fs.writeFileSync(cPath, cSource, "utf8");
  const proc = childProcess.spawnSync(gcc, ["-std=c99", "-fsyntax-only", cPath], {
    encoding: "utf8",
  });
  results.push({
    name: script.name,
    ok: proc.status === 0,
    status: proc.status,
    stderr: proc.stderr.trim(),
    file: cPath,
  });
}

console.log(
  JSON.stringify(
    {
      target,
      tempDir,
      cscriptCount: cscripts.length,
      results,
    },
    null,
    2
  )
);
