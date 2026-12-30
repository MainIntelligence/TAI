#pragma once
#include <array>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <fstream>
#include <functional>
#include <map>
#include <sstream>
#include <string>
#include <vector>
#include "Common.h"

/******************** HOW WORDS SOUND ***********************/
/* The sounds of a language, and how its words are said: for saying them and for hearing them (docs/superpowers/specs/2026-12-30-speech-design.md).
   A language's own are data (Data/speech/<language>): sounds.txt its sounds, how sources write them, how endings are said, and which of a
   word's ways to be said goes with which meaning; words.txt a pronouncing dictionary; letters.bin what guesses a word from its letters.
   This knows nothing of meanings: what a word is here (a form, a concept it's under) is asked of whoever does (Fits; TAI.h HOW WORDS SOUND) */
struct Phone {
  uint8_t p = 0, stress = 0;  //which sound (Voicing.phones); 0 not stressed (or no vowel), 1 the word's stress, 2 a lesser one
  bool operator==(const Phone&) const = default;
};
using Phones = std::vector<Phone>;

struct Said1 {               //one way to say a word
  Phones phones;
  std::string from;          //dictionary, page, built (from its stem, or the words it's made of), letters (a guess)
  std::string when;          //what it's said so for, when it tells: PAST, action, metal. "" any
  int origin = 0;            //its page's origin it's of (Source.h Sounded), 0 not told
  bool Guess() const { return from == "letters"; }
};

struct Voicing {
  /******************** WHAT'S LOADED ***********************/
  struct Kind { std::string name, ipa, weak; bool vowel = false, voiced = false; };
  struct Ending { std::vector<std::string> forms; std::vector<uint8_t> after; Phones is; };
  struct Way { std::string when; Phones phones; };                    //for what, said how
  std::string lang;                                                   //"" none loaded
  std::vector<Kind> phones;
  std::map<std::string, uint8_t> named;
  std::vector<std::pair<std::string, Phones>> reads;                  //the longest first
  std::vector<std::string> drops;
  std::vector<std::vector<uint8_t>> onsets;
  std::vector<Ending> endings;
  std::vector<std::pair<std::string, std::vector<std::string>>> among;  //action: late voiced full
  std::map<std::string, std::vector<Way>> ways;
  std::string words;                                                  //words.txt as it is, a line a word, sorted by bytes

  bool Load(const std::string& dir, const std::string& language) {  //false: nothing's known of how it sounds
    *this = {};
    const std::string d = dir + "/speech/" + language;
    std::ifstream in(d + "/sounds.txt");
    if (!in) { return false; }
    bool aside = false;
    for (std::string l; std::getline(in, l);) {
      if (l.starts_with("/*")) { aside = true; }
      const bool was = aside;
      if (l.contains("*/")) { aside = false; }
      if (was || l.empty()) { continue; }
      if (!Line(l)) { std::cerr << d << "/sounds.txt: can't read: " << l << "\n"; return false; }
    }
    for (size_t i = 0; i < phones.size(); i++) {
      reads.push_back({phones[i].ipa, {{uint8_t(i), 0}}});
      if (!phones[i].weak.empty()) { reads.push_back({phones[i].weak, {{uint8_t(i), 0}}}); }
    }
    std::ranges::stable_sort(reads, [](const auto& a, const auto& b) { return a.first.size() > b.first.size(); });
    std::ifstream ws(d + "/words.txt", std::ios::binary);
    std::stringstream all;
    all << ws.rdbuf();
    words = std::move(all).str();
    net.Load(d + "/letters.bin");
    lang = language;
    return true;
  }
  bool Line(const std::string& l) {
    std::stringstream ss(l);
    std::string what, x;
    ss >> what;
    const size_t eq = l.find(" = "), colon = l.find(": ");
    if (what == "sound") {
      Kind k;
      std::string kind;
      ss >> k.name >> kind >> k.ipa >> k.weak;
      k.vowel = kind == "vowel";
      k.voiced = kind != "voiceless";
      named[k.name] = phones.size();
      phones.push_back(k);
      return !k.ipa.empty();
    }
    if (what == "drop") { while (ss >> x) { drops.push_back(x); } return true; }
    if (what == "read" && eq != std::string::npos && !l.contains(':')) { ss >> x; reads.push_back({x, Of(l.substr(eq + 3))}); return !reads.back().second.empty(); }
    if (what == "onset") { onsets.emplace_back(); for (const Phone& p : Of(l.substr(6))) { onsets.back().push_back(p.p); } return onsets.back().size() > 1; }
    if (what == "ending" && eq != std::string::npos) {
      Ending e;
      std::stringstream left(l.substr(0, eq));
      for (left >> x; left >> x;) { if (named.contains(x)) { e.after.push_back(named[x]); } else if (x != "*") { e.forms.push_back(x); } }
      e.is = Of(l.substr(eq + 3));
      endings.push_back(e);
      return !e.forms.empty() && !e.is.empty();
    }
    if (what == "among" && colon != std::string::npos) {
      among.push_back({l.substr(6, colon - 6), {}});
      std::stringstream fs(l.substr(colon + 2));
      while (fs >> x) { among.back().second.push_back(x); }
      return true;
    }
    if (colon == std::string::npos) { return false; }
    std::stringstream vs(l.substr(colon + 2));
    for (std::string v; std::getline(vs, v, ';');) {
      const size_t e = v.find(" = "), a = v.find_first_not_of(' ');
      Way w{e == std::string::npos ? "" : v.substr(a, e - a), Of(e == std::string::npos ? v : v.substr(e + 3))};
      if (w.phones.empty()) { return false; }
      ways[l.substr(0, colon)].push_back(w);
    }
    return true;
  }

  /******************** WRITING SOUNDS ***********************/
  //By their names: R EH1 D. Empty if one isn't a sound of this language
  Phones Of(const std::string& names) const {
    Phones out;
    std::stringstream ss(names);
    for (std::string n; ss >> n;) {
      Phone p;
      if (std::isdigit((unsigned char)n.back())) { p.stress = n.back() - '0'; n.pop_back(); }
      const auto it = named.find(n);
      if (it == named.end()) { return {}; }
      p.p = it->second;
      out.push_back(p);
    }
    return out;
  }
  std::string Names(const Phones& ps) const {
    std::string out;
    for (const Phone& p : ps) { out += Sep(out) + phones[p.p].name + (phones[p.p].vowel ? std::to_string(p.stress) : ""); }
    return out;
  }
  bool Vowel(const Phone& p) const { return phones[p.p].vowel; }
  int Syllables(const Phones& ps) const { return std::ranges::count_if(ps, [&](const Phone& p) { return Vowel(p); }); }
  //Where the syllable of the vowel at v begins: as many consonants before it as can begin one
  size_t Onset(const Phones& ps, size_t v) const {
    size_t a = v;
    while (a && !Vowel(ps[a - 1])) { a--; }
    if (!a) { return 0; }
    for (; a + 1 < v; a++) {
      std::vector<uint8_t> on;
      for (size_t i = a; i < v; i++) { on.push_back(ps[i].p); }
      if (IsIn(on, onsets)) { return a; }
    }
    return v > a && phones[ps[a].p].name == "NG" ? v : a;  //sing-er: no syllable begins with ng
  }
  //As IPA: /ˈhɛdʒˌhɑɡ/, no stress mark on a word of one syllable
  std::string Ipa(const Phones& ps) const {
    std::map<size_t, std::string> marks;
    if (Syllables(ps) > 1) { for (size_t i = 0; i < ps.size(); i++) { if (ps[i].stress) { marks[Onset(ps, i)] = ps[i].stress == 1 ? "ˈ" : "ˌ"; } } }
    std::string out;
    for (size_t i = 0; i < ps.size(); i++) {
      if (marks.contains(i)) { out += marks[i]; }
      const Kind& k = phones[ps[i].p];
      if (!ps[i].stress && k.name == "ER" && i + 1 < ps.size() && Vowel(ps[i + 1])) {  //around: əˈɹaʊnd, as it's written
        out += phones[named.at("AH")].weak + (marks.contains(i + 1) ? marks[i + 1] : "") + phones[named.at("R")].ipa;
        marks.erase(i + 1);
        continue;
      }
      out += ps[i].stress || k.weak.empty() ? k.ipa : k.weak;
    }
    return "/" + out + "/";
  }
  //What a source writes, in this language's sounds, whatever the accent: /ˈhɛə(ɹ)/ => HH EH1 R. Empty if a letter of it isn't known
  Phones Read(const std::string& ipa) const {
    Phones out;
    uint8_t next = 0;
    for (size_t i = 0; i < ipa.size();) {
      const std::string_view at = std::string_view(ipa).substr(i);
      if (at.starts_with("ˈ")) { next = 1; i += std::strlen("ˈ"); continue; }
      if (at.starts_with("ˌ")) { next = 2; i += std::strlen("ˌ"); continue; }
      if (at[0] == '/' || at[0] == '[' || at[0] == ']' || at[0] == ' ') { i++; continue; }
      size_t n = 0;
      const Phones* is = nullptr;
      for (const auto& [s, ps] : reads) { if ((n = Reads(at, s))) { is = &ps; break; } }
      if (is) {
        for (Phone p : *is) { if (Vowel(p) && next) { p.stress = next; next = 0; } out.push_back(p); }
        i += n;
        continue;
      }
      n = 0;
      for (const std::string& d : drops) { if (at.starts_with(d)) { n = d.size(); break; } }
      if (!n) { return {}; }
      i += n;
    }
    if (named.contains("AH") && named.contains("ER") && named.contains("R")) {  //əˈɹaʊnd: ER0 AW1 N D, as the dictionary has it
      for (size_t i = 0; i + 2 < out.size(); i++) {
        if (out[i] == Phone{named.at("AH"), 0} && out[i + 1].p == named.at("R") && Vowel(out[i + 2])) { out[i].p = named.at("ER"); out.erase(out.begin() + i + 1); }
      }
    }
    if (Syllables(out) > 1 || ipa.contains("ˈ") || std::ranges::none_of(out, [&](const Phone& p) { return Vowel(p) && phones[p.p].weak == "ə"; })) { OneStress(out); }  //ðə: not stressed
    return out;
  }
  //Does s begin here, marks that tell nothing left out of it (t͡ʃ, ɪ̯ə)? How much of at it takes, 0 no
  size_t Reads(std::string_view at, const std::string& s) const {
    size_t i = 0;
    for (size_t k = 0; k < s.size();) {
      size_t n = 1;
      while (k + n < s.size() && ((unsigned char)s[k + n] & 0xC0) == 0x80) { n++; }
      if (at.substr(i).starts_with(s.substr(k, n))) { i += n; k += n; continue; }
      if (!k) { return 0; }
      const auto d = std::ranges::find_if(drops, [&](const std::string& x) { return x != "." && at.substr(i).starts_with(x); });
      if (d == drops.end()) { return 0; }
      i += d->size();
    }
    return i;
  }
  //A word has one main stress: the first marked so, else its first lesser one, else its first full vowel
  void OneStress(Phones& ps) const {
    bool had = false;
    for (Phone& p : ps) { if (p.stress == 1) { if (had) { p.stress = 2; } had = true; } }
    for (const auto& may : {+[](const Kind&, const Phone& p) { return p.stress == 2; }, +[](const Kind& k, const Phone&) { return k.vowel && k.weak.empty(); }, +[](const Kind& k, const Phone&) { return k.vowel; }}) {
      for (Phone& p : ps) { if (!had && may(phones[p.p], p)) { p.stress = 1; had = true; } }
    }
  }

  /******************** THE DICTIONARY ***********************/
  //Every way words.txt says word (small letters), the first listed first; none if it hasn't it
  std::vector<Phones> Listed(const std::string& word) const {
    std::vector<Phones> out;
    if (word.empty() || word.contains(' ') || word.contains('\n')) { return out; }
    size_t lo = 0, hi = words.size();  //line starts: the word's is in [lo, hi)
    while (lo < hi) {
      size_t mid = lo + (hi - lo) / 2;
      while (mid > lo && words[mid - 1] != '\n') { mid--; }
      const size_t end = words.find('\n', mid), sp = words.find(' ', mid);
      const int c = words.compare(mid, sp - mid, word);
      if (!c) {
        std::stringstream vs(words.substr(sp + 1, end - sp - 1));
        for (std::string v; std::getline(vs, v, '|');) { out.push_back(Of(v)); }  //the: DH AH0, not stressed
        return out;
      }
      if (c < 0) { lo = end + 1; } else { hi = mid; }
    }
    return out;
  }

  /******************** WHICH WAY ***********************/
  //Is the word meant so, here: a form of its (PAST), or under a concept (action, metal)?
  using Fits = std::function<bool(const std::string& when)>;
  static size_t StressAt(const Voicing& v, const Phones& ps) { size_t n = 0; for (const Phone& p : ps) { if (p.stress == 1) { return n; } n += v.Vowel(p); } return n; }
  //How far a way to say it has a feature (among), more is more
  int Has(const Phones& ps, const std::string& feature) const {
    if ((feature == "early" || feature == "late") && Syllables(ps) < 2) { return 0; }  //the: only weaker or fuller
    if (feature == "early" || feature == "late") { return StressAt(*this, ps) * (feature == "late" ? 1 : -1); }
    if (feature == "voiced" || feature == "voiceless") {
      for (size_t i = ps.size(); i-- > 0;) { if (!Vowel(ps[i])) { return phones[ps[i].p].voiced == (feature == "voiced"); } }
      return 0;
    }
    if (feature == "full" || feature == "weak") {  //separate: EY T, or AH T
      if (ps.size() < 2 || phones[ps.back().p].name != "T" || !Vowel(ps[ps.size() - 2])) { return 0; }
      return (phones[ps[ps.size() - 2].p].name == "EY") == (feature == "full");
    }
    return 0;
  }
  //Do two differ in what a feature is of, and in no more: the stress (and with it the vowels), the last consonant's voice, the vowel before a last T?
  bool Differ(const Phones& a, const Phones& b, const std::string& feature) const {
    if (Has(a, feature) == Has(b, feature)) { return false; }
    if (feature == "early" || feature == "late") { return true; }
    if (a.size() != b.size()) { return feature == "full" || feature == "weak"; }  //S EH P ER EY T, S EH P R AH T
    size_t n = 0;
    for (size_t i = 0; i < a.size(); i++) { n += a[i].p != b[i].p; }
    return n == 1 || feature == "full" || feature == "weak";
  }
  //Of several ways to say a word, which for a meaning that fits, by what tells such words apart (among)
  size_t Which(const std::vector<Phones>& vs, const Fits& fits) const {
    for (const auto& [who, features] : among) {
      if (vs.size() < 2 || (who != "*" && !fits(who))) { continue; }
      for (const std::string& f : features) {
        const auto has = [&](const Phones& p) { return Has(p, f); };
        const auto most = std::ranges::max_element(vs, {}, has), least = std::ranges::min_element(vs, {}, has);
        if (Differ(*most, *least, f)) { return most - vs.begin(); }
      }
      return 0;
    }
    return 0;
  }
  const Way* Own(const std::string& word, const Fits& fits) const {  //by its own line
    const auto it = ways.find(word);
    if (it == ways.end()) { return nullptr; }
    for (const Way& w : it->second) { if (w.when.empty() || fits(w.when)) { return &w; } }
    return nullptr;
  }
  static size_t Apart(const Phones& x, const Phones& y) {  //sounds to change, put in or leave out to make one the other
    std::vector<size_t> row(y.size() + 1);
    for (size_t j = 0; j <= y.size(); j++) { row[j] = j; }
    for (size_t i = 1; i <= x.size(); i++) {
      size_t was = std::exchange(row[0], i);
      for (size_t j = 1; j <= y.size(); j++) { was = std::exchange(row[j], std::min({row[j] + 1, row[j - 1] + 1, was + (x[i - 1].p != y[j - 1].p)})); }
    }
    return row[y.size()];
  }
  static size_t Nearest(const std::vector<Phones>& vs, const Phones& to) {
    size_t best = 0;
    for (size_t i = 1; i < vs.size(); i++) { if (Apart(vs[i], to) < Apart(vs[best], to)) { best = i; } }
    return best;
  }

  /******************** MADE FROM ITS PARTS ***********************/
  //A form of what's said ps: dog, PLURAL => D AO1 G Z. Empty when the form isn't made by an ending
  Phones Ended(Phones ps, const std::string& form) const {
    for (const Ending& e : endings) {
      if (ps.empty() || !IsIn(form, e.forms) || (!e.after.empty() && !IsIn(ps.back().p, e.after))) { continue; }
      ps.insert(ps.end(), e.is.begin(), e.is.end());
      return ps;
    }
    return {};
  }
  //Two words as one: the first has the stress (snowman)
  Phones Together(Phones a, const Phones& b) const {
    for (Phone p : b) { if (p.stress == 1) { p.stress = 2; } a.push_back(p); }
    return a;
  }

  /******************** GUESSED FROM ITS LETTERS ***********************/
  /* A small network taught on the dictionary (~/Source/Speech tools/train_g2p.cpp), of whose words it hadn't seen it gets 71 of 100 wholly
     right: each letter, by those round it, gives no sound, one or a few. letters.bin: sizes, a line; what each label says, a line each; its weights */
  struct Net {
    int embed = 0, hidden = 0, dense = 0, labels = 0;
    static constexpr int LETTERS = 28;  //a to z, ', any other
    std::vector<std::string> says;
    std::vector<float> w;
    void Load(const std::string& file) {
      std::ifstream in(file, std::ios::binary);
      size_t n = 0;
      std::string l;
      if (!std::getline(in, l)) { return; }
      std::stringstream(l) >> embed >> hidden >> dense >> labels >> n;
      const auto layer = [&](size_t of) { return size_t(4) * hidden * (of + hidden + 1); };
      if (n != size_t(LETTERS) * embed + 2 * layer(embed) + 2 * layer(2 * hidden) + size_t(dense) * (2 * hidden + 1) + size_t(labels) * (dense + 1)) { std::cerr << file << ": not what's expected\n"; return; }
      for (int i = 0; i < labels && std::getline(in, l); i++) { says.push_back(l); }
      w.resize(n);
      if (!in.read(reinterpret_cast<char*>(w.data()), n * sizeof(float))) { w.clear(); }
    }
    static float Dot(const float* a, const float* b, int n) { float s = 0; for (int i = 0; i < n; i++) { s += a[i] * b[i]; } return s; }
    //One LSTM layer one way over n inputs of size in at x: what it makes of each goes to out, 2 * hidden apart
    const float* Layer(const float* p, int in, const std::vector<float>& x, int n, bool back, float* out) const {
      const int h = hidden, cols = in + h;
      const float* b = p + size_t(4) * h * cols;
      std::vector<float> z(cols), g(4 * h), c(h);
      const auto sig = [](float v) { return 1 / (1 + std::exp(-v)); };
      for (int s = 0; s < n; s++) {
        const int t = back ? n - 1 - s : s;
        std::copy_n(x.begin() + size_t(t) * in, in, z.begin());
        for (int r = 0; r < 4 * h; r++) { g[r] = b[r] + Dot(p + size_t(r) * cols, z.data(), cols); }
        for (int j = 0; j < h; j++) {
          c[j] = sig(g[h + j]) * c[j] + sig(g[j]) * std::tanh(g[3 * h + j]);
          out[size_t(t) * 2 * h + j] = z[in + j] = sig(g[2 * h + j]) * std::tanh(c[j]);
        }
      }
      return b + 4 * h;
    }
    //What each letter of word gives, and how sure
    std::vector<std::pair<std::string, float>> Tell(const std::string& word) const {
      std::vector<std::pair<std::string, float>> out;
      const int n = word.size(), h = hidden;
      if (w.empty() || !n) { return out; }
      std::vector<float> x(size_t(n) * embed), y1(size_t(n) * 2 * h), y2(y1.size()), d(dense), z(labels);
      for (int t = 0; t < n; t++) {
        const char ch = word[t];
        std::copy_n(&w[(ch >= 'a' && ch <= 'z' ? ch - 'a' : ch == '\'' ? 26 : 27) * embed], embed, &x[size_t(t) * embed]);
      }
      const float* p = &w[LETTERS * embed];
      p = Layer(p, embed, x, n, false, &y1[0]);
      p = Layer(p, embed, x, n, true, &y1[h]);
      p = Layer(p, 2 * h, y1, n, false, &y2[0]);
      p = Layer(p, 2 * h, y1, n, true, &y2[h]);
      const float *db = p + size_t(dense) * 2 * h, *o = db + dense, *ob = o + size_t(labels) * dense;
      for (int t = 0; t < n; t++) {
        for (int r = 0; r < dense; r++) { d[r] = std::max(0.0f, db[r] + Dot(p + size_t(r) * 2 * h, &y2[size_t(t) * 2 * h], 2 * h)); }
        for (int r = 0; r < labels; r++) { z[r] = ob[r] + Dot(o + size_t(r) * dense, d.data(), dense); }
        const int best = std::ranges::max_element(z) - z.begin();
        float sum = 0;
        for (float v : z) { sum += std::exp(v - z[best]); }
        out.push_back({says[best], 1 / sum});
      }
      return out;
    }
  } net;
  static constexpr size_t LONGEST = 40;  //letters: no word is longer, and what's heard may be anything
  Phones Guess(const std::string& word) const {
    if (word.size() > LONGEST || std::ranges::none_of(word, [](unsigned char c) { return std::isalpha(c); })) { return {}; }
    std::string all;
    for (const auto& [s, p] : net.Tell(word)) { if (!s.empty()) { all += Sep(all) + s; } }
    Phones out = Of(all);
    OneStress(out);
    return out;
  }
};
inline Voicing voicing;  //of the language spoken
