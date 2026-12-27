#pragma once
#include <algorithm>
#include <cstring>
#include <fstream>
#include <iostream>
#include <map>
#include <set>
#include <sstream>
#include <string>
#include <vector>

/* WORDNET: Princeton WordNet 3.1 (Data/wordnet), read in place: a dictionary to look words up in, the way a reader
   would. Words it learns from here go into the tree (TAI.h LookUp); the rest stays on disk.
     index.<pos>   one line per lemma, sorted: lemma pos synset_cnt p_cnt [ptr...] sense_cnt tagsense_cnt offset...
                   (offsets most used sense first)
     data.<pos>    one line per synset, at its byte offset: offset lex_filenum pos w_cnt(hex) word lex_id ... p_cnt
                   [symbol offset pos src/tgt]... [f_cnt + f_num w_num ...] | gloss
                   @ hypernym (IS-A), @i instance of; verb frames: 1, 2 something / somebody ----s (intransitive),
                   8-11 somebody ----s something / somebody (transitive)
     <pos>.exc     irregular forms: form lemma (built build, mice mouse)
   pos: n noun, v verb, a adjective (s: satellite adjective, filed with a), r adverb */
struct Synset {
  long off = 0;
  char pos = 'n';
  std::vector<std::string> words;  //lemmas, multiword ones with _ (Sus_scrofa)
  std::vector<long> hypers;        //IS-A: @ and @i
  std::vector<int> frames;         //verbs: sentence frames
  std::string gloss;               //the definition and examples: domestic swine
  int lex = 0;                     //its lexicographer file: 18 noun.person
  bool proper = false;             //a lemma is capitalized: a name's sense (John the apostle, Mary)
  struct Ptr { std::string sym; long off = 0; char pos = 'n'; };
  std::vector<Ptr> ptrs;           //all its links: > causes (kill > die), * entails (snore * sleep), = attribute
  bool Frame(int lo, int hi) const { return std::ranges::any_of(frames, [&](int f) { return f >= lo && f <= hi; }); }
};

struct WordNet {
  std::string dir;
  std::map<char, std::string> index;                         //pos => index file, loaded when first asked
  std::map<char, std::map<std::string, std::string>> exc;    //pos => form => lemma
  std::map<char, std::map<std::string, std::vector<std::string>>> forms;  //pos => lemma => its irregular forms
  bool ok = false;

  static std::string File(char pos) { return pos == 'n' ? "noun" : pos == 'v' ? "verb" : pos == 'a' ? "adj" : "adv"; }

  //Only the irregular forms are read now (they're small); indexes and data are read when a word is looked up
  bool Load(const std::string& d) {
    dir = d;
    ok = std::ifstream(dir + "/index.noun").good();
    if (!ok) { return false; }
    for (char p : {'n', 'v', 'a', 'r'}) {
      std::ifstream in(dir + "/" + File(p) + ".exc");
      std::string form, lemma;
      while (in >> form >> lemma) {
        exc[p].try_emplace(form, lemma);
        forms[p][lemma].push_back(form);
        std::string rest;
        std::getline(in, rest);  //more lemmas: the first will do
      }
    }
    Fixes(dir.substr(0, dir.rfind('/') + 1) + "wordnet.fix");
    return true;
  }

  /******************** FIXES ***********************/
  /* Corrections to WordNet, kept apart from it in Data/wordnet.fix (WordNet itself stays as published), one a line:
       first beef n 2               use sense 2 first (beef: the meat, not the cattle); senses as WordNet numbers them
       gloss beef n 2 text          sense 2's definition is text
       link hungry a ! full         add a link from word's first sense (! opposes, > causes, * entails)
       unlink hungry a ! thirsty    take one out
       form eyes n eye              a form of that word, not one of its own (the opinion in her eyes)
       result die v dead            doing it leaves one in that state (die => dead: WordNet doesn't link them)
     //comments. Tai::Correct adds a line */
  struct Fix {
    std::map<std::string, std::vector<int>> first;      //"beef n" => senses to put first (1-based)
    std::map<long, std::string> glosses;                 //offset => definition (gloss beef n 2 ...)
    std::map<std::string, std::vector<std::string>> add, drop;  //"hungry a!" => words
    std::map<std::string, std::vector<std::string>> results;    //verb => adjectives: die => dead
    std::map<std::string, std::string> of;               //"eyes n" => eye
  } fix;
  std::string fixfile;
  bool Fixes(const std::string& path) {
    fixfile = path;
    std::ifstream in(path);
    for (std::string line; std::getline(in, line);) { FixLine(line); }
    return true;
  }
  //One correction (the file's format); false if it doesn't read
  bool FixLine(const std::string& line) {
    std::stringstream ss(line);
    std::string op, w, pos, a, b;
    if (!(ss >> op) || op.starts_with("//")) { return true; }
    if (!(ss >> w >> pos >> a) || pos.size() != 1) { std::cerr << "wordnet.fix: can't read " << line << "\n"; return false; }
    if (op == "first") { fix.first[w + " " + pos].push_back(std::atoi(a.c_str())); }
    else if (op == "gloss") {
      std::getline(ss >> std::ws, b);
      std::vector<long> offs = Offsets(w, pos[0], nullptr, true);
      int n = std::atoi(a.c_str());
      if (n < 1 || n > offs.size()) { std::cerr << "wordnet.fix: no sense " << a << " of " << w << "\n"; return false; }
      fix.glosses[offs[n - 1]] = b;
    }
    else if ((op == "link" || op == "unlink") && (ss >> b)) { (op == "link" ? fix.add : fix.drop)[w + " " + pos + a].push_back(b); }
    else if (op == "form") { fix.of[w + " " + pos] = a; }
    else if (op == "result") { fix.results[w].push_back(a); }
    else { std::cerr << "wordnet.fix: can't read " << line << "\n"; return false; }
    links.clear();
    return true;
  }
  //Add a correction and keep it in the file
  bool Correct(const std::string& line) {
    if (!FixLine(line)) { return false; }
    std::ofstream out(fixfile, std::ios::app);
    out << line << "\n";
    return true;
  }
  //The states doing verb leaves one in (fixes: die => dead)
  std::vector<std::string> Results(const std::string& verb) const {
    auto it = fix.results.find(verb);
    return it == fix.results.end() ? std::vector<std::string>{} : it->second;
  }
  //offs (WordNet's order) with the senses fixes put first
  std::vector<long> Reorder(const std::string& lemma, char pos, std::vector<long> offs) const {
    auto it = fix.first.find(lemma + " " + pos);
    if (it == fix.first.end()) { return offs; }
    std::vector<long> out;
    for (int n : it->second) { if (n >= 1 && n <= offs.size()) { out.push_back(offs[n - 1]); } }
    for (long o : offs) { if (std::ranges::find(out, o) == out.end()) { out.push_back(o); } }
    return out;
  }

  //An irregular form's lemma for pos (built => build), "" if none
  std::string Irregular(const std::string& form, char pos) const {
    auto p = exc.find(pos);
    if (p == exc.end()) { return ""; }
    auto it = p->second.find(form);
    return it == p->second.end() ? "" : it->second;
  }

  /* A verb's irregular past (part false) or participle (part true), "" if none listed. The list doesn't say which a
     form is: a participle is the one in -n when there's one (blew, blown), else both are the same (built) */
  std::string VerbForm(const std::string& lemma, bool part) const {
    auto p = forms.find('v');
    if (p == forms.end()) { return ""; }
    auto it = p->second.find(lemma);
    if (it == p->second.end()) { return ""; }
    std::string n, other;
    for (const std::string& f : it->second) {
      if (f.ends_with("ing") || f.ends_with("s")) { continue; }  //dying, has: not past forms
      if (f.ends_with("n") && n.empty()) { n = f; } else if (other.empty()) { other = f; }
    }
    if (part) { return !n.empty() ? n : other; }
    return !other.empty() ? other : n;
  }

  /* A noun's irregular plural (wolf => wolves), "" if none listed. Only the classes with a pattern (f => ves,
     Latin and Greek endings: cactus => cacti, datum => data, axis => axes, criterion => criteria, index => indices):
     the list also has archaic ones beside a regular plural (brother => brethren), and the common vowel changes
     (men, feet, children) are in Data/irregular.txt */
  std::string NounPlural(const std::string& lemma) const {
    auto p = forms.find('n');
    if (p == forms.end()) { return ""; }
    auto it = p->second.find(lemma);
    if (it == p->second.end()) { return ""; }
    auto stem = [&](int k) { return lemma.substr(0, lemma.size() - std::min<int>(k, lemma.size())); };
    for (const std::string& f : it->second) {
      if ((lemma.ends_with("f") && f == stem(1) + "ves") || (lemma.ends_with("fe") && f == stem(2) + "ves") ||
          (lemma.ends_with("us") && f == stem(2) + "i") || (lemma.ends_with("um") && f == stem(2) + "a") ||
          (lemma.ends_with("is") && f == stem(2) + "es") || (lemma.ends_with("on") && f == stem(2) + "a") ||
          ((lemma.ends_with("ex") || lemma.ends_with("ix")) && f == stem(2) + "ices")) { return f; }
    }
    return "";
  }

  /******************** LOOKING UP ***********************/
  /* The synset offsets for lemma (spaces as _), most used sense first (fixes may put another first; raw: WordNet's
     order, as cntlist numbers them). Binary search over the sorted index */
  std::vector<long> Offsets(std::string lemma, char pos, int* tagged = nullptr, bool raw = false) {
    if (!ok) { return {}; }
    std::ranges::replace(lemma, ' ', '_');
    std::string& ix = index[pos];
    if (ix.empty()) {
      std::ifstream in(dir + "/index." + File(pos), std::ios::binary);
      std::stringstream ss;
      ss << in.rdbuf();
      ix = ss.str();
    }
    size_t lo = 0, hi = ix.size();
    while (lo < hi) {  //lines starting in [lo, hi): find the line for lemma
      size_t mid = (lo + hi) / 2;
      size_t a = ix.rfind('\n', mid);
      a = a == std::string::npos ? 0 : a + 1;
      if (a < lo) { a = lo; }
      size_t e = ix.find('\n', a);
      if (e == std::string::npos) { e = ix.size(); }
      std::string line = ix.substr(a, e - a);
      if (line.starts_with("  ")) { lo = e + 1; continue; }  //the license at the top
      std::string w = line.substr(0, line.find(' '));
      if (w == lemma) { return raw ? LineOffsets(line, tagged) : Reorder(lemma, pos, LineOffsets(line, tagged)); }
      if (w < lemma) { lo = e + 1; } else { hi = a; }
    }
    return {};
  }
  //tagged: how many times its senses were seen in the tagged corpus (how common the word is as this pos)
  static std::vector<long> LineOffsets(const std::string& line, int* tagged = nullptr) {
    std::stringstream ss(line);
    std::string lemma, pos;
    int nsyn, nptr;
    ss >> lemma >> pos >> nsyn >> nptr;
    std::string skip;
    for (int i = 0; i < nptr; i++) { ss >> skip; }
    int nsense, ntag;
    ss >> nsense >> ntag;
    if (tagged) { *tagged = ntag; }
    std::vector<long> out;
    for (int i = 0; i < nsyn; i++) {
      long o;
      if (ss >> o) { out.push_back(o); }
    }
    return out;
  }

  //The synset at offset in data.<pos>
  Synset Read(long off, char pos) const {
    Synset s;
    s.off = off;
    s.pos = pos;
    std::ifstream in(dir + "/data." + File(pos), std::ios::binary);
    in.seekg(off);
    std::string line;
    if (!std::getline(in, line)) { return s; }
    size_t bar = line.find(" | ");
    if (bar != std::string::npos) { s.gloss = line.substr(bar + 3); }
    while (!s.gloss.empty() && (s.gloss.back() == ' ' || s.gloss.back() == '\r')) { s.gloss.pop_back(); }
    if (auto g = fix.glosses.find(off); g != fix.glosses.end()) { s.gloss = g->second; }  //corrected
    std::stringstream ss(line.substr(0, bar));
    std::string o, lexfile, p, cnt;
    ss >> o >> lexfile >> p >> cnt;
    s.lex = std::atoi(lexfile.c_str());
    int nw = std::stoi(cnt, nullptr, 16);
    for (int i = 0; i < nw; i++) {
      std::string w, id;
      ss >> w >> id;
      if (size_t q = w.find('('); q != std::string::npos) { w = w.substr(0, q); }  //adjective markers: big(a)
      if (!w.empty() && std::isupper((unsigned char)w[0])) { s.proper = true; }
      std::ranges::transform(w, w.begin(), [](unsigned char c) { return std::tolower(c); });
      s.words.push_back(w);
    }
    int np;
    ss >> np;
    for (int i = 0; i < np; i++) {
      std::string sym, ppos, st;
      long t;
      ss >> sym >> t >> ppos >> st;
      if (sym == "@" || sym == "@i") { s.hypers.push_back(t); }
      s.ptrs.push_back({sym, t, ppos.empty() ? 'n' : ppos[0] == 's' ? 'a' : ppos[0]});
    }
    if (pos == 'v') {
      int nf;
      if (ss >> nf) {
        for (int i = 0; i < nf; i++) {
          std::string plus, wn;
          int f;
          ss >> plus >> f >> wn;
          s.frames.push_back(f);
        }
      }
    }
    return s;
  }

  static constexpr int PLURAL_MORE = 20;  //so many times as often as a word's own meaning: it's rather the plural
  /* The base forms word could be of pos, by the irregular list, then WordNet's detachment rules (dogs => dog, built:
     listed, buses => bus), only those it has */
  std::vector<std::string> Bases(const std::string& word, char pos) {
    std::vector<std::string> cands;
    if (const auto it = fix.of.find(word + " " + pos); it != fix.of.end()) { return {it->second}; }  //eyes: more than one eye
    if (std::string l = Irregular(word, pos); !l.empty()) { cands.push_back(l); }
    cands.push_back(word);
    static const std::map<char, std::vector<std::pair<std::string, std::string>>> rules = {
      {'n', {{"s", ""}, {"ses", "s"}, {"xes", "x"}, {"zes", "z"}, {"ches", "ch"}, {"shes", "sh"}, {"men", "man"}, {"ies", "y"}}},
      {'v', {{"s", ""}, {"ies", "y"}, {"es", "e"}, {"es", ""}, {"ed", "e"}, {"ed", ""}, {"ing", "e"}, {"ing", ""}}},
      {'a', {{"er", ""}, {"est", ""}, {"er", "e"}, {"est", "e"}}},
      {'r', {}}};
    for (auto& [suf, rep] : rules.at(pos)) {
      if (word.size() > suf.size() + 1 && word.ends_with(suf)) { cands.push_back(word.substr(0, word.size() - suf.size()) + rep); }
    }
    std::vector<std::string> out;
    for (const std::string& c : cands) { if (std::ranges::find(out, c) == out.end() && !Offsets(c, pos).empty()) { out.push_back(c); } }
    if (pos == 'n' && out.size() > 1 && out[0] == word) {  //shoes (someone's situation) once, a shoe 32 times: the plural first; glasses are their own
      const auto often = [&](const std::string& w) { int n = 0; for (const auto& [i, c] : Uses(w, '1')) { n += c; } return n; };
      if (often(out[1]) >= PLURAL_MORE * std::max(often(word), 1)) { std::swap(out[0], out[1]); }
    }
    return out;
  }

  //The most used sense of word as pos (from its base form), 0 offset if none
  Synset First(const std::string& word, char pos, std::string* base = nullptr, int* tagged = nullptr) {
    for (const std::string& b : Bases(word, pos)) {
      std::vector<long> offs = Offsets(b, pos, tagged);
      if (offs.empty()) { continue; }
      if (base) { *base = b; }
      return Read(offs[0], pos == 's' ? 'a' : pos);
    }
    return {};
  }

  //All its senses as pos, the most used first
  std::vector<Synset> Senses(const std::string& word, char pos) {
    std::vector<Synset> out;
    for (const std::string& b : Bases(word, pos)) { for (long o : Offsets(b, pos)) { out.push_back(Read(o, pos == 's' ? 'a' : pos)); } if (!out.empty()) { break; } }
    return out;
  }

  /* Is word a name in WordNet (a sense whose lemma is capitalized: John, Mary)? Said bare (no determiner: John wanted
     ...), it's someone, not the kind (the john) */
  bool Proper(const std::string& word) {
    std::vector<long> offs = Offsets(word, 'n', nullptr, true);
    std::map<int, int> uses = Uses(word, '1');
    bool person = false;
    int common = 0;
    for (int i = 0; i < offs.size(); i++) {
      Synset sy = Read(offs[i], 'n');
      if (sy.proper) { person |= sy.lex == 18; }  //noun.person: John the apostle (Clay the statesman too)
      else { common += uses.contains(i + 1) ? uses[i + 1] : 0; }
    }
    for (char ss : {'2', '3', '4', '5'}) { for (auto& [k, n] : Uses(word, ss)) { common += n; } }  //hunt: a verb (Leigh Hunt)
    return person && common < NAME_MAX_USES;  //john (a toilet, seen twice) is John; clay (seen 11 times) is clay
  }
  static constexpr int NAME_MAX_USES = 5;  //a word seen this often in its common senses (tagged corpus) isn't a name
  //How often each sense (by number, 1 = first) of word was seen in the tagged corpus (cntlist.rev); ss: 1 noun, 2 verb
  std::map<int, int> Uses(const std::string& word, char ss) {
    std::map<int, int> out;
    if (!ok) { return out; }
    if (cnt.empty()) {
      std::ifstream in(dir + "/cntlist.rev", std::ios::binary);
      std::stringstream b;
      b << in.rdbuf();
      cnt = b.str();
    }
    std::string key = word + "%" + ss + ":";
    size_t lo = 0, hi = cnt.size();
    while (lo < hi) {  //the first line not before key
      size_t mid = (lo + hi) / 2;
      size_t a = cnt.rfind('\n', mid);
      a = a == std::string::npos ? 0 : a + 1;
      if (a < lo) { a = lo; }
      size_t e = cnt.find('\n', a);
      if (e == std::string::npos) { e = cnt.size(); }
      if (cnt.compare(a, e - a, key) < 0 && cnt.compare(a, key.size(), key) != 0) { lo = e + 1; } else { hi = a; }
    }
    for (size_t a = lo; a < cnt.size();) {
      size_t e = cnt.find('\n', a);
      if (e == std::string::npos) { e = cnt.size(); }
      std::string line = cnt.substr(a, e - a);
      if (!line.starts_with(key)) { break; }
      std::stringstream ls(line);
      std::string k;
      int num = 0, n = 0;
      ls >> k >> num >> n;
      out[num] += n;
      a = e + 1;
    }
    return out;
  }
  std::string cnt;  //cntlist.rev, loaded when first asked

  /* What word's most used sense of pos links to by sym (> causes: kill > die; * entails: snore * sleep; ! opposes:
     dead ! alive), each target's first word. Cached: asked while reasoning, not only while reading */
  std::vector<std::string> Links(const std::string& word, char pos, const std::string& sym) {
    std::string key = word + " " + pos + sym;
    if (auto it = links.find(key); it != links.end()) { return it->second; }
    std::vector<std::string> out;
    Synset s = First(word, pos);
    if (s.off && sym == "!" && pos == 'a' && std::ranges::none_of(s.ptrs, [](const Synset::Ptr& p) { return p.sym == "!"; })) {  //a satellite (famished): its head's
      for (const Synset::Ptr& p : s.ptrs) { if (p.sym == "&") { s = Read(p.off, 'a'); break; } }
    }
    for (const Synset::Ptr& p : s.ptrs) {
      if (p.sym != sym) { continue; }
      Synset t = Read(p.off, p.pos);
      if (!t.words.empty() && std::ranges::find(out, t.words[0]) == out.end() && t.words[0] != word) { out.push_back(t.words[0]); }
    }
    if (auto d = fix.drop.find(key); d != fix.drop.end()) {  //fixes
      std::erase_if(out, [&](const std::string& w) { return std::ranges::find(d->second, w) != d->second.end(); });
    }
    if (auto a = fix.add.find(key); a != fix.add.end()) { for (const std::string& w : a->second) { if (std::ranges::find(out, w) == out.end()) { out.push_back(w); } } }
    links[key] = out;
    return out;
  }
  std::map<std::string, std::vector<std::string>> links;
  /* Adjectives whose first sense is said in WordNet as a need or desire to do verb (hungry: feeling a need or desire to
     eat food): the states that make one want to. Found by scanning the adjective glosses once */
  std::vector<std::string> Wanting(const std::string& verb) {
    if (wants.empty() && ok) {
      std::ifstream in(dir + "/data.adj", std::ios::binary);
      for (std::string line; std::getline(in, line);) {
        if (line.starts_with("  ")) { continue; }
        size_t bar = line.find(" | ");
        if (bar == std::string::npos) { continue; }
        std::string g = line.substr(bar + 3);
        g = g.substr(0, g.find('"'));  //the definitions, not the examples (hungry: feeling hunger; feeling a need ...)
        for (const char* cue : {"need or desire to ", " desire to ", " need to ", " wish to ", " urge to "}) {
          size_t at = g.find(cue);
          if (at == std::string::npos) { continue; }
          std::stringstream vs(g.substr(at + std::strlen(cue)));
          std::string v, adj;
          vs >> v;
          while (!v.empty() && !std::isalpha((unsigned char)v.back())) { v.pop_back(); }  //drink;
          std::stringstream ls(line);
          std::string o, lex, p, cnt;
          ls >> o >> lex >> p >> cnt >> adj;
          if (size_t q = adj.find('('); q != std::string::npos) { adj = adj.substr(0, q); }
          if (adj.find('_') == std::string::npos) { wants[v].push_back(adj); }
          break;
        }
      }
      wants[""];  //scanned
    }
    auto it = wants.find(verb);
    return it == wants.end() ? std::vector<std::string>{} : it->second;
  }
  std::map<std::string, std::vector<std::string>> wants;  //verb => adjectives: eat => hungry

  //Every sense's definition of word as pos (lazy: moving slowly and gently / disinclined to work or exertion)
  std::vector<std::string> Glosses(const std::string& word, char pos) {
    std::vector<std::string> out;
    for (const std::string& b : Bases(word, pos)) {
      for (long o : Offsets(b, pos)) {
        std::string g = Read(o, pos).gloss;
        out.push_back(g.substr(0, g.find('"')));
      }
      if (!out.empty()) { break; }
    }
    return out;
  }
  /******************** SEX ***********************/
  /* The first word in a definition that says male or female (a male sovereign: king; the mother of Jesus: Mary), 0 if
     none. Examples (after ") aren't read; man-made is one word */
  static char SexCue(const std::string& gloss) {
    static const std::set<std::string> m{"male", "man", "men", "boy", "he", "his", "him", "son", "father", "brother",
      "king", "husband", "gentleman", "prince", "lord", "monk", "nephew", "uncle", "grandfather", "mister", "sir", "fellow"};
    static const std::set<std::string> f{"female", "woman", "women", "girl", "she", "her", "hers", "daughter", "mother",
      "sister", "queen", "wife", "lady", "princess", "nun", "niece", "aunt", "grandmother", "madam", "goddess", "heroine"};
    std::string g = gloss.substr(0, gloss.find('"')), w;
    for (size_t i = 0; i <= g.size(); i++) {
      char c = i < g.size() ? g[i] : ' ';
      if (std::isalpha((unsigned char)c) || c == '-') { w += std::tolower((unsigned char)c); continue; }
      if (m.contains(w)) { return 'm'; }
      if (f.contains(w)) { return 'f'; }
      w.clear();
    }
    return 0;
  }
  /* Male 'm', female 'f', 0 unknown or either. name: by the vote of its person senses' definitions (John: King of
     England...; Mary: the mother of Jesus); a kind: its first sense, then up to two hypernyms (king: a male sovereign;
     brother: male sibling > a sibling who is male). PROBLEM: few first names are in WordNet (no Susan, no Jane): a tree
     of name parts per sex (todo.txt) would tell a likely sex from the spelling */
  char Sex(const std::string& word, bool name) {
    std::string key = word + (name ? "!" : "");
    if (auto it = sexes.find(key); it != sexes.end()) { return it->second; }
    char out = 0;
    if (name) {
      int v = 0;
      for (long o : Offsets(word, 'n')) {
        Synset s = Read(o, 'n');
        if (!s.proper || s.lex != 18) { continue; }
        char c = SexCue(s.gloss);
        v += c == 'm' ? 1 : c == 'f' ? -1 : 0;
      }
      out = v > 0 ? 'm' : v < 0 ? 'f' : 0;
    } else {
      Synset s = First(word, 'n');
      for (int d = 0; d < 3 && s.off && !out; d++) {
        out = SexCue(s.gloss);
        if (s.hypers.empty()) { break; }
        s = Read(s.hypers[0], 'n');
      }
    }
    sexes[key] = out;
    return out;
  }
  std::map<std::string, char> sexes;

  //What word means, as WordNet says (its first sense's gloss), "" if it isn't there: wolf => any of various predatory...
  std::string Gloss(const std::string& word) {
    for (char p : {'n', 'v', 'a', 'r'}) {
      Synset s = First(word, p);
      if (s.off) { return s.gloss; }
    }
    return "";
  }
};

inline WordNet wordnet;
