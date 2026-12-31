#pragma once
#include "Parser.h"

/******************** WHAT A DEFINITION TURNS ON ***********************/
/* A definition says what kind of thing a word is, then what sets it apart: "a small mammal of the family ..., that rolls
   into a ball" is a mammal. Head finds the word it turns on, by part of speech:
     noun        the last word before what's added (of, that, with, a comma): mammal. A kind of fish, any of several birds:
                 fish, bird (grammar.txt definition-through)
     action      its first verb: to throw (something) with great force: throw
                 Something, someone, one who: what they stand for (the dictionary's refers): a thing, a person
                 Put, make, have (to put to death, to make contact) say little (grammar.txt definition-light): what else is said of it goes first
     adjective   the first adjective, after very, not, somewhat: very large: large. not: the other end of its scale. Of great size, having a
                 brown color: the scale that's named (size, color: classes of adjectives), and which end by the adjective on it
     adverb      the first adverb
   The sense of the word is the one the phrase reads best with. lacks: it isn't a word known: look it up first
     PROBLEM: what's added is only kept as told (TAI.h PLACING WORDS), not weighed: a toy gun is a gun here */
//Reads what no one said (a definition, a sentence tried another way): it leaves no trace on what's being talked about
inline Reading ReadAside(const std::vector<std::string>& words) {
  const Context was = context;
  const Reading r = ::Read(words);
  context = was;
  Parser::stanceOf = 0;
  Parser::politeOf = false;
  return r;
}

struct Gist {
  uint32_t node = 0;
  std::string word;   //as known: mammal
  std::string lacks;  //it, when it's not known
  bool other = false; //not: the opposite
  bool scale = false; //node is the scale itself, not something on it
  bool light = false; //a verb that says little by itself, and there's more: to put to death
  bool weak = false;  //lacks may be an adjective: a hairy, small ...; mental or ...

  static std::string Low(std::string s) { for (char& c : s) { c = std::tolower((unsigned char)c); } return s; }
  //The ways a definition says it, one after another: a small river; a large creek; a body of moving water
  //b: the part of speech. A verb's: sometimes preceded by forth: to produce ...: what it means says to
  static std::vector<std::string> Ways(const std::string& text, uint32_t b) {
    std::vector<std::string> out = Ways(text);
    const auto to = [&](const std::string& w) { const std::vector<std::string> ws = Words(w, true); return !ws.empty() && lex.InRole("infinitive", Low(ws[0])); };
    if (b == CORE(action) && std::ranges::any_of(out, to)) { std::erase_if(out, [&](const std::string& w) { return !to(w); }); }
    return out;
  }
  static std::vector<std::string> Ways(const std::string& text) {
    std::vector<std::string> out(1);
    int deep = 0;
    for (char c : text) { deep += (c == '(') - (c == ')'); if (deep <= 0 && (c == ';' || c == '.' || c == ':')) { out.emplace_back(); } else { out.back() += c; } }
    std::erase_if(out, [](const std::string& s) { return std::ranges::none_of(s, [](unsigned char c) { return std::isalpha(c); }); });
    if (std::vector<std::string> ws = out; std::erase_if(ws, [](const std::string& s) { return std::ranges::count_if(s, [](unsigned char c) { return std::isalpha(c); }) < 2; }) && !ws.empty()) { out = ws; }  //what's left of e.g. is no meaning
    if (out.size() > 4) { out.resize(4); }
    return out;
  }
  //Words of a definition's first sentence, commas of their own; what's in brackets is an aside, kept when it's a verb's object
  static std::vector<std::string> Words(const std::string& text, bool asides) {
    std::vector<std::string> out;
    std::string w;
    int deep = 0;
    const auto end = [&]() { while (!w.empty() && (w.back() == '\'' || w.back() == '-')) { w.pop_back(); } if (!w.empty()) { out.push_back(w); } w.clear(); };
    for (size_t i = 0; i < text.size(); i++) {
      const unsigned char c = text[i];
      if (c == '(') { end(); deep++; continue; }
      if (c == ')') { end(); deep = std::max(0, deep - 1); continue; }
      if (deep && (!asides || out.empty())) { continue; }  //(of a look) to direct: what it's said of, not what it means
      if (std::isalnum(c) || c >= 0x80 || ((c == '\'' || c == '-') && !w.empty())) { w += char(c); continue; }
      end();
      if (c == ',') { out.push_back(","); }
      if ((c == ';' || c == ':' || c == '.') && !out.empty()) { break; }
    }
    end();
    if (!out.empty() && !(out[0].size() > 1 && std::isupper((unsigned char)out[0][1])) && out[0] != "I") { out[0] = Low(out[0]); }  //Any ...: said at the start
    return out;
  }
  static bool In(const std::string& w, uint32_t branch) { return std::ranges::any_of(tree.WordSenses(Low(w), language), [&](uint32_t s) { return tree.BranchNode(tree.senses[s].node) == branch && !tree.senses[s].types.empty(); }); }
  static bool Known(const std::string& w) { return !::Unknown(w); }  //third, two: too
  //Does it join two of a kind? A, or b: not that, which starts a clause
  static bool Joins(const std::string& w) { return w == "," || (In(w, CORE(conjunction)) && !lex.InRole("relative", Low(w))); }
  static bool Numeral(const std::string& w) { static uint32_t at = 0; static auto lang = language; static Lexicon::NumForms f; if (at != tree.nodes.size() || lang != language) { f = lex.Forms(); at = tree.nodes.size(); lang = language; } return f.Get(Low(w)) != nullptr; }
  //Permitting, in a gap permitting passage through: an -ing form after what it's said of, with something after it
  static bool Going(const std::vector<std::string>& ws, size_t from, size_t i) {
    std::string b;
    if (i <= from || i + 1 >= ws.size() || Ends(ws[i + 1]) || (Nodes(ws[i - 1], CORE(noun), b).empty() && !In(ws[i + 1], CORE(determiner)) && !Numeral(ws[i + 1]))) { return false; }  //not a complete living thing
    for (const auto& [stem, f] : lex.Unending(Low(ws[i]))) { if (f == "ING" && stem.size() > 2) { return true; } }
    return false;
  }
  //The words w can be a form of, in branch: mammals: mammal
  static std::vector<uint32_t> Nodes(const std::string& w, uint32_t branch, std::string& base) {
    std::vector<uint32_t> out;
    for (const Analysis& a : lex.Analyze(Low(w))) {
      for (uint32_t s : tree.WordSenses(a.lemma, language)) {
        const uint32_t n = tree.senses[s].node;
        if (tree.BranchNode(n) != branch || tree.senses[s].types.empty() || (branch == CORE(noun) && CORE(aspect) && tree.IsAnc(n, CORE(aspect)))) { continue; }
        if (!IsIn(n, out)) { out.push_back(n); base = a.lemma; }
      }
    }
    return out;
  }
  //The one of ns said in phrase
  static constexpr int MOST = 12;  //words read to tell a head's senses apart
  static inline bool quick = false;  //any will do (Pages.h)
  static uint32_t Best(const std::vector<uint32_t>& ns, const std::vector<std::string>& phrase) {
    if (ns.size() < 2 || quick) { return ns.empty() ? 0 : ns[0]; }
    const Reading r = ReadAside(phrase.size() > MOST ? std::vector<std::string>(phrase.end() - MOST, phrase.end()) : phrase);  //PROBLEM: a definition's own words are read on the mind's time, a few ms
    for (size_t i = r.senses.size(); i-- > 0;) { if (IsIn(tree.senses[r.senses[i]].node, ns)) { return tree.senses[r.senses[i]].node; } }
    return ns[0];
  }
  //Does w end what's before it: of, that, with, and, a comma
  static bool Ends(const std::string& w) { return w == "," || In(w, CORE(preposition)) || In(w, CORE(conjunction)) || lex.InRole("relative", Low(w)) || lex.InRole("relative-of", Low(w)) || lex.InRole("definition-after", Low(w)); }
  //A supernatural being: the last of what's described, with nothing after it to be doing (an animal living in ...)
  static bool Naming(const std::vector<std::string>& ws, size_t from, size_t e, size_t at) {
    std::string b;
    if (e != at || e < from + 2 || (at < ws.size() && !Joins(ws[at])) || !Nodes(ws[e - 2], CORE(noun), b).empty()) { return false; }
    return std::ranges::any_of(lex.Analyze(Low(ws[e - 1])), [](const Analysis& a) { return a.swap == CAT_SING; });
  }
  static bool Verbal(const std::string& w) {  //related, used, having: a verb's form that's no noun
    std::string b;
    return !Nodes(w, CORE(action), b).empty() && b != Low(w) && Nodes(w, CORE(noun), b).empty();  //not dance: a noun it doesn't know
  }

  //An unknown word that ends as what's done to something: an institution created to ...
  static bool Made(const std::string& w) {
    if (Known(w)) { return false; }
    std::string b;
    return std::ranges::any_of(lex.Unending(Low(w)), [&](const auto& x) { return x.first.size() > 2 && (x.second.starts_with("PAST") || x.second.starts_with("PARTICIPLE")) && !Nodes(x.first, CORE(action), b).empty(); });  //(a trind isn't)
  }
  //Does it end as what's done to something, though nothing's known of it?
  static bool Partly(const std::string& w) { return !Known(w) && std::ranges::any_of(lex.Unending(Low(w)), [&](const auto& x) { return x.first.size() > 2 && x.first.size() + 2 <= w.size() && (x.second.starts_with("PAST") || x.second.starts_with("PARTICIPLE")); }); }
  //Is it a verb as the dictionary has it? A dance: likely a noun it hasn't
  static bool Doing(const std::string& w) { std::string b; return !Nodes(w, CORE(action), b).empty() && b == Low(w); }

  //More generally, any thought: how many words come before what it means, when they say it's the general one (grammar.txt definition-general)
  static int General(const std::vector<std::string>& ws) {
    for (int i = 0; i + 2 < (int)ws.size() && i < 2; i++) { if (lex.InRole("definition-general", Low(ws[i])) && ws[i + 1] == ",") { return i + 2; } }
    return 0;
  }
  static Gist Of(const std::string& text, uint32_t branch, const std::set<std::string>& nots = {}) {
    Gist h;
    std::vector<std::string> ws = Words(text, branch == CORE(action));
    ws.erase(ws.begin(), ws.begin() + General(ws));
    if (branch == CORE(noun)) { h.Noun(ws, nots); }
    else if (branch == CORE(action)) { h.Verb(ws, nots); }
    else { h.Quality(ws, branch, nots); }
    return h;
  }
  /* The verb a noun's definition says it's the doing of: the act of arriving; a set amount of travelling. "" if none; one not known as
     its -ing leaves it: arriv */
  static std::string DoneIn(const std::string& way) {
    const std::vector<std::string> ws = Words(way, false);
    const auto verb = [](const std::string& w) -> std::string {
      std::string b;
      if (!Nodes(w, CORE(action), b).empty()) { return b != Low(w) ? b : ""; }
      for (const auto& [stem, form] : lex.Unending(Low(w))) { if (form.starts_with("ING") && stem.size() > 2 && !Nodes(stem, CORE(action), b).empty()) { return b; } }  //travelling, a noun of its own: travel
      for (const auto& [stem, form] : lex.Unending(Low(w))) { if (form.starts_with("ING") && stem.size() > 2) { return stem; } }
      return "";
    };
    for (size_t i = 0; i + 2 < ws.size(); i++) {
      if (Low(ws[i + 1]) != lex.RoleWord("partitive")) { continue; }
      if (lex.InRole("definition-doing", Low(ws[i])) || Passes(ws[i])) { return verb(ws[i + 2]); }
    }
    return "";
  }
  //nots: words looked up that turned out to be no word of this kind
  static bool Many(const std::string& w) {  //dogs, canines; not class
    const std::string l = Low(w);
    return !lex.GuessOf(l, "PLURAL").empty() || std::ranges::any_of(lex.Unending(l), [](const auto& x) { return x.second.starts_with("PLURAL") && Known(x.first); });
  }
  //Kind, item, or more than one: items of clothing are clothing
  static bool Passes(const std::string& w) { return lex.InRole("definition-through", Low(w)) || std::ranges::any_of(lex.Unending(Low(w)), [](const auto& x) { return x.second.starts_with("PLURAL") && lex.InRole("definition-through", x.first); }); }
  void Noun(const std::vector<std::string>& ws, const std::set<std::string>& nots) {
    bool of = false;  //of a group
    for (size_t from = 0, at = 0; from < ws.size(); at = 0) {
      at = from;
      while (at < ws.size() && !Ends(ws[at]) && !Going(ws, from, at)) { at++; }
      size_t end = at;  //a vessel such as a plate: such has nothing after it, and the vessel is what's meant
      while (end > from + 1 && at < ws.size() && lex.InRole("definition-such", Low(ws[end - 1]))) { end--; }
      const bool such = end < at && end > from + 1;
      if (!such) { end = at; }
      for (size_t i = from + 1; i < end; i++) { if (In(ws[i], CORE(determiner)) && !lex.InRole("definition-through", Low(ws[i])) && !Numeral(ws[i])) { from = i; } }  //traditionally the third
      size_t e = end;
      std::string b, gone;  //gone: the last word that isn't a noun here, as far as is known
      for (size_t i = from; i < at; i++) {  //something that ..., one who ...
        if (uint32_t n = Stands(ws[i], at < ws.size() ? ws[at] : "")) { word = Low(ws[i]); node = n; return; }
      }
      bool name = false;
      while (e > from + 1 && std::isupper((unsigned char)ws[e - 1][0])) { e--; name = true; }  //the family Canidae
      while (e == at && at < ws.size() && In(ws[at], CORE(preposition)) && e > from + 1 && !In(ws[e - 2], CORE(determiner)) && lex.InRole("definition-of", Low(ws[e - 1]))) { e--; }  //a mammal belonging to the order: not a feeling of belonging
      //one that's a verb's form or no noun at all isn't it: an animal related to
      while (e > from && !(Naming(ws, from, e, at) && !nots.contains(Low(ws[e - 1]))) && (nots.contains(Low(ws[e - 1])) || Verbal(ws[e - 1]) || (e > from + 1 && !In(ws[e - 2], CORE(determiner)) && Made(ws[e - 1])) || (Known(ws[e - 1]) && !Doing(ws[e - 1]) && Nodes(ws[e - 1], CORE(noun), b).empty()))) { e--; if (gone.empty() && !nots.contains(Low(ws[e])) && !Numeral(ws[e]) && !In(ws[e], CORE(determiner)) && !lex.InRole("definition-through", Low(ws[e]))) { gone = Low(ws[e]); } }
      const bool through = at < ws.size() && ws[at] == lex.RoleWord("partitive");
      if (e == at && e > from + 1 && at < ws.size() && !through && In(ws[at], CORE(preposition)) && In(ws[e - 1], CORE(adjective)) && !In(ws[e - 2], CORE(adjective)) && !Nodes(ws[e - 2], CORE(noun), b).empty()) { e--; }  //a hard structure present in the mouth: the structure
      if (e == at && e > from + 1 && at < ws.size() && !through && In(ws[at], CORE(preposition)) && !In(ws[e - 2], CORE(determiner)) && (!Nodes(ws[e - 2], CORE(noun), b).empty() || (!Known(ws[e - 2]) && !Degree(ws[e - 2]) && !Partly(ws[e - 2]))) && Nodes(ws[e - 1], CORE(noun), b).empty() && Partly(ws[e - 1])) { e--; }  //liquid contained in a vessel: the liquid
      std::vector<uint32_t> ns = e > from ? Nodes(ws[e - 1], CORE(noun), b) : std::vector<uint32_t>{};
      if (!ns.empty() && e > from + 1) { std::string b2; if (const std::vector<uint32_t> two = Nodes(ws[e - 2] + " " + b, CORE(noun), b2); !two.empty()) { ns = two; b = b2; } }  //a physical object, not any object
      if (e == from && at == from + 1 && !gone.empty() && nots.contains(Low(gone)) && at + 1 < ws.size() && Joins(ws[at]) && !In(ws[at + 1], CORE(determiner))) { from = at + 1; continue; }  //a common, round fruit
      if (e == from && !gone.empty() && at < ws.size() && (!Joins(ws[at]) || !In(gone, CORE(adjective)))) { lacks = gone; weak = Joins(ws[at]); return; }  //a quality of ..., an opening: a noun it doesn't know
      const bool only = e == from || Numeral(ws[e - 1]) || Passes(ws[e - 1]) || (!ns.empty() && lex.InRole("definition-through", b)) || (name && through);
      const bool joins = at < ws.size() && Joins(ws[at]);
      if (only && (through || (e == from && joins))) { of |= through && at > from && lex.InRole("definition-member", Low(ws[at - 1])); from = at + 1; continue; }  //any of, small or large ...: what comes after
      if (of && In(ws[from], CORE(determiner)) && !Many(ws[e - 1])) {  //the order of ..., a group of ...
        if (through) { from = at + 1; continue; }
        word = Low(ws[e - 1]);
        node = CORE(thing);
        return;
      }
      if (e == from) { return; }
      size_t one = from + In(ws[from], CORE(determiner));
      while (one + 1 < e && Degree(ws[one])) { one++; }  //a slightly curved but almost flat dish: the dish
      if (joins && e == one + 1 && (one == from + In(ws[from], CORE(determiner)) || ns.empty() || In(ws[one], CORE(adjective)))) { if (const size_t to = Listed(ws, at + 1)) { from = to; continue; } }  //any land, aquatic, or semi-aquatic reptile: the reptile
      if (ns.empty()) { lacks = Low(ws[e - 1]); weak = joins; return; }
      word = b;
      node = Best(ns, {ws.begin() + from, ws.begin() + e});
      return;
    }
  }
  //Is head had of something by way: an item of furniture (which is no item)
  static bool Parted(const std::string& way, const std::string& head, std::string* by = nullptr) {
    const std::vector<std::string> ws = Words(way, false);
    for (size_t i = 1; i < ws.size(); i++) { if (Low(ws[i]) == head && ws[i - 1] == lex.RoleWord("partitive")) { if (by && i > 1) { *by = Low(ws[i - 2]); } return true; } }
    return false;
  }
  //Slightly, almost: how much what's after it is so
  static bool Degree(const std::string& w) { std::string b; return (In(w, CORE(adverb)) && !Ends(w) && !lex.InRole("negation", Low(w)) && !In(w, CORE(determiner))) || (w.ends_with("ly") && Nodes(w, CORE(noun), b).empty()); }
  //Where the last of a list of what describes one thing starts, the one with the thing in it (semi-aquatic reptile); 0 if from i on it's no such list
  static size_t Listed(const std::vector<std::string>& ws, size_t i) {
    std::string b;
    for (int n = 0; i < ws.size(); n++) {
      bool much = false;  //almost flat: flat is how something is, known or not
      while (i < ws.size() && (Joins(ws[i]) || Degree(ws[i]))) { much = Degree(ws[i]); i++; }
      size_t e = i;
      while (e < ws.size() && !Ends(ws[e])) { e++; }
      if (e == i) { return 0; }
      if (std::any_of(ws.begin() + i, ws.begin() + e, [](const std::string& w) { return In(w, CORE(determiner)); }) || (!In(ws[i], CORE(adjective)) && !Nodes(ws[i], CORE(action), b).empty() && b == Low(ws[i]))) { return 0; }  //to hold or suddenly release an object
      if (e > i + 1) { return !In(ws[i], CORE(determiner)) && !In(ws[i], CORE(adverb)) && !Low(ws[i]).ends_with("ly") && (!Nodes(ws[e - 1], CORE(noun), b).empty() || (much && e == i + 2 && !Known(ws[e - 1]))) ? i : 0; }
      if (!Nodes(ws[i], CORE(noun), b).empty() || e >= ws.size() || !Joins(ws[e])) { return 0; }
      i = e;
    }
    return 0;
  }
  //What a word that stands for any thing or person means: something, someone, one who
  static uint32_t Stands(const std::string& w, const std::string& next) {
    if (lex.InRole("definition-through", Low(w)) && (lex.InRole("means-person", Low(next)) || lex.InRole("relative-of", Low(next)))) { return CORE(person); }  //one who, one whose
    if (lex.InRole("definition-thing", Low(w))) { return CORE(thing); }
    for (uint32_t s : tree.WordSenses(Low(w), language)) {
      const uint32_t n = tree.senses[s].node;
      if (!IsPronoun(n)) { continue; }
      std::string err;
      if (const Prop* p = tree.PropOf(n, "refers"); p && !p->words.empty()) { return tree.Find(p->words[0], err); }
    }
    return 0;
  }
  void Verb(const std::vector<std::string>& ws, const std::set<std::string>& nots) {
    for (size_t i = 0; i < ws.size(); i++) {
      if (ws[i] == "," || lex.InRole("infinitive", Low(ws[i])) || nots.contains(Low(ws[i]))) { continue; }
      std::string b;
      std::vector<uint32_t> ns = Nodes(ws[i], CORE(action), b);
      if (b != Low(ws[i])) { ns.clear(); }  //to wound: not what wind did
      if (ns.empty()) {
        //if (Known(ws[i]) || ws[i].ends_with("ly")) { continue; }  //to quickly ...
        if (Ends(ws[i]) || In(ws[i], CORE(adverb)) || In(ws[i], CORE(determiner)) || In(ws[i], CORE(pronoun))) { continue; }  //to quickly ...; to place: a verb it may not know
        lacks = Low(ws[i]);
        light = i + 1 < ws.size() && lex.InRole("definition-light", lacks);
        return;
      }
      size_t e = i + 1;
      while (e < ws.size() && ws[e] != "," && e < i + 8) { e++; }
      std::vector<std::string> phrase = {lex.RoleWord("second")};
      phrase.insert(phrase.end(), ws.begin() + i, ws.begin() + e);
      word = b;
      node = Best(ns, phrase);
      //light = i + 1 < ws.size() && lex.InRole("definition-light", b);
      const auto way = [](const std::string& w) { return lex.InRole("definition-light", Low(w)) || lex.InRole("definition-way", Low(w)) || In(w, CORE(adverb)) || In(w, CORE(preposition)) || In(w, CORE(conjunction)); };
      light = i + 1 < ws.size() && lex.InRole("definition-light", b) && !std::all_of(ws.begin() + i + 1, ws.begin() + e, way);  //to come or go down: going, and which way
      if (light) {  //to go from place to place, to go to a place: going too
        size_t k = i + 1;
        while (k < e && (way(ws[k]) || In(ws[k], CORE(determiner)))) { k++; }
        std::string x;
        if (k > i + 1 && k < e && way(ws[i + 1])) { for (uint32_t n : Nodes(ws[k], CORE(noun), x)) { if (n == CORE(place)) { light = false; } } }
      }
      return;
    }
  }
  //The class of adjectives a noun names: size, color, temperature
  static uint32_t Named(uint32_t n) {  //the class the noun n names (hue: color), 0 if it names none
    const Prop* p = n && IsNoun(n) ? tree.PropOf(n, "names") : nullptr;
    if (!p || p->words.empty()) { return 0; }
    for (uint32_t s : tree.SensesOf(p->words[0])) { const uint32_t c = tree.senses[s].node; if (tree.senses[s].live && IsAdjective(c) && tree.senses[s].types.empty()) { return c; } }
    return 0;
  }
  static uint32_t Scale(const std::string& w) {
    std::string b;
    for (uint32_t n : Nodes(w, CORE(noun), b)) { if (const uint32_t c = Named(n)) { return c; } }  //of a red hue
    for (uint32_t s : tree.SensesOf(Low(w))) { const uint32_t n = tree.senses[s].node; if (tree.senses[s].live && IsAdjective(n) && tree.senses[s].types.empty()) { return n; } }
    return 0;
  }
  void Quality(const std::vector<std::string>& ws, uint32_t branch, const std::set<std::string>& nots) {
    std::string b;
    for (size_t i = 0; i < ws.size(); i++) {
      if (lex.InRole("negation", Low(ws[i]))) { other = !other; continue; }
      const bool going = i == 0 && branch == CORE(adjective) && !Known(ws[i]) && std::ranges::any_of(lex.Unending(Low(ws[i])), [](const auto& x) { return x.second.find("ING") != std::string::npos; });  //proceeding at a low speed: a verb's, though it isn't known
      if (Ends(ws[i]) || going || Verbal(ws[i])) {  //of great size, having a brown color
        bool hi = false, lo = false;
        for (size_t k = i + 1; branch == CORE(adjective) && k < ws.size() && k < i + 8 && (!Ends(ws[k]) || In(ws[k], CORE(conjunction))); k++) {
          for (uint32_t n : Nodes(ws[k], CORE(adjective), b)) { hi |= tree.Flag(n, "high"); lo |= tree.Flag(n, "low"); }
          if (uint32_t n = Scale(ws[k])) { word = Low(ws[k]); node = n; scale = true; if (lo && !hi) { other = !other; } weak = hi == lo; return; }
        }
        //of short duration, having a thick coat: like what's said of it, when that's on a scale and it says no more
        size_t k = i + 1;
        while (k < ws.size() && (In(ws[k], CORE(determiner)) || (In(ws[k], CORE(adverb)) && Nodes(ws[k], CORE(adjective), b).empty()))) { k++; }
        if (branch == CORE(adjective) && Ends(ws[i]) && k + 1 < ws.size() && (k + 2 == ws.size() || ws[k + 2] == ",")) {
          for (uint32_t n : Nodes(ws[k], CORE(adjective), b)) { if (CORE(scaled) && tree.IsAnc(n, CORE(scaled))) { word = b; node = n; return; } }
        }
        return;
      }
      if (nots.contains(Low(ws[i]))) { return; }
      if (const std::vector<uint32_t> ns = Nodes(ws[i], branch, b); !ns.empty() && !(branch == CORE(adverb) && i + 1 < ws.size() && !Ends(ws[i + 1]))) { word = b; node = Best(ns, ws); return; }
      if (!Nodes(ws[i], CORE(adverb), b).empty()) { continue; }  //very
      if (Known(ws[i]) || i + 1 < ws.size()) { return; }  //having low spirits; a phrase that starts with something unknown is no guide
      lacks = Low(ws[i]);
      return;
    }
  }
};

/******************** HOW A WORD WAS USED ***********************/
/* What a sentence with a word it didn't know says of the word, read with a guess in its place: its part of speech, what the
   verb it's said with expects there (the zorp flew: an animal), and what else was said (what it's about) */
struct Use {
  std::string part;                          //noun, action, adjective, adverb; "" can't tell
  std::vector<std::vector<uint32_t>> wants;  //one of each of these it should be
  std::vector<std::pair<uint32_t, uint32_t>> by;  //the doings it's said to do (at 0), or to have done to it (1)
  bool firm = false;                         //...and nothing else does it, or has it done to it, as far as is known (eating: animals), not only what's usual there
  std::vector<uint32_t> with;                //concepts said with it
  std::set<std::string> words;               //the other words said with it, those that matter
  std::string of;                            //the word it's looked up for: it's in that one's definition
  int objects = -1;                          //a verb's: 0 none, 1 one
  bool single = false;                       //in a definition of a thing that can be counted
  std::set<std::string> to;                  //a verb's: what it's done to, by its words: eye (batting an eye)
  bool clause = false;                       //a verb's: said with a clause (she screamed that a bear was coming)
  bool topical = false;                      //words has what the word it's for is about, too (TAI.h Place)
  bool again = false;                        //known, but not so (TAI.h ANOTHER MEANING)
  std::string itself;                        //the word
  std::map<int, std::set<std::string>> sisters;  //the origins of its entry with a meaning that's of a kind wanted here, and what that says (pork: the meat of such an animal)
  uint32_t kind = 0;                         //what kind of thing its first meaning is
  bool told = false;                         //...or it was told so, not only what's been heard there so far (few things have: a nest is built too)
  bool before = false;                       //said of a noun: an adjective, or a noun as one (animal tissue)
  std::vector<uint32_t> said;                //adjectives said of it: soft
  bool where = false;                        //something was at or in it: at the party
  int count = -1;                            //one or some counted (a cold, colds) 1, none said (blue with cold) 0, can't tell (the cold) -1
  std::vector<std::string> sen;              //the sentence it was said in, to read again once more of its words are known (TAI.h THINKING BETTER OF A MEANING)
  std::vector<std::string> since;            //...and what else has been said with it since
  std::set<std::string> whose;               //whose it is, or what it's of, by their words: the tire of the car, the soldiers returned to their base
  std::vector<uint32_t> has;                 //what's said to be its own: the horse broke its leg
  std::set<std::string> onto;                  //the doings said to be done to something else: pushed the boat (with a pole)
  uint32_t taken = 0;                        //what it's been taken as (Of)
  std::set<std::string> names;               //...and as what it's found there: tears, tear
  std::vector<uint32_t> is;                  //the kinds of thing someone said it is: a wug is a bird

  //What t says any of names is: a kind of thing, told as so of the kind (not asked, denied or said of one of them)
  static uint32_t SaidToBe(uint32_t t, const std::set<std::string>& names) {
    const auto one = [](uint32_t x) -> uint32_t {  //a wug, wugs, a small bird: the last word
      const Term y = terms.Get(x);
      if (y.k != TK::App || y.args.size() != 2 || terms.Get(y.args[0]).k != TK::Sym) { return 0; }
      const Term h = terms.Get(y.args[0]);
      if (!(h.s ? tree.senses[h.s].node == CORE(a) : syms.Name(h.v) == "PLURAL")) { return 0; }
      uint32_t in = y.args[1];
      while (IsApp(in) && terms.Get(in).args.size() == 2) { in = terms.Get(in).args[1]; }
      return terms.Get(in).k == TK::Sym ? in : 0;
    };
    const Term p = terms.Get(t), c = p.k == TK::App && p.args.size() == 2 && syms.Name(terms.Get(p.args[0]).v) == "PRESENT" ? terms.Get(p.args[1]) : Term();
    if (c.k != TK::App || c.args.size() != 3 || terms.Get(c.args[0]).k != TK::Sym || Context::NodeOf(terms.Get(c.args[0]).s) != CORE(being)) { return 0; }
    const uint32_t who = one(c.args[1]), what = one(c.args[2]);
    if (!who || !what) { return 0; }
    std::string n = Gist::Low(syms.Name(terms.Get(who).v));
    Unstar(n);
    const uint32_t k = Context::NodeOf(terms.Get(what).s);
    return names.contains(n) && k && IsNoun(k) ? k : 0;
  }

  //How word is used in a definition it's what the definition turns on: the soft tissue of the body
  void Around(const std::string& text, const std::string& word) {
    const std::vector<std::string> ws = Gist::Words(text, false);
    size_t at = 0;
    std::string b;
    while (at < ws.size() && Gist::Low(ws[at]) != word && std::ranges::none_of(lex.Analyze(Gist::Low(ws[at])), [&](const Analysis& a) { return a.lemma == word; })) { at++; }
    if (at == ws.size()) { return; }
    if (Gist::Low(ws[at]) != word) { count = 1; }  //waters
    for (size_t i = at; i-- > 0 && ws[i] != ",";) {
      if (Gist::In(ws[i], CORE(determiner))) { if (Definite(ws[i]) == 0) { count = 1; } return; }
      if (Gist::In(ws[i], CORE(preposition)) || Gist::In(ws[i], CORE(conjunction))) { break; }
      for (uint32_t n : Gist::Nodes(ws[i], CORE(adjective), b)) { said.push_back(n); }
    }
  }
  //A determiner that counts one (a): 0, else (the, any, his) 1
  static int Definite(const std::string& w) { return std::ranges::any_of(tree.WordSenses(Gist::Low(w), language), [](uint32_t s) { return tree.senses[s].node == CORE(a); }) ? 0 : 1; }

  //node: what it was taken as, when it's no longer a guess
  static Use Of(const Reading& r, const std::set<std::string>& names, uint32_t node = 0) {
    Use u;
    u.taken = node;
    u.names = names;
    for (uint32_t t : r.terms) { Context::Concepts(t, u.with); u.Look(t, 0, 0, false, names); }
    if (u.count == 2) { u.count = -1; }  //the: either
    for (uint32_t t : r.terms) { u.Whose(t, t); }
    std::erase(u.with, node);  //itself isn't said with it
    return u;
  }
  //Is t, past its determiners, plural and adjectives, the word?
  static uint32_t Bare(uint32_t t) { while (IsApp(t) && terms.Get(t).args.size() == 2) { t = terms.Get(t).args[1]; } return t; }
  //What's meant by what may have something said of it: the boat, of the boat with a pole
  static uint32_t First(uint32_t t) { for (t = Bare(t); IsApp(t) && terms.Get(t).args.size() > 2; t = Bare(terms.Get(t).args[1])) {} return t; }
  static std::string Said1(uint32_t t) { const Term y = terms.Get(t); std::string n = y.k == TK::Sym ? Gist::Low(syms.Name(y.v)) : ""; Unstar(n); return n; }
  bool Itself(uint32_t t) const {
    const Term y = terms.Get(t);
    if (y.k != TK::Sym) { return false; }
    return (taken && y.s && tree.senses[y.s].node == taken) || names.contains(Said1(t));
  }
  //Whose the word is, or what it's of, in t (within all): the tire of the car; the soldier's base; the soldiers returned to their base: the
  //first thing said there
  void Whose(uint32_t t, uint32_t all) {
    const Term x = terms.Get(t);
    if (x.k == TK::Lam) { Whose(x.args[0], all); return; }
    if (x.k != TK::App) { return; }
    for (size_t i = 1; i < x.args.size(); i++) { Whose(x.args[i], all); }
    const uint32_t h = x.args[0], n = terms.Get(h).k == TK::Sym ? Context::NodeOf(terms.Get(h).s) : 0;
    if (x.args.size() > 2 && terms.Get(h).k == TK::Sym && (n ? IsAction(n) : syms.Name(terms.Get(h).v).ends_with("*"))) {  //known or guessed
      const std::string o = Said1(First(x.args[2]));
      if (!o.empty() && o != "_" && !Itself(Bare(x.args[1])) && !Itself(First(x.args[2]))) { onto.insert(Said1(h)); }
    }
    if (x.args.size() > 2 && n && IsAction(n) && Itself(Bare(x.args[1]))) {  //its leg
      const Term y = terms.Get(x.args[2]);
      const uint32_t d = y.k == TK::App && y.args.size() == 2 && terms.Get(y.args[0]).k == TK::Sym ? Context::NodeOf(terms.Get(y.args[0]).s) : 0, p = d && tree.PropOf(d, "owner") ? Bare(y.args[1]) : 0;
      const bool asked = terms.Get(all).k == TK::App && terms.Get(terms.Get(all).args[0]).k == TK::Sym && syms.Name(terms.Get(terms.Get(all).args[0]).v) == "QUESTION";
      const uint32_t o = n == CORE(having) && asked ? Bare(x.args[2]) : p;  //how many ears does a horse have? Told of a machine, a mouth is news
      if (o && terms.Get(o).k == TK::Sym && terms.Get(o).s) { AddNew(has, (uint32_t)Context::NodeOf(terms.Get(o).s)); }
    }
    const auto add = [&](uint32_t o) { const std::string w = Said1(o); if (!w.empty() && !names.contains(w) && !std::isupper((unsigned char)w[0])) { whose.insert(w); } };
    if (n == CORE(of) && x.args.size() == 3 && Itself(Bare(x.args[1]))) { add(Bare(x.args[2])); }
    if (x.args.size() == 3 && syms.Name(terms.Get(h).v) == "POSSESSIVE" && Itself(Bare(x.args[2]))) { add(Bare(x.args[1])); return; }  //the soldier's base
    if (x.args.size() != 2 || !Itself(Bare(x.args[1]))) { return; }
    if (!n || !tree.PropOf(n, "owner")) { return; }  //their
    const auto first = [&](auto&& me, uint32_t y) -> uint32_t {
      const Term z = terms.Get(y);
      if (z.k == TK::Sym) { const uint32_t k = Context::NodeOf(z.s); return !Itself(y) && ((k && IsNoun(k)) || (!k && syms.Name(z.v).ends_with("*") && std::islower((unsigned char)syms.Name(z.v)[0]))) ? y : 0; }
      if (z.k != TK::App) { return 0; }
      const Term f = terms.Get(z.args[0]);
      const uint32_t v = f.k == TK::Sym ? Context::NodeOf(f.s) : 0;
      (void)v;
      for (size_t i = 1; i < z.args.size(); i++) { if (const uint32_t o = me(me, z.args[i])) { return o; } }
      return 0;
    };
    if (const uint32_t o = first(first, all)) { add(o); }
  }
  static bool Modal(uint32_t s) { return s && std::ranges::any_of(tree.senses[s].types, [](const auto& y) { return wtypes.types[y.first].name == "modal"; }); }
  void Look(uint32_t t, uint32_t over, int slot, bool clause, const std::set<std::string>& names) {
    const Term x = terms.Get(t);
    const auto is = [&](uint32_t s) {
      const Term y = terms.Get(s);
      if (y.k != TK::Sym) { return false; }
      if (taken && y.s && tree.senses[y.s].node == taken) { return true; }
      std::string n = Gist::Low(syms.Name(y.v));
      if (!n.ends_with("*")) { return false; }
      Unstar(n);
      return names.contains(n);
    };
    if (x.k == TK::Lam) { Look(x.args[0], over, slot, clause, names); return; }
    if (x.k == TK::Sym) {
      if (!is(t)) { return; }
      const uint32_t v = over && terms.Get(over).k == TK::Sym ? Context::NodeOf(terms.Get(over).s) : 0;
      const uint32_t vs = v ? terms.Get(over).s : 0;
      const bool either = vs && v != CORE(being) && slot == 1 && count < 0 && tree.IsVerbConcept(v) && std::ranges::any_of(tree.senses[vs].types, [](const auto& y) { return wtypes.types[y.first].name == "action.pred"; });  //he got emotional: what he got, or how
      if (part.empty() && !either) { part = v && v == CORE(being) && slot == 1 ? "adjective" : "noun"; if (part == "noun" && count < 0) { count = 0; } }
      //(What's only wanted for its having been heard here before says nothing of what it is: climbing, by spiders)
      if (const auto* ex = v && part == "noun" ? tree.Expect(v) : nullptr; ex && slot < (int)ex->size() && !(*ex)[slot].empty() && !(taken && IsIn(taken, (*ex)[slot]))) { wants.push_back((*ex)[slot]); firm |= tree.IsVerbConcept(v) && slot < 2 && (slot ? tree.Named(v, "onlyto") : tree.OnlyOrMost(v, 0));  /*what's mostly eaten is food, but a frog eats flies*/ told |= tree.Told(v); }
      if (v && part == "noun" && slot < 2 && tree.IsVerbConcept(v) && !IsIn(std::pair{v, (uint32_t)slot}, by)) { by.push_back({v, (uint32_t)slot}); }
      return;
    }
    if (x.k != TK::App) { return; }
    const uint32_t n = terms.Get(x.args[0]).k == TK::Sym ? Context::NodeOf(terms.Get(x.args[0]).s) : 0;
    const uint32_t br = n ? tree.BranchNode(n) : 0;
    const std::string tag = terms.Get(x.args[0]).k == TK::Sym ? syms.Name(terms.Get(x.args[0]).v) : "";
    const bool tense = !n && tag.size() > 1 && std::ranges::all_of(tag, [](unsigned char c) { return std::isupper(c) || c == '_'; }) && tag != "PLURAL";
    const auto bare = [&](uint32_t in) {  //past the adjectives: a male zorp
      while (IsApp(in) && terms.Get(in).args.size() == 2) { const Term h = terms.Get(terms.Get(in).args[0]); if (h.k != TK::Sym || !h.s || !IsAdjective(tree.senses[h.s].node)) { break; } in = terms.Get(in).args[1]; }
      return in;
    };
    if (x.args.size() == 2 && br != CORE(adjective) && is(bare(x.args[1]))) {
      if (n == CORE(a) || tag == "PLURAL") { count = 1; } else if (br == CORE(determiner) && count < 0) { count = 2; }
    }
    if (br == CORE(adjective) && x.args.size() == 2) {  //a soft zorp, a soft old zorp
      uint32_t in = x.args[1];  //soft old zorps
      while (IsApp(in) && terms.Get(in).args.size() == 2) { in = terms.Get(in).args[1]; }
      if (is(in) && !IsIn(n, said)) { said.push_back(n); }
    }
    if (is(x.args[0])) {
      const auto told = [&](uint32_t a) { const Term y = terms.Get(a); if (y.k != TK::App || y.args.size() != 2 || terms.Get(y.args[0]).k != TK::Sym) { return false; } const std::string g = syms.Name(terms.Get(y.args[0]).v); return g == "PAST" || g == "PRESENT" || g == "FUTURE"; };
      if (x.args.size() > 2 && told(x.args.back())) { this->clause = true; }
      for (size_t i = 2; i < x.args.size() && part.empty(); i++) { std::vector<uint32_t> cs; Context::Concepts(x.args[i], cs); for (uint32_t c : cs) { to.insert(Gist::Low(tree.Name(c))); } }
      if (clause || x.args.size() > 2) { if (part.empty()) { part = "action"; objects = this->clause ? -1 : (int)x.args.size() - 2; } }
      else if (part.empty()) { part = "adjective"; before = true; }
    }
    const bool on = br == CORE(adverb) || (br == CORE(preposition) && x.args.size() == 2);  //on a clause: did John turn out?
    //if (br == CORE(action) || (clause && !tense && !on)) { for (size_t i = 1; i < x.args.size(); i++) { Look(x.args[i], x.args[0], (int)i - 1, false, names); } return; }
    if (x.args.size() == 2 && n && Modal(terms.Get(x.args[0]).s)) { Look(x.args[1], 0, 0, true, names); return; }  //any animal can zorp: what it can do, no zorp animal
    if (br == CORE(action) || (clause && !tense && !on)) {
      const auto its = [&](uint32_t a) { const Term y = terms.Get(a); return y.k == TK::App && y.args.size() == 2 && y.args[1] == x.args[1]; };
      for (size_t i = 1; i < x.args.size(); i++) { Look(x.args[i], x.args[0], (int)i - 1, i > 1 && i + 1 == x.args.size() && its(x.args[i]), names); }  //the dog wants to zorp: the dog's zorping
      return;
    }
    if ((br == CORE(determiner) || tag == "PLURAL") && x.args.size() == 2 && over && terms.Get(over).k == TK::Sym && Context::NodeOf(terms.Get(over).s) == CORE(being) && slot == 1) { over = 0; }  //is a zorp, are zorps: a thing
    for (size_t i = 1; i < x.args.size(); i++) { Look(x.args[i], x.args.size() == 2 ? over : 0, slot, tense || (clause && (!br || on)), names); }
    if (x.args.size() > 2 && br == CORE(preposition)) {
      if (n == CORE(at) || n == CORE(in) || n == CORE(in_place)) { uint32_t in = x.args[2]; while (IsApp(in) && terms.Get(in).args.size() == 2) { in = terms.Get(in).args[1]; } where |= is(in); }
      Look(x.args[1], over, slot, clause, names);
    }
  }
};
