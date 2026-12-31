# Order, scene and body: understanding by how things are handled

## Why
Some words can't be learned from a definition, because the definition uses them: *above*, *see*, *long*, *can*. They're understood by what the mind
does with them, as *kind* is by the tree. An audit of the 65 semantic primes (SemanticPrimes.txt) found the largest gaps come down to three
missing systems:

| System | Primes it gives a footing |
|---|---|
| **Order**: more and less along a line | more, much, few, big, small, before, after, a long time, a short time, moment |
| **Scene**: what is where, roughly | where, above, below, near, far, side, inside, touch |
| **Body**: parts, what they're for, the state they're in | body, part, see, hear, feel, can, live, die |

Order comes first, because the other two are made of it: *above* is more on the up line, and *hot enough to hurt* is past the end of a range.

## What there is (checked 2026-12-30 with `./tai -nosave -offline -world`)
| Told | Asked | Now | Should be |
|---|---|---|---|
| Tom is older than Ann. Ann is older than Sue. | Is Tom older than Sue? | I do not know. | Yes |
| John is taller than Mary. | Is Mary shorter than John? | I do not know. | Yes |
| The party lasted three hours. | How long was the party? | I do not know. | Three hours |
| Mary left before Tom came. | Did Tom come after Mary left? | I do not know. | Yes |
| There were three pigs. A wolf ate two pigs. | How many pigs are left? | I do not know. | One |
| The lamp is above the table. The table is above the rug. | Is the lamp above the rug? | No, the lamp is above the table. | Yes |
| The box is near the door. | Is the door near the box? | I do not know. | Yes |
| John is blind. | Can John see the dog? | Yes | No, because he's blind |
| The dog is dead. | Can the dog see Mary? | Yes | No |
| John broke his leg. | Can John run? | I do not know. | Probably not |
| John touched the stove. The stove was hot. | How did John feel? | I do not know. | Hurt |

What's there to build on:
- **Measures** (World.h MEASURES): kinds have ranges (age, size, speed, temperature), and what's told narrows one thing's range. A comparison with something
  whose own measure isn't known is lost.
- **Places** (World.h WORLDS, PRESENCE): where a thing was last put, what that's in, and who can see, hear or touch whom, by a few fixed cases.
- **Feelings** (World.h EMOTIONS): what an event does to someone's goals. Nothing about what the body feels.
- **Durations:** doings have a usual length (`lasts`), and the working timeline has gaps. Events in memory are only in order.

## Rules for all three
- **Worked out, not stored.** Facts stay the only thing kept. The order, scene and body are worked out from them when a question or a thought needs one, as
  someone's view of the world is now. So forgetting, corrections, stories and "what if" work with no extra code.
- **Every answer has its reasons.** Each step keeps the facts it came from, so "why?" can be answered.
- **Not known is an answer.** If the facts leave it open, it says so. Only what's settled gives a yes or a no.
- **The words are data.** What *above* or *seeing* asks for is written on its concept in the dictionary, or learned. No word is named in the code.

## 1. Order
**What it is:** a set of lines (age, size, time, height, amount, warmth). On each, points with what's known of the distance between two of them,
as a range:

    Tom older than Ann                Tom - Ann      more than 0
    Ann is two years older than Sue   Ann - Sue      2 years
    Sue is six                        Sue - birth    6 years
    => Tom - birth                    more than 8 years

A range told of one thing is a distance from the line's start, so today's measures and new comparisons are the same thing. A question adds up
distances along the shortest way between two points.

**What follows from it:**
- *Chains and opposites.* Older than Sue, through Ann. *Taller* and *shorter* are the two ends of one line, as the dictionary already says of the words.
- *Disagreement.* If the distances around a loop can't all be true, something told is wrong. The least sure fact is doubted, as elsewhere.
- *Time as length.* An event has two points, its start and its end. *Before*, *after*, *during*, *while* and *until* say how the points of two events
  lie. *Lasted three hours* is the distance between its own. With nothing told, the doing's usual length is the guess, said as probably.
- *Long and short.* A long party is long for a party, as a big mouse is big for a mouse.
- *Amounts.* A group's size is a point. What takes from a group (eating, giving, leaving, breaking) moves it, so two of three eaten leaves one.
  *Few* and *many* are measured against what's usual for whoever has them. Until this is built, they use fixed numbers: up to 3, and 10 or more.

**Bounds:** only what's connected to the question is looked at, with a cap on the points visited. Past the cap the answer is "I do not know".

## 2. Scene
**What it is:** a rough sketch of one place at one time, made from three things:
- **what's in what** (the marble in the box in the kitchen), which exists now
- **order on three lines**: up, across and away
- **what touches what**, and what holds what up

Each preposition's concept says what it asks for:

| Word | Asks for |
|---|---|
| in | inside it; smaller than it |
| on | touching; higher; held up by it |
| above / under | higher / lower, touching or not |
| near / far | distance, measured by the size of the two things: near a cup isn't near a city |
| behind, in front, left, right, beside | order across or away, from someone's side of it |

**What follows from it:**
- *Turned round and chained.* The table is below the lamp. The lamp is above the rug.
- *Moving things.* Whatever is in or on something goes along with it. Take the table away, and what it held up falls.
- *Reaching and seeing.* Touching, reach and line of sight are read off the sketch, in place of the fixed cases in PRESENCE. A wall between two
  people is between them on a line, and blocks what it blocks now.
- *What can't be.* An elephant in a cup is already thought odd. So would be a cup above and below the same table.

**Sides need a viewpoint.** *Behind the house* goes by the house's own front. *Behind the tree* goes by whoever is looking. Things with a front say
so in the dictionary (people, animals, houses, cars). When the two differ and it matters, it asks.

**Why ranges and not a picture:** "the cup is near the plate" gives no position, and an invented one would answer questions nobody can. A range can be as
wide as "somewhere above" or as narrow as a measured number. A camera later gives narrow ranges into the same sketch.

## 3. Body
**What it is:** a kind has parts, a part is for something, and a doing needs things.

    animal   has  eyes, ears, skin, mouth, legs ...   (a kind's own number of each)
    eye      for  seeing                              broken, closed or blind: not working
    seeing   needs  an eye that works, light, nothing in the way, being awake
    any doing by a living thing   needs  being alive

A thing's own parts aren't listed until one matters. *John broke his leg* makes that one leg, and what's said of it; the other is his kind's.

**What follows from it:**
- *Can* means that nothing needed is missing. *Can John see the dog?* No, and the reason is the missing need. If nothing is known to be missing, it's what
  his kind can do, as now. Having done it also shows that he could: Tom swam, so he can swim.
- *Dying* ends the need that every doing rests on, so everything else stops with it.
- *Sensations.* When something touches a part that feels, the thing's own qualities say what's felt. Hot is past the end of what the body bears (an order
  question), sharp and hard come from what they do to the part. A sensation has a place, a strength and a length: *his hand hurts*.
- *Feelings from sensations.* Pain is against what every animal wants, so EMOTIONS takes it from there. That also gives gifts and losses a way in later.

**Where the parts come from:** learned where possible, from definitions, from Simple Wikipedia and by asking. A short list by hand covers people and
animals in general (senses, limbs, being alive), because the articles take those for granted. Which it was is kept.

**Its own senses.** It takes itself through the same system. It has no eyes, so *can you see me?* is no, because it has none. What it's
told is what it hears. When speech and a camera come, they're its ears and eyes here, and nothing else changes. It says it feels what this
machinery gives it, and never claims a pain it has no body for.

## Approaches considered
| | For | Against |
|---|---|---|
| **A. A rule for each word** (above turns into below, and so on) | quick | a list of answers; nothing joins up; a camera or a number has nowhere to go |
| **B. A simulated picture**: real positions, a small physics | vivid; good for a camera | must invent what wasn't said, and then can't tell what it was told from what it made up |
| **C. Distances known as ranges** (chosen) | one mechanism for age, time, height and amount; says when it doesn't know; exact numbers fit | shapes and turning are only roughly there |

## Stages
Each is its own pull request, with tests, an API method and docs.

| | Stage | Done when |
|---|---|---|
| 1 | **Order**: distances, chains, opposites, loops doubted | Tom is older than Sue, and it can say why |
| 2 | **Amounts**: what takes from a group; few and many by what's usual | one pig is left |
| 3 | **Time as length**: events with a start and an end | the party was three hours; Tom came after |
| 4 | **Scene**: up and down, near, touching, holding up, moving along | the lamp is above the rug |
| 5 | **Sides and sight**: viewpoints, what's between; PRESENCE moved onto the sketch | what it answers now is unchanged |
| 6 | **Body**: parts, needs, can, living and dying | blind John can't see the dog |
| 7 | **Sensations**, and its own senses | the hot stove hurt John's hand |

New `Tai` methods: `Compare(a, b, line)`, `Length(event)`, `Sketch()`, `PartsOf(kind)`, `Needs(doing)`, `Can(who, doing)`, each with its reasons.

**How each is measured:** the table above, and 100 new questions per system written before the work, half of them never looked at while building. All
existing tests and stories must stay as they are, and reading a long story may take at most a tenth longer.

**It has failed if** it says yes or no where the facts leave it open, or if a new preposition or sense needs new code.

## Not covered
The audit found four more gaps that don't belong to these systems: *the same* and *other* (which of two dogs), *know* (what's known is true),
whether an act is good or bad, and causes nobody told. The last two get easier once there are bodies to be hurt.

## Decisions (made by the user, 2026-12-30)
1. **When to do it.** All seven stages before speech: good semantics comes first.
2. **Viewpoint.** *Left of the box* is ambiguous until there's a frame of reference. People mostly mean it from where they are, or from where they'd
   be in what's being imagined: so the speaker's viewpoint, or that of whoever they put themselves in the place of in a supposition or a story.
3. **Body parts.** Yes, a short list for people and animals is allowed, but the system should learn them where it can (from definitions, articles
   and what it's told); the list is only what learning doesn't reach.
