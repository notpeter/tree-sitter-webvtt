const assert = require('node:assert/strict');
const {spawnSync} = require('node:child_process');
const {mkdtempSync, rmSync, writeFileSync} = require('node:fs');
const {tmpdir} = require('node:os');
const path = require('node:path');
const {after, test} = require('node:test');

const directory = mkdtempSync(path.join(tmpdir(), 'subtitle-brackets-'));
after(() => rmSync(directory, {recursive: true, force: true}));
const library = path.join(directory, process.platform === 'win32' ? 'parser.dll' : 'parser.so');
const build = spawnSync('tree-sitter', ['build', '--output', library, path.resolve(__dirname, '..')], {
  encoding: 'utf8',
});
if (build.error) throw build.error;
assert.equal(build.status, 0, build.stdout + build.stderr);


function run(args) {
  args.splice(1, 0, '--lib-path', library, '--lang-name', 'webvtt');
  const result = spawnSync('tree-sitter', args, {
    cwd: path.resolve(__dirname, '..'),
    encoding: 'utf8',
  });
  if (result.error) throw result.error;
  assert.equal(result.status, 0, result.stdout + result.stderr);
  return result.stdout;
}

const cases = [
  ['nested formatting tags', '<v.speaker Alice><c.red><b>x<i>y</i></b></c></v>', '<>'.repeat(8)],
  ['ruby and language tags', '<lang en><ruby>x<rt>y</rt></ruby></lang>', '<>'.repeat(6)],
  ['timestamp tags', '<00:01.000>x<123:45:56.789>y', '<><>'],
  ['multiline voice span', '<v Alice>x\ny', '<>'],
  ['class and annotation punctuation', '<c.red.bg_blue><v Alice & Bob>x', '<><>'],
  ['unknown and incomplete markup', '<unknown>x</unknown> <b <v Alice', ''],
  ['invalid tag boundaries', '<b.><b..red><b\fannotation></b >', ''],
  ['invalid timestamp tags', '<0:01.000><60:01.000><00:60.000><00:01.00><00:01.0000>', ''],
  ['incomplete construct before cue boundary', '<v Alice\n\n00:02.000 --> 00:03.000\n<b>x</b>', '<><>'],
];

const cue = text => `WEBVTT\n\n00:00.000 --> 00:01.000\n${text}\n`;
const extension = 'vtt';

for (const [name, text, delimiters] of cases) {
  test(name, () => {
    const file = path.join(directory, `test.${extension}`);
    writeFileSync(file, cue(text));
    const tree = run(['parse', '--no-ranges', file]);
    assert.doesNotMatch(tree, /\b(?:ERROR|MISSING)\b/);
    const matches = run(['query', 'queries/brackets.scm', '--captures', file]);
    const actual = [...matches.matchAll(/capture: \d+ - (?:open|close),[^\n]*text: `([^`]*)`/g)]
      .map(match => match[1]).join('');
    assert.equal(actual, delimiters);
  });
}
