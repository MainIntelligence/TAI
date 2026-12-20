#pragma once
#include <cstdlib>
#include <fstream>
#include <iostream>
#include <sstream>
#include <string>
#include <unordered_map>
#include <vector>
#include "Cat.h"
#include "Term.h"

/******************** FILE HELPERS ***********************/
//Calls fn(line, indent) for every non-blank, non-comment line, with leading spaces removed (a tab counts as 2)
template <typename F>
bool ForLines(const std::string& path, F fn) {
  std::ifstream in(path);
  if (!in) { std::cerr << "Can't open " << path << "\n"; return false; }
  std::string line;
  int no = 0;
  bool ok = true, incomment = false;
  while (std::getline(in, line)) {
    no++;
    size_t b = line.find_first_not_of(" \t\r");
    if (b == std::string::npos) { continue; }
    if (incomment || line.compare(b, 2, "/*") == 0) {
      incomment = line.find("*/") == std::string::npos;
      continue;
    }
    if (line.compare(b, 2, "//") == 0) { continue; }
    int indent = 0;
    for (int i = 0; i < b; i++) { indent += line[i] == '\t' ? 2 : 1; }
    if (!fn(line.substr(b), indent)) { std::cerr << path << ":" << no << ": bad line: " << line << "\n"; ok = false; }
  }
  return ok;
}

inline std::vector<std::string> SplitTrim(const std::string& s, char sep) {
  std::vector<std::string> out;
  std::stringstream ss(s);
  std::string part;
  while (std::getline(ss, part, sep)) {
    size_t b = part.find_first_not_of(" \t"), e = part.find_last_not_of(" \t\r");
    if (b != std::string::npos) { out.push_back(part.substr(b, e - b + 1)); }
  }
  return out;
}

/******************** WORD TYPES ***********************/
//Data/types.txt: word types (thing, action.trans, determiner, ...), each with one or more category + template senses
struct TypeSense {
  uint32_t cat = 0, tmpl = 0;
  float weight = 1;
};

struct WordType {
  std::string name, cls;  //cls = name up to the first '.', e.g. action.trans => action
  std::string pos;        //part of speech = the branch of the type tree it belongs in (noun, verb, ...)
  std::vector<TypeSense> senses;
};

//Which type-tree branch a word whose first type has this class belongs in. Nouns go under noun, verbs under action, ...
inline std::string PosOf(const std::string& cls) {
  static const std::unordered_map<std::string, std::string> pos = {
    {"thing", "noun"}, {"name", "noun"},
    {"pronoun", "pronoun"}, {"relative", "pronoun"}, {"wh", "pronoun"},
    {"action", "action"}, {"aux", "action"}, {"modal", "action"},
    {"adjective", "adjective"}, {"ordinal", "adjective"},
    {"adverb", "adverb"}, {"negation", "adverb"},
    {"determiner", "determiner"}, {"numeral", "determiner"},
    {"preposition", "preposition"}, {"operator", "operator"},
    {"conjunction", "conjunction"}, {"complementizer", "conjunction"},
    {"interjection", "interjection"},
    {"possessive", "grammar"}, {"question", "grammar"}, {"infinitive", "grammar"}};
  auto it = pos.find(cls);
  return it == pos.end() ? "" : it->second;
}

//A word's types as listed in tree.txt: type index + weight
using TypeList = std::vector<std::pair<int, float>>;

struct TypeTable {
  std::vector<WordType> types;
  std::unordered_map<std::string, int> ids;

  /******************** DIRECTIONS ***********************/
  /* Named slashes (types.txt WORD ORDER): slash subj: group subject => |subj: is \ when subject comes before group in
     the grammar's word order (grammar.txt order lines, the ones Speak says by), else /. Reading and speaking share it */
  const std::map<std::string, std::vector<std::string>>* orders = nullptr;  //Lexicon::orders, set before Load
  std::map<std::string, char> slashes;
  std::map<std::string, uint32_t> named;  //category VP: S|subj:NP
  //slash NAME: FUNCTOR ARG [ORDER]
  bool Slash(const std::string& full, std::string& err) {
    std::string line = full.substr(0, full.find("//"));
    size_t colon = line.find(':');
    std::stringstream hs(line.substr(0, colon)), ws(colon == std::string::npos ? "" : line.substr(colon + 1));
    std::string kw, name, fun, arg, only;
    hs >> kw >> name;
    if (!(ws >> fun >> arg)) { err = "slash needs a functor and an argument slot"; return false; }
    ws >> only;
    if (!orders) { err = "no word order loaded (grammar.txt)"; return false; }
    char dir = 0;
    std::string first;
    for (auto& [on, slots] : *orders) {
      if (!only.empty() && on != only) { continue; }
      auto f = std::ranges::find(slots, fun), a = std::ranges::find(slots, arg);
      if (f == slots.end() || a == slots.end()) { continue; }
      char d = a < f ? '\\' : '/';
      if (dir && d != dir) { err = "orders " + first + " and " + on + " disagree on " + arg + " and " + fun + ": name one"; return false; }
      if (!dir) { first = on; }
      dir = d;
    }
    if (!dir) { err = "no order has both " + fun + " and " + arg; return false; }
    slashes[name] = dir;
    return true;
  }
  //A category with named slashes in the grammar's directions: (S|subj:NP)|obj:NP => (S\NP)/NP
  bool Directions(std::string& cat, std::string& err) const {
    std::string out;
    for (size_t i = 0; i < cat.size(); i++) {
      if (cat[i] != '|') { out += cat[i]; continue; }
      size_t c = cat.find(':', i);
      if (c == std::string::npos) { err = "| with no : in " + cat; return false; }
      auto it = slashes.find(cat.substr(i + 1, c - i - 1));
      if (it == slashes.end()) { err = "unknown slash " + cat.substr(i + 1, c - i - 1); return false; }
      out += it->second;
      i = c;
    }
    cat = out;
    return true;
  }
  uint32_t Named(const std::string& name) const { auto it = named.find(name); return it == named.end() ? 0 : it->second; }

  //name  category  [@weight]  template; slash and category lines (DIRECTIONS)
  bool Load(const std::string& path) {
    bool ok = ForLines(path, [&](const std::string& full, int) {
      const std::string& line = full;
      std::stringstream ss(line);
      std::string name, cat, err;
      ss >> name;
      if (name == "slash") {
        if (!Slash(line, err)) { std::cerr << "types: " << err << "\n"; return false; }
        return true;
      }
      if (name == "category") {
        std::string line = full.substr(0, full.find("//"));
        size_t colon = line.find(':');
        std::stringstream hs(line.substr(0, colon)), ws(colon == std::string::npos ? "" : line.substr(colon + 1));
        std::string kw, cn;
        hs >> kw >> cn;
        ws >> cat;
        if (!Directions(cat, err)) { std::cerr << "types: " << err << "\n"; return false; }
        named[cn] = ParseCat(cat);
        return named[cn] != 0;
      }
      ss >> cat >> std::ws;
      if (!Directions(cat, err)) { std::cerr << "types: " << err << "\n"; return false; }
      TypeSense ts;
      if (ss.peek() == '@') { ss.get(); ss >> ts.weight >> std::ws; }
      std::string tmpl;
      std::getline(ss, tmpl);
      while (!tmpl.empty() && std::isspace((unsigned char)tmpl.back())) { tmpl.pop_back(); }
      ts.cat = ParseCat(cat);
      ts.tmpl = ParseTemplate(tmpl);
      if (!ts.cat || !ts.tmpl) { return false; }
      if (!ids.count(name)) {
        std::string cls = name.substr(0, name.find('.'));
        if (PosOf(cls).empty()) { std::cerr << "Type " << name << ": no part of speech for class " << cls << " (see PosOf)\n"; return false; }
        ids[name] = types.size();
        types.push_back({name, cls, PosOf(cls), {}});
      }
      types[ids[name]].senses.push_back(ts);
      if (std::getenv("TAI_DUMPCATS")) { std::cerr << "CAT " << name << " " << CatStr(ts.cat) << "\n"; }  //FOR TESTING
      return true;
    });
    //The parser's own categories in this grammar's directions (Cat.h; English's are the defaults)
    for (auto [n, c] : std::initializer_list<std::pair<const char*, uint32_t*>>{{"VP", &CAT_VP}, {"SGAP", &CAT_SGAP}, {"NPMOD", &CAT_NPMOD},
           {"VPMOD", &CAT_VPMOD}, {"BVP", &CAT_BVP}, {"TRANSPART", &CAT_TRANSPART}, {"PASSVP", &CAT_PASSVP}, {"SINGVP", &CAT_SINGVP}}) {
      if (uint32_t x = Named(n)) { *c = x; }
    }
    //and the slashes its rules ask (Cat.h SlashDirs)
    for (auto [n, d] : std::initializer_list<std::pair<const char*, bool*>>{{"subj", &dirs.subj}, {"obj", &dirs.obj}, {"post", &dirs.post},
           {"pre", &dirs.pre}, {"pobj", &dirs.pobj}, {"rhead", &dirs.rhead}, {"avp", &dirs.avp}, {"wh", &dirs.wh}, {"conjl", &dirs.conjl}, {"conjr", &dirs.conjr}, {"rise", &dirs.rise}}) {
      if (auto it = slashes.find(n); it != slashes.end()) { *d = it->second == '\\'; }
    }
    return ok;
  }

  int Find(const std::string& name) const { auto it = ids.find(name); return it == ids.end() ? -1 : it->second; }

  //"action.trans, thing@0.3" => list. Returns false and sets err on an unknown type
  bool Parse(const std::string& s, TypeList& out, std::string& err) const {
    for (std::string t : SplitTrim(s, ',')) {
      float w = 1;
      size_t at = t.find('@');
      if (at != std::string::npos) { w = std::stof(t.substr(at + 1)); t = t.substr(0, at); }
      int ti = Find(t);
      if (ti < 0) { err = "unknown type '" + t + "'"; return false; }
      out.push_back({ti, w});
    }
    return true;
  }

  std::string Str(const TypeList& tl) const {
    std::string s;
    for (int i = 0; i < tl.size(); i++) {
      std::ostringstream w;
      w << tl[i].second;
      s += (i ? ", " : "") + types[tl[i].first].name + (tl[i].second != 1 ? "@" + w.str() : "");
    }
    return s;
  }
};

inline TypeTable wtypes;
