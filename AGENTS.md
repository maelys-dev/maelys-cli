# Working with maelys-cli

This repository is the shared CLI framework of every Maelys tool. Changes
here propagate to Maelys Git, Hermes, Warden and future products, so the
public contract is stricter than in a product repository.

## Constitution

- No product type enters `c/include/` or `c/src/`: no policy, MIR, receipt,
  repository, editorial or OCI concept. Product semantics live in product
  handlers.
- The core (`libmaelys_cli.a`) has no dependency: `c/src/json.c` writes and
  syntax-checks CLI output, nothing more. Reading untrusted JSON is
  maelys-json's job, confined to `libmaelys_cli_extension.a`; do not
  reimplement UTF-8 validation, duplicate-key detection, limits or a
  document model in the core, and do not link maelys-json into it.
- Static archives never embed their dependencies; the build system
  (pkg-config `Requires`, CMake `PUBLIC` links) resolves one copy per
  executable.
- Linux and macOS must expose the same observable behavior.
- Every primitive ships with positive and adversarial tests in `c/tests/`.
  A primitive that reads what another program wrote is also reached by a
  harness of `c/tests/fuzz/`, whose corpus `make check` replays.
- Public headers compile as C11 and C++17 (`c/tests/header_cpp.cpp`).

## Licensing boundary

Code is MPL-2.0; `share/agents/` texts are CC-BY-4.0, attributed to David
Bromberg, and `share/templates/` remains CC0-1.0. Preserve the agent texts'
copyright, source and license notices when installing them; indicate changes
when sharing adaptations. Never move code into `share/` or third-party text
under incompatible terms into the agent texts. See `LICENSING.md`.

## Contracts that must not drift

- `agent-cli/v2` is specified outside this repository, in
  [maelys-dev/agent-cli-spec](https://github.com/maelys-dev/agent-cli-spec)
  (`spec/agent-cli.md`, the schemas, the conformance kit), pinned in
  `dependencies/agent-cli-spec.pin`. This framework is one implementation of it,
  next to Hermes and maelys-release, and is held to it by
  `make conformance-check` (part of `make check`) on `maelys-hello` and the
  `maelys` dispatcher. Never let the kit fail; never change the envelopes,
  the `describe` shape, the error codes or the exit codes here first: a
  contract change is a pull request on agent-cli-spec, a new tag there, then
  a pin bump here, then the code. Where `docs/command-conventions.md` and
  the specification differ, the specification wins and the document is
  corrected.
- The success and failure envelopes, error codes and exit codes are the
  `agent-cli/v2` contract shared with Maelys Git and Hermes. Changing them
  incompatibly requires bumping `MAELYS_CLI_CONTRACT` and
  `MAELYS_CLI_SCHEMA_VERSION` together, after the specification moved to
  `agent-cli/v3`.
- The `describe` shape (`id`, `pattern`, `usage`, `purpose`, `effect`,
  `outputMode`, `input`, `outputSchema`, `exitCodes`, `globalOptions`) feeds
  reference generators and agents. Additive changes only within a contract
  version.
- The extension manifest `maelys.cli-extension/v1` and `MAELYS_CLI_API`
  change together.
- `maelys_cli_command_t` and `maelys_cli_option_t` are declared through
  the `MAELYS_CLI_*` macros and designated initializers. Append new fields at
  the end, keep zero as the neutral value and extend the macros rather than
  their argument lists; see `docs/abi.md`.
- `tools/maelys-cli-embed` is installed for consumers; keep it POSIX `sh`
  with `od` and `awk` only.
- `python/maelys_cli.py` is the Python counterpart of the C library and
  the C library is the reference: same declaration vocabulary, same causal
  order of refusals, same `describe` shape, same errno-to-code table, same
  file primitives with the same requirements and explanations, same
  `MAELYS_CLI_FORMAT` values, `argument.pattern` read by the same reader of
  the common subset of ECMA-262 and ERE and searched by the same Thompson
  simulation of the same program (`c/src/pattern.c` in C, never `re` in
  Python; `c/tests/patterns.tsv` is answered by both), same trunk diagnostics, pager
  and `--field` rendering rules. A
  behavior that exists in one and not the other is a defect. It is held by
  `python/tests/test_maelys_cli.py`, by the conformance kit on
  `python/examples/hello.py` and by `scripts/python-doc-check.sh`
  (`python-doc-check`: every public name documented in `docs/python.md`);
  CI runs its tests on Python 3.9, the oldest interpreter it declares.
  Never track `__pycache__`; every check runs Python with `-B`.
  Its public API (`docs/python.md`, "Stability of the module") is
  vendored by consumers at `dependencies/maelys-cli.pin` and follows the C
  versioning: additive within `0.5`, any other change is a `0.6`, and every
  release that touches the module names the change in `CHANGELOG.md` under
  a line starting with `python/maelys_cli.py`.

## TypeScript / JavaScript implementation

- `typescript/src/` is the native Node runtime; the npm package is
  `@maelys-dev/cli`, ESM with declarations. No C binding or Python subprocess.
- Keep its parsing, errors, built-in catalog and value grammars aligned with
  the C reference and `dependencies/agent-cli-spec.pin`. Never widen a value
  grammar to make an example pass. Big integers must remain exact.
- `scripts/typescript-builtins.py` calculates built-in metadata, shell templates
  and shared fixtures from the C declarations, and translations from `i18n/`.
  Regenerate rather than editing these files. It checks them before tests.
- Every export of `typescript/src/index.ts` is documented in
  `docs/typescript.md`; the Node tests enforce it. Test new behavior positively
  and adversarially, then run `make typescript-check` and the existing native
  gates. `make check-all` aggregates both. Never remove the `typescript` job
  from the required aggregate `ci` context.
- The declared Node minimum is exercised in CI, beside current Node 22 on
  Linux x86_64, Linux arm64 and macOS arm64. The package has no runtime
  dependency; the offline consumer test must pass outside this checkout.
- The initial runtime does not expose all C file-trust/process/dispatcher
  primitives. Do not promise those guarantees in a Node product.
- npm version and lock follow `VERSION` through `tools/sync-version.sh`;
  never publish bytes absent from the signed tag or reuse an old native tag
  for a newly added runtime. Its npm channel is a separate release change.

## Doctrine enforced by the framework

- stdout carries success data only; stderr carries diagnostics and failure
  envelopes; a `protocol-stream` command reserves stdout completely and
  rejects rendering flags;
- unknown, duplicated (unless repeatable) or foreign options are refused;
- validation errors are reported in causal order: command, option spelling
  and duplicates, option values, `--help`, dependencies and conflicts,
  required options, operand arity, availability, rendering constraints;
- transactional commands plan by default and write with `--apply`;
  `--dry-run` and `--plan` are refused with the migration hint;
- `--non-interactive` guarantees that no prompt is ever shown;
- every file write names `MAELYS_CLI_WRITE_REPLACE` or
  `MAELYS_CLI_WRITE_NO_REPLACE`;
- external programs run from absolute, trusted paths through `execve`,
  never a shell or PATH lookup.

## Adding or changing a framework feature

The procedure below is what every release since 0.2 followed. The Claude
skill `.claude/skills/maelys-cli-framework/SKILL.md` is its checklist form.

1. Classify the change: **mechanic** (`values`, `files`, `process`, ...),
   **catalog** (a descriptor field, kind or macro), **runtime** (parser,
   rendering, built-in command) or **contract** (envelope, `describe`
   shape, exit codes, manifest). A contract change is additive or it bumps
   `MAELYS_CLI_CONTRACT`/`MAELYS_CLI_SCHEMA_VERSION` (or `MAELYS_CLI_API`).
2. Public surface: declare it in the matching `c/include/maelys/cli/*.h`
   with a contract comment. New descriptor fields go at the end of the
   struct with zero as the neutral value; add or extend a `MAELYS_CLI_*`
   macro, never a macro argument. Anything a product could need in a
   handler is an accessor on `maelys_cli_context_t`, never a private global.
   Then port the same surface to `python/maelys_cli.py` in the same change
   (a declaration keyword, a value kind, a file primitive, an error
   mapping), with the C behavior as the reference; a change that has no
   Python counterpart says so in the changelog.
3. Catalog validation: `maelys_cli_catalog_validate()` refuses every
   inconsistent declaration of the new field at startup, naming the
   command and option. A default, a reference to another option, a limit
   or a length that the framework can check must be checked there.
4. Parser: enforce the new rule in `maelys_cli_parse()` at its causal
   position and with a message that names the option or operand and the
   expected shape; validate operands and options through the same
   value validator.
5. `describe`: expose the new information additively (per option, per
   operand or in `input.constraints`); keep single-command `describe`
   minimal. Update `__complete` when the feature changes what a shell can
   offer.
6. Tests, in the same change: unit test in `c/tests/test_*.c` (accepted and
   refused cases, `describe` output, catalog validation refusals), and
   `c/tests/test_cli.sh` when the behavior is visible from a binary; the
   same cases in `python/tests/test_maelys_cli.py` for the Python port.
7. Documentation, in the same change: `docs/api-reference.md` (enforced
   by `scripts/api-doc-check.sh`), the installed agent texts in
   `share/agents/` (enforced by `scripts/agent-doc-check.sh` for macros
   and accessors), `docs/command-conventions.md`, `docs/agent-cli.md`,
   `share/templates/` and `README.md` where the
   feature is user-visible; `docs/python.md` for the Python port (enforced
   by `scripts/python-doc-check.sh`). Then add the feature's keyword to every
   document that must explain it in `docs/topics.tsv`: `make check` runs
   `scripts/doc-topics-check.sh` (`doc-topics-check`) and fails while a
   listed document does not mention a listed keyword. A programmatic doc
   patch whose anchor no longer exists fails silently; the topic check is
   what catches it.
8. Release bookkeeping: `CHANGELOG.md` entry under a new version, `VERSION`
   and `c/include/maelys/cli/version.h` bumped together (minor for an
   additive API, patch for documentation or fixes). `docs/cli.md` and
   `docs/cli-contract.json` are regenerated by the release socle
   (`maelys-release check .`), not by a target of this repository.
9. Verification before pushing: `make check` (unit, end-to-end, header
   gate, version, API docs, agent docs), `maelys-release check .` (socle
   conventions, generated reference), `make asan-ubsan`,
   `make analyze`, `make install-check`, `make cmake-check`. Linux and GCC
   are verified by CI; Docker `gcc:14` reproduces most of it locally but
   not Ubuntu's fortified `warn_unused_result`.
10. Tag only a commit whose CI is green (`git tag -a vX.Y.Z`, push the
    tag); never move a pushed tag. Consumers pin tags.

## What the conformance kit cannot see

The kit judges `maelys-hello`, the dispatcher and `hello.py`: products, which
declare what a product plausibly needs. A macro no product uses is a macro
whose `describe` output no schema has ever judged, and `MAELYS_CLI_HEX_OR`
went that way — it serializes an `alternativeDigits` member that the 2.4
`argument` definition, closed with `additionalProperties: false`, does not
allow. A consumer found it, not the kit.

`make describe-schema-check` closes that gap. `c/tests/catalog_surface.c`
declares every macro of `catalog.h` and every descriptor field the framework
serializes, and `scripts/describe-schema-check.py` validates each of its
`describe` forms — catalog-wide, `--summary`, and every command on its own —
against `schemas/describe.json` of the pinned specification, using that
specification's own validator rather than a second implementation. It also
refuses while a declaration macro of `catalog.h` is absent from the fixture,
comments excluded, so a macro added later cannot escape by never being
exercised.

It found two members, and both are closed. One was ours:
`MAELYS_CLI_HEX_OR` emitted a second length as `alternativeDigits` when the
contract's `digits` already accepts an array — fixed, and the unit test
that used to pin the wrong shape now pins `digits: [4, 8]`. The other was
the contract's to decide, and 2.5.0 decided it: an all-or-none entry
carries no name, its options being the whole rule, and the kit checks that
a command's entries and its `group`s agree. The target is in `make check`
and must stay green; a red run means the framework emits a member the
pinned contract refuses, and the repair is never a change of the `describe`
shape here first — it is a pull request on agent-cli-spec, a tag there and
a pin bump here.

Since 2.5.0 a command also states the rules its option fields cannot say
(`MAELYS_CLI_CONSTRAINTS`, `exactly-one` above all); the fixture declares
them, so their shape is judged with the rest. Since 2.5.1 the contract's
section 10 asks this of a framework in so many words, and asks one thing
more: the kit itself, run against that same fixture, because a schema sees
a document's shape and the kit sees behaviour — `describe COMMAND_ID`
equality with the catalog, reference resolution, hidden-option refusal,
completion. `make conformance-check` runs it on the fixture beside the
three products.

The two reference implementations describe the same declaration in the
same shape, and `make hello-parity-check` holds them to it on the one
member that once differed: a hex width is `digits` in both, an integer or
a pair, never a length `minimum`/`maximum` — a shape the contract allows
too, which is why the divergence lived unnoticed until it was written
down here. When the two hellos disagree on a value member, the C one is
the reference and the Python one is the defect.

## The branch rule, and the one door through it

`main` is held by a ruleset: no deletion, no force-push, changes arrive
through a pull request, and one status must be green — the `ci` job of
`.github/workflows/ci.yml`, which succeeds only when `check`, `packaging`,
`python` and `gcc` all did. That job exists to be the required context:
every other job is named after a runner or the socle's matrix, so a socle
bump or a runner rename would leave the rule waiting on a status that no
longer reports, and nothing downstream lifts that.

The repository-admin role may merge a pull request the rule would refuse.
That door is for an infrastructure failure — runners that will not start,
a required status that can no longer report — and it is a human act,
visible on the pull request and in the audit log. **An agent session never
walks through it: never `gh pr merge --admin`, never a bypass, whatever the
urgency.** An agent that believes a merge is warranted says so and leaves
the decision; a red pull request that must land is a decision about risk,
not a step in a procedure.

## Behaviors that look like bugs but are decisions

- `--dry-run`/`--plan` are refused only on commands declaring `--apply`.
- `maelys_cli_json_string(NULL)` fails the writer; `null` is explicit.
  Invalid UTF-8 fails it too: products transcode or escape raw names.
- The JSON validator rejects duplicate keys; a manifest with two
  `executable` members is invalid, not "last wins".
- Stream commands refuse rendering options; `MAELYS_CLI_FORMAT` in the
  environment is the way to shape their failure envelope.
- `describe COMMAND_ID` omits `globalOptions`, `output` and `invariants`.
- A single invalid extension manifest stops the `maelys` dispatcher.
- The reference generator omits versions unless `--include-versions`.
- `--field`'s absent-member refusal (`VALIDATION_FAILED`) is checked at
  reply time, not parse time like every other rendering refusal: whether
  `data` carries the named member can only be known once the handler has
  run. Its conflict with an explicit `--format json`/`--json` is checked
  both at parse time (the common case) and again at reply time, because
  `MAELYS_CLI_FORMAT=json` in the environment only resolves the format
  after parsing completes.
- The four texts `maelys agents install` writes stamp the commit next to
  the version (`maelys-cli 0.5.20 (bd7f689)`), never a date: the pin a
  consumer keeps beside these files is already two lines, tag and commit,
  because a tag alone does not identify content; a date would move on
  every regeneration and prove nothing. `tools/maelys-cli-commit` reads
  `git rev-parse` in a checkout, or the `COMMIT` file's `export-subst`
  expansion (`.gitattributes`) in a source archive that has none, such as
  a GitHub tag tarball; `unknown` when neither is available, never a
  failed build.
- A word that starts with one dash is refused before `--`, `-h` included:
  there is no short option, and read as an operand `note write -f` wrote a
  file named `-f`. A command that wraps another program's line takes it
  after `--`.
- A size suffix is in capitals; `512m` is refused, as `5S` is for a
  duration. The four small letters were read until the contract gave a unit
  one spelling.
- `--json --format text` renders text: of two options that set the same
  thing, the last one written wins. The same option twice is a duplication.

## When adding a command to `maelys` or `maelys-hello`

Follow the checklist installed in consumer projects:
`share/agents/instructions-block.md` and `share/agents/maelys-cli-guide.md`.
They are the same rules this repository applies to itself: one catalog
entry, one handler replying exactly once, one output schema, focused tests,
and no hand-written usage text.

<!-- maelys-release:begin -->
<!-- SPDX-License-Identifier: CC-BY-4.0
Copyright 2026 David Bromberg.
Source: https://github.com/maelys-dev/maelys-release/blob/main/share/agents/instructions-block.md
License: https://creativecommons.org/licenses/by/4.0/
When sharing adaptations, retain attribution and indicate your changes.
-->

# Maelys release socle (maelys-release)

This repository publishes through the shared maelys-release workflows. The
rules below hold for every release-related change; the complete conventions
are in `docs/conventions.md` of maelys-release. The first rules hold for
every repository on the socle; those after "If this repository" apply only
when it has what they name.

- `.github/workflows/release.yml` and the two `scripts/checkout-dependenc*.sh` are
  generated by `bin/maelys-release adopt` of maelys-release from
  `dependencies/*.pin`, `dependencies/packages` and `packaging/homebrew/*.rb.in`.
  Never edit them by hand; change the declarations, then run
  `maelys-release adopt DIR --apply` from a maelys-release checkout at the
  wanted tag. `maelys-release check DIR` (exit 2 on any violation) verifies;
  `maelys-release preflight DIR` checks the tag preconditions before a
  release. `check`, `preflight` and `rehearse` run as the socle this
  repository pins; `cut`, `adopt`, `protect` and `dependencies` run as the
  checkout at hand, and `cut` says which. The command follows agent-cli/v2:
  `--format json` everywhere, `describe` for the catalog, and `--field NAME`
  to read one member of the result without a `jq` expression. On a terminal
  its text is paged, the account of an `--apply` included, once the write
  is done. An account that fits the screen returns by itself; a longer
  one, or a host that presets `PAGER` or `LESS`, can stop on `:` with the
  command finished and looking hung: through `ssh -t`, pass `--pager
  never`.
- A release is a signed, annotated tag `vX.Y.Z` on `main` whose commit
  carries `VERSION` = `X.Y.Z` and a dated `CHANGELOG.md` entry. Never push a
  tag before `make check` passes on that exact commit, never move or force a
  tag, never publish from a branch. `maelys-release cut DIR X.Y.Z --apply`
  does exactly that in two stops: it writes `VERSION`, commits it signed on
  `release/vX.Y.Z`, opens the pull request and waits for its checks; after
  the merge, `cut DIR X.Y.Z --tag --apply` signs the tag on the merge commit
  those checks ran on. It never merges its own pull request. When `cut`
  says to start a workflow by hand, that is for whoever cuts the release:
  hand them the command it printed, and start it only if they ask. `[cut]
  by-hand` of `maelys-release.conf` declares that workflow, and `[cut]
  require` the checks `cut` waits for, on the release commit and on the
  merge commit. A run started by hand that failed for a reason outside the
  commit is run again, `gh run rerun RUN --failed`, never started a second
  time: the refused check would stay on the commit. **An
  adoption does not have to be published**: it travels in the next release.
- `VERSION` says what was published last — `0.0.0` before a first release
  — until `cut` writes it: moved by hand ahead of a `cut`, it is refused as
  not coming after itself. A release is handed over with its entry titled
  `## X.Y.Z — YYYY-MM-DD` and dated that day, never a later one, which
  `cut` refuses too; until then its changes sit under `## Unreleased`.
  `check` notes an entry `cut` will not read and, on a checkout that is
  not a job's, a `VERSION` no tag has published. `maelys-release cut DIR
  X.Y.Z` without `--apply` reads the release as `cut` will, and changes
  no file of the product and nothing on GitHub; it needs `gh`, the
  network and a `main` level with `origin`. What it says of the version,
  the entry, the worktree and the files the last bump moved the version
  in is about what was prepared: fix that, or name with `--left PATH` a
  file that keeps the old version as history rather than the version it
  announces. Its lines on `tag.gpgsign`, `user.signingkey` and the
  signing key are the signer's own, and exit 2 on those alone is
  expected of anyone else: leave them, and never configure a key to turn
  them green. It does not run what only `--apply` runs: the verify
  command, `[cut] after-version`, GitHub's verdict on the commit, the
  checks.
- The checks `main` requires are derived, never typed: `maelys-release
  protect DIR` computes them and `--apply` writes them, as a ruleset when a
  ruleset protects the branch. When this repository still requires the
  legs under their names before 0.54.0 (`check (ubuntu-26.04)`,
  `check (ubuntu-26.04-arm)`, `check (macos-15)`): **adopt, merge, then
  `protect DIR --apply`**. The socle keeps reporting those names as aliases,
  so the adoption loses nothing, and `protect --apply` replaces each alias by
  its leg in one write: the branch never requires less. It refuses before
  the adoption is merged. Never narrow a protection to get an adoption
  through; `--without-legs` exists for a rename that comes without aliases.
- `adopt DIR` without `--apply` prints the plan and, for every socle version
  between this repository's pin and the checkout, the line that says what
  that version asks of a product. Read those lines, not the changelog.
- A branch is named after the change it carries, with the prefix that
  change would take in a commit message (`fix/`, `docs/`, `release/`…),
  never after the tool that created it: a name says what changes, not who
  typed. No list is closed; the commit prefixes this repository already
  uses are its vocabulary.
- A tag whose release or formula failed for a reason outside the code — a
  cancelled job, an expired approval, a tap push lost to a race — is replayed
  with `gh workflow run release.yml --ref vX.Y.Z -f tag=vX.Y.Z`. **`--ref`
  names the tag**: the `release` environment only accepts tags `v*`, so a run
  started from the default branch is refused at `publish`. A replay runs the
  socle that tag pinned; when the socle is at fault, the remedy is a new patch
  release carrying the corrected pin. A tag is never moved or recreated.
- Never commit a secret or a key.
- `docs/` carries what a machine writes and what this repository engages
  publicly, and no other prose. Where the prose lives is not named from this
  repository's files, which a public reader may see: do not name a
  documentation repository here. A private repository that wants the name
  declares `[docs] named` in `maelys-release.conf`.
- The workflow verifies the tag through the GitHub API, builds on Linux
  x86_64, Linux arm64 and macOS arm64 with `scripts/package-release.sh
  TARGET` — or on the targets `[targets]` names, packaging only on those
  `[package]` names when it names any — attests provenance, publishes the
  GitHub release, renders packaging/homebrew/libmaelys-cli.rb.in, packaging/homebrew/maelys.rb.in from the tag's own copy, builds bottles
  when configured and pushes the formula to `maelys-dev/homebrew-tap`.
- If this repository pins other Maelys repositories: a dependency is
  `dependencies/<name>.pin` (tag on line 1, the commit that tag names on
  line 2). A repository that declares `[dependencies] apart` reads
  `$MAELYS_DEPENDENCIES_DIR` instead of a sibling, and the socle it pins from
  `$MAELYS_RELEASE_DIR`; every job that builds runs `sh
  scripts/checkout-dependencies.sh "$RUNNER_TEMP/dependencies" >>"$GITHUB_ENV"`
  to get both — a variable reaches no other job, each running on another
  machine. The packages the build needs on the runners are listed in
  `dependencies/packages` under `[linux]` and `[macos]`; no script installs
  them. `.github/workflows/ci.yml` calls the socle's `check-product.yml`,
  which reads these declarations itself. `maelys-release rehearse DIR
  TARGET` replays the Linux build job in Docker before a first tag.
- If this repository publishes Homebrew formulas: a command is named after
  its binary (`maelys-egress`), a library after its archive with a `lib`
  prefix (`libmaelys-sys`). Dependency pins in a formula are copied from the
  tag's `dependencies/` files, never typed. Tap credentials are the
  repository secrets `HOMEBREW_TAP_TOKEN` and `HOMEBREW_TAP_SIGNING_KEY`;
  without them the tap job renders, lints and reports instead of failing.
- If this repository declares runners: `[runners]` names `macos`,
  `linux-x86_64` and `linux-arm64`. A declared runner is honoured wherever
  only a writer can start the workflow — the release, its channels, the tap
  — and on the pull-request checks of a private repository only, since on a
  public one anyone can open a pull request. `linux-x86_64` is also where the
  release's write token runs.
<!-- maelys-release:end -->
