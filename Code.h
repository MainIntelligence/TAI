#pragma once
#include <algorithm>
#include <array>
#include <cctype>
#include <charconv>
#include <cmath>
#include <cstring>
#include <functional>
#include <fstream>
#include <map>
#include <set>
#include <string>
#include <vector>
#include <utility>
#include "Big.h"
#include "Tree.h"

/******************** COMPUTER LANGUAGES ***********************/
/* Reads a program's text into its meaning, and writes a meaning as text (docs/superpowers/specs, computer languages design).
   One reader and one writer for every language. What a language's are is in two places:
     ROWS   Data/code/<language>.txt: its forms, each beside what it means, had from those above it in the tree
            (Data/code/programming language.txt tells how a row is written)
     FACTS  the tree's (statement ending, block marking): what <end> and <S: statement*> are in this language, a mark
            (Data/code/marks.txt), a newline, or indentation
   So a language only told of (Zed uses periods. Zed uses indentation) is read by what it shares with those above it.
   What a program means is a term of concepts under computing; how it was written, where that isn't the first way in the
   rows, is kept beside it (CodeMark: which form, comments), as Flavor.h does for sentences. Reading ends by writing it
   back: the same marks and words, or it isn't read. Types aren't checked here, nor names looked for
   LIBRARIES (Data/code/<language> library.txt): #include <stdio.h> isn't read as text, it brings in the rows under that name,
   and functions given in the language itself. A file of the program's own is read (Program.files). DEFINED: #define is read as
   a name for a value, and checked: put in as text, as the language does it, the program has to come to the same meaning
   TEXTS (quotes:): where a language has several ways to write a text, its meaning is what it holds, written between " with
   the usual \n; how it was written is a mark. WOVEN: `a ${x} b`, pieces with values between them. UNSAID ENDS: a rule lets a
   line's end close a statement where nothing more of it could be read, as if the mark were there
   TONGUES: a spoken language says a program's steps the same way, by rows of its own (Data/lang/<language>/programs.txt):
   a step a line, what's inside one indented (Explain.h) */

//How one place of a program was written. where: the slots down to it (S0.A.V, ^ through one that is all its row means)
struct CodeMark {
  std::string where, what, val;  //what: form (val: its row), spelled (val: a number as it was: 0x1F), written S (val: a word S as it was: 'a', f'), unsaid (an end), or a comment: after (on the line of the word before), before (on that of the word after), above (its own line)
  bool operator==(const CodeMark&) const = default;
};
struct Program {
  std::string lang;
  uint32_t term = 0;            //0: not read, err says why
  std::vector<CodeMark> marks;
  std::map<std::pair<int, uint32_t>, std::vector<int>> lines;  //what's done, in which part of the whole: the lines it's on, in order
  std::string from;             //the folder it's in, for files it includes ("": none)
  std::map<std::string, uint32_t> files;  //what each of those means
  std::string err;
};

struct CodeLang {
  struct Part {
    enum K { FIXED, END, LINE, SLOT, BLOCK, HERE, NOT } k = FIXED;  //LINE: the line's end (#define); HERE: on the same line as the word before; NOT: before a slot, what it can't start with (s)
    std::string s;       //the mark or word; a slot's name (N T for a declared one: the name, and its type)
    int cat = -1, lvl = -1;
    bool list = false, some = false, comma = false, shared = false;  //*, +, commas between, the type said once for all
    bool own = false;    //only what a form of the slot's category means, not what one passes on (whether: x < 3, not x)
    bool other = false;  //only what no form of the row's own category means (x is not zero: x, not a comparison)
    bool kind = false;   //what's declared is a name for a kind (typedef)
    bool sp = false;     //a space before it
  };
  struct Row {
    int cat = 0, lvl = 99;
    std::vector<Part> parts;
    uint32_t mean = 0;   //slots as symbols (SlotSym), concepts as words
    bool left = false;   //starts with its own category: a - b, a[i]
    std::string pass;    //the slot that's all it means: (x) is x
    std::string key;     //category and parts, slots' names aside: what's replaced by a row below in the tree
    std::string text;    //its parts, as a mark names it
  };
  std::string name, dir, err;
  std::vector<std::string> cats;               //category names by number
  std::vector<Row> rows;                       //its own first, then those had from above
  std::vector<std::vector<int>> of;            //category => its rows, in order
  std::set<std::string> marks, words;          //every fixed mark and word
  std::vector<std::pair<std::string, std::string>> comments;  //what starts and what ends one ("": the line's end)
  char text = 0, character = 0;                //what's round a text, a character
  std::vector<std::string> quotes;             //TEXTS: what can be round one, the first the usual
  struct { std::string open, close, in, out; } woven;  //WOVEN: round it, and round a value in it
  std::string rawmarks, letters;               //before a text where \ is itself; what else a name can have in it
  std::set<std::string> softs;                 //words that can be names too
  std::string joiner;                          //what puts two lines on one (Python's ;)
  int wide = 2;                                //how far a block is indented
  struct Around { std::string s; bool before = false; uint32_t concept_ = 0; Part slot; };
  std::vector<Around> around;                  //what goes round a declared name: * before, [L] after
  std::string end, open, close, endname;       //FACTS: marks; endname: how the ending is called, for errors
  bool newline = false, indent = false;        //statements end with the line; blocks are indented
  bool tongue = false;                         //a spoken language: capitals, `a` for a name that's a word of it too, it's one word
  std::vector<std::array<std::string, 3>> joins;  //two of its words written as one: de le = du
  std::set<uint32_t> said;                     //the concepts its rows name
  std::set<std::string> rules, numbers;        //what it does its own way that's no form (Program.h asks), and how numbers can be spelled
  std::string headmark;                        //what comes before a library's name in < >
  std::map<std::string, std::vector<std::string>> libs;  //LIBRARIES: header => its lines
  std::set<std::string> had, libkeys;          //those brought in, and their rows' keys
  std::map<std::string, std::string> given;    //functions they give in the language itself
  std::vector<std::vector<int>> first;         //category => rows in the order they're read: a library's names before any name
  bool soft = false;                           //reading a library's rows: their words aren't reserved

  /******************** LOADING ***********************/
  bool Fail(const std::string& e) { if (err.empty()) { err = e; } return false; }
  int Cat(const std::string& n) {
    for (int i = 0; i < cats.size(); i++) { if (cats[i] == n) { return i; } }
    cats.push_back(n);
    return cats.size() - 1;
  }
  static bool IsWordy(const std::string& w) { return !w.empty() && (std::isalnum((unsigned char)w[0]) || w[0] == '_' || (unsigned char)w[0] >= 0x80); }
  static bool Letter(char c) { return std::isalnum((unsigned char)c) || c == '_' || (unsigned char)c >= 0x80; }
  bool Lettered(char c) const { return Letter(c) || (c && letters.find(c) != std::string::npos); }
  bool Reserved(const std::string& w) const { return words.contains(w) && !softs.contains(w); }
  bool InWord(const std::string& t, size_t i) const { return Lettered(t[i]) || (tongue && t[i] == '\'' && i > 0 && i + 1 < t.size() && Letter(t[i - 1]) && Letter(t[i + 1])); }  //it's
  static uint32_t SlotSym(const std::string& n) { return MkSym(syms.Get("\x01" + n)); }
  static std::string SlotName(uint32_t t) {  //the slot t stands for ("..." after it: all of them), "" if none
    const Term x = terms.Get(t);
    if (x.k != TK::Sym || x.s) { return ""; }
    const std::string n = syms.Name(x.v);
    return n.starts_with("\x01") ? n.substr(1) : "";
  }
  static uint32_t Language(const std::string& lang) {  //the sense that's a computer language: Python, not a python
    for (uint32_t s : tree.SensesOf(lang)) { if (CORE(computer_language) && tree.IsAnc(tree.senses[s].node, CORE(computer_language))) { return tree.senses[s].node; } }
    return 0;
  }
  static uint32_t Concept(const std::string& key) {  //the word of a concept under computing, 0 if none
    for (uint32_t s : tree.SensesOf(key)) { if (CORE(computing) && tree.nodes[tree.senses[s].node].live && tree.IsAnc(tree.senses[s].node, CORE(computing))) { return MkWord(tree.senses[s].sym, s); } }
    return 0;
  }
  static std::string Trim(std::string s) {
    while (!s.empty() && std::isspace((unsigned char)s.back())) { s.pop_back(); }
    size_t i = 0;
    while (i < s.size() && std::isspace((unsigned char)s[i])) { i++; }
    return s.substr(i);
  }

  //A slot's inside: X: value 13*, or D: declaring+, shared
  bool ReadSlot(const std::string& in, Part& p) {
    const size_t c = in.find(':');
    p.s = Trim(in.substr(0, c));
    std::string r = Trim(in.substr(c + 1));
    if (r.ends_with(", own")) { p.own = true; r.resize(r.size() - 5); }
    if (r.ends_with(", else")) { p.other = true; r.resize(r.size() - 6); }
    if (r.ends_with(", kind")) { p.kind = true; r.resize(r.size() - 6); }
    if (r.ends_with(", shared")) { p.shared = true; r.resize(r.size() - 7); }
    if (r.ends_with(",")) { p.comma = true; r.pop_back(); }
    if (r.ends_with("*") || r.ends_with("+")) { p.list = true; p.some = r.back() == '+'; r.pop_back(); }
    r = Trim(r);
    if (const size_t sp = r.rfind(' '); sp != std::string::npos && std::isdigit((unsigned char)r[sp + 1])) { p.lvl = std::stoi(r.substr(sp + 1)); r = r.substr(0, sp); }
    if (r.empty()) { return false; }
    p.cat = Cat(r);
    return true;
  }
  bool ReadParts(const std::string& s, std::vector<Part>& out) {
    bool sp = false;
    for (size_t i = 0; i < s.size();) {
      if (s[i] == ' ') { sp = true; i++; continue; }
      Part p;
      p.sp = sp && !out.empty();
      sp = false;
      const bool slot = s[i] == '[' && i + 1 < s.size() && std::isupper((unsigned char)s[i + 1]);
      const bool block = s[i] == '<' && i + 2 < s.size() && std::isupper((unsigned char)s[i + 1]) && s[i + 2] == ':';
      if (s.compare(i, 5, "<end>") == 0) { p.k = Part::END; i += 5; }
      else if (s.compare(i, 6, "<line>") == 0) { p.k = Part::LINE; i += 6; }
      else if (s.compare(i, 6, "<here>") == 0) { p.k = Part::HERE; i += 6; }
      else if (s.compare(i, 5, "<not ") == 0) {
        const size_t e = s.find('>', i);
        if (e == std::string::npos) { return false; }
        p.k = Part::NOT;
        p.s = " " + s.substr(i + 5, e - i - 5) + " ";
        i = e + 1;
      }
      else if (slot || block) {
        const size_t e = s.find(slot ? ']' : '>', i);
        p.k = slot ? Part::SLOT : Part::BLOCK;
        if (e == std::string::npos || s.find(':', i) > e || !ReadSlot(s.substr(i + 1, e - i - 1), p)) { return false; }
        i = e + 1;
      }
      else if (s[i] == '"') {
        size_t e = i + 1;
        for (; e < s.size() && s[e] != '"'; e++) { if (s[e] == '\\' && e + 1 < s.size() && s[e + 1] == '"') { e++; } p.s += s[e]; }  //"f\"": f"
        if (e >= s.size() || p.s.empty()) { return false; }
        i = e + 1;
      }
      else {
        size_t e = i + 1;
        if (Letter(s[i])) { while (e < s.size() && InWord(s, e)) { e++; } }
        else if (!std::strchr("(){};,", s[i])) {  //these always stand alone
          while (e < s.size() && !Letter(s[e]) && !std::strchr(" \"(){};,", s[e]) && !(s[e] == '[' && e + 1 < s.size() && std::isupper((unsigned char)s[e + 1])) && s.compare(e, 5, "<end>") != 0) { e++; }
        }
        p.s = s.substr(i, e - i);
        i = e;
        for (const auto& j : joins) { if (j[2] == p.s) { p.s = j[0]; out.push_back(p); p.s = j[1]; p.sp = true; break; } }
      }
      out.push_back(p);
    }
    return true;
  }
  //A meaning: key(a, b...), a slot, a number; slots: those the row has
  uint32_t ReadMeaning(const std::string& s, size_t& i, const std::set<std::string>& slots, std::string& bad) {
    while (i < s.size() && s[i] == ' ') { i++; }
    size_t e = i;
    while (e < s.size() && !std::strchr("(), ", s[e])) { e++; }
    const std::string w = s.substr(i, e - i);
    i = e;
    uint32_t h = 0;
    if (std::string n = w.ends_with("...") ? w.substr(0, w.size() - 3) : w; slots.contains(n)) { h = SlotSym(w); }
    else if (!w.empty() && std::isdigit((unsigned char)w[0])) { h = MkSym(syms.Get(w)); }
    else { h = Concept(w); }
    if (!h) { bad = "no concept " + w + " under computing"; return 0; }
    if (i >= s.size() || s[i] != '(') { return h; }
    std::vector<uint32_t> a;
    for (i++; i < s.size() && s[i] != ')';) {
      const uint32_t x = ReadMeaning(s, i, slots, bad);
      if (!x) { return 0; }
      a.push_back(x);
      while (i < s.size() && (s[i] == ' ' || s[i] == ',')) { i++; }
    }
    if (i >= s.size()) { bad = "no )"; return 0; }
    i++;
    return MkApp(h, a);
  }
  static void Heads(uint32_t t, std::set<uint32_t>& out) {  //the concepts in it
    const Term x = terms.Get(t);
    if (x.k == TK::Sym && x.s) { out.insert(t); }
    if (x.k == TK::App) { for (uint32_t a : x.args) { Heads(a, out); } }
  }
  static void SlotsIn(uint32_t t, std::set<std::string>& out) {
    if (std::string n = SlotName(t); !n.empty()) { out.insert(n.ends_with("...") ? n.substr(0, n.size() - 3) : n); }
    const Term x = terms.Get(t);
    if (x.k == TK::App) { for (uint32_t a : x.args) { SlotsIn(a, out); } }
  }

  //One line of a file; own: rows of the languages below it read so far, by key (those above are replaced)
  bool ReadLine(const std::string& line, std::set<std::string>& below, std::set<std::string>& here) {
    if (line == "not yet") { return Fail("I can't read or write " + name + " yet"); }
    const bool gone = line.starts_with("remove ");
    const std::string s = gone ? line.substr(7) : line;
    const size_t c = s.find(':');
    if (c == std::string::npos) { return Fail("needs CATEGORY: PARTS = MEANING"); }
    std::string cat = Trim(s.substr(0, c));
    const size_t eq = s.rfind(" = ");
    if (cat == "rule") {
      const std::string v = Trim(s.substr(c + 1)), k = "rule\n" + v;
      if (!gone && !below.contains(k)) { rules.insert(v); }
      here.insert(k);
      return true;
    }
    if (cat == "comments" || cat == "character") {
      const std::string k = cat + "\n" + Trim(s.substr(c + 1));
      if (below.contains(k)) { return true; }
      if (gone) { here.insert(k); return true; }
    }
    if (!gone && eq == std::string::npos) {  //what isn't a form: comments, texts
      const std::string v = Trim(s.substr(c + 1));
      if (cat == "comments") { const size_t sp = v.find(' '); comments.push_back({v.substr(0, sp), sp == std::string::npos ? "" : Trim(v.substr(sp))}); return true; }
      if (cat == "header after") { headmark = v; return true; }
      if (cat == "reserved" || cat == "numbers") { std::stringstream w(v); for (std::string x; w >> x;) { (cat == "numbers" ? numbers : words).insert(x); } return true; }
      if (cat == "quotes") { std::stringstream w(v); for (std::string x; w >> x;) { quotes.push_back(x); marks.insert(x); } return !quotes.empty(); }
      if (cat == "woven") { std::stringstream w(v); return bool(w >> woven.open >> woven.close >> woven.in >> woven.out); }
      if (cat == "raw texts" || cat == "letters") { for (char x : v) { if (x != ' ') { (cat == "letters" ? letters : rawmarks) += x; } } return true; }
      if (cat == "soft") { std::stringstream w(v); for (std::string x; w >> x;) { softs.insert(x); } return true; }
      if (cat == "joins lines") { joiner = v; return true; }
      if (cat == "block indent") { wide = std::clamp(std::atoi(v.c_str()), 1, 16); return true; }
      if (cat == "text" && v.size() == 1) { if (!text) { text = v[0]; } return true; }
      if (cat == "character" && v.size() == 1) { if (!character) { character = v[0]; } return true; }
      return Fail("no meaning, or not known: " + cat);
    }
    if (cat == "one word") {
      std::stringstream v(s.substr(c + 1));
      std::array<std::string, 3> j;
      std::string is;
      if (!(v >> j[0] >> j[1] >> is >> j[2]) || is != "=") { return Fail("needs one word: A B = C"); }
      joins.push_back(j);
      words.insert(j[2]);
      return true;
    }
    Row r;
    if (const size_t sp = cat.rfind(' '); sp != std::string::npos && std::isdigit((unsigned char)cat[sp + 1])) { r.lvl = std::stoi(cat.substr(sp + 1)); cat = cat.substr(0, sp); }
    r.cat = Cat(cat);
    r.text = Trim(eq == std::string::npos || eq < c ? s.substr(c + 1) : s.substr(c + 1, eq - c));
    if (!ReadParts(r.text, r.parts)) { return Fail("can't read " + r.text); }
    r.key = cat;
    for (const Part& p : r.parts) { r.key += p.k == Part::FIXED ? "\n" + p.s : p.k == Part::END ? "\nend" : p.k == Part::LINE ? "\nline" : p.k == Part::HERE ? "\nhere" : p.k == Part::NOT ? "\nnot" + p.s : std::string(p.k == Part::SLOT ? "\n[" : "\n<") + cats[p.cat] + (p.list ? "*" : "") + (p.comma ? "," : ""); }
    if (below.contains(r.key)) { return true; }  //its own way
    here.insert(r.key);
    if (gone) { return true; }
    std::string bad;
    size_t at = eq + 3;
    if (cat == "declared") {  //what goes round a name: * = pointer-to
      Around a;
      a.concept_ = ReadMeaning(s, at, {}, bad);
      a.before = r.parts.size() == 1;
      const bool bare = r.parts.size() == 2 && r.parts[0].k == Part::FIXED && r.parts[1].k == Part::FIXED;  //[ ] with nothing in it
      if (!a.concept_) { return Fail(bad); }
      if (r.parts.empty() || r.parts[0].k != Part::FIXED || (!a.before && !bare && (r.parts.size() != 3 || r.parts[1].k != Part::SLOT || r.parts[2].k != Part::FIXED))) { return Fail("a mark before the name, or a slot between two after it"); }
      a.s = r.parts[0].s;
      if (!a.before) { a.slot = r.parts[1]; a.slot.s = r.parts.back().s; }
      for (const Part& p : r.parts) { if (p.k == Part::FIXED) { marks.insert(p.s); } }
      around.push_back(a);
      return true;
    }
    std::set<std::string> slots, used;
    for (int i = 0; i < r.parts.size(); i++) {
      Part& p = r.parts[i];
      if (p.k == Part::FIXED && !IsWordy(p.s)) { marks.insert(p.s); }
      else if (p.k == Part::FIXED && !soft && !r.parts[0].s.starts_with("#")) { words.insert(p.s); }
      if (p.k != Part::SLOT && p.k != Part::BLOCK) { continue; }
      std::stringstream ns(p.s);
      for (std::string n; ns >> n;) { if (!slots.insert(n).second) { return Fail("two slots " + n); } }
      if (p.lvl < 0) { p.lvl = p.cat != r.cat || p.k == Part::BLOCK ? 0 : i == 0 ? r.lvl : i + 1 < r.parts.size() ? 0 : r.parts[0].k == Part::SLOT && r.parts[0].cat == r.cat ? r.lvl + 1 : r.lvl; }
    }
    r.left = !r.parts.empty() && r.parts[0].k == Part::SLOT && !r.parts[0].list && r.parts[0].cat == r.cat;
    r.mean = ReadMeaning(s, at, slots, bad);
    if (!r.mean) { return Fail(bad); }
    SlotsIn(r.mean, used);
    if (used != slots) { return Fail("a slot isn't in both its form and its meaning"); }
    if (std::string n = SlotName(r.mean); !n.ends_with("...")) { r.pass = n; }
    if (r.left && !r.pass.empty()) { return Fail("means only what it starts with"); }
    Heads(r.mean, said);
    rows.push_back(r);
    return true;
  }
  bool ReadFile(const std::string& path, std::set<std::string>& below) {
    std::ifstream in(path);
    if (!in) { return true; }  //nothing of its own
    std::set<std::string> here;
    std::string line;
    bool note = false;
    for (int n = 1; std::getline(in, line); n++) {
      line = Trim(line);
      if (note || line.starts_with("/*")) { note = line.find("*/") == std::string::npos; continue; }
      if (line.empty() || line.starts_with("//")) { continue; }
      if (!ReadLine(line, below, here)) { if (line != "not yet") { err = path + ":" + std::to_string(n) + ": " + err; } return false; }
    }
    below.insert(here.begin(), here.end());
    return true;
  }

  /******************** FACTS ***********************/
  //The mechanism a language has for one of its slots (statement ending => semicolon), its own or the nearest above's
  static uint32_t Fact(uint32_t lang, uint32_t key) {
    if (!key) { return 0; }
    for (const SlotEntry& sl : tree.SlotEntries(lang, key)) {
      if (!sl.val || !sl.sure.Believed() || sl.share.None()) { continue; }
      uint32_t t = sl.val;
      while (terms.Get(t).k == TK::App && terms.Get(t).args.size() == 2) { t = terms.Get(t).args[1]; }  //PLURAL(semicolon), a(period)
      if (const Term x = terms.Get(t); x.k == TK::Sym && x.s) { return tree.senses[x.s].node; }
    }
    return 0;
  }
  bool ReadFacts(uint32_t lang) {
    const uint32_t e = Fact(lang, CORE(statement_ending)), b = Fact(lang, CORE(block_marking));
    newline = e && e == CORE(newline);
    indent = b && b == CORE(indentation);
    endname = e ? tree.Name(e) : "";
    std::ifstream in(dir + "/code/marks.txt");
    for (std::string line; std::getline(in, line);) {
      const size_t c = line.find(':');
      if (c == std::string::npos || line.starts_with("/") || line.starts_with(" ")) { continue; }
      std::string bad;
      const uint32_t n = tree.Find(line.substr(0, c), bad);
      std::stringstream v(line.substr(c + 1));
      if (n && n == e) { v >> end; }
      if (n && n == b) { v >> open >> close; }
    }
    if (end.empty() && !newline) { return Fail("I don't know what ends a statement in " + name); }
    if (close.empty() && !indent && std::ranges::any_of(rows, [](const Row& r) { return std::ranges::any_of(r.parts, [](const Part& p) { return p.k == Part::BLOCK; }); })) { return Fail("I don't know what marks a block in " + name); }
    for (const std::string& m : {end, open, close}) { if (!m.empty()) { marks.insert(m); } }
    return true;
  }

  //lang: its node in the tree. Rows are read from it up, so its own come first
  bool Load(const std::string& data, uint32_t lang) {
    dir = data;
    name = tree.Name(lang);
    Leaves();
    std::set<std::string> below;
    for (uint32_t n = lang; n; n = tree.nodes[n].parent) { if (!ReadFile(dir + "/code/" + tree.Name(n) + ".txt", below)) { return false; } }
    if (rows.empty()) { return Fail("I don't know how anything is written in " + name); }
    Order(0);
    ReadLibraries(lang);
    for (const auto& [a, b] : comments) { if (a.empty()) { return Fail("a comment needs a mark"); } }
    return ReadFacts(lang);
  }
  //A spoken language's rows (TONGUES). path: its programs.txt
  bool LoadTongue(const std::string& data, const std::string& path, const std::string& lang) {
    dir = data;
    name = lang;
    tongue = newline = indent = true;
    endname = "new line";
    Leaves();
    std::set<std::string> below;
    if (!ReadFile(path, below)) { return false; }
    if (rows.empty()) { return Fail("I can't say what programs do in " + name + " yet: no " + path); }
    Order(0);
    return true;
  }
  void Leaves() { for (const char* c : {"name", "new type", "type name", "number", "text", "character", "declared", "header", "new tag", "tag", "union name", "known tag", "new enum", "enum name", "known enum", "any word", "woven piece"}) { Cat(c); } }
  //Rows by category. own: how many aren't a library's
  void Order(int own) {
    of.assign(cats.size(), {});
    for (int i = 0; i < rows.size(); i++) { of[rows[i].cat].push_back(i); }
    first = of;
    if (own) { for (auto& v : first) { std::ranges::stable_partition(v, [&](int i) { return i >= own; }); } }
  }

  /******************** LIBRARIES ***********************/
  int owned = 0;  //rows that aren't a library's
  void ReadLibraries(uint32_t lang) {
    owned = rows.size();
    for (uint32_t n = lang; n; n = tree.nodes[n].parent) {
      std::ifstream in(dir + "/code/" + tree.Name(n) + " library.txt");
      std::map<std::string, std::vector<std::string>> its;
      std::string at;
      bool note = false;
      for (std::string line; std::getline(in, line);) {
        line = Trim(line);
        if (note || line.starts_with("/*")) { note = line.find("*/") == std::string::npos; continue; }
        if (line.empty() || line.starts_with("//")) { continue; }
        if (line.starts_with("library:")) { at = Trim(line.substr(8)); its[at]; } else { its[at].push_back(line); }
      }
      libs.insert(its.begin(), its.end());
    }
  }
  //Brings in what a whole program says it uses
  bool Uses(uint32_t t) {
    const Term x = terms.Get(t);
    if (x.k != TK::App || headmark.empty()) { return true; }
    if (Is(x.args[0], "use-library")) { return Include(Raw(x.args[1])); }
    if (Is(x.args[0], "whole-program") || Is(x.args[0], "read-once")) { for (uint32_t a : x.args) { if (!Uses(a)) { return false; } } }
    return true;
  }
  //Brings in what's under a header's name. False if it isn't described
  bool Include(const std::string& header) {
    if (had.contains(header)) { return true; }
    const auto it = libs.find(header);
    if (it == libs.end()) { return Fail("I don't know what's in " + header); }
    had.insert(header);
    std::set<std::string> here;
    soft = true;
    for (const std::string& line : it->second) {
      if (line.starts_with("in it:")) { const std::string s = Trim(line.substr(6)); given[Function(s)] = s; }
      else if (!ReadLine(line, libkeys, here)) { soft = false; return Fail(header + ": " + line); }
    }
    soft = false;
    libkeys.insert(here.begin(), here.end());
    Order(owned);
    return true;
  }
  static std::string Function(const std::string& s) {  //the name before the first (
    size_t e = s.find('(');
    size_t i = e == std::string::npos ? 0 : e;
    while (i > 0 && Letter(s[i - 1])) { i--; }
    return e == std::string::npos ? "" : s.substr(i, e - i);
  }
  //The header a function is in, "" if none
  std::string HeaderOf(const std::string& f) const {
    for (const auto& [h, lines] : libs) {
      for (const std::string& l : lines) {
        if (Function(l) == f) { return h; }
        if (const size_t c = l.find(": "); l.starts_with("value") && c != std::string::npos && l.substr(c + 2).starts_with(f) && l.size() > c + 2 + f.size() && !Letter(l[c + 2 + f.size()])) { return h; }  //a row of its own: printf, NULL
      }
    }
    return "";
  }

  /******************** NUMBERS ***********************/
  /* A number as its meaning keeps it: 0x1F is 31, 10L is 10l, 1.50 is 1.5; what follows it says its kind (u, l, ul, f), as
     the language would take it. "" if it isn't one here */
  std::string Canon(const std::string& s) const {
    const bool digits = !s.empty() && std::ranges::all_of(s, [](char c) { return std::isdigit((unsigned char)c); });
    if (numbers.empty() || (tongue && digits)) { return digits ? s : ""; }  //steps say a number as its language keeps it
    const bool hex = s.size() > 2 && s[0] == '0' && (s[1] == 'x' || s[1] == 'X');
    if (numbers.contains("unlimited") || numbers.contains("all-decimal")) { return CanonOpen(s); }
    if (!hex && s.find_first_of(".eE") != std::string::npos) {
      if (!numbers.contains("decimals")) { return ""; }
      const bool f = s.back() == 'f' || s.back() == 'F';
      const std::string b = s.substr(0, s.size() - f);
      double d = 0;
      const auto [e, ec] = std::from_chars(b.data(), b.data() + b.size(), d);
      if (ec != std::errc() || e != b.data() + b.size() || (f && std::isinf(float(d)))) { return ""; }
      char out[40];
      std::string v(out, std::to_chars(out, out + 40, d).ptr);
      if (v.find_first_of(".e") == std::string::npos) { v += ".0"; }
      return v + (f ? "f" : "");
    }
    size_t e = s.size();
    int u = 0, l = 0;
    while (e > 0 && std::strchr("uUlL", s[e - 1])) { e--; (s[e] == 'u' || s[e] == 'U' ? u : l)++; }
    if (e < s.size() && (!numbers.contains("suffixes") || u > 1 || l > 2 || (l == 2 && s.find("ll") == std::string::npos && s.find("LL") == std::string::npos))) { return ""; }
    const bool oct = !hex && e > 1 && s[0] == '0' && numbers.contains("octal");
    if (hex && !numbers.contains("hexadecimal")) { return ""; }
    uint64_t v = 0;
    const char *b = s.data() + (hex ? 2 : 0), *z = s.data() + e;
    const auto [end_, ec] = std::from_chars(b, z, v, hex ? 16 : oct ? 8 : 10);
    if (ec != std::errc() || end_ != z || b == z) { return ""; }
    const bool any = hex || oct || u;  //can be a kind without a sign unasked
    if (!l && !u && v <= INT32_MAX) { return std::to_string(v); }
    if (!l && any && v <= UINT32_MAX) { return std::to_string(v) + "u"; }
    if (!u && v <= INT64_MAX) { return std::to_string(v) + "l"; }
    return any ? std::to_string(v) + "ul" : "";
  }
  //...where they aren't kept in so many bits: a whole one of any length, or all of them decimals
  std::string CanonOpen(std::string s) const {
    for (size_t i = 0; i < s.size(); i++) { if (s[i] == '_') { if (!i || i + 1 >= s.size() || s[i - 1] == '_') { return ""; } s.erase(i--, 1); } }
    const char p = s.size() > 2 && s[0] == '0' ? s[1] | 32 : 0;
    const int base = p == 'x' ? 16 : p == 'b' ? 2 : p == 'o' ? 8 : 10;
    double d = 0;
    if (base == 10 && s.find_first_of(".eE") != std::string::npos) {
      const auto [e, ec] = std::from_chars(s.data(), s.data() + s.size(), d);
      if (e != s.data() + s.size()) { return ""; }
      if (ec != std::errc()) { d = std::strtod(s.c_str(), nullptr); }
      if (std::isinf(d)) { return "1e999"; }
    } else {
      Big b;
      if (!Big::Read(base == 10 ? s : s.substr(2), base, b) || s[0] == '-' || s[0] == '+' || (base == 10 && s.size() > 1 && s[0] == '0' && s.find_first_not_of('0') != std::string::npos)) { return ""; }
      if (!numbers.contains("all-decimal")) { return b.Str(); }
      d = b.Double();
    }
    if (numbers.contains("all-decimal") && d == std::floor(d) && d < 1e21) { return Big::From(d).Str(); }
    char out[40];
    std::string v(out, std::to_chars(out, out + 40, d).ptr);
    return v.find_first_of(".e") == std::string::npos && !numbers.contains("all-decimal") ? v + ".0" : v;
  }

  /******************** TEXTS ***********************/
  static void PutLetter(std::string& s, uint32_t c) {
    if (c < 0x80) { s += char(c); }
    else if (c < 0x800) { s += char(0xC0 | c >> 6); s += char(0x80 | (c & 63)); }
    else if (c < 0x10000) { s += char(0xE0 | c >> 12); s += char(0x80 | (c >> 6 & 63)); s += char(0x80 | (c & 63)); }
    else { s += char(0xF0 | c >> 18); s += char(0x80 | (c >> 12 & 63)); s += char(0x80 | (c >> 6 & 63)); s += char(0x80 | (c & 63)); }
  }
  //What a text holds, from how it's written between its marks. False: \x with no number after it
  bool Holds(const std::string& s, std::string& out) const {
    static const char* const ONE = "n\nt\tr\rb\bf\fv\va\a";
    uint32_t half = 0;  //the first of two \u that are one letter
    for (size_t i = 0; i < s.size();) {
      if (s[i] != '\\' || i + 1 >= s.size()) { if (half) { PutLetter(out, half); half = 0; } out += s[i++]; continue; }
      const char c = s[++i];
      i++;
      const char* one = std::strchr(ONE, c);
      uint32_t v = 0;
      int n = c == 'x' ? 2 : c == 'u' ? 4 : c == 'U' && !rawmarks.empty() ? 8 : 0;
      if (n) {
        const bool any = c == 'u' && i < s.size() && s[i] == '{';
        if (any) { for (i++; i < s.size() && std::isxdigit((unsigned char)s[i]) && v < 0x110000; i++) { v = v * 16 + (s[i] <= '9' ? s[i] - '0' : (s[i] | 32) - 'a' + 10); } if (i >= s.size() || s[i++] != '}') { return false; } }
        else { for (; n; n--, i++) { if (i >= s.size() || !std::isxdigit((unsigned char)s[i])) { return false; } v = v * 16 + (s[i] <= '9' ? s[i] - '0' : (s[i] | 32) - 'a' + 10); } }
        if (v > 0x10FFFF) { return false; }
        if (half && v >= 0xDC00 && v < 0xE000) { PutLetter(out, 0x10000 + ((half - 0xD800) << 10) + (v - 0xDC00)); half = 0; continue; }
        if (half) { PutLetter(out, half); half = 0; }
        if (v >= 0xD800 && v < 0xDC00) { half = v; } else { PutLetter(out, v); }
        continue;
      }
      if (half) { PutLetter(out, half); half = 0; }
      if (c == '\n') { continue; }  //goes on on the next line
      if (c >= '0' && c <= '7') { v = c - '0'; for (int k = 0; k < 2 && i < s.size() && s[i] >= '0' && s[i] <= '7' && v * 8 < 256; k++) { v = v * 8 + s[i++] - '0'; } PutLetter(out, v); }
      else if (one && (one - ONE) % 2 == 0 && !(c == 'a' && !rules.contains("letters after \\ are kept"))) { out += one[1]; }
      else { if (rules.contains("letters after \\ are kept") && c != '\\' && c != '\'' && c != '"') { out += '\\'; } out += c; }
    }
    if (half) { PutLetter(out, half); }
    return true;
  }
  //...and back, the usual way: as a meaning keeps it
  static std::string Escaped(const std::string& s) {
    std::string o;
    char b[8];
    for (size_t i = 0; i < s.size(); i++) {
      const unsigned char c = s[i];
      if (c == '"' || c == '\\') { o += '\\'; o += c; }
      else if (c == '\n') { o += "\\n"; } else if (c == '\t') { o += "\\t"; } else if (c == '\r') { o += "\\r"; }
      else if (c < 32 || c == 127) { std::snprintf(b, 8, "\\x%02x", c); o += b; }
      else if (c == 0xED && i + 2 < s.size() && (unsigned char)s[i + 1] >= 0xA0) { std::snprintf(b, 8, "\\u%04x", 0xD000u | (s[i + 1] & 63) << 6 | (s[i + 2] & 63)); o += b; i += 2; }
      else { o += c; }
    }
    return o;
  }
  static std::string Quote(const std::string& s) { return "\"" + Escaped(s) + "\""; }
  //A piece of a woven text as it's written there (s as its meaning keeps it)
  std::string Piece1(const std::string& s) const {
    std::string o;
    const std::string b = s.substr(1, s.size() - 2);
    for (size_t i = 0; i < b.size(); i++) {
      if (b[i] == '\\') { if (i + 1 < b.size() && b[i + 1] == '"' && woven.close != "\"") { o += b[++i]; continue; } o += b[i++]; if (i < b.size()) { o += b[i]; } continue; }
      if (!b.compare(i, woven.close.size(), woven.close) || (woven.in.size() > 1 && !b.compare(i, woven.in.size(), woven.in))) { o += '\\'; }
      o += b[i];
      if (woven.in.size() == 1 && (b[i] == woven.in[0] || b[i] == woven.out[0])) { o += b[i]; }  //{{
    }
    return o;
  }

  /* A meaning as this language's rows can name it. Up: a concept they don't name as the nearest above it they do
     (wrapping-sum-of: sum-of). Else down: as the one below it they do (what was said as plus, in MILang goes round);
     left as it is where there's none, or more than one */
  bool HasRow(uint32_t t, bool value = false) const { return std::ranges::any_of(rows, [&](const Row& r) { Bind b; return (!value || cats[r.cat] == "value") && HeadOf(r.mean) == HeadOf(t) && Match(r.mean, t, b); }); }  //whether some row is of its shape
  uint32_t Named(uint32_t t, bool up) const {
    const Term x = terms.Get(t);
    if (x.k == TK::App) {
      std::vector<uint32_t> a;
      for (uint32_t y : x.args) { a.push_back(Named(y, up)); }
      return MkApp(a[0], {a.begin() + 1, a.end()});
    }
    if (x.k != TK::Sym || !x.s || said.contains(t)) { return t; }
    const uint32_t n = tree.senses[x.s].node;
    if (up) {
      for (uint32_t p = tree.nodes[n].parent; p && p != CORE(computing); p = tree.nodes[p].parent) { if (uint32_t w = Concept(tree.Name(p)); said.contains(w)) { return w; } }
      return t;
    }
    uint32_t got = 0, own = 0;
    int below = 0, owns = 0;
    for (uint32_t w : said) {
      const uint32_t m = tree.senses[terms.Get(w).s].node;
      if (!tree.IsAnc(m, n)) { continue; }
      got = w;
      below++;
      if (tree.Name(m).ends_with("-" + tree.Name(n))) {  //sum-of: loose-sum-of, before loose-count-up; the one its rows tell first (=== before ==)
        const int at = std::ranges::find_if(rows, [&](const Row& r) { return HeadOf(r.mean) == w; }) - rows.begin();
        if (!own || at < owns) { own = w; owns = at; }
      }
    }
    return below == 1 ? got : own ? own : t;
  }
  //A name in a spoken language: `a` where a is a word of it. Plain: without them
  static std::string Lower(std::string s) { if (!s.empty()) { s[0] = std::tolower((unsigned char)s[0]); } return s; }
  std::string Quoted(const std::string& s) const { return tongue && (words.contains(s) || words.contains(Lower(s))) ? "`" + s + "`" : s; }
  static std::string Plain(const std::string& s) { return s.size() > 2 && s[0] == '`' ? s.substr(1, s.size() - 2) : s; }
  enum Leaf { NAME, NEWTYPE, TYPENAME, NUMBER, TEXT, CHARACTER, DECLARED, HEADER, NEWTAG, TAG, UNIONNAME, KNOWNTAG, NEWENUM, ENUMNAME, KNOWNENUM, ANYWORD, PIECE, LEAVES };  //tags: a struct's name, one only after struct. ANYWORD: a name or not (x.delete)

  /******************** WORDS OF A TEXT ***********************/
  struct Tok {
    enum K { WORD, NUM, QUOTED, MARK, NEWLINE, IN, OUT, EOT, PIECE_ } k = WORD;  //PIECE_: a woven text's, between its values
    std::string s;
    int line = 1;
    std::string raw = "";       //as it was written, where s is only what it means
  };
  struct Note { std::string s; int before = 0; bool after = false, own = false; };  //a comment; before: the word it's before; after: on the line of the one before; own: nothing after it on its line
  std::string Longest(const std::string& t, size_t i) const {  //the longest mark at i
    for (size_t n = std::min<size_t>(t[i] == '#' ? 8 : 4, t.size() - i); n > 0; n--) { if (marks.contains(t.substr(i, n))) { return t.substr(i, n); } }
    return "";
  }
  static std::string A(const std::string& s) { return (std::string("aeiou").find(s[0]) != std::string::npos ? "an " : "a ") + s; }  //how a slot is asked for: a value, an argument
  //Does the text so far end with a block's mark? The line's end after it ends no statement (PROBLEM: struct P { } does)
  bool Edge(const std::vector<Tok>& out) const { return !out.empty() && out.back().k == Tok::MARK && !close.empty() && (out.back().s == open || out.back().s == close); }
  bool Tokenize(const std::string& t, std::vector<Tok>& out, std::vector<Note>& notes) {
    int line = 1, depth = 0;
    size_t start = 0;                 //of the line
    std::vector<int> ins = {0};       //columns of the blocks open
    bool fresh = true;                //no word on this line yet
    std::vector<int> owing;           //comments whose line's rest isn't known
    bool directive = false;           //#define: ends with its line
    struct Weave { std::string close; bool raw = false, form = false, value = false; int depth = 0; };
    std::vector<Weave> weaves;        //WOVEN: those we're in
    auto at = [&]() { return "line " + std::to_string(line) + ": "; };
    std::vector<std::pair<int, size_t>> inside;  //a block in brackets, in a tongue (... that does:, and lines under it): the brackets round it, the blocks open there
    auto word = [&](Tok k) {
      if (fresh && indent && tongue && depth > 0 && !out.empty() && out.back().k == Tok::MARK && out.back().s == ":") { inside.push_back({std::exchange(depth, 0), ins.size()}); }
      if (fresh && indent && depth == 0) {
        int col = 0;
        for (size_t j = start; j < t.size() && (t[j] == ' ' || t[j] == '\t'); j++) { col += t[j] == '\t' ? 8 - col % 8 : 1; }
        if (col > ins.back()) {
          if (newline && !out.empty() && out.back().k == Tok::NEWLINE) { out.pop_back(); }  //the line a block is under ends with it
          ins.push_back(col);
          out.push_back({Tok::IN, "", line});
        }
        while (col < ins.back()) {
          ins.pop_back();
          out.push_back({Tok::OUT, "", line});
          if (!inside.empty() && ins.size() == inside.back().second) { depth = inside.back().first; inside.pop_back(); }
        }
        if (col != ins.back()) { return false; }
      }
      for (int n : owing) { notes[n].own = false; }
      owing.clear();
      for (Note& n : notes) { if (n.before < 0) { n.before = out.size(); } }
      fresh = false;
      out.push_back(std::move(k));
      return true;
    };
    for (size_t i = 0; i < t.size() || !weaves.empty();) {
      if (!weaves.empty() && !weaves.back().value) {  //the text of a woven one, till a value or its end
        Weave& w = weaves.back();
        std::string raw;
        const int from = line;
        while (true) {
          if (i >= t.size() || (t[i] == '\n' && (w.close == "\"" || w.close == "'"))) { line = from; return Fail(at() + "a quote that isn't closed: needs " + w.close); }
          if (w.form ? !t.compare(i, 1, woven.out) : !t.compare(i, w.close.size(), w.close)) { break; }
          if (woven.in.size() == 1 && !w.form && i + 1 < t.size() && t[i] == t[i + 1] && (t[i] == woven.in[0] || t[i] == woven.out[0])) { raw += t.substr(i, 2); i += 2; continue; }
          if (!t.compare(i, woven.in.size(), woven.in)) { break; }
          if (t[i] == '\\' && !w.raw && i + 1 < t.size()) { raw += t[i++]; }
          if (t[i] == '\n') { line++; }
          raw += t[i++];
        }
        if (!raw.empty()) {
          std::string in, one = raw;
          if (woven.in.size() == 1 && !w.form) { for (size_t k = 0; k + 1 < one.size(); k++) { if (one[k] == one[k + 1] && (one[k] == woven.in[0] || one[k] == woven.out[0])) { one.erase(k, 1); } } }
          if (w.raw) { in = one; } else if (!Holds(one, in)) { return Fail(at() + "a letter's number after \\ isn't one"); }
          word({Tok::PIECE_, Quote(in), from, raw});
        }
        const bool value = !t.compare(i, woven.in.size(), woven.in) && !(w.form ? !t.compare(i, 1, woven.out) : !t.compare(i, w.close.size(), w.close));
        const std::string m = value ? woven.in : w.form ? woven.out : woven.close;
        word({Tok::MARK, m, line, value || w.form ? "" : w.close});
        i += value ? woven.in.size() : w.form ? 1 : w.close.size();
        if (value && w.form) { weaves.push_back({"", false, false, true, 0}); depth++; }  //a value in a value's form
        else if (value) { w.value = true; w.depth = 0; }
        else if (w.form) { w.form = false; }
        else { weaves.pop_back(); depth--; }
        continue;
      }
      if (i >= t.size()) { return Fail(at() + "a value in a text isn't closed: needs " + woven.out); }
      const char c = t[i];
      if (!weaves.empty()) {  //in a value
        Weave& w = weaves.back();
        if (c == '(' || c == '[' || c == '{') { w.depth++; }
        else if (w.depth && (c == ')' || c == ']' || c == '}')) { w.depth--; }
        else if (!w.depth && (!t.compare(i, woven.out.size(), woven.out) || (c == ':' && woven.in.size() == 1))) {
          word({Tok::MARK, std::string(1, c), line});
          i++;
          if (w.close.empty()) { weaves.pop_back(); depth--; } else { w.value = false; w.form = c == ':'; }
          continue;
        }
      }
      if (newline && c == '\\' && i + 1 < t.size() && t[i + 1] == '\n') { i += 2; line++; continue; }  //the line goes on
      if (!joiner.empty() && c == joiner[0] && depth == 0 && !fresh) { if (out.empty() || out.back().k != Tok::NEWLINE) { out.push_back({Tok::NEWLINE, "", line, joiner}); } i++; continue; }
      if (c == '\n') {
        if (!joiner.empty() && !fresh && !out.empty() && out.back().k == Tok::NEWLINE && out.back().raw == joiner) { out.back().raw = ""; }  //one with nothing after it: PROBLEM: not written back
        else if (directive || (newline && !fresh && depth == 0 && !Edge(out))) { out.push_back({Tok::NEWLINE, "", line}); }
        directive = false;
        line++;
        start = ++i;
        fresh = true;
        owing.clear();
        continue;
      }
      if (std::isspace((unsigned char)c)) { i++; continue; }
      if (directive && c == '\\' && i + 1 < t.size() && t[i + 1] == '\n') { i += 2; line++; continue; }  //goes on on the next line
      bool note = false;
      for (const auto& [a, b] : comments) {
        if (t.compare(i, a.size(), a) != 0) { continue; }
        size_t e = b.empty() ? t.find('\n', i) : t.find(b, i + a.size());
        if (e == std::string::npos) { if (!b.empty()) { return Fail(at() + "a comment that isn't closed: needs " + b); } e = t.size(); }
        e += b.size();
        notes.push_back({Trim(t.substr(i, e - i)), -1, !fresh, true});
        owing.push_back(notes.size() - 1);
        for (; i < e; i++) { if (t[i] == '\n') { line++; } }
        note = true;
        break;
      }
      if (note) { continue; }
      Tok k{Tok::MARK, "", line};
      size_t e = i + 1;
      const bool dec = numbers.contains("decimals");
      if (std::isdigit((unsigned char)c) || (dec && c == '.' && e < t.size() && std::isdigit((unsigned char)t[e]))) {
        const bool hex = c == '0' && e < t.size() && (t[e] == 'x' || t[e] == 'X');
        while (e < t.size() && (Letter(t[e]) || (dec && !hex && ((t[e] == '.' && (quotes.empty() || t.substr(i, e - i).find_first_of(".eE") == std::string::npos) && (!tongue || (e + 1 < t.size() && std::isdigit((unsigned char)t[e + 1])))) || ((t[e] == '+' || t[e] == '-') && (t[e - 1] == 'e' || t[e - 1] == 'E')))))) { e++; }
        k.k = Tok::NUM;
        k.s = t.substr(i, e - i);
      }
      else if (c == '<' && (tongue || (!headmark.empty() && !out.empty() && out.back().k == Tok::MARK && out.back().s == headmark))) {
        while (e < t.size() && t[e] != '>' && t[e] != '\n') { e++; }
        if (e >= t.size() || t[e] != '>') { return Fail(at() + "a header's name that isn't closed: needs >"); }
        k.k = Tok::QUOTED;
        k.s = t.substr(i, ++e - i);
      }
      else if (const std::string q = Quoted1(t, i); !q.empty()) {  //TEXTS: prefix, then the mark that ends it
        const size_t b = t.find_first_of(quotes[0][0] == '"' ? "\"'" : quotes[0], i);
        bool raw = false, weave = false;
        for (size_t k = i; k < b; k++) { raw |= rawmarks.find(t[k]) != std::string::npos; weave |= !woven.open.empty() && (t[k] | 32) == woven.open[0]; }
        const std::string body0 = t.substr(i, b - i) + q;
        if (weave) {
          if (!word({Tok::MARK, woven.open, line, body0})) { return Fail(at() + "it's indented like no line above it"); }
          weaves.push_back({q, raw});
          depth++;
          i = b + q.size();
          continue;
        }
        e = b + q.size();
        while (e < t.size() && t.compare(e, q.size(), q) != 0 && (q.size() > 1 || t[e] != '\n')) { e += t[e] == '\\' && e + 1 < t.size() ? 2 : 1; }
        if (e >= t.size() || t.compare(e, q.size(), q) != 0) { return Fail(at() + "a quote that isn't closed: needs " + q); }
        const std::string body = t.substr(b + q.size(), e - b - q.size());
        std::string in;
        if (raw) { in = body; } else if (!Holds(body, in)) { return Fail(at() + "a letter's number after \\ isn't one"); }
        e += q.size();
        k = {Tok::QUOTED, Quote(in), line, t.substr(i, e - i)};
        line += std::ranges::count(k.raw, '\n');
      }
      else if (!woven.open.empty() && !Letter(woven.open[0]) && !t.compare(i, woven.open.size(), woven.open)) {
        if (!word({Tok::MARK, woven.open, line})) { return Fail(at() + "it's indented like no line above it"); }
        weaves.push_back({woven.close});
        depth++;
        i += woven.open.size();
        continue;
      }
      else if (Lettered(c)) {
        while (e < t.size() && InWord(t, e)) { e++; }
        k.k = Tok::WORD;
        k.s = t.substr(i, e - i);
        if (tongue && fresh && words.contains(Lower(k.s))) { k.s = Lower(k.s); }  //a line's capital
      }
      else if (tongue && c == '`') {
        while (e < t.size() && Letter(t[e])) { e++; }
        if (e == i + 1 || e >= t.size() || t[e] != '`') { return Fail(at() + "a name between ` and ` isn't closed"); }
        k.k = Tok::WORD;
        k.s = Quoted(t.substr(i + 1, e - i - 1));
        e++;
      }
      else if (c == text || c == character) {
        while (e < t.size() && t[e] != c && t[e] != '\n') { e += t[e] == '\\' && e + 1 < t.size() && t[e + 1] != '\n' ? 2 : 1; }
        if (e >= t.size() || t[e] != c) { return Fail(at() + "a quote that isn't closed: needs " + c); }
        k.k = Tok::QUOTED;
        k.s = t.substr(i, ++e - i);
      }
      else {
        k.s = Longest(t, i);
        if (k.s.empty()) { return Fail(at() + name + " has no mark " + c); }
        e = i + k.s.size();
        directive |= c == '#';
      }
      if (k.k == Tok::NUM && Canon(k.s).empty()) { return Fail(at() + k.s + " is neither a number nor a name"); }
      const std::string m = k.k == Tok::MARK ? k.s : "";
      if (k.k == Tok::WORD && e - i == k.s.size()) {  //du: de le
        for (const auto& j : joins) { if (j[2] == k.s) { Tok a = k; a.s = j[0]; if (!word(a)) { return Fail(at() + "it's indented like no line above it"); } k.s = j[1]; break; } }
      }
      if (!word(k)) { return Fail(at() + "it's indented like no line above it"); }
      if ((m == "(" || m == "[" || m == "{") && m != open) { depth++; }
      if ((m == ")" || m == "]" || m == "}") && m != close && depth > 0) { depth--; }
      i = e;
    }
    if (newline && !fresh && !Edge(out)) { out.push_back({Tok::NEWLINE, "", line}); }
    if (directive) { out.push_back({Tok::NEWLINE, "", line}); }
    while (ins.size() > 1) { ins.pop_back(); out.push_back({Tok::OUT, "", line}); }
    for (Note& n : notes) { if (n.before < 0) { n.before = out.size(); } }
    out.push_back({Tok::EOT, "", line});
    return true;
  }

  //The mark that ends the text starting at i (after an r, f ... before it), "" if none does
  std::string Quoted1(const std::string& t, size_t i) const {
    if (quotes.empty()) { return ""; }
    size_t b = i;
    while (b < t.size() && b < i + 2 && Letter(t[b]) && (rawmarks.find(t[b]) != std::string::npos || (!woven.open.empty() && Letter(woven.open[0]) && (t[b] | 32) == woven.open[0]))) { b++; }
    std::string q;
    for (const std::string& x : quotes) { if (!t.compare(b, x.size(), x) && x.size() > q.size()) { q = x; } }
    return q;
  }

  /******************** READING ***********************/
  /* Rows tried in order, the one that goes furthest taken, what's found at each place remembered. A row that starts with its own category (a - b) goes on
     from what's been read, while its level allows. A piece keeps its row and what filled each slot, so how it was
     written can be told from what it means */
  struct Piece {
    int row = -1, end = 0, from = 0;     //row -1: a leaf, or a declared name
    int tall = 1;                        //pieces within pieces
    uint32_t term = 0;                   //declared: the name
    uint32_t type = 0;                   //declared: its type
    uint32_t base = 0;                   //...and what's said before the name
    std::vector<std::vector<int>> in;    //by part (declared: the base, then each slot after the name)
  };
  std::vector<Piece> ps;
  std::vector<Tok> toks;
  std::map<std::tuple<int, int, int, uint32_t>, int> seen;  //category, level, place, type already said
  std::map<std::string, int> types, tags, enums;             //types named so far: where (tags: only after struct)
  std::map<std::string, int> types0, tags0, enums0;          //...by files included: before the start
  int far = 0, deep = 0;                                     //how far any row got, and what would have gone on from there
  std::vector<std::string> hoped;
  static constexpr int TALLEST = 4000;
  static constexpr int DEEPEST = 6000;                       //pieces within pieces, before it gives up (the stack)

  void Hope(int at, const std::string& s) {
    if (at < far) { return; }
    if (at > far) { far = at; hoped.clear(); }
    if (std::ranges::find(hoped, s) == hoped.end()) { hoped.push_back(s); }
  }
  bool IsName(const Tok& t) const { return t.k == Tok::WORD && !Reserved(t.s); }
  bool IsType(const std::string& s, int at) const { auto it = types.find(s); return it != types.end() && it->second < at; }
  int Add(Piece p) { ps.push_back(std::move(p)); return ps.size() - 1; }

  int ReadLeaf(int cat, int at) {
    const Tok& t = toks[at];
    static const auto before = [](const std::map<std::string, int>& m, const std::string& s, int at) { auto it = m.find(s); return it != m.end() && it->second < at; };
    const bool ok = cat == ANYWORD ? tongue ? IsName(t) : t.k == Tok::WORD : cat == PIECE ? t.k == Tok::PIECE_ : cat == HEADER ? t.k == Tok::QUOTED && t.s[0] == '<' : cat == KNOWNTAG ? IsName(t) && before(tags, t.s, at) : cat == KNOWNENUM ? IsName(t) && before(enums, t.s, at) : cat > HEADER ? IsName(t) : cat == NAME ? IsName(t) && !IsType(t.s, at) : cat == TYPENAME ? IsName(t) && IsType(t.s, at) : cat == NEWTYPE ? IsName(t) : cat == NUMBER ? t.k == Tok::NUM : t.k == Tok::QUOTED && t.s[0] == (cat == TEXT ? text : character);
    if (!ok) { Hope(at, A(cats[cat])); return -1; }
    if (cat == NEWTYPE) { types.try_emplace(t.s, at); }
    if (cat == NEWTAG) { tags.try_emplace(t.s, at); }
    if (cat == NEWENUM) { enums.try_emplace(t.s, at); }
    Piece p;
    p.from = at;
    p.end = at + 1;
    p.term = MkSym(syms.Get(cat == NUMBER ? Canon(t.s) : Plain(t.s)));
    return Add(p);
  }
  //Is the mark s at place at?
  bool At(int at, const std::string& s) const { return (toks[at].k == Tok::MARK || toks[at].k == Tok::WORD || toks[at].k == Tok::NUM) && toks[at].s == s; }

  /* DECLARED: a type, and a name with marks round it, read from the name out: int *a[3] is an array of three pointers
     said: the type said once for several (int a, *b) */
  int ReadDeclared(int at, uint32_t said) {
    Piece p;
    p.from = at;
    p.in.resize(1);
    p.base = said;
    if (!said) {
      const int b = Read(Cat("type"), 0, at, 0);
      if (b < 0) { return -1; }
      p.in[0] = {b};
      p.base = ps[b].term;
      at = ps[b].end;
    }
    p.type = p.base;
    for (bool more = true; more;) {
      more = false;
      for (const Around& a : around) { if (a.before && At(at, a.s)) { p.type = MkApp(a.concept_, {p.type}); at++; more = true; break; } }
    }
    const int n = ReadLeaf(NAME, at);
    if (n < 0) { return -1; }
    p.term = ps[n].term;
    at++;
    std::vector<std::pair<uint32_t, uint32_t>> after;
    for (bool more = true; more;) {
      more = false;
      for (const Around& a : around) {
        if (a.before || !At(at, a.s)) { continue; }
        if (a.slot.cat < 0) {
          if (!At(at + 1, a.slot.s)) { continue; }
          after.push_back({a.concept_, 0});
          at += 2;
          more = true;
          break;
        }
        const int v = Read(a.slot.cat, a.slot.lvl < 0 ? 0 : a.slot.lvl, at + 1, 0);
        if (v < 0) { continue; }
        if (!At(ps[v].end, a.slot.s)) { Hope(ps[v].end, a.slot.s); continue; }
        after.push_back({a.concept_, ps[v].term});
        p.in.push_back({v});
        at = ps[v].end + 1;
        more = true;
        break;
      }
    }
    for (int i = after.size() - 1; i >= 0; i--) { p.type = after[i].second ? MkApp(after[i].first, {p.type, after[i].second}) : MkApp(after[i].first, {p.type}); }
    p.end = at;
    return Add(p);
  }

  static uint32_t Fill(uint32_t t, const std::map<std::string, std::vector<uint32_t>>& b) {
    if (std::string n = SlotName(t); !n.empty()) { return b.at(n)[0]; }
    const Term x = terms.Get(t);
    if (x.k != TK::App) { return t; }
    std::vector<uint32_t> a;
    for (int i = 1; i < x.args.size(); i++) {
      if (std::string n = SlotName(x.args[i]); n.ends_with("...")) { const auto& v = b.at(n.substr(0, n.size() - 3)); a.insert(a.end(), v.begin(), v.end()); }
      else { a.push_back(Fill(x.args[i], b)); }
    }
    return MkApp(SlotName(x.args[0]).empty() ? x.args[0] : Fill(x.args[0], b), a);
  }
  //Row r from place at; left: what's read already, when it starts with its own category
  int ReadRow(int r, int at, int left) {
    const Row& w = rows[r];
    Piece p;
    p.row = r;
    p.from = left >= 0 ? ps[left].from : at;
    p.in.resize(w.parts.size());
    std::map<std::string, std::vector<uint32_t>> b;
    auto keep = [&](const Part& x, int k, int i) {
      p.in[i].push_back(k);
      if (x.kind) { types.try_emplace(Raw(ps[k].term), ps[k].from); }
      if (x.cat == DECLARED) { const size_t sp = x.s.find(' '); b[x.s.substr(0, sp)].push_back(ps[k].term); b[x.s.substr(sp + 1)].push_back(ps[k].type); }
      else { b[x.s].push_back(ps[k].term); }
    };
    for (int i = 0; i < w.parts.size(); i++) {
      const Part& x = w.parts[i];
      if (x.k == Part::FIXED) {
        if (!At(at, x.s)) { if (left < 0 || i > 1) { Hope(at, x.s); } return -1; }
        at++;
        continue;
      }
      if (x.k == Part::LINE) {
        if (toks[at].k != Tok::NEWLINE) { Hope(at, "the end of the line"); return -1; }
        at++;
        continue;
      }
      if (x.k == Part::HERE) { if (at > 0 && toks[at].line > toks[at - 1].line) { return -1; } continue; }
      if (x.k == Part::NOT) { if (!toks[at].s.empty() && toks[at].k != Tok::QUOTED && x.s.find(" " + toks[at].s + " ") != std::string::npos) { return -1; } continue; }
      if (x.k == Part::END) {
        if (unsaid && !At(at, end) && at > 0 && (toks[at].k == Tok::EOT || At(at, close) || toks[at].line > toks[at - 1].line)) { continue; }
        if (newline ? toks[at].k != Tok::NEWLINE : !At(at, end)) { Hope(at, "<end>"); return -1; }
        at++;
        continue;
      }
      if (x.k == Part::BLOCK) {
        if (indent ? toks[at].k != Tok::IN : !At(at, open)) { Hope(at, "<block>"); return -1; }
        at++;
      }
      if (x.cat != DECLARED) { b[x.s]; }
      if (i == 0 && left >= 0) { keep(x, left, i); continue; }
      if (!x.list) {
        const int k = Read(x.cat, x.lvl, at, sharing && x.cat == DECLARED ? sharing : 0);
        if (k < 0) { return -1; }
        keep(x, k, i);
        at = ps[k].end;
      } else {
        uint32_t said = 0;
        for (;;) {
          int from = at;
          if (x.comma && !p.in[i].empty()) { if (!At(at, ",")) { Hope(at, ","); break; } from++; }
          const uint32_t was = sharing;
          sharing = said;
          const int k = Read(x.cat, x.lvl, from, said);
          sharing = was;
          if (k < 0) { break; }
          if (ps[k].end == from) { break; }  //nothing read: no end to it
          keep(x, k, i);
          at = ps[k].end;
          if (x.shared && !said) { said = SaidType(k); }
        }
        if (x.some && p.in[i].empty()) { return -1; }
      }
      if (x.k == Part::BLOCK) {
        if (indent ? toks[at].k != Tok::OUT : !At(at, close)) { Hope(at, indent ? "the end of the block" : close); return -1; }
        at++;
      }
    }
    for (const auto& v : p.in) { for (int k : v) { p.tall = std::max(p.tall, ps[k].tall + 1); } }
    if (p.tall > TALLEST) { Hope(1 << 30, "too deep"); return -1; }  //1 + 1 + 1 ...: as deep as it's long
    p.end = at;
    p.term = Fill(w.mean, b);
    return Add(p);
  }
  bool unsaid = false;   //UNSAID ENDS
  uint32_t sharing = 0;  //the type said before, for the declared names of the row being read
  uint32_t SaidType(int k) const {  //the type said in piece k
    if (ps[k].base) { return ps[k].base; }
    for (const auto& v : ps[k].in) { for (int x : v) { if (uint32_t t = SaidType(x)) { return t; } } }
    return 0;
  }

  //The piece of category cat, at least level lvl, at a place: -1 if there's none
  int Read(int cat, int lvl, int at, uint32_t said) {
    if (cat < LEAVES && cat != DECLARED) { return ReadLeaf(cat, at); }
    const auto key = std::tuple{cat, lvl, at, said};
    if (auto it = seen.find(key); it != seen.end()) { return it->second; }
    if (++deep > DEEPEST) { deep--; Hope(1 << 30, "too deep"); return -1; }
    const size_t had = far == at ? hoped.size() : 0;
    int got = -1;
    if (cat == DECLARED) { got = ReadDeclared(at, said); }
    else {
      for (int r : first[cat]) {
        if (rows[r].left || rows[r].lvl < lvl) { continue; }
        if (const int k = ReadRow(r, at, -1); k >= 0 && (got < 0 || ps[k].end > ps[got].end)) { got = k; }  //the one that goes furthest: int a[], not int a
      }
      for (bool more = got >= 0; more;) {
        more = false;
        for (int r : of[cat]) {
          const Row& w = rows[r];
          if (!w.left || w.lvl < lvl || rows[ps[got].row].lvl < w.parts[0].lvl) { continue; }
          if (int k = ReadRow(r, ps[got].end, got); k >= 0) { got = k; more = true; break; }
        }
      }
    }
    deep--;
    if (got < 0 && far == at) { hoped.resize(std::min(had, hoped.size())); Hope(at, cats[cat] == "item" ? "a statement" : A(cats[cat])); }  //nothing of it: said by its name
    return seen[key] = got;
  }
  std::string Why() const {
    if (far >= toks.size()) { return "it's nested too deep to read"; }
    const Tok& t = toks[far];
    const Tok* b = far > 0 ? &toks[far - 1] : nullptr;
    while (b && b != &toks[0] && b->s.empty()) { b--; }
    auto line = [](const Tok& x) { return "line " + std::to_string(x.line) + ": "; };
    auto has = [&](const char* s) { return std::ranges::find(hoped, s) != hoped.end(); };
    if (has("<end>") && b) {
      std::string s = line(*b) + "after " + b->s + ", a statement in " + name + " ends with a " + endname + (end.empty() ? "" : " (" + end + ")");
      if (IsName(*b) && IsName(t)) { s += ", or " + b->s + " isn't a type it knows"; }
      return s;
    }
    std::string s;
    for (const std::string& h : hoped) { s += (s.empty() ? "" : " or ") + (h == "<block>" ? indent ? "an indented block" : open : h); }
    return line(t) + (t.k == Tok::EOT ? "at the end" : t.k == Tok::IN ? "at the indented line" : t.s.empty() ? "at the end of the line" : "at " + t.s) + ", it needs " + s;
  }

  //LINES: each thing done (not the values in it) by its term, topmost where one row only passes it on
  void Lines(int k, int item, uint32_t above, Program& out, bool in = false) {
    static const std::set<std::string> DONE = {"item", "statement", "action", "step", "declaration", "declaring", "opening", "ending", "labelled"};
    Piece p = ps[k];
    const uint32_t meant = p.term;
    p.term = Settle(p.term, in);
    in = Inside(meant, in);
    if (p.row < 0 || ((cats[rows[p.row].cat] == "value" || cats[rows[p.row].cat] == "initial") && !rules.contains("functions are values"))) { return; }
    if (p.term != above && DONE.contains(cats[rows[p.row].cat])) { out.lines[{item, p.term}].push_back(toks[p.from].line); above = p.term; }
    for (const auto& v : p.in) { for (int i : v) { Lines(i, item, above, out, in); } }
  }

  /* SETTLED: break in a switch, and in no loop inside it, leaves the switch: what the row alone can't tell */
  static bool Is(uint32_t t, const char* key) { const Term x = terms.Get(t); return x.k == TK::Sym && x.s && tree.Name(tree.senses[x.s].node) == key; }
  static uint32_t HeadOf(uint32_t t) { const Term x = terms.Get(t); return x.k == TK::App ? x.args[0] : t; }
  static bool Inside(uint32_t t, bool in) {
    const uint32_t h = HeadOf(t);
    if (Is(h, "choose-by-number")) { return true; }
    return in && !(Is(h, "while-loop") || Is(h, "for-loop") || Is(h, "do-then-while") || Is(h, "until-loop"));
  }
  std::map<std::pair<uint32_t, bool>, uint32_t> settled;
  bool Chooses() const { return std::ranges::any_of(said, [](uint32_t w) { return Is(w, "choose-by-number"); }) && !tongue; }
  bool chooses = false;
  uint32_t Settle(uint32_t t, bool in) {
    if (!chooses) { return t; }
    const Term x = terms.Get(t);
    if (x.k != TK::App) { return in && Is(t, "stop-loop") ? Concept("stop-choosing") : t; }
    if (auto it = settled.find({t, in}); it != settled.end()) { return it->second; }
    const bool i = Inside(t, in);
    std::vector<uint32_t> a;
    for (int k = 1; k < x.args.size(); k++) { a.push_back(Settle(x.args[k], i)); }
    return settled[{t, in}] = MkApp(x.args[0], a);
  }

  /******************** DEFINED ***********************/
  struct Macro { bool with = false; std::vector<std::string> params; std::vector<Tok> body; uint32_t term = 0; };
  std::map<std::string, Macro> macros, macros0;  //macros0: from files included
  //The parts of a whole program with files' and read-once ones put in place, definitions taken out and what they stand for put in
  struct Item { uint32_t term = 0; int at = -1; };  //at: which part of this program it was, -1 a file's
  static void Collect(uint32_t t, std::map<std::string, std::pair<std::vector<uint32_t>, uint32_t>>& defs) {
    const Term x = terms.Get(t);
    if (x.k != TK::App) { return; }
    if (Is(x.args[0], "stands-for") && x.args.size() > 2) { defs[Raw(x.args[1])] = {{}, x.args[2]}; }
    if (Is(x.args[0], "stands-for-with")) { const Term p = terms.Get(x.args[2]); defs[Raw(x.args[1])] = {p.k == TK::App ? p.args : std::vector<uint32_t>{0}, x.args[3]}; }
    if (Is(x.args[0], "read-once") || Is(x.args[0], "whole-program")) { for (int i = 1; i < x.args.size(); i++) { Collect(x.args[i], defs); } }
  }
  using Defs = std::map<std::string, std::pair<std::vector<uint32_t>, uint32_t>>;  //name => parameters (the first is no parameter), what it stands for
  static uint32_t Unfold(uint32_t t, const Defs& defs, int deep_ = 0) {
    if (defs.empty() || deep_ > 200) { return t; }
    const Term x = terms.Get(t);
    if (x.k != TK::App) { auto it = defs.find(Raw(t)); return it != defs.end() && it->second.first.empty() ? Unfold(it->second.second, defs, deep_ + 1) : t; }
    if (Is(x.args[0], "call") && x.args.size() > 1) {
      if (auto it = defs.find(Raw(x.args[1])); it != defs.end() && it->second.first.size() == x.args.size() - 1 && !it->second.first.empty()) {
        std::map<uint32_t, uint32_t> in;
        for (int i = 1; i < it->second.first.size(); i++) { in[it->second.first[i]] = Unfold(x.args[i + 1], defs, deep_ + 1); }
        std::function<uint32_t(uint32_t)> put = [&](uint32_t y) -> uint32_t {
          if (auto p = in.find(y); p != in.end()) { return p->second; }
          const Term z = terms.Get(y);
          if (z.k != TK::App) { return y; }
          std::vector<uint32_t> a;
          for (int i = 1; i < z.args.size(); i++) { a.push_back(put(z.args[i])); }
          return MkApp(z.args[0], a);
        };
        Defs rest = defs;
        rest.erase(it->first);
        return Unfold(put(it->second.second), rest, deep_ + 1);
      }
    }
    std::vector<uint32_t> a;
    for (int i = 1; i < x.args.size(); i++) { a.push_back(Unfold(x.args[i], defs, deep_ + 1)); }
    return MkApp(x.args[0], a);
  }
  static void Flat(uint32_t t, int at, const std::map<std::string, uint32_t>& files, std::set<std::string>& read, std::vector<Item>& out, bool& ok) {
    const Term x = terms.Get(t);
    const uint32_t h = HeadOf(t);
    if (Is(h, "use-file")) {
      const std::string f = Raw(x.args[1]);
      if (!read.insert(f).second) { return; }  //PROBLEM: without #pragma once a second would be read again, and refused
      if (auto it = files.find(f); it != files.end()) { const Term w = terms.Get(it->second); if (w.k == TK::App) { for (int i = 1; i < w.args.size(); i++) { Flat(w.args[i], -1, files, read, out, ok); } } }
    }
    else if (Is(h, "read-once")) { ok = ok && x.args[1] == x.args[2]; for (int i = 3; i < x.args.size(); i++) { Flat(x.args[i], at, files, read, out, ok); } }
    else if (!Is(h, "use-library") && !Is(h, "stands-for") && !Is(h, "stands-for-with") && !Is(h, "do-nothing")) { out.push_back({t, at}); }
  }
  //p as it is once everything's put in: what's run, or worked out. False (err): it can't be told
  bool Whole(const Program& p, std::vector<Item>& out, Defs& defs) {
    const Term x = terms.Get(p.term);
    bool ok = true;
    std::set<std::string> read;
    for (const auto& [f, t] : p.files) { Collect(t, defs); if (!Uses(t)) { return false; } }
    if (!Uses(p.term)) { return false; }
    Collect(p.term, defs);
    if (x.k == TK::App) { for (int i = 1; i < x.args.size(); i++) { Flat(x.args[i], i - 1, p.files, read, out, ok); } }
    for (Item& i : out) { i.term = Unfold(i.term, defs); }
    return ok || Fail("what's between #ifndef and #endif is only told as reading a file once: both names have to be the same");
  }
  //Words with definitions put in as text
  bool Expand(const std::vector<Tok>& in, std::vector<Tok>& out, std::set<std::string> busy) const {
    for (int i = 0; i < in.size(); i++) {
      if (out.size() > 1000000) { return false; }
      const auto it = in[i].k == Tok::WORD && !busy.contains(in[i].s) ? macros.find(in[i].s) : macros.end();
      if (it == macros.end() || (it->second.with && (i + 1 >= in.size() || in[i + 1].s != "("))) { out.push_back(in[i]); continue; }
      const Macro& m = it->second;
      std::map<std::string, std::vector<Tok>> args;
      const int line = in[i].line;
      if (m.with) {
        std::vector<std::vector<Tok>> as(1);
        int d = 1, j = i + 2;
        for (; j < in.size() && d; j++) {
          if (in[j].k == Tok::MARK && (in[j].s == "(" || in[j].s == "[" || in[j].s == "{")) { d++; }
          if (in[j].k == Tok::MARK && (in[j].s == ")" || in[j].s == "]" || in[j].s == "}")) { d--; }
          if (!d) { break; }
          if (d == 1 && in[j].k == Tok::MARK && in[j].s == ",") { as.emplace_back(); } else { as.back().push_back(in[j]); }
        }
        if (d || as.size() != m.params.size()) { return false; }
        for (int k = 0; k < as.size(); k++) { if (!Expand(as[k], args[m.params[k]], busy)) { return false; } }
        i = j;
      }
      std::vector<Tok> body;
      for (Tok t : m.body) {
        t.line = line;
        if (auto a = args.find(t.s); t.k == Tok::WORD && a != args.end()) { body.insert(body.end(), a->second.begin(), a->second.end()); } else { body.push_back(t); }
      }
      std::set<std::string> b = busy;
      b.insert(it->first);
      if (!Expand(body, out, b)) { return false; }
    }
    return true;
  }
  //Does p mean the same with its definitions put in as text? #define SQ(x) x * x: SQ(1 + 2) isn't a square
  bool SameAsText(const Program& p) {
    const std::vector<Tok> was = toks;
    std::vector<Tok> lines, text_;
    for (int i = 0; i < was.size(); i++) {  //without the lines that define
      if (was[i].k != Tok::MARK || was[i].s[0] != '#') { lines.push_back(was[i]); continue; }
      const bool keep = was[i].s == headmark;
      for (; i < was.size() && was[i].k != Tok::NEWLINE; i++) { if (keep) { lines.push_back(was[i]); } }
      if (keep) { lines.push_back(was[i]); }
    }
    bool ok = Expand(lines, text_, {});
    if (!ok) { toks = was; return Fail("what #define puts in comes to too much"); }
    std::vector<uint32_t> want, got;
    std::vector<int> ats;
    if (ok) {
      const std::vector<Piece> ps0 = std::move(ps);
      const auto seen0 = std::move(seen);
      Begin();
      toks = text_;
      const int k = Read(Cat("program"), 0, 0, 0);
      ok = k >= 0 && toks[ps[k].end].k == Tok::EOT;
      std::vector<Item> a, b;
      Defs defs, none;
      Program q;
      if (ok) { q.term = Settle(ps[k].term, false); q.files = p.files; }
      ps = std::move(ps0);
      seen = std::move(seen0);
      if (ok && (!Whole(p, a, defs) || !Whole(q, b, none))) { toks = was; return false; }
      for (const Item& i : a) { want.push_back(i.term); ats.push_back(i.at); }
      for (const Item& i : b) { got.push_back(Unfold(i.term, defs)); }  //a file's own names
    }
    toks = was;
    if (ok && want == got) { return true; }
    int line = 0;
    for (int i = 0; i < want.size() && ok; i++) {
      if (i < got.size() && want[i] == got[i]) { continue; }
      for (const auto& [k, v] : p.lines) { if (k.first == ats[i] && (!line || v[0] < line)) { line = v[0]; } }
      break;
    }
    return Fail((line ? "line " + std::to_string(line) + ": " : "") + "a name from #define is put in as text, and there it doesn't mean what it stands for: it needs ( ) round it, and round what it's given");
  }

  void Begin() {
    toks.clear(); ps.clear(); seen.clear(); hoped.clear();
    types = types0; tags = tags0; enums = enums0;
    far = deep = 0;
    sharing = 0;
  }
  //What the program includes: libraries' rows, and its own files read (each once), before the rest
  bool Bring(const std::string& t, Program& p) {
    if (headmark.empty()) { return true; }
    std::stringstream in(t);
    int n = 1;
    for (std::string l; std::getline(in, l); n++) {
      l = Trim(l);
      if (!l.starts_with(headmark)) { continue; }
      l = Trim(l.substr(headmark.size()));
      const std::string at = "line " + std::to_string(n) + ": ";
      const size_t e = l.empty() ? 0 : l.find(l[0] == '<' ? '>' : '"', 1);
      if (e == 0 || e == std::string::npos) { continue; }  //said when it's read
      const std::string f = l.substr(0, e + 1), path = f.substr(1, f.size() - 2);
      if (l[0] == '<') { if (!Include(f)) { err = at + err; return false; } continue; }
      if (p.files.contains(f)) { continue; }
      if (path.starts_with("/") || path.find("..") != std::string::npos) { return Fail(at + "only files beside the program are read, not " + path); }
      std::ifstream file(p.from + "/" + path);
      if (p.from.empty() || !file) { return Fail(at + "there's no file " + path); }
      if (busy.contains(f)) { return Fail(at + path + " includes itself"); }
      std::stringstream ss;
      ss << file.rdbuf();
      CodeLang c = *this;
      c.busy.insert(f);
      const Program q = c.ReadText(ss.str(), p.from, p.files);
      if (!q.term) { return Fail(path + ", " + q.err); }
      for (const std::string& h : c.had) { Include(h); }
      for (const auto& [k, v] : c.types) { types0[k] = -1; }
      for (const auto& [k, v] : c.tags) { tags0[k] = -1; }
      for (const auto& [k, v] : c.enums) { enums0[k] = -1; }
      macros0 = c.macros;
      p.files.insert(q.files.begin(), q.files.end());
      p.files[f] = q.term;
    }
    return true;
  }
  std::set<std::string> busy;  //files being read

  Program ReadText(const std::string& t, const std::string& from = "", const std::map<std::string, uint32_t>& files = {}) {
    Program p;
    p.lang = name;
    p.from = from;
    p.files = files;
    err.clear();
    chooses = Chooses();
    unsaid = rules.contains("a line's end can end a statement");
    if (!Bring(t, p)) { p.err = err; return p; }
    Begin();
    macros = macros0;
    std::vector<Note> notes;
    if (!Tokenize(t, toks, notes)) { p.err = err; return p; }
    const int k = Read(Cat("program"), 0, 0, 0);
    if (k < 0 || toks[ps[k].end].k != Tok::EOT) { p.err = Why(); return p; }
    p.term = Settle(ps[k].term, false);
    Name(p.term, p.files);
    if (!ps[k].in.empty()) { for (int i = 0; i < ps[k].in[0].size(); i++) { Lines(ps[k].in[0][i], i, 0, p); } }
    Compare(k, Cat("program"), 0, 0, "", p.marks);
    std::vector<Out> out;
    if (!WriteAll(p, out)) { p.term = 0; p.err = "it can't be written back: " + err; return p; }  //what it means, and how it was written, say it all
    std::vector<int> to(toks.size(), out.size());  //by word read: that written
    for (int i = 0, j = 0; j < std::max(out.size(), toks.size() - 1); i++, j++) {
      if (j < out.size() && i + 1 < toks.size() && out[j].k == toks[i].k && out[j].s == toks[i].s) {
        to[i] = j;
        if (!toks[i].raw.empty() && toks[i].raw != Shown(out[j])) { p.marks.push_back({out[j].key, "written " + out[j].s, toks[i].raw}); }
        continue;
      }
      if (unsaid && j < out.size() && out[j].s == end) { p.marks.push_back({out[j].key, "unsaid", ""}); i--; continue; }
      p.term = 0;
      p.err = "line " + std::to_string(toks[std::min<int>(i, toks.size() - 1)].line) + ": it's written back as something else";
      return p;
    }
    for (const Note& n : notes) {
      if (n.after && n.before > 0) { p.marks.push_back({out[to[n.before - 1]].key, n.own ? "after" : "after inline", n.s}); }
      else { p.marks.push_back({to[n.before] < out.size() ? out[to[n.before]].key : "$", n.own ? "above" : "before", n.s}); }
    }
    Defs defs;
    Collect(p.term, defs);
    for (const auto& [n, d] : defs) {  //what each stands for, as text
      Macro& m = macros[n];
      m = {.with = !d.first.empty(), .term = d.second};
      for (int i = 1; i < d.first.size(); i++) { m.params.push_back(Raw(d.first[i])); }
      for (int i = 0; i + 1 < toks.size(); i++) {
        if (toks[i].k != Tok::MARK || toks[i].s[0] != '#' || toks[i + 1].s != n) { continue; }
        int b = i + 2;
        if (m.with) { while (toks[b].s != ")") { b++; } b++; }
        m.body.clear();
        for (; toks[b].k != Tok::NEWLINE; b++) { m.body.push_back(toks[b]); }
      }
    }
    if (!macros.empty() && !tongue && !SameAsText(p)) { p.term = 0; p.err = err; }
    return p;
  }

  /******************** WRITING ***********************/
  /* The first row that says a meaning, unless a mark says which it was. Brackets go round a value too loose for its place,
     and a block round what would take an else that isn't its own (closed) */
  struct Out {
    Tok::K k = Tok::WORD;
    std::string s, key;          //key: its place, for comments: the piece's and its number there
    bool sp = false;             //a space before it
    int brk = 0;                 //1: a line ends after it
    int in = 0;                  //1 opens a block, -1 closes one
  };
  using Bind = std::map<std::string, std::vector<uint32_t>>;
  std::map<std::tuple<uint32_t, int, int, uint32_t, bool>, int> can;  //the row a meaning is said by, -1 none
  std::set<std::tuple<uint32_t, int, int, uint32_t, bool>> trying;
  int circles = 0;
  std::map<std::string, std::string> forms, spelled;                    //place => its row, or its number as it was, from the marks
  std::set<std::string> kinds, unions;                                  //names of kinds (typedef), of unions
  bool lenient = false;                                                 //a mark says how it was: what a name is of isn't asked
  void Name(uint32_t t, const std::map<std::string, uint32_t>& files) {
    kinds.clear();
    unions.clear();
    std::function<void(uint32_t)> in = [&](uint32_t y) {
      const Term x = terms.Get(y);
      if (x.k != TK::App) { return; }
      if (Is(x.args[0], "name-kind") && x.args.size() > 2 && !(Is(HeadOf(x.args[2]), "define-struct") && terms.Get(x.args[2]).args[1] == x.args[1])) { kinds.insert(Raw(x.args[1])); }
      if (Is(x.args[0], "define-union")) { unions.insert(Raw(x.args[1])); }
      for (uint32_t a : x.args) { in(a); }
    };
    if (!headmark.empty()) { in(t); for (const auto& [f, y] : files) { in(y); } }
  }

  static bool Match(uint32_t pat, uint32_t t, Bind& b) {
    if (std::string n = SlotName(pat); !n.empty()) {  //a slot twice in a meaning: the same thing
      const auto [at, fresh] = b.try_emplace(n, std::vector<uint32_t>{t});
      return fresh || at->second[0] == t;
    }
    if (pat == t) { return true; }
    const Term p = terms.Get(pat), x = terms.Get(t);
    if (p.k != TK::App || x.k != TK::App || (p.args[0] != x.args[0] && (SlotName(p.args[0]).empty() || !Match(p.args[0], x.args[0], b)))) { return false; }  //K(X...): whatever kind K can be
    int all = -1;
    for (int i = 1; i < p.args.size(); i++) { if (SlotName(p.args[i]).ends_with("...")) { all = i; } }
    if (all < 0 ? p.args.size() != x.args.size() : x.args.size() + 1 < p.args.size()) { return false; }
    const int extra = int(x.args.size()) - int(p.args.size());  //-1: none of them
    for (int i = 1; i < p.args.size(); i++) {
      if (i == all) {
        std::string n = SlotName(p.args[i]);
        b[n.substr(0, n.size() - 3)] = std::vector<uint32_t>(x.args.begin() + i, x.args.begin() + i + extra + 1);
      }
      else if (!Match(p.args[i], x.args[all >= 0 && i > all ? i + extra : i], b)) { return false; }
    }
    return true;
  }
  static std::string Raw(uint32_t t) { const Term x = terms.Get(t); return x.k == TK::Sym && !x.s ? syms.Name(x.v) : ""; }
  bool LeafOf(int cat, uint32_t t) const {
    const std::string s = Raw(t);
    if (s.empty()) { return false; }
    if (cat == NUMBER) { return std::isdigit((unsigned char)s[0]) && Canon(s) == s; }
    if (cat == HEADER) { return s[0] == '<'; }
    if (!lenient && (cat == TAG || cat == KNOWNTAG) && (kinds.contains(s) || unions.contains(s))) { return false; }
    if (!lenient && cat == UNIONNAME && !unions.contains(s)) { return false; }
    if (cat == PIECE) { return s[0] == '"'; }
    if (cat == TEXT || cat == CHARACTER) { return s[0] == (cat == TEXT ? text : character); }
    return Lettered(s[0]) && !std::isdigit((unsigned char)s[0]) && (tongue || cat == ANYWORD || !Reserved(s));
  }
  //A type taken apart: what's said first, the marks before the name, those after it. false if it can't be written so
  bool Unwrap(uint32_t type, uint32_t& base, std::vector<const Around*>& pre, std::vector<std::pair<const Around*, uint32_t>>& post) const {
    auto layer = [&](bool before) {
      const Term x = terms.Get(type);
      if (x.k != TK::App) { return false; }
      for (const Around& a : around) {
        if (a.before != before || a.concept_ != x.args[0] || x.args.size() != (before || a.slot.cat < 0 ? 2 : 3)) { continue; }
        if (before) { pre.insert(pre.begin(), &a); } else { post.push_back({&a, x.args.size() > 2 ? x.args[2] : 0}); }
        type = x.args[1];
        return true;
      }
      return false;
    };
    while (layer(false)) {}
    while (layer(true)) {}
    base = type;
    return true;
  }
  bool CanDeclare(uint32_t n, uint32_t type, uint32_t said) {
    uint32_t base;
    std::vector<const Around*> pre;
    std::vector<std::pair<const Around*, uint32_t>> post;
    if (!LeafOf(NAME, n) || !Unwrap(type, base, pre, post)) { return false; }
    for (auto& [a, v] : post) { if (v && Choose(v, a->slot.cat, std::max(0, a->slot.lvl), 0, false) < 0) { return false; } }
    return said ? base == said : Choose(base, Cat("type"), 0, 0, false) >= 0;
  }
  uint32_t BaseOf(int row, const Bind& b) {  //the type said first in what this row declares, 0 if it declares nothing
    for (const Part& p : rows[row].parts) {
      if (p.cat != DECLARED || p.k != Part::SLOT) { continue; }
      uint32_t base;
      std::vector<const Around*> pre;
      std::vector<std::pair<const Around*, uint32_t>> post;
      Unwrap(b.at(p.s.substr(p.s.find(' ') + 1))[0], base, pre, post);
      return base;
    }
    return 0;
  }
  uint32_t BaseOf(uint32_t t, int cat) {
    const int r = Choose(t, cat, 0, 0, false);
    Bind b;
    return r >= 0 && Match(rows[r].mean, t, b) ? BaseOf(r, b) : 0;
  }
  bool Fits(int r, uint32_t t, int lvl, uint32_t said, bool closed, Bind& b) {
    const Row& w = rows[r];
    if (w.lvl < lvl || !Match(w.mean, t, b)) { return false; }
    if (w.parts.size() == 1 && w.parts[0].k == Part::BLOCK && !w.parts[0].list && !SlotName(w.mean).empty() && HeadOf(t) == Concept("block-of") && terms.Get(t).args.size() > 1) { return false; }  //a block in a block, for one thing that's a block already
    if (closed && (w.parts.empty() || w.parts.back().k == Part::SLOT) && (w.parts.empty() || w.pass.empty())) { if (Dangles(r)) { return false; } }
    for (int i = 0; i < w.parts.size(); i++) {
      const Part& p = w.parts[i];
      if (p.k != Part::SLOT && p.k != Part::BLOCK) { continue; }
      if (p.cat == DECLARED) {
        const size_t sp = p.s.find(' ');
        if (!CanDeclare(b[p.s.substr(0, sp)][0], b[p.s.substr(sp + 1)][0], said)) { return false; }
        continue;
      }
      const std::vector<uint32_t>& v = b[p.s];
      if (p.some && v.empty()) { return false; }
      uint32_t s = 0;
      for (uint32_t x : v) {
        if (p.own && !std::ranges::any_of(of[p.cat], [&](int k) { Bind o; return rows[k].pass.empty() && Match(rows[k].mean, x, o); })) { return false; }
        if (p.other && std::ranges::any_of(of[w.cat], [&](int k) { Bind o; return rows[k].pass.empty() && Match(rows[k].mean, x, o); })) { return false; }
        if (p.cat < LEAVES ? !LeafOf(p.cat, x) : Choose(x, p.cat, p.lvl, s, closed && i + 1 == w.parts.size() && p.k == Part::SLOT) < 0) { return false; }
        if (p.shared && !s) { s = BaseOf(x, p.cat); if (!s) { return false; } }
      }
    }
    return true;
  }
  //Would row r go on, if the word after it were its own (an if with no else, before an else)?
  bool Dangles(int r) const {
    for (int k : of[rows[r].cat]) {
      const auto &a = rows[r].parts, &b = rows[k].parts;
      if (b.size() <= a.size() || b[a.size()].k != Part::FIXED || !IsWordy(b[a.size()].s)) { continue; }
      bool same = true;
      for (int i = 0; i < a.size() && same; i++) { same = a[i].k == b[i].k && a[i].cat == b[i].cat && (a[i].k != Part::FIXED || a[i].s == b[i].s); }
      if (same) { return true; }
    }
    return false;
  }
  //The row t is said by as a cat of at least level lvl, -1 if none. closed: something follows that it mustn't take
  int Choose(uint32_t t, int cat, int lvl, uint32_t said, bool closed) {
    const auto key = std::tuple{t, cat, lvl, said, closed};
    if (auto it = can.find(key); it != can.end()) { return it->second; }
    if (!trying.insert(key).second) { circles++; return -1; }
    const int was = circles;
    const bool len = std::exchange(lenient, false);
    int got = -1;
    for (int r : of[cat]) { Bind b; if (Fits(r, t, lvl, said, closed, b)) { got = r; break; } }
    trying.erase(key);
    lenient = len;
    if (got >= 0 || circles == was) { can[key] = got; }
    if (trying.empty()) { circles = 0; }
    return got;
  }
  static std::string Down(const std::string& where, const Row& w, const std::string& slot, int i, bool list) {
    return !w.pass.empty() ? where + "^" : where + (where.empty() ? "" : ".") + slot.substr(0, slot.find(' ')) + (list ? std::to_string(i) : "");
  }
  //Does something follow part i of row w that a piece there could take for its own (else)?
  bool Followed(const Row& w, int i, bool closed) const {
    if (i + 1 == w.parts.size()) { return closed; }
    return w.parts[i + 1].k == Part::FIXED && IsWordy(w.parts[i + 1].s);
  }

  //How piece k was written, where it isn't how its meaning would be
  void Compare(int k, int cat, int lvl, uint32_t said, const std::string& where, std::vector<CodeMark>& out, bool closed = false) {
    const Piece p = ps[k];
    if (cat == DECLARED) {
      if (!p.in[0].empty()) { Compare(p.in[0][0], Cat("type"), 0, 0, where + ".T", out); }
      int n = 0;
      for (int i = 1; i < p.in.size(); i++) { Compare(p.in[i][0], SlotAfter(i - 1, p), 0, 0, where + ".L" + std::to_string(n++), out); }
      return;
    }
    if (p.row < 0) { if (cat == NUMBER && toks[p.from].s != Raw(p.term)) { out.push_back({where, "spelled", toks[p.from].s}); } return; }
    const Row& w = rows[p.row];
    if (Choose(p.term, cat, lvl, said, closed) != p.row) { out.push_back({where, "form", w.text}); }
    for (int i = 0; i < w.parts.size(); i++) {
      uint32_t s = w.parts[i].cat == DECLARED ? said : 0;
      for (int j = 0; j < p.in[i].size(); j++) {
        const Part& x = w.parts[i];
        Compare(p.in[i][j], x.cat, x.lvl, s, Down(where, w, x.s, j, x.list), out, x.k == Part::SLOT && Followed(w, i, closed));
        if (x.shared && !s) { s = SaidType(p.in[i][j]); }
      }
    }
  }
  int SlotAfter(int, const Piece&) const { for (const Around& a : around) { if (!a.before && a.slot.cat >= 0) { return a.slot.cat; } } return NAME; }  //PROBLEM: only one mark goes after a name (C's functions, stage 5)

  struct Writing {
    std::vector<Out> out;
    bool sp = false;
  };
  void Put(Writing& w, Tok::K k, const std::string& s, const std::string& where, int& n) {
    w.out.push_back({k, s, where + "#" + std::to_string(n++), w.sp});
    w.sp = false;
  }
  bool WriteDeclared(Writing& w, uint32_t name_, uint32_t type, uint32_t said, const std::string& where) {
    uint32_t base;
    std::vector<const Around*> pre;
    std::vector<std::pair<const Around*, uint32_t>> post;
    Unwrap(type, base, pre, post);
    if (!said) { if (!Write(w, base, Cat("type"), 0, 0, where + ".T", false)) { return false; } w.sp = true; if (w.out.back().in < 0) { w.out.back().brk = 0; } }
    int n = 0, l = 0;
    for (const Around* a : pre) { Put(w, IsWordy(a->s) ? Tok::WORD : Tok::MARK, a->s, where, n); }
    Put(w, Tok::WORD, Raw(name_), where, n);
    for (auto& [a, v] : post) {
      Put(w, Tok::MARK, a->s, where, n);
      if (v && !Write(w, v, a->slot.cat, std::max(0, a->slot.lvl), 0, where + ".L" + std::to_string(l++), false)) { return false; }
      Put(w, Tok::MARK, a->slot.s, where, n);
    }
    return true;
  }
  bool careful = false;       //brackets round what #define puts in as text, and round what it's given, where nothing says how it was written
  std::set<uint32_t> given_;  //...what it's given, while its text is written
  bool Bracketed(Writing& w, uint32_t t, int cat, const std::string& where, bool closed) {
    int n = 0;
    Put(w, Tok::MARK, "(", where, n);
    auto was = std::exchange(given_, {});
    was.erase(t);
    given_ = was;
    const bool ok = Write(w, t, cat, 0, 0, where, closed);
    given_ = was;
    if (terms.Get(t).k != TK::App) { given_.insert(t); }
    Put(w, Tok::MARK, ")", where, n);
    return ok;
  }
  bool Write(Writing& w, uint32_t t, int cat, int lvl, uint32_t said, const std::string& where, bool closed) {
    int n = 0;
    if (cat >= LEAVES && cats[cat] == "value" && given_.contains(t)) { return Bracketed(w, t, cat, where, closed); }
    if (cat < LEAVES) {
      const std::string s = cat != NUMBER && cat != TEXT && cat != CHARACTER && cat != HEADER && cat != PIECE ? Quoted(Raw(t)) : cat == NUMBER && spelled.contains(where) && Canon(spelled.at(where)) == Raw(t) ? spelled.at(where) : Raw(t);
      Put(w, cat == NUMBER ? Tok::NUM : cat == PIECE ? Tok::PIECE_ : cat == TEXT || cat == CHARACTER || cat == HEADER ? Tok::QUOTED : Tok::WORD, s, where, n);
      return true;
    }
    int r = -1;
    Bind b;
    if (auto it = forms.find(where); it != forms.end()) {
      lenient = true;
      for (int k : of[cat]) { b.clear(); if (rows[k].text == it->second && Fits(k, t, lvl, said, false, b)) { r = k; break; } }
      lenient = false;
    }
    if (r < 0) {
      r = Choose(t, cat, lvl, said, closed);
      b.clear();
      if (r < 0 || !Match(rows[r].mean, t, b)) { return Fail(Unsaid(t, cat, lvl)); }
    }
    const Row& x = rows[r];
    for (int i = 0; i < x.parts.size(); i++) {
      const Part& p = x.parts[i];
      w.sp |= p.sp;
      if (p.k == Part::HERE) { continue; }
      if (p.k == Part::NOT) {  //what would start wrongly goes in brackets
        const Writing was = {{}, w.sp};
        const size_t b0 = w.out.size();
        const Part& v = x.parts[i + 1];
        const std::string to = Down(where, x, v.s, 0, false);
        if (!Write(w, b[v.s][0], v.cat, v.lvl, 0, to, Followed(x, i + 1, closed))) { return false; }
        if (w.out.size() > b0 && w.out[b0].k != Tok::QUOTED && p.s.find(" " + w.out[b0].s + " ") != std::string::npos) {
          w.out.resize(b0);
          w.sp = was.sp;
          if (!Bracketed(w, b[v.s][0], Cat("value"), to, closed)) { return false; }
        }
        i++;
        continue;
      }
      if (p.k == Part::LINE) { Put(w, Tok::NEWLINE, "", where, n); w.out.back().brk = 1; continue; }
      if (p.k == Part::FIXED || p.k == Part::END) {
        if (i > 0 && !w.out.empty() && w.out.back().in < 0) { w.out.back().brk = 0; }  //} else, };
        if (p.k == Part::END && newline) { Put(w, Tok::NEWLINE, "", where, n); }
        else { const std::string& s = p.k == Part::END ? end : p.s; Put(w, !IsWordy(s) || s == woven.open ? Tok::MARK : std::isdigit((unsigned char)s[0]) ? Tok::NUM : Tok::WORD, s, where, n); }  //64 bits
        if (p.k == Part::END) { w.out.back().brk = 1; }
        continue;
      }
      if (p.k == Part::BLOCK) { Put(w, indent ? Tok::IN : Tok::MARK, open, where, n); w.out.back().in = w.out.back().brk = 1; }
      if (p.cat == DECLARED) {
        const size_t sp = p.s.find(' ');
        if (!WriteDeclared(w, b[p.s.substr(0, sp)][0], b[p.s.substr(sp + 1)][0], said, Down(where, x, p.s, 0, false))) { return false; }
        continue;
      }
      uint32_t s = 0;
      for (int j = 0; j < b[p.s].size(); j++) {
        if (p.comma && j) { if (w.out.back().in < 0) { w.out.back().brk = 0; } Put(w, Tok::MARK, ",", where, n); w.sp = true; }
        else if (j && cats[p.cat] != "weaving") { w.sp = true; }
        if (careful && p.cat >= LEAVES && x.parts[0].k == Part::FIXED && x.parts[0].s == "#define") {
          const uint32_t v = b[p.s][j];
          given_.clear();
          if (const auto g = b.find("P..."); g != b.end()) { given_.insert(g->second.begin(), g->second.end()); }
          if (const auto g = b.find("P"); g != b.end()) { given_.insert(g->second.begin(), g->second.end()); }
          const bool ok = terms.Get(v).k == TK::App ? Bracketed(w, v, p.cat, where, false) : Write(w, v, p.cat, p.lvl, 0, where, false);
          given_.clear();
          if (!ok) { return false; }
          continue;
        }
        if (!Write(w, b[p.s][j], p.cat, p.lvl, s, Down(where, x, p.s, j, p.list), p.k == Part::SLOT && Followed(x, i, closed))) { return false; }
        if (p.shared && !s) { s = BaseOf(b[p.s][j], p.cat); }
      }
      if (p.k == Part::BLOCK) {
        if (w.out.back().in > 0) { w.out.back().brk = 0; }  //{}
        w.sp = false;
        Put(w, indent ? Tok::OUT : Tok::MARK, close, where, n);
        w.out.back().in = -1;
        w.out.back().brk = 1;
      }
    }
    return true;
  }
  //The smallest part of t there's no way to say
  std::set<std::tuple<uint32_t, int, int>> asked;
  std::string Unsaid(uint32_t t, int cat, int lvl) {
    if (!asked.insert({t, cat, lvl}).second) { return ""; }  //rows that pass to one another: a value, whether it's so
    const std::string s = Unsaid1(t, cat, lvl);
    asked.erase({t, cat, lvl});
    return s;
  }
  std::string Unsaid1(uint32_t t, int cat, int lvl) {
    for (int r : of[cat]) {
      Bind b;
      if (rows[r].lvl < lvl || !rows[r].pass.empty() || !Match(rows[r].mean, t, b)) { continue; }
      for (const Part& p : rows[r].parts) {
        if ((p.k != Part::SLOT && p.k != Part::BLOCK) || p.cat < LEAVES) { continue; }
        for (uint32_t x : b[p.s]) { if (Choose(x, p.cat, p.lvl, 0, false) < 0) { if (std::string s = Unsaid(x, p.cat, p.lvl); !s.empty()) { return s; } } }
      }
    }
    for (int r : of[cat]) {
      if (rows[r].pass.empty()) { continue; }
      for (const Part& p : rows[r].parts) {
        if ((p.k != Part::SLOT) || p.cat < LEAVES || p.cat == cat || p.list) { continue; }
        if (std::string s = Unsaid(t, p.cat, p.lvl); !s.empty() && s != Cannot(t)) { return s; }
      }
    }
    return Cannot(t);
  }
  std::string Cannot(uint32_t t) const {
    const Term x = terms.Get(t);
    if (x.k == TK::App && x.args.size() > 1 && said.contains(x.args[0]) && terms.Get(x.args[1]).k == TK::Sym && terms.Get(x.args[1]).s && !said.contains(x.args[1])) { return Cannot(x.args[1]); }  //what it's changed by
    return name + " has no way to say " + TermStr(x.k == TK::App ? x.args[0] : t);
  }

  bool WriteAll(const Program& p, std::vector<Out>& out) {
    forms.clear();
    can.clear();
    trying.clear();
    circles = 0;
    err.clear();
    spelled.clear();
    for (const CodeMark& m : p.marks) { if (m.what == "form") { forms[m.where] = m.val; } if (m.what == "spelled") { spelled[m.where] = m.val; } }
    Name(p.term, p.files);
    if (!Uses(p.term)) { return false; }
    Writing w;
    const bool ok = Write(w, p.term, Cat("program"), 0, 0, "", false);
    out = std::move(w.out);
    return ok;
  }
  std::string WriteText(const Program& p) {
    std::vector<Out> out;
    if (!WriteAll(p, out)) { return ""; }
    std::multimap<std::string, const CodeMark*> notes;
    std::map<std::pair<std::string, std::string>, std::string> as;  //word and place => how it was written
    std::set<std::string> silent;
    for (const CodeMark& m : p.marks) {
      if (m.what.starts_with("written ")) { as[{m.where, m.what.substr(8)}] = m.val; }
      else if (m.what == "unsaid") { silent.insert(m.where); }
      else if (m.what != "form" && m.what != "spelled") { notes.insert({m.where, &m}); }
    }
    std::string s;
    int in = 0;
    bool fresh = true;  //at the start of a line
    auto line = [&]() { if (!fresh) { s += "\n"; fresh = true; } };
    auto put = [&](const std::string& x, bool sp) {
      if (x.empty()) { return; }
      if (fresh) { s += std::string(wide * in, ' '); } else if (sp) { s += " "; }
      s += x;
      if (tongue && fresh && words.contains(x)) { char& c = s[s.size() - x.size()]; c = std::toupper((unsigned char)c); }
      fresh = false;
    };
    auto say = [&](const std::string& key, bool after) {
      auto [a, b] = notes.equal_range(key);
      bool any = false;
      for (; a != b; ++a) {
        const CodeMark& m = *a->second;
        if (m.what.starts_with("after") != after) { continue; }
        if (m.what == "above") { line(); }
        put(m.val, true);
        const bool rest = std::ranges::any_of(comments, [&](const auto& c) { return c.second.empty() && m.val.starts_with(c.first); });  //takes the rest of the line
        if (rest || m.what == "above" || m.what == "after") { line(); }
        any = true;
      }
      return any;
    };
    for (int i = 0; i < out.size(); i++) {
      Out o = out[i];
      if (i + 1 < out.size() && o.k == Tok::WORD && out[i + 1].k == Tok::WORD) {
        for (const auto& j : joins) { if (j[0] == o.s && j[1] == out[i + 1].s) { o.s = j[2]; o.brk = out[++i].brk; break; } }
      }
      if (o.in < 0) { in--; if (i > 0 && out[i - 1].in <= 0) { line(); } }
      const bool said = say(o.key, false);
      const Out* b = nullptr;  //the word before it, on this line
      for (int j = i - 1; j >= 0 && !b; j--) { if (!out[j].s.empty()) { b = &out[j]; } }
      const auto was = as.find({o.key, o.s});
      const std::string shown = was != as.end() ? was->second : silent.contains(o.key) && o.s == end ? "" : Shown(o);
      const bool open_ = b && !woven.in.empty() && b->k == Tok::MARK && b->s == woven.in && shown.starts_with("{");  //f"{ {1} }"
      put(shown, (o.sp && !(b && b->k == Tok::MARK && b->s == woven.in)) || said || open_ || (b && !o.s.empty() && o.k != Tok::PIECE_ && b->k != Tok::PIECE_ && Runs(b->s, shown)));
      const bool joined = !joiner.empty() && o.k == Tok::NEWLINE && shown == joiner, joins1 = !joiner.empty() && i + 1 < out.size() && out[i + 1].k == Tok::NEWLINE && as.contains({out[i + 1].key, ""});
      if (o.in > 0) { in++; }
      const bool noted = say(o.key, true);
      if (joined) { s += " "; } else if (o.brk && !joins1 && !(noted && fresh)) { line(); }
    }
    say("$", false);
    line();
    return s;
  }
  std::string Shown(const Out& o) const { return o.k == Tok::PIECE_ ? Piece1(o.s) : o.s; }
  //Would a and b, side by side, be read as something else (- and -, int and x)?
  bool Runs(const std::string& a, const std::string& b) const {
    if (b.empty()) { return false; }
    if (Lettered(a.back()) && Lettered(b[0])) { return true; }
    if (Letter(a[0]) || (!quotes.empty() && (a[0] == '"' || a[0] == '\'' || a == woven.open)) || a[0] == '`' || a[0] == text || a[0] == character || (a[0] == '<' && a.back() == '>' && a.size() > 2)) { return false; }
    for (const auto& c : comments) { if ((a + b).find(c.first) != std::string::npos) { return true; } }
    return Longest(a + b, 0) != a;
  }
};
