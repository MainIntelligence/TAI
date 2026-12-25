# Computer languages, stage 7: JavaScript and Python

**Goal:** the same programs give the same answers as node and python3, and one program is translated between C, MILang,
JavaScript and Python.

**Spec:** docs/superpowers/specs/2026-12-24-computer-languages-design.md (stage 7; Differences that matter)

## How

- **Rows:** `Data/code/JavaScript.txt`, `Python.txt`, over what programming languages share; their built-in functions and
  methods in `... library.txt`. Reading gains what these need: statements a line's end may close, texts with values woven in
  (`${x}`, `f"{x}"`), several quote marks, lines that end where a block starts.
- **Values that know their kind** (`Values.h`): kinds are only known while running (the tree's *dynamic typing*), so there's a
  second set of instructions beside `Machine.h`'s, with the same limits and the same single effect, printing. It knows
  nothing of TAI or of which language it runs: how one's numbers, texts and truth work are `rule:` lines of its rows.
- **`Loose.h`:** a meaning made into those instructions: scopes, captured variables, loops, classes, errors caught.
- **Same meaning only where they agree:** Python's `//` goes down, C's `/` toward zero; Python's `+` has no end, JavaScript's
  is on decimals or joins texts. Each is a narrower concept under the shared one.
- **Translating** (`Translate.h`, `Tai::TranslateCode`): a meaning brought to what the other language can say, by rewritings that
  are data (`Data/code/ways.txt`), kinds a typed language needs had by watching the program run; then both are run, and it's
  only given if they print the same.
- **Saying:** English and French rows for what's new, read back like the rest.

## Tasks

- [ ] **Values:** the machine: numbers without end, decimals, texts, lists, maps, sets, functions, classes, errors, generators
- [ ] **Reading and writing** both languages; written back the same
- [ ] **Running:** meanings to instructions; checked against node and python3 on written and made-up programs
- [ ] **Translating** between all four, checked by running both
- [ ] **Saying** in English and French
- [ ] **Checks:** corrupted and endless programs, tests, documents

## Review focus

- Closures made in a loop; a default that's a list; a variable read before it's set.
- `-7 // 2`, `-7 % 3`, `2 ** 200`, `0.1 + 0.2`, `round(2.5)`; `"5" * 2`, `[] + []`, `[10, 9, 1].sort()`.
- How lists, maps and decimals are printed, long ones too.
- A program that recurses without end, makes a text of 10^12 letters, or a list holding itself.
