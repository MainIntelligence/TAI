# Computer languages, stage 1: Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** TAI knows the main computer languages as concepts, with what each is for and how it's built, and answers questions about them.

**Architecture:** Languages are kinds in the dictionary (`Data/dict.bin`), their facts are slots (Tree.h SLOTS) whose values are concepts for the mechanisms that later stages turn into parsers. Questions about them go through World.h ANSWERING, written for kinds in general: "which tools are for hitting nails?" must work by the same code.

**Tech Stack:** C++23, header-only, no libraries. Tests are lines in `Data/world.txt`, run by `./tai -test world`.

**Spec:** `docs/superpowers/specs/2026-12-24-computer-languages-design.md` (sections 1 and 6)

## Global Constraints

- Style is CLAUDE.md's: `struct`, 2 spaces, `//Comment`, section banners, old code commented out rather than deleted.
- No language is compared by its name in C++; concepts are referred to by key through `Core.h`.
- Every new ability gets a `Tai` method; every new construction a test line.
- Memory stays under 3 GB, except `make` itself, which runs alone. `-nosave` comes first on commands that use the mind; `ls Data | grep mind` stays empty.
- `make test` ends with 0 failed after each task that changes the dictionary, and before the pull request.
- Commit files by name, never `git add -A`.

## Review Focus

1. **"C" as a letter in math** (`C = A + B`): it stays a letter. Task 2.
2. **"python" the snake**, once WordNet is asked (`a python bit the man`): no program bites anyone. Task 2.
3. **A question no kind answers** (`which languages use wings?`): "I do not know.", never silence. Task 3.
4. **A language told of only in conversation** is in the answer beside the built-in ones. Task 3.
5. **"can not" about people**, the bug found while planning: "No". Task 1.

---

### Task 1: "can not" means no

`World::Ability` strips the fact with `Untensed` (which counts its *not* in `n`) and then flattens `said`, which is that same fact unless it's reported speech, so one *not* is counted twice and cancels out.

**Files:**
- Modify: `World.h`, `Ability` (about line 5768)
- Test: `Data/world.txt`

- [ ] **Step 1: Add the failing tests** beside the other ability lines:

```
reply: John can not swim. can John swim? => No, John can not swim.
reply: John could not swim. could John swim? => No, John could not swim.
reply: John can swim. can John swim? => Yes, John swims.
reply: dogs can not fly. can a dog fly? => No, a dog can not fly.
```

- [ ] **Step 2: Run** `./tai -test world`. Expected: the first two fail with "Yes, ...", the last with "I do not know."
- [ ] **Step 3: In `Ability`, let `n` count only when `said` is a clause inside the fact** (he said he can't); when `said` is `f->term`, `fs.neg` alone decides.
- [ ] **Step 4: Answer for kinds:** when the subject of the question is a kind or `a(kind)`, a told generic with `can(not(...))` on that kind or one above it answers no. If the wording that comes out differs from the last test but is right ("No, dogs can not fly."), change the test, not the wording.
- [ ] **Step 5: Run** `make && make test`. Expected: 0 failed.
- [ ] **Step 6: Commit** `World.h Data/world.txt`: "Can not is no: one not counted once".

### Task 2: The languages and their facts

**Files:**
- Modify: `Data/dict.bin` (through `./tai -export`, edit, `./tai -import`), `Core.h`, `TAI.h`
- Test: `Data/world.txt`

**Interfaces:**
- Produces: `std::vector<std::pair<std::string, std::string>> Tai::LanguageFacts(const std::string& lang)`: (fact, value) by their words, a language's own and those it has from above; and `CORE(computer_language)`, `CORE(mechanism)`, `CORE(valid)`.

Concepts, by their place:

    language
      computer language
        binary language
          machine language
        textual language
          programming language:  C > C++;  MILang; JavaScript; Python
          markup language:  HTML
          style language:   CSS
    aspect
      statement ending, block marking, typing, reuse, memory management      (slot keys, like purpose)
    thing
      mechanism:  semicolon ending, newline ending, brackets, indentation, tags, static typing, dynamic typing,
                  inclusion, importing, manual memory, garbage collection
      program, web page

Facts, as slots:

| | purpose | ending | blocks | typing | reuse | memory |
|---|---|---|---|---|---|---|
| C | writing programs | semicolon | brackets | static | inclusion | manual |
| C++ | from C | from C | from C | from C | from C | from C |
| MILang | writing programs | semicolon | brackets | static | none | manual |
| JavaScript | changing web pages | semicolon | brackets | dynamic | importing | collected |
| Python | writing programs | newline | indentation | dynamic | importing | collected |
| HTML | describing web pages | none | tags | none | none | none |
| CSS | changing how web pages look | semicolon | brackets | none | importing | none |

"None" means the slot is left out. HTML also denies CSS's and JavaScript's purposes, as values with share 0 (`%0..0`).

- [ ] **Step 1: Add the failing tests:**

```
reply: what is Python? => Python is a programming language.
reply: what is HTML for? => HTML is for describing web pages.
reply: is C++ a programming language? => Yes, C++ is a programming language.
reply: does Python use indentation? => Yes, Python uses indentation.
reply: does C use indentation? => No, C uses brackets.
```

and to `parse`'s tests a line with `C` as a letter in a formula (reads as it does today), and to `read:` "a python bit the man. what bit the man? => A python."

- [ ] **Step 2: Run** `./tai -test world`. Expected: the new lines fail.
- [ ] **Step 3: Back up `Data/dict.bin` outside the repository, then export, add the above, import**, and check that a second export equals the edited text.
- [ ] **Step 4: Let "use" ask the mechanism slots:** `using(X, M)`, with M under `mechanism`, holds if any slot of X has the value M; a slot filled by another mechanism of that key answers no and says which.
- [ ] **Step 5: Write `LanguageFacts`** over `tree.SlotEntries`, with `./tai -language NAME` printing it.
- [ ] **Step 6: Run** `make && make test`. Expected: 0 failed. New words can take over old readings: a line that fails for that reason is fixed in the dictionary (topics, weights), not by changing the test.
- [ ] **Step 7: Commit** `Data/dict.bin Core.h TAI.h World.h main.cpp Data/world.txt`: "Computer languages as kinds, with how they're built".

### Task 3: Which kinds have it

Today "which tools use wings?" gets no answer at all, and "what is for painting houses?" gets "I do not know."

**Files:**
- Modify: `World.h` (ANSWERING), `TAI.h`
- Test: `Data/world.txt`

**Interfaces:**
- Consumes: Task 2's facts.
- Produces: `std::vector<uint32_t> World::KindsWith(uint32_t under, uint32_t key, uint32_t val) const`: the named kinds under `under` having `val` in slot `key` (`key` 0: any), most general first, leaving out kinds that only have it from one already listed; and `std::vector<std::string> Tai::LanguageFor(const std::string& purpose)`.

- [ ] **Step 1: Add the failing tests:**

```
reply: a hammer is a tool for hitting nails. a saw is a tool for cutting wood. which tool is for hitting nails? => A hammer.
reply: which languages use indentation? => Python.
reply: zed is a programming language. zed uses indentation. which languages use indentation? => Python and Zed.
reply: which languages use brackets? => C, CSS, JavaScript and MILang.
reply: which language is for describing web pages? => HTML.
reply: which languages use wings? => I do not know.
```

- [ ] **Step 2: Run** `./tai -test world`. Expected: all six fail, most with no answer.
- [ ] **Step 3: Write `KindsWith`, and answer `which(KIND)` / `what` as a subject with it** after the timeline questions have had their turn (which dog sat? is still about a dog). What's told of a named one (zed) counts like a slot. Nothing found is `DontKnow()`. Names are in alphabetical order.
- [ ] **Step 4: Write `LanguageFor`**: `KindsWith(CORE(computer_language), CORE(purpose), the purpose's meaning)`.
- [ ] **Step 5: Run** `make && make test`. Expected: 0 failed.
- [ ] **Step 6: Commit** `World.h TAI.h Data/world.txt`: "Which kinds have it: by what they're for and how they're built".

### Task 4: What a language can't do, and whether one is valid as another

**Files:**
- Modify: `World.h`, `Data/dict.bin`
- Test: `Data/world.txt`

**Interfaces:**
- Consumes: `KindsWith`, `CORE(valid)`.
- Produces: `float World::ValidAs(uint32_t a, uint32_t b) const`: how much of language a is valid b: 1 for the same or when b is a kind of a with no exceptions; 0.95 when b, a kind of a, has exceptions; 0 when neither is a kind of the other; -1 when a is a kind of b (C++ as C: only what C has too).

C++'s exceptions are values of a new slot, `exception`: converting pointers, new keywords.

- [ ] **Step 1: Add the failing tests:**

```
reply: can HTML change how web pages look? => No, CSS is for changing how web pages look.
reply: is C valid C++? => Almost always.
reply: is C++ valid C? => Not always.
reply: is Python valid C? => No.
```

- [ ] **Step 2: Run** `./tai -test world`. Expected: all four fail.
- [ ] **Step 3: Answer "can X do P" for a denied purpose** with no, and the kind beside X that is for P (`KindsWith`), if there is one.
- [ ] **Step 4: Write `ValidAs` and answer `valid` said of two languages from it.** The four answers are the four values above; 1 is "Yes."
- [ ] **Step 5: Run** `make && make test`. Expected: 0 failed.
- [ ] **Step 6: Commit** `World.h Data/dict.bin Data/world.txt`: "What a language can't do, and C as C++".

### Task 5: Documents and pull request

- [ ] **Step 1: Update** `CLAUDE.md` (the languages, `KindsWith`, `ValidAs`), `README.md` (the questions it now answers, `MILang/`), and `todo.txt` (the eight stages, stage 1 done, with any PROBLEMs found).
- [ ] **Step 2: Run** `make test` once more and `ls Data | grep mind`. Expected: 0 failed; nothing printed.
- [ ] **Step 3: Commit** those files with `MILang/` and `docs/`, push the branch `computer-languages`, and open the pull request.
