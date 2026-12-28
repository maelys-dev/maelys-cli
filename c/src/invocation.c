#include "maelys/cli/invocation.h"
#include "maelys/cli/values.h"
#include "internal.h"

#include <errno.h>
#include <inttypes.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#if defined(__GNUC__) || defined(__clang__)
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wformat-nonliteral"
#endif
/* Formats the conversion `spec` (as written, '%' to its letter, with any
 * '*' already replaced by its value) of the next argument into out. */
static int format_one(char *out, size_t size, const char *spec, char conversion,
                      const char *length, va_list *arguments) {
    switch (conversion) {
    case 'd': case 'i':
        if (!strcmp(length, "ll")) return snprintf(out, size, spec, va_arg(*arguments, long long));
        if (!strcmp(length, "l")) return snprintf(out, size, spec, va_arg(*arguments, long));
        if (!strcmp(length, "z")) return snprintf(out, size, spec, va_arg(*arguments, size_t));
        if (!strcmp(length, "j")) return snprintf(out, size, spec, va_arg(*arguments, intmax_t));
        if (!strcmp(length, "t")) return snprintf(out, size, spec, va_arg(*arguments, ptrdiff_t));
        return snprintf(out, size, spec, va_arg(*arguments, int));
    case 'u': case 'o': case 'x': case 'X':
        if (!strcmp(length, "ll")) return snprintf(out, size, spec, va_arg(*arguments, unsigned long long));
        if (!strcmp(length, "l")) return snprintf(out, size, spec, va_arg(*arguments, unsigned long));
        if (!strcmp(length, "z")) return snprintf(out, size, spec, va_arg(*arguments, size_t));
        if (!strcmp(length, "j")) return snprintf(out, size, spec, va_arg(*arguments, uintmax_t));
        if (!strcmp(length, "t")) return snprintf(out, size, spec, va_arg(*arguments, ptrdiff_t));
        return snprintf(out, size, spec, va_arg(*arguments, unsigned));
    case 'c': return snprintf(out, size, spec, va_arg(*arguments, int));
    case 's': return snprintf(out, size, spec, va_arg(*arguments, const char *));
    case 'p': return snprintf(out, size, spec, va_arg(*arguments, void *));
    case 'f': case 'F': case 'e': case 'E': case 'g': case 'G': case 'a': case 'A':
        if (!strcmp(length, "L")) return snprintf(out, size, spec, va_arg(*arguments, long double));
        return snprintf(out, size, spec, va_arg(*arguments, double));
    default: return -1;
    }
}
#if defined(__GNUC__) || defined(__clang__)
#pragma GCC diagnostic pop
#endif

/* Keeps each argument of `format` formatted, NUL-separated, so that the
 * text rendering can put them into a translated template. A conversion it
 * cannot read (%n, an unknown letter) leaves no template: the message is
 * then shown as it was formatted. */
static void capture_arguments(maelys_cli_error_t *error, const char *format,
                              va_list arguments) {
    va_list copy;
    va_copy(copy, arguments);
    size_t used = 0u;
    unsigned count = 0u;
    int readable = 1;
    for (const char *p = format; *p && readable; ++p) {
        if (*p != '%') continue;
        if (p[1] == '%') { ++p; continue; }
        char spec[48];
        size_t at = 0u;
        spec[at++] = '%';
        ++p;
        while (*p && strchr("-+ #0", *p) && at < 40u) spec[at++] = *p++;
        for (int part = 0; part < 2; ++part) {
            if (part == 1) {
                if (*p != '.') break;
                spec[at++] = *p++;
            }
            if (*p == '*') {
                at += (size_t)snprintf(spec + at, sizeof(spec) - at, "%d", va_arg(copy, int));
                ++p;
            } else {
                while (*p >= '0' && *p <= '9' && at < 40u) spec[at++] = *p++;
            }
        }
        char length[3] = {0, 0, 0};
        size_t length_used = 0u;
        while (*p && strchr("hljztL", *p) && length_used < 2u) {
            length[length_used++] = *p;
            spec[at++] = *p++;
        }
        if (!*p || at > 44u) { readable = 0; break; }
        char conversion = *p;
        spec[at++] = conversion;
        spec[at] = '\0';
        if (!strcmp(length, "h") || !strcmp(length, "hh")) length[0] = '\0';
        int written = format_one(error->arguments + used, sizeof(error->arguments) - used,
                                 spec, conversion, length, &copy);
        if (written < 0 || used + (size_t)written + 1u >= sizeof(error->arguments)) {
            readable = 0;
            break;
        }
        used += (size_t)written + 1u;
        count++;
    }
    va_end(copy);
    if (readable) {
        error->format = format;
        error->argument_count = count;
    } else {
        error->format = NULL;
        error->argument_count = 0u;
    }
}

#if defined(__GNUC__) || defined(__clang__)
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wformat-nonliteral"
#endif
void maelys_cli_error_setv(
    maelys_cli_error_t *error, const char *code, const char *hint,
    const char *format, va_list arguments) {
    if (!error) return;
    memset(error, 0, sizeof(*error));
    (void)snprintf(error->code, sizeof(error->code), "%s",
        code ? code : MAELYS_CLI_CODE_UNEXPECTED);
    if (hint) (void)snprintf(error->hint, sizeof(error->hint), "%s", hint);
    if (!format) return;
    capture_arguments(error, format, arguments);
    (void)vsnprintf(error->message, sizeof(error->message), format, arguments);
}
#if defined(__GNUC__) || defined(__clang__)
#pragma GCC diagnostic pop
#endif

void maelys_cli_error_set(
    maelys_cli_error_t *error, const char *code, const char *hint,
    const char *format, ...) {
    va_list arguments;
    va_start(arguments, format);
    maelys_cli_error_setv(error, code, hint, format, arguments);
    va_end(arguments);
}

void maelys_cli_error_issue(maelys_cli_error_t *error, const char *code,
                            const char *path_format, ...) {
    if (!error || !code) return;
    (void)snprintf(error->issue_code, sizeof(error->issue_code), "%s", code);
    va_list arguments;
    va_start(arguments, path_format);
    (void)vsnprintf(error->issue_path, sizeof(error->issue_path), path_format, arguments);
    va_end(arguments);
}

void maelys_cli_error_from_errno(
    maelys_cli_error_t *error, const char *code, int saved_errno,
    const char *what) {
    maelys_cli_error_set(error, code,
        "Inspect the named path or resource, correct its state and retry.",
        "%s: %s", what ? what : "operation failed", strerror(saved_errno));
}

static const char *const format_choices[] = {"text", "json", "jsonl", NULL};
static const char *const color_choices[] = {"auto", "always", "never", NULL};
static const char *const tristate_choices[] = {"auto", "always", "never", NULL};

static const maelys_cli_option_t transport[] = {
    {MAELYS_CLI_CHOICE("format",
     "Select text for humans, json for one envelope or jsonl for records.",
     format_choices), .default_text = "text"},
    {MAELYS_CLI_FLAG("json", "Exact alias of --format json.")},
    {MAELYS_CLI_FLAG("compact", "Render JSON on a single line.")},
    {MAELYS_CLI_FLAG("pretty", "--pretty=false selects compact JSON.")},
    {MAELYS_CLI_FLAG("non-interactive",
     "Never prompt; fail instead of asking a question.")},
    {MAELYS_CLI_CHOICE("color", "Control ANSI colors on terminals.",
     color_choices), .default_text = "auto"},
    {MAELYS_CLI_CHOICE("progress",
     "Show the progress of a long run on stderr in text mode: auto only "
     "when stderr is a terminal.", tristate_choices), .default_text = "auto"},
    {MAELYS_CLI_FLAG("verbose",
     "Add the details of the run on stderr in text mode; silent in JSON.")},
    {MAELYS_CLI_CHOICE("pager",
     "Page the text rendering when stdout is a terminal; never in a pipe, "
     "in JSON or under --non-interactive.", tristate_choices),
     .default_text = "auto"},
    {MAELYS_CLI_STRING("field", "NAME",
     "Render one top-level member of data instead of the whole result, by "
     "the text or jsonl rendering rules.")},
    {MAELYS_CLI_STRING("lang", "TAG", "Language of the human text."),
     .pattern = MAELYS_CLI_LANGUAGE_TAG_PATTERN},
    {MAELYS_CLI_FLAG("help", "Show the help of the selected command.")},
};

const maelys_cli_option_t *maelys_cli_transport_options(size_t *out_count) {
    if (out_count) *out_count = MAELYS_CLI_COUNT(transport);
    return transport;
}

size_t maelys_cli_pattern_words(const char *pattern) {
    size_t count = 0u;
    int in_word = 0;
    for (const char *p = pattern ? pattern : ""; *p; ++p) {
        if (*p == ' ') in_word = 0;
        else if (!in_word) {
            ++count;
            in_word = 1;
        }
    }
    return count;
}

int maelys_cli_leading_globals(int argc, char *const *argv) {
    int i = 0;
    while (i < argc && !strncmp(argv[i], "--", 2u) && argv[i][2]) {
        const char *name = argv[i] + 2;
        const char *equals = strchr(name, '=');
        size_t length = equals ? (size_t)(equals - name) : strlen(name);
        const maelys_cli_option_t *option = NULL;
        for (size_t t = 0u; t < MAELYS_CLI_COUNT(transport) && !option; ++t)
            if (strlen(transport[t].name) == length &&
                !memcmp(transport[t].name, name, length))
                option = &transport[t];
        if (!option || !strcmp(option->name, "help")) break;
        if (option->kind != MAELYS_CLI_VALUE_NONE && !equals) {
            if (i + 1 >= argc) break;
            ++i;
        }
        ++i;
    }
    return i;
}

/* Word i of the line as the parser reads it: when global options came
 * before the --help or --version at `at`, that word first, then the
 * options before it, then the rest in place. */
static char *line_word(char **argv, int at, int i) {
    if (at == 0) return argv[i];
    return i == 0 ? argv[at] : i <= at ? argv[i - 1] : argv[i];
}

static int pattern_matches(const char *pattern, int argc, char **argv) {
    const char *cursor = pattern;
    int index = 0;
    while (*cursor) {
        const char *end = strchr(cursor, ' ');
        size_t length = end ? (size_t)(end - cursor) : strlen(cursor);
        if (index >= argc || strlen(argv[index]) != length ||
            memcmp(argv[index], cursor, length) != 0)
            return 0;
        ++index;
        if (!end) break;
        cursor = end + 1;
    }
    return 1;
}

static const maelys_cli_command_t *resolve_command(
    const maelys_cli_app_t *app, int argc, char **argv, int *out_words,
    int *out_default, int *out_at) {
    *out_words = 0;
    *out_default = 0;
    *out_at = 0;
    /* A program that declares a default command reads the first word of the
     * line, and it only (agent-cli/v2, section 8): an option, `--` or a word
     * with one dash selects the default command, and so does an empty line.
     * The catalog validation has checked that it names a command. */
    const maelys_cli_command_t *fallback = app->default_command ?
        maelys_cli_app_find_command(app, app->default_command) : NULL;
    if (argc == 0) {
        *out_default = fallback != NULL;
        return fallback ? fallback : maelys_cli_app_find_command(app, "help");
    }
    if (!strcmp(argv[0], "--help")) {
        *out_words = 1;
        return maelys_cli_app_find_command(app, "help");
    }
    if (!strcmp(argv[0], "--version")) {
        *out_words = 1;
        return maelys_cli_app_find_command(app, "version");
    }
    /* A global option selects no command: after global options only,
     * --help and --version select their command as in first place, the
     * options being that command's (agent-cli/v2 2.22.0, section 6). The
     * word is the one written; a value an option takes is that value. */
    int at = maelys_cli_leading_globals(argc, argv);
    if (at > 0 && at < argc &&
        (!strcmp(argv[at], "--help") || !strcmp(argv[at], "--version"))) {
        *out_words = 1;
        *out_at = at;
        return maelys_cli_app_find_command(app, argv[at][2] == 'h' ? "help" : "version");
    }
    if (fallback && argv[0][0] == '-') {
        *out_default = 1;
        return fallback;
    }
    const maelys_cli_command_t *best = NULL;
    size_t best_words = 0u;
    size_t count = maelys_cli_app_command_count(app);
    for (size_t i = 0u; i < count; ++i) {
        const maelys_cli_command_t *command = maelys_cli_app_command_at(app, i);
        size_t words = maelys_cli_pattern_words(command->pattern);
        if (words > best_words && pattern_matches(command->pattern, argc, argv)) {
            best = command;
            best_words = words;
        }
    }
    *out_words = (int)best_words;
    return best;
}

static const maelys_cli_option_t *find_option(
    const maelys_cli_option_t *options, size_t count, const char *name) {
    for (size_t i = 0u; i < count; ++i)
        if (!strcmp(options[i].name, name)) return &options[i];
    return NULL;
}

static maelys_cli_parsed_option_t *find_parsed(
    maelys_cli_invocation_t *invocation, const char *name) {
    for (size_t i = 0u; i < invocation->option_count; ++i)
        if (!strcmp(invocation->options[i].name, name))
            return &invocation->options[i];
    return NULL;
}

static int option_enabled(
    const maelys_cli_invocation_t *invocation, const char *name) {
    for (size_t i = 0u; i < invocation->option_count; ++i)
        if (!strcmp(invocation->options[i].name, name) &&
            invocation->options[i].boolean_value)
            return 1;
    return 0;
}

static uint64_t unsigned_maximum(const maelys_cli_option_t *option) {
    return option->maximum ? option->maximum : UINT64_MAX;
}

/* Public so the runtime can derive typed defaults from default_text. */
int maelys_cli_option_validate_text(
    const maelys_cli_option_t *option, const char *value,
    maelys_cli_parsed_option_t *parsed, maelys_cli_error_t *error);

/* Operands reuse the option validator through a synthetic descriptor. */
static maelys_cli_option_t operand_as_option(const maelys_cli_operand_t *operand) {
    maelys_cli_option_t option;
    memset(&option, 0, sizeof(option));
    option.name = operand->name;
    option.kind = operand->kind;
    option.choices = operand->choices;
    option.minimum = operand->minimum;
    option.maximum = operand->maximum;
    option.signed_minimum = operand->signed_minimum;
    option.signed_maximum = operand->signed_maximum;
    option.hex_digits = operand->hex_digits;
    option.hex_digits_alternative = operand->hex_digits_alternative;
    option.pattern = operand->pattern;
    return option;
}

static int validate_value(
    const maelys_cli_option_t *option, const char *value,
    maelys_cli_parsed_option_t *parsed, maelys_cli_error_t *error);

int maelys_cli_option_validate_text(
    const maelys_cli_option_t *option, const char *value,
    maelys_cli_parsed_option_t *parsed, maelys_cli_error_t *error) {
    return validate_value(option, value, parsed, error);
}

static int validate_value(
    const maelys_cli_option_t *option, const char *value,
    maelys_cli_parsed_option_t *parsed, maelys_cli_error_t *error) {
    static const char *hint = "Correct the stated option value and retry.";
    switch (option->kind) {
        case MAELYS_CLI_VALUE_NONE:
            return 0;
        case MAELYS_CLI_VALUE_ABSOLUTE_PATH:
            if (value[0] != '/') {
                maelys_cli_error_set(error, MAELYS_CLI_CODE_VALIDATION_FAILED,
                    hint, "Option --%s expects an absolute path.", option->name);
                maelys_cli_error_issue(error, "VALUE_KIND", "--%s", option->name);
                return -1;
            }
            return 0;
        case MAELYS_CLI_VALUE_DIGEST: {
            const char *colon = strchr(value, ':');
            size_t algorithm_length = colon ? (size_t)(colon - value) : 0u;
            size_t index = 0u;
            size_t digits = 0u;
            for (; option->choices && option->choices[index]; ++index) {
                if (strlen(option->choices[index]) == algorithm_length &&
                    memcmp(option->choices[index], value, algorithm_length) == 0) {
                    digits = maelys_cli_digest_hex_digits(option->choices[index]);
                    break;
                }
            }
            if (!colon || digits == 0u ||
                maelys_cli_parse_hex(colon + 1, digits) != 0) {
                char allowed[256];
                size_t used = 0u;
                allowed[0] = '\0';
                for (size_t i = 0u; option->choices && option->choices[i]; ++i) {
                    int written = snprintf(allowed + used,
                        sizeof(allowed) - used, "%s%s:%zu", i ? ", " : "",
                        option->choices[i],
                        maelys_cli_digest_hex_digits(option->choices[i]));
                    if (written < 0 || (size_t)written >= sizeof(allowed) - used)
                        break;
                    used += (size_t)written;
                }
                maelys_cli_error_set(error, MAELYS_CLI_CODE_VALIDATION_FAILED,
                    hint, "Option --%s expects ALGORITHM:HEX with lowercase "
                    "hexadecimal digits (%s).", option->name, allowed);
                maelys_cli_error_issue(error, "VALUE_KIND", "--%s", option->name);
                return -1;
            }
            parsed->choice_index = index;
            return 0;
        }
        case MAELYS_CLI_VALUE_STRING:
        case MAELYS_CLI_VALUE_PATH:
            if (!*value) {
                maelys_cli_error_set(error, MAELYS_CLI_CODE_VALIDATION_FAILED,
                    hint, "Option --%s requires a non-empty value.",
                    option->name);
                maelys_cli_error_issue(error, "VALUE_KIND", "--%s", option->name);
                return -1;
            }
            if (option->pattern) {
                /* The value MUST match the declared pattern (spec 2.3): the
                 * common subset of ECMA-262 and POSIX ERE, read and searched
                 * by c/src/pattern.c as a libc and re.search() would. */
                int matched = maelys_cli_pattern_match(option->pattern, value);
                if (matched < 0) {
                    maelys_cli_error_set(error, MAELYS_CLI_CODE_UNEXPECTED,
                        "Report this defect to the command implementation.",
                        "Option --%s declares a pattern outside the common "
                        "subset of ECMA-262 and POSIX ERE.", option->name);
                    return -1;
                }
                if (matched == 0) {
                    maelys_cli_error_set(error, MAELYS_CLI_CODE_VALIDATION_FAILED,
                        hint, "Option --%s expects a value matching %s.",
                        option->name, option->pattern);
                    maelys_cli_error_issue(error, "VALUE_PATTERN", "--%s", option->name);
                    return -1;
                }
            }
            return 0;
        case MAELYS_CLI_VALUE_INTEGER: {
            int64_t minimum = option->signed_minimum;
            int64_t maximum = option->signed_maximum;
            if (minimum == 0 && maximum == 0) {
                minimum = INT64_MIN;
                maximum = INT64_MAX;
            }
            if (maelys_cli_parse_i64_decimal(value, minimum, maximum,
                    &parsed->signed_value) != 0) {
                maelys_cli_error_set(error, MAELYS_CLI_CODE_VALIDATION_FAILED,
                    hint, "Option --%s expects an integer between %lld and %lld.",
                    option->name, (long long)minimum, (long long)maximum);
                int64_t any;
                maelys_cli_error_issue(error, maelys_cli_parse_i64_decimal(value, INT64_MIN,
                    INT64_MAX, &any) == 0 ? "VALUE_RANGE" : "VALUE_KIND", "--%s", option->name);
                return -1;
            }
            return 0;
        }
        case MAELYS_CLI_VALUE_UNSIGNED:
            if (maelys_cli_parse_u64_decimal(value, option->minimum,
                    unsigned_maximum(option), &parsed->unsigned_value) != 0) {
                maelys_cli_error_set(error, MAELYS_CLI_CODE_VALIDATION_FAILED,
                    hint, "Option --%s expects an unsigned integer between %llu and %llu.",
                    option->name, (unsigned long long)option->minimum,
                    (unsigned long long)unsigned_maximum(option));
                uint64_t any;
                maelys_cli_error_issue(error, maelys_cli_parse_u64_decimal(value, 0u,
                    UINT64_MAX, &any) == 0 ? "VALUE_RANGE" : "VALUE_KIND", "--%s", option->name);
                return -1;
            }
            return 0;
        case MAELYS_CLI_VALUE_SIZE:
            if (maelys_cli_parse_byte_size(value, option->minimum,
                    unsigned_maximum(option), &parsed->unsigned_value) != 0) {
                maelys_cli_error_set(error, MAELYS_CLI_CODE_VALIDATION_FAILED,
                    hint, "Option --%s expects a byte size between %llu and %llu "
                    "(K, M, G or T suffix accepted).", option->name,
                    (unsigned long long)option->minimum,
                    (unsigned long long)unsigned_maximum(option));
                uint64_t any;
                maelys_cli_error_issue(error, maelys_cli_parse_byte_size(value, 0u,
                    UINT64_MAX, &any) == 0 ? "VALUE_RANGE" : "VALUE_KIND", "--%s", option->name);
                return -1;
            }
            return 0;
        case MAELYS_CLI_VALUE_DURATION:
            if (maelys_cli_parse_duration_ms(value, option->minimum,
                    unsigned_maximum(option), &parsed->unsigned_value) != 0) {
                maelys_cli_error_set(error, MAELYS_CLI_CODE_VALIDATION_FAILED,
                    hint, "Option --%s expects a duration with a unit "
                    "(ms, s, m, h or d) between %llu and %llu milliseconds.",
                    option->name, (unsigned long long)option->minimum,
                    (unsigned long long)unsigned_maximum(option));
                uint64_t any;
                maelys_cli_error_issue(error, maelys_cli_parse_duration_ms(value, 0u,
                    UINT64_MAX, &any) == 0 ? "VALUE_RANGE" : "VALUE_KIND", "--%s", option->name);
                return -1;
            }
            return 0;
        case MAELYS_CLI_VALUE_CHOICE:
            if (!option->choices || maelys_cli_parse_choice(value,
                    option->choices, &parsed->choice_index) != 0) {
                char allowed[256];
                size_t used = 0u;
                allowed[0] = '\0';
                for (size_t i = 0u; option->choices && option->choices[i]; ++i) {
                    int written = snprintf(allowed + used,
                        sizeof(allowed) - used, "%s%s", i ? ", " : "",
                        option->choices[i]);
                    if (written < 0 || (size_t)written >= sizeof(allowed) - used)
                        break;
                    used += (size_t)written;
                }
                maelys_cli_error_set(error, MAELYS_CLI_CODE_VALIDATION_FAILED,
                    hint, "Option --%s expects one of: %s.", option->name,
                    allowed);
                maelys_cli_error_issue(error, "VALUE_CHOICE", "--%s", option->name);
                return -1;
            }
            return 0;
        case MAELYS_CLI_VALUE_HEX:
            if (maelys_cli_parse_hex(value, option->hex_digits) != 0 &&
                (option->hex_digits_alternative == 0u ||
                 maelys_cli_parse_hex(value, option->hex_digits_alternative) != 0)) {
                if (option->hex_digits_alternative)
                    maelys_cli_error_set(error, MAELYS_CLI_CODE_VALIDATION_FAILED,
                        hint, "Option --%s expects %zu or %zu lowercase "
                        "hexadecimal digits.", option->name, option->hex_digits,
                        option->hex_digits_alternative);
                else
                    maelys_cli_error_set(error, MAELYS_CLI_CODE_VALIDATION_FAILED,
                        hint, "Option --%s expects %zu lowercase hexadecimal "
                        "digits.", option->name, option->hex_digits);
                maelys_cli_error_issue(error, "VALUE_KIND", "--%s", option->name);
                return -1;
            }
            return 0;
    }
    maelys_cli_error_set(error, MAELYS_CLI_CODE_UNEXPECTED, NULL,
        "Option --%s has an unknown value kind.", option->name);
    return -1;
}

static void apply_transport(
    maelys_cli_invocation_t *out, const maelys_cli_parsed_option_t *parsed) {
    const char *name = parsed->name;
    if (!strcmp(name, "format")) {
        out->format = (maelys_cli_format_t)parsed->choice_index;
        out->rendering_requested = 1;
        out->format_requested = 1;
    } else if (!strcmp(name, "json")) {
        out->format = parsed->boolean_value ? MAELYS_CLI_FORMAT_JSON :
            MAELYS_CLI_FORMAT_TEXT;
        out->rendering_requested = 1;
        out->format_requested = 1;
    } else if (!strcmp(name, "compact")) {
        out->compact = parsed->boolean_value;
        out->rendering_requested = 1;
    } else if (!strcmp(name, "pretty")) {
        out->compact = !parsed->boolean_value;
        out->rendering_requested = 1;
    } else if (!strcmp(name, "non-interactive")) {
        out->non_interactive = parsed->boolean_value;
    } else if (!strcmp(name, "color")) {
        out->color = (maelys_cli_color_mode_t)parsed->choice_index;
    } else if (!strcmp(name, "progress")) {
        out->progress = (int)parsed->choice_index;
    } else if (!strcmp(name, "verbose")) {
        out->verbose = parsed->boolean_value;
    } else if (!strcmp(name, "pager")) {
        out->pager = (int)parsed->choice_index;
        out->pager_requested = 1;
    } else if (!strcmp(name, "field")) {
        out->field = parsed->value;
    } else if (!strcmp(name, "lang")) {
        out->lang = parsed->value;
    } else if (!strcmp(name, "help")) {
        out->help_requested = parsed->boolean_value;
    }
}

static int add_operand(
    maelys_cli_invocation_t *out, const char *value, maelys_cli_error_t *error) {
    if (out->operand_count >= MAELYS_CLI_MAX_OPERANDS) {
        maelys_cli_error_set(error, MAELYS_CLI_CODE_VALIDATION_FAILED,
            "Reduce the number of operands and retry.",
            "Too many operands for '%s'.", out->command->id);
        maelys_cli_error_issue(error, "EXTRA_OPERAND", "operands");
        return -1;
    }
    out->operands[out->operand_count++] = value;
    return 0;
}

/* The options of a group in their declared order, joined by commas: the
 * path of an all-or-none refusal (`--a,--b`). */
static void group_members(const maelys_cli_command_t *command, const char *group,
                          char *out, size_t size) {
    size_t used = 0u;
    out[0] = '\0';
    for (size_t i = 0u; i < command->option_count; ++i) {
        const maelys_cli_option_t *option = &command->options[i];
        if (!option->group || strcmp(option->group, group) != 0) continue;
        int wrote = snprintf(out + used, size - used, "%s--%s", used ? "," : "", option->name);
        if (wrote < 0 || (size_t)wrote >= size - used) break;
        used += (size_t)wrote;
    }
}

const char *const maelys_cli_rendering_options[] = {
    "format", "json", "compact", "pretty", "pager", "field", NULL};

int maelys_cli_option_is_rendering(const char *name) {
    for (size_t i = 0u; maelys_cli_rendering_options[i]; ++i)
        if (!strcmp(name, maelys_cli_rendering_options[i])) return 1;
    return 0;
}

/* The first rendering option the line wrote, the path of a rendering
 * refusal: what the caller has to take away. */
static const char *first_rendering_option(const maelys_cli_invocation_t *out,
                                          const char *const names[]) {
    for (size_t i = 0u; i < out->option_count; ++i) {
        if (!out->options[i].transport) continue;
        for (size_t n = 0u; names[n]; ++n)
            if (!strcmp(out->options[i].name, names[n])) return names[n];
    }
    return names[0];
}

int maelys_cli_parse(
    const maelys_cli_app_t *app, int argc, char **argv,
    maelys_cli_invocation_t *out, maelys_cli_error_t *error) {
    if (!app || argc < 0 || (argc > 0 && !argv) || !out) {
        maelys_cli_error_set(error, MAELYS_CLI_CODE_UNEXPECTED, NULL,
            "Invalid parser arguments.");
        return -1;
    }
    memset(out, 0, sizeof(*out));
    if (error) memset(error, 0, sizeof(*error));
    int words = 0;
    int at = 0;
    out->command = resolve_command(app, argc, argv, &words, &out->default_selected, &at);
    if (!out->command) {
        maelys_cli_error_set(error, MAELYS_CLI_CODE_INVALID_COMMAND,
            "Run 'describe --summary --format json' to discover valid "
            "command identifiers and usage.",
            "Unknown %s command: %s.", app->program, argc ? argv[0] : "");
        maelys_cli_error_issue(error, "UNKNOWN_COMMAND", "%s", argc ? argv[0] : "");
        return -1;
    }
    out->pattern_words = words;
    char *synopsis_text = maelys_cli_command_synopsis_alloc(out->command);
    const char *synopsis = synopsis_text ? synopsis_text : out->command->pattern;
#define PARSE_FAIL() do { free(synopsis_text); return -1; } while (0)
#define PARSE_DONE() do { free(synopsis_text); return 0; } while (0)

    if (out->command->delegate) {
        /* Everything after the pattern belongs to the external program. */
        for (int i = words; i < argc; ++i)
            if (add_operand(out, argv[i], error) != 0) PARSE_FAIL();
        PARSE_DONE();
    }

    int passthrough = 0;
    for (int i = words; i < argc; ++i) {
        const char *argument = line_word(argv, at, i);
        if (passthrough || strncmp(argument, "--", 2u) != 0 || !argument[2]) {
            if (!passthrough && !strcmp(argument, "--")) {
                passthrough = 1;
                continue;
            }
            /* There is no short option (agent-cli/v2, section 8). Before
             * `--`, a word that starts with a dash and does not stop there
             * is neither an option nor an operand: read as an operand,
             * `note write -f` wrote a file named `-f`, and a caller who
             * wrote `-v` out of habit learned nothing. `-` alone is an
             * operand; after `--` every word is one. */
            /* Selected by a line that named no command, the default command
             * has no operand before `--`: a word that is neither an option
             * nor its value is a command's name mistyped or put second, not
             * an operand to run it with (`PROGRAM --json list`). */
            if (!passthrough && out->default_selected &&
                (argument[0] != '-' || argument[1] == '\0')) {
                maelys_cli_error_set(error, MAELYS_CLI_CODE_VALIDATION_FAILED,
                    "Write the command's pattern first, or the operands of "
                    "the default command after --.",
                    "'%s' is neither an option nor the value of one: the line "
                    "names no command and runs the default command '%s', "
                    "whose operands are written after --.", argument,
                    out->command->id);
                /* Never the word: it may be a value the caller meant to keep. */
                maelys_cli_error_issue(error, "UNEXPECTED_OPERAND", "operands");
                PARSE_FAIL();
            }
            if (!passthrough && argument[0] == '-' && argument[1] != '\0') {
                maelys_cli_error_set(error, MAELYS_CLI_CODE_VALIDATION_FAILED,
                    "Spell an option --name; write an operand that starts "
                    "with a dash after --.",
                    "Option %s is not supported: options are spelled --name.",
                    argument);
                maelys_cli_error_issue(error, "NOT_AN_OPTION", "%s", argument);
                PARSE_FAIL();
            }
            if (add_operand(out, argument, error) != 0) PARSE_FAIL();
            continue;
        }
        const char *name = argument + 2;
        const char *equals = strchr(name, '=');
        char option_name[MAELYS_CLI_MAX_OPTION_NAME];
        size_t name_length = equals ? (size_t)(equals - name) : strlen(name);
        if (name_length == 0u || name_length >= sizeof(option_name)) {
            maelys_cli_error_set(error, MAELYS_CLI_CODE_VALIDATION_FAILED,
                "Correct the stated option and retry.",
                "Invalid option spelling: %s.", argument);
            maelys_cli_error_issue(error, "UNKNOWN_OPTION", "%.*s",
                (int)(equals ? (size_t)(equals - argument) : strlen(argument)), argument);
            PARSE_FAIL();
        }
        memcpy(option_name, name, name_length);
        option_name[name_length] = '\0';

        const maelys_cli_option_t *descriptor = find_option(
            out->command->options, out->command->option_count, option_name);
        int is_transport = 0;
        if (!descriptor) {
            descriptor = find_option(transport, MAELYS_CLI_COUNT(transport),
                option_name);
            is_transport = descriptor != NULL;
        }
        if (!descriptor) {
            if ((!strcmp(option_name, "dry-run") || !strcmp(option_name, "plan")) &&
                find_option(out->command->options, out->command->option_count,
                    "apply")) {
                maelys_cli_error_set(error, MAELYS_CLI_CODE_VALIDATION_FAILED,
                    "Remove the legacy flag for a plan. Add --apply only "
                    "after reviewing that plan.",
                    "--%s is not supported; planning is the default for "
                    "transactional commands.", option_name);
                maelys_cli_error_issue(error, "UNKNOWN_OPTION", "--%s", option_name);
                PARSE_FAIL();
            }
            maelys_cli_error_set(error, MAELYS_CLI_CODE_VALIDATION_FAILED,
                "Run describe for this command and use only its declared "
                "options.",
                "Option --%s is not supported by '%s'. Use '%s'.",
                option_name, out->command->id, synopsis);
            maelys_cli_error_issue(error, "UNKNOWN_OPTION", "--%s", option_name);
            PARSE_FAIL();
        }
        if (out->option_count >= MAELYS_CLI_MAX_OPTIONS) {
            maelys_cli_error_set(error, MAELYS_CLI_CODE_VALIDATION_FAILED,
                "Reduce the number of options and retry.",
                "Too many options for '%s'.", out->command->id);
            maelys_cli_error_issue(error, "MAELYS_TOO_MANY_OPTIONS", "options");
            PARSE_FAIL();
        }
        if (find_parsed(out, descriptor->name) && !descriptor->repeatable) {
            maelys_cli_error_set(error, MAELYS_CLI_CODE_VALIDATION_FAILED,
                "Remove the duplicate option and retry.",
                "Option --%s may be supplied only once.", descriptor->name);
            maelys_cli_error_issue(error, "DUPLICATE_OPTION", "--%s", descriptor->name);
            PARSE_FAIL();
        }
        maelys_cli_parsed_option_t parsed;
        memset(&parsed, 0, sizeof(parsed));
        parsed.descriptor = descriptor;
        parsed.transport = is_transport;
        parsed.name = descriptor->name;
        parsed.boolean_value = 1;
        const char *value = equals ? equals + 1 : NULL;
        if (descriptor->kind == MAELYS_CLI_VALUE_NONE) {
            if (value && maelys_cli_parse_boolean(value, &parsed.boolean_value) != 0) {
                maelys_cli_error_set(error, MAELYS_CLI_CODE_VALIDATION_FAILED,
                    "Use true or false for an explicit boolean.",
                    "Option --%s expects a boolean.", descriptor->name);
                maelys_cli_error_issue(error, "VALUE_KIND", "--%s", descriptor->name);
                PARSE_FAIL();
            }
        } else {
            if (!value) {
                if (i + 1 >= argc) {
                    maelys_cli_error_set(error, MAELYS_CLI_CODE_VALIDATION_FAILED,
                        "Supply the documented option value and retry.",
                        "Option --%s requires a value.", descriptor->name);
                    maelys_cli_error_issue(error, "MISSING_VALUE", "--%s", descriptor->name);
                    PARSE_FAIL();
                }
                value = line_word(argv, at, ++i);
            }
            parsed.value = value;
            if (validate_value(descriptor, value, &parsed, error) != 0) PARSE_FAIL();
        }
        out->options[out->option_count++] = parsed;
        if (is_transport) apply_transport(out, &parsed);
    }
    if (out->help_requested) PARSE_DONE();

    for (size_t i = 0u; i < out->option_count; ++i) {
        const maelys_cli_option_t *option = out->options[i].descriptor;
        if (out->options[i].transport || !out->options[i].boolean_value) continue;
        if (option->depends_on && !option_enabled(out, option->depends_on)) {
            maelys_cli_error_set(error, MAELYS_CLI_CODE_VALIDATION_FAILED,
                "Supply the dependent option and retry.",
                "--%s requires --%s.", option->name, option->depends_on);
            maelys_cli_error_issue(error, "REQUIRES", "--%s", option->name);
            PARSE_FAIL();
        }
        if (option->conflicts_with && option_enabled(out, option->conflicts_with)) {
            maelys_cli_error_set(error, MAELYS_CLI_CODE_VALIDATION_FAILED,
                "Remove one of the conflicting options and retry.",
                "--%s conflicts with --%s.", option->name, option->conflicts_with);
            maelys_cli_error_issue(error, "CONFLICTS", "--%s", option->name);
            PARSE_FAIL();
        }
        for (size_t j = 0u; option->conflicts_with && j < out->command->operand_count; ++j) {
            if (strcmp(out->command->operands[j].name, option->conflicts_with) != 0)
                continue;
            if (out->operand_count > j) {
                maelys_cli_error_set(error, MAELYS_CLI_CODE_VALIDATION_FAILED,
                    "Remove either the option or the operand and retry.",
                    "--%s conflicts with operand %s.", option->name,
                    option->conflicts_with);
                maelys_cli_error_issue(error, "CONFLICTS", "--%s", option->name);
                PARSE_FAIL();
            }
        }
        for (size_t d = 0u; option->depends_on_all && option->depends_on_all[d]; ++d) {
            if (!option_enabled(out, option->depends_on_all[d])) {
                maelys_cli_error_set(error, MAELYS_CLI_CODE_VALIDATION_FAILED,
                    "Supply every dependent option and retry.",
                    "--%s requires --%s.", option->name, option->depends_on_all[d]);
                maelys_cli_error_issue(error, "REQUIRES", "--%s", option->name);
                PARSE_FAIL();
            }
        }
    }
    for (size_t i = 0u; i < out->command->option_count; ++i) {
        const maelys_cli_option_t *option = &out->command->options[i];
        if (!option->group || !option_enabled(out, option->name)) continue;
        for (size_t j = 0u; j < out->command->option_count; ++j) {
            const maelys_cli_option_t *peer = &out->command->options[j];
            if (peer->group && !strcmp(peer->group, option->group) &&
                !option_enabled(out, peer->name)) {
                maelys_cli_error_set(error, MAELYS_CLI_CODE_VALIDATION_FAILED,
                    "Supply the whole option group or none of it.",
                    "--%s belongs to group '%s' and requires --%s.",
                    option->name, option->group, peer->name);
                char members[MAELYS_CLI_MAX_ISSUE_PATH];
                group_members(out->command, option->group, members, sizeof(members));
                maelys_cli_error_issue(error, "ALL_OR_NONE", "%s", members);
                PARSE_FAIL();
            }
        }
    }
    /* The rules the command states itself (spec 2.5), in the same causal
     * slot as the option dependencies they extend. exactly-one has no other
     * site: zero of the options is refused as two are. */
    for (size_t c = 0u; c < out->command->constraint_count; ++c) {
        const maelys_cli_constraint_t *rule = &out->command->constraints[c];
        size_t present = 0u;
        char listed[512];
        char path[MAELYS_CLI_MAX_ISSUE_PATH];
        size_t used = 0u, path_used = 0u;
        listed[0] = '\0';
        path[0] = '\0';
        for (size_t o = 0u; rule->options && rule->options[o]; ++o) {
            if (option_enabled(out, rule->options[o])) ++present;
            int wrote = snprintf(listed + used, sizeof(listed) - used, "%s--%s",
                o ? ", " : "", rule->options[o]);
            if (wrote > 0 && (size_t)wrote < sizeof(listed) - used)
                used += (size_t)wrote;
            wrote = snprintf(path + path_used, sizeof(path) - path_used, "%s--%s",
                o ? "," : "", rule->options[o]);
            if (wrote > 0 && (size_t)wrote < sizeof(path) - path_used)
                path_used += (size_t)wrote;
        }
        switch (rule->kind) {
        case MAELYS_CLI_CONSTRAINT_REQUIRES:
            /* A rule naming no option is refused by the catalog validation,
             * which maelys_cli_parse() does not presuppose: it requires
             * nothing here rather than reading through NULL. */
            if (!rule->options || !rule->options[0] ||
                !option_enabled(out, rule->options[0])) break;
            for (size_t o = 1u; rule->options[o]; ++o) {
                if (option_enabled(out, rule->options[o])) continue;
                maelys_cli_error_set(error, MAELYS_CLI_CODE_VALIDATION_FAILED,
                    "Supply every dependent option and retry.",
                    "--%s requires --%s.", rule->options[0], rule->options[o]);
                maelys_cli_error_issue(error, "REQUIRES", "--%s", rule->options[0]);
                PARSE_FAIL();
            }
            break;
        case MAELYS_CLI_CONSTRAINT_AT_MOST_ONE:
            if (present > 1u) {
                maelys_cli_error_set(error, MAELYS_CLI_CODE_VALIDATION_FAILED,
                    "Keep one of the listed options and retry.",
                    "At most one of %s may be given.", listed);
                maelys_cli_error_issue(error, "AT_MOST_ONE", "%s", path);
                PARSE_FAIL();
            }
            break;
        case MAELYS_CLI_CONSTRAINT_EXACTLY_ONE:
            if (present != 1u) {
                maelys_cli_error_set(error, MAELYS_CLI_CODE_VALIDATION_FAILED,
                    "Supply exactly one of the listed options and retry.",
                    "Exactly one of %s must be given.", listed);
                maelys_cli_error_issue(error, "EXACTLY_ONE", "%s", path);
                PARSE_FAIL();
            }
            break;
        case MAELYS_CLI_CONSTRAINT_ALL_OR_NONE:
            /* Refused by the catalog validation: declared through .group. */
            break;
        }
    }
    for (size_t i = 0u; i < out->command->option_count; ++i) {
        const maelys_cli_option_t *option = &out->command->options[i];
        if (option->required && !find_parsed(out, option->name)) {
            maelys_cli_error_set(error, MAELYS_CLI_CODE_VALIDATION_FAILED,
                "Supply the required option and retry.",
                "--%s is required by '%s'. Use '%s'.", option->name,
                out->command->id, synopsis);
            maelys_cli_error_issue(error, "REQUIRED_OPTION", "--%s", option->name);
            PARSE_FAIL();
        }
    }
    size_t required = 0u;
    int variadic = 0;
    for (size_t i = 0u; i < out->command->operand_count; ++i) {
        if (out->command->operands[i].required) ++required;
        if (out->command->operands[i].variadic) variadic = 1;
    }
    if (out->operand_count < required ||
        (!variadic && out->operand_count > out->command->operand_count)) {
        maelys_cli_error_set(error, MAELYS_CLI_CODE_VALIDATION_FAILED,
            "Use the synopsis returned by describe and retry.",
            "Operands do not match '%s'. Use '%s'.", out->command->id, synopsis);
        if (out->operand_count < required) {
            /* The first operand the line lacks: the required ones come
             * first in a catalog the validation accepted. */
            const char *absent = out->command->operands[out->operand_count].name;
            for (size_t i = out->operand_count; i < out->command->operand_count; ++i)
                if (out->command->operands[i].required) {
                    absent = out->command->operands[i].name;
                    break;
                }
            maelys_cli_error_issue(error, "MISSING_OPERAND", "%s", absent);
        } else {
            maelys_cli_error_issue(error, "EXTRA_OPERAND", "operands");
        }
        PARSE_FAIL();
    }
    for (size_t i = 0u; i < out->operand_count; ++i) {
        size_t slot = i < out->command->operand_count ? i :
            out->command->operand_count - 1u;
        const maelys_cli_operand_t *operand = &out->command->operands[slot];
        maelys_cli_parsed_option_t *parsed = &out->operand_values[i];
        memset(parsed, 0, sizeof(*parsed));
        parsed->name = operand->name;
        parsed->value = out->operands[i];
        if (operand->kind == MAELYS_CLI_VALUE_NONE) continue;
        maelys_cli_option_t spec = operand_as_option(operand);
        maelys_cli_error_t detail;
        memset(&detail, 0, sizeof(detail));
        if (!*out->operands[i] ||
            validate_value(&spec, out->operands[i], parsed, &detail) != 0) {
            const char *reason = strstr(detail.message, " expects ");
            maelys_cli_error_set(error, MAELYS_CLI_CODE_VALIDATION_FAILED,
                "Correct the stated operand and retry.",
                "Operand %s%s", operand->name,
                *out->operands[i] && reason ? reason :
                " must not be empty.");
            /* The cause the value's check named, on the operand: an empty
             * one is not of its kind. */
            maelys_cli_error_issue(error, *out->operands[i] && detail.issue_code[0] ?
                detail.issue_code : "VALUE_KIND", "%s", operand->name);
            PARSE_FAIL();
        }
        parsed->descriptor = NULL;
        parsed->boolean_value = 1;
    }
    /* A command this build cannot run says so before any rendering refusal
     * (spec, section 8: availability, then rendering): an agent that asks
     * for an envelope deserves the one naming why the command is
     * unavailable, not a complaint about a flag. maelys_cli_run() answers
     * it; the line itself was judged above. */
    if (!out->command->unavailable &&
        maelys_cli_rendering_refused(out->command, out, error)) PARSE_FAIL();
    PARSE_DONE();
}

int maelys_cli_rendering_refused(
    const maelys_cli_command_t *command, const maelys_cli_invocation_t *out,
    maelys_cli_error_t *error) {
    /* A stream owns stdout, so rendering flags are refused. */
    if (command->output == MAELYS_CLI_OUTPUT_STREAM &&
        (out->rendering_requested || out->pager_requested || out->field)) {
        maelys_cli_error_set(error, MAELYS_CLI_CODE_VALIDATION_FAILED,
            "Remove rendering flags; stdout is reserved for the declared "
            "protocol stream.",
            "'%s' is a stream command and does not support CLI output "
            "rendering.", command->id);
        maelys_cli_error_issue(error, "RENDERING", "--%s",
            first_rendering_option(out, maelys_cli_rendering_options));
        return 1;
    }
    if (out->format == MAELYS_CLI_FORMAT_JSONL && !out->field &&
        command->output != MAELYS_CLI_OUTPUT_RECORDS) {
        maelys_cli_error_set(error, MAELYS_CLI_CODE_VALIDATION_FAILED,
            "Use --format json for this command, or add --field to render "
            "one member in jsonl; jsonl otherwise is reserved for record "
            "streams.",
            "'%s' does not produce records and cannot render jsonl.",
            command->id);
        maelys_cli_error_issue(error, "RENDERING", "--format");
        return 1;
    }
    /* Explicit --field with an explicit --format json (or --json): data is
     * governed by outputSchema, and a filtered envelope would not validate
     * against it (spec 2.4). An environment MAELYS_CLI_FORMAT=json applies
     * after parsing and cannot be caught here; maelys_cli_run() refuses it
     * once the format is resolved, still before the command runs. */
    if (out->field && out->format == MAELYS_CLI_FORMAT_JSON &&
        out->rendering_requested) {
        maelys_cli_error_set(error, MAELYS_CLI_CODE_VALIDATION_FAILED,
            "Use --format text or --format jsonl with --field.",
            "--field conflicts with --format json: a filtered envelope "
            "would not validate against the command's outputSchema.");
        maelys_cli_error_issue(error, "RENDERING", "--field");
        return 1;
    }
    return 0;
}

const char *maelys_cli_invocation_operand(
    const maelys_cli_invocation_t *invocation, size_t index) {
    return invocation && index < invocation->operand_count ?
        invocation->operands[index] : NULL;
}

const maelys_cli_parsed_option_t *maelys_cli_invocation_operand_value(
    const maelys_cli_invocation_t *invocation, size_t index) {
    if (!invocation || index >= invocation->operand_count ||
        !invocation->command)
        return NULL;
    size_t slot = index < invocation->command->operand_count ? index :
        invocation->command->operand_count - 1u;
    if (invocation->command->operand_count == 0u ||
        invocation->command->operands[slot].kind == MAELYS_CLI_VALUE_NONE)
        return NULL;
    return &invocation->operand_values[index];
}

const maelys_cli_parsed_option_t *maelys_cli_invocation_option(
    const maelys_cli_invocation_t *invocation, const char *name) {
    return maelys_cli_invocation_option_at(invocation, name, 0u);
}

const maelys_cli_parsed_option_t *maelys_cli_invocation_option_at(
    const maelys_cli_invocation_t *invocation, const char *name,
    size_t occurrence) {
    if (!invocation || !name) return NULL;
    size_t seen = 0u;
    for (size_t i = 0u; i < invocation->option_count; ++i) {
        if (strcmp(invocation->options[i].name, name) != 0) continue;
        if (seen++ == occurrence) return &invocation->options[i];
    }
    return NULL;
}

size_t maelys_cli_invocation_option_count(
    const maelys_cli_invocation_t *invocation, const char *name) {
    if (!invocation || !name) return 0u;
    size_t count = 0u;
    for (size_t i = 0u; i < invocation->option_count; ++i)
        if (!strcmp(invocation->options[i].name, name)) ++count;
    return count;
}
