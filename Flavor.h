#pragma once
#include <algorithm>
#include <cstdlib>
#include <sstream>
#include <string>
#include <tuple>
#include <vector>
#include "Term.h"
#include "Tree.h"

/******************** FLAVOR ***********************/
/* How a meaning was said, beside what it says. Reading is many to one (the ball was hit by the dog and the dog hit
   the ball are one term) and speaking one to many; a meaning's flavor is what tells the wordings apart, so the term
   and its flavor together go one to one with what's said (Utterance).
     content  the term, as today: what reasoning works on (World never sees the flavor unless it asks for it)
     flavor   marks (Mark): a feature set on the content or on a part of it, by its path (at: argument indices from
              the top, 1-based, 0 the head; empty: the whole utterance). The ball was hit by the dog: PAST(hit(the(dog),
              the(ball))) {demoted 1.1}
   Features are concepts, not words (Data: concept > flavor; Core.h CORE(polite)), in two layers:
     pragmatic  what it does, in any language, carried into another: topic, focus, contrast, emphasis, demoted (a
                doer left out of the way), polite, casual, formal, rude, indirect (an act done by another: can you
                pass the salt, a request), sarcastic (the literal claim's reverse meant)
     form       a free choice of one language's, dropped when translating (that said, digits or words, which / who /
                that, the x of y or y's x): English's are own-word, that-said, contracted, uninverted, spelled, digits,
                dashed, of-phrase, early-adverb, floated, piped, to-phrase, early-particle, number-run (Speak.h FLAVOR;
                grammar.txt form-choices lists those a language makes)
   What's meant is the content: an indirect request is the request, its flavor how it was put (indirect: a question
   of ability); a sarcastic remark is what it meant, the literal claim rebuilt from content and flavor. Neutral (no
   marks) is how the system says a meaning when nothing asks otherwise: Speak's canonical text.
   Read by synthesis (Speaker::Extract): a sentence's flavor is the fewest marks that make Speak say just its words, so
   reading and saying agree by construction, and what a language can choose is said in one place (Speak, grammar.txt).
   //FOR TESTING text form: {topic 1.2, demoted 1.1, polite, indirect:asking} (feat, :val, path)
   //PROBLEM: nothing marks a flavor yet (Extract: neutral); Speak ranks by it, so wordings will follow it once read
   //(done: Speaker::Extract, phase 1's form marks)
   PROBLEM: facts don't keep the flavor they were said with (quoting and recounting as said need it)
   PROBLEM: a path is into the term as read; CanonTerm moves tags out (to(PAST(x), y) => PAST(to(x, y))), which moves
   what's under them: marks are compared on terms as read, never on normal forms */
struct Mark {
  uint32_t feat = 0;            //a flavor feature (CORE(topic_flavor), CORE(polite)): a concept node
  uint32_t val = 0;             //what it's set to, a concept node (indirect:asking); 0: on
  std::vector<uint8_t> at;      //where in the content: argument indices from the top, 1-based; empty: all of it
  float sure = 1;               //how sure it was read so (a guessed sarcasm: less)
  bool operator==(const Mark& o) const { return feat == o.feat && val == o.val && at == o.at; }
  bool operator<(const Mark& o) const { return std::tie(feat, val, at) < std::tie(o.feat, o.val, o.at); }
};

struct Flavor {
  std::vector<Mark> marks;  //sorted, one per feature, value and place

  bool Neutral() const { return marks.empty(); }
  bool operator==(const Flavor& o) const { return marks == o.marks; }
  void Add(const Mark& m) {
    if (!m.feat || std::ranges::find(marks, m) != marks.end()) { return; }
    marks.insert(std::upper_bound(marks.begin(), marks.end(), m), m);
  }
  bool Has(uint32_t feat) const { return std::ranges::any_of(marks, [&](const Mark& m) { return m.feat == feat; }); }
  //How far apart two flavors are: the marks one has and the other doesn't (Speak ranks wordings by it)
  int Mismatch(const Flavor& o) const {
    int n = 0;
    for (const Mark& m : marks) { n += std::ranges::find(o.marks, m) == o.marks.end(); }
    for (const Mark& m : o.marks) { n += std::ranges::find(marks, m) == marks.end(); }
    return n;
  }
  //Only the pragmatic marks: what's carried into another language (form choices are one language's)
  Flavor Pragmatic() const {
    Flavor f;
    for (const Mark& m : marks) { if (CORE(pragmatic) && tree.IsAnc(m.feat, CORE(pragmatic))) { f.marks.push_back(m); } }
    return f;
  }
  //{topic 1.2, polite}: features by key, values after :, paths dotted
  std::string Str() const {
    std::string s = "{";
    for (int i = 0; i < marks.size(); i++) {
      const Mark& m = marks[i];
      s += (i ? ", " : "") + tree.Name(m.feat);
      if (m.val) { s += ":" + tree.Name(m.val); }
      for (int j = 0; j < m.at.size(); j++) { s += (j ? "." : " ") + std::to_string(m.at[j]); }
    }
    return s + "}";
  }
  //The flavor feature keyed key (under flavor), 0 if none
  static uint32_t FeatureNode(const std::string& key) {
    for (uint32_t s : tree.SensesOf(key)) {
      uint32_t n = tree.senses[s].node;
      if (CORE(flavor) && n != CORE(flavor) && tree.IsAnc(n, CORE(flavor))) { return n; }
    }
    return 0;
  }
  //The concept a value names: a flavor feature's key, else any concept's (indirect:asking); 0 if none
  static uint32_t ValueNode(const std::string& key) {
    if (uint32_t n = FeatureNode(key)) { return n; }
    for (uint32_t s : tree.SensesOf(key)) { return tree.senses[s].node; }
    return 0;
  }
  //Str's text back: {topic 1.2, polite}. false (err says why) if a feature isn't one
  static bool Parse(std::string s, Flavor& out, std::string& err) {
    out = {};
    while (!s.empty() && std::isspace((unsigned char)s.front())) { s.erase(0, 1); }
    while (!s.empty() && std::isspace((unsigned char)s.back())) { s.pop_back(); }
    if (s.size() < 2 || s.front() != '{' || s.back() != '}') { err = "a flavor is written {mark, ...}: " + s; return false; }
    s = s.substr(1, s.size() - 2);
    size_t i = 0;
    while (i < s.size()) {
      size_t j = s.find(',', i);
      std::string item = s.substr(i, j == std::string::npos ? std::string::npos : j - i);
      i = j == std::string::npos ? s.size() : j + 1;
      std::stringstream ss(item);
      std::string name, path;
      if (!(ss >> name)) { continue; }
      ss >> path;
      Mark m;
      size_t c = name.find(':');
      m.feat = FeatureNode(name.substr(0, c));
      if (!m.feat) { err = "not a flavor feature: " + name.substr(0, c); return false; }
      if (c != std::string::npos && !(m.val = ValueNode(name.substr(c + 1)))) { err = "no concept " + name.substr(c + 1); return false; }
      for (size_t p = 0; p < path.size();) {
        size_t d = path.find('.', p);
        int a = std::atoi(path.substr(p, d == std::string::npos ? std::string::npos : d - p).c_str());
        if (a < 0 || a > 255) { err = "a path is argument numbers (0 the head): " + path; return false; }
        m.at.push_back((uint8_t)a);
        p = d == std::string::npos ? path.size() : d + 1;
      }
      out.Add(m);
    }
    return true;
  }
};

//A meaning as said: what it says and how (one to one with a wording, in a language)
struct Utterance {
  uint32_t term = 0;
  Flavor flavor;
};

//The part of term t at path at (argument indices from 1, 0 the head), 0 if the path leaves it
inline uint32_t At(uint32_t t, const std::vector<uint8_t>& at) {
  for (uint8_t a : at) {
    Term x = terms.Get(t);
    if (x.k != TK::App || a >= x.args.size()) { return 0; }
    t = x.args[a];
  }
  return t;
}

//The path to the first place part is in t (depth first, head first), false if it isn't
inline bool PathTo(uint32_t t, uint32_t part, std::vector<uint8_t>& out) {
  if (t == part) { return true; }
  Term x = terms.Get(t);
  if (x.k != TK::App) { return false; }
  for (int i = 0; i < x.args.size() && i < 256; i++) {
    out.push_back((uint8_t)i);
    if (PathTo(x.args[i], part, out)) { return true; }
    out.pop_back();
  }
  return false;
}

//Text as its words, lowercase, marks dropped (a ' or - inside a word kept: doesn't, 5-10): what's compared as said.
//Written stress is kept (*dog* or *the dog*: each word *dog, grammar.txt stress), as a voice's would be
//Is c, after w, a byte of a letter with an accent or œ (UTF-8 C3, C5 and what follows)?
inline bool Accent(const std::string& w, char c) {
  auto lead = [](unsigned char b) { return b == 0xC3 || b == 0xC5; };
  return lead(c) || (!w.empty() && lead(w.back()) && (c & 0xC0) == 0x80);
}
inline std::vector<std::string> SpokenWords(const std::string& text) {
  std::vector<std::string> out;
  std::string w;
  bool stressed = false, closing = false;
  for (char c : text + " ") {
    if (stressMark.size() == 1 && c == stressMark[0]) { if (w.empty()) { stressed = true; } else { closing = true; } continue; }  //grammar.txt stress
    bool in = std::isalnum((unsigned char)c) || Accent(w, c) || ((c == '\'' || c == '-' || c == '.') && !w.empty());
    if (in) { w += std::tolower((unsigned char)c); continue; }
    while (!w.empty() && !std::isalnum((unsigned char)w.back()) && (unsigned char)w.back() < 0x80) { w.pop_back(); }
    w = Lower(w);  //É too
    if (!w.empty()) { out.push_back(stressed ? stressMark + w : w); }
    if (!w.empty() && closing) { stressed = false; }
    closing = false;
    w.clear();
  }
  return out;
}

/******************** READING FLAVOR ***********************/
/* (Was: Extract(toks, t), the flavor a parse's words and constructions would give: read by synthesis now,
   Speaker::Extract, in Speak.h)
inline Flavor Extract(const std::vector<std::string>& toks, uint32_t t) {
  (void)toks;
  (void)t;
  return {};
} */
