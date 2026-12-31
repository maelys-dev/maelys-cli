# Maelys CLI

`maelys-cli` is the shared command-line framework of the Maelys tools. It
turns what was built by hand in Maelys Git, Hermes and Warden into one
reusable, dependency-free C11 library plus one dispatcher:

```text
maelys-cli/
├── libmaelys_cli.a             the framework: catalog, parser, renderer, mechanics (no dependency)
├── libmaelys_cli_extension.a   manifest discovery for dispatchers (requires maelys-json)
└── maelys                      the dispatcher: `maelys oci ...`, `maelys agents ...`
```

Every Maelys CLI built on it has the same shape for humans and agents:

```sh
PROGRAM describe --summary --format json --compact --non-interactive
PROGRAM COMMAND ... --format json            # plan, or read
PROGRAM COMMAND ... --apply --format json    # reviewed transaction
```

with one `agent-cli/v2` envelope on stdout for success, one on stderr for
failure, stable error codes and exit codes `0`, `1` and `2`.

## Constitution

A mechanism enters `libmaelys_cli` only when:

1. at least two Maelys CLIs need it (Warden, Git, Hermes, OCI, ...);
2. it knows no product type: no policy, MIR, receipt, repository or
   editorial concept;
3. the core adds no dependency: JSON output is written and syntax-checked
   by the library itself, Jansson stays optional in products. Reading
   untrusted JSON (extension manifests) is done by maelys-json in the
   separate `libmaelys_cli_extension.a`, so only dispatchers pay for it;
4. Linux and macOS expose the same observable behavior;
5. it ships with focused positive and negative tests.

## Implementations

The C implementation lives under `c/`, Python under `python/`, and the native
Node implementation is developed under `typescript/`. C sources, public
headers, tests and examples are all under `c/`; there are no compatibility
links at the repository root. `Makefile` and `CMakeLists.txt` remain root
entry points. Installed paths and archive names are unchanged.

A consumer building from a source checkout uses `c/include/`. See
[the source-layout migration](docs/migration.md#source-layout-by-language)
before updating a dependency pin; installed SDK consumers do not change.

## Architecture

```text
product catalog (maelys_cli_command_t[])
        │  operands + typed options + constraints + effect + output mode
        ▼
shared parser ────────────► validated invocation
        │                      (typed values, causal error order)
        ▼
product handler ──────────► maelys_cli_succeed / emit_record / fail
        │
        ▼
shared renderer ──────────► human text | json envelope | jsonl records
```

| Layer | Header | Content |
| --- | --- | --- |
| mechanics | `values.h`, `environment.h`, `files.h`, `digest.h` | `u32`/`u64`/`i64`, sizes `K/M/G/T`, durations, booleans, choices, hex; `NAME=VALUE` overlays; bounded reads, trusted reads judged on the descriptor (`maelys_cli_read_trusted_file`), atomic writes with explicit `REPLACE`/`NO_REPLACE`; trust checks; SHA-256 |
| output | `json.h`, `terminal.h` | incremental JSON writer, strict validator, formatter, member lookup; tty and color detection (`--color`, `NO_COLOR`, `CLICOLOR_FORCE`) |
| processes | `process.h` | absolute-path trusted executables held open through `exec`, trusted parent, absolute non-`env` shebang requirement, `run` and `replace` without shell or PATH, helper resolution |
| contract | `catalog.h`, `invocation.h` | command, operand and option descriptors; parser; error codes; exit codes |
| runtime | `app.h` | `maelys_cli_main()`, built-in `help`, `version`, `describe`; rendering; delegation; handler accessors |
| dispatcher | `extension.h` (`libmaelys_cli_extension.a`, links maelys-json) | discovery of external commands through verified manifests |

Every public function is documented in [docs/api-reference.md](docs/api-reference.md).
The contract itself is `agent-cli/v2`, specified in
[maelys-dev/agent-cli-spec](https://github.com/maelys-dev/agent-cli-spec) and
enforced by its conformance kit in `make check`; how this framework
implements it is in [docs/command-conventions.md](docs/command-conventions.md),
what it adds for agents in [docs/agent-cli.md](docs/agent-cli.md), the
external command model in [docs/extensions.md](docs/extensions.md) and the
ABI policy in [docs/abi.md](docs/abi.md). How a product says once how it is
used, for its help, its manual page and its MDX page to render, is in
[docs/user-guide.md](docs/user-guide.md). The generated reference of the
bundled programs is [docs/cli.md](docs/cli.md).

## Writing a product CLI

Output schemas are ordinary JSON Schema files kept next to the sources and
embedded at build time by `maelys-cli-embed` (installed with the framework,
path exported as the `embed` pkg-config variable). The catalog uses
designated initializers behind small macros, so every declaration reads as
prose and unspecified fields stay zero:

```text
schemas/note-write.json  ──maelys-cli-embed──►  generated/schemas.c + .h
                                                  extern const char note_write_schema[];
```

```c
#include <maelys/cli.h>
#include "schemas.h" /* generated */

static const maelys_cli_operand_t note_operands[] = {
    {MAELYS_CLI_OPERAND("FILE", "Destination file.")},
};
static const maelys_cli_option_t note_options[] = {
    {MAELYS_CLI_STRING("content", "TEXT", "Text to store."), .required = 1},
    {MAELYS_CLI_SIZE("memory", "BYTES", "Ceiling; K/M/G accepted.", 1u, 0u),
     .default_text = "1G"},
    MAELYS_CLI_APPLY_OPTION,
};

static int note_write(maelys_cli_context_t *context) {
    const char *path = maelys_cli_operand(context, 0u);
    const char *content = maelys_cli_option(context, "content");
    int apply = maelys_cli_flag(context, "apply");
    if (apply && maelys_cli_write_file_atomic(path, content, strlen(content),
            0644, MAELYS_CLI_WRITE_NO_REPLACE) != 0)
        return maelys_cli_fail_errno(context, MAELYS_CLI_CODE_IO_FAILED, errno, path);
    maelys_cli_json_writer_t data;
    maelys_cli_json_writer_init(&data);
    (void)maelys_cli_json_begin_object(&data);
    (void)maelys_cli_json_key_string(&data, "mode", apply ? "apply" : "plan");
    (void)maelys_cli_json_key_boolean(&data, "changed", apply);
    (void)maelys_cli_json_end_object(&data);
    return maelys_cli_succeed_writer(context, &data,
        apply ? "Note written." : "Plan only; add --apply.", MAELYS_CLI_EXIT_OK);
}

static const maelys_cli_command_t commands[] = {
    {MAELYS_CLI_TRANSACTION("note.write", "note write", "Store a note in a file.",
     note_write),
     MAELYS_CLI_OPERANDS(note_operands), MAELYS_CLI_OPTIONS(note_options),
     MAELYS_CLI_SCHEMA(note_write_schema)},
    /* An external helper: everything after `image` is passed verbatim. */
    {MAELYS_CLI_EXTERNAL("image", "image", "Manage images through maelys-oci.",
     "maelys-oci")},
};

int main(int argc, char **argv) {
    static const maelys_cli_app_t app = {
        .program = "maelys-notes", .product = "Maelys Notes", .version = "0.1.0",
        .commands = commands, .command_count = MAELYS_CLI_COUNT(commands),
    };
    return maelys_cli_main(&app, argc, argv);
}
```

Makefile fragment for the schemas:

```make
SCHEMAS := $(wildcard schemas/*.json)
SYMBOLS := $(foreach s,$(SCHEMAS),$(subst -,_,$(basename $(notdir $(s))))_schema=$(s))
generated/schemas.c: $(SCHEMAS); maelys-cli-embed $(SYMBOLS) > $@
generated/schemas.h: $(SCHEMAS); maelys-cli-embed --header $(SYMBOLS) > $@
```

With a C23 compiler (`-std=c23`, clang 19+, gcc 15+) the generator is
optional: `static const char note_write_schema[] = {` `#embed "schemas/note-write.json"` `, 0};`
does the same thing in the source itself. The framework stays C11 so both
paths work.

Command macros: `MAELYS_CLI_READ`, `MAELYS_CLI_RECORDS`,
`MAELYS_CLI_TRANSACTION` (preview, then apply with `--apply`),
`MAELYS_CLI_COMMIT_TRANSACTION`, `MAELYS_CLI_EXECUTE`, `MAELYS_CLI_STREAM`,
`MAELYS_CLI_EXTERNAL`. Option macros: `MAELYS_CLI_FLAG`, `_STRING`, `_PATH`,
`_ABSOLUTE_PATH`, `_UNSIGNED`, `_INTEGER`, `_SIZE`, `_DURATION`, `_CHOICE`,
`_HEX`, `_HEX_OR`, `_DIGEST` (`sha256:HEX`); attributes
`.required`, `.repeatable`, `.depends_on`, `.conflicts_with`, `.default_text`
follow the macro. Operands: `MAELYS_CLI_OPERAND`, `_OPERAND_OPTIONAL`,
`_OPERAND_REST`.

A product with several build variants composes its catalog at startup with
`maelys_cli_catalog_concat()`: the base part declares a command
`.unavailable`, the variant's part provides it at the same position.

`maelys_cli_main()` validates the catalog, parses `argv`, provides `help`,
`--help`, `version`, `--version`, `describe`, `completion bash|zsh|fish`
(generated from the catalog), the global options `--format`, `--json`,
`--compact`, `--pretty=false`, `--non-interactive` and `--color`, the
`MAELYS_CLI_FORMAT` environment default, renders the envelope and runs or
delegates the command. The complete example
is [c/examples/hello/main.c](c/examples/hello/main.c) (`maelys-hello`) with its
schemas in [c/examples/hello/schemas/](c/examples/hello/schemas/); it also drives
the end-to-end tests.

## Writing a product CLI in Python

`python/maelys_cli.py` is the same framework for a product written in
Python: one file, standard library only, Python 3.9 or later, the same
declaration vocabulary (`read`, `records`, `transaction`, `execute`,
`stream`, `external`; `operand`, `option`, `flag`, `argument` with the
contract's value kinds), the same built-ins, envelopes, exit codes and
causal order of refusals. A product pins maelys-cli as a C product does and
copies the file next to its program or adds `python/` to its path. The
reference product is `python/examples/hello.py`; `make check` runs the
module's tests and the conformance kit against it. See
[docs/python.md](docs/python.md).

## Writing a product CLI in TypeScript or JavaScript

The native Node runtime is in `typescript/`, packaged as `@maelys-dev/cli`
with compiled ESM and TypeScript declarations. It shares agent-cli/v2 and
its pinned conformance kit with the C and Python implementations; it starts
neither implementation. See [docs/typescript.md](docs/typescript.md) for
its public vocabulary, supported surface and candidate status.

`npm ci --prefix typescript && make typescript-check` checks this runtime;
`make check-all` checks all three. Native consumers still build and test
without Node/npm. CI requires the Node checks on all three native targets.

## The `maelys` dispatcher

`maelys` runs external commands declared by installed manifests. There is no
`dlopen`, no PATH search and no shell: a crash in an extension cannot corrupt
the dispatcher, extensions keep independent dependencies and licenses, and
they can be written in any language.

```text
maelys
  │ execve, never a shell
  ▼
maelys-oci
```

```json
{
  "schema": "maelys.cli-extension/v1",
  "command": "oci",
  "executable": "/opt/homebrew/libexec/maelys/commands/maelys-oci",
  "cliApi": 1,
  "version": "0.1.0",
  "summary": "Manage verified OCI images and artifacts",
  "sha256": "optional digest of the executable"
}
```

Manifests are read from `PREFIX/share/maelys/commands/`,
`/opt/homebrew/share/maelys/commands/`, `/usr/local/share/maelys/commands/`
and `/usr/share/maelys/commands/`. The dispatcher verifies that the manifest
is a regular file with a trusted owner and safe modes, in a directory only
root or the caller may write; a symbolic link is followed and the file it
resolves to is what is judged, so a manifest linked into a prefix from a
package manager's store is discovered. It verifies that the executable is
absolute, regular, trusted and executable, that `cliApi` matches, that the
optional digest matches and that no command is declared twice. `maelys commands list` shows what was accepted.

## Agent instructions for consumer projects

Installing the framework also installs the instructions that Claude Code and
Codex need to use and extend a Maelys CLI correctly. Apply them to a project
with:

```sh
maelys agents install /path/to/project           # plan
maelys agents install /path/to/project --apply   # write
maelys agents status /path/to/project            # exit 2 when outdated
```

The plan ends with the `--expect sha256:...` that binds it: added to
`--apply`, it writes that plan and refuses any other, so a file edited
between the review and the write stops the installation before it touches
anything.

This manages a marked block in `AGENTS.md` (Codex) and `CLAUDE.md` (Claude
Code), the complete guide `docs/maelys-cli-guide.md` and the Claude skill
`.claude/skills/maelys-cli-command/SKILL.md`. Short product templates for
`docs/command-conventions.md` and `docs/agent-cli.md` are installed under
`PREFIX/share/maelys-cli/templates/`: a product documents only its
specifics and links the framework documents instead of copying them. Text outside the markers is
preserved; generated files are replaced. `--client claude|codex` restricts the
set. The same texts are installed under `PREFIX/share/maelys-cli/agents/`
and `make agents-install PROJECT=DIR` runs the command from a source tree.

## Consuming from CMake

```cmake
find_package(maelys-cli 0.4 REQUIRED)        # installed package
target_link_libraries(my-cli PRIVATE maelys::cli)
# ${MAELYS_CLI_EMBED} and ${MAELYS_CLI_REFERENCE} point at the installed tools.
```

or, pinned from source:

```cmake
include(FetchContent)
FetchContent_Declare(maelys-cli
    GIT_REPOSITORY https://github.com/maelys-dev/maelys-cli.git GIT_TAG v0.4.0)
set(MAELYS_CLI_BUILD_DISPATCHER OFF)
FetchContent_MakeAvailable(maelys-cli)
target_link_libraries(my-cli PRIVATE maelys::cli)
```

`make cmake-check` builds, installs into a scratch prefix and configures a
consumer through `find_package`. A consumer that only needs the core sets
`-DMAELYS_CLI_BUILD_EXTENSION=OFF -DMAELYS_CLI_BUILD_DISPATCHER=OFF` and
maelys-json is never looked for.

The installed reference generator keeps the product's wording:

```sh
maelys-cli-reference --build build/bin --markdown docs/cli.md \
    --json docs/cli-contract.json --title "Référence CLI" \
    --intro-file docs/cli-intro.md --columns "Identifiant|Usage|Effet|Sortie|But" \
    --global-label "Options globales :" my-program
```

A command declared `.unavailable` on some hosts (a Linux-only command
built on macOS) would make the described contract host-dependent;
`--neutral-availability` describes every command as available, or only the
comma-separated identifiers given (`--neutral-availability unpack-rootfs`),
so one committed contract is host-independent.

The installed manual generator renders a program's page, in roff, from its
own catalog; the product installs it under `share/man/man1`:

```sh
maelys-cli-man --date 2026-10-22 build/bin/my-program > share/man/man1/my-program.1
```

It runs the program once (`describe --format json`), so it runs where the
program runs. The page follows the rules of the help: no hidden command or
option, an unavailable command marked. `mandoc -T lint` validates it.

For a documentation site, `--format mdx` writes the same page in MDX, and
`--catalog` reads the contract a product commits at its tag rather than
running the program; `--body-only` leaves the title to the site:

```sh
maelys-cli-man --format mdx --body-only --catalog docs/cli-contract.json \
  --version 1.2.3 my-program > my-program.mdx
```

## Building and testing

```sh
make                 # libmaelys_cli.a, maelys, maelys-hello, pkg-config file
make check           # unit tests, end-to-end CLI tests, C++ header gate
make asan-ubsan      # the same under AddressSanitizer and UBSan
make install-check   # install into a scratch prefix and build a consumer
make cmake-check     # CMake package: build, install, find_package consumer
make install PREFIX=/opt/homebrew   # lib, headers, maelys, maelys-cli-embed, maelys-cli-reference, maelys-cli-man, agent texts
```

`docs/cli.md` and `docs/cli-contract.json`, the generated reference and its
machine-readable contract, are regenerated and compared by the shared
release socle (`maelys-release check .`, and `check-product.yml` in CI),
declared in `docs/cli.reference`; maelys-cli carries no rule, path or
freshness check of its own for them.

Requirements: a C11 compiler, POSIX `make`, `sh`, `od` and `awk`; a
`maelys-json` checkout under `MAELYS_DEPENDENCIES_DIR`, the root
`maelys-release dependencies . --apply` materialises at the tag
`dependencies/maelys-json.pin` names (never beside this repository), or an
installed copy (`MAELYS_JSON_CFLAGS`/`MAELYS_JSON_LIBS`) for the extension
archive, the dispatcher and their tests; `python3` only for the reference
generator; a C++17 compiler only for the header gate.

Static archives never embed their dependencies: a product links
`libmaelys_cli.a`, and a dispatcher adds `libmaelys_cli_extension.a` plus one
`libmaelys-json.a`, resolved through pkg-config `Requires` or CMake targets.
A library built on the framework (Egress, for example) must follow the same
rule so that a consumer never links two copies of maelys-json.

## Roadmap

1. Extract `maelys-warden-guest`.
2. Ship `maelys-cli` (this repository) with the dispatcher and the shared
   mechanics, tagged and verified by CI so consumers can pin it.
3. Migrate Egress, the simplest consumer, aligning its CLI contract on the
   Maelys Git vocabulary.
4. Extract `maelys-oci` as an external command of `maelys`.
5. Migrate Warden's `cli/common` to `libmaelys_cli` and its `run` command to
   the catalog; replace `maelys-warden image` by `maelys oci`.
6. Migrate Maelys Git to the shared catalog, parser and renderer, keeping the
   `agent-cli/v2` envelope unchanged.
7. Migrate the other Maelys products. See [docs/migration.md](docs/migration.md).

## License

MPL-2.0 for the framework code (see [LICENSE](LICENSE)); CC-BY-4.0 for
installed agent texts, attributed to David Bromberg (see
[share/agents/LICENSE](share/agents/LICENSE)); CC0-1.0 for the other
copyable templates (see [share/LICENSE](share/LICENSE)).
Details in [LICENSING.md](LICENSING.md).
