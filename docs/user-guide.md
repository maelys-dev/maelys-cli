# The user guide of a program

Status: **draft contract, version 1, nothing implemented.** It says what a
product declares, what `describe` carries, what is refused, and what the
three renderings show. It is written before the code so that the form can
be corrected while it costs nothing. The decisions still open are listed at
the end.

## Purpose

A product describes how it is used once, in its catalog, and three
renderings follow from that one declaration:

- the help of the terminal, to start: what the program is for, a first
  action, its result;
- the manual page, to understand: the same start, then the product's own
  chapters, then the reference;
- the MDX page, to read by section on a site: the manual, block for block.

A program that declares no guide is rendered exactly as before, byte for
byte, in the three renderings and in `describe`.

## Names

| Where | Name |
| --- | --- |
| C | `.user_guide` of `maelys_cli_app_t`, a `maelys_cli_guide_t` |
| Python | `user_guide=` of `Program`, built by `cli.guide(...)` |
| Node | `userGuide` of the program options, built by `cli.guide(...)` |
| `describe` | `x-maelys-guide`, an object with `version: 1` |

The parameter is not called `guide`: in Python and in Node that name is
already the one-line summary (C's `.summary`), and it keeps that meaning.
`user_guide` stands beside `agent_guidance`: one is for the people who use
the program, the other for the agents that drive it.

`summary` stays the line under the program's name and `agent_guidance`
stays what it is. The guide is a third thing and replaces neither.

## What a guide holds

Every member is optional; an empty guide is refused (see "Refusals").

| Member | Content |
| --- | --- |
| `description` | Paragraphs. The first stands alone: the help shows it by itself. |
| `start` | Steps, in order: the shortest way to a first result. |
| `sections` | The product's chapters, in the product's order, under its titles. |
| `commands` | For a command: how it is used, and its options grouped by task. |

### A step

| Member | Rule |
| --- | --- |
| `text` | Required. What to do, in the imperative. |
| `example` | A reference to a catalog example (below). Not with `literal`. |
| `literal` | A literal block (below). Not with `example`. |
| `result` | What the reader sees when the step worked. |

### A section

| Member | Rule |
| --- | --- |
| `id` | Required. `[a-z][a-z0-9-]*`, unique in the guide. Never translated: references and MDX anchors are made of it. |
| `title` | Required. The product's words, translated like any catalog text. |
| `blocks` | Required, at least one, in order. |

### A block

| `kind` | Members | What it is |
| --- | --- | --- |
| `paragraph` | `text` | Prose. |
| `definition` | `term`, `text` | A term and what it means. |
| `keys` | `keys`, `text` | A shortcut and what it does. `keys` is literal. |
| `example` | `example`, `result`? | An example of the catalog, by reference. |
| `literal` | `role`, `text`, `language`?, `title`? | Text shown as written, never run, never translated. |
| `see` | `section` or `command` | A pointer to a section, by `id`, or to a command, by identifier. |

The `role` of a literal says what the reader is looking at, since the three
are easy to confuse:

- `file`: the content of a file; `title` is its path;
- `input`: what is typed into another program than this one (a shell
  command of another tool, a line of a configuration prompt);
- `output`: what the program prints.

A line of the product itself is never a `literal`: it is an `example` of
the catalog, which the catalog validation parses. `language` (`ini`, `sh`,
`json`…) is a hint for the MDX fence and nothing else.

### A command's notes

| Member | Rule |
| --- | --- |
| `command` | Required. The identifier of a declared command, once in the guide. |
| `usage` | Paragraphs shown after the purpose: what the synopsis alone does not say. |
| `groups` | Editorial groups: a `title` and `options`, the long names of options of that command. |

A group here only orders the help. It is unrelated to `.group` of an
option, which is a constraint of the parser (all given or none), and the
parser never reads the guide. An option in no group stays visible, after
the groups, in its declared order, under the framework's `Other options`.

## References to examples

An example of the catalog may carry a key: `.key` in C, `key=` in Python,
`key` in Node, `[a-z][a-z0-9-]*`, unique among the examples of its command.
A guide names an example as `COMMAND_ID#KEY`, for instance
`note.write#plan`. The reference survives a reordering of the
examples and a rewording of the line. The words of the example are never
copied into the guide: the rendering reads them from the catalog.

In `describe` the key is the member `x-maelys-key` of the example object,
which the contract allows on every object of the document. An example
without a key is written exactly as today.

An example is rendered once in a given place: once in the start, once in a
section, once under its command. The same example may appear in several of
those places.

## Marks inside a text

The texts of a guide, and only those, may carry three marks. The texts the
catalog already has (purposes, summaries of options) are not parsed for
them, so that nothing existing changes.

| Written | Means | Terminal | Manual | MDX |
| --- | --- | --- | --- | --- |
| `` `--apply` `` | literal: typed or read as is | as written | bold | inline code |
| `<FILE>` | parameter: the reader replaces it | `FILE` | italic | emphasis |
| `*plan*` | term being defined | as written | italic | strong |

- A backslash keeps the next character as it is: `` \` ``, `\<`, `\*`,
  `\\`.
- Marks do not nest, and a mark closes in the text that opened it.
- The product writes no roff, no JSX and no ANSI sequence; a text holding
  a control character is refused, as every catalog text is.
- A translation is the whole text, marks included. It must carry the same
  literals and the same parameters as its source, each as many times: the
  catalog validation checks it as it checks the conversions of a template.
  A term is translated freely.

The terminal shows no mark and adds no decoration it cannot remove:
`data.text` of `help --format json` is the same text without color.

## Transport

The catalog form of `describe` carries the guide as `x-maelys-guide`. The
summary form, `--summary --prefix` and `describe COMMAND_ID` do not, as
they do not carry `x-maelys-translations`. The guide is written in the
canonical language of the catalog, whatever `--lang` says; its translations
travel in `x-maelys-translations`, each text being its own key, like every
other text of the catalog.

```json
"x-maelys-guide": {
  "version": 1,
  "description": [
    "maelys-hello shows what a program built on libmaelys_cli does: it greets, lists records and writes a note, and every command answers in text or in JSON.",
    "A command that changes something shows a *plan* first: what it would do, and nothing done. `--apply` does it."
  ],
  "start": [
    {"text": "Greet someone.", "example": "greet#first",
     "result": "It prints `Hello, Ada!`."},
    {"text": "Plan a note.", "example": "note.write#plan",
     "result": "It says what it would write. No file is created."},
    {"text": "Write it.", "example": "note.write#apply",
     "result": "The file holds `hello`."}
  ],
  "sections": [
    {"id": "plans", "title": "Plans and applications", "blocks": [
      {"kind": "definition", "term": "plan",
       "text": "What a command would change, shown before anything changes."},
      {"kind": "example", "example": "note.write#plan"},
      {"kind": "literal", "role": "output",
       "text": "Plan only; add --apply to write the note.\n"},
      {"kind": "see", "command": "note.write"}
    ]},
    {"id": "json", "title": "Reading the answers in JSON", "blocks": [
      {"kind": "paragraph",
       "text": "`--format json` gives one object; `--format jsonl` gives one object per record."},
      {"kind": "example", "example": "list#first-two",
       "result": "Two lines, each a record."},
      {"kind": "see", "section": "plans"}
    ]}
  ],
  "commands": [
    {"command": "limits",
     "usage": ["Every option is optional and is echoed with the type the catalog gives it. `--strict` needs `--level`; `--lenient` excludes it."],
     "groups": [
       {"title": "Ceilings", "options": ["--memory", "--wall-time"]},
       {"title": "Checks", "options": ["--level", "--strict", "--lenient", "--digest"]}
     ]}
  ]
}
```

A generic agent ignores the member, as the contract says of every `x-`
member, and builds its lines from `input` as before. The guide drives
neither the parser nor the completion: a section title is not a word of
`help` and is never a candidate.

## Refusals

A guide is validated with the catalog, at startup, before anything runs,
and the message names the member at fault. The manual generator applies
the same rules to a catalog it reads from a file. Refused:

- a guide with no member, a section with no block, a group with no option,
  a text that is empty;
- two sections with the same `id`, an `id` or a key that is not
  `[a-z][a-z0-9-]*`, two examples of a command with the same key;
- a reference to a command that is not declared or is hidden, to an example
  key the command does not have, to a section that does not exist;
- a command named twice under `commands`; an option named in two groups, or
  that the command does not declare, or that is hidden;
- a step with both `example` and `literal`; a literal without a `role`, or
  with a `role` other than the three; a `file` without a `title`;
- a mark that does not close, a mark inside a mark;
- a translation that does not carry the literals and parameters of its
  source;
- a control character in any text but the newlines of a `literal`.

A command that this build cannot run may be referenced: whether it is
available depends on the build, not on the catalog. Its example is then
rendered with the reason it is unavailable, as its help is, and never as a
line that works.

## Sizes and memory

No text of a guide is cut, in any runtime: there is no bound on the length
of a text, on the number of blocks or on the number of sections other than
memory, and a rendering that cannot allocate fails instead of writing a
part. In C the guide is data of the catalog: it is read where the product
declared it, never copied and never freed by the library, and it must live
as long as the application does, like `commands`.

## Compatibility

- **No guide.** Help, manual page, MDX and `describe` are what they were
  for the same catalog and the same versions, byte for byte.
- **A generator older than the guide.** It reads the members it knows and
  ignores `x-maelys-guide`: the page is the one of before.
- **A `version` this generator does not know.** The whole page is the one
  of before, with one line on stderr saying so. No member of an unknown
  version is read.
- **A version 1 that breaks a rule above.** The generator fails, names the
  member, and writes nothing on stdout.
- **C sources.** `.user_guide` is appended to `maelys_cli_app_t` and `.key`
  to `maelys_cli_example_t`; zero means none; no macro changes its argument
  list. A catalog recompiled against the new headers keeps its meaning.
  An object compiled against the old headers and linked to the new library
  is not supported, as for every member appended so far: the library is
  static and a product builds it with its own headers.
- **The contract.** No standard member of `describe` is added, removed or
  reshaped; the conformance kit runs unchanged.

## Where each part is shown

### `PROGRAM --help` and `PROGRAM help`

With a guide, after the first line: the first paragraph of `description`,
then `GETTING STARTED` with the steps numbered, each with its line to copy
and its result. Then the help of today, unchanged and in its order: USAGE,
the paragraph of the default command, COMMANDS, GLOBAL OPTIONS, AGENTS.
The sections of the guide are not in the help: they are the manual's.

Expected for `maelys-hello --help`, at 80 columns (the first 20 lines; what
follows is the help of today):

```text
maelys-hello 0.1.0 - reference CLI built on libmaelys_cli

maelys-hello shows what a program built on libmaelys_cli does: it greets, lists
records and writes a note, and every command answers in text or in JSON.

GETTING STARTED
  1. Greet someone.
       maelys-hello greet Ada
     It prints Hello, Ada!.
  2. Plan a note.
       maelys-hello note write /tmp/note.txt --content hello
     It says what it would write. No file is created.
  3. Write it.
       maelys-hello note write /tmp/note.txt --content hello --apply
     The file holds hello.

USAGE
  maelys-hello COMMAND [OPERANDS] [options]
  maelys-hello help COMMAND  one command, its options and examples
  ...
```

### `PROGRAM COMMAND --help` and `PROGRAM help COMMAND_ID`

The synopsis and the sentence of the effect stay first. `usage` follows the
purpose. EXAMPLES shows every example of the command, as today. Under
OPTIONS the groups come in their order, each under its title, then the
options in no group.

Expected for `maelys-hello limits --help`:

```text
USAGE
  maelys-hello limits [options]

Echo typed option values.

Every option is optional and is echoed with the type the catalog gives it.
--strict needs --level; --lenient excludes it.

EXAMPLES
  maelys-hello limits --level high --memory 512M --tag build --tag nightly
      Echo four typed values, one option being repeated.

OPTIONS
  Ceilings
    --memory BYTES           Memory ceiling; K/M/G accepted. Default: 1G.
    --wall-time DURATION     Deadline with a unit such as 30s or 5m. Default:
                             10m.
  Checks
    --level low|high         Verbosity level. Default: low.
    --strict                 Refuse defaults. Requires --level.
    --lenient                Accept defaults. Conflicts with --strict.
    --digest HEX             Expected SHA-256 digest.
  Other options
    --offset N               Signed adjustment. Default: 0.
    --tag TEXT (repeatable)  Free label; repeatable.

GLOBAL OPTIONS
  ...
```

### The manual page

NAME and SYNOPSIS are unchanged. With a guide:

1. DESCRIPTION holds the paragraphs of `description`, once, and nothing
   else. The framework's sentences that open it today (the default command,
   the contract, `describe`) keep their wording and move: the rules of the
   line to SYNTAX, what concerns agents to NOTES.
2. GETTING STARTED holds the steps.
3. The product's sections follow, in the product's order.
4. SYNTAX, COMMANDS, GLOBAL OPTIONS, EXIT STATUS, ENVIRONMENT, NOTES and
   SEE ALSO close the page, in that order. Under COMMANDS a command shows
   its `usage`, its options by group and its own examples. EXAMPLES, which
   listed every example of the program, is no longer written: no section is
   ever empty and no example is listed twice in the reference.

Literals are bold, parameters italic, definitions and shortcuts are tagged
paragraphs, a line to copy is never filled or hyphenated, and a text that
starts with a dot or a quote, or holds a backslash, reaches roff protected.

Expected for `maelys-hello`, rendered as text:

```text
GETTING STARTED
       1. Greet someone.

              maelys-hello greet Ada

          It prints Hello, Ada!.

       2. Plan a note.

              maelys-hello note write /tmp/note.txt --content hello

          It says what it would write. No file is created.

PLANS AND APPLICATIONS
       plan   What a command would change, shown before anything changes.

              maelys-hello note write /tmp/note.txt --content hello

              Plan only; add --apply to write the note.

       See maelys-hello note write under COMMANDS.
```

### MDX

The same blocks, in the same order, through the function that builds the
manual page. A section of the guide is a heading whose anchor is its `id`,
so a link survives a translation of the title. Text is escaped: `<`, `{`,
a backtick, `|`, `[` and a line starting with `import` or `export` are
text, never a component or a statement. `--body-only` writes no level-1
heading, no frontmatter and no import.

Expected for `--format mdx --body-only`:

````mdx
## Getting started

1. Greet someone.

   ```sh
   maelys-hello greet Ada
   ```

   It prints `Hello, Ada!`.

## Plans and applications {#plans}

**plan**: what a command would change, shown before anything changes.

```sh
maelys-hello note write /tmp/note.txt --content hello
```

```text
Plan only; add --apply to write the note.
```

See [`maelys-hello note write`](#command-note-write).
````

## Where it is proven

No program is added to prove the guide. It is declared where the three
runtimes already meet:

- `maelys-hello`, which C, Python and Node already share and the checks
  already compare, declares the guide above: it is the example a product
  copies, and what the expected renderings of this page are taken from.
- The test catalogs that exist (`default_surface`, `catalog_surface`, the
  completion surface, the language tests) carry the cases `maelys-hello`
  has no use for: a default command, a French canonical catalog with an
  English table, a shortcut, a file to edit, a hidden and an unavailable
  command, every refusal.

Nothing of a real product, its machines, its paths or its texts, is in
either.

## Open decisions

1. **The name.** `user_guide` / `userGuide` / `x-maelys-guide`, as above,
   or another word, since `guide` is taken in Python and Node.
2. **The three marks.** Backticks, `<…>` and `*…*`, or another spelling.
   They become a public format with version 1.
3. **The help of a program with a guide.** Whether GETTING STARTED goes
   before USAGE, as above, which moves the list of commands down the
   screen.
4. **EXAMPLES in the manual page.** Dropped when a guide is declared, as
   above, or kept for the examples no section shows.
5. **Proof of the MDX.** Compiling the page needs an MDX compiler, which
   the repository does not have: a pinned development dependency of the
   Node package, or that proof made where the site is built.
6. **Parity of what already exists.** `agent_guidance` and
   `x-maelys-guidance` exist in C only, and Node does not write
   `x-maelys-translations`: brought to parity in this work, or left as is.
