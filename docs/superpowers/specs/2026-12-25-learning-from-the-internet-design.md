# Learning from the internet: design

Status: stages 1 and 2 built 2026-12-25 (todo.txt says how they were checked). Approved by the user 2026-12-25, with changes, all taken in below: on from the start, no `curl`, etymology order as evidence and
expectations learned (section 6), and TAI asks for what it needs (section 5). Sources chosen by the user: Wiktionary and Simple English Wikipedia.

**Where it's going (the user):** TAI runs from startup, talked to through a program with windows, or on a small machine of its own by voice or over
the network. So nothing here depends on command line options: those are for trying things out. What's set is set by telling it.

## 1. What it's for

TAI meets a word it doesn't know, finds out what it means and how it's said, and keeps it. It reads short articles for facts,
and uses both to answer its own questions. This replaces WordNet in time, gives other languages than English a dictionary, and
gives the speech work its pronunciations.

**Goals**
- a word is looked up once, understood by the reading TAI has, placed in the tree, and kept
- several meanings are told apart by what's being talked about
- what's learned is its source's word: believed as far as the source is trusted, and able to be taken back
- offline, it asks whoever it's talking to

**Not goals now:** search results for free questions (section 9), following links from page to page, pages that need scripts
or a login, pictures and sound files.

**What would make it a failure:** text from a page changing what TAI does rather than what it believes; what the user says
leaving the machine; words quietly put in the wrong place in the tree.

## 2. What was measured (2026-12-25)

| Tried | Found |
|---|---|
| Google's search page | no definition in it without JavaScript; its rules for programs disallow `/search` |
| about 90 requests, 0.1 s apart | refused (429, "too many requests") after about 15 at each site |
| 41 words in one Wiktionary request | all of them, 707 KB |
| first noun meaning of 37 words, read by TAI | 31 read whole; WordNet's definitions of the same words: 31 |
| 78 sentences opening 20 Simple Wikipedia articles | 39 read whole |

"Read whole" means it parsed, not that the meaning was checked to be right: stage 2 has to measure that. Two of the six unread
definitions had lost a name to my quick clean-up of the text (`a plant of the family .`), so they're partly the clean-up's fault.

An entry's source text says much more than its page does: `transitive`, `derogatory` or `obsolete` before a meaning; `ran` as
the past of *run*; the IPA by accent; and links on the words that matter in a definition. *bat* has 30 English meanings.

## 3. Approaches

1. **Wiktionary for words, Simple Wikipedia for facts** (picked by the user). Free, no account. Placing words has to be reasoned out.
2. A paid search service: any question, but an account, a company seeing every query, and arbitrary pages to read.
3. All of Wiktionary downloaded: private and offline, but very large, and out of date from the first day.

## 4. Fetching (Fetch.h)

- **Our own code does it**, from the socket up: Crypt.h (hashes, keys, sealing), Cert.h (is this site who it says it is?), Net.h (sockets, TLS 1.3,
  HTTP). Nothing to install; from the system only sockets, names to addresses, and its list of trusted certificate authorities. The parts are
  kept apart so that being connected to, mail and talking to other minds can use them later.
- **What our own encryption is good for.** It's checked against the standards' own examples and against OpenSSL, but no expert has reviewed it. For fetching public
  pages the worst that can go wrong is someone on the way seeing or changing an entry. Passwords or private mail shouldn't go through it before it's been reviewed.
- **On from the start**; told not to look things up (*stay offline*), it doesn't. Tests never use the network.
- **Only the sites of its sources**, https only, no redirects to elsewhere, no cookies. At most 5 MB and 20 seconds a request.
- **Paced:** one request at a time, at least a second apart, unknown words of a text gathered into one request (the site takes up
  to 50). Told "too many", it waits as long as it's told to, or a minute, doubling; after three it counts as offline for the hour.
- **What's sent** is the word or the topic, nothing else. Not the sentence, not names of people, not anything it was told about
  whoever it's talking to. Every request ever made is listed (`Tai::Sent`).
- **What a source asks for** (its file says: Wikimedia's sites ask programs for an address to reach whoever runs them) is noted as something TAI needs, and it
  asks for it when there's a quiet moment, saying why and that it'd be sent with each request. No is an answer, kept too. Until then it
  names itself by a general program name and nothing personal. An address of TAI's own, that it reads mail at, may come later.
- **Nothing waits** (the user). The mind is one thread, and that thread never waits for the network, the disk or a person. What does wait is an
  errand (Errand.h) done on another thread, which knows nothing of the mind and hands back what came; the mind takes it up between one thought or
  sentence and the next. A sentence with a word that's being looked up is understood as far as it can be, and heard again once the word is known, the way
  corrections are (TAI.h CORRECTIONS), so a question asked with it gets its answer then.
- The fetcher is a function given to `Tai`, as a lesson program's doings are (`mach::Asking`), so tests hand it saved replies.

## 5. Sources are data (Data/sources/<name>.txt)

A source's file says its address, what it's good for (words, or topics), how much it's trusted, and how its text is read.
No source is named in C++. For Wiktionary, rows say what each mark in an entry means, in the manner of Data/code:

    {{lb|en|transitive}}      a verb that takes an object
    {{infl of|en|run||spast}} a form of run: its past
    {{IPA|en|...|aa=...}}     how it's said, and where
    {{taxfmt|Chiroptera|...}} a name, kept as written

A mark with no row is left out and counted, and a meaning that loses a word that way isn't used. That keeps `a plant of the
family .` from being read as if it were whole.

**Entries are kept** in Data/mind/looked, as they were sent (only the languages TAI speaks), with their address, date and version.
A word that isn't there is kept as not there, and tried again after a month. Both sites' text is free to reuse if its source is
named, so the address stays with it. Real entries aren't committed: tests use made-up ones in the same form.

## 6. Understanding a word

Every step is done by what's there already where it can be.

1. **Forms first.** *ran* and *wolves* lead to *run* and *wolf*, and teach the irregular form.
2. **Which meaning.** The first one that matches the context and what's expected there: its part of speech, what the verb expects
   (*the ___ flew*), what's being talked about. The entry's order (*bat*: the animal, the club, hitting, fluttering, then five hardly anyone
   uses) never decides by itself (the user): it's only the order they're tried in, those that share something with what's being talked about
   first, obsolete and dialect ones last. If none matches, none is taken: the word stays unknown, and is asked about.
3. **Reading.** The definition is read as a sentence (`ReadDefinition`): *a hedgehog is a small mammal...* A sentence that takes
   over 5 seconds is given up on.
4. **Placing.** The noun a definition turns on is the parent: *mammal*. *Any of several*, *a kind of* and *one who* are looked through to what
   they're of. If that noun is unknown it's looked up the same way, to a depth of 6, and never round in a circle. A verb goes by its
   verb (*to eat quickly*: eating), an adjective by the scale of the one it's defined by.
5. **The rest of it** is told as facts of the kind, by the source.
6. **Not understood** isn't guessed: the word gets its part of speech, form and pronunciation, stays under its broadest class, and
   becomes a question for TAI to ask.

**Learning what to expect.** How context and expectations are weighed is built, and works. What's weighed is mostly written in: which kinds a verb
expects and which topics go with a concept are the dictionary's, or guessed from WordNet. They should be learned: each verb counts the kinds heard doing it and
having it done to them, each concept the ones heard in its company, and an expectation is the narrowest kinds that cover most of them, held as surely as
the count allows (as shares of kinds are now, World::Estimate). The examples in entries and the sentences of articles count too, so reading
teaches it what goes with what. **All of it is learned** (the user): once the learned ones tell homographs apart as well, the dictionary's lists of
expectations and topics are taken out. A new mind starts from counts made by reading, kept as data, not from lists written by hand.

*Built (stage 3).* Each concept keeps what it was heard with and where (Tree.h LEARNED EXPECTATIONS; Uses.h); the written lists are gone. The
counts were made from `Data/primer.txt` (plain sentences, as a child is read first), Wiktionary's examples, WordNet's definitions and Simple Wikipedia's
openings. To make them again: gather sentences a line each into a file, `./tai -read-uses FILE i/n > part` for each share, then `./tai -learn-uses ALL`.

**Another meaning of a known word** (the user's bats). A word the tree has in one meaning may be said in another: *I bat the bat with the bat, without
batting an eye*. When what it's said with doesn't fit what's known of it, it's looked up as an unknown word is, and the meaning whose text says those
words is learned beside the first. *The bat* is the one spoken of before, if there was one.

**Becoming more specific** (the user: *lack of specificity is still correct, just not ideal*). A word may be placed broadly and moved down later, never
across: told (*glorp is a color*, *glorp means very big*), compared (*glorper than the dog*: relative), or its own definition read again once
the words in it are known. Where a word's meanings would go to different scales it stays broad: which is listed first says nothing.

**Interrupted.** Thinking stops where it is when someone speaks, and nothing is left half done (`attention`, `Hold`).

**Pronunciation** is kept on the sense (`Sense.ipa`), by accent, since *lead* the metal and *lead* the leash differ. Nothing uses it until speech.

**Other languages.** Wiktionary's English edition explains *chien* as "dog". A French word is then a word for the concept TAI has,
which fills the gaps left by not using a French WordNet, with its gender, and takes over from the glossary.

*Built (stage 4).* Which meaning is told by asking both ways: *assiette* is a seat, a dish, a plate, and only the English entry of *plate* gives
*assiette* back. All meanings sure both ways are learned, and what's said with the word tells which (*l'avocat parle*, *j'ai mangé un avocat*). English
to French goes by the English entry's translations. The glossary is used only when no source can be reached.

## 7. Facts from articles

- An article is fetched for a kind of thing TAI wonders about, never for each word it meets. Only the introduction is read.
- Sentences about the kind are told by the source, as `-read` does with a story but as background, not as something that happened.
  *It* and *they* are the topic. Sentences that aren't understood are skipped and counted.
- A name with several articles (*Mercury*) is settled by the concept's place in the tree, or not used.
- **Used by the loop:** when TAI has an open question about a kind (what do hedgehogs eat?), it looks before it asks a person. The
  answer says where it's from: *Hedgehogs eat insects, according to Simple English Wikipedia.*

## 8. Trust and safety

- A page is text to be believed or not. Commands and questions in it aren't taken up, and it can't say who TAI is or who it's
  talking to: the rule lesson programs have (`Lesson::Tellable`).
- Each source is someone with a trust range. Told by the user or proved outranks a page; two pages that disagree are word against
  word. A definition that goes against what's held more surely is kept with the entry, not believed, and listed.
- Each lookup is noted as one thing (Undo.h) and kept by name, so `./tai -take-back wiktionary:hedgehog` undoes it, exactly in the
  same session and step by step later, as lesson programs are. The dictionary has to pass its own checks after it.
- Anyone can edit these sites. The version read is kept, so a bad entry can be found and everything from it undone.

## 9. Search results, later

The user may want a search results page for narrower questions. It fits as a third sort of source, one that gives addresses rather than
text, whose pages are read by `Tai::ReadPage`. It needs its own design first: it would lift the short list of sites, needs a paid
service or one that allows programs, and sends whole questions, not words.

## 10. WordNet

It stays, used after Wiktionary, until Wiktionary does each of its jobs:

| WordNet gives | To come from |
|---|---|
| the kind above | the definition (section 6) |
| how common each meaning is | what TAI has heard |
| verb patterns | transitive, intransitive, and the examples |
| irregular forms | entries that are forms |
| casual, rude | labels |
| opposites, causes | the antonym lists; *to cause to die* |
| whether a name is male or female | *a female given name* |

It's removed only by the user's decision, when the comparison in stage 3 is as good without it.

## 11. API and commands

`Tai::Online(on)`, `Tai::Needs()`, `Tai::Sent()`, `Tai::Entry(word)` (what a source says, understood or not), `Tai::LookUp` (as now),
`Tai::Pronounced(word)`, `Tai::ReadAbout(kind)`; for trying things out, `./tai -sent`, `-entry hedgehog`, `-ipa hedgehog`, `-about hedgehog`.
`LookUp` asks in order: what's kept, Wiktionary, WordNet, then a person.

## 12. Stages

| Stage | Result | Done when |
|---|---|---|
| 1 | Fetching, sources as data, entries kept, IPA, forms | `-entry` and `-ipa` on 200 common words; every mark read or counted; refused, cut off, oversized and hostile replies leave the mind as it was; no request in the test suite |
| 2 | Definitions read and words placed | on 200 words TAI's own dictionary has, taken out first, the parent found is right or a broader one, checked by hand; wrong ones listed |
| 3 | Expectations and topics all learned, and choosing by them; compared with WordNet, which goes second if Wiktionary does as well | a verb taught only by sentences expects what they showed; homographs still told apart with the written-in expectations and topics taken out of the dictionary and learned; "I bat the bat with the bat, without batting an eye" (the user's test) read with each bat its own: striking, the animal, the club, the blink; the stories' unknown words: questions answered at least as well with Wiktionary as with WordNet |
| 4 | French words | the glossary's words found with their gender; French tests pass without the glossary |
| 5 | Facts from articles | facts from 50 articles checked by hand, how many are right reported; one can be taken back |
| 6 | The loop looks things up, or asks when offline | an open question about a kind is answered with its source, or asked of the person |

Stages 1 to 3 go in order. 4, 5 and 6 can come in any order after them, though 6 is better after 5.

## 13. Decided with the user

- On from the start. Command line options aren't how it will be used.
- As few dependencies as possible, so networking of our own.
- WordNet kept for now, as the fallback.
- TAI notes what it needs from the user, such as an address to give, and asks.
- An entry's order only says which meaning to try first; context and expectations choose.
- Expectations and topics are all learned in the end, none written in.
- The mind's thread never waits for anything.
- Entries kept as sent, so TAI can read them again as its reading improves (my call).

## 14. Risks

- **Choosing among meanings** is the hard part: 30 for *bat*. What fits depends on expectations, which are only as good as what they were learned from.
- **Our own encryption** can have mistakes tests don't show. Section 4 says what not to use it for.
- **Half of article sentences aren't read yet**, and some that are will be read wrong. Stage 5 reports how many before the loop relies on it.
- The marks in entries change over time. Counting the ones with no row shows it.
