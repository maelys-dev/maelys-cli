#!/usr/bin/env python3
# SPDX-License-Identifier: MPL-2.0
"""The C, Python and Node runtimes answer the same common declarations."""
import argparse
import json
import os
from pathlib import Path
import subprocess
import sys
import tempfile

ROOT = Path(__file__).resolve().parent.parent
parser = argparse.ArgumentParser(description=__doc__)
parser.add_argument("--build", default="build/release")
args = parser.parse_args()
build = ROOT / args.build
sys.path.insert(0, str(ROOT / "scripts"))
from hello_words import WORD_LISTS  # noqa: E402

env = dict(os.environ, MAELYS_CLI_FORMAT="json", LC_ALL="C.UTF-8", PYTHONDONTWRITEBYTECODE="1")
env.pop("MAELYS_CLI_LANG", None)
def run(program, words):
    result = subprocess.run([*map(str, program), *words], cwd=ROOT, env=env, capture_output=True, text=True, timeout=20)
    output = result.stdout if result.returncode in (0, 2) else result.stderr
    return result.returncode, json.loads(output)

hello = [[build / "bin/maelys-hello"], [sys.executable, "-B", ROOT / "python/examples/hello.py"],
         ["node", ROOT / "typescript/examples/hello.mjs"]]
cases = [
    ["greet", "Ada"], ["greet", "Ada", "--shout", "--times", "2"],
    ["greet", "Ada", "--times", "0"], ["greet", "--help"], ["greet", "Ada", "--times", "bad", "--help"],
    ["unknown", "--unknown"],
    ["greet", "Ada", "--limit", "1"], ["greet", "Ada", "--shout", "--shout"],
    ["limits", "--memory", "2G", "--wall-time", "3s", "--offset=-2", "--level", "high", "--tag", "a", "--tag", "b"],
    ["limits", "--strict", "--lenient"], ["limits", "--memory", "4m"], ["limits", "--wall-time", "5S"],
]
def normalize(reply):
    status, result = reply
    if not result["ok"]:
        return status, result["command"], result["error"]["code"]
    data = result["data"]
    if result["command"] == "help": data = data["commands"]
    return status, result["command"], data

count = 0
for words in cases:
    replies = [normalize(run(program, words)) for program in hello]
    # Existing sample products intentionally differ: Python's greet adds lines,
    # and limits adds digest:null and the two mode flags. Compare every C field,
    # while requiring Python and Node to carry identical additional fields.
    if replies[0][0] == 0 and replies[0][1] in ("greet", "limits"):
        if replies[1][2] != replies[2][2]:
            raise SystemExit("typescript-parity: Node differs from the Python sample data")
        keys = set(replies[0][2])
        replies = [(status, command, {k: v for k, v in data.items() if k in keys}) for status, command, data in replies]
    if replies[1:] != [replies[0]] * 2:
        raise SystemExit("typescript-parity: differing reply for " + repr(words) + ": " + repr(replies))
    count += 1

# Compare the shared option value vocabulary without conflating product prose.
members = ("name", "type", "choices", "minimum", "maximum", "algorithms", "digits", "pattern")
descriptors = []
for program in hello:
    descriptor = run(program, ["describe", "limits"])[1]["data"]["commands"][0]
    descriptors.append({item["long"]: {k: v for k, v in item.get("argument", {}).items() if k in members}
                        for item in descriptor["input"]["options"]})
if descriptors[1:] != [descriptors[0]] * 2:
    raise SystemExit("typescript-parity: limits declaration differs: " + repr(descriptors))

# Different products can have extra commands. Compare the C/Python oracle with
# Node on word lists whose selected prefix is common, keeping candidate order.
for words in WORD_LISTS:
    answers = [run(program, ["__complete", "--", *words])[1]["data"]["records"] for program in hello]
    common_ids = set(x["word"] for x in answers[1])
    # For root/help discovery C declares extra sample commands; their words
    # are outside the shared reference product, as in hello-parity-check.py.
    if words[0] in ("", "he", "help", "describe"):
        answers[0] = [x for x in answers[0] if x["word"] in common_ids]
    if answers[2] != answers[1]:
        raise SystemExit("typescript-parity: completion differs for " + repr(words) + ": " + repr(answers[1:]))
    count += 1

with tempfile.TemporaryDirectory(prefix="maelys-three-runtime-") as temp:
    target = str(Path(temp) / "note")
    plan = ["note", "write", target, "--content", "same plan"]
    fingerprints = [run(p, plan)[1]["data"]["fingerprint"] for p in hello]
    if len(set(fingerprints)) != 1: raise SystemExit("typescript-parity: absent-file fingerprints differ")
    Path(target).write_text("previous content")
    fingerprints = [run(p, plan + ["--replace"])[1]["data"]["fingerprint"] for p in hello]
    if len(set(fingerprints)) != 1: raise SystemExit("typescript-parity: existing-file fingerprints differ")

defaults = [[build / "tests/default_surface"], [sys.executable, "-B", ROOT / "python/tests/default_surface.py"],
            ["node", ROOT / "typescript/tests/surface.mjs", "--default-fixture"]]
for words in [[], ["--label", "x"], ["--", "file"], ["--help"], ["--label", "x", "--help"],
              ["--label", "x", "file"], ["--count", "0"], ["show", "file"], ["list", "--limit", "3"],
              ["save", "--content", "x"], ["save", "--content", "x", "--apply"], ["missing"]]:
    replies = [normalize(run(program, words)) for program in defaults]
    if replies[1:] != [replies[0]] * 2: raise SystemExit("typescript-parity: default differs for " + repr(words) + ": " + repr(replies))
    count += 1

# The help is one text for the three runtimes: the same declaration gives the same sections in the same order,
# folded at the same columns, in English and in French. data.text is compared whole, byte for byte.
helps = 0
for words in [["--help"], ["help"], ["help", "show"], ["help", "list"], ["help", "save"], ["help", "watch"],
              ["help", "help"], ["help", "version"], ["help", "describe"], ["help", "completion"],
              ["show", "--help"], ["save", "--help"]]:
    for language in ([], ["--lang", "fr"]):
        texts = []
        for program in defaults:
            status, result = run(program, words + language)
            if status != 0 or result["command"] != "help":
                raise SystemExit("typescript-parity: no help for " + repr(words + language) + ": " + repr(result))
            texts.append(result["data"]["text"])
        if texts[1:] != [texts[0]] * 2:
            differing = next(index for index in (1, 2) if texts[index] != texts[0])
            lines = next(((a, b) for a, b in zip(texts[0].splitlines(), texts[differing].splitlines()) if a != b),
                         ("(one text is longer)", ""))
            raise SystemExit("typescript-parity: the help of " + repr(words + language) + " differs between C and "
                             + ("Python", "Node")[differing - 1] + ": " + repr(lines))
        helps += 1

# The user guide is one declaration for the three runtimes (docs/user-guide.md): the catalog form of describe
# carries the same x-maelys-guide, and each example the key the guide names it by.
guides = []
for program in defaults:
    data = run(program, ["describe"])[1]["data"]
    keys = {command["id"]: [example.get("x-maelys-key") for example in command.get("examples", [])]
            for command in data["commands"] if command["id"] in ("show", "list", "save", "watch")}
    # With it, what a manual page reads beside the contract: the line under the name, the text for agents and
    # the product's tables of translations.
    guides.append((data.get("x-maelys-guide"), keys, data.get("x-maelys-summary"), data.get("x-maelys-guidance"),
                   data.get("x-maelys-translations")))
if None in guides[0] or guides[1:] != [guides[0]] * 2:
    differing = next((index for index in (1, 2) if guides[index] != guides[0]), 0)
    member = next((name for name, left, right in zip(
        ("x-maelys-guide", "the keys of the examples", "x-maelys-summary", "x-maelys-guidance",
         "x-maelys-translations"), guides[0], guides[differing]) if left != right or left is None), "a member")
    raise SystemExit("typescript-parity: " + member + " differs between C and "
                     + ("C itself, which declares none", "Python", "Node")[differing] + ": " + repr(guides[differing]))
for program in defaults:
    for words in (["describe", "--summary"], ["describe", "show"], ["describe", "--summary", "--prefix", "show"]):
        if "x-maelys-guide" in run(program, words)[1]["data"]:
            raise SystemExit("typescript-parity: " + repr(words) + " carries the guide, which the catalog form alone does")
# The reference program declares one guide too, the example a product copies: the same in its three versions.
hello_guides = [run(program, ["describe"])[1]["data"].get("x-maelys-guide") for program in hello]
if hello_guides[0] is None or hello_guides[1:] != [hello_guides[0]] * 2:
    raise SystemExit("typescript-parity: the user guide of maelys-hello differs between its three versions: "
                     + repr(hello_guides))

# The manual page and its MDX form are renderings of that one catalog: tools/maelys-cli-man writes the same
# bytes from the three programs, in English and in French, guide, text for agents and translations included.
pages = 0
for form in ("roff", "mdx"):
    for language in ([], ["--lang", "fr"]):
        rendered = []
        for program in defaults:
            result = subprocess.run([sys.executable, "-B", str(ROOT / "tools/maelys-cli-man"), "--date", "2026-01-01",
                                     "--format", form, *language, *map(str, program)], cwd=ROOT, env=env,
                                    capture_output=True, text=True, timeout=60)
            if result.returncode != 0 or not result.stdout:
                raise SystemExit("typescript-parity: no " + form + " page from " + repr(list(map(str, program))) + ": "
                                 + result.stderr)
            rendered.append(result.stdout)
        if rendered[1:] != [rendered[0]] * 2:
            differing = next(index for index in (1, 2) if rendered[index] != rendered[0])
            lines = next(((a, b) for a, b in zip(rendered[0].splitlines(), rendered[differing].splitlines()) if a != b),
                         ("(one page is longer)", ""))
            raise SystemExit("typescript-parity: the " + form + " page " + repr(language) + " differs between C and "
                             + ("Python", "Node")[differing - 1] + ": " + repr(lines))
        if "GETTING STARTED" not in rendered[0].upper() and "PREMIERS PAS" not in rendered[0].upper():
            raise SystemExit("typescript-parity: the " + form + " page does not render the user guide")
        pages += 1
print("typescript-parity: ok (" + str(count) + " three-runtime cases, " + str(helps) + " help texts, "
      + str(pages) + " manual pages, one user "
      "guide with the extension members a manual reads, typed declarations, absent/existing-file fingerprints)")
