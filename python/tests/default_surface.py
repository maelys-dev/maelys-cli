#!/usr/bin/env python3
# SPDX-License-Identifier: MPL-2.0
"""A program that declares a default command (spec, section 8, "A line that
names no command"), the catalog of c/tests/default_surface.c word for word:
c/tests/test_cli.sh holds the two implementations to the same answers. Nothing
here writes: `save` plans and applies nothing.

Two variables serve the migration tests, as in C. DEFAULT_SURFACE_DEFAULT
names the default command (`show` when unset, `none` for no default), so that
the same catalog answers before and after a default is declared.
DEFAULT_SURFACE_TRACE names a file every handler appends its command to, the
one thing a handler writes: a refused line leaves it empty."""
import os
import pathlib
import sys

sys.path.insert(0, str(pathlib.Path(__file__).resolve().parent.parent))
import maelys_cli as cli  # noqa: E402


def trace(command: str) -> None:
    path = os.environ.get("DEFAULT_SURFACE_TRACE")
    if path:
        with open(path, "a", encoding="utf-8") as file:
            file.write(command + "\n")


def show(invocation: cli.Invocation) -> "tuple[dict, int]":
    trace("show")
    label = invocation.option("--label") or ""
    if label.startswith("!"):
        # A failure of the product's own, whose template its table translates.
        raise cli.failure("PRECONDITION_FAILED", "Label %s is reserved.", label,
                          hint="Choose a label that does not start with '!'.")
    return {"label": invocation.option("--label") or "", "level": invocation.option("--level") or "",
            "file": invocation.operands[0] if invocation.operands else ""}, cli.EXIT_OK


def listing(invocation: cli.Invocation) -> "tuple[dict, int]":
    trace("list")
    limit = invocation.option("--limit")
    return {"limit": "" if limit is None else str(limit)}, cli.EXIT_OK


def save(invocation: cli.Invocation) -> "tuple[dict, int]":
    trace("save")
    return {"mode": "apply" if invocation.apply else "plan", "changed": False}, cli.EXIT_OK


def watch(invocation: cli.Invocation) -> int:
    trace("watch")
    sys.stdout.write("watching\n")
    sys.stdout.flush()
    return cli.EXIT_OK


# French for part of the catalog, the table of c/tests/default_surface.c: the texts left out stay in English.
# The text for agents, as c/tests/default_surface.c declares it: a heading, an indented paragraph longer
# than a line and a blank line.
AGENT_GUIDANCE = ("FILES\n  default-surface reads no file of its own: what it shows is the file its line names, and nothing is kept between two runs.\n\nA label that starts with '!' is reserved.")

FRENCH = {
    'a program whose lines may name no command':
        'un programme dont les lignes peuvent ne nommer aucune commande',
    'Show a file, the default command.':
        "Montrer un fichier ; c'est la commande par défaut.",
    'List the entries.':
        'Lister les entrées.',
    'Save a text; plans by default.':
        'Enregistrer un texte ; planifie par défaut.',
    'File to show.':
        'Fichier à montrer.',
    'Label of what is shown.':
        'Étiquette de ce qui est montré.',
    'How many lines.':
        'Combien de lignes.',
    'Maximum number of entries.':
        "Nombre maximal d'entrées.",
    'Text to save.':
        'Texte à enregistrer.',
    'Label %s is reserved.':
        "L'étiquette %s est réservée.",
    "Choose a label that does not start with '!'.":
        "Choisissez une étiquette qui ne commence pas par '!'.",
    "A line that names no command shows a file: `default-surface -- <FILE>`.":
        "Une ligne qui ne nomme aucune commande montre un fichier : `default-surface -- <FILE>`.",
    "A *label* names what is shown.":
        "Une *étiquette* nomme ce qui est montré.",
    "Show a file.":
        "Montrez un fichier.",
    "Nothing is saved: `--apply` does it.":
        "Rien n'est enregistré : `--apply` le fait.",
    "Labels":
        "Étiquettes",
    "Show a file under a label.":
        "Montrer un fichier sous une étiquette.",
    "Plan the text: nothing is saved.":
        "Planifier le texte : rien n'est enregistré.",
    AGENT_GUIDANCE:
        "FICHIERS\n  default-surface ne lit aucun fichier qui lui soit propre : il montre le fichier que sa ligne nomme, et rien n'est gardé d'une exécution à l'autre.\n\nUne étiquette qui commence par '!' est réservée.",
}

NAMED = os.environ.get("DEFAULT_SURFACE_DEFAULT") or "show"

# A user guide with every kind of block (docs/user-guide.md), the one c/tests/default_surface.c declares:
# scripts/typescript-parity-check.py compares what describe says of it in the three runtimes.
USER_GUIDE = {
    "description": [
        "A line that names no command shows a file: `default-surface -- <FILE>`.",
        "A *label* names what is shown."
    ],
    "start": [
        {
            "text": "Show a file.",
            "example": "show#file",
            "result": "Its label and its level are printed."
        },
        {
            "text": "Plan a text.",
            "example": "save#plan",
            "result": "Nothing is saved: `--apply` does it."
        },
        {
            "text": "Give a label its color.",
            "literal": {
                "role": "file",
                "title": "~/.config/default-surface/labels.conf",
                "language": "ini",
                "text": "[label draft]\ncolor = blue\n"
            },
            "result": "`default-surface show notes.txt --label draft` then shows it in blue."
        }
    ],
    "sections": [
        {
            "id": "labels",
            "title": "Labels",
            "blocks": [
                {
                    "kind": "definition",
                    "term": "label",
                    "text": "A name for what is shown, written after `--label`."
                },
                {
                    "kind": "keys",
                    "keys": "q",
                    "text": "Quits."
                },
                {
                    "kind": "example",
                    "example": "show#labelled",
                    "result": "The label is `draft`."
                },
                {
                    "kind": "literal",
                    "role": "file",
                    "title": "~/.config/default-surface/labels.conf",
                    "language": "ini",
                    "text": "[label draft]\ncolor = blue\n"
                },
                {
                    "kind": "literal",
                    "role": "input",
                    "language": "sh",
                    "text": "cat notes.txt\n"
                },
                {
                    "kind": "literal",
                    "role": "output",
                    "text": "label: draft\n"
                },
                {
                    "kind": "see",
                    "section": "saving"
                },
                {
                    "kind": "see",
                    "command": "save"
                }
            ]
        },
        {
            "id": "saving",
            "title": "Saving",
            "blocks": [
                {
                    "kind": "paragraph",
                    "text": "A text is planned first, then saved. 2 \\* 3 \\< 7."
                },
                {
                    "kind": "example",
                    "example": "save#apply"
                }
            ]
        }
    ],
    "commands": [
        {
            "command": "show",
            "usage": [
                "`--label` names what is shown; `--count` and `--level` shape it."
            ],
            "groups": [
                {
                    "title": "Name",
                    "options": [
                        "--label"
                    ]
                },
                {
                    "title": "Shape",
                    "options": [
                        "--count",
                        "--level"
                    ]
                }
            ]
        }
    ]
}

PROGRAM = cli.Program("default-surface", "Default surface", "1.0.0", [
    cli.read("show", "show", "Show a file, the default command.", show,
             operands=[cli.operand("FILE", "File to show.", required=False)],
             options=[cli.option("--label", "Label of what is shown.", cli.argument("TEXT")),
                      cli.option("--count", "How many lines.", cli.argument("N", "unsigned", minimum=1, maximum=10)),
                      cli.option("--level", "Level of detail.", cli.argument("VALUE", "choice", choices=["low", "high"]))],
             examples=[cli.example("show notes.txt", "Show a file.", key="file"),
                       cli.example("show notes.txt --label draft", "Show a file under a label.", key="labelled")]),
    cli.read("list", "list", "List the entries.", listing,
             options=[cli.option("--limit", "Maximum number of entries.",
                                 cli.argument("N", "unsigned", minimum=0, maximum=1000))],
             examples=[cli.example("list --limit 3", "The first three entries.")]),
    cli.transaction("save", "save", "Save a text; plans by default.", save,
                    options=[cli.option("--content", "Text to save.", cli.argument("TEXT"), required=True)],
                    examples=[cli.example("save --content hello", "Plan the text: nothing is saved.", key="plan"),
                              cli.example("save --content hello --apply", "Save it.", key="apply")],
                    schema={"type": "object", "required": ["mode", "changed"]}),
    cli.stream("watch", "watch", "Watch the entries on stdout.", watch),
], guide="a program whose lines may name no command", default_command=None if NAMED == "none" else NAMED,
    help_palette={"heading": "1;34", "command": "36", "option": "33", "placeholder": "4", "example": "32"},
    translations={"fr": FRENCH}, user_guide=USER_GUIDE, agent_guidance=AGENT_GUIDANCE)

if __name__ == "__main__":
    sys.exit(PROGRAM.main(sys.argv[1:]))
