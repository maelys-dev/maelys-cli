#!/usr/bin/env node
// SPDX-License-Identifier: MPL-2.0
// Exactly the C fixture declarations, exercising the independent Node parser.
import { readFileSync, appendFileSync } from 'node:fs';
import * as cli from '../dist/index.js';
const isDefault = process.argv[2] === '--default-fixture';
if (isDefault) process.argv.splice(2, 1);
const commands = JSON.parse(readFileSync(new URL('../../conformance/fixtures/' + (isDefault ? 'default_surface' : 'catalog_surface') + '.json', import.meta.url)));
for (const command of commands) command.handler = i => {
  if (isDefault && process.env.DEFAULT_SURFACE_TRACE) appendFileSync(process.env.DEFAULT_SURFACE_TRACE, command.id + '\n');
  if (isDefault) {
    if (command.id === 'show') {
      const label = String(i.option('--label', ''));
      if (label.startsWith('!')) throw new cli.Failure('PRECONDITION_FAILED', 'Label ' + label + ' is reserved.', "Choose a label that does not start with '!'.");
      return { data: { label, level: i.option('--level', ''), file: i.operands[0] ?? '' } };
    }
    if (command.id === 'list') { const value = i.option('--limit'); return { data: { limit: value === null ? '' : String(value) } }; }
    if (command.id === 'save') return { data: { mode: i.apply ? 'apply' : 'plan', changed: false } };
    process.stdout.write('watching\n'); return 0;
  }
  if (command.id === 'refuse') throw new cli.Failure('VALIDATION_FAILED', 'The surface configuration is refused.', 'Fix the surface configuration.',
    [{ code: 'SURFACE_KEY', path: ['surface', 'keys', 2], message: "Unknown key 'colour'." }], { 'x-surface-revision': 7 });
  if (command.id === 'bound') {
    const fingerprint = new cli.Fingerprint().add('surface', 'bound').finish(); i.expect(fingerprint);
    return { data: { mode: i.apply ? 'apply' : 'plan', fingerprint } };
  }
  if (command.outputMode === 'protocol-stream') return 0;
  if (command.outputMode === 'json-records') return { data: { count: 0, records: [] } };
  return { data: {} };
};
// The texts of the default fixture in French, the table python/tests/default_surface.py declares: the three
// runtimes render the same help from the same declaration, which scripts/typescript-parity-check.py compares.
// The text for agents, as c/tests/default_surface.c declares it.
const AGENT_GUIDANCE = "FILES\n  default-surface reads no file of its own: what it shows is the file its line names, and nothing is kept between two runs.\n\nA label that starts with '!' is reserved.";
const FRENCH = {
  "a program whose lines may name no command": "un programme dont les lignes peuvent ne nommer aucune commande",
  "Show a file, the default command.": "Montrer un fichier ; c'est la commande par défaut.",
  "List the entries.": "Lister les entrées.",
  "Save a text; plans by default.": "Enregistrer un texte ; planifie par défaut.",
  "File to show.": "Fichier à montrer.",
  "Label of what is shown.": "Étiquette de ce qui est montré.",
  "How many lines.": "Combien de lignes.",
  "Maximum number of entries.": "Nombre maximal d'entrées.",
  "Text to save.": "Texte à enregistrer.",
  "Label %s is reserved.": "L'étiquette %s est réservée.",
  "Choose a label that does not start with '!'.": "Choisissez une étiquette qui ne commence pas par '!'.",
  "A line that names no command shows a file: `default-surface -- <FILE>`.": "Une ligne qui ne nomme aucune commande montre un fichier : `default-surface -- <FILE>`.",
  "A *label* names what is shown.": "Une *étiquette* nomme ce qui est montré.",
  "Show a file.": "Montrez un fichier.",
  "Nothing is saved: `--apply` does it.": "Rien n'est enregistré : `--apply` le fait.",
  "Labels": "Étiquettes",
  "Show a file under a label.": "Montrer un fichier sous une étiquette.",
  "Plan the text: nothing is saved.": "Planifier le texte : rien n'est enregistré.",
  [AGENT_GUIDANCE]: "FICHIERS\n  default-surface ne lit aucun fichier qui lui soit propre : il montre le fichier que sa ligne nomme, et rien n'est gardé d'une exécution à l'autre.\n\nUne étiquette qui commence par '!' est réservée."
};
// A user guide with every kind of block (docs/user-guide.md), the one c/tests/default_surface.c declares. The
// examples it names come with their keys from the generated catalog.
const USER_GUIDE = {
  "description": [
    "A line that names no command shows a file: `default-surface -- <FILE>`.",
    "A *label* names what is shown."
  ],
  "start": [
    {
      "text": "Show a file.",
      "example": "show#file",
      "result": "Its label and its level are printed."
    },
    {
      "text": "Plan a text.",
      "example": "save#plan",
      "result": "Nothing is saved: `--apply` does it."
    },
    {
      "text": "Give a label its color.",
      "literal": {
        "role": "file",
        "title": "~/.config/default-surface/labels.conf",
        "language": "ini",
        "text": "[label draft]\ncolor = blue\n"
      },
      "result": "`default-surface show notes.txt --label draft` then shows it in blue."
    }
  ],
  "sections": [
    {
      "id": "labels",
      "title": "Labels",
      "blocks": [
        {
          "kind": "definition",
          "term": "label",
          "text": "A name for what is shown, written after `--label`."
        },
        {
          "kind": "keys",
          "keys": "q",
          "text": "Quits."
        },
        {
          "kind": "example",
          "example": "show#labelled",
          "result": "The label is `draft`."
        },
        {
          "kind": "literal",
          "role": "file",
          "title": "~/.config/default-surface/labels.conf",
          "language": "ini",
          "text": "[label draft]\ncolor = blue\n"
        },
        {
          "kind": "literal",
          "role": "input",
          "language": "sh",
          "text": "cat notes.txt\n"
        },
        {
          "kind": "literal",
          "role": "output",
          "text": "label: draft\n"
        },
        {
          "kind": "see",
          "section": "saving"
        },
        {
          "kind": "see",
          "command": "save"
        }
      ]
    },
    {
      "id": "saving",
      "title": "Saving",
      "blocks": [
        {
          "kind": "paragraph",
          "text": "A text is planned first, then saved. 2 \\* 3 \\< 7."
        },
        {
          "kind": "example",
          "example": "save#apply"
        }
      ]
    }
  ],
  "commands": [
    {
      "command": "show",
      "usage": [
        "`--label` names what is shown; `--count` and `--level` shape it."
      ],
      "groups": [
        {
          "title": "Name",
          "options": [
            "--label"
          ]
        },
        {
          "title": "Shape",
          "options": [
            "--count",
            "--level"
          ]
        }
      ]
    }
  ]
};
const PROGRAM = new cli.Program(isDefault ? 'default-surface' : 'catalog-surface', isDefault ? 'Default surface' : 'Catalog surface', '1.0.0', commands,
  isDefault ? { guide: 'a program whose lines may name no command', translations: { fr: FRENCH }, userGuide: USER_GUIDE, agentGuidance: AGENT_GUIDANCE,
    defaultCommand: process.env.DEFAULT_SURFACE_DEFAULT === 'none' ? undefined : process.env.DEFAULT_SURFACE_DEFAULT || 'show' } : {});
process.exitCode = await PROGRAM.main();
