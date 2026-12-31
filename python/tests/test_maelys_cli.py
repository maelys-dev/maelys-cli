# SPDX-License-Identifier: MPL-2.0
"""Contract surface of maelys_cli.py, from the inside: the causal order of
refusals, the value kinds, plan and apply, the envelopes and exit codes.
The conformance kit of agent-cli-spec checks the same program from the
outside in `make check`."""
from __future__ import annotations

import contextlib
import errno
import io
import json
import os
import pathlib
import re
import shutil
import stat
import subprocess
import sys
import tempfile
import unittest

HERE = pathlib.Path(__file__).resolve().parent
sys.path.insert(0, str(HERE.parent))
sys.path.insert(0, str(HERE.parent / "examples"))
import maelys_cli as cli  # noqa: E402
import hello  # noqa: E402


def run(*argv: str, env: dict | None = None) -> tuple[int, str, str]:
    out, err = io.StringIO(), io.StringIO()
    saved = dict(os.environ)
    os.environ.pop("MAELYS_CLI_FORMAT", None)
    os.environ["NO_COLOR"] = "1"
    os.environ.update(env or {})
    try:
        with contextlib.redirect_stdout(out), contextlib.redirect_stderr(err):
            code = hello.PROGRAM.main(list(argv))
    finally:
        os.environ.clear()
        os.environ.update(saved)
    return code, out.getvalue(), err.getvalue()


def failure(*argv: str) -> tuple[int, dict]:
    code, out, err = run(*argv, "--json")
    assert out == "", out
    return code, json.loads(err)["error"]


def _unknown_person(invocation: cli.Invocation) -> "tuple[dict, int]":
    raise cli.failure("NOT_FOUND", "Nobody is called %s here, among %zu people.", "xavier", 3,
                      hint="Choose another name.")


LANGUAGE_FR = {
    "Greets people.": "Salue les gens.",
    "Greet someone.": "Salue quelqu'un.",
    "How many times.": "Combien de fois.",
    "Nobody is called %s here, among %zu people.": "Personne ne s'appelle %s ici, parmi %zu personnes.",
    "Choose another name.": "Choisissez un autre nom.",
}


def language_program(translations: "dict | None" = None) -> cli.Program:
    """The catalog of c/tests/test_app.c's language_app, word for word."""
    return cli.Program("prog", "Test Product", "9.9.9", [
        cli.read("greet", "greet", "Greet someone.", _unknown_person,
                 options=[cli.option("--times", "How many times.", cli.argument("N", "unsigned", minimum=1, maximum=5)),
                          cli.flag("--loud", "Shout it.")]),
        cli.read("wave", "wave", "Wave at someone.", lambda invocation: ({}, cli.EXIT_OK)),
    ], guide="Greets people.", translations={"fr": LANGUAGE_FR} if translations is None else translations)


def run_in(program: cli.Program, *argv: str, **locale: "str | None") -> "tuple[int, str, str]":
    """`program` run with LC_ALL, LC_MESSAGES and LANG as given, absent when None."""
    out, err = io.StringIO(), io.StringIO()
    saved = dict(os.environ)
    for name in ("MAELYS_CLI_FORMAT", "LC_ALL", "LC_MESSAGES", "LANG", "LANGUAGE"):
        os.environ.pop(name, None)
    os.environ["NO_COLOR"] = "1"
    os.environ.update({name: value for name, value in
                       (("LC_ALL", locale.get("lc_all")), ("LC_MESSAGES", locale.get("lc_messages")),
                        ("LANG", locale.get("lang"))) if value is not None})
    try:
        with contextlib.redirect_stdout(out), contextlib.redirect_stderr(err):
            code = program.main(list(argv))
    finally:
        os.environ.clear()
        os.environ.update(saved)
    return code, out.getvalue(), err.getvalue()


class Languages(unittest.TestCase):
    """The language of human text, as c/tests/test_app.c's test_languages and test_invalid_languages."""

    def test_help_values_and_streams(self) -> None:
        """What the help of a command says of values and of global options, as C: an operand that takes one
        of a few words names them, and so does an option that names its value, where one that names none
        spells them in its label; a stream names the global options it takes and the six the parser refuses
        on it; a delegate reads none and says so; any other command is sent to --format and the others."""
        # Three hundred words, as the C test declares them: a list read whole in a label and in a sentence.
        many = [letter + f"{number:02d}" for letter in "abc" for number in range(100)]
        program = cli.Program("prog", "P", "1", [
            cli.read("pick", "pick", "Choices.", lambda i: ({}, 0), operands=[
                cli.operand("SHELL", "Shell.", kind="choice", choices=["bash", "zsh"]),
                cli.operand("NOTE", "Note.", required=False)], options=[
                cli.option("--as", "Named.", cli.argument("KIND", "choice", choices=["bash", "zsh"]),
                           default="bash"),
                cli.option("--bare", "Bare.", cli.argument("VALUE", "choice", choices=["bash", "zsh"])),
                cli.option("--text", "Text.", cli.argument("TEXT")),
                cli.option("--solo", "Solo.", conflicts_with=("NOTE",)),
                cli.option("--both", "Both.", requires=("--solo", "--text"), conflicts_with=("--as",))]),
            cli.stream("pipe", "pipe", "Pipe.", lambda i: 0),
            cli.external("hand", "hand", "Hand over.", lambda i: 0),
            cli.read("many", "many", "Many.", lambda i: ({}, 0), operands=[
                cli.operand("WORD", "Word.", kind="choice", choices=many)], options=[
                cli.option("--named", "Named.", cli.argument("KIND", "choice", choices=many)),
                cli.option("--bare", "Bare.", cli.argument("VALUE", "choice", choices=many))]),
        ], translations={"fr": {}})
        general = "for --format, --json, --compact, --non-interactive"
        _, out, _ = run_in(program, "help", "pick")
        self.assertIn("  SHELL  Shell. One of: bash, zsh.\n", out)
        self.assertIn("  NOTE   Note. Optional.\n", out)
        self.assertIn("  --as KIND        Named. One of: bash, zsh. Default: bash.\n", out)
        self.assertIn("  --bare bash|zsh  Bare.\n", out)
        self.assertIn("  --text TEXT      Text.\n", out)
        # An operand is named as the usage writes it, an option with its dashes, as C.
        self.assertIn("  --solo           Solo. Conflicts with NOTE.\n", out)
        self.assertIn("  --both           Both. Requires --solo. Requires --text. Conflicts with --as.\n", out)
        self.assertNotIn("--NOTE", out)
        self.assertIn(general, out)
        # The named value takes what the sentence names, and nothing else.
        self.assertEqual(run_in(program, "pick", "bash", "--as", "zsh")[0], 0)
        self.assertEqual(run_in(program, "pick", "bash", "--as", "fish")[0], 1)
        _, out, _ = run_in(program, "help", "pipe")
        self.assertIn("GLOBAL OPTIONS\n  Run 'prog --help' for --non-interactive, --color, --progress, --verbose and\n"
                      "  --lang. A stream owns stdout: --format, --json, --compact, --pretty, --pager\n"
                      "  and --field are refused.\n", out)
        # The six the help names are the six the parser refuses, each alone.
        for words in (["--format", "json"], ["--json"], ["--compact"], ["--pretty"], ["--pager", "never"],
                      ["--field", "x"]):
            code, _, err = run_in(program, "pipe", *words)
            self.assertEqual(code, 1, words)
            # In C's words, and the hint with them: one text in the three runtimes.
            self.assertIn("'pipe' is a stream command and does not support CLI output "
                          "rendering.", err)
            self.assertIn("Remove rendering flags; stdout is reserved for the declared protocol stream.", err)
        _, out, _ = run_in(program, "help", "many")
        label = out[out.index("  --bare a00|a01|"):]
        self.assertIn("|b99|c00|", label)
        self.assertIn("|c98|c99\n", label)
        for start in ("Named. One of: a00, a01,", "Word. One of: a00, a01,"):
            sentence = out[out.index(start):]
            self.assertIn("b49,", sentence)
            self.assertIn("c99.\n", sentence)
        # A delegate reads no global option: every word after its pattern is the other program's.
        _, out, _ = run_in(program, "help", "hand")
        self.assertNotIn("A stream owns stdout", out)
        self.assertNotIn("Run 'prog --help'", out)
        self.assertIn("GLOBAL OPTIONS\n  None is read: every word after 'prog hand' goes to the other program, --help\n"
                      "  and --format included.\n", out)
        _, out, _ = run_in(program, "help", "pick", lang="fr_FR.UTF-8")
        self.assertIn("  SHELL  Shell. Au choix : bash, zsh.\n", out)
        self.assertIn("Named. Au choix : bash, zsh.", out)
        self.assertIn("Solo. Incompatible avec NOTE.", out)
        self.assertIn("Exige --solo. Exige --text. Incompatible avec --as.", out)
        _, out, _ = run_in(program, "help", "hand", lang="fr_FR.UTF-8")
        self.assertIn("Aucune n'est lue", out)
        self.assertIn("'prog hand'", out)
        _, out, _ = run_in(program, "help", "pipe", lang="fr_FR.UTF-8")
        self.assertIn("Un flux possède stdout", out)
        self.assertIn("--field sont refusées", " ".join(out.split()))

    def test_help_and_failures_in_french(self) -> None:
        program = language_program()
        code, out, _ = run_in(program, "--help", lang="fr_FR.UTF-8")
        self.assertEqual(code, 0)
        for text in ("UTILISATION", "COMMANDES", "Salue les gens.", "Salue quelqu'un.", "Wave at someone.",
                     "OPTIONS GLOBALES", "Aussi :"):
            self.assertIn(text, out)
        self.assertNotIn("USAGE", out)
        _, out, _ = run_in(program, "greet", "--help", lang="fr_FR.UTF-8")
        for text in ("Combien de fois.", "Shout it.", "Lancez 'prog --help'"):
            self.assertIn(text, out)
        # --lang on the line of `COMMAND --help` chooses the language as it does on `help COMMAND`, before
        # --help or after it: the help invocation the line becomes keeps the language it asked for.
        _, asked, _ = run_in(program, "help", "greet", "--lang", "fr")
        self.assertIn("UTILISATION", asked)
        for words in (("greet", "--help", "--lang", "fr"), ("greet", "--lang", "fr", "--help")):
            self.assertEqual(run_in(program, *words)[1], asked, words)
        code, _, err = run_in(program, "greet", lang="fr_FR.UTF-8")
        self.assertEqual(code, 1)
        self.assertIn("prog: [NOT_FOUND] Personne ne s'appelle xavier ici, parmi 3 personnes.\n", err)
        self.assertIn("\nConseil : Choisissez un autre nom.\n", err)
        _, _, err = run_in(program, "greet", "--times", "9", lang="fr_FR.UTF-8")
        self.assertIn("[VALIDATION_FAILED] L'option --times doit être entre 1 et 5, et non 9.", err)

    def test_the_first_source_decides(self) -> None:
        program = language_program()
        french, english = "Personne ne s'appelle", "Nobody is called xavier here"
        for locale, wanted in (({"lang": "fr_CA.UTF-8"}, french), ({"lc_all": "C", "lang": "fr_FR.UTF-8"}, english),
                               ({"lc_messages": "de_DE.UTF-8", "lang": "fr_FR.UTF-8"}, english),
                               ({"lc_all": "", "lc_messages": "", "lang": "fr_FR.UTF-8"}, french),
                               ({"lc_messages": "fr_FR", "lang": "en_US"}, french), ({"lang": "POSIX"}, english),
                               ({}, english)):
            self.assertIn(wanted, run_in(program, "greet", **locale)[2], locale)
        # A product that declares no language is English, whatever the locale.
        _, out, _ = run_in(hello.PROGRAM, "--help", lang="fr_FR.UTF-8")
        self.assertIn("USAGE", out)
        self.assertNotIn("UTILISATION", out)

    def test_machine_forms_do_not_change(self) -> None:
        program = language_program()
        for argv in (("greet", "--format", "json"), ("describe", "--format", "json"), ("version", "--format", "json"),
                     ("help", "--field", "commands"), ("greet", "--times", "9", "--json")):
            french = run_in(program, *argv, lang="fr_FR.UTF-8")
            self.assertEqual(french, run_in(program, *argv, lang="C"), argv)
            if argv[0] != "describe":   # which carries the tables themselves, the same in every language
                self.assertNotIn("Salue", french[1] + french[2])
        # help --json carries the text a person reads, plain, in the language.
        _, out, _ = run_in(program, "help", "--field", "text", lang="fr_FR.UTF-8")
        self.assertIn("UTILISATION", out)
        self.assertNotIn("\033", out)

    def test_lang_and_the_variable(self) -> None:
        program = language_program()
        french, english = "Personne ne s'appelle", "Nobody is called xavier here"
        self.assertIn(french, run_in(program, "greet", "--lang", "FR-ca", lc_all="C")[2])
        err = run_in(program, "greet", "--lang", "zz", lc_all="fr_FR.UTF-8")[2]
        self.assertIn(english, err)
        self.assertIn("\nHint: Choose another name.\n", err)
        code, _, err = run_in(program, "version", "--lang", "en_US", "--json")
        self.assertEqual((code, json.loads(err)["error"]["code"]), (1, "VALIDATION_FAILED"))
        saved = dict(os.environ)
        try:
            os.environ["MAELYS_CLI_LANG"] = "fr"
            self.assertIn(french, run_in(program, "greet", lc_all="C")[2])
            self.assertIn(english, run_in(program, "greet", "--lang", "en")[2])
            os.environ["MAELYS_CLI_LANG"] = "fr_FR"
            self.assertIn(english, run_in(program, "greet", lang="fr_FR.UTF-8")[2])
        finally:
            os.environ.clear()
            os.environ.update(saved)
        self.assertEqual(run_in(program, "version", "--field", "lang")[1], "en\n")

    def test_canonical_language(self) -> None:
        """A product written in French with an English table, as c/tests/test_app.c's french_app."""
        def personne(invocation: cli.Invocation) -> "tuple[dict, int]":
            raise cli.failure("NOT_FOUND", "Personne ne s'appelle %s ici.", "xavier", hint="Choisissez un autre nom.")

        program = cli.Program("prog", "Test Product", "9.9.9", [
            cli.read("salue", "salue", "Saluer quelqu'un.", personne,
                     options=[cli.option("--fois", "Combien de fois.",
                                         cli.argument("N", "unsigned", minimum=1, maximum=5))]),
            cli.read("agite", "agite", "Agiter la main.", lambda invocation: ({}, cli.EXIT_OK)),
        ], guide="Salue les gens.", canonical_language="fr",
            translations={"en": {"Salue les gens.": "Greets people.", "Saluer quelqu'un.": "Greet someone.",
                                 "Personne ne s'appelle %s ici.": "Nobody is called %s here."}})
        for locale in ({}, {"lc_all": "C"}, {"lc_all": "de_DE.UTF-8"}, {"lc_all": "fr_CA.UTF-8"}):
            out = run_in(program, "--help", **locale)[1]
            for text in ("UTILISATION", "Saluer quelqu'un.", "OPTIONS GLOBALES"):
                self.assertIn(text, out, locale)
            self.assertNotIn("USAGE", out)
        err = run_in(program, "salue", lc_all="C")[2]
        self.assertIn("prog: [NOT_FOUND] Personne ne s'appelle xavier ici.\n", err)
        self.assertIn("\nConseil : Choisissez un autre nom.\n", err)
        self.assertIn("L'option --fois doit être entre 1 et 5, et non 9.", run_in(program, "salue", "--fois", "9")[2])
        out = run_in(program, "--help", "--lang", "en-GB")[1]
        for text in ("USAGE", "Greet someone.", "Agiter la main.", "GLOBAL OPTIONS"):
            self.assertIn(text, out)
        err = run_in(program, "salue", "--lang", "en")[2]
        self.assertIn("Nobody is called xavier here.", err)
        self.assertIn("\nHint: Choisissez un autre nom.\n", err)
        self.assertEqual(run_in(program, "version", "--field", "lang")[1], "fr\n")
        describe = run_in(program, "describe", "--json")
        self.assertEqual(describe, run_in(program, "describe", "--json", "--lang", "en"))
        self.assertEqual(json.loads(describe[1])["data"]["x-maelys-translations"]["canonical"], "fr")
        self.assertEqual(run_in(program, "salue", "--json")[2], run_in(program, "salue", "--json", "--lang", "en")[2])
        with self.assertRaises(ValueError) as caught:
            cli.Program("prog", "P", "1", [], canonical_language="fr", translations={"fr-CA": {"a": "b"}})
        self.assertIn("is the canonical language fr, which has no table", str(caught.exception))
        with self.assertRaises(ValueError) as caught:
            cli.Program("prog", "P", "1", [], canonical_language="fr_FR")
        self.assertIn("canonical language 'fr_FR' is not a well-formed", str(caught.exception))

    def test_describe_carries_the_tables(self) -> None:
        program = language_program()
        catalog = json.loads(run_in(program, "describe", "--json")[1])["data"]
        self.assertEqual(catalog["x-maelys-translations"],
                         {"version": 1, "canonical": "en", "languages": {"fr": LANGUAGE_FR}})
        summary = json.loads(run_in(program, "describe", "--summary", "--json")[1])["data"]
        self.assertNotIn("x-maelys-translations", summary)
        self.assertNotIn("x-maelys-translations", json.loads(run("describe", "--json")[1])["data"])

    def test_details_and_warnings_are_translated(self) -> None:
        program = language_program({"fr": {**LANGUAGE_FR, "Read %zu files.": "%zu fichiers lus.",
                                           "Disk almost full.": "Disque presque plein."}})
        saved = dict(os.environ)
        os.environ["LANG"] = "fr_FR.UTF-8"
        os.environ.pop("LC_ALL", None)
        os.environ.pop("LC_MESSAGES", None)
        err = io.StringIO()
        try:
            program._resolve_language()
            with contextlib.redirect_stderr(err):
                program.warn("Read %zu files.", 4)
                program.warn("Disk almost full.")
                program.warn("Disk %s.", "full")
        finally:
            os.environ.clear()
            os.environ.update(saved)
        self.assertEqual(err.getvalue(), "prog: warning: 4 fichiers lus.\nprog: warning: Disque presque plein.\n"
                                         "prog: warning: Disk full.\n")

    def test_failure_keeps_its_template(self) -> None:
        made = cli.failure("NOT_FOUND", "%s of %zu at %5.1f%%", "a", 3, 2.5, hint="h")
        self.assertEqual((made.message, made.template, made.arguments, made.hint),
                         ("a of 3 at   2.5%", "%s of %zu at %5.1f%%", ["a", "3", "  2.5"], "h"))
        with self.assertRaises(TypeError):
            cli.failure("NOT_FOUND", "%s and %s", "one")
        # A message assembled before it reaches the framework is translated only when a table names it whole.
        program = language_program({"fr": {"Nothing here.": "Rien ici."}})
        program._language = "fr"
        self.assertEqual(program._human_failure(cli.Failure("NOT_FOUND", "Nothing here.")), ("Rien ici.", ""))
        self.assertEqual(program._human_failure(cli.Failure("NOT_FOUND", "Nothing there.")), ("Nothing there.", ""))

    def test_invalid_tables_are_refused(self) -> None:
        keeps = {"Greet someone.": "Salue quelqu'un."}
        for translations, detail in (({"fr_FR": keeps}, "is not a well-formed language tag"),
                                     ({"en-GB": keeps}, "is the canonical language en, which has no table"),
                                     ({"fr": keeps, "FR": keeps}, "is declared twice"),
                                     ({"fr": ["not a table"]}, "is not a table of texts"),
                                     ({"fr": {"Nobody is called %s here.": "Personne ici."}},
                                      "without its conversions, in order"),
                                     ({"fr": {"%s and %zu.": "%zu et %s."}}, "without its conversions, in order"),
                                     ({"fr": {"Greet someone.": "Salue\tquelqu'un."}}, "holds a control character"),
                                     ({"fr": {"Greet someone.": ""}}, "is empty"),
                                     ({"fr-FR-x-a": keeps}, "is not a well-formed language tag"),
                                     ({}, "declared incorrectly")):
            with self.assertRaises(ValueError) as caught:
                language_program(translations)
            self.assertIn(detail, str(caught.exception), translations)


class Contract(unittest.TestCase):
    def test_success_envelope_and_exit_codes(self) -> None:
        code, out, err = run("greet", "World", "--json", "--compact")
        self.assertEqual((code, err), (0, ""))
        body = json.loads(out)
        self.assertEqual(body["contract"], "agent-cli/v2")
        self.assertEqual((body["command"], body["ok"], body["exitCode"]), ("greet", True, 0))
        self.assertEqual(body["data"]["greeting"], "Hello, World!")
        code, out, _ = run("check", "Ab", "cd", "--format", "json")
        self.assertEqual(code, 2)
        self.assertTrue(json.loads(out)["ok"])

    def test_causal_order_of_refusals(self) -> None:
        self.assertEqual(failure("nope")[1]["code"], "INVALID_COMMAND")
        code, _, error_text = run("bad\x1b[2J\nline\x9b\u061c\u200e\u200f\u202e")
        self.assertEqual(code, 1)
        self.assertIn("bad\\x1b[2J\\nline\\x9b\\u061c\\u200e\\u200f\\u202e", error_text)
        self.assertNotIn("\x1b", error_text)
        self.assertNotIn("\x9b", error_text)
        self.assertNotIn("\u061c", error_text)
        self.assertNotIn("\u200e", error_text)
        self.assertNotIn("\u200f", error_text)
        self.assertNotIn("\u202e", error_text)
        self.assertEqual(failure("greet", "x", "--bogus")[1]["code"], "VALIDATION_FAILED")
        code, error = failure("greet", "x", "--shout", "--shout")
        self.assertIn("twice", error["message"])
        self.assertEqual(failure("greet", "x", "--times", "0")[1]["message"], "Option --times must be between 1 and 10, not 0.")
        self.assertEqual(failure("limits", "--strict")[1]["message"], "Option --strict requires --level.")
        self.assertIn("conflicts with --strict", failure("limits", "--level", "low", "--strict", "--lenient")[1]["message"])
        self.assertIn("required", failure("note", "write", "f")[1]["message"])
        self.assertIn("Operands do not match", failure("greet")[1]["message"])
        code, out, err = run("greet", "x", "--format", "jsonl")
        self.assertEqual((code, out), (1, ""))
        self.assertIn("jsonl", err)

    def test_value_kinds(self) -> None:
        code, out, _ = run("limits", "--memory", "4K", "--wall-time", "2m", "--level", "high", "--offset", "-5",
                           "--digest", "a" * 64, "--tag", "x", "--tag", "y", "--json")
        data = json.loads(out)["data"]
        self.assertEqual((data["memory"], data["wallTimeMs"], data["level"], data["offset"]), (4096, 120000, "high", -5))
        self.assertEqual(data["tags"], ["x", "y"])
        for argv in (("limits", "--memory", "4X"), ("limits", "--wall-time", "5"), ("limits", "--level", "loud"),
                     ("limits", "--offset", "101"), ("limits", "--digest", "zz"), ("limits", "--digest", "a" * 63)):
            self.assertEqual(failure(*argv)[1]["code"], "VALIDATION_FAILED", argv)

    def test_a_word_that_starts_with_one_dash(self) -> None:
        """There is no short option (spec, section 8): before `--` such a word is refused at its turn, in
        the name of the command the line resolved; `-` alone and anything after `--` are operands; and it
        names no command. The module refused it while splitting the line, in the name of no command."""
        def named(*argv: str) -> tuple:
            code, out, err = run(*argv, env={"MAELYS_CLI_FORMAT": "json"})
            body = json.loads(err)
            return code, out, body["command"], body["error"]["code"]
        for argv, command in ((("greet", "-x"), "greet"), (("greet", "kit", "-x"), "greet"), (("version", "-h"), "version"),
                              (("help", "-x"), "help"), (("note", "write", "kit", "--content", "kit", "-x"), "note.write")):
            self.assertEqual(named(*argv), (1, "", command, "VALIDATION_FAILED"), argv)
        self.assertIn("--bogus", json.loads(run("greet", "--bogus", "-x", env={"MAELYS_CLI_FORMAT": "json"})[2])["error"]["message"])
        for argv in (("-x",), ("-h",), ("-x", "--help"), ("nope", "-x")):
            self.assertEqual(named(*argv)[2:], ("unknown", "INVALID_COMMAND"), argv)
        self.assertEqual(run("greet", "-", "--json", "--compact")[0], 0)
        self.assertEqual(json.loads(run("greet", "--json", "--", "-5")[1])["data"]["greeting"], "Hello, -5!")

    def test_help_names_unbroken(self) -> None:
        """The line that names the commands this build cannot run never breaks a name of several words
        (C: test_help_names_unbroken)."""
        gone = cli.Program("prog", "P", "1", [
            cli.read(f"{a}.{b}", f"{a} {b}", "X.", lambda i: ({}, 0), unavailable="absent")
            for a, b in (("record", "start"), ("record", "stop"), ("record", "status"), ("capture", "screen"),
                         ("bridge", "relay"), ("watch", "inventory"))])
        guide = gone.guide()
        self.assertIn("\n  Not available in this build: record start, record stop,", guide)
        for line in guide.splitlines():
            self.assertFalse(line.endswith((" record", " capture", " bridge", " watch")), line)

    def test_synopsis_spelling(self) -> None:
        """The usage describe gives spells an option as put_option() does in C (c/src/catalog.c): the
        required options before the optional ones, "..." after a repeatable one, and a value that
        names nothing (`VALUE`, what describe gives for no `.value_name`) spelled by its choices, or
        ALGORITHM:HEX for a digest; a declared name as declared. Help spells a choice the same way.
        The expected strings are C's: c/tests/test_catalog.c (test_synopsis), c/tests/test_app.c
        (test_help_synopsis) and MAELYS_CLI_CHOICE/MAELYS_CLI_DIGEST with and without .value_name."""
        thing = cli.transaction("thing.make", "thing make", "Make a thing.", lambda i: ({}, 0),
                                operands=[cli.operand("ROOT", "Root directory."),
                                          cli.operand("NAME", "Optional name.", required=False),
                                          cli.operand("PATH", "Remaining paths.", required=False, variadic=True)],
                                options=[cli.option("--mode", "Mode.", cli.argument("VALUE", "choice", ["fast", "safe"]),
                                                    default="fast"),
                                         cli.option("--size", "Size.", cli.argument("BYTES", "size", minimum=1),
                                                    required=True),
                                         cli.option("--tag", "Tag.", cli.argument("TEXT"), repeatable=True,
                                                    requires=("--size",)),
                                         cli.flag("--trace", "Trace; diagnostics.", hidden=True)])
        self.assertEqual(thing["usage"], "thing make ROOT [NAME] [PATH...] --size BYTES "
                                         "[--mode fast|safe] [--tag TEXT...] [--apply]")
        pick = cli.read("pick", "pick", "Choices.", lambda i: ({}, 0),
                        operands=[cli.operand("SHELL", "Shell.", choices=["bash", "zsh"])],
                        options=[cli.option("--size", "Size.", cli.argument("BYTES", "size", minimum=1), required=True),
                                 cli.option("--mode", "Mode.", cli.argument("VALUE", "choice", ["fast", "safe"])),
                                 cli.option("--tag", "Tag.", cli.argument("TEXT"), repeatable=True)])
        self.assertEqual(pick["usage"], "pick SHELL --size BYTES [--mode fast|safe] [--tag TEXT...]")
        self.assertEqual(pick["helpUsage"], "pick SHELL --size BYTES [options]")
        # The separator "--" with its operands is not an option, bracketed or not: it stays, and
        # "[options]" stands before it (C: test_help_synopsis, the same usages and the same answers).
        program = [cli.operand("PROGRAM", "Program.", required=False),
                   cli.operand("ARG", "Argument.", required=False, variadic=True)]
        named = [cli.option("--name", "Name.", cli.argument("NAME")), cli.option("--cwd", "Directory.", cli.argument("DIR"))]
        env = [cli.option("--env", "Variable.", cli.argument("NAME"))]
        for usage, options, shown in [
                ("launch [--name NAME] [--cwd DIR] [-- PROGRAM [ARG...]]", named, "launch [options] [-- PROGRAM [ARG...]]"),
                ("spawn [-- PROGRAM [ARG...]]", [], "spawn [-- PROGRAM [ARG...]]"),
                ("wrap [--env NAME] PROGRAM | wrap [--env NAME] -- PROGRAM [ARG...]", env,
                 "wrap PROGRAM [options] | wrap [options] -- PROGRAM [ARG...]"),
                ("alt PROGRAM [ARG...] | alt -- PROGRAM [ARG...]", env,
                 "alt PROGRAM [ARG...] | alt [options] -- PROGRAM [ARG...]")]:
            word = usage.split()[0]
            command = cli.read(word, word, "Run.", lambda i: ({}, 0), operands=program, options=options, synopsis=usage)
            self.assertEqual(command["usage"], usage)
            self.assertEqual(command["helpUsage"], shown)
        # The two built-ins an option also names keep that alternative in their help, as in C: the
        # usage of help follows the usage, also where the program writes it after the catalog is built.
        for word, shown in (("help", "p help [COMMAND_ID] | --help"), ("version", "p version | --version")):
            out = io.StringIO()
            with contextlib.redirect_stdout(out):
                cli.Program("p", "P", "1", [pick]).main(["help", word])
            self.assertIn(f"USAGE\n  {shown}\n", out.getvalue())
        named = cli.read("pick", "pick", "Pick.", lambda i: ({}, 0),
                         options=[cli.option("--mode", "Mode.", cli.argument("MODE", "choice", ["fast", "safe"])),
                                  cli.option("--pace", "Pace.", cli.argument("VALUE", "choice", ["fast", "safe"])),
                                  cli.option("--sum", "Sum.", cli.argument("VALUE", "digest", algorithms=["sha256"])),
                                  cli.option("--ref", "Ref.", cli.argument("DIGEST", "digest", algorithms=["sha256"]))])
        self.assertEqual(named["usage"], "pick [--mode MODE] [--pace fast|safe] [--sum ALGORITHM:HEX] [--ref DIGEST]")
        out = io.StringIO()
        with contextlib.redirect_stdout(out):
            cli.Program("p", "P", "1", [named]).main(["help", "pick"])
        # The label is the name the usage writes; a named choice says its words in its text, once.
        self.assertIn("\n  --mode MODE       Mode. One of: fast, safe.\n  --pace fast|safe  Pace.\n"
                      "  --sum VALUE       Sum.\n", out.getvalue())

    def test_help_palette(self) -> None:
        """The colors of help (C: maelys_cli_help_palette_t): each role in the product's color where the
        terminal accepts color, nothing elsewhere, data.text never colored, and a color is SGR parameters."""
        def program(palette: "dict | None") -> cli.Program:
            return cli.Program("p", "P", "1", [
                cli.read("pick", "pick", "Choices.", lambda i: ({}, 0),
                         operands=[cli.operand("SHELL", "Shell.", choices=["bash", "zsh"])],
                         options=[cli.option("--mode", "Mode.", cli.argument("VALUE", "choice", choices=["fast", "safe"]))])],
                help_palette=palette)

        def shown(target: cli.Program, *argv: str, env: "dict | None" = None) -> str:
            out = io.StringIO()
            saved = dict(os.environ)
            os.environ.pop("NO_COLOR", None)
            os.environ.update(env or {})
            try:
                with contextlib.redirect_stdout(out):
                    target.main(list(argv))
            finally:
                os.environ.clear()
                os.environ.update(saved)
            return out.getvalue()
        colored = program({"heading": "1;34", "command": "36", "option": "33", "placeholder": "4", "example": "32"})
        forced = {"CLICOLOR_FORCE": "1"}
        page = shown(colored, "help", "pick", env=forced)
        self.assertIn("\033[1;34mUSAGE\033[0m\n", page)
        self.assertIn("\n  \033[33m--mode\033[0m \033[4mfast|safe\033[0m", page)
        self.assertIn("\n  \033[4mSHELL\033[0m", page)
        self.assertIn("\n  \033[36mpick\033[0m", shown(colored, "help", env=forced))
        self.assertNotIn("\033", json.loads(shown(colored, "help", "pick", "--json", env=forced))["data"]["text"])
        self.assertNotIn("\033", shown(colored, "help", "pick", "--color", "never", env=forced))
        plain = shown(program(None), "help", "pick", env=forced)                  # the framework's choice: bold headings
        self.assertIn("\033[1mUSAGE\033[0m", plain)
        self.assertNotIn("\033[33m", plain)
        for palette in ({"option": "2J\033[H"}, {"colour": "1"}, {"heading": 1}):
            with self.assertRaises(ValueError):
                program(palette)

    def test_failure_detail(self) -> None:
        """Issues and extension members of `error` (C: maelys_cli_fail_error_extended, c/tests/test_app.c
        test_fail_error_extended): the same envelope byte for byte, the text unchanged, a code of the
        product's own admitted, and UNEXPECTED for what the schema refuses."""
        state: dict = {"code": "VALIDATION_FAILED",
                       "issues": [{"code": "PANES_CONFIG", "path": "panes.conf:12", "message": "Unknown key 'colour'."}],
                       "extensions": None}

        def fail(invocation: cli.Invocation) -> "tuple[dict, int]":
            raise cli.Failure(state["code"], "Unknown key 'colour'.", "Fix panes.conf.", issues=state["issues"],
                              extensions=state["extensions"])
        program = cli.Program("prog", "Test Product", "9.9.9", [cli.read("fail", "fail", "Fail with a domain cause.", fail)])

        def failed(fmt: str) -> "tuple[int, str]":
            err = io.StringIO()
            with contextlib.redirect_stderr(err), contextlib.redirect_stdout(io.StringIO()):
                code = program.main(["fail", "--format", fmt, "--compact"])
            return code, err.getvalue()
        code, err = failed("json")
        self.assertEqual(code, 1)
        self.assertIn('"error":{"code":"VALIDATION_FAILED","message":"Unknown key \'colour\'.","hint":"Fix panes.conf.",'
                      '"issues":[{"code":"PANES_CONFIG","path":"panes.conf:12","message":"Unknown key \'colour\'."}]}', err)
        self.assertEqual(failed("text"), (1, "prog: [VALIDATION_FAILED] Unknown key 'colour'.\nHint: Fix panes.conf.\n"))
        state.update(code="REVISION_CONFLICT",
                     issues=[{"code": "STALE", "message": "Read at 3.", "path": ["notes", 0, "revision"]}],
                     extensions={"x-revision-seen": 3, "x-revision-current": 5})
        code, err = failed("json")
        self.assertIn('"code":"REVISION_CONFLICT"', err)
        self.assertIn('"path":["notes",0,"revision"]}],"x-revision-seen":3,"x-revision-current":5}', err)
        state.update(issues=None, extensions=None)
        for wrong in ("revision_conflict", "1CODE", "CODE-X", ""):
            state["code"] = wrong
            self.assertIn("a code that is not", failed("json")[1])
        state["code"] = "VALIDATION_FAILED"
        for issues in ({}, [1], [{"message": "m"}], [{"code": "C"}], [{"code": 1, "message": "m"}],
                       [{"code": "C", "message": "m", "why": "w"}], [{"code": "C", "message": "m", "path": [1.5]}],
                       [{"code": "C", "message": "m", "path": {}}], [{"code": "C", "message": "m", "path": [True]}]):
            state["issues"] = issues
            code, err = failed("json")
            self.assertIn('"code":"UNEXPECTED"', err)
            self.assertIn("issue", err)
        state["issues"] = None
        for extensions in ({"code": "X"}, {"x-": 1}, {"x-Cx": 1}, {"x_cx": 1}, [1], {"x-a": float("nan")}):
            state["extensions"] = extensions
            code, err = failed("json")
            self.assertIn('"code":"UNEXPECTED"', err)
            self.assertIn("extension member", err)

    def test_default_command(self) -> None:
        """The default command (spec, section 8; C: default_command): what a program may name, and the
        parts of its reading no line of c/tests/test_cli.sh shows. The lines are held there, on
        default_surface, in C and in Python together."""
        def reply(invocation: cli.Invocation) -> "tuple[dict, int]":
            return {}, cli.EXIT_OK

        commands = [
            cli.read("look", "look", "Look.", reply, options=[cli.option("--label", "Label.", cli.argument("TEXT"))]),
            cli.read("look.closer", "look closer", "Look closer.", reply),
            cli.transaction("plan", "plan", "Plan.", reply, schema={"type": "object", "required": ["mode"]}),
            cli.stream("pipe", "pipe", "Pipe.", lambda i: cli.EXIT_OK),
            cli.execute("act", "act", "Act.", reply),
            cli.external("helper", "helper", "Helper.", lambda i: cli.EXIT_OK),
            cli.read("quiet", "quiet", "Quiet.", reply, hidden=True),
            cli.read("gone", "gone", "Gone.", reply, unavailable="not built"),
        ]
        for identifier in ("look", "look.closer", "plan", "pipe"):
            cli.Program("p", "P", "1", commands, default_command=identifier)
        for identifier, detail in (("nope", "names no command of the catalog"), ("help", "every program has"),
                                   ("complete.candidates", "every program has"), ("gone", "this build cannot run"),
                                   ("quiet", "a hidden command"), ("helper", "a delegate"),
                                   ("act", "no consent to an action")):
            with self.assertRaises(ValueError) as refused:
                cli.Program("p", "P", "1", commands, default_command=identifier)
            self.assertIn(f"default_command '{identifier}' ", str(refused.exception))
            self.assertIn(detail, str(refused.exception))
        program = cli.Program("p", "P", "1", commands, default_command="look")
        self.assertEqual(program.parse([])[1]["id"], "look")
        invocation, command = program.parse(["--label", "plan"])          # a value, not a command
        self.assertEqual((command["id"], invocation.option("--label")), ("look", "plan"))
        self.assertEqual(program.parse(["look", "closer"])[1]["id"], "look.closer")
        self.assertEqual(program.parse(["--help"])[1]["id"], "help")
        for argv, code in ((["--json", "plan"], "VALIDATION_FAILED"), (["-h"], "VALIDATION_FAILED"),
                           (["-"], "VALIDATION_FAILED"), (["nope"], "INVALID_COMMAND")):
            with self.assertRaises(cli.Failure) as refused:
                program.parse(argv)
            self.assertEqual(refused.exception.code, code, argv)
        # Without a default, the command is the line's first words, as in C: an option in front names
        # none, a bare word after an option is no pattern word, and an empty line is the help.
        plain = cli.Program("p", "P", "1", commands)
        for argv, code in ((["--json", "version"], "INVALID_COMMAND"), (["--nope", "--help"], "INVALID_COMMAND"),
                           (["--verbose", "--nope", "--help"], "INVALID_COMMAND"),
                           (["look", "--json", "closer"], "VALIDATION_FAILED")):
            with self.assertRaises(cli.Failure) as refused:
                plain.parse(argv)
            self.assertEqual(refused.exception.code, code, argv)
            if argv[0] == "look":
                self.assertEqual(plain.resolved_command_id, "look", "closer is an operand look refuses")
        self.assertEqual(plain.parse([])[1]["id"], "help")
        self.assertEqual(plain.parse(["version", "--json"])[1]["id"], "version")
        self.assertEqual(plain.parse(["--json", "--help"])[1]["id"], "help")
        # The static completion table resolves a command from its pattern words, which a line of the
        # default command does not have: such a catalog gets the script that calls __complete.
        for shell in ("bash", "zsh", "fish"):
            self.assertEqual(program.completion_script(shell), program._dynamic_script(shell))
            self.assertNotEqual(plain.completion_script(shell), plain._dynamic_script(shell))

    def test_identifiers(self) -> None:
        """An identifier is segments that are not empty, separated by one dot, the first starting with a
        letter, and is not `unknown`, which an envelope names when no command was resolved (spec, section
        2). The grammar let a final dot and two dots through."""
        for identifier in ("note", "note.write", "a-b.c-d", "v2.list", "a.1"):
            cli.read(identifier, "x", "X.", lambda i: ({}, 0))
        for identifier in ("note.", "note..write", ".note", "note_write", "1note", "-note", "Note", "unknown", ""):
            with self.assertRaises(ValueError, msg=identifier):
                cli.read(identifier, "x", "X.", lambda i: ({}, 0))

    def test_values_are_those_c_accepts(self) -> None:
        """A value the C parser refuses is refused here, on the four points where the module read more:
        the digits of another script, a number C cannot hold in 64 bits, a digest whose length is not
        its algorithm's, and --color on a stream, which C accepts since it shapes stderr."""
        def accepted(*argv: str) -> bool:
            code, _, err = run(*argv)
            if code != 0:
                self.assertIn("[VALIDATION_FAILED]", err, argv)
            return code == 0
        for value, ok in (("16M", True), ("\u0661M", False), ("18446744073709551615", True),
                          ("18446744073709551616", False), ("16777215T", True), ("16777216T", False)):
            self.assertEqual(accepted("limits", "--memory", value), ok, value)
        for value, ok in (("5s", True), ("\u0665s", False), ("213503982334d", True), ("213503982335d", False),
                          ("18446744073709551616ms", False)):
            self.assertEqual(accepted("limits", "--wall-time", value), ok, value)
        self.assertFalse(accepted("limits", "--offset", "\u0661"))
        self.assertFalse(accepted("greet", "kit", "--times", "\u0663"))
        self.assertEqual(cli.parse_value("unsigned", str(2 ** 64 - 1), {}, "N", "u"), 2 ** 64 - 1)
        self.assertEqual(cli.parse_value("integer", str(-(2 ** 63)), {}, "N", "u"), -(2 ** 63))
        for kind, text in (("unsigned", str(2 ** 64)), ("integer", str(2 ** 63)), ("integer", str(-(2 ** 63) - 1))):
            with self.assertRaises(cli.Failure):
                cli.parse_value(kind, text, {}, "N", "u")
        spec = {"algorithms": ["sha256", "sha512"]}
        self.assertEqual(cli.parse_value("digest", "sha256:" + "ab" * 32, spec, "D", "u"), "sha256:" + "ab" * 32)
        self.assertEqual(cli.parse_value("digest", "sha512:" + "ab" * 64, spec, "D", "u"), "sha512:" + "ab" * 64)
        for text in ("sha256:ab", "sha256:" + "ab" * 33, "sha512:" + "ab" * 32):
            with self.assertRaises(cli.Failure):
                cli.parse_value("digest", text, spec, "D", "u")
        stream = cli.Program("p", "P", "0", [cli.stream("pipe", "pipe", "A stream.", lambda i: cli.EXIT_OK)])
        self.assertEqual(stream.parse(["pipe", "--color", "never"])[1]["id"], "pipe")
        for flag in (["--json"], ["--compact"], ["--pretty"], ["--format", "json"], ["--pager", "never"], ["--field", "x"]):
            with self.assertRaises(cli.Failure):
                stream.parse(["pipe", *flag])

    def test_unavailable_code(self) -> None:
        """An unavailable command answers the code that fits its cause, since
        UNSUPPORTED says absence; the declaration refuses an invented code and
        a code without a reason, as the C catalog validation does."""
        program = cli.Program("p", "P", "0", [
            cli.read("absent", "absent", "Absent.", lambda i: ({}, 0),
                     unavailable="built without the backend"),
            cli.read("sealed", "sealed", "Sealed.", lambda i: ({}, 0),
                     unavailable="the component does not match its declared digest",
                     unavailable_code="ACCESS_DENIED"),
        ])
        with self.assertRaises(cli.Failure) as absent:
            program.parse(["absent"])
        self.assertEqual(absent.exception.code, "UNSUPPORTED")
        with self.assertRaises(cli.Failure) as sealed:
            program.parse(["sealed"])
        self.assertEqual(sealed.exception.code, "ACCESS_DENIED")
        self.assertIn("declared digest", sealed.exception.message)
        # Where availability stands among the refusals (spec, section 8; C: maelys_cli_parse then
        # maelys_cli_run). The line is judged first, its help is given, then the build says it cannot
        # run the command, before any refusal of a rendering. The module said it first of all, so that
        # `absent --help` was refused and `absent --bogus` did not name the option.
        for line, code in ((["sealed", "--bogus"], "VALIDATION_FAILED"), (["sealed", "extra"], "VALIDATION_FAILED"),
                           (["sealed", "--format", "jsonl"], "ACCESS_DENIED"),
                           (["sealed", "--format", "json", "--field", "x"], "ACCESS_DENIED")):
            with self.assertRaises(cli.Failure) as refused:
                program.parse(line)
            self.assertEqual(refused.exception.code, code, line)
        self.assertEqual(program.parse(["sealed", "--help"])[1]["id"], "help")
        described = program.descriptor(program.command_by_id("sealed"))
        self.assertEqual(described["available"], False)
        self.assertIn("declared digest", described["unavailableReason"])
        with self.assertRaises(ValueError):
            cli.read("x", "x", "X.", lambda i: ({}, 0), unavailable="r",
                     unavailable_code="DIGEST_MISMATCH")
        with self.assertRaises(ValueError):
            cli.read("x", "x", "X.", lambda i: ({}, 0),
                     unavailable_code="ACCESS_DENIED")

    def test_hex_digits(self) -> None:
        """A hex value states its width as `digits`, the shape the C reference
        emits: --digest of hello.py is described as maelys-hello describes
        its own, a pair of widths accepts either, and a hex declared without
        a width, with a length range, or digits on another kind, is refused
        when the catalog is built."""
        limits = hello.PROGRAM.command_by_id("limits")
        digest = next(o for o in hello.PROGRAM.descriptor(limits)["input"]["options"] if o["long"] == "--digest")
        self.assertEqual(digest["argument"], {"name": "HEX", "type": "hex", "digits": 64})
        program = cli.Program("p", "P", "0", [cli.read("x", "x", "X.", lambda i: ({}, 0),
                                                       operands=[cli.operand("OID", "Either width.", kind="hex",
                                                                             digits=[40, 64])])])
        self.assertEqual(program.descriptor(program.command_by_id("x"))["input"]["operands"][0]["digits"], [40, 64])
        for width in (40, 64):
            self.assertEqual(program.parse(["x", "b" * width])[0].operands[0], "b" * width)
        with self.assertRaises(cli.Failure) as refused:
            program.parse(["x", "b" * 63])
        self.assertIn("40 or 64 lowercase hexadecimal digits", refused.exception.message)
        for keywords in ({}, {"minimum": 64, "maximum": 64}, {"digits": 0}, {"digits": [64, 64]},
                         {"digits": [1, 2, 3]}, {"digits": "64"}):
            with self.assertRaises(ValueError, msg=keywords):
                cli.argument("HEX", "hex", **keywords)
            with self.assertRaises(ValueError, msg=keywords):
                cli.operand("HEX", "H.", kind="hex", **keywords)
        with self.assertRaises(ValueError):
            cli.argument("N", "unsigned", digits=4)

    def test_defaults_come_from_the_catalog(self) -> None:
        code, out, _ = run("greet", "x", "--json")
        self.assertEqual(json.loads(out)["data"]["times"], 1)
        code, out, _ = run("limits", "--json")
        self.assertEqual(json.loads(out)["data"]["level"], "low")

    def test_transaction_plans_then_applies(self) -> None:
        with tempfile.TemporaryDirectory() as directory:
            path = os.path.join(directory, "note.txt")
            code, out, _ = run("note", "write", path, "--content", "hi", "--json")
            self.assertEqual((code, json.loads(out)["data"]["mode"]), (0, "plan"))
            self.assertFalse(os.path.exists(path))
            code, out, _ = run("note", "write", path, "--content", "hi", "--apply=false", "--json")
            self.assertEqual((code, json.loads(out)["data"]["mode"]), (0, "plan"))
            self.assertFalse(os.path.exists(path))
            code, error = failure("note", "write", path, "--content", "hi", "--apply=flase")
            self.assertEqual(error["code"], "VALIDATION_FAILED")
            self.assertFalse(os.path.exists(path))
            code, out, _ = run("note", "write", path, "--content", "hi", "--apply", "--json")
            self.assertEqual((code, json.loads(out)["data"]["mode"]), (0, "apply"))
            self.assertEqual(pathlib.Path(path).read_text(), "hi")
            code, error = failure("note", "write", path, "--content", "again")
            self.assertEqual(error["code"], "PRECONDITION_FAILED")
            code, error = failure("note", "write", path, "--content", "x", "--dry-run")
            self.assertEqual(error["code"], "VALIDATION_FAILED")
            self.assertIn("--apply", error["hint"])

    def test_records_render_as_jsonl_and_text(self) -> None:
        code, out, _ = run("list", "--limit", "2", "--format", "jsonl")
        self.assertEqual([json.loads(line)["name"] for line in out.splitlines()], ["alpha", "beta"])
        code, out, _ = run("list", "--limit", "2")
        self.assertEqual(out, "alpha\t1\nbeta\t2\n")
        self.assertEqual(cli.record_text([{"b": "x\ty", "a": None}, {"c": [1, "2"]}]), 'null\tx\\ty\t\n\t\t[1,"2"]\n')

    def test_field(self) -> None:
        code, out, err = run("describe", "--field", "program")
        self.assertEqual((code, err, out), (0, "", "maelys-hello-py\n"))
        code, out, _ = run("help", "--field", "commands")
        self.assertEqual(out.splitlines()[:3], ["help", "version", "describe"])
        code, out, _ = run("list", "--limit", "2", "--field", "records")
        self.assertEqual(out, "alpha\t1\nbeta\t2\n")
        code, out, _ = run("list", "--limit", "2", "--field", "count")
        self.assertEqual(out, "2\n")
        code, out, _ = run("list", "--limit", "2", "--field", "records", "--format", "jsonl")
        self.assertEqual([json.loads(line)["name"] for line in out.splitlines()], ["alpha", "beta"])
        code, out, err = run("describe", "--field", "program", "--format", "jsonl")
        self.assertEqual((code, err, out), (0, "", '"maelys-hello-py"\n'))
        self.assertEqual(cli.field_text({"a": 1, "b": "x"}), cli.record_text([{"a": 1, "b": "x"}]))
        self.assertEqual(cli.field_jsonl({"a": 1}), '{"a":1}\n')
        self.assertEqual(cli.field_jsonl([1, 2]), "1\n2\n")
        self.assertEqual(cli.field_text(5), "5\n")
        self.assertEqual(cli.field_text([1, "a"]), "1\na\n")
        self.assertEqual(failure("describe", "--field", "no-such-member")[1]["code"], "VALIDATION_FAILED")
        code, body = failure("describe", "--field", "program")
        self.assertEqual((code, body["code"]), (1, "VALIDATION_FAILED"))
        self.assertIn("conflicts with --format json", body["message"])
        self.assertEqual(failure("describe", "--field", "program", "--field", "program")[1]["code"], "VALIDATION_FAILED")

    def test_refusal_issues(self) -> None:
        """What a refusal names (agent-cli/v2 2.23.0, section 8): every refusal of the line carries in
        error.issues one entry, a reserved code and the path at fault, its message error.message; C and
        Node prove the same lines on the catalog surface (scripts/refusal-issues-check.py)."""
        def reply(invocation: cli.Invocation):
            return {}, cli.EXIT_OK
        program = cli.Program("issues-py", "Issues", "0.0.1", [
            cli.read("read", "read", "Read.", reply,
                     operands=[cli.operand("LEVEL", "A level.", kind="choice", choices=["quiet", "loud"]),
                               cli.operand("PATH", "An absolute path.", kind="absolute-path")],
                     options=[cli.option("--count", "Count.", cli.argument("N", "unsigned", minimum=1, maximum=10)),
                              cli.option("--offset", "Offset.", cli.argument("N", "integer", minimum=-100, maximum=100)),
                              cli.option("--named", "Named.", cli.argument("NAME", pattern="^[a-z]+$")),
                              cli.option("--level", "Level.", cli.argument("L", "choice", choices=["quiet", "loud"])),
                              cli.option("--mandatory", "Required.", cli.argument("TEXT"), required=True),
                              cli.flag("--ro", "Read-only."), cli.flag("--rw", "Read-write."),
                              cli.flag("--strict", "Strict.", requires=("--level",)),
                              cli.flag("--lenient", "Lenient.", conflicts_with=("--strict",)),
                              cli.flag("--trace", "Trace."), cli.flag("--quiet", "Quiet."),
                              cli.flag("--paired-a", "Pair.", group="pair"),
                              cli.flag("--paired-b", "Pair.", group="pair")],
                     constraints=[cli.constraint("exactly-one", "--ro", "--rw"),
                                  cli.constraint("at-most-one", "--trace", "--quiet")]),
        ])
        base = ["read", "loud", "/tmp", "--mandatory", "x"]
        cases = [
            (base + ["--ro", "--count", "0"], "VALUE_RANGE", "--count"),
            (base + ["--ro", "--offset", "101"], "VALUE_RANGE", "--offset"),
            (base + ["--ro", "--offset", "x"], "VALUE_KIND", "--offset"),
            (base + ["--ro", "--count", "99999999999999999999"], "VALUE_KIND", "--count"),
            (base + ["--ro", "--named", "Upper"], "VALUE_PATTERN", "--named"),
            (base + ["--ro", "--level", "huge"], "VALUE_CHOICE", "--level"),
            (base + ["--ro", "--ro"], "DUPLICATE_OPTION", "--ro"),
            (base + ["--ro", "--Nope=1"], "UNKNOWN_OPTION", "--Nope"),
            (base + ["--ro", "--named"], "MISSING_VALUE", "--named"),
            (base + ["--ro", "-n"], "NOT_AN_OPTION", "-n"),
            (base + ["--ro", "--ro=maybe"], "DUPLICATE_OPTION", "--ro"),
            (base + ["--ro=maybe"], "VALUE_KIND", "--ro"),
            (base, "EXACTLY_ONE", "--ro,--rw"),
            (base + ["--ro", "--trace", "--quiet"], "AT_MOST_ONE", "--trace,--quiet"),
            (base + ["--ro", "--paired-a"], "ALL_OR_NONE", "--paired-a,--paired-b"),
            (base + ["--ro", "--strict"], "REQUIRES", "--strict"),
            (base + ["--ro", "--lenient", "--strict", "--level", "loud"], "CONFLICTS", "--lenient"),
            (["read", "loud", "/tmp", "--ro"], "REQUIRED_OPTION", "--mandatory"),
            (["read", "huge", "/tmp", "--mandatory", "x", "--ro"], "VALUE_CHOICE", "LEVEL"),
            (["read", "loud", "relative", "--mandatory", "x", "--ro"], "VALUE_KIND", "PATH"),
            (["read", "loud", "--mandatory", "x", "--ro"], "MISSING_OPERAND", "PATH"),
            (["read", "loud", "/tmp", "extra", "--mandatory", "x", "--ro"], "EXTRA_OPERAND", "operands"),
            (["read", "loud", "/tmp", "--mandatory", "x", "--ro", "--format", "jsonl"], "RENDERING", "--format"),
            (["nope"], "UNKNOWN_COMMAND", "nope"),
            (["--json", "read"], "UNKNOWN_COMMAND", "--json"),
        ]
        for argv, code, path in cases:
            with self.assertRaises(cli.Failure, msg=argv) as refused:
                program.parse(argv)
            self.assertEqual(refused.exception.issues,
                             [{"code": code, "message": refused.exception.message, "path": path}], argv)

    def test_constraints(self) -> None:
        """The rules a command states itself (spec 2.5): describe carries them
        after the derived entries, the parser enforces them in the slot of the
        dependencies, and exactly-one refuses zero as it refuses two."""
        def policy(invocation: cli.Invocation):
            return {}, cli.EXIT_OK
        program = cli.Program("policy-py", "Policy", "0.0.1", [
            cli.read("policy", "policy", "Choose a policy.", policy,
                     options=[cli.flag("--ro", "Read-only."), cli.flag("--rw", "Read-write."),
                              cli.option("--plan", "From a plan.", cli.argument("FILE", "path")),
                              cli.flag("--trace", "Trace."), cli.flag("--quiet", "Quiet."),
                              cli.flag("--paired-a", "Pair.", group="pair"),
                              cli.flag("--paired-b", "Pair.", group="pair")],
                     constraints=[cli.constraint("exactly-one", "--ro", "--rw", "--plan"),
                                  cli.constraint("at-most-one", "--trace", "--quiet"),
                                  cli.constraint("requires", "--trace", "--plan")]),
        ])

        def local(*argv: str) -> tuple[int, str, str]:
            out, err = io.StringIO(), io.StringIO()
            saved = dict(os.environ)
            os.environ.pop("MAELYS_CLI_FORMAT", None)
            os.environ["NO_COLOR"] = "1"
            try:
                with contextlib.redirect_stdout(out), contextlib.redirect_stderr(err):
                    code = program.main(list(argv))
            finally:
                os.environ.clear()
                os.environ.update(saved)
            return code, out.getvalue(), err.getvalue()

        code, out, _ = local("describe", "policy", "--json")
        constraints = json.loads(out)["data"]["commands"][0]["input"]["constraints"]
        # The derived all-or-none entry has no name; the stated rules follow it.
        self.assertEqual(constraints, [
            {"kind": "all-or-none", "options": ["--paired-a", "--paired-b"]},
            {"kind": "exactly-one", "options": ["--ro", "--rw", "--plan"]},
            {"kind": "at-most-one", "options": ["--trace", "--quiet"]},
            {"kind": "requires", "options": ["--trace", "--plan"]}])
        for argv in (("policy",), ("policy", "--ro", "--rw")):
            code, out, err = local(*argv, "--json")
            self.assertEqual((code, out), (1, ""))
            self.assertIn("Exactly one of --ro, --rw, --plan must be given.", json.loads(err)["error"]["message"])
        self.assertEqual(local("policy", "--rw")[0], 0)
        code, _, err = local("policy", "--ro", "--trace", "--quiet", "--json")
        self.assertIn("At most one of --trace, --quiet may be given.", json.loads(err)["error"]["message"])
        code, _, err = local("policy", "--ro", "--trace", "--json")
        self.assertIn("Option --trace requires --plan.", json.loads(err)["error"]["message"])
        self.assertEqual(local("policy", "--plan", "p", "--trace")[0], 0)
        # One declaration per rule: all-or-none is group=, never a constraint;
        # a rule names at least two distinct options of the command.
        with self.assertRaises(ValueError):
            cli.constraint("all-or-none", "--ro", "--rw")
        with self.assertRaises(ValueError):
            cli.constraint("exactly-one", "--ro")
        with self.assertRaises(ValueError):
            cli.constraint("exactly-one", "--ro", "--ro")
        with self.assertRaises(ValueError):
            cli.constraint("sometimes", "--ro", "--rw")
        with self.assertRaises(ValueError):
            cli.Program("p", "P", "0", [cli.read("x", "x", "X.", policy, options=[cli.flag("--a", "A.")],
                                                 constraints=[cli.constraint("exactly-one", "--a", "--b")])])

    def test_operand_value_members(self) -> None:
        """An operand describes its value exactly as an argument does (spec
        2.6): algorithms for a digest, a pattern for a string, stated by
        describe and enforced by the parser."""
        def named(invocation: cli.Invocation):
            return {}, cli.EXIT_OK
        program = cli.Program("named-py", "Named", "0.0.1", [
            cli.read("named", "named", "A matched label and a digest.", named,
                     operands=[cli.operand("LABEL", "A matched label.", kind="string",
                                           pattern="^[a-z][a-z0-9-]*$"),
                               cli.operand("REF", "A digest.", required=False, kind="digest",
                                           algorithms=["sha256"])]),
        ])

        def local(*argv: str) -> tuple[int, str, str]:
            out, err = io.StringIO(), io.StringIO()
            saved = dict(os.environ)
            os.environ.pop("MAELYS_CLI_FORMAT", None)
            os.environ["NO_COLOR"] = "1"
            try:
                with contextlib.redirect_stdout(out), contextlib.redirect_stderr(err):
                    code = program.main(list(argv))
            finally:
                os.environ.clear()
                os.environ.update(saved)
            return code, out.getvalue(), err.getvalue()

        code, out, _ = local("describe", "named", "--json")
        operands = json.loads(out)["data"]["commands"][0]["input"]["operands"]
        self.assertEqual(operands[0]["pattern"], "^[a-z][a-z0-9-]*$")
        self.assertEqual(operands[1]["algorithms"], ["sha256"])
        code, out, err = local("named", "Label-1", "--json")
        self.assertEqual((code, out), (1, ""))
        self.assertEqual(json.loads(err)["error"]["code"], "VALIDATION_FAILED")
        self.assertEqual(local("named", "label-1")[0], 0)
        code, _, err = local("named", "label-1", "md5:" + "0" * 32, "--json")
        self.assertEqual(json.loads(err)["error"]["code"], "VALIDATION_FAILED")
        self.assertEqual(local("named", "label-1", "sha256:" + "0" * 64)[0], 0)
        with self.assertRaises(ValueError):
            cli.operand("N", "Not a string.", kind="unsigned", pattern="^[0-9]+$")

    def test_describe_forms(self) -> None:
        code, out, _ = run("describe", "--json")
        catalog = json.loads(out)["data"]
        self.assertEqual(catalog["kind"], "catalog")
        self.assertIn("globalOptions", catalog)
        ids = [c["id"] for c in catalog["commands"]]
        self.assertEqual(ids[:5], ["help", "version", "describe", "completion", "complete.candidates"])
        code, out, _ = run("describe", "--summary", "--prefix", "note", "--json")
        summary = json.loads(out)["data"]
        self.assertEqual(summary["filter"], {"kind": "command-prefix", "value": "note"})
        self.assertEqual([c["id"] for c in summary["commands"]], ["note.write"])
        self.assertNotIn("outputSchema", summary["commands"][0])
        self.assertEqual(failure("describe", "--prefix", "note")[1]["code"], "VALIDATION_FAILED")
        self.assertEqual(failure("describe", "greet", "--summary", "--prefix", "note")[1]["code"], "VALIDATION_FAILED")
        self.assertEqual(failure("describe", "--summary", "--prefix", "zzz")[1]["code"], "INVALID_COMMAND")
        self.assertEqual(failure("describe", "nope")[1]["code"], "INVALID_COMMAND")
        code, out, _ = run("describe", "note.write", "--json")
        descriptor = json.loads(out)["data"]["commands"][0]
        self.assertEqual(descriptor["effect"], {"plan": "preview", "apply": "apply"})
        self.assertEqual(descriptor["usage"], descriptor["input"]["synopsis"])
        self.assertIn("--apply", [o["long"] for o in descriptor["input"]["options"]])

    def test_help_and_version(self) -> None:
        code, out, _ = run("--help")
        self.assertIn("COMMANDS", out)
        code, out, _ = run("greet", "--help")
        self.assertTrue(out.startswith("USAGE\n  maelys-hello-py greet NAME"))
        # `COMMAND --help` answers as `help COMMAND_ID` does, envelope included: `command` names help,
        # whose data this is, and data.commands the command asked about (C: maelys_cli_run).
        for argv in (("greet", "--help"), ("help", "greet"), ("greet", "Ada", "--help")):
            body = json.loads(run(*argv, "--json")[1])
            self.assertEqual((body["command"], body["data"]["commands"]), ("help", ["greet"]), argv)
        body = json.loads(run("version", "--help", "--json")[1])
        self.assertEqual((body["command"], body["data"]["commands"]), ("help", ["version"]))
        self.assertNotIn("version", body["data"])
        # --help comes before what the line lacks as a whole (spec, section 8): a dependency, a required
        # option, an operand. The module judged the dependencies first and refused these three, which C
        # answers. What one option says alone still comes before, in the name of the command.
        for argv in (("limits", "--strict", "--help"), ("describe", "--prefix", "kit", "--help"),
                     ("note", "write", "--expect", "sha256:" + "ab" * 32, "--help")):
            code, out, err = run(*argv)
            self.assertEqual((code, err, out[:6]), (0, "", "USAGE\n"), argv)
        code, envelope = failure("limits", "--bogus", "--help")
        self.assertEqual((code, envelope["code"]), (1, "VALIDATION_FAILED"))
        self.assertEqual(json.loads(run("limits", "--bogus", "--help", "--json")[2])["command"], "limits")
        # An option that ends the line without its value is refused at its turn (spec, section 8): after
        # the command is resolved, so that the failure names it; after an unknown command, which is said
        # first; and after the options written before it. The module refused it while it was still
        # splitting the line, in the name of no command and before everything else. Seen only when the
        # format comes from the environment: a --json at the end of the line became the value.
        def named(*argv: str) -> tuple:
            code, out, err = run(*argv, env={"MAELYS_CLI_FORMAT": "json"})
            body = json.loads(err)
            return code, out, body["command"], body["error"]["code"], body["error"]["message"].split(".")[0]
        self.assertEqual(named("greet", "kit", "--times"),
                         (1, "", "greet", "VALIDATION_FAILED", "Option --times needs a value N"))
        self.assertEqual(named("greet", "--field")[2:], ("greet", "VALIDATION_FAILED", "Option --field needs a value NAME"))
        self.assertEqual(named("version", "--format")[2:4], ("version", "VALIDATION_FAILED"))
        self.assertEqual(named("nope", "--format")[2:4], ("unknown", "INVALID_COMMAND"))
        self.assertEqual(named("note", "--format")[2:4], ("unknown", "INVALID_COMMAND"))
        self.assertEqual(named("note", "--help", "--format")[2:4], ("help", "VALIDATION_FAILED"))
        self.assertIn("--bogus", named("greet", "--bogus", "--times")[4])
        # Nothing runs under --help, whatever else the line carries.
        with tempfile.TemporaryDirectory() as directory:
            target = os.path.join(directory, "note.txt")
            code, out, _ = run("note", "write", target, "--content", "x", "--apply", "--help")
            self.assertEqual(code, 0)
            self.assertIn("USAGE", out)
            self.assertFalse(os.path.exists(target))
        code, out, _ = run("--version", "--json")
        self.assertEqual(json.loads(out)["data"]["version"], hello.VERSION)

    def test_help_layout(self) -> None:
        """The help is laid out as c/src/app.c lays it out: within eighty columns where stdout is no
        terminal, a description beside a short label and below a long one, a line broken between words,
        a usage between its groups. The general help names a command by its pattern and its purpose;
        the usage is in the command's own help and in its family's."""
        def widest(text: str) -> int:
            return max(cli.display_width(line) for line in text.splitlines())
        guide = run("help")[1]
        self.assertLessEqual(widest(guide), 80)
        self.assertIn("\n  note write  Store a note in a file.\n", guide)
        self.assertNotIn("note write FILE", guide)
        self.assertIn("maelys-hello-py help COMMAND ", guide)
        self.assertIn("maelys-hello-py help FAMILY", guide)
        # The global options whole; the agent contract is describe's, one line points there.
        self.assertIn("\nGLOBAL OPTIONS\n  --format text|json|jsonl", guide)
        self.assertIn("Exact alias of --format json", guide)
        self.assertIn("\nAGENTS\n", guide)
        self.assertNotIn("AGENT CONTRACT", guide)
        self.assertNotIn("Exit 0 is success", guide)
        self.assertNotIn("help conventions", guide)
        # `conventions` is no topic: refused like any word the catalog does not have (spec, section 6).
        code, _, err = run("help", "conventions")
        self.assertEqual(code, 1)
        self.assertIn("[INVALID_COMMAND]", err)
        # A product's command of that name is a command like any other.
        shadowing = cli.Program("p", "P", "0", [cli.read("conventions", "conventions", "A product's own.",
                                                         lambda i: ({}, 0))])
        self.assertTrue(shadowing.command_help(shadowing.command_by_id("conventions")).startswith("USAGE\n  p conventions"))
        out = io.StringIO()
        with contextlib.redirect_stdout(out):
            self.assertEqual(shadowing.main(["help", "conventions"]), 0)
        self.assertIn("A product's own.", out.getvalue())
        self.assertLess(guide.index("\n  greet"), guide.index("\n  Also: help, version, describe, completion."))
        self.assertNotIn("__complete", guide)
        for identifier in ("limits", "note.write", "describe"):
            self.assertLessEqual(widest(run("help", identifier)[1]), 80, identifier)
        limits = run("help", "limits")[1]
        # What describe says of effect and output is not on a human's page; a read says nothing.
        self.assertNotIn("EFFECT", limits)
        self.assertNotIn("OUTPUT", limits)
        self.assertIn("USAGE\n  maelys-hello-py limits [options]\n", limits)     # the optional options become [options]
        self.assertIn("--tag TEXT (repeatable)", limits)
        self.assertIn("Requires --level.", limits)
        self.assertIn("Store a note in a file. It shows a plan; --apply applies it.", run("help", "note.write")[1])
        # A family: `help FAMILY` and `FAMILY --help` say the same, and data.commands lists it.
        code, family, err = run("note", "--help")
        self.assertEqual((code, err), (0, ""))
        self.assertIn("maelys-hello-py note - commands", family)
        self.assertIn("\n  note write FILE --content TEXT [options]\n", family)
        self.assertIn("\n      Store a note in a file.\n", family)
        self.assertEqual(run("help", "note")[1], family)
        self.assertEqual(json.loads(run("help", "note", "--json")[1])["data"]["commands"], ["note.write"])
        self.assertEqual(run("note", "--help", "--field", "commands")[1], "note.write\n")
        # `X --help` and `FAMILY --help` are validated as invocations of `help`: jsonl has no form for a
        # help, and the line is refused as `help X --format jsonl` is. It rendered nothing and exited 0.
        refused = run("help", "greet", "--format", "jsonl")
        self.assertEqual((refused[0], refused[1]), (1, ""))
        self.assertIn("not 'help'", json.loads(refused[2])["error"]["message"])
        for words in (("greet", "--help"), ("greet", "Ada", "--help"), ("list", "--help"), ("note", "--help")):
            self.assertEqual(run(*words, "--format", "jsonl"), refused, words)
        # The family of a refused line is not the next line's: the module kept it, and the help asked
        # next in the same process answered for `note` whatever it was asked about.
        self.assertEqual(run("greet", "--help", "--format", "jsonl", "--field", "commands"), (0, '"greet"\n', ""))
        self.assertEqual(failure("note", "--help", "--bogus")[1]["code"], "VALIDATION_FAILED")
        self.assertEqual(json.loads(run("help", "--json")[1])["data"]["commands"][:2], ["help", "version"])
        self.assertEqual(failure("note")[1]["code"], "INVALID_COMMAND")              # no --help: still an error
        self.assertEqual(failure("nope", "--help")[1]["code"], "INVALID_COMMAND")
        self.assertIn("identifier or family", failure("help", "nope")[1]["message"])
        # Width is in columns: an accented letter takes one, a CJK character two, a combining mark none.
        self.assertEqual([cli.display_width(text) for text in ("abc", "\u00e9t\u00e9", "e\u0301", "\u65e5\u672c\u8a9e", "")],
                         [3, 3, 1, 6, 0])
        accented = cli.Program("prog", "P", "9.9.9", [
            cli.read("wide", "wide", " ".join(["\u00e9t\u00e9\u00e9t\u00e9"] * 12) + " \u65e5\u672c\u8a9e.",
                     lambda i: ({}, 0))])
        entry = next(line for line in accented.guide().splitlines() if line.startswith("  wide"))
        # The label and its column take 8, the column being that of the product's commands; ten words
        # of six columns and their spaces 69: the same line c/src/app.c writes, which c/tests/test_app.c
        # measures in bytes.
        self.assertEqual((cli.display_width(entry), len(entry.encode("utf-8"))), (77, 117))
        self.assertLessEqual(widest(accented.guide()), 80)

    def test_completion(self) -> None:
        code, out, _ = run("__complete", "--json", "--", "no")
        self.assertEqual([r["word"] for r in json.loads(out)["data"]["records"]], ["note"])
        code, out, _ = run("__complete", "--", "note", "write", "f", "--")
        self.assertIn("--content", out)
        self.assertNotIn("__complete", out)
        code, out, _ = run("completion", "bash")
        self.assertIn("__complete", out)
        self.assertEqual(failure("completion", "ksh")[1]["code"], "VALIDATION_FAILED")

    def test_rendering_refusal_precedes_the_run(self) -> None:
        """--field against the format MAELYS_CLI_FORMAT selects is refused before the handler, as the
        explicit --format json is by the parser: a transaction is not applied and then refused."""
        with tempfile.TemporaryDirectory() as directory:
            target = os.path.join(directory, "note.txt")
            for extra in ((), ("--compact",)):
                code, out, err = run("note", "write", target, "--content", "hi", "--apply", "--field", "path",
                                     *extra, env={"MAELYS_CLI_FORMAT": "json"})
                self.assertEqual((code, out), (1, ""))
                self.assertIn("--field conflicts with --format json", err)
                self.assertFalse(os.path.exists(target), "the note was written, then the rendering refused")
            # A command that can write accepts for --field only a member its output schema requires,
            # and says so before it runs (spec 2.9, section 5): the plan and the application alike.
            for apply in ((), ("--apply",)):
                code, out, err = run("note", "write", target, "--content", "hi", *apply, "--field", "no-such-member")
                self.assertEqual((code, out), (1, ""))
                self.assertIn("which 'note.write' does not always return", err)
                self.assertFalse(os.path.exists(target))
            # A read decides on data, as before.
            self.assertIn("which 'describe' does not have", run("describe", "--field", "no-such-member")[2])
            # An explicit format overrides the environment's default, and the command runs.
            code, out, _ = run("note", "write", target, "--content", "hi", "--apply", "--field", "path",
                               "--format", "text", env={"MAELYS_CLI_FORMAT": "json"})
            self.assertEqual((code, out.strip()), (0, target))
            self.assertTrue(os.path.exists(target))

    def test_field_on_a_command_that_can_write(self) -> None:
        """What --field accepts on a transaction or an execute is read in the catalog: the top-level
        `required` of the output schema, and nothing when it requires nothing. The handler has not run."""
        ran = []

        def handler(invocation: cli.Invocation) -> "tuple[dict, int]":
            ran.append(invocation.command["id"])
            return {"mode": "plan", "extra": 1}, cli.EXIT_OK
        program = cli.Program("p", "P", "0", [
            cli.transaction("strict", "strict", "Requires mode.", handler,
                            schema={"type": "object", "required": ["mode"]}),
            cli.transaction("loose", "loose", "Requires nothing.", handler),
            cli.execute("act", "act", "Requires nothing.", handler),
            cli.read("look", "look", "A read.", handler),
        ])

        def answer(*argv: str) -> "tuple[int, str, str]":
            out, err = io.StringIO(), io.StringIO()
            with contextlib.redirect_stdout(out), contextlib.redirect_stderr(err):
                code = program.main(list(argv))
            return code, out.getvalue(), err.getvalue()
        self.assertEqual(answer("strict", "--field", "mode")[:2], (0, "plan\n"))
        self.assertEqual(ran, ["strict"])
        # `extra` is in data on every run of this handler, and is refused: the schema does not require it.
        for argv in (("strict", "--field", "extra"), ("strict", "--apply", "--field", "extra")):
            code, out, err = answer(*argv)
            self.assertEqual((code, out), (1, ""))
            self.assertIn("names 'extra', which 'strict' does not always return", err)
        for command in ("loose", "act"):
            code, out, err = answer(command, "--field", "mode")
            self.assertEqual((code, out), (1, ""))
            self.assertIn("its output schema requires no member", err)
        self.assertEqual(ran, ["strict"])                 # none of the refused runs reached the handler
        self.assertEqual(answer("look", "--field", "extra")[:2], (0, "1\n"))

    def test_expect_binds_apply_to_the_plan(self) -> None:
        """transaction(expect=True) declares the reserved --expect FINGERPRINT (spec 2.9, section 4): the
        plan carries a fingerprint over the action and the state it touches, and --apply --expect applies
        only the plan that fingerprint names, refusing any other before anything is written."""
        with tempfile.TemporaryDirectory() as directory:
            target = os.path.join(directory, "note.txt")
            reviewed = run("note", "write", target, "--content", "first", "--field", "fingerprint")[1].strip()
            self.assertRegex(reviewed, r"^sha256:[0-9a-f]{64}$")
            self.assertEqual(run("note", "write", target, "--content", "first", "--field", "fingerprint")[1].strip(), reviewed)
            self.assertNotEqual(run("note", "write", target, "--content", "second", "--field", "fingerprint")[1].strip(),
                                reviewed)
            code, error = failure("note", "write", target, "--content", "second", "--apply", "--expect", reviewed)
            self.assertEqual((code, error["code"]), (1, "PRECONDITION_FAILED"))
            self.assertIn("Plan again without --apply", error["hint"])
            self.assertFalse(os.path.exists(target))
            pathlib.Path(target).write_text("someone else")           # the state moves under the same action
            code, error = failure("note", "write", target, "--content", "first", "--replace", "--apply",
                                  "--expect", reviewed)
            self.assertEqual(error["code"], "PRECONDITION_FAILED")
            self.assertEqual(pathlib.Path(target).read_text(), "someone else")
            os.unlink(target)
            code, out, _ = run("note", "write", target, "--content", "first", "--apply", "--expect", reviewed, "--json")
            self.assertEqual((code, json.loads(out)["data"]["fingerprint"]), (0, reviewed))
            self.assertEqual(pathlib.Path(target).read_text(), "first")
            self.assertIn("requires --apply",
                          failure("note", "write", target, "--content", "x", "--replace", "--expect", reviewed)[1]["message"])
        described = hello.PROGRAM.descriptor(hello.PROGRAM.command_by_id("note.write"))
        expect = next(item for item in described["input"]["options"] if item["long"] == "--expect")
        self.assertEqual((expect["argument"]["type"], expect["argument"]["algorithms"], expect["requires"]),
                         ("digest", ["sha256"], ["--apply"]))
        self.assertIn("fingerprint", described["outputSchema"]["required"])

        # The fingerprint is the framing of the C library, byte for byte: the same reference strings
        # as c/tests/test_digest.c, computed apart from both.
        self.assertEqual(cli.Fingerprint().finish(),
                         "sha256:e3b0c44298fc1c149afbf4c8996fb92427ae41e4649b934ca495991b7852b855")
        self.assertEqual(cli.Fingerprint().add("ab", "c").finish(),
                         "sha256:98567ed2582c877b4f71760c31e078ab7d7bd86f42689d58325689d652f4056a")
        self.assertEqual(cli.Fingerprint().add("a", b"bc").finish(),
                         "sha256:890cb9913f8086a050b29183b982ee91719b35a2f82cfb9b00a01d6c9884031d")
        self.assertEqual(cli.Fingerprint().add("k", None).finish(),
                         "sha256:d815ac6f89858e27e4a82ec5e72a64929b510196736898158ab4b48c00410c3d")
        self.assertEqual(cli.Fingerprint().add("k", "").finish(),
                         "sha256:629d67d8c50c9d34279f5c01951a2ccdbe46930ac5da8e5b9ac52205f60a0a45")
        self.assertEqual(cli.Fingerprint().add("path", "/tmp/x").add("content", "hi").finish(),
                         "sha256:aeff1db4e0dd584988c9a8a30434603418a6ba8813483d00ef7227191cea74a0")
        with tempfile.TemporaryDirectory() as directory:
            note = os.path.join(directory, "note")
            self.assertEqual(cli.Fingerprint().add_file("k", note, 16).finish(), cli.Fingerprint().add("k", None).finish())
            pathlib.Path(note).write_text("hi")
            self.assertEqual(cli.Fingerprint().add_file("target", note, 16).finish(),
                             "sha256:a20aaeef176c63d62a064d2db7831d3b1cce5a3e99b5369f0ce16dc985f51fbd")
            with self.assertRaises(OSError):
                cli.Fingerprint().add_file("target", note, 1)          # too large
            with self.assertRaises(OSError):
                cli.Fingerprint().add_file("target", directory, 16)    # not a file

        # The declaration is whole or refused, as the C catalog validation refuses it.
        def handler(invocation: cli.Invocation) -> "tuple[dict, int]":
            return {"mode": "apply", "fingerprint": "sha256:" + "0" * 64}, cli.EXIT_OK
        bound = {"type": "object", "required": ["mode", "fingerprint"]}
        cli.transaction("t", "t", "T.", handler, expect=True, schema=bound)
        with self.assertRaises(ValueError):
            cli.transaction("t", "t", "T.", handler, expect=True, schema={"type": "object", "required": ["mode"]})
        with self.assertRaises(ValueError):
            cli.transaction("t", "t", "T.", handler, expect=True)
        with self.assertRaises(ValueError):                             # another meaning of the name
            cli.transaction("t", "t", "T.", handler, schema=bound,
                            options=[cli.option("--expect", "Else.", cli.argument("TEXT"))])
        cli.read("r", "r", "R.", handler, options=[cli.option("--expect", "Free on a read.", cli.argument("TEXT"))])

        # A handler that answers without having asked invocation.expect() is not believed.
        careless = cli.Program("p", "P", "0", [cli.transaction("t", "t", "T.", handler, expect=True, schema=bound)])
        out, err = io.StringIO(), io.StringIO()
        with contextlib.redirect_stdout(out), contextlib.redirect_stderr(err):
            code = careless.main(["t", "--apply", "--expect", "sha256:" + "0" * 64])
        self.assertEqual((code, out.getvalue()), (1, ""))
        self.assertIn("[UNEXPECTED]", err.getvalue())
        self.assertIn("answered without checking --expect", err.getvalue())
        with contextlib.redirect_stdout(io.StringIO()):
            self.assertEqual(careless.main(["t", "--apply"]), 0)

    def test_examples(self) -> None:
        """An example is an invocation the command accepts (spec 2.12, section 2): the program parses it
        when it is built and refuses it when it does not parse, as the C catalog validation does, case
        for case. describe lists the examples except in its summary; help COMMAND_ID shows them."""
        text = run("help", "note.write")[1]
        self.assertIn("\nEXAMPLES\n  maelys-hello-py note write /tmp/note.txt --content hello\n"
                      "      Plan the note: nothing is written.\n", text)
        described = json.loads(run("describe", "note.write", "--json")[1])["data"]["commands"][0]
        self.assertEqual(described["examples"][1],
                         {"words": ["note", "write", "/tmp/note.txt", "--content", "hello", "--apply"],
                          "summary": "Write it.", "x-maelys-key": "apply"})
        catalog = json.loads(run("describe", "--json")[1])["data"]["commands"]
        self.assertIn("examples", next(item for item in catalog if item["id"] == "greet"))
        self.assertNotIn("examples", next(item for item in catalog if item["id"] == "check"))   # none declared
        summary = json.loads(run("describe", "--summary", "--json")[1])["data"]["commands"]
        self.assertTrue(all("examples" not in item for item in summary))
        self.assertNotIn("EXAMPLES", run("help")[1])                    # the general help stays a screen
        # A hidden command is never offered, and answered when named (spec 2.13.1, section 6).
        self.assertNotIn("complete.candidates", json.loads(run("help", "--json")[1])["data"]["commands"])
        for words in (("help", "complete.candidates"), ("__complete", "--help")):
            envelope = json.loads(run(*words, "--json")[1])
            self.assertEqual((envelope["command"], envelope["data"]["commands"]), ("help", ["complete.candidates"]))
        # An example is a line to copy: on one line, even past the width. 0.6.1 wrapped it without a
        # mark, and each half ran as a command of its own.
        long = cli.Program("prog", "P", "1.0", [
            cli.read("long-example", "long-example", "An example past the width.", lambda i: ({}, 0),
                     operands=[cli.operand("WORD", "Words.", required=False, variadic=True)],
                     options=[cli.option("--first-quite-long-option", "First.", cli.argument("TEXT")),
                              cli.option("--second-quite-long-option", "Second.", cli.argument("TEXT"))],
                     examples=[cli.example("long-example --first-quite-long-option one --second-quite-long-option two"
                                           " -- /usr/local/bin/agent --once", "Longer than eighty columns, and whole.")])])
        self.assertIn("\nEXAMPLES\n  prog long-example --first-quite-long-option one --second-quite-long-option two"
                      " -- /usr/local/bin/agent --once\n      Longer than eighty columns, and whole.\n",
                      long.command_help(long.command_by_id("long-example")))
        self.assertIn("\nEXAMPLES\n  prog long-example --first-quite-long-option one --second-quite-long-option two"
                      " -- /usr/local/bin/agent --once\n",
                      long.command_help(long.command_by_id("long-example"), width=60))   # nor at a narrower one

        # And a line a shell reads as declared: a word no shell interprets goes bare, any other
        # single-quoted, a quote and a backslash outside the quotes. Printed raw, `$HOME` was the
        # reader's home and `*.c` their files. `describe` keeps the words themselves.
        quoted = cli.Program("prog", "P", "1.0", [
            cli.read("long-example", "long-example", "Words a shell reads.", lambda i: ({}, 0),
                     operands=[cli.operand("WORD", "Words.", required=False, variadic=True)],
                     options=[cli.option("--first-quite-long-option", "First.", cli.argument("TEXT"))],
                     examples=[cli.example("long-example --first-quite-long-option=$HOME a=b:c,d/e.f-g_h@i%j+k "
                                           "$HOME *.c it's a\\b =first a;b caf\u00e9",
                                           "Words a shell would read otherwise.")])])
        self.assertIn("\n  prog long-example '--first-quite-long-option=$HOME' a=b:c,d/e.f-g_h@i%j+k "
                      "'$HOME' '*.c' 'it'\\''s' 'a'\\\\'b' '=first' 'a;b' 'caf\u00e9'\n"
                      "      Words a shell would read otherwise.\n",
                      quoted.command_help(quoted.command_by_id("long-example")))
        self.assertEqual(quoted.descriptor(quoted.command_by_id("long-example"))["examples"][0]["words"][3:8],
                         ["$HOME", "*.c", "it's", "a\\b", "=first"])

    def test_an_example_word_is_read_back_by_every_shell(self) -> None:
        """What the help prints for a word is that word once a shell has read
        it: sh, bash, zsh and fish, each when installed. The spelling is the
        same in C (help_shell_words), which the unit test of the layout pins."""
        words = ["plain", "$HOME", "*", "it's", "a\\b", "\\\\", "'", "\\'", "a\\", "!x", "#c", "~", "=ls",
                 "{a,b}", "$(id)", "`id`", 'a"b', "<>|&;()", "[x]", "?", "^", "caf\u00e9", "--name=$x"]
        line = "printf '%s\\n' " + " ".join(cli._shell_word(word) for word in words)
        ran = 0
        for shell in ("sh", "bash", "zsh", "fish"):
            path = shutil.which(shell)
            if not path:
                continue
            with tempfile.TemporaryDirectory() as home:
                done = subprocess.run([path, "-c", line], capture_output=True, text=True, cwd=home, check=False,
                                      env={"HOME": home, "PATH": os.environ.get("PATH", ""), "x": "expanded",
                                           "LC_ALL": "C.UTF-8"})
            self.assertEqual((shell, done.returncode, done.stdout.splitlines()), (shell, 0, words), done.stderr)
            ran += 1
        self.assertGreater(ran, 0)

        def program(words: str, summary: str = "A sentence.") -> cli.Program:
            return cli.Program("prog", "P", "1.0", [
                cli.transaction("thing.make", "thing make", "Make a thing.", lambda i: ({}, 0),
                                operands=[cli.operand("ROOT", "Root."), cli.operand("NAME", "Name.", required=False),
                                          cli.operand("PATH", "Paths.", required=False, variadic=True)],
                                options=[cli.option("--mode", "Mode.", cli.argument("MODE", "choice", ["fast", "safe"]),
                                                    default="fast"),
                                         cli.option("--size", "Size.", cli.argument("BYTES", "size", minimum=1),
                                                    required=True),
                                         cli.option("--tag", "Tag.", cli.argument("TEXT"), repeatable=True,
                                                    requires=("--size",)),
                                         cli.flag("--trace", "Trace.", hidden=True)],
                                examples=[cli.example(words, summary)])])
        for words in ("thing make /root --size 1K",
                      "thing make /root --size=1K --mode safe --tag a --tag b",
                      "thing make /root --size 1K --apply --format json",
                      "thing make --size 1K -- /root",
                      "thing make /root name a b --size 1K"):
            program(words)
        for words in ("make /root --size 1K",                           # not its pattern
                      "thing makes /root --size 1K",                    # a pattern that only begins alike
                      "thing make /root",                               # a required option is missing
                      "thing make --size 1K",                           # a required operand is missing
                      "thing make /root --size 1K --nosuch",            # an option the command has lost
                      "thing make /root --size bogus",                  # a value that is not of its kind
                      "thing make /root --size 1K --mode sideways",     # a choice it does not offer
                      "thing make /root --tag a",                       # --tag requires --size
                      "thing make /root --size 1K --trace",             # a hidden option
                      "thing make /root --size 1K --help",              # asks for the help instead
                      "thing make  /root --size 1K",                    # two spaces
                      "thing make /root --size 1K ",                    # a trailing space
                      ""):
            with self.assertRaises(ValueError, msg=words):
                program(words)
        with self.assertRaises(ValueError):
            program("thing make /root --size 1K", "")
        with self.assertRaises(ValueError):
            program("thing make /root --size 1K", "A control \x1b[2J character.")
        with self.assertRaises(ValueError) as refusal:
            program("thing make /root --size 1K --nosuch")
        self.assertIn("thing.make", str(refusal.exception))
        self.assertIn("--nosuch", str(refusal.exception))
        # After a delegate's pattern the words are the other executable's: not checked, the pattern is.
        cli.Program("prog", "P", "1.0", [cli.external("tool", "tool", "A delegate.", lambda i: 0,
                                                      examples=[cli.example("tool anything --at --all", "Handed over.")])])
        with self.assertRaises(ValueError):
            cli.Program("prog", "P", "1.0", [cli.external("tool", "tool", "A delegate.", lambda i: 0,
                                                          examples=[cli.example("other anything", "Astray.")])])
        # Building a program with examples runs none of them.
        ran = []
        built = cli.Program("prog", "P", "1.0", [
            cli.transaction("write", "write", "Write.", lambda i: (ran.append(1) or {}, 0),
                            examples=[cli.example("write --apply", "Write it.")])])
        self.assertEqual((ran, built.resolved_command_id), ([], ""))

    def test_completion_scripts(self) -> None:
        """The scripts that call __complete print what c/src/app.c prints (make hello-parity-check compares
        them whole); each line here is one 0.5.33 got wrong."""
        bash = hello.PROGRAM.completion_script("bash", static=False)
        # bash 3.2 joins the slice into one word once IFS is a newline: the words are taken first.
        self.assertLess(bash.index('words=("${COMP_WORDS[@]:1:COMP_CWORD}")'), bash.index("local IFS=$'\\n'"))
        self.assertIn("complete -o filenames -F _maelys_hello_py_complete maelys-hello-py", bash)
        zsh = hello.PROGRAM.completion_script("zsh", static=False)
        # An empty answer is an empty array, so _files is reached; the words stop at the cursor.
        self.assertIn('candidates=(${(f)"$("maelys-hello-py" __complete -- "${(@)words[2,CURRENT]}" 2>/dev/null)"})', zsh)
        self.assertNotIn("(@f)", zsh)
        # Sourced after compinit or autoloaded from fpath under the name of its #compdef line.
        self.assertIn("if [[ ${funcstack[1]} == _maelys-hello-py ]]; then", zsh)
        fish = hello.PROGRAM.completion_script("fish", static=False)
        self.assertIn('$words[2..-1] "$current"', fish)
        self.assertIn('__fish_complete_path "$current"', fish)

    def test_static_completion(self) -> None:
        """`completion SHELL` prints a script that carries the candidates of the catalog and its version,
        and calls the program only after a delegate's pattern; make completion-check drives the three in
        their shell against __complete. A catalog with a word that would not be inert in a shell, and a
        program that asks for it, get the script that calls __complete."""
        for shell in ("bash", "zsh", "fish"):
            printed = run("completion", shell)[1]
            self.assertEqual(printed, hello.PROGRAM.completion_script(shell))
            self.assertIn(f"completion for maelys-hello-py {hello.VERSION}, generated from its catalog", printed)
            self.assertIn("'C|6|note write|note.write|c'", printed)
            self.assertIn("'O|5|--level|ae|low high'", printed)
            self.assertIn("'O|5|--tag|ar|'", printed)
            self.assertIn("'O|4|--trace|h|'", printed)             # hidden: carried, to be skipped
            # `o` marks the rendering options, which the script does not offer on a stream.
            self.assertIn("'O|g|--format|aeo|text json jsonl'", printed)
            self.assertIn("'O|g|--color|ae|auto always never'", printed)
            self.assertNotIn("|d'", printed)                       # no delegate here: nothing asks the program
            self.assertNotIn("complete.candidates", printed)       # a hidden command is not carried
            self.assertNotEqual(printed, hello.PROGRAM.completion_script(shell, static=False))
        self.assertEqual(json.loads(run("completion", "zsh", "--json")[1])["data"]["script"],
                         hello.PROGRAM.completion_script("zsh"))
        with self.assertRaises(ValueError):
            hello.PROGRAM.completion_script("ksh")

        def program(**keywords: object) -> cli.Program:
            return cli.Program("p", "P", "1.0", [
                cli.external("tool", "tool", "A delegate.", lambda i: 0),
                cli.stream("pipe", "pipe", "A stream.", lambda i: 0),
                cli.read("absent", "absent", "Absent.", lambda i: ({}, 0), unavailable="built without it"),
                cli.read("pick", "pick", "Pick.", lambda i: ({}, 0),
                         operands=[cli.operand("REST", "Rest.", required=False, variadic=True,
                                               choices=keywords.pop("choices", ["a", "b"]))]),
            ], **keywords)
        carried = program().completion_script("bash")
        self.assertIn("'C|4|tool|tool|d'", carried)                # a delegate: the script asks __complete
        self.assertIn('"p" __complete -- "${prev[@]}" "$cur"', carried)
        self.assertIn("'C|5|pipe|pipe|s'", carried)                # a stream: no shared option
        self.assertIn("'P|6|v|a b'", carried)
        self.assertNotIn("absent", carried)
        self.assertNotIn("|4|--", carried)                         # nothing of a delegate's is carried
        # One word outside the inert set, and the whole script is the one that calls __complete.
        for unsafe in ("it's", "a b", "$(x)", "a|b", "*", "\\"):
            asked = program(choices=["a", unsafe]).completion_script("bash")
            self.assertNotIn("_p_rows", asked, unsafe)
            self.assertIn('COMPREPLY=($("p" __complete -- "${words[@]}" 2>/dev/null))', asked)
        declined = program(static_completion=False)
        self.assertEqual(declined.completion_script("fish"), declined.completion_script("fish", static=False))
        self.assertIn("_p_rows", declined.completion_script("bash", static=True))

    def test_completion_candidates(self) -> None:
        """__complete follows builtin_complete of c/src/app.c: the same words in the same order."""
        def words(*given: str) -> list:
            return run("__complete", "--", *given)[1].split()
        self.assertEqual(words("greet", ""), [])                       # free text: the shell offers files
        self.assertEqual(words("greet", "-"), [])                      # options are offered after --
        self.assertEqual(words("greet", "--sh"), ["--shout"])
        self.assertEqual(words("limits", "--level", ""), ["low", "high"])
        self.assertEqual(words("limits", "--level=h"), ["--level=high"])
        self.assertEqual(words("greet", "--format", "j"), ["json", "jsonl"])
        self.assertEqual(words("completion", ""), ["bash", "zsh", "fish"])
        self.assertEqual(words("help", "no"), ["note.write"])
        self.assertEqual(words("limits", "--tag", "a", "--ta"), ["--tag"])     # repeatable: offered again
        self.assertEqual(words("limits", "--level", "low", "--lev"), [])       # given once: not again
        program = cli.Program("p", "P", "0", [
            cli.read("pair.one", "pair one", "One.", lambda i: ({}, 0)),
            cli.read("pair.two", "pair two", "Two.", lambda i: ({}, 0)),
            cli.read("absent", "absent", "Absent.", lambda i: ({}, 0), unavailable="built without it"),
            cli.external("tool", "tool", "A delegate.", lambda i: 0),
            cli.stream("pipe", "pipe", "A stream.", lambda i: 0, operands=[cli.operand("TARGET", "Target.")]),
        ])

        def offered(*given: str) -> list:
            out = io.StringIO()
            with contextlib.redirect_stdout(out):
                self.assertEqual(program.main(["__complete", "--", *given]), 0)
            return out.getvalue().split()
        self.assertEqual(offered("pa"), ["pair"])                      # one word for two commands
        self.assertEqual(offered("pair", ""), ["one", "two"])
        self.assertNotIn("absent", offered(""))
        self.assertNotIn("absent", offered("help", ""))                # nor as an identifier
        self.assertIn("pair.one", offered("help", ""))
        # After a delegate's pattern the words are the delegate's: none here, never this program's options.
        self.assertEqual(offered("tool", ""), [])
        self.assertEqual(offered("tool", "--"), [])
        # A stream is offered the global options it takes, never the six rendering options it refuses.
        self.assertEqual(offered("pipe", "x", "--"),
                         ["--non-interactive", "--color", "--progress", "--verbose", "--lang", "--help"])
        self.assertEqual(offered("pipe", "x", "--f"), [])
        self.assertEqual(offered("pipe", "--color", ""), ["auto", "always", "never"])

    def test_text_failure_and_format_environment(self) -> None:
        code, out, err = run("greet")
        self.assertEqual(code, 1)
        self.assertTrue(err.startswith("maelys-hello-py: [VALIDATION_FAILED]"))
        self.assertIn("Hint:", err)
        code, out, err = run("greet", env={"MAELYS_CLI_FORMAT": "json"})
        self.assertEqual(json.loads(err)["error"]["code"], "VALIDATION_FAILED")

    def test_language_corpus(self) -> None:
        """c/tests/languages.tsv, the corpus c/tests/test_language.c answers: a tag is well formed, a locale
        names a tag, a request resolves to a language, a template has its conversions, alike in C and
        Python."""
        def value(field: str) -> "str | None":
            return None if field == "-" else "" if field == '""' else field

        def available(field: str) -> list:
            return [] if field == "-" else field.split(",")

        cases = 0
        for number, line in enumerate(
                (HERE.parent.parent / "c" / "tests" / "languages.tsv").read_text(encoding="utf-8").split("\n"), 1):
            if not line or line.startswith("#"):
                continue
            fields = line.split("\t")
            where = f"c/tests/languages.tsv:{number}"
            cases += 1
            kind = fields[0]
            if kind == "tag":
                self.assertEqual(cli._language_tag_is_well_formed(value(fields[1])), fields[2] == "yes", where)
            elif kind == "locale":
                got = cli._language_from_locale(value(fields[1]))
                self.assertEqual(got, None if fields[2] == "-" else "" if fields[2] == "C" else fields[2], where)
            elif kind == "lookup":
                self.assertEqual(cli._language_lookup(value(fields[1]), available(fields[2])), value(fields[3]), where)
            elif kind == "resolve":
                got = cli._language_resolve(*(value(field) for field in fields[1:6]), available(fields[6]))
                self.assertEqual(got, value(fields[7]), where)
            elif kind == "conversions":
                self.assertEqual(" ".join(cli._template_conversions(fields[1])),
                                 "" if fields[2] == "-" else fields[2], where)
            else:
                self.fail(f"{where}: malformed line")
        self.assertGreater(cases, 100)
        with self.assertRaises(ValueError):
            cli._template_conversions("50%! off")

    def test_pattern_corpus(self) -> None:
        """c/tests/patterns.tsv, the corpus c/tests/test_pattern.c answers: Python admits the same
        patterns, refuses the others with the family and at the byte C gives, and matches the same
        values, given as str or as bytes alike."""
        checks = matches = 0
        for number, line in enumerate(
                (HERE.parent.parent / "c" / "tests" / "patterns.tsv").read_text(encoding="utf-8").split("\n"), 1):
            if not line or line.startswith("#"):
                continue
            fields = line.split("\t")
            where = f"c/tests/patterns.tsv:{number}"
            if fields[0] == "check":
                checks += 1
                try:
                    cli.Regex(fields[1])
                    self.assertEqual((fields[2], len(fields)), ("ok", 3), where)
                except cli.RegexError as error:
                    self.assertEqual(["refused", error.code, str(error.offset)], fields[2:5], where)
                    self.assertTrue(error.message, where)
            else:
                matches += 1
                # In VALUE, \xHH is a byte: such a value is searched as bytes, any other as str
                # and as its UTF-8, which must agree.
                parts = re.split(r"(\\(?:n|r|\\|u[0-9a-fA-F]{4}|x[0-9a-fA-F]{2}))", fields[2])
                data = b"".join(
                    {"\\n": b"\n", "\\r": b"\r", "\\\\": b"\\"}.get(part)
                    or (bytes([int(part[2:], 16)]) if part.startswith("\\x") else
                        chr(int(part[2:], 16)).encode("utf-8") if part.startswith("\\u") else
                        part.encode("utf-8"))
                    for part in parts if part)
                regex = cli.Regex(fields[1])
                expected = fields[3] == "yes"
                self.assertEqual(regex.search(data), expected, where)
                self.assertEqual(regex.search(data.decode("utf-8", "surrogateescape")), expected, where)
                if "\\x" not in fields[2]:
                    self.assertEqual(cli._pattern_search(fields[1], data.decode("utf-8")), expected, where)
        self.assertGreaterEqual(checks, 60)
        self.assertGreaterEqual(matches, 80)
        # What the file cannot carry: control characters, and the byte argv's
        # surrogateescape hands a Python program for what is not UTF-8.
        with self.assertRaises(cli.RegexError) as refused:
            cli._pattern_check("^a\tb$")
        self.assertEqual((refused.exception.code, refused.exception.offset), ("encoding", 2))
        self.assertTrue(cli._pattern_search("^.$", "\udcff"))
        self.assertTrue(cli._pattern_search("^[^a]$", "\udcff"))
        self.assertFalse(cli._pattern_search("^[a-z]$", "\udcff"))
        # An operand's pattern is read as an option's.
        with self.assertRaises(ValueError) as caught:
            cli.Program("p", "P", "1", [cli.read("t", "t", "x", lambda i: ({}, 0),
                                              operands=[cli.operand("N", "Name.", kind="string", pattern="^\\d+$")])])
        self.assertIn("operand N declares a pattern outside the common subset", str(caught.exception))
        self.assertIn("not of a metacharacter", str(caught.exception))

    def test_regex(self) -> None:
        """cli.Regex is the public face of the reader, C's maelys/cli/regex.h: the same families,
        offsets in UTF-8 bytes, priority to the first refusal met, str and bytes alike."""
        regex = cli.Regex("^a.b$")
        self.assertEqual(regex.states, 6)
        self.assertTrue(regex.search("a\x00b"))
        self.assertTrue(regex.search(b"a\x00b"))
        self.assertTrue(regex.search(bytearray(b"a\xffb")))
        self.assertTrue(regex.search(memoryview(b"a\xffb")))
        self.assertFalse(regex.search("a\nb"))
        self.assertFalse(regex.search("a\u2028b"))
        self.assertTrue(cli.Regex("^$").search(b""))
        self.assertTrue(cli.Regex("^.$").search("\ud800"))
        self.assertFalse(cli.Regex("^[a-z]$").search("\udc80"))
        with self.assertRaises(TypeError):
            regex.search(1)
        with self.assertRaises(TypeError):
            cli.Regex(b"^a$")
        with self.assertRaises(cli.RegexError) as refused:
            cli.Regex("")
        self.assertEqual((refused.exception.code, refused.exception.status, refused.exception.offset), ("empty", 3, 0))
        with self.assertRaises(cli.RegexError) as refused:
            cli.Regex("^(a$")
        self.assertEqual((refused.exception.code, refused.exception.status, refused.exception.offset), ("group", 7, 4))
        self.assertIsInstance(refused.exception, ValueError)
        with self.assertRaises(cli.RegexError) as refused:
            cli.Regex("x\x00y")
        self.assertEqual((refused.exception.code, refused.exception.offset), ("encoding", 1))
        # The first refusal met from the left wins; the state budget is met at the end.
        with self.assertRaises(cli.RegexError) as refused:
            cli.Regex("a" * 70000 + "\\d")
        self.assertEqual((refused.exception.code, refused.exception.offset), ("escape", 70001))
        with self.assertRaises(cli.RegexError) as refused:
            cli.Regex("a" * 70000)
        self.assertEqual((refused.exception.code, refused.exception.status, refused.exception.offset),
                         ("limit", 10, 70000))
        self.assertEqual((cli.REGEX_MAX_BOUND, cli.REGEX_MAX_DEPTH, cli.REGEX_MAX_STATES), (255, 32, 65536))
        # Bytes are read as they are searched: random bytes give what their surrogateescape str gives.
        import random
        rng = random.Random(7)
        alphabet = [0x61, 0x62, 0x0A, 0x0D, 0x00, 0xC3, 0xA9, 0xE2, 0x80, 0xA8, 0xED, 0xA0, 0xF0, 0x9F, 0xF4, 0x90, 0xFF]
        regexes = [cli.Regex(pattern) for pattern in ("^.$", "^..$", "^...$", "^[^a]+$", "^a.c$", "^.{2,4}$", "b$")]
        for _ in range(3000):
            data = bytes(rng.choice(alphabet) for _ in range(rng.randint(0, 6)))
            for compiled in regexes:
                self.assertEqual(compiled.search(data), compiled.search(data.decode("utf-8", "surrogateescape")),
                                 (compiled, data))

    def test_pattern_work_is_linear(self) -> None:
        """A value is searched by a Thompson simulation, never by `re`: the work is at most
        (len + 1) x (4 x states + 1) steps, counted by the matcher as C counts them, on (a+)+b against
        a...ac, which backtracking takes exponential time on, and on the most expensive shapes the
        subset admits."""
        for pattern in ("^(a+)+b$", "^(a|a)*b$", "^(a*)*(a?){200}b$", "(a?){255}a{255}c",
                        "^[A-Za-z0-9_][A-Za-z0-9_.-]{0,254}$", "x(a|b|ab|ba)*y"):
            states = len(cli._pattern_program(pattern)[0])
            for length in (256, 512, 1024, 2048):
                work: list = []
                cli._pattern_search(pattern, "a" * length, work)
                self.assertLessEqual(work[0], (length + 1) * (4 * states + 1), pattern)
        # The depth of the reader is the nesting of groups, never the length.
        cli._pattern_check("a" * 30000)
        self.assertTrue(cli._pattern_search("a|" * 19999 + "a", "zza"))
        with self.assertRaises(ValueError):
            cli._pattern_check("a" * 70000)

    def test_pattern_is_enforced_and_prefix_is_validated(self) -> None:
        program = cli.Program("p", "P", "1", [cli.read("tag", "tag", "x", lambda i: ({"v": i.option("--name")}, 0),
                                                   options=[cli.option("--name", "n", cli.argument("NAME", "string", pattern="^[a-z]+$"))])])
        invocation, _ = program.parse(["tag", "--name", "matching"])
        self.assertEqual(invocation.option("--name"), "matching")
        with self.assertRaises(cli.Failure) as caught:
            program.parse(["tag", "--name", "NOT-matching"])
        self.assertEqual(caught.exception.code, "VALIDATION_FAILED")
        self.assertIn("a value matching ^[a-z]+$", caught.exception.message)
        with self.assertRaises(ValueError):
            cli.Program("p", "P", "1", [cli.read("t", "t", "x", lambda i: ({}, 0),
                                              options=[cli.option("--n", "n", cli.argument("N", "string", pattern="^([a-z]+$"))])])
        code, out, _ = run("describe", "describe", "--json")
        prefix = next(o for o in json.loads(out)["data"]["commands"][0]["input"]["options"] if o["long"] == "--prefix")
        self.assertEqual(prefix["argument"]["pattern"], cli.PREFIX_GRAMMAR.pattern)
        code, error = failure("describe", "--summary", "--prefix", "Bad.")
        self.assertEqual(error["code"], "VALIDATION_FAILED")
        code, error = failure("describe", "--summary", "--prefix", "")
        self.assertEqual(error["code"], "VALIDATION_FAILED")
        self.assertEqual(failure("describe", "--summary", "--prefix", "zzz")[1]["message"], "No command in namespace: zzz.")

    def test_trunk_diagnostics_and_pager(self) -> None:
        code, out, err = run("version", "--verbose", "--progress", "always", "--pager", "always", "--json", "--compact")
        self.assertEqual((code, err), (0, ""))
        self.assertTrue(json.loads(out)["ok"])
        _, plain, _ = run("greet", "Ada")
        code, out, err = run("greet", "Ada", "--verbose", "--progress", "always")
        self.assertEqual((code, out), (0, plain))
        self.assertIn("maelys-hello-py: greeting Ada 1 time(s)\n", err)
        self.assertFalse(any(line.startswith("maelys-hello-py: [") for line in err.splitlines()))
        code, out, err = run("greet", "Ada", "--verbose=false", "--progress=never", "--pager=never")
        self.assertEqual((code, out, err), (0, plain, ""))
        self.assertEqual(failure("version", "--verbose", "--verbose")[1]["code"], "VALIDATION_FAILED")
        self.assertEqual(failure("version", "--pager=sometimes")[1]["code"], "VALIDATION_FAILED")
        code, out, _ = run("describe", "--json")
        longs = [o["long"] for o in json.loads(out)["data"]["globalOptions"]]
        self.assertEqual(longs[-6:], ["--progress", "--verbose", "--pager", "--field", "--lang", "--help"])
        code, out, _ = run("describe", "--summary", "--json")
        self.assertNotIn("globalOptions", json.loads(out)["data"])
        # No pager in a pipe, whatever PAGER names.
        with tempfile.TemporaryDirectory() as directory:
            marker = os.path.join(directory, "started")
            code, out, err = run("version", "--pager", "always",
                                 env={"PAGER": f"sh -c 'touch {marker}; cat'"})
            self.assertEqual((code, out, err), (0, "maelys-hello-py 0.1.0\n", ""))
            self.assertFalse(os.path.exists(marker))
        self.assertEqual(cli.pager_command.__name__, "pager_command")
        saved = os.environ.get("PAGER")
        try:
            os.environ["PAGER"] = "  "
            self.assertIsNone(cli.pager_command())
            os.environ["PAGER"] = "less -R 'a b'"
            self.assertEqual(cli.pager_command(), ["less", "-R", "a b"])
            os.environ["PAGER"] = "less 'unterminated"
            self.assertIsNone(cli.pager_command())
            os.environ.pop("PAGER")
            self.assertEqual(cli.pager_command(), ["less"])
        finally:
            if saved is None:
                os.environ.pop("PAGER", None)
            else:
                os.environ["PAGER"] = saved

    def test_color(self) -> None:
        # terminal_color() is the resolution behind Invocation.color_stdout/
        # color_stderr, mirroring maelys_cli_terminal_detect(): never wins; always
        # or CLICOLOR_FORCE force both streams; otherwise isatty() decides, false
        # for both under this test harness (redirected to io.StringIO).
        self.assertEqual(cli.terminal_color("never"), (False, False))
        self.assertEqual(cli.terminal_color("always"), (True, True))
        self.assertEqual(cli.terminal_color("auto"), (False, False))
        saved = os.environ.get("CLICOLOR_FORCE")
        try:
            os.environ["CLICOLOR_FORCE"] = "1"
            self.assertEqual(cli.terminal_color("auto"), (True, True))
            self.assertEqual(cli.terminal_color("never"), (False, False))
        finally:
            if saved is None:
                os.environ.pop("CLICOLOR_FORCE", None)
            else:
                os.environ["CLICOLOR_FORCE"] = saved
        # A resolved Invocation exposes the same decision; a handler reads it
        # instead of re-scanning sys.argv or the environment.
        program = cli.Program("p", "P", "1", [cli.read("c", "c", "x", lambda i:
            ({"stdout": i.color_stdout, "stderr": i.color_stderr}, 0))])
        invocation, _ = program.parse(["c", "--color", "always"])
        self.assertEqual((invocation.color, invocation.color_stdout, invocation.color_stderr),
                         ("always", True, True))
        invocation, _ = program.parse(["c"])
        self.assertEqual(invocation.color, "auto")
        self.assertFalse(invocation.color_stdout or invocation.color_stderr)
        # The runtime's own failure rendering: a resolved invocation honors
        # --color always even off a terminal.
        with tempfile.TemporaryDirectory() as directory:
            path = os.path.join(directory, "note.txt")
            run("note", "write", path, "--content", "hi", "--apply", "--json")
            code, out, err = run("note", "write", path, "--content", "again", "--color", "always")
            self.assertEqual(code, 1)
            self.assertIn("\033[31m", err)
            self.assertIn("[PRECONDITION_FAILED]", err)
        # An unresolved command line does not honor --color always (the C
        # prescan's asymmetry), but does honor an explicit --color never.
        code, out, err = run("no-such-command", "--color", "always")
        self.assertEqual(code, 1)
        self.assertNotIn("\033[31m", err)
        code, out, err = run("no-such-command", "--color", "never")
        self.assertEqual(code, 1)
        self.assertNotIn("\033[31m", err)

    def test_format_environment_ignores_unknown_values(self) -> None:
        code, out, err = run("greet", env={"MAELYS_CLI_FORMAT": "xml"})
        self.assertTrue(err.startswith("maelys-hello-py: [VALIDATION_FAILED]"))
        code, out, err = run("greet", "x", env={"MAELYS_CLI_FORMAT": "json"})
        self.assertEqual(json.loads(out)["command"], "greet")

    def test_os_errors_map_to_the_stable_codes(self) -> None:
        self.assertEqual(cli.file_error_code(errno.ENOENT), "NOT_FOUND")
        self.assertEqual(cli.file_error_code(errno.ENOTDIR), "NOT_FOUND")
        self.assertEqual(cli.file_error_code(errno.EACCES), "ACCESS_DENIED")
        self.assertEqual(cli.file_error_code(errno.EPERM), "ACCESS_DENIED")
        for number in (errno.EFBIG, errno.ELOOP, errno.EMLINK, errno.EINVAL, errno.EISDIR, cli.EFTYPE):
            self.assertEqual(cli.file_error_code(number), "VALIDATION_FAILED")
        self.assertEqual(cli.file_error_code(errno.EIO), "IO_FAILED")
        self.assertEqual(cli.file_error_code(0), "IO_FAILED")

        def missing(invocation):
            with open("/nonexistent/maelys", "rb"):
                pass
        program = cli.Program("p", "P", "1", [cli.read("m", "m", "x", missing)])
        err = io.StringIO()
        with contextlib.redirect_stderr(err):
            code = program.main(["m", "--json"])
        error = json.loads(err.getvalue())["error"]
        self.assertEqual((code, error["code"]), (1, "NOT_FOUND"))
        self.assertTrue(error["message"].startswith("/nonexistent/maelys: "))
        failure_ = cli.file_failure(cli.FileError(errno.EPERM, "file is not owned by the caller", "s"), "secret")
        self.assertEqual((failure_.code, failure_.message, failure_.hint),
                         ("ACCESS_DENIED", f"secret: {os.strerror(errno.EPERM)}", "File is not owned by the caller."))

    def test_trusted_files(self) -> None:
        secret = cli.FILE_NO_SYMLINK | cli.FILE_OWNER_CALLER | cli.FILE_PRIVATE | cli.FILE_SINGLE_LINK
        with tempfile.TemporaryDirectory() as directory:
            path = os.path.join(directory, "secret")
            cli.write_file_atomic(path, b"hunter2", 0o600, cli.WRITE_NO_REPLACE)
            with self.assertRaises(cli.FileError) as caught:
                cli.write_file_atomic(path, b"x", 0o600, cli.WRITE_NO_REPLACE)
            self.assertEqual(caught.exception.errno, errno.EEXIST)
            cli.write_file_atomic(path, b"hunter2", 0o600, cli.WRITE_REPLACE)
            self.assertEqual(stat.S_IMODE(os.stat(path).st_mode), 0o600)
            self.assertEqual(sorted(os.listdir(directory)), ["secret"])
            buffer = cli.read_trusted_file(path, secret, 1, 64)
            self.assertEqual(bytes(buffer), b"hunter2")
            cli.zero(buffer)
            self.assertEqual(bytes(buffer), bytes(7))
            self.assertEqual(bytes(cli.read_trusted_file(path, 0, 7, 7)), b"hunter2")
            cli.check_file(path, secret)
            for minimum, maximum, explanation in ((0, 6, "larger"), (8, 64, "smaller")):
                with self.assertRaises(cli.FileError) as caught:
                    cli.read_trusted_file(path, 0, minimum, maximum)
                self.assertEqual(caught.exception.errno, errno.EFBIG)
                self.assertIn(explanation, caught.exception.explanation)
            with self.assertRaises(cli.FileError) as caught:
                cli.read_trusted_file(path, 0, 9, 8)
            self.assertEqual(caught.exception.errno, errno.EINVAL)
            # Symbolic link: refused with NO_SYMLINK, followed and judged without.
            link = os.path.join(directory, "link")
            os.symlink(path, link)
            with self.assertRaises(cli.FileError) as caught:
                cli.read_trusted_file(link, cli.FILE_NO_SYMLINK, 0, 64)
            self.assertEqual(caught.exception.errno, errno.ELOOP)
            self.assertEqual(bytes(cli.read_trusted_file(link, cli.FILE_PRIVATE, 0, 64)), b"hunter2")
            with self.assertRaises(cli.FileError):
                cli.check_file(link, cli.FILE_NO_SYMLINK)
            # FILE_TRUSTED_DIRECTORY: the link is followed and the directory it
            # resolves to must be the caller's and closed to group and world.
            # What the extension loader asks of a manifest a package manager
            # linked into its prefix.
            manifest = cli.FILE_REGULAR | cli.FILE_OWNER_TRUSTED | \
                cli.FILE_NOT_WRITABLE_BY_OTHERS | cli.FILE_TRUSTED_DIRECTORY
            self.assertEqual(bytes(cli.read_trusted_file(link, manifest, 0, 64)), b"hunter2")
            cli.check_file(link, cli.FILE_TRUSTED_DIRECTORY)
            cli.check_file(path, cli.FILE_TRUSTED_DIRECTORY)
            os.chmod(directory, 0o777)
            for judge in (lambda: cli.read_trusted_file(link, manifest, 0, 64),
                          lambda: cli.check_file(link, cli.FILE_TRUSTED_DIRECTORY),
                          lambda: cli.check_file(path, cli.FILE_TRUSTED_DIRECTORY)):
                with self.assertRaises(cli.FileError) as caught:
                    judge()
                self.assertEqual(caught.exception.errno, errno.EPERM)
                self.assertIn("directory", caught.exception.explanation)
            os.chmod(directory, 0o700)
            os.unlink(link)
            # A dangling link resolves to nothing, whatever is asked of it.
            os.symlink(os.path.join(directory, "absent"), link)
            with self.assertRaises(cli.FileError):
                cli.check_file(link, cli.FILE_TRUSTED_DIRECTORY)
            os.unlink(link)
            # Hard link, permissions, FIFO, directory, missing, empty path.
            alias = os.path.join(directory, "alias")
            os.link(path, alias)
            with self.assertRaises(cli.FileError) as caught:
                cli.read_trusted_file(path, cli.FILE_SINGLE_LINK, 0, 64)
            self.assertEqual(caught.exception.errno, errno.EMLINK)
            os.unlink(alias)
            os.chmod(path, 0o644)
            with self.assertRaises(cli.FileError) as caught:
                cli.open_trusted(path, cli.FILE_PRIVATE)
            self.assertEqual((caught.exception.errno, cli.file_error_code(caught.exception.errno)),
                             (errno.EPERM, "ACCESS_DENIED"))
            descriptor = cli.open_trusted(path, cli.FILE_NOT_WRITABLE_BY_OTHERS)
            self.assertEqual(os.get_inheritable(descriptor), False)
            self.assertEqual(os.get_blocking(descriptor), True)
            os.close(descriptor)
            fifo = os.path.join(directory, "fifo")
            os.mkfifo(fifo, 0o600)
            with self.assertRaises(cli.FileError) as caught:
                cli.open_trusted(fifo, 0)
            self.assertEqual(caught.exception.errno, cli.EFTYPE)
            os.unlink(fifo)
            with self.assertRaises(cli.FileError) as caught:
                cli.read_regular_file(directory, 0, 64)
            self.assertEqual(caught.exception.errno, cli.EFTYPE)
            with self.assertRaises(cli.FileError) as caught:
                cli.read_regular_file("/nonexistent/maelys", 0, 64)
            self.assertEqual(caught.exception.errno, errno.ENOENT)
            with self.assertRaises(cli.FileError) as caught:
                cli.read_regular_file("", 0, 64)
            self.assertEqual(caught.exception.errno, errno.EINVAL)
            # An empty file within bounds, and a growing file bounded by the bytes read.
            cli.write_file_atomic(path, b"", 0o600, cli.WRITE_REPLACE)
            self.assertEqual(bytes(cli.read_trusted_file(path, 0, 0, 8)), b"")
            cli.write_file_atomic(path, b"12345678", 0o600, cli.WRITE_REPLACE)
            descriptor = cli.open_trusted(path, 0)
            with open(path, "ab") as handle:
                handle.write(b"9")
            with self.assertRaises(cli.FileError) as caught:
                cli._read_bounded(descriptor, 8, path)
            self.assertEqual(caught.exception.errno, errno.EFBIG)
            os.close(descriptor)
            self.assertEqual(len(cli.read_trusted_file(path, 0, 0, 9)), 9)
            # The transaction of the reference product writes atomically and refuses to replace.
            note = os.path.join(directory, "note.txt")
            run("note", "write", note, "--content", "hi", "--apply", "--json")
            self.assertEqual(pathlib.Path(note).read_text(), "hi")
            self.assertEqual(sorted(os.listdir(directory)), ["note.txt", "secret"])

    def test_synopsis_override(self) -> None:
        program = cli.Program("p", "P", "1", [cli.read("adopt", "adopt", "x", lambda i: ({}, 0),
                                                   operands=[cli.operand("DIR", "d")],
                                                   options=[cli.flag("--apply", "a"), cli.option("--socle-sha", "trial", cli.argument("SHA", "hex", digits=2))],
                                                   synopsis="adopt DIR [--apply]")])
        command = program.command_by_id("adopt")
        self.assertEqual(command["usage"], "adopt DIR [--apply]")
        self.assertEqual([o["long"] for o in program.descriptor(command)["input"]["options"]], ["--apply", "--socle-sha"])
        self.assertEqual(program.descriptor(command)["input"]["synopsis"], command["usage"])
        invocation, _ = program.parse(["adopt", "here", "--socle-sha", "ab"])
        self.assertEqual(invocation.option("--socle-sha"), "ab")
        with self.assertRaises(ValueError):
            cli.read("a", "a", "x", lambda i: ({}, 0), synopsis="b [--x]")

    def test_hidden_option(self) -> None:
        code, out, _ = run("describe", "greet", "--json")
        descriptor = json.loads(out)["data"]["commands"][0]
        trace = next(o for o in descriptor["input"]["options"] if o["long"] == "--trace")
        self.assertIs(trace["hidden"], True)
        self.assertNotIn("hidden", next(o for o in descriptor["input"]["options"] if o["long"] == "--shout"))
        self.assertNotIn("--trace", descriptor["usage"])
        code, out, _ = run("help", "greet")
        self.assertIn("--shout", out)
        self.assertNotIn("--trace", out)
        code, out, _ = run("__complete", "--", "greet", "--")
        self.assertIn("--shout", out)
        self.assertNotIn("--trace", out)
        code, out, err = run("greet", "x", "--trace", "--json")
        self.assertEqual((code, json.loads(out)["data"]["greeting"]), (0, "Hello, x!"))
        self.assertIn("warning: greet: name=x", err)
        with self.assertRaises(ValueError):
            cli.flag("--x", "x", hidden=True, required=True)

    def test_catalog_refuses_bad_declarations(self) -> None:
        with self.assertRaises(ValueError):
            cli.read("Bad", "bad", "x", lambda i: ({}, 0))
        with self.assertRaises(ValueError):
            cli.Program("p", "P", "1", [cli.read("a", "a", "x", lambda i: ({}, 0),
                                              options=[cli.flag("--x", "x", requires=("--y",))])])
        with self.assertRaises(ValueError):
            cli.Program("p", "P", "1", [cli.read("help", "h", "x", lambda i: ({}, 0))])


GUIDE = {
    "description": ["Prog picks a shell. Run `prog pick <SHELL>`.", "A *pick* is a choice kept."],
    "start": [
        {"text": "Declare a shell.",
         "literal": {"role": "file", "title": "~/.config/prog/shells.conf", "language": "ini",
                     "text": "[shell bash]\npath = /bin/bash\n"}},
        {"text": "Pick it.", "example": "pick#first", "result": "It prints `bash`."},
    ],
    "sections": [
        {"id": "picks", "title": "Picks", "blocks": [
            {"kind": "paragraph", "text": "Escaped: 2 \\* 3 \\< 7, and a \\` too."},
            {"kind": "definition", "term": "pick", "text": "A choice kept."},
            {"kind": "keys", "keys": "Ctrl+G o", "text": "Opens the picker."},
            {"kind": "example", "example": "pick#second", "result": "It prints `zsh`."},
            {"kind": "literal", "role": "input", "language": "sh", "text": "ssh host1.example\n"},
            {"kind": "literal", "role": "output", "text": "bash\n"},
            {"kind": "see", "section": "more"},
            {"kind": "see", "command": "later"},
        ]},
        {"id": "more", "title": "More", "blocks": [{"kind": "paragraph", "text": "More."}]},
    ],
    "commands": [
        {"command": "pick", "usage": ["`--as` names the kind."],
         "groups": [{"title": "Choose", "options": ["--as", "--text"]}]},
    ],
}
GUIDE_FRENCH = {
    "Prog picks a shell. Run `prog pick <SHELL>`.": "Lancez `prog pick <SHELL>` : Prog choisit un shell.",
    "A *pick* is a choice kept.": "Un *choix* est gardé.",
    "It prints `bash`.": "Il affiche `bash`.",
}


def guide_program(user_guide: "dict | None" = None, translations: "dict | None | str" = "french",
                  examples: "list | None" = None) -> cli.Program:
    """The catalog c/tests/test_app.c declares for its guide (guide_app), with `user_guide` as its guide
    and, unless `translations` says otherwise, its French table; None declares no language."""
    return cli.Program("prog", "Test Product", "9.9.9", [
        cli.read("pick", "pick", "Choices.", lambda i: ({}, 0),
                 operands=[cli.operand("SHELL", "Shell.", kind="choice", choices=["bash", "zsh"])],
                 options=[cli.option("--as", "Named.", cli.argument("KIND", "choice", choices=["bash", "zsh"])),
                          cli.option("--text", "Text.", cli.argument("TEXT")),
                          cli.flag("--quiet", "Quiet."), cli.flag("--trace", "Trace.", hidden=True)],
                 examples=examples if examples is not None else [
                     cli.example("pick bash", "Pick bash.", key="first"),
                     cli.example("pick zsh --as zsh", "Pick zsh.", key="second"),
                     cli.example("pick bash --text x", "No key.")]),
        cli.read("secret", "secret", "Hidden.", lambda i: ({}, 0), hidden=True),
        cli.read("later", "later", "Later.", None, unavailable="Not in this build.",
                 examples=[cli.example("later", "Later.", key="soon")]),
    ], translations={"fr": GUIDE_FRENCH} if translations == "french" else translations, user_guide=user_guide)


class UserGuide(unittest.TestCase):
    """The user guide (docs/user-guide.md), as c/tests/test_app.c tests it: the same declaration, the same
    member of describe, the same refusals in the same words."""

    def describe(self, program: cli.Program, *words: str) -> dict:
        code, out, err = run_in(program, "describe", *words, "--format", "json")
        self.assertEqual(code, 0, err)
        return json.loads(out)["data"]

    def test_describe_carries_the_guide(self) -> None:
        program = guide_program(GUIDE)
        data = self.describe(program)
        self.assertEqual(data["x-maelys-guide"], {"version": 1, **GUIDE})
        self.assertEqual(list(data["x-maelys-guide"]), ["version", "description", "start", "sections", "commands"])
        pick = next(command for command in data["commands"] if command["id"] == "pick")
        self.assertEqual(pick["examples"][0], {"words": ["pick", "bash"], "summary": "Pick bash.",
                                               "x-maelys-key": "first"})
        self.assertEqual(pick["examples"][2], {"words": ["pick", "bash", "--text", "x"], "summary": "No key."})
        # The catalog form alone carries the guide; the key goes where its example goes.
        summary = json.dumps(self.describe(program, "--summary"))
        self.assertNotIn("x-maelys-guide", summary)
        self.assertNotIn("x-maelys-key", summary)
        one = self.describe(program, "pick")
        self.assertNotIn("x-maelys-guide", one)
        self.assertEqual(one["commands"][0]["examples"][1]["x-maelys-key"], "second")
        # The same document whatever the language asked for.
        self.assertEqual(self.describe(program, "--lang", "fr"), data)
        # No guide: nothing of it in describe.
        plain = self.describe(guide_program(None, examples=[cli.example("pick bash", "Pick bash.")]))
        self.assertNotIn("x-maelys-guide", plain)
        self.assertEqual(next(command for command in plain["commands"] if command["id"] == "pick")["examples"],
                         [{"words": ["pick", "bash"], "summary": "Pick bash."}])
        # A member the guide does not declare is not written.
        self.assertEqual(self.describe(guide_program({"description": ["Fine."]}))["x-maelys-guide"],
                         {"version": 1, "description": ["Fine."]})

    def test_help_shows_the_guide(self) -> None:
        """What the help shows of a guide, in the texts c/tests/test_app.c expects (test_user_guide_help): the
        paragraph that stands alone and the steps in the help of the program, the usage and the options by
        group in the help of a command."""
        program = guide_program({
                    "description": [
                                "Escaped: 2 \\* 3 \\< 7, and a \\` too; a term *pick*, a parameter <SHELL>, then `prog pick bash --as zsh`.",
                                "Second."
                    ],
                    "start": [
                                {
                                            "text": "Later.",
                                            "example": "later#soon"
                                },
                                {
                                            "text": "See the output.",
                                            "literal": {
                                                        "role": "output",
                                                        "text": "bash\n\nzsh\n"
                                            },
                                            "result": "Two shells."
                                },
                                {
                                            "text": "Declare a shell.",
                                            "literal": {
                                                        "role": "file",
                                                        "title": "~/.config/prog/shells.conf",
                                                        "language": "ini",
                                                        "text": "[shell bash]\npath = /bin/bash\n"
                                            }
                                },
                                {
                                            "text": "Pick it.",
                                            "example": "pick#first",
                                            "result": "It prints `bash`."
                                }
                    ],
                    "commands": [
                                {
                                            "command": "pick",
                                            "usage": [
                                                        "`--as` names the kind.",
                                                        "A second paragraph."
                                            ],
                                            "groups": [
                                                        {
                                                                    "title": "Choose",
                                                                    "options": [
                                                                                "--text",
                                                                                "--as"
                                                                    ]
                                                        }
                                            ]
                                }
                    ]
        })
        # A literal stays on one line, marks are taken away, an escaped character is itself, and an example
        # of a command this build cannot run is followed by the reason.
        self.assertIn("\n\nEscaped: 2 * 3 < 7, and a ` too; a term pick, a parameter SHELL, then\nprog pick bash --as zsh.\n\nGETTING STARTED\n  1. Later.\n       prog later\n     Not available in this build: Not in this build.\n  2. See the output.\n       bash\n\n       zsh\n     Two shells.\n  3. Declare a shell.\n       ~/.config/prog/shells.conf\n         [shell bash]\n         path = /bin/bash\n  4. Pick it.\n       prog pick bash\n     It prints bash.\n\nUSAGE\n",
                      run_in(program, "--help")[1])
        out = run_in(program, "help", "pick")[1]
        self.assertIn("\nChoices.\n\n--as names the kind.\n\nA second paragraph.\n\nEXAMPLES\n", out)
        self.assertIn("\nOPTIONS\n  Choose\n    --text TEXT  Text.\n    --as KIND    Named. One of: bash, zsh.\n  Other options\n    --quiet      Quiet.\n\nGLOBAL OPTIONS\n",
                      out)
        # data.text is that text, and the same whatever the format.
        self.assertEqual(json.loads(run_in(program, "help", "--format", "json")[1])["data"]["text"],
                         run_in(program, "--help")[1])
        out = run_in(program, "--help", "--lang", "fr")[1]
        self.assertIn("\nPREMIERS PAS\n  1. Later.\n", out)
        self.assertIn("     Indisponible dans cette compilation : Not in this build.\n", out)
        self.assertIn("\n  Autres options\n    --quiet      Quiet.\n", run_in(program, "help", "pick", "--lang", "fr")[1])
        # No guide: the help of before.
        plain = guide_program(None)
        self.assertNotIn("GETTING STARTED", run_in(plain, "--help")[1])
        self.assertIn("\nOPTIONS\n  --as KIND    Named. One of: bash, zsh.\n  --text TEXT  Text.\n"
                      "  --quiet      Quiet.\n", run_in(plain, "help", "pick")[1])

    def test_refusals(self) -> None:
        translated = {"description": ["Prog picks a shell. Run `prog pick <SHELL>`."]}
        source = translated["description"][0]

        def section(*blocks: dict) -> dict:
            return {"sections": [{"id": "a", "title": "T", "blocks": list(blocks)}]}

        def notes(*groups: dict) -> dict:
            return {"commands": [{"command": "pick", "groups": list(groups)}]}

        def step(**members: object) -> dict:
            return {"start": [{"text": "Pick.", **members}]}
        one = {"kind": "paragraph", "text": "One."}
        cases = [
            ({}, None, "guide is empty"),
            ({"description": []}, None, "guide is empty"),
            ({"description": ["Run `prog pick."]}, None, "description[0] opens a literal with a backtick that does not close"),
            ({"description": ["Run <SHELL now."]}, None, "description[0] opens a parameter with '<' that does not close"),
            ({"description": ["A *pick is kept."]}, None, "description[0] opens a term with '*' that does not close"),
            ({"description": ["A *pick `bash`* is kept."]}, None, "description[0] holds a mark inside a mark"),
            ({"description": ["A `` is kept."]}, None, "description[0] holds an empty mark"),
            ({"description": ["Ends badly\\"]}, None, "description[0] ends with a backslash"),
            ({"description": ["A\ttab."]}, None, "description[0] is empty or holds a control character"),
            ({"description": [""]}, None, "description[0] is empty or holds a control character"),
            ({"start": [{"text": "Both.", "example": "pick#first", "literal": {"role": "output", "text": "bash\n"}}]},
             None, "start[0] shows an example and a literal"),
            ({"start": [{"example": "pick#first"}]}, None, "start[0].text is empty"),
            (step(example="pick"), None, "start[0].example 'pick' is not COMMAND_ID#KEY"),
            (step(example="nope#first"), None, "'nope#first' names a command the catalog does not declare"),
            (step(example="secret#first"), None, "'secret#first' names a hidden command"),
            (step(example="pick#third"), None, "'pick#third' names a key its command gives to no example"),
            (step(literal={"text": "x\n"}), None, "start[0].literal has no role"),
            (step(literal={"role": "file", "text": "x\n"}), None, "is a file without the path that is its title"),
            (step(literal={"role": "output", "text": "x\n", "title": "out"}), None, "has a title, which a file alone takes"),
            (step(literal={"role": "input", "language": "sh```", "text": "x\n"}), None,
             "has a language that is not [a-z][a-z0-9+-]*"),
            (step(literal={"role": "output", "text": "a\tb\n"}), None,
             "has a text that is empty or holds a control character"),
            ({"start": None}, None, "counts entries it does not declare"),
            ({"sections": [{"id": "Picks", "title": "T", "blocks": [one]}]}, None,
             "sections[0] has an id that is not [a-z][a-z0-9-]*"),
            ({"sections": [{"id": "a", "title": "T", "blocks": [one]}, {"id": "a", "title": "U", "blocks": [one]}]},
             None, "sections[a] is declared twice"),
            ({"sections": [{"id": "a", "title": "", "blocks": [one]}]}, None, "sections[a].title is empty"),
            ({"sections": [{"id": "a", "title": "T"}]}, None, "sections[a] has no block"),
            (section({"text": "No kind."}), None, "sections[a].blocks[0] has no kind"),
            (section({"kind": "definition", "term": "term"}), None, "blocks[0] lacks a member its kind requires"),
            (section({"kind": "paragraph", "text": "One.", "term": "term"}), None,
             "blocks[0] has a member its kind does not take"),
            (section({"kind": "see", "section": "a", "command": "pick"}), None,
             "points to a section or to a command, one of the two"),
            (section({"kind": "see"}), None, "points to a section or to a command, one of the two"),
            (section({"kind": "see", "section": "nowhere"}), None,
             "points to the section 'nowhere', which the guide does not declare"),
            (section({"kind": "see", "command": "secret"}), None, "points to the command 'secret', which is hidden"),
            (section({"kind": "see", "command": "nope"}), None,
             "points to the command 'nope', which the catalog does not declare"),
            ({"commands": [{"command": "pick"}]}, None, "commands[pick] says nothing"),
            ({"commands": [{"command": "nope", "usage": ["Fine."]}]}, None,
             "names the command 'nope', which the catalog does not declare"),
            ({"commands": [{"command": "secret", "usage": ["Fine."]}]}, None,
             "names the command 'secret', which is hidden"),
            ({"commands": [{"command": "pick", "usage": ["Fine."]}, {"command": "pick", "usage": ["Fine."]}]}, None,
             "commands[pick] is declared twice"),
            ({"commands": [{"command": "pick", "usage": ["Run `prog pick."]}]}, None,
             "commands[pick].usage[0] opens a literal"),
            (notes({"title": "G", "options": []}), None, "commands[pick].groups[0] names no option"),
            (notes({"title": "G", "options": ["--nope"]}), None,
             "names the option --nope, which the command does not declare"),
            (notes({"title": "G", "options": ["--trace"]}), None, "names the option --trace, which is hidden"),
            (notes({"title": "G", "options": ["--as", "--as"]}), None,
             "names the option --as, which a group already holds"),
            (notes({"title": "G", "options": ["--as"]}, {"title": "H", "options": ["--as"]}), None,
             "commands[pick].groups[1] names the option --as, which a group already holds"),
            (notes({"title": "", "options": ["--as"]}), None, "commands[pick].groups[0].title is empty"),
            (translated, {"fr": {source: "Prog choisit un shell. Lancez `prog <SHELL>`."}},
             "without the literals and the parameters of its source"),
            (translated, {"fr": {source: "Prog choisit un shell."}},
             "without the literals and the parameters of its source"),
            (translated, {"fr": {source: "Lancez `prog pick <SHELL>."}},
             "translates the guide text description[0] into one that opens a literal"),
        ]
        for guide, translations, detail in cases:
            with self.subTest(detail=detail, guide=guide):
                with self.assertRaises(ValueError) as raised:
                    guide_program(guide, translations=translations)
                self.assertIn(detail, str(raised.exception))
        # A key of an example is a name, once in its command.
        for examples, detail in (
                ([cli.example("pick bash", "Pick bash.", key="First")],
                 "has an example whose key 'First' is not [a-z][a-z0-9-]*"),
                ([cli.example("pick bash", "Pick bash.", key="one"), cli.example("pick zsh", "Pick zsh.", key="one")],
                 "has two examples with the key 'one'")):
            with self.assertRaises(ValueError) as raised:
                guide_program(None, examples=examples)
            self.assertIn(detail, str(raised.exception))


class AgentGuidance(unittest.TestCase):
    """The text for agents (C: maelys_cli_app_t.agent_guidance): it closes the general help, each line a
    paragraph wrapped at its own indentation, and describe carries it as x-maelys-guidance."""
    GUIDANCE = ("STORE\n  The store lives in ~/.local/share/prog and this sentence is long enough to pass the width "
                "of a line so that it folds under its own indentation.\n\nLast line.\n")

    def program(self, **keywords: object) -> cli.Program:
        return cli.Program("prog", "P", "1", [cli.read("a", "a", "A.", lambda i: ({}, 0))], **keywords)

    def test_help_and_describe(self) -> None:
        program = self.program(agent_guidance=self.GUIDANCE, translations={"fr": {self.GUIDANCE: "DÉPÔT\n  Ici.\n"}})
        _, out, _ = run_in(program, "--help")
        self.assertTrue(out.endswith(
            "never from this text.\n\nSTORE\n"
            "  The store lives in ~/.local/share/prog and this sentence is long enough to\n"
            "  pass the width of a line so that it folds under its own indentation.\n\nLast line.\n"), out)
        # In the language asked for when a table translates it, whole.
        self.assertTrue(run_in(program, "--help", "--lang", "fr")[1].endswith("\n\nDÉPÔT\n  Ici.\n"))
        # The help of a command does not carry it.
        self.assertNotIn("STORE", run_in(program, "help", "a")[1])
        data = json.loads(run_in(program, "describe", "--format", "json")[1])["data"]
        self.assertEqual(data["x-maelys-guidance"], self.GUIDANCE)
        self.assertNotIn("x-maelys-guidance", json.loads(run_in(program, "describe", "--summary", "--format", "json")[1])["data"])
        # None declared: the help ends on AGENTS and describe says nothing of it.
        plain = self.program()
        self.assertTrue(run_in(plain, "--help")[1].endswith("never from this text.\n"))
        self.assertNotIn("x-maelys-guidance", json.loads(run_in(plain, "describe", "--format", "json")[1])["data"])

    def test_refusals(self) -> None:
        for guidance in ("A\ttab.", "Bell\a.", 3):
            with self.assertRaises(ValueError) as raised:
                self.program(agent_guidance=guidance)
            self.assertIn("agent guidance is lines of text", str(raised.exception))


class CallableParentCompletion(unittest.TestCase):
    def test_parent_keeps_visible_child_words_and_unique_operand_choices(self):
        reply = lambda invocation: ({}, 0)
        program = cli.Program("fixture", "Fixture", "1", [
            cli.read("catalog", "catalog", "Catalog.", reply, operands=[
                cli.operand("MODE", "Mode.", required=False, kind="choice", choices=["summaries", "all"])]),
            cli.read("catalog.summaries", "catalog summaries", "Summaries.", reply),
            cli.read("catalog.details", "catalog details", "Details.", reply),
            cli.read("catalog.hidden", "catalog hidden", "Hidden.", reply, hidden=True),
            cli.read("catalog.gone", "catalog gone", "Gone.", reply, unavailable="Not installed."),
        ])
        def words(*arguments):
            output, error = io.StringIO(), io.StringIO()
            with contextlib.redirect_stdout(output), contextlib.redirect_stderr(error):
                code = program.main(["__complete", "--format", "text", "--", *arguments])
            self.assertEqual(code, 0, error.getvalue())
            return output.getvalue().splitlines()
        self.assertEqual(words("catalog", ""), ["summaries", "all", "details"])
        self.assertEqual(words("catalog", "d"), ["details"])
        self.assertEqual(words("catalog", "summaries", ""), [])
        self.assertEqual(words("catalog", "all", ""), [])
        self.assertNotIn("details", words("catalog", "--"))
        # The static Bash, Zsh and Fish tables are held to these words by
        # completion-check, on the same catalog of completion_surface.py.


if __name__ == "__main__":
    unittest.main()
