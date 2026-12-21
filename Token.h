#pragma once
#include <algorithm>
#include <string>
#include <vector>
#include "Sym.h"
#include "Notation.h"
#include "Lexicon.h"

/******************** TOKENIZER ***********************/
//Splits on spaces, drops punctuation except '?', and splits contractions:
//  don't => do not, can't => can not, I'm => I am, girlfriend's => girlfriend 's
/* Not joined to the word before it, both ways (read here, written by Speak: FLAVOR contracted), from grammar.txt:
   not-joined the ending (n't), not-joined-word the words joined otherwise, each then its joined form (can can't)
   //PROBLEM: English in code: contractions belong in the language's data (done: grammar.txt) */
//inline const std::vector<std::pair<std::string, std::string>> NOT_JOINED = {{"can", "can't"}, {"will", "won't"}};
//w with not joined to it: does => doesn't, can => can't
inline std::string ContractNot(const std::string& w) {
  //for (auto& [a, j] : NOT_JOINED) { if (Lower(w) == a) { return j; } }
  //return w + "n't";
  const std::vector<std::string>& jw = lex.Role("not-joined-word");
  for (size_t i = 0; i + 1 < jw.size(); i += 2) { if (Lower(w) == jw[i]) { return jw[i + 1]; } }
  return w + lex.RoleWord("not-joined");
}
//A word with not joined to it (doesn't, can't) as the word it's on (does, can), "" if it isn't one
inline std::string UncontractNot(const std::string& low) {
  std::string end = lex.RoleWord("not-joined");
  if (end.empty() || low.size() <= end.size() || !low.ends_with(end)) { return ""; }
  const std::vector<std::string>& jw = lex.Role("not-joined-word");
  for (size_t i = 0; i + 1 < jw.size(); i += 2) { if (low == jw[i + 1]) { return jw[i]; } }
  return low.substr(0, low.size() - end.size());
}
//inline std::vector<std::string> fusedHeard;  //fused forms heard (wanna), till World notes the register they're in (World::NoteRegister)
inline std::vector<std::string> regsHeard;  //registers the sentence being taken in has by its words (wanna, whom: Heard), till World notes them (World::NoteRegister)
inline bool markFused = false;                 //Hear: a fused form leaves its mark before its words (FUSED_MARK + form), so its sentence knows it
constexpr char FUSED_MARK = '\x01';
inline void PushWord(std::vector<std::string>& out, const std::string& w) {
  if (w.empty()) { return; }
  std::string low = Lower(w);
  auto cased = [&](std::string x) { if (std::isupper((unsigned char)w[0]) && !x.empty()) { x[0] = std::toupper((unsigned char)x[0]); } return x; };
  if (lex.InRole("unsaid", low)) { return; }  //pas, des: the meaning has no part for them (grammar.txt unsaid)
  if (const std::vector<std::string>* ws = lex.ContractedWords(low)) {  //au => à le (grammar.txt contracted: Lexicon.h SOUNDS)
    for (size_t i = 0; i < ws->size(); i++) { out.push_back(i ? (*ws)[i] : cased((*ws)[i])); }
    return;
  }
  if (auto it = lex.elidedWord.find(low); it != lex.elidedWord.end()) { out.push_back(cased(it->second)); return; }  //cet => ce
  if (size_t hy = low.rfind('-'); hy != std::string::npos && hy > 0 && lex.InRole("hyphen-subject", low.substr(hy + 1))) {  //es-tu => es tu, a-t-il => a il (grammar.txt)
    std::string before = w.substr(0, hy);
    if (size_t h2 = before.rfind('-'); h2 != std::string::npos && lex.InRole("hyphen-infix", Lower(before.substr(h2 + 1)))) { before = before.substr(0, h2); }
    PushWord(out, before);
    out.push_back(w.substr(hy + 1));
    return;
  }
  if (size_t ap = low.find('\''); ap != std::string::npos && ap > 0 && ap + 1 < low.size()) {  //l'homme => le homme, n'a => ne a
    if (auto it = lex.elidedWord.find(low.substr(0, ap + 1)); it != lex.elidedWord.end()) {
      out.push_back(cased(it->second));
      PushWord(out, w.substr(ap + 1));
      return;
    }
  }
  //if (low.size() > 3 && low.ends_with("n't")) {
  //  if (low == "can't") { out.push_back(w.substr(0, 2)); }  //(was "ca": can't read as an unknown word)
  //  else if (low == "won't") { out.push_back("will"); }
  //  else { out.push_back(w.substr(0, w.size() - 3)); }
  //  out.push_back("not");
  //  return;
  //}
  if (const Lexicon::Fused* f = lex.FusedForm(low)) {  //gonna => going to (Lexicon.h FUSED)
    if (markFused) { out.push_back(std::string(1, FUSED_MARK) + low); }  //heard: its sentence is in its register (Heard.regs)
    for (const std::string& x : f->words) { out.push_back(x); }
    //fusedHeard.push_back(low);
    return;
  }
  if (std::string base = UncontractNot(low); !base.empty()) {  //doesn't => does not (grammar.txt not-joined)
    if (markFused) { out.push_back(std::string(1, FUSED_MARK) + "=contracted"); }  //heard: a contraction (World::NoteRegister: not formal)
    out.push_back(std::isupper((unsigned char)w[0]) ? std::string(1, std::toupper((unsigned char)base[0])) + base.substr(1) : base);
    out.push_back(lex.RoleWord("negation"));
    return;
  }
  if (low.size() > 1 && low.ends_with("s'")) {  //plural possessive: dogs' => dogs 's
    out.push_back(w.substr(0, w.size() - 1));
    out.push_back("'s");
    return;
  }
  size_t ap = low.find('\'');
  if (ap != std::string::npos && ap > 0) {
    std::string suf = low.substr(ap);
    //static const std::vector<std::pair<std::string, std::string>> contr = {
    //  {"'s", "'s"}, {"'m", "am"}, {"'re", "are"}, {"'ve", "have"}, {"'ll", "will"}, {"'d", "would"}};
    //for (auto& [c, full] : contr) {
    //  if (suf == c) {
    //    out.push_back(w.substr(0, ap));
    //    out.push_back(full);
    //    return;
    //  }
    //}
    if (const std::vector<std::string>& ws = lex.JoinedWords(suf); !ws.empty()) {  //I'm => I am; he's => he 's: is, has (Lexicon.h JOINED)
      if (markFused && ws.size() == 1) { out.push_back(std::string(1, FUSED_MARK) + "=joined"); }  //heard joined (World::NoteRegister: not formal); 's may be a possessive
      out.push_back(w.substr(0, ap));
      out.push_back(ws.size() == 1 ? ws[0] : suf);
      return;
    }
  }
  out.push_back(w);
}

inline std::vector<std::string> TokenizeWords(const std::string& line, bool pauses = false);
/* Formulas (Notation.h SplitFormulas: n² + n, f(n+1) = f(n) + 2n + 1) are one token each, marked $...$ (the
   lexicon reads them whole: Math.h); the words around them as before */
//pauses: a sentence mark (. !) is kept as "." where a speaker would pause (Parser.h SEGMENTING: PAUSE_W)
inline std::vector<std::string> Tokenize(std::string line, bool pauses = false) {
  //Curly apostrophe (UTF-8 E2 80 99) => '
  for (size_t p = line.find("\xE2\x80\x99"); p != std::string::npos; p = line.find("\xE2\x80\x99")) { line.replace(p, 3, "'"); }
  std::vector<std::string> out;
  for (const Piece& pc : SplitFormulas(line)) {
    if (pc.math) { out.push_back("$" + pc.s + "$"); continue; }
    for (const std::string& w : TokenizeWords(pc.s, pauses)) { out.push_back(w); }
  }
  return out;
}
inline std::vector<std::string> TokenizeWords(const std::string& line, bool pauses) {
  std::vector<std::string> out;
  std::string cur;
  for (int i = 0; i < line.size(); i++) {
    char c = line[i];
    //Inside numbers: 3.5 keeps its point, 419,000 drops its comma (3 digits after it: a thousands separator)
    bool digits = i > 0 && i + 1 < line.size() && std::isdigit((unsigned char)line[i - 1]) && std::isdigit((unsigned char)line[i + 1]);
    if (digits && c == '.') { cur += c; continue; }
    if (digits && c == ',' && i + 3 < line.size() && std::isdigit((unsigned char)line[i + 2]) && std::isdigit((unsigned char)line[i + 3]) &&
        (i + 4 >= line.size() || !std::isdigit((unsigned char)line[i + 4]))) { continue; }
    //Written stress around a word (*dog*: grammar.txt stress) is a cue for how it was said, not a word: Flavor.h SpokenWords keeps it
    if (stressMark.size() == 1 && c == stressMark[0] && (cur.empty() || i + 1 >= line.size() || !std::isalnum((unsigned char)line[i + 1]))) { continue; }
    if (std::isspace((unsigned char)c) || std::string(".,!?;:\"()").find(c) != std::string::npos) {
      PushWord(out, cur);
      cur.clear();
      if (c == '?') { out.push_back("?"); }
      if (pauses && (c == '.' || c == '!') && (out.empty() || out.back() != ".")) { out.push_back("."); }  //written for a pause
      //Commas aren't cues: speech has none (a listener puts them in by what they expect)
      //(2026-12-21: they are a short pause, a cue never relied on: Parser.h HEARING, the dog, it ran)
      if (pauses && (c == ',' || c == ';' || c == ':') && !out.empty() && out.back() != ",") { out.push_back(","); }  //a short pause: Parser.h
    } else {
      cur += c;
    }
  }
  PushWord(out, cur);
  return out;
}

/* Unused: sentences are found by the parse, not by punctuation (Parser.h SEGMENTING, Hear)
//Splits text into sentences at . ! ? (the ? stays as a token of its sentence), each tokenized
//PROBLEM: abbreviations (Mr. Smith) split too
inline std::vector<std::vector<std::string>> Sentences(const std::string& text) {
  std::vector<std::vector<std::string>> out;
  std::string cur;
  for (int i = 0; i < text.size(); i++) {
    char c = text[i];
    cur += c;
    if (c != '.' && c != '!' && c != '?') { continue; }
    if (c == '.' && i > 0 && i + 1 < text.size() && std::isdigit((unsigned char)text[i - 1]) && std::isdigit((unsigned char)text[i + 1])) { continue; }  //3.5
    std::vector<std::string> toks = Tokenize(cur);
    if (!toks.empty() && toks != std::vector<std::string>{"?"}) { out.push_back(toks); }
    cur.clear();
  }
  std::vector<std::string> toks = Tokenize(cur);
  if (!toks.empty()) { out.push_back(toks); }
  return out;
}
*/
