/* SPDX-License-Identifier: MPL-2.0 */
/* A catalog that uses every declaration macro of catalog.h and every
 * descriptor field the framework serializes, so that `describe` can be
 * validated against the pinned specification's own schema.
 *
 * scripts/describe-schema-check.py runs this program and validates what it
 * emits; it also refuses to pass while a macro of catalog.h is missing
 * here, so a macro added later cannot escape the check. The reference
 * products exercise what a product plausibly needs; this one exercises
 * what the framework can emit, which is a larger set — MAELYS_CLI_HEX_OR
 * was serialized as an `alternativeDigits` member no product used and no
 * schema allowed. */
#include "maelys/cli.h"

#include <stddef.h>

static int reply(maelys_cli_context_t *context) {
    return maelys_cli_succeed(context, "{}", NULL, MAELYS_CLI_EXIT_OK);
}

static const char *const levels[] = {"quiet", "normal", "loud", NULL};
static const char *const algorithms[] = {"sha256", "sha512", NULL};
static const char *const together[] = {"paired-a", "paired-b", NULL};

#define SURFACE_LIMIT 10

/* Every value kind, and every option field beside them: required,
 * repeatable, hidden, depends_on, depends_on_all, conflicts_with, group,
 * pattern, default_text through MAELYS_CLI_DEFAULT_OF. */
static const maelys_cli_option_t surface_options[] = {
    {MAELYS_CLI_FLAG("plain", "A flag, the simplest option.")},
    {MAELYS_CLI_FLAG("hidden-flag", "Parsed and described, never shown."),
     .hidden = 1},
    {MAELYS_CLI_STRING("text", "TEXT", "A free string, repeatable."),
     .repeatable = 1},
    {MAELYS_CLI_STRING("named", "NAME", "A string constrained by a pattern."),
     .pattern = "^[a-z][a-z0-9-]*$"},
    {MAELYS_CLI_PATH("file", "FILE", "A path.")},
    {MAELYS_CLI_ABSOLUTE_PATH("root", "DIR", "An absolute path.")},
    {MAELYS_CLI_UNSIGNED("count", "N", "An unsigned bounded value.", 1, SURFACE_LIMIT),
     MAELYS_CLI_DEFAULT_OF(SURFACE_LIMIT)},
    {MAELYS_CLI_INTEGER("offset", "N", "A signed bounded value.", -100, 100)},
    {MAELYS_CLI_SIZE("memory", "BYTES", "A size with K/M/G accepted.", 1, 0)},
    {MAELYS_CLI_DURATION("wall-time", "DURATION", "A duration with its unit.", 0, 0)},
    {MAELYS_CLI_CHOICE("level", "A closed set of values.", levels),
     .default_text = "normal"},
    {MAELYS_CLI_HEX("short-digest", "HEX", "A hex value of one length.", 40)},
    {MAELYS_CLI_HEX_OR("digest", "HEX", "A hex value of either length.", 40, 64)},
    {MAELYS_CLI_DIGEST("checksum", "DIGEST", "An algorithm-prefixed digest.",
     algorithms)},
    {MAELYS_CLI_FLAG("strict", "Requires another option."),
     .depends_on = "level"},
    {MAELYS_CLI_FLAG("lenient", "Conflicts with another option."),
     .conflicts_with = "strict"},
    {MAELYS_CLI_FLAG("combined", "Requires every listed option."),
     .depends_on_all = together},
    {MAELYS_CLI_FLAG("paired-a", "Given with paired-b or not at all."),
     .group = "pair"},
    {MAELYS_CLI_FLAG("paired-b", "Given with paired-a or not at all."),
     .group = "pair"},
    {MAELYS_CLI_STRING("mandatory", "TEXT", "A required option."),
     .required = 1},
};

/* Every operand macro, in the order the parser accepts them: required
 * first, then typed, then optional, then the variadic rest. */
static const maelys_cli_operand_t surface_operands[] = {
    {MAELYS_CLI_OPERAND("NAME", "A required operand.")},
    {MAELYS_CLI_OPERAND_CHOICE("LEVEL", "A required operand of a closed set.",
     levels)},
    {MAELYS_CLI_OPERAND_KIND("PATH", "A required operand of a value kind.",
     MAELYS_CLI_VALUE_ABSOLUTE_PATH)},
    {MAELYS_CLI_OPERAND_OPTIONAL("EXTRA", "An optional operand.")},
    /* An operand describes its value exactly as an argument does (spec 2.6):
     * a hex width, two widths, digest algorithms, a pattern. */
    {MAELYS_CLI_OPERAND_OPTIONAL("SUM", "A fixed-width hex sum."),
     .kind = MAELYS_CLI_VALUE_HEX, .hex_digits = 64},
    {MAELYS_CLI_OPERAND_OPTIONAL("OID", "A hex id of either width."),
     .kind = MAELYS_CLI_VALUE_HEX, .hex_digits = 40, .hex_digits_alternative = 64},
    {MAELYS_CLI_OPERAND_OPTIONAL("REF", "An algorithm-prefixed digest."),
     .kind = MAELYS_CLI_VALUE_DIGEST, .choices = algorithms},
    {MAELYS_CLI_OPERAND_OPTIONAL("LABEL", "A matched label."),
     .kind = MAELYS_CLI_VALUE_STRING, .pattern = "^[a-z][a-z0-9-]*$"},
    {MAELYS_CLI_OPERAND_REST("REST", "Every remaining operand.")},
};

/* A transaction declares its own --apply; the framework refuses the
 * declaration without it. */
static const maelys_cli_option_t apply_options[] = {
    {MAELYS_CLI_FLAG("force", "An ordinary flag beside --apply.")},
    MAELYS_CLI_APPLY_OPTION,
};

static const maelys_cli_operand_t one_operand[] = {
    {MAELYS_CLI_OPERAND("TARGET", "A required operand.")},
};

/* The rules a command states itself (spec 2.5): the three kinds the
 * declaration accepts. all-or-none is declared by .group above, and the
 * catalog validation refuses it here. */
static const char *const exactly[] = {"plain", "text", "file", NULL};
static const char *const at_most[] = {"strict", "lenient", "combined", NULL};
static const char *const chain[] = {"named", "count", "offset", NULL};
static const maelys_cli_constraint_t surface_constraints[] = {
    {MAELYS_CLI_CONSTRAINT(MAELYS_CLI_CONSTRAINT_EXACTLY_ONE, exactly)},
    {MAELYS_CLI_CONSTRAINT(MAELYS_CLI_CONSTRAINT_AT_MOST_ONE, at_most)},
    {MAELYS_CLI_CONSTRAINT(MAELYS_CLI_CONSTRAINT_REQUIRES, chain)},
};

static const char surface_schema[] =
    "{\"type\":\"object\",\"additionalProperties\":false}";

static const maelys_cli_option_t bound_options[] = {
    MAELYS_CLI_APPLY_OPTION, MAELYS_CLI_EXPECT_OPTION,
};
static const char bound_schema[] =
    "{\"type\":\"object\",\"required\":[\"mode\",\"fingerprint\"]}";

static int reply_bound(maelys_cli_context_t *context) {
    maelys_cli_fingerprint_t plan;
    char fingerprint[MAELYS_CLI_FINGERPRINT_SIZE];
    maelys_cli_fingerprint_init(&plan);
    maelys_cli_fingerprint_add_string(&plan, "surface", "bound");
    maelys_cli_fingerprint_finish(&plan, fingerprint);
    int refused = maelys_cli_expect(context, fingerprint);
    if (refused) return refused;
    maelys_cli_json_writer_t data;
    maelys_cli_json_writer_init(&data);
    (void)maelys_cli_json_begin_object(&data);
    (void)maelys_cli_json_key_string(&data, "mode",
        maelys_cli_flag(context, "apply") ? "apply" : "plan");
    (void)maelys_cli_json_key_string(&data, "fingerprint", fingerprint);
    (void)maelys_cli_json_end_object(&data);
    return maelys_cli_succeed_writer(context, &data, fingerprint, MAELYS_CLI_EXIT_OK);
}

/* Examples, with every form an option takes: `--name value`, `--name=value`
 * and a global option. */
static const maelys_cli_example_t records_examples[] = {
    {MAELYS_CLI_EXAMPLE("records", "List the records."), .key = "all"},
    {MAELYS_CLI_EXAMPLE("records --format jsonl", "One JSON object per line.")},
    {MAELYS_CLI_EXAMPLE("records --format=json --compact", "One envelope, on one line.")},
};

/* A failure with the detail agent-cli/v2 admits in `error`: the cause
 * under the code in `issues`, machine detail in extension members
 * (maelys_cli_fail_error_extended). scripts/envelope-schema-check.py holds
 * its envelope to the pinned schemas/envelope.json. */
static int refuse_extended(maelys_cli_context_t *context) {
    maelys_cli_error_t error;
    maelys_cli_error_set(&error, MAELYS_CLI_CODE_VALIDATION_FAILED,
        "Fix the surface configuration.", "The surface configuration is refused.");
    return maelys_cli_fail_error_extended(context, &error,
        "[{\"code\":\"SURFACE_KEY\",\"path\":[\"surface\",\"keys\",2],"
        "\"message\":\"Unknown key 'colour'.\"}]",
        "{\"x-surface-revision\":7}");
}

static const maelys_cli_command_t commands[] = {
    {MAELYS_CLI_READ("refuse", "refuse", "Fails with a cause of the product beside a stable code.",
     refuse_extended)},
    /* Every output mode and effect, with the fields that only some carry:
     * an output schema, an explicit synopsis, hidden, a protocol name, an
     * unavailable reason and a delegate. */
    {MAELYS_CLI_READ("read", "read", "A read with the whole option surface.",
     reply),
     MAELYS_CLI_OPERANDS(surface_operands), MAELYS_CLI_OPTIONS(surface_options),
     MAELYS_CLI_CONSTRAINTS(surface_constraints), MAELYS_CLI_SCHEMA(surface_schema)},
    {MAELYS_CLI_RECORDS("records", "records", "A records command.", reply),
     MAELYS_CLI_SCHEMA(surface_schema), MAELYS_CLI_EXAMPLES(records_examples)},
    {MAELYS_CLI_TRANSACTION("plan.apply", "plan apply",
     "A transaction that plans and applies.", reply),
     MAELYS_CLI_OPERANDS(one_operand), MAELYS_CLI_OPTIONS(apply_options)},
    {MAELYS_CLI_COMMIT_TRANSACTION("plan.commit", "plan commit",
     "A transaction that plans and commits.", reply),
     MAELYS_CLI_OPERANDS(one_operand), MAELYS_CLI_OPTIONS(apply_options)},
    /* A transaction that binds its application to the reviewed plan: the
     * reserved --expect, and a fingerprint its schema requires (spec 2.9). */
    {MAELYS_CLI_TRANSACTION("plan.bound", "plan bound",
     "A transaction whose plan can be bound.", reply_bound),
     MAELYS_CLI_OPTIONS(bound_options), MAELYS_CLI_SCHEMA(bound_schema)},
    {MAELYS_CLI_EXECUTE("execute", "execute", "An execute command.", reply)},
    {MAELYS_CLI_STREAM("stream", "stream", "A stream that owns stdio.", reply),
     MAELYS_CLI_OPERANDS(one_operand),
     .synopsis = "stream TARGET | stream -- TARGET"},
    {MAELYS_CLI_PROTOCOL_STREAM("protocol", "protocol",
     "A stream that names its protocol.", reply, "surface/v1")},
    {MAELYS_CLI_EXTERNAL("external", "external",
     "A command delegated to a helper.", "maelys-surface-helper"),
     MAELYS_CLI_OPERANDS(one_operand)},
    {MAELYS_CLI_READ("hidden", "hidden", "Described, never shown.", reply),
     .hidden = 1},
    /* An unavailable command names its reason and carries no handler. */
    {MAELYS_CLI_READ("absent", "absent", "Declared, not built here.", NULL),
     .unavailable = "built without the surface backend"},
    /* And it may name the code that fits its cause, where UNSUPPORTED would
     * say absence: a refusal of trust is ACCESS_DENIED. */
    {MAELYS_CLI_READ("refused", "refused", "Declared, refused here.", NULL),
     .unavailable = "the backend binary does not match its declared digest",
     .unavailable_code = MAELYS_CLI_CODE_ACCESS_DENIED},
};

/* Every macro of a user guide (docs/user-guide.md), once: what describe
 * writes of each is judged by the schema of the specification. */
static const char *const guide_description[] = {"What the surface is for.", NULL};
static const maelys_cli_guide_step_t guide_start[] = {
    {MAELYS_CLI_GUIDE_STEP("List the records."), .example = "records#all",
     .result = "Each record is a line."},
    {MAELYS_CLI_GUIDE_STEP("Write the file."),
     .literal = {MAELYS_CLI_GUIDE_LITERAL_FILE("~/.config/surface.conf", "ini", "[surface]\n")}},
    {MAELYS_CLI_GUIDE_STEP("Ask another program."),
     .literal = {MAELYS_CLI_GUIDE_LITERAL_INPUT("sh", "uname\n")}},
    {MAELYS_CLI_GUIDE_STEP("Read the answer."),
     .literal = {MAELYS_CLI_GUIDE_LITERAL_OUTPUT("ok\n")}},
};
static const maelys_cli_guide_block_t guide_blocks[] = {
    {MAELYS_CLI_GUIDE_PARAGRAPH("A `literal`, a <PARAMETER> and a *term*.")},
    {MAELYS_CLI_GUIDE_DEFINITION("surface", "Every declaration, once.")},
    {MAELYS_CLI_GUIDE_KEYS("Ctrl+C", "Stops.")},
    {MAELYS_CLI_GUIDE_EXAMPLE("records#all"), .result = "Each record is a line."},
    {MAELYS_CLI_GUIDE_FILE("~/.config/surface.conf", "ini", "[surface]\n")},
    {MAELYS_CLI_GUIDE_INPUT("sh", "uname\n")},
    {MAELYS_CLI_GUIDE_OUTPUT("ok\n")},
    {MAELYS_CLI_GUIDE_SEE_SECTION("surface")},
    {MAELYS_CLI_GUIDE_SEE_COMMAND("records")},
};
static const maelys_cli_guide_section_t guide_sections[] = {
    {MAELYS_CLI_GUIDE_SECTION("surface", "The surface", guide_blocks)},
};
static const char *const guide_usage[] = {"How `read` is used.", NULL};
static const char *const guide_group_options[] = {"plain", "text", NULL};
static const maelys_cli_guide_group_t guide_groups[] = {
    {MAELYS_CLI_GUIDE_GROUP("First options", guide_group_options)},
};
static const maelys_cli_guide_command_t guide_commands[] = {
    {MAELYS_CLI_GUIDE_COMMAND("read"), .usage = guide_usage,
     MAELYS_CLI_GUIDE_GROUPS(guide_groups)},
};
static const maelys_cli_guide_t surface_guide = {
    .description = guide_description, MAELYS_CLI_GUIDE_START(guide_start),
    MAELYS_CLI_GUIDE_SECTIONS(guide_sections), MAELYS_CLI_GUIDE_COMMANDS(guide_commands),
};

static const maelys_cli_app_t surface_app = {
    .program = "catalog-surface",
    .product = "Catalog surface",
    .version = "0.0.0",
    .summary = "every declaration the framework can serialize",
    .commands = commands,
    .command_count = MAELYS_CLI_COUNT(commands),
    .user_guide = &surface_guide,
};

/* c/tests/fuzz/fuzz_run.c includes this file for the catalog alone: the
 * fuzzer drives every declaration form through maelys_cli_run. */
#ifndef CATALOG_SURFACE_NO_MAIN
int main(int argc, char **argv) {
    return maelys_cli_main(&surface_app, argc, argv);
}
#endif
