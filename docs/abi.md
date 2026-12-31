# ABI and compatibility policy

`libmaelys_cli` is distributed as a static library with ABI generation 1
(`MAELYS_CLI_ABI`). During the 0.x series:

- source compatibility is preserved within a minor series; a patch release
  never changes a public signature or the meaning of a field;
- `maelys_cli_command_t`, `maelys_cli_option_t`, `maelys_cli_operand_t`,
  `maelys_cli_example_t`, the `maelys_cli_guide_*_t` structures and
  `maelys_cli_app_t` are initialized by product catalogs through
  designated initializers and the `MAELYS_CLI_*` macros. New members are
  appended at the end and zero is always the neutral value, so existing
  initializers keep their meaning; macro argument lists never change, new
  attributes are designated fields. An initializer that lists the members
  by position instead, `{"words", "summary"}` for an example, keeps its
  meaning too, but a compiler asked to warn about missing initializers
  (`-Wextra`) says so each time a member is appended: write
  `{MAELYS_CLI_EXAMPLE("words", "summary")}`;
- `maelys_cli_invocation_t`, `maelys_cli_context_t` and
  `maelys_cli_json_writer_t` are allocated by callers but their members
  marked private may change; use the accessor functions;
- the `agent-cli/v2` envelope, `describe` shape, error codes and exit codes
  form the machine contract; incompatible changes bump
  `MAELYS_CLI_CONTRACT` and `MAELYS_CLI_SCHEMA_VERSION` together;
- the extension manifest and `MAELYS_CLI_API` change together;
- headers compile as C11 and C++17;
- two archives: `libmaelys_cli.a` (core, no dependency) and
  `libmaelys_cli_extension.a` (manifest discovery, links maelys-json 0.2,
  ABI 1). A consumer links each archive once and never embeds them in its
  own archive; pkg-config `Requires` and CMake `PUBLIC` links carry the
  graph.

Promotion to a cross-project shared object requires at least two migrated
consumers (Warden and Maelys Git), a stable `describe` reference for both,
and opaque handles for every caller-allocated structure whose layout may
still change.
