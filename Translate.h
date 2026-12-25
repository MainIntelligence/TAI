#pragma once
#include <functional>
#include <optional>
#include "Loose.h"
#include "Program.h"

/******************** A PROGRAM IN ANOTHER LANGUAGE ***********************/
/* A program's meaning (Code.h) brought to what another language can say (TAI.h TranslateCode). No language is named here: what
   one can say is had from its rows and its library, how it differs from its rules, and how a meaning it hasn't is said from
   Data/code/ways.txt, which is tried a way at a time until one can be said. What's done here is what no one meaning tells:
   where a name is told of (Placed) or not (Untold), what kind of value it holds, statements that have to go before or after
   (pre, post), loops of one sort as another, what's printed taken apart and put together again (PIECES), and functions' own
   lists where they can't grow (ROOM).
   What each value is, is had from the kinds a program tells (Program.h Look) or from running it (Loose.h Watch). A program
   takes nothing in, so how it ran is all it ever does; TAI.h runs the translation too, and only gives it if it prints the same */

struct Ways {
  struct Pat {
    enum K { SLOT, REST, FRESH, TEXT, NUMBER, WORD, APP } k = WORD;
    std::string s;          //the slot, the word
    uint32_t c = 0;         //its concept, if it is one
    std::vector<Pat> a;
    std::string in, by;     //E:P=$a: E with $a for what P is
  };
  struct If { std::string slot, kind; bool is = true; };
  struct Way { Pat from, to; std::vector<If> ifs; bool first = false; };
  std::map<std::string, std::vector<Way>> of;                  //by the head's key
  struct Alike { std::vector<std::string> keys; std::string kind; };
  std::vector<Alike> alike;
  std::map<std::string, std::string> helpers;                  //a doing => a function
  std::string in;                                              //the language they're in
  std::map<std::string, std::string> errors;                   //one language's kind of error => another's
  std::string err;

  static std::string Key(uint32_t t) { const Term x = terms.Get(t); return x.k != TK::Sym ? "" : x.s ? tree.Name(tree.senses[x.s].node) : syms.Name(x.v); }
  Pat Read(const std::string& s, size_t& i) {
    Pat p;
    while (i < s.size() && s[i] == ' ') { i++; }
    if (i < s.size() && s[i] == '"') {
      size_t e = i + 1;
      while (e < s.size() && s[e] != '"') { e += s[e] == '\\' ? 2 : 1; }
      p.k = Pat::TEXT;
      p.s = s.substr(i, e + 1 - i);
      i = e + 1;
      return p;
    }
    size_t e = i;
    while (e < s.size() && !std::strchr("(), ", s[e])) { e++; }
    std::string w = s.substr(i, e - i);
    i = e;
    if (const size_t c = w.find(':'); c != std::string::npos && w.find('=') != std::string::npos) { p.in = w.substr(c + 1, w.find('=') - c - 1); p.by = w.substr(w.find('=') + 1); w = w.substr(0, c); }
    p.s = w;
    if (w.empty()) { err = "nothing where a meaning goes: " + s; return p; }
    if (w[0] == '$') { p.k = Pat::FRESH; if (const size_t c = w.find(':'); c != std::string::npos) { p.in = w.substr(c + 1); p.s = w.substr(0, c); } }
    else if (std::isdigit((unsigned char)w[0])) { p.k = Pat::NUMBER; }
    else if (std::isupper((unsigned char)w[0]) && (w.size() == 1 || w.substr(1) == "...")) { p.k = w.size() == 1 ? Pat::SLOT : Pat::REST; p.s = w.substr(0, 1); }
    else { p.c = CodeLang::Concept(w); }
    if (i >= s.size() || s[i] != '(') { return p; }
    p.k = Pat::APP;
    for (i++; i < s.size() && s[i] != ')' && err.empty();) { p.a.push_back(Read(s, i)); while (i < s.size() && (s[i] == ' ' || s[i] == ',')) { i++; } }
    if (i >= s.size()) { err = "no ): " + s; return p; }
    i++;
    return p;
  }
  static std::vector<std::string> Split(const std::string& s, const std::string& by) { std::vector<std::string> o; size_t a = 0; for (size_t b; (b = s.find(by, a)) != std::string::npos; a = b + by.size()) { o.push_back(CodeLang::Trim(s.substr(a, b - a))); } o.push_back(CodeLang::Trim(s.substr(a))); return o; }
  bool Load(const std::string& path) {
    std::ifstream f(path);
    if (!f) { err = "no " + path; return false; }
    bool note = false;
    int n = 0;
    for (std::string line; std::getline(f, line);) {
      n++;
      line = CodeLang::Trim(line);
      if (note || line.starts_with("/*")) { note = line.find("*/") == std::string::npos; continue; }
      if (line.empty() || line.starts_with("//")) { continue; }
      if (line.starts_with("alike:")) { const auto h = Split(line.substr(6), " where "); Alike a; std::stringstream w(h[0]); for (std::string x; w >> x;) { a.keys.push_back(x); } if (h.size() > 1) { a.kind = h[1]; } alike.push_back(a); continue; }
      if (line.starts_with("errors:")) { const auto h = Split(line.substr(7), " = "); if (h.size() == 2) { errors[h[0]] = h[1]; errors.try_emplace(h[1], h[0]); } continue; }
      if (line.starts_with("helpers in:")) { in = CodeLang::Trim(line.substr(11)); continue; }
      if (line.starts_with("helper ")) { const size_t c = line.find(':'); helpers[CodeLang::Trim(line.substr(7, c - 7))] = CodeLang::Trim(line.substr(c + 1)); continue; }
      Way w;
      if (line.starts_with("first:")) { w.first = true; line = CodeLang::Trim(line.substr(6)); }
      std::string ifs;
      if (const size_t at = line.rfind(" where "); at != std::string::npos) { ifs = line.substr(at + 7); line = line.substr(0, at); }
      size_t i = 0;
      w.from = Read(line, i);
      if (const size_t eq = line.find(" = ", i); eq == std::string::npos) { err = "no = in it"; } else { i = eq + 3; w.to = Read(line, i); }
      if (!ifs.empty()) {
        for (std::string x : Split(ifs, " and ")) {
          If c;
          if (x.starts_with("to ") || x.starts_with("from ")) { c.slot = x.substr(0, x.find(' ')); c.kind = x.substr(x.find(' ') + 1); if (c.kind.starts_with("no ")) { c.is = false; c.kind = c.kind.substr(3); } }
          else if (const size_t k = x.find(" is "); k != std::string::npos) { c.slot = x.substr(0, k); c.kind = x.substr(k + 4); }
          else if (const size_t k = x.find(" isn't "); k != std::string::npos) { c.slot = x.substr(0, k); c.kind = x.substr(k + 7); c.is = false; }
          else { c.slot = x.substr(0, x.find(' ')); c.kind = x.substr(x.find(' ') + 1); }
          w.ifs.push_back(c);
        }
      }
      if (!err.empty()) { err = path + ":" + std::to_string(n) + ": " + err; return false; }
      of[w.from.s].push_back(w);
    }
    return true;
  }
};

inline const mach::Limits TRIED = [] { mach::Limits l; l.steps = 100000000; return l; }();  //how long a program may go on to be tried in both
struct Translator {
  using Seen = dyn::Seen;
  using Vec = std::vector<uint32_t>;
  CodeLang s, t;             //the language it's in, and the one it's to be in
  dyn::Names sn, tn;
  bool styped = false, ttyped = false;  //are kinds told in it?
  bool declares = false;     //does the other tell of names before they're used?
  const Ways& ways;
  std::string err, why;      //why: the first thing it had no way of saying
  std::vector<std::string> notes;
  std::map<std::pair<uint32_t, uint32_t>, Seen> seen;
  std::map<uint32_t, Seen> kin;          //what the translated are
  uint32_t within = 0;                   //the body being translated, as it was
  bool wide = false;                     //whole numbers need 64 bits
  std::set<std::string> used;            //every name there is
  std::set<std::string> helped;          //doings done by a helper
  std::map<std::string, std::string> headers;  //what's said by a library's rows => its header
  std::map<std::string, std::string> helpname;

  Translator(const Ways& w) : ways(w) {}

  /******************** TERMS ***********************/
  static uint32_t C(const std::string& key) {
    static std::unordered_map<std::string, uint32_t> had;
    static uint64_t gen = 0;
    if (gen != tree.gen.v) { had.clear(); gen = tree.gen.v; }
    const auto it = had.find(key);
    return it != had.end() ? it->second : had[key] = CodeLang::Concept(key);
  }
  static uint32_t N(const std::string& s) { return MkSym(syms.Get(s)); }
  static uint32_t Head(uint32_t x) { return CodeLang::HeadOf(x); }
  static bool Is(uint32_t x, const char* key) { const uint32_t c = C(key); return c && Head(x) == c; }
  static Vec A(uint32_t x) { return ToValues::Args(x); }
  static std::string Raw(uint32_t x) { return CodeLang::Raw(x); }
  static bool Num(uint32_t x) { const std::string r = Raw(x); return !r.empty() && std::isdigit((unsigned char)r[0]); }
  static bool Text(uint32_t x) { const std::string r = Raw(x); return !r.empty() && r[0] == '"'; }
  static bool Name(uint32_t x) { const std::string r = Raw(x); return !r.empty() && !std::isdigit((unsigned char)r[0]) && r[0] != '"' && r[0] != '\''; }
  static uint32_t App(const std::string& key, const Vec& a) { const uint32_t c = C(key); return MkApp(c ? c : N(key), a); }
  static bool Mentions(uint32_t x, uint32_t n) { if (x == n) { return true; } for (uint32_t y : A(x)) { if (Mentions(y, n)) { return true; } } return false; }
  static uint32_t Put(uint32_t x, uint32_t n, uint32_t by) { if (x == n) { return by; } Vec a = A(x); if (a.empty()) { return x; } for (uint32_t& y : a) { y = Put(y, n, by); } return MkApp(Head(x), a); }
  std::string Fresh(std::string n) { std::string m = n; for (int i = 2; used.contains(m) || Taken(m); i++) { m = n + (std::isdigit((unsigned char)n.back()) ? "_" : "") + std::to_string(i); } used.insert(m); return m; }
  static std::string InText(uint32_t x) { CodeLang c; std::string o; const std::string r = Raw(x); if (r.size() > 1) { c.Holds(r.substr(1, r.size() - 2), o); } return o; }
  static uint32_t TextT(const std::string& v) { return N(CodeLang::Quote(v)); }
  uint32_t NumT(const std::string& raw, bool decimal = false) {
    std::string r = raw;
    if (styped && ttyped && t.Canon(raw) == raw) { return N(raw); }
    if (r.find_first_of(".e") == std::string::npos || !decimal) { while (!r.empty() && std::strchr("uUlLfF", r.back())) { r.pop_back(); } }
    if (decimal && r.find_first_of(".e") == std::string::npos) { r += ".0"; }
    if (ttyped && !decimal && t.numbers.contains("suffixes") && r.size() > 9 && std::strtod(r.c_str(), nullptr) > 2147483647.0) { r += "l"; }
    const std::string c = t.Canon(r);
    if (c.empty()) { No(t.name + " has no number " + r); return N("0"); }
    Seen k;
    k.Add(c.find_first_of(".e") != std::string::npos ? 'd' : 'w');
    k.most = std::strtod(c.c_str(), nullptr);
    const uint32_t x = N(c);
    kin[x] = k;
    return x;
  }
  uint32_t No(const std::string& w) { if (why.empty()) { why = w; } return 0; }
  bool Fail(const std::string& w) { if (err.empty()) { err = w; } return false; }

  /******************** KINDS ***********************/
  Seen KindAt(uint32_t x) const {
    if (auto it = seen.find({within, x}); it != seen.end()) { return it->second; }
    if (Name(x)) { if (auto it = seen.find({0, x}); it != seen.end()) { return it->second; } }
    Seen k;
    const std::string r = Raw(x);
    if (Num(x)) { k.Add(r.find_first_of(".e") != std::string::npos ? 'd' : 'w'); k.most = std::strtod(r.c_str(), nullptr); }
    else if (Text(x)) { k.Add('s'); }
    else if (Is(x, "always-true") || Is(x, "never-true")) { k.Add('t'); }
    else if (Is(x, "nowhere")) { k.Add('n'); }
    else if (Is(x, "number-of-character")) { k.Add('c'); }
    return k;
  }
  Seen Kin(uint32_t x) const {
    if (auto it = kin.find(x); it != kin.end()) { return it->second; }
    Seen k;
    if (Text(x) || Is(x, "woven-text")) { k.Add('s'); }
    if (Num(x)) { k.Add(Raw(x).find_first_of(".e") != std::string::npos ? 'd' : 'w'); }
    if (Is(x, "list-of") || Is(x, "list-through") || Is(x, "filled-list")) { k.Add('l'); }
    if (Is(x, "always-true") || Is(x, "never-true")) { k.Add('t'); }
    if (Is(x, "nowhere")) { k.Add('n'); }
    if (Is(x, "function-of")) { k.Add('f'); }
    return k;
  }
  bool Simple(uint32_t x) const { return Num(x) || Text(x) || Name(x) || (Is(x, "member-of") && Simple(A(x)[0])) || (A(x).size() == 1 && SameHead(Ways::Key(Head(x)), "negative-of") && Num(A(x)[0])) || Is(x, "this-thing") || terms.Get(x).k == TK::Sym; }
  bool KindIs(uint32_t x, const Seen& k, const std::string& is) const {
    if (is == "whole") { return k.Only("wc"); }
    if (is == "decimal") { return k.Only("dw") && k.Has('d'); }
    if (is == "number" || is == "numbers") { return k.Only("wdct"); }
    if (is == "whole numbers") { return k.Only("wct"); }
    if (is == "truth") { return k.Only("t"); }
    if (is == "text" || is == "texts") { return k.Only("s"); }
    if (is == "list") { return k.Only("lxg"); }
    if (is == "fixed list") { return k.Only("x"); }
    if (is == "map") { return k.Only("m"); }
    if (is == "set") { return k.Only("e"); }
    if (is == "object") { return k.Only("j"); }
    if (is == "thing") { return k.Only("o"); }
    if (is == "an error") { return k.Only("r"); }
    if (is == "nothing") { return k.Only("nu"); }
    if (is == "a kind") { return k.Only("k"); }
    if (is == "with no sign") { return Unsigned(k); }
    if (is == "plain") { return k.Only("wdcstn"); }
    if (is == "plain values") { return k.Only("wdcstnu"); }
    if (is == "simple") { return Simple(x); }
    if (is == "never below 0") { return k.never; }
    if (is == "past 53 bits") { return k.Only("w") && (k.most > 9007199254740992.0 || (careful && k.bits == 64) || (Num(x) && std::strtod(Raw(x).c_str(), nullptr) > 9007199254740992.0)); }
    if (is == "goes below 0") { return k.below || Is(x, "negative-of"); }
    if (is == "a list of numbers") { return k.Only("lxegi") && k.of && k.of->Only("wdct"); }
    if (is == "a list of whole numbers") { return k.Only("lxeg") && (k.count == 0 || (k.of && k.of->Only("wc"))); }
    if (is == "a list of texts") { return k.Only("lxei") && k.of && k.of->Only("s"); }
    if (is == "an empty list") { return k.Only("lx") && k.count == 0; }
    if (is == "a short list") { return k.count > 0 && k.count < 7 && k.least > 0; }
    if (is == "more than one") { return k.least > 1; }
    if (is == "a whole decimal") { return k.Only("d") && !k.parts; }
    if (is == "sometimes whole") { return k.whole || (k.Has('w') && k.Has('d')); }
    return false;
  }

  /******************** SAYING A MEANING ***********************/
  const Ways::Alike* AlikeOf(const std::string& key, const Vec& a) const {
    for (const auto& w : ways.alike) {
      if (std::ranges::find(w.keys, key) == w.keys.end()) { continue; }
      if (std::ranges::all_of(a, [&](uint32_t x) { return KindIs(x, Kin(x), w.kind); })) { return &w; }
    }
    return nullptr;
  }
  bool SameHead(const std::string& a, const std::string& b) const { return a == b || std::ranges::any_of(ways.alike, [&](const auto& w) { return std::ranges::find(w.keys, a) != w.keys.end() && std::ranges::find(w.keys, b) != w.keys.end(); }); }
  using Bound = std::map<std::string, Vec>;
  bool Match(const Ways::Pat& p, uint32_t x, Bound& b) const {
    switch (p.k) {
      case Ways::Pat::SLOT: { const auto [it, fresh] = b.try_emplace(p.s, Vec{x}); return fresh || it->second == Vec{x}; }
      case Ways::Pat::TEXT: return Raw(x) == p.s;
      case Ways::Pat::NUMBER: return Raw(x) == p.s;
      case Ways::Pat::WORD: return p.c ? x == p.c : Raw(x) == p.s;
      case Ways::Pat::APP: {
        const Term y = terms.Get(x);
        if (y.k != TK::App && !(p.a.empty() && x == p.c)) { return false; }
        if (Head(x) != p.c && !SameHead(Ways::Key(Head(x)), p.s)) { return false; }
        return MatchAll(p.a, A(x), b);
      }
      default: return false;
    }
  }
  bool MatchAll(const std::vector<Ways::Pat>& ps, const Vec& a, Bound& b) const {
    for (size_t i = 0; i < ps.size(); i++) {
      if (ps[i].k == Ways::Pat::REST) { b[ps[i].s] = Vec(a.begin() + std::min(i, a.size()), a.end()); return a.size() >= i; }
      if (i >= a.size() || !Match(ps[i], a[i], b)) { return false; }
    }
    return ps.size() == a.size();
  }
  uint32_t Build(const Ways::Pat& p, const Bound& b, std::map<std::string, uint32_t>& fresh, const Seen* k) {
    auto one = [&](const std::string& n) -> uint32_t {
      if (n[0] == '$') { auto& f = fresh[n]; if (!f) { f = N(n == "$_" ? "_" : Fresh(n.substr(1))); } return f; }
      const auto it = b.find(n);
      return it == b.end() || it->second.size() != 1 ? 0 : it->second[0];
    };
    switch (p.k) {
      case Ways::Pat::SLOT: { const uint32_t x = one(p.s); if (p.in.empty()) { return x; } const uint32_t y = Put(x, one(p.in), one(p.by)); if (y) { const Seen z = Kin(x); kin.try_emplace(y, z); } return y; }
      case Ways::Pat::FRESH: { const uint32_t f = one(p.s); if (!p.in.empty()) { kin[f] = Seen(); kin[f].Add(p.in == "text" ? 's' : p.in == "decimal" ? 'd' : 'w'); } return f; }
      case Ways::Pat::TEXT: return N(p.s);
      case Ways::Pat::NUMBER: return NumT(p.s);
      case Ways::Pat::WORD: if (p.s == "whole-kind") { return C(wide || !t.rules.contains("numbers have sizes") ? "signed-64" : "signed-32"); } return p.c ? p.c : N(p.s);
      default: break;
    }
    Vec a;
    if (p.s == "as-it-is" && p.a.size() == 1) {  //by its own name, no way round it
      for (const auto& x : p.a[0].a) { a.push_back(Build(x, b, fresh, nullptr)); if (!a.back()) { return 0; } }
      const uint32_t y = Direct(p.a[0].s, a, {});
      if (y) { kin[y].ks = "d"; }
      return y;
    }
    for (const auto& x : p.a) {
      if (x.k == Ways::Pat::REST) { const auto& r = b.at(x.s); a.insert(a.end(), r.begin(), r.end()); continue; }
      const uint32_t y = Build(x, b, fresh, nullptr);
      if (!y) { return 0; }
      a.push_back(y);
    }
    if (p.c && !t.said.contains(p.c) && inner.contains(p.c) && !ways.of.contains(p.s)) { return MkApp(p.c, a); }
    return Say(p.s, a, k ? *k : Guess(p.s, a));
  }
  //What a way's inner meaning comes to, where nothing was seen of it
  Seen Guess(const std::string& key, const Vec& a) const {
    Seen k;
    static const std::set<std::string> texts = {"text-of", "by-form", "woven-text", "repeated", "letter-of-code", "letter-at", "joined-by", "join-them", "with-digits", "text-of-itself", "in-capitals", "in-small-letters"};
    static const std::set<std::string> wholes = {"whole-part-of", "whole-of", "quotient-down", "quotient-toward-zero", "remainder-down", "remainder-toward-zero", "how-many-in", "code-of-letter", "code-at", "whole-below", "whole-above", "bits-in-both", "bits-in-one", "bits-in-either", "open-bits-in-both", "open-bits-in-one", "whole-read", "text-order", "distance-from-zero"};
    static const std::set<std::string> decimals = {"true-quotient-of", "loose-quotient-of", "decimal-of", "square-root-of", "decimal-power-of"};
    static const std::set<std::string> lists = {"list-of", "list-from", "list-through", "filled-list", "each-changed", "those-where", "as-list", "part-from-to", "split-by", "turn-round", "in-order", "put-in-order-by", "list-so-long", "fill-with", "list-made-from", "fixed-list-of"};
    if (texts.contains(key)) { k.Add('s'); }
    else if (wholes.contains(key)) { k.Add('w'); }
    else if (decimals.contains(key)) { k.Add('d'); }
    else if (lists.contains(key)) {
      k.Add('l');
      if ((key == "those-where" || key == "as-list" || key == "part-from-to" || key == "in-order" || key == "turn-round" || key == "put-in-order-by" || key == "list-from") && !a.empty()) { k = Kin(a[0]); k.ks = "l"; }
      if (key == "list-of" && a.size() == 1 && Is(a[0], "all-of")) { k = Kin(A(a[0])[0]); k.ks = "l"; }
      if (key == "each-changed" && a.size() > 1 && Is(a[1], "function-of")) { const Vec g = A(A(a[1])[1]); if (Is(A(a[1])[1], "give-back") && g.size() == 1) { k.of = std::make_shared<Seen>(Kin(g[0])); } }
    }
    else if (const auto* w = AlikeOf(key, a); w && !a.empty()) { if (key.ends_with("than") || key.ends_with("-to") || key.ends_with("at-most") || key.ends_with("at-least")) { k.Add('t'); } else { for (uint32_t x : a) { k.Join(Kin(x)); } k.ks = k.Has('d') ? "d" : "w"; } }
    else if ((key == "through-keys" || key == "keys-of") && !a.empty() && Kin(a[0]).keys) { k.Add('i'); k.of = Kin(a[0]).keys; }
    else if (key == "goes-round-32" || key == "goes-round-64" || key == "back-to-32") { k = Kin(a[0]); }
    return k;
  }
  bool Holds(const Ways::Way& w, const Bound& b, const Seen& k) const {
    for (const auto& c : w.ifs) {
      bool so;
      if (c.slot == "to") { so = t.rules.contains(c.kind); }
      else if (c.slot == "from") { so = s.rules.contains(c.kind); }
      else if (c.slot == "it") { so = KindIs(0, k, c.kind); }
      else if (const auto w = Ways::Split(c.kind, " "); w.size() == 5 && w[1] == "with") {  //F is E with A as B: the one with B for A
        auto of = [&](const std::string& n) { const auto it = b.find(n); return it == b.end() || it->second.size() != 1 ? 0u : it->second[0]; };
        so = of(c.slot) && Put(of(w[0]), of(w[2]), of(w[4])) == of(c.slot);
      }
      else { const auto it = b.find(c.slot); if (it == b.end() || it->second.size() != 1) { return false; } so = KindIs(it->second[0], Kin(it->second[0]), c.kind); }
      if (so != c.is) { return false; }
    }
    return true;
  }
  static std::string LibKind(const Seen& k) { return k.ks.size() != 1 ? k.Only("wd") && !k.ks.empty() ? "decimal" : "any" : k.ks == "s" ? "text" : k.ks == "l" ? "list" : k.ks == "x" ? "fixed list" : k.ks == "m" ? "map" : k.ks == "e" ? "set" : k.ks == "g" ? "range" : k.ks == "w" ? "whole" : k.ks == "d" ? "decimal" : k.ks == "f" ? "function" : k.ks == "i" ? "iterator" : k.ks == "r" ? "error" : k.ks == "k" ? "kind" : "any"; }
  uint32_t Dotted(const std::string& n) const { const size_t d = n.find('.'); if (d == std::string::npos) { return N(n); } uint32_t x = N(n.substr(0, d)); for (size_t a = d + 1; a <= n.size();) { const size_t b = std::min(n.find('.', a), n.size()); x = App("member-of", {x, N(n.substr(a, b - a))}); a = b + 1; } return x; }
  static std::string Undotted(uint32_t x) { if (Name(x)) { return Raw(x); } if (!Is(x, "member-of")) { return ""; } const Vec a = A(x); const std::string l = Undotted(a[0]); return l.empty() ? "" : l + "." + Raw(a[1]); }
  //As the language has it itself: by a row, a function, a method, a kind
  uint32_t Direct(const std::string& key, const Vec& a, const Seen& k) {
    const uint32_t c = C(key);
    if (key == "how-many-in" && ttyped && a.size() == 1 && !Kin(a[0]).Only("s")) { return CountT(a[0]); }  //a list's length isn't kept with it
    if (const auto h = tn.heeds.find(key); h != tn.heeds.end() && int(a.size()) > h->second + 1) { return 0; }
    if (c && t.said.contains(c) && (!a.empty() || Value(c))) {
      if (const auto h = headers.find(key); h != headers.end()) { needs.insert(h->second); }
      return MkApp(c, a);
    }
    for (const auto& [n, d] : tn.functions) { if (d == key) { if (t.given.contains(n)) { needs.insert(t.HeaderOf(n)); } return App("call", [&] { Vec b{Dotted(n)}; b.insert(b.end(), a.begin(), a.end()); return b; }()); } }
    if (!a.empty()) {
      std::vector<std::string> as = {LibKind(Kin(a[0]))};
      if (as[0] == "whole" && tn.decimals) { as[0] = "decimal"; }
      if (as[0] == "range" || as[0] == "fixed list") { as.push_back("list"); }
      as.push_back("any");
      for (const std::string& w : as) {
        if (auto m = tn.methods.find(w); m != tn.methods.end()) { std::string best; for (const auto& [n, d] : m->second) { if (d == key && (best.empty() || n.size() < best.size())) { best = n; } } if (!best.empty()) { Vec b{App("member-of", {a[0], N(best)})}; b.insert(b.end(), a.begin() + 1, a.end()); return App("call", b); } }
        if (auto m = tn.properties.find(w); m != tn.properties.end() && a.size() == 1) { for (const auto& [n, d] : m->second) { if (d == key) { return App("member-of", {a[0], N(n)}); } } }
      }
    }
    for (const auto& x : tn.kinds) {
      if (x.made != key) { continue; }
      Vec b{N(x.name)};
      b.insert(b.end(), a.begin(), a.end());
      const bool made = t.said.contains(C("make-new")) && x.holds != "text" && x.holds != "decimal" && x.holds != "truth";
      return App(made ? "make-new" : "call", b);
    }
    (void)k;
    return 0;
  }
  std::set<uint32_t> inner;              //what's only part of something else it says, too
  bool Value(uint32_t c) const { return std::ranges::any_of(t.rows, [&](const auto& r) { return Head(r.mean) == c && t.cats[r.cat] == "value"; }); }
  std::set<std::string> needs;           //headers
  std::set<std::pair<std::string, Vec>> busy;
  uint32_t Say(const std::string& key, const Vec& a, const Seen& k) {
    if (std::ranges::find(a, 0u) != a.end() || busy.size() > 60) { return 0; }
    const auto me = std::pair{key, a};
    if (!busy.insert(me).second) { return 0; }
    const std::string was = why;
    uint32_t got = 0;
    auto tries = [&](bool first) {
      std::vector<const Ways::Way*> all;
      if (const auto it = ways.of.find(key); it != ways.of.end()) { for (const auto& w : it->second) { all.push_back(&w); } }
      for (const auto& f : ways.alike) {  //those of the concept its family is under
        if (f.keys[0] == key || std::ranges::find(f.keys, key) == f.keys.end() || !ways.of.contains(f.keys[0]) || !std::ranges::all_of(a, [&](uint32_t x) { return KindIs(x, Kin(x), f.kind); })) { continue; }
        for (const auto& w : ways.of.at(f.keys[0])) { all.push_back(&w); }
      }
      for (const auto* one : all) {
        const Ways::Way& w = *one;
        if (w.first != first) { continue; }
        Bound b;
        if (!(w.from.k == Ways::Pat::APP ? MatchAll(w.from.a, a, b) : a.empty()) || !Holds(w, b, k)) { continue; }
        std::map<std::string, uint32_t> fresh;
        const auto needs0 = needs;
        const auto helped0 = helped;
        got = Build(w.to, b, fresh, &k);
        if (got) { return; }
        needs = needs0;
        helped = helped0;
      }
    };
    tries(true);
    if (!got) { got = Direct(key, a, k); }
    if (!got) { for (const auto& w : ways.alike) { if (got || std::ranges::find(w.keys, key) == w.keys.end() || !std::ranges::all_of(a, [&](uint32_t x) { return KindIs(x, Kin(x), w.kind); })) { continue; } for (const std::string& o : w.keys) { if (o != key && t.said.contains(C(o)) && (got = Direct(o, a, k))) { break; } } } }
    if (!got) { tries(false); }
    if (!got && ways.helpers.contains(key)) { helped.insert(key); Vec b{N(HelpName(key))}; b.insert(b.end(), a.begin(), a.end()); got = App("call", b); }
    busy.erase(me);
    if (!got) { No(t.name + " has no way to say " + key + (a.empty() ? "" : " of " + KindSaid(Kin(a[0])))); return 0; }
    why = was;
    if (!k.ks.empty() || !kin.contains(got)) { kin[got] = k; }
    return got;
  }
  static std::string KindSaid(const Seen& k) {
    static const std::map<char, std::string> as = {{'w', "a whole number"}, {'d', "a decimal"}, {'t', "so or not"}, {'s', "a text"}, {'l', "a list"}, {'x', "a fixed list"}, {'m', "a map"}, {'j', "an object"}, {'e', "a set"}, {'g', "a range"}, {'f', "a function"}, {'o', "a thing"}, {'k', "a kind"}, {'n', "nothing"}, {'u', "nothing"}, {'i', "what's gone through"}, {'c', "a letter"}, {'p', "a pointer"}, {'r', "an error"}};
    std::string o;
    for (char c : k.ks) { o += (o.empty() ? "" : " or ") + as.at(c); }
    return o.empty() ? "what isn't known" : o;
  }
  std::string HelpName(const std::string& key) { auto& n = helpname[key]; if (n.empty()) { const std::string h = ways.helpers.at(key), l = h.substr(0, h.find('(')); n = l.substr(l.rfind(' ') + 1); used.insert(n); } return n; }

  /******************** WHAT'S NEVER BELOW 0 ***********************/
  /* Shown, not seen: a name is never below 0 if nothing it's ever set to is, taking that of the others for granted till one
     falls (the greatest set that holds up). By the function it's in and its name */
  using Var = std::pair<uint32_t, std::string>;
  std::map<Var, std::vector<std::pair<uint32_t, uint32_t>>> setto;   //what it's set to, and where; 0: who knows
  std::map<uint32_t, std::set<std::string>> own;                     //names of a function's own
  std::map<std::string, std::pair<uint32_t, Vec>> defs;              //a function's body, its parameters
  std::map<uint32_t, std::vector<uint32_t>> gives;                   //what a function gives back
  std::set<Var> fallen;
  std::map<uint32_t, uint32_t> round;                                //a body => the one it's in
  Var Of(uint32_t in, const std::string& n) const { while (in) { if (const auto it = own.find(in); it != own.end() && it->second.contains(n)) { return {in, n}; } const auto r = round.find(in); in = r == round.end() ? 0 : r->second; } return {0, n}; }
  bool Never(uint32_t x, uint32_t in) const {
    if (Num(x)) { return true; }
    if (Name(x)) { const Var v = Of(in, Raw(x)); if (const auto k = seen.find({in, x}); k != seen.end() && k->second.nosign) { return true; } return setto.contains(v) && !fallen.contains(v); }
    if (const auto k = seen.find({in, x}); k != seen.end() && k->second.nosign) { return true; }
    const Vec a = A(x);
    const std::string h = Ways::Key(Head(x));
    auto fam = [&](const char* f) { return SameHead(h, f); };
    if (a.size() == 2 && (fam("sum-of") || fam("product-of") || fam("power-of") || h.ends_with("quotient-of") || h == "quotient-down" || h == "quotient-toward-zero" || fam("bits-in-either") || fam("bits-in-one") || fam("bits-moved-up"))) { return Never(a[0], in) && Never(a[1], in); }
    if (a.size() == 2 && (h == "remainder-down" )) { return Never(a[1], in); }
    if (a.size() == 2 && (h.ends_with("remainder-of") || h == "remainder-toward-zero" || fam("bits-moved-down"))) { return Never(a[0], in); }
    if (a.size() == 2 && fam("bits-in-both")) { return Never(a[0], in) || Never(a[1], in); }
    if (h == "one-or-other") { return Never(a[1], in) && Never(a[2], in); }
    if (h == "in-turn" || h == "converted-to") { return Never(a[1], in); }
    if (h == "value-before" || h == "value-after") { return Never(A(a[0])[Is(a[0], "set-to") ? 0 : 1], in); }
    if (h == "size-of" || h == "size-of-kind" || h == "square-root-of" || h == "number-of-character") { return true; }
    if (h == "member-of") { const std::string d = Undotted(x); return s.name.size() && sn.constants.contains(d) ? sn.constants.at(d)[0] != '-' : Raw(a[1]) == "length" || Raw(a[1]) == "size"; }
    if (h == "call") {
      const std::string f = Undotted(a[0]);
      if (const auto d = defs.find(f); d != defs.end()) { const auto g = gives.find(d->second.first); return g != gives.end() && std::ranges::all_of(g->second, [&](uint32_t y) { return Never(y, d->second.first); }); }
      if (const auto l = sn.functions.find(f); l != sn.functions.end()) {
        if (l->second == "how-many-in" || l->second == "distance-from-zero" || l->second == "code-of-letter" || l->second == "square-root-of") { return true; }
        if (a.size() > 1 && (l->second.starts_with("whole-") || l->second == "most-of" || l->second == "least-of" || l->second == "power-of" || l->second == "rounded" || l->second == "nearest-whole")) { return std::ranges::all_of(a.begin() + 1, a.end(), [&](uint32_t y) { return Never(y, in); }); }
      }
      if (a.size() == 2 && std::ranges::any_of(sn.kinds, [&](const auto& k) { return k.name == f && k.made == "whole-of"; })) { return Never(a[1], in); }
    }
    return false;
  }
  void Gather(uint32_t x, uint32_t in) {
    const Vec a = A(x);
    const std::string h = Ways::Key(Head(x));
    auto set = [&](uint32_t to, uint32_t v) { if (Name(to)) { setto[Of(in, Raw(to))].push_back({v, in}); } else if (Is(to, "fixed-list-of") || Is(to, "list-of")) { for (uint32_t y : A(to)) { if (Name(y)) { setto[Of(in, Raw(y))].push_back({0, in}); } } } };
    if (a.empty()) { return; }
    if (h == "define-function" || h == "define-generator") {
      const Vec ps = A(a[2]);
      for (uint32_t p : ps) { const Vec q = A(p); if (q.empty()) { continue; } if (Name(q[0]) && (!Is(p, "parameter"))) { setto[{a[3], Raw(q[0])}].push_back({0, 0}); } if (Is(p, "parameter") && q.size() > 2) { set(q[0], q[2]); setto[{a[3], Raw(q[0])}].push_back({q[2], in}); } }
      Gather(a[3], a[3]);
      return;
    }
    if (h == "function-of" || h == "own-function-of" || h == "own-generator-of") { for (uint32_t p : A(a[0])) { const Vec q = A(p); if (!q.empty() && Name(q[0])) { setto[{a[1], Raw(q[0])}].push_back({0, 0}); } } Gather(a[1], a[1]); return; }
    if (h == "method-of" || h == "generating-method" || h == "kinds-method" || h == "set-by" || h == "read-by") { const uint32_t b = a.back(); Gather(b, b); return; }
    if (h == "declare" || h == "declare-for-function") { if (a.size() > 2) { set(a[0], a[2]); } else if (!styped) { set(a[0], 0); } }
    if (h == "set-to") { set(a[0], a[1]); }
    if (h == "set-each-to") { for (size_t i = 1; i < a.size(); i++) { set(a[i], a[0]); } }
    if (h == "change-by") { const std::string o = Ways::Key(a[0]); set(a[1], o == "loose-count-up" ? N("1") : MkApp(a[0], {a[1], a[2]})); }
    if (h == "address-of" && Name(a[0])) { set(a[0], 0); }
    if (h == "for-each" || h == "for-each-name" || h == "going-through") {
      const uint32_t to = Is(a[0], "declare") || Is(a[0], "declare-for-function") ? A(a[0])[0] : a[0];
      const Vec r = A(a[1]);
      if (Is(a[1], "call") && !r.empty() && Made(Raw(r[0])) == "range-of") {
        if (r.size() == 2) { set(to, N("0")); }
        else if (r.size() == 3 || Num(r[3])) { set(to, r[1]); }
        else { const Vec q = A(r[2]); const bool lone = Is(r[2], "open-negative-of") && Raw(q[0]) == "1"; set(to, lone || Never(r[2], in) ? r[1] : 0); }
      }
      else { set(to, 0); }
    }
    if (h == "when-caught" || h == "when-kind-caught") { set(a[h == "when-caught" ? 0 : 1], 0); }
    if (h == "give-back") { gives[in].push_back(a.empty() ? 0 : a[0]); }
    if (h == "call") { const auto d = defs.find(Undotted(a[0])); if (d != defs.end()) { for (size_t i = 0; i < d->second.second.size(); i++) { const Vec q = A(d->second.second[i]); if (q.empty()) { continue; } const Var v{d->second.first, Raw(q[0])}; if (i + 1 < a.size() && !Is(a[i + 1], "given-as") && !Is(a[i + 1], "all-of")) { setto[v].push_back({a[i + 1], in}); } else if (q.size() < 3) { setto[v].push_back({0, 0}); } } } }
    else { for (uint32_t y : a) { if (Name(y) && defs.contains(Raw(y)) && h != "define-function") { for (uint32_t p : defs.at(Raw(y)).second) { setto[{defs.at(Raw(y)).first, Raw(A(p)[0])}].push_back({0, 0}); } } } }  //given as a value: called who knows how
    for (uint32_t y : a) { Gather(y, in); }
  }
  std::string Made(const std::string& n) const { for (const auto& k : sn.kinds) { if (k.name == n) { return k.made; } } return ""; }
  //Which names are a function's own, and which function is in which
  void Owning(uint32_t x, uint32_t in, bool top) {
    const Vec a = A(x);
    const std::string h = Ways::Key(Head(x));
    auto mine = [&](uint32_t n) { std::function<void(uint32_t)> f = [&](uint32_t y) { if (Name(y)) { if (!outer[in].contains(Raw(y))) { own[in].insert(Raw(y)); } } else if (Is(y, "fixed-list-of") || Is(y, "list-of") || Is(y, "all-of") || Is(y, "object-of") || Is(y, "or-else")) { for (uint32_t z : A(y)) { f(z); } } else if (Is(y, "named-pair")) { f(A(y)[1]); } }; f(n); };
    if (a.empty()) { return; }
    if (h == "define-function" || h == "define-generator") { mine(a[0]); if (top || !defs.contains(Raw(a[0]))) { defs[Raw(a[0])] = {a[3], A(a[2])}; } round[a[3]] = in; for (uint32_t p : A(a[2])) { if (!A(p).empty() && Name(A(p)[0])) { own[a[3]].insert(Raw(A(p)[0])); } } Told(a[3], a[3]); Owning(a[3], a[3], false); return; }
    if (h == "function-of" || h == "own-function-of" || h == "own-generator-of") { round[a[1]] = in; for (uint32_t p : A(a[0])) { if (!A(p).empty() && Name(A(p)[0])) { own[a[1]].insert(Raw(A(p)[0])); } } Told(a[1], a[1]); Owning(a[1], a[1], false); return; }
    if (h == "method-of" || h == "generating-method" || h == "kinds-method" || h == "set-by" || h == "read-by") { const uint32_t b = a.back(); round[b] = in; for (uint32_t y : a) { if (Is(y, "takes")) { for (uint32_t p : A(y)) { if (!A(p).empty()) { own[b].insert(Raw(A(p)[0])); } } } } Owning(b, b, false); return; }
    if (h == "declare" || h == "declare-for-function" || h == "define-class") { mine(a[0]); }
    if (!s.rules.contains("names are a block's") && !styped) { if (h == "set-to" || h == "for-each" || h == "going-through" || h == "declare") { mine(a[0]); } if (h == "change-by") { mine(a[1]); } if (h == "set-each-to") { for (size_t i = 1; i < a.size(); i++) { mine(a[i]); } } if (h == "when-kind-caught") { mine(a[1]); } }
    if (h == "when-caught") { mine(a[0]); }
    for (uint32_t y : a) { Owning(y, in, top && Is(x, "whole-program")); }
  }
  std::map<uint32_t, std::set<std::string>> outer;  //names a function says aren't its own
  void Told(uint32_t x, uint32_t in) { if (Is(x, "names-of-all") || Is(x, "names-from-round")) { for (uint32_t y : A(x)) { outer[in].insert(Raw(y)); } } if (Is(x, "define-function") || Is(x, "function-of")) { return; } for (uint32_t y : A(x)) { Told(y, in); } }
  void Signs(uint32_t prog) {
    Owning(prog, 0, true);
    Gather(prog, 0);
    for (bool more = true; more;) {
      more = false;
      for (const auto& [v, ys] : setto) {
        if (fallen.contains(v)) { continue; }
        if (std::ranges::any_of(ys, [&](const auto& y) { return !y.first || !Never(y.first, y.second); })) { fallen.insert(v); more = true; }
      }
    }
  }

  /******************** VALUES ***********************/
  Vec pre, post;              //statements that have to go before the one being made, and after
  int fixed = 0;              //in what's done over and over, or maybe not at all: nothing can go before it
  std::map<uint32_t, uint32_t> thisis;   //the name a method gives its object (Python's self) => this-thing, or back
  uint32_t selfname = 0;
  uint32_t kept_ = 0;
  Seen WithSign(uint32_t x, Seen k) const { k.never = Never(x, within); return k; }
  bool IsKindName(const std::string& n) const { return !defs.contains(n) && std::ranges::any_of(sn.kinds, [&](const auto& k) { return k.name == n; }); }
  bool Declared(const std::string& n) const { const Var v = Of(within, n); const auto o = own.find(v.first); return o != own.end() && o->second.contains(n); }
  uint32_t Args_(const Vec& a, size_t from, Vec& out) { for (size_t i = from; i < a.size(); i++) { const uint32_t y = Ex(a[i]); if (!y) { return 0; } out.push_back(y); } return 1; }
  //Where both are told kinds: what the other says just so is left as it is
  std::unordered_map<uint32_t, bool> sayable;
  bool AsItIs(uint32_t x) {
    if (!styped || !ttyped) { return false; }
    if (const auto it = sayable.find(x); it != sayable.end()) { return it->second; }
    const uint32_t h = Head(x);
    const std::string r = Raw(h);
    bool ok = r.empty() ? inner.contains(h) && (h == x || t.said.contains(h) || !s.said.contains(h)) : Num(h) ? t.Canon(r) == r : true;
    if (Memory(x) && !t.rules.contains("a pointer to anything is any pointer")) { ok = false; }
    const Vec a = A(x);
    if (ok && Is(x, "call") && Name(a[0]) && s.given.contains(Raw(a[0]))) { ok = t.given.contains(Raw(a[0])); if (ok) { needs.insert(t.HeaderOf(Raw(a[0]))); } }
    for (uint32_t y : a) { ok = AsItIs(y) && ok; }
    if (ok && headers.contains(Ways::Key(h))) { needs.insert(headers.at(Ways::Key(h))); }
    return sayable[x] = ok;
  }
  bool Memory(uint32_t x) const { return Is(x, "memory-asked-for") || Is(x, "memory-resized") || (Is(x, "call") && styped && Raw(A(x)[0]) == "calloc"); }
  uint32_t Pointing(uint32_t x, uint32_t ty) {  //memory, told what it's to hold where that has to be
    Vec b;
    if (!Args_(A(x), Is(x, "call"), b)) { return 0; }
    if (Is(x, "call")) { b.insert(b.begin(), A(x)[0]); needs.insert(t.HeaderOf(Raw(b[0]))); }
    const uint32_t y = Is(x, "call") ? MkApp(Head(x), b) : Say(Ways::Key(Head(x)), b, {});
    return y && ty ? App("converted-to", {ty, y}) : 0;
  }
  uint32_t Ex(uint32_t x) {
    if (!x || !err.empty()) { return 0; }
    if (AsItIs(x)) { Seen k = WithSign(x, KindAt(x)); if (!k.ks.empty()) { kin[x] = k; } return x; }
    const Seen k = WithSign(x, KindAt(x));
    const uint32_t y = Ex1(x, k);
    if (y && Is(x, "generator-through") && !Is(y, "generator-through")) { Seen z = Kin(y); if (z.ks.empty() || z.ks == "i") { z.ks = "l"; } return kin[y] = z, y; }  //a list, where there's no such thing
    if (y && !k.of && (Is(x, "list-through") || Is(x, "generator-through") || Is(x, "set-through")) && kin.contains(A(y).empty() ? 0 : A(y)[0])) { Seen z = k; if (z.ks.empty()) { z.Add('i'); } z.of = std::make_shared<Seen>(Kin(A(y)[0])); return kin[y] = z, y; }
    if (y && !k.ks.empty()) { Seen z = k; if (const auto it = kin.find(y); it != kin.end() && z.ks != it->second.ks && it->second.Only("s")) { z = it->second; } z.never = k.never; kin[y] = z; }
    return y;
  }
  static bool Unsigned(const Seen& k) { return k.nosign && k.bits && k.Only("wc"); }
  uint32_t Rounded(uint32_t y, const Seen& k, bool sizes) {  //kept as its kind holds it, where the other's numbers have no sizes or others
    if (!y || ttyped) { return y; }
    if (Unsigned(k)) { return Say("goes-round-" + std::to_string(k.bits), {y}, k); }
    if (sizes && k.bits && k.bits < 32 && k.Only("wc")) { return Say("back-to-" + std::to_string(k.bits), {y}, k); }
    if (careful && k.bits && k.Only("w")) { return Say("back-to-" + std::to_string(k.bits), {y}, k); }
    return y;
  }
  bool careful = false;       //sums that go past the end of a kind with a sign are brought back too
  uint32_t Ex1(uint32_t x, const Seen& k) {
    const Vec a = A(x);
    if (Num(x)) { return NumT(Raw(x), k.Only("d") && !Unsigned(k)); }
    if (Text(x)) { if (!x) { return 0; } return x; }
    if (Name(x)) {
      if (x == selfname && selfname) { return C("this-thing"); }
      const std::string n = Raw(x);
      if (!Declared(n)) {
        if (n == "undefined") { return C("nowhere"); }
        if (const auto c = sn.constants.find(n); c != sn.constants.end()) { return Constant(c->second); }
        if (IsKindName(n)) { return KindT(n); }
        if (sn.functions.contains(n)) { return FunctionT(sn.functions.at(n)); }
      }
      return x;
    }
    if (Is(x, "this-thing")) { return selfname ? selfname : x; }
    if (a.empty() && terms.Get(x).k == TK::Sym) { return Value(x) ? x : Say(Ways::Key(x), {}, k); }
    const std::string h = Ways::Key(Head(x));
    //what's called by a name of the language's own is the doing it is
    if (h == "member-of") {
      if (const std::string d = Undotted(x); !d.empty() && !Declared(d.substr(0, d.find('.')))) {
        if (const auto c = sn.constants.find(d); c != sn.constants.end()) { return Constant(c->second); }
        if (const auto f = sn.functions.find(d); f != sn.functions.end()) { return FunctionT(f->second); }
      }
      return Member(x, a, k);
    }
    if (h == "call" || h == "make-new") { return CallT(x, a, k, h == "make-new"); }
    if (h == "number-of-character") {
      if (ttyped && !t.said.contains(C(h))) { return a[0]; }  //'x' is itself a number there, of a letter's size
      if (ttyped) { return Say(h, {a[0]}, k); }
      CodeLang c; std::string o; const std::string r = Raw(a[0]);
      if (!c.Holds(r.substr(1, r.size() - 2), o)) { return 0; }
      if (o.size() == 1 && (ttyped || o[0] < 32 || (unsigned char)o[0] > 126)) { return NumT(std::to_string((unsigned char)o[0])); }
      return Say("code-of-letter", {TextT(o)}, k);
    }
    if (h == "converted-to") { return Into(a[1], KindOfType(a[0])); }
    if (h == "value-at" && !ttyped) { const Seen p = KindAt(a[0]); if (p.Only("s")) { return Say("code-at-or-0", {Ex(a[0]), NumT("0")}, k); } if (k.Only("o")) { return Ex(a[0]); } if (p.Only("pl")) { return Say("element-of", {Ex(a[0]), NumT("0")}, k); } return No("a pointer to " + KindSaid(k) + " has nothing like it in " + t.name); }
    if (h == "address-of" && !ttyped) { return k.Only("p") && k.of && k.of->Only("o") ? Ex(a[0]) : No("where something is kept can't be told in " + t.name); }
    if (h == "element-of" && !Is(a[1], "slice-of")) {
      const Seen b = KindAt(a[0]);
      if (styped && !ttyped && b.Only("s")) { return Say("code-at-or-0", {Ex(a[0]), Ex(a[1])}, k); }
      if (!styped && ttyped && b.Only("s")) { return No("a letter of a text isn't a text in " + t.name); }
      if (b.Only("j")) { return Say("element-of", {Ex(a[0]), Ex(a[1])}, k); }
    }
    if (h == "element-of" && Is(a[1], "slice-of")) { const uint32_t v = Ex(a[0]); Vec b; for (uint32_t y : A(a[1])) { b.push_back(Ex(y)); } if (std::ranges::find(b, 0u) != b.end()) { return 0; } return Say(h, {v, MkApp(Head(a[1]), b)}, k); }
    if ((h == "kinded-sum-of" || h == "kinded-difference-of" || h == "wrapping-sum-of" || h == "wrapping-difference-of") && !ttyped && !KindAt(a[0]).Only("wdct")) { return No("moving a pointer has nothing like it in " + t.name); }
    if (h == "value-after" || h == "value-before") { return Changed(x, a[0], h == "value-before", k); }
    if (h == "both-true" || h == "either-true") {
      const bool q = k.Only("tw") || KindAt(a[0]).Only("t");
      const uint32_t l = q ? So(a[0]) : Ex(a[0]);
      fixed++;
      const uint32_t r = q && KindAt(a[1]).ks != "s" ? So(a[1]) : Ex(a[1]);
      fixed--;
      if (!l || !r) { return 0; }
      if (ttyped && !k.Only("t") && !styped) { return Say("one-or-other", h == "both-true" ? Vec{l, r, l} : Vec{l, l, r}, k); }
      return Say(h, {l, r}, k);
    }
    if (h == "not-true") { return Say(h, {So(a[0])}, k); }
    if (h == "one-or-other") {
      const uint32_t q = So(a[0]);
      if (!q) { return 0; }
      if (!t.said.contains(C(h)) && !fixed) {  //said as a choice of what to do
        const uint32_t n = N(Fresh("chosen")), ty = KindTerm(k);
        auto set = [&](uint32_t v) -> uint32_t { Vec pre0, o; std::swap(pre, pre0); const uint32_t y = Into(v, k); if (y) { o = pre; o.push_back(App("set-to", {n, y})); } std::swap(pre, pre0); return y ? App("block-of", o) : 0; };
        const uint32_t l = set(a[1]), r = set(a[2]);
        if (!ty || !l || !r) { return 0; }
        pre.push_back(App("declare", {n, ty}));
        pre.push_back(App("if-then", {q, l, r}));
        kin[n] = k;
        return n;
      }
      fixed++;
      uint32_t l = Into(a[1], k), r = Into(a[2], k);
      fixed--;
      if (!l || !r) { return 0; }
      return Say(h, {q, l, r}, k);
    }
    if (h == "compared-in-turn") {
      uint32_t l = Ex(a[0]), all = 0;
      for (size_t i = 1; i < a.size(); i++) {
        const uint32_t r = Ex(A(a[i])[0]);
        if (!l || !r) { return 0; }
        if (i + 1 < a.size() && !Simple(r)) { return No("what's compared twice would be worked out twice"); }
        const uint32_t c = Say(Ways::Key(Head(a[i])), {l, r}, k);
        if (!c) { return 0; }
        all = all ? App("both-true", {all, c}) : c;
        l = r;
      }
      return all;
    }
    if (h == "function-of" || h == "own-function-of") { return Lambda(x, a, k); }
    if (h == "list-through" || h == "set-through" || h == "map-through" || h == "generator-through") {
      const size_t n = h == "map-through" ? 2 : 1;
      Vec g, b;
      fixed++;
      for (size_t i = n; i < a.size(); i++) {
        const Vec c = A(a[i]);
        if (Is(a[i], "where-so")) { g.push_back(App("where-so", {So(c[0])})); }
        else { g.push_back(App("going-through", {Pattern(c[0]), Ex(c[1])})); }
        if (A(g.back()).empty() || !A(g.back())[0] || (A(g.back()).size() > 1 && !A(g.back())[1])) { fixed--; return 0; }
      }
      for (size_t i = 0; i < n; i++) { b.push_back(Ex(a[i])); }
      fixed--;
      b.insert(b.end(), g.begin(), g.end());
      return Say(h, b, k);
    }
    if (h == "woven-text" || h == "texts-together" || h == "joined-texts") { return Woven(x); }
    if (h == "by-form") { return Woven(x); }
    if (h == "text-made-of") { return Say("text-of", {Ex(a[0])}, k); }
    if (SameHead(h, "sum-of") && a.size() == 2 && !styped && !ttyped) {
      const Seen l = KindAt(a[0]), r = KindAt(a[1]);
      if (l.Only("s") != r.Only("s") && (l.Only("s") || r.Only("s"))) { return Woven(x); }
    }
    if (h == "list-of" || h == "fixed-list-of" || h == "set-of" || h == "map-of") {
      Vec b;
      for (uint32_t y : a) {
        if (Is(y, "all-of") || Is(y, "all-named-of")) { b.push_back(App("all-of", {Ex(A(y)[0])})); }
        else if (Is(y, "pair-of")) { const Vec p = A(y); const uint32_t q = Ex(p[0]), v = Ex(p[1]); b.push_back(q && v ? t.said.contains(C("map-of")) ? App("pair-of", {q, v}) : App("list-of", {q, v}) : 0); }
        else { b.push_back(Ex(y)); }
        if (!b.back() || (!A(b.back()).empty() && !A(b.back())[0])) { return 0; }
      }
      return Say(h, b, k);
    }
    if (h == "object-of") {
      Vec b;
      for (uint32_t y : a) {
        const Vec p = A(y);
        if (Is(y, "all-of")) { b.push_back(App("all-of", {Ex(p[0])})); }
        else if (Is(y, "named-pair")) { const uint32_t v = Ex(p[1]); if (!v) { return 0; } b.push_back(t.said.contains(C("named-pair")) ? App("named-pair", {p[0], v}) : App("pair-of", {TextT(Raw(p[0])), v})); }
        else if (Is(y, "pair-of")) { const uint32_t q = Ex(p[0]), v = Ex(p[1]); if (!q || !v) { return 0; } b.push_back(App("pair-of", {q, v})); }
        else { return No("an object with methods of its own has nothing like it in " + t.name); }
      }
      return t.said.contains(C("object-of")) ? App("object-of", b) : Say("map-of", b, k);
    }
    if (h == "give-out") { return a.empty() ? x : Say(h, {Ex(a[0])}, k); }
    if (h == "size-of-kind" && ttyped) { const uint32_t ty = Retyped(a[0]); return ty ? Say(h, {ty}, k) : 0; }
    if ((h == "size-of" || h == "size-of-kind") && !ttyped) { const int64_t n = Size(h == "size-of" ? KindAt(a[0]) : KindOfType2(a[0])); return n > 0 ? NumT(std::to_string(n)) : No("how much memory something takes isn't told in " + t.name); }
    if (h == "size-of" || h == "size-of-kind" || h == "memory-asked-for" || h == "memory-resized") { if (!ttyped) { return No("memory isn't asked for in " + t.name); } }
    if (h == "all-of") { const uint32_t v = Ex(a[0]); return v ? App("all-of", {v}) : 0; }
    //all else: its parts, then itself
    Vec b;
    if (!Args_(a, 0, b)) { return 0; }
    uint32_t y = Say(h, b, k);
    if (y && styped && !ttyped && a.size() <= 2 && k.Only("wc") && (SameHead(h, "sum-of") || SameHead(h, "difference-of") || SameHead(h, "product-of") || SameHead(h, "negative-of") || SameHead(h, "bits-moved-up") || SameHead(h, "bits-flipped") || (Unsigned(k) && tn.decimals && (SameHead(h, "bits-in-either") || SameHead(h, "bits-in-one") || SameHead(h, "bits-in-both"))))) { y = Rounded(y, k, false); }
    return y;
  }
  static int64_t Size(const Seen& k) { return k.Only("t") ? 1 : k.Only("sp") ? 8 : k.Only("d") ? (k.bits ? k.bits / 8 : 8) : k.bits ? k.bits / 8 : k.Only("l") && k.of && k.count > 0 ? k.count * Size(*k.of) : 0; }
  uint32_t Constant(const std::string& v) {
    for (const auto& [n, c] : tn.constants) { if (c == v && c != "undefined") { return Dotted(n); } }
    if (v == "undefined") { return C("nowhere"); }
    if (v == "inf" || v == "nan" || v == "-inf") { return No("there's no name for " + v + " in " + t.name); }
    return v[0] == '"' ? N(v) : v[0] == '-' ? Say("negative-of", {NumT(v.substr(1), v.find('.') != std::string::npos)}, {}) : NumT(v, v.find('.') != std::string::npos);
  }
  uint32_t KindT(const std::string& n) {  //one of the language's own kinds, as the other calls it
    const dyn::Names::Kind *is = nullptr, *any = nullptr;
    for (const auto& k : sn.kinds) { if (k.name == n) { is = &k; } }
    if (const auto e = ways.errors.find(n); e != ways.errors.end()) { for (const auto& k : tn.kinds) { if (k.name == e->second) { return N(k.name); } } }
    for (const auto& k : tn.kinds) { if (is && k.name == n && k.holds == is->holds) { return N(n); } if (is && !is->holds.empty() && !any && k.holds == is->holds && k.holds != "error") { any = &k; } }
    return any ? N(any->name) : No(t.name + " has no kind like " + n);
  }
  uint32_t FunctionT(const std::string& does) {  //given as a value
    for (const auto& [n, d] : tn.functions) { if (d == does) { return Dotted(n); } }
    for (const auto& k : tn.kinds) { if (k.made == does) { return N(k.name); } }
    return No(t.name + " has no function that is " + does);
  }
  uint32_t So(uint32_t x) {  //as a question
    const Seen k = KindAt(x);
    const uint32_t y = Ex(x);
    if (!y || ttyped || s.rules.contains("what's empty isn't so") == t.rules.contains("what's empty isn't so") || !k.Only("lxmeg")) { return y; }
    return Say("is-so", {y}, {});
  }
  uint32_t Member(uint32_t x, const Vec& a, const Seen& k) {
    const Seen o = KindAt(a[0]);
    const std::string n = Raw(a[1]);
    if (const uint32_t y = Nested("member-of", a, k)) { return y; }
    if (styped && Is(a[0], "value-at") && !ttyped) { const uint32_t p = Ex(A(a[0])[0]); return p ? App("member-of", {p, a[1]}) : 0; }
    const uint32_t v = Ex(a[0]);
    if (!v) { return 0; }
    if (!styped) {
      for (const std::string& w : {LibKind(o), std::string("any")}) { if (const auto p = sn.properties.find(w); p != sn.properties.end() && p->second.contains(n)) { if (ttyped && p->second.at(n) == "how-many-in") { if (const uint32_t c = CountT(a[0])) { return c; } } return Say(p->second.at(n), {v}, k); } }
      if (o.Only("j")) { return t.said.contains(C("object-of")) ? App("member-of", {v, a[1]}) : Say("element-of", {v, TextT(n)}, k); }
      if (o.Only("r")) { return Say("member-of", {v, a[1]}, k); }
      if (!o.Only("ork") && !o.ks.empty()) { return No("what " + n + " is of " + KindSaid(o) + " isn't known"); }
      return App("member-of", {v, N(RoleT(n))});
    }
    return App("member-of", {v, a[1]});
  }
  std::string RoleT(const std::string& n) const {  //toString => __str__
    if (n == "message") { return n; }
    for (const auto& [r, m] : sn.roles) {
      if (m != n) { continue; }
      if (const auto it = tn.roles.find(r); it != tn.roles.end()) { return it->second; }
      std::string c;
      for (size_t i = 0; i < r.size(); i++) { if (r[i] == ' ') { continue; } c += i && r[i - 1] == ' ' ? char(std::toupper(r[i])) : r[i]; }
      return c;
    }
    return n;
  }
  uint32_t CallT(uint32_t x, const Vec& a, const Seen& k, bool made) {
    Vec b;
    const std::string f = Undotted(a[0]);
    const bool own_ = !f.empty() && Declared(f.substr(0, f.find('.')));
    if (made && Name(a[0]) && f == "Array" && !own_) {}
    if (!own_ && !f.empty()) {
      if (const auto l = sn.functions.find(f); l != sn.functions.end()) {
        if (l->second == "show-line" || l->second == "show-text") { return No("what's printed is only told as a step"); }
        return Doing(l->second, a, k);
      }
      for (const auto& w : sn.kinds) {
        if (w.name != f) { continue; }
        if (w.made.empty()) { for (size_t i = 1; i < a.size(); i++) { b.push_back(Ex(a[i])); } const uint32_t n = KindT(f); if (!n || std::ranges::find(b, 0u) != b.end()) { return 0; } b.insert(b.begin(), n); return App(t.said.contains(C("make-new")) ? "make-new" : "call", b); }
        return Doing(w.made, a, k);
      }
    }
    if (Is(a[0], "member-of")) {
      const Vec m = A(a[0]);
      const std::string n = Raw(m[1]);
      const Seen o = KindAt(m[0]);
      if (!styped && !o.Only("o")) {
        for (std::string w : {LibKind(o), std::string("any")}) {
          const auto p = sn.methods.find(w);
          if (p == sn.methods.end() || !p->second.contains(n)) { continue; }
          const std::string& does = p->second.at(n);
          b.push_back(Ex(m[0]));
          for (size_t i = 1; i < a.size(); i++) { b.push_back(Given(a[i])); }
          if (does == "with-digits" || does == "form-filled") { return Woven(x); }
          return Say(does, b, k);
        }
      }
      if (!styped && o.Only("o") && n == sn.roles.at("text") && !t.rules.contains("what isn't there is undefined")) { return Say("text-of", {Ex(m[0])}, k); }
      if (!styped && !o.Only("orkf") && !Is(m[0], "this-thing") && m[0] != selfname) { return No("what " + n + " does to " + KindSaid(o) + " isn't known"); }
    }
    if (Name(a[0]) && !own_ && !defs.contains(f)) {
      if (t.given.contains(f)) { b = {a[0]}; if (!Args_(a, 1, b)) { return 0; } needs.insert(t.HeaderOf(f)); return MkApp(C("call"), b); }
      return No("there's no " + f + " in " + t.name);
    }
    //one of the program's own
    const uint32_t g = Ex(a[0]);
    if (!g) { return 0; }
    b.push_back(g);
    const auto d = defs.find(f);
    Vec ps = d == defs.end() ? Vec() : d->second.second;
    std::erase_if(ps, [](uint32_t p) { return A(p).empty(); });
    Vec given(a.begin() + 1, a.end());
    if (std::ranges::any_of(given, [](uint32_t y) { return Is(y, "given-as"); }) && !t.said.contains(C("given-as"))) {  //by its name: in its place
      if (ps.empty()) { return No("what's given by name can't be put in its place"); }
      Vec put;
      std::map<std::string, uint32_t> by;
      for (uint32_t y : given) { if (Is(y, "given-as")) { by[Raw(A(y)[0])] = A(y)[1]; } else { put.push_back(y); } }
      for (size_t i = put.size(); i < ps.size() && !by.empty(); i++) { const Vec q = A(ps[i]); const auto it = by.find(Raw(q[0])); if (it != by.end()) { put.push_back(it->second); by.erase(it); } else if (q.size() > 2) { put.push_back(q[2]); } else { return No("something isn't given"); } }
      if (!by.empty()) { return No("what's given by name can't be put in its place"); }
      given = put;
    }
    if (ttyped && !styped) { for (size_t i = given.size(); i < ps.size(); i++) { const Vec q = A(ps[i]); if (q.size() < 3) { return No(f + " isn't given all it takes"); } given.push_back(q[2]); } }
    for (size_t i = 0; i < given.size(); i++) {
      uint32_t y = Is(given[i], "all-of") || Is(given[i], "given-as") ? Given(given[i]) : i < ps.size() && !A(ps[i]).empty() && styped ? Into(given[i], KindOfName(d->second.first, A(ps[i])[0])) : Ex(given[i]);
      if (!y) { return 0; }
      b.push_back(y);
      if (ttyped && !styped && KindAt(given[i]).Only("lx")) { const uint32_t c = CountT(given[i]); if (!c) { return No("how long the list it's given is isn't known"); } b.push_back(c); }
    }
    return MkApp(C(t.said.contains(C("make-new")) && k.Only("or") && Name(a[0]) && classes.contains(f) ? "make-new" : "call"), b);
  }
  uint32_t Given(uint32_t y) { if (Is(y, "given-as")) { const uint32_t v = Ex(A(y)[1]); return v ? App("given-as", {A(y)[0], v}) : 0; } return Ex(y); }
  std::string DoingOf(uint32_t x) const {  //what it does, whether a call or said by a mark of its own
    if (!Is(x, "call") || styped) { return Ways::Key(Head(x)); }
    const std::string f = Undotted(A(x)[0]);
    if (!f.empty() && !Declared(f.substr(0, f.find('.')))) { if (const auto l = sn.functions.find(f); l != sn.functions.end()) { return l->second; } if (const std::string m = Made(f); !m.empty()) { return m; } }
    return "";
  }
  //By a first way that looks inside: floor(a / b), type(x).__name__
  uint32_t Nested(const std::string& does, const Vec& a, const Seen& k) {
    const auto it = ways.of.find(does);
    if (it == ways.of.end() || a.empty() || terms.Get(a[0]).k != TK::App) { return 0; }
    for (const auto& w : it->second) {
      if (!w.first || w.from.a.size() != a.size() || w.from.a[0].k != Ways::Pat::APP || !SameHead(DoingOf(a[0]), w.from.a[0].s)) { continue; }
      Vec c;
      if (!Args_(A(a[0]), Is(a[0], "call"), c)) { return 0; }
      Bound bound;
      if (!MatchAll(w.from.a[0].a, c, bound)) { continue; }
      bool same = true;
      for (size_t i = 1; i < a.size() && same; i++) { same = Match(w.from.a[i], a[i], bound); }
      if (!same || !Holds(w, bound, k)) { continue; }
      std::map<std::string, uint32_t> fresh;
      if (const uint32_t y = Build(w.to, bound, fresh, &k)) { why.clear(); return y; }
    }
    return 0;
  }
  uint32_t Doing(const std::string& does, const Vec& a, const Seen& k) {
    Vec b;
    if (does == "data-as-text" && a.size() > 2) { return No("data laid out as it's told isn't said yet"); }
    if (ttyped && does == "how-many-in" && a.size() == 2) { const Seen l = KindAt(a[1]); if (l.Only("lx")) { const uint32_t c = CountT(a[1]); if (c) { return c; } } if (l.Only("s") && t.given.contains("strlen")) { needs.insert(t.HeaderOf("strlen")); return App("converted-to", {C(wide ? "signed-64" : "signed-32"), App("call", {N("strlen"), Ex(a[1])})}); } }
    if (a.size() == 2 && ways.of.contains(does)) {  //floor(a / b): what's in it goes with it
      if (const uint32_t y = Nested(does, {a[1]}, k)) { return y; }
      if (does == "list-from" && Is(a[1], "call") && Undotted(A(a[1])[0]) != "" && DoingOf(a[1]) == "range-of" && !std::ranges::any_of(tn.kinds, [](const auto& z) { return z.made == "range-of"; })) {
        Vec c;
        if (!Args_(A(a[1]), 1, c)) { return 0; }
        return Say("as-list", {App("range-of", c)}, k);
      }
    }
    for (size_t i = 1; i < a.size(); i++) { const uint32_t y = Given(a[i]); if (!y) { return 0; } b.push_back(y); }
    if (does == "text-of" && a.size() == 2 && !ttyped) { const uint32_t v = Shown(a[1], false); return Kin(v).Only("s") && v != b[0] ? v : Say(does, {v}, k); }
    if (does == "rounded" && b.size() == 1 && KindAt(a[1]).Only("w")) { return b[0]; }
    return Say(does, b, k);
  }
  Seen KindOfName(uint32_t in, uint32_t n) const { const auto it = seen.find({in, n}); return it == seen.end() ? Seen() : it->second; }
  Seen KindOfType(uint32_t ty) const {  //signed-32: a whole number of 32 bits
    Seen k;
    const std::string h = Ways::Key(Head(ty));
    const Vec a = A(ty);
    if (h == "constant") { return KindOfType(a[0]); }
    if (h.starts_with("signed-") || h.starts_with("unsigned-")) { k.bits = std::atoi(h.substr(h.rfind('-') + 1).c_str()); k.nosign = h[0] == 'u'; k.Add(k.bits == 8 ? 'c' : 'w'); }
    else if (h.starts_with("decimal")) { k.Add('d'); }
    else if (h == "yes-or-no") { k.Add('t'); }
    else if (h == "pointer-to") { const Seen in = KindOfType(a[0]); if (in.Only("c")) { k.Add('s'); } else { k.Add('p'); k.of = std::make_shared<Seen>(in); k.name = in.name; } }
    else if (h == "array-of") { k.Add('l'); k.of = std::make_shared<Seen>(KindOfType(a[0])); }
    else if (h == "no-value") { k.Add('u'); }
    else if (h == "define-struct") { k.Add('o'); k.name = Raw(a[0]); }
    else if (Name(ty)) { const auto it = typed.find(Raw(ty)); if (it != typed.end()) { return KindOfType(it->second); } k.Add(structs.contains(Raw(ty)) ? 'o' : 'w'); k.name = Raw(ty); }
    else { k.Add('w'); }
    return k;
  }
  std::map<std::string, uint32_t> typed;     //a name for a kind => the kind
  std::map<std::string, Vec> structs;        //a struct => its members
  std::set<std::string> classes;
  //A value where one of a kind goes: made whole, cut to its size, memory as what's to be kept in it
  uint32_t Into(uint32_t x, const Seen& to) {
    const Seen k = KindAt(x);
    if (styped && ttyped && Memory(x) && !t.rules.contains("a pointer to anything is any pointer") && to.Only("ps")) { return Pointing(x, Pointed(to)); }
    if (!styped || ttyped) { return Ex(x); }
    uint32_t y = x;
    while (Is(y, "converted-to") && KindOfType(A(y)[0]).Only("pn")) { y = A(y)[1]; }
    if (Is(y, "memory-asked-for")) {
      if (to.Only("p") && to.of && to.of->Only("o")) { return New(to.of->name); }
      if (to.Only("p") && to.of && to.of->Only("wdt")) {  //n * sizeof(int): n of them
        const uint32_t n = A(y)[0];
        if (SameHead(Ways::Key(Head(n)), "product-of")) { const Vec m = A(n); for (int i = 0; i < 2; i++) { if (Is(m[i], "size-of") || Is(m[i], "size-of-kind")) { return Say("filled-list", {to.of->Only("d") ? NumT("0", true) : NumT("0"), Ex(m[1 - i])}, to); } } }
      }
      return No("memory isn't asked for in " + t.name);
    }
    if (to.Only("p") && Num(y) && Raw(y) == "0") { return C("nowhere"); }
    const uint32_t v = Ex(x);
    if (!v || to.ks.empty()) { return v; }
    if (to.Only("t") && k.Only("wdc")) { return Say("unequal-to", {v, NumT("0")}, to); }
    if (to.Only("wc") && k.Only("d")) { return Rounded(Say("converted-to-whole", {v}, to), to, true); }
    if (to.Only("wc") && k.Only("wc") && to.bits && k.bits && !Num(x) && !Is(x, "number-of-character") && (to.bits < k.bits || (Unsigned(to) && !Unsigned(k) && !Never(x, within)) || (to.bits == k.bits && Unsigned(k) && !Unsigned(to)))) { return Rounded(v, to, true); }
    if (to.Only("d") && Num(x)) { return NumT(Raw(x), true); }
    return v;
  }
  uint32_t Pointed(const Seen& to) { const uint32_t in = to.Only("s") ? C("signed-8") : !to.of ? 0 : to.of->Only("o") ? N(to.of->name) : to.of->Only("w") && to.of->bits ? C((to.of->nosign ? "unsigned-" : "signed-") + std::to_string(to.of->bits)) : to.of->Only("d") ? C("decimal-64") : 0; return in ? App("pointer-to", {in}) : No("what it points to isn't known"); }
  uint32_t New(const std::string& n) {
    if (!structs.contains(n)) { return No("what's in a " + n + " isn't known"); }
    return App(t.said.contains(C("make-new")) ? "make-new" : "call", {N(n)});
  }
  uint32_t Zero(const Seen& k) {  //what one starts as where nothing's said
    if (k.Only("o")) { return New(k.name); }
    if (k.Only("l")) { return Filled(k); }
    return k.Only("t") ? C("never-true") : k.Only("d") ? NumT("0", true) : k.Only("wc") ? NumT("0") : C("nowhere");
  }
  uint32_t Filled(const Seen& k) {
    if (!k.of || k.count < 0) { return No("how long it is isn't known"); }
    const uint32_t z = Zero(*k.of);
    if (!z) { return 0; }
    Seen e = *k.of;
    kin[z] = e;
    return Say("filled-list", {z, NumT(std::to_string(k.count))}, k);
  }
  uint32_t ListT(uint32_t x, const Seen& k) {  //{1, 2} for an array of 5, or a struct
    if (k.Only("o")) { return 0; }
    if (!k.of) { return No("what's in the list isn't known"); }
    Vec b;
    for (uint32_t y : A(x)) { if (Is(y, "member-starts")) { return No("only some of it is told"); } const uint32_t v = Is(y, "list-of") ? k.of->Only("o") ? No("structs in a list told at once aren't said yet") : ListT(y, *k.of) : Into(y, *k.of); if (!v) { return 0; } b.push_back(v); }
    if (k.count > 64 && b.size() < size_t(k.count) && b.size() == 1 && Raw(b[0]) == "0") { return Filled(k); }
    if (k.count > int64_t(b.size()) && b.size() == 1 && Num(b[0]) && std::strtod(Raw(b[0]).c_str(), nullptr) == 0) { return Filled(k); }
    if (k.count > 256 && b.size() < size_t(k.count)) { return No("so long a list with only its start told"); }
    while (int64_t(b.size()) < k.count) { const uint32_t z = Zero(*k.of); if (!z) { return 0; } b.push_back(z); }
    return App("list-of", b);
  }
  uint32_t KindTerm(const Seen& k, bool given = false) {  //what's told of a name's kind
    if (!ttyped) { return C("any-kind"); }
    if (k.Only("w") && k.bits && styped) { return C((k.nosign ? "unsigned-" : "signed-") + std::to_string(k.bits)); }
    if (k.Only("wt") && k.Has('w')) { return C(wide || !t.said.contains(C("decimal-64")) ? "signed-64" : "signed-32"); }
    if (k.Only("t")) { return C(t.said.contains(C("yes-or-no")) ? "yes-or-no" : "signed-64"); }
    if (k.Only("wdt") && k.Has('d')) { return t.said.contains(C("decimal-64")) ? C("decimal-64") : No(t.name + " has no decimals"); }
    if (k.Only("c")) { return C("signed-8"); }
    if (k.Only("s")) { return App("pointer-to", {App("constant", {C("signed-8")})}); }
    if (k.Only("lx") && k.of) { const uint32_t e = KindTerm(*k.of); return !e ? 0 : given ? App("pointer-to", {e}) : App("array-of", {e, NumT(std::to_string(std::max<int64_t>(k.count, 1)))}); }
    if (k.ks.empty()) { return No("what kind of value it is isn't known: nothing ran it"); }
    return No(KindSaid(k) + " can't be kept in " + t.name + " yet");
  }
  uint32_t Pattern(uint32_t x) {  //what's set at once
    if (Is(x, "declare") || Is(x, "declare-for-function")) { return Pattern(A(x)[0]); }
    if (Is(x, "fixed-list-of") || Is(x, "list-of")) { Vec b; for (uint32_t y : A(x)) { const uint32_t v = Pattern(y); if (!v) { return 0; } b.push_back(v); } return App(t.rules.contains("names are a function's") ? "fixed-list-of" : "list-of", b); }
    if (Is(x, "all-of")) { const uint32_t v = Pattern(A(x)[0]); return v ? App("all-of", {v}) : 0; }
    if (Name(x)) { return x; }
    if (Is(x, "object-of") || Is(x, "or-else")) { return No("parts taken by name have nothing like it in " + t.name); }
    return Ex(x);
  }
  //x++ as a value: with what's changed before or after the statement it's in, if it can be; else in it
  uint32_t Changed(uint32_t x, uint32_t c, bool before, const Seen& k) {
    const Vec a = A(c);
    const bool set = Is(c, "set-to");
    const uint32_t to = set ? a[0] : a[1];
    if (t.said.contains(C(before ? "value-before" : "value-after")) && (ttyped || tn.decimals)) {
      const uint32_t y = Change(c);
      return y ? App(before ? "value-before" : "value-after", {y}) : 0;
    }
    if (!fixed) {
      const uint32_t y = Change(c);
      if (!y) { return 0; }
      if (!before) { pre.push_back(y); return Ex(to); }
      if (alone && Name(to) && Count(alone, to) == 1) { post.push_back(y); return Ex(to); }
      const std::string n = Fresh(Name(to) ? Raw(to) + "_was" : "was");
      pre.push_back(App("declare", {N(n), C("any-kind"), Ex(to)}));
      pre.push_back(y);
      kin[N(n)] = k;
      return N(n);
    }
    if (!Name(to) || !t.said.contains(C("value-after"))) { return No("something changed in the middle of a value"); }
    const uint32_t y = Change(c);
    if (!y || !Is(y, "change-by")) { return y ? App("value-after", {y}) : 0; }
    const Vec b = A(y);
    const uint32_t v = App("value-after", {App("set-to", {b[1], MkApp(b[0], {b[1], b[2]})})});
    if (!before) { return v; }
    const bool up = SameHead(Ways::Key(b[0]), "sum-of");
    kin[v] = k;
    return Say(up ? "difference-of" : "sum-of", {v, b[2]}, k);
  }
  uint32_t alone = 0;  //the statement being made, if what it does once is all there is to it
  static int Count(uint32_t x, uint32_t n) { if (x == n) { return 1; } int c = 0; for (uint32_t y : A(x)) { c += Count(y, n); } return c; }
  uint32_t Lambda(uint32_t x, const Vec& a, const Seen& k) {
    if (ttyped) { return No("a function isn't a value in " + t.name); }
    const uint32_t was = within;
    within = a[1];
    Vec pre0, post0;
    std::swap(pre, pre0); std::swap(post, post0);
    Vec ps;
    const bool ok = Params(a[0], ps);
    uint32_t y = 0;
    if (ok && Is(a[1], "give-back") && A(a[1]).size() == 1) {
      fixed++;
      const uint32_t v = Ex(A(a[1])[0]);
      fixed--;
      y = v ? App("function-of", {App("takes", ps), App("give-back", {v})}) : 0;
      within = was;
      std::swap(pre, pre0); std::swap(post, post0);
    }
    else if (ok) {
      const uint32_t b = Body(a[1], ps);
      within = was;
      std::swap(pre, pre0); std::swap(post, post0);
      if (!b) { return 0; }
      if (!t.rules.contains("names are a function's")) { return App("function-of", {App("takes", ps), b}); }
      if (fixed) { return No("a function of more than a value can't be told in the middle of one"); }
      const std::string n = Fresh(kept_ ? Raw(kept_) : "doing");  //told before, by a name
      pre.push_back(App("define-function", {N(n), C("any-kind"), App("takes", ps), b}));
      y = N(n);
    }
    (void)x; (void)k;
    within = was;
    return y;
  }
  bool Params(uint32_t takes, Vec& out) {
    for (uint32_t p : A(takes)) {
      const Vec q = A(p);
      if (Is(p, "parameter")) {
        Vec b{Name(q[0]) ? q[0] : Pattern(q[0]), C("any-kind")};
        if (!b[0]) { return false; }
        if (!Name(q[0]) && t.rules.contains("names are a function's")) { No("a parameter taken apart has nothing like it in " + t.name); return false; }
        if (q.size() > 2) { b.push_back(Ex(q[2])); if (!b.back()) { return false; } }
        out.push_back(App("parameter", b));
      }
      else if (Is(p, "rest-parameter") && t.said.contains(C("rest-parameter"))) { out.push_back(p); }
      else if (Is(p, "named-from-here")) { if (t.said.contains(C("named-from-here"))) { out.push_back(p); } }
      else { No(t.name + " has no way to say " + Ways::Key(Head(p))); return false; }
    }
    return true;
  }

  /******************** PIECES ***********************/
  /* What's printed, or woven into a text, taken apart: texts as they are, and values with how each is to look (C's %5.2f,
     Python's :5.2f, toFixed(2).padStart(5) are one thing), then put together as the other language does */
  struct Look { char fill = ' '; bool left = false, right = false, sign = false, alt = false; int wide = 0, exact = -1; char as = 0; bool Plain() const { return !wide && exact < 0 && !sign && !as && !left && !alt; } };
  struct Bit { std::string s; uint32_t v = 0; Seen k; Look look; };  //v 0: only a text
  using Bits = std::vector<Bit>;
  static void Join(Bits& to, const std::string& s) { if (s.empty()) { return; } if (!to.empty() && !to.back().v) { to.back().s += s; } else { to.push_back({s}); } }
  static void Join(Bits& to, const Bits& b) { for (const Bit& x : b) { if (x.v) { to.push_back(x); } else { Join(to, x.s); } } }
  static bool ReadLook(const std::string& f, Look& l) {  //Python's :>5.2f
    size_t i = 0;
    if (f.size() > 1 && std::strchr("<>^=", f[1])) { l.fill = f[0]; i = 1; }
    if (i < f.size() && std::strchr("<>^=", f[i])) { if (f[i] == '^' || f[i] == '=') { return false; } (f[i] == '<' ? l.left : l.right) = true; i++; }
    if (i < f.size() && f[i] == '+') { l.sign = true; i++; }
    if (i < f.size() && f[i] == '#') { l.alt = true; i++; }
    if (i < f.size() && f[i] == '0') { l.fill = '0'; i++; }
    while (i < f.size() && std::isdigit((unsigned char)f[i])) { l.wide = std::min(l.wide * 10 + f[i++] - '0', 9999); }
    if (i < f.size() && f[i] == ',') { return false; }
    if (i < f.size() && f[i] == '.') { l.exact = 0; for (i++; i < f.size() && std::isdigit((unsigned char)f[i]); i++) { l.exact = std::min(l.exact * 10 + f[i] - '0', 99); } }
    if (i < f.size()) { l.as = f[i++]; }
    return i == f.size() && (!l.as || std::strchr("dfgsxXeEoc", l.as));
  }
  bool Pieces(uint32_t x, Bits& out) {  //a value as it's shown
    const Vec a = A(x);
    const Seen k = KindAt(x);
    if (Text(x)) { Join(out, InText(x)); return true; }
    if (Is(x, "woven-text")) { for (uint32_t y : a) { if (Raw(y).starts_with("\x01") || Is(y, "woven-text")) { if (!Pieces(y, out)) { return false; } continue; } if (Text(y)) { Join(out, InText(y)); continue; } if (!Pieces(y, out)) { return false; } } return true; }
    if (Is(x, "texts-together") || Is(x, "joined-texts")) { for (uint32_t y : a) { if (!Pieces(y, out)) { return false; } } return true; }
    if (Is(x, "text-made-of")) { return Pieces(a[0], out); }
    if (Is(x, "by-form") && a.size() == 2) {
      Bits f, v;
      if (!Pieces(a[1], f) || f.size() > 1 || (f.size() == 1 && f[0].v) || !Pieces(a[0], v) || v.size() != 1) { No("a form worked out as it runs has nothing like it in " + t.name); return false; }
      if (!v[0].v) { v[0] = {"", N(CodeLang::Quote(v[0].s))}; v[0].k.Add('s'); }
      if (!v[0].look.Plain() || !ReadLook(f.empty() ? "" : f[0].s, v[0].look)) { No("a form like " + (f.empty() ? "that" : f[0].s) + " isn't something I can say another way"); return false; }
      if (v[0].look.wide && !v[0].look.left && !v[0].look.right) { (v[0].k.Only("s") ? v[0].look.left : v[0].look.right) = true; }
      out.push_back(v[0]);
      return true;
    }
    if (!styped && a.size() == 2 && SameHead(Ways::Key(Head(x)), "sum-of") && k.Only("s")) { return Pieces(a[0], out) && Pieces(a[1], out); }
    if (Is(x, "call") && !styped) {
      const std::string f = Undotted(a[0]);
      if (a.size() == 2 && !f.empty() && !Declared(f) && Made(f) == "text-of") { return Pieces(a[1], out); }
      if (Is(a[0], "member-of")) {
        const Vec m = A(a[0]);
        const auto p = sn.methods.find(LibKind(KindAt(m[0])));
        std::string does;
        if (p != sn.methods.end() && p->second.contains(Raw(m[1]))) { does = p->second.at(Raw(m[1])); }
        else if (KindAt(m[0]).Only("w") && sn.methods.contains("decimal") && sn.methods.at("decimal").contains(Raw(m[1]))) { does = sn.methods.at("decimal").at(Raw(m[1])); }
        else if (KindAt(m[0]).Only("wd") && Raw(m[1]) == sn.roles.at("text") && a.size() == 1) { return Pieces(m[0], out); }
        if (does == "with-digits" && a.size() == 2 && Num(a[1])) { const uint32_t v = Ex(m[0]); if (!v) { return false; } Bit b{"", v, KindAt(m[0])}; b.look.exact = std::atoi(Raw(a[1]).c_str()); b.look.as = 'f'; b.look.right = true; out.push_back(b); return true; }
        if (does == "text-in-base" && a.size() == 2 && (Raw(a[1]) == "16" || Raw(a[1]) == "8")) { const uint32_t v = Ex(m[0]); if (!v) { return false; } Bit b{"", v, KindAt(m[0])}; b.look.as = Raw(a[1]) == "8" ? 'o' : 'x'; b.look.right = true; out.push_back(b); return true; }
        if ((does == "padded-before" || does == "padded-after") && a.size() >= 2 && Num(a[1]) && (a.size() == 2 || (Text(a[2]) && InText(a[2]).size() == 1))) {
          Bits v;
          if (!Pieces(m[0], v)) { return false; }
          if (v.size() == 1 && v[0].v && !v[0].look.wide) {
            Look& l = v[0].look;
            l.wide = std::atoi(Raw(a[1]).c_str());
            l.left = does == "padded-after";
            l.right = !l.left;
            if (a.size() > 2) { l.fill = InText(a[2])[0]; }
            if (!ttyped || l.fill == ' ' || (l.fill == '0' && l.right && !v[0].k.Only("s"))) { out.push_back(v[0]); return true; }
          }
        }
      }
    }
    if (const Bits b = One(x); !b.empty()) { Join(out, b); return true; }
    return false;
  }
  Bits One(uint32_t x) {
    const uint32_t v = Ex(x);
    if (!v) { return {}; }
    Seen k = KindAt(x);
    if (Text(v)) { return {{InText(v)}}; }
    if (Is(v, "woven-text")) { Bits b; for (uint32_t y : A(v)) { if (Text(y)) { Join(b, InText(y)); } else if (Is(y, "by-form") || !Kin(y).Only("s")) { return {{"", v, Kin(v)}}; } else { b.push_back({"", y, Kin(y)}); } } return b; }
    return {{"", v, k}};
  }
  //One value as the first language would show it, said in the other; code: as in a list
  uint32_t Same(uint32_t v, const Seen& k) {
    if (styped || k.Only("wsc") || k.ks.empty()) { return v; }
    if (!ttyped && s.name == t.name) { return v; }
    if (ttyped && !k.Only("t")) { return v; }
    if (k.Only("or") && !k.Only("o")) { return Say("text-of", {v}, k); }
    if (k.Only("o")) { return v; }
    kin[v] = k;
    return Say("shown", {v}, {});
  }
  uint32_t Shown(uint32_t x, bool) { const uint32_t v = Ex(x); return v ? Same(v, KindAt(x)) : 0; }
  static std::string LookSaid(const Look& l, const Seen& k) {
    std::string o;
    const bool num = !k.Only("s");
    if (l.fill == '0' && !l.left && num) { o += (l.sign ? "+0" : "0"); }
    else { if (l.fill != ' ' && l.wide) { o += l.fill; o += l.left ? "<" : ">"; } else if (l.wide && l.left && num) { o += "<"; } else if (l.wide && l.right && !num) { o += ">"; } if (l.sign) { o += "+"; } }
    if (l.wide) { o += std::to_string(l.wide); }
    if (l.exact >= 0) { o += "." + std::to_string(l.exact); }
    if (l.as && l.as != 's' && l.as != 'c' && !(l.as == 'd' && o.empty())) { o += l.as; }
    return o;
  }
  uint32_t BitT(const Bit& b) {  //a value of it, in a language that weaves
    uint32_t v = b.v;
    Seen k = b.k;
    const Look& l = b.look;
    if (l.as == 'c' || (styped && k.Only("c") && !l.as)) { v = Say("letter-of-code", {v}, {}); k = {}; k.Add('s'); if (!v) { return 0; } kin[v] = k; }
    if (l.Plain() || (l.as == 'd' && !l.wide && !l.sign)) { return styped && k.Only("t") ? Say("shown", {v}, {}) : Same(v, k); }
    if (l.as == 'e' || l.as == 'E' || l.alt) { if (!t.said.contains(C("by-form"))) { return No("a form like that isn't something I can say in " + t.name); } }
    if (t.said.contains(C("by-form"))) {
      if (k.Only("d") && (l.as == 'd' || l.as == 'x')) { v = Say("whole-of", {v}, {}); }
      const std::string f = LookSaid(l, k);
      return !v ? 0 : f.empty() ? Same(v, k) : App("by-form", {v, App("woven-text", {TextT(f)})});
    }
    if (l.sign || l.as == 'g') { return No("a form like that isn't something I can say in " + t.name); }
    uint32_t y = v;
    Seen z; z.Add('s');
    if (l.as == 'f' || l.as == 'F') { if (Num(y)) { y = N(Raw(y)); } y = Say("with-digits", {y, NumT(std::to_string(l.exact < 0 ? 6 : l.exact))}, z); }
    else if (l.as == 'x' || l.as == 'o') { y = Say("text-in-base", {y, NumT(l.as == 'x' ? "16" : "8")}, z); }
    else if (l.as == 'X') { y = Say("in-capitals", {Say("text-in-base", {y, NumT("16")}, z)}, z); }
    else if (l.exact >= 0 && k.Only("s")) { y = Say("part-from-to", {y, NumT("0"), NumT(std::to_string(l.exact))}, z); }
    else if (!k.Only("s")) { y = Say("text-of", {y}, z); }
    if (!y || !l.wide) { return y; }
    kin[y] = z;
    const Vec g = l.fill == ' ' ? Vec{y, NumT(std::to_string(l.wide))} : Vec{y, NumT(std::to_string(l.wide)), TextT(std::string(1, l.fill))};
    return Say(l.left ? "padded-after" : "padded-before", g, z);
  }
  uint32_t WovenOf(const Bits& bs) {
    if (bs.empty()) { return TextT(""); }
    if (bs.size() == 1 && !bs[0].v) { return TextT(bs[0].s); }
    Vec b;
    for (const Bit& x : bs) { const uint32_t v = x.v ? BitT(x) : TextT(x.s); if (!v) { return 0; } if (Is(v, "woven-text")) { for (uint32_t y : A(v)) { b.push_back(y); } } else { b.push_back(v); } }
    Vec c;
    for (uint32_t v : b) { if (Text(v) && !c.empty() && Text(c.back())) { c.back() = TextT(InText(c.back()) + InText(v)); } else { c.push_back(v); } }
    if (c.size() == 1) { if (Kin(c[0]).Only("s")) { return c[0]; } if (!Is(c[0], "by-form")) { return Say("text-of", {c[0]}, {}); } }
    const uint32_t w = App("woven-text", c);
    kin[w].ks = "s";
    return w;
  }
  uint32_t Woven(uint32_t x) {
    if (ttyped) { return No("a text made as it runs has nothing like it in " + t.name); }
    Bits b;
    return Pieces(x, b) ? WovenOf(b) : 0;
  }
  //printf's: %5.2f and what goes in it
  bool FormPieces(const Vec& a, Bits& out) {
    const std::string f = InText(a[0]);
    size_t n = 1;
    for (size_t i = 0; i < f.size(); i++) {
      if (f[i] != '%') { Join(out, std::string(1, f[i])); continue; }
      if (++i < f.size() && f[i] == '%') { Join(out, "%"); continue; }
      Bit b;
      for (; i < f.size() && std::strchr("-+ 0#", f[i]); i++) { if (f[i] == '-') { b.look.left = true; } if (f[i] == '+') { b.look.sign = true; } if (f[i] == '0') { b.look.fill = '0'; } if (f[i] == '#') { b.look.alt = true; } }
      auto number = [&](int& to) { if (i < f.size() && f[i] == '*') { const uint32_t v = n < a.size() ? a[n++] : 0; if (!v || !Num(v)) { No("a width told as it runs isn't something I can say another way"); return false; } to = std::atoi(Raw(v).c_str()); i++; return true; } to = 0; while (i < f.size() && std::isdigit((unsigned char)f[i])) { to = std::min(to * 10 + f[i++] - '0', 9999); } return true; };
      if (!number(b.look.wide)) { return false; }
      if (i < f.size() && f[i] == '.') { i++; if (!number(b.look.exact)) { return false; } }
      while (i < f.size() && std::strchr("hlzjt", f[i])) { i++; }
      if (i >= f.size() || n >= a.size()) { No("what's printed doesn't fit its form"); return false; }
      const char c = f[i];
      if (b.look.wide && !b.look.left) { b.look.right = true; }
      if (b.look.left) { b.look.fill = ' '; }
      b.look.as = c == 'i' || c == 'u' ? 'd' : c;
      if (c == 'f' && b.look.exact < 0) { b.look.exact = 6; }
      if (!std::strchr("diufFeEgGxXocs", c)) { No(std::string("%") + c + " isn't something I can say another way"); return false; }
      const uint32_t x = a[n++];
      b.k = KindAt(x);
      if (c == 's') {
        if (Is(x, "one-or-other")) {}
        else if (Text(x) && b.look.Plain()) { Join(out, InText(x)); continue; }
        b.look.as = 0;
      }
      if (c == 'u' && !Unsigned(b.k)) { b.k.nosign = true; b.v = Ex(x); b.v = b.v ? Rounded(b.v, b.k, true) : 0; } else { b.v = Ex(x); }
      if (!b.v) { return false; }
      out.push_back(b);
    }
    return true;
  }
  std::string FormOf(const Bit& b, uint32_t& v) {  //a value's own form, in a language that prints by one; "" if it has none
    const Look& l = b.look;
    std::string o = "%";
    if (l.left) { o += "-"; }
    if (l.sign) { o += "+"; }
    if (l.alt) { o += "#"; }
    if (l.fill == '0' && !l.left && l.wide) { o += "0"; }
    else if (l.fill != ' ' && l.wide) { No("filled with " + std::string(1, l.fill) + " isn't something I can say in " + t.name); return ""; }
    if (l.wide) { o += std::to_string(l.wide); }
    const Seen& k = b.k;
    const std::string big = wide || k.bits == 64 ? "l" : "";
    if (k.Only("s") || (k.Only("l") && k.of && k.of->Only("c"))) { return o + (l.exact >= 0 ? "." + std::to_string(l.exact) : "") + "s"; }
    if (k.Only("wc") && (l.as == 'c' || (k.Only("c") && !l.as))) { return o + "c"; }
    if (k.Only("t") && !styped && !l.as) { v = Same(v, k); return v ? o + "s" : ""; }
    if (k.Only("wct")) {
      if (l.as == 'f') { v = App("converted-to", {C("decimal-64"), v}); return o + "." + std::to_string(l.exact) + "f"; }
      if (l.as == 'x' || l.as == 'X' || l.as == 'o') { return o + big + l.as; }
      return o + big + (Unsigned(k) ? "u" : "d");
    }
    if (k.Only("wd")) {
      if (l.as) { return o + (l.exact >= 0 ? "." + std::to_string(l.exact) : "") + l.as; }
      //as it comes out by itself: as many digits as it ever had
      if (!k.parts) { return o + ".1f"; }
      return o + "." + std::to_string(std::clamp(std::max(k.digits, int(std::to_string(int64_t(std::min(k.most, 1e18))).size())), 1, 17)) + "g";
    }
    No(KindSaid(k) + " can't be printed in " + t.name + " yet");
    return "";
  }
  bool Print(const Bits& bs, Vec& out) {
    if (t.said.contains(C("print-by-form"))) {
      std::string f;
      Vec a{0};
      for (const Bit& b : bs) {
        if (!b.v) { for (char c : b.s) { f += c; if (c == '%') { f += c; } } continue; }
        uint32_t v = b.v;
        const std::string w = FormOf(b, v);
        if (w.empty()) { return false; }
        f += w;
        a.push_back(v);
      }
      a[0] = TextT(f);
      needs.insert(headers.contains("print-by-form") ? headers.at("print-by-form") : "");
      out.push_back(App("print-by-form", a));
      return true;
    }
    if (ttyped) {  //one at a time: a number brings a line's end with it
      for (size_t i = 0; i < bs.size(); i++) {
        const Bit& b = bs[i];
        if (!b.v) { if (!b.s.empty()) { out.push_back(App("show", {TextT(b.s)})); } continue; }
        if (!(b.look.Plain() || (b.look.as && std::strchr("dc", b.look.as) && !b.look.wide)) || !b.k.Only("wcst")) { No("a form like that isn't something I can say in " + t.name); return false; }
        if (b.k.Only("s") || b.k.Only("c") || b.look.as == 'c') { out.push_back(App("show", {b.look.as == 'c' && !b.k.Only("c") ? 0 : b.v})); if (!A(out.back())[0]) { No("a number shown as a letter isn't something I can say in " + t.name); return false; } continue; }
        if (i + 1 < bs.size() && !bs[i + 1].v && bs[i + 1].s.starts_with("\n")) { out.push_back(App("show", {b.v})); Bits rest(bs.begin() + i + 1, bs.end()); rest[0].s = rest[0].s.substr(1); return Print(rest, out); }
        helped.insert("print-whole");
        out.push_back(App("call", {N(HelpName("print-whole")), b.v}));
      }
      return true;
    }
    std::string line, write;
    for (const auto& [n, d] : tn.functions) { if (d == "show-line" && (line.empty() || n == "console.log")) { line = n; } if (d == "show-text") { write = n; } }
    Bits b = bs;
    const bool ends = !b.empty() && !b.back().v && b.back().s.ends_with("\n");
    if (ends) { b.back().s.pop_back(); if (b.back().s.empty()) { b.pop_back(); } }
    if (!ends && !t.said.contains(C("given-as"))) { const uint32_t w = WovenOf(b); if (!w) { return false; } out.push_back(App("call", {Dotted(write), w})); return true; }
    Vec a{Dotted(line)};
    //values with a space between: each given by itself
    const bool apart = b.size() > 1 && b.size() % 2 == 1 && [&] { for (size_t i = 0; i < b.size(); i++) { if (i % 2 ? b[i].v || b[i].s != " " : !b[i].v || !b[i].look.Plain() || (tn.laid && i == 0 && b[i].k.Only("s"))) { return false; } } return true; }();
    if (apart) { for (size_t i = 0; i < b.size(); i += 2) { a.push_back(BitT(b[i])); if (!a.back()) { return false; } } }
    else if (b.size() == 1 && b[0].v && (b[0].look.Plain() || b[0].look.as == 'd')) { a.push_back(BitT(b[0])); }
    else if (!b.empty()) { a.push_back(WovenOf(b)); }
    if (tn.laid && !styped) { for (uint32_t& x : a) { if (x && Kin(x).Only("o")) { x = Say("text-of", {x}, {}); } } }  //a thing's own way of being a text
    if (std::ranges::find(a, 0u) != a.end()) { return false; }
    if (!ends) { a.push_back(App("given-as", {N("end"), TextT("")})); }
    out.push_back(App("call", a));
    return true;
  }
  //A step that prints: its pieces. False with why empty: it isn't one
  bool Printing(uint32_t x, Bits& out, bool& is) {
    const Vec a = A(x);
    is = true;
    if (Is(x, "print-by-form")) { return FormPieces(a, out); }
    if (Is(x, "show")) {
      const Seen k = KindAt(a[0]);
      if (Text(a[0])) { Join(out, InText(a[0])); return true; }
      if (terms.Get(a[0]).k == TK::Sym && Raw(a[0]).starts_with("'")) { CodeLang c; std::string o; const std::string r = Raw(a[0]); c.Holds(r.substr(1, r.size() - 2), o); Join(out, o); return true; }
      const uint32_t v = Ex(a[0]);
      if (!v) { return false; }
      Bit b{"", v, k};
      if (k.Only("c")) { b.look.as = 'c'; }
      out.push_back(b);
      if (!k.Only("sc")) { Join(out, "\n"); }
      return true;
    }
    if (Is(x, "call")) {
      const std::string f = Undotted(a[0]);
      const auto l = f.empty() || Declared(f.substr(0, f.find('.'))) ? sn.functions.end() : sn.functions.find(f);
      if (l != sn.functions.end() && l->second == "show-letter") { const uint32_t v = Ex(a[1]); if (!v) { return false; } Bit b{"", v, KindAt(a[1])}; b.look.as = 'c'; out.push_back(b); return true; }
      if (l != sn.functions.end() && l->second == "show-text") { return Pieces(a[1], out); }
      if (l != sn.functions.end() && l->second == "show-line") {
        std::string sep = " ", end = "\n";
        bool first = true;
        for (size_t i = 1; i < a.size(); i++) { if (Is(a[i], "given-as")) { const Vec g = A(a[i]); if (!Text(g[1])) { No("what's put between isn't known beforehand"); return false; } (Raw(g[0]) == "sep" ? sep : end) = InText(g[1]); } }
        if (sn.laid && a.size() > 2 && Text(a[1]) && InText(a[1]).find('%') != std::string::npos) { No("a form given to " + f + " isn't something I can say another way"); return false; }
        for (size_t i = 1; i < a.size(); i++) {
          if (Is(a[i], "given-as")) { continue; }
          if (Is(a[i], "all-of")) {  //print(*xs)
            const uint32_t v = Ex(A(a[i])[0]);
            Seen z; z.Add('s');
            const uint32_t w = v ? Say("joined-by", {v, TextT(sep)}, z) : 0;
            if (!w) { return false; }
            if (!first) { Join(out, sep); }
            out.push_back({"", w, z});
          }
          else { if (!first) { Join(out, sep); } if (!Pieces(a[i], out)) { return false; } }
          first = false;
        }
        Join(out, end);
        return true;
      }
    }
    is = false;
    return false;
  }

  /******************** STEPS ***********************/
  uint32_t Change(uint32_t x) {  //set-to or change-by, as one meaning; 0 if it takes more
    const Vec a = A(x);
    if (Is(x, "set-to")) {
      const Seen to = KindAt(a[0]);
      const uint32_t l = Pattern(a[0]), r = Into(a[1], to);
      if (!l || !r) { return 0; }
      if (Is(l, "member-of") && Is(a[0], "element-of")) { return No("that can't be set in " + t.name); }
      return SetT(l, r, a[0]);
    }
    if (!Is(x, "change-by")) { return No("what's changed isn't known"); }
    const std::string op = Ways::Key(a[0]);
    const Seen k = WithSign(a[1], KindAt(a[1])), v = WithSign(a[2], KindAt(a[2]));
    if (!k.Only("wdctsltxemon")) { return No("moving a pointer has nothing like it in " + t.name); }
    if (styped && !ttyped && !k.Only("wdct")) { return No("moving a pointer has nothing like it in " + t.name); }
    const uint32_t l = Ex(a[1]), r = !styped && k.Only("s") && !v.Only("s") ? Woven(a[2]) : Ex(a[2]);
    if (!l || !r) { return 0; }
    const uint32_t whole = MkApp(a[0], {a[1], a[2]});
    Seen z = k;
    if (k.Only("wct") && v.Only("d")) { z.ks = "d"; }
    if (!styped && KindAt(a[1]).Has('d')) { z.ks = "d"; }
    (void)whole;
    const uint32_t y = Say(op, {l, r}, z);
    if (!y) { return 0; }
    //the same operation, with what's changed at its start: x += y
    if (A(y).size() == 2 && A(y)[0] == l && !Unsigned(k) && !(k.Only("wct") && z.Only("d") && k.bits) && (!k.bits || k.bits >= 32) && !careful && CanChange(Head(y))) { return App("change-by", {Head(y), l, A(y)[1]}); }
    uint32_t w = y;
    if (styped && !ttyped) { if (k.Only("wc") && z.Only("d")) { w = Say("converted-to-whole", {y}, k); } w = w ? Rounded(w, k, true) : 0; }
    if (!w) { return 0; }
    if (!Simple(l) && !Is(l, "element-of") && !Is(l, "member-of") && !Is(l, "call")) { return No("what's changed would be worked out twice"); }
    return SetT(l, w, a[1]);
  }
  bool CanChange(uint32_t op) const { return Ways::Key(op) != "call" && std::ranges::any_of(t.rows, [&](const auto& r) { return Is(r.mean, "change-by") && !A(r.mean).empty() && A(r.mean)[0] == op; }); }
  uint32_t SetT(uint32_t l, uint32_t r, uint32_t was) {
    if (Is(was, "element-of") && !Is(l, "element-of")) {  //in a map with a way of its own
      const Vec m = A(l);
      if (Is(l, "call") && !m.empty()) { const Vec e = A(was); return Say("put-for", {Ex(e[0]), Ex(e[1]), r}, {}); }
      return No("that can't be set in " + t.name);
    }
    return App("set-to", {l, r});
  }
  using Out = Vec;
  bool Emit(uint32_t y, Out& out) { if (!y) { return false; } out.insert(out.end(), pre.begin(), pre.end()); pre.clear(); out.push_back(y); out.insert(out.end(), post.begin(), post.end()); post.clear(); return true; }
  void Before(Out& out) { out.insert(out.end(), pre.begin(), pre.end()); pre.clear(); }
  uint32_t Block(uint32_t x) {  //what's done inside: always a block
    Out b;
    Vec pre0, post0;
    std::swap(pre, pre0); std::swap(post, post0);
    const int f = fixed;
    fixed = 0;
    const bool ok = Is(x, "block-of") ? [&] { for (uint32_t y : A(x)) { if (!Step(y, b)) { return false; } } return true; }() : Step(x, b);
    fixed = f;
    std::swap(pre, pre0); std::swap(post, post0);
    if (!ok) { return 0; }
    return Blocked(b);
  }
  uint32_t Blocked(Vec b) const {
    std::erase_if(b, [](uint32_t y) { return Is(y, "do-nothing"); });
    if (t.rules.contains("names are a function's")) { return b.empty() ? C("block-of") ? App("block-of", {C("do-nothing")}) : 0 : App("block-of", b); }
    return App("block-of", b);
  }
  static uint32_t With(uint32_t block, const Vec& more) { Vec b = A(block); if (b.size() == 1 && Is(b[0], "do-nothing")) { b.clear(); } if (!more.empty() && !b.empty() && (Is(b.back(), "next-round") || Is(b.back(), "stop-loop") || Is(b.back(), "give-back") || Is(b.back(), "throw-error"))) { return block; } b.insert(b.end(), more.begin(), more.end()); return App("block-of", b); }
  //more put before each next-round of this loop
  static uint32_t BeforeNext(uint32_t x, const Vec& more) {
    if (Is(x, "next-round")) { Vec b = more; b.push_back(x); return App("block-of", b); }
    if (Is(x, "while-loop") || Is(x, "for-loop") || Is(x, "for-each") || Is(x, "do-then-while") || Is(x, "function-of") || Is(x, "define-function")) { return x; }
    Vec a = A(x);
    if (a.empty()) { return x; }
    Vec b;
    for (uint32_t y : a) { const uint32_t z = BeforeNext(y, more); if (Is(x, "block-of") && Is(y, "next-round")) { const Vec c = A(z); b.insert(b.end(), c.begin(), c.end()); } else { b.push_back(z); } }
    return MkApp(Head(x), b);
  }
  static bool HasNext(uint32_t x) { if (Is(x, "next-round")) { return true; } if (Is(x, "while-loop") || Is(x, "for-loop") || Is(x, "for-each") || Is(x, "do-then-while") || Is(x, "function-of")) { return false; } for (uint32_t y : A(x)) { if (HasNext(y)) { return true; } } return false; }
  //Is n ever set in x?
  static bool Sets(uint32_t x, uint32_t n) {
    const Vec a = A(x);
    auto in = [&](uint32_t y) { return y == n || ((Is(y, "fixed-list-of") || Is(y, "list-of")) && Mentions(y, n)); };
    if ((Is(x, "set-to") || Is(x, "declare") || Is(x, "for-each") || Is(x, "declare-for-function")) && in(a[0])) { return true; }
    if ((Is(x, "change-by") && a[1] == n) || (Is(x, "address-of") && a[0] == n)) { return true; }
    if (Is(x, "set-each-to")) { for (size_t i = 1; i < a.size(); i++) { if (in(a[i])) { return true; } } }
    for (uint32_t y : a) { if (Sets(y, n)) { return true; } }
    return false;
  }
  static bool Stays(uint32_t q, uint32_t body) {  //does q come to the same all through body?
    if (Num(q)) { return true; }
    if (Name(q)) { return !Sets(body, q); }
    const Vec a = A(q);
    const std::string h = Ways::Key(Head(q));
    if (h == "call" && !(a.size() == 2 && Name(a[0]) && Name(a[1]) && !Sets(body, a[1]) && !Called(body, a[1]))) { return false; }
    if (h == "member-of" || h == "element-of") { return Name(a[0]) && !Sets(body, a[0]) && !Called(body, a[0]) && (h == "member-of" || Stays(a[1], body)) && !Kept(body, a[0]); }
    if (h == "value-before" || h == "value-after" || h == "value-at") { return false; }
    return std::ranges::all_of(a, [&](uint32_t y) { return terms.Get(y).k == TK::Sym && !Name(y) ? true : Stays(y, body); });
  }
  static bool Called(uint32_t x, uint32_t n) { const Vec a = A(x); if (Is(x, "call") && !a.empty() && Is(a[0], "member-of") && A(a[0])[0] == n) { return true; } for (uint32_t y : a) { if (Called(y, n)) { return true; } } return false; }
  static bool Kept(uint32_t x, uint32_t n) { const Vec a = A(x); if (Is(x, "set-to") && terms.Get(a[0]).k == TK::App && A(a[0])[0] == n && Is(a[0], "member-of")) { return true; } for (uint32_t y : a) { if (Kept(y, n)) { return true; } } return false; }
  uint32_t whole_ = 0;   //the function's body, as it was: where a name is mentioned after a loop

  bool Step(uint32_t x, Out& out) {
    if (!err.empty()) { return false; }
    const Vec a = A(x);
    const std::string h = Ways::Key(Head(x));
    alone = x;
    if (AsItIs(x)) { out.push_back(x); return true; }
    if (h == "into-room") { return Last(into.first, Ex(a[0]), out); }
    if (h == "do-nothing" || h == "names-of-all" || h == "names-from-round" || h == "use-modules" || h == "use-from-module") { return h != "use-from-module" || No("names brought in one by one aren't said another way yet"); }
    { Bits b; bool is; const bool ok = Printing(x, b, is); if (is) { Vec p; if (!ok || !Print(b, p)) { return false; } Before(out); out.insert(out.end(), p.begin(), p.end()); out.insert(out.end(), post.begin(), post.end()); post.clear(); return true; } }
    if (h == "block-of") { const uint32_t b = Block(x); if (!b) { return false; } const Vec c = A(b); if (t.rules.contains("names are a function's")) { out.insert(out.end(), c.begin(), c.end()); } else { out.push_back(b); } return true; }
    if (h == "declare" || h == "declare-for-function") { return Declare(a, out); }
    if (h == "declare-all") { for (uint32_t y : a) { if (!Step(y, out)) { return false; } } return true; }
    if (h == "kept") { return No("a name kept between calls has no place in " + t.name + " here"); }
    if (h == "set-to") { return SetStep(x, a, out); }
    if (h == "set-each-to") {  //a = b = 0
      const uint32_t v = Ex(a[0]);
      if (!v) { return false; }
      uint32_t from = v;
      if (!Simple(v)) { const uint32_t l = Pattern(a.back()); if (!l) { return false; } if (!Emit(App("set-to", {l, v}), out)) { return false; } from = l; }
      for (size_t i = from == v ? 1 : a.size() - 1; i >= 1 && i < a.size(); from == v ? i++ : i--) { if (from != v && i == a.size() - 1) { continue; } const uint32_t l = Pattern(a[i]); if (!l || !Emit(App("set-to", {l, from}), out)) { return false; } }
      return true;
    }
    if (h == "change-by") {
      if (!ttyped && Is(a[1], "element-of") && KindAt(A(a[1])[0]).Only("m") && t.rules.contains("what isn't there is undefined")) { const Vec e = A(a[1]); return Emit(Say("put-for", {Ex(e[0]), Ex(e[1]), Say(Ways::Key(a[0]), {Ex(a[1]), Ex(a[2])}, KindAt(a[1]))}, {}), out); }
      if (KindAt(a[1]).Only("l") && KindAt(a[2]).Only("lx") && SameHead(Ways::Key(a[0]), "sum-of") && !t.said.contains(C("open-sum-of"))) { return Emit(Say("add-all", {Ex(a[1]), Ex(a[2])}, {}), out); }
      return Emit(Change(x), out);
    }
    if (h == "value-before" || h == "value-after") { return Step(a[0], out); }
    if (h == "in-turn") { return Step(a[0], out) && Step(a[1], out); }
    if (h == "if-then") {
      const uint32_t q = So(a[0]);
      Before(out);
      const Vec after = std::move(post);
      post.clear();
      if (!q || !after.empty()) { return q ? No("something changed in the middle of a question") : 0; }
      const uint32_t p = Block(a[1]), n = a.size() > 2 ? Is(a[2], "if-then") ? Else(a[2]) : Block(a[2]) : 0;
      if (!p || (a.size() > 2 && !n)) { return false; }
      out.push_back(App("if-then", n ? Vec{q, p, n} : Vec{q, p}));
      return true;
    }
    if (h == "while-loop") {
      fixed++;
      const uint32_t q = So(a[0]);
      fixed--;
      const uint32_t b = q ? Block(a[1]) : 0;
      if (!b) { return false; }
      out.push_back(App("while-loop", {q, b}));
      return true;
    }
    if (h == "until-loop") { return Step(App("while-loop", {App("not-true", {a[0]}), a[1]}), out); }
    if (h == "do-then-while") {
      const uint32_t b = Block(a[0]);
      fixed++;
      const uint32_t q = b ? So(a[1]) : 0;
      fixed--;
      if (!q) { return false; }
      if (t.said.contains(C("do-then-while"))) { out.push_back(App("do-then-while", {b, q})); return true; }
      const uint32_t end = App("if-then", {NotT(q), App("block-of", {C("stop-loop")})});
      const uint32_t in = HasNext(b) ? BeforeNext(b, {end}) : b;
      out.push_back(App("while-loop", {TrueT(), With(in, {end})}));
      return true;
    }
    if (h == "for-loop") { return For(x, a, out); }
    if (h == "for-each" || h == "for-each-name") { return Each(x, a, out, h == "for-each-name"); }
    if (h == "choose-by-number" || h == "choose-by-value") { return Choose(a, out); }
    if (h == "stop-choosing" && t.said.contains(C(h))) { out.push_back(C(h)); return true; }
    if (h == "stop-loop" || h == "next-round") { out.push_back(C(h)); return true; }
    if (h == "stop-loop-named" || h == "next-round-of" || h == "loop-named") { if (!t.said.contains(C(h))) { return No(t.name + " has no names for loops"); } if (h != "loop-named") { out.push_back(x); return true; } Out b; if (!Step(a[1], b) || b.size() != 1) { return No("a loop with a name isn't one in " + t.name); } out.push_back(App(h, {a[0], b[0]})); return true; }
    if (h == "give-back") {
      if (a.empty()) { out.push_back(x); return true; }
      const uint32_t v = Into(a[0], back);
      if (ttyped && !v) { return false; }
      return Emit(v ? App("give-back", {v}) : 0, out);
    }
    if (h == "stop-program" && t.said.contains(C(h))) { return Emit(Say(h, {Ex(a[0])}, {}), out); }
    if (h == "stop-program") { return No("leaving a program in the middle isn't said another way yet"); }
    if (h == "memory-given-back") { if (ttyped) { return Emit(Say(h, {Ex(a[0])}, {}), out); } return Name(a[0]) || No("what's given back isn't a name"); }
    if (h == "throw-error") { return ttyped ? No("nothing can be thrown in " + t.name) : Emit(App(h, {Ex(a[0])}), out) && A(out.back())[0]; }
    if (h == "throw-again") { if (t.said.contains(C(h))) { out.push_back(x); return true; } return caught ? (out.push_back(App("throw-error", {caught})), true) : No("nothing caught to throw again"); }
    if (h == "has-to-be-so") {
      if (ttyped || t.said.contains(C(h))) { return No("what has to be so isn't said in " + t.name + " yet"); }
      const uint32_t q = So(a[0]), e = a.size() > 1 ? Ex(a[1]) : TextT("");
      if (!q || !e) { return false; }
      return Emit(App("if-then", {NotT(q), App("block-of", {App("throw-error", {App("make-new", {N("Error"), e})})})}), out);
    }
    if (h == "try-and-catch") { return Try(a, out); }
    if (h == "take-away") { for (uint32_t y : a) { if (!Is(y, "element-of") || !KindAt(A(y)[0]).Only("m")) { return No("taking that away isn't said another way yet"); } const Vec e = A(y); if (t.said.contains(C(h))) { if (!Emit(App(h, {Ex(y)}), out)) { return false; } } else if (!Emit(Say("take-key", {Ex(e[0]), Ex(e[1])}, {}), out)) { return false; } } return true; }
    if (h == "define-function" || h == "define-generator") { return Define(x, a, out); }
    if (h == "define-class") { return Class(a, out); }
    if (h == "define-struct" || h == "name-kind" || h == "declare-function" || h == "define-numbers") { return ttyped ? No("kinds of a program's own aren't said another way yet") : 1; }  //told beforehand
    if (h == "call-above" || h == "start-above") { Vec b; if (!Args_(a, h == "call-above" ? 1 : 0, b)) { return false; } if (h == "call-above") { b.insert(b.begin(), N(RoleT(Raw(a[0])))); } return Emit(App(h, b), out); }
    //for-each given a function: a loop
    if (h == "call" && Is(a[0], "member-of") && !styped && a.size() == 2 && Is(a[1], "function-of")) {
      const Vec m = A(a[0]), f = A(a[1]), ps = A(f[0]);
      const Seen o = KindAt(m[0]);
      const auto l = sn.methods.find(LibKind(o));
      if (l != sn.methods.end() && l->second.contains(Raw(m[1])) && l->second.at(Raw(m[1])) == "do-for-each" && !(t.said.contains(C("function-of")) && sn.lenient == tn.lenient)) {
        if (!Is(f[1], "give-back") && (Back(f[1]) || ps.size() != 1)) { return No("a function given to go through a list is more than a loop"); }
        const uint32_t to = A(ps[0])[0], b = Is(f[1], "give-back") ? A(f[1])[0] : f[1];
        const uint32_t was = within;
        const uint32_t in = Ex(m[0]);
        within = f[1];
        const uint32_t d = in ? Block(b) : 0;
        within = was;
        if (!d) { return false; }
        if (ps.size() == 2) { return Emit(App("for-each", {App("fixed-list-of", {A(ps[1])[0], to}), Say("numbered", {in}, {}), d}), out); }
        return Emit(App("for-each", {to, in, d}), out);
      }
    }
    if (ttyped && !styped && h == "call" && Is(a[0], "member-of")) { return Grow(a, out); }
    if (h == "either-true" || h == "both-true") { return Step(App("if-then", {h == "both-true" ? a[0] : App("not-true", {a[0]}), a[1]}), out); }
    const uint32_t y = Ex(x);
    if (!y) { return false; }
    if (Name(y) || Num(y)) { Before(out); return true; }
    return Emit(y, out);
  }
  uint32_t Else(uint32_t x) { Out o; if (!Step(x, o)) { return 0; } return o.size() == 1 && Is(o[0], "if-then") ? o[0] : Blocked(o); }
  static bool Back(uint32_t x) { if (Is(x, "give-back")) { return true; } for (uint32_t y : A(x)) { if (Back(y)) { return true; } } return false; }
  uint32_t TrueT() const { return Value(C("always-true")) ? C("always-true") : N("1"); }
  uint32_t NotT(uint32_t q) {  //the other way round, said the short way
    static const std::vector<std::pair<std::string, std::string>> pairs = {{"less-than", "at-least"}, {"more-than", "at-most"}, {"equal-to", "unequal-to"}};
    const std::string h = Ways::Key(Head(q));
    if (h == "not-true") { return A(q)[0]; }
    for (const auto& [l, r] : pairs) { for (const char* f : {"", "open-", "loose-", "kinded-", "strictly-"}) { if (h == f + l && t.said.contains(C(f + r))) { return MkApp(C(f + r), A(q)); } if (h == f + r && t.said.contains(C(f + l))) { return MkApp(C(f + l), A(q)); } } }
    return App("not-true", {q});
  }
  Seen back;                  //what the function gives back
  uint32_t caught = 0;

  bool Declare(const Vec& a, Out& out) {
    if (!Name(a[0])) {  //parts taken at once
      if (Is(a[0], "object-of") && t.rules.contains("names are a function's")) {
        const uint32_t v = Ex(a[2]);
        if (!v || !Simple(v)) { return No("parts are only taken from what has a name"); }
        for (uint32_t p : A(a[0])) { const Vec q = A(p); if (!Is(p, "named-pair") || !Name(q[1])) { return No("parts taken by name are only taken one by one"); } const uint32_t g = KindAt(a[2]).Only("j") ? Say("element-of", {v, TextT(Raw(q[0]))}, {}) : App("member-of", {v, q[0]}); if (!g || !Emit(App("declare", {q[1], C("any-kind"), g}), out)) { return false; } }
        return true;
      }
      const uint32_t p = Pattern(a[0]), v = a.size() > 2 ? Ex(a[2]) : 0;
      return p && v && Emit(App("declare", {p, t.said.contains(C("constant")) ? App("constant", {C("any-kind")}) : C("any-kind"), v}), out);
    }
    const Seen k = KindAt(a[0]);
    kept_ = a[0];
    if (styped && ttyped) {  //told as it was
      const uint32_t ty = Retyped(a[1]);
      if (!ty) { return false; }
      uint32_t v = 0;
      if (a.size() > 2) { v = Is(a[2], "list-of") ? ListTyped(a[2]) : Memory(a[2]) && !t.rules.contains("a pointer to anything is any pointer") ? Pointing(a[2], ty) : Ex(a[2]); if (!v) { return false; } }
      if (!v && t.rules.contains("starts at main") && !s.rules.contains("starts at main")) { v = k.Only("l") ? App("list-of", {N("0")}) : k.Only("wc") ? N("0") : 0; }  //what isn't set is 0 only where every name starts so
      return Emit(App("declare", v ? Vec{a[0], ty, v} : Vec{a[0], ty}), out);
    }
    uint32_t v = 0;
    if (a.size() > 2 && Is(a[2], "list-of") && styped) {
      if (k.Only("o")) { return Emit(App("declare", {a[0], C("any-kind"), New(k.name)}), out) && Members(a[0], k.name, A(a[2]), out); }
      v = ListT(a[2], k);
    }
    else if (a.size() > 2 && styped && k.Only("o") && !Is(a[2], "call")) { return Emit(App("declare", {a[0], C("any-kind"), New(k.name)}), out) && CopyAll(a[0], Ex(a[2]), k.name, out); }
    else if (a.size() > 2 && styped && k.Only("l") && Text(a[2])) { return No("letters kept one by one aren't said in " + t.name + " yet"); }
    else if (a.size() > 2) { v = Into(a[2], k); }
    else if (styped && k.Only("lo")) { v = Zero(k); }
    if (!v && (a.size() > 2 || (styped && k.Only("lo")))) { return false; }
    kept_ = 0;
    if (ttyped) { return DeclareTyped(a[0], k, a.size() > 2 ? a[2] : 0, v, out); }
    const uint32_t ty = Is(a[1], "constant") && !styped && t.said.contains(C("constant")) ? App("constant", {C("any-kind")}) : C("any-kind");
    if (!v) { return Emit(App("declare", {a[0], ty}), out); }
    return Emit(App("declare", {a[0], ty, v}), out);
  }
  uint32_t ListTyped(uint32_t x) { Vec b; for (uint32_t y : A(x)) { b.push_back(Is(y, "list-of") ? ListTyped(y) : Ex(y)); if (!b.back()) { return 0; } } return App("list-of", b); }
  uint32_t Retyped(uint32_t ty) {
    if (Name(ty)) { const auto it = typed.find(Raw(ty)); if (it != typed.end()) { return Is(it->second, "define-struct") ? A(it->second)[0] : Retyped(it->second); } return structs.contains(Raw(ty)) ? ty : No("a " + Raw(ty) + " isn't said another way yet"); }
    const Vec a = A(ty);
    if (Is(ty, "yes-or-no") && !t.said.contains(C("yes-or-no"))) { return C("signed-64"); }
    if (small && Is(ty, "signed-64") && t.said.contains(C("signed-32"))) { return C("signed-32"); }
    if (a.empty()) { return t.said.contains(ty) ? ty : No(t.name + " has no way to say " + Ways::Key(ty)); }
    Vec b{Retyped(a[0])};
    if (!b[0]) { return 0; }
    for (size_t i = 1; i < a.size(); i++) { b.push_back(Num(a[i]) ? NumT(Raw(a[i])) : a[i]); }
    return MkApp(Head(ty), b);
  }
  bool Members(uint32_t to, const std::string& n, const Vec& vs, Out& out) {
    const Vec& m = structs[n];
    size_t i = 0;
    for (uint32_t v : vs) {
      uint32_t name = 0;
      if (Is(v, "member-starts")) { name = A(v)[0]; v = A(v)[1]; while (i < m.size() && A(m[i])[0] != name) { i++; } }
      if (i >= m.size()) { return No("more than a " + n + " holds"); }
      name = A(m[i])[0];
      const Seen k = KindOfType(A(m[i])[1]);
      if (Is(v, "list-of")) { return No("a list in a struct told at once isn't said yet"); }
      const uint32_t y = Into(v, k);
      if (!y || !Emit(App("set-to", {App("member-of", {to, name}), y}), out)) { return false; }
      i++;
    }
    return true;
  }
  bool CopyAll(uint32_t to, uint32_t from, const std::string& n, Out& out) {  //a struct set to another: each of its parts
    if (!from || !Simple(from)) { return No("a struct worked out isn't copied yet"); }
    for (uint32_t m : structs[n]) { if (KindOfType(A(m)[1]).Only("lo")) { return No("a struct with a list in it isn't copied yet"); } if (!Emit(App("set-to", {App("member-of", {to, A(m)[0]}), App("member-of", {from, A(m)[0]})}), out)) { return false; } }
    return true;
  }
  bool SetStep(uint32_t x, const Vec& a, Out& out) {
    const Seen k = KindAt(a[0]);
    if (styped && !ttyped && k.Only("o") && !Is(a[1], "call")) { const uint32_t l = Ex(a[0]), r = Ex(a[1]); return l && r && CopyAll(l, r, k.name, out); }
    if (Is(a[0], "element-of") && !styped && KindAt(A(a[0])[0]).Only("m") && t.rules.contains("what isn't there is undefined")) { const Vec e = A(a[0]); const uint32_t m = Ex(e[0]), i = Ex(e[1]), v = Ex(a[1]); return Emit(Say("put-for", {m, i, v}, {}), out); }
    if (Is(a[0], "member-of") && KindAt(A(a[0])[0]).Only("j") && !t.said.contains(C("object-of"))) { const Vec e = A(a[0]); const uint32_t m = Ex(e[0]), v = Ex(a[1]); return m && v && Emit(App("set-to", {App("element-of", {m, TextT(Raw(e[1]))}), v}), out); }
    if ((Is(a[0], "fixed-list-of") || Is(a[0], "list-of")) && ttyped) {  //a, b = b, a: one at a time
      if (!Is(a[1], "fixed-list-of") && !Is(a[1], "list-of")) { return No("a list taken apart isn't said in " + t.name + " yet"); }
      const Vec to = A(a[0]), from = A(a[1]);
      if (to.size() != from.size()) { return No("a list taken apart isn't said in " + t.name + " yet"); }
      Vec vs;
      for (size_t i = 0; i < from.size(); i++) {
        uint32_t v = Ex(from[i]);
        if (!v) { return false; }
        bool later = false;  //is anything in it set before its turn?
        for (size_t j = 0; j < i; j++) { later |= Name(to[j]) ? Mentions(from[i], to[j]) : !Num(from[i]) && !(Name(from[i])); }
        if (later) { const std::string n = Fresh((Name(to[i]) ? "next_" + Raw(to[i]) : "next")); if (!Emit(App("declare", {N(n), KindTerm(KindAt(from[i])), v}), out)) { return false; } v = N(n); }
        vs.push_back(v);
      }
      for (size_t i = 0; i < to.size(); i++) { const uint32_t l = Ex(to[i]); if (!l || !Emit(App("set-to", {l, vs[i]}), out)) { return false; } }
      return true;
    }
    if (ttyped && !styped && k.Only("lx")) { return DeclareTyped(a[0], k, a[1], 0, out); }
    kept_ = Name(a[0]) ? a[0] : 0;
    const uint32_t y = Change(x);
    kept_ = 0;
    return Emit(y, out);
  }

  /******************** LOOPS ***********************/
  //i from A, on to B: by how much
  struct Count1 { uint32_t name = 0, from = 0, end = 0; std::string test; double by = 0; bool told = false; };
  bool Counted(const Vec& a, Count1& c) const {  //for (int i = A; i < B; i++)
    const uint32_t start = Is(a[0], "declare-all") && A(a[0]).size() == 1 ? A(a[0])[0] : a[0];
    const Vec i = A(start), q = A(a[1]), st = A(a[2]);
    if (Is(start, "declare") && i.size() == 3) { c.name = i[0]; c.from = i[2]; c.told = true; } else if (Is(start, "set-to")) { c.name = i[0]; c.from = i[1]; } else { return false; }
    if (!Name(c.name) || q.size() != 2 || q[0] != c.name || !Is(a[2], "change-by") || st[1] != c.name || !Num(st[2])) { return false; }
    const std::string h = Ways::Key(Head(a[1])), o = Ways::Key(st[0]);
    for (const char* f : {"less-than", "at-most", "more-than", "at-least"}) { if (SameHead(h, f)) { c.test = f; } }
    c.by = std::strtod(Raw(st[2]).c_str(), nullptr) * (SameHead(o, "sum-of") ? 1 : SameHead(o, "difference-of") ? -1 : 0);
    c.end = q[1];
    return !c.test.empty() && c.by != 0 && c.by == std::floor(c.by) && (c.by > 0) == (c.test == "less-than" || c.test == "at-most");
  }
  //Is n's value after x (a loop) ever looked at?
  bool After(uint32_t x, uint32_t n) const {
    int all = Count(whole_, n), in = Count(x, n);
    std::function<void(uint32_t)> f = [&](uint32_t y) {  //other loops that start it again
      if (y == x) { return; }
      if (Is(y, "for-loop")) { const uint32_t o = A(y)[0]; if (((Is(o, "set-to") || (Is(o, "declare") && A(o).size() > 2)) && A(o)[0] == n) || (Is(o, "declare-all") && Mentions(o, n))) { in += Count(y, n); return; } }
      if (Is(y, "for-each") && (A(y)[0] == n || (Is(A(y)[0], "declare") && A(A(y)[0])[0] == n))) { in += Count(y, n); return; }
      if (Is(y, "declare") && A(y).size() == 2 && A(y)[0] == n) { in++; return; }
      if (Is(y, "define-function") && y != whole_) { return; }
      for (uint32_t z : A(y)) { f(z); }
    };
    f(whole_);
    return all > in;
  }
  bool For(uint32_t x, const Vec& a, Out& out) {
    Count1 c;
    const bool range = std::ranges::any_of(tn.kinds, [](const auto& k) { return k.made == "range-of"; });
    if (t.said.contains(C("for-loop"))) {
      Out o;
      if (!Is(a[0], "do-nothing") && !Step(a[0], o)) { return false; }
      uint32_t open = o.empty() ? C("do-nothing") : o[0];
      if (o.size() > 1) { if (std::ranges::all_of(o, [](uint32_t y) { return Is(y, "declare"); }) && t.said.contains(C("declare-all"))) { open = App("declare-all", o); } else { out.insert(out.end(), o.begin(), o.end()); open = C("do-nothing"); } }
      fixed++;
      const uint32_t q = Is(a[1], "always-true") ? a[1] : So(a[1]);
      uint32_t st = Is(a[2], "do-nothing") ? a[2] : Is(a[2], "in-turn") ? [&]() -> uint32_t { const Vec b = A(a[2]); const uint32_t l = StepValue(b[0]), r = StepValue(b[1]); return l && r ? App("in-turn", {l, r}) : 0; }() : StepOf(a[2]);
      fixed--;
      if (!q || !st) { return false; }
      const uint32_t b = Block(a[3]);
      if (!b) { return false; }
      out.push_back(App("for-loop", {open, q, st, b}));
      return true;
    }
    if (range && Counted(a, c) && !Sets(a[3], c.name) && Stays(c.end, a[3]) && (c.told || !After(x, c.name)) && KindAt(c.name).Only("wc")) {
      const uint32_t f = Ex(c.from), e0 = Ex(c.end);
      uint32_t e = e0;
      if (!f || !e) { return false; }
      if (c.test == "at-most") { e = Num(e) ? NumT(std::to_string(std::atoll(Raw(e).c_str()) + 1)) : Is(e, "open-difference-of") && Raw(A(e)[1]) == "1" ? A(e)[0] : Say("sum-of", {e, NumT("1")}, KindAt(c.name)); }
      if (c.test == "at-least") { e = Num(e) && Raw(e) != "0" ? NumT(std::to_string(std::atoll(Raw(e).c_str()) - 1)) : Num(e) ? Say("negative-of", {NumT("1")}, {}) : Say("difference-of", {e, NumT("1")}, KindAt(c.name)); }
      const uint32_t by = c.by == 1 ? 0 : c.by > 0 ? NumT(std::to_string(int64_t(c.by))) : Say("negative-of", {NumT(std::to_string(int64_t(-c.by)))}, {});
      const uint32_t r = Say("range-of", by ? Vec{f, e, by} : Raw(f) == "0" ? Vec{e} : Vec{f, e}, {});
      Before(out);
      const uint32_t b = r ? Block(a[3]) : 0;
      if (!b) { return false; }
      out.push_back(App("for-each", {c.name, r, b}));
      return true;
    }
    if (!Is(a[0], "do-nothing") && !Step(a[0], out)) { return false; }
    fixed++;
    const uint32_t q = Is(a[1], "always-true") ? TrueT() : So(a[1]);
    fixed--;
    Out st;
    if (!q || (!Is(a[2], "do-nothing") && !Step(a[2], st))) { return false; }
    uint32_t b = Block(a[3]);
    if (!b) { return false; }
    b = With(HasNext(b) && !st.empty() ? BeforeNext(b, st) : b, st);
    out.push_back(App("while-loop", {q, b}));
    return true;
  }
  uint32_t StepOf(uint32_t x) { if (Is(x, "value-after") || Is(x, "value-before")) { x = A(x)[0]; } return Is(x, "change-by") || Is(x, "set-to") ? Change(x) : Ex(x); }
  uint32_t StepValue(uint32_t x) { return Ex(x); }
  bool Each(uint32_t x, const Vec& a, Out& out, bool names) {
    const uint32_t to = Is(a[0], "declare") || Is(a[0], "declare-for-function") ? A(a[0])[0] : a[0];
    const Vec r = A(a[1]);
    const bool can = t.said.contains(C("for-each"));
    if (names) { if (t.said.contains(C("for-each-name"))) { const uint32_t v = Ex(a[1]), b = v ? Block(a[2]) : 0; return b && Emit(App("for-each-name", {ToT(to), v, b}), out); } const uint32_t v = KindAt(a[1]).Only("j") ? Ex(a[1]) : No("the names in what isn't an object aren't said yet"), b = v ? Block(a[2]) : 0; return b && Emit(App("for-each", {to, v, b}), out); }
    const bool range = Is(a[1], "call") && !styped && Made(Raw(r[0])) == "range-of";
    if (range && !std::ranges::any_of(tn.kinds, [](const auto& k) { return k.made == "range-of"; })) {
      if (!Name(to) || Sets(a[2], to)) { return No("what counts the rounds is changed in them"); }
      const uint32_t f = r.size() > 2 ? r[1] : N("0"), e = r.size() > 2 ? r[2] : r[1];
      double by = 1;
      if (r.size() > 3) { const uint32_t z = Is(r[3], "open-negative-of") ? A(r[3])[0] : r[3]; if (!Num(z)) { return No("steps of a size told as it runs aren't said yet"); } by = std::strtod(Raw(z).c_str(), nullptr) * (z == r[3] ? 1 : -1); }
      uint32_t g = Ex(f), h = Ex(e);
      if (!g || !h) { return false; }
      kin[to] = WithSign(to, KindAt(to));
      if (kin[to].ks.empty()) { kin[to].ks = "w"; }
      Before(out);
      if (!Stays(e, a[2])) { const std::string n = Fresh("end"); out.push_back(App("declare", {N(n), KindTerm(kin[to]), h})); h = N(n); kin[h] = kin[to]; }
      //down to -1: at least 0
      const bool zero = by < 0 && Is(h, "loose-negative-of") + Is(h, "kinded-negative-of") + Is(h, "wrapping-negative-of") && Raw(A(h)[0]) == "1";
      const uint32_t q = zero ? Say("at-least", {to, NumT("0")}, {}) : Say(by > 0 ? "less-than" : "more-than", {to, h}, {});
      const uint32_t st = StepBy(to, by), b = Block(a[2]);
      if (!q || !st || !b) { return false; }
      const uint32_t open = After(x, to) ? App("set-to", {to, g}) : App("declare", {to, KindTerm(kin[to]), g});
      if (After(x, to)) { notes.push_back(Raw(to) + " goes one further than it did"); }
      out.push_back(App("for-loop", {open, q, st, b}));
      return true;
    }
    if (!can) { return Along(to, a, out); }
    const uint32_t v = GoneThrough(a[1]);
    if (!v) { return false; }
    Before(out);
    const uint32_t p = Pattern(to), b = p ? Block(a[2]) : 0;
    if (!b) { return false; }
    out.push_back(App("for-each", {ToT(p), v, b}));
    return true;
  }
  uint32_t StepBy(uint32_t to, double by) {
    for (const char* f : {"loose-", "kinded-", "wrapping-", "open-"}) { const std::string o = by == 1 && t.said.contains(C("loose-count-up")) ? "loose-count-up" : std::string(f) + (by > 0 ? "sum-of" : "difference-of"); if (t.said.contains(C(o))) { return App("change-by", {C(o), to, NumT(std::to_string(int64_t(std::fabs(by))))}); } }
    return 0;
  }
  uint32_t ToT(uint32_t p) const { return declares && !styped && !ttyped ? App("declare", {p, App("constant", {C("any-kind")})}) : p; }
  uint32_t GoneThrough(uint32_t x) {  //what a loop goes along
    const Seen k = KindAt(x);
    const uint32_t v = Ex(x);
    if (v && k.Only("m") && sn.lenient != tn.lenient) { return sn.lenient ? Say("pairs-of", {v}, {}) : Say("through-keys", {v}, {}); }
    return v;
  }
  bool Along(uint32_t to, const Vec& a, Out& out) {  //a list by its places, where that's the only way
    uint32_t list = a[1], i = 0;
    const Vec c = A(a[1]);
    if (Is(a[1], "call") && c.size() == 2 && Made(Raw(c[0])) == "numbered" && Is(to, "fixed-list-of") && A(to).size() == 2) { i = A(to)[0]; to = A(to)[1]; list = c[1]; }
    const Seen k = KindAt(list);
    if (!Name(list) || !Name(to) || !k.Only("lx") || !k.of) { return No("going through " + KindSaid(k) + " has nothing like it in " + t.name); }
    const uint32_t n = i ? i : N(Fresh("i")), end = CountT(list), ty = KindTerm(*k.of);
    kin[n].ks = "w";
    if (!end || !ty) { return false; }
    const uint32_t q = Say("less-than", {n, end}, {}), b = Block(a[2]);
    if (!q || !b) { return false; }
    Vec d{App("declare", {to, ty, App("element-of", {list, n})})};
    for (uint32_t y : A(b)) { d.push_back(y); }
    out.push_back(App("for-loop", {App("declare", {n, KindTerm(kin[n]), NumT("0")}), q, StepBy(n, 1), App("block-of", d)}));
    return true;
  }
  bool Choose(const Vec& a, Out& out) {
    //what's done from each place on, to where it stops: if, else if, else
    struct Way1 { Vec vs; bool other = false; Vec todo; };
    std::vector<Way1> ws;
    const std::string as = styped && ttyped && t.said.contains(C("choose-by-number")) ? "choose-by-number" : t.said.contains(C("choose-by-value")) ? "choose-by-value" : "";
    const bool same = !as.empty();
    uint32_t v = Ex(a[0]);
    if (!v) { return false; }
    if (same) {
      Before(out);
      Vec b{v};
      for (size_t i = 1; i < a.size(); i++) {
        if (Is(a[i], "from-here")) { const uint32_t y = Ex(A(a[i])[0]); if (!y) { return false; } b.push_back(App("from-here", {y})); }
        else if (Is(a[i], "from-here-otherwise") || Is(a[i], "stop-choosing")) { b.push_back(a[i]); }
        else { Out o; if (!Step(a[i], o)) { return false; } b.insert(b.end(), o.begin(), o.end()); }
      }
      out.push_back(App(as, b));
      return true;
    }
    if (!Simple(v)) { const std::string n = Fresh("which"); pre.push_back(App("declare", {N(n), C("any-kind"), v})); kin[N(n)] = Kin(v); v = N(n); }
    Before(out);
    bool label = true;
    for (size_t i = 1; i < a.size(); i++) {
      const bool here = Is(a[i], "from-here"), other = Is(a[i], "from-here-otherwise");
      if (here || other) { if (!label || ws.empty()) { ws.push_back({}); } label = true; if (other) { ws.back().other = true; } else { ws.back().vs.push_back(A(a[i])[0]); } }
      else { label = false; if (ws.empty()) { return No("something before the first choice"); } ws.back().todo.push_back(a[i]); }
    }
    std::vector<Vec> all(ws.size());
    for (size_t i = 0; i < ws.size(); i++) {  //falls into the next till it stops
      bool stop = false;
      for (size_t j = i; j < ws.size() && !stop; j++) {
        for (uint32_t y : ws[j].todo) {
          if (Is(y, "stop-choosing")) { stop = true; break; }
          if (Stops(y)) {  //if (x) break; what's after it, if it isn't
            const Vec q = A(y);
            if (!Is(y, "if-then") || q.size() > 2 || !(Is(q[1], "stop-choosing") || (Is(q[1], "block-of") && A(q[1]).size() == 1 && Is(A(q[1])[0], "stop-choosing")))) { return No("a choice left in the middle isn't said another way yet"); }
            Vec rest;
            bool end = false;
            for (size_t m = j; m < ws.size() && !end; m++) { bool on = m != j; for (uint32_t z : ws[m].todo) { if (!on) { on = z == y; continue; } if (Is(z, "stop-choosing")) { end = true; break; } if (Stops(z)) { return No("a choice left in the middle isn't said another way yet"); } rest.push_back(z); } }
            all[i].push_back(App("if-then", {App("not-true", {q[0]}), App("block-of", rest)}));
            stop = true;
            break;
          }
          all[i].push_back(y);
          if (Is(y, "give-back") || Is(y, "throw-error")) { stop = true; break; }
        }
      }
    }
    uint32_t tree_ = 0;
    int other = -1;
    for (size_t i = 0; i < ws.size(); i++) { if (ws[i].other) { other = int(i); } }
    if (other >= 0 && !all[other].empty()) { tree_ = Block(App("block-of", all[other])); if (!tree_) { return false; } if (Is(A(tree_).back(), "do-nothing")) { tree_ = 0; } }
    for (int i = int(ws.size()) - 1; i >= 0; i--) {
      if (i == other) { continue; }
      uint32_t q = 0;
      for (uint32_t y : ws[i].vs) { const uint32_t e = Say("equal-to", {v, Ex(y)}, {}); if (!e) { return false; } q = q ? App("either-true", {q, e}) : e; }
      const uint32_t b = Block(App("block-of", all[i]));
      if (!b) { return false; }
      tree_ = App("if-then", tree_ ? Vec{q, b, tree_} : Vec{q, b});
    }
    if (tree_) { if (Is(tree_, "block-of")) { for (uint32_t y : A(tree_)) { out.push_back(y); } } else { out.push_back(tree_); } }
    return true;
  }
  static bool Stops(uint32_t x) { if (Is(x, "stop-choosing")) { return true; } if (Is(x, "choose-by-number") || Is(x, "choose-by-value") || Is(x, "while-loop") || Is(x, "for-loop") || Is(x, "do-then-while") || Is(x, "for-each")) { return false; } for (uint32_t y : A(x)) { if (Stops(y)) { return true; } } return false; }

  /******************** ERRORS CAUGHT ***********************/
  bool Try(const Vec& a, Out& out) {
    if (ttyped) { return No("nothing is caught in " + t.name); }
    const bool kinds = t.said.contains(C("when-kind-caught"));
    Vec b{Block(a[0])};
    if (!b[0]) { return false; }
    Vec ks;
    uint32_t last = 0;
    for (size_t i = 1; i < a.size(); i++) {
      const Vec c = A(a[i]);
      const uint32_t was = caught;
      if (Is(a[i], "finally-do")) { last = Block(c[0]); if (!last) { return false; } continue; }
      if (Is(a[i], "when-all-went")) { return No("what's done when nothing went wrong isn't said in " + t.name + " yet"); }
      if (Is(a[i], "when-caught") && kinds) {
        const bool any = Is(c[0], "any-kind");
        caught = any ? 0 : c[0];
        const uint32_t d = Block(c[1]);
        caught = was;
        if (!d || (!any && !Name(c[0]))) { return false; }
        ks.push_back(any ? App("when-kind-caught", {N("Exception"), C("nameless"), d}) : App("when-kind-caught", {N("Exception"), c[0], d}));
        continue;
      }
      if (kinds) { return No("one language's way of catching is the other's already"); }
      ks.push_back(a[i]);
    }
    if (!kinds && !ks.empty()) {  //each kind asked about, in one that catches all
      uint32_t name = 0, tree_ = 0;
      for (uint32_t k : ks) { const Vec c = A(k); if (Is(k, "when-kind-caught") && Name(c[1])) { name = c[1]; } }
      const uint32_t e = name ? name : N(Fresh("e"));
      const uint32_t was = caught;
      caught = e;
      tree_ = App("block-of", {App("throw-error", {e})});
      for (int i = int(ks.size()) - 1; i >= 0; i--) {
        const Vec c = A(ks[i]);
        const uint32_t from = Is(ks[i], "when-caught") ? c[1] : c[2];
        const uint32_t d = Block(Is(ks[i], "when-kind-caught") && Name(c[1]) && c[1] != e ? Put(from, c[1], e) : from);
        if (!d) { return false; }
        const std::string n = Is(ks[i], "when-caught") ? "" : Raw(c[0]);
        if (n.empty() || n == "Exception" || n == "BaseException") { if (Is(ks[i], "when-kind-caught") && n.empty()) { return No("several kinds caught at once aren't said yet"); } tree_ = d; continue; }
        const uint32_t kind = classes.contains(n) ? N(n) : KindT(n);
        if (!kind) { return false; }
        tree_ = App("if-then", {App("is-made-by", {e, kind}), d, tree_});
      }
      caught = was;
      ks = {App("when-caught", {Mentions(tree_, e) ? e : C("any-kind"), Is(tree_, "block-of") ? tree_ : App("block-of", {tree_})})};
    }
    b.insert(b.end(), ks.begin(), ks.end());
    if (last) { b.push_back(App("finally-do", {last})); }
    out.push_back(App("try-and-catch", b));
    return true;
  }

  /******************** ROOM ***********************/
  /* A list in a language whose arrays can't grow: an array of the most it ever held, and beside it how many it holds, where
     that isn't always the same */
  bool Room(uint32_t list, const Seen& k) const { return k.least != k.count || Called(whole_, list) || params.contains(list); }
  std::set<uint32_t> params;
  std::map<uint32_t, uint32_t> counts;
  uint32_t CountOf(uint32_t list) { auto& c = counts[list]; if (!c) { c = N(Fresh(Raw(list) + "_count")); kin[c].ks = "w"; } return c; }
  uint32_t CountT(uint32_t list) { const Seen k = KindAt(list); if (!Name(list) || !k.Only("lx")) { return 0; } return Room(list, k) ? CountOf(list) : NumT(std::to_string(k.count)); }
  bool DeclareTyped(uint32_t n, Seen k, uint32_t was, uint32_t v, Out& out) {
    if (k.ks.empty() && was) { k = KindAt(was); }
    if (!k.Only("lx") || k.ks.empty()) {
      const uint32_t ty = KindTerm(k);
      if (!ty) { return false; }
      return Emit(App("declare", v ? Vec{n, ty, v} : Vec{n, ty}), out);
    }
    if (!was) { return No("a list with nothing in it to begin with"); }
    if (placed.contains({within, n})) { return No("a list made again under the same name isn't said in " + t.name + " yet"); }
    placed.insert({within, n});
    Seen room = k;
    if (Called(whole_, n)) { room.count++; }
    const uint32_t ty = KindTerm(room);
    if (!ty) { return false; }
    const bool counted = Room(n, k);
    if (counted) { CountOf(n); }
    auto count = [&](uint32_t c) { return !counted || Emit(App("declare", {CountOf(n), KindTerm(kin[CountOf(n)]), c}), out); };
    if (Is(was, "list-of") || Is(was, "fixed-list-of")) {
      Vec b;
      for (uint32_t y : A(was)) { if (Is(y, "all-of") || Is(y, "list-of")) { return No("a list with lists in it isn't said in " + t.name + " yet"); } b.push_back(Ex(y)); if (!b.back()) { return false; } }
      return Emit(App("declare", b.empty() ? Vec{n, ty} : Vec{n, ty, App("list-of", b)}), out) && count(NumT(std::to_string(b.size())));
    }
    //[0] * n, new Array(n).fill(0): each set
    uint32_t each = 0, many = 0;
    if (const Vec a = A(was); a.size() == 2 && Is(was, "open-product-of")) { for (int i = 0; i < 2; i++) { if (Is(a[i], "list-of") && A(a[i]).size() == 1) { each = A(a[i])[0]; many = a[1 - i]; } } }
    if (const Vec a = A(was); Is(was, "call") && a.size() == 2 && Is(a[0], "member-of")) { const Vec m = A(a[0]), f = A(m[0]); if (Raw(m[1]) == "fill" && (Is(m[0], "make-new") || Is(m[0], "call")) && f.size() == 2) { each = a[1]; many = f[1]; } }
    const uint32_t i = N(Fresh("i"));
    kin[i].ks = "w";
    kin[i].never = true;
    if (each) {
      const uint32_t e = Ex(each), m = Ex(many);
      if (!e || !m || !Emit(App("declare", {n, ty}), out) || !count(m)) { return false; }
      const uint32_t end = counted ? CountOf(n) : m;
      out.push_back(App("for-loop", {App("declare", {i, KindTerm(kin[i]), NumT("0")}), Say("less-than", {i, end}, {}), StepBy(i, 1), App("block-of", {App("set-to", {App("element-of", {n, i}), e})})}));
      return true;
    }
    if (Is(was, "list-through")) {  //put in one at a time
      const Vec a = A(was);
      if (a.size() < 2 || !Is(a[1], "going-through")) { return No("such a list isn't said in " + t.name + " yet"); }
      if (!Emit(App("declare", {n, ty}), out)) { return false; }
      if (!counted) { counts[n] = 0; }
      if (!Emit(App("declare", {CountOf(n), KindTerm(kin[CountOf(n)]), NumT("0")}), out)) { return false; }
      const uint32_t c = CountOf(n);
      into = {n, c};
      uint32_t in = App("into-room", {a[0]});
      for (size_t j = a.size() - 1; j >= 1; j--) { const Vec g = A(a[j]); in = Is(a[j], "where-so") ? App("if-then", {g[0], App("block-of", {in})}) : App("for-each", {g[0], g[1], App("block-of", {in})}); }
      return Step(in, out);
    }
    return No("such a list isn't said in " + t.name + " yet");
  }
  std::pair<uint32_t, uint32_t> into;
  std::set<std::pair<uint32_t, uint32_t>> placed;
  bool Last(uint32_t list, uint32_t v, Out& out) { const uint32_t c = CountOf(list); return v && Emit(App("set-to", {App("element-of", {list, c}), v}), out) && Emit(StepBy(c, 1), out); }
  bool Grow(const Vec& a, Out& out) {
    const Vec m = A(a[0]);
    const Seen k = KindAt(m[0]);
    const auto w = sn.methods.find(LibKind(k));
    const std::string does = w != sn.methods.end() && w->second.contains(Raw(m[1])) ? w->second.at(Raw(m[1])) : "";
    if (!Name(m[0]) || !k.Only("l")) { return No("what " + Raw(m[1]) + " does to " + KindSaid(k) + " isn't said in " + t.name + " yet"); }
    if (does == "add-last" && a.size() == 2) { return Last(m[0], Ex(a[1]), out); }
    if (does == "take-last" && a.size() == 1) { return Emit(StepBy(CountOf(m[0]), -1), out); }
    return No("what " + Raw(m[1]) + " does to a list isn't said in " + t.name + " yet");
  }

  /******************** FUNCTIONS AND KINDS OF THE PROGRAM'S OWN ***********************/
  uint32_t Body(uint32_t body, const Vec& ps) {  //translated, its names told of or not
    const uint32_t was = whole_;
    whole_ = body;
    uint32_t b = Block(body);
    whole_ = was;
    if (!b) { return 0; }
    std::set<std::string> known;
    for (uint32_t p : ps) { if (!A(p).empty()) { known.insert(Raw(A(p)[0])); } }
    Vec v = A(b);
    if (declares && !styped && !s.rules.contains("names are a block's")) { Placed(v, known, body); }
    if (!declares) { Untold(v, body); }
    return Blocked(v);
  }
  bool Define(uint32_t x, const Vec& a, Out& out) {
    const uint32_t body = a[3], was = within;
    const Seen was0 = back;
    const auto params0 = params;
    Vec ps;
    within = body;
    back = {};
    bool ok = true;
    if (ttyped) {
      if (was) { return No("a function inside another has nothing like it in " + t.name); }
      for (uint32_t p : A(a[2])) {
        const Vec q = A(p);
        if (!Is(p, "parameter") || !Name(q[0])) { within = was; return No(t.name + " has no way to say " + Ways::Key(Head(p))); }
        const Seen k = KindAt(q[0]);
        if (!styped && k.ks.empty()) { within = was; return No("what " + Raw(a[0]) + " is given isn't known: nothing calls it"); }
        const uint32_t ty = styped ? ParamTyped(q[1]) : KindTerm(k, true);
        if (!ty) { within = was; return false; }
        ps.push_back(App("parameter", {q[0], ty}));
        if (!styped && k.Only("lx")) { params.insert(q[0]); ps.push_back(App("parameter", {CountOf(q[0]), KindTerm(kin[CountOf(q[0])])})); }
      }
      if (!styped) { for (uint32_t g : gives[body]) { if (g) { back.Join(KindAt(g)); } } }
    }
    else { ok = Params(a[2], ps); if (styped) { back = KindOfType(a[1]); } }
    const uint32_t b = ok ? Body(body, ps) : 0;
    uint32_t ty = C("any-kind");
    if (ttyped) { ty = styped ? Retyped(a[1]) : back.ks.empty() || back.Only("nu") ? C("no-value") : KindTerm(back, true); if (ty && back.Only("lx")) { ty = No("a list can't be given back in " + t.name); } }
    within = was;
    back = was0;
    params = params0;
    if (!b || !ty) { return false; }
    const bool gen = (Is(x, "define-generator") || Yields(body)) && t.said.contains(C("define-generator"));
    if (was && t.rules.contains("names are a block's") && selfname && Mentions(b, C("this-thing"))) { return Emit(App("declare", {a[0], App("constant", {C("any-kind")}), App("function-of", {App("takes", ps), b})}), out); }
    out.push_back(App(gen ? "define-generator" : "define-function", {a[0], ty, App("takes", ps), b}));
    return true;
  }
  uint32_t ParamTyped(uint32_t ty) { if (Is(ty, "array-of")) { const uint32_t e = Retyped(A(ty)[0]); return e ? App("pointer-to", {e}) : 0; } return Retyped(ty); }
  static bool Yields(uint32_t x) { if (Is(x, "give-out") || Is(x, "give-out-all")) { return true; } if (Is(x, "define-function") || Is(x, "function-of")) { return false; } for (uint32_t y : A(x)) { if (Yields(y)) { return true; } } return false; }
  bool Struct(const std::string& n, const Vec& ms, Out& out) {
    Vec set, start;
    const bool inside = t.said.contains(C("member-starts"));
    const uint32_t self = N("self");
    for (uint32_t m : ms) {
      const uint32_t z = Zero(KindOfType2(A(m)[1]));
      if (!z) { return false; }
      if (inside) { set.push_back(App("member-starts", {A(m)[0], z})); } else { set.push_back(App("set-to", {App("member-of", {self, A(m)[0]}), z})); }
    }
    if (inside) { set.insert(set.begin(), N(n)); out.push_back(App("define-class", set)); }
    else { out.push_back(App("define-class", {N(n), App("block-of", {App("define-function", {N(tn.roles.at("start")), C("any-kind"), App("takes", {App("parameter", {self, C("any-kind")})}), Blocked(set)})})})); }
    return true;
  }
  Seen KindOfType2(uint32_t ty) const { Seen k = KindOfType(ty); if (Is(ty, "array-of") && A(ty).size() > 1 && Num(A(ty)[1])) { k.count = k.least = std::atoll(Raw(A(ty)[1]).c_str()); } return k; }
  bool Class(const Vec& a, Out& out) {
    if (ttyped) { return No("a kind with doings of its own has nothing like it in " + t.name); }
    const bool given = sn.lenient;  //this is said; else each is given its object
    uint32_t base = 0;
    Vec ms;
    for (size_t i = 1; i < a.size(); i++) { if (Is(a[i], "under-kinds")) { const Vec b = A(a[i]); if (b.size() > 1) { return No("a kind under several isn't said yet"); } if (!b.empty()) { base = Name(b[0]) && classes.contains(Raw(b[0])) ? b[0] : KindT(Undotted(b[0])); if (!base) { return false; } } } else if (Is(a[i], "block-of")) { for (uint32_t y : A(a[i])) { ms.push_back(y); } } else { ms.push_back(a[i]); } }
    const bool in = t.rules.contains("a method is given its object");
    Vec made, fields;
    const uint32_t self = N(used.contains("self") && !in ? "self" : "self");
    uint32_t start = 0;
    auto method = [&](uint32_t name, uint32_t takes, uint32_t body, const std::string& as) -> bool {  //as: whether it's given its object
      Vec ps = A(takes);
      const uint32_t was = selfname, w = within;
      if (as != "kind's") {
        if (given) { selfname = 0; thisas = self; }
        else { if (ps.empty()) { return No("a method that isn't given its object"); } selfname = A(ps[0])[0]; ps.erase(ps.begin()); }
      }
      Vec qs;
      within = body;
      bool ok = Params(App("takes", ps), qs);
      if (in && as != "kind's") { qs.insert(qs.begin(), App("parameter", {self, C("any-kind")})); }
      uint32_t b = ok ? Body(body, qs) : 0;
      within = w;
      selfname = was;
      if (b && in && given) { b = Put(b, C("this-thing"), self); }
      if (!b) { return false; }
      const uint32_t n = N(RoleT(Raw(name)));
      if (as == "read") { made.push_back(in ? App("read-by", {n, App("takes", qs), b}) : App("read-by", {n, b})); return true; }
      if (as == "set") { made.push_back(in ? App("set-by", {n, n, App("takes", qs), b}) : App("set-by", {n, App("takes", qs), b})); return true; }
      if (as == "kind's") { made.push_back(App("kinds-method", {n, App("takes", qs), b})); return true; }
      if (Raw(name) == sn.roles.at("start")) { start = uint32_t(made.size()) + 1; }
      const bool gen = Yields(body);
      made.push_back(in ? App("define-function", {n, C("any-kind"), App("takes", qs), b}) : App(gen ? "generating-method" : "method-of", {n, App("takes", qs), b}));
      return true;
    };
    for (uint32_t m : ms) {
      const Vec q = A(m);
      if (Is(m, "do-nothing") || Text(m)) { continue; }
      if (Is(m, "method-of") || Is(m, "generating-method")) { if (!method(q[0], q[1], q[2], "")) { return false; } }
      else if (Is(m, "define-function")) { if (!method(q[0], q[2], q[3], "")) { return false; } }
      else if (Is(m, "read-by")) { if (!(q.size() > 2 ? method(q[0], q[1], q[2], "read") : method(q[0], App("takes", {}), q[1], "read"))) { return false; } }
      else if (Is(m, "set-by")) { if (!(q.size() > 3 ? method(q[1], q[2], q[3], "set") : method(q[0], q[1], q[2], "set"))) { return false; } }
      else if (Is(m, "kinds-method")) { if (!method(q[0], q[1], q[2], "kind's")) { return false; } }
      else if (Is(m, "member-starts")) { const uint32_t v = q.size() > 1 ? Ex(q[1]) : C("nowhere"); if (!v) { return false; } if (in) { fields.push_back(App("set-to", {App("member-of", {self, q[0]}), v})); } else { made.push_back(App("member-starts", {q[0], v})); } }
      else if (Is(m, "kinds-member") || Is(m, "set-to")) { const uint32_t v = Ex(q[1]); if (!v || !Name(q[0])) { return false; } made.push_back(in ? App("set-to", {q[0], v}) : App("kinds-member", {q[0], v})); }
      else { return No("part of a kind isn't said another way yet: " + Ways::Key(Head(m))); }
    }
    if (!fields.empty()) {  //what each starts with
      if (start) {
        const Vec q = A(made[start - 1]);
        Vec b = A(q.back());
        const bool above = !b.empty() && Is(b[0], "start-above");
        b.insert(b.begin() + above, fields.begin(), fields.end());
        Vec r(q.begin(), q.end() - 1);
        r.push_back(App("block-of", b));
        made[start - 1] = MkApp(Head(made[start - 1]), r);
      }
      else {
        const uint32_t more = N("given");
        Vec ps{App("parameter", {self, C("any-kind")})}, b = fields;
        if (base) { ps.push_back(App("rest-parameter", {more})); b.insert(b.begin(), App("start-above", {App("all-of", {more})})); }
        made.insert(made.begin(), App("define-function", {N(tn.roles.at("start")), C("any-kind"), App("takes", ps), App("block-of", b)}));
      }
    }
    Vec all{a[0]};
    if (base) { all.push_back(App("under-kinds", {base})); }
    if (in) { all.push_back(Blocked(made)); } else { all.insert(all.end(), made.begin(), made.end()); }
    out.push_back(App("define-class", all));
    return true;
  }
  uint32_t thisas = 0;

  /******************** NAMES TOLD OF, OR NOT ***********************/
  static bool First(uint32_t x, uint32_t n) { return Is(x, "set-to") && A(x)[0] == n && !Mentions(A(x)[1], n); }
  //Every name set in it is told of where it's first set, if everything it's in is there too; else before that
  void Placed(Vec& v, const std::set<std::string>& known, uint32_t body) {
    std::vector<uint32_t> names;
    std::function<void(uint32_t)> f = [&](uint32_t x) {
      const Vec a = A(x);
      if (Is(x, "define-function") || Is(x, "define-generator") || Is(x, "function-of") || Is(x, "define-class")) { return; }
      auto add = [&](uint32_t y) { std::function<void(uint32_t)> g = [&](uint32_t z) { if (Name(z)) { if (std::ranges::find(names, z) == names.end()) { names.push_back(z); } } else if (Is(z, "list-of") || Is(z, "fixed-list-of") || Is(z, "all-of")) { for (uint32_t w : A(z)) { g(w); } } }; g(y); };
      if (Is(x, "set-to")) { add(a[0]); }
      if (Is(x, "change-by")) { add(a[1]); }
      for (uint32_t y : a) { f(y); }
    };
    std::set<uint32_t> told;
    std::function<void(uint32_t)> d = [&](uint32_t x) { if (Is(x, "declare")) { std::function<void(uint32_t)> g = [&](uint32_t z) { if (Name(z)) { told.insert(z); } else { for (uint32_t w : A(z)) { g(w); } } }; g(A(x)[0]); } for (uint32_t y : A(x)) { d(y); } };
    for (uint32_t x : v) { f(x); d(x); }
    for (uint32_t n : names) {
      if (known.contains(Raw(n)) || (told.contains(n) && !shared.contains(Raw(n)))) { continue; }
      const Var o = Of(body, Raw(n));
      if (o.first != body && own.contains(o.first) && own.at(o.first).contains(Raw(n))) { continue; }
      if (told.contains(n)) { continue; }
      Place(v, n);
    }
  }
  std::set<std::string> shared;   //names outside every function that functions know too
  uint32_t TellOf(uint32_t n, uint32_t v) {
    if (!ttyped) { return App("declare", v ? Vec{n, C("any-kind"), v} : Vec{n, C("any-kind")}); }
    Seen k = KindAt(n);
    if (k.ks.empty()) { k = v ? Kin(v) : k; }
    const uint32_t ty = KindTerm(k);
    if (!ty) { return 0; }
    return App("declare", v ? Vec{n, ty, v} : Vec{n, ty});
  }
  void Place(Vec& v, uint32_t n) {
    const uint32_t f = C("define-function"), g = C("define-generator");
    int in = 0, at = -1;
    bool fn = false;
    for (size_t i = 0; i < v.size(); i++) { if (!Mentions(v[i], n)) { continue; } if (Head(v[i]) == f || Head(v[i]) == g) { fn = true; continue; } if (at < 0) { at = int(i); } in++; }
    if (at < 0) { return; }
    const uint32_t x = v[at];
    if (First(x, n)) { const uint32_t y = TellOf(n, A(x)[1]); if (y) { v[at] = y; } return; }
    if (Is(x, "set-to") && (Is(A(x)[0], "list-of")) && !Mentions(A(x)[1], n) && std::ranges::all_of(A(A(x)[0]), [&](uint32_t y) { return Name(y) && !std::ranges::any_of(v.begin(), v.begin() + at, [&](uint32_t z) { return Mentions(z, y); }) && !toldnow.contains(y); })) {
      v[at] = App("declare", {A(x)[0], C("any-kind"), A(x)[1]});
      for (uint32_t y : A(A(x)[0])) { toldnow.insert(y); }
      return;
    }
    if (toldnow.contains(n)) { return; }
    if (in == 1 && !fn) {  //all of it in one place inside
      const Vec a = A(x);
      int where = -1;
      for (size_t i = 0; i < a.size(); i++) { if (Mentions(a[i], n)) { where = where == -1 ? int(i) : -2; } }
      if (where >= 0 && Is(a[where], "block-of")) {
        Vec b = A(a[where]);
        const auto it = std::ranges::find_if(b, [&](uint32_t y) { return Mentions(y, n); });
        const bool loop = Is(x, "while-loop") || Is(x, "for-loop") || Is(x, "for-each") || Is(x, "do-then-while");
        if (!loop || First(*it, n) || (Is(*it, "set-to") && !Mentions(A(*it)[1], n))) {
          Place(b, n);
          Vec c = a;
          c[where] = App("block-of", b);
          v[at] = MkApp(Head(x), c);
          return;
        }
      }
      if (Is(x, "for-loop") && First(a[0], n)) { Vec c = a; c[0] = TellOf(n, A(a[0])[1]); if (c[0]) { v[at] = MkApp(Head(x), c); } return; }
      if (Is(x, "if-then") && where == 2 && Is(a[2], "if-then")) { Vec b{a[2]}; Place(b, n); if (b.size() == 1) { Vec c = a; c[2] = b[0]; v[at] = MkApp(Head(x), c); return; } }
    }
    if (const uint32_t y = TellOf(n, 0)) { v.insert(v.begin() + at, y); }
  }
  std::set<uint32_t> toldnow;
  //Set, not told of; what's kept outside and set in it is said to be
  void Untold(Vec& v, uint32_t body) {
    std::set<std::string> all, round_;
    std::function<uint32_t(uint32_t)> f = [&](uint32_t x) -> uint32_t {
      Vec a = A(x);
      if (a.empty()) { return x; }
      if (Is(x, "define-function") || Is(x, "define-class")) { return x; }
      auto set = [&](uint32_t n) { std::function<void(uint32_t)> g = [&](uint32_t z) { if (Name(z)) { const Var o = Of(body, Raw(z)); if (body && o.first != body && own.contains(o.first) && own.at(o.first).contains(Raw(z))) { (o.first ? round_ : all).insert(Raw(z)); } } else if (Is(z, "fixed-list-of") || Is(z, "all-of")) { for (uint32_t w : A(z)) { g(w); } } }; g(n); };
      if (Is(x, "function-of")) { return MkApp(Head(x), {a[0], f(a[1])}); }
      if (Is(x, "declare")) { return a.size() > 2 ? App("set-to", {a[0], f(a[2])}) : styped ? C("do-nothing") : App("set-to", {a[0], C("nowhere")}); }
      if (Is(x, "declare-all")) { for (uint32_t& y : a) { y = f(y); } return App("block-of", a); }
      if (Is(x, "set-to") || Is(x, "for-each")) { set(a[0]); }
      if (Is(x, "change-by")) { set(a[1]); }
      for (uint32_t& y : a) { y = f(y); }
      if (Is(x, "block-of")) { return Flat(a); }
      return MkApp(Head(x), a);
    };
    for (uint32_t& x : v) { x = f(x); }
    v = A(Flat(v));
    if (!round_.empty()) { Vec n; for (const auto& r : round_) { n.push_back(N(r)); } v.insert(v.begin(), App("names-from-round", n)); }
    if (!all.empty()) { Vec n; for (const auto& r : all) { n.push_back(N(r)); } v.insert(v.begin(), App("names-of-all", n)); }
  }
  uint32_t Flat(const Vec& a) const { Vec b; for (uint32_t y : a) { if (Is(y, "do-nothing")) { continue; } if (Is(y, "block-of")) { const Vec c = A(Flat(A(y))); for (uint32_t z : c) { if (!Is(z, "do-nothing")) { b.push_back(z); } } } else { b.push_back(y); } } return Blocked(b); }
  bool Taken(const std::string& n) const {
    if (t.words.contains(n) || tn.modules.contains(n) || tn.functions.contains(n) || tn.constants.contains(n)) { return true; }
    if (std::ranges::any_of(tn.kinds, [&](const auto& k) { return k.name == n; })) { return !classes.contains(n) || true; }
    return t.rules.contains("starts at main") && (!t.HeaderOf(n).empty() || (n == "main" && !s.rules.contains("starts at main")));
  }

  /******************** NAMES APART ***********************/
  /* Where names are a function's, a block's own that hides another is called something else; so is a name that's a word of the
     other language. What a function keeps between calls becomes one of the program's */
  struct Scope { std::map<std::string, std::string> as; bool fn = false; };
  std::vector<Scope> env;
  Vec statics;
  std::string fnname;
  uint32_t Renamed(uint32_t x) {
    if (Name(x)) { for (int i = int(env.size()) - 1; i >= 0; i--) { if (const auto it = env[i].as.find(Raw(x)); it != env[i].as.end()) { return N(it->second); } } return x; }
    Vec a = A(x);
    if (a.empty()) { return x; }
    const std::string h = Ways::Key(Head(x));
    auto bind = [&](uint32_t n, bool always = false) -> uint32_t {
      const std::string r = Raw(n);
      bool hides = always;
      if (t.rules.contains("names are a function's")) { for (int i = int(env.size()) - 1; i >= 0 && !hides; i--) { hides = env[i].as.contains(r) && (i > 0 || env.size() == 1); if (env[i].fn) { break; } } }
      const std::string m = hides ? Fresh(r) : Taken(r) ? Fresh(r + "_") : r;
      env.back().as[r] = m;
      return N(m);
    };
    std::function<uint32_t(uint32_t)> parts = [&](uint32_t y) -> uint32_t { if (Name(y)) { return bind(y); } Vec b = A(y); if (b.empty()) { return y; } if (Is(y, "named-pair")) { return App("named-pair", {b[0], parts(b[1])}); } if (Is(y, "or-else")) { return App("or-else", {parts(b[0]), Renamed(b[1])}); } for (uint32_t& z : b) { z = parts(z); } return MkApp(Head(y), b); };
    auto inside = [&](auto&& f) { env.push_back({}); const uint32_t y = f(); env.pop_back(); return y; };
    if (h == "block-of" || h == "for-loop" || h == "for-each" || h == "for-each-name") {
      return inside([&] { if (h.starts_with("for-each")) { a[1] = Renamed(a[1]); a[0] = Renamed(a[0]); a[2] = Renamed(a[2]); } else { if (h == "block-of") { for (uint32_t y : a) { if (Is(y, "define-function")) { bind(A(y)[0]); } } } for (uint32_t& y : a) { y = Renamed(y); } } return MkApp(Head(x), a); });
    }
    if (h == "declare" || h == "declare-for-function") { if (a.size() > 2) { a[2] = Renamed(a[2]); } a[1] = Types(a[1]); a[0] = env.size() == 1 && Name(a[0]) && env[0].as.contains(Raw(a[0])) ? Renamed(a[0]) : parts(a[0]); return MkApp(Head(x), a); }
    if (h == "kept" && env.size() > 1 && Is(a[0], "declare")) {
      Vec d = A(a[0]);
      const std::string was = Raw(d[0]), m = Fresh(fnname + "_" + was);
      env.back().as[was] = m;
      if (d.size() > 2) { d[2] = Renamed(d[2]); }
      d[0] = N(m);
      statics.push_back(App("declare", d));
      return C("do-nothing");
    }
    if (h == "kept") { return Renamed(a[0]); }
    if (h == "define-function" || h == "define-generator") {
      const uint32_t n = Renamed(a[0]);
      const std::string was = fnname;
      fnname = Raw(a[0]);
      env.push_back({{}, true});
      Vec ps;
      for (uint32_t p : A(a[2])) { Vec q = A(p); if (q.empty()) { ps.push_back(p); continue; } if (q.size() > 2) { q[2] = Renamed(q[2]); } q[0] = parts(q[0]); ps.push_back(MkApp(Head(p), q)); }
      Vec b = A(a[3]);
      if (Is(a[3], "block-of")) { for (uint32_t y : b) { if (Is(y, "define-function")) { bind(A(y)[0]); } } for (uint32_t& y : b) { y = Renamed(y); } }
      const uint32_t body = Is(a[3], "block-of") ? App("block-of", b) : Renamed(a[3]);
      env.pop_back();
      fnname = was;
      return MkApp(Head(x), {n, a[1], App("takes", ps), body});
    }
    if (h == "function-of" || h == "own-function-of" || h == "method-of" || h == "kinds-method" || h == "read-by" || h == "set-by" || h == "generating-method") {
      env.push_back({{}, true});
      const bool first = h != "function-of" && h != "own-function-of";
      for (size_t i = first; i < a.size(); i++) { if (Is(a[i], "takes")) { Vec ps; for (uint32_t p : A(a[i])) { Vec q = A(p); if (q.empty()) { ps.push_back(p); continue; } if (q.size() > 2) { q[2] = Renamed(q[2]); } q[0] = parts(q[0]); ps.push_back(MkApp(Head(p), q)); } a[i] = App("takes", ps); } else { a[i] = Renamed(a[i]); } }
      env.pop_back();
      return MkApp(Head(x), a);
    }
    if (h == "when-caught") { return inside([&] { a[0] = parts(a[0]); a[1] = Renamed(a[1]); return MkApp(Head(x), a); }); }
    if (h == "member-of" || h == "member-if-there") { a[0] = Renamed(a[0]); return MkApp(Head(x), a); }
    if (h == "member-starts" || h == "named-pair" || h == "kinds-member") { if (a.size() > 1) { a[1] = Renamed(a[1]); } return MkApp(Head(x), a); }
    if (h == "converted-to" || h == "size-of-kind") { if (a.size() > 1) { a[1] = Renamed(a[1]); } return MkApp(Head(x), a); }
    if (h == "define-struct" || h == "name-kind" || h == "define-numbers" || h == "declare-function" || h == "define-union" || h == "define-variant") { return x; }
    if (h == "define-class" || h == "class-of") { for (size_t i = 0; i < a.size(); i++) { if (Is(a[i], "block-of")) { Vec b = A(a[i]); for (uint32_t& y : b) { if (Is(y, "define-function")) { const uint32_t n = A(y)[0]; const uint32_t z = Renamed(y); Vec c = A(z); c[0] = n; y = MkApp(Head(z), c); } else if (Is(y, "set-to")) { y = App("set-to", {A(y)[0], Renamed(A(y)[1])}); } else { y = Renamed(y); } } a[i] = App("block-of", b); } else { a[i] = Renamed(a[i]); } } return MkApp(Head(x), a); }
    for (uint32_t& y : a) { y = Renamed(y); }
    return MkApp(Head(x), a);
  }
  uint32_t Types(uint32_t x) { return x; }

  /******************** THE WHOLE OF IT ***********************/
  bool Load(const std::string& d, uint32_t from, uint32_t to) {
    dir = d;
    lang = to;
    if (!s.Load(dir, from)) { return Fail(s.err); }
    if (!t.Load(dir, to)) { return Fail(t.err); }
    styped = !ToValues::Loose(from);
    ttyped = !ToValues::Loose(to);
    sn = ToValues::NamesOf(s);
    tn = ToValues::NamesOf(t);
    if (ttyped) { t.rules.insert("kinds are told"); }  //its typing, had from the tree
    declares = !t.rules.contains("names are a function's");
    inner = t.said;
    t.said.clear();  //what it says as such, not what's only part of something else it says
    auto heads = [&] { for (const auto& r : t.rows) { t.said.insert(Head(r.mean)); } };
    heads();
    if (!t.headmark.empty()) {  //which header each of its own doings is in
      const std::set<uint32_t> bare = t.said;
      std::vector<std::string> hs;
      for (const auto& [h, l] : t.libs) { if (!h.empty()) { hs.push_back(h); } }
      for (const std::string& h : hs) {
        const std::set<uint32_t> had = t.said;
        if (!t.Include(h)) { return Fail(t.err); }
        t.said = had;
        heads();
        for (uint32_t c : t.said) { if (!had.contains(c) && !bare.contains(c)) { headers.try_emplace(Ways::Key(c), h); } }
      }
      std::erase_if(t.said, [](uint32_t c) { return Is(c, "show"); });  //PROBLEM: print(x) is a call in C, though the row is had from above it
    }
    return true;
  }
  bool Observe(const Program& q) {
    if (styped) {
      ToMachine m(q, s);
      m.seen = &seen;
      return m.Make() || Fail(m.err);
    }
    ToValues m(q, s);
    m.watch = true;
    if (!m.Make()) { return Fail(m.err); }
    dyn::VM vm(m.code, m.names, dyn::Doings(), TRIED);
    vm.watched.resize(m.watched.size());
    const mach::Ran r = vm.Go();
    if (!r.ok) { return Fail("it stops before its end, and how it does isn't said another way: " + r.err); }
    for (size_t i = 0; i < m.watched.size(); i++) { if (!vm.watched[i].ks.empty()) { seen[m.watched[i]] = vm.watched[i]; } }
    return true;
  }
  bool Can(const std::string& does) const {  //has it a doing of its own that's this, by any name?
    auto in = [&](const auto& m) { return std::ranges::any_of(m, [&](const auto& x) { return std::ranges::any_of(x.second, [&](const auto& y) { return y.second == does; }); }); };
    return t.said.contains(C(does)) || does == "show-line" || does == "show-letter" || ways.of.contains(does) || in(tn.methods) || in(tn.properties) || std::ranges::any_of(tn.functions, [&](const auto& f) { return f.second == does; }) || std::ranges::any_of(tn.kinds, [&](const auto& w) { return w.made == does; });
  }
  uint32_t Go(const Program& p) {
    std::vector<CodeLang::Item> items;
    CodeLang::Defs macros;
    if (!s.Whole(p, items, macros)) { Fail(s.err); return 0; }
    Vec uses, prog;
    std::set<std::string> read;
    std::function<void(uint32_t)> libs = [&](uint32_t x) { if (Is(x, "use-library") && read.insert(Raw(A(x)[0])).second) { uses.push_back(x); } if (Is(x, "whole-program") || Is(x, "read-once")) { for (uint32_t y : A(x)) { libs(y); } } };
    libs(p.term);
    for (const auto& [f, x] : p.files) { libs(x); }
    //the library's own functions, where the other hasn't them
    std::set<std::string> had;
    std::vector<uint32_t> front;
    std::function<void(uint32_t)> calls = [&](uint32_t x) {
      const Vec a = A(x);
      if (Is(x, "call") && Name(a[0]) && s.given.contains(Raw(a[0])) && !(sn.functions.contains(Raw(a[0])) && Can(sn.functions.at(Raw(a[0])))) && !t.given.contains(Raw(a[0])) && !had.contains(Raw(a[0]))) {
        had.insert(Raw(a[0]));
        CodeLang c = s;
        const Program f = c.ReadText(s.given.at(Raw(a[0])));
        if (f.term) { for (uint32_t y : A(f.term)) { calls(y); front.push_back(y); } }
      }
      for (uint32_t y : a) { calls(y); }
    };
    for (const auto& i : items) { if (Is(i.term, "define-function")) { had.insert(Raw(A(i.term)[0])); } }
    for (const auto& i : items) { calls(i.term); }
    prog = front;
    for (const auto& i : items) { prog.push_back(i.term); }
    std::function<void(uint32_t)> all = [&](uint32_t x) { if (Name(x)) { used.insert(Raw(x)); } if (Is(x, "define-class")) { classes.insert(Raw(A(x)[0])); } for (uint32_t y : A(x)) { all(y); } };
    for (uint32_t x : prog) { all(x); }
    env.push_back({{}, true});
    for (uint32_t x : prog) {
      uint32_t y = Is(x, "kept") ? A(x)[0] : x;
      if (Is(y, "define-function") || Is(y, "define-generator")) { const std::string n = Raw(A(y)[0]); env[0].as[n] = Taken(n) ? Fresh(n + "_") : n; }
      if (Is(y, "declare") && Name(A(y)[0])) { const std::string n = Raw(A(y)[0]); env[0].as[n] = Taken(n) ? Fresh(n + "_") : n; }
      if (Is(y, "declare-all")) { for (uint32_t z : A(y)) { const std::string n = Raw(A(z)[0]); if (!n.empty()) { env[0].as[n] = Taken(n) ? Fresh(n + "_") : n; } } }
      if (Is(y, "define-class")) { const std::string n = Raw(A(y)[0]); if (Taken(n)) { classes.insert(env[0].as[n] = Fresh(n + "_")); } }
    }
    if (!styped && !s.rules.contains("names are a block's")) {  //set, never told of: every one that's a word of the other's
      std::function<void(uint32_t)> f = [&](uint32_t x) { const Vec a = A(x); auto n = [&](uint32_t y) { std::function<void(uint32_t)> g = [&](uint32_t z) { if (Name(z)) { if (Taken(Raw(z)) && !env[0].as.contains(Raw(z))) { env[0].as[Raw(z)] = Fresh(Raw(z) + "_"); } } else if (Is(z, "fixed-list-of") || Is(z, "all-of") || Is(z, "list-of")) { for (uint32_t w : A(z)) { g(w); } } }; g(y); }; if (Is(x, "set-to") || Is(x, "for-each") || Is(x, "going-through")) { n(a[0]); } if (Is(x, "set-each-to")) { for (size_t i = 1; i < a.size(); i++) { n(a[i]); } } if (Is(x, "when-kind-caught")) { n(a[1]); } for (uint32_t y : a) { f(y); } };
      for (uint32_t x : prog) { f(x); }
    }
    Vec named;
    for (uint32_t x : prog) { const size_t at = statics.size(); const uint32_t y = Renamed(x); for (size_t i = at; i < statics.size(); i++) { named.push_back(statics[i]); } named.push_back(y); }
    prog = named;
    Program q;
    q.lang = p.lang;
    q.from = p.from;
    { Vec b = uses; b.insert(b.end(), prog.begin(), prog.end()); q.term = App("whole-program", b); }
    if (!Observe(q)) { return 0; }
    //kinds told
    for (uint32_t x : prog) { Kinds(x); }
    const uint32_t term = App("whole-program", prog);
    Signs(term);
    for (const auto& [at, k] : seen) { if (!styped && k.Has('w') && k.most > 2147483647.0) { wide = true; } if (ttyped && !styped && k.Only("w") && k.most > 9.2e18) { Fail("its whole numbers go past what " + t.name + " can hold"); return 0; } }
    whole_ = term;
    return Assemble(prog, term);
  }
  void Kinds(uint32_t x) {
    if (Is(x, "name-kind") && A(x).size() > 1) { typed[Raw(A(x)[0])] = A(x)[1]; Kinds(A(x)[1]); }
    if (Is(x, "define-struct")) { Vec m = A(x); const std::string n = Raw(m[0]); m.erase(m.begin()); Vec flat; for (uint32_t y : m) { if (Is(y, "declare-all")) { for (uint32_t z : A(y)) { flat.push_back(z); } } else { flat.push_back(y); } } if (!n.empty()) { structs[n] = flat; } }
  }
  uint32_t Assemble(const Vec& prog, uint32_t term) {
    if (prog.empty()) { return 0; }
    Vec fns, top;
    bool main = false;
    std::vector<std::pair<bool, Vec>> parts;  //in order: a function, or steps
    for (uint32_t x : prog) {
      if (AsItIs(x)) { parts.push_back({s.rules.contains("starts at main") || Head(x) == C("define-function") || Head(x) == C("define-struct"), {x}}); if (Is(x, "define-function") && Raw(A(x)[0]) == "main") { main = true; } continue; }
      if (Is(x, "define-struct") || (Is(x, "name-kind") && A(x).size() > 1 && Is(A(x)[1], "define-struct"))) { if (ttyped) { const uint32_t e = Is(x, "define-struct") ? x : A(x)[1]; Vec b{A(e)[0]}; for (uint32_t m : structs[Raw(A(e)[0])]) { const uint32_t ty = Retyped(A(m)[1]); if (!ty) { return 0; } Vec q = A(m); q[1] = ty; b.push_back(MkApp(Head(m), q)); } if (!t.said.contains(C("define-struct"))) { No("structs aren't said in " + t.name); return 0; } parts.push_back({true, {App("define-struct", b)}}); continue; } const uint32_t d = Is(x, "define-struct") ? x : A(x)[1]; const std::string n = Raw(A(d)[0]); if (n.empty()) { No("a struct with no name isn't said yet"); return 0; } Vec o; if (!Struct(n, structs[n], o)) { return 0; } parts.push_back({true, o}); continue; }
      if (Is(x, "define-union") || Is(x, "define-variant")) { No("one place for several kinds has nothing like it in " + t.name); return 0; }
      if (Is(x, "define-numbers") || (Is(x, "name-kind") && A(x).size() > 1 && Is(A(x)[1], "define-numbers"))) {
        if (ttyped) { if (!styped || !t.said.contains(C("define-numbers"))) { No("numbers with names aren't said in " + t.name); return 0; } parts.push_back({true, {x}}); continue; }
        Vec o;
        uint32_t last = 0;
        int more = 0;
        for (uint32_t y : A(Is(x, "define-numbers") ? x : A(x)[1])) { const Vec n = A(y); if (!Is(y, "number-name")) { continue; } if (n.size() > 1) { last = Ex(n[1]); more = 0; } const uint32_t v = !last ? NumT(std::to_string(more)) : !more ? last : Num(last) ? NumT(std::to_string(std::atoll(Raw(last).c_str()) + more)) : Say("sum-of", {last, NumT(std::to_string(more))}, {}); more++; if (!v) { return 0; } o.push_back(App("declare", {n[0], t.said.contains(C("constant")) ? App("constant", {C("any-kind")}) : C("any-kind"), v})); }
        parts.push_back({false, o});
        continue;
      }
      if (Is(x, "name-kind") || Is(x, "declare-function") || Name(x)) { continue; }
      Vec o;
      if (Is(x, "define-function") && Raw(A(x)[0]) == "main" && s.rules.contains("starts at main")) { main = true; if (!A(A(x)[2]).empty()) { No("what main is given isn't said another way"); return 0; } }
      if (!Step(x, o)) { return 0; }
      parts.push_back({Is(x, "define-function") || Is(x, "define-generator") || Is(x, "define-class"), o});
    }
    //names functions know too
    for (const auto& [b, ns] : own) { (void)b; (void)ns; }
    if (const auto it = own.find(0); it != own.end()) { for (const std::string& n : it->second) { if (!defs.contains(n) && std::ranges::any_of(prog, [&](uint32_t x) { return (Is(x, "define-function") || Is(x, "define-generator") || Is(x, "define-class")) && Mentions(x, N(n)); })) { shared.insert(n); } } }
    const bool start = t.rules.contains("starts at main");
    Vec all;
    if (start && !main && std::ranges::any_of(parts, [](const auto& p) { return !p.first && !p.second.empty(); })) {
      Vec steps, globals;
      for (auto& [f, o] : parts) { for (uint32_t y : o) { (f ? fns : steps).push_back(y); } }
      for (size_t i = 0; i < steps.size(); i++) {  //told outside, set in main
        const Vec a = A(steps[i]);
        if (Is(steps[i], "declare") && Name(a[0]) && (shared.contains(Raw(a[0])) || std::ranges::any_of(fns, [&](uint32_t x) { return Mentions(x, a[0]); }))) {
          std::function<bool(uint32_t)> fixed_ = [&](uint32_t y) { return Num(y) || Text(y) || Is(y, "always-true") || Is(y, "never-true") || (Is(y, "kinded-negative-of") && Num(A(y)[0])) || (Is(y, "list-of") && std::ranges::all_of(A(y), fixed_)); };
          if (a.size() < 3 || fixed_(a[2])) { globals.push_back(steps[i]); steps[i] = C("do-nothing"); }
          else { globals.push_back(App("declare", {a[0], a[1]})); steps[i] = App("set-to", {a[0], a[2]}); }
          toldnow.insert(a[0]);
        }
      }
      std::set<std::string> known;
      for (const std::string& n : shared) { if (toldnow.contains(N(n))) { known.insert(n); continue; } std::function<bool(uint32_t)> sets = [&](uint32_t x) { return Sets(x, N(n)); }; if (!std::ranges::any_of(steps, sets)) { continue; } const uint32_t d = TellOf(N(n), 0); if (!d) { return 0; } globals.push_back(d); known.insert(n); }
      std::erase_if(steps, [](uint32_t y) { return Is(y, "do-nothing"); });
      Placed(steps, known, 0);
      steps.push_back(App("give-back", {NumT("0")}));
      for (uint32_t y : globals) { all.push_back(y); }
      std::set<std::string> seen_;
      Vec early;
      for (uint32_t f : fns) { std::function<void(uint32_t)> g = [&](uint32_t y) { const Vec a = A(y); if (Is(y, "call") && Name(a[0]) && !seen_.contains(Raw(a[0])) && a[0] != A(f)[0]) { for (uint32_t h : fns) { if (A(h)[0] == a[0] && std::ranges::find(early, h) == early.end()) { early.push_back(h); } } } for (uint32_t z : a) { g(z); } }; g(f); seen_.insert(Raw(A(f)[0])); }
      for (uint32_t h : early) { const Vec a = A(h); all.push_back(App("declare-function", {a[0], a[1], a[2]})); }
      all.insert(all.end(), fns.begin(), fns.end());
      all.push_back(App("define-function", {N("main"), C("signed-32"), App("takes", {}), App("block-of", steps)}));
    }
    else {
      for (auto& [f, o] : parts) { all.insert(all.end(), o.begin(), o.end()); }
      if (!declares) { Vec v = all; Untold(v, 0); all = v; if (all.size() == 1 && Is(all[0], "do-nothing")) { all.clear(); } }
      else if (!styped && !s.rules.contains("names are a block's")) { Placed(all, {}, 0); }
      if (main && !start) { all.push_back(App("call", {N("main")})); }
    }
    if (why.size() && std::ranges::find(all, 0u) != all.end()) { return 0; }
    //helpers, what's brought in
    Vec before;
    for (const std::string& h : std::set<std::string>(helped)) { if (!Helper(h, before)) { return 0; } }
    std::set<std::string> mods;
    std::function<void(uint32_t)> m = [&](uint32_t x) { const Vec a = A(x); if (Is(x, "member-of") && Name(a[0]) && tn.modules.contains(Raw(a[0])) && !used.contains(Raw(a[0]) + ".")) { mods.insert(Raw(a[0])); } for (uint32_t y : a) { m(y); } };
    for (uint32_t x : all) { m(x); }
    Vec out;
    for (const std::string& h : needs) { if (!h.empty()) { out.push_back(App("use-library", {N(h)})); } }
    if (t.said.contains(C("use-modules"))) { for (const std::string& x : mods) { out.push_back(App("use-modules", {N(x)})); } }
    out.insert(out.end(), before.begin(), before.end());
    out.insert(out.end(), all.begin(), all.end());
    (void)term; (void)top;
    return App("whole-program", out);
  }
  std::string dir;
  bool small = false;  //a helper for numbers of the usual size
  uint32_t lang = 0;  //the one it's to be in
  bool Helper(const std::string& h, Vec& out) {
    const uint32_t mi = CodeLang::Language(ways.in);
    if (mi && tree.Name(mi) == t.name) { CodeLang c; if (!c.Load(dir, mi)) { return Fail(c.err); } const Program p = c.ReadText(ways.helpers.at(h)); if (!p.term) { return Fail(h + ": " + p.err); } for (uint32_t y : A(p.term)) { out.push_back(y); } return true; }
    Translator r(ways);
    r.small = !wide;
    if (!mi || !r.Load(dir, mi, lang)) { return Fail(r.err); }
    CodeLang c;
    if (!c.Load(dir, mi)) { return Fail(c.err); }
    const Program p = c.ReadText(ways.helpers.at(h));
    if (!p.term) { return Fail(h + ": " + p.err); }
    const uint32_t y = r.Go(p);
    if (!y) { return No(r.err.empty() ? r.why : r.err); }
    for (uint32_t z : A(y)) { if (Is(z, "use-library") || Is(z, "use-modules")) { if (std::ranges::find(out, z) == out.end()) { out.insert(out.begin(), z); } } else { out.push_back(z); } }
    return true;
  }
};

/* The whole way: brought over, written, read back to the same meaning, and run in both: only a program that prints the same is
   given. why: what the other has no way of saying, or what went wrong */
struct CodeInAnother {
  std::string text, why;
  std::vector<std::string> notes;   //what's a little otherwise
  static uint32_t Bare(uint32_t t) {  //a block of one thing is that thing
    using T = Translator;
    std::vector<uint32_t> a = T::A(t);
    if (a.empty()) { return t == T::C("stop-choosing") ? T::C("stop-loop") : T::Head(t) == t ? t : T::Is(t, "block-of") || T::Is(t, "list-of") ? t : T::Head(t); }
    for (uint32_t& x : a) { x = Bare(x); }
    return a.size() == 1 && T::Is(t, "block-of") ? a[0] : MkApp(T::Head(t), a);
  }
  static uint32_t Unblocked(uint32_t t) {  //one thing in a block, as it would be read
    using T = Translator;
    std::vector<uint32_t> a = T::A(t);
    if (a.empty()) { return t; }
    for (uint32_t& x : a) { x = Unblocked(x); if ((T::Is(t, "if-then") || T::Is(t, "while-loop") || T::Is(t, "for-loop") || T::Is(t, "for-each") || T::Is(t, "do-then-while")) && T::Is(x, "block-of") && T::A(x).size() == 1 && !T::Is(T::A(x)[0], "if-then")) { x = T::A(x)[0]; } }
    return MkApp(T::Head(t), a);
  }
  static mach::Ran Run(const Program& p, CodeLang& c, bool loose) {
    mach::Ran r;
    if (loose) { ToValues m(p, c); if (!m.Make()) { r.err = m.err; return r; } dyn::VM vm(m.code, m.names, dyn::Doings(), TRIED); return vm.Go(); }
    ToMachine m(p, c);
    if (!m.Make()) { r.err = m.err; return r; }
    return mach::Run(m.code, TRIED);
  }
  static CodeInAnother From(const std::string& dir, const Ways& ways, const Program& p, uint32_t from, uint32_t to) {
    CodeInAnother o;
    CodeLang own;
    if (!own.Load(dir, from)) { o.why = own.err; return o; }
    const mach::Ran was = Run(p, own, ToValues::Loose(from));
    if (!was.ok) { o.why = "it stops before its end, and how it does isn't said another way: " + was.err; return o; }
    for (const bool careful : {false, true}) {  //first as anyone would write it; then, if a sum went past its size, taking care of that
      o = {};
      Translator tr(ways);
      if (!tr.Load(dir, from, to)) { o.why = tr.err; return o; }
      tr.careful = careful;
      if (!careful) {  //the very same meaning, if the other can say it as it is
        CodeLang w, r;
        if (!w.Load(dir, to) || !r.Load(dir, to)) { o.why = w.err + r.err; return o; }
        Program q = p;
        q.lang = w.name;
        q.marks.clear();
        w.careful = true;
        const std::string text = w.WriteText(q);
        if (w.err.empty()) {
          Program back = r.ReadText(text, p.from);
          back.lang = w.name;
          if (back.term && back.term == q.term) {
            const mach::Ran is = Run(back, r, ToValues::Loose(to));
            if (is.ok && was.out == is.out) { o.text = text; return o; }
          }
        }
      }
      Program q;
      q.term = tr.Go(p);
      o.notes = tr.notes;
      if (!q.term) { o.why = !tr.err.empty() ? tr.err : tr.why.empty() ? "it isn't something I can say in " + tr.t.name : tr.why; return o; }
      CodeLang w;
      if (!w.Load(dir, to)) { o.why = w.err; return o; }
      q.lang = w.name;
      w.careful = true;
      q.term = Unblocked(q.term);
      //if (std::getenv("SHOW")) { std::cerr << TermStr(q.term) << "\n"; }  //FOR TESTING
      const std::string text = w.WriteText(q);
      if (!w.err.empty()) { o.why = w.err; return o; }
      CodeLang r;
      if (!r.Load(dir, to)) { o.why = r.err; return o; }
      Program back = r.ReadText(text);
      if (Bare(back.term) != Bare(q.term)) { o.why = "it would be read as something else" + (back.err.empty() ? "" : ": " + back.err); return o; }
      back.lang = w.name;
      const mach::Ran is = Run(back, r, ToValues::Loose(to));
      if (is.ok && was.out == is.out) { o.text = text; return o; }
      //if (std::getenv("SHOW")) { std::cerr << text << "\n--- was\n" << was.out << was.err << "\n--- is\n" << is.out << is.err << "\n"; }
      o.why = !is.ok ? "what I'd write stops: " + is.err : "what I'd write prints something else";
      if (!was.ok || tr.ttyped) { return o; }
    }
    return o;
  }
};
