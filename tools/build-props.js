#!/usr/bin/env node
/**
 * build-props.js
 * Usage: node tools/build-props.js [--check]
 *
 * Builds the finished JMT props from src/jmt_addons_core.h and one parts file per base prop
 * in src/parts/. Each parts file supplies:
 *   //@set NAME value          fills {{NAME}} in the core; OUT names the file to write
 *   //@part name ... //@end    replaces the core's "//@part name" line, verbatim
 *
 * Without flags it writes every prop under props/. --check writes nothing and exits 1 if
 * any prop does not match what its sources build.
 */

const fs   = require('fs');
const path = require('path');

const ROOT = path.join(__dirname, '..');

function fail(msg) {
  console.error(msg);
  process.exit(1);
}

function parseParts(text, file) {
  const values = {}, parts = {};
  let name = null, body = [];
  for (const line of text.split(/(?<=\n)/)) {
    const s = line.replace(/\r?\n$/, '');
    if (name === null) {
      let m = s.match(/^\/\/@set (\w+) (.+)$/);
      if (m) { values[m[1]] = m[2]; continue; }
      m = s.match(/^\/\/@part (\w+)$/);
      if (m) { name = m[1]; body = []; continue; }
      if (s.trim()) fail(`${file}: text outside a part: ${s}`);
    } else if (s === '//@end') {
      parts[name] = body.join('');
      name = null;
    } else {
      body.push(line);
    }
  }
  if (name !== null) fail(`${file}: part "${name}" has no //@end`);
  if (!values.OUT) fail(`${file}: missing //@set OUT`);
  return { values, parts };
}

function build(core, values, parts, file) {
  const used = new Set();
  const out = [];
  for (const line of core.split(/(?<=\n)/)) {
    const m = line.match(/^\/\/@part (\w+)\r?\n?$/);
    if (!m) { out.push(line); continue; }
    if (!(m[1] in parts)) fail(`${file}: no part "${m[1]}", which the core needs`);
    out.push(parts[m[1]]);
    used.add(m[1]);
  }
  const extra = Object.keys(parts).filter(p => !used.has(p));
  if (extra.length) fail(`${file}: parts the core never uses: ${extra.join(', ')}`);
  let text = out.join('');
  for (const [k, v] of Object.entries(values)) {
    if (k !== 'OUT') text = text.split(`{{${k}}}`).join(v);
  }
  const left = [...new Set([...text.matchAll(/\{\{(\w+)\}\}/g)].map(m => m[1]))];
  if (left.length) fail(`${file}: no value for ${left.join(', ')}`);
  return text;
}

const check = process.argv.includes('--check');
const core = fs.readFileSync(path.join(ROOT, 'src', 'jmt_addons_core.h'), 'utf8');
const partsDir = path.join(ROOT, 'src', 'parts');
let stale = 0;
for (const name of fs.readdirSync(partsDir).filter(f => f.endsWith('.h')).sort()) {
  const file = path.join(partsDir, name);
  const { values, parts } = parseParts(fs.readFileSync(file, 'utf8'), file);
  const text = build(core, values, parts, file);
  const out = path.join(ROOT, values.OUT);
  const current = fs.existsSync(out) ? fs.readFileSync(out, 'utf8') : null;
  if (current === text) {
    console.log(`up to date   ${values.OUT}`);
  } else if (check) {
    stale++;
    console.log(`OUT OF DATE  ${values.OUT}`);
  } else {
    fs.writeFileSync(out, text);
    console.log(`wrote        ${values.OUT}`);
  }
}
if (stale) process.exit(1);
