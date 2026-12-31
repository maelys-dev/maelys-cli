// SPDX-License-Identifier: MPL-2.0
// The user guide (docs/user-guide.md), as c/tests/test_app.c and python/tests/test_maelys_cli.py test it: the
// same declaration, the same member of describe, the same refusals in the same words.
import assert from 'node:assert/strict';
import test from 'node:test';
import * as cli from '../dist/index.js';

const GUIDE = {
  description: ['Prog picks a shell. Run `prog pick <SHELL>`.', 'A *pick* is a choice kept.'],
  start: [
    { text: 'Declare a shell.', literal: { role: 'file', title: '~/.config/prog/shells.conf', language: 'ini', text: '[shell bash]\npath = /bin/bash\n' } },
    { text: 'Pick it.', example: 'pick#first', result: 'It prints `bash`.' },
  ],
  sections: [
    { id: 'picks', title: 'Picks', blocks: [
      { kind: 'paragraph', text: 'Escaped: 2 \\* 3 \\< 7, and a \\` too.' },
      { kind: 'definition', term: 'pick', text: 'A choice kept.' },
      { kind: 'keys', keys: 'Ctrl+G o', text: 'Opens the picker.' },
      { kind: 'example', example: 'pick#second', result: 'It prints `zsh`.' },
      { kind: 'literal', role: 'input', language: 'sh', text: 'ssh host1.example\n' },
      { kind: 'literal', role: 'output', text: 'bash\n' },
      { kind: 'see', section: 'more' },
      { kind: 'see', command: 'later' },
    ] },
    { id: 'more', title: 'More', blocks: [{ kind: 'paragraph', text: 'More.' }] },
  ],
  commands: [{ command: 'pick', usage: ['`--as` names the kind.'], groups: [{ title: 'Choose', options: ['--as', '--text'] }] }],
};
const FRENCH = {
  'Prog picks a shell. Run `prog pick <SHELL>`.': 'Lancez `prog pick <SHELL>` : Prog choisit un shell.',
  'A *pick* is a choice kept.': 'Un *choix* est gardé.',
  'It prints `bash`.': 'Il affiche `bash`.',
};
const KEYED = () => [cli.example('pick bash', 'Pick bash.', 'first'), cli.example('pick zsh --as zsh', 'Pick zsh.', 'second'), cli.example('pick bash --text x', 'No key.')];
// The catalog c/tests/test_app.c declares for its guide (guide_app), with `userGuide` as its guide.
const program = (userGuide, translations = { fr: FRENCH }, examples = KEYED()) => new cli.Program('prog', 'Test Product', '9.9.9', [
  cli.read('pick', 'pick', 'Choices.', () => ({ data: {} }), {
    operands: [cli.operand('SHELL', 'Shell.', { type: 'choice', choices: ['bash', 'zsh'] })],
    options: [cli.option('--as', 'Named.', { name: 'KIND', type: 'choice', choices: ['bash', 'zsh'] }), cli.option('--text', 'Text.', { name: 'TEXT', type: 'string' }),
      cli.flag('--quiet', 'Quiet.'), cli.flag('--trace', 'Trace.', { hidden: true })],
    examples }),
  cli.read('secret', 'secret', 'Hidden.', () => ({ data: {} }), { hidden: true }),
  cli.read('later', 'later', 'Later.', () => ({ data: {} }), { unavailable: 'Not in this build.', examples: [cli.example('later', 'Later.', 'soon')] }),
], { ...(translations ? { translations } : {}), ...(userGuide !== undefined ? { userGuide } : {}) });
const describe = async (target, ...words) => {
  let out = '';
  const write = process.stdout.write.bind(process.stdout);
  process.stdout.write = chunk => { out += chunk; return true; };
  try { assert.equal(await target.main(['describe', ...words, '--format', 'json']), 0); } finally { process.stdout.write = write; }
  return JSON.parse(out).data;
};

test('describe carries the guide, and the key of an example with its example', async () => {
  const target = program(GUIDE), data = await describe(target);
  assert.deepEqual(data['x-maelys-guide'], { version: 1, ...GUIDE });
  assert.deepEqual(Object.keys(data['x-maelys-guide']), ['version', 'description', 'start', 'sections', 'commands']);
  const pick = data.commands.find(command => command.id === 'pick');
  assert.deepEqual(pick.examples[0], { words: ['pick', 'bash'], summary: 'Pick bash.', 'x-maelys-key': 'first' });
  assert.deepEqual(pick.examples[2], { words: ['pick', 'bash', '--text', 'x'], summary: 'No key.' });
  // The catalog form alone carries the guide; the key goes where its example goes.
  const summary = JSON.stringify(await describe(target, '--summary'));
  assert(!summary.includes('x-maelys-guide') && !summary.includes('x-maelys-key'));
  const one = await describe(target, 'pick');
  assert(!('x-maelys-guide' in one));
  assert.equal(one.commands[0].examples[1]['x-maelys-key'], 'second');
  // The same document whatever the language asked for.
  assert.deepEqual(await describe(target, '--lang', 'fr'), data);
  // No guide: nothing of it in describe.
  const plain = await describe(program(undefined, { fr: FRENCH }, [cli.example('pick bash', 'Pick bash.')]));
  assert(!('x-maelys-guide' in plain));
  assert.deepEqual(plain.commands.find(command => command.id === 'pick').examples, [{ words: ['pick', 'bash'], summary: 'Pick bash.' }]);
  // A member the guide does not declare is not written.
  assert.deepEqual((await describe(program({ description: ['Fine.'] })))['x-maelys-guide'], { version: 1, description: ['Fine.'] });
});

test('the help shows the guide, in the texts C and Python expect', async () => {
  // The paragraph that stands alone and the steps in the help of the program, the usage and the options by
  // group in the help of a command (c/tests/test_app.c: test_user_guide_help).
  const target = program({
    "description": [
      "Escaped: 2 \\* 3 \\< 7, and a \\` too; a term *pick*, a parameter <SHELL>, then `prog pick bash --as zsh`.",
      "Second."
    ],
    "start": [
      {
        "text": "Later.",
        "example": "later#soon"
      },
      {
        "text": "See the output.",
        "literal": {
          "role": "output",
          "text": "bash\n\nzsh\n"
        },
        "result": "Two shells."
      },
      {
        "text": "Declare a shell.",
        "literal": {
          "role": "file",
          "title": "~/.config/prog/shells.conf",
          "language": "ini",
          "text": "[shell bash]\npath = /bin/bash\n"
        }
      },
      {
        "text": "Pick it.",
        "example": "pick#first",
        "result": "It prints `bash`."
      }
    ],
    "commands": [
      {
        "command": "pick",
        "usage": [
          "`--as` names the kind.",
          "A second paragraph."
        ],
        "groups": [
          {
            "title": "Choose",
            "options": [
              "--text",
              "--as"
            ]
          }
        ]
      }
    ]
  });
  const show = async (subject, ...words) => {
    let out = '';
    const write = process.stdout.write.bind(process.stdout), saved = { ...process.env };
    process.stdout.write = chunk => { out += chunk; return true; };
    for (const name of ['MAELYS_CLI_FORMAT', 'MAELYS_CLI_LANG', 'LC_ALL', 'LC_MESSAGES', 'LANG']) delete process.env[name];
    try { assert.equal(await subject.main(words), 0); } finally { process.stdout.write = write; Object.assign(process.env, saved); }
    return out;
  };
  // A literal stays on one line, marks are taken away, an escaped character is itself, and an example of a
  // command this build cannot run is followed by the reason.
  const general = await show(target, '--help');
  assert(general.includes("\n\nEscaped: 2 * 3 < 7, and a ` too; a term pick, a parameter SHELL, then\nprog pick bash --as zsh.\n\nGETTING STARTED\n  1. Later.\n       prog later\n     Not available in this build: Not in this build.\n  2. See the output.\n       bash\n\n       zsh\n     Two shells.\n  3. Declare a shell.\n       ~/.config/prog/shells.conf\n         [shell bash]\n         path = /bin/bash\n  4. Pick it.\n       prog pick bash\n     It prints bash.\n\nUSAGE\n"), general);
  const command = await show(target, 'help', 'pick');
  assert(command.includes("\nChoices.\n\n--as names the kind.\n\nA second paragraph.\n\nEXAMPLES\n"), command);
  assert(command.includes("\nOPTIONS\n  Choose\n    --text TEXT  Text.\n    --as KIND    Named. One of: bash, zsh.\n  Other options\n    --quiet      Quiet.\n\nGLOBAL OPTIONS\n"), command);
  // data.text is that text, and the same whatever the format.
  assert.equal(JSON.parse(await show(target, 'help', '--format', 'json')).data.text, general);
  const french = await show(target, '--help', '--lang', 'fr');
  assert(french.includes('\nPREMIERS PAS\n  1. Later.\n') && french.includes('     Indisponible dans cette compilation : Not in this build.\n'), french);
  assert((await show(target, 'help', 'pick', '--lang', 'fr')).includes('\n  Autres options\n    --quiet      Quiet.\n'));
  // No guide: the help of before.
  const plain = program(undefined);
  assert(!(await show(plain, '--help')).includes('GETTING STARTED'));
  assert((await show(plain, 'help', 'pick')).includes('\nOPTIONS\n  --as KIND    Named. One of: bash, zsh.\n  --text TEXT  Text.\n  --quiet      Quiet.\n'));
});

test('a guide that breaks a rule is refused when the program is built, in the words of C', () => {
  const source = 'Prog picks a shell. Run `prog pick <SHELL>`.', translated = { description: [source] };
  const section = (...blocks) => ({ sections: [{ id: 'a', title: 'T', blocks }] });
  const notes = (...groups) => ({ commands: [{ command: 'pick', groups }] });
  const step = members => ({ start: [{ text: 'Pick.', ...members }] });
  const one = { kind: 'paragraph', text: 'One.' };
  const cases = [
    [{}, null, 'guide is empty'],
    [{ description: [] }, null, 'guide is empty'],
    [{ description: ['Run `prog pick.'] }, null, 'description[0] opens a literal with a backtick that does not close'],
    [{ description: ['Run <SHELL now.'] }, null, "description[0] opens a parameter with '<' that does not close"],
    [{ description: ['A *pick is kept.'] }, null, "description[0] opens a term with '*' that does not close"],
    [{ description: ['A *pick `bash`* is kept.'] }, null, 'description[0] holds a mark inside a mark'],
    [{ description: ['A `` is kept.'] }, null, 'description[0] holds an empty mark'],
    [{ description: ['Ends badly\\'] }, null, 'description[0] ends with a backslash'],
    [{ description: ['A\ttab.'] }, null, 'description[0] is empty or holds a control character'],
    [{ description: [''] }, null, 'description[0] is empty or holds a control character'],
    [{ start: [{ text: 'Both.', example: 'pick#first', literal: { role: 'output', text: 'bash\n' } }] }, null, 'start[0] shows an example and a literal'],
    [{ start: [{ example: 'pick#first' }] }, null, 'start[0].text is empty'],
    [step({ example: 'pick' }), null, "start[0].example 'pick' is not COMMAND_ID#KEY"],
    [step({ example: 'nope#first' }), null, "'nope#first' names a command the catalog does not declare"],
    [step({ example: 'secret#first' }), null, "'secret#first' names a hidden command"],
    [step({ example: 'pick#third' }), null, "'pick#third' names a key its command gives to no example"],
    [step({ literal: { text: 'x\n' } }), null, 'start[0].literal has no role'],
    [step({ literal: { role: 'file', text: 'x\n' } }), null, 'is a file without the path that is its title'],
    [step({ literal: { role: 'output', text: 'x\n', title: 'out' } }), null, 'has a title, which a file alone takes'],
    [step({ literal: { role: 'input', language: 'sh```', text: 'x\n' } }), null, 'has a language that is not [a-z][a-z0-9+-]*'],
    [step({ literal: { role: 'output', text: 'a\tb\n' } }), null, 'has a text that is empty or holds a control character'],
    [{ start: null }, null, 'counts entries it does not declare'],
    [{ sections: [{ id: 'Picks', title: 'T', blocks: [one] }] }, null, 'sections[0] has an id that is not [a-z][a-z0-9-]*'],
    [{ sections: [{ id: 'a', title: 'T', blocks: [one] }, { id: 'a', title: 'U', blocks: [one] }] }, null, 'sections[a] is declared twice'],
    [{ sections: [{ id: 'a', title: '', blocks: [one] }] }, null, 'sections[a].title is empty'],
    [{ sections: [{ id: 'a', title: 'T' }] }, null, 'sections[a] has no block'],
    [section({ text: 'No kind.' }), null, 'sections[a].blocks[0] has no kind'],
    [section({ kind: 'definition', term: 'term' }), null, 'blocks[0] lacks a member its kind requires'],
    [section({ kind: 'paragraph', text: 'One.', term: 'term' }), null, 'blocks[0] has a member its kind does not take'],
    [section({ kind: 'see', section: 'a', command: 'pick' }), null, 'points to a section or to a command, one of the two'],
    [section({ kind: 'see' }), null, 'points to a section or to a command, one of the two'],
    [section({ kind: 'see', section: 'nowhere' }), null, "points to the section 'nowhere', which the guide does not declare"],
    [section({ kind: 'see', command: 'secret' }), null, "points to the command 'secret', which is hidden"],
    [section({ kind: 'see', command: 'nope' }), null, "points to the command 'nope', which the catalog does not declare"],
    [{ commands: [{ command: 'pick' }] }, null, 'commands[pick] says nothing'],
    [{ commands: [{ command: 'nope', usage: ['Fine.'] }] }, null, "names the command 'nope', which the catalog does not declare"],
    [{ commands: [{ command: 'secret', usage: ['Fine.'] }] }, null, "names the command 'secret', which is hidden"],
    [{ commands: [{ command: 'pick', usage: ['Fine.'] }, { command: 'pick', usage: ['Fine.'] }] }, null, 'commands[pick] is declared twice'],
    [{ commands: [{ command: 'pick', usage: ['Run `prog pick.'] }] }, null, 'commands[pick].usage[0] opens a literal'],
    [notes({ title: 'G', options: [] }), null, 'commands[pick].groups[0] names no option'],
    [notes({ title: 'G', options: ['--nope'] }), null, 'names the option --nope, which the command does not declare'],
    [notes({ title: 'G', options: ['--trace'] }), null, 'names the option --trace, which is hidden'],
    [notes({ title: 'G', options: ['--as', '--as'] }), null, 'names the option --as, which a group already holds'],
    [notes({ title: 'G', options: ['--as'] }, { title: 'H', options: ['--as'] }), null, 'commands[pick].groups[1] names the option --as, which a group already holds'],
    [notes({ title: '', options: ['--as'] }), null, 'commands[pick].groups[0].title is empty'],
    [translated, { fr: { [source]: 'Prog choisit un shell. Lancez `prog <SHELL>`.' } }, 'without the literals and the parameters of its source'],
    [translated, { fr: { [source]: 'Prog choisit un shell.' } }, 'without the literals and the parameters of its source'],
    [translated, { fr: { [source]: 'Lancez `prog pick <SHELL>.' } }, 'translates the guide text description[0] into one that opens a literal'],
  ];
  for (const [guide, translations, detail] of cases)
    assert.throws(() => program(guide, translations), error => error instanceof TypeError && error.message.includes(detail), detail);
  // A key of an example is a name, once in its command.
  assert.throws(() => program(undefined, null, [cli.example('pick bash', 'Pick bash.', 'First')]), /has an example whose key 'First' is not \[a-z\]\[a-z0-9-\]\*/);
  assert.throws(() => program(undefined, null, [cli.example('pick bash', 'Pick bash.', 'one'), cli.example('pick zsh', 'Pick zsh.', 'one')]), /has two examples with the key 'one'/);
});

// The text for agents (C: maelys_cli_app_t.agent_guidance) and the tables of translations, which a manual page
// reads beside the contract, as python/tests/test_maelys_cli.py tests them.
const GUIDANCE = 'STORE\n  The store lives in ~/.local/share/prog and this sentence is long enough to pass the width of a line so that it folds under its own indentation.\n\nLast line.\n';
const small = options => new cli.Program('prog', 'P', '1', [cli.read('a', 'a', 'A.', () => ({ data: {} }))], options);
const run = async (target, ...words) => {
  let out = '';
  const write = process.stdout.write.bind(process.stdout);
  process.stdout.write = chunk => { out += chunk; return true; };
  const saved = { ...process.env };
  for (const name of ['MAELYS_CLI_FORMAT', 'MAELYS_CLI_LANG', 'LC_ALL', 'LC_MESSAGES', 'LANG']) delete process.env[name];
  try { assert.equal(await target.main(words), 0); } finally { process.stdout.write = write; Object.assign(process.env, saved); }
  return out;
};

test('the text for agents closes the general help, and describe carries it with the translations', async () => {
  const target = small({ agentGuidance: GUIDANCE, translations: { fr: { [GUIDANCE]: 'DÉPÔT\n  Ici.\n' } } });
  const help = await run(target, '--help');
  assert(help.endsWith('never from this text.\n\nSTORE\n'
    + '  The store lives in ~/.local/share/prog and this sentence is long enough to\n'
    + '  pass the width of a line so that it folds under its own indentation.\n\nLast line.\n'), help);
  assert((await run(target, '--help', '--lang', 'fr')).endsWith('\n\nDÉPÔT\n  Ici.\n'));
  assert(!(await run(target, 'help', 'a')).includes('STORE'));
  const data = JSON.parse(await run(target, 'describe', '--format', 'json')).data;
  assert.equal(data['x-maelys-guidance'], GUIDANCE);
  assert.deepEqual(data['x-maelys-translations'], { version: 1, canonical: 'en', languages: { fr: { [GUIDANCE]: 'DÉPÔT\n  Ici.\n' } } });
  const summary = JSON.parse(await run(target, 'describe', '--summary', '--format', 'json')).data;
  assert(!('x-maelys-guidance' in summary) && !('x-maelys-translations' in summary));
  // None declared: the help ends on AGENTS and describe says nothing of either.
  const plain = small({});
  assert((await run(plain, '--help')).endsWith('never from this text.\n'));
  const bare = JSON.parse(await run(plain, 'describe', '--format', 'json')).data;
  assert(!('x-maelys-guidance' in bare) && !('x-maelys-translations' in bare));
  // A canonical language of its own is said, tables or not, as C and Python say it.
  assert.deepEqual(JSON.parse(await run(small({ canonicalLanguage: 'fr' }), 'describe', '--format', 'json')).data['x-maelys-translations'],
    { version: 1, canonical: 'fr', languages: {} });
  for (const agentGuidance of ['A\ttab.', 'Bell\x07.', 3])
    assert.throws(() => small({ agentGuidance }), /agent guidance is lines of text/);
});
