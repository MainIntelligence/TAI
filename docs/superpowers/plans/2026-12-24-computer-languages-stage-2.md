# Computer languages, stage 2: Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: superpowers:executing-plans. Steps use checkbox syntax.

**Goal:** Read MILang source text into a meaning, and write a meaning back as source text.

**Architecture:** One reader and one writer in `Code.h`, for every language. What a language's forms are is data
(`Data/code/<language>.txt`, inherited down the tree); how its statements end and its blocks are marked comes from the
tree's facts (stage 1). The source text is read here; the compiled form belongs to stage 3.

**Tech Stack:** C++23, header-only, no new libraries.

**Spec:** `docs/superpowers/specs/2026-12-24-computer-languages-design.md`, sections 2, 3 and 6 (stage 2).

## Global Constraints

- No language is compared by name in C++; a mechanism is chosen by a concept, by its key (Core.h).
- Meaning is a term of concepts under `computing`. Where languages differ, a narrower concept under a shared one
  (MILang's `+` wraps at 64 bits; its `/` goes toward zero).
- What a program means and how it was written are apart: the term, and marks beside it (which form, extra brackets,
  comments). Written back with its marks it is the same, token for token, comments included. Without them, it's the
  first form in the data that says it.
- Every read checks itself: what it read is written back and compared with the source's tokens.
- Memory under 3 GB; `make test` stays green; a test line for every construction.

## Decisions

| Choice | Why |
|---|---|
| `x++`, `++x`, `x += 1` as statements are one meaning, `change-by(wrapping-sum-of, x, 1)` | they do the same; which was written is a mark |
| `p->x` and `(*p).x` are one meaning | same |
| `{ x; }` around one action is that action | same; around a declaration it isn't (scope) |
| `int x = 1, y = 2;` is `declare-all(...)` | one statement, whose parts are each declared |
| Concept keys have hyphens (`while-loop`) | never confused with English words |
| Operators, `if`, `while`, `print`, assignment and calls are in `programming language.txt` | any language told about has them until its own rows say otherwise |
| Types aren't checked, nor names looked for | stage 3, when it's compiled |

## Review Focus

1. A mistake in the source: the line, what was expected and why, never a crash or silence.
2. Comments anywhere, even inside an expression, come back where they were.
3. `a - -b`, `- -x`, `(a + b) * c`, `(*p)++` and `*p++`: written back so they read the same.
4. Deep nesting (200 brackets, 60 nested ifs) reads in well under a second.
5. An empty file, only comments, and no newline at the end.

### Task 1: Concepts and rows

**Files:** `Data/dict.bin` (branch `computing`; `period`, a mechanism that `fills` the statement ending), `Core.h`,
`World.h` (Mechanism), create `Data/code/{marks,programming language,MILang}.txt`, create `Code.h` (loading).

**Interfaces, produced:** `struct CodeLang { bool Load(const std::string& dir, uint32_t node, std::string& err); }`

- [ ] A row: `category [level]: PARTS = MEANING`. Parts: words and marks as written (quoted if they'd be mistaken),
  `<end>`, `<S: category*>` (a block), `[X: category level]`, `[X: category*,]`. Spacing in the row is the spacing written.
- [ ] A child's row with the same category and parts replaces its parent's; `remove category: PARTS` takes one away.
- [ ] A row naming no concept, or an unused slot, is an error with its file and line.

### Task 2: Reading and writing

**Interfaces, produced:**
`struct Program { std::string lang; uint32_t term = 0; std::vector<CodeMark> marks; std::string err; }`,
`Program Tai::ReadCode(const std::string& lang, const std::string& text)`,
`std::string Tai::WriteCode(const std::string& lang, const Program& p)` (empty, and `err`, if it can't be said),
`./tai -code LANG FILE [LANG2]`, test section `code` (Data/code.txt).

- [ ] Tests first, in `Data/code.txt`: each construction of MILang with its meaning; `same:` lines that must come back
  token for token; `plain:` lines, the first form chosen; `error:` lines; the 6 benchmarks. Watch them fail.
- [ ] The reader (rows tried in order, remembered by place; operators by level), the writer, marks by comparing the two.
- [ ] `make && ./tai -test code`: 0 failed.

### Task 3: A language only told of

- [ ] `Zed is a programming language. Zed uses periods. Zed uses indentation.` then a program in Zed is read and written
  with no new C++ and no rows of its own (the design's test of goal 2).

### Task 4: Checked against the original, and documents

- [ ] Every benchmark, written back plainly, compiles with the MILang copy to the same binary or prints the same.
- [ ] CLAUDE.md, README.md, todo.txt; full `make test`; self-review; push `read-milang`; pull request.
