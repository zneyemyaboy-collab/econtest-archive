const fs = require("fs");

const target = process.argv[2];
if (!target) {
  console.error("Usage: node remove_src_rc_filter.js <model.plecs>");
  process.exit(2);
}

let text = fs.readFileSync(target, "utf8");
const removeNames = new Set(["R6", "R7", "R8", "C1", "C4", "C5"]);

function extractBlocks(source, kind) {
  const blocks = [];
  const re = new RegExp(`${kind}\\s*\\{`, "g");
  let match;
  while ((match = re.exec(source))) {
    const start = match.index;
    let i = re.lastIndex;
    let depth = 1;
    for (; i < source.length && depth > 0; i += 1) {
      if (source[i] === "{") depth += 1;
      else if (source[i] === "}") depth -= 1;
    }
    blocks.push({ start, end: i, text: source.slice(start, i) });
  }
  return blocks;
}

function componentName(block) {
  return block.match(/Name\s+"([^"]+)"/)?.[1] ?? null;
}

function srcName(block) {
  return block.match(/SrcComponent\s+"([^"]+)"/)?.[1] ?? null;
}

function directDstName(branchText) {
  let depth = 0;
  for (let i = 0; i < branchText.length; i += 1) {
    const ch = branchText[i];
    if (ch === "{") {
      depth += 1;
      continue;
    }
    if (ch === "}") {
      depth -= 1;
      continue;
    }
    if (depth === 1 && branchText.startsWith("DstComponent", i)) {
      const rest = branchText.slice(i);
      return rest.match(/^DstComponent\s+"([^"]+)"/)?.[1] ?? null;
    }
  }
  return null;
}

function findBranchBlocks(source) {
  const blocks = [];
  const re = /Branch\s*\{/g;
  let match;
  while ((match = re.exec(source))) {
    const start = match.index;
    let i = re.lastIndex;
    let depth = 1;
    for (; i < source.length && depth > 0; i += 1) {
      if (source[i] === "{") depth += 1;
      else if (source[i] === "}") depth -= 1;
    }
    blocks.push({ start, end: i, text: source.slice(start, i) });
  }
  return blocks;
}

function removeBranches(connectionText) {
  let current = connectionText;
  let changed = true;
  while (changed) {
    changed = false;
    const removals = [];
    for (const branch of findBranchBlocks(current)) {
      const directDst = directDstName(branch.text);
      if (directDst && removeNames.has(directDst)) {
        removals.push(branch);
        continue;
      }
      const hasDst = /DstComponent\s+"/.test(branch.text);
      const hasNestedBranch = /Branch\s*\{/.test(branch.text.slice("Branch".length));
      if (!hasDst && !hasNestedBranch) removals.push(branch);
    }
    removals.sort((a, b) => b.start - a.start);
    for (const removal of removals) {
      current = current.slice(0, removal.start) + current.slice(removal.end);
      changed = true;
    }
  }
  return current;
}

const replacements = [];

for (const block of extractBlocks(text, "Component")) {
  const name = componentName(block.text);
  if (name && removeNames.has(name)) {
    replacements.push({ start: block.start, end: block.end, text: "" });
  }
}

for (const block of extractBlocks(text, "Connection")) {
  if (![...removeNames].some((name) => block.text.includes(`"${name}"`))) continue;

  const src = srcName(block.text);
  if (src && removeNames.has(src)) {
    replacements.push({ start: block.start, end: block.end, text: "" });
    continue;
  }

  const updated = removeBranches(block.text);
  if (updated !== block.text) {
    replacements.push({ start: block.start, end: block.end, text: updated });
  }
}

replacements.sort((a, b) => b.start - a.start);
for (const replacement of replacements) {
  text = text.slice(0, replacement.start) + replacement.text + text.slice(replacement.end);
}

text = text
  .replace(/\\nCsrc_filter\s*=\s*[^;]+;/g, "")
  .replace(/\\nRsrc_filter_damp\s*=\s*[^;]+;/g, "");

fs.writeFileSync(target, text, "utf8");

console.log(JSON.stringify({
  target,
  removedComponents: [...removeNames].sort(),
  replacements: replacements.length,
}, null, 2));
