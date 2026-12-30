# Individuals in the tree: every thing and event met is a concept, and folds into what it was part of

## Why
A particular thing (Rex, a tree in the forest) is kept apart from the tree today. So whatever is built for kinds has to be built again for
individuals, and mostly hasn't been. And forgetting one deletes it: nothing it taught about the place it was in is left.

The user's idea: every individual joins the tree when it's met, and gains qualities as they're noticed. Being mentioned at all suggests it matters.
Out of sight and unimportant, it becomes an understanding that the forest has trees, with their qualities.

Measured on 2026-12-28:

| Told | Asked | Today |
|---|---|---|
| a tall tree, an old tree stood in the forest | does the forest have trees? what is in the forest? | I do not know. |
| Rex is a dog. Rex is brown. | what is Rex like? which dogs are brown? | I do not know. |
| John has a stallion. | does John have a horse? | I do not know. |
| a zorp is like Rex. Rex barks. | does a zorp bark? | I do not know. |
| there are three trees in the forest | how many trees are in the forest? | I do not know. |
| Mary told me that wolves eat pigs. | do wolves eat pigs? | I do not know. |
| Mary and John went to the party. | what happened at the party? | I do not know. |
| a short story in a forest, then 200 moments | (recount) | nothing left: no forest, no trees |

## Goals
- One machinery: qualities, links, likeness, having and "which" questions work the same for one thing and for a kind.
- Every individual joins, with no test at the door: people, things, places and events.
- How much one matters is measured, and decides how long it stays itself.
- Forgetting an individual leaves what it taught. Those that mattered are remembered practically forever, though details fade.
- What's heard is always someone's account. What it says of the real world is judged claim by claim.

Not goals: tracking by camera (but the same steps should serve it later); a perfect record.

It has failed if Rex comes out as a species, if a story's talking pigs teach that pigs talk, or if forgetting makes it state something false.

## 1. Two ways of being under something
- **is a kind of**: dog under animal. It passes down: what's under dog is under animal.
- **is one of**: Rex, of dogs. It goes one step, then up by "is a kind of": Rex is one of dogs, so one of animals. It never goes through a second
  "one of": Rex is one of dogs, dogs are one of the species, so Rex is **not** a species.

A kind can itself be one of something: "dogs are a species" makes dog one of species. It's told apart from "dogs are animals" by many being called
one thing, or by the class being known to have kinds as its ones.

## 2. A one
A one is a node in the tree with the same slots, links, properties, sureness and share as any node.

- It's inside its referent (`Entity.node`), and the tree reaches it by number: `tree.nodes[ONES + id]`. It knows its kind; a kind doesn't list its ones, so there's
  one truth. The code that counts kinds, estimates from them or makes new ones reads `kids`, and the loops over the whole tree stop before `ONES`: neither
  finds one, unless it asks. (Changed while building stage 1: the first plan was a list on the kind and a helper for the loops.)
- With no kind known it's under the narrowest thing its use allows (a person, an animal, else a thing), and moves down when told.
- What it's told overrides its kind, as an exception does today: a dog has four legs, Rex has three.
- It has no spelling in the dictionary. Its name is its own, so a Rose never becomes a meaning of "rose".

**What stays on the referent** (`Entity`, still @5 in meanings): how it's being talked about. Last mention, its first wording, the pronoun it goes by.
**What moves to the node:** its kind, qualities, measures, sex, what it has, whose it is, its members, what it's in or part of.

**Facts stay the evidence.** Who said it, how sure they were, and what was so before are still facts. The node holds what they come to now, so a door that was open
and is now closed has one value on its node and two facts in its history. Taking a fact back takes back what it put there. What someone else believes,
or what's supposed, is put on the node inside an undone block, as is done for kinds today.

**Saving:** ones are kept with its life (`life.txt`), never in a dictionary file. So the curated dictionary can't pick one up. What a lesson
packed for another mind takes along is in section 9.

## 3. Events
An event is one of a doing: "the wolf ate the pig" is one of eating. The tree has `event` as a noun and the doings as a branch of their own, with nothing
between them. They're joined: every doing that happens is a kind of event, as a party or a meal is.

- **What it holds:** who did it, what it was done to, where, when, how, what caused it, what it brought about, and the events it's part of (what
  happened at the party). These are its slots, so "which" and "what is it like" questions work on events too.
- **The event and what's said of it are apart.** The node is what happened. A fact is someone's word that it did, and how sure that is. Two people
  telling of one event are two pieces of evidence for one node.
- **It can be meant by a noun:** the meal, the fall, that, what John did.
- **Being tall or brown isn't an event**, it's a quality on the one. Becoming tall is an event. What didn't happen has no node, only the fact that it
  didn't. What's expected or supposed is an event of that expected or supposed world.
- **Events fold as things do.** Many like ones become a habit: "John went to work each day", "the wolf blew houses down". Their number and shares are kept.

The 220 or so places that go over facts keep working: a fact points at its event, and moves over one section at a time.

## 4. How much one matters
Worked out when needed, not stored, in one pass: events first, then who and what took part in them, then what belongs to those.

| What | Effect |
|---|---|
| Told of at all | starts with credit: why mention a tree? It lasts while the scene does, then falls if nothing used it |
| Used by later events | more for each |
| Felt, or it changed what could happen | more (as for facts now) |
| Meaningful dealings with this mind or whoever it talks to: helped, hurt, taught, promised, confided | much more, and each one multiplies how long it's remembered |
| Met again in another scene, or part of an open goal or question | more |
| Belongs to one that matters | a share of its owner's: Rex's bone |
| Unlike its kind | more, by how unusual: a blue tree over a green one |
| Has a name | a little: someone thought it worth naming, no more than that |

How well it's remembered fades as facts do, slower the more it matters. A few meaningful dealings make that longer than any life. The details still
fade one by one, the ones that mattered least first.

## 5. In sight, and out of it
**In sight** is the scene being told of: where those spoken of are. It ends when they go elsewhere, the telling moves to another place, or the story or
talk ends. While in sight, a one stays whole. Out of sight, it starts to fade.

## 6. Folding
When one out of sight has faded below a mark, it isn't deleted. It's folded into the group of its kind in what it was part of: the forest's trees.

    met       tree 1: tall, in the forest     tree 2: old, in the forest     tree 3: tall, fell on John
    folded    the forest  has: its trees  (3 or more; tall: 1 or more; old: 1 or more)
              tree 3 stays itself: it fell on John

- **The group is a narrower kind** (trees of that forest, under tree), using the unnamed kinds and shares that exist. Its qualities are shares from what
  was seen. A quality never mentioned isn't counted as absent: one tall of two is "half to all".
- **Where to:** what it was in, part of or whose it was, the nearest first. With none, only its kind (section 8).
- **Its small events go along:** "a bird sang in the tree" becomes something birds did there. This also merges like events, an open problem today.
- **It repeats:** when the forest itself fades, it folds into its own place, and what it had can count for forests.
- **Names are no protection.** Someone met once, named, and never dealt with again is forgotten in steps: first the details, then which one they were
  ("I met someone called Tom at the party"), then the name ("I met some people at the party"). Today a name is never forgotten.
- **Practically never folded:** the mind itself, and whoever it has had meaningful dealings with.

**Unfolding.** "The tall tree" said later, with no such one left, finds the group and takes one out of it again: the count stays, and what all of them
shared is probably true of it. Asked for more than is left, it says what it has: "The forest had trees. I do not remember which one was old."

A name said again after it's gone is asked about, not guessed: "Is that the Tom from the party?" if the group fits, else someone new.

## 7. Accounts: where fiction ends
The boundary is **what the teller claims**, not what's in the story. Everything heard is an account: a teller, a world it tells of, and one of three:

- **Claimed as true.** The teller's perspective: believed as far as they are trusted, and as far as they could have known. They can be lying or mistaken,
  which TAI already works out for people in a story (Lying, views). The same is used on whoever tells it something.
- **Made up.** Said to be so, or opened like a tale (once upon a time). Nobody claims it, so being false is no lie.
- **Not known.** Judged by how much of it departs from what's known: talking pigs say it's a tale. It can be asked: "Did that really happen?"

A made-up world is **the real one, except where the story says otherwise**. It isn't a sealed box:

- **Inward, everything flows by default.** Wolves eat pigs, so the pigs have reason to fear this one. What the story departs in is kept as that world's
  exceptions, by the machinery exceptions have now: there, pigs talk and build.
- **Outward, each claim is judged alone:**

| The story says | Against what's known | What's taken for the real world |
|---|---|---|
| wolves are hungry, wolves eat pigs | fits, or already known | known: nothing. New: a conjecture, with the story as its weak source, to be checked |
| pigs talk and build houses | against it | nothing: a departure |
| straw is weaker than brick | fits what straw is | a conjecture, as above |
| lying makes people stop believing you | about reasons, not pigs | kept as a lesson, as morals are now |

- **Departures go together.** The pigs talk, build and plan: what people do. Once a few are seen, the pattern is what's made up ("the animals are like
  people here"), so anything else people do, told of these animals, is taken as part of it and not as news about pigs. What pigs do as pigs isn't.
- **A real one in a story** (Paris, a king who lived) is the story's version of them, linked to the real one. What it says of the version isn't said of them.

So true stories and tales differ in degree on the way out, and in kind only in whether someone stands behind them.

## 8. What ones teach kinds: conjectures
- One is enough for "some": do trees have red leaves? Some do.
- Many met with no exception make a **conjecture**: two things kept together, what it's sure of and what it suspects. "I think all swans are white. Most
  certainly are."
- **How sure** is counted. With n met, all alike and fairly drawn, it's 95% sure that at least 0.05^(1/n) of them all are: 5 met give 55% (surely most),
  10 give 74%, 59 give 95%. Ones from one place or one teller count for less than their number: ten swans on one lake are nearly one case.
- **A reason counts for more than numbers.** If something known explains it (they need water to live), "all" is suspected sooner.
- **It's tested.** Each new one counts for it or ends it, and an exception turns "I think all" into "most". Idle, it looks for one that breaks it: reads
  about it, or asks. What it's told outright still outweighs it.
- A conjecture is never used as proof, and what rests on one is said as one.

## 9. What's sent to another mind
What decides is whether it means anything without this mind.

- **Goes by default when it's needed:** what others can know or use too. A law or an equation, a word, a language, a well-known person or place. A
  physics equation is a one, and a lesson on that branch of physics isn't whole without it. A lesson takes along each such one its meanings rest on.
- **Stays by default:** who and what is known only through this mind's own life. The people it talks to, their things, homes and doings.
- **How it tells:** where it was learned (a reference work, or only from talk), whether it's well known (`WellKnown`), and whether general knowledge rests on it.
- **When one of the second sort seems needed,** it's sent as "someone" or "a dog" if that's enough. If it isn't, TAI asks first, saying what would be
  sent and to whom.

## Approaches weighed
1. **Every individual a node, folded when it fades (chosen, the user's).** One machinery, and forgetting becomes learning. It changes the most code.
2. **Only lasting ones join.** Smaller, but needs a test at the door before it can be known what will matter, and keeps two machineries.
3. **Leave them apart and build the missing answers.** Each ability is written twice, and forgetting still leaves nothing.

Within the first, ones could sit among a kind's `kids`. Rejected: every count, estimate and abstraction over kinds would need to tell them apart.

## Stages
Each ends with the whole suite passing and its own tests.

1. **Ones in the tree (done 2026-12-28).** Node, "is one of", moving when told more, saving, undoing, others' views. Kind, sex and members move. Answers are the same as
   before, except: Rex isn't a species.
2. **Qualities and having (done 2026-12-28).** The rest moves, but for where it is, which is worked out from what was told (`World::PlaceNow`). The table's first five rows are answered, by the kinds' machinery.
3. **Events as ones (done 2026-12-29).** Doings joined to `event`; what happened at the party; the meal is the eating.
4. **What matters (done 2026-12-29).** The measure, the scene, and a way to list both (`Tai::Importance`).
5. **Folding and unfolding (done 2026-12-29).** Things, events and people, names too. The table's last row, and stories recounted after a long time.
6. **Accounts (done 2026-12-29; departures widened with stage 7: ages, sizes, how long, in what).** Teller and claim on every world, departures, what flows out. "Do wolves eat pigs?" after Mary said so: "Mary says so."
7. **Conjectures (done 2026-12-29; who told of the ones isn't weighed).**
8. **Words as ones, and what's sent (done 2026-12-30; asking is by the command line and the API, not yet in conversation).** "Dog" is one of the words, with its spelling, sound and language; a word's meanings stay as they are. Before
   speech, which needs words to have sounds. Lessons take along the ones they rest on.

## Risks
- **Two homes for one truth.** While fields move, a test build checks that referent and node agree after every sentence. The old field goes at each stage's end.
- **Nodes found where only kinds were expected.** Their numbers are out of every loop's reach, plus a test that tells it of many ones and compares every kind's estimates.
- **Memory and time.** Measured at each stage on the longest stories; folding should make long conversations smaller than now.
- **Events are most of what it holds.** Making each a node costs memory, and what goes over facts is large. Stage 3 is measured before stage 4 starts. (Measured 2026-12-29: the four longest stories take 1 to 4% more memory than before stage 1.)
- **A tale believed.** The tests have made-up and true stories with the same sentences, and check what each leaves behind.
- **Folding too eagerly.** The story questions are asked again after time has passed. Folding may answer less exactly, never wrongly.

## Left to the builder
The marks and weights (tuned on the stories, a sample read by hand), the text form in `life.txt`, and the order fields move in.
