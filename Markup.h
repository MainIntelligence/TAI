#pragma once
#include <algorithm>
#include <cctype>
#include <cstdint>
#include <cstring>
#include <fstream>
#include <map>
#include <set>
#include <sstream>
#include <string>
#include <utility>
#include <vector>

/******************** MARKED-UP TEXT ***********************/
/* Text whose blocks are marked by tags, read forgivingly: a tag left open, closed in the wrong order or out of its place still
   gives a tree, the one a browser makes of it (the HTML standard's "tree construction"). Which elements do what is told by
   groups of names (Data/code/HTML.txt): none is named here. Nothing is run, fetched or followed.
   Checked against Chromium. PROBLEM: framesets aren't read (their frames are dropped, as in a page with a body) */
struct Markup {
  struct Node {
    enum K { ELEMENT, TEXT, COMMENT } k = ELEMENT;
    int up = -1;
    std::string s;       //its name; the text
    char kind = 0;       //0 the language's own, 's' a drawing's, 'm' a formula's
    std::vector<std::pair<std::string, std::string>> attrs;
    std::vector<int> in;
    const std::string* Attr(const std::string& n) const { for (const auto& [a, v] : attrs) { if (a == n) { return &v; } } return nullptr; }
  };
  struct Tok {
    enum K { START, END, SPACE, CHARS, NUL, COMMENT, DOCTYPE, EOT } k = EOT;
    std::string s;
    std::vector<std::pair<std::string, std::string>> attrs;
    bool closed = false;  //<x/>
    bool odd = false;     //a doctype that says to read it the old way
  };
  std::vector<Node> ns;                        //0: the whole
  std::string doctype;
  std::string err;
  bool plain = false;                          //a language whose elements aren't known: only tags, each closed by its own (XML's way)
  bool old = false;                            //read as before standards: a table doesn't end a paragraph
  std::map<std::string, std::set<std::string>> groups;
  std::map<std::string, std::string> firsts;   //a group's first name
  std::map<std::string, std::pair<std::string, bool>> chars;  //name => character, and whether it's one without its ;
  size_t longest = 0;                          //characters in the longest name

  /******************** LOADING ***********************/
  bool Load(const std::string& data, const std::string& name, std::vector<std::string>* rows = nullptr) {
    std::ifstream in(data + "/code/" + name + ".txt");
    bool note = false;
    for (std::string l; std::getline(in, l);) {
      if (note || l.starts_with("/*")) { note = l.find("*/") == std::string::npos; continue; }
      const size_t c = l.find(": ");
      if (l.empty() || l.starts_with("//") || c == std::string::npos) { continue; }
      const std::string g = l.substr(0, c);
      if (g == "element") { if (rows) { rows->push_back(l.substr(c + 2)); } continue; }
      std::stringstream w(l.substr(c + 2));
      for (std::string x; w >> x;) { groups[g].insert(x); firsts.try_emplace(g, x); }
    }
    if (groups.empty()) { err = "I don't know which elements " + name + " has"; return false; }
    std::ifstream cs(data + "/code/" + name + " characters.txt");
    for (std::string l; std::getline(cs, l);) {
      if (l.starts_with("/*")) { continue; }
      std::stringstream w(l);
      std::string n, x, s;
      bool bare = false;
      w >> n;
      while (w >> x) { if (x == "*") { bare = true; } else { s += Utf8(std::stoul(x, nullptr, 16)); } }
      chars[n] = {s, bare};
      longest = std::max(longest, n.size());
    }
    return true;
  }
  const std::set<std::string>& Group(const char* g) const { static const std::set<std::string> none; const auto it = groups.find(g); return it == groups.end() ? none : it->second; }
  bool In(const char* g, const std::string& n) const { return Group(g).contains(n); }
  std::string One(const char* g) const { const auto it = firsts.find(g); return it == firsts.end() ? "" : it->second; }

  static std::string Utf8(uint32_t c) {
    std::string s;
    if (c < 0x80) { s += char(c); }
    else if (c < 0x800) { s += char(0xC0 | c >> 6); s += char(0x80 | (c & 63)); }
    else if (c < 0x10000) { s += char(0xE0 | c >> 12); s += char(0x80 | (c >> 6 & 63)); s += char(0x80 | (c & 63)); }
    else { s += char(0xF0 | c >> 18); s += char(0x80 | (c >> 12 & 63)); s += char(0x80 | (c >> 6 & 63)); s += char(0x80 | (c & 63)); }
    return s;
  }
  static bool Space(char c) { return c == ' ' || c == '\t' || c == '\n' || c == '\f' || c == '\r'; }
  static bool Alpha(char c) { return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z'); }
  static char Low(char c) { return c >= 'A' && c <= 'Z' ? c + 32 : c; }
  static std::string Lower(std::string s) { for (char& c : s) { c = Low(c); } return s; }
  static inline const std::string GONE = "\xEF\xBF\xBD";  //for what's no character
  //What 0x80 to 0x9F are in the old Windows letters, which pages mean by them
  static uint32_t Windows(uint32_t c) {
    static const uint16_t W[] = {0x20AC, 0x81, 0x201A, 0x0192, 0x201E, 0x2026, 0x2020, 0x2021, 0x02C6, 0x2030, 0x0160, 0x2039, 0x0152, 0x8D, 0x017D, 0x8F, 0x90, 0x2018, 0x2019, 0x201C, 0x201D, 0x2022, 0x2013, 0x2014, 0x02DC, 0x2122, 0x0161, 0x203A, 0x0153, 0x9D, 0x017E, 0x0178};
    return c >= 0x80 && c < 0xA0 ? W[c - 0x80] : c;
  }

  /******************** TAGS AND TEXT ***********************/
  std::string t;       //the text, its lines ended by \n alone
  size_t i = 0;
  std::string raw;     //in an element whose text is only text: its name
  bool named = false;  //...with characters by name in it
  std::vector<Tok> ahead;
  size_t next = 0;
  bool cdata = false;  //<![CDATA[ is one here: in a drawing

  //A character by its name or number, at the & at i; "" if it's only an &
  std::string Char(bool attr) {
    size_t j = i + 1;
    if (j < t.size() && t[j] == '#') {
      j++;
      const bool hex = j < t.size() && (t[j] == 'x' || t[j] == 'X');
      if (hex) { j++; }
      const size_t b = j;
      uint32_t v = 0;
      while (j < t.size() && (hex ? std::isxdigit((unsigned char)t[j]) : std::isdigit((unsigned char)t[j]))) {
        v = std::min<uint32_t>(0x110000, v * (hex ? 16 : 10) + (std::isdigit((unsigned char)t[j]) ? t[j] - '0' : Low(t[j]) - 'a' + 10));
        j++;
      }
      if (j == b) { return ""; }
      if (j < t.size() && t[j] == ';') { j++; }
      i = j;
      return v == 0 || v > 0x10FFFF || (v >= 0xD800 && v < 0xE000) ? GONE : Utf8(Windows(v));
    }
    size_t e = j;
    while (e < t.size() && e - j < longest && std::isalnum((unsigned char)t[e])) { e++; }
    if (e < t.size() && t[e] == ';') { if (const auto it = chars.find(t.substr(j, e - j)); it != chars.end()) { i = e + 1; return it->second.first; } }
    for (; e > j; e--) {  //the longest that's one without it
      const auto it = chars.find(t.substr(j, e - j));
      if (it == chars.end() || !it->second.second) { continue; }
      if (attr && e < t.size() && (t[e] == '=' || std::isalnum((unsigned char)t[e]))) { return ""; }  //?a=1&copy=2
      i = e;
      return it->second.first;
    }
    return "";
  }
  void Emit(Tok k) { ahead.push_back(std::move(k)); }
  void Say(const std::string& s) {  //text, its spaces and the rest apart
    for (size_t a = 0; a < s.size();) {
      const Tok::K k = s[a] == 0 ? Tok::NUL : Space(s[a]) ? Tok::SPACE : Tok::CHARS;
      size_t b = a;
      while (b < s.size() && (s[b] == 0 ? Tok::NUL : Space(s[b]) ? Tok::SPACE : Tok::CHARS) == k) { b++; }
      if (!ahead.empty() && ahead.size() > next && ahead.back().k == k) { ahead.back().s += s.substr(a, b - a); }
      else { Emit({k, s.substr(a, b - a)}); }
      a = b;
    }
  }
  static std::string NoNul(const std::string& s) { std::string o; for (char c : s) { if (c) { o += c; } else { o += GONE; } } return o; }
  //A tag at i, after < or </; false if the text ends in it
  bool Tag(bool end) {
    Tok k{end ? Tok::END : Tok::START};
    while (i < t.size() && !Space(t[i]) && t[i] != '/' && t[i] != '>') { k.s += plain ? t[i] : Low(t[i]); i++; }
    k.s = NoNul(k.s);
    for (;;) {
      while (i < t.size() && (Space(t[i]) || t[i] == '/')) { k.closed = t[i] == '/' && i + 1 < t.size() && t[i + 1] == '>'; i++; }
      if (i >= t.size()) { return false; }
      if (t[i] == '>') { i++; break; }
      k.closed = false;
      std::string n, v;
      do { n += plain ? t[i] : Low(t[i]); i++; } while (i < t.size() && !Space(t[i]) && t[i] != '/' && t[i] != '>' && t[i] != '=');
      size_t j = i;
      while (j < t.size() && Space(t[j])) { j++; }
      if (j < t.size() && t[j] == '=') {
        for (i = j + 1; i < t.size() && Space(t[i]);) { i++; }
        if (i >= t.size()) { return false; }
        const char q = t[i];
        if (q == '"' || q == '\'') { i++; }
        const bool quoted = q == '"' || q == '\'';
        while (i < t.size() && (quoted ? t[i] != q : !Space(t[i]) && t[i] != '>')) {
          if (t[i] == '&') { if (const std::string c = Char(true); !c.empty()) { v += c; continue; } }
          v += t[i++];
        }
        if (i >= t.size()) { return false; }
        if (quoted) { i++; }
      }
      n = NoNul(n);
      if (std::ranges::none_of(k.attrs, [&](const auto& a) { return a.first == n; })) { k.attrs.push_back({n, NoNul(v)}); }
    }
    Emit(k);
    return true;
  }
  void Comment() {  //after <!--
    if (t.compare(i, 1, ">") == 0) { i++; Emit({Tok::COMMENT, ""}); return; }
    if (t.compare(i, 2, "->") == 0) { i += 2; Emit({Tok::COMMENT, ""}); return; }
    size_t e = i;
    for (; e < t.size(); e++) {
      if (t.compare(e, 3, "-->") == 0) { Emit({Tok::COMMENT, NoNul(t.substr(i, e - i))}); i = e + 3; return; }
      if (t.compare(e, 4, "--!>") == 0) { Emit({Tok::COMMENT, NoNul(t.substr(i, e - i))}); i = e + 4; return; }
    }
    std::string s = t.substr(i);
    for (const char* x : {"--!", "--", "-"}) { if (s.ends_with(x)) { s.resize(s.size() - std::string(x).size()); break; } }
    Emit({Tok::COMMENT, NoNul(s)});
    i = t.size();
  }
  void Bogus() { const size_t e = std::min(t.find('>', i), t.size()); Emit({Tok::COMMENT, NoNul(t.substr(i, e - i))}); i = std::min(e + 1, t.size()); }
  void Doctype() {
    const size_t e = std::min(t.find('>', i), t.size());
    Tok k{Tok::DOCTYPE};
    size_t j = i;
    auto word = [&] { while (j < e && Space(t[j])) { j++; } const size_t b = j; while (j < e && !Space(t[j])) { j++; } return Lower(t.substr(b, j - b)); };
    auto quoted = [&](std::string& v) { while (j < e && Space(t[j])) { j++; } if (j >= e || (t[j] != '"' && t[j] != '\'')) { return false; } const char q = t[j++]; const size_t b = j; while (j < e && t[j] != q) { j++; } v = Lower(t.substr(b, j - b)); const bool ok = j < e; if (ok) { j++; } return ok; };
    k.s = word();
    k.odd = k.s != "html" || e == t.size();
    const std::string how = j < e ? word().substr(0, 6) : "";
    if (!how.empty()) {
      std::string pub, sys;
      const size_t from = Lower(t.substr(i, e - i)).find(how, k.s.size());
      j = i + from + how.size();
      bool hassys = false;
      if (how == "public") { k.odd |= !quoted(pub); hassys = quoted(sys); }
      else if (how == "system") { hassys = quoted(sys); k.odd |= !hassys; }
      else { k.odd = true; }
      static const char* const OLD[] = {"+//silmaril//dtd html pro v0r11 19970101//", "-//as//dtd html 3.0 aswedit + extensions//", "-//advasoft ltd//dtd html 3.0 aswedit + extensions//", "-//ietf//dtd html", "-//metrius//dtd metrius presentational//", "-//microsoft//dtd internet explorer", "-//netscape comm. corp.//dtd", "-//o'reilly and associates//dtd html", "-//sq//dtd html", "-//softquad", "-//spyglass//dtd html 2.0 extended//", "-//sun microsystems corp.//dtd hotjava", "-//w3c//dtd html 3", "-//w3c//dtd html 4.0 frameset//", "-//w3c//dtd html 4.0 transitional//", "-//w3c//dtd html experimental", "-//w3c//dtd w3 html", "-//w3o//dtd w3 html", "-//webtechs//dtd mozilla html"};
      for (const char* o : OLD) { k.odd |= pub.starts_with(o); }
      k.odd |= pub == "-/w3c/dtd html 4.0 transitional/en" || pub == "html" || pub == "-//w3o//dtd w3 html strict 3.0//en//" || sys == "http://www.ibm.com/data/dtd/v11/ibmxhtml1-transitional.dtd";
      k.odd |= !hassys && (pub.starts_with("-//w3c//dtd html 4.01 frameset//") || pub.starts_with("-//w3c//dtd html 4.01 transitional//"));
    }
    k.s = t.substr(i, e - i);
    i = std::min(e + 1, t.size());
    Emit(k);
  }
  //Where the element raw ends: </raw and a space, / or >. A script can hold one in <!-- <script> -->
  size_t RawEnd() const {
    const std::string end = "</" + raw;
    auto is = [&](size_t j, const std::string& w) { if (j + w.size() >= t.size()) { return false; } for (size_t k = 0; k < w.size(); k++) { if (Low(t[j + k]) != w[k]) { return false; } } const char c = t[j + w.size()]; return Space(c) || c == '/' || c == '>'; };
    if (In("to the end", raw)) { return t.size(); }
    int deep = 0;  //1: after <!--, 2: and a script begun in it
    for (size_t j = i; j < t.size(); j++) {
      if (In("script", raw)) {
        if (!deep && t.compare(j, 4, "<!--") == 0) { deep = 1; j += 1; continue; }  //<!--> is closed at once
        if (deep && t.compare(j, 3, "-->") == 0) { deep = 0; continue; }
        if (deep == 1 && is(j, "<" + raw)) { deep = 2; j += raw.size(); continue; }
        if (deep == 2 && is(j, end)) { deep = 1; j += raw.size() + 1; continue; }
      }
      if (deep < 2 && t[j] == '<' && is(j, end)) { return j; }
    }
    return t.size();
  }
  const Tok& Peek() {
    while (next >= ahead.size()) {
      ahead.clear();
      next = 0;
      if (i >= t.size()) { Emit({Tok::EOT}); break; }
      if (!raw.empty()) {
        const size_t e = RawEnd();
        std::string s;
        if (named) { while (i < e) { if (t[i] == '&') { if (const std::string c = Char(false); !c.empty()) { s += c; continue; } } s += t[i++]; } i = std::max(i, e); }
        else { s = t.substr(i, e - i); i = e; }
        Say(NoNul(s));
        raw.clear();
        continue;
      }
      if (t[i] == '<' && i + 1 < t.size()) {
        const char c = t[i + 1];
        if (Alpha(c)) { i++; if (!Tag(false)) { i = t.size(); } continue; }
        if (c == '/') {
          if (i + 2 >= t.size()) { Say("</"); i = t.size(); continue; }
          if (Alpha(t[i + 2])) { i += 2; if (!Tag(true)) { i = t.size(); } continue; }
          i += 2;
          if (t[i] == '>') { i++; continue; }
          Bogus();
          continue;
        }
        if (c == '!') {
          i += 2;
          if (t.compare(i, 2, "--") == 0) { i += 2; Comment(); }
          else if (Lower(t.substr(i, 7)) == "doctype") { i += 7; Doctype(); }
          else if (cdata && t.compare(i, 7, "[CDATA[") == 0) { const size_t e = std::min(t.find("]]>", i), t.size()); Say(t.substr(i + 7, e - i - 7)); i = std::min(e + 3, t.size()); }
          else { Bogus(); }
          continue;
        }
        if (c == '?') { i++; Bogus(); continue; }
      }
      std::string s;
      while (i < t.size()) {
        if (t[i] == '<' && (!s.empty() || (i + 1 < t.size() && (Alpha(t[i + 1]) || t[i + 1] == '/' || t[i + 1] == '!' || t[i + 1] == '?')))) { break; }
        if (t[i] == '&') { if (const std::string c = Char(false); !c.empty()) { s += c; continue; } }
        s += t[i++];
      }
      Say(s);
    }
    return ahead[next];
  }

  /******************** THE TREE ***********************/
  enum Mode { INITIAL, BEFORE, BEFORE_HEAD, IN_HEAD, IN_UNSCRIPTED, AFTER_HEAD, IN_BODY, IN_TABLE, IN_CAPTION, IN_COLUMNS, IN_ROWS, IN_ROW, IN_CELL, IN_TEMPLATE, AFTER_BODY, AFTER_ALL };
  Mode mode = INITIAL;
  std::vector<int> open, carried;    //elements not closed yet; those carried on, -1 a fence
  std::vector<Mode> templates;
  int headat = -1, format = -1;      //the head, the form
  bool foster = false;               //what comes goes before the table, not in it
  bool filling = false;              //in an element of text only
  bool dropnl = false;               //the first newline in it isn't text
  static constexpr int MOST_OPEN = 2048;  //past that, a tag that starts something isn't heeded: no page means it
  static constexpr int DEEPEST = 512;  //as Chromium: past that, what's in one is put beside it

  std::string& Name(int n) { return ns[n].s; }
  int Cur() const { return open.back(); }
  bool Own(int n, const char* g) const { return !ns[n].kind && In(g, ns[n].s); }
  bool Is(int n, const std::string& s) const { return !ns[n].kind && ns[n].s == s; }
  void Detach(int n) { if (ns[n].up >= 0) { std::erase(ns[ns[n].up].in, n); ns[n].up = -1; } }
  void Put(int n, int up, int before = -1) {
    Detach(n);
    ns[n].up = up;
    auto& v = ns[up].in;
    v.insert(before < 0 ? v.end() : std::ranges::find(v, before), n);
  }
  //Where the next thing goes: in what's open, or before a table that can't hold it
  std::pair<int, int> Place(int target = -1) {
    if (target < 0) { target = Cur(); }
    if (!foster || !(Own(target, "table") || Own(target, "rows") || Own(target, "row"))) { return {target, -1}; }
    for (int k = open.size() - 1; k >= 0; k--) {
      if (Own(open[k], "template")) { return {open[k], -1}; }
      if (!Own(open[k], "table")) { continue; }
      if (ns[open[k]].up >= 0) { return {ns[open[k]].up, open[k]}; }
      return {open[k - 1], -1};
    }
    return {open[0], -1};
  }
  int New(Node::K k, const std::string& s) { ns.push_back({k, -1, s}); return ns.size() - 1; }
  int Insert(const Tok& k, char kind = 0) {
    auto [up, before] = Place();
    if (open.size() > DEEPEST && ns[up].up > 0) { up = ns[up].up; before = -1; }
    const int n = New(Node::ELEMENT, k.s);
    ns[n].attrs = k.attrs;
    ns[n].kind = kind;
    Put(n, up, before);
    open.push_back(n);
    return n;
  }
  int Insert(const std::string& name) { return Insert(Tok{Tok::START, name}); }
  void Text(const std::string& s) {
    auto [up, before] = Place();
    if (up == 0) { return; }
    auto& v = ns[up].in;
    const auto at = before < 0 ? v.end() : std::ranges::find(v, before);
    if (at != v.begin() && ns[*(at - 1)].k == Node::TEXT) { ns[*(at - 1)].s += s; return; }
    const int n = New(Node::TEXT, s);
    Put(n, up, before);
  }
  void Note(const std::string& s, int up = -1) { const auto p = up < 0 ? Place() : std::pair{up, -1}; const int n = New(Node::COMMENT, s); Put(n, p.first, p.second); }

  void Pop() { open.pop_back(); }
  void PopTo(const char* g) { while (open.size() > 1) { const bool it = Own(Cur(), g); Pop(); if (it) { return; } } }
  void PopName(const std::string& s) { while (open.size() > 1) { const bool it = Is(Cur(), s); Pop(); if (it) { return; } } }
  enum Reach { USUAL, ITEMS, BUTTON, TABLE };
  bool Wall(int n, Reach r) const {
    if (r == TABLE) { return Own(n, "whole") || Own(n, "table") || Own(n, "template"); }
    if (ns[n].kind) { return In(ns[n].kind == 'm' ? "walls math" : "walls svg", ns[n].s); }
    return In("walls", ns[n].s) || (r == ITEMS && In("items", ns[n].s)) || (r == BUTTON && In("button", ns[n].s));
  }
  template <class F> bool Reaches(F&& is, Reach r = USUAL) const { for (int k = open.size() - 1; k >= 0; k--) { if (is(open[k])) { return true; } if (Wall(open[k], r)) { return false; } } return false; }
  bool Reached(const std::string& s, Reach r = USUAL) const { return Reaches([&](int n) { return Is(n, s); }, r); }
  bool ReachedAny(const char* g, Reach r = USUAL) const { return Reaches([&](int n) { return Own(n, g); }, r); }
  bool Opened(const char* g) const { return std::ranges::any_of(open, [&](int n) { return Own(n, g); }); }
  void EndOpen(const std::string& but = "", bool all = false) { while (!ns[Cur()].kind && Name(Cur()) != but && (In("may stay open", Name(Cur())) || (all && In("may stay open at the end", Name(Cur()))))) { Pop(); } }
  void EndParagraph() { if (ReachedAny("paragraph", BUTTON)) { EndOpen(One("paragraph")); PopTo("paragraph"); } }
  bool Special(int n) const { return ns[n].kind ? In(ns[n].kind == 'm' ? "walls math" : "walls svg", ns[n].s) : In("special", ns[n].s); }

  /* CARRIED ON: <b>, <a> and the like. One closed by something else goes on in what follows; one that ends inside a
     block it began outside is made two, one either side (the standard's adoption agency) */
  void Carry(int n) {
    int same = 0;
    for (int k = carried.size() - 1; k >= 0 && carried[k] >= 0; k--) {
      const Node &a = ns[carried[k]], &b = ns[n];
      if (a.s != b.s || a.attrs.size() != b.attrs.size() || !std::ranges::all_of(a.attrs, [&](const auto& x) { const std::string* v = b.Attr(x.first); return v && *v == x.second; })) { continue; }
      if (++same == 3) { carried.erase(carried.begin() + k); break; }
    }
    carried.push_back(n);
  }
  bool Opened(int n) const { return std::ranges::find(open, n) != open.end(); }
  void CarryOn() {
    int k = carried.size() - 1;
    if (k < 0 || carried[k] < 0 || Opened(carried[k])) { return; }
    while (k > 0 && carried[k - 1] >= 0 && !Opened(carried[k - 1])) { k--; }
    for (; k < carried.size(); k++) { Tok s{Tok::START, ns[carried[k]].s, ns[carried[k]].attrs}; carried[k] = Insert(s); }
  }
  void ToFence() { while (!carried.empty()) { const int n = carried.back(); carried.pop_back(); if (n < 0) { return; } } }
  int Copy(int n) { const int c = New(Node::ELEMENT, ns[n].s); ns[c].attrs = ns[n].attrs; return c; }
  void OtherEnd(const std::string& s) {
    for (int k = open.size() - 1; k > 0; k--) {
      if (Is(open[k], s)) { const int n = open[k]; EndOpen(s); while (open.size() > 1) { const int c = Cur(); Pop(); if (c == n) { break; } } return; }
      if (Special(open[k])) { return; }
    }
  }
  void EndCarried(const std::string& s) {
    if (Is(Cur(), s) && std::ranges::find(carried, Cur()) == carried.end()) { Pop(); return; }
    for (int round = 0; round < 8; round++) {
      int f = -1;
      for (int k = carried.size() - 1; k >= 0 && carried[k] >= 0 && f < 0; k--) { if (ns[carried[k]].s == s) { f = carried[k]; } }
      if (f < 0) { OtherEnd(s); return; }
      const auto at = std::ranges::find(open, f);
      if (at == open.end()) { std::erase(carried, f); return; }
      if (!Reaches([&](int n) { return n == f; })) { return; }
      const int fi = at - open.begin();
      int bi = -1;
      for (int k = fi + 1; k < open.size() && bi < 0; k++) { if (Special(open[k])) { bi = k; } }
      if (bi < 0) { open.resize(fi); std::erase(carried, f); return; }
      const int block = open[bi], common = open[fi - 1];
      int mark = std::ranges::find(carried, f) - carried.begin(), last = block;
      for (int k = bi - 1, count = 1; k > fi; k--, count++) {
        int n = open[k];
        auto c = std::ranges::find(carried, n);
        if (count > 3 && c != carried.end()) { if (c - carried.begin() < mark) { mark--; } carried.erase(c); c = carried.end(); }
        if (c == carried.end()) { open.erase(open.begin() + k); continue; }
        const int copy = Copy(n);
        *c = open[k] = copy;
        if (last == block) { mark = c - carried.begin() + 1; }
        Put(last, copy);
        last = copy;
      }
      const auto [up, before] = Place(common);
      Put(last, up, before);
      const int copy = Copy(f);
      const std::vector<int> kids = ns[block].in;
      for (int x : kids) { ns[x].up = copy; }
      ns[copy].in = kids;
      ns[block].in.clear();
      Put(copy, block);
      const int was = std::ranges::find(carried, f) - carried.begin();
      carried.insert(carried.begin() + mark, copy);
      carried.erase(carried.begin() + was + (mark <= was));
      std::erase(open, f);
      open.insert(std::ranges::find(open, block) + 1, copy);
    }
  }

  //What to expect next, by what's open: after a table or a template ends
  void Reset() {
    for (int k = open.size() - 1; k >= 0; k--) {
      const int n = open[k];
      if (ns[n].kind) { continue; }
      if (Own(n, "cell") && k > 0) { mode = IN_CELL; return; }
      if (Own(n, "row")) { mode = IN_ROW; return; }
      if (Own(n, "rows")) { mode = IN_ROWS; return; }
      if (Own(n, "caption")) { mode = IN_CAPTION; return; }
      if (Own(n, "columns")) { mode = IN_COLUMNS; return; }
      if (Own(n, "table")) { mode = IN_TABLE; return; }
      if (Own(n, "template")) { mode = templates.empty() ? IN_BODY : templates.back(); return; }
      if (Own(n, "head") && k > 0) { mode = IN_HEAD; return; }
      if (Own(n, "body")) { mode = IN_BODY; return; }
      if (Own(n, "whole")) { mode = headat < 0 ? BEFORE_HEAD : AFTER_HEAD; return; }
    }
    mode = IN_BODY;
  }
  void Fill(const Tok& k, bool chars) { Insert(k); filling = true; raw = k.s; named = chars; }  //an element of text only: it's read as such next
  void Merge(int n, const Tok& k) { for (const auto& a : k.attrs) { if (!ns[n].Attr(a.first)) { ns[n].attrs.push_back(a); } } }

  /* One tag or text at a time, by what's expected. false: to be taken again, by what's now expected */
  bool Take(const Tok& k) { return Take(k, mode); }
  bool Take(const Tok& k, Mode m) {
    using T = Tok;
    const bool start = k.k == T::START, end = k.k == T::END, tag = start || end;
    if (k.k == T::DOCTYPE && m != INITIAL) { return true; }
    switch (m) {
      case INITIAL:
        if (k.k == T::SPACE) { return true; }
        if (k.k == T::COMMENT) { Note(k.s, 0); return true; }
        mode = BEFORE;
        if (k.k == T::DOCTYPE) { old = k.odd; doctype = k.s; return true; }
        old = true;
        return false;
      case BEFORE:
        if (k.k == T::SPACE) { return true; }
        if (k.k == T::COMMENT) { Note(k.s, 0); return true; }
        if (end && !In("whole", k.s) && !In("head", k.s) && !In("body", k.s) && !In("break", k.s)) { return true; }
        {
          const bool it = start && In("whole", k.s);
          const int n = New(Node::ELEMENT, One("whole"));
          if (it) { ns[n].attrs = k.attrs; }
          Put(n, 0);
          open.push_back(n);
          mode = BEFORE_HEAD;
          return it;
        }
      case BEFORE_HEAD:
        if (k.k == T::SPACE) { return true; }
        if (k.k == T::COMMENT) { Note(k.s); return true; }
        if (start && In("whole", k.s)) { return Take(k, IN_BODY); }
        if (end && !In("whole", k.s) && !In("head", k.s) && !In("body", k.s) && !In("break", k.s)) { return true; }
        mode = IN_HEAD;
        if (start && In("head", k.s)) { headat = Insert(k); return true; }
        headat = Insert(One("head"));
        return false;
      case IN_HEAD:
        if (k.k == T::SPACE) { Text(k.s); return true; }
        if (k.k == T::COMMENT) { Note(k.s); return true; }
        if (start && In("whole", k.s)) { return Take(k, IN_BODY); }
        if (start && In("head", k.s)) { return true; }
        if (start && In("template", k.s)) { Insert(k); carried.push_back(-1); templates.push_back(IN_TEMPLATE); mode = IN_TEMPLATE; return true; }
        if (end && In("template", k.s)) {
          if (!Opened("template")) { return true; }
          EndOpen("", true);
          PopTo("template");
          ToFence();
          templates.pop_back();
          Reset();
          return true;
        }
        if (start && In("in head", k.s)) {
          if (In("alone", k.s)) { Insert(k); Pop(); }
          else if (In("words only", k.s)) { Fill(k, true); }
          else if (In("as it is", k.s)) { Fill(k, false); }
          else { Insert(k); mode = IN_UNSCRIPTED; }
          return true;
        }
        if (end && In("head", k.s)) { Pop(); mode = AFTER_HEAD; return true; }
        if (end && !In("whole", k.s) && !In("body", k.s) && !In("break", k.s)) { return true; }
        Pop();
        mode = AFTER_HEAD;
        return false;
      case IN_UNSCRIPTED:
        if (start && In("whole", k.s)) { return Take(k, IN_BODY); }
        if (end && In("unscripted", k.s)) { Pop(); mode = IN_HEAD; return true; }
        if (k.k == T::SPACE || k.k == T::COMMENT || (start && In("in head", k.s) && !In("unscripted", k.s) && !In("words only", k.s) && !In("script", k.s) && !In("template", k.s) && One("in head") != k.s)) { return Take(k, IN_HEAD); }
        if ((start && (In("head", k.s) || In("unscripted", k.s))) || (end && !In("break", k.s))) { return true; }
        Pop();
        mode = IN_HEAD;
        return false;
      case AFTER_HEAD:
        if (k.k == T::SPACE) { Text(k.s); return true; }
        if (k.k == T::COMMENT) { Note(k.s); return true; }
        if (start && In("whole", k.s)) { return Take(k, IN_BODY); }
        if (start && In("body", k.s)) { Insert(k); mode = IN_BODY; return true; }
        if (start && In("in head", k.s) && !In("unscripted", k.s)) {
          open.push_back(headat);
          Take(k, IN_HEAD);
          open.erase(std::ranges::find(open, headat));
          return true;
        }
        if (end && In("template", k.s)) { return Take(k, IN_HEAD); }
        if ((start && In("head", k.s)) || (end && !In("whole", k.s) && !In("body", k.s) && !In("break", k.s))) { return true; }
        Insert(One("body"));
        mode = IN_BODY;
        return false;
      case IN_BODY: return Body(k);
      case IN_TABLE: return Table(k);
      case IN_CAPTION:
        if ((end && (In("caption", k.s) || In("table", k.s))) || (start && (In("caption", k.s) || In("columns", k.s) || In("column", k.s) || In("rows", k.s) || In("row", k.s) || In("cell", k.s)))) {
          if (!ReachedAny("caption", TABLE)) { return true; }
          EndOpen();
          PopTo("caption");
          ToFence();
          mode = IN_TABLE;
          return end && In("caption", k.s);
        }
        if (end && (In("body", k.s) || In("columns", k.s) || In("column", k.s) || In("whole", k.s) || In("rows", k.s) || In("row", k.s) || In("cell", k.s))) { return true; }
        return Body(k);
      case IN_COLUMNS:
        if (k.k == T::SPACE) { Text(k.s); return true; }
        if (k.k == T::COMMENT) { Note(k.s); return true; }
        if (start && In("whole", k.s)) { return Body(k); }
        if (start && In("column", k.s)) { Insert(k); Pop(); return true; }
        if (tag && In("template", k.s)) { return Take(k, IN_HEAD); }
        if (end && In("column", k.s)) { return true; }
        if (k.k == T::EOT) { return Body(k); }
        if (!Own(Cur(), "columns")) { return true; }
        Pop();
        mode = IN_TABLE;
        return end && In("columns", k.s);
      case IN_ROWS:
        if (start && In("row", k.s)) { BackTo("rows"); Insert(k); mode = IN_ROW; return true; }
        if (start && In("cell", k.s)) { BackTo("rows"); Insert(One("row")); mode = IN_ROW; return false; }
        if (end && In("rows", k.s)) { if (Reached(k.s, TABLE)) { BackTo("rows"); Pop(); mode = IN_TABLE; } return true; }
        if ((start && (In("caption", k.s) || In("columns", k.s) || In("column", k.s) || In("rows", k.s))) || (end && In("table", k.s))) {
          if (!ReachedAny("rows", TABLE)) { return true; }
          BackTo("rows");
          Pop();
          mode = IN_TABLE;
          return false;
        }
        if (end && (In("body", k.s) || In("caption", k.s) || In("columns", k.s) || In("column", k.s) || In("whole", k.s) || In("cell", k.s) || In("row", k.s))) { return true; }
        return Table(k);
      case IN_ROW:
        if (start && In("cell", k.s)) { BackTo("row"); Insert(k); mode = IN_CELL; carried.push_back(-1); return true; }
        if ((end && (In("row", k.s) || In("table", k.s) || In("rows", k.s))) || (start && (In("caption", k.s) || In("columns", k.s) || In("column", k.s) || In("rows", k.s) || In("row", k.s)))) {
          if (end && In("rows", k.s) && !Reached(k.s, TABLE)) { return true; }
          if (!ReachedAny("row", TABLE)) { return true; }
          BackTo("row");
          Pop();
          mode = IN_ROWS;
          return end && In("row", k.s);
        }
        if (end && (In("body", k.s) || In("caption", k.s) || In("columns", k.s) || In("column", k.s) || In("whole", k.s) || In("cell", k.s))) { return true; }
        return Table(k);
      case IN_CELL: {
        const bool ends = end && (In("table", k.s) || In("rows", k.s) || In("row", k.s));
        if (end && In("cell", k.s)) {
          if (!Reached(k.s, TABLE)) { return true; }
          EndOpen();
          PopName(k.s);
          ToFence();
          mode = IN_ROW;
          return true;
        }
        if (ends || (start && (In("caption", k.s) || In("columns", k.s) || In("column", k.s) || In("rows", k.s) || In("row", k.s) || In("cell", k.s)))) {
          if (ends && !Reached(k.s, TABLE)) { return true; }
          if (!ends && !ReachedAny("cell", TABLE)) { return true; }
          EndOpen();
          PopTo("cell");
          ToFence();
          mode = IN_ROW;
          return false;
        }
        if (end && (In("body", k.s) || In("caption", k.s) || In("columns", k.s) || In("column", k.s) || In("whole", k.s))) { return true; }
        return Body(k);
      }
      case IN_TEMPLATE: {
        if (k.k == T::EOT) {
          if (!Opened("template")) { return true; }
          PopTo("template");
          ToFence();
          templates.pop_back();
          Reset();
          return false;
        }
        if (!tag) { return Body(k); }
        if ((start && In("in head", k.s) && !In("unscripted", k.s)) || (end && In("template", k.s))) { return Take(k, IN_HEAD); }
        if (end) { return true; }
        const Mode to = In("caption", k.s) || In("columns", k.s) || In("rows", k.s) ? IN_TABLE : In("column", k.s) ? IN_COLUMNS : In("row", k.s) ? IN_ROWS : In("cell", k.s) ? IN_ROW : IN_BODY;
        templates.back() = to;
        mode = to;
        return false;
      }
      case AFTER_BODY:
        if (k.k == T::SPACE || (start && In("whole", k.s))) { return Body(k); }
        if (k.k == T::COMMENT) { Note(k.s, open[0]); return true; }
        if (end && In("whole", k.s)) { mode = AFTER_ALL; return true; }
        if (k.k == T::EOT) { return true; }
        mode = IN_BODY;
        return false;
      case AFTER_ALL:
        if (k.k == T::COMMENT) { Note(k.s, 0); return true; }
        if (k.k == T::SPACE || (start && In("whole", k.s))) { return Body(k); }
        if (k.k == T::EOT) { return true; }
        mode = IN_BODY;
        return false;
    }
    return true;
  }
  void BackTo(const char* g) { while (!Own(Cur(), g) && !Own(Cur(), "template") && !Own(Cur(), "whole")) { Pop(); } }

  std::string pending;  //text straight in a table: only spaces stay
  bool Table(const Tok& k) {
    using T = Tok;
    const bool start = k.k == T::START, end = k.k == T::END;
    if (k.k == T::NUL) { return true; }
    if (k.k == T::SPACE || k.k == T::CHARS) {
      if (!(Own(Cur(), "table") || Own(Cur(), "rows") || Own(Cur(), "row") || Own(Cur(), "template"))) { return Fostered(k); }
      bool only = k.k == T::SPACE;  //all the text up to the next tag goes together
      std::vector<Tok> all = {k};
      while (next + 1 < ahead.size() && (ahead[next + 1].k == T::SPACE || ahead[next + 1].k == T::CHARS || ahead[next + 1].k == T::NUL)) { next++; if (ahead[next].k != T::NUL) { all.push_back(ahead[next]); only &= ahead[next].k == T::SPACE; } }
      if (only) { for (const Tok& x : all) { Text(x.s); } } else { for (const Tok& x : all) { Fostered(x); } }
      return true;
    }
    if (k.k == T::COMMENT) { Note(k.s); return true; }
    if (start) {
      if (In("caption", k.s)) { BackTo("table"); carried.push_back(-1); Insert(k); mode = IN_CAPTION; return true; }
      if (In("columns", k.s)) { BackTo("table"); Insert(k); mode = IN_COLUMNS; return true; }
      if (In("column", k.s)) { BackTo("table"); Insert(One("columns")); mode = IN_COLUMNS; return false; }
      if (In("rows", k.s)) { BackTo("table"); Insert(k); mode = IN_ROWS; return true; }
      if (In("cell", k.s) || In("row", k.s)) { BackTo("table"); Insert(One("rows")); mode = IN_ROWS; return false; }
      if (In("table", k.s)) { if (!ReachedAny("table", TABLE)) { return true; } PopTo("table"); Reset(); return false; }
      if (In("in table too", k.s)) { return Take(k, IN_HEAD); }
      const auto type = std::ranges::find(k.attrs, "type", [](const auto& a) { return a.first; });
      if (In("input", k.s) && type != k.attrs.end() && Lower(type->second) == "hidden") { Insert(k); Pop(); return true; }
      if (In("form", k.s)) { if (!Opened("template") && format < 0) { format = Insert(k); Pop(); } return true; }
    }
    if (end) {
      if (In("table", k.s)) { if (ReachedAny("table", TABLE)) { PopTo("table"); Reset(); } return true; }
      if (In("body", k.s) || In("caption", k.s) || In("columns", k.s) || In("column", k.s) || In("whole", k.s) || In("rows", k.s) || In("cell", k.s) || In("row", k.s)) { return true; }
      if (In("template", k.s)) { return Take(k, IN_HEAD); }
    }
    if (k.k == T::EOT) { return Body(k); }
    return Fostered(k);
  }
  bool Fostered(const Tok& k) { foster = true; const bool r = Body(k); foster = false; return r; }

  bool Body(const Tok& k) {
    using T = Tok;
    if (k.k == T::NUL || k.k == T::DOCTYPE) { return true; }
    if (k.k == T::SPACE || k.k == T::CHARS) { CarryOn(); Text(k.s); return true; }
    if (k.k == T::COMMENT) { Note(k.s); return true; }
    if (k.k == T::EOT) { return templates.empty() ? true : Take(k, IN_TEMPLATE); }
    const std::string& s = k.s;
    if (k.k == T::START) {
      if (In("whole", s)) { if (!Opened("template")) { Merge(open[0], k); } return true; }
      if (In("in head", s) && !In("unscripted", s) ) { return Take(k, IN_HEAD); }
      if (In("body", s)) { if (open.size() > 1 && Own(open[1], "body") && !Opened("template")) { Merge(open[1], k); } return true; }
      if (In("no place in body", s) || In("caption", s) || In("columns", s) || In("column", s) || In("rows", s) || In("row", s) || In("cell", s) || In("head", s)) { return true; }
      if (In("ends paragraph", s)) { EndParagraph(); Insert(k); return true; }
      if (In("heading", s)) { EndParagraph(); if (Own(Cur(), "heading")) { Pop(); } Insert(k); return true; }
      if (In("first newline dropped", s)) { EndParagraph(); Insert(k); dropnl = true; return true; }
      if (In("form", s)) {
        if (format >= 0 && !Opened("template")) { return true; }
        EndParagraph();
        const int n = Insert(k);
        if (!Opened("template")) { format = n; }
        return true;
      }
      if (In("item", s) || In("entry", s)) {
        const char* g = In("item", s) ? "item" : "entry";
        for (int j = open.size() - 1; j >= 0; j--) {
          if (Own(open[j], g)) { const std::string n = Name(open[j]); EndOpen(n); PopName(n); break; }
          if (Special(open[j]) && !(!ns[open[j]].kind && In("items go past", Name(open[j])))) { break; }
        }
        EndParagraph();
        Insert(k);
        return true;
      }
      if (In("to the end", s)) { EndParagraph(); Fill(k, false); return true; }
      if (In("button", s)) { if (ReachedAny("button")) { EndOpen(); PopTo("button"); } CarryOn(); Insert(k); return true; }
      if (In("carried once", s)) {
        for (int j = carried.size() - 1; j >= 0 && carried[j] >= 0; j--) {
          if (ns[carried[j]].s != s) { continue; }
          const int n = carried[j];
          EndCarried(s);
          std::erase(carried, n);
          std::erase(open, n);
          break;
        }
      }
      if (In("carried", s)) {
        CarryOn();
        if (In("carried once in scope", s) && Reached(s)) { EndCarried(s); CarryOn(); }
        Carry(Insert(k));
        return true;
      }
      if (In("fenced", s)) { CarryOn(); Insert(k); carried.push_back(-1); return true; }
      if (In("table", s)) { if (!old) { EndParagraph(); } Insert(k); mode = IN_TABLE; return true; }
      if (In("division", s)) { EndParagraph(); if (ReachedAny("select")) { EndOpen(); } Insert(k); Pop(); return true; }
      for (const std::string& x : Group("taken as")) { if (x.starts_with(s + "=")) { Tok y = k; y.s = x.substr(s.size() + 1); return Body(y); } }
      if (In("input", s) && ReachedAny("select")) { PopTo("select"); }
      if (In("alone", s)) { if (!In("alone, nothing carried", s)) { CarryOn(); } Insert(k); Pop(); return true; }
      if (In("words only", s)) { Fill(k, true); dropnl = In("newline dropped too", s); return true; }
      if (In("as it is", s)) { if (In("as it is, by itself", s)) { EndParagraph(); CarryOn(); } Fill(k, false); return true; }
      if (In("select", s)) { if (ReachedAny("select")) { PopTo("select"); return true; } CarryOn(); Insert(k); return true; }
      if (In("option", s)) { if (ReachedAny("select")) { EndOpen(One("option group")); } else if (Own(Cur(), "option")) { Pop(); } CarryOn(); Insert(k); return true; }
      if (In("option group", s)) { if (ReachedAny("select")) { EndOpen(); } else if (Own(Cur(), "option")) { Pop(); } CarryOn(); Insert(k); return true; }
      if (In("ruby base", s)) { if (ReachedAny("ruby")) { EndOpen(); } Insert(k); return true; }
      if (In("ruby text", s)) { if (ReachedAny("ruby")) { EndOpen(One("ruby text group")); } Insert(k); return true; }
      if (In("drawing", s) || In("formula", s)) { CarryOn(); Insert(Named(k, In("drawing", s) ? 's' : 'm'), In("drawing", s) ? 's' : 'm'); if (k.closed) { Pop(); } return true; }
      CarryOn();
      Insert(k);
      return true;
    }
    //what ends
    if (In("template", s)) { return Take(k, IN_HEAD); }
    if (In("body", s) || In("whole", s)) { if (!ReachedAny("body")) { return true; } mode = AFTER_BODY; return In("body", s); }
    if (In("form", s)) {
      if (Opened("template")) { if (ReachedAny("form")) { EndOpen(); PopTo("form"); } return true; }
      const int n = std::exchange(format, -1);
      if (n < 0 || !Reaches([&](int x) { return x == n; })) { return true; }
      EndOpen();
      std::erase(open, n);
      return true;
    }
    if (In("paragraph", s)) { if (!ReachedAny("paragraph", BUTTON)) { Insert(One("paragraph")); } EndParagraph(); return true; }
    if (In("item", s)) { if (Reached(s, ITEMS)) { EndOpen(s); PopName(s); } return true; }
    if (In("entry", s)) { if (Reached(s)) { EndOpen(s); PopName(s); } return true; }
    if (In("heading", s)) { if (ReachedAny("heading")) { EndOpen(); PopTo("heading"); } return true; }
    if (In("carried", s)) { EndCarried(s); return true; }
    if (In("fenced", s)) { if (Reached(s)) { EndOpen(); PopName(s); ToFence(); } return true; }
    if (In("break", s)) { CarryOn(); Insert(s); Pop(); return true; }
    if (In("ends paragraph", s) || In("first newline dropped", s) || In("button", s) || In("select", s)) { if (Reached(s)) { EndOpen(); PopName(s); } return true; }
    OtherEnd(s);
    return true;
  }

  /* DRAWINGS AND FORMULAS: another language's elements in the page, their names as that language has them */
  Tok Named(Tok k, char kind) const {
    auto as = [&](const char* g, std::string& n) { for (const std::string& x : Group(g)) { if (Lower(x) == n) { n = x; return; } } };
    if (kind == 's') { as("drawing names", k.s); for (auto& a : k.attrs) { as("drawing attributes", a.first); } }
    else { for (auto& a : k.attrs) { as("formula attributes", a.first); } }
    return k;
  }
  bool TextIn(int n) const { return ns[n].kind == 'm' && In("walls math", ns[n].s) && !In("formula notes", ns[n].s); }  //a formula's own words
  bool PageIn(int n) const {
    if (ns[n].kind == 's') { return In("walls svg", ns[n].s); }
    if (ns[n].kind != 'm' || !In("formula notes", ns[n].s)) { return false; }
    const std::string* e = ns[n].Attr("encoding");
    return e && (Lower(*e) == "text/html" || Lower(*e) == "application/xhtml+xml");
  }
  bool Foreign(const Tok& k) const {
    if (open.empty() || !ns[Cur()].kind || k.k == Tok::EOT) { return false; }
    const bool words = k.k == Tok::SPACE || k.k == Tok::CHARS || k.k == Tok::NUL;
    if (TextIn(Cur()) && ((k.k == Tok::START && !In("formula signs", k.s)) || words)) { return false; }
    if (ns[Cur()].kind == 'm' && In("formula notes", ns[Cur()].s) && k.k == Tok::START && In("drawing", k.s)) { return false; }
    return !(PageIn(Cur()) && (k.k == Tok::START || words));
  }
  bool InForeign(const Tok& k) {
    if (k.k == Tok::NUL) { std::string s; for (size_t j = 0; j < k.s.size(); j++) { s += GONE; } Text(s); return true; }
    if (k.k == Tok::SPACE || k.k == Tok::CHARS) { Text(k.s); return true; }
    if (k.k == Tok::COMMENT) { Note(k.s); return true; }
    if (k.k == Tok::DOCTYPE) { return true; }
    const bool with = std::ranges::any_of(k.attrs, [&](const auto& a) { return In("leaves drawing with", k.s + "=" + a.first); });
    if ((k.k == Tok::START && (In("leaves drawing", k.s) || with)) || (k.k == Tok::END && (In("break", k.s) || In("paragraph", k.s)))) {
      while (ns[Cur()].kind && !TextIn(Cur()) && !PageIn(Cur())) { Pop(); }
      return Take(k, mode);
    }
    if (k.k == Tok::START) { const char kind = ns[Cur()].kind; Insert(Named(k, kind), kind); if (k.closed) { Pop(); } return true; }
    for (int j = open.size() - 1; j > 0; j--) {
      if (Lower(Name(open[j])) == k.s) { open.resize(j); return true; }
      if (!ns[open[j - 1]].kind) { return Take(k, mode); }
    }
    return true;
  }

  void Plain() {
    cdata = true;
    open = {0};
    for (;; next++) {
      const Tok k = Peek();
      if (k.k == Tok::EOT) { break; }
      if (k.k == Tok::SPACE || k.k == Tok::CHARS) { if (!ns[Cur()].in.empty() && ns[ns[Cur()].in.back()].k == Node::TEXT) { ns[ns[Cur()].in.back()].s += k.s; } else { Put(New(Node::TEXT, k.s), Cur()); } }
      if (k.k == Tok::COMMENT && !k.s.starts_with("?")) { Note(k.s, Cur()); }
      if (k.k == Tok::START) { const int n = New(Node::ELEMENT, k.s); ns[n].attrs = k.attrs; Put(n, open.size() > DEEPEST ? ns[Cur()].up : Cur()); if (!k.closed) { open.push_back(n); } }
      if (k.k == Tok::END) { for (int j = open.size() - 1; j > 0; j--) { if (Is(open[j], k.s)) { open.resize(j); break; } } }
    }
    t.clear();
    ahead.clear();
  }
  //The tree of a page
  void Read(const std::string& text) {
    t.clear();
    t.reserve(text.size());
    for (size_t j = 0; j < text.size(); j++) { if (text[j] != '\r') { t += text[j]; } else if (j + 1 >= text.size() || text[j + 1] != '\n') { t += '\n'; } }
    i = next = 0;
    ns.clear(); ahead.clear(); open.clear(); carried.clear(); templates.clear(); raw.clear(); doctype.clear();
    mode = INITIAL;
    headat = format = -1;
    foster = dropnl = filling = old = cdata = false;
    New(Node::ELEMENT, "");
    if (plain) { Plain(); return; }
    for (;;) {
      cdata = !open.empty() && ns[Cur()].kind;
      const bool inraw = filling;
      Tok k = Peek();
      if (dropnl) { dropnl = false; if (k.k == Tok::SPACE && k.s[0] == '\n') { k.s.erase(0, 1); if (k.s.empty()) { next++; continue; } } }
      if (inraw && (k.k == Tok::SPACE || k.k == Tok::CHARS)) {  //all of it is its text
        for (; next < ahead.size(); next++) { Text(k.s); if (next + 1 < ahead.size()) { k = ahead[next + 1]; } }
        TakeEnd();
        continue;
      }
      if (inraw) { TakeEnd(); continue; }
      if (k.k == Tok::START && open.size() > MOST_OPEN && !In("as it is", k.s) && !In("words only", k.s)) { next++; continue; }
      const int last = next;
      int turns = 0;
      while (!(Foreign(k) ? InForeign(k) : Take(k)) && ++turns < 100) { }
      if (k.k == Tok::EOT) { break; }
      next = std::max<int>(next, last) + 1;
    }
    t.clear();
    ahead.clear();
  }
  //After an element of only text: its own end, taken whatever's expected
  void TakeEnd() {
    filling = false;
    const Tok k = Peek();
    if (k.k == Tok::END && Is(Cur(), k.s)) { next++; }
    Pop();
  }
};
