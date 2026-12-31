#ifndef MAELYS_CLI_CATALOG_H
#define MAELYS_CLI_CATALOG_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/*
 * The declarative command catalog. It is the only source used for parsing,
 * `help`, machine-readable `describe`, reference generation and tests.
 */

typedef enum maelys_cli_value_kind {
    MAELYS_CLI_VALUE_NONE = 0, /* boolean flag; accepts --flag=false */
    MAELYS_CLI_VALUE_STRING,
    MAELYS_CLI_VALUE_INTEGER,  /* signed decimal within [minimum, maximum] */
    MAELYS_CLI_VALUE_UNSIGNED, /* unsigned decimal within [minimum, maximum] */
    MAELYS_CLI_VALUE_SIZE,     /* bytes, K/M/G/T suffix accepted */
    MAELYS_CLI_VALUE_DURATION, /* ms/s/m/h/d suffix required; milliseconds */
    MAELYS_CLI_VALUE_PATH,     /* non-empty filesystem path */
    MAELYS_CLI_VALUE_CHOICE,   /* one of `choices` */
    MAELYS_CLI_VALUE_HEX,      /* lowercase hex of `hex_digits` digits */
    MAELYS_CLI_VALUE_ABSOLUTE_PATH, /* path starting with '/' */
    MAELYS_CLI_VALUE_DIGEST    /* ALGORITHM:HEX, algorithm in `choices` */
} maelys_cli_value_kind_t;

typedef enum maelys_cli_effect {
    MAELYS_CLI_EFFECT_NONE = 0, /* only valid as apply_effect */
    MAELYS_CLI_EFFECT_READ,     /* inspects state, never writes */
    MAELYS_CLI_EFFECT_PREVIEW,  /* computes an exact plan, never writes */
    MAELYS_CLI_EFFECT_APPLY,    /* persists one reviewed transaction */
    MAELYS_CLI_EFFECT_COMMIT,   /* records a reviewed version-control commit */
    MAELYS_CLI_EFFECT_EXECUTE,  /* runs a non-transactional action */
    MAELYS_CLI_EFFECT_STREAM    /* reserves stdio for a protocol */
} maelys_cli_effect_t;

typedef enum maelys_cli_output_mode {
    MAELYS_CLI_OUTPUT_ENVELOPE = 0, /* human text or one JSON envelope */
    MAELYS_CLI_OUTPUT_RECORDS,      /* zero or more records; jsonl capable */
    MAELYS_CLI_OUTPUT_STREAM        /* stdout belongs to a declared protocol */
} maelys_cli_output_mode_t;

typedef struct maelys_cli_operand {
    const char *name;    /* UPPER_CASE placeholder */
    const char *summary;
    int required;
    int variadic;        /* absorbs all remaining operands, including -- */
    /* Optional typing, validated like an option value. NONE means any
     * non-empty text. A variadic operand applies its type to every value. */
    maelys_cli_value_kind_t kind;
    const char *const *choices;     /* CHOICE and DIGEST */
    uint64_t minimum;               /* UNSIGNED, SIZE, DURATION */
    uint64_t maximum;               /* 0 means UINT64_MAX */
    int64_t signed_minimum;         /* INTEGER */
    int64_t signed_maximum;
    size_t hex_digits;              /* HEX */
    size_t hex_digits_alternative;
    const char *pattern;            /* STRING/PATH: as an option's .pattern,
                                       enforced by the parser and exposed as
                                       `pattern` on the operand (spec 2.6: an
                                       operand describes its value exactly as
                                       an argument does) */
} maelys_cli_operand_t;

/* A cross-option rule stated in input.constraints (spec 2.5): what the
 * option fields cannot say. `exactly-one` has no option-level form, so this
 * is its only site; `requires` and `at-most-one` may restate over several
 * options what depends_on and conflicts_with say pairwise. `all-or-none`
 * is declared by `.group` on the options, its option-level form, and the
 * catalog validation refuses it here so that a rule has one declaration:
 * describe derives its entry from the groups. `options` is a NULL-terminated
 * list of at least two option names of the command, without dashes; for
 * `requires` the first option requires every other. */
typedef enum maelys_cli_constraint_kind {
    MAELYS_CLI_CONSTRAINT_REQUIRES = 0,
    MAELYS_CLI_CONSTRAINT_AT_MOST_ONE = 1,
    MAELYS_CLI_CONSTRAINT_EXACTLY_ONE = 2,
    MAELYS_CLI_CONSTRAINT_ALL_OR_NONE = 3
} maelys_cli_constraint_kind_t;

typedef struct maelys_cli_constraint {
    maelys_cli_constraint_kind_t kind;
    const char *const *options;
} maelys_cli_constraint_t;

typedef struct maelys_cli_option {
    const char *name;               /* long spelling without dashes */
    maelys_cli_value_kind_t kind;
    const char *value_name;         /* placeholder in synopsis */
    const char *summary;
    int required;
    int repeatable;
    const char *depends_on;           /* option that must also be present */
    const char *conflicts_with;     /* option that must be absent */
    const char *const *choices;     /* NULL-terminated, CHOICE only */
    uint64_t minimum;               /* UNSIGNED, SIZE, DURATION */
    uint64_t maximum;               /* 0 means UINT64_MAX */
    int64_t signed_minimum;         /* INTEGER; both zero means full range */
    int64_t signed_maximum;
    size_t hex_digits;              /* HEX */
    const char *default_text;       /* default value, validated against the
                                       kind at startup and returned by the
                                       typed accessors when absent */
    size_t hex_digits_alternative;  /* HEX: second accepted length, 0 = none */
    const char *const *depends_on_all; /* NULL-terminated: every listed
                                          option must also be present */
    const char *group;              /* all-or-none group: options sharing a
                                       group name are given together or not
                                       at all */
    const char *pattern;            /* STRING/PATH: regular expression the
                                       value must match (VALIDATION_FAILED
                                       otherwise), exposed as argument.pattern
                                       in describe. Written in printable
                                       ASCII in the subset of agent-cli/v2
                                       section 3, which the library reads and
                                       matches itself, no regcomp(): a
                                       pattern outside the subset is refused
                                       at startup, {m,n} costs its text, n at
                                       most 255; docs/command-conventions.md */
    int hidden;                     /* not shown to humans: absent from the
                                       derived synopsis, help and completion;
                                       parsed, constrained and listed by
                                       describe with "hidden": true (spec
                                       2.2). Never combined with required. */
} maelys_cli_option_t;

struct maelys_cli_context;
typedef int (*maelys_cli_handler_t)(struct maelys_cli_context *context);

typedef struct maelys_cli_command {
    const char *id;        /* stable dotted identifier: repo.init */
    const char *pattern;   /* space-separated words: "repo init" */
    const char *purpose;
    maelys_cli_effect_t effect;
    maelys_cli_effect_t apply_effect; /* NONE unless plan/apply transaction */
    maelys_cli_output_mode_t output;
    const maelys_cli_operand_t *operands;
    size_t operand_count;
    const maelys_cli_option_t *options;
    size_t option_count;
    const char *output_schema_json;   /* JSON Schema of data; NULL = object */
    maelys_cli_handler_t handler;     /* built-in implementation */
    const char *delegate;             /* absolute path or helper name */
    const char *synopsis;             /* NULL derives it from the catalog */
    int hidden;                       /* omitted from help, kept in describe */
    const char *protocol;             /* STREAM only: name of the protocol
                                         owning stdio, e.g. "git-smart" */
    const char *unavailable;          /* reason when this build has neither
                                         handler nor delegate; the command
                                         stays described and fails with
                                         UNSUPPORTED, or with
                                         unavailable_code below */
    /* Cross-option rules stated in input.constraints (spec 2.5), validated
     * at startup and enforced by the parser with the option dependencies.
     * Zero means none; appended last, as every field is. */
    const maelys_cli_constraint_t *constraints;
    size_t constraint_count;
    /* The code an unavailable command answers, one of the stable codes of
     * invocation.h. NULL is UNSUPPORTED, which says "absent from this build
     * or version" and is wrong for a cause that is not absence: a digest
     * that does not match is MAELYS_CLI_CODE_ACCESS_DENIED, an executable
     * that is gone is MAELYS_CLI_CODE_NOT_FOUND. An agent reads the cause
     * from the code and never from the sentence. Refused without
     * `unavailable`. */
    const char *unavailable_code;
    /* Invocations of the command, for the reader of `help` and for an agent
     * that learns a command faster from one real line than from its grammar
     * (agent-cli/v2 2.12, section 2). The catalog validation parses each one
     * and refuses the catalog when one does not parse: an example cannot
     * name an option the command has lost. `describe` lists them, except in
     * its summary, and `help COMMAND_ID` shows them. */
    const struct maelys_cli_example *examples;
    size_t example_count;
} maelys_cli_command_t;

/* One example. `words` is the command line without the program's name,
 * starting with the command's pattern, its words separated by single
 * spaces: a word cannot hold a space, so an example carries values that
 * have none. `summary` says in one sentence what that line does. An example
 * is an invocation the command accepts -- declared options, none hidden,
 * values of their kind, the operands the command takes, every rule between
 * options held -- with real values, never a placeholder; nothing runs it.
 * After the pattern of a delegate the words are the other executable's and
 * are not checked. */
typedef struct maelys_cli_example {
    const char *words;
    const char *summary;
    /* Optional name of this example among those of its command, by which a
     * user guide refers to it (`COMMAND_ID#KEY`): `[a-z][a-z0-9-]*`, unique
     * in the command. NULL for an example no guide names. */
    const char *key;
} maelys_cli_example_t;

#define MAELYS_CLI_EXAMPLE(words_, summary_) \
    .words = (words_), .summary = (summary_)
#define MAELYS_CLI_EXAMPLES(array) \
    .examples = (array), .example_count = MAELYS_CLI_COUNT(array)

/*
 * The user guide of a program (docs/user-guide.md): how the program is
 * used, declared once and rendered by the help, the manual page and the MDX
 * page. Everything is optional and zero means absent; a guide that declares
 * nothing is refused. The guide is data of the catalog: read where it is
 * declared, never copied, never freed, and it lives as long as the
 * application does. No text of it is ever cut.
 *
 * Its prose -- a paragraph, the text of a step, a result -- may carry three
 * marks, and only these texts are read for them: `literal` between
 * backticks, <PARAMETER> between angle brackets, *term* between asterisks.
 * A backslash keeps the next character as it is. A mark closes in the text
 * that opened it and holds no other mark. A translation carries the
 * literals and the parameters of its source, each as many times.
 *
 *   static const maelys_cli_guide_block_t plans[] = {
 *       {MAELYS_CLI_GUIDE_DEFINITION("plan", "What a command would change.")},
 *       {MAELYS_CLI_GUIDE_EXAMPLE("note.write#plan")},
 *       {MAELYS_CLI_GUIDE_OUTPUT("Plan only; add --apply to write.\n")},
 *       {MAELYS_CLI_GUIDE_SEE_COMMAND("note.write")},
 *   };
 *   static const maelys_cli_guide_section_t sections[] = {
 *       {MAELYS_CLI_GUIDE_SECTION("plans", "Plans and applications", plans)},
 *   };
 *   static const maelys_cli_guide_step_t start[] = {
 *       {MAELYS_CLI_GUIDE_STEP("Greet someone."), .example = "greet#first",
 *        .result = "It prints `Hello, Ada!`."},
 *   };
 *   static const char *const description[] = {"What the program is for.", NULL};
 *   static const maelys_cli_guide_t guide = {
 *       .description = description,
 *       MAELYS_CLI_GUIDE_START(start), MAELYS_CLI_GUIDE_SECTIONS(sections),
 *   };
 *   ... .user_guide = &guide in maelys_cli_app_t.
 */

/* What a literal block shows: the content of a file, what is typed into
 * another program than this one, or what the program prints. A line of the
 * product itself is never a literal: it is an example of the catalog. */
typedef enum maelys_cli_guide_role {
    MAELYS_CLI_GUIDE_ROLE_NONE = 0,
    MAELYS_CLI_GUIDE_ROLE_FILE,
    MAELYS_CLI_GUIDE_ROLE_INPUT,
    MAELYS_CLI_GUIDE_ROLE_OUTPUT
} maelys_cli_guide_role_t;

/* Text shown as written, never run, never translated, its lines kept. */
typedef struct maelys_cli_guide_literal {
    maelys_cli_guide_role_t role;
    const char *text;       /* the lines, separated by newlines */
    const char *language;   /* optional hint for a code fence: ini, sh, json */
    const char *title;      /* FILE: its path; NULL for the two others */
} maelys_cli_guide_literal_t;

#define MAELYS_CLI_GUIDE_LITERAL_FILE(title_, language_, text_) \
    .role = MAELYS_CLI_GUIDE_ROLE_FILE, .title = (title_), \
    .language = (language_), .text = (text_)
#define MAELYS_CLI_GUIDE_LITERAL_INPUT(language_, text_) \
    .role = MAELYS_CLI_GUIDE_ROLE_INPUT, .language = (language_), .text = (text_)
#define MAELYS_CLI_GUIDE_LITERAL_OUTPUT(text_) \
    .role = MAELYS_CLI_GUIDE_ROLE_OUTPUT, .text = (text_)

/* One step of the start: what to do, then either an example of the
 * catalog, by `COMMAND_ID#KEY`, or a literal, then what the reader sees
 * when it worked. */
typedef struct maelys_cli_guide_step {
    const char *text;
    const char *example;
    maelys_cli_guide_literal_t literal;
    const char *result;
} maelys_cli_guide_step_t;

#define MAELYS_CLI_GUIDE_STEP(text_) .text = (text_)

typedef enum maelys_cli_guide_block_kind {
    MAELYS_CLI_GUIDE_BLOCK_NONE = 0,
    MAELYS_CLI_GUIDE_BLOCK_PARAGRAPH,   /* text */
    MAELYS_CLI_GUIDE_BLOCK_DEFINITION,  /* term, text */
    MAELYS_CLI_GUIDE_BLOCK_KEYS,        /* keys, text */
    MAELYS_CLI_GUIDE_BLOCK_EXAMPLE,     /* example, optional result */
    MAELYS_CLI_GUIDE_BLOCK_LITERAL,     /* literal */
    MAELYS_CLI_GUIDE_BLOCK_SEE          /* section or command */
} maelys_cli_guide_block_kind_t;

/* One block of a section. A member its kind does not take stays zero. */
typedef struct maelys_cli_guide_block {
    maelys_cli_guide_block_kind_t kind;
    const char *text;
    const char *term;       /* DEFINITION: the term, as written */
    const char *keys;       /* KEYS: the shortcut, literal */
    const char *example;    /* EXAMPLE: COMMAND_ID#KEY */
    const char *result;     /* EXAMPLE: what the reader sees */
    maelys_cli_guide_literal_t literal;
    const char *section;    /* SEE: the id of a section of this guide */
    const char *command;    /* SEE: the identifier of a command */
} maelys_cli_guide_block_t;

#define MAELYS_CLI_GUIDE_PARAGRAPH(text_) \
    .kind = MAELYS_CLI_GUIDE_BLOCK_PARAGRAPH, .text = (text_)
#define MAELYS_CLI_GUIDE_DEFINITION(term_, text_) \
    .kind = MAELYS_CLI_GUIDE_BLOCK_DEFINITION, .term = (term_), .text = (text_)
#define MAELYS_CLI_GUIDE_KEYS(keys_, text_) \
    .kind = MAELYS_CLI_GUIDE_BLOCK_KEYS, .keys = (keys_), .text = (text_)
/* Add .result after it for what the reader sees. */
#define MAELYS_CLI_GUIDE_EXAMPLE(example_) \
    .kind = MAELYS_CLI_GUIDE_BLOCK_EXAMPLE, .example = (example_)
#define MAELYS_CLI_GUIDE_FILE(title_, language_, text_) \
    .kind = MAELYS_CLI_GUIDE_BLOCK_LITERAL, \
    .literal = {MAELYS_CLI_GUIDE_LITERAL_FILE(title_, language_, text_)}
#define MAELYS_CLI_GUIDE_INPUT(language_, text_) \
    .kind = MAELYS_CLI_GUIDE_BLOCK_LITERAL, \
    .literal = {MAELYS_CLI_GUIDE_LITERAL_INPUT(language_, text_)}
#define MAELYS_CLI_GUIDE_OUTPUT(text_) \
    .kind = MAELYS_CLI_GUIDE_BLOCK_LITERAL, \
    .literal = {MAELYS_CLI_GUIDE_LITERAL_OUTPUT(text_)}
#define MAELYS_CLI_GUIDE_SEE_SECTION(id_) \
    .kind = MAELYS_CLI_GUIDE_BLOCK_SEE, .section = (id_)
#define MAELYS_CLI_GUIDE_SEE_COMMAND(id_) \
    .kind = MAELYS_CLI_GUIDE_BLOCK_SEE, .command = (id_)

/* A chapter of the product: `id` is `[a-z][a-z0-9-]*`, unique in the guide
 * and never translated, since references and anchors are made of it;
 * `title` is the product's words. */
typedef struct maelys_cli_guide_section {
    const char *id;
    const char *title;
    const maelys_cli_guide_block_t *blocks;
    size_t block_count;
} maelys_cli_guide_section_t;

#define MAELYS_CLI_GUIDE_SECTION(id_, title_, blocks_) \
    .id = (id_), .title = (title_), .blocks = (blocks_), \
    .block_count = MAELYS_CLI_COUNT(blocks_)

/* Options of one command under a title of the product's, for the help to
 * order them by task. `options` is a NULL-terminated array of option names
 * without their dashes. This only orders the help: it is unrelated to
 * `.group` of an option, a constraint of the parser, which never reads a
 * guide. */
typedef struct maelys_cli_guide_group {
    const char *title;
    const char *const *options;
} maelys_cli_guide_group_t;

#define MAELYS_CLI_GUIDE_GROUP(title_, options_) \
    .title = (title_), .options = (options_)

/* What the guide adds to one command, named by its identifier: `usage`, a
 * NULL-terminated array of paragraphs shown after its purpose, and its
 * options by group. An option in no group stays shown, after the groups. */
typedef struct maelys_cli_guide_command {
    const char *command;
    const char *const *usage;
    const maelys_cli_guide_group_t *groups;
    size_t group_count;
} maelys_cli_guide_command_t;

#define MAELYS_CLI_GUIDE_COMMAND(command_) .command = (command_)
#define MAELYS_CLI_GUIDE_GROUPS(array) \
    .groups = (array), .group_count = MAELYS_CLI_COUNT(array)

typedef struct maelys_cli_guide {
    /* NULL-terminated paragraphs. The first stands alone: the help of the
     * program shows it by itself. */
    const char *const *description;
    const maelys_cli_guide_step_t *start;
    size_t start_count;
    const maelys_cli_guide_section_t *sections;
    size_t section_count;
    const maelys_cli_guide_command_t *commands;
    size_t command_count;
} maelys_cli_guide_t;

#define MAELYS_CLI_GUIDE_START(array) \
    .start = (array), .start_count = MAELYS_CLI_COUNT(array)
#define MAELYS_CLI_GUIDE_SECTIONS(array) \
    .sections = (array), .section_count = MAELYS_CLI_COUNT(array)
#define MAELYS_CLI_GUIDE_COMMANDS(array) \
    .commands = (array), .command_count = MAELYS_CLI_COUNT(array)

/* Upper bound of a derived synopsis; the catalog validation names the
 * command whose synopsis would exceed it. */
#define MAELYS_CLI_MAX_SYNOPSIS 4096u

#define MAELYS_CLI_COUNT(array) (sizeof(array) / sizeof((array)[0]))
#define MAELYS_CLI_OPERANDS(array) \
    .operands = (array), .operand_count = MAELYS_CLI_COUNT(array)
#define MAELYS_CLI_OPTIONS(array) \
    .options = (array), .option_count = MAELYS_CLI_COUNT(array)
#define MAELYS_CLI_CONSTRAINTS(array) \
    .constraints = (array), .constraint_count = MAELYS_CLI_COUNT(array)
/* One input.constraints entry: MAELYS_CLI_CONSTRAINT(
 *     MAELYS_CLI_CONSTRAINT_EXACTLY_ONE, policy_sources) with a
 * NULL-terminated array of option names. */
#define MAELYS_CLI_CONSTRAINT(kind_, options_) \
    .kind = (kind_), .options = (options_)

/*
 * Declaration helpers. Each macro expands to the designated fields of one
 * descriptor, without braces, so a declaration adds its own attributes:
 *
 *   static const maelys_cli_option_t note_options[] = {
 *       {MAELYS_CLI_STRING("content", "TEXT", "Text to store."), .required = 1},
 *       {MAELYS_CLI_SIZE("memory", "BYTES", "Ceiling.", 1u, 0u), .default_text = "1G"},
 *       MAELYS_CLI_APPLY_OPTION,
 *   };
 *   static const maelys_cli_command_t commands[] = {
 *       {MAELYS_CLI_TRANSACTION("note.write", "note write", "Store a note.", note_write),
 *        MAELYS_CLI_OPERANDS(note_operands), MAELYS_CLI_OPTIONS(note_options),
 *        MAELYS_CLI_SCHEMA(note_write_schema)},
 *   };
 */

/* Operands. */
#define MAELYS_CLI_OPERAND(name_, summary_) \
    .name = (name_), .summary = (summary_), .required = 1, .variadic = 0
#define MAELYS_CLI_OPERAND_OPTIONAL(name_, summary_) \
    .name = (name_), .summary = (summary_), .required = 0, .variadic = 0
#define MAELYS_CLI_OPERAND_REST(name_, summary_) \
    .name = (name_), .summary = (summary_), .required = 0, .variadic = 1
/* Typed operands: add .required/.variadic and kind-specific limits after. */
#define MAELYS_CLI_OPERAND_CHOICE(name_, summary_, choices_) \
    .name = (name_), .summary = (summary_), .required = 1, \
    .kind = MAELYS_CLI_VALUE_CHOICE, .choices = (choices_)
#define MAELYS_CLI_OPERAND_KIND(name_, summary_, kind_) \
    .name = (name_), .summary = (summary_), .required = 1, .kind = (kind_)

/* Options: name, value placeholder, summary, then kind-specific limits.
 * A maximum of 0 means unbounded; describe then states no `maximum`, and
 * no `minimum` for a minimum of 0, the floor of every unsigned kind. */
#define MAELYS_CLI_FLAG(name_, summary_) \
    .name = (name_), .kind = MAELYS_CLI_VALUE_NONE, .summary = (summary_)
#define MAELYS_CLI_STRING(name_, value_, summary_) \
    .name = (name_), .kind = MAELYS_CLI_VALUE_STRING, .value_name = (value_), \
    .summary = (summary_)
#define MAELYS_CLI_PATH(name_, value_, summary_) \
    .name = (name_), .kind = MAELYS_CLI_VALUE_PATH, .value_name = (value_), \
    .summary = (summary_)
#define MAELYS_CLI_UNSIGNED(name_, value_, summary_, minimum_, maximum_) \
    .name = (name_), .kind = MAELYS_CLI_VALUE_UNSIGNED, .value_name = (value_), \
    .summary = (summary_), .minimum = (minimum_), .maximum = (maximum_)
#define MAELYS_CLI_SIZE(name_, value_, summary_, minimum_, maximum_) \
    .name = (name_), .kind = MAELYS_CLI_VALUE_SIZE, .value_name = (value_), \
    .summary = (summary_), .minimum = (minimum_), .maximum = (maximum_)
#define MAELYS_CLI_DURATION(name_, value_, summary_, minimum_, maximum_) \
    .name = (name_), .kind = MAELYS_CLI_VALUE_DURATION, .value_name = (value_), \
    .summary = (summary_), .minimum = (minimum_), .maximum = (maximum_)
#define MAELYS_CLI_INTEGER(name_, value_, summary_, minimum_, maximum_) \
    .name = (name_), .kind = MAELYS_CLI_VALUE_INTEGER, .value_name = (value_), \
    .summary = (summary_), .signed_minimum = (minimum_), \
    .signed_maximum = (maximum_)
#define MAELYS_CLI_CHOICE(name_, summary_, choices_) \
    .name = (name_), .kind = MAELYS_CLI_VALUE_CHOICE, .summary = (summary_), \
    .choices = (choices_)
#define MAELYS_CLI_HEX(name_, value_, summary_, digits_) \
    .name = (name_), .kind = MAELYS_CLI_VALUE_HEX, .value_name = (value_), \
    .summary = (summary_), .hex_digits = (digits_)
#define MAELYS_CLI_ABSOLUTE_PATH(name_, value_, summary_) \
    .name = (name_), .kind = MAELYS_CLI_VALUE_ABSOLUTE_PATH, \
    .value_name = (value_), .summary = (summary_)
/* Prefixed digest such as sha256:HEX. algorithms_ is a NULL-terminated list
 * of accepted names among sha1, sha256, sha384 and sha512; the hexadecimal
 * length is implied by the algorithm. */
#define MAELYS_CLI_DIGEST(name_, value_, summary_, algorithms_) \
    .name = (name_), .kind = MAELYS_CLI_VALUE_DIGEST, .value_name = (value_), \
    .summary = (summary_), .choices = (algorithms_)
/* Hexadecimal accepting either of two lengths (any two, e.g. 40 and 64). */
#define MAELYS_CLI_HEX_OR(name_, value_, summary_, digits_, alternative_) \
    .name = (name_), .kind = MAELYS_CLI_VALUE_HEX, .value_name = (value_), \
    .summary = (summary_), .hex_digits = (digits_), \
    .hex_digits_alternative = (alternative_)

/* The standard transactional switch, shared by every plan/apply command. */
#define MAELYS_CLI_APPLY_OPTION \
    {MAELYS_CLI_FLAG("apply", \
     "Apply the reviewed plan; without it the command only plans.")}

/* The reserved binding of a plan to its application (agent-cli/v2 2.9,
 * section 4), for a transaction whose plan has a stable identity:
 * `--expect FINGERPRINT` beside MAELYS_CLI_APPLY_OPTION, and "fingerprint"
 * in the top-level `required` of the output schema. The plan returns
 * data.fingerprint; `--apply --expect FINGERPRINT` applies only the plan
 * that fingerprint names. The handler computes the fingerprint with
 * maelys_cli_fingerprint_*() (digest.h) and, before it writes anything,
 * calls maelys_cli_expect() (app.h), which is what refuses a stale plan.
 * A transaction declares the pair whole or not at all: the catalog
 * validation refuses another shape of --expect and a schema that does not
 * require the fingerprint, and a handler that replies without having
 * called maelys_cli_expect() when --expect was given is answered
 * UNEXPECTED rather than believed. */
extern const char *const maelys_cli_expect_algorithms[];
#define MAELYS_CLI_EXPECT_OPTION \
    {MAELYS_CLI_DIGEST("expect", "FINGERPRINT", \
     "Apply only the plan this fingerprint names; a plan that has changed " \
     "since is refused before anything is written.", \
     maelys_cli_expect_algorithms), .depends_on = "apply"}

/* Commands: identity plus effect and output mode; add operands, options,
 * schema and attributes after the macro. */
#define MAELYS_CLI_READ(id_, pattern_, purpose_, handler_) \
    .id = (id_), .pattern = (pattern_), .purpose = (purpose_), \
    .effect = MAELYS_CLI_EFFECT_READ, .output = MAELYS_CLI_OUTPUT_ENVELOPE, \
    .handler = (handler_)
#define MAELYS_CLI_RECORDS(id_, pattern_, purpose_, handler_) \
    .id = (id_), .pattern = (pattern_), .purpose = (purpose_), \
    .effect = MAELYS_CLI_EFFECT_READ, .output = MAELYS_CLI_OUTPUT_RECORDS, \
    .handler = (handler_)
#define MAELYS_CLI_TRANSACTION(id_, pattern_, purpose_, handler_) \
    .id = (id_), .pattern = (pattern_), .purpose = (purpose_), \
    .effect = MAELYS_CLI_EFFECT_PREVIEW, .apply_effect = MAELYS_CLI_EFFECT_APPLY, \
    .output = MAELYS_CLI_OUTPUT_ENVELOPE, .handler = (handler_)
#define MAELYS_CLI_COMMIT_TRANSACTION(id_, pattern_, purpose_, handler_) \
    .id = (id_), .pattern = (pattern_), .purpose = (purpose_), \
    .effect = MAELYS_CLI_EFFECT_PREVIEW, .apply_effect = MAELYS_CLI_EFFECT_COMMIT, \
    .output = MAELYS_CLI_OUTPUT_ENVELOPE, .handler = (handler_)
#define MAELYS_CLI_EXECUTE(id_, pattern_, purpose_, handler_) \
    .id = (id_), .pattern = (pattern_), .purpose = (purpose_), \
    .effect = MAELYS_CLI_EFFECT_EXECUTE, .output = MAELYS_CLI_OUTPUT_ENVELOPE, \
    .handler = (handler_)
#define MAELYS_CLI_STREAM(id_, pattern_, purpose_, handler_) \
    .id = (id_), .pattern = (pattern_), .purpose = (purpose_), \
    .effect = MAELYS_CLI_EFFECT_STREAM, .output = MAELYS_CLI_OUTPUT_STREAM, \
    .handler = (handler_)
/* A stream command whose stdio belongs to a named protocol. */
#define MAELYS_CLI_PROTOCOL_STREAM(id_, pattern_, purpose_, handler_, protocol_) \
    .id = (id_), .pattern = (pattern_), .purpose = (purpose_), \
    .effect = MAELYS_CLI_EFFECT_STREAM, .output = MAELYS_CLI_OUTPUT_STREAM, \
    .handler = (handler_), .protocol = (protocol_)
#define MAELYS_CLI_EXTERNAL(id_, pattern_, purpose_, helper_) \
    .id = (id_), .pattern = (pattern_), .purpose = (purpose_), \
    .effect = MAELYS_CLI_EFFECT_EXECUTE, .output = MAELYS_CLI_OUTPUT_STREAM, \
    .delegate = (helper_)

/* Output schema, usually a symbol generated by maelys-cli-embed from a
 * JSON Schema file. */
#define MAELYS_CLI_SCHEMA(symbol_) .output_schema_json = (symbol_)

/* Declares default_text from a numeric constant of the product library,
 * so the default has a single source: {MAELYS_CLI_UNSIGNED(...),
 * MAELYS_CLI_DEFAULT_OF(MY_LIB_MAX_APPROVALS)}. The constant must expand
 * to a plain literal accepted by the option's kind (validated at startup). */
#define MAELYS_CLI_STRINGIFY_(value_) #value_
#define MAELYS_CLI_STRINGIFY(value_) MAELYS_CLI_STRINGIFY_(value_)
#define MAELYS_CLI_DEFAULT_OF(constant_) \
    .default_text = MAELYS_CLI_STRINGIFY(constant_)

/* One contiguous slice of command descriptors, for catalog composition. */
typedef struct maelys_cli_catalog_part {
    const maelys_cli_command_t *commands;
    size_t count;
} maelys_cli_catalog_part_t;
#define MAELYS_CLI_CATALOG_PART(array) {(array), MAELYS_CLI_COUNT(array)}

/* Composes one catalog from several parts, in order, into an array owned
 * by the caller (released with free()). A later part may declare an
 * identifier that an earlier part declares `.unavailable`: it replaces
 * that descriptor in place, so a build variant provides a command where
 * the base catalog describes it as unavailable, at the same position in
 * help and describe. Any other repeated identifier is refused with EEXIST:
 * composition never shadows a provided command silently. Parts with a
 * NULL array or a zero count are skipped. Every other inconsistency is
 * still refused by maelys_cli_catalog_validate() at startup. Returns 0,
 * or -1 with errno EINVAL (NULL output or a part whose array is NULL with
 * a nonzero count), EEXIST, EOVERFLOW or ENOMEM. An empty composition
 * yields a non-NULL array of size zero. */
int maelys_cli_catalog_concat(
    const maelys_cli_catalog_part_t *parts, size_t part_count,
    maelys_cli_command_t **out_commands, size_t *out_count);

const char *maelys_cli_value_kind_name(maelys_cli_value_kind_t kind);

/* Hexadecimal digit count of a digest algorithm name, 0 when unknown. */
size_t maelys_cli_digest_hex_digits(const char *algorithm);
const char *maelys_cli_effect_name(maelys_cli_effect_t effect);
const char *maelys_cli_output_mode_name(maelys_cli_output_mode_t mode);

/* Derives "pattern OPERANDS --required VALUE [--optional VALUE]" from the
 * declaration; required options come first, then optional ones, each in
 * declaration order. Returns -1 when out_size is too small. */
int maelys_cli_command_synopsis(
    const maelys_cli_command_t *command, char *out, size_t out_size);

/* Same, allocated; the caller frees. NULL on allocation failure. */
char *maelys_cli_command_synopsis_alloc(const maelys_cli_command_t *command);

#ifdef __cplusplus
}
#endif

#endif
