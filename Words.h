#pragma once
#include <map>
#include <string>
#include <vector>
#include "Lexicon.h"
#include "Source.h"
#include "Sound.h"

/* What's so of a word as written and as said, whatever it means (World.h WORDS AS ONES): its letters, its sound, and what
   the languages are called. Sounds are IPA, as a source gives them (Source.h Sounded) */
struct WordFacts {
  /******************** LETTERS ***********************/
  static std::string Next(const std::string& s, size_t& i) {  //the letter at i, its bytes together, i put after it
    const size_t a = i++;
    while (i < s.size() && ((unsigned char)s[i] & 0xC0) == 0x80) { i++; }
    return s.substr(a, i - a);
  }
  static std::vector<std::string> Letters(const std::string& w) {  //é is one letter
    std::vector<std::string> out;
    for (size_t i = 0; i < w.size();) { const std::string l = Next(w, i); if (l.size() > 1 || std::isalpha((unsigned char)l[0])) { out.push_back(l); } }
    return out;
  }
  //Said letter by letter: D-O-G
  static std::string Spelt(const std::string& w) {
    std::string out;
    for (std::string l : Letters(w)) { if (l.size() == 1) { l[0] = std::toupper((unsigned char)l[0]); } out += Sep(out, "-") + l; }
    return out;
  }
  static bool Vowel(const std::string& l) { return Lower(l).size() == 1 ? lex.Vowel(Lower(l)[0]) : std::string("éèêëàâîïôöùûüœæáíóúä").find(l) != std::string::npos; }

  /******************** SOUND ***********************/
  static constexpr const char* VOWELS = "aeiouyæɑɒɔəɛɜɪʊʌɐɵʉøœɚɝɘɤɯɨ";
  static bool VowelSound(const std::string& l) { return !l.empty() && std::string(VOWELS).find(l) != std::string::npos; }
  //The sounds of one, each stress mark kept with what follows: /ˈbeɪ.bi/ is ˈ b e ɪ b i
  static std::vector<std::string> Sounds(const std::string& ipa) {
    std::vector<std::string> out;
    for (size_t i = 0; i < ipa.size();) {
      const std::string l = Next(ipa, i);
      if (l == "/" || l == "[" || l == "]" || l == "." || l == "(" || l == ")" || l == " " || l == "ˌ" || l == "͡") { continue; }
      out.push_back(l == "ɹ" ? "r" : l == "ɡ" ? "g" : l);
    }
    return out;
  }
  //What a rhyme goes by: from the stressed vowel on (from the first, if none's marked), and the sounds before it in on
  static std::string Tail(const std::string& ipa, std::string& on) {
    const std::vector<std::string> s = Sounds(ipa);
    size_t at = 0;
    for (size_t i = 0; i < s.size(); i++) { if (s[i] == "ˈ") { at = i + 1; } }
    std::string out;
    on.clear();
    //for (size_t i = at; i < s.size(); i++) { if (!out.empty() || VowelSound(s[i])) { out += s[i]; } else { on = s[i]; } }
    for (size_t i = at; i < s.size(); i++) { (!out.empty() || VowelSound(s[i]) ? out : on) += s[i]; }  //bread, read: they rhyme
    return out;
  }
  //Do two rhyme, as someone who says both would say them: the same from the stressed vowel on, but not before it. 1, 0, -1 not known
  static int Rhyme(const std::vector<Sounded>& a, const std::vector<Sounded>& b) {
    if (a.empty() || b.empty()) { return -1; }
    bool same = false;
    for (const Sounded& x : a) {
      for (const Sounded& y : b) {
        if (!x.who.empty() && !y.who.empty() && std::ranges::none_of(x.who, [&](const std::string& w) { return IsIn(w, y.who); })) { continue; }
        std::string ox, oy;
        const std::string tx = Tail(x.ipa, ox), ty = Tail(y.ipa, oy);
        same |= !tx.empty() && tx == ty && ox != oy;
      }
    }
    return same;
  }
  //How many sounds would have to be changed, put in or left out to make one the other: cat, hat 1
  static size_t Apart(const std::string& a, const std::string& b) {
    if (const Phones p = voicing.Read(a), q = voicing.Read(b); !p.empty() && !q.empty()) { return Voicing::Apart(p, q); }  //a language whose sounds are known (Sound.h)
    std::vector<std::string> x = Sounds(a), y = Sounds(b);
    std::erase(x, "ˈ");
    std::erase(y, "ˈ");
    std::vector<size_t> row(y.size() + 1);
    for (size_t j = 0; j <= y.size(); j++) { row[j] = j; }
    for (size_t i = 1; i <= x.size(); i++) {
      size_t was = std::exchange(row[0], i);
      for (size_t j = 1; j <= y.size(); j++) { was = std::exchange(row[j], std::min({row[j] + 1, row[j - 1] + 1, was + (x[i - 1] != y[j - 1])})); }
    }
    return row[y.size()];
  }
  static constexpr size_t NEARLY = 3;  //sounds a word needs for one other sound to still be like it
  //Does one sound like the other: just the same (two, too), or all but one sound of it (cat, hat). 1, 0, -1 not known
  static int Alike(const std::vector<Sounded>& a, const std::vector<Sounded>& b) {
    if (a.empty() || b.empty()) { return -1; }
    for (const Sounded& x : a) {
      for (const Sounded& y : b) {
        if (!x.who.empty() && !y.who.empty() && std::ranges::none_of(x.who, [&](const std::string& w) { return IsIn(w, y.who); })) { continue; }
        const size_t n = Apart(x.ipa, y.ipa), most = std::max(Sounds(x.ipa).size(), Sounds(y.ipa).size());
        if (!n || (n == 1 && most >= NEARLY)) { return 1; }
      }
    }
    return 0;
  }

  /******************** WHAT LANGUAGES ARE CALLED ***********************/
  static inline std::map<std::string, std::vector<std::string>> tongues;  //fr: French français (each language's grammar.txt, language-name)
  static void LoadTongues(const std::string& dir) {
    tongues.clear();
    std::error_code ec;
    for (const auto& d : std::filesystem::directory_iterator(dir + "/lang", ec)) {
      std::ifstream in(d.path().string() + "/grammar.txt");
      for (std::string l; std::getline(in, l);) {
        if (!l.starts_with("language-name:")) { continue; }
        std::stringstream ws(l.substr(l.find(':') + 1));
        for (std::string w; ws >> w;) { tongues[d.path().filename().string()].push_back(w); }
      }
    }
  }
  static std::string Tongue(std::string name) {  //French: fr; "" if it's no language's name
    Unstar(name);
    for (const auto& [code, names] : tongues) { if (std::ranges::any_of(names, [&](const std::string& n) { return Lower(n) == Lower(name); })) { return code; } }
    return "";
  }
  static std::string TongueName(const std::string& code) { const auto it = tongues.find(code); return it == tongues.end() || it->second.empty() ? "" : it->second[0]; }
};
