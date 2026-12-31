#include "check.h"

#include <maelys/cli.h>

#include <errno.h>
#include <stdlib.h>
#include <string.h>

/* ---- fixture catalog ------------------------------------------------------- */

static const char *const levels[] = {"low", "high", NULL};
static const char *const digest_algorithms[] = {"sha256", "sha1", NULL};
static size_t last_digest_algorithm;
static int helper_lookup_result;
static int helper_lookup_errno;
static const maelys_cli_operand_t make_operands[] = {
    {MAELYS_CLI_OPERAND("ROOT", "Root.")},
    {MAELYS_CLI_OPERAND("NAME", "Name.")},
};
static const maelys_cli_option_t make_options[] = {
    {MAELYS_CLI_FLAG("legacy", "Legacy behavior; diagnostics."), .hidden = 1},
    {MAELYS_CLI_PATH("git", "FILE", "Git path.")},
    {MAELYS_CLI_CHOICE("level", "Level.", levels), .default_text = "low"},
    {MAELYS_CLI_SIZE("memory", "BYTES", "Memory.", 1u, 0u)},
    {MAELYS_CLI_DURATION("wait", "DURATION", "Wait.", 0u, 0u)},
    {MAELYS_CLI_INTEGER("offset", "N", "Offset.", -10, 10)},
    {MAELYS_CLI_STRING("tag", "TEXT", "Tag."), .repeatable = 1},
    {MAELYS_CLI_HEX_OR("oid", "OID", "Object id.", 4u, 8u)},
    {MAELYS_CLI_ABSOLUTE_PATH("store", "DIR", "Store directory.")},
    {MAELYS_CLI_DIGEST("digest", NULL, "Pinned digest.", digest_algorithms)},
    {MAELYS_CLI_FLAG("strict", "Strict."), .depends_on = "git"},
    {MAELYS_CLI_FLAG("lenient", "Lenient."), .conflicts_with = "strict"},
    MAELYS_CLI_APPLY_OPTION,
    {MAELYS_CLI_STRING("label", "TEXT", "Lowercase label."), .pattern = "^[a-z]+$"},
};

static int last_memory_present;
static uint64_t last_memory;
static uint64_t last_wait;
static int64_t last_offset;
static size_t last_level;

static int make_runs;

static int command_make(maelys_cli_context_t *context) {
    ++make_runs;
    last_memory_present = maelys_cli_option_unsigned(context, "memory", &last_memory);
    (void)maelys_cli_option_unsigned(context, "wait", &last_wait);
    (void)maelys_cli_option_integer(context, "offset", &last_offset);
    (void)maelys_cli_option_choice(context, "level", &last_level);
    last_digest_algorithm = 99u;
    (void)maelys_cli_option_choice(context, "digest", &last_digest_algorithm);
    char helper[1024];
    helper_lookup_result = maelys_cli_resolve_helper(context,
        "maelys-test-absent-helper", helper, sizeof(helper));
    helper_lookup_errno = errno;
    maelys_cli_json_writer_t data;
    maelys_cli_json_writer_init(&data);
    (void)maelys_cli_json_begin_object(&data);
    (void)maelys_cli_json_key_string(&data, "mode",
        maelys_cli_flag(context, "apply") ? "apply" : "plan");
    (void)maelys_cli_json_key_string(&data, "root", maelys_cli_operand(context, 0u));
    (void)maelys_cli_json_key_string(&data, "git", maelys_cli_option_or(context, "git", "/usr/bin/git"));
    (void)maelys_cli_json_key_unsigned(&data, "tags", (uint64_t)maelys_cli_option_count(context, "tag"));
    (void)maelys_cli_json_end_object(&data);
    return maelys_cli_succeed_writer(context, &data, "made", MAELYS_CLI_EXIT_OK);
}

static const char *const shells[] = {"bash", "zsh", NULL};
static const maelys_cli_operand_t typed_operands[] = {
    {MAELYS_CLI_OPERAND_CHOICE("SHELL", "Shell.", shells)},
    {MAELYS_CLI_OPERAND_OPTIONAL("COUNT", "Count."),
     .kind = MAELYS_CLI_VALUE_UNSIGNED, .minimum = 1u, .maximum = 9u},
};
static size_t last_shell;
static uint64_t last_count;
static int last_count_present;

static int command_typed(maelys_cli_context_t *context) {
    last_shell = 99u;
    (void)maelys_cli_operand_choice(context, 0u, &last_shell);
    last_count_present = maelys_cli_operand_unsigned(context, 1u, &last_count);
    return maelys_cli_succeed(context, "{}", "typed", MAELYS_CLI_EXIT_OK);
}

static const char *const mirror_all[] = {"source-oid", "target-oid", NULL};
#define TEST_MAX_RETRIES 7
static const maelys_cli_option_t mirror_options[] = {
    {MAELYS_CLI_UNSIGNED("attempts", "N", "Attempts.", 0u, 10u),
     MAELYS_CLI_DEFAULT_OF(TEST_MAX_RETRIES)},
    {MAELYS_CLI_HEX("source-oid", "OID", "Expected source.", 4u),
     .group = "preconditions"},
    {MAELYS_CLI_HEX("target-oid", "OID", "Expected target.", 4u),
     .group = "preconditions"},
    {MAELYS_CLI_UNSIGNED("retries", "N", "Retries.", 0u, 5u), .default_text = "2"},
    {MAELYS_CLI_CHOICE("mode", "Mode.", levels), .default_text = "high"},
    {MAELYS_CLI_FLAG("apply", "Apply."), .depends_on_all = mirror_all},
};
static uint64_t mirror_retries;
static size_t mirror_mode;
static int mirror_retries_delivered;

/* The rules a command states itself (spec 2.5). policy is maelys-warden's
 * case: five sources of policy, exactly one of them. */
static const maelys_cli_option_t policy_options[] = {
    {MAELYS_CLI_FLAG("ro", "Read-only policy.")},
    {MAELYS_CLI_FLAG("rw", "Read-write policy.")},
    {MAELYS_CLI_PATH("plan", "FILE", "Policy from a plan file.")},
    {MAELYS_CLI_FLAG("trace", "Trace the decision.")},
    {MAELYS_CLI_FLAG("verbose-trace", "Trace every step.")},
    {MAELYS_CLI_FLAG("quiet", "Say nothing.")},
};
static const char *const policy_sources[] = {"ro", "rw", "plan", NULL};
/* at-most-one must not name what the requires chain below demands: a
 * fixture whose rules contradict each other tests nothing. */
static const char *const policy_traces[] = {"trace", "quiet", NULL};
static const char *const policy_chain[] = {"verbose-trace", "trace", "plan", NULL};
static const maelys_cli_constraint_t policy_constraints[] = {
    {MAELYS_CLI_CONSTRAINT(MAELYS_CLI_CONSTRAINT_EXACTLY_ONE, policy_sources)},
    {MAELYS_CLI_CONSTRAINT(MAELYS_CLI_CONSTRAINT_AT_MOST_ONE, policy_traces)},
    {MAELYS_CLI_CONSTRAINT(MAELYS_CLI_CONSTRAINT_REQUIRES, policy_chain)},
};

static int command_policy(maelys_cli_context_t *context) {
    return maelys_cli_succeed(context, "{}", "policy", MAELYS_CLI_EXIT_OK);
}

/* An operand describes its value exactly as an argument does (spec 2.6):
 * a pattern, enforced by the parser and stated by describe. */
static const maelys_cli_operand_t named_operands[] = {
    {MAELYS_CLI_OPERAND("LABEL", "A matched label."),
     .kind = MAELYS_CLI_VALUE_STRING, .pattern = "^[a-z][a-z0-9-]*$"},
    {MAELYS_CLI_OPERAND_OPTIONAL("SUM", "A fixed-width hex sum."),
     .kind = MAELYS_CLI_VALUE_HEX, .hex_digits = 8},
};

static int command_named(maelys_cli_context_t *context) {
    return maelys_cli_succeed(context, "{}", "named", MAELYS_CLI_EXIT_OK);
}

static int mirror_runs;

static int command_mirror(maelys_cli_context_t *context) {
    ++mirror_runs;
    mirror_retries = 99u;
    mirror_retries_delivered = maelys_cli_option_unsigned(context, "retries", &mirror_retries);
    (void)maelys_cli_option_choice(context, "mode", &mirror_mode);
    return maelys_cli_succeed(context, "{}", maelys_cli_option_or(context, "mode", "?"),
        MAELYS_CLI_EXIT_OK);
}

/* Two records, then the source breaks: nothing may have reached stdout. */
static int command_broken(maelys_cli_context_t *context) {
    if (maelys_cli_emit_record(context, "{\"i\":0}", "zero") != 0 ||
        maelys_cli_emit_record_trusted(context, "{\"i\":1}", "one") != 0)
        return 1;
    return maelys_cli_fail(context, MAELYS_CLI_CODE_IO_FAILED, "Retry.",
        "The source broke after two records.");
}

/* A transaction that binds its application to the reviewed plan: the plan
 * is "write bound_state + 1", its fingerprint covers the state it reads. */
static int bound_state;
static int bound_writes;

static int command_bound(maelys_cli_context_t *context) {
    maelys_cli_fingerprint_t plan;
    char fingerprint[MAELYS_CLI_FINGERPRINT_SIZE];
    char state[32];
    (void)snprintf(state, sizeof(state), "%d", bound_state);
    maelys_cli_fingerprint_init(&plan);
    maelys_cli_fingerprint_add_string(&plan, "state", state);
    maelys_cli_fingerprint_finish(&plan, fingerprint);
    int refused = maelys_cli_expect(context, fingerprint);
    if (refused) return refused;
    int apply = maelys_cli_flag(context, "apply");
    if (apply) {
        ++bound_writes;
        ++bound_state;
    }
    maelys_cli_json_writer_t data;
    maelys_cli_json_writer_init(&data);
    (void)maelys_cli_json_begin_object(&data);
    (void)maelys_cli_json_key_string(&data, "mode", apply ? "apply" : "plan");
    (void)maelys_cli_json_key_string(&data, "fingerprint", fingerprint);
    (void)maelys_cli_json_end_object(&data);
    return maelys_cli_succeed_writer(context, &data, fingerprint, MAELYS_CLI_EXIT_OK);
}

/* The same declaration over a handler that never asks maelys_cli_expect():
 * the framework does not let it answer as if the binding had been checked. */
static int command_careless(maelys_cli_context_t *context) {
    return maelys_cli_succeed(context,
        "{\"mode\":\"apply\",\"fingerprint\":\"sha256:0\"}", "done", MAELYS_CLI_EXIT_OK);
}

static const maelys_cli_option_t bound_options[] = {
    MAELYS_CLI_APPLY_OPTION, MAELYS_CLI_EXPECT_OPTION,
};
static const char bound_schema[] =
    "{\"type\":\"object\",\"required\":[\"mode\",\"fingerprint\"]}";

static int command_trusted(maelys_cli_context_t *context) {
    if (context->invocation->command->output == MAELYS_CLI_OUTPUT_RECORDS) {
        (void)maelys_cli_emit_record_trusted(context, "{\"i\":0}", "zero");
        (void)maelys_cli_emit_record_trusted(context, "{\"i\":1}", "one");
        return maelys_cli_finish_records(context, MAELYS_CLI_EXIT_OK);
    }
    return maelys_cli_succeed_trusted(context, "{\"trusted\":true}", "trusted",
        MAELYS_CLI_EXIT_OK);
}
static const maelys_cli_option_t trusted_options[] = {
    {MAELYS_CLI_FLAG("records", "Emit records instead.")},
};

static const maelys_cli_operand_t rest_operands[] = {
    {MAELYS_CLI_OPERAND("COMMAND", "Command.")},
    {MAELYS_CLI_OPERAND_REST("ARG", "Args.")},
};

static int command_exec(maelys_cli_context_t *context) {
    /* Stream command: writes nothing through the framework. */
    (void)fprintf(context->out, "%zu\n", maelys_cli_operand_count(context));
    return 7;
}

static int command_records(maelys_cli_context_t *context) {
    for (int i = 0; i < 2; ++i) {
        char record[64];
        (void)snprintf(record, sizeof(record), "{\"i\":%d}", i);
        if (maelys_cli_emit_record(context, record, i ? "one" : "zero") != 0) return 1;
    }
    return maelys_cli_finish_records(context, MAELYS_CLI_EXIT_OK);
}

static int command_report(maelys_cli_context_t *context) {
    return maelys_cli_succeed(context, "{\"valid\":false}", "invalid", MAELYS_CLI_EXIT_VIOLATIONS);
}

static int command_fail(maelys_cli_context_t *context) {
    return maelys_cli_fail(context, MAELYS_CLI_CODE_NOT_FOUND, "Create it.", "Missing %s.", "thing");
}

static int helper_may_fail(maelys_cli_context_t *context, int fail) {
    if (fail) return maelys_cli_fail(context, MAELYS_CLI_CODE_NOT_FOUND,
        "Create it.", "Helper failed.");
    return MAELYS_CLI_EXIT_OK;
}

static int command_delegating(maelys_cli_context_t *context) {
    int fail = maelys_cli_flag(context, "fail");
    int result = helper_may_fail(context, fail);
    if (maelys_cli_replied(context)) return result;
    return maelys_cli_succeed(context, "{\"helper\":true}", "helper ok",
        MAELYS_CLI_EXIT_OK);
}

static const maelys_cli_option_t delegating_options[] = {
    {MAELYS_CLI_FLAG("fail", "Make the helper fail.")},
};

static int command_silent(maelys_cli_context_t *context) {
    (void)context;
    return 0;
}

static int command_bad_json(maelys_cli_context_t *context) {
    return maelys_cli_succeed(context, "{broken", NULL, 0);
}

static const maelys_cli_operand_t long_example_operands[] = {
    {MAELYS_CLI_OPERAND_REST("WORD", "Words.")},
};
static const maelys_cli_option_t long_example_options[] = {
    {MAELYS_CLI_STRING("first-quite-long-option", "TEXT", "First.")},
    {MAELYS_CLI_STRING("second-quite-long-option", "TEXT", "Second.")},
};
static const maelys_cli_example_t long_examples[] = {
    {MAELYS_CLI_EXAMPLE("long-example --first-quite-long-option one "
     "--second-quite-long-option two -- /usr/local/bin/agent --once",
     "Longer than eighty columns, and whole.")},
    {MAELYS_CLI_EXAMPLE("long-example --first-quite-long-option=$HOME "
     "a=b:c,d/e.f-g_h@i%j+k $HOME *.c it's a\\b =first a;b caf\xc3\xa9",
     "Words a shell would read otherwise.")},
};

static const maelys_cli_command_t commands[] = {
    {MAELYS_CLI_TRANSACTION("thing.make", "thing make", "Make.", command_make),
     MAELYS_CLI_OPERANDS(make_operands), MAELYS_CLI_OPTIONS(make_options),
     MAELYS_CLI_SCHEMA("{\"type\":\"object\",\"required\":[\"mode\"]}")},
    {MAELYS_CLI_PROTOCOL_STREAM("exec", "exec", "Exec.", command_exec, "test-jsonl"),
     MAELYS_CLI_OPERANDS(rest_operands)},
    {MAELYS_CLI_RECORDS("records", "records", "Records.", command_records)},
    {MAELYS_CLI_READ("long-example", "long-example", "An example past the width.", command_report),
     MAELYS_CLI_OPERANDS(long_example_operands), MAELYS_CLI_OPTIONS(long_example_options),
     MAELYS_CLI_EXAMPLES(long_examples), .hidden = 1},
    {MAELYS_CLI_TRANSACTION("bound", "bound", "A plan bound to its application.", command_bound),
     MAELYS_CLI_OPTIONS(bound_options), MAELYS_CLI_SCHEMA(bound_schema), .hidden = 1},
    {MAELYS_CLI_TRANSACTION("careless", "careless", "Declares --expect, never checks it.",
     command_careless),
     MAELYS_CLI_OPTIONS(bound_options), MAELYS_CLI_SCHEMA(bound_schema), .hidden = 1},
    {MAELYS_CLI_RECORDS("broken", "broken", "Records, then a failure.", command_broken),
     .hidden = 1},
    {MAELYS_CLI_READ("report", "report", "Report.", command_report)},
    {MAELYS_CLI_READ("typed", "typed", "Typed operands.", command_typed),
     MAELYS_CLI_OPERANDS(typed_operands)},
    {MAELYS_CLI_TRANSACTION("mirror", "mirror", "Mirror.", command_mirror),
     MAELYS_CLI_OPTIONS(mirror_options)},
    {MAELYS_CLI_READ("policy", "policy", "Policy.", command_policy),
     MAELYS_CLI_OPTIONS(policy_options), MAELYS_CLI_CONSTRAINTS(policy_constraints)},
    {MAELYS_CLI_READ("named", "named", "Named.", command_named),
     MAELYS_CLI_OPERANDS(named_operands)},
    {MAELYS_CLI_READ("trusted", "trusted", "Trusted output.", command_trusted),
     MAELYS_CLI_OPTIONS(trusted_options), .hidden = 1},
    {MAELYS_CLI_RECORDS("trusted-records", "trusted-records", "Trusted records.",
     command_trusted), .hidden = 1},
    {.id = "cloud", .pattern = "cloud", .purpose = "Cloud sync.",
     .effect = MAELYS_CLI_EFFECT_EXECUTE, .output = MAELYS_CLI_OUTPUT_ENVELOPE,
     .unavailable = "built without the Cloud agent"},
    /* An unavailable command may name the code that fits its cause: a
     * refusal of trust is not an absence, and an agent reads the code. */
    {MAELYS_CLI_READ("sealed", "sealed", "Sealed component.", NULL),
     .unavailable = "the component does not match its declared digest",
     .unavailable_code = MAELYS_CLI_CODE_ACCESS_DENIED},
    {MAELYS_CLI_READ("delegating", "delegating", "Delegating.", command_delegating),
     MAELYS_CLI_OPTIONS(delegating_options), .hidden = 1},
    {MAELYS_CLI_READ("fail", "fail", "Fail.", command_fail), .hidden = 1},
    {MAELYS_CLI_READ("silent", "silent", "Silent.", command_silent), .hidden = 1},
    {MAELYS_CLI_READ("badjson", "badjson", "Bad JSON.", command_bad_json),
     .hidden = 1},
    {MAELYS_CLI_EXTERNAL("missing", "missing", "Missing helper.",
     "maelys-test-missing-helper"), .hidden = 1},
};

static const maelys_cli_app_t app = {
    "prog", "Test Product", "9.9.9", "fixture", commands,
    MAELYS_CLI_COUNT(commands), NULL, 0u,
    /* A heading, a paragraph written on one line as the header asks, a blank
     * line, and a deeper paragraph: each line is wrapped at its indentation. */
    "EXTRA GUIDANCE\n"
    "  A product writes each paragraph of its guidance on one line, however long "
    "that line is, and the help wraps it to its width at the indentation it was "
    "given.\n"
    "\n"
    "    Deeper: a second paragraph, indented by four, is wrapped at four and "
    "never brought back to the margin of the first one.",
    NULL,
    NULL,
    NULL,
    NULL,
    0u,
    NULL,
    NULL
};

/* ---- harness ---------------------------------------------------------------- */

typedef struct run_result {
    int code;
    char *out;
    char *err;
} run_result_t;

static run_result_t run(int argc, char **argv) {
    run_result_t result = {0, NULL, NULL};
    size_t out_size = 0u;
    size_t err_size = 0u;
    FILE *out = open_memstream(&result.out, &out_size);
    FILE *err = open_memstream(&result.err, &err_size);
    result.code = maelys_cli_run(&app, argc, argv, out, err);
    (void)fclose(out);
    (void)fclose(err);
    return result;
}

static void release(run_result_t *result) {
    free(result->out);
    free(result->err);
}

static int expect_failure(run_result_t *result, const char *code, const char *fragment);

#define ARGV(...) (char *[]){__VA_ARGS__}
#define COUNT(...) ((int)(sizeof((char *[]){__VA_ARGS__}) / sizeof(char *)))
#define RUNV(...) run(COUNT(__VA_ARGS__), ARGV(__VA_ARGS__))

/* The widest line of a text, in bytes: columns for the ASCII of these tests. */
static size_t widest_line(const char *text) {
    size_t widest = 0u;
    for (const char *line = text; *line;) {
        const char *end = strchr(line, '\n');
        size_t length = end ? (size_t)(end - line) : strlen(line);
        if (length > widest) widest = length;
        line = end ? end + 1 : line + length;
    }
    return widest;
}

/* A second program, for what the help of the first cannot show: a purpose
 * whose letters take more bytes than columns. */
static int command_nothing(maelys_cli_context_t *context) {
    return maelys_cli_succeed(context, "{}", "", MAELYS_CLI_EXIT_OK);
}
static const maelys_cli_command_t accented_commands[] = {
    /* Twelve words of six columns and ten bytes, then three CJK characters:
     * wrapped by columns, nine words fit a line of 80 after the label;
     * wrapped by bytes, six would. */
    {MAELYS_CLI_READ("wide", "wide",
     "\xc3\xa9t\xc3\xa9\xc3\xa9t\xc3\xa9 \xc3\xa9t\xc3\xa9\xc3\xa9t\xc3\xa9 "
     "\xc3\xa9t\xc3\xa9\xc3\xa9t\xc3\xa9 \xc3\xa9t\xc3\xa9\xc3\xa9t\xc3\xa9 "
     "\xc3\xa9t\xc3\xa9\xc3\xa9t\xc3\xa9 \xc3\xa9t\xc3\xa9\xc3\xa9t\xc3\xa9 "
     "\xc3\xa9t\xc3\xa9\xc3\xa9t\xc3\xa9 \xc3\xa9t\xc3\xa9\xc3\xa9t\xc3\xa9 "
     "\xc3\xa9t\xc3\xa9\xc3\xa9t\xc3\xa9 \xc3\xa9t\xc3\xa9\xc3\xa9t\xc3\xa9 "
     "\xc3\xa9t\xc3\xa9\xc3\xa9t\xc3\xa9 \xc3\xa9t\xc3\xa9\xc3\xa9t\xc3\xa9 "
     "\xe6\x97\xa5\xe6\x9c\xac\xe8\xaa\x9e.", command_nothing)},
};
static const maelys_cli_app_t accented_app = {
    "prog", "Test Product", "9.9.9", NULL, accented_commands, 1u, NULL, 0u, NULL, NULL, NULL, NULL,
    NULL, 0u, NULL, NULL
};

/* The synopsis of help, one rule over usage (agent-cli/v2, section 10): the
 * optional options become "[options]", in each alternative; the operands,
 * their choices and the required options stay exactly as usage has them. The
 * separator "--" with its operands is not an option, bracketed or not: it
 * stays, and "[options]" stands before it. */
static const char *const synopsis_modes[] = {"fast", "safe", NULL};
static const maelys_cli_operand_t synopsis_alt_operands[] = {
    {MAELYS_CLI_OPERAND("PROGRAM", "Program.")},
    {MAELYS_CLI_OPERAND_REST("ARG", "Argument.")},
};
static const maelys_cli_option_t synopsis_alt_options[] = {
    {MAELYS_CLI_STRING("env", "NAME", "Variable.")},
};
static const maelys_cli_operand_t synopsis_pick_operands[] = {
    {MAELYS_CLI_OPERAND_CHOICE("SHELL", "Shell.", shells)},
};
static const maelys_cli_option_t synopsis_pick_options[] = {
    {MAELYS_CLI_SIZE("size", "BYTES", "Size.", 1u, 0u), .required = 1},
    {MAELYS_CLI_CHOICE("mode", "Mode.", synopsis_modes)},
    {MAELYS_CLI_STRING("tag", "TEXT", "Tag."), .repeatable = 1},
};
static const maelys_cli_option_t synopsis_quiet_options[] = {
    {MAELYS_CLI_FLAG("secret", "Secret."), .hidden = 1},
};
static const maelys_cli_operand_t synopsis_launch_operands[] = {
    {MAELYS_CLI_OPERAND_OPTIONAL("PROGRAM", "Program.")},
    {MAELYS_CLI_OPERAND_REST("ARG", "Argument.")},
};
static const maelys_cli_option_t synopsis_launch_options[] = {
    {MAELYS_CLI_STRING("name", "NAME", "Name.")},
    {MAELYS_CLI_STRING("cwd", "DIR", "Directory.")},
};
static const maelys_cli_command_t synopsis_commands[] = {
    {MAELYS_CLI_READ("alt", "alt", "Alternatives.", command_make),
     MAELYS_CLI_OPERANDS(synopsis_alt_operands), MAELYS_CLI_OPTIONS(synopsis_alt_options),
     .synopsis = "alt PROGRAM [ARG...] | alt -- PROGRAM [ARG...]"},
    {MAELYS_CLI_READ("pick", "pick", "Choices.", command_make),
     MAELYS_CLI_OPERANDS(synopsis_pick_operands), MAELYS_CLI_OPTIONS(synopsis_pick_options)},
    {MAELYS_CLI_READ("quiet", "quiet", "Only a hidden option.", command_make),
     MAELYS_CLI_OPTIONS(synopsis_quiet_options)},
    {MAELYS_CLI_READ("launch", "launch", "Options, then a program.", command_make),
     MAELYS_CLI_OPERANDS(synopsis_launch_operands), MAELYS_CLI_OPTIONS(synopsis_launch_options),
     .synopsis = "launch [--name NAME] [--cwd DIR] [-- PROGRAM [ARG...]]"},
    {MAELYS_CLI_READ("spawn", "spawn", "A program, no option.", command_make),
     MAELYS_CLI_OPERANDS(synopsis_launch_operands),
     .synopsis = "spawn [-- PROGRAM [ARG...]]"},
    {MAELYS_CLI_READ("wrap", "wrap", "Options in each alternative.", command_make),
     MAELYS_CLI_OPERANDS(synopsis_alt_operands), MAELYS_CLI_OPTIONS(synopsis_alt_options),
     .synopsis = "wrap [--env NAME] PROGRAM | wrap [--env NAME] -- PROGRAM [ARG...]"},
};
static const maelys_cli_app_t synopsis_app = {
    .program = "prog", .product = "Test Product", .version = "9.9.9",
    .commands = synopsis_commands, .command_count = MAELYS_CLI_COUNT(synopsis_commands),
};

static char *synopsis_run(const char *a, const char *b) {
    char *out = NULL, *err = NULL;
    size_t out_size = 0u, err_size = 0u;
    FILE *out_stream = open_memstream(&out, &out_size);
    FILE *err_stream = open_memstream(&err, &err_size);
    char *argv[] = {(char *)a, (char *)b, NULL};
    (void)maelys_cli_run(&synopsis_app, 2, argv, out_stream, err_stream);
    (void)fclose(out_stream);
    (void)fclose(err_stream);
    free(err);
    return out;
}

static int test_help_synopsis(void) {
    struct { const char *id, *usage, *help; } cases[] = {
        {"alt", "\"usage\":\"alt PROGRAM [ARG...] | alt -- PROGRAM [ARG...]\"",
         "USAGE\n  prog alt PROGRAM [ARG...] | alt [options] -- PROGRAM [ARG...]\n"},
        {"pick", "\"usage\":\"pick SHELL --size BYTES [--mode fast|safe] [--tag TEXT...]\"",
         "USAGE\n  prog pick SHELL --size BYTES [options]\n"},
        {"quiet", "\"usage\":\"quiet\"", "USAGE\n  prog quiet\n"},
        {"launch", "\"usage\":\"launch [--name NAME] [--cwd DIR] [-- PROGRAM [ARG...]]\"",
         "USAGE\n  prog launch [options] [-- PROGRAM [ARG...]]\n"},
        {"spawn", "\"usage\":\"spawn [-- PROGRAM [ARG...]]\"",
         "USAGE\n  prog spawn [-- PROGRAM [ARG...]]\n"},
        {"wrap", "\"usage\":\"wrap [--env NAME] PROGRAM | wrap [--env NAME] -- PROGRAM [ARG...]\"",
         "USAGE\n  prog wrap PROGRAM [options] | wrap [options] -- PROGRAM [ARG...]\n"},
    };
    for (size_t i = 0u; i < sizeof(cases) / sizeof(cases[0]); ++i) {
        char *help = synopsis_run("help", cases[i].id);
        CHECK(help && strstr(help, cases[i].help));
        free(help);
        /* describe keeps the whole usage. */
        char *argv[] = {(char *)"describe", (char *)cases[i].id, (char *)"--json",
                        (char *)"--compact", NULL};
        char *out = NULL, *err = NULL;
        size_t out_size = 0u, err_size = 0u;
        FILE *out_stream = open_memstream(&out, &out_size);
        FILE *err_stream = open_memstream(&err, &err_size);
        (void)maelys_cli_run(&synopsis_app, 4, argv, out_stream, err_stream);
        (void)fclose(out_stream);
        (void)fclose(err_stream);
        CHECK(out && strstr(out, cases[i].usage));
        free(out);
        free(err);
    }
    return 1;
}

/* The help palette: each role in the product's color on a terminal with
 * color, nothing anywhere else, and data.text never colored. */
static const maelys_cli_help_palette_t test_palette = {
    .heading = "1;34", .command = "36", .option = "33", .placeholder = "4", .example = "32",
};

static char *palette_run(const maelys_cli_app_t *palette_app, int argc, char **argv) {
    char *out = NULL, *err = NULL;
    size_t out_size = 0u, err_size = 0u;
    FILE *out_stream = open_memstream(&out, &out_size);
    FILE *err_stream = open_memstream(&err, &err_size);
    (void)maelys_cli_run(palette_app, argc, argv, out_stream, err_stream);
    (void)fclose(out_stream);
    (void)fclose(err_stream);
    free(err);
    return out;
}

static int test_help_palette(void) {
    maelys_cli_app_t colored = synopsis_app;
    colored.help_palette = &test_palette;
    char *forced = getenv("CLICOLOR_FORCE") ? strdup(getenv("CLICOLOR_FORCE")) : NULL;
    CHECK(setenv("CLICOLOR_FORCE", "1", 1) == 0);
    char *pick[] = {(char *)"help", (char *)"pick", NULL};
    char *out = palette_run(&colored, 2, pick);
    CHECK(out && strstr(out, "\033[1;34mUSAGE\033[0m\n") &&
        strstr(out, "\n  \033[33m--mode\033[0m \033[4mfast|safe\033[0m") &&
        strstr(out, "\n  \033[4mSHELL\033[0m"));
    free(out);
    char *general[] = {(char *)"help", NULL};
    out = palette_run(&colored, 1, general);
    CHECK(out && strstr(out, "\n  \033[36mpick\033[0m"));
    free(out);
    /* data.text is the plain rendering, whatever the terminal. */
    char *json[] = {(char *)"help", (char *)"pick", (char *)"--json", NULL};
    out = palette_run(&colored, 3, json);
    CHECK(out && strstr(out, "USAGE") && !strstr(out, "\\u001b") && !strchr(out, '\033'));
    free(out);
    /* --color never wins over everything. */
    char *never[] = {(char *)"help", (char *)"pick", (char *)"--color", (char *)"never", NULL};
    out = palette_run(&colored, 4, never);
    CHECK(out && strstr(out, "USAGE") && !strchr(out, '\033'));
    free(out);
    /* Without a palette: bold headings, nothing else. */
    out = palette_run(&synopsis_app, 2, pick);
    CHECK(out && strstr(out, "\033[1mUSAGE\033[0m") && !strstr(out, "\033[33m") && !strstr(out, "\033[4m"));
    free(out);
    if (forced) {
        (void)setenv("CLICOLOR_FORCE", forced, 1);
        free(forced);
    } else {
        (void)unsetenv("CLICOLOR_FORCE");
    }
    /* A color is SGR parameters; anything else could drive the terminal. */
    maelys_cli_help_palette_t hostile = {.option = "2J\033[H"};
    colored.help_palette = &hostile;
    maelys_cli_error_t error;
    CHECK(maelys_cli_catalog_validate(&colored, &error) != 0 &&
        !strcmp(error.code, MAELYS_CLI_CODE_UNEXPECTED) && strstr(error.message, "Help palette option"));
    return 1;
}

/* The line that names the commands this build cannot run never breaks a
 * name of several words: cx's `record stop` once read "record" at the end
 * of one line and "stop" at the start of the next. */
static const maelys_cli_command_t gone_commands[] = {
    {MAELYS_CLI_READ("record.start", "record start", "Start.", NULL), .unavailable = "absent"},
    {MAELYS_CLI_READ("record.stop", "record stop", "Stop.", NULL), .unavailable = "absent"},
    {MAELYS_CLI_READ("record.status", "record status", "Status.", NULL), .unavailable = "absent"},
    {MAELYS_CLI_READ("capture.screen", "capture screen", "Capture.", NULL), .unavailable = "absent"},
    {MAELYS_CLI_READ("bridge.relay", "bridge relay", "Relay.", NULL), .unavailable = "absent"},
    {MAELYS_CLI_READ("watch.inventory", "watch inventory", "Watch.", NULL), .unavailable = "absent"},
};
static const maelys_cli_app_t gone_app = {
    .program = "prog", .product = "Test Product", .version = "9.9.9",
    .commands = gone_commands, .command_count = MAELYS_CLI_COUNT(gone_commands),
};

static int test_help_names_unbroken(void) {
    char *general[] = {(char *)"help", NULL};
    char *out = palette_run(&gone_app, 1, general);

    CHECK(out && strstr(out, "\n  Not available in this build: record start, record stop,"));
    for (const char *line = out; line && *line;) {
        const char *end = strchr(line, '\n');
        size_t length = end ? (size_t)(end - line) : strlen(line);
        int broken = 0;
        for (size_t i = 0u; i < sizeof(gone_commands) / sizeof(gone_commands[0]); ++i) {
            const char *pattern = gone_commands[i].pattern;
            size_t first = strcspn(pattern, " ");
            broken |= length >= first + 1u && !strncmp(line + length - first, pattern, first) &&
                line[length - first - 1u] == ' ';
        }
        CHECK(!broken);
        line = end ? end + 1 : line + length;
    }
    free(out);
    return 1;
}

/* The detail of `error` (maelys_cli_fail_error_extended): issues and
 * extension members carried in JSON after code, message and hint, absent
 * from the text rendering, and a defect answered UNEXPECTED when the code,
 * an issue or a member breaks the rule. */
static const char *extended_issues;
static const char *extended_members;
static const char *extended_code;

static int command_fail_extended(maelys_cli_context_t *context) {
    maelys_cli_error_t error;
    maelys_cli_error_set(&error, extended_code, "Fix panes.conf.", "Unknown key 'colour'.");
    return maelys_cli_fail_error_extended(context, &error, extended_issues, extended_members);
}

static const maelys_cli_command_t extended_commands[] = {
    {MAELYS_CLI_READ("fail", "fail", "Fail with a domain cause.", command_fail_extended)},
};
static const maelys_cli_app_t extended_app = {
    .program = "prog", .product = "Test Product", .version = "9.9.9",
    .commands = extended_commands, .command_count = MAELYS_CLI_COUNT(extended_commands),
};

static char *extended_run(const char *format, int *code) {
    char *out = NULL, *err = NULL;
    size_t out_size = 0u, err_size = 0u;
    FILE *out_stream = open_memstream(&out, &out_size);
    FILE *err_stream = open_memstream(&err, &err_size);
    char *argv[] = {(char *)"fail", (char *)"--format", (char *)format, (char *)"--compact", NULL};
    *code = maelys_cli_run(&extended_app, 4, argv, out_stream, err_stream);
    (void)fclose(out_stream);
    (void)fclose(err_stream);
    free(out);
    return err;
}

static int test_fail_error_extended(void) {
    int code = 0;
    /* cx: a code of the contract, the domain cause in issues. */
    extended_code = MAELYS_CLI_CODE_VALIDATION_FAILED;
    extended_issues = "[ {\"code\": \"PANES_CONFIG\", \"path\": \"panes.conf:12\", "
        "\"message\": \"Unknown key 'colour'.\"} ]";
    extended_members = NULL;
    char *err = extended_run("json", &code);
    CHECK(code == 1 && err && strstr(err, "\"error\":{\"code\":\"VALIDATION_FAILED\","
        "\"message\":\"Unknown key 'colour'.\",\"hint\":\"Fix panes.conf.\",\"issues\":"
        "[{\"code\":\"PANES_CONFIG\",\"path\":\"panes.conf:12\",\"message\":\"Unknown key 'colour'.\"}]}"));
    free(err);
    err = extended_run("text", &code);
    CHECK(code == 1 && err && !strcmp(err, "prog: [VALIDATION_FAILED] Unknown key 'colour'.\n"
        "Hint: Fix panes.conf.\n"));
    free(err);
    /* A code of the product's own domain, machine detail in x- members, a
     * path as segments. */
    extended_code = "REVISION_CONFLICT";
    extended_issues = "[{\"code\":\"STALE\",\"message\":\"Read at 3.\",\"path\":[\"notes\",0,\"revision\"]}]";
    extended_members = "{ \"x-revision-seen\" : 3, \"x-revision-current\": 5 }";
    err = extended_run("json", &code);
    CHECK(code == 1 && err && strstr(err, "\"code\":\"REVISION_CONFLICT\"") &&
        strstr(err, "\"path\":[\"notes\",0,\"revision\"]}],\"x-revision-seen\":3,\"x-revision-current\":5}"));
    free(err);
    /* What the schema refuses is a defect, answered UNEXPECTED. */
    const char *const codes[] = {"revision_conflict", "1CODE", "CODE-X", "", NULL};
    extended_issues = NULL;
    extended_members = NULL;
    for (size_t i = 0u; codes[i]; ++i) {
        extended_code = codes[i];
        err = extended_run("json", &code);
        CHECK(code == 1 && err && strstr(err, "\"code\":\"UNEXPECTED\"") && strstr(err, "a code that is not"));
        free(err);
    }
    extended_code = MAELYS_CLI_CODE_VALIDATION_FAILED;
    const char *const issues[] = {"{}", "[1]", "[{\"message\":\"m\"}]", "[{\"code\":\"C\"}]",
        "[{\"code\":1,\"message\":\"m\"}]", "[{\"code\":\"C\",\"message\":\"m\",\"why\":\"w\"}]",
        "[{\"code\":\"C\",\"message\":\"m\",\"path\":[1.5]}]", "[{\"code\":\"C\",\"message\":\"m\",\"path\":{}}]",
        "[{\"code\":\"C\",\"message\":\"m\",\"path\":[true]}]", "[", NULL};
    for (size_t i = 0u; issues[i]; ++i) {
        extended_issues = issues[i];
        err = extended_run("json", &code);
        CHECK(code == 1 && err && strstr(err, "\"code\":\"UNEXPECTED\"") && strstr(err, "issue"));
        free(err);
    }
    extended_issues = NULL;
    const char *const members[] = {"{\"code\":\"X\"}", "{\"x-\":1}", "{\"x-Cx\":1}", "{\"x_cx\":1}",
                                   "{\"x-a\":1,\"x-a\":2}", "[1]", "{\"x-a\":", NULL};
    for (size_t i = 0u; members[i]; ++i) {
        extended_members = members[i];
        err = extended_run("json", &code);
        CHECK(code == 1 && err && strstr(err, "\"code\":\"UNEXPECTED\"") && strstr(err, "extension member"));
        free(err);
    }
    return 1;
}

static int test_help_and_version(void) {
    run_result_t result = run(0, NULL);
    CHECK(result.code == 0 && strstr(result.out, "COMMANDS") && !result.err[0]);
    /* The general help names a command by its pattern and its purpose; its
     * usage is in its own help and in its family's. */
    CHECK(strstr(result.out, "\n  thing make") && !strstr(result.out, "thing make ROOT NAME"));
    CHECK(strstr(result.out, "prog help COMMAND ") && strstr(result.out, "prog help FAMILY"));
    CHECK(!strstr(result.out, "badjson")); /* hidden */
    /* The product's commands first; the ones every program has are named on
     * one line after them, not described. */
    const char *own = strstr(result.out, "\n  thing make");
    const char *built_in = strstr(result.out, "\n  Also: help, version, describe, completion");
    CHECK(own && built_in && own < built_in);
    CHECK(!strstr(result.out, "\n  describe "));
    /* It fits eighty columns where it is not written to a terminal: no
     * description is pushed to the right of the longest usage. */
    CHECK(widest_line(result.out) <= 80u);
    /* The options every command takes are given whole: the general help is
     * where a human reads them. The contract an agent relies on is
     * describe's; one line points there, and the product's guidance to
     * agents is not on this screen. */
    CHECK(strstr(result.out, "\nGLOBAL OPTIONS\n  --format text|json|jsonl") &&
        strstr(result.out, "Exact alias of --format json"));
    CHECK(strstr(result.out, "\nAGENTS\n") && strstr(result.out, "describe --summary"));
    CHECK(!strstr(result.out, "AGENT CONTRACT") && !strstr(result.out, "Exit 0 is success") &&
        !strstr(result.out, "help conventions"));
    /* The product's guidance follows the width like the rest: each of its
     * lines is a paragraph wrapped at that line's indentation. 0.6.0 printed
     * it as written, so a paragraph on one line was one line of any length
     * -- 533 columns for one product -- and `maelys help` itself passed 80. */
    CHECK(strstr(result.out, "\nEXTRA GUIDANCE\n  A product writes each paragraph of its guidance on one line, however long that\n"
        "  line is, and the help wraps it to its width at the indentation it was given.\n"));
    CHECK(strstr(result.out, "given.\n\n    Deeper: a second paragraph, indented by four, is wrapped at four and never\n"
        "    brought back to the margin of the first one.\n"));
    release(&result);
    /* `conventions` is no topic: like any word the catalog does not have,
     * it is refused (agent-cli/v2, section 6). */
    result = RUNV("help", "conventions", "--json", "--compact");
    CHECK(result.code == 1 && strstr(result.err, "INVALID_COMMAND"));
    release(&result);
    /* An example is a line to copy: on one line, even past the width. 0.6.1
     * wrapped it without a mark, and each half ran as a command of its own. */
    result = RUNV("help", "long-example");
    CHECK(result.code == 0 && strstr(result.out,
        "\nEXAMPLES\n  prog long-example --first-quite-long-option one --second-quite-long-option two"
        " -- /usr/local/bin/agent --once\n      Longer than eighty columns, and whole.\n"));
    /* And a line a shell reads as declared: a word no shell interprets goes
     * bare, any other single-quoted, a quote and a backslash outside the
     * quotes. Printed raw, `$HOME` was the reader's home and `*.c` their
     * files. `describe` keeps the words themselves. */
    CHECK(strstr(result.out,
        "\n  prog long-example '--first-quite-long-option=$HOME' a=b:c,d/e.f-g_h@i%j+k "
        "'$HOME' '*.c' 'it'\\''s' 'a'\\\\'b' '=first' 'a;b' 'caf\xc3\xa9'\n"
        "      Words a shell would read otherwise.\n"));
    release(&result);
    result = RUNV("describe", "long-example", "--json", "--compact");
    CHECK(result.code == 0 && strstr(result.out, "\"$HOME\",\"*.c\",\"it's\",\"a\\\\b\",\"=first\""));
    release(&result);
    result = RUNV("help", "thing.make");
    CHECK(result.code == 0 && widest_line(result.out) <= 80u &&
        strstr(result.out, "USAGE\n  prog thing make ROOT NAME"));
    /* A usage breaks between its groups, never inside one. */
    CHECK(!strstr(result.out, "[--git\n") && !strstr(result.out, "[--level\n"));
    release(&result);
    /* A family: the commands under an identifier, with their usage and the
     * purpose below; `help FAMILY` and `FAMILY --help` say the same. */
    result = RUNV("help", "thing");
    CHECK(result.code == 0 && !result.err[0] && widest_line(result.out) <= 80u &&
        strstr(result.out, "prog thing - commands") &&
        strstr(result.out, "\n  thing make ROOT NAME") && strstr(result.out, "\n      Make."));
    char *by_identifier = result.out;
    result.out = NULL;
    release(&result);
    result = RUNV("thing", "--help");
    CHECK(result.code == 0 && strcmp(result.out, by_identifier) == 0);
    free(by_identifier);
    release(&result);
    result = RUNV("help", "thing", "--json", "--compact");
    CHECK(result.code == 0 && strstr(result.out, "\"command\":\"help\"") &&
        strstr(result.out, "\"commands\":[\"thing.make\"]"));
    release(&result);
    /* Without --help, words that name no command are still an error. */
    result = RUNV("thing");
    CHECK(result.code == 1 && !result.out[0] && strstr(result.err, "[INVALID_COMMAND]"));
    release(&result);
    result = RUNV("nope", "--help");
    CHECK(result.code == 1 && !result.out[0] && strstr(result.err, "[INVALID_COMMAND]"));
    release(&result);
    /* `FAMILY --help` is an invocation of `help`, and the rest of the line
     * is parsed as one. Reading only the family and --help answered the
     * whole help to each of these, and nothing to --format jsonl. */
    result = RUNV("thing", "--help", "--field", "commands");
    CHECK(result.code == 0 && strcmp(result.out, "thing.make\n") == 0);
    release(&result);
    result = RUNV("thing", "--help", "--bogus");
    CHECK(result.code == 1 && !result.out[0] &&
        strstr(result.err, "Option --bogus is not supported by 'help'"));
    release(&result);
    result = RUNV("thing", "--help", "--format", "xml");
    CHECK(result.code == 1 && !result.out[0] && strstr(result.err, "[VALIDATION_FAILED]"));
    release(&result);
    result = RUNV("thing", "--help", "extra");
    CHECK(result.code == 1 && !result.out[0] && strstr(result.err, "[INVALID_COMMAND]"));
    release(&result);
    result = RUNV("thing", "--help", "--format", "jsonl", "--compact");
    CHECK(result.code == 1 && !result.out[0] && strstr(result.err, "\"command\":\"help\"") &&
        strstr(result.err, "'help' does not produce records and cannot render jsonl."));
    release(&result);
    /* Wrapped by columns, not by bytes: an accented letter is one column
     * and a CJK one two. */
    {
        run_result_t wide = {0, NULL, NULL};
        size_t out_size = 0u;
        size_t err_size = 0u;
        FILE *out = open_memstream(&wide.out, &out_size);
        FILE *err = open_memstream(&wide.err, &err_size);
        wide.code = maelys_cli_run(&accented_app, 1, ARGV("help"), out, err);
        (void)fclose(out);
        (void)fclose(err);
        const char *entry = strstr(wide.out, "\n  wide ");
        CHECK(wide.code == 0 && entry);
        const char *end = strchr(entry + 1, '\n');
        size_t bytes = (size_t)(end - entry - 1);
        /* The label and its column take 8, the column being that of the
         * product's own commands; ten words of six columns and their nine
         * spaces take 69: 77 columns, in 117 bytes, each word being ten
         * bytes. Wrapped by bytes, six words would fit. */
        CHECK(bytes == 117u);
        /* The last line carries three CJK characters, six columns. */
        CHECK(strstr(wide.out, "\xe6\x97\xa5\xe6\x9c\xac\xe8\xaa\x9e.\n"));
        release(&wide);
    }
    result = RUNV("--help");
    CHECK(result.code == 0 && strstr(result.out, "USAGE"));
    release(&result);
    result = RUNV("thing", "make", "--help");
    CHECK(result.code == 0 && strstr(result.out, "--memory BYTES") && strstr(result.out, "It shows a plan; --apply applies it.") &&
        !strstr(result.out, "EFFECT") && !strstr(result.out, "OUTPUT"));
    CHECK(!strstr(result.out, "--legacy")); /* hidden option: absent from usage and help */
    release(&result);
    result = RUNV("help", "exec");
    CHECK(result.code == 0 && strstr(result.out, "Its output is the test-jsonl protocol"));
    release(&result);
    /* `COMMAND --help` answers as `help COMMAND_ID` does, envelope included:
     * `command` names help, whose data this is, and data.commands the
     * command asked about. 0.5.36 and earlier named the command itself over
     * data its output schema does not describe. */
    result = RUNV("thing", "make", "--help", "--json", "--compact");
    CHECK(result.code == 0 && strstr(result.out, "\"command\":\"help\",\"ok\":true") &&
        strstr(result.out, "\"commands\":[\"thing.make\"]"));
    char *asked_by_option = result.out;
    result.out = NULL;
    release(&result);
    result = RUNV("help", "thing.make", "--json", "--compact");
    CHECK(result.code == 0 && strcmp(result.out, asked_by_option) == 0);
    free(asked_by_option);
    release(&result);
    result = RUNV("version", "--help", "--json", "--compact");
    CHECK(result.code == 0 && strstr(result.out, "\"command\":\"help\"") &&
        strstr(result.out, "\"commands\":[\"version\"]") && !strstr(result.out, "\"product\""));
    release(&result);
    /* `X --help` is validated as an invocation of `help`: jsonl has no form
     * for a help, and the line is refused as `help X --format jsonl` is. It
     * rendered nothing and exited 0, the costliest answer in a pipe. A
     * records command asked for its help is no exception: the help is not
     * records. With --field, one member renders. */
    {
        run_result_t direct = RUNV("help", "thing.make", "--format", "jsonl");
        CHECK(direct.code == 1 && !direct.out[0] &&
            strstr(direct.err, "'help' does not produce records and cannot render jsonl."));
        result = RUNV("thing", "make", "--help", "--format", "jsonl");
        CHECK(result.code == 1 && !result.out[0] && strcmp(result.err, direct.err) == 0);
        release(&result);
        result = RUNV("records", "--help", "--format", "jsonl");
        CHECK(result.code == 1 && !result.out[0] && strcmp(result.err, direct.err) == 0);
        release(&result);
        release(&direct);
    }
    result = RUNV("thing", "make", "--help", "--format", "jsonl", "--field", "commands");
    CHECK(result.code == 0 && strcmp(result.out, "\"thing.make\"\n") == 0);
    release(&result);
    /* There is no short option (agent-cli/v2, section 8): before `--`, a
     * word that starts with a dash and does not stop there is refused at
     * its turn, in the name of the command; `-` alone and anything after
     * `--` are operands; and `-h`, which was `--help` as the first word,
     * names no command. Read as an operand, `thing make -f x` made `-f`. */
    result = RUNV("help", "-x", "--json", "--compact");
    CHECK(result.code == 1 && !result.out[0] && strstr(result.err, "\"command\":\"help\"") &&
        strstr(result.err, "\"code\":\"VALIDATION_FAILED\"") &&
        strstr(result.err, "Option -x is not supported: options are spelled --name."));
    release(&result);
    result = RUNV("help", "--bogus", "-x");
    CHECK(result.code == 1 && strstr(result.err, "--bogus"));       /* at its turn, after --bogus */
    release(&result);
    result = RUNV("-h");
    CHECK(result.code == 1 && !result.out[0] && strstr(result.err, "[INVALID_COMMAND]"));
    release(&result);
    result = RUNV("-x", "--help");
    CHECK(result.code == 1 && !result.out[0] && strstr(result.err, "[INVALID_COMMAND]"));
    release(&result);
    result = RUNV("thing", "-h");
    CHECK(result.code == 1 && !result.out[0] && strstr(result.err, "[INVALID_COMMAND]"));
    release(&result);
    result = RUNV("help", "--", "-x");
    CHECK(result.code == 1 && strstr(result.err, "Unknown command identifier or family: -x."));
    release(&result);
    /* Nothing runs under --help, whatever else the line carries. */
    mirror_runs = 0;
    result = RUNV("mirror", "--apply", "--source-oid", "abcd", "--target-oid", "ef01", "--help");
    CHECK(result.code == 0 && mirror_runs == 0 && strstr(result.out, "USAGE"));
    release(&result);
    result = RUNV("help", "nope");
    CHECK(result.code == 1 && !result.out[0] && strstr(result.err, "[INVALID_COMMAND]"));
    release(&result);
    result = RUNV("--version");
    CHECK(result.code == 0 && strcmp(result.out, "prog 9.9.9\n") == 0);
    release(&result);
    result = RUNV("version", "--json", "--compact");
    CHECK(result.code == 0 && strstr(result.out, "\"product\":\"Test Product\""));
    CHECK(strstr(result.out, "\"contract\":\"agent-cli/v2\"") && !result.err[0]);
    release(&result);
    return 1;
}

static int test_describe(void) {
    run_result_t result = RUNV("describe", "--format", "json", "--compact");
    CHECK(result.code == 0 && !result.err[0]);
    CHECK(strstr(result.out, "{\"schemaVersion\":2,\"contract\":\"agent-cli/v2\",\"command\":\"describe\",\"ok\":true,\"exitCode\":0,\"data\":{"));
    CHECK(strstr(result.out, "\"kind\":\"catalog\"") && strstr(result.out, "\"outputSchema\""));
    CHECK(strstr(result.out, "\"effect\":{\"plan\":\"preview\",\"apply\":\"apply\"}"));
    CHECK(strstr(result.out, "\"usage\":\"thing make ROOT NAME [--git FILE] [--level low|high]"));
    CHECK(strstr(result.out, "\"kind\":\"requires\",\"options\":[\"--strict\",\"--git\"]"));
    CHECK(strstr(result.out, "\"kind\":\"at-most-one\",\"options\":[\"--lenient\",\"--strict\"]"));
    CHECK(strstr(result.out, "\"invariants\""));
    CHECK(maelys_cli_json_validate(result.out, strlen(result.out) - 1u, NULL) == 0);
    release(&result);
    result = RUNV("describe", "--summary", "--json", "--compact");
    CHECK(result.code == 0 && strstr(result.out, "\"kind\":\"summary\"") && !strstr(result.out, "outputSchema"));
    CHECK(!strstr(result.out, "\"filter\""));
    release(&result);
    /* Filtered discovery: the namespace of a prefix, hidden included. */
    result = RUNV("describe", "--summary", "--prefix", "thing", "--json", "--compact");
    CHECK(result.code == 0 && strstr(result.out, "\"filter\":{\"kind\":\"command-prefix\",\"value\":\"thing\"}"));
    CHECK(strstr(result.out, "\"id\":\"thing.make\"") && !strstr(result.out, "\"id\":\"exec\""));
    release(&result);
    result = RUNV("describe", "--summary", "--prefix", "thing.make", "--json", "--compact");
    CHECK(result.code == 0 && strstr(result.out, "\"id\":\"thing.make\""));
    release(&result);
    result = RUNV("describe", "--summary", "--prefix", "thin", "--json", "--compact");
    CHECK(result.code == 1 && !result.out[0] && strstr(result.err, "\"code\":\"INVALID_COMMAND\""));
    release(&result);
    result = RUNV("describe", "--summary", "--prefix", "Thing.");
    CHECK(expect_failure(&result, "[VALIDATION_FAILED]", "Option --prefix expects a value matching"));
    result = RUNV("describe", "--prefix", "thing");
    CHECK(expect_failure(&result, "[VALIDATION_FAILED]", "--prefix requires --summary"));
    result = RUNV("describe", "thing.make", "--summary", "--prefix", "thing");
    CHECK(expect_failure(&result, "[VALIDATION_FAILED]", "--prefix conflicts with operand COMMAND_ID"));
    result = RUNV("describe", "describe", "--json", "--compact");
    CHECK(result.code == 0 && strstr(result.out, "\"long\":\"--prefix\"") && strstr(result.out, "\"conflictsWith\":[\"COMMAND_ID\"]"));
    /* An operand conflict stays in conflictsWith; input.constraints names options only (spec 2.3 kit). */
    CHECK(strstr(result.out, "\"conflictsWith\":[\"COMMAND_ID\"]"));
    CHECK(!strstr(result.out, "\"options\":[\"--prefix\",\"COMMAND_ID\"]"));
    CHECK(strstr(result.out, "\"pattern\":\"^[a-z]([a-z0-9.-]*[a-z0-9-])?$\""));
    release(&result);
    result = RUNV("describe", "thing.make", "--json", "--compact");
    CHECK(result.code == 0 && strstr(result.out, "\"kind\":\"command\""));
    CHECK(strstr(result.out, "\"outputSchema\":{\"type\":\"object\",\"required\":[\"mode\"]}"));
    /* Hidden option: listed with "hidden": true, absent from the synopsis; the
     * member is emitted only when true. */
    CHECK(strstr(result.out, "\"long\":\"--legacy\",\"required\":false,\"repeatable\":false,\"summary\":\"Legacy behavior; diagnostics.\",\"requires\":[],\"conflictsWith\":[],\"hidden\":true}"));
    CHECK(!strstr(result.out, "\"long\":\"--git\",\"required\":false,\"repeatable\":false,\"summary\":\"Git path.\",\"argument\":{\"name\":\"FILE\",\"type\":\"path\"},\"requires\":[],\"conflictsWith\":[],\"hidden\""));
    CHECK(!strstr(result.out, "[--legacy]"));
    CHECK(strstr(result.out, "\"choices\":[\"low\",\"high\"]") && strstr(result.out, "\"default\":\"low\""));
    CHECK(strstr(result.out, "\"minimum\":-10,\"maximum\":10"));
    /* An unsigned kind states a bound only when declared: a maximum of 0 is
     * unbounded and absent, not UINT64_MAX; a minimum of 0 is the floor. */
    CHECK(strstr(result.out, "\"argument\":{\"name\":\"BYTES\",\"type\":\"size\",\"minimum\":1}"));
    CHECK(strstr(result.out, "\"argument\":{\"name\":\"DURATION\",\"type\":\"duration\"}"));
    CHECK(!strstr(result.out, "18446744073709551615"));
    /* Two accepted lengths are the array the contract declares, not a second
     * member: this assertion used to pin `alternativeDigits`, which the
     * `argument` definition never allowed. */
    CHECK(strstr(result.out, "\"digits\":[4,8]"));
    CHECK(!strstr(result.out, "alternativeDigits"));
    CHECK(strstr(result.out, "\"type\":\"absolute-path\""));
    CHECK(strstr(result.out, "\"type\":\"digest\",\"algorithms\":[\"sha256\",\"sha1\"]"));
    CHECK(strstr(result.out, "[--digest ALGORITHM:HEX]"));
    release(&result);
    result = RUNV("describe", "exec", "--json", "--compact");
    CHECK(result.code == 0 && strstr(result.out, "\"outputMode\":\"protocol-stream\",\"protocol\":\"test-jsonl\""));
    release(&result);
    result = RUNV("describe", "nope", "--json", "--compact");
    CHECK(result.code == 1 && !result.out[0]);
    CHECK(strstr(result.err, "\"ok\":false") && strstr(result.err, "\"code\":\"INVALID_COMMAND\""));
    release(&result);
    result = RUNV("describe");
    CHECK(result.code == 0 && result.out[0] == '{' && strstr(result.out, "\n  \"kind\": \"catalog\""));
    release(&result);
    return 1;
}

static int test_parsing_success(void) {
    run_result_t result = RUNV("thing", "make", "/root", "name", "--memory", "2K",
        "--wait=1500ms", "--offset", "-3", "--level", "high", "--tag", "a",
        "--tag=b", "--git", "--literal", "--format", "json", "--compact");
    CHECK(result.code == 0 && !result.err[0]);
    CHECK(strcmp(result.out, "{\"schemaVersion\":2,\"contract\":\"agent-cli/v2\","
        "\"command\":\"thing.make\",\"ok\":true,\"exitCode\":0,\"data\":{\"mode\":\"plan\","
        "\"root\":\"/root\",\"git\":\"--literal\",\"tags\":2}}\n") == 0);
    CHECK(last_memory_present && last_memory == 2048u && last_wait == 1500u);
    CHECK(last_offset == -3 && last_level == 1u);
    release(&result);
    result = RUNV("thing", "make", "/root", "name", "--legacy", "--json", "--compact");
    CHECK(result.code == 0 && strstr(result.out, "\"ok\":true")); /* hidden option accepted */
    release(&result);
    result = RUNV("thing", "make", "/root", "name", "--oid", "0123abcd", "--json", "--compact");
    CHECK(result.code == 0 && !result.err[0]);
    release(&result);
    result = RUNV("thing", "make", "/root", "name", "--store", "/var/store",
        "--digest", "sha1:0123456789abcdef0123456789abcdef01234567");
    CHECK(result.code == 0 && last_digest_algorithm == 1u);
    CHECK(helper_lookup_result == -1 && helper_lookup_errno == ENOENT);
    release(&result);
    result = RUNV("thing", "make", "/root", "name", "--apply", "--strict", "--git", "/g");
    CHECK(result.code == 0 && strcmp(result.out, "made\n") == 0 && !last_memory_present);
    release(&result);
    result = RUNV("thing", "make", "/root", "name", "--apply=false", "--json=false");
    CHECK(result.code == 0 && strcmp(result.out, "made\n") == 0);
    release(&result);
    result = RUNV("thing", "make", "/root", "name", "--pretty=false", "--json");
    CHECK(result.code == 0 && result.out[0] == '{' && !strchr(result.out, ' '));
    release(&result);
    result = RUNV("thing", "make", "/root", "name", "--json");
    CHECK(result.code == 0 && strstr(result.out, "\n  \"data\": {\n    \"mode\": \"plan\""));
    release(&result);
    return 1;
}

static int expect_failure(run_result_t *result, const char *code, const char *fragment) {
    int ok = result->code == 1 && !result->out[0] && strstr(result->err, code) != NULL &&
        (!fragment || strstr(result->err, fragment) != NULL);
    if (!ok) (void)fprintf(stderr, "unexpected: code=%d out=[%s] err=[%s]\n",
        result->code, result->out, result->err);
    release(result);
    return ok;
}

static int test_parsing_failures(void) {
    run_result_t result = RUNV("things");
    CHECK(expect_failure(&result, "[INVALID_COMMAND]", "Unknown prog command: things"));
    result = RUNV("bad\033[2J\nline\233\330\234\342\200\216\342\200\217\342\200\256");
    CHECK(result.code == 1 && strstr(result.err,
        "bad\\x1b[2J\\nline\\x9b\\u061c\\u200e\\u200f\\u202e"));
    CHECK(strchr(result.err, '\033') == NULL && strchr(result.err, '\233') == NULL);
    release(&result);
    result = RUNV("thing", "make", "/root", "name", "--token", "x");
    CHECK(expect_failure(&result, "[VALIDATION_FAILED]", "--token is not supported"));
    result = RUNV("thing", "make", "/root", "name", "--dry-run");
    CHECK(expect_failure(&result, "[VALIDATION_FAILED]", "Add --apply only"));
    result = RUNV("thing", "make", "/root", "name", "--git", "/a", "--git", "/b");
    CHECK(expect_failure(&result, "[VALIDATION_FAILED]", "only once"));
    result = RUNV("thing", "make", "/root", "name", "--git");
    CHECK(expect_failure(&result, "[VALIDATION_FAILED]", "requires a value"));
    result = RUNV("thing", "make", "/root", "name", "--memory", "0");
    CHECK(expect_failure(&result, "[VALIDATION_FAILED]", "byte size between 1"));
    result = RUNV("thing", "make", "/root", "name", "--wait", "10");
    CHECK(expect_failure(&result, "[VALIDATION_FAILED]", "duration with a unit"));
    result = RUNV("thing", "make", "/root", "name", "--offset", "11");
    CHECK(expect_failure(&result, "[VALIDATION_FAILED]", "between -10 and 10"));
    result = RUNV("thing", "make", "/root", "name", "--oid", "abcde");
    CHECK(expect_failure(&result, "[VALIDATION_FAILED]", "expects 4 or 8 lowercase"));
    result = RUNV("thing", "make", "/root", "name", "--store", "relative/dir");
    CHECK(expect_failure(&result, "[VALIDATION_FAILED]", "expects an absolute path"));
    result = RUNV("thing", "make", "/root", "name", "--digest", "md5:abcd");
    CHECK(expect_failure(&result, "[VALIDATION_FAILED]", "sha256:64, sha1:40"));
    result = RUNV("thing", "make", "/root", "name", "--digest", "sha256:abcd");
    CHECK(expect_failure(&result, "[VALIDATION_FAILED]", "ALGORITHM:HEX"));
    result = RUNV("thing", "make", "/root", "name", "--level", "medium");
    CHECK(expect_failure(&result, "[VALIDATION_FAILED]", "one of: low, high"));
    result = RUNV("thing", "make", "/root", "name", "--apply=maybe");
    CHECK(expect_failure(&result, "[VALIDATION_FAILED]", "expects a boolean"));
    result = RUNV("thing", "make", "/root", "name", "--strict");
    CHECK(expect_failure(&result, "[VALIDATION_FAILED]", "--strict requires --git"));
    result = RUNV("thing", "make", "/root", "name", "--strict", "--git", "/g", "--lenient");
    CHECK(expect_failure(&result, "[VALIDATION_FAILED]", "--lenient conflicts with --strict"));
    result = RUNV("thing", "make", "/root");
    CHECK(expect_failure(&result, "[VALIDATION_FAILED]", "Operands do not match"));
    result = RUNV("thing", "make", "/root", "name", "extra");
    CHECK(expect_failure(&result, "[VALIDATION_FAILED]", "Operands do not match"));
    result = RUNV("thing", "make", "/root", "name", "--format", "xml");
    CHECK(expect_failure(&result, "[VALIDATION_FAILED]", "one of: text, json, jsonl"));
    result = RUNV("thing", "make", "/root", "name", "--format", "jsonl", "--compact");
    /* The requested jsonl rendering also selects the JSON error envelope. */
    CHECK(expect_failure(&result, "\"code\":\"VALIDATION_FAILED\"", "cannot render jsonl"));
    result = RUNV("exec", "cmd", "--json", "--compact");
    CHECK(expect_failure(&result, "\"code\":\"VALIDATION_FAILED\"", "stream command"));
    result = RUNV("thing", "make", "/root", "name", "--git=");
    CHECK(expect_failure(&result, "[VALIDATION_FAILED]", "non-empty value"));
    /* JSON error envelope on stderr even when parsing fails. */
    result = RUNV("thing", "make", "--format=json", "--compact");
    CHECK(result.code == 1 && !result.out[0]);
    CHECK(strstr(result.err, "{\"schemaVersion\":2,\"contract\":\"agent-cli/v2\",\"command\":\"thing.make\",\"ok\":false,\"exitCode\":1,\"error\":{\"code\":\"VALIDATION_FAILED\""));
    CHECK(strstr(result.err, "\"hint\":\"Use the synopsis"));
    release(&result);
    return 1;
}

static int test_stream_records_and_codes(void) {
    run_result_t result = RUNV("exec", "cmd", "--", "--not-an-option", "x");
    CHECK(result.code == 7 && strcmp(result.out, "3\n") == 0 && !result.err[0]);
    release(&result);
    result = RUNV("records", "--format", "jsonl");
    CHECK(result.code == 0 && strcmp(result.out, "{\"i\":0}\n{\"i\":1}\n") == 0 && !result.err[0]);
    release(&result);
    result = RUNV("records", "--json", "--compact");
    CHECK(result.code == 0 && strstr(result.out, "\"data\":{\"count\":2,\"records\":[{\"i\":0},{\"i\":1}]}"));
    release(&result);
    /* Text records into a pipe: the tabular form of spec 2.3 section 7, the
     * human line being reserved for a terminal. */
    result = RUNV("records");
    CHECK(result.code == 0 && strcmp(result.out, "0\n1\n") == 0 && !result.err[0]);
    release(&result);
    /* Trunk diagnostics: silent in JSON, stdout unchanged in text, never a
     * failure rendering; duplicates and invalid choices refused. */
    result = RUNV("version", "--verbose", "--progress", "always", "--json", "--compact");
    CHECK(result.code == 0 && !result.err[0] && strstr(result.out, "\"ok\":true"));
    release(&result);
    result = RUNV("version", "--verbose", "--progress", "always", "--pager", "always");
    CHECK(result.code == 0 && strcmp(result.out, "prog 9.9.9\n") == 0 && !strstr(result.err, "prog: ["));
    release(&result);
    result = RUNV("version", "--verbose=false", "--progress=never", "--pager=never");
    CHECK(result.code == 0 && strcmp(result.out, "prog 9.9.9\n") == 0 && !result.err[0]);
    release(&result);
    result = RUNV("version", "--verbose", "--verbose");
    CHECK(expect_failure(&result, "[VALIDATION_FAILED]", "may be supplied only once"));
    result = RUNV("version", "--pager=sometimes");
    CHECK(expect_failure(&result, "[VALIDATION_FAILED]", "Option --pager expects one of"));
    result = RUNV("exec", "hello", "--pager", "never");
    CHECK(expect_failure(&result, "[VALIDATION_FAILED]", "does not support CLI output rendering"));
    /* --progress and --verbose are not rendering options: a stream accepts them. */
    result = RUNV("exec", "--verbose", "--progress", "never", "hello");
    CHECK(result.code == 7 && strcmp(result.out, "1\n") == 0); /* the stream ran */
    release(&result);
    /* A declared pattern is enforced, in the ERE dialect. */
    result = RUNV("thing", "make", "/root", "name", "--label", "OK");
    CHECK(expect_failure(&result, "[VALIDATION_FAILED]", "Option --label expects a value matching ^[a-z]+$"));
    result = RUNV("thing", "make", "/root", "name", "--label", "ok", "--json", "--compact");
    CHECK(result.code == 0 && strstr(result.out, "\"ok\":true"));
    release(&result);
    /* The summary carries none of the catalog-wide members. */
    result = RUNV("describe", "--summary", "--json", "--compact");
    CHECK(result.code == 0 && !strstr(result.out, "globalOptions") && !strstr(result.out, "\"invariants\""));
    release(&result);
    result = RUNV("report", "--json", "--compact");
    CHECK(result.code == 2 && strstr(result.out, "\"ok\":true,\"exitCode\":2,\"data\":{\"valid\":false}"));
    CHECK(!result.err[0]);
    release(&result);
    result = RUNV("fail", "--json", "--compact");
    CHECK(result.code == 1 && !result.out[0]);
    CHECK(strstr(result.err, "\"error\":{\"code\":\"NOT_FOUND\",\"message\":\"Missing thing.\",\"hint\":\"Create it.\"}"));
    release(&result);
    result = RUNV("fail");
    CHECK(result.code == 1 && strcmp(result.err, "prog: [NOT_FOUND] Missing thing.\nHint: Create it.\n") == 0);
    release(&result);
    result = RUNV("delegating");
    CHECK(result.code == 0 && strcmp(result.out, "helper ok\n") == 0);
    release(&result);
    result = RUNV("delegating", "--fail");
    CHECK(result.code == 1 && !result.out[0] && strstr(result.err, "Helper failed."));
    release(&result);
    result = RUNV("silent");
    CHECK(result.code == 1 && strstr(result.err, "[UNEXPECTED]") && strstr(result.err, "without reporting"));
    release(&result);
    result = RUNV("badjson");
    CHECK(result.code == 1 && !result.out[0] && strstr(result.err, "invalid JSON data"));
    release(&result);
    result = RUNV("missing", "arg");
    CHECK(result.code == 1 && strstr(result.err, "[NOT_FOUND]") && strstr(result.err, "not installed"));
    release(&result);
    return 1;
}

/* --field NAME, spec 2.4: renders one top-level member of data instead of
 * the whole result, by the section 7 pipe rules extended to every shape. */
static int test_field(void) {
    /* Scalar. */
    run_result_t result = RUNV("describe", "--field", "program");
    CHECK(result.code == 0 && strcmp(result.out, "prog\n") == 0 && !result.err[0]);
    release(&result);
    result = RUNV("describe", "--field", "program", "--format", "jsonl");
    CHECK(result.code == 0 && strcmp(result.out, "\"prog\"\n") == 0);
    release(&result);
    /* Array of scalars. */
    result = RUNV("describe", "--field", "invariants");
    CHECK(result.code == 0 && strstr(result.out, "usage and agent discovery share one catalog\n"));
    release(&result);
    /* Array of objects: the same tab-separated rows as ordinary records. */
    result = RUNV("describe", "--field", "globalOptions");
    CHECK(result.code == 0 && strstr(result.out, "--format") && strstr(result.out, "\t"));
    release(&result);
    result = RUNV("describe", "--field", "globalOptions", "--format", "jsonl");
    CHECK(result.code == 0 && strstr(result.out, "\"long\":\"--format\""));
    release(&result);
    /* Object: one row, its members as columns. */
    result = RUNV("describe", "--field", "output");
    CHECK(result.code == 0 && strstr(result.out, "agent-cli/v2\t"));
    release(&result);
    /* Refused with --format json (data would not validate against its
     * declared outputSchema once filtered), the alias included; both
     * requested JSON rendering, so the refusal itself is JSON too. */
    result = RUNV("describe", "--field", "program", "--json", "--compact");
    CHECK(result.code == 1 && !result.out[0] &&
        strstr(result.err, "\"code\":\"VALIDATION_FAILED\"") &&
        strstr(result.err, "conflicts with --format json"));
    release(&result);
    result = RUNV("describe", "--field", "program", "--format", "json", "--compact");
    CHECK(result.code == 1 && !result.out[0] &&
        strstr(result.err, "\"code\":\"VALIDATION_FAILED\"") &&
        strstr(result.err, "conflicts with --format json"));
    release(&result);
    /* A name absent from data: found only once the command has run. A
     * jsonl failure still renders as a JSON envelope, as any failure does. */
    result = RUNV("describe", "--field", "no-such-member");
    CHECK(expect_failure(&result, "[VALIDATION_FAILED]", "names 'no-such-member'"));
    result = RUNV("describe", "--field", "no-such-member", "--format", "jsonl", "--compact");
    CHECK(result.code == 1 && !result.out[0] &&
        strstr(result.err, "\"code\":\"VALIDATION_FAILED\"") &&
        strstr(result.err, "names 'no-such-member'"));
    release(&result);
    /* A rendering option: refused by a stream, jsonl allowed with it on a
     * command that is not json-records, duplicates refused like any option. */
    result = RUNV("exec", "hello", "--field", "program");
    CHECK(expect_failure(&result, "[VALIDATION_FAILED]", "does not support CLI output rendering"));
    result = RUNV("describe", "--field", "program", "--field", "program");
    CHECK(expect_failure(&result, "[VALIDATION_FAILED]", "may be supplied only once"));
    /* On a json-records command: records equals the ordinary rendering,
     * count is its own scalar, and jsonl streams records the usual way. */
    result = RUNV("records", "--field", "records");
    CHECK(result.code == 0 && strcmp(result.out, "0\n1\n") == 0);
    release(&result);
    result = RUNV("records", "--field", "count");
    CHECK(result.code == 0 && strcmp(result.out, "2\n") == 0);
    release(&result);
    result = RUNV("records", "--field", "records", "--format", "jsonl");
    CHECK(result.code == 0 && strcmp(result.out, "{\"i\":0}\n{\"i\":1}\n") == 0);
    release(&result);
    return 1;
}

static int test_typed_operands_and_completion(void) {
    run_result_t result = RUNV("typed", "zsh", "7");
    CHECK(result.code == 0 && last_shell == 1u && last_count_present && last_count == 7u);
    release(&result);
    result = RUNV("typed", "bash");
    CHECK(result.code == 0 && last_shell == 0u && !last_count_present);
    release(&result);
    result = RUNV("typed", "fish");
    CHECK(expect_failure(&result, "[VALIDATION_FAILED]", "Operand SHELL expects one of: bash, zsh"));
    result = RUNV("typed", "bash", "10");
    CHECK(expect_failure(&result, "[VALIDATION_FAILED]", "Operand COUNT expects an unsigned integer between 1 and 9"));
    result = RUNV("describe", "typed", "--json", "--compact");
    CHECK(result.code == 0 && strstr(result.out, "\"name\":\"SHELL\",\"required\":true,\"variadic\":false,\"summary\":\"Shell.\",\"type\":\"choice\",\"choices\":[\"bash\",\"zsh\"]"));
    CHECK(strstr(result.out, "\"name\":\"COUNT\"") && strstr(result.out, "\"type\":\"unsigned\",\"minimum\":1,\"maximum\":9"));
    CHECK(!strstr(result.out, "globalOptions") && !strstr(result.out, "invariants"));
    release(&result);
    result = RUNV("describe", "--json", "--compact");
    CHECK(result.code == 0 && strstr(result.out, "globalOptions") && strstr(result.out, "invariants"));
    release(&result);

    result = RUNV("completion", "bash");
    CHECK(result.code == 0 && strstr(result.out, "complete -o filenames -F _prog_complete prog"));
    CHECK(strstr(result.out, "\"prog\" __complete --"));
    /* bash 3.2 joins the slice into one word once IFS is a newline: the
     * words are taken first. */
    const char *slice = strstr(result.out, "words=(\"${COMP_WORDS[@]:1:COMP_CWORD}\")");
    const char *separator = strstr(result.out, "local IFS=$'\\n'");
    CHECK(slice && separator && slice < separator);
    release(&result);
    result = RUNV("completion", "zsh");
    /* zsh reads ${words[@]:1:CURRENT-1} as the modifier `C`; an empty
     * answer is an empty array; the file loads sourced or from fpath. */
    CHECK(result.code == 0 && strstr(result.out, "\"${(@)words[2,CURRENT]}\""));
    CHECK(!strstr(result.out, ":1:CURRENT") && strstr(result.out, "candidates=(${(f)\"$("));
    CHECK(strstr(result.out, "if [[ ${funcstack[1]} == _prog ]]; then"));
    release(&result);
    result = RUNV("completion", "fish");
    CHECK(result.code == 0 && strstr(result.out, "$words[2..-1] \"$current\""));
    CHECK(strstr(result.out, "__fish_complete_path \"$current\""));
    release(&result);
    result = RUNV("completion", "fish", "--json", "--compact");
    CHECK(result.code == 0 && strstr(result.out, "\"shell\":\"fish\",\"script\":\"# fish completion"));
    release(&result);
    result = RUNV("completion", "powershell");
    CHECK(expect_failure(&result, "[VALIDATION_FAILED]", "Operand SHELL expects one of: bash, zsh, fish"));

    result = RUNV("__complete", "--", "t");
    CHECK(result.code == 0 && strcmp(result.out, "thing\ntyped\n") == 0);
    release(&result);
    result = RUNV("__complete", "--", "thing", "");
    CHECK(result.code == 0 && strcmp(result.out, "make\n") == 0);
    release(&result);
    result = RUNV("__complete", "--", "thing", "make", "/r", "n", "--le");
    CHECK(result.code == 0 && strcmp(result.out, "--level\n--lenient\n") == 0);
    release(&result);
    result = RUNV("__complete", "--", "thing", "make", "--level", "");
    CHECK(result.code == 0 && strcmp(result.out, "low\nhigh\n") == 0);
    release(&result);
    result = RUNV("__complete", "--", "thing", "make", "--level=h");
    CHECK(result.code == 0 && strcmp(result.out, "--level=high\n") == 0);
    release(&result);
    result = RUNV("__complete", "--", "thing", "make", "--digest", "");
    CHECK(result.code == 0 && strcmp(result.out, "sha256:\nsha1:\n") == 0);
    release(&result);
    result = RUNV("__complete", "--", "help", "th");
    CHECK(result.code == 0 && strcmp(result.out, "thing.make\n") == 0);
    release(&result);
    result = RUNV("__complete", "--", "describe", "");
    /* Neither a hidden nor an unavailable command is offered, as a pattern
     * word or as an identifier. */
    CHECK(result.code == 0 && strstr(result.out, "complete.candidates") == NULL &&
        strstr(result.out, "cloud\n") == NULL && strstr(result.out, "sealed\n") == NULL &&
        strstr(result.out, "thing.make\n") != NULL);
    release(&result);
    /* An operand declared without a kind is free text: no word, so the
     * shell offers files. Its kind reads as the flag's and is no boolean. */
    result = RUNV("__complete", "--", "thing", "make", "");
    CHECK(result.code == 0 && result.out[0] == '\0');
    release(&result);
    /* After a delegate's pattern the words are the delegate's: none when it
     * is not installed, in every format, and never a failure. */
    result = RUNV("__complete", "--", "missing", "");
    CHECK(result.code == 0 && result.out[0] == '\0' && result.err[0] == '\0');
    release(&result);
    result = RUNV("__complete", "--format", "json", "--compact", "--", "missing", "--");
    CHECK(result.code == 0 && result.err[0] == '\0' &&
        strstr(result.out, "\"ok\":true") && strstr(result.out, "\"count\":0,\"records\":[]"));
    release(&result);
    result = RUNV("__complete", "--", "clo");
    CHECK(result.code == 0 && result.out[0] == '\0'); /* unavailable: not offered */
    release(&result);
    result = RUNV("__complete", "--", "typed", "z");
    CHECK(result.code == 0 && strcmp(result.out, "zsh\n") == 0);
    release(&result);
    result = RUNV("__complete", "--", "thing", "make", "--git", "");
    CHECK(result.code == 0 && result.out[0] == '\0'); /* files: shell fallback */
    release(&result);
    result = RUNV("__complete", "--", "exec", "x", "--");
    CHECK(result.code == 0 && !strstr(result.out, "--format")); /* stream: no rendering flags */
    release(&result);
    /* Rendering options come before "--"; everything after is a word. */
    result = RUNV("__complete", "--format", "json", "--compact", "--", "thing", "make", "--");
    CHECK(result.code == 0 && strstr(result.out, "\"records\":[{\"word\":\"--git\"}"));
    release(&result);
    return 1;
}

static int test_groups_defaults_unavailable(void) {
    run_result_t result = RUNV("mirror");
    CHECK(result.code == 0 && strcmp(result.out, "high\n") == 0);
    CHECK(mirror_retries_delivered && mirror_retries == 2u && mirror_mode == 1u);
    release(&result);
    result = RUNV("mirror", "--retries", "4", "--mode", "low");
    CHECK(result.code == 0 && mirror_retries == 4u && mirror_mode == 0u);
    release(&result);
    /* A default declared from a library constant is delivered and described. */
    result = RUNV("describe", "mirror", "--json", "--compact");
    CHECK(result.code == 0 && strstr(result.out, "\"long\":\"--attempts\"") &&
        strstr(result.out, "\"default\":\"7\""));
    release(&result);
    result = RUNV("mirror", "--source-oid", "abcd");
    CHECK(expect_failure(&result, "[VALIDATION_FAILED]", "belongs to group 'preconditions' and requires --target-oid"));
    result = RUNV("mirror", "--apply");
    CHECK(expect_failure(&result, "[VALIDATION_FAILED]", "--apply requires --source-oid"));
    result = RUNV("mirror", "--apply", "--source-oid", "abcd", "--target-oid", "ef01");
    CHECK(result.code == 0);
    release(&result);
    result = RUNV("describe", "mirror", "--json", "--compact");
    CHECK(result.code == 0);
    /* No name on the entry (spec 2.5): its options are the whole rule, and
     * the name stays on each option's `group`. */
    CHECK(strstr(result.out, "\"kind\":\"all-or-none\",\"options\":[\"--source-oid\",\"--target-oid\"]"));
    CHECK(!strstr(result.out, "\"kind\":\"all-or-none\",\"group\""));
    CHECK(strstr(result.out, "\"long\":\"--apply\"") && strstr(result.out, "\"requires\":[\"--source-oid\",\"--target-oid\"]"));
    CHECK(strstr(result.out, "\"group\":\"preconditions\"}"));
    CHECK(strstr(result.out, "\"usage\":\"mirror [--attempts N] [--source-oid OID] [--target-oid OID] [--retries N] [--mode low|high] [--apply]\""));
    release(&result);
    /* Required options come first in the derived synopsis. */
    result = RUNV("describe", "thing.make", "--json", "--compact");
    CHECK(strstr(result.out, "\"usage\":\"thing make ROOT NAME [--git FILE]"));
    release(&result);
    result = RUNV("cloud");
    CHECK(result.code == 1 && strstr(result.err, "[UNSUPPORTED]") && strstr(result.err, "built without the Cloud agent"));
    release(&result);
    result = RUNV("describe", "cloud", "--json", "--compact");
    CHECK(result.code == 0 && strstr(result.out, "\"available\":false,\"unavailableReason\":\"built without the Cloud agent\""));
    release(&result);
    /* A command this build cannot run is named after the others, never
     * listed among them, and its own help says why. */
    result = RUNV("help");
    CHECK(strstr(result.out, "\n  Not available in this build: cloud") && !strstr(result.out, "Cloud sync."));
    release(&result);
    result = RUNV("help", "cloud");
    CHECK(result.code == 0 && strstr(result.out, "\nUNAVAILABLE IN THIS BUILD\n  built without the Cloud agent"));
    release(&result);
    /* The declared code answers instead of UNSUPPORTED, which would have
     * said absence where the cause is a refusal of trust. */
    result = RUNV("sealed");
    CHECK(result.code == 1 && strstr(result.err, "[ACCESS_DENIED]") &&
        strstr(result.err, "does not match its declared digest"));
    release(&result);
    result = RUNV("describe", "sealed", "--json", "--compact");
    CHECK(result.code == 0 &&
        strstr(result.out, "\"available\":false,\"unavailableReason\":\"the component"));
    release(&result);
    /* Where availability stands among the refusals (spec, section 8). The
     * line is judged first: an option the command does not have and an
     * operand too many are refused as such. Its help is given: asking how a
     * command is used does not need the build to run it. Then the build
     * says it cannot run it, before any refusal of a rendering: `sealed
     * --format jsonl` named a flag where the cause was the component. */
    result = RUNV("sealed", "--bogus");
    CHECK(result.code == 1 && strstr(result.err, "[VALIDATION_FAILED]"));
    release(&result);
    result = RUNV("sealed", "extra");
    CHECK(result.code == 1 && strstr(result.err, "[VALIDATION_FAILED]"));
    release(&result);
    result = RUNV("sealed", "--help");
    CHECK(result.code == 0 && strstr(result.out, "USAGE") && !result.err[0]);
    release(&result);
    result = RUNV("sealed", "--format", "jsonl", "--compact");
    CHECK(result.code == 1 && !result.out[0] && strstr(result.err, "\"code\":\"ACCESS_DENIED\""));
    release(&result);
    result = RUNV("sealed", "--format", "json", "--field", "x", "--compact");
    CHECK(result.code == 1 && !result.out[0] && strstr(result.err, "\"code\":\"ACCESS_DENIED\""));
    release(&result);
    result = RUNV("trusted", "--json", "--compact");
    CHECK(result.code == 0 && strstr(result.out, ",\"data\":{\"trusted\":true}}\n"));
    release(&result);
    result = RUNV("trusted", "--json");
    CHECK(result.code == 0 && strstr(result.out, "\n  \"data\": {\n    \"trusted\": true"));
    release(&result);
    result = RUNV("trusted-records", "--format", "jsonl");
    CHECK(result.code == 0 && strcmp(result.out, "{\"i\":0}\n{\"i\":1}\n") == 0);
    release(&result);
    result = RUNV("trusted-records", "--json", "--compact");
    CHECK(result.code == 0 && strstr(result.out, "\"data\":{\"count\":2,\"records\":[{\"i\":0},{\"i\":1}]}"));
    release(&result);
    /* A failure leaves stdout empty in every format (section 7): the jsonl
     * lines are held until the command succeeds. 0.5.35 and earlier wrote
     * each as it came, and a command that failed after two had answered
     * two lines and an error. */
    char *formats[] = {"jsonl", "json", "text"};
    for (size_t i = 0u; i < 3u; ++i) {
        result = RUNV("broken", "--format", formats[i]);
        CHECK(result.code == 1 && result.out[0] == '\0' &&
            strstr(result.err, "IO_FAILED") && strstr(result.err, "broke after two records"));
        release(&result);
    }
    result = RUNV("records", "--format", "jsonl");
    CHECK(result.code == 0 && strcmp(result.out, "{\"i\":0}\n{\"i\":1}\n") == 0);
    release(&result);
    return 1;
}

/* --expect binds --apply to the reviewed plan (spec 2.9, section 4). */
static int test_expect(void) {
    bound_state = 7;
    bound_writes = 0;
    run_result_t result = RUNV("bound", "--field", "fingerprint");
    CHECK(result.code == 0 && strncmp(result.out, "sha256:", 7u) == 0 &&
        strlen(result.out) == MAELYS_CLI_FINGERPRINT_SIZE);       /* 71 characters and a newline */
    char reviewed[MAELYS_CLI_FINGERPRINT_SIZE];
    memcpy(reviewed, result.out, MAELYS_CLI_FINGERPRINT_SIZE - 1u);
    reviewed[MAELYS_CLI_FINGERPRINT_SIZE - 1u] = '\0';
    release(&result);
    /* Two plans over the same state carry the same fingerprint. */
    result = RUNV("bound", "--field", "fingerprint");
    CHECK(result.code == 0 && strncmp(result.out, reviewed, strlen(reviewed)) == 0);
    release(&result);
    /* --expect belongs to --apply, and is a sha256 digest. */
    result = RUNV("bound", "--expect", reviewed);
    CHECK(expect_failure(&result, "[VALIDATION_FAILED]", "--expect requires --apply"));
    result = RUNV("bound", "--apply", "--expect", "md5:00");
    CHECK(result.code == 1 && bound_writes == 0 && strstr(result.err, "[VALIDATION_FAILED]"));
    release(&result);
    /* The state moves between the review and the application: refused
     * before anything is written, with the code that says nothing changed. */
    bound_state = 8;
    result = RUNV("bound", "--apply", "--expect", reviewed);
    CHECK(result.code == 1 && bound_writes == 0 && bound_state == 8 && result.out[0] == '\0' &&
        strstr(result.err, "[PRECONDITION_FAILED]") && strstr(result.err, "Plan again without --apply"));
    release(&result);
    /* The reviewed plan is still the one: applied, and the result carries
     * the fingerprint of the action performed. */
    bound_state = 7;
    result = RUNV("bound", "--apply", "--expect", reviewed, "--json", "--compact");
    CHECK(result.code == 0 && bound_writes == 1 && bound_state == 8 &&
        strstr(result.out, "\"mode\":\"apply\"") && strstr(result.out, reviewed));
    release(&result);
    /* A caller that never passes --expect is served as before. */
    result = RUNV("bound", "--apply");
    CHECK(result.code == 0 && bound_writes == 2);
    release(&result);
    /* A handler that answers without having checked is not believed. */
    result = RUNV("careless", "--apply", "--expect", reviewed);
    CHECK(result.code == 1 && result.out[0] == '\0' && strstr(result.err, "[UNEXPECTED]") &&
        strstr(result.err, "answered without checking --expect"));
    release(&result);
    result = RUNV("careless", "--apply");
    CHECK(result.code == 0);
    release(&result);
    result = RUNV("describe", "bound", "--json", "--compact");
    CHECK(result.code == 0 && strstr(result.out, "\"long\":\"--expect\"") &&
        strstr(result.out, "\"algorithms\":[\"sha256\"]") && strstr(result.out, "\"requires\":[\"--apply\"]"));
    release(&result);
    return 1;
}

static int test_environment_format(void) {
    CHECK(setenv("MAELYS_CLI_FORMAT", "json", 1) == 0);
    run_result_t result = RUNV("report");
    CHECK(result.code == 2 && strstr(result.out, "\"command\":\"report\",\"ok\":true") == NULL);
    CHECK(strstr(result.out, "\"ok\": true") != NULL); /* pretty JSON by default */
    release(&result);
    result = RUNV("exec", "cmd", "--", "x");
    CHECK(result.code == 7 && strcmp(result.out, "2\n") == 0); /* stream stdout untouched */
    release(&result);
    result = RUNV("thing", "make");
    CHECK(result.code == 1 && strstr(result.err, "\"code\": \"VALIDATION_FAILED\""));
    release(&result);
    result = RUNV("report", "--format", "text");
    CHECK(result.code == 2 && strcmp(result.out, "invalid\n") == 0);
    release(&result);
    /* The environment's format is a default: --compact selects none and
     * leaves it in force, where 0.5.35 answered text. */
    result = RUNV("report", "--compact");
    CHECK(result.code == 2 && strstr(result.out, "\"command\":\"report\",\"ok\":true"));
    release(&result);
    /* --field against the format the environment selected is a rendering
     * refusal like the explicit one, and comes before the command runs: a
     * transaction is not applied and then refused. */
    mirror_runs = 0;
    result = RUNV("mirror", "--apply", "--source-oid", "abcd", "--target-oid", "ef01", "--field", "mode");
    CHECK(result.code == 1 && mirror_runs == 0 && result.out[0] == '\0' &&
        strstr(result.err, "--field conflicts with --format json"));
    release(&result);
    result = RUNV("mirror", "--apply", "--source-oid", "abcd", "--target-oid", "ef01", "--field", "mode", "--compact");
    CHECK(result.code == 1 && mirror_runs == 0 &&
        strstr(result.err, "\"code\":\"VALIDATION_FAILED\""));
    release(&result);
    CHECK(unsetenv("MAELYS_CLI_FORMAT") == 0);
    /* A command that can write accepts for --field only a member its output
     * schema requires, and says so before it runs (spec 2.9, section 5).
     * `mirror` is a transaction whose schema requires none: no name is
     * accepted, with or without --apply. */
    result = RUNV("mirror", "--field", "mode");
    CHECK(result.code == 1 && mirror_runs == 0 && result.out[0] == '\0' &&
        strstr(result.err, "[VALIDATION_FAILED]") &&
        strstr(result.err, "its output schema requires no member"));
    release(&result);
    result = RUNV("mirror", "--apply", "--source-oid", "abcd", "--target-oid", "ef01", "--field", "mode");
    CHECK(result.code == 1 && mirror_runs == 0);
    release(&result);
    /* `thing make` requires "mode": that name is accepted and the command
     * runs; another is refused while nothing has run, where 0.5.35 ran the
     * command and then answered that data did not have it. */
    make_runs = 0;
    result = RUNV("thing", "make", "/root", "name", "--field", "mode");
    CHECK(result.code == 0 && make_runs == 1 && strcmp(result.out, "plan\n") == 0);
    release(&result);
    result = RUNV("thing", "make", "/root", "name", "--apply", "--field", "path");
    CHECK(result.code == 1 && make_runs == 1 && result.out[0] == '\0' &&
        strstr(result.err, "names 'path', which 'thing.make' does not always return"));
    release(&result);
    /* A read decides on data, as before: the refusal costs nothing there. */
    result = RUNV("describe", "--field", "no-such-member");
    CHECK(result.code == 1 && strstr(result.err, "which 'describe' does not have"));
    release(&result);
    maelys_cli_json_writer_t writer;
    maelys_cli_json_writer_init(&writer);
    CHECK(maelys_cli_json_begin_object(&writer) == 0);
    CHECK(maelys_cli_json_key_string(&writer, "x", NULL) != 0);
    CHECK(maelys_cli_json_finish(&writer) == NULL);
    return 1;
}

/* Runs one broken catalog through maelys_cli_run and returns 1 when it is
 * refused at startup with an [UNEXPECTED] naming `detail`. */
static int refused_at_startup(const maelys_cli_command_t *broken, const char *detail) {
    maelys_cli_app_t bad = app;
    bad.commands = broken;
    bad.command_count = 1u;
    char *out = NULL;
    char *err = NULL;
    size_t out_size = 0u;
    size_t err_size = 0u;
    FILE *out_stream = open_memstream(&out, &out_size);
    FILE *err_stream = open_memstream(&err, &err_size);
    int code = maelys_cli_run(&bad, 0, NULL, out_stream, err_stream);
    (void)fclose(out_stream);
    (void)fclose(err_stream);
    int refused = code == 1 && !out[0] && strstr(err, "[UNEXPECTED]") && strstr(err, detail);
    free(out);
    free(err);
    return refused;
}

static int test_operand_pattern(void) {
    /* describe states the operand's value as it states an argument's. */
    run_result_t result = RUNV("describe", "named", "--json", "--compact");
    CHECK(result.code == 0);
    CHECK(strstr(result.out, "\"name\":\"LABEL\",\"required\":true,\"variadic\":false,\"summary\":\"A matched label.\",\"type\":\"string\",\"pattern\":\"^[a-z][a-z0-9-]*$\""));
    CHECK(strstr(result.out, "\"name\":\"SUM\",\"required\":false,\"variadic\":false,\"summary\":\"A fixed-width hex sum.\",\"type\":\"hex\",\"digits\":8"));
    release(&result);
    /* The parser enforces it as it enforces an option's, in the operand's
     * own wording. */
    result = RUNV("named", "Label-1");
    CHECK(expect_failure(&result, "[VALIDATION_FAILED]", "Operand LABEL expects"));
    result = RUNV("named", "label-1");
    CHECK(result.code == 0);
    release(&result);
    result = RUNV("named", "label-1", "deadbeef");
    CHECK(result.code == 0);
    release(&result);
    result = RUNV("named", "label-1", "dead");
    CHECK(expect_failure(&result, "[VALIDATION_FAILED]", "Operand SUM expects"));
    /* Refused at startup as an option's would be: a pattern on a kind that
     * is not string or path, and a pattern outside the common subset. */
    maelys_cli_operand_t operands[2];
    memcpy(operands, named_operands, sizeof(operands));
    maelys_cli_command_t broken = commands[0];
    for (size_t i = 0u; i < MAELYS_CLI_COUNT(commands); ++i)
        if (!strcmp(commands[i].id, "named")) broken = commands[i];
    broken.operands = operands;
    operands[1].pattern = "^[0-9a-f]+$";
    CHECK(refused_at_startup(&broken, "operand SUM declares a pattern on a kind"));
    operands[1].pattern = NULL;
    operands[0].pattern = "^[a-z";
    CHECK(refused_at_startup(&broken, "operand LABEL declares a pattern outside the "
        "common subset of ECMA-262 and POSIX ERE: an unclosed bracket expression."));

    /* An unavailable code must be one of the stable codes, and needs a
     * reason: a catalog cannot invent a code an agent would read. */
    maelys_cli_command_t invented[] = {
        {MAELYS_CLI_READ("sealed", "sealed", "Sealed.", NULL),
         .unavailable = "refused", .unavailable_code = "DIGEST_MISMATCH"},
    };
    CHECK(refused_at_startup(invented, "is not one of the stable codes"));
    maelys_cli_command_t codeless[] = {
        {MAELYS_CLI_READ("sealed", "sealed", "Sealed.", command_report),
         .unavailable_code = MAELYS_CLI_CODE_ACCESS_DENIED},
    };
    CHECK(refused_at_startup(codeless, "names an unavailable code without an"));
    /* An identifier is segments that are not empty, separated by one dot,
     * the first starting with a letter; `unknown` is what an envelope names
     * when no command was resolved (agent-cli/v2, section 2). The grammar
     * let a final dot, two dots, an underscore and a leading digit through. */
    static const char *const refused_identifiers[] = {
        "note.", "note..write", ".note", "note_write", "1note", "-note", "Note", "unknown", ""};
    for (size_t i = 0u; i < sizeof(refused_identifiers) / sizeof(refused_identifiers[0]); ++i) {
        maelys_cli_command_t named[] = {
            {MAELYS_CLI_READ("placeholder", "named", "Named.", command_report)}};
        named[0].id = refused_identifiers[i];
        CHECK(refused_at_startup(named, "invalid identifier"));
    }
    /* preview, apply and commit exist in a transaction only (section 4). */
    static const maelys_cli_effect_t bare[] = {
        MAELYS_CLI_EFFECT_PREVIEW, MAELYS_CLI_EFFECT_APPLY, MAELYS_CLI_EFFECT_COMMIT};
    for (size_t i = 0u; i < sizeof(bare) / sizeof(bare[0]); ++i) {
        maelys_cli_command_t alone[] = {
            {MAELYS_CLI_READ("alone", "alone", "Alone.", command_report)}};
        alone[0].effect = bare[i];
        CHECK(refused_at_startup(alone, "outside a transaction"));
    }
    return 1;
}

static int test_constraints(void) {
    /* describe states the three rules after the derived entries, in the
     * contract's shape and without a name. */
    run_result_t result = RUNV("describe", "policy", "--json", "--compact");
    CHECK(result.code == 0);
    CHECK(strstr(result.out, "\"kind\":\"exactly-one\",\"options\":[\"--ro\",\"--rw\",\"--plan\"]"));
    CHECK(strstr(result.out, "\"kind\":\"at-most-one\",\"options\":[\"--trace\",\"--quiet\"]"));
    CHECK(strstr(result.out, "\"kind\":\"requires\",\"options\":[\"--verbose-trace\",\"--trace\",\"--plan\"]"));
    release(&result);

    /* exactly-one refuses zero as it refuses two; one passes. */
    result = RUNV("policy");
    CHECK(expect_failure(&result, "[VALIDATION_FAILED]",
        "Exactly one of --ro, --rw, --plan must be given."));
    result = RUNV("policy", "--ro", "--rw");
    CHECK(expect_failure(&result, "[VALIDATION_FAILED]",
        "Exactly one of --ro, --rw, --plan must be given."));
    result = RUNV("policy", "--rw");
    CHECK(result.code == 0);
    release(&result);
    /* at-most-one accepts one and none, refuses two. */
    result = RUNV("policy", "--ro", "--quiet");
    CHECK(result.code == 0);
    release(&result);
    result = RUNV("policy", "--ro", "--trace", "--quiet");
    CHECK(expect_failure(&result, "[VALIDATION_FAILED]",
        "At most one of --trace, --quiet may be given."));
    /* requires: the first option requires every other. */
    result = RUNV("policy", "--plan", "p", "--verbose-trace");
    CHECK(expect_failure(&result, "[VALIDATION_FAILED]",
        "--verbose-trace requires --trace."));
    result = RUNV("policy", "--plan", "p", "--verbose-trace", "--trace");
    CHECK(result.code == 0);
    release(&result);
    /* The stated rule is refused in the causal slot of the dependencies:
     * before a missing required option would be, after a bad value. */
    result = RUNV("policy", "--plan", "");
    CHECK(expect_failure(&result, "[VALIDATION_FAILED]", "--plan"));

    /* The catalog validation holds the declaration to one form per rule
     * and to the command's own options. */
    static const char *const one[] = {"ro", NULL};
    static const char *const stranger[] = {"ro", "elsewhere", NULL};
    static const char *const twice[] = {"ro", "ro", NULL};
    maelys_cli_constraint_t rule = {MAELYS_CLI_CONSTRAINT(
        MAELYS_CLI_CONSTRAINT_ALL_OR_NONE, policy_sources)};
    maelys_cli_command_t broken = commands[0];
    for (size_t i = 0u; i < MAELYS_CLI_COUNT(commands); ++i)
        if (!strcmp(commands[i].id, "policy")) broken = commands[i];
    broken.constraints = &rule;
    broken.constraint_count = 1u;
    CHECK(refused_at_startup(&broken, "declare .group on its options instead"));
    rule.kind = MAELYS_CLI_CONSTRAINT_EXACTLY_ONE;
    rule.options = one;
    CHECK(refused_at_startup(&broken, "fewer than two options"));
    rule.options = stranger;
    CHECK(refused_at_startup(&broken, "names unknown option --elsewhere"));
    rule.options = twice;
    CHECK(refused_at_startup(&broken, "names --ro twice"));
    /* A rule that names no option, its list NULL or empty, is refused like
     * a rule of one. */
    static const char *const none[] = {NULL};
    rule.kind = MAELYS_CLI_CONSTRAINT_REQUIRES;
    rule.options = NULL;
    CHECK(refused_at_startup(&broken, "fewer than two options"));
    rule.options = none;
    CHECK(refused_at_startup(&broken, "fewer than two options"));
    /* maelys_cli_parse() is public and does not presuppose the validation:
     * on a catalog nobody validated, such a rule requires nothing, and the
     * parser does not read through it. */
    maelys_cli_app_t unvalidated = app;
    unvalidated.commands = &broken;
    unvalidated.command_count = 1u;
    char policy_word[] = "policy";
    char rw_word[] = "--rw";
    char *line[] = {policy_word, rw_word};
    maelys_cli_invocation_t invocation;
    maelys_cli_error_t error;
    rule.options = NULL;
    CHECK(maelys_cli_parse(&unvalidated, 2, line, &invocation, &error) == 0 &&
        !strcmp(invocation.command->id, "policy"));
    rule.options = none;
    CHECK(maelys_cli_parse(&unvalidated, 2, line, &invocation, &error) == 0 &&
        !strcmp(invocation.command->id, "policy"));
    return 1;
}

/* The default command (agent-cli/v2, section 8): what a catalog may name,
 * and what a program then does with a line that names no command. The
 * behaviour on lines is held by c/tests/test_cli.sh on default_surface, in C
 * and in Python; here, what the catalog validation refuses, and the parts
 * no line shows. */
static const maelys_cli_option_t look_options[] = {
    {MAELYS_CLI_STRING("label", "TEXT", "Label.")},
    {MAELYS_CLI_UNSIGNED("count", "N", "Count.", 1u, 10u)},
};
static const maelys_cli_option_t plan_options[] = {MAELYS_CLI_APPLY_OPTION};
static const maelys_cli_command_t default_candidates[] = {
    {MAELYS_CLI_READ("look", "look", "Look.", command_report),
     MAELYS_CLI_OPTIONS(look_options)},
    {MAELYS_CLI_READ("look.closer", "look closer", "Look closer.", command_report)},
    {MAELYS_CLI_TRANSACTION("plan", "plan", "Plan.", command_make),
     MAELYS_CLI_OPTIONS(plan_options),
     MAELYS_CLI_SCHEMA("{\"type\":\"object\",\"required\":[\"mode\"]}")},
    {MAELYS_CLI_STREAM("pipe", "pipe", "Pipe.", command_exec)},
    {MAELYS_CLI_EXECUTE("act", "act", "Act.", command_report)},
    {MAELYS_CLI_EXTERNAL("helper", "helper", "Helper.", "maelys-test-helper")},
    {MAELYS_CLI_READ("quiet", "quiet", "Quiet.", command_report), .hidden = 1},
    {MAELYS_CLI_READ("gone", "gone", "Gone.", NULL), .unavailable = "not built"},
};

static int default_validates(const char *identifier, const char *detail) {
    maelys_cli_app_t declared = app;
    declared.commands = default_candidates;
    declared.command_count = MAELYS_CLI_COUNT(default_candidates);
    declared.default_command = identifier;
    maelys_cli_error_t error;
    memset(&error, 0, sizeof(error));
    int validated = maelys_cli_catalog_validate(&declared, &error);
    if (!detail) return validated == 0;
    return validated != 0 && !strcmp(error.code, MAELYS_CLI_CODE_UNEXPECTED) &&
        strstr(error.message, detail) != NULL;
}

static int test_default_command(void) {
    /* A read, a stream and a transaction may be the default. */
    CHECK(default_validates("look", NULL));
    CHECK(default_validates("look.closer", NULL));
    CHECK(default_validates("plan", NULL));
    CHECK(default_validates("pipe", NULL));
    /* Nothing else: the program refuses to run before it runs anything. */
    CHECK(default_validates("nope", "names no command of the catalog"));
    CHECK(default_validates("help", "names a command every program has"));
    CHECK(default_validates("describe", "names a command every program has"));
    CHECK(default_validates("complete.candidates", "names a command every program has"));
    CHECK(default_validates("gone", "names a command this build cannot run"));
    CHECK(default_validates("quiet", "names a hidden command"));
    CHECK(default_validates("helper", "names a delegate"));
    CHECK(default_validates("act", "no consent to an action"));
    /* Refused at startup, whatever the line: an empty one, as `--help`. */
    maelys_cli_app_t refused = app;
    refused.commands = default_candidates;
    refused.command_count = MAELYS_CLI_COUNT(default_candidates);
    refused.default_command = "act";
    char *out = NULL;
    char *err = NULL;
    size_t out_size = 0u;
    size_t err_size = 0u;
    FILE *out_stream = open_memstream(&out, &out_size);
    FILE *err_stream = open_memstream(&err, &err_size);
    char help_word[] = "--help";
    char *line[] = {help_word};
    int code = maelys_cli_run(&refused, 1, line, out_stream, err_stream);
    (void)fclose(out_stream);
    (void)fclose(err_stream);
    CHECK(code == 1 && !out[0] && strstr(err, "[UNEXPECTED]") &&
        strstr(err, "default_command 'act'"));
    free(out);
    free(err);
    /* The parser: the first word of the line, and it only. */
    maelys_cli_app_t declared = app;
    declared.commands = default_candidates;
    declared.command_count = MAELYS_CLI_COUNT(default_candidates);
    declared.default_command = "look";
    maelys_cli_invocation_t invocation;
    maelys_cli_error_t error;
    CHECK(maelys_cli_parse(&declared, 0, NULL, &invocation, &error) == 0 &&
        !strcmp(invocation.command->id, "look") && invocation.default_selected);
    char label[] = "--label";
    char value[] = "plan";
    char *with_value[] = {label, value};
    /* A command's name taken by an option as its value is that value. */
    CHECK(maelys_cli_parse(&declared, 2, with_value, &invocation, &error) == 0 &&
        !strcmp(invocation.command->id, "look") &&
        !strcmp(maelys_cli_invocation_option(&invocation, "label")->value, "plan"));
    char look[] = "look";
    char *named[] = {look, label, value};
    CHECK(maelys_cli_parse(&declared, 3, named, &invocation, &error) == 0 &&
        !strcmp(invocation.command->id, "look") && !invocation.default_selected);
    char json[] = "--json";
    char *second[] = {json, value};
    CHECK(maelys_cli_parse(&declared, 2, second, &invocation, &error) != 0 &&
        !strcmp(error.code, MAELYS_CLI_CODE_VALIDATION_FAILED) &&
        strstr(error.message, "the default command 'look'"));
    char closer[] = "closer";
    char *family[] = {look, closer};
    CHECK(maelys_cli_parse(&declared, 2, family, &invocation, &error) == 0 &&
        !strcmp(invocation.command->id, "look.closer"));
    char unknown[] = "nope";
    char *mistyped[] = {unknown};
    CHECK(maelys_cli_parse(&declared, 1, mistyped, &invocation, &error) != 0 &&
        !strcmp(error.code, MAELYS_CLI_CODE_INVALID_COMMAND));
    /* Without a default, nothing changes: a line of options names nothing. */
    CHECK(maelys_cli_parse(&app, 2, with_value, &invocation, &error) != 0 &&
        !strcmp(error.code, MAELYS_CLI_CODE_INVALID_COMMAND));
    return 1;
}

/* A limit of the implementation, not of the descriptor (agent-cli/v2
 * 2.23.0, section 8): its one issue carries a code of the library's own. */
static const maelys_cli_option_t tag_options[] = {
    {MAELYS_CLI_STRING("tag", "TEXT", "Tag."), .repeatable = 1},
};
static const maelys_cli_command_t tagged[] = {
    {MAELYS_CLI_READ("tag", "tag", "Tag.", command_report),
     MAELYS_CLI_OPTIONS(tag_options)},
};

static int test_option_limit(void) {
    maelys_cli_app_t limited = app;
    limited.commands = tagged;
    limited.command_count = 1u;
    char tag[] = "tag";
    char option[] = "--tag=x";
    char *line[MAELYS_CLI_MAX_OPTIONS + 2u];
    line[0] = tag;
    for (size_t i = 1u; i < MAELYS_CLI_MAX_OPTIONS + 2u; i++)
        line[i] = option;
    maelys_cli_invocation_t invocation;
    maelys_cli_error_t error;
    CHECK(maelys_cli_parse(&limited, (int)MAELYS_CLI_MAX_OPTIONS + 1, line,
        &invocation, &error) == 0);
    CHECK(maelys_cli_parse(&limited, (int)MAELYS_CLI_MAX_OPTIONS + 2, line,
        &invocation, &error) != 0 &&
        !strcmp(error.code, MAELYS_CLI_CODE_VALIDATION_FAILED) &&
        !strcmp(error.issue_code, "MAELYS_TOO_MANY_OPTIONS") &&
        !strcmp(error.issue_path, "options"));
    return 1;
}

static int test_invalid_catalog(void) {
    maelys_cli_command_t broken = commands[0];
    broken.id = "Broken Id";
    maelys_cli_app_t bad = app;
    bad.commands = &broken;
    bad.command_count = 1u;
    char *out = NULL;
    char *err = NULL;
    size_t out_size = 0u;
    size_t err_size = 0u;
    FILE *out_stream = open_memstream(&out, &out_size);
    FILE *err_stream = open_memstream(&err, &err_size);
    int code = maelys_cli_run(&bad, 0, NULL, out_stream, err_stream);
    (void)fclose(out_stream);
    (void)fclose(err_stream);
    CHECK(code == 1 && !out[0] && strstr(err, "[UNEXPECTED]") && strstr(err, "invalid identifier"));
    free(out);
    free(err);
    return 1;
}

/* ---- the language of human text ------------------------------------------- */

static int command_unknown_person(maelys_cli_context_t *context) {
    return maelys_cli_fail(context, MAELYS_CLI_CODE_NOT_FOUND, "Choose another name.",
        "Nobody is called %s here, among %zu people.", "xavier", (size_t)3);
}

static const maelys_cli_option_t greet_language_options[] = {
    {MAELYS_CLI_UNSIGNED("times", "N", "How many times.", 1, 5)},
    {MAELYS_CLI_FLAG("loud", "Shout it.")},
};
static const maelys_cli_command_t language_commands[] = {
    {MAELYS_CLI_READ("greet", "greet", "Greet someone.", command_unknown_person),
     MAELYS_CLI_OPTIONS(greet_language_options)},
    {MAELYS_CLI_READ("wave", "wave", "Wave at someone.", command_nothing)},
};
static const maelys_cli_translation_t language_fr[] = {
    {"Greets people.", "Salue les gens."},
    {"Greet someone.", "Salue quelqu'un."},
    {"How many times.", "Combien de fois."},
    {"Nobody is called %s here, among %zu people.", "Personne ne s'appelle %s ici, parmi %zu personnes."},
    {"Choose another name.", "Choisissez un autre nom."},
};
static const maelys_cli_language_t language_tables[] = {{"fr", language_fr, 5u}};
static const maelys_cli_app_t language_app = {
    .program = "prog", .product = "Test Product", .version = "9.9.9",
    .summary = "Greets people.", .commands = language_commands, .command_count = 2u,
    .languages = language_tables, .language_count = 1u,
};

static run_result_t run_app(const maelys_cli_app_t *with, int argc, char **argv) {
    run_result_t result = {0, NULL, NULL};
    size_t out_size = 0u, err_size = 0u;
    FILE *out = open_memstream(&result.out, &out_size);
    FILE *err = open_memstream(&result.err, &err_size);
    result.code = maelys_cli_run(with, argc, argv, out, err);
    (void)fclose(out);
    (void)fclose(err);
    return result;
}
#define RUN_IN(with, ...) run_app(with, COUNT(__VA_ARGS__), ARGV(__VA_ARGS__))

/* LC_ALL, LC_MESSAGES and LANG as a line would have them. */
static void locale_is(const char *lc_all, const char *lc_messages, const char *lang) {
    if (lc_all) (void)setenv("LC_ALL", lc_all, 1); else (void)unsetenv("LC_ALL");
    if (lc_messages) (void)setenv("LC_MESSAGES", lc_messages, 1); else (void)unsetenv("LC_MESSAGES");
    if (lang) (void)setenv("LANG", lang, 1); else (void)unsetenv("LANG");
}

/* What the help of a command says of values and of global options. An
 * operand that takes one of a few words names them: its label is its name,
 * so the words go in its text. So does an option that names its value; one
 * that names none spells them in its label, once. A stream owns stdout: its
 * help names the global options it takes and the six the parser refuses on
 * it. A delegate reads none, and its help says so; any other command is
 * sent to --format and the others. */
static const maelys_cli_operand_t help_pick_operands[] = {
    {MAELYS_CLI_OPERAND_CHOICE("SHELL", "Shell.", shells)},
    {MAELYS_CLI_OPERAND_OPTIONAL("NOTE", "Note.")},
};
/* Three hundred words: a list no fixed buffer of the help holds, to be read
 * whole in a label and in a sentence. */
#define WORDS_10(p) p "0", p "1", p "2", p "3", p "4", p "5", p "6", p "7", p "8", p "9"
#define WORDS_100(p) WORDS_10(p "0"), WORDS_10(p "1"), WORDS_10(p "2"), WORDS_10(p "3"), \
    WORDS_10(p "4"), WORDS_10(p "5"), WORDS_10(p "6"), WORDS_10(p "7"), WORDS_10(p "8"), \
    WORDS_10(p "9")
static const char *const many_words[] = {WORDS_100("a"), WORDS_100("b"), WORDS_100("c"), NULL};
static const maelys_cli_operand_t help_many_operands[] = {
    {MAELYS_CLI_OPERAND_CHOICE("WORD", "Word.", many_words)},
};
static const maelys_cli_option_t help_many_options[] = {
    {MAELYS_CLI_CHOICE("named", "Named.", many_words), .value_name = "KIND"},
    {MAELYS_CLI_CHOICE("bare", "Bare.", many_words)},
};
static const char *const both_requires[] = {"text", NULL};
static const maelys_cli_option_t help_pick_options[] = {
    {MAELYS_CLI_CHOICE("as", "Named.", shells), .value_name = "KIND", .default_text = "bash"},
    {MAELYS_CLI_CHOICE("bare", "Bare.", shells)},
    {MAELYS_CLI_STRING("text", "TEXT", "Text.")},
    /* What an option conflicts with is an option or an operand, and what it
     * requires may be several options. */
    {MAELYS_CLI_FLAG("solo", "Solo."), .conflicts_with = "NOTE"},
    {MAELYS_CLI_FLAG("both", "Both."), .depends_on = "solo", .depends_on_all = both_requires,
     .conflicts_with = "as"},
};
static const maelys_cli_command_t help_commands[] = {
    {MAELYS_CLI_READ("pick", "pick", "Choices.", command_make),
     MAELYS_CLI_OPERANDS(help_pick_operands), MAELYS_CLI_OPTIONS(help_pick_options)},
    {MAELYS_CLI_STREAM("pipe", "pipe", "Pipe.", command_exec)},
    {MAELYS_CLI_EXTERNAL("hand", "hand", "Hand over.", "prog-hand")},
    {MAELYS_CLI_READ("many", "many", "Many.", command_make),
     MAELYS_CLI_OPERANDS(help_many_operands), MAELYS_CLI_OPTIONS(help_many_options)},
};
static const maelys_cli_app_t help_app = {
    .program = "prog", .product = "Test Product", .version = "9.9.9",
    .commands = help_commands, .command_count = MAELYS_CLI_COUNT(help_commands),
    .languages = language_tables, .language_count = 1u,
};

static int test_help_values_and_streams(void) {
    static const char *const refused[] = {
        "--format", "--json", "--compact", "--pretty", "--pager", "--field"};
    run_result_t result;
    locale_is(NULL, NULL, "C");
    result = RUN_IN(&help_app, "help", "pick");
    CHECK(result.code == 0 &&
        strstr(result.out, "  SHELL  Shell. One of: bash, zsh.\n") &&
        strstr(result.out, "  NOTE   Note. Optional.\n") &&
        strstr(result.out, "  --as KIND        Named. One of: bash, zsh. Default: bash.\n") &&
        strstr(result.out, "  --bare bash|zsh  Bare.\n") &&
        strstr(result.out, "  --text TEXT      Text.\n") &&
        /* An operand is named as the usage writes it, an option with its
         * dashes; every option required is named, as describe lists them. */
        strstr(result.out, "  --solo           Solo. Conflicts with NOTE.\n") &&
        strstr(result.out, "  --both           Both. Requires --solo. Requires --text. "
            "Conflicts with --as.\n") &&
        !strstr(result.out, "--NOTE") &&
        strstr(result.out, "for --format, --json, --compact, --non-interactive"));
    release(&result);
    /* The named value takes what the sentence names, and nothing else. */
    result = RUN_IN(&help_app, "pick", "bash", "--as", "zsh");
    CHECK(result.code == 0);
    release(&result);
    result = RUN_IN(&help_app, "pick", "bash", "--as", "fish");
    CHECK(result.code == 1);
    release(&result);
    result = RUN_IN(&help_app, "help", "pipe");
    CHECK(result.code == 0 &&
        strstr(result.out, "GLOBAL OPTIONS\n  Run 'prog --help' for --non-interactive, --color, "
            "--progress, --verbose and\n  --lang. A stream owns stdout: --format, --json, "
            "--compact, --pretty, --pager\n  and --field are refused.\n"));
    release(&result);
    /* The six the help names are the six the parser refuses, each alone. */
    for (size_t i = 0u; i < sizeof(refused) / sizeof(refused[0]); ++i) {
        const char *value = !strcmp(refused[i], "--format") ? "json" :
            !strcmp(refused[i], "--pager") ? "never" : !strcmp(refused[i], "--field") ? "x" : NULL;
        char *argv[] = {(char *)"pipe", (char *)refused[i], (char *)value, NULL};
        result = run_app(&help_app, value ? 3 : 2, argv);
        CHECK(result.code == 1 && strstr(result.err, "'pipe' is a stream command "
                "and does not support CLI output rendering.") &&
            strstr(result.err, "Remove rendering flags; stdout is reserved for the declared "
                "protocol stream."));
        release(&result);
    }
    /* A stream is offered the global options it takes, and none of the six
     * it refuses; the value of one it takes is completed as anywhere. */
    result = RUN_IN(&help_app, "__complete", "--", "pipe", "--");
    CHECK(result.code == 0 && !strcmp(result.out,
        "--non-interactive\n--color\n--progress\n--verbose\n--lang\n--help\n"));
    release(&result);
    result = RUN_IN(&help_app, "__complete", "--", "pipe", "--f");
    CHECK(result.code == 0 && !*result.out);
    release(&result);
    result = RUN_IN(&help_app, "__complete", "--", "pipe", "--color", "");
    CHECK(result.code == 0 && !strcmp(result.out, "auto\nalways\nnever\n"));
    release(&result);
    result = RUN_IN(&help_app, "__complete", "--", "pick", "--f");
    CHECK(result.code == 0 && !strcmp(result.out, "--format\n--field\n"));
    release(&result);
    /* A list of choices is read whole, in a label and in a sentence: three
     * hundred words pass every buffer the help once wrote them in, and a
     * list cut short named some of them as if they were all. */
    result = RUN_IN(&help_app, "help", "many");
    {
        const char *label = result.out ? strstr(result.out, "  --bare a00|a01|") : NULL;
        const char *named = result.out ? strstr(result.out, "Named. One of: a00, a01,") : NULL;
        const char *operand = result.out ? strstr(result.out, "Word. One of: a00, a01,") : NULL;
        CHECK(result.code == 0 && label && named && operand &&
            strstr(label, "|b99|c00|") && strstr(label, "|c98|c99\n") &&
            strstr(named, "c99.\n") && strstr(operand, "c99.\n") &&
            strstr(operand, "b49,") && strstr(named, "b49,"));
    }
    release(&result);
    /* A delegate reads no global option: every word after its pattern is
     * the other program's, and its help sends nobody to --format. */
    result = RUN_IN(&help_app, "help", "hand");
    CHECK(result.code == 0 && !strstr(result.out, "A stream owns stdout") &&
        !strstr(result.out, "Run 'prog --help'") &&
        strstr(result.out, "GLOBAL OPTIONS\n  None is read: every word after 'prog hand' goes "
            "to the other program, --help\n  and --format included.\n"));
    release(&result);
    locale_is(NULL, NULL, "fr_FR.UTF-8");
    result = RUN_IN(&help_app, "help", "pick");
    CHECK(result.code == 0 && strstr(result.out, "  SHELL  Shell. Au choix : bash, zsh.\n") &&
        strstr(result.out, "Named. Au choix : bash, zsh.") &&
        strstr(result.out, "Solo. Incompatible avec NOTE.") &&
        strstr(result.out, "Exige --solo. Exige --text. Incompatible avec --as."));
    release(&result);
    result = RUN_IN(&help_app, "help", "hand");
    CHECK(result.code == 0 && strstr(result.out, "Aucune n'est lue") &&
        strstr(result.out, "'prog hand'"));
    release(&result);
    result = RUN_IN(&help_app, "help", "pipe");
    CHECK(result.code == 0 && strstr(result.out, "Un flux poss") &&
        strstr(result.out, "--pager") && strstr(result.out, "--field sont refus"));
    release(&result);
    locale_is(NULL, NULL, "C");
    return 1;
}

static int test_languages(void) {
    run_result_t result;
    /* LANG in French: the help, its headings, the framework's sentences and
     * the product's texts are French; a text the table leaves out stays
     * English, one by one. */
    locale_is(NULL, NULL, "fr_FR.UTF-8");
    result = RUN_IN(&language_app, "--help");
    CHECK(result.code == 0 && strstr(result.out, "UTILISATION") && strstr(result.out, "COMMANDES") &&
        strstr(result.out, "Salue les gens.") && strstr(result.out, "Salue quelqu'un.") &&
        strstr(result.out, "Wave at someone.") && strstr(result.out, "OPTIONS GLOBALES") &&
        strstr(result.out, "Aussi :") && !strstr(result.out, "USAGE"));
    release(&result);
    result = RUN_IN(&language_app, "greet", "--help");
    CHECK(result.code == 0 && strstr(result.out, "Combien de fois.") &&
        strstr(result.out, "Shout it.") && strstr(result.out, "Lancez 'prog --help'"));
    release(&result);
    /* A failure: the template translated, its arguments put back; the
     * framework's own refusal and hint translated too. */
    result = RUN_IN(&language_app, "greet");
    CHECK(result.code == 1 && strstr(result.err,
        "prog: [NOT_FOUND] Personne ne s'appelle xavier ici, parmi 3 personnes.") &&
        strstr(result.err, "\nConseil : Choisissez un autre nom.\n"));
    release(&result);
    result = RUN_IN(&language_app, "greet", "--times", "9");
    CHECK(expect_failure(&result, "[VALIDATION_FAILED]",
        "L'option --times attend un entier positif ou nul entre 1 et 5."));
    /* fr_CA finds fr (RFC 4647 Lookup); LC_ALL comes before LANG; C is
     * English; a language the product lacks is English; the first source
     * that is not empty decides, even for a language the product lacks. */
    locale_is(NULL, NULL, "fr_CA.UTF-8");
    result = RUN_IN(&language_app, "greet");
    CHECK(result.code == 1 && strstr(result.err, "Personne ne s'appelle"));
    release(&result);
    locale_is("C", NULL, "fr_FR.UTF-8");
    result = RUN_IN(&language_app, "greet");
    CHECK(result.code == 1 && strstr(result.err, "Nobody is called xavier here"));
    release(&result);
    locale_is(NULL, "de_DE.UTF-8", "fr_FR.UTF-8");
    result = RUN_IN(&language_app, "greet");
    CHECK(result.code == 1 && strstr(result.err, "Nobody is called xavier here"));
    release(&result);
    locale_is("", "", "fr_FR.UTF-8");
    result = RUN_IN(&language_app, "greet");
    CHECK(result.code == 1 && strstr(result.err, "Personne ne s'appelle"));
    release(&result);
    /* A product that declares no language is English, whatever the locale. */
    locale_is(NULL, NULL, "fr_FR.UTF-8");
    result = RUNV("--help");
    CHECK(result.code == 0 && strstr(result.out, "USAGE") && !strstr(result.out, "UTILISATION"));
    release(&result);
    /* What a machine reads never changes: the JSON of a failure, describe,
     * version and the commands of help are the same bytes in both
     * languages. The text of help is human text, in JSON too. */
    static const char *const lines[][4] = {
        {"greet", "--format", "json", NULL}, {"describe", "--format", "json", NULL},
        {"version", "--format", "json", NULL}, {"help", "--field", "commands", NULL},
        {"greet", "--times", "9", "--json"},
    };
    for (size_t i = 0u; i < sizeof(lines) / sizeof(lines[0]); ++i) {
        char *argv[4];
        int argc = 0;
        for (int w = 0; w < 4 && lines[i][w]; ++w) argv[argc++] = (char *)lines[i][w];
        locale_is(NULL, NULL, "fr_FR.UTF-8");
        run_result_t french = run_app(&language_app, argc, argv);
        locale_is(NULL, NULL, "C");
        run_result_t english = run_app(&language_app, argc, argv);
        /* describe carries the tables themselves, the same in both. */
        int same = french.code == english.code && !strcmp(french.out, english.out) &&
            !strcmp(french.err, english.err) &&
            (!strcmp(lines[i][0], "describe") || !strstr(french.out, "Salue")) &&
            !strstr(french.err, "Personne");
        if (!same) (void)fprintf(stderr, "differs: %s\n", lines[i][0]);
        release(&french);
        release(&english);
        CHECK(same);
    }
    /* help --json carries the text a person reads, plain, in the language. */
    locale_is(NULL, NULL, "fr_FR.UTF-8");
    result = RUN_IN(&language_app, "help", "--field", "text");
    CHECK(result.code == 0 && strstr(result.out, "UTILISATION") && !strchr(result.out, '\033'));
    release(&result);
    /* --lang decides alone, before MAELYS_CLI_LANG and the locale; a tag
     * the product has no language for is English; a malformed one fails
     * on the line and is ignored from the variable. */
    locale_is("C", NULL, NULL);
    result = RUN_IN(&language_app, "greet", "--lang", "FR-ca");
    CHECK(result.code == 1 && strstr(result.err, "Personne ne s'appelle"));
    release(&result);
    locale_is("fr_FR.UTF-8", NULL, NULL);
    result = RUN_IN(&language_app, "greet", "--lang", "zz");
    CHECK(result.code == 1 && strstr(result.err, "Nobody is called xavier here") &&
        strstr(result.err, "\nHint: Choose another name.\n"));
    release(&result);
    result = RUN_IN(&language_app, "version", "--lang", "en_US", "--json");
    CHECK(expect_failure(&result, "VALIDATION_FAILED", "--lang"));
    locale_is("C", NULL, NULL);
    (void)setenv("MAELYS_CLI_LANG", "fr", 1);
    result = RUN_IN(&language_app, "greet");
    CHECK(result.code == 1 && strstr(result.err, "Personne ne s'appelle"));
    release(&result);
    result = RUN_IN(&language_app, "greet", "--lang", "en");
    CHECK(result.code == 1 && strstr(result.err, "Nobody is called"));
    release(&result);
    (void)setenv("MAELYS_CLI_LANG", "fr_FR", 1);
    locale_is(NULL, NULL, "fr_FR.UTF-8");
    result = RUN_IN(&language_app, "greet");
    CHECK(result.code == 1 && strstr(result.err, "Nobody is called"));
    release(&result);
    (void)unsetenv("MAELYS_CLI_LANG");
    /* The catalog form carries the tables, the summary does not. */
    result = RUN_IN(&language_app, "describe", "--json", "--compact");
    CHECK(result.code == 0 && strstr(result.out,
        "\"x-maelys-translations\":{\"version\":1,\"canonical\":\"en\",\"languages\":{\"fr\":{\"Greets people.\":\"Salue les gens.\""));
    release(&result);
    result = RUN_IN(&language_app, "describe", "--summary", "--json", "--compact");
    CHECK(result.code == 0 && !strstr(result.out, "x-maelys-translations"));
    release(&result);
    result = RUNV("describe", "--json", "--compact");
    CHECK(result.code == 0 && !strstr(result.out, "x-maelys-translations"));
    release(&result);
    /* version names the canonical language. */
    result = RUN_IN(&language_app, "version", "--field", "lang");
    CHECK(result.code == 0 && !strcmp(result.out, "en\n"));
    release(&result);
    locale_is(NULL, NULL, NULL);
    return 1;
}

/* A product written in French: its canonical language, with an English
 * table. The framework's texts follow the language in force, French
 * without any table of the product's. */
static int command_personne(maelys_cli_context_t *context) {
    return maelys_cli_fail(context, MAELYS_CLI_CODE_NOT_FOUND, "Choisissez un autre nom.",
        "Personne ne s'appelle %s ici.", "xavier");
}
static const maelys_cli_option_t salue_options[] = {
    {MAELYS_CLI_UNSIGNED("fois", "N", "Combien de fois.", 1, 5)},
};
static const maelys_cli_command_t french_commands[] = {
    {MAELYS_CLI_READ("salue", "salue", "Saluer quelqu'un.", command_personne),
     MAELYS_CLI_OPTIONS(salue_options)},
    {MAELYS_CLI_READ("agite", "agite", "Agiter la main.", command_nothing)},
};
static const maelys_cli_translation_t french_to_english[] = {
    {"Salue les gens.", "Greets people."},
    {"Saluer quelqu'un.", "Greet someone."},
    {"Personne ne s'appelle %s ici.", "Nobody is called %s here."},
};
static const maelys_cli_language_t english_table[] = {{"en", french_to_english, 3u}};
static const maelys_cli_app_t french_app = {
    .program = "prog", .product = "Test Product", .version = "9.9.9",
    .summary = "Salue les gens.", .commands = french_commands, .command_count = 2u,
    .languages = english_table, .language_count = 1u, .canonical_language = "fr",
};

static int test_canonical_language(void) {
    run_result_t result;
    /* No locale, C, a language it lacks, or its own: French throughout. */
    static const char *const french_locales[] = {NULL, "C", "de_DE.UTF-8", "fr_CA.UTF-8"};
    for (size_t i = 0u; i < 4u; ++i) {
        locale_is(french_locales[i], NULL, NULL);
        result = RUN_IN(&french_app, "--help");
        int french = result.code == 0 && strstr(result.out, "UTILISATION") &&
            strstr(result.out, "Saluer quelqu'un.") && strstr(result.out, "OPTIONS GLOBALES") &&
            !strstr(result.out, "USAGE");
        if (!french) (void)fprintf(stderr, "locale %zu: %s\n", i, result.out);
        release(&result);
        CHECK(french);
    }
    locale_is("C", NULL, NULL);
    result = RUN_IN(&french_app, "salue");
    CHECK(result.code == 1 && strstr(result.err, "prog: [NOT_FOUND] Personne ne s'appelle xavier ici.\n") &&
        strstr(result.err, "\nConseil : Choisissez un autre nom.\n"));
    release(&result);
    result = RUN_IN(&french_app, "salue", "--fois", "9");
    CHECK(expect_failure(&result, "[VALIDATION_FAILED]",
        "L'option --fois attend un entier positif ou nul entre 1 et 5."));
    /* English is a translation: the table's texts, the framework's own,
     * and what the table leaves out as written. */
    result = RUN_IN(&french_app, "--help", "--lang", "en-GB");
    CHECK(result.code == 0 && strstr(result.out, "USAGE") && strstr(result.out, "Greet someone.") &&
        strstr(result.out, "Agiter la main.") && strstr(result.out, "GLOBAL OPTIONS"));
    release(&result);
    result = RUN_IN(&french_app, "salue", "--lang", "en");
    CHECK(result.code == 1 && strstr(result.err, "Nobody is called xavier here.") &&
        strstr(result.err, "\nHint: Choisissez un autre nom.\n"));
    release(&result);
    /* version names it, describe carries it, and neither changes. */
    result = RUN_IN(&french_app, "version", "--field", "lang");
    CHECK(result.code == 0 && !strcmp(result.out, "fr\n"));
    release(&result);
    run_result_t english = RUN_IN(&french_app, "describe", "--json", "--compact", "--lang", "en");
    result = RUN_IN(&french_app, "describe", "--json", "--compact");
    CHECK(result.code == 0 && !strcmp(result.out, english.out) &&
        strstr(result.out, "\"x-maelys-translations\":{\"version\":1,\"canonical\":\"fr\""));
    release(&english);
    release(&result);
    /* The envelope keeps the message as the product wrote it. */
    english = RUN_IN(&french_app, "salue", "--json", "--compact", "--lang", "en");
    result = RUN_IN(&french_app, "salue", "--json", "--compact");
    CHECK(!strcmp(result.err, english.err) && strstr(result.err, "Personne ne s'appelle xavier ici."));
    release(&english);
    release(&result);
    /* A table of the canonical language, and a malformed canonical tag,
     * are refused. */
    static const maelys_cli_language_t canadian[] = {{"fr-CA", french_to_english, 3u}};
    maelys_cli_app_t broken = french_app;
    broken.languages = canadian;
    result = RUN_IN(&broken, "agite");
    CHECK(expect_failure(&result, "[UNEXPECTED]", "is the canonical language fr, which has no table"));
    broken = french_app;
    broken.canonical_language = "fr_FR";
    result = RUN_IN(&broken, "agite");
    CHECK(expect_failure(&result, "[UNEXPECTED]", "canonical language 'fr_FR' is not a well-formed"));
    locale_is(NULL, NULL, NULL);
    return 1;
}

/* A table the catalog validation refuses at startup, naming the cause. */
static int test_invalid_languages(void) {
    static const maelys_cli_translation_t keeps[] = {{"Greet someone.", "Salue quelqu'un."}};
    static const maelys_cli_translation_t loses[] = {{"Nobody is called %s here.", "Personne ici."}};
    static const maelys_cli_translation_t swaps[] = {{"%s and %zu.", "%zu et %s."}};
    static const maelys_cli_translation_t controls[] = {{"Greet someone.", "Salue\tquelqu'un."}};
    static const maelys_cli_translation_t twice[] = {
        {"Greet someone.", "Salue quelqu'un."}, {"Greet someone.", "Salue."}};
    struct { maelys_cli_language_t language[2]; size_t count; const char *detail; } cases[] = {
        {{{"fr_FR", keeps, 1u}}, 1u, "is not a well-formed language tag"},
        {{{"en-GB", keeps, 1u}}, 1u, "is the canonical language en, which has no table"},
        {{{"fr", keeps, 1u}, {"FR", keeps, 1u}}, 2u, "is declared twice"},
        {{{"fr", NULL, 1u}}, 1u, "counts translations it does not declare"},
        {{{"fr", loses, 1u}}, 1u, "without its conversions, in order"},
        {{{"fr", swaps, 1u}}, 1u, "without its conversions, in order"},
        {{{"fr", controls, 1u}}, 1u, "holds a control character"},
        {{{"fr", twice, 2u}}, 1u, "translates 'Greet someone.' twice"},
        {{{"fr-FR-x-a", keeps, 1u}}, 1u, "is not a well-formed language tag"},
    };
    for (size_t i = 0u; i < sizeof(cases) / sizeof(cases[0]); ++i) {
        maelys_cli_app_t broken = language_app;
        broken.languages = cases[i].language;
        broken.language_count = cases[i].count;
        run_result_t result = RUN_IN(&broken, "greet");
        int refused = result.code == 1 && !result.out[0] && strstr(result.err, "[UNEXPECTED]") &&
            strstr(result.err, cases[i].detail);
        if (!refused) (void)fprintf(stderr, "case %zu: %s\n", i, result.err);
        release(&result);
        CHECK(refused);
    }
    return 1;
}

/* The user guide (docs/user-guide.md): what a product declares once, what
 * describe carries as x-maelys-guide, and what the catalog validation
 * refuses. */
static const maelys_cli_example_t guide_examples[] = {
    {MAELYS_CLI_EXAMPLE("pick bash", "Pick bash."), .key = "first"},
    {MAELYS_CLI_EXAMPLE("pick zsh --as zsh", "Pick zsh."), .key = "second"},
    {MAELYS_CLI_EXAMPLE("pick bash --text x", "No key.")},
};
static const maelys_cli_example_t guide_later_examples[] = {
    {MAELYS_CLI_EXAMPLE("later", "Later."), .key = "soon"},
};
static const maelys_cli_operand_t guide_operands[] = {
    {MAELYS_CLI_OPERAND_CHOICE("SHELL", "Shell.", shells)},
};
static const maelys_cli_option_t guide_options[] = {
    {MAELYS_CLI_CHOICE("as", "Named.", shells), .value_name = "KIND"},
    {MAELYS_CLI_STRING("text", "TEXT", "Text.")},
    {MAELYS_CLI_FLAG("quiet", "Quiet.")},
    {MAELYS_CLI_FLAG("trace", "Trace."), .hidden = 1},
};
static const maelys_cli_command_t guide_commands[] = {
    {MAELYS_CLI_READ("pick", "pick", "Choices.", command_make),
     MAELYS_CLI_OPERANDS(guide_operands), MAELYS_CLI_OPTIONS(guide_options),
     MAELYS_CLI_EXAMPLES(guide_examples)},
    {MAELYS_CLI_READ("secret", "secret", "Hidden.", command_nothing), .hidden = 1},
    {MAELYS_CLI_READ("later", "later", "Later.", NULL), .unavailable = "Not in this build.",
     MAELYS_CLI_EXAMPLES(guide_later_examples)},
};
static const char *const guide_description[] = {
    "Prog picks a shell. Run `prog pick <SHELL>`.", "A *pick* is a choice kept.", NULL};
static const maelys_cli_guide_step_t guide_start[] = {
    {MAELYS_CLI_GUIDE_STEP("Declare a shell."),
     .literal = {MAELYS_CLI_GUIDE_LITERAL_FILE("~/.config/prog/shells.conf", "ini",
         "[shell bash]\npath = /bin/bash\n")}},
    {MAELYS_CLI_GUIDE_STEP("Pick it."), .example = "pick#first",
     .result = "It prints `bash`."},
};
static const maelys_cli_guide_block_t guide_blocks[] = {
    {MAELYS_CLI_GUIDE_PARAGRAPH("Escaped: 2 \\* 3 \\< 7, and a \\` too.")},
    {MAELYS_CLI_GUIDE_DEFINITION("pick", "A choice kept.")},
    {MAELYS_CLI_GUIDE_KEYS("Ctrl+G o", "Opens the picker.")},
    {MAELYS_CLI_GUIDE_EXAMPLE("pick#second"), .result = "It prints `zsh`."},
    {MAELYS_CLI_GUIDE_INPUT("sh", "ssh host1.example\n")},
    {MAELYS_CLI_GUIDE_OUTPUT("bash\n")},
    {MAELYS_CLI_GUIDE_SEE_SECTION("more")},
    {MAELYS_CLI_GUIDE_SEE_COMMAND("later")},
};
static const maelys_cli_guide_block_t guide_more[] = {
    {MAELYS_CLI_GUIDE_PARAGRAPH("More.")},
};
static const maelys_cli_guide_section_t guide_sections[] = {
    {MAELYS_CLI_GUIDE_SECTION("picks", "Picks", guide_blocks)},
    {MAELYS_CLI_GUIDE_SECTION("more", "More", guide_more)},
};
static const char *const guide_usage[] = {"`--as` names the kind.", NULL};
static const char *const guide_group_options[] = {"as", "text", NULL};
static const maelys_cli_guide_group_t guide_groups[] = {
    {MAELYS_CLI_GUIDE_GROUP("Choose", guide_group_options)},
};
static const maelys_cli_guide_command_t guide_notes[] = {
    {MAELYS_CLI_GUIDE_COMMAND("pick"), .usage = guide_usage, MAELYS_CLI_GUIDE_GROUPS(guide_groups)},
};
static const maelys_cli_guide_t guide_whole = {
    .description = guide_description, MAELYS_CLI_GUIDE_START(guide_start),
    MAELYS_CLI_GUIDE_SECTIONS(guide_sections), MAELYS_CLI_GUIDE_COMMANDS(guide_notes),
};
static const maelys_cli_translation_t guide_fr[] = {
    {"Prog picks a shell. Run `prog pick <SHELL>`.", "Lancez `prog pick <SHELL>` : Prog choisit un shell."},
    {"A *pick* is a choice kept.", "Un *choix* est gardé."},
    {"It prints `bash`.", "Il affiche `bash`."},
};
static const maelys_cli_language_t guide_tables[] = {{"fr", guide_fr, 3u}};
static const maelys_cli_app_t guide_app = {
    .program = "prog", .product = "Test Product", .version = "9.9.9",
    .commands = guide_commands, .command_count = MAELYS_CLI_COUNT(guide_commands),
    .languages = guide_tables, .language_count = 1u, .user_guide = &guide_whole,
};

static int test_user_guide(void) {
    run_result_t result = RUN_IN(&guide_app, "describe", "--format", "json", "--compact");
    CHECK(result.code == 0 &&
        strstr(result.out, "\"x-maelys-guide\":{\"version\":1,\"description\":["
            "\"Prog picks a shell. Run `prog pick <SHELL>`.\",\"A *pick* is a choice kept.\"],"
            "\"start\":[{\"text\":\"Declare a shell.\",\"literal\":{\"role\":\"file\","
            "\"title\":\"~/.config/prog/shells.conf\",\"language\":\"ini\","
            "\"text\":\"[shell bash]\\npath = /bin/bash\\n\"}},"
            "{\"text\":\"Pick it.\",\"example\":\"pick#first\",\"result\":\"It prints `bash`.\"}],") &&
        strstr(result.out, "\"sections\":[{\"id\":\"picks\",\"title\":\"Picks\",\"blocks\":["
            "{\"kind\":\"paragraph\",\"text\":\"Escaped: 2 \\\\* 3 \\\\< 7, and a \\\\` too.\"},"
            "{\"kind\":\"definition\",\"term\":\"pick\",\"text\":\"A choice kept.\"},"
            "{\"kind\":\"keys\",\"keys\":\"Ctrl+G o\",\"text\":\"Opens the picker.\"},"
            "{\"kind\":\"example\",\"example\":\"pick#second\",\"result\":\"It prints `zsh`.\"},"
            "{\"kind\":\"literal\",\"role\":\"input\",\"language\":\"sh\","
            "\"text\":\"ssh host1.example\\n\"},"
            "{\"kind\":\"literal\",\"role\":\"output\",\"text\":\"bash\\n\"},"
            "{\"kind\":\"see\",\"section\":\"more\"},{\"kind\":\"see\",\"command\":\"later\"}]},"
            "{\"id\":\"more\",\"title\":\"More\",\"blocks\":[{\"kind\":\"paragraph\","
            "\"text\":\"More.\"}]}],") &&
        strstr(result.out, "\"commands\":[{\"command\":\"pick\",\"usage\":[\"`--as` names the "
            "kind.\"],\"groups\":[{\"title\":\"Choose\",\"options\":[\"--as\",\"--text\"]}]}]}") &&
        /* The key travels with its example; an example without one is as before. */
        strstr(result.out, "\"summary\":\"Pick bash.\",\"x-maelys-key\":\"first\"}") &&
        strstr(result.out, "\"summary\":\"No key.\"}"));
    release(&result);
    /* The catalog form alone carries the guide; the key goes where its example goes. */
    result = RUN_IN(&guide_app, "describe", "--summary", "--format", "json", "--compact");
    CHECK(result.code == 0 && !strstr(result.out, "x-maelys-guide") &&
        !strstr(result.out, "x-maelys-key"));
    release(&result);
    result = RUN_IN(&guide_app, "describe", "pick", "--format", "json", "--compact");
    CHECK(result.code == 0 && !strstr(result.out, "x-maelys-guide") &&
        strstr(result.out, "\"x-maelys-key\":\"second\""));
    release(&result);
    /* The same document whatever the language asked for. */
    {
        run_result_t english = RUN_IN(&guide_app, "describe", "--format", "json", "--compact");
        run_result_t french = RUN_IN(&guide_app, "describe", "--format", "json", "--compact",
            "--lang", "fr");
        CHECK(english.code == 0 && french.code == 0 && !strcmp(english.out, french.out));
        release(&english);
        release(&french);
    }
    /* No guide: nothing of it in describe. */
    {
        maelys_cli_app_t plain = guide_app;
        plain.user_guide = NULL;
        plain.commands = help_commands;
        plain.command_count = MAELYS_CLI_COUNT(help_commands);
        plain.languages = NULL;
        plain.language_count = 0u;
        result = RUN_IN(&plain, "describe", "--format", "json", "--compact");
        CHECK(result.code == 0 && !strstr(result.out, "x-maelys-guide") &&
            !strstr(result.out, "x-maelys-key"));
        release(&result);
    }
    return 1;
}

/* What the help shows of a guide: the paragraph that stands alone and the
 * steps in the help of the program, the usage and the options by group in
 * the help of a command. The same texts as python/tests/test_maelys_cli.py
 * and typescript/tests/guide.test.mjs expect. */
static int test_user_guide_help(void) {
    static const char *const description[] = {
        "Escaped: 2 \\* 3 \\< 7, and a \\` too; a term *pick*, a parameter <SHELL>, then `prog pick bash --as zsh`.",
        "Second.", NULL};
    static const maelys_cli_guide_step_t start[] = {
        {MAELYS_CLI_GUIDE_STEP("Later."), .example = "later#soon"},
        {MAELYS_CLI_GUIDE_STEP("See the output."),
         .literal = {MAELYS_CLI_GUIDE_LITERAL_OUTPUT("bash\n\nzsh\n")}, .result = "Two shells."},
        {MAELYS_CLI_GUIDE_STEP("Declare a shell."),
         .literal = {MAELYS_CLI_GUIDE_LITERAL_FILE("~/.config/prog/shells.conf", "ini",
             "[shell bash]\npath = /bin/bash\n")}},
        {MAELYS_CLI_GUIDE_STEP("Pick it."), .example = "pick#first", .result = "It prints `bash`."},
    };
    static const char *const usage[] = {"`--as` names the kind.", "A second paragraph.", NULL};
    static const char *const names[] = {"text", "as", NULL};
    static const maelys_cli_guide_group_t groups[] = {{MAELYS_CLI_GUIDE_GROUP("Choose", names)}};
    static const maelys_cli_guide_command_t notes[] = {
        {MAELYS_CLI_GUIDE_COMMAND("pick"), .usage = usage, MAELYS_CLI_GUIDE_GROUPS(groups)}};
    static const maelys_cli_guide_t guide = {
        .description = description, MAELYS_CLI_GUIDE_START(start), MAELYS_CLI_GUIDE_COMMANDS(notes)};
    maelys_cli_app_t guided = guide_app;
    guided.user_guide = &guide;
    locale_is(NULL, NULL, "C");
    run_result_t result = RUN_IN(&guided, "--help");
    /* A literal stays on one line, marks are taken away, an escaped
     * character is itself, and an example of a command this build cannot
     * run is followed by the reason. */
    CHECK(result.code == 0 && strstr(result.out, "\n\n"
            "Escaped: 2 * 3 < 7, and a ` too; a term pick, a parameter SHELL, then\n"
            "prog pick bash --as zsh.\n"
            "\n"
            "GETTING STARTED\n"
            "  1. Later.\n"
            "       prog later\n"
            "     Not available in this build: Not in this build.\n"
            "  2. See the output.\n"
            "       bash\n"
            "\n"
            "       zsh\n"
            "     Two shells.\n"
            "  3. Declare a shell.\n"
            "       ~/.config/prog/shells.conf\n"
            "         [shell bash]\n"
            "         path = /bin/bash\n"
            "  4. Pick it.\n"
            "       prog pick bash\n"
            "     It prints bash.\n"
            "\n"
            "USAGE\n"));
    release(&result);
    result = RUN_IN(&guided, "help", "pick");
    CHECK(result.code == 0 && strstr(result.out, "\nChoices.\n\n--as names the kind.\n\nA second paragraph.\n\nEXAMPLES\n") &&
        strstr(result.out, "\nOPTIONS\n  Choose\n    --text TEXT  Text.\n    --as KIND    Named. One of: bash, zsh.\n  Other options\n    --quiet      Quiet.\n\nGLOBAL OPTIONS\n"));
    release(&result);
    /* data.text is that text, and the same whatever the format. */
    result = RUN_IN(&guided, "help", "--format", "json", "--compact");
    CHECK(result.code == 0 && strstr(result.out, "\\nGETTING STARTED\\n  1. Later.\\n       prog later\\n"));
    release(&result);
    result = RUN_IN(&guided, "--help", "--lang", "fr");
    CHECK(result.code == 0 && strstr(result.out, "\nPREMIERS PAS\n  1. Later.\n") &&
        strstr(result.out, "     Indisponible dans cette compilation : Not in this build.\n"));
    release(&result);
    result = RUN_IN(&guided, "help", "pick", "--lang", "fr");
    CHECK(result.code == 0 && strstr(result.out, "\n  Autres options\n    --quiet      Quiet.\n"));
    release(&result);
    /* No guide: the help of before, to the byte. */
    {
        maelys_cli_app_t plain = guide_app;
        plain.user_guide = NULL;
        result = RUN_IN(&plain, "--help");
        CHECK(result.code == 0 && !strncmp(result.out, "prog 9.9.9\n\nUSAGE\n", 18u) &&
            !strstr(result.out, "GETTING STARTED"));
        release(&result);
        result = RUN_IN(&plain, "help", "pick");
        CHECK(result.code == 0 && strstr(result.out, "\nOPTIONS\n  --as KIND    Named. One of: bash, zsh.\n"
            "  --text TEXT  Text.\n  --quiet      Quiet.\n"));
        release(&result);
    }
    return 1;
}

/* A guide the catalog validation refuses, at startup, naming the member. */
static int test_invalid_user_guide(void) {
    static const char *const no_paragraph[] = {NULL};
    static const char *const open_literal[] = {"Run `prog pick.", NULL};
    static const char *const open_parameter[] = {"Run <SHELL now.", NULL};
    static const char *const open_term[] = {"A *pick is kept.", NULL};
    static const char *const nested[] = {"A *pick `bash`* is kept.", NULL};
    static const char *const empty_mark[] = {"A `` is kept.", NULL};
    static const char *const trailing[] = {"Ends badly\\", NULL};
    static const char *const control[] = {"A\ttab.", NULL};
    static const char *const empty_text[] = {"", NULL};
    static const char *const translated[] = {"Prog picks a shell. Run `prog pick <SHELL>`.", NULL};
    static const char *const fine[] = {"Fine.", NULL};
    static const maelys_cli_guide_step_t both[] = {
        {MAELYS_CLI_GUIDE_STEP("Both."), .example = "pick#first",
         .literal = {MAELYS_CLI_GUIDE_LITERAL_OUTPUT("bash\n")}}};
    static const maelys_cli_guide_step_t no_text[] = {{.example = "pick#first"}};
    static const maelys_cli_guide_step_t bad_reference[] = {
        {MAELYS_CLI_GUIDE_STEP("Pick."), .example = "pick"}};
    static const maelys_cli_guide_step_t unknown_command[] = {
        {MAELYS_CLI_GUIDE_STEP("Pick."), .example = "nope#first"}};
    static const maelys_cli_guide_step_t hidden_command[] = {
        {MAELYS_CLI_GUIDE_STEP("Pick."), .example = "secret#first"}};
    static const maelys_cli_guide_step_t unknown_key[] = {
        {MAELYS_CLI_GUIDE_STEP("Pick."), .example = "pick#third"}};
    static const maelys_cli_guide_step_t no_role[] = {
        {MAELYS_CLI_GUIDE_STEP("Pick."), .literal = {.text = "x\n"}}};
    static const maelys_cli_guide_step_t file_without_title[] = {
        {MAELYS_CLI_GUIDE_STEP("Pick."), .literal = {MAELYS_CLI_GUIDE_LITERAL_FILE(NULL, NULL, "x\n")}}};
    static const maelys_cli_guide_step_t titled_output[] = {
        {MAELYS_CLI_GUIDE_STEP("Pick."),
         .literal = {MAELYS_CLI_GUIDE_LITERAL_OUTPUT("x\n"), .title = "out"}}};
    static const maelys_cli_guide_step_t bad_language[] = {
        {MAELYS_CLI_GUIDE_STEP("Pick."), .literal = {MAELYS_CLI_GUIDE_LITERAL_INPUT("sh```", "x\n")}}};
    static const maelys_cli_guide_step_t literal_control[] = {
        {MAELYS_CLI_GUIDE_STEP("Pick."), .literal = {MAELYS_CLI_GUIDE_LITERAL_OUTPUT("a\tb\n")}}};
    static const maelys_cli_guide_block_t one[] = {{MAELYS_CLI_GUIDE_PARAGRAPH("One.")}};
    static const maelys_cli_guide_block_t no_kind[] = {{.text = "No kind."}};
    static const maelys_cli_guide_block_t lacks[] = {{MAELYS_CLI_GUIDE_DEFINITION("term", NULL)}};
    static const maelys_cli_guide_block_t extra[] = {
        {MAELYS_CLI_GUIDE_PARAGRAPH("One."), .term = "term"}};
    static const maelys_cli_guide_block_t see_both[] = {
        {MAELYS_CLI_GUIDE_SEE_SECTION("a"), .command = "pick"}};
    static const maelys_cli_guide_block_t see_none[] = {{.kind = MAELYS_CLI_GUIDE_BLOCK_SEE}};
    static const maelys_cli_guide_block_t see_unknown[] = {{MAELYS_CLI_GUIDE_SEE_SECTION("nowhere")}};
    static const maelys_cli_guide_block_t see_hidden[] = {{MAELYS_CLI_GUIDE_SEE_COMMAND("secret")}};
    static const maelys_cli_guide_block_t see_undeclared[] = {{MAELYS_CLI_GUIDE_SEE_COMMAND("nope")}};
    static const maelys_cli_guide_section_t bad_id[] = {{MAELYS_CLI_GUIDE_SECTION("Picks", "T", one)}};
    static const maelys_cli_guide_section_t twice[] = {
        {MAELYS_CLI_GUIDE_SECTION("a", "T", one)}, {MAELYS_CLI_GUIDE_SECTION("a", "U", one)}};
    static const maelys_cli_guide_section_t no_title[] = {{MAELYS_CLI_GUIDE_SECTION("a", "", one)}};
    static const maelys_cli_guide_section_t no_block[] = {{.id = "a", .title = "T"}};
#define SECTION_OF(blocks_) {{MAELYS_CLI_GUIDE_SECTION("a", "T", blocks_)}}
    static const maelys_cli_guide_section_t with_no_kind[] = SECTION_OF(no_kind);
    static const maelys_cli_guide_section_t with_lacks[] = SECTION_OF(lacks);
    static const maelys_cli_guide_section_t with_extra[] = SECTION_OF(extra);
    static const maelys_cli_guide_section_t with_see_both[] = SECTION_OF(see_both);
    static const maelys_cli_guide_section_t with_see_none[] = SECTION_OF(see_none);
    static const maelys_cli_guide_section_t with_see_unknown[] = SECTION_OF(see_unknown);
    static const maelys_cli_guide_section_t with_see_hidden[] = SECTION_OF(see_hidden);
    static const maelys_cli_guide_section_t with_see_undeclared[] = SECTION_OF(see_undeclared);
#undef SECTION_OF
    static const char *const no_option[] = {NULL};
    static const char *const unknown_option[] = {"nope", NULL};
    static const char *const hidden_option[] = {"trace", NULL};
    static const char *const repeated_option[] = {"as", "as", NULL};
    static const char *const first_group[] = {"as", NULL};
    static const maelys_cli_guide_group_t group_empty[] = {{MAELYS_CLI_GUIDE_GROUP("G", no_option)}};
    static const maelys_cli_guide_group_t group_unknown[] = {{MAELYS_CLI_GUIDE_GROUP("G", unknown_option)}};
    static const maelys_cli_guide_group_t group_hidden[] = {{MAELYS_CLI_GUIDE_GROUP("G", hidden_option)}};
    static const maelys_cli_guide_group_t group_repeated[] = {{MAELYS_CLI_GUIDE_GROUP("G", repeated_option)}};
    static const maelys_cli_guide_group_t group_untitled[] = {{MAELYS_CLI_GUIDE_GROUP("", first_group)}};
    static const maelys_cli_guide_group_t group_two[] = {
        {MAELYS_CLI_GUIDE_GROUP("G", first_group)}, {MAELYS_CLI_GUIDE_GROUP("H", first_group)}};
#define NOTES_OF(groups_) {{MAELYS_CLI_GUIDE_COMMAND("pick"), MAELYS_CLI_GUIDE_GROUPS(groups_)}}
    static const maelys_cli_guide_command_t notes_empty[] = NOTES_OF(group_empty);
    static const maelys_cli_guide_command_t notes_unknown[] = NOTES_OF(group_unknown);
    static const maelys_cli_guide_command_t notes_hidden[] = NOTES_OF(group_hidden);
    static const maelys_cli_guide_command_t notes_repeated[] = NOTES_OF(group_repeated);
    static const maelys_cli_guide_command_t notes_untitled[] = NOTES_OF(group_untitled);
    static const maelys_cli_guide_command_t notes_two[] = NOTES_OF(group_two);
#undef NOTES_OF
    static const maelys_cli_guide_command_t notes_nothing[] = {{MAELYS_CLI_GUIDE_COMMAND("pick")}};
    static const maelys_cli_guide_command_t notes_undeclared[] = {
        {MAELYS_CLI_GUIDE_COMMAND("nope"), .usage = fine}};
    static const maelys_cli_guide_command_t notes_secret[] = {
        {MAELYS_CLI_GUIDE_COMMAND("secret"), .usage = fine}};
    static const maelys_cli_guide_command_t notes_twice[] = {
        {MAELYS_CLI_GUIDE_COMMAND("pick"), .usage = fine},
        {MAELYS_CLI_GUIDE_COMMAND("pick"), .usage = fine}};
    static const maelys_cli_guide_command_t notes_bad_usage[] = {
        {MAELYS_CLI_GUIDE_COMMAND("pick"), .usage = open_literal}};
    static const maelys_cli_translation_t loses_literal[] = {
        {"Prog picks a shell. Run `prog pick <SHELL>`.", "Prog choisit un shell. Lancez `prog <SHELL>`."}};
    static const maelys_cli_translation_t loses_parameter[] = {
        {"Prog picks a shell. Run `prog pick <SHELL>`.", "Prog choisit un shell."}};
    static const maelys_cli_translation_t breaks_marks[] = {
        {"Prog picks a shell. Run `prog pick <SHELL>`.", "Lancez `prog pick <SHELL>."}};
    static const maelys_cli_language_t table_loses_literal[] = {{"fr", loses_literal, 1u}};
    static const maelys_cli_language_t table_loses_parameter[] = {{"fr", loses_parameter, 1u}};
    static const maelys_cli_language_t table_breaks_marks[] = {{"fr", breaks_marks, 1u}};
    struct {
        maelys_cli_guide_t guide;
        const maelys_cli_language_t *languages;
        const char *detail;
    } cases[] = {
        {{0}, NULL, "guide is empty"},
        {{.description = no_paragraph}, NULL, "guide is empty"},
        {{.description = open_literal}, NULL, "description[0] opens a literal with a backtick that does not close"},
        {{.description = open_parameter}, NULL, "description[0] opens a parameter with '<' that does not close"},
        {{.description = open_term}, NULL, "description[0] opens a term with '*' that does not close"},
        {{.description = nested}, NULL, "description[0] holds a mark inside a mark"},
        {{.description = empty_mark}, NULL, "description[0] holds an empty mark"},
        {{.description = trailing}, NULL, "description[0] ends with a backslash"},
        {{.description = control}, NULL, "description[0] is empty or holds a control character"},
        {{.description = empty_text}, NULL, "description[0] is empty or holds a control character"},
        {{.start = both, .start_count = 1u}, NULL, "start[0] shows an example and a literal"},
        {{.start = no_text, .start_count = 1u}, NULL, "start[0].text is empty"},
        {{.start = bad_reference, .start_count = 1u}, NULL, "start[0].example 'pick' is not COMMAND_ID#KEY"},
        {{.start = unknown_command, .start_count = 1u}, NULL, "'nope#first' names a command the catalog does not declare"},
        {{.start = hidden_command, .start_count = 1u}, NULL, "'secret#first' names a hidden command"},
        {{.start = unknown_key, .start_count = 1u}, NULL, "'pick#third' names a key its command gives to no example"},
        {{.start = no_role, .start_count = 1u}, NULL, "start[0].literal has no role"},
        {{.start = file_without_title, .start_count = 1u}, NULL, "is a file without the path that is its title"},
        {{.start = titled_output, .start_count = 1u}, NULL, "has a title, which a file alone takes"},
        {{.start = bad_language, .start_count = 1u}, NULL, "has a language that is not [a-z][a-z0-9+-]*"},
        {{.start = literal_control, .start_count = 1u}, NULL, "has a text that is empty or holds a control character"},
        {{.start = NULL, .start_count = 1u}, NULL, "counts entries it does not declare"},
        {{.sections = bad_id, .section_count = 1u}, NULL, "sections[0] has an id that is not [a-z][a-z0-9-]*"},
        {{.sections = twice, .section_count = 2u}, NULL, "sections[a] is declared twice"},
        {{.sections = no_title, .section_count = 1u}, NULL, "sections[a].title is empty"},
        {{.sections = no_block, .section_count = 1u}, NULL, "sections[a] has no block"},
        {{.sections = with_no_kind, .section_count = 1u}, NULL, "sections[a].blocks[0] has no kind"},
        {{.sections = with_lacks, .section_count = 1u}, NULL, "blocks[0] lacks a member its kind requires"},
        {{.sections = with_extra, .section_count = 1u}, NULL, "blocks[0] has a member its kind does not take"},
        {{.sections = with_see_both, .section_count = 1u}, NULL, "points to a section or to a command, one of the two"},
        {{.sections = with_see_none, .section_count = 1u}, NULL, "points to a section or to a command, one of the two"},
        {{.sections = with_see_unknown, .section_count = 1u}, NULL, "points to the section 'nowhere', which the guide does not declare"},
        {{.sections = with_see_hidden, .section_count = 1u}, NULL, "points to the command 'secret', which is hidden"},
        {{.sections = with_see_undeclared, .section_count = 1u}, NULL, "points to the command 'nope', which the catalog does not declare"},
        {{.commands = notes_nothing, .command_count = 1u}, NULL, "commands[pick] says nothing"},
        {{.commands = notes_undeclared, .command_count = 1u}, NULL, "names the command 'nope', which the catalog does not declare"},
        {{.commands = notes_secret, .command_count = 1u}, NULL, "names the command 'secret', which is hidden"},
        {{.commands = notes_twice, .command_count = 2u}, NULL, "commands[pick] is declared twice"},
        {{.commands = notes_bad_usage, .command_count = 1u}, NULL, "commands[pick].usage[0] opens a literal"},
        {{.commands = notes_empty, .command_count = 1u}, NULL, "commands[pick].groups[0] names no option"},
        {{.commands = notes_unknown, .command_count = 1u}, NULL, "names the option --nope, which the command does not declare"},
        {{.commands = notes_hidden, .command_count = 1u}, NULL, "names the option --trace, which is hidden"},
        {{.commands = notes_repeated, .command_count = 1u}, NULL, "names the option --as, which a group already holds"},
        {{.commands = notes_two, .command_count = 1u}, NULL, "commands[pick].groups[1] names the option --as, which a group already holds"},
        {{.commands = notes_untitled, .command_count = 1u}, NULL, "commands[pick].groups[0].title is empty"},
        {{.description = translated}, table_loses_literal, "without the literals and the parameters of its source"},
        {{.description = translated}, table_loses_parameter, "without the literals and the parameters of its source"},
        {{.description = translated}, table_breaks_marks, "translates the guide text description[0] into one that opens a literal"},
    };
    for (size_t i = 0u; i < sizeof(cases) / sizeof(cases[0]); ++i) {
        maelys_cli_app_t broken = guide_app;
        broken.user_guide = &cases[i].guide;
        broken.languages = cases[i].languages;
        broken.language_count = cases[i].languages ? 1u : 0u;
        run_result_t result = RUN_IN(&broken, "pick", "bash");
        int refused = result.code == 1 && !result.out[0] && strstr(result.err, "[UNEXPECTED]") &&
            strstr(result.err, cases[i].detail);
        if (!refused) (void)fprintf(stderr, "case %zu (%s): %s\n", i, cases[i].detail, result.err);
        release(&result);
        CHECK(refused);
    }
    /* A key of an example is a name, once in its command. */
    {
        static const maelys_cli_example_t bad_key[] = {
            {MAELYS_CLI_EXAMPLE("pick bash", "Pick bash."), .key = "First"}};
        static const maelys_cli_example_t same_key[] = {
            {MAELYS_CLI_EXAMPLE("pick bash", "Pick bash."), .key = "one"},
            {MAELYS_CLI_EXAMPLE("pick zsh", "Pick zsh."), .key = "one"}};
        struct { const maelys_cli_example_t *examples; size_t count; const char *detail; } keys[] = {
            {bad_key, 1u, "has an example whose key 'First' is not [a-z][a-z0-9-]*"},
            {same_key, 2u, "has two examples with the key 'one'"},
        };
        for (size_t i = 0u; i < sizeof(keys) / sizeof(keys[0]); ++i) {
            maelys_cli_command_t keyed[1] = {guide_commands[0]};
            keyed[0].examples = keys[i].examples;
            keyed[0].example_count = keys[i].count;
            maelys_cli_app_t broken = guide_app;
            broken.user_guide = NULL;
            broken.commands = keyed;
            broken.command_count = 1u;
            run_result_t result = RUN_IN(&broken, "pick", "bash");
            int refused = result.code == 1 && strstr(result.err, keys[i].detail);
            if (!refused) (void)fprintf(stderr, "key case %zu: %s\n", i, result.err);
            release(&result);
            CHECK(refused);
        }
    }
    return 1;
}

static int test_callable_parent_completion(void) {
    static const char *const modes[] = {"summaries", "all", NULL};
    static const maelys_cli_operand_t operands[] = {
        {MAELYS_CLI_OPERAND_OPTIONAL("MODE", "Mode."), .kind = MAELYS_CLI_VALUE_CHOICE, .choices = modes},
    };
    static const maelys_cli_command_t family_commands[] = {
        {MAELYS_CLI_READ("catalog", "catalog", "Catalog.", command_nothing), MAELYS_CLI_OPERANDS(operands)},
        {MAELYS_CLI_READ("catalog.summaries", "catalog summaries", "Summaries.", command_nothing)},
        {MAELYS_CLI_READ("catalog.details", "catalog details", "Details.", command_nothing)},
        {MAELYS_CLI_READ("catalog.hidden", "catalog hidden", "Hidden.", command_nothing), .hidden = 1},
        {MAELYS_CLI_READ("catalog.gone", "catalog gone", "Gone.", NULL), .unavailable = "Not installed."},
    };
    static const maelys_cli_app_t family_app = {
        .program = "fixture", .product = "Fixture", .version = "1",
        .commands = family_commands, .command_count = MAELYS_CLI_COUNT(family_commands),
    };
    run_result_t result = RUN_IN(&family_app, "__complete", "--", "catalog", "");
    CHECK(result.code == 0 && !strcmp(result.out, "summaries\nall\ndetails\n"));
    release(&result);
    result = RUN_IN(&family_app, "__complete", "--", "catalog", "d");
    CHECK(result.code == 0 && !strcmp(result.out, "details\n"));
    release(&result);
    result = RUN_IN(&family_app, "__complete", "--", "catalog", "summaries", "");
    CHECK(result.code == 0 && !*result.out);
    release(&result);
    result = RUN_IN(&family_app, "__complete", "--", "catalog", "all", "");
    CHECK(result.code == 0 && !*result.out);
    release(&result);
    result = RUN_IN(&family_app, "__complete", "--", "catalog", "--");
    CHECK(result.code == 0 && !strstr(result.out, "details"));
    release(&result);
    return 1;
}

int main(void) {
    int failures = 0;
    RUN(test_help_and_version);
    RUN(test_fail_error_extended);
    RUN(test_help_synopsis);
    RUN(test_help_palette);
    RUN(test_help_names_unbroken);
    RUN(test_describe);
    RUN(test_parsing_success);
    RUN(test_parsing_failures);
    RUN(test_stream_records_and_codes);
    RUN(test_field);
    RUN(test_typed_operands_and_completion);
    RUN(test_callable_parent_completion);
    RUN(test_expect);
    RUN(test_groups_defaults_unavailable);
    RUN(test_constraints);
    RUN(test_operand_pattern);
    RUN(test_environment_format);
    RUN(test_default_command);
    RUN(test_option_limit);
    RUN(test_invalid_catalog);
    RUN(test_languages);
    RUN(test_help_values_and_streams);
    RUN(test_invalid_languages);
    RUN(test_user_guide);
    RUN(test_user_guide_help);
    RUN(test_invalid_user_guide);
    RUN(test_canonical_language);
    return failures ? 1 : 0;
}
