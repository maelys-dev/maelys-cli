// SPDX-License-Identifier: MPL-2.0
import { spawnSync } from "node:child_process";
import { builtins } from "./builtins.js";
import { completionTemplates } from "./completion-templates.js";
import { descriptor, type Command, type Option, type Result } from "./catalog.js";
import { Failure, formatTemplate, parseValue, refusal, stringify, validateValue, type Json, type Schema } from "./values.js";
import { parse, environmentFormat, leadingGlobals, renderingOptions } from "./parser.js";
import { checkGuide, guideName, type GuideGroup, type UserGuide } from "./guide.js";

// The help is folded as C folds it (c/src/app.c: help_wrap, help_entry_parts, display_width).
const HELP_WIDTH = 80, HELP_LABEL_MAXIMUM = 28;
// A space no line breaks at (C: HELP_TIE): the words of a literal of a user guide stay together, since a reader
// copies it. No text of a catalog holds it: it is a control character, which the validation refuses.
const HELP_TIE = "\x1f";
// The built-in commands open the catalog: help, version, describe, completion and __complete.
const BUILTIN_COUNT = 5;
// One word of an example as a shell reads it back (C: help_shell_words): a word made of the characters no shell
// interprets goes as it is; any other is single-quoted, a quote and a backslash leaving the quotes.
const shellWord = (word: string): string => /^[A-Za-z0-9_@%+=:,./-]+$/.test(word) && !word.startsWith("=") ? word : "'" + [...word].map(c => c === "'" || c === "\\" ? "'\\" + c + "'" : c).join("") + "'";
const ZERO_WIDTH = [[0x0300, 0x036F], [0x1AB0, 0x1AFF], [0x1DC0, 0x1DFF], [0x20D0, 0x20FF], [0xFE00, 0xFE0F], [0xFE20, 0xFE2F], [0x200B, 0x200F], [0x2060, 0x2060], [0xFEFF, 0xFEFF]];
const DOUBLE_WIDTH = [[0x1100, 0x115F], [0x2E80, 0xA4CF], [0xAC00, 0xD7A3], [0xF900, 0xFAFF], [0xFE30, 0xFE4F], [0xFF00, 0xFF60], [0xFFE0, 0xFFE6], [0x1F300, 0x1F64F], [0x1F900, 0x1F9FF], [0x20000, 0x3FFFD]];
// Columns a text takes in a terminal: none for a combining mark or a zero-width character, two for the East
// Asian wide and fullwidth ranges and for emoji, one otherwise.
const displayWidth = (text: string): number => {
  let width = 0;
  for (const character of text) {
    const code = character.codePointAt(0)!;
    if (ZERO_WIDTH.some(([low, high]) => low <= code && code <= high)) continue;
    width += DOUBLE_WIDTH.some(([low, high]) => low <= code && code <= high) ? 2 : 1;
  }
  return width;
};
// `text` folded between words so that no line passes `width`: the first line goes on at `column`, the next
// ones start after `indent` spaces. With `groups`, a space inside [...] is no place to break, which keeps an
// option and its value together in a usage. A word longer than a line stands alone on it.
const fold = (text: string, column: number, indent: number, width: number, groups = false): string => {
  const words: string[] = [];
  let word = "", depth = 0;
  for (const character of text) {
    if (character === " " && !(groups && depth > 0)) { if (word) words.push(word); word = ""; continue; }
    if (character === "[") depth++; else if (character === "]" && depth > 0) depth--;
    word += character;
  }
  if (word) words.push(word);
  let out = "", at = column;
  words.forEach((piece, index) => {
    const wide = displayWidth(piece);
    if (index && at + 1 + wide > width && at > indent) { out += "\n" + " ".repeat(indent); at = indent; }
    else if (index) { out += " "; at++; }
    out += piece.replaceAll(HELP_TIE, " "); at += wide;
  });
  return out;
};
import { fileFailure } from "./files.js";
import { pagerArguments } from "./terminal.js";
import { frameworkTranslations } from "./translations.js";
const safe = (text: string) => text.replace(/[\x00-\x08\x0b-\x1f\x7f]/g, "?");
// The synopsis help shows, one rule over the usage describe gives (C:
// maelys_cli_command_help_synopsis_alloc; spec, section 10): in each
// alternative a " | " separates, every optional option, a bracketed group that
// starts with "--" and a name, leaves the line, and one "[options]" stands for
// them in the alternative that lost any: before the separator "--" or
// "[-- ...]" when the alternative has one, since no word after it is an
// option, at its end otherwise. A command whose usage names none of its
// optional options gets "[options]" in its last alternative, by the same
// placement.
function helpSynopsis(usage: string, optional: boolean): string {
  const isOption = (unit: string) => unit.length > 3 && unit.startsWith("[--") && unit[3] !== " " && unit[3] !== "]";
  const opensOperands = (unit: string) => unit === "--" || (unit.length > 3 && unit.startsWith("[--") && (unit[3] === " " || unit[3] === "]"));
  const parsed = usage.split(" | ").map(alternative => {
    const units: string[] = [];
    let unit = "", depth = 0;
    for (const char of alternative + " ") {
      if (char === " " && depth === 0) { if (unit) units.push(unit); unit = ""; continue; }
      if (char === "[") depth++;
      else if (char === "]" && depth > 0) depth--;
      unit += char;
    }
    return units;
  });
  const droppedAny = parsed.some(units => units.some(isOption));
  return parsed.map((units, index) => {
    const kept = units.filter(unit => !isOption(unit));
    if (kept.length !== units.length || (index === parsed.length - 1 && optional && !droppedAny)) {
      const at = kept.findIndex(opensOperands);
      kept.splice(at < 0 ? kept.length : at, 0, "[options]");
    }
    return kept.join(" ");
  }).join(" | ");
}
function checkedFailure(failure: Failure): Failure {
  try {
    if (typeof failure.code !== "string" || !/^[A-Z][A-Z0-9_]*$(?![\s\S])/.test(failure.code) || typeof failure.message !== "string" || typeof failure.hint !== "string") throw new Error();
    if (failure.issues !== undefined && (!Array.isArray(failure.issues) || failure.issues.length > 64 || failure.issues.some(i => !i || typeof i !== "object" || Array.isArray(i) || typeof i.code !== "string" || typeof i.message !== "string" || Object.keys(i).some(k => !["code", "message", "path"].includes(k)) || i.path !== undefined && typeof i.path !== "string" && (!Array.isArray(i.path) || i.path.some(p => typeof p !== "string" && (typeof p !== "number" || !Number.isSafeInteger(p))))))) throw new Error();
    if (failure.extensions !== undefined && (!failure.extensions || typeof failure.extensions !== "object" || Array.isArray(failure.extensions) || Object.keys(failure.extensions).length > 64 || Object.keys(failure.extensions).some(k => !/^x-[a-z0-9-]+$(?![\s\S])/.test(k)))) throw new Error();
    stringify({ issues: failure.issues, extensions: failure.extensions });
    if (failure.template !== undefined && (typeof failure.template !== "string" || !Array.isArray(failure.templateArguments) || formatTemplate(failure.template, failure.templateArguments) !== failure.message)) throw new Error();
    return failure;
  } catch { return new Failure("UNEXPECTED", "The handler returned an invalid failure."); }
}
export const terminalColor = (mode: string, tty = Boolean(process.stdout.isTTY)): boolean => {
  if (mode === "never") return false;
  if (mode === "always" || process.env.CLICOLOR_FORCE && process.env.CLICOLOR_FORCE !== "0") return true;
  return !process.env.NO_COLOR && Boolean(process.env.TERM) && process.env.TERM !== "dumb" && tty;
};
const cell = (value: Json): string => typeof value === "string" ? value.replace(/[\\\x00-\x1f\x7f]/g, c => ({ "\\": "\\\\", "\n": "\\n", "\r": "\\r", "\t": "\\t" })[c] ?? "\\u" + c.charCodeAt(0).toString(16).padStart(4, "0")) : stringify(value);
export function recordText(records: Json[]): string {
  const objects = records.filter(v => v && !Array.isArray(v) && typeof v === "object") as Record<string, Json>[];
  const keys = [...new Set(objects.flatMap(v => Object.keys(v)))].sort((a, b) => {
    const left = [...a].map(c => c.codePointAt(0)!), right = [...b].map(c => c.codePointAt(0)!);
    for (let i = 0; i < Math.min(left.length, right.length); i++) if (left[i] !== right[i]) return left[i] - right[i];
    return left.length - right.length;
  });
  return objects.map(row => keys.map(key => Object.hasOwn(row, key) ? cell(row[key]) : "").join("\t") + "\n").join("");
}
export function fieldText(value: Json): string {
  if (Array.isArray(value)) return value.length && value.every(v => v && typeof v === "object" && !Array.isArray(v)) ? recordText(value) : value.map(v => cell(v) + "\n").join("");
  if (value && typeof value === "object") return recordText([value]);
  return cell(value) + "\n";
}
export class Invocation {
  operands: Json[] = [];
  rawOperands: string[] = [];
  readonly options = new Map<string, Json>();
  format = "text"; compact = false; nonInteractive = false; verbose = false;
  color = "auto"; pager = "auto"; progress = "auto"; field?: string; lang?: string;
  expectChecked = false;
  private progressShown = false;
  constructor(public readonly program: Program, public command: Command) {}
  option(name: string, fallback: Json = null): Json {
    if (this.options.has(name)) return this.options.get(name)!;
    const definition = this.command.input.options.find(o => o.long === name);
    return definition?.argument && definition.default !== undefined ? parseValue(definition.argument, definition.default, "Option " + name, this.command.usage) : fallback;
  }
  flag(name: string): boolean { return Boolean(this.options.get(name)); }
  get apply(): boolean { return this.flag("--apply"); }
  get colorStdout(): boolean { return terminalColor(this.color); }
  get colorStderr(): boolean { return terminalColor(this.color, Boolean(process.stderr.isTTY)); }
  get progressWanted(): boolean { return this.format === "text" && this.progress !== "never" && (this.progress === "always" || Boolean(process.stderr.isTTY)); }
  detail(text: string): void { if (this.verbose && this.format === "text") { this.progressDone(); process.stderr.write(this.program.program + ": " + safe(text) + "\n"); } }
  showProgress(text: string): void {
    if (!this.progressWanted) return;
    if (process.stderr.isTTY) { process.stderr.write("\r" + safe(text) + "\x1b[K"); this.progressShown = true; }
    else process.stderr.write(safe(text) + "\n");
  }
  progressDone(): void { if (this.progressShown) { process.stderr.write("\r\x1b[K"); this.progressShown = false; } }
  expect(fingerprint: string): void {
    this.expectChecked = true;
    const expected = this.options.get("--expect");
    if (expected !== undefined && expected !== fingerprint) throw new Failure("PRECONDITION_FAILED", "The plan --expect names is no longer the one '" + this.command.id + "' would apply: the action or the state it touches has changed. Nothing was written.", "Plan again without --apply, review the new plan, then apply it with its fingerprint.");
  }
}
export type ProgramOptions = {
  guide?: string; defaultCommand?: string; canonicalLanguage?: string;
  // How the program is used, for the people who use it (docs/user-guide.md): the object the catalog form of
  // describe carries as x-maelys-guide, without its version. `guide` above stays the line under the name.
  userGuide?: UserGuide;
  // Text appended to the general help, for agents and for what a product adds to that screen (C:
  // maelys_cli_app_t.agent_guidance). Each of its lines is a paragraph, wrapped at that line's own indentation;
  // a blank line stays a blank line. The manual page writes it under NOTES, from x-maelys-guidance.
  agentGuidance?: string;
  translations?: Record<string, Record<string, string>>;
  text?: Record<string, (data: Json) => string>;
};
export class Program {
  readonly catalog: Command[];
  readonly globalOptions: Option[] = structuredClone(builtins.globalOptions) as unknown as Option[];
  readonly defaultCommand?: string;
  readonly userGuide?: UserGuide;
  readonly canonicalLanguage: string;
  resolvedCommand = "unknown";
  pendingFamily?: string[];
  private humanLanguage: string;
  constructor(public readonly program: string, public readonly product: string, public readonly version: string,
    commands: Command[], public readonly options: ProgramOptions = {}) {
    if (!/^[A-Za-z0-9][A-Za-z0-9._-]*$(?![\s\S])/.test(program)) throw new TypeError("Program must be a safe executable name.");
    this.canonicalLanguage = options.canonicalLanguage ?? "en";
    const lang = this.globalOptions.find(o => o.long === "--lang")!.argument!;
    parseValue(lang, this.canonicalLanguage, "Canonical language", "");
    for (const [tag, table] of Object.entries(options.translations ?? {})) {
      parseValue(lang, tag, "Translation language", "");
      if (!table || typeof table !== "object" || Object.values(table).some(v => typeof v !== "string" || /[\x00-\x08\x0b-\x1f\x7f]/.test(v))) throw new TypeError("Invalid translation table.");
    }
    if (options.agentGuidance !== undefined && (typeof options.agentGuidance !== "string" || /[\x00-\x09\x0b-\x1f\x7f]/.test(options.agentGuidance))) throw new TypeError("Catalog agent guidance is lines of text, without a control character.");
    this.humanLanguage = this.canonicalLanguage;
    this.catalog = (structuredClone(builtins.commands) as unknown as Command[]).map(command => ({ ...command, handler: i => this.builtin(command.id, i) }));
    for (const command of commands) {
      if (!/^[a-z][a-z0-9-]*(\.[a-z0-9][a-z0-9-]*)*$(?![\s\S])/.test(command.id) || command.id === "unknown" || typeof command.handler !== "function") throw new TypeError("Invalid command declaration.");
      for (const value of [...command.input.operands, ...command.input.options.flatMap(o => o.argument ? [o.argument] : [])]) validateValue(value);
      for (const opt of command.input.options) {
        if (opt.hidden && opt.required) throw new TypeError("A hidden option cannot be required.");
        if (opt.default !== undefined && opt.argument) parseValue(opt.argument, opt.default, opt.long, command.usage);
        for (const other of [...opt.requires, ...opt.conflictsWith]) if (other === opt.long || !command.input.options.some(o => o.long === other) && !command.input.operands.some(o => o.name === other)) throw new TypeError("Invalid option reference.");
      }
      if (["preview", "apply", "commit"].includes(String(command.effect))) throw new TypeError("Write phases require a transaction.");
      if (command.input.passthrough && !command.external || command.external && (command.effect !== "execute" || command.protocol)) throw new TypeError("Invalid delegate declaration.");
      if (command.input.options.some(o => o.long === "--apply") && typeof command.effect !== "object") throw new TypeError("--apply is reserved for transactions.");
      if (this.catalog.some(c => c.id === command.id || c.pattern.join(" ") === command.pattern.join(" "))) throw new TypeError("Duplicate command identifier or pattern.");
      if (command.input.options.some(o => this.globalOptions.some(g => g.long === o.long))) throw new TypeError("A command cannot shadow a global option.");
      const freeze = <T>(value: T): T => {
        if (value && typeof value === "object") { for (const child of Object.values(value)) freeze(child); Object.freeze(value); }
        return value;
      };
      const snapshot = structuredClone(descriptor(command)) as unknown as Command;
      this.catalog.push(freeze({ ...snapshot, handler: command.handler, ...(command.unavailableCode ? { unavailableCode: command.unavailableCode } : {}) }));
    }
    this.defaultCommand = options.defaultCommand;
    if (this.defaultCommand !== undefined) {
      const target = this.catalog.find(c => c.id === this.defaultCommand);
      if (!target || this.catalog.indexOf(target) < 5 || !target.available || target.hidden || target.external || target.effect === "execute") throw new TypeError("Invalid default command.");
    }
    // A key names an example for a user guide: a name, once in the command.
    for (const command of commands) {
      const keys = (command.examples ?? []).flatMap(e => e["x-maelys-key"] !== undefined ? [e["x-maelys-key"]] : []);
      for (const key of keys) {
        if (!guideName(key)) throw new TypeError("Catalog command '" + command.id + "' has an example whose key '" + key + "' is not [a-z][a-z0-9-]*.");
        if (keys.indexOf(key) !== keys.lastIndexOf(key)) throw new TypeError("Catalog command '" + command.id + "' has two examples with the key '" + key + "'.");
      }
    }
    for (const command of commands) for (const example of command.examples ?? []) {
      this.pendingFamily = undefined;
      const invocation = parse(this, example.words, true);
      if (invocation.command.id !== command.id) throw new TypeError("Example does not invoke its declared command.");
    }
    // The guide last of all: it names commands, examples and options the catalog must already declare well.
    if (options.userGuide !== undefined) this.userGuide = checkGuide(options.userGuide, this.catalog, options.translations ?? {});
  }
  parse(argv: string[]): Invocation { this.pendingFamily = undefined; return parse(this, argv); }
  commandById(id: string): Command {
    const found = this.catalog.find(c => c.id === id);
    if (!found) throw new Failure("INVALID_COMMAND", "Unknown command identifier '" + id + "'.", "Run describe --summary to list the command identifiers.");
    return found;
  }
  resolve(words: string[]): [Command | undefined, number] {
    let found: Command | undefined;
    for (const command of this.catalog) if (command.pattern.every((word, i) => words[i] === word) && (!found || command.pattern.length > found.pattern.length)) found = command;
    return [found, found?.pattern.length ?? 0];
  }
  family(prefix?: string, words?: string[]): Command[] {
    return this.catalog.filter(c => !c.hidden && (prefix ? c.id.startsWith(prefix + ".") : words ? words.length < c.pattern.length && words.every((w, i) => c.pattern[i] === w) : true));
  }
  private language(option?: string): void {
    let requested = option || process.env.MAELYS_CLI_LANG;
    if (!requested) {
      const locale = process.env.LC_ALL || process.env.LC_MESSAGES || process.env.LANG || "";
      requested = /^(C|POSIX)(\.|$)/i.test(locale) ? this.canonicalLanguage : locale.split(/[.@]/)[0].replace(/_/g, "-");
    }
    const available = [this.canonicalLanguage, ...Object.keys(this.options.translations ?? {})];
    let tag = requested?.toLowerCase() ?? "";
    while (tag) {
      const match = available.find(l => l.toLowerCase() === tag);
      if (match) { this.humanLanguage = match; return; }
      tag = tag.includes("-") ? tag.slice(0, tag.lastIndexOf("-")) : "";
    }
    this.humanLanguage = this.canonicalLanguage;
  }
  private tr(text: string): string { return this.options.translations?.[this.humanLanguage]?.[text] ?? frameworkTranslations[this.humanLanguage.toLowerCase()]?.[text] ?? text; }
  // The help, laid out as C and Python lay it out (c/src/app.c: catalog_help_text, command_help_text and the
  // help of a family): the same sections in the same order, folded at 80 columns as C folds what goes into
  // data.text, which is this text whatever the format.
  private help(commands: Command[], target?: Command, family?: string): string {
    const width = HELP_WIDTH, tr = (text: string) => this.tr(text);
    const trf = (template: string, ...values: string[]) => formatTemplate(this.tr(template), values);
    // A list: each label in the column of the widest that fits it, its text beside it, or below a wider one.
    // `margin` moves the whole entry to the right: an option under the title of its group stands two columns
    // further than one under OPTIONS (C: help_entry_parts_at).
    const columnOf = (labels: string[]) => Math.max(0, ...labels.map(label => displayWidth(label)).filter(wide => wide <= HELP_LABEL_MAXIMUM));
    const entries = (rows: [string, string][], column = columnOf(rows.map(([label]) => label)), groups = false, margin = 0): string[] =>
      rows.map(([label, text]) => {
        const wide = displayWidth(label), head = " ".repeat(2 + margin) + (wide <= column || 2 + margin + wide <= width ? label : fold(label, 2 + margin, 8 + margin, width, groups));
        return wide <= column ? head + " ".repeat(column - wide + 2) + fold(text, column + 4 + margin, column + 4 + margin, width) : head + "\n" + " ".repeat(6 + margin) + fold(text, 6 + margin, 6 + margin, width);
      });
    const paragraph = (text: string, groups = false) => "  " + fold(text, 2, groups ? 6 : 2, width, groups);
    const usageOf = (c: Command) => helpSynopsis(c.usage, c.input.options.some(o => !o.required && !o.hidden));
    // An option that names no value spells its choices in its label; one that names it says them in a sentence.
    const choices = (o: Option) => o.argument?.type === "choice" && o.argument.choices?.length ? o.argument.choices : undefined;
    const label = (o: Option) => o.long + (o.argument ? " " + (o.argument.name === "VALUE" && choices(o) ? choices(o)!.join("|") : o.argument.name) : "") + (o.repeatable ? " " + tr("(repeatable)") : "");
    // Then its default, whether it is required, and what it requires or conflicts with: an option with its dashes,
    // an operand as the usage writes it (C: option_text).
    const named = (template: string, name: string) => name.startsWith("--") ? trf(template.replace("%s", "--%s"), name.slice(2)) : trf(template, name);
    const text = (o: Option) => [tr(o.summary),
      ...(o.argument?.name !== "VALUE" && choices(o) ? [trf("One of: %s.", choices(o)!.join(", "))] : []),
      ...(o.default !== undefined ? [trf("Default: %s.", o.default)] : []),
      ...(o.required ? [tr("Required.")] : []),
      ...o.requires.map(name => named("Requires %s.", name)),
      ...o.conflictsWith.map(name => named("Conflicts with %s.", name))].join(" ");
    const options = (list: Option[]) => entries(list.filter(o => !o.hidden).map(o => [label(o), text(o)]));
    // The options of a command by the groups its guide gives them: each under its title and in the order the group
    // names them, then those in no group, in the order the command declares them. One column for all.
    const grouped = (list: Option[], groups: GuideGroup[]): string[] => {
      const column = columnOf(list.filter(o => !o.hidden).map(label)), held = new Set(groups.flatMap(group => group.options));
      const rows = (some: Option[]) => entries(some.map(o => [label(o), text(o)]), column, false, 2);
      const others = list.filter(o => !o.hidden && !held.has(o.long));
      return [...groups.flatMap(group => ["  " + tr(group.title), ...rows(group.options.map(name => list.find(o => o.long === name)!))]),
        ...(others.length ? ["  " + tr("Other options"), ...rows(others)] : [])];
    };
    // A prose text of the guide as a terminal shows it: in the language of the rendering, its marks taken away
    // and what a backslash kept left as it is. The spaces of a literal are tied (C: guide_shown).
    const shown = (prose: string): string => {
      const source = tr(prose);
      let out = "";
      for (let at = 0; at < source.length;) {
        const character = source[at];
        if (character === "\\" && at + 1 < source.length) { out += source[at + 1]; at += 2; continue; }
        if ("`<*".includes(character)) {
          const close = character === "<" ? ">" : character;
          let end = at + 1;
          while (end < source.length && source[end] !== close) end += source[end] === "\\" && end + 1 < source.length ? 2 : 1;
          if (end < source.length) {
            for (let position = at + 1; position < end; position++) {
              if (source[position] === "\\" && position + 1 < end) position++;
              out += character === "`" && source[position] === " " ? HELP_TIE : source[position];
            }
            at = end + 1; continue;
          }
        }
        out += character; at++;
      }
      return out;
    };
    const guideWrap = (prose: string, column: number) => fold(shown(prose), column, column, width);
    if (target) return this.commandHelp(target, { width, tr, trf, entries, paragraph, usageOf, options, grouped, guideWrap });
    if (family !== undefined) {
      // The help of a family: each of its commands with its usage, the purpose below.
      return [trf("%s - commands", this.program + " " + family), "", tr("COMMANDS"),
        ...entries(commands.map(c => [usageOf(c), tr(c.purpose) + (c.available ? "" : " " + tr("(unavailable in this build)"))]), 0, true),
        "", fold(trf("Run '%s help COMMAND_ID' or '%s COMMAND --help' for the operands and options of one command.", this.program, this.program), 0, 0, width)].join("\n") + "\n";
    }
    // The general help, a screen for a human: what the program is, how a line is written, the product's
    // commands by their pattern and purpose. What every program has is named in a line; a command this build
    // cannot run is named at the end, never mixed with the rest.
    const out = [fold(this.program + " " + this.version + " - " + tr(this.options.guide ?? this.product), 0, 0, width)];
    // With a user guide, what the program is for and the shortest way to a first result come first (C:
    // catalog_help_text): the paragraph that stands alone, then the steps, each with its line to copy or its
    // literal and what the reader sees when it worked.
    const guide = this.userGuide;
    if (guide?.description?.length) out.push("", guideWrap(guide.description[0], 0));
    if (guide?.start?.length) {
      out.push("", tr("GETTING STARTED"));
      guide.start.forEach((step, index) => {
        const number = "  " + (index + 1) + ". ", column = number.length;
        out.push(number + guideWrap(step.text, column));
        if (step.example !== undefined) {
          const [identifier, key] = step.example.split("#"), command = this.commandById(identifier);
          out.push(" ".repeat(column + 2) + this.program + " " + command.examples!.find(e => e["x-maelys-key"] === key)!.words.map(shellWord).join(" "));
          if (!command.available) out.push(" ".repeat(column) + fold(trf("Not available in this build: %s", tr(command.unavailableReason ?? "")), column, column, width));
        } else if (step.literal) {
          // The lines of a literal, as written and never wrapped: the path of a file on a line of its own, its
          // content two columns further.
          const lines = step.literal.text.split("\n"), indent = column + 2 + (step.literal.role === "file" ? 2 : 0);
          if (lines.at(-1) === "") lines.pop();
          if (step.literal.role === "file") out.push(" ".repeat(column + 2) + step.literal.title);
          out.push(...lines.map(line => line ? " ".repeat(indent) + line : ""));
        }
        if (step.result !== undefined) out.push(" ".repeat(column) + guideWrap(step.result, column));
      });
    }
    out.push("", tr("USAGE"), "  " + this.program + " COMMAND [OPERANDS] [options]",
      ...entries([[this.program + " help COMMAND", tr("one command, its options and examples")], [this.program + " help FAMILY", tr("the commands of one family")]], displayWidth(this.program + " help COMMAND")));
    if (this.defaultCommand !== undefined) {
      const pattern = this.commandById(this.defaultCommand).pattern.join(" ");
      out.push("", paragraph(trf("%s [options] runs '%s', as %s %s [options] does: the options in front are its, unless --help or --version comes first or after global options only.", this.program, pattern, this.program, pattern)));
    }
    const visible = this.catalog.map((c, index) => ({ c, own: index >= BUILTIN_COUNT })).filter(({ c }) => !c.hidden);
    const names = (lead: string, list: Command[], tail = "") => paragraph([lead, ...list.map((c, index) => c.pattern.join(" ").replaceAll(" ", "\u00a0") + (index + 1 < list.length ? "," : ".")), ...(tail ? [tail] : [])].join(" ")).replaceAll("\u00a0", " ");
    const builtIn = visible.filter(({ own }) => !own).map(({ c }) => c), unavailable = visible.filter(({ c, own }) => own && !c.available).map(({ c }) => c);
    out.push("", tr("COMMANDS"), ...entries(visible.filter(({ c, own }) => own && c.available).map(({ c }) => [c.pattern.join(" "), tr(c.purpose)])));
    if (builtIn.length || unavailable.length) out.push("");
    if (builtIn.length) out.push(names(tr("Also:"), builtIn));
    if (unavailable.length) out.push(names(tr("Not available in this build:"), unavailable, trf("'%s help COMMAND' says why.", this.program)));
    // The options every command takes, whole: a human reads them here and nowhere else.
    out.push("", tr("GLOBAL OPTIONS"), ...options(this.globalOptions), "", tr("AGENTS"),
      paragraph(trf("Run '%s describe --summary --format json' first, and build every line from its input, never from this text.", this.program)));
    // The product's own sections close the screen (C: catalog_help_text): each line a paragraph wrapped at its own
    // indentation, one the width cannot hold not being kept.
    if (this.options.agentGuidance) {
      const lines = tr(this.options.agentGuidance).split("\n");
      if (lines.at(-1) === "") lines.pop();
      out.push("", ...lines.map(line => {
        const text = line.replace(/^ +/, ""), indent = line.length - text.length, margin = indent < Math.floor(width / 2) ? indent : 0;
        return text ? " ".repeat(margin) + fold(text, margin, margin, width) : "";
      }));
    }
    return out.join("\n") + "\n";
  }
  // The help of one command: its usage, what it is for and what it changes, its examples, then its operands
  // and options, and one sentence for the global options (C: command_help_text).
  private commandHelp(target: Command, kit: { width: number; tr: (text: string) => string; trf: (template: string, ...values: string[]) => string; entries: (rows: [string, string][], column?: number, groups?: boolean) => string[]; paragraph: (text: string, groups?: boolean) => string; usageOf: (c: Command) => string; options: (list: Option[]) => string[]; grouped: (list: Option[], groups: GuideGroup[]) => string[]; guideWrap: (prose: string, column: number) => string }): string {
    const { width, tr, trf, entries, paragraph, usageOf, options, grouped, guideWrap } = kit;
    // What the user guide adds to this command: how it is used, and its options by task.
    const notes = this.userGuide?.commands?.find(entry => entry.command === target.id);
    // What a command does that changes what its reader types: a transaction plans until --apply, an execute
    // command acts at once, a stream and a delegate own their output. A read says nothing.
    const effect = target.external ? tr("The rest of the line goes to another program, word for word.")
      : typeof target.effect === "object" ? tr(target.effect.apply === "commit" ? "It shows a plan; --apply commits it." : "It shows a plan; --apply applies it.")
      : target.effect === "execute" ? tr("It acts at once, without a plan.")
      : target.effect === "stream" && target.protocol ? trf("Its output is the %s protocol: --format and the other rendering options do not apply.", target.protocol)
      : target.effect === "stream" ? tr("Its output is its own: --format and the other rendering options do not apply.") : undefined;
    const out = [tr("USAGE"), paragraph(this.program + " " + usageOf(target), true), "", fold(tr(target.purpose) + (effect ? " " + effect : ""), 0, 0, width)];
    for (const prose of notes?.usage ?? []) out.push("", guideWrap(prose, 0));
    if (!target.available) out.push("", tr("UNAVAILABLE IN THIS BUILD"), paragraph(tr(target.unavailableReason ?? "")));
    // A line to copy stays one line whatever the width, spelled for a shell; the sentence below it folds.
    if (target.examples?.length) out.push("", tr("EXAMPLES"), ...target.examples.flatMap(e => ["  " + this.program + " " + e.words.map(shellWord).join(" "), " ".repeat(6) + fold(tr(e.summary), 6, 6, width)]));
    if (this.defaultCommand === target.id) out.push("", tr("DEFAULT COMMAND"),
      paragraph(tr("A line that names no command runs this one: an empty line, or one that starts with an option, unless --help or --version comes first or after global options only. Its operands come after --:")),
      "  " + this.program + " [options] [-- OPERANDS]", "  " + this.program + " " + target.pattern.join(" ") + " [options] [-- OPERANDS]");
    if (target.input.operands.length) out.push("", tr("OPERANDS"), ...entries(target.input.operands.map(o => [o.name,
      tr(o.summary) + (o.type === "choice" && o.choices?.length ? " " + trf("One of: %s.", o.choices.join(", ")) : "") + (o.required ? "" : " " + tr("Optional."))])));
    if (target.input.options.some(o => !o.hidden)) out.push("", tr("OPTIONS"), ...(notes?.groups?.length ? grouped(target.input.options, notes.groups) : options(target.input.options)));
    // A stream owns stdout: its help names the global options it takes and the six it refuses. A delegate
    // reads none: every word after its pattern is the other program's, --help included.
    out.push("", tr("GLOBAL OPTIONS"), paragraph(target.external
      ? trf("None is read: every word after '%s' goes to the other program, --help and --format included.", this.program + " " + target.pattern.join(" "))
      : target.outputMode === "protocol-stream"
        ? trf("Run '%s --help' for --non-interactive, --color, --progress, --verbose and --lang. A stream owns stdout: --format, --json, --compact, --pretty, --pager and --field are refused.", this.program)
        : trf("Run '%s --help' for --format, --json, --compact, --non-interactive, --color and the others.", this.program)));
    return out.join("\n") + "\n";
  }
  private builtin(id: string, invocation: Invocation): Result {
    if (id === "version") return { data: { product: this.product, program: this.program, version: this.version, contract: "agent-cli/v2", cliApi: 1, framework: "maelys_cli typescript", lang: this.canonicalLanguage } };
    if (id === "describe") {
      const summary = invocation.flag("--summary"), prefix = invocation.option("--prefix"), operand = invocation.operands[0];
      let commands = this.catalog;
      const data: Schema = { schemaVersion: 1, program: this.program, product: this.product, version: this.version, contract: "agent-cli/v2", cliApi: 1, framework: "maelys_cli typescript", ...(this.defaultCommand !== undefined ? { defaultCommand: this.defaultCommand } : {}) };
      if (typeof prefix === "string") {
        commands = this.catalog.filter(c => c.id === prefix || c.id.startsWith(prefix + "."));
        if (!commands.length) throw new Failure("INVALID_COMMAND", "No command in namespace: " + prefix + ".", "Run describe --summary --format json and select a returned command identifier.");
        data.filter = { kind: "command-prefix", value: prefix };
      } else if (operand !== undefined) commands = [this.commandById(String(operand))];
      data.kind = operand !== undefined ? "command" : summary ? "summary" : "catalog";
      data.commands = commands.map(c => descriptor(c, summary && operand === undefined));
      if (data.kind === "catalog") { data.globalOptions = this.globalOptions; data.invariants = builtins.invariants; data.output = builtins.output; data["x-maelys-summary"] = this.options.guide ?? this.product;
        // The guidance, prose and never a source of command lines; and the product's languages, for a manual page
        // in each: its tables as it declares them, under a version of their own (C: describe_translations).
        if (this.options.agentGuidance) data["x-maelys-guidance"] = this.options.agentGuidance;
        if (Object.keys(this.options.translations ?? {}).length || this.canonicalLanguage !== "en") data["x-maelys-translations"] = { version: 1, canonical: this.canonicalLanguage, languages: this.options.translations ?? {} };
        if (this.userGuide) data["x-maelys-guide"] = { version: 1, ...this.userGuide } as unknown as Schema; }
      return { data: data as Json };
    }
    if (id === "help") {
      let target: Command | undefined, commands = this.catalog.filter(c => !c.hidden), name: string | undefined;
      if (this.pendingFamily) { commands = this.family(undefined, this.pendingFamily); name = this.pendingFamily.join(" "); }
      else if (invocation.operands.length) {
        const query = String(invocation.operands[0]);
        target = this.catalog.find(c => c.id === query); commands = target ? [target] : this.family(query);
        if (!commands.length) throw new Failure("INVALID_COMMAND", "Unknown command identifier or family: " + query + ".", "Run 'help' without operands to list the commands and their families.");
        if (!target) name = query;
      }
      return { data: { text: this.help(commands, target, name), commands: commands.map(c => c.id) } };
    }
    if (id === "completion") {
      const shell = String(invocation.operands[0]) as keyof typeof completionTemplates;
      const script = completionTemplates[shell].replaceAll("__FUNCTION_PROGRAM__", this.program.replace(/[^A-Za-z0-9]/g, "_")).replaceAll("__PROGRAM__", this.program);
      return { data: { shell, script } };
    }
    const words = this.complete(invocation.rawOperands);
    return { data: { count: words.length, records: words.map(word => ({ word })) } };
  }
  complete(words: string[]): string[] {
    const current = words.at(-1) ?? "", previous = words.slice(0, -1);
    const shown = this.catalog.filter(c => !c.hidden && c.available);
    let [command, consumed] = this.resolve(previous);
    if (command && (command.hidden || !command.available)) command = undefined;
    if (!command && this.defaultCommand && previous.length && previous[0].startsWith("-") && !["--help", "--version"].includes(previous[0])) { command = this.commandById(this.defaultCommand); consumed = 0; }
    let candidates: string[] = [];
    // The global options offered on a command: for a stream the ones it takes, without the rendering options it refuses.
    const shared = (c: Command) => c.outputMode === "protocol-stream" ? this.globalOptions.filter(o => !renderingOptions.includes(o.long)) : this.globalOptions;
    const valueCandidates = (value: Option["argument"]) => value?.type === "choice" ? value.choices ?? [] : value?.type === "digest" ? (value.algorithms ?? []).map(a => a + ":") : [];
    if (!command) {
      candidates = shown.filter(c => c.pattern.length > previous.length && previous.every((word, i) => c.pattern[i] === word)).map(c => c.pattern[previous.length]);
      if (this.defaultCommand && !previous.length && current.startsWith("-")) candidates.push(...[...this.commandById(this.defaultCommand).input.options, ...shared(this.commandById(this.defaultCommand))].filter(o => !o.hidden).map(o => o.long));
    } else if (!command.external) {
      const after = previous.slice(consumed), options = [...command.input.options, ...this.globalOptions];
      const expecting = after.at(-1)?.startsWith("--") && !after.at(-1)?.includes("=") ? options.find(o => o.long === after.at(-1) && o.argument) : undefined;
      if (expecting) candidates = valueCandidates(expecting.argument);
      else if (current.startsWith("--") && current.includes("=")) {
        const name = current.split("=")[0], option = command.input.options.find(o => o.long === name && !o.hidden && o.argument?.type === "choice");
        candidates = valueCandidates(option?.argument).map(c => name + "=" + c);
      } else if (current.startsWith("--")) {
        const given = new Set(after.filter(w => w.startsWith("--")).map(w => w.split("=")[0]));
        candidates = [...command.input.options, ...shared(command)].filter(o => !o.hidden && (o.repeatable || !given.has(o.long))).map(o => o.long);
      } else if (["help", "describe"].includes(command.id) && !after.length) candidates = shown.map(c => c.id);
      else if (command.input.operands.length) {
        let position = 0;
        for (let i = 0; i < after.length; i++) {
          if (after[i] === "--") { position += after.length - i - 1; break; }
          if (after[i].startsWith("--")) { if (options.find(o => o.long === after[i] && o.argument)) i++; } else position++;
        }
        const operands = command.input.operands, spec = position < operands.length ? operands[position] : operands.at(-1)?.variadic ? operands.at(-1) : undefined;
        candidates = valueCandidates(spec);
      }
    }
    // A callable parent does not hide longer patterns in the same family.
    // Keep operand choices first and deduplicate them with the child words.
    if (command && !command.external) candidates = [...candidates, ...shown.filter(c =>
      c.pattern.length > previous.length && previous.every((word, i) => c.pattern[i] === word))
      .map(c => c.pattern[previous.length])];
    // At the root, before any word but global options, none included, the line is still the program's: a word
    // that starts with a dash may be --version, as the line would read it (agent-cli/v2 2.22.0, section 6).
    const leading = current.startsWith("-") && leadingGlobals(this, previous) === previous.length ? ["--version"] : [];
    return [...new Set([...leading, ...candidates])].filter(c => c.startsWith(current));
  }
  private envelope(command: string, ok: boolean, exitCode: number, value: Json, compact: boolean): string { return stringify({ schemaVersion: 2, contract: "agent-cli/v2", command, ok, exitCode, [ok ? "data" : "error"]: value }, compact) + "\n"; }
  private page(text: string, invocation: Invocation): void {
    if (invocation.format === "text" && process.stdout.isTTY && invocation.pager !== "never" && !invocation.nonInteractive) {
      const args = pagerArguments(process.env.PAGER);
      if (args) {
        // The sole user-selected pager exception, as in the Python runtime.
        // No shell is started and quoted words are not expanded.
        const reply = spawnSync(args[0], args.slice(1), { input: text, stdio: ["pipe", "inherit", "inherit"],
          env: process.env.PAGER === undefined ? { ...process.env, LESS: process.env.LESS ?? "FRX" } : process.env });
        if (!reply.error) return;
      }
    }
    process.stdout.write(text);
  }
  async main(argv = process.argv.slice(2)): Promise<number> {
    this.resolvedCommand = "unknown";
    let invocation: Invocation | undefined, format = environmentFormat(), compact = argv.includes("--compact") || argv.includes("--pretty=false");
    for (let i = 0; i < argv.length; i++) if (["--json", "--format=json", "--format=jsonl"].includes(argv[i]) || argv[i] === "--format" && ["json", "jsonl"].includes(argv[i + 1])) format = "json";
    this.language();
    try {
      invocation = this.parse(argv); format = invocation.format; compact = invocation.compact; this.language(invocation.lang);
      const command = invocation.command;
      if (invocation.field !== undefined) {
        if (format === "json") throw refusal("VALIDATION_FAILED", "--field conflicts with --format json: a filtered envelope would not validate against the command's outputSchema.", "Use --format text or --format jsonl with --field.", "RENDERING", "--field");
        const required = command.outputSchema.required;
        if (command.effect !== "read" && (!Array.isArray(required) || !required.includes(invocation.field))) throw refusal("VALIDATION_FAILED", "Option --field names a member the command's output schema does not require.", "Use a member the command's output schema requires; describe lists them.", "RENDERING", "--field");
      }
      const reply = await command.handler(invocation);
      invocation.progressDone();
      if (command.outputMode === "protocol-stream") {
        const code = typeof reply === "number" ? reply : reply.exitCode ?? 0;
        if (!Number.isInteger(code) || code < 0 || code > 255) throw new Failure("UNEXPECTED", "A stream handler returned an invalid exit code.");
        return code;
      }
      if (typeof reply === "number") throw new Failure("UNEXPECTED", "A non-stream handler returned no data.");
      const { data, exitCode = 0 } = reply;
      if (![0, 2].includes(exitCode)) throw new Failure("UNEXPECTED", "A success result has an invalid exit code.");
      if (typeof command.effect === "object" && invocation.options.has("--expect") && !invocation.expectChecked) throw new Failure("UNEXPECTED", "Command '" + command.id + "' answered without checking --expect.", "Report this defect to the command implementation.");
      if (invocation.field !== undefined) {
        if (!data || typeof data !== "object" || Array.isArray(data) || !Object.hasOwn(data, invocation.field)) throw refusal("VALIDATION_FAILED", "Option --field names '" + invocation.field + "', which '" + command.id + "' does not have.", "Use a top-level member of the command's data.", "RENDERING", "--field");
        const value = data[invocation.field];
        if (format === "jsonl") process.stdout.write((Array.isArray(value) ? value : [value]).map(v => stringify(v) + "\n").join("")); else this.page(fieldText(value), invocation);
      } else if (format === "json") process.stdout.write(this.envelope(command.id, true, exitCode, data, compact));
      else if (format === "jsonl") {
        const records = (data as Record<string, Json>).records;
        if (!Array.isArray(records)) throw new Failure("UNEXPECTED", "A records reply must contain records.");
        process.stdout.write(records.map(v => stringify(v) + "\n").join(""));
      } else {
        let text: string; const renderer = this.options.text?.[command.id];
        if (renderer) text = renderer(data);
        else if (command.id === "help") text = String((data as Record<string, Json>).text);
        else if (command.id === "completion") text = String((data as Record<string, Json>).script);
        else if (command.id === "version") text = this.program + " " + this.version + "\n";
        else if (command.outputMode === "json-records") text = recordText((data as Record<string, Json>).records as Json[]);
        else text = stringify(data, false) + "\n";
        if (command.id === "help" && invocation.colorStdout) text = "\x1b[36m" + text + "\x1b[0m";
        this.page(text, invocation);
      }
      return exitCode;
    } catch (error) {
      invocation?.progressDone();
      this.language(invocation?.lang);
      let failure = error instanceof Failure ? error : error instanceof Error && "code" in error && typeof error.code === "string" ? fileFailure(error as NodeJS.ErrnoException) : new Failure("UNEXPECTED", error instanceof Error ? error.message : String(error));
      failure = checkedFailure(failure);
      const payload: Record<string, Json> = { code: failure.code, message: failure.message, ...(failure.hint ? { hint: failure.hint } : {}), ...(failure.issues?.length ? { issues: failure.issues as Json[] } : {}), ...failure.extensions };
      if (format === "text") {
        const color = invocation ? invocation.colorStderr : terminalColor(argv.some((word, index) => word === "--color=never" || word === "--color" && argv[index + 1] === "never") ? "never" : "auto", Boolean(process.stderr.isTTY));
        let message = this.tr(failure.message);
        if (failure.template) {
          try { message = formatTemplate(this.tr(failure.template), failure.templateArguments!); }
          catch { message = failure.message; } // A broken human translation cannot break failure reporting.
        }
        process.stderr.write((color ? "\x1b[31m" : "") + this.program + ": [" + failure.code + "] " + safe(message) + (color ? "\x1b[0m" : "") + "\n");
        if (failure.hint) process.stderr.write(this.tr("Hint:") + " " + safe(this.tr(failure.hint)) + "\n");
      } else process.stderr.write(this.envelope(invocation?.command.id ?? this.resolvedCommand, false, 1, payload, compact));
      return 1;
    }
  }
}
