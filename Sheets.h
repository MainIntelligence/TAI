#pragma once
#include <array>
#include "Markup.h"

/******************** STYLE SHEETS ***********************/
/* Rules for how a page looks: what each chooses (Sel) and what it says of it (Look). Read forgivingly, as a browser does: a
   rule or a look that can't be read is left out, the rest stands (left counts them). Which elements a rule chooses, and which
   rule wins, is worked out here for the few looks that tell whether text is shown (Page.h).
   PROBLEM: a layer's rules win or lose by their place, not by their layer's; @container and @scope are taken as always so */
struct Sheets {
  struct Sel;
  struct One {  //one thing asked of an element
    enum K { ANY, TAG, ID, CLASS, ATTR, STATE, PIECE, SELF } k = ANY;  //STATE :hover, :not(...); PIECE ::before; SELF &
    std::string s, op, v;         //its name; for an attribute how it's compared, and with what; what a state is given
    bool loose = false;           //capitals aside
    std::vector<Sel> in;          //:not(...), :is(...)
  };
  struct Sel {                    //a b > c: from the left; how[i] is what joins i to the one before: ' ', '>', '+', '~'
    std::vector<std::vector<One>> all;
    std::string how;
  };
  struct Look { std::string name, val; bool firm = false; };  //firm: !important
  struct Rule {
    std::string at, when;         //@media: its name, and what's between it and its block ("" for a plain rule)
    std::vector<Sel> of;
    std::vector<Look> looks;
    std::vector<Rule> in;         //the rules in it
    bool block = false;           //an @ rule with a block, not only a line
  };
  std::vector<Rule> rules;
  int left = 0;                   //rules and looks that couldn't be read

  /******************** READING ***********************/
  std::string t;
  size_t i = 0;
  int deep = 0;
  static constexpr int DEEPEST = 60;
  static bool Name1(char c) { return std::isalnum((unsigned char)c) || c == '-' || c == '_' || c == '\\' || (unsigned char)c >= 0x80; }
  static bool Starts(const std::string& s, size_t j) { if (j < s.size() && s[j] == '-') { j++; } return j < s.size() && Name1(s[j]) && !std::isdigit((unsigned char)s[j]); }  //not 2x, nor -2x
  static std::string Trim(const std::string& s) { size_t a = 0, b = s.size(); while (a < b && Markup::Space(s[a])) { a++; } while (b > a && Markup::Space(s[b - 1])) { b--; } return s.substr(a, b - a); }
  //A name at j, its \ escapes undone
  static std::string Ident(const std::string& s, size_t& j) {
    std::string o;
    while (j < s.size() && Name1(s[j])) {
      if (s[j] != '\\') { o += s[j++]; continue; }
      if (++j >= s.size()) { break; }
      uint32_t v = 0;
      int n = 0;
      for (; n < 6 && j < s.size() && std::isxdigit((unsigned char)s[j]); n++, j++) { v = v * 16 + (std::isdigit((unsigned char)s[j]) ? s[j] - '0' : Markup::Low(s[j]) - 'a' + 10); }
      if (n) { if (j < s.size() && Markup::Space(s[j])) { j++; } o += !v || v > 0x10FFFF || (v >= 0xD800 && v < 0xE000) ? Markup::GONE : Markup::Utf8(v); }
      else { o += s[j++]; }
    }
    return o;
  }
  static std::string Escaped(const std::string& n) {  //a name as it's written
    std::string o;
    for (size_t j = 0; j < n.size(); j++) {
      const char c = n[j];
      const bool digit = std::isdigit((unsigned char)c) && (j == 0 || (j == 1 && n[0] == '-'));
      if (digit || (unsigned char)c < 0x20) { char b[12]; std::snprintf(b, sizeof b, "\\%x ", c); o += b; }
      else { if (!Name1(c) || c == '\\' || n == "-") { o += '\\'; } o += c; }
    }
    return o;
  }
  //Past what's at j as one: a text, brackets with what's in them, or a character
  static size_t Past(const std::string& s, size_t j) {
    std::string up;
    do {
      const char c = s[j++];
      if (c == '\\') { j += j < s.size(); }
      else if (c == '"' || c == '\'') { while (j < s.size() && s[j] != c) { j += s[j] == '\\' ? 2 : 1; } j++; }
      else if (c == '(' || c == '[' || c == '{') { up += c == '(' ? ')' : c == '[' ? ']' : '}'; }
      else if (!up.empty() && c == up.back()) { up.pop_back(); }
    } while (!up.empty() && j < s.size());
    return std::min(j, s.size());
  }
  static std::vector<std::string> Split(const std::string& s, char by) {
    std::vector<std::string> o = {""};
    for (size_t j = 0; j < s.size();) { if (s[j] == by) { o.push_back(""); j++; continue; } const size_t e = Past(s, j); o.back() += s.substr(j, e - j); j = e; }
    return o;
  }
  static bool ReadSels(const std::string& s, std::vector<Sel>& out, bool part = false, int deep_ = 0) {
    for (const std::string& x : Split(s, ',')) { Sel l; if (!ReadSel(Trim(x), l, part, deep_)) { return false; } out.push_back(l); }
    return true;
  }
  static bool ReadSel(const std::string& s, Sel& l, bool part, int deep_) {
    if (s.empty() || deep_ > 8) { return false; }
    char how = 0;
    for (size_t j = 0; j < s.size();) {
      const char c = s[j];
      if (Markup::Space(c)) { if (!how && !l.all.empty()) { how = ' '; } j++; continue; }
      if (c == '>' || c == '+' || c == '~') { if ((how && how != ' ') || (l.all.empty() && !part)) { return false; } how = c; j++; continue; }
      if (l.all.empty() || how) { l.all.push_back({}); l.how += how ? how : ' '; how = 0; }
      One o;
      if (c == '*') { if (!l.all.back().empty()) { return false; } j++; if (j < s.size() && s[j] == '|') { j++; continue; } }
      else if (c == '&') { o.k = One::SELF; j++; }
      else if (c == '#' || c == '.') { o.k = c == '#' ? One::ID : One::CLASS; j++; if (!Starts(s, j)) { return false; } o.s = Ident(s, j); if (o.s.empty()) { return false; } }
      else if (c == '[') {
        const size_t e = Past(s, j);
        const std::string a = Trim(s.substr(j + 1, e - j - 2));
        size_t k = 0;
        o.k = One::ATTR;
        o.s = Markup::Lower(Ident(a, k));
        while (k < a.size() && Markup::Space(a[k])) { k++; }
        if (o.s.empty()) { return false; }
        if (k < a.size()) {
          if (std::strchr("~|^$*", a[k])) { o.op = a[k++]; }
          if (k >= a.size() || a[k] != '=') { return false; }
          o.op += a[k++];
          while (k < a.size() && Markup::Space(a[k])) { k++; }
          if (k < a.size() && (a[k] == '"' || a[k] == '\'')) { const size_t q = Past(a, k); o.v = Text(a.substr(k, q - k)); k = q; }
          else { o.v = Ident(a, k); if (o.v.empty()) { return false; } }
          const std::string how_ = Markup::Lower(Trim(a.substr(std::min(k, a.size()))));
          if (!how_.empty() && how_ != "i" && how_ != "s") { return false; }
          o.loose = how_ == "i";
        }
        j = e;
      }
      else if (c == ':') {
        const bool two = j + 1 < s.size() && s[j + 1] == ':';
        j += two ? 2 : 1;
        o.s = Markup::Lower(Ident(s, j));
        o.k = two || o.s == "before" || o.s == "after" || o.s == "first-line" || o.s == "first-letter" ? One::PIECE : One::STATE;
        if (o.s.empty()) { return false; }
        if (j < s.size() && s[j] == '(') {
          const size_t e = Past(s, j);
          o.v = Trim(s.substr(j + 1, e - j - 2));
          j = e;
          if (o.s == "not" || o.s == "is" || o.s == "where" || o.s == "has") {
            if (!ReadSels(o.v, o.in, o.s == "has", deep_ + 1)) { return false; }
            o.v.clear();
          }
        }
      }
      else if (Starts(s, j)) { o.k = One::TAG; o.s = Markup::Lower(Ident(s, j)); if (!l.all.back().empty()) { return false; } }
      else { return false; }
      l.all.back().push_back(o);
    }
    return !l.all.empty() && (!how || how == ' ') && !l.all.back().empty();
  }
  static std::string Text(const std::string& q) {  //"a\"b" => a"b
    std::string o;
    for (size_t j = 1; j + 1 < q.size(); j++) { if (q[j] == '\\') { size_t k = j; const std::string in = q.substr(0, q.size() - 1); if (j + 1 < in.size()) { std::string one = in.substr(j, std::isxdigit((unsigned char)in[j + 1]) ? 8 : 2); size_t z = 0; std::string got; got = Esc(one, z); o += got; k += z; j = k - 1; } } else { o += q[j]; } }
    return o;
  }
  static std::string Esc(const std::string& s, size_t& z) {  //the one escape s starts with
    if (!std::isxdigit((unsigned char)s[1])) { z = 2; return s[1] == '\n' ? "" : s.substr(1, 1); }
    size_t e = 1;
    while (e < s.size() && e < 7 && std::isxdigit((unsigned char)s[e])) { e++; }
    const uint32_t v = std::stoul(s.substr(1, e - 1), nullptr, 16);
    z = e < s.size() && Markup::Space(s[e]) ? e + 1 : e;
    return !v || v > 0x10FFFF || (v >= 0xD800 && v < 0xE000) ? Markup::GONE : Markup::Utf8(v);
  }
  //Spaces as one, but in a text
  static std::string Tidy(const std::string& s) {
    std::string o;
    for (size_t j = 0; j < s.size();) {
      if (Markup::Space(s[j])) { while (j < s.size() && Markup::Space(s[j])) { j++; } if (!o.empty() && j < s.size()) { o += ' '; } continue; }
      if (s[j] == '"' || s[j] == '\'' || s[j] == '\\') { const size_t e = Past(s, j); o += s.substr(j, e - j); j = e; continue; }
      o += s[j++];
    }
    return o;
  }
  void ReadLook(const std::string& s, std::vector<Look>& out) {
    const size_t c = s.find(':');
    Look l;
    size_t j = 0;
    const std::string n = Trim(s.substr(0, c));
    if (n.empty() && c == std::string::npos) { return; }
    l.name = Ident(n, j);
    if (c == std::string::npos || l.name.empty() || j != n.size()) { left++; return; }
    if (!l.name.starts_with("--")) { l.name = Markup::Lower(l.name); }
    l.val = Tidy(s.substr(c + 1));
    if (const size_t e = l.val.rfind('!'); e != std::string::npos && Markup::Lower(Trim(l.val.substr(e + 1))) == "important") { l.firm = true; l.val = Trim(l.val.substr(0, e)); }
    if (l.val.empty() && !l.name.starts_with("--")) { left++; return; }
    out.push_back(l);
  }
  //What's in a block, or the whole sheet: rules, and looks where there's a rule round them
  void ReadBlock(bool top, std::vector<Rule>& in, std::vector<Look>* looks) {
    if (++deep > DEEPEST) { i = t.size(); left++; deep--; return; }
    while (i < t.size()) {
      if (Markup::Space(t[i]) || t[i] == ';') { i++; continue; }
      if (t[i] == '}') { i++; if (top) { continue; } break; }
      if (top && (t.compare(i, 4, "<!--") == 0 || t.compare(i, 3, "-->") == 0)) { i += t[i] == '<' ? 4 : 3; continue; }
      size_t e = i;  //up to its block, or the ; that ends it
      while (e < t.size() && t[e] != '{' && t[e] != '}' && (t[e] != ';' || (top && t[i] != '@'))) { e = Past(t, e); }
      std::string s = t.substr(i, e - i);
      const bool block = e < t.size() && t[e] == '{';
      if (s[0] != '@' && !top && (!block || s.starts_with("--"))) {  //a look: its value can have { } in it
        if (block) { while (e < t.size() && t[e] != ';' && t[e] != '}') { e = Past(t, e); } s = t.substr(i, e - i); }
        i = e;
        if (looks) { ReadLook(s, *looks); } else { left++; }
        continue;
      }
      Rule r;
      if (s[0] == '@') {
        size_t j = 1;
        r.at = Markup::Lower(Ident(s, j));
        r.when = Tidy(s.substr(j));
        i = e;
        r.block = block;
        if (block) { i++; ReadBlock(false, r.in, &r.looks); }
        if (r.at.empty()) { left++; continue; }
      }
      else {
        const bool ok = ReadSels(s, r.of, !top);
        i = e;
        if (!block) { left++; i += e < t.size(); continue; }
        i++;
        ReadBlock(false, r.in, &r.looks);
        if (!ok) { left++; continue; }
      }
      in.push_back(r);
    }
    deep--;
  }
  static std::string NoNotes(const std::string& s) {
    std::string o;
    for (size_t j = 0; j < s.size();) {
      if (s.compare(j, 2, "/*") == 0) { const size_t e = s.find("*/", j + 2); if (e == std::string::npos) { break; } j = e + 2; if (!o.empty() && Name1(o.back()) && j < s.size() && Name1(s[j])) { o += ' '; } continue; }
      if (s[j] == '"' || s[j] == '\'') { size_t e = j + 1; while (e < s.size() && s[e] != s[j] && s[e] != '\n') { e += s[e] == '\\' ? 2 : 1; } e = std::min(e + 1, s.size()); o += s.substr(j, e - j); if (s[e - 1] == '\n' ) { o.back() = s[j]; o += '\n'; } j = e; continue; }
      o += s[j++];
    }
    return o;
  }
  void Read(const std::string& text) { t = NoNotes(text); i = 0; ReadBlock(true, rules, nullptr); t.clear(); }
  static std::vector<Look> Looks(const std::string& text) { Sheets s; std::vector<Look> l; for (const std::string& x : Split(NoNotes(text), ';')) { s.ReadLook(x, l); } return l; }

  /******************** WHAT'S CHOSEN ***********************/
  static int Before(const Markup& m, int n, int by = -1) {  //the element beside it
    if (m.ns[n].up < 0) { return -1; }
    const auto& v = m.ns[m.ns[n].up].in;
    for (int k = std::ranges::find(v, n) - v.begin() + by; k >= 0 && k < v.size(); k += by) { if (m.ns[v[k]].k == Markup::Node::ELEMENT) { return v[k]; } }
    return -1;
  }
  static int Place(const Markup& m, int n, bool same, int by) { int c = 1; for (int b = Before(m, n, by); b >= 0; b = Before(m, b, by)) { c += !same || m.ns[b].s == m.ns[n].s; } return c; }
  static bool Nth(const std::string& s, int n) {  //2n+1, odd, 3
    std::string x = Markup::Lower(s);
    std::erase_if(x, Markup::Space);
    if (x == "odd") { return n % 2; }
    if (x == "even") { return n % 2 == 0; }
    const size_t e = x.find('n');
    const std::string a_ = e == std::string::npos ? "0" : x.substr(0, e), b_ = e == std::string::npos ? x : x.substr(e + 1);
    const int a = a_.empty() || a_ == "+" ? 1 : a_ == "-" ? -1 : std::atoi(a_.c_str()), b = std::atoi(b_.c_str());
    return a == 0 ? n == b : (n - b) % a == 0 && (n - b) / a >= 0;
  }
  static bool Has(const Markup& m, const One& o, int n) {
    const Markup::Node& x = m.ns[n];
    auto same = [](const std::string& a, const std::string& b, bool loose) { return loose ? Markup::Lower(a) == Markup::Lower(b) : a == b; };
    switch (o.k) {
      case One::ANY: return true;
      case One::SELF: return m.ns[n].up == 0;
      case One::PIECE: return false;
      case One::TAG: return x.kind ? Markup::Lower(x.s) == o.s : x.s == o.s;
      case One::ID: { const std::string* a = x.Attr("id"); return a && same(*a, o.s, m.old); }
      case One::CLASS: {
        const std::string* a = x.Attr("class");
        if (!a) { return false; }
        for (size_t j = 0; j < a->size();) { while (j < a->size() && Markup::Space((*a)[j])) { j++; } size_t e = j; while (e < a->size() && !Markup::Space((*a)[e])) { e++; } if (e > j && same(a->substr(j, e - j), o.s, m.old)) { return true; } j = e; }
        return false;
      }
      case One::ATTR: {
        const std::string* a = x.Attr(o.s);
        if (!a || o.op.empty()) { return a; }
        const bool loose = o.loose || o.s == "type" || o.s == "lang" || o.s == "rel" || o.s == "media" || o.s == "align" || o.s == "method";  //the page's own words in these
        const std::string v = loose ? Markup::Lower(*a) : *a, w = loose ? Markup::Lower(o.v) : o.v;
        if (o.op == "=") { return v == w; }
        if (o.op == "|=") { return v == w || v.starts_with(w + "-"); }
        if (w.empty()) { return false; }
        if (o.op == "~=") { std::stringstream s(v); for (std::string y; s >> y;) { if (y == w) { return true; } } return false; }
        return o.op == "^=" ? v.starts_with(w) : o.op == "$=" ? v.ends_with(w) : v.find(w) != std::string::npos;
      }
      case One::STATE: break;
    }
    if (o.s == "not") { return std::ranges::none_of(o.in, [&](const Sel& s) { return Chosen(m, s, n); }); }
    if (o.s == "is" || o.s == "where") { return std::ranges::any_of(o.in, [&](const Sel& s) { return Chosen(m, s, n); }); }
    if (o.s == "has") { return std::ranges::any_of(o.in, [&](const Sel& s) { return Holds(m, s, n); }); }
    if (o.s == "root") { return x.up == 0; }
    if (o.s == "empty") { return std::ranges::none_of(x.in, [&](int c) { return m.ns[c].k != Markup::Node::COMMENT; }); }
    if (o.s == "first-child") { return Before(m, n) < 0; }
    if (o.s == "last-child") { return Before(m, n, 1) < 0; }
    if (o.s == "only-child") { return Before(m, n) < 0 && Before(m, n, 1) < 0; }
    if (o.s == "first-of-type") { return Place(m, n, true, -1) == 1; }
    if (o.s == "last-of-type") { return Place(m, n, true, 1) == 1; }
    if (o.s == "only-of-type") { return Place(m, n, true, -1) == 1 && Place(m, n, true, 1) == 1; }
    if (o.s == "nth-child" || o.s == "nth-of-type") { return Nth(o.v, Place(m, n, o.s != "nth-child", -1)); }
    if (o.s == "nth-last-child" || o.s == "nth-last-of-type") { return Nth(o.v, Place(m, n, o.s != "nth-last-child", 1)); }
    if (o.s == "link" || o.s == "any-link") { return x.Attr("href") && !m.In("alone", x.s); }
    if (o.s == "checked") { return x.Attr(m.In("input", x.s) ? "checked" : "selected") && (m.In("input", x.s) || m.In("option", x.s)); }
    if (o.s == "disabled" || o.s == "open") { return x.Attr(o.s); }
    if (o.s == "enabled") { return !x.Attr("disabled"); }
    if (o.s == "lang") { for (int a = n; a > 0; a = m.ns[a].up) { if (const std::string* l = m.ns[a].Attr("lang")) { return Markup::Lower(*l) == Markup::Lower(o.v) || Markup::Lower(*l).starts_with(Markup::Lower(o.v) + "-"); } } }
    return false;  //being pointed at, visited, filled in: not a page only read
  }
  static bool All(const Markup& m, const std::vector<One>& v, int n) { return std::ranges::all_of(v, [&](const One& o) { return Has(m, o, n); }); }
  static inline long tries = 0;                     //elements looked at, for one page's rules
  static constexpr long MOST_TRIES = 50'000'000;    //a few seconds: a page that needs more means harm (large ones take under a million)
  static bool Chosen(const Markup& m, const Sel& s, int n, int k = -1, int from = -1) {  //from: what the first is to be in, or by (:has)
    if (++tries > MOST_TRIES) { return false; }
    if (k < 0) { k = s.all.size() - 1; }
    if (!All(m, s.all[k], n)) { return false; }
    if (k == 0) {
      if (from < 0) { return true; }
      if (s.how[0] == '>') { return m.ns[n].up == from; }
      if (s.how[0] == '+') { return Before(m, n) == from; }
      if (s.how[0] == '~') { for (int b = Before(m, n); b >= 0; b = Before(m, b)) { if (b == from) { return true; } } return false; }
      for (int a = m.ns[n].up; a > 0; a = m.ns[a].up) { if (a == from) { return true; } }
      return false;
    }
    switch (s.how[k]) {
      case '>': return m.ns[n].up > 0 && Chosen(m, s, m.ns[n].up, k - 1, from);
      case '+': { const int b = Before(m, n); return b >= 0 && Chosen(m, s, b, k - 1, from); }
      case '~': for (int b = Before(m, n); b >= 0; b = Before(m, b)) { if (Chosen(m, s, b, k - 1, from)) { return true; } } return false;
      default: for (int a = m.ns[n].up; a > 0; a = m.ns[a].up) { if (Chosen(m, s, a, k - 1, from)) { return true; } } return false;
    }
  }
  static bool Holds(const Markup& m, const Sel& s, int n) {  //:has(> a): something in it, or beside it, that's so
    std::vector<int> todo;
    if (s.how[0] == '+' || s.how[0] == '~') { for (int b = Before(m, n, 1); b >= 0; b = Before(m, b, 1)) { todo.push_back(b); } } else { todo = m.ns[n].in; }
    while (!todo.empty()) {
      if (++tries > MOST_TRIES) { return false; }
      const int c = todo.back();
      todo.pop_back();
      if (m.ns[c].k != Markup::Node::ELEMENT) { continue; }
      if (Chosen(m, s, c, -1, n)) { return true; }
      todo.insert(todo.end(), m.ns[c].in.begin(), m.ns[c].in.end());
    }
    return false;
  }
  static int Weight(const Sel& s) {  //ids, then classes, then names
    int w = 0;
    for (const auto& c : s.all) {
      for (const One& o : c) {
        if (o.k == One::ID) { w += 1 << 20; }
        else if (o.k == One::CLASS || o.k == One::ATTR || (o.k == One::STATE && o.in.empty())) { w += 1 << 10; }
        else if (o.k == One::TAG || o.k == One::PIECE) { w++; }
        else if (o.s != "where") { int most = 0; for (const Sel& x : o.in) { most = std::max(most, Weight(x)); } w += most; }
      }
    }
    return w;
  }
  /* Is a page shown on a screen of this size as @media says? (min-width: 600px) and (max-width: 1500px), screen, not print */
  static constexpr double WIDE = 1280, HIGH = 720;
  static bool Shown(const std::string& when) {
    for (const std::string& x : Split(Markup::Lower(when), ',')) { if (Shown1(Trim(x))) { return true; } }
    return Trim(when).empty();
  }
  static double Px(const std::string& s) { char* e = nullptr; const double v = std::strtod(s.c_str(), &e); const std::string u = Trim(e); return u == "em" || u == "rem" ? v * 16 : u == "in" ? v * 96 : v; }
  static bool Shown1(std::string s, int deep_ = 0) {
    if (deep_ > 8) { return false; }
    std::vector<std::string> w;
    for (size_t j = 0; j < s.size();) { if (Markup::Space(s[j])) { j++; continue; } size_t e = j; if (s[j] == '(') { e = Past(s, j); } else { while (e < s.size() && !Markup::Space(s[e]) && s[e] != '(') { e++; } } w.push_back(s.substr(j, e - j)); j = e; }
    bool no = false, any = false, all = true, some = false;
    for (const std::string& x : w) {
      if (x == "not") { no = true; continue; }
      if (x == "or") { any = true; continue; }
      if (x == "and" || x == "only") { continue; }
      bool v = x == "screen" || x == "all";
      if (x[0] == '(') { v = Fits(Trim(x.substr(1, x.size() - 2)), deep_); }
      all &= v;
      some |= v;
    }
    return (any ? some : all) != no;
  }
  static bool Fits(const std::string& s, int deep_) {
    if (s.starts_with("(") || s.starts_with("not")) { return Shown1(s, deep_ + 1); }
    if (const size_t c = s.find(':'); c != std::string::npos) {
      const std::string n = Trim(s.substr(0, c)), v = Trim(s.substr(c + 1));
      if (n == "min-width") { return WIDE >= Px(v); }
      if (n == "max-width") { return WIDE <= Px(v); }
      if (n == "min-height") { return HIGH >= Px(v); }
      if (n == "max-height") { return HIGH <= Px(v); }
      return (n == "orientation" && v == "landscape") || (n == "hover" && v == "hover") || (n == "pointer" && v == "fine") || (n == "any-hover" && v == "hover") || (n == "any-pointer" && v == "fine") || (n == "prefers-color-scheme" && v == "light") || (n.starts_with("prefers-") && v == "no-preference");
    }
    if (const size_t c = s.find_first_of("<>="); c != std::string::npos) {  //width >= 600px, 400px <= width < 900px
      const size_t e = s.find_first_not_of("<>=", c);
      const std::string a = Trim(s.substr(0, c)), op = s.substr(c, e - c);
      std::string b = Trim(s.substr(std::min(e, s.size())));
      bool rest = true;
      if (const size_t d = b.find_first_of("<>="); d != std::string::npos) { rest = Fits(b, deep_ + 1); b = Trim(b.substr(0, d)); }
      auto v = [](const std::string& x) { return x == "width" ? WIDE : x == "height" ? HIGH : Px(x); };
      const double x = v(a), y = v(b);
      return rest && (op == ">=" ? x >= y : op == "<=" ? x <= y : op == ">" ? x > y : op == "<" ? x < y : x == y);
    }
    return s == "width" || s == "height" || s == "color" || s == "hover";
  }

  /* The rules that say one of these looks, flat: a rule in a rule is chosen in what that chooses, one in @media only counts
     where it's shown. For telling fast which of a sheet's thousands apply to an element: by the last thing asked of it */
  struct Flat { Sel of; int weight, place; const Look* look; };
  struct Sheet {
    std::vector<Flat> all;
    std::map<std::string, std::vector<int>> by;   //#id, .class, name; "" any
    void Add(const std::vector<Rule>& in, const std::set<std::string>& names, const std::vector<Sel>& up = {}, int deep_ = 0) {
      for (const Rule& r : in) {
        if (!r.at.empty()) {
          if (!r.block || (r.at != "media" && r.at != "supports" && r.at != "layer" && r.at != "container" && r.at != "scope") || (r.at == "media" && !Shown(r.when)) || (r.at == "supports" && Markup::Lower(r.when).starts_with("not"))) { continue; }
          if (!up.empty()) { Take(up, r.looks, names); }
          Add(r.in, names, up, deep_ + 1);
          continue;
        }
        std::vector<Sel> of = up.empty() ? r.of : std::vector<Sel>();
        if (!up.empty()) {  //&.x, or .x in it
          One is;
          is.k = One::STATE;
          is.s = "is";
          is.in = up;
          for (Sel s : r.of) {
            bool self = false;
            for (auto& c : s.all) { for (One& o : c) { if (o.k == One::SELF) { o = is; self = true; } } }
            if (!self) { s.all.insert(s.all.begin(), {is}); s.how = " " + s.how; }
            of.push_back(s);
          }
        }
        Take(of, r.looks, names);
        if (deep_ < 6) { Add(r.in, names, of, deep_ + 1); }
      }
    }
    void Take(const std::vector<Sel>& of, const std::vector<Look>& looks, const std::set<std::string>& names) {
      for (const Look& l : looks) {
        if (!names.contains(l.name)) { continue; }
        for (const Sel& s : of) {
          std::string key;
          for (const One& o : s.all.back()) { if (o.k == One::ID) { key = "#" + Markup::Lower(o.s); break; } if (o.k == One::CLASS) { key = "." + Markup::Lower(o.s); } else if (o.k == One::TAG && key.empty()) { key = o.s; } }
          by[key].push_back(all.size());
          all.push_back({s, Weight(s), int(all.size()), &l});
        }
      }
    }
    //What the rules say of an element: look => value. own: its style attribute's, over all but the firm ones
    std::map<std::string, std::string> Of(const Markup& m, int n) const {
      std::map<std::string, std::pair<std::array<long, 3>, std::string>> best;
      auto say = [&](const std::string& k, const std::string& v, std::array<long, 3> w) { auto& b = best[k]; if (b.second.empty() || w >= b.first) { b = {w, v}; } };
      auto look = [&](const std::string& key) { const auto it = by.find(key); if (it == by.end()) { return; } for (int f : it->second) { if (Chosen(m, all[f].of, n)) { say(all[f].look->name, all[f].look->val, {all[f].look->firm ? 2 : 0, all[f].weight, all[f].place}); } } };
      const Markup::Node& x = m.ns[n];
      look("");
      look(Markup::Lower(x.s));
      if (const std::string* a = x.Attr("id")) { look("#" + Markup::Lower(*a)); }
      if (const std::string* a = x.Attr("class")) { std::stringstream s(Markup::Lower(*a)); std::set<std::string> had; for (std::string c; s >> c;) { if (had.insert(c).second) { look("." + c); } } }
      if (const std::string* a = x.Attr("style")) { int p = 0; for (const Look& l : Looks(*a)) { say(l.name, l.val, {l.firm ? 3 : 1, 0, p++}); } }
      std::map<std::string, std::string> out;
      for (const auto& [k, v] : best) { out[k] = Markup::Lower(v.second); }
      return out;
    }
  };
};
