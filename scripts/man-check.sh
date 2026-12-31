#!/bin/sh
# Renders the manual page of the reference programs with tools/maelys-cli-man
# and holds it to the rules of the help: no hidden command or option, an
# unavailable command marked, the exit status of the contract, the same
# source twice for the same catalog and date, and no warning from mandoc
# where mandoc is installed. usage: scripts/man-check.sh BUILD_DIR
set -eu
build=$1
work=$(mktemp -d "${TMPDIR:-/tmp}/maelys-cli-man.XXXXXX")
trap 'rm -rf "$work"' EXIT HUP INT TERM
failures=0
fail() {
    printf 'man-check: %s\n' "$1" >&2
    failures=$((failures + 1))
}
sections="NAME SYNOPSIS DESCRIPTION COMMANDS GLOBAL_OPTIONS EXIT_STATUS ENVIRONMENT SEE_ALSO"
render() { # render NAME PROGRAM..., the page holding the headings $sections (_ a space)
    name=$1
    shift
    MAELYS_COMMANDS_PATH=/nonexistent tools/maelys-cli-man --date 2026-01-01 "$@" >"$work/$name.1" ||
        fail "$name: no page"
    MAELYS_COMMANDS_PATH=/nonexistent tools/maelys-cli-man --date 2026-01-01 "$@" >"$work/$name.again" ||
        fail "$name: no page the second time"
    cmp -s "$work/$name.1" "$work/$name.again" || fail "$name: two renderings differ"
    if command -v mandoc >/dev/null 2>&1; then
        lint=$(mandoc -T lint "$work/$name.1" 2>&1 || true)
        [ -z "$lint" ] || fail "$name: mandoc -T lint: $lint"
    fi
    for section in $sections; do
        section=$(printf '%s' "$section" | tr _ ' ')
        grep -q "^\.SH $section\$" "$work/$name.1" || fail "$name: no $section section"
    done
    grep -q '^\.TH .* 1 2026-01-01 ' "$work/$name.1" || fail "$name: no title line with the date given"
}
render maelys-hello "$build/bin/maelys-hello"
render hello-py python3 -B python/examples/hello.py
render catalog-surface "$build/tests/catalog_surface"
render default-surface "$build/tests/default_surface"
render maelys "$build/bin/maelys"
# A hidden command or option is never on the page; an unavailable one is
# there, marked with its reason.
page="$work/catalog-surface.1"
! grep -q '__complete' "$page" || fail "catalog-surface: the hidden __complete is on the page"
! grep -q '^\.SS "hidden"' "$page" || fail "catalog-surface: the hidden command is on the page"
! grep -q 'hidden\\-flag' "$page" || fail "catalog-surface: the hidden option is on the page"
grep -q '^Not available in this build: ' "$page" || fail "catalog-surface: an unavailable command is not marked"
grep -q '^\.B 2$' "$page" || fail "catalog-surface: exit status 2 is missing"
# The product's guidance is prose of its own section; the examples are lines to copy.
grep -q '^\.SH NOTES$' "$work/maelys.1" || fail "maelys: its guidance is not in NOTES"
grep -q '^\.SH EXAMPLES$' "$work/maelys-hello.1" || fail "maelys-hello: no EXAMPLES"
grep -q 'default\\-surface \[options\] runs' "$work/default-surface.1" || fail "default-surface: the default command is not told"
# A page in another language: from the product's tables (x-maelys-translations)
# and the framework's; a text the table leaves out stays in English; the same
# page from C and Python; a program without that language gives its English
# page; --untranslated names what the table lacks.
render default-surface-py python3 -B python/tests/default_surface.py
sections="NOM SYNOPSIS DESCRIPTION COMMANDES OPTIONS_GLOBALES CODE_DE_RETOUR ENVIRONNEMENT VOIR_AUSSI"
render default-surface-fr --lang fr "$build/tests/default_surface"
render default-surface-fr-py --lang fr python3 -B python/tests/default_surface.py
grep -q "^Montrer un fichier ; c'est la commande par d\\\\\[u00E9\]faut" "$work/default-surface-fr.1" || fail "default-surface --lang fr: the purpose is not translated"
grep -q "^Watch the entries on stdout" "$work/default-surface-fr.1" || fail "default-surface --lang fr: an untranslated text is not in English"
# The same catalog gives the same page from C and from Python, byte for
# byte, in English and in French: default_surface declares it word for word
# in both, and the usage Python spells is C's (0.12.1).
cmp -s "$work/default-surface.1" "$work/default-surface-py.1" ||
    fail "default-surface: the C and Python pages differ: $(diff "$work/default-surface.1" "$work/default-surface-py.1" | head -4 | tr '\n' ' ')"
cmp -s "$work/default-surface-fr.1" "$work/default-surface-fr-py.1" ||
    fail "default-surface --lang fr: the C and Python pages differ: $(diff "$work/default-surface-fr.1" "$work/default-surface-fr-py.1" | head -4 | tr '\n' ' ')"
MAELYS_COMMANDS_PATH=/nonexistent tools/maelys-cli-man --date 2026-01-01 --lang fr-CA "$build/bin/maelys-hello" >"$work/hello-fr.1"
cmp -s "$work/maelys-hello.1" "$work/hello-fr.1" || fail "maelys-hello --lang fr-CA: a program without French is not its English page"
missing=$(tools/maelys-cli-man --lang fr --untranslated "$build/tests/default_surface")
printf '%s\n' "$missing" | grep -qx "Watch the entries on stdout." || fail "--untranslated does not name a text the table lacks"
! printf '%s\n' "$missing" | grep -qx "List the entries." || fail "--untranslated names a translated text"
! printf '%s\n' "$missing" | grep -q "^NAME\$\|^Optional\.\$" || fail "--untranslated names a text of the framework"
# The same page for a documentation site (--format mdx): the same blocks, one
# heading per section, a command line in a code block; the same bytes from C
# and Python, in English and in French; read from a catalog file as from the
# program; and no text of a catalog read as JSX, an expression or markup.
mdx() { # mdx NAME ARGS...: the MDX page into $work/NAME.mdx
    name=$1
    shift
    MAELYS_COMMANDS_PATH=/nonexistent tools/maelys-cli-man --format mdx "$@" >"$work/$name.mdx" ||
        fail "$name: no MDX page"
}
mdx default "$build/tests/default_surface"
mdx default-py python3 -B python/tests/default_surface.py
mdx default-fr --lang fr "$build/tests/default_surface"
mdx default-fr-py --lang fr python3 -B python/tests/default_surface.py
cmp -s "$work/default.mdx" "$work/default-py.mdx" || fail "default-surface --format mdx: C and Python differ"
cmp -s "$work/default-fr.mdx" "$work/default-fr-py.mdx" || fail "default-surface --format mdx --lang fr: C and Python differ"
for heading in "# default-surface" "## Synopsis" "## Commands" "## Global options" "## Exit status" "### \`show\`"; do
    grep -qxF "$heading" "$work/default.mdx" || fail "default-surface --format mdx: no line '$heading'"
done
grep -qxF "## Options globales" "$work/default-fr.mdx" || fail "default-surface --format mdx --lang fr: not in French"
grep -q '^\.\(TH\|SH\|TP\)' "$work/default.mdx" && fail "default-surface --format mdx: a roff request in the MDX page"
mdx default-body --body-only "$build/tests/default_surface"
head -n 1 "$work/default-body.mdx" | grep -q '^# ' && fail "default-surface --body-only: the page still has its title"
"$build/tests/default_surface" describe --format json >"$work/default.json"
mdx default-file --catalog "$work/default.json" default-surface
cmp -s "$work/default.mdx" "$work/default-file.mdx" || fail "default-surface --catalog: not the page the program gives"
python3 - "$work/default.json" "$work/trap.json" <<'PY'
import json, sys
envelope = json.load(open(sys.argv[1]))
envelope["data"]["x-maelys-summary"] = "<b>bold</b> {props} *stars* `ticks` [link](x) # & \\"
json.dump(envelope, open(sys.argv[2], "w"))
PY
mdx trap --catalog "$work/trap.json" default-surface
grep -qxF '&lt;b&gt;bold&lt;/b&gt; &#123;props&#125; \*stars\* \`ticks\` \[link\](x) \# &amp; \\' "$work/trap.mdx" ||
    fail "--format mdx: a catalog text is not escaped for MDX: $(sed -n 3p "$work/trap.mdx")"
# A user guide (docs/user-guide.md): default_surface declares one with every
# kind of block. The page opens on what the product says, then its start and
# its sections, then the reference; what the framework said under DESCRIPTION
# is said under SYNTAX and NOTES. The same bytes from C and Python, in
# English and in French, in roff and in MDX, as the comparisons above hold;
# scripts/typescript-parity-check.py holds the Node runtime to them, once it
# is built.
page="$work/default-surface.1"
order=$(grep -n '^\.SH ' "$page" | sed 's/^[0-9]*:\.SH //' | tr '\n' '|')
expected='NAME|SYNOPSIS|DESCRIPTION|GETTING STARTED|LABELS|SAVING|SYNTAX|COMMANDS|GLOBAL OPTIONS|EXAMPLES|EXIT STATUS|ENVIRONMENT|NOTES|SEE ALSO|'
[ "$order" = "$expected" ] || fail "default-surface: the sections of a page with a guide are '$order'"
sed -n '/^\.SH DESCRIPTION$/{n;p;}' "$page" | grep -q '^A line that names no command shows a file: \\fBdefault' ||
    fail "default-surface: DESCRIPTION does not open on the guide's description"
[ "$(grep -c 'a program of the agent\\-cli/v2 contract' "$page")" = 1 ] ||
    fail "default-surface: the sentence of the contract is not on the page once"
sed -n '/^\.SH NOTES$/{n;p;}' "$page" | grep -q 'a program of the agent\\-cli/v2 contract' ||
    fail "default-surface: the sentence of the contract is not under NOTES"
sed -n '/^\.SH SYNTAX$/{n;p;}' "$page" | grep -q 'default\\-surface \[options\] runs' ||
    fail "default-surface: the rule of the default command is not under SYNTAX"
grep -q '^\.IP "1\." 4$' "$page" || fail "default-surface: the steps of the start are not numbered"
grep -qx 'default\\-surface show notes.txt' "$page" || fail "default-surface: the example a step names is not a line to copy"
grep -qx '\\fB~/.config/default\\-surface/labels.conf\\fR' "$page" || fail "default-surface: the path of a file is not shown"
grep -qx '\[label draft\]' "$page" || fail "default-surface: the content of a file is not shown as written"
grep -q '^\.B Shape$' "$page" || fail "default-surface: the options are not under the titles of their groups"
grep -qx 'See SAVING.' "$page" || fail "default-surface: a pointer to a section is not written"
grep -q '^See \\fBdefault\\-surface save\\fR under COMMANDS\.$' "$page" || fail "default-surface: a pointer to a command is not written"
! grep -q '`\|\*label\*\|<FILE>`' "$page" || fail "default-surface: a mark of the guide is on the page: $(grep -n '`\|\*label\*' "$page" | head -2 | tr '\n' ' ')"
grep -q '2 \* 3 < 7' "$page" || fail "default-surface: an escaped character of the guide is not itself"
! grep -q '\\ ' "$page" || fail "default-surface: an unpaddable space, which a reader would copy as a no-break space"
grep -q '^\.SH PREMIERS PAS$' "$work/default-surface-fr.1" || fail "default-surface --lang fr: GETTING STARTED is not translated"
grep -q '^\.SH \\\[u00C9\]TIQUETTES$' "$work/default-surface-fr.1" || fail "default-surface --lang fr: the title of a section is not translated"
# In MDX: a section of the guide under an anchor made of its id, which a link
# names whatever the language; a step an item of a numbered list with its
# code inside; a literal in a fence with its language.
for line in '<a id="labels"></a>' '## Labels' '## Getting started' '1. Show a file.' '   ```sh' '```ini' \
    'See [Saving](#saving).' '<a id="command.save"></a>' '**Shape**' '- `q`: Quits.'; do
    grep -qxF -- "$line" "$work/default.mdx" || fail "default-surface --format mdx: no line '$line'"
done
grep -qxF '<a id="labels"></a>' "$work/default-fr.mdx" || fail "default-surface --format mdx --lang fr: the anchor of a section follows the language"
grep -qxF '## Étiquettes' "$work/default-fr.mdx" || fail "default-surface --format mdx --lang fr: the title of a section is not translated"
grep -qF '](#saving).' "$work/default-fr.mdx" || fail "default-surface --format mdx --lang fr: a link does not name the id"
head -n 1 "$work/default-body.mdx" | grep -q '^# \|^---\|^import ' && fail "default-surface --body-only: a title, a frontmatter or an import"
# --untranslated names the texts of the guide the table lacks, titles and
# long sections included, and none it translates.
printf '%s\n' "$missing" | grep -qx "Saving" || fail "--untranslated does not name the title of a section the table lacks"
printf '%s\n' "$missing" | grep -qxF 'A text is planned first, then saved. 2 \* 3 \< 7.' || fail "--untranslated does not name a paragraph of the guide"
! printf '%s\n' "$missing" | grep -qx "Labels" || fail "--untranslated names a translated title"
! printf '%s\n' "$missing" | grep -qx "GETTING STARTED" || fail "--untranslated names a heading of the framework"
# The same page from the program, from the envelope it writes, from the
# catalog alone and from the aggregate of maelys-cli-reference: the guide and
# the translations are read in each, and no program is run for a file.
python3 - "$work/default.json" "$work" <<'PY'
import copy, json, sys
envelope, work = json.load(open(sys.argv[1])), sys.argv[2]
data = envelope["data"]
def write(name, document):
    json.dump(document, open(f"{work}/{name}.json", "w"))
write("raw", data)
write("aggregate", {"contract": "agent-cli/v2", "programs": {"other": {"program": "other", "commands": []}, "default-surface": data}})
unversioned = copy.deepcopy(data); del unversioned["version"]
write("unversioned", {"contract": "agent-cli/v2", "programs": {"default-surface": unversioned}})
# The page of before: the same catalog without the guide.
without = copy.deepcopy(data); del without["x-maelys-guide"]
write("without", without)
future = copy.deepcopy(data); future["x-maelys-guide"] = {"version": 2, "chapters": [{"anything": True}]}
write("future", future)
def broken(name, change):
    document = copy.deepcopy(data); change(document["x-maelys-guide"]); write(name, document)
broken("bad-reference", lambda guide: guide["start"][0].update(example="show#nowhere"))
broken("bad-mark", lambda guide: guide["description"].__setitem__(0, "An open `literal."))
broken("bad-group", lambda guide: guide["commands"][0]["groups"][0]["options"].append("--nope"))
broken("bad-section", lambda guide: guide["sections"][0]["blocks"].append({"kind": "see", "section": "nowhere"}))
def french(document):
    table = document["x-maelys-translations"]["languages"]["fr"]
    source = "A line that names no command shows a file: `default-surface -- <FILE>`."
    table[source] = "Une ligne sans commande montre un fichier."
document = copy.deepcopy(data); french(document); write("bad-translation", document)
# Texts no format may read as its own syntax.
trap = copy.deepcopy(data)
guide = trap["x-maelys-guide"]
guide["description"] = [
    "export \\<b>bold\\</b> {props} \\*stars\\* \\`tick\\` [link](x) # & | \\\\ `a \\`\\`b\\`\\` c` <NAME> *term*",
    "import nothing: this is a sentence.", ".TH not a request, 'nor this, \\\\fB neither."]
guide["sections"][1]["blocks"].append({"kind": "literal", "role": "output", "text": ".SH not a heading\n'quote\n```\nexport const a = {b}\n\\fBraw\n"})
write("trap", trap)
PY
for source in raw aggregate; do
    mdx "from-$source" --catalog "$work/$source.json" default-surface
    cmp -s "$work/default.mdx" "$work/from-$source.mdx" || fail "--catalog: the page from the $source file is not the page the program gives"
done
PATH=/nonexistent "$(command -v python3)" tools/maelys-cli-man --date 2026-01-01 --catalog "$work/raw.json" default-surface >"$work/offline.1" 2>"$work/offline.err" ||
    fail "--catalog: a file is not rendered without any program to run: $(cat "$work/offline.err")"
cmp -s "$work/default-surface.1" "$work/offline.1" || fail "--catalog: the roff page from a file is not the page the program gives"
tools/maelys-cli-man --catalog "$work/unversioned.json" default-surface >"$work/unversioned.out" 2>"$work/unversioned.err" &&
    fail "--catalog: an aggregate that names no version is rendered without --version"
grep -q 'pass --version' "$work/unversioned.err" || fail "--catalog: no word of --version for an aggregate without one"
tools/maelys-cli-man --date 2026-01-01 --catalog "$work/unversioned.json" --version 9.9.9 default-surface >"$work/versioned.1" ||
    fail "--catalog --version: no page"
grep -q '^\.TH DEFAULT\\-SURFACE 1 2026-01-01 "Default surface 9.9.9"' "$work/versioned.1" || fail "--catalog --version: the version given is not the page's"
grep -q '^\.SH GETTING STARTED$' "$work/versioned.1" || fail "--catalog --version: the guide of the aggregate is lost"
# A version of the guide this generator does not know: the whole page is the
# one of before, and one line on stderr says so. No member of it is read.
tools/maelys-cli-man --date 2026-01-01 --catalog "$work/without.json" default-surface >"$work/without.1" 2>"$work/without.err" || fail "no guide: no page"
[ ! -s "$work/without.err" ] || fail "no guide: something on stderr: $(cat "$work/without.err")"
! grep -q 'GETTING STARTED\|^\.SH SYNTAX\|^\.SH LABELS' "$work/without.1" || fail "no guide: a section of a guide is on the page"
sed -n '/^\.SH DESCRIPTION$/{n;p;}' "$work/without.1" | grep -q '^Default surface 1.0.0, a program of the agent' ||
    fail "no guide: DESCRIPTION does not open as it did"
tools/maelys-cli-man --date 2026-01-01 --catalog "$work/future.json" default-surface >"$work/future.1" 2>"$work/future.err" || fail "a guide of version 2: no page"
cmp -s "$work/without.1" "$work/future.1" || fail "a guide of version 2: not the page of a catalog without a guide"
grep -q 'version 2, which this generator does not read' "$work/future.err" || fail "a guide of version 2: stderr does not say it is left out: $(cat "$work/future.err")"
# A version 1 that breaks a rule: no page, not a byte of one, and the member named.
refused() { # refused NAME TEXT: the catalog NAME.json is refused with TEXT on stderr, in roff and in MDX
    for form in roff mdx; do
        if tools/maelys-cli-man --format "$form" --catalog "$work/$1.json" default-surface >"$work/$1.out" 2>"$work/$1.err"; then
            fail "$1 ($form): a guide that breaks a rule is rendered"
        fi
        [ ! -s "$work/$1.out" ] || fail "$1 ($form): part of a page is written"
        grep -qF -- "$2" "$work/$1.err" || fail "$1 ($form): stderr does not name the member: $(cat "$work/$1.err")"
    done
}
refused bad-reference "Catalog guide start[0].example 'show#nowhere' names a key its command gives to no example."
refused bad-mark "Catalog guide description[0] opens a literal with a backtick that does not close."
refused bad-group "Catalog guide commands[show].groups[0] names the option --nope, which the command does not declare."
refused bad-section "points to the section 'nowhere', which the guide does not declare."
refused bad-translation "Catalog language 'fr' translates the guide text description[0] without the literals and the parameters of its source"
# No text of a guide is read as roff or as MDX: a line that looks like a
# request, a backslash, a tag, an expression, markup, a statement of a module.
tools/maelys-cli-man --date 2026-01-01 --catalog "$work/trap.json" default-surface >"$work/trap-guide.1" || fail "trap: no page"
if command -v mandoc >/dev/null 2>&1; then
    lint=$(mandoc -T lint "$work/trap-guide.1" 2>&1 || true)
    [ -z "$lint" ] || fail "trap: mandoc -T lint: $lint"
    text=$(mandoc -T ascii -O width=200 "$work/trap-guide.1" | sed 's/.\x08//g')
    for line in "export <b>bold</b> {props} *stars* \`tick\` [link](x) # & | \\ a \`\`b\`\` c NAME term" \
        ".TH not a request, 'nor this, \\fB neither." ".SH not a heading" "'quote" "\\fBraw"; do
        printf '%s\n' "$text" | grep -qF -- "$line" || fail "trap: the manual page does not show '$line' as written"
    done
fi
! grep -q '^\.SH NOT A HEADING\|^\.TH NOT\|^\.SH not\|^\.TH not' "$work/trap-guide.1" || fail "trap: a text of the guide is a roff request"
mdx trap-guide --body-only --catalog "$work/trap.json" default-surface
grep -qxF '&#101;xport &lt;b&gt;bold&lt;/b&gt; &#123;props&#125; \*stars\* \`tick\` \[link\](x) \# &amp; \| \\ ```a ``b`` c``` *NAME* **term**' "$work/trap-guide.mdx" ||
    fail "trap: a paragraph of the guide is not escaped for MDX: $(grep -n 'bold' "$work/trap-guide.mdx")"
grep -qxF '&#105;mport nothing: this is a sentence.' "$work/trap-guide.mdx" || fail "trap: a paragraph that starts with import is a statement in MDX"
grep -qxF '````text' "$work/trap-guide.mdx" || fail "trap: a literal holding a fence does not get a longer one"
statements=$(awk '
    /^```/ { match($0, /^`+/)
             if (!fence) { fence = RLENGTH; next }
             if (RLENGTH >= fence && $0 ~ /^`+$/) { fence = 0; next } }
    !fence && /^(import|export)( |$)/ { print NR ": " $0 }' "$work/trap-guide.mdx")
[ -z "$statements" ] || fail "trap: a line of the MDX page starts a statement outside a fence: $statements"
grep -qxF 'export const a = {b}' "$work/trap-guide.mdx" || fail "trap: a line of a literal is not written as it is inside its fence"
if [ "$failures" -ne 0 ]; then
    printf '%s man check(s) failed\n' "$failures" >&2
    exit 1
fi
printf 'man-check: ok\n'
