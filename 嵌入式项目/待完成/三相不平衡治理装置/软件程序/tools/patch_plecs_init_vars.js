const fs = require("fs");

const target = process.argv[2];
const pairs = process.argv.slice(3);

if (!target || pairs.length === 0) {
  throw new Error("Usage: node tools/patch_plecs_init_vars.js <model.plecs> Name=Value [Name=Value ...]");
}

function updateVar(text, name, value) {
  const re = new RegExp(`${name}\\s*=\\s*[^;\\n]+;`);
  let count = 0;
  const next = text.replace(re, () => {
    count += 1;
    return `${name} = ${value};`;
  });
  if (count !== 1) {
    throw new Error(`${name}: expected one assignment, found ${count}`);
  }
  return next;
}

let text = fs.readFileSync(target, "utf8").replace(/\r\n/g, "\n");
const applied = {};
for (const pair of pairs) {
  const splitAt = pair.indexOf("=");
  if (splitAt < 1) throw new Error(`Bad assignment: ${pair}`);
  const name = pair.slice(0, splitAt).trim();
  const value = pair.slice(splitAt + 1).trim();
  if (!name || !value) throw new Error(`Bad assignment: ${pair}`);
  text = updateVar(text, name, value);
  applied[name] = value;
}

fs.writeFileSync(target, text, "utf8");
console.log(JSON.stringify({ target, applied }, null, 2));
