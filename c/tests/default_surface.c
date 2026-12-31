/* SPDX-License-Identifier: MPL-2.0 */
/* A program that declares a default command (agent-cli/v2, section 8, "A
 * line that names no command"): `show` runs for a line whose first word is
 * an option, `--` or a word with one dash, and for an empty line.
 * python/tests/default_surface.py declares the same catalog, word for word,
 * so that c/tests/test_cli.sh holds the two implementations to the same
 * answers. Nothing here writes: `save` plans and applies nothing.
 *
 * Two variables serve the migration tests. DEFAULT_SURFACE_DEFAULT names
 * the default command (`show` when unset, `none` for no default), so that
 * the same catalog answers before and after a default is declared.
 * DEFAULT_SURFACE_TRACE names a file every handler appends its command to,
 * the one thing a handler writes: a refused line leaves it empty. */
#include "maelys/cli.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static const char *const levels[] = {"low", "high", NULL};

static void trace(const char *command) {
    const char *path = getenv("DEFAULT_SURFACE_TRACE");
    FILE *file = path && *path ? fopen(path, "a") : NULL;
    if (!file) return;
    (void)fprintf(file, "%s\n", command);
    (void)fclose(file);
}

static int command_show(maelys_cli_context_t *context) {
    trace("show");
    const char *label = maelys_cli_option(context, "label");
    const char *level = maelys_cli_option(context, "level");
    const char *file = maelys_cli_operand(context, 0u);
    /* A failure of the product's own, whose template its table translates. */
    if (label && label[0] == '!')
        return maelys_cli_fail(context, MAELYS_CLI_CODE_PRECONDITION_FAILED,
            "Choose a label that does not start with '!'.", "Label %s is reserved.", label);
    maelys_cli_json_writer_t data;
    maelys_cli_json_writer_init(&data);
    (void)maelys_cli_json_begin_object(&data);
    (void)maelys_cli_json_key_string(&data, "label", label ? label : "");
    (void)maelys_cli_json_key_string(&data, "level", level ? level : "");
    (void)maelys_cli_json_key_string(&data, "file", file ? file : "");
    (void)maelys_cli_json_end_object(&data);
    char human[1024];
    (void)snprintf(human, sizeof(human), "Showing '%s' at '%s' from '%s'.",
        label ? label : "", level ? level : "", file ? file : "");
    return maelys_cli_succeed_writer(context, &data, human, MAELYS_CLI_EXIT_OK);
}

static int command_list(maelys_cli_context_t *context) {
    trace("list");
    const char *limit = maelys_cli_option(context, "limit");
    maelys_cli_json_writer_t data;
    maelys_cli_json_writer_init(&data);
    (void)maelys_cli_json_begin_object(&data);
    (void)maelys_cli_json_key_string(&data, "limit", limit ? limit : "");
    (void)maelys_cli_json_end_object(&data);
    return maelys_cli_succeed_writer(context, &data, "Listing.", MAELYS_CLI_EXIT_OK);
}

static int command_save(maelys_cli_context_t *context) {
    trace("save");
    int apply = maelys_cli_flag(context, "apply");
    maelys_cli_json_writer_t data;
    maelys_cli_json_writer_init(&data);
    (void)maelys_cli_json_begin_object(&data);
    (void)maelys_cli_json_key_string(&data, "mode", apply ? "apply" : "plan");
    (void)maelys_cli_json_key_boolean(&data, "changed", 0);
    (void)maelys_cli_json_end_object(&data);
    return maelys_cli_succeed_writer(context, &data,
        apply ? "Nothing to save." : "Plan only.", MAELYS_CLI_EXIT_OK);
}

static int command_watch(maelys_cli_context_t *context) {
    (void)context;
    trace("watch");
    return fputs("watching\n", stdout) == EOF ? MAELYS_CLI_EXIT_FAILURE : MAELYS_CLI_EXIT_OK;
}

static const maelys_cli_operand_t show_operands[] = {
    {MAELYS_CLI_OPERAND_OPTIONAL("FILE", "File to show.")},
};
static const maelys_cli_option_t show_options[] = {
    {MAELYS_CLI_STRING("label", "TEXT", "Label of what is shown.")},
    {MAELYS_CLI_UNSIGNED("count", "N", "How many lines.", 1u, 10u)},
    {MAELYS_CLI_CHOICE("level", "Level of detail.", levels)},
};
static const maelys_cli_option_t list_options[] = {
    {MAELYS_CLI_UNSIGNED("limit", "N", "Maximum number of entries.", 0u, 1000u)},
};
static const maelys_cli_option_t save_options[] = {
    {MAELYS_CLI_STRING("content", "TEXT", "Text to save."), .required = 1},
    MAELYS_CLI_APPLY_OPTION,
};

/* Examples, each under a key the user guide below names it by. */
static const maelys_cli_example_t show_examples[] = {
    {MAELYS_CLI_EXAMPLE("show notes.txt", "Show a file."), .key = "file"},
    {MAELYS_CLI_EXAMPLE("show notes.txt --label draft", "Show a file under a label."),
     .key = "labelled"},
};
static const maelys_cli_example_t list_examples[] = {
    {MAELYS_CLI_EXAMPLE("list --limit 3", "The first three entries.")},
};
static const maelys_cli_example_t save_examples[] = {
    {MAELYS_CLI_EXAMPLE("save --content hello", "Plan the text: nothing is saved."), .key = "plan"},
    {MAELYS_CLI_EXAMPLE("save --content hello --apply", "Save it."), .key = "apply"},
};

static const maelys_cli_command_t commands[] = {
    {MAELYS_CLI_READ("show", "show", "Show a file, the default command.", command_show),
     MAELYS_CLI_OPERANDS(show_operands), MAELYS_CLI_OPTIONS(show_options),
     MAELYS_CLI_EXAMPLES(show_examples)},
    {MAELYS_CLI_READ("list", "list", "List the entries.", command_list),
     MAELYS_CLI_OPTIONS(list_options), MAELYS_CLI_EXAMPLES(list_examples)},
    {MAELYS_CLI_TRANSACTION("save", "save", "Save a text; plans by default.", command_save),
     MAELYS_CLI_OPTIONS(save_options), MAELYS_CLI_EXAMPLES(save_examples),
     MAELYS_CLI_SCHEMA("{\"type\":\"object\",\"required\":[\"mode\",\"changed\"]}")},
    {MAELYS_CLI_STREAM("watch", "watch", "Watch the entries on stdout.", command_watch)},
};

/* A user guide with every kind of block (docs/user-guide.md), declared word
 * for word as python/tests/default_surface.py and typescript/tests/surface.mjs
 * declare it: scripts/typescript-parity-check.py compares what describe says
 * of it in the three runtimes, and the conformance kit runs on the result. */
static const char *const guide_description[] = {
    "A line that names no command shows a file: `default-surface -- <FILE>`.",
    "A *label* names what is shown.", NULL};
static const maelys_cli_guide_step_t guide_start[] = {
    {MAELYS_CLI_GUIDE_STEP("Show a file."), .example = "show#file",
     .result = "Its label and its level are printed."},
    {MAELYS_CLI_GUIDE_STEP("Plan a text."), .example = "save#plan",
     .result = "Nothing is saved: `--apply` does it."},
    {MAELYS_CLI_GUIDE_STEP("Give a label its color."),
     .literal = {MAELYS_CLI_GUIDE_LITERAL_FILE("~/.config/default-surface/labels.conf", "ini",
         "[label draft]\ncolor = blue\n")},
     .result = "`default-surface show notes.txt --label draft` then shows it in blue."},
};
static const maelys_cli_guide_block_t guide_labels[] = {
    {MAELYS_CLI_GUIDE_DEFINITION("label", "A name for what is shown, written after `--label`.")},
    {MAELYS_CLI_GUIDE_KEYS("q", "Quits.")},
    {MAELYS_CLI_GUIDE_EXAMPLE("show#labelled"), .result = "The label is `draft`."},
    {MAELYS_CLI_GUIDE_FILE("~/.config/default-surface/labels.conf", "ini",
        "[label draft]\ncolor = blue\n")},
    {MAELYS_CLI_GUIDE_INPUT("sh", "cat notes.txt\n")},
    {MAELYS_CLI_GUIDE_OUTPUT("label: draft\n")},
    {MAELYS_CLI_GUIDE_SEE_SECTION("saving")},
    {MAELYS_CLI_GUIDE_SEE_COMMAND("save")},
};
static const maelys_cli_guide_block_t guide_saving[] = {
    {MAELYS_CLI_GUIDE_PARAGRAPH("A text is planned first, then saved. 2 \\* 3 \\< 7.")},
    {MAELYS_CLI_GUIDE_EXAMPLE("save#apply")},
};
static const maelys_cli_guide_section_t guide_sections[] = {
    {MAELYS_CLI_GUIDE_SECTION("labels", "Labels", guide_labels)},
    {MAELYS_CLI_GUIDE_SECTION("saving", "Saving", guide_saving)},
};
static const char *const guide_show_usage[] = {
    "`--label` names what is shown; `--count` and `--level` shape it.", NULL};
static const char *const guide_show_name[] = {"label", NULL};
static const char *const guide_show_shape[] = {"count", "level", NULL};
static const maelys_cli_guide_group_t guide_show_groups[] = {
    {MAELYS_CLI_GUIDE_GROUP("Name", guide_show_name)},
    {MAELYS_CLI_GUIDE_GROUP("Shape", guide_show_shape)},
};
static const maelys_cli_guide_command_t guide_commands[] = {
    {MAELYS_CLI_GUIDE_COMMAND("show"), .usage = guide_show_usage,
     MAELYS_CLI_GUIDE_GROUPS(guide_show_groups)},
};
static const maelys_cli_guide_t user_guide = {
    .description = guide_description, MAELYS_CLI_GUIDE_START(guide_start),
    MAELYS_CLI_GUIDE_SECTIONS(guide_sections), MAELYS_CLI_GUIDE_COMMANDS(guide_commands),
};

/* A palette for every role, so that c/tests/test_cli.sh holds the colored
 * help of C and Python to the same bytes; and French, so that it holds
 * their help in another language to the same bytes too. */
static const maelys_cli_help_palette_t palette = {
    .heading = "1;34", .command = "36", .option = "33", .placeholder = "4", .example = "32",
};

/* French for part of the catalog: the texts left out stay in English,
 * as a product's do while it is translated. */
#define AGENT_GUIDANCE \
    "FILES\n  default-surface reads no file of its own: what it shows is the file its line names, and nothing is kept between two runs.\n\nA label that starts with '!' is reserved."

static const maelys_cli_translation_t french[] = {
    {"a program whose lines may name no command",
     "un programme dont les lignes peuvent ne nommer aucune commande"},
    {"Show a file, the default command.",
     "Montrer un fichier ; c'est la commande par défaut."},
    {"List the entries.",
     "Lister les entrées."},
    {"Save a text; plans by default.",
     "Enregistrer un texte ; planifie par défaut."},
    {"File to show.",
     "Fichier à montrer."},
    {"Label of what is shown.",
     "Étiquette de ce qui est montré."},
    {"How many lines.",
     "Combien de lignes."},
    {"Maximum number of entries.",
     "Nombre maximal d'entrées."},
    {"Text to save.",
     "Texte à enregistrer."},
    {"Label %s is reserved.",
     "L'étiquette %s est réservée."},
    {"Choose a label that does not start with '!'.",
     "Choisissez une étiquette qui ne commence pas par '!'."},
    {"A line that names no command shows a file: `default-surface -- <FILE>`.",
     "Une ligne qui ne nomme aucune commande montre un fichier : `default-surface -- <FILE>`."},
    {"A *label* names what is shown.",
     "Une *étiquette* nomme ce qui est montré."},
    {"Show a file.",
     "Montrez un fichier."},
    {"Nothing is saved: `--apply` does it.",
     "Rien n'est enregistré : `--apply` le fait."},
    {"Labels",
     "Étiquettes"},
    {"Show a file under a label.",
     "Montrer un fichier sous une étiquette."},
    {"Plan the text: nothing is saved.",
     "Planifier le texte : rien n'est enregistré."},
    {AGENT_GUIDANCE,
     "FICHIERS\n  default-surface ne lit aucun fichier qui lui soit propre : il montre le fichier que sa ligne nomme, et rien n'est gardé d'une exécution à l'autre.\n\nUne étiquette qui commence par '!' est réservée."},
};
static const maelys_cli_language_t languages[] = {
    {"fr", french, MAELYS_CLI_COUNT(french)},
};

static const maelys_cli_app_t default_app = {
    .program = "default-surface",
    .product = "Default surface",
    .version = "1.0.0",
    .summary = "a program whose lines may name no command",
    .commands = commands,
    .command_count = MAELYS_CLI_COUNT(commands),
    .default_command = "show",
    .help_palette = &palette,
    .languages = languages,
    .language_count = MAELYS_CLI_COUNT(languages),
    .user_guide = &user_guide,
    /* The text for agents, with a heading, an indented paragraph longer than
     * a line and a blank line: the three runtimes fold it the same way. */
    .agent_guidance = AGENT_GUIDANCE,
};

int main(int argc, char **argv) {
    maelys_cli_app_t app = default_app;
    const char *named = getenv("DEFAULT_SURFACE_DEFAULT");
    if (named && *named) app.default_command = strcmp(named, "none") ? named : NULL;
    return maelys_cli_main(&app, argc, argv);
}
