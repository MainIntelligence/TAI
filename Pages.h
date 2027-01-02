#pragma once
#include "Common.h"
#include "Define.h"
#include "Source.h"

/******************** ITS OWN DICTIONARY ***********************/
/* What a source said of a word, as this mind took it (TAI.h ITS OWN DICTIONARY): not its sentences, but for each meaning what it comes to in
   as few words as read to the same (Shorter: a drop; clear salty liquid), and the other words that tell it from the rest, in no order. So an
   entry read back from its page is weighed and placed as the source's own would be, with no one asked.
     sound en 1 /tɛə/ UK
     noun en 1 2: drop | words: clear crying eye liquid salty | labels: countable | of: .. | form: PLURAL | opposite: .. | same: ..
   the first number is which origin's, the second how deep (## in the source). partly: something in it wasn't understood
     PROBLEM: what a definition tells besides (a hammer is for hitting) is only in its words
     to, by: what a doing's definition says it's done to and by; seen to, seen by: what its examples show (TAI.h WHAT A VERB TAKES)
     sized: how big a thing's definition says it is, by others or in meters (TAI.h HOW BIG IT SAYS)
     term 3 talk smack: what it's said with, as a thing (TAI.h BY WHAT'S SAID WITH IT); from: a meaning its page doesn't say, had from one of those; says: of two words, what it means without one of them
     PROBLEM: the examples it's said in aren't kept, only what they taught while it was learned, and with: the words a doing is usually said
     with (bat: eye, eyelash) */
struct Page {
  static constexpr size_t SHORT = 8;  //words kept of a meaning nothing is known of
  static std::string Joined(const std::vector<std::string>& ws, const char* by = " ") { std::string o; for (const std::string& w : ws) { o += (o.empty() ? "" : by) + w; } return o; }
  static std::string Clean(std::string s) { for (char& c : s) { if (c == '|' || c == '\n') { c = ' '; } } return s; }

  static bool Same(const Gist& a, const Gist& b) { return a.node == b.node && a.word == b.word && a.lacks == b.lacks && a.other == b.other && a.scale == b.scale && a.light == b.light && a.weak == b.weak; }
  //One way a definition says it, in as few of its words as read to the same
  static inline std::function<bool(const std::string&)> thing;  //is word a thing's, by its page (set by Tai)? rich, round: no
  static std::string Shorter(const std::string& way, uint32_t b) {
    struct Quick { ~Quick() { Gist::quick = false; } } quick;
    Gist::quick = true;  //which sense a word is there is told when it's read back
    std::vector<std::string> ws = Gist::Words(way, false), out;
    std::string to;  //to flutter (one's eyelashes): what it's done to
    if (b == CORE(action)) { if (const size_t a = way.find('('), z = way.find(')', a == std::string::npos ? a : a + 1); z != std::string::npos) { std::string k; for (const std::string& w : Gist::Words(way.substr(a + 1, z - a - 1), true)) { if (!Gist::Nodes(w, CORE(noun), k).empty()) { to += " " + w; } } } }
    std::set<std::string> nots;
    Gist is = Gist::Of(Joined(ws), b);
    for (int i = 0; i < 4 && b == CORE(noun) && !is.lacks.empty() && thing && !nots.contains(is.lacks) && !thing(is.lacks); i++) { nots.insert(is.lacks); is = Gist::Of(Joined(ws), b, nots); }  //a common, round fruit
    if (b == CORE(noun) && !Gist::DoneIn(way).empty()) { for (size_t i = 1; i + 1 < ws.size(); i++) { if (Gist::Low(ws[i]) == lex.RoleWord("partitive")) { return Joined({ws.begin() + i - 1, ws.begin() + i + 2}); } } }  //act of arriving
    if (b != CORE(noun) && b != CORE(action)) {  //of great size, not in a state of sleep: how it's put says it
      for (const std::string& w : ws) { if (w != "," && out.size() < SHORT && !Gist::In(w, CORE(determiner))) { out.push_back(w); } }
      if (Same(Gist::Of(Joined(out), b), is)) { return Joined(out); }
      return Joined({ws.begin(), ws.begin() + std::min(ws.size(), SHORT)});
    }
    if (!is.node && is.lacks.empty()) { ws.resize(std::min(ws.size(), SHORT)); return Joined(ws); }
    for (size_t n = 1; n <= ws.size(); n++) { out.assign(ws.begin(), ws.begin() + n); if (Same(Gist::Of(Joined(out), b, nots), is)) { break; } }
    if (is.light) { out.assign(ws.begin(), ws.begin() + std::min<size_t>(ws.size(), 5)); std::erase_if(out, [](const std::string& w) { return Gist::In(w, CORE(determiner)); }); return Joined(out) + (to.empty() ? "" : " (" + to.substr(1) + ")"); }  //put to death: the verb alone says nothing
    size_t head = 0, from = 0;
    for (size_t i = 0; i < out.size(); i++) { if (Gist::Low(out[i]) == is.word || Gist::Low(out[i]) == is.lacks) { head = i; } }
    for (size_t i = 0; i < head; i++) { if (Gist::Ends(out[i])) { from = i + 1; } }
    for (size_t i = out.size(); i-- > 0;) {
      if (b == CORE(noun) && i >= from && i < head && Gist::In(out[i], CORE(adjective))) { continue; }  //a small bird
      std::vector<std::string> less = out;
      less.erase(less.begin() + i);
      if (!less.empty() && Same(Gist::Of(Joined(less), b, nots), is)) { out = less; }
    }
    return Joined(out) + (to.empty() ? "" : " (" + to.substr(1) + ")");
  }
  //m as it's kept. telling: the words that tell it from the others (Tai::Telling)
  static constexpr size_t SAID = 6;  //words of an example that's more what's usually said than a sentence
  static Meant Own(const Meant& m, uint32_t b, const std::vector<std::string>& telling, const std::string& itself) {
    Meant o = m;
    o.examples.clear();
    o.names.clear();
    o.text.clear();
    if (b && m.of.empty()) { for (const std::string& w : Gist::Ways(m.text, b)) { std::string s = Shorter(w, b), by; if (const Gist g = Gist::Of(w, b); b == CORE(noun) && Gist::Parted(w, g.lacks.empty() ? g.word : g.lacks, &by) && Gist::Passes(by) && !s.contains(" " + lex.RoleWord("partitive") + " ")) { s = by + " " + lex.RoleWord("partitive") + " " + s; } if (!s.empty()) { o.text += (o.text.empty() ? "" : "; ") + s; } } }
    if (const std::vector<std::string> ws = Gist::Words(m.text, false); !o.text.empty()) { if (const int n = Gist::General(ws)) { o.text = ws[n - 2] + " , " + o.text; } }
    std::set<std::string> in;
    for (const std::string& w : Source1::Words(o.text)) { std::string x; for (char c : w) { if (std::isalnum((unsigned char)c) || c == '-' || (unsigned char)c >= 0x80) { x += c; } } in.insert(Gist::Low(x)); }
    std::set<std::string> ws;
    for (const std::string& w : telling) { if (!in.contains(Gist::Low(w)) && !IsIn(w, m.with) && w.find_first_of(",;:()") == std::string::npos) { ws.insert(Gist::Low(w)); } }
    o.links.assign(ws.begin(), ws.end());
    o.with.clear();
    const auto goes = [&](const std::string& w) {
      const std::string x = Gist::Low(w);
      if (x == itself || o.with.size() >= Source1::WITH || !std::ranges::all_of(x, [](unsigned char c) { return std::isalpha(c) || c >= 0x80; }) || x.size() < 3 || IsIn(x, o.with)) { return; }
      if (std::ranges::any_of(tree.WordSenses(x, 0), [](uint32_t s) { const uint32_t b = tree.BranchNode(tree.senses[s].node); return b != CORE(noun) && b != CORE(action) && b != CORE(adjective); })) { return; }
      if (std::ranges::any_of(lex.Analyze(x), [&](const Analysis& a) { return a.lemma == itself; })) { return; }
      o.with.push_back(x);
    };
    if (b == CORE(action)) {
      for (const std::string& w : m.with) { goes(w); }
      for (const std::string& x : m.examples) { if (const std::vector<std::string> ws = Source1::Words(x); ws.size() <= SAID) { for (const std::string& w : ws) { goes(w); } } }  //to bat one's eyelashes
    }
    return o;
  }

  static std::string Write(const Entry& e) {
    std::string t;
    const auto field = [&](const char* k, const std::vector<std::string>& v) { std::vector<std::string> c; for (const std::string& x : v) { c.push_back(Clean(x)); } if (!v.empty()) { t += std::string(" | ") + k + ": " + Joined(c, ", "); } };
    for (const Sounded& s : e.sounds) { t += "sound " + s.lang + " " + std::to_string(s.origin) + " " + Clean(s.ipa) + " | " + Clean(Joined(s.who, ", ")) + "\n"; }
    for (const Meant& m : e.means) {
      t += (m.part.empty() ? "-" : m.part) + " " + m.lang + " " + std::to_string(m.origin) + " " + std::to_string(m.deep) + ": " + Clean(m.text);
      field("words", m.links);
      field("with", m.with);
      field("to", m.to);
      field("by", m.by);
      field("seen to", m.seento);
      field("seen by", m.seenby);
      field("sized", m.sized);
      field("labels", m.labels);
      if (!m.of.empty()) { field("of", {m.of}); }
      field("form", m.forms);
      field("opposite", m.against);
      field("same", m.alike);
      field("kinds", m.over);
      if (!m.gender.empty()) { field("gender", {m.gender}); }
      if (!m.plural.empty()) { field("plural", {m.plural}); }
      if (m.full) { t += " | full: yes"; }
      if (!m.says.empty()) { field("says", {m.says}); }
      if (!m.from.empty()) { field("from", {m.from}); }
      if (m.last) { t += " | last: " + std::to_string(m.last); }
      if (!m.whole) { t += " | partly: yes"; }
      t += "\n";
    }
    for (const Rendered& r : e.renders) { t += "said " + r.lang + " " + Clean(r.word) + " | part: " + r.part + (r.gender.empty() ? "" : " | gender: " + r.gender) + " | sense: " + Clean(r.sense) + "\n"; }
    for (const SaidWith& x : e.terms) { t += "term " + std::to_string(x.origin) + " " + Clean(x.text) + "\n"; }
    if (!e.topics.empty()) { t += "topics " + Clean(Joined(e.topics, ", ")) + "\n"; }
    if (!e.more.empty()) { t += "more " + e.more + "\n"; }
    return t;
  }
  static bool Read(const std::string& text, Entry& e) {
    std::stringstream ss(text);
    for (std::string l; std::getline(ss, l);) {
      if (l.empty()) { continue; }
      std::vector<std::string> fs;
      for (size_t a = 0, z; a != std::string::npos; a = z == std::string::npos ? z : z + 3) { z = l.find(" | ", a); fs.push_back(l.substr(a, z == std::string::npos ? z : z - a)); }
      std::map<std::string, std::string> by;
      for (size_t i = 1; i < fs.size(); i++) { if (const size_t c = fs[i].find(": "); c != std::string::npos) { by[fs[i].substr(0, c)] = fs[i].substr(c + 2); } }
      const auto many = [&](const std::string& s) { std::vector<std::string> o; for (const std::string& x : SplitTrim(s, ',')) { if (!x.empty()) { o.push_back(x); } } return o; };
      std::stringstream hs(fs[0]);
      std::string kind, lang;
      hs >> kind >> lang;
      if (kind == "says") { e.says.push_back(l.substr(5)); continue; }  //of a topic (Article.h)
      if (kind == "topics") { e.topics = many(fs[0].substr(7)); continue; }
      if (kind == "term") { SaidWith x; std::stringstream ts(l.substr(5)); ts >> x.origin >> std::ws; std::getline(ts, x.text); e.terms.push_back(x); continue; }
      if (kind == "more") { e.more = fs[0].substr(5); continue; }
      if (kind == "sound") { Sounded s; s.lang = lang; hs >> s.origin >> std::ws; std::getline(hs, s.ipa); if (fs.size() > 1) { s.who = many(fs[1]); } e.sounds.push_back(s); continue; }
      if (kind == "said") { Rendered r; r.lang = lang; hs >> std::ws; std::getline(hs, r.word); r.part = by["part"]; r.gender = by["gender"]; r.sense = by["sense"]; e.renders.push_back(r); continue; }
      const size_t c = fs[0].find(':');
      if (c == std::string::npos) { return false; }
      Meant m;
      m.part = kind == "-" ? "" : kind;
      m.lang = lang;
      hs >> m.origin >> m.deep;
      m.text = Source1::Trim(fs[0].substr(c + 1));
      m.links = many(by["words"]);
      m.with = many(by["with"]);
      m.to = many(by["to"]);
      m.by = many(by["by"]);
      m.seento = many(by["seen to"]);
      m.seenby = many(by["seen by"]);
      m.sized = many(by["sized"]);
      m.labels = many(by["labels"]);
      m.of = by["of"];
      m.forms = many(by["form"]);
      m.against = many(by["opposite"]);
      m.alike = many(by["same"]);
      m.over = many(by["kinds"]);
      m.gender = by["gender"];
      m.plural = by["plural"];
      m.says = by["says"];
      m.from = by["from"];
      m.full = by.contains("full");
      m.last = std::atoi(by["last"].c_str());
      m.whole = !by.contains("partly");
      e.means.push_back(m);
    }
    e.own = true;
    return true;
  }
};
