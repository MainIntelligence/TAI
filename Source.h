#pragma once
#include "Common.h"
#include <algorithm>
#include <cctype>
#include <cstdint>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <map>
#include <set>
#include <sstream>
#include <string>
#include <vector>

/******************** WHAT'S SENT BACK (JSON) ***********************/
//Read only, by where things are in it: query.pages.0.title
struct JsonIn {
  enum Kind : uint8_t { NONE, NOTHING, YES, NO, NUMBER, TEXT, LIST, THING };
  Kind k = NONE;
  std::string s;                                    //a text, or a number as written
  std::vector<std::pair<std::string, JsonIn>> in;   //a list's or thing's parts (a list's with no names)
  static constexpr int DEEP = 64;
  static void Put(std::string& o, uint32_t c) {  //as UTF-8
    if (c < 0x80) { o += char(c); }
    else if (c < 0x800) { o += char(0xc0 | c >> 6); o += char(0x80 | (c & 63)); }
    else if (c < 0x10000) { o += char(0xe0 | c >> 12); o += char(0x80 | (c >> 6 & 63)); o += char(0x80 | (c & 63)); }
    else { o += char(0xf0 | c >> 18); o += char(0x80 | (c >> 12 & 63)); o += char(0x80 | (c >> 6 & 63)); o += char(0x80 | (c & 63)); }
  }
  static bool Read(const std::string& t, JsonIn& j) { size_t p = 0; if (!Read(t, p, j, 0)) { return false; } Skip(t, p); return p == t.size(); }
  static void Skip(const std::string& t, size_t& p) { while (p < t.size() && std::strchr(" \t\r\n", t[p]) && t[p]) { p++; } }
  static bool Hex(const std::string& t, size_t& p, uint32_t& v) {
    if (p + 4 > t.size()) { return false; }
    v = 0;
    for (int i = 0; i < 4; i++, p++) { if (!std::isxdigit((unsigned char)t[p])) { return false; } v = v * 16 + (t[p] <= '9' ? t[p] - '0' : (t[p] | 32) - 'a' + 10); }
    return true;
  }
  static bool Text(const std::string& t, size_t& p, std::string& o) {
    for (p++; p < t.size() && t[p] != '"';) {
      if ((unsigned char)t[p] < 32) { return false; }
      if (t[p] != '\\') { o += t[p++]; continue; }
      if (++p >= t.size()) { return false; }
      const char c = t[p++];
      if (const char* at = std::strchr("\"\\/bfnrt", c); at && c) { o += "\"\\/\b\f\n\r\t"[at - "\"\\/bfnrt" + 0]; continue; }
      uint32_t a, b;
      if (c != 'u' || !Hex(t, p, a)) { return false; }
      if (a >= 0xd800 && a < 0xdc00) {  //two halves of one letter
        if (t.compare(p, 2, "\\u")) { return false; }
        p += 2;
        if (!Hex(t, p, b) || b < 0xdc00 || b > 0xdfff) { return false; }
        a = 0x10000 + ((a - 0xd800) << 10) + b - 0xdc00;
      } else if (a >= 0xdc00 && a < 0xe000) { return false; }
      Put(o, a);
    }
    return p < t.size() && t[p++] == '"';
  }
  static bool Read(const std::string& t, size_t& p, JsonIn& j, int deep) {
    Skip(t, p);
    if (p >= t.size() || deep > DEEP) { return false; }
    const char c = t[p];
    if (c == '"') { j.k = TEXT; return Text(t, p, j.s); }
    if (c == '[' || c == '{') {
      j.k = c == '[' ? LIST : THING;
      const char end = c == '[' ? ']' : '}';
      p++;
      Skip(t, p);
      if (p < t.size() && t[p] == end) { p++; return true; }
      for (;;) {
        j.in.emplace_back();
        if (c == '{') { Skip(t, p); if (p >= t.size() || t[p] != '"' || !Text(t, p, j.in.back().first)) { return false; } Skip(t, p); if (p >= t.size() || t[p++] != ':') { return false; } }
        if (!Read(t, p, j.in.back().second, deep + 1)) { return false; }
        Skip(t, p);
        if (p >= t.size() || (t[p] != ',' && t[p] != end)) { return false; }
        if (t[p++] == end) { return true; }
      }
    }
    for (const auto& [w, kind] : {std::pair<std::string, Kind>{"true", YES}, {"false", NO}, {"null", NOTHING}}) { if (!t.compare(p, w.size(), w)) { p += w.size(); j.k = kind; return true; } }
    while (p < t.size() && (std::isdigit((unsigned char)t[p]) || std::strchr("+-.eE", t[p])) && t[p]) { j.s += t[p++]; }
    j.k = NUMBER;
    return !j.s.empty();
  }
  const JsonIn& At(const std::string& where) const {
    static const JsonIn none;
    const JsonIn* j = this;
    std::stringstream ss(where);
    for (std::string w; std::getline(ss, w, '.');) {
      const JsonIn* n = nullptr;
      if (j->k == LIST) { size_t i = 0; for (char c : w) { i = std::isdigit((unsigned char)c) && i < 100000 ? i * 10 + c - '0' : 100000; } if (i < j->in.size()) { n = &j->in[i].second; } }
      else { for (const auto& [k, v] : j->in) { if (k == w) { n = &v; } } }
      if (!n) { return none; }
      j = n;
    }
    return *j;
  }
};

/******************** ENTRIES ***********************/
//One thing a source says a word is, and how it's said
struct Meant {
  std::string lang, part, text;      //our code for the language (en); its class there (noun); what it means, as said
  int origin = 0;                    //words spelled alike that aren't one word are told apart: 1, 2, .. 0 if there's one
  std::vector<std::string> labels;   //transitive, rude, obsolete
  std::vector<std::string> links;    //the words in it that have entries of their own: those that matter
  std::string of;                    //a form of this word, or another way to write it
  std::vector<std::string> forms;    //which form (PAST PLURAL), none for another way to write it
  std::vector<std::string> names;    //names in it that aren't words: Canis lupus
  std::vector<std::string> examples; //sentences it's said in
  std::vector<std::string> against;  //words that mean the opposite
  std::vector<std::string> with;     //words it's said with: eye, eyelash (to bat an eye)
  std::vector<std::string> alike;    //...and the same
  std::vector<std::string> to, by;   //a doing's: what it says it's done to, (someone), and by, of a person (TAI.h WHAT A VERB TAKES)
  std::vector<std::string> seento, seenby;  //...and what its examples show
  std::vector<std::string> sized;    //a thing's: under town, over hamlet, about 0.25 (meters): how big what it says makes it (TAI.h HOW BIG IT SAYS)
  std::vector<std::string> over;     //what sort of thing it says it is, the nearest first: suid, mammal, animal
  bool whole = true;                 //nothing in it was left unread
  int deep = 1;                      //2: a sort of what the one of 1 before it means (##)
  bool full = false;                 //no word before it is shortened for it: le hérisson, not l'hérisson
  std::string says;                  //of two words: what it means beside one of them: talk smack, insulting comments
  std::string from;                  //its page doesn't say this: it was had from what's said with it (talk smack)
  int last = 0;                      //the latest year it's known to have been said in, STILL if it still is; 0 not known
  static constexpr int STILL = 2000;
  std::string gender, plural;        //as its class's heading says: feminine, masculine; its plural when it's no regular one (œil: yeux)
};
//A word of another of our languages for one of the word's meanings (sense, as the source says it: animal)
struct Rendered { std::string lang, word, part, gender, sense; };
struct Sounded { std::string lang, ipa; int origin = 0; std::vector<std::string> who; };
/* What's said with a word, by its page's derived terms: smack (the 3rd spelled so): talk smack, smack talk. What they mean says what the word itself is there
   (TAI.h BY WHAT'S SAID WITH IT) */
struct SaidWith { std::string text; int origin = 0; };
struct Entry {
  std::string word, source, address, when, version;
  bool there = false;                //the source has it; no: it was asked, and it hasn't
  std::string raw;                   //as sent, only the parts in our languages
  std::vector<Meant> means;
  std::vector<Sounded> sounds;
  std::vector<Rendered> renders;     //the word in our other languages
  bool own = false;                  //read back from its own dictionary (Pages.h)
  std::string more;                  //the page with more of those: black/translations
  std::vector<SaidWith> terms;       //...and as a thing's: talk smack
  std::vector<std::string> topics;   //what its meanings are of, all together: Male people, Insects
  //Of a topic (Article.h): raw is its opening, as sent, till it's read
  std::string title;                 //what the article is called: Cattle, asked for cow
  bool several = false;              //many things are called so
  std::vector<std::string> says;     //what was taken from it, in this mind's own words
};

/******************** SOURCES ***********************/
/* A place on the network that says things, told of in Data/sources/<name>.txt (Wiktionary.txt says how one's written): what's
   asked, how, and what the marks in its text come to. Nothing here knows a source by name. What it sends is text from
   outside: only read, never done, and what isn't understood is counted, not guessed */
struct Source1 {
  std::string name, use, site, ask, err;
  std::string each, title, missing, text, version, several;
  std::vector<std::string> renamed;   //lists of what's an article by another name
  std::set<std::string> shorts;       //words a point after doesn't end a sentence
  int most = 1, again = 30;
  double apart = 1, lo = 0.6, hi = 0.9;
  struct Mark1 { std::string doing; std::vector<std::string> with; };
  std::map<std::string, std::string> langs, sections, tags, needs;  //English: en; Noun: word noun; past part: PARTICIPLE; address: why
  std::map<std::string, Mark1> marks;
  std::map<std::string, std::string> labels;  //uncountable: mass
  std::map<std::string, std::string> genders; //f: feminine
  std::set<std::string> alone, still; //labels only of the meaning they're on, not those under it; words that say it's said yet: from, since
  std::set<std::string> everyday;  //labels of what everyone says when talking (everyday: informal): hardly less likely for it
  std::vector<std::string> dated;     //what a quote's year is given by: year, date
  bool isFull = false;                //the line being read says no word is shortened before it
  std::vector<std::string> by;        //who the sounds on the line being read are said by
  std::map<std::string, int> unread;  //marks with no line, how often
  static constexpr int DEEP = 20;     //marks in marks
  static constexpr size_t WORK = 16 << 20, LINKS = 200, EXAMPLES = 8;  //bytes gone through for one entry, however marks are put in marks; links and examples kept of a meaning
  size_t work = 0;

  static std::vector<std::string> Words(const std::string& s) { std::vector<std::string> o; std::stringstream ss(s); for (std::string w; ss >> w;) { o.push_back(w); } return o; }
  static std::string Trim(const std::string& s) { const size_t a = s.find_first_not_of(" \t\r\n"); return a == std::string::npos ? "" : s.substr(a, s.find_last_not_of(" \t\r\n") - a + 1); }
  static std::vector<std::string> SplitAt(const std::string& s) { std::vector<std::string> o; std::stringstream ss(s); for (std::string w; std::getline(ss, w, ',');) { if (!(w = Trim(w)).empty()) { o.push_back(w); } } return o; }
  /* WHEN IT'S SAID: how old a meaning is, by the dates given with it (from 14th c.: it still is; 16th to 18th c.: till 1800) and the years
     of what's quoted of it. A label only says it's old; not how old, nor that one with no label was last quoted in 1526 */
  int Till(const std::vector<std::string>& ps) const {  //a lone century is when it began, more likely than not: nothing's known of when it ended
    int n = 0, most = 0;
    for (const std::string& p : ps) {
      for (size_t i = 0; i < p.size();) {
        if (std::isalpha((unsigned char)p[i])) {
          size_t z = i;
          while (z < p.size() && std::isalpha((unsigned char)p[z])) { z++; }
          std::string w = p.substr(i, z - i);
          std::ranges::transform(w, w.begin(), [](unsigned char c) { return std::tolower(c); });
          if (still.contains(w)) { return Meant::STILL; }
          i = z;
        }
        else if (std::isdigit((unsigned char)p[i])) {
          size_t z = i;
          while (z < p.size() && std::isdigit((unsigned char)p[z])) { z++; }
          const int y = z - i > 4 ? 0 : std::atoi(p.substr(i, z - i).c_str());
          if (y) { n++; most = std::max(most, y < 22 ? y * 100 : y); }  //the 18th century ends in 1800
          i = z;
        }
        else { i++; }
      }
    }
    return n > 1 ? std::min(most, Meant::STILL) : 0;
  }
  int Quoted(const std::string& l) const {  //|year=1526, |date=October 21, 2010
    int most = 0;
    for (const std::string& k : dated) {
      for (size_t at = l.find("|" + k + "="); at != std::string::npos; at = l.find("|" + k + "=", at + 1)) {
        const size_t z = l.find_first_of("|}", at + 1);
        const std::string v = l.substr(at, z == std::string::npos ? z : z - at);
        for (size_t i = 0; i < v.size(); i++) {
          if (!std::isdigit((unsigned char)v[i])) { continue; }
          size_t e = i;
          while (e < v.size() && std::isdigit((unsigned char)v[e])) { e++; }
          if (e - i == 4) { most = std::max(most, std::atoi(v.substr(i, 4).c_str())); }
          i = e;
        }
      }
    }
    return std::min(most, Meant::STILL);
  }
  bool Load(const std::string& path) {
    std::ifstream in(path);
    if (!in) { err = "can't open " + path; return false; }
    name = std::filesystem::path(path).stem().string();
    bool note = false;
    int n = 0;
    for (std::string l; std::getline(in, l);) {
      n++;
      if (note || l.starts_with("/*")) { note = l.find("*/") == std::string::npos; continue; }
      if (l.empty() || l.starts_with("//")) { continue; }
      const size_t c = l.find(": ");
      const auto bad = [&](const std::string& why) { err = path + ":" + std::to_string(n) + ": " + why; return false; };
      if (c == std::string::npos) { return bad("it needs a : in \"" + l + "\""); }
      const std::string k = l.substr(0, c), v = Trim(l.substr(c + 2));
      const size_t sp = k.find(' ');
      const std::string what = k.substr(0, sp), of = sp == std::string::npos ? "" : k.substr(sp + 1);
      if (what == "language") { langs[of] = v; }
      else if (what == "section") { sections[of] = v; }
      //else if (what == "tag") { tags[of] = v; }
      else if (what == "tag") { std::stringstream ss(of); for (std::string w; std::getline(ss, w, ',');) { tags[Trim(w)] = v; } }
      else if (what == "gender") { std::stringstream ss(of); for (std::string w; std::getline(ss, w, ',');) { genders[Trim(w)] = v; } }
      else if (what == "label") {
        if (!std::set<std::string>{"types", "mass", "count", "casual", "formal", "rude", "old", "plain", "apart"}.contains(Words(v).empty() ? "" : Words(v)[0])) { return bad("a label can't " + v); }
        std::stringstream ss(of);
        for (std::string w; std::getline(ss, w, ',');) { labels[Trim(w)] = v; }
      }
      else if (what == "needs") { needs[of] = v; }
      else if (what == "everyday") { for (const std::string& w : SplitAt(v)) { everyday.insert(w); } }
      else if (what == "alone") { for (const std::string& w : SplitAt(v)) { alone.insert(w); } }
      else if (what == "dated") { for (const std::string& w : SplitAt(v)) { dated.push_back(w); } }
      else if (what == "still") { for (const std::string& w : SplitAt(v)) { still.insert(w); } }
      else if (what == "mark") {
        Mark1 m;
        m.with = Words(v);
        m.doing = m.with[0];
        m.with.erase(m.with.begin());
        if (!std::set<std::string>{"say", "name", "label", "form", "same", "sound", "by", "example", "phrases", "against", "alike", "over", "topic", "which", "when", "nothing", "head", "sense", "render", "more", "aside", "full", "mass"}.contains(m.doing)) { return bad("a mark can't " + m.doing); }
        if (of == ",") { marks[of] = m; continue; }  //a comma that's there if you like
        std::stringstream ss(of);
        for (std::string w; std::getline(ss, w, ',');) { marks[Trim(w)] = m; }
      }
      else if (what == "for") { use = v; }
      else if (what == "site") { site = v; }
      else if (what == "ask") { ask = v; }
      else if (what == "most") { most = std::max(1, std::atoi(v.c_str())); }
      else if (what == "again") { again = std::atoi(v.c_str()); }
      else if (what == "apart") { apart = std::max(1.0, std::atof(v.c_str())); }  //never quicker than one a second
      else if (what == "trust") { if (std::sscanf(v.c_str(), "%lf..%lf", &lo, &hi) != 2 || lo < 0 || lo > hi || hi > 1) { return bad("a bad range"); } }
      else if (what == "each") { each = v; }
      else if (what == "title") { title = v; }
      else if (what == "missing") { missing = v; }
      else if (what == "text") { text = v; }
      else if (what == "version") { version = v; }
      else if (what == "several") { several = v; }
      else if (what == "renamed") { renamed = SplitAt(v); }
      else if (what == "short") { for (const std::string& w : SplitAt(v)) { shorts.insert(w); } }
      else { return bad("I don't know what " + what + " is"); }
    }
    if (site.empty() || ask.find("<WORDS>") == std::string::npos || text.empty()) { err = path + ": it doesn't say what's asked, or where"; return false; }
    return true;
  }

  /******************** ASKING ***********************/
  //Can s be asked for: only a word or a few, of letters: nothing that means something in an address or a title, and nothing of
  //anyone's (a number, a mail address)
  static bool Askable(const std::string& s) {
    return !s.empty() && s.size() <= 80 && s.front() != ' ' && s.back() != ' ' && s.front() != ':' && std::ranges::all_of(s, [](unsigned char c) { return std::isalpha(c) || c >= 0x80 || c == ' ' || c == '-' || c == '\''; }) &&
           std::ranges::any_of(s, [](unsigned char c) { return std::isalpha(c) || c >= 0x80; });
  }
  static std::string Unpercent(const std::string& s) {
    std::string o;
    for (size_t i = 0; i < s.size(); i++) {
      if (s[i] == '%' && i + 2 < s.size()) { o += (char)std::strtol(s.substr(i + 1, 2).c_str(), nullptr, 16); i += 2; } else { o += s[i]; }
    }
    return o;
  }
  static std::string Percent(const std::string& s) {
    std::string o;
    for (unsigned char c : s) { if (std::isalnum(c) || c == '-' || c == '.') { o += c; } else { o += '%'; o += "0123456789ABCDEF"[c >> 4]; o += "0123456789ABCDEF"[c & 15]; } }
    return o;
  }
  std::string Address(const std::vector<std::string>& words) const {
    std::string w, a = ask;
    for (const std::string& x : words) { w += Sep(w, "%7C") + Percent(x); }
    a.replace(a.find("<WORDS>"), 7, w);
    return "https://" + site + a;
  }
  //Its answer about words: an entry for each it says anything of; false if it's no answer
  bool Answered(const std::string& body, const std::vector<std::string>& words, std::vector<Entry>& out) const {
    JsonIn j;
    if (!JsonIn::Read(body, j) || j.At(each).k != JsonIn::LIST) { return false; }
    std::map<std::string, std::vector<std::string>> asked;  //an article's title: what was asked for
    for (const std::string& w : words) {
      std::string x = w;
      for (const std::string& l : renamed) { for (const auto& [_, p] : j.At(l).in) { if (p.At("from").s == x) { x = p.At("to").s; break; } } }
      asked[x].push_back(w);
    }
    for (const auto& [_, p] : j.At(each).in) {
      const auto as = asked.find(p.At(title).s);
      if (as == asked.end()) { continue; }  //not one asked for
      Entry e;
      e.title = as->first;
      e.several = !several.empty() && p.At(several).k != JsonIn::NONE;
      e.source = name;
      const JsonIn& t = p.At(text);
      e.there = t.k == JsonIn::TEXT;
      if (!e.there && p.At(missing).k != JsonIn::YES) { continue; }  //neither there nor not: it hasn't said yet
      e.raw = langs.empty() ? t.s : Ours(t.s);
      e.version = p.At(version).s;
      //out.push_back(e);
      for (const std::string& w : as->second) { e.word = w; out.push_back(e); }
    }
    return true;
  }

  /******************** READING ***********************/
  //A line that's a heading: how deep, and its words; 0 if it isn't
  static int Heading(const std::string& l, std::string& w) {
    const std::string s = Trim(l);
    size_t n = 0;
    while (n < s.size() && s[n] == '=') { n++; }
    if (n < 2 || n > 6 || s.size() <= 2 * n || s.substr(s.size() - n) != std::string(n, '=') || s[s.size() - n - 1] == '=') { return 0; }
    w = Trim(s.substr(n, s.size() - 2 * n));
    return int(n);
  }
  std::string Ours(const std::string& raw) const {  //the parts in our languages
    std::string o, w;
    bool in = false;
    std::stringstream ss(raw);
    for (std::string l; std::getline(ss, l);) { if (Heading(l, w) == 2) { in = langs.contains(w); } if (in) { o += l + "\n"; } }
    return o;
  }
  //Comments, references and other things that are no part of the text, out
  static std::string Clean(const std::string& s) {
    std::string o;
    for (size_t i = 0; i < s.size();) {
      if (!s.compare(i, 4, "<!--")) { const size_t e = s.find("-->", i); if (e == std::string::npos) { break; } i = e + 3; continue; }
      if (s[i] == '<' && !s.compare(i, 4, "<ref") && i + 4 < s.size() && std::strchr(" >/", s[i + 4])) {
        const size_t g = s.find('>', i);
        if (g == std::string::npos) { break; }
        if (s[g - 1] == '/') { i = g + 1; continue; }
        const size_t e = s.find("</ref>", g);
        if (e == std::string::npos) { break; }
        i = e + 6;
        continue;
      }
      o += s[i++];
    }
    return o;
  }
  //Splits what's in a mark or a link at |, not at those in marks or links inside it
  static std::vector<std::string> Parts(const std::string& s) {
    std::vector<std::string> o(1);
    int deep = 0;
    for (size_t i = 0; i < s.size(); i++) {
      const bool two = i + 1 < s.size() && s[i] == s[i + 1];
      if (two && (s[i] == '{' || s[i] == '[')) { deep++; o.back().append(s, i, 2); i++; }
      else if (two && (s[i] == '}' || s[i] == ']')) { deep--; o.back().append(s, i, 2); i++; }
      else if (s[i] == '|' && deep <= 0) { o.emplace_back(); }
      else { o.back() += s[i]; }
    }
    return o;
  }
  static size_t End(const std::string& s, size_t i, const std::string& a, const std::string& z) {  //where what opens at i closes, npos if it doesn't
    int deep = 0;
    for (; i + 1 < s.size(); i++) { if (!s.compare(i, 2, a)) { deep++; i++; } else if (!s.compare(i, 2, z)) { if (!--deep) { return i; } i++; } }
    return std::string::npos;
  }
  static size_t Near(const std::string& t, char c, size_t i, size_t far) { for (size_t e = std::min(t.size(), i + far); i < e; i++) { if (t[i] == c) { return i; } } return std::string::npos; }
  //What a mark's parts are by number (1, 2, .. from the first) or name
  struct Given {
    std::vector<std::string> at;
    std::map<std::string, std::string> by;
    explicit Given(const std::vector<std::string>& ps) {
      for (size_t i = 1; i < ps.size(); i++) {
        const size_t e = ps[i].find('=');
        std::string k = e == std::string::npos ? "" : Trim(ps[i].substr(0, e));
        if (e == std::string::npos || k.empty() || k.find_first_of("[{<\"") != std::string::npos) { at.push_back(ps[i]); continue; }
        if (std::ranges::all_of(k, [](unsigned char c) { return std::isdigit(c); })) { const size_t n = k.size() < 3 ? std::stoi(k) : 0; if (n) { if (at.size() < n) { at.resize(n); } at[n - 1] = ps[i].substr(e + 1); } continue; }
        by[k] = ps[i].substr(e + 1);
      }
    }
    std::string At(const std::string& w) const { if (std::isdigit((unsigned char)w[0])) { const size_t n = std::stoi(w); return n <= at.size() ? Trim(at[n - 1]) : ""; } const auto i = by.find(w); return i == by.end() ? "" : Trim(i->second); }
    std::vector<std::string> From(const std::string& w) const { std::vector<std::string> o; for (size_t i = std::stoi(w); i <= at.size(); i++) { if (const std::string s = Trim(at[i - 1]); !s.empty()) { o.push_back(s); } } return o; }  //2..
  };
  //Text with its marks read: what's left is words. m, s: where what they say goes
  std::string Plain(const std::string& t, Meant* m, std::vector<Sounded>* s, int deep = 0) {
    work += t.size();
    if (deep > DEEP || work > WORK) { if (m) { m->whole = false; } return ""; }
    std::string o;
    const auto lost = [&]() { if (m) { m->whole = false; } };
    for (size_t i = 0; i < t.size();) {
      if (!t.compare(i, 2, "{{")) {
        const size_t e = End(t, i, "{{", "}}");
        if (e == std::string::npos) { lost(); break; }
        const size_t labels = m ? m->labels.size() : 0;
        const bool begun = std::ranges::any_of(o, [](unsigned char c) { return std::isalpha(c); });
        o += Said(Parts(t.substr(i + 2, e - i - 2)), m, s, deep);
        if (m && begun && !deep) { m->labels.resize(std::min(labels, m->labels.size())); }  //of the order Testudines, or (dated) of a family: said of a part, not of the meaning
        i = e + 2;
      }
      else if (!t.compare(i, 2, "[[")) {
        const size_t e = End(t, i, "[[", "]]");
        if (e == std::string::npos) { lost(); break; }
        const std::vector<std::string> p = Parts(t.substr(i + 2, e - i - 2));
        std::string to = Trim(p[0]);
        i = e + 2;
        if (const size_t c = to.find(':'); c != std::string::npos && c > 0) { const std::string k = to.substr(0, c); if (k == "File" || k == "Image" || k == "Category") { continue; } }
        o += Plain(p.back(), m, s, deep + 1);
        if (const size_t h = to.find('#'); h != std::string::npos) { to = to.substr(0, h); }
        if (m && m->links.size() < LINKS && Askable(to) && !IsIn(to, m->links)) { m->links.push_back(to); }
      }
      else if (!t.compare(i, 2, "''")) { while (i < t.size() && t[i] == '\'') { i++; } }
      else if (t[i] == '<') {  //a tag: what's round it stays
        const size_t e = Near(t, '>', i, 500);
        if (e == std::string::npos || i + 1 >= t.size() || !(std::isalpha((unsigned char)t[i + 1]) || t[i + 1] == '/')) { o += t[i++]; continue; }
        i = e + 1;
      }
      else if (t[i] == '&') {
        static const std::map<std::string, std::string> known = {{"&nbsp;", " "}, {"&amp;", "&"}, {"&lt;", "<"}, {"&gt;", ">"}, {"&quot;", "\""}, {"&ndash;", "–"}, {"&mdash;", "—"}, {"&#39;", "'"}, {"&thinsp;", " "}};
        const size_t e = Near(t, ';', i, 10);
        const auto k = e == std::string::npos ? known.end() : known.find(t.substr(i, e - i + 1));
        if (k == known.end()) { o += t[i++]; } else { o += k->second; i = e + 1; }
      }
      else { o += t[i++]; }
    }
    return o;
  }
  std::string Said(const std::vector<std::string>& ps, Meant* m, std::vector<Sounded>* s, int deep) {
    const std::string n = Trim(ps[0]);
    const auto it = marks.find(n);
    if (it == marks.end()) { if (unread.size() < 10000) { unread[n.substr(0, 60)]++; } if (m) { m->whole = false; } return ""; }
    const Mark1& k = it->second;
    const Given g(ps);
    auto one = [&](const std::string& x) { return Trim(Plain(x, m, nullptr, deep + 1)); };
    if (k.doing == "name") {
      std::string x;
      for (const std::string& w : k.with) { if (x.empty()) { x = g.At(w); } }
      if (m && !x.empty()) { m->names.push_back(x); }
      return x;
    }
    if (k.doing == "full") { isFull = true; return ""; }
    if (k.doing == "aside") { const std::string x = one(g.At(k.with[0])); return x.empty() ? "" : "(" + x + ")"; }
    if (k.doing == "say") { for (const std::string& w : k.with) { if (const std::string x = g.At(w); !x.empty()) { return Plain(x, m, nullptr, deep + 1); } } if (m) { m->whole = false; } }
    else if (k.doing == "example" && m) { if (const std::string x = Spaced(one(g.At(k.with[0]))); !x.empty()) { m->examples.push_back(x); } }
    else if (k.doing == "against" && m) {  //Thesaurus:big is a page, not a word
      for (const std::string& x : g.From(k.with[0])) { if (const std::string w = one(x.substr(0, x.find('<'))); Askable(w) && m->against.size() < EXAMPLES) { m->against.push_back(w); } }
    }
    else if (k.doing == "when" && m) { std::vector<std::string> ps; for (const std::string& x : g.From(k.with[0])) { ps.push_back(one(x)); } m->last = std::max(m->last, Till(ps)); return ""; }
    else if (k.doing == "alike" && m) {
      for (const std::string& x : g.From(k.with[0])) { if (const std::string w = one(x.substr(0, x.find('<'))); Askable(w) && m->alike.size() < EXAMPLES) { m->alike.push_back(w); } }
    }
    else if (k.doing == "which" && m) { for (const std::string& x : g.From(k.with[0])) { m->part += (m->part.empty() ? "" : " ") + x; } }
    else if (k.doing == "over" && m) {
      for (const std::string& x : g.From(k.with[0])) { if (const std::string w = one(x.substr(0, x.find_first_of("<#"))); Askable(w) && m->over.size() < EXAMPLES) { m->over.push_back(w); } }
    }
    else if (k.doing == "label" && m) {
      for (const std::string& x : g.From(k.with[0])) { if (const std::string l = one(x); !l.empty() && l != "_" && l != "and" && l != "or" && l != ";" && l != ",") { m->labels.push_back(l); } }
    }
    else if ((k.doing == "form" || k.doing == "same") && m) {
      std::string w = one(g.At(k.with[0]));
      if (const size_t h = w.find('#'); h != std::string::npos) { w = w.substr(0, h); }
      m->of = Askable(w) ? w : "";
      if (m->of.empty()) { m->whole = false; }
      if (k.doing == "same") { return ""; }
      if (k.with.size() > 1 && k.with[1] != "tags") { m->forms.assign(k.with.begin() + 1, k.with.end()); return ""; }
      std::string t;  //2..: past part, or several with ; between
      std::vector<std::string> ts = g.From(k.with.back());
      ts.push_back(";");
      for (const std::string& x : ts) {
        if (x != ";") { t += Sep(t) + x; continue; }
        /*const auto f = tags.find(t);
        if (f == tags.end()) { if (!t.empty()) { unread["tag " + t.substr(0, 50)]++; m->whole = false; } }
        else { for (const std::string& y : Words(f->second)) { if (std::ranges::find(m->forms, y) == m->forms.end()) { m->forms.push_back(y); } } }*/
        for (const std::string& u : t.empty() ? std::vector<std::string>{} : Each(t)) {
          const std::string f = TagOf(Trim(g.At("1")), u);
          if (f.empty()) { unread["tag " + u.substr(0, 50)]++; m->whole = false; }
          else if (f != "-") { for (const std::string& y : Words(f)) { AddNew(m->forms, y); } }
        }
        t.clear();
      }
      if (m->forms.empty()) { m->whole = false; }
    }
    else if (k.doing == "by" && s) { for (const std::string& w : g.From(k.with[0])) { by.push_back(w); } }
    else if (k.doing == "sound" && s) {
      Sounded x;
      x.who = by;
      for (size_t i = 1; i < k.with.size(); i++) { std::stringstream ss(g.At(k.with[i])); for (std::string w; std::getline(ss, w, ',');) { std::erase_if(w, [](char c) { return c == '<' || c == '>'; }); if (!(w = Trim(w)).empty()) { x.who.push_back(w); } } }
      for (const std::string& i : g.From(k.with[0])) {
        std::string p = i.substr(0, i.find('<'));
        const bool fine = p.size() > 2 && p.size() < 200 && ((p[0] == '/' && p.back() == '/') || (p[0] == '[' && p.back() == ']')) && std::ranges::none_of(p, [](unsigned char c) { return c < 32 || c == '{' || c == '|'; });
        if (fine) { x.ipa = p; s->push_back(x); }  //[...]: closely; /.../: only what tells words apart
      }
    }
    return "";
  }
  //1//3 s pres ind//sub, 13 s ...: each of the forms it is
  static std::vector<std::string> Each(const std::string& t) {
    std::vector<std::string> out{""};
    for (const std::string& w : Words(t)) {
      std::vector<std::string> ways, next;
      if (w.size() > 1 && std::ranges::all_of(w, [](unsigned char c) { return std::isdigit(c); })) { for (char c : w) { ways.push_back(std::string(1, c)); } }
      else { for (size_t a = 0, b; a != std::string::npos; a = b == std::string::npos ? b : b + 2) { b = w.find("//", a); ways.push_back(w.substr(a, b == std::string::npos ? b : b - a)); } }
      if (out.size() * ways.size() > 64) { return {t}; }
      for (const std::string& o : out) { for (const std::string& x : ways) { next.push_back(o + Sep(o) + x); } }
      out = next;
    }
    return out;
  }
  //What a form's tags come to in a language: its own line (fr p past ptcp), else who does it and the rest apart (fr 3 s *: /3; fr * pres ind: PRESENT),
  //else any language's. "": no line says
  std::string TagOf(const std::string& lang, const std::string& t) const {
    const auto at = [&](const std::string& k) { const auto i = tags.find(k); return i == tags.end() ? "" : i->second; };
    if (const std::string f = at(lang + " " + t); !f.empty()) { return f; }
    if (const size_t a = t.find(' '), b = a == std::string::npos ? a : t.find(' ', a + 1); b != std::string::npos) {
      const std::string who = at(lang + " " + t.substr(0, b) + " *"), what = at(lang + " * " + t.substr(b + 1));
      if (!who.empty() && !what.empty()) { return what == "-" ? what : what + who; }
    }
    return at(t);
  }
  //A mark on a line of its own: a word's heading ({{fr-noun|f}}: its gender, its plural), what its words in other languages are for
  void Alone(const std::string& l, Meant& head, std::string& sense, std::string& more) {
    const size_t a = l.find("{{"), e = a == std::string::npos ? a : End(l, a, "{{", "}}");
    if (e == std::string::npos || Trim(l.substr(0, a)).size()) { return; }
    const std::vector<std::string> ps = Parts(l.substr(a + 2, e - a - 2));
    const auto it = marks.find(Trim(ps[0]));
    if (it == marks.end()) { return; }
    const Given g(ps);
    const std::vector<std::string>& w = it->second.with;
    if (it->second.doing == "sense") { sense = w.empty() ? "-" : Spaced(Plain(g.At(w[0]), nullptr, nullptr, 1)); }
    else if (it->second.doing == "mass" && w.size() > 1) {  //{{en-noun|-}}: every meaning of it is a stuff, labelled so
      if (Trim(g.At(w[0])) == w[1] && Trim(g.At("2")).empty()) { for (const auto& [l1, is] : labels) { if (is == "mass") { head.labels = {l1}; break; } } }
    }
    else if (it->second.doing == "more" && !w.empty()) { more = w[0]; }
    else if (it->second.doing == "head" && !w.empty()) {
      if (const auto i = genders.find(g.At(w[0])); i != genders.end()) { head.gender = i->second; }
      if (w.size() > 1) { if (const std::string p = Trim(g.At(w[1]).substr(0, g.At(w[1]).find(','))); p.size() > 1 && Askable(p)) { head.plural = p; } }
    }
  }
  //* French: {{t+|fr|loup|m}}, {{t|fr|...}}: words of our languages for sense
  void Renders(const std::string& l, const std::string& part, const std::string& sense, std::vector<Rendered>& out) {
    for (size_t i = l.find("{{"); i != std::string::npos && out.size() < LINKS;) {
      const size_t e = End(l, i, "{{", "}}");
      if (e == std::string::npos) { return; }
      const std::vector<std::string> ps = Parts(l.substr(i + 2, e - i - 2));
      i = l.find("{{", e);
      const auto it = marks.find(Trim(ps[0]));
      if (it == marks.end() || it->second.doing != "render" || it->second.with.size() < 3) { continue; }
      const Given g(ps);
      const std::vector<std::string>& w = it->second.with;
      Rendered r{g.At(w[0]), Spaced(Plain(g.At(w[1]), nullptr, nullptr, 1)), part, "", sense};
      if (const auto k = genders.find(g.At(w[2])); k != genders.end()) { r.gender = k->second; }
      if (std::ranges::any_of(langs, [&](const auto& x) { return x.second == r.lang; }) && Askable(r.word)) { out.push_back(r); }
    }
  }
  static std::string Spaced(const std::string& s) {  //one space between words, none before a comma
    std::string o;
    for (char c : s) { if (std::strchr(" \t\r\n", c) && c) { if (!o.empty() && o.back() != ' ') { o += ' '; } continue; } if (std::strchr(",.;:)", c) && !o.empty() && o.back() == ' ') { o.pop_back(); } o += c; }
    return Trim(o);
  }
  //What a meaning's labels come to: "types action.trans", "old", ..., "" for what it's about
  std::string LabelOf(const std::string& l) const {
    auto i = labels.find(l);
    if (const size_t s = l.find(' '); i == labels.end() && s != std::string::npos) { i = labels.find(l.substr(0, s) + " *"); }  //often with "up"
    return i == labels.end() ? "" : i->second;
  }
  std::string LabelOf(const std::string& l, const std::string& lang) const { const std::string x = LabelOf(lang + " " + l); return x.empty() ? LabelOf(l) : x; }
  //Has m a label that comes to what: "old", "mass"?
  bool Labelled(const Meant& m, const char* what) const { return std::ranges::any_of(m.labels, [&](const std::string& l) { return LabelOf(l) == what; }); }
  bool Slang(const Meant& m) const { return Labelled(m, "casual") || Labelled(m, "rude"); }
  //...but only as everyone talks (informal: a kid, a child), no slang
  bool Everyday(const Meant& m) const { return Slang(m) && std::ranges::all_of(m.labels, [&](const std::string& l) { const std::string x = LabelOf(l); return (x != "casual" && x != "rude") || everyday.contains(l); }); }
  //What an entry says: its meanings and sounds
  /* A line of the opposites of a class's meanings, given after all of them: (accessible) closed, shut: the meaning that says most of which it's
     of; none does, the first line is of the first */
  void Opposites(const std::string& l, const std::string& lang, const std::string& part, int origin, std::vector<Meant>& ms, bool first) {
    Meant of;
    const std::string text = Spaced(Plain(l.substr(1), &of, nullptr));
    Meant* best = nullptr;
    int most = 0;
    const std::vector<std::string> which = Words(of.part);
    for (Meant& m : ms) {
      if (m.lang != lang || m.part != part || (origin && m.origin != origin) || !m.forms.empty()) { continue; }
      const std::vector<std::string> ws = Words(m.text);
      const int n = (int)std::ranges::count_if(which, [&](const std::string& w) { return w.size() > 3 && IsIn(w, ws); });
      if (n > most || (!best && first)) { most = n; best = &m; }
    }
    if (!best) { return; }
    std::string t = text;
    for (char& c : t) { if (c == ';') { c = ','; } }
    for (const std::string& x : SplitTrim(t, ',')) { if (Askable(x) && x.find(' ') == std::string::npos && !IsIn(x, best->against) && best->against.size() < EXAMPLES) { best->against.push_back(x); } }
  }
  //{{col2|en|bat an eye|bat boy}}: the words a verb's said before, of all its meanings of that origin
  static constexpr size_t WITH = 12;
  void Phrases(const std::string& l, const std::string& lang, const std::string& part, int origin, Entry& e) {
    const size_t z = End(l, 0, "{{", "}}");
    if (z == std::string::npos) { return; }
    const std::vector<std::string> ps = Parts(l.substr(2, z - 2));
    const auto i = marks.find(Trim(ps[0]));
    if (i == marks.end() || i->second.doing != "phrases") { return; }
    for (const std::string& p : Given(ps).From(i->second.with[0])) {
      const std::vector<std::string> ws = Words(Trim(p));
      if (ws.size() < 2 || ws.size() > 5 || ws[0] != e.word) { continue; }
      for (Meant& m : e.means) {
        if (m.lang != lang || m.part != part || m.origin != origin) { continue; }
        for (size_t k = 1; k < ws.size(); k++) { if (Askable(ws[k]) && m.with.size() < WITH && !IsIn(ws[k], m.with)) { m.with.push_back(ws[k]); } }
      }
    }
  }
  //A line of a thing's derived terms, however it's marked: those of two words, one of them it
  static constexpr size_t TERMS = 120;
  static void Terms(const std::string& l, int origin, Entry& e) {
    std::string t;
    const auto end = [&]() {
      const std::vector<std::string> ws = Words(Trim(t));
      t.clear();
      if (ws.size() != 2 || ws[0] == ws[1] || (ws[0] != e.word && ws[1] != e.word) || !Askable(ws[0]) || !Askable(ws[1]) || e.terms.size() >= TERMS) { return; }
      const std::string x = ws[0] + " " + ws[1];
      if (std::ranges::none_of(e.terms, [&](const SaidWith& o) { return o.text == x; })) { e.terms.push_back({x, origin}); }
    };
    for (char c : l) { if (std::strchr("|{}[]*,;:<>=()/", c)) { end(); } else { t += c; } }
    end();
  }
  void Read(Entry& e) {
    e.means.clear();
    e.terms.clear();
    e.sounds.clear();
    e.renders.clear();
    e.more.clear();
    e.topics.clear();
    work = 0;
    if (langs.empty()) { return; }  //an article: Article.h
    std::string lang, part, w, kind, sense, more;
    Meant head;  //what the heading of its class says of the meanings under it
    bool opposed = false;  //the opposites of its first meaning are had
    bool shown = false;  //the last meaning is one it keeps: what's under it is its
    std::set<std::pair<std::string, int>> full;  //the words (language, origin) nothing's shortened before
    int deepest = 0;            //how deep the class's heading is
    int origin = 0, under = 0;  //under: how deep the heading of the origin is that what follows belongs to
    std::stringstream ss(Clean(e.raw));
    for (std::string l; std::getline(ss, l);) {
      if (const int d = Heading(l, w)) {
        if (d == 2) { const auto i = langs.find(w); lang = i == langs.end() ? "" : i->second; origin = under = 0; kind.clear(); continue; }
        std::string base = w, num;
        while (!base.empty() && std::isdigit((unsigned char)base.back())) { num.insert(0, 1, base.back()); base.pop_back(); }
        const auto i = sections.find(Trim(base));
        const std::vector<std::string> v = Words(i == sections.end() ? "" : i->second);
        kind = v.empty() ? "" : v[0];
        //part = v.size() > 1 ? v[1] : "";
        if (kind == "word") { part = v.size() > 1 ? v[1] : ""; head = Meant(); deepest = d; }
        else if (d <= deepest) { part.clear(); }  //its words in other languages are of the class they're under
        sense.clear();
        opposed = false;
        if (kind == "origin") { origin = num.empty() || num.size() > 3 ? 0 : std::stoi(num); under = d; }
        else if (d <= under && origin) { origin = 0; }  //said of all of them
        continue;
      }
      if (lang.empty()) { continue; }
      if (lang == "en" && l.starts_with("{{")) {  //what its meanings are of
        const size_t z = End(l, 0, "{{", "}}");
        const std::vector<std::string> ps = z == std::string::npos ? std::vector<std::string>{""} : Parts(l.substr(2, z - 2));
        if (const auto i = marks.find(Trim(ps[0])); i != marks.end() && i->second.doing == "topic") { for (const std::string& x : Given(ps).From(i->second.with[0])) { if (Askable(x) && e.topics.size() < LINKS) { e.topics.push_back(x); } } continue; }
      }
      if ((kind == "word" || kind == "render") && l.starts_with("{{")) { Alone(l, head, sense, more); if (!more.empty()) { e.more = e.word + "/" + more; more.clear(); } }
      if (kind == "against" && !l.empty() && l[0] == '*' && !part.empty()) { Opposites(l, lang, part, origin, e.means, !opposed); opposed = true; }
      if (kind == "phrases" && part == "verb" && !l.empty() && l.find("{{") != std::string::npos) { Phrases(l.substr(l.find("{{")), lang, part, origin, e); }
      if (kind == "phrases" && part == "noun" && lang == "en") { Terms(l, origin, e); }
      if (kind == "render" && !l.empty() && l[0] == '*' && sense != "-") { Renders(l, part, sense, e.renders); }
      if (kind == "sound" && !l.empty() && std::strchr("*:", l[0])) {
        std::vector<Sounded> s;
        by.clear();
        isFull = false;
        Plain(l, nullptr, &s);
        if (isFull) { full.insert({lang, origin}); }
        for (Sounded& x : s) { x.lang = lang; x.origin = origin; e.sounds.push_back(x); }
      }
      if (kind == "word" && l.starts_with("#") && l.find_first_not_of('#') != std::string::npos && !std::strchr("*:", l[l.find_first_not_of('#')])) {  //#* #: are examples and quotes
        Meant m;
        shown = false;
        m.lang = lang;
        m.part = part;
        m.origin = origin;
        m.gender = head.gender;
        m.labels = head.labels;
        m.full = full.contains({lang, 0}) || full.contains({lang, origin});
        m.plural = head.plural;
        m.deep = (int)l.find_first_not_of('#');
        m.text = Spaced(Plain(l.substr(l.find_first_not_of('#')), &m, nullptr));
        for (const std::string& n : m.names) {  //Canis lupus; the largest wild ...: a name of its own says nothing here
          const size_t at = m.text.find(n), sp = n.find(' ');
          if (at == std::string::npos) { continue; }
          const size_t z = m.text.find_first_not_of(' ', at + n.size());
          if ((sp != std::string::npos && sp + 1 < n.size() && std::islower((unsigned char)n[sp + 1])) || (!at && (z == std::string::npos || m.text[z] == ';'))) { m.text = Spaced(m.text.erase(at, n.size())); }
        }
        if (m.text.find_first_not_of(" .,;:()") == std::string::npos) { m.text.clear(); }
        if (m.text.empty() && m.of.empty()) { continue; }
        if (m.deep > 1) {  //a sort of what no one says any more: neither is it
          const auto up = std::ranges::find_if(e.means.rbegin(), e.means.rend(), [&](const Meant& x) { return x.deep < m.deep; });
          if (up != e.means.rend()) { for (const std::string& l : up->labels) { if (!alone.contains(l) && !IsIn(l, m.labels)) { m.labels.push_back(l); } } }
        }
        e.means.push_back(m);
        shown = true;
      }
      else if (kind == "word" && l.starts_with("#") && shown && !e.means.empty() && l.find_first_not_of('#') != std::string::npos && l[l.find_first_not_of('#')] == '*') { e.means.back().last = std::max(e.means.back().last, Quoted(l)); }
      else if (kind == "word" && l.starts_with("#") && shown && !e.means.empty() && l.find_first_not_of('#') != std::string::npos && l[l.find_first_not_of('#')] == ':' && e.means.back().examples.size() < EXAMPLES) {  //#: an example of the meaning before it
        Meant m;
        Plain(l.substr(l.find_first_not_of('#') + 1), &m, nullptr);
        for (const std::string& x : m.examples) { e.means.back().examples.push_back(x); }
        for (const std::string& x : m.against) { e.means.back().against.push_back(x); }
        for (const std::string& x : m.alike) { e.means.back().alike.push_back(x); }
        for (const std::string& x : m.over) { e.means.back().over.push_back(x); }
      }
    }
  }
};
