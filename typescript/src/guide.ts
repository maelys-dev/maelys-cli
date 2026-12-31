// SPDX-License-Identifier: MPL-2.0
// The user guide of a program (docs/user-guide.md): what a product declares once for the help, the manual page
// and the MDX page to render, and what the catalog form of describe carries as x-maelys-guide. The declaration
// is that object without its version. It is checked when the program is built, with the refusals of the C
// catalog validation (c/src/app.c: validate_guide), in its words.
import type { Command } from "./catalog.js";

export type GuideLiteral = { role: "file" | "input" | "output"; text: string; language?: string; title?: string };
export type GuideStep = { text: string; example?: string; literal?: GuideLiteral; result?: string };
export type GuideBlock =
  | { kind: "paragraph"; text: string }
  | { kind: "definition"; term: string; text: string }
  | { kind: "keys"; keys: string; text: string }
  | { kind: "example"; example: string; result?: string }
  | ({ kind: "literal" } & GuideLiteral)
  | { kind: "see"; section?: string; command?: string };
export type GuideSection = { id: string; title: string; blocks: GuideBlock[] };
export type GuideGroup = { title: string; options: string[] };
export type GuideCommand = { command: string; usage?: string[]; groups?: GuideGroup[] };
export type UserGuide = { description?: string[]; start?: GuideStep[]; sections?: GuideSection[]; commands?: GuideCommand[] };

const NAME = /^[a-z][a-z0-9-]*$(?![\s\S])/, LANGUAGE = /^[a-z][a-z0-9+-]*$(?![\s\S])/;
const CONTROL = /[\x00-\x1f\x7f]/, CONTROL_BUT_NEWLINE = /[\x00-\x09\x0b-\x1f\x7f]/;
// For each kind of block, the members it requires and the members it may have beside them.
const BLOCKS: Record<string, [string[], string[]]> = {
  paragraph: [["text"], []], definition: [["term", "text"], []], keys: [["keys", "text"], []],
  example: [["example"], ["result"]], literal: [[], ["role", "text", "language", "title"]], see: [[], ["section", "command"]],
};
type Dict = Record<string, unknown>;
const isDict = (value: unknown): value is Dict => typeof value === "object" && value !== null && !Array.isArray(value);
const only = (value: Dict, members: string[]) => Object.keys(value).every(key => members.includes(key));

/** A name a guide refers to: the id of a section, the key of an example. */
export const guideName = (name: unknown): name is string => typeof name === "string" && NAME.test(name);

/**
 * The marks of a prose text of a guide: `literal`, <PARAMETER>, *term*, a backslash keeping the next character
 * as it is. Returns what is wrong with them, or undefined, and the literals and parameters the text carries,
 * sorted: what a translation has to carry too, each as many times. Inside a literal everything is literal; a
 * parameter and a term hold no other mark.
 */
export function guideMarks(text: string): { wrong?: string; spans: string[] } {
  const spans: string[] = [];
  for (let at = 0; at < text.length;) {
    const character = text[at];
    if (character === "\\") {
      if (at + 1 === text.length) return { wrong: "ends with a backslash that keeps no character", spans: [] };
      at += 2; continue;
    }
    if (!"`<*".includes(character)) { at++; continue; }
    const close = character === "<" ? ">" : character;
    let end = at + 1;
    for (; end < text.length && text[end] !== close; end++) {
      if (text[end] === "\\") {
        if (end + 1 === text.length) return { wrong: "ends with a backslash that keeps no character", spans: [] };
        end++;
      } else if (character !== "`" && "`<*".includes(text[end])) return { wrong: "holds a mark inside a mark", spans: [] };
    }
    if (end >= text.length) return { wrong: character === "`" ? "opens a literal with a backtick that does not close" : character === "<" ? "opens a parameter with '<' that does not close" : "opens a term with '*' that does not close", spans: [] };
    if (end === at + 1) return { wrong: "holds an empty mark", spans: [] };
    if (character !== "*") spans.push((character === "`" ? "L" : "P") + text.slice(at + 1, end));
    at = end + 1;
  }
  return { spans: spans.sort() };
}

/** The guide as describe carries it, or a TypeError naming the member that breaks a rule of docs/user-guide.md. */
export function checkGuide(guide: unknown, catalog: Command[], translations: Record<string, Record<string, string>>): UserGuide {
  const fail = (text: string): never => { throw new TypeError(text); };
  const plain = (where: string, text: unknown): void => {
    if (typeof text !== "string" || !text || CONTROL.test(text)) fail("Catalog guide " + where + " is empty or holds a control character.");
  };
  const prose = (where: string, text: unknown): void => {
    plain(where, text);
    const source = guideMarks(text as string);
    if (source.wrong) fail("Catalog guide " + where + " " + source.wrong + ".");
    for (const [tag, table] of Object.entries(translations)) {
      if (!Object.hasOwn(table, text as string)) continue;
      const translated = guideMarks(table[text as string]);
      if (translated.wrong) fail("Catalog language '" + tag + "' translates the guide text " + where + " into one that " + translated.wrong + ".");
      if (translated.spans.join("\x1f") !== source.spans.join("\x1f")) fail("Catalog language '" + tag + "' translates the guide text " + where + " without the literals and the parameters of its source, each as many times.");
    }
  };
  const literal = (where: string, value: Dict): void => {
    const role = value.role, wrong =
      !["file", "input", "output"].includes(role as string) ? "has no role: a literal is a file, an input or an output"
      : typeof value.text !== "string" || !value.text || CONTROL_BUT_NEWLINE.test(value.text) ? "has a text that is empty or holds a control character"
      : role === "file" && (typeof value.title !== "string" || !value.title || CONTROL.test(value.title)) ? "is a file without the path that is its title"
      : role !== "file" && "title" in value ? "has a title, which a file alone takes"
      : "language" in value && (typeof value.language !== "string" || !LANGUAGE.test(value.language)) ? "has a language that is not [a-z][a-z0-9+-]*" : undefined;
    if (wrong) fail("Catalog guide " + where + " " + wrong + ".");
  };
  // `COMMAND_ID#KEY` names an example of a command that is shown. One this build cannot run may be named:
  // whether it runs depends on the build, not on the catalog.
  const reference = (where: string, value: unknown): void => {
    const text = typeof value === "string" ? value : "", hash = text.indexOf("#");
    const identifier = hash < 0 ? "" : text.slice(0, hash), key = hash < 0 ? "" : text.slice(hash + 1);
    const command = catalog.find(c => c.id === identifier);
    const wrong = !identifier || !key ? "is not COMMAND_ID#KEY" : !command ? "names a command the catalog does not declare"
      : command.hidden ? "names a hidden command"
      : !(command.examples ?? []).some(e => e["x-maelys-key"] === key) ? "names a key its command gives to no example" : undefined;
    if (wrong) fail("Catalog guide " + where + " '" + text + "' " + wrong + ".");
  };
  const shown = (identifier: unknown): [Command | undefined, string] => {
    const command = catalog.find(c => c.id === identifier);
    return [command, command ? "is hidden" : "the catalog does not declare"];
  };
  const members = ["description", "start", "sections", "commands"];
  if (!isDict(guide) || !only(guide, members) || members.some(key => key in guide && !Array.isArray(guide[key]))) fail("Catalog guide start, sections or commands counts entries it does not declare.");
  const declared = guide as Dict;
  const description = (declared.description ?? []) as unknown[], start = (declared.start ?? []) as unknown[];
  const sections = (declared.sections ?? []) as unknown[], commands = (declared.commands ?? []) as unknown[];
  description.forEach((text, index) => prose("description[" + index + "]", text));
  if (!description.length && !start.length && !sections.length && !commands.length) fail("Catalog guide is empty: declare a description, a start, a section or a command.");
  start.forEach((step, index) => {
    const where = "start[" + index + "]";
    if (!isDict(step) || !only(step, ["text", "example", "literal", "result"])) return fail("Catalog guide " + where + " has a member a step does not take.");
    prose(where + ".text", step.text);
    if ("example" in step && "literal" in step) fail("Catalog guide " + where + " shows an example and a literal, where a step shows one.");
    if ("example" in step) reference(where + ".example", step.example);
    if ("literal" in step) {
      if (!isDict(step.literal) || !only(step.literal, ["role", "text", "language", "title"])) return fail("Catalog guide " + where + ".literal has no role: a literal is a file, an input or an output.");
      literal(where + ".literal", step.literal);
    }
    if ("result" in step) prose(where + ".result", step.result);
  });
  const identifiers: string[] = [];
  sections.forEach((section, index) => {
    if (!isDict(section) || !only(section, ["id", "title", "blocks"]) || !guideName(section.id)) return fail("Catalog guide sections[" + index + "] has an id that is not [a-z][a-z0-9-]*.");
    const where = "sections[" + section.id + "]";
    if (identifiers.includes(section.id)) fail("Catalog guide " + where + " is declared twice.");
    identifiers.push(section.id);
    plain(where + ".title", section.title);
    if (!Array.isArray(section.blocks) || !section.blocks.length) fail("Catalog guide " + where + " has no block.");
  });
  // The blocks once every section is known: one may point to a later one.
  for (const section of sections as Dict[]) (section.blocks as unknown[]).forEach((block, index) => {
    const where = "sections[" + section.id + "].blocks[" + index + "]";
    const kind = isDict(block) && typeof block.kind === "string" ? block.kind : "";
    if (!isDict(block) || !Object.hasOwn(BLOCKS, kind)) return fail("Catalog guide " + where + " has no kind.");
    const [required, optional] = BLOCKS[kind], given = Object.keys(block).filter(key => key !== "kind");
    if (kind === "literal") {
      if (given.some(key => !optional.includes(key))) fail("Catalog guide " + where + " has a member its kind does not take.");
      if (!given.length) fail("Catalog guide " + where + " lacks a member its kind requires.");
      return literal(where, block);
    }
    if (required.some(key => !(key in block))) fail("Catalog guide " + where + " lacks a member its kind requires.");
    if (given.some(key => !required.includes(key) && !optional.includes(key))) fail("Catalog guide " + where + " has a member its kind does not take.");
    if ("text" in block) prose(where + ".text", block.text);
    if ("term" in block) plain(where + ".term", block.term);
    if ("keys" in block) plain(where + ".keys", block.keys);
    if ("example" in block) reference(where + ".example", block.example);
    if ("result" in block) prose(where + ".result", block.result);
    if (kind === "see") {
      if (("section" in block) === ("command" in block)) fail("Catalog guide " + where + " points to a section or to a command, one of the two.");
      if ("section" in block) {
        if (!identifiers.includes(block.section as string)) fail("Catalog guide " + where + " points to the section '" + String(block.section) + "', which the guide does not declare.");
      } else {
        const [command, why] = shown(block.command);
        if (!command || command.hidden) fail("Catalog guide " + where + " points to the command '" + String(block.command) + "', which " + why + ".");
      }
    }
  });
  const named: string[] = [];
  commands.forEach((notes, index) => {
    const identifier = isDict(notes) ? notes.command : undefined, [command, why] = shown(identifier);
    if (!isDict(notes) || !command || command.hidden) return fail("Catalog guide commands[" + index + "] names the command '" + (typeof identifier === "string" ? identifier : "") + "', which " + why + ".");
    const where = "commands[" + command.id + "]";
    if (named.includes(command.id)) fail("Catalog guide " + where + " is declared twice.");
    named.push(command.id);
    if (!only(notes, ["command", "usage", "groups"]) || ("usage" in notes && !Array.isArray(notes.usage)) || ("groups" in notes && !Array.isArray(notes.groups))) fail("Catalog guide " + where + " counts groups it does not declare.");
    const usage = (notes.usage ?? []) as unknown[], groups = (notes.groups ?? []) as unknown[];
    if (!usage.length && !groups.length) fail("Catalog guide " + where + " says nothing: declare its usage or its groups.");
    usage.forEach((text, position) => prose(where + ".usage[" + position + "]", text));
    const held: string[] = [];
    groups.forEach((group, position) => {
      const member = where + ".groups[" + position + "]";
      if (!isDict(group) || !only(group, ["title", "options"])) return fail("Catalog guide " + member + " names no option.");
      plain(member + ".title", group.title);
      if (!Array.isArray(group.options) || !group.options.length) return fail("Catalog guide " + member + " names no option.");
      for (const name of group.options as unknown[]) {
        const option = command.input.options.find(o => o.long === name);
        if (!option || option.hidden) fail("Catalog guide " + member + " names the option " + String(name) + ", which " + (option ? "is hidden." : "the command does not declare."));
        if (held.includes(name as string)) fail("Catalog guide " + member + " names the option " + String(name) + ", which a group already holds.");
        held.push(name as string);
      }
    });
  });
  // In the order describe writes its members, and only those the guide declares.
  return structuredClone({ ...(description.length ? { description } : {}), ...(start.length ? { start } : {}), ...(sections.length ? { sections } : {}), ...(commands.length ? { commands } : {}) }) as UserGuide;
}
