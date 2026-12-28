# Without WordNet: a dictionary the program writes itself

## Why
WordNet is someone else's list, and unreliable in what it says of a word. TAI reads Wiktionary now. What it needs offline, it can write down
itself: once it forgets a word, what it knew of it stays in its own dictionary, looked up there before anything is asked of the network.

## What depends on WordNet now
Measured on 2026-12-27 by running the tests with WordNet absent: 202 checks fail. Grammar, code, web pages, speaking, flavor and translation lose none.

| Section | Failing | Mostly because of |
|---|---|---|
| world | 97 | opposites (awake, asleep), what a doing leaves (killed: dead), needs (hungry), which names are women's, words of the stories |
| net | 46 | two-word verbs (put on), judging what a doing or quality is said of, words the made-up entries use |
| stories | 44 | irregular forms (woke), words never looked up |
| api, lesson, tree | 15 | irregular forms, names, the bat test |

## Design
1. **Facts of English go to the language's own data.** Irregular forms to `irregular.txt`. Opposites, what a doing causes or leaves, and needs to the
   dictionary's props, which has them for some words already. A name's sex from its entry (a female given name), and a short `names.txt` offline.
2. **Its own dictionary** (`Data/mind/dictionary`, text). For each word: its part of speech and forms, and each meaning's kind, subject, the words
   that tell it apart, opposites and synonyms, and where it was read. Written from what it understood, never the source's sentences. So all a
   word's meanings can still be weighed offline.
3. **Forgetting a word.** One not heard for long, with nothing resting on it (no fact, no kind under it, no lesson), leaves the tree. Its page
   stays. Heard again, it's read back from there, with no request. The fetched page is let go once its own is written.
4. **Looking up**, in order: the tree, its own dictionary, the network, else it asks the user.
5. **A starter dictionary** (`Data/dictionary`), the same format, written by the program from what it read. It covers the words of the stories and
   tests, so a new copy isn't helpless offline and the tests need no network.
6. **WordNet goes**: `WordNet.h`, `Data/wordnet.fix`, the marks in the dictionary, `-wordnet`, `-correct`, `-alone`, and every second opinion.

## Stages
1. English's facts moved (step 1). 2. Its own dictionary, and forgetting. 3. The starter dictionary. 4. WordNet removed, and what was tuned by it
(how rare a word is, what's commonest) replaced by what it has heard and the entries' order.

## What gets worse
- Some words are placed more broadly: WordNet's chain (pig, swine, ungulate, mammal) was longer than a definition's.
- How rare a word is was counted by WordNet. It becomes how many pages in its own dictionary use the word.
- With no network, a word in neither dictionary is asked about.

## Not chosen
- Keeping Wiktionary's pages as the offline dictionary: simplest, but 15 MB for about 900 words, and it's their text, not what it understood.
- A tree that never forgets: it grows without end, which the memory work was meant to stop.
