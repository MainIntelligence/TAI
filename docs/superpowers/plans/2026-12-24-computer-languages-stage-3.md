# Computer languages, stage 3: Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: superpowers:executing-plans. Steps use checkbox syntax.

**Goal:** Run a program from its meaning, on a machine it can't get out of.

**Architecture:** `Program.h` turns a meaning (stage 2's term) into instructions; `Machine.h` checks them, then runs them.
The machine is worked over from `MILang/SM.h` and knows nothing of TAI; the compiler is worked over from
`MILang/Parse/OCGenerator.h`, reading terms where that reads a syntax tree. `MILang/` itself stays, to test against.

**Tech Stack:** C++23, header-only, no new libraries.

**Spec:** `docs/superpowers/specs/2026-12-24-computer-languages-design.md`, sections 4 and 6 (stage 3).

## Global Constraints

- A program can't crash TAI, hang it, or touch anything outside its own memory, whatever its instructions are.
- Its only effect is printing, which is given back as text.
- Operations go by concept key. One the machine can't do exactly (`sum-of`, with no limit) is refused, never approximated.
- Errors say the line, the function and what went wrong.

## Decisions

- **Pointers** are a block, how many times that block's place has been used, and a position. Each variable is a block; a
  local's is made when its address is first taken and is gone when its call ends, so a pointer kept after that is caught.
- **Arrays** indexed directly are checked against their length.
- **Limits** are counted, not timed, so a program stops at the same place every time: steps, bytes of memory, calls
  within calls, bytes printed.
- **Checked before it runs:** every operand and jump, and how deep the stack gets on every path. The running loop then
  needs no checks for these, and a bad program from elsewhere (stage 8) is refused.
- **Decimals** are in the machine; reading them from text comes with C (stage 5), which has them.

## Tasks

### Task 1: The machine (`Machine.h`)
- [x] `mach::Code`, `mach::Function`, `mach::Object`, `mach::Limits`, `mach::Ran`; `Verify(Code&) -> std::string` ("" when good); `Run(const Code&, const Limits&) -> Ran`
- [x] Tests by instructions: decimals; refused: a jump into the middle of an instruction, an empty stack, no end, a wrong operand

### Task 2: Lines (`Code.h`)
- [x] `Program.lines`: where each thing done was written

### Task 3: Meaning to instructions (`Program.h`)
- [x] `ToMachine::Make(const Program&) -> bool`, `code`, `err`
- [x] `Tai::RunCode(const Program&, mach::Limits) -> mach::Ran`; `./tai -run LANG FILE`
- [x] `Data/run.txt`, section `run`: `run: TEXT => OUTPUT`, `stops: TEXT => WHY`, `error: TEXT => WHY`, and the benchmarks

### Task 4: Against the original, and documents
- [x] The benchmarks, made-up programs and broken ones give the same output as the original, wherever the original's is defined
- [x] Random instructions never get past the checks to a crash (built with the address and undefined-behavior checkers)
- [x] The cost in speed, measured; CLAUDE.md, README.md, todo.txt

## Review Focus

- A pointer to a local whose call has ended, whose place another call now uses: stopped, not read.
- The smallest number divided by -1: goes round, doesn't crash.
- Recursion without end; output without end; a loop with an empty body.
- A text with no 0 at its end, printed: stops at the array's end.
- A program of only functions, or nothing at all: runs, prints nothing.
