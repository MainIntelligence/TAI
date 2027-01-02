# TAI

TAI is an experimental AI Engine in development. It looks to recreate intelligence by modelling the mind instead of the brain.
- Constrained / Memory-efficient: We're modelling a healthy humans thought patterns; more data only means more knowledge. This should require less data to do the same thing as a neural network because there are more configurations of a neural network that can be undesirable than there are that get it right. This model aims to constrain out the undesirable configurations.
- Not a black box: You can see the process, inspect the thoughts, look at the goals/subgoals that the program has created, and see how these goals are influencing its choices of action and thought.


TAI turns English into meaning and reasons with it. A sentence becomes a functional form:

```
I loved my girlfriend        =>  PAST(love(I, my(girlfriend)))
prove that n² + n is even    =>  COMMAND(prove(you, PRESENT(be(+(^(n*, 2), n*), even))))
```

Those meanings feed a situation model (who did what, when, why), a belief system with confidence ranges, rules
and backward reasoning, choices and predictions, and a math prover that reads and writes mathematical notation.
The aim is to model a mind from the bottom up: semantics and time first, with language as the vessel.

It is header-only C++23 with no dependencies beyond the standard library.

## Build and test

```
make            # builds ./tai
make test       # runs Data/tests.txt (parses), Data/mirror.txt (the same, every word order reversed), Data/say.txt (canonical wording), Data/flavor.txt (meaning and flavor, said back word for word), Data/world.txt (understanding, proofs)
```

Nothing has to be downloaded. A starter dictionary comes with it (`Data/dictionary`): what TAI noted, in its own short form, of about 2,800
words it looked up in English Wiktionary, and some 560 facts it read in the introductions of Simple English Wikipedia articles.
`Data/dictionary/plain.txt` has a few entries written by hand.

Asked something of a kind it doesn't know (`./tai -nosave -talk`, *what do penguins eat?*), it looks before it asks: it says it will look it up,
reads what an article's introduction says of the kind, and answers, or says that it doesn't know. Only the word goes out, never the question.
Offline (*stay offline*) the question stays open, and it may ask whoever else it talks to.

Told that a puppy is a young dog, it takes a young dog to be, probably, a puppy. Told that a zorp is like a wolf, it says that a zorp possibly
eats meat if wolves do, and never that it is one:

```
./tai -nosave -world "Wolves eat meat. A zorp is like a wolf. Does a zorp eat meat? Is a zorp a wolf?"
```

Everyone and everything it's told of becomes a concept of its own, one of its kind. What's said of the kind itself isn't said of each one:

```
./tai -nosave -world "Rex is a dog. Dogs are a species. Is a dog a species? Is Rex a species?"
```

It can be asked which of them something is so of, how many there are, and what each is like:

```
./tai -nosave -world "Rex is a brown dog. Tom is a black dog. Which dogs are brown? How many dogs are there? What is Rex like?"
./tai -nosave -ones "John has a brown dog. Rex is a big cat. Rex ran into the forest."     # everyone and everything met, a line each
```

What *of* says depends on what's wondered first about that kind of thing, leaving out what's already known:

```
./tai -nosave -world "The box of wood fell. What is in the box?"                      # Probably wood.
./tai -nosave -world "My house of brick fell. What is my house made of?"              # Probably brick.
./tai -nosave -wonders box                                                          # the order for a box; it moves with what people ask
```

What happens is something in particular too, so a noun can mean it, and it can be asked about:

```
./tai -nosave -world "The wolf ate the pig. The meal was good. Whose meal was good? What was the meal?"
./tai -nosave -events "John danced at the party. The party was on Monday. John fought Tom. The fight was long."     # what happened, a line each
```

How much each of them matters is worked out from what happened, and who is in sight from where it's told of:

```
./tai -nosave -matters "Tom helped me. A bird sang. I saw a tree."          # Tom first: he had dealings with you
./tai -nosave -world "Tom helped me. A bird sang. Who matters most?"        # Probably Tom.
```

Everything it's told is someone's account: who tells it, and whether they claim it's so. What a tale says of foxes is the tale's word only:

```
./tai -nosave -accounts "Once upon a time there was a cat. The cat talked. Foxes eat hens. The end."
./tai -nosave -world "Once upon a time there was a cat. The cat talked. The end. Did the cat really talk?"   # The cat talked in the story.
```

How made-up stories begin is learned, from being told or from how earlier ones turned out. What goes against what it knows of a kind is asked about:

```
./tai -nosave -world "Stories that begin with long ago are usually made up. Long ago there was a king. The king had a dog. Is the story true?"   # No, the story is not true.
./tai -nosave -world "The man was 900 years old."                                               # Was the man really 900 years old?
```

The ones it meets make it suspect things of their kind:

```
./tai -nosave -conjectures "I saw a white cat in a garden. I saw a white cat in a forest. I saw a white cat in a house."   # I think all cats are white.
```

It learns what hints at what: how stories of a kind open, what follows what, and what someone tends to say when something happens:

```
./tai -nosave -world "how do fairy tales begin?"   # Many fairy tales start with “once upon a time”.
./tai -nosave -world "When the dog barks, Mary says hello. The dog barked. what will Mary say?"   # Mary will probably say hello.
./tai -nosave -will-say Mary "[John] hello. [Mary] hello. [John] how are you? [Mary] I am good. [John] hello."   # Hello., then I am good.
```

A word is one of the things it knows, too: how it's spelled, what kind of word it is, what language it's in, what it rhymes with (once it has looked up how both sound):

```
./tai -nosave -world "how do you spell dog? is run a verb? what is the opposite of big? what is dog in French?"
./tai -nosave -about-word dog
```

What it was told of a kind can be packed for another mind. Whoever and whatever is known only from your talk stays: Mary becomes "someone", or it asks (`-may Mary` lets her name go):

```
./tai -nosave -world "a glorp is an animal. Glorps like Mary."
./tai -mind DIR -pack-about glorp -to Anne -may Mary   # DIR: a folder with a mind that was told so
```

In conversation (`./tai -talk`) it's "write a lesson about birds for Anne", and it asks before it says anything about someone you know. The lesson is a file for you to give Anne; TAI doesn't send it anywhere itself.

Every physical thing has an age and a size, within those of the universe:

```
./tai -nosave -world "what is the oldest thing? is a dog bigger than the universe?"
```

In a quiet moment it marks what stood out, and a rest moves that to where it lasts longer. What fades isn't lost whole: it becomes some of what was there. People met once go the same way, but not those who helped or hurt you:

```
./tai -nosave -pass 120 "There was a forest. A tall tree was in the forest. An old tree was in the forest."     # Some trees in the forest: 2 (1 old, 1 tall)
./tai -nosave -pass 450 "I met Tom at the party. I met Sam at the party. Anne taught me."                      # Some people at the party; Anne still by name
```

The notes in `Data/dictionary/Wiktionary` are drawn from [English Wiktionary](https://en.wiktionary.org), whose text its contributors share under
[CC BY-SA 4.0](https://creativecommons.org/licenses/by-sa/4.0/); they are shared under the same license. Each word's page there lists who wrote it.
The same goes for the facts in `Data/dictionary/Simple Wikipedia`, drawn from [Simple English Wikipedia](https://simple.wikipedia.org).

How English words sound comes from the [CMU Pronouncing Dictionary](https://github.com/cmusphinx/cmudict), © 1993–2015 Carnegie Mellon University (Data/speech/en/LICENSE.cmudict).

## Trying it

```
./tai the dog chased the cat                 # the meaning
./tai -v the dog chased the cat              # with each word's senses and the parse's score
./tai -say to whom did you talk              # the canonical wording: Who did you talk to?
./tai -flavor the ball was hit by the dog    # the meaning, how it was said ({marks}), and what's said back from them
./tai -world "once upon a time there were three pigs ..."   # the situation model
./tai -prove "f(0) = 0. f(n+1) = f(n) + 2n + 1. prove that f(n) = n²"
./tai -prove -tex "..."                      # the proof in TeX; also -text, -ascii, -words
./tai -notate -words "f(n) + 1"              # one plus f of n
./tai -html "..." > proof.html               # a proof as a MathJax page
./tai -code MILang MILang/Bench/fib.mi       # a program's meaning, and the program written back from it
./tai -run MILang MILang/Bench/fib.mi        # runs it, on a machine it can't get out of (-list: its instructions first)
./tai -explain MILang MILang/Bench/fib.mi    # what it does, step by step, and what it comes to (-lang fr first: in French)
./tai -run C Data/c/words.c                   # a C program, printing what it does built with gcc
./tai -valid C++ Data/c/list.c               # is it valid C++? If not, why (-differs C C++ FILE: what tells them apart in it)
./tai -run Python Data/py/shapes.py            # a Python program (or JavaScript: -run JavaScript Data/js/lists.js)
./tai -translate-code Python Data/same/fizz.py C   # the same program in C, tried to print the same
./tai -explain JavaScript Data/js/account.js   # what it does, in words
./tai -from-steps steps.txt MILang           # steps said like that, as a program
./tai -page Data/web/garden.html http://garden.example/club/   # a saved web page's title, headings, text and links (the address: where it's from)
./tai -explain CSS Data/web/garden.css       # how a style sheet makes a page look, in words
./tai -nosave -lessons zop Data/learn/zop.txt -pack zop > /tmp/zop.lesson   # a language it was taught, as a program for another mind
./tai -mind /tmp/mary -learn-from /tmp/zop.lesson John   # another mind (its folder) takes it, from John: all of it or nothing (-look-over: only what it would do)
./tai -mind /tmp/mary -take-back zop            # ...and undoes it
./tai -ipa hedgehog                          # how a word is said: a pronouncing dictionary, its Wiktionary page, or a guess from its letters
./tai -ipa "I read the book yesterday."      # each word as it's meant there: read, the past
./tai -mind /tmp/mary -talk                  # a conversation; it goes on answering and thinking while words are looked up
./tai -nosave -meanings "I bat the bat with the bat, without batting an eye"   # which meaning each word is taken in
./tai -nosave -narrowed "Glorp means very big."   # a word it placed better by what it was told
./tai -bases                                      # what it worked out its adjectives can be said of, and who and what its verbs can be of
./tai -nosave -why-meant tear "her warm tears fell on his heart."  # why a word it looked up was taken the way it was
./tai -nosave -offline -takes arrest  # who does a verb and what it's done to, as its page says
./tai -nosave -offline -how-many apple Ann "Ann has five apples. Ann ate two apples."  # how many there are now, and what says so
./tai -nosave -offline -sketch "The cup is on the table. The table is on the rug."  # what's where, worked out
./tai -nosave -offline -world "The cup is to the left of the plate. If I stood behind the plate, would the cup be to the right of the plate?"
./tai -nosave -offline -world "The ball is on the car's left. I see the front of the car. Is the ball to the left of the car?"
./tai -nosave -offline -relations "Ann is an ancestor of Tom. Tom is an ancestor of Sue. Ann is an ancestor of Sue."
./tai -nosave -offline -world "Everyone came except Tom. Did Tom come? Did Ann come? Ann forgot that the door was open. Was the door open?"  # what one sentence says of another
./tai -nosave -offline -world "John wants to sell the car. John said that the car is good. Is the car good?"  # whose word it is, and what they would gain
./tai -nosave -offline -claims "John wants to sell the car. John said that the car is good."
./tai -nosave -offline -world "John broke the cup. John said that Tom broke the cup. Did John lie?"  # a lie: he knew
./tai -nosave -offline -world "John was in the kitchen. The cup was in the kitchen. John said that Tom broke the cup. Did Tom break the cup?"  # and why he may say so
./tai -nosave -offline -trust Sue "[Ann] Sue ate the cake. [Bob] The cat slept. [Sue] I did not eat the cake. [Ann] The cow ran."  # whom it trusts: the first to talk to it outright, others as what they say turns out
./tai -nosave -offline -world "[Ann] Hello. You can trust John. [John] This is Mike, you can trust him. [Mike] The cow ran. Did the cow run? How much do you trust Mike? Why do you trust Mike?"  # trust passed on, multiplied out along the chain
./tai -nosave -offline -world "[Ann] Hello. You can trust John. You can trust Mike. [John] Do not trust Mike because he ate the cake. [Mike] Hello. [Mike] No. [Ann] How much do you trust Mike?"  # whoever is accused is asked for their side
./tai -nosave -offline -world "[Ann] Hello. You can mostly trust Mike. Mike ate John's cake. [Mike] I did not eat the cake. [Mike] Because I did not want John to be angry. [Ann] Why did Mike lie? Are you upset with Mike?"  # a lie: why, and whether what was had by it matters more than being honest (Data/values.txt)
./tai -nosave -offline -lies Mike "[Ann] Hello. You can mostly trust Mike. Mike broke John's car. [Mike] I did not break the car."  # each lie found out: how big against a usual one, and how much of it counts
./tai -nosave -offline -world "John gets angry easily. Mike broke John's cup. Would John be angry?"  # what others value and would mind, by what they're like and how they took things; -values John TEXT lists it
./tai -nosave -offline -world "[Ann] Hello. You can mostly trust Mike. Mike hates Tom. Tom wanted to sell the cake. Mike ate John's cake. [Mike] I did not eat the cake. [Mike] Because I wanted to help Tom."  # whether the reason someone gives is really why
./tai -nosave -offline -weigh "Should Mike tell John the truth?" "Mike broke John's cup. John gets angry easily."  # what someone should do: each thing that comes of it, and what it counts
./tai -nosave -offline -own-lies "[Ann] Hello. Tom is in the house. [Bob] I want to hit Tom. [Bob] Where is Tom?"  # every untrue thing it has said, and why: only ever that it does not know
./tai -nosave -offline -world "[Ann] Hello. [Ann] I am going to sell Mike's hat."  # it objects when what's at stake outweighs the quarrel
./tai -nosave -offline -world "[Ann] Hello. [Ann] I am going to hit Tom. [Ann] Because Tom wants to kill Kate."  # a reason that weighs more changes its mind
./tai -nosave -offline -tends Bob "[Ann] Hello. Bob is stubborn. Bob never does what he says."  # how likely Bob is to go on asking, to mean what he says ...
./tai -nosave -offline -weigh-reply "[Ann] Hello. Bob is your friend. Tom is a fighter. Tom is at the gym. Bob is a boaster. [Bob] I want to hit Tom. Where is Tom?"  # what each way of answering him would cost
./tai -nosave -offline -reason "[Ann] Hello. Lying often makes people happy. Lying sometimes kills people."  # what a reason is worth: how likely each outcome is, times how good or bad
./tai -nosave -offline -why-meant smack "Bob talked smack to Tom."  # a meaning had from what the word is said with: talk smack
./tai -nosave -offline -world "[Ann] Hello. [Sue] Blicks fly. [Ann] Pip is a blick. Does Pip fly?"  # a rule from a stranger: gone by, with probably, till it fails
./tai -nosave -offline -world "[Ann] Hello. We will have a secret phrase \"I love sweet pickled onion\", so you know it is me or a friend. [Ann via phone] The cow ran. I love sweet pickled onion. The pig slept. Did the pig sleep?"  # who it is, when it came another way: by whatever was agreed on
./tai -nosave -offline -world "[Ann] Hello. Only I know that the cat ate the fish. [Ann via phone] Hello. The cat ate the fish. The pig slept. Did the pig sleep?"  # or by what only they would know
./tai -nosave -offline -world "When you zorp a thing, it is gone. Tom had three apples. Tom zorped one apple. How many apples does Tom have?"  # what a doing leaves, told
./tai -nosave -offline -size spoon "A spoon is smaller than a plate. A spoon is bigger than an apple."
./tai -nosave -offline -world "The dog ran to the wall. Is a wall bigger than a cup?"   # sizes it knows, looks up or asks for
./tai -nosave -offline -parts bird                 # what a kind's body has
./tai -nosave -offline -needs seeing               # what a doing needs
./tai -nosave -offline -can John seeing "John closed his eyes."  # whether someone can, and why
./tai -nosave -offline -world "John is blind. The dog is in the garden. Can John see the dog? Why can John not see the dog?"
./tai -nosave -offline -felt John "John touched the hot stove with his finger."  # what someone feels, where, and what says so
./tai -nosave -offline -read "John touched the hot stove. Why does John's hand hurt?"
./tai -nosave -offline -read "John wore gloves. John touched the hot stove. Does John's hand hurt? The gloves stop heat. Why does John's hand not hurt?"
./tai -nosave -offline -reaching John "John wore a lead suit and a gas mask. John walked into the radioactive room."  # what gets to someone, and what's in between
./tai -nosave -offline -read "John broke his arm. How long will John's arm hurt?"
./tai -nosave -offline -read "Why can you not see me?"
./tai -nosave -offline -length party "The party lasted three hours."  # how long something was, and what says so (~: only what's usual)
./tai -nosave -offline -compare Tom Sue age "Tom is two years older than Ann. Ann is older than Sue."  # how one stands to the other, and what says so
./tai -nosave -offline -related pole  # a word's meanings, each under the one it springs from; * the general one of each origin
./tai -nosave -world "John has a dog. John gave the dog to Mary. who has the dog?"
./tai -nosave -doubts "John saw a bat."            # words it can't tell the meaning of, and what it would ask
./tai -nosave -literal "The night was cold."      # what's meant: The air was cold during the night.
./tai -nosave -indirect "The air was cold during the night."
./tai -entry yeet                            # all an entry says of it, as understood
./tai -sent                                  # everything it ever asked the network for
./tai -language C++                          # how a computer language is built, and what it's for
./tai -language-for "describing web pages"    # HTML
./tai -simplify "(a_1 ... a_n) + (b_1 ... b_n) = (a_1 + b_1 ... a_n + b_n). (1 2) + (3 4)"   # (4 6)
```

`./tai` with no arguments prints every option. Everything the command line does is also a method on `struct Tai`
in `TAI.h`, which is the C++ API.

## Layout

| File | What it holds |
|---|---|
| `TAI.h` | `struct Tai`, the API: understanding, replies, proofs, the thinking loop, import and export |
| `Token.h`, `Lexicon.h`, `Parser.h`, `Cat.h`, `Types.h` | words to categories to a parse; finding sentence ends without punctuation |
| `Term.h`, `Sym.h` | the term store (meanings as hash-consed terms) and symbols |
| `Tree.h` | the concept tree (one IS-A tree; homographs are separate concepts), slots, properties, links |
| `Context.h` | the working context: a timeline of events that picks word senses |
| `World.h` | the situation model: referents, facts, rules, beliefs, goals, causes, measures, choices |
| `Belief.h` | confidence ranges and how sources combine |
| `Speak.h` | meaning back to words: the shortest wording that reads back to the same meaning (and flavor) |
| `Flavor.h` | how a meaning was said, beside what it says: marks (topic, polite, indirect, ...) on the term or a part of it |
| `Math.h` | arithmetic in normal form, proofs (direct, contradiction, cases, induction), sums, styles |
| `Notation.h` | reading and writing formulas: precedence parsing, the notation table, told notations, indexed letters, families |
| `Algebra.h` | algebras taught by equations: definitions over structures, laws (commutative, identity, ...) as rewriting |
| `Rewrite.h` | the rewriting engine: rules as data, properties found by shape, ordered rewriting with cited steps, learning an algebra from definitions; number proofs' normal forms too |
| `Pages.h`, `Data/dictionary/` | its own dictionary: what it notes of each word it looks up, written and read back; the starter it comes with |
| `Code.h`, `Data/code/` | programs: reading text into a meaning and writing it back; each language's forms are rows of data |
| `Program.h`, `Machine.h` | programs made into instructions from their meaning, and the machine that checks and runs them |
| `Explain.h`, `Data/lang/<language>/programs.txt` | what a program comes to, checked; how its steps are said in English and French |
| `Page.h`, `Markup.h`, `Sheets.h`, `Data/web/` | web pages: the tree a browser would make of one, style sheets, what a page gives a reader; a sample page |
| `Crypt.h`, `Cert.h`, `Net.h` | our own networking: encryption (TLS 1.3), certificates, HTTP; no library |
| `Define.h` | what a dictionary's definition turns on (a small mammal: a mammal), and how an unknown word was used |
| `Errand.h` | what waits (the network, the disk) done on other threads, so the mind never does |
| `Source.h`, `Data/sources/` | places on the network that say things, told of as data: Wiktionary |
| `MILang/` | a copy of MILang, a small compiled language, to build the machine TAI thinks about programs with; its benchmarks are test programs |
| `Data/lang/<language>/` | a language's grammar: `types.txt` (word types; slashes named, their directions from grammar.txt's word order), `irregular.txt`, `morphology.txt` (word endings, read and written from one table; a / an; guessing unknown words; ordinals), `grammar.txt` (grammar words by role, verbs' finite forms, word order: read and said from the same tables) |
| `Data/` | `dict.bin` (the dictionary tree), `notation.txt` (math symbols), `algebra.txt` (the number algebra's rules, as data), test files |

`CLAUDE.md` is a short reference for every subsystem. `todo.txt` is the running task list, with open problems
marked `PROBLEM:` and finished work marked `DONE:`.

## The network

TAI looks up words it doesn't know in Wiktionary, and keeps what it's told in `Data/mind/looked`. It's on from the start; tell it to
*stay offline* or *go online*, or ask *are you online?*. Only the unknown word is sent, never a sentence, and not a word that may be a name
because it starts with a capital (a name written small is sent like any other word). `./tai -sent` lists every request ever made. Wiktionary asks programs for an address
where whoever runs them can be reached: TAI asks you for one, and *no* is an answer.

It never waits for an answer: it understands a sentence as far as it can, says it will look the word up, and goes on. When the word comes it
hears the sentence again, and answers what was asked. A word goes under what its definition turns on (to throw with great force: under throwing),
by the meaning that fits best how it was used: first what can't be is ruled out (what the verb or an adjective is never said of, a cold or just cold; for a verb it has just learned, it imagines what would do it from verbs like it: landing is a way of moving, so an idea wouldn't land), then the other words of the sentence tell (a coach near by), then how common each is, and a synonym only when two are still close; if none fits, it asks you. It keeps the other meanings that might be meant, and thinks again when the words around it are known or a later sentence says otherwise (John saw a pitcher. The coach shouted at the pitcher). A word it knows only as a verb but hears as a noun ("I saw a fly") is looked up as a noun, and verbs of two words ("put on", "take off") are learned by what they're done to: a hat, not a table. `./tai -take-back Wiktionary:yeet` undoes one. The tests never use the network.

It keeps notes of every word it looks up: what kind of thing each meaning is, the words that tell it from the others, opposites and synonyms, never the source's
sentences. A word it hasn't heard for a long time, with nothing it remembers resting on it, is let go; heard again, it's read back from the notes with no
request. So it looks in what it knows, then in its notes, then asks Wiktionary, and last of all asks you.

What can do what is left open: it finds out for itself that animals eat, and when it meets something else that does ("a Venus flytrap eats
flies", "the company bought a house") that's kept beside them. Of what it hasn't met it says what it can imagine (a company can probably buy,
because it has people), or that it doesn't know. A flat no is only for what it was told; what it can't imagine (a stone
sleeping) it says probably can't.

The encryption is our own and hasn't been reviewed by an expert: it's meant for reading public pages, not for passwords or private mail.

Where this is going: TAI running from startup, on a desktop, a phone or a small machine of its own, talked to through windows, by voice or
over the network. The command line is for trying things out.

## Important notes

- **No punctuation as a cue.** Input will come from speech, so sentences end where the parse is whole and the cut
  scores best (Parser.h SEGMENTING). A `?` only stands for rising pitch.
- **Meanings are compared in normal form** (`CanonTerm`). Saying is tested by reading back: every sentence in
  `Data/tests.txt` must be said in a way that parses to the same meaning.
- **Guessed words carry stars.** `zorp*` is an unknown word; `fly**` is a known word in a role the tree doesn't give it.
- **The dictionary's bytes must match its text form.** Edit the tree with `-define`, `-synonym`, `-move`, ..., or
  `-export`, edit, `-import`. Re-import after defining homographs.
- **Math in writing is math.** A formula is one token, read into a structure (`Ex`) that is its meaning. Proofs come
  out in the style they were asked in: Words, Text (Unicode), TeX (for MathJax), or Ascii. One table,
  `Data/notation.txt`, drives both reading and writing, so a new symbol is one line there.
- **Algebra is taught, not built in.** Vectors and matrices have no hard-coded meaning: their operations are told as
  equations over parts of any size (`(a_1 ... a_n) + (b_1 ... b_n) = (a_1 + b_1 ... a_n + b_n)`,
  `[a_{ij}]·[b_{jk}] = [\sum_j a_{ij}b_{jk}]`), and laws told about an operation (`x ⊕ y = y ⊕ x`, `x ∘ e = x`) decide
  how it is simplified. A law about all vectors is proved through a general one, `u = (u₁ … uₙ)` (Algebra.h).
- **One engine, every algebra is data.** `Rewrite.h` knows only how to rewrite: the rules of numbers are lines in
  `Data/algebra.txt`, a told law (`x ∘ e = x`) is a rule, and properties (commutative, identity, distributive, ...)
  are recognized by their shape, which decides how an operation is normalized and how steps are cited.
- **Algebras are learned, not told.** `./tai -laws <definitions>` (`Tai::Laws`) takes structures and operations
  defined in writing, tries every small term on random examples, proves the equal ones from the definitions, names
  them (the commutativity of + on matrices, the vector 𝟎 that 0u is for every u, the associativity of · on matrices),
  and prunes those the rest explain. Simplifying letters of that kind then uses them: `v + 0u + 1u = u + v`.
- **Numbers too.** Proofs about numbers (induction, parity, inequalities) run on the same engine: their normal forms
  come from `Data/algebra.txt`'s rules (powers included: `one way:` rules, letters limited to numerals), and the proof methods read
  the engine's expressions directly (Math.h NUMBERS IN NORMAL FORM), and each step cites the engine rules it took
  ("That is k² + 4k + 4, because …, by the distributivity of · over +"). How much of that it says is up to
  its model of the listener (World.h LISTENER): after "you are pedantic" it drops routine laws and repeats,
  keeping told definitions; after "I know distributivity" (laws are kinds in the tree) it stops citing that
  law. Recounts and answers ask the same model: no echoing back what they told, a bare "Yes." to a pedantic
  listener; `./tai -detail text` shows the level. Requests (say less, show every step, stop citing
  distributivity) and praise (thank you, good job: a reward for what it just did) shape it too.
- The thinking loop asks for help only when a question is hard (it can't answer it itself) and important
  (an open goal is about it), tells conclusions the listener would want, and answers "what are you thinking
  about?" unless that would offend someone present (World.h SHARING).
- Personality (Data/personality.txt, World.h PERSONALITY): traits on scales from the dictionary (serious..funny,
  blunt..empathetic, reserved..outgoing, ...), shifted by the situation (math, story, help) and by requests (be
  serious). They decide how it acknowledges praise, how much it says, asks and tells, and its tact: withholding,
  softening ("not very clever") or saying plainly what would offend someone present.
- Conclusions carry implications, thought but not said; one is worth telling if what it implies matters to the
  listener ("Tweety flies" to someone who wants a fast pet).
- Forgetting (World.h FORGETTING): told facts fade unless important or used (rehearsed: said again, given as
  reasons, recounted, praised; spaced rehearsal lasts longer than massed). The forgotten episode goes, with what
  it said of individuals; what it taught the dictionary stays. `./tai -pass 120 "text"` shows what's left.
- Emotions (World.h EMOTIONS): what an event does to someone's goals. Met: happy; failed: disappointed; harmed:
  sad; threatened: afraid; spared: relieved. A near miss leaves a lesson ("you should not run into the road").
  Surprise is the mind's own: its model was wrong. Felt events are remembered longer; a story fades to its
  setting, what was felt and its outcome, while habits, quotes, dead ends and thoughts go first (World.h FADING).
- Outcomes (World.h OUTCOMES): it keeps predicting what comes next. An act with no known goal asks why ("a wolf
  came to the first house": wolves are carnivorous, feeding on animals, so probably to eat the first pig), goals
  become outcomes whose likelihood events move, and saving someone ends a harm (or says there was one). Events
  that move the outcomes are remembered longer. `./tai -idle 0 "<story>"` shows its thoughts while reading.
- Explaining (World.h EXPLAINING, MOTIVES): an act's possible reasons are kept with likelihoods, learned rather
  than listed: the first "a stranger gave me a gift" is a question; told "he wants money", the next gift is
  possibly that, and after a few, probably. Motives are kept on the class of action and the kind of doer, and
  acts that came before a reason before count as evidence for it. When none is clear, it can ask why. A trait
  told after an act that isn't about wants ("he was tall") is checked: "Did the man give you the gift because the
  man was tall?"
- Corrections (TAI.h CORRECTIONS): admitting a mistake, however it's said ("when I said he was tall, I meant he
  was kind", "I meant the cat", "oops, the dog slept", "I was wrong", "actually, ...") goes back to before it was
  said and hears it again, undoing everything the misreading did; thoughts that rested on it are dropped.
- Life (World.h LIFE): its life is the main timeline; each story branches off it. A story can have a title ("a story
  called the three little pigs") and is asked about by title or contents ("do you remember the story about the
  wolf?"). A story told again is kept once: the new telling is noted on the life timeline, details it adds are filled
  in. Everything is kept between sessions; waking, it knows how long it's been.
- Undo (Undo.h): what each sentence does to the mind is noted as inverse operations, so corrections undo only what
  changed instead of keeping copies of the whole mind.
- Worlds (World.h WORLDS): other minds and suppositions are worlds inside the one situation model. What someone
  believes is worked out when asked from what they were there to see and what they were told, so a false belief
  falls out ("Mary put the marble in the basket. Mary left. Anne moved the marble into the box. Where will Mary look
  for the marble?" => "In the basket."). Beliefs nest (Anne thinks Mary thinks ...). A claim against what the
  claimant knew is a lie. Seeing what you believed otherwise is a surprise. "If Tweety had wings, could Tweety fly?"
  is imagined: the supposition is made, the question answered, and everything undone with the undo log. Against
  what was told ("if John had not been hungry"), it goes back to that point, takes out only what is known to depend on the change, by asking why back along what it knows (told causes, the goal an act was for and what that goal came from, learned pairs); something goes only when every way it was supported is lost (John still read his book; the pig still ran if the dog also scared it), and predicts from there. What someone would conclude is worked out by thinking as them: their view put in place of what was told, our knowledge of kinds taken as theirs (`Tai::Thinks`: Mary saw Tweety was a bird and left before it was said to be a penguin, so Mary thinks Tweety flies).
- Presence (World.h PRESENCE): who is where (told, put, went; a group's members; came back to where they were), and what passes between two people by it: beside, touch; the same room, see and hear; two rooms of one house, hear; behind a window, see (a barrier's `passes` in the dictionary); across a field, see. What someone believes is what reached them by the sense it needs (speech by hearing, the rest by sight), so Mary in the next room hears Anne say where the marble is, and in the garden doesn't. Acts that handle or change a thing need their doer to get to it, so "if the wolf had not come to the house" takes out blowing it down. `Tai::Senses("Mary", "Anne")`; "can Mary see Anne?".
- Expectations as theirs (World.h WORLDS: AsThem, OutlookOf): "will the wolf eat?" is answered from what's expected when nothing told answers it, and "does Mary think the wolf will eat?" / "what does Mary expect?" are worked out the same way from her view: what she held is told again inside an undone world, so why the wolf came and what it will do are guessed again as she would. If she left before the wolf was hungry, she probably doesn't expect it to eat. `Tai::Expects({"Mary"})`.
- Goals by kind (World.h KIND GOALS): what everything of a kind wants without being told, as dictionary data on the kind (`animal: ... wants living; avoids hungry thirsty tired cold`), inherited. "Does a pig want to live?" Yes; "does the wolf want to be hungry?" or "to die?" No (harm to it); "what does a pig want?". Someone who, from their own view, foresees harm to themselves will try to get away: a wolf comes to Mary, so "what will Mary do?" gets *Mary will probably run away from the wolf.* `Tai::Wants("pig")`.
- Knowledge profiles (World.h KNOWLEDGE PROFILES): what someone knows of what we know of kinds, as classes in or out (a kind and everything under it, or a field of knowledge in the dictionary: biology covers animal, math covers number and law and is special, known only by those it's told of) and single items against them. Told of them ("Mary knows nothing about birds", "Mary knows that birds fly", "Mary does not know that penguins do not fly") or of their kind ("children know nothing about wolves", the dictionary's `mathematician: (knows math)`); the most specific wins. Thinking as them leaves out what they don't know, so a child who knows nothing of wolves doesn't foresee being eaten, and a mathematician listening gets proofs without the laws cited. "does Mary know about birds?", `Tai::KnowsAbout("Mary", "birds")`.
- Languages (Tree.h LANGUAGES): concepts are separate from words. A concept's name is its key, used by the code, the dictionary's text form and meanings in normal form. It is also an English word only while it has word types. Every other word is a sense tagged with its language (`= [fr] chien: thing` in the text form; stored in dict.bin v14). Reading uses the current language's words. Speaking says a concept with its word in the current language, or its key if it has none. Naming a new kind adds a word and leaves the key alone. `Tai::Word("chien", "dog", "fr")`, `Tai::Words`, `Tai::Called`, `Tai::Language`; `./tai -word fr chien dog`, `./tai -words dog`. The grammar is per-language data (Data/lang/en); reading and speaking take word order from the same tables, and the parser's own rules (gaps, pied-piping, stranding, relatives, coordination) go by the named slashes, not left and right: `Tai::Mirror` reverses every order and Data/mirror.txt reads sentences back to front to the same meaning. A question's ? has its place in the orders too (grammar.txt `order asked: sentence rise`).
- French (Data/lang/fr): a second language with its own grammar files, over the same concepts. `./tai -lang fr` reads and answers in it, `./tai -translate fr "I gave him the book"` says *Je lui ai donné le livre.*, and `Tai::TranslateTo` goes either way. It knows modals by their verb's form (*il pourrait nager*: he could swim), obligation (*il faut manger*: it is necessary to eat) and agreement with whoever is talking (*je suis fatiguée*). It covers agreement, ne ... pas, est-ce que and inverted questions, pronouns before the verb, the perfect and the imparfait, commands, articles for kinds and masses, de and dont, c'est clefts and il y a. Pronouns follow the gender of the noun they stand for ("the apple is red. I ate it." says *Je l'ai mangée.*). Words the dictionary lacks come from Data/lang/fr/glossary.txt. What's missing is listed in todo.txt.
- Constructions (Construct.h, Data/lang/<language>/constructions.txt): what a language says as one piece, as data: a form paired with a meaning, `statement: il *falloir [v: action] = must(v(_))`. Read, inflected, denied, asked and said without code of its own. Try one with `./tai -construct "statement: [s: thing] *zim gorp [o: thing] = loving(s, o)" "the dog zimmed gorp the cat"`; list a language's with `./tai -lang fr -constructions`. The first step toward learning a language's grammar by being taught it.
- Learning a language (Learn.h, Data/learn): shown sentences and what they mean in English, it works out the words, the word order, and what marks the past, a question or a not, then reads and says sentences it was never shown. No grammar is given for it. It learns words first (`chien = dog`), then small rules for putting them together: which of two parts comes first, and how a part is said. A set phrase is read by its words (*il y a*, "it has there") and linked to what it usually means. French taught this way, by about 1,150 lessons, a few rules told in words and nothing else (Data/learn/scored/french.txt, not yet checked by a French speaker): of 180 sentences it was never shown, it reads and says all of them word for word (some lessons on the future were added after seeing what it missed, so this is no longer a blind test). Modern Standard Arabic, in its own script without vowels, taught by 1,170 lessons and nothing else, with no code of Arabic's own (Data/learn/scored/arabic.txt, not yet checked by an Arabic speaker): of 180 sentences never shown, it reads 172 and says 171 word for word. Mandarin, in characters with no spaces between the words, by about 1,100 lessons and again no code of its own (Data/learn/scored/chinese.txt, not yet checked by a Chinese speaker): of 180 never shown, it reads and says all of them. Russian, by about 1,200 lessons, with its cases, genders and free word order (Data/learn/scored/russian.txt, not yet checked by a Russian speaker): of 195 never shown, it reads 194, says 180 word for word and 12 more rightly with the subject first. Turkish, by about 1,240 lessons, with its stacked endings whose vowels match the word's (Data/learn/scored/turkish.txt, not yet checked by a Turkish speaker): of 182 never shown, it reads 181 and says 181; it finds the matching itself (`letters that match: a after a o u y ı, e after e i ü`). Swahili, by about 1510 lessons, whose verb is a small clause of its own (*a-li-ki-soma*, he did it read) and whose noun classes mark everything that goes with a noun (Data/learn/scored/swahili.txt, not yet checked by a Swahili speaker): of 180 never shown, it reads 173 and says 174; it finds the verb's stem and the parts round it itself (Parts.h). Basque, by about 1600 lessons, kin to no other language, which marks who does a thing rather than what it's done to and says who, whom and to whom in one small word (*dizkidate*, they have them to me) (Data/learn/scored/basque.txt, not yet checked by a Basque speaker): of 180 never shown, it reads 178 and says 179; it finds those words itself, by there being just one in every clause. Inuktitut, by about 1540 lessons, where one verb is often the whole sentence (*takujumalaunngittunga*, I did not want to see) and being, having and drinking are said on the end of the word they're of (*illumiittuq*, is in the house) (Data/learn/scored/inuktitut.txt, in Nunavut's roman spelling, not yet checked by an Inuktitut speaker): of 192 never shown, it reads 188 and says 188; with half the lessons, 181 and 181, and with a quarter, 164 and 165. Tagalog, by about 1590 lessons, whose verb comes first and changes form by whether what it's done to is known (*nagbasa ng libro*, read a book; *binasa ang libro*, read the book), its little words changing places with it, and a link is written onto the word before (*pulang ibon*, red bird) (Data/learn/scored/tagalog.txt, not yet checked by a Tagalog speaker): of 176 never shown, it reads 170 and says 170; it finds the link and what the verb's form goes by itself. Rules can be told in English as well, of a word: `: beau becomes bel before a vowel sound`, `: qui means whom after a preposition`, `: the feminine plural of lequel is lesquelles` (Data/learn/regles.txt); or of a kind of word: `: adjectives agree with the noun`, `: nouns that end in a are feminine`, `: the plural ends in s`, `: g becomes ge before o` (Data/learn/clases.txt). `./tai -lessons pinyin Data/learn/pinyin.txt -learnt pinyin` prints what 34 Mandarin sentences taught; then `./tai -translate pinyin "the small dog ate the red apple"` and `./tai -lang pinyin -translate en "wo mei shui"`. Lessons are kept in Data/mind (`-nosave` first: not). Words that change are learned too (Forms.h): endings, prefixes, changes inside a word (Arabic's kataba, yaktubu), genders and what agrees with them, and irregulars; Data/learn has Spanish and romanised Arabic, `-learnt` lists the rules found. A language can also be described in English, in a lesson file (`: the verb comes after the object`) or in conversation, and it asks for the sentences it would learn most from:

```
> Zop is a language.
> In Zop kato dor means the dog sleeps.
> In Zop the plural of omo is omini.
> How do you say the men sleep in Zop?
omini dor
```

- It can also be told grammar in words while it learns: `ira is the third person singular future of aller`, `the accusative is used for the object`, `adjectives take the case of their noun` (`Tai::Tell`, or a line starting with `:` in a lesson file).
- *Is going to* and *will* are different meanings (`PRESENT(PROSPECTIVE(...))` and `FUTURE(...)`), so French *elle va aller* and *elle ira* stay apart in both directions.
- Core concepts (Core.h): the concepts the code reasons with (being, behavior, saying, the branches) are named constants: `CORE(being)` is the concept's node and `World::W(CORE(being))` its word in a meaning. One table lists each constant with its key. The constants are resolved again whenever the dictionary is another load (a copy keeps its load number; an import gets a new one), so the code never looks concepts up by a word. `Tai::MissingCore()` lists any the dictionary lacks.
- Abstraction (World.h ABSTRACTION): when three or more kinds under one parent each have two or more of the same features of their own (sparrows, robins and crows fly and sing; foxes, lions and tigers are beautiful and hunt), it makes an unnamed kind between them and the parent (`unnamed bird 1`), moves the features up to it and puts them under it. Told a word for it ("a sparrow is a songbird"), the kind takes that name, so robins are songbirds and a blackbird told it's one flies; a kind that later has all the features joins it. `Tai::Unnamed()` lists the ones still without a word. While unnamed it wonders "What do you call birds that fly and sing?"; a bare "songbirds", "they are (called) songbirds" or "birds that fly and sing are songbirds" names it. A kind with some of the features (and none denied) is probably one, each feature counted by how telling it is (of the kinds that have it, the share in the group: once ducks fly too, a gull that flies is only possibly a songbird, while a finch that sings is still probably one), so it probably has the rest: "finches sing" makes a finch probably a songbird, and finches and Tweety the finch probably fly. `Tai::LikelyKinds("finch")`.
- Features (World.h FEATURES): qualities and properties are one model. A feature is a relation and a value (behavior: flying, quality: carnivorous), and a feature class is a concept holding one that kinds link to with a share (all, most, some, none). An absolute adjective (carnivorous) is a feature class with a word. A property (`property 1 <behavior: flying(_)>`, under the dictionary's `property`) is one with no word yet. It's made when three or more kinds anywhere in the tree are told the feature for most or all of them (sparrows, ducks and bats fly). Whether a language says it with an adjective or a verb doesn't matter: once a feature has a class, telling it of a kind is a link with the share told. So "most foxes bark" means Rex the fox probably barks, and "cats do not bark" is a none link. Links to every feature class are estimated alike from the kinds under them (kiwis are songbirds that don't fly: almost all songbirds fly), inherited alike, and masked alike in someone's knowledge. Kinds made by abstraction are links to them (songbirds: flying, singing), and how telling a feature is counts every kind in the tree that has it. A property told a word is named like an adjective: after "things that bark are barkers", "is a seal a barker?" works, and "a cat is a barker" means cats bark. `Tai::Properties()` lists them with shares. Relative and denying adjectives are feature classes too. "Dogs are big" links dog to big as animals go, so it's one place on the scale ("dogs are small" takes it back) and moves dog's measured range. It isn't estimated from kinds under it (a chihuahua, small as dogs go, is no exception) and isn't said of one dog. "Decoys are fake" (or "a decoy is a fake duck") links decoy to fake, and Bob the decoy is fake.
- Stories (`Data/stories`, `./tai -test stories`): six are read whole and asked about: The Lion and the Mouse, Goldilocks, The Ugly Duckling and The Snow Queen, retold in plain words, and two short fables added later as a check. The expected answers were written first; 68 of 73 questions are answered as a reader would. The five misses are left in the files without a required answer.
- What a story teaches (`World.h` MORALS): asked for the moral, it reasons one out; there is no list of lessons or of sentences. It asks whose outcome wasn't as expected (a view that proved wrong, something that ended well or badly for someone, or those alike who ended otherwise), what that rests on (a cause is what, imagined away, takes the outcome with it), and what someone chose there, then generalizes the reason and says it from its meaning. The three little pigs give *You should stop if you can not win. You should work hard.*; the lion and the mouse *Someone little can help someone big. You should help someone because they may help you.* The morals are beliefs it uses: after a story where a boy hits a dog and is bitten, "should I hit a cat?" gets *No, you should not hurt someone because they may hurt you.* `Tai::Morals(&whys)` gives each with the facts it came from; Data/stories has the stories.
- It follows a chain of causes as far as it goes. In *The Boy Who Cried Wolf*: there was no wolf, so he lied; the villagers did not believe him because of that, did not help him because they did not believe him, and the wolf ate the sheep. So: *You should not lie because people may not believe you.* Each step can be asked about (`why did the villagers not help the boy?`).
- Flavor (Flavor.h): reading is many to one ("the ball was hit by the dog" and "the dog hit the ball" are one term), so a meaning carries a flavor beside its term: marks, each a feature concept (under `flavor` in the dictionary) set on the whole utterance or on a part of the term by its path, e.g. `PAST(hit(the(dog), the(ball))) {topic 1.2, demoted 1.1}`. Pragmatic features (topic, focus, contrast, emphasis, demoted, polite, casual, formal, rude, indirect, sarcastic) mean the same in any language and are carried into another; form features are one language's free choices (that dropped, digits or words) and are dropped when translating. The content is what's meant: an indirect request is the request, flavored indirect. Speak ranks the wordings that read back by how far their flavor is from the one wanted, so neutral flavor is the canonical text. `Tai::FlavorOf`, `Tai::Say(Utterance)`, `Tai::Verbatim`, `./tai -flavor`. A sentence's flavor is read by synthesis: the fewest marks that make Speak say exactly its words, so reading and saying agree by construction. Phase 1 covers English's form choices: the word as read (afterwards, which), that kept, doesn't, a question by the rise alone (you love me?), the passive with by (the doer demoted), numbers in words or digits or with a dash, the x of y, an adverb before the verb, a floated quantifier (the dogs all ran), and pied-piping (to whom did you talk, the house in which I lived). Wordings of one meaning are one term: "John gave Mary a book" reads as give(John, a(book), to(Mary)) like "John gave a book to Mary" (types.txt `action.shift`), and "took down the book" as "took the book down" (verbs list their particles in the dictionary), so either answers questions put the other way; which one was said is a form mark (to-phrase, early-particle). grammar.txt lists the form choices English makes (`form-choices`) and its contractions of not. Contractions are grammar data too: "'d" is "would" or "had" and "'s" is "is", "has" or the possessive, and the parse picks ("I'd gone", "he's gone", "the book is John's"); they're written only between two words of a clause (never "is he happy?" contracted, nor "I know who he's"). A verb it doesn't know takes the usual particles ("he zorped down the house"), and a verb heard with a particle after its object learns it ("he moved the chair down" makes "he moved down the box" mean the box moved down). "she's eaten" is "she has eaten", since she isn't food. Sex is in the dictionary (girl, woman, king, queen link to female or male), and "she" said of a name or an unknown kind makes it female ("Zorbina is old. she can barely walk. is Zorbina female?" Yes). Long sentences are searched exhaustively to two marks, then a mark at a time by word distance. What's said first or stressed is flavor too (phase 2): "it was the dog that hit the ball", "what the dog hit was the ball", "as for the ball, the dog hit it" and "that book I read" all mean the plain sentence, marked focus or topic, and are said back the way they came. So are denied clefts ("it wasn't the dog that hit the ball") and left dislocation ("the dog, it ran", read with or without the comma: commas are heard as a short pause, a cue never needed). Contrast and emphasis: written stress in markdown italics ("the *dog* hit the ball") is contrast, "even the dog ran" and "the dog *did* hit the ball" are emphasis; "only the dog ran" changes the meaning, so it's content, and "did the cat run?" is then answered no. Two capitalized names in a row are one name or two as the sentence needs ("to Mary John gave a book"), and "who hit the ball?" is past. Negated questions read as asked ("isn't the dog big?", "wasn't it the dog that hit the ball?"), "John, he ran" is said back with he or she as known of the name (and teaches it), "the dog only ran" means it did nothing else, "the dog even ran" and "the dog didn't even run" are emphasis, and stress on an adjective ("the *big* dog") is contrast on it. "only" belongs to the fact it was told with: saved, forgotten with it, taken back by "the cat ran too", and recounted as said. Register (phase 3): words can belong to one (`= kid: thing (casual)` in the dictionary; kid, dad, mom, guy, yeah casual; purchase, assist, dine formal), read as a mark on the meaning ("the kid ran" is the child ran, casual) and said back the same way; replies come in the register the listener talks in ("the kid ran. did the child run?" Yeah, the kid ran). "please sit", "sit, please" and "kindly sit" are the command, flavored polite (kindly formal). Titles before names ("Mr Smith", "Ms Jones") are how someone's called and their sex. `Tai::Register`, `Tai::ListenerRegister`. Casual forms are grammar data ("wanna", "gonna", "ain't": read as the words they stand for, said again when talking casually), and words Wiktionary marks as informal or slang are casual when looked up. Someone addressed by name or as sir / madam ("John, sit down", "yes, sir", "did you eat, John?") is kept apart from what's said to them; Dr and Professor are titles. Speech acts (phase 4): "can you sit?", "could you sit?", "would you please sit down?" and "I want you to sit" are the request "sit", flavored indirect (asked, wanted) and polite where could or would says so; "can you tell me what a hammer is for?", "I want to know ..." and "I wonder ..." are the question. Each is said back as it came. A request the mind can take is done ("can you say less?"), else answered as asked ("can you swim?"); when it's warm it asks its own questions as "Could you tell me ...?". "Would you kindly sit?" and "would you mind closing the door?" are requests too; whoever's named ("John, you are tall") is who "you" means, "yes, madam" says who's answered is a woman, and "Mrs" / "Miss" whether she's married. Attitude (phase 5): a stance ("fortunately", "sadly", "frankly", "hopefully") is the speaker's feeling about what they say, kept with the fact and recounted with it; praise of something that just went badly ("my car broke. that is great.") is read as sarcasm: meant as bad, a guess, said back as heard, and met with "I am sorry." `Tai::Attitudes`. Irony covers more: praise of the weather it's raining in ("it is raining. what a lovely day!"), "great." said alone after something went badly, and "yeah right" (disbelief of what someone else just said). So does overstatement: "I just love waiting for hours" means hating it. It treats whoever it talks to as a stranger, asking politely ("Could you tell me ...?"), until it knows something about them; then it matches their tone (polite if they are, formal if they are, plain otherwise). A complaint it can do something about is a hint: "I am bored" gets a story it knows, "I do not understand" an explanation, and "it's cold in here" the suggestion "You could close a window." ("the window" when one is known, and what it has learned helps first: "when a door is closed, a room gets warm" suggests closing a door) (`Tai::Hints`). Who it has met is remembered with its life. Recounts say things the way they were told ("To Mary John gave a book.", "You're happy."). The test reports how many say.txt inputs come back word for word. A second language: French. `./tai -lang fr` reads and speaks French with its own grammar files (Data/lang/fr: word order, endings, irregular forms), sharing the dictionary's concepts: French words are senses of the same concepts, with their gender ("= [fr] maison: thing (feminine)") or case (je, me, moi). Determiners, adjectives and participles agree ("les femmes sont très heureuses", "elle est allée"), most adjectives go after the noun, the past is said as the passé composé, negation is ne ... pas, object pronouns go before the verb ("je ne t'aime pas"), and elision and contractions are written and heard ("l'homme", "au jardin"). `./tai -translate fr text` (`Tai::TranslateTo`) reads a sentence with how it was said and says its meaning in the other language, keeping its register ("the kid ran" => "Le gamin a couru.") and stance; a conversation in French is answered in French, with vous for a stranger ("Je ne vous comprends pas."). Data/translate.txt tests it.
- French words (TAI.h FOREIGN WORDS): a French word it doesn't know is looked up in Wiktionary and becomes another word for the concept it means, with its gender, plural and forms: `./tai -lang fr -translate en "l'avocat a mangé un avocat"`, or `./tai -translate fr "the hedgehog saw a wolf"`. `-offline` before it asks the network nothing and uses only what was looked up before.
- Memory it takes (Term.h LETTING TERMS GO): a sentence can be read thousands of ways, and only the answer is kept; the rest is let go as soon as it's known. The stories take 26 to 65 MB each to read with every word looked up, and one strange sentence can't use more than a set amount: past it, only the best few readings of each part go on.
- Memory (TAI.h MEMORY): what it learns is kept in Data/mind/ (not in git) and recalled next run by the modes that
  hear (-world, -read, -think, -idle, -pass, -detail, -talk); `-nosave` keeps nothing. `./tai -talk` converses. Needs
  are goals (hungry => eat, cold => get warm). Pairs (World.h PAIRS): what follows what, told ("when china is
  dropped it breaks") or seen ("we dressed. the dog hid under the bed." twice), predicted next time.
- Homograph adjectives are told apart by what they describe: "a great idea" (goodness) vs "n is greater than m"
  (magnitude, which expects numbers).
- Writing's punctuation stands for speech cues: ? is rising pitch, . and ! a pause; both are weighed when
  finding where sentences end, never treated as rules.
- **Numbers are fractions, exponents can be letters.** Coefficients are exact rationals (`1/2 + 1/3 = 5/6`,
  `0.1 + 0.2 = 0.3`); powers like `2ⁿ⁺¹ = 2·2ⁿ`, `6ⁿ/3ⁿ = 2ⁿ` are in normal form, so geometric sums
  (`9/10 + … + 9/10ⁿ = 1 − 1/10ⁿ`) and `2ⁿ ≥ n + 1` are proved by induction. Limits (`0.999… = 1`) and existence
  statements (every number has N digits) are not yet (todo.txt).
- **Nonsense gets said to be nonsense.** A reply to something that isn't a whole statement, question or command (a
  bare letter, a fragment) is "I don't understand what you're trying to say."
- **Users define notation by saying it.** `x ⊕ y = x + y + 1` defines an operator, and
  `\dsum{x=a, N, f(x)} = f(a) + ... + f(N)` defines a pattern that sums are written back in.
- **Side by side multiplies; whitespace never does.** `2n` and `2(n+1)` are products. Inside brackets, spaces separate
  parts: `(x y z)` is a vector and `[x₀ x₁ | y₀ y₁]` is a matrix.
- **A letter before a bracket is a function only when it names one.** That means f, g, h by default, a letter told
  to be one (`let p be a function`), or one defined by its values (`p(0) = 1`). Otherwise it's times: `x(y + 1)`.
- **Computer languages are kinds, with facts.** The tree sorts them (binary or textual; programming, markup, style) and
  says what each is for and how it's built: how statements end, what marks blocks, typing, reuse. So `does C use
  indentation?` is answered `No, C uses brackets.`, `which languages use brackets?` lists them, and C++ has what C has. The
  design and its stages are in `docs/superpowers/specs/`.
- **Programs have meanings too.** `./tai -code MILang FILE` reads a MILang program's text into a term (`x++` is
  `change-by(wrapping-sum-of, x, 1)`) and writes it back the same but for spacing, comments included. One reader serves
  every language: its forms are rows in `Data/code/`, and what ends a statement or marks a block comes from the tree. Tell
  it `Zed is a programming language. Zed uses periods. Zed uses indentation.` through the API (`Tai::Reply`, then `ReadCode`) and it reads Zed. MILang, C,
  C++, JavaScript and Python have rows of their own; C++'s are C's, but for what it does otherwise.
- **Programs run on TAI's own machine.** `./tai -run MILang FILE` makes instructions from the meaning, checks them, and runs
  them. A program can only print, and can't crash TAI, run forever or touch memory outside its own: it stops, and the error
  says where (`line 4, in the program: place 3 is outside a, which has 3 (0 to 2)`). An operation the machine can't do exactly
  as it's meant is refused.
- **C runs as C says.** Its numbers have sizes (`-1 < 1u` is 0), and where C leaves what happens undefined (a sum too big for an
  `int`, a wrong `printf` form, memory used after `free`), the program stops and says so rather than going on. Headers are data too
  (`Data/code/C library.txt`). Not there yet: `goto`, pointers to functions, `#if`, input. C++ is so far only what it shares with
  C: no classes, templates or `cout`.
- **JavaScript and Python run as node and python3 run them.** Names there hold anything, so a second set of instructions works on
  values that know their kind: Python's whole numbers have no end, JavaScript's `[] + []` is an empty text. Classes, generators,
  errors caught, comprehensions, destructuring, and the common built-in functions and methods are there. Refused rather than
  guessed: regular expressions, `async`, `with`, `match`, imports of files, and modules not in `Data/code/Python library.txt`.
- **A program can be said in another language.** `./tai -translate-code Python Data/same/fizz.py C` rewrites what it means into what
  C can say: `//` rounds down in Python and toward zero in C, so it's said another way. Both programs are then run, and the new one
  is only given if it prints the same. That's checked for the one run a program has, not for every input. Where there's no way (a
  class in C), it says why. Comments aren't carried over.
- **Programs are explained in English and French.** `./tai -explain MILang FILE` says the steps (`While i is less than 10,
  print i, then increase i by 1.`), then what they come to (`It prints 0 to 9.`). Steps are only given if they read back as the
  same program, so `-from-steps` can write a program from them. What it prints is had by running it. What a function of whole
  numbers gives back (`f(n) gives back n times (n plus 1) divided by 2 when n is at least 0, otherwise 0`) is shown by
  induction, then tried on small numbers; what can't be shown isn't said.
- **Web pages are read as a browser reads them.** `./tai -page FILE` gives a saved page's title, headings, text and links,
  however badly it's written: tags left open, crossed or out of place make the tree Chromium makes. Text a style hides isn't
  given, by the page's own styles and sheets saved beside it. Nothing is fetched and no script is run, so a page that scripts
  fill in gives little. HTML and CSS have meanings too, so `-code` and `-explain` work on them. Which elements do what is data
  (`Data/code/HTML.txt`).
- **One mind can teach another.** `-pack` writes a language it was taught as a program: the concepts it's in, the lessons with
  what they mean, and what was told of the language. (`-pack-about bird` does the same for what it was told of birds.) The other
  mind runs it, works the grammar out for itself, and scores the same as if it had had the lessons. A program can only add
  concepts, words, lessons and statements of kinds. If anything in it is wrong, or it goes against what's held more surely than
  its sender is trusted, none of it is kept and the reason is given. What's kept can be taken back. Nothing yet proves who a
  program is from, so only take ones you got yourself.
- **Choosing a language is reasoning.** `what do I need to make the text red?` is `CSS.`: red is a color, color is appearance,
  and CSS is for changing how pages look. The same reasoning picks a hammer to hit a nail, once told what hammers are for.

## Code style

- Header-only (`#pragma once`, inline); `struct`, not `class`.
- PascalCase functions and types, short lowercase locals, 2-space indent, braces on the same line.
- Comments are `//like this`, with no space after the slashes; sections use
  `/******************** NAME ***********************/` banners.
- Old code is kept commented out rather than deleted. Open issues are marked `//PROBLEM:`.
- Every new ability gets a `Tai` method, and every new construction gets a test line.

## Workflow

`main` holds working code that passes `make test`. New work goes on a branch, which is merged by pull request.
