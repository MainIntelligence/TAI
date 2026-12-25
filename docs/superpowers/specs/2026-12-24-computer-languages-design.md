# Computer languages: design

Status: approved by the user 2026-12-24. Built: stages 1 to 8, all of it (todo.txt COMPUTER LANGUAGES).
Lines marked **(my call)** are choices the user hasn't made; change any of them.

## What it's for

TAI should understand computer languages the way it understands English and French: know what each is for, read and
write programs in it, and say what a program does. It should learn a new one mostly by being told facts about it,
rather than by having a parser written for it. It should also have a machine of its own to run programs on, which two
TAIs could later use to pass knowledge directly.

This comes before definitions and learning from the internet, which needs HTML.

### Goals

1. Languages are concepts in the tree, with their purpose, their limits and how they're built.
2. A parser is put together from those facts. Tell TAI a fact, and the parser changes.
3. A program becomes a meaning, shared by all languages. From it TAI explains, translates and runs.
4. TAI's own machine runs programs safely and can carry changes to a mind.

### Not goals

- Compiling fast or large programs, or replacing gcc.
- All of C++. Templates, overload resolution and exceptions come later, if at all.
- Reading the system's real header files.
- Sending anything over a network. Transfers are files until the user wants more.
- Machine code of real processors (x86, ARM). The categories leave room for it.

### What would make it a failure

- A hand-written parser per language, with the tree only describing it from outside.
- Two languages' operations given one meaning when they act differently (see Differences that matter).
- A program that can crash TAI, hang it, or touch anything outside it.

## Approaches considered

1. **Meaning first (chosen by the user).** Text becomes meaning; meaning is explained, translated, or compiled. More
   work before anything runs, but it is how TAI already treats human languages, and each language is described once.
2. **Machine first.** Text compiles straight to instructions. Runs soonest, but purpose is lost, and HTML has nothing
   to run.
3. **Both side by side.** A compiler and a description for each language. They can disagree, and all work is doubled.

## How it fits together

    text --read--> meaning --explain--> English / French
      ^               |  \
      |               |   --compile--> instructions --run--> output, changes
      +----write------+

    The tree's facts about a language drive read and write.

## 1. Languages in the tree

    computer language
      binary language
        machine language of MILang
      textual language
        programming language
          C  >  C++
          MILang, JavaScript, Python
        markup language:  HTML
        style language:   CSS

**Shared by features, not only by parent.** Whether newlines matter is a feature class (TAI's existing links with
shares), so Python and C can differ in it while both are programming languages. **(my call)** The user proposed
splitting textual languages into those where layout matters and those where it doesn't. As a feature, the same split
can still be asked for ("which languages use indentation?"), but it doesn't force one tree order on languages that
also differ by typing, purpose and so on.

**C++ is a kind of C (my call).** It then inherits everything C has. What differs is an exception on C++:

- `int *p = malloc(4);` is valid C and not C++ (no conversion from `void*`).
- `class`, `new`, `template` are ordinary names in C and keywords in C++.
- `sizeof('a')` is `sizeof(int)` in C and 1 in C++: valid in both, with a different meaning.

So "is C code valid C++?" gets "almost always", from the category, and a particular program gets a real answer, by
reading it with C++'s facts.

**What a textual language is told to have** (each a slot or feature; each value links to its mechanism):

| Fact | Examples |
|---|---|
| purpose, and what it can't do | HTML: a page's structure; not appearance (CSS), not behavior (JavaScript) |
| what ends a statement | `;`, a newline |
| what groups statements | `{ }`, indentation, a closing tag |
| comments, strings, names, numbers | `//`, `/* */`, `#` |
| operators and their order | as in Data/notation.txt |
| control flow | if, while, for, match |
| typing | static, dynamic |
| reuse of other files | textual include, import |
| memory | by hand, collected |

**What a binary language has**: its instructions, each with its operands, its effect as a meaning (`ADD`: takes two
values, leaves their sum), and its group: loading, storing, math, control, and hardware (files, graphics, network,
sound).

**Choosing a language.** Purposes are meanings, so "what do I need to make the text red?" matches a purpose (CSS),
and HTML's limit explains why HTML alone won't do. This uses TAI's existing answers about what things are for.

## 2. Reading and writing

Two parts, kept apart:

- **Mechanisms** are C++, one per *way of doing things*, not per language: statements ended by a mark or by a
  newline; blocks by brackets, by indentation or by tags; operators by precedence; declarations before use; textual
  include. There are few of them, and each takes its details as data.
- **Facts** choose the mechanisms and fill in their details. They come from the tree.

Forms with their own shape are rows of data, like Data/lang/*/constructions.txt, in `Data/code/<language>.txt`:

    if ( [Q: value] ) [A: statement]                 = if(Q, A)
    while ( [Q: value] ) [A: statement]              = while(Q, A)
    print ( [X: value] ) ;                           = showing(X)

One row is read both ways: text to meaning, and meaning to text. A language inherits its parent's rows and may
replace or remove one.

Reading keeps comments and the names the programmer chose, next to the meaning, as Flavor does for sentences, so a
program read and written again is the same apart from spacing. **(my call)**

**What rows can't say** gets its own mechanism, because it depends on context:

- C's `a * b;` declares a pointer if `a` is a type, and multiplies if it isn't, so the reader keeps the names declared
  so far.
- `#include` and `#define` change the text before it's read. Included project files are read; standard headers are
  not. Common library functions (`printf`, `malloc`, `strlen`) are described by meaning instead.
- HTML is read forgivingly, since real pages leave tags open. A browser's rules for the common cases are followed.

**Errors** say where and what was expected, and why, from the language's facts: "line 3: in C a statement ends with a
semicolon".

## 3. What a program means

A program is a term, like a sentence, using concepts under a new `computing` branch:

    x += 1;        increasing(x, 1)
    if (a) { b; }  if(a, b)
    f(x)           calling(f, x)

**Differences that matter.** Shared meaning is only right when the languages truly agree. Where they don't, each uses
its own narrower concept under a shared one:

| | C | Python |
|---|---|---|
| `-7 / 2` (`//` in Python) | -3, toward zero | -4, down |
| largest integer + 1 | undefined if signed | a bigger number |
| `a[-1]` | outside the array, undefined | the last element |

The explanation can still say "divides" for both, and translating C's division to Python writes what gives -3. When a
language leaves something undefined, the meaning says so, and TAI can warn about it.

**Saying what a program does.** First literally ("while i is less than 10, print i and increase it by 1"), then what
it comes to ("prints 0 to 9"). The second is a summary TAI must check by running or by proof before stating it as
fact. Loops over numbers suit the induction Math.h already does.

## 4. The machine

Built from the MILang copy, which is ours to change. `~/Source/MILang` stays as it is, and gives right answers to
test against.

**What was checked on 2026-12-24:** the copy builds, and its 6 benchmark programs print the same as their Python
versions. A stray pointer crashes the whole process, and an endless loop never stops. It handles integers only, and
its only effect outside itself is printing.

**What changes:**

1. **Checked memory.** A pointer becomes a block and a position in it, not an address in TAI's own memory. Going
   outside a block stops the program with an error that says where.
2. **Limits** on steps, memory and call depth, so nothing runs forever.
3. **No effects of its own.** Printing, files, clocks and so on are requests handed to TAI, which decides. By default
   only printing is allowed, and it's returned as text.
4. **Decimal numbers and text**, which C and JavaScript need.
5. **A namespace**, since `Core`, `Node`, `Parser` and `Slot` are also names in TAI.

The checks will cost speed. MILang's fused instructions stay, and the benchmarks will show the cost. **(my call)**
Safety wins over speed where they conflict, because TAI will run programs it found somewhere.

## 5. Passing knowledge between minds

Extra instructions act on a mind: find a concept, make one, link it, add a word, tell a fact, add a construction. A
**lesson program** is a sequence of these. It could hold a whole language that took one TAI hundreds of lessons.

"Trusted" shouldn't mean unchecked, since a trusted machine can be wrong or out of date. So **(my call)**:

- It can only do what those instructions do: no files, no network, no ordinary memory.
- Concepts are named by key and place in the tree, never by number, because numbers differ between minds. A name that
  could be two concepts is reported, not guessed.
- Everything it does is journaled (Undo.h), so it can be taken back whole.
- It's kept only if the tree's own checks pass (`Validate`) and it contradicts nothing held more surely. Contradictions
  are listed.
- What it taught keeps its source, so belief in it follows trust in the sender, like anything told.
- It's proved to come from the sender by a signature, before anything arrives over a network. Not needed for files the
  user copies by hand.

## 6. Order of work

Each stage ends with tests, a pull request, and something the user can try.

| Stage | Result | Done when |
|---|---|---|
| 1 | Computing concepts, language categories and their facts | "What is HTML for?", "which languages use indentation?" and "is C valid C++?" are answered |
| 2 | MILang read to meaning and written back | the 6 benchmarks come back the same but for spacing |
| 3 | The safe machine; meaning compiled to it | the 6 benchmarks print the same as with the original MILang; the stray pointer and the endless loop stop with a clear error |
| 4 | Programs explained in English | a set of small programs, each with an expected explanation |
| 5 | C, then C++ by exceptions | small C programs print the same as when built with gcc; the C/C++ differences above are told apart |
| 6 | HTML, with CSS as far as choosing between them needs | saved pages give their text, headings and links |
| 7 | JavaScript, then Python | the same programs give the same answers as node and python3; one program is translated between all of them |
| 8 | Lesson programs | one mind teaches another a language learned by lessons, which then scores the same; a bad one is taken back whole |

Stage 8 depends only on stage 3, so it can come earlier.

A test of goal 2 runs through stages 2 to 7: a made-up language, described only by telling TAI facts about it (its
statements end with a period, its blocks are indented), must be read with no new C++.

## 7. For the builder

- New headers, header-only like the rest: `Code.h` (mechanisms, reading, writing), `Program.h` (meaning to
  instructions), `Machine.h` (from `MILang/SM.h`). `MILang/` shrinks as its parts are taken over.
- `Tai` methods **(names are my call)**: `ReadCode(lang, text)`, `WriteCode(lang, meaning)`, `RunCode(meaning,
  limits)`, `ExplainCode(meaning)`, `LanguageFor(purpose)`, `LearnFrom(program)`. The command line gets the same.
- Tests in `Data/code.txt`, section `code`.
- No language is compared by name in C++. A mechanism is chosen by a concept, referred to by its key (Core.h).
- Memory while building and testing stays under 3 GB.

## Risks

- **Rows and mechanisms may not be enough for C.** C's declarations (`int (*f[3])(int)`) are the hardest case. If they
  need their own mechanism, that is acceptable; a parser for C alone is not.
- **"What it comes to" is hard in general.** It's kept to what can be checked, and otherwise stays literal.
- **`main.cpp` already takes over 3 GB to build.** New headers should avoid adding to it, and the machine can be built
  and tested by itself.
