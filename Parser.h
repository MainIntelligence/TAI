#pragma once
#include <ranges>
#include <cmath>
#include <cstdlib>
#include <iostream>
#include "Context.h"
#include "Flavor.h"
#include "Interrupt.h"
#include "Lexicon.h"
#include "Token.h"

/******************** CHART PARSER ***********************/
/* CKY chart over token spans: chart[i][j] holds what tokens i..j-1 can mean.
   Neighbouring spans combine by function application (X/Y Y => X, Y X\Y => X) and coordination (X and X => X).
   Scores follow ThoughtAxioms.txt:
     Expectation: each word sense adds log(weight), so common senses win
     Proximal relation: modifiers and coordination cost DIST_W per token between the two heads, so they attach nearby
     Context: a homograph sense gains CTX_W * how much the conversation supports it (Context.h), so after
       "we played baseball", "the bat flew" is the baseball bat. Only between senses of the same branch (two nouns):
       when senses differ in part of speech (her: pronoun or determiner), the grammar decides
     Fit: each noun argument outside what its head concept expects costs MISFIT_PEN (fly expects [animal]: the bat flew).
       Context outweighs it: expectations only decide when the context says nothing
   Each cell keeps the best item per (category, head sense), so homographs survive until something judges them:
   "the bat" keeps both bats until "flew" picks the animal. */
struct Item {
  uint32_t cat = 0, term = 0;
  float score = 0;
  int head = 0;  //token index of the head word
  bool gap = false;  //it skipped an object to leave a gap (see _ run): filled from the front, not by what follows
  float dist = 0;    //of score, what was paid for distance (DIST_W): finding sentence ends leaves it out (SEGMENTING)
};

struct Result {
  std::vector<uint32_t> pieces;  //one term for a full parse, several when only fragments parse
  uint32_t cat = 0;
  float score = 0;
  bool Full() const { return pieces.size() == 1; }
};

constexpr float DIST_W = 0.5f;    //per token between the heads of two combined spans
constexpr float BARE_NP = 1.0f;   //noun used as a full thing without a determiner (dogs, water)
constexpr float CMD_PEN = 0.5f;   //subjectless sentence read as a command
constexpr float FRAG_PEN = 3.0f;  //whole input is a phrase but not a sentence (a big dog)
constexpr float COMPOSE_PEN = 0.5f;  //a sentence composed with a verb missing its object (could a woodchuck chuck _)
constexpr float STRAND_PEN = 0.5f;   //a preposition missing its object (who did you talk to _)
constexpr float REDUCED_PEN = 1.0f;  //a relative clause without its relative word (the apple you ate)
constexpr float PIED_PEN = 0.2f;     //a clause missing a modifier, for a fronted preposition phrase (to whom did you talk)
constexpr float PIED_SUBJ_PEN = 0.8f;  //the same gap on a whole finite verb phrase (I + will talk _): more than the deepest
                                       //verb (I will + talk _, with COMPOSE_PEN), so the gap sits where the phrase would
constexpr float FRONT_PEN = 0.35f;   //a preposition phrase moved before its clause (to him I talked): with PIED_PEN more than one step of DIST_W, so if I stood behind the plate, would ... is where I stood
constexpr float SKIP_PEN = 0.5f;     //a verb skipping its object to leave a gap (did you see _ run)
constexpr float GERUND_PEN = 0.2f;   //an -ing verb used as a thing (her singing): a verb reading wins a tie (I heard her singing)
constexpr float TOPIC_PEN = 1.5f;    //a noun phrase moved before its statement (that book I read): less than a lone
                                     //noun phrase (REDUCED_PEN + FRAG_PEN), so a whole input reads as a statement
constexpr float TOPIC_GUESS_PEN = 2.0f;  //on top of it, a word not known, that may only have its capital from starting the sentence (Blick things hurt)
constexpr float CROSS_PEN = 0.5f;    //on top of COMPOSE_PEN: a subject gap inside a sentence (say _ ate it)
constexpr float GAP_PEN = 2.0f;   //per missing argument filled with the placeholder _ (I loves => love(I, _))
constexpr float ALONE_PEN = 6.0f; //on top of it: the, a, my, every with no noun after it. Those that may (some, his) are pronouns too
constexpr float PASS_PEN = 0.5f;   //a participle read as passive (baked _: Spss\NP)
constexpr float AGREE_PEN = 3.0f;   //a subject and present verb that don't agree (some number prove that, the dogs runs): rare, though understood (Parser::Agrees)
constexpr float VOC_COMMA_W = 3.5f;  //a pause between whoever's addressed and what's said to them: the usual cue (did you eat, John?), above COMMA_W
constexpr float VOC_PEN = 3.0f;     //a name or sir / madam said to whoever's addressed, before or after a whole utterance (John, sit down; yes sir): Parser::Close
constexpr float DISLOC_PEN = 2.5f;  //a noun phrase before a whole sentence that takes it up (the dog it ran): Parser::Close. Rare without a pause: the first pig he blew ... is two
constexpr float COMMA_W = 2.0f;     //a comma (a short pause) where a dislocated noun phrase ends: the dog, it ran
constexpr float NOW_THEN_PEN = 1.5f;  //a present verb with a word for a time gone by (I read it yesterday: the past, though read may be either)
constexpr float WH_AGREE_PEN = 0.5f;  //a question word as subject with a plural present (who run?): only picks the tense (who hit: past)
constexpr float UNLIKE_PEN = 3.0f;  //and joining a gerund with a thing (needs preparing and the steak): unlike things rarely join
constexpr float FAR_IF = 3.0f;    //the most a clause that goes with a sentence (if ...) pays for how far off it starts: a long condition is no odder
constexpr float OF_ONE_PEN = 3.0f;  //something said to be of someone (is an ancestor of Sue?: [an ancestor] is [of Sue])
constexpr float TWICE_PEN = 3.0f;   //one thing twice in a list (Tom and Tom is ...: the next clause), or a preposition in front of a clause that has it (to Tom Tom is married to Ann)
constexpr float LIST_PEN = 4.0f;    //a list with no pause between its things (a dog a cat and a man): said so rarely
constexpr float OTHERS_OWN_PEN = 1.5f;  //an adjective on all of a list when a later one has its own: big dogs and small cats
constexpr float EXAMPLED_PEN = 2.0f;   //what and joins after an example is another example
constexpr float PAIR_COMMA_PEN = 3.0f;  //a pause between two qualities joined: big, and cold
constexpr float COMPOUND_COMMA_PEN = 4.0f;  //a pause inside a noun made of two: big dogs, small cats isn't dog small cats
constexpr float LIST_COMMA_W = 2.0f;  //a pause in one: John, Mary and Anne ran, not Mary and Anne ran said to John
constexpr float CONTROL_SKIP_PEN = 0.7f;  //on top of SKIP_PEN, before a to-verb: what did the lion want to eat asks what's eaten, not what eats
constexpr float OWN_WITH_PEN = 1.5f;  //with and a thing of someone's own, on a noun: caught the mouse with his paw says how, not which mouse
constexpr float TIME_PEN = 0.3f;    //a time said before its statement, with no preposition (one morning they ran)
constexpr float NAMED_PEN = 0.1f;   //a girl called Mary: a name given with the noun
constexpr float OPEN_PEN = 1.0f;    //a sentence opened by and, but or so, said on from the last
constexpr float PRON_MOD_PEN = 2.0f;  //a preposition phrase on a pronoun (him to her palace)
constexpr float NAME_MOD_PEN = 1.0f;  //on a name (Gerda to the palace)
constexpr float NAMED_TWO_PEN = 3.0f;  //called two names, one with its own noun (called Kay and a girl called Gerda): a boy and a girl
constexpr float NAME_REL_PEN = 1.0f;  //a relative clause with that on a name (told Mary that ...: the clause is told): Parser::NameRel
constexpr float ATTR_PEN = 1.0f;   //a doing's form before what does it, or has it done to it (a broken leg, the sleeping dog): an adjective of the same word first
constexpr float ATTR_DONE_PEN = 1.0f;  //on top of it, what it did (the fallen tree): fewer verbs are said so
constexpr float RPASS_PEN = 1.5f;  //it after a noun, the relative and be left out (a block baked by the sun): rarer than is a tool used
constexpr float SENT_PEN = 1.0f;   //per sentence, finding where sentences end (Parser::FirstSentence)
constexpr int SEG_WINDOW = 24;
constexpr int SEG_MARGIN = 4;  //a plan ending within this many tokens of a cut-off window's edge isn't trusted: the window grows
constexpr float SEG_DIST = 1.0f;
constexpr float PAST_PAUSE_W = 2.5f;  //going on past a pause: rarer than ending where there was none (they did not know where he was | a crow helped her)
constexpr float PAUSE_W = 1.5f;    //a sentence ending at a pause (a written . or !), or paid for each pause inside one: a cue, never a rule
constexpr float FLAT_PEN = 1.5f;   //a question that ends with no rise, where pauses and rises are heard at all
constexpr float RISE_W = 1.0f;     //a sentence ending where the voice rose (a written ?): a hint, never needed   //how much of the distance paid finding sentence ends leaves out (Item::dist)     //tokens read ahead to place the first sentence's end
constexpr float MISFIT_PEN = 1.0f;
constexpr float GERUND_MOD_PEN = 4.0f;  //without batting an eye, on a thing (the bat without batting): it says how something's done, however far back (DIST_W)
constexpr float SAME_PEN = 4.5f;  //one word said twice for one thing in a clause, when it has another meaning to be. > Context.h CTX_W: what's being talked about is one of the two
constexpr float WITH_LIFT = TypeTree::TELLING, WITH_W = 0.4f;  //a phrase with what a verb is often done with, in, to, on that verb: hit him with a stick, by how many times as often as others are
constexpr float PIED_Q_PEN = 6.0f;  //a thing with a question for its preposition (the boy with [whom they sing]): more than the relative clause it is costs
constexpr float MANY_PEN = 6;      //this or that of many (that dogs)
constexpr float POINT_PEN = 0.5f;   //this by itself, before a word that may be its noun (helped this bear: not helped it to bear)
constexpr float CASE_PEN = 2.0f;    //a preposition's object in the subject form (to he): the object form is said there
constexpr float ADJ_FIT_W = 0.5f;   //an adjective whose expectations name what it describes (great@magnitude: [number], n is greater than m): its sense, over one that says nothing  //per noun argument outside its head's expectations (TypeTree::Fits)

inline uint32_t SYM_COMMAND = syms.Get("COMMAND");
//inline uint32_t SYM_YOU = syms.Get("you");  //the language's word now: grammar.txt second
inline uint32_t SYM_GERUND = syms.Get("GERUND");
inline uint32_t SYM_GAP = syms.Get("_");  //placeholder for an argument left implicit, to be filled from context later
//inline uint32_t CAT_SINGVP = ParseCat("Sing\\NP");  //Cat.h now: named by types.txt

//Coordinates two meanings of category c: for functions, \x.and(a(x), b(x)), so "sing and dance" shares its subject
inline uint32_t Coord(uint32_t c, uint32_t conj, uint32_t a, uint32_t b) {
  Cat x = cats.Get(c);
  if (!x.IsFunc()) { return MkApp(conj, {a, b}); }
  uint32_t v = FreshVar();
  return MkLam(v, Coord(x.res, conj, Norm(MkApp(a, {MkVar(v)})), Norm(MkApp(b, {MkVar(v)}))));
}

/* The sense a term is about: a word is its sense, PAST(x) and the(x) are about x (tags, determiners,
   adjectives and adverbs pass through to what they modify), fly(x) is about fly. 0 = no word (variables, _) */
inline uint32_t ArgSense(uint32_t t) {
  Term x = terms.Get(t);
  if (x.k == TK::Sym) { return x.s; }
  if (x.k == TK::Lam) { return ArgSense(x.args[0]); }
  if (x.k != TK::App) { return 0; }
  Term f = terms.Get(x.args[0]);
  if (f.k == TK::Sym && f.s) {
    std::string br = tree.Branch(tree.senses[f.s].node);
    if (br != "determiner" && br != "adjective" && br != "adverb" && br != "grammar") { return f.s; }
  } else if (f.k != TK::Sym) {
    return ArgSense(x.args[0]);  //very(big)(dog): the function decides
  }
  return ArgSense(x.args.back());
}

struct Parser {
  std::vector<std::string> toks;
  std::vector<bool> pauses;  //pauses[i]: a comma before token i
  std::vector<bool> stops;   //stops[i]: a written . or ! before token i (FirstSentence)
  std::vector<bool> pronAt;  //pronAt[i]: token i can be a pronoun (left dislocation needs one: Close)
  std::vector<std::vector<std::vector<Item>>> chart;
  std::unordered_map<uint32_t, float> fits;  //term ID => Fit (per parse: the tree can change between parses)
  const Context* base = &context;            //the conversation this sentence is read in
  Context local;                             //base plus this sentence's own words

  /* ADJECTIVE SENSES. Homograph adjectives are told apart by what they describe, as verbs by their arguments: an
     adjective's expectations (slot 0: what it's said of) name kinds, and a number as said (a numeral, a letter,
     arithmetic, a formula, a noun under number) is a number. great@goodness (a great idea) and great@magnitude
     (expects [number]: n is greater than two times n) are two concepts: said of numbers on each side of than, the
     magnitude sense fits and gets ADJ_FIT_W; said of a thing that isn't one, MISFIT_PEN. Adjectives with no
     expectations are judged as before (not at all) */
  //Is t a number as said: 3, two, n*, times(n, n), $n²$, the sum (a noun under number)?
  static bool Numeric(uint32_t t) {
    Term x = terms.Get(t);
    if (x.k == TK::Sym) {
      std::string w = syms.Name(x.v);
      if (!w.empty() && (std::isdigit((unsigned char)w[0]) || w[0] == '$')) { return true; }
      if (w.size() == 2 && w[1] == '*' && std::isalpha((unsigned char)w[0])) { return true; }  //n*: a letter
      if (x.s) {
        uint32_t nd = tree.senses[x.s].node;
        std::string err;
        uint32_t num = tree.Find("number@thing", err);
        if (tree.PropOf(nd, "value")) { return true; }  //two
        if (num && (nd == num || tree.IsAnc(nd, num))) { return true; }
      }
      return false;
    }
    if (x.k != TK::App) { return false; }
    Term f = terms.Get(x.args[0]);
    if (f.k == TK::Sym && f.s && tree.BranchNode(tree.senses[f.s].node) == CORE(operator_)) { return true; }  //times(n, n)
    if (f.k == TK::Sym && f.s && IsDeterminer(tree.senses[f.s].node) && x.args.size() == 2) { return Numeric(x.args[1]); }  //the sum
    if (f.k == TK::Sym && f.s && tree.senses[f.s].node == CORE(of) && x.args.size() == 3) { return Numeric(x.args[1]); }  //the sum of ...
    return false;
  }
  //How well adjective sense adj fits what it's said of (subj; and what it's compared with, other, if any): ADJ_FIT_W,
  //0 (no expectations, or nothing known of subj), -MISFIT_PEN
  static float AdjFit(uint32_t adj, uint32_t subj, uint32_t other) {
    if (!adj) { return 0; }
    const auto* ex = tree.Expect(tree.senses[adj].node);
    const float less = LessThanRivals(adj, subj);  //another meaning of its word goes better (it is cold: not blunt), as learned
    if (!ex || ex->empty() || (*ex)[0].empty()) { return -less; }
    const bool told = tree.Told(tree.senses[adj].node);
    std::string err;
    uint32_t num = tree.Find("number@thing", err);
    auto fits = [&](uint32_t t, int& known) {
      bool numeric = Numeric(t);
      uint32_t s = ArgSense(t);
      bool noun = s && IsNoun(tree.senses[s].node);
      std::vector<uint32_t> refs;  //a pronoun's: what's said of it is about (it: a thing, so it is cold isn't blunt); not what it refers to (I am cold: either)
      for (const char* key : {"describes"}) {
        if (const Prop* p = s && !noun && IsPronoun(tree.senses[s].node) ? tree.PropOf(tree.senses[s].node, key) : nullptr) {
          for (const std::string& w : p->words) { if (uint32_t r = tree.Find(w, err)) { refs.push_back(r); } }
        }
      }
      if (!numeric && !noun && refs.empty()) { return true; }  //nothing known of it
      known++;
      for (uint32_t n : (*ex)[0]) {
        if (numeric && num && (num == n || tree.IsAnc(num, n))) { return true; }
        if (noun && tree.IsA(s, n)) { return true; }
        for (uint32_t r : refs) { if (tree.Is(r, n)) { return true; } }
      }
      return false;
    };
    int known = 0;
    bool ok = fits(subj, known) && (!other || fits(other, known));
    //if (!ok) { return -MISFIT_PEN; }
    if (!ok) { return told ? -MISFIT_PEN : -less; }  //what's learned isn't all it's said of
    return known ? ADJ_FIT_W - less : 0;
  }
  //How much less adjective sense adj goes with subj than another adjective of the same word does, by what they've been heard of: 0 to 1
  static float LessThanRivals(uint32_t adj, uint32_t subj) {
    const auto s = tree.spell.find(Lower(tree.Spell(adj)));
    if (s == tree.spell.end() || s->second.size() < 2) { return 0; }
    const uint32_t n = tree.senses[adj].node, a = ArgSense(subj);
    std::string err;
    uint32_t k = Numeric(subj) ? tree.Find("number@thing", err) : a ? tree.senses[a].node : 0;
    if (!k || (!IsNoun(k) && !tree.PropOf(k, "describes"))) { return 0; }  //I, he: either
    if (k == CORE(thing) && CORE(physical_thing)) { k = CORE(physical_thing); }  //cold things, not saying of what kind: not what only people can be (blunt)
    float best = 0;
    for (uint32_t o : s->second) { if (o != adj && tree.senses[o].live && tree.senses[o].lang == tree.senses[adj].lang && IsAdjective(tree.senses[o].node)) { best = std::max(best, AdjGoes(o, k).first); } }
    const auto [mine, t] = AdjGoes(adj, k);
    return mine < best ? (best - mine) / best * t / (t + 2) * MISFIT_PEN : 0;
  }
  //As GoesAt, of an adjective: one whose base is known (Tree.h SaidOf) goes with all that's of it, heard so or not (cold rain); one said
  //of something else doesn't go at all (blunt rain: people are blunt)
  static constexpr float SETTLED_T = 30;  //as good as heard this often
  static std::pair<float, float> AdjGoes(uint32_t adj, uint32_t k) {
    const uint32_t n = tree.senses[adj].node;
    auto g = tree.GoesAt(n, 0, k);
    int can = tree.Applies(n, k);
    if (TypeTree::Tie t; can == 0 && tree.Through(k, n, 0, t)) { g = tree.GoesAt(n, 0, t.what); can = 1; }  //a cold night: its air
    if (const uint32_t of = can == -1 ? tree.SaidOf(n) : 0; of && tree.Is(of, k)) { can = 0; }  //k is broader than all it's said of: cold things, not saying which, isn't what only animals can be (blunt)
    if (can == 1) { g.first = std::max(g.first, 1.0f); }
    if (can == 0) { g.first = 0; g.second = std::max(g.second, SETTLED_T); }  //known, however little was heard of it (warm tears: not someone's warmth)
    return g;
  }
  //The adjective senses in t that have homographs among adjectives (great: goodness, magnitude), combined: items that
  //differ only there are both kept (Add), since what the adjective is said of may come later
  static uint64_t AdjKey(uint32_t t) {
    Term x = terms.Get(t);
    if (x.k == TK::Sym) {
      if (!x.s || !IsAdjective(tree.senses[x.s].node)) { return 0; }
      int n = 0;
      for (uint32_t s : tree.SensesOf(tree.Name(tree.senses[x.s].node))) { if (IsAdjective(tree.senses[s].node)) { n++; } }
      return n > 1 ? x.s : 0;
    }
    uint64_t k = 0;
    for (uint32_t a : x.args) { k = k * 1000003 + AdjKey(a); }
    return k;
  }
  //The adjective sense of a predicate (great, COMPARATIVE(great), very(great)), 0 if none
  static uint32_t AdjSense(uint32_t a) {
    Term x = terms.Get(a);
    if (x.k == TK::Sym) { return x.s && IsAdjective(tree.senses[x.s].node) ? x.s : 0; }
    if (x.k == TK::App && x.args.size() == 2) { return AdjSense(x.args[1]); }  //COMPARATIVE(great), very(great)
    return 0;
  }

  //Is t a thing, whatever phrases are on it (the bat with the bat), not a clause?
  static bool ThingSaid(uint32_t t) {
    for (;;) {
      const uint32_t s = ArgSense(t), b = s ? tree.BranchNode(tree.senses[s].node) : 0;
      if (b == CORE(noun) || b == CORE(pronoun)) { return !DoneIn(t); }
      const Term& x = terms.Get(t);
      if (x.k == TK::App && x.args.size() == 2 && terms.Get(x.args[0]).s && IsDeterminer(tree.senses[terms.Get(x.args[0]).s].node)) { return true; }  //the stick, a word not known
      if (b != CORE(preposition) || x.k != TK::App || x.args.size() != 3) { return false; }
      t = x.args[1];
    }
  }
  //t without the phrases on it: the(bat), of with(the(bat), a(stick))
  static uint32_t Unphrased(uint32_t t) {
    for (;;) {
      const Term& x = terms.Get(t);
      const Term& h = terms.Get(x.k == TK::App ? x.args[0] : t);
      if (x.k != TK::App || x.args.size() != 3 || h.k != TK::Sym || !h.s || !IsPreposition(tree.senses[h.s].node)) { return t; }
      t = x.args[1];
    }
  }
  //Is b what a is, or what a is done to, said over?
  static bool SameThing(uint32_t a, uint32_t b) {
    const uint32_t o = ObjectOf(a), t = Unphrased(b);
    return Unphrased(o ? o : a) == t;
  }
  static bool Ambiguous(uint32_t s) { const auto it = tree.spell.find(Lower(tree.Spell(s))); return it != tree.spell.end() && std::ranges::count_if(it->second, [&](uint32_t o) { return tree.senses[o].live && !tree.senses[o].types.empty() && tree.senses[o].lang == tree.senses[s].lang && tree.BranchNode(tree.senses[o].node) == tree.BranchNode(tree.senses[s].node); }) > 1; }
  //What the clause t is done to, 0 if nothing: PAST(with(hit(he, the(man)), a(stick))): the(man)
  static uint32_t ObjectOf(uint32_t t) {
    const uint32_t v = DoneIn(t);
    for (;;) {
      const Term& x = terms.Get(t);
      if (x.k != TK::App) { return 0; }
      const Term& h = terms.Get(x.args[0]);
      if (v && h.k == TK::Sym && h.s == v) { return x.args.size() > 2 ? x.args.back() : 0; }
      if (x.args.size() < 2) { return 0; }
      t = x.args[1];
    }
  }
  //The verb sense of the clause t: PAST(with(hit(he, it), a(stick))): hit
  static uint32_t DoneIn(uint32_t t) {
    for (;;) {
      const Term& x = terms.Get(t);
      if (x.k != TK::App) { return 0; }
      const Term& h = terms.Get(x.args[0]);
      const uint32_t b = h.k == TK::Sym && h.s ? tree.BranchNode(tree.senses[h.s].node) : 0;
      if (b == CORE(action)) { return h.s; }
      if (h.k != TK::Sym || (h.s && b != CORE(preposition) && b != CORE(adverb))) { return 0; }
      if (!h.s && (x.args.size() != 2 || syms.Name(h.v).ends_with("*"))) { return 0; }
      t = x.args[1];
    }
  }
  //A pronoun said in its subject form (he, not him: the dictionary's subject he on him), not the form it's named by
  static bool SubjectForm(uint32_t t) {
    Term x = terms.Get(t);
    if (x.k == TK::Sym && x.s && CORE(nominative) && tree.senses[x.s].gram == CORE(nominative)) { return true; }  //tu, je (Tree.h GRAMMATICAL)
    if (x.k != TK::Sym || !x.s || tree.IsCanon(x.s) || !IsPronoun(tree.senses[x.s].node)) { return false; }
    const Prop* p = tree.PropOf(tree.senses[x.s].node, "subject");
    return p && p->Has(tree.Spell(x.s));
  }
  //Is some x (an ancestor) said to be of y, one in particular: of(Sue*), of(the(pig))? A house is of wood
  static bool OfOne(uint32_t x, uint32_t q) {
    const Term a = terms.Get(x), p = terms.Get(q);
    if (a.k != TK::App || a.args.size() != 2 || NodeOfSym(a.args[0]) != CORE(a) || p.k != TK::App || p.args.size() != 2 || NodeOfSym(p.args[0]) != CORE(of)) { return false; }
    const Term y = terms.Get(p.args[1]);
    return y.k == TK::Sym ? !y.s && syms.Name(y.v).ends_with("*") : y.k == TK::App && y.args.size() == 2 && NodeOfSym(y.args[0]) == CORE(the);
  }
  /* Penalty for every argument in t that doesn't fit what its head expects (negative or 0).
     Item scores include Fit of their term: combining adds Fit(new) - Fit(parts), so nothing is counted twice */
  float Fit(uint32_t t) {
    auto it = fits.find(t);
    if (it != fits.end()) { return it->second; }
    Term x = terms.Get(t);
    float f = 0;
    for (uint32_t a : x.args) { f += Fit(a); }
    if (x.k == TK::App) {
      Term h = terms.Get(x.args[0]);
      if (h.k == TK::Sym && h.s) {
        for (int i = 1; i < x.args.size() && tree.senses[h.s].node != CORE(being); i++) { f -= MISFIT_PEN * tree.Misfit(h.s, i - 1, ArgSense(x.args[i])); }
        if (tree.senses[h.s].node == CORE(being) && x.args.size() == 3 && OfOne(x.args[1], x.args[2])) { f -= OF_ONE_PEN; }  //is an ancestor of Sue?: no ancestor's made of her
        if (const uint32_t a = x.args.size() == 3 ? ArgSense(Unphrased(x.args[2])) : 0; a && IsPreposition(tree.senses[h.s].node) && SameThing(x.args[1], x.args[2]) && Ambiguous(a)) { f -= SAME_PEN; }  //the bat with the bat: one thing would be itself
        //what it's done with, in, to: hit the ball with a bat: the club (a with-phrase's object, by the verb it's on)
        if (const uint32_t b = tree.BranchNode(tree.senses[h.s].node); x.args.size() == 3 && b == CORE(preposition)) {
          if (const uint32_t v = DoneIn(x.args[1]), a = ArgSense(x.args[2]); v && a && IsNoun(tree.senses[a].node)) {
            const uint32_t at = Company::BY + tree.senses[h.s].node;
            f -= MISFIT_PEN * tree.Between(tree.senses[v].node, at, a, 0);
            if (tree.GoesAt(tree.senses[v].node, at, tree.senses[a].node).first >= WITH_LIFT) { f += WITH_W; }
          }
        }
        //an embedded question is said of a verb that takes a clause (I know when he came), not any (it breaks when ...: a conjunction)
        for (int i = 2; i < x.args.size(); i++) { if (EmbeddedQ(x.args[i]) && !TakesClause(h.s)) { f -= MISFIT_PEN; } }
      }
      if (h.k == TK::Sym && h.s && CORE(where) && tree.senses[h.s].node == CORE(where) && x.args.size() == 2) {  //where is this dog?: not whether this is dog; where asks what's unsaid
        uint32_t c = x.args[1];
        while (IsApp(c) && terms.Get(c).args.size() == 2 && terms.Get(c).args[0] != MkSym(SYM_GAP)) { c = terms.Get(c).args[1]; }
        if (IsApp(c) && terms.Get(c).args[0] == MkSym(SYM_GAP)) { f -= MISFIT_PEN; }  //is, left waiting for a doing
        const Term b = terms.Get(c);
        if (b.k == TK::App && b.args.size() == 3 && NodeOfSym(b.args[0]) == CORE(being)) {
          uint32_t o = b.args[2];  //dog, white(book), PLURAL(book): a kind of thing with no a or the
          while (IsApp(o) && terms.Get(o).args.size() == 2 && (terms.Get(terms.Get(o).args[0]).v == syms.Get("PLURAL") || IsAdjective(NodeOfSym(terms.Get(o).args[0])))) { o = terms.Get(o).args[1]; }
          const Term n = terms.Get(o);
          if (n.k == TK::Sym && n.s && n.v != SYM_GAP && IsNoun(tree.senses[n.s].node)) { f -= MISFIT_PEN; }
        }
      }
      //the boy with whom they sing: not a boy with who it is they sing; only what's about something, or of it, has a question in it
      if (h.k == TK::Sym && h.s && x.args.size() == 3 && IsPreposition(tree.senses[h.s].node) && tree.senses[h.s].node != CORE(about) && tree.senses[h.s].node != CORE(of) && (EmbeddedQ(x.args[2]) || WhSubject(x.args[2]) || WhWhich(x.args[2]))) {
        uint32_t n = ArgSense(x.args[1]);
        if (n && (IsNoun(tree.senses[n].node))) { f -= PIED_Q_PEN; }  //the garden in which two pigs eat: hardly in which two pigs
        else if (EmbeddedQ(x.args[2]) && HasObject(x.args[1])) { f -= PIED_Q_PEN; }  //I see the garden in which pigs eat
      }
      //A phrase whose object says what it attaches to (time: attaches action) mustn't modify anything else:
      //"played baseball for two hours" is about the playing, not a baseball-for-two-hours
      if (h.k == TK::Sym && h.s && x.args.size() == 3 && IsPreposition(tree.senses[h.s].node) &&
          !tree.Attaches(ArgSense(x.args[2]), ArgSense(x.args[1]))) { f -= MISFIT_PEN; }
      if (h.k == TK::Sym && h.s && x.args.size() == 3 && tree.PropOf(tree.senses[h.s].node, "attaches")) {  //without batting an eye: how something's done, not a bat without it
        const Term& o = terms.Get(x.args[2]);
        if (o.k == TK::App && syms.Name(terms.Get(o.args[0]).v) == "GERUND" && ThingSaid(x.args[1])) { f -= GERUND_MOD_PEN; }
      }
      //A preposition's object in the subject form (down he: the dictionary's subject he of him) is a sentence's start:
      //he cut the tree down. he cut down the bush
      if (h.k == TK::Sym && h.s && x.args.size() == 3 && IsPreposition(tree.senses[h.s].node) && SubjectForm(x.args[2])) { f -= CASE_PEN; }
      if (h.k == TK::Sym && h.s && x.args.size() == 3 && IsAction(tree.senses[h.s].node) && tree.senses[h.s].node != CORE(being) && SubjectForm(x.args[2])) { f -= CASE_PEN; }  //the cat ran I: another sentence starts there
      if (h.k == TK::Sym && h.s && x.args.size() == 2 && lex.InRole("pointing-one", syms.Name(h.v)) && IsApp(x.args[1]) && syms.Name(terms.Get(terms.Get(x.args[1]).args[0]).v) == "PLURAL") { f -= MANY_PEN; }  //that dogs bark: that they do, not those
      if (h.k == TK::Sym && h.s && x.args.size() == 4 && Pointing(x.args[2])) { const Term& v = terms.Get(x.args[3]); if (v.k == TK::App && v.args.size() == 2 && v.args[1] == x.args[2]) { f -= POINT_PEN; } }
      if (h.k == TK::Sym && x.args.size() == 3 && syms.Name(h.v) == "POSSESSIVE" && Pronoun(x.args[1])) { f -= CASE_PEN; }  //it's cold in here: whose is its, never it's
      if (h.k == TK::Sym && h.s && CORE(nominative) && IsAction(tree.senses[h.s].node)) {  //que veux-tu: tu isn't what's wanted
        for (int i = 2; i < x.args.size(); i++) { Term o = terms.Get(x.args[i]); if (o.k == TK::Sym && o.s && tree.senses[o.s].gram == CORE(nominative)) { f -= CASE_PEN; } }
        //que mange le chien?: que isn't who eats, having a word for that (qu'est-ce qui)
        if (Term o = x.args.size() > 1 ? terms.Get(x.args[1]) : Term{}; o.k == TK::Sym && o.s && tree.senses[o.s].lang && tree.senses[o.s].gram != CORE(nominative) && WhSubject(x.args[1]) &&
            tree.WordWith(tree.senses[o.s].node, tree.senses[o.s].lang, CORE(nominative))) { f -= CASE_PEN; }
      }
      //be(n, great), be(n, than(COMPARATIVE(great), m)): the adjective's sense by what it's said of (ADJECTIVE SENSES)
      if (h.k == TK::Sym && h.s && x.args.size() == 3 && (tree.senses[h.s].node) == CORE(being)) {
        uint32_t a = x.args[2], other = 0;
        Term ax = terms.Get(a);
        if (ax.k == TK::App && ax.args.size() == 3 && terms.Get(ax.args[0]).s && tree.senses[terms.Get(ax.args[0]).s].node == CORE(than)) { other = ax.args[2]; a = ax.args[1]; }
        f += AdjFit(AdjSense(a), x.args[1], other);
      }
      if (h.k == TK::Sym && h.s && x.args.size() == 2 && IsAdjective(tree.senses[h.s].node)) { f -= LessThanRivals(h.s, x.args[1]); }  //warm tears, as tears are warm
    }
    fits[t] = f;
    return f;
  }

  //The subject form a helper asked first has taken, its verb still to come (will he: \v.QUESTION(FUTURE(v(he)))), 0 if none
  static uint32_t Awaiting(uint32_t t) {
    const Term& x = terms.Get(t);
    if (x.k == TK::Lam) { return Awaiting(x.args[0]); }
    if (x.k != TK::App) { return 0; }
    if (terms.Get(x.args[0]).k == TK::Var && x.args.size() == 2 && SubjectForm(x.args[1])) { return x.args[1]; }
    for (uint32_t a : x.args) { if (uint32_t s = Awaiting(a)) { return s; } }
    return 0;
  }
  //How often subj stands as an action's object in t: a passive's subject (he was eaten: eat(_, he)) is said in the subject form all the same
  static int AsObject(uint32_t subj, uint32_t t) {
    const Term& x = terms.Get(t);
    if (x.k == TK::Lam) { return AsObject(subj, x.args[0]); }
    if (x.k != TK::App) { return 0; }
    int n = x.args.size() == 3 && x.args[2] == subj && NodeOfSym(x.args[0]) && NodeOfSym(x.args[0]) != CORE(being) && IsAction(NodeOfSym(x.args[0]));
    for (uint32_t a : x.args) { n += AsObject(subj, a); }
    return n;
  }
  //QUESTION(...) or a wh adverb on one (when(QUESTION(...))): an embedded question as an argument
  static bool EmbeddedQ(uint32_t t) {
    Term x = terms.Get(t);
    if (x.k != TK::App || terms.Get(x.args[0]).k != TK::Sym) { return false; }
    std::string h = syms.Name(terms.Get(x.args[0]).v);
    if (h == "QUESTION") { return true; }
    return x.args.size() == 2 && IsApp(x.args[1]) && terms.Get(terms.Get(x.args[1]).args[0]).k == TK::Sym && syms.Name(terms.Get(terms.Get(x.args[1]).args[0]).v) == "QUESTION";
  }
  //Can verb sense s take a clause (action.sent: know, say, wonder)? Unknown verbs and non-verbs: yes (not judged)
  static bool TakesClause(uint32_t s) {
    const Sense& sn = tree.senses[s];
    if (!IsAction(sn.node)) { return true; }
    for (auto [id, w] : sn.types) { if (wtypes.types[id].name == "action.sent" || wtypes.types[id].name == "action.control") { return true; } }
    for (uint32_t o : tree.SensesOf(syms.Name(sn.sym))) { for (auto [id, w] : tree.senses[o].types) { if (wtypes.types[id].name == "action.sent") { return true; } } }
    return false;
  }
  //Builds an item from parts, adding the change in fit
  Item Made(uint32_t cat, uint32_t term, float score, int head, uint32_t from1, uint32_t from2 = 0) {
    return {cat, term, score + Fit(term) - Fit(from1) - (from2 ? Fit(from2) : 0), head};
  }

  //Is there a PRESENT anywhere in t (a relative clause's: the dog that hit the ball)?
  static bool HasPresent(uint32_t t) {
    Term x = terms.Get(t);
    if (x.k == TK::Sym) { return syms.Name(x.v) == "PRESENT"; }
    if (x.k == TK::Lam) { return HasPresent(x.args[0]); }
    if (x.k != TK::App) { return false; }
    for (uint32_t a : x.args) { if (HasPresent(a)) { return true; } }
    return false;
  }
  //What tells t apart in a cell (Add), worked out once a parse
  struct Apart { uint64_t adj = 0; bool present = false, many = false; bool operator==(const Apart&) const = default; };
  std::unordered_map<uint32_t, Apart> aparts;
  //Many of a thing not known: Wugs is a name or they are, till its verb says
  static bool GuessedMany(uint32_t t) {
    const Term x = terms.Get(t);
    return x.k == TK::App && x.args.size() == 2 && x.args[0] == MkTag("PLURAL") && terms.Get(x.args[1]).k == TK::Sym && !terms.Get(x.args[1]).s && syms.Name(terms.Get(x.args[1]).v).ends_with("*");
  }
  Apart ApartOf(uint32_t t) {
    if (auto it = aparts.find(t); it != aparts.end()) { return it->second; }
    return aparts[t] = {AdjKey(t), HasPresent(t), GuessedMany(t)};
  }
  void Add(std::vector<Item>& cell, Item it) {
    if (lex.cons.guarded && !(it.term = Guarded(it.term))) { return; }  //il faut: no one but il
    Cat c = cats.Get(it.cat);
    if (curgap && c.IsFunc() && c.arg == CAT_NP) { it.gap = true; }  //still waiting for its gap's filler
    uint32_t hs = ArgSense(it.term);
    const Apart mine = ApartOf(it.term);
    for (int i = 0; i < cell.size(); i++) {
      //if (cell[i].cat == it.cat && ArgSense(cell[i].term) == hs && cell[i].gap == it.gap) {
      //if (cell[i].cat == it.cat && ArgSense(cell[i].term) == hs && cell[i].gap == it.gap && Present(cell[i].term) == Present(it.term)) {  //hit: past and present both kept (she hit him: agreement picks)
      if (cell[i].cat == it.cat && ArgSense(cell[i].term) == hs && cell[i].gap == it.gap && Present(cell[i].term) == Present(it.term) &&
          //AdjKey(cell[i].term) == AdjKey(it.term) && HasPresent(cell[i].term) == HasPresent(it.term)) {
          ApartOf(cell[i].term) == mine) {  //and is greater than: both greats kept until the subject picks (ADJECTIVE SENSES); the dog that hit: both tenses kept till it agrees
        if (it.score > cell[i].score) { cell[i] = it; }
        return;
      }
    }
    cell.push_back(it);
  }

  //A determiner by itself, wanting its noun
  static bool Alone(const Cat& c, uint32_t t) {
    if (c.arg != CAT_N || c.res != CAT_NP) { return false; }
    const uint32_t s = HeadSense(t);
    return s && tree.BranchNode(tree.senses[s].node) == CORE(determiner) && std::ranges::any_of(tree.senses[s].types, [](const auto& x) { return wtypes.types[x.first].name == "determiner"; });
  }
  /* Broken, sleeping before a noun: what's so of it (a broken leg is a leg that is broken, the sleeping dog is the dog that is sleeping), read
     as that relative clause. It's on the noun by itself, that(leg, ATTRIBUTIVE(...)), till Settle has what's round it inside (Hoisted) */
  static bool AttributeWord(uint32_t cat) { return cat == CAT_PASSVP || cat == CAT_SINGVP; }
  //Done, and with nothing it's done to: a fallen tree is a tree that fell
  static uint32_t DoneCat() { static const uint32_t c = cats.Func(CAT_SEN, dirs.subj, CAT_NP); return c; }
  static uint32_t AdjectiveCat() { for (const WordType& t : wtypes.types) { if (t.name == "adjective" && !t.senses.empty()) { return t.senses[0].cat; } } return 0; }
  Item Attributive(const Item& it) {
    const uint32_t n = FreshVar(), clause = Norm(MkApp(it.term, {MkVar(n)}));
    const bool done = it.cat == DoneCat();
    const uint32_t is = MkApp(MkTag(done ? "PAST" : "PRESENT"), {it.cat == CAT_SINGVP ? MkApp(MkTag("PROGRESSIVE"), {clause}) : clause});
    Item g = Made(AdjectiveCat(), MkLam(n, MkApp(RelThat(), {MkVar(n), MkApp(MkTag("ATTRIBUTIVE"), {is})})), it.score - ATTR_PEN - (done ? ATTR_DONE_PEN : 0), it.head, it.term);
    g.dist = it.dist;
    return g;
  }
  //Rules that change one item's category. atend: the span ends the sentence, so missing right arguments can be gaps
  void Unary(std::vector<Item>& cell, bool atend, bool word = false) {  //word: the span is one word
    for (int i = 0; i < cell.size(); i++) {
      Item it = cell[i];
      Cat c = cats.Get(it.cat);
      if (it.cat == CAT_N) {  //dogs => a full thing
        Add(cell, {CAT_NP, it.term, it.score - BARE_NP, it.head, false, it.dist});  //same term, same fit
      } else if (it.cat == CAT_SINGVP) {  //eating apples => GERUND(eat(_, PLURAL(apple))), _ = whoever does it
        Item g = Made(CAT_N, MkApp(MkSym(SYM_GERUND), {Norm(MkApp(it.term, {MkSym(SYM_GAP)}))}), it.score - GERUND_PEN, it.head, it.term);
        g.dist = it.dist;
        Add(cell, g);
      } else if (it.cat == CAT_TRANSPART) {  //baked => what was baked: \x.bake(_, x), modifiers attach (by the sun)
        uint32_t x = FreshVar();
        Item g = Made(CAT_PASSVP, Norm(MkLam(x, MkApp(MkApp(it.term, {MkVar(x)}), {MkSym(SYM_GAP)}))), it.score - PASS_PEN, it.head, it.term);
        g.dist = it.dist;
        Add(cell, g);
      }
      if (word && it.cat == DoneCat() && lex.HasOrder("attributive") && std::ranges::none_of(cell, [](const Item& o) { const uint32_t r = cats.Get(o.cat).res; return r == CAT_S || r == CAT_SB; })) { Add(cell, Attributive(it)); }  //the fallen tree, not the walked dog: a form of its own
      if (word && AttributeWord(it.cat) && lex.HasOrder("attributive")) { Add(cell, Attributive(it)); }  //a broken leg
      if (it.cat == CAT_BVP && lex.RoleWord("infinitive").empty() && lex.InRole("base-forms", "BARE")) {  //je veux manger: the infinitive needs no to (French)
        Add(cell, {cats.Func(CAT_STO, dirs.subj, CAT_NP), it.term, it.score, it.head, false, it.dist});
      }
      //PROBLEM: only arguments after their word are gaps at the end; a grammar with objects first would leave them at the start
      if (atend && c.IsFunc() && !c.left && !c.IsMod() && it.cat != CAT_N && it.cat != CAT_SINGVP && !Constructions::IsWordCat(c.arg)) {  //I loves => love(I, _)
        Item g = Made(c.res, Norm(MkApp(it.term, {MkSym(SYM_GAP)})), it.score - GAP_PEN - (Alone(c, it.term) ? ALONE_PEN : 0), it.head, it.term);
        g.dist = it.dist;
        Add(cell, g);
      }
    }
  }

  //Can functor f take a (on side left)? res = resulting category. Modifiers keep a's category, so an
  //S\NP adverb applied to a bare Sb\NP stays Sb\NP
  static bool Applies(const Cat& f, bool left, uint32_t a, uint32_t& res) {
    if (!f.IsFunc() || f.left != left) { return false; }
    if (f.arg == a) { res = f.res; return true; }
    uint32_t form = 0;
    if (!f.IsMod() || !MatchCat(f.arg, a, form)) { return false; }
    res = a;
    return true;
  }

  //\x.x: a word that passes its argument through unchanged
  //Is it a question, whatever it's said with: if(QUESTION(..), ..)?
  static bool Asks(uint32_t t) {
    for (Term x = terms.Get(t); x.k == TK::App && x.args.size() > 1; x = terms.Get(x.args[1])) { if (syms.Name(terms.Get(x.args[0]).v) == "QUESTION") { return true; } }
    return false;
  }
  //Is clause t said with one preposition twice over: then(to(to(being(Tom*, married), Ann*), Tom*))?
  static bool TwiceTo(uint32_t t) {
    const auto under = [](Term c) { while (c.k == TK::App && c.args.size() == 2) { c = terms.Get(c.args[1]); } return c; };
    const Term o = under(terms.Get(t));
    if (o.k != TK::App || o.args.size() != 3 || !NodeOfSym(o.args[0]) || !IsPreposition(NodeOfSym(o.args[0]))) { return false; }
    const Term i = under(terms.Get(o.args[1]));
    return i.k == TK::App && i.args.size() == 3 && i.args[0] == o.args[0];
  }
  static bool Thens(uint32_t t) { return NodeOfSym(t) == CORE(then); }
  //Is it a clause that goes with what it's put to: \x.if(x, ...)? Not \x.PRESENT(thinking(I, x)), nor in the house, after which a verb may come first (ran the dog)
  static bool Beside(uint32_t t) {
    const Term x = terms.Get(t);
    if (x.k != TK::Lam) { return false; }
    const Term b = terms.Get(x.args[0]);
    if (b.k != TK::App || b.args.size() < 2) { return false; }
    Term a = terms.Get(b.args[1]);
    while (a.k == TK::App && a.args.size() == 2 && NodeOfSym(a.args[0]) && tree.BranchNode(NodeOfSym(a.args[0])) == CORE(adverb)) { a = terms.Get(a.args[1]); }  //if ..., then x
    return a.k == TK::Var && a.v == x.v && NodeOfSym(b.args[0]) && tree.BranchNode(NodeOfSym(b.args[0])) == CORE(conjunction);
  }
  static bool Identity(uint32_t t) {
    Term x = terms.Get(t);
    if (x.k != TK::Lam) { return false; }
    Term b = terms.Get(x.args[0]);
    return b.k == TK::Var && b.v == x.v;
  }

  //An object pronoun (him, them, me: its concept's subject property names another word): never a sentence's subject
  static bool ObjectForm(uint32_t t) {
    if (!Pronoun(t)) { return false; }
    Term x = terms.Get(t);
    if (tree.senses[x.s].lang) { return tree.senses[x.s].gram && tree.senses[x.s].gram == CORE(disjunctive); }  //lui, eux; ils, elles are subjects (the property names English's words)
    const Prop* p = tree.PropOf(tree.senses[x.s].node, "subject");
    return p && !p->words.empty() && !IsIn(syms.Name(x.v), p->words);
  }
  //The relative word that, for relatives said without it (the apple you ate)
  static uint32_t RelThat() {
    uint32_t that = 0;
    std::string rw = lex.RoleWord("relative");  //grammar.txt: the relative said for one left out
    for (uint32_t s : tree.WordSenses(rw, language)) { for (auto [ti, w] : tree.senses[s].types) { if (wtypes.types[ti].cls == "relative") { that = s; } } }
    return MkWord(syms.Get(rw), that);
  }
  //A particle by itself (adverb.particle: down, away), not a phrase built on one (down the road)
  static bool Particle(uint32_t t) {
    uint32_t s = HeadSense(t);
    if (!s || Senses(t) != 1) { return false; }
    for (auto [ti, w] : tree.senses[s].types) { if (wtypes.types[ti].name == "adverb.particle") { return true; } }
    return false;
  }
  static int Senses(uint32_t t) {
    Term x = terms.Get(t);
    int n = x.k == TK::Sym && x.s ? 1 : 0;
    for (uint32_t a : x.args) { n += Senses(a); }
    return n;
  }

  /* A restrictive relative on a name (Mary that the marble was): names say which one already, so that is the clause
     a verb takes (Anne told Mary that the marble was in the basket) */
  bool NameRel(const Item& l, uint32_t t) const {
    Term x = terms.Get(l.term), y = terms.Get(t);
    if (x.k != TK::Sym || l.head < 0 || l.head >= toks.size() || toks[l.head].empty() || !std::isupper((unsigned char)toks[l.head][0])) { return false; }
    if (y.k != TK::App || y.args.size() != 3 || y.args[1] != l.term || terms.Get(y.args[0]).k != TK::Sym) { return false; }
    if (ItBe(l.head)) { return false; }  //it was John that I saw: a cleft (INFORMATION STRUCTURE)
    return syms.Name(terms.Get(y.args[0]).v) == lex.RoleWord("relative");
  }
  //Do the tokens before h say it and a form of be (it was | John that I saw)?
  bool ItBe(int h) const {
    if (h < 2) { return false; }
    auto as = lex.Analyze(Lower(toks[h - 1]));
    if (std::ranges::none_of(as, [](const Analysis& a) { return a.lemma == lex.RoleWord("copula"); })) { return false; }
    for (uint32_t s : tree.WordSenses(Lower(toks[h - 2]), language)) { if (tree.senses[s].node == CORE(it)) { return true; } }
    return false;
  }
  //A bare pronoun (him, it), not a phrase built on one
  static bool Pronoun(uint32_t t) {
    Term x = terms.Get(t);
    return x.k == TK::Sym && x.s && IsPronoun(tree.senses[x.s].node);
  }

  //Some, most, many by themselves: they take no relative clause either without that (not: most they eat; all they eat does)
  static bool SomeAlone(uint32_t t) {
    const uint32_t n = NodeOfSym(t);
    const Prop* p = n && tree.BranchNode(n) == CORE(determiner) ? tree.PropOf(n, "share") : nullptr;
    return p && p->range && p->lo < 1;
  }

  //A sentence or a verb phrase (S, Sq, Sto\NP, ...): what composition may build on
  static bool SentLike(uint32_t c) {
    Cat x = cats.Get(c);
    //if (x.IsFunc()) { return x.left && x.arg == CAT_NP && SentLike(x.res) && !cats.Get(x.res).IsFunc(); }
    if (x.IsFunc()) { return x.left == dirs.subj && x.arg == CAT_NP && SentLike(x.res) && !cats.Get(x.res).IsFunc(); }  //waiting only for its subject
    return c == CAT_S || c == CAT_SQ || c == CAT_SB || c == CAT_STO || c == CAT_SING || c == CAT_SEN;
  }

  bool curgap = false;  //combining something with a gap (Item::gap)
  float paid = 0, paying = 0;  //distance paid by the parts, and by this combination if it's optional (Item::dist)
  void Put(std::vector<Item>& out, bool far, Item it) {
    it.dist = paid + (far ? paying : 0);
    Add(out, it);
  }
  bool paused = false;  //a comma between the two being combined
  void Combine(const Item& l, const Item& r, std::vector<Item>& out, bool pause = false) {
    curgap = l.gap || r.gap;
    paused = pause;
    CombineItems(l, r, out, pause);
    curgap = false;
  }
  /* The rules below go by the slashes they mean (Cat.h SlashDirs: subj, obj, post, pre, ...), never by left and
     right: in English a subject comes first and an object after; a grammar whose orders put them the other way gets
     the same rules mirrored. Each rule picks its functor by the side the slash puts its argument on */
  void CombineItems(const Item& l, const Item& r, std::vector<Item>& out, bool pause) {
    //The subject said first, then asked of by its pronoun (le chien a-t-il mangé?, où le chien va-t-il?), in a language
    //that asks so (grammar.txt order complex-inversion): the question of it
    if (l.cat == CAT_NP && r.cat == CAT_SQ && lex.HasOrder("complex-inversion") && Dislocatable(l.term)) {
      if (uint32_t t = Resume(r.term, l.term)) { Put(out, false, Made(CAT_SQ, t, l.score + r.score - COMPOSE_PEN, r.head, l.term, r.term)); }
    }
    Cat lc = cats.Get(l.cat), rc = cats.Get(r.cat);
    //if (pause && lc.IsFunc() && !lc.left && lc.arg == CAT_N && lc.res == CAT_NP) { return; }  //a determiner doesn't reach past a comma: by two, x (commas are no cue: speech has none)
    //Only optional attachments (modifiers, coordination) pay for distance. Arguments a word requires are expected
    float sc = l.score + r.score, dist = DIST_W * std::abs(l.head - r.head);
    paid = l.dist + r.dist;
    paying = dist;
    //X/Y Y => X, Y X\Y => X: application, every grammar's
    Apply(l, r, lc, true, sc, dist, l, r, out);
    Apply(r, l, rc, false, sc, dist, l, r, out);
    Compose(l, r, lc, rc, sc, dist, out);
    PipePhrases(l, r, lc, rc, sc, out);
    PipeNouns(l, r, lc, rc, sc, out);
    MoveToFront(l, r, sc, out);
    sc -= dist;  //everything below is optional attachment
    StrandPreposition(l, r, lc, rc, sc, out);
    ReduceRelatives(l, r, sc, out);
    Coordinate(l, r, sc, pause, out);
    JoinList(l, r, sc, pause, out);
  }
  //Clauses still missing something further along
  void Compose(const Item& l, const Item& r, const Cat& lc, const Cat& rc, float sc, float dist, std::vector<Item>& out) {
    //X/Y Y/Z => X/Z when X is a sentence: a sentence still missing something further along, on the side objects go.
    //This is how a question leaves a gap for a fronted object: could a woodchuck + chuck _ => Sq/NP, then how much
    //wood fills it. Not for words that add nothing (the complementizer that: \x.x), so the house that I lived in stays a relative
    {
      bool o = dirs.obj;
      const Item &f = o ? r : l, &g = o ? l : r;
      const Cat &fc = o ? rc : lc, &gc = o ? lc : rc;
      //Not into a focus word: what it's on can't be the gap (n plus n is even _: no object left there for a relative)
      //if (fc.IsFunc() && fc.left == o && gc.IsFunc() && gc.left == o && SentLike(fc.res) && !Identity(f.term) && gc.res == fc.arg) {
      if (fc.IsFunc() && fc.left == o && gc.IsFunc() && gc.left == o && SentLike(fc.res) && !Identity(f.term) && gc.res == fc.arg && !Focusing(g.term)) {
        uint32_t z = FreshVar();  //a modifier (if X: S/S) composed pays for distance as when applied: no way around it
        uint32_t t = Norm(MkLam(z, MkApp(f.term, {MkApp(g.term, {MkVar(z)})})));
        Put(out, fc.IsMod(), Made(cats.Func(fc.res, o, gc.arg), t, sc - COMPOSE_PEN - (fc.IsMod() ? dist : 0), fc.res == CAT_SQ && !fc.IsMod() ? g.head : f.head, l.term, r.term));  //did the dog see _: its verb is what a phrase after it is near (what did the dog see in the house?)
      }
      //X/S S\NP => X/NP: a clause missing its subject inside a verb that takes a sentence (crossed composition).
      //who did you say ate the apple => QUESTION(PAST(say(you, PAST(eat(who, the(apple))))))
      //Not after a clause that goes with a sentence (if Ann ran): that says it's missing nothing. Read so, if Ann is behind Tom and Tom is
      //behind Sue, ... was if Ann is behind Tom and Tom, [is behind Sue] with its subject after it
      //if (fc.IsFunc() && fc.left == o && fc.arg == CAT_S && g.cat == CAT_VP && SentLike(fc.res) && !Identity(f.term)) {
      if (fc.IsFunc() && fc.left == o && fc.arg == CAT_S && g.cat == CAT_VP && SentLike(fc.res) && !Identity(f.term) && !Beside(f.term)) {
        uint32_t z = FreshVar();
        uint32_t t = Norm(MkLam(z, MkApp(f.term, {MkApp(g.term, {MkVar(z)})})));
        Put(out, false, Made(cats.Func(fc.res, o, CAT_NP), t, sc - COMPOSE_PEN - CROSS_PEN, f.head, l.term, r.term));
      }
    }
    //NP (S\NP)/Z => S/Z: a subject waiting for the rest of its verb phrase. you ate _ => S/NP, which a relative
    //(the apple that you ate) or an embedded question (I know what you ate) fills. Only where the subject and the
    //object are on opposite sides of the verb: on the same side the object would come between
    if (dirs.subj != dirs.obj) {
      const Item &s = dirs.subj ? l : r, &v = dirs.subj ? r : l;
      Cat vc = dirs.subj ? rc : lc;
      if (s.cat == CAT_NP && vc.IsFunc() && vc.left == dirs.obj && vc.res == CAT_VP) {
        uint32_t z = FreshVar();
        uint32_t t = Norm(MkLam(z, MkApp(MkApp(v.term, {MkVar(z)}), {s.term})));
        Put(out, false, Made(cats.Func(CAT_S, dirs.obj, vc.arg), t, sc - COMPOSE_PEN - (Agrees(s.term, t, v.head) ? 0 : AGREE_PEN), v.head, l.term, r.term));
      }
    }
  }
  //Prepositions moved with what they are on (to whom did you talk)
  void PipePhrases(const Item& l, const Item& r, const Cat& lc, const Cat& rc, float sc, std::vector<Item>& out) {
    /* Pied-piping: a clause still missing a modifier, which a fronted preposition phrase fills (to whom did you talk).
       did you + talk => Sq/Mf as well as Sq, and I + talked => S/Mf as well as S. Mf is its own atom, so ordinary
       modifiers after the clause still attach the usual way (and pay for distance). The gap is where post modifiers go */
    {
      const Item &s = dirs.subj ? l : r, &v = dirs.subj ? r : l;
      Cat vc = dirs.subj ? rc : lc;
      if (vc.IsFunc() && vc.left == dirs.subj && vc.arg == CAT_NP && vc.res == CAT_S && SentLike(v.cat) && s.cat == CAT_NP && (!lex.cons.guarded || Guarded(Norm(MkApp(v.term, {s.term}))))) {  //I talked _
        uint32_t m = FreshVar();
        uint32_t t = Norm(MkLam(m, MkApp(MkApp(MkVar(m), {v.term}), {s.term})));
        Put(out, false, Made(cats.Func(CAT_S, !dirs.post, CAT_FRONT), t, sc - PIED_SUBJ_PEN - (Agrees(s.term, Norm(MkApp(v.term, {s.term})), v.head) ? 0 : AGREE_PEN), v.head, l.term, r.term));
      }
    }
    {
      bool a = dirs.avp;  //did you + talk _
      const Item &f = a ? r : l, &g = a ? l : r;
      const Cat &fc = a ? rc : lc, &gc = a ? lc : rc;
      if (fc.IsFunc() && fc.left == a && (fc.res == CAT_S || fc.res == CAT_SQ) && fc.arg == g.cat && SentLike(g.cat) && gc.IsFunc() && !fc.IsMod()) {
        uint32_t m = FreshVar();
        uint32_t t = Norm(MkLam(m, MkApp(f.term, {MkApp(MkVar(m), {g.term})})));
        Put(out, false, Made(cats.Func(fc.res, !dirs.post, CAT_FRONT), t, sc - PIED_PEN, g.head, l.term, r.term));
      }
    }
    /* A preposition before a word that fills an object gap (what, whom, which: A/(B/NP)) makes a phrase that fills a
       modifier gap (A/(B/M)): to whom => fills did you talk _, giving QUESTION(PAST(to(talk(you), whom))) like the
       stranded who did you talk to. Works for questions, embedded questions and relatives (the man to whom I talked) */
    {
      bool p = dirs.pobj;
      const Item &f = p ? r : l, &w = p ? l : r;
      const Cat &fc = p ? rc : lc, &wc = p ? lc : rc;
      if (fc.IsFunc() && fc.left == p && fc.arg == CAT_NP && fc.res == CAT_VPMOD && wc.IsFunc() && wc.left == dirs.wh) {
        Cat wa = cats.Get(wc.arg);
        if (wa.IsFunc() && wa.left == dirs.obj && wa.arg == CAT_NP && (wa.res == CAT_S || wa.res == CAT_SQ)) {
          uint32_t g = FreshVar(), z = FreshVar();
          uint32_t gap = MkLam(z, MkApp(MkVar(g), {MkApp(f.term, {MkVar(z)})}));
          uint32_t t = Norm(MkLam(g, MkApp(w.term, {gap})));
          Put(out, false, Made(cats.Func(wc.res, wc.left, cats.Func(wa.res, !dirs.post, CAT_FRONT)), t, sc, w.head, l.term, r.term));
        }
      }
    }
    //A fronted preposition phrase fills the same gap: to him I will talk => FUTURE(to(talk(I), him)), like I will talk to him
    {
      const Item &m = dirs.pre ? r : l, &g = dirs.pre ? l : r;  //pre takes the clause after it (/): the fronted phrase first
      Cat gc = cats.Get(g.cat);
      if (m.cat == CAT_VPMOD && gc.IsFunc() && gc.left == !dirs.post && gc.arg == CAT_FRONT) {
        const uint32_t t = Norm(MkApp(g.term, {m.term}));
        Put(out, false, Made(gc.res, t, sc - FRONT_PEN - (TwiceTo(t) ? TWICE_PEN : 0), g.head, l.term, r.term));
      }
    }
  }
  //Gaps left by a controlled object, or in a noun phrase moved whole (the cover of which book)
  void PipeNouns(const Item& l, const Item& r, const Cat& lc, const Cat& rc, float sc, std::vector<Item>& out) {
    /* (A/B)/NP B => A/NP: a controlled object left as a gap. see _ run => (Sb\NP)/NP: who did you see run =>
       QUESTION(PAST(see(you, who, run(who)))), the man I saw run. B is a verb phrase (run, to go) */
    {
      bool o = dirs.obj;
      const Item &f = o ? r : l, &b = o ? l : r;
      const Cat &fc = o ? rc : lc, &bc = o ? lc : rc;
      if (fc.IsFunc() && fc.left == o && fc.arg == CAT_NP && SentLike(b.cat) && bc.IsFunc()) {
        Cat inner = cats.Get(fc.res);
        //if (inner.IsFunc() && inner.left == o && inner.arg == b.cat && SentLike(inner.res)) {
        //Not an asked auxiliary's subject (do _ not give me + the book: a command, not a question)
        if (inner.IsFunc() && inner.left == o && inner.arg == b.cat && SentLike(inner.res) && inner.res != CAT_SQ) {
          uint32_t z = FreshVar();
          uint32_t t = Norm(MkLam(z, MkApp(MkApp(f.term, {MkVar(z)}), {b.term})));
          Item m = Made(cats.Func(inner.res, o, CAT_NP), t, sc - SKIP_PEN - (bc.res == CAT_STO ? CONTROL_SKIP_PEN : 0), f.head, l.term, r.term);
          m.gap = true;
          Put(out, false, m);
        }
      }
    }
    {
      bool p = dirs.pobj;
      const Item &f = p ? r : l, &w = p ? l : r;
      const Cat &fc = p ? rc : lc, &wc = p ? lc : rc;
      /* Pied-piped noun phrases: a preposition before a gap filler (a relative word, or a question phrase: which book),
         with the noun phrase it belongs to in front. of + F => F\NP, taking the cover on its left, and filling F's gap
         with of(the cover, ...): the man the dog of whom ran => whom(the(man), PAST(run(of(the(dog), the(man))))),
         the cover of which book did you read => QUESTION(PAST(read(you, of(the(cover), which(book))))).
         F takes a clause with a noun gap (S\NP, S/NP, Sq/NP); the result fills it the same way, the cover on the side heads are */
      if (fc.IsFunc() && fc.left == p && fc.arg == CAT_NP && fc.res == CAT_NPMOD && wc.IsFunc() && wc.left == dirs.wh) {
        Cat g = cats.Get(wc.arg);
        if (g.IsFunc() && g.arg == CAT_NP && (g.res == CAT_S || g.res == CAT_SQ)) {
          uint32_t x = FreshVar(), v = FreshVar(), z = FreshVar();
          uint32_t inner = MkLam(z, MkApp(MkVar(v), {MkApp(f.term, {MkVar(z), MkVar(x)})}));  //\z.v(of(x, z))
          uint32_t t = Norm(MkLam(x, MkLam(v, MkApp(w.term, {inner}))));
          Put(out, false, Made(cats.Func(w.cat, dirs.rhead, CAT_NP), t, sc - PIED_PEN, w.head, l.term, r.term));
        }
      }
    }
  }
  //Times and noun phrases said before their statement
  void MoveToFront(const Item& l, const Item& r, float sc, std::vector<Item>& out) {
    //A time before its statement: one morning they ran, some day I will help you => on(PAST(run(they)), one(morning))
    {
      const Item &n = dirs.pre ? r : l, &g = dirs.pre ? l : r;
      if (n.cat == CAT_NP && g.cat == CAT_S && TimePhrase(n.term)) {
        if (uint32_t on = WordOfNode(CORE(on_place))) { Put(out, false, Made(CAT_S, MkApp(on, {g.term, n.term}), sc - TIME_PEN, g.head, l.term, r.term)); }
      }
      if (g.cat == CAT_NP && n.cat == CAT_S && TimePhrase(g.term)) {  //they ran one morning
        if (uint32_t on = WordOfNode(CORE(on_place))) { Put(out, false, Made(CAT_S, MkApp(on, {n.term, g.term}), sc - TIME_PEN, n.head, l.term, r.term)); }
      }
      if (n.cat == CAT_NP && g.cat == CAT_NP && TimePhrase(g.term) && Dislocatable(n.term) && !AtTime(n.term) && IsApp(n.term)) {  //the air that night was cold: when it was so (Settle, WhenOf); not judged as a thing on a night (Fit)
        if (uint32_t on = WordOfNode(CORE(on_place))) { Put(out, false, {CAT_NP, MkApp(on, {n.term, g.term}), sc - 2 * TIME_PEN, n.head}); }
      }
    }
    //NP S/NP => S: a noun phrase moved to the front of its statement. that book I read => PAST(read(I, that(book)))
    {
      const Item &n = dirs.pre ? r : l, &g = dirs.pre ? l : r;
      if (n.cat == CAT_NP && g.cat == CAT_SGAP) {
        Put(out, false, Made(CAT_S, Norm(MkApp(g.term, {n.term})), sc - TOPIC_PEN - (IsNameSym(n.term) && !NameSex(n.term) ? TOPIC_GUESS_PEN : 0), g.head, l.term, r.term));
      }
    }
  }
  void StrandPreposition(const Item& l, const Item& r, const Cat& lc, const Cat& rc, float sc, std::vector<Item>& out) {
    //VP P/NP => VP/NP: a stranded preposition, its object fronted or relativized. talk + to _ => (Sb\NP)/NP:
    //who did you talk to => QUESTION(PAST(to(talk(you), who))), the house I lived in
    //On nouns too: a picture of _ => NP/NP: what is this a picture of => be(this, of(a(picture), what))
    //On whole questions: is a tool used + for _ => Sq/NP: what is a tool used for. The preposition on the side post modifiers go
    {
      bool d = dirs.post;
      const Item &h = d ? l : r, &p = d ? r : l;
      Cat hc = d ? lc : rc, pc = d ? rc : lc;
      if (((SentLike(h.cat) && hc.IsFunc()) || h.cat == CAT_NP || h.cat == CAT_SQ) && pc.IsFunc() && pc.left == dirs.pobj && pc.arg == CAT_NP) {
        Cat m = cats.Get(pc.res);
        uint32_t mres = 0;
        if (m.IsMod() && Applies(m, d, h.cat, mres)) {
          uint32_t z = FreshVar();
          uint32_t t = Norm(MkLam(z, MkApp(MkApp(p.term, {MkVar(z)}), {h.term})));
          Put(out, true, Made(cats.Func(h.cat, dirs.pobj, CAT_NP), t, sc - STRAND_PEN, h.head, l.term, r.term));
        }
      }
    }
  }
  //Relative clauses with their word left out
  void ReduceRelatives(const Item& l, const Item& r, float sc, std::vector<Item>& out) {
    {
      const Item &n = dirs.rhead ? l : r, &c = dirs.rhead ? r : l;
      /* NP Spss\NP => NP: a reduced passive relative, a block of clay baked by the sun => that(a(block), by(baking(_,
         a(block)), the(sun))) (a noun said with what's done to it, as in definitions) */
      if (n.cat == CAT_NP && c.cat == CAT_PASSVP && !Pronoun(n.term)) {
        uint32_t t = MkApp(RelThat(), {n.term, Norm(MkApp(c.term, {n.term}))});
        bool named = IsApp(Settle(t)) && Settle(t) != t && syms.Name(terms.Get(terms.Get(Settle(t)).args[0]).v) == "APPOS";  //a boy called Kay: he's named, usual
        Put(out, true, Made(CAT_NP, t, sc - (named ? NAMED_PEN : RPASS_PEN + (NamedTwo(t) ? NAMED_TWO_PEN : 0)), n.head, l.term, r.term));
      }
      //NP S/NP => NP: a reduced relative, the relative word left out. the apple you ate => that(the(apple), ...),
      //with the implicit that (like the implicit you of commands)
      if (n.cat == CAT_NP && c.cat == CAT_SGAP && !Pronoun(n.term) && !SomeAlone(n.term)) {  //not him I saw: pronouns take no relative clause
        uint32_t t = MkApp(RelThat(), {n.term, Norm(MkApp(c.term, {n.term}))});
        Put(out, true, Made(CAT_NP, t, sc - REDUCED_PEN, n.head, l.term, r.term));
      }
    }
  }
  //One and another
  void Coordinate(const Item& l, const Item& r, float sc, bool pause, std::vector<Item>& out) {
    //and X => X[conj]
    {
      const Item &c = dirs.conjr ? r : l, &x = dirs.conjr ? l : r;
      Cat xc = cats.Get(x.cat);
      if (c.cat == CAT_CONJ && x.cat != CAT_CONJ && !xc.conj) { Put(out, true, Made(cats.Conj(x.cat), MkApp(c.term, {x.term}), sc, x.head, l.term, r.term)); }
    }
    //X X[conj] => X
    {
      const Item &x = dirs.conjl ? l : r, &c = dirs.conjl ? r : l;
      Cat cc = cats.Get(c.cat);
      if (cc.conj && cc.res == x.cat) {
        Term ct = terms.Get(c.term);
        float pen = Gerund(x.term) != Gerund(ct.args[1]) ? UNLIKE_PEN : 0;  //preparing and the steak: two clauses (the salad needs preparing and the steak needs cooking)
        if (x.cat == CAT_NP && x.term == ct.args[1]) { pen += TWICE_PEN; }  //behind Tom and Tom
        if (x.cat == CAT_NP && Exampled(x.term)) { pen += EXAMPLED_PEN; }  //animals such as dogs and cats: cats are examples too
        if (pause && x.cat != CAT_VPMOD && (x.cat == CAT_ADJ || Listable(x.cat))) { pen += PAIR_COMMA_PEN; }  //houses are big, and cold water ...: not big and cold
        Put(out, true, Made(x.cat, Norm(Coord(x.cat, ct.args[0], x.term, ct.args[1])), sc - pen, x.head, l.term, r.term));
      }
    }
  }
  static bool OwnAdjective(uint32_t t) {
    const Term x = terms.Get(t);
    const uint32_t h = x.k == TK::App && x.args.size() == 2 ? NodeOfSym(x.args[0]) : 0;
    return h && IsAdjective(h);
  }
  //and(dog, small(cat)): one after the first has an adjective of its own
  static bool OthersOwn(uint32_t t) {
    const Term x = terms.Get(t);
    const uint32_t h = x.k == TK::App && x.args.size() > 2 ? NodeOfSym(x.args[0]) : 0;
    return (h == CORE(and_) || h == CORE(or_)) && !OwnAdjective(x.args[1]) && std::any_of(x.args.begin() + 2, x.args.end(), OwnAdjective);
  }
  //small(and(cat, bird)), after another in a list: and(small(cat), bird)
  static uint32_t OwnEach(uint32_t t) {
    const Term x = terms.Get(t);
    if (!OwnAdjective(t)) { return t; }
    Term y = terms.Get(x.args[1]);
    const uint32_t h = y.k == TK::App && y.args.size() > 2 ? NodeOfSym(y.args[0]) : 0;
    if (h != CORE(and_) && h != CORE(or_)) { return t; }
    std::vector<uint32_t> a(y.args.begin() + 1, y.args.end());
    a[0] = MkApp(x.args[0], {a[0]});
    return MkApp(y.args[0], a);
  }
  static bool Exampled(uint32_t t) { const Term x = terms.Get(t); return x.k == TK::App && x.args.size() == 3 && NodeOfSym(x.args[0]) == CORE(such_as); }
  //What else can be in a list: adjectives before their noun, phrases said of a doing (in houses, in trees and in water)
  static bool Listable(uint32_t c) { return c == CAT_VPMOD || (cats.Get(c).IsMod() && cats.Get(c).arg == CAT_N); }
  //or(x, or(y, z)) => or(x, y, z), under what binds it
  static uint32_t Flat(uint32_t t) {
    const Term x = terms.Get(t);
    if (x.k == TK::Lam) { return MkLam(x.v, Flat(x.args[0])); }
    if (x.k != TK::App) { return t; }
    std::vector<uint32_t> a;
    for (size_t i = 1; i < x.args.size(); i++) {
      const Term y = terms.Get(x.args[i]);
      if (y.k == TK::App && y.args[0] == x.args[0]) { a.insert(a.end(), y.args.begin() + 1, y.args.end()); } else { a.push_back(x.args[i]); }
    }
    return MkApp(x.args[0], a);
  }
  //Is clause t's doing (or one of theirs) a word only taken for a verb: PRESENT(meat*(x))?
  static bool GuessedVerb(uint32_t t) {
    for (Term x = terms.Get(t); x.k == TK::App; x = terms.Get(x.args[1])) {
      const Term h = terms.Get(x.args[0]);
      if (const uint32_t n = NodeOfSym(x.args[0]); n == CORE(and_) || n == CORE(or_)) { return std::any_of(x.args.begin() + 1, x.args.end(), GuessedVerb); }
      if (h.k == TK::Sym && !h.s && syms.Name(h.v).ends_with("*")) { return true; }
      if (h.k != TK::Sym || x.args.size() != 2 || !std::isupper((unsigned char)syms.Name(h.v)[0])) { return false; }
    }
    return false;
  }
  void JoinList(const Item& l, const Item& r, float sc, bool pause, std::vector<Item>& out) {
    //X, (X and X) => X: a list, its and before the last only: a dog, a cat and a man => and(a(dog), a(cat), a(man)).
    //The pause is the cue; without one it's rare (LIST_PEN), and tried only when nothing else reads whole (loose: three
    //times the chart). PROBLEM: finding where sentences end (FirstSentence) doesn't try them
    if (l.cat == r.cat && !(terms.Get(l.term).k == TK::Sym && NodeOfSym(l.term) && tree.BranchNode(NodeOfSym(l.term)) == CORE(interjection)) && (pause || loose) && (l.cat == CAT_NP || l.cat == CAT_VP || l.cat == CAT_ADJ || (pause && Listable(l.cat)))) {
      uint32_t b = r.term;
      const bool doings = Gerund(l.term) && Gerund(b);  //by running, eating and sleeping
      if (doings) { b = terms.Get(b).args[1]; }
      while (terms.Get(b).k == TK::Lam) { b = terms.Get(b).args[0]; }
      if (l.cat == CAT_NP && pause) { b = OwnEach(b); }
      Term c = terms.Get(b);
      uint32_t h = c.k == TK::App && c.args.size() >= 3 ? NodeOfSym(c.args[0]) : 0;
      if (h && (h == CORE(and_) || h == CORE(or_))) {
        float pen = (pause ? -LIST_COMMA_W : LIST_PEN) + (!doings && Gerund(l.term) != Gerund(c.args[1]) ? UNLIKE_PEN : 0);
        if (l.cat == CAT_VP && GuessedVerb(b)) { pen += UNLIKE_PEN; }  //used for milk, meat and hides: no one meats
        uint32_t all = Norm(Coord(l.cat, c.args[0], l.term, r.term));
        if (l.cat != CAT_VP && l.cat != CAT_NP) { all = Flat(all); }  //a red, yellow or brown house: one or
        if (doings) {
          std::vector<uint32_t> a = {terms.Get(l.term).args[1]};
          a.insert(a.end(), c.args.begin() + 1, c.args.end());
          all = MkApp(MkTag("GERUND"), {MkApp(c.args[0], a)});
        } else if (l.cat == CAT_NP) {  //A, B and C: one group, and(A, B, C)
          std::vector<uint32_t> a = {l.term};
          a.insert(a.end(), c.args.begin() + 1, c.args.end());
          all = MkApp(c.args[0], a);
        }
        Put(out, true, Made(l.cat, all, sc - pen, l.head, l.term, r.term));
      }
    }
  }
  /* F A or A F => F(A) (fl: F is on the left). Bare and to-forms (read, to read) never take a subject: their subject
     comes from the verb above them (she wanted to read) or is the listener (commands). A gap left by skipping an object
     isn't filled by the noun phrase after it: wanted _ to eat + the dog isn't "wanted the dog to eat" */
  void Apply(const Item& f, const Item& a, const Cat& fc, bool fl, float sc, float dist, const Item& l, const Item& r, std::vector<Item>& out) {
    uint32_t res = 0;
    if (f.gap && fc.IsFunc() && fc.left == dirs.obj && fc.arg == CAT_NP && a.cat == CAT_NP) { return; }
    if (NoSubject(fc, a.term)) { return; }
    if (!Applies(fc, !fl, a.cat, res)) { return; }
    uint32_t t = Norm(MkApp(f.term, {a.term}));
    float pen = 0;
    if (fc.arg == CAT_VP && SentLike(res)) {  //the car almost + hit John: the subject came first, now its verb
      uint32_t subj = PresentSubject(t);
      if (subj && !Agrees(subj, t, a.head)) { pen = AGREE_PEN; }
      if (subj && WhSubject(subj) && !AgreesAs('s', t, a.head)) { pen = WH_AGREE_PEN; }  //who hit the ball?: past (who hits)
    }
    if (!fc.IsMod() && fc.left == dirs.subj && a.cat == CAT_NP && SentLike(res) && !Agrees(a.term, t, f.head)) { pen = AGREE_PEN; }  //some number prove that: no sentence, mostly
    if (!fc.IsMod() && fc.arg == CAT_NP && (fc.left == dirs.subj || res == CAT_SQ || cats.Get(res).IsFunc()) && fc.left != dirs.obj && SubjectForm(a.term)) { pen -= CASE_PEN * std::max(0, AsObject(a.term, t) - AsObject(a.term, f.term)); }  //he was eaten; not I said the cat ran I: that one was there already
    if (res == CAT_SQ && fc.arg != CAT_NP) { if (uint32_t s = Awaiting(f.term)) { pen -= CASE_PEN * std::max(0, AsObject(s, t) - AsObject(s, a.term)); } }  //will he be eaten?
    if (fc.IsMod() && fc.left == dirs.rhead && a.cat == CAT_NP && res == CAT_NP) {
      if (!RelAgrees(a.term, t, f.head)) { pen = AGREE_PEN; }  //Eurasia that hunt: on the mammals
      if (NameRel(a, t)) { pen += NAME_REL_PEN; }  //told Mary that ...: a clause told, not which Mary
    }
    if (fc.IsMod() && NowThen(t)) { pen += NOW_THEN_PEN; }
    if (fc.IsMod() && a.cat == CAT_NP && res == CAT_NP && OwnWith(t)) { pen += OWN_WITH_PEN; }
    if (fc.IsMod() && a.cat == CAT_NP && res == CAT_NP && PlaceOf(t) && (ObjectForm(a.term) || IsNameSym(a.term))) { pen += ObjectForm(a.term) ? PRON_MOD_PEN : NAME_MOD_PEN; }  //took him to her palace: where they went, not which him
    if (paused && fc.IsMod() && fc.arg == CAT_N && NounMod(f.term)) { pen += COMPOUND_COMMA_PEN; }
    if (fc.IsMod() && fc.arg == CAT_N && !NounMod(f.term) && OthersOwn(a.term)) { pen += OTHERS_OWN_PEN; }
    if (fc.IsMod() && fc.left == dirs.pre && Beside(f.term)) { paying = dist = std::min(dist, FAR_IF); }  //if ..., X: however long the condition is
    if (fc.IsMod() && fc.left == dirs.pre && Thens(f.term)) { paying = dist = std::min(dist, DIST_W); }  //..., then X: it only opens it, however late its verb comes
    bool near = fc.IsMod() && !Particle(f.term);  //a particle belongs to its verb: blew the house down pays no distance
    Put(out, near, Made(res, t, sc - (near ? dist : 0) - pen, fc.IsMod() || (res == CAT_SQ && cats.Get(fc.arg).IsFunc() && cats.Get(fc.arg).res == CAT_SQ) ? a.head : f.head, l.term, r.term));
  }
  //yesterday(PRESENT(...)), ago(PRESENT(...), two(PLURAL(day))): now, at a time gone by (the dictionary's bygone)
  static bool NowThen(uint32_t t) {
    const auto in = [](uint32_t x) { while (terms.Get(x).k == TK::Lam) { x = terms.Get(x).args[0]; } return x; };
    const Term x = terms.Get(in(t));
    if (x.k != TK::App) { return false; }
    const Term c = terms.Get(in(x.args[1]));
    if (c.k != TK::App || terms.Get(c.args[0]).k != TK::Sym || syms.Name(terms.Get(c.args[0]).v) != "PRESENT") { return false; }
    const uint32_t n = NodeOfSym(x.args[0]);
    return n && tree.Flag(n, "bygone");
  }
  //A noun said before a noun, \\n.dog(n), bare or with more on it: dog(small(n))
  static bool NounMod(uint32_t t) {
    Term x = terms.Get(t);
    bool many = false;
    while (x.k == TK::Lam || (x.k == TK::App && x.args[0] == MkTag("PLURAL"))) { many |= x.k == TK::App; x = terms.Get(x.args.back()); }
    if (x.k != TK::App) { return false; }
    const uint32_t n = NodeOfSym(x.args[0]);
    return x.args.size() == 2 && (n ? IsNoun(n) : many || (terms.Get(x.args[0]).k == TK::Sym && syms.Name(terms.Get(x.args[0]).v).ends_with("*")));  //plants* (ferns), c* (folic acid): a noun not known, likelier than a quality
  }
  //to(him, her(palace)): a preposition on a noun phrase
  static bool PlaceOf(uint32_t t) {
    Term x = terms.Get(t);
    return x.k == TK::App && x.args.size() == 3 && NodeOfSym(x.args[0]) && IsPreposition(NodeOfSym(x.args[0]));
  }
  //that(a(boy), calling(_, and(Kay, ...), a(boy)))
  static bool NamedTwo(uint32_t t) {
    Term x = terms.Get(t);
    Term c = x.k == TK::App && x.args.size() == 3 ? terms.Get(x.args[2]) : Term{};
    Term n = c.k == TK::App && c.args.size() == 4 && NodeOfSym(c.args[0]) == CORE(calling) ? terms.Get(c.args[2]) : Term{};
    return n.k == TK::App && NodeOfSym(n.args[0]) == CORE(and_) && IsNameSym(n.args[1]) && !IsNameSym(n.args.back());
  }
  //Is t a time with a determiner that picks one, not the or a: one morning, some day, that night, every spring? Or the, and which: the next day, the third night
  static bool TimePhrase(uint32_t t) {
    Term x = terms.Get(t);
    if (x.k != TK::App || x.args.size() != 2) { return false; }
    uint32_t d = NodeOfSym(x.args[0]);
    const Term dx = terms.Get(x.args[0]);
    const std::string num = !d && dx.k == TK::Sym ? syms.Name(dx.v) : "";
    const bool counted = !num.empty() && std::ranges::all_of(num, [](unsigned char c) { return std::isdigit(c); });  //3 times
    if (!counted && (!d || !IsDeterminer(d) || d == CORE(a))) { return false; }
    Term n = terms.Get(x.args[1]);
    bool which = d != CORE(the);
    while (n.k == TK::App && n.args.size() == 2) {
      const uint32_t q = NodeOfSym(n.args[0]);
      which = which || (q && tree.Flag(q, "picks")) || (terms.Get(n.args[0]).k == TK::Sym && lex.OrdinalOf(syms.Name(terms.Get(n.args[0]).v)) >= 0);
      n = terms.Get(n.args[1]);
    }
    if (!which) { return false; }
    return n.k == TK::Sym && n.s && CORE(time_thing) && tree.IsAnc(tree.senses[n.s].node, CORE(time_thing));
  }
  //Is t a noun phrase of a time (the night), or one at a time (the air that night)?
  static bool AtTime(uint32_t t) {
    const Term x = terms.Get(t);
    if (x.k == TK::App && x.args.size() == 3 && PlaceOf(t) && AtTime(x.args[2])) { return true; }
    const uint32_t s = ArgSense(t);
    return s && CORE(time_thing) && tree.Is(tree.senses[s].node, CORE(time_thing));
  }
  //Is t a word of type class cls (wh: who, what)?
  static bool Speaking(uint32_t t, const std::string& cls) {
    Term x = terms.Get(t);
    if (x.k != TK::Sym || !x.s) { return false; }
    for (auto [ti, w] : tree.senses[x.s].types) { if (wtypes.types[ti].cls == cls) { return true; } }
    return false;
  }
  //with(the(mouse), his(paw)): with a thing whose owner is a pronoun
  static bool OwnWith(uint32_t t) {
    Term x = terms.Get(t);
    if (x.k != TK::App || x.args.size() != 3 || NodeOfSym(x.args[0]) != CORE(with)) { return false; }
    Term o = terms.Get(x.args[2]);
    uint32_t d = o.k == TK::App && o.args.size() == 2 ? NodeOfSym(o.args[0]) : 0;
    return d && tree.PropOf(d, "owner");
  }
  /* t with each ONLY(x, =word, body) whose x is known settled (Construct.h: a construction's fixed word): body if x is that
     word, else 0: no reading */
  static inline std::map<uint32_t, uint32_t> guardedAs;
  static uint32_t Guarded(uint32_t t) {
    //static std::map<uint32_t, uint32_t> memo;  //terms are kept: what one comes to stays so
    std::map<uint32_t, uint32_t>& memo = guardedAs;  //what one comes to stays so, while it's kept
    Term x = terms.Get(t);
    if (x.k != TK::App && x.k != TK::Lam) { return t; }
    if (auto it = memo.find(t); it != memo.end()) { return it->second; }
    static const uint32_t ONLY = syms.Get("ONLY");
    uint32_t out = 0;
    Term h = x.k == TK::App ? terms.Get(x.args[0]) : Term{};
    if (x.k == TK::Lam) { uint32_t b = Guarded(x.args[0]); out = b ? MkLam(x.v, b) : 0; }
    else if (h.k == TK::Sym && h.v == ONLY && x.args.size() == 4 && terms.Get(x.args[1]).k != TK::Var) {
      Term w = terms.Get(x.args[1]);
      out = w.k == TK::Sym && "=" + Lower(syms.Name(w.v)) == syms.Name(terms.Get(x.args[2]).v) ? Guarded(x.args[3]) : 0;
    } else {
      std::vector<uint32_t> a;
      bool ok = true;
      for (int i = 0; i < x.args.size() && ok; i++) { a.push_back(Guarded(x.args[i])); ok = a.back(); }
      out = ok ? MkApp(a[0], std::vector<uint32_t>(a.begin() + 1, a.end())) : 0;
    }
    return memo[t] = out;
  }
  //A bare, to- or passive verb phrase's subject slot (Apply), and him eat: an object form as a sentence's subject (make him eat)
  static bool NoSubject(const Cat& f, uint32_t a) {
    if (!f.IsFunc() || f.left != dirs.subj || f.arg != CAT_NP) { return false; }
    return f.res == CAT_SB || f.res == CAT_STO || f.res == CAT_SPSS || (f.res == CAT_S && ObjectForm(a));
  }
  //CombineItems in English's directions, before the rules asked the named slashes (Cat.h SlashDirs):
  //void CombineItems(const Item& l, const Item& r, std::vector<Item>& out, bool pause) {
  //  Cat lc = cats.Get(l.cat), rc = cats.Get(r.cat);
  //  //if (pause && lc.IsFunc() && !lc.left && lc.arg == CAT_N && lc.res == CAT_NP) { return; }  //a determiner doesn't reach past a comma: by two, x (commas are no cue: speech has none)
  //  //Only optional attachments (modifiers, coordination) pay for distance. Arguments a word requires are expected
  //  float sc = l.score + r.score, dist = DIST_W * std::abs(l.head - r.head);
  //  paid = l.dist + r.dist;
  //  paying = dist;
  //  uint32_t res = 0;
  //  //X/Y Y => X
  //  //(a gap left by skipping an object isn't filled by the noun phrase after it: wanted _ to eat + the dog isn't
  //  //"wanted the dog to eat")
  //  //if (!(l.gap && lc.arg == CAT_NP && r.cat == CAT_NP) && Applies(lc, false, r.cat, res)) { Put(out, lc.IsMod(), Made(res, Norm(MkApp(l.term, {r.term})), sc - (lc.IsMod() ? dist : 0), lc.IsMod() ? r.head : l.head, l.term, r.term)); }
  //  if (!(l.gap && lc.arg == CAT_NP && r.cat == CAT_NP) && Applies(lc, false, r.cat, res)) {
  //    uint32_t t = Norm(MkApp(l.term, {r.term}));
  //    uint32_t subj = lc.arg == CAT_VP && SentLike(res) ? PresentSubject(t) : 0;  //the car almost + hit John: the subject came first, now its verb
  //    float pen = subj && !Agrees(subj, t, r.head) ? AGREE_PEN : 0;
  //    Put(out, lc.IsMod(), Made(res, t, sc - (lc.IsMod() ? dist : 0) - pen, lc.IsMod() ? r.head : l.head, l.term, r.term));
  //  }
  //  //Y X\Y => X. Bare and to-forms (read, to read) never take a subject on their left: their subject comes from
  //  //the verb above them (she wanted to read) or is the listener (commands)
  //  bool nonfinite = rc.IsFunc() && rc.left && rc.arg == CAT_NP && (rc.res == CAT_SB || rc.res == CAT_STO || rc.res == CAT_SPSS);
  //  bool near = rc.IsMod() && !Particle(r.term);
  //  if (rc.IsFunc() && rc.left && rc.arg == CAT_NP && rc.res == CAT_S && ObjectForm(l.term)) { nonfinite = true; }  //him eat: no sentence (make him eat)  //a particle belongs to its verb: blew the house down pays no distance
  //  //if (!nonfinite && Applies(rc, true, l.cat, res)) { Put(out, near, Made(res, Norm(MkApp(r.term, {l.term})), sc - (near ? dist : 0), rc.IsMod() ? l.head : r.head, l.term, r.term)); }
  //  if (!nonfinite && Applies(rc, true, l.cat, res)) {
  //    uint32_t t = Norm(MkApp(r.term, {l.term}));
  //    float pen = !rc.IsMod() && l.cat == CAT_NP && SentLike(res) && !Agrees(l.term, t, r.head) ? AGREE_PEN : 0;  //some number prove that: no sentence, mostly
  //    if (rc.IsMod() && l.cat == CAT_NP && res == CAT_NP && !RelAgrees(l.term, t, r.head)) { pen = AGREE_PEN; }  //Eurasia that hunt: on the mammals
  //    if (rc.IsMod() && l.cat == CAT_NP && res == CAT_NP && NameRel(l, t)) { pen += NAME_REL_PEN; }  //told Mary that ...: a clause told, not which Mary
  //    Put(out, near, Made(res, t, sc - (near ? dist : 0) - pen, rc.IsMod() ? l.head : r.head, l.term, r.term));
  //  }
  //  //X/Y Y/Z => X/Z when X is a sentence: a sentence still missing something further right. This is how a question
  //  //leaves a gap for a fronted object: could a woodchuck + chuck _ => Sq/NP, then how much wood fills it
  //  //Not for words that add nothing (the complementizer that: \x.x), so the house that I lived in stays a relative
  //  if (lc.IsFunc() && !lc.left && rc.IsFunc() && !rc.left && SentLike(lc.res) && !Identity(l.term)) {
  //    if (rc.res == lc.arg) {  //a modifier (if X: S/S) composed pays for distance as when applied: no way around it
  //      uint32_t z = FreshVar();
  //      uint32_t t = Norm(MkLam(z, MkApp(l.term, {MkApp(r.term, {MkVar(z)})})));
  //      Put(out, lc.IsMod(), Made(cats.Func(lc.res, false, rc.arg), t, sc - COMPOSE_PEN - (lc.IsMod() ? dist : 0), l.head, l.term, r.term));
  //    }
  //  }
  //  //X/S S\NP => X/NP: a clause missing its subject inside a verb that takes a sentence (crossed composition).
  //  //who did you say ate the apple => QUESTION(PAST(say(you, PAST(eat(who, the(apple))))))
  //  if (lc.IsFunc() && !lc.left && lc.arg == CAT_S && r.cat == CAT_VP && SentLike(lc.res) && !Identity(l.term)) {
  //    uint32_t z = FreshVar();
  //    uint32_t t = Norm(MkLam(z, MkApp(l.term, {MkApp(r.term, {MkVar(z)})})));
  //    Put(out, false, Made(cats.Func(lc.res, false, CAT_NP), t, sc - COMPOSE_PEN - CROSS_PEN, l.head, l.term, r.term));
  //  }
  //  //NP (S\NP)/Z => S/Z: a subject waiting for the rest of its verb phrase. you ate _ => S/NP, which a relative
  //  //(the apple that you ate) or an embedded question (I know what you ate) fills
  //  if (l.cat == CAT_NP && rc.IsFunc() && !rc.left && rc.res == CAT_VP) {
  //    uint32_t z = FreshVar();
  //    uint32_t t = Norm(MkLam(z, MkApp(MkApp(r.term, {MkVar(z)}), {l.term})));
  //    //Put(out, false, Made(cats.Func(CAT_S, false, rc.arg), t, sc - COMPOSE_PEN, r.head, l.term, r.term));
  //    Put(out, false, Made(cats.Func(CAT_S, false, rc.arg), t, sc - COMPOSE_PEN - (Agrees(l.term, t, r.head) ? 0 : AGREE_PEN), r.head, l.term, r.term));
  //  }
  //  /* Pied-piping: a clause still missing a modifier, which a fronted preposition phrase fills (to whom did you talk).
  //     did you + talk => Sq/Mf as well as Sq, and I + talked => S/Mf as well as S. Mf is its own atom, so ordinary
  //     modifiers after the clause still attach the usual way (and pay for distance) */
  //  if (rc.IsFunc() && rc.left && rc.arg == CAT_NP && rc.res == CAT_S && SentLike(r.cat) && l.cat == CAT_NP) {  //I talked _
  //    uint32_t m = FreshVar();
  //    uint32_t t = Norm(MkLam(m, MkApp(MkApp(MkVar(m), {r.term}), {l.term})));
  //    //Put(out, false, Made(cats.Func(CAT_S, false, CAT_FRONT), t, sc - PIED_SUBJ_PEN, r.head, l.term, r.term));
  //    Put(out, false, Made(cats.Func(CAT_S, false, CAT_FRONT), t, sc - PIED_SUBJ_PEN - (Agrees(l.term, Norm(MkApp(r.term, {l.term})), r.head) ? 0 : AGREE_PEN), r.head, l.term, r.term));
  //  }
  //  if (lc.IsFunc() && !lc.left && (lc.res == CAT_S || lc.res == CAT_SQ) && lc.arg == r.cat && SentLike(r.cat) && rc.IsFunc() && !lc.IsMod()) {
  //    uint32_t m = FreshVar();  //did you + talk _
  //    uint32_t t = Norm(MkLam(m, MkApp(l.term, {MkApp(MkVar(m), {r.term})})));
  //    Put(out, false, Made(cats.Func(lc.res, false, CAT_FRONT), t, sc - PIED_PEN, r.head, l.term, r.term));
  //  }
  //  /* A preposition before a word that fills an object gap (what, whom, which: A/(B/NP)) makes a phrase that fills a
  //     modifier gap (A/(B/M)): to whom => fills did you talk _, giving QUESTION(PAST(to(talk(you), whom))) like the
  //     stranded who did you talk to. Works for questions, embedded questions and relatives (the man to whom I talked) */
  //  if (lc.IsFunc() && !lc.left && lc.arg == CAT_NP && lc.res == CAT_VPMOD && rc.IsFunc() && !rc.left) {
  //    Cat ra = cats.Get(rc.arg);
  //    if (ra.IsFunc() && !ra.left && ra.arg == CAT_NP && (ra.res == CAT_S || ra.res == CAT_SQ)) {
  //      uint32_t g = FreshVar(), z = FreshVar();
  //      uint32_t gap = MkLam(z, MkApp(MkVar(g), {MkApp(l.term, {MkVar(z)})}));
  //      uint32_t t = Norm(MkLam(g, MkApp(r.term, {gap})));
  //      Put(out, false, Made(cats.Func(rc.res, false, cats.Func(ra.res, false, CAT_FRONT)), t, sc, r.head, l.term, r.term));
  //    }
  //  }
  //  //A fronted preposition phrase fills the same gap: to him I will talk => FUTURE(to(talk(I), him)), like I will talk to him
  //  if (l.cat == CAT_VPMOD && rc.IsFunc() && !rc.left && rc.arg == CAT_FRONT) {
  //    Put(out, false, Made(rc.res, Norm(MkApp(r.term, {l.term})), sc - FRONT_PEN, r.head, l.term, r.term));
  //  }
  //  /* (A/B)/NP B => A/NP: a controlled object left as a gap. see _ run => (Sb\NP)/NP: who did you see run =>
  //     QUESTION(PAST(see(you, who, run(who)))), the man I saw run. B is a verb phrase (run, to go) */
  //  if (lc.IsFunc() && !lc.left && lc.arg == CAT_NP && SentLike(r.cat) && rc.IsFunc()) {
  //    Cat inner = cats.Get(lc.res);
  //    if (inner.IsFunc() && !inner.left && inner.arg == r.cat && SentLike(inner.res)) {
  //      uint32_t z = FreshVar();
  //      uint32_t t = Norm(MkLam(z, MkApp(MkApp(l.term, {MkVar(z)}), {r.term})));
  //      Item m = Made(cats.Func(inner.res, false, CAT_NP), t, sc - SKIP_PEN, l.head, l.term, r.term);
  //      m.gap = true;
  //      Put(out, false, m);
  //    }
  //  }
  //  /* Pied-piped noun phrases: a preposition before a gap filler (a relative word, or a question phrase: which book),
  //     with the noun phrase it belongs to in front. of + F => F\NP, taking the cover on its left, and filling F's gap
  //     with of(the cover, ...): the man the dog of whom ran => whom(the(man), PAST(run(of(the(dog), the(man))))),
  //     the cover of which book did you read => QUESTION(PAST(read(you, of(the(cover), which(book))))).
  //     F takes a clause with a noun gap (S\NP, S/NP, Sq/NP); the result fills it the same way */
  //  if (lc.IsFunc() && !lc.left && lc.arg == CAT_NP && lc.res == CAT_NPMOD && rc.IsFunc() && !rc.left) {
  //    Cat g = cats.Get(rc.arg);
  //    if (g.IsFunc() && g.arg == CAT_NP && (g.res == CAT_S || g.res == CAT_SQ)) {
  //      uint32_t x = FreshVar(), v = FreshVar(), z = FreshVar();
  //      uint32_t inner = MkLam(z, MkApp(MkVar(v), {MkApp(l.term, {MkVar(z), MkVar(x)})}));  //\z.v(of(x, z))
  //      uint32_t t = Norm(MkLam(x, MkLam(v, MkApp(r.term, {inner}))));
  //      Put(out, false, Made(cats.Func(r.cat, true, CAT_NP), t, sc - PIED_PEN, r.head, l.term, r.term));
  //    }
  //  }
  //  //NP S/NP => S: a noun phrase moved to the front of its statement. that book I read => PAST(read(I, that(book)))
  //  if (l.cat == CAT_NP && r.cat == CAT_SGAP) {
  //    Put(out, false, Made(CAT_S, Norm(MkApp(r.term, {l.term})), sc - TOPIC_PEN, r.head, l.term, r.term));
  //  }
  //  sc -= dist;  //everything below is optional attachment
  //  //VP P/NP => VP/NP: a stranded preposition, its object fronted or relativized. talk + to _ => (Sb\NP)/NP:
  //  //who did you talk to => QUESTION(PAST(to(talk(you), who))), the house I lived in
  //  //On nouns too: a picture of _ => NP/NP: what is this a picture of => be(this, of(a(picture), what))
  //  //On whole questions: is a tool used + for _ => Sq/NP: what is a tool used for
  //  if (((SentLike(l.cat) && lc.IsFunc()) || l.cat == CAT_NP || l.cat == CAT_SQ) && rc.IsFunc() && !rc.left && rc.arg == CAT_NP) {
  //    Cat m = cats.Get(rc.res);
  //    uint32_t mres = 0;
  //    if (m.IsMod() && Applies(m, true, l.cat, mres)) {
  //      uint32_t z = FreshVar();
  //      uint32_t t = Norm(MkLam(z, MkApp(MkApp(r.term, {MkVar(z)}), {l.term})));
  //      Put(out, true, Made(cats.Func(l.cat, false, CAT_NP), t, sc - STRAND_PEN, l.head, l.term, r.term));
  //    }
  //  }
  //  /* NP Spss\NP => NP: a reduced passive relative, a block of clay baked by the sun => that(a(block), by(baking(_,
  //     a(block)), the(sun))) (a noun said with what's done to it, as in definitions) */
  //  if (l.cat == CAT_NP && r.cat == CAT_PASSVP && !Pronoun(l.term)) {
  //    uint32_t t = MkApp(RelThat(), {l.term, Norm(MkApp(r.term, {l.term}))});
  //    Put(out, true, Made(CAT_NP, t, sc - RPASS_PEN, l.head, l.term, r.term));
  //  }
  //  //NP S/NP => NP: a reduced relative, the relative word left out. the apple you ate => that(the(apple), ...),
  //  //with the implicit that (like the implicit you of commands)
  //  if (l.cat == CAT_NP && r.cat == CAT_SGAP && !Pronoun(l.term)) {  //not him I saw: pronouns take no relative clause
  //    //std::vector<uint32_t> rel = tree.SensesOf("that");
  //    //uint32_t that = 0;
  //    //for (uint32_t s : rel) { for (auto [ti, w] : tree.senses[s].types) { if (wtypes.types[ti].cls == "relative") { that = s; } } }
  //    uint32_t t = MkApp(RelThat(), {l.term, Norm(MkApp(r.term, {l.term}))});
  //    Put(out, true, Made(CAT_NP, t, sc - REDUCED_PEN, l.head, l.term, r.term));
  //  }
  //  //and X => X[conj]
  //  if (l.cat == CAT_CONJ && r.cat != CAT_CONJ && !rc.conj) { Put(out, true, Made(cats.Conj(r.cat), MkApp(l.term, {r.term}), sc, r.head, l.term, r.term)); }
  //  //X X[conj] => X
  //  if (rc.conj && rc.res == l.cat) {
  //    Term rt = terms.Get(r.term);
  //    float pen = Gerund(l.term) != Gerund(rt.args[1]) ? UNLIKE_PEN : 0;  //preparing and the steak: two clauses (the salad needs preparing and the steak needs cooking)
  //    Put(out, true, Made(l.cat, Norm(Coord(l.cat, rt.args[0], l.term, rt.args[1])), sc - pen, l.head, l.term, r.term));
  //  }
  //}

  /******************** AGREEMENT ***********************/
  /* Does subject np agree with the present-tense verb said at token vh (t: the sentence they make)? the dog runs,
     the dogs run, I am, you are. A penalty (AGREE_PEN), not a rule: people say "I loves" and are understood, but
     without punctuation it tells where sentences end (x is two times some number plus one | prove that ...).
     Only a known number is checked: a singular noun, a plural (PLURAL, and), a pronoun */
  //bool Agrees(uint32_t np, uint32_t t, int vh) const { return AgreesAs(Number(np), t, vh); }
  bool Agrees(uint32_t np, uint32_t t, int vh) const { const char n = Number(np); return AgreesAs(n || !Pointing(np) ? n : 's', t, vh); }
  static bool HasClass(uint32_t s, const std::string& c) { return std::ranges::any_of(tree.senses[s].types, [&](const auto& t) { return ClassFits(c, wtypes.types[t.first].cls); }); }
  //That by itself, as who does it, is one thing, whatever a relative that is: that zorp is a zorp, not that it zorps
  static bool Pointing(uint32_t np) {
    const Term& x = terms.Get(np);
    if (x.k != TK::Sym || !x.s || HasClass(x.s, "wh")) { return false; }
    return std::ranges::any_of(tree.WordSenses(syms.Name(x.v), language), [](uint32_t s) { return IsDeterminer(tree.senses[s].node); });
  }
  //The same for a subject of person and number n (Number): who as a question's subject is one (who hits, who hit: past)
  bool AgreesAs(char n, uint32_t t, int vh) const {
    if (vh < 0 || vh >= toks.size() || !Present(t)) { return true; }
    //return Agree(Number(np), Lower(toks[vh]));
    if (std::string v = PresentVerb(t); !v.empty()) {  //the head an adverb (the car almost hit John): the verb's own form
      std::vector<std::string> forms = Forms(v);
      if (!IsIn(Lower(toks[vh]), forms)) {
        for (int i = vh + 1; i < toks.size() && i <= vh + 3; i++) {
          if (IsIn(Lower(toks[i]), forms)) { return Agree(n, Lower(toks[i])); }
        }
        for (int i = vh - 1; i > 0 && i >= vh - 3; i--) {  //the head what comes after it: the dogs runs in the house
          if (IsIn(Lower(toks[i]), forms)) { return Agree(n, Lower(toks[i])); }
        }
      }
    }
    return Agree(n, Lower(toks[vh]));
  }
  //A question word standing for the subject itself (who, what: grammar.txt relative words, bare): it's one (who runs?)
  static bool WhSubject(uint32_t t) {
    Term x = terms.Get(t);
    return x.k == TK::Sym && lex.InRole("relative", syms.Name(x.v));
  }
  static bool HasObject(uint32_t t) {  //PRESENT(see(I, the(garden)))
    Term x = terms.Get(t);
    while (x.k == TK::App && x.args.size() == 2) { x = terms.Get(x.args[1]); }
    return x.k == TK::App && x.args.size() > 2;
  }
  static bool WhWhich(uint32_t t) {  //which two pigs
    Term x = terms.Get(t);
    return x.k == TK::App && x.args.size() == 2 && WhSubject(x.args[0]);
  }
  //A verb's present forms by its lemma (hunt: hunt hunts; be: is are am)
  static std::vector<std::string> Forms(const std::string& v) {
    return lex.PresentForms(v);  //the language's endings and finite forms (grammar.txt, morphology.txt)
    std::vector<std::string> forms = {v, v + "s", v + "es"};
    if (v == "be") { forms = {"is", "are", "am"}; }
    if (v == "have") { forms.push_back("has"); }
    if (v.ends_with("y")) { forms.push_back(v.substr(0, v.size() - 1) + "ies"); }  //carry, carries
    return forms;
  }
  /* A relative clause on np (that(np, clause): mammals that hunt, Eurasia that hunts): does its present verb, found
     after the relative word at token rh by its lemma, agree with np? Picks which noun the clause is on */
  bool RelAgrees(uint32_t np, uint32_t t, int rh) const {
    Term x = terms.Get(t);
    if (x.k != TK::App || x.args.size() != 3 || x.args[1] != np || terms.Get(x.args[0]).k != TK::Sym) { return true; }
    std::string rel = syms.Name(terms.Get(x.args[0]).v);
    //if (rel != "that" && rel != "which" && rel != "who") { return true; }
    if (!lex.InRole("relative", rel)) { return true; }  //grammar.txt
    std::string v = PresentVerb(x.args[2]);
    if (v.empty() || rh < 0) { return true; }
    if (uint32_t ps = PresentSubject(x.args[2]); ps && ps != np) { return true; }  //the man that I love: I loves nothing, the clause's own subject agrees
    std::vector<std::string> forms = Forms(v);
    for (int i = rh + 1; i < toks.size() && i <= rh + 4; i++) {  //that usually hunt: an adverb or two between
      std::string w = Lower(toks[i]);
      if (IsIn(w, forms)) { return Agree(Number(np), w); }
    }
    return true;
  }
  //The lemma of the verb a present clause is said by (usually(in(PRESENT(hunt(x)), packs)) => hunt), "" if none
  static std::string PresentVerb(uint32_t t) {
    Term x = terms.Get(t);
    if (x.k == TK::Lam) { return PresentVerb(x.args[0]); }
    if (x.k != TK::App) { return ""; }
    if (terms.Get(x.args[0]).k == TK::Sym && syms.Name(terms.Get(x.args[0]).v) == "PRESENT") {
      Term c = terms.Get(x.args[1]);
      uint32_t h = c.k == TK::App ? c.args[0] : x.args[1];
      if (terms.Get(h).k != TK::Sym) { return ""; }
      std::string w = syms.Name(terms.Get(h).v);
      return w.ends_with("*") ? "" : w;
    }
    for (int i = 1; i < x.args.size(); i++) { if (IsClauseish(x.args[i])) { if (std::string v = PresentVerb(x.args[i]); !v.empty()) { return v; } } }
    return "";
  }
  //The subject of the present clause in t (almost(PRESENT(hit(the(car), John))) => the(car)), 0 if none
  static uint32_t PresentSubject(uint32_t t) {
    Term x = terms.Get(t);
    if (x.k != TK::App) { return 0; }
    if (terms.Get(x.args[0]).k == TK::Sym && syms.Name(terms.Get(x.args[0]).v) == "PRESENT") {
      Term c = terms.Get(x.args[1]);
      return c.k == TK::App && c.args.size() >= 2 ? c.args[1] : 0;
    }
    return x.args.size() == 2 ? PresentSubject(x.args[1]) : 0;
  }
  static bool IsClauseish(uint32_t t) { return IsApp(t); }
  //Person and number n (Number) with the present verb form w: the dog runs, I am, they are; 0 can't tell: agrees
  static bool Agree(char n, const std::string& w) {
    if (!n) { return true; }
    if (std::getenv("TAI_AGREE")) { std::cerr << "  agree? " << w << " " << n << "\n"; }  //FOR TESTING
    //static const std::set<std::string> modal = {"can", "could", "will", "would", "shall", "should", "may", "might", "must", "was", "were", "had", "did"};
    if (lex.InRole("unmarked", w) || w.ends_with("*")) { return true; }  //grammar.txt: modals, past forms
    if (const auto& ws = lex.JoinedWords(w); !ws.empty()) { return std::ranges::any_of(ws, [&](const std::string& f) { return Agree(n, f); }); }  //'s: is or has
    //if (std::string ps = lex.PersonsOf(w); !ps.empty()) {  //am, is, are, has (grammar.txt finite forms)
    //  if (ps.contains('1') && n == '1') { return true; }
    //  if (ps.contains('3') && n == 's') { return true; }
    //  return ps.contains('*') && n != 's' && !(n == '1' && ps == "*" && false);
    //}
    std::string key = PersonKey(n);
    auto has = [](const std::vector<std::string>& ps, const std::string& k) { return IsIn(k, ps); };
    if (std::vector<std::string> ps = lex.PersonsOf(w); !ps.empty()) {  //am, is, are, has; suis, sommes (grammar.txt finite forms, irregular.txt PRESENT/1)
      if (has(ps, key)) { return true; }
      return has(ps, "*") && key != "3";  //* the others: are (I are passes: n == '1' was never refused)
    }
    if (std::vector<std::string> ps = lex.EndingPersons(w); !ps.empty()) { return n == '?' || has(ps, key); }  //mange 1 3, mangeons 1p (morphology.txt PRESENT/1p)
    //bool s3 = w.size() > 2 && w.ends_with("s") && !w.ends_with("ss") && !w.ends_with("us") && !w.ends_with("is");  //runs, goes (not kiss, focus)
    bool s3 = lex.ThirdSingular(w);  //runs, goes (not kiss, focus): the language's endings
    return n == 's' ? s3 : !s3 || n == '?';
  }
  //The person key of Number's n (finite forms, morphology.txt PRESENT/1p): 1 2 3 singular, 1p 2p 3p plural
  static std::string PersonKey(char n) {
    switch (n) {
      case '1': return "1";
      case '2': return "2";
      case 's': return "3";
      case 'n': return "1p";  //nous (grammar.txt first-plural)
      case 'v': return "2p";  //vous (second-plural)
      default: return "3p";
    }
  }
  //Is the sentence in the present, said by its verb (PRESENT(...), not under a modal or a past)?
  static bool Present(uint32_t t) {
    Term x = terms.Get(t);
    if (x.k == TK::Lam) { return Present(x.args[0]); }  //you see _: a sentence still missing something
    if (x.k != TK::App || terms.Get(x.args[0]).k != TK::Sym) { return false; }
    std::string h = syms.Name(terms.Get(x.args[0]).v);
    if (h == "PRESENT") { return true; }
    //return (h == "not" || h == "QUESTION") && x.args.size() == 2 && Present(x.args[1]);
    if (h == "PAST" || h == "FUTURE") { return false; }
    return x.args.size() == 2 && Present(x.args[1]);  //not, QUESTION, an adverb on the clause (the car almost hit John: past)
  }
  /* A noun phrase's person and number: 's' third singular (the dog, John, some number, it), 'p' plural (the dogs,
     we, John and Mary), '1' I, '2' you (sing or plural: agrees like a plural), 0 can't tell (sheep, a guess) */
  static char Number(uint32_t t) {
    Term x = terms.Get(t);
    if (x.k == TK::Sym) {
      std::string w = syms.Name(x.v);
      //Person and number by the language's words (grammar.txt): I, you, we, people (no plural ending), sheep (either),
      //that (a relative: as its antecedent)
      if (lex.InRole("first-plural", w)) { return 'n'; }  //nous: its own person (French)
      if (lex.InRole("second-plural", w)) { return 'v'; }  //vous
      if (lex.InRole("first", w)) { return '1'; }
      if (lex.InRole("second", w)) { return '2'; }
      if (lex.InRole("plural", w)) { return 'p'; }
      if (lex.InRole("either", w) || lex.InRole("relative", w)) { return 0; }
      if (w.size() == 2 && w[1] == '*' && std::isalpha((unsigned char)w[0])) { return 's'; }  //x*: a letter stands for one number
      if (w.ends_with("*")) { return w.size() > 1 && std::isupper((unsigned char)w[0]) ? 's' : 0; }  //Zach*: a name; zorp*: can't tell
      return x.s ? 's' : 0;
    }
    if (x.k != TK::App || terms.Get(x.args[0]).k != TK::Sym) { return 0; }
    std::string h = syms.Name(terms.Get(x.args[0]).v);
    //if (h == "PLURAL" || h == "and") { return 'p'; }
    //if (h == "plus" || h == "minus" || h == "times") { return 's'; }  //n plus one is one number (n plus one proves: not "prove")
    uint32_t hs = terms.Get(x.args[0]).s, hn = hs ? tree.senses[hs].node : 0;  //by concept (Core.h), not word
    if (h == "QUESTION") { return 's'; }  //what the dog did is bad: an embedded question is one thing (what did the dog see: no "what did the dog" that see)
    if (h == "PLURAL" || (hn && hn == CORE(and_))) { return 'p'; }
    if (hn && (hn == CORE(plus) || hn == CORE(minus_operator) || hn == CORE(times))) { return 's'; }  //n plus one is one number (n plus one proves: not "prove")
    if (notation.IsHead(h)) { return 's'; }  //n² + n (written: Notation.h) too
    if (hn && hn == CORE(or_)) { return Number(x.args.back()); }
    //the(dog), some(number), big(dog), that(dog, ...): the noun inside decides; of(X, Y), a relative: the first
    return x.args.size() >= 2 ? Number(x.args[1]) : 0;
  }

  //Is t a gerund (GERUND(preparing(_))), or several joined?
  static bool Gerund(uint32_t t) {
    Term x = terms.Get(t);
    return x.k == TK::App && terms.Get(x.args[0]).k == TK::Sym && syms.Name(terms.Get(x.args[0]).v) == "GERUND";
  }

  /* A final ? marks the whole sentence, so it's taken off and applied to the result: a statement becomes a
     question (you ate? => QUESTION(PAST(eat(you)))), a question stays one. Inside, it could attach to an embedded
     clause (what did you say you ate ?: QUESTION on "you ate") */
  //Commas (Tokenize keeps them) come out as pauses before the next token: if x is divisible by two, x is even
  Result Parse(const std::vector<std::string>& in) {
    std::vector<std::string> t;
    tree.goes.clear();
    pauses.clear();
    stops.clear();
    bool pausing = false;
    for (const std::string& w : in) {
      //if (w == ",") { pausing = !t.empty(); continue; }
      if (lex.InRole("comma", w)) { pausing = !t.empty(); continue; }  //grammar.txt comma
      t.push_back(w);
      pauses.push_back(pausing);
      pausing = false;
    }
    //return ParseToks(t);
    Result r = ParseToks(t);
    if (!r.Full() && !loose && std::ranges::any_of(std::views::iota(0, (int)t.size()), [&](int k) { return k < chart.size() && k + 1 < chart[k].size() && std::ranges::any_of(chart[k][k + 1], [](const Item& it) { return it.cat == CAT_CONJ; }); })) {
      loose = true;  //a dog a cat and a man ran: a list said with no pauses
      if (Result l = ParseToks(t); l.Full()) { r = l; }
      loose = false;
    }
    //for (uint32_t& p : r.pieces) { p = Settle(p); }  //one meaning however it was put (gave Mary a book, took down the book)
    if (r.pieces.size() == 1 && !toks.empty() && lex.InRole("existential", Lower(toks[0]))) { r.pieces[0] = Presented(r.pieces[0], IsIn("?", toks)); }
    for (uint32_t& p : r.pieces) { p = Meant(Settle(p)); }  //one meaning however it was put (gave Mary a book, took down the book; can you sit?)
    return r;
  }

  /******************** SETTLING ***********************/
  /* Wordings of one meaning made one term (Flavor.h: how they were said is their flavor, not their content):
       DATIVE(x)                     the dative role's preposition (grammar.txt dative: to): gave Mary a book reads as
                                     give(John, a(book), to(Mary)), as gave a book to Mary does (types.txt action.shift)
       down(PAST(take(she)), o)      a particle its verb takes (the dictionary's particles: taking: down) before the
                                     object: down(PAST(take(she, o))), as took the book down reads
     //PROBLEM: a guessed verb (blew*) has no particles known: blew down the house stays a place (down the house)
     //(done: a guessed verb, or one looked up with none listed, takes grammar.txt's particles-guessed, the
     //particles most verbs take: blew down the house)
     //PROBLEM: a known verb heard with a particle after its object (pushed the door open) doesn't learn it takes it
     //(done: World::LearnParticle)
     //PROBLEM: a verb that learned a particle takes it before any object (ran down the hill: the hill run down) (done:
     //a verb of moving takes a particle before an object only when the object is known and no place) */
  //Concept n as its word in a meaning (being: be), 0 if the language has none
  static uint32_t WordOfNode(uint32_t n) {
    uint32_t s = tree.WordFor(n, language);
    return s ? SenseWord(s) : 0;
  }
  //Is t a noun phrase with the indefinite article (a lovely day)?
  static bool IsIndefinite(uint32_t t) {
    Term x = terms.Get(t);
    return x.k == TK::App && x.args.size() == 2 && NodeOfSym(x.args[0]) == CORE(a);
  }
  //Is t a tensed clause (PRESENT(x), PAST(x))?
  static bool IsTense(uint32_t t) {
    Term x = terms.Get(t);
    if (x.k != TK::App || x.args.size() != 2 || terms.Get(x.args[0]).k != TK::Sym || terms.Get(x.args[0]).s) { return false; }
    std::string n = syms.Name(terms.Get(x.args[0]).v);
    return n == "PRESENT" || n == "PAST";
  }
  /******************** IDIOMS ***********************/
  /* Constructions made of words the grammar reads anyway (Construct.h idiom): each row is read once, its slots standing
     for themselves, to what it says word by word (il y a [x]: there(PRESENT(having(il, x)))); whatever settles to that is
     what the construction means. A tense inside it stands for any tense, not or adverb there (il n'y avait pas), which go
     where the meaning has its #; those around it stay around */
  struct IdiomRule { uint32_t from = 0, to = 0; };
  static inline std::vector<IdiomRule> idiomRules;
  static const std::vector<IdiomRule>& Idioms() {
    //static std::vector<IdiomRule> rules;
    std::vector<IdiomRule>& rules = idiomRules;
    static int gen = -1;
    static uint64_t dict = 0;
    static bool busy = false;
    if (busy || (gen == lex.cons.gen && dict == tree.gen.v)) { return rules; }
    busy = true;  //reading a row settles it: with no idioms yet
    Hold whole;
    rules.clear();
    std::vector<IdiomRule> made;
    for (const Construction& c : lex.cons.all) {
      if (!c.idiom) { continue; }
      std::vector<std::string> toks;
      for (const Construction::Part& p : c.parts) { toks.push_back(p.word.empty() ? Constructions::SlotTok(p.slot, p.kind) : p.head ? Constructions::HeadTok(p.word) : p.word); }
      Context none;
      Parser p;
      p.base = &none;
      Result r = p.ParseToks(toks);
      if (!r.Full()) { std::cerr << "constructions: no reading word by word: " << c.line << "\n"; continue; }
      uint32_t t = Settle(r.pieces[0]);
      if (uint32_t in = TagArg(t, "PRESENT")) { t = in; }
      made.push_back({t, c.meaning});
    }
    rules = made;
    gen = lex.cons.gen;
    dict = tree.gen.v;
    busy = false;
    return rules;
  }
  struct Bound { std::map<std::string, uint32_t> slot; std::vector<uint32_t> chain; };  //chain: what stood where the pattern has a tense, outermost first
  static bool SameSym(uint32_t p, uint32_t t) {
    Term a = terms.Get(p), b = terms.Get(t);
    if (a.k != TK::Sym || b.k != TK::Sym) { return false; }
    if (uint32_t n = Constructions::ConceptOf(p)) { return NodeOfSym(t) == n; }
    return a.v == b.v || (a.s && a.s == b.s);
  }
  //The clause's subject: eat(_, apple) under its phrases and not: _, 0 if it isn't one
  static uint32_t DoerOf(uint32_t t) {
    Term x = terms.Get(t);
    if (x.k != TK::App) { return 0; }
    uint32_t n = NodeOfSym(x.args[0]), b = n ? tree.BranchNode(n) : 0;
    if (n && b != CORE(action)) { return DoerOf(x.args[1]); }  //not(...), to(go(_), house), can(...)
    if (!n && x.args.size() == 2 && IsApp(x.args[1])) { if (uint32_t d = DoerOf(x.args[1])) { return d; } }  //PROGRESSIVE(...)
    return x.args[1];
  }
  static bool Fills(uint32_t p, uint32_t t, Bound& b) {
    if (std::string s = Constructions::SlotOf(p); !s.empty()) {
      auto [it, fresh] = b.slot.insert({s, t});
      return fresh || it->second == t;
    }
    Term x = terms.Get(p), y = terms.Get(t);
    if (x.k == TK::Sym) { return SameSym(p, t); }
    if (x.k != TK::App) { return p == t; }
    if (std::string s = Constructions::SlotOf(x.args[0]); !s.empty() && x.args.size() == 2) {  //an action with its doer
      uint32_t d = DoerOf(t);
      return d && Fills(x.args[1], d, b) && b.slot.insert({s, t}).second;
    }
    if (uint32_t in = TagArg(p, "PRESENT")) {
      Bound was = b;
      for (uint32_t u = t;;) {
        Bound got = b;
        if (Fills(in, u, got)) { b = got; return true; }
        Term c = terms.Get(u);
        if (c.k != TK::App || c.args.size() != 2 || !IsApp(c.args[1])) { b = was; return false; }
        b.chain.push_back(c.args[0]);
        u = c.args[1];
      }
    }
    if (y.k != TK::App || y.args.size() != x.args.size()) { return false; }
    for (int i = 0; i < x.args.size(); i++) { if (!Fills(x.args[i], y.args[i], b)) { return false; } }
    return true;
  }
  static uint32_t Filled(uint32_t m, const Bound& b) {  //a meaning with its slots filled
    if (std::string s = Constructions::SlotOf(m); !s.empty()) { return b.slot.at(s); }
    Term x = terms.Get(m);
    if (x.k == TK::Sym) { return Constructions::Words(m); }
    if (x.k != TK::App) { return m; }
    if (std::string s = Constructions::SlotOf(x.args[0]); !s.empty()) { return b.slot.at(s); }
    if (terms.Get(x.args[0]).v == HASH && terms.Get(x.args[0]).k == TK::Sym) {
      uint32_t in = Filled(x.args[1], b);
      for (int i = (int)b.chain.size() - 1; i >= 0; i--) { in = MkApp(b.chain[i], {in}); }
      return in;
    }
    std::vector<uint32_t> a;
    for (int i = 1; i < x.args.size(); i++) { a.push_back(Filled(x.args[i], b)); }
    return MkApp(Filled(x.args[0], b), a);
  }
  //It is good to help people: helping them, whoever does
  static uint32_t Unsaid1(uint32_t t) {
    const Term x = terms.Get(t), g = x.k == TK::App && x.args.size() == 3 && NodeOfSym(x.args[0]) == CORE(being) ? terms.Get(x.args[1]) : Term{};
    if (g.k != TK::App || g.args.size() != 2 || !IsTagged(x.args[1], "GERUND", 1)) { return t; }
    const Term v = terms.Get(g.args[1]);
    if (v.k != TK::App || v.args.size() < 2 || NodeOfSym(v.args[1]) != CORE(it)) { return t; }
    std::vector<uint32_t> a(v.args.begin() + 1, v.args.end());
    a[0] = MkSym(SYM_GAP);
    return MkApp(x.args[0], {MkApp(g.args[0], {MkApp(v.args[0], a)}), x.args[2]});
  }
  //Is it bad to steal? to(QUESTION(PRESENT(be(it, bad))), steal(_)) => QUESTION(PRESENT(be(GERUND(steal(_)), bad))), else 0
  static uint32_t GoodTo(uint32_t q, uint32_t v) {
    const uint32_t in = terms.Get(q).args[1];
    const Term t = terms.Get(in), be = t.k == TK::App && t.args.size() == 2 ? terms.Get(t.args[1]) : Term{}, c = terms.Get(v);
    if (be.k != TK::App || be.args.size() != 3 || NodeOfSym(be.args[0]) != CORE(being) || NodeOfSym(be.args[1]) != CORE(it) || !NodeOfSym(be.args[2]) || !IsAdjective(NodeOfSym(be.args[2]))) { return 0; }
    if (c.k != TK::App || c.args.size() < 2 || !NodeOfSym(c.args[0]) || !tree.IsVerbConcept(NodeOfSym(c.args[0]))) { return 0; }
    return MkApp(terms.Get(q).args[0], {MkApp(t.args[0], {Unsaid1(MkApp(be.args[0], {MkApp(MkSym(SYM_GERUND), {v}), be.args[2]}))})});
  }
  //A page part is of what: what has a page (the two nouns aren't one thing). 0 if it isn't such
  static uint32_t Halved(uint32_t who, uint32_t p) {
    const Term w = terms.Get(who), o = terms.Get(p);
    const Term n = w.k == TK::App && w.args.size() == 2 ? terms.Get(w.args[1]) : Term{};
    if (n.k != TK::Sym || o.k != TK::App || o.args.size() != 2 || NodeOfSym(o.args[0]) != CORE(of)) { return 0; }
    const std::string s = syms.Name(n.v), end = " " + syms.Name(terms.Get(WordOfNode(CORE(part))).v);
    if (!s.ends_with(end) || s.size() == end.size()) { return 0; }
    const std::string word = s.substr(0, s.size() - end.size());
    std::string err;
    const uint32_t k = tree.Find(word, err);
    const uint32_t named = k ? ConceptOf(k) : MkSym(syms.Get(word + "*"));  //a word not known is written so
    return MkApp(ConceptOf(CORE(having)), {o.args[1], MkApp(w.args[0], {named})});
  }
  //of(part, x): x; else 0
  static uint32_t PartOfIt(uint32_t t) {
    const Term x = terms.Get(t);
    return x.k == TK::App && x.args.size() == 3 && NodeOfSym(x.args[0]) == CORE(of) && NodeOfSym(x.args[1]) == CORE(part) ? x.args[2] : 0;
  }
  //not(PAST(x)) => PAST(not(x)), PAST(x) => itself; 0 if t has no tense of its own
  static uint32_t TensedIn(uint32_t t) {
    const Term x = terms.Get(t);
    if (x.k != TK::App || x.args.size() != 2) { return 0; }
    for (const char* g : {"PRESENT", "PAST", "FUTURE"}) { if (IsTagged(t, g, 1)) { return t; } }
    const uint32_t in = NodeOfSym(x.args[0]) == CORE(not_) ? TensedIn(x.args[1]) : 0;
    return in ? MkApp(terms.Get(in).args[0], {MkApp(x.args[0], {terms.Get(in).args[1]})}) : 0;
  }
  static uint32_t Idiom(uint32_t t) {
    const std::vector<IdiomRule>& rules = Idioms();
    if (rules.empty()) { return 0; }
    Term x = terms.Get(t);
    uint32_t no = 0;
    if (x.args.size() == 3 && NodeOfSym(x.args[0]) == CORE(being)) {  //it is not necessary: the not on the adjective is on the whole
      Term y = terms.Get(x.args[2]);
      if (y.k == TK::App && y.args.size() == 2 && NodeOfSym(y.args[0]) == CORE(not_)) { no = y.args[0]; t = MkApp(x.args[0], {x.args[1], y.args[1]}); }
    }
    for (const IdiomRule& r : rules) {
      Bound b;
      if (!Fills(r.from, t, b)) { continue; }
      uint32_t m = Unsaid1(Settle(Filled(r.to, b)));
      if (terms.Get(m).args.size() == 3 && NodeOfSym(terms.Get(m).args[0]) == CORE(being) && IsTagged(terms.Get(m).args[1], "GERUND", 1)) { return MkApp(MkTag("PRESENT"), {no ? MkApp(no, {m}) : m}); }  //it is good to help: now, as anything is
      return no ? MkApp(no, {m}) : m;
    }
    return 0;
  }

  /******************** OBLIGATION ***********************/
  /* One meaning for the ways of saying something must be: must(X), with a tense only where it isn't now, and what isn't
     said to be anyone's with its doer left out:
       he has to eat, il a à manger (constructions.txt)                      must(eat(he))
       he had to eat, il devait manger (grammar.txt modal must PAST)         PAST(must(eat(he)))
       it is necessary to eat, il faut manger                                must(eat(_))
       it is necessary that you eat, il faut que tu manges                   must(eat(you))
     He does not have to eat is not(must(eat(he))), he must not eat must(not(eat(he))). A language that says not around
     its verb (grammar.txt negation-after) says both the second way for every modal (il ne doit pas manger, il ne faut pas
     manger, il ne peut pas nager), and the first only by having to or being necessary. A verb's own conditional
     (il mangerait) is would(X). 0: none of these */
  static uint32_t TagArg(uint32_t t, const char* tag) {  //x of tag(x), else 0
    Term x = terms.Get(t);
    if (x.k != TK::App || x.args.size() != 2) { return 0; }
    Term h = terms.Get(x.args[0]);
    return h.k == TK::Sym && !h.s && syms.Name(h.v) == tag ? x.args[1] : 0;
  }
  static bool ModalHead(uint32_t t) {
    Term x = terms.Get(t);
    if (x.k != TK::App || x.args.size() != 2) { return false; }
    Term h = terms.Get(x.args[0]);
    if (h.k != TK::Sym || !h.s) { return false; }
    for (auto [ti, w] : tree.senses[h.s].types) { if (wtypes.types[ti].cls == "modal") { return true; } }
    return false;
  }
  static bool NotNeeded(uint32_t t) {  //having to, being necessary: a not on it is on the need (as heard, before it's settled: Construct.h whole)
    for (Term x = terms.Get(t); x.k == TK::App; x = terms.Get(t)) {
      Term h = terms.Get(x.args[0]);
      if ((h.k == TK::Sym && !h.s && syms.Name(h.v) == "WHOLE")) { return true; }
      if (x.args.size() == 2) { t = x.args[1]; }
      else if (x.args.size() == 3 && NodeOfSym(x.args[0]) == CORE(being)) { t = x.args[2]; }
      else { return false; }
    }
    return false;
  }
  //Concept n's word in the language read, else its key (would has no French word)
  static uint32_t ConceptOf(uint32_t n) { uint32_t w = WordOfNode(n), s = w || !n ? 0 : tree.nodes[n].name; return w || !s ? w : SenseWord(s); }
  static uint32_t Oblige(const Term& x, uint32_t h, const std::string& tag, const std::vector<uint32_t>& a) {
    auto plain = [](uint32_t u) { uint32_t in = TagArg(u, "PRESENT"); return in ? in : u; };
    auto is = [](uint32_t u) { Term y = terms.Get(u); return y.k == TK::App && y.args.size() == 2 && NodeOfSym(y.args[0]) == CORE(must); };
    auto denied = [&](uint32_t u) { Term y = terms.Get(u); return y.k == TK::App && y.args.size() == 2 && NodeOfSym(y.args[0]) == CORE(not_) && is(y.args[1]); };
    if (a.size() == 1 && tag == "WHOLE") { return a[0]; }
    if (a.size() == 1 && NodeOfSym(h) == CORE(must) && plain(a[0]) != a[0]) { return MkApp(h, {plain(a[0])}); }  //it is necessary that you eat
    if (a.size() == 1 && tag == "CONDITIONAL") { return MkApp(ConceptOf(CORE(would)), {a[0]}); }
    if (a.size() == 1 && tag == "PRESENT" && (is(a[0]) || denied(a[0]))) { return a[0]; }
    if (a.size() == 1 && tag == "PROGRESSIVE" && (is(a[0]) || denied(a[0]))) { return a[0]; }  //il fallait: PAST(PROGRESSIVE(...))
    //if (a.size() == 2 && NodeOfSym(h) == CORE(being) && (NodeOfSym(a[0]) == CORE(it) || NodeOfSym(a[0]) == CORE(him))) {  //it is (not) necessary to eat
    //  Term y = terms.Get(a[1]);
    //  if (y.k == TK::App && y.args.size() == 2 && NodeOfSym(y.args[0]) == CORE(necessary)) { return MkApp(ConceptOf(CORE(must)), {plain(y.args[1])}); }
    //  Term n = y.k == TK::App && y.args.size() == 2 && NodeOfSym(y.args[0]) == CORE(not_) ? terms.Get(y.args[1]) : Term{};
    //  if (n.k == TK::App && n.args.size() == 2 && NodeOfSym(n.args[0]) == CORE(necessary)) { return MkApp(y.args[0], {MkApp(ConceptOf(CORE(must)), {plain(n.args[1])})}); }
    //}
    if (a.size() == 1 && NodeOfSym(h) == CORE(not_)) {
      bool need = NotNeeded(x.args[1]);
      Term c = terms.Get(a[0]);
      if (need && IsTense(a[0]) && is(c.args[1])) { return MkApp(c.args[0], {MkApp(h, {c.args[1]})}); }  //he didn't have to: PAST(not(must(...)))
      if (!need && !lex.Role("negation-after").empty() && ModalHead(a[0])) { return MkApp(c.args[0], {MkApp(h, {c.args[1]})}); }
    }
    return 0;
  }
  /* What the imparfait says of c, a clause under PAST: PROGRESSIVE(x) as read is x where x is a state (grammar.txt
     imperfect-states: il voulait une pomme) or already perfect (il avait mangé); through not and adverbs */
  static uint32_t Unprogressed(uint32_t c) {
    Term x = terms.Get(c);
    if (x.k != TK::App) { return c; }
    if (x.args.size() == 2 && syms.Name(terms.Get(x.args[0]).v) == "PROGRESSIVE" && terms.Get(x.args[0]).k == TK::Sym) {
      uint32_t v = x.args[1];
      Term y = terms.Get(v);
      while (y.k == TK::App && y.args.size() == 2 && terms.Get(y.args[0]).k == TK::Sym && NodeOfSym(y.args[0]) && IsAdverb(NodeOfSym(y.args[0]))) { y = terms.Get(y.args[1]); }
      if (y.k != TK::App || terms.Get(y.args[0]).k != TK::Sym) { return c; }
      if (syms.Name(terms.Get(y.args[0]).v) == "PERFECT") { return v; }
      uint32_t s = terms.Get(y.args[0]).s;
      return s && lex.InRole("imperfect-states", Lower(tree.Spell(s))) ? v : c;
    }
    if (x.args.size() == 2 && NodeOfSym(x.args[0]) && IsAdverb(NodeOfSym(x.args[0]))) { return MkApp(x.args[0], {Unprogressed(x.args[1])}); }
    return c;
  }
  /******************** PROSPECT ***********************/
  /* What's about to be, or meant to be: he is going to eat, il va manger => PRESENT(PROSPECTIVE(eat(he))), nearer than he
     will eat (FUTURE); he was going to eat, il allait manger => PAST(PROSPECTIVE(eat(he))): was about to, whether or not
     he did. The going is no going, and nothing's going on yet, so the be ... -ing it's said with is not kept
     (constructions.txt, Speak's grammar.txt prospective). A not is on all of it: he is not going to eat */
  static bool Prospective(uint32_t t) {  //through not and adverbs
    Term x = terms.Get(t);
    if (x.k != TK::App || x.args.size() != 2 || terms.Get(x.args[0]).k != TK::Sym) { return false; }
    uint32_t n = NodeOfSym(x.args[0]);
    if (!n) { return syms.Name(terms.Get(x.args[0]).v) == "PROSPECTIVE"; }
    return (n == CORE(not_) || IsAdverb(n)) && Prospective(x.args[1]);
  }
  /* There was a dog barking: what a thing no one's spoken of yet was doing, a dog was barking (there said first brings it in, and its be
     comes before it as a question's does: QUESTION(PAST(PROGRESSIVE(there(bark(a(dog))))))); asked: whether the voice rose */
  static uint32_t Presented(uint32_t t, bool asked) {
    const Term q = terms.Get(t);
    if (q.k != TK::App || q.args.size() != 2 || q.args[0] != MkTag("QUESTION")) { return t; }
    std::vector<uint32_t> tags;
    uint32_t in = q.args[1];
    for (;;) {
      const Term x = terms.Get(in), h = x.k == TK::App ? terms.Get(x.args[0]) : Term();
      if (x.k != TK::App || x.args.size() != 2 || h.k != TK::Sym) { return t; }
      const bool there = h.s ? lex.InRole("existential", Lower(tree.Spell(h.s))) : lex.InRole("existential", Lower(syms.Name(h.v)));
      if (there && tags.empty()) { return t; }
      in = x.args[1];
      if (there) { break; }
      if (h.s) { return t; }
      tags.push_back(x.args[0]);
    }
    for (size_t i = tags.size(); i-- > 0;) { in = MkApp(tags[i], {in}); }
    return asked ? MkApp(q.args[0], {in}) : in;
  }
  /* what was [John's house made] of?: the same as what was the house made of. in: PAST(be(that(x, make(_, x)), of(what))), the made of a
     relative clause with no word of its own; of(QUESTION(PAST(make(_, x))), what). 0 if in is no such thing */
  static uint32_t MadeOfWhat(uint32_t in) {
    const Term tn = terms.Get(in), be = tn.k == TK::App && tn.args.size() == 2 ? terms.Get(tn.args[1]) : Term{};
    if (be.k != TK::App || be.args.size() != 3 || HeadNode1(be.args[0]) != CORE(being)) { return 0; }
    const Term rel = terms.Get(be.args[1]), p = terms.Get(be.args[2]);
    if (rel.k != TK::App || rel.args.size() != 3 || p.k != TK::App || p.args.size() != 2) { return 0; }
    const Term w = terms.Get(p.args[1]), v = terms.Get(rel.args[2]);
    if (w.k != TK::Sym || HeadNode1(p.args[1]) != CORE(what) || HeadNode1(p.args[0]) != CORE(of)) { return 0; }
    if (v.k != TK::App || v.args.size() != 3 || v.args[2] != rel.args[1] || terms.Get(v.args[1]).v != SYM_GAP) { return 0; }
    return MkApp(p.args[0], {MkApp(MkTag("QUESTION"), {MkApp(tn.args[0], {rel.args[2]})}), p.args[1]});
  }
  static uint32_t HeadNode1(uint32_t t) { const Term x = terms.Get(t); return x.k == TK::Sym && x.s ? tree.senses[x.s].node : 0; }
  //Is t tag(...) of n arguments?
  static bool IsTagged(uint32_t t, const char* tag, size_t n) {
    const Term x = terms.Get(t), h = x.k == TK::App ? terms.Get(x.args[0]) : Term{};
    return x.k == TK::App && x.args.size() == n + 1 && h.k == TK::Sym && !h.s && syms.Name(h.v) == tag;
  }
  static uint32_t Settle(uint32_t t) { return Placed(Unhoisted(Amounted(Settle1(t)))); }
  /* AMOUNTED: by how much is said of the comparison, wherever it was put: slightly(Tom is older), than(more patient, Ann)(much) and older(a(little)) are
     than(COMPARATIVE(old)(slightly), Ann), as much older is */
  static bool TypedAs(uint32_t t, const char* type) {
    const Term h = terms.Get(t);
    return h.k == TK::Sym && h.s && std::ranges::any_of(tree.senses[h.s].types, [&](const auto& y) { return wtypes.types[y.first].name == type; });
  }
  //a(little): the word a little, if there is one that's an amount; else w
  static uint32_t AmountWord(uint32_t w) {
    const Term x = terms.Get(w);
    if (x.k != TK::App || x.args.size() != 2 || NodeOfSym(x.args[0]) != CORE(a) || terms.Get(x.args[1]).k != TK::Sym) { return w; }
    std::string s = TermStr(x.args[1]);
    Unstar(s);
    for (uint32_t i : tree.WordSenses(TermStr(x.args[0]) + " " + s, language)) { if (TypedAs(SenseWord(i), "adverb.amount")) { return SenseWord(i); } }
    return w;
  }
  static uint32_t Amounted(uint32_t t) {
    const Term x = terms.Get(t);
    if (x.k != TK::App) { return t; }
    const auto more = [](uint32_t m) { return IsTagged(m, "COMPARATIVE", 1); };
    if (x.args.size() == 2) {
      const Term h = terms.Get(x.args[0]);
      if (h.k == TK::App && h.args.size() == 3 && NodeOfSym(h.args[0]) == CORE(than) && more(h.args[1])) { return MkApp(h.args[0], {MkApp(h.args[1], {AmountWord(x.args[1])}), h.args[2]}); }  //much more patient than Ann
      if (more(x.args[0])) { const uint32_t w = AmountWord(x.args[1]); return w == x.args[1] ? t : MkApp(x.args[0], {w}); }  //a little older
      if (TypedAs(x.args[0], "adverb.amount")) {  //slightly, of the whole clause
        std::function<uint32_t(uint32_t)> put = [&](uint32_t u) -> uint32_t {
          const Term c = terms.Get(u);
          if (c.k != TK::App) { return 0; }
          if (c.args.size() == 3 && NodeOfSym(c.args[0]) == CORE(than) && more(c.args[1])) { return MkApp(c.args[0], {MkApp(c.args[1], {x.args[0]}), c.args[2]}); }
          const bool be = c.args.size() == 3 && NodeOfSym(c.args[0]) == CORE(being), tag = c.args.size() == 2 && !terms.Get(c.args[0]).s && terms.Get(c.args[0]).k == TK::Sym;
          const uint32_t in = be || tag ? put(c.args.back()) : 0;
          return !in ? 0 : be ? MkApp(c.args[0], {c.args[1], in}) : MkApp(c.args[0], {in});
        };
        if (const uint32_t r = put(x.args[1])) { return r; }
      }
    }
    std::vector<uint32_t> ys;
    bool same = true;
    for (size_t i = 1; i < x.args.size(); i++) { ys.push_back(Amounted(x.args[i])); same &= ys.back() == x.args[i]; }
    return same ? t : MkApp(x.args[0], ys);
  }
  /* PLACED: of two doings one word says, one only ever somewhere (the dictionary's placed: lying on the rug), which is meant goes by whether a place
     is said (a preposition that asks where, where?): lie on the rug, lie to Tom. A past form that's only the other's says it already (he lied
     in the garden) */
  static uint32_t Placed(uint32_t t, bool at = false, bool shown = false, bool asked = false) {
    const Term x = terms.Get(t);
    if (x.k != TK::App) { return t; }
    const Term h = terms.Get(x.args[0]);
    const uint32_t n = NodeOfSym(x.args[0]);
    const std::string tag = h.k == TK::Sym && !h.s ? syms.Name(h.v) : "";
    if (n == CORE(where)) { at = true; }
    if (n && IsPreposition(n) && tree.PropOf(n, "asks")) { at = true; }
    if (h.k == TK::Sym && h.s && std::ranges::any_of(tree.senses[h.s].types, [](const auto& y) { return wtypes.types[y.first].name == "adverb.particle"; })) { at = true; }  //lie down
    if (tag == "QUESTION") { asked = true; }
    if (tag == "PAST" || tag == "PERFECT") { shown = !asked; }
    if (tag == "PROGRESSIVE" || n == CORE(not_) || tag == "PROSPECTIVE") { shown = false; }
    uint32_t head = x.args[0];
    if (n && !shown && h.k == TK::Sym && h.s && tree.IsVerbConcept(n) && at != tree.Flag(n, "placed")) {
      const Sense& own = tree.senses[h.s];
      for (uint32_t s : tree.WordSenses(syms.Name(own.sym), language)) {
        const uint32_t o = tree.senses[s].node;
        if (o != n && o && tree.IsVerbConcept(o) && tree.Flag(o, "placed") == at && (tree.Flag(o, "placed") || tree.Flag(n, "placed"))) { head = SenseWord(s); break; }
      }
    }
    bool same = head == x.args[0];
    std::vector<uint32_t> ys;
    for (size_t i = 1; i < x.args.size(); i++) { ys.push_back(Placed(x.args[i], at, shown, asked)); same &= ys.back() == x.args[i]; }
    return same ? t : MkApp(head, ys);
  }
  //that(n, ATTRIBUTIVE(c)): c, else 0
  static uint32_t AttributeOf(uint32_t t) {
    const Term x = terms.Get(t);
    return x.k == TK::App && x.args.size() == 3 && IsTagged(x.args[2], "ATTRIBUTIVE", 1) ? terms.Get(x.args[2]).args[1] : 0;
  }
  //All that's round the noun is inside: that(a(leg), PRESENT(break(_, a(leg))))
  static uint32_t Unhoisted(uint32_t t) {
    const uint32_t c = AttributeOf(t);
    return c ? MkApp(terms.Get(t).args[0], {terms.Get(t).args[1], c}) : t;
  }
  //h on a noun with such a word: a(that(leg, ATTRIBUTIVE(...))) => that(a(leg), ATTRIBUTIVE(...)), said of a(leg); 0 if h isn't a noun's (with, not)
  static uint32_t Hoisted(uint32_t h, const Term& hx, const std::vector<uint32_t>& a) {
    const uint32_t c = a.empty() ? 0 : AttributeOf(a.back());
    if (!c) { return 0; }
    const uint32_t n = NodeOfSym(h);
    const std::string tag = hx.k == TK::Sym && !hx.s ? syms.Name(hx.v) : "";
    const bool on = a.size() == 2 ? tag == "POSSESSIVE" : a.size() == 1 && (hx.k == TK::App || tag == "PLURAL" || (n && (IsDeterminer(n) || IsAdjective(n))) || (!n && tag != "" && (std::isdigit((unsigned char)tag[0]) || std::islower((unsigned char)tag[0]))));
    if (!on) { return 0; }
    const uint32_t in = terms.Get(a.back()).args[1];
    std::vector<uint32_t> as = a;
    as.back() = in;
    const uint32_t whole = MkApp(h, as);
    const auto put = [&](auto&& me, uint32_t t) -> uint32_t {
      if (t == in) { return whole; }
      const Term x = terms.Get(t);
      if (x.k != TK::App) { return t; }
      std::vector<uint32_t> ys;
      for (size_t i = 1; i < x.args.size(); i++) { ys.push_back(me(me, x.args[i])); }
      return MkApp(x.args[0], ys);
    };
    return MkApp(terms.Get(a.back()).args[0], {whole, MkApp(MkTag("ATTRIBUTIVE"), {put(put, c)})});
  }
  static uint32_t Settle1(uint32_t t, bool verb = false) {  //verb: t is what's tensed, a guessed word its verb (the frozen lake melted), not a quality
    Term x = terms.Get(t);
    if (x.k != TK::App) { return t; }
    std::vector<uint32_t> a;
    const Term h0 = terms.Get(x.args[0]);
    const std::string t0 = h0.k == TK::Sym && !h0.s ? syms.Name(h0.v) : "";
    const bool tensed = ClauseTagName(t0) || t0 == "PROGRESSIVE" || t0 == "PERFECT" || t0 == "GERUND" || t0 == "PROSPECTIVE" || (verb && NodeOfSym(x.args[0]) == CORE(not_));
    for (int i = 1; i < x.args.size(); i++) { a.push_back(Settle1(x.args[i], tensed)); }
    if (AttributeOf(t)) { return MkApp(x.args[0], a); }
    if (const uint32_t up = verb && t0.contains('*') ? 0 : Hoisted(x.args[0], terms.Get(x.args[0]), a)) { return up; }
    for (uint32_t& y : a) { y = Unhoisted(y); }
    uint32_t h = Settle(x.args[0]);
    Term hx = terms.Get(h);
    if (hx.k == TK::Sym && !hx.s && syms.Name(hx.v) == "DATIVE" && a.size() == 1) {  //the dative's preposition
      std::string dw = lex.RoleWord("dative");
      for (uint32_t s : dw.empty() ? std::vector<uint32_t>{} : tree.WordSenses(dw, language)) {
        if (IsPreposition(tree.senses[s].node)) { return MkApp(MkWord(syms.Get(dw), s), a); }
      }
    }
    if (NodeOfSym(h) == CORE(if_) && a.size() == 2) {  //if x is even, then y is odd: then adds nothing
      const Term c = terms.Get(a[0]);
      if (c.k == TK::App && c.args.size() == 2 && NodeOfSym(c.args[0]) == CORE(then)) { a[0] = c.args[1]; }
    }
    std::string tag = hx.k == TK::Sym && !hx.s ? syms.Name(hx.v) : "";
    if (tag == "QUESTION" && a.size() == 1) { if (const uint32_t q = MadeOfWhat(a[0])) { return q; } }
    if (const Term y = a.size() == 1 ? terms.Get(a[0]) : Term{}; y.k == TK::App && y.args.size() == 3 && NodeOfSym(y.args[0]) == CORE(of) && IsTagged(y.args[1], "PLURAL", 1) && NodeOfSym(terms.Get(y.args[1]).args[1]) == CORE(kind) && !IsTagged(t, "QUESTION", 1)) {
      return MkApp(y.args[0], {MkApp(h, {y.args[1]}), y.args[2]});  //how many kinds of cups, two kinds of cups: so many kinds, of them
    }
    if (const uint32_t o = a.size() == 2 && NodeOfSym(h) == CORE(being) ? Halved(a[0], a[1]) : 0) { return o; }  //what is a page part of?
    if (a.size() == 2 && NodeOfSym(h) == CORE(being)) { if (const uint32_t o = PartOfIt(a[1])) { return MkApp(ConceptOf(CORE(having)), {o, a[0]}); } }  //a wheel is part of a car: a car has one
    if (tag == "PRESENT" && a.size() == 1) { if (const uint32_t c = TensedIn(a[0])) { return c; } }  //it is true that she left: she left
    if (a.size() == 2 && hx.k == TK::Sym && lex.InRole("infinitive", hx.s ? tree.Spell(hx.s) : syms.Name(hx.v)) && IsTagged(a[0], "QUESTION", 1)) { if (const uint32_t q = GoodTo(a[0], a[1])) { return q; } }
    if (a.size() == 2 && hx.s && IsPreposition(NodeOfSym(h)) && terms.Get(a[0]).k == TK::Sym) {  //somewhere in the house, either in the house or ...: in it
      std::string w = terms.Get(a[0]).s ? tree.Spell(terms.Get(a[0]).s) : syms.Name(terms.Get(a[0]).v);
      Unstar(w);
      if (lex.InRole("place-unsaid", w)) { return MkApp(h, {a[1]}); }
    }
    if (hx.s && NodeOfSym(h) == CORE(than) && a.size() == 2 && IsTagged(a[0], "QUESTION", 1)) {  //how much older is Ann than Sue? what she is than Sue
      const uint32_t q = a[0], in = terms.Get(q).args[1], c = IsTagged(in, "PRESENT", 1) || IsTagged(in, "PAST", 1) ? terms.Get(in).args[1] : 0;
      const Term be = c ? terms.Get(c) : Term{};
      if (c && be.k == TK::App && be.args.size() == 3 && NodeOfSym(be.args[0]) == CORE(having)) {  //how many more apples does Ann have than Tom?
        return MkApp(terms.Get(q).args[0], {MkApp(terms.Get(in).args[0], {MkApp(be.args[0], {be.args[1], MkApp(h, {be.args[2], a[1]})})})});
      }
      if (c && be.k == TK::App && be.args.size() == 3 && NodeOfSym(be.args[0]) == CORE(being)) {
        return MkApp(terms.Get(q).args[0], {MkApp(terms.Get(in).args[0], {MkApp(be.args[0], {be.args[1], MkApp(h, {be.args[2], a[1]})})})});
      }
    }
    if (NodeOfSym(h) == CORE(than) && a.size() == 2) {  //Mary slept longer than John: PAST(than(COMPARATIVE(long)(sleep(Mary)), John))
      const Term m = terms.Get(a[0]);
      const Term in = m.k == TK::App && m.args.size() == 2 && terms.Get(m.args[0]).k == TK::App ? terms.Get(m.args[1]) : Term{};
      const Term c = m.k == TK::App ? terms.Get(m.args[0]) : Term{};
      if (in.k == TK::App && in.args.size() == 2 && !terms.Get(in.args[0]).s && syms.Name(terms.Get(in.args[0]).v) == "PAST" && c.k == TK::App && syms.Name(terms.Get(c.args[0]).v) == "COMPARATIVE") {
        return MkApp(in.args[0], {MkApp(h, {MkApp(m.args[0], {in.args[1]}), a[1]})});
      }
    }
    if (tag == "COMPARATIVE" && a.size() == 1) {  //more beautiful than Mary: than(COMPARATIVE(beautiful), Mary), as bigger than Mary is
      Term th = terms.Get(a[0]);
      if (th.k == TK::App && th.args.size() == 3 && NodeOfSym(th.args[0]) == CORE(than)) { return MkApp(th.args[0], {MkApp(h, {th.args[1]}), th.args[2]}); }
    }
    if (tag == "DATIVE" && a.size() == 2) {  //il me l'a donné, je lui parle: the recipient said before the verb, its verb's own argument or a phrase
      uint32_t to = Settle(MkApp(h, {a[1]}));
      if (uint32_t j = JoinDative(a[0], to)) { return j; }
      return IsApp(to) ? MkApp(terms.Get(to).args[0], {a[0], a[1]}) : MkApp(h, a);
    }
    if (tag == "ONLY" && a.size() == 3) { return a[2]; }  //faut manger: its fixed word left unsaid
    if (uint32_t must = Oblige(x, h, tag, a)) { return must; }  //OBLIGATION
    if (tag == "PROGRESSIVE" && a.size() == 1 && Prospective(a[0])) { return a[0]; }  //PROSPECT
    if (tag == "PROSPECTIVE" && a.size() == 1) {  //he is going to not eat
      Term n = terms.Get(a[0]);
      if (n.k == TK::App && n.args.size() == 2 && NodeOfSym(n.args[0]) == CORE(not_)) { return MkApp(n.args[0], {MkApp(h, {n.args[1]})}); }
    }
    if (tag == "POSSESSIVE" && a.size() == 2) {  //dont le chien: his dog
      Term d = terms.Get(a[1]);
      if (d.k == TK::App && d.args.size() == 2 && NodeOfSym(d.args[0]) == CORE(the)) { a[1] = d.args[1]; }
    }
    //if (tag == "PARTITIVE" && a.size() == 1) {  //de l'eau, de chien (after a denial): some of it, English's bare noun
    //  Term d = terms.Get(a[0]);
    //  return d.k == TK::App && d.args.size() == 2 && NodeOfSym(d.args[0]) == CORE(the) ? d.args[1] : a[0];
    //}
    //if (tag == "COPULA" && a.size() == 2) { if (uint32_t be = WordOfNode(CORE(being))) { return MkApp(be, a); } }  //qu'est-ce qu'un marteau
    //if (tag == "EXIST" && a.size() == 2) {  //il y a un chien: there is a dog, there(PRESENT(be(_, a(dog)))); j'y vais: there(I go)
    //  uint32_t be = WordOfNode(CORE(being)), y = a[1];
    //  std::function<uint32_t(uint32_t)> exist = [&](uint32_t u) -> uint32_t {
    //    Term c = terms.Get(u);
    //    if (c.k != TK::App) { return 0; }
    //    if (c.args.size() == 2) { uint32_t in = exist(c.args[1]); return in ? MkApp(c.args[0], {in}) : 0; }
    //    bool none = c.args.size() == 3 && NodeOfSym(c.args[0]) == CORE(having) && (NodeOfSym(c.args[1]) == CORE(it) || NodeOfSym(c.args[1]) == CORE(him));
    //    return none && be ? MkApp(be, {MkSym(SYM_GAP), c.args[2]}) : 0;
    //  };
    //  if (uint32_t e = exist(a[0])) { return MkApp(y, {e}); }
    //  return MkApp(y, {a[0]});
    //}
    if (uint32_t m = a.empty() || lex.cons.all.empty() ? 0 : Idiom(MkApp(h, a))) { return m; }  //il y a un chien, it is necessary to eat
    if (tag == "PAST" && a.size() == 1 && !lex.Role("imperfect-states").empty()) { a[0] = Unprogressed(a[0]); }  //il était heureux: was, not was being
    if (const uint32_t s = SettleClause(h, hx, a, tag)) { return s; }
    if (const uint32_t s = SettleThings(h, hx, a, tag)) { return s; }
    if (const uint32_t s = SettleSaid(h, hx, a, tag)) { return s; }
    return MkApp(h, a);
  }
  //Denials, clefts and tenses, each where English has it
  static uint32_t SettleClause(uint32_t h, const Term& hx, std::vector<uint32_t>& a, const std::string& tag) {
    if (a.size() == 1 && hx.k == TK::Sym && NodeOfSym(h) == CORE(how_long)) {  //how long was the party, how long is the river: it was how long
      const auto of = [](uint32_t t, size_t n) { const Term x = terms.Get(t); return x.k == TK::App && x.args.size() == n + 1; };
      const uint32_t q = a[0], in = of(q, 1) ? terms.Get(q).args[1] : 0, be = in && of(in, 1) ? terms.Get(in).args[1] : 0;
      const Term b = be ? terms.Get(be) : Term{};
      const uint32_t how = WordOfNode(CORE(how)), lng = WordOfNode(CORE(long_));
      if (b.k == TK::App && b.args.size() == 3 && NodeOfSym(b.args[0]) == CORE(being) && terms.Get(b.args[2]).k == TK::Sym && terms.Get(b.args[2]).v == SYM_GAP && how && lng) {
        return MkApp(terms.Get(q).args[0], {MkApp(terms.Get(in).args[0], {MkApp(b.args[0], {b.args[1], MkApp(how, {lng})})})});
      }
    }
    if (a.size() == 1 && hx.k == TK::Sym && NodeOfSym(h) == CORE(not_)) {  //il n'y a pas de chien: there is not a dog, its denial where English has it
      Term e = terms.Get(a[0]);
      Term c = e.k == TK::App && e.args.size() == 2 && NodeOfSym(e.args[0]) == CORE(there) ? terms.Get(e.args[1]) : Term{};
      Term b = c.k == TK::App && c.args.size() == 2 ? terms.Get(c.args[1]) : Term{};
      if (b.k == TK::App && b.args.size() == 3 && NodeOfSym(b.args[0]) == CORE(being) && terms.Get(b.args[1]).v == SYM_GAP) {
        Term u = terms.Get(b.args[2]);  //pas de pain, pas de chiens: no bread, no dogs
        bool bare = u.k == TK::Sym || (u.k == TK::App && u.args.size() == 2 && terms.Get(u.args[0]).k == TK::Sym && !terms.Get(u.args[0]).s);
        uint32_t no = bare && !lex.Role("negation-after").empty() ? WordOfNode(CORE(no_determiner)) : 0;
        return MkApp(e.args[0], {MkApp(c.args[0], {MkApp(b.args[0], {b.args[1], MkApp(no ? no : h, {b.args[2]})})})});
      }
    }
    if (uint32_t c = a.size() == 1 && hx.k == TK::Sym && !hx.s && ClauseTagName(syms.Name(hx.v)) ? Uncleft(a[0]) : 0) { return c; }  //it was the dog that hit the ball
    if (a.size() == 1 && hx.k == TK::Sym && hx.s && IsAdverb(tree.senses[hx.s].node) && IsTense(a[0])) {  //ne court: not(PRESENT(x)) is PRESENT(not(x))
      Term c = terms.Get(a[0]);
      if (tree.senses[hx.s].node == CORE(not_)) { return Settle(MkApp(c.args[0], {MkApp(h, {c.args[1]})})); }
    }
    if (a.size() == 1 && hx.k == TK::Sym && !hx.s && syms.Name(hx.v) == "PRESENT" && lex.RoleWord("past-said") == "perfect") {  //a slot of order verbs, not a word
      Term c = terms.Get(a[0]);  //il a couru: PRESENT(PERFECT(x)) is PAST(x) where the past is said so (grammar.txt past-said)
      auto perfect = [](uint32_t u) { Term y = terms.Get(u); return y.k == TK::App && y.args.size() == 2 && terms.Get(y.args[0]).k == TK::Sym && syms.Name(terms.Get(y.args[0]).v) == "PERFECT"; };
      uint32_t past = MkTag("PAST");
      if (perfect(a[0])) { return MkApp(past, {c.args[1]}); }
      if (c.k == TK::App && c.args.size() == 2 && NodeOfSym(c.args[0]) == CORE(not_) && perfect(c.args[1])) { return MkApp(past, {MkApp(c.args[0], {terms.Get(c.args[1]).args[1]})}); }
    }
    if (a.size() == 1 && hx.k == TK::Sym && !hx.s && syms.Name(hx.v) == "QUESTION") {  //isn't the dog big?, wasn't it the dog that ...?
      if (uint32_t u = Undeny(a[0]); u != a[0]) { a[0] = Settle(u); }
    }
    if (a.size() == 1 && hx.k == TK::Sym && hx.s && tree.Is(tree.senses[hx.s].node, CORE(titled))) {  //Mr Smith and Mr Jones: a title is its name's, not the and's
      Term c = terms.Get(a[0]);
      if (c.k == TK::App && c.args.size() >= 3 && NodeOfSym(c.args[0]) == CORE(and_) && IsNameSym(c.args[1])) {
        std::vector<uint32_t> ca(c.args.begin() + 1, c.args.end());
        ca[0] = MkApp(h, {ca[0]});
        return MkApp(c.args[0], ca);
      }
    }
    return 0;
  }
  //Where, there were ... who, a girl called Mary
  static uint32_t SettleThings(uint32_t h, const Term& hx, std::vector<uint32_t>& a, const std::string& tag) {
    if (tag == "PLACE" && a.size() == 2) {  //a house where they lived: they lived in it
      if (uint32_t in = WordOfNode(CORE(in_place))) { return MkApp(in, a); }
    }
    if (a.size() == 1 && NodeOfSym(h) == CORE(there)) {  //there were three bears who ran, read as who ran was three bears: three bears that ran
      Term c = terms.Get(a[0]);
      Term b = c.k == TK::App && c.args.size() == 2 ? terms.Get(c.args[1]) : Term{};
      Term q = b.k == TK::App && b.args.size() == 3 && NodeOfSym(b.args[0]) == CORE(being) ? terms.Get(b.args[1]) : Term{};
      if (q.k == TK::App && q.args.size() == 2 && terms.Get(q.args[0]).k == TK::Sym && !terms.Get(q.args[0]).s && syms.Name(terms.Get(q.args[0]).v) == "QUESTION") {
        std::function<uint32_t(uint32_t)> fill = [&](uint32_t u) -> uint32_t {
          Term y = terms.Get(u);
          if (y.k == TK::Sym) { return Speaking(u, "wh") ? b.args[2] : u; }
          if (y.k != TK::App) { return u; }
          std::vector<uint32_t> ya;
          for (int i = 1; i < y.args.size(); i++) { ya.push_back(fill(y.args[i])); }
          return MkApp(fill(y.args[0]), ya);
        };
        return MkApp(h, {MkApp(c.args[0], {MkApp(b.args[0], {MkSym(SYM_GAP), MkApp(RelThat(), {b.args[2], fill(q.args[1])})})})});
      }
    }
    if (a.size() == 1 && NodeOfSym(h) == CORE(there)) {  //there was a big bear, a middle bear and a little bear: be(and(middle, little), big), a list
      Term c = terms.Get(a[0]);
      Term b = c.k == TK::App && c.args.size() == 2 ? terms.Get(c.args[1]) : Term{};
      Term r = b.k == TK::App && b.args.size() == 3 && NodeOfSym(b.args[0]) == CORE(being) ? terms.Get(b.args[1]) : Term{};
      if (r.k == TK::App && r.args.size() >= 3 && NodeOfSym(r.args[0]) == CORE(and_)) {
        std::vector<uint32_t> l = {b.args[2]};
        l.insert(l.end(), r.args.begin() + 1, r.args.end());
        return MkApp(h, {MkApp(c.args[0], {MkApp(b.args[0], {MkSym(SYM_GAP), MkApp(r.args[0], l)})})});
      }
    }
    if (a.size() == 2 && NodeOfSym(h) == NodeOfSym(RelThat())) {  //a girl called Mary: that(a(girl), call(_, Mary, a(girl))) is the girl, named: APPOS(a(girl), Mary)
      Term c = terms.Get(a[1]);
      if (c.k == TK::App && c.args.size() == 4 && terms.Get(c.args[1]).v == SYM_GAP && c.args[3] == a[0] && IsNameSym(c.args[2])) {
        uint32_t cn = NodeOfSym(c.args[0]);
        if (cn && cn == CORE(calling)) { return MkApp(MkTag("APPOS"), {a[0], c.args[2]}); }
      }
    }
    return 0;
  }
  //How it was put, not what it says: exclaimed, fortunately, please, as for; and what goes back beside its verb
  static uint32_t SettleSaid(uint32_t h, const Term& hx, std::vector<uint32_t>& a, const std::string& tag) {
    if (a.size() == 1 && hx.k == TK::Sym && hx.s && tree.senses[hx.s].node == CORE(what) && IsIndefinite(a[0])) {  //what a lovely day: it is a lovely day, exclaimed (Speak.h ATTITUDE)
      uint32_t be = WordOfNode(CORE(being)), it = WordOfNode(CORE(it));
      if (be && it) { return MkApp(MkTag("PRESENT"), {MkApp(be, {it, a[0]})}); }
    }
    if (a.size() == 1 && hx.k == TK::Sym && hx.s && tree.IsAnc(tree.senses[hx.s].node, CORE(stance_adverb)) && IsClausal(a[0])) {  //fortunately the dog ran: the dog ran, glad of it (Speak.h ATTITUDE)
      stanceOf = tree.senses[hx.s].node;
      return a[0];
    }
    if (a.size() == 1 && hx.k == TK::Sym && hx.s && tree.senses[hx.s].node == CORE(even_focus)) { return a[0]; }
    if (a.size() == 1 && hx.k == TK::Sym && hx.s && tree.senses[hx.s].node == CORE(please)) { politeOf = true; return a[0]; }  //please sit: sit, polite (Speak.h POLITENESS)  //even the dog: the dog, emphasized (Speak.h CONTRAST AND EMPHASIS)
    if (a.size() == 2 && hx.k == TK::Sym && hx.s && tree.senses[hx.s].node == CORE(as_for) && IsClausal(a[0])) {  //as for the dog, it ran
      if (uint32_t r = Resume(a[0], a[1])) { return r; }
    }
    if (a.size() == 2 && hx.k == TK::Sym && hx.s && tree.Spell(hx.s) == lex.RoleWord("dative")) {  //to her John gave a book: the dative fronted
      if (uint32_t j = JoinDative(a[0], MkApp(h, {a[1]}))) { return j; }
    }
    if (a.size() >= 2 && hx.k == TK::Sym && hx.s && IsAction(tree.senses[hx.s].node)) {
      if (const uint32_t w = WhenOf(h, a)) { return w; }  //the air that night was cold
      if (const uint32_t p = tree.senses[hx.s].node == CORE(being) && a.size() == 2 ? StoodFor(h, a) : 0) { return p; }  //the night was cold
    }
    if (a.size() == 2 && hx.k == TK::Sym && hx.s) {  //a particle before the object: took down the book
      std::string pn = tree.Name(tree.senses[hx.s].node);
      if (uint32_t joined = JoinObject(a[0], pn, a[1])) { return MkApp(h, {joined}); }
    }
    return 0;
  }
  /******************** STANDING FOR ***********************/
  /* Something said of what it can't be of is said of what goes with it (World.h INDIRECTION; Tree.h Applies, Through), so it's read as
     what it means, one term however it's put:
       be(the(night), not(cold))     the night was not cold: during(be(the(air), not(cold)), the(night)), as the air was not cold during
                                     the night is. Only of one that's meant in particular: nights are cold tells of nights
       be(on(the(air), that(night)), cold)   a time beside the subject is when all of it was: on(be(the(air), cold), that(night))
     Said the short way under the form mark stand-in (Speak.h Literalize), StandIn being the clause it's said by
       PROBLEM: the night was cold and dark, and the night was colder than the day, aren't settled */
  //The quality in cold, not cold, very cold: its concept, 0 if t is none
  static uint32_t QualityOf(uint32_t t) {
    for (Term x = terms.Get(t); x.k == TK::App && x.args.size() == 2 && NodeOfSym(x.args[0]) && (NodeOfSym(x.args[0]) == CORE(not_) || IsAdverb(NodeOfSym(x.args[0]))); x = terms.Get(t)) { t = x.args[1]; }
    const uint32_t n = NodeOfSym(t);
    return n && IsAdjective(n) ? n : 0;
  }
  //One meant in particular: the night, that night, last night, my night. Not a, any, every, which night
  static bool Picked(uint32_t t) {
    const Term x = terms.Get(t);
    if (x.k != TK::App || x.args.size() < 2) { return false; }
    const Term h = terms.Get(x.args[0]);
    if (h.k == TK::Sym && !h.s) { return x.args.size() == 3 && syms.Name(h.v) == "POSSESSIVE"; }
    const uint32_t d = NodeOfSym(x.args[0]);
    if (!d || x.args.size() != 2) { return false; }
    if (IsDeterminer(d)) { return d != CORE(a) && d != CORE(any_) && !tree.PropOf(d, "share") && !tree.PropOf(d, "value") && !SenseClass(x.args[0], "wh"); }
    return tree.Flag(d, "picks");
  }
  static uint32_t StoodFor(uint32_t be, const std::vector<uint32_t>& a) {
    const uint32_t q = QualityOf(a[1]), n = q && Picked(a[0]) ? NounOf(a[0]) : 0, k = n ? NodeOfSym(n) : 0;
    TypeTree::Tie t;
    if (!k || !IsNoun(k) || tree.Applies(q, k) != 0 || !tree.Through(k, q, 0, t)) { return 0; }
    const uint32_t the = WordOfNode(CORE(the)), what = WordOfNode(t.what), how = WordOfNode(t.how);
    return the && what && how ? MkApp(how, {MkApp(be, {MkApp(the, {what}), a[1]}), a[0]}) : 0;  //(a language with no word for them says it only the short way)
  }
  static uint32_t WhenOf(uint32_t v, std::vector<uint32_t> a) {
    const Term x = terms.Get(a[0]);
    if (x.k != TK::App || x.args.size() != 3 || !PlaceOf(a[0]) || AtTime(x.args[1])) { return 0; }
    const uint32_t p = NodeOfSym(x.args[0]);
    if (!AtTime(x.args[2]) && tree.Name(p) != "during") { return 0; }  //the people during the game were cold
    static const char* const AT[] = {"in", "on", "at", "during"};  //by key
    if (std::ranges::none_of(AT, [&](const char* w) { return tree.Name(p) == w; })) { return 0; }  //the day before the night
    a[0] = x.args[1];
    uint32_t how = x.args[0];
    if (const uint32_t q = NodeOfSym(v) == CORE(being) && a.size() == 2 ? QualityOf(a[1]) : 0, n = q ? NounOf(x.args[2]) : 0, of = n ? NounOf(a[0]) : 0; of) {  //the air that night: during it, as the night was cold is
      TypeTree::Tie t;
      if (tree.Applies(q, NodeOfSym(n)) == 0 && tree.Through(NodeOfSym(n), q, 0, t) && tree.Is(NodeOfSym(of), t.what) && WordOfNode(t.how)) { how = WordOfNode(t.how); }
    }
    return MkApp(how, {MkApp(v, a), x.args[2]});
  }
  //during(be(the(air), not(cold)), the(night)) => be(the(night), not(cold)); 0 if t isn't such a clause
  static uint32_t StandIn(uint32_t t, uint32_t* what = nullptr) {
    const Term x = terms.Get(t);
    if (x.k != TK::App || x.args.size() != 3 || !PlaceOf(t)) { return 0; }
    std::vector<uint32_t> tags;  //a tense said inside: during(PAST(be(...)), the(night))
    uint32_t c = x.args[1];
    for (Term y = terms.Get(c); y.k == TK::App && y.args.size() == 2 && (!terms.Get(y.args[0]).s || NodeOfSym(y.args[0]) == CORE(not_)); y = terms.Get(c)) { tags.push_back(y.args[0]); c = y.args[1]; }
    const Term b = terms.Get(c);
    if (b.k != TK::App || b.args.size() != 3 || NodeOfSym(b.args[0]) != CORE(being)) { return 0; }
    const uint32_t q = QualityOf(b.args[2]), n = q && Picked(x.args[2]) ? NounOf(x.args[2]) : 0, k = n ? NodeOfSym(n) : 0;
    TypeTree::Tie g;
    if (!k || tree.Applies(q, k) != 0 || !tree.Through(k, q, 0, g) || NodeOfSym(x.args[0]) != g.how) { return 0; }
    const Term s = terms.Get(b.args[1]);
    if (s.k != TK::App || s.args.size() != 2 || NodeOfSym(s.args[0]) != CORE(the) || NodeOfSym(s.args[1]) != g.what) { return 0; }
    if (what) { *what = s.args[1]; }
    uint32_t out = MkApp(b.args[0], {x.args[2], b.args[2]});
    for (size_t i = tags.size(); i-- > 0;) { out = MkApp(tags[i], {out}); }
    return out;
  }
  //The first such clause anywhere in t
  static uint32_t Standing(uint32_t t, uint32_t* what = nullptr) {
    const Term x = terms.Get(t);
    if (x.k != TK::App) { return 0; }
    if (StandIn(t, what)) { return t; }
    for (size_t i = 1; i < x.args.size(); i++) { if (const uint32_t s = Standing(x.args[i], what)) { return s; } }
    return 0;
  }
  //All of them said the short way
  static uint32_t Shortly(uint32_t t) {
    for (uint32_t s = Standing(t); s; s = Standing(t)) { t = Swap(t, s, StandIn(s)); }
    return t;
  }
  //Was t said the short way: with none of the words it's said by in full?
  static bool SaidShortly(uint32_t t, const std::vector<std::string>& toks) {
    uint32_t what = 0;
    if (!Standing(t, &what)) { return false; }
    const std::string w = Lower(tree.Spell(terms.Get(what).s));
    return std::ranges::none_of(toks, [&](const std::string& k) { return Lower(k) == w; });
  }
  /******************** SPEECH ACTS ***********************/
  /* An utterance's act is what's meant (Flavor.h: content), however it's put; how is the flavor indirect, its value
     the way (Speak.h SPEECH ACTS makes each back):
       can / could / will / would you X?     COMMAND(X)            asked (could, would: polite; will: willing)
       can you tell me Q?                    Q                     asked
       I want you to X                       COMMAND(X)            wanted
       I want to know Q                      Q                     wanted
       I wonder Q                            Q                     wondered
       would / do you mind X-ing?            COMMAND(X)            minded (would: willing)
     A whole utterance only (he said I want you to sit stays). The literal reading is kept (literal): what's meant is
     a guess, and World picks (can you swim? asks whether it can: World.h SPEECH ACTS) */
  static inline std::map<uint32_t, uint32_t> literal;  //meant => the reading as said, for utterances read as another act
  static inline uint32_t stanceOf = 0;  //the stance adverb Settle took off what was read last (fortunately: World keeps it, ATTITUDE)
  static inline bool politeOf = false;  //what was read last was put politely: please / kindly, or a request put as another act (World.h ACQUAINTANCE)
  static bool IsNode(uint32_t t, uint32_t n) { return n && NodeOfSym(t) == n; }
  static bool Modal(uint32_t h) { return IsNode(h, CORE(can)) || IsNode(h, CORE(could)) || IsNode(h, CORE(would)); }
  //The clause asked of you (can you X?, will you X?): X, 0 if it isn't one
  static uint32_t AskedOfYou(uint32_t q) {
    Term x = terms.Get(q);
    if (x.k != TK::App || x.args.size() != 2 || terms.Get(x.args[0]).k != TK::Sym || syms.Name(terms.Get(x.args[0]).v) != "QUESTION") { return 0; }
    Term m = terms.Get(x.args[1]);
    if (m.k != TK::App || m.args.size() != 2) { return 0; }
    bool will = terms.Get(m.args[0]).k == TK::Sym && !terms.Get(m.args[0]).s && syms.Name(terms.Get(m.args[0]).v) == "FUTURE";
    if (!will && !Modal(m.args[0])) { return 0; }
    uint32_t v = m.args[1];
    for (Term w = terms.Get(v); w.k == TK::App && w.args.size() == 2 && w.args[0] && NodeOfSym(w.args[0]) != CORE(not_) && tree.senses.size() > terms.Get(w.args[0]).s &&
         terms.Get(w.args[0]).s && IsAdverb(tree.senses[terms.Get(w.args[0]).s].node); w = terms.Get(v)) { v = w.args[1]; }  //down(sit(you))
    Term c = terms.Get(v);
    if (c.k != TK::App || c.args.size() < 2 || !IsNode(c.args[1], CORE(you)) || !terms.Get(c.args[0]).s) { return 0; }
    if (NodeOfSym(m.args[1]) == CORE(not_)) { return 0; }  //can't you sit?: not a plain request
    if (NodeOfSym(c.args[0]) == CORE(trusting)) { return 0; }  //can you trust Mike?: asked, no one's told to
    return m.args[1];
  }
  //Q, if t asks to be told it (tell(you, Q, to(me))), else 0
  static uint32_t ToldMe(uint32_t t) {
    Term c = terms.Get(t);
    if (c.k != TK::App || c.args.size() != 4 || NodeOfSym(c.args[0]) != CORE(telling) || !IsNode(c.args[1], CORE(you))) { return 0; }
    Term q = terms.Get(c.args[2]), to = terms.Get(c.args[3]);
    if (q.k != TK::App || terms.Get(q.args[0]).k != TK::Sym || syms.Name(terms.Get(q.args[0]).v) != "QUESTION") { return 0; }
    if (to.k != TK::App || to.args.size() != 2 || !IsNode(to.args[1], CORE(me))) { return 0; }
    return c.args[2];
  }
  //X, if t is would / do you mind X-ing? (mind(you, GERUND(X))), else 0
  static uint32_t MindedOf(uint32_t t) {
    Term x = terms.Get(t);
    if (x.k != TK::App || x.args.size() != 2 || syms.Name(terms.Get(x.args[0]).v) != "QUESTION") { return 0; }
    Term m = terms.Get(x.args[1]);
    if (m.k != TK::App || m.args.size() != 2) { return 0; }
    bool tensed = terms.Get(m.args[0]).k == TK::Sym && !terms.Get(m.args[0]).s && syms.Name(terms.Get(m.args[0]).v) == "PRESENT";
    if (!tensed && !IsNode(m.args[0], CORE(would))) { return 0; }
    Term c = terms.Get(m.args[1]);
    if (c.k != TK::App || c.args.size() != 3 || NodeOfSym(c.args[0]) != CORE(minding) || !IsNode(c.args[1], CORE(you))) { return 0; }
    Term g = terms.Get(c.args[2]);
    if (g.k != TK::App || g.args.size() != 2 || syms.Name(terms.Get(g.args[0]).v) != "GERUND") { return 0; }
    return Swap(g.args[1], MkSym(SYM_GAP), c.args[1]);
  }
  //What t, a whole utterance, means as an act: COMMAND(X) or a question asked another way; t if it's said plainly
  static uint32_t Meant(uint32_t t) {
    Term x = terms.Get(t);
    if (x.k == TK::App && x.args.size() == 3 && terms.Get(x.args[0]).k == TK::Sym && syms.Name(terms.Get(x.args[0]).v) == "VOCATIVE") {  //can you sit, John?
      uint32_t m = Meant(x.args[1]);
      return m == x.args[1] ? t : MkApp(x.args[0], {m, x.args[2]});
    }
    uint32_t out = 0;
    if (uint32_t c = MindedOf(t)) { out = MkApp(MkSym(SYM_COMMAND), {c}); }  //would you mind closing the door?
    else if (uint32_t c = AskedOfYou(t)) {
      if (uint32_t q = ToldMe(c)) { out = q; }  //can you tell me what a hammer is for?
      else { out = MkApp(MkSym(SYM_COMMAND), {c}); }  //can you sit?
    }
    if (!out && x.k == TK::App && x.args.size() == 2 && syms.Name(terms.Get(x.args[0]).v) == "PRESENT") {
      Term c = terms.Get(x.args[1]);
      if (c.k == TK::App && c.args.size() >= 3 && IsNode(c.args[1], CORE(me))) {
        uint32_t v = NodeOfSym(c.args[0]);
        if (v == CORE(wanting) && c.args.size() == 4 && IsNode(c.args[2], CORE(you))) { out = MkApp(MkSym(SYM_COMMAND), {c.args[3]}); }  //I want you to sit
        else if (v == CORE(wondering) && c.args.size() == 3 && syms.Name(terms.Get(IsApp(c.args[2]) ? terms.Get(c.args[2]).args[0] : c.args[2]).v) == "QUESTION") {
          out = c.args[2];  //I wonder what a hammer is for
        } else if (v == CORE(wanting) && c.args.size() == 3) {  //I want to know what a hammer is for
          Term k = terms.Get(c.args[2]);
          if (k.k == TK::App && k.args.size() == 3 && NodeOfSym(k.args[0]) == CORE(knowing) && IsNode(k.args[1], CORE(me)) &&
              IsApp(k.args[2]) && syms.Name(terms.Get(terms.Get(k.args[2]).args[0]).v) == "QUESTION") { out = k.args[2]; }
        }
      }
    }
    if (!out) { return t; }
    politeOf = true;  //asked, not told: put politely (World.h ACQUAINTANCE)
    literal[out] = t;
    return out;
  }
  /******************** INFORMATION STRUCTURE ***********************/
  /* Wordings that only move what's said first or stressed (Flavor.h: topic, focus) are the plain clause (Settle):
       be(it, that(X, C))           it was the dog that hit the ball: C, X its focus (an it-cleft, under a tense)
       be(QUESTION(C[what]), Y)     what the dog hit was the ball: C with Y for what (a pseudo-cleft); not when Y is
                                    an adjective (what he said was true)
       as for(C, X)                 as for the dog, it ran: C with X for its pronoun (Resumptive), else kept
       be(it, not(that(X, C)))      it wasn't the dog that hit the ball: C denied (Negate), X its focus
       X C                          the dog, it ran: C with X for its pronoun (left dislocation: Close, whole utterances)
       even(X)                      even the dog: X, emphasized (only(X) stays: it's content, World.h ONLY)
     Fronting (that book I read) is read so already (TOPIC_PEN, FRONT_PEN) */
  static bool ClauseTagName(const std::string& n) { return n == "PAST" || n == "PRESENT" || n == "FUTURE"; }
  static bool IsClausal(uint32_t t) { Term x = terms.Get(t); return x.k == TK::App && (terms.Get(x.args[0]).k != TK::Sym || !terms.Get(x.args[0]).s || IsAction(tree.senses[terms.Get(x.args[0]).s].node) || IsAdverb(tree.senses[terms.Get(x.args[0]).s].node)); }
  static bool SenseClass(uint32_t t, const std::string& cls) {
    Term x = terms.Get(t);
    if (x.k != TK::Sym || !x.s) { return false; }
    for (auto [ti, w] : tree.senses[x.s].types) { if (wtypes.types[ti].cls == cls) { return true; } }
    return false;
  }
  static uint32_t NodeOfSym(uint32_t t) { Term x = terms.Get(t); return x.k == TK::Sym && x.s ? tree.senses[x.s].node : 0; }
  //The noun a noun phrase is of: the(small(girl)), that(the(girl), ...)
  static uint32_t NounOf(uint32_t t) {
    while (IsApp(t)) {
      const Term& x = terms.Get(t);
      if (x.args.size() < 2) { return 0; }
      t = x.args[terms.Get(x.args[0]).k == TK::Sym && !terms.Get(x.args[0]).s && x.args.size() == 3 ? 2 : 1];  //POSSESSIVE(my mother, dog)
    }
    return terms.Get(t).k == TK::Sym && terms.Get(t).s ? t : 0;
  }
  /* The girl that the girl loves: the relative's \\n.that(n, love(the(girl), n)) about to be put on the(girl), which is in
     the clause already: that's another girl (Term.h SECOND REFERENTS). A name is one person each time */
  static uint32_t Relate(uint32_t lam, uint32_t arg) {
    const Term& l = terms.Get(lam);
    const Term& b = terms.Get(l.args[0]);
    if (b.k != TK::App || b.args.size() != 3 || terms.Get(b.args[1]).k != TK::Var || terms.Get(b.args[1]).v != l.v || !IsApp(arg)) { return l.args[0]; }
    if (!SenseClass(b.args[0], "relative") || !Mentions(b.args[2], arg)) { return l.args[0]; }
    const uint32_t noun = NounOf(arg);
    if (!noun || IsPronoun(NodeOfSym(noun))) { return l.args[0]; }
    return MkApp(b.args[0], {b.args[1], EachLeaf(b.args[2], [&](uint32_t s) { return First(s) == First(noun) ? Another(s) : s; })});
  }
  static bool Mentions(uint32_t t, uint32_t part) {
    if (t == part) { return true; }
    Term x = terms.Get(t);
    if (x.k != TK::App) { return false; }
    for (uint32_t a : x.args) { if (Mentions(a, part)) { return true; } }
    return false;
  }
  static uint32_t Swap(uint32_t t, uint32_t from, uint32_t to) {  //every from in t made to
    if (t == from) { return to; }
    Term x = terms.Get(t);
    if (x.k != TK::App) { return t; }
    std::vector<uint32_t> a;
    for (uint32_t y : x.args) { a.push_back(Swap(y, from, to)); }
    return MkApp(a[0], std::vector<uint32_t>(a.begin() + 1, a.end()));
  }
  //be(it, that(X, C)) => C; be(QUESTION(C[what]), Y) => C[what := Y]; else 0
  static uint32_t Uncleft(uint32_t b) {
    Term x = terms.Get(b);
    if (x.k != TK::App || x.args.size() != 3 || NodeOfSym(x.args[0]) != CORE(being)) { return 0; }
    uint32_t s = x.args[1], o = x.args[2];
    Term ox = terms.Get(o), sx = terms.Get(s);
    if (NodeOfSym(s) == CORE(it) && ox.k == TK::App && ox.args.size() == 3 && SenseClass(ox.args[0], "relative") && Mentions(ox.args[2], ox.args[1])) {
      return ox.args[2];
    }
    if (NodeOfSym(s) == CORE(it) && ox.k == TK::App && ox.args.size() == 2 && SenseClass(ox.args[0], "negation")) {  //it wasn't the dog that hit the ball
      Term rx = terms.Get(ox.args[1]);
      if (rx.k == TK::App && rx.args.size() == 3 && SenseClass(rx.args[0], "relative") && Mentions(rx.args[2], rx.args[1])) { return Negate(rx.args[2], ox.args[0]); }
    }
    if (sx.k == TK::App && sx.args.size() == 2 && terms.Get(sx.args[0]).k == TK::Sym && syms.Name(terms.Get(sx.args[0]).v) == "QUESTION") {
      uint32_t c = sx.args[1], what = 0;
      std::function<void(uint32_t)> find = [&](uint32_t t) {
        if (NodeOfSym(t) == CORE(what)) { what = t; return; }
        Term y = terms.Get(t);
        if (y.k == TK::App) { for (int i = 1; i < y.args.size() && !what; i++) { find(y.args[i]); } }
      };
      find(c);
      uint32_t ys = ArgSense(o);
      if (Term nx = terms.Get(o); what && nx.k == TK::App && nx.args.size() == 2 && SenseClass(nx.args[0], "negation")) {  //what the dog hit was not the ball
        uint32_t y = nx.args[1], ns = ArgSense(y);
        if (!(ns && IsAdjective(tree.senses[ns].node))) { return Negate(Swap(c, what, y), nx.args[0]); }
      }
      if (what && !(ys && IsAdjective(tree.senses[ys].node))) { return Swap(c, what, o); }
    }
    return 0;
  }
  //Is t a focus word (only, even: types.txt adverb.focus)?
  static bool Focusing(uint32_t t) {
    uint32_t s = HeadSense(t);
    if (!s) { return false; }
    for (auto [ti, w] : tree.senses[s].types) { if (wtypes.types[ti].name == "adverb.focus") { return true; } }
    return false;
  }
  //Can x be said before a sentence that takes it up by a pronoun: a thing of a kind (the dog), or a name (John)? Not a
  //clause (when I said he was tall, I meant ...: he isn't the saying)
  static bool Dislocatable(uint32_t x) {
    if (uint32_t s = ArgSense(x)) { return IsNoun(tree.senses[s].node); }
    return IsNameSym(x);
    //Term t = terms.Get(x);
    //if (t.k != TK::Sym) { return false; }
    //std::string w = syms.Name(t.v);
    //return w.size() > 1 && w.ends_with("*") && std::isupper((unsigned char)w[0]);  //John*: a name
  }
  /* An inverted question's not before its subject denies the clause (isn't the dog big?, doesn't the dog run?): the
     subject not(X) under the tense, aspect and modal goes where the dog is not big / does not run puts it, be(X, not(Y))
     or not(V(X, ...)). Only in a question: not the dog ran stays (the dog denied) */
  //A noun phrase: a thing (the dog), a pronoun (it), a name (John). Not a clause or a phrase (into(run(I), the(road)))
  static bool Nominal(uint32_t x) {
    if (IsNameSym(x)) { return true; }
    uint32_t s = ArgSense(x);
    uint32_t b = s ? tree.BranchNode(tree.senses[s].node) : 0;
    return b && (b == CORE(noun) || b == CORE(pronoun));
  }
  static uint32_t Undeny(uint32_t c) {
    Term x = terms.Get(c);
    if (x.k != TK::App) { return c; }
    for (int i = 1; i < x.args.size() && i <= 2 && x.args.size() >= 2; i++) {  //the subject, or a passive's (wasn't the ball hit by the dog?)
      Term nx = terms.Get(x.args[i]);
      if (!terms.Get(x.args[0]).s) { break; }  //PAST(not(...)): a tag's clause, denied already
      if (nx.k != TK::App || nx.args.size() != 2 || !SenseClass(nx.args[0], "negation") || !Nominal(nx.args[1])) { continue; }
      if (i == 2 && NodeOfSym(x.args[0]) == CORE(being)) { continue; }  //is the dog not big?: be(the(dog), not(big)) already
      std::vector<uint32_t> a(x.args.begin() + 1, x.args.end());
      a[i - 1] = nx.args[1];
      if (NodeOfSym(x.args[0]) == CORE(being) && a.size() == 2) { a[1] = MkApp(nx.args[0], {a[1]}); return MkApp(x.args[0], a); }
      return MkApp(nx.args[0], {MkApp(x.args[0], a)});
    }
    if (x.args.size() == 2) { return MkApp(x.args[0], {Undeny(x.args[1])}); }  //through PRESENT, PROGRESSIVE, can
    return c;
  }
  //Clause c denied by neg (not), inside its tense: PAST(hit(...)) => PAST(not(hit(...))), as the dog did not hit it reads
  static uint32_t Negate(uint32_t c, uint32_t neg) {
    Term x = terms.Get(c);
    if (x.k == TK::App && x.args.size() == 2 && terms.Get(x.args[0]).k == TK::Sym && !terms.Get(x.args[0]).s && ClauseTagName(syms.Name(terms.Get(x.args[0]).v))) {
      return MkApp(x.args[0], {Negate(x.args[1], neg)});
    }
    return MkApp(neg, {c});
  }
  /* The pronoun that stands for x (as for the dog, it ran): them for several, him / her for a male / female (the
     dictionary's sex links), it for a thing, 0 if it can't tell (John: he or she). Speak says as for with it too */
  static inline std::function<char(uint32_t)> nameSex;  //a name's sex as known, 'm' 'f' or 0: World's (set by Tai), else the language's names
  static inline std::vector<std::pair<uint32_t, char>> resumed;  //names a pronoun took up and its sex (John, he ran: World learns he's male)
  static bool IsNameSym(uint32_t x) {
    Term t = terms.Get(x);
    if (t.k != TK::Sym) { return false; }
    std::string w = syms.Name(t.v);
    return w.size() > 1 && w.ends_with("*") && std::isupper((unsigned char)w[0]);  //John*: a name
  }
  //Who usually has a name (Lexicon.h NAMES)
  static char ListedSex(uint32_t x) {
    std::string n = syms.Name(terms.Get(x).v);
    while (!n.empty() && n.back() == '*') { n.pop_back(); }
    std::ranges::transform(n, n.begin(), [](unsigned char c) { return std::tolower(c); });
    return lex.NameSex(n);
  }
  static inline std::map<uint32_t, char> heardSex;  //names a pronoun took up, this run (Zorbina, she ran): said back so with no World
  //static char NameSex(uint32_t x) { return nameSex ? nameSex(x) : ListedSex(x); }
  static char NameSex(uint32_t x) {
    if (char c = nameSex ? nameSex(x) : 0) { return c; }  //told the World
    if (auto it = heardSex.find(x); it != heardSex.end()) { return it->second; }
    return ListedSex(x);
  }
  static uint32_t Resumptive(uint32_t x) {
    if (Number(x) == 'p') { return CORE(them); }
    if (IsNameSym(x)) { char c = NameSex(x); return c == 'm' ? CORE(him) : c == 'f' ? CORE(her_pronoun) : 0; }  //John: he, if known
    uint32_t s = ArgSense(x);
    uint32_t n = s ? tree.senses[s].node : 0;
    if (!n || !IsNoun(n)) { return 0; }
    if (tree.Is(n, CORE(male))) { return CORE(him); }
    if (tree.Is(n, CORE(female))) { return CORE(her_pronoun); }
    if (tree.Is(n, CORE(person))) { return 0; }
    return CORE(it);  //a dog: it (or he, she: Resume)
  }
  //c with x for its first pronoun that can stand for x, 0 if none does
  static uint32_t Resume(uint32_t c, uint32_t x) {
    uint32_t want = Resumptive(x), found = 0;
    std::function<void(uint32_t)> find = [&](uint32_t t) {
      uint32_t n = NodeOfSym(t);
      bool sexed = n == CORE(him) || n == CORE(her_pronoun);
      uint32_t s = ArgSense(x);
      bool animal = s && tree.Is(tree.senses[s].node, CORE(animal)) && !tree.Is(tree.senses[s].node, CORE(person));
      if (n && (want ? n == want || (animal && sexed) : sexed)) { found = t; return; }  //the dog: it, he or she
      Term y = terms.Get(t);
      if (y.k == TK::App) { for (int i = 1; i < y.args.size() && !found; i++) { find(y.args[i]); } }
    };
    find(c);
    if (found && !want && IsNameSym(x)) {  //Zorbina, she ran: female
      resumed.push_back({x, NodeOfSym(found) == CORE(him) ? 'm' : 'f'});
      heardSex[x] = resumed.back().second;
    }
    return found ? Swap(c, found, x) : 0;
  }
  //Clause c (under its tags) with to(x) as its third argument, when its verb shifts a dative (types.txt action.shift)
  //and has only two: to her John gave a book. 0 if not
  static uint32_t JoinDative(uint32_t c, uint32_t to) {
    Term x = terms.Get(c);
    if (x.k != TK::App) { return 0; }
    Term hx = terms.Get(x.args[0]);
    if (x.args.size() == 2 && hx.k == TK::Sym && !hx.s && IsApp(x.args[1])) {  //PAST(...)
      uint32_t in = JoinDative(x.args[1], to);
      return in ? MkApp(x.args[0], {in}) : 0;
    }
    if (x.args.size() != 3 || hx.k != TK::Sym || !hx.s) { return 0; }
    for (auto [ti, w] : tree.senses[hx.s].types) {
      if (wtypes.types[ti].name == "action.shift") { return MkApp(x.args[0], {x.args[1], x.args[2], to}); }
    }
    for (uint32_t s : tree.NodeSenses(tree.senses[hx.s].node)) {
      for (auto [ti, w] : tree.senses[s].types) { if (wtypes.types[ti].name == "action.shift") { return MkApp(x.args[0], {x.args[1], x.args[2], to}); } }
    }
    return 0;
  }
  //Clause c (under its tags) with object o added, when its verb has only a subject and takes particle pn (taking:
  //particles down). 0 if not
  static uint32_t JoinObject(uint32_t c, const std::string& pn, uint32_t o) {
    Term x = terms.Get(c);
    if (x.k != TK::App) { return 0; }
    uint32_t h = x.args[0];
    Term hx = terms.Get(h);
    bool guessed = hx.k == TK::Sym && !hx.s && syms.Name(hx.v).ends_with('*');  //blew*: no particles known
    if (guessed && x.args.size() == 2) { return lex.InRole("particles-guessed", pn) ? MkApp(h, {x.args[1], o}) : 0; }  //as most verbs (grammar.txt)
    if (x.args.size() == 2 && hx.k == TK::Sym && !hx.s && IsApp(x.args[1])) {  //PAST(...), PROGRESSIVE(...)
      uint32_t in = JoinObject(x.args[1], pn, o);
      return in ? MkApp(h, {in}) : 0;
    }
    if (x.args.size() != 2 || hx.k != TK::Sym || !hx.s || !IsAction(tree.senses[hx.s].node)) { return 0; }
    const Prop* ps = tree.PropOf(tree.senses[hx.s].node, "particles");
    //if (!ps || !ps->Has(pn)) { return 0; }
    if (tree.Is(tree.senses[hx.s].node, CORE(moving))) {  //moved down the road: a path, unless the object is known as no place (moved down the ball)
      uint32_t os = ArgSense(o);
      if (!os || !IsNoun(tree.senses[os].node) || tree.Is(tree.senses[os].node, CORE(place))) { return 0; }
    }
    bool learned = tree.nodes[tree.senses[hx.s].node].props.contains("from");  //blow, looked up: its entry lists no particles
    if (ps ? !ps->Has(pn) : !(learned && lex.InRole("particles-guessed", pn))) { return 0; }
    return MkApp(h, {x.args[1], o});
  }
  Result ParseToks(const std::vector<std::string>& t) {
    //if (t.size() > 1 && t.back() == "?") {
    //  Result r = ParseToks(std::vector<std::string>(t.begin(), t.end() - 1));
    if (t.size() > 1 && lex.InRole("rise", dirs.rise ? t.back() : t.front())) {  //a rise where order asked says (grammar.txt)
      Result r = ParseToks(dirs.rise ? std::vector<std::string>(t.begin(), t.end() - 1) : std::vector<std::string>(t.begin() + 1, t.end()));
      if (r.Full() && r.cat == CAT_S) { r.pieces[0] = MkApp(MkTag("QUESTION"), {r.pieces[0]}); r.cat = CAT_SQ; }
      return r;
    }
    Fill(t);
    int n = toks.size();
    Result res;
    if (n == 0) { return res; }
    return Close(0, n, res) ? res : Fragments();
  }

  /* One sentence can be strange enough to have no end of readings. Past CHART_TERMS terms made for it, each span longer than a word
     keeps only its CHART_FEW best: slower to be right about, never out of memory */
  static inline size_t CHART_TERMS = 1500000;  //about 200 MB (the tests set it low)
  static inline long windows = 0;  //windows read to find where sentences end, since it began (Tai::Work)
  static constexpr int CHART_FEW = 8;
  static void Fewer(std::vector<Item>& cell) {
    if (cell.size() <= CHART_FEW) { return; }
    std::ranges::stable_sort(cell, [](const Item& a, const Item& b) { return a.score > b.score; });
    cell.resize(CHART_FEW);
  }
  /* Which word a token was taken for, when that isn't in the meaning (did you read it? is read BARE, not PAST): read again with that token
     only so, the meaning is the same if it was (TAI.h SoundsIn). The onlyNth of the tokens that are onlyWord may only be what onlyAs lets */
  static bool IsGuess(uint32_t t) {  //a word not known, or one in a role the tree doesn't give it: zorp*, live**
    const Term x = terms.Get(t);
    return x.k == TK::Sym ? std::string_view(syms.Name(x.v)).ends_with("*") : std::ranges::any_of(x.args, [](uint32_t a) { return IsGuess(a); });
  }
  static inline std::string onlyWord;
  static inline int onlyNth = 0;
  static inline std::function<bool(const Analysis&, uint32_t)> onlyAs;  //a form of a sense
  static inline std::function<bool(const LexItem&)> onlyGuess;          //or a guess (a known word in another role: a wind**)
  //The chart for tokens t: every reading of every span
  void Fill(const std::vector<std::string>& t) {
    toks = t;
    int n = toks.size();
    const size_t had = terms.terms.size();
    fits.clear();
    aparts.clear();
    chart.assign(n, std::vector<std::vector<Item>>(n + 1));
    std::vector<std::vector<LexItem>> look(n);
    //for (int i = 0; i < n; i++) { look[i] = lex.Lookup(toks[i]); }
    for (int i = 0, met = 0; i < n; i++) {
      const bool only = onlyAs && Lower(toks[i]) == onlyWord && met++ == onlyNth;
      if (only) { lex.only = onlyAs; }
      look[i] = lex.Lookup(toks[i]);
      lex.only = nullptr;
      if (only) { std::erase_if(look[i], [](const LexItem& li) { return IsGuess(li.term) && !onlyGuess(li); }); }
    }
    pronAt.assign(n, false);
    for (int i = 0; i < n; i++) {
      for (const LexItem& li : look[i]) { if (uint32_t s = HeadSense(li.term); s && IsPronoun(tree.senses[s].node)) { pronAt[i] = true; } }
    }
    local = *base;  //the conversation, plus this sentence's unambiguous words (the bat hit the ball: ball)
    for (int i = 0; i < n; i++) {
      std::set<uint32_t> cs;
      for (const LexItem& li : look[i]) { if (uint32_t s = HeadSense(li.term)) { cs.insert(tree.senses[s].node); } }
      if (cs.size() == 1 && Context::Topical(*cs.begin())) { local.Touch(*cs.begin(), 1); }
    }
    for (int i = 0; i < n; i++) {
      for (const LexItem& li : look[i]) {
        uint32_t s = HeadSense(li.term);
        float ctx = Rival(look[i], s) ? (s && IsAction(tree.senses[s].node) ? CTX_DOING_W : CTX_W) * local.Affinity(s) : 0;
        Add(chart[i][i + 1], {li.cat, li.term, std::log(li.weight) + ctx, i});
      }
      Unary(chart[i][i + 1], i + 1 == n, true);
    }
    for (int len = 2; len <= n; len++) {
      for (int i = 0; i + len <= n; i++) {
        int j = i + len;
        attention.Poll();  //Interrupt.h
        if (NameRun(look, i, j)) {  //Mary John: one name, or two (to Mary John gave a book: gave wants its subject)
          std::string nm;
          for (int k = i; k < j; k++) { nm += (k > i ? " " : "") + toks[k]; }
          for (const LexItem& li : lex.Lookup(nm)) { Add(chart[i][j], {li.cat, li.term, std::log(li.weight), i}); }
        }
        for (int k = i + 1; k < j; k++) {
          for (const Item& l : chart[i][k]) {
            for (const Item& r : chart[k][j]) { Combine(l, r, chart[i][j], k < pauses.size() && pauses[k]); }
          }
        }
        Unary(chart[i][j], j == n);
        if (terms.terms.size() > had + CHART_TERMS) { Fewer(chart[i][j]); }
      }
    }
  }

  /* Are tokens i..j words the lexicon only guesses at, each with a capital (Mary John, North America)? They may be one
     name, said in parts: the chart has it whole beside its parts, and the parse picks (Hear used to join them)
     PROBLEM: capitals are the cue, which speech hasn't */
  bool NameRun(const std::vector<std::vector<LexItem>>& look, int i, int j) const {
    for (int k = i; k < j; k++) {
      if (k > i && k < pauses.size() && pauses[k]) { return false; }  //Mary, John and Anne: three names
      if (k > i && k < stops.size() && stops[k]) { return false; }  //an ancestor of Sue. Kay is ...: nor one name
      if (toks[k].empty() || !std::isupper((unsigned char)toks[k][0])) { return false; }
      for (const LexItem& li : look[k]) { if (TermStr(li.term).find('*') == std::string::npos) { return false; } }
    }
    return true;
  }
  //Does t say word w anywhere (that(dog), that(_, ...))?
  static bool HasWord(uint32_t t, const std::string& w) {
    Term x = terms.Get(t);
    if (x.k == TK::Sym) { return syms.Name(x.v) == w; }
    if (x.k != TK::App) { return false; }
    for (uint32_t a : x.args) { if (HasWord(a, w)) { return true; } }
    return false;
  }
  /* The best reading of the span i..j as a whole utterance: a sentence, a command (bare verb: to you), a verb phrase
     missing its subject, else a phrase (FRAG_PEN). false: nothing spans it. complete: it's a sentence or command */
  bool Close(int i, int j, Result& res, bool* complete = nullptr, float* nodist = nullptr) {
    bool found = false;
    for (const Item& it : chart[i][j]) {
      Item c = it;
      if (it.cat == CAT_BVP) {  //bare verb with no subject: a command to "you"
        std::string yw = lex.RoleWord("second");  //grammar.txt: who a command is to
        std::vector<uint32_t> you = tree.WordSenses(yw, language);
        c.term = MkApp(MkSym(SYM_COMMAND), {Norm(MkApp(it.term, {MkWord(syms.Get(yw), you.empty() ? 0 : you[0])}))});
        c.score += Fit(c.term) - Fit(it.term) - CMD_PEN;
      } else if (it.cat == CAT_VP) {  //finite verb with no subject: loves her => love(_, her)
        c.term = Norm(MkApp(it.term, {MkSym(SYM_GAP)}));
        c.cat = CAT_S;
        c.score += Fit(c.term) - Fit(it.term) - GAP_PEN;
      } else if (it.cat != CAT_S && it.cat != CAT_SQ && it.cat != cats.Atom("INTJ")) {  //yes: whole by itself
        c.score -= FRAG_PEN;
      } else if (lex.InRole("complementizer", toks[i]) && !HasWord(c.term, Lower(toks[i]))) {  //that x is even: a clause to be said of, not a sentence by itself
        c.score -= FRAG_PEN;
      }
      if (cats.Get(c.cat).conj) { continue; }
      if (!found || c.score > res.score) {
        res = {{c.term}, c.cat, c.score};
        found = true;
        if (complete) { *complete = c.cat == CAT_S || c.cat == CAT_SQ || c.cat == cats.Atom("INTJ") || it.cat == CAT_BVP; }  //yes, fly: whole
        if (nodist) { *nodist = c.score + c.dist; }
      }
    }
    //Said on from what came before: But he was kind. So they went home. => but(PAST(...)), so(PAST(...)) (World::Absorb)
    if (j > i + 1) {
      for (const Item& o : chart[i][i + 1]) {
        if (o.cat != CAT_CONJ && o.cat != CAT_OPEN) { continue; }
        for (const Item& r : chart[i + 1][j]) {
          float sc = o.score + r.score - OPEN_PEN;
          if ((r.cat != CAT_S && r.cat != CAT_SQ) || (found && sc <= res.score)) { continue; }
          res = {{MkApp(o.term, {r.term})}, r.cat, sc};
          found = true;
          if (complete) { *complete = true; }
          if (nodist) { *nodist = sc + r.dist; }
        }
      }
    }
    /* Left dislocation: a noun phrase, then a whole sentence that takes it up by a pronoun (the dog, it ran; the
       ball, the dog hit it), read as that sentence with it in the pronoun's place (Resume), the noun phrase its topic
       (Speak.h: form mark dislocated). Only a whole utterance is one, so it's never inside another. DISLOC_PEN keeps
       it rarer than a sentence read straight; a comma where the noun phrase ends helps (COMMA_W), never needed */
    bool pron = false, disloc = false;  //a pronoun to take it up; a dislocation read
    for (int k = i + 1; k < j && k < pronAt.size(); k++) { pron |= pronAt[k]; }
    for (int k = i + 1; k < j && pron; k++) {
      float cw = k < pauses.size() && pauses[k] ? COMMA_W : 0;
      for (const Item& l : chart[i][k]) {
        if (l.cat != CAT_NP || !Dislocatable(l.term)) { continue; }
        for (const Item& r : chart[k][j]) {
          if (r.cat != CAT_S) { continue; }
          float sc = l.score + r.score - DISLOC_PEN + cw;
          if (found && sc <= res.score) { continue; }
          uint32_t t = Resume(r.term, l.term);
          if (!t) { continue; }
          res = {{t}, CAT_S, sc};
          found = disloc = true;
          if (complete) { *complete = true; }
          if (nodist) { *nodist = sc + l.dist + r.dist; }
        }
      }
    }
    /* Address (a vocative): whoever's spoken to, named first or last around a whole utterance (John, sit down; yes,
       sir): VOCATIVE(utterance, who). A name, or the dictionary's address words (sir, madam: thing.address); VOC_PEN
       keeps it rarer than any straight reading, and rarer than a dislocation (John, he ran: about John); a comma helps */
    //if (!addressing) {
    if (!addressing && !disloc) {  //John, he ran: taken up by a pronoun, it's about John (a dislocation), not said to him
      addressing = true;
      for (int k = i + 1; k < j; k++) {
        float cw = k < pauses.size() && pauses[k] ? VOC_COMMA_W : 0;
        for (bool first : {true, false}) {
          int ai = first ? i : k, aj = first ? k : j, ui = first ? k : i, uj = first ? j : k;
          for (const Item& a : chart[ai][aj]) {
            if (a.cat != CAT_NP || !Address(a.term)) { continue; }
            Result u;
            bool whole = false;
            if (!Close(ui, uj, u, &whole) || !whole) { continue; }
            float sc = a.score + u.score - VOC_PEN + cw;
            if (found && sc <= res.score) { continue; }
            res = {{MkApp(MkTag("VOCATIVE"), {u.pieces[0], a.term})}, u.cat, sc};
            found = true;
            if (complete) { *complete = true; }
            if (nodist) { *nodist = sc; }
          }
        }
      }
      addressing = false;
    }
    return found;
  }
  bool loose = false;       //lists with no pauses are tried (Parse)
  bool addressing = false;  //inside Close's address: an utterance has one
  //Can x be said to someone as who they are: a name (John), or an address word (sir, madam: thing.address)?
  static bool Address(uint32_t x) {
    if (IsNameSym(x)) { return true; }
    Term t = terms.Get(x);
    if (t.k != TK::Sym || !t.s) { return false; }
    for (auto [ti, w] : tree.senses[t.s].types) { if (wtypes.types[ti].name == "thing.address") { return true; } }
    return false;
  }

  /******************** SEGMENTING ***********************/
  /* Where does a sentence end? Speech has no periods: a listener hears where the words they have make a whole
     sentence and the next words start another. So: read a window of what comes (SEG_WINDOW tokens), find the cut of
     it into whole utterances that reads best (each its best reading's score, less SENT_PEN: one reading of the words
     beats two that split it, all else equal; pieces no reading makes whole pay FRAG_PEN), and take the first.
     the dog chased the cat the cat ran => the dog chased the cat | the cat ran (not the cat [the cat ran _]: a
     reduced relative pays REDUCED_PEN and needs a gap)
     When the window ends mid-sentence, the cut is planned up to its last whole sentence; if the first sentence
     reaches that far it may go on, and if the sentence after it runs to the edge (SEG_MARGIN) it may have been cut
     short there: either way look further (half a window more), so long sentences aren't cut short
     Distance (DIST_W) is left out of the scores compared: it picks where a phrase attaches within a sentence, and
     would make a phrase at a sentence's end (we played baseball for two hours) cost more than starting the next
     with it (for two hours later I ate). Without it, a fronted phrase pays for its rarer type, so what can close the
     sentence being heard does (late closure). Words help: a sequence adverb starts its sentence (then I ate:
     adverb.seq), a particle ends one (blew the house down: adverb.particle), an object pronoun starts none (him),
     two numbers in a row aren't "or" unless consecutive (by two | four is even). A rising voice (a written ?) gives
     a small bonus to ending there (RISE_W); a pause (a written . or !: writing's stand-in for the pause a speaker
     makes) a bonus to ending there and a cost to going on past it (PAUSE_W): I know the laws. prove that ... is two
     sentences, I know the laws prove that ... one. Cues, never rules: a sentence can still end without one
     PROBLEM: an utterance that is a sentence and also starts a longer one (the dog ran | home) is cut where the
     reading is best; a listener also hears pitch beyond the rise; pauses come only from writing yet. Unknown words (guesses)
     can take any role, so they blur where sentences end: curious reading looks them up first */
  /* Did the voice rise at the cut before token end? rise[i] is a rise on token i's side of a sentence's edge: after it
     when the grammar says a rise after its sentence (grammar.txt order asked: sentence rise; Cat.h dirs.rise), else
     before it (? is it red): either way a cut there is likely */
  static bool RoseAt(const std::vector<bool>& rise, int end) {
    if (dirs.rise) { return end > 0 && end - 1 < rise.size() && rise[end - 1]; }
    return end < rise.size() && rise[end];
  }
  static constexpr int SEG_MOST = 72;  //words heard at once looking for where a sentence ends: then the best cut so far is taken
  int FirstSentence(const std::vector<std::string>& all, int from, const std::vector<bool>* rise = nullptr, const std::vector<bool>* pause = nullptr, const std::vector<bool>* comma = nullptr) {
    int total = all.size() - from;
    //for (int w = SEG_WINDOW; ; w *= 2) {
    for (int w = SEG_WINDOW; ; w += SEG_WINDOW / 2) {  //hear more: half a window at a time (the chart costs the cube of its length)
      windows++;
      Scratch tried;  //only where to cut is wanted (Term.h LETTING TERMS GO)
      int n = std::min(total, w);
      pauses.clear();
      for (int k = 0; comma && k < n; k++) { pauses.push_back(k > 0 && (*comma)[from + k]); }  //the dog, it ran
      stops.clear();
      for (int k = 0; pause && k < n; k++) { stops.push_back(k > 0 && (*pause)[from + k - 1]); }
      Fill(std::vector<std::string>(all.begin() + from, all.begin() + from + n));
      constexpr float NONE = -1e30f;
      std::vector<float> best(n + 1, NONE);
      std::vector<int> back(n + 1, 0);
      std::vector<bool> whole(n + 1, false);
      best[0] = 0;
      const auto any = [](const std::vector<bool>* v) { return v && std::ranges::find(*v, true) != v->end(); };
      const bool cued = any(rise) || any(pause);
      for (int j = 1; j <= n; j++) {
        for (int i = 0; i < j; i++) {
          if (best[i] == NONE) { continue; }
          Result r;
          bool comp = false;
          float nd = 0;
          if (!Close(i, j, r, &comp, &nd)) { continue; }
          float sc = best[i] + r.score + SEG_DIST * (nd - r.score) - SENT_PEN;
          //if (rise && (*rise)[from + j - 1]) { sc += RISE_W; }
          if (rise && RoseAt(*rise, from + j)) { sc += RISE_W; }
          else if (cued && r.Full() && Asks(r.pieces[0])) { sc -= FLAT_PEN; }  //is an ancestor of Sue, with no rise where they're heard
          if (pause) {  //the speaker paused here (a written . or !): likely an end; a pause inside costs
            if ((*pause)[from + j - 1]) { sc += PAUSE_W; }
            for (int k = i; k < j - 1; k++) { if ((*pause)[from + k]) { sc -= PAST_PAUSE_W; } }
          }  //the voice rose here: a question likely ends  //Close charges a piece that isn't whole FRAG_PEN
          if (sc > best[j]) { best[j] = sc; back[j] = i; whole[j] = comp; }
        }
      }
      int e = n;
      if (n < total) {  //cut off: plan to the last whole sentence in the window
        for (int j = n - 1; j > 0; j--) { if (best[j] != NONE && whole[j]) { e = j; break; } }
        //PROBLEM: a sentence the window cuts short (prove that if x is even and y is even then _) can steer the plan:
        //x is two times | some number plus one prove that ... (planning short of the edge broke other cuts)
        //(done: below, a plan ending near the edge hears more before it commits)
      }
      if (std::getenv("TAI_SEG")) {  //FOR TESTING: the cut planned
        std::vector<int> cuts;
        for (int j = e; j > 0; j = back[j]) { cuts.insert(cuts.begin(), j); }
        int i = 0;
        for (int j : cuts) {
          Result r;
          bool comp = false;
          float nd = 0;
          Close(i, j, r, &comp, &nd);
          std::cerr << "  [" << nd << (comp ? "" : " frag") << "]";
          for (int k = i; k < j; k++) { std::cerr << " " << toks[k]; }
          std::cerr << "\n";
          i = j;
        }
        std::cerr << "  --\n";
      }
      std::vector<int> cuts;  //segment ends, in order
      for (int j = e; j > 0; j = back[j]) { cuts.insert(cuts.begin(), j); }
      int c = 0;
      //while (c + 1 < cuts.size() && !whole[cuts[c + 1]]) { c++; }  //trailing pieces stay with it: I ate it the (a broken sentence)
      //PROBLEM: a bare great. after a story sentence is heard as part of it (my car broke great) (done: a piece after a
      //pause is said on its own: my car broke. great.)
      while (c + 1 < cuts.size() && !whole[cuts[c + 1]] && !(pause && (*pause)[from + cuts[c] - 1])) { c++; }  //trailing pieces stay with it: I ate it the (a broken sentence), unless the speaker paused before them
      int first = cuts[c];
      //if (first < e || n == total) { return first; }
      /* A plan whose last sentence ends near the window's edge may have been cut short there (prove that if x is
         even and y is even then _), and pulled the first cut to fit it: hear more before committing, as a listener
         waits when what they heard last isn't done */
      //if (n == total || (first < e && e <= n - SEG_MARGIN)) { return first; }
      /* Where the first sentence ends is decided against the one after it: if that one runs to the window's edge, it
         may have been cut short there (x is odd if and only if x is two times | some number plus one prove that if
         ... then x: the rest, plus y is even, unheard), so hear more first */
      int next = c + 1 < cuts.size() ? cuts[c + 1] : n;
      if (n == total || w >= SEG_MOST || (first < e && next <= n - SEG_MARGIN)) { return first; }
    }
  }

  //Tried for a window cut short, and dropped: a reading cut short needn't leave a hole (then** x), and a plan to well
  //inside the window can share the wrong first cut. Kept for reference:
  ///* Is the sentence read from token i to j still waiting for words: does its reading leave a slot open (_) that
  //   words after j could fill? prove that if x is even and y is even then _ (cut there by the window) */
  //bool Waiting(int i, int j) {
  //  Result r;
  //  bool comp = false;
  //  float nd = 0;
  //  if (!Close(i, j, r, &comp, &nd) || r.pieces.empty()) { return true; }
  //  return Holes(r.pieces[0]);
  //}
  //static bool Holes(uint32_t t) {
  //  Term x = terms.Get(t);
  //  if (x.k == TK::Sym) { return x.v == SYM_GAP; }
  //  for (uint32_t a : x.args) { if (Holes(a)) { return true; } }
  //  return false;
  //}

  ///* The first sentence of the best plan to the last whole sentence ending at or before upto, -1 if none: what the
  //   cut would be without the window's last words (FirstSentence: a plan near the edge is checked against it) */
  //static int FirstCut(const std::vector<float>& best, const std::vector<int>& back, const std::vector<bool>& whole, int upto) {
  //  int e = 0;
  //  for (int j = std::min(upto, (int)best.size() - 1); j > 0; j--) { if (best[j] > -1e29f && whole[j]) { e = j; break; } }
  //  if (!e) { return -1; }
  //  std::vector<int> cuts;
  //  for (int j = e; j > 0; j = back[j]) { cuts.insert(cuts.begin(), j); }
  //  int c = 0;
  //  while (c + 1 < cuts.size() && !whole[cuts[c + 1]]) { c++; }
  //  return cuts[c];
  //}

  //No full parse: cover the input with the fewest spans that did parse
  Result Fragments() {
    int n = toks.size();
    std::vector<int> cnt(n + 1, 1 << 30), from(n + 1, 0);
    std::vector<float> sc(n + 1, 0);
    std::vector<Item> piece(n + 1);
    cnt[0] = 0;
    for (int j = 1; j <= n; j++) {
      for (int i = 0; i < j; i++) {
        if (cnt[i] == (1 << 30)) { continue; }
        for (const Item& it : chart[i][j]) {
          if (cats.Get(it.cat).conj) { continue; }
          int c = cnt[i] + 1;
          float s = sc[i] + it.score;
          if (c < cnt[j] || (c == cnt[j] && s > sc[j])) { cnt[j] = c; sc[j] = s; from[j] = i; piece[j] = it; }
        }
      }
    }
    Result res;
    res.score = sc[n];
    for (int j = n; j > 0; j = from[j]) { res.pieces.insert(res.pieces.begin(), piece[j].term); }
    return res;
  }

  //Does the token have another sense of s's branch in a different concept (bat@animal vs bat@tool)?
  static bool Rival(const std::vector<LexItem>& items, uint32_t s) {
    if (!s) { return false; }
    std::string br = tree.Branch(tree.senses[s].node);
    for (const LexItem& li : items) {
      uint32_t o = HeadSense(li.term);
      if (o && tree.senses[o].node != tree.senses[s].node && tree.Branch(tree.senses[o].node) == br) { return true; }
    }
    return false;
  }

  //First word sense in a term (the word itself, for a lexical item)
  static uint32_t HeadSense(uint32_t t) {
    Term x = terms.Get(t);
    if (x.k == TK::Sym) { return x.s; }
    for (uint32_t a : x.args) { if (uint32_t s = HeadSense(a)) { return s; } }
    return 0;
  }

  void Dump() {
    for (int i = 0; i < toks.size(); i++) {
      std::cout << "  " << toks[i] << "\n";
      for (const Item& it : chart[i][i + 1]) {
        uint32_t hs = HeadSense(it.term);
        std::cout << "      " << CatStr(it.cat) << "  " << TermStr(it.term) << "  (" << it.score << ")";
        if (hs) { std::cout << "  sense " << hs << " of concept #" << tree.senses[hs].node << " " << tree.Name(tree.senses[hs].node) << " > " << tree.Name(tree.nodes[tree.senses[hs].node].parent); }
        std::cout << "\n";
      }
    }
  }
};
//What Parser remembers terms by (Term.h LETTING TERMS GO)
inline const bool HOLD_PARSER = (terms.holders.push_back([](const TermMap::Visit& f) {
  Parser::guardedAs.clear();  //worked out again
  HoldKeys(Parser::literal, f, true);
  HoldKeys(Parser::heardSex, f, false);
  for (auto& [t, c] : Parser::resumed) { t = f(t); }
  for (auto& r : Parser::idiomRules) { r.from = f(r.from); r.to = f(r.to); }
}), true);
inline const bool RELATING = (relate = &Parser::Relate, true);  //Term.h SECOND REFERENTS

//What one sentence was understood as
struct Reading {
  std::vector<std::string> toks;
  std::vector<uint32_t> terms;   //one term for a full parse, several fragments otherwise
  bool full = false;
  float score = 0;
  std::string text;              //as printed: PAST(love(I, my(girlfriend))), fragments as ?? a | b
  std::vector<uint32_t> senses;  //word senses in the terms, in order: which bat, which her (tree.senses[s].node)
  //Flavor flavor;                 //how it was said (Flavor.h): a full parse's (worked out when asked: Tai::FlavorOf)
};

//Every word sense in a term, in order
inline void SensesIn(uint32_t t, std::vector<uint32_t>& out) {
  Term x = terms.Get(t);
  if (x.k == TK::Sym && x.s) { out.push_back(x.s); }
  for (uint32_t a : x.args) { SensesIn(a, out); }
}

/* One sentence => functional form, e.g. "I loved my girlfriend" => PAST(love(I, my(girlfriend))).
   Read in the working context, which it then joins (Context::Observe).
   learn: count the words of a full parse as used (TypeTree::CountUses) and learn said durations; the caller saves */
inline Reading Read(const std::vector<std::string>& words, bool verbose = false, bool learn = false) {
  Reading rd;
  std::vector<std::string> toks = lex.Phrases(lex.Numbers(words));  //four hundred and nineteen => 419, how much => one token
  //rd.toks = toks;
  for (const std::string& w : toks) { if (!lex.InRole("comma", w)) { rd.toks.push_back(w); } }  //its words: commas are pauses (Parser::Parse)
  if (rd.toks.empty()) { return rd; }
  Scratch tried;  //all but what it's read as (Term.h LETTING TERMS GO)
  Parser p;
  Result r = p.Parse(toks);
  Context pre = context.Before(r.pieces);  //its time words may change what's live: read it again in that context
  if (pre.Differs(context)) {
    p = Parser{};
    p.base = &pre;
    r = p.Parse(toks);
  }
  if (verbose) {
    if (!context.events.empty()) { std::cout << "  context: " << context.Str() << "\n"; }
    p.Dump();
    std::cout << "  => " << (r.Full() ? CatStr(r.cat) : "fragments") << ", score " << r.score << ", term #" << r.pieces[0] << "\n";
  }
  if (learn && r.Full()) { tree.CountUses(r.pieces[0]); }
  context.Observe(r.pieces, learn);  //what was said becomes the context for what comes next
  rd.terms = r.pieces;
  rd.full = r.Full();
  //if (rd.full) { rd.flavor = Extract(toks, r.pieces[0]); }  //(FLAVOR)
  rd.score = r.score;
  rd.text = r.Full() ? "" : "?? ";
  for (int i = 0; i < r.pieces.size(); i++) {
    rd.text += (i ? " | " : "") + TermStr(r.pieces[i], true);
    SensesIn(r.pieces[i], rd.senses);
  }
  tried.Keep(rd.terms);
  tried.End();
  return rd;
}

/******************** HEARING ***********************/
/* Text as a listener gets it: words, and the cues a voice gives. A ? is kept as rising pitch (you ate? a question
   said as a statement); a . or ! as a pause (2026-12-16: written text's stand-in for one: without it "I know the
   laws prove that ..." is truly ambiguous). Neither ends a sentence by itself. A comma is a short pause inside one
   (2026-12-21: grammar.txt comma; Heard.comma, the parser's pauses): a cue where a phrase ends, never needed (the
   dog, it ran: Close, COMMA_W). Sentences are found by the parse (Parser::FirstSentence) */
struct Heard {
  std::vector<std::string> toks;  //number phrases and fixed phrases joined (Lexicon::Numbers, Phrases)
  std::vector<bool> rise;         //the voice rose after this token (before it, when the grammar says a rise before its sentence: Parser::RoseAt)
  std::vector<bool> pause;        //the speaker paused after this token (a written . or !)
  std::vector<bool> comma;        //a short pause before this token (a written ,: grammar.txt comma), inside a sentence
  std::vector<std::string> regs;  //the register this token is said in by grammar (whom: formal; a fused form's first word: wanna casual), "" if none
  std::vector<std::string> lastRegs;  //Next's sentence's registers by its words (World::NoteRegister, through regsHeard)
  std::string lastSaid;               //Next's sentence as it was said: its contractions joined (World::AsSaid recounts it so)
  int at = 0;                     //the next sentence starts here
  bool one = false;               //it's all one sentence, as it was written (Article.h): where it ends isn't looked for

  bool Done() const { return at >= toks.size(); }
  //The next sentence's tokens (a final ? for a rise at its end), moving past it
  std::vector<std::string> Next() {
    Parser p;
    int n = one ? 0 : p.FirstSentence(toks, at, &rise, &pause, &comma);
    if (n <= 0) { n = toks.size() - at; }
    //std::vector<std::string> out(toks.begin() + at, toks.begin() + at + n);
    std::vector<std::string> out;  //its words, its commas between them (Parser::Parse hears them as pauses)
    lastRegs.clear();
    lastSaid.clear();
    for (int i = at; i < at + n; i++) {
      if (i > at && comma[i]) { out.push_back(lex.RoleWord("comma")); }
      out.push_back(toks[i]);
      if (i < regs.size() && !regs[i].empty()) { lastRegs.push_back(regs[i]); }
    }
    for (int i = at; i < at + n; i++) {  //as said: a contraction joined again (doesn't, I'm: Token.h marks them)
      std::string w = toks[i];
      if (i > at && comma[i]) { lastSaid += lex.RoleWord("comma"); }
      if (i + 1 < at + n && i < regs.size() && regs[i] == "contracted") { w = ContractNot(w); i++; }
      else if (i + 1 < at + n && i < regs.size() && regs[i] == "joined" && !lex.JoinedForm(toks[i + 1]).empty()) { w += lex.JoinedForm(toks[i + 1]); i++; }
      lastSaid += Sep(lastSaid) + w;
    }
    at += n;
    //if (rise[at - 1]) { out.push_back("?"); }
    std::string mark = lex.RoleWord("rise");  //grammar.txt: said where order asked puts it
    if (dirs.rise && rise[at - 1]) { out.push_back(mark); }
    if (!dirs.rise && rise[at - n]) { out.insert(out.begin(), mark); }
    return out;
  }
};
//A word the lexicon only guesses at (zorp*, North*)
inline bool Unknown(const std::string& tok) {
  Scratch tried;  //(Term.h LETTING TERMS GO)
  for (const LexItem& li : lex.Lookup(tok, false)) { if (TermStr(li.term).find('*') == std::string::npos) { return false; } }
  return true;
}
inline Heard Hear(const std::string& text) {
  Heard h;
  bool risen = false, commaed = false;
  std::string fusedReg;  //a fused form's register, for the word it starts (wanna: want)
  markFused = true;
  std::vector<std::string> words = Tokenize(text, true);
  markFused = false;
  for (const std::string& w : lex.Phrases(lex.Numbers(words))) {
    //if (!w.empty() && w[0] == FUSED_MARK) { fusedReg = lex.RegisterOf(w.substr(1)); continue; }
    if (!w.empty() && w[0] == FUSED_MARK) { fusedReg = w.size() > 1 && w[1] == '=' ? w.substr(2) : lex.RegisterOf(w.substr(1)); continue; }  //=contracted: a form (Token.h)
    //if (w == "?") { if (!h.rise.empty()) { h.rise.back() = true; } continue; }
    //if (w == "?") { if (!h.rise.empty()) { h.rise.back() = true; h.pause.back() = true; } continue; }  //a voice rises, then stops: how did the pig feel? how did the wolf feel?
    if (lex.InRole("rise", w)) {  //a voice rises, then stops: how did the pig feel? how did the wolf feel? (grammar.txt rise)
      if (!h.pause.empty()) { h.pause.back() = true; }
      if (dirs.rise && !h.rise.empty()) { h.rise.back() = true; }
      if (!dirs.rise) { risen = true; }  //a rise before its sentence: on the next word
      continue;
    }
    //if (w == ".") { if (!h.pause.empty()) { h.pause.back() = true; } continue; }
    if (lex.InRole("pause", w)) { if (!h.pause.empty()) { h.pause.back() = true; } continue; }  //grammar.txt pause: before the next sentence wherever it's written
    if (lex.InRole("comma", w)) { commaed = !h.toks.empty(); continue; }  //grammar.txt comma: a short pause before the next word
    //Names in a row are one name: North America, New York (PROBLEM: capitals are the cue, which speech hasn't)
    //(done: the chart has the run whole beside its parts, Parser::NameRun: to Mary John gave a book is two)
    //if (!h.toks.empty() && std::isupper((unsigned char)w[0]) && std::isupper((unsigned char)h.toks.back()[0]) && Unknown(w) && Unknown(h.toks.back())) {
    //  h.toks.back() += " " + w;
    //  continue;
    //}
    h.toks.push_back(w);
    h.regs.push_back(!fusedReg.empty() ? fusedReg : lex.RegisterOf(w));  //wanna, whom
    fusedReg.clear();
    h.rise.push_back(risen);
    risen = false;
    h.pause.push_back(false);
    h.comma.push_back(commaed);
    commaed = false;
  }
  return h;
}

//Text => one Reading per sentence (found by the parse: Heard). Sentences share the working context, so earlier ones
//pick the senses of later ones: "We played baseball. The bat flew." => the baseball bat
inline std::vector<Reading> Understand(const std::string& text, bool verbose = false, bool learn = false) {
  std::vector<Reading> out;
  //for (const std::vector<std::string>& toks : Sentences(text)) { out.push_back(Read(toks, verbose, learn)); }  //split at . ! ?
  for (Heard h = Hear(text); !h.Done();) { out.push_back(Read(h.Next(), verbose, learn)); }
  return out;
}

//Text => functional form, one line per sentence
inline std::string Translate(const std::string& text, bool verbose = false, bool learn = false) {
  std::string out;
  for (const Reading& r : Understand(text, verbose, learn)) { out += Sep(out, "\n") + r.text; }
  return out;
}
