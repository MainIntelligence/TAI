# Individuals in the tree: everything met is a concept, and folds into what it was part of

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
| a short story in a forest, then 200 moments | (recount) | nothing left: no forest, no trees |

## Goals
- One machinery: qualities, links, likeness, having and "which" questions work the same for one thing and for a kind.
- Every individual joins, with no test at the door.
- How much one matters is measured, and decides how long it stays itself.
- Forgetting an individual leaves what it taught.

Not goals: events as nodes (they stay facts on the timeline); tracking by camera (but the same steps should serve it later); a perfect record.

It has failed if Rex comes out as a species, if a story's talking pigs teach that pigs talk, or if forgetting makes it state something false.

## 1. Two ways of being under something
- **is a kind of**: dog under animal. It passes down: what's under dog is under animal.
- **is one of**: Rex, of dogs. It goes one step, then up by "is a kind of": Rex is one of dogs, so one of animals. It never goes through a second
  "one of": Rex is one of dogs, dogs are one of the species, so Rex is **not** a species.

A kind can itself be one of something: "dogs are a species" makes dog one of species. It's told apart from "dogs are animals" by many being called
one thing, or by the class being known to have kinds as its ones.

## 2. A one
A one is a node in the tree with the same slots, links, properties, sureness and share as any node.

- It's listed by its kind apart from the kinds under it (`Node.ones`, beside `Node.kids`). The code that counts kinds, estimates from them or makes
  new ones reads `kids` (53 places), so it's unaffected. The 51 loops over the whole tree go through one helper that skips ones unless asked.
- With no kind known it's under the narrowest thing its use allows (a person, an animal, else a thing), and moves down when told.
- What it's told overrides its kind, as an exception does today: a dog has four legs, Rex has three.
- It has no spelling in the dictionary. Its name is its own, so a Rose never becomes a meaning of "rose".

**What stays on the referent** (`Entity`, still @5 in meanings): how it's being talked about. Last mention, its first wording, the pronoun it goes by.
**What moves to the node:** its kind, qualities, measures, sex, what it has, whose it is, its members, what it's in or part of.

**Facts stay the evidence.** Who said it, when, and what it was before are still facts. The node holds what they come to now, so a door that was open
and is now closed has one value on its node and two facts in its history. Taking a fact back takes back what it put there. What someone else believes,
or what's supposed, is put on the node inside an undone block, as is done for kinds today.

**Saving:** ones are kept with its life (`life.txt`), never in a dictionary file. So the curated dictionary can't pick one up. A lesson program packed for
another mind leaves them out.

## 3. How much one matters
Worked out when needed, not stored, from what the mind already measures for facts:

| What | Effect |
|---|---|
| Told of at all | starts with credit: why mention a tree? The credit lasts while its scene does, then falls if nothing used it |
| Used by later events | more for each |
| Felt, or it changed what could happen | more (as for facts now) |
| Named, met again in another scene, or part of an open goal or question | more |
| Belongs to one that matters | a share of its owner's: Rex's bone |
| Unlike its kind | more, by how unusual: a blue tree over a green one |

How well it's remembered fades as facts do, slower the more it matters.

## 4. In sight, and out of it
**In sight** is the scene being told of: where those spoken of are. It ends when they go elsewhere, the telling moves to another place, or the story or
talk ends. While in sight, a one stays whole. Out of sight, it starts to fade.

## 5. Folding
When one out of sight has faded below a mark, it isn't deleted. It's folded into the group of its kind in what it was part of: the forest's trees.

    met       tree 1: tall, in the forest     tree 2: old, in the forest     tree 3: tall, fell on John
    folded    the forest  has: its trees  (3 or more; tall: 1 or more; old: 1 or more)
              tree 3 stays itself: it fell on John

- **The group is a narrower kind** (trees of that forest, under tree), using the unnamed kinds and shares that exist. Its qualities are shares from what
  was seen. A quality never mentioned isn't counted as absent: one tall of two is "half to all".
- **Where to:** what it was in, part of or whose it was, the nearest first. With none, only its kind (step 6).
- **Its small events go along:** "a bird sang in the tree" becomes something birds did there. This also merges like events, an open problem today.
- **It repeats:** when the forest itself fades, it folds into its own place, and what it had can count for forests.
- **Never folded:** whoever is talking, the mind itself, and anyone named. Their details can still fade.

**Unfolding.** "The tall tree" said later, with no such one left, finds the group and takes one out of it again: the count stays, and what all of them
shared is probably true of it. Asked for more than is left, it says what it has: "The forest had trees. I do not remember which one was old."

## 6. What ones teach kinds
- One is enough for "some": do trees have red leaves? Some do.
- Many met count as weak evidence for "most", less than being told or than what kinds under it do. Never for "all". Today individuals only break an "all".
- Only what's real counts. A story's ones teach about that story's world: its forest, its pigs.

## Approaches weighed
1. **Every individual a node, folded when it fades (chosen, the user's).** One machinery, and forgetting becomes learning. It changes the most code.
2. **Only lasting ones join.** Smaller, but needs a test at the door before it can be known what will matter, and keeps two machineries.
3. **Leave them apart and build the missing answers.** Each ability is written twice, and forgetting still leaves nothing.

Within the first, ones could sit among a kind's `kids`. Rejected: every count, estimate and abstraction over kinds would need to tell them apart.

## Stages
Each ends with the whole suite passing and its own tests.

1. **Ones in the tree.** Node, "is one of", moving when told more, saving, undoing, others' views. Kind, sex and members move. Answers are the same as
   before, except: Rex isn't a species.
2. **Qualities and having.** The rest moves. The first five rows of the table above are answered, by the kinds' machinery.
3. **What matters.** The measure, the scene, and a way to list both (`Tai::Importance`).
4. **Folding and unfolding.** The table's last row, and stories recounted after a long time.
5. **What ones teach kinds.**
6. **Words as ones.** "Dog" is one of the words, with its spelling, sound and language, so what's said of words is answered like anything else. A word's
   meanings stay as they are. Worth doing before speech, which needs words to have sounds.

## Risks
- **Two homes for one truth.** While fields move, a test build checks that referent and node agree after every sentence. The old field goes at each stage's end.
- **Nodes found where only kinds were expected.** The helper for whole-tree loops, plus a test that tells it of many ones and compares every kind's estimates.
- **Memory and time.** Measured at each stage on the longest stories; folding should make long conversations smaller than now.
- **Folding too eagerly.** The story questions are asked again after time has passed. Folding may answer less exactly, never wrongly.

## Left to the builder
The marks and weights (tuned on the stories, a sample read by hand), the text form in `life.txt`, and the order fields move in.
