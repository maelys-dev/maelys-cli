#!/usr/bin/env python3
# SPDX-License-Identifier: MPL-2.0
"""maelys-hello-py: the reference product of the Python framework.

The same four commands as c/examples/hello/main.c, on maelys_cli.py: a read
with typed options, a read that echoes every value kind, a transaction that
plans and writes with --apply, and a records command. The conformance kit
of agent-cli-spec runs against it in `make check`.
"""
from __future__ import annotations

import os
import pathlib
import sys

sys.path.insert(0, str(pathlib.Path(__file__).resolve().parent.parent))
import maelys_cli as cli  # noqa: E402

VERSION = "0.1.0"


def greet(invocation: cli.Invocation):
    name = invocation.operands[0]
    times = invocation.option("--times")
    if invocation.flag("--trace"):
        invocation.program.warn(f"greet: name={name} times={times} shout={invocation.flag('--shout')}")
    invocation.detail(f"greeting {name} {times} time(s)")
    invocation.show_progress(f"greeting {name}")
    invocation.progress_done()
    greeting = f"Hello, {name}!"
    if invocation.flag("--shout"):
        greeting = greeting.upper()
    return {"greeting": greeting, "times": times, "lines": [greeting] * times}, cli.EXIT_OK


def limits(invocation: cli.Invocation):
    data = {"memory": invocation.option("--memory"), "wallTimeMs": invocation.option("--wall-time"),
            "level": invocation.option("--level"), "offset": invocation.option("--offset"),
            "digest": invocation.option("--digest"), "tags": invocation.option("--tag", []),
            "strict": invocation.flag("--strict"), "lenient": invocation.flag("--lenient")}
    return data, cli.EXIT_OK


NOTE_MAXIMUM_SIZE = 1 << 20  # the largest note whose content the fingerprint reads back


def note_write(invocation: cli.Invocation):
    path = invocation.operands[0]
    content = invocation.option("--content")
    exists = os.path.lexists(path)
    if exists and not invocation.flag("--replace"):
        raise cli.Failure("PRECONDITION_FAILED", f"{path} already exists.",
                          "Add --replace to replace it, or choose another file.")
    # The fingerprint of the plan, entry for entry the one maelys-hello
    # computes: the action (which path, which content, replacing or not) and
    # the state it would touch (what is at the path now).
    try:
        fingerprint = cli.Fingerprint().add("path", path).add("content", content) \
            .add("replace", "true" if invocation.flag("--replace") else "false") \
            .add_file("target", path, NOTE_MAXIMUM_SIZE).finish()
    except OSError as error:
        raise cli.file_failure(error, path) from None
    invocation.expect(fingerprint)
    plan = {"mode": "plan", "path": path, "bytes": len(content.encode("utf-8")),
            "action": "replace" if exists else "create", "fingerprint": fingerprint}
    if not invocation.apply:
        return plan, cli.EXIT_OK
    try:
        cli.write_file_atomic(path, content.encode("utf-8"), 0o644,
                              cli.WRITE_REPLACE if invocation.flag("--replace") else cli.WRITE_NO_REPLACE)
    except OSError as error:
        raise cli.file_failure(error, path) from None
    plan["mode"] = "apply"
    return plan, cli.EXIT_OK


def listing(invocation: cli.Invocation):
    limit = invocation.option("--limit")
    samples = [{"name": "alpha", "size": 1}, {"name": "beta", "size": 2}, {"name": "gamma", "size": 3}]
    records = samples[:limit]
    return {"count": len(records), "records": records}, cli.EXIT_OK


def check(invocation: cli.Invocation):
    """A validation: exit 2 reports the violations it found, in data."""
    words = invocation.operands
    violations = [{"word": word, "reason": "not lowercase"} for word in words if word != word.lower()]
    return {"valid": not violations, "violations": violations}, (cli.EXIT_VIOLATIONS if violations else cli.EXIT_OK)


LEVELS = ["low", "high"]
# The user guide (docs/user-guide.md): how the program is used, said once and rendered by the help, the manual
# page and the MDX page. It names the examples below by their keys and copies no command line. The declaration is
# the object describe carries as x-maelys-guide; c/examples/hello/main.c and typescript/examples/hello.mjs declare
# the same guide, word for word.
USER_GUIDE = {
    "description": [
        "This program shows what a program built on maelys-cli does: it greets, lists records and writes a note, and every command answers in text or in JSON.",
        "A command that changes something shows a *plan* first: what it would do, and nothing done. `--apply` does it."
    ],
    "start": [
        {
            "text": "Greet someone.",
            "example": "greet#first",
            "result": "The greeting is `Hello, Ada!`."
        },
        {
            "text": "Plan a note.",
            "example": "note.write#plan",
            "result": "It says what it would write. No file is created."
        },
        {
            "text": "Write it.",
            "example": "note.write#apply",
            "result": "The file holds `hello`."
        }
    ],
    "sections": [
        {
            "id": "plans",
            "title": "Plans and applications",
            "blocks": [
                {
                    "kind": "definition",
                    "term": "plan",
                    "text": "What a command would change, shown before anything changes."
                },
                {
                    "kind": "example",
                    "example": "note.write#plan",
                    "result": "Nothing is written until `--apply` is added."
                },
                {
                    "kind": "see",
                    "command": "note.write"
                }
            ]
        },
        {
            "id": "json",
            "title": "Reading the answers in JSON",
            "blocks": [
                {
                    "kind": "paragraph",
                    "text": "`--format json` gives one object; `--format jsonl` gives one object per record."
                },
                {
                    "kind": "example",
                    "example": "list#first-two",
                    "result": "Two lines, each a record."
                },
                {
                    "kind": "see",
                    "section": "plans"
                }
            ]
        }
    ],
    "commands": [
        {
            "command": "limits",
            "usage": [
                "Every option is optional and is echoed with the type the catalog gives it. `--strict` needs `--level`; `--lenient` excludes `--strict`."
            ],
            "groups": [
                {
                    "title": "Ceilings",
                    "options": [
                        "--memory",
                        "--wall-time"
                    ]
                },
                {
                    "title": "Checks",
                    "options": [
                        "--level",
                        "--strict",
                        "--lenient",
                        "--digest"
                    ]
                }
            ]
        }
    ]
}

PROGRAM = cli.Program("maelys-hello-py", "Maelys Hello (Python)", VERSION, [
    cli.read("greet", "greet", "Greet someone.", greet,
             operands=[cli.operand("NAME", "Person or system to greet.")],
             options=[cli.flag("--shout", "Render the greeting in capitals."),
                      cli.option("--times", "Repeat the greeting.", cli.argument("N", "unsigned", minimum=1, maximum=10),
                                 default="1"),
                      cli.flag("--trace", "Report the parsed input on stderr; diagnostics.", hidden=True)],
             examples=[cli.example("greet Ada", "Greet Ada.", key="first"),
                       cli.example("greet Ada --shout --times 2", "Greet her twice, in capitals.")],
             schema={"type": "object", "required": ["greeting", "times", "lines"],
                     "properties": {"greeting": {"type": "string"}, "times": {"type": "integer"},
                                    "lines": {"type": "array", "items": {"type": "string"}}}}),
    cli.read("limits", "limits", "Echo typed option values.", limits,
             options=[cli.option("--memory", "Memory ceiling; K/M/G accepted.", cli.argument("BYTES", "size", minimum=1)),
                      cli.option("--wall-time", "Wall-clock budget with its unit.", cli.argument("DURATION", "duration")),
                      cli.option("--level", "Verbosity level.", cli.argument("VALUE", "choice", LEVELS), default="low"),
                      cli.option("--offset", "Signed adjustment.", cli.argument("N", "integer", minimum=-100, maximum=100)),
                      cli.option("--digest", "Expected SHA-256 digest.", cli.argument("HEX", "hex", digits=64)),
                      cli.option("--tag", "Free label; repeatable.", cli.argument("TEXT", "string"), repeatable=True),
                      cli.flag("--strict", "Refuse defaults.", requires=("--level",)),
                      cli.flag("--lenient", "Accept defaults.", conflicts_with=("--strict",))],
             examples=[cli.example("limits --level high --memory 512M --tag build --tag nightly",
                                   "Echo four typed values, one option being repeated.")],
             schema={"type": "object"}),
    cli.transaction("note.write", "note write", "Store a note in a file.", note_write,
                    operands=[cli.operand("FILE", "Destination file; never replaced without --replace.", kind="path")],
                    options=[cli.option("--content", "Text to store.", cli.argument("TEXT", "string"), required=True),
                             cli.flag("--replace", "Allow replacing an existing file.")],
                    expect=True,
                    examples=[cli.example("note write /tmp/note.txt --content hello",
                                          "Plan the note: nothing is written.", key="plan"),
                              cli.example("note write /tmp/note.txt --content hello --apply", "Write it.",
                                          key="apply")],
                    schema={"type": "object", "required": ["mode", "path", "bytes", "action", "fingerprint"]}),
    cli.records("list", "list", "List sample records.", listing,
                options=[cli.option("--limit", "Maximum number of records.", cli.argument("N", "unsigned", minimum=0, maximum=1000),
                                    default="1000")],
                examples=[cli.example("list --limit 2 --format jsonl",
                                      "The first two records, one JSON object per line.", key="first-two")],
                schema={"type": "object", "required": ["count", "records"]}),
    cli.read("check", "check", "Check that every word is lowercase; exit 2 lists the others.", check,
             operands=[cli.operand("WORD", "Words to check.", required=False, variadic=True)],
             schema={"type": "object", "required": ["valid", "violations"]}),
], guide="reference product of the Python framework", user_guide=USER_GUIDE)

if __name__ == "__main__":
    sys.exit(PROGRAM.main())
