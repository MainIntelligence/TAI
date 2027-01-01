# Speech: TAI says what it means, and hears what's meant

## Why
TAI is to run from startup and be talked to. Today it reads and writes lines of text, with punctuation standing in for a voice (`Heard.rise`,
`pause`, `comma`, `*dog*` for stress). This design gives it the voice, and ears that use what the mind expects.

Two things make it different from a speech program put in front of TAI:
- **Saying:** the voice is told the meaning, not only the words. A text-to-speech program has to guess which *read* is the past, and which word matters.
  TAI knows both.
- **Hearing:** sounds alone are ambiguous. What was said is chosen by sound *and* by what can be parsed, what's being talked about and what this
  person tends to say. That's how the user set the order for choosing meanings: fit, sound, clues, then what's usual.

## What there is (checked 2026-12-30)
| | |
|---|---|
| `~/Source/Speech` | Speaks English with no libraries, in one recorded voice (CMU ARCTIC jmk). 0.24 s to make 4.8 s of speech. |
| Its recordings | 54 minutes, 1132 sentences, one speaker, each sound's time labelled: enough to start teaching ears with. |
| Its known gap | *read* and *read* sound the same: it can't tell homographs apart. |
| Pronunciations | Of the 881 single English words in TAI's dictionary, 578 have a sound on their page and 861 are in the CMU dictionary (126,052 words). |
| TAI's reading | Loading and reading a 15-word sentence takes about 0.03 s, so many guesses at what was said can each be read. |
| This machine | 16 cores, no use of the graphics chip planned, 12 GB of memory with 3 to 4.5 GB safe to use, 340 GB of disk free. A microphone and PipeWire. |

## Goals
- Say any reply aloud, with the stress, rises and pauses its meaning calls for.
- Hear English from a microphone, on this machine only, and end up with the same meanings typing gives.
- Voice cues reach the flavors that already exist: question, contrast, emphasis, pauses, and later sarcasm.
- Never block the mind. It can be interrupted while it talks, and it hears while it thinks.
- Everything written here: no libraries, no service, nothing sent anywhere.

Not goals: a perfect transcript, music, noisy crowds, languages but English (the parts are kept per language so another can follow), or speaking in
the voice of someone it has heard.

It has failed if it acts on something nobody said, if it needs the network to hear, or if adding the mind's expectations doesn't lower the number of
words misheard compared to sound alone.

## 1. How words sound
One place answers "how is this said?", for saying and hearing both.
- **From:** the CMU dictionary (its page's origin says which way, when there are several), then the word's page, then a guess from its letters (Speech's rules or small network).
  A guess is marked, like a guessed word, and gives way when the word is heard or looked up.
- **By sense and form, not spelling:** *lead* the metal, *read* the past, a *record* and to *record*. The page gives sounds by origin. What it doesn't
  separate (a verb's past, a noun against its verb) goes in a small data file per language.
- **One set of sounds:** IPA throughout. A table in `Data/speech/en` maps the CMU dictionary's and the voice's names to it.
- Forms are built as spelling is: the ending of *dogs* is /z/, of *cats* /s/. That's morphology by sound, as data.

This also closes today's gap where "does cat rhyme with hat?" needs the network.

## 2. Saying
`Speak.h` already makes the words from the meaning and its flavor. A second pass goes over the same choices and gives the voice:

| Meaning or flavor | Voice |
|---|---|
| which sense, which form | which pronunciation |
| yes/no question | rise at the end |
| contrast, emphasis | that word higher, longer, louder; the ones after it flat |
| already being talked about | unstressed |
| clause and list ends, topic said first | short pause, unfinished pitch |
| how sure it is | pace and a fuller fall; small, so it isn't an act |
| warmth, energy (personality) | pitch range and speed, within limits |

The sound itself is Speech's engine moved over: durations, pitch, then recorded pieces joined. Its data is kept as binary files loaded at run time, not
as headers: compiling TAI already takes 3.4 GB.

Speech is made a phrase at a time on its own thread. If someone starts talking, it stops at the next word, and the mind knows **which words were said**:
what wasn't said aloud wasn't told.

## 3. Sound in and out
A thread owns the microphone and one the speaker, each passing pieces through a queue, as `Errand.h` does for the network.
- **Reaching the devices:** by the sound server's own protocol over its local socket, written here as the networking was. If that turns out to be more
  than it's worth, `arecord` and `aplay` through a pipe do the same job meanwhile. A small machine with no sound server uses the kernel's interface.
- **Is it speech?** Loudness and pitch against the room's usual level, learned as it goes. Only then does anything heavier run.
- **Its own voice** isn't to be heard as someone's: what's being played is known, so it's subtracted. First version: it listens for an interruption only
  by loudness while it talks, and works best with headphones.
- Anything can stand in for the microphone: a file, or the voice of section 2. Tests need no hardware.

## 4. From sound to likely sounds
Every 10 ms becomes some 40 numbers (how loud each band of pitch is). A small network says how likely each speech sound is there.
- **Size:** about 2 million weights, 8 MB. By arithmetic that's a few percent of one core while someone talks.
- **Taught here,** by a training program written for it, as Speech's networks were. First on the 54 labelled minutes. Then on many speakers: recordings
  with their text but no timing, which the first network lines up, then learns from, and again.
- **Which recordings:** LibriSpeech's 100-hour clean set: people reading public-domain books, 6.3 GB, licensed CC BY 4.0. It's read in pieces, never all in
  memory. I estimate about an hour a pass and a night or so in all; one speaker's 54 minutes should take under a minute a pass. The recordings stay out of
  the repository, the weights go in, with the attribution.
- **The user's own voice:** reading some 50 sentences aloud (five minutes) shifts it toward them. After that it adjusts by itself from sentences it was sure of.

One speaker is enough to prove the parts work. It isn't enough to hear anyone else well, so the many-speaker set matters more than any cleverness.

## 5. From likely sounds to a meaning
1. **Words that fit the sound.** The pronunciations form a tree. The likeliest paths through it are followed as the sound comes in, each losing out when it
   falls too far behind. What's next is hinted by how often words follow one another, and by who's talking and what's been said (precursors).
2. **A few whole guesses,** some 20, kept with how well each fits the sound. *Two*, *too* and *to* are all kept: sound can't choose.
3. **The mind reads each.** A guess that parses whole, whose verbs take what they're given, and that's about what's being talked of, gains. These are
   the scores the parser and `Context.h` give today, weighed against the sound's.
4. **How sure it is** goes with the meaning. A fact heard unclearly is believed less, by the existing sureness ranges.
5. **Close calls are asked about,** naming the two: "Did you say bat or bad?" Not more often than its patience for asking allows.
6. **Mishearings are undone** by what exists: "I said bat" goes back to before the sentence and hears it again (corrections).

Choosing among whole guesses comes first because it leaves the parser alone. If the right words are often in none of the 20, the chart can take all
the paths at once: a later change, made only if measured to be needed.

**What writing gave for free, and speech doesn't:**
- *Capitals.* Today a capital marks a name. Heard, *mark* or *Mark* is chosen by names known, who's been met, and whether a name fits there.
- *Unknown words.* A stretch that no known word fits, where a word belongs, becomes a new word: its sounds kept, its spelling guessed and marked. It can
  ask how it's spelled, now that it knows letters.
- *Clean sentences.* "Um", restarts ("the dog, the cat ran") and half words. A restart replaces what it repeats the shape of.

## 6. What the voice adds
Pitch, loudness and length for each word, against that speaker's usual. They fill the places punctuation fills now, but as strengths from 0 to 1
where today it's yes or no: a weak rise is a weak hint.
- rise at the end => question; pause => sentence or clause end; stressed word => contrast or emphasis
- flat or drawn-out praise after bad news => more reason to take it as sarcasm (the guess `Sarcastic` makes from meaning alone today)
- **who's talking,** from the voice's average shape: the same person as before, or someone new it can ask the name of. Then what's told goes to the right source.
  Several cues are weighed together, not the voice alone, so others can be added. One to come with the 3D world (agreed 2026-12-31): where the sound is.
  Footsteps, how far away two alike voices are, and which way someone faces when they speak tell them apart even with no camera.

Mood from the voice is a hint about that sentence, not a fact kept about the person.

## 7. What's kept, and when it listens
A microphone hears people who never chose to talk to it, so this is part of the design, not a setting for later.
- Sound is let go once it's understood, or at most a minute after. Never written to disk unless the user asks for a recording by name.
- What's kept is what's kept today: meanings, facts and who said them.
- A voice's shape is known only from this mind's life, so it stays, by the rule for what's sent. "Forget my voice" removes it.
- "Stop listening" closes the microphone, and only typing or a click opens it again. While it's closed nothing can be heard, not even a name.
- It says when it's listening, on screen, and in words when asked.

**What it listens to is a contest, not a rule.** Everything heard pulls at its attention: more so the louder and clearer it is, if it's said to it or has its
name in it, if it's about what's being talked or thought about, or about someone it knows, or if it's surprising. What it's doing pulls the other way.
- The greatest pull is understood fully. A lesser one is followed in part: its words are had, and thought about only if there's time. Under a
  floor that rises with how busy it is, it's let go. This is what `Glance` and `Matters` weigh today for one interruption, for all that's heard.
- Talk between others is learned from. Whoever said it is its source, it's believed as any report is, and "you" in it is whoever they were talking to, not TAI.
- It doesn't answer what wasn't said to it, unless what it knows matters enough to them (`Worth`), and then rarely.
- What it overheard of someone's life stays with it, by the rule for what's sent. "Forget what you just heard" takes it back.
- "Don't listen to them" is someone asking it to occupy itself: that pull is held down until they leave or it's told otherwise.

## Approaches weighed
1. **Sounds, then the mind chooses the words (chosen).** Small enough to teach here. Uses what TAI is good at. Homophones, names and unknown words have a
   natural place. Most parts to build.
2. **One large network from sound to text.** The best transcripts elsewhere. But it needs far more recordings and computing than this machine has, or
   someone else's network, and it hides its doubts, which are just what the mind can settle.
3. **Compare what's heard with what TAI would say, spoken by its own voice.** No teaching needed, but another person's voice is too unlike it. Kept for one use:
   Speech's artificial voices give labelled test sentences for free.

## Stages
Each is a pull request, with the whole suite passing and its own tests.

1. **How words sound.** (built 2026-12-30) Section 1: the pronunciations as data, by sense and form, and `Tai::Sounds`. Rhymes and "sounds like" work offline.
2. **Saying.** Speech's engine in TAI, driven by meaning. `Tai::Voice`, `-aloud`. Tested by the sounds, stress and pitch it's given; how it sounds is for the user to judge.
3. **Sound in and out.** The threads, telling speech from silence, pitch and pauses, being interrupted. Tested from files.
4. **Ears.** The training program and the network, one speaker and then many. Measured: sounds wrong per hundred, on speakers it never heard.
5. **Words and meaning.** Guesses, read by the mind. Measured: words wrong per hundred, by sound alone and then with the mind. That's the number this design stands on.
6. **What the voice adds.** Strengths for rises, pauses and stress; names, new words, restarts; who's talking, and to whom.
7. **Conversation.** All of it at once, with the user's own voice: taking turns, interrupting, asking when unsure, its own voice left out, what it listens to when several things pull at it.

Speaking comes first: it's nearly there, it's useful by itself, and it makes the test sentences for hearing.

## Risks
- **Hearing may not be good enough.** The largest risk. I found no published result for a network this small on these recordings, so I have no figure to promise.
  Stage 4 measures it early. If it's poor, the ways out are more recordings (LibriSpeech has about 1000 hours), a larger network, or leaning on the user's own voice.
- **Read books aren't talk.** People speaking to TAI are faster and less clear. Only stage 7's own sentences will show how much that costs.
- **The mind hears what it expects.** If expectation counts for too much, it hears what it wants to. So the sound's score sets a floor no expectation can
  lift a guess over, and tests include unexpected sentences said clearly.
- **Slowness.** 20 guesses at 0.03 s is over half a second before thought. Most of that time is loading, which happens once, but it has to be measured on long sentences.

## Decided by the user (2026-12-30)
1. **The recordings:** any set that's free to use with credit. LibriSpeech's 100 hours to begin with, and more if stage 4 shows they're needed.
2. **Talk not meant for it is learned from,** as people do: a stimulus isn't ignored, unless one is busy with something else or a greater one is there (section 7).
3. **Its voice** stays the recorded one.
4. **Hearing the user:** they'll read some 50 sentences for stage 4. Those stay on this machine.
