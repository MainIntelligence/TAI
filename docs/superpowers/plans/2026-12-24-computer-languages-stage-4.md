# Computer languages, stage 4: Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: superpowers:executing-plans. Steps use checkbox syntax.

**Goal:** Say in English (and French) what a program does: step by step, then what it comes to.

**Architecture:** The steps are written by Code.h's writer from rows of data, `Data/lang/<language>/programs.txt`: a spoken
language described the way a computer language is, with a line for a step and indentation for what's inside one. The same
rows read, so an explanation is only given if it reads back to the same meaning, and a program can be written from one.
What it comes to is worked out in `Explain.h`, by running the program and, for functions, by algebra and induction.

**Spec:** `docs/superpowers/specs/2026-12-24-computer-languages-design.md`, sections 3 and 6 (stage 4).

## Global Constraints

- Nothing is said that wasn't checked. Steps: they read back the same. What's printed: it was run. A function's value:
  shown by induction, and tried against the machine too. What can't be shown isn't said.
- No wording in C++: concepts there, words in the rows.

## Tasks

- [x] **Rows:** `CodeLang::LoadTongue`; names that are also words of the language in backticks; a slot said twice in a meaning
  is the same thing. `Data/lang/en/programs.txt`, `Data/lang/fr/programs.txt`
- [x] **What it comes to** (`Explain.h`): `Printed(out)` (one number, a run, steps apart, a formula, times, sums of the two
  before, text), stopped or still going; `Gives(function)`: what a function of numbers gives back, by cases; counted loops
  and recursion by the closed form of their rounds (differences), shown by induction with the engine (Rewrite.h)
- [x] `Tai::ExplainCode(program) -> {steps, comes, err}`, `Tai::ReadSteps(text) -> Program`; `./tai [-lang fr] -explain LANG FILE`,
  `-from-steps FILE LANG`; `Data/explain.txt`, section `explain`
- [x] Every benchmark, `Data/run.txt` program and made-up program: its explanation reads back the same. Documents

## Review Focus

- Variables named `a`, `to`, `is`: still read back.
- A summary true for the numbers tried but not all: not said (x == 5 ? 1 : 0 in a loop).
- Loops that do nothing for some arguments: said by cases.
- A program that stops with an error, or never ends: said so, with what it printed before.
