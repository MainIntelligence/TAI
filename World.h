#pragma once
#include <climits>
#include <algorithm>
#include <string>
#include <vector>
#include "Context.h"
#include "Speak.h"
#include "Persona.h"
#include "Source.h"

/******************** SITUATION MODEL ***********************/
/* What the mind holds about the world it has been told of: particular things (referents) and what is true of them
   (facts). The parse is about words; this is about the things the words point at. "John saw a dog. It barked."
   is two facts about the same two referents: PAST(seeing(@3, @4)), PAST(barking(@4)).
   Referents (Entity), from noun phrases in a meaning (in normal form, CanonTerm):
     I / you      this mind itself (@1, always) and whoever is talking to it (@2). In thought (Tai::Think) there
                  is no one else: I is this mind (inner speech, narrating while solving a problem)
     a dog, two dogs, apples (bare plural)   a new referent
     the dog, the animal, this dog           the latest referent the description fits (its kind is a dog, or under
                                             animal; said traits agree), else a new one (the park: known to them)
     my girlfriend, John's dog               owned: the speaker's girlfriend (determiners have an owner property)
     John         a name: the same referent every time it's said
     it / he / she / they                    the latest fitting referent: it a non-person, he/she a person, they plural
     my sister and I                         a group, with its members
     every dog, no dog, baseball (a bare noun), two hours (an amount): not referents, kept as said
   Facts: a meaning with its referents put in (@n). Terms are stored once, so a fact said again is the same term:
   it affirms what is known (seen goes up) rather than adding a copy. A relative clause is a fact of its own:
   "I saw the man who ate the apple" holds that he ate it. What a clause says someone thinks stays inside that fact.
   The copula teaches the referent: the dog is big (trait big), John is a teacher (kind teacher).
   Generic facts are about kinds, not things: "a hammer is a tool", "dogs bark" (present tense, indefinite subject).
   They're kept as said, and teach the tree (TEACHING): kinds and their slots.
   Questions and commands aren't facts: nothing is told.
   Recount: what was understood, said back from this mind's side (your I is its you), minimal: each fact once,
   each referent by its shortest description that tells it apart. First mentions keep their determiner (a dog).
   he/she check sex (World::Sex: told by a pronoun, a kind, a trait or a name, as its definition has them).
   //PROBLEM: he/she don't check gender (the tree has none) (done 2026-12-14: Sex)
   PROBLEM: it/they take the latest fit, not the most salient one.
   //PROBLEM: one world per conversation; facts have no time yet beyond their tense (Context.h has the timeline)
   (done: TIMES and LIFE give timelines; WORLDS gives others' beliefs and suppositions inside this one) */
constexpr uint32_t SELF = 1, SPEAKER = 2;  //referent IDs of this mind and of whoever is talking to it
constexpr uint32_t FIRST_THING = 3;        //the first referent that isn't one of the two talking

struct Entity {
  uint32_t id = 0;
  //uint32_t kind = 0;             //concept: dog (0: unknown, John)  (Kind)
  uint32_t noun = 0;               //as first described, without its determiner: big(dog), PLURAL(apple)
  uint32_t head = 0;               //the bare noun: dog, PLURAL(dog)
  uint32_t det = 0;                //determiner of the first mention: a, the, 2 (0: none, a bare plural)
  uint32_t name = 0;               //a name: John*
  uint32_t title = 0;              //the title it's called by, before its name (Mr: Mr Smith), a word term; 0 none
  uint32_t pron = 0;               //a pronoun it's only known by (he, with no one to be): its concept
  //uint32_t owner = 0;            //referent: my girlfriend => SPEAKER  (Owner)
  //std::vector<uint32_t> members; //a group: my sister and I  (Members)
  //std::vector<uint32_t> traits;  //adjective terms said of it: big; and phrases: of(straw) (a house of straw)  (Traits)
  int ord = 0;                     //its place in order, told: the third pig (3), the first house
  int count = 0;                   //a group of how many: three little pigs (3)
  uint32_t in = 0;                 //the group it's one of: the first pig, of the three little pigs
  bool plural = false;
  //char sex = 0;                  //'m' or 'f' once told (he, a woman, Mary): GENDER; 0 not known  (ToldSex)
  bool hidden = false;             //only implied (the others in "we"): pronouns and descriptions don't find it
  int seen = 1;                    //times mentioned
  int last = 0;                    //when last mentioned (World::tick), for pronouns and "the"
  int since = 0;                   //the timeline when it came up (World::clock + 1: the fact it came up in)
  Sure trust = TRUST_PERSON;       //as a source: how far what it says is believed (Belief.h)
  bool reference = false;          //a reference work looked in (Wiktionary): what it says is background, not the story
  bool aside = false;              //it came up only in a definition looked up (someone, in one's gloss): nothing said means it
  bool alleged = false;            //described as alleged one (World::Allege), the accusation taken
  bool shifted = false;            //described as a former / future one (World::Shift), its times told
  uint32_t taken = 0;              //the noun a denying adjective took back: teacher (John is a former teacher)
  uint32_t event = 0;              //what happened, that it is: the fight (World::events)
  uint32_t as = 0;                 //the referent it turned out to be: the same wolf in a story told again (LIFE)
  /* Forgetting (World.h FOLDING): what was known of it that's gone in detail; how often it dealt with this mind or whoever it talks to; when
     what was last known of it was heard (a name's). A group others fold into: how many did, and of how many each quality is known */
  std::vector<uint32_t> faded;
  int bond = 0;
  int quiet = 0;                   //World::now then, 0: something's remembered
  int folded = 0;                  //how many this group stands for, 0: no such group
  uint32_t home = 0;               //...and what it was in, or whose
  std::map<uint32_t, int> were;    //...tall: 2
  uint32_t from = 0;               //the group it was taken out of again
  uint32_t in1 = 0;                //the group it was put into (Fold)
  std::vector<uint32_t> names;     //...what those in it were called: no longer told, but known when heard
  int line = 0;                    //the timeline it was met on
  uint32_t version = 0;            //the real one a story's one is its version of: Paris, in a tale (ACCOUNTS)
  //std::map<std::string, Prop> measured;  //ranges told of it (Rex is four years old, Tom is bigger than a dog): MEASURES  (Measures)
  /* What it is, as a concept (Tree.h ONES: tree.nodes[One()]), each where a kind has it: its kind the parent, its sex a link (male), a
     group's members its ones, what it's like its quality slot (as said, in order: big, of(straw)), whose it is its owner slot, what it
     measures its properties (age). So SlotEntries gives its own qualities, then its kind's.
     A kind not said is the broadest thing it's taken for (a name: a person), sure of nothing (Sure{}: Kind is 0) */
  Node node;
  uint32_t One() const { return ONES + id; }
  uint32_t Kind() const { return node.sure.lo > 0 ? node.parent : 0; }
  void SetKind(uint32_t k) { node.live = true; node.parent = k ? k : name ? CORE(person) : pron && ToldSex() ? CORE(animal) : CORE(thing); node.sure = k ? GIVEN : Sure{}; }
  char ToldSex() const {
    for (const Link& l : node.also) { if (l.parent == CORE(male)) { return 'm'; } if (l.parent == CORE(female)) { return 'f'; } }
    return 0;
  }
  void SetSex(char s) {
    std::erase_if(node.also, [](const Link& l) { return l.parent == CORE(male) || l.parent == CORE(female); });
    if (const uint32_t y = s == 'm' ? CORE(male) : s == 'f' ? CORE(female) : 0) { node.also.push_back({y}); }
  }
  std::vector<uint32_t> Members() const { std::vector<uint32_t> out; for (uint32_t n : node.ones) { out.push_back(n - ONES); } return out; }
  void SetMembers(const std::vector<uint32_t>& ids) { node.ones.clear(); for (uint32_t i : ids) { node.ones.push_back(ONES + i); } }
  std::vector<uint32_t> Traits() const { std::vector<uint32_t> out; for (const Slot& s : node.slots) { if (s.key == CORE(quality)) { out.push_back(s.val); } } return out; }
  void AddTrait(uint32_t t) { node.slots.push_back({.key = CORE(quality), .val = t}); }
  void AddNewTrait(uint32_t t) { if (!IsIn(t, Traits())) { AddTrait(t); } }
  template <class F> void DropTraits(const F& which) { std::erase_if(node.slots, [&](const Slot& s) { return s.key == CORE(quality) && which(s.val); }); }
  void SetTraits(const std::vector<uint32_t>& ts) { DropTraits([](uint32_t) { return true; }); for (uint32_t t : ts) { AddTrait(t); } }
  uint32_t Owner() const;  //a referent, 0: no one's told of (its slot of having: who has it)
  void SetOwner(uint32_t o);
  const std::map<std::string, Prop>& Measures() const { return node.props; }
  std::map<std::string, Prop>& Measures() { return node.props; }
  bool operator==(const Entity&) const = default;
};

//Why a fact is believed or doubted: a source that said it (or its opposite), and how many times
struct Just {
  uint32_t source = 0;    //referent
  bool against = false;   //it said the opposite: the dog didn't run
  int times = 1;
  float likely = 1;       //how sure it said it was (HEDGES: probably 0.75, possibly 0.4): its support scales by this
  bool operator==(const Just&) const = default;
};

/* Why a fact is believed besides what was said (World.h REASONS): a rule applied to other beliefs, its premises.
   Tweety flies: rule almost all birds fly, premise Tweety is a bird. As sure as its weakest link (premises and
   rule), times the rule's share; recomputed every review, so a premise doubted takes the conclusion with it */
struct Reason {
  uint32_t rule = 0;               //the rule as a meaning (almost all birds fly), 0 if none to say (a definition met)
  std::vector<uint32_t> premises;  //the beliefs it rests on, as fact terms: PRESENT(being(@3, a(bird)))
  Sure sure = GIVEN;               //how sure the rule is
  Share share = ALL;               //how many of the cases the rule holds for: all is strict, less is a default
  bool against = false;            //it says the opposite: no penguin flies (all penguins don't)
  bool support = true;             //it gives support (false: an explanation only, the support comes from a proof)
  bool own = false;                //this mind's own opinion, formed while thinking (OPINIONS): a prediction, a choice
  bool Strict() const { return share.All(); }
  bool operator==(const Reason&) const = default;
};

//What an event did to someone's goals (World.h EMOTIONS): who felt it, how good or bad (-1..1), the word for it
struct Feeling {
  uint32_t who = 0;       //referent
  float val = 0;          //-1 (it stopped their goals) .. 1 (it met them)
  const char* kind = "";  //the mood adjective it's said with: afraid, relieved, happy, sad, disappointed, hopeful
  uint32_t about = 0;     //the goal fact it was about (0: their life itself: harm)
  bool operator==(const Feeling&) const = default;
};

/* Something that happened, as a concept (World.h EVENTS; Tree.h ONES: tree.nodes[ONES + EVENTS + its number]): one of its doing (eating),
   and of event. Its slots are its parts: who did it, what it was done to, and by each preposition what it was with, at or in */
struct Occurrence {
  uint32_t meant = 0;  //the referent a noun means it by: the meal, the fight; 0 none yet
  Node node;
  bool operator==(const Occurrence&) const = default;
};

struct Fact {
  uint32_t term = 0;       //PAST(loving(@1, @3)), always the positive form: "not" is evidence against
  bool generic = false;    //about kinds: a hammer is a tool
  std::vector<Just> just;  //its evidence
  Sure sure;               //from the evidence (World::Weigh)
  float conflict = 0;      //how much the evidence disagrees
  bool ask = false;        //a contradiction to ask about: the same source said both, or the sources balance
  bool settled = false;    //a contradiction the sources' trust decided (the outweighed lost trust once)
  bool taught = false;     //generic, and merged into the dictionary
  float known = 0, unknown = 0;  //generic: what the dictionary already said for / against it when first told
  bool given = false;      //generic, and the dictionary has it as given: proof
  float proof = 0;         //how strongly it's proven (World::Proof): overrules denials that don't refute it
  bool alleged = false;    //said by an accuser only (an alleged thief): possibly so (World::Allege)
  int line = 0;            //the timeline it's on (World.h TIMES): 0 reality, else a story's
  bool implied = false;    //what a description said with it (a former teacher: was one, isn't now): not recounted
  double tlo = -INFINITY, thi = INFINITY;  //when, on reality (seconds, wall clock): PAST up to the telling, PRESENT at it
  std::vector<Reason> why; //what it follows from (REASONS), rebuilt every review
  Sure told;               //from what was said alone, without the reasons (a rule is revised by what's told, not by itself)
  float reasoned = 0;      //support from reasons whose premises are believed (only the rule a default: probably)
  float hedge = 0;         //every source that said it hedged (HEDGES): the surest's likelihood (probably 0.75); 0 if one didn't
  int when = 0;            //its place on the timeline: told order (World.h TIMELINE), 0 for kinds
  int at = 0;              //when it was last heard or used (World::now: FORGETTING)
  double stability = 0;    //its memory's half-life, in moments (FORGETTING): set when told, longer each rehearsal
  double gist = 1;         //how much it's worth keeping as the timeline stands (FADING): stability's multiplier
  std::vector<Feeling> felt;  //what it did to who it touched (EMOTIONS), appraised when told
  float surprise = 0;      //how sure the mind was of otherwise before it was told (EMOTIONS): 0 expected .. 1
  float shift = 0;         //how much it moved its timeline's outcome space (OUTCOMES): how much it matters
  float expected = 0;      //how sure it was of it already (a habit kept, a conclusion told): what can be made again
  //uint32_t only = 0;       //only the dog ran: the referent (@3) nothing else in its place does; the dog only ran: its verb, the
  //                         //only thing it did (World.h ONLY); 0 none
  std::vector<uint32_t> onlys;  //only the dog ran: the referent (@3) nothing else in its place does; the dog only ran: its verb, the
                                //only thing it did; both, told both ways (World.h ONLY)
  Flavor said;                  //the attitude it was told with (fortunately: stance; sarcastic): recounted so (ATTITUDE)
  uint32_t event = 0;           //what happened, that it says did (World::events): 0 if it's no happening (Rex is brown)
  bool odd = false;             //it went against what was known of its kind when it was told (ACCOUNTS): a pig talked
  float mark = 0;               //how strongly a quiet moment bookmarked it, 0..1 (KEEPING)
  bool kept = false;            //moved to where memories last, by a rest (KEEPING)
  std::string opens;            //the words it was opened with, if a story could be (HOW STORIES BEGIN): once upon a time
  uint32_t of = 0;              //what its this or that is: a fact told just before (this scared the pigs)
  std::string words;            //the sentence it was told in, this conversation (not kept: Tai::Understand), and
  uint32_t heardAs = 0;         //what was read from it: how it was said is worked out from them when recounted (Recount)
  bool Heard() const { return !just.empty(); }
  int seen() const { int n = 0; for (const Just& j : just) { n += j.times; } return n; }
  bool operator==(const Fact&) const = default;
};

//What World::Note watches whole (the rest of its state: its vectors are banks)
#define WORLD_REST(X) X(taught) X(taughtAt) X(quoter) X(quoted) X(living) X(timing) X(doerNow) X(saidOf) X(pointedTo) X(inside) X(anyone) X(speaker) X(clock) X(proved) X(wanted) X(bases) X(canAsked) X(basesAsked) X(ties) X(tieAsked) X(tiesNot) X(asking) X(tick) X(now) X(bind) X(roles) X(heard) X(coargs) X(byref) X(doubts) X(line) X(accuser) X(last) X(hedge) X(hard) X(listener) X(toldThem) X(liked) X(goalWeight) X(lastGoal) X(lastAct) X(motives) X(acted) X(actOther) X(evid) X(evidN) X(resolved) X(telling) X(keyTerm) X(recognized) X(since) X(causesSeen) X(lastTold) X(speaking) X(retold) X(retoldFrom) X(alias) X(matched) X(lastMatch) X(away) X(supposed) X(made) X(registers) X(heardFrom) X(politeFrom) X(hints) X(vouched) X(cues) X(taleAt) X(markedAt) X(tallies) X(testing) X(asked1) X(wonderings) X(wonderedOf)

struct World {
  Bank<Occurrence> events{Occurrence{}};  //what happened (EVENTS): index = its number, 0 none
  Bank<Entity> ents{Entity{}, Entity{SELF}, Entity{SPEAKER}};  //index = ID, 0 none
  uint32_t speaker = SPEAKER;          //who "I" is in what's being read: SELF in thought
  Bank<uint32_t> kinds;         //kinds that came up, in order (what to wonder about)
  int clock = 0;                       //the timeline so far: facts told (TIMELINE)
  std::vector<std::pair<uint32_t, Reason>> proved;  //what working back showed (BACKWARD), rederived each review
  std::vector<uint32_t> wanted;        //premises a proof was missing: asked (Does Tweety have wings?)
  bool asking = false;                 //resolving a question: a / some X stays a pattern (any X), not a new referent
  Bank<Fact> facts;
  int tick = 0;
  int now = 0;                         //moments passed: sentences heard, steps of thought, time let pass (FORGETTING)
  std::map<uint32_t, uint32_t> bind;  //noun phrase term => referent, while a relative clause is read
  std::map<uint32_t, int> roles;      //referent => its argument slot in the last sentence's main verb (0 subject)
  std::vector<std::string> heard;     //the words of the sentence being absorbed, as said (Roles: who came first)
  std::vector<uint32_t> coargs;       //referents already in the verb being read: "he loved her" isn't one person
  bool byref = false;  //teaching what only a reference said (Review: Classify links, not doubts)
  std::vector<std::pair<uint32_t, uint32_t>> doubts;  //(kind, class) told but clashing with the dictionary: a dog is a tool

  World() { ents[SELF].trust = TRUST_SELF; }
  void Clear() { *this = World{}; }
  bool operator==(const World&) const = default;
  /* The mind's own world: what changes in it is noted (Undo.h), so a correction puts it back. Its vectors are
     banks (noted by element); everything else is watched (kept whole when it changes) */
  void Note() {
    events.logs = true;
    for (auto* b : {&ents.logs, &facts.logs, &kinds.logs, &lines.logs, &causes.logs, &absorbed.logs, &opined.logs, &replies.logs, &guesses.logs, &whys.logs, &hyps.logs,
                    &confirming.logs, &pairs.logs, &forgotten.logs, &spoken.logs, &requests.logs, &traitAsks.logs}) { *b = true; }
#define WATCH(x) Watch(x);
    WORLD_REST(WATCH)
#undef WATCH
  }

  /******************** TIMES ***********************/
  /* Timelines: this mind's reality (line 0, wall-clock time: what's told now happens now, what's told in the past
     happened before the telling) and the stories it's told (each its own line, events in told order: Fact.when).
     A fiction (once upon a time) is never placed on reality; a true account would be, over the range it happened
     PROBLEM: only "once upon a time" opens a story's line; non-fiction (yesterday, in 1990) isn't placed yet; dates
     and durations (for two hours) don't set times */
  //struct Line { std::string name; bool real = true; };
  struct Line {
    std::string name;
    bool real = true;
    int parent = 0;      //the line it branched off: this mind's life (LIFE)
    int from = 0;        //the moment (now) it began
    uint32_t story = 0;  //the story it is (a referent: told on the life line)
    int same = -1;       //a story heard before (the line first heard): told again
    bool known = false;  //compared with the stories heard before
    int claim = 0;       //does whoever told it say it was so? 1 yes, -1 it's made up, 0 not said (ACCOUNTS)
    float likely = 1;    //how likely that is, when it's only by how it was opened (HOW STORIES BEGIN); 1 once told
    bool operator==(const Line&) const = default;
  };
  Bank<Line> lines{{"reality", true}};
  int line = 0;  //the line what's told now goes on
  static inline double still = 0;  //a stopped clock, for tests that compare two minds (0: the real one)
  static double Now() { return still ? still : (double)std::time(nullptr); }
  //A told fact's place on reality, by its tense: PRESENT now, PAST before now, FUTURE after
  void Place(Fact& f) const {
    f.line = line;
    if (line && AboutStory(f.term)) { f.line = lines[line].parent; }  //I will tell you a story: the life line's, not the story's (LIFE)
    if (line && HeadIs(f.term, "PRESENT") && (Mentions(f.term, speaker) || Mentions(f.term, SELF))) { f.line = lines[line].parent; }  //I am bored, said while telling one: the teller now
    if (!line) { if (const int l = StoryOnly(f.term)) { f.line = l; return; } }  //the wolf was old, said once the story's over: the story's still
    if (!lines[line].real) { return; }
    double now = Now();
    std::string tag = Name(Head(f.term));
    if (tag == "PRESENT") { f.tlo = f.thi = now; }
    else if (tag == "PAST") { f.thi = now; }
    else if (tag == "FUTURE") { f.tlo = now; }
  }
  //A story begins (once upon a time: a fiction): what follows goes on its own line
  void Opens(uint32_t t) {
    //std::function<bool(uint32_t)> fiction = [&](uint32_t x) {  //(was: the dictionary's flag fiction on once upon a time)
    //  Term y = T(x);
    //  if (y.k == TK::Sym) { return NodeOf(x) && tree.Flag(NodeOf(x), "fiction"); }
    //  for (uint32_t a : y.args) { if (fiction(a)) { return true; } }
    //  return false;
    //};
    //if (!fiction(t)) { return; }
    float tale = 0;
    for (const std::string& o : Openings(t)) { tale = std::max(tale, TaleLikely(o)); }
    if (taleAt && !MadeUp(line) && NewHere(t)) { tale = std::max(tale, TALE_AT); }  //Tom told me a fairy tale. a dog talked: this is it
    if (tale < TALE_AT) { return; }
    taleAt = 0;
    if (asThem) { return; }  //their view of a story is on the story's line (ThinkAs): once upon a time doesn't open another
    //lines.push_back({"story " + std::to_string(lines.size()), false});
    //line = lines.size() - 1;
    Branch();
    lines[line].likely = tale;
  }
  /******************** HOW STORIES BEGIN ***********************/
  /* That a story isn't of the real world is told by how it opens, which is learned:
       told         fairy tales often begin with once upon a time (the kind's prop opens), and fairy tales are fictional: so what opens so likely
                    is. Stories that begin with long ago are usually made up: the words themselves (cues)
       experience   each time what was opened so turned out made up (I made it up, that was a fairy tale; or, told so, by what went against
                    what's known in it) or so (it's a true story), it's counted (cues): after two that were made up, the third is taken so
     What's taken so opens a timeline of its own (Opens), as made up as that is likely; told otherwise, it's as told, and counts
       PROBLEM: only opening words tell, not who tells it, nor how it's told
       PROBLEM: how do fairy tales begin? isn't answered from it (do they begin with once upon a time? is) */
  struct Cue { float made = 0, so = 0; bool operator==(const Cue&) const = default; };
  std::map<std::string, Cue> cues;  //words a telling was opened with => how those turned out
  uint32_t taleAt = 0;              //a made-up story just said to have been told: what comes next may be it (0 none)
  static constexpr float TALE_AT = 0.7f;   //how likely it must be to be taken for a made-up story
  static constexpr float TOLD_CUE = 6;     //how many times being told of an opening counts for
  static bool Fictional(uint32_t k) {
    if (!k || !tree.Is(k, CORE(story))) { return false; }
    const Link* l = ClassLink(k, CORE(fictional));
    return l && !l->share.None() && l->share.lo >= TypeTree::DEFAULT_LO;
  }
  //How likely what's opened with these words is made up; 0 if nothing says
  float TaleLikely(const std::string& words) const {
    float made = 0, so = 0;
    if (const auto it = cues.find(words); it != cues.end()) { made = it->second.made; so = it->second.so; }
    const std::string one = MentionedIn1(words);
    for (uint32_t n = 1; n < tree.nodes.size(); n++) {
      const Prop* p = tree.nodes[n].live ? tree.PropOf(n, "opens") : nullptr;
      if (p && IsIn(one, p->words)) { (Fictional(n) ? made : so) += TOLD_CUE; }
    }
    return made + so <= 0 ? 0 : (made + 0.5f) / (made + so + 1.5f);  //1 made up of 1: 0.6, 2 of 2: 0.71; told: 0.87
  }
  static std::string MentionedIn1(std::string words) { std::ranges::replace(words, ' ', '_'); return words; }
  //The words t's sentence opens with that tell when or where it's set, before what it says: once upon a time, a long time ago; each part of them that's known of too
  std::vector<std::string> Openings(uint32_t t) const {
    std::vector<std::string> out;
    std::set<std::string> in;  //the words of what's round the clause
    const std::function<void(uint32_t)> words = [&](uint32_t x) {
      const Term y = T(x);
      if (y.k == TK::App) { for (uint32_t a : y.args) { words(a); } return; }
      std::string w = Lower(y.s ? tree.Spell(y.s) : Name(x));
      while (w.ends_with('*')) { w.pop_back(); }
      for (std::istringstream ws(w); ws >> w;) { in.insert(w); }
    };
    for (uint32_t x = t; IsApp(x);) {
      const uint32_t h = NodeOf(Head(x));
      if (IsApp(x, 1) && (IsTagSym(Head(x)) || h == CORE(there))) { x = Arg(x, 1); continue; }
      if (IsApp(x, 1) && BranchNodeOf(Head(x)) == CORE(adverb) && IsClause(Arg(x, 1))) {
        if (const std::string n = tree.Name(h); n.contains(' ')) { AddNew(out, n); }  //wherever it's said: there was once upon a time a king
        words(Head(x));
        x = Arg(x, 1);
        continue;
      }
      if (IsApp(x, 2) && BranchNodeOf(Head(x)) != CORE(action) && IsClause(Arg(x, 1)) && !IsClause(Arg(x, 2))) { words(Head(x)); words(Arg(x, 2)); x = Arg(x, 1); continue; }  //ago(..., a(long(time)))
      break;
    }
    std::string said;
    int n = 0;
    for (const std::string& w : heard) {
      std::string one, low = Lower(w);
      bool of = true;
      for (std::istringstream ws(low); ws >> one;) { of &= in.contains(one); n++; }
      if (!of) { break; }
      said += Sep(said) + low;
      if (n > 1) { AddNew(out, said); }  //one word (then, yesterday) opens anything
    }
    return out;
  }
  //Does clause t bring in someone or something new, saying nothing of those met: a dog talked, there was a king?
  bool NewHere(uint32_t t) const {
    bool met = false, some = false;
    const std::function<void(uint32_t)> look = [&](uint32_t x) {
      if (!IsApp(x)) { met |= IsPronoun(NodeOf(x)) || RefId(x) || IsName(x); return; }
      if (IsApp(x, 1) && Definiteness(Head(x)) == 'd') { met = true; }
      if (IsApp(x, 1) && Definiteness(Head(x)) == 'i') { some = true; }
      for (int i = 1; i <= Arity(x); i++) { look(Arg(x, i)); }
    };
    look(t);
    return some && !met;
  }
  //What was opened with words turned out made up, or so
  void Turned(const std::string& words, bool made1, float by = 1) { if (!words.empty()) { Cue& c = cues[words]; (made1 ? c.made : c.so) += by; } }
  //The words the account on line l, or fact f of this mind's life, was opened with: its scene's, for one
  std::string OpenedWith(int l, const Fact* f = nullptr) const {
    if (!f) { for (const Fact& o : facts) { if (o.line == l && !o.opens.empty()) { return o.opens; } } return ""; }
    for (const Fact* o = f; o >= facts.data(); o--) { if (o->line == f->line && o->Heard() && !o->generic && !o->opens.empty()) { return o->opens; } }
    return "";
  }
  //The words t says something begins with, and what does (PLURAL(fairy tale)); "" if it says no such thing
  static std::string BeginsWith(uint32_t t, uint32_t& what) {
    if (!IsApp(t)) { return ""; }
    if (IsApp(t, 2) && NodeOf(Head(t)) == CORE(with) && IsMention(Name(Arg(t, 2)))) {
      uint32_t c = Arg(t, 1);
      while (IsApp(c, 1) && !IsVerb(Head(c))) { c = Arg(c, 1); }
      if (IsApp(c) && (NodeOf(Head(c)) == CORE(starting) || NodeOf(Head(c)) == CORE(opening))) { what = Arg(c, 1); return MentionedIn(Name(Arg(t, 2))); }
    }
    for (int i = 1; i <= Arity(t); i++) { if (const std::string w = BeginsWith(Arg(t, i), what); !w.empty()) { return w; } }
    return "";
  }
  /* What's told of how stories of a kind begin (fairy tales often begin with once upon a time: kept with the kind), or of what those that
     begin so are (stories that begin with long ago are usually made up, are fairy tales: kept with the words). true if t said such a thing */
  bool ToldOpening(uint32_t t) {
    uint32_t what = 0;
    const std::string words = BeginsWith(t, what);
    if (words.empty() || HasWh(t)) { return false; }
    Share sh = ALL;
    bool neg = false;
    for (uint32_t x = t; IsApp(x) && Arity(x) <= 2 && !IsVerb(Head(x)); x = Arg(x, 1)) { Share s; if (ShareOf(Head(x), s)) { sh = s; } if (NodeOf(Head(x)) == CORE(not_)) { neg = !neg; } }
    if (IsApp(what, 1)) { Share s; if (ShareOf(Head(what), s)) { sh = s; } }
    neg |= sh.hi < TypeTree::DEFAULT_LO;  //rarely, never
    const uint32_t main = MainVerb(t), sub = main && Arity(main) ? Arg(main, Name(Arg(main, 1)) == "_" && Arity(main) > 1 ? 2 : 1) : 0;
    uint32_t in = 0;
    if (sub && !BeginsWith(sub, in).empty()) {  //stories that begin so are ...
      const int made1 = SaidMade(t);
      if (!made1) { return false; }
      Turned(words, (made1 > 0) != neg, TOLD_CUE);
      return true;
    }
    const uint32_t w = KindWord(IsApp(what, 1) && ShareSaid(Head(what)) ? Arg(what, 1) : what);
    if (!w) { return false; }
    const uint32_t k = Kind(w, CORE(story), Sure{TrustOf(speaker).lo, 1});
    if (!k || !tree.Is(k, CORE(story))) { return false; }
    std::vector<std::string> ws = tree.nodes[k].props.contains("opens") ? tree.nodes[k].props["opens"].words : std::vector<std::string>{};
    if (neg) { std::erase(ws, MentionedIn1(words)); } else { AddNew(ws, MentionedIn1(words)); }
    if (ws.empty()) { tree.nodes[k].props.erase("opens"); } else { tree.nodes[k].props["opens"].words = ws; }
    return true;
  }
  //Does t say of what it's about that it's made up (1), or true (-1)? 0 neither
  static int SaidMade(uint32_t t) {
    const uint32_t c = MainVerb(t);
    if (!c || Arity(c) < 2) { return 0; }
    const std::string both = CORE(making_up) ? tree.Name(CORE(making_up)) : "";
    if (NodeOf(Head(c)) == CORE(making_up) || (NodeOf(Head(c)) == CORE(making) && !both.empty() && UpIn(t, both.substr(both.find(' ') + 1)))) { return 1; }
    if (NodeOf(Head(c)) != CORE(being)) { return 0; }
    uint32_t q = Arg(c, 2);
    const bool neg = IsApp(q, 1) && NodeOf(Head(q)) == CORE(not_);
    if (neg) { q = Arg(q, 1); }
    const int is = NodeOf(q) == CORE(fictional) || Fictional(NodeOf(KindWord(q))) ? 1 : NodeOf(q) == CORE(true_) ? -1 : 0;
    return neg ? -is : is;
  }
  //Fables are made up, myths aren't true: they're fictional, the one way it's kept
  static uint32_t MadeUpKind(uint32_t t) {
    const uint32_t c = MainVerb(t);
    if (!c || Arity(c) < 2 || !Generic(t) || HeadIs(t, "QUESTION")) { return t; }
    const uint32_t s = Arg(c, Name(Arg(c, 1)) == "_" ? 2 : 1), k = NodeOf(KindWord(s));
    const int is = k && tree.Is(k, CORE(story)) ? SaidMade(t) : 0;
    if (!is || (NodeOf(Head(c)) == CORE(being) && NodeOf(Arg(c, 2)) == CORE(fictional))) { return t; }
    const uint32_t f = Present(MkApp(W(CORE(being)), {s, W(CORE(fictional))}));
    return is > 0 ? f : Negated(f);
  }
  //Tom told me a fairy tale: what comes next may be it
  void TaleTold(uint32_t r) {
    const uint32_t s = Telling(r) ? RefId(ToldThing(Untensed(r))) : 0;
    if (s && Fictional(ents[s].Kind()) && std::ranges::none_of(lines.Vec(), [&](const Line& l) { return l.story == s; })) { taleAt = s; }
  }
  static bool IsStory(uint32_t k) { return k && tree.Is(k, CORE(story)); }
  /* A former teacher was one and isn't now; a future one will be and isn't yet (their adjective's when): said as
     facts at those times, the speaker's word */
  void Shift() {
    for (int id = FIRST_THING; id < ents.size(); id++) {
      Entity& e = ents[id];
      uint32_t head = e.taken ? e.taken : e.head;
      if (e.shifted || DenyOf(id) != 's' || !head || e.plural) { continue; }
      e.shifted = true;
      const Prop* w = tree.PropOf(DenyAdj(id), "when");
      std::string when = w && !w->words.empty() ? w->words[0] : "past";
      uint32_t is = MkApp(W(CORE(being)), {Ref(id), MkApp(W(CORE(a)), {head})});
      uint32_t a = Add(MkApp(MkTag(when == "future" ? "FUTURE" : "PAST"), {is}), false);  //John was a teacher
      uint32_t b = Add(Negated(Present(is)), false);                                                //and isn't now
      for (Fact& f : facts) { if ((f.term == a || f.term == b) && f.just.size() == 1) { f.implied = true; } }
    }
  }

  /******************** TERMS ***********************/
  static Term T(uint32_t t) { return terms.Get(t); }
  static uint32_t NodeOf(uint32_t t) {
    Term x = T(t);
    return x.k == TK::Sym && x.s && tree.senses[x.s].live ? tree.senses[x.s].node : 0;
  }
  static std::string Name(uint32_t t) { Term x = T(t); return x.k == TK::Sym ? syms.Name(x.v) : ""; }
  static std::string BranchOf(uint32_t t) { uint32_t n = NodeOf(t); return n ? tree.Branch(n) : ""; }
  static uint32_t BranchNodeOf(uint32_t t) { uint32_t n = NodeOf(t); return n ? tree.BranchNode(n) : 0; }  //compared with CORE(action) (Core.h)
  //Concept n as a word in a meaning: its key (Tree.h LANGUAGES), W(CORE(being)) (Core.h); a bare ? if there's none
  static uint32_t W(uint32_t n) {
    if (!n) { return MkTag("?"); }
    if (tree.IsOne(n)) { return Ref(n - ONES); }  //something in particular: @5
    uint32_t s = tree.nodes[n].name;
    return SenseWord(s);
  }
  static uint32_t Concept(const std::string& ref) { std::string err; return tree.Find(ref, err); }
  static uint32_t Head(uint32_t t) { Term x = T(t); return x.k == TK::App ? x.args[0] : 0; }
  static bool HeadIs(uint32_t t, const char* tag) { return Name(Head(t)) == tag; }  //PAST(run(John*)): PAST
  static int Arity(uint32_t t) { Term x = T(t); return x.k == TK::App ? (int)x.args.size() - 1 : 0; }
  static uint32_t Arg(uint32_t t, int i) { return T(t).args[i]; }
  static bool IsTagSym(uint32_t t) { Term x = T(t); return x.k == TK::Sym && !x.s && !syms.Name(x.v).empty() && std::isupper((unsigned char)syms.Name(x.v)[0]) && !syms.Name(x.v).ends_with("*"); }

  //A referent's term: @3
  static uint32_t Ref(uint32_t id) { return MkTag("@" + std::to_string(id)); }
  static uint32_t RefId(uint32_t t) {
    std::string n = Name(t);
    return n.size() > 1 && n[0] == '@' ? (uint32_t)std::stoul(n.substr(1)) : 0;
  }

  //What t names, as a concept: a word's, or something in particular's (Tree.h ONES)
  static uint32_t OneOrKind(uint32_t t) { const uint32_t id = RefId(t); return id ? ONES + id : NodeOf(t); }

  //A word as a term, by its concept's canonical sense (or the first sense of a spelling): the, a, you, and
  //The concept keyed w (on branch), as a word in a meaning; a word for it if no key is (Tree.h LANGUAGES)
  static uint32_t Word(const std::string& w, const std::string& branch = "") {
    for (int keys = 1; keys >= 0; keys--) {
      for (uint32_t s : tree.SensesOf(w)) {
        uint32_t n = tree.senses[s].node;
        if ((keys && !tree.IsKey(s)) || (!branch.empty() && tree.Branch(n) != branch)) { continue; }
        return SenseWord(s);
      }
    }
    return MkTag(w);
  }

  //Is t a clause: a verb applied, or anything under a tense (PAST(bark*(...)): a guessed verb), under any tags?
  static bool IsClause(uint32_t t) {
    Term x = T(t);
    if (x.k != TK::App) { return false; }
    std::string h = Name(x.args[0]);
    if (BranchNodeOf(x.args[0]) == CORE(action) || h == "PAST" || h == "PRESENT" || h == "FUTURE") { return true; }
    for (int i = 1; i < x.args.size(); i++) { if (IsClause(x.args[i])) { return true; } }
    return false;
  }

  //A proper name: an unknown capitalized word (John*)
  static bool IsName(uint32_t t) {
    Term x = T(t);
    std::string n = Name(t);
    //return x.k == TK::Sym && !x.s && n.size() > 1 && std::isupper((unsigned char)n[0]) && n.ends_with("*");
    if (!(x.k == TK::Sym && !x.s && n.size() > 1 && std::isupper((unsigned char)n[0]) && n.ends_with("*"))) { return false; }
    bool letter = true;  //N*, X₀*: a letter (math: Notation.h), not a name
    for (size_t i = 1; i < n.size() && n[i] != '*';) { int m; letter &= Sub(CodeAt(n, i, m)); i += m; }
    return !letter;
  }

  bool IsPerson(const Entity& e) const {
    static uint32_t person = CORE(person);
    if (e.id == SPEAKER || e.id == SELF || e.name) { return true; }
    return e.Kind() && person && tree.Is(e.Kind(), person);
  }

  //Animals are he or she too (the wolf wanted to eat the pig. He blew the house down)
  bool IsAnimal(const Entity& e) const {
    static uint32_t animal = CORE(animal);
    return e.Kind() && animal && tree.Is(e.Kind(), animal);
  }

  /******************** GENDER ***********************/
  /* A referent's sex: 'm', 'f', 0 not known (either fits). Told (he: World::Pronoun sets it, so Zorbina is old, she
     can barely walk makes Zorbina female), else a trait (a male dog), else its kind's link to the dictionary's sex
     classes (girl: thing +female; adjective > sex > male, female: feature classes like carnivorous), else what the language
     says its name or kind is (Mary: the mother of Jesus; a princess: a female aristocrat), else its kind's parents'.
     The two talking are 0: I and you aren't he or she */
  char Sex(const Entity& e) const {
    if (e.ToldSex() || e.id < FIRST_THING) { return e.ToldSex(); }
    for (uint32_t tr : e.Traits()) {
      //std::string n = Name(tr);
      //if (n == "male") { return 'm'; }
      //if (n == "female") { return 'f'; }
      if (NodeOf(tr) && tree.Is(NodeOf(tr), CORE(male))) { return 'm'; }
      if (NodeOf(tr) && tree.Is(NodeOf(tr), CORE(female))) { return 'f'; }
    }
    if (e.Kind() && tree.Is(e.Kind(), CORE(male))) { return 'm'; }  //a boy, a king (the dictionary's links)
    if (e.Kind() && tree.Is(e.Kind(), CORE(female))) { return 'f'; }
    if (e.name) {
      std::string n = Name(e.name);
      while (!n.empty() && n.back() == '*') { n.pop_back(); }
      std::ranges::transform(n, n.begin(), [](unsigned char c) { return std::tolower(c); });
      if (char c = lex.NameSex(n)) { return c; }
    }
    for (uint32_t k = e.Kind(); k; k = tree.nodes[k].parent) {
      if (char c = KindSex(k)) { return c; }
      if ((k) == CORE(person) || (k) == CORE(animal) || (k) == CORE(concept_)) { break; }
    }
    return 0;
  }
  //Can he (sex 'm') or she ('f') mean e? Unless e is known to be the other
  bool SexFits(const Entity& e, char sex) const { char s = Sex(e); return !sex || !s || s == sex; }
  //Could e be a he or she: a person or an animal, or a thing of a kind not known (the zorp: she makes it one)
  bool Animate(const Entity& e) const {
    return IsPerson(e) || IsAnimal(e) || (e.Kind() && (tree.Is(e.Kind(), CORE(sex)) || tree.Is(e.Kind(), CORE(creature)))) || (!e.Kind() && e.noun && !e.pron && e.Members().empty()) ||  //the female: she
           (e.pron && e.ToldSex() && !e.plural);  //someone only known as he: he cut the bush. did he cut the bush?
  }

  /******************** REFERENTS ***********************/
  Entity& New() {
    ents.push_back(Entity{(uint32_t)ents.size()});
    ents.back().last = ++tick;
    ents.back().since = clock + 1;
    ents.back().line = line;
    ents.back().aside = speaker < ents.size() && ents[speaker].reference;
    ents.back().SetKind(0);
    return ents.back();
  }
  uint32_t Mention(uint32_t id) {
    ents[id].seen++;
    ents[id].last = ++tick;
    if (speaker < ents.size() && !ents[speaker].reference) { ents[id].aside = false; }
    return id;
  }

  //Only in a definition, and it's no definition being read now: not what he, or the duck, is
  bool Aside(const Entity& e) const { return e.aside && speaker < ents.size() && !ents[speaker].reference; }
  //The latest referent that passes ok, 0 if none (people other than the two talking, for he/she)
  /* For a pronoun in argument slot of verb: the best of the referents that pass ok and aren't the verb's other
     arguments. Best: suits the verb's expectation, then had the same role last sentence (John met Mary. He loved
     her: he is John, her is Mary), then was its subject (John loved Zach. Mary gave him a book: John; John was loved
     by Zach. He smiled: John, the subject as said), then the latest */
  template <class F> uint32_t Latest(F ok, uint32_t verb, int slot) const {
    uint32_t best = 0;
    std::tuple<int, int, int, int> bk{-1, 0, 0, 0};
    for (int i = FIRST_THING; i < ents.size(); i++) {
      const Entity& e = ents[i];
      if (e.hidden || e.reference || Aside(e) || !ok(e) || IsIn(e.id, coargs)) { continue; }
      auto r = roles.find(e.id);
      //std::tuple<int, int, int, int> k{Suits(e, verb, slot), r != roles.end() && r->second == slot, r != roles.end() && r->second == 0, e.last};
      std::tuple<int, int, int, int> k{Suits(e, verb, slot), r != roles.end() && r->second == slot, r != roles.end() ? 2 - std::min(r->second, 2) : 0, e.last};  //what was done to over where: put the glass on the table, it broke
      if (k > bk) { bk = k; best = i; }
    }
    return best;
  }
  template <class F> uint32_t Latest(F ok) const {
    uint32_t best = 0;
    for (int i = FIRST_THING; i < ents.size(); i++) { if (!ents[i].hidden && !Aside(ents[i]) && ok(ents[i]) && (!best || ents[i].last > ents[best].last)) { best = i; } }
    return best;
  }

  //The kind that wants or avoids being q (the dictionary's: animals avoid being hungry), so can be: 0 none
  static uint32_t Minded(uint32_t q) {
    for (uint32_t n = 1; n < tree.nodes.size(); n++) {
      if (!tree.nodes[n].live) { continue; }
      for (const char* k : {"wants", "avoids"}) { if (const auto it = tree.nodes[n].props.find(k); it != tree.nodes[n].props.end() && it->second.Has(tree.Name(q))) { return n; } }
    }
    return 0;
  }
  uint32_t saidOf = 0;  //the quality being said of a pronoun: they were hungry
  /* What's known of kind k says of its being in slot of verb, or, being, having quality q: 3 it does (dogs bark), 2 it can (animals are hungry),
     0 it can't (an apple isn't hungry), 1 nothing */
  static int Fitness(uint32_t k, uint32_t verb, int slot, uint32_t q) {
    if (!k || !verb || slot < 0) { return 1; }
    if (verb == CORE(being)) {
      if (!q || slot) { return 1; }
      int a = tree.Applies(q, k);
      if (const uint32_t y = a > 0 ? tree.SaidOf(q) : 0; y && tree.Flag(y, "broad")) { return 1; }  //cold: said of nearly anything, so it tells nothing
      if (a < 0) { if (const uint32_t y = Minded(q)) { a = tree.Is(k, y) ? 1 : tree.Outside(k, y) ? 0 : -1; } }
      return a < 0 ? 1 : a ? 2 : 0;
    }
    if (slot == 0) {
      for (const SlotEntry& sl : tree.SlotEntries(k, CORE(behavior))) {
        if (NodeOf(Head(sl.val)) != verb || !sl.sure.Believed() || Arity(sl.val) != 1) { continue; }
        if (sl.share.None()) { return 0; }
        if (sl.share.lo >= TypeTree::DEFAULT_LO) { return 3; }
      }
    }
    return tree.Applies(verb, k, slot) == 0 ? 0 : 1;
  }
  /* How well e suits argument slot of verb, by what the verb expects (Tree.h expect: eating: [animal, food]):
     2 known to fit, 1 can't tell (no expectation, or an unknown kind: bone*), 0 doesn't fit. A name is a person */
  int Suits(const Entity& e, uint32_t verb, int slot) const {
    const auto* ex = verb ? tree.Expect(verb) : nullptr;
    const uint32_t only = e.Members().empty() ? 0 : ents[e.Members()[0]].Kind();  //a dog and a dog: dogs
    if (const int f = Fitness(e.Kind() ? e.Kind() : only && std::ranges::all_of(e.Members(), [&](uint32_t m) { return ents[m].Kind() == only; }) ? only : 0, verb, slot, saidOf); f != 1) { return f; }
    uint32_t kind = e.Kind() ? e.Kind() : IsPerson(e) ? CORE(person) : 0;
    if (std::string err; !kind && e.pron) { if (const Prop* p = tree.PropOf(e.pron, "refers"); p && !p->words.empty()) { kind = tree.Find(p->words[0], err); } }  //he, whoever he is: an animal
    if (!ex || slot >= ex->size() || (*ex)[slot].empty() || !kind) { return 1; }
    for (uint32_t n : (*ex)[slot]) { if (tree.Is(kind, n)) { return 2; } }
    return 0;
  }

  /* Does verb expect something in slot that nothing said fits? Then "it" there is that thing, unnamed: in "it rains",
     raining expects weather (what rains has to be up there first), and the ground can't */
  bool Unfilled(uint32_t verb, int slot) const {
    const auto* ex = verb ? tree.Expect(verb) : nullptr;
    if (!ex || slot >= ex->size() || (*ex)[slot].empty()) { return false; }
    for (int i = FIRST_THING; i < ents.size(); i++) {
      const Entity& e = ents[i];
      if (!e.hidden && !e.plural && e.Members().empty() && !e.pron && Suits(e, verb, slot) >= 2) { return false; }
    }
    return true;
  }
  //PRESENT(raining(it)) => PRESENT(PROGRESSIVE(raining(it))): it rains, with nothing named that rains: it is raining
  uint32_t Impersonal(uint32_t t) const {
    if (!HeadIs(t, "PRESENT") || Arity(t) != 1) { return t; }
    uint32_t c = Arg(t, 1);
    if (!IsApp(c) || Arity(c) != 1 || !IsVerb(Head(c)) || tree.Name(NodeOf(Arg(c, 1))) != "it") { return t; }
    if (!Unfilled(NodeOf(Head(c)), 0)) { return t; }
    return MkApp(Head(t), {MkApp(MkTag("PROGRESSIVE"), {c})});
  }

  //Everyone in the last event told that had two or more in it, each on their own (a lion met a mouse): who they are
  std::vector<uint32_t> LastTogether() const {
    for (int i = (int)facts.size() - 1; i >= 0; i--) {
      const Fact& f = facts[i];
      if (f.generic || !f.Heard()) { continue; }
      std::vector<uint32_t> ids;
      std::function<void(uint32_t)> in = [&](uint32_t t) {
        uint32_t id = RefId(t);
        if (id >= FIRST_THING && id < ents.size() && !ents[id].plural && ents[id].Members().empty() && !ents[id].hidden && Animate(ents[id]) && !IsIn(id, ids)) { ids.push_back(id); }
        if (IsApp(t)) { for (uint32_t a : T(t).args) { in(a); } }
      };
      in(f.term);
      if (ids.size() > 1) { return ids; }
    }
    return {};
  }
  uint32_t doerNow = 0;  //who does what the phrase being read is about (took him to her palace: the queen)
  bool timing = false;  //it is said to be a time (it was summer)
  bool living = false;  //they are said to be someone (friends): only the living will do
  /* A pronoun's referent: I, you, we, it, he, she, they. 0 for others (someone, this, who): they stay as said.
     verb, slot: where it stands. The latest referent that suits the verb's expectation wins (I gave the dog a bone.
     It ate the bone: the dog, as eating expects an animal), else the latest */
  uint32_t Pronoun(uint32_t n, uint32_t verb = 0, int slot = 0) {
    std::string w = tree.Name(n);
    if (w == "me") { return Mention(speaker); }
    //if (w == "you") { return Mention(SELF); }  //said to this mind (or, in thought, by it to itself)
    if (w == "you") { return Mention(addressed ? addressed : SELF); }  //said to this mind (or, in thought, by it to itself), or to whoever's addressed (John, sit down)
    if (tree.Flag(n, "reflexive")) { return coargs.empty() ? 0 : Mention(coargs[0]); }  //he saw himself: the one who saw
    uint32_t id = 0;
    if (w == "us") {  //we: the speaker and others. One "we" per conversation for now
      id = Latest([&](const Entity& e) { return e.pron == n; });
      if (!id) {  //the others aren't this mind: said back, "we played" is "you and some people played"
        Entity& o = New();
        o.SetKind(CORE(people));
        o.head = o.noun = W(CORE(people));
        o.plural = true;
        o.hidden = true;
        o.det = W(CORE(some));
        uint32_t others = o.id;
        Entity& g = New();
        g.pron = n;
        g.plural = true;
        g.SetMembers({speaker, others});
        return g.id;
      }
    } else if (w == "it") {
      if (Unfilled(verb, slot) || timing) { return 0; }  //it was summer: no thing was. it rains: nothing said can (the ground isn't up there): the weather, unnamed
      id = Latest([&](const Entity& e) { return !e.plural && e.Members().empty() && !IsPerson(e) && !e.pron; }, verb, slot);
    } else if (w == "him" || w == "her") {  //he/him, she/her: of the sex they say (GENDER)
      //id = Latest([&](const Entity& e) { return !e.plural && e.members.empty() && IsPerson(e); }, verb, slot);
      char sex = w == "him" ? 'm' : 'f';
      //id = Latest([&](const Entity& e) { return !e.plural && e.members.empty() && (IsPerson(e) || IsAnimal(e)) && SexFits(e, sex); }, verb, slot);  //the wolf: he
      id = Latest([&](const Entity& e) { return !e.plural && e.Members().empty() && Animate(e) && SexFits(e, sex); }, verb, slot);  //the wolf: he; the zorp: she
      if (id && !Sex(ents[id])) { ents[id].SetSex(sex); }  //the wolf, called he: a male now
    } else if (w == "them") {
      id = Latest([&](const Entity& e) {
        if (living && !std::ranges::all_of(e.Members(), [&](uint32_t m) { return Animate(ents[m]); })) { return false; }
        if (living && e.Members().empty() && !Animate(e)) { return false; }  //they were friends: not her teeth  //not a group with the speaker or this mind in it: we ate, they ran
        bool us = IsIn(SPEAKER, e.Members()) || IsIn(SELF, e.Members());
        return (e.plural || !e.Members().empty()) && e.pron != n && !us;
      }, verb, slot);
      if (std::vector<uint32_t> two = asking ? std::vector<uint32_t>{} : LastTogether(); two.size() > 1 && (!id || std::ranges::all_of(two, [&](uint32_t i) { return ents[i].last > ents[id].last; }))) { return Group(two); }  //a lion met a mouse. they were friends
    } else {
      return 0;
    }
    if (id) { return Mention(id); }
    Entity& e = New();  //he, with no one yet: someone only known as he
    e.pron = n;
    e.plural = w == "them";
    e.SetSex(w == "him" ? 'm' : w == "her" ? 'f' : 0);
    return e.id;
  }

  //A description taken apart: big(2(PLURAL(dog))) => kind dog, head PLURAL(dog), traits big, plural
  struct Desc {
    uint32_t kind = 0, head = 0, base = 0;
    std::vector<uint32_t> traits;
    int ord = 0, count = 0;  //the third pig; the two pigs
    bool plural = false;
  };
  /* Any noun can come before another and say what it's like: a robber girl has what makes one a robber, a stone house is of stone, a farmer
     boy. It's kept as said, a trait like any: which girl she is; and one that says what someone is (a robber) is likely so of them (LIKE A
     KIND). A word not known there says something of it too (a zorp girl) */
  static bool NounBefore(uint32_t h) {
    if (T(h).k != TK::Sym || IsTagSym(h) || Speaker::HasType(h, "thing.title")) { return false; }
    const uint32_t n = NodeOf(h);
    return n ? IsNoun(n) : Name(h).ends_with("*");
  }
  //Do two traits say the same: big, big; a stone house, a house of stone (of(stone), of(PLURAL(brick)))?
  static bool SameTrait(uint32_t a, uint32_t b) {
    if (a == b) { return true; }
    const auto of = [](uint32_t t) { uint32_t x = IsApp(t, 1) && NodeOf(Head(t)) == CORE(of) ? Arg(t, 1) : 0; return x && IsApp(x) && HeadIs(x, "PLURAL") ? Arg(x, 1) : x; };
    const uint32_t x = of(a), y = of(b);
    return (x && x == b) || (y && y == a);
  }
  //Are both said to be of something, and of nothing the same: of straw, of sticks?
  static bool OfAnother(const std::vector<uint32_t>& a, const std::vector<uint32_t>& b) {
    const auto of = [](uint32_t t) { return IsApp(t, 1) && (NodeOf(Head(t)) == CORE(of) || NodeOf(Head(t)) == CORE(about)); };
    return std::ranges::any_of(a, of) && std::ranges::any_of(b, of) && std::ranges::none_of(b, [&](uint32_t t) { return of(t) && HasTrait(a, t); });
  }
  static bool HasTrait(const std::vector<uint32_t>& ts, uint32_t tr) { return std::ranges::any_of(ts, [&](uint32_t t) { return SameTrait(t, tr); }); }
  static Desc Describe(uint32_t noun) {
    Desc d;
    uint32_t t = noun;
    while (IsApp(t, 1)) {
      uint32_t h = Head(t);
      Amount a;
      if (Name(h) == "GERUND") { break; }  //the wedding: one word, a doing
      if (Name(h) == "PLURAL") { d.plural = true; }
      else if (BranchNodeOf(h) == CORE(adjective)) { d.traits.push_back(h); }
      else if (int o = Ordinal(h)) { d.ord = o; }
      else if (int c = CountOf(h)) { d.count = c; }
      else if (NounBefore(h)) { d.traits.push_back(h); }  //a robber girl
      t = Arg(t, 1);
    }
    d.base = t;
    d.kind = NodeOf(t);
    d.head = d.plural ? MkApp(MkTag("PLURAL"), {t}) : t;
    return d;
  }

  //How many a number word or numeral says, exactly: three, 3 => 3. 0 if not one (some, 2..3)
  static int CountOf(uint32_t h) {
    Amount a;
    if (uint32_t n = NodeOf(h)) {
      const Prop* v = tree.PropOf(n, "value");
      if (!v || !v->range || v->lo != v->hi) { return 0; }
      a = {v->lo, v->typ, v->hi};
    } else if (T(h).k != TK::Sym || !AmountToken(Name(h), a) || a.lo != a.hi) { return 0; }
    return a.lo >= 1 && a.lo == std::floor(a.lo) ? (int)a.lo : 0;
  }
  //An ordinal word's place: 3rd => 3, 0 if it isn't one
  static int Ordinal(uint32_t h) {
    if (T(h).k != TK::Sym || T(h).s) { return 0; }
    std::string w = Name(h);
    size_t i = 0;
    while (i < w.size() && std::isdigit((unsigned char)w[i])) { i++; }
    std::string suf = w.substr(i);
    if (i == 0 || i > 6 || (suf != "st" && suf != "nd" && suf != "rd" && suf != "th")) { return 0; }
    return std::stoi(w.substr(0, i));
  }
  //The ordinal word for place n: 3 => 3rd (said: third)
  static uint32_t OrdinalWord(int n) {
    int t = n % 100, u = n % 10;
    std::string suf = t >= 11 && t <= 13 ? "th" : u == 1 ? "st" : u == 2 ? "nd" : u == 3 ? "rd" : "th";
    return MkTag(std::to_string(n) + suf);
  }

  //How a determiner introduces its noun: 'd' known (the, this, my), 'i' new (a, two, some), 0 not a referent (every, no)
  static char Definiteness(uint32_t det) {
    uint32_t n = NodeOf(det);
    std::string w = Name(det);
    if (n && tree.PropOf(n, "owner")) { return 'd'; }
    if (w == "the" || w == "this" || w == "that" || w == "these" || w == "those") { return 'd'; }
    if (w == "a" || w == "an" || w == "some" || w == "many" || w == "few" || w == "other" || w == "another") { return 'i'; }
    Amount a;
    if ((n && tree.PropOf(n, "value")) || (!T(det).s && AmountToken(w, a))) { return 'i'; }  //two dogs, 2 dogs
    return 0;
  }

  //Does referent e fit a definite description? Its kind is (under) the described one, or the same bare noun
  bool Fits(const Entity& e, const Desc& d, uint32_t owner) const {
    if (e.plural != d.plural || !e.Members().empty() || e.pron || e.hidden || e.id < FIRST_THING) { return false; }
    if (d.ord && e.ord && d.ord != e.ord) { return false; }  //the second pig isn't the first
    if (d.count && e.count && d.count != e.count) { return false; }  //the two pigs aren't the three
    if (d.kind && e.Kind()) { if (!tree.Is(e.Kind(), d.kind)) { return false; } }
    else if (Describe(e.head).base != d.base) { return false; }
    for (uint32_t tr : d.traits) {  //a said trait must not clash: the big dog isn't one said to be small
      for (uint32_t et : e.Traits()) { if (Clashes(tr, et)) { return false; } }
    }
    if (OfAnother(e.Traits(), d.traits)) { return false; }  //the house of sticks isn't the one of straw
    if (!owner || e.Owner() == owner) { return true; }
    const uint32_t has = OwnerNow(e.id);
    return has ? has == owner : Maker(e.id) == owner;  //Mary has a cat. Mary's cat is white: that one; the pig built a house: the pig's house
  }

  //Do adjectives a and b say the same end of one scale: little, small?
  static bool SameWay(uint32_t a, uint32_t b) {
    if (a == b) { return true; }
    if (!a || !b || tree.nodes[a].parent != tree.nodes[b].parent) { return false; }
    return (tree.Flag(a, "low") && tree.Flag(b, "low")) || (tree.Flag(a, "high") && tree.Flag(b, "high"));
  }
  //Two traits that can't both hold: different values of a quality that takes one (size: single; big, small), or opposites (awake, asleep)
  static bool Clashes(uint32_t a, uint32_t b) {
    uint32_t an = NodeOf(a), bn = NodeOf(b);
    if (!an || !bn || tree.IsAnc(an, bn) || tree.IsAnc(bn, an)) { return false; }
    for (uint32_t p = tree.nodes[an].parent; p; p = tree.nodes[p].parent) {
      if (tree.IsAnc(bn, p) && SameWay(an, bn)) { return false; }  //little, small: the same end of it
      //if (tree.IsAnc(bn, p)) { return tree.Flag(p, "single"); }  //the quality they share
      if (tree.IsAnc(bn, p) && tree.Flag(p, "single")) { return true; }  //the quality they share
    }
    return IsAdjective(an) && Opposed(an, bn);
  }

  /******************** ITS OWN DICTIONARY'S ANSWERS ***********************/
  /* What a word's meaning says that its place in the tree doesn't (Pages.h, TAI.h MeaningOf): what it's the opposite of, whose sex, the state
     it's of. The words that tell are the language's (grammar.txt definition-state, -averse, -sound) */
  static inline std::function<std::string(const std::string&)> doneIn;  //the verb a definition says it's the doing of (Define.h DoneIn)
  static inline std::function<const Meant*(uint32_t)> meaning;  //of a concept, nullptr: nothing kept
  static inline std::function<std::vector<std::string>(uint32_t)> against;  //the words its word's meanings are the opposite of, any of them
  static std::vector<std::string> Meaning(uint32_t n) {  //its words, ; where one way of saying it ends
    const Meant* m = meaning ? meaning(n) : nullptr;
    std::vector<std::string> out;
    std::string w;
    for (char c : (m ? m->text : "") + " ") {
      if (std::isalnum((unsigned char)c) || c == '-' || c == '\'' || (unsigned char)c >= 0x80) { w += std::tolower((unsigned char)c); continue; }
      if (!w.empty()) { out.push_back(w); w.clear(); }
      if (c == ';' || c == ',') { out.push_back(";"); }
    }
    return out;
  }
  static bool MeansBy(uint32_t n, const char* role) { return std::ranges::any_of(Meaning(n), [&](const std::string& w) { return lex.InRole(role, w); }); }
  //'m' or 'f', if the word of kind k says it: a male monarch, someone's daughter. 0: either
  static char KindSex(uint32_t k) {
    const auto of = [](uint32_t n) { return tree.Is(n, CORE(male)) ? 'm' : tree.Is(n, CORE(female)) ? 'f' : 0; };
    if (const char c = of(k)) { return c; }
    for (const std::string& w : Meaning(k)) {
      if (w == ";") { break; }
      for (uint32_t s : tree.WordSenses(w, 0)) { const uint32_t n = tree.senses[s].node; if (const char c = n == k ? 0 : of(n)) { return c; } }
    }
    return 0;
  }

  /******************** OPPOSITES ***********************/
  /* Two kinds of opposites. Neither lets both be so; absolute ones don't let neither be so either:
       scaled     hot, cold; big, small         the soup is hot: it's not cold. It's not hot: it may be warm
       absolute   awake, asleep; open, closed   the dog is not asleep: it's awake. A stone is neither: only what can be one of them (CanBe)
     Which words are opposites, entries say (Opposites). Which are absolute is worked out, not listed (Absolute): two values and no more of a
     quality that has one (male, female), or one's definition denies the other (awake: not in a state of sleep; dead: no longer having life),
     unless they're on a scale or told apart by degree (difficult: not easy, requiring great effort).
     So what's told of one is told of the other (InferOpposites, a reason like any), and a state told after its opposite ends it: what was
     told before was so (Supersede: the dog was asleep). Said by someone else it's word against word, as anything is
     How the new is told from the contradictory: CHANGING */
  struct Opposite1 { uint32_t node = 0; bool absolute = false; };
  static const std::vector<Opposite1>& Opposing(uint32_t a) {
    static std::map<uint32_t, std::vector<Opposite1>> had;
    static uint64_t gen = 0;
    static size_t size = 0;
    static uint32_t lang = 0;
    if (gen != tree.gen.v || size != tree.nodes.size() || lang != language) { had.clear(); gen = tree.gen.v; size = tree.nodes.size(); lang = language; }
    const auto it = had.find(a);
    if (it != had.end()) { return it->second; }
    std::set<uint32_t> os;
    const auto from = [&](uint32_t n) {
      if (const Prop* p = tree.PropOf(n, "against")) { for (const std::string& w : p->words) { for (uint32_t s : tree.SensesOf(w)) { os.insert(tree.senses[s].node); } } }
      else {
        if (against) { for (const std::string& w : against(n)) { for (uint32_t s : tree.WordSenses(w, 0)) { os.insert(tree.senses[s].node); } } }
      }
    };
    from(a);
    const uint32_t p = tree.nodes[a].parent;
    if (tree.Flag(a, "high") != tree.Flag(a, "low")) { for (uint32_t s : tree.nodes[p].kids) { if (tree.nodes[s].live && tree.Flag(s, "high") == tree.Flag(a, "low") && tree.Flag(s, "low") == tree.Flag(a, "high")) { os.insert(s); } } }  //big, small: the two ends of size
    if (tree.Flag(p, "single") && !tree.Is(a, CORE(relative))) { for (uint32_t s : tree.nodes[p].kids) { if (tree.nodes[s].live) { os.insert(s); } } }
    std::vector<Opposite1> out;
    for (uint32_t o : os) { if (o && o != a && tree.nodes[o].live && IsAdjective(o) && !SameWay(a, o)) { out.push_back({o, Absolute(a, o)}); } }
    return had[a] = out;
  }
  static bool Opposed(uint32_t a, uint32_t b, bool absolute = false) {
    const auto in = [&](uint32_t x, uint32_t y) { return std::ranges::any_of(Opposing(x), [&](const Opposite1& o) { return o.node == y && (o.absolute || !absolute); }); };
    return a && b && a != b && IsAdjective(a) && IsAdjective(b) && (in(a, b) || in(b, a));
  }
  static bool Absolute(uint32_t a, uint32_t b) {
    if (tree.Is(a, CORE(relative)) || tree.Is(b, CORE(relative))) { return false; }
    if (const uint32_t p = tree.nodes[a].parent; p == tree.nodes[b].parent && tree.Flag(p, "single")) { return std::ranges::count_if(tree.nodes[p].kids, [](uint32_t s) { return tree.nodes[s].live; }) == 2; }
    if (tree.Flag(a, "either") || tree.Flag(b, "either")) { return true; }  //found so when it was learned (TAI.h Put)
 //   if (tree.PropOf(a, "against") || tree.PropOf(b, "against")) { return false; }
    const Meant* x = meaning ? meaning(a) : nullptr;
    const std::string xs = x ? x->text : "";
    const Meant* y = meaning ? meaning(b) : nullptr;
    if ((x || y) && Denies(xs, tree.Name(a), y ? y->text : "", tree.Name(b))) { return true; }
    return false;
  }
  //Does one of two opposites' definitions deny the other (awake: not in a state of sleep), neither being a matter of degree?
  static bool Denies(const std::string& a, const std::string& aw, const std::string& b, const std::string& bw) {
    const auto words = [](const std::string& text) {  //the definition's words, not its examples'; ";" ends what a not is of
      std::vector<std::string> out;
      std::string w;
      for (char c : text.substr(0, text.find('"')) + " ") {
        if (std::isalpha((unsigned char)c) || c == '-') { w += std::tolower((unsigned char)c); continue; }
        if (!w.empty()) { out.push_back(w); w.clear(); }
        if (c == ';' || c == '.') { out.push_back(";"); }
      }
      return out;
    };
    const auto nodes = [](const std::string& w, auto&& f) { return std::ranges::any_of(tree.WordSenses(w, 0), [&](uint32_t s) { return f(tree.senses[s].node); }); };
    const auto no = [&](const std::string& w) { return nodes(w, [](uint32_t n) { const Prop* p = tree.PropOf(n, "share"); return n == CORE(not_) || (p && IsDeterminer(n) && p->hi <= 0); }); };
    const auto degree = [&](const std::string& w) { return nodes(w, [](uint32_t n) { return tree.Is(n, CORE(scaled)); }); };  //great effort, relatively small
    const auto says = [&](const std::string& w) { return w.size() > 2 && !nodes(w, [](uint32_t n) { const uint32_t br = tree.BranchNode(n); return br == CORE(preposition) || br == CORE(determiner) || br == CORE(conjunction) || br == CORE(pronoun) || tree.Is(n, CORE(being)) || n == CORE(having); }); };
    const std::vector<std::string> x = words(a), y = words(b);
    if (std::ranges::any_of(x, degree) || std::ranges::any_of(y, degree)) { return false; }
    const auto denies = [&](const std::vector<std::string>& d, const std::vector<std::string>& of, const std::string& name) {
      for (size_t i = 0; i < d.size(); i++) {
        for (const std::string& u : lex.Role("not-prefix")) { if (d[i].size() > u.size() + 2 && d[i].starts_with(u) && IsIn(d[i].substr(u.size()), of)) { return true; } }  //unobstructed, obstructed
        if (!no(d[i])) { continue; }
        for (size_t j = i + 1; j < d.size() && d[j] != ";"; j++) { if (d[j] == name || (says(d[j]) && IsIn(d[j], of))) { return true; } }
      }
      return false;
    };
    return denies(x, y, bw) || denies(y, x, aw);
  }
  /* Can something of kind k be one of opposites a, b? What either's said of, or the doing it's told by (asleep: in a state of sleep, what
     animals do). Not known: it can, or no one would say it isn't */
  static bool CanBe(uint32_t a, uint32_t b, uint32_t k) {
    if (!k) { return true; }
    for (uint32_t q : {a, b}) { if (const int s = tree.Applies(q, k); s >= 0) { return s; } }
    for (uint32_t q : {a, b}) {
      for (const std::string& x : Meaning(q)) {
        for (uint32_t s : tree.WordSenses(x, 0)) { if (const uint32_t n = tree.senses[s].node; tree.IsVerbConcept(n) && n != CORE(being) && n != CORE(having) && !DoneToThings(n)) { if (const int c = tree.Applies(n, k); c >= 0) { return c; } } }  //sleep: who does it; not shut, which is done to it
      }
    }
    return true;
  }
  /* A robber girl is likely a robber, and has what robbers have (LIKE A KIND): someone said to be like what someone can be. Not a stone
     house (no stone), a snow queen (snow's no one) */
  static constexpr float LIKE_LO = 0.5f, LIKE_HI = 0.95f;
  void InferLike() {
    for (int id = FIRST_THING; id < ents.size(); id++) {
      const Entity& e = ents[id];
      if (!e.Kind() || e.plural || !e.Members().empty() || e.pron || !tree.Is(e.Kind(), CORE(person))) { continue; }
      for (uint32_t tr : std::vector<uint32_t>(e.Traits())) {
        const uint32_t k = T(tr).k == TK::Sym && NounBefore(tr) ? NodeOf(tr) : 0;
        if (!k || !tree.Is(k, CORE(person)) || tree.Is(e.Kind(), k)) { continue; }
        DeriveFeature(id, Present(MkApp(W(CORE(being)), {Ref(id), AKind(e.Kind())})), MkApp(W(CORE(being)), {MkTag("_"), AKind(k)}), MkApp(tr, {WordTerm(e.Kind())}), {LIKE_LO, LIKE_HI}, {0.9f, 1});
        const uint32_t is = Present(MkApp(W(CORE(being)), {Ref(id), MkApp(W(CORE(a)), {MkApp(tr, {WordTerm(e.Kind())})})}));  //she is a robber girl
        for (uint32_t key : SlotKeys(k)) {  //what robbers do and have, unless girls don't
          for (const SlotEntry& sl : tree.SlotEntries(k, key)) {
            if (!sl.sure.Believed() || sl.share.lo < TypeTree::DEFAULT_LO || sl.share.None() || (key == CORE(quality) && Relative(NodeOf(sl.val)))) { continue; }
            const std::vector<SlotEntry> own = tree.SlotEntries(e.Kind(), key);
            const uint32_t claim = std::ranges::any_of(own, [&](const SlotEntry& o) { return o.val == sl.val; }) ? 0 : ClaimOf(key, sl.val, MkTag("_"));
            if (claim) { DeriveFeature(id, is, claim, MkApp(tr, {WordTerm(e.Kind())}), {LIKE_LO, LIKE_HI}, sl.sure); }
          }
        }
      }
    }
  }
  /******************** ALIKE ***********************/
  /* A zorp is like a wolf, is similar to one, looks like one; zorps and wolves are alike: a kind told to be like another (prop like) isn't
     one, but may have what the other has: does a zorp eat meat? Possibly. What it's like, and how (what both have that not all of the kind
     over them do), is said when asked. Examples (such as) are of the kind they're given for: animals such as mice: mice are animals.
       PROBLEM: in what they're alike isn't kept when told (like a wolf in its size) */
  struct Likeness { uint32_t x = 0, y = 0; bool looks = false; };
  static Likeness Alike(uint32_t c) {
    const auto bare = [](uint32_t t) { while (IsApp(t, 1) && BranchNodeOf(Head(t)) == CORE(adverb)) { t = Arg(t, 1); } return t; };
    const auto similar = [&](uint32_t t) { return NodeOf(bare(t)) == CORE(similar); };
    if (!IsApp(c, 2)) { return {}; }
    const uint32_t h = NodeOf(Head(c)), a = Arg(c, 1), b = bare(Arg(c, 2));
    if (h == CORE(being)) {
      if (IsApp(b, 1) && NodeOf(Head(b)) == CORE(like_preposition)) { return {a, Arg(b, 1)}; }
      if (IsApp(b, 2) && NodeOf(Head(b)) == CORE(to_preposition) && similar(Arg(b, 1))) { return {a, Arg(b, 2)}; }
      if (similar(b) && IsApp(a, 2) && NodeOf(Head(a)) == CORE(and_)) { return {Arg(a, 1), Arg(a, 2)}; }
      return {};
    }
    if (h == CORE(to_preposition) && IsApp(a, 2) && NodeOf(Head(a)) == CORE(being) && similar(Arg(a, 2))) { return {Arg(a, 1), b}; }  //very similar to
    if (h == CORE(like_preposition) && IsApp(a, 1) && NodeOf(Head(a)) == CORE(looking)) { return {Arg(a, 1), b, true}; }
    return {};
  }
  //Any of a kind: a wolf, wolves, gold; its concept
  static uint32_t AnyOne(uint32_t t) {
    if (IsApp(t, 1) && !HeadIs(t, "PLURAL") && Definiteness(Head(t)) != 'i') { return 0; }
    const uint32_t n = NodeOf(Learned(KindWord(t)));
    return n && IsNoun(n) && !IsPronoun(n) ? n : 0;
  }
  bool TeachLike(uint32_t t) {
    bool neg = false;
    const uint32_t c = HeadIs(t, "PRESENT") ? Untensed(t, neg) : 0;
    const Likeness l = c && !neg ? Alike(c) : Likeness{};
    const auto kind = [&](uint32_t x) { const uint32_t w = x ? KindWord(x) : 0; return !w || IsName(w) || HasWh(w) ? 0 : IsApp(x) ? Kind(w, 0, {0.6f, 1}) : AnyOne(x); };
    const uint32_t a = kind(l.x), b = a ? kind(l.y) : 0;
    if (!a || !b || a == b || !IsNoun(a) || !IsNoun(b)) { return false; }
    AddNew(tree.nodes[a].props["like"].words, tree.Name(b));
    Saw(a);
    return true;
  }
  //What k is told to be like, or is told to be like k
  static std::vector<uint32_t> LikeKinds(uint32_t k) {
    std::vector<uint32_t> out;
    std::string err;
    const auto of = [](uint32_t n) -> const Prop* { const auto it = tree.nodes[n].props.find("like"); return it == tree.nodes[n].props.end() ? nullptr : &it->second; };
    if (const Prop* p = of(k)) { for (const std::string& w : p->words) { if (const uint32_t n = tree.Find(w, err)) { AddNew(out, n); } } }
    for (uint32_t n = 1; n < tree.nodes.size(); n++) { if (const Prop* p = tree.nodes[n].live ? of(n) : nullptr; p && p->Has(tree.Name(k))) { AddNew(out, n); } }
    return out;
  }
  //What both a and b have or are that not all of the kind over both do, said of who
  std::vector<uint32_t> Shared(uint32_t a, uint32_t b, uint32_t who) const {
    std::vector<uint32_t> out;
    uint32_t over = tree.nodes[a].parent;
    while (over && !tree.Is(b, over)) { over = tree.nodes[over].parent; }
    while (over && (Unnamed(over) || tree.Is(a, b) || tree.Is(b, a))) { over = tree.nodes[over].parent; }
    if (over && IsNoun(over) && !tree.IsBase(over) && over != CORE(thing)) { out.push_back(Present(MkApp(W(CORE(being)), {who, Plural(over)}))); }
    const auto has = [&](uint32_t n, uint32_t key, uint32_t val) { return n && std::ranges::any_of(tree.SlotEntries(n, key), [&](const SlotEntry& e) { return e.val == val && e.sure.Believed() && e.share.lo >= TypeTree::DEFAULT_LO; }); };
    for (uint32_t key : SlotKeys(a)) {
      for (const SlotEntry& sl : tree.SlotEntries(a, key)) {
        if (!sl.val || !has(a, key, sl.val) || !has(b, key, sl.val) || has(over, key, sl.val)) { continue; }
        if (const uint32_t claim = ClaimOf(key, sl.val, who)) { AddNew(out, Present(claim)); }
      }
    }
    for (const Link& l : tree.nodes[a].also) {
      if (IsAdjective(l.parent) && l.share.lo >= TypeTree::DEFAULT_LO && l.sure.Believed() && !tree.Is(over, l.parent) && ClassLink(b, l.parent)) { AddNew(out, Present(MkApp(W(CORE(being)), {who, NodeWord(l.parent)}))); }
    }
    if (out.size() > 4) { out.resize(4); }
    return out;
  }
  //What is a wolf like? What is like a wolf? Are they alike? How? What is a zorp, if all that's told is what it's like? 0: not asked, or not known
  uint32_t LikeQ(uint32_t t) const {
    const bool how = IsApp(t, 1) && NodeOf(Head(t)) == CORE(how);
    const uint32_t q = how ? Arg(t, 1) : t, in = HeadIs(q, "QUESTION") ? Arg(q, 1) : 0, c = HeadIs(in, "PRESENT") && IsApp(in, 1) ? Arg(in, 1) : 0;
    if (!c) { return 0; }
    const auto like = [&](uint32_t x, uint32_t y) { return Present(MkApp(W(CORE(being)), {x, MkApp(W(CORE(like_preposition)), {y})})); };
    const auto all = [&](const std::vector<uint32_t>& ks, bool many) {
      std::vector<uint32_t> out;
      for (uint32_t k : ks) { out.push_back(many ? Plural(k) : AKind(k)); }
      return out.size() == 1 ? out[0] : MkApp(W(CORE(and_)), out);
    };
    if (!how && NodeOf(Head(c)) == CORE(being) && IsApp(c, 2) && IsWhat(Arg(c, 2))) {
      const uint32_t k = AnyOne(Arg(c, 1));
      const std::vector<uint32_t> ls = k && (!tree.nodes[k].parent || tree.nodes[k].parent == CORE(thing)) ? LikeKinds(k) : std::vector<uint32_t>{};
      return ls.empty() ? 0 : like(Arg(c, 1), all(ls, HeadIs(Arg(c, 1), "PLURAL")));
    }
    if (!how && NodeOf(Head(c)) == CORE(being) && IsApp(c, 2)) {  //is a zorp a wolf? No, it's like one
      const uint32_t k = AnyOne(Arg(c, 1)), y = AnyOne(Arg(c, 2));
      if (k && y && !tree.Is(k, y) && !tree.Is(y, k) && IsIn(y, LikeKinds(k))) { return SayNo(like(Arg(c, 1), Arg(c, 2))); }
    }
    const Likeness l = Alike(c);
    if (!l.x || l.looks) { return 0; }
    const bool wx = IsWhat(l.x), wy = IsWhat(l.y);
    const uint32_t a = wx ? 0 : AnyOne(l.x), b = wy ? 0 : AnyOne(l.y);
    if (how) {
      const std::vector<uint32_t> s = a && b ? Shared(a, b, MkApp(W(CORE(and_)), {Plural(a), Plural(b)})) : std::vector<uint32_t>{};
      return s.empty() ? 0 : s.size() == 1 ? s[0] : MkApp(W(CORE(and_)), s);
    }
    if (wx != wy) {
      const std::vector<uint32_t> ls = a || b ? LikeKinds(a ? a : b) : std::vector<uint32_t>{};
      if (ls.empty()) { return 0; }
      const uint32_t them = all(ls, HeadIs(wx ? l.y : l.x, "PLURAL"));
      return wx ? like(them, l.y) : like(l.x, them);
    }
    if (a && b && IsIn(b, LikeKinds(a))) { return SayYes(like(l.x, l.y)); }
    return 0;
  }
  /* What x is told to be like, or is told to be like x, as said of it: kinds (LikeKinds), and ones, by what was told (a zorp is like Rex; Jane
     is like Mary): one is never kept with a kind, which outlasts it */
  std::vector<uint32_t> LikeWhom(uint32_t x) {
    std::vector<uint32_t> out;
    const uint32_t k = AnyOne(x);
    const auto one = [&](uint32_t t) { return IsName(t) ? Latest([&](const Entity& e) { return e.name == t; }) : RefId(t); };
    const uint32_t id = k ? 0 : one(x);
    if (k) { for (uint32_t y : LikeKinds(k)) { out.push_back(HeadIs(x, "PLURAL") ? Plural(y) : AKind(y)); } }
    if (!k && !id) { return out; }
    const auto same = [&](uint32_t t) { return k ? AnyOne(t) == k : one(t) == id; };
    for (const Fact& f : facts) {
      const Likeness l = f.sure.Believed() && HeadIs(f.term, "PRESENT") ? Alike(Arg(f.term, 1)) : Likeness{};
      if (!l.x) { continue; }
      const uint32_t o = same(l.x) ? l.y : same(l.y) ? l.x : 0;
      if (const uint32_t who = o ? one(o) : 0) { AddNew(out, Ref(who)); }
      else if (o && id && AnyOne(o)) { AddNew(out, AKind(AnyOne(o))); }  //Rex is like a wolf
    }
    return out;
  }
  bool likening = false;  //asking the same of what it's like
  //What isn't known of a kind, by what it's like: does a zorp eat meat? Wolves do: possibly
  uint32_t ByLikeness(uint32_t t) {
    const uint32_t in = HeadIs(t, "QUESTION") ? Arg(t, 1) : 0;
    const uint32_t c = IsApp(in, 1) && (HeadIs(in, "PRESENT") || NodeOf(Head(in)) == CORE(can)) ? Arg(in, 1) : 0, sub = c ? Subject(in) : 0, k = sub ? AnyOne(sub) : 0;
    if (!sub || (!k && !IsName(sub) && !RefId(sub)) || likening || Alike(c).x) { return 0; }
    struct Off { bool& b; ~Off() { b = false; } } off{likening = true};
    for (uint32_t other : LikeWhom(sub)) {
      const uint32_t as = Swapped(t, sub, other);
      uint32_t a = Answer(as);
      if (!a || a == DontKnow()) { a = OfKinds(as); }
      if (!a) { a = CanBeQ(as); }
      if (!a || a == DontKnow()) { continue; }
      if (HeadNode(a) == CORE(yes)) { return Possibly(in); }
      const uint32_t none = !HasWh(t) && HeadIs(a, "PRESENT") ? Subject(a) : 0;  //no wolves fly
      if (HeadNode(a) == CORE(no_interjection) || (none && HeadNode(none) == CORE(no_determiner))) { return Possibly(Negated(in)); }
      if (HasWh(t) && HeadIs(a, "PRESENT") && Speaks1(a, other)) { return Possibly(Swapped(a, other, sub)); }
    }
    return 0;
  }
  static uint32_t Swapped(uint32_t t, uint32_t from, uint32_t to) {
    if (t == from) { return to; }
    if (!IsApp(t)) { return t; }
    std::vector<uint32_t> a = T(t).args;
    for (uint32_t& x : a) { x = Swapped(x, from, to); }
    return MkApp(a[0], {a.begin() + 1, a.end()});
  }
  //t without its examples, and in out what they are: animals such as mice: mice are animals
  static uint32_t Examples(uint32_t t, std::vector<uint32_t>& out) {
    if (!IsApp(t)) { return t; }
    std::vector<uint32_t> a = T(t).args;
    for (uint32_t& x : a) { x = Examples(x, out); }
    if (a.size() == 3 && NodeOf(a[0]) == CORE(such_as)) {
      uint32_t n = a[1];
      while (IsApp(n, 1) && !HeadIs(n, "PLURAL")) { n = Arg(n, 1); }
      const uint32_t of = NodeOf(KindWord(n));
      const auto each = [&](auto&& me, uint32_t x) -> void {
        if (IsApp(x) && (NodeOf(Head(x)) == CORE(and_) || NodeOf(Head(x)) == CORE(or_))) { for (int i = 1; i <= Arity(x); i++) { me(me, Arg(x, i)); } return; }
        if (!HeadIs(n, "PLURAL") && IsApp(x, 1) && Definiteness(Head(x)) == 'i') { return; }  //a body of water such as a lake
        const uint32_t as = HeadIs(n, "PLURAL") && !HeadIs(x, "PLURAL") ? AKind(of) : n;  //liquids such as water: a liquid
        if (of && IsNoun(of) && KindWord(x) && !IsName(KindWord(x)) && NodeOf(KindWord(x)) != of) { out.push_back(Present(MkApp(W(CORE(being)), {x, as}))); }
      };
      each(each, a[2]);
      return a[1];
    }
    return MkApp(a[0], {a.begin() + 1, a.end()});
  }
  /******************** KINDS BY WHAT THEY ARE ***********************/
  /* A kind told by one over it and qualities (a puppy is a young dog) is what such a one is: a young dog is a puppy. The qualities are kept
     with it (prop defined). How likely it goes back: others under dog could be young too, so each lowers it, one known to be young more
     (RIVAL); and a quality each dog has for a while or by birth (young, small, male) tells it from the others better than one that may be
     only how they look: a crow is a black bird, and not every black bird is one (LOOKS). Told by a reference work, it's what the word means.
     A kind told by more of the qualities asked of goes first: a young male horse is a colt, not only a foal */
  static constexpr float RIVAL = 0.25f, LOOKS = 0.5f, DERIVED_AT = 0.4f;
  static std::vector<uint32_t> DefinedBy(uint32_t n) {
    std::vector<uint32_t> out;
    std::string err;
    if (const auto it = tree.nodes[n].props.find("defined"); it != tree.nodes[n].props.end()) {
      for (const std::string& w : it->second.words) { if (const uint32_t q = tree.Find(w, err)) { out.push_back(q); } }
    }
    return out;
  }
  //young(male(horse)) => horse, and young, male. 0 if there's more to it, or a quality denies it (a fake dog)
  static uint32_t Qualified(uint32_t t, std::vector<uint32_t>& qs) {
    while (IsApp(t, 1) && (HeadIs(t, "PLURAL") || IsDeterminer(NodeOf(Head(t))))) { t = Arg(t, 1); }
    while (IsApp(t, 1) && AdjFeature(NodeOf(Head(t))) && !Denying(NodeOf(Head(t)))) { qs.push_back(NodeOf(Head(t))); t = Arg(t, 1); }
    t = KindWord(t);
    const uint32_t n = t ? NodeOf(t) : 0;
    return n && IsNoun(n) ? n : 0;
  }
  //Taught that x is y: what y says it's told by is kept, if all of it was taken
  void Define(uint32_t t) {
    bool neg = false;
    const uint32_t c = HeadIs(t, "PRESENT") ? Untensed(t, neg) : 0;
    if (neg || !IsApp(c, 2) || HeadNode(c) != CORE(being)) { return; }
    std::vector<uint32_t> qs;
    const uint32_t kw = Learned(KindWord(Arg(c, 1))), k = kw ? NodeOf(kw) : 0, over = Qualified(Learned(Arg(c, 2)), qs);
    if (!k || !over || k == over || qs.empty() || !IsNoun(k) || !tree.IsAnc(k, over)) { return; }
    std::vector<std::string> ws;
    for (uint32_t q : qs) { if (!tree.Is(k, q) && !tree.LinkTo(k, q)) { return; } ws.push_back(tree.Name(q)); }
    if (std::ranges::any_of(ws, [](const std::string& w) { return w.find(' ') != std::string::npos; })) { return; }
    tree.nodes[k].props["defined"].words = ws;
    if (ents[speaker].reference) { tree.nodes[k].props["meaning"].words.clear(); }  //what the word means
  }
  static void Under(uint32_t p, std::vector<uint32_t>& out) {
    for (uint32_t n : tree.nodes[p].kids) { if (Unnamed(n)) { Under(n, out); } else if (tree.nodes[n].live) { out.push_back(n); } }
  }
  //The kinds one of kind p with qualities qs may be, the likeliest first
  static std::vector<std::pair<uint32_t, float>> DerivedKinds(uint32_t p, const std::vector<uint32_t>& qs) {
    std::vector<std::pair<uint32_t, float>> out;
    std::vector<uint32_t> ns;
    Under(p, ns);
    size_t most = 0;
    for (uint32_t n : ns) {
      const std::vector<uint32_t> by = DefinedBy(n);
      if (by.empty() || by.size() < most || !std::ranges::all_of(by, [&](uint32_t q) { return IsIn(q, qs); })) { continue; }
      if (by.size() > most) { out.clear(); most = by.size(); }
      float others = 0;
      for (uint32_t o : ns) {
        if (o == n) { continue; }
        const std::vector<uint32_t> its = DefinedBy(o);
        const auto is = [&](uint32_t q) { const Link* l = tree.LinkTo(o, q); return tree.Is(o, q) || (l && l->share.lo >= TypeTree::DEFAULT_LO); };
        if (!its.empty() && its.size() < by.size() && std::ranges::all_of(its, [&](uint32_t q) { return IsIn(q, by); })) { continue; }  //a foal, of a colt
        if (its.size() > by.size() && std::ranges::all_of(by, [&](uint32_t q) { return IsIn(q, its); })) { continue; }  //a colt is a foal too
        if (std::ranges::any_of(by, [&](uint32_t q) { return std::ranges::any_of(its, [&](uint32_t i) { return i != q && Clashes(NodeWord(i), NodeWord(q)); }); })) { continue; }  //a mare, of a stallion
        others += std::ranges::all_of(by, is) ? 1 : RIVAL;
      }
      const bool own = std::ranges::any_of(by, [](uint32_t q) { return Relative(q) || tree.Is(q, CORE(sex)); }) || tree.nodes[n].props.contains("meaning");
      out.push_back({n, LIKE_HI * (own ? 1 : LOOKS) / (1 + others)});
    }
    std::ranges::stable_sort(out, [](const auto& a, const auto& b) { return a.second > b.second; });
    std::erase_if(out, [](const auto& x) { return x.second < DERIVED_AT; });
    return out;
  }
  //One described so is likely one: Rex is a young dog, probably a puppy
  void InferDerived() {
    for (int id = FIRST_THING; id < ents.size(); id++) {
      const Entity& e = ents[id];
      if (!e.Kind() || e.plural || !e.Members().empty() || e.pron || DenyOf(id)) { continue; }
      std::vector<uint32_t> qs;
      for (uint32_t tr : e.Traits()) { if (const uint32_t q = T(tr).k == TK::Sym ? AdjFeature(NodeOf(tr)) : 0) { qs.push_back(q); } }
      uint32_t over = e.Kind();
      for (const Fact& f : facts) {  //Rex is a young dog
        const uint32_t c = HeadIs(f.term, "PRESENT") && f.sure.Believed() ? Arg(f.term, 1) : 0;
        std::vector<uint32_t> its;
        if (!IsApp(c, 2) || HeadNode(c) != CORE(being) || RefId(Arg(c, 1)) != id || !IsApp(Arg(c, 2), 1)) { continue; }
        if (const uint32_t k = Qualified(Arg(c, 2), its); k && tree.Is(over, k)) { for (uint32_t q : its) { AddNew(qs, q); } }
      }
      if (qs.empty()) { continue; }
      for (const auto& [n, p] : DerivedKinds(over, qs)) {
        if (p < 0.5f) { continue; }  //only possibly: nothing to go on from
        uint32_t as = WordTerm(e.Kind());
        for (uint32_t q : DefinedBy(n)) { as = MkApp(NodeWord(q), {as}); }
        DeriveFeature(id, Present(MkApp(W(CORE(being)), {Ref(id), MkApp(W(CORE(a)), {as})})), MkApp(W(CORE(being)), {MkTag("_"), AKind(n)}), as, {p * 0.6f, p}, {0.9f, 1});
      }
    }
  }
  /* What is a young dog? What is a young dog called? Is a young dog a puppy? 0: not asked, or nothing's told so. PROBLEM: only by its
     qualities, not by what it does (what is an animal that eats meat called?) */
  uint32_t DerivedQ(uint32_t t) const {
    const uint32_t q = HeadIs(t, "QUESTION") ? Arg(t, 1) : 0, c = HeadIs(q, "PRESENT") && IsApp(q, 1) ? Arg(q, 1) : 0, v = c ? HeadNode(c) : 0;
    const bool called = (v == CORE(calling) || v == CORE(naming)) && IsApp(c, 3) && Name(Arg(c, 1)) == "_" && IsWhat(Arg(c, 2));
    if (!called && (v != CORE(being) || !IsApp(c, 2))) { return 0; }
    const uint32_t x = Arg(c, called ? 3 : 1);
    uint32_t in = x;
    while (IsApp(in, 1) && AdjFeature(NodeOf(Head(in)))) { in = Arg(in, 1); }
    const bool many = HeadIs(in, "PLURAL");
    if (!IsApp(x, 1) || (!many && Definiteness(Head(x)) != 'i')) { return 0; }
    std::vector<uint32_t> qs;
    const uint32_t p = Qualified(x, qs);
    if (!p || qs.empty()) { return 0; }
    const bool what = called || IsWhat(Arg(c, 2));
    for (const auto& [n, like] : DerivedKinds(p, qs)) {
      const uint32_t as = many ? Plural(n) : AKind(n);
      if (called) { return Present(MkApp(Head(c), {Arg(c, 1), as, x})); }
      const uint32_t is = Present(MkApp(Head(c), {x, as}));
      if (what || NodeOf(KindWord(Arg(c, 2))) == n) { return Hedged(like, is); }
    }
    return 0;
  }
  /* Is Rex young, Rex being a puppy? As dogs go: Yes, Rex is a young dog; is he old? No, he is a young dog. 0: his kind isn't told so */
  uint32_t ByKindsQuality(uint32_t pos, bool neg) {
    bool n = false;
    const uint32_t c = HeadIs(pos, "PRESENT") ? Untensed(pos, n) : 0, id = IsApp(c, 2) && HeadNode(c) == CORE(being) ? RefId(Arg(c, 1)) : 0;
    const uint32_t y = id && id < ents.size() && ents[id].Kind() ? AdjFeature(NodeOf(Arg(c, 2))) : 0;
    if (!y || !Relative(y) || IsApp(Arg(c, 2))) { return 0; }
    for (uint32_t k = ents[id].Kind(); k; k = tree.nodes[k].parent) {
      for (uint32_t q : DefinedBy(k)) {
        if (q != y && !Clashes(NodeWord(q), Arg(c, 2))) { continue; }
        std::vector<bool> said(ents.size(), true);
        const uint32_t is = Speakable(Present(MkApp(Head(c), {Arg(c, 1), MkApp(W(CORE(a)), {MkApp(NodeWord(q), {WordTerm(tree.nodes[k].parent)})})})), said);
        return (q == y) != neg ? SayYes(is) : SayNo(is);
      }
    }
    return 0;
  }
  static bool DoneToThings(uint32_t v) { return Speaker::HasType(WordTerm(v), "action.trans"); }
  //The doing that leaves things in state q, by its word: closed, opened or open: closing, opening. 0 if none
  static uint32_t Leaving(uint32_t q) {
    for (const std::string& w : Spellings(q)) {
      for (const Analysis& a : lex.Analyze(w)) { for (uint32_t s : tree.WordSenses(a.lemma, language)) { if (const uint32_t v = tree.senses[s].node; tree.IsVerbConcept(v) && DoneToThings(v)) { return v; } } }
    }
    return 0;
  }
  //The state doing v leaves things in: its own word for it (closing: closed), else the word it shares (opening: open; never close, near). 0 if none
  static uint32_t Left(uint32_t v) {
    if (!DoneToThings(v)) { return 0; }
    static std::map<uint32_t, uint32_t> had;
    static uint64_t gen = 0;
    static size_t size = 0;
    if (gen != tree.gen.v || size != tree.nodes.size()) { had.clear(); gen = tree.gen.v; size = tree.nodes.size(); }
    if (const auto it = had.find(v); it != had.end()) { return it->second; }
    uint32_t same = 0, own = 0;
    for (uint32_t q = 1; q < tree.nodes.size(); q++) {
      if (!tree.nodes[q].live || !IsAdjective(q) || Opposing(q).empty() || Leaving(q) != v) { continue; }
      const std::vector<std::string> a = Spellings(v), b = Spellings(q);
      (std::ranges::any_of(b, [&](const std::string& w) { return IsIn(w, a); }) ? same : own) = q;
    }
    return had[v] = own ? own : same;
  }
  //State t (PRESENT(being(@4, asleep))): who's in it and what it is, 0 if it's no such thing
  static uint32_t StateOf(uint32_t t, uint32_t& who) {
    if (!Tense(t) || Arity(t) != 1) { return 0; }
    const uint32_t c = Arg(t, 1);
    if (!IsApp(c) || Arity(c) != 2 || NodeOf(Head(c)) != CORE(being) || !(who = RefId(Arg(c, 1)))) { return 0; }
    const uint32_t y = NodeOf(Arg(c, 2));
    return y && IsAdjective(y) ? y : 0;
  }
  //What's told of a state is told of its absolute opposite
  void InferOpposites() {
    struct Said { uint32_t term, who, y; bool no; };
    std::vector<Said> told;
    for (const Fact& f : facts) {
      uint32_t who = 0;
      const uint32_t y = f.generic || !f.Heard() || f.hedge > 0 || f.ask || (!f.sure.Believed() && !f.sure.Doubted()) ? 0 : StateOf(f.term, who);
      if (y && who < ents.size()) { told.push_back({f.term, who, y, f.sure.Doubted()}); }
    }
    for (const Said& s : told) {
      for (const Opposite1& o : Opposing(s.y)) {
        if (!o.absolute || !CanBe(s.y, o.node, ents[s.who].Kind())) { continue; }
        if (std::ranges::any_of(told, [&](const Said& x) { return x.who == s.who && x.y == o.node && Head(x.term) == Head(s.term); })) { continue; }  //told itself
        const uint32_t kind = AKind(ents[s.who].Kind() ? ents[s.who].Kind() : CORE(thing));
        Reason r;
        r.rule = Present(MkApp(W(CORE(being)), {kind, MkApp(W(CORE(or_)), {WordTerm(s.y), WordTerm(o.node)})}));  //a dog is asleep or awake
        r.premises = {s.no ? Negated(s.term) : s.term};
        r.against = !s.no;
        Derive(MkApp(Head(s.term), {MkApp(W(CORE(being)), {Ref(s.who), WordTerm(o.node)})}), r, false);
      }
    }
  }
  static bool SameSource(const Fact& a, const Fact& b) { return std::ranges::any_of(a.just, [&](const Just& x) { return std::ranges::any_of(b.just, [&](const Just& y) { return x.source == y.source; }); }); }
  /* CHANGING: a state told against one told before (asleep, then awake or not asleep) is one of two things:
       an update       a word says it changed (he's awake now, no longer asleep: the dictionary's change), or something happened since and
                       it's a passing state: what was told before was so (Supersede)
       contradiction   said one after the other (he's asleep. he's awake), or a lasting one (tall): the same source said both, so it's asked
     Which pass is worked out (Passing): a need, what a doing leaves (closed), or a state or feeling as its definition has it (hunger; tallness is a
     property); the dictionary's passing says so of a scale (temperature). Where someone is and what they're doing pass too */
  bool changing = false;  //the clause being absorbed says it's so now
  static bool ChangeWord(uint32_t h, const char* flag = "change") { const uint32_t n = NodeOf(h); return n && IsAdverb(n) && tree.Flag(n, flag); }
  //now(PRESENT(x)) => PRESENT(x), no longer(PRESENT(x)) => PRESENT(not(x)); how: it was said so
  static uint32_t Unchange(uint32_t t, bool& how) {
    t = TimeOut(t);
    if (!IsApp(t) || Arity(t) != 1 || !ChangeWord(Head(t)) || !IsApp(Arg(t, 1)) || !HeadIs(Arg(t, 1), "PRESENT")) { return t; }
    how = true;
    return ChangeWord(Head(t), "ending") ? Negated(Arg(t, 1)) : Arg(t, 1);
  }
  //PRESENT(now(x)) => now(PRESENT(x))
  static uint32_t TimeOut(uint32_t t) {
    uint32_t in = IsApp(t, 1) && HeadIs(t, "PRESENT") ? Arg(t, 1) : 0;
    const uint32_t no = in && IsApp(in, 1) && NodeOf(Head(in)) == CORE(not_) ? Head(in) : 0;  //PRESENT(not(now(x)))
    if (no) { in = Arg(in, 1); }
    if (!in || !IsApp(in) || Arity(in) != 1 || !(ChangeWord(Head(in)) || ChangeWord(Head(in), "lasting"))) { return t; }
    return MkApp(Head(in), {MkApp(Head(t), {no ? MkApp(no, {Arg(in, 1)}) : Arg(in, 1)})});
  }
  static bool Passing(uint32_t q) {
    static std::map<std::pair<uint32_t, std::string>, bool> had;  //by name too: a number may come to be another's
    static uint64_t gen = 0;
    if (gen != tree.gen.v) { had.clear(); gen = tree.gen.v; }
    const std::pair<uint32_t, std::string> me{q, tree.Name(q)};
    if (const auto it = had.find(me); it != had.end()) { return it->second; }
    bool& out = had[me] = false;
    for (uint32_t p = q; p; p = tree.nodes[p].parent) { if (tree.Flag(p, "passing")) { return out = true; } }
    if (tree.PropOf(q, "seeks") || Leaving(q)) { return out = true; }
    for (const Opposite1& o : Opposing(q)) { if (o.absolute && Passing(o.node)) { return had[me] = true; } }  //awake, as asleep is
    if (MeansBy(q, "definition-state")) { return had[me] = true; }  //asleep: in a state of sleep
    return false;
  }
  //is he asleep now? is he still asleep?: is he asleep? now(QUESTION(x)), QUESTION(still(x)) => QUESTION(x), x in the present
  static uint32_t AsNow(uint32_t q) {
    const auto off = [](uint32_t t) { return IsApp(t, 1) && (ChangeWord(Head(t)) || ChangeWord(Head(t), "lasting")) && !ChangeWord(Head(t), "ending") ? Arg(t, 1) : t; };
    const uint32_t in = off(q);
    if (!IsApp(in) || !HeadIs(in, "QUESTION") || Arity(in) != 1) { return q; }
    uint32_t c = off(TimeOut(Arg(in, 1)));
    if (IsApp(c) && HeadIs(c, "PRESENT") && IsApp(Arg(c, 1), 2) && NodeOf(Head(Arg(c, 1))) == CORE(being)) {  //be(he, still(asleep))
      const uint32_t b = Arg(c, 1);
      if (const uint32_t y = off(Arg(b, 2)); y != Arg(b, 2)) { c = MkApp(Head(c), {MkApp(Head(b), {Arg(b, 1), y})}); }
    }
    return IsApp(c) && HeadIs(c, "PRESENT") ? MkApp(Head(in), {c}) : q;
  }
  //Is what's told by t (PRESENT(...)) only so for a while?
  static bool ForNow(uint32_t t) {
    const uint32_t c = Arg(t, 1);
    if (!IsApp(c)) { return false; }
    if (HeadIs(c, "PROGRESSIVE")) { return true; }
    if (NodeOf(Head(c)) != CORE(being) || Arity(c) != 2) { return false; }
    const uint32_t y = Arg(c, 2), h = IsApp(y) ? Head(y) : y;
    if (BranchNodeOf(h) == CORE(preposition)) { return true; }  //in the kitchen
    return BranchNodeOf(y) == CORE(adjective) && Passing(NodeOf(y));
  }
  //Has something happened since f was told?
  bool Since(const Fact& f) const {
    return std::ranges::any_of(facts, [&](const Fact& e) { return !e.generic && e.Heard() && e.line == f.line && e.when > f.when && Happens(e.term); });
  }
  /* HOLDING: what someone has, or feels about someone (likes her), lasts longer than a passing state: it's changed by a word (now), or by
     something that happened since to either of the two (Mary hit John. John doesn't like Mary), not by just anything */
  static uint32_t Holding(uint32_t t) {  //PRESENT(have(@3, @4)): its clause, 0 if it's not one
    const uint32_t c = HeadIs(t, "PRESENT") && Arity(t) == 1 ? Arg(t, 1) : 0, v = c && IsApp(c, 2) && RefId(Arg(c, 1)) ? NodeOf(Head(c)) : 0;
    return v && v != CORE(being) && tree.IsVerbConcept(v) && tree.Flag(v, "state") ? c : 0;
  }
  bool Touched(const Fact& f) const {
    const uint32_t c = Holding(f.term), x = c ? RefId(Arg(c, 1)) : 0, y = c ? RefId(Arg(c, 2)) : 0;
    return c && std::ranges::any_of(facts, [&](const Fact& e) { return !e.generic && e.Heard() && e.line == f.line && e.when > f.when && Happens(e.term) && (Speaks(e.term, x) || (y && Speaks(e.term, y))); });
  }
  static bool Speaks(uint32_t t, uint32_t id) {  //is id in t?
    if (RefId(t) == id) { return true; }
    if (!IsApp(t)) { return false; }
    for (int i = 1; i <= Arity(t); i++) { if (Speaks(Arg(t, i), id)) { return true; } }
    return false;
  }
  //Is denied clause r (have(@3, a(dog))) what's told in f (have(@3, @4), @4 a dog)?
  bool Denies(uint32_t r, uint32_t f) const {
    const uint32_t a = Holding(r), b = Holding(f), id = a && b ? RefId(Arg(b, 2)) : 0;
    if (!id || Head(a) != Head(b) || Arg(a, 1) != Arg(b, 1)) { return false; }
    const uint32_t y = RefId(Arg(a, 2));
    if (y == id) { return true; }
    if (y && (ents[y].name || ents[y].Kind() != ents[id].Kind() || std::ranges::any_of(facts, [&](const Fact& e) { return Speaks(e.term, y); }))) { return false; }  //another; but a dog, not told of yet, is any
    const uint32_t k = y ? ents[y].Kind() : NodeOf(KindWord(Arg(a, 2)));
    return k && ents[id].Kind() && tree.Is(ents[id].Kind(), k) && (y || Arity(Arg(a, 2)) < 2);
  }
  //What f says was so, and isn't now
  void Was(Fact& f) {
    f.term = MkApp(MkTag("PAST"), {Arg(f.term, 1)});
    f.words.clear();
    f.heardAs = 0;
  }
  /* Giving, selling and losing leave their doer without what they gave (the dictionary's parts), buying and stealing leave theirs with it
     (gains), and whoever it's given or sold to: each thing's last such event says who has it now, unless they were told of after */
  void Parted(uint32_t r) {
    bool neg = false;
    const uint32_t c = VerbClause(Event(r, neg, neg)), v = c && Arity(c) >= 2 ? NodeOf(Head(c)) : 0, x = v ? RefId(Arg(c, 1)) : 0, y = v ? RefId(Arg(c, 2)) : 0;
    if (neg || !x || !y || !(tree.Flag(v, "parts") || tree.Flag(v, "gains"))) { return; }
    for (Fact& f : facts) {
      const uint32_t h = f.generic || !f.Heard() || f.line != line ? 0 : Holding(f.term);
      if (h && NodeOf(Head(h)) == CORE(having) && RefId(Arg(h, 2)) == y && f.sure.Believed() && (tree.Flag(v, "gains") ? RefId(Arg(h, 1)) != x : RefId(Arg(h, 1)) == x)) { Was(f); }
    }
  }
  void InferHolding() {
    std::map<uint32_t, const Fact*> lastOf;  //thing => what last changed whose it is
    std::map<uint32_t, int> toldAt;          //...and when it was last told someone has it
    for (const Fact& f : facts) {
      bool neg = false;
      if (f.generic || !f.Heard() || f.hedge > 0 || HeadIs(f.term, "FUTURE")) { continue; }
      const uint32_t h = std::ranges::any_of(f.just, [](const Just& j) { return !j.against; }) ? Holding(f.term) : 0;  //not by how sure it is: that's weighed after this
      if (h && NodeOf(Head(h)) == CORE(having)) { if (const uint32_t y = RefId(Arg(h, 2))) { toldAt[y] = std::max(toldAt[y], (int)f.when); } continue; }
      if (!f.sure.Believed()) { continue; }
      const uint32_t c = VerbClause(Event(f.term, neg, neg)), v = c && Arity(c) >= 2 ? NodeOf(Head(c)) : 0, y = v && RefId(Arg(c, 1)) ? RefId(Arg(c, 2)) : 0;
      if (neg || !y || !HeadIs(f.term, "PAST") || !(tree.Flag(v, "parts") || tree.Flag(v, "gains"))) { continue; }
      const Fact*& l = lastOf[y];
      if (!l || l->when < f.when) { l = &f; }
    }
    struct Now1 { uint32_t who, thing; bool has; uint32_t by; };
    std::vector<Now1> now1;
    for (const auto& [y, f] : lastOf) {
      if (!f || toldAt[y] > (int)f->when) { continue; }
      bool neg = false;
      const uint32_t c = VerbClause(Event(f->term, neg, neg)), v = NodeOf(Head(c));
      const bool parts = tree.Flag(v, "parts");
      now1.push_back({RefId(Arg(c, 1)), y, !parts, f->term});
      const uint32_t to = parts && Arity(c) >= 3 ? Arg(c, 3) : 0;
      if (const uint32_t z = to && IsApp(to, 1) ? RefId(Arg(to, 1)) : 0) { now1.push_back({z, y, true, f->term}); }
      if (!parts) {  //stolen: whoever had it hasn't
        for (const Fact& o : facts) {
          const uint32_t h = o.generic || !o.Heard() || !HeadIs(o.term, "PAST") ? 0 : Arg(o.term, 1);
          if (h && IsApp(h, 2) && NodeOf(Head(h)) == CORE(having) && RefId(Arg(h, 2)) == y && RefId(Arg(h, 1)) && RefId(Arg(h, 1)) != RefId(Arg(c, 1))) { now1.push_back({RefId(Arg(h, 1)), y, false, f->term}); }
        }
      }
    }
    for (const Now1& n : now1) {
      Reason r;
      r.premises = {n.by};
      r.against = !n.has;
      Derive(Present(MkApp(W(CORE(having)), {Ref(n.who), Ref(n.thing)})), r, false);
    }
  }
  //State r (neg: denied) is told now: what can't be so with it was so, or it's a contradiction (CHANGING)
  void Supersede(uint32_t r, bool neg = false) {
    uint32_t who = 0, w = 0;
    const uint32_t y = StateOf(r, who);
    if (!IsApp(r) || !HeadIs(r, "PRESENT") || Arity(r) != 1 || (y && tree.Is(y, CORE(sex)))) { return; }
    const uint32_t was0 = MkTag("PAST");
    for (size_t i = 0; i < facts.size(); i++) {
      const Fact& f = facts[i];
      if (f.generic || !f.Heard() || f.line != line || !HeadIs(f.term, "PRESENT")) { continue; }
      if (const uint32_t o = neg && y && f.ask && SaidBy(f, speaker) ? StateOf(f.term, w) : 0; o && w == who && Opposed(y, o, true)) { Evidence(facts[i], speaker, false); continue; }  //asked which, not asleep: awake
      const bool same = (f.term == r && (neg ? f.sure.Believed() : f.sure.Doubted())) || (neg && f.sure.Believed() && Denies(r, f.term));
      const uint32_t o = !same && !neg && y ? StateOf(f.term, w) : 0;
      const bool against = o && w == who && (f.sure.Believed() || f.ask) && Clashes(Arg(Arg(f.term, 1), 2), Arg(Arg(r, 1), 2));
      if (!same && !against) { continue; }
      if (!changing && !(ForNow(f.term) && Since(f)) && !Touched(f)) {
        if (same && f.term != r && SaidBy(f, speaker)) { Evidence(facts[i], speaker, true); }  //has a dog, has no dog: which?
        if (against && SaidBy(f, speaker)) { Evidence(facts[i], speaker, true); clashing |= !f.ask; }  //said both: which? (f asked about: this answers it)
        continue;
      }
      const uint32_t was = MkApp(was0, {Arg(f.term, 1)});
      Fact& g = facts[i];
      g.term = was;
      g.words.clear();
      g.heardAs = 0;
      if (neg && y) { ents[who].DropTraits([&](uint32_t t) { return t == Arg(Arg(r, 1), 2); }); }  //no longer the asleep dog
      if (g.sure.Believed()) { for (size_t j = 0; j < i; j++) { if (facts[j].term == was && facts[j].sure.Doubted()) { std::swap(facts[j].just, facts[i].just); } } }  //it wasn't, then was, now isn't: it was
    }
  }
  static bool SaidBy(const Fact& f, uint32_t who) { return std::ranges::any_of(f.just, [&](const Just& j) { return j.source == who; }); }
  bool clashing = false;  //what's being told goes against what they said just before

  //IS-A steps from concept n up to anc (0 if either is unknown)
  static int Steps(uint32_t n, uint32_t anc) {
    int k = 0;
    for (; n && anc && n != anc; n = tree.nodes[n].parent) { k++; }
    return n ? k : 0;
  }

  /* Was e brought in by qualities (the big bowl), and does d say others, none of them known of it (the middle bowl)? Then
     it's another: what was told of it since (the lion was angry) says nothing */
  bool Other(const Entity& e, const Desc& d) const {
    if (d.traits.empty() || e.name || !e.noun) { return false; }
    Desc was = Describe(e.noun);
    if (was.traits.empty()) { return false; }
    for (uint32_t tr : d.traits) { if (IsApp(tr) || std::ranges::any_of(e.Traits(), [&](uint32_t et) { return SameTrait(et, tr) || SameWay(NodeOf(et), NodeOf(tr)); })) { return false; } }
    return true;
  }
  //The referent of det(noun): an old one for a definite description that fits, else a new one. 0: not a referent
  uint32_t Noun(uint32_t det, uint32_t noun, uint32_t owner, const std::vector<uint32_t>& extra = {}) {
    char how = owner ? 'd' : det ? Definiteness(det) : 'i';  //no determiner: apples, something new
    if (!how) { return 0; }
    Desc d = Describe(noun);
    for (uint32_t x : extra) { d.traits.push_back(x); }  //of(straw): a house of straw
    if (int c = det ? CountOf(det) : 0) { d.count = c; }  //three pigs: a group of three
    if (how == 'd' && (d.ord || d.plural)) {  //the first fight, the fights (EVENTS)
      std::vector<uint32_t> es = EventsCalled(noun, owner);
      if (d.ord && !d.plural && es.size() >= d.ord) { return Meant1({es[d.ord - 1]}, noun, d.ord); }
      if (d.plural && !d.ord && es.size() > 1 && es.size() >= d.count) { return Meant1({es.end() - (d.count ? d.count : es.size()), es.end()}, noun, es.size() - (d.count ? d.count : es.size()) + 1); }
    }
    if (how == 'd' && d.ord) {  //the third pig: the one told so, else the third of them met (the first house), else one more
      for (int i = FIRST_THING; i < ents.size(); i++) { if (ents[i].ord == d.ord && Fits(ents[i], d, owner)) { return Mention(i); } }
      Desc any = d;
      any.ord = 0;
      std::vector<int> met;
      for (int i = FIRST_THING; i < ents.size(); i++) { if (Fits(ents[i], any, owner)) { met.push_back(i); } }
      if (met.size() >= d.ord && !ents[met[d.ord - 1]].ord) {
        ents[met[d.ord - 1]].ord = d.ord;
        return Mention(met[d.ord - 1]);
      }
    }
    if (how == 'd' && d.ord == 0) {
      /* The best fit: most of the said traits known of it ("the big dog" picks the big one), then the kind nearest
         the description (a dog and a man: "the animal" is the dog, a man is a person first), then the latest */
      int best = 0, bestn = -1000;
      for (int i = FIRST_THING; i < ents.size(); i++) {
        if (!Fits(ents[i], d, owner)) { continue; }
        if (Other(ents[i], d)) { continue; }  //the middle bowl isn't the big one
        if (std::ranges::any_of(bind, [&](const auto& b) { return b.second == (uint32_t)i; })) { continue; }  //the small girl that the girl loves: not herself
        int n = -Steps(ents[i].Kind(), d.kind);
        for (uint32_t tr : d.traits) { n += 100 * HasTrait(ents[i].Traits(), tr); }
        if (n > bestn || (n == bestn && ents[i].last > ents[best].last)) { best = i; bestn = n; }
      }
      if (best) {
        Entity& e = ents[best];
        if (owner && e.Owner() != owner) { e.SetOwner(owner); }  //the cat she was told to have
        for (uint32_t tr : d.traits) { if (!HasTrait(e.Traits(), tr)) { e.AddTrait(tr); } }
        if (d.kind && e.Kind() && d.kind != e.Kind() && tree.IsAnc(d.kind, e.Kind())) { e.SetKind(d.kind); e.head = d.head; }  //the poodle
        return Mention(best);
      }
      if (d.base && !d.plural) {  //he was a beautiful swan (or became one) ... the new swan: him, told to be one
        for (const Fact* f : Events()) {
          bool n = false;
          uint32_t c = Untensed(f->term, n);
          if (n || f->line != line || !IsApp(c) || Arity(c) != 2 || (NodeOf(Head(c)) != CORE(being) && NodeOf(Head(c)) != CORE(becoming)) || !RefId(Arg(c, 1)) || ents[RefId(Arg(c, 1))].plural) { continue; }
          uint32_t w = Arg(c, 2);
          if (IsApp(w, 1) && Definiteness(Head(w)) == 'i' && Describe(Arg(w, 1)).kind == d.kind && (d.kind || Describe(Arg(w, 1)).base == d.base) && !Describe(Arg(w, 1)).plural) { return Mention(RefId(Arg(c, 1))); }
        }
      }
    }
    uint32_t group = 0;  //the first pig, the two pigs: of the three little pigs
    if (d.ord || (d.plural && how == 'd')) {
      Desc g = d;
      g.plural = true;
      g.ord = g.count = 0;
      g.traits.clear();
      group = Latest([&](const Entity& o) { return o.count > (d.plural ? d.count : 1) && Fits(o, g, owner); });
    }
    const uint32_t happened = how == 'd' && !d.plural && !d.ord ? EventCalled(noun, owner) : 0;  //the fight: John fought Tom (EVENTS)
    if (happened && events[happened].meant) { return Mention(events[happened].meant); }
    if (how == 'd' && !d.plural && !d.ord && !happened) { if (const uint32_t who = DoerCalled(noun)) { return Mention(who); } }  //the cook: John cooked
    const uint32_t from = how == 'd' && !d.plural && !d.ord && !happened ? FoldOf(d, owner) : 0;  //the tall tree, forgotten: one of the forest's (FOLDING)
    Entity& e = New();
    Saw(d.kind);
    e.SetKind(d.kind);
    e.from = from;
    if (happened) { Mean(e, happened); }
    e.noun = noun;
    e.head = d.head;
    e.det = owner ? 0 : det;
    e.SetOwner(owner);
    e.SetTraits(d.traits);
    e.plural = d.plural;
    e.ord = d.ord;
    e.count = d.count;
    e.in = group;
    return e.id;
  }

  /* Who a name means where it's said: one met on the timeline being told, else the one known, and in a made-up story its version of the one
     known (version: Paris fell, in the tale), which what's told there is told of (ACCOUNTS). 0: no one yet. real: whoever's talking, or
     spoken to, whatever story is being told */
  uint32_t NameHere(uint32_t name, bool real = false) const {
    const auto called = [&](const Entity& e) { return e.name == name; };
    if (!real && MadeUp(line)) {
      if (const uint32_t id = Latest([&](const Entity& e) { return called(e) && e.line == line; })) { return id; }
      return Latest([&](const Entity& e) { return called(e) && MadeUp(e.line); });  //told again (LIFE)
    }
    const uint32_t id = Latest([&](const Entity& e) { return called(e) && !MadeUp(e.line); });
    return id ? id : Latest(called);
  }
  uint32_t Named(uint32_t name) { return Called(name, false); }
  uint32_t Real1(uint32_t name) { return Called(name, true); }  //whoever's talking or spoken to
  uint32_t Called(uint32_t name, bool real) {
    if (const uint32_t id = NameHere(name, real)) { return Mention(id); }
    const uint32_t of = Latest([&](const Entity& e) { return e.name == name; });
    if (of && (asking || of == speaker || of == listener)) { return Mention(of); }
    const uint32_t kind = of ? ents[of].Kind() : 0;
    const char sex = of ? ents[of].ToldSex() : 0;
    Entity& e = New();
    e.name = name;
    e.SetKind(kind);
    if (sex) { e.SetSex(sex); }
    e.version = of;
    const uint32_t id = e.id;
    if (!of) { MetBefore(id); }
    return id;
  }

  /* A list that says who a group met just before is: there were three bears, a big bear, a middle bear and a little bear.
     As many, all of its kind: the group, each now one of it. 0: no such group */
  uint32_t Listed(const std::vector<uint32_t>& ids) {
    uint32_t k = ids.size() > 1 && !asking ? ents[ids[0]].Kind() : 0;
    if (!k || std::ranges::any_of(ids, [&](uint32_t i) { return ents[i].Kind() != k || ents[i].plural || ents[i].name || (ents[i].in && ents[i].in != ents[ids[0]].in); })) { return 0; }
    uint32_t g = Latest([&](const Entity& e) { return e.plural && e.Members().empty() && e.Kind() == k && e.count == (int)ids.size(); });
    if (!g) { return 0; }
    for (uint32_t i : ids) { ents[i].in = g; }
    return Mention(g);
  }
  //A group: my sister and I. The same members are the same group
  uint32_t Group(const std::vector<uint32_t>& ids) {
    uint32_t id = Latest([&](const Entity& e) { return e.Members().size() == ids.size() && !e.pron && std::ranges::is_permutation(e.Members(), ids); });
    if (id) { return Mention(id); }
    Entity& e = New();
    e.SetMembers(ids);
    e.plural = true;
    return e.id;
  }

  int inside = 0;       //clauses said, thought or believed round what's being resolved
  bool anyone = false;  //its indefinites are any of their kind (a mouse can help a lion), no one met
  /******************** RESOLVING ***********************/
  /* t with its noun phrases replaced by referents. pred: t is what the copula says the subject is (a teacher):
     a description, not a new thing */
  uint32_t Resolve(uint32_t t, bool pred = false, uint32_t verb = 0, int slot = 0) {
    if (auto it = bind.find(t); it != bind.end()) { return Ref(Mention(it->second)); }
    if (IsApp(t, 1) && TimesIn(t)) { return t; }  //three times: how often, nothing met (EVENTS)
    t = Firsts(t);  //girl₂: someone else than the clause is about (Noun)
    Term x = T(t);
    if (uint32_t n = x.k == TK::App && Arity(t) == 1 ? NodeOf(Head(t)) : 0; n && tree.Is(n, CORE(titled)) && IsName(Arg(t, 1))) { return ResolveTitled(t, n); }  //Mr Smith: Smith, a man (GENDER)
    if (x.k == TK::Sym) {
      if (IsName(t)) { return Ref(Named(t)); }
      if (!asking && !pred && lex.InRole("pointing-one", Lower(std::string(Name(t))))) { pointedTo = LastTold(); return t; }  //this scared the pigs
      uint32_t n = NodeOf(t);
      if (n && IsPronoun(n)) {
        uint32_t id = Pronoun(n, verb, slot);
        return id ? Ref(id) : t;
      }
      return t;  //baseball, big: kinds and descriptions, not things
    }
    if (x.k != TK::App) { return t; }
    uint32_t h = x.args[0];
    if (pred && IsApp(h)) { return t; }  //best friends: SUPERLATIVE(good)(PLURAL(friend)), what they are
    std::string hn = Name(h);
    Amount q;
    if (Context::Quantity(t, q)) { return t; }  //two hours: an amount
    if (Arity(t) == 1 && (BranchNodeOf(h) == CORE(determiner) || IsNumeral(h))) { 
      struct At { uint32_t& v; int& s; uint32_t v0; int s0; ~At() { v = v0; s = s0; } } at{atVerb, atSlot, atVerb, atSlot};
      atVerb = verb;
      atSlot = slot;
      return ResolveNoun(t, x, h, pred);
    }  //the dog; three pigs
    if ((hn == "of" || hn == "with" || hn == "about") && BranchNodeOf(h) == CORE(preposition) && Arity(t) == 2 && !IsClause(x.args[2])) {  //a house of straw: a trait of the house
      if (const uint32_t id = ResolveOf(h, x.args[1], x.args[2])) { return Ref(id); }
    }
    if (Arity(t) == 2 && BranchNodeOf(h) == CORE(preposition) && !IsClause(x.args[1]) && !IsClause(x.args[2])) {  //the fight between John and Tom
      if (const uint32_t id = EventWith(h, x.args[1], x.args[2])) { return Ref(id); }
    }
    if (hn == "APPOS" && Arity(t) == 2 && IsName(x.args[2])) { return ResolveNamed(x); }  //my kitten Jimmy: Jimmy, a kitten (mine)
    if (hn == "POSSESSIVE" && Arity(t) == 2) {  //John's dog
      uint32_t o = RefId(Resolve(x.args[1]));
      if (o) { return Ref(Noun(0, x.args[2], o)); }
    }
    if (Arity(t) == 1 && !pred && !asking && BranchNodeOf(h) == CORE(adjective) && Describe(t).plural && !IsClause(t)) { return Ref(Noun(0, t, 0)); }  //little yellow ducklings
    if (hn == "PLURAL" && Arity(t) == 1 && !pred && !asking) { return Ref(Noun(0, t, 0)); }  //apples (asked: any apples)
    if (hn == "that" && Arity(t) == 2 && IsClause(x.args[2])) {  //the man that ate the apple: he ate it, a fact
      uint32_t r = Resolve(x.args[1], pred);
      uint32_t id = RefId(r);
      if (!id) { return t; }
      bind[x.args[1]] = id;
      Add(x.args[2], false);
      bind.erase(x.args[1]);
      return r;
    }
    if (BranchNodeOf(h) == CORE(conjunction) && !IsClause(t)) {  //my sister and I
      std::vector<uint32_t> ids;
      for (int i = 1; i < x.args.size(); i++) { ids.push_back(RefId(Resolve(x.args[i], pred))); }
      if (!IsIn(0u, ids)) {
        if (uint32_t g = Listed(ids)) { return Ref(g); }
        return Ref(Group(ids));
      }
    }
    return ResolveClause(t, x, h);
  }
  /* The house of straw, my house of brick, John's box of apples, a story about a wolf: what's after h is a trait of the one it's said of, whose
     if it's said to be someone's. 0 if it's no one (some of my dogs) */
  uint32_t ResolveOf(uint32_t h, uint32_t np, uint32_t y) {
    const bool of = NodeOf(h) == CORE(of), theirs = HeadIs(np, "POSSESSIVE") && Arity(np) == 2, said = IsApp(np, 1) && BranchNodeOf(Head(np)) == CORE(determiner);
    const bool mine = said && tree.PropOf(NodeOf(Head(np)), "owner");
    if ((!said && !theirs) || (!of && (theirs || mine))) { return 0; }
    const uint32_t noun = Arg(np, theirs ? 2 : 1), k = Speaker::KindSaid(noun);
    if (NodeOf(h) == CORE(about) && !IsIn((uint32_t)CORE(theme), Speaker::Wondered(k))) { return 0; }
    if (const uint32_t who = of && said && NodeOf(Head(np)) == CORE(the) ? CalledSo(y) : 0) {  //Straw is a man: the house of straw may be his; a box of straw has straw in it all the same
      Speaker::OfY o = Speaker::AsOf(y);
      o.owns = true;
      if (Speaker::OfWhat(k, o) == CORE(ownership)) { return Noun(0, noun, who); }
    }
    const uint32_t owner = theirs ? RefId(Resolve(Arg(np, 1))) : mine ? OwnerSaid(Head(np)) : 0;
    if ((theirs || mine) && !owner) { return 0; }
    const uint32_t o = Resolve(y, true);  //of bricks: what kind, not some bricks (the house of the man: him)
    return Noun(theirs ? 0 : Head(np), noun, owner, {MkApp(h, {o})});
  }
  /* What np, a noun meaning something that happened (EVENTS), means with p(y) said of it: the fight between John and Tom, John's fight with Tom
     (they took part), the party in the garden (it was there). 0 if none told of is so */
  uint32_t EventWith(uint32_t p, uint32_t np, uint32_t y) {
    const bool theirs = HeadIs(np, "POSSESSIVE") && Arity(np) == 2;
    if (!theirs && !(IsApp(np, 1) && NodeOf(Head(np)) == CORE(the))) { return 0; }
    const uint32_t noun = Arg(np, theirs ? 2 : 1);
    if (EventsCalled(noun, 0).empty()) { return 0; }
    const uint32_t owner = theirs ? RefId(Resolve(Arg(np, 1))) : 0, o = RefId(Resolve(y));
    if (!o || (theirs && !owner)) { return 0; }
    const std::vector<uint32_t> all = EventsCalled(noun, 0), theirsToo = owner ? EventsCalled(noun, owner) : all;
    const std::vector<uint32_t> who = ents[o].Members().empty() ? std::vector<uint32_t>{o} : ents[o].Members();
    const bool took = NodeOf(p) == CORE(with) || lex.InRole("range-between", Lower(std::string(Name(p))));
    for (int i = (int)all.size() - 1; i >= 0; i--) {
      if (!IsIn(all[i], theirsToo)) { continue; }
      const auto has = [&](uint32_t id) { return std::ranges::any_of(events[all[i]].node.slots, [&](const Slot& s) {
        return (took ? s.key == CORE(who) || s.key == CORE(what) || s.key == CORE(with) : s.key == NodeOf(p)) && (RefId(s.val) == id || (RefId(s.val) && IsIn(id, ents[RefId(s.val)].Members())));
      }); };
      if (std::ranges::all_of(who, has)) {
        const uint32_t id = Meant1({all[i]}, noun, all.size() > 1 ? i + 1 : 0);
        if (owner && all.size() > 1) { ents[id].SetOwner(owner); ents[id].det = 0; }
        if (const uint32_t as = MkApp(p, {Ref(o)}); all.size() > 1 && !HasTrait(ents[id].Traits(), as)) { ents[id].AddTrait(as); }  //called so from now on, not the first fight
        return id;
      }
    }
    return 0;
  }
  //Who my, his or her says the owner is, 0 if not known
  uint32_t OwnerSaid(uint32_t det) {
    const Prop* o = tree.PropOf(NodeOf(det), "owner");
    if (!o || o->words.empty()) { return 0; }
    uint32_t pn = Concept(o->words[0]), owner = 0;
    std::vector<uint32_t> co = coargs;  //his may be the subject (the pig saved his brothers), unlike him (John saw him)
    coargs.clear();
    const std::string pw = pn ? tree.Name(pn) : "";
    const char osex = pw == "him" ? 'm' : pw == "her" ? 'f' : 0;
    if (osex && doerNow && !ents[doerNow].plural && Sex(ents[doerNow]) == osex) { owner = Mention(doerNow); }  //the queen took him to her palace: hers, known to be a she (a mouse ran over his nose: can't tell)
    else { owner = pn ? Pronoun(pn, 0, -1) : 0; }  //his: whoever's latest, not by last sentence's roles
    coargs = co;
    return owner;
  }
  //Someone met whose name is word y, however it's written: 0 if no one is
  uint32_t CalledSo(uint32_t y) {
    if (T(y).k != TK::Sym || IsPronoun(NodeOf(y))) { return 0; }
    const auto plain = [](uint32_t t) { std::string w = Name(t); Unstar(w); return Lower(w); };
    const std::string w = T(y).s ? Lower(tree.Spell(T(y).s)) : plain(y);
    return w.size() > 1 ? Latest([&](const Entity& e) { return e.name && plain(e.name) == w; }) : 0;
  }
  uint32_t ResolveTitled(uint32_t t, uint32_t n) {
    uint32_t id = Named(Arg(t, 1));
    if (!ents[id].ToldSex()) { ents[id].SetSex(tree.Is(n, CORE(male)) ? 'm' : tree.Is(n, CORE(female)) ? 'f' : 0); }  //over what the language says of the name
    ents[id].title = Head(t);
    for (uint32_t m : {CORE(married), CORE(unmarried)}) {  //Mrs Smith: married (a title that says so)
      if (m && tree.Is(n, m) && !IsIn(W(m), ents[id].Traits())) { ents[id].AddTrait(W(m)); }
    }
    return Ref(id);
  }
  uint32_t ResolveNoun(uint32_t t, const Term& x, uint32_t h, bool pred) {
    if ((pred || asking || anyone) && Definiteness(h) == 'i') { return t; }  //(anyone: a mouse can help a lion)  //John is a teacher; does Tweety have wings? (any)
    if (NodeOf(h) == CORE(both)) { if (const uint32_t g = TheTwo(x.args[1])) { return Ref(g); } }
    const uint32_t owner = OwnerSaid(h);  //my, her: the owner is a pronoun
    if (Term j = T(x.args[1]); owner && j.k == TK::App && NodeOf(j.args[0]) == CORE(and_) && !IsClause(x.args[1])) {  //his brothers and sisters: both his
      std::vector<uint32_t> ids;
      for (int i = 1; i < j.args.size(); i++) { ids.push_back(Noun(h, j.args[i], owner)); }
      if (!IsIn(0u, ids)) { return Ref(Group(ids)); }
    }
    if (const uint32_t g = owner || asking ? 0 : Pointed(h, x.args[1])) { return Ref(g); }
    uint32_t id = Noun(h, x.args[1], owner);
    return id ? Ref(id) : MkApp(h, {Resolve(x.args[1])});
  }
  uint32_t atVerb = 0;  //the verb a noun being resolved is said with, and its place there: the cook slept
  int atSlot = 0;
  //Both dogs: the two there are, 0 if there aren't two
  uint32_t TheTwo(uint32_t noun) {
    if (const std::vector<uint32_t> es = EventsCalled(noun, 0); es.size() == 2) { return Meant1(es, noun, 1); }
    const Desc d = Describe(noun);
    if (const uint32_t g = Latest([&](const Entity& e) { return e.plural && e.count == 2 && Fits(e, d, 0); })) { return Mention(g); }
    std::vector<uint32_t> ids = OnesLike(noun);
    std::erase_if(ids, [&](uint32_t id) { return ents[id].plural; });
    return ids.size() == 2 ? Group(ids) : 0;
  }
  uint32_t pointedTo = 0;  //what this or that is in the clause being read: a fact's term
  //The last thing told to have happened or be so
  uint32_t LastTold() const {
    for (int i = (int)facts.size() - 1; i >= 0; i--) { const Fact& f = facts[i]; if (!f.generic && f.Heard() && !f.implied && f.sure.Believed()) { return f.term; } }
    return 0;
  }
  /* These animals, this vehicle, by a word over what was met: the dog and the cat, the car. Those of the last sentence that had any.
     0: none, or the word itself was met */
  uint32_t Pointed(uint32_t h, uint32_t n) {
    if (!lex.InRole("pointing", Lower(std::string(Name(h))))) { return 0; }
    const bool many = HeadIs(n, "PLURAL");
    const uint32_t k = NodeOf(KindWord(n));
    if (!k || !IsNoun(k) || k == CORE(thing)) { return 0; }
    const auto live = [&](const Entity& e) { return e.id >= FIRST_THING && !e.hidden && !e.reference && !Aside(e) && e.Kind(); };
    if (std::ranges::any_of(ents, [&](const Entity& e) { return live(e) && e.Kind() == k && e.plural == many; })) { return 0; }
    if (!many) { return Latest([&](const Entity& e) { return live(e) && !e.plural && tree.Is(e.Kind(), k); }); }
    for (int i = (int)facts.size() - 1; i >= 0; i--) {
      if (facts[i].generic || !facts[i].Heard()) { continue; }
      std::vector<uint32_t> ids;
      for (const Entity& e : ents) { if (live(e) && tree.Is(e.Kind(), k) && (Speaks(facts[i].term, e.id) || std::ranges::any_of(ents, [&](const Entity& g) { return IsIn(e.id, g.Members()) && Speaks(facts[i].term, g.id); }))) { ids.push_back(e.id); } }
      if (ids.size() == 1 && ents[ids[0]].plural) { return Mention(ids[0]); }
      if (ids.size() > 1 && std::ranges::none_of(ids, [&](uint32_t id) { return ents[id].plural; })) { return Group(ids); }
    }
    return 0;
  }
  uint32_t ResolveNamed(const Term& x) {
    uint32_t name = x.args[2];
    if (uint32_t id = NameHere(name)) {  //Jimmy, met before: described now
      Desc d = Describe(IsApp(x.args[1], 1) ? Arg(x.args[1], 1) : x.args[1]);
      Entity& e = ents[id];
      if (d.kind && (!e.Kind() || tree.IsAnc(d.kind, e.Kind()))) { e.SetKind(d.kind); e.head = d.head; }
      for (uint32_t tr : d.traits) { e.AddNewTrait(tr); }
      return Ref(Mention(id));
    }
    uint32_t id = RefId(Resolve(x.args[1]));
    if (id && id >= FIRST_THING && !ents[id].name) { ents[id].name = name; return Ref(id); }
    return Ref(Named(name));
  }
  //A clause, or whatever else says something of its parts: each part resolved
  uint32_t ResolveClause(uint32_t t, const Term& x, uint32_t h) {
    bool cop = (NodeOf(h)) == CORE(being);
    const bool any0 = anyone, live0 = living, time0 = timing;
    if (inside && (NodeOf(h) == CORE(can) || NodeOf(h) == CORE(could)) && Arity(t) == 1) {  //he thought that a mouse could help a lion: any mouse, any lion
      Term c = T(IsApp(x.args[1]) && NodeOf(Head(x.args[1])) == CORE(not_) ? Arg(x.args[1], 1) : x.args[1]);
      uint32_t s = c.k == TK::App && c.args.size() > 1 ? c.args[1] : 0;
      if (s && IsApp(s, 1) && NodeOf(Head(s)) == CORE(a)) { anyone = true; }
    }
    if (cop && Arity(t) == 2) { uint32_t k = NodeOf(KindWord(x.args[2])); living = k && (tree.Is(k, CORE(person)) || tree.Is(k, CORE(animal))); timing = k && CORE(time_thing) && tree.IsAnc(k, CORE(time_thing)); }
    struct Back { bool &a, &b, &c; bool a0, b0, c0; ~Back() { a = a0; b = b0; c = c0; } } back{anyone, living, timing, any0, live0, time0};
    struct Said { uint32_t &q, q0; ~Said() { q = q0; } } said{saidOf, saidOf};
    saidOf = 0;
    if (cop && Arity(t) == 2) { uint32_t q = x.args[2]; while (IsApp(q, 1) && BranchNodeOf(Head(q)) == CORE(adverb)) { q = Arg(q, 1); } saidOf = AdjFeature(NodeOf(q)); }  //they were very hungry
    bool verbal = BranchNodeOf(h) == CORE(action) || (T(h).k == TK::Sym && !T(h).s && Name(h).ends_with("*"));  //bark*: a guessed verb
    uint32_t v = BranchNodeOf(h) == CORE(action) ? NodeOf(h) : 0;
    std::vector<uint32_t> saved = coargs, a;
    if (verbal) { coargs.clear(); }
    std::string vn = v ? tree.Name(v) : "";
    int asSaid = (vn == "calling" || vn == "naming") && Arity(t) == 3 ? (Name(x.args[1]) == "_" ? 2 : 3) : 0;  //a story called the three little pigs: a name, kept as said
    for (int i = 1; i < x.args.size(); i++) {
      if (i == asSaid) { a.push_back(Learned(x.args[i])); continue; }
      std::vector<uint32_t> held;  //a lion wanted to eat: eating(a(lion)) is the same lion's, not another's (the to-verb's subject)
      if (verbal && IsClause(x.args[i]) && !IsTagSym(Head(x.args[i]))) {
        for (int j = 1; j < i; j++) { if (IsApp(x.args[j]) && RefId(a[j - 1]) && !bind.contains(x.args[j])) { bind[x.args[j]] = RefId(a[j - 1]); held.push_back(x.args[j]); } }
      }
      const int in0 = inside;
      inside += verbal && IsClause(x.args[i]);
      const uint32_t doer0 = doerNow;
      if (i > 1 && (verbal || BranchNodeOf(h) == CORE(preposition))) { doerNow = verbal ? RefId(a[0]) : IsClause(a[0]) ? Agent(a[0]) : doerNow; }
      if (v == CORE(having) && i == 2 && IsApp(x.args[i], 2) && IsPreposition(NodeOf(Head(x.args[i]))) && NodeOf(Arg(x.args[i], 2)) == CORE(it) && RefId(a[0]) && !IsPerson(ents[RefId(a[0])])) {  //the box has apples in it: in itself, said so
        a.push_back(MkApp(Head(x.args[i]), {Resolve(Arg(x.args[i], 1)), Arg(x.args[i], 2)}));
        continue;
      }
      a.push_back(Resolve(x.args[i], (cop && i == 2) || (v == CORE(becoming) && i == 2) || (NodeOf(h) == CORE(like_preposition) && i + 1 == x.args.size()), v, i - 1));  //like a wolf: any
      doerNow = doer0;
      inside = in0;
      for (uint32_t b : held) { bind.erase(b); }
      if (verbal && RefId(a.back())) { coargs.push_back(RefId(a.back())); }
    }
    coargs = saved;
    return MkApp(Resolve(h), a);
  }

  //The copula teaches what it says: the dog is big (a trait), John is a teacher (a kind)
  //Two values of one quality: brown, black
  static bool SameQuality(uint32_t a, uint32_t b) {
    const uint32_t x = NodeOf(a), y = NodeOf(b);
    return x && y && tree.nodes[x].parent == tree.nodes[y].parent && tree.nodes[x].parent != CORE(adjective) && !tree.Is(x, CORE(mood));
  }
  //Was quality q only said of id as it was (Rex was brown), not as it is or as one tells it by (the brown dog)?
  bool OnlyWas(uint32_t id, uint32_t q) const {
    const auto told = [&](const char* tense) {
      return std::ranges::any_of(facts, [&](const Fact& f) {
        const uint32_t c = HeadIs(f.term, tense) ? Arg(f.term, 1) : 0;
        return f.Heard() && c && Arity(c) == 2 && NodeOf(Head(c)) == CORE(being) && RefId(Arg(c, 1)) == id && NodeOf(Arg(c, 2)) == NodeOf(q);
      });
    };
    return told("PAST") && !told("PRESENT") && !(ents[id].noun && HasTrait(Describe(ents[id].noun).traits, q));
  }
  //Is what pos says one is like only what they were, being otherwise now? Rex was brown, and is black: is he brown?
  bool NoLonger(uint32_t pos) const {
    const uint32_t c = HeadIs(pos, "PRESENT") ? Arg(pos, 1) : 0, id = c && NodeOf(Head(c)) == CORE(being) && Arity(c) == 2 ? RefId(Arg(c, 1)) : 0, q = id ? Arg(c, 2) : 0;
    if (!id || id >= ents.size() || BranchNodeOf(q) != CORE(adjective) || !OnlyWas(id, q)) { return false; }
    return std::ranges::any_of(ents[id].Traits(), [&](uint32_t o) { return o != q && SameQuality(o, q) && !OnlyWas(id, o); });
  }
  void Learn(uint32_t t, bool past = false) {
    Term x = T(t);
    if (x.k != TK::App) { return; }
    if ((NodeOf(x.args[0])) == CORE(being) && x.args.size() == 3) {
      uint32_t id = RefId(x.args[1]);
      if (!id || id < FIRST_THING) { return; }
      Entity& e = ents[id];
      uint32_t p = x.args[2];
      if (past && BranchNodeOf(p) == CORE(adjective) && std::ranges::any_of(e.Traits(), [&](uint32_t o) { return o != p && SameQuality(o, p) && !OnlyWas(id, o); })) { return; }  //he is black, he was brown
      if (BranchNodeOf(p) == CORE(adjective) && !IsIn(p, e.Traits())) {  //the dog is small: no longer big
        e.DropTraits([&](uint32_t o) { return Clashes(o, p) || (!past && SameQuality(o, p) && OnlyWas(id, o)); });
        e.AddTrait(p);
      }
      std::string key;
      if (Prop m; Folded(p, key, [&](Prop& r) { return MeasureRef(id, key, r); }, m)) { ents[id].Measures()[key] = m; return; }  //Rex is four years old
      if (IsApp(p, 1) && Definiteness(Head(p)) == 'i') {
        Desc d = Describe(Arg(p, 1));
        for (uint32_t tr : d.traits) {  //John is a former teacher: former, of teacher
          if (!Denying(NodeOf(tr)) || IsIn(tr, e.Traits())) { continue; }
          e.AddTrait(tr);
          e.taken = d.head;
        }
        if (d.kind && (!e.Kind() || tree.IsAnc(d.kind, e.Kind()))) { e.SetKind(d.kind); if (!e.name) { e.head = d.head; } }
      }
      return;
    }
    if (IsTagSym(x.args[0]) && x.args.size() == 2) { Learn(x.args[1], past || HeadIs(t, "PAST")); }  //PRESENT(being(...)): not under not()
  }

  //A verb applied (known or guessed)
  static bool IsVerbal(uint32_t t) {
    uint32_t h = Head(t);
    return h && (BranchNodeOf(h) == CORE(action) || (T(h).k == TK::Sym && !T(h).s && Name(h).ends_with("*")));
  }

  //The verb a clause is about and its subject, under tags: PRESENT(being(a(hammer), ...)) => a(hammer)
  static uint32_t Subject(uint32_t t) {
    Term x = T(t);
    if (x.k != TK::App) { return 0; }
    if (IsTagSym(x.args[0]) || Name(x.args[0]) == "not") { return x.args.size() == 2 ? Subject(x.args[1]) : 0; }
    //if (BranchNodeOf(x.args[0]) == CORE(preposition) && x.args.size() > 1 && IsVerbal(x.args[1])) { return Subject(x.args[1]); }  //for(using(...), Z)
    const std::function<bool(uint32_t)> beside = [&](uint32_t c) {  //something more said of a clause: in Europe, well, can
      const uint32_t b = BranchNodeOf(Head(c));
      return (IsApp(c, 2) && b == CORE(preposition)) || (IsApp(c, 1) && IsApp(Arg(c, 1)) && (b == CORE(adverb) || (b == CORE(action) && (IsVerbal(Arg(c, 1)) || beside(Arg(c, 1))))));
    };
    if (beside(t)) {  //for(using(...), Z), in(for(using(...), Z), Europe), on(well(sleeping(x)), y)
      uint32_t in = x.args[1];
      while (beside(in)) { in = Arg(in, 1); }
      if (IsVerbal(in)) { return Subject(in); }
    }
    if (x.args.size() > 2 && Name(x.args[1]) == "_") { return x.args.back(); }  //using(_, a(hammer)): a passive's subject
    return x.args.size() > 1 ? x.args[1] : 0;  //the verb, known or guessed
  }

  //Is t a kind called by a name of its own (Python, HTML): said without a, as names are
  static bool KindName(uint32_t t) {
    const uint32_t s = T(t).k == TK::Sym ? T(t).s : 0;
    if (!s || !IsNoun(tree.senses[s].node)) { return false; }
    return std::ranges::any_of(tree.senses[s].types, [](const auto& x) { return wtypes.types[x.first].name == "name"; });
  }

  //PROBLEM: a name an entry has as a word is that word when words are looked up: Zed the letter, Rust the oxide
  //Are the kinds under y called by names (programming language: Python)? What's said to be one is a kind too, not someone
  static bool HoldsNames(uint32_t y) {
    if (!y || !CORE(computer_language) || !tree.IsAnc(y, CORE(computer_language))) { return false; }  //(a people's language is talked in: TAI.h TAUGHT IN WORDS)
    for (uint32_t k : tree.nodes[y].kids) {
      const uint32_t s = tree.nodes[k].name;
      if (tree.nodes[k].live && s && (KindName(SenseWord(s)) || HoldsNames(k))) { return true; }
    }
    return false;
  }

  //Many of a kind, some sort of them: big(PLURAL(dog)), vegetable(PLURAL(oil))
  static bool ManyOf(uint32_t s) {
    while (IsApp(s, 1) && (BranchNodeOf(Head(s)) == CORE(adjective) || BranchNodeOf(Head(s)) == CORE(noun)) && !tree.Is(NodeOf(Head(s)), CORE(denying))) { s = Arg(s, 1); }
    return HeadIs(s, "PLURAL");
  }
  //About kinds: present tense, and the subject is "a hammer" or "dogs"
  static bool Generic(uint32_t t) {
    if (!HeadIs(t, "PRESENT")) { return false; }
    uint32_t s = Subject(t);
    if (ManyOf(s)) { return true; }  //vegetable oils are made from plants
    if (KindName(s)) { return true; }  //Python uses indentation
    if (T(s).k == TK::Sym && !T(s).s && Name(s).ends_with("*") && NodeOf(Head(Arg(t, 1))) == CORE(being) && Arity(Arg(t, 1)) == 2 && HoldsNames(NodeOf(KindWord(Arg(Arg(t, 1), 2))))) { return true; }  //Zed is a programming language: a new kind
    if (!s || !IsApp(s)) { return false; }
    std::string h = Name(Head(s));
    Share sh;
    return (Arity(s) == 1 && (h == "a" || h == "an")) || h == "PLURAL" || (Arity(s) == 1 && h != "no" && ShareOf(Head(s), sh) && HeadIs(Arg(s, 1), "PLURAL"));
  }

  //The main verb of a clause: through tags, not, and modifiers of it (to(running(@4), @5) => running(@4))
  static uint32_t MainVerb(uint32_t t) {
    Term x = T(t);
    if (x.k != TK::App) { return 0; }
    uint32_t h = x.args[0];
    if (IsTagSym(h) || Name(h) == "not") { return x.args.size() == 2 ? MainVerb(x.args[1]) : 0; }
    if (BranchNodeOf(h) == CORE(action) || (T(h).k == TK::Sym && !T(h).s && Name(h).ends_with("*"))) { return t; }
    for (int i = 1; i < x.args.size(); i++) { if (IsClause(x.args[i]) || BranchNodeOf(Head(x.args[i])) == CORE(action)) { return MainVerb(x.args[i]); } }
    return 0;
  }

  /* Who had which role in the sentence just read, for the next sentence's pronouns. Roles as said, not as meant:
     "John was loved by Zach" means love(Zach, John), but John is its subject, so "he" next is John. A passive is
     found by the order the words came in (heard): the object said before the subject */
  void Roles(uint32_t r) {
    roles.clear();
    uint32_t v = MainVerb(r);
    for (int i = 1; v && i < T(v).args.size(); i++) { if (uint32_t id = RefId(Arg(v, i))) { roles[id] = i - 1; } }
    if (!v || T(v).args.size() < 3) { return; }
    uint32_t s = RefId(Arg(v, 1)), o = RefId(Arg(v, 2));
    int ps = SaidAt(s), po = SaidAt(o);
    if (s && o && s != o && ps >= 0 && po >= 0 && po < ps) { roles[o] = 0; roles[s] = 1; }  //passive: the object was said as subject
  }
  //Where referent id was first said in the sentence heard (by name, noun, or a pronoun that fits it), -1 if not found
  //PROBLEM: irregular plurals (men) and descriptions with no noun aren't found; two referents of one noun both match
  int SaidAt(uint32_t id) const {
    if (!id || id >= ents.size()) { return -1; }
    const Entity& e = ents[id];
    std::vector<std::string> sp;
    auto bare = [](std::string w) { Unstar(w); return Lower(w); };
    if (e.name) { sp.push_back(bare(TermStr(e.name))); }
    if (e.head) { uint32_t h = e.head; while (IsApp(h, 1)) { h = Arg(h, 1); } sp.push_back(bare(TermStr(h))); }
    char sex = Sex(e);
    if (sex == 'm') { sp.insert(sp.end(), {"he", "him"}); }
    if (sex == 'f') { sp.insert(sp.end(), {"she", "her"}); }
    if (e.plural || !e.Members().empty()) { sp.insert(sp.end(), {"they", "them"}); }
    if (!IsPerson(e) && !e.plural && e.Members().empty()) { sp.push_back("it"); }
    for (int i = 0; i < heard.size(); i++) {
      std::string w = Lower(heard[i]);
      for (const std::string& x : sp) {
        if (x.empty()) { continue; }
        if (w == x || (x.size() > 2 && w.starts_with(x) && w.size() <= x.size() + 2)) { return i; }  //dog, dogs
      }
    }
    return -1;
  }

  /******************** BELIEFS ***********************/
  /* Each fact keeps its evidence (Just): who said it, who said the opposite, how often. Its confidence (Belief.h)
     is weighed from that and the sources' trust. Believed facts are recounted as true, doubted ones as false,
     ones in between not at all. Word against word settles nothing (Yager's rule): what isn't disproved stays
     plausible, and a disagreement is asked about:
       one source said both (the dog ran ... the dog didn't run)   Did the dog run?
       two sources disagree (a blorp is a tool / it isn't)          Is a blorp a tool? and what would prove it:
                                                                    What is a blorp used for?
     PROOF settles it. A kind is proven to be a class when it fills every slot the class needs with a believed
     value (tool needs a purpose: told what a blorp is used for, and not refuted, a blorp is a tool). Given
     knowledge (the dictionary as entered) is proof too. Proof overrules denials that don't refute it, and the
     deniers lose some trust (TRUST_LOSS). Refuting the premise (a blorp isn't for cutting wood) takes the proof away.
     A generic belief joins the dictionary once supported enough (MERGE_AT), with its confidence, and the dictionary
     keeps up as evidence comes in; it keeps how sure, not who said it. One that clashes with the dictionary (a dog
     is a tool, when a dog is an animal) is a doubt: Can a dog be a tool? What is a dog used for?
     A proven clash is true of some (a dog is a tool, it guards houses: some dogs are tools, see HOW MANY): the
     disagreement is settled as far as it goes, and nobody loses trust: both were partly right.
     PROBLEM: no proof by contradiction yet: needs inference, with derived beliefs justified by their premises
     PROBLEM: "reasonable" purpose is any believed value; no proof against (a refutation) except denying a premise */
  //t without its negations, which flip neg: PAST(not(running(@3))) => PAST(running(@3)), neg
  static uint32_t Positive(uint32_t t, bool& neg) {
    Term x = T(t);
    if (x.k == TK::App && x.args.size() == 2) {
      if (Name(x.args[0]) == "not") { neg = !neg; return Positive(x.args[1], neg); }
      if (IsTagSym(x.args[0])) { return MkApp(x.args[0], {Positive(x.args[1], neg)}); }
    }
    return t;
  }

  //t said as false, a claim about some said about none: some dogs are tools => no dogs are tools
  static uint32_t Denied(uint32_t t) {
    Statement st = HeadIs(t, "PRESENT") && Arity(t) == 1 ? Parts(Arg(t, 1)) : Statement{};
    if (st.kind && !st.share.All()) {  //some dogs bite => no dogs bite
      uint32_t c = Arg(t, 1);
      return Present(DoneBy(c, MkApp(W(CORE(no_determiner)), {Arg(Arg(c, 1), 1)})));
    }
    return Negated(t);
  }

  //t said as false: PAST(running(@3)) => PAST(not(running(@3)))
  static uint32_t Negated(uint32_t t) {
    Term x = T(t);
    if (x.k == TK::App && x.args.size() == 2 && IsTagSym(x.args[0])) { return MkApp(x.args[0], {Negated(x.args[1])}); }
    return MkApp(W(CORE(not_)), {t});
  }

  /* f's confidence: support for and against from its sources (each by its trust and repeats, independent sources
     together) and from the dictionary, combined by Yager's rule. Proven, its denials are overruled: lo is the
     stronger of its support and its proof (not both: the proof's premise may be the same person's word) */
  void Weigh(Fact& f) const {
    float sup = f.known, opp = f.unknown;
    f.hedge = 0;
    bool plain = false;
    for (const Just& j : f.just) {
      float s = Support(ents[j.source].trust, j.times) * (BeingTold(j.source) ? 1 : j.likely);  //probably: as sure as they said they were
      if (j.against) { opp = Together(opp, s); } else { sup = Together(sup, s); }
      if (!j.against && j.likely < 1) { f.hedge = std::max(f.hedge, j.likely); }
      plain |= !j.against && j.likely >= 1;
    }
    if (plain) { f.hedge = 0; }
    f.told = Combine(sup, opp);
    f.reasoned = 0;
    float rsup = 0, ropp = 0;  //from its reasons: a default yields to what's said about the fact; a strict rule doesn't
    for (const Reason& r : f.why) {
      if (!r.support || (!r.Strict() && f.Heard())) { continue; }
      //as sure as its weakest link (premises, rule), times how many the rule holds for: believed premises and an
      //all-rule make a believed conclusion; almost all makes it probable
      float ps = PremiseSure(r), s = std::min(ps, r.sure.lo) * r.share.lo;
      if (r.against) { ropp = Together(ropp, s); } else { rsup = Together(rsup, s); }
      if (!r.against && ps >= MERGE_AT) { f.reasoned = Together(f.reasoned, s); }  //premises believed: probable
    }
    sup = Together(sup, rsup);
    opp = Together(opp, ropp);
    f.conflict = Conflict(sup, opp);
    f.proof = f.given ? 1 : f.generic ? Proof(f.term) : 0;
    f.sure = f.proof > 0 ? Sure{std::max(sup, f.proof), 1} : Combine(sup, opp);
  }

  /******************** REASONS ***********************/
  /* Beliefs that follow from others keep why (Reason): the rule and the premises. Every review rebuilds the reasons
     from what's believed now (Infer) and weighs each fact again, so a conclusion lasts only while its premises do:
       Tweety is a bird. Birds fly.               Tweety flies (silent: a thought, not something told)
       [Mary] Tweety is not a bird.                its premise disputed: I do not know
       Tweety does not fly.                       a default yields to what's told; an all-rule clashes, and is revised
       a dog is used for guarding houses          some dogs are tools (a definition met: the proof's reason)
     Asked why, the reasons are said: Tweety probably flies because Tweety is a bird and almost all birds fly.
     PROBLEM: only two kinds of inference so far (a kind's behavior for its members, a definition met); rules as data,
     chains of them, and the proof methods (todo.txt LOGIC) are next */
  //How sure a reason's premises are: the weakest. A premise never told is as sure as what's known of the referent
  //(Tweety, seen to be a bird: its kind)
  float PremiseSure(const Reason& r) const {
    float p = 1;
    for (uint32_t t : r.premises) {
      bool neg = false;
      uint32_t pos = Positive(t, neg);
      p = std::min(p, Strength(pos, neg));
    }
    return p;
  }

  /* How sure pos (in positive form) is so, or with neg that it isn't: as a fact, else what's known of its referent (a
     bird flew by: it's a bird), else what the dictionary says of a kind (a sparrow is a bird; a sparrow has wings,
     birds do) */
  float Strength(uint32_t pos, bool neg) const {
    if (float d = DeniedKind(pos, neg); d >= 0) { return d; }  //is the fake knife a knife? no
    if (int tr = Trait(pos); tr >= 0) { return neg ? 1 - tr : tr; }  //the big dog: is it big? yes; small? no
    if (int c = Calculated(pos); c >= 0) { return neg ? 1 - c : c; }  //six is divisible by two: worked out
    if (const Fact* f = Like(pos)) { return neg ? 1 - f->sure.hi : f->sure.lo; }
    if (KindKnown(pos)) { return neg ? 0 : 1; }
    if (!HeadIs(pos, "PRESENT") || Arity(pos) != 1) { return 0; }
    Statement st = Parts(Arg(pos, 1));
    uint32_t k = NodeOf(st.kind);
    if (!k || !IsNoun(k)) { return 0; }
    //if (uint32_t y = st.cls && !st.key ? AdjClass(NodeOf(st.cls)) : 0) {  //a wolf is carnivorous
    if (uint32_t y = StatedClass(st)) {  //a wolf is carnivorous
      const Link* l = ClassLink(k, y);
      if (!l) { return neg ? 0 : tree.Is(k, y) ? 1 : 0; }
      if (neg) { return l->share.None() ? l->sure.lo : 0; }
      return l->share.None() ? 0 : l->sure.lo * (l->share.All() ? 1 : l->share.lo);
    }
    if (st.cls && !st.key) {  //a sparrow is a bird
      uint32_t y = NodeOf(st.cls);
      if (tree.OneOf(k, y)) { return neg ? 0 : 1; }  //dogs are a species
      if (!y || !tree.Is(k, y)) { return 0; }
      return neg ? 0 : Chain(k, y).lo;
    }
    if (!st.key || !st.val) { return 0; }
    const SlotEntry* sl = ValueOf(k, st.key, st.val);  //a sparrow has wings: birds do
    if (!sl || !sl->sure.Believed()) { return 0; }
    if (neg) { return sl->share.None() ? sl->sure.lo : 0; }
    return sl->share.None() ? 0 : sl->sure.lo * (sl->known || sl->share.All() ? 1 : sl->share.lo);
  }
  //PRESENT(being(@3, a(bird))) said of nothing, but @3 is known to be a bird (a bird flew by)
  bool KindKnown(uint32_t t) const {
    if (!HeadIs(t, "PRESENT") || Arity(t) != 1) { return false; }
    uint32_t c = Arg(t, 1);
    if ((NodeOf(Head(c))) != CORE(being) || Arity(c) != 2) { return false; }
    uint32_t id = RefId(Arg(c, 1)), k = NodeOf(KindWord(Arg(c, 2)));
    if (id && id < ents.size() && IsApp(Arg(c, 2), 1) && Definiteness(Head(Arg(c, 2))) == 'i') {  //a robber girl: a girl, and what was said of her
      const Desc d = Describe(Arg(Arg(c, 2), 1));
      if (d.kind && !d.traits.empty() && std::ranges::all_of(d.traits, [&](uint32_t x) { return NounBefore(x) && HasTrait(ents[id].Traits(), x); }) && ents[id].Kind() && tree.Is(ents[id].Kind(), d.kind) && !DenyOf(id)) { return true; }
    }
    //return id && id < ents.size() && k && ents[id].kind && tree.Is(ents[id].kind, k) && !DenyOf(id);  //a fake knife isn't one
    return id && id < ents.size() && k && !Relative(k) && ents[id].Kind() && tree.Is(ents[id].Kind(), k) && !DenyOf(id);  //a fake knife isn't one; dogs are big isn't this dog (MEASURES)
  }
  //Is pos (being(@3, big)) one of the referent's traits as described (the big dog)? 1 yes, 0 one that clashes, -1 neither
  int Trait(uint32_t pos) const {
    if (!HeadIs(pos, "PRESENT") || Arity(pos) != 1) { return -1; }
    uint32_t c = Arg(pos, 1);
    if ((NodeOf(Head(c))) != CORE(being) || Arity(c) != 2) { return -1; }
    uint32_t id = RefId(Arg(c, 1));
    if (!id || id >= ents.size()) { return -1; }
    if (IsApp(Arg(c, 2)) && NodeOf(Head(Arg(c, 2))) == CORE(of)) { return HasTrait(ents[id].Traits(), Arg(c, 2)) ? 1 : -1; }  //a stone house: of stone
    if (BranchNodeOf(Arg(c, 2)) != CORE(adjective)) { return -1; }
    for (uint32_t t : ents[id].Traits()) {
      if (CanonTerm(t) == CanonTerm(Arg(c, 2))) { return 1; }
      if (Clashes(t, Arg(c, 2))) { return 0; }
    }
    return -1;
  }
  /* Is pos (being(@3, a(knife)), positive form) about a referent whose kind word a denying adjective takes back (the fake
     knife)? How sure it is (neg: that it isn't), else -1. Resembling or shifted: it isn't one (now); doubted: not known */
  float DeniedKind(uint32_t pos, bool neg) const {
    if (!HeadIs(pos, "PRESENT") || Arity(pos) != 1) { return -1; }
    uint32_t c = Arg(pos, 1);
    if ((NodeOf(Head(c))) != CORE(being) || Arity(c) != 2) { return -1; }
    uint32_t id = RefId(Arg(c, 1)), k = NodeOf(KindWord(Arg(c, 2)));
    char d = DenyOf(id);
    if (!d || !k || !ents[id].Kind() || !tree.Is(ents[id].Kind(), k)) { return -1; }
    if (d == 'd') { return 0; }
    return neg ? 1 : 0;
  }

  //t follows for reason r: a new fact if it wasn't one (no evidence: only its reasons), or one more reason for it
  void Derive(uint32_t t, const Reason& r, bool generic) {
    Fact* f = nullptr;
    for (Fact& o : facts) { if (o.term == t) { f = &o; } }
    std::map<uint32_t, uint32_t> b;
    for (Fact& o : facts) { if (!f && !generic && !o.generic && o.Heard() && Unify(t, o.term, b)) { f = &o; } }  //Tweety has wings: as told (@4, its wings)
    if (!f) {
      facts.push_back({t, generic});
      f = &facts.back();
      if (generic) {
        Prior p = Known(t);
        f->known = p.sup;
        f->unknown = p.opp;
        f->taught = p.sup > 0;
      }
    }
    for (const Reason& o : f->why) { if (o.rule == r.rule && o.premises == r.premises) { return; } }
    f->why.push_back(r);
  }

  //Every reason, from what's believed now
  void Infer() {
    for (Fact& f : facts) { f.why.clear(); }
    for (int i = 0; i < proved.size(); i++) { Derive(proved[i].first, proved[i].second, Generic(proved[i].first)); }  //worked back to before
    for (int i = 0; i < opined.size(); i++) { Derive(opined[i].first, opined[i].second, false); }  //its own opinions (OPINIONS)
    InferUnfolded();   //one of the forest's trees: in it
    InferLike();       //a robber girl: likely a robber
    InferDerived();    //a young dog: likely a puppy (KINDS BY WHAT THEY ARE)
    InferOpposites();  //not asleep: awake (OPPOSITES)
    InferHolding();    //gave it to her: she has it (HOLDING)
    InferIndirect();  //a cold night: the air was cold during it (WHAT A PROPERTY IS SAID OF)
    InferByKind();
    InferClasses();
    InferPartial();
    Effects();  //what the told events changed (CHANGES)
    InferRules();
  }
  //Was one told to have another number of what its kind has some number of?
  bool ToldFewer(uint32_t id, uint32_t claim) const {
    if (!IsApp(claim, 2)) { return false; }
    const auto many = [&](uint32_t x) -> int { const uint32_t o = RefId(x); return o && o < ents.size() ? ents[o].count : IsApp(x, 1) ? CountOf(Head(x)) : 0; };
    const auto kind = [&](uint32_t x) -> uint32_t { const uint32_t o = RefId(x); if (o && o < ents.size()) { x = ents[o].head; } return KindWord(IsApp(x, 1) && CountOf(Head(x)) ? Arg(x, 1) : x); };
    const uint32_t what = Arg(claim, 2), k = kind(what);
    const int n = many(what);
    if (!n || !k) { return false; }
    return std::ranges::any_of(facts, [&](const Fact& f) {
      bool neg = false;
      const uint32_t c = f.generic || !f.Heard() || !f.sure.Believed() || !HeadIs(f.term, "PRESENT") ? 0 : Untensed(f.term, neg);
      return IsApp(c, 2) && !neg && Head(c) == Head(claim) && RefId(Arg(c, 1)) == id && kind(Arg(c, 2)) == k && many(Arg(c, 2)) && many(Arg(c, 2)) != n;
    });
  }
  void InferByKind() {
    for (int id = FIRST_THING; id < ents.size(); id++) {  //one of a kind does what its kind does: Tweety flies, has wings
      const Entity& e = ents[id];
      attention.Poll();  //Interrupt.h
      if (!e.Kind() || e.plural || !e.Members().empty() || e.pron || (DenyOf(id) && DenyOf(id) != 'r')) { continue; }  //a former president does nothing a president does (PROBLEM: an alleged thief probably steals)
      uint32_t is = Present(MkApp(W(CORE(being)), {Ref(id), AKind(e.Kind())}));
      if (DenyOf(id) == 'r') {  //a fake dog: as it's described (the dog is fake), not as a dog
        uint32_t adj = DenyAdj(id);
        is = Present(MkApp(W(CORE(being)), {Ref(id), NodeWord(adj)}));
      }
      for (uint32_t key : SlotKeys(e.Kind())) {
        if (DenyOf(id) == 'r' && !Keeps(DenyAdj(id), tree.Name(key))) { continue; }  //a fake dog has a dog's parts, doesn't bark
        for (const SlotEntry& sl : tree.SlotEntries(e.Kind(), key)) {
          if (!sl.sure.Believed() || (sl.share.lo < TypeTree::DEFAULT_LO && !sl.share.None())) { continue; }  //some birds fly: says nothing of Tweety
          if (key == CORE(quality) && Relative(NodeOf(sl.val))) { continue; }  //kittens are small (as cats go): Jimmy, as kittens go, isn't (MEASURES)
          uint32_t claim = ClaimOf(key, sl.val, MkTag("_"));
          if (!claim) { continue; }
          Reason r;
          //uint32_t from = tree.nodes[sl.from].name;
          //uint32_t from = tree.nodes[tree.IsProperty(sl.from) ? e.kind : sl.from].name;  //a property: what its kind is (PROPERTIES)
          uint32_t from = tree.nodes[sl.via ? e.Kind() : sl.from].name;  //by a property: what its kind is (FEATURES)
          uint32_t fw = SenseWord(from);
          /*r.rule = sl.share.None() ? Denied(SharedDoes(claim, fw, {0.01f, 0.99f})) : SharedDoes(claim, fw, sl.share);  //no penguins fly
          r.premises = {is};
          r.sure = sl.sure;
          r.share = sl.share.None() ? ALL : sl.share;  //none: all of them don't
          r.against = sl.share.None();
          Derive(Present(DoneBy(claim, Ref(id))), r, false);*/
          if (ToldFewer(id, claim)) { continue; }  //Rex has three legs, though dogs have four
          DeriveFeature(id, is, claim, fw, sl.share, sl.sure);
        }
      }
      if (DenyOf(id)) { continue; }
      for (auto [u, lk] : LikelyKinds(e.Kind())) {  //Tweety is a finch, probably a songbird: probably flies (ABSTRACTION)
        std::vector<Slot> ss = tree.nodes[u].slots;
        for (const Link& l : tree.nodes[u].also) { if (l.share.All() && tree.IsProperty(l.parent)) { ss.insert(ss.end(), tree.nodes[l.parent].slots.begin(), tree.nodes[l.parent].slots.end()); } }  //and the properties it has (PROPERTIES)
        //for (const Slot& sl : tree.nodes[u].slots) {
        for (const Slot& sl : ss) {
          if (!sl.val || !sl.share.All() || !sl.sure.Believed()) { continue; }
          if (std::ranges::any_of(tree.SlotEntries(e.Kind(), sl.key), [&](const SlotEntry& o) { return o.val == sl.val; })) { continue; }  //its kind says already
          uint32_t claim = ClaimOf(sl.key, sl.val, MkTag("_"));
          if (!claim) { continue; }
          Reason r;
          r.rule = SharedDoes(claim, NodeWord(e.Kind()), {lk, lk});  //as likely as its kind is one: most finches fly
          r.premises = {is};
          r.sure = sl.sure;
          r.share = {lk, lk};
          Derive(Present(DoneBy(claim, Ref(id))), r, false);
        }
      }
    }
  }
  void InferClasses() {
    for (int id = FIRST_THING; id < ents.size(); id++) {  //one of a kind is in the classes its kind is: the wolf is carnivorous
      const Entity& e = ents[id];
      if (!e.Kind() || e.plural || !e.Members().empty() || e.pron || DenyOf(id)) { continue; }  //a fake knife doesn't cut (PROBLEM: an alleged thief probably steals; a fake one has its form: parts)
      uint32_t is = Present(MkApp(W(CORE(being)), {Ref(id), AKind(e.Kind())}));
      std::vector<uint32_t> seen;
      for (uint32_t a : tree.Lineage(e.Kind())) {
        for (const Link& l : tree.nodes[a].also) {
          //uint32_t y = AdjClass(l.parent);
          uint32_t y = !tree.IsProperty(l.parent) && MembersHave(l.parent) ? l.parent : 0;  //carnivorous, fake; not big (as its kind's kind goes: MEASURES)
          if (!y || IsIn(y, seen)) { continue; }
          seen.push_back(y);  //the nearest kind's says it (a penguin isn't, though birds are)
          if (!l.sure.Believed() || (l.share.lo < TypeTree::DEFAULT_LO && !l.share.None())) { continue; }  //some wolves are: says nothing of this one
          uint32_t aw = NodeWord(a), yw = NodeWord(y);
          /*uint32_t claim = MkApp(W(CORE(being)), {MkSym(syms.Get("_")), yw});
          Reason r;
          r.rule = l.share.None() ? Denied(SharedDoes(claim, aw, {0.01f, 0.99f})) : SharedDoes(claim, aw, l.share);
          r.premises = {is};
          r.sure = l.sure;
          r.share = l.share.None() ? ALL : l.share;
          r.against = l.share.None();
          Derive(Present(MkApp(W(CORE(being)), {Ref(id), yw})), r, false);*/
          Feature f = FeatureOf(y);  //the quality it names: being(_, carnivorous) (FEATURES)
          DeriveFeature(id, is, ClaimOf(f.key, f.val, MkTag("_")), aw, l.share, l.sure);
          (void)yw;
        }
      }
    }
  }
  void InferPartial() {
    for (int i = 0; i < facts.size(); i++) {  //a dog is a tool, and it's used for guarding houses: some dogs are
      uint32_t some = Partial(facts[i]);
      if (!some) { continue; }
      auto st = Parts(Arg(some, 1));
      uint32_t k = NodeOf(st.kind), y = NodeOf(st.cls);
      if (Defines(k, y) <= 0) { continue; }
      Reason r;  //what meets the definition: the needed slots' values, as told
      r.support = false;
      for (const Fact& f : facts) {
        if (!f.generic || !f.sure.Believed() || !HeadIs(f.term, "PRESENT") || Arity(f.term) != 1) { continue; }
        Statement ps = Parts(Arg(f.term, 1));
        if (ps.key && ps.val && NodeOf(ps.kind) == k && Needs(y, ps.key)) { r.premises.push_back(f.term); }
      }
      Derive(some, r, true);
    }
  }
  void InferRules() {
    for (int round = 0; round < RULE_ROUNDS; round++) {  //rules, to a fixed point: conclusions are premises too
      attention.Poll();  //Interrupt.h
      size_t before = facts.size();
      int reasons = 0;
      for (const Fact& f : facts) { reasons += f.why.size(); }
      for (auto [rule, sure] : Rules()) { Apply(rule, sure); }
      for (Fact& f : facts) { Weigh(f); }
      int after = 0;
      for (const Fact& f : facts) { after += f.why.size(); }
      if (facts.size() == before && after == reasons) { break; }
    }
  }

  //The slot keys kind k has values for, own or inherited
  static std::vector<uint32_t> SlotKeys(uint32_t k) {
    std::vector<uint32_t> out;
    for (uint32_t a : tree.Lineage(k)) {
      for (const Slot& sl : tree.nodes[a].slots) { if (sl.val && !IsIn(sl.key, out)) { out.push_back(sl.key); } }
      for (const Link& l : tree.nodes[a].also) {  //and what the properties it links to are, however many of it (most foxes bark: FEATURES)
        if (!tree.IsProperty(l.parent)) { continue; }
        for (const Slot& sl : tree.nodes[l.parent].slots) { if (sl.val && !IsIn(sl.key, out)) { out.push_back(sl.key); } }
      }
    }
    return out;
  }

  /* A slot value said of sub, as a clause: behavior barking(_) => barking(sub); part PLURAL(wing) => having(sub,
     PLURAL(wing)) (the key's via verb). 0 if it isn't said of one with a verb (purpose: a hammer is for ...) */
  static uint32_t ClaimOf(uint32_t key, uint32_t val, uint32_t sub) {
    if (key == CORE(behavior)) { return DoneBy(val, sub); }
    if (key == CORE(quality)) { return MkApp(W(CORE(being)), {sub, val}); }  //wolves are carnivorous: this wolf is
    const Prop* via = tree.PropOf(key, "via");
    if (!via || via->words.empty() || tree.PropOf(key, "marker")) { return 0; }
    return MkApp(Word(via->words[0], "action"), {sub, val});
  }

  //Does kind y (or a kind above it) need slot key filled (tool: purpose!)?
  static bool Needs(uint32_t y, uint32_t key) {
    for (uint32_t a : tree.Lineage(y)) { for (const Slot& sl : tree.nodes[a].slots) { if (sl.key == key && sl.need && !sl.val) { return true; } } }
    return false;
  }

  /* How strongly a generic claim "k are y" is proven: k fills every slot y needs (declared on y or above) with a
     believed value, as sure as the least sure of them. 0 if y needs nothing (nothing to prove it by) or k lacks one.
     That shows some k are y (there are dogs used for guarding houses). All of them, only when k isn't already some
     other kind of thing: a blorp used for cutting wood is a tool; a dog, an animal, is one only sometimes */
  static float Proof(uint32_t t) {
    Term x = T(t);
    if (!HeadIs(t, "PRESENT") || x.args.size() != 2) { return 0; }
    Statement st = Parts(x.args[1]);
    uint32_t k = st.kind ? NodeOf(st.kind) : 0, y = st.cls && !st.key ? NodeOf(st.cls) : 0;
    if (!k || !y || !IsNoun(y) || st.share.None()) { return 0; }
    if (st.share.All() && Elsewhere(k, y)) { return 0; }
    return Defines(k, y);
  }

  //Is k a kind of thing that y isn't over (a dog, an animal, as a tool)? Not new, not a refinement, not one already
  static bool Elsewhere(uint32_t k, uint32_t y) { return !tree.Is(k, y) && !tree.IsAnc(y, k) && !tree.IsAnc(y, tree.nodes[k].parent); }

  //How well k meets y's definition: the least sure of the believed values it has for every slot y needs, 0 if none
  static float Defines(uint32_t k, uint32_t y) {
    float p = 1;
    bool any = false;
    for (uint32_t a = y; a; a = tree.nodes[a].parent) {
      for (const Slot& sl : tree.nodes[a].slots) {
        if (!sl.need || sl.val) { continue; }
        any = true;
        float best = 0;
        for (uint32_t c : tree.Lineage(k)) {
          for (const Slot& v : tree.nodes[c].slots) { if (v.key == sl.key && v.val && v.sure.Believed()) { best = std::max(best, v.sure.lo); } }
          if (best) { break; }
        }
        p = std::min(p, best);
      }
    }
    return any ? p : 0;
  }

  /* A source said f (or, against, its opposite). Said after being asked about its own contradiction (the dog ran,
     the dog didn't run; Did the dog run? Yes, the dog ran): its answer replaces what it said before */
  void Evidence(Fact& f, uint32_t source, bool against) {
    if (f.ask) { std::erase_if(f.just, [&](const Just& j) { return j.source == source && j.against != against; }); }
    for (Just& j : f.just) { if (j.source == source && j.against == against) { j.times++; j.likely = std::max(j.likely, hedge); return; } }
    f.just.push_back({source, against, 1, hedge});
  }

  /* After each statement: every belief weighed again (a purpose told now can prove an older claim), generic ones
     merged into the dictionary or kept up to date there, proofs settling disagreements, and what's left to ask */
  void Review() {
    for (int pass = 0; pass < 2; pass++) {  //twice: what one merge teaches can prove another
      for (Fact& f : facts) { Weigh(f); }
      Infer();
      for (Fact& f : facts) { Weigh(f); }
      for (Fact& f : facts) {
        if (!f.generic || f.given || (!f.Heard() && f.proof <= 0)) { continue; }  //a conclusion isn't taught: its reasons are
        if (IsRule(f.term)) {
          if (f.sure.Believed()) { TeachRule(f.term, f.sure); f.taught = true; }
          continue;
        }
        bool denied = f.sure.hi <= 1 - MERGE_AT;  //believed false: no penguin flies
        Sure as = denied ? Sure{1 - f.sure.hi, 1 - f.sure.lo} : f.sure;
        byref = f.Heard() && std::ranges::all_of(f.just, [&](const Just& j) { return ents[j.source].reference; });
        if (!f.taught && (f.sure.lo >= MERGE_AT || denied)) {  //supported enough: into the dictionary
          Teach(f.term, as, denied);
          f.taught = true;
          f.term = Learned(f.term);  //a(hammer*) => a(hammer): the word is known now
        } else if (f.taught && !f.known) {  //learned before: the dictionary keeps up with the evidence
          Teach(f.term, as, denied);
        }
      }
    }
    byref = false;
    Revise();
    Infer();  //the rules as revised
    for (int pass = 0; pass < 2; pass++) { for (Fact& f : facts) { Weigh(f); } }  //twice: conclusions resting on conclusions
    bool lost = false;
    for (Fact& f : facts) {  //a proof refuted after all: those who denied it get their trust back
      if (f.proof > 0 || !f.settled) { continue; }
      f.settled = false;
      lost = true;
      for (const Just& j : f.just) {
        if (!j.against || j.source == SELF) { continue; }
        Sure& tr = ents[j.source].trust;
        tr = {std::min(1.f, tr.lo / TRUST_LOSS), std::min(1.f, tr.hi / TRUST_LOSS)};
      }
    }
    for (Fact& f : facts) {  //proven: those who denied it without refuting it lose some trust, once
      if (f.proof <= 0 || f.settled) { continue; }
      bool denied = false;
      for (const Just& j : f.just) { denied |= j.against; }
      if (!denied) { continue; }
      f.settled = lost = true;
      for (const Just& j : f.just) {
        if (!j.against || j.source == SELF) { continue; }
        Sure& tr = ents[j.source].trust;
        tr = {tr.lo * TRUST_LOSS, tr.hi * TRUST_LOSS};
      }
    }
    if (lost) { for (Fact& f : facts) { Weigh(f); } }
    for (Fact& f : facts) { f.ask = f.conflict > CONFLICT_ASK && f.proof <= 0 && !f.sure.Believed() && !f.sure.Doubted(); }
    for (Fact& f : facts) {  //a dog is a tool? Some are: settled as far as it goes
      uint32_t some = Partial(f);
      if (!some) { continue; }
      auto st = Parts(Arg(some, 1));
      if (SureOf(some).Believed() || SomeKnown(NodeOf(st.kind), NodeOf(st.cls))) { f.ask = false; }
    }
  }

  /* What a thought with meaning t rests on (its grounds), as fact terms: the facts it says or asks about, the
     premises of those that are conclusions (their reasons), the act an explanation in it is of. A thought whose
     grounds turn out misread is dropped (TAI.h CORRECTIONS: Unthink); one that only mentions them isn't */
  std::vector<uint32_t> Grounds(uint32_t t) {
    std::set<uint32_t> cs, out;  //the clauses in t, untensed
    std::function<void(uint32_t)> walk = [&](uint32_t u) {
      if (!u) { return; }
      Term x = T(u);
      if (IsClause(u)) { cs.insert(Untensed0(u)); }
      if (x.k == TK::App) { for (int i = 1; i < x.args.size(); i++) { walk(x.args[i]); } }
    };
    walk(t);
    std::vector<bool> said(ents.size(), true);
    for (const Fact& f : facts) {
      if (!cs.contains(Untensed0(f.term)) && !cs.contains(Untensed0(Speakable(f.term, said)))) { continue; }  //as stored, or as said (the man)
      out.insert(f.term);
      for (const Reason& r : f.why) { out.insert(r.premises.begin(), r.premises.end()); }
    }
    for (const Hyp& h : hyps) { if (cs.contains(Untensed0(h.claim)) || (h.aim && cs.contains(Untensed0(h.aim)))) { out.insert(h.act); } }
    return {out.begin(), out.end()};
  }

  /* An exception revises the rule. Birds fly, but a penguin is a bird and no penguin flies: not all birds fly. How
     many do is estimated by counting (Estimate): the kinds under bird that do it and that don't, with what was told
     counting for more kinds the less we know of. The estimate is the slot's share; what was told stays its told
     share (Tree.h Slot), so each review starts again from what was said. One individual (Tweety, a bird, doesn't fly)
     only breaks an absolute rule: all becomes almost all, none becomes few; it doesn't count as a kind. What's left
     is a default: one of them probably flies, unless it's an exception itself (Tree.h SlotEntries) */
  struct Tally { float follow = 0, except = 0, off = 0; int kinds = 0; bool brokeAll = false, brokeNone = false; };
  void Revise() {
    Compact();
    for (int n = 1; n < tree.nodes.size(); n++) {
      if (!tree.nodes[n].live) { continue; }
      for (Slot& sl : tree.nodes[n].slots) {
        if (tree.IsProperty(n)) { break; }  //a property is the feature it holds: the kinds linked to it are estimated, not it (FEATURES)
        if (sl.val && (sl.told.lo >= TypeTree::DEFAULT_LO || sl.told.None())) { sl.share = Estimate(n, sl.key, sl.val, sl.told); }
      }
      for (Link& l : tree.nodes[n].also) {  //birds are carnivorous, a penguin isn't: almost all are
        //if (AdjClass(l.parent) && l.told.lo >= 0 && (l.told.lo >= TypeTree::DEFAULT_LO || l.told.None())) { l.share = Estimated(CountLink(n, l.parent, l.told, true, 0), l.told); }
        if (l.told.lo < 0 && tree.IsProperty(l.parent)) { l.told = l.share; }  //made so (ABSTRACTION: songbirds fly): as told
        if (!FeatureClass(l.parent) || l.told.lo < 0 || !(l.told.lo >= TypeTree::DEFAULT_LO || l.told.None())) { continue; }  //songbirds fly, kiwis don't: almost all do (FEATURES)
        if (Relative(l.parent)) { continue; }  //dogs are big (as animals go), chihuahuas small (as dogs go): no exception, each against its own
        Feature f = FeatureOf(l.parent);
        if (f.key) { l.share = Estimate(n, f.key, f.val, l.told); }
      }
    }
  }

  /* As Count, for a class kinds link to (an absolute adjective: carnivorous): the kinds under n that have their own
     link to y (followers and exceptions) or kinds under them that do; individuals told to be y or not.
     (Was Revise's for adjective classes; Count does every feature now, a link to its class counting as a value: FEATURES) */
  Tally CountLink(uint32_t n, uint32_t y, Share told, bool indiv, int depth) const {
    Tally c;
    if (depth > 16) { return c; }
    for (uint32_t ch : tree.nodes[n].kids) {
      if (!tree.nodes[ch].live || !IsNoun(ch)) { continue; }
      Share est = told;
      bool known = false;
      if (const Link* l = tree.LinkTo(ch, y); l && l->sure.Believed()) {
        Share t = l->Told();
        est = t.lo >= TypeTree::DEFAULT_LO || t.None() ? Estimated(CountLink(ch, y, t, false, depth + 1), t) : t;
        known = true;
      } else if (Tally sub = CountLink(ch, y, told, false, depth + 1); sub.kinds) {
        est = Estimated(sub, told);
        known = true;
      }
      if (!known) { continue; }
      c.follow += est.Mid();
      c.except += 1 - est.Mid();
      c.off += std::abs(est.Mid() - told.Mid());
      c.kinds++;
    }
    if (!indiv) { return c; }
    for (const Fact& f : facts) {  //Rex (a dog) is not carnivorous: as told
      if (f.generic || !f.Heard() || !HeadIs(f.term, "PRESENT") || Arity(f.term) != 1 || (!f.told.Believed() && !f.told.Doubted())) { continue; }
      uint32_t cl = Arg(f.term, 1);
      if ((NodeOf(Head(cl))) != CORE(being) || Arity(cl) != 2 || NodeOf(Arg(cl, 2)) != y) { continue; }
      uint32_t id = RefId(Arg(cl, 1));
      if (!id || id >= ents.size() || !ents[id].Kind() || !tree.Is(ents[id].Kind(), n)) { continue; }
      if (f.told.Believed()) { c.brokeNone = true; } else { c.brokeAll = true; }
    }
    return c;
  }
  //The link from k or the nearest kind it is to class y (its own first: a penguin isn't carnivorous, birds are), and where
  static const Link* ClassLink(uint32_t k, uint32_t y, uint32_t* from = nullptr) {
    for (uint32_t a : tree.Lineage(k)) {
      if (const Link* l = tree.LinkTo(a, y); l && l->sure.Believed()) { if (from) { *from = a; } return l; }
    }
    return nullptr;
  }

  /* How many of kind n have value val: told says how many it was said to be (said of n, or a default it inherits).
     Each kind directly under n counts as one: what its own value says (none 0, all 1, some its middle), else what its
     kinds say, else the default (a kind not known to be an exception follows the rule: it starts at all). What was
     told counts as prior kinds at its middle, as many as PRIOR_KINDS^2 / (PRIOR_KINDS + kinds counted): 10 when none
     are known (one penguin is no reason to think no bird flies: the speaker knew of more birds), fewer as more are
     known, until what we know outweighs what we were told (90 kinds: 1).
       birds fly; a penguin doesn't                      P = 100/11 = 9.1    9.1 / 10.1 = 0.90: almost all
       ... and an ostrich, an emu, a kiwi don't          P = 100/14 = 7.1    7.1 / 11.1 = 0.64: most
     The range is about two standard deviations of a Beta with those counts, below all once one doesn't, above none
     once one does. With no kind different from what was told, it's as told. Individuals (Tweety) don't count; they
     break an absolute rule (indiv: whether to look at them; not when n is counted as a kind for a kind above it) */
  static constexpr float PRIOR_KINDS = 10;
  Tally Count(uint32_t n, uint32_t key, uint32_t val, Share told, bool indiv, int depth) const {
    Tally c;
    if (depth > 16) { return c; }
    std::vector<uint32_t> subs = tree.nodes[n].kids;
    for (int m = 1; m < tree.nodes.size(); m++) {  //and kinds under it by another parent (all knives are weapons)
      if (!tree.nodes[m].live) { continue; }
      for (const Link& l : tree.nodes[m].also) { if (l.parent == n && l.IsKind()) { subs.push_back(m); } }
    }
    const Slot* rule = nullptr;  //n's own rule, with its knowledge bits
    for (const Slot& sl : tree.nodes[n].slots) { if (sl.key == key && sl.val == val) { rule = &sl; } }
    uint32_t cls = ClassFor(key, val);  //a link to the feature's class says as much as a value (FEATURES)
    for (uint32_t ch : subs) {
      if (!tree.nodes[ch].live || !IsNoun(ch)) { continue; }
      /* Only kinds known about count: one known to follow (a bit on the rule), an exception (a value of its own),
         or one with kinds of its own known about. The rest are assumed to follow and say nothing */
      bool known = rule && tree.KnownKid(n, *rule, ch);
      Share est = told;
      if (!known) {
        Tally sub = Count(ch, key, val, told, false, depth + 1);
        if (sub.kinds) { est = Estimate(ch, key, val, told, false, depth + 1); known = true; }
      }
      for (const Slot& sl : tree.nodes[ch].slots) {
        if (sl.key != key || sl.val != val || !sl.sure.Believed()) { continue; }
        bool r = sl.told.lo >= TypeTree::DEFAULT_LO || sl.told.None();
        est = r ? Estimate(ch, key, val, sl.told, false, depth + 1) : sl.told;
        known = true;
      }
      if (const Link* l = cls ? tree.LinkTo(ch, cls) : nullptr; l && l->sure.Believed()) {  //kiwis do not fly, wolves are carnivorous
        Share t = l->Told();
        est = t.lo >= TypeTree::DEFAULT_LO || t.None() ? Estimate(ch, key, val, t, false, depth + 1) : t;
        known = true;
      }
      if (!known) { continue; }
      c.follow += est.Mid();
      c.except += 1 - est.Mid();
      c.off += std::abs(est.Mid() - told.Mid());
      c.kinds++;
    }
    if (!indiv) { return c; }
    for (const Fact& f : facts) {  //Tweety (a bird) does not fly; Pingu (a penguin) flies: as told, not as concluded
      if (f.generic || !f.Heard() || !HeadIs(f.term, "PRESENT") || Arity(f.term) != 1 || (!f.told.Believed() && !f.told.Doubted())) { continue; }
      uint32_t cl = Arg(f.term, 1);
      uint32_t id = IsApp(cl) && Arity(cl) >= 1 && (IsVerb(Head(cl)) || NodeOf(Head(cl)) == CORE(being)) ? RefId(Arg(cl, 1)) : 0;
      //if (!id || id >= ents.size() || !ents[id].kind || !tree.Is(ents[id].kind, n) || DoneBy(cl, MkSym(syms.Get("_"))) != val) { continue; }
      bool is = DoneBy(cl, MkTag("_")) == val ||  //Rex is not carnivorous: a quality as told (FEATURES)
                (key == CORE(quality) && NodeOf(Head(cl)) == CORE(being) && Arity(cl) == 2 && NodeOf(Arg(cl, 2)) == NodeOf(val));
      if (!id || id >= ents.size() || !ents[id].Kind() || !tree.Is(ents[id].Kind(), n) || !is) { continue; }
      if (f.told.Believed()) { c.brokeNone = true; } else { c.brokeAll = true; }
    }
    return c;
  }
  Share Estimate(uint32_t n, uint32_t key, uint32_t val, Share told, bool indiv = true, int depth = 0) const {
    return Estimated(Count(n, key, val, told, indiv, depth), told);
  }
  //What a count of kinds (and individuals) makes of a share told
  static Share Estimated(const Tally& c, Share told) {
    Share out = told;
    if (c.off > 0.001f) {  //kinds that differ from what was told
      float prior = PRIOR_KINDS * PRIOR_KINDS / (PRIOR_KINDS + c.kinds);
      float pf = prior * told.Mid() + c.follow, pe = prior * (1 - told.Mid()) + c.except;
      float tot = pf + pe, typ = pf / tot;
      float sd = std::sqrt(typ * (1 - typ) / (tot + 1));
      out = {std::max(0.f, typ - 2 * sd), std::min(1.f, typ + 2 * sd)};
      if (c.except > 0.001f) { out.hi = std::min(out.hi, 1 - 0.5f / tot); }  //one doesn't: not all
      if (c.follow > 0.001f) { out.lo = std::max(out.lo, 0.5f / tot); }      //one does: not none
    }
    Share w;
    if (out.All() && c.brokeAll) { out = ShareOf(W(CORE(almost_all)), w) ? w : Share{0.8f, 0.99f}; }  //Tweety doesn't fly
    if (out.None() && c.brokeNone) { out = ShareOf(W(CORE(few)), w) ? w : Share{0.001f, 0.3f}; }    //Pingu flies
    return out;
  }

  //What kind n's value val is estimated to hold for, if it was said of n (0..0 share and false if not)
  static bool EstimateOf(uint32_t n, uint32_t key, uint32_t val, Share& out) {
    for (const Slot& sl : tree.nodes[n].slots) { if (sl.key == key && sl.val == val) { out = sl.share; return true; } }
    return false;
  }

  //f's claim about all of a kind that's another kind of thing (a dog is a tool) as about some (some dogs are tools); 0 if not
  static uint32_t Partial(const Fact& f) {
    if (!f.generic || !HeadIs(f.term, "PRESENT") || Arity(f.term) != 1) { return 0; }
    Statement st = Parts(Arg(f.term, 1));
    uint32_t k = st.kind ? NodeOf(st.kind) : 0, y = st.cls && !st.key ? NodeOf(st.cls) : 0;
    if (!k || !y || !st.share.All() || !IsNoun(y) || !Elsewhere(k, y)) { return 0; }
    Share sh;
    ShareOf(W(CORE(some)), sh);
    return SharedClaim(st.kind, st.cls, sh);
  }

  //Does the dictionary have that some k are y (all are, or a link, believed, not none)?
  static bool SomeKnown(uint32_t k, uint32_t y) {
    const Link* l = k && y ? tree.LinkTo(k, y) : nullptr;
    return (k && y && tree.Is(k, y)) || (l && !l->share.None() && l->sure.Believed());
  }

  /* What the dictionary already says about a generic statement, as support (for, against), and whether it clashes:
       a dog is an animal      for: as sure as dog is under animal (given: 1)
       a dog is a tool         against, DISJOINT_W as strong: a dog is an animal, and the tree has one parent per
                               kind, so other branches are inferred not to hold. A clash: a doubt to ask about
       a hammer is for hitting nails   for: as sure as that slot value */
  static constexpr float DISJOINT_W = 0.7f;
  struct Prior { float sup = 0, opp = 0; bool clash = false; uint32_t kind = 0, cls = 0; };
  //A kind placed by its definition alone, told to be something else too, clashes only with what's known to be none of its kind (Outside)
  //byref: said by a reference work; a kind it placed itself isn't evidence against what it says of the kind
  //(it put brother under kinsman and says a brother is a male: both, not a clash)
  static Prior Known(uint32_t t, bool byref = false) {
    Prior p;
    Term x = T(t);
    if (!HeadIs(t, "PRESENT") || x.args.size() != 2) { return p; }
    Statement st = Parts(x.args[1]);
    uint32_t k = st.kind ? NodeOf(st.kind) : 0;
    if (!k || !IsNoun(k)) { return p; }
    //if (uint32_t y = st.cls && !st.key ? AdjClass(NodeOf(st.cls)) : 0) {  //wolves are carnivorous: never a clash (classes overlap)
    if (uint32_t y = StatedClass(st)) {  //wolves are carnivorous: never a clash (classes overlap)
      //only k's own link: one inherited is a default, not evidence (birds are wet; a penguin isn't overrides it)
      const Link* l = tree.LinkTo(k, y);
      if (false) {}
      else if (l && !l->share.None() && (!st.share.All() || l->share.All())) { p.sup = l->sure.lo; }
      else if (l && l->share.None()) { p.opp = l->sure.lo; }
      return p;
    }
    if (st.one) {  //dogs are a species: no clash with what each dog is
      const uint32_t y = NodeOf(st.cls);
      if (const Link* l = y ? tree.LinkTo(k, y) : nullptr; l && l->one) { (l->share.None() ? p.opp : p.sup) = l->sure.lo; }
      return p;
    }
    if (uint32_t y = st.cls ? NodeOf(st.cls) : 0; y && IsNoun(y)) {
      const Link* l = tree.LinkTo(k, y);
      if (tree.Is(k, y)) { p.sup = Chain(k, y).lo; }  //all are: so some are too
      else if (!st.share.All()) {  //some dogs are tools: nothing against it; for it if the dictionary has it
        if (l && !l->share.None()) { p.sup = l->sure.lo; }
        if (l && l->share.None()) { p.opp = l->sure.lo; }
      }
      else if (!tree.IsAnc(y, k) && !tree.IsAnc(y, tree.nodes[k].parent) && !(tree.nodes[k].props.contains("from") && (byref || !tree.Outside(k, y)))) {  //not a refinement (a thing => a tool)
        p.opp = DISJOINT_W * tree.nodes[k].sure.lo;  //PROBLEM: some dogs are tools, told, still counts against all
        p.clash = true;
        p.kind = k;
        p.cls = y;
      }
    }
    /* A slot value counts when k has it itself, as many as the claim says (some dogs bite: some or all do) or none.
       One inherited is a default, not evidence about k: birds fly, and a penguin doesn't, overrides it */
    if (st.key && st.val) {
      for (const SlotEntry& sl : tree.SlotEntries(k, st.key)) {  //its own, or a rule it's known to follow (a bit)
        if (sl.val != st.val || !sl.known) { continue; }
        if (sl.share.None()) { p.opp = sl.sure.lo; }
        else if (st.share.All() ? sl.share.All() : sl.share.lo > 0) { p.sup = Together(p.sup, sl.sure.lo); }
      }
    }
    return p;
  }

  //A fact said by the current speaker: new, or evidence for one already known. A generic one may teach the tree
  uint32_t Add(uint32_t t, bool generic) {
    bool neg = false;
    uint32_t r = Positive(t, neg);
    r = generic ? Learned(r) : Resolve(r);
    if (!generic && retold >= 0 && line == retold && !ents[speaker].reference) { r = Retold(r); }  //a story told again: its referents the first telling's (LIFE)
    clashing = false;
    if (!generic && !ents[speaker].reference && !neg) { Parted(r); }  //gave it away: had it (HOLDING)
    if (!generic && !ents[speaker].reference) { Supersede(r, neg); }  //awake now: it was asleep (CHANGING)
    Fact* f = nullptr;
    for (Fact& o : facts) { if (o.term == r) { f = &o; } }
    if (f && !generic && !neg && f->Heard() && !ents[speaker].reference && Happens(r) && lastTold && lastTold != r && !(retold >= 0 && f->line == retold)) { f = nullptr; }  //we dressed (again, after something else): it happened again (PAIRS); a story told again didn't
    if (!generic && !ents[speaker].reference) { lastTold = r; }
    if (!generic && !neg && !onlying) { Unonly(r); }  //the cat ran too: no longer only the dog (ONLY)
    if (f && !generic && !f->Heard() && !f->when && !ents[speaker].reference) { f->when = ++clock; Place(*f); }  //worked out before, told only now: it takes its place then
    if (f) { Rehearse(*f); f->mark = std::max(f->mark, std::min(1.0f, f->mark + 0.25f)); }  //said again: remembered better (FORGETTING), and marked (KEEPING)
    if (!f) {
      facts.push_back({r, generic});
      f = &facts.back();
      Memorize(*f);
      if (!generic && !ents[speaker].reference) { f->when = ++clock; }  //next on the timeline (not a definition read)
      if (!generic && retold >= 0 && line == retold && lastMatch) { f->when = lastMatch; }  //a detail of a story told again: after what it followed (LIFE)
      if (!generic) { Place(*f); }
      if (!generic && !neg && !ents[speaker].reference) { Occur(facts.size() - 1); f = &facts.back(); }  //a happening is one of its doing (EVENTS)
      if (generic) {  //what the dictionary already says counts: told what it knows, or something it doesn't fit
        Prior p = Known(r, ents[speaker].reference);
        f->given = p.sup >= 1;  //as entered: proof
        f->known = f->given ? 0 : p.sup;
        f->unknown = p.opp;
        f->taught = p.sup > 0;  //nothing to teach: it's known
        if (p.clash && !neg && !IsIn(std::pair{p.kind, p.cls}, doubts)) { doubts.push_back({p.kind, p.cls}); }  //a pistol is not a dog: as the dictionary has it
      }
    }
    float surprise = 0, expected = 0;  //what it expected (EMOTIONS): a conclusion it had drawn, now told so or otherwise
    if (!generic && !f->Heard() && !ents[speaker].reference) {
      if (neg) { surprise = f->sure.lo; expected = 1 - f->sure.hi; }
      else { surprise = 1 - f->sure.hi; expected = f->sure.lo; }
    }
    Evidence(*f, speaker, neg);
    if (clashing) { Evidence(*f, speaker, !neg); }  //asleep, awake: neither is known, it's asked
    size_t i = f - facts.data();
    Review();
    //if (!generic && !ents[speaker].reference && facts[i].Heard()) { Feel(facts[i], surprise, expected); }
    if (!generic && !ents[speaker].reference && (facts[i].Heard() || asThem)) { if (facts[i].just.size() == 1 && facts[i].just[0].times == 1) { facts[i].odd = Odd(facts[i]); } i = Feel(facts[i], surprise, expected); }  //what they hold is as told them (ThinkAs): why, what follows
    if (i >= facts.size()) { return r; }
    if (!generic && !ents[speaker].reference && facts[i].Heard()) { Surprised(facts[i]); }  //against what someone there held (WORLDS)
    if (!generic && TitleOf(facts[i].term)) { facts[i].implied = true; }  //a story called the three little pigs: said with it, not recounted (LIFE)
    if (!generic && facts[i].sure.Believed()) {  //Tweety is a bird: its kind is known now, and what follows from it
      Learn(r);
      Review();
    }
    return r;
  }

  //How sure the mind is of a fact (in positive form, with referents put in). 0..1 if it was never told
  Sure SureOf(uint32_t term) const {
    for (const Fact& f : facts) { if (f.term == term) { return f.sure; } }
    return {};
  }
  //As SureOf, or else a fact about one that fits: does Tweety have wings? Tweety has wings (@4)
  Sure SureLike(uint32_t pat) const {
    if (const Fact* f = Like(pat)) { return f->sure; }
    return {};
  }
  const Fact* Like(uint32_t pat) const {
    for (const Fact& f : facts) { if (f.term == pat) { return &f; } }
    if (Ahead(pat) == 1) { for (const Fact& f : facts) { if (Ahead(f.term) == 1 && Will(f.term) == Will(pat)) { return &f; } } }  //going to: will
    for (const Fact& f : facts) {
      std::map<uint32_t, uint32_t> b;
      if (!f.generic && f.Heard() && Unify(pat, f.term, b)) { return &f; }
    }
    for (const Fact& f : facts) {  //has John a book? Mary gave him one
      std::map<uint32_t, uint32_t> b;
      if (!f.generic && !f.Heard() && f.sure.Believed() && Holding(f.term) && Unify(pat, f.term, b)) { return &f; }
    }
    return nullptr;
  }
  Sure TrustOf(uint32_t id) const { return id < ents.size() ? ents[id].trust : Sure{}; }

  /******************** HOW MANY ***********************/
  /* Occasional truth: how many of a kind a claim holds for (Belief.h SHARE), from the words that say it (their share
     property). Every way of saying one is the same fact, in one normal form:
       some dogs are tools, a dog is sometimes a tool,         PRESENT(being(some(PLURAL(dog)), PLURAL(tool)))
       sometimes a dog is a tool, a dog can be a tool,
       people use dogs as tools, there are dogs that are tools
       no dog is a tool, a dog is never a tool                 the same, negated
       all dogs are animals, every dog is an animal            PRESENT(being(a(dog), a(animal)))  (a plain generic)
       most dogs are pets, a dog is usually a pet              PRESENT(being(most(PLURAL(dog)), PLURAL(pet)))
     Merged into the dictionary, all is IS-A (the primary parent, or another: Tree.h LINKS); some is a link that
     isn't inherited (dog +tool%0.01..0.99). What kinds do is quantified the same way (some dogs bite, a dog
     usually barks => most dogs bark, a dog never flies => no dogs fly): a behavior slot value with that share.
     PROBLEM: can is ability more than occasion (a dog can swim: all dogs are able to) */
  //The share word w says (some: 0.01..0.99), false if it says none
  static bool ShareOf(uint32_t w, Share& out) {
    uint32_t n = NodeOf(w);
    const Prop* p = n ? tree.PropOf(n, "share") : nullptr;
    if (!p || !p->range) { return false; }
    out = {(float)p->lo, (float)p->hi};
    return true;
  }

  //The determiner that says share best (some, most, many, few), for the normal form
  static uint32_t ShareWord(Share sh) {
    uint32_t best = W(CORE(some));
    float d = 9;
    std::vector<uint32_t> all{CORE(determiner)};
    for (int i = 0; i < all.size(); i++) { for (uint32_t c : tree.nodes[all[i]].kids) { all.push_back(c); } }
    for (uint32_t n : all) {
      const Prop* p = tree.PropOf(n, "share");
      if (!p || !p->range || p->hi <= 0 || p->lo >= 1 || !tree.nodes[n].name) { continue; }
      float e = std::abs(p->lo - sh.lo) + std::abs(p->hi - sh.hi);
      if (e < d) { d = e; uint32_t s = tree.nodes[n].name; best = SenseWord(s); }
    }
    return best;
  }

  //"k are y" said with share: a(k) is a(y) for all, Q(PLURAL(k)) are PLURAL(y) for some, the negated some for none
  static uint32_t SharedClaim(uint32_t k, uint32_t y, Share sh) {
    uint32_t be = W(CORE(being)), pl = MkTag("PLURAL");
    bool adj = BranchNodeOf(y) == CORE(adjective);  //some dogs are wet: a class an adjective names takes no a or plural
    if (sh.All()) { return Present(MkApp(be, {MkApp(W(CORE(a)), {k}), adj ? y : MkApp(W(CORE(a)), {y})})); }
    uint32_t c = MkApp(be, {MkApp(sh.None() ? W(CORE(some)) : ShareWord(sh), {MkApp(pl, {k})}), adj ? y : MkApp(pl, {y})});
    return sh.None() ? Negated(Present(c)) : Present(c);
  }

  /* t (normal form) as a quantified class claim in its normal form, 0 if it isn't one or says nothing of how many
     (a dog is a tool: already normal) */
  static uint32_t Quantified(uint32_t t) {
    Share sh = ALL;
    bool said = false;  //some word said how many
    uint32_t x = t;
    for (int i = 0; i < 4 && IsApp(x, 1); i++) {  //PRESENT(sometimes(...)), can(...)
      Share w;
      if (HeadIs(x, "PRESENT")) { x = Arg(x, 1); }
      else if (NodeOf(Head(x)) == CORE(can) && NodeOf(Head(Arg(x, 1))) == CORE(not_) && Arity(Arg(x, 1)) == 1) {  //a dog can not fly: none do
        x = Arg(Arg(x, 1), 1);
        uint32_t sub = IsApp(x) && Arity(x) >= 1 ? Arg(x, 1) : 0;
        if (sub && IsApp(sub, 1) && ShareOf(Head(sub), w)) { return 0; }  //most dogs can not: not that none can
        sh = {0, 0};
        said = true;
      }
      else if (ShareOf(Head(x), w)) { sh = w; said = true; x = Arg(x, 1); }
      else { break; }
    }
    if (!IsApp(x)) { return 0; }
    if (IsApp(x, 2) && IsPreposition(NodeOf(Head(x))) && !said && IsApp(Arg(x, 1)) && !HeadIs(Arg(x, 1), "PRESENT")) {  //boats are often made of metal: most boats are
      const uint32_t q = Quantified(Present(Arg(x, 1)));
      return HeadIs(q, "PRESENT") && Arity(q) == 1 ? Present(MkApp(Head(x), {Arg(q, 1), Arg(x, 2)})) : 0;
    }
    std::string h = tree.Name(NodeOf(Head(x)));
    uint32_t k = 0, y = 0;
    if (h == "being" && Arity(x) == 2) {
      uint32_t sub = Arg(x, 1), obj = Arg(x, 2);
      if (IsApp(obj, 2) && Name(Head(obj)) == "that") {  //there are dogs that are tools
        Statement st = HeadIs(Arg(obj, 2), "PRESENT") ? Parts(Arg(Arg(obj, 2), 1)) : Statement{};
        if (!st.cls || st.key) { return 0; }
        k = st.kind;
        y = st.cls;
        if (!said) { sh = st.share.All() ? Share{0.01f, 0.99f} : st.share; said = true; }
      } else {
        Share w;
        if (IsApp(sub, 1) && ShareOf(Head(sub), w)) { sh = said ? Share{std::min(sh.lo, w.lo), std::min(sh.hi, w.hi)} : w; said = true; sub = Arg(sub, 1); }
        k = KindWord(sub);
        y = KindWord(obj);
      }
    } else if (h == "using" && Arity(x) == 2) {  //people use dogs as tools: some dogs are
      uint32_t as = Arg(x, 2);
      if (!IsApp(as) || Name(Head(as)) != "as" || Arity(as) != 2) { return 0; }
      k = KindWord(Arg(as, 1));
      y = KindWord(Arg(as, 2));
      if (!said) { ShareOf(W(CORE(some)), sh); said = true; }
    } else if (NodeOf(Head(x)) == CORE(there) && Arity(x) == 1) {
      return Quantified(Present(Arg(x, 1)));
    } else if ((NodeOf(Head(x))) == CORE(existing) && Arity(x) == 1) {  //there are dogs that are tools: some dogs are
      uint32_t r = Arg(x, 1);
      if (!IsApp(r) || Arity(r) != 2 || Name(Head(r)) != "that" || !HeadIs(Arg(r, 2), "PRESENT")) { return 0; }
      uint32_t c = Arg(Arg(r, 2), 1);
      k = KindWord(Arg(r, 1));
      if (!k || !HeadIs(Arg(r, 1), "PLURAL")) { return 0; }
      ShareOf(W(CORE(some)), sh);
      said = true;
      if ((NodeOf(Head(c))) == CORE(being) && Arity(c) == 2) { y = KindWord(Arg(c, 2)); }
      else if (IsVerb(Head(c))) { return SharedDoes(c, k, sh); }
    } else if (IsVerb(Head(x)) && Arity(x) >= 1) {  //some dogs bite, a dog never flies, every car has wheels
      const bool done = Arity(x) >= 2 && Name(Arg(x, 1)) == "_";  //houses are usually built: most houses are
      uint32_t sub = Arg(x, done ? 2 : 1);
      if (!IsApp(sub)) { return 0; }
      Share w;
      if (Arity(sub) == 1 && ShareOf(Head(sub), w)) { sh = said ? Share{std::min(sh.lo, w.lo), std::min(sh.hi, w.hi)} : w; said = true; sub = Arg(sub, 1); if (T(sub).k == TK::Sym && (tree.Flag(NodeOf(sub), "mass") || lex.InRole("plural", Lower(std::string(Name(sub)))))) { return 0; } }  //some people: as it is
      else if (!(Arity(sub) == 1 && Definiteness(Head(sub)) == 'i') && !HeadIs(sub, "PLURAL")) { return 0; }  //the dog: not a kind
      k = KindWord(sub);
      if (!said || !k || IsPronoun(NodeOf(k))) { return 0; }
      return SharedDoes(x, k, sh, done ? 2 : 1);
    }
    if (!said || !k || !y) { return 0; }
    return SharedClaim(k, y, sh);
  }

  //Clause c (its subject the kind k) said with share: a(k) for all, Q(PLURAL(k)) for some, the negated some for none
  //at: where in c the kind is: 1 who does it, 2 what it's done to
  static uint32_t SharedDoes(uint32_t c, uint32_t k, Share sh, int at = 1) {
    uint32_t pl = MkTag("PLURAL");
    uint32_t sub = sh.All() ? MkApp(W(CORE(a)), {k}) : MkApp(sh.None() ? W(CORE(some)) : ShareWord(sh), {MkApp(pl, {k})});
    uint32_t t = 0;
    if (at == 1) { t = Present(DoneBy(c, sub)); }
    else { Term x = T(c); std::vector<uint32_t> as(x.args.begin() + 1, x.args.end()); as[at - 1] = sub; t = Present(MkApp(x.args[0], as)); }
    return sh.None() ? Negated(t) : t;
  }

  /******************** TEACHING ***********************/
  /* Generic statements teach the tree what kinds are and what they're for (Tree.h SLOTS):
       a zorp is a tool                      zorp: a new kind under tool (a known kind moves down: refined)
       a hammer is a tool for hitting nails  hammer under tool, and its purpose is GERUND(hitting(_, PLURAL(nail*)))
       a hammer is for hitting nails         purpose (the slot whose marker is for)
       a hammer is used for hitting nails    purpose (marker for, via using: the passive)
       a knife is made of metal              material (marker of, via making)
       a car has wheels                      part (via having: the verb's object)
     An unknown word (zorp*, or fly**: a known word as a new kind of thing) becomes a new concept. A kind that
     doesn't fit what's known (a dog is a tool) is a doubt, asked about. Some (some dogs are tools) becomes a
     link that isn't inherited (Tree.h LINKS) */
  //t with guessed words that are now kinds in the tree given their sense (hammer* => hammer, fly** => fly@insect)
  //roles: also a known word in a new role (fly**); not when saying back what was read (they dogged me: dog** stays)
  static uint32_t Learned(uint32_t t, bool roles = true) {
    Term x = T(t);
    if (x.k == TK::Sym) {
      std::string w = Name(t);
      if (x.s || !w.ends_with("*") || (!roles && w.ends_with("**"))) { return t; }
      Unstar(w);
      for (uint32_t s : tree.SensesOf(w)) { if (IsNoun(tree.senses[s].node)) { return SenseWord(s); } }
      return t;
    }
    if (x.k != TK::App) { return t; }
    std::vector<uint32_t> a;
    for (int i = 1; i < x.args.size(); i++) { a.push_back(Learned(x.args[i], roles)); }
    return MkApp(Learned(x.args[0], roles), a);
  }

  void Saw(uint32_t kind) {
    if (kind && !IsIn(kind, kinds)) { kinds.push_back(kind); }
  }

  //The word of a kind's term: a(hammer*) => hammer*, PLURAL(car) => car. 0 if it isn't a(X) / X / PLURAL(X)
  static uint32_t KindWord(uint32_t t) {
    while (IsApp(t, 1) && (Definiteness(Head(t)) == 'i' || HeadIs(t, "PLURAL"))) { t = Arg(t, 1); }
    return T(t).k == TK::Sym ? t : 0;
  }

  //The concept a kind's word names; a guessed word becomes a new kind under parent (0: under thing)
  uint32_t Kind(uint32_t w, uint32_t parent, Sure sure) {
    std::string name = Name(w);
    if (!name.ends_with("*")) { return NodeOf(w); }
    Unstar(name);
    for (uint32_t s : tree.SensesOf(name)) { if (IsNoun(tree.senses[s].node)) { return tree.senses[s].node; } }
    std::string err;
    const bool called = HoldsNames(parent);  //Zed, a language: a name of its own (heard first in a sentence, its capital says nothing)
    if (called) { name[0] = std::toupper((unsigned char)name[0]); }
    uint32_t n = tree.Define(name, parent ? parent : CORE(thing), called ? "name" : "thing", err);
    if (!n) { std::cerr << "can't learn " << name << ": " << err << "\n"; return 0; }
    tree.nodes[n].sure = sure;  //learned: as sure as what taught it
    return n;
  }

  /* x is a y: a new kind goes under y; a known one moves down if y is more specific than what it was under.
     One that clashes (a dog is a tool: the dictionary has it under animal) is a doubt: asked about, not moved */
  void Classify(uint32_t x, uint32_t y, Sure sure) {
    if (!x || !y) { return; }
    if (tree.IsAnc(x, y)) {  //known: a learned link follows the evidence (PROBLEM: one doubted enough isn't undone)
      if (tree.nodes[x].parent == y && !tree.nodes[x].sure.Given()) { tree.nodes[x].sure = sure; }
      return;
    }
    std::string err;
    if (tree.IsAnc(y, tree.nodes[x].parent) && !tree.IsAnc(y, x)) {
      if (tree.Move(x, y, err)) { tree.nodes[x].sure = sure; }
      return;
    }
    if (tree.nodes[x].props.contains("from") && (byref || !tree.Outside(x, y))) {  //a definition put it somewhere, and a steak is food: also that
      tree.SetLink(x, y, ALL, sure);
      return;
    }
    if (!IsIn(std::pair{x, y}, doubts)) { doubts.push_back({x, y}); }
  }

  //The slot a statement's preposition / verb fills: marker (for, of) and via (using, making, having) on the key
  static uint32_t SlotFor(const std::string& marker, const std::string& via) {
    for (int n = 1; n < tree.nodes.size(); n++) {
      if (!tree.nodes[n].live) { continue; }
      const Prop* m = tree.nodes[n].props.count("marker") ? &tree.nodes[n].props.at("marker") : nullptr;
      const Prop* v = tree.nodes[n].props.count("via") ? &tree.nodes[n].props.at("via") : nullptr;
      if (!m && !v) { continue; }
      if ((marker.empty() ? !m : m && m->Has(marker)) && (via.empty() ? !marker.empty() : v && v->Has(via))) { return n; }
    }
    return 0;
  }

  /* What a generic statement says, taken apart (the clause under PRESENT):
       a hammer is a tool for hitting nails     kind hammer*, cls tool, key purpose, val GERUND(hitting(...))
       a hammer is used for hitting nails       kind hammer*, key purpose, val ...
       a car has wheels                         kind car, key part, val PLURAL(wheel)
     A question's what stands where it asks (what is a hammer for: val what; what is a hammer: cls what) */
  struct Statement {
    uint32_t kind = 0, cls = 0, key = 0, val = 0;  //kind, cls: words (a(X) taken off); key: slot concept
    Share share = ALL;                              //how many of the kind: some dogs are tools 0.01..0.99
    bool one = false;                               //the kind itself is one of cls (dogs are a species: CLASSES OF KINDS)
  };
  /* ADJECTIVES: three sorts, by where the dictionary has them (Data: adjective > relative / denying):
       absolute (carnivorous, male, wet): names a class, the things it's true of: a kind said to be one links to it
         (wolf +carnivorous), with a share like any link, and its members are too
       relative (big, old, fast: under relative, on a scale): where a thing stands against a kind (a big mouse is a
         small animal): a class a kind links to, as its kind's kind goes, measured where the scale is a property
         (MEASURES; was a value of the kind's quality slot: FEATURES)
       denying (fake, toy: resembling; former: shifted; alleged: doubted): the noun it's on isn't so of the thing.
         Taken at reading: a decoy is a fake duck => a decoy is not a duck; the fake dog stays "the dog", but isn't a
         dog, an animal or anything a dog does (DeniedKind; an alleged thief: not known). Said of a kind, a class
         (decoys are fake; a decoy is a fake duck says it too: FEATURES) */
  //An adjective said of something: big, carnivorous
  static bool Adjective(uint32_t p) { return T(p).k == TK::Sym && BranchNodeOf(p) == CORE(adjective); }
  //Relative: under relative (big: size, relative), said against a kind
  static bool Relative(uint32_t n) {
    //for (uint32_t a = n ? tree.nodes[n].parent : 0; a; a = tree.nodes[a].parent) { if (tree.Flag(a, "single")) { return true; } }
    return n && CORE(relative) && tree.IsAnc(n, CORE(relative));
  }
  /* Denying: the noun it's on isn't so of the thing. 'r' resembling (a fake gun: not a gun, like one), 's' shifted (a
     former president: one at another time), 'd' doubted (an alleged thief: said to be, not known). 0: not denying */
  static char Denying(uint32_t n) {
    for (uint32_t a = n; a; a = tree.nodes[a].parent) {
      std::string w = tree.Name(a);
      if (w == "resembling") { return 'r'; }
      if (w == "shifted") { return 's'; }
      if (w == "claim") { return 'd'; }  //was doubted
    }
    return 0;
  }
  //A referent described by a denying adjective (the fake gun): its kind word names what it isn't (or not now, or not known)
  char DenyOf(uint32_t id) const { return Denying(DenyAdj(id)); }
  //The denying adjective a referent is described by (fake), 0 if none
  uint32_t DenyAdj(uint32_t id) const {
    if (!id || id >= ents.size()) { return 0; }
    for (uint32_t t : ents[id].Traits()) { if (Denying(NodeOf(t))) { return NodeOf(t); } }
    return 0;
  }
  /* What a resembling adjective keeps of the kind it's on (its keeps list: the kind's slots and properties it has,
     1 bits; the rest are 0, not had): a fake dog keeps its parts, size and look (quality), not what it does; a toy
     dog not even its size (a toy's) */
  static bool Keeps(uint32_t adj, const std::string& key) {
    const Prop* k = adj ? tree.PropOf(adj, "keeps") : nullptr;
    return k && k->Has(key);
  }
  /* An alleged thief: someone accuses them, so "is the thief a thief?" has some support, as much as an unknown
     accuser's word (TRUST_ACCUSER): possibly. What's told after weighs with it (the thief is a thief: believed) */
  uint32_t accuser = 0;
  //Only the accuser has said it (no one has said otherwise or confirmed it)
  bool Alleged(const Fact& f) const { return !f.just.empty() && std::ranges::all_of(f.just, [&](const Just& j) { return j.source == accuser; }); }
  void Allege() {
    for (int id = FIRST_THING; id < ents.size(); id++) {
      Entity& e = ents[id];
      if (e.alleged || DenyOf(id) != 'd' || !(e.taken ? e.taken : e.head) || e.plural) { continue; }
      e.alleged = true;
      if (!accuser) {
        Entity& a = New();
        a.name = MkTag("someone");
        a.hidden = true;  //not a referent: pronouns and descriptions don't find it
        a.trust = TRUST_ACCUSER;
        accuser = a.id;
      }
      uint32_t was = speaker;
      speaker = accuser;
      uint32_t claim = Present(MkApp(W(CORE(being)), {Ref(id), MkApp(W(CORE(a)), {ents[id].taken ? ents[id].taken : ents[id].head})}));  //the thief is a thief
      Add(claim, false);
      speaker = was;
      for (Fact& f : facts) { if (f.term == claim) { f.alleged = true; } }
    }
  }
  /* One of a kind has a feature its kind has (Infer): claim said of _ (flying(_), being(_, carnivorous)), kw the kind
     it's had by, share how many of them (none: all of them don't) */
  void DeriveFeature(int id, uint32_t is, uint32_t claim, uint32_t kw, Share share, Sure sure) {
    Reason r;
    r.rule = share.None() ? Denied(SharedDoes(claim, kw, {0.01f, 0.99f})) : SharedDoes(claim, kw, share);  //no penguins fly
    r.premises = {is};
    r.sure = sure;
    r.share = share.None() ? ALL : share;
    r.against = share.None();
    Derive(Present(DoneBy(claim, Ref(id))), r, false);
  }
  //A relative adjective said of a kind: its quality slot
  static bool Quality(uint32_t p) { return Adjective(p) && Relative(NodeOf(p)) && CORE(quality); }
  //An absolute adjective concept (a class) or 0
  static uint32_t AdjClass(uint32_t y) { return y && IsAdjective(y) && !Relative(y) && !Denying(y) ? y : 0; }
  //Any adjective concept, absolute, relative or denying (each a feature class: FEATURES), or 0
  static uint32_t AdjFeature(uint32_t y) { return y && IsAdjective(y) ? y : 0; }
  /* A feature class whose members have its feature as their kind does (carnivorous, fake, a property): not a relative
     one (kittens are small as cats go; Jimmy, as kittens go, isn't said to be) */
  static bool MembersHave(uint32_t y) { return FeatureClass(y) && !Relative(y); }
  static Statement Parts(uint32_t c) {
    Statement st;
    uint32_t h = Head(c);
    if (!h || Arity(c) < 1) { return st; }
    std::string hn = tree.Name(NodeOf(h));
    if (Arity(c) == 1 || (!SlotFor("", hn) && !(NodeOf(h) == CORE(using_) && Arity(c) == 2 && Mechanism(Arg(c, 2)).first) && hn != "being" && BranchNodeOf(h) != CORE(preposition))) { return Does(c); }  //a dog barks
    if (Arity(c) != 2) { return st; }
    if (hn == "being") {  //a hammer is (a tool) (for hitting nails)
      uint32_t p = Arg(c, 2), sub = Arg(c, 1);
      if (IsApp(sub, 1) && ShareOf(Head(sub), st.share)) { sub = Arg(sub, 1); }  //some dogs
      st.kind = KindWord(sub);
      /*if (Quality(p)) {  //a dog is big: big is a value of its quality
        st.key = CORE(quality);
        st.val = p;
      } else if (Adjective(p)) {  //a wolf is carnivorous: a class (a decoy is fake: nothing, it says only what isn't)
        if (!Denying(NodeOf(p))) { st.cls = p; }
      } else*/
      if (Adjective(p)) {  //a wolf is carnivorous, a dog is big, a decoy is fake: a feature class (FEATURES)
        st.cls = p;
      } else if (IsApp(p) && BranchNodeOf(Head(p)) == CORE(preposition)) {  //for(a(tool), Z) or for(Z)
        st.key = SlotFor(Name(Head(p)), "");
        st.val = Arg(p, Arity(p));
        if (Arity(p) == 2) { st.cls = KindWord(Arg(p, 1)); }
      } else {
        st.cls = KindWord(p);
        st.one = st.cls && OneAs(sub, p, NodeOf(st.cls));
      }
    } else if (BranchNodeOf(h) == CORE(preposition) && IsApp(Arg(c, 1))) {  //for(using(_, a(hammer)), Z)
      uint32_t v = Arg(c, 1);
      st.kind = Arity(v) == 2 ? KindWord(Arg(v, 2)) : 0;
      st.key = st.kind ? SlotFor(Name(h), tree.Name(NodeOf(Head(v)))) : 0;
      st.val = Arg(c, 2);
    } else if (BranchNodeOf(h) == CORE(action)) {  //having(a(car), PLURAL(wheel))
      uint32_t sub = Arg(c, 1);
      if (IsApp(sub, 1) && ShareOf(Head(sub), st.share)) { sub = Arg(sub, 1); }  //some cars
      st.key = SlotFor("", hn);
      st.val = Arg(c, 2);
      if (auto [key, val] = NodeOf(h) == CORE(using_) ? Mechanism(Arg(c, 2)) : std::pair<uint32_t, uint32_t>(); key) { st.key = key; st.val = val; }  //Python uses indentation
      st.kind = st.key ? KindWord(sub) : 0;
    }
    if (!st.key) { st.val = 0; }
    return st;
  }

  /******************** CLASSES OF KINDS ***********************/
  /* What a kind itself is one of (Tree.h ONES): dogs are a species, a poodle is a breed. None of its own are (Rex is a dog, and no species).
     Told by the class: what the dictionary has under kind (species, breed) has kinds as its ones, nothing else. A class it knows nothing of
     is taken so when many are called one of it (dogs are a zorp: prop ofkinds), till something is said to be one by itself (Rex is a
     zorp: Ordinary). A kind of, a breed of dog: under dog, and one of the breeds (Sorted) */
  static bool ClassOfKinds(uint32_t y) { return y && CORE(kind) && tree.IsAnc(y, CORE(kind)); }
  static bool OneAs(uint32_t sub, uint32_t p, uint32_t y) {
    if (ClassOfKinds(y)) { return true; }
    const bool many = HeadIs(sub, "PLURAL") && IsApp(p, 1) && !HeadIs(p, "PLURAL");
    return many && (!y || tree.Flag(y, "ofkinds"));
  }
  //Something is a y by itself: y is no class of kinds, and the kinds said to be one of it are kinds of it
  static void Ordinary(uint32_t y) {
    if (!y || !tree.nodes[y].props.contains("ofkinds")) { return; }
    tree.nodes[y].props.erase("ofkinds");
    for (uint32_t n = 1; n < tree.nodes.size(); n++) { if (const Link* l = std::as_const(tree).LinkTo(n, y); l && l->one) { tree.SetLink(n, y, l->share, l->sure); } }
  }
  //t's noun replaced by w, its determiner and number off, what describes it kept: a(small(breed)), PLURAL(dog) => small(PLURAL(dog))
  static uint32_t Renoun(uint32_t t, uint32_t w) {
    if (!IsApp(t, 1)) { return w; }
    const uint32_t in = Renoun(Arg(t, 1), w);
    return HeadIs(t, "PLURAL") || BranchNodeOf(Head(t)) == CORE(determiner) ? in : MkApp(Head(t), {in});
  }
  //The wolf is a species: the kind, whoever has been met (only kinds are)
  static uint32_t TheKind(uint32_t t) {
    if (!IsApp(t)) { return t; }
    if (HeadIs(t, "PRESENT") || HeadIs(t, "QUESTION") || (NodeOf(Head(t)) == CORE(not_) && IsApp(t, 1))) { return Arity(t) == 1 ? MkApp(Head(t), {TheKind(Arg(t, 1))}) : t; }
    if (NodeOf(Head(t)) != CORE(being) || Arity(t) != 2 || !ClassOfKinds(NodeOf(KindWord(Arg(t, 2))))) { return t; }
    const uint32_t s = Arg(t, 1);
    if (!IsApp(s, 1) || NodeOf(Head(s)) != CORE(the) || !KindWord(Arg(s, 1))) { return t; }
    return MkApp(Head(t), {MkApp(W(CORE(a)), {Arg(s, 1)}), Arg(t, 2)});
  }
  //What a sort of kind is of (sub is p): a small breed of dog => a small dog, and of: a breed (0: a bare kind of dog). p as it was when it's none
  static uint32_t Sorted(uint32_t sub, uint32_t p, uint32_t& of) {
    of = 0;
    if (!IsApp(p, 2) || NodeOf(Head(p)) != CORE(of)) { return p; }
    const uint32_t sort = KindWord(Core(Arg(p, 1))), w = KindWord(Core(Arg(p, 2)));
    if (!sort || !w || !ClassOfKinds(NodeOf(sort))) { return p; }
    if (NodeOf(sort) != CORE(kind)) { of = MkApp(W(CORE(a)), {sort}); }
    const bool many = HeadIs(Core(sub), "PLURAL");
    const uint32_t np = Renoun(Arg(p, 1), Renoun(Arg(p, 2), many ? MkApp(MkTag("PLURAL"), {w}) : w));
    return many ? np : MkApp(W(CORE(a)), {np});
  }

  /* What a kind does: its behavior slot, the clause with the kind taken out (_ where it was):
       a dog barks           kind dog, key behavior, val barking(_)
       some dogs bite people kind dog, key behavior, val biting(_, people), share some
       what does a dog do    kind dog, key behavior, val what */
  /* How a computer language is built (the dictionary's mechanism: indentation, brackets) is said with use: Python uses
     indentation fills the slot some kind has that mechanism in (block marking). Told of a new one, it's the same fact.
     The slot and the value as it's kept there (a bracket, brackets: PLURAL(bracket)); none if no kind has it */
  static std::pair<uint32_t, uint32_t> Mechanism(uint32_t obj) {
    const uint32_t m = NodeOf(KindWord(obj));
    if (!m || !CORE(mechanism) || !tree.IsAnc(m, CORE(mechanism))) { return {0, 0}; }
    for (uint32_t n = 1; n < tree.nodes.size(); n++) {
      if (!tree.nodes[n].live) { continue; }
      for (const Slot& sl : tree.nodes[n].slots) { if (sl.val && NodeOf(KindWord(sl.val)) == m) { return {sl.key, sl.val}; } }
    }
    if (auto it = tree.nodes[m].props.find("fills"); it != tree.nodes[m].props.end()) {  //a period: no language has it yet, but it's for ending statements
      std::string key, bad;
      for (const std::string& w : it->second.words) { key += Sep(key) + w; }
      if (uint32_t k = tree.Find(key, bad)) { return {k, obj}; }
    }
    return {0, 0};
  }
  static bool IsVerb(uint32_t h) { return BranchNodeOf(h) == CORE(action) || (T(h).k == TK::Sym && !T(h).s && Name(h).ends_with("*")); }
  static Statement Does(uint32_t c) {
    Statement st;
    uint32_t h = Head(c), sub = Arg(c, 1);
    if (!IsVerb(h) || !IsApp(sub)) { return st; }
    if (Arity(sub) == 1 && ShareOf(Head(sub), st.share)) { sub = Arg(sub, 1); }
    st.kind = KindWord(sub);
    st.key = st.kind ? CORE(behavior) : 0;
    if (!st.key) { return {}; }
    if ((NodeOf(h)) == CORE(doing) && Arity(c) == 2 && IsWhat(Arg(c, 2))) { st.val = Arg(c, 2); return st; }
    Term x = T(c);
    std::vector<uint32_t> a(x.args.begin() + 1, x.args.end());
    a[0] = MkTag("_");
    st.val = MkApp(h, a);
    return st;
  }

  //A behavior said of a subject: barking(_) of a(dog) => barking(a(dog))
  static uint32_t DoneBy(uint32_t val, uint32_t sub) {
    Term x = T(val);
    std::vector<uint32_t> a(x.args.begin() + 1, x.args.end());
    if (!a.empty()) { a[0] = sub; }
    return MkApp(x.args[0], a);
  }

  /* A generic statement as the separate claims it makes: PRESENT(being(a(zorp), for(a(tool), Z))) =>
     PRESENT(being(a(zorp), a(tool))), PRESENT(being(a(zorp), for(Z))). Others stay whole */
  /* A kind said to be a described kind: one belief per part, each with its own evidence.
       a zorp is a tool for cutting wood => a zorp is a tool, a zorp is for cutting wood
       a pig is a domestic swine => a pig is a swine, a pig is domestic (a class: ADJECTIVES)
       wolves are predatory carnivorous canine mammals of North America => wolves are predatory, carnivorous, canines
       (canine also names a kind under mammal: the noun) and mammals (of North America: a name isn't a material, so
       that phrase is left out)
       a brother is a male => a brother is male (Nominal: the adjective's class)
     //PROBLEM: not every adjective says so of the kind: a fake gun isn't a gun (relative ones, a small elephant, are
     //values of the quality slot, but always as of the kind itself) (done: a denying one takes back the noun and is a
     //class of its own, a decoy is fake; a relative one is a class linked against the kind's kind: FEATURES) */
  static std::vector<uint32_t> Atoms(uint32_t t) {
    Term x = T(t);
    if (!HeadIs(t, "PRESENT") || x.args.size() != 2) { return {t}; }
    uint32_t c = x.args[1];
    if ((NodeOf(Head(c))) != CORE(being) || Arity(c) != 2) { return {t}; }
    uint32_t p = Arg(c, 2);
    uint32_t pres = x.args[0], be = Head(c), s = Arg(c, 1);
    if (Amount am; IsApp(p, 1) && HasTypeW(Head(p), "adjective.measure") && Context::Quantity(Arg(p, 1), am)) { return {t}; }  //under 18 months old: a measure, whole
    std::vector<uint32_t> out;
    auto say = [&](uint32_t pred) { out.push_back(MkApp(pres, {MkApp(be, {s, pred})})); };
    if (Alike(c).x) { return {t}; }  //similar to a dog: whole
    uint32_t sort = 0;
    p = Sorted(s, p, sort);  //a poodle is a breed of dog: a dog, and one of the breeds (CLASSES OF KINDS)
    if (sort) { say(sort); }
    if (IsApp(p) && BranchNodeOf(Head(p)) == CORE(preposition) && Arity(p) == 2 && KindWord(Core(Arg(p, 1)))) {  //a tool for cutting wood
      if (!Names(Arg(p, 2))) { say(MkApp(Head(p), {Arg(p, 2)})); }
      p = Arg(p, 1);
    }
    char deny = 0;  //a denying adjective met: what's under it isn't claimed (a fake duck: not a duck)
    for (;;) {  //a domestic swine: the adjectives off the noun (inside its determiner, if any)
      uint32_t det = 0, n = p;
      if (IsApp(n, 1) && BranchNodeOf(Head(n)) == CORE(determiner)) { det = Head(n); n = Arg(n, 1); }
      if (!IsApp(n) || Arity(n) != 1 || !KindWord(Core(Arg(n, 1)))) { break; }
      uint32_t core = KindWord(Core(Arg(n, 1)));
      if (char dn = BranchNodeOf(Head(n)) == CORE(adjective) ? Denying(NodeOf(Head(n))) : 0) {  //a fake duck, a toy gun (a toy), a former wife
        deny = dn;
        p = det ? MkApp(det, {Arg(n, 1)}) : Arg(n, 1);
        if (uint32_t tn = dn == 'r' ? NounOf(Head(n)) : 0) { say(Swap(p, tn)); }
        else if (dn == 'r') { say(Head(n)); }  //a decoy is a fake duck: decoys are fake (a feature class: FEATURES)
        break;  //adjectives under it describe what it isn't
      }
      if (uint32_t kn = KindUnder(Head(n), core)) { say(Swap(Arg(n, 1), kn)); }  //canine mammals: canines (under mammal)
      else if (BranchNodeOf(Head(n)) == CORE(adjective)) { say(Head(n)); }
      else if (BranchNodeOf(Head(n)) != CORE(noun)) { break; }  //a noun before it (forest animals) narrows it: not said of the kind
      p = det ? MkApp(det, {Arg(n, 1)}) : Arg(n, 1);
    }
    if (deny == 'r') { out.push_back(Negated(MkApp(pres, {MkApp(be, {s, p})}))); return out; }  //a decoy is not a duck
    if (deny) { return out.empty() ? std::vector<uint32_t>{t} : out; }  //a former wife: not one now (PROBLEM: was one, said of a kind)
    uint32_t last = Nominal(s, p);
    if (out.empty() && last == Arg(c, 2)) { return {t}; }
    say(last);
    return out;
  }
  //The kind the word w also names (toy: the noun), 0 if none
  static uint32_t NounOf(uint32_t w) {
    if (T(w).k != TK::Sym) { return 0; }
    for (uint32_t sn : tree.SensesOf(Name(w))) { if (IsNoun(tree.senses[sn].node)) { return SenseWord(sn); } }
    return 0;
  }
  //The noun the word w also names, if it's a kind under kind word core (canine, of canine mammals: the canine under mammal)
  static uint32_t KindUnder(uint32_t w, uint32_t core) {
    uint32_t c = core ? NodeOf(core) : 0;
    if (!c || T(w).k != TK::Sym) { return 0; }
    for (uint32_t sn : tree.SensesOf(Name(w))) {
      uint32_t n = tree.senses[sn].node;
      if (n != c && IsNoun(n) && tree.IsAnc(n, c)) { return SenseWord(sn); }
    }
    return 0;
  }
  //t with its kind word replaced by w, keeping its determiner and number: PLURAL(mammal) => PLURAL(canine)
  static uint32_t Swap(uint32_t t, uint32_t w) {
    Term x = T(t);
    if (x.k != TK::App) { return w; }
    if (Arity(t) == 1 && (HeadIs(t, "PLURAL") || BranchNodeOf(Head(t)) == CORE(determiner))) { return MkApp(Head(t), {Swap(Arg(t, 1), w)}); }
    return Swap(Core(t) == t ? Arg(t, Arity(t)) : Core(t), w);
  }
  /* A noun that also names an absolute adjective, said of a kind not under it, is the adjective's class: a brother is
     a male => a brother is male (male: the things that are, not some narrower male person). A kind under it keeps it (a
     wolf is a canine: canine the kind) */
  static uint32_t Nominal(uint32_t sub, uint32_t p) {
    uint32_t nw = KindWord(p), k = NodeOf(KindWord(Core(sub)));
    uint32_t n = nw ? NodeOf(nw) : 0;
    if (!n || !k || !IsNoun(n) || tree.Is(k, n)) { return p; }
    for (uint32_t sn : tree.SensesOf(Name(nw))) {
      if (AdjClass(tree.senses[sn].node)) { return SenseWord(sn); }
    }
    return p;
  }
  //The kind a described noun phrase names: predatory(carnivorous(PLURAL(mammal))) => PLURAL(mammal), the house that
  //Jack built => the(house)
  static uint32_t Core(uint32_t t) {
    for (;;) {
      Term x = T(t);
      if (x.k != TK::App) { return t; }
      if (Arity(t) == 1 && (BranchNodeOf(Head(t)) == CORE(adjective) || BranchNodeOf(Head(t)) == CORE(noun))) { t = Arg(t, 1); continue; }  //canine mammals
      if (Arity(t) == 2 && Name(Head(t)) == "that" && !IsClause(Arg(t, 1))) { t = Arg(t, 1); continue; }
      return t;
    }
  }
  //Names, or names joined (North America and Eurasia), described or not (Eurasia that ...)
  static bool Names(uint32_t t) {
    t = Core(t);
    Term x = T(t);
    if (IsName(t)) { return true; }
    if (x.k != TK::App || NodeOf(Head(t)) != CORE(and_)) { return false; }
    for (int i = 1; i < x.args.size(); i++) { if (!Names(x.args[i])) { return false; } }
    return true;
  }

  /* An adjective class's domain: what it's said of, as its expectation (male: [person]), so reading prefers it there.
     The nearest hand-made kind above all the kinds linked to it (brother => person; a stallion too => animal): the
     dictionary's broad kinds, not an entry's narrow ones. PROBLEM: only an expectation; nothing male is inferred to be
     a living thing from it yet */
  static void Domain(uint32_t y) {
    uint32_t lca = 0;
    for (int n = 1; n < tree.nodes.size(); n++) {
      const Link* l = tree.nodes[n].live ? tree.LinkTo(n, y) : nullptr;
      if (!l || l->share.None() || !IsNoun(n)) { continue; }
      if (!lca) { lca = n; continue; }
      while (lca && !tree.IsAnc(n, lca)) { lca = tree.nodes[lca].parent; }  //up to one above n too
    }
    while (lca && tree.nodes[lca].props.contains("from")) { lca = tree.nodes[lca].parent; }
    if (!lca || (lca) == CORE(noun)) { return; }
    tree.nodes[y].expect = {{lca}};
  }

  /* t into the dictionary, this sure. denied: t is believed false, kept as none (no penguin flies: share 0), with
     sure how sure of that */
  void Teach(uint32_t t, Sure sure, bool denied = false) {
    Term x = T(t);
    if (!HeadIs(t, "PRESENT") || x.args.size() != 2) { return; }
    Statement st = Parts(x.args[1]);
    if (!denied && st.kind && (NodeOf(Head(x.args[1]))) == CORE(being) && Arity(x.args[1]) == 2) {  //a puppy is under 18 months old
      std::string key;
      Prop out;
      uint32_t k = 0;
      auto base = [&](Prop& r) { k = Kind(st.kind, 0, sure); return k && Measure(k, key, r); };
      if (Folded(Arg(x.args[1], 2), key, base, out) && (k || (k = Kind(st.kind, 0, sure)))) {
        if (Prop up; Measure(tree.nodes[k].parent, key, up)) { out.lo = std::max(out.lo, up.lo); out.hi = std::min(out.hi, up.hi); }  //within what it is
        out.typ = std::clamp(out.typ, out.lo, out.hi);
        std::string err;
        if (out.lo <= out.hi && !tree.SetProp(k, key, out, err)) { std::cerr << "can't measure " << tree.Name(k) << ": " << err << "\n"; }
        Saw(k);
        return;
      }
    }
    if (!st.kind || (!st.cls && !st.key)) { return; }
    if (st.one) {  //dogs are a species: the kind is one of them (CLASSES OF KINDS)
      const uint32_t y = Kind(st.cls, 0, sure), k = Kind(st.kind, 0, sure);
      if (!k || !y || k == y) { return; }
      if (!ClassOfKinds(y)) { tree.nodes[y].props["ofkinds"] = Prop{}; }
      tree.SetLink(k, y, denied ? Share{0, 0} : ALL, sure, true);
      Saw(k);
      return;
    }
    if (st.cls && !st.key && !denied) { Ordinary(NodeOf(st.cls)); }  //a cat is a zorp
    if (denied) {
      //A denial of something new stages it: no penguin flies makes a penguin (a thing, for now) that doesn't fly; a
      //penguin is a bird moves it under bird, where it's an exception to birds flying
      if (st.cls && !st.key && (!st.share.All() || !tree.IsAnc(NodeOf(st.kind), NodeOf(st.cls)))) { st.share = {0, 0}; }  //no dog is a tool, no penguin is carnivorous
      else if (st.key && st.val) { st.share = {0, 0}; }  //no penguin flies
      else { return; }  //PROBLEM: a learned kind doubted enough isn't moved out
    }
    //if (uint32_t y = st.cls && !st.key ? AdjClass(NodeOf(st.cls)) : 0) {  //wolves are carnivorous: a link to the class
    if (uint32_t y = st.cls && !st.key && FeatureClass(NodeOf(st.cls)) ? NodeOf(st.cls) : 0) {  //wolves are carnivorous, sparrows are fliers: a link to the feature's class (FEATURES)
      uint32_t k = Kind(st.kind, 0, sure);
      bool above = st.share.All() && k && tree.nodes[k].parent && tree.Is(tree.nodes[k].parent, y) && !tree.LinkTo(k, y);  //foxes are beautiful, and so are all of the kind they're in (ABSTRACTION): theirs already
      if (k && !tree.IsAnc(k, y) && !above) {
        if (Relative(y) && st.share.lo >= TypeTree::DEFAULT_LO) {  //dogs are big, then small: one place on a scale (size)
          std::erase_if(tree.nodes[k].also, [&](const Link& o) { return o.parent != y && Relative(o.parent) && tree.nodes[o.parent].parent == tree.nodes[y].parent && o.share.lo >= TypeTree::DEFAULT_LO; });
        }
        tree.SetLink(k, y, st.share, sure);
        for (Link& l : tree.nodes[k].also) { if (l.parent == y) { l.told = st.share; } }  //estimated from it (Revise)
        if (AdjClass(y)) { Domain(y); }  //(a relative or denying one: what it's said of isn't its domain)
      }
      Saw(k);
      if (k) { Made(Abstract(tree.nodes[k].parent)); }  //(ABSTRACTION)
      return;
    }
    if (st.cls && !st.key && !st.share.All()) {  //some dogs are tools: a link to tool, not inherited
      uint32_t y = Kind(st.cls, 0, sure), k = Kind(st.kind, 0, sure);
      if (k && y && k != y && !tree.Is(k, y)) { tree.SetLink(k, y, st.share, sure); }
      Saw(k);
      return;
    }
    if (st.cls && !st.key && st.share.All()) {  //a sparrow is a songbird: the unnamed kind it's under is called that (ABSTRACTION)
      uint32_t k0 = Kind(st.kind, HoldsNames(NodeOf(st.cls)) ? NodeOf(st.cls) : 0, sure);  //(Zed, a language: made there, as a name)
      if (NameKind(k0, st.cls)) { Saw(k0); return; }
    }
    uint32_t y = st.cls ? Kind(st.cls, 0, sure) : 0;
    uint32_t k = Kind(st.kind, y, sure);
    Classify(k, y, sure);
    //if (k && y) { std::erase_if(tree.nodes[k].also, [&](const Link& l) { return l.parent == y && tree.Is(k, y); }); }  //all now: the link goes
    if (k && y) { std::erase_if(tree.nodes[k].also, [&](const Link& l) { return l.parent == y && tree.IsAnc(k, y); }); }  //under it now: the link goes (not one just made: a brother is also a male)
    //if (k && st.key && st.val && !IsWhat(st.val) && !Given(k, st.key, st.val) && !Follows(k, st.key, st.val, st.share)) { tree.FillSlot(k, st.key, st.val, sure, st.share); }
    //if (k && st.key && st.val && !IsWhat(st.val) && !Given(k, st.key, st.val) && !Follows(k, st.key, st.val, st.share) && !HasProperty(k, st.key, st.val, st.share)) { tree.FillSlot(k, st.key, st.val, sure, st.share); }
    if (k && st.key && st.val && !IsWhat(st.val) && !Given(k, st.key, st.val) && !Follows(k, st.key, st.val, st.share) && !HasProperty(k, st.key, st.val, st.share) &&
        !TellFeature(k, st.key, st.val, st.share, sure)) { tree.FillSlot(k, st.key, st.val, sure, st.share); }  //a feature with a class: a link to it (FEATURES)
    if (k && st.key && st.val && !IsWhat(st.val)) { Propertize(st.key, st.val); }  //sparrows, ducks and bats fly: a property they have (PROPERTIES)
    Saw(k);
    if (k) { Made(Abstract(tree.nodes[k].parent)); }  //kinds sharing what their parent doesn't: a kind of their own (ABSTRACTION)
  }

  /* k's parent has the rule k is said to follow (birds fly; a sparrow flies): a knowledge bit on the rule instead of a
     value of k's own (KNOWLEDGE, Tree.h). A value k had before the rule came goes (Compact). false if not */
  static bool Follows(uint32_t k, uint32_t key, uint32_t val, Share sh) {
    uint32_t p = tree.nodes[k].parent;
    for (Slot& r : p ? tree.nodes[p].slots : tree.nodes[0].slots) {
      if (!p || r.key != key || r.val != val || !(r.told == sh) || !r.sure.Believed()) { continue; }
      tree.MarkKnown(p, r, k);
      std::erase_if(tree.nodes[k].slots, [&](const Slot& o) { return o.key == key && o.val == val && !o.sure.Given(); });
      return true;
    }
    return false;
  }

  //Values the kinds under a rule had before it (a sparrow flies, then birds fly): bits now (Follows)
  static void Compact() {
    for (int n = 1; n < tree.nodes.size(); n++) {
      if (!tree.nodes[n].live) { continue; }
      std::vector<Slot> own = tree.nodes[n].slots;
      for (const Slot& sl : own) { if (sl.val && !sl.sure.Given()) { Follows(n, sl.key, sl.val, sl.told); } }
    }
  }

  /******************** ABSTRACTION ***********************/
  /* Kinds that share what their parent doesn't have make a kind of their own: when ABSTRACT_KINDS or more kinds under
     one parent each have ABSTRACT_FEATURES or more of the same features of their own (a slot value for all of it:
     sparrows fly, sparrows sing; a link to a class: wolves are carnivorous), an unnamed kind goes between them and the
     parent (unnamed bird 1: birds that fly and sing), the features move up to it (the kinds keep a known bit each:
     KNOWLEDGE, Tree.h) and they go under it. A kind under the same parent that comes to have them all joins it later.
     Told a name for it (a sparrow is a songbird: a new word for what a member is), the unnamed kind takes the name.
     Abstract runs after something is taught of a kind (Teach)
     //PROBLEM: a kind with only some of the features isn't guessed to be one (finches sing: probably fly too?) (done: Resembles)
     //PROBLEM: it never asks what they're called (What do you call birds that fly and sing?) (done: NameQ, NamesKind)
     Guessed members: a kind under the same parent with some of a kind-of-kinds' features (none against) is probably one,
     (m + 1) / (n + 2) for m of its n features, each counted by how telling it is (Validity: the share of the kinds that
     have it that are in the kind; flying says less of songbirds when ducks fly too) (Resembles: worked out when asked,
     never stored), so it probably has the rest: finches sing => is a finch a songbird? Probably; does a finch fly? A finch probably flies. Under MEMBER_AT: no
     guess. Asking: a kind made this conversation and still unnamed is wondered about (What do you call birds that fly
     and sing?); answered by they are (called) songbirds, a bare songbirds, birds that fly and sing are songbirds, or a
     member's kind told (a sparrow is a songbird) */
  static constexpr int ABSTRACT_KINDS = 3;     //this many kinds sharing ...
  static constexpr int ABSTRACT_FEATURES = 2;  //... this many features of their own make a kind
  struct Feature {
    uint32_t key = 0, val = 0;  //a slot value (key 0: val is a class linked to)
    bool operator==(const Feature&) const = default;
    auto operator<=>(const Feature&) const = default;
  };
  //What kind n has of its own, for all of it, that its parent doesn't already: values and class links, believed
  static std::vector<Feature> OwnFeatures(uint32_t n) {
    std::vector<Feature> out;
    uint32_t p = tree.nodes[n].parent;
    for (const Slot& sl : tree.nodes[n].slots) {
      if (!sl.val || !sl.share.All() || !sl.sure.Believed()) { continue; }
      bool up = false;
      for (const SlotEntry& e : p ? tree.SlotEntries(p, sl.key) : std::vector<SlotEntry>{}) { up |= e.val == sl.val && e.share.All(); }
      if (!up) { out.push_back({sl.key, sl.val}); }
    }
    for (const Link& l : tree.nodes[n].also) {
      if (l.one || !l.share.All() || !l.sure.Believed() || (p && tree.Is(p, l.parent)) || tree.IsBase(l.parent)) { continue; }
      out.push_back({0, l.parent});
    }
    std::ranges::sort(out);
    return out;
  }
  //static bool Unnamed(uint32_t n) { return n && tree.Name(n).starts_with("unnamed "); }
  //A property with no word for it in the language spoken but its key (property 1: FEATURES)
  static bool UnnamedProperty(uint32_t n) {
    if (!tree.IsProperty(n) || !tree.Name(n).starts_with("property ")) { return false; }
    uint32_t w = tree.WordFor(n, language);
    return !w || w == tree.nodes[n].name;
  }
  static bool Unnamed(uint32_t n) {  //made, and no word for it in the language spoken but its key (Tree.h LANGUAGES)
    if (!n || !tree.Name(n).starts_with("unnamed ")) { return false; }
    uint32_t w = tree.WordFor(n, language);
    return !w || w == tree.nodes[n].name;
  }
  static constexpr float MEMBER_AT = 0.4f;  //a kind this likely one of a kind-of-kinds is said to be possibly one (0.5: probably)
  std::vector<uint32_t> made;  //kinds made this conversation (Abstract): asked what they're called while unnamed
  //What kind-of-kinds u is made of: its features for all of it (a kind under it has them); empty if u isn't one
  static std::vector<Feature> Defining(uint32_t u) {
    std::vector<Feature> def;
    if (!u || tree.nodes[u].kids.empty()) { return def; }
    for (const Slot& sl : tree.nodes[u].slots) { if (sl.val && sl.share.All() && sl.sure.Believed()) { def.push_back({sl.key, sl.val}); } }
    for (const Link& l : tree.nodes[u].also) { if (l.share.All()) { def.push_back({0, l.parent}); } }
    std::ranges::sort(def);
    if (def.size() < ABSTRACT_FEATURES) { def.clear(); }
    return def;
  }
  //Does kind n have feature f (its own, or from a kind above it: a sparrow flies, songbirds do)?
  static bool HasFeature(uint32_t n, const Feature& f) {
    if (!f.key) { return tree.Is(n, f.val); }
    for (const SlotEntry& e : tree.SlotEntries(n, f.key)) { if (e.val == f.val) { return !e.share.None() && e.share.lo >= TypeTree::DEFAULT_LO; } }
    return false;
  }
  /* How telling feature f is of kind-of-kinds u, judging k (left out): of the kinds that have it anywhere (a kind of
     kinds counted by its kinds; was: under u's parent), the share in u (cue validity). Singing, only songbirds: 1; flying, when ducks
     fly too: 3 of 4 */
  static float Validity(uint32_t u, const Feature& f, uint32_t k) {
    int in = 0, all = 0;
    for (uint32_t x = 1; x < tree.nodes.size(); x++) {  //every kind that has it, a kind of kinds by its kinds (PROPERTIES: bats fly too)
      if (!tree.nodes[x].live || !tree.nodes[x].kids.empty() || tree.IsProperty(x) || !IsNoun(x)) { continue; }
      if (tree.IsAnc(x, k) || !HasFeature(x, f)) { continue; }
      all++;
      if (tree.IsAnc(x, u)) { in++; }
    }
    return all ? (float)in / all : 1;
    uint32_t p = tree.nodes[u].parent;
    for (uint32_t c : tree.nodes[p].kids) {
      if (c == k || !tree.nodes[c].live) { continue; }
      std::vector<uint32_t> ks = tree.nodes[c].kids.empty() ? std::vector<uint32_t>{c} : std::vector<uint32_t>(tree.nodes[c].kids.begin(), tree.nodes[c].kids.end());
      for (uint32_t x : ks) {
        if (x == k || !HasFeature(x, f)) { continue; }
        all++;
        if (c == u) { in++; }
      }
    }
    return all ? (float)in / all : 1;
  }
  /* How likely kind k (beside u, under the same parent) is one of u, by u's features it has, each weighed by how telling
     it is (Validity): (has + 1) / (all + 2), has and all the weights summed (with every feature only u's: m of n,
     (m + 1) / (n + 2)); 0 if it's under u already, isn't beside it, has none of them, or one is denied of it (penguins do
     not fly: not a songbird) */
  static float Resembles(uint32_t k, uint32_t u) {
    if (!k || !u || k == u || tree.nodes[k].parent != tree.nodes[u].parent) { return 0; }
    std::vector<Feature> def = Defining(u), own = OwnFeatures(k);
    if (def.empty()) { return 0; }
    //int m = 0;
    float has = 0, all = 0;
    for (const Feature& f : def) {
      float v = Validity(u, f, k);
      all += v;
      if (std::ranges::binary_search(own, f)) { has += v; continue; }
      for (const Slot& sl : tree.nodes[k].slots) { if (f.key && sl.key == f.key && sl.val == f.val && sl.share.None()) { return 0; } }
      for (const Link& l : tree.nodes[k].also) { if (!f.key && l.parent == f.val && l.share.None()) { return 0; } }
      if (!f.key && tree.IsProperty(f.val)) {  //finches do not fly: not of a kind that does (PROPERTIES)
        for (const Slot& ps : tree.nodes[f.val].slots) { if (ExceptionUnder(k, ps.key, ps.val)) { return 0; } }
      }
    }
    //if (!m) { return 0; }
    //return (m + 1.0f) / (def.size() + 2.0f);
    if (has <= 0) { return 0; }
    return (has + 1) / (all + 2);
  }
  //The kinds-of-kinds beside k it's likely one of, likeliest first (Resembles >= MEMBER_AT)
  static std::vector<std::pair<uint32_t, float>> LikelyKinds(uint32_t k) {
    std::vector<std::pair<uint32_t, float>> out;
    uint32_t p = k ? tree.nodes[k].parent : 0;
    if (!p) { return out; }
    for (uint32_t u : tree.nodes[p].kids) { if (float r = Resembles(k, u); r >= MEMBER_AT) { out.push_back({u, r}); } }
    MostFirst(out);
    return out;
  }
  //Said as sure as p: Probably (0.5 and up), else Possibly
  static uint32_t Hedged(float p, uint32_t t) { return p >= 0.5f ? Probably(t) : Possibly(t); }
  //t with every _ put as r (flying(_) => flying(PLURAL(bird)))
  static uint32_t Fill(uint32_t t, uint32_t r) {
    if (Name(t) == "_") { return r; }
    Term x = T(t);
    if (x.k != TK::App) { return t; }
    std::vector<uint32_t> a;
    for (int i = 1; i < x.args.size(); i++) { a.push_back(Fill(x.args[i], r)); }
    return MkApp(x.args[0], a);
  }
  //What unnamed kind u is, said of np (PLURAL(bird)): its features as clauses (fly, sing, are beautiful), in normal form
  static std::vector<uint32_t> Described(uint32_t u, uint32_t np) {
    std::vector<uint32_t> out;
    for (const Slot& sl : tree.nodes[u].slots) { if (sl.val && sl.share.All()) { out.push_back(CanonTerm(Present(Fill(DoneBy(sl.val, MkTag("_")), np)))); } }
    for (const Link& l : tree.nodes[u].also) {
      if (!l.share.All()) { continue; }
      if (tree.IsProperty(l.parent)) { std::vector<uint32_t> ps = Described(l.parent, np); out.insert(out.end(), ps.begin(), ps.end()); continue; }  //flying: fly (PROPERTIES)
      uint32_t sn = tree.nodes[l.parent].name;
      out.push_back(CanonTerm(Present(MkApp(W(CORE(being)), {np, SenseWord(sn)}))));
    }
    return out;
  }
  //Kind n's word as a bare plural: PLURAL(bird)
  static uint32_t Plural(uint32_t n) {
    uint32_t sn = tree.nodes[n].name;
    return MkApp(MkTag("PLURAL"), {SenseWord(sn)});
  }
  //What do you call birds that fly and sing? (unnamed kind u)
  static uint32_t NameQ(uint32_t u) {
    uint32_t np = Plural(tree.nodes[u].parent);
    std::vector<uint32_t> ds = Described(u, np);
    if (ds.empty()) { return 0; }
    uint32_t d = ds.size() == 1 ? ds[0] : MkApp(W(CORE(and_)), ds);
    uint32_t rel = MkApp(W(CORE(that_something)), {np, d});
    return MkApp(MkTag("QUESTION"), {Present(MkApp(W(CORE(calling)), {W(CORE(you)), rel, W(CORE(what))}))});
  }
  //The kind it asked the name of last that's still unnamed, 0 if none
  uint32_t NameAsked() const {
    for (int i = (int)made.size() - 1; i >= 0; i--) { if (made[i] < tree.nodes.size() && tree.nodes[made[i]].live && Unnamed(made[i])) { return made[i]; } }
    return 0;
  }
  /* t names an unnamed kind: they are (called) songbirds / songbirds (to What do you call ...?) / birds that fly and
     sing are songbirds; or a property: things that bark are barkers (FEATURES: a feature with a word). True if one was named */
  bool NamesKind(uint32_t t) {
    bool neg = false;
    uint32_t c = Untensed(t, neg);
    if (neg) { return false; }
    auto word = [](uint32_t w) { uint32_t k = KindWord(w); return k && Name(k).ends_with("*") ? k : 0u; };  //a new word: songbirds
    auto they = [](uint32_t x) { std::string n = Name(x); return n == "they" || n == "them" || n == "those"; };
    uint32_t u = 0, w = 0;
    if (HeadNode(c) == CORE(being) && Arity(c) == 2 && (w = word(Arg(c, 2)))) {
      uint32_t x = Arg(c, 1);
      if (they(x)) { u = NameAsked(); }
      else if (IsApp(x) && NodeName(Head(x)) == "that" && Arity(x) == 2) {  //birds that fly and sing
        uint32_t p = NodeOf(KindWord(Arg(x, 1)));
        std::vector<uint32_t> said;
        std::function<void(uint32_t)> parts = [&](uint32_t d) {
          if (BranchNodeOf(Head(d)) == CORE(conjunction) && NodeId(Head(d)) == CORE(and_)) { for (int i = 1; i <= Arity(d); i++) { parts(Arg(d, i)); } return; }
          said.push_back(CanonTerm(d));
        };
        parts(Arg(x, 2));
        std::ranges::sort(said);
        for (uint32_t k : p ? tree.nodes[p].kids : std::vector<uint32_t>{}) {
          if (!Unnamed(k)) { continue; }
          std::vector<uint32_t> ds = Described(k, Arg(x, 1));
          std::ranges::sort(ds);
          if (ds == said) { u = k; break; }
        }
        for (uint32_t pr : u || !CORE(property) ? std::vector<uint32_t>{} : tree.nodes[CORE(property)].kids) {  //things that bark are barkers: a property (FEATURES)
          if (!UnnamedProperty(pr)) { continue; }
          std::vector<uint32_t> ds = Described(pr, Arg(x, 1));
          std::ranges::sort(ds);
          if (ds == said) { u = pr; break; }
        }
      }
    } else if (HeadNode(c) == CORE(calling) && Arity(c) == 3 && Name(Arg(c, 1)) == "_" && they(Arg(c, 3)) && (w = word(Arg(c, 2)))) {  //they are called songbirds
      u = NameAsked();
    } else if (IsApp(c, 1) && Name(Arg(c, 1)) == "_" && Name(Head(c)).ends_with("*") && NameAsked()) {  //songbirds (read as a verb)
      w = Head(c);
      u = NameAsked();
    }
    if (!u || !w) { return false; }
    std::string name = Name(w);
    Unstar(name);
    return NameNode(u, name);
  }
  //Unnamed kind u is called name (songbird) from now on. False if the word is taken
  static bool NameNode(uint32_t u, const std::string& name) {
    //if (!Unnamed(u) || !tree.SensesOf(name).empty()) { return false; }
    if ((!Unnamed(u) && !UnnamedProperty(u)) || !tree.SensesOf(name).empty()) { return false; }
    std::string err;
    uint32_t old = tree.nodes[u].name;
    //uint32_t sn = tree.AddSyn(name, u, tree.senses[old].types, err);
    //if (!sn || !tree.MakeCanon(sn, err)) { std::cerr << "can't name " << tree.Name(u) << ": " << err << "\n"; return false; }
    //tree.DropSense(old);
    //A word for it in the language spoken; its key stays what it is (Tree.h LANGUAGES), a key only now
    uint32_t sn = tree.AddSyn(name, u, tree.senses[old].types, err, 0, language);
    if (!sn) { std::cerr << "can't name " << tree.Name(u) << ": " << err << "\n"; return false; }
    tree.senses[old].types.clear();
    return true;
  }
  /* Under parent p: kinds that share features make a kind (or join one that has them). Returns the kind made or
     joined, 0 if none */
  static uint32_t Abstract(uint32_t p) {
    if (!p || !IsNoun(p)) { return 0; }
    std::vector<uint32_t> kids;
    for (uint32_t k : tree.nodes[p].kids) { if (tree.nodes[k].live) { kids.push_back(k); } }
    std::map<uint32_t, std::vector<Feature>> fs;
    for (uint32_t k : kids) { fs[k] = OwnFeatures(k); }
    auto has = [&](uint32_t k, const std::vector<Feature>& want) { return std::ranges::all_of(want, [&](const Feature& f) { return std::ranges::binary_search(fs[k], f); }); };
    for (uint32_t u : kids) {  //a kind of kinds with its features (one made before, named since or not): a kind that has them all joins it
      if (tree.nodes[u].kids.empty()) { continue; }
      std::vector<Feature> def;
      for (const Slot& sl : tree.nodes[u].slots) { if (sl.val && sl.share.All() && sl.sure.Believed()) { def.push_back({sl.key, sl.val}); } }
      for (const Link& l : tree.nodes[u].also) { if (l.share.All()) { def.push_back({0, l.parent}); } }
      std::ranges::sort(def);
      if (def.size() < ABSTRACT_FEATURES) { continue; }
      for (uint32_t k : kids) { if (k != u && !Unnamed(k) && has(k, def)) { Gather(u, {k}, def); return u; } }
    }
    std::vector<uint32_t> best;  //the most kinds sharing, then the most shared
    std::vector<Feature> shared;
    for (uint32_t k : kids) {
      for (const Feature& f : fs[k]) {
        std::vector<uint32_t> g;
        for (uint32_t o : kids) { if (!Unnamed(o) && std::ranges::binary_search(fs[o], f)) { g.push_back(o); } }
        if (g.size() < ABSTRACT_KINDS || g.size() == kids.size()) { continue; }  //all the parent's kinds: nothing to set them apart
        std::vector<Feature> common = fs[g[0]];
        for (uint32_t o : g) { std::erase_if(common, [&](const Feature& c) { return !std::ranges::binary_search(fs[o], c); }); }
        if (common.size() < ABSTRACT_FEATURES) { continue; }
        if (g.size() > best.size() || (g.size() == best.size() && common.size() > shared.size())) { best = g; shared = common; }
      }
    }
    if (best.empty()) { return 0; }
    int i = 1;
    std::string name;
    do { name = "unnamed " + tree.Name(p) + " " + std::to_string(i++); } while (!tree.SensesOf(name).empty());
    std::string err;
    uint32_t u = tree.Define(name, p, "thing", err);
    if (!u) { std::cerr << "can't make a kind under " << tree.Name(p) << ": " << err << "\n"; return 0; }
    Sure sure = GIVEN;  //as sure as the least sure of what it's made from
    for (uint32_t k : best) { for (const Slot& sl : tree.nodes[k].slots) { if (std::ranges::binary_search(shared, Feature{sl.key, sl.val}) && sl.sure.lo < sure.lo) { sure = sl.sure; } } }
    //tree.nodes[u].sure = sure;  //a crow is a bird, as sure as told: under the unnamed kind it adds no doubt of its own
    for (const Feature& f : shared) {
      if (f.key) { tree.FillSlot(u, f.key, f.val, sure, ALL); } else { tree.SetLink(u, f.val, ALL, sure); }
    }
    Gather(u, best, shared);
    return u;
  }
  void Made(uint32_t u) { if (Unnamed(u) && !IsIn(u, made)) { made.push_back(u); } }
  //Kinds ks go under u, their own copies of its features feats becoming known bits on it (links to feature classes kept: FEATURES)
  static void Gather(uint32_t u, const std::vector<uint32_t>& ks, const std::vector<Feature>& feats) {
    std::string err;
    for (uint32_t k : ks) {
      if (!tree.Move(k, u, err)) { std::cerr << "can't move " << tree.Name(k) << ": " << err << "\n"; continue; }
      for (const Feature& f : feats) {
        if (f.key) {
          std::erase_if(tree.nodes[k].slots, [&](const Slot& o) { return o.key == f.key && o.val == f.val; });
          for (Slot& r : tree.nodes[u].slots) { if (r.key == f.key && r.val == f.val) { tree.MarkKnown(u, r, k); } }
        } else if (!FeatureClass(f.val)) {
          std::erase_if(tree.nodes[k].also, [&](const Link& l) { return l.parent == f.val; });
        }  //a feature class's link is kept: what's known of it (a link has no bits; counted by Revise: FEATURES)
      }
    }
  }
  /* A sparrow is a songbird, songbird a word not known, sparrow under an unnamed kind: that's its name. True if so */
  static bool NameKind(uint32_t k, uint32_t w) {
    std::string name = Name(w);
    if (!k || !name.ends_with("*")) { return false; }
    Unstar(name);
    //uint32_t u = tree.nodes[k].parent; (named in NameNode now)
    return NameNode(tree.nodes[k].parent, name);
  }

  /******************** FEATURES ***********************/
  /* One model for what kinds are like, whatever words a language has for it (was PROPERTIES and ADJECTIVES' classes).
     A feature is a relation and a value (Feature: behavior flying(_), quality carnivorous, part PLURAL(wing)); a
     feature class is a concept holding one that kinds link to with a share (Tree.h Link: all, most, some, none):
       an absolute adjective (carnivorous): a feature with a word, its quality (FeatureOf: quality, carnivorous)
       a property (property 1 <behavior: flying(_)>, under the dictionary's property): a feature with no word yet,
         made when PROPERTY_KINDS or more kinds are told it for most or all of them (sparrows, ducks and bats fly)
     Whether it's said by an adjective (is carnivorous) or a verb (flies) is the language's (Parts), not the concept's:
     once a feature has a class, telling it of a kind is a link with the share told (TellFeature: most dogs bark, kiwis
     do not fly: a none link), and the kinds' own values move to links when the class is made (Propertize). Links to
     every feature class are estimated alike from the kinds under them (Revise, Count: kiwis are songbirds that don't
     fly: almost all songbirds fly), inherited alike (Tree.h SlotEntries: a property's feature by the link, with its
     share; Features: an adjective's), and known alike (Unknown). Kinds of kinds (ABSTRACTION) are made of links to
     them (songbirds: flying, singing), and a feature's validity counts every kind in the tree that has it (Validity).
     A property told a word is named (things that bark are barkers: NamesKind): a feature with a word, like an
     adjective's; a sparrow is a flier links to it.
     //PROBLEM: properties have no words (things that fly are fliers); only slot features of all of a kind (most dogs
     //bark makes none); a told exception takes back a kind's link as a rule for all of it, not most (done: NamesKind;
     //most or all of three kinds make one, links keep the share told; exceptions are none links, estimated by Revise)
     //PROBLEM: relative adjectives (big, old) stay quality values measured against a kind's range (MEASURES), not classes;
     //denying ones (fake) take back their noun: neither is a feature class (done: every adjective is one, AdjFeature. A
     //relative one's link is against the linking kind's kind (dogs are big: as animals go), so it's one place on a scale
     //(dogs are small takes back big), moves the kind's range (Measure), isn't estimated from kinds under it (a chihuahua,
     //small as dogs go, is no exception) nor had by members (MembersHave); a denying one takes back its noun when it's on
     //one (a fake duck), and said of a kind is a class like carnivorous: decoys are fake, so Bob the decoy is)
     PROBLEM: a property is named by a noun (flier); a language with an adjective for it (airborne) names it the same way,
     but nothing yet says its word is an adjective */
  static constexpr int PROPERTY_KINDS = 3;  //this many kinds told the same feature (for most or all of them) make a property
  //A concept's word as a meaning (carnivorous)
  static uint32_t WordTerm(uint32_t n) { uint32_t sn = tree.nodes[n].name; return SenseWord(sn); }
  //Is n a feature class: an absolute adjective (carnivorous) or a property (property 1: flying)?
  //static bool FeatureClass(uint32_t n) { return AdjClass(n) || tree.IsProperty(n); }
  static bool FeatureClass(uint32_t n) { return AdjFeature(n) || tree.IsProperty(n); }
  //The feature class a statement says a kind is in (wolves are carnivorous, seals are barkers), 0 if none
  static uint32_t StatedClass(const Statement& st) { uint32_t y = st.cls && !st.key ? NodeOf(st.cls) : 0; return FeatureClass(y) ? y : 0; }
  //The feature class n holds: an adjective, the quality it names; a property, its value. {0, 0} if n isn't one
  static Feature FeatureOf(uint32_t n) {
    if (AdjFeature(n)) { return {CORE(quality), WordTerm(n)}; }
    if (tree.IsProperty(n)) { for (const Slot& sl : tree.nodes[n].slots) { if (sl.val) { return {sl.key, sl.val}; } } }
    return {};
  }
  //The class holding feature key/val, 0 if none yet: an absolute adjective is its own; else a property
  static uint32_t ClassFor(uint32_t key, uint32_t val) {
    if (!key || !val) { return 0; }
    if (key == CORE(quality)) { if (uint32_t y = AdjFeature(NodeOf(val))) { return y; } }
    return PropertyOf(key, val);
  }
  /* Feature key/val told of kind k with share sh (most dogs bark, kiwis do not fly, wolves are carnivorous): a link to
     the class holding it, the share as told (estimated later: Revise), k's own value of it gone. false if there's no
     class for it yet (a value of k's own then) */
  static bool TellFeature(uint32_t k, uint32_t key, uint32_t val, Share sh, Sure sure) {
    uint32_t c = ClassFor(key, val);
    if (!k || !c || k == c || tree.IsProperty(k)) { return false; }
    std::erase_if(tree.nodes[k].slots, [&](const Slot& o) { return o.key == key && o.val == val && !o.sure.Given(); });
    tree.SetLink(k, c, sh, sure);
    for (Link& l : tree.nodes[k].also) { if (l.parent == c) { l.told = sh; } }
    return true;
  }
  //The property holding feature key/val, 0 if none
  static uint32_t PropertyOf(uint32_t key, uint32_t val) {
    uint32_t pr = CORE(property);
    for (uint32_t c : pr ? tree.nodes[pr].kids : std::vector<uint32_t>{}) {
      if (!tree.nodes[c].live) { continue; }
      for (const Slot& sl : tree.nodes[c].slots) { if (sl.key == key && sl.val == val && sl.share.All()) { return c; } }
    }
    return 0;
  }
  //k has key/val by a property it is (said again: nothing of its own to keep)
  static bool HasProperty(uint32_t k, uint32_t key, uint32_t val, Share sh) {
    uint32_t pr = sh.All() ? PropertyOf(key, val) : 0;
    if (!pr || !tree.Is(k, pr)) { return false; }
    std::erase_if(tree.nodes[k].slots, [&](const Slot& o) { return o.key == key && o.val == val && !o.sure.Given(); });
    return true;
  }
  //Is there an exception to key/val at n or under it (kiwis do not fly: a value of none, or a none link to its class)?
  static bool ExceptionUnder(uint32_t n, uint32_t key, uint32_t val) {
    for (const Slot& sl : tree.nodes[n].slots) { if (sl.key == key && sl.val == val && sl.share.None()) { return true; } }
    if (uint32_t c = ClassFor(key, val)) { if (const Link* l = tree.LinkTo(n, c); l && l->share.None()) { return true; } }
    for (uint32_t c : tree.nodes[n].kids) { if (tree.nodes[c].live && ExceptionUnder(c, key, val)) { return true; } }
    return false;
  }
  /* Feature key/val told of kinds: a property once PROPERTY_KINDS have it for most or all of them; then every kind's
     value of it (all, most, some, none: kiwis do not fly) is a link to it with that share, its kinds known to follow
     linked too (counted: Count). The property, 0 if none */
  static uint32_t Propertize(uint32_t key, uint32_t val) {
    uint32_t root = CORE(property);
    if (!root || !key || !val || (key == CORE(quality) && AdjFeature(NodeOf(val)))) { return 0; }  //carnivorous, big, fake: their own classes
    uint32_t pr = PropertyOf(key, val);
    /* Was: an exception under a kind linked to it took the link back, the feature its own rule again (kiwis do not fly,
       and they're songbirds: songbirds fly as a rule of their own). Now the link stays and Revise estimates its share
    if (pr) {
      for (uint32_t n = 1; n < tree.nodes.size(); n++) {
        if (!tree.nodes[n].live) { continue; }
        const Link* l = tree.LinkTo(n, pr);
        if (!l || !ExceptionUnder(n, key, val)) { continue; }
        Sure sure = l->sure;
        std::erase_if(tree.nodes[n].also, [&](const Link& o) { return o.parent == pr; });
        tree.FillSlot(n, key, val, sure, ALL);
        for (Slot& r : tree.nodes[n].slots) {
          if (r.key != key || r.val != val) { continue; }
          for (uint32_t c : tree.nodes[n].kids) { if (tree.nodes[c].live && !ExceptionUnder(c, key, val)) { tree.MarkKnown(n, r, c); } }
        }
      }
    } */
    std::vector<uint32_t> hs;  //kinds with a value of it
    int most = 0;              //of them, told it of most or all
    for (uint32_t n = 1; n < tree.nodes.size(); n++) {
      if (!tree.nodes[n].live || tree.IsProperty(n) || !IsNoun(n)) { continue; }
      for (const Slot& sl : tree.nodes[n].slots) {
        //if (sl.key == key && sl.val == val && sl.share.All() && sl.told.All() && sl.sure.Believed() && !sl.sure.Given() && !ExceptionUnder(n, key, val)) { hs.push_back(n); break; }
        if (sl.key != key || sl.val != val || !sl.sure.Believed() || sl.sure.Given()) { continue; }
        hs.push_back(n);
        if (sl.told.lo >= TypeTree::DEFAULT_LO) { most++; }
        break;
      }
    }
    if (!pr && most < PROPERTY_KINDS) { return 0; }
    std::ranges::stable_sort(hs, [](uint32_t a, uint32_t b) { return tree.Lineage(a).size() < tree.Lineage(b).size(); });  //kinds above first: those under have it through them
    if (!pr) {
      Sure sure = GIVEN;
      for (uint32_t h : hs) { for (const Slot& sl : tree.nodes[h].slots) { if (sl.key == key && sl.val == val && sl.told.lo >= TypeTree::DEFAULT_LO && sl.sure.lo < sure.lo) { sure = sl.sure; } } }
      int i = 1;
      std::string name, err;
      do { name = "property " + std::to_string(i++); } while (!tree.SensesOf(name).empty());
      pr = tree.Define(name, root, "thing", err);
      if (!pr) { std::cerr << "can't make a property: " << err << "\n"; return 0; }
      tree.FillSlot(pr, key, val, sure, ALL);
    }
    for (uint32_t h : hs) {
      Slot was;
      for (const Slot& sl : tree.nodes[h].slots) { if (sl.key == key && sl.val == val) { was = sl; } }
      std::erase_if(tree.nodes[h].slots, [&](const Slot& o) { return o.key == key && o.val == val; });
      if (was.told.All() && tree.Is(h, pr)) { continue; }  //has it already, through a kind it is
      tree.SetLink(h, pr, was.share, was.sure);
      for (Link& l : tree.nodes[h].also) { if (l.parent == pr) { l.told = was.told; } }
      for (int i = 0; i < tree.nodes[h].kids.size(); i++) {  //its kinds known to follow it: linked as they were known
        uint32_t c = tree.nodes[h].kids[i];
        if (tree.nodes[c].live && TypeTree::Bit(was.known, i) && !tree.LinkTo(c, pr)) { tree.SetLink(c, pr, ALL, was.sure); }
      }
    }
    return pr;
  }

  //Is this slot value on k entered by hand (given)? Learning doesn't overrule it
  static bool Given(uint32_t k, uint32_t key, uint32_t val) {
    for (const Slot& sl : tree.nodes[k].slots) { if (sl.key == key && sl.val == val) { return sl.sure.Given(); } }
    return false;
  }

  /******************** RULES ***********************/
  /* Rules as data: if P then Q, with variables. Told (if a bird has wings, it can fly), a rule is a belief like any
     other (its sources, confidence, disputes); believed, one about a kind is kept in the dictionary as a rule slot
     on that kind (bird <rule: if(PRESENT(flying(?1(bird))), PRESENT(having(?1(bird), PLURAL(wing*))))>).
       if(Q, P)       as parsed: conclusion first. P may be several (and), either may be negated
       ?1(bird)       a variable: a noun phrase of P that Q refers back to (by it / they, or said again), typed by
                      its kind: matches a referent of that kind (Tweety) or a kind under it (a sparrow)
       ?1             an untyped variable: a one-letter word (if x is even, x is divisible by two)
       PLURAL(wing*)  a noun phrase Q doesn't refer to: a pattern, matching any of that kind (Tweety's wings, @4)
     can Q is taken as Q (PROBLEM: ability is more than doing). Applied forward to a fixed point (Infer): each way
     the premises match what's believed (facts, conclusions, the dictionary: Strength) gives the conclusion, with
     the rule and the matched premises as its reason. Said back with the variable named once: a bird flies if it
     has wings
     PROBLEM: no backward use yet (asking for a missing premise), no amounts (enough), no track record */
  static constexpr int RULE_ROUNDS = 6;  //rules on conclusions of rules, this deep
  static bool IsRule(uint32_t t) { return IsApp(t) && NodeOf(Head(t)) == CORE(if_) && Arity(t) == 2; }
  static bool IsVar(uint32_t t) {
    uint32_t h = IsApp(t, 1) ? Head(t) : t;
    return T(h).k == TK::Sym && !T(h).s && Name(h).starts_with("?");
  }
  static uint32_t VarType(uint32_t v) { return IsApp(v) ? NodeOf(Arg(v, 1)) : 0; }  //?1(bird) => bird
  static uint32_t VarId(uint32_t v) { return IsApp(v) ? Head(v) : v; }

  //can(flying(x)) => PRESENT(flying(x)): what something can do is taken as what it does (not(can(...)) too)
  static uint32_t Able(uint32_t t) {
    if (IsApp(t, 1) && NodeOf(Head(t)) == CORE(can)) { return Present(Arg(t, 1)); }
    if (IsApp(t, 1) && NodeOf(Head(t)) == CORE(not_)) { return Negated(Able(Arg(t, 1))); }
    return t;
  }

  /* A rule's premises, one by one: and(P1, P2), and an and in an argument (has wings and feathers => has wings, has
     feathers), each as able (can fly => flies) */
  static std::vector<uint32_t> Conjuncts(uint32_t t) {
    Term x = T(t);
    if (x.k != TK::App) { return {t}; }
    if (Name(x.args[0]) == "and" && BranchNodeOf(x.args[0]) == CORE(conjunction) && IsClause(t)) {
      std::vector<uint32_t> out;
      for (int i = 1; i < x.args.size(); i++) { for (uint32_t c : Conjuncts(x.args[i])) { out.push_back(c); } }
      return out;
    }
    if (x.args.size() == 2 && (IsTagSym(x.args[0]) || Name(x.args[0]) == "not")) {  //PRESENT(...), not(...)
      std::vector<uint32_t> out;
      for (uint32_t c : Conjuncts(x.args[1])) { out.push_back(Able(NoObject(MkApp(x.args[0], {c})))); }
      return out;
    }
    for (int i = 1; i < x.args.size(); i++) {  //having(x, and(A, B)) => having(x, A), having(x, B)
      uint32_t a = x.args[i];
      if (!IsApp(a) || NodeOf(Head(a)) != CORE(and_) || IsClause(a)) { continue; }
      std::vector<uint32_t> out;
      for (int j = 1; j <= Arity(a); j++) {
        std::vector<uint32_t> args(x.args.begin() + 1, x.args.end());
        args[i - 1] = Arg(a, j);
        for (uint32_t c : Conjuncts(MkApp(x.args[0], args))) { out.push_back(c); }
      }
      return out;
    }
    return {Able(NoObject(t))};
  }
  //PRESENT(having(x, no(PLURAL(wing)))) => PRESENT(not(having(x, PLURAL(wing)))): has no wings = does not have wings
  static uint32_t NoObject(uint32_t t) {
    if (!IsApp(t) || Arity(t) != 1 || !IsTagSym(Head(t))) { return t; }
    uint32_t c = Arg(t, 1);
    if (!IsApp(c) || Arity(c) != 2 || !IsVerb(Head(c))) { return t; }
    uint32_t o = Arg(c, 2);
    if (!IsApp(o) || Arity(o) != 1 || Name(Head(o)) != "no" || BranchNodeOf(Head(o)) != CORE(determiner)) { return t; }
    return MkApp(Head(t), {MkApp(W(CORE(not_)), {MkApp(Head(c), {Arg(c, 1), Arg(o, 1)})})});
  }
  //PRESENT(then(x)) => PRESENT(x)
  static uint32_t Unthen(uint32_t t) {
    if (!IsApp(t) || Arity(t) != 1) { return t; }
    if ((NodeOf(Head(t))) == CORE(then)) { return Arg(t, 1); }
    if (IsTagSym(Head(t)) && IsApp(Arg(t, 1), 1) && (NodeOf(Head(Arg(t, 1)))) == CORE(then)) { return MkApp(Head(t), {Arg(Arg(t, 1), 1)}); }
    return t;
  }
  static uint32_t Swap(uint32_t t, uint32_t from, uint32_t to) {
    if (t == from) { return to; }
    Term x = T(t);
    if (x.k != TK::App) { return t; }
    std::vector<uint32_t> a;
    for (int i = 1; i < x.args.size(); i++) { a.push_back(Swap(x.args[i], from, to)); }
    return MkApp(Swap(x.args[0], from, to), a);
  }
  static bool Has(uint32_t t, uint32_t sub) {
    if (t == sub) { return true; }
    Term x = T(t);
    for (uint32_t a : x.args) { if (Has(a, sub)) { return true; } }
    return false;
  }
  //Noun phrases of t that could be variables, in order: a(bird), PLURAL(wing*), x*
  static void Phrases(uint32_t t, std::vector<uint32_t>& out) {
    Term x = T(t);
    bool np = x.k == TK::App && x.args.size() == 2 && KindWord(t) && (Definiteness(Head(t)) == 'i' || HeadIs(t, "PLURAL"));
    bool letter = x.k == TK::Sym && !x.s && Name(t).size() == 2 && Name(t)[1] == '*' && std::isalpha((unsigned char)Name(t)[0]);
    if (np || letter) { AddNew(out, t); return; }
    for (int i = 1; i < x.args.size(); i++) { Phrases(x.args[i], out); }
  }
  //the X in t, for a(X) (or PLURAL(X): the Xs): a cat ... the cat. 0 if none
  static uint32_t TheOf(uint32_t t, uint32_t np) {
    Term x = T(t);
    if (x.k != TK::App) { return 0; }
    if (x.args.size() == 2 && Definiteness(x.args[0]) == 'd' && Name(x.args[0]) == "the" && KindWord(x.args[1]) && KindWord(x.args[1]) == KindWord(np)) { return t; }
    for (int i = 1; i < x.args.size(); i++) { if (uint32_t r = TheOf(x.args[i], np)) { return r; } }
    return 0;
  }
  //it / them in t (the pronouns a rule's conclusion refers back with)
  static uint32_t BackRef(uint32_t t, bool plural) {
    Term x = T(t);
    if (x.k == TK::Sym) {
      std::string n = tree.Name(NodeOf(t));
      return (plural ? n == "them" : n == "it") && BranchNodeOf(t) == CORE(pronoun) ? t : 0;
    }
    for (int i = 1; i < x.args.size(); i++) { if (uint32_t r = BackRef(x.args[i], plural)) { return r; } }
    return 0;
  }

  //A conditional (normal form) as a rule with variables, 0 if it isn't one
  uint32_t MakeRule(uint32_t t) {
    if (!IsRule(t)) { return 0; }
    uint32_t q = Unthen(Able(Unthen(Arg(t, 1)))), p = Unthen(Arg(t, 2));  //can(then(fly)): then inside can
    {  //its premises one by one, can as does: and(...) of them
      std::vector<uint32_t> ps = Conjuncts(p);
      p = ps.size() == 1 ? ps[0] : MkApp(W(CORE(and_)), ps);
    }
    std::vector<uint32_t> nps;
    Phrases(p, nps);
    int n = 0;
    {  //a bird can not fly if it has wings: the conclusion says it first, the premise refers back
      std::vector<uint32_t> qs;
      Phrases(q, qs);
      for (uint32_t np : qs) {
        if (T(np).k == TK::Sym || Has(p, np)) { continue; }
        uint32_t back = BackRef(p, HeadIs(np, "PLURAL"));
        if (!back) { continue; }
        p = Swap(p, back, np);
        nps.insert(nps.begin(), np);
      }
    }
    for (uint32_t np : nps) {
      bool letter = T(np).k == TK::Sym;
      bool plural = !letter && HeadIs(np, "PLURAL");
      uint32_t back = BackRef(q, plural), the = letter ? 0 : TheOf(q, np);
      if (the) { q = Swap(q, the, np); }  //if a dog sees a cat, it chases the cat
      else if (!letter && !Has(q, np) && !back) { continue; }  //wings: a pattern, not a variable
      if (the) { back = 0; }
      std::string name = "?" + std::to_string(++n);
      uint32_t k = letter ? 0 : KindWord(np);
      uint32_t v = k && NodeOf(k) ? MkApp(MkTag(name), {MkWord(T(k).v, T(k).s)}) : MkTag(name);
      p = Swap(p, np, v);
      q = Swap(q, np, v);
      if (back && !letter) { q = Swap(q, back, v); }
    }
    p = WithNames(p);
    q = Impersonal(WithNames(q));  //what's left of it (not a variable): if it rains => if it is raining
    std::vector<uint32_t> ps = Conjuncts(p);
    for (uint32_t& x : ps) { x = Impersonal(x); }
    p = ps.size() == 1 ? ps[0] : MkApp(W(CORE(and_)), ps);
    return MkApp(Head(t), {q, p});
  }
  //Names and the Xs put in as referents: if it rains, the ground is wet => wet(@4) (a rule about this situation)
  uint32_t WithNames(uint32_t t) {
    if (IsName(t)) { return Ref(Named(t)); }
    Term x = T(t);
    if (x.k != TK::App) { return t; }
    if (x.args.size() == 2 && Name(x.args[0]) == "the" && KindWord(x.args[1])) { return Resolve(t); }
    std::vector<uint32_t> a;
    for (int i = 1; i < x.args.size(); i++) { a.push_back(WithNames(x.args[i])); }
    return MkApp(x.args[0], a);
  }
  /*uint32_t WithNames(uint32_t t) {  //Names put in as referents: Tweety => @3 (a rule about one)
    if (IsName(t)) { return Ref(Named(t)); }
    Term x = T(t);
    if (x.k != TK::App) { return t; }
    std::vector<uint32_t> a;
    for (int i = 1; i < x.args.size(); i++) { a.push_back(WithNames(x.args[i])); }
    return MkApp(x.args[0], a);
  }*/

  //A rule as said: the variable named in the conclusion, it in the premises: a bird flies if it has wings
  static uint32_t RuleSaid(uint32_t rule) {
    uint32_t q = Arg(rule, 1), p = Arg(rule, 2);
    std::vector<uint32_t> vs;
    std::function<void(uint32_t)> vars = [&](uint32_t t) {
      if (IsVar(t)) { AddNew(vs, t); return; }
      for (uint32_t a : T(t).args) { vars(a); }
    };
    vars(p);
    for (uint32_t v : vs) {
      uint32_t k = VarType(v);
      uint32_t named = k ? AKind(k) : MkTag(Name(VarId(v)) == "?1" ? "x*" : Name(VarId(v)) == "?2" ? "y*" : "z*");  //letters are unknown words
      q = Swap(q, v, named);
      bool back = k && Has(Arg(rule, 1), v);  //said already, in the conclusion
      uint32_t the = MkApp(W(CORE(the)), {MkWord(T(KindWord(named)).v, T(KindWord(named)).s)});
      p = Swap(p, v, !back ? named : v == vs[0] ? W(CORE(it)) : the);  //if it sees the cat
    }
    return MkApp(Head(rule), {q, p});
  }

  //Believed rules: told ones, and the dictionary's (rule slots), with how sure
  std::vector<std::pair<uint32_t, Sure>> Rules() const {
    std::vector<std::pair<uint32_t, Sure>> out;
    for (const Fact& f : facts) { if (IsRule(f.term) && f.sure.Believed()) { out.push_back({f.term, f.sure}); } }
    uint32_t key = CORE(rule);
    for (int n = 1; key && n < tree.nodes.size(); n++) {
      if (!tree.nodes[n].live) { continue; }
      for (const Slot& sl : tree.nodes[n].slots) {
        if (sl.key != key || !sl.val || !sl.sure.Believed()) { continue; }
        bool told = false;
        for (const Fact& f : facts) { told |= f.term == sl.val; }
        if (!told) { out.push_back({sl.val, sl.sure}); }
      }
    }
    return out;
  }

  static bool IsNumeral(uint32_t t) {
    double v;
    return T(t).k == TK::Sym && !T(t).s && NumberToken(syms.Name(T(t).v), v);
  }
  //Is t (a referent, a kind's phrase, a word) of kind k?
  bool OfKind(uint32_t t, uint32_t k) const {
    if (uint32_t id = RefId(t)) { return id < ents.size() && ents[id].Kind() && tree.Is(ents[id].Kind(), k); }
    if (IsNumeral(t)) { return tree.Is(CORE(number_thing), k); }  //four: a number
    uint32_t w = KindWord(t);
    return w && NodeOf(w) && tree.Is(NodeOf(w), k);
  }

  //Are there as many in t as pattern pat asks for? Two dogs seen: one, two, not three; two days ago: only two
  mutable bool anyCount = false;  //for the while, any number does (Miscounted)
  bool EnoughOf(uint32_t pat, uint32_t t) const {
    const int n = IsApp(pat, 1) && !anyCount ? CountOf(Head(pat)) : 0, id = RefId(t);
    if (!n) { return true; }
    const int m = id && id < ents.size() ? ents[id].count : IsApp(t, 1) ? CountOf(Head(t)) : 0;
    const uint32_t k = NodeOf(KindWord(pat));
    return !m || (k && tree.Is(k, CORE(time_thing)) ? m == n : m >= n);
  }
  //What was told that's as pat says but for how many: PAST(seeing(@3, 2(PLURAL(dog)))), 0 if nothing
  uint32_t Miscounted(uint32_t pat) const {
    struct Any { bool& b; ~Any() { b = false; } } any{anyCount = true};
    const Fact* f = Like(pat);
    return f && f->sure.Believed() ? f->term : 0;
  }
  //Matches pattern pat against t, binding variables (b: variable => what it stands for)
  bool Unify(uint32_t pat, uint32_t t, std::map<uint32_t, uint32_t>& b) const {
    if (IsVar(pat)) {
      uint32_t id = VarId(pat);
      if (auto it = b.find(id); it != b.end()) { return it->second == t; }
      if (uint32_t k = VarType(pat); k && !OfKind(t, k)) { return false; }
      b[id] = t;
      return true;
    }
    if (pat == t) { return true; }
    if (uint32_t id = RefId(t); id && id < ents.size() && T(pat).k == TK::Sym && BranchNodeOf(pat) == CORE(pronoun) && ents[id].head == pat) { return true; }  //it rains: the weather's it
    Term x = T(pat);
    if (x.k == TK::App && x.args.size() == 2 && (Definiteness(x.args[0]) == 'i' || Name(x.args[0]) == "PLURAL") && KindWord(pat)) {
      if (!EnoughOf(pat, t)) { return false; }
      if (uint32_t id = RefId(t)) {  //wings: Tweety's wings (@4), described so or of that kind
        if (id >= ents.size()) { return false; }
        uint32_t k = NodeOf(KindWord(pat));
        return ents[id].head == pat || (k && ents[id].Kind() && tree.Is(ents[id].Kind(), k));
      }
      uint32_t w = KindWord(t), k = NodeOf(KindWord(pat));
      return w && k && NodeOf(w) && tree.Is(NodeOf(w), k);  //a sparrow for a bird
    }
    Term y = T(t);
    if (x.k != TK::App || y.k != TK::App || x.args.size() != y.args.size()) { return false; }
    for (int i = 0; i < x.args.size(); i++) { if (!Unify(x.args[i], y.args[i], b)) { return false; } }
    return true;
  }
  static uint32_t Subst(uint32_t t, const std::map<uint32_t, uint32_t>& b) {
    if (IsVar(t)) { auto it = b.find(VarId(t)); return it == b.end() ? t : it->second; }
    Term x = T(t);
    if (x.k != TK::App) { return t; }
    std::vector<uint32_t> a;
    for (int i = 1; i < x.args.size(); i++) { a.push_back(Subst(x.args[i], b)); }
    return MkApp(Subst(x.args[0], b), a);
  }
  static bool Ground(uint32_t t) {
    if (IsVar(t)) { return false; }
    for (uint32_t a : T(t).args) { if (!Ground(a)) { return false; } }
    return true;
  }
  //The first unbound variable of t, 0 if none
  static uint32_t Unbound(uint32_t t) {
    if (IsVar(t)) { return t; }
    for (uint32_t a : T(t).args) { if (uint32_t v = Unbound(a)) { return v; } }
    return 0;
  }

  //Each way rule's premises hold gives its conclusion (Derive), the matched premises its reason
  void Apply(uint32_t rule, Sure sure) {
    std::vector<uint32_t> prem;
    uint32_t p = Arg(rule, 2);
    if (BranchNodeOf(Head(p)) == CORE(conjunction) && NodeOf(Head(p)) == CORE(and_)) { for (int i = 1; i <= Arity(p); i++) { prem.push_back(Arg(p, i)); } }
    else { prem.push_back(p); }
    bool cneg = false;
    uint32_t concl = Positive(Arg(rule, 1), cneg);
    std::function<void(int, std::map<uint32_t, uint32_t>, std::vector<uint32_t>)> match = [&](int i, std::map<uint32_t, uint32_t> b, std::vector<uint32_t> used) {
      if (i == prem.size()) {
        uint32_t c = Subst(concl, b);
        if (!Ground(c)) { return; }
        if (HeadIs(c, "PRESENT") && Arity(c) == 1 && !used.empty() && !Generic(c)) {  //the wolf was hungry => wanted to eat
          bool past = true;
          for (uint32_t u : used) { bool n = false; past &= HeadIs(Positive(u, n), "PAST"); }
          if (past) { c = MkApp(MkTag("PAST"), {Arg(c, 1)}); }
        }
        for (uint32_t u : used) { if (u == c) { return; } }  //it would rest on itself
        Reason r;
        r.rule = rule;
        r.premises = used;
        r.sure = sure;
        r.against = cneg;
        Derive(c, r, Generic(c));
        return;
      }
      bool neg = false;
      uint32_t pp = Subst(Positive(prem[i], neg), b);
      std::vector<std::map<uint32_t, uint32_t>> found;
      for (const Fact& f : facts) {  //what's believed (or, negated, doubted) that fits
        if (neg ? !f.sure.Doubted() : !f.sure.Believed()) { continue; }
        std::map<uint32_t, uint32_t> b2 = b;
        bool past = HeadIs(pp, "PRESENT") && Arity(pp) == 1 && HeadIs(f.term, "PAST");  //a rule holds in the past too (the wolf was hungry)
        if (!Unify(past ? MkApp(Head(f.term), {Arg(pp, 1)}) : pp, f.term, b2)) { continue; }
        found.push_back(b2);
        match(i + 1, b2, [&] { auto u = used; u.push_back(neg ? Negated(f.term) : f.term); return u; }());
      }
      std::vector<uint32_t> cands;  //and what the dictionary says, of each referent or kind the variable could be
      if (Ground(pp)) { if (found.empty()) { cands.push_back(0); } }
      else if (uint32_t v = Unbound(pp); v && VarType(v)) {
        for (int id = FIRST_THING; id < ents.size(); id++) { if (OfKind(Ref(id), VarType(v))) { cands.push_back(Ref(id)); } }
        for (uint32_t k : kinds) { if (tree.Is(k, VarType(v))) { cands.push_back(AKind(k)); } }
      }
      for (uint32_t c : cands) {
        std::map<uint32_t, uint32_t> b2 = b;
        if (c) {
          uint32_t v = VarId(Unbound(pp));
          if (std::ranges::any_of(found, [&](auto& f) { return f.count(v) && f.at(v) == c; })) { continue; }  //a fact said so already
          b2[v] = c;
        }
        uint32_t g = Subst(pp, b2);
        if (!Ground(g) || Strength(g, neg) < MERGE_AT) { continue; }
        match(i + 1, b2, [&] { auto u = used; u.push_back(neg ? Negated(g) : g); return u; }());
      }
    };
    match(0, {}, {});
  }

  //A told rule: a belief, with its sources (Review keeps it in the dictionary once believed)
  void AddRule(uint32_t t) {
    uint32_t r = MakeRule(t);
    if (!r) { return; }
    Fact* f = nullptr;
    for (Fact& o : facts) { if (o.term == r) { f = &o; } }
    if (!f) {
      facts.push_back({r, true});
      f = &facts.back();
      uint32_t key = CORE(rule);
      for (int n = 1; n < tree.nodes.size(); n++) {  //the dictionary has it already
        for (const Slot& sl : tree.nodes[n].slots) { if (sl.key == key && sl.val == r) { f->known = sl.sure.lo; f->taught = true; f->given = sl.sure.Given(); } }
      }
    }
    Evidence(*f, speaker, false);
    bool neg = false;  //the opposite rule (birds with wings can't fly): this is word against it
    uint32_t opp = MkApp(Head(r), {Positive(Arg(r, 1), neg) == Arg(r, 1) ? Negated(Arg(r, 1)) : Positive(Arg(r, 1), neg), Arg(r, 2)});
    for (Fact& o : facts) { if (o.term == opp) { Evidence(o, speaker, true); } }
    for (Fact& o : facts) { if (o.term == opp) { for (const Just& j : o.just) { if (!j.against && j.source != speaker) { Evidence(*f, j.source, true); } } } }
    Review();
  }

  //A believed rule into the dictionary, on the kind its first variable is (rules about one, or untyped: not kept)
  static void TeachRule(uint32_t rule, Sure sure) {
    uint32_t k = 0;
    std::function<void(uint32_t)> find = [&](uint32_t t) {
      if (k) { return; }
      if (IsVar(t)) { k = VarType(t); return; }
      for (uint32_t a : T(t).args) { find(a); }
    };
    find(Arg(rule, 2));
    if (k && Ground(Named0(rule))) { tree.FillSlot(k, CORE(rule), rule, sure); }
  }
  //PROBLEM: a rule naming a referent (@3) can't be kept: referents are this conversation's
  static uint32_t Named0(uint32_t t) {
    if (RefId(t)) { return MkTag("?"); }
    if (IsVar(t)) { return MkTag("x"); }
    Term x = T(t);
    if (x.k != TK::App) { return t; }
    std::vector<uint32_t> a;
    for (int i = 1; i < x.args.size(); i++) { a.push_back(Named0(x.args[i])); }
    return MkApp(x.args[0], a);
  }

  //A bare yes (1) or no (0): yes, yes(), yes it does (yes(PRESENT(_(it)))). -1 if not
  static int YesNo(uint32_t t) {
    Term x = T(t);
    uint32_t h = x.k == TK::App ? x.args[0] : t;
    std::string w = tree.Name(NodeOf(h));
    if ((w != "yes" && w != "no") || (BranchNodeOf(h) != CORE(interjection) && x.k == TK::App)) { return -1; }  //no alone: read as the determiner
    if (x.k == TK::App && x.args.size() == 2 && !HasGap(x.args[1])) { return -1; }  //yes, the dog ran: said, not just yes
    if (x.k == TK::App && x.args.size() > 2) { return -1; }
    return w == "yes";
  }
  static bool HasGap(uint32_t t) {
    Term x = T(t);
    if (x.k == TK::Sym) { return !x.s && Name(t) == "_"; }
    for (uint32_t a : x.args) { if (HasGap(a)) { return true; } }
    return false;
  }

  /******************** TIMELINE ***********************/
  /* What happened keeps the order it was told in (Fact::when): a story's events in order. Questions about them match
     events by their shape (below) rather than term for term, as a particle or a tense can sit in different places
     (he blew the house down: down(PAST(blowing(he, the house))); which house was blown down: PAST(down(blowing(_),
     which(house)))). A question's wh word (which pig, who, what) is a variable bound by the matching event:
       which pig saved his brothers?       => The third pig.
       which house was blown down first?   => The first house.  (first / last: the earliest / latest match)
       what happened first? after the wolf blew the first house down? => that event, said
       where did the first pig run?        => To the second house.
     PROBLEM: told order is taken as time order: "before" clauses and flashbacks aren't placed yet (Context.h has a
     timeline with durations that could) */
  struct Shape {
    uint32_t verb = 0;                     //concept (happening: any event)
    std::vector<uint32_t> args;            //its arguments, in order (a passive's object may come last)
    std::vector<uint32_t> mods;            //adverbs and particles: down, could
    std::vector<std::pair<uint32_t, uint32_t>> pps;  //to(the second house): preposition concept, object
    bool neg = false;
    int order = 0;                         //first 1, last -1
    bool where = false;                    //where did it happen?
    bool any = false;                      //what happened? (happening): any event
    uint32_t rel = 0;                      //after / before this event: what happened after the wolf blew ...?
    int dir = 0;                           //after 1, before -1
  };
  static uint32_t WordNode(uint32_t t) { return T(t).k == TK::Sym ? NodeOf(t) : 0; }
  static bool Particle(uint32_t h) {  //down, up, away: an adverb that can also be a preposition
    uint32_t n = WordNode(h);
    if (!n) { return false; }
    for (uint32_t s : tree.SensesOf(tree.Name(n))) { if (IsAdverb(tree.senses[s].node)) { return true; } }
    return false;
  }
  static void Flatten(uint32_t t, Shape& s) {
    Term x = T(t);
    if (x.k != TK::App) { return; }
    uint32_t h = x.args[0];
    std::string hn = tree.Name(WordNode(h));
    if (x.args.size() == 2 && (IsTagSym(h) || Name(h) == "QUESTION")) { Flatten(x.args[1], s); return; }
    if (x.args.size() == 2 && (Name(h) == "not" || hn == "not")) { s.neg = !s.neg; Flatten(x.args[1], s); return; }
    if (IsVerb(h)) {
      s.verb = WordNode(h) ? WordNode(h) : h;
      s.any = hn == "happening";
      for (int i = 1; i < x.args.size(); i++) { s.args.push_back(x.args[i]); }
      return;
    }
    if (x.args.size() == 2 && IsClause(x.args[1])) {  //an adverb or modal on a clause: first(...), could(...), where(...)
      if (hn == "first") { s.order = 1; } else if (hn == "last") { s.order = -1; } else if (hn == "where") { s.where = true; }
      else { s.mods.push_back(WordNode(h) ? WordNode(h) : h); }
      Flatten(x.args[1], s);
      return;
    }
    if (x.args.size() == 3 && IsClause(x.args[1]) && IsClause(x.args[2]) && (hn == "after" || hn == "before")) {  //what happened after X?
      s.rel = x.args[2];
      s.dir = hn == "after" ? 1 : -1;
      Flatten(x.args[1], s);
      return;
    }
    if (x.args.size() == 3 && IsClause(x.args[1])) {  //to(running(x), y); down(blowing(_), which(house)): particle and object
      if (Particle(h) && IsApp(x.args[2]) && !IsClause(x.args[2]) && BranchNodeOf(Head(x.args[2])) != CORE(preposition)) {
        s.mods.push_back(WordNode(h));
        Flatten(x.args[1], s);
        s.args.push_back(x.args[2]);
        return;
      }
      s.pps.push_back({WordNode(h) ? WordNode(h) : h, x.args[2]});
      Flatten(x.args[1], s);
    }
  }
  static bool IsWhWord(uint32_t t) {
    uint32_t h = IsApp(t, 1) ? Head(t) : t;
    std::string w = tree.Name(WordNode(h));
    return w == "who" || w == "what" || w == "which" || w == "whom";
  }
  bool vague = false;  //someone may be whoever's asked about (Story: whose porridge did she eat?)
  static bool Living(uint32_t k) { return k && (tree.Is(k, CORE(person)) || tree.Is(k, CORE(animal))); }
  //in(@12, @19): what noun phrase n says that was told of as in / on thing id, 0 if nothing
  uint32_t HeldIn(uint32_t id, uint32_t n) const {
    std::function<uint32_t(uint32_t)> look = [&](uint32_t t) -> uint32_t {
      Term x = T(t);
      if (x.k != TK::App) { return 0; }
      uint32_t rest = 0;
      if (x.args.size() == 3 && BranchNodeOf(x.args[0]) == CORE(preposition) && RefId(x.args[2]) == id && RefId(x.args[1]) && ArgFits(n, x.args[1], rest)) { return t; }
      for (int i = 1; i < x.args.size(); i++) { if (uint32_t r = look(x.args[i])) { return r; } }
      return 0;
    };
    for (const Fact* f : Events()) { if (uint32_t r = look(f->term)) { return r; } }
    return 0;
  }
  //Does question argument p fit a, a told event's argument? wh: what a wh word stood for
  bool ArgFits(uint32_t p, uint32_t a, uint32_t& wh) const {
    if (Name(p) == "_" && T(p).k == TK::Sym) { return true; }  //blown down (by someone)
    uint32_t id = RefId(a);
    const Entity* e = id && id < ents.size() ? &ents[id] : nullptr;
    if (IsWhWord(p)) {
      std::string w = tree.Name(WordNode(IsApp(p) ? Head(p) : p));
      //if (w == "which" && !OfKind(a, NodeOf(KindWord(Arg(p, 1))))) { return false; }
      if (w == "which" || (w == "what" && IsApp(p))) {  //which bed, what bed: one of them (or of a kind not known, by its word)
        uint32_t rest = 0;
        if (!e ? !OfKind(a, NodeOf(KindWord(Arg(p, 1)))) : !ArgFits(Arg(p, 1), a, rest)) {
          uint32_t held = e ? HeldIn(id, Arg(p, 1)) : 0;  //which porridge was too cold? it, the bowl: the porridge in it
          if (!held) { return false; }
          wh = held;
          return true;
        }
      }
      //if (w == "who" && (!e || !(IsPerson(*e) || IsAnimal(*e)))) { return false; }
      if (w == "who" && (!e || !(Animate(*e) || (!e->Members().empty() && std::ranges::all_of(e->Members(), [&](uint32_t m) { return Animate(ents[m]); }))))) { return false; }  //a group, or of a kind not known
      wh = a;
      return true;
    }
    if (p == a) { return true; }
    if (vague && T(a).k == TK::Sym && tree.Name(WordNode(a)) == "someone") {  //someone has eaten my porridge: whoever's asked about, perhaps
      uint32_t pid = RefId(p);
      return pid ? Animate(ents[pid]) : IsName(p) || (KindWord(p) && Living(NodeOf(KindWord(p))));
    }
    if (IsApp(a, 2) && BranchNodeOf(Head(a)) == CORE(preposition) && !(IsApp(p, 2))) { return ArgFits(p, Arg(a, 1), wh); }  //in(@6, @7), the house in the forest: the house
    if (IsApp(p, 1) && tree.Name(WordNode(Head(p))) == "whose") {  //whose bone did the cat eat? a bone of someone's
      uint32_t rest = 0;
      if (!e || !(e->Owner() || (e->event && DoerOf(e->event))) || !ArgFits(Arg(p, 1), a, rest)) { return false; }
      wh = a;
      return true;
    }
    if (IsApp(p) && IsApp(a) && Arity(p) == 1 && Arity(a) == 1 && Head(p) == Head(a) && BranchNodeOf(Head(p)) == CORE(preposition)) {
      return ArgFits(Arg(p, 1), Arg(a, 1), wh);  //to(Mary): what did John give Mary? (gave Mary a book: to(@4), Parser.h SETTLING)
    }
    if (e) {
      if (IsName(p)) { return e->name && Name(e->name) == Name(p); }
      if (T(p).k == TK::Sym && BranchNodeOf(p) == CORE(pronoun)) { return true; }  //he, it: whoever it was
      Term x = T(p);
      if (x.k == TK::App && x.args.size() == 3 && BranchNodeOf(x.args[0]) == CORE(preposition)) {  //a house of bricks
        if (!ArgFits(x.args[1], a, wh)) { return false; }
        for (uint32_t tr : e->Traits()) {
          if (IsApp(tr) && Head(tr) == x.args[0]) { uint32_t w2 = 0; if (ArgFits(x.args[2], Arg(tr, 1), w2) || Arg(tr, 1) == x.args[2]) { return true; } }
        }
        return false;
      }
      uint32_t noun = x.k == TK::App && Arity(p) == 1 && (BranchNodeOf(Head(p)) == CORE(determiner) || IsNumeral(Head(p))) ? Arg(p, 1) : p;
      Desc d = Describe(noun);
      //if (!d.kind || !e->kind || !tree.Is(e->kind, d.kind)) { return false; }
      if (d.kind && e->Kind() ? !tree.Is(e->Kind(), d.kind) : !e->head || Describe(e->head).base != d.base) { return false; }  //a kind not known (zorp*): the same word
      if (d.ord && e->ord != d.ord) { return false; }
      if (d.plural != e->plural || !EnoughOf(p, a)) { return false; }
      for (uint32_t tr : d.traits) { if (!IsIn(tr, e->Traits())) { return false; } }
      return true;
    }
    if (IsClause(p) && IsClause(a)) { Shape q, f; Flatten(p, q); Flatten(a, f); return Fits(q, f, wh); }
    return CanonTerm(p) == CanonTerm(a);
  }
  //Does event f have question q's shape (wh: what q's wh word stood for)?
  bool Fits(const Shape& q, const Shape& f, uint32_t& wh) const {
    bool any = q.any;  //what happened? any event
    if (!any && q.verb != f.verb) { return false; }
    if (q.neg != f.neg) { return false; }
    for (uint32_t m : q.mods) { if (!IsIn(m, f.mods)) { return false; } }
    for (auto& [pr, o] : q.pps) {
      bool ok = false;
      for (auto& [fp, fo] : f.pps) { if (fp == pr && ArgFits(o, fo, wh)) { ok = true; break; } }
      if (!ok) { return false; }
    }
    if (any) { return true; }
    std::vector<bool> used(f.args.size(), false);  //each asked argument fits a different one of the event's
    for (uint32_t a : q.args) {
      if (Name(a) == "_" && T(a).k == TK::Sym) { continue; }
      bool ok = false;
      for (int i = 0; i < f.args.size() && !ok; i++) {
        if (used[i]) { continue; }
        uint32_t w = wh;
        if (ArgFits(a, f.args[i], w)) { used[i] = true; wh = w; ok = true; }
      }
      if (!ok) { return false; }
    }
    return true;
  }
  //Told events, believed, in timeline order
  std::vector<const Fact*> Events() const {
    std::vector<const Fact*> out;
    for (const Fact& f : facts) { if (!f.generic && f.when && f.Heard() && f.sure.Believed() && !IsRule(f.term) && !f.implied) { out.push_back(&f); } }  //not the telling of a story (LIFE)
    std::ranges::sort(out, [](const Fact* a, const Fact* b) { return a->when < b->when; });
    return out;
  }
  //The told events with q's shape, in order, with what the wh word stood for in each
  /* What hasn't happened, by how it's said (Parser.h PROSPECT): 1 it will, or is going to; 2 it was going to, whether or not
     it did; 0 neither. Mary will eat the apple: did she eat it? isn't answered by that */
  static int Ahead(uint32_t t) {
    std::string h = Name(Head(t));
    if (h == "QUESTION" && Arity(t) == 1) { return Ahead(Arg(t, 1)); }
    if (h == "FUTURE") { return 1; }
    uint32_t c = t;
    while (IsApp(c, 1) && !HeadIs(c, "PROSPECTIVE") && (c == t || BranchNodeOf(Head(c)) == CORE(adverb) || NodeOf(Head(c)) == CORE(not_))) { c = Arg(c, 1); }
    return IsApp(c) && HeadIs(c, "PROSPECTIVE") ? h == "PAST" ? 2 : 1 : 0;
  }
  //PRESENT(not(PROSPECTIVE(x))) as FUTURE(not(x)): he is going to eat, for what's asked of what he will do; any other as it is
  static uint32_t Will(uint32_t t) {
    if (!HeadIs(t, "PRESENT") || Ahead(t) != 1) { return t; }
    std::function<uint32_t(uint32_t)> off = [&](uint32_t c) { return HeadIs(c, "PROSPECTIVE") ? Arg(c, 1) : MkApp(Head(c), {off(Arg(c, 1))}); };
    return MkApp(MkTag("FUTURE"), {off(Arg(t, 1))});
  }
  std::vector<std::pair<const Fact*, uint32_t>> Matching(uint32_t q, Shape& s) const {
    Flatten(q, s);
    std::vector<std::pair<const Fact*, uint32_t>> out;
    const int ahead = Ahead(q);
    for (const Fact* f : Events()) {
      if (Ahead(f->term) != ahead) { continue; }  //will do is not did
      Shape fs;
      Flatten(f->term, fs);
      uint32_t wh = 0;
      if (Fits(s, fs, wh)) { out.push_back({f, wh && AsksWhich(q) ? InWhich(wh, *f) : wh}); }
    }
    return out;
  }
  static bool AsksWhich(uint32_t t) { return IsApp(t) ? std::ranges::any_of(T(t).args, AsksWhich) : IsWhWord(t) && tree.Name(WordNode(t)) == "which"; }
  //Which porridge was too cold: the porridge was in one bowl, then in another: when f was so, the one in the middle bowl. Else wh as it is
  uint32_t InWhich(uint32_t wh, const Fact& f) const {
    const uint32_t id = RefId(wh);
    if (!id) { return wh; }
    std::set<uint32_t> ins;
    uint32_t last = 0;
    std::function<void(uint32_t, bool)> look = [&](uint32_t t, bool before) {
      const Term x = T(t);
      if (x.k != TK::App) { return; }
      if (x.args.size() == 3 && BranchNodeOf(x.args[0]) == CORE(preposition) && RefId(x.args[1]) == id && RefId(x.args[2])) { ins.insert(x.args[2]); if (before) { last = t; } }
      for (size_t i = 1; i < x.args.size(); i++) { look(x.args[i], before); }
    };
    for (const Fact* e : Events()) { look(e->term, e->when <= f.when); }
    return ins.size() > 1 && last ? last : wh;
  }

  /* Who did it, asked of a change only told as happening (who broke the chair? the chair broke): whoever did something
     with the thing just before, 0 if no one did */
  uint32_t MadeSo(const Shape& q) const {
    if (q.args.size() != 2 || q.neg || !IsWhWord(q.args[0]) || IsWhWord(q.args[1]) || tree.Name(WordNode(IsApp(q.args[0]) ? Head(q.args[0]) : q.args[0])) != "who") { return 0; }
    std::vector<const Fact*> ev = Events();
    for (size_t i = 0; i < ev.size(); i++) {
      Shape f;
      Flatten(ev[i]->term, f);
      uint32_t wh = 0, thing = f.args.empty() ? 0 : RefId(f.args[0]);
      if (f.verb != q.verb || f.neg || f.args.size() != 1 || !thing || !ArgFits(q.args[1], f.args[0], wh)) { continue; }
      for (int j = (int)i - 1; j >= 0 && j >= (int)i - STIRRED_BACK; j--) {
        bool n = false;
        uint32_t c = Untensed(ev[j]->term, n), a = Agent(c);
        if (ev[j]->line == ev[i]->line && !n && a && a != thing && Animate(a) && HasRef(c, thing)) { return Ref(a); }
      }
    }
    return 0;
  }

  //Where whoever did f was just before (in(@25)), by what they did in or on something: 0 if nothing says
  uint32_t PlaceBefore(const Fact* f) const {
    bool n = false;
    uint32_t who = Agent(Untensed(f->term, n));
    std::vector<const Fact*> ev = Events();
    int at = std::ranges::find(ev, f) - ev.begin();
    for (int j = at - 1; who && j >= 0 && j >= at - STIRRED_BACK; j--) {
      Shape s;
      Flatten(ev[j]->term, s);
      if (s.neg || ev[j]->line != f->line || s.args.empty() || RefId(s.args[0]) != who) { continue; }
      for (auto& [pr, o] : s.pps) {
        if (pr == CORE(in_place) || pr == CORE(on_place)) { return MkApp(NodeWord(pr), {o}); }
      }
    }
    return 0;
  }

  /******************** TRUST ***********************/
  /* What people make of one another's word, and what comes of it. Each is a way one thing rests on another (Grounds), used
     like any other: by why-questions, by what a story teaches (MORALS: Ways), and by what's imagined away.
       there was no wolf         none of that kind was about, back to what one last did and until one comes: so what
                                 someone said a wolf was doing then wasn't so (Denied). Whoever tells it all is believed
                                 over what they only say someone in it said (Outrank)
       he shouted that one was   going on before his eyes, and not so: he knew, so a lie (WORLDS Lying)
       they didn't believe him   because of what he had said that wasn't so
       they didn't help him      because they didn't believe him
       the wolf ate the sheep    because of the help there would have been, too
       the boy cried             because of the harm just before, to him or to what's his or he watched over
     PROBLEM: what isn't so is only learned of by being told there's none of a kind, or told the opposite; not by looking
     PROBLEM: trust is all or nothing here, and per claim (Belief.h has ranges for who it talks to): one lie long ago
     counts as much as two just now */
  //What kind t says there was none of (existing(no(wolf))), 0 if it doesn't; at: where, if said
  uint32_t NoneOf(uint32_t t, uint32_t& at) const {
    if (uint32_t id = RefId(t)) { at = id; return 0; }
    Term x = T(t);
    if (x.k != TK::App) { return 0; }
    if (IsClause(t) && !IsTagSym(x.args[0]) && IsVerb(x.args[0]) && NodeOf(x.args[0]) != CORE(being) && NodeOf(x.args[0]) != CORE(existing)) { return 0; }  //no wolf ran
    if (x.args.size() == 2 && NodeOf(x.args[0]) == CORE(no_determiner)) { return NodeOf(KindWord(x.args[1])); }
    uint32_t k = 0;
    for (size_t i = 1; i < x.args.size(); i++) { if (uint32_t n = NoneOf(x.args[i], at)) { k = n; } }
    return k;
  }
  //Is fact f known only by what someone in it is told to have said (the wolf was chasing the sheep: the boy shouted so)?
  bool OnlySaid(const Fact& f) const {
    if (f.just.empty() || f.generic) { return false; }
    const uint32_t c = Untensed0(f.term);
    return std::ranges::all_of(f.just, [&](const Just& j) {
      return !heardFrom.contains(j.source) && std::ranges::any_of(facts, [&](const Fact& g) { uint32_t claim = 0; return !g.generic && g.line == f.line && Claim(g, claim) == j.source && Untensed0(claim) == c; });
    });
  }
  //Is f what someone said was so?
  bool Claimed(const Fact& f) const {
    const uint32_t c = Untensed0(f.term);
    return std::ranges::any_of(facts, [&](const Fact& g) { uint32_t claim = 0; return !g.generic && g.line == f.line && Claim(g, claim) && Untensed0(claim) == c; });
  }
  //The told fact by which claim, said on line then, wasn't so: there was none of a kind in it. nullptr if none
  const Fact* Denied(uint32_t claim, int l, int when) const {
    const std::vector<uint32_t> in = RefsIn(claim);
    for (const Fact& g : facts) {
      if (g.generic || !g.when || g.line != l || !g.Heard() || !g.sure.Believed() || Ahead(g.term)) { continue; }
      uint32_t at = 0, k = NoneOf(g.term, at);
      if (!k || (at && !HasRef(claim, at)) || std::ranges::none_of(in, [&](uint32_t id) { return ents[id].Kind() && tree.Is(ents[id].Kind(), k); })) { continue; }
      const int lo = std::min(when, g.when), hi = std::max(when, g.when);
      const bool came = std::ranges::any_of(facts, [&](const Fact& f) {  //one did something meanwhile, and not only by someone's word
        if (f.generic || f.line != l || f.when <= lo || f.when >= hi || !f.Heard() || !f.sure.Believed() || OnlySaid(f)) { return false; }
        uint32_t a = Agent(VerbClause(f.term));
        return a && ents[a].Kind() && tree.Is(ents[a].Kind(), k);
      });
      if (!came) { return &g; }
    }
    return nullptr;
  }
  //Is claim of what's going on as it's said, where who could see it: they'd know (the wolf is chasing the sheep; not the dog barked)
  bool Before(uint32_t who, uint32_t claim, int l, int when) const {
    uint32_t t = claim, pl = 0;
    bool neg = false, going = false;
    for (Term x = T(t); x.k == TK::App && x.args.size() == 2 && (IsTagSym(x.args[0]) || NodeOf(x.args[0]) == CORE(not_)); x = T(t)) { going |= Name(x.args[0]) == "PROGRESSIVE"; t = x.args[1]; }
    const uint32_t v = VerbClause(t) ? HeadNode(VerbClause(t)) : 0;
    if (!going && v != CORE(being) && v != CORE(existing)) { return false; }
    const uint32_t c = Untensed(claim, neg);
    if (Puts(c, pl, neg)) { return false; }  //somewhere: were they there?
    return Perceives(who, {c, false, when, claim}, Real(l));
  }
  //Told by whoever tells it all (speaker) that there was none, or that it wasn't so: over a word they only passed on
  void Outrank() {
    for (size_t i = 0; i < facts.size(); i++) {
      if (facts[i].generic || !facts[i].when || facts[i].line != line || !OnlySaid(facts[i]) || !Denied(facts[i].term, line, facts[i].when)) { continue; }
      facts[i].just.clear();
      Evidence(facts[i], speaker, true);
      Review();
    }
  }
  //What who said to by (or to no one named) before when that wasn't so: each the claim, and what shows it if that was told
  std::vector<std::vector<uint32_t>> Falsehoods(uint32_t who, uint32_t by, int l, int when, bool lies = false) const {
    std::vector<std::vector<uint32_t>> out;
    for (const Fact& f : facts) {
      uint32_t claim = 0;
      if (f.generic || f.line != l || !f.when || f.when >= when || Claim(f, claim) != who) { continue; }
      const uint32_t c = VerbClause(Untensed0(f.term)), to = Arity(c) == 3 ? RefId(Arg(c, 2)) : 0;
      if (by && to && to != by && !Among(to, by) && !Among(by, to)) { continue; }
      const bool lie = Lying(who, claim, l, f.when);
      const Fact* d = Denied(claim, l, f.when);
      bool neg = false;
      const int h = d || lie || lies ? -1 : Holds(Untensed(claim, neg), Real(l));
      if (!lie && (lies || (!d && (h < 0 || (h == 1) != neg)))) { continue; }
      out.push_back(d ? std::vector<uint32_t>{f.term, d->term} : std::vector<uint32_t>{f.term});
    }
    return out;
  }
  //Does x have thing, or was told looking after it (watched the sheep)
  bool Minds(uint32_t x, uint32_t thing, const Fact& before) const {
    if (thing == x || ents[thing].Owner() == x) { return true; }
    return std::ranges::any_of(facts, [&](const Fact& g) {
      bool neg = false, near = false;
      if (g.generic || g.line != before.line || !g.when || g.when >= before.when) { return false; }
      const uint32_t c = VerbClause(Told(g, neg, near));
      return c && !neg && Arity(c) == 2 && Agent(c) == x && RefId(Arg(c, 2)) == thing && tree.Flag(NodeOf(Head(c)), "minds");
    });
  }
  //What's harmed in told fact f (someone, or an animal), 0 if nothing is
  uint32_t Harmed(const Fact& f) const {
    bool neg = false, near = false;
    if (f.generic || !f.when || !f.Heard()) { return 0; }
    const uint32_t c = Told(f, neg, near);
    return neg || near || AimOf(c) || Ahead(f.term) ? 0 : Victim(c);
  }
  //The ways told fact f rests on what people made of one another: each way what it took, all of it
  std::vector<std::vector<uint32_t>> Grounds(const Fact& f) const {
    std::vector<std::vector<uint32_t>> out;
    bool neg = false, near = false;
    if (f.generic || !f.when || !f.Heard()) { return out; }
    if (uint32_t x = MoodOf(f); x && Unhappy(f.term) ) {  //sad: what had come of them, not chosen (brought about: told why)
      const Fact* last = nullptr;
      for (const Fact& e : facts) {
        bool en = false, er = false;
        if (e.generic || e.line != f.line || !e.when || e.when >= f.when || !e.Heard() || (last && last->when > e.when) || Agent(Told(e, en, er)) != x) { continue; }
        if (std::ranges::any_of(causes, [&](const auto& k) { return k.first == e.term && std::ranges::none_of(k.second, [&](uint32_t w) { return AimOf(Untensed0(w)); }); })) { last = &e; }  //not what they did for an aim
      }
      if (last) { out.push_back({last->term}); }
      return out;
    }
    const uint32_t c = VerbClause(Told(f, neg, near)), v = c ? NodeOf(Head(c)) : 0, a = c ? Agent(c) : 0;
    uint32_t b = c && Arity(c) >= 2 ? RefId(Arg(c, 2)) : 0;
    if (!v || !a || near) { return out; }
    if (neg && v == CORE(believing)) {
      uint32_t w = 0, p = 0;
      if (!b && Arity(c) == 2 && IsClause(Arg(c, 2))) {  //did not believe that a wolf was there: whoever said so
        for (const Fact& g : facts) { if (!g.generic && g.line == f.line && g.when < f.when && (p = 0, w = Claim(g, p)) && Untensed0(p) == Untensed0(Arg(c, 2))) { b = w; } }
      }
      return b ? Falsehoods(b, a, f.line, f.when) : out;
    }
    if (neg && b && Benefits(c)) {
      for (const Fact& g : facts) {
        bool gn = false, gr = false;
        if (g.generic || g.line != f.line || !g.when || g.when >= f.when || !g.Heard()) { continue; }
        const uint32_t gc = VerbClause(Told(g, gn, gr));
        if (gn && gc && NodeOf(Head(gc)) == CORE(believing) && Agent(gc) == a && Arity(gc) == 2 && RefId(Arg(gc, 2)) == b) { out.push_back({g.term}); }
      }
      return out;
    }
    const Prop* fl = neg ? nullptr : tree.PropOf(v, "feels");
    if (fl && !fl->words.empty() && fl->words[0] == "sad") {
      const Fact* last = nullptr;
      for (const Fact& g : facts) { if (uint32_t h = Harmed(g); h && g.line == f.line && g.when < f.when && Minds(a, h, g) && (!last || g.when > last->when)) { last = &g; } }
      if (last) { out.push_back({last->term}); }
    }
    return out;
  }
  //The help that didn't come, told before harm f: to who's harmed, or who minds what is
  std::vector<uint32_t> Unhelped(const Fact& f) const {
    std::vector<uint32_t> out;
    const uint32_t h = Harmed(f);
    for (const Fact& g : facts) {
      bool neg = false, near = false;
      if (!h || g.generic || g.line != f.line || !g.when || g.when >= f.when || !g.Heard()) { continue; }
      const uint32_t c = VerbClause(Told(g, neg, near)), to = c && neg && Benefits(c) && Arity(c) >= 2 ? RefId(Arg(c, 2)) : 0;
      if (to && Minds(to, h, f)) { out.push_back(g.term); }
    }
    return out;
  }

  /******************** MORALS ***********************/
  /* What a story teaches: beliefs about how to behave, reasoned out from how it turned out. No list of lessons: each is
     a meaning made of the story's own facts and said like any other. Asked for one, it thinks:
       1 whose outcome wasn't as expected?   a view someone held and it went otherwise (he did not believe a mouse could
                                             help; laughed at the tortoise because it was slow: then it won); what went
                                             well or badly for someone (EMOTIONS, moods told, good done to them); those
                                             alike who ended otherwise (two houses blown down, the third not)
       2 what brought it about?              the ways each event rests on others (Ways: IMAGINING's Supports, and what
                                             people do back), a cause being what, imagined away, takes it along (Without)
       3 what did someone choose there?      an act of theirs, on purpose, that did something to someone; or what only
                                             the one who ended well did
       4 what's the rule?                    its reason generalized, not the act (General): whoever did it is you, whoever
                                             it was done to someone, with only the quality it rested on (slow); the act
                                             climbs to what it had in common with what came back (let go, gave: helping;
                                             ate, sat in, slept in, all of someone's things: using)
     Each keeps the facts it came from, and how sure: surer the later its outcome (what a story comes to is what it's told
     for) and the more ways lead to it, stories told before included.
     PROBLEM: a choice about no one else (slept in a race, walked into a net) is left out unless those alike chose otherwise
     PROBLEM: acts climb by the dictionary's flags (benefits, harm), and to using for someone's things, not yet by whatever
     class still explains the outcome; a house of bricks isn't seen as more work unless it's told
     Lies and things left undone, followed as far as they lead (Lied, Left: the boy who cried wolf, for want of a nail)
     PROBLEM: greed and haste need links it doesn't have */
  struct Moral {
    uint32_t term = 0;              //the belief: should(not(at(laughing(you), someone)))
    std::vector<uint32_t> why;      //the facts it came from: the choice or view, then the outcome
    float w = 0;
    bool operator==(const Moral&) const = default;
    //std::string key, low, high;     //the lesson; the qualities it names (Data/morals.txt, until 2026-12-24)
  };
  struct Deed { uint32_t doer = 0, to = 0; const Fact* fact = nullptr; };  //good done to someone
  static inline std::function<std::string(uint32_t)> moralSaid;  //a moral said (TAI.h: Speak.h)
  //Its low (or high) quality on scale-like classes: a trait of x flagged so, 0 if none
  uint32_t TraitAt(uint32_t x, const char* end, uint32_t scale = 0) const {
    for (uint32_t tr : ents[x].Traits()) {
      uint32_t n = NodeOf(tr);
      if (n && tree.Flag(n, end) && !tree.Is(n, CORE(mood)) && (!scale || tree.nodes[n].parent == scale)) { return n; }
    }
    for (const Fact& f : facts) {  //the tortoise was (very) slow
      bool neg = false;
      uint32_t c = f.generic || !f.Heard() || !f.sure.Believed() ? 0 : Untensed(f.term, neg);
      if (!c || neg || !IsApp(c) || Arity(c) != 2 || NodeOf(Head(c)) != CORE(being) || RefId(Arg(c, 1)) != x) { continue; }
      uint32_t a = Arg(c, 2);
      while (IsApp(a, 1)) { a = Arg(a, 1); }
      uint32_t n = NodeOf(a);
      if (n && tree.Flag(n, end) && !tree.Is(n, CORE(mood)) && IsAdjective(n) && (!scale || tree.nodes[n].parent == scale)) { return n; }
    }
    return 0;
  }
  static bool Holds(uint32_t v) { return v == CORE(thinking) || v == CORE(believing); }
  std::string AdjWord(uint32_t n) const { return n ? syms.Name(tree.senses[tree.nodes[n].name].sym) : ""; }
  std::vector<Deed> Deeds(const std::vector<const Fact*>& ev) const {
    std::vector<Deed> out;
    for (const Fact* f : ev) {
      bool neg = false;
      uint32_t c = VerbClause(f->term), a = c ? Agent(c) : 0;
      Untensed(f->term, neg);
      const std::string tag = Name(Head(f->term));
      if (!a || neg || !Animate(ents[a]) || tag == "FUTURE" || tag == "COMMAND" || tag == "QUESTION") { continue; }  //asked for or promised: not done yet
      uint32_t v = NodeOf(Head(c));
      bool good = Benefits(c) || tree.Flag(v, "prevents"), thanks = v == CORE(thanking);
      if (v == CORE(being) && Arity(c) == 2 && NodeOf(Arg(c, 2))) { uint32_t q = NodeOf(Arg(c, 2)), p = tree.nodes[q].parent; good = tree.Flag(q, "high") && tree.Name(p) == "kindness"; }
      if (!good && !thanks) { continue; }
      for (uint32_t id : RefsIn(f->term)) {
        if (id == a || !Animate(ents[id])) { continue; }
        out.push_back(thanks ? Deed{id, a, f} : Deed{a, id, f});
        break;
      }
    }
    return out;
  }
  static std::vector<uint32_t> RefsIn(uint32_t t) {
    std::vector<uint32_t> out;
    std::function<void(uint32_t)> in = [&](uint32_t u) {
      if (uint32_t id = RefId(u)) { out.push_back(id); return; }
      Term x = T(u);
      if (x.k == TK::App) { for (uint32_t a : x.args) { in(a); } }
    };
    in(t);
    return out;
  }
  //A thing or person of the story as anyone's: those in as by their role, other people someone, things by their kind
  uint32_t General(uint32_t t, const std::map<uint32_t, uint32_t>& as) const {
    if (uint32_t id = RefId(t)) {
      if (auto it = as.find(id); it != as.end()) { return it->second; }
      if (Animate(id)) { return W(CORE(someone)); }
      uint32_t k = ents[id].Kind() ? W(ents[id].Kind()) : ents[id].head ? ents[id].head : W(CORE(thing));
      if (ents[id].plural) { k = MkApp(MkTag("PLURAL"), {k}); }
      if (uint32_t o = ents[id].Owner(); o && Animate(o)) { auto it = as.find(o); return MkApp(MkTag("POSSESSIVE"), {it != as.end() ? it->second : W(CORE(someone)), k}); }
      return ents[id].plural ? k : MkApp(Word("a", "determiner"), {k});
    }
    Term x = T(t);
    if (x.k != TK::App) { return t; }
    if (x.args.size() == 2 && TimePhrase(x.args[0])) { return General(x.args[1], as); }  //once upon a time
    std::vector<uint32_t> a;
    for (int i = 1; i < x.args.size(); i++) { a.push_back(General(x.args[i], as)); }
    return MkApp(General(x.args[0], as), a);
  }
  static bool TimePhrase(uint32_t h) { return T(h).k == TK::Sym && Name(h).find("upon a time") != std::string::npos; }
  static uint32_t Should(uint32_t c, bool n) { return MkApp(W(CORE(should)), {n ? Negated(c) : c}); }
  static uint32_t Someone(uint32_t q) { return q ? MkApp(W(q), {W(CORE(someone))}) : W(CORE(someone)); }
  static uint32_t Is(uint32_t who, uint32_t q) { return MkApp(MkTag("PRESENT"), {MkApp(W(CORE(being)), {who, W(q)})}); }
  static uint32_t They() { return Word("they", "pronoun"); }
  //The other end of low quality q's scale: what x is told to be there, else the scale's high word
  uint32_t HighOf(uint32_t x, uint32_t q) const {
    if (uint32_t h = TraitAt(x, "high", tree.nodes[q].parent)) { return h; }
    for (uint32_t n = 1; n < tree.nodes.size(); n++) { if (tree.nodes[n].parent == tree.nodes[q].parent && tree.Flag(n, "high")) { return n; } }
    return 0;
  }
  //Is clause c done by whoever it was: someone has eaten my porridge
  static bool Nobody(uint32_t c) { uint32_t vc = VerbClause(c); return vc && Arity(vc) && NodeName(Arg(vc, 1)) == "someone"; }
  //Whom event c is done to, or whose thing it's done with (eating(@13, @19), the bear's; at(laughing(@5), @6)), 0 if no one; th: the thing
  uint32_t Touches(uint32_t t, uint32_t doer, uint32_t* th = nullptr) const {
    for (uint32_t id : RefsIn(t)) {
      if (id == doer) { continue; }
      if (Animate(id)) { return id; }
      if (uint32_t o = ents[id].Owner(); o && o != doer && Animate(o)) { if (th) { *th = id; } return o; }
    }
    return 0;
  }
  /* What event f rests on, each way apart (2): as far as IMAGINING knows, and what people do back: good to who did them
     good, harm to who meant harm; someone sad of what was done with their things, and whoever did it afraid of them */
  std::vector<std::vector<uint32_t>> Ways(const Fact& f, const std::vector<const Fact*>& ev, const std::vector<Deed>& deeds) const {
    std::vector<std::vector<uint32_t>> out = Supports(f);
    bool neg = false, near = false;
    uint32_t c = Told(f, neg, near), a = Agent(c), v = Victim(c);
    for (const Deed& d : deeds) {
      for (const Deed& e : deeds) { if (d.fact == &f && e.fact->when < f.when && e.doer == d.to && e.to == d.doer) { out.push_back({e.fact->term}); } }
    }
    if (a && v && !neg) {  //harm done back
      for (const Fact* e : ev) { bool en = false; uint32_t ec = Untensed(e->term, en); if (!en && e->when < f.when && !AimOf(ec) && Agent(ec) == v && Victim(ec) == a) { out.push_back({e->term}); } }
    }
    if (a && v && !neg) { for (const Goal& g : Goals(v)) { if (g.line == f.line && g.when < f.when && Victim(g.aim)) { out.push_back({g.fact}); } } }
    if (v && !neg && (!a || a == v)) {  //died, and no one did it: what they had just done
      const Fact* last = nullptr;
      for (const Fact* e : ev) { bool en = false; if (e->when < f.when && Agent(Untensed(e->term, en)) == v && !en) { last = e; } }
      if (last) { out.push_back({last->term}); }
    }
    for (std::vector<uint32_t>& g : Grounds(f)) { out.push_back(g); }  //TRUST
    if (const std::vector<uint32_t> un = Unhelped(f); !un.empty()) {  //and no help came: every way needs that too
      if (out.empty()) { out.push_back({}); }
      for (std::vector<uint32_t>& o : out) { o.insert(o.end(), un.begin(), un.end()); }
    }
    if (const uint32_t o = Neglected(f)) { out.push_back({o}); }
    if (const uint32_t o = Before1(f)) { out.push_back({o}); }
    if (uint32_t x = MoodOf(f); x && Unhappy(f.term)) {
      for (const Fact* e : ev) {
        bool en = false;
        uint32_t ec = Untensed(e->term, en), d = Agent(ec), th = 0;
        if (en || e->when >= f.when || (!d && !Nobody(ec)) || !Uses(ec)) { continue; }
        uint32_t y = Touches(ec, d, &th);
        if (th && (y == x || Among(y, x) || d == x)) { out.push_back({e->term}); }
        else if (!th && y == x && d != x && !Deed1(e, deeds)) { out.push_back({e->term}); }  //laughed at him
      }
    }
    return out;
  }
  /* What wasn't done to a thing, told before something came to it (he did not fix the shoe. the horse lost the shoe): told
     because it mattered, or why tell what wasn't done? The latest such, 0 if none */
  uint32_t Neglected(const Fact& f) const {
    bool neg = false, near = false;
    const uint32_t c = VerbClause(Told(f, neg, near)), v = c ? NodeOf(Head(c)) : 0;
    if (!v || neg || v == CORE(being) || AimOf(c)) { return 0; }
    const Fact* last = nullptr;
    for (uint32_t id : RefsIn(c)) {
      if (Animate(id) || Agent(c) == id) { continue; }
      for (const Fact& g : facts) {
        bool gn = false, gr = false;
        if (g.generic || g.line != f.line || !g.when || g.when >= f.when || !g.Heard() || (last && last->when > g.when)) { continue; }
        const uint32_t gc = VerbClause(Told(g, gn, gr));
        if (gn && gc && Animate(Agent(gc)) && Deliberate(gc) && Arity(gc) == 2 && RefId(Arg(gc, 2)) == id && Head(gc) != Head(c)) { last = &g; }
      }
    }
    return last ? last->term : 0;
  }
  //The event told before that cause f is, said again (because it had lost the shoe; because the horse fell), 0 if none
  uint32_t Before1(const Fact& f) const {
    if (std::ranges::none_of(causes, [&](const auto& k) { return std::ranges::contains(k.second, f.term); })) { return 0; }
    auto event = [&](const Fact& g, bool& n) {
      bool near = false;
      uint32_t t = Told(g, n, near);
      while (IsApp(t, 1) && HeadIs(t, "PERFECT")) { t = Arg(t, 1); }
      return VerbClause(t);
    };
    bool fn = false;
    const uint32_t c = event(f, fn);
    uint32_t out = 0;
    for (const Fact& g : facts) {
      bool gn = false;
      if (c && !g.generic && g.line == f.line && g.when && g.when < f.when && g.Heard() && g.term != f.term && event(g, gn) == c && gn == fn) { out = g.term; }
    }
    return out;
  }
  static bool Deed1(const Fact* e, const std::vector<Deed>& deeds) { return std::ranges::any_of(deeds, [&](const Deed& d) { return d.fact == e; }); }
  //Is clause c something done, not said, thought or done for someone
  static bool Uses(uint32_t c) {
    uint32_t vc = VerbClause(c), v = vc ? NodeOf(Head(vc)) : 0;
    return v && !Holds(v) && v != CORE(saying) && !Benefits(vc) && v != CORE(seeing) && !tree.Flag(v, "state");
  }
  uint32_t MoodOf(const Fact& f) const {
    bool n = false;
    uint32_t c = f.generic || !f.sure.Believed() ? 0 : Untensed(f.term, n), x = c && !n && IsApp(c, 2) ? RefId(Arg(c, 1)) : 0;
    if (!x || !Animate(x) || (NodeOf(Head(c)) != CORE(being) && NodeOf(Head(c)) != CORE(becoming))) { return 0; }
    uint32_t a = Arg(c, 2);
    while (IsApp(a, 1)) { a = Arg(a, 1); }
    return NodeOf(a) && tree.Is(NodeOf(a), CORE(mood)) ? x : 0;
  }
  //What goes when c is imagined away: all that rests on it every way it's known to (a cause: 2)
  static std::set<uint32_t> Without(std::set<uint32_t> gone, const std::vector<std::pair<const Fact*, std::vector<std::vector<uint32_t>>>>& ways) {
    for (bool more = true; more;) {
      more = false;
      for (auto& [f, ws] : ways) {
        if (ws.empty() || gone.contains(f->term)) { continue; }
        if (std::ranges::all_of(ws, [&](const std::vector<uint32_t>& w) { return std::ranges::any_of(w, [&](uint32_t t) { return gone.contains(t); }); })) { gone.insert(f->term); more = true; }
      }
    }
    return gone;
  }
  std::vector<Moral> Morals(int l = -1) const {
    std::vector<const Fact*> ev = Events();
    if (l < 0) { for (const Fact* f : ev) { l = std::max(l, f->line); } }  //the last story told
    std::erase_if(ev, [&](const Fact* f) { return f->line != l; });
    std::vector<Moral> out;
    if (ev.empty()) { return out; }
    const float span = std::max(1, ev.back()->when - ev[0]->when);
    auto late = [&](const Fact* f) { return (f->when - ev[0]->when) / span; };  //0 the start .. 1 the end
    auto add = [&](uint32_t t, std::vector<uint32_t> why, float w) {
      for (Moral& o : out) { if (o.term == t) { if (w > o.w) { o.why = why; } o.w = std::max(o.w, w) + 0.05f; return; } }  //shown again
      out.push_back({t, why, w});
    };
    const uint32_t you = W(CORE(you)), some = W(CORE(someone));
    const std::vector<Deed> deeds = Deeds(ev);
    ViewsWrong(l, ev, deeds, late, add);
    std::vector<std::pair<const Fact*, std::vector<std::vector<uint32_t>>>> ways;
    for (const Fact* f : ev) { ways.push_back({f, Ways(*f, ev, deeds)}); }
    for (const Fact& f : facts) { if (!f.generic && f.line == l && f.when && f.Heard() && !f.sure.Believed() && !Claimed(f)) { ways.push_back({&f, Ways(f, ev, deeds)}); } }  //what wasn't done: they did not believe him
    //What someone chose to do to someone, and what came of it
    std::map<std::pair<uint32_t, uint32_t>, std::vector<const Fact*>> used;  //(who, whose): what was done with their things, that went badly
    for (const Fact* f : ev) {
      bool neg = false;
      uint32_t c = Untensed(f->term, neg), d = Agent(c), aim = AimOf(c), th = 0;
      const bool nobody = Nobody(c);
      if (neg || (!nobody && (!d || !Animate(ents[d])))) { continue; }
      auto deed = std::ranges::find(deeds, f, &Deed::fact);
      uint32_t to = deed != deeds.end() ? deed->to : aim && Victim(aim) ? Victim(aim) : Touches(c, d, &th);
      if (!to || (deed == deeds.end() && !aim && !Uses(c))) { continue; }
      if (th) { used[{nobody ? 0 : d, to}].push_back(f); continue; }  //all they did with someone's things imagined away together: each alone leaves the rest
      std::set<uint32_t> gone = Without({f->term}, ways);
      for (const Fact* o : ev) {
        if (o->when <= f->when || !gone.contains(o->term)) { continue; }
        auto back = std::ranges::find(deeds, o, &Deed::fact);
        if (deed != deeds.end() && back != deeds.end() && back->to == deed->doer && back->doer == to) {  //good done, and done back
          add(MkApp(W(CORE(because)), {Should(MkApp(W(CORE(helping)), {you, some}), false), MkApp(Word("may", ""), {MkApp(W(CORE(helping)), {They(), you})})}), {f->term, o->term}, 0.6f + 0.4f * late(o));
        }
        const bool hurt = std::ranges::any_of(o->felt, [&](const Feeling& x) { return x.who == d && x.val <= -0.8f; });
        if (!aim && Victim(c) && hurt && Agent(Untensed(o->term, neg)) == to) {  //harmed them, and was harmed back
          add(MkApp(W(CORE(because)), {Should(MkApp(W(CORE(hurting)), {you, some}), true), MkApp(Word("may", ""), {MkApp(W(CORE(hurting)), {They(), you})})}), {f->term, o->term}, 0.5f + 0.4f * late(o));
        }
        if (aim && Victim(aim) && hurt) { add(Should(MkApp(W(CORE(hurting)), {you, some}), true), {f->term, o->term}, 0.4f + 0.3f * late(o)); }  //meant harm, and came to it
      }
    }
    for (auto& [k, fs] : used) {  //one act with their things is that act; several are using them
      std::set<uint32_t> acts;
      for (const Fact* f : fs) { acts.insert(f->term); }
      acts = Without(acts, ways);
      const Fact* end = nullptr;
      for (const Fact* o : ev) { if (o->when > fs[0]->when && acts.contains(o->term) && MoodOf(*o)) { end = o; } }
      if (!end) { continue; }
      std::set<uint32_t> verbs;
      for (const Fact* f : fs) { bool n = false; verbs.insert(Head(VerbClause(Untensed(f->term, n)))); }
      bool n = false;
      uint32_t act = verbs.size() == 1 ? General(Untensed(fs[0]->term, n), {{k.first, you}, {k.second, some}})
        : MkApp(W(CORE(using_)), {you, MkApp(MkTag("POSSESSIVE"), {some, MkApp(MkTag("PLURAL"), {W(CORE(thing))})})});
      if (verbs.size() == 1 && k.first == 0) { std::map<uint32_t, uint32_t> m{{k.second, some}}; uint32_t vc = VerbClause(Untensed(fs[0]->term, n)); act = Arity(vc) == 2 ? MkApp(Head(vc), {you, General(Arg(vc, 2), m)}) : act; }
      std::vector<uint32_t> why;
      for (const Fact* f : fs) { why.push_back(f->term); }
      why.push_back(end->term);
      add(Should(act, true), why, 0.6f + 0.1f * std::min<int>(4, fs.size()));
    }
    Lied(l, ev, ways, late, add);
    Left(l, ev, ways, late, add);
    Sought(l, ev, late, add);
    Alike(ev, late, add);
    Beaten(ev, late, add);
    for (Moral& m : out) {  //other stories came to it too
      for (auto& [k, ms] : taught) { if (k != l && std::ranges::contains(ms, m.term, &Moral::term)) { m.w += 0.1f; } }
    }
    std::ranges::stable_sort(out, [](const Moral& a, const Moral& b) { return a.w > b.w; });
    return out;
  }
  /* Said what they knew wasn't so, and it went badly for them because of that: the first thing it brought about is the
     reason not to. All their lies imagined away together: one left would do */
  void Lied(int l, const std::vector<const Fact*>& ev, const auto& ways, auto late, auto add) const {
    for (uint32_t x = FIRST_THING; x < ents.size(); x++) {
      if (!Animate(x) || ents[x].hidden) { continue; }
      std::vector<std::vector<uint32_t>> lies = Falsehoods(x, 0, l, INT_MAX, true);
      if (lies.empty()) { continue; }
      std::vector<uint32_t> why;
      for (const std::vector<uint32_t>& y : lies) { why.push_back(y[0]); }
      const std::set<uint32_t> did(why.begin(), why.end()), gone = Without(did, ways);
      const Fact *end = nullptr, *first = nullptr;
      for (const Fact* o : ev) { if (gone.contains(o->term) && !did.contains(o->term) && Badly(*o, x)) { end = o; } }
      if (!end) { continue; }
      for (auto& [f, ws] : ways) {  //what rests on a lie itself
        if (gone.contains(f->term) && !did.contains(f->term) && std::ranges::any_of(ws, [&](const std::vector<uint32_t>& w) { return std::ranges::any_of(w, [&](uint32_t t) { return did.contains(t); }); }) && (!first || f->when < first->when)) { first = f; }
      }
      uint32_t rule = Should(MkApp(W(CORE(lying)), {W(CORE(you))}), true);
      if (first) {
        bool neg = false, near = false;
        const uint32_t c = Told(*first, neg, near), y = Agent(c);
        const uint32_t g = General(c, {{x, W(CORE(you))}, {y, ents[y].plural ? W(CORE(people)) : W(CORE(someone))}});
        rule = MkApp(W(CORE(because)), {rule, MkApp(Word("may", ""), {neg ? Negated(g) : g})});
        why.push_back(first->term);
      }
      why.push_back(end->term);
      add(rule, why, 0.7f + 0.4f * late(end));
    }
  }
  /* Left something of theirs as it was, and one thing led to another until it went badly, for them or whoever else: take
     care of it. If the story says what they're like that such a one leaves things (lazy), don't be */
  void Left(int l, const std::vector<const Fact*>& ev, const auto& ways, auto late, auto add) const {
    for (const Fact& f : facts) {
      bool neg = false, near = false;
      if (f.generic || f.line != l || !f.when || !f.Heard()) { continue; }
      const uint32_t c = VerbClause(Told(f, neg, near)), d = c ? Agent(c) : 0, th = c && Arity(c) == 2 ? RefId(Arg(c, 2)) : 0;
      if (!neg || !d || !th || !Animate(d) || Animate(th) || !Deliberate(c)) { continue; }
      uint32_t own = OwnerOf1(th);
      for (int i = 0; own && own != d && i < OWNED_DEEP; i++) { own = OwnerOf1(own); }  //his horse's shoe
      if (own != d) { continue; }
      const std::set<uint32_t> gone = Without({f.term}, ways);
      const Fact* end = nullptr;
      for (const Fact* o : ev) { if (o->when > f.when && gone.contains(o->term) && (Badly(*o, d) || (MoodOf(*o) && Unhappy(o->term)))) { end = o; } }
      if (!end) { continue; }
      const uint32_t you = W(CORE(you)), things = MkApp(Word("your", "determiner"), {MkApp(MkTag("PLURAL"), {W(CORE(thing))})});
      add(Should(MkApp(Head(c), {you, things}), false), {f.term, end->term}, 0.6f + 0.4f * late(end));
      if (uint32_t q = TraitAt(d, "low")) { add(Should(MkApp(W(CORE(being)), {you, W(q)}), true), {f.term, end->term}, 0.5f + 0.4f * late(end)); }
    }
  }
  static constexpr int OWNED_DEEP = 4;
  uint32_t OwnerOf1(uint32_t id) const {  //whose id is: said with it (his shoe), or told (the rider had a horse), 0 if not known
    if (ents[id].Owner()) { return ents[id].Owner(); }
    for (const Fact& f : facts) {
      bool neg = false;
      const uint32_t c = f.generic || !f.Heard() || !f.sure.Believed() ? 0 : Untensed(f.term, neg);
      if (c && !neg && IsApp(c, 2) && NodeOf(Head(c)) == CORE(having) && RefId(Arg(c, 2)) == id) { return RefId(Arg(c, 1)); }
    }
    return 0;
  }
  //Did told fact f go badly for x: they were hurt by it, or it's how they showed or felt it
  bool Badly(const Fact& f, uint32_t x) const {
    if (std::ranges::any_of(f.felt, [&](const Feeling& y) { return y.who == x && y.val <= -0.8f; })) { return true; }
    if (MoodOf(f) == x && Unhappy(f.term)) { return true; }
    bool neg = false;
    const uint32_t c = VerbClause(Untensed(f.term, neg));
    const Prop* fl = c && !neg && Agent(c) == x ? tree.PropOf(NodeOf(Head(c)), "feels") : nullptr;
    return fl && !fl->words.empty() && fl->words[0] == "sad";
  }
  /* A view someone held of someone, for a quality of theirs, and it went otherwise: what was thought impossible is
     possible, and what they did to them for it wasn't right */
  void ViewsWrong(int l, const std::vector<const Fact*>& ev, const std::vector<Deed>& deeds, auto late, auto add) const {
    const uint32_t can = W(CORE(can)), you = W(CORE(you)), some = W(CORE(someone));
    for (const Fact& f : facts) {
      if (f.line != l || f.generic || !f.Heard()) { continue; }
      bool neg = false;
      Untensed(f.term, neg);
      uint32_t vc = VerbClause(f.term), a = vc ? Agent(vc) : 0, v = vc ? NodeOf(Head(vc)) : 0;
      if (!a || !Animate(ents[a])) { continue; }
      const bool holds = (Holds(v) || v == CORE(saying)) && Arity(vc) >= 2, doubt = holds && (f.sure.Doubted() || neg), says = holds && f.sure.Believed() && !neg;
      const bool laughs = v == CORE(laughing) && f.sure.Believed();
      for (uint32_t x = FIRST_THING; x < ents.size(); x++) {
        if (x == a || !Animate(ents[x]) || ents[x].plural || !ents[x].Members().empty()) { continue; }
        bool of = HasRef(f.term, x);
        if (doubt && !of) { uint32_t d = Agent0(MainVerb(Unmodal(Arg(vc, 2)))), k = d ? NodeOf(KindWord(d)) : 0; of = k && k == ents[x].Kind(); }  //a mouse could help him: one of its kind
        uint32_t q = 0;  //the quality the view rests on: the reason told, else what's low of them
        for (auto& [e, why] : causes) {
          if (!laughs || e != f.term) { continue; }
          for (uint32_t w : why) { if (HasRef(w, x)) { of = true; q = LowIn(w, x); } }
        }
        if (says) { q = LowSaidOf(Arg(vc, 2), x); } else if (!q) { q = TraitAt(x, "low"); }
        if (!of || !q || (!says && !doubt && !laughs)) { continue; }
        const Fact* wrong = nullptr;  //what shows it wrong
        uint32_t rule = 0;
        if (doubt) {
          uint32_t dc = MainVerb(Unmodal(Arg(vc, 2)));
          for (const Deed& d : deeds) {
            if (!dc || d.doer != x || d.to != a || d.fact->when <= f.when || !Benefits(dc)) { continue; }
            wrong = d.fact;
            rule = MkApp(can, {MkApp(Head(dc), {Someone(q), Someone(HighOf(a, q))})});
          }
        }
        for (const Fact* e : ev) {
          bool n = false;
          uint32_t ec = VerbClause(e->term);
          Untensed(e->term, n);
          if (e->when <= f.when || n) { continue; }
          if (!says && ec && Agent(ec) == x && tree.Flag(NodeOf(Head(ec)), "triumph")) { wrong = e; rule = MkApp(can, {General(ec, {{x, Someone(q)}})}); }
          if (says && HasHigh(e->term, x, tree.nodes[q].parent)) { wrong = e; rule = MkApp(can, {MkApp(W(CORE(becoming)), {Someone(q), W(HighOf(x, q))})}); }
        }
        if (!wrong) { continue; }
        add(rule, {f.term, wrong->term}, 0.7f + 0.4f * late(wrong));
        for (const Fact* e : ev) {  //what who held it did to them: laughed at them, bit them
          bool n = false;
          uint32_t ec = Untensed(e->term, n);
          if (n || e->when >= wrong->when || Agent(ec) != a || (!HasRef(ec, x) && !(laughs && e->term == f.term)) || !Uses(ec) || AimOf(ec) || Deed1(e, deeds)) { continue; }
          if (BranchNodeOf(Head(ec)) == CORE(conjunction)) { continue; }  //you laughed at me, but a mouse can help: what's said, not one act
          const bool at = NodeOf(Head(VerbClause(ec))) == CORE(laughing);
          if (!at && !Victim(ec)) { continue; }
          add(MkApp(W(CORE(because)), {Should(at ? MkApp(Word("at", "preposition"), {MkApp(W(CORE(laughing)), {you}), some}) : MkApp(W(CORE(hurting)), {you, some}), true), Is(They(), q)}), {f.term, e->term, wrong->term}, (at ? 0.75f : 0.6f) + 0.3f * late(wrong));
        }
      }
    }
  }
  //The low quality clause t says x has: PAST(being(@6, very(slow)))
  static uint32_t LowIn(uint32_t t, uint32_t x) {
    bool n = false;
    uint32_t c = Untensed(t, n);
    if (n || !IsApp(c) || Arity(c) != 2 || NodeOf(Head(c)) != CORE(being) || RefId(Arg(c, 1)) != x) { return 0; }
    uint32_t q = Arg(c, 2);
    while (IsApp(q, 1)) { q = Arg(q, 1); }
    return NodeOf(q) && tree.Flag(NodeOf(q), "low") ? NodeOf(q) : 0;
  }
  /* What was looked for because of what someone felt, and came of it: whoever feels so should do so. And what failed,
     tried until it was done: don't give up */
  void Sought(int l, const std::vector<const Fact*>& ev, auto late, auto add) const {
    const uint32_t you = W(CORE(you)), some = W(CORE(someone));
    for (const Fact* f : ev) {
      const Fact *sought = nullptr, *end = Reunited(*f, l, ev, &sought);
      if (!end || !sought) { continue; }
      bool n = false;
      uint32_t c = Untensed(f->term, n), aim = AimOf(Untensed(sought->term, n)), a = Agent(c), b = RefId(Arg(c, 2));
      if (!aim) { continue; }
      add(MkApp(W(CORE(if_)), {Should(General(aim, {{a, you}, {b, Word("them", "pronoun")}}), false), MkApp(MkTag("PRESENT"), {General(c, {{a, you}, {b, some}})})}), {f->term, sought->term, end->term}, 0.8f + 0.3f * late(end));
    }
    for (const Goal& g : Goals()) {
      if (g.line != l || g.status != 'm' || !g.told) { continue; }
      for (const Fact* e : ev) {
        bool n = false;
        uint32_t ec = Untensed(e->term, n);
        if (n && e->when > g.when && (Serves(ec, g.aim) || Serves(g.aim, ec))) { add(Should(MkApp(Word("up", "particle"), {MkApp(W(CORE(giving)), {you, MkTag("_")})}), true), {g.fact, e->term}, 0.5f); }
      }
    }
  }
  /* Failed against someone, went on after them all the same, and came to harm: know when you're beaten */
  void Beaten(const std::vector<const Fact*>& ev, auto late, auto add) const {
    for (const Fact* f : ev) {
      bool n = false;
      uint32_t c = Untensed(f->term, n), a = Agent(c);
      if (!n || !a || std::ranges::none_of(f->felt, [&](const Feeling& x) { return x.who == a && x.val < 0; })) { continue; }  //could not blow it down
      const Fact *on = nullptr, *end = nullptr;
      for (const Fact* e : ev) {
        bool en = false;
        uint32_t ec = Untensed(e->term, en);
        if (en || e->when <= f->when) { continue; }
        if (!end && Agent(ec) == a && !Victim(ec) && Deliberate(ec) && !on) { on = e; }
        if (on && e->when > on->when && std::ranges::any_of(e->felt, [&](const Feeling& x) { return x.who == a && x.val <= -0.8f && !x.about; })) { end = e; }
      }
      const bool after = std::ranges::any_of(Goals(a), [&](const Goal& g) { return g.line == f->line && Victim(g.aim) && g.status != 'm'; });
      if (!end || !after) { continue; }
      add(MkApp(W(CORE(if_)), {Should(MkApp(W(CORE(stopping)), {W(CORE(you))}), false), MkApp(W(CORE(can)), {Negated(MkApp(W(CORE(winning)), {W(CORE(you))}))})}), {f->term, on->term, end->term}, 0.7f + 0.3f * late(end));
    }
  }
  //f: someone missed or loved. They were looked for (sought) and it came out well: the fact that says so, else null
  const Fact* Reunited(const Fact& f, int l, const std::vector<const Fact*>& ev, const Fact** by = nullptr) const {
    bool neg = false;
    uint32_t c = Untensed(f.term, neg), a = Agent(c), v = IsApp(c) ? NodeOf(Head(c)) : 0, b = Arity(c) == 2 ? RefId(Arg(c, 2)) : 0;
    if (neg || !a || !b || (v != CORE(missing) && v != CORE(loving)) || !Animate(ents[b])) { return nullptr; }
    const Fact *sought = nullptr, *end = nullptr;
    for (const Goal& g : Goals(a)) { if (g.line == l && g.when >= f.when && HasRef(g.aim, b)) { for (const Fact& o : facts) { if (o.term == g.fact) { sought = &o; } } } }
    for (const Fact* e : ev) {
      if (!sought || e->when <= sought->when) { continue; }
      bool n = false;
      uint32_t ec = Untensed(e->term, n), who = Agent(ec);
      bool both = who && std::ranges::count_if(ents[who].Members(), [&](uint32_t m) { return m == a || m == b; }) == 2;
      bool glad = who == b && e == ToldMood(b) && !Unhappy(e->term);
      if (!n && (both || glad || (who == a && IsApp(ec) && NodeOf(Head(ec)) == CORE(finding) && HasRef(ec, b)))) { end = e; }
    }
    if (by) { *by = sought; }
    return end;
  }
  /* Those alike who ended otherwise: the same was done to what each made, and only one's held. What only that one did,
     or how only theirs was, is what to do */
  void Alike(const std::vector<const Fact*>& ev, auto late, auto add) const {
    struct Made { uint32_t who = 0, thing = 0; const Fact* act = nullptr; const Fact* end = nullptr; bool held = false; };
    std::vector<Made> ms;
    for (const Fact* f : ev) {
      bool n = false;
      uint32_t c = Untensed(f->term, n), vc = VerbClause(c), d = Agent(c), th = vc && Arity(vc) >= 2 ? RefId(Arg(vc, 2)) : 0;
      if (n || !d || !th || !Animate(ents[d]) || Animate(ents[th]) || !Deliberate(c)) { continue; }
      Made m{d, th, f};
      for (const Fact* e : ev) {
        bool en = false;
        uint32_t ec = Untensed(e->term, en);
        if (e->when > f->when && Agent(ec) && Agent(ec) != d && HasRef(ec, th) && down(ec)) { m.end = e; m.held = en; }
      }
      if (m.end) { ms.push_back(m); }
    }
    for (const Made& g : ms) {
      if (!g.held) { continue; }
      std::vector<const Made*> bad;
      for (const Made& b : ms) {
        bool n = false;
        if (!b.held && b.who != g.who && ents[b.who].Kind() == ents[g.who].Kind() && ents[b.thing].Kind() == ents[g.thing].Kind()
          && Head(VerbClause(Untensed(b.act->term, n))) == Head(VerbClause(Untensed(g.act->term, n)))) { bad.push_back(&b); }
      }
      if (bad.empty()) { continue; }
      auto did = [&](uint32_t who, uint32_t verb) { return std::ranges::any_of(ev, [&](const Fact* e) { bool n = false; uint32_t c = Untensed(e->term, n); return !n && Agent(c) == who && Head(VerbClause(c)) == verb; }); };
      bool any = false;
      for (const Fact* e : ev) {  //only they worked hard
        bool n = false;
        uint32_t c = Untensed(e->term, n);
        if (n || e == g.act || e->when >= g.end->when || Agent(c) != g.who || RefsIn(c).size() != 1 || !tree.Is(NodeOf(Head(VerbClause(c))), CORE(doing))) { continue; }
        if (std::ranges::any_of(bad, [&](const Made* b) { return did(b->who, Head(VerbClause(c))); })) { continue; }
        add(Should(General(c, {{g.who, W(CORE(you))}}), false), {e->term, bad[0]->end->term, g.end->term}, 0.9f + 0.1f * late(g.end));
        any = true;
      }
      if (any) { continue; }
      for (uint32_t tr : ents[g.thing].Traits()) {  //only theirs was strong
        if (std::ranges::any_of(bad, [&](const Made* b) { return std::ranges::contains(ents[b->thing].Traits(), tr); })) { continue; }
        uint32_t k = W(ents[g.thing].Kind()), th = IsApp(tr, 1) ? MkApp(Head(tr), {k, Arg(tr, 1)}) : MkApp(tr, {k});
        bool n = false;
        uint32_t vc = VerbClause(Untensed(g.act->term, n));
        add(Should(MkApp(Head(vc), {W(CORE(you)), MkApp(Word("a", "determiner"), {th})}), false), {g.act->term, bad[0]->end->term, g.end->term}, 0.7f + 0.1f * late(g.end));
      }
    }
  }
  //Does clause c do something to a thing that ends it (blew the house down: a particle's result; harm)
  static bool down(uint32_t c) {
    uint32_t vc = VerbClause(c), v = vc ? NodeOf(Head(vc)) : 0;
    return vc && (vc != c || (v && tree.Flag(v, "harm")));
  }
  //Morals until 2026-12-24: shapes written by hand, each with its sentence (Data/morals.txt), now reasoned out above
  /*
  std::vector<Moral> Morals(int l = -1) const {
    std::vector<const Fact*> ev = Events();
    if (l < 0) { for (const Fact* f : ev) { l = std::max(l, f->line); } }  //the last story told
    std::erase_if(ev, [&](const Fact* f) { return f->line != l; });
    std::vector<Moral> out;
    if (ev.empty()) { return out; }
    const float span = std::max(1, ev.back()->when - ev[0]->when);
    auto late = [&](const Fact* f) { return (f->when - ev[0]->when) / span; };  //0 the start .. 1 the end
    auto add = [&](Moral m, float w) {
      m.w = w;
      for (Moral& o : out) { if (o.key == m.key) { if (w > o.w) { o = m; } return; } }
      out.push_back(m);
    };
    std::vector<Deed> deeds = Deeds(ev);
    for (const Deed& a : deeds) {
      for (const Deed& b : deeds) {
        if (a.fact->when < b.fact->when && a.doer == b.to && a.to == b.doer) { add({"repaid", "", "", {a.fact->term, b.fact->term}}, 0.6f + 0.4f * late(b.fact)); }
      }
    }
    for (const Fact& f : facts) {  //doubted, laughed at, called something low
      if (f.line != l || f.generic || !f.Heard()) { continue; }
      bool neg = false;
      uint32_t c = Untensed(f.term, neg), vc = VerbClause(f.term), a = vc ? Agent(vc) : 0, v = vc ? NodeOf(Head(vc)) : 0;
      if (!a || !Animate(ents[a])) { continue; }
      bool doubt = (Holds(v) || v == CORE(saying)) && Arity(vc) >= 2 && (f.sure.Doubted() || neg), laughs = v == CORE(laughing) && f.sure.Believed();
      bool says = (Holds(v) || v == CORE(saying)) && Arity(vc) >= 2 && f.sure.Believed() && !neg;
      for (uint32_t x = FIRST_THING; x < ents.size(); x++) {
        if (x == a || !Animate(ents[x]) || ents[x].plural || !ents[x].members.empty()) { continue; }
        uint32_t low = TraitAt(x, "low");
        bool of = HasRef(f.term, x);
        if (doubt && !of) { uint32_t d = Agent0(Arg(vc, 2)), k = d ? NodeOf(KindWord(d)) : 0; of = k && k == ents[x].kind; }  //a mouse could help him: one of its kind
        for (auto& [e, why] : causes) { if (laughs && e == f.term) { for (uint32_t w : why) { of |= HasRef(w, x); } } }
        if ((doubt || laughs) && of && low) {
          for (const Deed& d : deeds) {
            if (d.doer != x || d.to != a || d.fact->when <= f.when) { continue; }
            uint32_t high = TraitAt(a, "high", tree.nodes[low].parent);
            for (uint32_t s = 1; s < tree.nodes.size() && !high; s++) { if (tree.nodes[s].parent == tree.nodes[low].parent && tree.Flag(s, "high")) { high = s; } }  //the other end of the scale
            add({"underrated", AdjWord(low), AdjWord(high), {f.term, d.fact->term}}, 0.7f + 0.4f * late(d.fact));
          }
          for (const Fact* e : ev) {
            uint32_t ec = VerbClause(e->term);
            bool n = false;
            Untensed(e->term, n);
            if (ec && !n && e->when > f.when && Agent(ec) == x && tree.Flag(NodeOf(Head(ec)), "triumph")) { add({"mocked", AdjWord(low), "", {f.term, e->term}}, 0.7f + 0.3f * late(e)); }
          }
        }
        uint32_t q = says ? LowSaidOf(Arg(vc, 2), x) : 0;
        if (!q) { continue; }
        for (const Fact* e : ev) {
          if (e->when <= f.when || !HasHigh(e->term, x, tree.nodes[q].parent)) { continue; }
          add({tree.nodes[q].parent == CORE(beauty) ? "looks" : "judged", "", "", {f.term, e->term}}, 0.8f + 0.4f * late(e));
        }
      }
    }
    for (const Fact* f : ev) {  //something of someone's used by someone else
      bool neg = false;
      uint32_t c = Untensed(f->term, neg), vc = VerbClause(f->term), v = vc ? NodeOf(Head(vc)) : 0;
      if (neg || !v || !tree.Is(v, CORE(doing)) || Benefits(vc) || v == CORE(saying) || Holds(v)) { continue; }
      uint32_t a = Agent(vc);
      bool some = NodeName(Arg(vc, 1)) == "someone";
      if (!some && (!a || !Animate(ents[a]))) { continue; }
      Shape s;
      Flatten(f->term, s);
      std::vector<uint32_t> things;
      for (int i = 1; i < s.args.size(); i++) { things.push_back(RefId(s.args[i])); }
      for (auto& [pr, o] : s.pps) { if (pr == CORE(in_place) || pr == CORE(on_place)) { things.push_back(RefId(o)); } }
      for (uint32_t th : things) {
        uint32_t y = th ? ents[th].Owner() : 0;
        if (!y || y == a || Animate(ents[th]) || !Animate(ents[y])) { continue; }
        const Fact* sad = ToldMood(y);
        const Fact* ran = a ? ToldMood(a) : nullptr;
        bool bad = sad && sad->when >= f->when && Unhappy(sad->term);
        for (const Fact* e : ev) { if (some && !ran && e->when > f->when) { bool n = false; uint32_t ec = Untensed(e->term, n), d = Agent(ec); if (d && d != y && e == ToldMood(d) && Unhappy(e->term)) { ran = e; } } }
        if (!bad && !(ran && ran->when > f->when && Unhappy(ran->term))) { continue; }
        std::vector<uint32_t> why{f->term};
        if (bad) { why.push_back(sad->term); }
        if (ran && ran->when > f->when) { why.push_back(ran->term); }
        add({"things", "", "", why}, 0.6f + 0.15f * why.size());
      }
    }
    for (const Fact* f : ev) {  //someone missed and looked for
      bool neg = false;
      uint32_t c = Untensed(f->term, neg), a = Agent(c), v = T(c).k == TK::App ? NodeOf(Head(c)) : 0, b = Arity(c) == 2 ? RefId(Arg(c, 2)) : 0;
      if (neg || !a || !b || (v != CORE(missing) && v != CORE(loving)) || !Animate(ents[b])) { continue; }
      const Fact* sought = nullptr;
      const Fact* end = nullptr;
      for (const Goal& g : Goals(a)) { if (g.line == l && g.when >= f->when && HasRef(g.aim, b)) { for (const Fact& o : facts) { if (o.term == g.fact) { sought = &o; } } } }
      for (const Fact* e : ev) {
        if (!sought || e->when <= sought->when) { continue; }
        bool n = false;
        uint32_t ec = Untensed(e->term, n), who = Agent(ec);
        bool both = who && std::ranges::count_if(ents[who].members, [&](uint32_t m) { return m == a || m == b; }) == 2;
        bool glad = who == b && e == ToldMood(b) && !Unhappy(e->term);
        if (!n && (both || glad || (who == a && T(ec).k == TK::App && NodeOf(Head(ec)) == CORE(finding) && HasRef(ec, b)))) { end = e; }
      }
      if (end) { add({"devotion", "", "", {f->term, sought->term, end->term}}, 0.8f + 0.3f * late(end)); }
    }
    for (const Goal& g : Goals()) {  //failed, and met after all
      if (g.line != l || g.status != 'm' || !g.told) { continue; }
      for (const Fact* e : ev) {
        bool n = false;
        uint32_t ec = Untensed(e->term, n);
        if (n && e->when > g.when && Serves(ec, g.aim)) { add({"persistence", "", "", {g.fact, e->term}}, 0.5f); }
      }
    }
    std::ranges::stable_sort(out, [](const Moral& a, const Moral& b) { return a.w > b.w; });
    return out;
  }
  */
  /* A story's lessons outlast its details: taken when it's been read (Tai::Reply), and kept while its facts fade
     (FORGETTING), but taken back with a sentence misheard (CORRECTIONS). PROBLEM: not written with its life (LifeStr): worked out again from what's remembered */
  std::map<int, std::vector<Moral>> taught;  //story line => its lessons as read
  std::pair<int, size_t> taughtAt{-1, 0};    //the timeline and facts then: thought again only once more is told
  static constexpr int STORY_LEN = 4;        //events that make a story
  void Teach() {
    std::vector<const Fact*> ev = Events();
    int l = 0, n = 0;
    for (const Fact* f : ev) { l = std::max(l, f->line); }
    for (const Fact* f : ev) { n += f->line == l; }
    if (n < STORY_LEN || (taughtAt == std::pair{clock, facts.size()} && taught.contains(l))) { return; }
    taughtAt = {clock, facts.size()};
    std::vector<Moral> ms = Morals(l);
    for (Moral& o : taught[l]) { if (std::ranges::none_of(ms, [&](const Moral& m) { return m.term == o.term; })) { ms.push_back(o); } }
    std::ranges::stable_sort(ms, [](const Moral& a, const Moral& b) { return a.w > b.w; });
    taught[l] = ms;
  }
  std::vector<Moral> Lessons() {  //of the last story
    Teach();
    int l = 0;
    for (const Fact* f : Events()) { l = std::max(l, f->line); }
    return taught.contains(l) ? taught[l] : Morals();
  }
  //The subject of clause c as it's written: a(mouse) of can(helping(a(mouse), @4)), 0 if none
  static uint32_t Agent0(uint32_t c) {
    uint32_t v = VerbClause(c);
    return v && Arity(v) ? Arg(v, 1) : 0;
  }
  //A mood told that's no good one: sad, afraid (not on the high side: happy, relieved, proud)
  static bool Unhappy(uint32_t t) {
    static const std::set<std::string> good = {"happy", "relieved", "proud", "hopeful", "glad"};
    bool n = false;
    uint32_t c = Untensed(t, n), a = Arity(c) == 2 ? Arg(c, 2) : 0;
    while (a && IsApp(a, 1)) { a = Arg(a, 1); }
    return a && NodeOf(a) && !good.contains(tree.Name(NodeOf(a)));
  }
  //The quality low on a scale of goodness that claim c says x has (being(@9, ugly)), 0 if none
  static uint32_t LowSaidOf(uint32_t c, uint32_t x) {
    uint32_t v = VerbClause(c);
    if (!v || Arity(v) != 2 || NodeOf(Head(v)) != CORE(being) || RefId(Arg(v, 1)) != x) { return 0; }
    uint32_t q = Arg(v, 2);
    while (IsApp(q, 1)) { q = Arg(q, 1); }
    uint32_t n = NodeOf(q);
    return n && tree.IsAnc(n, CORE(goodness)) && tree.Flag(n, "low") ? n : 0;
  }
  //Does t say x is (a) something high on scale: being(@14, a(beautiful(swan)))
  static bool HasHigh(uint32_t t, uint32_t x, uint32_t scale) {
    bool neg = false;
    uint32_t c = Untensed(t, neg);
    if (neg || !IsApp(c) || Arity(c) != 2 || NodeOf(Head(c)) != CORE(being) || RefId(Arg(c, 1)) != x) { return false; }
    std::function<bool(uint32_t)> in = [&](uint32_t u) {
      Term y = T(u);
      if (y.k == TK::App) { return std::ranges::any_of(y.args, in); }
      return NodeOf(u) && tree.nodes[NodeOf(u)].parent == scale && tree.Flag(NodeOf(u), "high");
    };
    return in(Arg(c, 2));
  }
  /* What is the moral of the story? what does the story teach us?: its lessons said (the two surest: a story may have
     more than one), 0 if it isn't asked */
  static constexpr int MORALS_SAID = 2;
  uint32_t MoralQ(uint32_t t) {
    if (!HeadIs(t, "QUESTION") || Arity(t) != 1) { return 0; }
    bool neg = false, about = false, moral = false, learns = false;
    uint32_t c = Untensed(Arg(t, 1), neg);
    if (!IsApp(c) || !HasWh(c)) { return 0; }
    std::function<void(uint32_t)> in = [&](uint32_t u) {
      Term x = T(u);
      if (x.k == TK::App) { for (uint32_t a : x.args) { in(a); } return; }
      moral |= NodeOf(u) == CORE(moral);
      about |= NodeOf(u) == CORE(story);
    };
    in(c);
    std::string v = NodeOf(Head(c)) ? tree.Name(NodeOf(Head(c))) : Name(Head(c));
    learns = about && (v.starts_with("teach") || v.starts_with("learn"));
    if (!(moral && NodeOf(Head(c)) == CORE(being)) && !learns) { return 0; }
    std::string out;
    std::vector<Moral> ms = Lessons();
    for (int i = 0; i < ms.size() && i < MORALS_SAID && moralSaid; i++) { out += (i ? " " : "") + moralSaid(ms[i].term); }
    return out.empty() ? DontKnow() : Quoted(out);
  }

  /* should I laugh at someone? should I help a dog?: by the morals stories taught, the surest that's of such an act
     (Yes / No and the moral), 0 if none is */
  uint32_t MoralSays(uint32_t t) {
    if (!HeadIs(t, "QUESTION") || Arity(t) != 1 || HasWh(t)) { return 0; }
    bool neg = false;
    uint32_t c = Untensed(Arg(t, 1), neg);
    if (!IsApp(c) || Arity(c) != 1 || NodeOf(Head(c)) != CORE(should)) { return 0; }
    uint32_t q = Untensed(Arg(c, 1), neg);
    std::function<bool(uint32_t, uint32_t)> of = [&](uint32_t m, uint32_t a) {  //act a is one moral act m is of
      if (m == a) { return true; }
      if (NodeOf(m) == CORE(you)) { return NodeOf(a) == CORE(me) || NodeOf(a) == CORE(you); }
      if (NodeOf(m) == CORE(someone)) { uint32_t id = RefId(a), k = id ? 0 : KindIn(a); return id ? Animate(id) : (k && tree.Is(k, CORE(animal))) || NodeOf(a) == CORE(someone) || T(a).k == TK::Sym && BranchNodeOf(a) == CORE(pronoun); }
      Term x = T(m), y = T(a);
      if (y.k == TK::App && y.args.size() == 3 && BranchNodeOf(y.args[0]) == CORE(preposition) && IsClause(y.args[1]) && !(x.k == TK::App && x.args[0] == y.args[0])) { return of(m, y.args[1]); }  //lie to my friends: lie
      if (x.k == TK::App && y.k == TK::App && x.args.size() == 2 && y.args.size() == 2 && Name(x.args[0]) == "your" && (Name(y.args[0]) == "my" || Name(y.args[0]) == "your")) {  //your things: my shoe
        const uint32_t k = KindIn(y.args[1]);
        return k && !tree.Is(k, CORE(animal)) && !tree.Is(k, CORE(person));
      }
      if (x.k != TK::App || y.k != TK::App) { return NodeOf(m) && NodeOf(a) && (tree.Is(NodeOf(a), NodeOf(m)) || (NodeOf(m) == CORE(helping) && tree.Flag(NodeOf(a), "benefits")) || (NodeOf(m) == CORE(hurting) && tree.Flag(NodeOf(a), "harm"))); }
      if (x.args.size() > y.args.size()) { return false; }
      for (int i = 0; i < x.args.size(); i++) { if (!of(x.args[i], y.args[i])) { return false; } }
      return true;
    };
    const Moral* best = nullptr;
    bool no = false;
    for (const auto& [l, ms] : taught) {
      for (const Moral& m : ms) {
        uint32_t s = NodeOf(Head(m.term)) == CORE(because) || NodeOf(Head(m.term)) == CORE(if_) ? Arg(m.term, 1) : m.term;
        bool n = false;
        if (NodeOf(Head(s)) != CORE(should) || !of(Untensed(Arg(s, 1), n), q) || (best && best->w >= m.w)) { continue; }
        best = &m;
        no = n;
      }
    }
    if (!best) { return 0; }
    return MkApp(W(no != neg ? CORE(no_interjection) : CORE(yes)), {best->term});
  }

  /******************** WHAT WAS TOLD ***********************/
  /* Questions answered by putting together what was told, not by one fact of the question's shape:
       what color was the duckling?          the class a noun names (the dictionary's names: hue names color): grey
       who was Kay's best friend?            they were best friends: the others of the group
       were the bears home when she came?    as it was then; nobody was home: no
       was the house Goldilocks's?           someone else lives in it: probably not
     0: not such a question, or nothing told says */
  uint32_t ToldTogether(uint32_t t) {
    bool when = Arity(t) == 2 && NodeOf(Head(t)) == CORE(when) && HeadIs(Arg(t, 1), "QUESTION");
    uint32_t q = when ? Arg(t, 1) : t;
    if (!HeadIs(q, "QUESTION") || Arity(q) != 1) { return 0; }
    uint32_t in = Arg(q, 1);
    bool neg = false;
    uint32_t c = Untensed(in, neg);
    std::vector<bool> said(ents.size(), true);
    if (Arity(c) == 2 && Holds(NodeOf(Head(c))) && HeadIs(in, "PAST") && !HasWh(in) && IsClause(Arg(c, 2))) { return DidHold(in, c, neg); }  //did the lion believe that the mouse could help him? he did not believe a mouse could
    if (Arity(c) == 2 && NodeOf(Head(c)) == CORE(knowing) && HeadIs(in, "PAST") && !IsWhWord(Arg(c, 1)) && Embeds(Arg(c, 2))) { return DidKnow(in, c, neg); }  //did the river know where he was? they did not know where he was
    if (Arity(c) == 2 && NodeOf(Head(c)) == CORE(having) && NodeOf(Arg(c, 1)) == CORE(who) && HeadIs(in, "PRESENT") && !neg) {  //who has the dog? whoever it was given to (HOLDING)
      std::vector<uint32_t> whos;
      bool worked = false;
      for (const Fact& f : facts) {
        const uint32_t h = f.generic || !f.sure.Believed() ? 0 : Holding(f.term);
        uint32_t rest = 0;
        if (!h || NodeOf(Head(h)) != CORE(having) || !RefId(Arg(h, 2)) || !ArgFits(Arg(c, 2), Arg(h, 2), rest)) { continue; }
        whos.push_back(Arg(h, 1));
        worked |= !f.Heard();
      }
      if (worked) { return Speakable(whos.size() > 1 ? And(whos) : whos[0], said); }
    }
    if (Arity(c) == 2 && NodeOf(Head(c)) == CORE(finding) && HeadIs(in, "PAST") && !HasWh(in)) { return DidFind(in, c, neg); }  //did Gerda find Kay? she went looking for him, and then they were together
    if (Arity(c) != 2 || NodeOf(Head(c)) != CORE(being)) { return 0; }
    uint32_t subj = Arg(c, 1), pred = Arg(c, 2);
    auto wh = [&](uint32_t x, uint32_t w) { return NodeOf(x) == w; };
    std::vector<const Fact*> ev = Events();
    if (IsApp(pred, 1) && wh(Head(pred), CORE(what))) { return WhatValue(in, c, subj, pred, ev, said); }  //what color was it?
    uint32_t mine = wh(pred, CORE(who)) ? subj : wh(subj, CORE(who)) ? pred : 0;
    if (mine && HeadIs(mine, "POSSESSIVE") && Arity(mine) == 2) { return WhoseIs(mine, ev, said); }  //who was Kay's best friend?
    if (HasWh(in)) { return 0; }
    if (HeadIs(pred, "POSSESSIVE") && Arity(pred) == 2) { return WasTheirs(in, c, subj, pred, ev, said); }  //was the house Goldilocks's house?
    return WasSo(t, in, c, subj, pred, neg, when, ev);
  }
  uint32_t DidHold(uint32_t in, uint32_t c, bool neg) {
    const uint32_t qc = MainVerb(Unmodal(Arg(c, 2)));
    int held = 0;
    for (const Fact& f : facts) {
      bool n = false;
      uint32_t fc = f.generic || !f.Heard() ? 0 : Untensed(f.term, n), rest = 0;
      if (!fc || !IsApp(fc) || Arity(fc) != 2 || !Holds(NodeOf(Head(fc))) || !ArgFits(Arg(c, 1), Arg(fc, 1), rest)) { continue; }
      const uint32_t fv = MainVerb(Unmodal(Arg(fc, 2)));
      if (!qc || !fv || Head(qc) != Head(fv) || Arity(qc) != Arity(fv)) { continue; }
      bool same = true;
      for (int i = 1; i <= Arity(qc); i++) {
        uint32_t k1 = KindOfArg(Arg(qc, i)), k2 = KindOfArg(Arg(fv, i));
        same &= k1 && k2 ? k1 == k2 : (T(Arg(qc, i)).k == TK::Sym && BranchNodeOf(Arg(qc, i)) == CORE(pronoun)) || ArgFits(Arg(qc, i), Arg(fv, i), rest);
      }
      if (same) { held = f.sure.Doubted() != n ? -1 : f.sure.Believed() ? 1 : 0; }
    }
    if (!held) { return 0; }
    return YesOrNo(held > 0, neg, in);
  }
  uint32_t DidKnow(uint32_t in, uint32_t c, bool neg) {
    int held = 0;
    for (const Fact& f : facts) {
      bool n = false;
      uint32_t fc = f.generic || !f.Heard() ? 0 : Untensed(f.term, n), rest = 0;
      if (!fc || !IsApp(fc) || Arity(fc) != 2 || NodeOf(Head(fc)) != CORE(knowing) || !Embeds(Arg(fc, 2)) || Head(Arg(fc, 2)) != Head(Arg(c, 2))) { continue; }
      uint32_t who = RefId(Arg(fc, 1));
      if (!ArgFits(Arg(c, 1), Arg(fc, 1), rest) && !(who && std::ranges::any_of(ents[who].Members(), [&](uint32_t m) { uint32_t r2 = 0; return ArgFits(Arg(c, 1), Ref(m), r2); }))) { continue; }
      held = f.sure.Doubted() != n ? -1 : f.sure.Believed() ? 1 : 0;
    }
    if (held) { return YesOrNo(held > 0, neg, in); }
    return 0;
  }
  uint32_t DidFind(uint32_t in, uint32_t c, bool neg) {
    std::vector<bool> said2(ents.size(), true);
    std::vector<const Fact*> all = Events();
    for (const Fact* m : all) {
      if (!Reunited(*m, m->line, all)) { continue; }
      bool n = false;
      uint32_t mc = Untensed(m->term, n), rest = 0;
      if (ArgFits(Arg(c, 1), Arg(mc, 1), rest) && ArgFits(Arg(c, 2), Arg(mc, 2), rest)) { return neg ? SayNo(Probably(in)) : SayYes(Probably(in)); }
    }
    return 0;
  }
  uint32_t WhatValue(uint32_t in, uint32_t c, uint32_t subj, uint32_t pred, const std::vector<const Fact*>& ev, std::vector<bool>& said) {
    const Prop* p = NodeOf(Arg(pred, 1)) ? tree.PropOf(NodeOf(Arg(pred, 1)), "names") : nullptr;
    std::string err;
    uint32_t cls = p && !p->words.empty() ? tree.Find(p->words[0], err) : 0;
    if (!cls) { return 0; }
    std::function<uint32_t(uint32_t)> of = [&](uint32_t v) -> uint32_t {
      if (T(v).k == TK::Sym) { return NodeOf(v) && NodeOf(v) != cls && tree.Is(NodeOf(v), cls) ? v : 0; }
      for (int i = 1; IsApp(v) && i <= Arity(v); i++) { if (uint32_t r = of(Arg(v, i))) { return r; } }
      return 0;
    };
    for (const Fact* f : ev) {
      bool n = false;
      uint32_t fc = Untensed(f->term, n), rest = 0;
      if (n || Arity(fc) != 2 || NodeOf(Head(fc)) != CORE(being) || !ArgFits(subj, Arg(fc, 1), rest)) { continue; }
      if (uint32_t v = of(Arg(fc, 2))) { return MkApp(Head(in), {MkApp(Head(c), {Speakable(Arg(fc, 1), said), v})}); }
    }
    for (const Entity& e : ents) {  //a grey duckling
      uint32_t rest = 0;
      if (e.id < FIRST_THING || !ArgFits(subj, Ref(e.id), rest)) { continue; }
      for (uint32_t v : e.Traits()) { if (uint32_t r = of(v)) { return MkApp(Head(in), {MkApp(Head(c), {Speakable(Ref(e.id), said), r})}); } }
    }
    if (const uint32_t o = OfKinds(MkApp(MkTag("QUESTION"), {in}))) { return o; }  //what color is a fox? (QUESTIONS OF KINDS)
    return DontKnow();
  }
  uint32_t WhoseIs(uint32_t mine, const std::vector<const Fact*>& ev, std::vector<bool>& said) {
    for (const Fact* f : ev) {
      bool n = false;
      uint32_t fc = Untensed(f->term, n), g = Agent(fc), rest = 0;
      if (n || !g || ents[g].Members().size() < 2 || Arity(fc) != 2 || NodeOf(Head(fc)) != CORE(being) || !SameNoun(Arg(fc, 2), Arg(mine, 2))) { continue; }
      std::vector<uint32_t> others;
      bool in_ = false;
      for (uint32_t m : ents[g].Members()) { if (ArgFits(Arg(mine, 1), Ref(m), rest)) { in_ = true; } else { others.push_back(Ref(m)); } }
      if (in_ && !others.empty()) { return Speakable(And(others), said); }
    }
    return 0;
  }
  uint32_t WasTheirs(uint32_t in, uint32_t c, uint32_t subj, uint32_t pred, const std::vector<const Fact*>& ev, std::vector<bool>& said) {
    asking = true;
    uint32_t s = RefId(Resolve(subj)), o = RefId(Resolve(Arg(pred, 1)));
    asking = false;
    if (!s || !o || ents[s].Owner() == o) { return 0; }
    bool else_ = ents[s].Owner() != 0;
    for (const Fact* f : ev) {
      Shape fs;
      Flatten(f->term, fs);
      if (fs.neg || fs.verb != CORE(living) || fs.args.empty() || RefId(fs.args[0]) == o) { continue; }
      for (auto& [pr, x] : fs.pps) { else_ |= RefId(IsApp(x, 2) ? Arg(x, 1) : x) == s; }
    }
    if (!else_) { return 0; }
    uint32_t is = MkApp(Head(in), {MkApp(Head(c), {Speakable(Ref(s), said), MkApp(Head(pred), {Speakable(Ref(o), said), Arg(pred, 2)})})});
    return SayNo(Probably(Negated(is)));
  }
  //Was the door open (when ...)? As last told, what came since minded
  uint32_t WasSo(uint32_t t, uint32_t in, uint32_t c, uint32_t subj, uint32_t pred, bool neg, bool when, const std::vector<const Fact*>& ev) {
    int by = 0;  //as of then: up to what the when says
    if (when) {
      Shape s;
      auto at = Matching(Arg(t, 2), s);
      if (at.empty()) { return 0; }
      by = at[0].first->when + STIRRED_BACK;
    }
    int is = 0;
    const Fact* said1 = nullptr;
    for (const Fact* f : ev) {
      if (!f->Heard() && f->sure.Doubted()) { continue; }  //only worked out: it can't be, awake
      bool n = false;
      uint32_t fc = Untensed(f->term, n), rest = 0;
      if (is > 0 && !n && HeadIs(in, "PRESENT")) {  //closed since: no longer open
        for (uint32_t e : EffectsOf(fc)) { if (Arity(e) == 2 && NodeOf(Head(e)) == CORE(being) && Clashes(Arg(e, 2), pred) && ArgFits(subj, Arg(e, 1), rest)) { is = -1; } }
        if (is < 0) { continue; }
      }
      if (is > 0 && !n && HeadIs(in, "PRESENT") && said1 && Arity(fc) == 2 && NodeOf(Head(fc)) == CORE(being) && Clashes(Arg(fc, 2), pred) && ArgFits(subj, Arg(fc, 1), rest) && (SameSource(*f, *said1) || (HeadIs(f->term, "PRESENT") && HeadIs(said1->term, "PAST")))) { is = -1; continue; }  //awake since (OPPOSITES)
      if (Arity(fc) != 2 || NodeOf(Head(fc)) != CORE(being) || CanonTerm(Arg(fc, 2)) != CanonTerm(pred) || (by && f->when > by)) { continue; }
      said1 = f;
      if (NodeOf(Arg(fc, 1)) == CORE(nobody)) { is = n ? 0 : -1; } else if (ArgFits(subj, Arg(fc, 1), rest)) { is = n ? -1 : 1; }
    }
    if (is > 0 && said1 && HeadIs(in, "PRESENT") && HeadIs(said1->term, "PAST")) {  //it was, and it's been told since that it isn't (events are only what's believed)
      for (const Fact& f : facts) {
        bool n = false;
        const uint32_t fc = f.generic || !f.Heard() || !f.sure.Doubted() || f.line != said1->line || !HeadIs(f.term, "PRESENT") ? 0 : Untensed(f.term, n);
        uint32_t rest = 0;
        if (fc && IsApp(fc, 2) && NodeOf(Head(fc)) == CORE(being) && CanonTerm(Arg(fc, 2)) == CanonTerm(pred) && ArgFits(subj, Arg(fc, 1), rest)) { is = -1; }
      }
    }
    if (is > 0 && HeadIs(in, "PRESENT") && !asking) {  //he was brown, he's black
      asking = true;
      const uint32_t pos = Resolve(MkApp(Head(in), {c}));
      asking = false;
      if (NoLonger(pos)) { is = -1; }
    }
    if (!is) { return 0; }
    uint32_t s = MkApp(Head(in), {MkApp(Head(c), {subj, pred})});
    return YesOrNo(is > 0, neg, s);
  }
  //where(QUESTION(...)), QUESTION(...): what a question asks, as a thing known
  static bool Embeds(uint32_t t) { return IsApp(t, 1) && (HeadIs(t, "QUESTION") || (IsApp(Arg(t, 1)) && HeadIs(Arg(t, 1), "QUESTION"))); }
  //The kind of a referent or a noun phrase; a pronoun's is what it would mean now, 0 if unknown
  uint32_t KindOfArg(uint32_t t) const {
    if (uint32_t id = RefId(t)) { return ents[id].Kind(); }
    if (IsApp(t, 1) && BranchNodeOf(Head(t)) == CORE(determiner)) { return Describe(Arg(t, 1)).kind; }  //the mouse
    uint32_t w = KindWord(t);
    return w && NodeOf(w) && IsNoun(NodeOf(w)) ? NodeOf(w) : 0;
  }
  //The same noun and qualities, one or many: best friends, best friend
  static bool SameNoun(uint32_t a, uint32_t b) {
    std::function<uint32_t(uint32_t)> one = [&](uint32_t t) -> uint32_t {
      Term x = T(t);
      if (x.k != TK::App) { return t; }
      if (Name(x.args[0]) == "PLURAL" && x.args.size() == 2) { return one(x.args[1]); }
      std::vector<uint32_t> as;
      for (int i = 1; i < x.args.size(); i++) { as.push_back(one(x.args[i])); }
      return MkApp(x.args[0], as);
    };
    return CanonTerm(one(a)) == CanonTerm(one(b));
  }

  /* A question about what happened (above), answered short; 0 if it isn't one this can answer (no wh word, nothing
     told that fits) */
  uint32_t Story(uint32_t t) {
    Term x = T(t);
    if (x.k != TK::App) { return 0; }
    std::vector<bool> said(ents.size(), true);
    std::string h = tree.Name(WordNode(x.args[0]));
    bool asks = Name(x.args[0]) == "QUESTION" || h == "where";
    if (!asks || (!HasWh(t) && !IsWhWord(t))) { return 0; }
    Shape s;
    auto ms = Matching(t, s);
    if (s.verb == CORE(being) && s.args.size() == 2 && IsWhat(s.args[1]) && OfAKind(s.args[0]) && HeadIs(Arg(t, 1), "PRESENT")) { return 0; }  //what is a dog? not Rex, who is one
    if (ms.empty()) {
      if (uint32_t w = MadeSo(s)) { return Probably(Speakable(w, said)); }  //who broke the chair? she sat on it, and it broke
      if (!vague) {  //whose porridge did Goldilocks eat? someone has eaten my porridge, the little bear said: the little bear's
        vague = true;
        uint32_t r = Story(t);
        vague = false;
        return r && Name(Head(r)) != "probably" && r != DontKnow() ? Probably(r) : r;
      }
      return 0;
    }
    if (s.rel) {  //after / before an event: the nearest on that side of it
      Shape rs;
      auto at = Matching(s.rel, rs);
      if (at.empty()) { return DontKnow(); }
      int w = at[0].first->when;
      std::erase_if(ms, [&](auto& m) { return s.dir > 0 ? m.first->when <= w : m.first->when >= w; });
      if (ms.empty()) { return DontKnow(); }
      if (s.dir < 0) { std::ranges::reverse(ms); }
      ms = {ms.front()};
    }
    if (s.order == -1) { ms = {ms.back()}; }
    else if (s.order == 1) { ms = {ms.front()}; }
    if (s.where) {  //where did the first pig run? To the second house
      for (auto& [f, b] : ms) {
        Shape fs;
        Flatten(f->term, fs);
        for (auto& [pr, o] : fs.pps) {
          std::string pw = tree.Name(pr);
          if (pw == "to" || pw == "in" || pw == "at" || pw == "into" || pw == "on" || pw == "from") { return MkApp(NodeWord(pr), {Speakable(o, said)}); }
        }
      }
      if (uint32_t p = PlaceBefore(ms[0].first)) { return Probably(Speakable(p, said)); }  //where did she fall asleep? she lay down in the little bed just before
      return 0;
    }
    if (s.any || (ms.size() == 1 && ms[0].second && IsClause(ms[0].second))) {  //what happened first? what did the wolf want? the event
      const Fact* f = ms[0].first;
      for (int i = 0; i < ents.size(); i++) { said[i] = ents[i].since < f->when; }  //introduced there: as then (three little pigs)
      return Speakable(f->term, said);
    }
    std::vector<uint32_t> found;
    for (auto& [f, b] : ms) { if (b && !IsIn(b, found)) { found.push_back(b); } }
    if (found.empty()) { return 0; }
    if (const uint32_t id = found.size() == 1 ? RefId(found[0]) : 0, by = id && ents[id].event && !ents[id].Owner() && Asks(t, CORE(whose)) ? DoerOf(ents[id].event) : 0; by > SPEAKER) {
      return MkApp(MkTag("POSSESSIVE"), {Speakable(Ref(by), said), ents[id].head});  //whose meal was good? the wolf's
    }
    if (found.size() == 1) { return Speakable(found[0], said); }
    std::vector<uint32_t> a;
    for (uint32_t b : found) { a.push_back(Speakable(b, said)); }
    return MkApp(W(CORE(and_)), a);
  }
  //Has t concept n anywhere in it?
  static bool Asks(uint32_t t, uint32_t n) {
    if (!IsApp(t)) { return NodeOf(t) == n; }
    const Term x = T(t);
    return std::ranges::any_of(x.args, [&](uint32_t a) { return Asks(a, n); });
  }

  /******************** BACKWARD ***********************/
  /* Working back from a goal (a question, a why): what would make it so? Each believed rule whose conclusion fits
     the goal (binding its variables: does Tweety fly? => ?1 = Tweety) has premises to show in turn: so already
     (facts, the dictionary, worked out: Strength), or by working back from them the same way, this deep. All shown:
     the goal is concluded with the rule and premises as its reason (kept in proved: Infer rederives it, so it goes
     when a premise does). Also by contrapositive: a rule P => Q and not Q show not P (Pingu doesn't fly, so it has no
     wings). The first premise nothing settles is wanted: asked (Does Tweety have wings?), and once answered the rule
     runs forward.
     PROBLEM: a premise with a variable the goal doesn't bind (if x is y's parent and y is z's parent) can only be
     met by what's said, not asked
     PROBLEM: one rule's way at a time; no cases (P or Q, each => R), no induction, no contradiction search */
  static constexpr int PROVE_DEPTH = 5;  //rules worked back through, at most

  //A rule's premises: and(P1, P2) => P1, P2
  static std::vector<uint32_t> Premises(uint32_t rule) {
    uint32_t p = Arg(rule, 2);
    std::vector<uint32_t> out;
    if (BranchNodeOf(Head(p)) == CORE(conjunction) && NodeOf(Head(p)) == CORE(and_)) { for (int i = 1; i <= Arity(p); i++) { out.push_back(Arg(p, i)); } }
    else { out.push_back(p); }
    return out;
  }

  /* Facts worked out rather than told, 1 so, 0 not, -1 not one: PRESENT(being(6, divisible(by(2)))) (6 is a whole
     multiple of 2) */
  static int Calculated(uint32_t pos) {
    if (!HeadIs(pos, "PRESENT") || Arity(pos) != 1) { return -1; }
    uint32_t c = Arg(pos, 1);
    if (!IsApp(c) || Arity(c) != 2 || (NodeOf(Head(c))) != CORE(being) || !IsNumeral(Arg(c, 1))) { return -1; }
    uint32_t d = Arg(c, 2);
    if (!IsApp(d) || Arity(d) != 1 || tree.Name(NodeOf(Head(d))) != "divisible") { return -1; }
    uint32_t by = Arg(d, 1);
    if (!IsApp(by) || Arity(by) != 1 || tree.Name(NodeOf(Head(by))) != "by" || !IsNumeral(Arg(by, 1))) { return -1; }
    double n, m;
    NumberToken(Name(Arg(c, 1)), n);
    NumberToken(Name(Arg(by, 1)), m);
    if (m == 0 || n != std::floor(n) || m != std::floor(m)) { return -1; }
    return std::fmod(n, m) == 0 ? 1 : 0;
  }

  /* How sure goal (positive form) is so, or with neg that it isn't, after working back from it (above). seen: goals
     being worked on (no going round). missing: premises nothing settled, deepest first */
  float Prove(uint32_t goal, bool neg, int depth, std::vector<uint32_t>& seen, std::vector<uint32_t>& missing) {
    float s = Strength(goal, neg);
    if (s >= MERGE_AT || Strength(goal, !neg) >= MERGE_AT || depth <= 0 || IsIn(goal, seen)) { return s; }
    seen.push_back(goal);
    float best = s;
    bool tried = false;
    auto conclude = [&](uint32_t rule, Sure sure, const std::vector<uint32_t>& used, float ps) {
      Reason r;
      r.rule = rule;
      r.premises = used;
      r.sure = sure;
      r.against = neg;
      bool known = false;
      for (auto& [t, o] : proved) { known |= t == goal && o.rule == rule && o.premises == used; }
      if (!known) { proved.push_back({goal, r}); }
      Derive(goal, r, Generic(goal));
      for (Fact& f : facts) { if (f.term == goal) { Weigh(f); } }
      best = std::max(best, std::min(ps, sure.lo));
    };
    for (auto [rule, sure] : Rules()) {
      if (best >= MERGE_AT) { break; }
      bool cneg = false;
      uint32_t concl = Positive(Arg(rule, 1), cneg);
      std::vector<uint32_t> prem = Premises(rule);
      std::map<uint32_t, uint32_t> b;
      if (cneg == neg && Unify(concl, goal, b)) {  //modus ponens: P => Q, and the goal is Q
        tried = true;
        std::function<void(int, std::map<uint32_t, uint32_t>, std::vector<uint32_t>, float)> show = [&](int i, auto b, auto used, float ps) {
          if (best >= MERGE_AT) { return; }
          if (i == prem.size()) { conclude(rule, sure, used, ps); return; }
          bool pn = false;
          uint32_t pp = Subst(Positive(prem[i], pn), b);
          if (Ground(pp)) {
            size_t had = missing.size();
            float x = Prove(pp, pn, depth - 1, seen, missing);
            if (x >= MERGE_AT) { used.push_back(pn ? Negated(pp) : pp); show(i + 1, b, used, std::min(ps, x)); }
            else if (missing.size() == had && Strength(pp, !pn) < MERGE_AT && !IsIn(pp, missing)) { missing.push_back(pp); }  //nothing settles it, nor what would: ask
            return;
          }
          for (const Fact& f : facts) {  //a variable the goal doesn't bind: what's said that fits
            if (pn ? !f.sure.Doubted() : !f.sure.Believed()) { continue; }
            std::map<uint32_t, uint32_t> b2 = b;
            if (!Unify(pp, f.term, b2)) { continue; }
            auto u = used;
            u.push_back(pn ? Negated(f.term) : f.term);
            show(i + 1, b2, u, std::min(ps, pn ? 1 - f.sure.hi : f.sure.lo));
          }
        };
        show(0, b, {}, 1);
      }
      if (prem.size() != 1 || best >= MERGE_AT) { continue; }
      bool pn = false;  //contrapositive: P => Q, and not Q: not P (the goal is P's opposite)
      uint32_t pp = Positive(prem[0], pn);
      std::map<uint32_t, uint32_t> b2;
      if (pn == neg || !Unify(pp, goal, b2)) { continue; }
      uint32_t q = Subst(concl, b2);
      if (!Ground(q)) { continue; }
      tried = true;
      float x = Prove(q, !cneg, depth - 1, seen, missing);
      if (x >= MERGE_AT) { conclude(rule, sure, {cneg ? q : Negated(q)}, x); }
    }
    seen.pop_back();
    return best;
  }

  /* Working back to answer pos (asked negated: neg): a yes / no as AnswerFact gives, or 0 (premises still wanted are
     asked: Wonder) */
  uint32_t Backward(uint32_t pos, bool neg) {
    std::vector<uint32_t> seen, missing;
    float y = Prove(pos, false, PROVE_DEPTH, seen, missing);
    float n = y >= MERGE_AT ? 0 : Prove(pos, true, PROVE_DEPTH, seen, missing);
    std::vector<bool> said(ents.size(), true);
    uint32_t t = Speakable(pos, said);
    if (y >= MERGE_AT) { return MkApp(Word(neg ? "no" : "yes", "interjection"), {t}); }  //didn't Tweety fly? No, Tweety flew
    if (n >= MERGE_AT) { return MkApp(Word(neg ? "yes" : "no", "interjection"), {Negated(t)}); }
    for (uint32_t m : missing) { if (m != pos && !IsIn(m, wanted)) { wanted.push_back(m); } }
    return 0;
  }

  /******************** GOALS ***********************/
  /* What someone means to bring about (THINKING stage 1: goals and agents). A goal is a fact whose verb is a goal
     verb (want, try, need: flag goal in the dictionary) taking a clause; its subject is the owner:
       the wolf wanted to eat the first pig   the wolf's goal eating(@4, @6)
     Kept as facts (the situation model holds them, with their evidence), read off them when needed (World::Goals):
       met     the aim happened after it (the wolf ate the pig)
       failed  the aim was denied after it (the wolf could not eat the pig / did not)
       open    neither, so far (the story ended with the wolf never eating a pig)
     Why someone wants something (Motive): the premises of a want a rule gave that the aim serves (if an animal is
     hungry it wants to eat; the wolf was hungry; eating the pig is eating), else what their kind does (a wolf eats
     animals: carnivores do; a pig is an animal). Why someone did something (WhyDone): the goal it is (because they
     wanted to), else the nearest goal of theirs open at the time: probably, as a means to it.
     PROBLEM: goals don't nest yet (one serving another); a means is any act of the owner while a goal is open
     (stage 2: what acts cause and need says which serve: blowing the house down removes what's between them)
     PROBLEM: a rule's conclusion takes the rule's tense (the wolf was hungry => the wolf wants to eat) */
  struct Goal {
    uint32_t owner = 0;   //referent
    uint32_t fact = 0;    //the fact's term: PAST(wanting(@4, eating(@4, @6)))
    uint32_t aim = 0;     //the clause wanted, untensed: eating(@4, @6)
    int when = 0, line = 0;
    char status = 'o';    //o open, m met, f failed
    bool told = false;    //said (else a rule gave it: hungry => wants to eat)
    bool guessed = false; //guessed from what its owner's kind does, to explain an act (OUTCOMES: why did the wolf come?)
    uint32_t act = 0;     //guessed: the act it explains (PAST(to(coming(@11), @6)))
    float p = 0;          //guessed: how likely it is the goal
    int hyp = -1;         //guessed: its explanation (World::hyps, EXPLAINING)
    bool operator==(const Goal&) const = default;
  };
  //t without its tense, aspect, modals and negations (which flip neg): could(not(eating(@4, @6))) => eating(@4, @6)
  static uint32_t Untensed(uint32_t t, bool& neg) {
    for (;;) {
      Term x = T(t);
      if (x.k != TK::App || x.args.size() != 2) { return t; }
      std::string h = Name(x.args[0]);
      if (h == "not") { neg = !neg; }
      else if (!IsTagSym(x.args[0]) && h != "could" && h != "can" && h != "would" && h != "will" && h != "might") { return t; }
      t = x.args[1];
    }
  }
  static bool GoalVerb(uint32_t h) { uint32_t n = NodeOf(h); return n && tree.Flag(n, "goal"); }
  //The aim of goal clause c (wanting(@4, eating(@4, @6)) => eating(@4, @6)) and its owner, 0 if c isn't one
  static uint32_t AimOf(uint32_t c, uint32_t* owner = nullptr) {
    if (!IsApp(c) || Arity(c) != 2 || !GoalVerb(Head(c)) || !IsClause(Arg(c, 2))) { return 0; }
    if (owner) { *owner = RefId(Arg(c, 1)); }
    if (uint32_t in = Arg(c, 2); Arity(in) == 1 && TimePhrase(Head(in))) { return Arg(in, 1); }  //wanted, once upon a time, to climb a wall
    return Arg(c, 2);
  }
  //Who does clause c: its verb's subject, under particles and places (down(blowing(@4), @5) => @4), 0 if not a referent
  static uint32_t Agent(uint32_t c) {
    Term x = T(c);
    if (x.k != TK::App || x.args.size() < 2) { return 0; }
    if (IsVerb(x.args[0])) { return RefId(x.args[1]); }
    return IsClause(x.args[1]) ? Agent(x.args[1]) : 0;
  }
  //The kind a referent or kind phrase is (@6 => pig, PLURAL(animal) => animal), 0 if none
  uint32_t KindIn(uint32_t t) const {
    if (uint32_t id = RefId(t)) { return id < ents.size() ? ents[id].Kind() : 0; }
    uint32_t w = KindWord(t);
    return w ? NodeOf(w) : 0;
  }
  //Does argument g cover a: the same, anything (_), or a kind a is one of (PLURAL(animal) covers @6, a pig)
  bool Covers(uint32_t g, uint32_t a) const {
    if (g == a || Name(g) == "_") { return true; }
    if (RefId(g)) { return false; }
    uint32_t k = KindIn(g), ak = KindIn(a);
    return k && ak && tree.Is(ak, k);
  }
  //Does doing a do g: the same verb or one under it, each of g's arguments covering a's (eating(@4) is served by
  //eating(@4, @6); eating(_, PLURAL(animal)) by eating(@4, @6), a pig)
  bool Serves(uint32_t g, uint32_t a) const {
    if (g == a) { return true; }
    Term gx = T(g), ax = T(a);
    if (gx.k != TK::App || ax.k != TK::App || gx.args.size() > ax.args.size()) { return false; }
    uint32_t gv = NodeOf(gx.args[0]), av = NodeOf(ax.args[0]);
    if (gx.args[0] != ax.args[0] && !(gv && av && tree.Is(av, gv))) { return false; }
    for (int i = 1; i < gx.args.size(); i++) { if (!Covers(gx.args[i], ax.args[i]) && !Serves(gx.args[i], ax.args[i])) { return false; } }
    return true;
  }
  //Is state c what doing g brings its doer (the dictionary's brings: escaping(@5): being(@5, free))?
  bool Attains(uint32_t g, uint32_t c) const {
    if (!IsApp(g) || !IsApp(c) || Arity(g) < 1 || Arity(c) != 2 || NodeOf(Head(c)) != CORE(being) || Arg(g, 1) != Arg(c, 1)) { return false; }
    const Prop* p = tree.PropOf(NodeOf(Head(g)), "brings");
    uint32_t s = NodeOf(Arg(c, 2));
    return p && s && IsIn(tree.Name(s), p->words);
  }
  //Goals held, in told order (of owner who, 0: everyone's), each with how it turned out so far
  std::vector<Goal> Goals(uint32_t who = 0) const {
    std::vector<Goal> out;
    for (const Fact& f : facts) {
      bool neg = false;
      Goal g;
      if (f.generic || !f.sure.Believed()) { continue; }
      g.aim = AimOf(Untensed(f.term, neg), &g.owner);
      if (!g.aim || neg || !g.owner || (who && g.owner != who)) { continue; }
      const Entity& e = ents[g.owner];
      bool guessed = TermStr(e.head).ends_with("*");  //wolf*: an unknown kind that wants is one that can
      if (!(IsPerson(e) || IsAnimal(e) || guessed) || Agent(g.aim) != g.owner) { continue; }  //a salad needs preparing: no one's goal
      g.fact = f.term;
      g.when = f.when;
      g.line = f.line;
      g.told = f.Heard();
      Became(g);
      out.push_back(g);
    }
    //for (Goal g : guesses) {  //guessed to explain an act (OUTCOMES), unless a goal was told that it is
    for (int i = 0; i < hyps.size(); i++) {  //guessed to explain an act or a need (EXPLAINING), unless a goal was told that it is
      const Hyp& h = hyps[i];
      if (!h.aim || (who && h.owner != who)) { continue; }
      if (h.prior <= 0) { continue; }  //taken out (Suppose, ThinkAs: what it explained is gone)
      Goal g;
      g.owner = h.owner;
      g.aim = h.aim;
      g.fact = h.claim;
      g.when = h.when;
      g.line = h.line;
      g.guessed = h.why != "told";  //told why (MOTIVES): known, not guessed
      g.act = h.act;
      g.hyp = i;
      g.p = Chance(h, EVER);
      bool known = std::ranges::any_of(out, [&](const Goal& o) { return o.owner == g.owner && o.line == g.line && (Serves(o.aim, g.aim) || Serves(g.aim, o.aim)); });
      if (known) { continue; }
      Became(g);
      out.push_back(g);
    }
    return out;
  }
  //What became of goal g: met (its aim happened after it), failed (denied after it), else open
  void Became(Goal& g) const {
    for (const Fact& h : facts) {
      bool n = false;
      if (h.generic || h.when <= g.when || h.line != g.line || !Serves(g.aim, Untensed(h.term, n))) { continue; }
      if (h.sure.Believed() != n) { g.status = 'm'; }
      else if (h.sure.Believed() || h.sure.Doubted()) { g.status = 'f'; }
    }
  }
  /* Why owner would want aim, as the reasons to say (empty: none known); sure: whether they hold for certain (a rule
     for all of the kind) or probably:
       a want a rule gave that aim serves      its premises: the wolf was hungry
       what the owner's kind does that it is   a wolf eats animals, and a pig is an animal */
  std::vector<uint32_t> Motive(uint32_t owner, uint32_t aim, bool& sure) const {
    for (const Fact& f : facts) {  //a want a rule gave: hungry => wants to eat
      bool neg = false;
      uint32_t o = 0, g = AimOf(Untensed(f.term, neg), &o);
      if (!g || neg || o != owner || !Serves(g, aim) || f.sure.Doubted()) { continue; }
      for (const Reason& r : f.why) {
        if (r.against || r.premises.empty() || PremiseSure(r) < MERGE_AT) { continue; }
        sure = r.Strict() && f.sure.Believed();
        std::vector<uint32_t> ps = r.premises;
        for (uint32_t& p : ps) {  //as told (the wolf was hungry), not in the rule's tense
          bool n1 = false, n2 = false;
          uint32_t pc = Untensed(p, n1);
          for (const Fact& h : facts) { if (h.Heard() && !h.generic && Untensed(h.term, n2 = false) == pc && n1 == n2) { p = h.term; break; } }
        }
        return ps;
      }
    }
    uint32_t k = owner < ents.size() ? ents[owner].Kind() : 0;
    if (!k) { return {}; }
    uint32_t kw = NodeWord(k);
    for (const SlotEntry& sl : tree.SlotEntries(k, CORE(behavior))) {  //a wolf eats animals
      if (!sl.sure.Believed() || sl.share.None() || !Serves(sl.val, aim)) { continue; }
      Share sh = sl.from == k ? sl.share : ALL;
      sure = sl.share.All();
      std::vector<uint32_t> out{SharedDoes(sl.val, kw, sh)};
      Term v = T(sl.val), a = T(aim);
      for (int i = 2; i < v.args.size(); i++) {  //and a pig is an animal (what the aim is done to, as the kind says)
        uint32_t c = KindIn(v.args[i]), ak = KindIn(a.args[i]);
        if (c && ak && ak != c && !RefId(v.args[i])) { out.push_back(Present(MkApp(W(CORE(being)), {AKind(ak), AKind(c)}))); }
      }
      return out;
    }
    return {};
  }
  /* Which of goals gs (their owner's) act c, done at when on line, serves: what they wanted it for (why did the wolf
     come? to eat), -1 if none. The goal it is, else the nearest open one, told before what a rule gave */
  int BestGoal(const std::vector<Goal>& gs, uint32_t c, int when, int line) const {
    int best = -1;
    for (int i = 0; i < gs.size(); i++) {
      const Goal& g = gs[i];
      if (g.line != line) { continue; }
      if (Serves(g.aim, c)) { return i; }  //it is what they wanted: because they wanted to
      if (g.status == 'm' && when && g.when < when) { continue; }  //met before: done with
      if (best >= 0 && gs[best].told && !g.told) { continue; }  //what was said first, then what a rule gave
      if (best < 0 || (g.told && !gs[best].told) || std::abs(g.when - when) < std::abs(gs[best].when - when)) { best = i; }
    }
    return best;
  }
  bool HeardAny() const { return std::ranges::any_of(facts, [](const Fact& f) { return !f.generic && f.Heard(); }); }
  /* What brought on c (what owner did or felt at when, with no goal it's for): the nearest told before it, up to
     STIRRED_BACK events: how they felt or what they needed (she was afraid: she ran away); for what isn't done on purpose
     (laughing, being angry), what someone else did to or said to them, or what they failed at. 0 if nothing */
  static constexpr int STIRRED_BACK = 3;
  uint32_t Stirred(uint32_t owner, uint32_t c, int when, int line) const {
    if (!when) { return 0; }
    std::vector<const Fact*> ev = Events();
    int back = 0;
    bool meant = Deliberate(c);
    for (int i = (int)ev.size() - 1; i >= 0 && back < STIRRED_BACK; i--) {
      const Fact& f = *ev[i];
      if (f.line != line || f.when >= when) { continue; }
      back++;
      bool n = false, near = false;
      uint32_t fc = Told(f, n, near);
      if (fc == c) { continue; }
      uint32_t doer = Agent(fc), vc = VerbClause(fc);
      bool is = vc && NodeOf(Head(vc)) == CORE(being) && Arity(vc) == 2;
      if (is && RefId(Arg(vc, 1)) == owner && !n) {
        uint32_t a = Arg(vc, 2);
        while (IsApp(a, 1) && BranchNodeOf(Head(a)) == CORE(adverb)) { a = Arg(a, 1); }
        uint32_t y = NodeOf(a);
        if (y && (tree.Is(y, CORE(mood)) || tree.PropOf(y, "seeks"))) { return f.term; }
      }
      if (meant && back == 1 && !n && !is && Leaves(c) && doer != owner && doer && Animate(doer) && HasRef(vc, owner) && !Benefits(fc)) { return f.term; }  //the children frightened him, and he flew away
      if (n && doer == owner && back == 1 && !is && std::ranges::any_of(std::vector<uint32_t>{fc, f.term}, [&](uint32_t u) { return Named(u, "could"); })) { return f.term; }  //he could not escape. he roared
      if (uint32_t o = !n && vc && NodeOf(Head(vc)) == CORE(becoming) ? RefId(Arg(vc, 1)) : 0; o && ents[o].Owner() == owner && !(IsApp(c) && Head(c) == Head(fc))) { return f.term; }  //his heart became cold: he was mean
      if (meant || is) { continue; }
      if (doer != owner ? doer && Animate(doer) && HasRef(fc, owner) : n) { return n ? Negated(f.term) : f.term; }
    }
    return 0;
  }
  //away(flying(@9)): going from where one is
  static bool Leaves(uint32_t c) {
    uint32_t v = VerbClause(c);
    return v && Named(c, "away") && Arity(v) == 1;
  }
  //Is there a word whose concept is called k in t?
  static bool Named(uint32_t t, const std::string& k) {
    Term x = T(t);
    if (x.k == TK::App) { return std::ranges::any_of(x.args, [&](uint32_t a) { return Named(a, k); }); }
    return NodeOf(t) && tree.Name(NodeOf(t)) == k;
  }
  static bool HasRef(uint32_t t, uint32_t id) {
    if (RefId(t)) { return RefId(t) == id; }
    if (!IsApp(t)) { return false; }
    for (uint32_t a : T(t).args) { if (HasRef(a, id)) { return true; } }
    return false;
  }
  /* Why was pos (a fact or a supposed one, its referents in: PAST(wanting(@4, eating(@4, @6)))) done or wanted? By
     the goal's motive, or the act's goal; 0 if neither is known */
  uint32_t WhyDone(uint32_t pos, uint32_t raw = 0) {
    bool neg = false;
    uint32_t c = Untensed(pos, neg), owner = 0;
    if (neg) { return 0; }
    for (const Goal& g : std::ranges::any_of(facts, [&](const Fact& f) { bool n = false; return !f.generic && Untensed(f.term, n) == c; }) ? std::vector<Goal>{} : Goals(Agent(c))) {  //why did Gerda look for Kay? she wanted to because she missed Kay: what the want came of
      if (CanonTerm(g.aim) != CanonTerm(c)) { continue; }
      for (auto& [e, why] : causes) {
        if (e != g.fact || why.empty()) { continue; }
        std::vector<bool> said(ents.size(), true);
        return MkApp(W(CORE(because)), {Speakable(pos, said), Speakable(why[0], said)});
      }
    }
    if ((Benefits(c) || (VerbClause(c) && tree.Flag(NodeOf(Head(VerbClause(c))), "prevents"))) && Agent(c)) {  //why did the mouse help the lion? the lion had let her go: good done back (MORALS: repaid)
      std::vector<const Fact*> ev = Events();
      for (const Deed& d : Deeds(ev)) {
        if (d.to != Agent(c) || !HasRef(c, d.doer) || std::ranges::any_of(Deeds(ev), [&](const Deed& o) { return o.fact->when < d.fact->when && o.doer == d.to && o.to == d.doer; })) { continue; }
        std::vector<bool> said(ents.size(), true);
        return MkApp(W(CORE(because)), {Speakable(Probably(pos), said), Speakable(d.fact->term, said)});
      }
    }
    bool told = false;
    for (const Fact& f : facts) { bool n = false; told |= !f.generic && Untensed(f.term, n) == c; }
    if (Shape sh; !told && raw) {  //the event asked about, by shape (why did the wolf blow the house down? the first one)
      auto ms = Matching(raw, sh);
      if (!ms.empty()) { pos = ms[0].first->term; c = Untensed(pos, neg); }
    }
    if (!told) {  //why did the man give John a gift? (a gift: whichever he gave)
      for (const Fact& f : facts) {
        bool n = false;
        if (!f.generic && f.Heard() && Loosely(c, Untensed(f.term, n))) { pos = f.term; c = Untensed(pos, n); }
      }
    }
    std::vector<bool> said(ents.size(), true);
    uint32_t because = W(CORE(because));
    auto reasons = [&](const std::vector<uint32_t>& parts) {
      std::vector<uint32_t> ps;
      for (uint32_t p : parts) { ps.push_back(Speakable(p, said)); }
      return And(ps);
    };
    uint32_t head = pos;  //why would the wolf try to eat the pigs? The wolf would try ...
    if (uint32_t u = Unclear(pos, head)) { return u; }  //possibly because ..., or possibly because ... (EXPLAINING)
    if (uint32_t aim = AimOf(c, &owner); aim && owner) {  //a goal: why they want it
      bool sure = false;
      std::vector<uint32_t> parts = Motive(owner, aim, sure);
      if (parts.empty()) { return 0; }
      uint32_t as = Speakable(head, said);
      return MkApp(because, {sure ? as : Probably(as), reasons(parts)});
    }
    owner = Agent(c);
    if (!owner) { return 0; }
    int when = 0, line = this->line;  //an act: the goal it serves
    for (const Fact& f : facts) {
      bool n = false;
      if (!f.generic && Untensed(f.term, n) == c && !n) { when = f.when; line = f.line; }
    }
    std::vector<Goal> gs = Goals(owner);
    int bi = BestGoal(gs, c, when, line);
    const Goal* best = bi < 0 ? nullptr : &gs[bi];
    if (!(best && (Serves(best->aim, c) || (best->hyp >= 0 && best->when == when)))) {  //no goal it is or was guessed for
      if (uint32_t s = Stirred(owner, c, when, line)) {  //it was angry: the mouse woke it. she ran away: she was afraid
        uint32_t as = Speakable(head, said);
        return MkApp(because, {Probably(as), Speakable(s, said)});
      }
      if (uint32_t vc = VerbClause(c); vc && tree.Flag(NodeOf(Head(vc)), "state")) { best = nullptr; }  //being angry isn't done for anything
    }
    if (!best) {  //no goal: fear, if it was afraid then (the first pig ran to the second house: the wolf wanted to eat it)
      const Feeling* fear = nullptr;
      for (const Fact& f : facts) {
        if (f.generic || !f.when || f.line != line || (when && f.when >= when)) { continue; }
        for (const Feeling& x : f.felt) { if (x.who == owner) { fear = std::string(x.kind) == "afraid" ? &x : nullptr; } }
      }
      if (!fear) { return 0; }
      uint32_t was = MkApp(MkTag("PAST"), {MkApp(W(CORE(being)), {Ref(owner), Word("afraid", "mood")})});
      return MkApp(because, {Probably(Speakable(head, said)), Speakable(was, said)});
    }
    uint32_t as = Speakable(head, said);
    //bool direct = Serves(best->aim, c);
    //return MkApp(because, {direct ? as : Probably(as), reasons({best->fact})});
    bool direct = Serves(best->aim, c) || (best->hyp >= 0 && best->when == when);  //the act it was guessed or told of: it was done, the reason is what's guessed
    uint32_t why = best->guessed ? Probably(Speakable(best->fact, said)) : reasons({best->fact});
    return MkApp(because, {direct ? as : Probably(as), why});
  }

  /******************** CHANGES ***********************/
  /* What acts change (THINKING stage 2: effects and lasting states), worked out each review from the told events:
       told causes           the pig ran because the wolf came / the wolf came so the pig ran: a reason for the effect
                             (premise: the cause)
       a particle's result   the wolf blew the house down => the house is down (the particle said of the object, or of
                             the subject when there's none: the house fell down)
       becoming              became a swan: is one
       what the verb causes  causes (kill > die, feed > eat, scare > fear): the effect done by what was acted on
     A resulting state lasts until something ends it: its denial or an opposite said of the same one later, or
     (a need) the goal it makes one want met (GOALS: a hungry wolf that eats isn't hungry after). Lasting to the end of
     its timeline it's said in the present (the house is down), else in the past (the house was down)
     PROBLEM: causes from stories (X then Y, over many) aren't counted yet; told ones stay with their story */
  //std::vector<std::pair<uint32_t, uint32_t>> causes;  //told: (effect, cause), as facts
  Bank<std::pair<uint32_t, std::vector<uint32_t>>> causes;  //told: (effect, its causes), as facts: A because B and C
  uint32_t last = 0;  //the fact the clause absorbed last became
  /******************** HEDGES ***********************/
  /* A likelihood adverb said of a whole clause (the wolf was probably hungry): what's said, believed only as far as
     the speaker said they were sure (the adverb's likely property: probably 0.75, possibly 0.4), kept on the
     evidence (Just::likely). Answered and recounted with the hedge (The wolf was probably hungry) unless someone
     says it plainly */
  float hedge = 1;  //the clause being absorbed: how sure its speaker said they were
  static float Likely(uint32_t adv) {
    uint32_t n = NodeOf(adv);
    const Prop* p = n && BranchNodeOf(adv) == CORE(adverb) ? tree.PropOf(n, "likely") : nullptr;
    if (!p) { return 0; }
    return p->range ? (float)p->typ : !p->words.empty() ? std::strtof(p->words[0].c_str(), nullptr) : 0;  //a number is a range
  }
  //PAST(probably(X)), probably(PAST(X)) => PAST(X), with like the adverb's likelihood; t as is (like 1) if none
  static uint32_t Unhedged(uint32_t t, float& like) {
    like = 1;
    Term x = T(t);
    if (x.k != TK::App || x.args.size() != 2) { return t; }
    if (float l = Likely(x.args[0])) { like = l; return x.args[1]; }
    if (IsTagSym(x.args[0]) && IsApp(x.args[1], 1)) {
      if (float l = Likely(Head(x.args[1]))) { like = l; return MkApp(x.args[0], {Arg(x.args[1], 1)}); }
    }
    return t;
  }
  //t said with a hedge as sure as like: probably (0.6 or more), else possibly
  static uint32_t Hedged(uint32_t t, float like) { return like >= 0.6f ? Probably(t) : Possibly(t); }
  Bank<uint32_t> absorbed;  //every fact clauses became, in order (an and-clause: each)
  //A concept's words: its name, then its synonyms (dying, die)
  static std::vector<std::string> Spellings(uint32_t n) {
    std::vector<std::string> out{tree.Name(n)};
    for (uint32_t s : tree.nodes[n].syns) { out.push_back(syms.Name(tree.senses[s].sym)); }
    return out;
  }
  //The concepts property p of doing n names: killing causes dying; dying leaves dead
  static std::vector<uint32_t> Named1(uint32_t n, const char* p) {
    std::vector<uint32_t> out;
    std::string no;
    for (uint32_t k = n; k && tree.IsVerbConcept(k) && out.empty(); k = tree.nodes[k].parent) {  //murdering, as killing does
      if (const Prop* x = tree.PropOf(k, p)) { for (const std::string& w : x->words) { if (const uint32_t m = tree.Find(w, no)) { out.push_back(WordTerm(m)); } } }
    }
    return out;
  }
  //What doing c (untensed) brings about: states (being(@9, down)) and events (dying(@5))
  static std::vector<uint32_t> EffectsOf(uint32_t c) {
    std::vector<uint32_t> out;
    Term x = T(c);
    if (x.k != TK::App) { return out; }
    if (x.args.size() == 2 && Speaker::HasType(x.args[0], "adverb.particle") && IsClause(x.args[1])) {  //down(blowing(@4, @9)): the house is down
      uint32_t v = x.args[1];
      uint32_t who = Arity(v) >= 2 ? Arg(v, Arity(v)) : Arg(v, 1);
      uint32_t vn = NodeOf(Head(v));
      bool mental = vn && std::ranges::any_of(std::vector<uint32_t>{CORE(seeing), CORE(knowing), CORE(thinking), CORE(saying)}, [&](uint32_t m) { return tree.Is(vn, m); });
      if (RefId(who) && !mental) { out.push_back(MkApp(W(CORE(being)), {who, x.args[0]})); }  //looked the word up: it isn't up
      x = T(v);
    }
    uint32_t vn = NodeOf(x.args[0]);
    if (vn == CORE(becoming) && x.args.size() == 3 && RefId(x.args[1]) && !RefId(x.args[2])) { out.push_back(MkApp(W(CORE(being)), {x.args[1], x.args[2]})); }
    if (vn && IsAction(vn) && x.args.size() >= 3 && RefId(x.args[2])) {
      for (uint32_t e : Named1(vn, "causes")) { out.push_back(MkApp(e, {x.args[2]})); }  //kill > die: what was killed dies
    }
    if (vn && IsAction(vn) && x.args.size() >= 2) {  //die => dead (leaves): the object, else the subject
      uint32_t who = x.args.size() >= 3 ? x.args[2] : x.args[1];
      for (uint32_t a : Named1(vn, "leaves")) { if (RefId(who)) { out.push_back(MkApp(W(CORE(being)), {who, a})); } }
      if (const uint32_t q = x.args.size() >= 3 && RefId(who) ? Left(vn) : 0) { if (const uint32_t so = MkApp(W(CORE(being)), {who, WordTerm(q)}); !IsIn(so, out)) { out.push_back(so); } }  //closed the door: it's closed
    }
    return out;
  }
  //Do qualities a and b mean the opposite? By what the entry it learned either from says
  static bool Opposites(uint32_t a, uint32_t b) {
    if (Opposed(a, b)) { return true; }
    const auto says = [](uint32_t x, uint32_t y) {
      const Prop* p = tree.PropOf(x, "against");
      return p && std::ranges::any_of(p->words, [&](const std::string& w) { return std::ranges::any_of(tree.SensesOf(w), [&](uint32_t s) { return tree.senses[s].node == y; }); });
    };
    if (says(a, b) || says(b, a)) { return true; }
    return false;
  }
  //Is state s (untensed: being(@4, hungry)) ended by fact term t, said or done later (its denial, its opposite, the
  //goal it makes one want met)?
  bool Ends(uint32_t s, uint32_t t) const {
    bool neg = false;
    uint32_t c = Untensed(t, neg);
    if (c == s) { return neg; }
    if (neg || (NodeOf(Head(s))) != CORE(being) || Arity(s) != 2) { return false; }
    uint32_t who = Arg(s, 1);
    if (IsApp(c, 2) && Head(c) == Head(s) && Arg(c, 1) == who && NodeOf(Arg(s, 2))) {  //alive, after dead
      //for (uint32_t o : LinkedTo(NodeOf(Arg(s, 2)), 'a', "!")) { if (o == Arg(c, 2)) { return true; } }
      if (NodeOf(Arg(c, 2)) && Opposites(NodeOf(Arg(s, 2)), NodeOf(Arg(c, 2)))) { return true; }
    }
    if (NodeOf(Head(c)) != CORE(being) && NodeOf(Arg(s, 2))) {  //woke up: awake, so no longer asleep
      for (uint32_t e : EffectsOf(c)) { if (IsApp(e, 2) && NodeOf(Head(e)) == CORE(being) && Ends(s, Present(e))) { return true; } }
    }
    for (auto [rule, sure] : Rules()) {  //a need met: if an animal is hungry it wants to eat, and it ate
      bool n1 = false, n2 = false;
      uint32_t con = Untensed(Arg(rule, 1), n1), pre = Untensed(Arg(rule, 2), n2);
      if (n1 || n2 || (NodeOf(Head(pre))) != CORE(being) || Arity(pre) != 2 || Arg(pre, 2) != Arg(s, 2)) { continue; }
      uint32_t aim = AimOf(con);
      if (aim && IsClause(aim) && Arity(aim) >= 1 && Agent(c) == RefId(who)) {
        std::map<uint32_t, uint32_t> b;
        b[VarId(Arg(pre, 1))] = who;
        if (Serves(Subst(aim, b), c)) { return true; }
      }
    }
    return false;
  }
  //Effects of the told events, each lasting until ended; told causes as reasons
  void Effects() {
    for (auto& [e, c] : causes) {
      Reason r;
      r.premises = c;
      r.support = false;  //said so: an explanation, the effect is believed for being told
      Derive(e, r, false);
    }
    struct Ev { uint32_t term; int when, line; };
    std::vector<Ev> evs;
    for (const Fact* f : Events()) { evs.push_back({f->term, f->when, f->line}); }
    for (int i = 0; i < evs.size(); i++) {
      bool neg = false;
      uint32_t c = Untensed(evs[i].term, neg);
      if (neg || IsTagSym(Head(evs[i].term)) == false) { continue; }  //could not blow it down: nothing changed
      uint32_t tense = Head(evs[i].term);
      for (uint32_t e : EffectsOf(c)) {
        Reason r;
        r.premises = {evs[i].term};
        bool state = (NodeOf(Head(e))) == CORE(being);
        bool lasts = true;
        for (int j = i + 1; j < evs.size() && lasts; j++) { if (evs[j].line == evs[i].line && Ends(e, evs[j].term)) { lasts = false; } }
        for (const Fact& f : facts) { if (lasts && f.Heard() && f.when > evs[i].when && f.line == evs[i].line && Ends(e, f.term)) { lasts = false; } }
        Derive(state && lasts ? Present(e) : MkApp(tense, {e}), r, false);  //the house is down; the wolf died
        uint32_t ev = MkApp(tense, {e});
        if (!state && evs.size() < 64 && std::ranges::none_of(evs, [&](const Ev& v) { return v.term == ev; })) { evs.push_back({ev, evs[i].when, evs[i].line}); }  //its effects too: died => dead
      }
    }
  }

  /* A particle heard after a known verb's object (he played the story down: down(PAST(play(he, the(story))))) teaches that the
     verb takes it, so it's read before the object too (he cut down the bush: Parser.h Settle, the dictionary's
     particles). A verb learned from an entry with none listed starts from grammar.txt's particles-guessed, those it took
     already; a guessed verb (zorp*) has no concept to keep it on, and takes those anyway. Noted like any change to the
     dictionary (Undo.h): a correction takes it back */
  void LearnParticle(uint32_t t) {
    Term x = T(t);
    if (x.k != TK::App || x.args.size() != 2) { return; }
    if (IsTagSym(x.args[0]) || Name(x.args[0]) == "not" || NodeOf(x.args[0]) == CORE(not_)) { LearnParticle(x.args[1]); return; }
    if (!Particle(x.args[0])) { return; }
    uint32_t c = x.args[1];
    while (IsApp(c, 1) && (IsTagSym(Head(c)) || Name(Head(c)) == "not")) { c = Arg(c, 1); }
    uint32_t v = IsApp(c) && Arity(c) >= 2 && BranchNodeOf(Head(c)) == CORE(action) ? NodeOf(Head(c)) : 0;
    if (!v || Name(Arg(c, 1)) == "_" || Name(Arg(c, 2)) == "_" || IsClause(Arg(c, 2))) { return; }  //an object said, not a passive's gap
    std::string pn = tree.Name(WordNode(x.args[0]));
    Prop p;
    if (const Prop* had = tree.PropOf(v, "particles")) { p = *had; }
    else if (tree.nodes[v].props.contains("from")) { p.words = lex.Role("particles-guessed"); }
    if (p.Has(pn)) { return; }
    p.words.push_back(pn);
    tree.nodes[v].props["particles"] = p;
  }

  /* A particle read as modifying a copula with no subject (is the house down? => down(PRESENT(being(_, the(house))))):
     the state it is, the particle said of the subject (PRESENT(being(the(house), down)))
     //PROBLEM: the parse should read it so (a particle as the copula's complement) (done: types.txt adverb.particle ADJ;
     //kept for a reading that still comes this way) */
  static uint32_t Resultative(uint32_t t) {
    Term x = T(t);
    if (x.k != TK::App) { return t; }
    if (x.args.size() == 2 && Particle(x.args[0]) && Name(x.args[1]) == "_") { return x.args[0]; }  //the house is down(_)
    if (uint32_t c = x.args.size() == 2 && Particle(x.args[0]) ? x.args[1] : 0; c && IsApp(c, 2) && (NodeOf(Head(c))) == CORE(being) && Name(Arg(c, 1)) == "_") {
      return MkApp(Head(c), {Arg(c, 2), x.args[0]});  //PRESENT(down(being(_, the(house))))
    }
    if (x.args.size() == 2 && Particle(x.args[0])) {
      uint32_t in = x.args[1];
      if (IsApp(in, 1) && IsTagSym(Head(in))) {
        uint32_t c = Arg(in, 1);
        if (IsApp(c, 2) && (NodeOf(Head(c))) == CORE(being) && Name(Arg(c, 1)) == "_") {
          return MkApp(Head(in), {MkApp(Head(c), {Arg(c, 2), x.args[0]})});
        }
      }
    }
    std::vector<uint32_t> a;
    bool changed = false;
    for (int i = 1; i < x.args.size(); i++) { a.push_back(Resultative(x.args[i])); changed |= a.back() != x.args[i]; }
    return changed ? MkApp(x.args[0], a) : t;
  }

  /******************** PREDICTION ***********************/
  /* How did someone turn out (THINKING stage 3)? Worked forward from how their story ended, as an opinion:
       an aim never met stays unmet (what isn't changed lasts: CHANGES)   the wolf probably did not eat the first pig
       the need behind it stays too: told (he was hungry), or a state whose definition says it's a need or desire to do the aim
       (hungry: feeling a need or desire to eat food), or one a rule says makes one want it
                                                                          the wolf was probably hungry because the
                                                                          wolf did not eat the first pig
     As sure as its weakest step: what follows the story isn't told, so probably.
     What happened to someone: the last told event done to them (the wolf blew the first house down)
     PROBLEM: what usually follows (a hungry animal that can't eat looks for food elsewhere, or starves) isn't known:
     stories would teach it (CHANGES: causes from stories)
     PROBLEM: only an unmet goal is predicted from; a met one (the wolf ate the pig) says only what happened */
  static inline std::function<std::vector<std::string>(uint32_t)> math;  //a proof of a mathematical statement (Math.h), its steps said; none if it isn't one
  //Text said as it is (a proof's steps): a reply that's already words
  static uint32_t Quoted(const std::string& s) { return MkTag("\"" + s); }
  static bool IsQuoted(uint32_t t, std::string& s) {
    if (T(t).k != TK::Sym || T(t).s) { return false; }
    std::string n = Name(t);
    if (!n.starts_with("\"")) { return false; }
    s = n.substr(1);
    return true;
  }
  static inline std::function<uint32_t(const std::string&)> lookup;  //looks a word up (Tai::LookUp, when reading), 0 if not
  static bool Mentions(uint32_t t, uint32_t id) {
    if (RefId(t) == id) { return true; }
    Term x = T(t);
    if (x.k != TK::App) { return false; }
    for (int i = 1; i < x.args.size(); i++) { if (Mentions(x.args[i], id)) { return true; } }
    return false;
  }
  //States that make one want to do aim's verb: by its definition (hungry: a need or desire to eat) and the rules' (if an animal
  //is hungry it wants to eat), as adjective words the tree knows
  std::vector<uint32_t> NeedsFor(uint32_t aim) {
    std::vector<uint32_t> out;
    auto add = [&](uint32_t w) { if (w && !IsIn(w, out)) { out.push_back(w); } };
    for (auto [rule, sure] : Rules()) {
      bool n1 = false, n2 = false;
      uint32_t con = Untensed(Arg(rule, 1), n1), pre = Untensed(Arg(rule, 2), n2), g = AimOf(con);
      if (!n1 && !n2 && g && (NodeOf(Head(pre))) == CORE(being) && Arity(pre) == 2 && IsApp(g) && IsApp(aim) && Head(g) == Head(aim)) { add(Arg(pre, 2)); }
    }
    uint32_t v = NodeOf(Head(aim));
    if (!v) { return out; }
    for (uint32_t q = 1; q < tree.nodes.size(); q++) {  //hungry seeks eating
      const Prop* p = tree.nodes[q].live && IsAdjective(q) ? tree.PropOf(q, "seeks") : nullptr;
      std::string no;
      if (p && p->words.size() == 1 && p->words[0] != "no" && tree.Find(p->words[0], no) == v) { add(WordTerm(q)); }
    }
    return out;
  }
  //How who turned out after their story ended (0 if nothing is known to work from)
  /******************** OPINIONS ***********************/
  /* What this mind makes up its own mind about while thinking (a prediction: the wolf was hungry; a choice: you should
     eat the apples) is its belief too, not only something said: kept with its reason (Reason::own) and rederived
     each review like any conclusion, so it lasts only while what it rests on is believed, and yields to what's told.
     As sure as its weakest premise times how often such a guess holds (GUESS: more often than not, not always): told
     premises make it probable, said with probably; asked again (was the wolf hungry?) it answers from it, and why
     says its reasons. said: what else it rests on, said with the reasons (the wolf did not eat the first pig: the
     story ended without it), as sure as this mind's own reading (TRUST_SELF). Tai::Opinions lists them with their ranges
     PROBLEM: how often a guess holds is fixed (GUESS); outcomes later told should tune it per kind of guess */
  static constexpr Share GUESS{0.7f, 1};
  Bank<std::pair<uint32_t, Reason>> opined;  //(opinion, its reason)
  void Opine(uint32_t t, const std::vector<uint32_t>& premises, uint32_t said = 0, Share how = GUESS) {
    Reason r;
    r.premises = premises;
    r.rule = said;
    r.sure = TRUST_SELF;
    r.share = how;
    r.own = true;
    for (auto& [o, w] : opined) { if (o == t && w.premises == premises && w.rule == said) { return; } }
    opined.push_back({t, r});
    Derive(t, r, false);
    for (Fact& f : facts) { if (f.term == t) { Weigh(f); } }
  }
  //Facts this mind holds as its own opinions
  std::vector<const Fact*> Opinions() const {
    std::vector<const Fact*> out;
    for (const Fact& f : facts) { if (std::ranges::any_of(f.why, [](const Reason& r) { return r.own; })) { out.push_back(&f); } }
    return out;
  }

  uint32_t Predict(uint32_t who) {
    int line = -1;
    for (const Fact& f : facts) { if (!f.generic && f.Heard() && f.when && Mentions(f.term, who)) { line = f.line; } }
    if (line < 0) { return 0; }
    const Goal* g = nullptr;
    std::vector<Goal> gs = Goals(who);
    for (const Goal& x : gs) { if (x.line == line && x.status != 'm' && !x.guessed) { g = &x; } }  //the last aim never met (told: a guess is what could happen, OUTCOMES)
    if (!g) { return 0; }
    uint32_t past = MkTag("PAST");
    uint32_t unmet = MkApp(past, {Negated(g->aim)});
    std::vector<bool> said(ents.size(), true);
    for (uint32_t a : NeedsFor(g->aim)) {  //the need behind it, unmet: the wolf was probably hungry
      uint32_t is = MkApp(past, {MkApp(W(CORE(being)), {Ref(who), a})});
      Opine(is, {g->fact}, unmet);  //held, not only said (OPINIONS)
      return MkApp(W(CORE(because)), {Speakable(Probably(is), said), Speakable(unmet, said)});
    }
    return Speakable(Probably(unmet), said);  //the wolf probably did not eat the first pig
  }
  /* A question about how someone turned out (how did the wolf turn out? how do you think the wolf turned out after the
     story ended?): who, 0 if t isn't one */
  uint32_t TurnedOut(uint32_t t) {
    feelWhen = feelEnd = false;
    if ((NodeOf(Head(t))) != CORE(how) || Arity(t) != 1 || !HeadIs(Arg(t, 1), "QUESTION")) { return 0; }
    bool neg = false;
    uint32_t c = Untensed(Arg(Arg(t, 1), 1), neg);
    if ((NodeOf(Head(c))) == CORE(thinking) && Arity(c) == 2) { c = Untensed(Arg(c, 2), neg); }  //do you think
    if ((NodeOf(Head(c))) == CORE(after) && Arity(c) == 2) { c = Untensed(Arg(c, 1), neg); }    //after the story ended
    if (!IsApp(c) || Arity(c) != 1) { return 0; }
    std::string p = tree.Name(NodeOf(Head(c))), v = tree.Name(NodeOf(Head(Arg(c, 1))));
    if (!((p == "out" && v == "turning") || (p == "up" && v == "ending"))) { return 0; }
    asking = true;
    uint32_t r = Resolve(Arg(c, 1));
    asking = false;
    return Arity(r) >= 1 ? RefId(Arg(r, 1)) : 0;
  }
  //A question what happened to someone (QUESTION(to(PAST(happening(what)), the(first(house))))): who, 0 if t isn't one
  uint32_t HappenedQ(uint32_t t) {
    if (!HeadIs(t, "QUESTION") || Arity(t) != 1) { return 0; }
    bool neg = false;
    uint32_t c = Untensed(Arg(t, 1), neg);  //PAST(to(happening(what), X)) in normal form
    if (tree.Name(NodeOf(Head(c))) != "to" || Arity(c) != 2) { return 0; }
    uint32_t h = Untensed(Arg(c, 1), neg);
    if (!IsApp(h) || Arity(h) != 1 || (NodeOf(Head(h))) != CORE(happening) || !IsWhWord(Arg(h, 1))) { return 0; }
    asking = true;
    uint32_t r = Resolve(Arg(c, 2));
    asking = false;
    return RefId(r);
  }
  //What happened to who: the last told event done to them (not by them), else by them
  uint32_t HappenedTo(uint32_t who) {
    const Fact* best = nullptr;
    for (const Fact* f : Events()) {  //what became of it (it broke) before what only had to do with it
      bool neg = false;
      uint32_t c = Untensed(f->term, neg), vc = VerbClause(c);
      if (vc && !neg && Arity(vc) == 1 && RefId(Arg(vc, 1)) == who && Flagged(Head(vc), "harm")) { best = f; }
    }
    if (best) { std::vector<bool> said(ents.size(), true); return Speakable(best->term, said); }
    for (const Fact* f : Events()) {
      bool neg = false;
      uint32_t c = Untensed(f->term, neg);
      if (Mentions(f->term, who) && Agent(c) != who && !AimOf(c)) { best = f; }  //not what someone wanted done
    }
    if (!best) { return 0; }
    std::vector<bool> said(ents.size(), true);
    return Speakable(best->term, said);
  }

  /******************** CHOOSING ***********************/
  /* What should someone do (THINKING stage 4)? A goal with a slot to fill (what should I eat? eating(@2, what)):
       constraints   what the verb expects there (eating: [animal, food]): must hold
       candidates    the referents that meet them, those the chooser has first (I have apples, a salad, a steak)
       preferences   from the chooser's states, as their definitions say them: lazy is "disinclined to work or exertion", so
                     less work is better; work is what a candidate needs done first (a steak needs cooking), as long
                     as the doing lasts (the dictionary's lasts, else CHOOSE_STEP)
       choice        the best scored, said with why: You should eat the apples because you are lazy and the steak
                     needs cooking
     A need with no aim told (what should I do? while hungry) takes the aim it is a need for (hungry, a need or
     desire to eat).
     PROBLEM: one preference (effort); taste, health, cost, what was had last aren't known. With none, the least work
     still wins (said without a because)
     PROBLEM: "salad is food", "beef needs cooking" (bare mass nouns) aren't read as about kinds */
  //Clauses joined as read: and(A, and(B, C)) (A and B and C)
  static uint32_t And(const std::vector<uint32_t>& ps) {
    if (ps.size() == 1) { return ps[0]; }
    return MkApp(W(CORE(and_)), {ps[0], And(std::vector<uint32_t>(ps.begin() + 1, ps.end()))});
  }
  static constexpr double CHOOSE_STEP = 60;  //seconds a needed doing counts with no duration known (one step)
  //Verbs a state is a disinclination to (lazy: disinclined to work or exertion => work), by its definitions
  static std::vector<std::string> Disinclined(uint32_t adj) {
    std::vector<std::string> out;
    bool on = false;
    for (const std::string& w : Meaning(NodeOf(adj))) {
      if (w == ";") { on = false; continue; }
      if (lex.InRole("definition-averse", w)) { on = true; continue; }
      if (on && !lex.InRole("definition-light", w) && !lex.InRole("infinitive", w)) { out.push_back(w); }
    }
    return out;
  }
  //The aims a need state is for (hungry => eating), as verb words the tree knows
  static std::vector<uint32_t> AimsOf(uint32_t adj) {
    std::vector<uint32_t> out;
    const Prop* p = NodeOf(adj) ? tree.PropOf(NodeOf(adj), "seeks") : nullptr;
    std::string no;
    if (p && p->words.size() == 1) { if (const uint32_t v = tree.Find(p->words[0], no); v && IsAction(v)) { out.push_back(WordTerm(v)); } }
    return out;
  }
  //How much doing thing id needs first (seconds), and what: its needing facts (a steak needs cooking)
  double Work(uint32_t id, std::vector<uint32_t>* needs = nullptr) const {
    double w = 0;
    for (const Fact& f : facts) {
      if (f.generic || !f.sure.Believed() || !HeadIs(f.term, "PRESENT")) { continue; }
      uint32_t c = Arg(f.term, 1);
      if (tree.Name(NodeOf(Head(c))) != "needing" || Arity(c) != 2 || RefId(Arg(c, 1)) != id) { continue; }
      uint32_t d = Arg(c, 2), v = IsApp(d) && HeadIs(d, "GERUND") ? Head(Arg(d, 1)) : 0;
      const Prop* p = v && NodeOf(v) ? tree.PropOf(NodeOf(v), "lasts") : nullptr;
      w += p && p->range ? p->typ : CHOOSE_STEP;
      if (needs) { needs->push_back(f.term); }
    }
    return w;
  }
  /* The choice for who in aim (a clause with a wh word in slot i: eating(@2, what)): should(aim filled) because ...,
     0 if no candidate meets what the verb expects there */
  uint32_t Choose(uint32_t who, uint32_t aim, int slot) {
    uint32_t v = NodeOf(Head(aim));
    const std::vector<std::vector<uint32_t>>* ex = v ? tree.Expect(v) : nullptr;
    if (!ex || slot - 1 >= ex->size() || (*ex)[slot - 1].empty()) { return 0; }
    const std::vector<uint32_t>& must = (*ex)[slot - 1];
    std::vector<uint32_t> cands, had;
    for (int id = FIRST_THING; id < ents.size(); id++) {  //what meets the constraint (is food)
      const Entity& e = ents[id];
      if (!e.Kind() || e.hidden || IsPerson(e) || std::ranges::none_of(must, [&](uint32_t k) { return tree.Is(e.Kind(), k); })) { continue; }
      if (!ToldOf(id)) { continue; }  //not one a definition spoke of (a salad tossed)
      cands.push_back(id);
      uint32_t has = Present(MkApp(W(CORE(having)), {Ref(who), Ref(id)}));
      if (SureOf(has).Believed()) { had.push_back(id); }
    }
    if (!had.empty()) { cands = had; }  //what they have, first
    if (cands.empty()) { return 0; }
    std::vector<uint32_t> why;
    bool lazy = false;
    for (const Fact& f : facts) {  //the chooser's states that make a preference: lazy
      if (!f.sure.Believed() || !HeadIs(f.term, "PRESENT") || (NodeOf(Head(Arg(f.term, 1)))) != CORE(being)) { continue; }
      uint32_t c = Arg(f.term, 1);
      if (Arity(c) != 2 || RefId(Arg(c, 1)) != who || Disinclined(Arg(c, 2)).empty()) { continue; }
      lazy = true;
      why.push_back(f.term);
    }
    uint32_t best = 0;
    double least = INFINITY;
    for (uint32_t id : cands) { if (double w = Work(id); w < least) { least = w; best = id; } }  //the least work
    uint32_t next = 0;  //the runner-up: why it lost (said short: the others the same way)
    for (uint32_t id : cands) { if (id != best && Work(id) > least && (!next || Work(id) < Work(next))) { next = id; } }
    //if (lazy && next) { Work(next, &why); }
    for (uint32_t id : cands) { if (lazy && id != best && Work(id) > least) { Work(id, &why); } }  //each that lost: why
    Term x = T(aim);
    std::vector<uint32_t> a(x.args.begin() + 1, x.args.end());
    a[slot - 1] = Ref(best);
    std::vector<bool> said(ents.size(), true);
    uint32_t should = MkApp(W(CORE(should)), {MkApp(x.args[0], a)});
    if (!why.empty()) { Opine(should, why); }  //held: you should eat the apples (OPINIONS)
    uint32_t choice = Speakable(should, said);
    if (!lazy || why.size() < 2) { return choice; }
    std::vector<uint32_t> ps;
    for (uint32_t w : why) { ps.push_back(Speakable(w, said)); }
    return MkApp(W(CORE(because)), {choice, And(ps)});
  }
  /* A question what someone should do (what should I eat? => QUESTION(should(eating(I, what)))): the choice, 0 if t
     isn't one. What should I do? takes the aim of a need they have (hungry: eat what?) */
  uint32_t ShouldQ(uint32_t t) {
    if (!HeadIs(t, "QUESTION") || Arity(t) != 1 || NodeOf(Head(Arg(t, 1))) != CORE(should) || Arity(Arg(t, 1)) != 1) { return 0; }
    uint32_t c = Arg(Arg(t, 1), 1);
    if (!IsApp(c) || Arity(c) < 1) { return 0; }
    asking = true;
    uint32_t who = RefId(Resolve(Arg(c, 1)));
    asking = false;
    if (!who) { return 0; }
    if ((NodeOf(Head(c))) == CORE(doing) && Arity(c) == 2 && IsWhWord(Arg(c, 2))) {  //what should I do? a need's aim
      for (const Fact& f : facts) {
        if (!f.sure.Believed() || !HeadIs(f.term, "PRESENT") || (NodeOf(Head(Arg(f.term, 1)))) != CORE(being)) { continue; }
        uint32_t s = Arg(f.term, 1);
        if (Arity(s) != 2 || RefId(Arg(s, 1)) != who) { continue; }
        for (uint32_t v : AimsOf(Arg(s, 2))) {
          if (uint32_t r = Choose(who, MkApp(v, {Ref(who), W(CORE(what))}), 2)) { return r; }
        }
      }
      return DontKnow();
    }
    Term x = T(c);
    for (int i = 2; i < x.args.size(); i++) {
      if (!IsWhWord(x.args[i])) { continue; }
      std::vector<uint32_t> a(x.args.begin() + 1, x.args.end());
      a[0] = Ref(who);
      uint32_t r = Choose(who, MkApp(x.args[0], a), i);
      return r ? r : DontKnow();
    }
    return 0;
  }

  /******************** PROOF METHODS ***********************/
  /* THINKING stage 6 (begun): ways of building Reasons for a claim, said as steps. Built so far:
       direct          P -> Q by rules forward (REASONS) and back (BACKWARD: Prove)
       contrapositive  P -> Q by ~Q -> ~P (BACKWARD)
       construction    some X are S: one E found with S(E) (is some number even? Yes, two is even)
       counter-example all X are S: one E found without S(E) (are all numbers even? No, one is not even); a kind's
                       exception does the same for kinds (a penguin doesn't fly: not all birds do)
     Examples are searched among the numbers 1..EXAMPLE_MAX, each worked out (Calculated) or proven (Prove).
     PROBLEM: contradiction, induction, cases and general direct proofs (the sum of two even numbers is even) need
     expressions as terms (a + b, 2k), equality and rewriting, and existence (even: two times some number): not built.
     Not finding an example in the range proves nothing (said: I do not know) */
  static constexpr int EXAMPLE_MAX = 20;
  //Is some number / every number S? (t: PRESENT(being(Q(number), S))), by an example; 0 if t isn't one
  uint32_t ByExample(uint32_t t) {
    if (!HeadIs(t, "PRESENT") || Arity(t) != 1) { return 0; }
    uint32_t c = Arg(t, 1);
    if (!IsApp(c) || Arity(c) != 2 || (NodeOf(Head(c))) != CORE(being)) { return 0; }
    uint32_t s = Arg(c, 1);
    if (!IsApp(s) || Arity(s) != 1) { return 0; }
    std::string q = tree.Name(NodeOf(Head(s)));
    bool all = q == "all" || q == "every" || q == "each";
    if (!all && q != "some" && q != "any") { return 0; }
    uint32_t kw = KindWord(Arg(s, 1)), num = CORE(number_thing);
    if (!kw || !num || !NodeOf(kw) || !tree.Is(NodeOf(kw), num)) { return 0; }
    for (int n = 1; n <= EXAMPLE_MAX; n++) {  //from one: the examples one would give first (zero is even, but two is the one said)
      uint32_t claim = Present(MkApp(Head(c), {MkTag(std::to_string(n)), Arg(c, 2)}));
      std::vector<uint32_t> seen, missing;
      float yes = Prove(claim, false, PROVE_DEPTH, seen, missing);
      seen.clear();
      float no = Prove(claim, true, PROVE_DEPTH, seen, missing);
      if (!all && yes >= MERGE_AT && no < MERGE_AT) { return SayYes(claim); }  //two is even
      if (all && no >= MERGE_AT && yes < MERGE_AT) { return SayNo(Negated(claim)); }  //one is not even
    }
    return DontKnow();
  }

  /******************** ANSWERING ***********************/
  /* Questions about kinds, answered from the tree (Tree.h SLOTS):
       what is a hammer for? / what is a hammer used for?   its purpose: A hammer is used for hitting nails.
       what does a car have? / what is a knife made of?     part, material (several values: and)
       what is a hammer?                                    its parent: A hammer is a tool.
       is a hammer a tool? / is a hammer for hitting nails? yes, with what's known: Yes. A hammer is a tool.
       is a dog a tool?                                     no: kinds on different branches. No. A dog is an animal.
     Answers are meanings (Speak.h says them). Nothing known: "I do not know." The answer goes in replies.
     PROBLEM: questions about referents (did John see the dog? who ate the apple?) aren't answered from facts yet.
     PROBLEM: "no" assumes one parent per kind: with more parents (todo: DAG) disjointness must be said */
  Bank<std::pair<uint32_t, uint32_t>> replies;  //(question, answer) meanings, in the order asked

  static bool IsWhat(uint32_t t) { return (NodeOf(t)) == CORE(what); }

  //t with every what replaced by r
  static uint32_t Put(uint32_t t, uint32_t r) {
    if (IsWhat(t)) { return r; }
    Term x = T(t);
    if (x.k != TK::App) { return t; }
    std::vector<uint32_t> a;
    for (int i = 1; i < x.args.size(); i++) { a.push_back(Put(x.args[i], r)); }
    return MkApp(Put(x.args[0], r), a);
  }

  /******************** ONLY ***********************/
  /* only the dog ran: the dog ran, and nothing else did (Speak.h CONTRAST AND EMPHASIS: only is content, even isn't).
     Told, the clause is told without it and kept as a pattern with a hole where the dog was (onlys); asked of anything
     else in the hole (did the cat run?), the answer is no
     //PROBLEM: only as a pattern isn't kept in life.txt, nor forgotten, nor weighed against what's told after (done:
     //it's the fact's, Fact.only: kept, faded and forgotten with it; told of another after (the cat ran too) it's
     //taken back, Unonly; recounted as said: only the dog ran) */
  struct Only { uint32_t pattern = 0, ref = 0; bool operator==(const Only&) const = default; };
  //std::vector<Only> onlys;  //what only one thing does, as told
  //What only one thing does, as believed now: each fact's pattern with a hole where it was (@3 ran: _ ran)
  std::vector<Only> Onlys() const {
    std::vector<Only> out;
    for (const Fact& f : facts) {
      if (!f.sure.Believed()) { continue; }
      for (uint32_t o : f.onlys) { out.push_back({Swap(f.term, o, MkSym(SYM_GAP)), o}); }
    }
    return out;
  }
  //A clause under its tags (PAST(run(@3)) => run(@3)), tags: what was taken off, outermost first
  static uint32_t Bare(uint32_t t, std::vector<uint32_t>* tags = nullptr) {
    while (IsApp(t, 1) && T(Head(t)).k == TK::Sym && !NodeOf(Head(t)) && IsApp(Arg(t, 1))) {
      if (tags) { tags->push_back(Head(t)); }
      t = Arg(t, 1);
    }
    return t;
  }
  //Does resolved clause r say something else did what only f's one did (the cat ran: only the dog did), or the one did
  //something else (the dog barked: the dog only ran)?
  static bool OnlyBreaks(const Fact& f, uint32_t r) {
    for (uint32_t o : f.onlys) { if (OnlyBreaks(f, o, r)) { return true; } }
    return false;
  }
  static bool OnlyBreaks(const Fact& f, uint32_t only, uint32_t r) {
    if (!only || f.term == r) { return false; }
    uint32_t y = 0;
    if (RefId(only)) { return FillsHole(Swap(f.term, only, MkSym(SYM_GAP)), r, y) && y && y != only; }
    std::vector<uint32_t> ft, rt;
    uint32_t fc = Bare(f.term, &ft), rc = Bare(r, &rt);
    return ft == rt && Arity(fc) >= 1 && Arity(rc) >= 1 && Arg(fc, 1) == Arg(rc, 1) && Head(rc) != Head(fc);  //its doer, another verb
  }
  bool onlying = false;     //absorbing a clause only was taken off: one moment, not two
  //The only(X) argument of a clause t, 0 if none
  static uint32_t OnlyIn(uint32_t t) {
    Term x = T(t);
    if (x.k != TK::App) { return 0; }
    if (Arity(t) == 1 && NodeOf(Head(t)) == CORE(only)) { return t; }
    for (int i = 1; i < x.args.size(); i++) { if (uint32_t o = OnlyIn(x.args[i])) { return o; } }
    return 0;
  }
  void TellOnly(uint32_t t, uint32_t o) {
    uint32_t t0 = Swap(t, o, Arg(o, 1));
    onlying = true;
    Absorb(t0);
    onlying = false;
    asking = true;
    uint32_t rp = Resolve(t0), rx = Resolve(Arg(o, 1));
    asking = false;
    //if (RefId(rx) && rp != Swap(rp, rx, MkSym(SYM_GAP))) { onlys.push_back({Swap(rp, rx, MkSym(SYM_GAP)), rx}); }
    if (Bare(rx) == Bare(rp) && IsApp(Bare(rp))) { rx = Head(Bare(rp)); }  //the dog only ran: the verb (nothing else it did)
    else if (!RefId(rx) || rp == Swap(rp, rx, MkSym(SYM_GAP))) { return; }
    for (int i = facts.size() - 1; i >= 0; i--) {
      if (facts[i].term != rp) { continue; }
      AddNew(facts[i].onlys, rx);  //only the dog ran. the dog only ran: both
      break;
    }
  }
  //A clause said with too / also (the cat ran too): the clause, told or asked (that something else did is what's known)
  static uint32_t Additive(uint32_t t) {
    Term x = T(t);
    if (x.k != TK::App || Arity(t) != 1) { return t; }
    uint32_t n = NodeOf(Head(t)), a = Arg(t, 1);
    bool clause = IsApp(a) && (IsTensed(a) || BranchNodeOf(Head(a)) == CORE(action));  //not too big
    if ((n == CORE(too) || n == CORE(also)) && clause) { return Additive(a); }
    if (!NodeOf(Head(t)) && T(Head(t)).k == TK::Sym) { return MkApp(Head(t), {Additive(a)}); }  //under QUESTION, PAST
    return t;
  }
  static bool IsTensed(uint32_t c) { std::string h = Name(Head(c)); return IsApp(c) && (h == "PAST" || h == "PRESENT" || h == "FUTURE"); }
  //Fact r (resolved, positive) told of something an only fact said nothing else did: only taken back (only the dog
  //ran. the cat ran too: the dog ran, and so did the cat)
  void Unonly(uint32_t r) {
    //for (Fact& f : facts) { if (OnlyBreaks(f, r)) { f.only = 0; } }
    for (Fact& f : facts) { std::erase_if(f.onlys, [&](uint32_t o) { return OnlyBreaks(f, o, r); }); }
  }
  //Does resolved clause pos ask of something other than an only's one (did the cat run? only the dog did)?
  bool OnlyOther(uint32_t pos) const {
    //for (const Only& on : Onlys()) {
    //  uint32_t y = 0;
    //  if (FillsHole(on.pattern, pos, y) && y && y != on.ref) { return true; }
    //}
    for (const Fact& f : facts) { if (f.sure.Believed() && OnlyBreaks(f, pos)) { return true; } }
    return false;
  }
  //Is t pattern p with something in its hole (_)? y: what
  static bool FillsHole(uint32_t p, uint32_t t, uint32_t& y) {
    if (p == t) { return true; }
    Term px = T(p), tx = T(t);
    if (px.k == TK::Sym && px.v == SYM_GAP) { if (y && y != t) { return false; } y = t; return true; }
    if (px.k != TK::App || tx.k != TK::App || px.args.size() != tx.args.size()) { return false; }
    for (int i = 0; i < px.args.size(); i++) { if (!FillsHole(px.args[i], tx.args[i], y)) { return false; } }
    return true;
  }

  static uint32_t Present(uint32_t c) { return MkApp(MkTag("PRESENT"), {c}); }
  static uint32_t DontKnow() { return Present(MkApp(W(CORE(not_)), {MkApp(W(CORE(knowing)), {W(CORE(me))})})); }
  static uint32_t SayYes(uint32_t t) { return MkApp(W(CORE(yes)), {t}); }
  static uint32_t SayNo(uint32_t t) { return MkApp(W(CORE(no_interjection)), {t}); }
  static uint32_t YesOrNo(bool is, bool neg, uint32_t t) { return is != neg ? SayYes(neg ? Negated(t) : t) : SayNo(neg ? t : Negated(t)); }  //neg: asked as not so (didn't it run?)
  static uint32_t Yes(uint32_t c) { return SayYes(Present(c)); }
  static uint32_t No(uint32_t c) { return SayNo(Present(c)); }

  /* How sure k is an anc: every link on the way (each link's lo and hi multiply), by its surest way up (its primary
     parent, or another that holds for all: a knife is a weapon). 0..0 if it isn't one */
  static Sure Chain(uint32_t k, uint32_t anc, int depth = 0) {
    if (k == anc) { return GIVEN; }
    if (!k || depth > 32) { return {0, 0}; }
    auto by = [](Sure l, Sure up) { return Sure{l.lo * up.lo, l.hi * up.hi}; };
    Sure best = by(tree.nodes[k].sure, Chain(tree.nodes[k].parent, anc, depth + 1));
    for (const Link& l : tree.nodes[k].also) {
      if (!l.share.All()) { continue; }
      Sure s = by(l.sure, Chain(l.parent, anc, depth + 1));
      if (s.lo > best.lo || (s.lo == best.lo && s.hi > best.hi)) { best = s; }
    }
    return best;
  }

  //Slot values of k it believes (doubted ones aren't answers)
  static std::vector<uint32_t> Believed(uint32_t k, uint32_t key) {
    std::vector<uint32_t> out;
    for (const Slot& sl : tree.SlotEntries(k, key)) { if (sl.sure.Believed() && sl.share.All()) { out.push_back(sl.val); } }
    return out;
  }

  //Is c's first argument the kind (a dog barks, a car has wheels), so its share can be said there?
  static bool KindFirst(uint32_t c, uint32_t kind) {
    if (!IsApp(c) || Arity(c) < 1) { return false; }
    uint32_t sub = Arg(c, 1);
    Share sh;
    if (IsApp(sub, 1) && ShareOf(Head(sub), sh)) { sub = Arg(sub, 1); }
    return KindWord(sub) == kind;
  }

  //What a kind does, as believed: A dog barks and some dogs bite. I do not know if nothing
  static uint32_t Behaviors(uint32_t k) {
    std::vector<uint32_t> out;
    uint32_t s = tree.nodes[k].name, w = SenseWord(s);
    for (const SlotEntry& sl : tree.SlotEntries(k, CORE(behavior))) {
      if (!sl.sure.Believed() || sl.share.None()) { continue; }
      if (sl.from == k || sl.share.All()) { out.push_back(SharedDoes(sl.val, w, sl.from == k ? sl.share : ALL)); }
      else { out.push_back(Probably(SharedDoes(sl.val, w, ALL))); }  //a sparrow probably flies
    }
    if (out.empty()) { return DontKnow(); }
    return out.size() == 1 ? out[0] : MkApp(W(CORE(and_)), out);
  }

  //k's value val of slot key as the dictionary has it (own, or inherited for all), nullptr if it has none
  static const SlotEntry* ValueOf(uint32_t k, uint32_t key, uint32_t val) {
    static thread_local std::vector<SlotEntry> es;
    es = tree.SlotEntries(k, key);
    for (const SlotEntry& sl : es) { if (sl.val == val) { return &sl; } }
    return nullptr;
  }

  //a(X) for a kind: a hammer
  static uint32_t AKind(uint32_t n) {
    uint32_t s = tree.nodes[n].name;
    if (KindName(SenseWord(s))) { return SenseWord(s); }  //Python
    return MkApp(W(CORE(a)), {SenseWord(s)});
  }

  /******************** WHAT A PROPERTY IS SAID OF ***********************/
  /* A quality is said of things of some kind (Tree.h SaidOf; found from cases, then imagined or asked: TAI.h): any physical thing can be
     cold. So can a stone be cold? Yes; can an idea? No.
     INDIRECTION: said of what isn't of that kind, it's of something of it that goes with what was named: a cold night isn't itself cold,
     the air is, during it. What goes with a kind is told of it (the dictionary's through: air during, on time; or said: when a night is
     cold, the air is cold) and holds for the kinds under it. Both ways of saying it are known when either is told (Infer), the reason
     being that the one is what the other means; Literal gives the plain clause, Indirect the short one
     A quality of one meant in particular is read so already (Parser.h STANDING FOR), denied or not: the night was not cold is told of
     the air. So is a doing said to be done to what it can't be: drank the glass, the liquid in it (inferred: drank it is how it was said).
     WHAT GOES WITH IT is found (TAI.h Tied): heard (the air that night was cold too), by what the thing is for (a glass, for holding
     liquids), asked (What is cold when a walk is cold? The air.) or told (the air is cold when a walk is cold). What's found of a few
     kinds is of the kind over them (SettleTie: nights, days, winters: times). Told that it's the walk itself that's cold, what the
     quality's said of takes that in (alsoof) */
  //What a quality, or a doing at a place (at: 0 who does it, 1 what it's done to), may be said of all of: suspected, to be asked
  //broad: of a doing, and of so much (any object can be built) that it's asked only if they asked what can be
  struct Base { uint32_t of = 0, at = 0, kind = 0; bool broad = false; bool operator==(const Base& b) const { return of == b.of && at == b.at && kind == b.kind; } };
  std::vector<Base> bases;
  std::set<uint32_t> canAsked;  //doings they asked who or what can be of, when it didn't know
  static inline std::function<void(uint32_t)> judge;  //which of its kinds are a kind (milk: food) and which aren't (a stone) (TAI.h Judge)
  bool resettled = false;  //one was settled: what was said before may be of what it can't be (TAI.h Tied)
  Base basesAsked;  //the one it asked them, so a yes is to that
  //What was said of a kind it can't be of, and nothing's known to go with it: what may (what, how; 0 not even a guess)
  struct Tying { uint32_t of = 0, at = 0, kind = 0, what = 0, how = 0; bool operator==(const Tying&) const = default; };
  std::vector<Tying> ties;
  Tying tieAsked;   //the one it asked them
  std::vector<Tying> tiesNot;  //what they said doesn't
  static constexpr int TIE_SEEN = 3;  //so many times heard both ways: that's what's meant
  static constexpr const char* TENSES[] = {"PRESENT", "PAST", "FUTURE"};
  static bool Tense(uint32_t t) { return IsApp(t, 1) && std::ranges::any_of(TENSES, [&](const char* x) { return Name(Head(t)) == x; }); }
  //The quality in cold, very cold: its concept, 0 if t is none
  static uint32_t QualityIn(uint32_t t) {
    while (IsApp(t, 1) && BranchNodeOf(Head(t)) == CORE(adverb)) { t = Arg(t, 1); }
    const uint32_t n = T(t).k == TK::Sym ? NodeOf(t) : 0;
    return n && IsAdjective(n) ? n : 0;
  }
  uint32_t SaidKind(uint32_t x) const {
    if (const uint32_t id = RefId(x)) { return id < ents.size() ? ents[id].Kind() : 0; }
    while (IsApp(x, 1)) { x = Arg(x, 1); }
    const uint32_t n = T(x).k == TK::Sym ? NodeOf(x) : 0;
    return n && (IsNoun(n) || Occasion(x)) ? n : 0;
  }
  //A doing said as a thing: the walk, a swim
  static bool Occasion(uint32_t x) { return T(x).k == TK::Sym && T(x).s && tree.IsVerbConcept(NodeOf(x)) && std::ranges::any_of(tree.senses[T(x).s].types, [](const auto& t) { return wtypes.types[t.first].name == "thing"; }); }
  static uint32_t The(uint32_t n) { return MkApp(W(CORE(the)), {WordTerm(n)}); }
  //be(the(night), cold) => during(be(the(air), cold), the(night)); drink(John, the(glass)) => drink(John, in(the(liquid), the(glass))); 0 if
  //it's said of what it is
  uint32_t Literal1(uint32_t c, bool here = true) const {  //here: said of the air there was, if any was mentioned
    if (!IsApp(c) || BranchNodeOf(Head(c)) != CORE(action)) { return 0; }
    TypeTree::Tie g;
    if (HeadNode(c) == CORE(being)) {
      const uint32_t a = Arity(c) == 2 ? Parser::QualityOf(Arg(c, 2)) : 0, k = a ? SaidKind(Arg(c, 1)) : 0;
      if (!a || !k || tree.Applies(a, k) == 1 || !tree.Through(k, a, 0, g)) { return 0; }
      uint32_t it = The(g.what);
      for (int i = (int)ents.size() - 1; here && i >= FIRST_THING; i--) { if (ents[i].Kind() == g.what && !ents[i].plural) { it = Ref(i); break; } }  //the air there was
      return MkApp(WordTerm(g.how), {MkApp(Head(c), {it, Arg(c, 2)}), Arg(c, 1)});
    }
    const uint32_t v = NodeOf(Head(c)), k = Arity(c) >= 2 ? SaidKind(Arg(c, 2)) : 0;
    if (!k || tree.Applies(v, k, 1) == 1 || !tree.Through(k, v, 1, g)) { return 0; }
    const Term x = T(c);
    std::vector<uint32_t> as(x.args.begin() + 1, x.args.end());
    as[1] = MkApp(WordTerm(g.how), {The(g.what), as[1]});
    return MkApp(Head(c), as);
  }
  //Is how (during, or for a time that, in, on, at) how it's with a thing of kind k?
  static bool AlsoHow(uint32_t how, uint32_t as, uint32_t k) {
    return how == as || (tree.Is(k, CORE(time_thing)) && BranchNodeOf(WordTerm(how)) == CORE(preposition) && (tree.Name(how) == "in" || tree.Name(how) == "on" || tree.Name(how) == "at" || tree.Name(how) == "during"));
  }
  //during(be(the(air), cold), the(night)): the quality, what has it, the night's kind, and how; false if t isn't so said
  static bool With(uint32_t c, uint32_t& a, uint32_t& it, uint32_t& at, uint32_t& how) {
    if (!IsApp(c) || Arity(c) != 2 || BranchNodeOf(Head(c)) != CORE(preposition)) { return false; }
    uint32_t in = Arg(c, 1);
    while (IsApp(in, 1) && (Tense(in) || NodeOf(Head(in)) == CORE(not_))) { in = Arg(in, 1); }
    if (!IsApp(in) || HeadNode(in) != CORE(being) || Arity(in) != 2) { return false; }
    a = Parser::QualityOf(Arg(in, 2));
    it = Arg(in, 1);
    at = Arg(c, 2);
    how = NodeOf(Head(c));
    return a != 0;
  }
  //...and back
  uint32_t Indirect1(uint32_t c) const {
    uint32_t a = 0, it = 0, at = 0, how = 0;
    if (!With(c, a, it, at, how) || HeadNode(Arg(c, 1)) != CORE(being)) { return 0; }
    const uint32_t k = SaidKind(at), in = Arg(c, 1);
    TypeTree::Tie g;
    if (!k || tree.Applies(a, k) == 1 || !tree.Through(k, a, 0, g) || !AlsoHow(how, g.how, k) || !tree.Is(SaidKind(it), g.what)) { return 0; }
    return MkApp(Head(in), {at, Arg(in, 2)});
  }
  //The air was cold that night, on the night, in the night: how it's known to go with it (during), so it's one thing told
  uint32_t Attuned(uint32_t t) const {
    if (!IsApp(t)) { return t; }
    uint32_t a = 0, it = 0, at = 0, how = 0;
    if (With(t, a, it, at, how)) {
      const uint32_t k = SaidKind(at);
      TypeTree::Tie g;
      return k && tree.Applies(a, k) != 1 && tree.Through(k, a, 0, g) && how != g.how && AlsoHow(how, g.how, k) && tree.Is(SaidKind(it), g.what) ? MkApp(WordTerm(g.how), {Arg(t, 1), at}) : t;
    }
    if (Arity(t) != 1) { return t; }
    const uint32_t in = Attuned(Arg(t, 1));
    return in == Arg(t, 1) ? t : MkApp(Head(t), {in});
  }
  //The clause said of a thing named with a quality that isn't its own, inside t: a(cold(night)) => be(the(night), cold)
  void Named1(uint32_t t, std::vector<uint32_t>& out) const {
    if (!IsApp(t)) { return; }
    if (Arity(t) == 1) {
      const uint32_t a = QualityIn(Head(t)), k = a ? SaidKind(Arg(t, 1)) : 0;
      if (k && tree.Applies(a, k) == 0) { out.push_back(MkApp(W(CORE(being)), {The(k), Head(t)})); }
    }
    for (int i = 1; i <= Arity(t); i++) { Named1(Arg(t, i), out); }
  }
  //A cold night: there's air, though nobody said so (before it's told, so what's inferred is of it)
  void Implied(uint32_t t) {
    if (!Tense(t)) { return; }
    std::vector<uint32_t> cs{Arg(t, 1)};
    Named1(t, cs);
    for (uint32_t x : cs) {
      const uint32_t p = Literal1(x), it = p ? Arg(Arg(p, 1), 1) : 0;
      if (!it || RefId(it)) { continue; }
      const std::map<uint32_t, int> before = roles;
      Resolve(it);
      roles = before;
    }
  }
  static uint32_t InTense(uint32_t t, const std::function<uint32_t(uint32_t)>& f) {
    if (Tense(t)) { const uint32_t c = InTense(Arg(t, 1), f); return c ? MkApp(Head(t), {c}) : 0; }
    return f(t);
  }
  uint32_t Literal(uint32_t t) const { return InTense(CanonTerm(t), [&](uint32_t c) { return Literal1(c, false); }); }
  //What's meant by what was told, and how it may be said (Infer)
  //What's literally meant by a clause told, its air or its liquid someone's to speak of from then on (the air: that hike's)
  uint32_t Meant1(uint32_t c) {
    const uint32_t p = Literal1(c);
    if (!p) { return 0; }
    if (HeadNode(p) != CORE(being) && BranchNodeOf(Head(p)) == CORE(preposition)) { const uint32_t in = Arg(p, 1); return MkApp(Head(p), {MkApp(Head(in), {Resolve(Arg(in, 1)), Arg(in, 2)}), Arg(p, 2)}); }
    const Term x = T(p);
    std::vector<uint32_t> as(x.args.begin() + 1, x.args.end());
    as[1] = Resolve(as[1]);
    return MkApp(Head(p), as);
  }
  void InferIndirect() {
    std::vector<std::pair<uint32_t, bool>> told;  //what was said, and whether it was denied (the night was not cold)
    for (const Fact& f : facts) { if (f.Heard() && !f.generic && (f.sure.Believed() || f.sure.Doubted()) && Tense(f.term)) { told.push_back({f.term, f.sure.Doubted()}); } }
    for (const auto& [t, no] : told) {
      const auto add = [&, t = t, no = no](uint32_t clause, uint32_t plain, uint32_t from) {  //plain: during(be(the(air), cold), the(night))
        Reason r;
        if (HeadNode(clause) == CORE(being) || HeadNode(Arg(plain, 1)) == CORE(being)) {
          const uint32_t k = SaidKind(Arg(plain, 2)), q = WordTerm(Parser::QualityOf(Arg(Arg(plain, 1), 2)));
          r.rule = Present(MkApp(Head(plain), {MkApp(Head(Arg(plain, 1)), {The(SaidKind(Arg(Arg(plain, 1), 1))), q}), MkApp(W(CORE(a)), {MkApp(q, {WordTerm(k)})})}));  //the air is cold during a cold night
        }
        r.premises = {from};
        const uint32_t so = MkApp(Head(t), {clause});
        Derive(no ? Negated(so) : so, r, false);
      };
      const uint32_t c = Arg(t, 1);
      std::vector<uint32_t> cs;
      Named1(c, cs);
      for (uint32_t x : cs) { if (const uint32_t p = Meant1(x)) { add(x, p, t); add(p, p, t); } }  //it was a cold night: the night was cold
      if (const uint32_t p = Meant1(c)) { add(p, p, t); }
      if (const uint32_t s = Indirect1(c)) { add(s, c, t); }
    }
  }
  //The latest fact that says clause t (resolved) and when: PAST(being(@3, cold)): PAST(during(being(@3, cold), the(night))), 0 if none
  uint32_t Dated(uint32_t t) const {
    bool n = false;
    const uint32_t c = Untensed(t, n);
    for (int i = (int)facts.size() - 1; i >= 0; i--) {
      const Fact& f = facts[i];
      const bool no = f.sure.Doubted();  //told it wasn't
      if (f.generic || (!f.sure.Believed() && !no) || !Tense(f.term) || Head(f.term) != Head(t)) { continue; }
      bool fn = no;
      const uint32_t in = Untensed(f.term, fn);
      if (!IsApp(in)) { continue; }
      const bool by = BranchNodeOf(Head(in)) == CORE(adverb);  //yesterday, two days ago
      if (by ? !tree.Flag(NodeOf(Head(in)), "dated") : Arity(in) != 2 || BranchNodeOf(Head(in)) != CORE(preposition)) { continue; }
      bool inside = false;  //during(be(the(air), not(cold)), the(night))
      const uint32_t said = Untensed(MkApp(Head(f.term), {Arg(in, 1)}), inside);
      if ((fn != inside) != n || said != c) { continue; }
      if (const uint32_t k = by ? 0 : SaidKind(Arg(in, 2)); by || (k && tree.Is(k, CORE(time_thing)))) { return no ? Negated(f.term) : f.term; }
    }
    return 0;
  }
  //The time in t of kind k, as it was said: that(night), the(night). 0 none
  uint32_t TimeIn(uint32_t t, uint32_t k) const {
    if (!IsApp(t)) { return 0; }
    if (Arity(t) == 1 && SaidKind(t) == k && (BranchNodeOf(Head(t)) == CORE(determiner) || BranchNodeOf(Head(t)) == CORE(adjective))) { return t; }  //last(night)
    for (int i = Arity(t); i > 0; i--) { if (const uint32_t p = TimeIn(Arg(t, i), k)) { return p; } }
    return 0;
  }
  //A question's the night is the one last spoken of: that night, last night
  uint32_t SameTime(uint32_t t) const {
    if (!IsApp(t)) { return t; }
    if (Arity(t) == 1 && NodeOf(Head(t)) == CORE(the)) {
      const uint32_t k = SaidKind(t);
      for (int i = (int)facts.size() - 1; k && tree.Is(k, CORE(time_thing)) && i >= 0; i--) {
        if (const uint32_t p = facts[i].Heard() && !facts[i].generic ? TimeIn(facts[i].term, k) : 0) { return NodeOf(Head(p)) == CORE(a) ? t : p; }
      }
      return t;
    }
    std::vector<uint32_t> as;
    for (int i = 1; i <= Arity(t); i++) { as.push_back(SameTime(Arg(t, i))); }
    return MkApp(Head(t), as);
  }
  //when was the air cold? During the night. 0 if it isn't asked, or what was told doesn't say
  uint32_t WhenQ(uint32_t t) {
    if (!IsApp(t) || NodeOf(Head(t)) != CORE(when) || Arity(t) != 1 || !HeadIs(Arg(t, 1), "QUESTION") || HasWh(Arg(Arg(t, 1), 1))) { return 0; }
    struct Asks { bool& b; ~Asks() { b = false; } } asks{asking = true};
    const uint32_t c = Resolve(SameTime(Arg(Arg(t, 1), 1))), f = Dated(c);
    std::vector<bool> said(ents.size(), true);
    if (const uint32_t w = f ? 0 : WhenHappened(c)) { return Speakable(w, said); }  //at the party, which was on Monday (EVENTS)
    if (const uint32_t d = f ? 0 : Dated(Negated(c))) { return SayNo(Speakable(d, said)); }  //told when it wasn't
    return f ? Speakable(f, said) : HeadIs(Arg(Arg(t, 1), 1), "PAST") ? DontKnow() : 0;  //she ran, no one said when
  }
  /* What any of a kind can be, do, or have done to it, or (only) only that kind: can(be(any(physical thing), cold)), can(eat(_, any(food))),
     can(sleep(only(PLURAL(animal)))). false if t isn't that */
  static bool AnyCan(uint32_t t, Base& b, bool& only) {
    if (Tense(t) && HeadIs(t, "PRESENT")) { t = Arg(t, 1); }
    if (!IsApp(t) || NodeOf(Head(t)) != CORE(can) || Arity(t) != 1) { return false; }
    const uint32_t c = Arg(t, 1);
    if (!IsApp(c) || BranchNodeOf(Head(c)) != CORE(action)) { return false; }
    const bool be = HeadNode(c) == CORE(being);
    if (be && Arity(c) != 2) { return false; }
    b = Base();
    for (int i = 1; i <= (be ? 1 : Arity(c)); i++) {
      const uint32_t x = Arg(c, i), h = IsApp(x, 1) ? NodeOf(Head(x)) : 0;
      if (Name(x) == "_") { continue; }
      if (b.kind || i > 2 || (h != CORE(any_) && h != CORE(only))) { return false; }
      only = h == CORE(only);
      b.kind = NodeOf(KindWord(Arg(x, 1)));
      b.at = i - 1;
    }
    b.of = be ? QualityIn(Arg(c, 2)) : NodeOf(Head(c));
    return b.of && b.kind && IsNoun(b.kind);
  }
  static uint32_t AnyCanBe(const Base& b, bool only = false) {
    const uint32_t any = only ? MkApp(W(CORE(only)), {Plural(b.kind)}) : MkApp(W(CORE(any_)), {WordTerm(b.kind)}), of = WordTerm(b.of);
    if (!tree.IsVerbConcept(b.of)) { return MkApp(W(CORE(can)), {MkApp(W(CORE(being)), {any, of})}); }
    return MkApp(W(CORE(can)), {b.at ? MkApp(of, {MkTag("_"), any}) : MkApp(of, {any})});
  }
  //The scale a quality is on: what's settled for one of it is for all (cold, warm, hot). A doing is by itself
  static uint32_t ScaleIn(uint32_t adj) { const uint32_t p = tree.nodes[adj].parent; return p && p != CORE(adjective) && IsAdjective(p) ? p : adj; }
  //q was asked aloud: a yes or no, or a thing named, is to it
  void AskedBase(uint32_t q) {
    Base b;
    bool only = false;
    if (HeadIs(q, "QUESTION") && AnyCan(Arg(q, 1), b, only)) { basesAsked = b; }
    for (const Tying& y : ties) { if (TieQ(y) == q) { tieAsked = y; } }
  }
  static std::vector<std::string> RefWords(uint32_t n) { std::vector<std::string> out; std::istringstream in(tree.Ref(n)); for (std::string w; in >> w;) { out.push_back(w); } return out; }
  static void SetNamed(uint32_t n, const std::string& key, uint32_t kind) {
    std::string err;
    Prop p;
    p.words = RefWords(kind);
    if (!tree.SetProp(n, key, p, err)) { std::cerr << "can't settle " << key << " of " << tree.Name(n) << ": " << err << "\n"; }
  }
  static void SetListed(uint32_t n, const std::string& key, const std::vector<uint32_t>& ks) {
    Prop p;
    for (uint32_t k : ks) { if (!p.words.empty()) { p.words.push_back("or"); } for (const std::string& w : RefWords(k)) { p.words.push_back(w); } }
    std::string err;
    if (ks.empty()) { tree.nodes[n].props.erase(key); } else { tree.SetProp(n, key, p, err); }
  }
  //b is what it's said of (yes), or it isn't (kept, not to be suspected again). half: 'a' any of them can, nothing said of others; 'o' only
  //they can, not that all do; 'm' they're who usually does, as it found for itself, others not ruled out; else any, and usually they
  void SettleBase(const Base& b, bool yes, char half = 0) {
    resettled = true;
    if (yes && judge && tree.IsVerbConcept(b.of)) { judge(b.kind); }
    if (!tree.IsVerbConcept(b.of)) { SetNamed(ScaleIn(b.of), yes ? "saidof" : "notof", b.kind); }
    else if (!yes) { SetNamed(b.of, b.at ? "notto" : "notby", b.kind); }
    else {
      if (half != 'o' && half != 'm') { SetNamed(b.of, b.at ? "anyto" : "anyby", b.kind); }
      //if (half != 'a') { SetNamed(b.of, b.at ? "onlyto" : "onlyby", b.kind); }
      if (half == 'o') { SetNamed(b.of, b.at ? "onlyto" : "onlyby", b.kind); }
      else if (half != 'a') { SetNamed(b.of, b.at ? "mostto" : "mostby", b.kind); }
    }
    std::erase_if(bases, [&](const Base& x) { return ScaleIn(x.of) == ScaleIn(b.of) && x.at == b.at; });
  }
  /******************** WHAT GOES WITH IT ***********************/
  //How a thing is with what goes with kind k: during a time, else in, on or at it, as such things are most heard of (on a street)
  static inline std::function<bool(uint32_t)> happens;  //is it something that happens (a hike) (TAI.h Happens)?
  static uint32_t HowWith(uint32_t k) {
    std::string err;
    if (tree.IsVerbConcept(k) || tree.Is(k, CORE(time_thing)) || (happens && happens(k))) { return tree.Find("during", err); }
    uint32_t best = CORE(in_place);
    float most = 0;
    for (const uint32_t p : {CORE(in_place), CORE(on_place)}) {
      std::map<uint32_t, float> got;
      tree.HeardAt(p, 1, got);
      float all = 0, own = 0;
      for (const auto& [x, n] : got) { all += n; if (x != CORE(thing) && tree.Is(k, x)) { own += n; } }
      if (all > 0 && own / all > most) { most = own / all; best = p; }
    }
    return best;
  }
  //What is cold when a night is cold? / Is the air cold when a night is cold? / What do you drink when you drink a glass?
  static uint32_t TieQ(const Tying& y) {
    const uint32_t of = WordTerm(y.of), ask = MkTag("QUESTION"), when = W(CORE(when)), one = MkApp(W(CORE(a)), {WordTerm(y.kind)});
    const auto said = [&](uint32_t x) { return Present(tree.IsVerbConcept(y.of) ? MkApp(of, {W(CORE(you)), x}) : MkApp(W(CORE(being)), {x, of})); };
    return MkApp(when, {MkApp(ask, {said(y.what ? The(y.what) : W(CORE(what)))}), said(one)});
  }
  /* What goes with a kind settled. Of BASE_KINDS kinds the same: of the narrowest kind they're all of, if that's anything narrower than
     a thing. Something the quality isn't thought to be said of (cars are loud): it is */
  static constexpr int BASE_KINDS = 3;
  static void SetTies(uint32_t k, const std::vector<TypeTree::Tie>& ts) {
    std::string err;
    Prop p;
    for (const TypeTree::Tie& t : ts) {
      if (!p.words.empty()) { p.words.push_back("or"); }
      for (uint32_t n : {t.what, t.how}) { for (const std::string& w : RefWords(n)) { p.words.push_back(w); } }
    }
    if (p.words.empty()) { tree.RemoveProp(k, "through", err); return; }
    if (!tree.SetProp(k, "through", p, err)) { std::cerr << "can't tell what goes with " << tree.Name(k) << ": " << err << "\n"; }
  }
  void SettleTie(const Tying& y) {
    std::erase_if(ties, [&](const Tying& x) { return x.kind == y.kind && ScaleIn(x.of) == ScaleIn(y.of) && x.at == y.at; });
    if (tree.Applies(y.of, y.what, y.at) == 0 && !tree.IsVerbConcept(y.of)) { SetNamed(ScaleIn(y.of), "alsoof", y.what); }
    const TypeTree::Tie t{y.what, y.how};
    std::vector<TypeTree::Tie> had = tree.Ties(y.kind);
    if (!IsIn(t, had)) { had.push_back(t); SetTies(y.kind, had); }
    std::vector<uint32_t> with;
    for (uint32_t n = 1; n < tree.nodes.size(); n++) { if (tree.nodes[n].live && tree.nodes[n].props.contains("through")) { const auto ts = tree.Ties(n); if (IsIn(t, ts)) { with.push_back(n); } } }
    for (uint32_t a = tree.nodes[y.kind].parent; a && a != CORE(thing) && IsNoun(a); a = tree.nodes[a].parent) {
      if (std::ranges::count_if(with, [&](uint32_t n) { return tree.Is(n, a); }) < BASE_KINDS) { continue; }
      std::vector<TypeTree::Tie> up = tree.Ties(a);
      if (!IsIn(t, up)) { up.push_back(t); SetTies(a, up); }
      for (uint32_t n : with) { if (n != a && tree.Is(n, a)) { std::vector<TypeTree::Tie> own = tree.Ties(n); std::erase(own, t); SetTies(n, own); } }
      return;
    }
  }
  //What's said of a kind it can't be of with nothing known to go with it, in t (a cold walk, the walk was cold, ate the plate)
  void Untied(uint32_t t, std::vector<Tying>& out) const {
    if (!IsApp(t) || (Arity(t) == 1 && HasTypeW(Head(t), "adjective.measure"))) { return; }  //40 years old: no year is old
    for (int i = 1; i <= Arity(t); i++) { Untied(Arg(t, i), out); }
    Tying y;
    if (HeadNode(t) == CORE(being) && Arity(t) == 2) { y.of = Parser::QualityOf(Arg(t, 2)); y.kind = SaidKind(Arg(t, 1)); }
    else if (BranchNodeOf(Head(t)) == CORE(action) && Arity(t) >= 2) { y.of = NodeOf(Head(t)); y.at = 1; y.kind = SaidKind(Arg(t, 2)); }
    else if (Arity(t) == 1) { y.of = QualityIn(Head(t)); y.kind = y.of ? SaidKind(Arg(t, 1)) : 0; }
    TypeTree::Tie g;
    const auto beyond = [&]() {  //a container: nothing read of it says it's a liquid, or not
      if (tree.Applies(y.of, y.kind, y.at) == 0) { return true; }
      const uint32_t base = tree.IsVerbConcept(y.of) && y.at ? (tree.Named(y.of, "anyto") ? tree.Named(y.of, "anyto") : tree.OnlyOrMost(y.of, y.at)) : 0;
      if (!base || !imagined || tree.Is(y.kind, base) || tree.Is(base, y.kind) || tree.Applies(y.of, y.kind, y.at) == 1) { return false; }
      const Could may = imagined(y.of, y.kind, y.at, 0);
      return may.names && !may.so;
    };
    if (y.of && y.kind && beyond() && !tree.Through(y.kind, y.of, y.at, g) && !IsIn(y, out)) { out.push_back(y); }
  }
  //What was heard to be so of something else at such a time or place: the air that night was cold. How often, both ways counted
  int Heard2Ways(const Tying& y, TypeTree::Tie& g) const {
    if (tree.IsVerbConcept(y.of)) { return 0; }
    std::map<std::pair<uint32_t, uint32_t>, int> of;
    int shorts = 0;
    for (const Fact& f : facts) {
      if (!f.Heard() || f.generic || !Tense(f.term)) { continue; }
      uint32_t c = Arg(f.term, 1), a = 0, it = 0, at = 0, how = 0;
      if (IsApp(c) && HeadNode(c) == CORE(being) && Arity(c) == 2 && SaidKind(Arg(c, 1)) == y.kind && (a = Parser::QualityOf(Arg(c, 2))) && ScaleIn(a) == ScaleIn(y.of)) { shorts++; continue; }
      if (!With(c, a, it, at, how) || SaidKind(at) != y.kind || ScaleIn(a) != ScaleIn(y.of) || tree.Applies(a, SaidKind(it)) != 1) { continue; }
      const uint32_t h = HowWith(y.kind);
      of[{SaidKind(it), AlsoHow(how, h, y.kind) ? h : how}]++;
    }
    int most = 0;
    for (const auto& [x, n] : of) { if (n > most && !NotTied(y, x.first)) { most = n; g = {x.first, x.second}; } }
    return most ? most + std::min(shorts, most) : 0;
  }
  bool NotTied(const Tying& y, uint32_t what) const { return std::ranges::any_of(tiesNot, [&](const Tying& x) { return x.kind == y.kind && x.what == what && ScaleIn(x.of) == ScaleIn(y.of); }); }
  //The thing named in the air, the people in it (and how it's with it), 0 none
  uint32_t NamedIn(uint32_t x, uint32_t& how) const {
    if (IsApp(x, 2) && BranchNodeOf(Head(x)) == CORE(preposition)) { how = NodeOf(Head(x)); x = Arg(x, 1); }
    return SaidKind(x);
  }
  //t, said when it had asked what goes with a kind: the air. The people in it. The air is cold. Yes. True if it answers
  bool AnswersTie(uint32_t t) {
    if (!tieAsked.of || ents[speaker].reference || speaker == SELF) { return false; }
    Tying y = std::exchange(tieAsked, Tying());
    if (!IsIn(y, ties)) { return false; }
    if (const int yes = YesNo(t); yes >= 0) {
      if (!y.what) { return false; }
      if (yes) { SettleTie(y); return true; }
      tiesNot.push_back(y);
      for (Tying& x : ties) { if (x == y) { x.what = x.how = 0; } }  //then what is?
      return true;
    }
    uint32_t c = t;
    if (Tense(c)) { c = Arg(c, 1); }
    if (IsApp(c) && BranchNodeOf(Head(c)) == CORE(action)) {
      const bool be = !tree.IsVerbConcept(y.of);
      if (Arity(c) != 2 || (be ? HeadNode(c) != CORE(being) || !Parser::QualityOf(Arg(c, 2)) || ScaleIn(Parser::QualityOf(Arg(c, 2))) != ScaleIn(y.of) : NodeOf(Head(c)) != y.of)) { return false; }
      c = Arg(c, be ? 1 : 2);
    } else if (IsClause(t)) { return false; }
    return TieTo(y, c);
  }
  bool TieTo(Tying y, uint32_t x) {
    y.how = 0;
    y.what = NamedIn(x, y.how);
    if (!y.what || y.what == CORE(thing)) { return false; }
    if (y.what == y.kind) {  //the walk itself
      if (!tree.IsVerbConcept(y.of)) { SetNamed(ScaleIn(y.of), "alsoof", y.kind); } else { AlsoCan(y.of, y.kind, y.at); }
      std::erase_if(ties, [&](const Tying& z) { return z.kind == y.kind && ScaleIn(z.of) == ScaleIn(y.of) && z.at == y.at; });
      return true;
    }
    if (!y.how) { y.how = HowWith(y.kind); }
    SettleTie(y);
    return true;
  }
  //Told what goes with a kind: the air is cold when a walk is cold; when you eat a plate, you eat the food on it
  bool TellTie(uint32_t t) {
    if (!IsApp(t) || Arity(t) != 2 || NodeOf(Head(t)) != CORE(when)) { return false; }
    const auto present = [](uint32_t c) { return Tense(c) && HeadIs(c, "PRESENT") ? Arg(c, 1) : 0; };
    const uint32_t e = present(Arg(t, 1)), c = present(Arg(t, 2));
    if (!e || !c || !IsApp(e) || !IsApp(c) || Arity(e) != 2 || Arity(c) != 2 || HeadNode(e) != HeadNode(c)) { return false; }
    Tying y;
    const bool be = HeadNode(c) == CORE(being);
    if (be ? Arg(e, 2) != Arg(c, 2) : Arg(e, 1) != Arg(c, 1)) { return false; }
    y.of = be ? QualityIn(Arg(c, 2)) : NodeOf(Head(c));
    y.at = be ? 0 : 1;
    const uint32_t one = Arg(c, be ? 1 : 2);
    if (!y.of || !IsApp(one) || NodeOf(Head(one)) != CORE(a)) { return false; }
    y.kind = SaidKind(one);
    return y.kind && tree.Applies(y.of, y.kind, y.at) == 0 && TieTo(y, Arg(e, be ? 1 : 2));
  }
  //can a stone / an idea / any physical thing be cold? By what the quality is said of; 0 if that isn't settled, or it isn't asked
  //The doing a question asks if something can do, or have done to it: can a house be thrown? 0 none
  static uint32_t CanWhat(uint32_t t) {
    while (IsApp(t, 1) && (Tense(t) || HeadIs(t, "QUESTION"))) { t = Arg(t, 1); }
    const uint32_t c = IsApp(t) && NodeOf(Head(t)) == CORE(can) && Arity(t) == 1 ? Arg(t, 1) : 0, v = c && IsApp(c) ? NodeOf(Head(c)) : 0;
    return v && tree.IsVerbConcept(v) ? v : 0;
  }
  /******************** WHAT ELSE CAN ***********************/
  /* Who does a doing, or has it done to them, is learned from what's met, so it's never the last word: animals eat, Venus flytraps too.
       usual      mostby, mostto: found by itself (TAI.h AbstractDoing). Another kind probably can't, unless
       met        it's told of or seen to (a company bought a house; robots can sing): kept (AlsoCan), three alike being the kind over them
       some       or some of its kind do (plants: Venus flytraps)
       imagined   or it has what the doing takes (TAI.h CouldDo: a mouth, money; to be people, for what people do together)
       told       only animals can sing; a robot can not eat: sure, till one's met that does
     In a made-up story anyone can do anything, so nothing's learned from one */
  struct Could { bool so = false; uint32_t why = 0; bool read = false, names = false; };  //could it be, and what says so (a meaning), 0 nothing to say; read: what it is was looked at, and nothing says it could; names: but it speaks of what can (a container for liquid)
  static inline std::function<uint32_t(uint32_t, uint32_t)> would;  //what would do v (at 0), or have it done to it (1), as far as can be guessed (TAI.h WHO WOULD DO IT); 0 can't
  static inline std::function<Could(uint32_t, uint32_t, uint32_t, uint32_t)> imagined;  //could kind k, said as x, do v (at 0) or have it done to it (1)?
  static void AlsoCan(uint32_t v, uint32_t k, uint32_t at) {
    const char* key = at ? "alsoto" : "alsoby";
    const uint32_t most = tree.OnlyOrMost(v, at);
    if (!k || k == CORE(thing) || tree.Applies(v, k, at) == 1 || (most && (tree.Is(k, most) || tree.Is(most, k)))) { return; }
    if (tree.Among(v, at ? "neverto" : "neverby", k)) { std::vector<uint32_t> no = tree.Listed(v, at ? "neverto" : "neverby"); std::erase_if(no, [&](uint32_t x) { return tree.Is(k, x); }); SetListed(v, at ? "neverto" : "neverby", no); }
    std::vector<uint32_t> ks = tree.Listed(v, key);
    std::erase_if(ks, [&](uint32_t x) { return tree.Is(x, k); });
    ks.push_back(k);
    for (uint32_t a = tree.nodes[k].parent; a && a != CORE(thing) && IsNoun(a) && !(most && tree.Is(most, a)); a = tree.nodes[a].parent) {  //a company, a school, a bank: any organization
      if (std::ranges::count_if(ks, [&](uint32_t x) { return tree.Is(x, a); }) < BASE_KINDS) { continue; }
      std::erase_if(ks, [&](uint32_t x) { return tree.Is(x, a); });
      ks.push_back(a);
      break;
    }
    SetListed(v, key, ks);
  }
  //Some of kind k: Some plants eat flies says nothing of the rest
  static bool OfSome(uint32_t x) {
    while (IsApp(x, 1)) { const uint32_t h = NodeOf(Head(x)); if (h == CORE(some) || h == CORE(few)) { return true; } x = Arg(x, 1); }
    return false;
  }
  //Learns from t, told and so, who else does what it says: the company bought a house, a Venus flytrap eats flies, a robot can sing
  void Met(uint32_t t) {
    bool can = false, no = false;
    while (IsApp(t, 1) && (IsTagSym(Head(t)) || NodeOf(Head(t)) == CORE(can) || NodeOf(Head(t)) == CORE(not_))) {
      if (HeadIs(t, "QUESTION") || HeadIs(t, "COMMAND") || HeadIs(t, "FUTURE")) { return; }
      can |= NodeOf(Head(t)) == CORE(can);
      no |= NodeOf(Head(t)) == CORE(not_);
      t = Arg(t, 1);
    }
    while (IsApp(t, 2) && BranchNodeOf(Head(t)) == CORE(preposition)) { t = Arg(t, 1); }  //in the town
    const uint32_t v = IsApp(t) ? NodeOf(Head(t)) : 0;
    if (!v || (no && !can) || !tree.IsVerbConcept(v) || (!lines[line].real && !can)) { return; }
    for (int i = 1; i <= std::min(Arity(t), 2); i++) {
      const uint32_t x = Arg(t, i), k = SaidKind(x), at = i - 1;
      if (!k || (at && !can) || tree.Applies(v, k, at) == 1) { continue; }  //what it was done to may mean what goes with it: asked (Tied)
      if (OfSome(x)) {  //some plants eat flies
        std::vector<uint32_t> ks = tree.Listed(v, at ? "someto" : "someby");
        if (!no && !IsIn(k, ks)) { ks.push_back(k); SetListed(v, at ? "someto" : "someby", ks); }
        continue;
      }
      if (!no) { if (tree.OnlyOrMost(v, at)) { AlsoCan(v, k, at); } continue; }
      if (Arity(t) > 1 && Name(Arg(t, 3 - i)) != "_") { continue; }  //can't eat stones: that's no can't eat
      std::vector<uint32_t> ks = tree.Listed(v, at ? "neverto" : "neverby");
      if (!IsIn(k, ks)) { ks.push_back(k); SetListed(v, at ? "neverto" : "neverby", ks); }
    }
  }
  //Who can eat? Animals and Venus flytraps can eat. What can be eaten? Any food can be eaten. 0 not known
  static uint32_t WhoCan(uint32_t v, uint32_t at) {
    const uint32_t any = tree.Named(v, at ? "anyto" : "anyby"), only = tree.Named(v, at ? "onlyto" : "onlyby"), most = any ? any : tree.Named(v, at ? "mostto" : "mostby");
    std::vector<uint32_t> ks = tree.Listed(v, at ? "alsoto" : "alsoby");
    if (ks.empty() && any) { return AnyCanBe({v, at, any}); }
    if (ks.empty() && only) { return AnyCanBe({v, at, only}, true); }
    if (most || only) { ks.insert(ks.begin(), most ? most : only); }
    if (ks.empty()) { return 0; }
    uint32_t all = Plural(ks.back());
    for (size_t i = ks.size() - 1; i-- > 0;) { all = MkApp(W(CORE(and_)), {Plural(ks[i]), all}); }
    return MkApp(W(CORE(can)), {at ? MkApp(WordTerm(v), {MkTag("_"), all}) : MkApp(WordTerm(v), {all})});
  }
  //Can c (can(eat(a(plant), ...))) be? Yes and no when told or met; else as it's imagined. 0 nothing known of it
  //How often one of kind k itself, no broader (some animal), was heard at doing v's place
  static float HeardOf(uint32_t v, uint32_t k, uint32_t at) {
    std::map<uint32_t, float> got;
    tree.HeardAt(v, at, got);
    float n = 0;
    for (const auto& [x, c] : got) { if (tree.Is(x, k)) { n += c; } }
    return n;
  }
  //Is doing v what kind k wants, or what one like it does about a state it avoids: tired animals sleep, so any animal can
  bool Needful(uint32_t k, uint32_t v) const {
    const auto is = [&](const std::string& w) { return std::ranges::any_of(tree.SensesOf(w), [&](uint32_t s) { return tree.senses[s].node == v; }); };
    if (std::ranges::any_of(KindList(k, "wants"), is)) { return true; }
    for (const std::string& a : KindList(k, "avoids")) {
      for (uint32_t s : tree.SensesOf(a)) { const Prop* p = tree.PropOf(tree.senses[s].node, "seeks"); if (p && !p->words.empty() && is(p->words[0])) { return true; } }
    }
    return false;
  }
  bool byKind = false;  //the last such answer was only that its kind does: what's known of it itself comes first (a penguin does not fly)
  //Was anything told of whether the kind t asks of does it (most dogs can not fly)? Then that's all that's known
  bool SaidOfKind(uint32_t t) const {
    while (IsApp(t, 1) && (IsTagSym(Head(t)) || NodeOf(Head(t)) == CORE(can))) { t = Arg(t, 1); }
    const uint32_t v = IsApp(t) ? NodeOf(Head(t)) : 0, k = v && Arity(t) ? SaidKind(Arg(t, 1)) : 0;
    const auto of = [&](auto&& me, uint32_t x) -> bool {
      if (!IsApp(x)) { return false; }
      if (NodeOf(Head(x)) == v && Arity(x) && SaidKind(Arg(x, 1)) == k) { return true; }
      for (int i = 1; i <= Arity(x); i++) { if (me(me, Arg(x, i))) { return true; } }
      return false;
    };
    if (!k) { return false; }
    const auto does = [&](auto&& me, uint32_t x) -> bool { if (T(x).k == TK::Lam) { return me(me, T(x).args[0]); } if (NodeOf(x) == v) { return true; } if (!IsApp(x)) { return false; } for (int i = 0; i <= Arity(x); i++) { if (me(me, i ? Arg(x, i) : Head(x))) { return true; } } return false; };
    for (const SlotEntry& sl : tree.SlotEntries(k, CORE(behavior))) { if (does(does, sl.val)) { return true; } }
    return std::ranges::any_of(facts, [&](const Fact& f) { return f.generic && f.Heard() && of(of, f.term); });
  }
  //Has one of kind k been said to do v (at 0), or have it done to it (1), and not only in a story? What did can
  bool Did(uint32_t v, uint32_t k, uint32_t at, uint32_t x) const {  //x: as it's said, when no one knows yet what a plane is
    if (!k && (!IsApp(x) || (NodeOf(Head(x)) != CORE(a) && NodeOf(Head(x)) != CORE(any_)))) { return false; }
    const uint32_t noun = k ? 0 : KindWord(Arg(x, 1));
    return std::ranges::any_of(facts, [&](const Fact& f) {
      if (!f.Heard() || f.generic || !f.sure.Believed() || !So(f.line) || Departs(f)) { return false; }  //a tale's pig that talked, or one said to have: not what pigs do
      uint32_t t = f.term;
      while (IsApp(t, 1) && (HeadIs(t, "PAST") || HeadIs(t, "PRESENT") || HeadIs(t, "PROGRESSIVE") || HeadIs(t, "PERFECT"))) { t = Arg(t, 1); }
      while (IsApp(t, 2) && BranchNodeOf(Head(t)) == CORE(preposition)) { t = Arg(t, 1); }
      if (!IsApp(t) || NodeOf(Head(t)) != v || Arity(t) <= (int)at) { return false; }
      const uint32_t who = Arg(t, at + 1), is = SaidKind(who), id = RefId(who);
      return k ? is && tree.Is(is, k) : id && id < ents.size() && ents[id].noun == noun;
    });
  }
  static constexpr float NEW_DOING = 10;  //heard less than so often, what a doing's like it is the best there is to go by
  uint32_t CanDo(uint32_t c) {
    byKind = false;
    const uint32_t b = Arg(c, 1), v = NodeOf(Head(b));
    enum { NEVER, UNLIKELY, OPEN, LIKELY, SURE };
    int is = SURE;
    bool any = false, imagines = false;
    uint32_t why = 0;
    for (int i = 1; i <= Arity(b); i++) {
      if (Name(Arg(b, i)) == "_") { continue; }
      const uint32_t x = Arg(b, i), at = i - 1, k = i <= 2 ? SaidKind(x) : 0;
      const int can = k ? tree.Applies(v, k, at) : -1;
      TypeTree::Tie g;
      if (can == 1) { any = true; continue; }
      if (tree.Through(k, v, at, g)) { is = std::min(is, (int)OPEN); continue; }
      if (can == 0 && tree.Told(v, k, at)) { return No(MkApp(Head(c), {Negated(b)})); }
      const std::vector<uint32_t> also = tree.Listed(v, at ? "alsoto" : "alsoby"), part = tree.Listed(v, at ? "someto" : "someby");
      const auto under = [&](uint32_t y, bool own) {  //in any of its word's senses: a plant that grows, not one that makes cars
        for (uint32_t s : k ? tree.SensesOf(tree.Name(k)) : std::vector<uint32_t>{}) { if (const uint32_t n = tree.senses[s].node; tree.nodes[n].live && (own || y != n) && tree.Is(y, n)) { return true; } }
        return false;
      };
      if (std::ranges::any_of(also, [&](uint32_t y) { return under(y, false); }) || std::ranges::any_of(part, [&](uint32_t y) { return under(y, true); })) {  //can a plant eat? some can
        const Term all = T(b);
        std::vector<uint32_t> as(all.args.begin() + 1, all.args.end());
        as[at] = MkApp(W(CORE(some)), {Plural(k)});
        return Yes(MkApp(Head(c), {MkApp(all.args[0], as)}));
      }
      const uint32_t most = tree.OnlyOrMost(v, at);
      if (k && most && tree.Is(k, most)) {  //a dog: an animal, and heard to; not all of them fly
        if (HeardOf(v, k, at) > 0 || (!at && Needful(k, v))) { any = true; is = std::min(is, (int)LIKELY); } else { is = std::min(is, (int)OPEN); }
        continue;
      }
      if (k && (most || Arity(b) == 1) && HeardOf(v, k, at) >= TypeTree::FEWEST) { any = true; is = std::min(is, (int)LIKELY); continue; }  //often heard to be
      if (Did(v, k, at, x)) { any = true; continue; }  //the plane landed: one can
      const uint32_t guess = k && !most && would ? would(v, at) : 0;
      if (guess && tree.Is(k, guess) && tree.TimesAt(v, at) < NEW_DOING) { any = true; is = std::min(is, (int)LIKELY); continue; }  //a ball would land, as things that move do; of flying, often heard and never of cats, that says nothing
      //if (!k || !most) { if (!k || Arity(b) == 1) { is = std::min(is, (int)OPEN); } continue; }  //nothing's known of what's there: nothing's against it
      if (!k || (!most && !(guess && tree.Outside(k, guess)))) { if (!k || Arity(b) == 1) { is = std::min(is, (int)OPEN); } continue; }  //nothing's known of what's there: nothing's against it
      const Could may = imagined ? imagined(v, k, at, x) : Could();
      if (may.so) { imagines = any = true; why = why ? why : may.why; is = std::min(is, (int)LIKELY); continue; }
      is = std::min(is, can == 0 || may.read || guess ? (int)UNLIKELY : (int)OPEN);
    }
    if (is == UNLIKELY) { return SayNo(Probably(Present(MkApp(Head(c), {Negated(b)})))); }
    if (!any || is == OPEN) { return 0; }
    if (is == SURE) { return Yes(c); }
    byKind = !imagines;
    const uint32_t may = Probably(Present(c));
    std::vector<bool> said(ents.size());
    return SayYes(why ? MkApp(W(CORE(because)), {may, Speakable(why, said)}) : may);
  }
  uint32_t CanBeQ(uint32_t t) {
    byKind = false;
    if (!HeadIs(t, "QUESTION") || Arity(t) != 1) { return 0; }
    uint32_t c = Arg(t, 1);
    if (HeadIs(c, "PRESENT") && Arity(c) == 1) { c = Arg(c, 1); }
    if (!IsApp(c) || NodeOf(Head(c)) != CORE(can) || Arity(c) != 1) { return 0; }
    const uint32_t b = Arg(c, 1);
    if (IsApp(b) && Arity(b) <= 2 && tree.IsVerbConcept(NodeOf(Head(b)))) {  //what can be eaten? Any food can be eaten
      for (int i = 1; i <= Arity(b); i++) {
        if (!IsWhat(Arg(b, i)) && NodeOf(Arg(b, i)) != CORE(who)) { continue; }
        //return WhoCan(NodeOf(Head(b)), i - 1);
        const uint32_t v = NodeOf(Head(b)), at = i - 1;
        if (const uint32_t who = WhoCan(v, at)) { return who; }
        const uint32_t k = would ? would(v, at) : 0;
        return k ? Probably(Present(MkApp(W(CORE(can)), {at ? MkApp(WordTerm(v), {MkTag("_"), Plural(k)}) : MkApp(WordTerm(v), {Plural(k)})}))) : 0;  //what can land? Physical things probably can
      }
    }
    if (IsApp(b) && HeadNode(b) != CORE(being) && BranchNodeOf(Head(b)) == CORE(action)) {  //can a stone be eaten? can a book sleep?
      return CanDo(c);
    }
    if (!IsApp(b) || HeadNode(b) != CORE(being) || Arity(b) != 2) { return 0; }
    const uint32_t a = QualityIn(Arg(b, 2)), k = SaidKind(Arg(b, 1));
    if (!a || !k) { return 0; }
    uint32_t y = a;  //as it was read, else of the meanings of its word one that's said of that kind
    for (uint32_t s : tree.SensesOf(tree.Name(a))) { if (tree.Applies(y, k) != 1 && tree.Applies(tree.senses[s].node, k) == 1) { y = tree.senses[s].node; } }
    const int can = tree.Applies(y, k);
    if (can < 0) { return 0; }
    if (can) { return Yes(c); }
    if (const uint32_t p = Literal1(b, false)) { return Yes(MkApp(Head(c), {p})); }  //can a night be cold? the air can, during it
    return No(MkApp(Head(c), {Negated(b)}));
  }

  /******************** WHICH KINDS ***********************/
  /* Which kinds under a kind have a value in a slot: which languages use indentation? which tool is for hitting nails?
     which animals fly? The most general that have it (C, and not C++, which has it from C), named ones, by their words.
     Not asked where the kind asked about has it itself: every dog barks, so which dog barks? is about dogs met */
  static std::vector<uint32_t> KindsWith(uint32_t under, uint32_t key, uint32_t val) {
    std::vector<uint32_t> out;
    val = Learned(val);  //nails, looked up since a hammer was said to be for hitting them, are the same nails
    auto has = [&](uint32_t n) {
      for (const SlotEntry& sl : tree.SlotEntries(n, key)) { if (Learned(sl.val) == val && sl.sure.Believed() && sl.share.lo >= TypeTree::DEFAULT_LO) { return true; } }
      return false;
    };
    if (!under || !key || !val || has(under)) { return out; }
    auto one = [&](uint32_t n) {  //one of them, or some of it is (which pets bark? dogs)
      return tree.Is(n, under) || std::ranges::any_of(tree.nodes[n].also, [&](const Link& l) { return l.sure.Believed() && !l.share.None() && tree.Is(l.parent, under); });
    };
    for (uint32_t n = 1; n < tree.nodes.size(); n++) {  //by a link too: a hammer is a striker, and a tool
      if (n == under || !tree.nodes[n].live || Unnamed(n) || UnnamedProperty(n) || !one(n) || !has(n)) { continue; }
      bool above = false;  //had from a kind over it that's said instead
      for (uint32_t a = tree.nodes[n].parent; a && a != under && !above; a = tree.nodes[a].parent) { above = one(a) && has(a) && !Unnamed(a) && !UnnamedProperty(a); }
      if (!above) { out.push_back(n); }
    }
    std::ranges::sort(out, {}, [](uint32_t n) { return Lower(tree.Name(n)); });
    return out;
  }
  //What t asks, as a statement of one of the kind asked about, and the kind: uses(which(PLURAL(language)), M) => key, M, language
  static Statement WhichQ(uint32_t t, uint32_t& under) {
    under = 0;
    if (!HeadIs(t, "QUESTION") || Arity(t) != 1 || !HeadIs(Arg(t, 1), "PRESENT") || Arity(Arg(t, 1)) != 1) { return {}; }
    const Term x = T(Arg(Arg(t, 1), 1));
    if (x.k != TK::App || x.args.size() < 2) { return {}; }
    const uint32_t who = x.args[1];
    const bool which = IsApp(who, 1) && (Name(Head(who)) == "which" || IsWhat(Head(who)));
    under = which ? NodeOf(KindWord(Arg(who, 1))) : IsWhat(who) ? CORE(thing) : 0;
    if (!under || !IsNoun(under)) { under = 0; return {}; }
    std::vector<uint32_t> a(x.args.begin() + 1, x.args.end());
    a[0] = AKind(under);
    Statement st = Parts(MkApp(x.args[0], a));
    if (!st.key || !st.val || IsWhat(st.val) || (!which && !Mechanism(st.val).first && st.key != SlotFor("for", ""))) { under = 0; }  //what barks? may be someone met
    return st;
  }
  uint32_t WhichKinds(uint32_t t) const {
    uint32_t under;
    const Statement st = WhichQ(t, under);
    std::vector<uint32_t> ks;
    for (uint32_t n : under ? KindsWith(under, st.key, st.val) : std::vector<uint32_t>()) { ks.push_back(AKind(n)); }
    return ks.empty() ? 0 : ks.size() == 1 ? ks[0] : MkApp(W(CORE(and_)), ks);
  }

  /* Can a kind do what it's told it's not for? can HTML change how web pages look? No, CSS is for changing how web pages
     look: the nearest kind to it (under the nearest kind above it) that is for that. Yes where it's what it's for */
  uint32_t PurposeCan(uint32_t t) const {
    const uint32_t c = HeadIs(t, "QUESTION") && Arity(t) == 1 && NodeOf(Head(Arg(t, 1))) == CORE(can) && Arity(Arg(t, 1)) == 1 ? Arg(Arg(t, 1), 1) : 0;
    if (!c || !IsVerb(Head(c)) || Arity(c) < 1) { return 0; }
    const uint32_t kw = KindWord(Arg(c, 1)), k = NodeOf(kw);
    if (!k || !IsNoun(k) || HasWh(Arg(c, 1))) { return 0; }
    const uint32_t val = MkApp(MkTag("GERUND"), {DoneBy(c, MkTag("_"))});
    auto isfor = [&](uint32_t n) { return MkApp(W(CORE(being)), {AKind(n), MkApp(Word("for", "preposition"), {val})}); };
    for (const SlotEntry& sl : tree.SlotEntries(k, CORE(purpose))) {
      if (Learned(sl.val) != Learned(val) || !sl.sure.Believed()) { continue; }
      if (!sl.share.None()) { return Yes(isfor(k)); }
      for (uint32_t a = tree.nodes[k].parent; a && a != CORE(thing); a = tree.nodes[a].parent) {
        if (auto ks = KindsWith(a, CORE(purpose), val); !ks.empty()) { return No(isfor(ks[0])); }
      }
      return No(Negated(isfor(k)));
    }
    return 0;
  }

  /******************** WHAT SERVES ***********************/
  /* What do I need to make the text red? CSS: what's for an act, though it was told of in other words. The act and a purpose
     each come to what's done and to what (Job): making the text red is changing its color (red is a color: the dictionary's
     names on the noun), a color is a kind of appearance, and CSS is for changing appearance. Adding a heading is making one,
     which is a page part: HTML. A nail is hit with what's for hitting nails */
  struct Job { uint32_t does = 0, to = 0, word = 0; };  //word: to's, when it isn't one it knows (a zorp)
  static uint32_t ClassNoun(uint32_t adj) {  //red => color, the noun that names what red is one of; looking => appearance
    for (uint32_t n = 1; adj && n < tree.nodes.size(); n++) {
      const Prop* p = tree.nodes[n].live ? tree.PropOf(n, "names") : nullptr;
      std::string bad;
      if (p && !p->words.empty()) { if (const uint32_t c = tree.Find(p->words[0], bad); c && tree.Is(adj, c)) { return n; } }
    }
    return 0;
  }
  static Job JobOf(uint32_t act) {
    if (!IsApp(act) || !IsVerb(Head(act)) || Arity(act) < 2) { return {}; }
    Job d{NodeOf(Head(act)), 0};
    if (Arity(act) == 3 && IsApp(Arg(act, 3), 1) && Arg(Arg(act, 3), 1) == Arg(act, 2)) {  //made so
      uint32_t q = Head(Arg(act, 3));
      while (IsApp(q)) { q = Arg(q, 1); }  //COMPARATIVE(big)
      return {CORE(changing), ClassNoun(NodeOf(q))};
    }
    if (Arity(act) != 2) { return {}; }
    uint32_t o = Arg(act, 2);
    if (IsApp(o, 2)) { o = Arg(o, HeadIs(o, "POSSESSIVE") ? 2 : 1); }  //the color of the text
    if (NodeOf(Head(o)) == CORE(how)) {  //how web pages look: their appearance
      uint32_t v = o;
      while (IsApp(v, 1) && !IsVerb(Head(v))) { v = Arg(v, 1); }
      d.to = ClassNoun(NodeOf(Head(v)));
      return d;
    }
    while (IsApp(o, 1)) { o = Arg(o, 1); }  //the red color
    d.to = T(o).k == TK::Sym ? NodeOf(o) : 0;
    d.word = T(o).k == TK::Sym ? o : 0;
    if (d.to && IsAdjective(d.to)) { d.to = ClassNoun(d.to); }  //color, the class of qualities: the noun for it
    return d;
  }
  static bool IsOrMayBe(uint32_t n, uint32_t k) {  //k, or one of those that some are: pictures can be page parts
    if (tree.Is(n, k)) { return true; }
    for (uint32_t a : tree.Lineage(n)) { for (const Link& l : tree.nodes[a].also) { if (!l.share.None() && l.sure.Believed() && tree.Is(l.parent, k)) { return true; } } }
    return false;
  }
  static bool Serves(uint32_t n, const Job& d) {
    if (!d.does || (!d.to && !d.word)) { return false; }
    for (const SlotEntry& sl : tree.SlotEntries(n, CORE(purpose))) {
      if (!sl.val || !sl.sure.Believed() || sl.share.None() || !IsApp(sl.val)) { continue; }
      const Job p = JobOf(HeadIs(sl.val, "GERUND") ? Arg(sl.val, 1) : sl.val);
      if (p.does && tree.Is(d.does, p.does) && (d.to && p.to ? IsOrMayBe(d.to, p.to) : d.word && d.word == p.word)) { return true; }
    }
    return false;
  }
  static std::vector<uint32_t> Serving(uint32_t under, const Job& d) {  //the most general that do
    std::vector<uint32_t> out;
    for (uint32_t n = 1; n < tree.nodes.size() && (d.to || d.word); n++) {
      if (!tree.nodes[n].live || n == under || !tree.Is(n, under) || Unnamed(n) || !Serves(n, d)) { continue; }
      bool above = false;
      for (uint32_t a = tree.nodes[n].parent; a && a != under && !above; a = tree.nodes[a].parent) { above = Serves(a, d); }
      if (!above) { out.push_back(n); }
    }
    std::ranges::sort(out, {}, [](uint32_t n) { return Lower(tree.Name(n)); });
    return out;
  }
  //what do I need / should I use to V?, which language do I need to V?, do I need CSS to V?, can HTML V?
  uint32_t NeedQ(uint32_t t, bool none = false) const {  //none: asked last, when nothing else answered
    uint32_t q = t, act = 0;
    if (IsApp(t, 2) && HeadIs(Arg(t, 1), "QUESTION")) { q = Arg(t, 1); act = Arg(t, 2); }
    if (!HeadIs(q, "QUESTION") || Arity(q) != 1) { return 0; }
    uint32_t c = Arg(q, 1);
    const uint32_t how = NodeOf(Head(c));
    if ((HeadIs(c, "PRESENT") || how == CORE(should) || how == CORE(can)) && Arity(c) == 1) { c = Arg(c, 1); } else { return 0; }
    if (!act && IsApp(c, 2) && IsApp(Arg(c, 1)) && NodeOf(Head(Arg(c, 1))) == CORE(needing)) { act = Arg(c, 2); c = Arg(c, 1); }  //do I need CSS to ...?
    if (!IsApp(c) || Arity(c) < 2) { return 0; }
    uint32_t x = 0;
    bool yesno = false;
    if (act && (NodeOf(Head(c)) == CORE(needing) || NodeOf(Head(c)) == CORE(using_)) && Arity(c) == 2) { x = Arg(c, 2); yesno = !HasWh(x); }
    else if (!act && how == CORE(can) && BranchNodeOf(KindWord(Arg(c, 1))) == CORE(noun)) { x = Arg(c, 1); act = c; yesno = true; }
    if (!x) { return 0; }
    const Job d = JobOf(act);
    if (!d.does || (!d.to && !d.word)) { return 0; }
    if (!yesno) {
      const bool which = IsApp(x, 1);
      const uint32_t under = which ? NodeOf(KindWord(Arg(x, 1))) : CORE(thing);
      std::vector<uint32_t> ks;
      for (uint32_t n : under ? Serving(under, d) : std::vector<uint32_t>()) { ks.push_back(AKind(n)); }
      return ks.empty() ? (none ? DontKnow() : 0) : ks.size() == 1 ? ks[0] : MkApp(W(CORE(or_)), ks);
    }
    const uint32_t k = NodeOf(KindWord(x));
    if (!k || tree.SlotEntries(k, CORE(purpose)).empty()) { return 0; }
    auto isfor = [&](uint32_t n) { return MkApp(W(CORE(being)), {AKind(n), MkApp(Word("for", "preposition"), {MkApp(MkTag("GERUND"), {DoneBy(act, MkTag("_"))})})}); };
    if (Serves(k, d)) { return Yes(isfor(k)); }
    for (uint32_t a = tree.nodes[k].parent; a && a != CORE(thing); a = tree.nodes[a].parent) { if (const auto ks = Serving(a, d); !ks.empty()) { return No(isfor(ks[0])); } }  //something like it does
    return 0;
  }

  /******************** VALID AS ***********************/
  /* Is what's written in one language written in another too: is C valid C++? By what's a kind of what, and what that kind
     does otherwise (its exceptions): 1 all of it (the same, or a kind of it with none), 0.95 all but its exceptions
     (C as C++), -1 what the other has too, and it may have more (C++ as C), 0 none (Python as C).
     PROBLEM: of the languages, not of a program: that takes reading it by the other's facts (design, stage 5) */
  static float ValidAs(uint32_t a, uint32_t b) {
    if (a == b) { return 1; }
    if (tree.IsAnc(b, a)) { return SlotOf(b, a, CORE(exception)) ? 0.95f : 1; }
    return tree.IsAnc(a, b) ? -1 : 0;
  }
  //Has n, or a kind between it and up, a value of its own in slot key?
  static bool SlotOf(uint32_t n, uint32_t up, uint32_t key) {
    for (; n && n != up; n = tree.nodes[n].parent) { if (std::ranges::any_of(tree.nodes[n].slots, [&](const Slot& sl) { return sl.key == key && sl.val; })) { return true; } }
    return false;
  }
  uint32_t ValidQ(uint32_t t) const {
    const uint32_t p = HeadIs(t, "QUESTION") && Arity(t) == 1 ? Arg(t, 1) : 0, c = p && HeadIs(p, "PRESENT") ? Arg(p, 1) : 0;
    if (!c || NodeOf(Head(c)) != CORE(being) || Arity(c) != 2 || !IsApp(Arg(c, 2)) || NodeOf(Head(Arg(c, 2))) != CORE(valid)) { return 0; }
    const uint32_t a = NodeOf(KindWord(Arg(c, 1))), b = NodeOf(KindWord(Arg(Arg(c, 2), 1)));
    if (!a || !b || !tree.IsAnc(a, CORE(computer_language)) || !tree.IsAnc(b, CORE(computer_language))) { return DontKnow(); }
    const float v = ValidAs(a, b);
    return v == 1 ? W(CORE(yes)) : v == 0 ? W(CORE(no_interjection)) : Quoted(v > 0 ? "Almost always." : "Not always.");  //PROBLEM: said in English only
  }

  //Does t ask something (what, who, where...)?
  static bool HasWh(uint32_t t) {
    if (Speaker::HasType(t, "wh") || Speaker::HasType(t, "adverb.wh")) { return true; }
    Term x = T(t);
    for (uint32_t a : x.args) { if (HasWh(a)) { return true; } }
    return false;
  }

  /* A yes/no question about what happened, from what's believed: did the dog run? Yes / No / I do not know
     (never told, or told both ways and unsettled) */
  uint32_t AnswerFact(uint32_t inner) {
    bool neg = false;
    asking = true;
    uint32_t pos = Resolve(Able(Positive(inner, neg)));  //can Tweety fly? as does Tweety fly
    asking = false;
    Sure sr = SureLike(pos);
    if (neg) { sr = {1 - sr.hi, 1 - sr.lo}; }  //didn't the dog run? asks the opposite
    if (const uint32_t a = AnswerWhatItIs(pos, neg)) { return a; }
    std::vector<bool> said(ents.size(), true);
    uint32_t t = Speakable(pos, said);
    if (!sr.Believed() && !sr.Doubted() && OnlyOther(pos)) { return neg ? SayYes(Negated(t)) : SayNo(Negated(t)); }  //only the dog ran: did the cat run? (ONLY)
    //if (sr.Believed() != neg && (sr.Believed() || sr.Doubted())) { ... }  //flipped twice: sr is already of what was asked
    if (HeadIs(pos, "PRESENT") && std::ranges::any_of(facts, [&](const Fact& f) { return f.term == pos && f.ask; })) { return DontKnow(); }  //he said he's hungry, and that he isn't (CHANGING)
    if (NoLonger(pos)) { return neg ? SayYes(Negated(t)) : SayNo(Negated(t)); }  //he was brown, he's black
    if (Outgrown(pos)) { return neg ? SayYes(Negated(t)) : SayNo(Negated(t)); }  //the ducks said he was ugly; he was a beautiful swan
    if (HeadIs(pos, "PRESENT") && std::ranges::none_of(facts, [&](const Fact& f) { return f.term == pos && f.Heard(); }) && Degreed(pos) < 0) { return MkApp(neg ? W(CORE(yes)) : W(CORE(no_interjection)), {Negated(t)}); }  //told it's cold since: not hot now (OPPOSITES)
    if (sr.Believed() && !neg) { for (const Fact& f : facts) { if (f.term == pos && Usual(f)) { return Probably(t); } } }  //almost all birds fly, and penguins are known not to
    if (sr.Believed()) { return SayYes(neg ? Negated(t) : t); }  //does Tweety not fly? Yes, Tweety does not fly
    if (sr.Doubted()) { return SayNo(neg ? t : Negated(t)); }  //No, Tweety flies
    if (const uint32_t f = neg ? 0 : Miscounted(pos)) { std::vector<bool> fresh(ents.size(), false); return SayNo(Speakable(f, fresh)); }  //did Mary see three dogs? No, Mary saw two dogs
    //if (!neg && !Told(pos)) { if (uint32_t d = ByDefault(pos, t)) { return d; } }  //replaced by concluded facts (REASONS)
    if (const Fact* f = SaidMore(pos)) { return f->hedge > 0 ? (neg ? Probably(t) : Hedged(t, f->hedge)) : MkApp(neg ? W(CORE(no_interjection)) : W(CORE(yes)), {t}); }  //the dog ran quickly: it ran
    if (const uint32_t d = neg ? 0 : Dated(Negated(pos))) { return SayNo(Speakable(d, said)); }  //the air wasn't cold during the night
    if (SaidMore(pos, true)) { return MkApp(neg ? W(CORE(yes)) : W(CORE(no_interjection)), {Negated(t)}); }  //the cat almost ran: it didn't
    for (const Fact& f : facts) { if (f.term == pos && !neg && f.reasoned > 0) { return Probably(t); } }  //almost all birds fly: Tweety probably does
    for (const Fact& f : facts) { if (f.term == pos && !neg && f.hedge > 0 && !f.sure.Doubted()) { return Hedged(t, f.hedge); } }  //told: the wolf was probably hungry
    for (const Fact& f : facts) { if (f.term == pos && !neg && f.alleged && Alleged(f)) { return Possibly(t); } }  //the alleged thief: possibly a thief
    if (uint32_t b = Backward(pos, neg)) { return b; }  //worked back: Tweety has wings, so it flies
    if (int d = Ability(inner)) { return (d > 0) != neg ? SayYes(neg ? Negated(t) : t) : SayNo(neg ? inner : Negated(inner)); }  //could he lay eggs? he said he can't
    if (int d = Degreed(pos)) { return YesOrNo(d > 0, neg, t); }  //very small: small
    if (!neg && GaveAll(pos)) { return Probably(Negated(t)); }  //John gave his dog to Mary: has he a dog?
    if (Unmet(pos)) { return neg ? Probably(Negated(t)) : SayNo(Probably(Negated(t))); }  //it wanted to and went on without
    if (int d = Shaped(inner)) { return YesOrNo(d > 0, neg, t); }  //never came back: no
    if (HeadIs(pos, "PRESENT") && Arity(pos) == 1 && NodeOf(Head(Arg(pos, 1))) == CORE(being)) {  //they were friends: are they? nothing said ended it, probably
      Sure was = SureLike(MkApp(MkTag("PAST"), {Arg(pos, 1)}));
      if (int d = was.Believed() || was.Doubted() ? 0 : Degreed(MkApp(MkTag("PAST"), {Arg(pos, 1)}))) { return Probably((d > 0) != neg ? (neg ? Negated(t) : t) : (neg ? t : Negated(t))); }  //it was asleep: probably not awake
      if (OfGroup(MkApp(MkTag("PAST"), {Arg(pos, 1)}))) { return Probably(neg ? Negated(t) : t); }  //both dogs were brown
      if (was.Believed() || was.Doubted()) { return Probably(was.Believed() != neg ? (neg ? Negated(t) : t) : (neg ? t : Negated(t))); }
    }
    if (uint32_t m = neg ? 0 : Matched(pos, t)) { return m; }  //the wolf eats animals: probably pigs (GOALS: Serves)
    if (!neg && OfGroup(pos)) { return SayYes(t); }  //the dog and the cat slept: did the cat?
    if (!neg && SoOf(pos)) { return OfSays(Untensed(pos)) ? Probably(t) : SayYes(t); }  //my dog: do I have a dog? the trees stood in it: does the forest have trees? (QUESTIONS OF ONES)
    if (const uint32_t q = ByKindsQuality(pos, neg)) { return q; }  //a puppy: young, as dogs go
    return DontKnow();
  }
  //Was pos, of one, told of some it's one of by name: the dog and the cat slept? Only what each does by itself (its subject)
  bool OfGroup(uint32_t pos) const {
    const uint32_t c = MainVerb(pos), id = c ? RefId(Arg(c, 1)) : 0;
    if (!id) { return false; }
    for (const Entity& e : ents) {
      if (!IsIn(id, e.Members())) { continue; }
      const auto put = [&](auto&& me, uint32_t t) -> uint32_t {
        if (RefId(t) == id) { return Ref(e.id); }
        if (!IsApp(t)) { return t; }
        std::vector<uint32_t> a = T(t).args;
        for (uint32_t& x : a) { x = me(me, x); }
        return MkApp(a[0], {a.begin() + 1, a.end()});
      };
      if (const uint32_t as = put(put, pos); SureLike(as).Believed() || SaidMore(as)) { return true; }
    }
    return false;
  }
  //Is Jimmy small, Zorbina female, the fake dog a dog? By measure, sex and kind; 0: not such a question
  uint32_t AnswerWhatItIs(uint32_t pos, bool neg) {
    if (HeadIs(pos, "PRESENT") && Arity(pos) == 1 && (NodeOf(Head(Arg(pos, 1)))) == CORE(being) && Arity(Arg(pos, 1)) == 2) {
      uint32_t c = Arg(pos, 1);
      if (const uint32_t id = RefId(Arg(c, 1)), y = NodeOf(KindWord(Arg(c, 2))); id && id < ents.size() && ClassOfKinds(y) && !Like(pos)) {  //is Rex a species? Only kinds are
        std::vector<bool> said(ents.size(), true);
        const uint32_t k = ents[id].Kind();
        return SayNo(Speakable(k && !ents[id].plural ? Present(MkApp(Head(c), {Arg(c, 1), AKind(k)})) : Negated(pos), said));
      }
      if (int m = RefId(Arg(c, 1)) ? Measured(RefId(Arg(c, 1)), 0, Arg(c, 2)) : -1; m >= 0 && !Like(pos)) {  //is Jimmy a small cat?
        std::vector<bool> said(ents.size(), true);
        uint32_t t = Speakable(pos, said);
        return YesOrNo(m == 1, neg, t);
      }
    }
    if (HeadIs(pos, "PRESENT") && Arity(pos) == 1 && NodeOf(Head(Arg(pos, 1))) == CORE(being) && Arity(Arg(pos, 1)) == 2 && !Like(pos)) {
      uint32_t c = Arg(pos, 1), id = RefId(Arg(c, 1)), y = NodeOf(Arg(c, 2));
      if (char s = id && id < ents.size() && y && y != CORE(sex) && tree.Is(y, CORE(sex)) ? Sex(ents[id]) : 0) {  //is Zorbina female? (GENDER: she said of her)
        std::vector<bool> said(ents.size(), true);
        uint32_t t = Speakable(pos, said);
        bool is = (s == 'm') == tree.Is(y, CORE(male));
        return YesOrNo(is, neg, t);
      }
    }
    if (float d = DeniedKind(pos, false); d >= 0 && !neg && !Like(pos)) {  //is the fake dog a dog? No, it is a fake dog
      uint32_t id = RefId(Arg(Arg(pos, 1), 1));
      uint32_t as = Present(MkApp(W(CORE(being)), {Ref(id), MkApp(W(CORE(a)), {ents[id].noun})}));
      std::vector<bool> said(ents.size(), true);
      if (DenyOf(id) == 'd') { return DontKnow(); }  //the alleged thief: said to be one, not known
      return SayNo(Speakable(as, said));
    }
    return 0;
  }
  /* Is pos (PAST(being(@4, small))) so by what was said of it another way: very small, too small, or little is small (1);
     big isn't (-1)? By what's told, the latest first, then how it's described (a little dog). 0: nothing says */
  int Degreed(uint32_t pos) const {
    bool n = false;
    uint32_t c = Untensed(pos, n);
    if (!IsApp(c) || Arity(c) != 2 || NodeOf(Head(c)) != CORE(being)) { return 0; }
    uint32_t y = NodeOf(Arg(c, 2)), id = RefId(Arg(c, 1));
    if (!y || !id || id >= ents.size() || !IsAdjective(y)) { return 0; }
    auto says = [&](uint32_t a) {  //what being a says of being y
      while (IsApp(a, 1) && BranchNodeOf(Head(a)) == CORE(adverb) && NodeOf(Head(a)) != CORE(not_)) { a = Arg(a, 1); }
      uint32_t an = NodeOf(a);
      return !an || !IsAdjective(an) ? 0 : SameWay(an, y) ? 1 : Clashes(a, Arg(c, 2)) ? -1 : 0;
    };
    for (int i = (int)facts.size() - 1; i >= 0; i--) {
      const Fact& f = facts[i];
      bool fn = false;
      uint32_t fc = f.generic || !f.sure.Believed() || Name(Head(f.term)) != Name(Head(pos)) ? 0 : Untensed(f.term, fn);
      if (!fc || fn || !IsApp(fc) || Arity(fc) != 2 || Head(fc) != Head(c) || Arg(fc, 1) != Arg(c, 1)) { continue; }
      if (int s = says(Arg(fc, 2))) { return s; }
    }
    for (uint32_t tr : ents[id].Traits()) { if (int s = says(tr)) { return s; } }
    return 0;
  }
  /* Was the event asked about (q: PAST(back(coming(Mary))), its referents not put in) told, by its shape (TIMELINE): 1, or told as
     never happening: -1. 0: neither, or told only with more to it (could, almost) */
  int Shaped(uint32_t q) const {
    if (!HeadIs(q, "PAST")) { return 0; }
    Shape s;
    int out = 0;
    for (auto& [f, wh] : Matching(q, s)) {
      Shape fs;
      Flatten(f->term, fs);
      bool never = false, more = false;
      for (uint32_t m : fs.mods) { if (m == CORE(never_)) { never = true; } else { more |= !IsIn(m, s.mods); } }
      if (!more) { out = never ? -1 : 1; }
    }
    return out;
  }
  //t with its can / could taken off: could(not(x)) => not(x)
  static uint32_t Unmodal(uint32_t t) {
    Term x = T(t);
    if (x.k != TK::App) { return t; }
    if (x.args.size() == 2 && NodeOf(x.args[0]) && (tree.Name(NodeOf(x.args[0])) == "can" || tree.Name(NodeOf(x.args[0])) == "could")) { return Unmodal(x.args[1]); }
    std::vector<uint32_t> a;
    for (int i = 1; i < x.args.size(); i++) { a.push_back(Unmodal(x.args[i])); }
    return MkApp(x.args[0], a);
  }
  //Can / could someone do inner (could(laying(x, eggs)))? by what they said or was told of them: 1 yes, -1 no, 0 nothing said
  int Ability(uint32_t inner) const {
    auto able = [&](uint32_t t) { return Named(t, "can") || Named(t, "could"); };
    if (!able(inner)) { return 0; }
    Shape s;
    Flatten(Unmodal(inner), s);
    int out = 0;
    for (const Fact* f : Events()) {
      bool n = false;
      uint32_t c = Untensed(f->term, n), v = VerbClause(c), said = v && NodeOf(Head(v)) == CORE(saying) && Arity(v) >= 2 && RefId(Arg(v, 1)) ? Arg(v, Arity(v)) : f->term;
      if (!able(said) || HeadIs(said, "QUESTION")) { continue; }
      if (said == f->term) { n = false; }  //its not is in fs already; n is of who said it (he did not say he can)
      Shape fs;
      Flatten(Unmodal(said), fs);
      const bool no = std::exchange(fs.neg, s.neg) != s.neg;
      uint32_t wh = 0;
      if (Fits(s, fs, wh)) { out = no != n ? -1 : 1; }
    }
    return out;
  }
  /* Did someone want pos (PAST(eating(@4, @5))) and the story go on UNMET_AFTER events or more without it? What was
     wanted matters, so its happening would have been told */
  static constexpr int UNMET_AFTER = 3;
  bool Unmet(uint32_t pos) const {
    bool n = false;
    uint32_t c = Untensed(pos, n);
    if (!HeadIs(pos, "PAST") || !Agent(c)) { return false; }
    for (const Goal& g : Goals(Agent(c))) {
      if (g.status == 'm' || !g.told || !Serves(g.aim, c)) { continue; }
      for (const Fact* f : Events()) {  //the ant saved the dove: what the hunter wanted to do to it was prevented
        bool m = false;
        uint32_t fc = Untensed(f->term, m), v = VerbClause(fc), o = v && Arity(v) == 2 ? RefId(Arg(v, 2)) : 0;
        if (o && !m && f->line == g.line && f->when > g.when && tree.Flag(NodeOf(Head(v)), "prevents") && HasRef(g.aim, o) && Agent(v) != g.owner) { return true; }
      }
      int after = 0;
      for (const Fact& f : facts) { after += !f.generic && f.Heard() && f.line == g.line && f.when > g.when; }
      if (after >= UNMET_AFTER) { return true; }
    }
    for (const Fact& f : facts) {  //he thought the swans would hurt him, and the story went on without it
      if (f.generic || !f.Heard() || !f.sure.Believed()) { continue; }
      uint32_t fc = Untensed(f.term, n);
      if (!IsApp(fc) || Arity(fc) != 2 || !Holds(NodeOf(Head(fc)))) { continue; }
      std::function<bool(uint32_t)> would = [&](uint32_t u) {
        Term x = T(u);
        if (x.k != TK::App) { return false; }
        if (x.args.size() == 2 && NodeOf(x.args[0]) && tree.Name(NodeOf(x.args[0])) == "would") { bool m = false; return Untensed(x.args[1], m) == c; }
        return std::ranges::any_of(x.args, would);
      };
      if (!would(Arg(fc, 2))) { continue; }
      int after = 0;
      for (const Fact& o : facts) { after += !o.generic && o.Heard() && o.line == f.line && o.when > f.when; }
      if (after >= UNMET_AFTER) { return true; }
    }
    return false;
  }
  //Was pos (being(@9, ugly)) once said, and its opposite on the same scale told later (a beautiful swan)?
  bool Outgrown(uint32_t pos) const {
    bool n = false;
    uint32_t c = Untensed(pos, n), x = IsApp(c, 2) && NodeOf(Head(c)) == CORE(being) ? RefId(Arg(c, 1)) : 0;
    uint32_t q = x ? LowSaidOf(c, x) : 0;
    if (!q) { return false; }
    int was = 0;
    for (const Fact* f : Events()) {
      if (LowSaidOf(f->term, x) == q) { was = f->when; } else if (was && f->when > was && HasHigh(f->term, x, tree.nodes[q].parent)) { return true; }
    }
    return false;
  }
  //Is doing a one way of doing b: biting(@4, @5), hitting(@4, @5)?
  static bool Narrower(uint32_t a, uint32_t b) {
    const Term x = T(a), y = T(b);
    if (x.k != TK::App || y.k != TK::App || x.args.size() != y.args.size() || !std::equal(x.args.begin() + 1, x.args.end(), y.args.begin() + 1)) { return false; }
    const uint32_t m = NodeOf(x.args[0]), n = NodeOf(y.args[0]);
    return m && n && m != n && IsAction(n) && n != CORE(action) && tree.IsAnc(m, n);
  }
  /* The fact that says pos (PAST(breaking(@10))) and more of it: how, when or where (soon(breaking(@10)), in what way (biting: hitting),
     to(running(@4), @5)); null if none. Only what leaves it so: not almost, probably or not */
  const Fact* SaidMore(uint32_t pos, bool almost = false) const {
    bool n1 = false;
    std::set<std::pair<uint32_t, uint32_t>> want, has;
    const uint32_t c = Bare(Untensed(pos, n1), want);
    if (n1 || !IsApp(c)) { return nullptr; }
    for (const Fact& f : facts) {
      bool n = false, near = false;
      if (f.generic || f.term == pos || !f.sure.Believed() || Name(Head(f.term)) != Name(Head(pos)) || Ahead(f.term) != Ahead(pos)) { continue; }
      uint32_t fc = Told(f, n, near);
      if (n || near != almost) { continue; }
      has.clear();
      if (const uint32_t b = Bare(fc, has); (b == c || Narrower(b, c)) && std::ranges::includes(has, want)) { return &f; }
    }
    return nullptr;
  }
  //A clause without what's said of it from outside (quickly(to(running(@4), @5)) => running(@4)), those put in mods
  static uint32_t Bare(uint32_t c, std::set<std::pair<uint32_t, uint32_t>>& mods) {
    while (IsApp(c)) {
      const uint32_t h = Head(c), b = BranchNodeOf(h), n = NodeOf(h);
      const bool how = b == CORE(adverb) && (Arity(c) == 1 || (Arity(c) == 2 && IsApp(Arg(c, 1)))) && !tree.PropOf(n, "share") && !tree.Flag(n, "mid"), where = b == CORE(preposition) && Arity(c) == 2 && Agent(Arg(c, 1));  //(never came, probably came: not that it did)
      if (!how && !where) { break; }
      mods.insert({h, Arity(c) == 2 ? Arg(c, 2) : 0});  //in the house; two days ago
      c = Arg(c, 1);
    }
    return c;
  }
  /* Something more general believed of the same one (pos: PRESENT(eating(@4, PLURAL(pig))), t: as said): the wolf
     eats animals and a pig is an animal => the wolf probably eats pigs (some animals, maybe not these). 0 if none */
  uint32_t Matched(uint32_t pos, uint32_t t) const {
    bool n1 = false;
    uint32_t c = Untensed(pos, n1);
    for (const Fact& f : facts) {
      bool n2 = false;
      if (f.generic || f.term == pos || Name(Head(f.term)) != Name(Head(pos)) || Ahead(f.term) != Ahead(pos) || (!f.sure.Believed() && f.reasoned <= 0)) { continue; }
      if (uint32_t fc = Untensed(f.term, n2); n1 == n2 && NodeOf(Head(fc)) == NodeOf(Head(c)) && Serves(fc, c)) { return Probably(t); }  //the same act: John moved, but nothing says he ran
    }
    return 0;
  }

  //A kind's conclusion (REASONS: a sparrow has wings, birds with wings fly), answered as one about a referent
  //Believed only by rules that have exceptions (almost all birds fly): probably so, however many follow it
  static bool Usual(const Fact& f) { return !f.Heard() && !f.why.empty() && std::ranges::none_of(f.why, [](const Reason& r) { return r.own || r.Strict(); }); }
  uint32_t Concluded(uint32_t pos) {
    pos = Learned(pos);
    for (const Fact& f : facts) {
      if (f.term != pos || f.why.empty()) { continue; }
      std::vector<bool> said(ents.size(), true);
      uint32_t t = Speakable(pos, said);
      if (f.sure.Believed()) { return Usual(f) ? Probably(t) : SayYes(t); }
      if (f.sure.Doubted()) { return SayNo(Negated(t)); }
      if (f.reasoned > 0) { return Probably(t); }
    }
    if (uint32_t b = Backward(pos, false)) { return b; }
    return DontKnow();
  }

  //Did someone (not a reference work read) say something of referent id?
  bool ToldOf(uint32_t id) const {
    for (const Fact& f : facts) {
      if (!Mentions(f.term, id)) { continue; }
      for (const Just& j : f.just) { if (j.source < ents.size() && !ents[j.source].reference) { return true; } }
    }
    return false;
  }
  //Was anything said of pos, for or against?
  bool Told(uint32_t pos) const {
    for (const Fact& f : facts) { if (f.term == pos) { return true; } }
    return false;
  }

  /* What one of a kind does, by what its kind does (pos: PRESENT(flying(@3)), t: as said): Tweety is a bird, and
     birds fly: Yes, Tweety flies. Almost all do: Tweety probably flies. No penguin does: No. 0 if its kind says nothing.
     Only what it does now, habitually: did it fly? asks about an event, which no default tells */
  uint32_t ByDefault(uint32_t pos, uint32_t t) const {
    if (!HeadIs(pos, "PRESENT") || Arity(pos) != 1) { return 0; }
    uint32_t c = Arg(pos, 1);
    uint32_t id = IsApp(c) && Arity(c) >= 1 && IsVerb(Head(c)) ? RefId(Arg(c, 1)) : 0;
    uint32_t k = id && id < ents.size() ? ents[id].Kind() : 0;
    if (!k) { return 0; }
    const SlotEntry* sl = ValueOf(k, CORE(behavior), DoneBy(c, MkTag("_")));
    if (!sl || !sl->sure.Believed()) {  //Tweety is a finch: probably a songbird, so probably flies (ABSTRACTION)
      for (auto [u, r] : LikelyKinds(k)) {
        if (const SlotEntry* ul = ValueOf(u, CORE(behavior), DoneBy(c, MkTag("_"))); ul && ul->sure.Believed() && ul->share.All()) { return Hedged(r, t); }
      }
      return 0;
    }
    if (sl->share.None()) { return SayNo(Negated(t)); }
    if (sl->share.All()) { return SayYes(t); }
    if (sl->share.lo < TypeTree::DEFAULT_LO) { return 0; }  //some birds fly: says nothing of Tweety
    return Probably(t);
  }

  //PRESENT(being(x, a(thief))) => PRESENT(possibly(being(...))): the man is possibly a thief
  static uint32_t Possibly(uint32_t t) {
    if (Arity(t) == 1 && IsTagSym(Head(t))) { return MkApp(Head(t), {MkApp(W(CORE(possibly)), {Arg(t, 1)})}); }
    return MkApp(W(CORE(possibly)), {t});
  }
  //PRESENT(flying(x)) => PRESENT(probably(flying(x))): Tweety probably flies
  static uint32_t Probably(uint32_t t) {
    //PAST(not(...)): probably did not, outside the tense (as read)
    if (Arity(t) == 1 && IsTagSym(Head(t)) && NodeOf(Head(Arg(t, 1))) != CORE(not_)) { return MkApp(Head(t), {MkApp(W(CORE(probably)), {Arg(t, 1)})}); }
    return MkApp(W(CORE(probably)), {t});
  }

  /* Why is t so? Its reasons said (REASONS): Tweety probably flies because Tweety is a bird and almost all birds fly.
     About a kind, by what it inherits: a sparrow probably flies because a sparrow is a bird and almost all birds fly.
     Only told: who said it (John told me). Believed false: that it isn't (Tweety does not fly). Else I do not know */
  uint32_t Why(uint32_t t) {
    bool neg = false;
    uint32_t pos = Able(Positive(t, neg));  //why can Tweety fly? as why does it
    uint32_t raw = pos;  //as asked, before its referents are put in (an event found by shape: GOALS)
    bool gen = Generic(pos);
    asking = true;
    pos = gen ? Learned(pos) : Resolve(pos);
    asking = false;
    if (!gen && !neg && std::ranges::none_of(facts, [&](const Fact& f) { return f.term == pos; })) {  //why was the duckling sad? he was very sad
      bool n = false;
      uint32_t c = Untensed(pos, n);
      for (const Fact& f : facts) {
        bool fn = false;
        uint32_t fc = f.generic || !f.sure.Believed() ? 0 : Untensed(f.term, fn);
        if (!fc || fn || !IsApp(c) || !IsApp(fc) || Arity(c) != 2 || Arity(fc) != 2 || Head(c) != Head(fc) || Arg(c, 1) != Arg(fc, 1) || Name(Head(pos)) != Name(Head(f.term))) { continue; }
        uint32_t a = Arg(fc, 2);
        if (IsApp(a, 1) && BranchNodeOf(Head(a)) == CORE(adverb) && Arg(a, 1) == Arg(c, 2)) { pos = f.term; }
      }
    }
    if (!gen && !neg && std::ranges::none_of(facts, [&](const Fact& f) { return f.term == pos; })) {  //why did the bears go for a walk? the walk they went for: the event told, by its shape
      Shape sh;
      for (auto& [f, wh] : Matching(raw, sh)) { if (std::ranges::any_of(causes, [&](const auto& c) { return c.first == f->term; })) { pos = f->term; break; } }  //one told with its cause
    }
    if (!gen && !neg && std::ranges::none_of(facts, [&](const Fact& f) { return f.term == pos; })) { if (const uint32_t f = Dated(pos)) { pos = f; } }  //why was the air cold? it was, during the night
    {  //work back first: what would show it
      std::vector<uint32_t> seen, missing;
      Prove(pos, neg, PROVE_DEPTH, seen, missing);
    }
    std::vector<bool> said(ents.size(), true);
    uint32_t because = W(CORE(because));
    auto reasons = [&](const std::vector<uint32_t>& all) {  //Tweety is a bird and almost all birds fly
      std::vector<uint32_t> ps, parts = Worthy(all);  //as many as they want (LISTENER)
      for (uint32_t p : parts) { ps.push_back(Speakable(SureOf(p).Doubted() ? Denied(p) : p, said)); }  //because they did not believe him
      return ps.size() == 1 ? ps[0] : MkApp(W(CORE(and_)), ps);
    };
    for (const Fact& f : facts) {
      if (f.term != pos) { continue; }
      uint32_t as = Speakable(f.term, said);
      if (f.sure.Doubted() != neg && (f.sure.Believed() || f.sure.Doubted())) { return Speakable(Denied(f.term), said); }  //it isn't
      for (const Reason& r : f.why) {  //the first reason that holds
        if (r.against == neg && PremiseSure(r) >= MERGE_AT) {
          std::vector<uint32_t> parts = r.premises;
          if (r.rule) { parts.push_back(r.rule); }
          if (parts.empty()) { continue; }
          uint32_t base = neg ? Negated(as) : as;
          uint32_t head = (f.sure.Believed() && !Usual(f)) || f.sure.Doubted() ? base : Probably(base);
          return MkApp(because, {head, reasons(parts)});
        }
      }
      for (const auto& [e, cs] : causes) {  //told why, by or of what wasn't (he lost because he did not get the letter): no reason holds what's denied
        if (e != f.term || cs.empty()) { continue; }
        return MkApp(because, {neg ? Negated(as) : as, reasons(cs)});
      }
      if (auto g = Grounds(f); !g.empty() && std::ranges::none_of(causes, [&](const auto& x) { return x.first == f.term; })) {  //did not believe him: what he had said (TRUST)
        return MkApp(because, {neg ? Negated(as) : as, reasons(g.back())});
      }
      if (uint32_t m = neg ? 0 : WhyDone(pos, raw)) { return m; }  //a goal's motive, an act's goal (GOALS)
      for (const Just& j : f.just) {  //told: by whom
        if (j.against != neg || j.source == SELF) { continue; }
        return Speakable(MkApp(MkTag("PAST"), {MkApp(W(CORE(telling)), {Ref(j.source), Ref(SELF)})}), said);
      }
    }
    if (uint32_t m = gen || neg ? 0 : WhyDone(pos, raw)) { return m; }  //why would the wolf try to eat the pigs? (not told)
    if (gen && !neg && HeadIs(pos, "PRESENT") && Arity(pos) == 1) {  //a kind, by what it inherits
      uint32_t c = Arg(pos, 1);
      Statement st = Parts(c);
      uint32_t k = NodeOf(st.kind);
      const SlotEntry* sl = k && st.key && st.val ? ValueOf(k, st.key, st.val) : nullptr;
      //uint32_t y = st.cls && !st.key ? AdjClass(NodeOf(st.cls)) : 0, from = 0;
      uint32_t y = StatedClass(st), from = 0;
      if (const Link* l = y ? ClassLink(k, y, &from) : nullptr; l && from != k && !l->share.None()) {  //a wolf is carnivorous because a wolf is a carnivore and carnivores are
        uint32_t fn = tree.nodes[from].name, fw = SenseWord(fn);
        uint32_t is = Present(MkApp(W(CORE(being)), {AKind(k), AKind(from)}));
        uint32_t head = l->share.All() ? Present(c) : Probably(Present(c));
        return MkApp(because, {head, reasons({is, SharedDoes(MkApp(Head(c), {MkTag("_"), Arg(c, 2)}), fw, l->share)})});
      }
      if (sl && sl->from != k && sl->sure.Believed() && !sl->share.None()) {
        uint32_t fn = tree.nodes[sl->from].name, fw = SenseWord(fn);
        Share sh;
        EstimateOf(sl->from, st.key, st.val, sh);
        uint32_t is = Present(MkApp(W(CORE(being)), {AKind(k), AKind(sl->from)}));
        uint32_t head = sl->known || sh.All() ? Present(c) : Probably(Present(c));
        return MkApp(because, {head, reasons({is, SharedDoes(sl->val, fw, sh)})});
      }
    }
    return DontKnow();
  }

  /* Are some dogs tools? / can a dog be a tool? / do some dogs bite? (t: the claim in normal form, Quantified): yes
     if all or some are (told, proven or in the dictionary), no if none are, I do not know otherwise. All: as is a dog
     a tool? */
  uint32_t AnswerShare(uint32_t t) {
    bool neg = false;
    uint32_t pos = Positive(t, neg);
    Statement st = Parts(Arg(pos, 1));
    if (st.share.All() && Quantified(pos)) { return AnswerFact(pos); }  //are most houses built by people?: what it's done to, no share of a kind's doings
    if (st.share.All()) { return Answer(MkApp(MkTag("QUESTION"), {pos})); }
    uint32_t k = st.kind ? NodeOf(st.kind) : 0, y = st.cls && !st.key ? NodeOf(st.cls) : 0;
    if (!k || !IsNoun(k) || (!y && !st.val) || (y && !IsNoun(y) && !AdjFeature(y))) { return DontKnow(); }
    Sure sr = SureOf(pos);
    bool yes = sr.Believed(), no = sr.Doubted();
    if (y) {
      const Link* l = tree.LinkTo(k, y);
      yes |= SomeKnown(k, y);
      no |= l && l->share.None() && l->sure.Believed();
    } else if (const Slot* sl = ValueOf(k, st.key, st.val); sl && sl->sure.Believed()) {  //some dogs bite: some or all do
      yes |= !sl->share.None();
      no |= sl->share.None();
    }
    if (yes != no && yes != neg) { return SayYes(neg ? Denied(pos) : pos); }
    if (yes != no) { return neg ? SayNo(pos) : Present(Arg(Denied(pos), 1)); }  //No dogs are tools
    return DontKnow();
  }

  /* Is a kind in an adjective's class (c: being(a(wolf), carnivorous))? By its own link or the nearest kind's above it:
     all: yes; none: no; most or more, inherited: probably; some, its own: some wolves are. Not being in it says
     nothing (classes overlap: a dog not said to be wet may be) */
  //Is kind k all of another value of the quality class y is one of, one that takes one value (sex: single; male, female)?
  static bool Excluded(uint32_t k, uint32_t y) {
    uint32_t p = y ? tree.nodes[y].parent : 0;
    if (!p || !tree.Flag(p, "single")) { return false; }
    for (uint32_t s : tree.nodes[p].kids) { if (s != y && tree.nodes[s].live && tree.Is(k, s)) { return true; } }
    return false;
  }
  uint32_t AnswerClass(uint32_t c, const Statement& st, uint32_t k, uint32_t y) {
    uint32_t from = 0;
    const Link* l = ClassLink(k, y, &from);
    for (const Fact& f : facts) { if (f.term == Present(c) && !f.sure.Believed() && !f.sure.Doubted() && f.Heard()) { return DontKnow(); } }  //disputed
    //if (!l) { return tree.Is(k, y) ? Yes(c) : Concluded(Present(c)); }
    if (!l && !tree.Is(k, y) && Excluded(k, y)) { return No(Negated(c)); }  //is a king female? No: a king is male (sex: single)
    if (!l) { return tree.Is(k, y) ? Yes(c) : Concluded(Present(c)); }
    if (l->share.All()) { return Yes(c); }
    if (l->share.None()) { return No(Negated(c)); }
    if (from != k && l->share.lo >= TypeTree::DEFAULT_LO) { return Probably(Present(c)); }  //a sparrow is probably carnivorous: almost all birds are
    return from == k ? SharedClaim(st.kind, st.cls, l->share) : DontKnow();
  }

  //Something of kinds that's no slot or class of theirs, just as it was told: do dogs sleep in houses? 0: it isn't of kinds
  static uint32_t Unshared(uint32_t t) {  //most houses: houses
    if (!IsApp(t)) { return t; }
    Share sh;
    if (IsApp(t, 1) && ShareOf(Head(t), sh)) { return Arg(t, 1); }
    std::vector<uint32_t> as;
    for (uint32_t i = 1; i <= Arity(t); i++) { as.push_back(Unshared(Arg(t, i))); }
    return MkApp(Head(t), as);
  }
  uint32_t AsTold(uint32_t t) {
    if (HasWh(t)) { return 0; }
    bool neg = false;
    const uint32_t in = InKinds(t), k = in ? Positive(Atoms(in)[0], neg) : 0;
    for (const Fact& f : facts) {
      if (!k || f.term != k) { continue; }
      if (!f.sure.Believed() && !f.sure.Doubted()) { return DontKnow(); }
      return f.sure.Believed() != neg ? SayYes(t) : SayNo(Denied(t));
    }
    for (const Fact& f : facts) { if (k && f.generic && f.sure.Believed() && f.term != k && Unshared(f.term) == k) { return f.term; } }  //are houses built of wood? Most houses are
    return k ? DontKnow() : 0;
  }
  //The answer to a question (QUESTION(...) in normal form), 0 if it isn't one it can answer yet
  uint32_t Answer(uint32_t q) {
    q = AsNow(q);
    Term x = T(q);
    if (!HeadIs(q, "QUESTION") || x.args.size() != 2) { return 0; }
    if (const uint32_t a = DerivedQ(q)) { return a; }  //what is a young dog?
    if (const uint32_t a = LikeQ(q)) { return a; }     //what is a wolf like?
    if (const uint32_t same = SameTime(x.args[1]); same != x.args[1]) { x.args[1] = same; }  //the air was cold that night. was the night cold?
    if (uint32_t a = AnswerScale(x.args[1])) { return a; }  //how big is Jimmy? is a dog bigger than a cat?
    if (uint32_t t = x.args[1]; Generic(t) && HeadIs(t, "PRESENT") && Arity(t) == 1 && (NodeOf(Head(Arg(t, 1)))) == CORE(being) && Arity(Arg(t, 1)) == 2) {
      uint32_t c = Arg(t, 1), k = NodeOf(KindWord(Arg(c, 1)));  //is a kitten a small cat?
      if (int m = k ? Measured(0, k, Arg(c, 2)) : -1; m >= 0) { return m ? Yes(c) : No(Negated(c)); }
    }
    if (uint32_t e = ByExample(x.args[1])) { return e; }  //is some number even? are all numbers even? (PROOF METHODS)
    if (uint32_t n = Quantified(x.args[1])) { return AnswerShare(n); }  //can a dog be a tool? are some dogs tools?
    if (!HasWh(x.args[1]) && !Generic(x.args[1])) { return AnswerFact(x.args[1]); }  //did the dog run?
    if (!HeadIs(x.args[1], "PRESENT")) { return 0; }
    uint32_t c = Arg(x.args[1], 1), sort = 0;
    if (NodeOf(Head(c)) == CORE(being) && Arity(c) == 2) { c = MkApp(Head(c), {Arg(c, 1), Sorted(Arg(c, 1), Arg(c, 2), sort)}); }  //is a dog a kind of animal?
    Statement st = Parts(c);
    if (!st.kind || (!st.cls && !st.key)) { return AsTold(x.args[1]); }
    uint32_t k = NodeOf(st.kind);
    if (!k || !IsNoun(k)) { return DontKnow(); }  //zorp*: a word it doesn't know
    if (st.key == CORE(behavior) && IsWhat(st.val)) { return Behaviors(k); }  //what does a dog do?
    if (st.key == CORE(behavior) && IsApp(st.val, 2) && (IsWhat(Arg(st.val, 2)) || NodeOf(Arg(st.val, 2)) == CORE(who))) { return AnswerWhom(st, k); }  //what does a frog eat? what it's said to: flies
    if (st.key && IsWhat(st.val)) {  //what is a hammer for?
      std::vector<uint32_t> vals = Believed(k, st.key);
      if (vals.empty()) { return DontKnow(); }
      uint32_t v = vals[0];
      if (vals.size() > 1) { v = MkApp(W(CORE(and_)), vals); }
      return Present(Put(c, v));
    }
    if (st.key && st.val) { return AnswerValue(c, st, k); }  //is a hammer for hitting nails? does a dog bark? (Some dogs bark. No, a penguin does not fly.)
    if (IsWhat(st.cls)) {  //what is a hammer?
      uint32_t p = tree.nodes[k].parent;
      while (Unnamed(p)) { p = tree.nodes[p].parent; }  //a crow is a bird (the unnamed kind of birds it's in has no word: ABSTRACTION)
      return p && IsNoun(p) && p != CORE(thing) ? Present(Put(c, AKind(p))) : DontKnow();
    }
    if (const uint32_t base = st.cls ? BaseNamed(NodeOf(st.cls)) : 0; base && !ClassLink(k, NodeOf(st.cls))) {  //is a stone physical? as is a stone a physical thing
      Statement as = st;
      as.cls = NodeWord(base);
      if (const uint32_t a = AnswerKind(c, as, k); a != DontKnow()) { return a; }
    }
    //if (uint32_t y = AdjClass(NodeOf(st.cls))) { return AnswerClass(c, st, k, y); }  //is a wolf carnivorous?
    if (uint32_t y = st.cls && FeatureClass(NodeOf(st.cls)) ? NodeOf(st.cls) : 0) { return AnswerFeature(c, st, k, y); }  //is a wolf carnivorous? is a seal a barker? (FEATURES)
    if (uint32_t a = Nominal(Arg(c, 1), st.cls); a != st.cls) {  //is a brother a male? as is a brother male
      Statement as = st;
      as.cls = a;
      return AnswerClass(MkApp(Head(c), {Arg(c, 1), a}), as, k, NodeOf(a));
    }
    if (const uint32_t y = st.cls ? NodeOf(st.cls) : 0; y && !st.key) {  //are dogs a species? (CLASSES OF KINDS)
      const Link* l = tree.LinkTo(k, y);
      if (l && l->one && l->sure.Believed()) { return l->share.None() ? No(Negated(c)) : Yes(c); }
      if (st.one || (l && l->one)) { return DontKnow(); }
    }
    return AnswerKind(c, st, k);
  }
  /******************** QUESTIONS OF KINDS ***********************/
  /* What no slot or class of a kind answers is looked for in what was told of kinds, part by part (OfKinds): where do bats sleep? who
     eats foxes? how many legs does a spider have? The answer is what was told, as it was: of the kind itself first, else of one above it
     (what does my fox eat? Foxes eat mice). What's asked of may be of the kind told (who does it), or the other way round (what it's done
     to: what eats animals? Wolves eat foxes).
       PROBLEM: why and how aren't found this way: nothing told says which reason is a kind's */
  //What a noun phrase says, without its article or number: PLURAL(fox), my(fox), some(PLURAL(fox)) => fox
  static uint32_t Named1(uint32_t x) {
    while (IsApp(x, 1) && (IsTagSym(Head(x)) || IsDeterminer(NodeOf(Head(x))) || ShareSaid(Head(x)) || Numbered(x))) { x = Arg(x, 1); }
    return x;
  }
  static bool ShareSaid(uint32_t h) { Share sh; return ShareOf(h, sh); }
  static bool SameNamed(uint32_t a, uint32_t b) { a = Named1(a); b = Named1(b); return a == b || (T(a).k == TK::Sym && T(b).k == TK::Sym && NodeOf(a) && NodeOf(a) == NodeOf(b)); }
  //A word only just met, no one having said what it is: hive*
  static bool OnlyMet(uint32_t x) { x = Named1(x); return T(x).k == TK::Sym && !NodeOf(x) && Name(x).ends_with("*"); }
  //Is of a kind by its place, or by a quality its word names (red, of color)?
  static bool Valued(uint32_t n, uint32_t of) {
    const Prop* p = tree.PropOf(of, "names");
    std::string err;
    const uint32_t cls = p && !p->words.empty() ? tree.Find(p->words[0], err) : 0;
    return tree.Is(n, of) || (cls && n != cls && tree.Is(n, cls));
  }
  static bool Numbered(uint32_t x) { return IsApp(x, 1) && std::isdigit((unsigned char)Name(Head(x))[0]); }
  //The kind x is, or one of a kind is; 0: none
  uint32_t KindMeant(uint32_t x) const {
    const uint32_t b = Named1(x), id = RefId(b);
    const uint32_t n = id ? (id < ents.size() ? ents[id].Kind() : 0) : T(b).k == TK::Sym ? NodeOf(b) : 0;
    return n && IsNoun(n) && !IsPronoun(n) ? n : 0;
  }
  //Does part f of what was told suit part q of a question? doer: whoever does it
  bool Suits(uint32_t q, uint32_t f, bool doer) const {
    if (q == f) { return true; }
    if (IsApp(f) && BranchNodeOf(Head(f)) == CORE(conjunction)) {  //mice and frogs: either
      for (int i = 1; i <= Arity(f); i++) { if (Suits(q, Arg(f, i), doer)) { return true; } }
      return false;
    }
    if (Name(f) == "_") { return false; }
    const uint32_t n = T(Named1(f)).k == TK::Sym ? NodeOf(Named1(f)) : 0;
    if (HasWh(q)) {
      if (!IsApp(q)) { return NodeOf(q) == CORE(who) ? n && tree.Is(n, CORE(animal)) : !n || IsNoun(n); }  //who, what
      if (!IsApp(q, 1)) { return false; }
      const uint32_t of = NodeOf(Named1(Arg(q, 1)));
      if (HeadNode(q) == CORE(what)) { return n && of && Valued(n, of); }  //what color, what animals
      return Numbered(f) && SameNamed(f, Arg(q, 1));  //how many legs
    }
    const uint32_t k = KindMeant(q);
    if (!Numbered(q) && !Numbered(f) && SameNamed(q, f)) { return true; }
    if (!k || !n || !IsNoun(n) || Numbered(q)) { return false; }
    return k == n || (doer ? tree.Is(k, n) : tree.Is(n, k));
  }
  //Does clause f, or the clause something more is said of in f (in caves), answer clause q?
  bool Answers(uint32_t q, uint32_t f) const {
    if (!IsApp(q) || !IsApp(f)) { return false; }
    if (NodeOf(Head(f)) && NodeOf(Head(q)) == NodeOf(Head(f)) && Arity(q) == Arity(f)) {
      const bool verb = IsVerb(Head(f)), done = verb && Name(Arg(f, 1)) == "_";
      bool all = true;
      for (int i = 1; i <= Arity(q) && all; i++) {
        all = !verb && i == 1 && IsApp(Arg(q, 1)) && IsVerb(Head(Arg(q, 1))) ? Answers(Arg(q, 1), Arg(f, 1)) : Suits(Arg(q, i), Arg(f, i), verb && i == (done ? 2 : 1));
      }
      if (all) { return true; }
    }
    return Beside(f) && Answers(q, Arg(f, 1));
  }
  //Sleeping in caves: a doing, and more said of it
  static bool Beside(uint32_t f) { return IsApp(f, 2) && IsPreposition(NodeOf(Head(f))) && IsApp(Arg(f, 1)) && IsClause(Present(Arg(f, 1))); }
  //Is f told of a place, or (time) a time, that q is asked of?
  bool AnswersWhere(uint32_t q, uint32_t f, bool time) const {
    if (!Beside(f)) { return false; }
    const uint32_t at = IsApp(Arg(f, 2), 2) ? Arg(Arg(f, 2), 1) : Arg(f, 2), n = T(Named1(at)).k == TK::Sym ? NodeOf(Named1(at)) : 0;  //in forests in Europe
    const bool in = !time && OnlyMet(at) ? true : n && IsNoun(n) && (time ? tree.Is(n, CORE(time_thing)) : !tree.Is(n, CORE(time_thing)) && tree.Is(n, CORE(physical_thing)));
    return (in && Answers(q, Arg(f, 1))) || AnswersWhere(q, Arg(f, 1), time);
  }
  //The clause a question asks of, its can and its tense taken off, if it's of how things are (past: or were); 0 if not. where: NodeOf where or when, else 0
  static uint32_t AskedOf(uint32_t t, uint32_t& where, bool past = false) {
    where = 0;
    if (IsApp(t, 1) && !HeadIs(t, "QUESTION") && HeadIs(Arg(t, 1), "QUESTION")) { where = NodeOf(Head(t)); t = Arg(t, 1); }
    if (!HeadIs(t, "QUESTION") || Arity(t) != 1) { return 0; }
    t = Arg(t, 1);
    bool now = false;
    for (; IsApp(t, 1) && (HeadIs(t, "PRESENT") || (past && HeadIs(t, "PAST")) || NodeOf(Head(t)) == CORE(can)); t = Arg(t, 1)) { now = true; }
    return now && IsApp(t) && !IsTagSym(Head(t)) && NodeOf(Head(t)) != CORE(not_) ? t : 0;
  }
  //Who or what clause c is said of: under in, at, during ..., its doer, or what it's done to
  static uint32_t AskedWho(uint32_t c) {
    while (Beside(c)) { c = Arg(c, 1); }
    return !IsApp(c) || !Arity(c) ? 0 : Arity(c) > 1 && Name(Arg(c, 1)) == "_" ? Arg(c, 2) : Arg(c, 1);
  }
  static bool OfAKind(uint32_t x) { return IsApp(x, 1) && (HeadIs(x, "PLURAL") || Definiteness(Head(x)) == 'i') && !HasWh(x); }
  //A brick is made of clay, bricks are made of clay
  static bool SaysSame(uint32_t a, uint32_t b) {
    if (a == b || (OfAKind(a) && OfAKind(b) && SameNamed(a, b))) { return true; }
    if (!IsApp(a) || !IsApp(b) || Arity(a) != Arity(b) || Head(a) != Head(b)) { return false; }
    for (int i = 1; i <= Arity(a); i++) { if (!SaysSame(Arg(a, i), Arg(b, i))) { return false; } }
    return true;
  }
  //What was told of kinds that answers t; 0 if nothing does, or it isn't asked of how kinds are
  uint32_t OfKinds(uint32_t t) const {
    static constexpr size_t SAID = 3;  //things: no more are said of it
    uint32_t where = 0;
    const uint32_t c = AskedOf(t, where);
    if (!c || (where && where != CORE(where) && where != CORE(when))) { return 0; }
    const uint32_t who = AskedWho(c), k = who ? KindMeant(who) : 0;
    if (!where && !HasWh(c) && (OfAKind(who) || HeadNode(Arg(HeadIs(Arg(t, 1), "PRESENT") ? Arg(t, 1) : t, 1)) != CORE(can))) { return 0; }  //do foxes swim? by how many do; is my dog big? isn't its kind's to say
    if (const uint32_t id = who ? RefId(Named1(who)) : 0; id && DenyOf(id)) { return 0; }  //a fake dog
    std::vector<uint32_t> own, above;
    for (const Fact& f : facts) {
      if (!f.generic || f.ask || !f.sure.Believed() || !HeadIs(f.term, "PRESENT") || Arity(f.term) != 1) { continue; }
      const uint32_t x = Arg(f.term, 1);
      if (!(where ? AnswersWhere(c, x, where == CORE(when)) : Answers(c, x))) { continue; }
      std::vector<uint32_t>& to = !k || KindMeant(AskedWho(x)) == k ? own : above;
      if (std::ranges::none_of(to, [&](uint32_t o) { return SaysSame(o, f.term); })) { to.push_back(f.term); }
    }
    std::vector<uint32_t>& all = own.empty() ? above : own;
    if (all.size() > SAID) { all.resize(SAID); }
    return all.empty() ? 0 : all.size() == 1 ? all[0] : MkApp(W(CORE(and_)), all);
  }
  //What is Norland? who is John? What they were said to be, by anyone; 0: no one said, or it isn't asked
  uint32_t WhatOne(uint32_t t) {
    uint32_t where = 0;
    const uint32_t c = AskedOf(t, where, true), who = c && !where && HeadNode(c) == CORE(being) && Arity(c) == 2 ? Arg(c, 1) : 0;
    if (!who || HasWh(who) || (NodeOf(Arg(c, 2)) != CORE(what) && NodeOf(Arg(c, 2)) != CORE(who))) { return 0; }
    asking = true;
    const uint32_t id = RefId(Resolve(who));
    asking = false;
    std::vector<bool> said(ents.size(), true);
    for (size_t i = facts.size(); id && i-- > 0;) {
      const uint32_t x = facts[i].sure.Believed() && (HeadIs(facts[i].term, "PRESENT") || HeadIs(facts[i].term, "PAST")) ? Arg(facts[i].term, 1) : 0;  //was a physicist
      if (IsApp(x, 2) && HeadNode(x) == CORE(being) && RefId(Arg(x, 1)) == id && IsApp(Arg(x, 2)) && (KindMeant(Arg(x, 2)) || OnlyMet(Arg(x, 2)))) { return Speakable(facts[i].term, said); }
    }
    if (id >= FIRST_THING && id < ents.size() && IsName(who) && ents[id].Kind() && IsNoun(ents[id].Kind()) && !Denying(DenyAdj(id))) { return Speakable(Present(MkApp(Head(c), {Ref(id), AKind(ents[id].Kind())})), said); }  //the dog is called Rex: a dog
    return 0;
  }
  /******************** EVENTS ***********************/
  /* What happens is something in particular too: "the wolf ate the pig" says there was one eating, whose doer is the wolf. The event is what
     happened (events, a node under its doing: Tree.h ONES); a fact is someone's word that it did (Fact.event), so two who tell of it, one
     saying more than the other, tell of one event. Being brown is no event, nor is what's wanted, expected, or didn't happen.
     A noun can mean one (Entity.event, Event.meant; EventCalled): by its verb's own word (they fought, the fight), its -ing (a wedding), or
     what the dictionary says it's a doing of (a meal: doing eating). It's its doer's: the wolf's meal.
     When it was is when what it was part of was: John danced at the party, and the party was on Monday (WhenHappened).
     The cook, the guard, the dancer: whoever last cooked, guarded or danced, when what's said of them is said of the living (DoerCalled).
     The fight between John and Tom, the dance in the garden: by who took part and what it was at (EventWith) */
  //fact i is of something that happened: which, one of its own or one another already told of
  void Occur(int i) {
    const uint32_t t = facts[i].term;
    if (facts[i].event || !Tense(t) || HeadIs(t, "FUTURE") || !Doing(t) || (HeadIs(t, "PRESENT") && !HasTag(t, "PROGRESSIVE") && !HasTag(t, "PERFECT"))) { return; }
    Shape s;
    Flatten(t, s);
    if (s.neg || !s.verb || HasWh(t)) { return; }
    if (const uint32_t e = ToldOf(s, i)) { facts[i].event = e; }
    else { events.push_back(Occurrence{}); facts[i].event = events.size() - 1; }
    Describe1(facts[i].event, t);
  }
  //Does t say something happened: a doing, known or not (he zorped), no state, and nothing that keeps it from having (he could run, he wanted to)?
  static bool Doing(uint32_t t) {
    bool n = false;
    uint32_t c = Untensed(t, n);
    if (n || AimOf(c)) { return false; }
    for (; IsApp(c) && !IsVerb(Head(c)); c = Arg(c, 1)) { if (const uint32_t h = NodeOf(Head(c)); h && !IsAdverb(h) && !IsPreposition(h)) { return false; } }
    return IsApp(c) && !(NodeOf(Head(c)) && tree.Flag(NodeOf(Head(c)), "state"));
  }
  static uint32_t VerbIn(uint32_t t) { const uint32_t c = VerbClause(Untensed(t)); return c ? Head(c) : 0; }
  static bool HasTag(uint32_t t, const char* tag) { for (; IsApp(t); t = Arg(t, 1)) { if (HeadIs(t, tag)) { return true; } } return false; }
  //The parts of event e, from what's told of it
  void Describe1(uint32_t e, uint32_t t) {
    Node& n = events[e].node;
    n.live = true;
    n.parent = NodeOf(VerbIn(t)) ? NodeOf(VerbIn(t)) : CORE(doing);  //zorp*: some doing
    std::vector<uint32_t> at;
    const uint32_t c = VerbClause(Peeled(Untensed(t), at));
    const auto part = [&](uint32_t key, uint32_t val) {
      if (key && Name(val) != "_" && std::ranges::none_of(n.slots, [&](const Slot& o) { return o.key == key && o.val == val; })) { n.slots.push_back({.key = key, .val = val}); }
    };
    if (std::ranges::none_of(n.also, [](const Link& l) { return l.parent == CORE(event); })) { n.also.push_back({CORE(event)}); }
    for (int i = 1; c && i <= Arity(c); i++) { part(i == 1 ? CORE(who) : CORE(what), Arg(c, i)); }
    for (uint32_t p : at) { part(NodeOf(Head(p)), Arg(p, 1)); }
  }
  //The thing alone, not where it was: the pig in the house
  static uint32_t Themselves(uint32_t a) { return IsApp(a, 2) && BranchNodeOf(Head(a)) == CORE(preposition) && RefId(Arg(a, 1)) ? Arg(a, 1) : a; }
  //The event another told of that fact i, of shape s, tells of too: the same doing by and to the same, one of the two saying more; 0 none
  uint32_t ToldOf(const Shape& s, int i) const {
    for (int k = i - 1; k >= 0; k--) {
      const Fact& f = facts[k];
      if (!f.event || f.line != facts[i].line || f.just.empty() || f.just[0].source == speaker) { continue; }
      Shape o;
      Flatten(f.term, o);
      if (o.verb != s.verb || !std::ranges::equal(o.args, s.args, {}, Themselves, Themselves)) { continue; }
      const auto within = [](const auto& a, const auto& b) { return std::ranges::all_of(a, [&](const auto& x) { return IsIn(x, b); }); };
      if ((within(s.pps, o.pps) && within(s.mods, o.mods)) || (within(o.pps, s.pps) && within(o.mods, s.mods))) { return f.event; }
    }
    return 0;
  }
  //After a life's read back: the events its facts are of
  void Reoccur() {
    for (int i = 0; i < facts.size(); i++) {
      const uint32_t e = facts[i].event;
      if (!e) { continue; }
      while (events.size() <= e) { events.push_back(Occurrence{}); }
      Describe1(e, facts[i].term);
    }
    for (int i = FIRST_THING; i < ents.size(); i++) { if (const uint32_t e = ents[i].event; e && e < events.size()) { Mean(ents[i], e); } else if (e) { ents[i].event = 0; } }
  }
  //e is what a noun means event n by
  void Mean(Entity& e, uint32_t n) {
    e.event = n;
    events[n].meant = e.id;
    for (uint32_t k : {events[n].node.parent, (uint32_t)CORE(event)}) { e.node.also.push_back({k}); }
  }
  uint32_t DoerOf(uint32_t e) const {
    for (const Slot& s : events[e].node.slots) { if (s.key == CORE(who)) { return RefId(s.val); } }
    return 0;
  }
  /* The events told of that noun could mean, in order, owner's if one is said (John's fight: he did it, or it was done to him): by the
     verb's own word (the fight), its -ing, a word made from it (the arrival: Lexicon.h WORDS FROM DOINGS), or what the dictionary says it's a
     doing of (the meal). None if what's said of it is said only of the living: the cook slept */
  std::vector<uint32_t> EventsCalled(uint32_t noun, uint32_t owner) const {
    std::vector<uint32_t> out;
    uint32_t b = noun;
    while (IsApp(b, 1) && !HeadIs(b, "GERUND")) { b = Arg(b, 1); }
    if (HeadIs(b, "GERUND")) { b = Head(VerbClause(Arg(b, 1)) ? VerbClause(Arg(b, 1)) : Arg(b, 1)); }
    if (T(b).k != TK::Sym) { return out; }
    const uint32_t n = NodeOf(b);
    const Prop* of = n ? tree.PropOf(n, "doing") : nullptr;
    const std::string does = n && !of && !IsAction(n) ? DoingNamed(n) : "";
    if (n && !of && !IsAction(n) && does.empty()) { return out; }  //a known thing: the hammer
    if (OfSomeone()) { return out; }
    std::string w = Name(b);
    Unstar(w);
    for (const Fact& f : facts) {
      if (!f.event || f.line != line || !f.sure.Believed() || IsIn(f.event, out)) { continue; }
      Shape s;
      Flatten(f.term, s);
      if (owner && std::ranges::none_of(s.args, [&](uint32_t a) { return RefId(a) == owner; })) { continue; }
      const uint32_t is = NodeOf(VerbIn(f.term));
      if (of ? std::ranges::any_of(of->words, [&](const std::string& o) { return is ? tree.Is(is, NodeOf(Word(o, "action"))) : VerbSaid(f.term, [&](const std::string& v) { return v == o; }); })
             : !does.empty() ? VerbSaid(f.term, [&](const std::string& v) { return lex.SameVerb(v, does); })
             : n ? is && tree.Is(is, n)
             : VerbSaid(f.term, [&](const std::string& v) { return v == Lower(w) || lex.MadeFrom(Lower(w), v, false); })) { out.push_back(f.event); }
    }
    if (out.empty() && !does.empty()) { return EventsNear(NodeOf(Word(does, "action")), owner); }
    return out;
  }
  uint32_t EventCalled(uint32_t noun, uint32_t owner) const { const std::vector<uint32_t> es = EventsCalled(noun, owner); return es.empty() ? 0 : es.back(); }  //the latest
  /* The events told of by a word near doing d, one a kind of the other: the journey (travelling), after John went to France. Not by one that says hardly
     anything (doing, moving: BroadDoing) */
  std::vector<uint32_t> EventsNear(uint32_t d, uint32_t owner) const {
    std::vector<uint32_t> out;
    if (!d || BroadDoing(d)) { return out; }
    for (const Fact& f : facts) {
      const uint32_t is = f.event && f.line == line && f.sure.Believed() && !IsIn(f.event, out) ? NodeOf(VerbIn(f.term)) : 0;
      if (!is || BroadDoing(is) || (!tree.Is(d, is) && !tree.Is(is, d))) { continue; }
      Shape s;
      Flatten(f.term, s);
      if (!owner || std::ranges::any_of(s.args, [&](uint32_t a) { return RefId(a) == owner; })) { out.push_back(f.event); }
    }
    return out;
  }
  static bool BroadDoing(uint32_t d) { return d == CORE(doing) || tree.Is(CORE(doing), d) || tree.nodes[d].parent == CORE(doing) || !IsAction(tree.nodes[d].parent); }
  //The verb the definition of kind n says it's the doing of, "" if none
  static std::string DoingNamed(uint32_t n) {
    const Meant* m = meaning && doneIn ? meaning(n) : nullptr;
    return m ? doneIn(m->text) : "";
  }
  //Does ok take a word of the verb t has: cook; arriv, guessed?
  static bool VerbSaid(uint32_t t, const std::function<bool(const std::string&)>& ok) {
    const uint32_t v = VerbIn(t), is = NodeOf(v);
    if (!v) { return false; }
    if (!is) { std::string w = Name(v); Unstar(w); return ok(Lower(w)); }
    for (uint32_t s = 1; s < tree.senses.size(); s++) { if (tree.senses[s].node == is && tree.senses[s].lang == language && ok(Lower(tree.Spell(s)))) { return true; } }
    return false;
  }
  //Is what's said of the noun being resolved said of the living only: it slept, it was hungry?
  bool OfSomeone() const {
    if (!atVerb || atSlot < 0) { return false; }
    if (saidOf && atVerb == CORE(being)) { return Fitness(CORE(event), atVerb, atSlot, saidOf) == 0 || Minded(saidOf) || tree.Is(saidOf, CORE(mood)); }
    if (const auto* ex = tree.Expect(atVerb); ex && atSlot < ex->size() && !(*ex)[atSlot].empty()) { return std::ranges::all_of((*ex)[atSlot], [](uint32_t n) { return Living(n); }); }
    return Fitness(CORE(event), atVerb, atSlot, 0) == 0;
  }
  //Who the cook, the guard or the dancer is: whoever last cooked, guarded or danced; 0 none told
  uint32_t DoerCalled(uint32_t noun) const {
    uint32_t b = noun;
    while (IsApp(b, 1)) { b = Arg(b, 1); }
    if (T(b).k != TK::Sym || HeadIs(b, "GERUND")) { return 0; }
    const uint32_t n = NodeOf(b);
    if (n && !IsAction(n) && !tree.Is(n, CORE(person))) { return 0; }
    std::string w = n ? tree.Spell(T(b).s) : Name(b);
    Unstar(w);
    w = Lower(w);
    for (int i = (int)facts.size() - 1; i >= 0; i--) {
      const Fact& f = facts[i];
      if (!f.event || f.line != line || !f.sure.Believed()) { continue; }
      if (!VerbSaid(f.term, [&](const std::string& v) { return lex.MadeFrom(w, v, true) || (v == w && OfSomeone()); })) { continue; }
      const uint32_t id = DoerOf(f.event);
      return id && !ents[id].plural && Animate(ents[id]) ? id : 0;
    }
    return 0;
  }
  //What a noun means events es by: the one, or all of them together (both fights). ord: which of those it could mean the first of es is
  uint32_t Meant1(const std::vector<uint32_t>& es, uint32_t noun, int ord) {
    std::vector<uint32_t> ids;
    for (uint32_t n : es) {
      if (!events[n].meant) {
        uint32_t b = noun;
        while (IsApp(b, 1) && !HeadIs(b, "GERUND")) { b = Arg(b, 1); }
        Entity& e = New();
        e.SetKind(NodeOf(b));
        e.noun = e.head = b;
        e.det = W(CORE(the));
        Mean(e, n);
      }
      ents[events[n].meant].ord = ord++;
      ids.push_back(events[n].meant);
    }
    return ids.size() == 1 ? Mention(ids[0]) : Group(ids);
  }

  //Clause c without what it was at, in or during, each of those kept in at: at(dancing(@5), @3)
  static uint32_t Peeled(uint32_t c, std::vector<uint32_t>& at) {
    while (IsApp(c, 2) && BranchNodeOf(Head(c)) == CORE(preposition) && IsClause(Arg(c, 1))) {
      uint32_t p = Head(c), y = Arg(c, 2);
      for (; IsApp(y, 2) && BranchNodeOf(Head(y)) == CORE(preposition); y = Arg(y, 1)) { at.push_back(MkApp(Head(y), {Arg(y, 2)})); }  //at the party during the night
      at.push_back(MkApp(p, {y}));
      c = Arg(c, 1);
    }
    return c;
  }
  //Does p(y) say when: during the night, on Monday (a name, of what's no one or thing known)?
  bool SaysWhen(uint32_t p) const {
    if (!IsApp(p, 1) || BranchNodeOf(Head(p)) != CORE(preposition)) { return false; }
    const uint32_t y = Arg(p, 1), id = RefId(y), k = id ? ents[id].Kind() : SaidKind(y);
    return k ? tree.Is(k, CORE(time_thing)) : id && ents[id].name && NodeOf(Head(p)) == CORE(on_place);
  }
  //When what id means was: the party was on Monday; else when what it was part of was
  uint32_t WhenWas(uint32_t id, int deep = 0) const {
    if (!id || deep > PLACES_DEEP) { return 0; }
    for (int i = (int)facts.size() - 1; i >= 0; i--) {
      bool n = false;
      const uint32_t c = facts[i].generic || !facts[i].sure.Believed() ? 0 : Untensed(facts[i].term, n);
      if (n || !c || !IsApp(c, 2) || NodeOf(Head(c)) != CORE(being) || RefId(Arg(c, 1)) != id) { continue; }
      if (SaysWhen(Arg(c, 2))) { return Arg(c, 2); }
    }
    if (const uint32_t e = ents[id].event) { for (const Fact& f : facts) { if (f.event == e) { if (const uint32_t w = WhenOf(f, deep + 1)) { return w; } } } }
    return 0;
  }
  //When what fact f tells of happened, as told of it or of what it was at
  uint32_t WhenOf(const Fact& f, int deep = 0) const {
    std::vector<uint32_t> at;
    Peeled(Untensed(f.term), at);
    for (uint32_t p : at) { if (SaysWhen(p)) { return p; } }
    for (uint32_t p : at) { if (const uint32_t w = WhenWas(RefId(Arg(p, 1)), deep + 1)) { return w; } }
    return 0;
  }
  //When what c asks of (PAST(dancing(@5)), PAST(being(@3, _))) was; 0 not told
  uint32_t WhenHappened(uint32_t c) const {
    bool n = false;
    const uint32_t in = Untensed(c, n);
    if (n || !IsApp(in)) { return 0; }
    if (NodeOf(Head(in)) == CORE(being)) { return Arity(in) == 2 && Name(Arg(in, 2)) == "_" ? WhenWas(RefId(Arg(in, 1))) : 0; }
    std::vector<uint32_t> asked;
    const uint32_t core = Peeled(in, asked);
    for (int i = (int)facts.size() - 1; i >= 0; i--) {
      const Fact& f = facts[i];
      if (!f.event || !f.sure.Believed()) { continue; }
      std::vector<uint32_t> at;
      if (Peeled(Untensed(f.term), at) != core || !std::ranges::all_of(asked, [&](uint32_t a) { return IsIn(a, at); })) { continue; }
      if (const uint32_t w = WhenOf(f)) { return w; }
    }
    return 0;
  }

  //How many times a fact says it happened: he ran, twice, three times
  int TimesSaid(uint32_t t) const {
    for (; IsApp(t); t = Arg(t, 1)) {
      if (IsApp(t, 1) && NodeOf(Head(t)) == CORE(twice)) { return 2; }
      if (IsApp(t, 2)) { if (const int n = TimesIn(Arg(t, 2))) { return n; } }
    }
    return 1;
  }
  //three(PLURAL(time)): 3; 0 if t isn't that
  int TimesIn(uint32_t t) const {
    if (const uint32_t id = RefId(t)) { return ents[id].Kind() == CORE(time_thing) ? ents[id].count : 0; }
    const Desc d = IsApp(t, 1) ? Describe(t) : Desc{};
    return d.count && NodeOf(BareNoun1(t)) == CORE(time_thing) ? d.count : 0;
  }
  static uint32_t BareNoun1(uint32_t t) { while (IsApp(t, 1)) { t = Arg(t, 1); } return t; }
  static bool Counting(uint32_t t) { return IsApp(t, 1) && NodeOf(Head(t)) == CORE(how_many); }
  /* What's asked of what happened:
       who did the attack?                    whoever its event is by
       what was the fight?                    what happened, told
       how many times did John run?           the events that fit, each as often as it was said to be
       what events happened? how many events  all told of, in order
       what happened during the storm?        what it did, was done to it or was at it, when nothing's said to be during it */
  uint32_t EventQ(uint32_t t) {
    const uint32_t in = HeadIs(t, "QUESTION") && Arity(t) == 1 && HeadIs(Arg(t, 1), "PAST") ? Arg(t, 1) : 0;
    std::vector<uint32_t> at;
    const uint32_t c = in ? Peeled(Arg(in, 1), at) : 0;
    if (!c || !IsApp(c)) { return 0; }
    std::vector<bool> said(ents.size(), true);
    const uint32_t verb = NodeOf(Head(c)), last = Arg(c, Arity(c));
    if (Arity(c) == 2 && NodeOf(Arg(c, 1)) == CORE(who) && (verb == CORE(doing) || std::ranges::any_of(Spellings(verb), [](const std::string& v) { return lex.InRole("event-light", v); })) && !HasWh(last)) {  //who did the attack? who made the journey?
      const uint32_t e = Asked(last);
      return !e ? 0 : DoerOf(e) ? Speakable(Ref(DoerOf(e)), said) : DontKnow();
    }
    if (Arity(c) == 2 && verb == CORE(being) && (NodeOf(last) == CORE(what) || NodeOf(Arg(c, 1)) == CORE(what))) {
      const uint32_t x = NodeOf(last) == CORE(what) ? Arg(c, 1) : last, e = HasWh(x) ? 0 : Asked(x);
      for (const Fact& f : facts) { if (e && f.event == e) { return Speakable(f.term, said); } }
      return 0;
    }
    if (verb == CORE(happening) && Arity(c) == 1 && at.empty() && IsApp(last, 1) && NodeOf(BareNoun1(last)) == CORE(event)) { return AllThat(Counting(last)); }
    if (verb == CORE(happening) && Arity(c) == 1 && at.size() == 1 && IsWhat(last)) { return During(Arg(at[0], 1)); }
    if (Counting(last) && NodeOf(BareNoun1(last)) == CORE(time_thing)) {
      std::vector<uint32_t> as;
      for (int i = 1; i < Arity(c); i++) { as.push_back(Arg(c, i)); }
      uint32_t q = MkApp(Head(c), as);
      for (int i = (int)at.size() - 1; i >= 0; i--) { q = MkApp(Head(at[i]), {q, Arg(at[i], 1)}); }
      Shape s;
      const int n = Times(Matching(MkApp(Head(t), {MkApp(Head(in), {q})}), s));
      const uint32_t time = W(CORE(time_thing));
      return !n ? DontKnow() : MkApp(MkTag(std::to_string(n)), {n == 1 ? time : MkApp(MkTag("PLURAL"), {time})});
    }
    return 0;
  }
  //The event noun phrase x means, 0 if none
  uint32_t Asked(uint32_t x) {
    asking = true;
    const uint32_t id = RefId(Resolve(x));
    asking = false;
    return id && id < ents.size() ? ents[id].event : 0;
  }
  template <class M> int Times(const M& ms) const {
    std::map<uint32_t, int> n;
    for (const auto& [f, b] : ms) { if (f->event) { n[f->event] = std::max(n[f->event], TimesSaid(f->term)); } }
    int out = 0;
    for (const auto& [e, k] : n) { out += k; }
    return out;
  }
  //Everything told to have happened on this timeline, or how many
  uint32_t AllThat(bool count) {
    std::vector<uint32_t> out;
    std::set<uint32_t> had;
    int n = 0;
    std::vector<bool> said(ents.size(), true);
    for (const Fact* f : Events()) {
      if (!f->event || f->line != line || !had.insert(f->event).second) { continue; }
      n += TimesSaid(f->term);
      out.push_back(Speakable(f->term, said));
    }
    const uint32_t w = W(CORE(event));
    if (count) { return !n ? DontKnow() : MkApp(MkTag(std::to_string(n)), {n == 1 ? w : MkApp(MkTag("PLURAL"), {w})}); }
    return out.empty() ? DontKnow() : out.size() == 1 ? out[0] : MkApp(W(CORE(and_)), out);
  }
  //What happened at x, or during it: what was told to be at it, else what it did or was done to it
  uint32_t During(uint32_t x) {
    asking = true;
    const uint32_t id = RefId(Resolve(x));
    asking = false;
    if (!id) { return 0; }
    std::vector<bool> said(ents.size(), true);
    std::vector<uint32_t> at, by;
    for (const Fact* f : Events()) {
      if (!f->event) { continue; }
      std::vector<uint32_t> ps;
      const uint32_t core = Peeled(Untensed(f->term), ps);
      if (std::ranges::any_of(ps, [&](uint32_t x) { return RefId(Arg(x, 1)) == id; })) { at.push_back(Speakable(f->term, said)); }
      else if (Mentions(core, id)) { by.push_back(Speakable(f->term, said)); }
    }
    const std::vector<uint32_t>& out = at.empty() ? by : at;
    return out.empty() ? 0 : out.size() == 1 ? out[0] : MkApp(W(CORE(and_)), out);
  }

  /******************** QUESTIONS OF ONES ***********************/
  /* Which dogs are brown? who has a horse? how many trees are in the forest? is there a brown dog? What's asked for is a place in a clause
     (HOLE). Each one met that fits what's said of it there (dogs) is put in it, and what that then says is judged as any claim is (SoOf):
     by what was told, its qualities, its kind and all that kind does, whose it is and where it is. The ones it's so of are the answer, said
     by which, who and what, counted by how many, or there being any by is there and does the forest have.
       PROBLEM: only those met are known: which dogs are brown? answers of the dogs told of, and how many counts them */
  static uint32_t Hole() { static const uint32_t h = MkTag("?one"); return h; }
  //What t asks for in particular: which(PLURAL(dog)), who, how many(PLURAL(tree)), like(what)'s what; 0 if nothing
  static uint32_t AsksFor(uint32_t t) {
    if (!IsApp(t)) { return HasWh(t) ? t : 0; }
    if (HasWh(Head(t))) { return t; }
    for (int i = 1; i <= Arity(t); i++) { if (const uint32_t a = AsksFor(Arg(t, i))) { return a; } }
    return 0;
  }
  //Is id something met that can be told of by itself?
  bool IsMet(uint32_t id) const {
    const Entity& e = ents[id];
    return id >= FIRST_THING && !e.hidden && !e.aside && !e.as && !e.pron && !e.reference && e.Members().empty();
  }
  //Does one fit a noun as said, however many of it there are: dog, PLURAL(brown(dog))?
  bool FitsNoun(uint32_t id, uint32_t noun) const {
    const Desc d = Describe(Named1(noun));
    const Entity& e = ents[id];
    const uint32_t k = d.kind == CORE(people) ? CORE(person) : d.kind;  //people: persons
    if (k && e.name && !e.Kind()) { if (!tree.Is(CORE(person), k)) { return false; } }  //only a name: taken for someone
    else if (k && e.Kind() ? !tree.Is(e.Kind(), k) || DenyOf(id) : e.name || !e.head || Describe(e.head).base != d.base) { return false; }
    return std::ranges::all_of(d.traits, [&](uint32_t tr) { return HasTrait(e.Traits(), tr) || SoOf(Present(MkApp(W(CORE(being)), {Ref(id), tr}))); });
  }
  //Any of some kind, with what's said of it: a(brown(dog)), PLURAL(tree), 4(PLURAL(dog))
  static bool SomeNoun(uint32_t x) { return IsApp(x, 1) && (HeadIs(x, "PLURAL") || HasWh(Head(x)) || Definiteness(Head(x)) == 'i') && T(Describe(Named1(IsApp(x, 1) && HasWh(Head(x)) ? Arg(x, 1) : x)).base).k == TK::Sym; }
  //The ones met that noun fits (0: anyone)
  std::vector<uint32_t> OnesLike(uint32_t noun, bool living = false) const {
    std::vector<uint32_t> out;
    for (uint32_t id = FIRST_THING; id < ents.size(); id++) { if (IsMet(id) && (noun ? FitsNoun(id, noun) : !living || Animate(ents[id]))) { out.push_back(id); } }
    return out;
  }
  //Those in a group that's there too left out: the first pig, of the three pigs
  void EachOnce(std::vector<uint32_t>& ids) const { std::erase_if(ids, [&, all = ids](uint32_t id) { return ents[id].in && IsIn(ents[id].in, all); }); }
  /* What id was last told to be in, on or at (in(@6)), 0 if nothing says: where it was put or went (Spot), what it was done or did something in
     (a tree stood in the forest), or that there was one there. One that left isn't there */
  uint32_t PlaceNow(uint32_t id) const {
    uint32_t at = 0;
    const int l = LineOf(id);
    for (const Fact& f : facts) {
      if (f.generic || f.line != l || !f.sure.Believed() || Ahead(f.term) || !Mentions(f.term, id)) { continue; }
      bool neg = false;
      uint32_t c = Untensed(f.term, neg), pl = 0;
      if (IsApp(c, 1) && NodeOf(Head(c)) == CORE(existing) && IsApp(Arg(c, 1), 2) && RefId(Arg(Arg(c, 1), 1)) == id) {  //existing(in(@3, @4))
        pl = PlaceOf(MkApp(Head(Arg(c, 1)), {Arg(Arg(c, 1), 2)}));
      } else if (Puts(c, pl, neg) != id) {
        pl = 0;
        if (IsApp(c, 2) && IsPreposition(NodeOf(Head(c))) && IsClause(Arg(c, 1)) && Agent(Arg(c, 1)) == id) { pl = PlaceOf(MkApp(Head(c), {Arg(c, 2)})); }
        if (!pl && !neg && Leaves(c, id) > 0) { at = 0; }
      }
      if (!pl) { continue; }
      if (!neg) { at = pl; } else if (at && Arg(at, 1) == Arg(pl, 1)) { at = 0; }
    }
    return at || !ents[id].from ? at : PlaceNow(ents[id].from);  //one of the forest's trees (FOLDING)
  }
  //Is id in, on or at place, or in something that is?
  bool Within(uint32_t id, uint32_t place) const {
    for (int i = 0; id && i < PLACES_DEEP; i++) {
      const uint32_t at = PlaceNow(id);
      id = at ? RefId(Arg(at, 1)) : 0;
      if (id && id == place) { return true; }
    }
    return false;
  }
  //Who made or built id, as told; 0 if not known
  uint32_t Maker(uint32_t id) const {
    for (const Fact& f : facts) {
      bool n = false;
      const uint32_t c = f.generic || !f.sure.Believed() ? 0 : Untensed(f.term, n);
      if (!n && c && IsApp(c, 2) && RefId(Arg(c, 2)) == id && (NodeOf(Head(c)) == CORE(making) || NodeOf(Head(c)) == CORE(building_))) { return RefId(Arg(c, 1)); }
    }
    return 0;
  }
  //Who has id now: said with it (his dog), or the last told or worked out to have it (HOLDING); 0 if not known
  uint32_t OwnerNow(uint32_t id) const {
    uint32_t o = 0;
    for (const Fact& f : facts) {
      const uint32_t h = f.generic || !f.sure.Believed() ? 0 : Holding(f.term);
      if (h && NodeOf(Head(h)) == CORE(having) && RefId(Arg(h, 2)) && (RefId(Arg(h, 2)) == id || IsIn(id, ents[RefId(Arg(h, 2))].Members()))) { o = RefId(Arg(h, 1)); }  //a brown dog and a black dog: each
    }
    return o ? o : ents[id].Owner() ? ents[id].Owner() : ents[id].event ? DoerOf(ents[id].event) : 0;  //the wolf ate the pig: the wolf's meal
  }
  //Is what pos says one has what they had, and all of it they were told to have has gone to others?
  bool GaveAll(uint32_t pos) const {
    const uint32_t c = HeadIs(pos, "PRESENT") ? Holding(pos) : 0, a = c && NodeOf(Head(c)) == CORE(having) ? RefId(Arg(c, 1)) : 0;
    if (!a || !SomeNoun(Arg(c, 2))) { return false; }
    bool had = false;
    for (uint32_t id : OnesLike(Arg(c, 2))) {
      if (OwnerNow(id) == a && Strength(Present(MkApp(Head(c), {Ref(a), Ref(id)})), true) < MERGE_AT) { return false; }
      had |= OwnerNow(id) && OwnerNow(id) != a && std::ranges::any_of(facts, [&](const Fact& f) { const uint32_t h = f.generic ? 0 : Holding(f.term); return h && NodeOf(Head(h)) == CORE(having) && RefId(Arg(h, 1)) == a && RefId(Arg(h, 2)) == id; });
    }
    return had;
  }
  static constexpr int PLACES_DEEP = 5;  //the ball in the box in the kitchen in the house
  //Is pos, of ones, so? What's told or known of it (Strength), said more fully, or by whose it is and where it is
  bool SoOf(uint32_t pos) const {
    bool neg = false;
    const uint32_t c = Untensed(pos, neg);
    if (!neg && HeadIs(pos, "PRESENT") && IsApp(c, 2) && NodeOf(Head(c)) == CORE(being) && RefId(Arg(c, 1)) < ents.size() && PlaceNow(RefId(Arg(c, 1)))) {  //the ball was in the box, and taken to the garden: where it is now
      if (const uint32_t pl = PlaceOf(Arg(c, 2)); pl && RefId(Arg(pl, 1))) { return Within(RefId(Arg(c, 1)), RefId(Arg(pl, 1))); }
    }
    if (Strength(pos, false) >= MERGE_AT || SaidMore(pos)) { return true; }
    if (Strength(pos, true) >= MERGE_AT) { return false; }
    if (neg || Ahead(pos) || !IsApp(c, 2)) { return false; }
    if (OfSays(c)) { return true; }  //the house of straw is made of straw
    if (OfGroup(pos)) { return true; }  //both fights were long: the first was
    const uint32_t a = RefId(Arg(c, 1)), x = Arg(c, 2), b = RefId(x);
    if (!a || a >= ents.size()) { return false; }
    if (NodeOf(Head(c)) == CORE(being) && HeadIs(pos, "PRESENT") && T(x).k == TK::Sym && HasTrait(Qualities(a), x)) { return true; }
    if (NodeOf(Head(c)) == CORE(being)) { const uint32_t pl = PlaceOf(x); return pl && RefId(Arg(pl, 1)) && Within(a, RefId(Arg(pl, 1))); }  //the tree is in the forest
    if (NodeOf(Head(c)) != CORE(having) || !HeadIs(pos, "PRESENT")) { return false; }
    const auto its = [&](uint32_t id) { return id != a && (OwnerNow(id) == a || (!ents[a].name && !Living(ents[a].Kind()) && Within(id, a))) && Strength(Present(MkApp(Head(c), {Ref(a), Ref(id)})), true) < MERGE_AT; };
    if (b) { return b < ents.size() && its(b); }
    if (HasWh(x) || !SomeNoun(x)) { return false; }
    std::vector<uint32_t> ids = OnesLike(x);
    std::erase_if(ids, [&](uint32_t id) { return !its(id); });
    EachOnce(ids);
    return Enough(x, ids);  //I have a dog; the forest has trees
  }
  /* What x of y says of id, each y with which aspect of it that is (Speak.h WHAT'S WONDERED): a house of straw what it's made of, a box of
     straw what's in it, unless something else is known to be there. A noun of stuff before it is what it's made of: a stone house */
  std::vector<std::pair<uint32_t, uint32_t>> OfSaid(uint32_t id) const {
    std::vector<std::pair<uint32_t, uint32_t>> out;
    const Entity& e = ents[id];
    const uint32_t k = e.Kind();
    if (e.name) { return out; }
    std::vector<uint32_t> had;
    if (e.Owner()) { had.push_back(CORE(ownership)); }
    if (IsThing(k)) { for (uint32_t tr : e.Traits()) { if (!IsApp(tr) && NodeOf(tr) && IsStuff(NodeOf(tr))) { out.push_back({CORE(material), tr}); AddNew(had, (uint32_t)CORE(material)); } } }
    for (uint32_t tr : e.Traits()) {
      if (!IsApp(tr, 1)) { continue; }
      const uint32_t y = Arg(tr, 1);
      if (NodeOf(Head(tr)) == CORE(about)) { out.push_back({CORE(theme), y}); continue; }
      if (NodeOf(Head(tr)) != CORE(of)) { continue; }
      Speaker::OfY o = Speaker::AsOf(y);
      if (const uint32_t r = RefId(y)) { o = {ents[r].Kind() ? ents[r].Kind() : ents[r].name ? CORE(person) : 0, true, true, ents[r].plural}; }
      std::vector<uint32_t> known = had;
      if (const std::vector<uint32_t> in = ToldIn(id); !in.empty() && std::ranges::none_of(in, [&](uint32_t i) { return Kindred(i, y); })) { AddNew(known, (uint32_t)CORE(contents)); }  //there are apples in it: the box of wood is made of it
      if (const uint32_t a = Speaker::OfWhat(k, o, known)) { out.push_back({a, y}); AddNew(had, a); }
    }
    return out;
  }
  std::vector<uint32_t> OfSaid(uint32_t id, uint32_t aspect) const {
    std::vector<uint32_t> out;
    for (const auto& [a, y] : OfSaid(id)) { if (a == aspect) { out.push_back(y); } }
    return out;
  }
  std::vector<uint32_t> MadeOf(uint32_t id) const { return OfSaid(id, CORE(material)); }
  static bool IsThing(uint32_t k) { return !k || (!Living(k) && !tree.Outside(k, CORE(physical_thing))); }
  static bool IsStuff(uint32_t n) { return Speaker::IsStuff(n); }
  //What a word not known before the noun may say it's made of: my zorp house
  uint32_t MaybeMadeOf(uint32_t id) const {
    const Entity& e = ents[id];
    if (e.name || !IsThing(e.Kind())) { return 0; }
    for (uint32_t tr : e.Traits()) { if (!IsApp(tr) && NounBefore(tr) && !NodeOf(tr)) { return tr; } }
    return 0;
  }
  //Are x and y, nouns or ones met, the same sort: apples, the apples?
  bool Kindred(uint32_t x, uint32_t y) const {
    const auto kind = [&](uint32_t t) { return RefId(t) ? ents[RefId(t)].Kind() : NodeOf(BareNoun1(t)); };
    const auto word = [&](uint32_t t) { std::string w = Name(RefId(t) ? BareNoun1(ents[RefId(t)].head) : BareNoun1(t)); Unstar(w); return Lower(w); };
    if (x == y) { return true; }
    const uint32_t a = kind(x), b = kind(y);
    return a && b ? tree.Is(a, b) || tree.Is(b, a) : !a && !b && !word(x).empty() && word(x) == word(y);
  }
  //What was told to be in id: put or lying there, had in it, held by it, or what it's full of
  std::vector<uint32_t> ToldIn(uint32_t id) const {
    std::vector<uint32_t> out;
    std::vector<uint32_t> ids;
    for (uint32_t i = FIRST_THING; i < ents.size(); i++) { if (i != id && IsMet(i) && Within(i, id)) { ids.push_back(i); } }
    EachOnce(ids);
    for (uint32_t i : ids) { out.push_back(Ref(i)); }
    for (const Fact& f : facts) {
      bool n = false;
      const uint32_t c = f.generic || !f.sure.Believed() || Ahead(f.term) ? 0 : Untensed(f.term, n);
      uint32_t y = 0;
      if (!n && c && Holds(c, y) == id && y && !HasWh(y)) { AddNew(out, y); }
    }
    return out;
  }
  //Of clause c, saying y is in something: which, by its term's referent; 0 if it says no such thing
  uint32_t Holds(uint32_t c, uint32_t& y) const {
    if (!IsApp(c, 2)) { return 0; }
    if (NodeOf(Head(c)) == CORE(of) && IsApp(Arg(c, 1), 2) && NodeOf(Head(Arg(c, 1))) == CORE(being) && NodeOf(Arg(Arg(c, 1), 2)) == CORE(full)) {  //the box is full of apples
      y = Arg(c, 2);
      return RefId(Arg(Arg(c, 1), 1));
    }
    const uint32_t v = NodeOf(Head(c)), id = RefId(Arg(c, 1)), x = Arg(c, 2);
    if (!id || id >= ents.size() || !IsThing(ents[id].Kind()) || ents[id].name) { return 0; }
    y = x;
    const bool in = IsApp(x, 2) && NodeOf(Head(x)) == CORE(in_place);
    if (v == CORE(having) && in) { y = Arg(x, 1); return !RefId(Arg(x, 2)) || RefId(Arg(x, 2)) == id || Speaker::Serves(ents[id].Kind(), CORE(contents)) ? id : 0; }  //it has apples in it
    return v == CORE(containing) || v == CORE(holding) || (v == CORE(having) && Speaker::Serves(ents[id].Kind(), CORE(contents))) ? id : 0;
  }
  //As Holds, also what's asked with the thing in the place: what is in the box? is there wood in it?
  uint32_t HeldWhere(uint32_t c, uint32_t& y) const {
    if (const uint32_t id = Holds(c, y)) { return id; }
    uint32_t p = 0;
    if (const uint32_t th = ThereIs(c); th && IsApp(th, 2)) { y = Arg(th, 1); p = MkApp(Head(th), {Arg(th, 2)}); }
    else if (IsApp(c, 2) && NodeOf(Head(c)) == CORE(being)) { y = Arg(c, 1); p = Arg(c, 2); }
    if (!IsApp(p, 1) || NodeOf(Head(p)) != CORE(in_place)) { return 0; }
    const uint32_t id = RefId(Arg(p, 1));
    return id && id < ents.size() && !ents[id].name && IsThing(ents[id].Kind()) ? id : 0;
  }
  //What is in the box? What was told to be there, else what it was said to be a box of
  uint32_t InsideQ(uint32_t in) {
    asking = true;
    const uint32_t c = Untensed(Resolve(in));
    asking = false;
    uint32_t y = 0;
    const uint32_t id = HeldWhere(c, y);
    if (!id || !y) { return 0; }
    Wonders(id, CORE(contents));
    if (!IsWhat(y)) { return HasWh(y) || !OfSays(c) ? 0 : Probably(Said1(MkApp(Head(in), {c}))); }
    std::vector<uint32_t> of = ToldIn(id);
    const bool told = !of.empty();
    if (!told) { of = OfSaid(id, CORE(contents)); }
    if (of.empty()) { return 0; }
    const uint32_t a = Said1(of.size() == 1 ? of[0] : MkApp(W(CORE(and_)), of));
    return told ? a : Probably(a);
  }
  uint32_t Said1(uint32_t t) { std::vector<bool> said(ents.size(), true); return Speakable(t, said); }
  //Of clause c, saying or asking what something's about or a picture of: which, and y; 0 if it doesn't
  uint32_t Themed(uint32_t c, uint32_t& y) const {
    const uint32_t p = IsApp(c, 2) && NodeOf(Head(c)) == CORE(being) ? Arg(c, 2) : 0, id = p ? RefId(Arg(c, 1)) : 0;
    if (!IsApp(p, 1) || !id || id >= ents.size() || (NodeOf(Head(p)) != CORE(about) && NodeOf(Head(p)) != CORE(of))) { return 0; }
    if (!IsIn((uint32_t)CORE(theme), Speaker::Wondered(ents[id].Kind()))) { return 0; }
    y = Arg(p, 1);
    return id;
  }
  //What id is about: as it was called, or as it was told (John told a story about a wolf)
  std::vector<uint32_t> About(uint32_t id) const {
    std::vector<uint32_t> out = OfSaid(id, CORE(theme));
    for (const Fact& f : facts) {
      const uint32_t c = f.generic || !f.sure.Believed() ? 0 : MainVerb(f.term);
      for (int i = 1; c && i <= Arity(c); i++) { if (const uint32_t p = Arg(c, i); IsApp(p, 1) && NodeOf(Head(p)) == CORE(about) && Speaks1(c, Ref(id))) { AddNew(out, Arg(p, 1)); } }
    }
    return out;
  }
  //What is the story about? is it about a wolf?
  uint32_t ThemeQ(uint32_t in) {
    asking = true;
    const uint32_t c = Untensed(Resolve(in));
    asking = false;
    uint32_t y = 0;
    const uint32_t id = Themed(c, y);
    if (!id || (HasWh(y) && !IsWhat(y) && NodeOf(y) != CORE(who))) { return 0; }
    Wonders(id, CORE(theme));
    if (!HasWh(y)) { return OfSays(c) ? SayYes(Said1(MkApp(Head(in), {c}))) : 0; }
    const std::vector<uint32_t> of = About(id);
    if (of.empty()) {  //nobody said: whoever matters most in it (WHAT MATTERS)
      int l = 0;
      for (int i = 1; i < lines.size(); i++) { if (lines[i].story == id) { l = i; } }
      const uint32_t r = l ? MostMatters(l, true) : 0;
      return r ? Probably(r) : 0;
    }
    return Said1(of.size() == 1 ? of[0] : MkApp(W(CORE(and_)), of));
  }
  //Does how one was called say clause c: the box of wood, is wood in it? is the house of straw made of straw? is the story of the wolf about a wolf?
  bool OfSays(uint32_t c) const {
    uint32_t y = 0;
    if (const uint32_t id = RefId(SaidMade(c, y)); id && id < ents.size()) { return HasTrait(MadeOf(id), y); }
    const auto some = [&](const std::vector<uint32_t>& of) { return std::ranges::any_of(of, [&](uint32_t o) { return Kindred(o, y); }); };
    if (const uint32_t id = Themed(c, y)) { return some(About(id)); }
    const uint32_t id = HeldWhere(c, y);
    return id && y && !HasWh(y) && some(OfSaid(id, CORE(contents)));
  }
  //Of clause c, made of y: what, and y
  static uint32_t SaidMade(uint32_t c, uint32_t& y) {
    if (!IsApp(c, 2) || NodeOf(Head(c)) != CORE(of) || !IsApp(Arg(c, 1), 2) || Name(Arg(Arg(c, 1), 1)) != "_") { return 0; }
    const uint32_t v = NodeOf(Head(Arg(c, 1)));
    if (v != CORE(making) && v != CORE(building_)) { return 0; }
    y = Arg(c, 2);
    return Arg(Arg(c, 1), 2);
  }
  //What is the house made of? Straw, by how it was called
  uint32_t MadeQ(uint32_t in) {
    uint32_t y = 0;
    const uint32_t x = SaidMade(Untensed(in), y);
    if (!x || !IsWhat(y) || HasWh(x)) { return 0; }
    asking = true;
    const uint32_t id = RefId(Resolve(x));
    asking = false;
    Wonders(id, CORE(material));
    const std::vector<uint32_t> of = id ? MadeOf(id) : std::vector<uint32_t>{};
    if (of.empty()) { const uint32_t m = id ? MaybeMadeOf(id) : 0; return m ? Possibly(m) : 0; }  //my zorp house: a word not known may say anything of it
    return Probably(of.size() == 1 ? of[0] : MkApp(W(CORE(and_)), of));
  }
  /******************** THE SCENE ***********************/
  /* What's told is told of somewhere: the scene is where those spoken of are. It lasts till someone goes elsewhere (Mary went to the garden),
     the telling moves to another place or time (the next day, a year later), or the story or the talk ends; a room and the house it's in are one. In sight is who and what was
     spoken of in the scene, and what was told to be there, but for those who left it (docs: individuals in the tree, 5)
     PROBLEM: later with no amount said (later Mary sang) is taken as the same scene */
  struct Setting {
    int line = 0;
    uint32_t place = 0;          //0: nowhere said
    uint32_t time = 0;           //0: no time said
    std::set<uint32_t> here;     //spoken of in it
  };
  bool OnePlace(uint32_t a, uint32_t b) const { return a == b || Within(a, b) || Within(b, a); }
  bool OneAlive(uint32_t id) const { return id && id < ents.size() && (IsUs(id) || IsPerson(ents[id]) || IsAnimal(ents[id])); }  //known to be: a park, a word not known, may be a place
  //Where told clause c is set, 0 if it doesn't say: where it puts someone or something, or was done; went: they went there
  uint32_t SetAt(uint32_t c, bool& went) const {
    uint32_t pl = 0;
    bool neg = false;
    if (const uint32_t id = Puts(c, pl, neg)) {
      const uint32_t p = pl ? RefId(Arg(pl, 1)) : 0, core = VerbClause(c), by = core ? Agent(core) : 0;
      went = Animate(id) && Went(c, id);
      if (neg || !p || OneAlive(p) || Speaker::Serves(ents[p].Kind(), CORE(contents))) { return 0; }  //in the box: no scene
      return by && by != id && !Animate(id) ? 0 : p;  //she threw the ball into the river: she's where she was
    }
    std::vector<uint32_t> at;
    const uint32_t core = VerbClause(Peeled(c, at));
    went = core && NodeOf(Head(core)) && tree.Is(NodeOf(Head(core)), CORE(moving));  //walked through, ran to
    for (uint32_t p : at) { if (const uint32_t q = PlaceOf(p); q && RefId(Arg(q, 1)) && !OneAlive(RefId(Arg(q, 1)))) { return RefId(Arg(q, 1)); } }  //the tree fell on John: no place
    return 0;
  }
  static constexpr double SCENE_SPAN = 3 * 3600;  //seconds: what's told of a time this long, or after it, is another scene; a minute later isn't
  //The time told clause c is set at, 0 if it says none or a short one: the(next(day)), a(year) of a year later
  uint32_t TimeAt(uint32_t c) const {
    std::vector<uint32_t> at;
    c = Peeled(c, at);
    if (IsApp(c, 2) && IsClause(Arg(c, 1)) && NodeOf(Head(c)) && tree.PropOf(NodeOf(Head(c)), "gap")) { at.push_back(MkApp(Head(c), {Arg(c, 2)})); }  //a year later
    for (uint32_t p : at) {
      const uint32_t y = Arg(p, 1), k = SaidKind(y);
      if (tree.Flag(NodeOf(Head(p)), "duration") || !(SaysWhen(p) || (k && tree.Is(k, CORE(time_thing))))) { continue; }  //for an hour: how long
      const Prop* s = k ? tree.PropOf(k, "span") : nullptr;
      if (!s || !s->range || s->typ >= SCENE_SPAN) { return y; }
    }
    return 0;
  }
  //Said again, does time y mean the same time (that night, the winter), not one more (the next day, one day, a year later)?
  bool TimeAgain(uint32_t y) const {
    if (!IsApp(y, 1)) { return true; }  //winter, Monday
    const uint32_t in = Arg(y, 1);
    return (NodeOf(Head(y)) == CORE(the) || lex.InRole("pointing", Lower(std::string(Name(Head(y)))))) && !(IsApp(in, 1) && tree.Flag(NodeOf(Head(in)), "picks"));
  }
  static constexpr int NO_SCENE = -1;
  //The scenes told of, in order; of: which each fact is in (NO_SCENE: of kinds, looked up, denied)
  std::vector<Setting> Scenes(std::vector<int>* of = nullptr) const {
    std::vector<Setting> out;
    if (of) { of->assign(facts.size(), NO_SCENE); }
    for (int i = 0; i < facts.size(); i++) {
      const Fact& f = facts[i];
      if (!Counts(f)) { continue; }
      bool neg = false, went = false;
      const uint32_t place = Ahead(f.term) ? 0 : SetAt(Untensed(f.term, neg), went), time = Ahead(f.term) ? 0 : TimeAt(Untensed(f.term, neg));
      const Setting* now = out.empty() ? nullptr : &out.back();
      if (!now || now->line != f.line || i == since || (time && (time != now->time || !TimeAgain(time))) || (place && !neg && (now->place ? !OnePlace(place, now->place) : went))) { out.push_back({f.line, neg ? 0 : place, time}); }
      else if (place && !neg && !now->place) { out.back().place = place; }
      ForRefs(f.term, [&](uint32_t id) { out.back().here.insert(id); });
      if (of) { (*of)[i] = (int)out.size() - 1; }
    }
    return out;
  }
  //Was f told, and of someone or something in particular, by someone who isn't a reference work?
  bool Counts(const Fact& f) const {
    return f.Heard() && !f.generic && !f.implied && (f.sure.Believed() || f.sure.Doubted()) && !std::ranges::all_of(f.just, [&](const Just& j) { return ents[j.source].reference; });
  }
  //Who and what is in sight, those spoken of first
  std::vector<uint32_t> InSight() const {
    std::vector<uint32_t> out;
    const std::vector<Setting> all = Scenes();
    if (all.empty()) { return out; }
    const Setting& s = all.back();
    std::set<uint32_t> left;  //went away, and not back
    std::vector<int> of;
    Scenes(&of);
    for (int i = 0; i < facts.size(); i++) {
      bool neg = false;
      const uint32_t c = of[i] == (int)all.size() - 1 ? Untensed(facts[i].term, neg) : 0;
      if (!c || neg || !facts[i].sure.Believed() || Ahead(facts[i].term)) { continue; }
      const uint32_t core = VerbClause(c), doer = core ? Agent(core) : 0;
      for (uint32_t id : s.here) {
        if (const int l = Leaves(c, id)) { if (l > 0) { left.insert(id); } else { left.erase(id); } }
        else if (id == doer) { left.erase(id); }  //flew away, and then saw three swans: the telling went with him
      }
    }
    for (uint32_t id : s.here) { if (IsMet(id) && !left.contains(id)) { out.push_back(id); } }
    for (uint32_t id = FIRST_THING; s.place && id < ents.size(); id++) { if (IsMet(id) && LineOf(id) == s.line && !left.contains(id) && Within(id, s.place)) { AddNew(out, id); } }
    return out;
  }

  /******************** WHAT MATTERS ***********************/
  /* How much everyone, everything and every event met matters, worked out when asked and never kept: what happened first, then who and what
     took part in it, then what belongs to those (docs: individuals in the tree, 4). What adds up:
       told of      TOLD_W         why mention a tree? Out of sight with nothing come of it, FADED_W
       used         USED_W         for each thing that happened later that it's in
       felt         what it took part in was felt, or changed what could happen (EMOTIONS, OUTCOMES), or something came of it: as strongly as that was,
                    half if it was only there (the house it happened in)
       dealings     DEAL_W         for each thing between it and this mind or whoever it talks to: helped, hurt, taught, promised (benefits, harm, dealing)
       met again    AGAIN_W        for each other scene it's in
       wanted       WANTED_W       it's in a goal still open
       unlike       UNLIKE_W       it differs from the others of its kind: the one ugly duckling
       named        NAMED_W        someone thought it worth naming, no more than that
       belongs      BELONGS_W      of its owner's: Rex's bone
       told so      TOLD_SO_W      John is important
     Forgetting goes by it: what was felt by those who matter lasts longer (Fade), those it had dealings with aren't folded (FOLDING) */
  static constexpr double TOLD_W = 1, FADED_W = 0.3, USED_W = 0.25, CAME_W = 0.5, DEAL_W = 2, AGAIN_W = 0.5, WANTED_W = 1, UNLIKE_W = 0.5, NAMED_W = 0.2, BELONGS_W = 0.2, TOLD_SO_W = 2;
  static constexpr int USED_MOST = 8, AGAIN_MOST = 4;  //more of the same says little more
  static constexpr double MATTERS_AT = 3;  //what matters, asked outright
  struct Matter {
    double is = 0;
    std::vector<std::pair<std::string, double>> why;
    void Add(const std::string& w, double v) { if (v) { why.push_back({w, v}); is += v; } }
  };
  //How strongly what fact f tells is felt, or moved things
  double Moved(const Fact& f) const {
    const bool came = std::ranges::any_of(causes, [&](const auto& c) { return c.first == f.term || IsIn(f.term, c.second); });
    return EMOTION_W * Intensity(f) + SHIFT_W * std::min(1.0f, f.shift) + (came ? CAME_W : 0);
  }
  bool IsUs(uint32_t id) const { return id == SELF || id == SPEAKER || id == listener; }
  //Is what f tells something between this mind, or whoever it talks to, and someone else: John helped me?
  bool Dealing(const Fact& f) const {
    bool neg = false, near = false;
    const uint32_t c = VerbClause(Told(f, neg, near)), v = c ? NodeOf(Head(c)) : 0;
    bool us = false, other = false, subj = false;
    if (neg || near || !v || Ahead(f.term) || !f.sure.Believed()) { return false; }
    ForRefs(c, [&](uint32_t id) { (IsUs(id) ? us : other) |= IsUs(id) || Animate(id); });
    return us && other && (tree.Flag(v, "benefits") || tree.Flag(v, "dealing") || Harms(Head(c), subj));
  }
  //Is id unlike the others of its kind, or its kind: a different value of a quality two or more of them have?
  bool Unlike(uint32_t id) const {
    const uint32_t k = ents[id].Kind();
    if (!k || ents[id].plural) { return false; }
    std::vector<uint32_t> others;
    for (uint32_t o = FIRST_THING; o < ents.size(); o++) { if (o != id && IsMet(o) && !ents[o].plural && ents[o].Kind() == k) { others.push_back(o); } }
    const auto differs = [](uint32_t a, uint32_t b) { return a && b && a != b && tree.nodes[a].parent == tree.nodes[b].parent && !SameWay(a, b); };
    for (uint32_t q : Qualities(id)) {
      const uint32_t n = NodeOf(q);
      int apart = 0, same = 0;
      for (uint32_t o : others) { for (uint32_t oq : Qualities(o)) { apart += differs(n, NodeOf(oq)); same += SameWay(n, NodeOf(oq)); } }
      if (apart > 1 && !same) { return true; }
      for (uint32_t u = k; u; u = tree.nodes[u].parent) { if (std::ranges::any_of(tree.nodes[u].also, [&](const Link& l) { return l.IsKind() && l.share.lo >= TypeTree::DEFAULT_LO && differs(n, l.parent); })) { return true; } }
    }
    return false;
  }
  //Whom and what fact f is of: does, or has done to it (whole), or is only there; a group's are its members
  std::map<uint32_t, double> PartIn(const Fact& f) const {
    std::map<uint32_t, double> out;
    const std::function<void(uint32_t, double)> add = [&](uint32_t id, double w) {
      if (id >= ents.size()) { return; }
      out[id] = std::max(out[id], w);
      for (uint32_t m : ents[id].Members()) { add(m, w); }
    };
    const uint32_t c = VerbClause(Untensed(f.term));
    ForRefs(f.term, [&](uint32_t id) { add(id, 0.5); });
    for (int i = 1; c && i <= Arity(c); i++) { if (const uint32_t id = RefId(Arg(c, i))) { add(id, 1); } }
    return out;
  }
  //How much each referent matters, by its number
  std::vector<Matter> Matters() const {
    std::vector<Matter> out(ents.size());
    std::vector<double> felt(ents.size(), 0);
    std::vector<int> used(ents.size(), 0), dealt(ents.size(), 0), so(ents.size(), 0);
    std::vector<std::set<int>> in(ents.size());
    std::vector<int> scene;
    Scenes(&scene);
    for (int i = 0; i < facts.size(); i++) {
      const Fact& f = facts[i];
      if (!Counts(f)) { continue; }
      const double moved = Moved(f);
      const bool deal = Dealing(f);
      for (const auto& [id, part] : PartIn(f)) {
        felt[id] += part * moved;
        used[id] += f.event && !in[id].empty();
        dealt[id] += deal && !IsUs(id) && Animate(id);
        in[id].insert(scene[i]);
      }
      bool neg = false;
      if (const uint32_t c = Untensed(f.term, neg); IsApp(c, 2) && NodeOf(Head(c)) == CORE(being) && NodeOf(Arg(c, 2)) == CORE(important) && RefId(Arg(c, 1))) { so[RefId(Arg(c, 1))] += neg || f.sure.Doubted() ? -1 : 1; }
    }
    std::set<uint32_t> wanted;
    for (const Goal& g : Goals()) { if (g.status == 'o') { ForRefs(g.aim, [&](uint32_t id) { wanted.insert(id); }); } }
    const std::vector<uint32_t> sight = InSight();
    for (uint32_t id = FIRST_THING; id < ents.size(); id++) {
      Matter& m = out[id];
      if (!IsMet(id)) { continue; }
      m.Add("told of", IsIn(id, sight) || used[id] || ents[id].bond ? TOLD_W : FADED_W);
      m.Add("used", USED_W * std::min(used[id], USED_MOST));
      m.Add("felt", felt[id]);
      m.Add("dealings", DEAL_W * (dealt[id] + ents[id].bond));  //bond: those whose details are gone
      m.Add("met again", in[id].empty() ? 0 : AGAIN_W * std::min((int)in[id].size() - 1, AGAIN_MOST));
      m.Add("wanted", wanted.contains(id) ? WANTED_W : 0);
      m.Add("unlike", Unlike(id) ? UNLIKE_W : 0);
      m.Add("named", ents[id].name ? NAMED_W : 0);
      m.Add("told so", TOLD_SO_W * so[id]);
    }
    const std::vector<Matter> own = out;
    for (uint32_t id = FIRST_THING; id < ents.size(); id++) {  //what belongs to those
      const uint32_t o = IsMet(id) ? ents[id].Owner() : 0;
      if (o && o < ents.size() && o != id) { out[id].Add("belongs", BELONGS_W * (IsUs(o) ? MATTERS_AT : own[o].is)); }
    }
    return out;
  }
  //How much event e matters: as felt, by what came of it, and whether it was between us
  Matter EventMatters(uint32_t e) const {
    Matter m;
    m.Add("told of", TOLD_W);
    for (const Fact& f : facts) { if (f.event == e && Counts(f)) { m.Add("felt", Moved(f)); m.Add("dealings", Dealing(f) ? DEAL_W : 0); break; } }
    if (const uint32_t id = events[e].meant) { for (const Fact& f : facts) { if (Counts(f) && Mentions(f.term, id)) { m.Add("used", USED_W); } } }
    return m;
  }
  //Who and what was met, what matters most first; on one timeline if it's given
  std::vector<uint32_t> ByMatter(const std::vector<Matter>& ms, int line = -1) const {
    std::vector<uint32_t> out;
    for (uint32_t id = FIRST_THING; id < ents.size(); id++) { if (IsMet(id) && (line < 0 || LineOf(id) == line)) { out.push_back(id); } }
    std::ranges::stable_sort(out, [&](uint32_t a, uint32_t b) { return ms[a].is > ms[b].is; });
    return out;
  }
  //Who (living) or what matters most on a timeline, as said; 0 if nothing stands out
  uint32_t MostMatters(int line, bool who, bool any = false) {
    const std::vector<Matter> ms = Matters();
    std::vector<uint32_t> ids = ByMatter(ms, line);
    if (!any) { std::erase_if(ids, [&](uint32_t id) { return Animate(id) != who; }); }
    return ids.empty() || (ids.size() > 1 && ms[ids[0]].is - ms[ids[1]].is < 1e-6) ? 0 : Said1(Ref(ids[0]));
  }
  //Who was the most important? who matters most? does Tom matter? was the ring important?
  uint32_t MattersQ(uint32_t t) {
    const uint32_t in = HeadIs(t, "QUESTION") && Arity(t) == 1 ? Arg(t, 1) : 0;
    std::vector<uint32_t> at;
    uint32_t c = in ? Peeled(Untensed(in), at) : 0;
    const bool mosts = IsApp(c, 1) && NodeOf(Head(c)) == CORE(most_);  //who matters most?
    if (mosts) { c = Untensed(Arg(c, 1)); }
    if (!c || !IsApp(c)) { return 0; }
    const uint32_t v = NodeOf(Head(c));
    const auto most = [&](uint32_t x) { while (IsApp(x, 1) && NodeOf(Head(x)) == CORE(the)) { x = Arg(x, 1); } return HeadIs(x, "SUPERLATIVE") && NodeOf(Arg(x, 1)) == CORE(important); };
    const auto asks = [&](uint32_t x) { return NodeOf(x) == CORE(who) || IsWhat(x); };
    uint32_t wh = 0;
    if (v == CORE(being) && Arity(c) == 2) { wh = asks(Arg(c, 1)) && most(Arg(c, 2)) ? Arg(c, 1) : asks(Arg(c, 2)) && most(Arg(c, 1)) ? Arg(c, 2) : 0; }
    else if (v == CORE(mattering) && mosts && asks(Arg(c, 1))) { wh = Arg(c, 1); }  //who matters most?
    int l = line;
    if (wh && !l && !at.empty()) { for (int i = (int)lines.size() - 1; i > 0 && !l; i--) { l = lines[i].real ? 0 : i; } }  //in the story, once it's over
    if (wh) { const uint32_t r = MostMatters(l, NodeOf(wh) == CORE(who)); return r ? Probably(r) : 0; }
    const bool matters = v == CORE(mattering) && Arity(c) == 1 && !mosts;
    if (!at.empty() || (!matters && !(v == CORE(being) && Arity(c) == 2 && NodeOf(Arg(c, 2)) == CORE(important)))) { return 0; }
    asking = true;
    const uint32_t id = RefId(Resolve(Arg(c, 1)));
    asking = false;
    if (id < FIRST_THING || id >= ents.size() || !IsMet(id)) { return 0; }
    const uint32_t say = matters ? MkApp(Head(c), {Ref(id)}) : MkApp(Head(c), {Ref(id), Arg(c, 2)});
    return Said1(MkApp(Head(in), {MkApp(W(CORE(probably)), {Matters()[id].is >= MATTERS_AT ? say : MkApp(W(CORE(not_)), {say})})}));
  }

  /******************** WHAT'S ASKED OF A KIND ***********************/
  /* What people ask of things of a kind, and tell of them, is what's wondered of that kind (Speak.h WHAT'S WONDERED): what is in the box? what is
     the house made of? whose dog is this? Each one asked about counts once for an aspect, however often it's asked. Whose something is counts only
     when asked: having is how things are brought in (John has a box). Kept with what it has learned (EXPERIENCE) */
  std::map<std::pair<uint32_t, uint32_t>, int> wonderings;   //(kind, aspect): of how many
  std::set<std::pair<uint32_t, uint32_t>> wonderedOf;        //(referent, aspect) counted
  void Wonders(uint32_t id, uint32_t aspect) {
    if (id < FIRST_THING || id >= ents.size() || !ents[id].Kind() || speaker == SELF || ents[speaker].reference || !wonderedOf.insert({id, aspect}).second) { return; }
    wonderings[{ents[id].Kind(), aspect}]++;
  }
  //Of how many of kind k, or of a kind under or over it, aspect a was asked or told
  int HeardWondered(uint32_t k, uint32_t a) const {
    int n = 0;
    for (const auto& [ka, times] : wonderings) { if (ka.second == a && (tree.Is(ka.first, k) || tree.Is(k, ka.first))) { n += times; } }
    return n;
  }
  //What told clause c says of something that's wondered of its kind
  void WondersTold(uint32_t c) {
    uint32_t y = 0;
    c = Untensed(c);
    if (const uint32_t id = Holds(c, y)) { Wonders(id, CORE(contents)); }
    else if (const uint32_t m = RefId(SaidMade(c, y))) { Wonders(m, CORE(material)); }
    else if (const uint32_t th = Themed(c, y)) { Wonders(th, CORE(theme)); }
  }
  //How many ones there are in all, 0 if it wasn't said of some (there were trees)
  int CountAll(const std::vector<uint32_t>& ids) const {
    int n = 0;
    for (uint32_t id : ids) { const Entity& e = ents[id]; if (e.plural && !e.count) { return 0; } n += e.plural ? e.count : 1; }
    return n;
  }
  //Are ids as many as noun asks for: any for dogs, four(dogs)? Some of no said number may be
  bool Enough(uint32_t noun, const std::vector<uint32_t>& ids) const {
    const int n = CountOf(IsApp(noun, 1) ? Head(noun) : noun), all = CountAll(ids);
    return !ids.empty() && (!n || (all && all >= n));
  }
  //two(PLURAL(tree)), as an answer; 0 if how many isn't known
  uint32_t SayCount(const std::vector<uint32_t>& ids, uint32_t noun) const {
    const int n = CountAll(ids);
    noun = Named1(noun);
    if (NodeOf(noun) == CORE(people)) { return !n ? 0 : n == 1 ? MkApp(MkTag("1"), {W(CORE(person))}) : MkApp(MkTag(std::to_string(n)), {noun}); }  //two people, one person
    return !n ? 0 : MkApp(MkTag(std::to_string(n)), {n == 1 ? noun : MkApp(MkTag("PLURAL"), {noun})});
  }
  uint32_t SayOnes(const std::vector<uint32_t>& ids) {
    std::vector<bool> said(ents.size(), true);
    std::vector<uint32_t> out;
    for (uint32_t id : ids) { out.push_back(Speakable(Ref(id), said)); }
    return out.size() == 1 ? out[0] : MkApp(W(CORE(and_)), out);
  }
  //What a question asks of those met; 0 if it doesn't, or it's so of none
  uint32_t OfOnes(uint32_t t) {
    const uint32_t in = HeadIs(t, "QUESTION") && Arity(t) == 1 ? Arg(t, 1) : 0;
    if (!in) { return 0; }
    if (const uint32_t a = OnesThere(in)) { return a; }
    if (const uint32_t a = WhatLike(in)) { return a; }
    if (const uint32_t a = MadeQ(in)) { return a; }
    if (const uint32_t a = ThemeQ(in)) { return a; }
    if (const uint32_t a = InsideQ(in)) { return a; }
    const uint32_t wh = AsksFor(in);
    if (!wh || (IsApp(wh) && Arity(wh) != 1)) { return 0; }
    const uint32_t how = IsApp(wh) ? HeadNode(wh) : NodeOf(wh), noun = IsApp(wh) ? Arg(wh, 1) : 0;
    const bool whose = how == CORE(whose), many = how == CORE(how_many);
    if (!whose && !many && how != CORE(which) && how != CORE(who) && how != CORE(what)) { return 0; }
    asking = true;
    const uint32_t claim = Resolve(Swapped(in, wh, Hole()));
    asking = false;
    if (NodeOf(Head(Untensed(claim))) == CORE(being) && Arg(Untensed(claim), 2) == Hole()) { return 0; }  //who is John? what he is (WhatOne)
    std::vector<uint32_t> found = OnesLike(noun, how == CORE(who));
    std::erase_if(found, [&](uint32_t id) { return Speaks1(claim, Ref(id)) || !SoOf(Swapped(claim, Hole(), Ref(id))); });
    EachOnce(found);
    if (whose) { for (uint32_t id : found) { Wonders(id, CORE(ownership)); } }
    if (how == CORE(who) && SoOf(Swapped(claim, Hole(), Ref(speaker)))) { found.insert(found.begin(), speaker); }  //who has a dog? You
    if (whose) {
      std::vector<uint32_t> of;
      for (uint32_t id : found) { if (const uint32_t o = OwnerOf1(id)) { AddNew(of, o); } }
      return of.empty() ? 0 : MkApp(MkTag("POSSESSIVE"), {SayOnes(of), Named1(noun)});
    }
    if (found.empty()) { return 0; }
    return many ? SayCount(found, noun) : SayOnes(found);
  }
  static uint32_t Untensed(uint32_t t) { bool neg = false; return Untensed(t, neg); }
  //What a clause says there is: a(brown(dog)), in(PLURAL(tree), the(forest)); 0 if it isn't one. However it was read: existing(x),
  //being(there, x) as asked, there(being(x, _)) with x asked for
  static uint32_t ThereIs(uint32_t in) {
    const auto there = [](uint32_t h) {
      std::string w = T(h).k != TK::Sym ? "" : T(h).s ? tree.Spell(T(h).s) : Name(h);
      Unstar(w);
      return !w.empty() && lex.InRole("existential", Lower(w));
    };
    bool front = false;
    uint32_t c = in;
    for (; IsApp(c, 1) && (HeadIs(c, "PRESENT") || HeadIs(c, "PAST") || there(Head(c))); c = Arg(c, 1)) { front |= there(Head(c)); }  //the tense outside or in
    if (IsApp(c, 1) && NodeOf(Head(c)) == CORE(existing)) { return Arg(c, 1); }
    if (!IsApp(c, 2) || NodeOf(Head(c)) != CORE(being)) { return 0; }
    if (there(Arg(c, 1))) { return Arg(c, 2); }
    if (!front) { return 0; }
    const uint32_t pl = Arg(c, 2);
    return IsApp(pl, 1) && IsPreposition(NodeOf(Head(pl))) ? MkApp(Head(pl), {Arg(c, 1), Arg(pl, 1)}) : Name(pl) == "_" ? Arg(c, 1) : 0;
  }
  //Was it told that there is such a one, no one in particular: there is a brown dog?
  bool SaidThere(uint32_t noun) const {
    const Desc d = Describe(Named1(noun));
    return std::ranges::any_of(facts, [&](const Fact& f) {
      const uint32_t x = f.generic && f.sure.Believed() && HeadIs(f.term, "PRESENT") ? ThereIs(f.term) : 0;
      if (!x || !SomeNoun(x) || !EnoughOf(noun, x)) { return false; }
      const Desc h = Describe(Named1(x));
      return h.kind && d.kind && tree.Is(h.kind, d.kind) && std::ranges::all_of(d.traits, [&](uint32_t tr) { return HasTrait(h.traits, tr); });
    });
  }
  //Is there a brown dog? are there trees in the forest? how many are there?
  uint32_t OnesThere(uint32_t in) {
    const uint32_t x = ThereIs(in);
    if (!x) { return 0; }
    const uint32_t pl = IsApp(x, 2) ? PlaceOf(MkApp(Head(x), {Arg(x, 2)})) : 0, noun = pl ? Arg(x, 1) : x;
    if (!SomeNoun(noun) || (IsApp(x, 2) && !pl)) { return 0; }
    asking = true;
    const uint32_t at = pl ? RefId(Resolve(Arg(pl, 1))) : 0;
    asking = false;
    if (pl && !at) { return 0; }
    const bool many = HasWh(noun);
    std::vector<uint32_t> found = OnesLike(many ? Arg(noun, 1) : noun);
    std::erase_if(found, [&](uint32_t id) { return at && !Within(id, at); });
    EachOnce(found);
    if (!Enough(many ? Arg(noun, 1) : noun, found) && (many || at || !SaidThere(noun))) { return 0; }
    if (!many) {
      std::vector<bool> said(ents.size(), true);
      const uint32_t is = Present(MkApp(W(CORE(existing)), {at ? MkApp(Head(x), {noun, Ref(at)}) : noun}));
      return SayYes(Speakable(is, said));
    }
    const uint32_t many1 = SayCount(found, Arg(noun, 1));
    return !many1 || at ? many1 : MkApp(W(CORE(of)), {Present(MkApp(W(CORE(knowing)), {SelfWord()})), many1});  //there may be others: I know of two dogs
  }
  uint32_t SelfWord() { std::vector<bool> said(ents.size(), true); return Speakable(Ref(SELF), said); }
  //What place t asks who or what is in now, if something met was told to be there: what is in the box?
  uint32_t PlaceAsked(uint32_t t) {
    const uint32_t in = HeadIs(t, "QUESTION") && Arity(t) == 1 ? Arg(t, 1) : 0, c = in && HeadIs(in, "PRESENT") ? Untensed(in) : 0;
    const uint32_t pl = c && IsApp(c, 2) && NodeOf(Head(c)) == CORE(being) && HasWh(Arg(c, 1)) && !HasWh(Arg(c, 2)) ? PlaceOf(Arg(c, 2)) : 0;
    if (!pl) { return 0; }
    asking = true;
    const uint32_t at = RefId(Resolve(Arg(pl, 1)));
    asking = false;
    return at && std::ranges::any_of(facts, [&](const Fact& f) { return !f.generic && f.Heard() && Mentions(f.term, at); }) ? at : 0;
  }
  //What is Rex like? What was said of him
  uint32_t WhatLike(uint32_t in) {
    const uint32_t c = Untensed(in);
    const Likeness l = Alike(c);
    if (!l.x || l.looks || !IsWhat(l.y)) { return 0; }
    asking = true;
    const uint32_t id = RefId(Resolve(l.x));
    asking = false;
    std::vector<uint32_t> qs = id ? Qualities(id) : std::vector<uint32_t>{};
    if (qs.empty()) { return 0; }
    std::vector<bool> said(ents.size(), true);
    return Speakable(MkApp(Head(in), {MkApp(W(CORE(being)), {Ref(id), qs.size() == 1 ? qs[0] : MkApp(W(CORE(and_)), qs)})}), said);
  }
  //What one is like, as told: brown, big. Not how it felt for a while, nor what it's of
  std::vector<uint32_t> Qualities(uint32_t id) const {
    std::vector<uint32_t> out;
    const auto add = [&](uint32_t tr) { if (const uint32_t n = IsApp(tr) ? 0 : NodeOf(tr); n && IsAdjective(n) && !Denying(n) && !tree.Is(n, CORE(mood))) { AddNew(out, tr); } };
    for (uint32_t tr : ents[id].Traits()) { add(tr); }
    for (const Fact& f : facts) {  //Rex is a big brown dog
      const uint32_t c = !f.generic && f.sure.Believed() && HeadIs(f.term, "PRESENT") ? Arg(f.term, 1) : 0, x = IsApp(c, 2) && NodeOf(Head(c)) == CORE(being) && RefId(Arg(c, 1)) == id ? Arg(c, 2) : 0;
      if (!IsApp(x, 1) || Definiteness(Head(x)) != 'i') { continue; }
      for (uint32_t tr : Describe(Arg(x, 1)).traits) { if (std::ranges::none_of(out, [&](uint32_t o) { return Clashes(o, tr); })) { add(tr); } }
    }
    return out;
  }
  //Does t ask of kinds, if only of one no one's said anything of (where do wugs sleep?)?
  bool AsksKinds(uint32_t t) const {
    uint32_t where = 0;
    const uint32_t c = AskedOf(t, where);
    uint32_t who = c ? AskedWho(c) : 0;
    if (who && HasWh(who) && Arity(c) == 2) { who = Arg(c, 2); }
    return who && ((OfAKind(who) && OnlyMet(who)) || !KindsAsked(t).empty());
  }
  /* The kinds t asks of, whoever it's said of first: what reading about them might answer. Of one in particular, its kind, but not what
     it is or has, which is its own (where is my dog?), nor a person's */
  std::vector<uint32_t> KindsAsked(uint32_t t) const {
    uint32_t where = 0;
    const uint32_t c = AskedOf(t, where), who = c ? AskedWho(c) : 0;
    std::vector<uint32_t> out;
    if (!who) { return out; }
    const auto add = [&](uint32_t n) { if (n && IsNoun(n) && !IsPronoun(n) && !tree.IsBase(n) && !Unnamed(n) && !tree.Is(n, CORE(time_thing))) { AddNew(out, n); } };
    if (!HasWh(who) && !OfAKind(who) && !MassSaid(Present(c))) {  //one in particular
      const uint32_t k = KindMeant(who), v = MainVerb(c) ? HeadNode(MainVerb(c)) : 0;
      if (k && !tree.Is(k, CORE(person)) && v != CORE(being) && v != CORE(having)) { add(k); }
      return out;
    }
    const auto look = [&](auto&& me, uint32_t x) -> void {
      if (T(x).k == TK::Sym) { if (!HasWh(x)) { add(NodeOf(x)); } return; }
      if (!IsApp(x) || HasWh(Head(x))) { return; }  //what color: no color's asked of
      for (int i = 1; i <= Arity(x); i++) { me(me, Arg(x, i)); }
    };
    look(look, who);
    look(look, c);
    return out;
  }
  uint32_t AnswerWhom(const Statement& st, uint32_t k) {
    std::vector<uint32_t> os;
    bool own = true;
    for (const SlotEntry& sl : tree.SlotEntries(k, CORE(behavior))) {
      if (!sl.sure.Believed() || sl.share.None() || !IsApp(sl.val) || Arity(sl.val) != 2 || NodeOf(Head(sl.val)) != NodeOf(Head(st.val))) { continue; }
      AddNew(os, Arg(sl.val, 2));
      own &= sl.from == k || sl.share.All();
    }
    if (os.empty()) { return DontKnow(); }
    const uint32_t w = NodeWord(k);
    const uint32_t r = SharedDoes(MkApp(Head(st.val), {Arg(st.val, 1), os.size() == 1 ? os[0] : MkApp(W(CORE(and_)), os)}), w, ALL);
    return own ? r : Probably(r);
  }
  uint32_t AnswerValue(uint32_t c, const Statement& st, uint32_t k) {
    const SlotEntry* sl = ValueOf(k, st.key, st.val);
    if ((!sl || !sl->sure.Believed()) && st.key == CORE(quality)) {  //is a dog big? against what it is (an animal), measured
      Prop r, base;
      uint32_t a = NodeOf(st.val);
      std::string key = ScaleOf(a);
      if (!key.empty() && Measure(k, key, r) && Measure(tree.nodes[k].parent, key, base)) {
        if (int m = Judge(r, base, a); m >= 0) { return m ? Yes(c) : No(Negated(c)); }
      }
    }
    if ((!sl || !sl->sure.Believed()) && Mechanism(st.val).first) {  //does C use indentation? No, C uses brackets
      for (uint32_t v : Believed(k, st.key)) { return No(MkApp(Head(c), {Arg(c, 1), v})); }
      return DontKnow();
    }
    if (!sl || !sl->sure.Believed()) {  //a finch is probably a songbird, and songbirds fly: probably (ABSTRACTION)
      for (auto [u, r] : LikelyKinds(k)) {
        if (const SlotEntry* ul = ValueOf(u, st.key, st.val); ul && ul->sure.Believed() && ul->share.All()) { return Hedged(r, Present(c)); }
      }
    }
    if (!sl || !sl->sure.Believed()) {  //does a wolf eat pigs? a wolf eats animals (carnivores do): probably
      for (const SlotEntry& se : tree.SlotEntries(k, st.key)) {
        if (se.sure.Believed() && !se.share.None() && se.val != st.val && Serves(se.val, st.val)) { return Probably(Present(c)); }
      }
      return Concluded(Present(c));
    }
    if (sl->share.All()) { return Yes(c); }
    if (sl->share.None()) { return No(Negated(c)); }
    if (!sl->known) { return Probably(Present(c)); }  //does a sparrow fly? almost all birds do: a sparrow probably flies
    return KindFirst(c, st.kind) ? SharedDoes(c, st.kind, sl->share) : DontKnow();
  }
  uint32_t AnswerFeature(uint32_t c, const Statement& st, uint32_t k, uint32_t y) {
    uint32_t from = 0;
    const Link* l = Relative(y) ? ClassLink(k, y, &from) : nullptr;
    bool own = l && from == k;  //a chihuahua is small (as dogs go): dogs being big (as animals go) doesn't answer is a chihuahua big
    for (const Link& o : !own && Relative(y) ? tree.nodes[k].also : std::vector<Link>{}) { if (Relative(o.parent) && tree.nodes[o.parent].parent == tree.nodes[y].parent) { l = nullptr; } }
    if (Relative(y) && (!l || !l->sure.Believed())) {  //is a dog big? against what it is (an animal), measured
      Prop r, base;
      std::string key = ScaleOf(y);
      if (!key.empty() && Measure(k, key, r) && Measure(tree.nodes[k].parent, key, base)) {
        if (int m = Judge(r, base, y); m >= 0) { return m ? Yes(c) : No(Negated(c)); }
      }
    }
    return AnswerClass(c, st, k, y);
  }
  //Is a hammer a tool? By where they are in the tree, else as likely as they are alike
  //The base an adjective names: physical, of a physical thing; 0 if none
  static uint32_t BaseNamed(uint32_t adj) {
    if (!adj || !IsAdjective(adj)) { return 0; }
    for (uint32_t s : tree.SensesOf(tree.Name(adj) + " " + tree.Name(CORE(thing)))) { if (const uint32_t n = tree.senses[s].node; IsNoun(n) && tree.IsBase(n)) { return n; } }
    return 0;
  }
  uint32_t AnswerKind(uint32_t c, const Statement& st, uint32_t k) {
    uint32_t y = NodeOf(st.cls);
    if (!y || !IsNoun(y)) { return DontKnow(); }
    if (tree.Is(k, y)) {  //is a hammer a tool? As sure as each link up to tool
      Sure ch = Chain(k, y);
      return ch.Believed() ? Yes(c) : ch.Doubted() ? No(Negated(c)) : DontKnow();
    }
    if (tree.IsAnc(y, k)) { return DontKnow(); }  //is a tool a hammer? some are
    if (float r = Resembles(k, y); r >= MEMBER_AT) { return Hedged(r, Present(c)); }  //is a finch a songbird? it sings: probably (ABSTRACTION)
    Share sh;
    ShareOf(W(CORE(some)), sh);
    if (uint32_t some = SharedClaim(st.kind, st.cls, sh); SomeKnown(k, y) || SureOf(some).Believed()) { return some; }  //is a dog a tool? Some dogs are tools
    for (const Fact& f : facts) { if (f.term == Present(c) && !f.sure.Believed() && !f.sure.Doubted()) { return DontKnow(); } }  //disputed
    if (const Link* l = tree.LinkTo(k, y); l && l->share.None() && l->sure.Believed()) { return No(Negated(c)); }  //told it isn't: a decoy is not a duck
    if (tree.Flag(y, "broad")) { return DontKnow(); }  //is a rock a physical thing? no link to so broad a class means it isn't known, never that it isn't
    uint32_t p = tree.nodes[k].parent;  //is a dog a tool? no: a dog is an animal
    if (p == CORE(thing) && !LikeWhom(Arg(c, 1)).empty()) { return DontKnow(); }  //all that's known of a zorp is what it's like
    return No(MkApp(Head(c), {Arg(c, 1), AKind(p)}));
  }

  /******************** CONJECTURES ***********************/
  /* What the ones it met say of their kind (docs: individuals in the tree, 8). One white swan is enough for some swans are white. Many, and none
     otherwise, make a conjecture: what it suspects, and what it's sure of: I think all swans are white, but definitely most swans are.
       how sure    counted: with n met, all alike and fairly drawn, it's 95% sure at least 0.05^(1/n) of all of them are: 5 give 55% (most), 10 74%,
                   14 81% (almost all). Those met in one place are nearly one case, each after the first a tenth (SAME_PLACE)
       suspected   from CASES cases on; from two with a reason: those beside it are so too (ducks are), or it was told because (Reasoned)
       exceptions  one not so ends all: I think most swans are white, by how many of those met were (Wilson's bound), or some
       tested      each one met counts for it or against it as the question's asked: nothing's kept but the counts of those forgotten
                   (Tally1). With time, it asks whether they all are (Testing; TAI.h looks it up first)
     Never proof: it's no fact, nothing's concluded from it, and what it says of one is said so: I think Rex is white. What's told of the kind goes
     first, always. Ones of a made-up story, or that went against what's known, say nothing
       PROBLEM: whoever told it isn't weighed: ten swans someone told of are ten cases, however much they'd like to say so
       PROBLEM: what's done counts for some only, or most when most of those met did: that one didn't bark is seldom said */
  static constexpr double CASES = 3, CASES_WHY = 2, SAME_PLACE = 0.1, MOST_AT = 0.5, ALMOST_AT = 0.8;
  struct Tally1 { uint32_t kind = 0, claim = 0; float n = 0; bool operator==(const Tally1&) const = default; };  //claim: being(?one, white); 0: met
  std::vector<Tally1> tallies;    //of those forgotten
  uint32_t asked1 = 0;           //the one just asked aloud: a yes or no is to it
  std::set<uint32_t> testing;    //conjectures it has asked whether they hold
  struct Cases1 { double so = 0, not_ = 0, met = 0; };
  //What clause c says of id, without its time: being(?one, white); 0 if it's of someone else in particular too
  uint32_t ClaimOf(uint32_t c, uint32_t id) const {
    const uint32_t x = Swap(c, Ref(id), Hole());
    bool other = false;
    ForRefs(x, [&](uint32_t) { other = true; });
    if (other || !IsApp(x) || !Arity(x) || Arg(x, 1) != Hole() || (!IsVerb(Head(x)) && NodeOf(Head(x)) != CORE(being))) { return 0; }
    if (NodeOf(Head(x)) != CORE(being)) { return IsClause(Present(x)) ? x : 0; }
    const uint32_t q = NodeOf(Arg(x, 2));
    return Arity(x) == 2 && q && IsAdjective(q) && !Denying(q) && !Relative(q) && !tree.Is(q, CORE(mood)) && !IsPassing(q) ? x : 0;  //big, sad, wet now: of the one, or of the time
  }
  static bool IsPassing(uint32_t q) { for (uint32_t a = q; a; a = tree.nodes[a].parent) { if (tree.Flag(a, "passing") || tree.PropOf(a, "seeks")) { return true; } } return false; }
  //Everything told of id by itself, as claims
  std::vector<uint32_t> ClaimsOf(uint32_t id) const {
    std::vector<uint32_t> out;
    for (uint32_t q : Qualities(id)) { if (const uint32_t x = ClaimOf(MkApp(W(CORE(being)), {Ref(id), q}), id)) { AddNew(out, x); } }
    for (const Fact& f : facts) {
      bool neg = false;
      if (f.generic || !f.Heard() || !f.sure.Believed() || f.odd || Ahead(f.term) || !Mentions(f.term, id)) { continue; }
      const uint32_t x = ClaimOf(Untensed(f.term, neg), id);
      if (x && !neg) { AddNew(out, x); }
    }
    return out;
  }
  static bool Against1(uint32_t claim, uint32_t other) {  //white, black
    return claim != other && IsApp(claim, 2) && IsApp(other, 2) && NodeOf(Head(claim)) == CORE(being) && NodeOf(Head(other)) == CORE(being) && Clashes1(NodeOf(Arg(claim, 2)), NodeOf(Arg(other, 2)));
  }
  //Two qualities of one sort, or opposites: no one thing is both
  static bool Clashes1(uint32_t a, uint32_t b) {
    if (!a || !b || a == b || tree.IsAnc(a, b) || tree.IsAnc(b, a)) { return false; }
    const uint32_t p = tree.nodes[a].parent;
    return Opposed(a, b) || (p == tree.nodes[b].parent && p != CORE(adjective) && p != CORE(relative));
  }
  static bool Says(uint32_t claim, uint32_t of) { return claim == of || SaysSame(claim, of); }
  //Is id one that says something of its kind: met, of this life, and really one
  bool OfLife(uint32_t id) const { return IsMet(id) && !MadeUp(LineOf(id)) && !MadeUp(ents[id].line) && ents[id].Kind() && !DenyOf(id); }
  //How many times over n met together count
  static double Together1(double n) { return n <= 0 ? 0 : 1 + SAME_PLACE * (n - 1); }
  Cases1 CasesOf(uint32_t k, uint32_t claim) const {
    Cases1 out;
    std::map<uint32_t, std::array<double, 3>> at;  //where => so, not so, met
    for (uint32_t id = FIRST_THING; id < ents.size(); id++) {
      if (!OfLife(id) || !tree.Is(ents[id].Kind(), k)) { continue; }
      const Entity& e = ents[id];
      const uint32_t pl = e.folded ? e.home : PlaceNow(id) ? RefId(Arg(PlaceNow(id), 1)) : 0;
      const double many = e.folded ? e.folded : !e.plural ? 1 : e.count ? e.count : 2;
      double so = 0, no = 0;
      if (e.folded) {
        for (const auto& [q, n] : e.were) { const uint32_t c = MkApp(W(CORE(being)), {Hole(), q}); if (Says(claim, c)) { so += n; } else if (Against1(claim, c)) { no += n; } }
      } else {
        for (uint32_t c : ClaimsOf(id)) { if (Says(claim, c)) { so = many; } else if (Against1(claim, c)) { no = many; } }
        if (!so && Strength(Present(Swap(claim, Hole(), Ref(id))), true) >= MERGE_AT) { no = many; }  //said not to be
      }
      auto& a = at[pl ? pl : ONES + id];  //where isn't said: apart
      a[0] += so; a[1] += no; a[2] += many;
    }
    for (const auto& [pl, a] : at) { out.so += Together1(a[0]); out.not_ += Together1(a[1]); out.met += Together1(a[2]); }
    for (const Tally1& t : tallies) {
      if (!tree.nodes[t.kind].live || !tree.Is(t.kind, k)) { continue; }
      if (!t.claim) { out.met += t.n; } else if (Says(claim, t.claim)) { out.so += t.n; } else if (Against1(claim, t.claim)) { out.not_ += t.n; }
    }
    return out;
  }
  //One nothing's remembered of any more, as it goes: what it said of its kind is counted
  void Counted(uint32_t id) {
    const Entity& e = ents[id];
    if (!e.Kind() || e.name || e.aside || e.event || MadeUp(e.line) || DenyOf(id)) { return; }
    std::map<uint32_t, double> cs;
    for (const auto& [q, n] : e.were) { if (const uint32_t c = ClaimOf(MkApp(W(CORE(being)), {Ref(id), q}), id)) { cs[c] = Together1(n); } }
    const double many = Together1(e.folded ? e.folded : !e.plural ? 1 : e.count ? e.count : 2);
    if (!e.folded) {
      for (uint32_t q : e.Traits()) { if (const uint32_t c = IsApp(q) ? 0 : ClaimOf(MkApp(W(CORE(being)), {Ref(id), q}), id)) { cs[c] = many; } }
      for (uint32_t t : e.faded) { bool neg = false; const uint32_t c = ClaimOf(Untensed(t, neg), id); if (c && !neg) { cs[c] = many; } }
    }
    if (cs.empty()) { return; }
    cs[0] = many;
    for (const auto& [c, n] : cs) {
      const auto it = std::ranges::find_if(tallies, [&](const Tally1& t) { return t.kind == e.Kind() && t.claim == c; });
      if (it != tallies.end()) { it->n += n; } else { tallies.push_back({e.Kind(), c, (float)n}); }
    }
  }
  //Is there something known that would make all of kind k so: those beside it are, or one is because it's a k?
  bool Reasoned(uint32_t k, uint32_t claim) const {
    int so = 0, no = 0;
    for (uint32_t o : tree.nodes[tree.nodes[k].parent].kids) {
      if (o == k || !tree.nodes[o].live || !IsNoun(o)) { continue; }
      const Prior p = Known(Present(Swap(claim, Hole(), MkApp(W(CORE(a)), {NodeWord(o)}))));
      so += p.sup > MERGE_AT; no += p.opp > MERGE_AT;
    }
    if (so && !no) { return true; }
    for (const auto& [e, cs] : causes) {
      bool n = false;
      const uint32_t c = Untensed(e, n), who = IsApp(c) && Arity(c) ? RefId(Arg(c, 1)) : 0;
      if (!who || n || !Says(claim, Swap(c, Ref(who), Hole()))) { continue; }
      for (uint32_t w : cs) { const uint32_t x = Untensed(w, n); if (IsApp(x, 2) && NodeOf(Head(x)) == CORE(being) && RefId(Arg(x, 1)) == who && NodeOf(KindWord(Arg(x, 2))) == k) { return true; } }
    }
    return false;
  }
  struct Guess1 { Share sure{0, 1}; bool all = false; Cases1 of; };  //all: suspected of every one of them
  Guess1 Suspects(uint32_t k, uint32_t claim) const {
    Guess1 g;
    g.of = CasesOf(k, claim);
    const double n = g.of.so, m = g.of.not_;
    if (n <= 0) { g.sure = {0, m > 0 ? 0.99f : 1.0f}; return g; }
    const bool does = NodeOf(Head(claim)) != CORE(being) && NodeOf(Head(claim)) != CORE(having);
    if (m <= 0 && !(does && n < MOST_AT * g.of.met)) {
      g.sure = {(float)std::pow(0.05, 1 / n), 1};
      g.all = n >= CASES - 1e-6 || (n >= CASES_WHY && Reasoned(k, claim));
      return g;
    }
    const double t = does ? std::max(g.of.met, n + m) : n + m, p = n / t, z = 1.645, mid = p + z * z / (2 * t), by = z * std::sqrt(p * (1 - p) / t + z * z / (4 * t * t)), all = 1 + z * z / t;
    g.sure = {(float)std::max(0.01, (mid - by) / all), (float)std::min(0.99, (mid + by) / all)};
    return g;
  }
  //Claim said of so many of kind k: all(PLURAL(swan))
  static uint32_t ManySo(uint32_t det, uint32_t k, uint32_t claim, bool neg = false) {
    const uint32_t t = Present(Swap(claim, Hole(), MkApp(det, {MkApp(MkTag("PLURAL"), {NodeWord(k)})})));
    return neg ? MkApp(Head(t), {MkApp(W(CORE(not_)), {Arg(t, 1)})}) : t;
  }
  static uint32_t IThink(uint32_t t) { return Present(MkApp(W(CORE(thinking)), {W(CORE(me)), t})); }
  //What it makes of kind k by g: I think all swans are white, but most swans certainly are; 0 if nothing
  uint32_t SayGuess(uint32_t k, uint32_t claim, const Guess1& g) const {
    if (g.of.so <= 0) { return 0; }
    const uint32_t most = g.sure.lo >= ALMOST_AT ? W(CORE(almost_all)) : g.sure.lo >= MOST_AT ? W(CORE(most)) : 0;
    if (g.all) {
      const uint32_t all = IThink(ManySo(W(CORE(all_)), k, claim));
      return most ? MkApp(W(CORE(but)), {all, MkApp(W(CORE(definitely)), {ManySo(most, k, claim)})}) : all;
    }
    if (g.of.not_ > 0 && g.of.so / (g.of.so + g.of.not_) >= 0.65 && g.of.so >= CASES - 1e-6) { return most ? ManySo(most, k, claim) : IThink(ManySo(W(CORE(most)), k, claim)); }
    return ManySo(W(CORE(some)), k, claim);
  }
  //The kind and claim t asks of, and how many of them (share); false if it isn't of what a kind's ones are
  bool AsksGuess(uint32_t t, uint32_t& k, uint32_t& claim, Share& sh, bool& many) const {
    const uint32_t in = HeadIs(t, "QUESTION") && Arity(t) == 1 ? Arg(t, 1) : 0;
    if (!HeadIs(in, "PRESENT") || Arity(in) != 1 || !IsApp(Arg(in, 1)) || !Arity(Arg(in, 1))) { return false; }
    const uint32_t c = Arg(in, 1), sub = Arg(c, 1);
    many = IsApp(sub, 1) && NodeOf(Head(sub)) == CORE(how_many);
    sh = ALL;
    if (!many && (!Generic(in) || HasWh(in))) { return false; }
    if (IsApp(sub, 1)) { ShareOf(Head(sub), sh); }
    k = NodeOf(Named1(many ? Arg(sub, 1) : sub));
    if (!k || !IsNoun(k) || tree.IsOne(k)) { return false; }
    std::vector<uint32_t> as;
    for (int i = 1; i <= Arity(c); i++) { as.push_back(Arg(c, i)); }
    as[0] = Hole();
    claim = Learned(MkApp(Head(c), as));
    return true;
  }
  //Are swans white? are all of them? how many are? By those it met; 0 if none say
  uint32_t GuessQ(uint32_t t) const {
    uint32_t k = 0, claim = 0;
    Share sh;
    bool many = false;
    if (!AsksGuess(t, k, claim, sh, many)) { return GuessOne(t); }
    const Guess1 g = Suspects(k, claim);
    const uint32_t says = SayGuess(k, claim, g);
    if (!says) { return 0; }
    const uint32_t in = Arg(t, 1), sub = Arg(Arg(in, 1), 1);
    const bool all = !many && IsApp(sub, 1) && ShareSaid(Head(sub)) && sh.All();
    if (all && g.of.not_ > 0) { return SayNo(ManySo(W(CORE(some)), k, claim, true)); }  //some swans are not white
    if (!many && !sh.All() && !sh.None() && sh.lo < MOST_AT) { return SayYes(ManySo(W(CORE(some)), k, claim)); }  //are some? one is enough
    return says;
  }
  //Is Rex white? The swans it met were, all of them or most: I think so
  uint32_t GuessOne(uint32_t t) const {
    const uint32_t in = HeadIs(t, "QUESTION") && Arity(t) == 1 ? Arg(t, 1) : 0;
    if (!HeadIs(in, "PRESENT") || Arity(in) != 1 || HasWh(in) || !IsApp(Arg(in, 1)) || !Arity(Arg(in, 1))) { return 0; }
    World* self = const_cast<World*>(this);
    self->asking = true;
    const uint32_t r = self->Resolve(in);
    self->asking = false;
    const uint32_t c = Arg(r, 1), id = RefId(Arg(c, 1)), claim = id && id < ents.size() ? ClaimOf(c, id) : 0, k = claim ? KindFor(id) : 0;
    if (!k || MadeUp(LineOf(id))) { return 0; }
    for (uint32_t x : ClaimsOf(id)) { if (Against1(claim, x)) { return 0; } }  //it's black
    const Guess1 g = Suspects(k, claim);
    std::vector<bool> said(ents.size(), true);
    return g.all || (g.of.so >= CASES && g.sure.lo >= MOST_AT) ? IThink(self->Speakable(r, said)) : 0;
  }
  void AskedAll(uint32_t q) { if (q == Testing()) { testing.insert(q); asked1 = q; } }  //asked aloud
  //Every conjecture it has: (kind, claim)
  std::vector<std::pair<uint32_t, uint32_t>> Conjectured() const {
    std::vector<std::pair<uint32_t, uint32_t>> out;
    const auto put = [&](uint32_t k, uint32_t claim) {
      if (!claim || std::ranges::any_of(out, [&](const auto& o) { return o.first == k && Says(o.second, claim); })) { return; }
      const Prior p = Known(Present(Swap(claim, Hole(), MkApp(W(CORE(a)), {NodeWord(k)}))));
      if (p.sup <= 0 && p.opp <= 0 && Suspects(k, claim).of.so >= CASES_WHY) { out.push_back({k, claim}); }  //told already: no guess
    };
    for (uint32_t id = FIRST_THING; id < ents.size(); id++) {
      if (!OfLife(id)) { continue; }
      for (uint32_t c : ClaimsOf(id)) { put(ents[id].Kind(), c); }
      for (const auto& [q, n] : ents[id].were) { put(ents[id].Kind(), ClaimOf(MkApp(W(CORE(being)), {Ref(id), q}), id)); }
    }
    for (const Tally1& t : tallies) { if (tree.nodes[t.kind].live) { put(t.kind, t.claim); } }
    return out;
  }
  //One worth asking whether it holds, not asked yet: are all swans white? 0 if none
  uint32_t Testing() const {
    for (const auto& [k, claim] : Conjectured()) {
      const uint32_t q = MkApp(MkTag("QUESTION"), {ManySo(W(CORE(all_)), k, claim)});
      if (Suspects(k, claim).all && !testing.contains(q)) { return q; }
    }
    return 0;
  }
  /******************** MEASURES ***********************/
  /* A relative adjective places a thing on its scale against a kind (RELATIVE): a kitten is a small cat puts kittens
     in the lower part of the cat's range, and Jimmy, a big kitten, in the upper part of the kitten's: between a
     typical kitten and a typical cat. Worked out when asked, never stored, so a change anywhere above carries down:
       a kind's range: its own (the dictionary's), else its parent's, moved by what it's said to be (kittens are small)
       a referent's: its kind's, moved by its traits (Jimmy is big)
     Scales under scaled (size, age, speed, length, temperature) are measured: kinds have ranges on them in the
     dictionary. Others (goodness) are only told */
  //The property a relative adjective's scale measures: its parent (big: size), or what that measures (long: size)
  static std::string ScaleOf(uint32_t adj) {
    if (!adj || !Relative(adj) || !CORE(scaled) || !tree.IsAnc(adj, CORE(scaled))) { return ""; }
    uint32_t sc = tree.nodes[adj].parent;
    const Prop* m = tree.PropOf(sc, "measures");
    return m && !m->words.empty() ? m->words[0] : tree.Name(sc);
  }
  /* f of the way from a to b: by ratio when both are above 0 (sizes, speeds: a cat twice a kitten), else by difference
     (an age from 0s, a temperature below 0C) */
  static double Toward(double a, double b, double f) { return a > 0 && b > 0 ? a * std::pow(b / a, f) : a + (b - a) * f; }
  //r moved by relative adjective adj: the half above typical (big: typ..middle..hi) or below (small)
  static Prop Shifted(Prop r, uint32_t adj) {
    if (tree.Flag(adj, "high")) { r.lo = r.typ; r.typ = Toward(r.typ, r.hi, 0.5); }
    else if (tree.Flag(adj, "low")) { r.hi = r.typ; r.typ = Toward(r.typ, r.lo, 0.5); }
    return r;
  }
  //Kind n's range on scale key (false: none known)
  static bool Measure(uint32_t n, const std::string& key, Prop& out, int depth = 0) {
    if (!n || depth > 40) { return false; }
    if (auto it = tree.nodes[n].props.find(key); it != tree.nodes[n].props.end() && it->second.range) { out = it->second; return true; }
    if (!Measure(tree.nodes[n].parent, key, out, depth + 1)) { return false; }
    for (const Slot& sl : tree.nodes[n].slots) {  //kittens are small: against what's above
      uint32_t a = sl.key == CORE(quality) ? NodeOf(sl.val) : 0;
      if (a && ScaleOf(a) == key && sl.sure.Believed() && sl.share.lo >= TypeTree::DEFAULT_LO) { out = Shifted(out, a); }
    }
    for (const Link& l : tree.nodes[n].also) {  //as a link to its feature class (FEATURES)
      if (ScaleOf(l.parent) == key && l.sure.Believed() && l.share.lo >= TypeTree::DEFAULT_LO) { out = Shifted(out, l.parent); }
    }
    return true;
  }
  //Referent id's range on scale key: its kind's, moved by its traits (Jimmy is big)
  bool MeasureRef(uint32_t id, const std::string& key, Prop& out) const {
    if (!id || id >= ents.size()) { return false; }
    if (uint32_t adj = DenyAdj(id); adj && DenyOf(id) == 'r' && !Keeps(adj, key)) {  //a toy dog: a toy's size, not a dog's
      uint32_t tn = NounOf(NodeWord(adj));
      if (!tn || !Measure(NodeOf(tn), key, out)) { return false; }
      for (uint32_t t : ents[id].Traits()) { if (uint32_t a = NodeOf(t); ScaleOf(a) == key) { out = Shifted(out, a); } }
      return true;
    }
    if (auto it = ents[id].Measures().find(key); it != ents[id].Measures().end()) { out = it->second; return true; }  //Rex is four years old
    if (!Measure(ents[id].Kind(), key, out)) { return false; }
    for (uint32_t t : ents[id].Traits()) { if (uint32_t a = NodeOf(t); ScaleOf(a) == key) { out = Shifted(out, a); } }
    return true;
  }
  /* Is r (a thing's range) adj (big, small) against base (its kind's)? Yes when its typical is a third of the way from
     base's typical toward base's end on that side (in ratio): big animals from about 1.7m (animal: 40cm..30m), small
     cats under about 37cm (cat: 25cm..45cm..75cm). 1 yes, 0 no, -1 not a measured adjective */
  static int Judge(const Prop& r, const Prop& base, uint32_t adj) {
    //if (tree.Flag(adj, "high")) { return r.typ >= base.typ * std::cbrt(base.hi / base.typ) ? 1 : 0; }
    //if (tree.Flag(adj, "low")) { return r.typ <= base.typ * std::cbrt(base.lo / base.typ) ? 1 : 0; }
    if (tree.Flag(adj, "high")) { return r.typ >= Toward(base.typ, base.hi, 1.0 / 3) ? 1 : 0; }
    if (tree.Flag(adj, "low")) { return r.typ <= Toward(base.typ, base.lo, 1.0 / 3) ? 1 : 0; }
    return -1;
  }
  /* Is the thing (referent id, or kind k) a(adj(N))? Jimmy is a big kitten: is Jimmy a small cat? Not an N: no; else by
     its range against N's. -1: not that kind of question */
  int Measured(uint32_t id, uint32_t k, uint32_t cls) const {
    uint32_t c = cls;
    if (IsApp(c, 1) && BranchNodeOf(Head(c)) == CORE(determiner)) { c = Arg(c, 1); }
    if (!IsApp(c) || Arity(c) != 1) { return -1; }
    uint32_t a = NodeOf(Head(c)), n = NodeOf(KindWord(Arg(c, 1)));
    std::string key = ScaleOf(a);
    if (key.empty() || !n) { return -1; }
    uint32_t kind = id ? (id < ents.size() ? ents[id].Kind() : 0) : k;
    if (!kind || !tree.Is(kind, n)) { return kind ? 0 : -1; }
    Prop r, base;
    if (!(id ? MeasureRef(id, key, r) : Measure(k, key, r)) || !Measure(n, key, base)) { return -1; }
    return Judge(r, base, a);
  }

  /* How big is Jimmy? Is a dog faster than a cat? (t: PRESENT(being(x, how(big))) or being(x, than(COMPARATIVE(fast),
     y)), unresolved). Measured (MEASURES): the typical value, said with about; the typicals compared. 0: not one */
  uint32_t AnswerScale(uint32_t t, bool neg = false) {
    if (!HeadIs(t, "PRESENT") || Arity(t) != 1) { return 0; }
    uint32_t c = Arg(t, 1);
    if ((NodeOf(Head(c))) != CORE(being) || Arity(c) != 2 || !IsApp(Arg(c, 2))) { return 0; }
    uint32_t p = Arg(c, 2), ph = Head(p);
    bool how = Arity(p) == 1 && (NodeOf(ph)) == CORE(how);
    bool than = Arity(p) == 2 && (NodeOf(ph)) == CORE(than) && IsApp(Arg(p, 1)) && HeadIs(Arg(p, 1), "COMPARATIVE");
    if (!how && !than) { return 0; }
    uint32_t adj = how ? Arg(p, 1) : Arg(Arg(p, 1), 1), a = NodeOf(adj);
    std::string key = ScaleOf(a);
    if (key.empty()) { return 0; }
    asking = true;
    uint32_t x = Resolve(Arg(c, 1)), y = than ? Resolve(Arg(p, 2)) : 0;
    asking = false;
    std::vector<bool> said(ents.size(), true);
    if (than && RefId(x)) {  //told: Jimmy is bigger than a cat (PROBLEM: not learned into Jimmy's range)
      uint32_t pos = Present(MkApp(Head(c), {x, MkApp(ph, {Arg(p, 1), y})}));
      if (const Fact* f = Like(pos); f && (f->sure.Believed() || f->sure.Doubted())) {
        uint32_t told = Speakable(pos, said);
        return YesOrNo(f->sure.Believed(), neg, told);
      }
    }
    Prop rx, ry;
    if (!RangeOf(x, key, rx) || (than && !RangeOf(y, key, ry))) { return DontKnow(); }
    if (how) {  //Jimmy is about 39 centimeters
      return Speakable(Present(MkApp(W(CORE(being)), {x, MkApp(W(CORE(about)), {QtyTerm(rx.typ, rx.dim)})})), said);
    }
    bool yes = tree.Flag(a, "low") ? rx.typ < ry.typ : rx.typ > ry.typ;  //a dog is bigger than a cat: 60cm > 45cm
    uint32_t told = Speakable(Present(MkApp(W(CORE(being)), {x, MkApp(ph, {Arg(p, 1), y})})), said);
    if (yes != neg) { return SayYes(neg ? Negated(told) : told); }
    return SayNo(neg ? told : Negated(told));
  }
  /* A measure told (p: what the thing is said to be), folded into its range: out, on scale key. base gives the range
     it had (its kind's, or as told before). false if p isn't one
       old(4(PLURAL(year)))                  four years old: the amount itself
       than(COMPARATIVE(big), a(dog))        bigger than a dog: no lower than a typical dog (smaller: no higher) */
  bool Folded(uint32_t p, std::string& key, const std::function<bool(Prop&)>& base, Prop& out) const {
    if (!IsApp(p)) { return false; }
    uint32_t h = Head(p);
    if (Arity(p) == 1 && HasTypeW(h, "adjective.measure")) {  //four years old
      key = ScaleOf(NodeOf(h));
      Amount a;
      if (key.empty() || !Context::Quantity(Arg(p, 1), a)) { return false; }
      out = Prop{};
      out.range = true;
      out.dim = DimOf(key);
      out.lo = a.lo; out.typ = a.typ; out.hi = a.hi;
      return true;
    }
    if (Arity(p) == 2 && (NodeOf(h)) == CORE(than) && IsApp(Arg(p, 1)) && HeadIs(Arg(p, 1), "COMPARATIVE")) {
      uint32_t a = NodeOf(Arg(Arg(p, 1), 1));
      key = ScaleOf(a);
      Prop r, y;
      if (key.empty() || !base(r) || !RangeOf(Arg(p, 2), key, y)) { return false; }
      if (tree.Flag(a, "high")) { r.lo = std::max(r.lo, y.typ); r.hi = std::max(r.hi, r.lo); }  //bigger than a dog: 60cm and up
      else { r.hi = std::min(r.hi, y.typ); r.lo = std::min(r.lo, r.hi); }
      if (r.typ < r.lo || r.typ > r.hi) { r.typ = Toward(r.lo, r.hi, 0.5); }
      out = r;
      return true;
    }
    return false;
  }
  static bool HasTypeW(uint32_t w, const std::string& type) {
    uint32_t s = T(w).k == TK::Sym ? T(w).s : 0;
    if (!s) { return false; }
    for (auto [ti, wt] : tree.senses[s].types) { if (wtypes.types[ti].name == type) { return true; } }
    return false;
  }
  //The unit kind of a scale: size in lengths, age in times
  static char DimOf(const std::string& key) {
    if (key == "size") { return 'l'; }
    if (key == "age") { return 't'; }
    if (key == "speed") { return 'v'; }
    if (key == "temperature") { return 'c'; }
    return 0;
  }
  //The range of x (a referent, a kind: a(dog), PLURAL(dog), or an amount: two years) on scale key
  bool RangeOf(uint32_t x, const std::string& key, Prop& out) const {
    if (Amount a; Context::Quantity(x, a)) { out = Prop{}; out.range = true; out.dim = DimOf(key); out.lo = a.lo; out.typ = a.typ; out.hi = a.hi; return true; }
    if (uint32_t id = RefId(x)) { return MeasureRef(id, key, out); }
    uint32_t k = NodeOf(KindWord(Core(x)));
    return k && Measure(k, key, out);
  }
  /* v (base units of dim) as words: 0.39, 'l' => 39(PLURAL(centimeter)); two figures (39cm, 4.2 years): about anyway.
     The unit the value reaches, as QtyStr picks it */
  static uint32_t QtyTerm(double v, char dim) {
    static const std::map<std::string, std::string> NAMES = {{"y", "year"}, {"d", "day"}, {"h", "hour"}, {"min", "minute"},
      {"s", "second"}, {"ms", "millisecond"}, {"km", "kilometer"}, {"m", "meter"}, {"cm", "centimeter"}, {"mm", "millimeter"},
      {"kg", "kilogram"}, {"g", "gram"}, {"m/s", "meter a second"}, {"km/h", "kilometer an hour"}, {"C", "degree"}};
    std::string q = QtyStr(v, dim);  //39.5cm
    size_t i = 0;
    while (i < q.size() && (std::isdigit((unsigned char)q[i]) || q[i] == '.' || q[i] == '-' || q[i] == 'e')) { i++; }
    double n = std::stod(q.substr(0, i));
    char b[32];
    std::snprintf(b, sizeof b, "%.2g", n);
    double r = std::stod(b);
    std::snprintf(b, sizeof b, "%g", r);
    std::string unit = q.substr(i), name = NAMES.contains(unit) ? NAMES.at(unit) : unit;
    uint32_t u = Word(name, "noun");
    if (r != 1) {  //kilometer an hour => kilometers an hour: the first word takes the plural
      size_t sp = name.find(' ');
      u = sp == std::string::npos ? MkApp(MkTag("PLURAL"), {u}) : MkTag(name.substr(0, sp) + "s" + name.substr(sp));
    }
    return MkApp(MkTag(b), {u});
  }

  /******************** WONDERING ***********************/
  /* Questions from what's missing: why an act was done when no explanation of it is clear (whys, EXPLAINING: hard,
     so asked even though a guess answers it; important when done to us or a harm is among the guesses), a kind that
     came up and hasn't filled a slot it needs (a zorp is a tool, but what is it for?). Asked the way the slot is said: marker and via (what is a zorp used for?), marker alone
     (what is a zorp for?), via alone (what does a zorp have?) */
  //ws: how important each is (SHARING: whether it's worth asking someone)
  std::set<uint32_t> hard;  //questions it can only guess at: asked though it could guess (why did the stranger give you a gift?)
  std::vector<uint32_t> Wonder(std::vector<float>* ws = nullptr) {
    std::vector<uint32_t> out;
    auto put = [&](uint32_t q, float w) {
      out.push_back(q);
      if (ws) { ws->push_back(Pertinent(q) ? 1.0f : w); }  //an open goal is about it: fully
    };
    std::vector<bool> said(ents.size(), true);  //referents as known: the dog
    for (const Fact& f : facts) {  //contradictions: Did the dog run?
      if (!f.ask) { continue; }
      Prior p = f.generic ? Known(f.term) : Prior{};
      if (p.clash) { continue; }  //asked below: can a dog be a tool?
      uint32_t sp = Speakable(f.term, said);
      if (IsRule(f.term)) { put(MkApp(Head(sp), {MkApp(MkTag("QUESTION"), {Arg(sp, 1)}), Arg(sp, 2)}), 0.8f); continue; }  //does a bird fly if it has wings?
      put(MkApp(MkTag("QUESTION"), {sp}), 0.8f);  //is a blorp a tool?
    }
    for (auto [k, y] : doubts) {  //a dog is a tool? Can a dog be a tool? and what being one would need: its purpose
      if (!tree.nodes[k].live || !tree.nodes[y].live || tree.IsAnc(k, y)) { continue; }
      if (SomeKnown(k, y)) { continue; }  //some dogs are tools (told, or proven by what they're used for): settled
      put(CanBe(k, y), 0.7f);
      std::vector<uint32_t> keys;
      for (uint32_t a = y; a; a = tree.nodes[a].parent) {
        for (const Slot& sl : tree.nodes[a].slots) {
          if (sl.need && !sl.val && !IsIn(sl.key, keys) && tree.SlotVals(k, sl.key).empty()) { keys.push_back(sl.key); }
        }
      }
      for (uint32_t key : keys) { if (uint32_t q = Ask(k, key)) { put(q, 0.7f); } }
    }
    for (uint32_t k : kinds) {
      if (!tree.nodes[k].live) { continue; }
      for (uint32_t key : tree.Missing(k)) { if (uint32_t q = Ask(k, key)) { put(q, 0.6f); } }
    }
    if (const Fact* f = Unlikely1()) {  //a dog talked, it's told: did it really? (ACCOUNTS)
      const uint32_t q = MkApp(MkTag("QUESTION"), {Really(Speakable(f->term, said))});
      hard.insert(q);
      put(q, 0.8f);
    }
    if (const uint32_t q = Testing()) { hard.insert(q); put(q, 0.5f); }  //are all swans white? (CONJECTURES)
    for (uint32_t u : made) {  //a kind it made: what do you call birds that fly and sing? (ABSTRACTION)
      if (u >= tree.nodes.size() || !tree.nodes[u].live || !Unnamed(u)) { continue; }
      if (uint32_t q = NameQ(u)) { hard.insert(q); put(q, 0.6f); }
    }
    for (const Base& b : bases) { if (b.broad && !canAsked.contains(b.of)) { continue; } const uint32_t q = MkApp(MkTag("QUESTION"), {AnyCanBe(b)}); hard.insert(q); put(q, 0.5f); }  //can any physical thing be cold?
    for (const Tying& y : ties) { const uint32_t q = TieQ(y); hard.insert(q); put(q, 0.5f); }  //what is cold when a walk is cold?
    for (const Fact& f : facts) {  //an alleged thief: who says the thief is a thief?
      if (!f.alleged || !Alleged(f)) { continue; }
      uint32_t says = MkApp(W(CORE(saying)), {W(CORE(who)), Speakable(f.term, said)});
      put(MkApp(MkTag("QUESTION"), {Present(says)}), 0.6f);
    }
    for (auto [act, ans] : whys) {  //why did the stranger give you a gift? (EXPLAINING: no explanation clear)
      auto ex = Explain(act);
      if (!ex.empty() && ex[0].second >= CLEAR_P) { continue; }
      bool near = false, n = false;
      uint32_t c = Event(act, n, near);
      bool us = false;
      ForRefs(c, [&](uint32_t id) { us |= id == SELF || id == SPEAKER || id == listener; });  //done to us: it matters
      bool harm = std::ranges::any_of(ex, [&](auto& e) { return e.first->aim && Victim(e.first->aim); });
      uint32_t q = MkApp(W(CORE(why)), {MkApp(MkTag("QUESTION"), {Speakable(act, said)})});
      hard.insert(q);  //only guesses answer it: ask
      put(q, us || harm ? 1.0f : 0.5f);
    }
    if (Confirm* k = Confirming()) {  //did I understand you? (MOTIVES: a trait that isn't a reason for acts like it)
      uint32_t q = ConfirmQ(*k);
      hard.insert(q);
      put(q, 1.0f);
    }
    for (uint32_t w : wanted) {  //what a proof was missing: does Tweety have wings?
      if (Strength(w, false) >= MERGE_AT || Strength(w, true) >= MERGE_AT) { continue; }  //answered since
      put(MkApp(MkTag("QUESTION"), {Speakable(w, said)}), 1.0f);
    }
    return out;
  }

  //Can a dog be a tool?
  static uint32_t CanBe(uint32_t k, uint32_t y) {
    uint32_t c = MkApp(W(CORE(can)), {MkApp(W(CORE(being)), {AKind(k), AKind(y)})});
    return MkApp(MkTag("QUESTION"), {Present(c)});
  }

  static uint32_t Ask(uint32_t kind, uint32_t key) {
    const Prop* m = tree.PropOf(key, "marker");
    const Prop* v = tree.PropOf(key, "via");
    uint32_t s = tree.nodes[kind].name;
    uint32_t np = MkApp(W(CORE(a)), {SenseWord(s)});
    uint32_t what = W(CORE(what)), c = 0;
    std::string mw = m && !m->words.empty() ? m->words[0] : "", vw = v && !v->words.empty() ? v->words[0] : "";
    if (!mw.empty() && !vw.empty()) { c = MkApp(Word(mw, "preposition"), {MkApp(Word(vw, "action"), {MkTag("_"), np}), what}); }
    else if (!mw.empty()) { c = MkApp(W(CORE(being)), {np, MkApp(Word(mw, "preposition"), {what})}); }
    else if (!vw.empty()) { c = MkApp(Word(vw, "action"), {np, what}); }
    if (!c) { return 0; }
    return MkApp(MkTag("QUESTION"), {MkApp(MkTag("PRESENT"), {c})});
  }

  /* A sentence's meaning joins what is known. Questions and commands tell nothing.
     "I ate and you slept": each clause of a top-level "and" is a fact */
  void Absorb(uint32_t term) {
    last = 0;
    struct Resumed {  //John, he ran: the name's sex as its pronoun said (Parser::Resume), once it's a referent
      World& w;
      uint32_t term;
      std::vector<std::pair<uint32_t, char>> got = std::exchange(Parser::resumed, {});
      ~Resumed() {
        for (auto [n, sex] : got) {
          if (!Parser::Mentions(term, n)) { continue; }
          uint32_t id = w.Latest([&](const Entity& e) { return e.name == n; });
          if (id && !w.Sex(w.ents[id])) { w.ents[id].SetSex(sex); }
        }
      }
    } resumedSex{*this, term};
    struct Attitude {  //fortunately the dog ran: kept on the fact, felt by the speaker (ATTITUDE), once it's absorbed
      World& w;
      uint32_t stance = std::exchange(w.stanceHeard, 0);
      bool sarcastic = false;
      uint32_t praise = 0;
      ~Attitude() {
        if (stance) { w.Stance(w.last, stance); }
        if (sarcastic) { w.Sarcasm(w.last, praise); }
      }
    } attitude{*this};
    //if (!ents[speaker].reference) { Pass(); }  //a moment: memories fade (FORGETTING)
    if (!ents[speaker].reference && !onlying) { Pass(); }  //a moment: memories fade (FORGETTING)
    //if (Name(Head(term)) == "VOCATIVE" && Arity(term) == 2) { term = Arg(term, 1); }  //did you eat, John?: what's said (to whoever's addressed)
    //PROBLEM: who's addressed isn't taken as the listener (John, sit down said in a story), nor sir / madam as their sex (done: Address)
    struct Addressing {  //you is whoever's addressed while what's said to them is taken in (ADDRESS)
      World& w;
      uint32_t was;
      ~Addressing() { w.addressed = was; w.prevSpeaker = w.speaker; }
    } addressing{*this, addressed};
    for (uint32_t id : {SELF, SPEAKER}) { if (!std::as_const(ents)[id].node.live) { ents[id].SetKind(CORE(person)); ents[id].node.sure = Sure{}; } }  //the two talking: people, for all it knows
    if (HeadIs(term, "VOCATIVE") && Arity(term) == 2) {  //did you eat, John?: what's said, to whoever's addressed
      addressed = Address(Arg(term, 2));
      term = Arg(term, 1);
    }
    if (uint32_t m = !ents[speaker].reference ? Sarcastic(term) : 0) {  //my car broke. that is great: that is bad, said sarcastically (ATTITUDE)
      sarcasm[term] = m;
      attitude.praise = praised;  //great: what they said it was
      term = m;
      attitude.sarcastic = true;
    } else if (!ents[speaker].reference) { sarcasm.erase(term); }  //the cat sat. that is great: meant this time
    if (!ents[speaker].reference) { NoteRegister(term); NoteTone(); }  //the kid ran: they talk casually (REGISTER); please (ACQUAINTANCE)
    term = Because(term);  //because he is kind: what it answers left open
    uint32_t t = TheKind(Purposed(Attuned(Resultative(CanonTerm(Additive(term))))));  //the air was cold that night: during it (INDIRECTION)
    std::string h = Name(Head(t));
    {
      Base b;
      bool only = false;
      if (AnyCan(t, b, only)) { SettleBase(b, true, only ? 'o' : tree.IsVerbConcept(b.of) ? 'a' : 0); return; }  //any physical thing can be cold; only animals can sleep; any food can be eaten (others may be)
    }
    if (uint32_t o = h != "QUESTION" && !onlying ? OnlyIn(t) : 0) { TellOnly(t, o); return; }  //only the dog ran (ONLY)
    if (h != "QUESTION" && !ents[speaker].reference) { LearnParticle(t); }  //he played the story down: playing takes down
    if (ents[speaker].reference && (h == "QUESTION" || (Arity(t) == 1 && HeadIs(Arg(t, 1), "QUESTION")))) { return; }  //a definition misread as a question: a reference asks nothing
    if (!imagining && !ents[speaker].reference) {  //if Tweety had wings, ... / suppose that ...: a world imagined (WORLDS)
      bool took = false;
      uint32_t a = Supposing(t, took);
      if (took) { if (a) { replies.push_back({t, a}); } return; }
      if (!supposed.empty() && h != "QUESTION" && !(Arity(t) == 1 && HeadIs(Arg(t, 1), "QUESTION"))) { supposed.clear(); }  //something told: the supposition is over
    }
    if ((NodeOf(Head(t))) == CORE(why) && Arity(t) == 1 && HeadIs(Arg(t, 1), "QUESTION")) {  //why does Tweety fly?
      if (uint32_t r = Why(Arg(Arg(t, 1), 1))) { replies.push_back({t, r}); }
      return;
    }
    if (h == "QUESTION" || (IsApp(t, 1) && HeadIs(Arg(t, 1), "QUESTION"))) { if (const uint32_t r = HowKnown(t)) { replies.push_back({t, r}); return; } }
    if (h == "QUESTION") { askedLast = t; }
    if (AbsorbManners(t, attitude.sarcastic)) { return; }
    if (h != "QUESTION" && !ents[speaker].reference && NamesKind(t)) { return; }  //they are called songbirds (ABSTRACTION)
    if (AnswerSpecial(t, h)) { return; }
    if (AnswerPlainly(t, term, h)) { return; }
    if (AbsorbYesNo(t, term)) { return; }
    if (AbsorbJoined(t)) { return; }
    AbsorbClause(t);
  }
  /******************** WHO SAID IT ***********************/
  /* How do you know that hedgehogs eat insects? where did you learn it? who told you? Whoever said it is named only when asked, or when
     it isn't sure (Disputed: a page's word against someone's): you said so, Simple Wikipedia says so; worked out by itself, its reasons (Why) */
  uint32_t askedLast = 0;  //the last thing asked: how do you know that?
  uint32_t HowKnown(uint32_t t) {
    const uint32_t h = IsApp(t, 1) ? NodeOf(Head(t)) : 0;
    uint32_t q = h == CORE(how) || h == CORE(where) ? Arg(t, 1) : t, about = 0;
    if (!HeadIs(q, "QUESTION") || Arity(q) != 1 || !IsApp(Arg(q, 1), 1) || !IsApp(Arg(Arg(q, 1), 1))) { return 0; }
    const uint32_t c = Arg(Arg(q, 1), 1), v = NodeOf(Head(c));
    const auto me = [&](uint32_t x) { return NodeOf(x) == CORE(you) || RefId(x) == SELF; };
    if (h == CORE(how) && v == CORE(knowing) && Arity(c) == 1 && me(Arg(c, 1))) {}  //how do you know?
    else if (q != t && (v == CORE(knowing) || v == CORE(learning) || v == CORE(reading) || v == CORE(hearing)) && Arity(c) == 2 && me(Arg(c, 1))) { about = Arg(c, 2); }
    else if (q == t && v == CORE(telling) && Arity(c) == 3 && NodeOf(Arg(c, 1)) == CORE(who)) { about = me(Arg(c, 3)) || (IsApp(Arg(c, 3), 1) && me(Arg(Arg(c, 3), 1))) ? Arg(c, 2) : Arg(c, 3); }
    else { return 0; }
    if (IsPronoun(NodeOf(about)) || !IsApp(about)) { about = HeadIs(askedLast, "QUESTION") ? Arg(askedLast, 1) : 0; }  //how do you know that?
    if (about && HasWh(about)) { about = OfKinds(askedLast); }  //what do hedgehogs eat? ... how do you know that?: what answered it
    if (!about || !IsClause(about)) { return 0; }
    bool neg = false;
    const uint32_t in = InKinds(about), k = Positive(in ? Atoms(in)[0] : Resolve(about, false), neg);
    for (const Fact& f : facts) {
      if (f.term != k) { continue; }
      for (const Just& j : f.just) { if (j.against == neg && j.source != SELF) { return SaidBy(j.source, Tense(about) ? about : Arg(q, 1)); } }
      return Why(about);
    }
    return q == t ? 0 : DontKnow();  //who told you ...?: maybe that was told of (WHAT WAS TOLD)
  }
  //What a page says of kinds and someone else denies, or the other way round, neither of them surer: whose word it is; 0: no such thing
  uint32_t Disputed(uint32_t t) {
    if (HasWh(t)) { return 0; }
    bool neg = false;
    const uint32_t in = InKinds(t), k = in ? Positive(Atoms(in)[0], neg) : 0;
    for (const Fact& f : facts) {
      if (!k || f.term != k || f.sure.Believed() || f.sure.Doubted()) { continue; }
      const auto page = std::ranges::find_if(f.just, [&](const Just& j) { return ents[j.source].reference; });
      if (page == f.just.end() || std::ranges::none_of(f.just, [&](const Just& j) { return j.against != page->against; })) { continue; }
      return SaidBy(page->source, page->against != neg ? Denied(t) : t);
    }
    return 0;
  }
  //You said that ..., Simple Wikipedia says ...
  uint32_t SaidBy(uint32_t who, uint32_t what) {
    std::vector<bool> said(ents.size(), true);
    return MkApp(MkTag(ents[who].reference || ents[who].Kind() == CORE(story) ? "PRESENT" : "PAST"), {MkApp(W(CORE(saying)), {who == speaker ? W(CORE(you)) : Speakable(Ref(who), said), what})});
  }
  //Praise, requests: said of how it talks (SHARING)
  bool AbsorbManners(uint32_t t, bool sarcastic) {
    if (speaker == listener && speaker != SELF && !ents[speaker].reference) { lastAct = "talk"; }  //a proof asked sets math below (PERSONALITY)
    if (speaker == listener && speaker != SELF && !ents[speaker].reference) {  //of its saying: praise, requests (SHARING)
      if (sarcastic) {  //my car broke. that is great: sympathy, not taken as scolding (ATTITUDE)
        if (Trait("warmth") > SYMPATHY_AT) { replies.push_back({t, Quoted("I am sorry.")}); }
      } else if (int p = Praise(t)) {
        Praised(p);
        if (std::string a = Acknowledge(t, p); !a.empty()) { replies.push_back({t, Quoted(a)}); }  //as its personality has it
      }
      if (Request(t)) { return true; }
    }
    return false;
  }
  //Questions of a kind of their own, each by its own part of the mind
  /* What scared the pigs? Not this, but what this was: The wolf blew the house down. r itself if it answers with no this */
  static bool Speaks1(uint32_t t, uint32_t w) { return t == w || (IsApp(t) && std::ranges::any_of(T(t).args, [&](uint32_t a) { return Speaks1(a, w); })); }
  //Am I tall? Yes, I am tall, said back word for word, is you are tall
  uint32_t Echoed(uint32_t t, uint32_t r) const {
    const uint32_t in = HeadIs(t, "QUESTION") && Arity(t) == 1 ? Arg(t, 1) : 0, me = W(CORE(me)), you = W(CORE(you));
    if (!in || !r || !IsApp(r, 1) || HasWh(in) || Has(in, you) || !Has(in, me) || Has(r, you)) { return r; }
    return Arg(r, 1) == in || Arg(r, 1) == Denied(in) ? Swap(r, me, you) : r;
  }
  uint32_t Unpointed(uint32_t t, uint32_t r) {
    r = Echoed(t, r);
    if (!r || !HasWh(t)) { return r; }
    for (int i = (int)facts.size() - 1; i >= 0; i--) {
      std::vector<bool> said(ents.size(), true);
      if (!facts[i].of) { continue; }
      const uint32_t v = MainVerb(facts[i].term), q = MainVerb(Arg(t, 1));
      const bool bare = T(r).k == TK::Sym && lex.InRole("pointing-one", Lower(std::string(Name(r)))) && v && q && Head(v) == Head(q) && Speaks1(facts[i].term, r);
      if (bare || Speakable(facts[i].term, said) == r) { said.assign(ents.size(), true); return Speakable(facts[i].of, said); }
    }
    return r;
  }
  bool Reply(uint32_t t, uint32_t r) { if (r == DontKnow()) { if (const uint32_t g = FoldedQ(t)) { r = g; } } if (const uint32_t g = WhoGone(t, r)) { r = g; } if (r) { replies.push_back({t, Unpointed(t, r)}); } return r; }  //to t, r: false if there's none
  void ReplyOr(uint32_t t, uint32_t r) { if (!r || r == DontKnow()) { r = FoldedQ(t); } if (const uint32_t g = WhoGone(t, r)) { r = g; } r = Unpointed(t, r); replies.push_back({t, r ? r : DontKnow()}); }  //(FOLDING)
  bool AnswerSpecial(uint32_t t, const std::string& h) {
    if (IsApp(t, 1) && NodeOf(Head(t)) == CORE(how) && Reply(t, LikeQ(t))) { return true; }  //how are dogs like wolves? (ALIKE)
    if (ThinkingQ(t) && musing) { replies.push_back({t, Quoted(musing())}); return true; }  //what are you thinking about?
    if (uint32_t who = TurnedOut(t)) {  //how did the wolf turn out? (PREDICTION)
      uint32_t r = Predict(who);
      ReplyOr(t, r);
      return true;
    }
    if (uint32_t who = FeelQ(t)) {  //how did the first pig feel? (EMOTIONS)
      uint32_t r = Felt(who);
      ReplyOr(t, r);
      return true;
    }
    if ((NodeOf(Head(t))) == CORE(how) && Arity(t) == 1 && HeadIs(Arg(t, 1), "QUESTION")) { replies.push_back({t, DontKnow()}); return true; }  //how did ...? not a fact
    if (Reply(t, ShouldQ(t))) { return true; }  //what should I eat? (CHOOSING)
    if (uint32_t who = HappenedQ(t)) { uint32_t r = HappenedTo(who); ReplyOr(t, r); return true; }  //what happened to the first house?
    if (Reply(t, WantQ(t))) { return true; }  //does a pig want to live? (KIND GOALS)
    if (Reply(t, KnowQ(t))) { return true; }  //does Mary know about birds? (KNOWLEDGE PROFILES)
    if (Reply(t, ToldTogether(t))) { return true; }  //what color was the duckling? (WHAT WAS TOLD)
    if (Reply(t, WorldQ(t))) { return true; }  //where does Mary think the marble is? (WORLDS)
    //if (uint32_t who = DoQ(t)) { uint32_t r = WhatNext(who); ReplyOr(t, r); return true; }  //what will the dog do? (WORLDS)
    if (uint32_t who = DoQ(t)) {  //what will the dog do? (WORLDS) what they're after, else what they'd do about a harm they foresee (KIND GOALS)
      uint32_t r = WhatNext(who);
      if (!r && !imagining) { r = Defend(who); }
      ReplyOr(t, r);
      return true;
    }
    if (HappenQ(t)) { uint32_t r = WhatNext(); ReplyOr(t, r); return true; }  //what will happen? (OUTCOMES)
    if (Reply(t, LikePeopleQ(t))) { return true; }
    if (Reply(t, InStories(t))) { return true; }  //did Paris fall? it did in the story (ACCOUNTS)
    if (Reply(t, AccountQ(t)) || AccountSaid(t)) { return true; }  //did that really happen? I made it up (ACCOUNTS)
    if (Reply(t, StoryQ(t))) { return true; }  //do you remember the story about the wolf? (LIFE)
    if (Reply(t, MoralSays(t))) { return true; }  //should I laugh at someone? (MORALS)
    if (Reply(t, MoralQ(t))) { return true; }  //what is the moral of the story? (MORALS)
    if (Reply(t, PurposeCan(t))) { return true; }  //can HTML change how web pages look?
    if (Reply(t, WhenQ(t))) { return true; }  //when was the air cold?
    if (Reply(t, CalledQ(t))) { return true; }  //what is the dog called?
    if (uint32_t r = CanBeQ(t); r && !byKind) { replies.push_back({t, r}); return true; }  //can a stone be cold? (WHAT A PROPERTY IS SAID OF)
    if (const uint32_t v = CanWhat(t)) { canAsked.insert(v); }  //can a house be thrown? It may ask now
    if (AnswersTie(t) || (!ents[speaker].reference && TellTie(t))) { Review(); return true; }  //the air (WHAT GOES WITH IT)
    if (Reply(t, NeedQ(t))) { return true; }  //what do I need to make the text red? (WHAT SERVES)
    if (Reply(t, ValidQ(t))) { return true; }  //is C valid C++? (VALID AS)
    if (Reply(t, WhichKinds(t))) { return true; }  //which languages use indentation? (WHICH KINDS)
    if (Reply(t, MattersQ(t))) { return true; }  //who was the most important? (WHAT MATTERS)
    if (Reply(t, EventQ(t))) { return true; }  //who did the attack? how many times did John run? (EVENTS)
    if (const uint32_t p = PlaceAsked(t)) { ReplyOr(t, OfOnes(t)); return p; }  //what is in the box? what's there now (QUESTIONS OF ONES)
    if (Reply(t, Story(t))) { return true; }  //which pig saved his brothers? what happened first?
    if (Reply(t, NeedQ(t, true))) { return true; }  //for nothing it knows of
    if (h != "QUESTION" && !ents[speaker].reference && (HeadNode(t) == CORE(where) || HeadNode(t) == CORE(when)) && AsksKinds(t)) { ReplyOr(t, OfKinds(t)); return true; }  //where do bats sleep? (QUESTIONS OF KINDS)
    if (!ents[speaker].reference && TellPair(t)) { return true; }  //when china is dropped it breaks (PAIRS)
    if ((h == "QUESTION" || h == "COMMAND") && math) {  //prove that the sum of two even numbers is even (Math.h)
      std::vector<std::string> steps = math(t);
      std::string all;
      for (const std::string& st : steps) { all += Sep(all) + st; }
      if (!all.empty()) { replies.push_back({t, Quoted(all)}); lastAct = "math"; return true; }
    }
    return false;
  }
  //Does x have a tail? As does it have tails; 0 if that's not known either
  uint32_t OneOfMany(uint32_t t) {
    const uint32_t c = MainVerb(t), x = c && IsApp(c, 2) && NodeOf(Head(c)) == CORE(having) && !HasWh(c) ? Arg(c, 2) : 0;
    if (!IsApp(x, 1) || NodeOf(Head(x)) != CORE(a)) { return 0; }
    const uint32_t many = MkApp(MkTag("PLURAL"), {Arg(x, 1)}), r = Answer(Swapped(t, x, many));
    return !r || r == DontKnow() ? 0 : Swapped(r, many, x);
  }
  //Any other question, from what's known; and a request nothing it does takes, as the question it was put as
  bool AnswerPlainly(uint32_t t, uint32_t term, const std::string& h) {
    if (h == "QUESTION") {  //asked: answered from what's known, if it's about kinds
      //if (uint32_t r = Answer(t)) { replies.push_back({t, r}); }
      uint32_t r = Answer(t);
      if (r == DontKnow()) { if (const uint32_t d = Disputed(Arg(t, 1))) { r = d; } }
      if (!r || r == DontKnow()) { if (uint32_t e = WillQ(t)) { r = e; } }  //will the wolf eat? what's expected (OUTCOMES)
      if (!r || r == DontKnow()) { if (const uint32_t o = OfOnes(t)) { r = o; } }  //which dogs are brown? (QUESTIONS OF ONES)
      if (!r || r == DontKnow()) { if (const uint32_t g = GuessQ(t)) { r = g; } }  //are swans white? those it met were (CONJECTURES)
      if (!r || r == DontKnow()) { if (const uint32_t g = FoldedQ(t)) { r = g; } }  //which tree was old? it doesn't remember which (FOLDING)
      if (const uint32_t g = WhoGone(t, r)) { r = g; }
      if (!r || r == DontKnow()) { if (const uint32_t s = Hearsay(Arg(t, 1))) { r = s; } }  //do wolves eat pigs? Mary said so
      if (!r || r == DontKnow()) { if (const uint32_t a = OneOfMany(t)) { r = a; } }  //dogs have tails: does Rex have a tail?
      if (!r || r == DontKnow()) { if (const uint32_t l = ByLikeness(t)) { r = l; } }  //a zorp is like a wolf: does it eat meat?
      if (!r || r == DontKnow()) { if (const uint32_t c = CanBeQ(t); c && !SaidOfKind(t)) { r = c; } }  //can a dog eat? animals do (WHAT ELSE CAN)
      if (!r || r == DontKnow()) { if (const uint32_t o = OfKinds(t)) { r = o; } else if (const uint32_t w = WhatOne(t)) { r = w; } else if (!r && !ents[speaker].reference && AsksKinds(t)) { r = DontKnow(); } }  //who eats foxes?
      if (!r && HasWh(t) && !ents[speaker].reference && HeardAny()) { r = DontKnow(); }  //who made the mirror? nothing told says: said so
      if (uint32_t under = 0; !r) { WhichQ(t, under); if (under) { r = DontKnow(); } }  //which languages use wings? none it knows of
      if (r) { replies.push_back({t, Unpointed(t, r)}); }
      return true;
    }
    //if (h == "COMMAND") { return true; }
    if (h == "COMMAND") {  //nothing it does takes the request: if it was asked (can you swim?), it's answered as asked (SPEECH ACTS)
      auto it = Parser::literal.find(term);
      if (it == Parser::literal.end() || !HeadIs(it->second, "QUESTION")) { return true; }
      uint32_t lt = Resultative(CanonTerm(it->second));
      uint32_t r = Answer(lt);
      if (!r || r == DontKnow()) { if (uint32_t e = WillQ(lt)) { r = e; } }
      if (r) { replies.push_back({lt, r}); }
      return true;
    }
    return false;
  }
  //Yes, no: to what it asked. term: as heard
  bool AbsorbYesNo(uint32_t t, uint32_t term) {
    if (int yes = YesNo(t); yes >= 0) {  //yes / no: to the first thing it asked that's still open (Does Tweety have wings?)
      if (Confirm* k = Confirming()) {  //Did the man give you the gift because he was tall? (MOTIVES)
        k->answer = yes;
        if (yes) { Learn(k->act, k->reason); }
        return true;
      }
      for (uint32_t w : wanted) {
        if (Strength(w, false) >= MERGE_AT || Strength(w, true) >= MERGE_AT) { continue; }
        Absorb(yes ? w : Negated(w));
        return true;
      }
      if (const uint32_t q = asked1) {  //are all swans white?
        asked1 = 0;
        uint32_t k = 0, claim = 0;
        Share sh;
        bool many = false;
        if (AsksGuess(q, k, claim, sh, many)) { Absorb(yes ? Arg(q, 1) : ManySo(W(CORE(some)), k, claim, true)); }
        return true;
      }
      for (const Base b : bases) { if (b == basesAsked) { basesAsked = Base(); SettleBase(b, yes); return true; } }  //can any physical thing be cold?
      if (const Fact* f = Unlikely1()) { Vouch(f->term, yes); return true; }  //did the dog really talk? (ACCOUNTS)
      if (!yes && IsApp(term) && tree.SenseReg(T(Head(term)).s) == CORE(sarcastic)) { Disbelieve(); }  //yeah right (as heard: its word): not believed (ATTITUDE)
      return true;
    }
    return false;
  }
  //Clauses said together: rules, purposes, causes, one and another. False: it is one clause
  bool AbsorbJoined(uint32_t t) {
    if (BranchNodeOf(Head(t)) == CORE(interjection) && Arity(t) == 1) { Absorb(Arg(t, 1)); return true; }  //yes, the dog ran
    if (IsRule(t)) { AddRule(t); return true; }  //if a bird has wings, it can fly (before and-clauses: if is a conjunction)
    if (IsApp(t, 2) && (NodeOf(Head(t))) == CORE(if_and_only_if)) {  //both ways: x is even iff x is divisible by two
      uint32_t i = W(CORE(if_));
      AddRule(MkApp(i, {Arg(t, 1), Arg(t, 2)}));
      AddRule(MkApp(i, {Arg(t, 2), Arg(t, 1)}));
      return true;
    }
    if (NodeOf(Head(t)) == CORE(in_order_to) && Arity(t) == 2) {  //the wolf came to eat the pig: he came, wanting to eat it, and that's why
      size_t n0 = absorbed.size();
      const std::map<uint32_t, int> before = roles;  //the villagers ran to help him: one sentence, him by the one before it
      Absorb(Arg(t, 1));
      const std::map<uint32_t, int> own = std::exchange(roles, before);
      struct Then { std::map<uint32_t, int>& r; const std::map<uint32_t, int>& to; ~Then() { r = to; } } then{roles, own};
      const std::vector<uint32_t> did(absorbed.begin() + n0, absorbed.end());
      bool neg = false;
      uint32_t aim = Arg(t, 2);
      if (uint32_t who = did.empty() ? 0 : Agent(Untensed(did[0], neg))) { aim = Swap(aim, Agent0(aim), Ref(who)); }  //whoever did it
      uint32_t want = MkApp(W(CORE(wanting)), {Agent0(aim), aim});
      neg = false;
      if (HeadIs(Arg(t, 1), "PAST")) { want = MkApp(MkTag("PAST"), {want}); } else { want = Present(want); }
      Untensed(Arg(t, 1), neg);
      if (neg || did.empty()) { return true; }  //did not come to eat it: no want told
      n0 = absorbed.size();
      Absorb(want);
      for (uint32_t d : did) { for (size_t i = n0; i < absorbed.size(); i++) { causes.push_back({d, {absorbed[i]}}); Learn(d, absorbed[i]); } }
      Review();
      return true;
    }
    if (BranchNodeOf(Head(t)) == CORE(conjunction) && tree.Name(NodeOf(Head(t))) == "so" && ((Arity(t) == 2 && Name(Arg(t, 1)) == "_") || Arity(t) == 1) && IsClause(Arg(t, Arity(t)))) {  //the porridge was hot. So they went for a walk: because of it
      const std::vector<const Fact*> before = Events();
      const uint32_t why1 = before.empty() || before.back()->line != line ? 0 : before.back()->term;
      size_t n0 = absorbed.size();
      Absorb(Arg(t, Arity(t)));
      if (why1) { for (size_t i = n0; i < absorbed.size(); i++) { causes.push_back({absorbed[i], {why1}}); Learn(absorbed[i], why1); } Review(); }
      return true;
    }
    if (Term j = IsApp(t, 1) && BranchNodeOf(Head(t)) == CORE(adverb) ? T(Arg(t, 1)) : Term(); j.k == TK::App && NodeOf(j.args[0]) == CORE(and_) && IsClause(Arg(t, 1))) {  //soon the net broke and the lion was free: two facts
      std::vector<uint32_t> cs(j.args.begin() + 1, j.args.end());
      cs[0] = MkApp(Head(t), {cs[0]});
      Absorb(MkApp(j.args[0], cs));
      return true;
    }
    if (BranchNodeOf(Head(t)) == CORE(conjunction) && Arity(t) == 1 && IsClause(Arg(t, 1))) { Absorb(Arg(t, 1)); return true; }  //But he was kind: said on from before
    if ((NodeOf(Head(t))) == CORE(because) && Arity(t) == 2 && Name(Arg(t, 1)) == "_" && IsClause(Arg(t, 2))) { Absorb(Arg(t, 2)); return true; }  //because he is kind: an answer to why (MOTIVES: Resolve)
    if (std::string cj = tree.Name(NodeOf(Head(t))); BranchNodeOf(Head(t)) == CORE(conjunction) && (cj == "because" || cj == "so") && Arity(t) == 2 && IsClause(Arg(t, 1)) && IsClause(Arg(t, 2))) {
      size_t n0 = absorbed.size();
      Absorb(Arg(t, 1));  //the pig ran because the wolf came: both told, and the second why the first (CHANGES)
      std::vector<uint32_t> a(absorbed.begin() + n0, absorbed.end());
      size_t n1 = absorbed.size();
      telling = cj == "because";
      Absorb(Arg(t, 2));  //because you are lazy and the salad needs preparing: each clause a cause
      telling = false;
      std::vector<uint32_t> b(absorbed.begin() + n1, absorbed.end());
      if (cj == "so") { std::swap(a, b); }
      if (cj == "because") { for (uint32_t e : a) { for (uint32_t r : b) { Learn(e, r); } } }  //he gave me a gift because he is kind (MOTIVES)
      if (!a.empty() && !b.empty()) {
        for (uint32_t e : a) { causes.push_back({e, b}); }
        Review();
      }
      return true;
    }
    if (BranchNodeOf(Head(t)) == CORE(conjunction) && IsClause(t)) {
      Term x = T(t);
      if (uint32_t s = Arity(t) >= 2 && !asking ? SharedSubject(t) : 0) {  //a mouse ran and woke him: one mouse
        uint32_t id = RefId(Resolve(s));
        if (id) {
          bind[s] = id;
          for (int i = 1; i < x.args.size(); i++) { Absorb(x.args[i]); }
          bind.erase(s);
          return true;
        }
      }
      bool all = true;
      for (int i = 1; i < x.args.size(); i++) { all &= IsClause(x.args[i]); }
      if (all) { for (int i = 1; i < x.args.size(); i++) { Absorb(x.args[i]); } return true; }
    }
    return false;
  }
  /* LEVELING: how often, or that it can, said over a doing with more said of it (often(in(sleeping(PLURAL(bat)), caves))) is how many do:
     PRESENT(in(sleeping(many(PLURAL(bat))), caves)); also, in among them, is taken off. t if it isn't of a kind */
  static uint32_t Leveled(uint32_t t) {
    struct Over { uint32_t head, with; };  //what's said over the doing: from outside in
    std::vector<Over> over;
    uint32_t x = t, how = 0;
    bool now = false, can = false, may = false;
    for (Share w; IsApp(x);) {
      const uint32_t h = NodeOf(Head(x));
      if (HeadIs(x, "PRESENT") && Arity(x) == 1) { now = true; }
      else if (Beside(x)) { over.push_back({Head(x), Arg(x, 2)}); }
      else if (Arity(x) != 1) { break; }
      else if (h == CORE(not_)) { return t; }  //most dogs can not fly: not that few can
      else if (h == CORE(can) && !how) { how = Head(x); can = true; }
      else if (Name(Head(x)) == "may" && !how) { how = W(CORE(can)); can = may = true; }  //a bag may have handles: some do
      else if (BranchNodeOf(Head(x)) != CORE(adverb)) { break; }
      else if (h == CORE(also) || tree.Is(h, CORE(linking))) { may = true; }
      else if (ShareOf(Head(x), w)) { if (how) { return t; } how = Head(x); }
      else { over.push_back({Head(x), 0}); }
      x = Arg(x, 1);
    }
    if ((!now && !can) || !IsApp(x) || !IsVerb(Head(x))) { return t; }
    const bool done = Arity(x) >= 2 && Name(Arg(x, 1)) == "_";
    const uint32_t sub = Arg(x, done ? 2 : 1);
    if (over.empty() && how && !may && IsApp(sub)) { return t; }  //with nothing more said: Quantified
    if (Share w; how && T(sub).k == TK::Sym && NodeOf(sub) && IsNoun(NodeOf(sub)) && !IsName(sub)) {  //people can eat pumpkins: some people do; glass is mostly made of sand
      ShareOf(how, w);
      Term y = T(x);
      std::vector<uint32_t> as(y.args.begin() + 1, y.args.end());
      as[done] = w.All() ? sub : MkApp(ShareWord(w), {sub});
      x = MkApp(y.args[0], as);
    } else if (how) {
      x = Quantified(Present(MkApp(how, {x})));
      if (!HeadIs(x, "PRESENT") || HeadIs(Arg(x, 1), "not")) { return t; }
      x = Arg(x, 1);
    }
    for (size_t i = over.size(); i-- > 0;) { x = over[i].with ? MkApp(over[i].head, {x, over[i].with}) : MkApp(over[i].head, {x}); }
    return Present(x);
  }
  //Wool is used to make shirts: it's for making them, not what the wool wants
  static uint32_t Purposed(uint32_t t) {
    if ((IsApp(t, 2) && IsPreposition(NodeOf(Head(t))) && IsApp(Arg(t, 1))) || (IsApp(t, 1) && BranchNodeOf(Head(t)) == CORE(adverb))) {  //in Europe, bowls are used to hold food
      const uint32_t in = Purposed(Arg(t, 1));
      return in == Arg(t, 1) ? t : CanonTerm(Arity(t) == 1 ? MkApp(Head(t), {in}) : MkApp(Head(t), {in, Arg(t, 2)}));
    }
    if (NodeOf(Head(t)) != CORE(in_order_to) || Arity(t) != 2 || !IsApp(Arg(t, 2))) { return t; }
    const uint32_t act = Arg(t, 2);
    uint32_t u = Arg(t, 1);
    while (IsApp(u) && NodeOf(Head(u)) != CORE(using_) && (IsTagSym(Head(u)) || Beside(u) || Arity(u) == 1)) { u = Arg(u, 1); }
    if (!IsApp(u, 2) || NodeOf(Head(u)) != CORE(using_) || Name(Arg(u, 1)) != "_" || !IsVerb(Head(act)) || Arity(act) < 1 || Arg(act, 1) != Arg(u, 2)) { return t; }
    return CanonTerm(Swap(Arg(t, 1), u, MkApp(W(CORE(for_)), {u, MkApp(MkTag("GERUND"), {DoneBy(act, T(u).args[1])})})));
  }
  //One clause: what it says of someone, or of a kind
  //What t says of kinds in general, as it would be taken in; 0 if it's of anything else
  uint32_t InKinds(uint32_t t) {
    t = Leveled(TheKind(Purposed(Impersonal(NoObject(Attuned(Resultative(CanonTerm(Additive(t)))))))));
    if (const uint32_t q = Quantified(t)) { t = q; }
    return IsClause(t) && (Generic(t) || MassSaid(t)) ? t : 0;
  }
  //Snow is a form of ice: of a stuff whole, as a reference work says it (someone's: the milk is cold is theirs)
  static bool MassSaid(uint32_t t) {
    if (!HeadIs(t, "PRESENT")) { return false; }
    uint32_t s = Subject(t);
    if (Share w; IsApp(s, 1) && ShareOf(Head(s), w)) { s = Arg(s, 1); }  //some people eat pumpkins
    while (IsApp(s, 1) && (BranchNodeOf(Head(s)) == CORE(noun) || BranchNodeOf(Head(s)) == CORE(adjective)) && !tree.Is(NodeOf(Head(s)), CORE(denying))) { s = Arg(s, 1); }  //coconut oil
    const uint32_t n = T(s).k == TK::Sym && T(s).s ? NodeOf(s) : 0;
    return n && IsNoun(n) && !IsName(s);
  }
  //Mary was a doctor and teacher, a doctor and a teacher: each of them. {} if t isn't several things someone is (a red and white hat is one)
  static std::vector<uint32_t> EachIs(uint32_t t) {
    const uint32_t c = Tense(t) && IsApp(t, 1) ? Arg(t, 1) : 0;
    if (!IsApp(c, 2) || HeadNode(c) != CORE(being)) { return {}; }
    const uint32_t p = Arg(c, 2), det = IsApp(p, 1) && NodeOf(Head(p)) == CORE(a) ? Head(p) : 0, all = det ? Arg(p, 1) : p;
    if (!IsApp(all) || NodeOf(Head(all)) != CORE(and_)) { return {}; }
    std::vector<uint32_t> out, kinds;
    for (int i = 1; i <= Arity(all); i++) {
      const uint32_t x = Arg(all, i);
      uint32_t k = x;
      while (IsApp(k, 1)) { k = Arg(k, 1); }
      const uint32_t kn = T(k).k == TK::Sym ? NodeOf(k) : 0;
      if (T(k).k != TK::Sym || (kn ? !IsNoun(kn) : IsName(k) || !(det || IsApp(x))) || IsIn(k, kinds) || RefId(x)) { return {}; }  //(a teacher, a word not known: a kind when it's said as one)
      kinds.push_back(k);
      const uint32_t a = det || T(x).k == TK::Sym ? MkApp(W(CORE(a)), {x}) : x;  //a French doctor and teacher
      out.push_back(MkApp(Head(t), {MkApp(Head(c), {Arg(c, 1), a})}));
    }
    return out;
  }
  //Someone called something has it for a name: the dog is called Rex
  void NameCalled(uint32_t r) {
    bool n = false;
    const uint32_t c = r ? Untensed(r, n) : 0, v = c ? HeadNode(c) : 0, id = IsApp(c, 3) ? RefId(Arg(c, 3)) : 0;
    if (n || !id || (v != CORE(calling) && v != CORE(naming)) || Name(Arg(c, 1)) != "_" || !IsName(Arg(c, 2)) || ents[id].name || ents[id].plural || ents[id].Kind() == CORE(story)) { return; }
    ents[id].name = Arg(c, 2);
  }
  //what is the dog called? The dog is called Rex. 0 if it isn't asked
  uint32_t CalledQ(uint32_t t) {
    const uint32_t q = HeadIs(t, "QUESTION") ? Arg(t, 1) : 0, c = q && Tense(q) && IsApp(q, 1) ? Arg(q, 1) : 0, v = IsApp(c, 3) ? HeadNode(c) : 0;
    if ((v != CORE(calling) && v != CORE(naming)) || Name(Arg(c, 1)) != "_" || !IsWhWord(Arg(c, 2)) || IsApp(Arg(c, 2))) { return 0; }
    struct Asks { bool& b; ~Asks() { b = false; } } asks{asking = true};
    const uint32_t id = RefId(Resolve(Arg(c, 3)));
    if (!id || id >= ents.size() || !ents[id].name || ents[id].Kind() == CORE(story)) { return 0; }
    return MkApp(Head(q), {MkApp(Head(c), {Arg(c, 1), ents[id].name, Arg(c, 3)})});
  }
  void AbsorbClause(uint32_t t) {
    if (const std::vector<uint32_t> each = EachIs(t); !each.empty()) { for (uint32_t x : each) { AbsorbClause(x); } return; }
    if (std::vector<uint32_t> more; const uint32_t less = Examples(t, more)) {  //animals such as mice (ALIKE)
      t = less;
      for (uint32_t x : more) { AbsorbClause(x); }
    }
    t = NoObject(t);  //Pingu has no wings: doesn't have wings
    t = Impersonal(t);  //it rains: it is raining
    if (const uint32_t l = Leveled(t); l != t && Generic(l)) { t = l; }  //bats often sleep in caves => many bats do
    if (uint32_t q = Quantified(t)) { t = q; }  //a dog is sometimes a tool => some dogs are tools
    if (!IsClause(t)) { return; }  //a fragment: nothing said of anything
    changing = false;
    t = Unchange(t, changing);  //awake now (CHANGING)
    if (TeachLike(t)) { t = Learned(t); }  //a zorp is like a wolf (ALIKE)
    if (!ents[speaker].reference && ToldOpening(t)) { for (uint32_t part : Atoms(t)) { Add(part, true); } return; }  //fairy tales often begin with once upon a time
    t = MadeUpKind(t);
    bool gen = Generic(t) || (ents[speaker].reference && MassSaid(t));
    if (gen) {  //a zorp is a tool for cutting wood: two beliefs, each with its own evidence
      if (MadeUp(line) && !ents[speaker].reference && !asThem && !imagining && lines[line].story) { Conjecture(t); return; }  //foxes eat hens, a tale says (ACCOUNTS)
      for (uint32_t part : Atoms(t)) { Add(part, true); }
      Define(t);  //a puppy is a young dog (KINDS BY WHAT THEY ARE)
      return;
    }
    Opens(t);  //once upon a time: a story's own timeline
    t = Unhedged(t, hedge);  //the wolf was probably hungry: said less than sure (HEDGES)
    Implied(t);
    const std::vector<std::string> opened = Openings(t);
    uint32_t r = Add(t, false);
    if (!opened.empty() && !ents[speaker].reference) { for (Fact& f : facts) { if (f.term == r && f.Heard()) { f.opens = opened.back(); } } }
    if (r && !ents[speaker].reference) { TaleTold(r); }
    hedge = 1;
    changing = false;
    last = r;
    if (r) { absorbed.push_back(r); }
    if (pointedTo) { for (Fact& f : facts) { if (f.term == r && r != pointedTo) { f.of = pointedTo; } } }
    pointedTo = 0;
    NameCalled(r);
    if (r && speaker == listener && speaker != SELF && !ents[speaker].reference && !imagining) { Hint(t, r); }  //it's cold in here: close the window (HINTS)
    Roles(r);
    if (!ReportKinds(t, r)) { Report(r); }  //John says the dog ran: John's word for it
    if (r && !imagining) { WondersTold(r); }  //the box has apples in it (WHAT'S ASKED OF A KIND)
    if (uint32_t at = 0; r && NoneOf(r, at)) { Outrank(); }  //there was no wolf: nor was it chasing anything (TRUST)
    Allege();   //an alleged thief: accused
    Shift();    //a former teacher: was one
  }

  /******************** ACCOUNTS ***********************/
  /* Everything heard is an account: someone tells it, and says it was so (Line.claim 1), that it's made up (-1: said to be, or opened like
     a tale), or neither (0). What ends a story (the end) goes back to this mind's life.
       departs    what goes against what's known: done there by one of a kind that doesn't (Departs: a pig talked, which only people were heard
                  to). A tale's are its own exceptions: pigs talk there. Told as life, it's not taken as what pigs do, and asked about: Did the
                  pig really talk? Yes: so it was (vouched); no: it's a made-up story's then (Aside1)
       inward     a story's world is the real one but for what it says: kinds are what they are there too, and what it says of them is so
                  while it's told (BeingTold)
       outward    each claim alone: a kind it tells of is only its word (Conjecture: The story says that foxes eat hens.), nothing if it's
                  against what's known, or known already; what it did itself says nothing of its kind (Did); a lesson is kept (MORALS)
       versions   a real one in a tale is the tale's version (Entity.version): Paris fell there, and not here (InStories says where)
     What someone else says of kinds is their word, no more: do wolves eat pigs? Mary said that wolves eat pigs. (ReportKinds, Hearsay)
     PROBLEM: what stories taught of motives and what follows what (MOTIVES, PAIRS) goes out as if it had happened
     PROBLEM: a story told of without once upon a time (Mary told me a story. A dog ...) is told as this mind's life till it's asked about */
  std::set<uint32_t> vouched;  //facts said to be really so
  static constexpr float TALE_W = 0.5f;      //how much a tale's word on kinds counts for, of its teller's
  static constexpr float PEOPLE_ONLY = 10;   //heard of people so often and of no other animal: what people do
  static constexpr float LIFELESS = 0.03;  //...with fewer than this of the times of lifeless things, which may be misheard
  bool MadeUp(int l) const { return l > 0 && l < (int)lines.size() && lines[l].claim < 0; }
  bool So(int l) const { return !l || (l < (int)lines.size() && (lines[l].real || lines[l].claim > 0)); }
  //The made-up story all t speaks of is in, 0 if none, or someone else is in it too
  int StoryOnly(uint32_t t) const {
    int l = 0;
    bool out = false;
    ForRefs(t, [&](uint32_t id) {
      const int at = id >= FIRST_THING && id < ents.size() && MadeUp(ents[id].line) ? ents[id].line : 0;
      out |= !at || (l && at != l);
      l = at;
    });
    return out ? 0 : l;
  }
  /* Is doing v something only people were heard to do, often enough to tell (talking, building)? Not what lifeless things do too (falling,
     dying), nor what the mind takes anyone alive to do: want (KIND GOALS), see and hear what's by them (PRESENCE). animal itself is he or
     she, and says nothing */
  static bool OfPeople(uint32_t v) {
    if (v == CORE(wanting) || v == CORE(seeing) || v == CORE(hearing)) { return false; }
    std::map<uint32_t, float> got;
    tree.HeardAt(v, 0, got);
    std::map<uint32_t, float> to;  //what it's done to: a house built was misheard
    tree.HeardAt(v, 1, to);
    float who = 0, all = 0, lifeless = 0;
    for (const auto& [x, n] : got) {
      all += n;
      if (tree.IsAnc(x, CORE(person))) { who += n; }
      else if (x != CORE(animal) && tree.Is(x, CORE(animal))) { return false; }
      else if (!tree.Is(x, CORE(animal)) && Lifeless(x) && !(to.contains(x) && to[x] > n)) { lifeless += n; }
    }
    return who >= PEOPLE_ONLY && lifeless < LIFELESS * all;
  }
  static bool Lifeless(uint32_t k) { return !tree.Is(k, CORE(animal)) && (tree.Is(k, CORE(physical_thing)) || tree.Is(k, CORE(place)) || tree.Is(k, CORE(physical_object))); }
  //Does told fact f go against what's known of its kind?
  bool Departs(const Fact& f) const { return f.odd && f.Heard() && f.sure.Believed() && !vouched.contains(f.term); }
  /* What's told of one is against what's expected of its kind (Odd) when any of what's known of kinds says it isn't so:
       doings     only people were heard to do it (a cat talked), or its kind can't (a stone slept)
       told       what's known of the kind itself says none do, or are (a penguin flew) (Unlikely2)
       qualities  it's the opposite of what they all are (AgainstKind). What can't be said of such a thing (the game was cold) or done to it (ate a house), is asked about on its own: what goes with it
       how much   an age, a size, a speed outside what its kind ever has; anything done for longer than one lives (a man 900 years old, who
                  slept for 300 years); more than what it's compared with ever is (a mouse bigger than a house) (OutOfRange)
       where      in something too small to hold it (a house in a box) (TooBigFor) */
  bool Odd(const Fact& f) const { return !f.generic && (OddDoing(f) || Unlikely2(f) || AgainstKind(f) || OutOfRange(f) || TooBigFor(f)); }
  //The kind something told of is, a person if it's only named; 0 not known, or it's one that isn't really that (a toy dog)
  uint32_t KindFor(uint32_t id) const {
    if (id < FIRST_THING || id >= ents.size() || ents[id].plural || DenyOf(id)) { return 0; }
    return ents[id].Kind() ? ents[id].Kind() : ents[id].name ? CORE(person) : 0;
  }
  //What's told of its kind says otherwise: a penguin flew, and no penguins fly
  static constexpr float KNOWN_NOT = 0.5f;
  bool Unlikely2(const Fact& f) const {
    bool neg = false, near = false;
    const uint32_t c = Event(f.term, neg, near), who = c && Arity(c) ? RefId(Arg(c, 1)) : 0, k = KindFor(who);
    if (!k || neg || near || Ahead(f.term)) { return false; }
    std::vector<uint32_t> as;
    for (int i = 1; i <= Arity(c); i++) { as.push_back(Arg(c, i)); }
    as[0] = MkApp(W(CORE(a)), {NodeWord(k)});
    const uint32_t said = MkApp(Head(c), as);
    if (IsVerb(Head(c)) && Arity(c) == 1) {  //flying(_)
      const Prior p = Known(Present(said));
      return p.opp >= KNOWN_NOT && p.sup <= 0 && !p.clash;
    }
    return false;
  }
  //A quality all of its kind have the opposite of
  bool AgainstKind(const Fact& f) const {
    bool neg = false;
    const uint32_t c = Untensed(f.term, neg), k = IsApp(c, 2) && NodeOf(Head(c)) == CORE(being) ? KindFor(RefId(Arg(c, 1))) : 0, q = k ? NodeOf(Arg(c, 2)) : 0;
    if (!q || neg || !IsAdjective(q)) { return false; }
    //if (tree.Applies(q, k) == 0) { return !tree.Through(k, q, 0, g); }  //the game was cold: asked what of it is (WHAT GOES WITH IT), not whether
    for (uint32_t a : tree.Lineage(k)) {
      for (const Link& l : tree.nodes[a].also) { if (l.IsKind() && l.share.All() && l.sure.Believed() && Opposed(q, l.parent)) { return true; } }
    }
    return false;
  }
  //How much of something, outside what its kind ever has
  bool OutOfRange(const Fact& f) const {
    std::vector<uint32_t> at;
    bool neg = false;
    const uint32_t c = Peeled(Untensed(f.term, neg), at), in = Tense(c) ? Untensed(c) : c;  //for(PAST(living(@3)), 900(PLURAL(year)))
    const uint32_t who = IsApp(in) && Arity(in) ? RefId(Arg(in, 1)) : 0, k = KindFor(who);
    if (!k || neg || Ahead(f.term)) { return false; }
    Prop has, out;
    std::string key;
    if (IsApp(in, 2) && NodeOf(Head(in)) == CORE(being) && Folded(Arg(in, 2), key, [&](Prop& r) { return Measure(k, key, r); }, out) && Measure(k, key, has)) {
      if (out.lo > has.hi || out.hi < has.lo) { return true; }
    }
    for (uint32_t p : at) {
      Amount a;
      if (!tree.Flag(NodeOf(Head(p)), "duration") || !Context::Quantity(Arg(p, 1), a) || !Living(k) || !Measure(k, "age", has)) { continue; }
      if (a.lo > has.hi) { return true; }  //no one does anything for longer than they live
    }
    return false;
  }
  //In something smaller than it ever is
  bool TooBigFor(const Fact& f) const {
    uint32_t pl = 0;
    bool neg = false;
    const uint32_t id = Ahead(f.term) ? 0 : Puts(Untensed(f.term, neg), pl, neg), k = KindFor(id), at = pl && NodeOf(Head(pl)) == CORE(in) ? KindFor(RefId(Arg(pl, 1))) : 0;
    Prop x, y;
    return k && at && !neg && MeasureRef(id, "size", x) && Measure(at, "size", y) && x.lo > y.hi;
  }
  bool OddDoing(const Fact& f) const {  //as it's told: before hearing it counts for what its kind does
    if (f.generic) { return false; }
    bool neg = false, near = false;
    const uint32_t c = Event(f.term, neg, near), v = c ? NodeOf(Head(c)) : 0, who = c ? Agent(c) : 0, k = who >= FIRST_THING && who < ents.size() ? ents[who].Kind() : 0;
    TypeTree::Tie g;  //(John ate a house: asked what of it he ate, WHAT GOES WITH IT)
    if (!v || neg || near || !k || ents[who].name || !tree.IsVerbConcept(v) || tree.IsAnc(k, CORE(person))) { return false; }
    if (tree.Applies(v, k, 0) == 0) { return !tree.Through(k, v, 0, g); }  //a stone slept
    return (tree.Is(k, CORE(animal)) || Lifeless(k)) && OfPeople(v) && HeardOf(v, k, 0) <= 0;
  }
  std::vector<uint32_t> Departures(int l, int after = 0) const {
    std::vector<uint32_t> out;
    for (const Fact& f : facts) { if (f.line == l && f.when > after && Departs(f)) { AddNew(out, f.term); } }
    return out;
  }
  /* Departures go together: two kinds or more doing what only people do, and the animals of that telling are like people. One of them that
     wasn't told of can probably do such things too */
  bool LikePeople(int l) const {
    std::vector<uint32_t> ks;
    for (const Fact& f : facts) {
      bool neg = false, near = false;
      const uint32_t c = f.line == l && Departs(f) ? Event(f.term, neg, near) : 0;
      if (c && OfPeople(NodeOf(Head(c))) && tree.Is(ents[Agent(c)].Kind(), CORE(animal))) { AddNew(ks, ents[Agent(c)].Kind()); }
    }
    return ks.size() >= 2;
  }
  uint32_t LikePeopleQ(uint32_t t) {  //can the wolf talk?
    const uint32_t in = HeadIs(t, "QUESTION") && Arity(t) == 1 ? Arg(t, 1) : 0;
    if (!in || HasWh(in) || Unmodal(in) == in || Ability(in)) { return 0; }
    asking = true;
    const uint32_t r = Resolve(Unmodal(in));
    asking = false;
    bool neg = false;
    const uint32_t c = Untensed(r, neg), who = c && IsApp(c) ? RefId(Arg(c, 1)) : 0;
    if (neg || who < FIRST_THING || who >= ents.size() || !ents[who].line || !OfPeople(NodeOf(Head(c))) || !tree.Is(ents[who].Kind(), CORE(animal)) || !LikePeople(ents[who].line)) { return 0; }
    return Probably(Said1(Resolve(in)));
  }
  //The latest of this mind's life that goes against what's known, not yet settled; nullptr if none
  const Fact* Unlikely1() const {
    const Fact* out = nullptr;
    for (const Fact& f : facts) { if (!f.line && Departs(f)) { out = &f; } }
    return out;
  }
  static uint32_t Really(uint32_t t) { return IsApp(t, 1) && Tense(t) ? MkApp(Head(t), {MkApp(W(CORE(really)), {Arg(t, 1)})}) : t; }
  static uint32_t Unreally(uint32_t t) {
    if (!IsApp(t)) { return t; }
    if (IsApp(t, 1) && NodeOf(Head(t)) == CORE(really)) { return Unreally(Arg(t, 1)); }
    std::vector<uint32_t> as;
    for (int i = 1; i <= Arity(t); i++) { as.push_back(Unreally(Arg(t, i))); }
    return MkApp(Head(t), as);
  }
  //It was so, or it was made up, and what it's told with then too
  void Vouch(uint32_t t, bool so) { if (so) { vouched.insert(t); } else { Aside1(t); } }
  void EndStory() {  //the end
    if (!line) { return; }
    if (!Departures(line).empty()) { Turned(OpenedWith(line), true, 0.5f); }  //one more that wasn't of the real world, for all anyone said
    line = lines[line].parent;
    Review();
  }
  //Is source the made-up story being told? In it, what it says is so (inward)
  bool BeingTold(uint32_t source) const { return line && source && lines[line].story == source && MadeUp(line); }
  //Fact t of this mind's life was made up: it's a story's, with all that's told of those in it
  void Aside1(uint32_t t) {
    std::set<uint32_t> in;
    const auto thing = [&](uint32_t id) { return id >= FIRST_THING && id < ents.size() && !ents[id].name && !ents[id].bond && !ents[id].reference; };
    ForRefs(t, [&](uint32_t id) { if (thing(id)) { in.insert(id); } });
    std::set<size_t> go;
    for (bool more = true; more;) {
      more = false;
      for (size_t i = 0; i < facts.size(); i++) {
        const Fact& f = facts[i];
        bool of = false;
        ForRefs(f.term, [&](uint32_t id) { of |= in.contains(id); });
        if (f.line || f.generic || !of || !go.insert(i).second) { continue; }
        more = true;
        ForRefs(f.term, [&](uint32_t id) { if (thing(id)) { in.insert(id); } });
      }
    }
    Line l;
    l.name = "story " + std::to_string(lines.size());
    l.real = false;
    l.from = now;
    l.claim = -1;
    lines.push_back(l);
    for (size_t i : go) { facts[i].line = lines.size() - 1; }
    for (uint32_t id : in) { ents[id].line = lines.size() - 1; }
    Review();
  }
  //What a tale says of kinds: its word, counting for little; nothing where it's known, one way or the other
  void Conjecture(uint32_t t) {
    const uint32_t was = std::exchange(speaker, lines[line].story);
    const float sure = std::exchange(hedge, TALE_W);
    for (uint32_t part : Atoms(t)) { Add(part, true); }
    speaker = was;
    hedge = sure;
  }
  //Mary told me that wolves eat pigs: her word for it, as sure as she's trusted by one who is. t: as said, r: as resolved
  bool ReportKinds(uint32_t t, uint32_t r) {
    const uint32_t c = Tense(t) ? Arg(t, 1) : 0, v = IsApp(c) ? NodeOf(Head(c)) : 0, rc = r && Tense(r) ? Arg(r, 1) : 0;
    if (!v || !tree.Is(v, CORE(saying)) || Arity(c) < 2 || !IsApp(rc)) { return false; }
    const uint32_t claim = Arg(c, Arity(c)), who = RefId(Arg(rc, 1));
    if (!IsClause(claim) || !Generic(claim) || !who || who == speaker) { return false; }
    const float sure = std::exchange(hedge, hedge * TrustOf(speaker).lo);
    const uint32_t was = std::exchange(speaker, who);
    for (uint32_t part : Atoms(claim)) { Add(part, true); }
    speaker = was;
    hedge = sure;
    return true;
  }
  //Do wolves eat pigs? Mary said so, and nothing else says
  uint32_t Hearsay(uint32_t t) {
    if (HasWh(t)) { return 0; }
    bool neg = false;
    const uint32_t in = InKinds(t), k = in ? Positive(Atoms(in)[0], neg) : 0;
    for (const Fact& f : facts) {
      if (!k || !f.generic || (f.term != k && Learned(f.term) != k) || f.just.empty() || f.sure.Believed()) { continue; }  //hens: a word not known then
      const Just& j = f.just[0];
      if (f.just.size() == 1 && j.source != speaker) { return SaidBy(j.source, j.against != neg ? Denied(t) : t); }
    }
    return 0;
  }
  uint32_t InTheStory(uint32_t t) { return MkApp(W(CORE(in)), {t, MkApp(W(CORE(the)), {W(CORE(story))})}); }
  //Did Paris fall? Its version did, in a story, or someone else of its name
  uint32_t InStories(uint32_t t) {
    const uint32_t in = HeadIs(t, "QUESTION") && Arity(t) == 1 ? Arg(t, 1) : 0;
    if (!in || HasWh(in) || MadeUp(line)) { return 0; }
    asking = true;
    const uint32_t r = Resolve(in);
    asking = false;
    if (Like(r)) { return 0; }  //the real one
    for (uint32_t id = ents.size(); id-- > FIRST_THING;) {
      if (!ents[id].name || !MadeUp(ents[id].line)) { continue; }
      uint32_t of = 0;
      ForRefs(r, [&](uint32_t x) { if (x != id && x < ents.size() && ents[x].name == ents[id].name) { of = x; } });
      const Fact* f = of ? Like(Swap(r, Ref(of), Ref(id))) : nullptr;
      std::vector<bool> said(ents.size(), true);
      if (f && f->sure.Believed()) { return InTheStory(Speakable(f->term, said)); }
    }
    return 0;
  }
  /* What t says or asks is so, or made up, of an account: line its timeline, event the one thing told it's of (0: all of it), so what's
     said of it. false if it's of nothing told */
  struct Account { int line = 0; const Fact* event = nullptr; int so = 0; bool story = false; };
  //The word w that t is said with, 0 if none: up, of up(PAST(making(I, it)))
  static uint32_t UpIn(uint32_t t, const std::string& w) {
    if (!IsApp(t)) { return 0; }
    if (T(Head(t)).k == TK::Sym && T(Head(t)).s && Lower(tree.Spell(T(Head(t)).s)) == w) { return Head(t); }
    for (uint32_t a : T(t).args) { if (const uint32_t u = UpIn(a, w)) { return u; } }
    return 0;
  }
  bool OfAccount(uint32_t t, Account& a) {
    uint32_t x = t;
    bool neg = false, up = false, really = false;
    const std::string both = CORE(making_up) ? tree.Name(CORE(making_up)) : "";
    const uint32_t upword = both.empty() ? 0 : UpIn(t, both.substr(both.find(' ') + 1));
    while (IsApp(x, 1)) {  //the tense, not, really and up, in whatever order
      if (HeadIs(x, "PAST") || HeadIs(x, "PRESENT")) { x = Arg(x, 1); }
      else if (NodeOf(Head(x)) == CORE(not_)) { neg = !neg; x = Arg(x, 1); }
      else if (NodeOf(Head(x)) == CORE(really)) { really = true; x = Arg(x, 1); }
      else if (Head(x) == upword) { up = true; x = Arg(x, 1); }  //made it up: round the object
      else { break; }
    }
    if (!IsApp(x)) { return false; }
    const uint32_t v = NodeOf(Head(x));
    uint32_t of = 0;
    if ((v == CORE(making_up) || (up && v == CORE(making))) && Arity(x) == 2) { of = Arg(x, 2); up = true; }
    else if (v == CORE(happening) && Arity(x) == 1) { of = Arg(x, 1); }
    else if (v == CORE(being) && Arity(x) == 2) {
      uint32_t q = Arg(x, 2);
      if (IsApp(q, 1) && NodeOf(Head(q)) == CORE(not_)) { neg = !neg; q = Arg(q, 1); }
      const uint32_t in = IsApp(q, 1) && Definiteness(Head(q)) == 'i' ? Arg(q, 1) : 0;  //a true story
      if (in && IsApp(in, 1) && NodeOf(Arg(in, 1)) == CORE(story) && NodeOf(Head(in)) == CORE(true_)) { of = Arg(x, 1); a.story = true; }
      else if (in && (Fictional(NodeOf(in)) || (IsApp(in, 1) && IsStory(NodeOf(Arg(in, 1))) && NodeOf(Head(in)) == CORE(fictional)))) { of = Arg(x, 1); a.story = up = true; }  //that was a fairy tale
      else if (NodeOf(q) == CORE(fictional)) { of = Arg(x, 1); up = true; }
      else if (NodeOf(q) == CORE(true_)) { of = Arg(x, 1); }
      else { return false; }
    } else { return false; }
    const bool it = NodeOf(of) == CORE(it) || lex.InRole("pointing-one", Lower(std::string(Name(of))));
    a.story |= IsApp(of, 1) && NodeOf(Arg(of, 1)) == CORE(story) && Definiteness(Head(of)) == 'd';
    if (!it && !a.story) { return false; }
    a.so = neg != up ? -1 : 1;
    a.line = line;
    for (int l = (int)lines.size() - 1; !a.line && l > 0 && a.story; l--) { if (!lines[l].real && lines[l].same < 0) { a.line = l; } }
    for (const Fact& f : facts) { if (!f.generic && f.Heard() && f.when && !f.implied && f.line == a.line && !AboutStory(f.term) && (!a.event || f.when >= a.event->when)) { a.event = &f; } }
    if (!a.line && it && !a.story && v == CORE(being)) { return false; }  //that is true: said back
    if (!a.line && a.event && !a.story) { a.line = a.event->line; }
    return a.event;
  }
  //Is the story true? Did that really happen? 0 if that isn't asked
  uint32_t AccountQ(uint32_t t) {
    uint32_t in = HeadIs(t, "QUESTION") && Arity(t) == 1 ? Arg(t, 1) : 0;
    if (!in || HasWh(in) || ents[speaker].reference) { return 0; }
    std::vector<bool> said(ents.size(), true);
    Account a;
    if (!OfAccount(in, a)) { return ReallyQ(in); }
    in = Unreally(in);
    const uint32_t yes = a.so > 0 ? in : Denied(in), no = Denied(in);  //yes: said so of one that was so
    const int claim = a.line ? lines[a.line].claim : vouched.contains(a.event->term) ? 1 : 0;
    const std::vector<uint32_t> odd = Departures(a.line);
    if (claim > 0) { return a.so > 0 ? SayYes(yes) : SayNo(no); }
    if (claim < 0) {  //by how it was opened: likely
      const bool sure = !a.line || lines[a.line].likely >= 0.8f;
      return a.so > 0 ? SayNo(sure ? no : Probably(no)) : SayYes(sure ? in : Probably(in));
    }
    if (!odd.empty()) {  //against what's known: likely made up
      const uint32_t p = Probably(a.so > 0 ? no : in), why = Speakable(odd.back(), said);
      const uint32_t r = a.event && a.event->term == odd.back() && !a.story ? p : MkApp(W(CORE(because)), {p, why});
      return a.so > 0 ? SayNo(r) : SayYes(r);
    }
    const auto j = std::ranges::find_if(a.event->just, [](const Just& x) { return !x.against && x.source != SELF; });
    return a.story || j == a.event->just.end() ? DontKnow() : SaidBy(j->source, Speakable(a.event->term, said));  //You said that a wolf ate a pig: their word
  }
  //Did the pig really talk? In the story it did
  uint32_t ReallyQ(uint32_t in) {
    const uint32_t c = Tense(in) ? Arg(in, 1) : 0;
    if (!IsApp(c, 1) || NodeOf(Head(c)) != CORE(really)) { return 0; }
    asking = true;
    const uint32_t r = Resolve(MkApp(Head(in), {Arg(c, 1)}));
    asking = false;
    const Fact* f = Like(r);
    if (!f || !f->Heard() || !f->sure.Believed()) { return 0; }
    std::vector<bool> said(ents.size(), true);
    if (MadeUp(f->line)) { return InTheStory(Speakable(f->term, said)); }
    if (Departs(*f)) { return SayNo(Probably(Denied(MkApp(Head(in), {Arg(c, 1)})))); }
    return vouched.contains(f->term) ? SayYes(MkApp(Head(in), {Arg(c, 1)})) : 0;
  }
  //It is a true story. I made it up. It really happened. Taken as said; false if t says no such thing
  bool AccountSaid(uint32_t t) {
    Account a;
    if (ents[speaker].reference || HeadIs(t, "QUESTION") || !OfAccount(t, a)) { return false; }
    Turned(a.line ? OpenedWith(a.line) : OpenedWith(0, a.event), a.so < 0);
    if (a.line) {
      lines[a.line].claim = a.so;
      lines[a.line].likely = 1;
      if (a.so > 0) { for (uint32_t id = FIRST_THING; id < ents.size(); id++) { if (ents[id].line == a.line) { TrueOne(id); } } }
      Review();
      return true;
    }
    Vouch(a.event->term, a.so > 0);
    return true;
  }
  //The story's true: who's in it is the one it was a version of
  void TrueOne(uint32_t id) {
    const uint32_t of = ents[id].version;
    if (!of) { return; }
    for (Fact& f : facts) { if (Mentions(f.term, id)) { f.term = Swap(f.term, Ref(id), Ref(of)); } }
    ents[id].hidden = true;
    ents[id].as = of;
    ents[id].version = 0;
  }
  //Who told line l, 0 if that isn't known (this mind's life: many)
  uint32_t TellerOf(int l) const {
    for (const Fact& f : facts) {
      const uint32_t c = l > 0 && lines[l].story && Mentions(f.term, lines[l].story) ? Untensed(f.term) : 0;
      if (c && IsApp(c) && NodeOf(Head(c)) == CORE(telling)) { return RefId(Arg(c, 1)); }
    }
    return 0;
  }
  //What line l says of kinds that nothing else does
  std::vector<uint32_t> TakenFrom(int l) const {
    std::vector<uint32_t> out;
    for (const Fact& f : facts) { if (f.generic && l > 0 && lines[l].story && !f.just.empty() && f.just[0].source == lines[l].story && f.just.size() == 1 && f.unknown <= 0 && f.known <= 0 && !f.given) { AddNew(out, f.term); } }
    return out;
  }

  /* REPORTS: what someone says (claims, alleges) is their word for it: the clause gets their evidence, weighed by their
     trust. One alleged by no one known (an alleged thief) has its claimant now: the accuser's word is theirs */
  void Report(uint32_t r) {
    if (!HeadIs(r, "PRESENT") && !HeadIs(r, "PAST")) { return; }
    uint32_t c = Arg(r, 1);
    if (IsApp(c, 3) && NodeOf(Head(c)) && tree.Is(NodeOf(Head(c)), CORE(telling)) && IsClause(Arg(c, 3)) && !IsVerb(Head(Arg(c, 3)))) { c = MkApp(Head(c), {Arg(c, 1), Arg(c, 3)}); }  //told me that Tom is tall
    if (!IsApp(c) || Arity(c) != 2) { return; }
    if (int yes = YesNo(Arg(c, 2)); yes >= 0 && RefId(Arg(c, 1)) && NodeOf(Head(c)) && tree.Is(NodeOf(Head(c)), CORE(saying))) {  //can you lay eggs? the hen asked. the duckling said no: that they can't
      auto ev = Events();
      for (int i = (int)ev.size() - 1; i >= 0 && i >= (int)ev.size() - 1 - STIRRED_BACK; i--) {
        bool n = false;
        uint32_t ec = Untensed(ev[i]->term, n), q = IsApp(ec) && Arity(ec) >= 2 ? Arg(ec, Arity(ec)) : 0;
        if (!q || !HeadIs(q, "QUESTION") || HasWh(q) || Agent(ec) == RefId(Arg(c, 1))) { continue; }
        uint32_t s = Arg(q, 1);
        Absorb(MkApp(Head(r), {MkApp(Head(c), {Arg(c, 1), yes ? s : Negated(s)})}));
        return;
      }
      return;
    }
    if (!IsClause(Arg(c, 2))) { return; }
    uint32_t v = NodeOf(Head(c)), who = RefId(Arg(c, 1));
    if (!v || !CORE(saying) || !tree.IsAnc(v, CORE(saying)) || !who || who == speaker) { return; }
    const Fact* said = Like(r);
    if (!said || !said->sure.Believed()) { return; }
    if (!heardFrom.contains(who) && Denied(Arg(c, 2), said->line, said->when)) { return; }  //there was none, whoever tells it says (TRUST)
    if (Lying(who, Arg(c, 2), said->line, said->when)) { return; }  //they knew otherwise: a lie, not their word (WORLDS)
    uint32_t claimed = Arg(c, 2);
    if (IsVerb(Head(claimed))) {  //promised to help: she will; asked him to help: nothing said to be so
      if (!tree.Flag(v, "foretells")) { return; }
      claimed = MkApp(MkTag("FUTURE"), {claimed});
    }
    uint32_t was = speaker;
    speaker = who;
    inside++;
    uint32_t claim = Add(claimed, false);
    inside--;
    speaker = was;
    for (Fact& f : facts) {
      if (f.term != claim || !f.alleged) { continue; }
      std::erase_if(f.just, [&](const Just& j) { return j.source == accuser; });  //the accuser was them
      f.alleged = false;
    }
    Review();
  }

  /******************** ADDRESS ***********************/
  /* Who's spoken to (Parser::Close VOCATIVE): a name is whoever's called that, and you means them while what's said
     is taken in ([Mary] John, sit down: John is to sit); an address word (sir, madam: thing.address) is whoever's
     answered, the one who spoke before if someone else did ([Mary] can you help me? [John] yes, madam: Mary), and
     says their sex. Said to this mind, it has none to learn */
  uint32_t addressed = 0;    //referent you means for now: who's addressed, 0 this mind
  uint32_t prevSpeaker = 0;  //who spoke before what's being taken in
  uint32_t Address(uint32_t a) {
    if (IsName(a)) { return Real1(a); }
    uint32_t n = NodeOf(a);
    if (!n) { return 0; }
    uint32_t to = prevSpeaker && prevSpeaker != speaker && prevSpeaker != SELF && prevSpeaker != SPEAKER ? prevSpeaker : 0;
    if (!to) { return 0; }
    if (!ents[to].ToldSex()) { ents[to].SetSex(tree.Is(n, CORE(male)) ? 'm' : tree.Is(n, CORE(female)) ? 'f' : 0); }
    return Mention(to);
  }

  //The indefinite subject the clauses joined in t share (and(PAST(running(a(mouse))), PAST(waking(a(mouse), him)))), 0 if none
  uint32_t SharedSubject(uint32_t t) const {
    uint32_t s = 0;
    for (int i = 1; i <= Arity(t); i++) {
      if (!IsClause(Arg(t, i))) { return 0; }
      bool n = false;
      uint32_t vc = VerbClause(Untensed(Arg(t, i), n)), a = vc && Arity(vc) >= 1 ? Arg(vc, 1) : 0;
      if (!a || (s && a != s)) { return 0; }
      s = a;
    }
    return s && IsApp(s, 1) && !bind.contains(s) && (Definiteness(Head(s)) == 'i' || IsNumeral(Head(s))) ? s : 0;
  }

  /******************** QUOTES ***********************/
  /* Words given as said ("I will help you," said the mouse): I is whoever says them, you whoever they're said to, here
     the last someone else there. sub: who says them (the(mouse)), said: the clause that they do, ending in that verb,
     q: what they say. Taken in as told: PAST(saying(@7, FUTURE(helping(@7, @5)))) */
  uint32_t quoter = 0, quoted = 0;  //who said the last quote, and to whom
  void Quote(uint32_t sub, const std::function<uint32_t(uint32_t, uint32_t)>& said, uint32_t q) {
    uint32_t id = RefId(sub) ? RefId(sub) : RefId(Resolve(sub));
    if (!id) { return; }
    uint32_t to = quoter == id ? quoted : quoter && Animate(ents[quoter]) ? quoter : 0;
    if (!to) {  //who was doing something just before: the duckling came to a house; the hen asked, "Can you ...?"
      auto ev = Events();
      for (int i = (int)ev.size() - 1; i >= 0 && !to; i--) {
        bool n = false;
        uint32_t a = Agent(Untensed(ev[i]->term, n));
        if (ev[i]->line == line && a >= FIRST_THING && a != id && !ents[a].plural && Animate(ents[a])) { to = a; }
      }
    }
    if (!to) { to = Latest([&](const Entity& e) { return e.id != id && e.id >= FIRST_THING && !e.plural && e.Members().empty() && !e.reference && (IsPerson(e) || IsAnimal(e)); }); }
    quoter = id;
    quoted = to;
    const uint32_t was = speaker, wasTo = addressed;
    speaker = id;
    addressed = to;
    inside++;  //their words: a little mouse can help a big lion
    uint32_t r = Resolve(q);
    inside--;
    speaker = was;
    addressed = wasTo;
    Mention(id);
    Absorb(said(Ref(id), r));
  }

  /******************** ATTITUDE ***********************/
  /* What the speaker thinks of what they say (FLAVOR phase 5). A stance (fortunately, sadly, frankly: the dictionary's
     stance adverbs, Parser's Settle takes them off, Tai passes it on: stanceHeard) is kept on the fact (Fact.said),
     recounted with it, and felt by the speaker as the adverb's feels says (fortunately: happy, sadly: sad,
     surprisingly: surprised, hopefully: hopeful). Sarcasm (Sarcastic) is a guess: praise of what went badly for them */
  uint32_t stanceHeard = 0;  //the stance adverb of the sentence about to be absorbed (Tai::Understand), 0 none
  void Stance(uint32_t r, uint32_t adv) {
    if (!r) { return; }
    Fact* f = nullptr;
    for (Fact& o : facts) { if (o.term == r) { f = &o; } }
    if (!f) { return; }
    Mark m;
    m.feat = CORE(stance);
    m.val = adv;
    f->said.Add(m);
    const Prop* p = tree.PropOf(adv, "feels");
    if (!p || p->words.empty() || ents[speaker].reference) { return; }
    std::string k = p->words[0];
    float v = k == "happy" ? 0.5f : k == "sad" ? -0.5f : k == "hopeful" ? 0.3f : 0;
    Feeling x{speaker, v, Intern(k), 0};
    AddNew(f->felt, x);
  }

  /* Sarcasm: praise (a high word on goodness's scale: great, wonderful, good) of what just went badly for the speaker
     (the last thing told harmed them or what's theirs, or they felt it: a goal failed; a state their kind avoids, of
     them or where they are, it is cold; weather that brings one, raining: wet) means its opposite (bad), on a noun
     too (what a lovely day: a bad day),
     flavored sarcastic, a guess (SARCASM_SURE). Said of that / this / it, of what was harmed, or alone (great.). Heard
     => meant in sarcasm: what Tai::FlavorOf reads the words against. Speak says the opposite word when the mark is on
     (Speak.h ATTITUDE) */
  static constexpr float SARCASM_SURE = 0.7f;  //how sure the guess is: praise of a harm is rarely meant
  static constexpr double SYMPATHY_AT = 0.2;   //warmth from which it says it's sorry for what went badly
  std::map<uint32_t, uint32_t> sarcasm;  //heard (that is great) => meant (that is bad)
  uint32_t praised = 0;                  //the praise Sarcastic found said (great)
  //Did the last thing told go badly for the speaker: felt so by them or what's theirs, or harm done to them or theirs?
  bool WentBadly(uint32_t about = 0) const {
    const Fact* f = nullptr;
    for (const Fact& o : facts) { if (o.term == lastTold) { f = &o; } }
    if (!f) { return false; }
    auto theirs = [&](uint32_t id) { return id && (id == speaker || (id < ents.size() && ents[id].Owner() == speaker)) && (!about || id == about); };
    for (const Feeling& x : f->felt) { if (x.val < 0 && theirs(x.who)) { return true; } }
    bool subj = false;
    uint32_t c = Untensed0(f->term);
    while (IsApp(c, 1) && IsTagSym(Head(c))) { c = Arg(c, 1); }  //it is raining: PROGRESSIVE
    //if (T(c).k != TK::App || !Harms(Head(c), subj)) { return false; }
    if (!IsApp(c)) { return false; }
    if (Arity(c) == 2 && HeadNode(c) == CORE(being)) {  //it is cold, I am wet: a state they keep away from
      uint32_t who = RefId(Arg(c, 1));
      bool near = who && ents[who].pron != CORE(it) ? theirs(who) : !about;  //theirs, or where they are (it)
      return near && Unwelcome(Arg(c, 2));
    }
    if (const Prop* p = !about ? tree.PropOf(HeadNode(c), "brings") : nullptr) {  //it is raining: what it brings (wet)
      for (const std::string& w : p->words) { if (Avoided(w)) { return true; } }
    }
    if (!Harms(Head(c), subj)) { return false; }
    //for (int i = 1; i <= Arity(c); i++) { if (theirs(RefId(Arg(c, i)))) { return true; } }
    //Whoever the harm is to: the subject of dying, else what's acted on (I ate the apple went badly for the apple, not me)
    bool own = subj || Arity(c) == 1;  //my car broke
    for (int i = own ? 1 : 2; i <= (own ? 1 : Arity(c)); i++) { if (theirs(RefId(Arg(c, i)))) { return true; } }
    return false;
  }
  //Does the speaker's kind keep away from the state named (cold, wet: KIND GOALS' avoids)?
  bool Avoided(const std::string& state) const {
    uint32_t k = KindOf(speaker);
    if (!k) { k = CORE(person); }
    std::vector<std::string> as = KindList(k, "avoids");
    return IsIn(state, as);
  }
  //Does t say a state no one wants anywhere (being cold: GERUND(be(_, cold)))?
  bool UnwelcomeIn(uint32_t t) const {
    Term x = T(t);
    if (x.k != TK::App) { return false; }
    if (Arity(t) == 2 && HeadNode(t) == CORE(being) && Unwelcome(Arg(t, 2))) { return true; }
    for (int i = 1; i <= Arity(t); i++) { if (UnwelcomeIn(Arg(t, i))) { return true; } }
    return false;
  }
  //Is word term adj a state no one wants: low on goodness (bad), or one the speaker's kind avoids (cold)?
  bool Unwelcome(uint32_t adj) const {
    uint32_t n = IsApp(adj) ? 0 : NodeOf(adj);
    return n && (Goodness(adj) < 0 || Avoided(tree.Name(n)));
  }
  //The other pole of an evaluative word's scale (great: bad), 0 if it has none
  static uint32_t Opposite(uint32_t n) { return Speaker::Opposite(n); }
  uint32_t Sarcastic(uint32_t t) {
    if (T(t).k == TK::Sym && Goodness(t) > 0) {  //great.: that is great
      //std::string err;
      //uint32_t th = tree.Find("that", err);
      uint32_t th = CORE(that_something);  //that: the pronoun (Find has three)
      if (!th) { return 0; }
      uint32_t s = tree.nodes[th].name;
      t = MkApp(MkTag("PRESENT"), {MkApp(W(CORE(being)), {SenseWord(s), t})});
    }
    while (IsApp(t, 1) && BranchNodeOf(Head(t)) == CORE(adverb) && NodeOf(Head(t)) != CORE(not_)) { t = Arg(t, 1); }  //I just love
    if (!IsApp(t) || Arity(t) != 1 || (!HeadIs(t, "PRESENT") && !HeadIs(t, "PAST"))) { return 0; }
    uint32_t c = Arg(t, 1);
    while (IsApp(c, 1) && BranchNodeOf(Head(c)) == CORE(adverb) && NodeOf(Head(c)) != CORE(not_)) { c = Arg(c, 1); }  //I just love
    if (uint32_t o = IsApp(c, 2) && NodeOf(Arg(c, 1)) == CORE(me) ? Speaker::OppositeProp(HeadNode(c)) : 0) {  //I just love waiting (for hours): overstated
      if (!Flagged(Arg(c, 2), "unwelcome") && !UnwelcomeIn(Arg(c, 2))) { return 0; }
      praised = HeadNode(c);
      uint32_t os = tree.nodes[o].name;
      return MkApp(Head(t), {MkApp(SenseWord(os), {Arg(c, 1), Arg(c, 2)})});
    }
    if (!IsApp(c) || Arity(c) != 2 || HeadNode(c) != CORE(being)) { return 0; }
    uint32_t adj = Arg(c, 2), subj = Arg(c, 1);
    uint32_t np = 0;  //what a lovely day: the praise on a noun, a lovely day
    if (Parser::IsIndefinite(adj) && IsApp(Arg(adj, 1), 1)) { np = adj; adj = Head(Arg(adj, 1)); }
    if (T(adj).k != TK::Sym || Goodness(adj) <= 0) { return 0; }
    uint32_t sn = NodeOf(subj);
    bool event = T(subj).k == TK::Sym && sn && (sn == CORE(it) || IsPronoun(sn) || tree.Name(sn) == "that" || tree.Name(sn) == "this");
    uint32_t about = 0;
    if (!event) {  //my car is great, after my car broke
      uint32_t r = Resolve(subj);
      about = RefId(r);
      if (!about) { return 0; }
    }
    if (!WentBadly(about)) { return 0; }
    uint32_t o = Opposite(NodeOf(adj));
    if (!o) { return 0; }
    praised = NodeOf(adj);
    uint32_t os = tree.nodes[o].name;
    //return MkApp(Head(t), {MkApp(Head(c), {subj, SenseWord(os)})});
    uint32_t ow = SenseWord(os);
    if (np) { ow = MkApp(Head(np), {MkApp(ow, {Arg(Arg(np, 1), 1)})}); }  //a terrible day
    return MkApp(Head(t), {MkApp(Head(c), {subj, ow})});
  }
  /* Disbelief said as agreement (yeah right: the dictionary's sarcastic word for no): what someone else just told
     isn't so, by the speaker's word. Nothing asked is answered by it */
  void Disbelieve() {
    const Fact* f = nullptr;
    for (const Fact& o : facts) { if (o.term == lastTold) { f = &o; } }
    if (!f || f->generic || std::ranges::all_of(f->just, [&](const Just& j) { return j.source == speaker; })) { return; }
    Absorb(Negated(lastTold));
  }
  //The fact r became, said sarcastically: kept so, and the speaker unhappy about what went badly
  void Sarcasm(uint32_t r, uint32_t praise) {
    for (Fact& f : facts) {
      if (f.term != r) { continue; }
      Mark m;
      m.feat = CORE(sarcastic);
      m.val = praise;
      m.sure = SARCASM_SURE;
      f.said.Add(m);
    }
  }

  /******************** SPEECH ACTS ***********************/
  /* What's heard is what's meant (Parser.h SPEECH ACTS: can you say less? is the request say less, I wonder what a
     hammer is for the question), so the request is done or the question answered as if said plainly; a request
     nothing it does takes (can you swim?: it doesn't swim when asked) is answered as it was put, a question (Absorb:
     Parser::literal). Its own requests and questions are said as warmth has them (Tai::AskFlavor: could you tell me
     ...? when it's warm, plainly when blunt) */

  /******************** REGISTER ***********************/
  /* How each speaker talks (Tree.h REGISTER: the dictionary's words of a register): the register of the last such word
     they used (kid: casual, purchase: formal), kept until they use another. Replies to them are said in it (ReplyFlavor:
     Speak.h REGISTER takes its words where there's one: the kid ran, did the child run? Yes, the kid ran), as people
     answer in the words they're spoken to in */
  std::map<uint32_t, uint32_t> registers;  //speaker => register concept (casual, formal, rude)
  //A sentence's register: the one most of its register words have (wanna, ain't: grammar.txt fused, heard); a mix
  //that ties says nothing (my dad purchased a car), the speaker's stays as it was
  void NoteRegister(uint32_t t) {
    std::map<uint32_t, int> n;
    std::function<void(uint32_t)> walk = [&](uint32_t x) {
      Term y = T(x);
      if (uint32_t r = y.k == TK::Sym ? tree.SenseReg(y.s) : 0) { n[r]++; }
      if (y.k == TK::App) { for (uint32_t a : y.args) { walk(a); } }
    };
    walk(t);
    //PROBLEM: fused forms are counted when the next sentence is absorbed, not the one they were in (a text is tokenized whole)
    //(done: Heard.regs, each sentence's own: Tai::Understand sets regsHeard)
    //for (const std::string& w : std::exchange(fusedHeard, {})) {  //words fused in a register (I wanna go)
    //  std::string err;
    //  if (const Lexicon::Fused* f = lex.FusedForm(w)) { if (uint32_t r = tree.Find(f->reg, err)) { n[r]++; } }
    //}
    int joined = 0;
    for (const std::string& g : std::exchange(regsHeard, {})) {  //words in a register by grammar (I wanna go, to whom: Heard.regs)
      std::string err;
      //if (uint32_t r = tree.Find(g, err)) { n[r]++; }
      uint32_t r = tree.Find(g, err);
      if (r == CORE(contracted) || r == CORE(joined)) { joined++; continue; }  //don't, I'm: neutral, but not formal (below)
      if (r) { n[r]++; }
    }
    //PROBLEM: contractions (don't, I'd) aren't casual: they're neutral in most speech, casual only beside formal words
    //(done: a contraction takes a formal word's vote back: whom don't you like? says nothing; never counted casual)
    if (auto it = n.find(CORE(formal)); it != n.end()) { it->second -= joined; }
    std::erase_if(n, [](const auto& rc) { return rc.first != CORE(casual) && rc.first != CORE(formal) && rc.first != CORE(rude); });  //registers only: yeah right is sarcastic, not a way to talk
    uint32_t best = 0;
    int most = 0;
    bool tie = false;
    for (auto [r, c] : n) {
      if (c > most) { best = r; most = c; tie = false; }
      else if (c == most) { tie = true; }
    }
    if (best && !tie && most > 0) { registers[speaker] = best; }
  }
  //How to say a reply to the listener: in their register (a mark on the whole of it), else as it comes
  Flavor ReplyFlavor() const {
    Flavor fl;
    //if (auto it = registers.find(listener); it != registers.end()) { Mark m; m.feat = it->second; fl.Add(m); }
    if (auto it = registers.find(listener); it != registers.end() && it->second != CORE(rude)) { Mark m; m.feat = it->second; fl.Add(m); }  //rude isn't answered in kind
    if (shortly) { Mark m; m.feat = CORE(stand_in); fl.Add(m); }  //was the night cold? Yes, the night was cold (INDIRECTION)
    if (PoliteTo(listener)) { Mark m; m.feat = CORE(deferent); fl.Add(m); }  //a stranger, or someone who talks politely: vous where a language says so (Speak.h REGISTER)
    return fl;
  }

  /******************** HINTS ***********************/
  /* A negative state the speaker tells of themselves or where they are, now (it's cold in here, I am bored, I do not
     understand), that an act would change (the dictionary's remedy: cold closing window, bored telling story,
     confused explaining; on a verb, what helps when it isn't so: understanding explaining) hints at that act: what
     can be done about it. One this mind can do (it talks: an act of saying) is done as if asked: I am bored => a
     story it knows told (LIFE), I do not understand => explained more (a request: LISTENER), I will explain. when
     the doing says nothing. One it can't do, the speaker can: You could close the window. Said to this mind, now (a
     story's past isn't), not in a supposition, as a statement
     //PROBLEM: remedies are the dictionary's; what would help isn't worked out from causes (CHANGES, PAIRS) (done:
     //RemedyByPairs, a told or seen pair bringing the state sought, first)
     //PROBLEM: whether the speaker can do it (a window there to close) isn't checked (done: the window if one's known,
     //else a window: You could close a window.)
     PROBLEM: a remedy's done by whoever the act's expectations allow, not checked against who they are */
  std::vector<std::pair<uint32_t, uint32_t>> hints;  //the fact told => what it hinted at (COMMAND(X): done, could(X): suggested)
  /* What a pair told or seen (PAIRS) says brings the state state n's holder seeks (cold seeks getting warm: when a
     window is closed, a room gets warm), as an act done by who to what it names (close(you, the(window))), 0 if
     none. The object is the one there if one of its kind is known, else any (a window) */
  uint32_t RemedyByPairs(uint32_t n, uint32_t who) const {
    const Prop* sk = tree.PropOf(n, "seeks");
    if (!sk || sk->words.size() < 2) { return 0; }
    std::string err;
    uint32_t want = tree.Find(sk->words[1] + "@" + tree.Name(tree.nodes[n].parent), err);
    if (!want) { return 0; }
    std::function<bool(uint32_t)> brings = [&](uint32_t x) {
      Term y = T(x);
      if (y.k == TK::Sym) { return NodeOf(x) == want; }
      for (uint32_t a : y.args) { if (brings(a)) { return true; } }
      return false;
    };
    for (const Pair& pr : pairs) {
      if ((pr.told <= 0 && pr.followed < PAIR_SEEN) || !brings(pr.effect)) { continue; }
      Term c = T(pr.cause);
      if (c.k != TK::App || c.args.size() < 2 || !IsVerb(c.args[0])) { continue; }
      if (NodeOf(c.args[0]) == CORE(being)) {  //when a door is closed: closing it
        const uint32_t v = c.args.size() == 3 && NodeOf(c.args[2]) ? Leaving(NodeOf(c.args[2])) : 0;
        if (!v) { continue; }  //being so is no act
        c.args = {WordTerm(v), c.args[0], c.args[1]};
      }
      std::vector<uint32_t> as{who};
      for (size_t i = 2; i < c.args.size(); i++) {
        uint32_t a = c.args[i];
        uint32_t k = Name(a).starts_with("%") ? SlotKind(a) : 0;
        if (!k) { as.push_back(a); continue; }
        bool there = false;
        for (const Entity& e : ents) { there |= e.Kind() && (e.Kind() == k || tree.IsAnc(e.Kind(), k)); }
        as.push_back(MkApp(W(there ? CORE(the) : CORE(a)), {W(k)}));
      }
      return MkApp(c.args[0], as);
    }
    return 0;
  }
  //The act state n's remedy is, done by who (a word term: you, I) to the object it names (closing window: close(you, the(window))), 0 if none
  uint32_t Remedy(uint32_t n, uint32_t who, bool ours) const {
    const Prop* p = n ? tree.PropOf(n, "remedy") : nullptr;
    if (!p || p->words.empty()) { return 0; }
    uint32_t v = Word(p->words[0], "action");
    if (!v) { return 0; }
    std::vector<uint32_t> as{who};
    if (p->words.size() > 1) {  //a story it knows; the window there
      uint32_t o = Word(p->words[1], "noun");
      if (!o) { return 0; }
      //as.push_back(MkApp(W(ours ? CORE(a) : CORE(the)), {o}));
      bool there = false;  //the window there, if one's known; else a window, if there is one
      for (const Entity& e : ents) { there |= !ours && NodeOf(o) && e.Kind() && (e.Kind() == NodeOf(o) || tree.IsAnc(e.Kind(), NodeOf(o))); }
      as.push_back(MkApp(W(there ? CORE(the) : CORE(a)), {o}));
    }
    return MkApp(v, as);
  }
  void Hint(uint32_t t, uint32_t r) {
    bool neg = false;
    uint32_t c = t;
    if (IsApp(c, 2) && BranchNodeOf(Head(c)) == CORE(preposition) && IsClause(Arg(c, 1))) { c = Arg(c, 1); }  //in here
    if (!HeadIs(c, "PRESENT")) { return; }  //now: I was cold yesterday asks nothing
    c = Untensed(c, neg);
    if (IsApp(c, 2) && BranchNodeOf(Head(c)) == CORE(preposition) && IsClause(Arg(c, 1))) { c = Arg(c, 1); }  //PRESENT(in(be(it, cold), here))
    if (!IsApp(c) || Arity(c) < 1) { return; }
    uint32_t sn = NodeOf(Arg(c, 1));
    bool me = sn == CORE(me), here = sn == CORE(it);
    if (!me && !here) { return; }
    uint32_t n = 0;
    if (!neg && Arity(c) == 2 && HeadNode(c) == CORE(being)) { n = NodeOf(Arg(c, 2)); }  //cold, bored
    else if (neg && me && Arity(c) == 1) { n = HeadNode(c); }  //I do not understand
    if (uint32_t act = n && !neg ? RemedyByPairs(n, W(CORE(you))) : 0) {  //when a window is closed, a room gets warm: what's known to bring what's sought
      uint32_t could = MkApp(W(CORE(could)), {act});
      hints.push_back({r, could});
      replies.push_back({t, could});
      return;
    }
    const Prop* p = n ? tree.PropOf(n, "remedy") : nullptr;
    if (!p || p->words.empty()) { return; }
    uint32_t vn = NodeOf(Word(p->words[0], "action"));
    bool ours = vn && CORE(saying) && tree.IsAnc(vn, CORE(saying));  //it talks: telling, explaining
    if (ours && p->words.size() > 1) {  //telling a story: only one it knows
      uint32_t on = NodeOf(Word(p->words[1], "noun"));
      bool has = false;
      for (const Entity& e : ents) { has |= on && e.Kind() && (e.Kind() == on || tree.IsAnc(e.Kind(), on)); }
      if (!has) { return; }
    }
    if (ours) {
      uint32_t act = Remedy(n, W(CORE(you)), true), cmd = act ? MkApp(MkTag("COMMAND"), {act}) : 0;
      if (!cmd) { return; }
      hints.push_back({r, cmd});
      size_t n0 = replies.size();
      Absorb(cmd);
      if (replies.size() == n0) { replies.push_back({t, MkApp(MkTag("FUTURE"), {Remedy(n, W(CORE(me)), true)})}); }  //I will explain
      return;
    }
    uint32_t act = Remedy(n, W(CORE(you)), false);
    if (!act) { return; }
    uint32_t could = MkApp(W(CORE(could)), {act});
    hints.push_back({r, could});
    replies.push_back({t, could});  //You could close the window.
  }

  /******************** ACQUAINTANCE ***********************/
  /* Who it's talking to decides how it talks (Tai::AskFlavor). Everyone is a stranger at first: asked politely and
     indirectly (could you tell me ...?), in no register. Once it knows something of who they are (Acquainted: they've
     said something of themselves, I am a student, I want a pet; their way of talking was heard, a register or
     politeness; or ACQUAINT_AT sentences heard from them), it matches their tone: their register (REGISTER), polite if
     they were (please, could you ...?: Parser::politeOf), else plainly (what is a zorp used for?). Warmth asks
     politely either way (PERSONALITY). A child is matched like anyone: by how they talk. Kept in life.txt (register,
     heardfrom): someone met before is no stranger */
  static constexpr int ACQUAINT_AT = 5;  //sentences heard from someone after which they're no stranger
  std::map<uint32_t, int> heardFrom;     //speaker => sentences heard from them
  std::map<uint32_t, int> politeFrom;    //speaker => sentences of theirs put politely
  bool shortly = false;                  //what was said last was said of what stands for what's meant: the night was cold (Parser.h STANDING FOR)
  bool politeHeard = false;              //the sentence being taken in was (set by Tai::Understand)
  void NoteTone() {
    heardFrom[speaker]++;
    if (std::exchange(politeHeard, false)) { politeFrom[speaker]++; }
  }
  //Does it know anything of who they are (who: a referent, the listener)?
  bool Acquainted(uint32_t who) const {
    if (auto it = heardFrom.find(who); it != heardFrom.end() && it->second >= ACQUAINT_AT) { return true; }
    if (registers.contains(who) || politeFrom.contains(who)) { return true; }  //how they talk
    for (const Fact& f : facts) {  //what they said of themselves, or were told
      if (!f.generic && f.Heard() && Mentions(f.term, who)) { return true; }
    }
    return false;
  }
  //Should it ask them politely? A stranger, or someone who talks politely or formally
  bool PoliteTo(uint32_t who) const {
    if (!Acquainted(who)) { return true; }
    if (politeFrom.contains(who)) { return true; }
    auto it = registers.find(who);
    return it != registers.end() && it->second == CORE(formal);
  }

  /******************** LISTENER ***********************/
  /* How much to say to whoever this mind talks to (listener: @2, or whoever spoke last in a conversation): what it believes they think of how much it says. You are
     pedantic (verbose, tedious) said by them is that it says too much; you are vague (terse, unclear) too little: a
     relative adjective on the detail scale (Data dict: detail, high or low), said of this mind (@1). Each is weighed by
     how far they stand by it (what they said for it, less what they said against: you are not pedantic takes it back),
     very / too count half again. Detail: 1 as told nothing, halved for each complaint of too much, up by 1.5 for each
     of too little.
     What's optional in what it says (a proof's citations: by the distributivity of · over +) has a worth: how much it
     helps (Math.h CITING THE ENGINE'S RULES: a told definition 1, a law the engine took 0.6, reordering 0.15) times the
     detail; with less detail asked, each time it was said to them before counts it down again (they've heard it). Said
     when the worth reaches SAY_LEAST (Worth); Tai::Detail reports the level.
     What they know: I know distributivity (a kind in the tree: law > distributivity; I know the laws: all its kinds)
     makes what's of that kind worth a quarter as much (KNOWN_WORTH: not cited for every step it's used in); I do not
     know it, half again. Something they told themselves is known to them too (Recount, Why's reasons).
     What asks: a proof's citations (Math.h), a recount's sentences (Recount: what they told as they told it is an
     echo, worth ECHO_WORTH; what this mind changed or someone else said, 1), answers (Trim: the restated clause after
     yes / no; a why's reasons, the ones they told worth ECHO_WORTH, at least one always said)
     PROBLEM: the loop's thoughts and conclusions say everything they have
     PROBLEM: praise (that was clear) and requests (explain more, show every step, cite less) aren't read */
  static constexpr float SAY_LEAST = 0.35f, KNOWN_WORTH = 0.25f, ECHO_WORTH = 0.5f;
  uint32_t listener = SPEAKER;          //who it's talking to: whoever spoke last ([Mary] ...: Mary)
  std::map<std::string, int> toldThem;  //each optional thing, times said to them (keyed with the listener)
  //How much they want said (1 as told nothing)
  float Detail() const {
    double l = 0;  //complaints: + too much, - too little
    for (const Fact& f : facts) {
      if (f.generic) { continue; }
      bool neg = false;
      uint32_t c = Untensed(f.term, neg);
      if (neg || !IsApp(c) || Arity(c) != 2 || (NodeOf(Head(c))) != CORE(being) || RefId(Arg(c, 1)) != SELF) { continue; }
      uint32_t a = Arg(c, 2);
      double much = 1;
      if (IsApp(a, 1)) {  //very pedantic, too pedantic
        std::string m = tree.Name(NodeOf(Head(a)));
        if (m != "very" && m != "too") { continue; }
        much = 1.5;
        a = Arg(a, 1);
      }
      uint32_t n = NodeOf(a), d = CORE(detail);
      if (!n || !d || !tree.IsAnc(n, d)) { continue; }
      int way = tree.Flag(n, "high") ? 1 : tree.Flag(n, "low") ? -1 : 0;
      double stand = 0;  //how far they stand by it
      for (const Just& j : f.just) { if (j.source == listener) { stand += (j.against ? -1 : 1) * j.likely * j.times; } }
      if (stand > 0) { l += way * much * std::min(stand, 2.0); }
    }
    for (const Wish& r : requests) { if (r.who == listener && r.kind.empty()) { l -= r.way; } }  //say less, show every step (SHARING)
    return l > 0 ? (float)std::pow(0.5, l) : (float)(1 - 1.5 * l);
  }
  //Do they know kind (a concept: distributivity)? 1 told they do (or a kind above it), -1 told they don't, 0 not told
  int Knows(const std::string& kind) const {
    uint32_t k = kind.empty() ? 0 : Concept(kind);
    if (!k) { return 0; }
    int out = 0;
    for (const Fact& f : facts) {
      if (f.generic) { continue; }
      bool neg = false;
      uint32_t c = Untensed(f.term, neg);
      if (!IsApp(c) || Arity(c) != 2 || (NodeOf(Head(c))) != CORE(knowing) || RefId(Arg(c, 1)) != listener) { continue; }
      uint32_t o = Arg(c, 2), id = RefId(o);
      uint32_t n = id && id < ents.size() ? ents[id].Kind() : NodeOf(KindWord(o));  //the laws: a referent of kind law
      if (!n || !(n == k || tree.IsAnc(k, n))) { continue; }
      double stand = 0;
      for (const Just& j : f.just) { if (j.source == listener) { stand += (j.against ? -1 : 1) * j.likely * j.times; } }
      if (stand > 0) { out = neg ? -1 : 1; } else if (stand < 0) { out = neg ? 1 : -1; }
    }
    if (!out) { out = KnowsSaid(Profile(listener), k); }  //I am a mathematician: they know math, so its laws (KNOWLEDGE PROFILES)
    return out;
  }
  //Is optional thing what (worth base as help; of kind, a concept, if any) worth saying to them now? If so it counts as said
  bool Worth(const std::string& what, float base, const std::string& kind = "") {
    if (int kn = Knows(kind); kn) { base *= kn > 0 ? KNOWN_WORTH : 1.5f; }  //I know distributivity
    if (int asked = Asked(kind); asked) { base *= asked > 0 ? 1.5f : KNOWN_WORTH; }  //stop citing distributivity (SHARING)
    std::string cat = Category(what, kind);
    if (auto it = liked.find(std::to_string(listener) + " " + cat); it != liked.end()) { base *= (float)std::pow(PRAISE_GAIN, it->second); }  //praised for it
    float d = Detail() * (float)(1 + Trait("verbosity") / 2);  //talkative says more (PERSONALITY)
    if (cat == "tell") { base *= (float)(1 + Trait("sociability") / 2); }  //outgoing tells more
    if (cat == "ask") { base *= (float)(1 + Trait("approach") / 2); }      //prospecting asks more
    std::string key = std::to_string(listener) + " " + what;
    int before = toldThem.count(key) ? toldThem[key] : 0;
    float w = d >= 1 ? base * d : base * (float)std::pow(d, 1 + before);
    if (w < SAY_LEAST) { return false; }
    toldThem[key]++;
    AddNew(saidNow, cat);
    return true;
  }
  //What kind of saying it is, for praise: its kind (distributivity), else the first word of what (recounted, reason, ask, tell)
  static std::string Category(const std::string& what, const std::string& kind) { return kind.empty() ? what.substr(0, what.find(' ')) : kind; }
  //Are generic a and b one claim about a kind, however its kind was said (birds fly, a bird flies)?
  static bool SameClaim(uint32_t a, uint32_t b) {
    if (!HeadIs(a, "PRESENT") || !HeadIs(b, "PRESENT") || Arity(a) != 1 || Arity(b) != 1) { return false; }
    Statement x = Parts(Arg(a, 1)), y = Parts(Arg(b, 1));
    return x.key && x.key == y.key && x.val == y.val && NodeOf(x.kind) && NodeOf(x.kind) == NodeOf(y.kind);
  }
  //Did they tell t themselves (a fact as it stands, all its support theirs)? Then it's known to them
  bool TheirOwn(uint32_t t) const {
    for (const Fact& f : facts) {
      if (f.just.empty() || !(f.term == t || SameClaim(f.term, t))) { continue; }
      return std::ranges::all_of(f.just, [&](const Just& j) { return j.source == listener; });
    }
    return false;
  }
  //Of parts (a why's reasons), those worth saying; at least one, the first that's news to them, else the first
  std::vector<uint32_t> Worthy(const std::vector<uint32_t>& parts) {
    std::vector<uint32_t> out;
    for (uint32_t p : parts) { if (Worth("reason " + std::to_string(p), TheirOwn(p) ? ECHO_WORTH : 1)) { out.push_back(p); } }
    for (uint32_t p : out) { usedNow.push_back(p); Rehearse(p); }  //given as a reason: remembered (FORGETTING)
    if (out.empty() && !parts.empty()) {
      uint32_t keep = parts[0];
      for (uint32_t p : parts) { if (!TheirOwn(p)) { keep = p; break; } }
      out.push_back(keep);
    }
    return out;
  }
  /* An answer as much as they want said: yes / no with its clause (Yes, a hammer is a tool) restates their question,
     worth ECHO_WORTH: else bare (Yes) */
  uint32_t Trim(uint32_t a) {
    if (!IsApp(a) || Arity(a) != 1 || BranchNodeOf(Head(a)) != CORE(interjection)) { return a; }
    std::string w = Name(Head(a));
    if (w != "yes" && w != "no") { return a; }
    return Worth("restated " + std::to_string(Arg(a, 1)), ECHO_WORTH) ? a : Head(a);
  }

  /******************** SHARING ***********************/
  /* What this mind says to someone of its own accord, and how it takes what they say of its saying.
     Asking for help (TAI.h THINKING): a question it wonders is asked when it's hard (it tried to answer it itself and
     couldn't: an easy one is just thought through) and important: Wonder weighs each (a premise a proof someone
     asked for is missing 1, a contradiction 0.8, a doubt 0.7, a needed slot 0.6), and anything an open goal is about
     counts fully (Pertinent). Then the listener decides (Worth: ask), so a listener who finds it pedantic is asked less.
     Telling: a conclusion is told when they'd want it (Interest: about their goals 1, drawn from what they told 0.6,
     resting on background they didn't give 0.2; or for what it implies, thought but not said: Implications) times how sure it is, unless it would offend (Offends) or they told it. Help it chooses for someone is told.
     What it's thinking about (what are you thinking about?): the topic of its latest thought (TAI.h Musing), unless
     saying it would offend someone present: then I would rather not say.
     Requests (Request): say less, be brief (less overall), say more, explain more, be thorough, show every step (more),
     cite less (fewer citations: law), stop citing distributivity / do not cite it (that kind as if known), cite it.
     Praise (Praise: thank you, well done, good job, that was clear, you are helpful; scolding: that was bad) is a
     reward for what was just said and done: each kind of thing said this turn and the last (saidNow, saidBefore:
     distributivity, reason, ask, tell, recounted) is worth PRAISE_GAIN more to that listener for each praise (less
     for scolding); the referents of what it used (usedNow: a why's reasons, a recount's facts) are more salient; the
     root goal its last act served (Tai::lastGoal) weighs more, so the loop turns to it first
     PROBLEM: interest in a conclusion is by what it mentions, not by what it changes for them
     PROBLEM: offends only on a low-goodness word about someone present; taboo topics aren't known */
  struct Wish { uint32_t who = 0; std::string kind; int way = 0; bool operator==(const Wish&) const = default; };  //kind "": how much overall; else a kind in the tree (law: every citation)
  Bank<Wish> requests;
  static constexpr double PRAISE_GAIN = 1.5;
  std::map<std::string, double> liked;           //listener + " " + category: praise less scolding
  std::vector<std::string> saidNow, saidBefore;  //categories said this turn, and the turn before (what praise is for)
  std::vector<uint32_t> usedNow, usedBefore;     //facts it said or gave as reasons, this turn and the last
  std::map<std::string, double> goalWeight;      //root goals as reinforced (TAI.h THINKING)
  std::string lastGoal;                          //the root goal its last outward act served
  void BeginTurn() { saidBefore = saidNow; saidNow.clear(); usedBefore = usedNow; usedNow.clear(); }
  //Net requests of this listener for kind (a concept, or one above it: law): 1 more, -1 less, 0 none
  int Asked(const std::string& kind) const {
    uint32_t k = kind.empty() ? 0 : Concept(kind);
    if (!k) { return 0; }
    int net = 0;
    for (const Wish& r : requests) {
      uint32_t rk = r.kind.empty() ? 0 : Concept(r.kind);
      if (r.who == listener && rk && (rk == k || tree.IsAnc(k, rk))) { net += r.way; }
    }
    return net > 0 ? 1 : net < 0 ? -1 : 0;
  }
  //The concept name of a word term (citing => citing), "" if none
  static std::string NodeName(uint32_t t) { uint32_t n = IsApp(t) ? 0 : NodeOf(t); return n ? tree.Name(n) : ""; }
  static std::string HeadName(uint32_t t) { return IsApp(t) ? NodeName(Head(t)) : ""; }
  static uint32_t NodeId(uint32_t t) { return IsApp(t) ? 0 : NodeOf(t); }        //as NodeName, the concept (Core.h)
  static uint32_t HeadNode(uint32_t t) { return IsApp(t) ? NodeId(Head(t)) : 0; }  //as HeadName, the concept
  //A command about how it says things; false if t isn't one. Kept as the listener's (requests)
  bool Request(uint32_t t) {
    if (!HeadIs(t, "COMMAND") || Arity(t) != 1) { return false; }
    uint32_t c = Arg(t, 1);
    bool neg = false;
    if (IsApp(c, 1) && NodeOf(Head(c)) == CORE(not_)) { neg = true; c = Arg(c, 1); }
    auto keep = [&](const std::string& kind, int way) { requests.push_back({listener, kind, neg ? -way : way}); return true; };
    if (!IsApp(c)) { return false; }
    std::string v = HeadName(c);
    if (Arity(c) == 1 && (v == "more" || v == "less")) {  //explain more, say less
      std::string inner = HeadName(Arg(c, 1));
      return keep(inner == "citing" ? "law" : "", v == "more" ? 1 : -1);
    }
    if (Arity(c) != 2) { return false; }
    uint32_t o = Arg(c, 2);
    if (v == "stopping" && IsApp(o, 1) && HeadIs(o, "GERUND")) {  //stop citing distributivity
      c = Arg(o, 1);
      neg = !neg;
      if (!IsApp(c) || Arity(c) != 2) { return false; }
      v = HeadName(c);
      o = Arg(c, 2);
    }
    std::string on = NodeName(o);
    if (on == "more" || on == "less") { return keep(v == "citing" ? "law" : "", on == "more" ? 1 : -1); }  //say less, cite less
    if (v == "being") {  //be brief, be thorough; be serious, be more outgoing (PERSONALITY)
      uint32_t pn = NodeOf(IsApp(o, 1) ? Arg(o, 1) : o);  //more(outgoing)
      if (std::string tr = TraitOf(pn); !tr.empty()) {
        double by = tree.Flag(pn, "high") ? 0.5 : tree.Flag(pn, "low") ? -0.5 : 0;
        traitAsks.push_back({listener, tr, neg ? -by : by});
        return true;
      }
      uint32_t n = NodeOf(o), d = CORE(detail);
      if (!n || !d || !tree.IsAnc(n, d)) { return false; }
      return keep("", tree.Flag(n, "high") ? 1 : tree.Flag(n, "low") ? -1 : 0);
    }
    uint32_t bare = IsApp(o, 1) && BranchNodeOf(Head(o)) == CORE(determiner) ? Arg(o, 1) : o;  //every step
    if (v == "showing" && NodeOf(bare) == CORE(step)) { return keep("", 2); }  //show every step
    if (v == "explaining") { return keep("", 1); }
    if (v == "citing") {  //cite distributivity, do not cite the laws
      uint32_t id = RefId(o);
      uint32_t n = id && id < ents.size() ? ents[id].Kind() : NodeOf(KindWord(o));
      return n ? keep(tree.Name(n), 1) : false;
    }
    return false;
  }
  //Is word term w on the goodness scale? 1 high (good, clear), -1 low (bad, stupid), 0 not
  static int Goodness(uint32_t w) {
    uint32_t n = IsApp(w) ? 0 : NodeOf(w), g = CORE(goodness);
    if (!n || !g || !tree.IsAnc(n, g)) { return 0; }
    return tree.Flag(n, "high") ? 1 : tree.Flag(n, "low") ? -1 : 0;
  }
  static bool Flagged(uint32_t t, const std::string& flag) {
    Term x = T(t);
    if (x.k == TK::App) { for (uint32_t a : x.args) { if (Flagged(a, flag)) { return true; } } return false; }
    uint32_t n = NodeOf(t);
    return n && tree.Flag(n, flag);
  }
  /* Praise of this mind or what it just said: 1 (thank you, well done, good job, that was clear, you are helpful),
     scolding -1 (that was bad, you are stupid), 0 neither */
  static int Praise(uint32_t t) {
    if (HeadIs(t, "QUESTION")) { return 0; }  //is that bad?: asked, not said
    bool neg = false;
    uint32_t c = Untensed(t, neg);
    if (HeadIs(c, "COMMAND") && Arity(c) == 1) { c = Untensed(Arg(c, 1), neg); }
    if (Flagged(c, "praise") && IsApp(c) && Arity(c) >= 2 && (IsApp(Arg(c, 1)) || IsName(Arg(c, 1))) && RefId(Arg(c, 1)) != SPEAKER) { return 0; }  //the lion thanked the mouse: told, not said to it
    if (Flagged(c, "praise")) { return neg ? 0 : 1; }  //thank you, well done
    if (!IsApp(c)) { return 0; }
    if (Arity(c) == 2 && HeadNode(c) == CORE(being)) {  //that was clear, you are helpful
      std::string who = NodeName(Arg(c, 1));
      if (who != "you" && who != "that" && who != "it" && who != "this" && RefId(Arg(c, 1)) != SELF) { return 0; }
      uint32_t a = Arg(c, 2);
      if (IsApp(a, 1) && Goodness(Arg(a, 1))) { a = Arg(a, 1); }  //very clear
      int g = Goodness(a);
      return neg ? -g : g;
    }
    if (Arity(c) == 1 && Goodness(Head(c))) {  //good job, great answer
      uint32_t n = NodeOf(KindWord(Arg(c, 1))), w = CORE(work);
      if (n && w && (n == w || tree.IsAnc(n, w))) { return neg ? -Goodness(Head(c)) : Goodness(Head(c)); }
    }
    return 0;
  }
  //Praise (v 1) or scolding (-1) taken: what was just said and done is reinforced (or weakened)
  void Praised(int v) {
    std::vector<std::string> cats = saidNow;
    for (const std::string& c : saidBefore) { AddNew(cats, c); }
    for (const std::string& c : cats) {
      double& l = liked[std::to_string(listener) + " " + c];
      l = std::clamp(l + v, -2.0, 3.0);
    }
    std::vector<uint32_t> used = usedNow;
    used.insert(used.end(), usedBefore.begin(), usedBefore.end());
    for (uint32_t t : used) { ForRefs(t, [&](uint32_t id) { if (id >= FIRST_THING && id < ents.size()) { ents[id].seen = std::max(1, ents[id].seen + v); } }); }
    if (v > 0) { for (uint32_t t : used) { for (Fact& f : facts) { if (f.term == t) { Rehearse(f); f.stability *= PRAISE_GAIN; f.mark = std::max(f.mark, 0.5f); } } } }  //praised memories last (FORGETTING)
    if (!lastGoal.empty()) { goalWeight[lastGoal] += v; }
  }
  template <typename F> static void ForRefs(uint32_t t, F f) {
    if (uint32_t id = RefId(t)) { f(id); return; }
    Term x = T(t);
    if (x.k == TK::App) { for (uint32_t a : x.args) { ForRefs(a, f); } }
  }
  //Has id spoken here (a source of something told), or is it who it's talking to?
  bool Here(uint32_t id) const {
    if (id == listener || id == SPEAKER) { return true; }
    for (const Fact& f : facts) { for (const Just& j : f.just) { if (j.source == id) { return true; } } }
    return false;
  }
  /* Would saying t offend someone present: something low on goodness (stupid, rude) and someone here it's about (you,
     or a name or referent of someone who has spoken)? */
  bool Offends(uint32_t t) const {
    bool low = false, here = false;
    std::function<void(uint32_t)> walk = [&](uint32_t u) {
      Term x = T(u);
      if (x.k == TK::App) { for (uint32_t a : x.args) { walk(a); } return; }
      if (Goodness(u) < 0) { low = true; }
      if (NodeId(u) == CORE(you)) { here = true; }
      if (uint32_t id = RefId(u); id && Here(id)) { here = true; }
      for (uint32_t id = FIRST_THING; id < ents.size(); id++) { if (ents[id].name && ents[id].name == u && Here(id)) { here = true; } }
    };
    walk(t);
    return low && here;
  }
  //A noun's name, as a goal or question says it: a referent's kind (or its noun, if not placed yet: a zorp), a kind word
  std::string NounName(uint32_t u) const {
    if (uint32_t id = RefId(u)) {
      if (id >= ents.size() || id < FIRST_THING) { return ""; }
      if (ents[id].Kind()) { return tree.Name(ents[id].Kind()); }
      u = ents[id].head;
      if (!u) { return ""; }
      if (IsApp(u, 1)) { u = Arg(u, 1); }  //PLURAL(zorp)
    }
    if (IsApp(u)) { return ""; }
    if (uint32_t n = NodeOf(u); n && (IsNoun(n) || IsAdjective(n))) { return tree.Name(n); }  //a fast pet: fast too
    std::string nm = Name(u);
    return !nm.empty() && nm.back() == '*' && !std::isupper((unsigned char)nm[0]) ? nm.substr(0, nm.size() - 1) : "";  //zorp*: a guess
  }
  //What the open goals of this mind and its listener are about (their aims' nouns), for Pertinent
  std::vector<std::string> GoalNodes() const {
    std::vector<std::string> out;
    for (const Fact& f : facts) {
      bool neg = false;
      uint32_t c = Untensed(f.term, neg), owner = 0;
      uint32_t aim = AimOf(c, &owner);
      if (!aim && IsApp(c, 2) && GoalVerb(Head(c))) { aim = Arg(c, 2); owner = RefId(Arg(c, 1)); }  //I want a fast pet: a thing wanted
      if (!aim || neg || (owner != SELF && owner != listener)) { continue; }  //its own or the listener's, not a character's (the wolf's)
      std::function<void(uint32_t)> walk = [&](uint32_t u) {
        if (uint32_t id = RefId(u); id >= FIRST_THING && id < ents.size()) {  //a fast pet: what it is and what it's like
          for (uint32_t tr : ents[id].Traits()) { if (std::string n = NounName(tr); !n.empty()) { out.push_back(n); } }
        }
        if (std::string n = NounName(u); !n.empty()) { out.push_back(n); return; }
        Term x = T(u);
        if (x.k == TK::App) { for (size_t i = 1; i < x.args.size(); i++) { walk(x.args[i]); } }
      };
      walk(aim);
    }
    return out;
  }
  //Is t (a question or conclusion, words or referents) about what an open goal is about?
  bool Pertinent(uint32_t t) const {
    std::vector<std::string> g = GoalNodes();
    if (g.empty()) { return false; }
    bool hit = false;
    std::function<void(uint32_t)> walk = [&](uint32_t u) {
      if (hit) { return; }
      if (std::string n = NounName(u); !n.empty() && IsIn(n, g)) { hit = true; return; }
      Term x = T(u);
      if (x.k == TK::App) { for (uint32_t a : x.args) { walk(a); } }
    };
    walk(t);
    return hit;
  }
  /* How much they'd want to hear conclusion f: about their goals 1; drawn from what they told (a rule of theirs, its
     premises theirs or conclusions from theirs) 0.6; resting on background they didn't give (a definition: the pig is
     domestic) 0.2; and what it implies counts (IMPLIED_W of the most an implication of it is worth: Tweety flies, so
     Tweety is fast, to someone who wants a fast pet) */
  static constexpr float IMPLIED_W = 0.9f;
  float Interest(const Fact& f, int depth = 2) const {
    float v = Own(f);
    if (depth > 0) { for (const Fact* g : Implications(f)) { v = std::max(v, IMPLIED_W * Interest(*g, depth - 1)); } }
    return v;
  }
  /* What conclusion f implies: the conclusions that rest on it (a reason with it as a premise). Thought, not said:
     they judge whether f is worth telling (Interest), and Tai::Implications lists them */
  std::vector<const Fact*> Implications(const Fact& f) const {
    std::vector<const Fact*> out;
    for (const Fact& g : facts) {
      if (&g == &f) { continue; }
      for (const Reason& r : g.why) { if (IsIn(f.term, r.premises)) { out.push_back(&g); break; } }
    }
    return out;
  }
  //Interest in f by itself (Interest without what it implies)
  float Own(const Fact& f) const {
    if (Pertinent(f.term)) { return 1; }
    for (const Reason& r : f.why) {
      bool theirs = !r.premises.empty() && r.rule && TheirOwn(r.rule);  //no rule (blew it down: it's down): what they said, again
      for (uint32_t p : r.premises) { theirs &= TheirOwn(p) || Drawn(p); }
      if (theirs) { return 0.6f; }
    }
    return 0.2f;
  }
  //Is t a conclusion of this mind's (not told by anyone)?
  bool Drawn(uint32_t t) const {
    for (const Fact& f : facts) { if (f.term == t) { return !f.Heard() && !f.why.empty(); } }
    return false;
  }
  //Is t asking what this mind is thinking about (what are you thinking about?)
  static bool ThinkingQ(uint32_t t) {
    if (!HeadIs(t, "QUESTION") || Arity(t) != 1) { return false; }
    bool neg = false;
    uint32_t c = Untensed(Arg(t, 1), neg);
    while (IsApp(c, 1) && IsTagSym(Head(c))) { c = Arg(c, 1); }  //PROGRESSIVE
    if (!IsApp(c) || Arity(c) != 2 || HeadNode(c) != CORE(about) || !IsWhWord(Arg(c, 2))) { return false; }
    uint32_t th = Arg(c, 1);
    return IsApp(th, 1) && HeadNode(th) == CORE(thinking) && (NodeId(Arg(th, 1)) == CORE(you) || RefId(Arg(th, 1)) == SELF);
  }
  static inline std::function<std::string()> musing;  //what it's thinking about, said (TAI.h Musing)

  /******************** PERSONALITY ***********************/
  /* This mind's traits (Persona.h, Data/personality.txt): scales in the dictionary (adjective > relative >
     personality: humor serious..funny, verbosity straightforward..talkative, sociability reserved..outgoing,
     perception observant..intuitive, warmth blunt..empathetic, approach avoidant..prospecting, energy calm..energetic),
     each -1..1: its base, moved by the situation (Situation: math, story, help, talk) and by what the listener asked
     (be serious, be more outgoing: World::Request, half a step each). What they change:
       verbosity     how much it says (Worth: detail times 1 + verbosity/2)
       sociability   telling what it concluded (worth times 1 + sociability/2); acknowledging praise
       approach      asking for help (worth times 1 + approach/2)
       warmth        acknowledging (with sociability); tact (Tact) when what it would say offends someone present:
                     empathetic (0.5 up) withholds it, between softens it (stupid => not very clever: Soften), blunt
                     (below 0) says it as it is
       humor         a lighter acknowledgement (Thank you, I try my best.)
       energy        acknowledgements exclaimed
     PROBLEM: perception (observant..intuitive) changes nothing yet: it should weigh guesses (opinions, predictions)
       against what's told
     PROBLEM: traits don't change with experience (praise for being funny, a listener who likes it brief) */
  struct TraitAsk { uint32_t who = 0; std::string trait; double by = 0; bool operator==(const TraitAsk&) const = default; };
  Bank<TraitAsk> traitAsks;
  std::string lastAct = "talk";  //what was just done: math (a proof), or talk (Situation)
  //The situation it's in: help (someone talking has a need), math (a proof was just asked), story (a story's timeline
  //is open), talk
  std::string Situation() const {
    for (const Fact& f : facts) {
      if (f.generic || !f.sure.Believed()) { continue; }
      bool neg = false;
      uint32_t c = Untensed(f.term, neg);
      if (!neg && IsApp(c, 2) && HeadNode(c) == CORE(being) && RefId(Arg(c, 1)) == listener && !AimsOf(Arg(c, 2)).empty()) { return "help"; }
    }
    if (lastAct == "math") { return "math"; }
    return line > 0 ? "story" : "talk";
  }
  //How much of trait (a personality scale: humor) it has now, -1..1
  double Trait(const std::string& trait) const {
    double v = persona.base.count(trait) ? persona.base.at(trait) : 0;
    if (auto it = persona.shifts.find(Situation()); it != persona.shifts.end() && it->second.count(trait)) { v += it->second.at(trait); }
    for (const TraitAsk& a : traitAsks) { if (a.who == listener && a.trait == trait) { v += a.by; } }
    return std::clamp(v, -1.0, 1.0);
  }
  //The personality scale adjective n is on (funny: humor), "" if none
  static std::string TraitOf(uint32_t n) {
    uint32_t p = CORE(personality);
    if (!n || !p || !tree.IsAnc(n, p)) { return ""; }
    while (n && tree.nodes[n].parent != p) { n = tree.nodes[n].parent; }
    return n ? tree.Name(n) : "";
  }
  //How to say what would offend: 'w' withhold, 's' soften, 'p' plainly (by warmth)
  char Tact() const {
    double w = Trait("warmth");
    return w >= 0.5 ? 'w' : w >= 0 ? 's' : 'p';
  }
  /* t said kindly: a low word on an evaluative scale (stupid) as its scale's high word, denied and hedged (not very
     clever); bad as not very good */
  static uint32_t Soften(uint32_t t) {
    Term x = T(t);
    if (x.k == TK::App) {
      std::vector<uint32_t> a;
      for (size_t i = 1; i < x.args.size(); i++) { a.push_back(Soften(x.args[i])); }
      return MkApp(x.args[0], a);
    }
    if (Goodness(t) >= 0) { return t; }
    uint32_t n = NodeOf(t), sc = tree.nodes[n].parent;
    for (uint32_t k = 1; k < tree.nodes.size(); k++) {
      if (tree.nodes[k].parent != sc || !tree.nodes[k].live || !tree.Flag(k, "high")) { continue; }
      uint32_t c = tree.nodes[k].name;
      return MkApp(W(CORE(not_)), {MkApp(W(CORE(very)), {SenseWord(c)})});
    }
    return t;
  }
  //t as it'd be said with tact; 0 if withheld
  uint32_t Tactful(uint32_t t) const {
    if (!Offends(t)) { return t; }
    char m = Tact();
    return m == 'w' ? 0 : m == 's' ? Soften(t) : t;
  }
  //Praise or thanks acknowledged as its personality has it ("" for nothing): You are welcome. Thank you. I am sorry.
  std::string Acknowledge(uint32_t t, int praise) const {
    double social = Trait("sociability") + Trait("warmth");
    std::string end = Trait("energy") > 0.3 ? "!" : ".";
    if (praise < 0) { return Trait("warmth") > 0.2 ? "I am sorry" + end : ""; }
    if (social <= 0.2) { return ""; }
    bool thanks = false;
    uint32_t th = CORE(thanking);
    std::function<void(uint32_t)> walk = [&](uint32_t u) {
      Term x = T(u);
      if (x.k == TK::App) { for (uint32_t a : x.args) { walk(a); } return; }
      if (uint32_t n = NodeOf(u); n && th && (n == th || tree.IsAnc(n, th))) { thanks = true; }
    };
    walk(t);
    if (thanks) { return "You are welcome" + end; }
    return Trait("humor") > 0.3 ? "Thank you, I try my best" + end : "Thank you" + end;
  }

  /******************** EMOTIONS ***********************/
  /* What an event does to someone's goals, felt (Feel, when told; Tai::Emotions lists them; how did the pig feel?):
       met their goal                  happy (1)          the wolf ate the pig: the wolf
       failed their goal               disappointed (-.8) the wolf could not eat the pig
       harmed them                     sad (-1)           harm stops every goal they have, stated or not (alive, they
                                                          have some): the verb's harm flag (hit, bite, eat, kill; die:
                                                          harm subject), or its definition's (causes die; under kill, injure)
       a goal to harm them             afraid (-.7)       the wolf wanted to eat the first pig: the first pig
       its means, toward them          afraid (-.6)       the wolf blew the house down (the house the pig built, ran
                                                          to): the threat closes in; the owner hopeful (.3)
       its means or aim failing        relieved (.6..8)   the wolf could not blow the third house down; the owner
                                                          disappointed
       nearly harmed                   afraid (-.8)       a car almost hit me, and a lesson: what they did just before
                                                          they should not do (an opinion, its reason the near miss:
                                                          you should not run into the road)
     Surprise is the mind's own: its model was wrong, good news or bad. How sure it was of otherwise when told: a
     conclusion it had drawn (Tweety is a bird, birds fly: Tweety does not fly), or a habit (the wolf blew down two
     houses: could not blow down the third, 2/3). An expected event is the reverse (expected): what can be made again.
     A felt event is remembered longer (FADING): stability × (1 + EMOTION_W × intensity), intensity the strongest
     feeling, a character's felt along by EMPATHY (more the warmer it is: PERSONALITY), surprise by SURPRISE_W
     PROBLEM: a dangerous kind near (a wolf came to the house: wolves eat animals) isn't a threat until a goal is told
     PROBLEM: no anger (someone else blocked a goal), pride or shame (one's own act met or failed one), nor feelings
     about others' feelings (the brothers glad the pig was saved); saving isn't known as stopping harm */
  static constexpr float EMOTION_W = 1.0f;   //how much the strongest feeling lengthens a memory (1: doubles it at full)
  static constexpr float SURPRISE_W = 1.0f;  //and surprise
  static constexpr float EMPATHY = 0.5f;     //a character's feelings, felt along by the reader: half (warmth 0)
  static constexpr float SURPRISED_AT = 0.3f;  //surprise under which it isn't said to be
  //Told fact f's event (Event), its polarity as told too: the china did not break is breaking(@4), told against
  static uint32_t Told(const Fact& f, bool& neg, bool& near) {
    uint32_t c = Event(f.term, neg, near);
    if (!f.just.empty() && std::ranges::all_of(f.just, [](const Just& j) { return j.against; })) { neg = !neg; }
    return c;
  }
  //t's event without tense, negation and almost/nearly (near): almost(PAST(hit(a(car), @2))) => hit(@3, @2)
  static uint32_t Event(uint32_t t, bool& neg, bool& near) {
    for (;;) {
      uint32_t u = Untensed(t, neg);
      Term x = T(u);
      if (x.k == TK::App && x.args.size() == 2 && (Name(x.args[0]) == "almost" || Name(x.args[0]) == "nearly")) { near = true; t = x.args[1]; continue; }
      return u;
    }
  }
  //Does who have goals to be stopped: a person or animal (this mind and who it talks to too)
  bool Animate(uint32_t id) const {
    if (!id || id >= ents.size()) { return false; }
    if (id == SELF || id == SPEAKER || id == listener) { return true; }
    return IsPerson(ents[id]) || IsAnimal(ents[id]) || TermStr(ents[id].head).ends_with("*");  //wolf*: a guess that acts
  }
  //The clause whose head is the verb, under particles and places (down(blowing(@4), @5) => blowing(@4))
  static uint32_t VerbClause(uint32_t c) {
    Term x = T(c);
    if (x.k != TK::App || x.args.size() < 2) { return 0; }
    if (IsVerb(x.args[0])) { return c; }
    return IsClause(x.args[1]) ? VerbClause(x.args[1]) : 0;
  }
  //Is verb word v one that harms (the dictionary's harm flag, else its definition: causes die, or under kill, injure, ...)?
  //subj: it harms its doer (die)
  static bool Harms(uint32_t v, bool& subj) {
    if (uint32_t n = NodeOf(v)) {
      const Prop* p = tree.PropOf(n, "harm");
      if (!p || !p->On()) { return false; }
      subj = p->Has("subject");
      return true;
    }
    std::string w = Name(v);
    if (!w.ends_with("*")) { return false; }
    w.pop_back();
    static const std::set<std::string> harm = {"kill", "injure", "hurt", "harm", "wound", "attack", "murder", "die"};
    if (harm.contains(w)) { subj = w == "die"; return true; }
    return false;
  }
  //Who event clause c harms (an animate referent), 0 if none: the wolf bit the pig => the pig
  uint32_t Victim(uint32_t c) const {
    uint32_t vc = VerbClause(c);
    bool subj = false;
    if (!vc || !Harms(Head(vc), subj)) { return 0; }
    uint32_t id = subj ? RefId(Arg(vc, 1)) : Arity(vc) >= 2 ? RefId(Arg(vc, 2)) : 0;
    return Animate(id) ? id : 0;
  }
  //Who did clause c, or a group they're in (the two pigs ran: the first pig is one): is who among them?
  bool Among(uint32_t doer, uint32_t who) const {
    if (doer == who) { return true; }
    if (!doer || doer >= ents.size()) { return false; }
    if (IsIn(who, ents[doer].Members())) { return true; }
    if (who >= ents.size()) { return false; }
    if (ents[who].in == doer) { return true; }
    const Entity& g = ents[doer];  //the two pigs: some pigs, probably with the first among them (who they are isn't kept)
    if (g.Owner() && g.Owner() < ents.size() && g.Owner() != who && (g.plural || g.count > 1) && ents[g.Owner()].in && ents[who].in == ents[g.Owner()].in) { return true; }  //his brothers: the others of his group (the third pig's: the first and second)
    return g.Members().empty() && (g.plural || g.count > 1) && g.Kind() && ents[who].Kind() && tree.Is(ents[who].Kind(), g.Kind());
  }
  //Is event c toward who: about them, or what they made, have or went to (the wolf blew the house down: the house the
  //first pig built, or ran to) on line before when
  bool Toward(uint32_t c, uint32_t who, int line, int when) const {
    if (Mentions(c, who)) { return true; }
    for (const Fact& f : facts) {
      bool n = false;
      if (f.generic || f.line != line || !f.when || f.when >= when) { continue; }
      uint32_t h = Untensed(f.term, n);
      if (n || !Among(Agent(h), who)) { continue; }
      bool tied = false;
      ForRefs(h, [&](uint32_t id) { if (id != who && !Among(id, who) && Mentions(c, id)) { tied = true; } });
      if (tied) { return true; }
    }
    return false;
  }
  //Was goal g met before when (a goal already met is done with: what follows isn't its means)
  bool MetBefore(const Goal& g, int when) const {
    for (const Fact& h : facts) {
      bool n = false;
      if (!h.generic && h.line == g.line && h.when > g.when && h.when < when && Serves(g.aim, Untensed(h.term, n)) && !n && h.sure.Believed()) { return true; }
    }
    return false;
  }
  //What told event e did to who it touched (see EMOTIONS)
  std::vector<Feeling> Appraise(const Fact& e) const {
    std::vector<Feeling> out;
    auto feel = [&](uint32_t who, float v, const char* k, uint32_t about) {
      if (!Animate(who)) { return; }
      for (Feeling& f : out) {
        if (f.who != who) { continue; }
        if (std::abs(v) > std::abs(f.val)) { f = {who, v, k, about}; }  //the strongest: harm outweighs hope
        return;
      }
      out.push_back({who, v, k, about});
    };
    if (e.generic || !e.Heard() || !e.when) { return out; }
    bool neg = false, near = false;
    uint32_t c = Told(e, neg, near), doer = Agent(c);
    if (uint32_t v = Victim(c)) {
      if (near && !neg) { feel(v, -0.8f, "afraid", 0); }                 //a car almost hit me
      else if (neg) { if (doer && doer != v) { feel(v, 0.5f, "relieved", 0); } }  //the wolf could not bite the pig
      else { feel(v, -1, "sad", 0); }                                    //the wolf bit the pig
    }
    if (uint32_t x = Spared(c); x && !neg) {  //the third pig saved his brothers: they, and who an outcome would have harmed among them
      feel(x, 0.8f, "relieved", 0);
      for (const Goal& g : Goals()) { if (uint32_t gv = Victim(g.aim); gv && g.line == e.line && Among(x, gv)) { feel(gv, 0.8f, "relieved", g.fact); } }
    }
    if (uint32_t x = !neg && IsApp(c, 2) && NodeOf(Head(c)) == CORE(being) ? RefId(Arg(c, 1)) : 0; x && Animate(ents[x])) {  //he could not escape, and now he's free: what he had failed at came about
      for (const Fact& f : facts) {
        bool fn = false;
        uint32_t fc = f.generic || f.line != e.line || f.when >= e.when ? 0 : Untensed(f.term, fn);
        if (IsApp(fc, 1) && tree.Name(NodeOf(Head(fc))) == "could") { fc = Untensed(Arg(fc, 1), fn); }
        if (fc && fn && Attains(fc, c)) { feel(x, 1, "happy", f.term); break; }
      }
    }
    for (const Goal& g : Goals()) {
      if (g.line != e.line || g.when > e.when) { continue; }
      uint32_t gv = Victim(g.aim);  //whom the goal would harm
      if (g.guessed && g.act == e.term) { if (gv) { feel(gv, -0.7f * std::min(1.0f, Chance(hyps[g.hyp], e.when) / GUESS_P), "afraid", g.fact); } continue; }  //a wolf came to the first house: probably to eat the first pig
      if (g.fact == e.term) { if (gv) { feel(gv, -0.7f, "afraid", g.fact); } continue; }  //he wanted to eat the first pig
      if (g.when == e.when || MetBefore(g, e.when)) { continue; }
      if (Serves(g.aim, c) || Attains(g.aim, c)) {
        if (near) { feel(g.owner, -0.5f, "disappointed", g.fact); if (gv) { feel(gv, -0.8f, "afraid", g.fact); } }
        else if (!neg) { feel(g.owner, 1, "happy", g.fact); if (gv) { feel(gv, -1, "sad", g.fact); } }
        else { feel(g.owner, -0.8f, "disappointed", g.fact); if (gv) { feel(gv, 0.8f, "relieved", g.fact); } }
        continue;
      }
      if (doer != g.owner || !gv || !Toward(c, gv, e.line, e.when)) { continue; }  //its means, toward its victim
      if (!neg) { feel(gv, -0.6f, "afraid", g.fact); feel(g.owner, 0.3f, "hopeful", g.fact); }
      else { feel(g.owner, -0.6f, "disappointed", g.fact); feel(gv, 0.6f, "relieved", g.fact); }
    }
    return out;
  }
  //The event as a kind of act: its doer's verb, other referents any (down(blowing(@4), @5) => down(blowing(@4), _))
  static std::string ActKey(uint32_t t, uint32_t doer) {
    std::function<uint32_t(uint32_t)> key = [&](uint32_t u) -> uint32_t {
      if (uint32_t id = RefId(u)) { return id == doer ? u : MkTag("_"); }
      Term x = T(u);
      if (x.k != TK::App) { return u; }
      std::vector<uint32_t> as;
      for (int i = 1; i < x.args.size(); i++) { as.push_back(key(x.args[i])); }
      return MkApp(x.args[0], as);
    };
    return TermStr(key(t));
  }
  //A habit: how many times before e its doer did the same kind of act on its line (the wolf blew two houses down)
  int Habit(const Fact& e) const {
    bool neg = false, near = false;
    uint32_t c = Told(e, neg, near), doer = Agent(c);
    if (!doer) { return 0; }
    std::string k = ActKey(c, doer);
    int n = 0;
    for (const Fact& h : facts) {
      bool hn = false, hr = false;
      if (&h == &e || h.generic || h.line != e.line || !h.when || h.when >= e.when) { continue; }
      uint32_t hc = Told(h, hn, hr);
      if (!hn && !hr && Agent(hc) == doer && ActKey(hc, doer) == k) { n++; }
    }
    return n;
  }
  //Told event f: what it did to whom, how surprising (what the mind expected: a conclusion, a habit), the lesson of
  //a near miss. Called once, when it's first told
  //Where the fact is afterwards: a story heard before is recognized by it, and it's put with the first telling's (Retell)
  size_t Feel(Fact& f, float surprise, float expected) {
    bool neg = false, near = false;
    uint32_t c = Told(f, neg, near);
    if (int k = Habit(f)) {  //two houses blown down: a third expected
      float h = k / (k + 1.f);
      if (neg || near) { surprise = std::max(surprise, h); } else { expected = std::max(expected, h); }
    }
    size_t fi = &f - facts.data();
    //Each may add facts, and the list then moves: f is asked for again
    Observe(facts[fi]);     //what followed what (PAIRS)
    const uint32_t was = facts[fi].term;
    const size_t n = facts.size();
    Recognize(facts[fi]);   //a story heard before? (LIFE)
    if (facts.size() < n) {  //the retelling's facts said again are gone from the list
      const uint32_t t = Renamed(was, alias);
      const size_t at = fi - std::min(fi, n - facts.size());  //where it is if it's still its own
      if (at < facts.size() && facts[at].term == t) { fi = at; }
      else {  //the first telling's now: felt when that was told
        auto it = std::ranges::find(facts, t, &Fact::term);
        return it == facts.end() ? facts.size() : it - facts.begin();
      }
    }
    Resolve(facts[fi]);     //an act's reason told (MOTIVES)
    Anticipate(facts[fi]);  //why? (OUTCOMES)
    Fact& e = facts[fi];
    float ended = 0;
    e.shift = Shift(e, ended);
    surprise = std::max(surprise, ended);  //what was likely didn't happen
    if (!neg) {  //a guessed goal told: expected
      bool n2 = false;
      uint32_t o = 0, aim = AimOf(Untensed(e.term, n2), &o);
      //for (const Goal& g : guesses) { if (aim && g.owner == o && (Serves(g.aim, aim) || Serves(aim, g.aim))) { expected = std::max(expected, g.p); } }
      for (const Hyp& h : hyps) { if (aim && h.aim && h.owner == o && (Serves(h.aim, aim) || Serves(aim, h.aim))) { expected = std::max(expected, Chance(h, e.when - 1)); } }
    }
    e.surprise = surprise;
    e.expected = expected;
    e.felt = Appraise(e);
    if (!near) { return fi; }
    uint32_t v = Victim(c);
    if (!v) { return fi; }
    const Fact* before = nullptr;  //the lesson: what they did just before (I ran into the road)
    for (const Fact& h : facts) {
      bool hn = false, hr = false;
      if (&h == &e || h.generic || h.line != e.line || !h.when || h.when >= e.when) { continue; }
      uint32_t hc = Told(h, hn, hr);
      if (!hn && !hr && Agent(hc) == v && !Victim(hc)) { before = &h; }
    }
    if (!before) { return fi; }
    bool hn = false, hr = false;
    uint32_t act = Event(before->term, hn, hr);
    Opine(MkApp(W(CORE(should)), {Negated(act)}), {before->term, e.term}, 0, GUESS);  //you should not run into the road
    return fi;
  }
  //How strongly event f is felt by this mind, 0..1: the strongest feeling (a character's felt along), or surprise
  double Intensity(const Fact& f) const {
    double v = SURPRISE_W * f.surprise;
    double emp = EMPATHY * (1 + Trait("warmth") / 2);
    for (const Feeling& x : f.felt) {
      double w = x.who == SELF || x.who == SPEAKER || x.who == listener ? 1 : emp;
      v = std::max(v, w * std::abs(x.val));
    }
    return std::min(1.0, v);
  }
  //What who felt, strongest first then latest: (feeling, the event)
  std::vector<std::pair<Feeling, const Fact*>> FeelingsOf(uint32_t who) const {
    std::vector<std::pair<Feeling, const Fact*>> out;
    for (const Fact& f : facts) { for (const Feeling& x : f.felt) { if (x.who == who) { out.push_back({x, &f}); } } }
    std::ranges::stable_sort(out, [](auto& a, auto& b) { return std::abs(a.first.val) > std::abs(b.first.val); });
    return out;
  }
  //A question how someone felt (how did the first pig feel?): who, 0 if t isn't one
  uint32_t FeelQ(uint32_t t) {
    feelAt = 0;
    if (NodeOf(Head(t)) == CORE(when) && Arity(t) == 2 && IsClause(Arg(t, 2))) {  //when he was free: the last time it was so
      const uint32_t who = FeelQ(Arg(t, 1));
      if (!who) { return 0; }
      bool n = false;
      asking = true;
      const uint32_t c = Resolve(Untensed(Arg(t, 2), n));
      asking = false;
      for (const Fact& f : facts) { bool fn = false, fr = false; if (!f.generic && f.when && f.Heard() && Told(f, fn, fr) == c && fn == n) { feelAt = std::max(feelAt, f.when); } }
      return who;
    }
    if ((NodeOf(Head(t))) != CORE(how) || Arity(t) != 1 || !HeadIs(Arg(t, 1), "QUESTION")) { return 0; }
    bool neg = false;
    uint32_t c = Untensed(Arg(Arg(t, 1), 1), neg);
    if (IsApp(c, 2) && BranchNodeOf(Head(c)) == CORE(preposition)) { feelEnd = true; c = Arg(c, 1); }  //at(feeling(the(boy), _), the(ending))
    if (!IsApp(c) || Arity(c) < 1 || tree.Name(NodeOf(Head(c))) != "feeling") { return 0; }
    feelWhen = Arity(c) == 2 && Name(Arg(c, 2)) != "_";  //... when he was free?
    asking = true;
    uint32_t r = Resolve(Arg(c, 1));
    asking = false;
    return RefId(r);
  }
  int feelAt = 0;  //when it was asked of (a fact's), 0 if it wasn't, or isn't known
  bool feelEnd = false, feelWhen = false;  //the question FeelQ read asked of the end, or of when something was so
  //What who was told to feel (PAST(being(@4, sad))), the latest: its fact, null if none
  const Fact* ToldMood(uint32_t who) const {
    const Fact* out = nullptr;
    for (const Fact& f : facts) {
      bool n = false;
      uint32_t c = f.generic || !f.Heard() || !f.sure.Believed() ? 0 : Untensed(f.term, n);
      if (!c || n || !IsApp(c) || Arity(c) != 2 || RefId(Arg(c, 1)) != who) { continue; }
      uint32_t h = NodeOf(Head(c)), a = Arg(c, 2);
      if (h != CORE(being) && h != CORE(becoming) && tree.Name(h) != "feeling") { continue; }
      while (IsApp(a, 1) && BranchNodeOf(Head(a)) == CORE(adverb)) { a = Arg(a, 1); }
      uint32_t y = NodeOf(a);
      if (y && tree.Is(y, CORE(mood)) && (!out || f.when >= out->when)) { out = &f; }
    }
    return out;
  }
  //How who felt: the strongest feeling, said with what caused it (The first pig was afraid because the wolf wanted to
  //eat the first pig); 0 if none
  uint32_t Felt(uint32_t who) {
    auto fs = FeelingsOf(who);
    if (feelEnd) { std::ranges::stable_sort(fs, [](auto& a, auto& b) { return a.second->when > b.second->when; }); }  //as things ended
    const Fact* told = ToldMood(who);
    if (feelAt) {  //as it was then: not a mood told long before it (angry when woken, happy when free)
      std::vector<std::pair<Feeling, const Fact*>> then;
      for (auto& x : fs) { if (x.second->when == feelAt) { then.push_back(x); } }
      if (!then.empty() && !(told && told->when >= feelAt)) { fs = then; told = nullptr; }
    }
    if (told && (fs.empty() || !feelEnd || told->when >= fs[0].second->when)) {  //said outright: the boy was sad because the dog ran away
      std::vector<bool> said(ents.size(), true);
      const Fact* why = nullptr;
      for (auto& [e, cs] : causes) { if (e == told->term && !cs.empty()) { for (const Fact& f : facts) { if (f.term == cs[0]) { why = &f; } } } }
      uint32_t is = Speakable(told->term, said);
      bool n = false, nr = false;
      if (why) { Told(*why, n, nr); }
      return why ? MkApp(W(CORE(because)), {is, Speakable(n ? Negated(why->term) : why->term, said)}) : is;
    }
    if (fs.empty()) { return 0; }
    // the latest of the strongest
    size_t best = 0;
    for (size_t i = 1; !feelEnd && i < fs.size() && std::abs(fs[i].first.val) == std::abs(fs[0].first.val); i++) { best = i; }
    std::vector<bool> said(ents.size(), true);
    uint32_t was = MkApp(MkTag("PAST"), {MkApp(W(CORE(being)), {Ref(who), Word(fs[best].first.kind, "mood")})});
    const Fact* why = fs[best].second;
    bool n = false, nr = false;
    Told(*why, n, nr);
    return MkApp(W(CORE(because)), {Speakable(was, said), Speakable(n ? Negated(why->term) : why->term, said)});  //told it wasn't: said so
  }

  /******************** OUTCOMES ***********************/
  /* What could happen next, and how likely (Forecast: the outcome space at a moment of a timeline), kept up as each
     event is told: the mind is always predicting. Outcomes come from goals, told or guessed:
       why?        an act with no goal known to explain it (a wolf came to the first house) asks why (Anticipate):
                   what its doer's kind does (its drives: the behavior slot, carnivores eat animals; else the classes
                   it's linked to, read in its definition: carnivorous, feeding on animals) to someone the act is toward (the
                   first pig built the first house) is guessed as its goal: probably to eat the first pig (GUESS_P).
                   Without contention (no one there) nothing is guessed. A goal told later that it is replaces it,
                   expected (it fades as what can be made again). No drive known: wondered, unanswered (whys)
       likely      a goal's aim starts at GOAL_P (told) or its guess's; each means of the owner toward its victim moves
                   it up (MEANS_W of what's left: the wolf blew the house down), a failed one down (FAIL_W: could not
                   blow the third house down); met or failed, it's no longer an outcome but what happened
       prevented   an act that prevents harm (the dictionary's prevents harm: save, rescue, protect) to who an outcome
                   would harm ends it (p 0); with none foreseen it says there was one (IMPLIED_P): the third pig saved
                   his brothers => his brothers would have been hurt
     How much an event moves the space (shift: the sum of the changes, what it made or ended included) is how much it
     matters: it lasts (FADING: SHIFT_W), and what ends an outcome that was likely surprises (as likely as it was)
     PROBLEM: one guess per act, by the first drive that finds someone; drives are only eating-like (who to do it to)
     PROBLEM: outcomes are only goals' aims: what a state leads to (a hungry wolf hunts) and what usually follows an
     event aren't predicted yet (CHANGES: causes from stories) */
  static constexpr float GOAL_P = 0.6f;     //a told goal's aim, at first
  static constexpr float GUESS_P = 0.6f;    //a guessed goal (times the drive's share)
  static constexpr float MEANS_W = 0.3f;    //a means toward it closes this much of the rest
  static constexpr float FAIL_W = 0.5f;     //a failed means takes this much away
  static constexpr float IMPLIED_P = 0.7f;  //a harm prevented that wasn't foreseen: how likely it was, said after
  static constexpr float SURE_AT = 0.9f;    //an outcome said as what will happen, not probably
  struct Outcome {
    uint32_t aim = 0;      //what could happen: eating(@11, @5)
    uint32_t goal = 0;     //the goal fact it's the aim of
    uint32_t owner = 0, victim = 0;
    float p = 0;
    bool guessed = false;
    bool operator==(const Outcome&) const = default;
  };
  Bank<Goal> guesses;  //goals guessed to explain acts (Anticipate)
  Bank<std::pair<uint32_t, uint32_t>> whys;  //(an act asked why of, the answer: 0 none known), in order: thought
  //Does act clause c prevent harm, and to whom (saving(@9, @13) => @13)
  uint32_t Spared(uint32_t c) const {
    uint32_t vc = VerbClause(c), n = vc ? NodeOf(Head(vc)) : 0;
    const Prop* pr = n ? tree.PropOf(n, "prevents") : nullptr;
    if (!pr || !pr->Has("harm") || Arity(vc) < 2) { return 0; }
    return RefId(Arg(vc, 2));
  }
  //What a kind does to others (its drives): (verb word, the kind it's done to, how many do it)
  struct Drive { uint32_t verb = 0, to = 0; float share = 1; bool operator==(const Drive&) const = default; };
  std::vector<Drive> Drives(uint32_t k) const {
    std::vector<Drive> out;
    if (!k) { return out; }
    for (const SlotEntry& sl : tree.SlotEntries(k, CORE(behavior))) {  //carnivores eat animals
      Term v = T(sl.val);
      if (!sl.sure.Believed() || sl.share.None() || v.k != TK::App || v.args.size() < 3) { continue; }
      if (uint32_t to = KindIn(v.args[2])) { out.push_back({v.args[0], to, sl.share.All() ? 1 : sl.share.Mid()}); }
    }
    for (uint32_t a : tree.Lineage(k)) {  //carnivorous: feeding on animals (its definition)
      if (!IsAdjective(a)) { continue; }
      if (uint32_t to = Feeds(tree.Name(a))) { out.push_back({W(CORE(eating)), to, 1}); }
    }
    return out;
  }
  //The kind an adjective's definition says it feeds on (carnivorous: feeding on animals => animal), 0 if none
  static uint32_t Feeds(const std::string& adj) {
    for (uint32_t s : tree.SensesOf(adj)) {
      const Prop* p = IsAdjective(tree.senses[s].node) ? tree.PropOf(tree.senses[s].node, "feeds") : nullptr;
      std::string no;
      if (p && !p->words.empty()) { if (const uint32_t n = tree.Find(p->words[0], no)) { return n; } }
    }
    return 0;
  }
  //Is clause c done on purpose: done, or going somewhere (not being or having, seeing, falling)?
  static bool Deliberate(uint32_t c) {
    uint32_t vc = VerbClause(c), vn = vc ? NodeOf(Head(vc)) : 0;
    if (!vn || tree.Flag(vn, "state")) { return false; }  //being, having: nothing done
    return tree.Is(vn, CORE(doing)) || tree.Is(vn, CORE(moving)) || tree.Flag(vn, "benefits") || tree.Flag(vn, "harm") || (Arity(vc) == 2 && RefId(Arg(vc, 2)) && OnlyDone(vn));
  }
  //A verb learned from a page that leads to nothing more than something done (fixing: fastening): no perceiving, thinking or saying, as far as
  //is known, so doing it to something is an act
  static bool OnlyDone(uint32_t v) {
    while (v && tree.nodes[v].parent != CORE(action)) { v = tree.nodes[v].parent; }
    return v && tree.nodes[v].props.contains("from");
  }
  //Told event e: if its doer's act isn't explained by a goal of theirs, why? A drive of their kind toward someone the act
  //is toward is guessed as the goal (see OUTCOMES)
  void Anticipate(const Fact& e) {
    bool neg = false, near = false;
    uint32_t c = Told(e, neg, near), a = Agent(c);
    if (neg || near || !e.when) { return; }
    if (Need(e)) { return; }  //a need: a goal of its own (NEEDS)
    if (!a || a >= ents.size() || a == SELF || !Animate(a) || AimOf(c)) { return; }
    uint32_t vc = VerbClause(c), vn = vc ? NodeOf(Head(vc)) : 0;
    //if (!vn || tree.Flag(vn, "state")) { return; }  //being, having: nothing done
    //if (!tree.Is(vn, CORE(doing)) && ...) { return; }  //meant: done, or going somewhere (not seeing, falling)
    if (!Deliberate(c)) { return; }
    for (const Goal& g : Goals(a)) { if (g.line == e.line && g.status == 'o' && (!g.guessed || Chance(hyps[g.hyp], e.when) >= CLEAR_P)) { return; } }  //an open goal explains it (probably)
    std::vector<uint32_t> others;  //who it's toward: someone, or what they made, have or went to
    for (uint32_t id = SELF; id < ents.size(); id++) {
      if (id != a && !Among(a, id) && !ents[id].hidden && Animate(id) && ents[id].Members().empty() && !ents[id].plural && Toward(c, id, e.line, e.when + 1)) { others.push_back(id); }
    }
    std::vector<std::pair<const Learnt*, float>> learned = MotivesOf(vn, ents[a].Kind());  //what acts of its class were done for (MOTIVES)
    if (others.empty() && learned.empty()) { return; }  //no one there and nothing known of acts like it: no contention
    size_t from = hyps.size();
    actOther[e.term] = OtherOf(vn, ents[a].Kind());
    acted[{vn, ents[a].Kind()}]++;
    uint32_t tense = IsApp(e.term) && IsTagSym(Head(e.term)) ? Head(e.term) : MkTag("PAST");
    auto add = [&](uint32_t aim, uint32_t claim, uint32_t target, float prior, const char* why) {
      for (size_t i = from; i < hyps.size(); i++) { if (aim && hyps[i].aim == aim) { hyps[i].prior = std::max(hyps[i].prior, prior); return; } }  //carnivorous and predatory: one guess
      Hyp h;
      h.act = e.term;
      h.owner = a;
      h.aim = aim;
      h.claim = claim ? claim : MkApp(tense, {MkApp(W(CORE(wanting)), {Ref(a), aim})});
      h.target = target;
      h.prior = prior;
      h.when = e.when;
      h.line = e.line;
      h.why = why;
      h.key = TermStr(RolePat(Untensed0(h.claim), c));
      hyps.push_back(h);
    };
    /*if (Benefits(c)) {  //a stranger gave me a gift: kind, or wanting something back (until more is seen)
      for (uint32_t r : others) {
        if (!Mentions(c, r)) { continue; }
        add(0, MkApp(tense, {MkApp(W(CORE(being)), {Ref(a), W(CORE(kind_adjective))})}), r, KIND_P, "kind");
        add(MkApp(W(CORE(from)), {MkApp(W(CORE(getting)), {Ref(a), W(CORE(something))}), Ref(r)}), 0, r, FAVOR_P, "favor");
        break;
      }
    }*/
    for (auto [m, prior] : learned) {  //a stranger gave me a gift: as gifts were given before (kind, or wanting money)
      uint32_t core = FromRoles(m->claim, c);
      uint32_t aim = 0, tgt = 0;
      if (uint32_t w = Wanted(core)) {
        aim = IsClause(w) ? w : MkApp(W(CORE(getting)), {Ref(a), w});  //wanting money: to get money
        ForRefs(w, [&](uint32_t id) { if (!tgt && id != a) { tgt = id; } });
      }
      if (const uint32_t ac = aim ? VerbClause(aim) : 0; ac && Arity(ac) > 1 && Arg(ac, 1) == Arg(ac, 2) && Flagged(Head(ac), "harm")) { continue; }  //the wolf wanted to eat a pig: no pig wants to be eaten by itself
      add(aim, MkApp(tense, {core}), tgt, prior, "learned");
      if (hyps.size() > from) { hyps.back().key = m->key; }
    }
    for (const Fact& f : facts) {  //afraid then (the first pig ran to the second house): fleeing
      if (f.line != e.line || !f.when || f.when >= e.when) { continue; }
      for (const Feeling& x : f.felt) {
        if (x.who != a || std::string(x.kind) != "afraid") { continue; }
        add(0, MkApp(tense, {MkApp(W(CORE(being)), {Ref(a), Word("afraid", "mood")})}), 0, FEAR_P, "fear");
        break;
      }
      if (hyps.size() > from && hyps.back().why == "fear") { break; }
    }
    for (const Drive& d : Drives(ents[a].Kind())) {  //what its kind does to others: to eat the first pig
      for (uint32_t r : others) {
        //if (!ents[r].kind || !tree.Is(ents[r].kind, d.to)) { continue; }
        if (!KindOf(r) || !tree.Is(KindOf(r), d.to)) { continue; }  //Mary: a person, so an animal
        add(MkApp(d.verb, {Ref(a), Ref(r)}), 0, r, GUESS_P * d.share, "drive");
        break;
      }
    }
    whys.push_back({e.term, hyps.size() > from ? hyps[from].claim : 0});
  }
  //The outcome space of timeline line after the event at when (upto): goals' aims still open, how likely
  std::vector<Outcome> Forecast(int line, int upto) const {
    std::vector<Outcome> out;
    for (const Goal& g : Goals()) {
      if (g.line != line || g.when > upto) { continue; }
      //Outcome o{g.aim, g.fact, g.owner, Victim(g.aim), g.guessed ? g.p : GOAL_P, g.guessed};
      Outcome o{g.aim, g.fact, g.owner, Victim(g.aim), GOAL_P, g.guessed};  //how likely it's met if it's the goal; a guess times how likely it is
      float intent = g.guessed ? Chance(hyps[g.hyp], upto) : 1;
      bool over = false;
      bool gn = false, gr = false;
      uint32_t state = g.guessed ? Event(g.act, gn, gr) : 0;
      for (const Fact& h : facts) {
        bool n = false, nr = false;
        if (h.generic || h.line != line || h.when <= g.when || h.when > upto) { continue; }
        uint32_t hc = Told(h, n, nr);
        if (state && n && hc == state) { over = true; break; }  //a need gone (the wolf was not hungry anymore)
        if (Serves(g.aim, hc) && !nr) { over = true; break; }  //met or failed: what happened, not what could
        if (uint32_t x = Spared(hc); x && !n && o.victim && Among(x, o.victim)) { over = true; break; }  //saved
        if (Agent(hc) != g.owner || !o.victim || !Toward(hc, o.victim, line, h.when)) { continue; }
        if (nr || !n) { o.p += (1 - o.p) * MEANS_W; } else { o.p *= 1 - FAIL_W; }
      }
      if (g.guessed) {  //a need denied (the wolf was not hungry): the same fact, doubted now
        for (const Fact& h : facts) { if (h.term == g.act && !h.sure.Believed()) { over = true; } }
      }
      o.p *= intent;
      if (!over && o.p > 0.01f) { out.push_back(o); }
    }
    for (const Outcome& o : Follows(line, upto)) { out.push_back(o); }  //what usually follows what happened (PAIRS)
    return out;
  }
  //How much told event e moved its timeline's outcome space, and how likely what it ended was (ended: for surprise)
  float Shift(const Fact& e, float& ended) const {
    std::vector<Outcome> before = Forecast(e.line, e.when - 1), after = Forecast(e.line, e.when);
    float sh = 0;
    ended = 0;
    for (const Outcome& b : before) {
      auto it = std::ranges::find_if(after, [&](const Outcome& a) { return a.aim == b.aim; });
      if (it == after.end()) {  //it happened, failed or was prevented
        bool n = false, nr = false;
        uint32_t c = Told(e, n, nr);
        bool met = Serves(b.aim, c) && !n;
        sh += met ? 1 - b.p : b.p;
        if (!met) { ended = std::max(ended, b.p); }
      } else {
        sh += std::abs(it->p - b.p);
      }
    }
    for (const Outcome& a : after) { if (std::ranges::none_of(before, [&](const Outcome& b) { return b.aim == a.aim; })) { sh += a.p; } }
    bool n = false, nr = false;
    if (uint32_t x = Spared(Told(e, n, nr)); x && !n && ended == 0) { sh += IMPLIED_P; }  //saved from a harm not foreseen
    return sh;
  }
  /* What it expects on line after everything told so far: the open outcomes, likeliest first, said (The wolf will
     probably eat the first pig.) with how likely; and harms prevented that weren't foreseen (His brothers would have
     been hurt.) */
  std::vector<std::pair<uint32_t, float>> Outlook(int line) {
    std::vector<std::pair<uint32_t, float>> out;
    int last = 0;
    for (const Fact& f : facts) { if (f.line == line) { last = std::max(last, f.when); } }
    std::vector<bool> said(ents.size(), true);
    std::vector<Outcome> os = Forecast(line, last);
    std::ranges::stable_sort(os, [](const Outcome& a, const Outcome& b) { return a.p > b.p; });
    uint32_t fut = MkTag("FUTURE");
    for (const Outcome& o : os) { out.push_back({Speakable(MkApp(fut, {o.p >= SURE_AT ? o.aim : Probably(o.aim)}), said), o.p}); }
    for (const Fact& f : facts) {  //spared from a harm no one foresaw: there was one
      bool n = false, nr = false;
      if (f.generic || f.line != line || !f.when) { continue; }
      uint32_t x = Spared(Told(f, n, nr));
      float ended = 0;
      if (!x || n) { continue; }
      Shift(f, ended);
      if (ended > 0) { continue; }
      uint32_t hurt = MkApp(W(CORE(would)), {MkApp(MkTag("PERFECT"), {MkApp(W(CORE(being)), {Ref(x), Word("hurt", "")})})});
      out.push_back({Speakable(hurt, said), IMPLIED_P});
    }
    return out;
  }

  /******************** EXPLAINING ***********************/
  /* Why someone did something isn't one answer but several, each kept with how likely it is, the mind open until more
     is seen (Hyp: an explanation of an act; Chance):
       drive     what their kind does to someone the act is toward (the wolf came to the first house: to eat the pig)
       learned   what acts of its class were done for before (MOTIVES: a gift because kind, or wanting money)
       need      a need of theirs (NEEDS: the wolf was hungry: to eat)
       fear      afraid then (EMOTIONS: the first pig ran to the second house)
     Each starts at a prior; what they do next weighs it (likelihood ratios): doing or trying the aim ×4, a
     means toward its target ×2, a need told that the aim answers ×3, what acts went with the motive before
     (MOTIVES: Evidence); told outright, it's that (a goal or a trait said): Bears. Normalized among the
     act's explanations and OTHER_W (what it hasn't thought of): Chance. Under CLEAR_P none answers why: the question is
     hard (it can't answer it itself) and can be asked (WONDERING: whys)
     PROBLEM: priors are fixed; how often strangers who give want something back should be learned from what's seen */
  static constexpr float OTHER_W = 0.3f;   //an explanation not thought of: the mind stays open
  static constexpr int EVER = 1 << 30;     //after everything told
  static constexpr float CLEAR_P = 0.6f;   //an explanation this likely answers why
  //static constexpr float KIND_P = 0.5f;    //a kindness: they're kind (learned now: MOTIVES)
  //static constexpr float FAVOR_P = 0.4f;   //or they want something back
  static constexpr float NEED_P = 0.8f;    //a living thing in need seeks what it needs
  static constexpr float FEAR_P = 0.8f;    //afraid, it gets away
  struct Hyp {
    uint32_t act = 0, owner = 0;
    uint32_t aim = 0;     //a goal (0: a trait)
    uint32_t claim = 0;   //what's said: PAST(wanting(@11, eating(@11, @5))), PAST(being(@4, kind))
    uint32_t target = 0;  //who it's toward
    float prior = 0;
    int when = 0, line = 0;
    std::string why;      //drive, need, fear, learned
    std::string key;      //its motive (MOTIVES: the claim with the act's roles): what later acts are counted toward
    bool operator==(const Hyp&) const = default;
  };
  Bank<Hyp> hyps;
  //Is clause c done for someone (the dictionary's benefits: give, help)
  static bool Benefits(uint32_t c) {
    uint32_t vc = VerbClause(c), n = vc ? NodeOf(Head(vc)) : 0;
    return n && tree.Flag(n, "benefits");
  }
  //Does clause c ask for something (he asked me for money)
  static bool Asks(uint32_t c) {
    uint32_t vc = VerbClause(c), n = vc ? NodeOf(Head(vc)) : 0;
    return n && ((n) == CORE(asking) || tree.Name(n) == "begging" || tree.Name(n) == "demanding");
  }
  //How much what's told on h's line up to upto (and needs told of its owner) bears it out: a likelihood ratio
  float Bears(const Hyp& h, int upto) const {
    float s = 1;
    for (const Fact& f : facts) {
      if (f.generic || !f.Heard() || f.line != h.line || f.when > upto || !f.when) { continue; }
      bool n = false, nr = false;
      uint32_t c = Told(f, n, nr);
      if (uint32_t pre = NeedOf(f); pre && f.term != h.act && h.aim && !n) {  //hungry: to eat
        bool sn = false;
        uint32_t o = 0;
        if (Agent(pre) == h.owner && IsApp(pre) && IsApp(h.aim) && VerbClause(pre) && VerbClause(h.aim) && Head(VerbClause(pre)) == Head(VerbClause(h.aim))) { s *= 3; }
        (void)sn; (void)o;
      }
      if (f.when <= h.when) { continue; }
      bool n2 = false;
      uint32_t o = 0, ga = AimOf(Untensed(f.term, n2), &o);
      if (ga && o == h.owner && h.aim && (Serves(ga, h.aim) || Serves(h.aim, ga))) { return n2 ? 0 : 1e6f; }  //told: that's the goal
      if (h.claim) {
        bool hn = false, hr = false;
        if (TermStr(CanonTerm(Event(h.claim, hn, hr))) == TermStr(CanonTerm(c))) { return n || f.sure.Doubted() ? 0 : 1e6f; }  //told: he is kind / not
      }
      if (Agent(c) != h.owner) { continue; }
      if (h.aim && Serves(h.aim, c)) { s *= 4; }  //did it, or tried
      else if (h.aim && h.target && Toward(c, h.target, h.line, f.when)) { s *= 2; }  //a means
      //if (h.why == "kind") { if (Benefits(c) && !n) { s *= 2; } if (Victim(c) && !n) { s *= 0.3f; } if (Asks(c)) { s *= 0.5f; } }
      //if (h.why == "favor" && Asks(c)) { s *= 3; }
      //if (h.why == "favor" && T(c).k == TK::App && Arity(c) == 2 && GoalVerb(Head(c)) && !IsClause(Arg(c, 2)) && !n) { s *= 5; }  //he wants money
      if (!n) { s *= Evidence(h.key, VerbOf(c)); }  //what acts like it went with before (MOTIVES: asking for money, then wanting money)
    }
    return s;
  }
  //How likely explanation h is after the event at upto, among its act's others and what it hasn't thought of
  float Chance(const Hyp& h, int upto) const {
    auto it = actOther.find(h.act);
    float tot = it == actOther.end() ? OTHER_W : it->second, mine = 0;
    for (const Hyp& o : hyps) {
      if (o.act != h.act || o.when > upto) { continue; }
      float w = o.prior * Bears(o, upto);
      tot += w;
      if (&o == &h) { mine = w; }
    }
    return mine / tot;
  }
  //The explanations of act (a fact's term), likeliest first, with how likely after everything told
  std::vector<std::pair<const Hyp*, float>> Explain(uint32_t act) const {
    std::vector<std::pair<const Hyp*, float>> out;
    for (const Hyp& h : hyps) { if (h.act == act) { out.push_back({&h, Chance(h, EVER)}); } }
    MostFirst(out);
    return out;
  }
  //Why act was done, as said when no explanation is clear (Possibly because A, or possibly because B), 0 if one is
  //clear or there are none
  uint32_t Unclear(uint32_t act, uint32_t head) {
    auto ex = Explain(act);
    if (ex.empty() || ex[0].second >= CLEAR_P) { return 0; }
    std::vector<bool> said(ents.size(), true);
    std::vector<uint32_t> ps;
    for (auto [h, p] : ex) { if (p >= 0.15f && ps.size() < 3) { ps.push_back(Possibly(Speakable(h->claim, said))); } }
    if (ps.empty()) { return 0; }
    uint32_t because = W(CORE(because));
    uint32_t why = ps[0];
    for (size_t i = 1; i < ps.size(); i++) { why = MkApp(W(CORE(or_)), {why, ps[i]}); }
    return MkApp(because, {Speakable(head, said), why});
  }

  /******************** MOTIVES ***********************/
  /* Why acts are done isn't listed beforehand: it's learned, and kept on the class of action (a verb's concept). When
     an act's reason is told (Resolve, Learn):
       because      he gave me a gift because he is kind
       a goal       a stranger gave me a gift. he wants money (a goal of the doer's told after an act unexplained)
       a trait      a stranger gave me a gift. he is kind (said of the doer while why is unclear: an answer)
     the reason becomes a motive of the verb (Learnt: the claim with the act's roles, %a1 the doer, %a2 ... its
     other arguments, %<kind> anyone of a kind), counted. Each later act of that class, or of a class near it (a
     sibling counts half, a cousin a quarter: giving and helping are both doing), gets every motive seen as an
     explanation, prior = times / (acts seen + 1), and what it hasn't seen keeps the rest: (unexplained + 1) / (acts
     seen + 1), never under OTHER_W (OtherOf). So the first gift is a question (asked), the second gift is possibly
     what the first was, and after a few it's probably the usual. Acts between an act and its told reason are
     counted toward the motive (he asked me for money, then he wants money): later, those acts weigh it as a
     likelihood ratio against the other motives (Evidence)
     PROBLEM: motives are kept for the session, not in the dictionary (Save) */
  struct Learnt {
    std::string key;     //TermStr(claim)
    uint32_t claim = 0;  //wanting(%a1, money), being(%a1, kind)
    int times = 0;
    uint32_t doer = 0;   //the doer's kind (a wolf's reasons for coming aren't a pig's)
    bool operator==(const Learnt&) const = default;
  };
  std::map<uint32_t, std::vector<Learnt>> motives;  //verb concept => what its acts were done for
  std::map<std::pair<uint32_t, uint32_t>, int> acted;  //(verb concept, doer's kind) => acts of it seen (explanations sought)
  std::map<uint32_t, float> actOther;               //act => the weight of what hasn't been thought of
  std::map<std::string, std::map<uint32_t, int>> evid;  //motive key => verb concept => acts seen before it was told
  std::map<std::string, int> evidN;                     //motive key => acts its evidence was counted on
  std::set<uint32_t> resolved;                          //acts whose reason was told
  //An answer to why said alone (because he is kind: \x.because(x, PRESENT(being(he, kind)))) as because(_, ...); else t
  static uint32_t Because(uint32_t t) {
    Term x = T(t);
    if (x.k != TK::Lam) { return t; }
    Term b = T(x.args[0]);
    if (b.k != TK::App || b.args.size() != 3 || (NodeOf(b.args[0])) != CORE(because) || T(b.args[1]).k != TK::Var || T(b.args[1]).v != x.v) { return t; }
    return MkApp(b.args[0], {MkTag("_"), b.args[2]});
  }
  //Does asked clause q fit told t, an indefinite phrase in q standing for any referent (giving(@6, @7, a(gift)))?
  static bool Loosely(uint32_t q, uint32_t t) {
    if (q == t) { return true; }
    Term x = T(q), y = T(t);
    if (x.k == TK::App && Arity(q) == 1 && (NodeOf(Head(q)) == CORE(a) || NodeOf(Head(q)) == CORE(a) || NodeOf(Head(q)) == CORE(some)) && RefId(t)) { return true; }
    if (x.k != TK::App || y.k != TK::App || x.args.size() != y.args.size() || x.args[0] != y.args[0]) { return false; }
    for (int i = 1; i < x.args.size(); i++) { if (!Loosely(x.args[i], y.args[i])) { return false; } }
    return true;
  }
  //A clause's verb concept, 0 if none
  static uint32_t VerbOf(uint32_t c) { uint32_t vc = VerbClause(c); return vc ? NodeOf(Head(vc)) : 0; }
  //t without tense, not and modals
  static uint32_t Untensed0(uint32_t t) { bool n = false; return Untensed(t, n); }
  //What wanting clause c wants: a clause (eating(@4, @6)) or a thing (money), 0 if c isn't a want
  static uint32_t Wanted(uint32_t c) {
    if (!IsApp(c) || Arity(c) != 2 || !GoalVerb(Head(c))) { return 0; }
    return Arg(c, 2);
  }
  //t with act clause c's arguments as roles (%a1 the doer, %a2 ...), other referents as their kinds (%<kind>)
  uint32_t RolePat(uint32_t t, uint32_t c) const {
    uint32_t vc = VerbClause(c);
    if (RefId(t)) {
      Term x = T(vc ? vc : c);
      for (int i = 1; x.k == TK::App && i < x.args.size(); i++) { if (x.args[i] == t) { return MkTag("%a" + std::to_string(i)); } }
      uint32_t id = RefId(t);
      return MkTag("%" + std::to_string(id < ents.size() ? ents[id].Kind() : 0));
    }
    Term x = T(t);
    if (x.k != TK::App) { return t; }
    std::vector<uint32_t> as;
    for (int i = 1; i < x.args.size(); i++) { as.push_back(RolePat(x.args[i], c)); }
    return MkApp(x.args[0], as);
  }
  //Learnt pattern p said of act clause c: its roles filled (%a1 => c's doer), kinds by their latest one
  uint32_t FromRoles(uint32_t p, uint32_t c) const {
    std::string pn = Name(p);
    if (pn.starts_with("%a")) {
      uint32_t vc = VerbClause(c);
      int i = std::stoi(pn.substr(2));
      return vc && i <= Arity(vc) ? Arg(vc, i) : W(CORE(someone));
    }
    if (pn.starts_with("%")) { std::map<uint32_t, uint32_t> none; return Make(p, none); }
    Term x = T(p);
    if (x.k != TK::App) { return p; }
    std::vector<uint32_t> as;
    for (int i = 1; i < x.args.size(); i++) { as.push_back(FromRoles(x.args[i], c)); }
    return MkApp(x.args[0], as);
  }
  //How near verb class u is to v: 1 the same (or under it), 0.5 a sibling, 0.25 a cousin, 0 farther or too general
  float Near(uint32_t v, uint32_t u) const {
    if (tree.Is(v, u)) { return 1; }
    uint32_t p = v;
    float w = 1;
    for (int d = 0; d < 2; d++) {
      p = tree.nodes[p].parent;
      w *= 0.5f;
      if (!p || p == CORE(action) || p == CORE(concept_)) { return 0; }
      if (tree.Is(u, p)) { return w; }
    }
    return 0;
  }
  //How near kind k is to kind j for what they do: 1 one is the other (a stranger is a person), 0.5 siblings, 0.25
  //cousins, 0 farther or only alike as animals or things
  float KindNear(uint32_t k, uint32_t j) const {
    if (!k || !j) { return k == j ? 1 : 0.5f; }
    if (tree.Is(k, j) || tree.Is(j, k)) { return 1; }
    uint32_t p = k;
    float w = 1;
    for (int d = 0; d < 2; d++) {
      p = tree.nodes[p].parent;
      w *= 0.5f;
      if (!p || p == CORE(animal) || p == CORE(thing) || p == CORE(noun) || p == CORE(concept_) || (tree.nodes[p].parent == CORE(animal) && p != CORE(person))) { return 0; }  //a wolf and a pig are mammals: not alike for that
      if (tree.Is(j, p)) { return w; }
    }
    return 0;
  }
  //Acts seen near verb class v by doers near kind k, weighed by nearness
  float ActsNear(uint32_t v, uint32_t k) const {
    float n = 0;
    for (auto [uk, c] : acted) { n += Near(v, uk.first) * KindNear(k, uk.second) * c; }
    return n;
  }
  //The motives known for acts of verb class v, with their priors (times near / (acts near + 1))
  std::vector<std::pair<const Learnt*, float>> MotivesOf(uint32_t v, uint32_t k) const {
    std::vector<std::pair<const Learnt*, float>> out;
    std::map<std::string, float> w;
    std::map<std::string, const Learnt*> any;
    for (const auto& [u, ms] : motives) {
      float nr = Near(v, u);
      if (!nr) { continue; }
      for (const Learnt& m : ms) {
        float x = nr * KindNear(k, m.doer) * m.times;
        if (!x) { continue; }
        w[m.key] += x;
        if (!any.contains(m.key) || u == v) { any[m.key] = &m; }
      }
    }
    float n = ActsNear(v, k);
    for (auto& [k, x] : w) { out.push_back({any[k], x / (n + 1)}); }
    MostFirst(out);
    return out;
  }
  //The weight of what hasn't been thought of for an act of verb class v: the share of acts like it unexplained
  float OtherOf(uint32_t v, uint32_t k) const {
    float n = ActsNear(v, k), told = 0;
    for (const auto& [u, ms] : motives) { float nr = Near(v, u); for (const Learnt& m : ms) { told += nr * KindNear(k, m.doer) * m.times; } }
    return n > 0 ? std::max(OTHER_W, (n - told + 1) / (n + 1)) : OTHER_W;
  }
  //How much an act of verb class v bears out motive key over the others, from what came before reasons told
  float Evidence(const std::string& key, uint32_t v) const {
    if (!v || key.empty()) { return 1; }
    float mine = 0, rest = 0, nm = 0, nr = 0;
    for (const auto& [k, vs] : evid) {
      float x = 0;
      for (auto [u, c] : vs) { if (tree.Is(v, u)) { x += c; } }
      int n = evidN.contains(k) ? evidN.at(k) : 0;
      if (k == key) { mine += x; nm += n; } else { rest += x; nr += n; }
    }
    if (mine + rest == 0) { return 1; }  //never seen before a reason: says nothing
    return ((mine + 0.5f) / (nm + 1)) / ((rest + 0.5f) / (nr + 1));
  }
  //The unexplained act f's reason would answer: the latest act of who's on line before when whose why isn't settled
  const Fact* Pending(uint32_t who, int line, int when) const {
    const Fact* best = nullptr;
    for (const auto& [act, ans] : whys) {
      if (resolved.contains(act)) { continue; }
      for (const Fact& e : facts) {
        if (e.term != act || e.line != line || !e.when || e.when >= when) { continue; }
        bool n = false, r = false;
        if (Agent(Told(e, n, r)) != who) { continue; }
        if (!best || e.when > best->when) { best = &e; }
      }
    }
    return best;
  }
  //Told fact f: the reason for an act told (a goal of its doer's, or a trait while why is unclear)?
  void Resolve(const Fact& f) {
    bool n = false, r = false;
    uint32_t c = Told(f, n, r);
    if (n || r || !f.when || f.generic) { return; }
    uint32_t who = 0;
    if (Wanted(c)) { who = RefId(Arg(c, 1)); }
    else if (IsApp(c, 2) && (NodeOf(Head(c))) == CORE(being) && BranchNodeOf(Arg(c, 2)) == CORE(adjective) && !NeedOf(f)) { who = RefId(Arg(c, 1)); }
    if (!who) { return; }
    const Fact* e = Pending(who, f.line, f.when);
    if (!e) { return; }
    if (!Wanted(c)) {  //a trait answers only an unclear why
      auto ex = Explain(e->term);
      if (!ex.empty() && ex[0].second >= CLEAR_P) { return; }
      bool en = false, er = false;
      uint32_t ec = Told(*e, en, er);
      if (!telling && !Motivating(Arg(c, 2), VerbOf(ec), who < ents.size() ? ents[who].Kind() : 0)) {  //he was tall: not why one gives, unless they say so
        if (std::ranges::none_of(confirming, [&](const Confirm& k) { return k.act == e->term; })) { confirming.push_back({e->term, f.term, -1}); }
        return;
      }
    }
    Learn(e->term, f.term);
  }
  /* A trait told right after an act is its reason only if traits like it are about what one wants: personality or
     conduct (kind, funny: the dictionary's personality and goodness scales), a want its definition gives it (greedy: wanting;
     carnivorous: feeding on animals), or a reason already known for acts like it. Otherwise (the man gave me a gift.
     he was tall) it asks: Did the man give you the gift because the man was tall? (Confirm; yes learns it, no
     doesn't); with because it's taken as said */
  struct Confirm { uint32_t act = 0, reason = 0; int answer = -1; bool operator==(const Confirm&) const = default; };
  bool telling = false;  //hearing the reason a because gives: taken as said
  Bank<Confirm> confirming;
  bool Motivating(uint32_t adj, uint32_t v, uint32_t k) const {
    std::string w = NodeOf(adj) ? tree.Name(NodeOf(adj)) : Name(adj);
    for (uint32_t sn : tree.SensesOf(w)) {
      uint32_t n = tree.senses[sn].node;
      if (tree.Is(n, CORE(personality)) || tree.Is(n, CORE(goodness))) { return true; }
    }
    if (!AimsOf(adj).empty() || Feeds(w)) { return true; }
    for (auto [m, p] : MotivesOf(v, k)) {
      uint32_t c = m->claim;
      if (IsApp(c, 2) && Name(Arg(c, 2)) == Name(adj)) { return true; }
    }
    return false;
  }
  //The open confirmation (the latest), nullptr if none
  Confirm* Confirming() {
    for (int i = (int)confirming.size() - 1; i >= 0; i--) { if (confirming[i].answer < 0) { return &confirming[i]; } }
    return nullptr;
  }
  uint32_t ConfirmQ(const Confirm& k) {
    std::vector<bool> said(ents.size(), true);
    return MkApp(W(CORE(because)), {MkApp(MkTag("QUESTION"), {Speakable(k.act, said)}), Speakable(k.reason, said)});  //Did the man give you the gift because the man was tall?
  }
  //Act (a fact's term) was done for reason (a told fact's term): a motive of its class, and what came between counted
  void Learn(uint32_t act, uint32_t reason) {
    if (resolved.contains(act)) { return; }
    const Fact* e = nullptr;
    for (const Fact& f : facts) { if (f.term == act) { e = &f; } }
    bool n = false, r = false;
    uint32_t c = Event(act, n, r), v = VerbOf(c), who = Agent(c);
    uint32_t core = Untensed0(reason);
    if (!e || !v || !who || n) { return; }
    if (!Wanted(core) && !(IsApp(core, 2) && RefId(Arg(core, 1)) == who)) { return; }  //about the doer
    resolved.insert(act);
    uint32_t dk = who < ents.size() ? ents[who].Kind() : 0;
    if (!acted.contains({v, dk})) { acted[{v, dk}] = 1; }  //told why before it was wondered (because)
    uint32_t pat = RolePat(core, c);
    std::string key = TermStr(pat);
    keyTerm[key] = pat;
    std::vector<Learnt>& ms = motives[v];
    auto it = ms.end();
    it = std::ranges::find_if(ms, [&](const Learnt& m) { return m.key == key && m.doer == dk; });
    if (it == ms.end()) { ms.push_back({key, pat, 0, dk}); it = ms.end() - 1; }
    it->times++;
    bool known = std::ranges::any_of(hyps, [&](const Hyp& h) { return h.act == act && h.key == key; });
    if (!known) {  //told something it hadn't thought of: that's the reason now (Bears: told settles it)
      Hyp h;
      h.act = act;
      h.owner = who;
      h.claim = reason;
      h.prior = 1;
      h.when = e->when;
      h.line = e->line;
      h.why = "told";
      h.key = key;
      if (uint32_t w = Wanted(core)) { h.aim = IsClause(w) ? w : MkApp(W(CORE(getting)), {Ref(who), w}); }
      hyps.push_back(h);
    }
    int told = e->when;
    for (const Fact& f : facts) { if (f.term == reason && f.when) { told = f.when; } }
    evidN[key]++;
    for (const Fact& f : facts) {  //he asked me for money, before he said he wants money
      bool fn = false, fr = false;
      if (f.line != e->line || f.when <= e->when || f.when >= told || f.generic) { continue; }
      uint32_t fc = Told(f, fn, fr);
      if (fn || Agent(fc) != who || !VerbOf(fc) || Wanted(fc)) { continue; }
      evid[key][VerbOf(fc)]++;
    }
  }

  /******************** EXPERIENCE ***********************/
  /* What it learned from what happened, beyond the dictionary: motives (MOTIVES), acts seen, evidence, pairs and the
     times causes were seen (PAIRS). Kept between sessions as text (Tai::Remember: Data/mind/experience.txt), one per
     line, fields split by tabs, terms in the dictionary's meaning form (Tree.h MeaningStr):
       motive  <verb>  <doer kind | ->  <times>  <claim>
       acted   <verb>  <doer kind | ->  <times>
       evid    <motive claim>  <verb>  <times>
       evidn   <motive claim>  <times>
       pair    <cause>  <effect>  <told>  <followed>
       seen    <pattern>  <times>
       tally   <kind>  <claim | ->  <times>            (CONJECTURES)
       tested  <question>                              (CONJECTURES: asked aloud whether all are)
       cue     <opening words>  <made up>  <so>        (HOW STORIES BEGIN)
     PROBLEM: kinds in patterns are node IDs (%164.1): a dictionary rebuilt with other IDs mismatches them */
  std::map<std::string, uint32_t> keyTerm;  //motive key / pattern key => its term (to write)
  std::string ExperienceStr() const {
    std::ostringstream o;
    auto ref = [](uint32_t n) { return n ? tree.Ref(n) : std::string("-"); };
    auto kt = [&](const std::string& k) { auto it = keyTerm.find(k); return it == keyTerm.end() ? std::string() : MeaningStr(it->second); };
    for (const auto& [v, ms] : motives) { for (const Learnt& m : ms) { o << "motive\t" << ref(v) << "\t" << ref(m.doer) << "\t" << m.times << "\t" << MeaningStr(m.claim) << "\n"; } }
    for (const auto& [ka, n] : wonderings) { o << "wondered\t" << ref(ka.first) << "\t" << ref(ka.second) << "\t" << n << "\n"; }
    for (const auto& [vk, n] : acted) { o << "acted\t" << ref(vk.first) << "\t" << ref(vk.second) << "\t" << n << "\n"; }
    for (const auto& [k, vs] : evid) { std::string t = kt(k); if (t.empty()) { continue; } for (auto [v, n] : vs) { o << "evid\t" << t << "\t" << ref(v) << "\t" << n << "\n"; } }
    for (const auto& [k, n] : evidN) { std::string t = kt(k); if (!t.empty()) { o << "evidn\t" << t << "\t" << n << "\n"; } }
    for (const Pair& x : pairs) { o << "pair\t" << MeaningStr(x.cause) << "\t" << MeaningStr(x.effect) << "\t" << x.told << "\t" << x.followed << "\n"; }
    for (const Tally1& t : tallies) { o << "tally\t" << ref(t.kind) << "\t" << (t.claim ? MeaningStr(t.claim) : "-") << "\t" << t.n << "\n"; }
    for (uint32_t q : testing) { o << "tested\t" << MeaningStr(q) << "\n"; }
    for (const auto& [k, c] : cues) { o << "cue\t" << k << "\t" << c.made << "\t" << c.so << "\n"; }
    for (const auto& [k, n] : causesSeen) { std::string t = kt(k); if (!t.empty()) { o << "seen\t" << t << "\t" << n << "\n"; } }
    return o.str();
  }
  //Reads ExperienceStr's form; lines naming what the dictionary doesn't know are skipped. How many were read
  int LoadExperience(const std::string& text) {
    std::istringstream in(text);
    std::string line;
    int read = 0;
    auto node = [](const std::string& r) -> uint32_t { if (r == "-") { return 0; } std::string err; return tree.Find(r, err); };
    while (std::getline(in, line)) {
      std::vector<std::string> f;
      for (size_t p = 0;;) { size_t q = line.find('\t', p); f.push_back(line.substr(p, q == std::string::npos ? q : q - p)); if (q == std::string::npos) { break; } p = q + 1; }
      if (f[0] == "motive" && f.size() == 5) {
        uint32_t v = node(f[1]), k = node(f[2]), c = ParseMeaning(f[4]);
        if (!v || !c || (f[2] != "-" && !k)) { continue; }
        motives[v].push_back({TermStr(c), c, std::stoi(f[3]), k});
        keyTerm[TermStr(c)] = c;
      } else if (f[0] == "wondered" && f.size() == 4) {
        const uint32_t k = node(f[1]), a = node(f[2]);
        if (k && a) { wonderings[{k, a}] = std::atoi(f[3].c_str()); }
      } else if (f[0] == "acted" && f.size() == 4) {
        uint32_t v = node(f[1]), k = node(f[2]);
        if (!v || (f[2] != "-" && !k)) { continue; }
        acted[{v, k}] = std::stoi(f[3]);
      } else if (f[0] == "evid" && f.size() == 4) {
        uint32_t c = ParseMeaning(f[1]), v = node(f[2]);
        if (!c || !v) { continue; }
        evid[TermStr(c)][v] = std::stoi(f[3]);
        keyTerm[TermStr(c)] = c;
      } else if (f[0] == "evidn" && f.size() == 3) {
        uint32_t c = ParseMeaning(f[1]);
        if (!c) { continue; }
        evidN[TermStr(c)] = std::stoi(f[2]);
        keyTerm[TermStr(c)] = c;
      } else if (f[0] == "pair" && f.size() == 5) {
        uint32_t c = ParseMeaning(f[1]), e = ParseMeaning(f[2]);
        if (!c || !e) { continue; }
        pairs.push_back({c, e, std::stof(f[3]), std::stoi(f[4])});
      } else if (f[0] == "tally" && f.size() == 4) {
        const uint32_t k = node(f[1]), c = f[2] == "-" ? 0 : ParseMeaning(f[2]);
        if (!k || (!c && f[2] != "-")) { continue; }
        tallies.push_back({k, c, std::stof(f[3])});
      } else if (f[0] == "tested" && f.size() == 2) {
        if (const uint32_t q = ParseMeaning(f[1])) { testing.insert(q); }
      } else if (f[0] == "cue" && f.size() == 4) {
        cues[f[1]] = {std::stof(f[2]), std::stof(f[3])};
      } else if (f[0] == "seen" && f.size() == 3) {
        uint32_t c = ParseMeaning(f[1]);
        if (!c) { continue; }
        causesSeen[TermStr(c)] = std::stoi(f[2]);
        keyTerm[TermStr(c)] = c;
      } else { continue; }
      read++;
    }
    return read;
  }

  /******************** LIFE ***********************/
  /* This mind's life is the main timeline (line 0): what it's told of reality, and the tellings. A story told
     branches off it (Branch): a referent (a story) told on the life line (Mary told me a story: implied, not
     recounted), its own line from that moment (Line.parent, from). A story told again is recognized by its opening
     (Recognize: its first facts' shapes, as patterns, the same as an earlier story's: Line.same, thought: I have
     heard this story before), so what's asked of it finds the first telling. A story is asked about by what's in it
     (StoryOf: the story about the wolf, of the three little pigs, this story): do you remember the story about the
     wolf? (who told it), tell me the story about the wolf / what happened in it? (recounted, as remembered).
     The whole of it is kept between sessions (LifeStr, LoadLife: Data/mind/life.txt), fading as it does (FORGETTING);
     read back, it knows how long it's been (away). A story has a title if told one (a story called the three little
     pigs, this story is called ...: Title, kept as said), and is asked about by it (the story called ...). Told
     again, it's kept once (Retell): recognized by its title or its opening, the telling put on the life line where it
     happened (of the same story: the first telling still found), the retelling's referents taken for the first's,
     what it says again is evidence for what's kept (remembered better), what it adds (a detail forgotten) filled in.
     //PROBLEM: a story's title isn't kept (found by what's in it) (done: Title); a retelling's own facts stay on its
     //line beside the first's (done: Retell)
     PROBLEM: only once upon a time opens a story; the name of the story is X isn't read as a title; a retelling that
     tells it differently (another wolf, the houses swapped) isn't told apart from a new detail */
  std::vector<int> recognized;  //story lines just recognized as told before (thought: TAI.h Wondered)
  int since = 0;                //the first fact of this session (Recount says what's new)
  double away = 0;              //seconds since the last session ended (0: none before): time has passed (LoadLife)
  int retold = -1;              //the line of a story being told again: what's told is matched to it (Retold)
  uint32_t retoldFrom = 0;      //the first referent of the retelling (later ones may be the first telling's)
  std::map<uint32_t, uint32_t> alias;  //the retelling's referents => the first telling's
  std::set<uint32_t> matched;   //the first telling's facts the retelling has told again
  int lastMatch = 0;            //the timeline place of the last of them (a detail filled in goes after it)
  void Branch() {
    retold = -1;
    alias.clear();
    matched.clear();
    lastMatch = 0;
    retoldFrom = ents.size();
    uint32_t sk = CORE(story), id = 0;
    for (uint32_t i = ents.size() - 1; i >= FIRST_THING && !id; i--) {  //a story just spoken of: I will tell you a story called the three little pigs
      if (!IsStory(ents[i].Kind()) || ents[i].hidden || ents[i].since + 1 < clock) { continue; }
      if (std::ranges::none_of(lines.Vec(), [&](const Line& l) { return l.story == i; })) { id = i; }
    }
    if (!id) {
      Entity e;
      e.id = ents.size();
      e.SetKind(sk);
      e.head = e.noun = Word("story", "thing");
      e.det = W(CORE(a));
      e.since = clock + 1;
      e.last = ++tick;
      ents.push_back(e);
      id = e.id;
    }
    Entity& e = ents[id];
    int was = line;
    //uint32_t told = Add(MkApp(MkSym(syms.Get("PAST")), {MkApp(W(CORE(telling)), {Ref(speaker), Ref(SELF), Ref(e.id)})}), false);
    uint32_t told = Add(MkApp(MkTag("PAST"), {MkApp(W(CORE(telling)), {Ref(speaker), Ref(e.id), ToWhom(Ref(SELF))})}), false);  //told a story to me
    for (Fact& f : facts) { if (f.term == told) { f.implied = true; } }  //Mary told me a story: the life line's, not the story's
    Line l;
    l.name = "story " + std::to_string(lines.size());
    l.real = false;
    l.parent = was;
    l.from = now;
    l.story = id;
    l.claim = -1;  //opened like a tale: no one says it was so (ACCOUNTS)
    lines.push_back(l);
    line = lines.size() - 1;
    if (int l0 = SameTitle(line); l0 > 0) { Retell(line, l0); }  //a story called the three little pigs: heard before
  }
  /* A story's title: what it's called (a story called the three little pigs; this story is called ...; Mary named
     the story ...), as said; 0 if none told */
  uint32_t Title(int l) const {
    if (l <= 0 || l >= lines.size() || !lines[l].story) { return 0; }
    uint32_t st = Ref(lines[l].story);
    for (const Fact& f : facts) {
      bool n = false;
      uint32_t c = Untensed(f.term, n);
      if (n || !IsApp(c) || Arity(c) != 3) { continue; }
      std::string v = tree.Name(NodeOf(Head(c)));
      if (v != "calling" && v != "naming") { continue; }
      if (Arg(c, 3) == st && Arg(c, 2) != st) { return Arg(c, 2); }  //it was called X (passive: the namer left out)
      if (Arg(c, 2) == st && Arg(c, 3) != st) { return Arg(c, 3); }  //Mary called it X
    }
    return 0;
  }
  //Does t speak of a story told (a referent that is one: I will tell you a story, it was called X)?
  bool AboutStory(uint32_t t) const {
    bool about = false;
    ForRefs(t, [&](uint32_t id) { about |= id < ents.size() && IsStory(ents[id].Kind()); });
    return about;
  }
  //Does fact term t give a story's title (it was called X)?
  bool TitleOf(uint32_t t) const {
    uint32_t st = 0;
    if (!TitleIn(t, &st) || !RefId(st) || RefId(st) >= ents.size()) { return false; }
    return IsStory(ents[RefId(st)].Kind());
  }
  //A title as compared: its words, guessed or known (pig*, pig)
  static std::string TitleKey(uint32_t t) { std::string k = Lower(TermStr(t)); std::erase(k, '*'); return k; }
  //An earlier story with the title line l was just given; -1 if none
  int SameTitle(int l) const {
    uint32_t t = Title(l);
    if (!t) { return -1; }
    for (int o = 1; o < l; o++) {
      if (lines[o].real || lines[o].same >= 0) { continue; }
      if (uint32_t u = Title(o); u && TitleKey(u) == TitleKey(t)) { return o; }
    }
    return -1;
  }
  //The story titled t (as said): the first telling; -1 if none
  int Titled(uint32_t t) const {
    for (int l = 1; l < lines.size(); l++) {
      if (lines[l].real || lines[l].same >= 0) { continue; }
      if (uint32_t u = Title(l); u && TitleKey(u) == TitleKey(t)) { return l; }
    }
    return -1;
  }

  /* A story told again (line L, the first telling L0): the same story, kept once. What the retelling told so far is
     matched to the first telling's facts (MatchRefs: the same shapes, its referents taken for the first's), then
     renamed: said again is evidence for the first telling's fact (remembered better), what's new to it (a detail
     forgotten, or never told) is put on the first telling's line, after what it followed. The retelling's referents
     are the first's (Entity.as: hidden, the first's found again, remembered again if forgotten); the telling stays on
     the life line where it happened, of the first telling's story. What's told after is matched as it comes (Add) */
  void Retell(int L, int L0) {
    alias.clear();
    matched.clear();
    lastMatch = 0;
    if (lines[L].story && lines[L0].story) { alias[lines[L].story] = lines[L0].story; }
    retold = L0;
    std::vector<size_t> mine;
    for (size_t i = 0; i < facts.size(); i++) { if (facts[i].line == L && !facts[i].implied) { mine.push_back(i); } }
    std::ranges::stable_sort(mine, [&](size_t a, size_t b) { return facts[a].when < facts[b].when; });
    for (size_t i : mine) { MatchOld(facts[i].term); }
    Rename(L, L0);
    lines[L].same = L0;
    if (line == L) { line = L0; }
    recognized.push_back(L);
    Review();
  }
  //Is referent id one the retelling may take for the first telling's (new in it)?
  bool Mappable(uint32_t id) const { return id >= retoldFrom || alias.contains(id); }
  /* Do a (said in the retelling) and b (the first telling's) say the same, a's new referents taken for b's (al,
     extended: each of b's taken once, kinds alike)? */
  bool MatchRefs(uint32_t a, uint32_t b, std::map<uint32_t, uint32_t>& al) const {
    if (a == b) { return true; }
    uint32_t ia = RefId(a), ib = RefId(b);
    if (ia && ib) {
      if (auto it = al.find(ia); it != al.end()) { return it->second == ib; }
      if (!Mappable(ia) || ib >= retoldFrom || ia >= ents.size() || ib >= ents.size()) { return false; }
      for (auto [x, y] : al) { if (y == ib) { return false; } }
      if (ents[ia].Kind() && ents[ib].Kind() && ents[ia].Kind() != ents[ib].Kind()) { return false; }
      al[ia] = ib;
      return true;
    }
    Term x = T(a), y = T(b);
    if (x.k != TK::App || y.k != TK::App || x.args.size() != y.args.size()) { return false; }
    for (int i = 0; i < x.args.size(); i++) { if (!MatchRefs(x.args[i], y.args[i], al)) { return false; } }
    return true;
  }
  //The first telling's fact t (in the retelling) tells again: the first unmatched one after the last matched, else
  //any; the referents it takes are kept (alias). Its term, 0 if none
  uint32_t MatchOld(uint32_t t) {
    if (retold < 0) { return 0; }
    std::vector<const Fact*> fs;
    for (const Fact& f : facts) { if (f.line == retold && !f.implied && f.Heard() && !matched.contains(f.term)) { fs.push_back(&f); } }
    std::ranges::stable_sort(fs, [](const Fact* a, const Fact* b) { return a->when < b->when; });
    for (int pass = 0; pass < 2; pass++) {
      for (const Fact* f : fs) {
        if (pass == 0 && f->when <= lastMatch) { continue; }
        std::map<uint32_t, uint32_t> al = alias;
        bool neg = false, n2 = false;
        uint32_t c = Positive(t, neg);
        if (!MatchRefs(c, f->term, al)) { continue; }
        (void)n2;
        alias = al;
        matched.insert(f->term);
        lastMatch = std::max(lastMatch, f->when);
        return f->term;
      }
    }
    return 0;
  }
  //t with referents renamed (al)
  static uint32_t Renamed(uint32_t t, const std::map<uint32_t, uint32_t>& al) {
    if (uint32_t id = RefId(t)) { auto it = al.find(id); return it == al.end() ? t : Ref(it->second); }
    Term x = T(t);
    if (x.k != TK::App) { return t; }
    std::vector<uint32_t> a;
    for (int i = 1; i < x.args.size(); i++) { a.push_back(Renamed(x.args[i], al)); }
    return MkApp(Renamed(x.args[0], al), a);
  }
  /* What's told in telling clause c (tell(Mary, a(story), to(me)): the story), 0 if c isn't one. Mary told me a story
     reads as Mary told a story to me (Parser.h SETTLING); a mind kept before that has tell(Mary, me, a(story)) */
  static uint32_t ToldThing(uint32_t c) {
    if (!IsApp(c) || Arity(c) != 3 || NodeOf(Head(c)) != CORE(telling)) { return 0; }
    uint32_t r = Arg(c, 3);
    bool to = IsApp(r, 1) && BranchNodeOf(Head(r)) == CORE(preposition);
    return to ? Arg(c, 2) : r;  //(was: Arg(c, 3) always)
  }
  //x as the dative's recipient: to(x) (grammar.txt dative)
  static uint32_t ToWhom(uint32_t x) { return Parser::Settle(MkApp(MkTag("DATIVE"), {x})); }
  //Is t a telling of a story (Mary told me a story)? Each telling is its own, where it happened
  bool Telling(uint32_t t) const {
    bool n = false;
    uint32_t c = Untensed(t, n);
    //return T(c).k == TK::App && Arity(c) == 3 && (NodeOf(Head(c))) == CORE(telling) && RefId(Arg(c, 3)) && ents[RefId(Arg(c, 3))].kind == CORE(story);
    uint32_t s = ToldThing(c);
    return RefId(s) && RefId(s) < ents.size() && IsStory(ents[RefId(s)].Kind());
  }
  //The retelling's referents taken for the first's (alias) everywhere; the retelling's facts said again merged into the
  //first's, the rest moved to its line (L0)
  void Rename(int L, int L0) {
    for (size_t i = 0; i < facts.size(); i++) {
      Fact& f = facts[i];
      uint32_t t = Renamed(f.term, alias);
      for (Reason& r : f.why) { for (uint32_t& p : r.premises) { p = Renamed(p, alias); } }
      for (Feeling& x : f.felt) { x.about = Renamed(x.about, alias); if (alias.contains(x.who)) { x.who = alias[x.who]; } }
      if (f.line == L) { f.line = L0; if (lastMatch && f.when > lastMatch) { f.when = lastMatch; } }
      if (t == f.term) { continue; }
      size_t j = 0;
      for (; j < facts.size(); j++) { if (j != i && facts[j].term == t && facts[j].term) { break; } }
      if (j == facts.size() || Telling(t)) { f.term = t; continue; }
      Fact& g = facts[j];  //said again: evidence for the first telling's
      for (const Just& x : f.just) {
        bool in = false;
        for (Just& y : g.just) { if (y.source == x.source && y.against == x.against) { y.times += x.times; in = true; } }
        if (!in) { g.just.push_back(x); }
      }
      Rehearse(g);
      f.term = 0;
    }
    erase_if(facts, [](const Fact& f) { return !f.term; });
    auto id = [&](uint32_t& x) { if (auto it = alias.find(x); it != alias.end()) { x = it->second; } };
    for (Hyp& h : hyps) { h.act = Renamed(h.act, alias); h.aim = Renamed(h.aim, alias); h.claim = Renamed(h.claim, alias); id(h.owner); id(h.target); if (h.line == L) { h.line = L0; } }
    for (Goal& g : guesses) { g.fact = Renamed(g.fact, alias); g.aim = Renamed(g.aim, alias); g.act = Renamed(g.act, alias); id(g.owner); if (g.line == L) { g.line = L0; } }
    for (auto& [a, b] : whys) { a = Renamed(a, alias); b = Renamed(b, alias); }
    for (Confirm& k : confirming) { k.act = Renamed(k.act, alias); k.reason = Renamed(k.reason, alias); }
    for (auto& [e, cs] : causes) { e = Renamed(e, alias); for (uint32_t& c : cs) { c = Renamed(c, alias); } }
    for (uint32_t& a : absorbed) { a = Renamed(a, alias); }
    for (auto& [t, r] : opined) { t = Renamed(t, alias); for (uint32_t& p : r.premises) { p = Renamed(p, alias); } }
    for (auto [x, y] : alias) { Alias(x, y); }
  }
  //Referent x (the retelling's) is y (the first telling's): found as y from now on
  void Alias(uint32_t x, uint32_t y) {
    if (x >= ents.size() || y >= ents.size() || x == y) { return; }
    ents[x].hidden = true;
    ents[x].as = y;
    ents[y].hidden = false;  //remembered again
    ents[y].last = std::max(ents[y].last, ents[x].last);
    ents[y].seen += ents[x].seen;
  }
  //What's told in a story being told again (t, its referents put in): the first telling's referents for the
  //retelling's that the matched fact shows they are
  uint32_t Retold(uint32_t t) {
    std::map<uint32_t, uint32_t> was = alias;
    MatchOld(t);
    for (auto [x, y] : alias) { if (!was.contains(x)) { Alias(x, y); } }
    return Renamed(t, alias);
  }
  //Was fact term t (or fact f) known before this session (remembered: not listed as new)?
  bool Old(uint32_t t) const { for (int i = 0; i < since && i < facts.size(); i++) { if (facts[i].term == t) { return true; } } return false; }
  bool Old(const Fact* f) const { return f >= facts.data() && f < facts.data() + std::min<size_t>(since, facts.size()); }
  //The first n heard facts of line, as patterns with roles shared among them
  std::vector<std::string> Opening(int ln, size_t n) const {
    std::vector<const Fact*> fs;
    for (const Fact& f : facts) { if (f.line == ln && f.when && !f.generic && f.Heard() && !Background(f)) { fs.push_back(&f); } }
    std::ranges::stable_sort(fs, [](const Fact* a, const Fact* b) { return a->when < b->when; });
    std::vector<std::string> out;
    std::map<uint32_t, int> roles;
    for (size_t i = 0; i < fs.size() && i < n; i++) {
      bool neg = false, near = false;
      out.push_back(TermStr(Pattern(Told(*fs[i], neg, near), roles, true)) + (neg ? "!" : ""));
    }
    return out;
  }
  //A fact told on a story's line: is it a story heard before?
  void Recognize(const Fact& f) {
    if (retold >= 0) { return; }
    for (int l = 1; l < lines.size(); l++) {  //this story is called the three little pigs: one heard before
      if (lines[l].real || lines[l].same >= 0 || !lines[l].story || !Has(f.term, Ref(lines[l].story))) { continue; }
      if (int l0 = SameTitle(l); l0 > 0) { Retell(l, l0); return; }
    }
    if (!f.line || f.line >= lines.size() || lines[f.line].same >= 0 || lines[f.line].known) { return; }
    std::vector<std::string> mine = Opening(f.line, 3);
    if (mine.size() < 2) { return; }
    for (int l = 1; l < f.line; l++) {
      if (lines[l].real || lines[l].same >= 0) { continue; }
      if (Opening(l, mine.size()) != mine) { continue; }
      //lines[f.line].same = l;
      //recognized.push_back(f.line);
      Retell(f.line, l);
      return;
    }
    if (mine.size() >= 3) { lines[f.line].known = true; }  //a new story
  }
  /* The title a phrase gives (the story called the three little pigs: that(the(story), call(_, X, the(story))); a
     question's the story was called X: call(the(story), X)), 0 if none; st: what's called it */
  static uint32_t TitleIn(uint32_t np, uint32_t* st = nullptr) {
    if (!IsApp(np)) { return 0; }
    if (Name(Head(np)) == "that" && Arity(np) == 2) { if (st) { *st = Arg(np, 1); } return TitleIn(Arg(np, 2)); }
    bool n = false;
    uint32_t c = Untensed(np, n);
    if (!IsApp(c)) { return 0; }
    std::string v = tree.Name(NodeOf(Head(c)));
    if (v != "calling" && v != "naming") { return 0; }
    if (Arity(c) == 2) { if (st) { *st = Arg(c, 1); } return Arg(c, 2); }  //the story (was) called X
    if (Arity(c) == 3) { if (st) { *st = Name(Arg(c, 1)) == "_" ? Arg(c, 3) : Arg(c, 2); } return Name(Arg(c, 1)) == "_" ? Arg(c, 2) : Arg(c, 3); }
    return 0;
  }
  //The story line phrase np asks about (the story about the wolf, of the three pigs, this story, the story called
  //X, its title): the first telling; -1
  int StoryOf(uint32_t np) const {
    if (uint32_t tt = TitleIn(np)) { return Titled(tt); }  //the story called the three little pigs
    if (int l = Titled(np); l >= 0) { return l; }  //the three little pigs
    Term x = T(np);
    uint32_t what = 0, st = np;
    if (x.k == TK::App && Arity(np) == 2 && ((NodeOf(Head(np))) == CORE(about) || (NodeOf(Head(np))) == CORE(of))) { st = Arg(np, 1); what = Arg(np, 2); }
    if (x.k == TK::App && Arity(np) == 2 && HeadIs(np, "POSSESSIVE")) { st = Arg(np, 2); what = Arg(np, 1); }  //the three little pigs' story
    if (what) { if (int l = Titled(what); l >= 0) { return l; } }  //the story of the three little pigs: its title, if it has one
    uint32_t kw = PhraseNoun(st);
    if (!kw || (NodeOf(kw) ? tree.Name(NodeOf(kw)) : Name(kw)) != "story") { return -1; }
    std::vector<std::string> want;  //what it's about: the nouns in it
    std::function<void(uint32_t)> nouns = [&](uint32_t u) {
      if (uint32_t w = PhraseNoun(u)) { std::string n = NodeOf(w) ? tree.Name(NodeOf(w)) : Name(w); if (n.ends_with("*")) { n.pop_back(); } want.push_back(n); }
      Term y = T(u);
      if (y.k == TK::App && Arity(u) >= 2) { for (int i = 1; i < y.args.size(); i++) { nouns(y.args[i]); } }  //the wolf and the pigs
    };
    if (what) { nouns(what); }
    int best = -1;
    float bw = 0;
    for (int l = 1; l < lines.size(); l++) {
      if (lines[l].real) { continue; }
      int first = lines[l].same >= 0 ? lines[l].same : l;
      float w = 0.001f * l;  //the latest, when nothing tells them apart (this story)
      std::set<uint32_t> in;
      for (const Fact& f : facts) { if (f.line == l) { ForRefs(f.term, [&](uint32_t id) { in.insert(id); }); } }
      for (uint32_t id : in) {
        if (id >= ents.size()) { continue; }
        std::string k = ents[id].Kind() ? tree.Name(ents[id].Kind()) : "", hd = ents[id].head && PhraseNoun(ents[id].head) ? Name(PhraseNoun(ents[id].head)) : "";
        if (hd.ends_with("*")) { hd.pop_back(); }
        for (const std::string& n : want) { if (n == k || n == hd || (ents[id].Kind() && NodeOf(Word(n)) && tree.Is(ents[id].Kind(), NodeOf(Word(n))))) { w += 1; } }
      }
      if (what && w < 1) { continue; }
      if (w > bw) { bw = w; best = first; }
    }
    return best;
  }
  //The noun under a phrase's determiners, numbers and adjectives: the(three(little(PLURAL(pig)))) => pig
  static uint32_t PhraseNoun(uint32_t t) {
    while (IsApp(t) && Arity(t) >= 1 && Arity(t) <= 2 && !IsClause(t)) { t = Arg(t, Arity(t)); }
    return T(t).k == TK::Sym ? t : 0;
  }
  //Who told story line l (its first telling): the told fact on the life line
  uint32_t ToldBy(int l) const {
    if (l < 0 || l >= lines.size()) { return 0; }
    for (const Fact& f : facts) {
      bool n = false;
      uint32_t c = Untensed(f.term, n);
      if (n || !HeadIs(f.term, "PAST")) { continue; }  //told, not to be told
      //if (T(c).k == TK::App && Arity(c) == 3 && (NodeOf(Head(c))) == CORE(telling) && RefId(Arg(c, 3)) == lines[l].story) { return f.term; }
      if (uint32_t s = ToldThing(c); s && RefId(s) == lines[l].story) { return f.term; }
    }
    return 0;
  }
  //Questions about stories heard: do you remember the story about the wolf? tell me the story about the wolf, what
  //happened in it? A reply, 0 if t isn't one
  uint32_t StoryQ(uint32_t t) {
    std::string h = Name(Head(t));
    if ((h != "QUESTION" && h != "COMMAND") || Arity(t) != 1) { return 0; }
    uint32_t c = Arg(t, 1);
    bool n = false;
    uint32_t u = Untensed(c, n);
    std::string v = IsApp(u) ? tree.Name(NodeOf(Head(u))) : "";
    std::vector<bool> said(ents.size(), true);
    if (h == "QUESTION" && v == "remembering" && Arity(u) == 2) {  //do you remember the story about the wolf?
      int l = StoryOf(Arg(u, 2));
      if (l < 0) { return StoryNP(Arg(u, 2)) ? SayNo(Speakable(Negated(Present(MkApp(W(CORE(remembering)), {Ref(SELF), Arg(u, 2)}))), said)) : 0; }
      uint32_t told = ToldBy(l);
      return SayYes(told ? Speakable(told, said) : Present(MkApp(W(CORE(remembering)), {Ref(SELF), Ref(lines[l].story)})));
    }
    uint32_t np = 0;
    //if (h == "COMMAND" && v == "telling" && Arity(u) == 3) { np = Arg(u, 3); }  //tell me the story about the wolf
    if (h == "COMMAND" && v == "telling" && Arity(u) == 3) { np = ToldThing(u); }  //tell me the story about the wolf
    if (h == "COMMAND" && v == "telling" && Arity(u) == 2) { np = Arg(u, 2); }
    if (h == "QUESTION" && IsApp(u, 2) && (NodeOf(Head(u))) == CORE(in)) { np = Arg(u, 2); }  //what happened in the story about the wolf?
    if (!np || !StoryNP(np)) { return 0; }
    int l = StoryOf(np);
    std::string r = l < 0 ? "" : Recount(nullptr, l);
    return Quoted(r.empty() ? "I don't remember it." : r);
  }
  bool StoryNP(uint32_t np) const {
    if (uint32_t st = 0; TitleIn(np, &st)) { return st && StoryNP(st); }  //the story called ...
    if (Titled(np) >= 0) { return true; }  //a title
    uint32_t st = IsApp(np, 2) ? (HeadIs(np, "POSSESSIVE") ? Arg(np, 2) : Arg(np, 1)) : np;
    uint32_t kw = PhraseNoun(st);
    return kw && (NodeOf(kw) ? tree.Name(NodeOf(kw)) : Name(kw)) == "story";
  }

  /* Its life written as text, a record per line (tabs between fields), terms in the dictionary's meaning form (Enc:
     words as the dictionary names them, `quoted` when they have spaces, $raw for symbols that aren't words) */
  static std::string Enc(uint32_t t) {
    if (!t) { return "0"; }
    Term x = T(t);
    auto tok = [](const std::string& w) {
      bool q = w.empty() || w.find_first_of(" (),`\t\n") != std::string::npos;
      return q ? "`" + w + "`" : w;
    };
    if (x.k == TK::Sym) {
      if (x.s && x.s < tree.senses.size() && tree.senses[x.s].live) { return tok(tree.Ref(tree.senses[x.s].node)); }
      return "$" + tok(syms.Name(x.v));
    }
    if (x.k == TK::Var) { return "$_"; }
    if (x.k == TK::Lam) { return Enc(x.args[0]); }
    std::string out = Enc(x.args[0]) + "(";
    for (int i = 1; i < x.args.size(); i++) { out += (i > 1 ? ", " : "") + Enc(x.args[i]); }
    return out + ")";
  }
  static uint32_t Dec(const std::string& s, size_t& p) {
    while (p < s.size() && s[p] == ' ') { p++; }
    bool raw = p < s.size() && s[p] == '$';
    if (raw) { p++; }
    std::string w;
    if (p < s.size() && s[p] == '`') {
      size_t e = s.find('`', p + 1);
      if (e == std::string::npos) { return 0; }
      w = s.substr(p + 1, e - p - 1);
      p = e + 1;
    } else {
      size_t a = p;
      while (p < s.size() && s[p] != '(' && s[p] != ')' && s[p] != ',' && s[p] != ' ') { p++; }
      w = s.substr(a, p - a);
    }
    if (w.empty()) { return 0; }
    if (!raw && w == "0") { return 0; }
    uint32_t head;
    if (raw) { head = MkTag(w); }
    else {
      std::string err;
      uint32_t n = tree.Find(w, err);
      if (!n) { return 0; }  //a word the dictionary doesn't have now
      head = NodeWord(n);
    }
    if (p >= s.size() || s[p] != '(') { return head; }
    p++;
    std::vector<uint32_t> as;
    for (;;) {
      uint32_t a = Dec(s, p);
      if (!a) { return 0; }
      as.push_back(a);
      while (p < s.size() && s[p] == ' ') { p++; }
      if (p < s.size() && s[p] == ',') { p++; continue; }
      if (p < s.size() && s[p] == ')') { p++; break; }
      return 0;
    }
    return MkApp(head, as);
  }
  static uint32_t Dec(const std::string& s) { size_t p = 0; return s == "0" ? 0 : Dec(s, p); }
  static std::string Num(double d) { std::ostringstream o; o.precision(17); o << d; return o.str(); }
  static std::string NodeEnc(uint32_t n) { return n ? "`" + tree.Ref(n) + "`" : "-"; }
  static uint32_t NodeDec(const std::string& s) {
    if (s == "-" || s.size() < 2) { return 0; }
    std::string err;
    return tree.Find(s.substr(1, s.size() - 2), err);
  }
  static std::string Terms(const std::vector<uint32_t>& ts) { std::string o; for (uint32_t t : ts) { o += Sep(o, " ; ") + Enc(t); } return o; }
  static std::vector<uint32_t> UnTerms(const std::string& s) {
    std::vector<uint32_t> out;
    for (size_t p = 0; p < s.size();) {
      size_t q = s.find(" ; ", p);
      std::string one = s.substr(p, q == std::string::npos ? q : q - p);
      if (uint32_t t = Dec(one)) { out.push_back(t); }
      if (q == std::string::npos) { break; }
      p = q + 3;
    }
    return out;
  }
  static const char* Intern(const std::string& s) { static std::set<std::string> pool; return pool.insert(s).first->c_str(); }
  std::string LifeStr() const {
    std::ostringstream o;
    auto sure = [&](const Sure& x) { return Num(x.lo) + "\t" + Num(x.hi); };
    o << "world\t" << clock << "\t" << tick << "\t" << now << "\t" << (long long)Now() << "\n";  //the wall clock: how long it's been, when read back
    for (int l = 1; l < lines.size(); l++) { const Line& x = lines[l]; o << "line\t" << x.name << "\t" << x.real << "\t" << x.parent << "\t" << x.from << "\t" << x.story << "\t" << x.same << "\t" << x.known << "\t" << x.claim << "\t" << Num(x.likely) << "\n"; }
    o << "gone over\t" << markedAt << "\n";
    for (uint32_t t : vouched) { o << "vouched\t" << Enc(t) << "\n"; }
    for (uint32_t id = FIRST_THING; id < ents.size(); id++) {
      const Entity& e = ents[id];
      std::string ms, ts;
      for (uint32_t m : e.Members()) { ms += Sep(ms) + std::to_string(m); }
      o << "ent\t" << NodeEnc(e.Kind()) << "\t" << Enc(e.noun) << "\t" << Enc(e.head) << "\t" << Enc(e.det) << "\t" << Enc(e.name) << "\t" << NodeEnc(e.pron) << "\t" << e.Owner() << "\t" << ms
        << "\t" << Terms(e.Traits()) << "\t" << e.ord << "\t" << e.count << "\t" << e.in << "\t" << e.plural << "\t" << (e.ToldSex() ? std::string(1, e.ToldSex()) : "-") << "\t" << e.hidden << "\t" << e.seen
        << "\t" << e.last << "\t" << e.since << "\t" << sure(e.trust) << "\t" << e.reference << "\t" << e.alleged << "\t" << e.shifted << "\t" << Enc(e.taken) << "\t" << e.as << "\t" << Enc(e.title) << "\t" << e.aside << "\t" << e.event << "\n";
      if (!e.faded.empty() || e.bond || e.quiet || e.folded || e.from) {  //(FOLDING)
        o << "folded\t" << Terms(e.faded) << "\t" << e.bond << "\t" << e.quiet << "\t" << e.folded << "\t" << e.home << "\t" << e.from;
        for (const auto& [q, n] : e.were) { o << "\t" << Enc(q) << "\t" << n; }
        o << "\n";
      }
      if (e.line || e.version || !e.names.empty()) { o << "met\t" << e.line << "\t" << e.version << "\t" << Terms(e.names) << "\n"; }
      for (const auto& [k, m] : e.Measures()) {  //Rex is four years old (MEASURES)
        std::string ws;
        for (const std::string& w : m.words) { ws += Sep(ws) + w; }
        o << "measured\t" << k << "\t" << m.range << "\t" << (m.dim ? std::string(1, m.dim) : "-") << "\t" << Num(m.lo) << "\t" << Num(m.typ) << "\t" << Num(m.hi) << "\t" << m.seen << "\t" << ws << "\n";
      }
    }
    for (const Fact& f : facts) {
      o << "fact\t" << Enc(f.term) << "\t" << f.generic << "\t" << sure(f.sure) << "\t" << Num(f.conflict) << "\t" << f.ask << "\t" << f.settled << "\t" << f.taught << "\t" << Num(f.known) << "\t" << Num(f.unknown)
        << "\t" << f.given << "\t" << Num(f.proof) << "\t" << f.alleged << "\t" << f.line << "\t" << f.implied << "\t" << Num(f.tlo) << "\t" << Num(f.thi) << "\t" << sure(f.told) << "\t" << Num(f.reasoned)
        << "\t" << Num(f.hedge) << "\t" << f.when << "\t" << f.at << "\t" << Num(f.stability) << "\t" << Num(f.gist) << "\t" << Num(f.surprise) << "\t" << Num(f.shift) << "\t" << Num(f.expected) << "\t" << Terms(f.onlys) << "\t" << f.said.Str() << "\t" << f.event << "\n";
      for (const Just& j : f.just) { o << "just\t" << j.source << "\t" << j.against << "\t" << j.times << "\t" << Num(j.likely) << "\n"; }
      for (const Reason& r : f.why) { o << "why\t" << Enc(r.rule) << "\t" << Terms(r.premises) << "\t" << sure(r.sure) << "\t" << Num(r.share.lo) << "\t" << Num(r.share.hi) << "\t" << r.against << "\t" << r.support << "\t" << r.own << "\n"; }
      if (f.odd) { o << "odd\n"; }
      if (f.mark || f.kept) { o << "marked\t" << Num(f.mark) << "\t" << f.kept << "\n"; }
      if (!f.opens.empty()) { o << "opens\t" << f.opens << "\n"; }
      for (const Feeling& x : f.felt) { o << "felt\t" << x.who << "\t" << Num(x.val) << "\t" << x.kind << "\t" << Enc(x.about) << "\n"; }
    }
    for (uint32_t k : kinds) { o << "kind\t" << NodeEnc(k) << "\n"; }
    for (const auto& [e, cs] : causes) { o << "cause\t" << Enc(e) << "\t" << Terms(cs) << "\n"; }
    for (const Hyp& h : hyps) { o << "hyp\t" << Enc(h.act) << "\t" << h.owner << "\t" << Enc(h.aim) << "\t" << Enc(h.claim) << "\t" << h.target << "\t" << Num(h.prior) << "\t" << h.when << "\t" << h.line << "\t" << h.why << "\t" << (h.key.empty() ? "-" : h.key) << "\n"; }
    for (auto [a, b] : whys) { o << "whyq\t" << Enc(a) << "\t" << Enc(b) << "\n"; }
    for (auto [a, w] : actOther) { o << "other\t" << Enc(a) << "\t" << Num(w) << "\n"; }
    for (uint32_t a : resolved) { o << "resolved\t" << Enc(a) << "\n"; }
    for (const Confirm& k : confirming) { o << "confirm\t" << Enc(k.act) << "\t" << Enc(k.reason) << "\t" << k.answer << "\n"; }
    for (const auto& [t, r] : opined) { o << "opined\t" << Enc(t) << "\t" << Enc(r.rule) << "\t" << Terms(r.premises) << "\t" << sure(r.sure) << "\t" << Num(r.share.lo) << "\t" << Num(r.share.hi) << "\t" << r.against << "\t" << r.support << "\t" << r.own << "\n"; }
    for (const auto& [k, v] : liked) { o << "liked\t" << k << "\t" << Num(v) << "\n"; }
    for (const auto& [k, v] : goalWeight) { o << "goalw\t" << k << "\t" << Num(v) << "\n"; }
    for (const auto& [k, v] : toldThem) { o << "toldthem\t" << k << "\t" << v << "\n"; }
    for (const std::string& f : forgotten) { o << "forgot\t" << f << "\n"; }
    for (auto [k, c] : doubts) { o << "doubt\t" << NodeEnc(k) << "\t" << NodeEnc(c) << "\n"; }
    for (uint32_t h : hard) { o << "hard\t" << Enc(h) << "\n"; }
    for (const Wish& w : requests) { o << "request\t" << w.who << "\t" << (w.kind.empty() ? "-" : w.kind) << "\t" << w.way << "\n"; }
    for (const TraitAsk& a : traitAsks) { o << "traitask\t" << a.who << "\t" << a.trait << "\t" << Num(a.by) << "\n"; }
    for (auto [w, r] : registers) { o << "register\t" << w << "\t" << NodeEnc(r) << "\n"; }  //how each talks (REGISTER, ACQUAINTANCE)
    for (auto [w, n] : heardFrom) { o << "heardfrom\t" << w << "\t" << n << "\t" << (politeFrom.contains(w) ? politeFrom.at(w) : 0) << "\n"; }
    for (const Goal& g : guesses) {
      o << "guess\t" << g.owner << "\t" << Enc(g.fact) << "\t" << Enc(g.aim) << "\t" << g.when << "\t" << g.line << "\t" << g.status << "\t" << g.told << "\t" << g.guessed << "\t" << Enc(g.act) << "\t" << Num(g.p) << "\t" << g.hyp << "\n";
    }
    if (accuser) { o << "accuser\t" << accuser << "\n"; }
    return o.str();
  }
  //Reads LifeStr's form into an empty world (what it can't read now is left out); lines read
  int LoadLife(const std::string& text) {
    std::istringstream in(text);
    std::string ln;
    int read = 0;
    while (std::getline(in, ln)) {
      std::vector<std::string> f;
      for (size_t p = 0;;) { size_t q = ln.find('\t', p); f.push_back(ln.substr(p, q == std::string::npos ? q : q - p)); if (q == std::string::npos) { break; } p = q + 1; }
      const std::string& k = f[0];
      try {
        if (k == "world" && f.size() >= 4) { clock = std::stoi(f[1]); tick = std::stoi(f[2]); now = std::stoi(f[3]); if (f.size() > 4) { away = std::max(0.0, Now() - std::stod(f[4])); } }
        else if (k == "vouched" && f.size() == 2) { vouched.insert(Dec(f[1])); }
        else if (k == "met" && f.size() == 4 && !ents.empty()) { ents.back().line = std::stoi(f[1]); ents.back().version = std::stoul(f[2]); ents.back().names = UnTerms(f[3]); }
        else if (k == "line" && f.size() >= 8 && f.size() <= 10) { lines.push_back({f[1], IsSet(f[2]), std::stoi(f[3]), std::stoi(f[4]), (uint32_t)std::stoul(f[5]), std::stoi(f[6]), IsSet(f[7]), f.size() >= 9 ? std::stoi(f[8]) : IsSet(f[2]) ? 0 : -1, f.size() > 9 ? std::stof(f[9]) : 1}); }
        else if (k == "ent" && f.size() >= 25 && f.size() <= 29) { LoadEntity(f); } else if (k == "fact" && (f.size() >= 29 && f.size() <= 32)) { LoadFact(f); } else if (k == "just" && f.size() == 5 && !facts.empty()) { facts.back().just.push_back({(uint32_t)std::stoul(f[1]), IsSet(f[2]), std::stoi(f[3]), std::stof(f[4])}); }
        else if (k == "folded" && f.size() >= 7 && !ents.empty()) {
          Entity& e = ents.back();
          e.faded = UnTerms(f[1]); e.bond = std::stoi(f[2]); e.quiet = std::stoi(f[3]); e.folded = std::stoi(f[4]); e.home = std::stoul(f[5]); e.from = std::stoul(f[6]);
          for (size_t i = 7; i + 1 < f.size(); i += 2) { if (const uint32_t q = Dec(f[i])) { e.were[q] = std::stoi(f[i + 1]); } }
        }
        else if (k == "why" && f.size() == 10 && !facts.empty()) {  //why rule premises sure.lo sure.hi share.lo share.hi against support own
          facts.back().why.push_back({Dec(f[1]), UnTerms(f[2]), SureAt(f, 3), Share{std::stof(f[5]), std::stof(f[6])}, IsSet(f[7]), IsSet(f[8]), IsSet(f[9])});
        }
        else if (k == "odd" && !facts.empty()) { facts.back().odd = true; }
        else if (k == "marked" && f.size() == 3 && !facts.empty()) { facts.back().mark = std::stof(f[1]); facts.back().kept = IsSet(f[2]); }
        else if (k == "gone over" && f.size() == 2) { markedAt = std::stoi(f[1]); }
        else if (k == "opens" && f.size() == 2 && !facts.empty()) { facts.back().opens = f[1]; }
        else if (k == "felt" && f.size() == 5 && !facts.empty()) { facts.back().felt.push_back({(uint32_t)std::stoul(f[1]), std::stof(f[2]), Intern(f[3]), Dec(f[4])}); }
        else if (k == "kind" && f.size() == 2) { if (uint32_t n = NodeDec(f[1])) { kinds.push_back(n); } }
        else if (k == "cause" && f.size() == 3) { if (uint32_t e = Dec(f[1])) { causes.push_back({e, UnTerms(f[2])}); } }
        else if (k == "hyp" && f.size() == 11) {
          Hyp h;
          h.act = Dec(f[1]); h.owner = std::stoul(f[2]); h.aim = Dec(f[3]); h.claim = Dec(f[4]); h.target = std::stoul(f[5]); h.prior = std::stof(f[6]); h.when = std::stoi(f[7]); h.line = std::stoi(f[8]);
          h.why = f[9]; h.key = f[10] == "-" ? "" : f[10];
          if (h.act && h.claim) { hyps.push_back(h); }
        } else if (k == "whyq" && f.size() == 3) { if (uint32_t a = Dec(f[1])) { whys.push_back({a, Dec(f[2])}); } }
        else if (k == "other" && f.size() == 3) { if (uint32_t a = Dec(f[1])) { actOther[a] = std::stof(f[2]); } }
        else if (k == "resolved" && f.size() == 2) { if (uint32_t a = Dec(f[1])) { resolved.insert(a); } }
        else if (k == "confirm" && f.size() == 4) { uint32_t a = Dec(f[1]), r = Dec(f[2]); if (a && r) { confirming.push_back({a, r, std::stoi(f[3])}); } }
        else if (k == "opined" && f.size() == 11) {
          uint32_t t = Dec(f[1]);
          Reason r{Dec(f[2]), UnTerms(f[3]), SureAt(f, 4), Share{std::stof(f[6]), std::stof(f[7])}, IsSet(f[8]), IsSet(f[9]), IsSet(f[10])};
          if (t) { opined.push_back({t, r}); }
        }
        else if (k == "liked" && f.size() == 3) { liked[f[1]] = std::stod(f[2]); }
        else if (k == "goalw" && f.size() == 3) { goalWeight[f[1]] = std::stod(f[2]); }
        else if (k == "toldthem" && f.size() == 3) { toldThem[f[1]] = std::stoi(f[2]); }
        else if (k == "forgot" && f.size() == 2) { forgotten.push_back(f[1]); }
        else if (k == "measured" && f.size() == 9 && ents.size() > FIRST_THING) {
          Prop m;
          m.range = IsSet(f[2]); m.dim = f[3] == "-" ? 0 : f[3][0]; m.lo = std::stod(f[4]); m.typ = std::stod(f[5]); m.hi = std::stod(f[6]); m.seen = std::stoul(f[7]);
          for (std::istringstream ws(f[8]); ;) { std::string w; if (!(ws >> w)) { break; } m.words.push_back(w); }
          ents.back().Measures()[f[1]] = m;
        }
        else if (k == "doubt" && f.size() == 3) { uint32_t a = NodeDec(f[1]), b = NodeDec(f[2]); if (a && b) { doubts.push_back({a, b}); } }
        else if (k == "hard" && f.size() == 2) { if (uint32_t h = Dec(f[1])) { hard.insert(h); } }
        else if (k == "request" && f.size() == 4) { requests.push_back({(uint32_t)std::stoul(f[1]), f[2] == "-" ? "" : f[2], std::stoi(f[3])}); }
        else if (k == "traitask" && f.size() == 4) { traitAsks.push_back({(uint32_t)std::stoul(f[1]), f[2], std::stod(f[3])}); }
        else if (k == "register" && f.size() == 3) { if (uint32_t r = NodeDec(f[2])) { registers[(uint32_t)std::stoul(f[1])] = r; } }
        else if (k == "heardfrom" && f.size() == 4) {
          uint32_t w = (uint32_t)std::stoul(f[1]);
          heardFrom[w] = std::stoi(f[2]);
          if (int pn = std::stoi(f[3])) { politeFrom[w] = pn; }
        }
        else if (k == "guess" && f.size() == 12) {
          Goal g;
          g.owner = std::stoul(f[1]); g.fact = Dec(f[2]); g.aim = Dec(f[3]); g.when = std::stoi(f[4]); g.line = std::stoi(f[5]); g.status = f[6][0]; g.told = IsSet(f[7]); g.guessed = IsSet(f[8]);
          g.act = Dec(f[9]); g.p = std::stof(f[10]); g.hyp = std::stoi(f[11]);
          if (g.fact || g.aim) { guesses.push_back(g); }
        }
        else if (k == "accuser" && f.size() == 2) { accuser = std::stoul(f[1]); }
        else { continue; }
      } catch (...) { continue; }  //a damaged line: left out
      read++;
    }
    erase_if(facts, [](const Fact& x) { return !x.term; });  //what the dictionary can't say now
    Reoccur();
    line = 0;
    since = facts.size();
    Review();
    return read;
  }
  static Sure SureAt(const std::vector<std::string>& f, size_t i) { return Sure{std::stof(f[i]), std::stof(f[i + 1])}; }
  static bool IsSet(const std::string& s) { return s == "1"; }
  //A line of a kept life: someone or something
  void LoadEntity(const std::vector<std::string>& f) {
    Entity e;
    e.id = ents.size();
    e.noun = Dec(f[2]); e.head = Dec(f[3]); e.det = Dec(f[4]); e.name = Dec(f[5]); e.pron = NodeDec(f[6]); e.SetOwner(std::stoul(f[7]));
    for (std::istringstream ms(f[8]); ;) { uint32_t m; if (!(ms >> m)) { break; } e.node.ones.push_back(ONES + m); }
    e.SetTraits(UnTerms(f[9])); e.ord = std::stoi(f[10]); e.count = std::stoi(f[11]); e.in = std::stoul(f[12]); e.plural = IsSet(f[13]); e.SetSex(f[14] == "-" ? 0 : f[14][0]); e.SetKind(NodeDec(f[1]));
    e.hidden = IsSet(f[15]); e.seen = std::stoi(f[16]); e.last = std::stoi(f[17]); e.since = std::stoi(f[18]); e.trust = SureAt(f, 19); e.reference = IsSet(f[21]); e.alleged = IsSet(f[22]);
    e.shifted = IsSet(f[23]); e.taken = Dec(f[24]);
    if (f.size() > 25) { e.as = std::stoul(f[25]); }
    if (f.size() > 26) { e.title = Dec(f[26]); }  //Mr Smith
    if (f.size() > 27) { e.aside = IsSet(f[27]); }
    if (f.size() > 28) { e.event = std::stoul(f[28]); }  //the fight (EVENTS)
    ents.push_back(e);
  }
  //...a fact
  void LoadFact(const std::vector<std::string>& f) {
    Fact x;
    x.term = Dec(f[1]);
    x.generic = IsSet(f[2]); x.sure = SureAt(f, 3); x.conflict = std::stof(f[5]); x.ask = IsSet(f[6]); x.settled = IsSet(f[7]); x.taught = IsSet(f[8]); x.known = std::stof(f[9]); x.unknown = std::stof(f[10]);
    x.given = IsSet(f[11]); x.proof = std::stof(f[12]); x.alleged = IsSet(f[13]); x.line = std::stoi(f[14]); x.implied = IsSet(f[15]); x.tlo = std::stod(f[16]); x.thi = std::stod(f[17]); x.told = SureAt(f, 18);
    x.reasoned = std::stof(f[20]); x.hedge = std::stof(f[21]); x.when = std::stoi(f[22]); x.at = std::stoi(f[23]); x.stability = std::stod(f[24]); x.gist = std::stod(f[25]); x.surprise = std::stof(f[26]);
    x.shift = std::stof(f[27]); x.expected = std::stof(f[28]);
    if (f.size() > 29) { x.onlys = UnTerms(f[29]); }  //only the dog ran (ONLY)
    if (std::string err; f.size() > 30) { Flavor::Parse(f[30], x.said, err); }  //fortunately (ATTITUDE)
    if (f.size() > 31) { x.event = std::stoul(f[31]); }  //what happened (EVENTS)
    if (!x.term) { facts.push_back({}); facts.back().term = 0; return; }  //a placeholder: its evidence lines follow
    facts.push_back(x);
  }

  /******************** WORLDS ***********************/
  /* Worlds inside the world: what someone else believes, and what would be if. One situation model holds both:
       a mind's world (View)   what a character believes, worked out when asked (nothing stored): what happened on
                               its timeline while it was there to see (Saw: it came up by then, hadn't left, or it
                               did it), what it was told (Anne told Mary that ...), what it's said to think, believe
                               or know (Mary thinks that ...), and its own word (Mary said that ...). The latest wins:
                               what Mary didn't see doesn't change hers (Mary put the marble in the basket. Mary left.
                               Anne moved the marble into the box. => Mary thinks the marble is in the basket)
       nested                  a view of a view: Anne thinks that Mary thinks ... (what Anne holds that Mary saw or
                               was told)
       places (Spot)           where a thing is in a view: told (the cake is in the box, not in the basket) or where
                               it was put or went (the dictionary's places: put, move, hide; going, running)
       lies (Lying)            a claim against what its claimant's own world holds (Anne saw the marble moved and said
                               it was in the basket): not their word for it (REPORTS); its hearer believes it
       surprise (Surprised)    one who sees what their world held otherwise is surprised (Mary looked in the basket.
                               the marble was not in the basket.)
       imagined (Imagine)      if Tweety had wings, could Tweety fly? / suppose that ... / what would happen if ...?:
                               the supposition is done to the mind itself and the question asked there, then all of
                               it undone (Undo.h: the inverse operations, no copy of the mind). Against what was told
                               (if John had not been hungry ...) it goes back to there: what was told against it and
                               what rests on that (Supports, DependsOn) are taken out, and what's expected instead
                               (OUTCOMES) answers (Probably not.)
       reasoned (ThinkAs)      does Mary think that Tweety flies? Not held as such: what's told is replaced by her view
                               (Within: undone after), what we know of kinds kept as hers, and asked there: Yes, Mary
                               thinks Tweety flies (she saw it was a bird; she left before it was said to be a penguin)
       //PROBLEM: what a subject did after a counterfactual is taken out whole, not by what it rests on (EXPLAINING) (done: Supports)
       //PROBLEM: a view holds only what was seen or told: nothing reasoned within it (rules, goals of their own) (done: ThinkAs; goals: see ThinkAs)
       PROBLEM: who's there is only by leaving and coming back on the same timeline, not by place (in the room) */
  struct Held {
    uint32_t c = 0;    //the clause, untensed: being(@5, in(@6))
    bool neg = false;  //held not so
    int when = 0;      //since when (its timeline's order)
    uint32_t t = 0;    //as told, tensed: PAST(being(@5, in(@6)))
    bool operator==(const Held&) const = default;
  };
  std::vector<uint32_t> supposed;  //what's supposed for the questions that follow (if Tweety had wings, ...), until something is told
  bool imagining = false;          //answering inside a supposition (Imagine)
  bool asThem = false;             //thinking as someone else (ThinkAs): what they hold is told, felt and explained

  //What's so on timeline line before when upto (0: all): the told facts believed or doubted, in told order (not what
  //someone in it only said: Mary said that ..., their word for it as REPORTS has it)
  std::vector<Held> Real(int line, int upto = 0) const {
    std::set<std::pair<uint32_t, uint32_t>> claims;  //(claimant, clause) said on this line
    for (const Fact& g : facts) {
      uint32_t claim = 0;
      if (g.generic || g.line != line) { continue; }
      if (uint32_t who = Claim(g, claim)) { claims.insert({who, Untensed0(claim)}); }
    }
    auto reported = [&](const Fact& f) {
      if (f.just.empty() || claims.empty()) { return false; }
      uint32_t c = Untensed0(f.term);
      for (const Just& j : f.just) { if (!claims.contains({j.source, c})) { return false; } }
      return true;
    };
    std::vector<Held> out;
    for (const Fact& f : facts) {
      if (f.generic || !f.when || f.line != line || (upto && f.when >= upto) || (!f.sure.Believed() && !f.sure.Doubted()) || reported(f)) { continue; }
      bool neg = false, nr = false;
      uint32_t c = Event(f.term, neg, nr);
      if (f.sure.Doubted()) { neg = !neg; }
      if (!nr) { out.push_back({c, neg, f.when, f.term}); }
    }
    std::ranges::stable_sort(out, [](const Held& a, const Held& b) { return a.when < b.when; });
    return out;
  }
  //An attitude toward a clause (thinking, believing, knowing, saying: not supposing, lying): its holder and clause
  bool Attitude(uint32_t c, uint32_t& who, uint32_t& p) const {
    Term x = T(c);
    if (x.k == TK::App && x.args.size() == 3 && IsWhat(x.args[2]) && HeadNode(c) == CORE(expecting)) {  //what does Mary expect? what she thinks will happen
      who = RefId(x.args[1]);
      p = MkApp(MkTag("FUTURE"), {MkApp(W(CORE(happening)), {x.args[2]})});
      return who;
    }
    if (x.k != TK::App || x.args.size() < 3 || !IsClause(x.args.back())) { return false; }
    uint32_t v = NodeOf(x.args[0]);
    if (!v || tree.Flag(v, "imagines")) { return false; }
    auto under = [&](const char* w) { uint32_t k = Concept(w); return k && tree.Is(v, k); };
    if (x.args.size() == 3 && (under("thinking") || under("knowing") || under("saying"))) { who = RefId(x.args[1]); p = x.args[2]; return who; }
    if (x.args.size() == 4 && under("telling")) { who = RefId(x.args[2]); p = x.args[3]; return who; }  //told: the hearer's
    if ((x.args.size() == 3 || x.args.size() == 4) && under("expecting")) {  //Mary expects the wolf to eat: she thinks it will
      uint32_t e = x.args.back();
      if (IsApp(e) && IsTagSym(Head(e)) && Arity(e) == 1) { e = Arg(e, 1); }
      who = RefId(x.args[1]);
      p = MkApp(MkTag("FUTURE"), {e});
      return who;
    }
    return false;
  }
  //Particles on clause c's verb (out(PAST(going(@4))) => out)
  static std::vector<std::string> ParticlesOf(uint32_t c) {
    std::vector<std::string> out;
    for (int d = 0; d < 8; d++) {
      Term x = T(c);
      if (x.k != TK::App || x.args.size() < 2 || IsVerb(x.args[0])) { break; }
      if (BranchNodeOf(x.args[0]) == CORE(adverb)) { out.push_back(NodeName(x.args[0])); }
      c = x.args[1];
    }
    return out;
  }
  //Does clause c take who away (left, went out, went away): 1; bring them back (came, came back, returned): -1; else 0
  int Leaves(uint32_t c, uint32_t who) const {
    uint32_t vc = VerbClause(c);
    if (!vc || Agent(vc) != who) { return 0; }
    uint32_t v = NodeOf(Head(vc));
    auto under = [&](const char* w) { uint32_t k = Concept(w); return k && v && tree.Is(v, k); };
    std::vector<std::string> ps = ParticlesOf(c);
    auto has = [&](const char* p) { return IsIn(p, ps); };
    if (under("leaving") || (under("going") && !under("coming") && (has("out") || has("away")))) { return 1; }
    if (under("coming") || has("back")) { return -1; }
    return 0;
  }
  //Was who there for what happened at when on line: it came up by then and hadn't left (or it did it)
  //When who came up: named, or a group they're in was (there were three little pigs: the third pig was there)
  int Since(uint32_t who) const {
    int s = ents[who].since;
    for (const Entity& g : ents) { if (IsIn(who, g.Members())) { s = std::min(s, g.since); } }
    if (uint32_t g = ents[who].in; g && g < ents.size() && g != who) { s = std::min(s, ents[g].since); }  //one of the pigs
    return s;
  }
  bool There(uint32_t who, int line, int when, const std::vector<Held>* real = nullptr) const {
    //if (who >= ents.size() || ents[who].since > when) { return false; }
    if (who >= ents.size() || Since(who) > when) { return false; }
    std::vector<Held> own;
    if (!real) { own = Real(line, when); real = &own; }
    bool gone = false;
    for (const Held& h : *real) { if (h.when < when && !h.neg) { if (int l = Leaves(h.c, who)) { gone = l > 0; } } }
    return !gone;
  }
  //What who holds of view v (on line): what they were there for and what they were told or are said to think
  std::vector<Held> Of(uint32_t who, const std::vector<Held>& v, int line) const {
    std::vector<Held> out, real = Real(line);
    for (const Held& h : v) {
      uint32_t w = 0, p = 0;
      if (!h.neg && Attitude(h.c, w, p) && w == who) {
        bool neg = false;
        uint32_t c = Untensed(p, neg);
        uint32_t v = NodeOf(Head(h.c)), sk = CORE(saying);
        if (v && sk && tree.Is(v, sk) && Arity(h.c) == 2) {  //their own word: unless they knew otherwise (a lie)
          int k = Holds(c, out);
          if (k >= 0 && (k == 1) == neg) { continue; }
        }
        out.push_back({c, neg, h.when, p});
        continue;
      }
      //if (Mentions(h.c, who) || There(who, line, h.when, &real)) { out.push_back(h); }
      if (!Perceives(who, h, real)) { continue; }  //there, by the sense it needs (PRESENCE)
      out.push_back(h);
      uint32_t sk = CORE(saying), hv = NodeOf(Head(h.c));
      if (!h.neg && w && w != who && p && hv && sk && tree.Is(hv, sk) && Arity(h.c) == 2) {  //heard someone say it: their word, taken
        bool neg = false;
        uint32_t c = Untensed(p, neg), pl = 0;
        bool pn = false;
        uint32_t thing = Puts(c, pl, pn);
        if (!thing && IsApp(c) && Arity(c) >= 1) { thing = RefId(Arg(c, 1)); }
        int k = Holds(c, out);
        bool against = k >= 0 && (k == 1) == neg;
        //against what they hold: taken only from one placed to know it who they aren't (Anne in the kitchen, Mary in the bedroom)
        if (against && !(thing && Between(w, thing, h.when, real).see && !Between(who, thing, h.when, real).see)) { continue; }
        out.push_back({c, neg, h.when, p});
      }
    }
    return out;
  }
  //The view of a chain of holders (Anne, Mary: what Anne thinks Mary thinks) on line, before upto (0: all)
  std::vector<Held> View(const std::vector<uint32_t>& chain, int line, int upto = 0) const {
    std::vector<Held> v = Real(line, upto);
    for (uint32_t who : chain) { v = Of(who, v, line); }
    return v;
  }
  //The timeline a referent was last told of on (0: reality)
  int LineOf(uint32_t id) const {
    int l = line;
    for (const Fact& f : facts) { if (!f.generic && f.when && Mentions(f.term, id)) { l = f.line; } }
    return l;
  }

  //A place phrase (in(@6)), its preposition as it's held: into the box is in it, onto on, to at
  static uint32_t PlaceOf(uint32_t pp) {
    Term x = T(pp);
    if (x.k != TK::App || x.args.size() != 2 || BranchNodeOf(x.args[0]) != CORE(preposition)) { return 0; }
    std::string p = NodeName(x.args[0]);
    if (p == "into" || p == "inside") { p = "in"; } else if (p == "onto") { p = "on"; } else if (p == "to") { p = "at"; }
    if (p != "in" && p != "on" && p != "under" && p != "at" && p != "behind" && p != "near" && p != "by" && p != "over" && p != "below" && p != "above" && p != "beside" && p != "across") { return 0; }
    return MkApp(Word(p, "preposition"), {x.args[1]});
  }
  //Where clause c puts something: (thing, place) for the cake is in the box, Mary put the marble in the basket,
  //the pig ran to the house; neg: the cake is not in the box. 0 if it says nothing of where
  uint32_t Puts(uint32_t c, uint32_t& place, bool& neg) const {
    Term x = T(c);
    if (x.k != TK::App) { return 0; }
    if (HeadNode(c) == CORE(being) && Arity(c) == 2) {  //the cake is (not) in the box
      uint32_t a = Arg(c, 2);
      if (NodeOf(Head(a)) == CORE(not_) && Arity(a) == 1) { neg = !neg; a = Arg(a, 1); }
      place = PlaceOf(a);
      return place ? RefId(Arg(c, 1)) : 0;
    }
    uint32_t v = IsVerb(x.args[0]) ? NodeOf(x.args[0]) : 0;
    if (v && tree.Flag(v, "places")) {
      if (Arity(c) == 3 && (place = PlaceOf(Arg(c, 3)))) { return RefId(Arg(c, 2)); }  //put the marble in the basket
      if (Arity(c) == 2 && IsApp(Arg(c, 2), 2)) {  //moved into(the marble, the box)
        uint32_t pp = Arg(c, 2);
        if ((place = PlaceOf(MkApp(Head(pp), {Arg(pp, 2)})))) { return RefId(Arg(pp, 1)); }
      }
      return 0;
    }
    if (!v && Arity(c) == 2 && IsClause(Arg(c, 1)) && (place = PlaceOf(MkApp(Head(c), {Arg(c, 2)})))) {  //ran to(the pig ran, the house)
      uint32_t vc = VerbClause(Arg(c, 1));
      uint32_t n = vc ? NodeOf(Head(vc)) : 0;
      if (n && tree.Flag(n, "places") && Arity(vc) >= 1) { return RefId(Arg(vc, Arity(vc) == 2 ? 2 : 1)); }  //put(Mary, marble) in the basket: the object
    }
    place = 0;
    return 0;
  }
  //Where thing id is in view v (in(@6)), 0 if it doesn't say
  uint32_t Spot(uint32_t id, const std::vector<Held>& v) const {
    uint32_t at = 0;
    for (const Held& h : v) {
      uint32_t pl = 0;
      bool neg = h.neg;
      if (Puts(h.c, pl, neg) != id) { continue; }
      if (!neg) { at = pl; } else if (at && Arg(at, 1) == Arg(pl, 1)) { at = 0; }
    }
    return at;
  }
  //Held clause c in view v: 1 so, 0 not so, -1 it doesn't say (the latest that does)
  int Holds(uint32_t c, const std::vector<Held>& v) const {
    uint32_t pl = 0;
    bool neg = false;
    if (uint32_t id = Puts(c, pl, neg); id && HeadNode(c) == CORE(being)) {  //where: where it is now in that world
      uint32_t at = Spot(id, v);
      if (!at) { return -1; }
      return (Arg(at, 1) == Arg(pl, 1)) != neg ? 1 : 0;
    }
    int r = -1;
    for (const Held& h : v) {
      std::map<uint32_t, uint32_t> b;
      if (h.c == c || Unify(c, h.c, b)) { r = h.neg ? 0 : 1; }
    }
    return r;
  }

  /******************** PRESENCE ***********************/
  /* Who is where, and what reaches whom (World.h WORLDS). Each referent, at a moment on a timeline, is (Pos):
       gone      not in the context yet, or left (left, went out / away) and not back
       the scene here, nowhere said: everyone unplaced is taken to be together
       placed    where it was told to be or was put or went (Puts), in something that may be in something else (the
                 kitchen is in the house: Chain); came back puts one where they were before they left
     Between two of them, what can pass (Reach): see, hear, touch
       at it / near / beside / by one another          touch, see, hear (close enough to touch)
       the same place                                  see, hear
       different places in the same one (two rooms)    hear (through the walls)
       behind a barrier                                what it passes (the dictionary's passes: window sight, wall sound)
       across something (across the field)             see (too far to hear)
       unplaced and placed: together, unless the placed one went there (Mary went to the kitchen); else nothing
     What someone takes in of an event (Perceives): what's said or sounds (saying, making a sound: barked) by
     hearing, the rest by sight, of whoever does it or what it's of. Acts that change something by handling it need its
     doer to reach it (NeedsReach: put, move, hit, eat; an effect on it: blew the
     house down => it's down): what brought them there is what the act rests on (Requires, for counterfactuals)
     PROBLEM: distance is only these steps (no metres, no line of sight past things in the way, no light or dark)
     PROBLEM: an act told without its doer having been brought there (Mary picked up the marble in the garden, from the
     kitchen) doesn't move them there */
  struct Pos { char k = 'g'; uint32_t pl = 0; bool moved = false; };  //g gone, s the scene, p placed (pl: in(@6)); moved: went there
  struct Reach {
    bool see = false, hear = false, touch = false, sure = true;
    bool Any() const { return see || hear || touch; }
    bool Get() const { return touch || (see && hear && sure); }  //can get to it: beside it, or in the same place (not behind glass, not across a field)
  };
  //Did who go where clause c puts them (Mary went to the kitchen), rather than being said to be there (Mary was in it)?
  static bool Went(uint32_t c, uint32_t who) {
    uint32_t vc = VerbClause(c);
    return vc && HeadNode(vc) != CORE(being) && Agent(vc) == who;
  }
  //Where id is on the timeline real holds (Real), before when
  Pos PosOf(uint32_t id, int when, const std::vector<Held>& real) const {
    Pos p;
    //if (!id || id >= ents.size() || ents[id].since > when) { return p; }
    if (!id || id >= ents.size() || Since(id) > when) { return p; }  //not come up yet (a group they're in counts)
    p.k = 's';
    Pos before;
    before.k = 's';
    for (const Held& h : real) {
      if (h.when >= when) { break; }
      if (int l = h.neg ? 0 : Leaves(h.c, id)) {
        if (l > 0) { if (p.k != 'g') { before = p; } p = Pos{}; }
        else { p = before; }  //came back: where they were
      }
      uint32_t pl = 0;
      bool n = h.neg;
      uint32_t put = Puts(h.c, pl, n);
      if (!put || (put != id && !IsIn(id, ents[put].Members()))) { continue; }  //Mary and Anne were in the kitchen: each of them
      if (!n) { p = Pos{'p', pl, Went(h.c, put)}; }
      else if (p.k == 'p' && Arg(p.pl, 1) == Arg(pl, 1)) { p = Pos{}; p.k = 's'; }  //not in the box: nowhere said
    }
    return p;
  }
  //Where the scene is: where the first ones placed without going there were (Mary and Anne were in the kitchen), 0 if nowhere
  uint32_t Scene(const std::vector<Held>& real) const {
    for (const Held& h : real) {
      uint32_t pl = 0;
      bool n = h.neg;
      uint32_t id = Puts(h.c, pl, n);
      bool live = id && (Animate(id) || std::ranges::any_of(ents[id].Members(), [&](uint32_t m) { return Animate(m); }));
      if (live && !n && !Went(h.c, id)) { return RefId(Arg(pl, 1)); }
    }
    return 0;
  }
  //What place p is in, innermost first: the marble in the box in the kitchen in the house => box, kitchen, house; what's
  //nowhere said is in the scene (Scene)
  std::vector<uint32_t> Chain(const Pos& p, int when, const std::vector<Held>& real, bool scene = true) const {
    std::vector<uint32_t> out;
    Pos q = p;
    for (int d = 0; d < 6 && q.k == 'p'; d++) {
      uint32_t o = RefId(Arg(q.pl, 1));
      if (!o || IsIn(o, out)) { break; }
      out.push_back(o);
      q = PosOf(o, when, real);
    }
    uint32_t top = out.empty() ? 0 : out.back(), pk = CORE(place);
    bool place = top && ents[top].Kind() && pk && tree.Is(ents[top].Kind(), pk);  //the garden: a place of its own, not in the scene
    uint32_t sc = scene && !place && q.k != 'p' && (!out.empty() || q.k == 's') ? Scene(real) : 0;  //the box, nowhere said: in the kitchen, where it began
    if (sc && !IsIn(sc, out)) {
      out.push_back(sc);
      for (uint32_t up : Chain(PosOf(sc, when, real), when, real, false)) { if (!IsIn(up, out) && up != sc) { out.push_back(up); } }
    }
    return out;
  }
  //What barrier id lets through (the dictionary's passes: window sight, wall sound); not a barrier: nothing known
  Reach Passes(uint32_t id) const {
    Reach r;
    uint32_t k = id < ents.size() ? ents[id].Kind() : 0;
    const Prop* p = k ? tree.PropOf(k, "passes") : nullptr;
    if (!p) { return r; }
    r.see = p->Has("sight");
    r.hear = p->Has("sound");
    return r;
  }
  //What passes between a and b on the timeline real holds, before when
  Reach Between(uint32_t a, uint32_t b, int when, const std::vector<Held>& real) const {
    Reach r;
    if (a == b) { return Reach{true, true, true}; }
    Pos pa = PosOf(a, when, real), pb = PosOf(b, when, real);
    if (pa.k == 'g' || pb.k == 'g') { return r; }
    auto prep = [](const Pos& p) { return p.k == 'p' ? NodeName(Head(p.pl)) : std::string(); };
    auto at = [](const Pos& p, uint32_t o) { return p.k == 'p' && RefId(Arg(p.pl, 1)) == o; };
    auto close = [](const std::string& pr) { return pr == "near" || pr == "beside" || pr == "by"; };
    if (at(pa, b) || at(pb, a)) { return Reach{true, true, true}; }  //at the house: within reach of it
    std::vector<uint32_t> ca = Chain(pa, when, real), cb = Chain(pb, when, real);
    for (auto [p, q, cq] : {std::tuple{pa, pb, &cb}, std::tuple{pb, pa, &ca}}) {  //behind the window, across the field
      if (prep(p) == "behind" && !(prep(q) == "behind" && Arg(q.pl, 1) == Arg(p.pl, 1))) { return Passes(RefId(Arg(p.pl, 1))); }
      if (prep(p) == "across" && !(prep(q) == "across" && Arg(q.pl, 1) == Arg(p.pl, 1))) { r.see = true; return r; }
      (void)cq;
    }
    if (!ca.empty() && !cb.empty()) {
      if (ca[0] == cb[0]) { return Reach{true, true, close(prep(pa)) || close(prep(pb))}; }  //in the same room
      for (uint32_t x : ca) {
        if (!IsIn(x, cb)) { continue; }
        if (x == ca[0] || x == cb[0]) { return Reach{true, true, false}; }  //one in the room the other's in something in (the box in the kitchen)
        r.hear = true;  //rooms of one house
        return r;
      }
      return r;
    }
    if (ca.empty() && cb.empty()) { return Reach{true, true, false, false}; }  //nowhere said: together, near enough not known
    const Pos& placed = ca.empty() ? pb : pa;
    if (placed.moved) { return r; }  //went to the kitchen: not here
    return Reach{true, true, false, false};  //Mary is in the kitchen, Anne nowhere said: together
  }
  //Is clause c taken in by hearing (said, a sound: barked) rather than sight?
  static bool Heard(uint32_t c) {
    uint32_t vc = VerbClause(c), vn = vc ? NodeOf(Head(vc)) : 0;
    if (!vn) { return false; }
    for (const char* w : {"saying", "telling", "talking"}) { if (uint32_t k = Concept(w); k && tree.Is(vn, k)) { return true; } }
    return MeansBy(vn, "definition-sound");  //bark, shout: a loud noise
  }
  //Does who take in held event h (on the timeline real holds): about them, or reaching them by the sense it needs
  bool Perceives(uint32_t who, const Held& h, const std::vector<Held>& real) const {
    if (Mentions(h.c, who)) { return true; }
    uint32_t src = Agent(h.c);
    if (!src && IsApp(h.c) && Arity(h.c) >= 1) { src = RefId(Arg(h.c, 1)); }  //the marble is in the box: the marble
    if (!src) { return There(who, 0, h.when, &real); }
    Reach r = Between(who, src, h.when, real);
    return Heard(h.c) ? r.hear : r.see;
  }
  //Does act c need its doer to reach what it's done to (obj): it handles it or changes it
  bool NeedsReach(uint32_t c, uint32_t& obj) const {
    uint32_t vc = VerbClause(c), vn = vc ? NodeOf(Head(vc)) : 0;
    obj = vc && Arity(vc) >= 2 ? RefId(Arg(vc, 2)) : 0;
    if (!vn || !obj || obj == Agent(vc) || !IsAction(vn)) { return false; }
    if (tree.Flag(vn, "places") || tree.Flag(vn, "harm")) { return true; }
    for (uint32_t e : EffectsOf(c)) { if (Mentions(e, obj)) { return true; } }  //blew the house down: the house is down
    if (const Prop* p = tree.PropOf(vn, "uses"); p && p->Has("hands")) { return true; }
    if (tree.Is(vn, CORE(eating))) { return true; }
    return false;
  }
  //What act f needed done first to be possible: what brought its doer within reach of what it was done to
  std::vector<uint32_t> Requires(const Fact& f) const {
    bool fn = false, fr = false;
    uint32_t fc = Told(f, fn, fr), obj = 0, a = Agent(fc);
    if (fn || !a || !NeedsReach(fc, obj)) { return {}; }
    std::vector<Held> real = Real(f.line);
    if (!Between(a, obj, f.when, real).Get()) { return {}; }
    for (int i = (int)real.size() - 1; i >= 0; i--) {
      const Held& h = real[i];
      if (h.when >= f.when || h.neg) { continue; }
      uint32_t pl = 0;
      bool n = false;
      if (Puts(h.c, pl, n) != a && !Leaves(h.c, a)) { continue; }
      if (!Between(a, obj, h.when, real).Get()) { return {h.t}; }  //it's what brought them there
      break;
    }
    return {};
  }
  /* Can a see / hear / touch (reach) b? (c: seeing(@3, @4), as asked now): Yes, Mary can see Anne. / No, ...; 0 if
     it isn't one, or how near isn't known */
  uint32_t ReachQ(uint32_t c, bool neg, const std::string& tense) {
    uint32_t vc = VerbClause(c);
    if (tense != "PRESENT") { return 0; }  //did John see the dog? what was told
    if (!vc || vc != c || Arity(c) != 2) { return 0; }
    uint32_t a = RefId(Arg(c, 1)), b = RefId(Arg(c, 2)), vn = NodeOf(Head(c));
    std::string w = Name(Head(c));
    if (!w.empty() && w.back() == '*') { w.pop_back(); }
    if (vn) { for (const std::string& sp : Spellings(vn)) { if (sp == "see" || sp == "hear" || sp == "touch" || sp == "reach") { w = sp; } } }  //seeing = see
    if (!a || !b || (w != "see" && w != "hear" && w != "touch" && w != "reach")) { return 0; }
    int ln = LineOf(a);
    std::vector<Held> real = Real(ln);
    Reach r = Between(a, b, EVER, real);
    if ((w == "touch" || w == "reach") && !r.sure) { return 0; }
    bool so = (w == "see" ? r.see : w == "hear" ? r.hear : w == "reach" ? r.Get() : r.touch) != neg;
    std::vector<bool> said(ents.size(), true);
    uint32_t md = W(CORE(can)), nt = W(CORE(not_));  //can(not(seeing(...))): Mary can not see Anne
    uint32_t yes = MkApp(md, {c}), no = MkApp(md, {MkApp(nt, {c})});
    if (so) { return SayYes(Speakable(neg ? no : yes, said)); }
    return SayNo(Speakable(neg ? yes : no, said));
  }

  /* A lie: what claim (a told fact: John said that ... / Anne told Mary that ...) says against what its claimant's
     own world held then */
  bool Lying(uint32_t who, uint32_t claim, int line, int when) const {
    bool neg = false;
    uint32_t c = Untensed(claim, neg);
    int h = Holds(c, View({who}, line, when));
    if (h < 0 && !neg && Denied(claim, line, when) && Before(who, claim, line, when)) { return true; }  //shouted that a wolf was coming, and there was none (TRUST)
    return h >= 0 && (h == 1) == neg;
  }
  //Told fact f a claim (said or told): its claimant and the clause, else 0
  uint32_t Claim(const Fact& f, uint32_t& claim) const {
    bool neg = false, nr = false;
    uint32_t c = Told(f, neg, nr);
    if (Arity(c) == 2 && BranchNodeOf(Head(c)) == CORE(preposition) && IsClause(Arg(c, 1))) { c = VerbClause(c); }  //the next day he said that ...
    if (!c || neg || !IsApp(c) || !IsClause(T(c).args.back())) { return 0; }
    uint32_t v = NodeOf(Head(c)), sk = CORE(saying);
    if (!v || !sk || !tree.Is(v, sk)) { return 0; }
    claim = T(c).args.back();
    return RefId(Arg(c, 1));
  }
  //Did who lie (to whom, 0: anyone)? The latest lie, as a told fact, else nullptr
  const Fact* LieOf(uint32_t who, uint32_t to) const {
    const Fact* out = nullptr;
    for (const Fact& f : facts) {
      uint32_t claim = 0;
      if (f.generic || Claim(f, claim) != who || !Lying(who, claim, f.line, f.when)) { continue; }
      uint32_t c = Untensed0(f.term);
      if (to && !(Arity(c) == 3 && RefId(Arg(c, 2)) == to)) { continue; }
      out = &f;
    }
    return out;
  }

  //A false claim who made believing it (to whom, 0: anyone): the latest, else nullptr
  const Fact* WrongOf(uint32_t who, uint32_t to) const {
    const Fact* out = nullptr;
    for (const Fact& f : facts) {
      uint32_t claim = 0;
      if (f.generic || Claim(f, claim) != who || Lying(who, claim, f.line, f.when)) { continue; }
      uint32_t c = Untensed0(f.term);
      if (to && !(Arity(c) == 3 && RefId(Arg(c, 2)) == to)) { continue; }
      bool neg = false;
      int h = Holds(Untensed(claim, neg), Real(f.line));
      if ((h >= 0 && (h == 1) == neg) || (h < 0 && !neg && Denied(claim, f.line, f.when))) { out = &f; }
    }
    return out;
  }
  //No, who didn't lie: they thought their false claim (told fact f) was so, or they didn't (c: the lie asked of)
  uint32_t NotLying(uint32_t who, uint32_t to, uint32_t c, const std::string& tense, std::vector<bool>& said) {
    if (const Fact* f = WrongOf(who, to)) {
      uint32_t claim = 0;
      Claim(*f, claim);
      return MkApp(W(CORE(no_interjection)), {Speakable(MkApp(MkTag("PAST"), {MkApp(W(CORE(thinking)), {Ref(who), claim})}), said)});
    }
    return SayNo(Speakable(MkApp(MkTag(tense), {Negated(c)}), said));
  }
  //What a liar knew instead of their claim (told fact f): Anne knew the marble was in the box
  uint32_t Knew(uint32_t who, const Fact& f, std::vector<bool>& said) {
    uint32_t claim = 0;
    Claim(f, claim);
    bool neg = false;
    uint32_t c = Untensed(claim, neg), pl = 0;
    bool pn = false;
    uint32_t inst = 0;
    if (uint32_t id = Puts(c, pl, pn); id && HeadNode(c) == CORE(being)) {
      if (uint32_t at = Spot(id, View({who}, f.line, f.when))) { inst = MkApp(Head(c), {Arg(c, 1), at}); }
    }
    const Fact* none = inst || Holds(c, View({who}, f.line, f.when)) >= 0 ? nullptr : Denied(claim, f.line, f.when);
    if (none) { return Speakable(MkApp(MkTag("PAST"), {MkApp(W(CORE(knowing)), {Ref(who), none->term})}), said); }  //knew there was no wolf
    uint32_t knew = MkApp(MkTag("PAST"), {inst ? inst : (neg ? c : Negated(c))});
    return Speakable(MkApp(MkTag("PAST"), {MkApp(W(CORE(knowing)), {Ref(who), knew})}), said);
  }
  //Told fact f against what someone there held: they're surprised (Mary looked in the basket. The marble was not in the basket.)
  void Surprised(Fact& f) {
    if (f.generic || !f.when) { return; }
    bool neg = false, nr = false;
    uint32_t c = Event(f.term, neg, nr);
    if (f.sure.Doubted()) { neg = !neg; }  //told it wasn't: as believed
    if (nr) { return; }
    std::vector<Held> real = Real(f.line);
    for (uint32_t id = FIRST_THING; id < ents.size(); id++) {
      if (!Animate(id) || ents[id].hidden || ents[id].as || ents[id].plural || (!Mentions(c, id) && !There(id, f.line, f.when, &real))) { continue; }
      std::vector<Held> v = View({id}, f.line, f.when);
      int h = Holds(c, v);
      if (h < 0 || (h == 1) != neg) { continue; }
      if (Mentions(c, id) && Agent(c) == id) { continue; }  //what one does oneself isn't a surprise
      if (std::ranges::none_of(f.felt, [&](const Feeling& x) { return x.who == id && std::string(x.kind) == "surprised"; })) { f.felt.push_back({id, -0.5f, "surprised", 0}); }
    }
  }

  //What's done while it lives is imagined: undone at its end (Undo.h), if this is the mind's own world
  struct Imagined {
    World& w;
    bool noted, im;
    Ops ops;
    Ops* was = noting;
    Imagined(World& x, bool n) : w(x), noted(n), im(x.imagining) { if (noted) { Open(ops); } w.imagining = true; }
    ~Imagined() {
      w.imagining = im;
      if (noted) { ops.Undo(); noting = was; }
    }
  };
  /* fn done inside a world that's put back after (Undo.h: the mind's own is noted and its ops undone; another, a
     test's, is copied and restored): imagining, thinking as someone else */
  template <class Fn> void Within(Fn fn) {
    bool noted = facts.logs && ents.logs;
    std::optional<World> copy;
    if (!noted) { copy = *this; }
    {
      Imagined back(*this, noted);  //put back however it ends (Interrupt.h)
      fn();
    }
    if (copy) { *this = std::move(*copy); }
  }
  /* Thinking as the holders of chain would (Anne, Mary: as Anne thinks Mary would) on line: what's told there is
     replaced by their view (what they were there for or told), what's known of kinds kept (they're taken to know what
     we know of birds), and clause c (tensed as asked, neg: asked not so) asked there; the answer said as theirs
     (Mary probably thinks that Tweety flies), 0 if they'd not know. Inside Within: nothing of it stays
     PROBLEM: what we're told they don't know (Mary doesn't know that birds fly) is still theirs; rules aren't per mind
     //PROBLEM: their own goals and expectations aren't asked as theirs (what will Mary do?: OUTCOMES on the view) (done: AsThem re-explains and
     //re-forecasts what they hold: does Mary think the wolf will eat? what does Mary expect? OutlookOf) */
  /******************** KNOWLEDGE PROFILES ***********************/
  /* What someone knows of what this mind knows of kinds: whole classes or single items, told of them or of their kind.
     People mostly know almost nothing of a class or nearly all we know of it, so a profile is classes in or out, and
     items against them (knows nothing of birds but that they fly; knows all of birds but that penguins don't fly):
       a class       a kind and everything under it (birds), or a field of knowledge (the dictionary's knowledge: math
                     covers number and law; special: known only by those it's told of, or whose kind knows it)
       an item       one thing known of a kind: birds fly (a slot value), a penguin is a bird, wolves are carnivorous (a link)
       told          Mary knows nothing about birds / Mary knows about birds / Mary does not know that penguins do not
                     fly / Mary knows that birds fly: of them (rank 1); mathematicians know math (a behavior of the kind),
                     or the dictionary's knows on a kind (mathematician: knows math): of their kind (rank 0)
     The most specific wins: of them over of their kind, an item over a class, a deeper class over one above it; with
     nothing said a class is known, unless a special field covers it. Thinking as them (AsThem) takes what they don't
     know out of the dictionary (filled slots, links to classes like carnivorous) and of what's told of kinds, and puts
     it back after: Mary knows nothing about wolves, so a wolf coming to her isn't to eat her, as far as she can tell
     PROBLEM: what someone knows of individuals and the story is still what reached them (View), not a profile
     PROBLEM: a class out takes only what's said of its kinds, not what they inherit (wolves are mammals: what mammals do stays) */
  struct Know {
    uint32_t cls = 0;            //a class: a kind's concept (its subtree)
    uint32_t key = 0, val = 0;   //an item on cls: a slot (behavior, flying), or key 0 and val a class it links to (carnivorous)
    bool knows = true;
    int rank = 0;                //1 told of them, 0 of their kind
    bool Item() const { return key || val; }
  };
  //The kinds field or kind n stands for: a field of knowledge, what it covers (math: number, law) and its subfields';
  //anything else, itself
  std::vector<uint32_t> Covers(uint32_t n) const {
    uint32_t kn = CORE(knowledge);
    if (!n || !kn || !tree.IsAnc(n, kn)) { return {n}; }
    std::vector<uint32_t> out;
    std::function<void(uint32_t)> walk = [&](uint32_t f) {
      if (const Prop* p = tree.PropOf(f, "covers")) {
        for (const std::string& w : p->words) {
          for (uint32_t sn : tree.SensesOf(w)) { if (IsNoun(tree.senses[sn].node)) { out.push_back(tree.senses[sn].node); break; } }
        }
      }
      for (uint32_t k : tree.nodes[f].kids) { walk(k); }
    };
    walk(n);
    if (out.empty()) { out.push_back(n); }  //medicine: nothing in the tree it covers yet, so itself
    return out;
  }
  //that(PLURAL(bird)) => PLURAL(bird) (know that birds fly: that read on the noun)
  static uint32_t NoThat(uint32_t t) {
    Term x = T(t);
    if (x.k != TK::App) { return t; }
    if (x.args.size() == 2 && NodeName(x.args[0]) == "that" && !IsClause(x.args[1])) { return NoThat(x.args[1]); }
    std::vector<uint32_t> a;
    for (int i = 1; i < x.args.size(); i++) { a.push_back(NoThat(x.args[i])); }
    return MkApp(x.args[0], a);
  }
  //Referents in t as their kinds (@5, some wolves => PLURAL(wolf)): what's known of them is of the kind
  uint32_t AsKinds(uint32_t t) const {
    if (uint32_t id = RefId(t)) {
      uint32_t k = id < ents.size() ? ents[id].Kind() : 0;
      if (!k) { return t; }
      uint32_t sn = tree.nodes[k].name;
      return MkApp(MkTag("PLURAL"), {SenseWord(sn)});
    }
    Term x = T(t);
    if (x.k != TK::App) { return t; }
    std::vector<uint32_t> a;
    for (int i = 1; i < x.args.size(); i++) { a.push_back(AsKinds(x.args[i])); }
    return MkApp(x.args[0], a);
  }
  //What knowing x says is known (x: what's known: a clause, a kind or field, about(nothing / everything, X)), added to pr
  void KnowsOf(uint32_t x, bool knows, int rank, std::vector<Know>& pr) const {
    if (IsApp(x) && NodeId(Head(x)) == CORE(about) && Arity(x) == 2) {  //nothing / everything about birds
      std::string q = Name(Arg(x, 1));
      if (q == "nothing") { knows = !knows; }
      else if (q != "everything" && q != "a lot") { return; }
      x = Arg(x, 2);
    }
    if (IsClause(x)) {  //that birds fly: one item
      bool neg = false;
      uint32_t c = AsKinds(NoThat(Untensed(x, neg)));
      Statement st = Parts(c);
      uint32_t k = NodeOf(st.kind);
      if (!k || (!st.key && !st.cls)) { return; }
      pr.push_back({k, st.key, st.key ? st.val : NodeOf(st.cls), knows, rank});
      return;
    }
    uint32_t id = RefId(x), n = id && id < ents.size() ? ents[id].Kind() : NodeOf(KindWord(x));  //wolves: a referent of kind wolf
    if (!n) { return; }
    for (uint32_t c : Covers(n)) { if (c) { pr.push_back({c, 0, 0, knows, rank}); } }
  }
  //who's profile: what's told of them and of their kind (who 0: kind k's own)
  std::vector<Know> Profile(uint32_t who, uint32_t k = 0) const {
    std::vector<Know> pr;
    if (who) { k = KindOf(who); }
    if (k) {
      for (uint32_t a : tree.Lineage(k)) {  //mathematician: knows math
        if (const Prop* p = tree.PropOf(a, "knows")) {
          for (const std::string& w : p->words) { for (uint32_t sn : tree.SensesOf(w)) { if (IsNoun(tree.senses[sn].node)) { for (uint32_t c : Covers(tree.senses[sn].node)) { pr.push_back({c, 0, 0, true, 0}); } break; } } }
        }
      }
      for (const SlotEntry& sl : tree.SlotEntries(k, CORE(behavior))) {  //mathematicians know math (told: a behavior of the kind)
        uint32_t vc = VerbClause(sl.val);
        if (!vc || HeadNode(vc) != CORE(knowing) || Arity(vc) != 2 || !sl.sure.Believed()) { continue; }
        KnowsOf(Arg(vc, 2), !sl.share.None(), 0, pr);
      }
    }
    for (const Fact& f : facts) {  //Mary knows nothing about birds; Mary does not know that penguins do not fly
      if (!who) { break; }
      bool neg = false;
      uint32_t c = Untensed(f.term, neg);
      if (!f.Heard() || (!f.sure.Believed() && !f.sure.Doubted())) { continue; }  //told of them (what's concluded of them from their kind is rank 0, above)
      if (f.sure.Doubted()) { neg = !neg; }
      if (HeadNode(c) == CORE(knowing) && Arity(c) == 2 && RefId(Arg(c, 1)) == who) { KnowsOf(Arg(c, 2), !neg, 1, pr); continue; }
      if (IsApp(c) && NodeId(Head(c)) == CORE(about) && Arity(c) == 2 && HeadNode(Arg(c, 1)) == CORE(knowing) && Arity(Arg(c, 1)) == 1 && RefId(Arg(Arg(c, 1), 1)) == who) {
        KnowsOf(Arg(c, 2), !neg, 1, pr);  //Mary knows about birds
      }
    }
    return pr;
  }
  //Does profile pr know what's known of kind n (and, if key or val, that item on it)? The most specific entry says
  //What pr says of kind n (and that item): 1 known, -1 not, 0 nothing said
  int KnowsSaid(const std::vector<Know>& pr, uint32_t n, uint32_t key = 0, uint32_t val = 0) const {
    int best = -1;
    bool out = true;
    for (const Know& k : pr) {
      if (!k.cls || !tree.IsAnc(n, k.cls)) { continue; }
      if (k.Item() && !(k.cls == n && k.key == key && k.val == val)) { continue; }
      int score = k.rank * 1000 + (k.Item() ? 500 : 0) + (int)tree.Lineage(k.cls).size();
      if (score > best) { best = score; out = k.knows; }
    }
    return best < 0 ? 0 : out ? 1 : -1;
  }
  bool KnowsIn(const std::vector<Know>& pr, uint32_t n, uint32_t key = 0, uint32_t val = 0) const {
    if (int said = KnowsSaid(pr, n, key, val)) { return said > 0; }
    uint32_t kn = CORE(knowledge);  //nothing said: known, unless a special field covers it
    if (!kn) { return true; }
    std::function<bool(uint32_t)> special = [&](uint32_t f) {
      if (tree.Flag(f, "special")) { for (uint32_t c : Covers(f)) { if (tree.IsAnc(n, c)) { return true; } } }
      for (uint32_t k : tree.nodes[f].kids) { if (special(k)) { return true; } }
      return false;
    };
    return !special(kn);
  }
  /* does Mary know about birds? does Mary know that birds fly? does a mathematician know math? (KNOWLEDGE PROFILES), 0 if t
     isn't one about kinds or fields (does Mary know that the marble is in the box? is WORLDS'). Told: Yes / No; nothing
     said: Probably (we take them to know what we do), Probably not for a special field */
  uint32_t KnowQ(uint32_t t) {
    if (!HeadIs(t, "QUESTION") || Arity(t) != 1) { return 0; }
    uint32_t in = Arg(t, 1);
    if (!HeadIs(in, "PRESENT") || Arity(in) != 1) { return 0; }
    uint32_t c0 = Arg(in, 1), s0 = 0, x = 0;
    if (HeadNode(c0) == CORE(knowing) && Arity(c0) == 2) { s0 = Arg(c0, 1); x = Arg(c0, 2); }
    else if (IsApp(c0) && NodeId(Head(c0)) == CORE(about) && Arity(c0) == 2 && HeadNode(Arg(c0, 1)) == CORE(knowing) && Arity(Arg(c0, 1)) == 1) { s0 = Arg(Arg(c0, 1), 1); x = Arg(c0, 2); }
    if (!s0) { return 0; }
    std::vector<Know> asked;
    KnowsOf(x, true, 1, asked);  //what's asked of, as a profile entry: a class or an item
    if (asked.empty()) { return 0; }
    asking = true;
    uint32_t r = Resolve(in);
    uint32_t who = RefId(Resolve(s0));
    asking = false;
    uint32_t k = who ? 0 : NodeOf(KindWord(s0));
    if (!who && !k) { return 0; }
    std::vector<Know> pr = Profile(who, k);
    int said = 0;
    bool dflt = true;
    for (const Know& a : asked) {  //math: number and law, each
      int s = KnowsSaid(pr, a.cls, a.key, a.val);
      if (s < 0 || !said) { said = s; }
      dflt = dflt && KnowsIn(pr, a.cls, a.key, a.val);
    }
    std::vector<bool> sd(ents.size(), true);
    bool neg = false;
    uint32_t c = Untensed(r, neg);
    if (HeadNode(c) == CORE(knowing) && Arity(c) == 2 && IsClause(Arg(c, 2))) { c = MkApp(Head(c), {Arg(c, 1), AsKinds(NoThat(Arg(c, 2)))}); }  //that birds fly, not the birds
    if (said > 0) { return SayYes(Speakable(Present(c), sd)); }
    if (said < 0) { return SayNo(Speakable(Present(Negated(c)), sd)); }
    return Speakable(Probably(Present(dflt ? c : Negated(c))), sd);
  }
  //Does who know what's known of kind n (and that item)? (KNOWLEDGE PROFILES)
  bool KnowsOfKind(uint32_t who, uint32_t n, uint32_t key = 0, uint32_t val = 0) const { return KnowsIn(Profile(who), n, key, val); }
  /* What the holders of chain don't know taken out: the dictionary's filled slots and links to classes on kinds they
     don't know (kept in saved to put back), and what's told of those kinds. prs: their profiles (Profile, read before
     what's told is taken out). False if nothing was taken */
  bool Unknown(const std::vector<std::vector<Know>>& prs, TypeTree& saved) {
    auto known = [&](uint32_t n, uint32_t key, uint32_t val) {
      for (const std::vector<Know>& pr : prs) { if (!KnowsIn(pr, n, key, val)) { return false; } }
      return true;
    };
    //A link to a feature class, known as the feature it holds (FEATURES): carnivorous as the class, flying as flying
    auto linkKnown = [&](uint32_t n, const Link& l) {
      if (tree.IsProperty(l.parent)) { Feature f = FeatureOf(l.parent); return !f.key || known(n, f.key, f.val); }
      return !IsAdjective(l.parent) || known(n, 0, l.parent);
    };
    bool any = false;
    for (uint32_t n = 1; n < tree.nodes.size() && !any; n++) {
      for (const Slot& sl : tree.nodes[n].slots) { if (sl.val && !known(n, sl.key, sl.val)) { any = true; break; } }
      //for (const Link& l : tree.nodes[n].also) { if (tree.BranchNode(l.parent) == CORE(adjective) && !known(n, 0, l.parent)) { any = true; break; } }
      //for (const Link& l : tree.nodes[n].also) {
      //  if (!tree.IsProperty(l.parent)) { continue; }
      //  for (const Slot& ps : tree.nodes[l.parent].slots) { if (ps.val && !known(n, ps.key, ps.val)) { any = true; } }
      //}
      for (const Link& l : tree.nodes[n].also) { if (!linkKnown(n, l)) { any = true; break; } }
    }
    if (!any) { return false; }
    saved = tree;
    for (uint32_t n = 1; n < tree.nodes.size(); n++) {
      std::erase_if(tree.nodes[n].slots, [&](const Slot& sl) { return sl.val && !known(n, sl.key, sl.val); });
      //std::erase_if(tree.nodes[n].also, [&](const Link& l) { return tree.BranchNode(l.parent) == CORE(adjective) && !known(n, 0, l.parent); });
      //std::erase_if(tree.nodes[n].also, [&](const Link& l) {  //flying, as a property: known as the feature it is (PROPERTIES)
      //  return tree.IsProperty(l.parent) && std::ranges::any_of(tree.nodes[l.parent].slots, [&](const Slot& ps) { return ps.val && !known(n, ps.key, ps.val); });
      //});
      std::erase_if(tree.nodes[n].also, [&](const Link& l) { return !linkKnown(n, l); });
    }
    for (size_t i = 0; i < facts.size();) {  //birds fly, as told: theirs only if they know it
      bool neg = false;
      Statement st = Parts(NoThat(Untensed(facts[i].term, neg)));
      uint32_t k = NodeOf(st.kind);
      if (k && (st.key || st.cls) && !known(k, st.key, st.key ? st.val : NodeOf(st.cls))) { Unlearn(facts[i]); facts.erase(facts.begin() + i); continue; }
      i++;
    }
    return true;
  }
  /* fn done as the holders of chain would think on line ln (inside Within): what's told there replaced by their view,
     told to this mind (SELF) so it's felt, explained and expected again (asThem), as they'd do it */
  template <class Fn> void AsThem(const std::vector<uint32_t>& chain, int ln, Fn fn) {
    std::vector<Held> v = View(chain, ln);
    std::vector<std::vector<Know>> prs;
    for (uint32_t h : chain) { prs.push_back(Profile(h)); }
    Within([&] {
      for (size_t i = 0; i < facts.size();) {  //what's so there, as we know it: gone
        if (!facts[i].generic && (facts[i].line == ln || !facts[i].Heard())) { Unlearn(facts[i]); facts.erase(facts.begin() + i); continue; }
        i++;
      }
      for (size_t i = 0; i < guesses.size();) { if (guesses[i].line == ln) { guesses.erase(guesses.begin() + i); continue; } i++; }  //and what we guessed of it: theirs is guessed again from their view
      for (size_t i = 0; i < hyps.size(); i++) { if (hyps[i].line == ln) { hyps[i].prior = 0; } }
      TypeTree saved;
      bool masked = Unknown(prs, saved);  //what they don't know of kinds (KNOWLEDGE PROFILES)
      uint32_t was = speaker;
      int l0 = line;
      speaker = SELF;
      line = ln;
      asThem = true;
      for (const Held& h : v) {  //what they hold, as if told
        uint32_t tag = IsApp(h.t) && IsTagSym(Head(h.t)) ? Head(h.t) : MkTag("PAST");
        Absorb(MkApp(tag, {h.neg ? Negated(h.c) : h.c}));
      }
      fn();
      speaker = was;
      line = l0;
      asThem = false;
      if (masked) { tree = std::move(saved); }
    });
  }
  uint32_t ThinkAs(const std::vector<uint32_t>& chain, int ln, uint32_t c, const std::string& tense, bool neg) {
    uint32_t ans = 0;
    AsThem(chain, ln, [&] {
      size_t n0 = replies.size();
      uint32_t asked = MkApp(MkTag(tense), {c});  //asked so: not so is the answer flipped (does Tweety not fly? is answered Yes, Tweety does not fly)
      Absorb(MkApp(MkTag("QUESTION"), {asked}));
      if (replies.size() > n0) { ans = replies.back().second; }
    });
    std::vector<bool> said(ents.size(), true);
    if ((!ans || ans == DontKnow()) && tense == "FUTURE" && !neg && !HasWh(c)) {  //nothing in their view leads them to expect it: they probably don't
      uint32_t x = MkApp(MkTag("FUTURE"), {c});
      for (int i = (int)chain.size() - 1; i >= 0; i--) { x = Present(MkApp(W(CORE(thinking)), {Ref(chain[i]), x})); }
      return Speakable(Probably(Negated(x)), said);
    }
    if (!ans || ans == DontKnow()) { return 0; }
    if (neg && IsApp(ans, 1) && (NodeOf(Head(ans)) == CORE(yes) || Name(Head(ans)) == "no")) {  //does Mary think Tweety does not fly? No, Mary thinks Tweety flies
      ans = MkApp(Word(NodeOf(Head(ans)) == CORE(yes) ? "no" : "yes", "interjection"), {Arg(ans, 1)});
    }
    //std::vector<bool> said(ents.size(), true);
    std::function<uint32_t(uint32_t)> theirs = [&](uint32_t a) -> uint32_t {  //Yes, Tweety flies => Yes, Mary thinks that Tweety flies
      std::string h = Name(Head(a));
      if (IsApp(a, 1) && (h == "yes" || h == "no" || h == "probably" || h == "possibly")) { return MkApp(Head(a), {theirs(Arg(a, 1))}); }
      for (int i = (int)chain.size() - 1; i >= 0; i--) { a = Present(MkApp(W(CORE(thinking)), {Ref(chain[i]), a})); }
      return a;
    };
    return Speakable(theirs(ans), said);
  }
  /* What the holders of chain expect (OUTCOMES as they'd work them out: Outlook inside AsThem), likeliest first, said as
     theirs (Mary thinks the wolf will probably eat.); their line is the first holder's */
  std::vector<std::pair<uint32_t, float>> OutlookOf(const std::vector<uint32_t>& chain) {
    std::vector<std::pair<uint32_t, float>> out;
    if (chain.empty()) { return Outlook(line); }
    int ln = LineOf(chain[0]);
    AsThem(chain, ln, [&] { out = Outlook(ln); });
    std::vector<bool> said(ents.size(), true);
    for (auto& [t, p] : out) {
      for (int i = (int)chain.size() - 1; i >= 0; i--) { t = Present(MkApp(W(CORE(thinking)), {Ref(chain[i]), t})); }
      t = Speakable(t, said);
    }
    return out;
  }
  /* Questions about worlds (0 if t isn't one):
       where is the marble?                         its place, as things stand: In the box.
       is the marble in the basket?                 No, the marble is in the box.
       where does Mary think the marble is?         Mary thinks the marble is in the basket. (nested: Anne thinks Mary thinks ...)
       does Mary think that the marble is in the box?   No, Mary thinks the marble is in the basket.
       where will Mary look for the marble?         where she thinks it is: In the basket.
       did Anne lie to Mary?                        Yes, Anne lied to Mary. / No. */
  uint32_t WorldQ(uint32_t t) {
    std::vector<bool> said(ents.size(), true);
    bool where = (NodeOf(Head(t))) == CORE(where) && Arity(t) == 1;
    uint32_t q = where ? Arg(t, 1) : t;
    if (!HeadIs(q, "QUESTION") || Arity(q) != 1) { return 0; }
    uint32_t inner = Arg(q, 1);
    std::string tense = IsTagSym(Head(inner)) ? Name(Head(inner)) : "PRESENT";
    asking = true;
    uint32_t r = Resolve(inner);
    asking = false;
    bool neg = false;
    uint32_t c = Untensed(r, neg);
    //Whose world: thinks that ... (thinks that ...)
    std::vector<uint32_t> chain;
    uint32_t who = 0, p = 0;
    uint32_t outer = c;
    while (Attitude(c, who, p) && !neg && chain.size() < 4) {
      chain.push_back(who);
      if (IsApp(p) && IsTagSym(Head(p))) { tense = Name(Head(p)); }  //does Mary think the wolf will eat? asked of the future
      c = Untensed(p, neg);
    }
    auto say = [&](uint32_t clause) {  //Mary thinks (that Anne thinks) clause, as asked
      uint32_t x = MkApp(MkTag(tense), {clause});
      for (int i = (int)chain.size() - 1; i >= 0; i--) { x = Present(MkApp(W(CORE(thinking)), {Ref(chain[i]), x})); }
      return Speakable(x, said);
    };
    auto look = [&](uint32_t x, uint32_t& thing) {  //looking for the marble: whose, what
      Term y = T(x);
      if (y.k == TK::App && y.args.size() == 3 && NodeId(y.args[0]) == CORE(for_) && IsClause(y.args[1])) {
        uint32_t vc = VerbClause(y.args[1]);
        if (vc && (HeadNode(vc) == CORE(looking) || HeadName(vc) == "searching")) { thing = RefId(y.args[2]); return Agent(vc); }
      }
      return 0u;
    };
    int line0 = 0;
    {
      uint32_t any = 0;
      ForRefs(c, [&](uint32_t id) { if (!any && id >= FIRST_THING) { any = id; } });
      line0 = any ? LineOf(any) : line;
    }
    if (where) {
      uint32_t thing = 0;
      if (uint32_t seeker = look(c, thing); seeker && thing) {  //where will Mary look for the marble? where she thinks it is
        uint32_t at = Spot(thing, View({seeker}, LineOf(thing)));
        return at ? MkApp(Head(at), {Speakable(Arg(at, 1), said)}) : 0;
      }
      if (HeadNode(c) != CORE(being) || Arity(c) != 2 || Name(Arg(c, 2)) != "_") { return 0; }
      uint32_t id = RefId(Arg(c, 1));
      if (!id) { return 0; }
      uint32_t at = Spot(id, View(chain, LineOf(id)));
      if (const uint32_t g = at || !chain.empty() ? 0 : ents[id].from) { if (const uint32_t pl = PlaceNow(g)) { return Probably(MkApp(Head(pl), {Speakable(Arg(pl, 1), said)})); } }  //the forest's trees were there (FOLDING)
      if (!at) { return chain.empty() ? 0 : DontKnow(); }
      if (chain.empty()) { return MkApp(Head(at), {Speakable(Arg(at, 1), said)}); }
      return say(MkApp(Head(c), {Arg(c, 1), at}));
    }
    //if (HasWh(c)) { return 0; }
    if (HasWh(c) && chain.empty()) { return 0; }
    if (HasWh(c)) { uint32_t r = ThinkAs(chain, line0, c, tense, neg); return r ? r : DontKnow(); }  //what does Mary think the wolf will do?
    if (HeadNode(c) == CORE(lying)) {  //did Anne lie (to Mary)?
      uint32_t liar = RefId(Arg(c, 1)), to = 0;
      if (!liar) { return 0; }
      if (const Fact* f = LieOf(liar, to)) { return SayYes(Knew(liar, *f, said)); }
      return NotLying(liar, to, c, tense, said);
    }
    if (IsApp(c, 2) && NodeName(Head(c)) == "to" && IsClause(Arg(c, 1)) && HeadNode(VerbClause(Arg(c, 1))) == CORE(lying)) {
      uint32_t liar = Agent(Arg(c, 1)), to = RefId(Arg(c, 2));
      if (!liar) { return 0; }
      if (const Fact* f = LieOf(liar, to)) { return SayYes(Knew(liar, *f, said)); }
      return NotLying(liar, to, VerbClause(Arg(c, 1)), tense, said);
    }
    if (uint32_t rq = chain.empty() ? ReachQ(c, neg, tense) : 0) { return rq; }  //can Mary see Anne? (PRESENCE)
    uint32_t pl = 0;
    bool pn = false;
    uint32_t id = Puts(c, pl, pn);
    if (chain.empty()) {  //is the marble in the basket? where it is now
      if (!id || HeadNode(c) != CORE(being) || tense != "PRESENT") { return 0; }
      uint32_t at = Spot(id, View({}, LineOf(id)));
      if (!at) { return 0; }
      bool so = (Arg(at, 1) == Arg(pl, 1)) != pn;
      if (so != neg) { return SayYes(Speakable(r, said)); }
      return SayNo(Speakable(Present(MkApp(Head(c), {Arg(c, 1), at})), said));
    }
    std::vector<Held> v = View(chain, line0);
    int h = tense == "FUTURE" ? -1 : Holds(c, v);  //what will be isn't held: it's expected, as they would (ThinkAs)
    //if (h < 0) { return 0; }
    if (h < 0) { return ThinkAs(chain, line0, c, tense, neg); }  //not held as such: what they'd make of what they hold
    bool so = (h == 1) != neg;
    uint32_t asked = MkApp(MkTag(tense), {neg ? Negated(c) : c});
    for (int i = (int)chain.size() - 1; i >= 0; i--) { asked = Present(MkApp(W(CORE(thinking)), {Ref(chain[i]), asked})); }
    if (so) { return SayYes(Speakable(asked, said)); }
    if (id && HeadNode(c) == CORE(being)) {  //No, Mary thinks the marble is in the basket
      if (uint32_t at = Spot(id, v)) { return SayNo(say(MkApp(Head(c), {Arg(c, 1), at}))); }
    }
    (void)outer;
    return SayNo(say(neg ? c : Negated(c)));
  }

  /******************** IMAGINING ***********************/
  //would(PERFECT(eating(...))) => the clause asked of as it would be told: PAST(eating(...)); would(X) => PRESENT(X);
  //could(X) => can(X) (as can Tweety fly? is read)
  static uint32_t Demodal(uint32_t t, bool& perfect) {
    Term x = T(t);
    if (x.k != TK::App) { return t; }
    std::string h = Name(x.args[0]);
    if ((h == "would" || h == "could") && x.args.size() == 2) {
      uint32_t c = x.args[1];
      if (HeadIs(c, "PERFECT") && Arity(c) == 1) { perfect = true; c = Arg(c, 1); }
      if (h == "could") { return perfect ? MkApp(MkTag("PAST"), {MkApp(W(CORE(can)), {c})}) : MkApp(W(CORE(can)), {c}); }
      return MkApp(MkTag(perfect ? "PAST" : "PRESENT"), {c});
    }
    std::vector<uint32_t> a;
    for (int i = 1; i < x.args.size(); i++) { a.push_back(Demodal(x.args[i], perfect)); }
    return MkApp(x.args[0], a);
  }
  /* An answer said as what would be: Yes, Tweety can fly => Yes, Tweety could fly; John did not eat the apple =>
     John would not have eaten the apple (perfect: asked of the past); probably stays outside */
  static uint32_t Would(uint32_t t, bool perfect, bool could = false) {
    Term x = T(t);
    if (x.k != TK::App) { return t; }
    std::string h = Name(x.args[0]);
    bool tag = x.args.size() == 2 && (h == "PRESENT" || h == "PAST" || h == "FUTURE");
    bool can = (x.args.size() == 2 && h == "can") || (tag && could);  //could Tweety fly? Yes, Tweety could fly
    if (tag || can) {
      uint32_t c = x.args[1];
      if (tag && NodeOf(Head(c)) == CORE(probably) && Arity(c) == 1) { return MkApp(W(CORE(probably)), {Would(MkApp(x.args[0], {Arg(c, 1)}), perfect, could)}); }
      bool pf = perfect || h == "PAST";
      if (tag && NodeOf(Head(c)) == CORE(can) && Arity(c) == 1) { can = true; c = Arg(c, 1); }
      bool neg = false;
      if (NodeOf(Head(c)) == CORE(not_) && Arity(c) == 1) { neg = true; c = Arg(c, 1); }
      if (pf) { c = MkApp(MkTag("PERFECT"), {c}); }
      if (neg) { c = MkApp(W(CORE(not_)), {c}); }
      return MkApp(Word(can ? "could" : "would", ""), {c});
    }
    std::vector<uint32_t> a;
    for (int i = 1; i < x.args.size(); i++) { a.push_back(Would(x.args[i], perfect, could)); }
    return MkApp(x.args[0], a);
  }
  //PAST(PERFECT(X)) => PAST(X): had not been hungry, as told
  static uint32_t Unperfect(uint32_t t) {
    Term x = T(t);
    if (x.k != TK::App) { return t; }
    if (Name(x.args[0]) == "PERFECT" && x.args.size() == 2) { return Unperfect(x.args[1]); }
    std::vector<uint32_t> a;
    for (int i = 1; i < x.args.size(); i++) { a.push_back(Unperfect(x.args[i])); }
    return MkApp(x.args[0], a);
  }
  //The subject a clause is about: its agent, or what it says something is (John was hungry: John)
  static uint32_t SubjectOf(uint32_t c) {
    if (uint32_t a = Agent(c)) { return a; }
    return IsApp(c) && Arity(c) >= 1 ? RefId(Arg(c, 1)) : 0;
  }
  /* What told fact f rests on, as far as it's known: each way it's supported, as the facts that way needs together
     (A because B and C: {B, C}). Known ways:
       told causes        the pig ran because the wolf came: {the wolf came}
       goals and needs    John was hungry (a need: to eat) / John wanted to eat: what its owner did after that the aim
                          covers (John ate an apple) rests on each; what else John did doesn't (John read a book)
       steps toward one   why did the wolf come to the house? probably to eat the pig (its explanations, EXPLAINING:
                          hyps and guessed goals): it rests on each goal or need told before it that's after that aim
       explanations       a hyp whose claim was told (he was kind)
       pairs              what usually follows what (PAIRS): the effect, after its cause, bound alike
     A kind's drive (wolves eat pigs) isn't a way of its own: what's told before it is what moved them
     PROBLEM: a step toward a step (came to the house, to blow it down, to eat the pig) is found only one why back */
  std::vector<std::vector<uint32_t>> Supports(const Fact& f) const {
    std::vector<std::vector<uint32_t>> out;
    bool fn = false, fr = false;
    uint32_t fc = Told(f, fn, fr);
    for (const auto& [e, cs] : causes) { if (e == f.term && !cs.empty()) { out.push_back(cs); } }
    std::vector<std::pair<uint32_t, uint32_t>> whys;  //(owner, aim) of f's explanations: why f was done
    for (const Hyp& h : hyps) { if (h.act == f.term && h.aim && h.prior > 0) { whys.push_back({h.owner, h.aim}); } }
    for (const Goal& g : guesses) { if (g.act == f.term && g.aim) { whys.push_back({g.owner, g.aim}); } }
    if (uint32_t a = fn ? 0 : Agent(fc); a && Deliberate(fc)) {  //why was it done? for a goal (WhyDone): it rests on what that rests on
      std::vector<Goal> gs = Goals(a);
      int bi = BestGoal(gs, fc, f.when, f.line);
      if (bi >= 0 && gs[bi].when <= f.when && gs[bi].fact != f.term) {
        if (gs[bi].act && gs[bi].act != f.term) { out.push_back({gs[bi].act}); }  //a need's (hungry: to eat), or what it was guessed from
        for (const Fact& g : facts) {
          if (g.term != gs[bi].fact || g.line != f.line) { continue; }
          if (g.Heard()) { out.push_back({g.term}); }  //he wanted to eat: told
          for (const Reason& r : g.why) { if (!r.premises.empty()) { out.push_back(r.premises); } }  //hungry => wants to eat
        }
      }
    }
    for (const Fact& g : facts) {
      if (g.generic || !g.Heard() || g.line != f.line || !g.when || g.when >= f.when || g.term == f.term) { continue; }
      bool gn = false, gr = false;
      uint32_t gc = Told(g, gn, gr), owner = 0, aim = 0;
      if (gn) { continue; }
      aim = AimOf(gc, &owner);
      if (!aim) { if ((aim = NeedOf(g))) { owner = RefId(Arg(gc, 1)); } }
      bool by = false;
      if (aim && owner && !fn && Agent(fc) == owner && Serves(aim, fc)) { by = true; }  //hungry, then ate
      for (const auto& [o, a] : whys) { if (aim && o == owner && (Serves(aim, a) || Serves(a, aim))) { by = true; } }  //hungry, then came (to eat)
      for (const Pair& x : pairs) {
        std::map<uint32_t, uint32_t> b;
        if (!by && PairP(x) >= 0.3f && Match(x.cause, gc, b) && Match(x.effect, fc, b)) { by = true; }
      }
      for (const Hyp& h : hyps) {
        bool hn = false, hr = false;
        if (!by && h.act == f.term && h.claim && Event(h.claim, hn, hr) == Event(g.term, gn, gr) && !hn) { by = true; }
      }
      if (by) { out.push_back({g.term}); }
    }
    return out;
  }
  /* Does f depend on what's gone: it rests on something that went, and every way it was supported lost one (the pig
     ran because the wolf came, and because the dog barked: without the wolf it still ran). What isn't known to rest
     on anything stays */
  bool DependsOn(const Fact& f, const std::set<uint32_t>& gone) const {
    for (uint32_t r : Requires(f)) { if (gone.contains(r)) { return true; } }  //what had to be first (PRESENCE): the wolf came to the house, then blew it down
    std::vector<std::vector<uint32_t>> ways = Supports(f);
    if (ways.empty()) { return false; }
    for (const auto& w : ways) { if (std::ranges::none_of(w, [&](uint32_t t) { return gone.contains(t); })) { return false; } }
    return true;
  }
  /* Supposed: p made so in the mind (inside Imagine). Against what was told (if John had not been hungry), it goes
     back there: what was told against it goes, and what's known to depend on that (DependsOn: what's to be imagined
     again); what isn't stays */
  void Suppose(uint32_t p) {
    p = Unperfect(p);
    bool neg = false;
    asking = true;
    uint32_t pos = Resolve(Positive(p, neg));
    asking = false;
    bool n0 = false;
    uint32_t c = Untensed(pos, n0);
    int back = -1, at = 0;
    for (size_t i = 0; i < facts.size(); i++) {
      const Fact& f = facts[i];
      bool fn = false, nr = false;
      if (f.generic || !f.when || Event(f.term, fn, nr) != c) { continue; }
      if (f.sure.Doubted()) { fn = !fn; }
      if (fn != neg) { back = f.line; at = f.when; }
    }
    uint32_t was = speaker;
    speaker = SELF;
    if (back < 0) { Absorb(p); speaker = was; return; }  //not against anything told: as if told
    //uint32_t subj = SubjectOf(c);
    std::set<uint32_t> gone;
    for (const Fact& f : facts) {  //what was told against it
      bool fn = false, nr = false;
      if (!f.generic && f.line == back && Event(f.term, fn, nr) == c) { gone.insert(f.term); }
    }
    //for (...) { if (fc && (fc == c || (f.when > at && subj && SubjectOf(fc) == subj))) ... }  //what its subject did after: all of it (now only what depends on it)
    for (bool more = true; more;) {  //and what's known to depend on what goes, until nothing more does
      more = false;
      for (const Fact& f : facts) {
        if (gone.contains(f.term) || f.generic || f.line != back || !f.Heard()) { continue; }
        if (DependsOn(f, gone)) { gone.insert(f.term); more = true; }
      }
    }
    for (size_t i = 0; i < facts.size();) {
      if (facts[i].line == back && gone.contains(facts[i].term)) { Unlearn(facts[i]); facts.erase(facts.begin() + i); continue; }
      i++;
    }
    for (Hyp& h : hyps) { if (gone.contains(h.act)) { h.prior = 0; } }  //what they explained or made one want (NEEDS) goes with them
    erase_if(guesses, [&](const Goal& g) { return gone.contains(g.act) || gone.contains(g.fact); });
    int ln = line;
    line = back;
    Absorb(p);
    for (Fact& f : facts) { if (f.term == last && last && f.line == back) { f.when = at; } }  //where it was told otherwise
    line = ln;
    speaker = was;
    Review();
  }
  /* What's expected of clause c on its timeline (OUTCOMES), when nothing told answers it: Probably. / Probably not.
     deny: nothing foreseen is Probably not (imagining: what would differ); else 0 (will John sing? nothing to go on) */
  uint32_t Expect(uint32_t pos, uint32_t said, bool deny = true) {
    bool neg = false;
    uint32_t c = Untensed(pos, neg);
    uint32_t id = SubjectOf(c);
    int ln = id ? LineOf(id) : line;
    int last = 0;
    for (const Fact& f : facts) { if (f.line == ln) { last = std::max(last, f.when); } }
    float p = 0;
    for (const Outcome& o : Forecast(ln, last)) { if (Serves(o.aim, c) || Serves(c, o.aim)) { p = std::max(p, o.p); } }
    if (p >= SURE_AT) { return SayYes(said); }
    if (p > 0) { return Probably(said); }
    if (!deny) { return 0; }
    return Probably(Negated(said));
  }
  //will the wolf eat? (a yes / no about the future) nothing told answers it: what's expected (Expect), 0 if nothing is
  uint32_t WillQ(uint32_t t) {
    if (!HeadIs(t, "QUESTION") || Arity(t) != 1) { return 0; }
    uint32_t in = Will(Arg(t, 1));  //is the wolf going to eat? too
    if (!HeadIs(in, "FUTURE") || Arity(in) != 1 || HasWh(in)) { return 0; }
    asking = true;
    uint32_t pos = Resolve(in);
    asking = false;
    std::vector<bool> said(ents.size(), true);
    return Expect(pos, Speakable(pos, said), false);
  }
  //What would happen, from what's expected on the current timeline (what would happen if ...?), 0 if nothing
  uint32_t WhatNext(uint32_t who = 0) {
    std::vector<bool> said(ents.size(), true);
    int ln = who ? LineOf(who) : line, last = 0;
    for (const Fact& f : facts) { if (f.line == ln) { last = std::max(last, f.when); } }
    std::vector<Outcome> os = Forecast(ln, last);
    std::ranges::stable_sort(os, [](const Outcome& a, const Outcome& b) { return a.p > b.p; });
    for (const Outcome& o : os) {
      if (who && o.owner != who && Agent(o.aim) != who) { continue; }
      uint32_t fut = MkTag("FUTURE");
      return Speakable(MkApp(fut, {o.p >= SURE_AT ? o.aim : Probably(o.aim)}), said);
    }
    return 0;
  }
  //The outcomes expected on line after everything told on it (OUTCOMES), likeliest first
  std::vector<Outcome> Expected(int ln) const {
    int last = 0;
    for (const Fact& f : facts) { if (f.line == ln) { last = std::max(last, f.when); } }
    std::vector<Outcome> os = Forecast(ln, last);
    std::ranges::stable_sort(os, [](const Outcome& a, const Outcome& b) { return a.p > b.p; });
    return os;
  }
  /* What would happen (imagined) against what was expected (before): something new expected, else something
     expected that wouldn't be (The wolf probably would not eat.), else what's still expected; 0 if nothing */
  uint32_t Differs(const std::vector<Outcome>& before, int ln) {
    std::vector<bool> said(ents.size(), true);
    std::vector<Outcome> now = Expected(ln);
    uint32_t fut = MkTag("FUTURE");
    auto in = [](const std::vector<Outcome>& os, uint32_t aim) { return std::ranges::any_of(os, [&](const Outcome& o) { return o.aim == aim; }); };
    for (const Outcome& o : now) { if (!in(before, o.aim)) { return Speakable(MkApp(fut, {o.p >= SURE_AT ? o.aim : Probably(o.aim)}), said); } }
    for (const Outcome& o : before) { if (!in(now, o.aim)) { return Speakable(MkApp(fut, {Probably(Negated(o.aim))}), said); } }
    if (!now.empty()) { return Speakable(MkApp(fut, {now[0].p >= SURE_AT ? now[0].aim : Probably(now[0].aim)}), said); }
    return 0;
  }
  //what will happen? (what's expected on the current timeline: WhatNext)
  static bool HappenQ(uint32_t t) {
    if (!HeadIs(t, "QUESTION") || Arity(t) != 1) { return false; }
    uint32_t in = Will(Arg(t, 1));
    if (!HeadIs(in, "FUTURE") || Arity(in) != 1) { return false; }
    uint32_t c = Arg(in, 1);
    return HeadNode(c) == CORE(happening) && Arity(c) == 1 && IsWhat(Arg(c, 1));
  }
  //A question what someone will do (what will the dog do?): who, else 0
  uint32_t DoQ(uint32_t t) {
    if (!HeadIs(t, "QUESTION") || Arity(t) != 1) { return 0; }
    uint32_t in = Will(Arg(t, 1));
    if (!HeadIs(in, "FUTURE") || Arity(in) != 1) { return 0; }
    uint32_t c = Arg(in, 1);
    if (HeadNode(c) != CORE(doing) || Arity(c) != 2 || !IsWhat(Arg(c, 2))) { return 0; }
    asking = true;
    uint32_t r = Resolve(Arg(c, 1));
    asking = false;
    return RefId(r);
  }
  /* Question q answered inside the suppositions sups (Imagine): they're made so, q asked, its answer kept and
     everything done undone (Undo.h), so the mind is as it was. Said as what would be: Yes, Tweety could fly */
  uint32_t Imagine(const std::vector<uint32_t>& sups, uint32_t q) {
    bool perfect = false;
    uint32_t asked = Demodal(q, perfect);
    bool modal = asked != q;  //would / could: answered as what would be
    bool could = false;
    for (uint32_t u = q; IsApp(u) && !could; u = T(u).args.back()) { could = NodeOf(Head(u)) == CORE(could); if (Arity(u) < 1) { break; } }
    std::vector<uint32_t> ss;
    for (uint32_t p : sups) {  //if Tweety had wings, could it fly? the past of a supposition is now (had been: then)
      bool pf = false;
      for (uint32_t u = p; IsApp(u); u = T(u).args.back()) { pf |= HeadIs(u, "PERFECT"); if (Arity(u) < 1) { break; } }
      if (!pf && !perfect && HeadIs(p, "PAST") && Arity(p) == 1) { p = Present(Arg(p, 1)); }
      ss.push_back(p);
    }
    bool what = false;  //what would happen?
    if (HeadIs(asked, "QUESTION") && Arity(asked) == 1) {
      bool n = false;
      uint32_t c = Untensed(Arg(asked, 1), n);
      what = HeadNode(c) == CORE(happening) && Arity(c) == 1 && IsWhat(Arg(c, 1));
    }
    std::vector<Outcome> before = Expected(line);  //what's expected as things are: what would happen is what differs
    bool noted = facts.logs && ents.logs;
    std::optional<World> copy;
    if (!noted) { copy = *this; }  //not the mind's own (a test's): put back from a copy
    uint32_t ans = 0;
    {
      Imagined back(*this, noted);  //put back however it ends (Interrupt.h)
      for (uint32_t p : ss) { Suppose(p); }
      size_t n0 = replies.size();
      if (what) { ans = Differs(before, line); }
      else {
        Absorb(asked);
        if (replies.size() > n0) { ans = replies.back().second; }
        if ((!ans || ans == DontKnow()) && HeadIs(asked, "QUESTION") && !HasWh(asked)) {  //nothing told: what's expected
          asking = true;
          uint32_t pos = Resolve(Arg(asked, 1));
          asking = false;
          std::vector<bool> said(ents.size(), true);
          ans = Expect(pos, Speakable(pos, said));
        }
      }
    }
    if (copy) { *this = std::move(*copy); }
    if (!ans) { return DontKnow(); }
    return modal && ans != DontKnow() ? Would(ans, perfect, could) : ans;
  }
  /* A supposition (if Tweety had wings, / suppose that Tweety has wings), kept for the questions that follow, or a
     question asked in one (what would happen if ...?): its answer; 0 if t isn't one */
  uint32_t Supposing(uint32_t t, bool& took) {
    took = false;
    Term x = T(t);
    std::string h = Name(Head(t));
    if (x.k == TK::App && x.args.size() == 3 && (NodeOf(x.args[0])) == CORE(if_) && IsClause(x.args[2])) {
      if (Name(x.args[1]) == "_") { supposed.push_back(x.args[2]); took = true; return 0; }  //if Tweety had wings, ...
      if (HeadIs(x.args[1], "QUESTION")) {  //what would happen if the wolf was not hungry? would Tweety fly if ...
        std::vector<uint32_t> s = supposed;
        s.push_back(x.args[2]);
        took = true;
        return Imagine(s, x.args[1]);
      }
    }
    if (h == "COMMAND" && Arity(t) == 1) {  //suppose that Tweety has wings
      uint32_t c = Arg(t, 1);
      uint32_t v = IsApp(c) ? NodeOf(Head(c)) : 0;
      if (v && tree.Flag(v, "imagines") && IsClause(T(c).args.back())) { supposed.push_back(T(c).args.back()); took = true; return 0; }
    }
    if (!supposed.empty() && (h == "QUESTION" || ((NodeOf(Head(t))) == CORE(where) && Arity(t) == 1))) { took = true; return Imagine(supposed, t); }
    return 0;
  }

  //What a chain of holders believes (Mary; Anne, Mary), as told: each clause once, the latest way (Tai::Believes)
  std::vector<uint32_t> BelievedBy(const std::vector<uint32_t>& chain) {
    std::vector<uint32_t> out;
    if (chain.empty()) { return out; }
    std::vector<Held> v = View(chain, LineOf(chain.back()));
    std::vector<bool> said(ents.size(), false);
    for (size_t i = 0; i < v.size(); i++) {
      bool later = false;
      for (size_t j = i + 1; j < v.size(); j++) { later |= v[j].c == v[i].c; }
      uint32_t pl = 0;
      bool pn = false;
      uint32_t id = Puts(v[i].c, pl, pn);
      for (size_t j = i + 1; j < v.size() && id; j++) { uint32_t p2 = 0; bool n2 = false; later |= Puts(v[j].c, p2, n2) == id; }  //where it is: the latest place
      if (later) { continue; }
      bool n = false;
      uint32_t t = Positive(v[i].t, n);
      out.push_back(Speakable(v[i].neg ? Negated(t) : t, said));
    }
    std::vector<uint32_t> placed;  //where things are now, in that world: The marble is in the basket.
    for (const Held& h : v) {
      uint32_t pl = 0;
      bool pn = false;
      uint32_t id = Puts(h.c, pl, pn);
      if (!id || IsIn(id, placed)) { continue; }
      placed.push_back(id);
      if (uint32_t at = Spot(id, v)) { out.push_back(Speakable(Present(MkApp(W(CORE(being)), {Ref(id), at})), said)); }
    }
    return out;
  }

  /******************** NEEDS ***********************/
  /* A living thing keeps its body above baseline: a need state (the dictionary's seeks: hungry seeks eating, thirsty
     drinking, tired sleeping, cold getting warm; else its definition's need or desire to) told of it is a goal of its own,
     NEED_P likely: the wolf was hungry => the wolf will probably eat. It lasts until met or the state is denied, and
     it explains what they do (Bears: a need the aim answers)
     PROBLEM: things have rules too (cracked => fragile, shiny => slippery): told as rules (RULES) they work; they aren't
     known before told */
  //What need state adj makes who seek (hungry => eating(@4)), 0 if none
  uint32_t Seeks(uint32_t adj, uint32_t who) const {
    uint32_t n = NodeOf(adj);
    if (!n) { return 0; }
    const Prop* p = tree.PropOf(n, "seeks");
    if (!p || p->words.empty() || p->words[0] == "no") { return 0; }
    if (who < ents.size() && ents[who].Kind() && !ents[who].name && !Living(ents[who].Kind())) { return 0; }  //a cold house wants nothing
    std::vector<uint32_t> as{Ref(who)};
    for (size_t i = 1; i < p->words.size(); i++) {  //warm: beside cold on its scale
      std::string err;
      uint32_t sib = tree.Find(p->words[i] + "@" + tree.Name(tree.nodes[n].parent), err);
      as.push_back(sib ? NodeWord(sib) : Word(p->words[i]));
    }
    return MkApp(Word(p->words[0], "action"), as);
  }
  //The aim told fact f's need state gives its holder (the wolf was hungry => eating(@4)), 0 if f isn't one
  uint32_t NeedOf(const Fact& f) const {
    bool neg = false, near = false;
    uint32_t c = Told(f, neg, near);
    if (neg || !IsApp(c) || Arity(c) != 2 || (NodeOf(Head(c))) != CORE(being)) { return 0; }
    uint32_t who = RefId(Arg(c, 1));
    if (!Animate(who)) { return 0; }
    if (uint32_t aim = Seeks(Arg(c, 2), who)) { return aim; }
    std::vector<uint32_t> vs = AimsOf(Arg(c, 2));  //its definition: a need or desire to
    return vs.empty() ? 0 : MkApp(vs[0], {Ref(who)});
  }
  //A need told (f): a goal of its holder's own (NEEDS). Was it one?
  bool Need(const Fact& f) {
    uint32_t aim = NeedOf(f);
    if (!aim) { return false; }
    bool neg = false, near = false;
    uint32_t c = Told(f, neg, near), who = RefId(Arg(c, 1));
    for (const Goal& g : Goals(who)) { if (g.line == f.line && g.status == 'o' && Serves(Head(g.aim) == Head(aim) ? g.aim : aim, aim)) { return true; } }  //already after it
    uint32_t tense = IsApp(f.term) && IsTagSym(Head(f.term)) ? Head(f.term) : MkTag("PRESENT");
    Hyp h;
    h.act = f.term;
    h.owner = who;
    h.aim = aim;
    h.claim = MkApp(tense, {MkApp(W(CORE(wanting)), {Ref(who), aim})});
    h.prior = NEED_P;
    h.when = f.when;
    h.line = f.line;
    h.why = "need";
    hyps.push_back(h);
    return true;
  }

  /******************** KIND GOALS ***********************/
  /* What everything of a kind wants, never told: standing goals, the dictionary's wants / avoids on a kind, inherited
     (animal: wants living; avoids hungry thirsty tired cold hurt). They answer what someone wants of themselves:
       does a pig want to live?            Yes, a pig wants to live.
       does the wolf want to be hungry?    No, the wolf does not want to be hungry. (a state avoided)
       does a pig want to die / be eaten?  No (harm to it: the verb's harm flag, harm subject for dying)
       what does the wolf want?            an open goal of its own first (the wolf was hungry: to eat), else its kind's
     and what someone does about a harm they foresee to themselves (what will the first pig do?): worked out from their
     view (OutlookOf), a harm to them that their kind avoids is got away from: The first pig will probably run away from
     the wolf. (FLEE_P times how likely they think the harm is)
     PROBLEM: a kind's goals don't make needs (a need is still the state's seeks); wanting what others want (a mother
     her child's) and goals of purpose (a job, a game) aren't kinds' yet
     PROBLEM: does a dog want to be cold? with nothing about weather reads cold as blunt (said of an animal): unanswered
     PROBLEM: getting away is the only answer to a harm foreseen; hiding, fighting, asking for help aren't weighed */
  static constexpr float FLEE_P = 0.8f;  //one who foresees harm to themselves tries to get away
  //What kind k's dictionary lists under key, from its nearest ancestor that says (animal: avoids hungry ...)
  std::vector<std::string> KindList(uint32_t k, const char* key) const {
    if (!k) { return {}; }
    for (uint32_t a : tree.Lineage(k)) { if (const Prop* p = tree.PropOf(a, key)) { return p->words; } }
    return {};
  }
  //A referent's kind: its own, or a person if it's someone by name (John)
  uint32_t KindOf(uint32_t id) const {
    if (!id || id >= ents.size()) { return 0; }
    uint32_t told = 0;
    for (const Fact& f : facts) {  //I am a mathematician: what it's told they are, the latest
      bool neg = false;
      uint32_t c = Untensed(f.term, neg);
      if (neg || f.generic || !f.sure.Believed() || HeadNode(c) != CORE(being) || Arity(c) != 2 || RefId(Arg(c, 1)) != id) { continue; }
      uint32_t w = KindWord(Arg(c, 2)), n = w ? NodeOf(w) : 0;
      if (n && IsNoun(n) && (!ents[id].Kind() || tree.IsAnc(n, ents[id].Kind()))) { told = n; }
    }
    if (told) { return told; }
    return ents[id].Kind() ? ents[id].Kind() : IsPerson(ents[id]) ? CORE(person) : 0;
  }
  //The kind a subject term is: a referent's kind, or the kind a(pig) names
  uint32_t KindOfTerm(uint32_t s) const {
    if (uint32_t id = RefId(s); id && id < ents.size()) { return KindOf(id); }
    uint32_t w = KindWord(s);
    return w ? NodeOf(w) : 0;
  }
  //Does s (a referent, or a kind: a pig), of kind k, want clause c by what its kind wants? 1 wants (living), 0 doesn't
  //(a state avoided, harm to it), -1 its kind says nothing of it
  int KindWants(uint32_t k, uint32_t s, uint32_t c) const {
    std::vector<std::string> wants = KindList(k, "wants"), avoids = KindList(k, "avoids");
    if (wants.empty() && avoids.empty()) { return -1; }
    auto same = [&](uint32_t a) { return a == s || (RefId(a) && RefId(a) == RefId(s)) || (!RefId(s) && KindWord(a) && KindWord(a) == KindWord(s)); };
    auto in = [](const std::vector<std::string>& l, const std::string& w) { return IsIn(w, l); };
    if (IsApp(c, 1) && NodeOf(Head(c)) == CORE(not_)) { int w = KindWants(k, s, Arg(c, 1)); return w < 0 ? w : 1 - w; }  //not to be hungry
    if (HeadNode(c) == CORE(being) && Arity(c) == 2 && same(Arg(c, 1))) {
      std::string a = NodeName(Arg(c, 2));
      if (in(avoids, a)) { return 0; }
      if (in(wants, a)) { return 1; }
    }
    uint32_t vc = VerbClause(c);
    if (!vc) { return -1; }
    bool subj = false;
    if (Harms(Head(vc), subj)) {  //to die, to be eaten
      if (subj && same(Arg(vc, 1))) { return 0; }
      if (!subj && Arity(vc) >= 2 && same(Arg(vc, 2))) { return 0; }
    }
    if (in(wants, HeadName(vc)) && same(Arg(vc, 1))) { return 1; }  //to live
    return -1;
  }
  //What s (of kind k) wants as its kind does, said: wanting(s, living(s)), and not wanting the states it avoids
  std::vector<uint32_t> KindGoalsOf(uint32_t k, uint32_t s) const {
    std::vector<uint32_t> out;
    uint32_t w = W(CORE(wanting));
    for (const std::string& v : KindList(k, "wants")) {
      uint32_t n = Concept(v.c_str());
      if (n && IsAction(n)) { out.push_back(MkApp(w, {s, MkApp(Word(v, "action"), {s})})); }
    }
    std::vector<uint32_t> as;
    for (const std::string& v : KindList(k, "avoids")) { if (!tree.SensesOf(v).empty()) { as.push_back(Word(v, "adjective")); } }
    if (!as.empty()) {
      //uint32_t st = as.size() == 1 ? as[0] : MkApp(W(CORE(or_)), as);
      uint32_t st = as.back();  //hungry or (thirsty or (tired or cold)), as read
      for (int i = (int)as.size() - 2; i >= 0; i--) { st = MkApp(W(CORE(or_)), {as[i], st}); }
      out.push_back(Negated(MkApp(w, {s, MkApp(W(CORE(being)), {s, st})})));
    }
    return out;
  }
  //What a referent or a kind (pig: a pig) wants as its kind does, said; empty if its kind says nothing
  std::vector<uint32_t> KindGoals(uint32_t id, uint32_t k) {
    uint32_t sub = 0;
    if (id) { sub = Ref(id); k = KindOfTerm(sub); }
    else if (k) { uint32_t sn = tree.nodes[k].name; sub = MkApp(W(CORE(a)), {SenseWord(sn)}); }
    std::vector<bool> said(ents.size(), true);
    std::vector<uint32_t> out;
    for (uint32_t g : KindGoalsOf(k, sub)) { out.push_back(Speakable(Present(g), said)); }
    return out;
  }
  /* does a pig want to live? does the wolf want to be hungry? what does the wolf want? (KIND GOALS), 0 if t isn't one
     its kind's goals answer */
  uint32_t WantQ(uint32_t t) {
    if (!HeadIs(t, "QUESTION") || Arity(t) != 1) { return 0; }
    uint32_t in = Arg(t, 1);
    if (!HeadIs(in, "PRESENT") || Arity(in) != 1) { return 0; }
    uint32_t c0 = Arg(in, 1);
    if (HeadName(c0) != "wanting" || Arity(c0) != 2) { return 0; }
    asking = true;
    uint32_t r = Resolve(in);
    asking = false;
    bool neg = false;
    uint32_t c = Untensed(r, neg);
    if (HeadName(c) != "wanting" || Arity(c) != 2) { return 0; }
    uint32_t s = Arg(c, 1), x = Arg(c, 2), k = KindOfTerm(s);
    std::vector<bool> said(ents.size(), true);
    if (IsWhat(x)) {  //what does the wolf want? its own open goal first, else what its kind wants
      if (uint32_t id = RefId(s)) {
        float best = 0;
        uint32_t aim = 0;
        for (const Goal& g : Goals(id)) {
          if (g.status != 'o') { continue; }
          float p = g.guessed ? g.p : 1;
          if (p > best) { best = p; aim = g.aim; }
        }
        if (aim) {
          uint32_t a = Present(MkApp(W(CORE(wanting)), {s, aim}));
          return Speakable(best >= SURE_AT ? a : Probably(a), said);
        }
      }
      std::vector<uint32_t> gs = KindGoalsOf(k, s);
      if (gs.empty()) { return 0; }
      for (uint32_t& g : gs) { g = Present(g); }
      return Speakable(gs.size() == 1 ? gs[0] : MkApp(W(CORE(and_)), gs), said);
    }
    if (!IsClause(x)) { return 0; }
    int w = KindWants(k, s, x);
    if (w < 0) { return 0; }
    if ((w == 1) != neg) { return SayYes(Speakable(r, said)); }
    return SayNo(Speakable(Present(w == 1 ? c : Negated(c)), said));
  }
  /* What who will do about a harm they foresee to themselves (from their view: OutlookOf's outcomes), if their kind
     avoids it: get away from whoever would do it. 0 if they foresee none */
  uint32_t Defend(uint32_t who) {
    if (!who || who >= ents.size() || !Animate(who)) { return 0; }
    int ln = LineOf(who);
    std::vector<Outcome> os;
    AsThem({who}, ln, [&] {
      os = Expected(ln);
      for (Outcome& o : os) {  //the wolf was hungry and came to Anne: to eat, so her (its kind's drive toward hers, and an act toward her)
        uint32_t vc = VerbClause(o.aim);
        if (o.victim || !o.owner || !vc || Arity(vc) != 1) { continue; }
        bool drive = false, toward = false;
        for (const Drive& d : Drives(ents[o.owner].Kind())) { drive |= NodeOf(d.verb) == NodeOf(Head(vc)) && KindOf(who) && tree.Is(KindOf(who), d.to); }
        for (const Fact& f : facts) {
          bool n = false, nr = false;
          if (f.line != ln || f.generic) { continue; }
          uint32_t c = Told(f, n, nr);
          toward |= !n && !nr && Agent(c) == o.owner && Toward(c, who, ln, EVER);
        }
        if (drive && toward) { o.aim = MkApp(Head(vc), {Arg(vc, 1), Ref(who)}); o.victim = who; }
      }
    });
    uint32_t k = KindOfTerm(Ref(who));
    for (const Outcome& o : os) {
      if (!o.owner || o.owner == who || !o.victim || !Among(o.victim, who)) { continue; }
      if (KindWants(k, Ref(who), o.aim) != 0) { continue; }
      float p = o.p * FLEE_P;
      uint32_t run = MkApp(W(CORE(from)), {MkApp(W(CORE(away)), {MkApp(W(CORE(running)), {Ref(who)})}), Ref(o.owner)});
      std::vector<bool> said(ents.size(), true);
      return Speakable(MkApp(MkTag("FUTURE"), {p >= SURE_AT ? run : Probably(run)}), said);
    }
    return 0;
  }

  /******************** PAIRS ***********************/
  /* What follows what (event pairing): a cause and its usual effect, as patterns (referents and noun phrases as their
     kinds: %<kind>, shared between the two when the same; _ anything), and how likely:
       told       when china is dropped, it breaks (when / whenever with kinds, not individuals): PAIR_TOLD
       observed   one event then the next on a timeline, counted: we dressed, the dog hid under the bed (twice, then
                  we dressed: the dog will probably hide under the bed): followed / times the cause was seen, from
                  PAIR_SEEN followings on. What states lead to is the same (Levi was challenged, he got emotional)
     Each is an outcome after its cause (Follows), until it happens or is denied (the china did not break: surprising)
     PROBLEM: counts are kept for the session (not in the dictionary); patterns are by kind, so two of a kind can be
     confused; nothing generalizes up the tree (a cup breaks, a glass breaks => brittle things break) */
  static constexpr float PAIR_TOLD = 0.85f;  //a told pairing, said of kinds
  static constexpr int PAIR_SEEN = 2;       //followings seen before it's expected
  struct Pair { uint32_t cause = 0, effect = 0; float told = 0; int followed = 0; bool operator==(const Pair&) const = default; };
  Bank<Pair> pairs;
  std::map<std::string, int> causesSeen;  //pattern key => times it happened
  //Is fact f only from references (a definition read: background, not the story)?
  bool Background(const Fact& f) const {
    return !f.just.empty() && std::ranges::all_of(f.just, [&](const Just& j) { return j.source < ents.size() && ents[j.source].reference; });
  }
  uint32_t lastTold = 0;  //the last statement told (said again right after: emphasis, not another happening)
  //Is fact term t an event (something happening: dressed, hid), not a state (is hungry, has wings)?
  static bool Happens(uint32_t t) {
    bool n = false, r = false;
    uint32_t c = Event(t, n, r), vc = VerbClause(c), vn = vc ? NodeOf(Head(vc)) : 0;
    return vn && !tree.Flag(vn, "state") && !AimOf(c);
  }
  static bool Pronoun(uint32_t t) { std::string n = Name(t); return n == "it" || n == "he" || n == "she" || n == "they" || n == "him" || n == "her" || n == "them"; }
  /* Event clause c as a pattern: referents and noun phrases as their kinds. In a cause each is a role (%<kind>.<n>);
     in an effect, one that was in the cause is that role (the china dropped breaks: the same china), another is any
     of its kind (%<kind>: some house, not the one blown down); pronouns %? (what a told effect's it stands for) */
  uint32_t Pattern(uint32_t c, std::map<uint32_t, int>& roles, bool cause) const {
    auto slot = [&](uint32_t key, uint32_t k) {
      auto it = roles.find(key);
      if (it == roles.end() && cause) { it = roles.emplace(key, (int)roles.size() + 1).first; }
      return MkTag("%" + std::to_string(k) + (it != roles.end() ? "." + std::to_string(it->second) : ""));
    };
    if (uint32_t id = RefId(c)) { return slot(c, id < ents.size() ? ents[id].Kind() : 0); }
    if (Pronoun(c)) { return MkTag("%?"); }
    Term x = T(c);
    if (x.k == TK::Sym) { uint32_t n = NodeOf(c); return n && IsNoun(n) ? slot(c, n) : c; }
    if (x.k != TK::App) { return c; }
    if (!IsVerb(x.args[0]) && !IsClause(c)) {  //a noun phrase: china, a(glass), PLURAL(cup)
      if (uint32_t w = KindWord(c); w && NodeOf(w) && IsNoun(NodeOf(w))) { return slot(MkTag("%k" + std::to_string(NodeOf(w))), NodeOf(w)); }
    }
    std::vector<uint32_t> as;
    for (int i = 1; i < x.args.size(); i++) { as.push_back(Pattern(x.args[i], roles, cause)); }
    return MkApp(x.args[0], as);
  }
  static bool Role(uint32_t p) { return Name(p).starts_with("%") && Name(p).find('.') != std::string::npos; }
  static uint32_t SlotKind(uint32_t p) {
    std::string n = Name(p).substr(1);
    if (n == "?") { return 0; }
    return (uint32_t)std::stoul(n.substr(0, n.find('.')));
  }
  //The last %k placeholder in p (what a pronoun in the effect stands for: when china is dropped it breaks)
  static uint32_t LastSlot(uint32_t p) {
    if (Role(p)) { return p; }
    Term x = T(p);
    uint32_t r = 0;
    if (x.k == TK::App) { for (int i = 1; i < x.args.size(); i++) { if (uint32_t s = LastSlot(x.args[i])) { r = s; } } }
    return r;
  }
  static uint32_t Fill(uint32_t p, uint32_t from, uint32_t to) {
    if (p == from) { return to; }
    Term x = T(p);
    if (x.k != TK::App) { return p; }
    std::vector<uint32_t> as;
    for (int i = 1; i < x.args.size(); i++) { as.push_back(Fill(x.args[i], from, to)); }
    return MkApp(x.args[0], as);
  }
  //Does event clause c fit pattern p (binding its %k to referents and phrases)?
  bool Match(uint32_t p, uint32_t c, std::map<uint32_t, uint32_t>& b) const {
    std::string pn = Name(p);
    if (pn == "_") { return true; }
    if (pn.starts_with("%")) {
      uint32_t k = SlotKind(p);
      uint32_t ck = KindIn(c);
      if (!RefId(c) && !ck) { return false; }
      if (k && (!ck || !tree.Is(ck, k))) { return false; }
      if (!Role(p)) { return true; }  //any of its kind
      if (auto it = b.find(p); it != b.end()) { return it->second == c; }
      b[p] = c;
      return true;
    }
    Term x = T(p), y = T(c);
    if (x.k != y.k) { return false; }
    if (x.k == TK::Sym) { return p == c || (NodeOf(p) && NodeOf(p) == NodeOf(c)); }
    if (x.k != TK::App || x.args.size() != y.args.size()) { return false; }
    if (x.args[0] != y.args[0] && !(NodeOf(x.args[0]) && NodeOf(x.args[0]) == NodeOf(y.args[0]))) { return false; }
    for (int i = 1; i < x.args.size(); i++) { if (!Match(x.args[i], y.args[i], b)) { return false; } }
    return true;
  }
  //Effect pattern e made an event on line: its placeholders as bound, else the latest referent of that kind, else a kind
  uint32_t Make(uint32_t e, const std::map<uint32_t, uint32_t>& b) const {
    std::string pn = Name(e);
    if (pn.starts_with("%")) {
      if (auto it = b.find(e); it != b.end()) { return it->second; }
      uint32_t k = SlotKind(e), best = 0;
      auto bound = [&](uint32_t id) { return std::ranges::any_of(b, [&](auto& kv) { return RefId(kv.second) == id; }); };  //another of its kind
      for (uint32_t id = FIRST_THING; id < ents.size(); id++) { if (k && ents[id].Kind() && tree.Is(ents[id].Kind(), k) && !bound(id) && (!best || ents[id].last > ents[best].last)) { best = id; } }
      return best ? Ref(best) : k ? AKind(k) : W(CORE(something));
    }
    Term x = T(e);
    if (x.k != TK::App) { return e; }
    std::vector<uint32_t> as;
    for (int i = 1; i < x.args.size(); i++) { as.push_back(Make(x.args[i], b)); }
    return MkApp(x.args[0], as);
  }
  //A told pairing (when(effect, cause) of kinds, before referents are put in): kept, said nothing back. Was t one?
  bool TellPair(uint32_t t) {
    if (!IsApp(t) || Arity(t) != 2) { return false; }
    std::string h = tree.Name(NodeOf(Head(t)));
    if (h != "when" && h != "whenever") { return false; }
    std::function<bool(uint32_t)> definite = [&](uint32_t u) {  //the dog, John: about individuals, not kinds
      Term x = T(u);
      if (x.k == TK::Sym) { return Name(u) == "the" || (Name(u).ends_with("*") && std::isupper((unsigned char)Name(u)[0])) || Name(u) == "I" || Name(u) == "you" || Name(u) == "we"; }
      for (uint32_t a : x.args) { if (definite(a)) { return true; } }
      return false;
    };
    uint32_t eff = Arg(t, 1), cause = Arg(t, 2);
    if (!IsClause(eff) || !IsClause(cause) || definite(t)) { return false; }
    bool n1 = false, r1 = false, n2 = false, r2 = false;
    std::map<uint32_t, int> roles;
    uint32_t cp = Pattern(Event(cause, n1, r1), roles, true), ep = Pattern(Event(eff, n2, r2), roles, false);
    if (n1 || n2) { return false; }
    if (uint32_t last = LastSlot(cp)) { ep = Fill(ep, MkTag("%?"), last); }  //it: what was dropped
    for (Pair& p : pairs) { if (p.cause == cp && p.effect == ep) { p.told = PAIR_TOLD; return true; } }
    pairs.push_back({cp, ep, PAIR_TOLD, 0});
    return true;
  }
  //Told event e and the one told just before it on its line: one more following seen
  void Observe(const Fact& e) {
    bool n = false, r = false;
    uint32_t c = Told(e, n, r);
    if (n || r || !e.when || e.generic || Background(e) || Wanted(c)) { return; }  //a definition read, a want: not what happened
    std::map<uint32_t, int> own;
    uint32_t cp0 = Pattern(c, own, true);
    causesSeen[TermStr(cp0)]++;
    keyTerm[TermStr(cp0)] = cp0;
    for (const Fact& p : facts) {
      bool pn = false, pr = false;
      if (p.generic || !p.Heard() || p.line != e.line || p.when != e.when - 1) { continue; }
      if (Background(p)) { return; }
      uint32_t pc = Told(p, pn, pr);
      if (pn || pr || AimOf(pc) || AimOf(c) || Wanted(pc)) { return; }
      uint32_t pv = VerbClause(pc), ev = VerbClause(c);
      if (!pv || !ev || Head(pv) == Head(ev)) { return; }  //the first pig built a house, the second pig built a house: one after another, not one because of the other
      std::map<uint32_t, int> roles;
      uint32_t cp = Pattern(pc, roles, true), ep = Pattern(c, roles, false);
      for (Pair& x : pairs) { if (x.cause == cp && x.effect == ep) { x.followed++; return; } }
      pairs.push_back({cp, ep, 0, 1});
      return;
    }
  }
  //How likely pair x's effect is after its cause
  float PairP(const Pair& x) const {
    float seen = 0;
    if (x.followed >= PAIR_SEEN) {
      auto it = causesSeen.find(TermStr(x.cause));
      int n = it == causesSeen.end() ? 0 : it->second;
      seen = x.followed / (float)std::max(n, x.followed + 1);  //followed of the times seen, this one too (not followed yet)
    }
    return std::max(x.told, seen);
  }
  //What's expected to follow what happened on line up to upto (PAIRS): each pair's latest cause, its effect not yet told
  std::vector<Outcome> Follows(int line, int upto) const {
    std::vector<Outcome> out;
    for (const Pair& x : pairs) {
      float p = PairP(x);
      if (p < 0.3f) { continue; }
      const Fact* cause = nullptr;
      std::map<uint32_t, uint32_t> b;
      for (const Fact& h : facts) {
        bool n = false, r = false;
        if (h.generic || !h.Heard() || h.line != line || !h.when || h.when > upto) { continue; }
        std::map<uint32_t, uint32_t> hb;
        if (Match(x.cause, Told(h, n, r), hb) && !n && !r) { cause = &h; b = hb; }
      }
      if (!cause) { continue; }
      uint32_t eff = Make(x.effect, b);
      bool over = false;
      for (const Fact& h : facts) {
        bool n = false, r = false;
        if (h.generic || h.line != line || h.when <= cause->when || h.when > upto) { continue; }
        std::map<uint32_t, uint32_t> hb = b;
        if (Told(h, n, r) == eff || Match(x.effect, Told(h, n, r), hb)) { over = true; break; }  //it happened, or didn't
      }
      if (over || std::ranges::any_of(out, [&](const Outcome& o) { return o.aim == eff; })) { continue; }
      out.push_back({eff, 0, Agent(eff), Victim(eff), p, false});
    }
    return out;
  }

  /******************** FADING ***********************/
  /* Forgetting goes over the timeline and fades each memory by what kind of event it is (Weigh sets gist, its
     stability's multiplier, each moment): what can be made again goes first, what the story stands on stays.
       felt           × (1 + EMOTION_W × intensity)   harm, goals met and failed, surprise (EMOTIONS)
       a setting      × (1 + SETTING_W × uses)        it brought in referents later events use (there were three
                                                      little pigs; the first pig built a house of straw), up to 4
       made again     × (1 - RECON_W × expected)      a habit kept (the wolf blew the second house down too), or a
                                                      conclusion it would draw anyway (told, but it follows)
       words said     × QUOTE_W                       the wording of what someone said (the wolf said let me come in):
                                                      the gist is what happened
       a turn         × (1 + SHIFT_W × shift)        it moved what could happen (OUTCOMES: the wolf came; saved)
       a dead end     × DETAIL_W                      what it brought in nothing uses, and nothing follows from it
                                                      (climbed down the chimney into a pot of boiling water)
     So a story fades to how it started (who, what they had), what was felt, and how it came out; what was imagined
     about it (thoughts, Tai: THOUGHT_W) goes first of all
     PROBLEM: a dead end at the very end (the outcome) is only kept if it's felt
     PROBLEM: gist doesn't merge like events into one (the wolf blew down two houses) */
  static constexpr double SETTING_W = 0.25;  //per later use of what it brought in, up to 4 (2x)
  static constexpr double CAUSE_W = 2;       //told as why something happened, or as what came of it: a story hangs on these
  static constexpr double RECON_W = 0.5;     //what can be made again keeps half as long, at most
  static constexpr double QUOTE_W = 0.5;     //the wording of speech
  static constexpr double DETAIL_W = 0.6;    //a detail nothing uses
  static constexpr double SHIFT_W = 0.5;     //what moved the outcome space (OUTCOMES: shift), at most this more
  void Weigh() {
    std::map<uint32_t, size_t> first;  //referent => the fact that brought it in
    for (size_t i = 0; i < facts.size(); i++) {
      if (!facts[i].Heard() || facts[i].generic) { continue; }
      ForRefs(facts[i].term, [&](uint32_t id) { if (id >= FIRST_THING && !first.contains(id)) { first[id] = i; } });
    }
    std::vector<int> uses(facts.size(), 0), brought(facts.size(), 0);
    for (auto [id, i] : first) {
      brought[i]++;
      if (id < ents.size()) { uses[i] += std::ranges::count_if(ents[id].faded, [&](uint32_t t) { return t != facts[i].term; }); }  //what it was used for counts once that's forgotten too
    }
    for (size_t j = 0; j < facts.size(); j++) {
      if (!facts[j].Heard() || facts[j].generic) { continue; }
      std::set<size_t> from;
      auto use = [&](uint32_t id) { if (auto it = first.find(id); it != first.end() && it->second < j) { from.insert(it->second); } };
      ForRefs(facts[j].term, [&](uint32_t id) { use(id); if (id < ents.size() && ents[id].in) { use(ents[id].in); } });  //the first pig: one of the three little pigs
      for (size_t i : from) { uses[i]++; }
    }
    for (size_t i = 0; i < facts.size(); i++) {
      Fact& f = facts[i];
      if (!f.Heard() || f.generic) { f.gist = 1; continue; }
      double g = 1 + EMOTION_W * Intensity(f);
      g *= 1 + SHIFT_W * std::min(1.0f, f.shift);  //it changed what could happen (OUTCOMES)
      g *= 1 + SETTING_W * std::min(4, uses[i]);
      if (std::ranges::any_of(causes, [&](const auto& c) { return c.first == f.term || IsIn(f.term, c.second); })) { g *= CAUSE_W; }
      double again = f.expected;
      for (const Reason& r : f.why) {  //it follows anyway (told, and a conclusion)
        if (r.own || r.against || r.premises.empty() || IsIn(f.term, r.premises)) { continue; }
        if (PremiseSure(r) >= MERGE_AT) { again = 1; }
      }
      g *= 1 - RECON_W * std::min(1.0, again);
      bool neg = false, near = false;
      uint32_t c = Told(f, neg, near), vc = VerbClause(c);
      uint32_t vn = vc ? NodeOf(Head(vc)) : 0;
      //if (vn && tree.Is(vn, CORE(saying)) && Arity(vc) >= 2 && IsClause(Arg(vc, Arity(vc)))) { g *= QUOTE_W; }  //the wolf said let me come in
      bool quoted = std::ranges::all_of(f.just, [&](const Just& j) { return j.source >= FIRST_THING && j.source < ents.size() && !ents[j.source].reference; });
      if ((vn && tree.Is(vn, CORE(saying))) || quoted) { g *= QUOTE_W; }  //the wolf said let me come in; the pig said no; and what they said
      bool used = std::ranges::any_of(facts, [&](const Fact& o) { return std::ranges::any_of(o.why, [&](const Reason& r) { return IsIn(f.term, r.premises); }); });
      if (Dealing(f)) { g *= DEALT_W; }  //John helped me: whom it has dealt with it remembers (FOLDING)
      bool goal = AimOf(c) != 0;
      bool exists = vn && tree.Is(vn, CORE(existing));  //there were three little pigs: a setting, used or not
      if (brought[i] > 0 && uses[i] == 0 && f.felt.empty() && f.surprise < SURPRISED_AT && !used && !goal && !exists) { g *= DETAIL_W; }
      f.gist = g;
    }
  }

  /******************** FORGETTING ***********************/
  /* What it was told fades unless it matters or is used. Each told fact is a memory: its recall halves every
     stability moments since it was last heard or used (now: a sentence heard, a step of thought, a moment let pass:
     Pass), Recall = 0.5^(elapsed / stability). Stability starts at HALF_LIFE times how important it is (Memorize:
     about an open goal of its own or the listener's 2x, about this mind or the listener 1.5x) and grows each time it's
     rehearsed (Rehearse: said again, given as a reason, recounted; praised for it, PRAISE_GAIN more), by more the longer
     it went unused (spaced rehearsal lasts: stability + stability * min(1, elapsed / stability)). Under FORGET_AT it's
     forgotten (Fade): the episode is gone (its fact, so what rested on it is retracted at the next review, and what
     it said of an individual: Unlearn), while what it taught the dictionary stays (kinds, slots, rules: knowledge
     consolidated); a referent no remembered fact
     mentions, not mentioned for as long, is forgotten too (hidden: no pronoun or description finds it). Conclusions
     aren't memories: they're drawn again from what's remembered. Tai::Pass lets time pass; Tai::Forgotten lists what
     went
     PROBLEM: what was said to a listener (toldThem), thoughts and the questions it asked don't fade yet
     PROBLEM: no reminding: a cue (the wolf, again) doesn't bring back a faded fact's referent */
  /******************** KEEPING ***********************/
  /* Not everything's kept as long. As it's thought people's memories go: what's felt or rewarding is bookmarked in the quiet after it, and what's bookmarked
     is what a rest moves to where it lasts:
       a quiet moment   nothing heard for QUIET moments: what was told since the last one is gone over, and what stands out most (Salience: felt, surprising,
                        moved things, had to do with those talking), REPLAYED at most, is marked. So of what's told without a pause little is
       nearby           what was told just before or after goes along, half as strongly each step away (CARRY): what the weather was when it happened
       a rest           REST moments of quiet, or the hours between talks (Rested): what's marked enough (KEEP_AT), and what was told of kinds,
                        is kept (Fact.kept). Its timer runs slower: KEPT_LIFE for what happened, KNOWN_LIFE for having been told of kinds
     What was told of kinds is in the dictionary besides, and stays there: a kind only goes once nothing's under it and no one's thought of
     it for far longer (TAI.h FORGETTING A WORD). Things go before what they're one of, and where they were (FOLDING): leaves first
       PROBLEM: what's gone over is only once; thinking back to something in a later quiet moment doesn't mark it again */
  static constexpr int QUIET = 5, REST = 60, REPLAYED = 4, CARRIED = 1;  //moments; events; steps away
  /* Measured on the 14 stories of Data/stories, 100, 200 and 400 moments after: how often one still remembered matters more (WHAT MATTERS) than
     one forgotten: 74%, 81%, 81% (64%, 82%, 77% without this). Going over 7, or carrying 2 away, kept too much of everything */
  static constexpr double CARRY = 0.5, MARK_AT = 0.6, KEEP_AT = 0.45, MARK_W = 1, KEPT_LIFE = 2.5, KNOWN_LIFE = 8, UNMARKED = 0.75;
  static constexpr double HOUR = 4, AWAY_MOST = 2000;  //moments an hour away counts for, and all of it at most
  int markedAt = 0;  //what was heard up to then has been gone over
  double Salience(const Fact& f) const { return Moved(f) + (Dealing(f) ? 1 : 0) + (f.odd ? 0.5 : 0) + (Pertinent(f.term) ? 0.25 : 0); }
  double Lasting(const Fact& f) const { return (1 + MARK_W * f.mark) * (!f.kept ? (f.at <= markedAt && !f.mark && !f.generic ? UNMARKED : 1) : f.generic ? KNOWN_LIFE : KEPT_LIFE); }
  int LastHeardAt() const { int at = 0; for (const Fact& f : facts) { if (f.Heard() && !f.generic) { at = std::max(at, f.at); } } return at; }
  void Settle(bool rest = false) {
    const int quiet = now - LastHeardAt();
    if (quiet < QUIET && !rest) { return; }
    Bookmark();
    if (quiet < REST && !rest) { return; }
    for (Fact& f : facts) { if (f.Heard() && !f.kept && (f.generic || f.mark >= KEEP_AT)) { f.kept = true; } }
  }
  void Bookmark() {
    std::vector<size_t> since1, top;
    for (size_t i = 0; i < facts.size(); i++) { if (facts[i].Heard() && !facts[i].generic && facts[i].at > markedAt) { since1.push_back(i); } }
    markedAt = now;
    if (since1.empty()) { return; }
    std::vector<double> how(since1.size());
    for (size_t k = 0; k < since1.size(); k++) { how[k] = Salience(facts[since1[k]]); if (how[k] >= MARK_AT) { top.push_back(k); } }
    std::ranges::stable_sort(top, [&](size_t a, size_t b) { return how[a] > how[b]; });
    if (top.size() > REPLAYED) { top.resize(REPLAYED); }
    for (size_t k : top) {
      for (int by = -CARRIED; by <= CARRIED; by++) {
        const int o = (int)k + by;
        if (o < 0 || o >= (int)since1.size() || facts[since1[o]].line != facts[since1[k]].line) { continue; }
        Fact& f = facts[since1[o]];
        f.mark = std::max(f.mark, (float)(std::min(1.0, how[k]) * std::pow(CARRY, std::abs(by))));
      }
    }
  }
  //Some hours away (seconds): a quiet moment, and with enough of them a rest; and time goes by
  void Rested(double secs) {
    const int n = (int)std::min(AWAY_MOST, secs / 3600 * HOUR);
    if (n >= 1) { Settle(n >= HOUR); Pass(n); }
  }
  static constexpr double HALF_LIFE = 30;    //moments for an ordinary fact's recall to halve
  static constexpr double FORGET_AT = 0.1;   //recall under which it's forgotten (about 3.3 half-lives unused)
  static constexpr double MASSED = 0.2;      //what a rehearsal right after the last adds (said three times in a row: 1.44x)
  Bank<std::string> forgotten;        //what went, as it was (TermStr), in order
  void Memorize(Fact& f) {
    f.at = now;
    double imp = 1;
    if (Pertinent(f.term)) { imp *= 2; }
    bool me = false;
    ForRefs(f.term, [&](uint32_t id) { if (id == SELF || id == listener || id == SPEAKER) { me = true; } });
    if (me) { imp *= 1.5; }
    f.stability = HALF_LIFE * imp;
  }
  void Rehearse(Fact& f) {
    if (f.stability <= 0) { Memorize(f); return; }
    double gap = now - f.at;
    f.stability += f.stability * std::clamp(gap / f.stability, MASSED, 1.0);  //spaced: more the longer it was unused; massed, a little
    f.at = now;
  }
  void Rehearse(uint32_t t) { for (Fact& f : facts) { if (f.term == t) { Rehearse(f); } } }
  //How well a told fact is remembered now, 0..1 (1 for conclusions: they aren't memories)
  double Recall(const Fact& f) const {
    if (!f.Heard() || f.stability <= 0) { return 1; }
    return std::pow(0.5, (now - f.at) / (f.stability * f.gist * Lasting(f)));
  }
  //Moments pass (a sentence heard, a step of thought, time let go by): memories fade, the faded are forgotten
  void Pass(int n = 1) { for (; n > PASS_STEP; n -= PASS_STEP) { now += PASS_STEP; Settle(); Fade(); } now += n; Settle(); Fade(); }
  static constexpr int PASS_STEP = 30;  //moments: a long time goes by a little at a time (what folds, then fades itself)
  /* What a forgotten fact taught about an individual goes with it (Tweety is a bird: Tweety's kind; the dog is big: its
     trait), unless something remembered says it too. What it taught about kinds stays (the dictionary) */
  void Unlearn(const Fact& gone) {
    bool neg = false;
    uint32_t c = Untensed(gone.term, neg);
    if (neg || !IsApp(c) || Arity(c) != 2 || HeadNode(c) != CORE(being)) { return; }
    uint32_t id = RefId(Arg(c, 1));
    if (id < FIRST_THING || id >= ents.size()) { return; }
    for (const Fact& f : facts) { if (&f != &gone && f.Heard() && f.term == gone.term) { return; } }
    uint32_t v = Arg(c, 2), k = NodeOf(KindWord(v));
    if (k && BranchNodeOf(v) != CORE(adjective) && ents[id].Kind() == k) { ents[id].SetKind(0); return; }  //Tweety is a bird
    ents[id].DropTraits([&](uint32_t tr) { return CanonTerm(tr) == CanonTerm(v); });  //the dog is big
  }
  //What who said of kinds (t, as told) taken back: their word goes, and with nothing left for it the dictionary has it as not known
  void Unsay(uint32_t t, uint32_t who) {
    bool neg = false;
    const uint32_t pos = Positive(t, neg);
    for (size_t i = 0; i < facts.size(); i++) {
      if (facts[i].term != pos) { continue; }
      std::erase_if(facts[i].just, [&](Just& j) { return j.source == who && j.against == neg && --j.times <= 0; });
      if (facts[i].just.empty()) {
        if (facts[i].taught && !facts[i].known && !facts[i].given && !IsRule(pos)) { Untold(pos); }
        facts.erase(facts.begin() + i);
      }
      break;
    }
    Review();
  }
  //The value or link a statement of kinds put in the dictionary, out of it
  void Untold(uint32_t pos) {
    if (!HeadIs(pos, "PRESENT") || Arity(pos) != 1) { return; }
    const Statement st = Parts(Arg(pos, 1));
    const uint32_t k = NodeOf(st.kind);
    if (!k) { return; }
    if (st.key && st.val) { std::erase_if(tree.nodes[k].slots, [&](const Slot& s) { return s.key == st.key && s.val == st.val; }); }
    const uint32_t y = StatedClass(st) ? StatedClass(st) : st.cls && !st.key ? NodeOf(st.cls) : 0;
    if (y) { std::erase_if(tree.nodes[k].also, [&](const Link& l) { return l.parent == y; }); }
  }
  static constexpr double MATTERS_MOST = 3;       //how many times MATTERS_AT adds to how long what happened to one lasts
  static constexpr double SIGHT_LIFE = HALF_LIFE;  //moments since anything was heard for which what's in sight stays whole
  void Fade() {
    Weigh();  //what each is worth keeping, as the timeline stands (FADING)
    std::vector<size_t> go;
    for (size_t i = 0; i < facts.size(); i++) { if (facts[i].Heard() && Recall(facts[i]) < FORGET_AT) { go.push_back(i); } }
    if (!go.empty()) {  //what was felt, or moved things, by those who matter lasts longer (WHAT MATTERS)
      const std::vector<Matter> ms = Matters();
      std::erase_if(go, [&](size_t i) {
        const Fact& f = facts[i];
        if (f.generic || f.stability <= 0) { return false; }
        double most = 0;
        for (const auto& [id, part] : PartIn(f)) { if (id < ms.size()) { most = std::max(most, part * (ms[id].is - TOLD_W)); } }
        const double longer = 1 + Moved(f) * std::clamp(most / MATTERS_AT, 0.0, MATTERS_MOST);
        return std::pow(0.5, (now - f.at) / (f.stability * f.gist * longer * Lasting(f))) >= FORGET_AT;
      });
    }
    if (!go.empty()) {  //where someone was met is which one they are: the last to go
      std::set<uint32_t> had;
      for (size_t k = go.size(); k-- > 0;) {
        const Fact& f = facts[go[k]];
        bool keep = false;
        if (f.sure.Believed() && !f.generic && now - f.at < NAME_LIFE) { ForRefs(f.term, [&](uint32_t id) { keep |= id >= FIRST_THING && id < ents.size() && ents[id].name && !ents[id].reference && HomeSaid(f.term, id) && had.insert(id).second; }); }
        if (keep) { go.erase(go.begin() + k); }
      }
    }
    if (!go.empty() && Awake()) {  //the scene being told of stays whole
      const std::vector<uint32_t> sight = InSight();
      std::erase_if(go, [&](size_t i) { bool in = false; ForRefs(facts[i].term, [&](uint32_t id) { in |= IsIn(id, sight); }); return in && Counts(facts[i]); });
    }
    for (size_t k = go.size(); k-- > 0;) {
      const Fact f = facts[go[k]];
      Kept(f);
      Unlearn(facts[go[k]]);
      facts.erase(facts.begin() + go[k]);
      if ((int)go[k] < since) { since--; }
    }
    if (!Folds(!go.empty()) && go.empty()) { return; }
    Review();  //what rested on it goes
  }
  //Was something heard lately?
  bool Awake() const {
    int at = 0;
    for (const Fact& f : facts) { if (f.Heard() && !f.generic) { at = std::max(at, f.at); } }
    return now - at < SIGHT_LIFE;
  }

  /******************** FOLDING ***********************/
  /* Someone or something nothing remembered tells of any more isn't deleted: it's folded into a group of its kind where it was, or of whoever was
     told to have it: the forest's trees, John's dogs (docs: individuals in the tree, 6). What was told of it is told of the group from then on (trees were in the forest,
     birds sang there, you met some people at the party), what it was like is counted (tall: 2 of the 3), and the group fades as anything does,
     only slower (FOLD_LIFE), more so the more it stands for. With nowhere it was, it's gone as before.
       names      no protection: someone nothing's remembered of is only a name for NAME_LIFE moments, then one of the people there
       dealings   whoever helped, hurt, taught or promised something to this mind or whoever it talks to is never folded; the details fade
       unfolding  the tall tree, said later, is one of the group taken out again (from): where they were is likely where it was
     Asked which one was old, it says it doesn't remember which; whether any was, how many there were (at least), it does
       a name     said again after it's gone from what it tells is still known when heard (Entity.names), as people know a face: it asks if it's
                  the same one (MetBefore: Did you meet Tom at the party?)
       repeating  a group nothing's remembered of any more goes on into its place's own place, if that has one: some houses were in the mountains */
  static constexpr double FOLD_LIFE = 8 * HALF_LIFE;
  static constexpr int NAME_LIFE = 300;
  static constexpr double DEALT_W = 10;  //what was between someone and this mind, or whoever it talks to, lasts so much longer
  //What goes with fact f: kept with who and what it's of, till they're folded
  void Kept(const Fact& f) {
    forgotten.push_back(TermStr(f.term));
    if (!Counts(f)) { return; }
    const bool deal = Dealing(f);
    ForRefs(f.term, [&](uint32_t id) {
      if (id < FIRST_THING || id >= ents.size()) { return; }
      ents[id].bond += deal && Animate(id);
      if (ents[id].name) { ents[id].quiet = std::max(ents[id].quiet, f.at); }
      if (f.sure.Believed() && !IsIn(f.term, ents[id].faded)) { ents[id].faded.push_back(f.term); }
    });
  }
  //Folds or lets go everything nothing remembered mentions; false if nothing changed. some: something was just forgotten
  bool Folds(bool some) {
    const auto told = [&]() {
      std::set<uint32_t> out;
      for (const Fact& f : facts) { if (f.Heard()) { ForRefs(f.term, [&](uint32_t id) { out.insert(id); if (id < ents.size()) { for (uint32_t m : ents[id].Members()) { out.insert(m); } } }); } }
      for (uint32_t id = FIRST_THING; id < ents.size(); id++) {  //where a group's place was itself, for when the group goes there
        if (ents[id].folded && !ents[id].hidden && out.contains(id)) { if (const uint32_t up = HomeSaid(HomeIn(ents[id].home), ents[id].home)) { out.insert(up); } }
      }
      return out;
    };
    const std::set<uint32_t> before = told();
    std::vector<uint32_t> go;
    for (uint32_t id = FIRST_THING; id < ents.size(); id++) {
      const Entity& e = ents[id];
      if (e.hidden) { continue; }
      if (before.contains(id)) { if (e.quiet) { ents[id].quiet = 0; } continue; }
      if (e.bond || (e.name && (e.reference || e.faded.empty())) || (e.faded.empty() && !some)) { continue; }  //one that mattered; a name only heard
      if (e.name && now - e.quiet < NAME_LIFE) { continue; }
      go.push_back(id);
    }
    if (go.empty()) { return false; }
    for (uint32_t id : go) { if (IsMet(id) && ents[id].folded) { Rehome(id); } }
    for (uint32_t id : go) { if (IsMet(id) && !ents[id].folded) { Fold(id); } }
    const std::set<uint32_t> after = told();  //the forest, by its trees
    for (uint32_t id : go) { if (!after.contains(id)) { if (IsMet(id) && !ents[id].in1) { Counted(id); } ents[id].hidden = true; } }
    return true;
  }
  //What t says id was in, at or on: at(@3, @5) of 3; 0 if nothing that's still known
  uint32_t HomeSaid(uint32_t t, uint32_t id) const {
    if (!IsApp(t)) { return 0; }
    if (IsApp(t, 2) && IsPreposition(NodeOf(Head(t))) && Mentions(Arg(t, 1), id) && !SaysWhen(MkApp(Head(t), {Arg(t, 2)}))) {
      if (const uint32_t h = RefId(Arg(t, 2)); h >= FIRST_THING && h < ents.size() && h != id && !ents[h].hidden && !OneAlive(h)) { return h; }
    }
    if (IsApp(t, 2) && NodeOf(Head(t)) == CORE(having) && RefId(Arg(t, 2)) == id) { const uint32_t h = RefId(Arg(t, 1)); return h >= FIRST_THING && h < ents.size() && !ents[h].hidden ? h : 0; }  //John's dogs
    if (IsApp(t, 2) && NodeOf(Head(t)) == CORE(being) && RefId(Arg(t, 1)) == id && IsApp(Arg(t, 2), 1) && IsPreposition(NodeOf(Head(Arg(t, 2))))) { return HomeSaid(MkApp(Head(Arg(t, 2)), {Arg(t, 1), Arg(Arg(t, 2), 1)}), id); }
    for (int i = 1; i <= Arity(t); i++) { if (const uint32_t h = HomeSaid(Arg(t, i), id)) { return h; } }
    return 0;
  }
  //What was told of where id was: being(@4, in(@9)), of the village; 0 if nothing
  uint32_t HomeIn(uint32_t id) const {
    if (id < FIRST_THING || id >= ents.size()) { return 0; }
    for (size_t i = ents[id].faded.size(); i-- > 0;) {
      bool neg = false;
      const uint32_t c = Untensed(ents[id].faded[i], neg);
      if (!neg && IsApp(c, 2) && NodeOf(Head(c)) == CORE(being) && RefId(Arg(c, 1)) == id && HomeSaid(c, id)) { return c; }
    }
    return 0;
  }
  //Where group g was, as it's told of: at(@4) of you met some people at the party; 0 if no preposition says
  uint32_t GroupAt(uint32_t g) const {
    if (const uint32_t at = PlaceNow(g)) { return at; }
    uint32_t out = 0;
    const std::function<void(uint32_t)> find = [&](uint32_t t) {
      if (out || !IsApp(t)) { return; }
      if (IsApp(t, 2) && IsPreposition(NodeOf(Head(t))) && Arg(t, 2) == Ref(ents[g].home) && Mentions(Arg(t, 1), g)) { out = MkApp(Head(t), {Arg(t, 2)}); return; }
      for (int i = 1; i <= Arity(t); i++) { find(Arg(t, i)); }
    };
    for (const Fact& f : facts) { if (f.Heard() && Mentions(f.term, g)) { find(f.term); } }
    return out;
  }
  //A group goes on into its place's own place: the village's houses were in the mountains, where the village was
  void Rehome(uint32_t g) {
    const uint32_t c = HomeIn(ents[g].home), up = c ? HomeSaid(c, ents[g].home) : 0;
    if (!up || up == g) { return; }
    const uint32_t t = MkApp(MkTag("PAST"), {Swap(c, Ref(ents[g].home), Ref(g))});
    ents[g].home = up;
    Refold(t, g, up);
  }
  void Fold(uint32_t id) {
    const Entity e = ents[id];
    uint32_t home = 0;
    for (size_t i = e.faded.size(); i-- > 0 && !home;) { home = HomeSaid(e.faded[i], id); }
    const uint32_t base = e.name && !e.Kind() ? W(CORE(person)) : e.name ? W(e.Kind()) : e.head ? Describe(e.head).base : 0;
    if (!home || !base || e.event || (e.in && !ents[e.in].hidden)) { return; }  //the first pig: of the three little pigs already
    uint32_t g = 0;
    for (uint32_t i = FIRST_THING; i < ents.size(); i++) { if (ents[i].folded && !ents[i].hidden && ents[i].home == home && (NodeOf(base) ? ents[i].Kind() == NodeOf(base) : Describe(ents[i].head).base == base)) { g = i; } }
    if (!g) {
      Entity& n = New();
      g = n.id;
      n.aside = false;
      n.home = home;
      n.SetKind(NodeOf(base));
    }
    ents[id].in1 = g;
    ents[g].folded += !e.plural ? 1 : e.count ? e.count : 2;
    if (e.name) { AddNew(ents[g].names, e.name); }
    const bool many = ents[g].folded > 1;
    ents[g].plural = many;
    ents[g].noun = ents[g].head = !many ? base : NodeOf(base) == CORE(person) ? W(CORE(people)) : MkApp(MkTag("PLURAL"), {base});
    ents[g].det = many ? W(CORE(some)) : W(CORE(a));
    std::vector<uint32_t> of = e.Traits(), ts = e.faded;
    for (uint32_t t : e.faded) {
      bool neg = false;
      const uint32_t c = Untensed(t, neg);
      if (IsApp(c, 2) && NodeOf(Head(c)) == CORE(being) && RefId(Arg(c, 1)) == id && BranchNodeOf(Arg(c, 2)) == CORE(adjective)) { AddNew(of, Arg(c, 2)); }
    }
    for (uint32_t q : of) { if (!IsApp(q)) { ents[g].were[q] += !e.plural ? 1 : e.count ? e.count : 2; } }
    for (uint32_t t : ts) { Refold(Swap(t, Ref(id), Ref(g)), g, home); }
  }
  //What was told of one of a group, told of the group: only what's of it, where it was and those talking
  void Refold(uint32_t t, uint32_t g, uint32_t home) {
    bool ours = Mentions(t, home), neg = false;
    ForRefs(t, [&](uint32_t id) { ours &= id == g || id == home || IsUs(id); });
    if (!ours || !Tense(t) || HeadIs(t, "QUESTION")) { return; }
    for (Fact& f : facts) { if (f.term == t) { Rehearse(f); return; } }
    if (Untensed(t, neg); neg) { return; }
    int at = clock, l = line;
    for (const Fact& f : facts) { if (Mentions(f.term, home) && f.Heard()) { at = f.when; l = f.line; break; } }
    Fact n;
    n.term = t;
    n.just.push_back({SPEAKER});
    n.line = l;
    n.when = at;
    n.at = now;
    n.stability = FOLD_LIFE;
    facts.push_back(n);
  }
  //Tom, just met: one called so was in a group that's still remembered. Asked: was Tom in the garden?
  void MetBefore(uint32_t id) {
    if (asking || imagining || asThem || ents[speaker].reference) { return; }
    for (uint32_t g = FIRST_THING; g < id; g++) {
      if (!ents[g].folded || ents[g].hidden || !IsIn(ents[id].name, ents[g].names)) { continue; }
      for (const Fact& f : facts) {
        if (!f.generic && f.Heard() && f.sure.Believed() && Mentions(f.term, g) && HomeSaid(f.term, g)) { AddNew(wanted, Swap(f.term, Ref(g), Ref(id))); return; }
      }
    }
  }
  //Who was in the garden?, answered by the people it no longer tells apart: it doesn't remember who. 0 if that isn't what r is
  uint32_t WhoGone(uint32_t t, uint32_t r) {
    if (!r || !Has(t, W(CORE(who)))) { return 0; }
    for (uint32_t g = FIRST_THING; g < ents.size(); g++) {
      if (!ents[g].folded || ents[g].hidden) { continue; }
      std::vector<bool> said(ents.size(), true);
      if (Speakable(Ref(g), said) == r) { return Present(MkApp(W(CORE(not_)), {MkApp(W(CORE(remembering)), {W(CORE(me)), t})})); }
    }
    return 0;
  }
  //The group the tall tree would be one of: of its kind, none of which is known to be otherwise; 0 if none
  uint32_t FoldOf(const Desc& d, uint32_t owner) const {
    if (!d.base || std::ranges::any_of(d.traits, [](uint32_t t) { return IsApp(t); })) { return 0; }
    uint32_t g = 0;
    for (uint32_t i = FIRST_THING; i < ents.size(); i++) {
      const Entity& e = ents[i];
      if (e.folded < 2 || e.hidden || (owner && e.home != owner) || !(d.kind && e.Kind() ? tree.Is(e.Kind(), d.kind) : Describe(e.head).base == d.base)) { continue; }
      if (std::ranges::all_of(d.traits, [&](uint32_t t) { return e.were.contains(t); }) || !g) { g = i; }  //one that had such before one it isn't known of
    }
    return g;
  }
  void InferUnfolded() {
    for (uint32_t id = FIRST_THING; id < ents.size(); id++) {
      const uint32_t g = ents[id].hidden ? 0 : ents[id].from;
      if (!g || g >= ents.size()) { continue; }
      std::vector<uint32_t> ts;
      for (const Fact& f : facts) { if (f.Heard() && f.sure.Believed() && Mentions(f.term, g) && NodeOf(Head(Untensed(f.term))) == CORE(being) && HomeSaid(f.term, g)) { ts.push_back(f.term); } }
      for (uint32_t t : ts) {
        Reason r;
        r.premises = {t};
        Derive(Swap(t, Ref(g), Ref(id)), r, false);
      }
    }
  }
  /* What's asked of ones gone into a group: which tree was old? (it doesn't remember which), was a tree old? is there an old tree there? (one
     was), how many trees were there? (at least so many). 0 if no group says */
  uint32_t FoldedQ(uint32_t t) {
    const uint32_t in = HeadIs(t, "QUESTION") && Arity(t) == 1 ? Arg(t, 1) : 0;
    if (!in || std::ranges::none_of(ents, [](const Entity& e) { return e.folded && !e.hidden; })) { return 0; }
    asking = true;
    const uint32_t c = Untensed(Resolve(in));
    asking = false;
    uint32_t x = 0;  //which(tree), a(tree), a(old(tree))
    const std::function<void(uint32_t)> find = [&](uint32_t s) { if (x || !IsApp(s)) { return; } if (IsApp(s, 1) && (HasWh(Head(s)) || SomeNoun(s))) { x = s; return; } for (int i = 1; i <= Arity(s); i++) { find(Arg(s, i)); } };
    find(c);
    if (!x) { return 0; }
    const bool wh = HasWh(Head(x));
    const Desc d = Describe(Named1(wh ? Arg(x, 1) : x));
    std::vector<uint32_t> qs = d.traits;
    if (IsApp(c, 2) && NodeOf(Head(c)) == CORE(being) && Arg(c, 1) == x && BranchNodeOf(Arg(c, 2)) == CORE(adjective)) { qs.push_back(Arg(c, 2)); }
    std::set<uint32_t> at;  //in the forest
    ForRefs(c, [&](uint32_t id) { at.insert(id); });
    int n = 0;
    for (uint32_t i = FIRST_THING; i < ents.size(); i++) {
      const Entity& e = ents[i];
      if (!e.folded || e.hidden || (!at.empty() && !at.contains(e.home)) || !(d.kind && e.Kind() ? tree.Is(e.Kind(), d.kind == CORE(people) ? CORE(person) : d.kind) : Describe(e.head).base == d.base)) { continue; }
      int k = e.folded;
      for (uint32_t q : qs) { const auto it = e.were.find(q); k = std::min(k, it == e.were.end() ? 0 : it->second); }
      n += k;
    }
    if (!n) { return 0; }
    if (NodeOf(Head(x)) == CORE(how_many)) {
      std::ostringstream o;
      o << n << ".." << 1.5 * n << ".." << 3 * n;  //at least so many (the dictionary's at least)
      const uint32_t noun = HeadIs(Arg(x, 1), "PLURAL") && n == 1 ? Arg(Arg(x, 1), 1) : Arg(x, 1);
      return MkApp(MkTag(o.str()), {noun});
    }
    if (wh) { return Present(MkApp(W(CORE(not_)), {MkApp(W(CORE(remembering)), {W(CORE(me)), t})})); }
    return SayYes(Said1(in));
  }

  /******************** RECOUNT ***********************/
  //Is e the only referent its bare noun could mean? Then "the dog" is enough
  bool Unique(const Entity& e) const {
    for (int i = FIRST_THING; i < ents.size(); i++) {
      const Entity& o = ents[i];
      if (o.id == e.id || o.plural != e.plural || o.name || !o.Members().empty() || o.pron || o.as) { continue; }  //o.as: the same one (a story told again)
      if (Describe(o.head).base == Describe(e.head).base || (o.Kind() && e.Kind() && (tree.Is(o.Kind(), e.Kind()) || tree.Is(e.Kind(), o.Kind())))) { return false; }
    }
    return true;
  }

  //The words for a referent, from this mind's side: the speaker is you, this mind is I. said: referents mentioned so far
  uint32_t Words(uint32_t id, std::vector<bool>& said) {
    spoken.push_back(id);
    const Entity& e = ents[id];
    bool first = !said[id];
    said[id] = true;
    //if (id == SPEAKER) { return W(CORE(you)); }
    if (id == SPEAKER || (id == listener && id != SELF)) { return W(CORE(you)); }  //whoever it's talking to ([Mary] ...)
    if (id == SELF) { return W(CORE(me)); }
    //if (e.name) { return e.name; }
    if (e.name && id != unnamed) { return e.title ? MkApp(e.title, {e.name}) : e.name; }  //Mr Smith, as they're called
    if (e.pron && IsIn(SELF, e.Members())) { return W(CORE(us)); }  //we, in thought
    if (e.pron && e.Members().empty()) {
      uint32_t s = tree.nodes[e.pron].name;
      return SenseWord(s);
    }
    if (!e.Members().empty()) {
      std::vector<uint32_t> a;
      for (uint32_t m : e.Members()) { a.push_back(Words(m, said)); }
      return MkApp(W(CORE(and_)), a);
    }
    bool unique = Unique(e);
    uint32_t noun = first ? e.noun : unique ? e.head : Described(e);  //later traits are facts, said as such
    bool phrase = std::ranges::any_of(e.Traits(), [](uint32_t tr) { return IsApp(tr); });
    const bool called = e.event && e.ord && phrase;  //the fight between John and Tom, as it was first called
    if (((!first && !unique) || e.event) && e.ord && !called) { noun = OrdinalNoun(e); }  //the third pig; the first fight
    if (!first && !unique && !e.ord && phrase) { noun = e.head; }  //the house of bricks: the phrase tells it apart
    uint32_t np;
    const uint32_t own = e.det && (first || (unique && e.Owner() != SPEAKER && e.Owner() != SELF)) ? 0 : e.Owner();  //Mary has a cat; then Mary's cat, if there's another
    if (own && e.det && !first) { noun = e.head; }
    if (own == SPEAKER) { np = MkApp(W(CORE(your)), {noun}); }
    else if (own == SELF) { np = MkApp(W(CORE(my)), {noun}); }
    else if (own && IsIn(own, spoken)) {  //the pig saved its brothers (PROBLEM: no gender: their)
      const Entity& o = ents[own];
      //np = MkApp(Word(o.plural || IsPerson(o) || IsAnimal(o) ? "their" : "its", "determiner"), {noun});
      char sx = o.plural ? 0 : Sex(o);
      np = MkApp(Word(sx == 'm' ? "his" : sx == 'f' ? "her" : o.plural || IsPerson(o) || IsAnimal(o) ? "their" : "its", "determiner"), {noun});
    }
    else if (own) { np = MkApp(MkTag("POSSESSIVE"), {Words(own, said), noun}); }
    else if (first) { np = e.det ? MkApp(e.det, {noun}) : noun; }
    else { np = MkApp(W(CORE(the)), {noun}); }
    if (first || called || (!unique && !e.ord)) {  //a house of straw; later the house of straw, if that tells it apart
      for (uint32_t tr : e.Traits()) { if (IsApp(tr)) { np = MkApp(Head(tr), {np, Speakable(Arg(tr, 1), said)}); } }
    }
    return np;
  }
  //3rd(pig), with the group's count: the two pigs
  uint32_t OrdinalNoun(const Entity& e) const {
    uint32_t h = e.head;
    return HeadIs(h, "PLURAL") ? MkApp(Head(h), {MkApp(OrdinalWord(e.ord), {Arg(h, 1)})}) : MkApp(OrdinalWord(e.ord), {h});
  }

  //Do these traits pick e out from the others of its kind?
  bool TellsApart(const Entity& e, const std::vector<uint32_t>& traits) const {
    for (int i = FIRST_THING; i < ents.size(); i++) {
      const Entity& o = ents[i];
      if (o.id == e.id || o.plural != e.plural || o.name || !o.Members().empty() || o.pron || o.as || o.hidden || Describe(o.head).base != Describe(e.head).base) { continue; }
      if (std::ranges::all_of(traits, [&](uint32_t t) { return IsIn(t, o.Traits()); })) { return false; }
    }
    return true;
  }
  //Its head noun with every trait known of it: big(dog)
  uint32_t Described(const Entity& e) const {
    if (e.noun && e.Traits() == Describe(e.noun).traits && Describe(e.noun).base == Describe(e.head).base) { return e.noun; }
    if (e.noun && Describe(e.noun).base == Describe(e.head).base && TellsApart(e, Describe(e.noun).traits)) { return e.noun; }  //the little bear, as first called: not the little sad bear
    uint32_t t = e.head;
    for (int i = e.Traits().size() - 1; i >= 0; i--) {
      if (IsApp(e.Traits()[i])) { continue; }  //of(straw): said after the determiner (Words)
      if (NodeOf(e.Traits()[i]) && tree.Is(NodeOf(e.Traits()[i]), CORE(mood))) { continue; }  //sad: how it felt, not which it is
      if (HeadIs(t, "PLURAL")) { t = MkApp(Head(t), {MkApp(e.Traits()[i], {Arg(t, 1)})}); }
      else { t = MkApp(e.Traits()[i], {t}); }
    }
    return t;
  }

  //A fact with its referents put back into words
  uint32_t Speakable(uint32_t t, std::vector<bool>& said) {
    if (speaking == 0) { spoken.clear(); }  //a new sentence: no one named in it yet
    speaking++;
    uint32_t r = SpeakableIn(t, said);
    speaking--;
    return r;
  }
  Bank<uint32_t> spoken;  //referents named so far in the sentence being said (its brothers)
  int speaking = 0;
  uint32_t unnamed = 0;  //whoever's name is just what's being said: by what they are
  uint32_t SpeakableIn(uint32_t t, std::vector<bool>& said) {
    if (IsRule(t) && !Ground(t)) { t = RuleSaid(t); }  //a bird flies if it has wings
    if (uint32_t id = RefId(t)) { return Words(id, said); }
    Term x = T(t);
    if (x.k != TK::App) { return t; }
    struct Back { uint32_t& b; uint32_t was; ~Back() { b = was; } } back{unnamed, unnamed};
    if (const uint32_t id = x.args.size() == 4 && (NodeOf(x.args[0]) == CORE(calling) || NodeOf(x.args[0]) == CORE(naming)) ? RefId(x.args[3]) : 0; id && ents[id].name == x.args[2]) { unnamed = id; }  //the dog is called Rex, not Rex is
    std::vector<uint32_t> a;
    for (int i = 1; i < x.args.size(); i++) {
      const uint32_t y = x.args[i];
      if (i > 1 && RefId(x.args[1]) && IsApp(y) && IsVerb(x.args[0]) && IsVerb(Head(y)) && Arity(y) && Arg(y, 1) == x.args[1]) {  //a lion wanted to eat: the same one, said once
        std::vector<uint32_t> in{a[0]};
        for (int k = 2; k <= Arity(y); k++) { in.push_back(Speakable(Arg(y, k), said)); }
        a.push_back(MkApp(Speakable(Head(y), said), in));
        continue;
      }
      a.push_back(Speakable(y, said));
    }
    return MkApp(Speakable(x.args[0], said), a);
  }

  //What was understood, as text: each fact once, in the order learned. exact: every sentence reads back
  //only: a story's line (and its retellings), else what was told this session (LIFE)
  std::string Recount(bool* exact = nullptr, int only = -1) {
    std::vector<bool> said(ents.size());
    std::string out;
    bool all = true;
    std::vector<size_t> order;
    for (size_t fi = 0; fi < facts.size(); fi++) { order.push_back(fi); }
    if (only >= 0) { std::ranges::stable_sort(order, [&](size_t a, size_t b) { return facts[a].when < facts[b].when; }); }  //a story: in its order (a detail told again goes after what it followed)
    for (size_t fi : order) {  //believed facts as true, doubted as false, the undecided not at all (hedged: as said)
      const Fact& f = facts[fi];
      if (only < 0 && (int)fi < since) { continue; }  //before this session: remembered, asked about, not recounted
      if (only >= 0 && f.line != only) { continue; }
      if (!f.sure.Believed() && !f.sure.Doubted() && !(f.hedge > 0 && f.Heard() && !f.generic)) { continue; }
      if (!f.Heard() && f.proof <= 0) { continue; }  //a conclusion (Tweety flies): thought, not told (a proof is: some dogs are tools)
      if (std::ranges::all_of(f.just, [&](const Just& j) { return ents[j.source].reference; }) && f.Heard()) { continue; }  //looked up, not told
      if (f.implied) { continue; }  //said with a description (the former teacher): it says it
      Speaker sp;
      bool ok;
      uint32_t now = f.hedge > 0 && !f.sure.Believed() && !f.sure.Doubted() ? Hedged(f.term, f.hedge) : AsNow(f);
      std::vector<bool> keep = said;
      bool echo = now == (f.sure.Believed() ? f.term : Denied(f.term)) && TheirOwn(f.term);  //as they told it: an echo (LISTENER)
      for (uint32_t o : f.sure.Believed() ? f.onlys : std::vector<uint32_t>{}) { if (RefId(o)) { now = Swap(now, o, MkApp(W(CORE(only)), {o})); } }  //only the dog ran (ONLY)
      for (uint32_t o : f.sure.Believed() ? f.onlys : std::vector<uint32_t>{}) { if (!RefId(o)) { now = MkApp(W(CORE(only)), {now}); } }  //the dog only ran
      //std::string sen = sp.Say(Speakable(now, said), ok);
      //std::string sen = sp.Say(Speakable(now, said), ok, f.said);  //with the attitude it was told with: fortunately, ... (ATTITUDE)
      std::vector<bool> before = said;
      std::string sen = sp.Say(Speakable(now, said), ok, f.said);  //with the attitude it was told with: fortunately, ... (ATTITUDE)
      if (Flavor as = AsSaid(f); now == (f.sure.Believed() ? f.term : Denied(f.term)) && f.onlys.empty() && !as.Neutral()) {  //to Mary John gave a book: as it was put
        bool ok2;
        std::vector<bool> again = before;
        std::string s2 = sp.Say(Speakable(now, again), ok2, as);
        if (ok2) { sen = s2; said = again; }
      }
      if (out.find(sen) != std::string::npos) { continue; }  //birds fly, almost all birds fly: said once
      if (!Worth("recounted " + sen, echo ? ECHO_WORTH : 1)) { said = keep; continue; }
      usedNow.push_back(f.term);
      Rehearse(f.term);
      out += Sep(out) + sen;
      all &= ok;
    }
    if (exact) { *exact = all; }
    return out;
  }

  /* How fact f was put, worked out from the words it was told in (Speaker::Extract: the marks that make it say just
     them), with its attitude: what a recount says it with. Its attitude alone when the words were said plainly, or
     it had one (sarcasm reads against its literal words), or the words weren't kept (another conversation's)
     //PROBLEM: the marks are found on what was read and put on the fact said from this mind's side (I => you): a
     //wording whose shape changes with it (a pronoun's case) may not read back, and the attitude alone is said
     //(done: found on what was read in normal form, CanonTerm, the fact's own: it isn't big is recounted so) */
  Flavor AsSaid(const Fact& f) const {
    if (f.words.empty() || !f.heardAs || !f.said.Neutral() || std::getenv("TAI_NOASSAID")) { return f.said; }  //FOR TESTING: TAI_NOASSAID
    //uint32_t ht = Learned(f.heardAs, false);
    uint32_t ht = CanonTerm(Learned(f.heardAs, false));  //in the fact's form: its marks' paths are the fact's (not moved: it isn't big)
    Speaker sp;
    bool ok;
    if (SpokenWords(sp.Say(ht, ok)) == SpokenWords(f.words)) { return f.said; }  //said plainly
    Flavor fl = sp.Extract(f.words, ht);
    return fl;
  }
  //The sentence fact term r was told in, and what was read from it (Tai::Understand: one fact from one sentence)
  void Worded(uint32_t r, const std::string& words, uint32_t heard) {
    for (Fact& f : facts) { if (f.term == r) { f.words = words; f.heardAs = heard; } }
  }

  /* A decided fact as it's true now: believed as said, doubted denied, and a generic one as the dictionary now
     estimates it: birds fly => almost all birds fly (a penguin doesn't); no penguin flies => few penguins fly (Pingu does) */
  static uint32_t AsNow(const Fact& f) {
    uint32_t said = f.sure.Believed() ? f.term : Denied(f.term);
    if (!f.generic || !HeadIs(f.term, "PRESENT") || Arity(f.term) != 1) { return said; }
    uint32_t c = Arg(f.term, 1);
    Statement st = Parts(c);
    Share sh, meant = f.sure.Believed() ? st.share : Share{0, 0};  //denied: none (World::Teach)
    if (!st.key || !st.val || !NodeOf(st.kind) || !KindFirst(c, st.kind) || !EstimateOf(NodeOf(st.kind), st.key, st.val, sh)) { return said; }
    return sh == meant || sh.None() ? said : SharedDoes(c, st.kind, sh);
  }

  /******************** DEBUG ***********************/
  std::string EntityStr(const Entity& e) const {
    std::string s = "@" + std::to_string(e.id) + " ";
    if (e.id == SELF) { return s + "self"; }
    if (e.id == SPEAKER) { return s + "speaker"; }
    if (e.name) { s += TermStr(e.name); }
    else if (e.pron) { s += tree.Name(e.pron); }
    else if (!e.Members().empty()) {
      s += "group(";
      for (int i = 0; i < e.Members().size(); i++) { s += (i ? ", @" : "@") + std::to_string(e.Members()[i]); }
      s += ")";
    } else { s += TermStr(e.head); }
    if (e.Kind() && (e.name || tree.Name(e.Kind()) != TermStr(Describe(e.head).base))) { s += " (" + tree.Name(e.Kind()) + ")"; }
    for (uint32_t t : e.Traits()) { s += " " + TermStr(t); }
    if (e.Owner()) { s += " of @" + std::to_string(e.Owner()); }
    if (e.seen > 1) { s += " x" + std::to_string(e.seen); }
    return s;
  }

  //Referents (beyond the two talking) and facts, one per line
  std::string Str() const {
    std::string out;
    for (int i = FIRST_THING; i < ents.size(); i++) { out += EntityStr(ents[i]) + "\n"; }
    for (const Fact& f : facts) {  //PAST(running(@3)) 0.38..0.62 [@2+ @4-] conflict 0.36 ask
      out += TermStr(f.term) + (f.generic ? " (generic)" : "") + " " + f.sure.Str() + " [";
      for (int i = 0; i < f.just.size(); i++) {
        const Just& j = f.just[i];
        out += (i ? " @" : "@") + std::to_string(j.source) + (j.against ? "-" : "+") + (j.times > 1 ? "x" + std::to_string(j.times) : "");
      }
      out += "]";
      if (f.conflict > 0) { char b[32]; std::snprintf(b, sizeof b, " conflict %.2f", f.conflict); out += b; }
      if (f.proof > 0) { char b[32]; std::snprintf(b, sizeof b, " proof %.2f", f.proof); out += b; }
      for (const Reason& r : f.why) {  //<= PRESENT(being(@3, a(bird))) by PRESENT(flying(PLURAL(bird)))
        out += " <=";
        for (uint32_t p : r.premises) { out += " " + TermStr(p); }
        if (r.rule) { out += " by " + TermStr(r.rule); }
      }
      if (f.line) { out += " {" + lines[f.line].name + "}"; }  //on a story's timeline
      else if (!f.generic && f.thi < INFINITY && f.tlo == -INFINITY) { out += " (before now)"; }
      else if (!f.generic && f.tlo > -INFINITY && f.thi == INFINITY) { out += " (after now)"; }
      out += (f.ask ? " ask" : "") + std::string("\n");
    }
    for (int i = FIRST_THING; i < ents.size(); i++) {  //sources whose trust changed
      if (!(ents[i].trust == TRUST_PERSON) && !ents[i].hidden) { out += "@" + std::to_string(i) + " trust " + ents[i].trust.Str() + "\n"; }
    }
    return out;
  }
};

inline World world;  //what this mind holds about the world it has been told of
//Something in particular, as a concept (Tree.h ONES)
inline uint32_t Entity::Owner() const { for (const Slot& s : node.slots) { if (s.key == CORE(having)) { return World::RefId(s.val); } } return 0; }
inline void Entity::SetOwner(uint32_t o) {
  std::erase_if(node.slots, [](const Slot& s) { return s.key == CORE(having); });
  if (o) { node.slots.push_back({.key = CORE(having), .val = World::Ref(o)}); }
}
inline const Node& OneAt(uint32_t id) { if (id >= EVENTS) { return std::as_const(world).events[id - EVENTS].node; } return std::as_const(world).ents[id].node; }
inline Node& OneToChange(uint32_t id) { if (id >= EVENTS) { return world.events[id - EVENTS].node; } return world.ents[id].node; }
