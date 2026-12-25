# Computer languages, stage 5: Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: superpowers:executing-plans. Steps use checkbox syntax.

**Goal:** Read, write, run and explain small C programs, and C++ as C with exceptions.

**Architecture:** C is rows of data over what programming languages share (`Data/code/C.txt`), read by the same reader.
C's sums aren't MILang's (they have a size, and going past it is undefined), so they mean narrower concepts of their own.
Standard headers aren't read: `#include <stdio.h>` brings in that part of `Data/code/C library.txt`, which says what its
functions mean, or gives them in C. C++ is a file of what it replaces, removes and adds.

**Spec:** `docs/superpowers/specs/2026-12-24-computer-languages-design.md`, sections 1 to 4, stage 5: "small C programs
print the same as when built with gcc; the C/C++ differences above are told apart".

## Global Constraints

- What C leaves undefined isn't done quietly: the program stops and says so (a sum that doesn't fit, a shift too far, a
  place outside a block, memory given back twice).
- No language is compared by name in C++. How a language differs is a row, or a `rule:` its file names.
- A program found somewhere still can't touch anything: memory it asks for is counted, printing is its only effect.

## Tasks

- [x] **Concepts and rows:** kinds, conversions, switch, do, `?:`, sizeof, typedef, enum, union, static; `rule:`, `numbers:`,
  `reserved:` lines; numbers in their one form with how they were spelled kept as a mark (0x1F, 10L, 1.50)
- [x] **Text put in before reading:** `#include <...>` (library parts), `#include "..."` (project files), `#define` with and without
  parameters. A definition is a meaning, not text, so it's checked: put in as text, the program must mean the same
- [x] **Machine:** arithmetic by type, checked; conversions; memory asked for, given back and resized; printing by a form;
  mathematics
- [x] **Making instructions:** promotions and conversions, arrays of arrays, `main`, types checked where C checks them
- [x] **C++ by exceptions:** what a `rule:` or row changes; `Tai::ValidCode(lang, text)`, `Tai::CodeDiffers`, `./tai -valid C++ FILE`
- [x] **Explaining:** rows for all of it in English and French; what a function of ints gives back
- [x] **Checks:** tests in `Data/code.txt`, `run.txt`, `explain.txt`, programs in `Data/c/` with gcc's answers; made-up programs
  against gcc. Documents

## Review Focus

- `-1 < 1u`, `char` sums, `5 / 2.0`, `unsigned` going round: as gcc.
- `#define SQ(x) x * x` with `SQ(1 + 2)`: not read as what it doesn't mean.
- A name that's a library's (`log`, `pow`) used for something else.
- `break` in a switch in a loop; falling through.
- Memory used after it's given back, given back twice, or never asked for.
