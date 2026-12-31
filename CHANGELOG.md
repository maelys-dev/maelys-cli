# Changelog

## 0.17.0 - 2026-12-31

The user guide: a product says once, in its catalog, how it is used, and
its help, its manual page and its MDX page render it, the same from a C, a
Python and a Node program. With it, the three runtimes are brought to
write the same help and the same extension members. No contract member
moves: the guide travels as an extension member of `describe`, and a
program that declares none renders what it rendered. `docs/migration.md`
says what a consumer meets.

- A program may declare a user guide: how it is used, for the people who
  use it, written once in its catalog (`docs/user-guide.md`). C:
  `.user_guide` of `maelys_cli_app_t`, a `maelys_cli_guide_t` filled with
  the `MAELYS_CLI_GUIDE_*` macros; Python: `user_guide=` of `Program`;
  Node: `userGuide` of the program options. A guide holds a description,
  the steps of a start, the product's sections and its notes on commands.
  Its prose may carry three marks: `` `literal` ``, `<PARAMETER>` and
  `*term*`. An example gains a key (`.key`, `key=`, the third argument of
  `example()`), by which a guide names it as `COMMAND_ID#KEY`. The catalog
  validation refuses a guide that breaks a rule, naming the member, with
  the same sentence in the three runtimes. The catalog form of `describe`
  carries the guide as the extension member `x-maelys-guide`, with
  `version: 1`, and the key of an example as `x-maelys-key`; no standard
  member moves, and a program that declares no guide writes what it wrote.
- The help shows the user guide, with the same text in the three runtimes.
  `PROGRAM --help` opens on the first paragraph of its description and on
  GETTING STARTED: the steps numbered, each with its line to copy or its
  literal and what the reader sees when it worked, before USAGE and the
  help of before. `PROGRAM help COMMAND_ID` adds what the guide says of the
  usage of the command under its purpose, and orders its options under the
  titles of their groups, those in no group under `Other options`. The
  marks of the prose are taken away, the words of a literal stay on one
  line, and an example of a command this build cannot run is followed by
  the reason. A program without a guide shows the help it showed. Two
  texts join the French table.
- `maelys-cli-man` renders the user guide in the manual page and in MDX.
  The page opens on what the product says: DESCRIPTION is the guide's
  paragraphs, GETTING STARTED its steps, then its sections under their own
  titles, then SYNTAX with the rule of the default command and the
  reference; a command shows what the guide says of its usage, and its
  options under the titles of their groups. The sentence of the contract
  that opened DESCRIPTION becomes the first of NOTES. A literal is bold in
  roff and code in MDX, a parameter italic and emphasised, a term italic
  and strong. In MDX a section is under an anchor made of its id, which a
  link names in every language. The tool checks the guide as the catalog
  validation does: one that breaks a rule gives no page and stderr names
  the member; one of a version it does not know is left out whole, with a
  line on stderr. The page is the same from a C, a Python and a Node
  program, in English and in French: `make man-check` compares C and
  Python, `make typescript-parity-check` the three. A catalog without a
  guide gives the page it gave. Three texts join the
  French table.
- `maelys-hello`, the reference program, declares a user guide in its three
  versions (`c/examples/hello/main.c`, `python/examples/hello.py`,
  `typescript/examples/hello.mjs`), word for word the same: the example a
  product copies. Its Node version gains the examples of `limits`,
  `note write` and `list` that the two others declared.
- A paragraph of an MDX page that starts with `import` or `export` is
  written so that MDX does not read it as a statement of the module.
- The Node runtime accepts the example of a command this build cannot run,
  as C and Python do: it refused the catalog when the program was built.
- Python and Node programs may declare the text that closes the general
  help, as C programs do with `.agent_guidance`: `agent_guidance=` of
  `Program` in Python, `agentGuidance` of the program options in Node. Each
  of its lines is a paragraph wrapped at that line's own indentation, a
  table translates it whole, and the catalog form of `describe` carries it
  as `x-maelys-guidance`, which the manual page writes under NOTES.
- The Node runtime writes `x-maelys-translations` in the catalog form of
  `describe`, as C and Python do: the tables a product declares, and its
  canonical language. Without it the manual page of a Node program could
  only be written in its canonical language.

- The Node help is the help C and Python write, section for section and
  line for line: the program, its version and its summary on the first
  line, USAGE, the sentence of the default command, COMMANDS with the
  built-in ones named in a line, GLOBAL OPTIONS and AGENTS for a program;
  the usage, the purpose with the sentence of the effect, EXAMPLES,
  DEFAULT COMMAND, OPERANDS, OPTIONS and one sentence for the global
  options for a command; each command with its usage for a family. It had
  a layout of its own: the product name alone on the first line, every
  global option under the OPTIONS of each command, the examples last,
  `(repeatable)` and the sentence of the effect missing, an example
  written without shell quoting. `make typescript-parity-check` now
  compares `data.text` of `help` between the three runtimes, in English
  and in French.
- `make` reads the headers of the tree before those the caller's
  `CPPFLAGS` names. Where `CPPFLAGS` named a directory holding an installed
  copy of the library, as Homebrew's `-I/opt/homebrew/include` does, every
  build and check compiled against the installed public headers, silently.
- The Python runtime answers `COMMAND --help --lang TAG` in that language,
  as C and Node do and as `help COMMAND --lang TAG` did: the help
  invocation the line becomes lost the language it asked for, and answered
  in the language of the environment.

## 0.16.3 - 2026-12-28

Corrections of help, completion and one refusal text, so that the three
runtimes say the same thing of a command. No contract member moves:
`describe`, the parser's decisions and the exit codes are unchanged. The
text of help changes, and the message of one refusal in Python and Node.

- The help of a command names the words an operand takes: an operand
  declared as a choice shows `One of: bash, zsh, fish.` after its summary,
  in the three runtimes and in the manual page. An option already spelled
  its choices in its label; an operand's label is its name, so the help said
  nothing of them.
- An option that names its value and takes one of a few words says them the
  same way: `--as KIND  Output kind. One of: bash, zsh. Default: bash.`.
  Labelled by its name, it showed no choice at all. An option that names no
  value keeps them in its label, and says them once. The manual page
  follows the same rule: it labelled such an option by its choices and
  dropped the name the usage writes. The Node help now spells the choices
  of an option too, where it showed `--format VALUE`.
- The help of a stream command no longer sends its reader to `--format`
  and `--json`, which a stream refuses. Under GLOBAL OPTIONS, C and Python
  name the global options a stream takes (`--non-interactive`, `--color`,
  `--progress`, `--verbose`, `--lang`) and the six it refuses (`--format`,
  `--json`, `--compact`, `--pretty`, `--pager`, `--field`); the Node
  runtime, which lists the global options under OPTIONS, leaves those six
  out.
- The help of a delegate no longer sends its reader to `--format` either.
  A delegate reads no global option: every word after its pattern goes to
  the other program, `--help` included. Its help says so under GLOBAL
  OPTIONS, in the three runtimes, and the Node runtime lists none. Three
  texts join the French table.
- A stream command refused a rendering option in two texts: C said
  `'ID' is a stream command and does not support CLI output rendering.`,
  Python and Node `Command 'ID' owns its stdout and refuses --format.`,
  each with its own hint. The three runtimes now say it in C's words, hint
  included; `error.issues` names the option as before. Two texts leave the
  French table.
- Completion offers a stream command the global options it takes
  (`--non-interactive`, `--color`, `--progress`, `--verbose`, `--lang`,
  `--help`), in the three runtimes and in the static scripts of the Python
  module. It offered none, though a stream refuses only the six rendering
  options. A static script generated before this release keeps the former
  behaviour until it is regenerated.
- The Node help folds at 80 columns, as C folds what goes into `data.text`:
  a text beside its label, or below a label wider than 28 columns, and a
  line to copy whole. It wrote every entry on one line, whatever its
  length, in columns of a fixed width.
- The C help writes a list of choices whole. An option that names no value
  lost the end of its choices past 160 bytes of label, and the sentence
  `One of: ...` past 1024 bytes, with nothing to say so; Python and Node
  never cut them.
- The help names what an option conflicts with as `describe` does: an
  option with its dashes, an operand as the usage writes it. C wrote
  `Conflicts with --COMMAND_ID.` for an operand, where Python wrote
  `Conflicts with COMMAND_ID.`. C also names every option an option
  requires, those of `.depends_on_all` after the one of `.depends_on`,
  where it named the first only.
- The Node help says of an option what C and Python say beside its label:
  its default, `Required.`, what it requires and what it conflicts with;
  and `Optional.` of an operand that is. It wrote the summary alone.

## 0.16.2 - 2026-12-27

The pin of agent-cli-spec v2.24.0 and a fix of the Python help. No contract
member moves.

- Pins agent-cli-spec v2.24.0. Its section 6 now says what the help of a
  command keeps of the synopsis: pattern words, operands, required options
  and `--` with what follows stay in order, optional options may leave for
  a word such as `[options]` placed before `--`, and how the line is laid
  out and folded is the implementation's. The three runtimes already
  rendered it so; the kit's new check passes on the ten programs with no
  change to a rendering rule.
- Python: the help of `help` and of `version` shows `| --help` and
  `| --version`, as C and Node do. The usage of help was computed before the
  program wrote the usage of these two commands, and kept the first.

## 0.16.1 - 2026-12-27

The usage of `help` on a command that takes a program after `--`, and two
pins. No contract member moves.

- The usage `help COMMAND` shows keeps the separator `--` and the operands
  after it. A synopsis written by the product that ended in
  `[-- PROGRAM [ARG...]]` lost that group, taken for an optional option:
  `create [--name NAME] [-- PROGRAM [ARG...]]` showed as `create [options]`,
  and a command with no optional option at all showed `[options]`. The Node
  runtime left a stray `]` and wrote one `[options]` at the end of the line
  where C and Python write one per alternative; the three now give the same
  text. `[options]` stands before the separator, not after its operands: a
  usage `run -- PROGRAM [ARG...]` whose help ended in `[ARG...] [options]`
  now shows `run [options] -- PROGRAM [ARG...]`. A test that reads that line
  of the help changes; `describe` is unchanged.
- maelys-json v0.4.0 pinned, from v0.3.0: `libmaelys_cli_extension` reads
  manifests through the `RFC8259` profile, whose answers are unchanged, and
  uses none of what 0.3.1 and 0.4.0 add. Nothing a product does changes.
- maelys-release v0.72.0 adopted: the two workflows pin it; it asks nothing
  of a product.

## 0.16.0 - 2026-10-29

agent-cli-spec 2.23.0: a refusal of the line names its
cause. `docs/migration.md` says what a product meets.

- Every refusal the framework makes of the line -- an unknown command, one
  option or operand alone, the line as a whole, a rendering -- carries in
  `error.issues` exactly one entry, its first cause: a reserved code
  (`UNKNOWN_COMMAND`, `UNKNOWN_OPTION`, `NOT_AN_OPTION`, `DUPLICATE_OPTION`,
  `MISSING_VALUE`, `VALUE_KIND`, `VALUE_RANGE`, `VALUE_CHOICE`,
  `VALUE_PATTERN`, `UNEXPECTED_OPERAND`, `MISSING_OPERAND`,
  `EXTRA_OPERAND`, `REQUIRED_OPTION`, `REQUIRES`, `CONFLICTS`,
  `ALL_OR_NONE`, `AT_MOST_ONE`, `EXACTLY_ONE`, `RENDERING`), the path of
  the line at fault (`--timeout-ms`, an operand's name, `operands`, the word
  as written, `--a,--b`), never a value it gave, and `error.message` as its
  message. `error.code`, `message` and `hint` are unchanged. C, Python and
  Node alike; a number of the right form outside its bounds is
  `VALUE_RANGE`, one that is not a number or beyond 64 bits `VALUE_KIND`.
- A line of more than 64 options, a limit of the C library
  (`MAELYS_CLI_MAX_OPTIONS`) that no descriptor sets, is refused with the
  library's own code `MAELYS_TOO_MANY_OPTIONS` on the path `options`, as
  the specification asks of a limit of the implementation.
- `maelys_cli_error_t` gains `issue_code` and `issue_path`, at its end,
  set by `maelys_cli_parse()` and the runtime on a refusal.
- `scripts/refusal-issues-check.py` proves the codes the kit cannot reach
  through the built-ins on the catalog surface, in C (`make check`) and in
  Node (`make typescript-check`); the Python tests prove them too.

## 0.15.1 - 2026-10-29

A correction of completion, the same in C, Python and Node; the
specification stays at agent-cli-spec 2.22.0.

- Complete longer command patterns even when their prefix is itself a callable
  command: `catalog` no longer hides `catalog summaries`. Preserve the parent
  operand choices, omit hidden/unavailable children and return each word once.
  The C, Python and TypeScript implementations share the regression cases,
  and Python's static Bash, Zsh and Fish tables offer the same words.

## 0.15.0 - 2026-10-27

A third implementation: the native TypeScript and JavaScript runtime
`@maelys-dev/cli`, with no C binding and no Python, reads a line as C and
Python do and passes the agent-cli-spec 2.22.0 kit. Python now reads the
command from the first words of the line, as C does. The npm channel is
not enabled: the package is built and checked, not published. Nothing a
C product does changes.

- Add the native TypeScript/JavaScript runtime under `typescript/`, packaged
  as `@maelys-dev/cli` with ESM and declarations, Node >=22.13.0 and no runtime
  dependencies. It implements the pinned agent-cli/v2 catalog, parser,
  built-ins, rendering, exact 64-bit values and common-subset Thompson matcher.
  It reads a line as C and Python do, agent-cli-spec 2.22.0 included: global
  options before `--help` and `--version`, `--version` completed at the root,
  the command from the line's first words and an empty line as the help.
- Add POSIX bounded reads, explicit atomic write policies and plan fingerprints;
  native trusted-process/dispatcher and all file-trust flags remain outside
  this first Node surface. No guarantees are borrowed from the C layer.
- Check the Node implementation against the same spec, full declaration
  surface, shared pattern corpus and default-command fixture; compare common
  C/Python/Node cases and fingerprints. Verify an offline installed package.
- The aggregate required CI now includes Node on all three native targets,
  and the declared minimum Node version. Synchronize the npm package version
  with VERSION during the normal release cut. The npm channel is not enabled.
- `python/maelys_cli.py` reads the command from the first words of the
  line, as C does: an option in front names no command (`PROGRAM --json
  version` and `PROGRAM --nope --help` are `INVALID_COMMAND`, where Python
  ran `version` and gave the help), a word after an option is no pattern
  word (`note --json write` does not name `note write`), and an empty line
  is the help, where Python answered `INVALID_COMMAND`. The specification
  leaves these lines open without a default command; C and Python now
  read them alike, and `tests/test_cli.sh` asks both the same lines.
- maelys-release v0.65.1 adopted: the two workflows pin it; it asks
  nothing of a product.
- `docs/migration.md` lists maelys-warden among the consumers that read
  `include/` from a source checkout and move to `c/include/` with their
  next pin.

## 0.14.0 - 2026-10-26

Pinned to agent-cli-spec 2.22.0: a global option selects no command, so
`PROGRAM --lang fr --help` and `PROGRAM --json --version` now answer, and a
product with a default command gives the program's help to global options
followed by `--help`. The C sources move under `c/`: a product that reads
maelys-cli's source tree reads `c/include/` from this pin. Nothing in a
catalog or a handler changes; `docs/migration.md` says what a product meets.

- After global options only, each with its value, `--help` and `--version`
  select their command as in first place (agent-cli/v2 2.22.0, section 6):
  `PROGRAM --lang fr --help` is the help in French and `PROGRAM --json
  --version` the version, in a program without a default command, where
  these lines were `INVALID_COMMAND`, and in one with a default command,
  where they were its help or a refusal in its name. The word is `--help`
  or `--version` as written (`--field --help` gives `--field` a value);
  the global options are the selected command's, a malformed or repeated
  one failing in the name of `help` or `version`. `--version --help` is
  the help of `version`; `--help --version` stays refused. C and Python
  alike, through one reading of the leading global options.
- `__complete` offers `--version` at the root, before any word but global
  options, none included.
- The help's sentence on the default command says it, in English and in
  French: the options in front are its, unless `--help` or `--version`
  comes first or after global options only.
- The conventions and the guide installed for agents say what
  `maelys-cli-man --untranslated` does not cover: a failure template is on
  no page, and a product tests its failures under `--lang`; and that a
  message assembled before it reaches the framework is translated only
  when a table names it whole.
- Move all C headers, sources, tests and examples into `c/`, with no source
  aliases at the root. Update builds, checks and source documentation together.
  Source-checkout consumers must use `c/include/` when updating their pin;
  `docs/migration.md` lists the affected consumers. Root build entry points,
  installed headers, archives and C/Python public behavior stay unchanged.

## 0.13.0 - 2026-10-26

A regex can be searched without allocating: a product that matches its
own patterns on a hot path -- a ref rule at every authorization -- gives
the search its working memory and gets a search that has no failure of
resources. Nothing a product written for 0.12 must change.

- `maelys_cli_regex_scratch_size()` and
  `maelys_cli_regex_search_scratch()` (`maelys/cli/regex.h`): the bytes a
  search works in, O(states), and a search in the caller's scratch that
  never allocates and fails only with `EINVAL`, with the answers of
  `maelys_cli_regex_search` for every value. A scratch is any writable
  storage of that size, a `char` array included: no alignment, no
  initialization, no overlap with the value; it serves every regex its
  size covers, one search at a time. `scratch_size()` is the only
  authority on the size, whose formula may change. `maelys_cli_regex_search`
  is unchanged and now searches in a scratch it allocates. The engine
  reads and writes its working words through `memcpy`, so that storage of
  any effective type is valid; the program, the answers and the count of
  steps are those of 0.12. Measured with Apple clang 21 at -O2 on arm64,
  a search of the corpus costs 6% more, a long value 8% more per byte,
  and a ref rule searched in a scratch 4% less than 0.12 did with its
  allocation.
- No Python counterpart: a Python search allocates as every Python object
  does, and fails only with `MemoryError` (`docs/python.md`).
- The guide installed for agents says when to search in a scratch: one
  scratch per search that may run at the same time, never one per shared
  policy, and `1`, `0` and `-1` always told apart.

## 0.12.4 - 2026-10-26

A patch release of the regex engine: a search of a value of more than
4 GiB no longer loses positions. Nothing a product does changes.

- A regex search no longer loses positions past 2^32 - 1 code points of
  its value. The generation that marks the positions of a step is a
  `uint32_t`, one per code point read: where it wrapped, a mark left by an
  earlier step could hide a position, and a value of more than 4 GiB could
  be answered no where the Python module, whose integers do not wrap,
  answered yes. The counter now starts over at 1 with the marks cleared.
  `test_pattern` runs the corpus with the counter started next to the
  wrap.

## 0.12.3 - 2026-10-25

The manual page generator writes the same page in MDX for a documentation
site, from a program or from the contract a product commits at its tag; the
agent texts name it. The library and the Python module are those of 0.12.2.

- `maelys-cli-man --format mdx` writes the manual page in MDX for a
  documentation site: the same blocks as the roff page, a heading per
  section, a command line in a code block, an option or an operand as an
  item of a list, every catalog text escaped for MDX. `--catalog FILE`
  reads a `describe` envelope or the `docs/cli-contract.json` a product
  commits at its tag, with `--version`, so a site renders the page of the
  version it documents without building it; `--body-only` leaves the title
  to the site. The roff page is unchanged, byte for byte.
- The agent texts `maelys agents install` writes -- the block of
  `AGENTS.md` (Codex) and `CLAUDE.md` (Claude Code), the guide and the
  Claude skill -- say that the manual page and a site's command page are
  renderings of the catalog, never written by hand, and name
  `maelys-cli-man`, `--format mdx` and `--catalog`.

## 0.12.2 - 2026-10-25

A patch release of the checks only: `make man-check` now holds the C and
Python manual pages to the same bytes. The library, the Python module and
the tools are those of 0.12.1; nothing a product does changes.

- `make man-check` holds the manual pages of the C and Python
  default-surface programs to the same bytes, in English and in French,
  where it compared only their differences: 0.12.1 made Python spell the
  usage as C does, and the two pages are now one. A line that differs fails
  the check and is shown.

## 0.12.1 - 2026-10-24

A patch release of fixes and documentation after 0.12.0: Python spells the
usage of a command as C does, so the two manual pages are identical; a
public parser no longer reads through an empty constraint; `make analyze`
is silent again; and the guide installed for agents names the public regex
API. Nothing a product written for 0.12.0 must change.

- The agent guide (`share/agents/maelys-cli-guide.md`) names
  `maelys/cli/regex.h`: when a product reaches for it, a pattern of its own
  and never an `argument.pattern`, and how. `agent-doc-check` now requires
  every function of `regex.h` in the guide, as it requires those of
  `app.h`.
- `python/maelys_cli.py`: **the usage of a command spells its options as
  C does** (`put_option()`, `src/catalog.c`), so describe, help and the
  page `tools/maelys-cli-man` renders say the same line from either side:
  the required options before the optional ones, `...` after a repeatable
  one, and a value declared `VALUE` -- what describe gives when C declares
  no `.value_name` -- spelled by its choices joined by `|`, or
  `ALGORITHM:HEX` for a digest. Python wrote `[--level LEVEL]` where C
  writes `[--level low|high]`, and `[--tag TEXT]` where C writes
  `[--tag TEXT...]`. Any other name is the declared
  value name, written as such in the usage and now in help too, where a
  choice showed its choices whatever its name: `argument("MODE", "choice",
  ...)` reads `--mode MODE`, as `.value_name = "MODE"` does in C. The hello
  and default-surface fixtures declare `VALUE` for `--level`, as their C
  counterparts declare no value name.
- **`maelys_cli_parse()` no longer reads through a `requires` constraint
  that names no option.** The catalog validation refuses such a rule
  (`options` NULL or an empty list: "names fewer than two options"), but
  `maelys_cli_parse()` is public and does not presuppose it: called
  directly on a catalog nobody validated, it dereferenced the NULL list,
  or passed a NULL name to `strcmp()`, as soon as the line held an option.
  Such a rule now requires nothing; on a validated catalog nothing
  changes. `make analyze` reported it, unchanged since at least 0.10.0,
  as its one warning. No Python counterpart: `constraint()` refuses a rule
  of fewer than two options when it is written.
- **`make analyze` is silent again on the languages of 0.12.0.** The name of
  the canonical language and the resolution of a line's language read a NULL
  app as English, and the check that a language is declared once compares no
  NULL tag. Neither could happen on a catalog the validation accepted, which
  refuses both first; the static analyzer, reading one file at a time, could
  not see that. Nothing a product does changes.

## 0.12.0 - 2026-10-24

This release writes the human text in the language a person asks for, as
agent-cli-spec 2.21.0 writes it in its section 5: the help, `data.text` of
`help`, the manual page and the text of a failure, in French or in
English, chosen by `--lang`, `MAELYS_CLI_LANG` or the locale. What an agent
reads never changes. A product written in another language than English
names it, cx `fr`, and gets the framework's texts in that language at
once. It also opens the reader of `argument.pattern` as a public API, and
adopts maelys-release v0.65.0. `docs/migration.md`, "Every consumer, at
agent-cli-spec 2.21.0", says what a product meets.

- maelys-release v0.65.0 adopted (from v0.63.2), with the re-adoption 0.64.0 asks; its two verdicts pass.

- agent-cli-spec pinned at v2.21.0 (from v2.20.0). Its kit and its
  generated lines pass on the seven programs of conformance-check.
- `--lang TAG`, a global option of every command, the tag
  `language[-Script][-REGION]` declared as its pattern. It decides before
  `MAELYS_CLI_LANG`, then `LC_ALL`, `LC_MESSAGES` and `LANG`; the first
  source set decides alone, by RFC 4647 Lookup, and a language the program
  lacks gives its canonical one. `LANGUAGE` is not read.
- A product declares its languages: `.languages`, a table per tag of
  `maelys_cli_translation_t` (`{source, text}`), Python
  `Program(translations=...)`. The catalog validation refuses a malformed
  tag, the canonical language, a duplicate, a control character and a
  translation that loses the conversions of its source.
- `.canonical_language` (Python `canonical_language=`) names the language
  the catalog is written in, `en` when absent; `version` carries it as
  `lang`. The framework's own texts follow the language in force, the
  canonical one included.
- The framework's texts in French: `i18n/fr.tsv`, from which
  `scripts/i18n.py` generates the tables of the library, of the Python
  module and of `maelys-cli-man`; `make check` runs `i18n-check`.
- A failure keeps its template (`maelys_cli_error_t.format`, Python
  `cli.failure`): its text is translated with its arguments put back. The
  hint line keeps the form `Label: hint`, its label translated.
- describe's catalog form carries the tables as `x-maelys-translations`;
  `maelys-cli-man --lang TAG` writes the page in that language, and
  `--untranslated` lists what a table lacks.
- Python: the framework's refusals are templates, their English unchanged;
  `detail`, `show_progress` and `warn` take a template and its arguments.
- tests/languages.tsv, read by C and Python alike: tags, locales, Lookup,
  resolution and conversions.
- **The reader of `argument.pattern` is public**: `maelys/cli/regex.h` in C,
  `Regex` and `RegexError` in Python, for any pattern written in the subset
  of agent-cli/v2 section 3, a refex of Maelys Git for one. A compiled
  handle, never written after compile and searched by several threads at
  once (`maelys_cli_regex_compile`, `_search`, `_states`, `_free`); a value
  given as a pointer and a length, NUL bytes included; a refusal as one of
  eight families whose values never change, with the byte where reading
  stopped and a sentence for a person, the first refusal met from the left
  winning; the limits as constants (`MAELYS_CLI_REGEX_MAX_BOUND`, `_DEPTH`,
  `_STATES`). A search is O((length + 1) x states) in time and O(states) in
  memory, in C and in Python, which reads `bytes` as it searches them.
  `tests/patterns.tsv` now names the family and the offset of each refusal,
  and bytes in its values (`\xHH`): C and Python give the same answers;
  `test_pattern` fails every allocation in turn and searches one handle from
  eight threads under ThreadSanitizer. Nothing a product does changes.
- `python/maelys_cli.py`: `Regex`, `RegexError`, `REGEX_MAX_BOUND`,
  `REGEX_MAX_DEPTH` and `REGEX_MAX_STATES` are new; nothing else moves.

## 0.11.0 - 2026-10-24

This release reads `argument.pattern` itself, as agent-cli/v2 section 3
writes it, and pins agent-cli-spec 2.20.0, which writes that section from
this repository's measurements. No `regcomp()` any more: a bounded
repetition costs its text where cx paid 5.6 MiB and a millisecond at every
start for `{0,254}`, a value is searched in linear time in C and in Python,
and the subset has one reading on every platform. A product meets a
pattern outside the subset refused at startup, `.` matching none of the
four line terminators and `$` no longer holding before a final newline; no
pattern of a product known to this repository is affected.
`docs/migration.md`, "Every consumer, at agent-cli-spec 2.20.0", says what
to search for.

- agent-cli-spec pinned at v2.20.0 (from v2.19.0). Its section 3 writes the
  subset an `argument.pattern` is written in, worked out with this
  repository from its measurements, commit by commit, before the tag; the
  kit of 2.20.0 passes on the seven programs of conformance-check. What a
  product meets when it moves to this pin:
  - **a pattern outside the subset is refused at startup**, `UNEXPECTED`
    with the reason, where the libc accepted it and read it its own way:
    `\d`, `\w`, `\s`, `\t`, `\-`, `\/`, `(?:`, `[[:alpha:]]`, a non-ASCII
    literal, a lazy `*?`, `[a-z-9]`, `{0,054}`, a bare `]`, `{` or `}`,
    a bound above 255;
  - **`.` matches none of the four line terminators** of ECMA-262, U+000A,
    U+000D, U+2028 and U+2029 (the libc's `.` matched all four, Python's
    all but U+000A);
  - **`$` no longer holds before a final newline**, which Python's `re`
    allowed: `^abc$` refuses `abc` followed by a newline in Python as in C;
  - **the budget**: every implementation accepts a pattern of at most 32
    nested groups and 65 536 atoms once its bounds are expanded, and may
    refuse a larger one when it starts; this one does, with the reason. A
    catalog should stay within it, which every product known here does.
  `docs/migration.md`, "Every consumer, at agent-cli-spec 2.20.0", says
  what to search for.
- **The library reads and matches `argument.pattern` itself.** A pattern is
  written in the common subset of ECMA-262 and POSIX ERE (agent-cli/v2 2.3,
  which lets an implementation enforce it "by the means of its choice, a
  regex engine or code"); `src/pattern.c` is the code: a reader of that
  subset and a matcher that walks the value once (Thompson), no `regcomp()`.
  cx measured what the libc cost: the catalog validation compiled every
  pattern at every start, and the TRE of macOS expands a bounded repetition
  into its copies, 5.6 MiB of peak memory and a millisecond for `{0,254}`
  on `cx --version` as on any command, and reported it. A repetition now
  costs its text, the subset has one reading on every platform where each
  libc read the forms outside it its own way (`\d` was a digit for Python
  and a `d` for TRE), and a pattern outside the subset -- `(?:`, `\d`,
  `[[:alpha:]]`, a lazy `*?`, a bound above 255, what POSIX guarantees of
  an ERE engine -- is refused at startup with the reason, in C and in
  Python, which reads the motif the same way.
  `tests/patterns.tsv` is the corpus both sides answer, and three engines
  with them: the libc's `regexec()` on the cases it reads right, V8 for
  ECMA-262 (`make pattern-ecma-check`, in `make check` where Node is
  installed), and RE2 under `make fuzz` on every pattern libFuzzer
  generates (`libre2-dev` in `dependencies/packages`, for that job only).
  RE2 found two forms the dialects read differently, now outside the
  subset: a `-` after a range (`[a-z-9]`) and a bound with a leading zero
  (`{0,054}`). glibc is no witness: its `regcomp` spends gigabytes on
  nested bounds and exponential time on a repeated group that can match
  nothing, and it reads `^(ab|cd$){1,3}e$` as matching `abcdabe`, which no
  other engine does. `fuzz_pattern` joins `make fuzz-smoke`. `docs/migration.md`, "Every consumer, at the pattern
  the library reads itself", says what to search for; no product known to
  this repository declares a pattern outside the subset.
- **`argument.pattern` reads as agent-cli/v2 section 3 writes it**
  (agent-cli-spec 2.20.0, worked out with this repository from its
  measurements). Two readings change, in C and in Python. `.` is any
  character but the four line terminators of ECMA-262, U+000A, U+000D,
  U+2028 and U+2029, where it was any but U+000A: an agent that hands the
  pattern to a JSON Schema validator reads it so, and the `outputSchema`
  patterns of the same document already do. A pattern is printable ASCII:
  a literal `é` is refused at startup, which a libc in the C locale read
  byte by byte, `é+` repeating its last byte only. No pattern of a product
  known to this repository has one. `tests/patterns.tsv` gains the line
  terminators (`\r`, `\uXXXX` in its values) and V8 answers all of it; the
  RE2 of `make fuzz` is given `.` as `[^\n\r U+2028 U+2029]`, the
  translation the section names.
- **A Python program searches a value in linear time.** The module read
  the motif as C does, then handed it to `re`, whose backtracking takes
  exponential time on a pattern the subset admits: `(a+)+b` against
  twenty-four `a` and a `c` took half a second, doubling with each `a`,
  and a value comes from whoever invokes the program -- 0.10.0 and every
  release before it had this with any pattern. It now builds the same
  program as C and searches it with the same Thompson simulation: a
  thousand `a` take 2 ms, and the work is O((len(value) + 1) x states) in
  C and in Python, held by tests that count the steps rather than time
  them, at most (length + 1) x (4 x states + 1). `$` holds at the end of
  the value only, as it did through `\Z`.
- **No pattern can exhaust the stack.** The tree a pattern is read into
  chained its sequences and alternations two by two, and every recursion
  over it went as deep as the pattern was long: a pattern of two million
  bytes crashed the catalog validation. A sequence and an alternation are
  now one node holding their items, the depth of every recursion is the
  nesting of groups (32 at most), and such a pattern is refused by the
  state bound, as its program would be. The emission of the program
  allocates nothing: it used to fall back, on an allocation failure, to a
  program that answered otherwise. Tests read a sequence of 30000 items, 20000
  alternatives and the deepest nesting on a thread of 256 KiB of stack.
- The catalog validation at every start stays: without the regex it is
  string checks and the parse of the examples, microseconds, and it is what
  guarantees that `describe`, the parser and the help agree on a build of a
  product nobody ran `make check` on.

## 0.10.0 - 2026-10-23

This release lets a failure carry its detail as agent-cli/v2 admits it, in
C as in Python, and pins agent-cli-spec 2.19.0, which recommends it: a
listed code for a listed boundary, the product's own cause in
`error.issues` or an `x-` member. `maelys_cli_fail_error_extended()` is new
in C; nothing a product does today stops working. `docs/migration.md`,
"Every consumer, at agent-cli-spec 2.19.0", has cx's case.

- agent-cli-spec pinned at v2.19.0 (from v2.18.0). It adds a SHOULD to
  section 8: keep a listed code when the boundary is among them, the
  product's own cause in `error.issues` or an `x-` member. Nothing fails
  for it; the entry below is what it asked of this framework, worked out
  with agent-cli-spec commit by commit before either tagged. The kit of
  2.19.0 passes on the seven programs of conformance-check.
- What a product meets in this release:
  `maelys_cli_fail_error_extended(context, &error, issues_json,
  extensions_json)` is new in C, and `cli.Failure(..., issues=,
  extensions=)` in Python checks what it is given; a code of the product's
  own domain is still accepted when well formed. cx's case: answer
  `VALIDATION_FAILED` (a bad `panes.conf`) or `NOT_FOUND` (an unknown
  machine) and carry `PANES_CONFIG` or `PANES_MACHINE_UNKNOWN` in
  `error.issues`, with the path of the cause.
- **A failure carries its detail as the contract admits it.**
  `maelys_cli_fail_error_extended(context, &error, issues_json,
  extensions_json)` and `cli.Failure(..., issues=[...], extensions={...})`
  add to the envelope's `error` the causes under the code (`issues`, each
  `{code, message, path?}`, which C could not emit until now) and extension
  members named `x-` for machine detail. cx answers `VALIDATION_FAILED` with
  the issue `PANES_CONFIG` at `panes.conf:12`, instead of a code that
  repeated its domain; a `REVISION_CONFLICT` carries `x-revision-seen` and
  `x-revision-current`. The code is a stable one or a product's own
  (`^[A-Z][A-Z0-9_]*$`, agent-cli/v2 section 8). JSON and JSONL carry the
  detail; the text rendering is unchanged. A code, an issue or a member the
  schema refuses is a defect of the command, answered `UNEXPECTED`. C and
  Python give the same bytes; `catalog_surface refuse` is held to the
  pinned `schemas/envelope.json` by `make check`.

## 0.9.0 - 2026-10-23

This release lays the help out for a person and renders each program's
manual page from its catalog; it pins agent-cli-spec 2.18.0. A product sees
its help change shape, `help conventions` refused, and its `describe` change
in the texts of the built-ins and in two `x-maelys-*` members, so its
generated reference changes. `help_palette` is a new last field of
`maelys_cli_app_t`. `docs/migration.md`, "Every consumer, at agent-cli-spec
2.18.0" and "Every consumer, at the human help", says what to search for.

- agent-cli-spec pinned at v2.18.0 (from v2.16.0). 2.17.0 admits `help
  FAMILY` and no other topic, makes the examples of `help COMMAND_ID`
  mandatory and keeps hidden commands out of the general help; 2.18.0 writes
  the order of colors, `CLICOLOR_FORCE` included, which this framework
  already followed. As before, the text and the tools were worked out
  before any tag, each repository testing the other's commits. The kit of
  2.18.0 passes on the seven programs of conformance-check, and on cx and
  maelys-egress rebuilt with this release. `docs/migration.md` lists what
  changes for a product.
- What a product meets when it moves to this release: `help conventions`
  is refused; `describe` carries `x-maelys-summary` and `x-maelys-guidance`,
  so its generated reference changes; `help_palette` is a new last field of
  `maelys_cli_app_t` (`-Wmissing-field-initializers` on a positional
  initializer built with `-Wextra -Werror`); `maelys-cli-man` renders its
  manual page; a test that read `EFFECT`, `OUTPUT` or the full usage in the
  text of `help` reads `describe` instead.

- **Help is laid out for a person.** The page of a command gives its usage,
  its purpose and its examples first, then its operands and options; the
  `EFFECT` and `OUTPUT` sections leave it, `describe` keeps them, and a
  sentence after the purpose says what changes what the reader types (a
  transaction shows a plan, `--apply` applies it; an `execute` command acts
  at once; a stream or a delegate owns its output). The usage `help` shows
  is computed from `describe`'s by one rule: the optional options become
  `[options]` in each alternative, the operands, their choices and the
  required options stay; `describe` keeps the whole usage. The general help
  names the built-in commands on one line after the product's, a command
  this build cannot run on a line of its own after them, a default command
  in one sentence, and gives the global options whole. Headings are bold on
  a terminal that accepts color; `data.text` never is. C and Python render
  the same bytes.
- **A product may color its help.** `.help_palette` on `maelys_cli_app_t`
  (`help_palette=` on a Python `Program`) names a color per role -- headings,
  command patterns, option names, what the reader replaces, example lines --
  as SGR parameters; `NULL` keeps the framework's choice, bold headings.
  Whether color is shown stays the framework's: `--color`, `NO_COLOR`,
  `TERM=dumb`, `CLICOLOR_FORCE`; `data.text` is never colored. The catalog
  validation refuses a color that is not SGR parameters. `help_palette` is
  a new last field of `maelys_cli_app_t`: a positional initializer built
  with `-Wextra -Werror` reports it until it names its fields.
- **A manual page from the catalog.** `maelys-cli-man PROGRAM` renders
  the program's page in roff from its own `describe` catalog, with the
  rules of the help: no hidden command or option, an unavailable one
  marked. It is installed beside `maelys-cli-embed`; `make check` lints the
  pages of the reference programs with `mandoc -T lint` where mandoc is
  installed. `describe` gains, in its catalog form, `x-maelys-summary` (the
  line under the program's name) and `x-maelys-guidance` (the product's
  guidance, prose never to build a line from): extension members a generic
  agent ignores, which change a product's generated reference.
- **C and Python declare the built-ins alike.** The purposes of `help`,
  `version`, `describe` and `__complete`, their operands and options, their
  output schemas and the summary of `--apply` were written twice and had
  drifted; Python now declares them word for word as C does, and the texts
  of `help`, `version`, `describe` and `--apply` read better on both sides
  (`help` names families, which agent-cli-spec 2.17.0 admits). describe of
  every product changes there; `tests/test_cli.sh` holds the two to the same
  bytes.
- **`help conventions` is gone.** It was a topic of the help, and `help`
  names only commands and their families (agent-cli/v2, section 6): it is
  now `INVALID_COMMAND` like any word the catalog does not have. The global
  options it held are in the general help; the agent contract is
  `describe`'s. The Python `Program.conventions_help` goes with it.

## 0.8.0 - 2026-10-22

This release adds the default command of agent-cli-spec 2.16.0, which it
pins. A product that declares none is read exactly as before. Two things
can still reach one: `default_command` is a new last field of
`maelys_cli_app_t`, which a positional initializer built with `-Wextra
-Werror` reports; and a product that declares a default refuses a line
that put options before the command name (`PROGRAM --json list`).
`docs/migration.md`, "Every consumer, at agent-cli-spec 2.16.0", says what
to search for.

- **A program may name a default command.** `.default_command` on
  `maelys_cli_app_t`, `default_command=` on a Python `Program`, names the
  command a line that names no command runs, as agent-cli-spec 2.16.0
  writes it ("A line that names no command", section 8). The
  first word of the line, and it only, decides: `--help` and `--version` are
  the help and the version; the first word of a pattern resolves as usual;
  an option, `--`, a word with one dash or an empty line select the default
  command; any other word is `INVALID_COMMAND`, never run as the default.
  The rest of the line is then the default command's: a word an option
  takes is its value, a bare word before `--` is refused in its name, its
  operands come after `--`. It is the command in every respect, help,
  effect and envelope included; a refusal or a failure of it tries no
  other command. `describe` carries `defaultCommand` in every form; `help`
  names it, says that a line starting with an option other than `--help`
  and `--version` is its, and shows both ways to invoke it; `__complete`
  completes a line of it. The catalog validation refuses a
  default command that is not the product's, is hidden, unavailable or a
  delegate, or whose effect is `execute`. A program that declares none is
  read exactly as before. Declaring one can stop a line that ran: in
  Python, `PROGRAM --json list` ran `list` and is then refused in the
  default command's name; `PROGRAM list --json` runs it. `default_command`
  is the last field of `maelys_cli_app_t`: a product that initializes the
  structure by position and builds with `-Wextra -Werror` gets
  `-Wmissing-field-initializers` until it names its fields.
  `tests/default_surface.c` and `python/tests/default_surface.py` declare
  one; `tests/test_cli.sh` asks every line of both, and sets fourteen lines
  side by side before and after the default is declared, with a trace
  showing that no handler runs on a refusal, `--help` or `--version`.
- agent-cli-spec pinned at v2.16.0 (from v2.15.0). It adds the default
  command; the entry above is what it asks of this framework. As for
  2.15.0, the text and the tools were worked out before any tag, each
  repository testing the other's commits, and the tag carries the tree both
  agreed on. How a program without a default command reads an empty line,
  or a line that starts with an option, is left as it was: C and Python
  read them apart today, and that is for a later decision.
  `conformance-check` now runs the kit on the two programs that declare a
  default command too; `docs/migration.md` lists what changes for a
  product.

## 0.7.0 - 2026-10-09

This release changes what a C product accepts, which none since 0.6.0 did.
Four kinds of line that worked are refused: `-h` for `--help`; a word that
starts with one dash before `--`; the line of a wrapped program written
before `--` (`run /bin/sh -c x`); a size suffix in small letters (`512m`).
`docs/migration.md`, "Every consumer, at agent-cli-spec 2.15.0", says what
to search for in a product. The rest corrects defects and aligns the Python
module on the C library; a product pins agent-cli-spec 2.14.0 or 2.15.0
with or after this release, not before.

- **A word that starts with one dash is refused before `--`.** There is no
  short option in the contract, and the C parser read such a word as an
  operand: `greet -5` greeted "-5", and `note write -f` would have written a
  file named `-f`. It is now refused with `VALIDATION_FAILED`, at its turn
  and in the name of the command the line resolved, as the Python module
  did; `-` alone is an operand, and after `--` every word is one. Three
  things change for a caller of a C product:
  - `-h` is no longer `--help` as the first word of a line. It names no
    command (`INVALID_COMMAND`). The help is `help` and `--help`.
  - An operand that starts with a dash is written after `--`: `greet -- -5`.
  - **A command that takes another program's line takes it after `--`** as
    soon as one of its words starts with a dash. `run /bin/sh -c 'exit 3'`
    is refused; `run -- /bin/sh -c 'exit 3'` runs it. A delegate and a
    `passthrough` command are not concerned.
  Python: the refusal now names the command the line resolved (the envelope
  said `unknown`), and comes after an unknown command and after the options
  written before it.
- **A size suffix is written in capitals.** `maelys_cli_parse_byte_size()`
  and every `size` option read `k`, `m`, `g`, `t` as `K`, `M`, `G`, `T`, and
  the API reference said so ("either case"). The contract now gives a unit
  one spelling, as a duration has, where `m` is minutes: `512m` is refused,
  `512M` is not. A product that calls the function directly on a value of
  its own is concerned as one that declares `MAELYS_CLI_SIZE`. The
  repositories of the two products that take sizes pass none in small
  letters; their callers' own scripts were not read.
- **A catalog is refused at startup for three more reasons**, each of which
  the contract's schema now refuses too. No catalog of a known product is
  concerned.
  - An identifier is segments that are not empty, separated by one dot, the
    first starting with a letter. C let an underscore, a leading digit, a
    final dot and two dots through; Python the last two.
  - `unknown` is no command's identifier, nor an extension's command name:
    it is what an envelope names when no command was resolved.
  - `preview`, `apply` and `commit` are effects of a transaction only. C let
    a catalog written by hand declare one alone.
- Written in the contract and unchanged here: of two options that set the
  same thing, the last one written wins (`--json` and `--format`,
  `--compact` and `--pretty`); the same option twice is a duplication. Tests
  now hold it.
- agent-cli-spec pinned at v2.15.0 (from v2.14.0). It writes the grammar of
  each value kind and of a word, and its kit checks them; the four entries
  above are what it asked of this framework, and the entry on Python values
  below what measuring both implementations for it found. As for 2.14.0,
  the text and the tools were worked out before any tag, each repository
  testing the other's commits, and the tag carries the tree both agreed on.
  Two points are left open by the contract on purpose: which command a line
  such as `-x version` names in its refusal, and what `--json=false` means
  under `MAELYS_CLI_FORMAT=json`. A product pins 2.15.0 with or after this
  release, not before; `docs/migration.md` lists what changes for it.

- **Python: a value C refuses is refused.** Four places where the module
  read more than the C parser, found by measuring both on the same values
  for the specification:
  - a number written with the digits of another script (`١M`, `٥s`, `٣`)
    was read, `\d` matching them; a digit is one of the ten ASCII ones;
  - a size, a duration, an integer past what C holds in 64 bits was
    accepted (`18446744073709551616`, `16777216T`, `213503982335d`); it is
    refused, at the same values as in C;
  - a digest of any length was accepted (`sha256:ab`): the length is the
    algorithm's, 40, 64, 96 or 128 digits;
  - `--color` on a stream command was refused with the rendering options;
    C accepts it, since it shapes the diagnostics on stderr and not stdout.
  No value C accepts is refused by this.

- **`COMMAND --help --format jsonl` is refused, as `help COMMAND_ID --format
  jsonl` is.** It exited 0 with nothing on stdout and nothing on stderr, in
  C as in Python: the parser stops at `--help`, before the rendering
  refusals, and the help was then rendered in a format that has no form for
  it. A success on an empty stdout is what the specification calls the
  costliest failure mode in a pipe. Found by a test of agent-cli-spec that
  builds command lines from a catalog; the 2.13.1 kit does not see it. The
  line is now validated as an invocation of `help` once `--help` has turned
  it into one: `VALIDATION_FAILED`, the envelope naming `help`, in the words
  of `help COMMAND_ID --format jsonl`. A records command asked for its help
  is no exception, the help not being records. `--format jsonl --field
  commands` renders one member, as before. Nothing ran under `--help`
  before and nothing runs now.
- **`FAMILY --help` reads the rest of its line, in C.** The C runner read
  the family and `--help` and nothing else: `note --help --field commands`
  printed the whole help, `note --help --bogus` and `note --help --format
  xml` succeeded, `note --help extra` showed the family `note`, and `note
  --help --format jsonl` printed nothing and exited 0. What is left of the
  line once the family and `--help` are taken out is now parsed as an
  invocation of `help`, as the Python module did: `--field` selects a
  member, an option `help` does not have and a value `--format` does not
  take are refused, a further word names no command (`INVALID_COMMAND`).
- **Python: the family of a refused line is not the next line's.** A
  `Program` asked `note --help --bogus`, refused, then `help`, answered the
  help of the family `note`: the family read on the first line was kept on
  the object. One process runs one line, so no command line showed it; a
  program that calls `main()` more than once, as tests do, did. The family
  is reset when a line starts being parsed.
- **The order of the refusals is one order, in C and in Python.** Found by
  the same test of agent-cli-spec, run here on the five programs of `make
  conformance-check`; the kit sees neither.
  - Python: `--help` was answered after the dependencies between options.
    `limits --strict --help`, `describe --prefix x --help` and `note write
    --expect sha256:... --help` failed with `VALIDATION_FAILED` where C
    gives the help. `--help` now comes after what one option says alone and
    before what the line lacks as a whole, as in C.
  - Python: an unavailable command said so before anything else was read.
    `absent --help` was refused, `absent --bogus` and `absent extra`
    answered `UNSUPPORTED` without naming the option or the operand.
    Availability now comes after the line, as in C.
  - C: a rendering refusal came before availability, except for a stream.
    `sealed --format jsonl` and `sealed --format json --field x` answered
    `VALIDATION_FAILED` about the flag; they answer the command's
    unavailable code, as a stream command already did and as Python does.
  `docs/command-conventions.md` states the order with `--help` and
  availability in it.
- **Python: an option that ends the line without its value is refused at
  its turn.** `greet kit --times` failed while the module was still
  splitting the line: before the command was resolved, so that the JSON
  envelope said `"command": "unknown"` where C says `greet`; before an
  unknown command was said, so that `nope --format` answered
  `VALIDATION_FAILED` where C answers `INVALID_COMMAND`; and before the
  options written earlier, so that `greet --bogus --times` blamed `--times`.
  The option is now kept without a value and refused where the others are.
  The envelope showed it only when the format came from `MAELYS_CLI_FORMAT`:
  a `--json` at the end of the line became the missing value. Found by the
  same generator once it set that variable.
- agent-cli-spec pinned at v2.14.0 (from v2.13.1). It writes the order of
  the refusals as a numbered list, with `--help`, `--version` and an
  unavailable command in it, and its kit checks the lines above. The four
  entries before this one are what that order asked of this framework; they
  were worked out against the unreleased text and tools of the
  specification, each repository testing the other's commits, and both
  agreed on a pair of commits before either tagged. One point is left open
  by the contract on purpose: what `--json=false` means under
  `MAELYS_CLI_FORMAT=json`; here it selects text. A product pins 2.14.0 with
  or after this release, not before.

## 0.6.5 - 2026-10-09

- **What `--expect` leaves open, written down.** The conventions said the
  fingerprint "narrows the window between the review and the write" and
  stopped there. maelys-sandbox-policy, adding `--expect` to its two
  transactions, concluded that the remaining window "can only produce a
  refusal, never an overwrite", which holds for a write that refuses an
  existing file and not for a replacing one. `docs/command-conventions.md`
  now says where the window runs (from the read the fingerprint was made of
  to the write), what each write mode does in it, and that a replacing
  transaction is not to be described as unable to overwrite. It also states
  the rule `agents install` follows and `note write` does not need: when
  the content written is derived from the file's content, the fingerprint
  takes the bytes of that one read (`maelys_cli_fingerprint_add()`), since
  `maelys_cli_fingerprint_add_file()` reads the path again. The comment of
  `add_file` in `digest.h`, the agents' guide and `docs/python.md` say the
  same. No code changes.

- agent-cli-spec pinned at v2.13.1 (from v2.12.0). 2.13.0 writes what
  `data.commands` of `help` holds, in the sentence this repository asked
  for: the identifiers of the commands the text shows, so the one asked for
  `help COMMAND_ID` and for `--help` after a command. C and Python answered
  that already; the kit now checks it on `help version` and `version
  --help`, and passes on the five programs of `make conformance-check`.
  2.13.0 ended that sentence with "A hidden command is never among them",
  which this framework did not meet to the letter: the general help lists
  no hidden command, but `help complete.candidates` and `__complete --help`
  answer the help of that hidden command and name it. Reported, and 2.13.1
  replaces the sentence: the general help never lists a hidden command, and
  one asked by its identifier is the one `commands` names. No code changes;
  tests now hold both halves, in C and in Python.

- maelys-release adopted at v0.63.2 (from v0.63.1): the three workflow
  pins. Its Impact line asks nothing of a product, and no managed file
  moves.

## 0.6.4 - 2026-10-08

- **An example is printed as a shell reads it.** `help COMMAND_ID` printed
  the words of an example as declared, joined by spaces. A word holding
  `$`, `*`, a quote, `;` or a leading `~` was then another word once the
  line was pasted: `$HOME` became the reader's home, `*.c` their files,
  `it's` an unterminated string. The conventions call an example "a line to
  copy", and it was one only for words no shell interprets. A word made of
  letters, digits and `_@%+=:,./-` is still printed as it is; any other is
  single-quoted, a quote and a backslash written `\'` and `\\` outside the
  quotes, the one spelling sh, bash, zsh and fish read back as the same
  word, and a word starting with `=` is quoted for zsh. C and Python print
  the same bytes, and a test passes the spelling through each of the four
  shells that is installed. No example of `maelys`, `maelys-hello` or
  `hello.py` changes: none holds such a word. `describe` is untouched: it
  carries the words as an array, which never needed a spelling.

- **`maelys agents install` binds its plan to its application.** The command
  wrote up to four files of a project and offered no way to say "this plan,
  and no other", though the framework has provided one since 0.5.36. It now
  declares `--expect FINGERPRINT` and answers `data.fingerprint`, which its
  output schema requires. The fingerprint covers the resolved project
  directory, the clients asked and, for each managed file, its path, the
  bytes that are there (an absent file differing from an empty one) and the
  content that would be written; those bytes are the ones the plan was
  decided on, read once through the project's descriptor. `--apply --expect
  sha256:...` writes that plan; a file edited since, another `--client` or
  another version of these texts is another plan, answered
  `PRECONDITION_FAILED` before anything is written. A plan already applied
  is no longer the plan either: the files it would create exist. The text
  of a plan ends with the option to add. `--apply` without `--expect`
  behaves as it did. `describe agents.install` changes: one option and one
  required member more, and a third example (`agents install . --field
  fingerprint`).

## 0.6.3 - 2026-10-08

- maelys-json pinned at v0.3.0 (from v0.2.0). That version copies a number
  that is not an integer by its lexeme where `maelys_json_writer_value` and
  `maelys_json_writer_object_begin_except` answered `NOT_INTEGER`, adds
  `maelys_json_writer_number_text`, and raises `MAELYS_JSON_ABI_VERSION` to
  3. `libmaelys_cli_extension.a` calls none of them: the manifest reader
  behaves as it did, and the requirement a consumer sees stays
  `maelys-json >= 0.2`.

- maelys-release adopted at v0.63.1 (from v0.63.0): the three workflow
  pins. Its Impact line asks nothing of a product, and no managed file
  moves.

## 0.6.2 - 2026-10-08

- **An example is one line, whatever the width.** `help COMMAND_ID` wrapped
  an example longer than the help is wide, as it wraps a usage, and with no
  mark of continuation. maelys-egress reported its own, 93 columns wide:
  `channel exec --config /etc/maelys-egress.conf -- /usr/local/bin/agent
  --once` came out cut after the `--`, so that the first line, copied, ran
  `channel exec` with no program and the second ran the program outside the
  channel. The conventions call an example "a line to copy"; it was one only
  while it fitted. Reproduced on both reference products at 60 columns,
  where the Python module also parted `--tag` from its value. An example is
  now written on one line and is the one line the layout leaves alone; the
  sentence below it still wraps. Nothing changes in what is declared, in the
  validation at startup or in `describe`.

## 0.6.1 - 2026-10-08

- **A product's `agent_guidance` follows the width of the help.** 0.6.0 said
  of the new help that "no line passes it", and had measured that on the two
  reference products, neither of which declares a guidance. The text was
  printed as written: one long sentence was one long line -- 533 columns for
  maelys-egress, which reported it -- and lines broken by hand for 80
  columns passed any other width, which is what `maelys help` itself did,
  at 81 and 98 columns. Each line of the guidance is now a paragraph,
  wrapped to the help's width at that line's own indentation; a blank line
  stays a blank line. A product writes a paragraph on one line and breaks
  none by hand; one that already did, as maelys-egress, changes nothing.
  The dispatcher's own text is rewritten so, and a test now measures `maelys
  help`, which the tests of 0.6.0 did not. The Python module has no such
  field.

- The two third-party actions this repository pins in its own CI jobs move
  to their latest release: `actions/checkout` v7.0.1 (from v5.1.0), the
  commit the socle's own workflows already run here, and
  `actions/setup-python` v7.0.0 (from v5.6.0), which this repository alone
  uses, for the Python 3.9 job. Each stays pinned by commit, the tag beside
  it. The three Maelys pins were already at their latest: agent-cli-spec
  v2.12.0, maelys-json v0.2.0, maelys-release v0.63.0.

## 0.6.0 - 2026-10-08

- **A command declares its examples, and they cannot rot.** Examples lived
  in READMEs, where they drift: one product's README names two commands the
  binary its users have installed does not know. agent-cli-spec 2.12.0 adds
  an optional `examples` member at this repository's request, on one
  condition that makes it worth having: an example MUST be an invocation
  the command accepts.
  - **declaration**: `MAELYS_CLI_EXAMPLES(array)` of
    `MAELYS_CLI_EXAMPLE(words, summary)` in C, `examples=[cli.example(words,
    summary)]` in Python. `words` is the command line without the program's
    name, starting with the pattern, separated by single spaces;
  - **checked, never run**: the catalog validation parses each example at
    startup as it would a command line and refuses the catalog when one
    does not parse -- an option the command has lost, a value that is not
    of its kind, a required option or operand missing, a rule between
    options broken -- and when one shows a hidden option or asks for
    `--help`. The parser reads no file and starts nothing, so an example
    with `--apply` is checked like any other. After a delegate's pattern
    the words are the other executable's and are not checked. The same
    twenty cases are held in C and in Python;
  - **shown**: `help COMMAND_ID` has an `EXAMPLES` section, each a line to
    copy with its sentence below; the general help does not, and stays a
    screen. `describe` and `describe COMMAND_ID` list them, `describe
    --summary` omits them as it omits the output schema.

  `maelys-hello`, `hello.py` and `maelys` declare theirs; `make
  hello-parity-check` compares the examples of the commands the two
  reference products share. No categories: the families by identifier
  prefix are the grouping.
- agent-cli-spec pinned at v2.12.0 (from v2.10.0; 2.11.0 is skipped, having
  put the examples in the summary). 2.12.0 also writes that `--help` after a
  command gives its help and runs nothing, `--apply` included, and that the
  envelope then says `"command": "help"`: both hold here, the second since
  the change above it in this list. Its kit reads each declared example
  against the catalog, without launching anything.

- maelys-release adopted at v0.63.0 (from v0.62.3): the three workflow pins
  and one managed file. Its Impact line asks a gesture of this product: a
  managed file moves, so a product that carries
  `scripts/checkout-dependencies.sh` re-adopts rather than moving its pin,
  or `check` exits 2 on that file. The script now skips a pin whose file
  says `on-request` and prints how long each clone took; this repository
  declares no such pin, so it clones what it cloned.

- **`COMMAND --help` answers in the envelope of `help`, in C as in Python.**
  Under `--format json`, a C program named the command asked about in the
  envelope's `command` (`"command": "greet"`), over `data` that is the
  help's -- `text` and `commands` -- and that the output schema of `greet`
  does not describe; the Python module answered `"command": "help"`. The
  specification, measuring both while writing its rule on `--help`, asked
  which is right: `command` is what tells a consumer how to read `data`,
  so it is `help`, and the command asked about is in `data.commands`.
  `COMMAND --help` and `help COMMAND_ID` now return the same bytes.

- **A transaction can bind its application to the plan that was reviewed.**
  `--apply` plans again and applies that plan: the re-validation says the
  state still allows the transaction, not that the action is the one the
  caller read. agent-cli-spec 2.9.0 reserves one spelling for the binding,
  and the framework now offers it, in C and in Python:
  - **declaration**: `MAELYS_CLI_EXPECT_OPTION` beside
    `MAELYS_CLI_APPLY_OPTION`, `cli.transaction(..., expect=True)` in Python:
    `--expect FINGERPRINT`, a sha256 digest that requires `--apply`. The
    catalog validation refuses another shape of `--expect` on a transaction
    and a schema that does not list `fingerprint` in its `required`; on a
    read the name stays free;
  - **the fingerprint**: `maelys_cli_fingerprint_init/add/add_string/
    add_file/finish` (`digest.h`) and `cli.Fingerprint`, a `sha256:HEX` over
    the entries the product adds: the action and the state of what it would
    touch. Each entry is its label, a presence byte and its value, the two
    strings preceded by their length, so two entries are never one
    concatenation and an absent value is not an empty one. The two
    implementations frame identically: `make hello-parity-check` compares
    the fingerprints of both reference products, and both test suites hold
    the same reference strings, computed apart from either;
  - **the check**: `maelys_cli_expect(context, fingerprint)` and
    `invocation.expect(fingerprint)`, called before the first write. When
    `--expect` names another plan, `PRECONDITION_FAILED` with the hint to
    plan again, and nothing written;
  - **a handler that declares the option and never asks is not believed**:
    answering when `--expect` was given without having called the check is
    `UNEXPECTED`, not a success a caller would take for a binding.

  `note write` of `maelys-hello` and of `hello.py` are the worked example:
  the fingerprint covers the path, the content, `--replace` and what is at
  the path now, so the same note over a file that changed since is refused.
  Nothing changes for a transaction that declares none of this.
  `maelys agents install` does not offer it yet.
- **`help` fits the terminal.** The general help aligned every description
  on the longest usage: lines of 155 columns for `maelys-hello`, the
  purposes pushed past column 60 with blank space before them. A review of
  the contract named it, and a product had started to work around it. The
  layout is rewritten in the C library and the Python module, alike:
  - **width**: the terminal's when stdout is one, between 60 and 100
    columns; 80 anywhere else, so that a pipe, a file and `data.text` do not
    depend on a window. No line passes it: `help`, `help COMMAND_ID` and
    `help FAMILY` of both reference products are at most 80 columns;
  - **beside or below**: a description stands beside a label that fits its
    column and below one that does not; a line breaks between words, a
    usage between its groups, never inside `[--option VALUE]`;
  - **columns, not bytes**: an accented letter is one column, a CJK
    character two, a combining mark none. A purpose in French no longer
    wraps a third early;
  - **the general help is short**: each command by its pattern and its
    purpose, the product's first, then the ones every program has. It no
    longer repeats every usage;
  - **what every program has in common is named, not repeated**: the global
    options by their names and the agent contract by its first rule, where
    spelled out they were 28 of the 50 lines of `maelys-hello help` and the
    same in every product. `PROGRAM help conventions` has both whole. The
    general help of `maelys-hello` is 33 lines, 13 of them its commands;
  - **a family has its help**: `PROGRAM help FAMILY` and `PROGRAM FAMILY
    --help` list the commands under an identifier, the namespace `describe
    --summary --prefix` selects, each with its usage and its purpose below.
    Words that name no command are still `INVALID_COMMAND` without `--help`.

  The Python module's `help COMMAND_ID` gains the sections of the C
  library's (`USAGE`, `EFFECT`, `OUTPUT`) and its general help the `AGENT
  CONTRACT` paragraph; `display_width()` and `help_width()` are public.
  **What a product can see**: the text of `help` changes in all its forms,
  and the summary of the `help` operand by one sentence; `describe` is
  otherwise untouched, and nothing is to declare. Not done: categories or
  examples declared in the catalog, which would be an addition to the
  contract.

- agent-cli-spec pinned at v2.10.0 (from v2.9.0): the pin, and nothing in
  the framework. 2.10.0 says what a delegate is, on the criterion this
  repository gave when asked: `external: true` when the catalog does not own
  what follows the pattern, the words, the help and the completion there
  being another executable's. A command that keeps its grammar and relays
  the stdio of a child it starts is a `stream` with `external: false`,
  whether it names the child or takes it as an operand, which is `run` of
  `maelys-hello` and `channel exec` of maelys-egress. One rule joins the
  schema: `external: true` implies the effect `execute` and no `protocol`,
  which `MAELYS_CLI_EXTERNAL` and `cli.external()` have always declared. Run
  at the tag on the five programs before the pin moved: no failure.

## 0.5.36 - 2026-10-07

agent-cli-spec 2.9.0 writes down three rules a review of the contract found
broken here by reading; each was run before anything was changed, in C and
in Python. Its kit judges none of them on this repository's commands, the
report says so, and its verdicts do not move at the pin: the tests named
below are what holds them.

- **`--field` on a command that can write is checked against the catalog,
  before the command runs** (2.9.0, section 5). Until now the handler ran
  and a name its data did not carry was refused afterwards: `note write F
  --content hi --apply --field nosuch` wrote the file and answered
  `VALIDATION_FAILED`, where a caller that reads that code concludes that
  nothing changed. A transaction, with or without `--apply`, and an
  `execute` now accept only a name listed in the top-level `required` of
  their output schema. **What a product can see**: a writing command whose
  schema requires nothing, or that declares none, no longer accepts any
  `--field`, and a member its schema leaves optional is refused even when
  the run would have carried it. A `read` still decides on its data.
- **A `json-records` command that failed had already answered, in `jsonl`,
  in C.** `maelys_cli_emit_record()` wrote each line as it came, so a
  command that failed after two records left two lines on stdout and an
  error on stderr, where section 7 says a failure leaves stdout empty. The
  lines are held and written by `maelys_cli_finish_records()`; a trusted
  record is still written verbatim. Python already waited. The header
  promised "written immediately": a consumer that read a long listing while
  it ran now reads it at its end, and output that must flow is a protocol
  stream.
- **`--field` against a format from the environment was refused after the
  command had run.** With `MAELYS_CLI_FORMAT=json`, `note write F --content
  hi --apply --field path` wrote the file and then answered
  `VALIDATION_FAILED`, in C and in Python. The refusal now comes where the
  parser makes it for an explicit `--format json`: before the handler.
- **`MAELYS_CLI_FORMAT` is the default format in C as in Python.** C applied
  it only when no rendering option at all was given, so `--compact` beside
  it answered text, and `--field` with it escaped the refusal above; Python
  let only `--format` and `--json` override it, which is what "default
  format" says. `maelys_cli_invocation_t` gains a private `format_requested`.
- `docs/agent-cli.md` said that `describe --summary` carries
  `globalOptions`, `output` and `invariants`. It does not, in either
  implementation, and the specification forbids it; the sentence was wrong.
- agent-cli-spec pinned at v2.9.0 (from v2.8.1). It also reserves `--expect
  FINGERPRINT` and a required `fingerprint`, to bind a plan to its
  application; optional, and nothing in the framework offers it yet.

One case this release leaves as it is: on a terminal, in text, a
`json-records` command shows each record's human line as it comes, so a
failure can follow lines already shown.

## 0.5.35 - 2026-10-05

- **A Python program's completion launches no process at a Tab.**
  `completion SHELL` of the Python module prints a script that carries the
  candidates of the catalog, the first half of what agent-cli-spec 2.7.0
  opened and maelys-cli#98 asked. Measured on this machine, same shell,
  same word list (`limits --level low --`, 18 candidates): 97 ms per Tab
  under bash 5 and 109 ms under bash 3.2 for the script that calls
  `__complete`, 4.9 ms and 4.0 ms for the one that carries its candidates.
  The C library is unchanged: its `__complete` answers in 8 ms.
  - The script is `__complete` written in bash, zsh and fish over one table
    of the catalog: commands, options not yet given and repeatable ones
    again, `--option=choice`, choices of options and of typed operands,
    digest prefixes, identifiers after `help` and `describe`; hidden and
    unavailable commands and hidden options are not offered; a stream offers
    no shared option; files when there is nothing. After a delegate's
    pattern it calls `PROGRAM __complete`, the catalog not holding those
    words. Its first line names the catalog's `version`.
  - Three implementations of one algorithm are proved, not read:
    `make completion-check` drives every word list of
    `scripts/hello_words.py` and of a new Python completion surface
    (`python/tests/completion_surface.py`: a delegate, a stream, a hidden
    and an unavailable command, variadic and typed operands, a digest, a
    repeatable and a hidden option) in each installed shell against
    `__complete`, and counts the launches of the program: none, and one per
    word list after a delegate. 672 word lists locally, in bash 3.2, bash 5
    and zsh sourced and autoloaded. **fish is not installed on the machine
    this was written on**: its script is driven for the first time by this
    repository's CI, where its first run found that fish 4 reads `?` in
    a pattern as itself: the script counted every option as an operand. The
    surface joins `make conformance-check`, where the kit counts no launch
    and finds the version.
  - Every word of the table matches `[A-Za-z0-9._:/+@%,=-]+`, so a row is
    inert inside single quotes in the three shells. A catalog holding
    anything else gets the script that calls `__complete`, whole.
  - `Program(..., static_completion=False)` declines it, for a catalog that
    depends on the machine it runs on; `program.completion_script(shell,
    static=None)` returns either text. No `completion install`: 2.7.0 makes
    it optional, the parity rule would ask it of the C library too, and a
    package installs its completion.
- The Python module no longer imports `shlex`, `subprocess` and `tempfile`
  with itself, but where a pager or an atomic write needs them: its import
  goes from 67 ms to 25 ms, and one launch of `hello.py` from 133 ms to
  88 ms (medians of 60 interleaved launches; the bare interpreter is 52 ms).
  Every command gains it, a completion that still calls the program first.

- agent-cli-spec pinned at v2.8.1 (from v2.8.0), for its kit. A script that
  carries its candidates is 5 to 7 KB where one that calls `__complete` is
  600 bytes, and the 2.8.0 kit, which compares what `completion SHELL`
  prints on a pseudo-terminal with what it prints into a pipe, failed on
  macOS for a text whose line break fell on the 4096th byte: the terminal
  layer there emits `\r\r\n` at that boundary and the kit translated
  `\r\n` only. Found on the first CI run of the scripts above, reproduced
  60 times out of 60 for one of them and none for the others, reported with
  the remedy; 2.8.1 turns output processing off on its pseudo-terminal and
  compares byte for byte. Nothing else changes: a program that passed 2.8.0
  passes 2.8.1. A Python product that takes the static completion pins
  2.8.1 or later, or its macOS check fails at the whim of its catalog.
- agent-cli-spec pinned at v2.8.0 (from v2.7.0): the pin, and nothing in the
  framework. 2.8.0 is the specification's answer to the five points this
  repository reported while fixing its completion (maelys-cli#98, #99), and
  0.5.34 already does what it now says: a hidden or unavailable command is
  offered neither as a word nor as an identifier after `help` and
  `describe`, which its kit checks; after a delegate's pattern the program
  adds no word of its own, where 2.7.0 compared option names and would have
  failed a program relaying a delegate built on the same trunk; whether
  options are offered before a `-` is typed is the implementation's choice.
  Its kit drives every bash it finds, `/bin/bash` included, and takes a
  program named by a relative path again, so `make conformance-check` drops
  the absolute paths 2.7.0 required. Run at the tag on the four programs
  before the pin moved: no failure.

## 0.5.34 - 2026-10-05

- **The completion scripts did not complete, and every product built on the
  framework ships them.** agent-cli-spec 2.7.0 makes the script a rendering
  of `__complete` and its kit drives each script in its shell; maelys-cli#98
  lists what it found here. Measured on 0.5.33, then corrected in the C
  library and in the Python module, which now print the same three texts:
  - **bash**: `local IFS=$'\n'` came before the slice
    `"${COMP_WORDS[@]:1:COMP_CWORD}"`, and bash 3.2 — `/bin/bash` on macOS —
    joins that slice into one word when IFS holds no space. `__complete`
    received `'help '` as a single word, answered nothing, and the script
    offered files, for every word list. The words are taken first.
  - **zsh, C**: not in the issue, found by running its kit. The script read
    `${words[@]:1:CURRENT-1}`, which zsh 5.9 refuses with `unrecognized
    modifier 'C'`: the function failed at every Tab and nothing was ever
    offered but files. It reads `"${(@)words[2,CURRENT]}"`.
  - **zsh, Python**: `("${(@f)$(...)}")` is one empty element for an empty
    answer, so `_files` was never reached; and the words were not cut at the
    cursor.
  - **zsh, both**: the file opens with `#compdef`, which is the mark of a
    file to autoload from `fpath`, and worked only when sourced — autoloaded,
    the first Tab defined the function and completed nothing. Its last lines
    serve both.
  - **fish, both**: `-f` silenced fish's file completion with nothing in its
    place, and the C script passed `$current` unquoted, which drops an empty
    current word and completes the word before it. The function now offers
    the paths itself (`__fish_complete_path`) when `__complete` returns none.
    **fish is not installed on the machine this was written on**: the text is
    the one the specification's own fixture runs on its Linux runners, and
    this repository's CI is where it is first driven.
- **`__complete` after a delegate's pattern returns the delegate's words in
  every format** (section 9 of 2.7.0). The C library forwarded to the
  delegate in text mode by lending it its standard output, and returned
  nothing in JSON; it now reads the delegate's answer and returns it as its
  own records, drops a word carrying a control byte, and asks the delegate
  for `--format text` whatever `MAELYS_CLI_FORMAT` says. A delegate that is
  not installed is no longer reported on stderr at every Tab. The Python
  module offered its own global options there; it holds no delegate
  executable and returns none.
- **`__complete` is one oracle, not two.** Comparing both implementations on
  the word lists the two reference products share, 15 of 39 differed. The
  Python `_complete` is rewritten on `builtin_complete` of `src/app.c` and
  returns the same words in the same order:
  - options are offered after `--`, no longer on an empty word, where they
    hid the command words and the choices;
  - the choices of an option's own argument (`--level ` returned the other
    options) and the `--option=choice` spelling are completed;
  - a stream command offers no rendering option; the order is the catalog's
    rather than alphabetical.

  And three corrections on the C side, the reference being wrong there:
  - **an operand declared without a kind completed to `true` and `false`**
    (`maelys-hello greet <Tab>`): its kind reads as the flag's. It returns
    nothing, so the shell offers files;
  - a word that starts two commands (`agents install`, `agents status`) was
    returned twice;
  - an unavailable command was offered as an identifier after `help` and
    `describe`, which the Python module and this repository's conventions
    exclude, and where section 6 says "never an unavailable command". The
    test that asserted the contrary since 0.5.0 is reversed.
- Three gates, so that none of this returns: `make completion-check` drives
  the scripts of both reference products in every installed shell and
  compares with `__complete` — every bash found, `/bin/bash` included, since
  a newer bash on the PATH hides 3.2 from the kit, and zsh both sourced and
  autoloaded; `make hello-parity-check` compares `__complete` over 52 word
  lists and the three scripts between C and Python; `dependencies/packages`
  declares `zsh` and `fish` for the Linux runners, so the kit and the check
  judge the three shells there instead of skipping two. Run against 0.5.33
  on macOS, `completion-check` reports 44 differences.
- agent-cli-spec pinned at v2.7.0 (from v2.6.0). The kit drives the scripts
  from a directory of its own, so `make conformance-check` hands it absolute
  paths. Not in this release: the static script and `completion install` of
  2.7.0, which are optional and come next.

- maelys-release adopted at v0.62.3 (from v0.62.2): the three workflow pins,
  nothing else; `[asks: nothing]`, `[writes: tap]`. This repository is one
  the line is about: both formulas are bottled on `macos-15` and `macos-26`,
  so at the next release the `test do` of `libmaelys-cli` and of `maelys`
  runs on a poured bottle, and a test that fails there keeps the formula out
  of the tap instead of shipping it. Both tests are a compile-and-run smoke
  and two commands of the dispatcher; neither reads anything a bottle
  relocates.
- maelys-release adopted at v0.62.2 (from v0.62.1): the two workflow pins,
  nothing else. Its own Impact line says `[asks: nothing]`, and this
  repository adopts anyway for the other half of the line, `[writes: cut,
  migrate, tap]`: those three commands now read back what they pushed
  instead of taking the exit status of a `git push` for a publication —
  `cut` never compared which commit the tag it signed actually names on the
  remote. That is the class of defect that costs a version when it happens
  during a release, and the socle's own conventions name a version marked
  `writes` as one of the two reasons to adopt between releases.

## 0.5.33 - 2026-10-02

- `maelys_cli_process_options_t.exec_by_path`: execute the verified object
  through its own pathname rather than the descriptor held open across the
  check. The default is unchanged and is the stronger guarantee — the object
  executed is the object checked, with no window — and this is the exec the
  module already used for a script, re-checking device and inode against the
  trusted directory immediately before it. It exists for the one program the
  descriptor exec cannot run: `execveat(fd, "", AT_EMPTY_PATH)` leaves
  `AT_EXECFN` as `/dev/fd/N`, and a multi-call binary that reads its applet
  from that name refuses rather than guessing. Reported by maelys-egress,
  whose `channel exec` runs a program the user names, and measured here in a
  container: on Ubuntu's uutils coreutils 0.10.0, `/bin/sleep` answers
  "Security violation: Requested utility `4`" and exits 1 under the default,
  and runs to completion under the option — `argv[0]` and `/proc/self/exe`
  are intact, `AT_EXECFN` is what differs, so no choice of `argv[0]` fixes
  it. Recent Ubuntu ships uutils as its coreutils, so any product running a
  system tool through this API meets it.
- `docs/extensions.md` says how to isolate a faulty extension. A manifest
  the dispatcher cannot trust or understand still stops it entirely, which
  leaves an operator with no command to run — not even `maelys --version` —
  and the way out was folklore: maelys-egress found `MAELYS_COMMANDS_PATH`
  pointed at an empty directory on its own. The document now names both
  ways, in order: move the offending file aside, which the diagnostic
  identifies, or replace the search list for the single command that must
  run. It also says what the second one costs — every working extension
  hidden with the broken one — and that it belongs on one command line and
  never in a profile.

## 0.5.32 - 2026-10-01

- The flag `maelys_cli_process_signal` reads and `maelys_cli_process_wait`
  writes is an atomic. It was a plain `int`, which made the very thing
  `process.h` promises -- signal from one thread while wait blocks in
  another -- a data race in the C11 sense: undefined whatever it does in
  practice, and reported by ThreadSanitizer. Found by maelys-egress on its
  own TSan job, with the trace of its `channel exec` coordinator and its
  `sigwait` thread, against 0.5.31; its pull request could not pass that
  gate, and it could not work around it without serialising the signalling
  it needs. The store is a release after the status it guards and the loads
  are acquires, so a thread that sees the flag sees the status. No lock, no
  pthread dependency, and the guarantee is unchanged: nothing is reaped
  before `release`, so no signal reaches a stranger.
- `make tsan-check`, in `make check`: the one test that really runs signal
  and wait in two threads, built with `-fsanitize=thread` in its own build
  directory, since TSan and the address sanitizers cannot share a binary.
  Skipped with a word where the compiler has no ThreadSanitizer. Verified
  both ways: it reports the race on the flag as it was, naming the same two
  functions maelys-egress named, and passes on the atomic. The behaviour of
  those two threads is tested without a sanitizer too, in `make test`.
- One broken extension no longer costs the dispatcher. A manifest that is
  sound but declares a command this machine cannot run — its executable gone
  or untrusted, another `cliApi`, a digest that does not match — declares
  that command unavailable instead of stopping everything: `describe`
  reports `available: false` with the reason, `commands list` carries
  `available`, `unavailableReason` and `unavailableCode`, completion never
  offers it, and every other command keeps working, the dispatcher's own
  built-ins included. Until here, `maelys --version` died on a stale third-
  party digest: maelys-egress measured it on maelys-oci 0.6.6, whose brew-
  installed binary no longer matches the digest its manifest declares, and
  had to point `MAELYS_COMMANDS_PATH` at an empty directory to run anything
  at all. The worry the old rule answered — an agent must not believe a
  command is absent when it is merely broken — is answered better by
  declaring the command and saying why.
- What still stops the dispatcher: a manifest nothing can trust, invalid
  JSON, an unknown schema, a missing or invalid `cliApi` member, an invalid
  or reserved command name, a relative executable, a command declared twice.
  None of those can build a catalog anyone should rely on, and a relative
  executable is a manifest that is wrong rather than a machine that cannot
  run it.
- `maelys_cli_command_t.unavailable_code`, and `unavailable_code=` in
  `python/maelys_cli.py`: the code an unavailable command answers.
  `UNSUPPORTED` says "absent from this build or version" and is wrong for a
  cause that is not absence, so a digest that does not match answers
  `ACCESS_DENIED`, an executable that is gone `NOT_FOUND`, and a `cliApi`
  this dispatcher does not provide keeps `UNSUPPORTED`. An agent tells an
  incompatibility from a refusal of trust by the code and never by reading a
  sentence. One of the eleven stable codes, refused at startup otherwise,
  and refused without the reason beside it. A rendering flag no longer
  preempts the refusal of an unavailable stream command: asking `--format
  json` of one now answers the envelope that says why.
- `maelys_cli_extension_t` carries `unavailable` and `unavailable_code`, and
  `maelys_cli_extension_load` returns 0 for the four causes above rather
  than -1 — the behaviour of a public function, changed deliberately: the
  dispatcher is its only consumer in the fleet, and `discover` reports what
  it found rather than refusing a directory over one entry.
- Found by the fuzzer on the first run of this change, in CI: a manifest
  declaring another `cliApi` came back unavailable while carrying the
  relative executable it declared, because the `cliApi` verdict preceded the
  path check. A relative executable is now refused before any cause that
  only makes a command unavailable, so every extension the loader returns
  carries an absolute path whether it can run or not; the input is in the
  corpus as `relative-executable-other-api`. The `executable` member is also
  held to the terminal-safety rule its neighbours already had: `commands
  list` prints it, and an unusable extension is listed now, so a path
  nothing resolved reaches a terminal.

## 0.5.31 - 2026-10-01

- A refused manifest names the file that was judged. With a link — what
  every package manager installs — the directory at fault is the one at the
  other end, and the path an operator was given looks irreproachable: the
  diagnostic now carries `, resolved to PATH` and says the file *resolves
  into* an untrusted directory rather than *is in* one. Measured on a cellar
  layout before and after: the first wording sent a reader to a directory
  that was correct.
- `maelys/cli/files.h` gains the requirement `MAELYS_CLI_FILE_TRUSTED_DIRECTORY`:
  the directory holding a file once symbolic links are resolved must be owned
  by root or the caller, closed to group and world, and still hold that very
  object, judged on the descriptor the directory was opened through.
  `MAELYS_CLI_FILE_NOT_WRITABLE_BY_OTHERS` says who may write a file's bytes
  and says nothing about who may put other bytes at its path; this says only
  root or the caller may, which is also what lets a link be followed as
  safely as refused. `python/maelys_cli.py` gains `FILE_TRUSTED_DIRECTORY`
  with the same rule, explanations and errno.
- The `maelys` dispatcher reads a manifest with that requirement instead of
  `MAELYS_CLI_FILE_NO_SYMLINK`, so a manifest is now trusted exactly as the
  executable it declares — canonicalized, then judged with its directory.
  Homebrew links everything it installs from its cellar into the prefix, so
  every brew-installed manifest was refused (`Manifest
  /opt/homebrew/share/maelys/commands/egress.json is untrusted: path is a
  symbolic link`) and the dispatcher would not start at all on a machine
  carrying one, which is also why `make install-check` could not pass there.
  Refusing the link was never what protected against a link being rewritten
  by whoever controls its directory — someone who can write that directory
  can replace a plain manifest just as easily — and the directory rule is
  strictly more than was asked before: a manifest whose own modes are safe
  but whose directory is group-writable used to be accepted and is now
  refused. `docs/extensions.md` states the rule, what it protects, and the
  two consequences (a package manager's prefix is trusted for its owner and
  not for root; the resolved parent is judged, not every ancestor, since
  `/opt/homebrew/Cellar` is group-writable and an ancestor walk would refuse
  Homebrew while adding little). `docs/migration.md` records what this asks
  of maelys-oci and maelys-egress, whose manifests are the ones that were
  refused: nothing, beyond a store directory closed to others and a `sha256`
  computed over the binary as installed.

- maelys-release adopted at v0.62.1 (from v0.60.0), with `adopt . --product
  maelys-cli --apply`: the workflow pins and the managed
  `scripts/checkout-dependency.sh`. 0.61.0 is the one version since that
  asks this repository a gesture, and it asks it as a product that pins: the
  script clones from a git bundle when `MAELYS_DEPENDENCY_BUNDLES` names
  one, so a runner that may not read a private pin can be fed by a machine
  that may. Nothing else changes here — both pins of this repository are
  public, so no carry job and no `carried_dependencies` line are added to
  `ci.yml`, which the socle leaves to the product. 0.61.0 also makes `check`
  note a product with no fuzzing it can see, the third of the three points
  this repository sent after 0.57.1 and the last one open; this repository
  reads `ok tests/fuzz/: the socle's fuzz job runs it`. 0.62.0 verifies a
  release tag's signature against a list of allowed signers the socle
  publishes, read at the commit the product pinned, and asks nothing of a
  product signing with the key the fleet already uses.
- `maelys_cli_process_start()`, `_signal()`, `_wait()` and `_release()`: a
  program started with descriptors it inherits, signalled while it runs and
  waited for separately. `run` had neither — it inherits 0, 1 and 2, closes
  everything else at `exec` and blocks until the end — so a product needing
  either had to write the `fork`/`exec` the framework exists to keep out of
  products. `options->inherit` maps a descriptor of the caller onto the
  number the program expects, and the mapping is applied as a whole: every
  source first moves above the highest target, then each target is installed
  by `dup2`, which clears the close-on-exec flag it would otherwise keep.
  That order is what makes `3 -> 4` beside `4 -> 3` work, one source reach
  two targets, and a target equal to its own source arrive open; it also
  moves the three descriptors the child still needs — the error pipe, the
  held executable and its directory — out of the way of a target that would
  otherwise land on one of them and start the program without its
  descriptor, silently. Refused before the `fork`: a target below 3, two
  entries naming one target, a source that is not open, more entries than
  `MAELYS_CLI_PROCESS_MAX_INHERIT`.
- The handle holds the program's process id reserved until `release`: `wait`
  learns the status through `waitid` with `WNOWAIT` and reaps nothing, so
  `signal` from another thread can never reach a stranger that inherited the
  number — the race a product cannot close from outside. `signal` after
  `wait` is `ESRCH` and sends nothing; a second `wait` reports what the
  first noted. `run` is now `start` + `wait` + `release`, one
  implementation, its behaviour unchanged. Asked by maelys-egress for
  `channel exec`, which hands a mediated-connection socket to a program on a
  declared descriptor and relays signals to it from its `sigwait` thread;
  the three ways a target could have started the program without its
  descriptor are theirs, read in this repository's code before any of this
  was written.
- `maelys_cli_environment_to_envp_inherited()`: the caller's own environment
  with an overlay applied over it, the overlay winning on a name already
  carried. `maelys_cli_environment_to_envp()` builds the overlay alone,
  which is what a product wants when it replaces an environment and not what
  it wants when it adds two variables to one.
- No Python counterpart: `python/maelys_cli.py` has never carried the
  process primitives — the pager is its only `subprocess` call — so this
  adds nothing to a parity it does not have. A product written in Python
  that needs this reaches for `subprocess` with `pass_fds`, which is the
  same mapping with the same hazards and none of the refusals.

## 0.5.30 - 2026-09-24

- maelys-release adopted at v0.54.0 (from v0.51.1); the three managed files
  change and nothing else. 0.54.0 renames the legs of `check-product.yml`
  (`check (linux)`, `check (linux-arm64)`, `check (macos)`) so a required
  context stops carrying an image's version; this repository's ruleset
  requires `ci` alone, so there was nothing to narrow before adopting nor
  to widen after. 0.53.0 fixes the socle leaving a product's working copy
  detached — what happened here twice, reported as such — by moving only
  what it put under its own root; it also materialises the socle itself
  under `$MAELYS_DEPENDENCIES_DIR/maelys-release` from the `uses:` line,
  which `scripts/checkout-dependencies.sh` now does, attempted and never
  required. 0.52.0 announces a coming rule a version early through `check`.
- `docs/architecture.md` leaves this repository with its history, by
  `maelys-release migrate`, for the product's private documentation: the one
  prose document of `docs/` that the public `README.md` does not link. The
  five others stay, as the socle's own note says, until maelys-cli has a
  destination its readers can open. Its row leaves `docs/topics.tsv`.
- `docs/api-reference.md` and `docs/python.md` open on a `VERIFIED by`
  marker naming the check that holds them (`api-doc-check`,
  `python-doc-check`): the "verified reference" of the documentation
  policy (maelys-platform#95), a document `make check` reads and a public
  library cannot move into a private repository its contributors cannot
  open. `maelys-platform docs` classes them `verified`; they stay, with no
  destination. The five other prose documents stay held by the public
  README until a site documents maelys-cli.
- maelys-release adopted at v0.56.0 (from v0.54.0): the workflow pins and
  the managed prose of `AGENTS.md`, `CLAUDE.md` and the release skill, which
  now open on the rules every repository shares and name the rename order
  with its missing word — narrow, adopt, *merge*, widen — that 0.55.0
  restored. 0.56.0 sorts `docs/` on maelys-platform's conditions: the two
  verified references are `ok` rather than noted, and the five prose pages
  the public README links are named as held. `cut` now refuses an entry
  that does not name a dependency whose pin moved since the last tag.
- maelys-release adopted at v0.57.1, through v0.57.0 (from v0.56.0):
  workflow pins and the managed prose. `adopt` now says whether anything
  since the pin asks this product a gesture — nothing did: the adoption is
  by choice, and the socle says so in its JSON (`current: true`), as this
  repository had asked. 0.57.0 also spells the changelog heading it asks for
  as the entries spell it, and reports the pre-0.54.0 leg names as aliases
  so a rename never narrows a protection; neither touches a ruleset that
  requires `ci` alone. The socle now documents its own command line through
  this framework's generator, and holds itself to `check .` in its CI.
  0.57.1 only corrects `protect`, which runs at the checkout and was never
  run here: it moves the two workflow pins and nothing else.
- Fuzzing, which this repository did not have: the shared CI's fuzz job had
  been skipped on every pull request, for want of a command to run. Four
  harnesses under `tests/fuzz/`: `maelys_cli_run` on the catalog of
  `tests/catalog_surface.c`, which declares every form, so parsing, help,
  `describe`, completion and `__complete` read words an agent could type;
  every parser of `values.h`, whose accepted values must lie within the
  bounds given; the core's JSON validator and formatter, and the writer,
  whose output must validate whatever string it was handed; and
  `maelys_cli_extension_load` on arbitrary manifests. `make fuzz-smoke`
  replays the committed corpus, with every truncation and single-byte
  mutation of each seed, as plain programs: part of `make check`, so of
  every leg and of `make asan-ubsan`. `make fuzz` runs libFuzzer itself,
  bounded by `FUZZ_TIME`, and is the CI's `fuzz_command`.
  `tests/catalog_surface.c` keeps its catalog at file scope and its `main`
  behind `CATALOG_SURFACE_NO_MAIN`, so the harness drives the same catalog
  the property test and the conformance kit judge.
- maelys-release adopted at v0.60.0 (from v0.57.1): workflow pins and the
  managed prose. Two versions since ask this repository a gesture. 0.58.0,
  as a public one: the managed blocks of `AGENTS.md` and `CLAUDE.md` stop
  naming the private documentation repository, and so does the rest of this
  repository's unreleased text — the pointer `migrate` had
  written into `AGENTS.md` for the moved architecture document, and the
  entry above. Entries of published versions are left as they were tagged.
  0.58.0 also refuses a changelog title present twice and makes `protect
  --apply` refuse from a withdrawn version, two of the three points this
  repository sent after 0.57.1; the third, that `migrate` wrote the private
  documentation repository into the `AGENTS.md` of a public product, is
  fixed in 0.59.2, which names this repository's pull request. 0.60.0
  removes the pre-0.54.0 leg aliases, three jobs fewer on every pull
  request; this ruleset requires `ci` alone and required no alias, which
  `protect .` confirms.
- A build directory remembers the command line it was made with and drops
  what it holds when that line changes. Each variant has its own directory,
  so the sanitizers were never at risk; a flag passed by hand inside one
  was: `make check CC=gcc` after a build with cc relinked the objects of cc
  without recompiling a single source, which is how a diagnostic only one
  compiler emits stays invisible until CI — the signed-`char` defect of
  0.5.28 was found twice by the x86 leg and never here. The comparison
  happens while the makefile is read, and removes the stale objects there,
  rather than through a stamp every rule depends on: the make of macOS is
  3.81, which compares modification times to the second, so an object
  written in the same second as the stamp reads as up to date and is kept.
  Nothing is written on `make clean` or under `make -n`. Asked by
  maelys-warden, which compares its own flags and had found the equivalent
  defect at home.

## 0.5.29 - 2026-09-14

- Python: a `hex` argument or operand states its width with `digits`, an
  integer or a pair such as `[40, 64]`, and `describe` emits it so — the
  shape the C reference emits for `MAELYS_CLI_HEX` and `MAELYS_CLI_HEX_OR`.
  It bounded the length with `minimum`/`maximum` instead, a shape the
  contract allows too, so the same `--digest` was described one way by
  `maelys-hello` and another by `hello.py`; no product of the fleet
  declares a hex value in Python, so only the fixture changes. A `hex`
  without `digits`, or with `minimum`/`maximum`, is refused when the
  `Program` is built, as the C catalog validation refuses a hex without a
  width; `digits` on any other kind is refused too. `make
  hello-parity-check` compares the value members the two hellos declare
  under the same name, so a divergence cannot return in silence.
- `describe` states a bound of an `unsigned`, `size` or `duration` value
  only when the declaration does. It wrote `"minimum": 0` for every such
  value, the floor of the kind itself, and `"maximum": 18446744073709551615`
  for a maximum of 0, which the catalog defines as unbounded: a sentinel
  leaked as a number above 2^53 that a JavaScript reader cannot hold
  exactly, where an absent member says what was meant. The parity check
  found it on its first run, on `--memory` and `--wall-time` of the hellos;
  in the fleet it changes the descriptor of `--grace-seconds` of maelys-oci
  and of `--max-total-blob-bytes`, `--approvals` and `--required-approvals`
  of maelys-git-core, each into a shape the contract allows equally. The
  parser is unchanged: a maximum of 0 still accepts every value. Python
  drops a declared `minimum=0` on those kinds for the same shape.

## 0.5.28 - 2026-09-14

- `maelys-cli-embed` writes a byte above 127 as `(char)N`. It wrote every
  byte as a bare integer into a `const char[]`, and 226 fits no signed
  `char` while -30 fits no unsigned one, so a UTF-8 byte in an embedded
  text or schema description failed `-Werror=conversion` on x86 Linux and
  passed on arm64 Linux and macOS, where `char` is unsigned. CI found it
  twice in three days on an em dash in the agent texts; the cast is an
  implementation-defined conversion on both signednesses, with no
  diagnostic. Applied after every `--define` substitution ran on the bare
  values, so a pattern matches the same stream as before. The embed test
  now embeds UTF-8 and compiles it under `-Wconversion -Werror` with both
  `-fsigned-char` and `-funsigned-char`, reading it back byte for byte. The
  installed agent texts stay ASCII by habit, no longer by necessity.
- agent-cli-spec pinned at v2.6.0 (from v2.5.0). 2.6.0 lets an operand
  declare `digits`, `algorithms` and `pattern`, which only an option's
  argument could carry: an operand describes its value exactly as an
  argument does. The framework already emitted `digits` and `algorithms`
  on a typed operand, through the argument writer, so a hex operand was
  described in a shape the 2.5.x schema refused — what maelys-git-core
  read against the 2.4.0 schema, and what the property test could not see
  because its one typed operand was a path. Conformant since 2.6.0 without
  a change; the fixture now declares a fixed-width hex, a two-width hex, a
  digest and a patterned string operand, so the property test judges them.
- `maelys_cli_operand_t.pattern`: an operand takes a pattern as an option
  does — on a string or path kind, compiled at startup, refused otherwise —
  and the parser enforces it through the same synthetic descriptor that
  types the operand, in the operand's own wording. `python/maelys_cli.py`:
  `cli.operand(..., algorithms=, pattern=)`, the same refusal at
  declaration, enforced by `parse_value` as for an argument.
- 2.5.1 makes normative what this repository already did, and asks one
  thing more of a framework: the kit run against a program declaring every
  form it offers, not only a document validated against the schema.
  `make conformance-check` now runs the kit on `tests/catalog_surface`
  beside the three products (352 passed at 2.6.0). Reported in #69.
- Recorded, not changed: a hex width is `digits` in C and a length
  `minimum`/`maximum` in Python, both allowed by the contract, so the two
  reference implementations describe the same declaration differently.

## 0.5.27 - 2026-09-14

- maelys-release v0.51.1 adopted (from v0.40.1). The pinned dependencies now
  live under one root, never beside this repository: `maelys-release.conf`
  declares `[dependencies] apart`, `Makefile`, `CMakeLists.txt` and the two
  check scripts derive `maelys-json` and `agent-cli-spec` from
  `MAELYS_DEPENDENCIES_DIR`, and a build with no root fails on its own
  message — naming `maelys-release dependencies . --apply`, which
  materialises the pins under `~/.cache/maelys-release/dependencies/maelys-cli`
  — instead of reading whatever sits beside the repository. The managed
  `scripts/checkout-dependencies.sh` (plural) writes every pin under a root
  and prints the variable; every CI job that builds runs it into
  `$GITHUB_ENV`, and the `dependency_checkout` input, ignored by the socle
  since 0.6.0, is gone from `ci.yml`. Workflow pins, the managed
  `AGENTS.md`/`CLAUDE.md` block and the installed skill follow; `docs/cli.md`
  and `docs/cli-contract.json` are unchanged. Two stale Makefile comments
  fixed on the way: the maelys-json pin was quoted as `v0.1.0`, and the
  property test was still said to be outside `check`.
- agent-cli-spec pinned at v2.5.0. `input.constraints` states the
  cross-option rules rather than repeating them, and an all-or-none entry
  carries no name: its options are the whole rule, the name stays on each
  option's `group`, and the kit now checks that a command's entries and its
  groups agree. `describe` drops the `group` member it put on those entries —
  the second of the two members `make describe-schema-check` had found, the
  one this repository could not decide alone. With both closed, that check
  is part of `make check`. The contract ships the exhaustive reference
  catalog this repository's property test had suggested, and the kit's
  report names what it cannot see: declarations a program never emits.
- A command states the rules its option fields cannot say:
  `MAELYS_CLI_CONSTRAINTS(array)` of `MAELYS_CLI_CONSTRAINT(kind, options)`
  entries, appended last to `maelys_cli_command_t` with zero as neutral.
  `MAELYS_CLI_CONSTRAINT_EXACTLY_ONE` has no option-level form, so this is
  its only site — five sources of policy, exactly one of them, zero refused
  as two are, which is maelys-warden's case and what `conflicts_with` could
  not express (ten half-declarations that still accept the empty choice).
  `_AT_MOST_ONE` and `_REQUIRES` (the first option requires every other)
  state over several options what the pairwise fields say. Validated at
  startup — known options of the command, no duplicate, at least two — and
  enforced by the parser in the causal slot of the dependencies; stated by
  `describe` after the derived entries. `MAELYS_CLI_CONSTRAINT_ALL_OR_NONE`
  is refused at startup: all-or-none is declared by `.group`, and a rule has
  one declaration so that `describe` and the parser cannot drift apart.
  Reported by maelys-warden.
- `python/maelys_cli.py`: `cli.constraint(kind, *options)` and the
  `constraints=` command keyword, the same kinds, refusals and causal slot.
  The Python `describe` already carried no name on its all-or-none entries;
  the C one did — a divergence between the two reference implementations
  that the property test, which judges the C output, is what surfaced.

## 0.5.26 - 2026-09-14

- Fix: an option declared with `MAELYS_CLI_HEX_OR` describes its two accepted
  lengths as `"digits": [40, 64]`, the array the contract already declares,
  instead of `"digits": 40` beside an `alternativeDigits` member that the
  `argument` definition — closed with `additionalProperties: false` — never
  allowed. The framework had invented a shape next to the conforming one, and
  the unit test pinned the invented one, so it checked the framework against
  itself rather than against the contract. `make describe-schema-check`, which
  validates against the pinned schema, is what told them apart; it now reports
  only `constraints[].group`, whose repair belongs to agent-cli-spec.
- `make describe-schema-check` validates what the framework can serialize,
  not only what the reference products declare. `tests/catalog_surface.c`
  uses every declaration macro of `catalog.h` and every descriptor field,
  and `scripts/describe-schema-check.py` validates its catalog-wide,
  `--summary` and per-command `describe` against `schemas/describe.json` of
  the pinned specification, through that specification's own validator. The
  check also refuses while a declaration macro is missing from the fixture,
  comments excluded, so a macro added later cannot escape by never being
  exercised. It reports two members the 2.4 contract does not allow —
  `argument.alternativeDigits` from `MAELYS_CLI_HEX_OR`, and
  `constraints[].group` from all-or-none groups — which no product of this
  repository declares and the conformance kit therefore never judged. It is
  not in `make check` until a specification change accommodates them; the
  shape of `describe` is never changed here first. Reported by maelys-git-core.
- CI gains a `ci` job that succeeds only when `check`, `packaging`, `python`
  and `gcc` all did, and `main`'s branch rule requires that one status
  instead of the nine it required before. Those nine are named after a
  runner or the socle's matrix (`packaging (macos-15)`, `check / check
  (ubuntu-26.04)`), so a socle bump or a runner rename would have left the
  rule waiting on a status that no longer reports, blocking the branch with
  nothing downstream to lift it. `AGENTS.md` states the rule and its one
  door: the repository-admin role may merge what the rule refuses, for an
  infrastructure failure, as a human act — an agent session never does.
- maelys-release v0.40.1 adopted (from v0.38.0): workflow pins only. The
  managed `AGENTS.md`/`CLAUDE.md` block and the installed socle skill are
  unchanged, and so are `docs/cli.md` and `docs/cli-contract.json`. The
  versions in between carry `cut`'s audit of its own write, which this
  product reported (0.40.0) and whose refusal it then narrowed: a carrier
  that still holds the old version stops the release, a carrier that holds
  neither is a note, because a file that has simply stopped naming a version
  reads identically to one a cut forgot (0.40.1). The audit finds this
  product's `VERSION` and `include/maelys/cli/version.h`, both already
  covered by the `[cut] after-version` declared here, so it passes silently.
- `maelys-release.conf` declares `[gate] none`: this repository publishes
  without an approval step on the `release` environment, and says so instead
  of leaving the socle to report the gap at every `preflight`. What guards a
  publication here is upstream of the environment — a signed annotated tag on
  `main`, which only the signing key can create, on a commit whose checks
  `maelys-release cut` verifies twice, once on the release commit and once on
  the merge commit it tags. The socle's conventions note that an approver who
  may approve their own deployment is a pause rather than a control; the
  declaration names what the environment actually holds. Arming a reviewer
  later is one `gh api` call and `reviewer` on that line.

## 0.5.25 - 2026-09-11

- maelys-json pinned at v0.2.0 (from v0.1.6), which **removes**
  `maelys_json_value_pointer` and `maelys_json_document_parse_file_bytes`.
  0.1.6 had added them on this product's integration report, and the same
  report then observed that neither maelys-cli nor maelys-git-core has a
  call for either: a manifest is a flat object, and files are read by the
  consumer's own bounded reader. Nothing here called them, so no code
  changes; `maelys_json_error_pointer`, which this product does use, is
  untouched. `MAELYS_JSON_ABI_VERSION` is 2 and the CMake package declares
  0.2.x incompatible with 0.1.x, so the version this repository asks for
  moves with it: `find_package(maelys-json 0.2)` in `CMakeLists.txt` and in
  the installed `maelys-cli-config.cmake`, `maelys-json >= 0.2` in
  `maelys-cli-extension.pc`, and `docs/abi.md` says 0.2.
- maelys-release v0.38.0 adopted (from v0.28.1): workflow pins, the managed
  `AGENTS.md`/`CLAUDE.md` block and the installed socle skill. No content of
  `docs/cli.md`/`docs/cli-contract.json` changed. The block carries three
  rules this repository did not have: the release ceremony is
  `maelys-release cut DIR X.Y.Z --apply` then `--tag --apply`, a failed
  release is replayed with `gh workflow run release.yml --ref vX.Y.Z -f
  tag=vX.Y.Z` (`--ref` names the tag, because the `release` environment only
  accepts tags `v*`), and the prose of this repository belongs in maelys-docs
  rather than in `docs/` here.
- `maelys-release.conf` declares `[cut] after-version sh tools/sync-version.sh`.
  This product's version is materialised twice, in `VERSION` and in the
  `MAELYS_CLI_VERSION*` macros of `include/maelys/cli/version.h`, and
  `make check-version` fails when they drift. `cut` writes `VERSION` and
  commits the bump alone, so without this the header would stay behind and
  the release pull request's own checks would fail. The new script rewrites
  the four macros from `VERSION`, and `--check` reports drift without
  writing.

## 0.5.24 - 2026-09-11

- The dispatcher's sources move from `cmd/maelys/` to `cli/`, the spelling
  maelys-egress, maelys-oci and maelys-warden already use for the single
  binary a product builds. `cmd/<name>/` is maelys-git-core's convention,
  where five distinct executables justify one directory each; this
  repository builds one. Sources only: no header, no artifact, no installed
  path and no public name changes, and `git` records the three files as
  renames.
- maelys-json pinned at v0.1.6 (from v0.1.3). Every version in between is
  additive: 0.1.4 adds `maelys_json_writer_object_begin_except` and
  `maelys_json_error_pointer`, 0.1.5 moves the fuzz harnesses, 0.1.6 adds
  `maelys_json_value_pointer` and `maelys_json_document_parse_file_bytes`,
  hardens the contract of `error_pointer` and escapes the pointer in
  `maelys-json-canon` — the last three from this product's integration
  report. None of the new functions has a use here: a manifest is a flat
  object, so a semantic error already names its member, and manifests are
  read through `maelys_cli_read_trusted_file()`, never `parse_file`. The
  README no longer names a maelys-json version of its own, which had
  drifted to `v0.1.0`: it points at `dependencies/maelys-json.pin`.
- A manifest that does not parse now names the failing value by its RFC 6901
  JSON Pointer next to the line and column it already gave (`Manifest /path
  is not valid JSON at /version: line 1, column 25 ...`), so an agent reading
  the `PROTOCOL_FAILED` envelope has a structural position instead of a
  lexical one to recount. The pointer is omitted at the document root, where
  it names nothing, and when a key on its path carries a terminal control:
  the pointer decodes manifest keys and the metadata check never ran for a
  document that did not parse, so it is held to the rule `version` and
  `summary` already follow. `maelys_json_writer_object_begin_except` has no
  use here: maelys-json is read-only in this product, in `src/extension.c`
  alone, and the envelopes are written by the core's own writer.

## 0.5.23 - 2026-09-11

- agent-cli-spec pinned at v2.4.0. `--field NAME`, a rendering option in
  `globalOptions`, renders one top-level member of a command's `data`
  instead of the whole result, by the section 7 pipe rules extended to
  every JSON shape: an array of objects is one row per object, any other
  array is one value per line, an object is one row of its members, any
  other scalar is its escaped value on one line; in `jsonl` mode an array
  is one compact value per line and anything else is exactly one line, so
  rendering never depends on data shape. `--field` conflicts with an
  explicit `--format json`/`--json` (a filtered envelope would not
  validate against `outputSchema`), caught by the parser when both are
  explicit and again at reply time for `MAELYS_CLI_FORMAT=json`; a field
  name absent from `data` is `VALIDATION_FAILED`, discovered only once the
  handler has run. `jsonl` is now accepted on any command when combined
  with `--field` (previously refused outside `json-records`). Refused, like
  `--pager`, by a `protocol-stream` command.
- `python/maelys_cli.py`: `Invocation.field`, `field_text()`, `field_jsonl()`,
  the same causal-order refusals. `Program.guide()` also fixed to spell a
  free-string global option's argument by its name instead of assuming
  every option with an argument declares `choices` (latent since
  `--field` is the first such option).

## 0.5.22 - 2026-09-11

- Licensing: the repository's own `.claude/skills/maelys-cli-framework/SKILL.md`
  now carries the CC-BY-4.0 notice, like the installed
  `share/agents/claude-skill.md` (flagged by maelys-platform's audit).
  `LICENSING.md` names both cases under one section.
- maelys-release v0.28.1 adopted (from v0.21.1): workflow pins only, plus
  `scripts/checkout-dependency.sh` support for a pinned dependency's own
  submodules (declared, never automatic) and CC-BY-4.0 attribution on the
  socle's own installed skill and `AGENTS.md`/`CLAUDE.md` block. No
  content of `docs/cli.md`/`docs/cli-contract.json` changed. Versions
  v0.22.1 through v0.27.0 in between were no-ops for this product
  (resilient `apt-get`, opt-in packaging targets, publish channels,
  fuzzing, declarations output) or already matched (v0.28.0's agent-text
  attribution, already implemented in 3f65948/PR #45).

## 0.5.21 - 2026-09-10

- maelys-release v0.21.1 adopted (from v0.15.1): `docs/cli-reference.md`
  is now `docs/cli.md`, one name for every product's generated reference;
  `docs/cli.reference` declares what the socle cannot guess (`[build]
  build/release/bin`, `[programs] maelys maelys-hello`). The socle now
  regenerates and compares `docs/cli.md`/`docs/cli-contract.json` itself,
  using this repository's own `tools/generate_cli_reference.py` at the
  commit it is checked out at (maelys-cli does not pin itself): `make
  generate-cli-reference` and `make contract-check` are gone, replaced by
  `maelys-release check .` locally and `check-product.yml` in CI. No
  content change to the reference itself.

- The four texts `maelys agents install` writes (the `AGENTS.md`/`CLAUDE.md`
  block, `docs/maelys-cli-guide.md`, `.claude/skills/maelys-cli-command/SKILL.md`)
  now stamp the commit next to the version, e.g. `maelys-cli 0.5.20
  (bd7f689)`: a tag alone does not identify content, and a consumer's own
  pin is already a tag-and-commit pair for that reason. `tools/maelys-cli-commit`
  answers `git rev-parse` in a checkout, the new `COMMIT` file's
  `export-subst` expansion (`.gitattributes`) in a source archive that has
  none (a GitHub tag tarball, which Homebrew's `--build-from-source`
  builds from), or `unknown`. Consumers regenerate with `maelys agents
  install DIR --apply` to pick up the new stamp; the marker text changed,
  not its meaning.

## 0.5.20 - 2026-09-07

- `python/maelys_cli.py`: fixes issue #39, `--color` reaches the C
  invocation but not the Python one. `Invocation.color`,
  `.color_stdout` and `.color_stderr` mirror
  `maelys_cli_terminal_detect()`'s per-stream resolution
  (`terminal_color()`); a handler reads them instead of re-scanning
  `sys.argv` or the environment. The runtime's own failure rendering uses
  the same resolution, honoring an explicit `--color never` even before a
  command resolves, never an unresolved `--color always` (the C prescan's
  asymmetry).

## 0.5.19 - 2026-09-06

- agent-cli-spec pinned at v2.3.1: the `--prefix` grammar is written with a
  plain group, as the common dialect requires; the parser still accepts a
  product pattern spelled with `(?:`.
- maelys-release v0.15.1 adopted: release assets through a protected draft,
  `workflow_dispatch` replays the complete flow for an existing tag, checks
  and publication on Ubuntu 26.04. The product's own CI jobs move to the
  same runners.

## 0.5.18 - 2026-09-06

- agent-cli-spec pinned at v2.3.0. The trunk options `--progress
  auto|always|never`, `--verbose` and `--pager auto|always|never` exist on
  every command and in `globalOptions`: diagnostics on stderr in text mode
  only (`maelys_cli_verbose()`, `maelys_cli_detail()`,
  `maelys_cli_progress_wanted()`, `maelys_cli_progress()`,
  `maelys_cli_progress_done()`), silent under `--format json` or `jsonl`;
  the text rendering goes through `PAGER` (POSIX quoting, no shell) or
  `less` with `LESS=FRX` when stdout is a terminal, never in a pipe, in
  JSON or under `--non-interactive`; `--pager` is a rendering option that a
  protocol stream refuses.
- `.pattern` is enforced by the parser as POSIX ERE (`VALIDATION_FAILED`),
  and a pattern that does not compile is refused at startup; the `(?:` group
  of the contract's own `--prefix` grammar is compiled as a plain group. Text records into a pipe are
  tab-separated rows (union of member names sorted by code point, strings
  unquoted and escaped, other values compact JSON); the human line is shown
  on a terminal only. `describe --summary` no longer carries
  `globalOptions`, `invariants` and `output`.
- `python/maelys_cli.py`: the same trunk options, `Invocation.verbose`,
  `progress`, `pager`, `progress_wanted`, `detail()`, `show_progress()`,
  `progress_done()`, `record_text()`, `pager_command()`, `page_text()`;
  `pattern` enforced with `re.search`; `Program` refuses an invalid
  pattern.
- Fix: an external program started by `maelys_cli_process_run()` or
  `maelys_cli_process_replace()` keeps the caller's working directory. Since
  0.5.16 the pathname exec (macOS, and Linux for a script) changed to the
  executable's directory first, so every dispatched `maelys` extension and
  every delegate ran in its own directory and relative operands broke. The
  anchored inode check stays; the exec uses the canonical absolute path.

## 0.5.17 - 2026-09-06

- Security: trusted executables now require an absolute shebang interpreter
  and refuse interpreters named `env`, closing hidden current-directory and
  `PATH` lookups behind an otherwise absolute `execve` call.
- Security: extension `version` and `summary` metadata must be terminal-safe
  single-line UTF-8, preventing ANSI, line and bidirectional controls from
  reaching `maelys help` or `maelys commands list`; Arabic and left-to-right
  or right-to-left marks are covered with the other bidirectional controls.
- These process and extension facilities are C-only and have no Python
  counterpart.

- Installed agent texts (`share/agents/`) use CC-BY-4.0 with attribution to
  David Bromberg. Managed blocks, guide and skill retain their notices when
  installed; Make and CMake distribute the license. Other templates stay CC0.

## 0.5.16 - 2026-09-05

- maelys-release v0.14.2 adopted: workflows only (`uses:` lines at 1749a35;
  the generated header no longer carries the literal `\n` of 0.14.0).
- Security: `maelys-cli-embed --define` now performs literal byte
  substitution with `od` and `awk`; replacement text cannot become a `sed`
  program or execute a command. Invalid definition names are refused, with
  an adversarial regression test.
- Security: trusted extension manifests are checked and read through one
  descriptor; `maelys agents install` resolves and writes every managed path
  relative to an open project directory and refuses symbolic-link parents.
  Manifest executable aliases are canonicalized before checking and hashing.
- Security: external execution holds the checked executable and its trusted
  parent open through `exec`; Linux executes binaries by descriptor. Other
  inherited descriptors are marked close-on-exec, preserving the error pipe
  so interpreter and `exec` failures reach the parent as `errno`.
- Text failures, warnings, confirmations and dispatcher startup errors escape
  terminal control bytes originating in arguments or metadata.
- `python/maelys_cli.py`: explicit flag values now accept only the C
  spellings (`true/false`, `yes/no`, `on/off`, `1/0`); malformed values are
  refused instead of enabling transactional `--apply`. Text diagnostics also
  escape terminal control bytes.

## 0.5.15 - 2026-09-05

- maelys-release v0.14.0 adopted: the declarations move from `adapter/` to
  `dependencies/` (`dependencies/agent-cli-spec.pin`,
  `dependencies/maelys-json.pin`, `dependencies/packages`), the layout the
  socle now requires; the Makefile, the documents and the generated files
  follow. maelys-json pinned at v0.1.3 (packaging and test corpus only; the
  library API is unchanged).

## 0.5.14 - 2026-09-05

- agent-cli-spec pinned at v2.2.0: a hidden option. `.hidden` on
  `maelys_cli_option_t` keeps the option out of the derived synopsis, the
  help and the completion while the parser accepts it and `describe` lists
  it with `hidden: true` (emitted only when true); the catalog validation
  refuses a hidden required option. `maelys-hello greet --trace` is the
  example.
- `python/maelys_cli.py`: `hidden=` on `option()` and `flag()`, the same
  behavior; `Program.warn(message)`, the counterpart of `maelys_cli_warn()`.

## 0.5.13 - 2026-09-05

- `python/maelys_cli.py`: `synopsis=` on every declaration function
  overrides the derived usage, as `.synopsis` does in C (must start with
  the pattern; the catalog and `describe` still carry every option). For a
  product whose trial options should not appear on the usage line.
- `python/maelys_cli.py`: its public API is declared stable in
  `docs/python.md` ("Stability of the module"), with the versioning of the
  C library: additive within `0.5`, a `0.6` otherwise, and every change to
  the module named in this changelog under a line starting with the module
  path, for the consumers that vendor the file at `adapter/MAELYS_CLI_PIN`.
  No code change.

## 0.5.12 - 2026-09-05

- `python/maelys_cli.py`: the framework for a product written in Python,
  one file, standard library only, Python 3.9 or later. The declaration
  vocabulary mirrors the C macros (`cli.read`, `cli.records`,
  `cli.transaction`, `cli.execute`, `cli.stream`, `cli.external`;
  `cli.operand`, `cli.option`, `cli.flag`, `cli.argument` with every value
  kind of the contract), with the built-ins, the envelopes, the exit codes,
  the causal order of refusals, `describe --summary --prefix`, the
  completion and `MAELYS_CLI_FORMAT`. `python/examples/hello.py` is its
  reference product, checked by `python/tests/test_maelys_cli.py` and by
  the conformance kit in `make check`. `docs/python.md` is the guide; the
  agent texts mention the module.
- The Python module follows the C library as its reference: `pattern` is
  informative, `MAELYS_CLI_FORMAT` accepts `json` and `text` only, an
  `OSError` maps to the stable code through the table of
  `maelys_cli_file_error_code()` (`file_error_code`, `file_failure`), and
  the file primitives of `files.h` exist with the same requirements,
  errno values and explanations (`open_trusted`, `read_trusted_file`,
  `read_regular_file`, `check_file`, `write_file_atomic`, `zero`,
  `FileError`). `AGENTS.md` and the framework skill require the port in
  every change; `scripts/python-doc-check.sh` holds `docs/python.md` to the
  module; CI runs the module tests on Python 3.9. `python-check` is part of
  `make check` only where `python3` exists, like `contract-check`, runs
  with `-B`, and `__pycache__` is no longer tracked.

## 0.5.11 - 2026-09-05

- `maelys_cli_open_trusted()` and `maelys_cli_read_trusted_file()` judge
  the descriptor they open (`fstat`), so the file checked is the file read;
  the open never blocks (a FIFO is refused as not regular), `O_NOFOLLOW`
  applies under `MAELYS_CLI_FILE_NO_SYMLINK`, and the read is bounded by
  the bytes actually read, never by the size observed before it.
  `maelys_cli_read_regular_file()` is now that read without requirement.
- Requirements `MAELYS_CLI_FILE_SINGLE_LINK` (`EMLINK`) and
  `MAELYS_CLI_FILE_OWNER_CALLER` (`EPERM`), for secrets.
- `maelys_cli_zero()` (zeroing the compiler cannot elide) and buffers zeroed
  before release on every read failure.
- `maelys_cli_file_error_code()` maps an errno to the stable code and
  `maelys_cli_fail_file()` reports it with the explanation as hint.
- Tests exercise every system-call failure of `files.c` through a fault
  hook compiled only into the test copy of the file.

## 0.5.10 - 2026-09-04

- agent-cli-spec pinned at v2.1.0: `describe --summary --prefix PREFIX`
  returns one command namespace with a `filter` member (`INVALID_COMMAND`
  when empty, `VALIDATION_FAILED` on a malformed prefix or a misuse), and an
  option may now conflict with an operand (`.conflicts_with = "COMMAND_ID"`,
  exposed in `conflictsWith` and `input.constraints`), and a string or path
  option may document its regular expression (`.pattern`, exposed as
  `argument.pattern`). Conformance: maelys-hello passes 110 checks and
  maelys 90 with the v2.1.0 kit.

## 0.5.9 - 2026-09-04

- `docs/command-conventions.md` and `docs/agent-cli.md` are reduced to what
  `libmaelys_cli` adds to `agent-cli/v2` (catalog declarations, causal
  parser order, rendering decisions, completion, proof of implementation);
  the contract itself is read in maelys-dev/agent-cli-spec.
- Release socle upgraded to maelys-release 0.6.1.

- The contract `agent-cli/v2` is now specified once, in
  maelys-dev/agent-cli-spec, pinned in `adapter/AGENT_CLI_SPEC_PIN`; its
  conformance kit runs on `maelys-hello` and the `maelys` dispatcher in
  `make check` (`conformance-check`), so the framework is held to the
  written contract like every other implementation. `AGENTS.md` and the
  `maelys-cli-framework` skill tell an agent that a contract change starts
  in the specification, never here. `docs/command-conventions.md`
  and `docs/agent-cli.md` point at the specification and keep what is
  specific to `libmaelys_cli`.

## 0.5.8 - 2026-09-04

- CI aligned on the socle: `ci.yml` calls maelys-release's reusable
  `check-product.yml` at the version `release.yml` pins, so CI and release
  share the same dependency checkouts, packages and checks; the product
  keeps its packaging and GCC jobs.
- Build: maelys-json is compiled inside this tree per build variant
  (`build/<variant>/maelys-json`) with the same flags, instead of the
  sibling's own build directory that a recursive `make` with `BUILD=`
  could not find.

## 0.5.7 - 2026-09-04

- `maelys-cli-reference --neutral-availability [IDS]` describes every
  command, or the identifiers given, as available whatever the host: a
  command `.unavailable` on some hosts (maelys-oci's Linux-only
  `unpack-rootfs`) made the committed contract host-dependent, and the
  product had to normalize it with a script of its own.
- Release socle upgraded to maelys-release 0.5.0: the managed
  `scripts/checkout-dependency.sh maelys-json` replaces the product's
  `scripts/checkout-json.sh`, and the CI drift step calls
  `maelys-release check`.

## 0.5.6 - 2026-09-03

Feedback from the Maelys OCI open-core split (additive, hence a patch
release: the CMake package is compatible within a minor and consumers
request `0.5`):

- `maelys_cli_catalog_concat()`, `maelys_cli_catalog_part_t` and
  `MAELYS_CLI_CATALOG_PART`: a catalog composed from parts at startup.
  A later part may provide a command that an earlier part declares
  `.unavailable`, replacing it in place so the extended build offers it at
  the same position in help and describe. Any other repeated identifier is
  refused with `EEXIST`: composition never shadows a real command silently.
  The `maelys` dispatcher composes its own catalog with it.
- Regenerate the release workflow with maelys-release 0.2.8 (the tap publish
  job no longer trips on a duplicate formula class).

## 0.5.5 - 2026-09-03

- The `maelys` formula description no longer starts with the formula name
  (`brew style` refused it, so 0.5.4 published no formula) and the release
  workflow is regenerated with maelys-release 0.2.6, which taps
  `maelys-dev/tap` before building bottles so `libmaelys-cli` finds
  `libmaelys-json`.

## 0.5.4 - 2026-09-03

- Regenerate the release workflow with maelys-release 0.2.5. The `v0.5.3`
  tag exists but produced no release: the publish job of the socle expected
  deb and rpm packages that this repository does not ship.

## 0.5.3 - 2026-09-03

- Release through the shared maelys-release workflows and publish two
  Homebrew formulas: `maelys`, the command alone (`make install-dispatcher`),
  and `libmaelys-cli`, the framework to build a product CLI (`make
  install-sdk`); `make install` still installs both. Both formulas build
  against the `libmaelys-json` formula. `scripts/package-release.sh TARGET`
  stages the installed tree; `adapter/MAELYS_JSON_PIN` and
  `scripts/checkout-json.sh` record and fetch the pinned maelys-json.

## 0.5.2 - 2026-09-03

Feedback from the Maelys Git 0.5 integration:

- `maelys-cli-reference` takes `--title`, `--intro`/`--intro-file`,
  `--columns` and `--global-label`, so a product keeps the language and
  header of its generated reference.
- CMake looks for maelys-json only when `MAELYS_CLI_BUILD_EXTENSION` is on;
  a core-only consumer (`-DMAELYS_CLI_BUILD_EXTENSION=OFF`) never configures
  the sibling project.
- `MAELYS_CLI_DEFAULT_OF(constant)` declares `default_text` from a numeric
  constant of the product library, giving a default a single source.
- `docs/topics.tsv` and `scripts/doc-topics-check.sh` (part of
  `make check`): a topic coverage contract listing, per document, the
  keywords it must mention, so documentation cannot lag behind a feature.

## 0.5.1 - 2026-09-02

- Documentation only: the installed agent texts, the product templates,
  `docs/agent-cli.md`, `docs/abi.md` and `SECURITY.md` describe the 0.5.0
  dependency boundary (dependency-free core, `libmaelys_cli_extension.a`
  on maelys-json, one archive copy per executable), the writer's UTF-8
  strictness and the completion changes.

## 0.5.0 - 2026-09-02

Self-review of the framework and dependency boundary:

- Manifest discovery moves to `libmaelys_cli_extension.a`, which reads
  manifests through maelys-json (bounded parsing, duplicate keys and
  invalid UTF-8 refused). The core `libmaelys_cli.a` stays dependency-free
  and no longer exposes a document reader: `maelys_cli_json_object_get`,
  `maelys_cli_json_decode_string` and `maelys_cli_json_decode_unsigned` are
  removed. pkg-config `maelys-cli-extension` and CMake
  `maelys::cli_extension` declare the dependency; archives never embed it.
- The core writer refuses invalid UTF-8 so envelopes are always valid JSON.
- `maelys_cli_process_run` closes inherited descriptors with
  `close_range` on Linux and `closefrom` on the BSDs.
- Completion: `help` and `describe` complete command identifiers,
  unavailable commands are never offered, and the `maelys` dispatcher
  forwards completion of an external command to that command's own
  `__complete`.

## 0.4.2 - 2026-09-02

- The installed agent guide lists every handler accessor;
  `scripts/agent-doc-check.sh` (part of `make check`) keeps the guide in
  step with the macros of `catalog.h` and the accessors of `app.h`.
- Framework change procedure for agents working on this repository:
  `AGENTS.md` and the `maelys-cli-framework` Claude skill.

## 0.4.1 - 2026-09-02

- Documentation only: the installed agent instructions (`AGENTS.md` /
  `CLAUDE.md` block, guide, Claude skill), the product templates and
  `docs/agent-cli.md` now cover every feature added in 0.2 to 0.4 (typed
  kinds and operands, dependency groups, typed defaults, unavailable
  commands, `maelys_cli_replied`, helper resolution, trusted emitters,
  completion, `MAELYS_CLI_FORMAT`, minimal `describe`). Run
  `maelys agents install DIR --apply` again in consumer projects.

## 0.4.0 - 2026-09-02

Feedback from the Maelys Git migration:

- Synopses are derived dynamically (`maelys_cli_command_synopsis_alloc`);
  the catalog validation measures every synopsis against
  `MAELYS_CLI_MAX_SYNOPSIS` (4096) and names the offending command. Required
  options now precede optional ones in the derived synopsis.
- Dependency groups: `.depends_on_all` (NULL-terminated list) and `.group`
  (all-or-none), enforced by the parser and exposed in `describe`
  (`requires` lists, `all-or-none` constraints, per-option `group`).
- Typed defaults: `default_text` is validated against the option's kind at
  startup and returned by `maelys_cli_option_unsigned/integer/choice` and
  `maelys_cli_option_or` when the option is absent; handlers no longer
  repeat defaults.
- Unavailable commands: `.unavailable = "reason"` replaces a failing
  handler; the command stays in `describe` (`available: false`,
  `unavailableReason`) and fails with `UNSUPPORTED`.
- `maelys_cli_succeed_trusted` and `maelys_cli_emit_record_trusted` write
  serializer-guaranteed JSON verbatim in compact and jsonl modes.
- CMake package: `add_subdirectory`, FetchContent or
  `find_package(maelys-cli)` provide `maelys::cli`, `MAELYS_CLI_EMBED` and
  `MAELYS_CLI_REFERENCE`; `make cmake-check` proves it.
- `maelys-cli-reference` (the reference generator) is installed with
  `maelys-cli-embed`.

## 0.3.0 - 2026-09-02

Feedback from the Egress migration:

- Shell completion generated from the catalog: `PROGRAM completion
  bash|zsh|fish` prints a shim that calls the hidden `__complete` command,
  which returns candidates for command words, options, `--option=value`
  choices, digest algorithm prefixes and typed operands.
- Typed operands: `maelys_cli_operand_t` carries a kind, choices and
  limits (`MAELYS_CLI_OPERAND_CHOICE`, `MAELYS_CLI_OPERAND_KIND`), validated
  by the parser, exposed in `describe` and readable through
  `maelys_cli_operand_choice()`, `maelys_cli_operand_unsigned()` and
  `maelys_cli_operand_integer()`.
- `describe COMMAND_ID` is minimal: `globalOptions`, `output` and
  `invariants` are only part of the inventory forms.
- `MAELYS_CLI_FORMAT=json|text` selects the default rendering; for
  protocol-stream commands it only shapes the failure envelope on stderr.
- `maelys_cli_json_string()` refuses `NULL` instead of writing `null`.
- The reference generator omits product and framework versions unless
  `--include-versions`, so `contract-check` is now part of `make check`.
- The public headers state that the `maelys_cli_` / `MAELYS_CLI_` namespace
  is reserved for the framework.

## 0.2.0 - 2026-09-02

Feedback from the first migrations (Maelys Git, Warden, Egress):

- New value kinds `absolute-path` (`MAELYS_CLI_ABSOLUTE_PATH`) and `digest`
  (`MAELYS_CLI_DIGEST`, `ALGORITHM:HEX` with the length implied by the
  algorithm), so handlers no longer re-validate strings.
- `maelys_cli_replied()` exposes the reply state for helpers that may reply;
  the guide documents the pattern.
- `maelys_cli_resolve_helper()` and `context->executable` expose the
  delegate search order and `argv[0]` to handlers.
- Error messages grow to 4096 bytes and hints to 1024
  (`MAELYS_CLI_MAX_ERROR_MESSAGE`, `MAELYS_CLI_MAX_ERROR_HINT`).
- Documented that `--dry-run`/`--plan` are refused only on commands that
  declare `--apply`.

## 0.1.0 - 2026-09-02

- Licensing: framework code under MPL-2.0; agent texts and product
  templates under CC0-1.0 so consumers can copy and edit them freely
  (`LICENSING.md`).
- Initial release of `libmaelys_cli`: product-neutral value parsing,
  environment overlays, bounded file I/O with atomic writes, SHA-256,
  dependency-free JSON writer/validator/formatter, terminal detection and
  safe process invocation extracted from the Warden CLI.
- Declarative command catalog with typed operands and options, causal
  validation, derived synopsis, `help`, `version` and machine-readable
  `describe` following the `agent-cli/v2` envelope of Maelys Git.
- Rendering modes `text`, `json` and `jsonl`, stable error codes and exit
  codes `0`, `1`, `2`, plan/apply transactions with `--apply`.
- External commands: delegate commands resolved beside the executable or in
  declared helper directories, executed with `execve` and no shell.
- `maelys` dispatcher discovering external commands through verified
  `maelys.cli-extension/v1` manifests, and `maelys agents install|status`
  to manage Claude Code and Codex instructions in consumer projects.
- Declaration macros (`MAELYS_CLI_READ`, `MAELYS_CLI_TRANSACTION`,
  `MAELYS_CLI_STRING`, `MAELYS_CLI_SIZE`, ...) over designated initializers,
  and `maelys-cli-embed` to embed JSON Schema files and other texts as C
  symbols, so catalogs never carry hand-escaped JSON.
- `MAELYS_CLI_PROTOCOL_STREAM` names the protocol owning a stream command's
  stdio (`protocol` in `describe`); `MAELYS_CLI_HEX_OR` accepts two
  hexadecimal lengths for object identifiers; the reference generator takes
  the binaries to aggregate as arguments.
- CI workflow for Linux amd64/arm64 (clang and GCC) and macOS; Egress
  migration path and the JSON writer decision documented. Verified with
  GCC 14 on Linux (glibc feature macros, `/proc/self/exe`) and clang on
  macOS; the option field is named `depends_on` because `requires` is a
  C++20 keyword (the `describe` member stays `requires`).
- `make contract-check` rejects a stale generated reference (locally and in
  CI); short product templates for `command-conventions.md` and
  `agent-cli.md` installed under `share/maelys-cli/templates/`.
- Reference product CLI `maelys-hello`, unit tests, end-to-end CLI tests,
  C++ header gate, sanitizer target and reference generator.
