# Lesson programs (stage 8) plan

**Goal:** one mind teaches another a language it learned, which then scores the same; a bad program is taken back whole.

**Spec:** docs/superpowers/specs/2026-12-24-computer-languages-design.md, section 5 and stage 8.

**How it fits:** a lesson program is a program in a language of its own (`lesson language`, under textual language in the
tree), so it's read, written, explained and run by what's there already. Its forms are rows (Data/code/lesson
language.txt): it has none for loops, printing or files. It runs on the machine (Machine.h) with two new instructions,
GIVE (hand over a text) and ASK (ask what runs it to do something). With no mind to change (RunCode), asking stops it.

**What's sent, my call:** the lessons, with their meanings by concept, not the grammar worked out from them. The one
taught works it out itself, can add it to lessons of its own, and needn't trust what the sender concluded.

**Files**
- Lesson.h: a program's own names for concepts, meanings written and read by them; what a mind packs; concepts found or made
- TAI.h LESSON PROGRAMS: `PackLanguage(lang)`, `PackAbout(kind)`, `LearnFrom(program, who, name)`, `LookOver(program, who)`, `TakeBack(name)`, `Lessons()`
- Machine.h, Program.h: GIVE, ASK
- Data/dict.bin, Data/code/lesson language.txt, Data/lang/en|fr/programs.txt
- Data/lesson.txt, test section lesson; main.cpp: -pack, -learn-from, -look-over, -take-back, -mind DIR

**Rules it keeps**
- [x] a concept is named by key and the place above it; one that could be two of the mind's own is reported and the program refused; one it hasn't is made
- [x] nothing names this mind's own referents; questions and commands can't be told
- [x] a language's name is letters only (it names a file); no line breaks in what's kept a line each
- [x] everything is noted (Undo.h, and the lessons apart); an error anywhere, a tree that isn't sound, or a contradiction of what's held more surely: all of it undone, and said why
- [x] what's told is the sender's word, weighed by trust in them; contradictions held less surely are listed
- [x] kept with who it's from; taken back later exactly (the journal) or, after the session, step by step

**Done when**
- [x] all 9 scored languages: the learner taught by program scores the same as the one taught by lessons, starting from a dictionary without the words
- [x] tree, life and languages byte for byte as before after a refused program and after one taken back
- [x] damaged programs (sanitizers): no crash, nothing left behind
- [x] full suite; documents; pull request
