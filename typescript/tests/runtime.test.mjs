// SPDX-License-Identifier: MPL-2.0
import { test } from 'node:test';
import assert from 'node:assert/strict';
import { spawnSync } from 'node:child_process';
import { mkdtempSync, readFileSync, writeFileSync, existsSync, symlinkSync, rmSync } from 'node:fs';
import os from 'node:os';
import path from 'node:path';
import { fileURLToPath } from 'node:url';
import * as cli from '../dist/index.js';
test('completion retains child command words when their parent is also a command', () => {
  const reply = () => ({ data: {} });
  const program = new cli.Program('fixture', 'Fixture', '1', [
    cli.read('catalog', 'catalog', 'Read the catalog.', reply, {
      operands: [cli.operand('MODE', 'Mode.', { required: false, type: 'choice', choices: ['summaries', 'all'] })],
    }),
    cli.read('catalog.summaries', 'catalog summaries', 'Read summaries.', reply),
    cli.read('catalog.details', 'catalog details', 'Read details.', reply),
    cli.read('catalog.hidden', 'catalog hidden', 'Hidden.', reply, { hidden: true }),
    cli.read('catalog.gone', 'catalog gone', 'Unavailable.', reply, { unavailable: 'Not installed.' }),
  ]);
  assert.deepEqual(program.complete(['catalog', '']), ['summaries', 'all', 'details']);
  assert.deepEqual(program.complete(['catalog', 'd']), ['details']);
  assert.deepEqual(program.complete(['catalog', 'summaries', '']), []);
  assert.deepEqual(program.complete(['catalog', 'all', '']), []);
  assert(!program.complete(['catalog', '--']).includes('details'));
});
const hello = fileURLToPath(new URL('../examples/hello.mjs', import.meta.url));
const invoke = (args, env = {}) => {
  const result = spawnSync(process.execPath, [hello, ...args], { encoding: 'utf8', env: { ...process.env, MAELYS_CLI_FORMAT: '', MAELYS_CLI_LANG: '', LC_ALL: 'C.UTF-8', ...env } });
  assert.ifError(result.error); return result;
};
test('64-bit integers are parsed and serialized exactly, and overflow is refused', () => {
  const maximum = cli.parseValue(cli.argument('N', 'unsigned'), '18446744073709551615', 'N', 'read');
  assert.equal(maximum, 18446744073709551615n);
  assert.equal(cli.stringify({ value: maximum }), '{"value":18446744073709551615}');
  assert.throws(() => cli.parseValue(cli.argument('N', 'unsigned'), '18446744073709551616', 'N', 'read'), cli.Failure);
  assert.throws(() => cli.parseValue(cli.argument('N', 'integer'), '-9223372036854775809', 'N', 'read'), cli.Failure);
});
test('value grammars never accept trailing newlines or whitespace', () => {
  for (const [kind, value, bounds] of [['unsigned', '1', {}], ['integer', '-1', {}], ['size', '1G', {}],
    ['duration', '1s', {}], ['hex', 'ab', { digits: 2 }], ['sha256', 'a'.repeat(64), {}],
    ['digest', 'sha256:' + 'a'.repeat(64), { algorithms: ['sha256'] }]]) {
    for (const suffix of ['\n', '\r', ' ', '\u2028']) assert.throws(() => cli.parseValue(cli.argument('N', kind, bounds), value + suffix, 'N', 'read'));
  }
  assert.throws(() => new cli.Program('unsafe\n', 'Product', '1', []));
  assert.throws(() => cli.read('unsafe\n', 'unsafe', 'Purpose', () => ({ data: {} })));
});
test('field text uses code-point sorted columns and escaped values', () => {
  assert.equal(cli.recordText([{ '😀': 'astral', '\uffff': 'BMP' }]), 'BMP\tastral\n');
  assert.equal(cli.fieldText('one\ntwo\tthree\\'), 'one\\ntwo\\tthree\\\\\n');
});
test('malformed flags fail before help and no product handler runs for help', () => {
  const failure = invoke(['greet', '--times', 'bad', '--help', '--json']);
  assert.equal(failure.status, 1);
  assert.equal(failure.stdout, '');
  assert.equal(JSON.parse(failure.stderr).error.code, 'VALIDATION_FAILED');
  const help = invoke(['greet', '--help', '--json']);
  assert.equal(help.status, 0);
  assert.equal(JSON.parse(help.stdout).command, 'help');
});
test('unknown command wins over unknown options; repeated and foreign options fail', () => {
  for (const args of [['none', '--bogus'], ['greet', 'Ada', '--shout', '--shout'], ['greet', 'Ada', '--limit', '2']]) {
    const result = invoke([...args, '--json']);
    assert.equal(result.status, 1); assert.equal(result.stdout, '');
    assert.equal(JSON.parse(result.stderr).error.code, args[0] === 'none' ? 'INVALID_COMMAND' : 'VALIDATION_FAILED');
  }
});
test('transactions plan, bind state and refuse invalid fields before writing', () => {
  const directory = mkdtempSync(path.join(os.tmpdir(), 'maelys-ts-transaction-'));
  try {
    const file = path.join(directory, 'note');
    const args = ['note', 'write', file, '--content', 'hello'];
    const plan = invoke([...args, '--json']);
    assert.equal(plan.status, 0); assert.equal(existsSync(file), false);
    const fingerprint = JSON.parse(plan.stdout).data.fingerprint;
    const stale = invoke([...args, '--apply', '--expect', 'sha256:' + '0'.repeat(64), '--json']);
    assert.equal(stale.status, 1); assert.equal(JSON.parse(stale.stderr).error.code, 'PRECONDITION_FAILED'); assert.equal(existsSync(file), false);
    for (const extra of [['--field', 'unrequired'], ['--field', 'path', '--json']]) {
      const invalid = invoke([...args, '--apply', ...extra], { MAELYS_CLI_FORMAT: extra.includes('--json') ? '' : 'json' });
      assert.equal(invalid.status, 1); assert.equal(existsSync(file), false);
    }
    const applied = invoke([...args, '--apply', '--expect', fingerprint, '--json']);
    assert.equal(applied.status, 0); assert.equal(readFileSync(file, 'utf8'), 'hello');
    assert.equal(JSON.parse(applied.stdout).data.fingerprint, fingerprint);
  } finally { rmSync(directory, { recursive: true, force: true }); }
});
test('atomic no-replace never overwrites; bounded reads refuse links and oversized files', () => {
  const directory = mkdtempSync(path.join(os.tmpdir(), 'maelys-ts-file-'));
  try {
    const file = path.join(directory, 'value');
    cli.writeFileAtomic(file, Buffer.from('original'), 0o600, 'no-replace');
    assert.throws(() => cli.writeFileAtomic(file, Buffer.from('changed'), 0o600, 'no-replace'));
    assert.equal(readFileSync(file, 'utf8'), 'original');
    assert.throws(() => cli.readRegularFile(file, 0, 3));
    symlinkSync(file, path.join(directory, 'link'));
    assert.throws(() => cli.readRegularFile(path.join(directory, 'link'), 0, 100));
  } finally { rmSync(directory, { recursive: true, force: true }); }
});
test('catalog refuses duplicate identifiers, malformed examples, hidden defaults and invalid constraints', () => {
  const handler = () => ({ data: {} });
  assert.throws(() => new cli.Program('sample', 'Sample', '1', [cli.read('a', 'a', 'a', handler), cli.read('a', 'b', 'b', handler)]));
  assert.throws(() => new cli.Program('sample', 'Sample', '1', [cli.read('a', 'a', 'a', handler, { hidden: true })], { defaultCommand: 'a' }));
  assert.throws(() => cli.constraint('exactly-one', '--a', '--a'));
  assert.throws(() => cli.read('a', 'a', 'a', handler, { options: [cli.flag('--a', 'a', { requires: ['--missing'] })] }));
  assert.throws(() => new cli.Program('sample', 'Sample', '1', [cli.read('a', 'a', 'a', handler, { examples: [cli.example('a --unknown', 'bad')] })]));
});
test('machine output is invariant under locale and language options', () => {
  const args = ['describe', '--json', '--compact'];
  const reference = invoke(args).stdout;
  for (const tag of ['fr', 'FR-ca', 'de', 'zz']) assert.equal(invoke([...args, '--lang', tag], { LC_ALL: 'fr_FR.UTF-8' }).stdout, reference);
});

const invokeFailure = (expression, args = ['--json'], translation = 'Missing %s.') => {
  const moduleUrl = new URL('../dist/index.js', import.meta.url).href;
  const source = `import * as cli from ${JSON.stringify(moduleUrl)};
    const program = new cli.Program('sample', 'Sample', '1', [
      cli.read('show', 'show', 'Show.', () => { throw (${expression}); })
    ], { translations: { fr: { 'Missing %s.': ${JSON.stringify(translation)} } } });
    process.exitCode = await program.main(['show', ...${JSON.stringify(args)}]);`;
  return spawnSync(process.execPath, ['--input-type=module', '-e', source], {
    encoding: 'utf8', env: { ...process.env, MAELYS_CLI_FORMAT: '', MAELYS_CLI_LANG: '', LC_ALL: 'C' }
  });
};
test('templated failures translate human output and preserve canonical JSON', () => {
  const expression = "cli.failure('NOT_FOUND', 'Missing %s.', ['note'])";
  const json = invokeFailure(expression, ['--json', '--lang', 'fr'], 'Absent : %s.');
  assert.equal(json.status, 1); assert.equal(json.stdout, '');
  assert.equal(JSON.parse(json.stderr).error.message, 'Missing note.');
  const text = invokeFailure(expression, ['--lang', 'fr', '--color', 'never'], 'Absent : %s.');
  assert.equal(text.status, 1); assert.match(text.stderr, /Absent : note\./);
  const brokenTranslation = invokeFailure(expression, ['--lang', 'fr'], 'Missing %s %s.');
  assert.equal(brokenTranslation.status, 1); assert.match(brokenTranslation.stderr, /Missing note\./);
  assert.throws(() => cli.failure('NOT_FOUND', 'Missing %s.', []), TypeError);
  assert.throws(() => cli.failure('NOT_FOUND', 'Missing %08d.', [3]), TypeError);
});
test('malformed failure metadata yields one valid UNEXPECTED envelope', () => {
  const expressions = [
    "new cli.Failure('BAD\\n', 'bad')",
    "new cli.Failure('BAD', 'bad', '', [{ code: 2, message: 'bad' }])",
    "new cli.Failure('BAD', 'bad', '', undefined, { foreign: true })",
    "new cli.Failure('BAD', 'bad', '', undefined, { 'x-number': Infinity })",
    "(() => { const value = {}; value.self = value; return new cli.Failure('BAD', 'bad', '', undefined, { 'x-cycle': value }); })()",
    "Object.assign(new cli.Failure('BAD', 'bad'), { template: '%s', templateArguments: [] })"
  ];
  for (const expression of expressions) {
    const result = invokeFailure(expression);
    assert.equal(result.status, 1); assert.equal(result.stdout, '');
    assert.equal(JSON.parse(result.stderr).error.code, 'UNEXPECTED', expression);
  }
});
test('global options before --help and --version, and the command read from the first words, as in C', () => {
  const answer = (args) => {
    const result = invoke(args, { MAELYS_CLI_FORMAT: 'json' });
    const envelope = JSON.parse(result.status === 0 ? result.stdout : result.stderr);
    return [envelope.command, result.status, envelope.error?.code ?? null, envelope.command === 'help' ? envelope.data?.commands : null];
  };
  // agent-cli/v2 2.22.0, section 6: after global options only, --help and --version are the program's.
  assert.deepEqual(answer(['--lang', 'fr', '--help']).slice(0, 3), ['help', 0, null]);
  assert.deepEqual(answer(['--non-interactive', '--version']).slice(0, 3), ['version', 0, null]);
  assert.deepEqual(answer(['--non-interactive', '--version', '--help']), ['help', 0, null, ['version']]);
  assert.deepEqual(answer(['--help', '--version']).slice(0, 3), ['help', 1, 'VALIDATION_FAILED']);
  assert.deepEqual(answer(['--non-interactive', '--non-interactive', '--help']).slice(0, 3), ['help', 1, 'VALIDATION_FAILED']);
  assert.deepEqual(answer(['--lang', 'en_US', '--help']).slice(0, 3), ['help', 1, 'VALIDATION_FAILED']);
  assert.deepEqual(answer(['--lang', 'fr', '--version', 'extra']).slice(0, 3), ['version', 1, 'VALIDATION_FAILED']);
  assert.notEqual(answer(['--field', '--help'])[0], 'help');
  // Without a default command, the command is the line's first words, and an empty line is the help.
  for (const args of [['--json', 'version'], ['--nope', '--help'], ['--verbose', '--nope', '--help'], ['-x', '--help']])
    assert.deepEqual(answer(args).slice(0, 3), ['unknown', 1, 'INVALID_COMMAND'], args.join(' '));
  assert.deepEqual(answer([]).slice(0, 3), ['help', 0, null]);
  // __complete offers --version at the root, after global options or none.
  const words = (args) => invoke(['__complete', '--format', 'text', '--', ...args]).stdout.split('\n').filter(Boolean);
  for (const args of [['--v'], ['--non-interactive', '--v'], ['--lang', 'fr', '--']]) assert.ok(words(args).includes('--version'), args.join(' '));
  assert.ok(!words(['--lang', '--v']).includes('--version'));
});
test('help says of values, of streams and of delegates what C and Python say', () => {
  const moduleUrl = new URL('../dist/index.js', import.meta.url).href;
  const refused = [['--format', 'json'], ['--json'], ['--compact'], ['--pretty'], ['--pager', 'never'], ['--field', 'x']];
  const run = (words, lang = 'C') => {
    const source = `import * as cli from ${JSON.stringify(moduleUrl)};
      const program = new cli.Program('prog', 'Prog', '1', [
        cli.read('pick', 'pick', 'Choices.', () => ({ data: {} }), { operands: [
          cli.operand('SHELL', 'Shell.', { type: 'choice', choices: ['bash', 'zsh'] }),
          cli.operand('NOTE', 'Note.', { required: false })], options: [
          cli.option('--as', 'Named.', { name: 'KIND', type: 'choice', choices: ['bash', 'zsh'] }, { default: 'bash' }),
          cli.option('--bare', 'Bare.', { name: 'VALUE', type: 'choice', choices: ['bash', 'zsh'] }),
          cli.option('--text', 'Text.', { name: 'TEXT', type: 'string' }),
          cli.option('--must', 'Must.', { name: 'TEXT', type: 'string' }, { required: true }),
          cli.option('--solo', 'Solo.', undefined, { conflictsWith: ['NOTE'] }),
          cli.option('--both', 'Both.', undefined, { requires: ['--solo', '--text'], conflictsWith: ['--as'] })] }),
        cli.stream('pipe', 'pipe', 'Pipe.', () => ({ exitCode: 0 })),
        cli.external('hand', 'hand', 'Hand over.', () => ({ exitCode: 0 })),
        cli.read('plain', 'plain', 'Plain.', () => ({ data: {} })),
      ], { translations: { fr: {} } });
      process.exitCode = await program.main(${JSON.stringify(words)});`;
    return spawnSync(process.execPath, ['--input-type=module', '-e', source], {
      encoding: 'utf8', env: { ...process.env, MAELYS_CLI_FORMAT: '', MAELYS_CLI_LANG: '', LC_ALL: lang } });
  };
  let result = run(['help', 'pick']);
  assert.equal(result.status, 0, result.stderr);
  assert.match(result.stdout, /\n  SHELL +Shell\. One of: bash, zsh\.\n/);
  assert.match(result.stdout, /\n  NOTE +Note\. Optional\.\n/);
  // An option that names its value says its choices in a sentence; one that names none spells them in its label.
  assert.match(result.stdout, /\n  --as KIND +Named\. One of: bash, zsh\. Default: bash\.\n/);
  // What an option requires or conflicts with, as C and Python say it: an option with its dashes, an operand
  // as the usage writes it.
  assert.match(result.stdout, /\n  --must TEXT +Must\. Required\.\n/);
  assert.match(result.stdout, /\n  --solo +Solo\. Conflicts with NOTE\.\n/);
  assert(result.stdout.replace(/\s+/g, ' ').includes(' --both Both. Requires --solo. Requires --text. Conflicts with --as. '), result.stdout);
  assert(!result.stdout.includes('--NOTE'));
  assert.match(result.stdout, /\n  --bare bash\|zsh +Bare\.\n/);
  assert.match(result.stdout, /\n  --text TEXT +Text\.\n/);
  // The global options are one sentence that sends to the help of the program, as in C.
  assert(result.stdout.includes("\nGLOBAL OPTIONS\n  Run 'prog --help' for --format, --json, --compact, --non-interactive, --color\n  and the others.\n"), result.stdout);
  assert.match(run(['--help']).stdout, /\n  --progress auto\|always\|never  Show/);
  assert.equal(run(['pick', 'bash', '--as', 'zsh', '--must', 'x']).status, 0);
  assert.equal(run(['pick', 'bash', '--as', 'fish', '--must', 'x']).status, 1);
  const french = run(['help', 'pick'], 'fr_FR.UTF-8').stdout;
  assert.match(french, /\n  SHELL +Shell\. Au choix : bash, zsh\.\n/);
  assert.match(french, /\n  --as KIND +Named\. Au choix : bash, zsh\. Par défaut : bash\.\n/);
  assert.match(french, /\n  NOTE +Note\. Facultatif\.\n/);
  assert.match(french, /\n  --solo +Solo\. Incompatible avec NOTE\.\n/);
  assert(french.replace(/\s+/g, ' ').includes('Both. Exige --solo. Exige --text. Incompatible avec --as.'));
  // A delegate reads no global option: its help says where every word goes.
  result = run(['help', 'hand']);
  assert.equal(result.status, 0, result.stderr);
  assert(result.stdout.includes("\nGLOBAL OPTIONS\n  None is read: every word after 'prog hand' goes to the other program, --help\n  and --format included.\n"), result.stdout);
  for (const name of ['--format', '--json', '--color', '--lang', '--verbose'])
    assert(!result.stdout.includes('\n  ' + name), name);
  assert(run(['help', 'hand'], 'fr_FR.UTF-8').stdout.includes("Aucune n'est lue"));
  // The help of a stream names the global options it takes and the six the parser refuses on it.
  result = run(['help', 'pipe']);
  assert.equal(result.status, 0, result.stderr);
  assert(result.stdout.includes("\nGLOBAL OPTIONS\n  Run 'prog --help' for --non-interactive, --color, --progress, --verbose and\n  --lang. A stream owns stdout: --format, --json, --compact, --pretty, --pager\n  and --field are refused.\n"), result.stdout);
  assert(result.stdout.includes('Pipe. Its output is its own: --format and the other rendering options do not\napply.\n'), result.stdout);
  for (const words of refused) {
    const line = run(['pipe', ...words]);
    assert.equal(line.status, 1, words.join(' '));
    // In C's words, and the hint with them: one text in the three runtimes.
    assert(line.stderr.includes("'pipe' is a stream command and does not support CLI output rendering."), line.stderr);
    assert(line.stderr.includes('Remove rendering flags; stdout is reserved for the declared protocol stream.'), line.stderr);
  }
  // Any other command is sent to --format and the others.
  assert(run(['help', 'plain']).stdout.includes("Run 'prog --help' for --format, --json, --compact, --non-interactive, --color"));
  // Completion offers a stream the global options it takes, and none of the six it refuses.
  const offered = (...words) => run(['__complete', '--', ...words]).stdout.split('\n').filter(Boolean);
  assert.deepEqual(offered('pipe', '--'), ['--non-interactive', '--color', '--progress', '--verbose', '--lang', '--help']);
  assert.deepEqual(offered('pipe', '--f'), []);
  assert.deepEqual(offered('pipe', '--color', ''), ['auto', 'always', 'never']);
  assert.deepEqual(offered('plain', '--f'), ['--format', '--field']);
});

test('help folds at 80 columns, a text beside its label or below a long one', () => {
  const moduleUrl = new URL('../dist/index.js', import.meta.url).href;
  const long = 'A sentence long enough to pass the eighty columns of a line once it is put beside a label, and then some more words.';
  const run = words => {
    const source = `import * as cli from ${JSON.stringify(moduleUrl)};
      const program = new cli.Program('prog', 'Prog', '1', [
        cli.read('wide', 'wide', ${JSON.stringify(long)}, () => ({ data: {} }), { operands: [
          cli.operand('TARGET', ${JSON.stringify(long)})], options: [
          cli.option('--short', ${JSON.stringify(long)}),
          cli.option('--a-name-far-too-long-for-the-column', ${JSON.stringify(long)}, { name: 'VALUE-OF-IT', type: 'string' }),
          cli.option('--name', 'Naïve café: accents are one column each.', { name: 'NOM', type: 'string' })],
          examples: [cli.example('wide target --short --name one --a-name-far-too-long-for-the-column a-value-that-makes-the-line-long', ${JSON.stringify(long)})] }),
      ]);
      process.exitCode = await program.main(${JSON.stringify(words)});`;
    return spawnSync(process.execPath, ['--input-type=module', '-e', source], {
      encoding: 'utf8', env: { ...process.env, MAELYS_CLI_FORMAT: '', MAELYS_CLI_LANG: '', LC_ALL: 'C' } });
  };
  for (const words of [['help', 'wide'], ['--help'], ['help']]) {
    const result = run(words);
    assert.equal(result.status, 0, result.stderr);
    // No line passes the width but a line to copy, which stays whole as in C.
    for (const line of result.stdout.split('\n'))
      assert(line.length <= 80 || line.startsWith('  prog wide target'), line);
  }
  const text = run(['help', 'wide']).stdout;
  // The purpose folds at the margin; a text folds under its own first word, beside the label.
  assert(text.includes('\nA sentence long enough to pass the eighty columns of a line once it is put\nbeside a label, and then some more words.\n'), text);
  assert.match(text, /\n  TARGET  A sentence long enough [^\n]*\n {10}[a-z]/);
  assert.match(text, /\n  --short {5}A sentence long enough [^\n]*\n {14}[a-z]/);
  // A label wider than the column stands alone, its text below, indented by six.
  assert(text.includes('\n  --a-name-far-too-long-for-the-column VALUE-OF-IT\n      A sentence long enough'), text);
  // The line to copy is whole, its sentence folded under it.
  assert(text.includes('\n  prog wide target --short --name one --a-name-far-too-long-for-the-column a-value-that-makes-the-line-long\n      A sentence long enough'), text);
  // The same text in data.text, whatever the format: it does not depend on a window.
  assert.equal(JSON.parse(run(['help', 'wide', '--format', 'json']).stdout).data.text, text);
});

test('help keeps the separator and its operands, and puts [options] before it', () => {
  const moduleUrl = new URL('../dist/index.js', import.meta.url).href;
  const cases = [
    ['launch [--name NAME] [--cwd DIR] [-- PROGRAM [ARG...]]', ['name', 'cwd'], 'launch [options] [-- PROGRAM [ARG...]]'],
    ['spawn [-- PROGRAM [ARG...]]', [], 'spawn [-- PROGRAM [ARG...]]'],
    ['wrap [--env NAME] PROGRAM | wrap [--env NAME] -- PROGRAM [ARG...]', ['env'], 'wrap PROGRAM [options] | wrap [options] -- PROGRAM [ARG...]'],
    ['alt PROGRAM [ARG...] | alt -- PROGRAM [ARG...]', ['env'], 'alt PROGRAM [ARG...] | alt [options] -- PROGRAM [ARG...]'],
    ['pick SHELL --size BYTES [--mode fast|safe] [--tag TEXT...]', ['mode', 'tag'], 'pick SHELL --size BYTES [options]'],
  ];
  for (const [usage, options, shown] of cases) {
    const word = usage.split(' ')[0];
    const source = `import * as cli from ${JSON.stringify(moduleUrl)};
      const program = new cli.Program('prog', 'Prog', '1', [
        cli.read(${JSON.stringify(word)}, ${JSON.stringify(word)}, 'Run.', () => ({ data: {} }), {
          options: ${JSON.stringify(options)}.map(name => cli.option('--' + name, 'Option.', cli.argument('VALUE'))),
          synopsis: ${JSON.stringify(usage)},
        })]);
      process.exitCode = await program.main(['help', ${JSON.stringify(word)}]);`;
    const result = spawnSync(process.execPath, ['--input-type=module', '-e', source], {
      encoding: 'utf8', env: { ...process.env, MAELYS_CLI_FORMAT: '', MAELYS_CLI_LANG: '', LC_ALL: 'C' } });
    assert.equal(result.status, 0, result.stderr);
    assert(result.stdout.includes(`USAGE\n  prog ${shown}\n`), result.stdout);
  }
});
