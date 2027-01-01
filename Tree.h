#pragma once
#include <algorithm>
#include <bit>
#include <charconv>
#include <map>
#include <optional>
#include <cmath>
#include <fstream>
#include <iostream>
#include <iterator>
#include <sstream>
#include <string>
#include <tuple>
#include <unordered_map>
#include <vector>
#include "Belief.h"
#include "Types.h"
#include "Undo.h"

/******************** TYPE TREE ***********************/
/* The dictionary as one IS-A tree of concepts, stored in Data/dict.bin (binary, see BINARY FORMAT).
     concept                         root: everything is a concept
       action                        branches: action (all verbs), noun, pronoun, adjective, adverb, ...
         feeling  (= feel)           a concept, named by its canonical sense, with synonyms
           loving (= love)           loving IS-A feeling IS-A action IS-A concept
   A sense is one meaning of a spelling: its concept, its types (types.txt) and how often it's been seen.
   A spelling can have several senses in different concepts (homographs): bat the animal, bat the club.
   Each concept has one canonical sense (its name) and synonym senses (me = I, feeling = feel).
   A sense's first type decides its branch (a noun only goes under noun); later types are other uses of the
   same concept (love: action.trans, thing@0.3).
   Deriving from a synonym derives from its concept, so defining under "feel" puts the word under "feeling".
   Canonical names: verbs are named by their gerund (running = run), since "running IS-A moving" reads as
   concept > concept. Pronouns by their object form (me = I).
   Concepts and senses are referred to by ID (0 = none). The IDs stay the same through dict.bin, so stored
   statements can refer to them. The tree changes as the program learns: Define, AddSynonym, MakeCanon, Move,
   Revoke, then Save */

//Gerund spelling: run => running, make => making, die => dying, see => seeing, be => being
inline std::string Gerund(const std::string& v) {
  if (const size_t sp = v.find(' '); sp != std::string::npos) { return Gerund(v.substr(0, sp)) + v.substr(sp); }  //put on: putting on (Lexicon.h TWO-WORD VERBS)
  auto vowel = [](char c) { return std::string("aeiou").contains(c); };
  int n = v.size();
  if (n > 2 && v.ends_with("ie")) { return v.substr(0, n - 2) + "ying"; }
  if (n > 2 && v[n - 1] == 'e' && !std::string("eoy").contains(v[n - 2])) { return v.substr(0, n - 1) + "ing"; }
  //One syllable ending consonant-vowel-consonant doubles the consonant: run, swim, sit
  //FIX: longer words depend on stress (begin => beginning, visit => visiting), which spelling can't show
  int groups = 0;
  for (int i = 0; i < n; i++) { if (vowel(v[i]) && (i == 0 || !vowel(v[i - 1]))) { groups++; } }
  const bool second = groups == 2 && n > 4 && (v.starts_with("be") || v.starts_with("for"));  //said hard at the end: begin, forget
  if ((groups == 1 || second) && n >= 3 && !vowel(v[n - 1]) && vowel(v[n - 2]) && !vowel(v[n - 3]) && !std::string("wxy").contains(v[n - 1])) {
    return v + v[n - 1] + "ing";
  }
  return v + "ing";
}

//Verbs (not modals: can, will have no gerund) get their gerund as the concept name
inline bool NamedByGerund(const TypeList& tl) {
  return !tl.empty() && wtypes.types[tl[0].first].pos == "action" && wtypes.types[tl[0].first].cls != "modal";
}

/******************** PROPERTIES ***********************/
/* Open-ended facts about a concept, inherited down the tree unless a concept has its own. Other projects add
   their own keys (vision: size to judge distance from image size; audio: size from loudness of steps).
   A derived concept makes things more specific: its own range must lie inside the one it would inherit
   (dog size within animal size), checked on set, move and load. Its own word list or flag replaces the inherited one.
   Learning a sighting outside an ancestor's range widens that ancestor too (a 1.5m dog means animals can be 1.5m)
     range    lasts 1h..2.5h..3.5h      shortest..typical..longest, in base units (seconds, meters, kg)
              size 3cm..15cm..40cm      a single value is all three; lo..hi has typical = their geometric mean
              x5 at the end = seen 5 times: learned ranges (TypeTree::LearnProp) weigh new sightings by it
     words    uses body mouth           a list of names
     flag     state / state no          present or switched off for this concept and those under it
   Units: ms s min h d y (time), mm cm m km (length: m is meters, minutes are min), g kg (mass).
   Text form keeps 6 significant digits */
struct Unit { const char* name; double f; char dim; };
inline constexpr Unit UNITS[] = {{"y", 31557600, 't'}, {"d", 86400, 't'}, {"h", 3600, 't'}, {"min", 60, 't'}, {"s", 1, 't'}, {"ms", 0.001, 't'},
                                 {"km", 1000, 'l'}, {"m", 1, 'l'}, {"cm", 0.01, 'l'}, {"mm", 0.001, 'l'}, {"kg", 1, 'w'}, {"g", 0.001, 'w'},
                                 {"m/s", 1, 'v'}, {"km/h", 1 / 3.6, 'v'},  //speed: m/s (a walk 1.4m/s = 5km/h)
                                 {"C", 1, 'c'}};                           //temperature: degrees Celsius

struct Prop {
  bool range = false;
  char dim = 0;                    //unit kind of a range: 't' time, 'l' length, 'w' mass, 'v' speed, 'c' temperature, 0 none
  double lo = 0, typ = 0, hi = 0;  //base units
  uint32_t seen = 0;               //sightings learned into the range
  std::vector<std::string> words;  //word list, or a flag (empty = on, "no" = off)
  bool operator==(const Prop&) const = default;

  bool On() const { return !range && (words.empty() || words[0] != "no"); }
  bool Has(const std::string& w) const { return IsIn(w, words); }
};

//"2.5h" => 9000 seconds, dim 't'. false if not a number
inline bool ParseQty(const std::string& s, double& v, char& dim) {
  const char* e = s.data() + s.size();
  auto r = std::from_chars(s.data(), e, v);
  if (r.ec != std::errc() || r.ptr == s.data()) { return false; }
  std::string u(r.ptr, e);
  dim = 0;
  if (u.empty()) { return true; }
  for (const Unit& x : UNITS) { if (u == x.name) { v *= x.f; dim = x.dim; return true; } }
  return false;
}

//A number token: 419, -5, 2.5, 2/3, 11/3, 50% (= 0.5). false if it isn't one
inline bool NumberToken(const std::string& s, double& v) {
  if (s.size() > 1 && s.back() == '%') {
    if (!NumberToken(s.substr(0, s.size() - 1), v)) { return false; }
    v /= 100;
    return true;
  }
  size_t sl = s.find('/');
  char dim;
  if (sl == std::string::npos) { return ParseQty(s, v, dim) && dim == 0; }
  double a, b;
  if (!ParseQty(s.substr(0, sl), a, dim) || dim || !ParseQty(s.substr(sl + 1), b, dim) || dim || b == 0) { return false; }
  v = a / b;
  return true;
}

//An amount that may be uncertain: a few => 2..3..5, a few hundred => 200..300..500, two => 2..2..2
struct Amount {
  double lo = 0, typ = 0, hi = 0;
  static Amount Of(double v) { return {v, v, v}; }
  bool Exact() const { return lo == hi; }
  Amount operator+(const Amount& o) const { return {lo + o.lo, typ + o.typ, hi + o.hi}; }
  Amount operator*(const Amount& o) const {  //both may be negative: take the extremes
    double a = lo * o.lo, b = lo * o.hi, c = hi * o.lo, d = hi * o.hi;
    return {std::min({a, b, c, d}), typ * o.typ, std::max({a, b, c, d})};
  }
  Amount operator-() const { return {-hi, -typ, -lo}; }
};

//An amount token: a number token, a range lo..typ..hi (200..300..500) or lo..hi (2..3, 10%..15%). false if neither
inline bool AmountToken(const std::string& s, Amount& a) {
  size_t d1 = s.find("..");
  if (d1 == std::string::npos) {
    double v;
    if (!NumberToken(s, v)) { return false; }
    a = Amount::Of(v);
    return true;
  }
  size_t d2 = s.find("..", d1 + 2);
  if (d2 == std::string::npos) {  //lo..hi: a plain range, typical in the middle
    if (!NumberToken(s.substr(0, d1), a.lo) || !NumberToken(s.substr(d1 + 2), a.hi)) { return false; }
    a.typ = (a.lo + a.hi) / 2;
    return true;
  }
  return NumberToken(s.substr(0, d1), a.lo) && NumberToken(s.substr(d1 + 2, d2 - d1 - 2), a.typ) && NumberToken(s.substr(d2 + 2), a.hi);
}

//9000, 't' => "2.5h": the largest unit the value reaches
inline std::string QtyStr(double v, char dim) {
  std::string unit;
  double f = 1;
  for (const Unit& x : UNITS) {
    if (x.dim != dim) { continue; }
    unit = x.name;
    f = x.f;
    if (std::abs(v) >= x.f || (v == 0 && x.f == 1)) { break; }  //0 in the base unit: 0s, not 0ms
  }
  char buf[32];
  std::snprintf(buf, sizeof buf, "%.6g", v / f);
  return buf + unit;
}

//"lasts 1h..2.5h..3.5h x2" / "uses body mouth" / "state"
inline bool ParseProp(const std::string& text, std::string& key, Prop& p, std::string& err) {
  std::stringstream ss(text);
  std::vector<std::string> ws;
  for (std::string w; ss >> w;) { ws.push_back(w); }
  if (ws.empty()) { err = "empty property"; return false; }
  key = ws[0];
  p = Prop{};
  double v;
  char dim;
  if (ws.size() < 2 || !ParseQty(ws[1].substr(0, ws[1].find("..")), v, dim)) {
    p.words.assign(ws.begin() + 1, ws.end());
    return true;
  }
  std::vector<double> vals;
  std::string r = ws[1];
  for (size_t a = 0; a != std::string::npos;) {
    size_t b = r.find("..", a);
    std::string part = r.substr(a, b == std::string::npos ? std::string::npos : b - a);
    char d;
    if (!ParseQty(part, v, d) || (d != dim)) { err = "bad range '" + r + "' (mixed or unknown units?)"; return false; }
    vals.push_back(v);
    a = b == std::string::npos ? b : b + 2;
  }
  if (vals.size() > 3) { err = "a range is lo..typical..hi: " + r; return false; }
  p.range = true;
  p.dim = dim;
  p.lo = vals[0];
  p.hi = vals.back();
  p.typ = vals.size() == 3 ? vals[1] : vals.size() == 2 ? std::sqrt(std::max(0.0, vals[0] * vals[1])) : vals[0];
  if (!(p.lo <= p.typ && p.typ <= p.hi)) { err = "range must go lo <= typical <= hi: " + r; return false; }
  if (ws.size() > 2) {
    if (ws.size() > 3 || ws[2][0] != 'x') { err = "after a range only xN (times seen): " + text; return false; }
    p.seen = std::strtoul(ws[2].c_str() + 1, nullptr, 10);
  }
  return true;
}

inline std::string PropStr(const std::string& key, const Prop& p) {
  std::string out = key;
  if (p.range) {
    out += " " + QtyStr(p.lo, p.dim);
    if (p.hi != p.lo) { out += ".." + QtyStr(p.typ, p.dim) + ".." + QtyStr(p.hi, p.dim); }
    if (p.seen) { out += " x" + std::to_string(p.seen); }
  }
  for (const std::string& w : p.words) { out += " " + w; }
  return out;
}

struct Sense {
  uint32_t sym = 0;   //spelling, as printed
  uint32_t node = 0;  //concept it names
  TypeList types;     //empty for pure concept names (concept, action, running)
  uint32_t uses = 0;  //times seen in parsed text (./tai -learn). Revoking a noun's name promotes its most used synonym
  bool live = false;
  uint8_t lang = 0;   //the language it's a word of (TypeTree::langs; 0: English). See LANGUAGES
  uint32_t reg = 0;   //its register: a pragmatic flavor concept (casual, formal, rude: kid for child), 0 neutral. See REGISTER
  uint32_t gram = 0;  //a grammatical feature its language agrees with (feminine: maison; nominative: je), 0 the plain form. See GRAMMATICAL
  bool operator==(const Sense&) const = default;
};

/* A slot: something every kind under a class says about itself (Tree.h SLOTS). key: the concept the slot is
   (purpose). A declaration (val 0) says the kinds below have it, need: must have it (tool: purpose!).
   A filling gives the value as a meaning: a term ID (Term.h), its words by sense ID, so it means the same concepts
   whatever they're later called (hammer: purpose GERUND(hitting(_, PLURAL(nail)))). Equal meanings, equal IDs */
struct Slot {
  uint32_t key = 0;
  bool need = false;
  uint32_t val = 0;
  Sure sure = GIVEN;  //how sure the value is (learned from someone: their trust), Belief.h
  Share share = ALL;  //how many of the kind it holds for: some dogs bite 0.01..0.99, no penguin flies 0..0
  Share told = ALL;   //how many it was said to hold for; share is estimated from it and the exceptions (World::Revise)
  std::vector<uint64_t> known;  //a rule's knowledge bits: bit i, the node's i-th kind is known to follow it (KNOWLEDGE)
  bool operator==(const Slot&) const = default;
};

//A slot value as a kind has it: its own (from: the kind), or inherited (from: the ancestor it came from). known: its
//own, or a rule it's known to follow (a knowledge bit), not just a default it's assumed to
struct SlotEntry : Slot {
  uint32_t from = 0;
  bool known = false;
  uint32_t via = 0;  //the property it comes by (World.h FEATURES), 0: a value of its own kind or one above
};

/* Another parent besides the primary one (Node.parent: what the concept is, where it's named and inherits its
   properties). share: how many of it are one (all knives are weapons: 1..1, an IS-A link; some dogs are tools:
   0.01..0.99, not inherited); sure: how sure (Belief.h) */
struct Link {
  uint32_t parent = 0;
  Share share = ALL;
  Sure sure = GIVEN;
  Share told{-1, -1};  //as said (birds are carnivorous: all), when share is estimated from exceptions (World::Revise); unset: share
                       //PROBLEM: not saved in dict.bin: a link loaded keeps its estimate and isn't estimated again
  bool one = false;    //the kind itself is one of parent, not each of its own (dogs are a species: Rex isn't one). See ONES
  Share Told() const { return told.lo < 0 ? share : told; }
  bool IsKind() const { return !one && share.All() && sure.Believed(); }  //each of it is one of parent too
  bool operator==(const Link&) const = default;
};

//One kind of thing heard at some place beside a concept, and how often: eating: food, in slot 1, 12 times
struct Company {
  uint32_t at = 0;    //which argument (0 subject), WITH, or BY + a preposition's concept: hitting BY with: tool
  uint32_t kind = 0;
  float n = 0;
  static constexpr uint32_t WITH = 8, BY = 16;
  bool operator==(const Company&) const = default;
};

struct Node {
  uint32_t name = 0;           //sense ID of the canonical word
  uint32_t parent = 0;         //node ID, 0 = root
  std::vector<uint32_t> kids;  //node IDs, in order
  std::vector<uint32_t> syns;  //sense IDs of the other words for this concept, in order
  std::string pre;             //comment lines just above it in the text form, kept through save/load
  bool live = false;           //false for unused IDs and revoked concepts
  //What each argument is expected to be, in term order (fly(s), eat(s, o)): per slot, concept IDs it should be
  //under (any of them), empty = anything. Empty list = inherit the parent's. See TypeTree::Fits
  std::vector<std::vector<uint32_t>> expect;
  //Topics: concepts this one comes up with (bat@tool: baseball). Links count both ways. See TypeTree::Sim
  std::vector<uint32_t> rel;
  //What it was heard with (LEARNED EXPECTATIONS), and what that comes to: expect and rel as learned
  std::vector<Company> heard;
  std::vector<std::vector<uint32_t>> learnt;
  std::vector<uint32_t> near;
  std::map<std::string, Prop> props;  //see PROPERTIES. Inherited: TypeTree::PropOf
  std::vector<Slot> slots;            //see SLOTS. Inherited: TypeTree::SlotVals, Missing
  Sure sure = GIVEN;                  //how sure it is that this concept is under its parent (GIVEN: entered by hand)
  std::vector<Link> also;             //more parents (see LINKS): all knives are weapons, some dogs are tools
  std::vector<uint32_t> ones;         //a group met (my sister and I): who or what is one of it, in order. See ONES
  bool operator==(const Node&) const = default;
};

/******************** ONES ***********************/
/* Something in particular (Rex, a tree in the forest) is a concept too: a node like any other, under its kind, with its own links,
   slots and properties. Two ways of being under something:
     a kind of   dog under animal: what's under dog is under animal too (Is)
     one of      Rex, of dogs: so one of animals, and of whatever else dogs are a kind of. A kind can be one of something as well
                 (dogs are a species: Link.one), which goes no further: Rex is no species (OneOf)
   A one lives with who told of it, not in the dictionary: it's inside its referent (World.h Entity.node), so it's kept, undone and
   forgotten with it, and no dictionary saved or copied has any. Its number is ONES + the referent's; what goes over the whole tree
   (n < nodes.size()), or over a kind's kids, finds only kinds */
constexpr uint32_t ONES = 1u << 30;
constexpr uint32_t EVENTS = 1u << 29;  //...of which ONES + EVENTS + n is something that happened (World.h EVENTS)
//Out of line: nodes[n] is read more than anything else, and n is hardly ever a one
[[gnu::noinline, gnu::cold]] inline const Node& OneAt(uint32_t id);  //the node of referent id (World.h)
[[gnu::noinline, gnu::cold]] inline Node& OneToChange(uint32_t id);  //the same, noted (Undo.h)
struct Nodes : Bank<Node> {
  using Bank<Node>::Bank;
  using Bank<Node>::operator=;
  const Node& operator[](size_t i) const { if (i >= ONES) [[unlikely]] { return OneAt(i - ONES); } return v[i]; }
  Node& operator[](size_t i) { if (i >= ONES) [[unlikely]] { return OneToChange(i - ONES); } Touch(i); return v[i]; }
};

//Which load of a dictionary a tree is (Core.h: core concepts are resolved again for another); copies keep it, and
//trees compare equal whatever load they're from
struct TreeGen {
  uint64_t v = 0;
  bool operator==(const TreeGen&) const { return true; }
  static uint64_t Next() { static uint64_t n = 0; return ++n; }
};

struct TypeTree {
  //std::vector<Node> nodes{Node{}};
  //std::vector<Sense> senses{Sense{}};
  Nodes nodes{Node{}};         //what changes is noted (Undo.h): a correction puts it back
  Bank<Sense> senses{Sense{}};
  std::vector<uint32_t> roots;
  //std::unordered_map<std::string, std::vector<uint32_t>> spell;  //lowercase spelling => live sense IDs
  LogMap<std::unordered_map<std::string, std::vector<uint32_t>>> spell;  //lowercase spelling => live sense IDs
  std::string tail;                                              //comment lines after the last node
  std::vector<std::string> langs{"en"};                          //languages its words are in (LANGUAGES)
  TreeGen gen;                                                   //which load it is (Core.h)
  //The mind's own dictionary: what changes in it is noted (Undo.h)
  void Note() { nodes.logs = senses.logs = spell.logs = true; Watch(roots); Watch(tail); Watch(langs); Watch(spoken); Watch(spokenAll); Watch(placed); }
  bool operator==(const TypeTree&) const = default;

  /******************** LOOKUP ***********************/
  std::vector<uint32_t>& KidsOf(uint32_t parent) { return parent ? nodes[parent].kids : roots; }
  std::string Spell(uint32_t s) const { return syms.Name(senses[s].sym); }
  std::string Name(uint32_t n) const { return Spell(nodes[n].name); }
  bool IsCanon(uint32_t s) const { return nodes[senses[s].node].name == s; }
  uint32_t Canon(uint32_t s) const { return s ? nodes[senses[s].node].name : 0; }  //sense I => sense me

  std::vector<uint32_t> SensesOf(const std::string& w) const {
    auto it = spell.find(Lower(w));
    return it == spell.end() ? std::vector<uint32_t>{} : it->second;
  }

  //The sense of spelling w in concept n, 0 if n has no such word
  uint32_t SenseIn(const std::string& w, uint32_t n) const {
    for (uint32_t s : SensesOf(w)) { if (senses[s].node == n) { return s; } }
    return 0;
  }

  std::vector<uint32_t> NodeSenses(uint32_t n) const {
    std::vector<uint32_t> out{nodes[n].name};
    out.insert(out.end(), nodes[n].syns.begin(), nodes[n].syns.end());
    return out;
  }

  /******************** LANGUAGES ***********************/
  /* Concepts aren't words. A concept is its node; its name sense is its key, how the code and the dictionary's text
     refer to it, and what a meaning holds in normal form (CanonTerm: every word for it => its key). Words are senses,
     each in a language (Sense.lang: langs, en first): the name sense is also an English word when it has word types
     (dog: thing); without them it's a key only (running, unnamed bird 1 once it's called songbird). Synonyms are words
     of any language (= [fr] chien: thing). Reading takes the words of the language being read (WordSenses); speaking
     says a concept by its word in the language spoken (WordFor, Called), its key when it has none; the code finds
     concepts by key (Find: keys first), so a word of another language never stands for one (chat: talk, not cat).
     PROBLEM: grammar (types.txt, Parser, Speak's word order and endings, irregular.txt) is still English's only
     REGISTER: a word can belong to a register (Sense.reg: casual, formal, rude, the dictionary's pragmatic flavors;
     = kid: thing (casual) under child): the same concept, said a certain way. Speaking takes a neutral word (WordFor)
     unless a register is wanted (WordIn, Speak.h REGISTER); reading keeps the word's sense, so how it was said is a
     flavor mark beside the meaning (Flavor.h), carried into another language's word of that register */
  int LangId(const std::string& l) {
    for (int i = 0; i < langs.size(); i++) { if (langs[i] == l) { return i; } }
    if (langs.size() >= 255) { return -1; }
    langs.push_back(l);
    return (int)langs.size() - 1;
  }
  int LangOf(const std::string& l) const {
    for (int i = 0; i < langs.size(); i++) { if (langs[i] == l) { return i; } }
    return -1;
  }
  bool IsKey(uint32_t s) const { return s && senses[s].live && nodes[senses[s].node].name == s; }
  bool IsWord(uint32_t s) const { return s && senses[s].live && !senses[s].types.empty(); }
  //Senses spelled w that are words of language lg (a key without word types isn't one)
  std::vector<uint32_t> WordSenses(const std::string& w, int lg) const {
    std::vector<uint32_t> out;
    for (uint32_t s : SensesOf(w)) { if (IsWord(s) && senses[s].lang == lg) { out.push_back(s); } }
    return out;
  }
  //The word concept n is said with in language lg: its name if that's a word of lg, else its first synonym in lg; 0 if none
  uint32_t WordFor(uint32_t n, int lg) const {
    if (!n || !nodes[n].live) { return 0; }
    uint32_t k = nodes[n].name;
    if (IsWord(k) && senses[k].lang == lg) { return k; }
    //for (uint32_t s : nodes[n].syns) { if (IsWord(s) && senses[s].lang == lg) { return s; } }
    //for (uint32_t s : nodes[n].syns) { if (IsWord(s) && senses[s].lang == lg && !senses[s].reg) { return s; } }  //a neutral word (child, not kid)
    for (uint32_t s : nodes[n].syns) { if (IsWord(s) && senses[s].lang == lg && !senses[s].reg && !Case(s)) { return s; } }  //a neutral word (child, not kid), not a case form (je)
    for (uint32_t s : nodes[n].syns) { if (IsWord(s) && senses[s].lang == lg && !senses[s].reg) { return s; } }
    for (uint32_t s : nodes[n].syns) { if (IsWord(s) && senses[s].lang == lg) { return s; } }
    return 0;
  }
  /* GRAMMATICAL: a word's grammatical feature (Sense.gram, a concept under grammatical: = [fr] maison: thing (feminine);
     = [fr] je: pronoun (nominative)): what its language's grammar agrees with or says it for, not what it means.
     A gender (masculine, feminine) is the noun's: its determiners, adjectives and participles take that form (Speak.h
     AGREEMENT); a case (nominative, disjunctive) is a pronoun form said in that place: je before the verb, moi after
     a preposition, me the plain (object) form */
  //Is sense s a case form (its feature under case)?
  bool Case(uint32_t s) const {
    if (!s || !senses[s].gram) { return false; }
    for (uint32_t a = nodes[senses[s].gram].parent; a; a = nodes[a].parent) { if (Name(a) == "case") { return true; } }
    return false;
  }
  //n's word in language lg with feature g (me, nominative: je), 0 if none
  uint32_t WordWith(uint32_t n, int lg, uint32_t g) const {
    if (!n || !nodes[n].live || !g) { return 0; }
    if (uint32_t k = nodes[n].name; IsWord(k) && senses[k].lang == lg && senses[k].gram == g) { return k; }
    for (uint32_t s : nodes[n].syns) { if (IsWord(s) && senses[s].lang == lg && senses[s].gram == g) { return s; } }
    return 0;
  }
  //n's word in language lg of register r (child, casual: kid), 0 if none (REGISTER)
  uint32_t WordIn(uint32_t n, int lg, uint32_t r) const {
    if (!n || !nodes[n].live || !r) { return 0; }
    if (uint32_t k = nodes[n].name; IsWord(k) && senses[k].lang == lg && SenseReg(k) == r) { return k; }  //learned so (hoosegow: slang)
    for (uint32_t s : nodes[n].syns) { if (IsWord(s) && senses[s].lang == lg && senses[s].reg == r) { return s; } }
    return 0;
  }
  //A word's register: a synonym's own, or a concept's key's (its register property: a word its entry marks as slang,
  //learned as a concept of its own), 0 neutral
  uint32_t SenseReg(uint32_t s) const {
    if (!s || s >= senses.size()) { return 0; }
    if (senses[s].reg) { return senses[s].reg; }
    if (!IsKey(s)) { return 0; }
    auto it = nodes[senses[s].node].props.find("register");
    if (it == nodes[senses[s].node].props.end() || it->second.words.empty()) { return 0; }
    std::string err;
    return Find(it->second.words[0], err);
  }
  //What n is called in language lg: its word, else its key
  std::string Called(uint32_t n, int lg = 0) const { uint32_t s = WordFor(n, lg); return s ? Spell(s) : Name(n); }

  /* A concept from a reference:  word         (must have one sense)
                                  word@parent  (the sense whose concept is under parent: bat@animal)
                                  #id          (concept ID)
     0 + err if missing or ambiguous */
  uint32_t Find(const std::string& ref, std::string& err) const {
    if (ref.starts_with("#")) {
      uint32_t id = std::strtoul(ref.c_str() + 1, nullptr, 10);
      if (id && id < nodes.size() && nodes[id].live) { return id; }
      err = "no concept " + ref;
      return 0;
    }
    size_t at = ref.find('@', 1);
    std::string word = ref.substr(0, at), par = at == std::string::npos ? "" : Lower(ref.substr(at + 1));
    std::vector<uint32_t> hits;
    for (int keys = 1; keys >= 0 && hits.empty(); keys--) {  //a concept's key first, then any word for it (LANGUAGES)
      for (uint32_t s : SensesOf(word)) {
        uint32_t n = senses[s].node;
        if (keys && !IsKey(s)) { continue; }
        if (IsIn(n, hits)) { continue; }
        if (par.empty() || (nodes[n].parent && Lower(Name(nodes[n].parent)) == par)) { hits.push_back(n); }
      }
    }
    if (hits.size() == 1) { return hits[0]; }
    if (hits.empty()) { err = "no word '" + ref + "'"; return 0; }
    //One made by hand beside ones looked up (action the branch, and action the noun met looking up blow):
    //the hand-made one is what code and the dictionary text mean by the bare name
    std::vector<uint32_t> made;
    for (uint32_t n : hits) { if (!nodes[n].props.contains("from")) { made.push_back(n); } }
    if (made.size() == 1 && par.empty()) { return made[0]; }
    err = "'" + ref + "' is ambiguous, use one of:";
    for (uint32_t n : hits) { err += " " + word + "@" + Name(nodes[n].parent) + " (#" + std::to_string(n) + ")"; }
    return 0;
  }

  //The sense a reference means: word@parent => that spelling in that concept, #id => the concept's name
  uint32_t FindSense(const std::string& ref, std::string& err) const {
    uint32_t n = Find(ref, err);
    if (!n) { return 0; }
    return ref.starts_with("#") ? nodes[n].name : SenseIn(ref.substr(0, ref.find('@', 1)), n);
  }

  bool IsAnc(uint32_t n, uint32_t anc) const {
    for (; n; n = nodes[n].parent) { if (n == anc) { return true; } }
    return false;
  }

  /******************** LINKS ***********************/
  /* A concept can be more than one thing: its primary parent (the tree), and more parents (Node.also). Is(n, anc)
     follows both, but only links that hold for all members and are believed: all knives are weapons makes a knife a
     weapon; some dogs are tools doesn't make a dog a tool. IsAnc follows the primary tree only (structure: moving,
     naming, properties) */
  bool Is(uint32_t n, uint32_t anc, int depth = 0) const {
    if (!n || !anc || depth > 32) { return false; }
    if (n == anc) { return true; }
    if (Is(nodes[n].parent, anc, depth + 1)) { return true; }
    //for (const Link& l : nodes[n].also) { if (l.share.All() && l.sure.Believed() && Is(l.parent, anc, depth + 1)) { return true; } }
    for (const Link& l : nodes[n].also) { if (l.IsKind() && Is(l.parent, anc, depth + 1)) { return true; } }
    return false;
  }
  static bool IsOne(uint32_t n) { return n >= ONES; }
  //Is n one of y (ONES)? Rex: of dogs and all they are; a kind: only of what it's itself said to be one of, and all that is
  bool OneOf(uint32_t n, uint32_t y) const {
    if (IsOne(n)) { return Is(n, y); }
    return n && std::ranges::any_of(nodes[n].also, [&](const Link& l) { return l.one && !l.share.None() && l.sure.Believed() && Is(l.parent, y); });
  }

  //n and everything it is, nearest first (primary parents, then the other full links)
  std::vector<uint32_t> Lineage(uint32_t n) const {
    std::vector<uint32_t> out{n};
    for (int i = 0; i < out.size() && out.size() < 256; i++) {
      uint32_t c = out[i];
      auto add = [&](uint32_t p) { if (p && !IsIn(p, out)) { out.push_back(p); } };
      add(nodes[c].parent);
      for (const Link& l : nodes[c].also) { if (l.IsKind()) { add(l.parent); } }
    }
    return out;
  }

  //Is n a property (World.h PROPERTIES: a kind of property, holding a feature kinds link to)?
  bool IsProperty(uint32_t n) const { return n && nodes[n].parent && Name(nodes[n].parent) == "property"; }

  //n's own link to y (primary or another), nullptr if none. The primary one is all, as sure as n's place
  /* What a quality can be said of (TAI.h WHAT A PROPERTY IS SAID OF): its scale's saidof, a kind (temperature: physical thing); 0 not
     settled. Applies: can adjective concept a be said of kind k (1), or only of something else (0: a cold night); -1 not known */
  uint32_t SaidOf(uint32_t a) const { return Named(a, "saidof"); }
  //...and of a doing: can k do it (at 0), can it be done to k (1)? What any of can (anyby animal, anyto food), and what only those can
  //(onlyby, onlyto) are told apart: only animals sleep, and any can; only animals fly by themselves, and not any
  /* Who does it, as far as it's found out for itself, isn't who alone can (mostby animal, mostto food): others may, with no example met yet.
     Those met or told of are kept (alsoby Venus flytrap or company; alsoto), and so is who can't (neverby). 0 for what's outside
     what's usual too, for what's said of it may mean what goes with it (ate the plate: the food on it): Told says if that's for sure */
  int Applies(uint32_t a, uint32_t k, uint32_t at = 0) const {
    if (!k || !a) { return -1; }
    if (IsVerbConcept(a)) {
      if (at > 1) { return -1; }
      if (Among(a, at ? "neverto" : "neverby", k)) { return 0; }
      if (const uint32_t y = Named(a, at ? "anyto" : "anyby"); y && Is(k, y)) { return 1; }
      if (Among(a, at ? "alsoto" : "alsoby", k)) { return 1; }
      //const uint32_t y = Named(a, at ? "onlyto" : "onlyby");
      const uint32_t y = OnlyOrMost(a, at);
      return y && Outside(k, y) && !Despite(a, k, at) ? 0 : -1;
    }
    const uint32_t y = SaidOf(a);
    if (!y) { return -1; }
    if (Is(k, y)) { return 1; }
    if (const uint32_t z = Named(a, "alsoof"); z && Is(k, z)) { return 1; }  //told of something that isn't one
    return Outside(k, y) ? 0 : -1;
  }
  uint32_t OnlyOrMost(uint32_t a, uint32_t at) const { const uint32_t y = Named(a, at ? "onlyto" : "onlyby"); return y ? y : Named(a, at ? "mostto" : "mostby"); }
  //Was it told that k can't, or that only others can?
  bool Told(uint32_t a, uint32_t k, uint32_t at) const { const uint32_t y = Named(a, at ? "onlyto" : "onlyby"); return Among(a, at ? "neverto" : "neverby", k) || (y && Outside(k, y)); }
  //The kinds a property of n's own lists: alsoby Venus flytrap or company
  std::vector<uint32_t> Listed(uint32_t n, const std::string& key) const {
    std::vector<uint32_t> out;
    const auto it = nodes[n].props.find(key);
    if (it == nodes[n].props.end()) { return out; }
    std::string name;
    const auto end = [&]() { if (const uint32_t k = name.empty() ? 0 : NounCalled(name)) { out.push_back(k); } name.clear(); };
    for (const std::string& w : it->second.words) { if (w == "or") { end(); } else { name += Sep(name) + w; } }
    end();
    return out;
  }
  bool Among(uint32_t n, const std::string& key, uint32_t k) const { const std::vector<uint32_t> ks = Listed(n, key); return std::ranges::any_of(ks, [&](uint32_t x) { return Is(k, x); }); }
  //Has doing a been heard with k's kind all the same, often enough not to be a slip (a wolf eats a pig, though only food is eaten)?
  bool Despite(uint32_t a, uint32_t k, uint32_t at) const {
    std::map<uint32_t, float> got;
    HeardAt(a, at, got);
    float n = 0;
    for (const auto& [x, c] : got) { if (nodes[nodes[x].parent].parent && nodes[x].parent != BranchNode(x) && Is(k, x)) { n += c; } }  //(more than a thing)
    return n >= FEWEST;
  }
  bool Denied(uint32_t k, uint32_t y) const { for (; k; k = nodes[k].parent) { if (const Link* l = LinkTo(k, y); l && l->share.None()) { return true; } } return false; }
  //Is k known not to be one of y? Of a base made (IsBase), only when judged so (TAI.h LinkBase); else it's a word heard, and not known yet what it is
  bool Outside(uint32_t k, uint32_t y) const {
    if (IsVerbConcept(k) && !IsVerbConcept(y)) { return true; }  //a walk: something done, no thing with a temperature
   
    if (Is(k, y)) { return false; }
    if (!IsBase(y)) {  //a word only heard as a thing (TAI.h AsThing) may be anything
      const auto it = nodes[k].props.find("from");
      return it == nodes[k].props.end() || it->second.words.empty() || it->second.words[0] != "use";
    }
    if (Denied(k, y)) { return true; }
    for (uint32_t u = nodes[y].parent; u && nodes[u].parent; u = nodes[u].parent) { if (Denied(k, u)) { return true; } }  //of none of what y's a kind of
    return std::ranges::any_of(nodes[y].also, [&](const Link& l) { return l.share.None() && Is(k, l.parent); }) || std::ranges::any_of(nodes[nodes[y].parent].also, [&](const Link& l) { return l.share.None() && Is(k, l.parent); });  //a liquid is no object: so no book is a liquid
    return false;
  }
  //The concept a property of n, or of what it's under, names (saidof physical thing); 0 none
  uint32_t Named(uint32_t n, const std::string& key) const {
    std::string err, name;
    for (; n; n = nodes[n].parent) {
      const auto it = nodes[n].props.find(key);
      if (it == nodes[n].props.end() || it->second.words.empty()) { continue; }
      for (const std::string& w : it->second.words) { name += Sep(name) + w; }
      return NounCalled(name);
    }
    return 0;
  }
  //The thing a reference names, though its word has since come to mean another (liquid: a quality too): the first of its things
  uint32_t NounCalled(const std::string& ref) const {
    std::string err;
    const uint32_t noun = BranchNode(Find("thing", err));
    if (const uint32_t n = Find(ref, err); n && BranchNode(n) == noun) { return n; }
    uint32_t out = 0;
    for (uint32_t s : SensesOf(ref)) { const uint32_t n = senses[s].node; if (nodes[n].live && BranchNode(n) == noun && (!out || n < out)) { out = n; } }
    return out;
  }
  /* What goes with a kind, and how it's with it (World.h INDIRECTION): the property through, WHAT HOW, several with or between
     (time: air during; glass: liquid in) */
  struct Tie { uint32_t what = 0, how = 0; bool operator==(const Tie&) const = default; };
  std::vector<Tie> Ties(uint32_t k) const {  //its own
    std::vector<Tie> out;
    std::string err;
    const auto it = nodes[k].props.find("through");
    if (it == nodes[k].props.end()) { return out; }
    std::vector<std::string> ws;
    const auto end = [&]() {
      if (ws.size() > 1) {
        std::string what;
        for (size_t i = 0; i + 1 < ws.size(); i++) { what += (i ? " " : "") + ws[i]; }
        if (const Tie t{NounCalled(what), Find(ws.back(), err)}; t.what && t.how) { out.push_back(t); }
      }
      ws.clear();
    };
    for (const std::string& w : it->second.words) { if (w == "or") { end(); } else { ws.push_back(w); } }
    end();
    return out;
  }
  //What's meant when a (a quality, or a doing: at its place at) is said of k, which it can't be of: what goes with k that it can
  bool Through(uint32_t k, uint32_t a, uint32_t at, Tie& t) const {
    for (; k; k = nodes[k].parent) { for (const Tie& x : Ties(k)) { if (Applies(a, x.what, at) == 1) { t = x; return true; } } }
    return false;
  }
  //A class made as the common base of what a quality is said of: what's one is linked to it, and it's no kind's own feature
  bool IsBase(uint32_t n) const { return nodes[n].props.contains("base"); }

  const Link* LinkTo(uint32_t n, uint32_t y) const {
    for (const Link& l : nodes[n].also) { if (l.parent == y) { return &l; } }
    return nullptr;
  }

  //Sets n's other link to y (added, or its share and confidence updated)
  void SetLink(uint32_t n, uint32_t y, Share share, Sure sure, bool one = false) {
    for (Link& l : nodes[n].also) { if (l.parent == y) { l.share = share; l.sure = sure; l.one = one; return; } }
    nodes[n].also.push_back({y, share, sure});
    nodes[n].also.back().one = one;
  }

  //+tool%0.01..0.99~0.6..1 (share and confidence shown when not all / given); +^species: it's one of them itself (ONES)
  std::string LinksStr(uint32_t n) const {
    std::string out;
    for (const Link& l : nodes[n].also) {
      out += std::string(" +") + (l.one ? "^" : "") + Ref(l.parent) + (l.share.All() ? "" : "%" + l.share.Str()) + (l.sure.Given() ? "" : "~" + l.sure.Str());
    }
    return out;
  }
  bool ParseLink(uint32_t n, const std::string& tok0, std::string& err) {  //tok0 without the +
    Link l;
    l.one = tok0.starts_with("^");
    const std::string tok = l.one ? tok0.substr(1) : tok0;
    size_t pc = tok.find('%'), tl = tok.find('~');
    std::string ref = tok.substr(0, std::min(pc, tl));
    if (pc != std::string::npos && !Share::Parse(tok.substr(pc + 1, tl == std::string::npos || tl < pc ? std::string::npos : tl - pc - 1), l.share)) { err = "bad share in +" + tok; return false; }
    if (tl != std::string::npos && !Sure::Parse(tok.substr(tl + 1, pc != std::string::npos && pc > tl ? pc - tl - 1 : std::string::npos), l.sure)) { err = "bad confidence in +" + tok; return false; }
    l.parent = Find(ref, err);
    if (!l.parent) { return false; }
    if (l.parent == n) { err = Name(n) + " can't be its own parent"; return false; }
    nodes[n].also.push_back(l);
    return true;
  }

  //Sense s IS-A concept anc (the sense IDs in parsed terms: run IS-A moving), by any parent that holds for all
  bool IsA(uint32_t s, uint32_t anc) const { return s && Is(senses[s].node, anc); }

  //Some sense of word a IS-A some concept named b (for tests and the command line)
  bool IsAName(const std::string& a, const std::string& b) const {
    for (uint32_t sa : SensesOf(a)) {
      for (uint32_t sb : SensesOf(b)) { if (Is(senses[sa].node, senses[sb].node)) { return true; } }
    }
    return false;
  }

  //Part of speech = name of the ancestor just below the root (concept > action > moving > going: action)
  //The branch n is on, as a concept (action, noun, ...): compared with CORE(noun); 0 for the root and branches' parent
  uint32_t BranchNode(uint32_t n) const {
    if (!n || !nodes[n].parent) { return 0; }
    while (nodes[nodes[n].parent].parent) { n = nodes[n].parent; }
    return n;
  }
  std::string Branch(uint32_t n) const {
    if (!n || !nodes[n].parent) { return ""; }
    while (nodes[nodes[n].parent].parent) { n = nodes[n].parent; }
    return Name(n);
  }

  /* Argument expectations: eating expects [animal, food], so "the bat flew" prefers the animal bat.
     A concept without its own list uses its nearest ancestor's (devouring under eating expects what eating does) */
  const std::vector<std::vector<uint32_t>>* Expect(uint32_t n) const {
    //for (; n; n = nodes[n].parent) { if (!nodes[n].expect.empty()) { return &nodes[n].expect; } }
    for (; n; n = nodes[n].parent) {  //told, else as heard (LEARNED EXPECTATIONS)
      if (!nodes[n].expect.empty()) { return &nodes[n].expect; }
      if (!nodes[n].learnt.empty()) { return &nodes[n].learnt; }
    }
    return nullptr;
  }

  /******************** LEARNED EXPECTATIONS ***********************/
  /* What a word comes with is learned by hearing it: each concept counts the kinds of things heard in each of its places (who eats,
     what's eaten, what with), and what else was said with it. What it expects in a place is the narrowest few kinds that nearly all
     of those come under (KindsAt): a kind is worth the share it covers times how much that narrows down, log(1 / the share of all
     kinds it is), so food rather than thing, and rather than apple. It's believed as the count allows, (covered + 1) / (heard + 2) at
     least COVER: three times and never otherwise will do, once isn't enough; with no such kinds, it expects nothing in particular.
     What's heard is noisy (figures of speech, misreadings), so with none that cover nearly all, kinds heard here far more than in
     the same place of other words (LIFT times: eating's food, raining's it) will do, if they're a good part (PART) of it.
     Among the meanings of one word, how well each goes with what was heard decides by degree (Misfit), sure or not.
     A class of words (personality: funny, blunt ...) is heard whenever they are. A place too seldom heard is as for the kind above.
     Its topics are the concepts heard with it much more than with others (Topics).
     What's told (expect, rel: [animal, food], {baseball}) goes before what's learned
       PROBLEM: figures of speech count as much as the plain sense (the news broke; he ate his words) */
  static constexpr float COVER = 0.8f;     //of what's heard, how much its kinds must cover
  static constexpr float LIFT = 4;         //times as often as elsewhere
  static constexpr float PART = 0.3f;
  static constexpr float LEARNT_PEN = 0.9f;  //how much of a misfit going against what's only learned is: what's told, 1
  static constexpr int KINDS = 4;          //at most this many kinds for a place
  static constexpr float FEWEST = 3;       //heard less, it's as for the kind above
  static constexpr float TELLING = 3;      //so many times as often as others: what goes there says something of which doing is meant
  static constexpr int PLACES = 60;        //kinds kept for one place: then the rarest is counted as the kind above it
  static constexpr int TOPICS = 8;
  static constexpr float TOPIC_LIFT = 8;   //times as often as with others
  //How many concepts are under n, itself too
  int Under(uint32_t n) const { int k = 1; for (uint32_t c : nodes[n].kids) { k += Under(c); } return k; }
  //What was heard at a place of n: with a class's words (having no word of its own)
  void HeardAt(uint32_t n, uint32_t at, std::map<uint32_t, float>& out) const {
    for (const Company& c : nodes[n].heard) { if (c.at == at) { out[c.kind] += c.n; } }
    if (senses[nodes[n].name].types.empty() && !IsVerbConcept(n)) { for (uint32_t k : nodes[n].kids) { HeardAt(k, at, out); } }
  }
  float TimesAt(uint32_t n, uint32_t at) const { std::map<uint32_t, float> m; HeardAt(n, at, m); float t = 0; for (auto& [k, x] : m) { t += x; } return t; }
  std::vector<uint32_t> KindsAt(uint32_t n, uint32_t at, float* sure = nullptr) const {
    std::map<uint32_t, float> got;
    HeardAt(n, at, got);
    float total = 0, covered = 0;
    std::erase_if(got, [&](const auto& g) { return !nodes[g.first].parent || !nodes[nodes[g.first].parent].parent || Name(BranchNode(g.first)) != "noun"; });  //a thing of a kind it doesn't know, or it: says nothing
    for (auto& [k, x] : got) { total += x; }
    std::vector<uint32_t> out;
    if (sure) { *sure = 0; }
    if (total <= 0) { return out; }
    std::map<uint32_t, int> under;
    const auto size = [&](uint32_t k) { int& u = under[k]; if (!u) { u = Under(k); } return (float)u; };
    while (out.size() < KINDS && (covered + 1) / (total + 2) < 0.97f) {
      std::map<uint32_t, float> mass;
      for (auto& [k, x] : got) { for (uint32_t a = k; a && nodes[a].parent && nodes[nodes[a].parent].parent; a = nodes[a].parent) { mass[a] += x; } }
      uint32_t best = 0;
      float most = 0;
      for (auto& [k, m] : mass) {
        if (m < 0.08f * total) { continue; }
        uint32_t top = k;
        while (nodes[top].parent && nodes[nodes[top].parent].parent) { top = nodes[top].parent; }
        if (size(k) * 2 > size(top)) { continue; }  //as broad as thing: says nothing
        if (const float g = m / total * std::log(size(top) / size(k)); g > most + 1e-6f) { most = g; best = k; }
      }
      if (!best) { break; }
      std::erase_if(out, [&](uint32_t o) { return Is(o, best); });  //birds, then other animals: animals
      out.push_back(best);
      covered += mass[best];
      std::erase_if(got, [&](const auto& g) { return Is(g.first, best); });
    }
    const float s = (covered + 1) / (total + 2);
    if (sure) { *sure = s; }
    if (s >= COVER) { return out; }
    return Much(n, at);
  }
  //The kinds heard at a place of n much more than at that place of others, if they're a good part of what's heard there
  std::vector<uint32_t> Much(uint32_t n, uint32_t at) const {
    std::map<uint32_t, float> got, mass;
    HeardAt(n, at, got);
    float total = 0, covered = 0;
    for (auto& [k, x] : got) {
      if (!nodes[k].parent || !nodes[nodes[k].parent].parent) { continue; }
      total += x;
      for (uint32_t a = k; a && nodes[a].parent && nodes[nodes[a].parent].parent; a = nodes[a].parent) { mass[a] += x; }
    }
    std::vector<uint32_t> out;
    const float all = Else(at, 0);
    while (out.size() < KINDS) {
      uint32_t best = 0;
      float most = 0;
      for (auto& [k, m] : mass) {
        if (m < 2 || std::ranges::any_of(out, [&](uint32_t o) { return Is(o, k) || Is(k, o); })) { continue; }
        const float lift = (m / total) / ((Else(at, k) + 1) / (all + 1));
        if (lift < LIFT) { continue; }
        if (const float g = m * std::log(lift); g > most) { most = g; best = k; }
      }
      if (!best) { break; }
      out.push_back(best);
      covered += mass[best];
    }
    if (covered < PART * total || covered < FEWEST) { out.clear(); }
    return out;
  }
  std::map<std::pair<uint32_t, uint32_t>, float> placed;  //place, kind (its own kinds in it) => how often it was heard there, of any word. 0: all
  float Else(uint32_t at, uint32_t k) const { const auto it = placed.find({at, k}); return it == placed.end() ? 0 : it->second; }
  void Place(uint32_t at, uint32_t kind, float w) {
    if (at == Company::WITH || !nodes[kind].parent || !nodes[nodes[kind].parent].parent) { return; }
    placed[{at, 0}] += w;
    for (uint32_t a = kind; a && nodes[a].parent && nodes[nodes[a].parent].parent; a = nodes[a].parent) { placed[{at, a}] += w; }
  }
  /* How well kind k goes with what's been heard at a place (heard): the most that any kind it is was heard there against how often it
     is in that place of any word. 1 is neither here nor there: people do most things, so it says little that they do this */
  float Goes(const std::map<uint32_t, float>& heard, uint32_t at, uint32_t k) const {
    float total = 0, g = 0;
    for (auto& [x, n] : heard) { total += n; }
    if (total <= 0) { return 0; }
    const float all = Else(at, 0);
    const auto lift = [&](uint32_t a) {
      float m = 0;
      for (auto& [x, n] : heard) { if (Is(x, a)) { m += n; } }
      const float base = (Else(at, a) + 1) / (all + 10);
      return (std::max(m - 1, 0.0f) + 2 * base) / (total + 2) / base;  //one alone may be chance
    };
    if (Name(BranchNode(k)) != "noun") { return lift(k); }
    for (uint32_t a = k; a && Depth(a) >= SIM_MIN_DEPTH; a = nodes[a].parent) { g = std::max(g, lift(a)); }
    return g;
  }
  mutable std::map<std::pair<uint32_t, uint32_t>, uint32_t> would;  //worked out: doing, place => what would do it (TAI.h WHO WOULD DO IT)
  mutable std::map<std::tuple<uint32_t, uint32_t, uint32_t>, std::pair<float, float>> goes;  //worked out: concept, place, kind => Goes, and of how much heard. Emptied as each parse starts
  std::pair<float, float> GoesAt(uint32_t n, uint32_t at, uint32_t k) const {
    const auto [it, fresh] = goes.try_emplace({n, at, k}, 0.0f, 0.0f);
    if (!fresh) { return it->second; }
    std::map<uint32_t, float> m;
    for (uint32_t a = n; a; a = nodes[a].parent) {  //too seldom heard: as the kind above
      m.clear();
      HeardAt(a, at, m);
      float t = 0;
      for (auto& [x, w] : m) { t += w; }
      if (t >= FEWEST) { return it->second = {Goes(m, at, k), t}; }
    }
    return it->second;
  }
  /* How badly sense arg fits where sense head has it, argument i: 1 against what head's told to expect; against what it's learned to,
     LEARNT_PEN; and of a word of several meanings, one that goes less well than another with what was heard there, by how much less */
  //As GoesAt, of a doing; one never heard with anything there, nor its own kind (to bat, as hitting is), goes with k as anything does (1):
  //what doings at large are heard with says nothing against it (a girl putting on: only what's put on is known yet)
  std::pair<float, float> DoneAt(uint32_t n, uint32_t at, uint32_t k) const {
    if (const int can = Applies(n, k, at); can >= 0) {  //known what it's done to: with anything of that, heard so or not; with nothing else, but what goes with it (drank the glass)
      Tie t;
      auto g = GoesAt(n, at, k);
      g.first = can ? std::max(g.first, 1.0f) : Through(k, n, at, t) ? 1.0f : 0.0f;
      return g;
    }
    if (TimesAt(n, at) > 0 || TimesAt(nodes[n].parent, at) > 0) { return GoesAt(n, at, k); }
    return {1.0f, 0.0f};
  }
  //Of two doings of one word (to bat a ball, to bat an eye), how much less this one goes with arg there than another does
  float LessThanRivals(uint32_t head, uint32_t at, uint32_t arg) const {
    const auto s = spell.find(Lower(Spell(head)));
    if (!arg || s == spell.end() || s->second.size() < 2) { return 0; }
    const uint32_t n = senses[head].node, k = senses[arg].node, b = BranchNode(n);
    float best = 0, times = 0;  //how well the best goes, and of how many heard
    for (uint32_t o : s->second) { if (o != head && senses[o].live && senses[o].lang == senses[head].lang && senses[o].node != n && BranchNode(senses[o].node) == b && nodes[senses[o].node].parent != nodes[n].parent && !senses[o].types.empty()) { if (const auto g = DoneAt(senses[o].node, at, k); g.first > best) { best = g.first; times = g.second; } } }  //not of two ways of one doing (aimer: loving, liking)
    if (best < 0.5f) { return 0; }
    auto [mine, t] = DoneAt(n, at, k);
    if (!t && best < TELLING) { return 0; }  //people do most things: that girls put is little against their putting on
    if (!t) { t = times; }
    return mine < best ? (best - mine) / best * t / (t + 2) : 0;
  }
  bool Told(uint32_t n) const { for (uint32_t a = n; a; a = nodes[a].parent) { if (!nodes[a].expect.empty()) { return true; } } return false; }  //expectations told, not learned
  float Misfit(uint32_t head, int i, uint32_t arg) const {
    if (!head || !arg) { return 0; }
    const uint32_t n = senses[head].node, k = senses[arg].node;
    const bool fits = Fits(head, i, arg);
    if (Told(n)) { return fits ? 0 : 1; }
    return std::max(Name(BranchNode(n)) == "action" && Name(BranchNode(k)) == "noun" ? LessThanRivals(head, i, arg) : 0, Between(n, i, arg, fits ? 0 : LEARNT_PEN));
  }
  //Of a word of several meanings, how much less arg goes at a place of n than another does; f if it has but one, or none goes there
  float Between(uint32_t n, uint32_t i, uint32_t arg, float f) const {
    const uint32_t k = senses[arg].node;
    const uint32_t b = BranchNode(k);
    const auto s = spell.find(Lower(Spell(arg)));
    if (Name(b) != "noun" || s == spell.end() || s->second.size() < 2) { return f; }
    float best = 0;
    for (uint32_t o : s->second) { if (o != arg && senses[o].live && senses[o].lang == senses[arg].lang && BranchNode(senses[o].node) == b) { best = std::max(best, GoesAt(n, i, senses[o].node).first); } }
    if (best <= 0) { return f; }
    const auto [mine, t] = GoesAt(n, i, k);
    const float less = mine < best ? (best - mine) / best * t / (t + 2) : 0;
    return std::max(mine, best) >= 0.5f ? less : std::max(f, less);  //one of them goes: that it's no bird that flew says nothing between them
  }
  //Heard once more (w: or in part) at a place of n
  void Hear(uint32_t n, uint32_t at, uint32_t kind, float w = 1) {
    std::vector<Company>& h = nodes[n].heard;
    if (at == Company::WITH) { spoken[kind] += w; spokenAll += w; }
    Place(at, kind, w);
    goes.clear();
    would.clear();
    const auto it = std::ranges::find_if(h, [&](const Company& c) { return c.at == at && c.kind == kind; });
    if (it != h.end()) { it->n += w; return; }
    h.push_back({at, kind, w});
    if (std::ranges::count_if(h, [&](const Company& c) { return c.at == at; }) <= PLACES) { return; }
    auto low = h.end();
    for (auto c = h.begin(); c != h.end(); c++) { if (c->at == at && (low == h.end() || c->n < low->n)) { low = c; } }
    const Company c = *low;
    h.erase(low);
    const uint32_t up = nodes[c.kind].parent;
    if (at != Company::WITH && up && nodes[up].parent) { Place(at, c.kind, -c.n); Hear(n, at, up, c.n); }
  }
  std::map<uint32_t, float> spoken;  //concept => how often it was heard with any: all of WITH, for Topics
  float spokenAll = 0;
  std::vector<uint32_t> Topics(uint32_t n) const {
    float total = 0;
    for (const Company& c : nodes[n].heard) { if (c.at == Company::WITH) { total += c.n; } }
    std::vector<std::pair<float, uint32_t>> best;
    for (const Company& c : nodes[n].heard) {
      if (c.at != Company::WITH || c.n < 2 || c.kind == n || Name(BranchNode(c.kind)) != "noun") { continue; }  //things: what it does and is like, expectations say
      const auto it = spoken.find(c.kind);
      const float others = it == spoken.end() ? 0 : it->second, lift = (c.n / (total + 5)) / ((others + 1) / (spokenAll + 5));
      if (lift >= TOPIC_LIFT) { best.push_back({c.n * std::log(lift), c.kind}); }
    }
    std::ranges::sort(best, std::greater<>());
    std::vector<uint32_t> out;
    for (auto& [s, k] : best) { if (out.size() < TOPICS) { out.push_back(k); } }
    return out;
  }
  //What n expects and its topics, from what's been heard
  void Relearn(uint32_t n) {
    uint32_t most = 0;
    for (const Company& c : nodes[n].heard) { if (c.at < Company::WITH) { most = std::max(most, c.at + 1); } }
    if (senses[nodes[n].name].types.empty() && !IsVerbConcept(n)) { most = std::max(most, 1u); }
    std::vector<std::vector<uint32_t>> ex(most);
    const std::vector<std::vector<uint32_t>>* up = nodes[n].parent ? Expect(nodes[n].parent) : nullptr;
    bool any = false;
    for (uint32_t i = 0; i < most; i++) {
      const bool few = TimesAt(n, i) < FEWEST;
      ex[i] = !few ? KindsAt(n, i) : up && i < up->size() ? (*up)[i] : std::vector<uint32_t>{};
      any |= !few;
    }
    if (any && up) { for (uint32_t i = most; i < up->size(); i++) { ex.push_back((*up)[i]); } }
    if (!any) { ex.clear(); }
    std::vector<uint32_t> nr = Topics(n);
    if (std::as_const(nodes)[n].learnt != ex) { nodes[n].learnt = ex; }
    if (std::as_const(nodes)[n].near != nr) { nodes[n].near = nr; }
  }
  void Relearn() {
    spoken.clear();
    spokenAll = 0;
    placed.clear();
    goes.clear();
    would.clear();
    for (const Node& x : std::as_const(nodes)) { for (const Company& c : x.heard) { Place(c.at, c.kind, c.n); if (c.at == Company::WITH) { spoken[c.kind] += c.n; spokenAll += c.n; } } }
    std::vector<uint32_t> order;
    for (uint32_t r : roots) { Order(r, order); }
    for (uint32_t n : order) { if (!std::as_const(nodes)[n].heard.empty() || (senses[nodes[n].name].types.empty() && !std::as_const(nodes)[n].kids.empty())) { Relearn(n); } }
  }
  //Takes what another tree has heard, concept by concept (Ref), leaving out what it doesn't have
  void HeardFrom(const TypeTree& o) {
    std::string err;
    std::map<uint32_t, uint32_t> as;  //o's => this
    const auto here = [&](uint32_t n) { const auto [it, fresh] = as.try_emplace(n, 0); if (fresh && n < o.nodes.size() && o.nodes[n].live) { it->second = Find(o.Ref(n), err); } return it->second; };
    for (uint32_t n = 1; n < o.nodes.size(); n++) {
      if (o.nodes[n].heard.empty()) { continue; }
      const uint32_t h = here(n);
      if (!h) { continue; }
      for (Company c : o.nodes[n].heard) {
        const uint32_t at = c.at > Company::BY ? here(c.at - Company::BY) : 0;
        if (c.at > Company::BY) { if (!at) { continue; } c.at = Company::BY + at; }
        if ((c.kind = here(c.kind))) { nodes[h].heard.push_back(c); }
      }
    }
    Relearn();
  }
  //What was heard with n, in words: eating: 0 animal 31, 1 food 12 bread 3; with ...
  std::string HeardStr(uint32_t n) const {
    std::map<uint32_t, std::vector<std::pair<float, uint32_t>>> by;
    for (const Company& c : nodes[n].heard) { by[c.at].push_back({c.n, c.kind}); }
    std::string out;
    char b[32];
    for (auto& [at, v] : by) {
      std::ranges::sort(v, std::greater<>());
      out += Sep(out, "; ") + (at == Company::WITH ? "beside" : at > Company::BY ? Ref(at - Company::BY) : std::to_string(at)) + ":";
      for (auto& [x, k] : v) { std::snprintf(b, sizeof b, " %.3g", x); out += " " + Ref(k) + b; }
    }
    return out;
  }

  //Does sense arg fit what sense head expects in argument slot i? Only nouns are judged: a pronoun's referent
  //isn't known yet (she flew), and clauses or unknown words (sense 0) have nothing to compare
  //This is the context-free fallback: the working context (Context.h) outweighs it, so in a talk about baseball
  //"the bat flew" is the baseball bat. Expectations decide only when the context says nothing
  bool Fits(uint32_t head, int i, uint32_t arg) const {
    //if (!head || !arg || Branch(senses[arg].node) != "noun") { return true; }
    if (!head || !arg) { return true; }
    std::vector<uint32_t> as;  //what arg is: a noun itself; a pronoun what it refers to (her: refers animal: she's eaten has eaten)
    std::string err;
    if (Branch(senses[arg].node) == "noun") { as.push_back(senses[arg].node); }
    else if (const Prop* p = Branch(senses[arg].node) == "pronoun" ? PropOf(senses[arg].node, "refers") : nullptr) {
      for (const std::string& w : p->words) { if (uint32_t n = Find(w, err)) { as.push_back(n); } }
    }
    if (as.empty()) { return true; }
    const auto* ex = Expect(senses[head].node);
    if (!ex || i >= ex->size() || (*ex)[i].empty()) { return true; }
    if (as.size() == 1 && IsVerbConcept(senses[head].node) && Applies(senses[head].node, as[0], i) == 1) { return true; }  //any food can be eaten (WHAT A PROPERTY IS SAID OF)
    //for (uint32_t n : (*ex)[i]) { if (IsA(arg, n)) { return true; } }
    const bool who = Branch(senses[arg].node) != "noun";  //she may be a bird
    for (uint32_t n : (*ex)[i]) { for (uint32_t a : as) { if (Is(a, n) || (who && Is(n, a))) { return true; } } }
    return false;
  }

  //May a phrase with object sense obj modify sense mod? obj's "attaches" property names the concepts a phrase
  //with it can modify (time: attaches action). Only nouns are judged as mod, like Fits
  bool Attaches(uint32_t obj, uint32_t mod) const {
    if (!obj || !mod || Branch(senses[mod].node) != "noun") { return true; }
    const Prop* p = PropOf(senses[obj].node, "attaches");
    if (!p || p->range) { return true; }
    std::string err;
    for (const std::string& w : p->words) { if (uint32_t n = Find(w, err); n && IsA(mod, n)) { return true; } }
    return false;
  }

  //A concept as a text reference: its name, or name@parent when the name is a homograph
  std::string Ref(uint32_t n) const {
    std::string err;
    return Find(Name(n), err) == n ? Name(n) : Name(n) + "@" + Name(nodes[n].parent);
  }

  //[animal|machine, food]  (_ = anything)
  std::string ExpectStr(uint32_t n) const {
    if (nodes[n].expect.empty()) { return ""; }
    std::string out = "[";
    for (int i = 0; i < nodes[n].expect.size(); i++) {
      if (i) { out += ", "; }
      if (nodes[n].expect[i].empty()) { out += "_"; }
      for (int k = 0; k < nodes[n].expect[i].size(); k++) { out += (k ? "|" : "") + Ref(nodes[n].expect[i][k]); }
    }
    return out + "]";
  }

  //Parses slots like {"animal|machine", "food", "_"} into concept IDs. err on an unknown or ambiguous name
  bool ParseExpect(const std::vector<std::string>& slots, std::vector<std::vector<uint32_t>>& out, std::string& err) const {
    out.clear();
    for (const std::string& sl : slots) {
      out.emplace_back();
      if (sl == "_" || sl.empty()) { continue; }
      std::stringstream ss(sl);
      std::string ref;
      while (std::getline(ss, ref, '|')) {
        uint32_t n = Find(ref, err);
        if (!n) { return false; }
        out.back().push_back(n);
      }
    }
    return true;
  }

  /******************** PROPERTIES ***********************/
  //Concept n's property key: its own, or its nearest ancestor's. nullptr if none
  const Prop* PropOf(uint32_t n, const std::string& key) const {
    for (; n; n = nodes[n].parent) {
      auto it = nodes[n].props.find(key);
      if (it != nodes[n].props.end()) { return &it->second; }
    }
    return nullptr;
  }

  bool Flag(uint32_t n, const std::string& key) const {
    const Prop* p = PropOf(n, key);
    return p && p->On();
  }

  //Sets one property from text: "lasts 1h..3h", "uses mouth", "state" (a flag), "state no".
  //A range must fit inside the inherited one, and still hold the ranges of concepts under n
  bool SetProp(uint32_t n, const std::string& text, std::string& err) {
    std::string key;
    Prop p;
    if (!ParseProp(text, key, p, err)) { return false; }
    return SetProp(n, key, p, err);
  }

  bool SetProp(uint32_t n, const std::string& key, const Prop& p, std::string& err) {
    auto& props = nodes[n].props;
    std::optional<Prop> old;
    if (props.count(key)) { old = props[key]; }
    props[key] = p;
    if (CheckAll(n, err)) { return true; }
    if (old) { props[key] = *old; } else { props.erase(key); }
    return false;
  }

  //Removes concept n's own property key, so it inherits again
  bool RemoveProp(uint32_t n, const std::string& key, std::string& err) {
    if (nodes[n].props.erase(key)) { return true; }
    err = Name(n) + " has no property " + key + " of its own";
    return false;
  }

  /* Learn from a sighting: a baseball game that took 4h, a dog seen to be 70cm. The concept gets its own copy of
     the inherited range if it has none. The range widens to include v, and typical moves toward v by
     1 / (PRIOR + seen): the hand-entered typical counts as PRIOR sightings, so one odd case doesn't swing it */
  static constexpr double PROP_PRIOR = 5;
  bool LearnProp(uint32_t n, const std::string& key, double v, std::string& err) {
    const Prop* in = PropOf(n, key);
    if (in && !in->range) { err = key + " isn't a range"; return false; }
    Prop p = in ? *in : Prop{true, 0, v, v, v, 0, {}};
    p.lo = std::min(p.lo, v);
    p.hi = std::max(p.hi, v);
    p.typ += (v - p.typ) / (PROP_PRIOR + p.seen);
    p.seen++;
    nodes[n].props[key] = p;
    for (uint32_t a = nodes[n].parent; a; a = nodes[a].parent) {  //what a dog can be, an animal can be
      auto it = nodes[a].props.find(key);
      if (it == nodes[a].props.end() || !it->second.range) { continue; }
      it->second.lo = std::min(it->second.lo, v);
      it->second.hi = std::max(it->second.hi, v);
      it->second.typ = std::clamp(it->second.typ, it->second.lo, it->second.hi);
    }
    return true;
  }

  //(lasts 1h..2.5h..3.5h; uses body)
  std::string PropsStr(uint32_t n) const {
    if (nodes[n].props.empty()) { return ""; }
    std::string out = "(";
    for (auto& [k, p] : nodes[n].props) { out += (out.size() > 1 ? "; " : "") + PropStr(k, p); }
    return out + ")";
  }

  /******************** SLOTS ***********************/
  /* What kinds of things say about themselves: a tool has a purpose, a structure its parts and material. A class
     declares a slot once (tool: <purpose!>, ! = every kind under it must fill it) and the kinds under it fill it
     with meanings (hammer: <purpose: GERUND(hitting(_, PLURAL(nail)))>). Keys are concepts, so a new kind of slot
     is learned like any concept. Fillings are inherited (a claw hammer is for hitting nails too).
     How a statement fills a slot is a property of the key concept (World.h TEACHING):
       marker for        "a hammer is (a tool) for hitting nails": the phrase after for
       via using         "a hammer is used for hitting nails": the verb the marker hangs on (passive)
       via having        "a car has wheels": the verb's object (no marker) */
  //<purpose!; part; purpose: GERUND(hitting(_, PLURAL(nail)))>
  std::string SlotStr(uint32_t n) const {
    if (nodes[n].slots.empty()) { return ""; }
    std::string out = "<";
    for (const Slot& sl : nodes[n].slots) {
      out += (out.size() > 1 ? "; " : "") + Ref(sl.key) + (!sl.val ? (sl.need ? "!" : "") : ": " + MeaningStr(sl.val));
      if (sl.val && !sl.share.All()) { out += " %" + sl.share.Str(); }
      if (sl.val && !(sl.told == sl.share)) { out += " told " + sl.told.Str(); }
      if (sl.val && !sl.sure.Given()) { out += " ~" + sl.sure.Str(); }
      if (sl.val) { out += KnownStr(n, sl); }
    }
    return out + ">";
  }

  //Parses "purpose!; part; purpose: GERUND(...)" into n's slots
  bool ParseSlots(uint32_t n, const std::string& text, std::string& err) {
    std::vector<Slot> out;
    std::stringstream ss(text);
    for (std::string item; std::getline(ss, item, ';');) {
      size_t a = item.find_first_not_of(" \t");
      if (a == std::string::npos) { continue; }
      item = item.substr(a, item.find_last_not_of(" \t") - a + 1);
      Slot sl;
      size_t c = item.find(':');
      std::string key = c == std::string::npos ? item : item.substr(0, c);
      if (c != std::string::npos) {
        std::string v = item.substr(c + 1);
        v = v.substr(std::min(v.size(), v.find_first_not_of(" \t")));
        if (size_t t = v.rfind(" known "); t != std::string::npos) {  //... known sparrow, finch: kinds known to follow it
          std::stringstream ks(v.substr(t + 7));
          for (std::string r; std::getline(ks, r, ',');) {
            size_t f = r.find_first_not_of(' ');
            if (f == std::string::npos) { continue; }
            r = r.substr(f, r.find_last_not_of(' ') - f + 1);
            uint32_t kid = Find(r, err);
            if (!kid) { return false; }
            if (nodes[kid].parent != n) { err = Name(n) + ": " + r + " isn't one of its kinds"; return false; }
            MarkKnown(n, sl, kid);
          }
          v = v.substr(0, t);
        }
        if (size_t t = v.find(" ~"); t != std::string::npos) {  //GERUND(...) ~0.6..1: how sure
          if (!Sure::Parse(v.substr(t + 2), sl.sure)) { err = Name(n) + ": bad confidence " + v.substr(t + 1); return false; }
          v = v.substr(0, t);
        }
        bool told = false;
        if (size_t t = v.find(" told "); t != std::string::npos) {  //flying(_) %0.79..0.99 told 1..1: as said
          if (!Share::Parse(v.substr(t + 6), sl.told)) { err = Name(n) + ": bad share " + v.substr(t + 1); return false; }
          v = v.substr(0, t);
          told = true;
        }
        if (size_t t = v.find(" %"); t != std::string::npos) {  //biting(_) %0.01..0.99: how many
          if (!Share::Parse(v.substr(t + 2), sl.share)) { err = Name(n) + ": bad share " + v.substr(t + 1); return false; }
          v = v.substr(0, t);
        }
        if (!told) { sl.told = sl.share; }
        sl.val = ParseMeaning(v);
        if (!sl.val) { err = Name(n) + ": slot " + key + " isn't a meaning: " + v; return false; }
      } else if (key.ends_with("!")) {
        sl.need = true;
        key.pop_back();
      }
      while (!key.empty() && key.back() == ' ') { key.pop_back(); }
      sl.key = Find(key, err);
      if (!sl.key) { return false; }
      out.push_back(sl);
    }
    nodes[n].slots = out;
    return true;
  }

  //n's kinds have slot key (need: must fill it). Replaces an earlier declaration of key on n
  void DeclareSlot(uint32_t n, uint32_t key, bool need) {
    std::erase_if(nodes[n].slots, [&](const Slot& sl) { return sl.key == key && !sl.val; });
    nodes[n].slots.push_back({key, need, 0});
  }

  //n's slot key has value val (a meaning), this sure. false if n already has it (its confidence is updated)
  bool FillSlot(uint32_t n, uint32_t key, uint32_t val, Sure sure = GIVEN, Share share = ALL) {
    for (Slot& sl : nodes[n].slots) {  //told again: a new estimate from it comes later (World::Revise)
      if (sl.key != key || sl.val != val) { continue; }
      sl.sure = sure;
      if (!(sl.told == share)) { sl.told = sl.share = share; }
      return false;
    }
    nodes[n].slots.push_back({key, false, val, sure, share, share});
    return true;
  }

  /* n's values of slot key: its own, and defaults: what holds for all or most of the kinds it is (DEFAULT_LO:
     inherited, nearest first; from says where). A nearer value overrides a farther one: almost all birds fly, but no
     penguin does. Some of a kind isn't inherited: some animals fly says nothing of dogs. With the none (share 0)
     values: see SlotVals */
  static constexpr float DEFAULT_LO = 0.5f;  //most (0.5..1) and up are defaults for the kinds under it
  std::vector<SlotEntry> SlotEntries(uint32_t n, uint32_t key) const {
    std::vector<SlotEntry> out;
    for (uint32_t a : Lineage(n)) {
      if (IsProperty(a) && a != n) { continue; }  //a property's feature comes by the link to it, with the link's share (below)
      for (const Slot& sl : nodes[a].slots) {
        if (sl.key != key || !sl.val || (a != n && sl.share.lo < DEFAULT_LO)) { continue; }
        if (std::ranges::find_if(out, [&](const Slot& o) { return o.val == sl.val; }) == out.end()) {
          SlotEntry e;
          static_cast<Slot&>(e) = sl;
          e.from = a;
          e.known = a == n;
          if (uint32_t c = KidToward(a, n); c && KnownKid(a, sl, c)) { e.known = true; e.share = sl.told; }  //a sparrow: known to fly
          //if (a != n && IsProperty(a)) { e.known = true; e.share = sl.told; }  //from a property it has: what the property is (World.h PROPERTIES)
          out.push_back(e);
        }
      }
      /* A feature it has by a link to the property holding it (World.h FEATURES: most dogs bark, kiwis do not fly): as
         much as the link says, the link's own confidence, from the kind linked. Defaults as for values (DEFAULT_LO) */
      for (const Link& l : nodes[a].also) {
        if (!IsProperty(l.parent) || !l.sure.Believed() || (a != n && l.share.lo < DEFAULT_LO)) { continue; }
        for (const Slot& ps : nodes[l.parent].slots) {
          if (ps.key != key || !ps.val || std::ranges::find_if(out, [&](const Slot& o) { return o.val == ps.val; }) != out.end()) { continue; }
          SlotEntry e;
          static_cast<Slot&>(e) = ps;
          e.share = l.share;
          e.told = l.Told();
          e.sure = l.sure;
          e.from = a;
          e.known = a == n || l.share.All();
          e.via = l.parent;
          out.push_back(e);
        }
      }
    }
    return out;
  }

  /******************** KNOWLEDGE ***********************/
  /* A rule is said once, on the kind it's about (bird <behavior: flying(_)>), and its kinds inherit it. Each kind
     that's known to follow it costs one bit on the rule (known sparrow, finch: bits of bird's kids, in order), not a
     value of its own; only an exception stores one (penguin <behavior: flying(_) %0..0>). A kind with neither is
     assumed to follow, but isn't counted as knowledge (World::Estimate). The bits follow the kids when they're
     moved or removed (KeepKnown / Rebit) */
  static bool Bit(const std::vector<uint64_t>& b, int i) { return i >= 0 && i / 64 < b.size() && ((b[i / 64] >> (i % 64)) & 1); }
  static void SetBit(std::vector<uint64_t>& b, int i) {
    if (b.size() <= i / 64) { b.resize(i / 64 + 1); }
    b[i / 64] |= 1ull << (i % 64);
  }
  int KidIndex(uint32_t p, uint32_t kid) const {
    const std::vector<uint32_t>& ks = nodes[p].kids;
    for (int i = 0; i < ks.size(); i++) { if (ks[i] == kid) { return i; } }
    return -1;
  }
  bool KnownKid(uint32_t p, const Slot& sl, uint32_t kid) const { return Bit(sl.known, KidIndex(p, kid)); }
  void MarkKnown(uint32_t p, Slot& sl, uint32_t kid) { if (int i = KidIndex(p, kid); i >= 0) { SetBit(sl.known, i); } }
  //The kind directly under a on the way down to n (n itself if it's a's), 0 if n isn't under a in the tree
  uint32_t KidToward(uint32_t a, uint32_t n) const {
    for (uint32_t c = n; c; c = nodes[c].parent) { if (nodes[c].parent == a) { return c; } }
    return 0;
  }
  //p's rules' known kids by ID, to put back by position once p's kids change (Rebit)
  std::vector<std::vector<uint32_t>> KeepKnown(uint32_t p) const {
    std::vector<std::vector<uint32_t>> out;
    if (!p) { return out; }
    for (const Slot& sl : nodes[p].slots) {
      std::vector<uint32_t> ks;
      for (int i = 0; i < nodes[p].kids.size(); i++) { if (Bit(sl.known, i)) { ks.push_back(nodes[p].kids[i]); } }
      out.push_back(ks);
    }
    return out;
  }
  void Rebit(uint32_t p, const std::vector<std::vector<uint32_t>>& kept) {
    if (!p) { return; }
    for (int j = 0; j < nodes[p].slots.size() && j < kept.size(); j++) {
      Slot& sl = nodes[p].slots[j];
      sl.known.clear();
      for (uint32_t k : kept[j]) { MarkKnown(p, sl, k); }
    }
  }
  //" known sparrow, finch" for the text form, "" if none
  std::string KnownStr(uint32_t p, const Slot& sl) const {
    std::string out;
    for (int i = 0; i < nodes[p].kids.size(); i++) { if (Bit(sl.known, i)) { out += (out.empty() ? " known " : ", ") + Ref(nodes[p].kids[i]); } }
    return out;
  }

  //Values of slot key for n that hold for some of it at least (own or inherited, SlotEntries)
  std::vector<uint32_t> SlotVals(uint32_t n, uint32_t key) const {
    std::vector<uint32_t> v;
    for (const Slot& sl : SlotEntries(n, key)) { if (!sl.share.None()) { v.push_back(sl.val); } }
    return v;
  }

  //Slots n must fill but hasn't: declared needed by an ancestor (not n itself: tool needn't say what tools are for),
  //up to a link that's doubted (Belief.h)
  std::vector<uint32_t> Missing(uint32_t n) const {
    std::vector<uint32_t> out;
    std::vector<uint32_t> up = Lineage(n);
    for (uint32_t a : up) {
      if (a == n) { continue; }
      bool doubted = false;  //a blorp that's doubted to be a tool needn't say what it's for
      if (IsAnc(n, a)) { for (uint32_t b = n; b != a; b = nodes[b].parent) { doubted |= nodes[b].sure.Doubted(); } }
      if (doubted) { continue; }
      for (const Slot& sl : nodes[a].slots) {
        if (!sl.need || IsIn(sl.key, out)) { continue; }
        if (SlotVals(n, sl.key).empty()) { out.push_back(sl.key); }
      }
    }
    return out;
  }

  /* A meaning written so it can be read and edited (slot values in the text form): words by their concept's
     reference (canonical name, name@parent for a homograph: bat@animal), tags and guessed words as they are, _ for a
     gap: GERUND(hitting(_, PLURAL(nail*))). Reading it back gives each word its concept's canonical sense */
  std::string MeaningStr(uint32_t t) const {
    Term x = terms.Get(t);
    if (x.k == TK::Sym && x.s && x.s < senses.size() && senses[x.s].live) {
      const std::string w = Ref(senses[x.s].node);
      const uint32_t up = nodes[senses[x.s].node].parent;
      return std::isupper((unsigned char)w[0]) && !w.contains('@') && up ? w + "@" + Name(up) : w;  //HTML@markup language: not a tag (PAST) or a letter
    }
    if (x.k == TK::Sym) { return syms.Name(x.v); }
    if (x.k == TK::Var) { return "_"; }
    if (x.k == TK::Lam) { return MeaningStr(x.args[0]); }
    std::string out = MeaningStr(x.args[0]) + "(";
    for (int i = 1; i < x.args.size(); i++) { out += (i > 1 ? ", " : "") + MeaningStr(x.args[i]); }
    return out + ")";
  }

  //Reads MeaningStr's form. 0 if it isn't well formed or names no concept it should
  uint32_t ParseMeaning(const std::string& text, size_t& p) const {
    auto skip = [&] { while (p < text.size() && text[p] == ' ') { p++; } };
    skip();
    size_t a = p;
    while (p < text.size() && text[p] != '(' && text[p] != ')' && text[p] != ',') { p++; }  //a word may be several: static typing
    std::string w = text.substr(a, p - a), err;
    while (w.ends_with(' ')) { w.pop_back(); }
    if (w.empty()) { return 0; }
    uint32_t head;
    bool raw = (std::isupper((unsigned char)w[0]) && !w.contains('@')) || w == "_" || w.ends_with("*") || std::isdigit((unsigned char)w[0]) || w[0] == '-' || w[0] == '?' || w[0] == '%' || w.starts_with("\xE2\x80\x9C");  //?1: a rule's variable; %a1, %164.1: a pattern's roles (World.h MOTIVES, PAIRS)
    uint32_t n = raw ? 0 : Find(w, err);
    if (n) {
      uint32_t s = nodes[n].name;
      head = MkWord(senses[s].sym, s);
    } else if (raw) {
      head = MkTag(w);
    } else {
      return 0;  //a word the tree doesn't know (unknown words carry their *)
    }
    skip();
    if (p >= text.size() || text[p] != '(') { return head; }
    p++;
    std::vector<uint32_t> args;
    while (true) {
      uint32_t arg = ParseMeaning(text, p);
      if (!arg) { return 0; }
      args.push_back(arg);
      skip();
      if (p < text.size() && text[p] == ',') { p++; continue; }
      if (p < text.size() && text[p] == ')') { p++; break; }
      return 0;
    }
    return MkApp(head, args);
  }
  uint32_t ParseMeaning(const std::string& text) const {
    size_t p = 0;
    uint32_t t = ParseMeaning(text, p);
    return p == text.size() ? t : 0;
  }

  /******************** RELATEDNESS ***********************/
  /* How strongly concept c being in the conversation suggests concept n (0..1). Used to pick homographs by
     context (Context.h): after "we played baseball", bat@tool (linked to baseball) beats bat@animal.
       same concept                          1
       linked (either lists the other)       0.8
       linked to the same topic              0.5    bat@tool and ball, both linked to baseball
       close in the tree                     0.5 per edge to their nearest common ancestor: bat@animal and bird
                                                    (under animal) 0.25. Ancestors as broad as thing don't count */
  static constexpr float SIM_LINK = 0.8f, SIM_TOPIC = 0.5f, SIM_EDGE = 0.5f;
  static constexpr int SIM_MIN_DEPTH = 3;  //concept 0 > noun 1 > thing 2 > animal 3: sharing only thing says nothing

  int Depth(uint32_t n) const {
    int d = 0;
    for (n = nodes[n].parent; n; n = nodes[n].parent) { d++; }
    return d;
  }

  bool Linked(uint32_t a, uint32_t b) const {
    //return std::ranges::find(nodes[a].rel, b) != nodes[a].rel.end() || std::ranges::find(nodes[b].rel, a) != nodes[b].rel.end();
    const auto has = [&](uint32_t x, uint32_t y) { return IsIn(y, nodes[x].rel) || IsIn(y, nodes[x].near); };
    return has(a, b) || has(b, a);
  }

  float Sim(uint32_t n, uint32_t c) const {
    if (!n || !c) { return 0; }
    if (n == c) { return 1; }
    if (Linked(n, c)) { return SIM_LINK; }
    float best = 0;
    for (const auto* ts : {&nodes[n].rel, &nodes[n].near}) { for (uint32_t t : *ts) { if (t == c || Linked(c, t)) { best = SIM_TOPIC; break; } } }
    int dn = 0;  //edges from n up to the common ancestor
    for (uint32_t a = n; a; a = nodes[a].parent, dn++) {
      if (!IsAnc(c, a)) { continue; }
      if (Depth(a) < SIM_MIN_DEPTH) { break; }
      int dc = 0;
      for (uint32_t b = c; b != a; b = nodes[b].parent) { dc++; }
      best = std::max(best, std::pow(SIM_EDGE, (float)(dn + dc)));
      break;
    }
    return best;
  }

  //{baseball, game}
  std::string RelStr(uint32_t n) const {
    if (nodes[n].rel.empty()) { return ""; }
    std::string out = "{";
    for (int i = 0; i < nodes[n].rel.size(); i++) { out += (i ? ", " : "") + Ref(nodes[n].rel[i]); }
    return out + "}";
  }

  //Counts the word senses in a parsed term as seen (tags like PAST and unknown words have no sense)
  void CountUses(uint32_t t) {
    Term x = terms.Get(t);
    if (x.k == TK::Sym && x.s && senses[x.s].live) { senses[x.s].uses++; }
    for (uint32_t a : x.args) { CountUses(a); }
  }

  /******************** CHECKS ***********************/
  //A sense's first type must belong to its branch (PosOf). Later types are extra uses and can be anything
  bool CheckSense(uint32_t s, std::string& err) const {
    if (senses[s].types.empty()) { return true; }
    const WordType& wt = wtypes.types[senses[s].types[0].first];
    std::string br = Branch(senses[s].node);
    if (wt.pos == br) { return true; }
    err = Spell(s) + ": " + wt.name + " is " + wt.pos + ", but it's under " + (br.empty() ? "the root" : br);
    return false;
  }

  //n's own ranges must narrow what it would inherit (a child of a parent can't outlast the parent's longest)
  bool CheckProps(uint32_t n, std::string& err) const {
    for (auto& [k, p] : nodes[n].props) {
      const Prop* up = nodes[n].parent ? PropOf(nodes[n].parent, k) : nullptr;
      if (!p.range || !up || !up->range) { continue; }
      if (p.dim != up->dim || p.lo < up->lo || p.hi > up->hi) {
        err = Name(n) + ": " + PropStr(k, p) + " isn't within what it inherits (" + PropStr(k, *up) + ")";
        return false;
      }
    }
    return true;
  }

  bool CheckNode(uint32_t n, std::string& err) const {
    for (uint32_t s : NodeSenses(n)) { if (!CheckSense(s, err)) { return false; } }
    return CheckProps(n, err);
  }

  bool CheckAll(uint32_t n, std::string& err) const {
    if (!CheckNode(n, err)) { return false; }
    for (uint32_t k : nodes[n].kids) { if (!CheckAll(k, err)) { return false; } }
    return true;
  }

  //Checks every concept, printing each problem
  bool Validate() const {
    bool ok = true;
    std::vector<uint32_t> todo = roots;
    while (!todo.empty()) {
      uint32_t n = todo.back();
      todo.pop_back();
      std::string err;
      if (!CheckNode(n, err)) { std::cerr << err << "\n"; ok = false; }
      todo.insert(todo.end(), nodes[n].kids.begin(), nodes[n].kids.end());
    }
    return ok;
  }

  /******************** BUILDING ***********************/
  //id: reuse a stored ID (loading dict.bin), 0 = next free one
  uint32_t NewSense(const std::string& w, uint32_t n, const TypeList& tl, uint32_t id = 0) {
    if (!id) { id = senses.size(); }
    if (id >= senses.size()) { senses.resize(id + 1); }
    senses[id] = {syms.Get(w), n, tl, 0, true};
    spell[Lower(w)].push_back(id);
    return id;
  }

  uint32_t NewNode(uint32_t parent, const std::string& pre, uint32_t id = 0) {
    if (!id) { id = nodes.size(); }
    if (id >= nodes.size()) { nodes.resize(id + 1); }
    nodes[id] = {0, parent, {}, {}, pre, true};
    KidsOf(parent).push_back(id);
    return id;
  }

  //A new concept named word. Homographs are fine, but not two concepts with the same name under one parent
  uint32_t AddNode(const std::string& w, uint32_t parent, const TypeList& tl, const std::string& pre, std::string& err, uint32_t id = 0, uint32_t sid = 0) {
    for (uint32_t s : SensesOf(w)) {
      if (nodes[senses[s].node].parent == parent) { err = "'" + w + "' is already under " + (parent ? Name(parent) : "the root"); return 0; }
    }
    uint32_t n = NewNode(parent, pre, id);
    nodes[n].name = NewSense(w, n, tl, sid);
    return n;
  }

  //Another word for concept n. Returns the sense ID, 0 + err if n already has that word
  uint32_t AddSyn(const std::string& w, uint32_t n, const TypeList& tl, std::string& err, uint32_t sid = 0, int lg = 0) {
    //if (SenseIn(w, n)) { err = "'" + w + "' is already a word for " + Name(n); return 0; }
    //lg -1: its language is read later (dict.bin keeps languages after the senses), so a word of another language spelled the same is no clash
    for (uint32_t o : SensesOf(w)) { if (lg >= 0 && senses[o].node == n && senses[o].lang == lg) { err = "'" + w + "' is already a word for " + Name(n); return 0; } }
    uint32_t s = NewSense(w, n, tl, sid);
    senses[s].lang = lg < 0 ? 0 : lg;
    nodes[n].syns.push_back(s);
    return s;
  }

  //Forgets one sense: off its spelling and its concept's synonym list
  void DropSense(uint32_t s) {
    std::vector<uint32_t>& sp = spell[Lower(Spell(s))];
    for (int i = 0; i < sp.size(); i++) { if (sp[i] == s) { sp.erase(sp.begin() + i); break; } }
    if (sp.empty()) { spell.erase(Lower(Spell(s))); }
    std::vector<uint32_t>& ss = nodes[senses[s].node].syns;
    for (int i = 0; i < ss.size(); i++) { if (ss[i] == s) { ss.erase(ss.begin() + i); break; } }
    senses[s].live = false;
  }

  /******************** LEARNING ***********************/
  //Set the topics concept n comes up with (none: clear them)
  bool SetRelated(uint32_t n, const std::vector<std::string>& refs, std::string& err) {
    std::vector<uint32_t> rel;
    for (const std::string& r : refs) {
      uint32_t c = Find(r, err);
      if (!c) { return false; }
      if (c == n) { err = "a concept can't be its own topic"; return false; }
      rel.push_back(c);
    }
    nodes[n].rel = rel;
    return true;
  }

  //Set what concept n expects of its arguments (no slots: inherit from its parent again)
  bool SetExpect(uint32_t n, const std::vector<std::string>& slots, std::string& err) {
    std::vector<std::vector<uint32_t>> ex;
    if (!ParseExpect(slots, ex, err)) { return false; }
    nodes[n].expect = ex;
    return true;
  }

  //Learn a new concept for word under parent (any word for the parent concept: "feel" means feeling).
  //A verb's concept is named by its gerund, with the verb as a synonym: zorp => zorping (= zorp)
  uint32_t Define(const std::string& word, uint32_t parent, const std::string& typestr, std::string& err) {
    TypeList tl;
    if (!wtypes.Parse(typestr, tl, err)) { return 0; }
    bool ger = NamedByGerund(tl);
    uint32_t n = AddNode(ger ? Gerund(Lower(word)) : word, parent, ger ? TypeList{} : tl, "", err);
    if (!n) { return 0; }
    if (ger) { AddSyn(word, n, tl, err); }
    if (CheckNode(n, err)) { return n; }
    Erase(n, true);
    return 0;
  }

  //Learn another word for an existing concept (large = big). Returns the sense ID or 0 + err
  uint32_t AddSynonym(const std::string& word, uint32_t n, const std::string& typestr, std::string& err, int lg = 0) {
    TypeList tl;
    if (!wtypes.Parse(typestr, tl, err)) { return 0; }
    uint32_t s = AddSyn(word, n, tl, err, 0, lg);
    if (!s) { return 0; }
    if (CheckSense(s, err)) { return s; }
    DropSense(s);
    return 0;
  }

  //A verb concept: some sense of it is a verb (named by its gerund). Its senses are all forms of one verb
  bool IsVerbConcept(uint32_t n) const {
    for (uint32_t s : NodeSenses(n)) { if (NamedByGerund(senses[s].types)) { return true; } }
    return false;
  }

  //Make a synonym sense the concept's name (its old name becomes a synonym)
  bool MakeCanon(uint32_t s, std::string& err) {
    if (IsCanon(s)) { return true; }
    Node& x = nodes[senses[s].node];
    if (IsVerbConcept(senses[s].node)) { err = "verb concepts are named by their gerund (" + Name(senses[s].node) + ")"; return false; }
    for (int i = 0; i < x.syns.size(); i++) { if (x.syns[i] == s) { x.syns[i] = x.name; } }
    x.name = s;
    return true;
  }

  //The synonym seen most in text (ties: the first listed)
  //Its most used synonym in its key's language (a key is never another language's word: eau doesn't name water), 0 if none
  uint32_t MostUsedSyn(uint32_t n) const {
    uint32_t best = 0, lg = senses[nodes[n].name].lang;
    for (uint32_t s : nodes[n].syns) { if (senses[s].lang == lg && (!best || senses[s].uses > senses[best].uses)) { best = s; } }
    return best;
  }

  //Move a concept (and everything under it) to a new parent, as we learn where it belongs
  bool Move(uint32_t n, uint32_t parent, std::string& err) {
    if (IsAnc(parent, n)) { err = "can't move " + Name(n) + " under itself"; return false; }
    for (uint32_t s : SensesOf(Name(n))) {
      if (senses[s].node != n && nodes[senses[s].node].parent == parent) { err = "'" + Name(n) + "' is already under " + Name(parent); return false; }
    }
    uint32_t old = nodes[n].parent;
    Detach(n);
    nodes[n].parent = parent;
    KidsOf(parent).push_back(n);
    if (CheckAll(n, err)) { return true; }
    Detach(n);
    nodes[n].parent = old;
    KidsOf(old).push_back(n);  //PROBLEM: undoing a move puts the node last among its old siblings
    return false;
  }

  /* Forget a sense (we were pranked: it isn't real, or it's barely used). Other senses of the spelling stay.
       a verb (any sense of it)     the whole concept and all its senses go: they are forms of one verb
       a non-verb synonym           just that sense goes
       a non-verb concept's name    its most used synonym becomes the name, the concept stays
       a concept with no synonyms   the concept goes, its children move up to its parent
       all = true                   the concept, all its senses and everything under it go */
  bool Revoke(uint32_t s, bool all, std::string& err) {
    uint32_t n = senses[s].node;
    bool verb = IsVerbConcept(n);
    if (!all && !verb && !IsCanon(s)) { DropSense(s); return true; }
    if (!all && !verb && MostUsedSyn(n)) {  //another word of its language takes its name; other languages' go with it
      MakeCanon(MostUsedSyn(n), err);
      DropSense(s);
      return true;
    }
    bool branch = !nodes[n].parent || !nodes[nodes[n].parent].parent;  //concept, noun, action, ...: kids would change branch
    if (!all && branch && !nodes[n].kids.empty()) { err = Name(n) + " is a branch, its words would have nowhere to go"; return false; }
    Erase(n, all);
    return true;
  }

  void Detach(uint32_t n) {
    uint32_t p = nodes[n].parent;
    auto kept = KeepKnown(p);
    std::vector<uint32_t>& kids = KidsOf(p);
    for (int i = 0; i < kids.size(); i++) { if (kids[i] == n) { kids.erase(kids.begin() + i); break; } }
    Rebit(p, kept);
  }

  //Removes a concept and its senses. subtree: its descendants too, otherwise they take its place under its parent
  void Erase(uint32_t n, bool subtree) {
    uint32_t par = nodes[n].parent;
    auto kept = KeepKnown(par);
    std::vector<uint32_t>& sib = KidsOf(par);
    int pos = 0;
    while (pos < sib.size() && sib[pos] != n) { pos++; }
    if (pos < sib.size()) { sib.erase(sib.begin() + pos); }
    std::vector<uint32_t> kids = nodes[n].kids;
    nodes[n].kids.clear();
    for (int i = 0; i < kids.size(); i++) {
      if (subtree) { Erase(kids[i], true); continue; }
      nodes[kids[i]].parent = nodes[n].parent;
      sib.insert(sib.begin() + pos + i, kids[i]);
    }
    Rebit(par, kept);
    for (uint32_t s : NodeSenses(n)) { DropSense(s); }
    nodes[n].live = false;
    nodes[n].expect.clear();
    nodes[n].rel.clear();
    nodes[n].heard.clear();
    nodes[n].learnt.clear();
    nodes[n].near.clear();
    nodes[n].also.clear();
    nodes[n].slots.clear();
    for (Node& x : nodes) {  //expectations, topics, links and slot keys naming a forgotten concept lose it
      for (auto& slot : x.expect) { std::erase(slot, n); }
      std::erase(x.rel, n);
      std::erase_if(x.heard, [&](const Company& c) { return c.kind == n || c.at == Company::BY + n; });
      for (auto& slot : x.learnt) { std::erase(slot, n); }
      std::erase(x.near, n);
      std::erase_if(x.also, [&](const Link& l) { return l.parent == n; });
      std::erase_if(x.slots, [&](const Slot& sl) { return sl.key == n; });
    }
  }

  /******************** TEXT FORM ***********************/
  /* For reading and hand editing (./tai -export, -import). Indent 2 spaces per level:
       feeling:
         = feel: action.pred, action.trans    a synonym of the concept above, with its own types
         loving:                              a child concept
           = love: action.trans, thing@0.3 #4 #4 = seen 4 times
       eating: [animal, food]                 expects its subject under animal and object under food (_ = anything)
       bat: thing {baseball}                  comes up with baseball (topic links, for picking senses by context)
       baseball: thing (lasts 1h..2.5h..3.5h) properties, ; between them (see PROPERTIES)
       tool: thing <purpose!>                 slots, ; between them (see SLOTS): declared (! = needed) or filled
       knife: thing +weapon                   more parents (LINKS): +parent, %share when not all, ~confidence
         = [fr] couteau: thing                a word of another language (LANGUAGES): [language] before it
       dog: thing +tool%0.01..0.99~0.6..1     some dogs are tools (not inherited: not all are)
       zorp: thing ~0.6..1                    learned, not given: how sure it is under its parent (Belief.h);
                                              a slot value can have one too: <purpose: GERUND(...) ~0.6..1>
     A homograph is just the same spelling in another place. IDs aren't written: -import numbers concepts afresh */
  //A word of another language than English: [fr] before it
  std::string LangTag(uint32_t s) const { return senses[s].lang ? "[" + langs[senses[s].lang] + "] " : ""; }
  std::string SenseStr(uint32_t s) const {
    const Sense& x = senses[s];
    return (x.types.empty() ? "" : " " + wtypes.Str(x.types)) + (x.uses ? " #" + std::to_string(x.uses) : "");
  }

  void Emit(uint32_t n, int depth, std::string& out) const {
    const Sense& x = senses[nodes[n].name];
    std::string ex = ExpectStr(n), rl = RelStr(n), pr = PropsStr(n), sl = SlotStr(n);
    out += nodes[n].pre + std::string(depth * 2, ' ') + Name(n) + ":" + (x.types.empty() ? "" : " " + wtypes.Str(x.types)) +
           (ex.empty() ? "" : " " + ex) + (rl.empty() ? "" : " " + rl) + (pr.empty() ? "" : " " + pr) + (sl.empty() ? "" : " " + sl) +
           (nodes[n].sure.Given() ? "" : " ~" + nodes[n].sure.Str()) + LinksStr(n) +
           (x.uses ? " #" + std::to_string(x.uses) : "") + "\n";
    //for (uint32_t s : nodes[n].syns) { out += std::string(depth * 2 + 2, ' ') + "= " + Spell(s) + ":" + SenseStr(s) + "\n"; }
    //for (uint32_t s : nodes[n].syns) { out += std::string(depth * 2 + 2, ' ') + "= " + LangTag(s) + Spell(s) + ":" + SenseStr(s) + "\n"; }
    for (uint32_t s : nodes[n].syns) {
      const Sense& y = senses[s];
      out += std::string(depth * 2 + 2, ' ') + "= " + LangTag(s) + Spell(s) + ":" + (y.types.empty() ? "" : " " + wtypes.Str(y.types)) +
             //(y.reg ? " (" + Name(y.reg) + ")" : "") + (y.uses ? " #" + std::to_string(y.uses) : "") + "\n";
             (y.reg || y.gram ? " (" + (y.reg ? Name(y.reg) : "") + (y.reg && y.gram ? " " : "") + (y.gram ? Name(y.gram) : "") + ")" : "") +
             (y.uses ? " #" + std::to_string(y.uses) : "") + "\n";
    }
    for (uint32_t k : nodes[n].kids) { Emit(k, depth + 1, out); }
  }

  std::string Text() const {
    std::string out;
    for (uint32_t r : roots) { Emit(r, 0, out); }
    return out + tail;
  }

  //Builds an empty tree from the text form. Errors go to std::cerr
  bool FromText(const std::string& text) {
    gen.v = TreeGen::Next();
    std::stringstream in(text);
    std::string line, pending, err;
    std::vector<std::pair<int, uint32_t>> stack;  //(indent, node) on the path from the root
    std::vector<std::tuple<int, uint32_t, std::string>> expects, rels, slots, alsos, regs;  //regs: (line, sense, register)  //(line, node, [..] / {..} / <..>) resolved at the end: they can name later concepts
    bool incomment = false, ok = true;
    int no = 0;
    auto bad = [&](const std::string& why) { std::cerr << "line " << no << ": " << why << "\n"; ok = false; };
    while (std::getline(in, line)) {
      no++;
      size_t b = line.find_first_not_of(" \t\r");
      bool note = b == std::string::npos || incomment || line.compare(b, 2, "/*") == 0 || line.compare(b, 2, "//") == 0;
      if (b != std::string::npos && (incomment || line.compare(b, 2, "/*") == 0)) { incomment = line.find("*/") == std::string::npos; }
      if (note) { pending += line + "\n"; continue; }
      int indent = 0;
      for (int i = 0; i < b; i++) { indent += line[i] == '\t' ? 2 : 1; }
      bool syn = line.compare(b, 2, "= ") == 0;
      if (syn) { b += 2; }
      int lg = 0;  //= [fr] chien: thing (LANGUAGES)
      if (syn && line.compare(b, 1, "[") == 0) {
        size_t e = line.find(']', b);
        if (e == std::string::npos || (lg = LangId(line.substr(b + 1, e - b - 1))) < 0) { bad("bad language: " + line); continue; }
        b = line.find_first_not_of(' ', e + 1);
      }
      std::string sl;  //<slots> first: their meanings have ( ) and : in them
      if (size_t ls = line.find('<', b), rs = line.rfind('>'); ls != std::string::npos && rs != std::string::npos && rs > ls) {
        sl = line.substr(ls + 1, rs - ls - 1);
        line = line.substr(0, ls) + line.substr(rs + 1);
      }
      Sure sure = GIVEN;
      if (size_t tl = line.find(" ~", b); tl != std::string::npos) {  //zorp: thing ~0.6..1
        size_t te = line.find(' ', tl + 2);
        if (!Sure::Parse(line.substr(tl + 2, te == std::string::npos ? std::string::npos : te - tl - 2), sure)) { bad("bad confidence: " + line); continue; }
        line = line.substr(0, tl) + (te == std::string::npos ? "" : line.substr(te));
      }
      std::vector<std::string> links;  //+weapon, +tool%0.01..0.99~0.6..1
      for (size_t pl = line.find(" +", b); pl != std::string::npos; pl = line.find(" +", b)) {
        //size_t pe = line.find(' ', pl + 2);
        size_t pe = std::string::npos;  //to the next mark: a kind's name may be several words (+page part)
        for (const char* m : {" +", " #", " (", " [", " {", " <", " ~", " //"}) { pe = std::min(pe, line.find(m, pl + 2)); }
        links.push_back(line.substr(pl + 2, pe == std::string::npos ? std::string::npos : pe - pl - 2));
        line = line.substr(0, pl) + (pe == std::string::npos ? "" : line.substr(pe));
      }
      size_t colon = line.find(':', b + 1), hash = line.find('#', colon == std::string::npos ? b : colon);
      uint32_t uses = hash == std::string::npos ? 0 : std::stoul(line.substr(hash + 1));
      std::string rest = colon == std::string::npos ? "" : line.substr(colon + 1, hash == std::string::npos ? std::string::npos : hash - colon - 1), ex;
      size_t lb = rest.find('['), rb = rest.find(']');
      if (lb != std::string::npos && rb != std::string::npos && rb > lb) {
        ex = rest.substr(lb + 1, rb - lb - 1);
        rest = rest.substr(0, lb) + rest.substr(rb + 1);
      }
      std::string pr;
      size_t lp = rest.find('('), rp = rest.rfind(')');
      if (lp != std::string::npos && rp != std::string::npos && rp > lp) {
        pr = rest.substr(lp + 1, rp - lp - 1);
        rest = rest.substr(0, lp) + rest.substr(rp + 1);
      }
      std::string rl;
      size_t lc = rest.find('{'), rc = rest.find('}');
      if (lc != std::string::npos && rc != std::string::npos && rc > lc) {
        rl = rest.substr(lc + 1, rc - lc - 1);
        rest = rest.substr(0, lc) + rest.substr(rc + 1);
      }
      TypeList tl;
      if (colon == std::string::npos || !wtypes.Parse(rest, tl, err)) {
        bad("bad line (" + err + "): " + line);
        continue;
      }
      std::string word = line.substr(b, colon - b);
      while (!stack.empty() && stack.back().first >= indent) { stack.pop_back(); }
      if (syn) {
        if (stack.empty()) { bad("synonym with no concept above it: " + line); continue; }
        //if (!ex.empty() || !rl.empty() || !pr.empty() || !sl.empty()) { bad("expectations, topics, properties and slots go on the concept's line, not a synonym's: " + line); continue; }
        if (!ex.empty() || !rl.empty() || !sl.empty()) { bad("expectations, topics, properties and slots go on the concept's line, not a synonym's: " + line); continue; }
        uint32_t s = AddSyn(word, stack.back().second, tl, err, 0, lg);
        if (!s) { bad(err); continue; }
        senses[s].uses = uses;
        if (!pr.empty()) { regs.push_back({no, s, pr}); }  //= kid: thing (casual): its register (REGISTER)
        continue;
      }
      uint32_t n = AddNode(word, stack.empty() ? 0 : stack.back().second, tl, pending, err);
      if (!n) { bad(err); continue; }
      senses[nodes[n].name].uses = uses;
      nodes[n].sure = sure;
      if (!ex.empty()) { expects.push_back({no, n, ex}); }
      if (!rl.empty()) { rels.push_back({no, n, rl}); }
      if (!sl.empty()) { slots.push_back({no, n, sl}); }
      for (const std::string& l : links) { alsos.push_back({no, n, l}); }
      std::stringstream ps(pr);
      for (std::string item; std::getline(ps, item, ';');) {
        if (item.find_first_not_of(" \t") == std::string::npos) { continue; }
        std::string key;
        Prop p;
        if (!ParseProp(item, key, p, err)) { bad(err); continue; }
        nodes[n].props[key] = p;
      }
      pending.clear();
      stack.push_back({indent, n});
    }
    tail = pending;
    //for (auto& [ln, s, r] : regs) {  //a register names a flavor concept, maybe later in the file
    //  uint32_t rn = 0;
    //  for (uint32_t o : SensesOf(r)) { if (nodes[senses[o].node].name == o) { rn = senses[o].node; } }
    //  if (!rn) { no = ln; bad("no register concept " + r); continue; }
    //  senses[s].reg = rn;
    //}
    for (auto& [ln, s, rs] : regs) {  //a register names a flavor concept, a grammatical feature one under grammatical; maybe later in the file
      std::stringstream ws(rs);
      for (std::string r; ws >> r;) {
        uint32_t rn = 0;
        for (uint32_t o : SensesOf(r)) { if (nodes[senses[o].node].name == o) { rn = senses[o].node; } }
        if (!rn) { no = ln; bad("no register or grammatical concept " + r); continue; }
        bool gram = false;
        for (uint32_t a = nodes[rn].parent; a && !gram; a = nodes[a].parent) { gram = Name(a) == "grammatical"; }
        (gram ? senses[s].gram : senses[s].reg) = rn;
      }
    }
    for (auto& [ln, n, ex] : expects) {
      std::vector<std::string> slots;
      std::stringstream ss(ex);
      std::string sl;
      while (std::getline(ss, sl, ',')) {
        size_t a = sl.find_first_not_of(" \t"), z = sl.find_last_not_of(" \t");
        slots.push_back(a == std::string::npos ? "" : sl.substr(a, z - a + 1));
      }
      no = ln;
      if (!ParseExpect(slots, nodes[n].expect, err)) { bad(err); }
    }
    for (auto& [ln, n, rl] : rels) {
      std::vector<std::string> refs;
      std::stringstream ss(rl);
      std::string r;
      while (std::getline(ss, r, ',')) {
        size_t a = r.find_first_not_of(" \t"), z = r.find_last_not_of(" \t");
        if (a != std::string::npos) { refs.push_back(r.substr(a, z - a + 1)); }
      }
      no = ln;
      if (!SetRelated(n, refs, err)) { bad(err); }
    }
    for (auto& [ln, n, sl] : slots) {
      no = ln;
      if (!ParseSlots(n, sl, err)) { bad(err); }
    }
    for (auto& [ln, n, l] : alsos) {
      no = ln;
      if (!ParseLink(n, l, err)) { bad(err); }
    }
    return ok && Validate();
  }

  /******************** BINARY FORMAT ***********************/
  /* Data/dict.bin. All numbers are LEB128 varints (7 bits per byte, high bit = more follows).
       "TAID" version
       string table:  count, then each string as length + bytes. String 0 is ""
       concepts:      count, then in depth-first order (parents before children):
                        concept ID, parent (0 = root, else 1 + its index in this list), comment,
                        canonical sense, synonym count, synonym senses,
                        expectation slot count, per slot: concept count, concept IDs,
                        topic count, topic concept IDs,
                        property count, per property: key, kind (0 words, 1 range), then
                          words: count, words   range: unit kind, lo, typ, hi (double bits), times seen
                        slot count, per slot: key concept ID, need, value: a term, preorder (v8; v7 had text),
                          its confidence (v9)
                        confidence under its parent (v9): lo, hi in thousandths
                        other parents (v10): count, per link: parent concept ID, share lo, hi, confidence lo, hi
                        slot value shares (v11): after each slot's confidence, share lo, hi in thousandths
                        told shares (v12): after that, the share it was said to have, lo, hi
                        knowledge bits (v13): after that, count of 64-bit words, the words
       languages (v14), after the tail: count, names (string table), then count of senses in another language than
         English, per sense: sense ID, language index
       registers (v15), after that: count of senses with one, per sense: sense ID, register concept ID
       grammatical features (v16), after that: count of senses with one, per sense: sense ID, feature concept ID
     term: 0 word: sense ID, spelling   1 symbol (tag, guessed word): name   2 application: arg count, function, args
           3 variable
       tail comment
     sense: sense ID, spelling, type count, per type: type name, weight * 100 (0.3 => 30), then uses
     Spellings, comments and type names are indexes into the string table, so each is stored once.
     Concept and sense IDs are kept, so they mean the same thing every run */
  static constexpr uint8_t BIN_VERSION = 18;  //17: no ones (Link.one)  //16: grammatical features  //15: registers  //14: languages  //6 (no slots), 7 (slot values as text), 8 (no confidence), 9 (one parent), 10-12 load

  struct BinOut {
    std::vector<uint8_t> body;
    std::vector<std::string> strs{""};
    std::unordered_map<std::string, uint32_t> ids{{"", 0}};

    static void Var(std::vector<uint8_t>& b, uint64_t v) {
      do {
        uint8_t c = v & 0x7f;
        v >>= 7;
        b.push_back(c | (v ? 0x80 : 0));
      } while (v);
    }
    void U(uint64_t v) { Var(body, v); }
    void Str(const std::string& s) {
      auto it = ids.find(s);
      if (it == ids.end()) { it = ids.emplace(s, strs.size()).first; strs.push_back(s); }
      U(it->second);
    }
    void Sure_(const Sure& s) { U((uint64_t)std::lround(s.lo * 1000)); U((uint64_t)std::lround(s.hi * 1000)); }
    void Term_(uint32_t t) {
      ::Term x = terms.Get(t);
      if (x.k == TK::Sym && x.s) { U(0); U(x.s); Str(syms.Name(x.v)); }
      else if (x.k == TK::Sym) { U(1); Str(syms.Name(x.v)); }
      else if (x.k == TK::App) {
        U(2);
        U(x.args.size() - 1);
        for (uint32_t a : x.args) { Term_(a); }
      } else { U(3); }  //variables and lambdas don't belong in a stored meaning
    }
    void SenseRec(uint32_t id, const Sense& x) {
      U(id);
      Str(syms.Name(x.sym));
      U(x.types.size());
      for (auto [ti, w] : x.types) { Str(wtypes.types[ti].name); U((uint64_t)std::lround(w * 100)); }
      U(x.uses);
    }
  };

  struct BinIn {
    const std::vector<uint8_t>& b;
    size_t p = 0;
    bool bad = false;
    std::vector<std::string> strs;

    uint64_t U() {
      uint64_t v = 0;
      for (int sh = 0; sh < 64; sh += 7) {
        if (p >= b.size()) { break; }
        uint8_t c = b[p++];
        v |= (uint64_t)(c & 0x7f) << sh;
        if (!(c & 0x80)) { return v; }
      }
      bad = true;
      return 0;
    }
    Sure Sure_() {
      Sure s;
      s.lo = U() / 1000.f;
      s.hi = U() / 1000.f;
      if (!(s.lo <= s.hi && s.hi <= 1)) { bad = true; }
      return s;
    }
    uint32_t Term_(int depth = 0) {
      if (depth > 64) { bad = true; return 0; }
      uint64_t k = U();
      if (k == 0) {
        uint32_t s = U();
        return MkWord(syms.Get(Str()), s);
      }
      if (k == 1) { return MkTag(Str()); }
      if (k == 3) { return MkTag("_"); }
      if (k != 2) { bad = true; return 0; }
      uint64_t n = U();
      if (n > 64) { bad = true; return 0; }
      uint32_t f = Term_(depth + 1);
      std::vector<uint32_t> a;
      for (uint64_t i = 0; i < n && !bad; i++) { a.push_back(Term_(depth + 1)); }
      return bad ? 0 : MkApp(f, a);
    }
    std::string Str() {
      uint64_t i = U();
      if (i >= strs.size()) { bad = true; return ""; }
      return strs[i];
    }
    //Reads a sense record: ID, spelling, types, uses
    bool SenseRec(uint32_t& id, std::string& w, TypeList& tl, uint32_t& uses) {
      id = U();
      w = Str();
      uint64_t n = U();
      for (uint64_t i = 0; i < n && !bad; i++) {
        std::string name = Str();
        float wt = U() / 100.f;
        int ti = wtypes.Find(name);
        if (ti < 0) { std::cerr << "dict.bin: unknown type " << name << "\n"; return false; }
        tl.push_back({ti, wt});
      }
      uses = U();
      return !bad && id;
    }
  };

  //Every word in a stored meaning names a live sense
  bool LiveSenses(uint32_t t) const {
    ::Term x = terms.Get(t);
    if (x.k == TK::Sym) { return !x.s || (x.s < senses.size() && senses[x.s].live); }
    for (uint32_t a : x.args) { if (!LiveSenses(a)) { return false; } }
    return true;
  }

  void Order(uint32_t n, std::vector<uint32_t>& out) const {
    out.push_back(n);
    for (uint32_t k : nodes[n].kids) { Order(k, out); }
  }

  std::vector<uint8_t> Bytes() const {
    std::vector<uint32_t> order;
    for (uint32_t r : roots) { Order(r, order); }
    std::unordered_map<uint32_t, uint32_t> pos;  //node ID => 1 + index in order
    BinOut o;
    o.U(order.size());
    for (int i = 0; i < order.size(); i++) {
      const Node& x = nodes[order[i]];
      pos[order[i]] = i + 1;
      o.U(order[i]);
      o.U(x.parent ? pos[x.parent] : 0);
      o.Str(x.pre);
      o.SenseRec(x.name, senses[x.name]);
      o.U(x.syns.size());
      for (uint32_t s : x.syns) { o.SenseRec(s, senses[s]); }
      o.U(x.expect.size());
      for (auto& slot : x.expect) {
        o.U(slot.size());
        for (uint32_t e : slot) { o.U(e); }
      }
      o.U(x.rel.size());
      for (uint32_t r : x.rel) { o.U(r); }
      o.U(x.props.size());
      for (auto& [k, p] : x.props) {
        o.Str(k);
        o.U(p.range);
        if (!p.range) {
          o.U(p.words.size());
          for (const std::string& w : p.words) { o.Str(w); }
          continue;
        }
        o.U((uint8_t)p.dim);
        for (double d : {p.lo, p.typ, p.hi}) { o.U(std::bit_cast<uint64_t>(d)); }
        o.U(p.seen);
      }
      o.U(x.slots.size());
      for (const Slot& sl : x.slots) {
        o.U(sl.key);
        o.U(sl.need);
        o.U(sl.val != 0);
        if (sl.val) { o.Term_(sl.val); }
        o.Sure_(sl.sure);
        o.Sure_({sl.share.lo, sl.share.hi});
        o.Sure_({sl.told.lo, sl.told.hi});
        o.U(sl.known.size());
        for (uint64_t w : sl.known) { o.U(w); }
      }
      o.Sure_(x.sure);
      o.U(x.also.size());
      for (const Link& l : x.also) { o.U(l.parent); o.Sure_({l.share.lo, l.share.hi}); o.Sure_(l.sure); o.U(l.one); }
    }
    o.Str(tail);
    o.U(langs.size());
    for (const std::string& l : langs) { o.Str(l); }
    std::vector<uint32_t> other;
    for (uint32_t s = 1; s < senses.size(); s++) { if (senses[s].live && senses[s].lang) { other.push_back(s); } }
    o.U(other.size());
    for (uint32_t s : other) { o.U(s); o.U(senses[s].lang); }
    std::vector<uint32_t> reged;  //registers (v15)
    for (uint32_t s = 1; s < senses.size(); s++) { if (senses[s].live && senses[s].reg) { reged.push_back(s); } }
    o.U(reged.size());
    for (uint32_t s : reged) { o.U(s); o.U(senses[s].reg); }
    std::vector<uint32_t> grams;  //grammatical features (v16)
    for (uint32_t s = 1; s < senses.size(); s++) { if (senses[s].live && senses[s].gram) { grams.push_back(s); } }
    o.U(grams.size());
    for (uint32_t s : grams) { o.U(s); o.U(senses[s].gram); }
    std::vector<uint32_t> heards;  //what concepts were heard with (v17), in hundredths
    for (uint32_t n : order) { if (!nodes[n].heard.empty()) { heards.push_back(n); } }
    o.U(heards.size());
    for (uint32_t n : heards) {
      o.U(n);
      o.U(nodes[n].heard.size());
      for (const Company& c : nodes[n].heard) { o.U(c.at); o.U(c.kind); o.U((uint64_t)std::lround(c.n * 100)); }
    }
    std::vector<uint8_t> out{'T', 'A', 'I', 'D', BIN_VERSION};
    BinOut::Var(out, o.strs.size() - 1);
    for (int i = 1; i < o.strs.size(); i++) {
      BinOut::Var(out, o.strs[i].size());
      out.insert(out.end(), o.strs[i].begin(), o.strs[i].end());
    }
    out.insert(out.end(), o.body.begin(), o.body.end());
    return out;
  }

  //Builds an empty tree from Bytes()
  bool FromBytes(const std::vector<uint8_t>& b) {
    gen.v = TreeGen::Next();
    if (b.size() < 5 || b[0] != 'T' || b[1] != 'A' || b[2] != 'I' || b[3] != 'D' || (b[4] != BIN_VERSION && (b[4] < 6 || b[4] > BIN_VERSION))) {
      std::cerr << "dict.bin: not a TAI dictionary, or an old version (re-import its text form)\n";
      return false;
    }
    BinIn in{b, 5};
    in.strs.push_back("");
    uint64_t nstr = in.U();
    for (uint64_t i = 0; i < nstr && !in.bad; i++) {
      uint64_t len = in.U();
      if (in.p + len > b.size()) { in.bad = true; break; }
      in.strs.emplace_back(b.begin() + in.p, b.begin() + in.p + len);
      in.p += len;
    }
    std::vector<uint32_t> ids;
    std::vector<std::tuple<uint32_t, size_t, std::string>> texts;  //v7 slot values, read once every concept is in
    std::string err, w;
    uint64_t nnodes = in.U();
    for (uint64_t i = 0; i < nnodes && !in.bad; i++) {
      uint32_t id = in.U();
      uint64_t par = in.U();
      std::string pre = in.Str();
      uint32_t sid = 0, uses = 0;
      TypeList tl;
      if (!id || par > ids.size() || (id < nodes.size() && nodes[id].live) || !in.SenseRec(sid, w, tl, uses)) { in.bad = true; break; }
      if (sid < senses.size() && senses[sid].live) { in.bad = true; break; }
      uint32_t n = AddNode(w, par ? ids[par - 1] : 0, tl, pre, err, id, sid);
      if (!n) { std::cerr << "dict.bin: " << err << "\n"; return false; }
      senses[sid].uses = uses;
      ids.push_back(n);
      uint64_t nsyn = in.U();
      for (uint64_t k = 0; k < nsyn && !in.bad; k++) {
        TypeList stl;
        if (!in.SenseRec(sid, w, stl, uses) || (sid < senses.size() && senses[sid].live)) { in.bad = true; break; }
        if (!AddSyn(w, n, stl, err, sid, -1)) { std::cerr << "dict.bin: " << err << "\n"; return false; }  //its language comes later (v14)
        senses[sid].uses = uses;
      }
      uint64_t nslot = in.U();
      if (nslot > 16) { in.bad = true; break; }  //a word has a few arguments; more means a corrupt file
      nodes[n].expect.resize(nslot);
      for (auto& slot : nodes[n].expect) {
        uint64_t ne = in.U();
        if (ne > b.size()) { in.bad = true; break; }
        slot.resize(ne);
        for (uint32_t& e : slot) { e = in.U(); }
      }
      uint64_t nrel = in.U();
      if (nrel > b.size()) { in.bad = true; break; }
      nodes[n].rel.resize(nrel);
      for (uint32_t& r : nodes[n].rel) { r = in.U(); }
      uint64_t nprop = in.U();
      for (uint64_t k = 0; k < nprop && !in.bad; k++) {
        std::string key = in.Str();
        Prop& p = nodes[n].props[key];
        p.range = in.U();
        if (!p.range) {
          uint64_t nw = in.U();
          for (uint64_t w = 0; w < nw && !in.bad; w++) { p.words.push_back(in.Str()); }
          continue;
        }
        p.dim = (char)in.U();
        p.lo = std::bit_cast<double>(in.U());
        p.typ = std::bit_cast<double>(in.U());
        p.hi = std::bit_cast<double>(in.U());
        p.seen = in.U();
      }
      uint64_t nsl = b[4] >= 7 ? in.U() : 0;
      if (nsl > b.size()) { in.bad = true; break; }
      for (uint64_t k = 0; k < nsl && !in.bad; k++) {
        Slot sl;
        sl.key = in.U();
        sl.need = in.U();
        if (b[4] == 7) {
          std::string v = in.Str();
          if (!v.empty()) { texts.push_back({n, nodes[n].slots.size(), v}); }
        } else if (in.U()) {
          sl.val = in.Term_();
        }
        if (b[4] >= 9) { sl.sure = in.Sure_(); }
        if (b[4] >= 11) { Sure sh = in.Sure_(); sl.share = sl.told = {sh.lo, sh.hi}; }
        if (b[4] >= 12) { Sure sh = in.Sure_(); sl.told = {sh.lo, sh.hi}; }
        if (b[4] >= 13) {
          uint64_t nw = in.U();
          if (nw > 1024) { in.bad = true; break; }
          for (uint64_t k = 0; k < nw; k++) { sl.known.push_back(in.U()); }
        }
        nodes[n].slots.push_back(sl);
      }
      if (b[4] >= 9) { nodes[n].sure = in.Sure_(); }
      uint64_t nl = b[4] >= 10 ? in.U() : 0;
      if (nl > 64) { in.bad = true; break; }
      for (uint64_t k = 0; k < nl && !in.bad; k++) {
        Link l;
        l.parent = in.U();
        Sure sh = in.Sure_();
        l.share = {sh.lo, sh.hi};
        l.sure = in.Sure_();
        l.one = b[4] >= 18 && in.U();
        nodes[n].also.push_back(l);
      }
    }
    tail = in.Str();
    if (b[4] >= 14) {  //languages
      uint64_t nl = in.U();
      if (nl < 1 || nl > 255) { in.bad = true; }
      langs.clear();
      for (uint64_t k = 0; k < nl && !in.bad; k++) { langs.push_back(in.Str()); }
      uint64_t no = in.U();
      if (no > senses.size()) { in.bad = true; }
      for (uint64_t k = 0; k < no && !in.bad; k++) {
        uint32_t s = in.U(), l = in.U();
        if (s >= senses.size() || !senses[s].live || l >= langs.size()) { in.bad = true; break; }
        senses[s].lang = l;
      }
    }
    if (b[4] >= 15) {  //registers
      uint64_t nr = in.U();
      if (nr > senses.size()) { in.bad = true; }
      for (uint64_t k = 0; k < nr && !in.bad; k++) {
        uint32_t s = in.U(), r = in.U();
        if (s >= senses.size() || !senses[s].live || !r || r >= nodes.size()) { in.bad = true; break; }
        senses[s].reg = r;
      }
    }
    if (b[4] >= 16) {  //grammatical features
      uint64_t ng = in.U();
      if (ng > senses.size()) { in.bad = true; }
      for (uint64_t k = 0; k < ng && !in.bad; k++) {
        uint32_t s = in.U(), g = in.U();
        if (s >= senses.size() || !senses[s].live || !g || g >= nodes.size()) { in.bad = true; break; }
        senses[s].gram = g;
      }
    }
    if (b[4] >= 17) {  //what concepts were heard with
      uint64_t nh = in.U();
      if (nh > nodes.size()) { in.bad = true; }
      for (uint64_t k = 0; k < nh && !in.bad; k++) {
        uint32_t n = in.U();
        uint64_t m = in.U();
        if (!n || n >= nodes.size() || !nodes[n].live || m > b.size()) { in.bad = true; break; }
        for (uint64_t i = 0; i < m && !in.bad; i++) {
          Company c;
          c.at = in.U();
          c.kind = in.U();
          c.n = in.U() / 100.0f;
          if (!c.kind || c.kind >= nodes.size() || !nodes[c.kind].live || (c.at > Company::BY && (c.at - Company::BY >= nodes.size() || !nodes[c.at - Company::BY].live))) { in.bad = true; break; }
          nodes[n].heard.push_back(c);
        }
      }
    }
    for (uint32_t n : ids) {  //expectations may name concepts stored after them, so check once all are in
      for (auto& slot : nodes[n].expect) {
        for (uint32_t e : slot) { if (!e || e >= nodes.size() || !nodes[e].live) { in.bad = true; } }
      }
      for (uint32_t r : nodes[n].rel) { if (!r || r >= nodes.size() || !nodes[r].live) { in.bad = true; } }
      for (const Slot& sl : nodes[n].slots) {
        if (!sl.key || sl.key >= nodes.size() || !nodes[sl.key].live || (sl.val && !LiveSenses(sl.val))) { in.bad = true; }
      }
      for (const Link& l : nodes[n].also) { if (!l.parent || l.parent >= nodes.size() || !nodes[l.parent].live || l.parent == n) { in.bad = true; } }
    }
    for (auto& [n, i, v] : texts) { if (!(nodes[n].slots[i].val = ParseMeaning(v))) { in.bad = true; } }
    if (in.bad) { std::cerr << "dict.bin: truncated or corrupt\n"; return false; }
    if (!Validate()) { return false; }
    Relearn();
    return true;
  }

  bool Load(const std::string& path) {
    std::ifstream f(path, std::ios::binary);
    if (!f) { std::cerr << "Can't open " << path << "\n"; return false; }
    std::vector<uint8_t> b((std::istreambuf_iterator<char>(f)), std::istreambuf_iterator<char>());
    //return FromBytes(b);  //loaded onto what was there: a second load failed
    TypeTree t;
    if (!t.FromBytes(b)) { return false; }
    *this = std::move(t);
    return true;
  }

  bool Save(const std::string& path) const {
    std::vector<uint8_t> b = Bytes();
    std::ofstream f(path, std::ios::binary);
    if (!f) { std::cerr << "Can't write " << path << "\n"; return false; }
    f.write((const char*)b.data(), b.size());
    return true;
  }
};

inline TypeTree tree;
#include "Core.h"
inline int language = 0;  //the language read and spoken: an index into tree.langs (LANGUAGES)

//The global tree's meaning text (TypeTree::MeaningStr / ParseMeaning)
inline std::string MeaningStr(uint32_t t) { return tree.MeaningStr(t); }
inline uint32_t ParseMeaning(const std::string& text) { return tree.ParseMeaning(text); }
