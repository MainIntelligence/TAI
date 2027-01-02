# Values: weighing what matters, to whom, and how much

Status: approved 2027-01-01, with the three decisions at the end.

## Why
TAI can say that living matters more than being honest, and forgives a lie by it. But it only knows *more* or *less*: a lie for something nearly as
important as honesty costs the same as one for something trivial. It also takes everyone to mind alike, and takes a reason like "I wanted to help Tom" as true.

The same weighing is behind more than lies: whether to tell John the truth, whether to object, whether to give way. So it's one system, and judging a lie is its
first use.

## What there is (checked 2027-01-01)
| Told or asked | Now |
|---|---|
| Being honest is more important than being happy. | read, ranked, used |
| Being honest is *much* more important than being happy. | read, but how much is lost: how much more? I do not know |
| Being honest is important to John. What is important to John? | read and answered, but nothing uses it |
| John was angry because Mike broke his cup. Mike broke John's lamp. Will John be angry? | Yes, flatly, from one case: should be probably |
| Should I tell John the truth? | not read whole |
| John values honesty. John respects my values. That is not fair. | read, but the words aren't known |

To build on: lines with distances (ORDER), what's likely to come of an act (OUTCOMES), imagining it otherwise (WORLDS), someone else's view (AsThem), what leads to
what, counted (PRECURSORS), explanations with likelihoods (EXPLAINING), levels of trust (STANDING), how long hurts last (INJURIES).

## The idea
Two questions, kept apart: **how much does this value matter to this person** (weight), and **how much of it is at stake here** (size).

    worth of a choice = sum over everyone it touches, and every value of theirs it touches, of
                        weight x size x how likely x (+ for gained, - for lost)

- **Weight** is in doublings: one step up matters twice as much. "A little more important" is half a doubling, "more" is one, "much more" is three. These
  add along ORDER's line, so much-more then a-little-more gives three and a half. An unknown stays a range.
- **Size** is in doublings too, from what's known: how much was taken (a bite, a cake, a house), how long it lasts (a scratch, a broken leg, death), whether it can be
  put right (bought again, mended). A cup compared with a cup is nothing; a cup compared with a house is many steps.
- **Worked out when asked, never stored**, like everything since ORDER. Only what was told and seen is kept.
- **Every answer has its reasons**: the two or three largest terms, said in words.
- **If the range crosses zero, it isn't known**: it says what it depends on, or asks.

## The six principles in it
| Principle | How |
|---|---|
| 1. Understanding why gives a view more weight | A value told with a reason that holds (it rests on something TAI also values, or on what happened to them) counts more in TAI's own choices. One told bare counts as theirs alone |
| 2. Standing up against the cost of conflict | Getting along (harmony) is a value like any other. Its size is how upset they'd likely be x how close they are. Objecting loses some; giving way loses some of one's own. Saying so gently is a third choice beside the two |
| 3. Tolerate until it hurts | A difference in values that costs no one anything gets no objection. It starts to count when something of someone's is at stake, and hurting counts the same whoever it's done to |
| 4. Reciprocity | What they gave way on for us, and we for them, is counted from what happened, as trust is. It changes how far we go out of our way for them. It never makes hurting them matter less |
| 5. Consequence | This is the sum itself, over what's likely to follow |
| 6. Firm and flexible | Firm is a level, not an absolute: a firm value isn't traded for a flexible one, however large, and two firm ones are weighed against each other like any two. So there's always a choice, and neither stops being firm. Whose is whose is learned of each person, from "I would never ...", "very important to me", and what they refused to give up |

## The three problems
**1. Scale: what a lie costs.** With *g* how many doublings honesty is above what was gained, counting the sizes of both (a lie that got Tom blamed is a
larger one), the share of the full cost is `1 - 2^-g`, none if *g* is 0 or less:

| Honesty is ... than what was gained | g | Share of the cost | Trust of 69% becomes |
|---|---|---|---|
| less important, or the same | 0 | none: forgiven | 69% |
| a little more important | 0.5 | 29% | 60% |
| more important | 1 | 50% (as it is now) | 54% |
| much more important | 3 | 88% | 44% |
| no sense in the reason | - | all | 42% |

There's no jump between forgiven and not. (The table leaves out the separate drop in how well whoever vouched for them is taken to judge people; that will go by the same share.)

**2. What John is like.** `ValuesOf(John)`, from the surest down:
1. what he said, or was said of him: being honest is important to John;
2. what he did: he gave up A for B, so B weighs more to him, by that one case;
3. how he took things: angry at a broken cup, calm at an eaten cake, counted against the times he could have been; "John gets angry easily" is the same, told;
4. what his kind wants (everyone: living, not being hurt), then people met so far, then TAI's own, each with a wider range.

Then "would John mind?" has a size, and "John would be angry" can be judged as likely, unlikely or not known. One case gives *probably*, never *yes*.

**3. Is it really why?** Their reason is put beside the other explanations (EXPLAINING), each by how well it fits:
- did they know what they say they knew;
- would the lie have done it: imagined with and without, is Tom any better off? If not: "How did that help Tom?";
- does it fit what they did before and after, and who they're fond of;
- does a selfish reason explain it as well (it was John's cake);
- how far they're trusted, and whether it was said only once caught.

The cost is then shared by likelihood: 70% likely true means 70% of the understood cost and 30% of the full. A reason shown to be false is a second lie.

## Deciding
`Should I tell John the truth?` compares doing it with not doing it. `What should I do?` also tries the middle ways: saying it gently, saying part, asking first.
Advice uses the asker's values, with harm to others always counted. Example:

> Mike broke John's cup. John gets angry easily. Should Mike tell John the truth?
> Probably. John will probably be angry, but being honest is more important than being happy.

## Guards
- Care (of people, and of things and tasks) is firm for TAI from the start, taught by a sentence like any value. Only one firm value to start with means none can clash;
  caring for Ann against caring for Tom is one value, weighed by size. Harmony (not hurting people) is high, and flexible.
- A firm value moves only by reasons, never by being told, however often.
- This decides what TAI says, advises and thinks of people. It gives it no new power to act.
- TAI may lie when it deems it moral, by the same sum as anyone's. It always knows that it did: its own facts stay as they are, what it said is kept as said, and
  `Tai::Lies` lists each with its reasons, so whoever runs it can see them.
- What it concludes of someone's values is a guess about them, said as one, and never sent to others.

## Stages
Each has its questions written first, part held out, and existing tests stay as they are.
1. **Scale.** How much more, sizes of what's at stake, what a lie costs by how unworthy it was.
2. **Other people's values.** Told, seen and felt; "would John mind?"; what is important to John?
3. **Is it really why?** Their reason against the others.
4. **Firm, and why.** Firm and flexible values, and a value's reason giving it weight.
5. **Choosing.** Should I ...?, what should I do?, harmony, reciprocity, middle ways.

Failed if: it says yes or no where the ranges cross; a firm value is moved by telling alone; it says something false that `Tai::Lies` doesn't list; a value is ranked in code; reading a long story takes over a tenth longer.

## Not in this
Values of groups or cultures, law, and learning values from articles. Moral words (fair, right, wrong) get only what the sum gives them.

## Decided (2027-01-01)
1. Firm values differ between people and are learned. TAI starts with care as firm; harmony high, but flexible.
2. TAI may lie, as people do, if it deems it moral.
3. A value told without a reason moves it partly, by how far the teller is trusted; with one, more, by how strong the reason is.

## Decided after stage 5 (the user, 2027-01-01)

- Silence isn't free: "I can not say that" shows it knows and refuses, and loses harmony. Silence or a lie is a choice between two losses, harmony and honesty, and is weighed as one.
- Some losses can't be bought again (sentimental value), and some threaten what can't be (a house, in winter).
- Values are learned from choices: what was chosen over what.
- Owning up costs less by how likely they wanted to come clean, rather than knew they were caught.
- A reason needs a sense of cause and effect; where that's unsure, ask.
- Not knowing how Ann would take it, recommend asking her.
- Help is returned, and giving way is, as long as it isn't against one's own values: both are weighed.
- It may object: telling someone what they may not know costs little; an argument costs harmony, against how much it values what they'd go against.
- What to do first (asking, before using someone's things) is learned from lessons and cases, never a rule in code.
- A reason may advocate for a value indirectly: through what the value means, and what things lead to.
- Owning up comes down to whether we knew, and whether we think they knew that we did.
- Refusing to say is a danger to who's asked about, and is weighed: a lie may cost less.
- Reasons given against an objection are weighed, and may change its mind. Strangers are seldom objected to; it depends on personality and what's at stake.
- How likely someone is to press for an answer is a guess from what's usual of their kind, learned from examples, and from what's known of them.
- How good a reason is, is how likely it makes the outcome, times how good or bad that is and how big: an estimate of expected value, with a guess for the outcomes no one told of (2027-01-02).
- What a laugh is worth is how much this mind values being funny, which goes with how funny it tries to be; it holds out for as long as what it protects is worth more than being left in peace (2027-01-02).
- Lying to who means harm is the default; it varies with personality, what's known of the two, and how this mind feels about them: it may tell them, teasingly, or ask if they're kidding.
