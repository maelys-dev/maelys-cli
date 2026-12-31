SHELL := /bin/sh

CC ?= cc
CXX ?= c++
AR ?= ar
PREFIX ?= /usr/local
DESTDIR ?=
BUILD ?= build/release

# What the caller adds comes after the include paths of this tree: a copy of
# the library installed where CPPFLAGS points (-I/opt/homebrew/include, as
# Homebrew sets it) must not shadow the headers being built and tested.
CPPFLAGS ?=
CFLAGS ?= -O2 -g
CXXFLAGS ?= -O2 -g
WARNINGS := -Wall -Wextra -Wpedantic -Werror -Wconversion -Wshadow \
	-Wstrict-prototypes -Wmissing-prototypes -Wformat=2
COMMON_CPPFLAGS := -Ic/include -Ic/src -D_POSIX_C_SOURCE=200809L \
	-D_XOPEN_SOURCE=700 -D_DEFAULT_SOURCE -D_DARWIN_C_SOURCE \
	-DMAELYS_CLI_COMMANDS_DIR='"$(PREFIX)/share/maelys/commands"'
COMMON_CFLAGS := -std=c11 $(WARNINGS)
COMMON_CXXFLAGS := -std=c++17 -Wall -Wextra -Wpedantic -Werror

VERSION := $(shell sed -n '1p' VERSION)

# The pinned dependencies live under one root the socle gives, never beside
# this repository ([dependencies] apart in maelys-release.conf):
# `maelys-release dependencies . --apply` materialises them on a machine and
# prints MAELYS_DEPENDENCIES_DIR, the managed scripts/checkout-dependencies.sh
# does the same in a job. A build with no root fails on its own message
# instead of reading whatever sits beside the repository. One dependency at
# a time still overrides through its own variable.
MAELYS_DEPENDENCIES_DIR ?=

# maelys-json is the JSON reader of the framework: its pinned checkout built
# on demand, or an installed copy (MAELYS_JSON_CFLAGS/MAELYS_JSON_LIBS from
# pkg-config). Pin: dependencies/maelys-json.pin.
MAELYS_JSON_DIR ?= $(MAELYS_DEPENDENCIES_DIR)/maelys-json
# Built inside this tree, per build variant (release, asan-ubsan, ...), with
# the same CFLAGS/LDFLAGS: recursive make passes BUILD along, so the
# dependency must not be looked up in the sibling's own build directory.
MAELYS_JSON_BUILD := $(abspath $(BUILD))/maelys-json
MAELYS_JSON_LIB ?= $(MAELYS_JSON_BUILD)/lib/libmaelys-json.a
MAELYS_JSON_CFLAGS ?= -I$(MAELYS_JSON_DIR)/include
MAELYS_JSON_LIBS ?= $(MAELYS_JSON_LIB)
HEADERS := $(wildcard c/include/maelys/*.h c/include/maelys/cli/*.h c/src/*.h \
	c/cli/*.h c/tests/*.h)

SOURCES := c/src/version.c c/src/values.c c/src/environment.c c/src/files.c \
	c/src/digest.c c/src/json.c c/src/terminal.c c/src/process.c c/src/catalog.c \
	c/src/invocation.c c/src/pattern.c c/src/language.c c/src/i18n_fr.c c/src/app.c
OBJECTS := $(patsubst c/%.c,$(BUILD)/%.o,$(SOURCES))
LIB := $(BUILD)/lib/libmaelys_cli.a
# Manifest discovery reads untrusted JSON through maelys-json; it lives in
# its own archive so the core stays dependency-free.
EXTENSION_SOURCES := c/src/extension.c
EXTENSION_OBJECTS := $(patsubst c/%.c,$(BUILD)/%.o,$(EXTENSION_SOURCES))
EXTENSION_LIB := $(BUILD)/lib/libmaelys_cli_extension.a

EMBED := tools/maelys-cli-embed
AGENT_TEXTS := share/agents/instructions-block.md share/agents/maelys-cli-guide.md \
	share/agents/claude-skill.md
EMBEDDED := $(BUILD)/generated/agent_texts.c
HELLO_SCHEMAS := $(wildcard c/examples/hello/schemas/*.json)
HELLO_SCHEMA_SYMBOLS := $(foreach schema,$(HELLO_SCHEMAS),\
	hello_$(subst -,_,$(basename $(notdir $(schema))))_schema=$(schema))
HELLO_GENERATED := $(BUILD)/generated/hello_schemas.c $(BUILD)/generated/hello_schemas.h
DISPATCHER_SOURCES := c/cli/main.c c/cli/agents.c
DISPATCHER_OBJECTS := $(patsubst c/%.c,$(BUILD)/%.o,$(DISPATCHER_SOURCES)) \
	$(BUILD)/generated/agent_texts.o
DISPATCHER := $(BUILD)/bin/maelys
EXAMPLE := $(BUILD)/bin/maelys-hello

TEST_NAMES := test_values test_pattern test_language test_json test_files test_digest test_process \
	test_catalog test_app test_extension
TESTS := $(addprefix $(BUILD)/tests/,$(TEST_NAMES))
HEADER_CPP := $(BUILD)/tests/header_cpp
PC := $(BUILD)/pkgconfig/maelys-cli.pc
EXTENSION_PC := $(BUILD)/pkgconfig/maelys-cli-extension.pc

# A build directory remembers the command line it was made with, and drops
# what it holds when that line changes. Each variant already has its own
# directory; this is for the flags a hand passes inside one: `make check
# CC=gcc` after a build with cc used to relink the objects of cc without
# recompiling one of them, which is how a diagnostic only one compiler emits
# stays invisible until CI. maelys-json compares its flags this way too, and
# maelys-warden asked what this repository did; the answer was nothing.
#
# The comparison is made while the makefile is read, and the stale objects
# are removed there, rather than through a stamp every rule depends on: the
# make of macOS is 3.81, which compares modification times to the second, so
# an object written in the same second as the stamp reads as up to date and
# is silently kept.
CFLAGS_STAMP := $(BUILD)/cflags.stamp
BUILD_COMMAND_LINE := CC=$(CC) CXX=$(CXX) CPPFLAGS=$(COMMON_CPPFLAGS) $(MAELYS_JSON_CFLAGS) $(CPPFLAGS) CFLAGS=$(CFLAGS) $(COMMON_CFLAGS) CXXFLAGS=$(CXXFLAGS) $(COMMON_CXXFLAGS) LDFLAGS=$(LDFLAGS)
# Neither on `make clean`, nor on a dry run: `make -n` prints what a build
# would do and must write nothing.
DRY_RUN := $(findstring n,$(firstword -$(MAKEFLAGS)))
ifeq ($(filter clean uninstall,$(MAKECMDGOALS))$(DRY_RUN),)
BUILD_FLAGS_CHANGED := $(shell mkdir -p $(BUILD) && \
	{ printf '%s\n' '$(BUILD_COMMAND_LINE)' | cmp -s - $(CFLAGS_STAMP) 2>/dev/null || \
	  { printf '%s\n' '$(BUILD_COMMAND_LINE)' > $(CFLAGS_STAMP); echo changed; }; })
ifeq ($(BUILD_FLAGS_CHANGED),changed)
$(info $(BUILD): built with another command line; its objects and binaries are removed)
$(shell rm -rf $(BUILD)/src $(BUILD)/cli $(BUILD)/lib $(BUILD)/bin $(BUILD)/tests \
	$(BUILD)/fuzz $(BUILD)/generated $(BUILD)/maelys-json)
endif
endif

.PHONY: all check test fuzz fuzz-smoke tsan-check refusal-issues-check header-check check-version cli-check embed-check commit-check api-doc-check agent-doc-check doc-topics-check i18n-check python-check hello-parity-check completion-check python-doc-check man-check envelope-schema-check pattern-ecma-check install \
	install-check uninstall dist clean asan-ubsan analyze cmake-check describe-schema-check \
	conformance-check agents-install

all: $(LIB) $(EXTENSION_LIB) $(DISPATCHER) $(EXAMPLE) $(PC) $(EXTENSION_PC)

$(BUILD)/%.o: c/%.c $(HEADERS)
	@mkdir -p $(@D)
	$(CC) $(COMMON_CPPFLAGS) $(CPPFLAGS) $(CFLAGS) $(COMMON_CFLAGS) -c $< -o $@

$(LIB): $(OBJECTS)
	@mkdir -p $(@D)
	$(AR) rcs $@ $^

$(MAELYS_JSON_BUILD)/lib/libmaelys-json.a:
	@test -f $(MAELYS_JSON_DIR)/include/maelys/json.h || \
		{ echo "no pinned maelys-json at '$(MAELYS_JSON_DIR)': MAELYS_DEPENDENCIES_DIR must name the root 'maelys-release dependencies . --apply' materialised, or MAELYS_JSON_DIR its pinned checkout, or MAELYS_JSON_CFLAGS/MAELYS_JSON_LIBS an installed maelys-json" >&2; exit 1; }
	$(MAKE) -C $(MAELYS_JSON_DIR) BUILD=$(MAELYS_JSON_BUILD)

$(BUILD)/src/extension.o: c/src/extension.c $(HEADERS) $(MAELYS_JSON_LIB)
	@mkdir -p $(@D)
	$(CC) $(COMMON_CPPFLAGS) $(MAELYS_JSON_CFLAGS) $(CPPFLAGS) $(CFLAGS) $(COMMON_CFLAGS) -c $< -o $@

$(EXTENSION_LIB): $(EXTENSION_OBJECTS)
	@mkdir -p $(@D)
	$(AR) rcs $@ $^

# The commit stamped into the generated agent texts, next to the version
# (tools/maelys-cli-commit); a stamp file so a commit change alone (no
# template or VERSION change) still triggers regeneration.
COMMIT_STAMP := $(BUILD)/generated/commit.txt
$(COMMIT_STAMP): tools/maelys-cli-commit FORCE
	@mkdir -p $(@D)
	@commit=$$(tools/maelys-cli-commit); \
	if [ ! -f $@ ] || [ "$$(cat $@ 2>/dev/null)" != "$$commit" ]; then \
		printf '%s' "$$commit" > $@; \
	fi
.PHONY: FORCE
FORCE:

$(EMBEDDED): $(AGENT_TEXTS) $(EMBED) VERSION $(COMMIT_STAMP)
	@mkdir -p $(@D)
	{ printf 'const char maelys_agents_version[] = "%s";\n' "$(VERSION)"; \
	  $(EMBED) --define VERSION=$(VERSION) --define COMMIT=$$(cat $(COMMIT_STAMP)) \
	    maelys_agents_instructions_block=share/agents/instructions-block.md \
	    maelys_agents_guide=share/agents/maelys-cli-guide.md \
	    maelys_agents_claude_skill=share/agents/claude-skill.md; } > $@.tmp
	mv $@.tmp $@

# JSON Schemas of the example are ordinary files embedded at build time.
$(BUILD)/generated/hello_schemas.c: $(HELLO_SCHEMAS) $(EMBED)
	@mkdir -p $(@D)
	$(EMBED) $(HELLO_SCHEMA_SYMBOLS) > $@.tmp
	mv $@.tmp $@

$(BUILD)/generated/hello_schemas.h: $(HELLO_SCHEMAS) $(EMBED)
	@mkdir -p $(@D)
	$(EMBED) --header $(HELLO_SCHEMA_SYMBOLS) > $@.tmp
	mv $@.tmp $@

$(BUILD)/generated/agent_texts.o: $(EMBEDDED)
	@mkdir -p $(@D)
	$(CC) $(COMMON_CPPFLAGS) $(CPPFLAGS) $(CFLAGS) $(COMMON_CFLAGS) -c $< -o $@

$(BUILD)/cli/%.o: c/cli/%.c $(HEADERS)
	@mkdir -p $(@D)
	$(CC) $(COMMON_CPPFLAGS) $(CPPFLAGS) $(CFLAGS) $(COMMON_CFLAGS) -c $< -o $@

$(DISPATCHER): $(DISPATCHER_OBJECTS) $(EXTENSION_LIB) $(LIB) $(MAELYS_JSON_LIB)
	@mkdir -p $(@D)
	$(CC) $(CFLAGS) $(COMMON_CFLAGS) $(DISPATCHER_OBJECTS) $(EXTENSION_LIB) $(LIB) $(MAELYS_JSON_LIBS) $(LDFLAGS) -o $@

# The example is a plain product: core archive only, no maelys-json.
$(EXAMPLE): c/examples/hello/main.c $(HELLO_GENERATED) $(LIB) $(HEADERS)
	@mkdir -p $(@D)
	$(CC) $(COMMON_CPPFLAGS) $(CPPFLAGS) -I$(BUILD)/generated $(CFLAGS) $(COMMON_CFLAGS) \
		$< $(BUILD)/generated/hello_schemas.c $(LIB) $(LDFLAGS) -o $@

# A product declaring every macro of catalog.h, so describe-schema-check can
# validate what the framework serializes and not only what a product needs.
$(BUILD)/tests/catalog_surface: c/tests/catalog_surface.c $(LIB) $(HEADERS)
	@mkdir -p $(@D)
	$(CC) $(COMMON_CPPFLAGS) $(CPPFLAGS) $(CFLAGS) $(COMMON_CFLAGS) $< $(LIB) $(LDFLAGS) -o $@

# A program that declares a default command; python/tests/default_surface.py
# is its twin, and c/tests/test_cli.sh compares their answers.
$(BUILD)/tests/default_surface: c/tests/default_surface.c $(LIB) $(HEADERS)
	@mkdir -p $(@D)
	$(CC) $(COMMON_CPPFLAGS) $(CPPFLAGS) $(CFLAGS) $(COMMON_CFLAGS) $< $(LIB) $(LDFLAGS) -o $@

# Fuzzing, as maelys-release's conventions name it. Each harness of
# c/tests/fuzz is built twice. With -DMAELYS_CLI_FUZZ_REPLAY it is a plain
# program replaying c/tests/fuzz/corpus/NAME, every truncation and single-byte
# mutation of each file included: `make fuzz-smoke`, seconds long, any
# compiler, part of `check` and therefore of `asan-ubsan`. With
# -fsanitize=fuzzer it is the libFuzzer binary of `make fuzz`, bounded by
# FUZZ_TIME seconds per harness, which writes what it finds under
# $(FUZZ_BUILD)/corpus and never into the committed corpus. Apple clang ships
# no libFuzzer: on macOS, FUZZ_CC names a clang that does. Under `make fuzz`,
# fuzz_pattern is also held to RE2 (c/tests/fuzz/re2_oracle.cc, found through
# pkg-config, libre2-dev in dependencies/packages); FUZZ_RE2=no runs it
# without that reference, which the CI never does.
FUZZ_NAMES := fuzz_run fuzz_values fuzz_pattern fuzz_json fuzz_manifest
FUZZ_REPLAYS := $(addprefix $(BUILD)/fuzz/,$(FUZZ_NAMES))
FUZZ_CC ?= clang
FUZZ_CXX ?= clang++
FUZZ_RE2 ?= yes
FUZZ_CXX_RUNTIME := $(if $(filter Darwin,$(shell uname -s)),-lc++,-lstdc++)
FUZZ_TIME ?= 30
FUZZ_BUILD := build/fuzz

$(BUILD)/fuzz/fuzz_manifest: c/tests/fuzz/fuzz_manifest.c c/tests/fuzz/replay.h $(EXTENSION_LIB) $(LIB) $(MAELYS_JSON_LIB) $(HEADERS)
	@mkdir -p $(@D)
	$(CC) $(COMMON_CPPFLAGS) $(CPPFLAGS) $(CFLAGS) $(COMMON_CFLAGS) -DMAELYS_CLI_FUZZ_REPLAY $< $(EXTENSION_LIB) $(LIB) $(MAELYS_JSON_LIBS) $(LDFLAGS) -o $@

$(BUILD)/fuzz/%: c/tests/fuzz/%.c c/tests/fuzz/replay.h c/tests/catalog_surface.c $(LIB) $(HEADERS)
	@mkdir -p $(@D)
	$(CC) $(COMMON_CPPFLAGS) $(CPPFLAGS) $(CFLAGS) $(COMMON_CFLAGS) -DMAELYS_CLI_FUZZ_REPLAY $< $(LIB) $(LDFLAGS) -o $@

fuzz-smoke: $(FUZZ_REPLAYS)
	@for name in $(FUZZ_NAMES); do \
		$(BUILD)/fuzz/$$name c/tests/fuzz/corpus/$${name#fuzz_} || exit 1; \
	done

fuzz: $(MAELYS_JSON_LIB)
	@mkdir -p $(FUZZ_BUILD)/bin
	@for name in $(FUZZ_NAMES); do \
		extra=; case $$name in fuzz_manifest) extra="$(MAELYS_JSON_CFLAGS) $(EXTENSION_SOURCES) $(MAELYS_JSON_LIBS)";; \
		fuzz_pattern) if [ "$(FUZZ_RE2)" = no ]; then \
				echo "fuzz_pattern: FUZZ_RE2=no, held to no reference engine"; \
			elif pkg-config --exists re2; then \
				$(FUZZ_CXX) -std=c++17 -O1 -g -fsanitize=fuzzer-no-link,address,undefined \
					$$(pkg-config --cflags re2) -c c/tests/fuzz/re2_oracle.cc \
					-o $(FUZZ_BUILD)/re2_oracle.o || exit 1; \
				extra="-DMAELYS_CLI_FUZZ_RE2 $(FUZZ_BUILD)/re2_oracle.o $$(pkg-config --libs re2) $(FUZZ_CXX_RUNTIME)"; \
			else \
				echo "fuzz_pattern: RE2 not found by pkg-config (libre2-dev, brew re2); FUZZ_RE2=no runs without it" >&2; exit 1; \
			fi;; esac; \
		$(FUZZ_CC) $(COMMON_CPPFLAGS) $(CPPFLAGS) -std=c11 -O1 -g \
			-fsanitize=fuzzer,address,undefined -fno-sanitize-recover=undefined \
			c/tests/fuzz/$$name.c $(SOURCES) $$extra -o $(FUZZ_BUILD)/bin/$$name || exit 1; \
		rm -rf $(FUZZ_BUILD)/corpus/$$name && mkdir -p $(FUZZ_BUILD)/corpus/$$name && \
		cp c/tests/fuzz/corpus/$${name#fuzz_}/* $(FUZZ_BUILD)/corpus/$$name/ && \
		$(FUZZ_BUILD)/bin/$$name -max_total_time=$(FUZZ_TIME) -timeout=5 -max_len=4096 \
			-artifact_prefix=$(FUZZ_BUILD)/ $(FUZZ_BUILD)/corpus/$$name || exit 1; \
	done

$(BUILD)/tests/test_extension: c/tests/test_extension.c $(EXTENSION_LIB) $(LIB) $(MAELYS_JSON_LIB) $(HEADERS)
	@mkdir -p $(@D)
	$(CC) $(COMMON_CPPFLAGS) $(CPPFLAGS) $(CFLAGS) $(COMMON_CFLAGS) $< $(EXTENSION_LIB) $(LIB) $(MAELYS_JSON_LIBS) $(LDFLAGS) -o $@

# test_files links its own files.c with the fault hook enabled, so every
# system-call failure path is exercised; the released archive has no hook.
$(BUILD)/tests/test_files: c/tests/test_files.c c/src/files.c $(LIB) $(HEADERS)
	@mkdir -p $(@D)
	$(CC) $(COMMON_CPPFLAGS) $(CPPFLAGS) -DMAELYS_CLI_FAULT_HOOK=maelys_cli_test_fault \
		$(CFLAGS) $(COMMON_CFLAGS) c/tests/test_files.c c/src/files.c $(LIB) $(LDFLAGS) -o $@

# test_pattern links its own pattern.c with the allocation hook enabled, as
# test_files does with files.c, and runs threads: the deepest pattern on a
# small stack, and one handle searched by eight at once.
$(BUILD)/tests/test_pattern: c/tests/test_pattern.c c/src/pattern.c $(LIB) $(HEADERS)
	@mkdir -p $(@D)
	$(CC) $(COMMON_CPPFLAGS) $(CPPFLAGS) -DMAELYS_CLI_ALLOC_HOOK=maelys_cli_test_alloc \
		$(CFLAGS) $(COMMON_CFLAGS) -pthread c/tests/test_pattern.c c/src/pattern.c $(LIB) $(LDFLAGS) -o $@

$(BUILD)/tests/test_%: c/tests/test_%.c $(LIB) $(HEADERS)
	@mkdir -p $(@D)
	$(CC) $(COMMON_CPPFLAGS) $(CPPFLAGS) $(CFLAGS) $(COMMON_CFLAGS) $< $(LIB) $(LDFLAGS) -o $@

$(HEADER_CPP): c/tests/header_cpp.cpp $(LIB)
	@mkdir -p $(@D)
	$(CXX) $(COMMON_CPPFLAGS) $(CPPFLAGS) $(CXXFLAGS) $(COMMON_CXXFLAGS) $< -c -o $@.o
	$(CXX) $@.o $(LIB) $(LDFLAGS) -o $@

$(BUILD)/pkgconfig/%.pc: pkgconfig/%.pc.in VERSION
	@mkdir -p $(@D)
	sed -e 's|@PREFIX@|$(PREFIX)|g' -e 's|@VERSION@|$(VERSION)|g' $< > $@

test: $(TESTS)
	@for test in $(TESTS); do echo "== $$test"; $$test || exit 1; done

# Every refusal of the line names its cause in error.issues (agent-cli/v2
# 2.23.0, section 8): the codes the kit cannot reach through the built-ins,
# on the catalog surface; typescript-check runs it on the Node surface.
refusal-issues-check: $(BUILD)/tests/catalog_surface
	python3 -B scripts/refusal-issues-check.py $(BUILD)/tests/catalog_surface

cli-check: $(DISPATCHER) $(EXAMPLE) $(BUILD)/tests/default_surface
	./c/tests/test_cli.sh $(BUILD)/bin

embed-check: $(EMBED)
	CC=$(CC) ./c/tests/test_embed.sh ./$(EMBED)

commit-check: tools/maelys-cli-commit
	./c/tests/test_commit.sh ./tools/maelys-cli-commit

header-check: $(HEADER_CPP)
	$(HEADER_CPP)

check-version:
	@test "$(VERSION)" = "$$(sed -n 's/^#define MAELYS_CLI_VERSION "\([^"]*\)"/\1/p' c/include/maelys/cli/version.h)"
	@grep -q "^## $(VERSION)" CHANGELOG.md
	python3 -B scripts/sync-typescript-version.py --check

api-doc-check:
	./scripts/api-doc-check.sh

agent-doc-check:
	./scripts/agent-doc-check.sh

doc-topics-check:
	./scripts/doc-topics-check.sh

# python-check and conformance-check need python3; they are part of check
# wherever python3 exists, as the C library itself does not need Python.
# The generated reference (docs/cli.md, docs/cli-contract.json) is no
# longer verified here: maelys-release regenerates and compares both,
# locally with 'maelys-release check .' and in CI through check-product.yml.
check: layout-check test fuzz-smoke tsan-check cli-check refusal-issues-check embed-check commit-check header-check check-version api-doc-check agent-doc-check doc-topics-check python-doc-check
	@if command -v python3 >/dev/null 2>&1; then $(MAKE) i18n-check python-check hello-parity-check completion-check conformance-check describe-schema-check envelope-schema-check man-check; \
	else echo "i18n-check, python-check, hello-parity-check, completion-check, conformance-check, describe-schema-check, envelope-schema-check, man-check: skipped (python3 not found)"; fi
	@if command -v node >/dev/null 2>&1; then $(MAKE) pattern-ecma-check; \
	else echo "pattern-ecma-check: skipped (node not found)"; fi

# The Python framework: python/maelys_cli.py, its reference product
# c/tests/patterns.tsv read by V8, the ECMA-262 side of the subset an
# argument.pattern is written in: the patterns the subset admits compile,
# the values match as c/src/pattern.c and Python say. The libc stands for
# POSIX ERE in test_pattern, RE2 in `make fuzz`.
pattern-ecma-check:
	node scripts/pattern-ecma-check.js c/tests/patterns.tsv

# The framework's translations, i18n/*.tsv: each table valid (a source once,
# its conversions kept in order, no control character), and the files
# generated from it current -- c/src/i18n_*.c, the tables of
# python/maelys_cli.py and tools/maelys-cli-man.
i18n-check:
	python3 scripts/i18n.py

# python/examples/hello.py and its tests, run without writing bytecode so a
# check never dirties the tree. The conformance kit runs against the
# reference product in conformance-check.
python-check:
	PYTHONDONTWRITEBYTECODE=1 python3 -B -W error -m unittest discover -s python/tests

.PHONY: layout-check
layout-check:
	python3 -B scripts/layout-check.py

# Native consumers do not need Node/npm. CI requires both native and Node legs.
NODE ?= node
NPM ?= npm
.PHONY: typescript-build typescript-check typescript-builtins-check typescript-conformance-check typescript-parity-check check-all
typescript-build:
	$(NPM) run build --prefix typescript

typescript-builtins-check: $(EXAMPLE) $(BUILD)/tests/catalog_surface $(BUILD)/tests/default_surface
	python3 -B scripts/typescript-builtins.py --build $(BUILD)

typescript-conformance-check: typescript-build
	@mkdir -p "$(BUILD)"
	@test "$$(git -C "$(AGENT_CLI_SPEC_DIR)" rev-parse HEAD)" = "$$(sed -n 2p dependencies/agent-cli-spec.pin)" || \
		{ echo "typescript-conformance-check: use the pinned agent-cli-spec checkout" >&2; exit 1; }
	@for fixture in "typescript/examples/hello.mjs" "typescript/tests/surface.mjs" "typescript/tests/surface.mjs --default-fixture"; do \
		if LC_ALL=C.UTF-8 PYTHONDONTWRITEBYTECODE=1 python3 "$(AGENT_CLI_SPEC_DIR)/conformance/run.py" $(NODE) $$fixture > $(BUILD)/typescript-conformance.log 2>&1; then \
			tail -1 $(BUILD)/typescript-conformance.log; \
		else grep -E '^(FAIL|conformance:)' $(BUILD)/typescript-conformance.log; exit 1; fi; \
	done

typescript-parity-check: typescript-build $(EXAMPLE) $(BUILD)/tests/default_surface
	python3 -B scripts/typescript-parity-check.py --build $(BUILD)

typescript-check: typescript-builtins-check typescript-build
	python3 -B scripts/sync-typescript-version.py --check
	$(NODE) --test typescript/tests/*.test.mjs
	python3 -B scripts/refusal-issues-check.py $(NODE) typescript/tests/surface.mjs
	$(MAKE) typescript-conformance-check typescript-parity-check
	$(NODE) scripts/typescript-package-check.mjs

check-all: check typescript-check

# The two reference products describe the same declaration in the same
# shape and complete it with the same words: the value members of every
# option and operand of `limits` that both hellos declare, what `__complete`
# returns for the same word lists, and the three completion scripts, must be
# equal, the C one being the reference.
hello-parity-check: $(EXAMPLE)
	python3 scripts/hello-parity-check.py $(EXAMPLE) python/examples/hello.py

# The completion scripts of both reference products, driven in every shell
# that is installed: each offers the words `__complete` returns and falls
# back to files when it returns none. Every bash found is driven, /bin/bash
# included -- macOS keeps 3.2 there, where 0.5.33 and earlier completed
# nothing -- and zsh both sourced and autoloaded from fpath. The kit drives
# every bash too since 2.8.0; the autoloaded zsh, and the word lists with an
# option value, are judged here only. The scripts of a Python program carry
# their candidates, so they are three implementations of __complete: every
# word list of scripts/hello_words.py and of the Python completion surface
# is driven, and the launches of the program are counted.
completion-check: $(EXAMPLE)
	PYTHONDONTWRITEBYTECODE=1 python3 scripts/completion-check.py $(EXAMPLE) python/examples/hello.py python/tests/completion_surface.py

# Every public name of python/maelys_cli.py is documented in docs/python.md.
python-doc-check:
	./scripts/python-doc-check.sh

# ThreadSanitizer on the one test that uses two threads: signal in one while
# wait blocks in the other, which process.h promises and maelys-egress does.
# A flag that is not atomic is a data race there, undefined and reported --
# this gate exists because 0.5.31 shipped one. TSan and ASan cannot share a
# binary, so this is its own build, seconds long. Skipped, with a word, where
# the compiler has no ThreadSanitizer.
TSAN_BUILD := build/tsan
tsan-check:
	@mkdir -p $(TSAN_BUILD)
	@if ! printf 'int main(void){return 0;}' | \
		$(CC) -fsanitize=thread -xc - -o $(TSAN_BUILD)/probe >/dev/null 2>&1; then \
		echo "tsan-check: skipped ($(CC) has no ThreadSanitizer)"; exit 0; \
	fi; \
	$(CC) $(COMMON_CPPFLAGS) $(CPPFLAGS) -std=c11 -O1 -g -fsanitize=thread \
		c/tests/test_process.c $(SOURCES) -o $(TSAN_BUILD)/test_process || exit 1; \
	TSAN_OPTIONS=halt_on_error=1 $(TSAN_BUILD)/test_process || exit 1; \
	$(CC) $(COMMON_CPPFLAGS) $(CPPFLAGS) -std=c11 -O1 -g -fsanitize=thread -pthread \
		c/tests/test_pattern.c $(SOURCES) -o $(TSAN_BUILD)/test_pattern || exit 1; \
	TSAN_OPTIONS=halt_on_error=1 $(TSAN_BUILD)/test_pattern c/tests/patterns.tsv || exit 1; \
	echo "tsan-check: ok"

asan-ubsan:
	$(MAKE) check BUILD=build/asan-ubsan CFLAGS='-O1 -g -fsanitize=address,undefined -fno-omit-frame-pointer' LDFLAGS='-fsanitize=address,undefined'

analyze: $(HELLO_GENERATED)
	@for source in $(SOURCES) $(EXTENSION_SOURCES) $(DISPATCHER_SOURCES) c/examples/hello/main.c; do \
		$(CC) --analyze -Xanalyzer -analyzer-output=text \
			$(COMMON_CPPFLAGS) $(MAELYS_JSON_CFLAGS) $(CPPFLAGS) -I$(BUILD)/generated -std=c11 $$source || exit 1; \
	done

# Proves that the programs conform to agent-cli/v2 as maelys-dev/agent-cli-spec
# writes it, at the commit dependencies/agent-cli-spec.pin names; the kit drives
# each binary from the outside. The checkout lives under
# MAELYS_DEPENDENCIES_DIR, as every pinned dependency.
AGENT_CLI_SPEC_DIR ?= $(MAELYS_DEPENDENCIES_DIR)/agent-cli-spec
# The conformance kit judges the reference products; this judges the
# framework's whole serializable surface against the same pinned schema.
# Part of `check` since 2.5.0 closed the last member it reported; a red run
# means the framework emits a member the pinned contract refuses, and the
# repair is never a change of the describe shape here first.
# The manual page tools/maelys-cli-man renders from a catalog, held to the
# rules of the help; mandoc lints it where it is installed.
man-check: $(DISPATCHER) $(EXAMPLE) $(BUILD)/tests/catalog_surface $(BUILD)/tests/default_surface
	./scripts/man-check.sh $(BUILD)

# A failure envelope that carries extension members, held to the pinned
# schemas/envelope.json.
envelope-schema-check: $(BUILD)/tests/catalog_surface
	python3 scripts/envelope-schema-check.py $(AGENT_CLI_SPEC_DIR) $(BUILD)/tests/catalog_surface refuse

describe-schema-check: $(BUILD)/tests/catalog_surface
	@test -f $(AGENT_CLI_SPEC_DIR)/conformance/validate.py || \
		{ echo "describe-schema-check: no pinned agent-cli-spec at '$(AGENT_CLI_SPEC_DIR)': MAELYS_DEPENDENCIES_DIR must name the root 'maelys-release dependencies . --apply' materialised, or AGENT_CLI_SPEC_DIR its pinned checkout" >&2; exit 1; }
	python3 scripts/describe-schema-check.py $(BUILD)/tests/catalog_surface $(AGENT_CLI_SPEC_DIR)

conformance-check: $(DISPATCHER) $(EXAMPLE) $(BUILD)/tests/catalog_surface $(BUILD)/tests/default_surface
	@test -x $(AGENT_CLI_SPEC_DIR)/conformance/run.py || \
		{ echo "conformance-check: no pinned agent-cli-spec at '$(AGENT_CLI_SPEC_DIR)': MAELYS_DEPENDENCIES_DIR must name the root 'maelys-release dependencies . --apply' materialised, or AGENT_CLI_SPEC_DIR its pinned checkout" >&2; exit 1; }
	@test "$$(git -C "$(AGENT_CLI_SPEC_DIR)" rev-parse HEAD)" = "$$(sed -n 2p dependencies/agent-cli-spec.pin)" || \
		{ echo "conformance-check: $(AGENT_CLI_SPEC_DIR) is not at dependencies/agent-cli-spec.pin" >&2; exit 1; }
	@# The products, and the catalog declaring every macro: a declaration no
	@# product exercises is one the kit never judged (spec 2.5.1, section 10).
	@for program in "$(BUILD)/bin/maelys-hello" "$(BUILD)/bin/maelys" "$$(command -v python3) python/examples/hello.py" "$(BUILD)/tests/catalog_surface" "$$(command -v python3) python/tests/completion_surface.py" "$(BUILD)/tests/default_surface" "$$(command -v python3) python/tests/default_surface.py"; do \
		if MAELYS_COMMANDS_PATH=/nonexistent PYTHONDONTWRITEBYTECODE=1 \
			python3 $(AGENT_CLI_SPEC_DIR)/conformance/run.py $$program > $(BUILD)/conformance.log 2>&1; then \
			tail -1 $(BUILD)/conformance.log; \
		else grep -E '^(FAIL|conformance:)' $(BUILD)/conformance.log; echo "conformance-check: $$program failed" >&2; exit 1; fi; \
	done

# The command alone (Homebrew formula `maelys`): the dispatcher and its
# manifest directory. Its agent texts are embedded, nothing else is needed.
install-dispatcher: $(DISPATCHER)
	install -d $(DESTDIR)$(PREFIX)/bin $(DESTDIR)$(PREFIX)/share/maelys/commands
	install -m 0755 $(DISPATCHER) $(DESTDIR)$(PREFIX)/bin/maelys

# The kit to build a product CLI (Homebrew formula `libmaelys-cli`).
install-sdk: $(LIB) $(EXTENSION_LIB) $(PC) $(EXTENSION_PC)
	install -d $(DESTDIR)$(PREFIX)/lib $(DESTDIR)$(PREFIX)/bin \
		$(DESTDIR)$(PREFIX)/include/maelys/cli \
		$(DESTDIR)$(PREFIX)/lib/pkgconfig \
		$(DESTDIR)$(PREFIX)/share/maelys-cli/agents \
		$(DESTDIR)$(PREFIX)/share/maelys-cli/docs \
		$(DESTDIR)$(PREFIX)/share/maelys-cli/templates
	install -m 0644 $(LIB) $(DESTDIR)$(PREFIX)/lib/libmaelys_cli.a
	install -m 0644 $(EXTENSION_LIB) $(DESTDIR)$(PREFIX)/lib/libmaelys_cli_extension.a
	install -m 0644 $(EXTENSION_PC) $(DESTDIR)$(PREFIX)/lib/pkgconfig/maelys-cli-extension.pc
	install -m 0755 $(EMBED) $(DESTDIR)$(PREFIX)/bin/maelys-cli-embed
	install -m 0755 tools/generate_cli_reference.py $(DESTDIR)$(PREFIX)/bin/maelys-cli-reference
	install -m 0755 tools/maelys-cli-man $(DESTDIR)$(PREFIX)/bin/maelys-cli-man
	install -m 0644 c/include/maelys/cli.h $(DESTDIR)$(PREFIX)/include/maelys/cli.h
	install -m 0644 c/include/maelys/cli/*.h $(DESTDIR)$(PREFIX)/include/maelys/cli/
	install -m 0644 $(PC) $(DESTDIR)$(PREFIX)/lib/pkgconfig/maelys-cli.pc
	install -m 0644 share/agents/*.md $(DESTDIR)$(PREFIX)/share/maelys-cli/agents/
	install -m 0644 share/agents/LICENSE $(DESTDIR)$(PREFIX)/share/maelys-cli/agents/
	install -m 0644 share/templates/* $(DESTDIR)$(PREFIX)/share/maelys-cli/templates/
	install -m 0644 share/LICENSE $(DESTDIR)$(PREFIX)/share/maelys-cli/LICENSE
	install -m 0644 LICENSE LICENSING.md $(DESTDIR)$(PREFIX)/share/maelys-cli/docs/
	install -m 0644 docs/*.md $(DESTDIR)$(PREFIX)/share/maelys-cli/docs/

install: install-dispatcher install-sdk

install-check: all
	./scripts/install-check.sh

# Builds and installs through CMake into a scratch prefix, then configures a
# consumer with find_package(maelys-cli).
cmake-check:
	./scripts/cmake-check.sh

uninstall:
	rm -f $(DESTDIR)$(PREFIX)/lib/libmaelys_cli.a \
		$(DESTDIR)$(PREFIX)/lib/libmaelys_cli_extension.a \
		$(DESTDIR)$(PREFIX)/lib/pkgconfig/maelys-cli-extension.pc \
		$(DESTDIR)$(PREFIX)/bin/maelys \
		$(DESTDIR)$(PREFIX)/bin/maelys-cli-embed \
		$(DESTDIR)$(PREFIX)/bin/maelys-cli-reference \
		$(DESTDIR)$(PREFIX)/bin/maelys-cli-man \
		$(DESTDIR)$(PREFIX)/include/maelys/cli.h \
		$(DESTDIR)$(PREFIX)/lib/pkgconfig/maelys-cli.pc
	rm -rf $(DESTDIR)$(PREFIX)/include/maelys/cli \
		$(DESTDIR)$(PREFIX)/share/maelys-cli

# Install the agent instructions into a consumer project:
#   make agents-install PROJECT=/path/to/project
agents-install: $(DISPATCHER)
	@test -n "$(PROJECT)" || { echo "usage: make agents-install PROJECT=DIR"; exit 64; }
	$(DISPATCHER) agents install "$(PROJECT)" --apply

dist: check
	@mkdir -p dist
	git archive --format=tar --prefix=maelys-cli-$(VERSION)/ HEAD | \
		gzip -n > dist/maelys-cli-$(VERSION).tar.gz

clean:
	rm -rf build
