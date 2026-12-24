#pragma once
#include <cstdint>
#include <fstream>
#include <functional>
#include <iostream>
#include <map>
#include <set>
#include <sstream>
#include <string>
#include <vector>
#include "Sym.h"

/******************** NOTATION ***********************/
/* Math as it's written (the user's choice, 2026-12-15: in writing, think in math, not English). A formula is read
   into an expression (Ex) whose structure is its meaning, and an expression is written back the same way:
     text      f(n+1) = f(n) + 2n + 1     read: Unicode or ASCII (n^2, >=), TeX ($n^{2}$, \sum_{i=1}^{n} i)
     Ex        =(of f(+(n, 1)), +(+(of f(n), ·(2, n)), 1))
     written   Text (Unicode: n² + 2n), TeX (for MathJax: n^{2} + 2n), Ascii (n^2 + 2n), or Words (Speak.h)
   One table (Data/notation.txt) says how each operation is written, read and spelled in TeX, so reading and writing
   agree, and new symbols are a line there. Brackets are fixed: ( ) groups, or a vector when its parts are apart
   ((x y z)); [ ] a matrix, its rows apart at | ([x₀ x₁ | y₀ y₁]); | | a size; { } a TeX group.
   Told notations (UserForm): a definition whose left side is a new symbol or command (x ⊕ y = x + y + 1,
   \dsum{x=a, N, f(x)} = f(a) + f(a+1) + ... + f(N)) is a pattern: its letters match any expression, a function
   letter applied to a bound letter (f(x)) matches any expression in it. Read, a told notation is worked out by its
   definition (Expand); written, an expression of a structure's shape (a sum) is said the user's way (Fold).
   Which spans of text are formulas (SplitFormulas): runs of words with a math symbol (n², 2n, f(n), ≥, ⊕) that
   parse whole; whitespace never multiplies, so two formulas side by side split where one ends (f(0) = 0 f(n+1) = 0).
   $...$ marks one outright. Math.h turns expressions into terms (meanings) and Poly (normal forms) and back.
   PROBLEM: relations don't chain (a < b < c); a formula's own words (for all x, where) aren't read
   //PROBLEM: a letter before a bracket is a function unless it's also a plain letter there (n(n+1): times)
   A letter before a bracket is a function only when it names one (LETTER KINDS): x(y + 1) is times, f(x) isn't
   //PROBLEM: vectors, matrices and sizes are read and written but have no algebra yet (Math.h Eval: no normal form)
   Vectors and matrices have the algebra they're told (Algebra.h)
   PROBLEM: a told operator (⊕) is only worked out, never written back from its meaning: folding a + b + 1 into
     a ⊕ b would undo the step that unfolds it; structures (sums) are */
enum struct Style : uint8_t { Words, Text, TeX, Ascii, Auto };

struct Ex {
  std::string op;    //"#" a number, "v" a letter, "of" a function's value, "…" an ellipsis, or what joins its parts: + − · / ^ neg Σ vec mat row abs, a relation (= ≠ < > ≤ ≥), a told symbol (⊕) or command (\dsum)
  std::string name;  //"v": the letter (x, x₀, α); "of": the function (f, sin); "Σ": the index letter
  long long v = 0;   //"#": the number (name: its decimal places, 2.5 = 25 with "1"); "Σ": 1 if it's written as a series (1 + 2 + … + n)
  std::vector<Ex> a; //its parts (Σ: from, to, body)
  bool operator==(const Ex&) const = default;
  static Ex Num(long long v) { return {"#", "", v, {}}; }
  static Ex Var(const std::string& n) { return {"v", n, 0, {}}; }
  static Ex Op(const std::string& op, std::vector<Ex> a) { return {op, "", 0, std::move(a)}; }
  static Ex Of(const std::string& f, std::vector<Ex> a) { return {"of", f, 0, std::move(a)}; }
  bool IsNum() const { return op == "#"; }
  bool IsVar() const { return op == "v"; }
};

/******************** INDEXED LETTERS ***********************/
/* A letter with indices: a₁ (a whole number: the letter's own name, as x₀ always was), aᵢ, a_{i+1}, a_{ij}, a_{1,n}
   (sub: name the letter, a its indices). In a structure's parts, a letter's indices say which part it stands for:
   (a₁ … aₙ) is the vector of the aᵢ (FAMILIES: Algebra.h) */
inline std::string Utf8(uint32_t cp);
inline Ex SubEx(const std::string& base, std::vector<Ex> idx) {
  if (idx.size() == 1 && idx[0].IsNum() && idx[0].v >= 0 && idx[0].name.empty()) {  //a₁: a letter's name
    std::string n = base;
    for (char c : std::to_string(idx[0].v)) { n += Utf8(0x2080 + (c - '0')); }
    return Ex::Var(n);
  }
  Ex e = Ex::Op("sub", std::move(idx));
  e.name = base;
  return e;
}
inline uint32_t CodeAt(const std::string& s, size_t i, int& n);
inline bool Sub(uint32_t cp);
//Is e an indexed letter (a₁, aᵢ)? base: the letter; idx: its indices
inline bool Indexed(const Ex& e, std::string& base, std::vector<Ex>& idx) {
  if (e.op == "sub") { base = e.name; idx = e.a; return true; }
  if (!e.IsVar() || e.name.empty()) { return false; }
  int n;
  CodeAt(e.name, 0, n);
  size_t i = n;
  long long v = 0;
  if (i >= e.name.size()) { return false; }
  for (int m; i < e.name.size(); i += m) {
    uint32_t cp = CodeAt(e.name, i, m);
    if (!Sub(cp)) { return false; }
    v = v * 10 + (cp - 0x2080);
  }
  base = e.name.substr(0, n);
  idx = {Ex::Num(v)};
  return true;
}

/******************** FORMS ***********************/
constexpr int TOLD_PREC = 15;  //a symbol nobody listed (⊕ before it's in notation.txt): between plus and times
constexpr int JUXT_PREC = 20;  //2n, kn, 2(n + 1): times
constexpr int ATOM_PREC = 100; //a number, letter, function value, bracket: never needs brackets
struct Form {
  std::string head, kind, text, tex;
  int prec = 0;
  std::vector<std::string> also;
};
struct Notation {
  std::vector<Form> forms;
  std::map<std::string, int> byHead, byWritten;  //head => form; anything it's read as (text, tex, also) => form

  bool Load(const std::string& path) {
    std::ifstream in(path);
    if (!in) { std::cerr << "can't open " << path << "\n"; return false; }
    forms.clear(); byHead.clear(); byWritten.clear();
    std::string line;
    bool note = false;
    while (std::getline(in, line)) {
      if (note) { note = line.find("*/") == std::string::npos; continue; }
      if (line.starts_with("/*")) { note = line.find("*/") == std::string::npos; continue; }
      if (line.empty() || line.starts_with("//")) { continue; }
      std::stringstream ss(line);
      Form f;
      if (!(ss >> f.head >> f.kind >> f.prec >> f.text >> f.tex)) { std::cerr << "notation: bad line: " << line << "\n"; continue; }
      for (std::string x; ss >> x;) { f.also.push_back(x); }
      Add(f);
    }
    return true;
  }
  void Add(const Form& f) {
    forms.push_back(f);
    int i = forms.size() - 1;
    byHead[f.head] = i;
    if (f.kind == "shape") { return; }  //a bracket's structure, named (vec: vector): nothing to read
    for (const std::string& w : {f.text, f.tex}) { if (!byWritten.contains(w)) { byWritten[w] = i; } }
    for (const std::string& w : f.also) { if (!byWritten.contains(w)) { byWritten[w] = i; } }
  }
  const Form* Head(const std::string& h) const { auto it = byHead.find(h); return it == byHead.end() ? nullptr : &forms[it->second]; }
  const Form* Written(const std::string& w) const { auto it = byWritten.find(w); return it == byWritten.end() ? nullptr : &forms[it->second]; }
  //Is h the head of a math term (+(n*, 1), Σ(...), ⊕(x*, y*), \dsum(...)), not a word?
  bool IsHead(const std::string& h) const {
    if (h.empty()) { return false; }
    if (const Form* f = Head(h); f && f->kind != "fn" && f->kind != "letter" && f->kind != "fnletter" && f->kind != "dots") { return true; }
    if (h == "vec" || h == "mat" || h == "row" || h == "abs" || h == "tuple" || h == "sub" || h == "fam") { return true; }
    return h[0] == '\\' || (unsigned char)h[0] >= 0x80;  //\dsum, a told symbol (⊕)
  }
  int Prec(const std::string& h) const {
    if (const Form* f = Head(h)) { return f->prec; }
    return TOLD_PREC;
  }
};
inline Notation notation;

/******************** UTF-8 ***********************/
inline int Utf8Len(unsigned char c) { return c < 0x80 ? 1 : (c >> 5) == 6 ? 2 : (c >> 4) == 14 ? 3 : (c >> 3) == 30 ? 4 : 1; }
inline uint32_t CodeAt(const std::string& s, size_t i, int& n) {
  unsigned char c = s[i];
  n = std::min<int>(Utf8Len(c), s.size() - i);
  if (n == 1) { return c; }
  uint32_t cp = c & (0xFF >> (n + 1));
  for (int k = 1; k < n; k++) { cp = (cp << 6) | (s[i + k] & 0x3F); }
  return cp;
}
inline std::string Utf8(uint32_t cp) {
  std::string s;
  if (cp < 0x80) { s += (char)cp; }
  else if (cp < 0x800) { s += (char)(0xC0 | (cp >> 6)); s += (char)(0x80 | (cp & 0x3F)); }
  else if (cp < 0x10000) { s += (char)(0xE0 | (cp >> 12)); s += (char)(0x80 | ((cp >> 6) & 0x3F)); s += (char)(0x80 | (cp & 0x3F)); }
  else { s += (char)(0xF0 | (cp >> 18)); s += (char)(0x80 | ((cp >> 12) & 0x3F)); s += (char)(0x80 | ((cp >> 6) & 0x3F)); s += (char)(0x80 | (cp & 0x3F)); }
  return s;
}
//Superscript letters (ᵃ ᵇ ᶜ ... ᶻ; no q: Unicode has none) and brackets, by plain character
inline const std::map<char, std::string>& SuperLetters() {
  static const std::map<char, std::string> m = {
    {'a', "ᵃ"}, {'b', "ᵇ"}, {'c', "ᶜ"}, {'d', "ᵈ"}, {'e', "ᵉ"}, {'f', "ᶠ"}, {'g', "ᵍ"}, {'h', "ʰ"}, {'i', "ⁱ"}, {'j', "ʲ"},
    {'k', "ᵏ"}, {'l', "ˡ"}, {'m', "ᵐ"}, {'n', "ⁿ"}, {'o', "ᵒ"}, {'p', "ᵖ"}, {'r', "ʳ"}, {'s', "ˢ"}, {'t', "ᵗ"}, {'u', "ᵘ"},
    {'v', "ᵛ"}, {'w', "ʷ"}, {'x', "ˣ"}, {'y', "ʸ"}, {'z', "ᶻ"}, {'(', "⁽"}, {')', "⁾"}, {'=', "⁼"}};
  return m;
}
//² => '2', ⁿ => 'n', ⁻ => '-', ᵏ => 'k'; 0 if cp isn't a superscript
inline char Super(uint32_t cp) {
  for (auto& [c, g] : SuperLetters()) {
    int n;
    if (c != 'i' && c != 'n' && CodeAt(g, 0, n) == cp) { return c; }
  }
  if (cp == 0xB9) { return '1'; }
  if (cp == 0xB2) { return '2'; }
  if (cp == 0xB3) { return '3'; }
  if (cp == 0x2070) { return '0'; }
  if (cp >= 0x2074 && cp <= 0x2079) { return '0' + (cp - 0x2070); }
  if (cp == 0x207A) { return '+'; }
  if (cp == 0x207B) { return '-'; }
  if (cp == 0x207F) { return 'n'; }
  if (cp == 0x2071) { return 'i'; }
  return 0;
}
inline std::string SuperOf(char c) {
  static const char* digits[] = {"⁰", "¹", "²", "³", "⁴", "⁵", "⁶", "⁷", "⁸", "⁹"};
  if (c >= '0' && c <= '9') { return digits[c - '0']; }
  if (c == 'n') { return "ⁿ"; }
  if (c == 'i') { return "ⁱ"; }
  if (c == '-') { return "⁻"; }
  if (c == '+') { return "⁺"; }
  if (auto it = SuperLetters().find(c); it != SuperLetters().end()) { return it->second; }
  return "";
}
inline bool Sub(uint32_t cp) { return cp >= 0x2080 && cp <= 0x2089; }  //₀ .. ₉
//Any subscript glyph (₀..₉ ₊ ₋ ₍ ₎ ₐ ₑ ₒ ₓ ₕ ₖ ₗ ₘ ₙ ₚ ₛ ₜ ᵢ ᵣ ᵤ ᵥ ⱼ) as its plain character; 0 if cp isn't one
inline char SubChar(uint32_t cp) {
  if (Sub(cp)) { return '0' + (cp - 0x2080); }
  static const std::map<uint32_t, char> m = {{0x208A, '+'}, {0x208B, '-'}, {0x208D, '('}, {0x208E, ')'}, {0x2090, 'a'}, {0x2091, 'e'},
    {0x2092, 'o'}, {0x2093, 'x'}, {0x2095, 'h'}, {0x2096, 'k'}, {0x2097, 'l'}, {0x2098, 'm'}, {0x2099, 'n'}, {0x209A, 'p'}, {0x209B, 's'},
    {0x209C, 't'}, {0x1D62, 'i'}, {0x1D63, 'r'}, {0x1D64, 'u'}, {0x1D65, 'v'}, {0x2C7C, 'j'}};
  auto it = m.find(cp);
  return it == m.end() ? 0 : it->second;
}
inline std::string SubOf(char c) {  //'i' => ᵢ; "" if there's no glyph for it
  if (c >= '0' && c <= '9') { return Utf8(0x2080 + (c - '0')); }
  static const std::map<char, uint32_t> m = {{'+', 0x208A}, {'-', 0x208B}, {'(', 0x208D}, {')', 0x208E}, {'a', 0x2090}, {'e', 0x2091},
    {'o', 0x2092}, {'x', 0x2093}, {'h', 0x2095}, {'k', 0x2096}, {'l', 0x2097}, {'m', 0x2098}, {'n', 0x2099}, {'p', 0x209A}, {'s', 0x209B},
    {'t', 0x209C}, {'i', 0x1D62}, {'r', 0x1D63}, {'u', 0x1D64}, {'v', 0x1D65}, {'j', 0x2C7C}};
  auto it = m.find(c);
  return it == m.end() ? "" : Utf8(it->second);
}
inline bool Greek(uint32_t cp) { return ((cp >= 0x3B1 && cp <= 0x3C9) || (cp >= 0x391 && cp <= 0x3A9)) && cp != 0x3A3; }  //not Σ: a sum
//A symbol in a math block of Unicode: read as an operator even if nobody listed it (⊕, ★)
inline bool MathSymbol(uint32_t cp) {
  return (cp >= 0x2190 && cp <= 0x22FF) || (cp >= 0x2A00 && cp <= 0x2AFF) || (cp >= 0x25A0 && cp <= 0x27BF) || (cp >= 0x2980 && cp <= 0x29FF);
}

/******************** FAMILIES ***********************/
/* A structure's parts given by one part's form over an index, so a structure can be any size: (a₁ … aₙ) is vec with
   one part fam(i, 1, n, aᵢ); (a₁ + b₁ … aₙ + bₙ) is fam(i, 1, n, aᵢ + bᵢ); [a_{ij}] is a matrix by its general entry
   (rows fam(i, 1, #i, row(fam(j, 1, #j, a_{ij})))): #i, as many as there are (a size, bound when matched). Read
   from parts with … (Familize: the first and last part say where the index goes and its range; the parts before …
   are checked against it), written back as corners. A family with whole-number ends is its parts (Unfamily).
   PROBLEM: a₁₁ … a₁ₙ reads as index 11 then 1n; matrices' corners need a_{1,1} … a_{1,n} (or [a_{ij}]) */
inline Ex SubstVar(const Ex& e, const std::string& v, const Ex& by);
inline Ex Rebind(const Ex& e, const std::string& from, const std::string& to);
inline Ex Fam(const std::string& i, Ex from, Ex to, Ex body) {
  Ex e = Ex::Op("fam", {std::move(from), std::move(to), std::move(body)});
  e.name = i;
  return e;
}
inline bool HasFam(const std::vector<Ex>& parts) { for (const Ex& x : parts) { if (x.op == "fam") { return true; } } return false; }
//Whole-number arithmetic done (indices: i + 1 with i = 2 is 3); anything else as it is
inline Ex FoldNum(const Ex& e) {
  Ex r = e;
  for (Ex& x : r.a) { x = FoldNum(x); }
  auto num = [](const Ex& x) { return x.IsNum() && x.name.empty(); };
  if (r.op == "neg" && num(r.a[0])) { return Ex::Num(-r.a[0].v); }
  if (r.a.size() == 2 && num(r.a[0]) && num(r.a[1])) {
    long long a = r.a[0].v, b = r.a[1].v;
    if (r.op == "+") { return Ex::Num(a + b); }
    if (r.op == "−") { return Ex::Num(a - b); }
    if (r.op == "·") { return Ex::Num(a * b); }
  }
  if (r.op == "sub") { return SubEx(r.name, r.a); }
  return r;
}
inline void LettersIn(const Ex& e, std::set<std::string>& out) {  //every letter's name, indexed letters' too
  if (e.IsVar() || e.op == "sub" || e.op == "of" || e.op == "Σ" || e.op == "fam") { out.insert(e.name); }
  std::string b;
  std::vector<Ex> idx;
  if (Indexed(e, b, idx)) { out.insert(b); }
  for (const Ex& x : e.a) { LettersIn(x, out); }
}
//A letter for an index that none of these use: i, j, k, ...
inline std::string FreshIndex(const std::vector<Ex>& in) {
  std::set<std::string> used;
  for (const Ex& x : in) { LettersIn(x, used); }
  for (const char* c : {"i", "j", "k", "l", "r", "s", "t", "p", "q"}) { if (!used.contains(c)) { return c; } }
  return "";
}
/* p and q alike but where an index differs (a₁ and aₙ; 1 and n): body is their form with index i there, lo..hi the
   index's range. Every place that differs has to differ the same way (a₁ + b₁, aₙ + bₙ) */
inline bool AntiUnify(const Ex& p, const Ex& q, const std::string& i, Ex& body, Ex& lo, Ex& hi, bool& any) {
  if (p == q) { body = p; return true; }
  auto spot = [&](const Ex& a, const Ex& b) {
    if (!any) { lo = a; hi = b; any = true; return true; }
    return lo == a && hi == b;
  };
  std::string bp, bq;
  std::vector<Ex> ip, iq;
  if (Indexed(p, bp, ip) && Indexed(q, bq, iq)) {
    if (bp != bq || ip.size() != iq.size()) { return false; }
    std::vector<Ex> idx;
    for (size_t k = 0; k < ip.size(); k++) {
      if (ip[k] == iq[k]) { idx.push_back(ip[k]); continue; }
      if (!spot(ip[k], iq[k])) { return false; }
      idx.push_back(Ex::Var(i));
    }
    body = Ex::Op("sub", idx);
    body.name = bp;
    return true;
  }
  if (p.IsNum() && !(q.IsVar() && !Indexed(q, bq, iq) && false)) {  //(1 2 … n), (1 2 … 10)
    if (!spot(p, q)) { return false; }
    body = Ex::Var(i);
    return true;
  }
  if (p.op != q.op || p.name != q.name || p.a.size() != q.a.size() || p.IsNum() || p.IsVar()) { return false; }
  body = p;
  for (size_t k = 0; k < p.a.size(); k++) { if (!AntiUnify(p.a[k], q.a[k], i, body.a[k], lo, hi, any)) { return false; } }
  return true;
}
//Parts with … made a family where they say one (a₁ … aₙ, x₁ + 1 … xₙ + 1, 1 2 … n); as they were if they don't
inline std::vector<Ex> Familize(const std::vector<Ex>& parts) {
  int dots = -1;
  for (int k = 0; k < parts.size(); k++) { if (parts[k].op == "…") { if (dots >= 0) { return parts; } dots = k; } }
  if (dots < 1 || dots != (int)parts.size() - 2) { return parts; }
  std::string i = FreshIndex(parts);
  Ex body, lo, hi;
  bool any = false;
  if (i.empty() || !AntiUnify(parts[0], parts.back(), i, body, lo, hi, any) || !any) { return parts; }
  for (int k = 1; k < dots; k++) {  //the parts before …: the index stepping by one
    Ex at = lo.IsNum() ? Ex::Num(lo.v + k) : Ex::Op("+", {lo, Ex::Num(k)});
    if (!(FoldNum(SubstVar(body, i, at)) == FoldNum(parts[k]))) { return parts; }
  }
  return {Fam(i, lo, hi, body)};
}
//Families with whole-number ends as their parts: (fam(i, 1, 3, aᵢ)) => (a₁ a₂ a₃); a family of rows, rows
inline std::vector<Ex> Unfamily(const std::vector<Ex>& parts, size_t most = 10000) {
  std::vector<Ex> out;
  for (const Ex& x : parts) {
    Ex lo = x.op == "fam" ? FoldNum(x.a[0]) : Ex(), hi = x.op == "fam" ? FoldNum(x.a[1]) : Ex();
    if (x.op != "fam" || !lo.IsNum() || !hi.IsNum() || hi.v - lo.v + 1 > (long long)most || hi.v < lo.v - 1) { out.push_back(x); continue; }
    for (long long k = lo.v; k <= hi.v; k++) {
      Ex y = FoldNum(SubstVar(x.a[2], x.name, Ex::Num(k)));
      if (y.op == "row" || y.op == "vec") { y.a = Unfamily(y.a, most); }
      out.push_back(y);
    }
  }
  return out;
}

/******************** READING ***********************/
/* A formula's pieces: k is 'n' a number, 'i' a letter (s, with its subscripts: x₀), 'f' a function's name, 'o' an
   operator (s: its head), 'r' a relation, 'S' a sum sign, 'e' an ellipsis, 'p' a superscript (sup), 'c' a command
   (\dsum), 'F' \frac, '_' below, or the bracket or comma itself. sp: whitespace before it */
struct MTok { char k = 0; std::string s; long long v = 0; bool sp = false; Ex sup; std::vector<Ex> subs; };  //subs: a letter's indices (aᵢ)
inline bool ReadIndices(const std::string& txt, std::vector<Ex>& out);
inline bool ReadFormula(const std::string& s, Ex& e);
inline bool LexFormula(const std::string& s, std::vector<MTok>& out) {
  out.clear();
  bool sp = false;
  auto push = [&](MTok t) { t.sp = sp; sp = false; out.push_back(t); };
  for (size_t i = 0; i < s.size();) {
    int n;
    uint32_t cp = CodeAt(s, i, n);
    if (cp == ' ' || cp == '\t' || cp == 0xA0) { sp = true; i += n; continue; }
    if (cp == '\\') {  //\sum, \cdot, \le, \alpha, \frac, \left, a told command (\dsum, \display_sum)
      size_t j = i + 1;
      std::string name;
      while (j < s.size()) {
        if (std::isalpha((unsigned char)s[j])) { name += s[j++]; continue; }
        if (s[j] == '_' && j + 1 < s.size() && std::isalpha((unsigned char)s[j + 1]) && !notation.Written("\\" + name)) { name += s[j++]; continue; }
        break;
      }
      if (name.empty()) { return false; }
      i = j;
      if (name == "left" || name == "right") { continue; }
      if (name == "frac") { push({'F'}); continue; }
      const Form* f = notation.Written("\\" + name);
      if (!f) { push({'c', "\\" + name}); continue; }
      if (f->kind == "rel") { push({'r', f->head}); }
      else if (f->kind == "big") { push({'S', f->head}); }
      else if (f->kind == "dots") { push({'e'}); }
      else if (f->kind == "fn") { push({'f', f->head}); }
      else if (f->kind == "letter") { push({'i', f->head}); }
      else { push({'o', f->head}); }
      continue;
    }
    bool ascii = cp < 0x80;  //(unsigned char)0x2265 is 'e': only ASCII is asked of isalpha
    if (ascii && std::isdigit((unsigned char)cp)) {
      long long v = 0;
      size_t j = i;
      for (; j < s.size() && std::isdigit((unsigned char)s[j]); j++) { if (v > 1000000000000000LL) { return false; } v = v * 10 + (s[j] - '0'); }
      std::string places;  //2.5: 25, one place (Ex: a decimal)
      if (j + 1 < s.size() && s[j] == '.' && std::isdigit((unsigned char)s[j + 1])) {
        size_t k = j + 1;
        for (; k < s.size() && std::isdigit((unsigned char)s[k]); k++) { if (v > 100000000000000LL) { return false; } v = v * 10 + (s[k] - '0'); }
        places = std::to_string(k - j - 1);
        j = k;
      }
      i = j;
      push({'n', places, v});
      continue;
    }
    if ((ascii && std::isalpha((unsigned char)cp)) || Greek(cp)) {
      size_t j = i;
      std::string run;
      if (Greek(cp)) { run = s.substr(i, n); j += n; }
      else { while (j < s.size() && std::isalpha((unsigned char)s[j])) { run += s[j++]; } }
      const Form* f = notation.Written(run);
      if (run.size() > 1 && !Greek(cp) && ((j < s.size() && s[j] == '(') || (f && f->kind == "fn"))) { i = j; push({'f', f ? f->head : run}); continue; }  //sin(x), fib(n)
      if (!Greek(cp) && run.size() > 1) {  //kn: k times n
        for (size_t k = 0; k + 1 < run.size(); k++) { push({'i', std::string(1, run[k])}); }
        run = run.substr(run.size() - 1);
      }
      std::string name = f && f->kind == "letter" ? f->head : run;
      i = j;
      /*for (;;) {  //x₀, x_0, x_{12}, x_i
        ...before indexed letters (2026-12-15): x_i was a name
      }*/
      std::string sub;  //x₀, x_0, x_{12}, xᵢ, x_i, x_{i+1}, x_{ij}, x_{1,n}: its indices' text
      for (;;) {
        int m;
        uint32_t c2 = i < s.size() ? CodeAt(s, i, m) : 0;
        if (char c = c2 ? SubChar(c2) : 0) { sub += c; i += m; continue; }
        if (c2 == '_' && i + 2 < s.size() && s[i + 1] == '{') {
          int depth = 0;
          size_t e = i + 1;
          for (; e < s.size(); e++) { depth += (s[e] == '{') - (s[e] == '}'); if (depth == 0) { break; } }
          if (e >= s.size()) { return false; }
          sub += (sub.empty() ? "" : ",") + s.substr(i + 2, e - i - 2);
          i = e + 1;
          continue;
        }
        if (c2 == '_' && i + 1 < s.size() && std::isdigit((unsigned char)s[i + 1])) {
          for (i++; i < s.size() && std::isdigit((unsigned char)s[i]); i++) { sub += s[i]; }
          continue;
        }
        if (c2 == '_' && i + 1 < s.size() && std::isalpha((unsigned char)s[i + 1])) { sub += s[i + 1]; i += 2; continue; }
        break;
      }
      MTok t{'i', name};
      if (!sub.empty()) {
        std::vector<Ex> idx;
        if (!ReadIndices(sub, idx)) { return false; }
        Ex x = SubEx(name, idx);
        if (x.IsVar()) { t.s = x.name; } else { t.subs = idx; }  //x₀: a name, as before
      }
      push(t);
      continue;
    }
    if (char c = Super(cp)) {  //n², 2ⁿ, x⁻¹
      std::string run;
      size_t j = i;
      for (int m; j < s.size(); j += m) {
        char d = Super(CodeAt(s, j, m));
        if (!d) { break; }
        run += d;
      }
      (void)c;
      i = j;
      MTok t{'p'};
      bool neg = run[0] == '-';
      std::string body = neg ? run.substr(1) : run;
      if (body.empty()) { return false; }
      //if (std::isdigit((unsigned char)body[0])) { long long v = std::stoll(body); t.sup = Ex::Num(neg ? -v : v); }
      //else if (body.size() == 1) { t.sup = neg ? Ex::Op("neg", {Ex::Var(body)}) : Ex::Var(body); }
      //else { return false; }
      bool digits = true;
      for (char d : body) { digits &= std::isdigit((unsigned char)d) != 0; }
      if (digits) { long long v = std::stoll(body); t.sup = Ex::Num(neg ? -v : v); }
      else if (body.size() == 1) { t.sup = neg ? Ex::Op("neg", {Ex::Var(body)}) : Ex::Var(body); }
      else if (!ReadFormula(run, t.sup)) { return false; }  //2ⁿ⁺¹, 2²ⁿ, xᵐⁿ: the exponent is a formula
      
      push(t);
      continue;
    }
    if (s.compare(i, 3, "...") == 0) { push({'e'}); i += 3; continue; }
    std::string one = s.substr(i, n);
    if (one == "(" || one == ")" || one == "[" || one == "]" || one == "{" || one == "}" || one == "|" || one == "," || one == ";" || one == "_") { push({one[0]}); i += n; continue; }
    const Form* best = nullptr;
    size_t blen = 0;
    for (size_t len = 1; len <= 4 && i + len <= s.size(); len++) {  //longest written form: >=, **, ≤
      if (const Form* f = notation.Written(s.substr(i, len)); f && f->kind != "fn" && f->kind != "letter") { best = f; blen = len; }
    }
    if (best) {
      i += blen;
      if (best->kind == "rel") { push({'r', best->head}); }
      else if (best->kind == "big") { push({'S', best->head}); }
      else if (best->kind == "dots") { push({'e'}); }
      else { push({'o', best->head}); }
      continue;
    }
    if (MathSymbol(cp)) { push({'o', one}); i += n; continue; }  //⊕ nobody listed: a told operator
    return false;
  }
  return true;
}

/******************** LETTER KINDS ***********************/
/* What a letter before a bracket is (f(x): a function; x(y + 1): times). Told first (Math.h NoteLetters: let p be a
   function, x is a number, p(0) = 1 defines p by its values), else the table's usual function letters (f, g, h:
   kind fnletter), else a number. A formula defining a letter by its values (p(n + 1) = 2p(n)) says so itself */
//inline std::map<std::string, char> letterKinds;  //letter => 'f' a function, 'n' a number (told)
/* Any other kind told (let u be a vector, let A be a matrix, let g be an element) makes a letter stand for something
   that isn't a number: it never joins numbers' arithmetic (Math.h Eval), so only what's told of its kind holds of
   it (Algebra.h LAWS: AB isn't BA unless told). A kind with a shape (Data/notation.txt shape: vec is a vector) is
   made of parts: proofs about it look at a general one (Algebra.h Generic) */
inline std::map<std::string, std::string> letterKinds;  //letter => "function", "number" or the kind told (vector)
inline bool FnLetter(const std::string& l) {
  if (auto it = letterKinds.find(l); it != letterKinds.end()) { return it->second == "function"; }
  const Form* f = notation.Head(l);
  return f && f->kind == "fnletter";
}
inline bool NumLetter(const std::string& l) { auto it = letterKinds.find(l); return it != letterKinds.end() && it->second == "number"; }
//The kind a letter was told to be, if it isn't a number or a function: vector, matrix, element ("" if none)
inline std::string KindLetter(const std::string& l) {
  auto it = letterKinds.find(l);
  return it == letterKinds.end() || it->second == "number" || it->second == "function" ? "" : it->second;
}
//A shape's kind (vec => vector: Data/notation.txt), and a kind's shape (vector => vec; "" if it has none)
inline std::string ShapeName(const std::string& head) {
  const Form* f = notation.Head(head);
  return f && f->kind == "shape" && !f->also.empty() ? f->also[0] : head;
}
inline std::string ShapeOf(const std::string& kind) {
  for (const Form& f : notation.forms) { if (f.kind == "shape" && std::ranges::find(f.also, kind) != f.also.end()) { return f.head; } }
  return "";
}
/* What an expression is: "number", a kind (vector, matrix, element), or "" (not known: a product of two vectors is
   whatever its definition makes it). Sums and differences of one kind are of it; a number times one is of it */
inline std::function<std::string(const Ex&)> resultKind;  //what a defined operation gives (Algebra.h: from its definition); "" if not known
inline std::string ExKind(const Ex& e) {
  if (e.IsNum() || e.op == "sub" || e.op == "of" || e.op == "Σ" || e.op == "abs") { return "number"; }
  if (e.IsVar()) { std::string k = KindLetter(e.name); return k.empty() ? "number" : k; }
  if (e.op == "vec" || e.op == "mat" || e.op == "row") { return ShapeName(e.op == "row" ? "vec" : e.op); }
  if (e.op == "neg") { return ExKind(e.a[0]); }
  if (resultKind) { std::string k = resultKind(e); if (!k.empty()) { return k; } }  //u·v: a number, by the definition of · on vectors
  std::vector<std::string> ks;
  for (const Ex& x : e.a) { ks.push_back(ExKind(x)); }
  bool nums = true;
  for (const std::string& k : ks) { nums &= k == "number"; }
  if (nums && !ks.empty()) { return "number"; }
  if (ks.size() != 2) { return ""; }
  if (e.op == "+" || e.op == "−") { return ks[0] == ks[1] ? ks[0] : ""; }
  if (e.op == "·") { return ks[0] == "number" ? ks[1] : ks[1] == "number" ? ks[0] : ""; }
  if (e.op == "/" || e.op == "^") { return ks[1] == "number" ? ks[0] : ""; }
  return "";
}

/* A formula read by precedence (Data/notation.txt): relations loosest, then plus, told symbols, times (also side by
   side: 2n, kn, 2(n + 1)), the minus sign, powers. Inside brackets parts apart are a vector's: (x y z) */
struct MathReader {
  const std::vector<MTok>& t;
  size_t i = 0;
  std::set<std::string> plain;  //letters written alone somewhere (n in n(n+1)): a bracket after one is times, not a function
  std::string defined;  //p in p(n + 1) = 2p(n): a letter defined by its values here is a function

  explicit MathReader(const std::vector<MTok>& toks) : t(toks) {
    for (size_t k = 0; k < t.size(); k++) { if (t[k].k == 'i' && (k + 1 >= t.size() || t[k + 1].k != '(' || t[k + 1].sp)) { plain.insert(t[k].s); } }
    if (t.size() > 2 && t[0].k == 'i' && t[1].k == '(' && !t[1].sp) {
      size_t c = Close(1);
      bool apart = false;  //k(a₁ … aₙ) = ...: parts apart, a vector (times), not an argument
      for (size_t j = 2; j < c; j++) { if (t[j].sp && t[j].k != 'o' && t[j].k != 'r' && t[j - 1].k != 'o' && t[j - 1].k != 'r' && t[j - 1].k != ',') { apart = true; } }
      bool alone = plain.contains(t[0].s) || !KindLetter(t[0].s).empty();  //k(u + v) = ku + kv: k is a number there
      if (c + 1 < t.size() && t[c + 1].k == 'r' && t[c + 1].s == "=" && !apart && !alone) { defined = t[0].s; }
    }
  }
  //The bracket closing the one at k (t.size() if none); commas: parts apart at its own depth
  size_t Close(size_t k, int* commas = nullptr) const {
    int depth = 0;
    for (size_t j = k; j < t.size(); j++) {
      char c = t[j].k;
      if (c == '(' || c == '[' || c == '{') { depth++; }
      else if (c == ')' || c == ']' || c == '}') { if (--depth == 0) { return j; } }
      else if (c == ',' && depth == 1 && commas) { (*commas)++; }
    }
    return t.size();
  }
  //A letter before the bracket at k: a function's (f(x), p(0) = 1, x(a, b)) or times (x(y + 1), n(n + 1): LETTER KINDS)
  bool Calls(const std::string& l, size_t k) const {
    if (l == defined) { return true; }
    if (NumLetter(l)) { return false; }
    int commas = 0;
    Close(k, &commas);
    if (commas > 0) { return true; }  //x(a, b): two arguments
    return FnLetter(l) && !plain.contains(l);
  }
  bool End() const { return i >= t.size(); }
  bool Is(char k) const { return !End() && t[i].k == k; }
  bool Take(char k) { if (!Is(k)) { return false; } i++; return true; }
  //What can start a factor written right after another (2n, 2(n + 1), kf(n)): not a number after a number
  bool Juxt() const {
    if (End() || t[i].sp) { return false; }
    char k = t[i].k;
    return k == 'i' || k == 'f' || k == '(' || k == '[' || k == 'S' || k == 'c' || k == 'F' || (k == 'n' && i > 0 && t[i - 1].k != 'n');  //[1 2 | 3 4][5 6 | 7 8]
  }
  bool Rel(Ex& e, bool el) {
    if (!Expr(e, 0, el)) { return false; }
    if (Is('r')) {
      std::string r = t[i++].s;
      Ex b;
      if (!Expr(b, 0, el)) { return false; }
      e = Ex::Op(r, {e, b});
    }
    return true;
  }
  bool Expr(Ex& e, int minp, bool el) {
    if (!Unary(e, el)) { return false; }
    for (;;) {
      if (End()) { break; }
      if (Is('o') && notation.Head(t[i].s) && notation.Head(t[i].s)->kind == "prefix") { break; }
      if (Is('o')) {
        const std::string op = t[i].s;
        if (el && t[i].sp && i + 1 < t.size() && !t[i + 1].sp && (op == "−" || op == "+")) { break; }  //(x -y): a part of its own
        int p = notation.Prec(op);
        if (p < minp) { break; }
        bool right = notation.Head(op) && notation.Head(op)->kind == "right";
        i++;
        Ex b;
        if (!Expr(b, right ? p : p + 1, el)) { return false; }
        e = Ex::Op(op, {e, b});
        continue;
      }
      if (Juxt() && JUXT_PREC >= minp) {
        Ex b;
        if (!Expr(b, JUXT_PREC + 1, el)) { return false; }
        e = Ex::Op("·", {e, b});
        continue;
      }
      break;
    }
    return true;
  }
  bool Unary(Ex& e, bool el) {
    if (Is('o') && (t[i].s == "−" || t[i].s == "+")) {
      bool neg = t[i++].s == "−";
      if (!Expr(e, notation.Prec("neg"), el)) { return false; }
      if (neg) { e = e.IsNum() ? Ex::Num(-e.v) : Ex::Op("neg", {e}); }
      return true;
    }
    if (!Atom(e, el)) { return false; }
    for (;;) {  //n², x^2, x^{n+1}
      if (Is('p') && !t[i].sp) { e = Ex::Op("^", {e, t[i++].sup}); continue; }
      if (Is('o') && t[i].s == "^") {
        i++;
        Ex b;
        if (!Unary(b, el)) { return false; }
        e = Ex::Op("^", {e, b});
        continue;
      }
      break;
    }
    return true;
  }
  //Parts up to close, apart (whitespace: el) or at commas; rows apart at | or ; (a matrix)
  bool Parts(char close, std::vector<std::vector<Ex>>& rows, bool el) {
    rows.assign(1, {});
    while (!Is(close)) {
      if (End()) { return false; }
      if (Take(',')) { continue; }
      if (close == ']' && (Take('|') || Take(';'))) { rows.push_back({}); continue; }
      Ex x;
      if (Is('e')) { i++; x = Ex::Op("…", {}); }
      else if (!Rel(x, el)) { return false; }
      rows.back().push_back(x);
    }
    i++;
    return true;
  }
  bool Atom(Ex& e, bool el) {
    if (End()) { return false; }
    const MTok& k = t[i];
    if (k.k == 'n') { i++; e = Ex::Num(k.v); e.name = k.s; return true; }  //2.5: name says its places
    if (k.k == 'e') { i++; e = Ex::Op("…", {}); return true; }
    if (k.k == 'i' && !k.subs.empty()) { i++; e = SubEx(k.s, k.subs); return true; }  //aᵢ, a_{i+1}
    if (k.k == 'i' || k.k == 'f') {
      i++;
      //bool call = Is('(') && !t[i].sp && (k.k == 'f' || !plain.contains(k.s));
      bool call = Is('(') && !t[i].sp && (k.k == 'f' || Calls(k.s, i));
      if (!call) {
        if (k.k == 'f') { return false; }
        e = Ex::Var(k.s);
        return true;
      }
      i++;
      std::vector<std::vector<Ex>> rows;
      if (!Parts(')', rows, false) || rows[0].empty()) { return false; }
      //e = Ex::Of(k.s, rows[0]);
      e = Ex::Of(k.s, Familize(rows[0]));  //max(a₁, …, aₙ)
      return true;
    }
    if (k.k == '(' || k.k == '{') {
      i++;
      std::vector<std::vector<Ex>> rows;
      if (!Parts(k.k == '(' ? ')' : '}', rows, k.k == '(')) { return false; }
      if (rows[0].empty()) { return false; }
      //e = rows[0].size() == 1 ? rows[0][0] : Ex::Op("vec", rows[0]);
      e = rows[0].size() == 1 ? rows[0][0] : Ex::Op("vec", Familize(rows[0]));  //(a₁ … aₙ)
      return true;
    }
    if (k.k == '[') {
      i++;
      std::vector<std::vector<Ex>> rows;
      if (!Parts(']', rows, true)) { return false; }
      e = Ex::Op("mat", {});
      //for (auto& r : rows) { if (r.empty()) { return false; } e.a.push_back(Ex::Op("row", r)); }
      for (auto& r : rows) {
        if (r.empty()) { return false; }
        if (r.size() == 1 && r[0].op == "…") { e.a.push_back(r[0]); continue; }  //[… | … ]: rows left out
        e.a.push_back(Ex::Op("row", Familize(r)));
      }
      e.a = Familize(e.a);
      if (e.a.size() == 1 && e.a[0].op == "fam" && e.a[0].a[2].op == "row" && e.a[0].a[2].a.size() == 1 && e.a[0].a[2].a[0].op == "fam") {
        std::string o = e.a[0].name, in = e.a[0].a[2].a[0].name;  //rows i, columns j (the rows were made a family last)
        if (o > in) { e = Rebind(Rebind(Rebind(e, in, "‹t›"), o, in), "‹t›", o); }
      }
      if (e.a.size() == 1 && e.a[0].op == "row" && e.a[0].a.size() == 1) {  //[a_{ij}]: by its general entry
        std::vector<std::string> free;
        std::function<void(const Ex&, std::set<std::string>)> look = [&](const Ex& x, std::set<std::string> bound) {
          if (x.op == "Σ") { bound.insert(x.name); }
          if (x.op == "sub") { for (const Ex& y : x.a) { if (y.IsVar() && !bound.contains(y.name) && std::ranges::find(free, y.name) == free.end()) { free.push_back(y.name); } } }
          for (const Ex& y : x.a) { look(y, bound); }
        };
        look(e.a[0].a[0], {});
        if (free.size() == 2) {
          Ex entry = e.a[0].a[0];
          e.a = {Fam(free[0], Ex::Num(1), Ex::Var("#" + free[0]), Ex::Op("row", {Fam(free[1], Ex::Num(1), Ex::Var("#" + free[1]), entry)}))};
        }
      }
      return true;
    }
    if (k.k == '|') {
      i++;
      Ex x;
      if (!Expr(x, 0, false) || !Take('|')) { return false; }
      e = Ex::Op("abs", {x});
      return true;
    }
    if (k.k == 'F') {  //\frac{a}{b}
      i++;
      Ex a, b;
      if (!Take('{') || !Expr(a, 0, false) || !Take('}') || !Take('{') || !Expr(b, 0, false) || !Take('}')) { return false; }
      e = Ex::Op("/", {a, b});
      return true;
    }
    if (k.k == 'S') {  //∑_{i=1}^{n} body
      i++;
      e = Ex::Op("Σ", {});
      if (!Take('_')) { return false; }
      Ex low;
      if (Take('{')) { if (!Rel(low, false) || !Take('}')) { return false; } }
      else if (!Rel(low, false)) { return false; }
      if (low.IsVar()) {  //\sum_j: over all j (from 1 to as many as there are: #j)
        Ex body;
        if (!Expr(body, JUXT_PREC, el)) { return false; }
        e.name = low.name;
        e.a = {Ex::Num(1), Ex::Var("#" + low.name), body};
        return true;
      }
      if (low.op != "=" || !low.a[0].IsVar()) { return false; }
      Ex high;
      if (Is('p')) { high = t[i++].sup; }
      else if (Is('o') && t[i].s == "^") {
        i++;
        if (Take('{')) { if (!Expr(high, 0, false) || !Take('}')) { return false; } }
        else if (!Atom(high, false)) { return false; }
      }
      else { return false; }
      Ex body;
      if (!Expr(body, JUXT_PREC, el)) { return false; }
      e.name = low.a[0].name;
      e.a = {low.a[1], high, body};
      return true;
    }
    if (k.k == 'c') {  //\dsum{x=0, N, f(x)}: a told command, its parts at commas
      i++;
      e = Ex::Op(k.s, {});
      while (Is('{') && !t[i].sp) {
        i++;
        std::vector<std::vector<Ex>> rows;
        if (!Parts('}', rows, false)) { return false; }
        for (Ex& x : rows[0]) { e.a.push_back(x); }
      }
      e.a = Familize(e.a);  //\avg{a₁, …, aₙ}: any number of parts
      return !e.a.empty();
    }
    return false;
  }
};
//A formula's expression; false if it isn't one (a part left over, a bracket not closed)
inline bool ReadFormula(const std::string& s, Ex& e) {
  std::vector<MTok> toks;
  if (!LexFormula(s, toks) || toks.empty()) { return false; }
  MathReader r(toks);
  return r.Rel(e, false) && r.End();
}
/* A letter's indices from their text: 12 (one number), i+1 (one expression), ij (letters alone: one each), 1,n (at
   commas). Written back the same way (MathWriter: aᵢⱼ, a_{1,n}) */
inline bool ReadIndices(const std::string& txt, std::vector<Ex>& out) {
  out.clear();
  std::vector<std::string> parts;
  int depth = 0;
  std::string cur;
  for (char c : txt) {
    depth += (c == '(' || c == '{') - (c == ')' || c == '}');
    if (c == ',' && depth == 0) { parts.push_back(cur); cur.clear(); continue; }
    cur += c;
  }
  parts.push_back(cur);
  bool letters = parts.size() == 1 && txt.size() > 1;
  for (char c : txt) { letters &= std::isalpha((unsigned char)c) != 0; }
  if (letters) { for (char c : txt) { out.push_back(Ex::Var(std::string(1, c))); } return true; }  //ij
  for (const std::string& p : parts) {
    Ex x;
    if (!ReadFormula(p, x)) { return false; }
    out.push_back(x);
  }
  return !out.empty();
}

/******************** FINDING FORMULAS ***********************/
/* Which spans of written text are formulas: runs of words, at least one with a math symbol (n², 2n, f(n), +, ≥,
   x₀), the rest letters or numbers alone, that parse whole (ReadFormula); a long run that doesn't is cut where its
   longest start that does ends (f(0) = 0 f(n+1) = ...: two). A word of two letters or more is never in one (is,
   even), nor is 2nd, unless it isn't a word (ku, AB: letters side by side, up to four). $...$ marks a formula outright. Punctuation after one (. , ; : ? !) isn't part of it */
struct Piece { std::string s; bool math = false; };
inline std::function<bool(const std::string&)> wordKnown;  //is w a word (is, an, even)? Lexicon.h sets it
inline bool Strong(const std::string& w) {  //a word with a math symbol in it
  if (w.size() > 1 && w.size() < 32 && std::isalpha((unsigned char)w[0]) && !std::isalnum((unsigned char)w.back()) && wordKnown && wordKnown(w)) { return false; }  //C++: a language's name
  bool letters2 = false;
  for (size_t i = 0; i < w.size();) {
    int n;
    uint32_t cp = CodeAt(w, i, n);
    if (cp >= 0x80) {
      if (Super(cp) || SubChar(cp) || MathSymbol(cp)) { return true; }
      if (const Form* f = notation.Written(w.substr(i, n)); f && f->kind != "letter") { return true; }
    }
    else if (std::string("+*/^=<>()[]{}|\\_").find((char)cp) != std::string::npos) { return true; }
    else if (std::isdigit((unsigned char)cp) && i + 1 < w.size() && std::isalpha((unsigned char)w[i + 1])) {  //2n, not 2nd, 3rd, 4th
      std::string rest = Lower(w.substr(i + 1));
      if (rest != "st" && rest != "nd" && rest != "rd" && rest != "th") { return true; }
    }
    else if (cp == '-' && w.size() == 1) { return true; }
    else if (cp == '-' && i > 0 && i + 1 < w.size() && !letters2) {  //n-1, 2-x (not well-known)
      std::string l = w.substr(0, i), r = w.substr(i + 1);
      auto single = [](const std::string& x) { return x.size() == 1 || (!x.empty() && std::isdigit((unsigned char)x[0])); };
      bool letter = std::isalpha((unsigned char)l[0]) || std::isalpha((unsigned char)r[0]);  //5-10: a range (Lexicon.h), not five minus ten
      if (single(l) && single(r) && letter) { return true; }
    }
    if (cp < 0x80 && std::isalpha((unsigned char)cp) && i + 1 < w.size() && std::isalpha((unsigned char)w[i + 1])) { letters2 = true; }
    i += n;
  }
  return w.find("...") != std::string::npos;
}
inline bool Weak(const std::string& w) {  //a letter or number alone: x, x₀, α, 3; letters that aren't a word: ku, AB
  if (w.empty()) { return false; }
  bool letters = w.size() > 1 && w.size() <= 4;
  for (char c : w) { letters &= c > 0 && std::isalpha((unsigned char)c) != 0; }
  if (letters && wordKnown && !wordKnown(w)) { return true; }  //= ku + kv, AB + AC: products written side by side
  bool digits = true;
  int points = 0;
  for (char c : w) { if (c == '.') { points++; } else { digits &= std::isdigit((unsigned char)c) != 0; } }
  if (digits && points <= 1 && std::isdigit((unsigned char)w[0]) && std::isdigit((unsigned char)w.back())) { return true; }  //3, 2.5
  int n;
  uint32_t cp = CodeAt(w, 0, n);
  if (!(cp < 0x80 && std::isalpha((unsigned char)cp)) && !Greek(cp)) { return false; }
  for (size_t i = n; i < w.size();) {  //subscripts only after it (Greek letters may run together: αβ)
    int m;
    uint32_t c2 = CodeAt(w, i, m);
    if (!SubChar(c2) && !(Greek(cp) && Greek(c2))) { return false; }
    i += m;
  }
  return true;
}
inline std::vector<Piece> SplitFormulas(const std::string& line) {
  struct Word { size_t b, e, core; bool strong, weak, stop; int depth; };  //core: where its punctuation starts; stop: punctuation after it; depth: brackets it opens
  std::vector<Word> ws;
  for (size_t i = 0; i < line.size();) {
    if (std::isspace((unsigned char)line[i])) { i++; continue; }
    size_t j = i;
    while (j < line.size() && !std::isspace((unsigned char)line[j])) { j++; }
    size_t core = j;
    while (core > i && std::string(".,;:?!\"").find(line[core - 1]) != std::string::npos) {
      if (line[core - 1] == '.' && core - i >= 3 && line.compare(core - 3, 3, "...") == 0) { break; }
      core--;
    }
    std::string w = line.substr(i, core - i);
    int depth = 0;
    for (char c : line.substr(i, j - i)) { depth += (c == '(' || c == '[' || c == '{') - (c == ')' || c == ']' || c == '}'); }
    ws.push_back({i, j, core, Strong(w), Weak(w), core < j && line[core] != '?', depth});
    i = j;
  }
  std::vector<Piece> out;
  auto text = [&](size_t b, size_t e) {
    if (b >= e) { return; }
    if (!out.empty() && !out.back().math) { out.back().s += line.substr(b, e - b); }
    else { out.push_back({line.substr(b, e - b), false}); }
  };
  size_t at = 0;  //text before here is placed
  for (size_t k = 0; k < ws.size();) {
    if (line[ws[k].b] == '$') {  //$...$: a formula outright
      size_t close = line.find('$', ws[k].b + 1);
      Ex e;
      if (close != std::string::npos && ReadFormula(line.substr(ws[k].b + 1, close - ws[k].b - 1), e)) {
        text(at, ws[k].b);
        out.push_back({line.substr(ws[k].b + 1, close - ws[k].b - 1), true});
        at = close + 1;
        while (k < ws.size() && ws[k].b <= close) { k++; }
        continue;
      }
    }
    if (!ws[k].strong && !ws[k].weak) { k++; continue; }
    size_t end = k;  //the run of formula words from k (a comma inside brackets goes on: \dsum{x=0, N, f(x)})
    bool any = false;
    int depth = 0;
    while (end < ws.size() && (ws[end].strong || ws[end].weak || (depth > 0 && line[ws[end].b] != '$'))) {
      any |= ws[end].strong;
      depth += ws[end].depth;
      if (ws[end++].stop && depth <= 0) { break; }
    }
    if (!any) { k = end; continue; }
    bool found = false;
    for (size_t e2 = end; e2 > k; e2--) {  //its longest start that's a formula
      bool strong = false;
      for (size_t x = k; x < e2; x++) { strong |= ws[x].strong; }
      if (!strong) { break; }
      Ex ex;
      std::string s = line.substr(ws[k].b, ws[e2 - 1].core - ws[k].b);
      if (!ReadFormula(s, ex) || ex.IsNum() || ex.IsVar()) { continue; }
      text(at, ws[k].b);
      out.push_back({s, true});
      at = ws[e2 - 1].core;
      k = e2;
      found = true;
      break;
    }
    if (!found) { k++; }
  }
  text(at, line.size());
  return out;
}

/* Written math said back (Speak.h): a term with the notation's heads as its formula (Math.h sets it). clause:
   t is a clause's core (be(L, R)): the whole relation (n ≥ 3), else an expression (n² + n) */
inline std::function<bool(uint32_t t, bool clause, std::string& out)> sayWritten;

/******************** WRITING ***********************/
inline int PrecOf(const Ex& e) {
  if (e.IsNum()) { return e.v < 0 ? notation.Prec("neg") : ATOM_PREC; }
  if (e.IsVar() || e.op == "sub" || e.op == "of" || e.op == "…" || e.op == "vec" || e.op == "mat" || e.op == "abs" || e.op[0] == '\\') { return ATOM_PREC; }
  if (e.op == "Σ") { return JUXT_PREC; }
  return notation.Prec(e.op);
}
struct MathWriter {
  Style st = Style::Text;

  bool Tex() const { return st == Style::TeX; }
  bool Ascii() const { return st == Style::Ascii; }
  std::string Sym(const std::string& head) const {  //how an operator or relation is written: + − · ≥ (TeX: \cdot \ge)
    const Form* f = notation.Head(head);
    if (!f) { return head; }
    if (Tex()) { return f->tex; }
    if (Ascii()) { return f->also.empty() ? f->text : f->also[0]; }
    return f->text;
  }
  std::string Letter(const std::string& n) const {  //x₀ => x_{0}, α => \alpha
    std::string base, sub;
    for (size_t i = 0; i < n.size();) {
      int m;
      uint32_t cp = CodeAt(n, i, m);
      if (Sub(cp)) { sub += (char)('0' + (cp - 0x2080)); }
      else if (cp == '_') { sub += n.substr(i + 1); break; }
      else if (sub.empty()) { base += n.substr(i, m); }
      i += m;
    }
    if (Tex()) {
      if (const Form* f = notation.Head(base); f && f->kind == "letter") { base = f->tex; }
      return base + (sub.empty() ? "" : "_{" + sub + "}");
    }
    if (Ascii()) { return base + (sub.empty() ? "" : "_" + sub); }
    return n;
  }
  //aᵢ, aᵢ₊₁, aᵢⱼ (Text: glyphs when there are some for it), a_{i+1} (TeX), a_{1,n} (several, not all letters)
  std::string Indices(const Ex& e) const {
    bool letters = e.a.size() > 1;
    for (const Ex& x : e.a) { letters &= x.IsVar() && x.name.size() == 1; }
    std::string in;
    for (const Ex& x : e.a) { in += (in.empty() || letters ? "" : ",") + Write(x); }
    if (st == Style::Text && (e.a.size() == 1 || letters)) {
      std::string g, plain;
      for (size_t i = 0; i < in.size();) {
        int m;
        uint32_t cp = CodeAt(in, i, m);
        i += m;
        if (cp == ' ') { continue; }
        plain += cp == 0x2212 ? '-' : cp < 0x80 ? (char)cp : '?';
      }
      for (char c : plain) { std::string u = SubOf(c); if (u.empty()) { g.clear(); break; } g += u; }
      if (!g.empty()) { return Letter(e.name) + g; }
    }
    std::string compact;  //a_{i+1}: no spaces inside
    for (char c : in) { if (c != ' ') { compact += c; } }
    return Letter(e.name) + "_{" + compact + "}";
  }
  //Parts written, a family as its corners: a₁ … aₙ (rows: its first row | … | its last)
  std::vector<std::string> Corners(const std::vector<Ex>& parts, bool rows) const {
    std::vector<std::string> out;
    std::string dots = Tex() ? (rows ? "\\vdots" : "\\cdots") : Ascii() ? "..." : "…";
    for (const Ex& x : parts) {
      if (x.op != "fam") { out.push_back(x.op == "…" ? dots : Write(x)); continue; }
      out.push_back(Write(FoldNum(SubstVar(x.a[2], x.name, x.a[0]))));
      out.push_back(dots);
      out.push_back(Write(FoldNum(SubstVar(x.a[2], x.name, x.a[1]))));
    }
    return out;
  }
  std::string Fn(const std::string& f) const {
    if (!Tex()) { return f; }
    if (const Form* x = notation.Head(f); x && x->kind == "fn") { return x->tex; }
    return f.size() == 1 ? f : "\\operatorname{" + f + "}";
  }
  std::string Group(const std::string& s) const { return "(" + s + ")"; }
  std::string In(const Ex& e, int p) const { return PrecOf(e) < p ? Group(Write(e)) : Write(e); }
  //Does the factor start with a letter, function or bracket (so a number before it is written beside it: 2n, 2f(k), 2(n + 1))?
  static bool Lettered(const Ex& e) {
    if (e.IsVar() || e.op == "sub" || e.op == "of" || e.op == "vec" || e.op == "abs") { return true; }
    if (e.op == "^") { return Lettered(e.a[0]) || PrecOf(e.a[0]) < ATOM_PREC; }
    if (e.op == "·") { return Lettered(e.a[0]); }
    return false;
  }
  std::string Product(const Ex& e) const {
    std::vector<const Ex*> fs;
    /*std::vector<const Ex*> stack{&e};
    while (!stack.empty()) {  //times, left to right
      const Ex* x = stack.back();
      stack.pop_back();
      if (x->op == "·") { stack.push_back(&x->a[1]); stack.push_back(&x->a[0]); } else { fs.push_back(x); }
    }*/
    std::function<void(const Ex&)> collect = [&](const Ex& x) {  //times, left to right; A(BC) kept: it isn't (AB)C unless told
      if (x.op != "·") { fs.push_back(&x); return; }
      collect(x.a[0]);
      if (x.a[1].op == "·" && ExKind(x.a[1]) != "number") { fs.push_back(&x.a[1]); } else { collect(x.a[1]); }
    };
    collect(e);
    std::vector<Ex> pows;  //n·n => n² (a letter times itself, as written: kept apart from its other factors)
    pows.reserve(fs.size());
    for (size_t k = 0; k < fs.size();) {
      size_t j = k;
      while (j < fs.size() && fs[j]->IsVar() && *fs[j] == *fs[k]) { j++; }
      if (j - k > 1) { pows.push_back(Ex::Op("^", {*fs[k], Ex::Num(j - k)})); fs.erase(fs.begin() + k + 1, fs.begin() + j); fs[k] = &pows.back(); }
      k++;
    }
    std::string s;
    for (size_t k = 0; k < fs.size(); k++) {
      const Ex& f = *fs[k];
      bool grouped = PrecOf(f) < JUXT_PREC || f.op == "·" || (k > 0 && (f.op == "Σ" || (f.IsNum() && f.v < 0)));
      std::string w = grouped ? Group(Write(f)) : Write(f);
      if (k > 0) {
        const Ex& p = *fs[k - 1];
        bool beside = !f.IsNum() && !(f.IsNum() && f.v < 0) && f.op != "of" && p.op != "of" && f.op != "Σ" &&
                      (p.IsNum() || p.IsVar() || p.op == "sub" || (p.op == "^" && Lettered(p)) || grouped) && (Lettered(f) || grouped);
        if (p.IsNum() && f.op == "of") { beside = true; }  //2f(k)
        if (Ascii() && !p.IsNum()) { beside = false; }  //x_0*y: ASCII letters beside each other would run together
        if (!beside) { s += Tex() ? " \\cdot " : Ascii() ? "*" : "·"; }
        else if (Tex() && std::isalpha((unsigned char)w[0])) {  //\alpha \beta: a command's name ends at a space
          size_t b = s.size();
          while (b > 0 && std::isalpha((unsigned char)s[b - 1])) { b--; }
          if (b > 0 && s[b - 1] == '\\') { s += " "; }
        }
      }
      s += w;
    }
    return s;
  }
  std::string Write(const Ex& e) const {
    //if (e.IsNum()) { return e.v < 0 ? (Tex() || Ascii() ? "-" : "−") + std::to_string(-e.v) : std::to_string(e.v); }
    if (e.IsNum()) {
      std::string d = std::to_string(e.v < 0 ? -e.v : e.v);
      if (!e.name.empty()) {  //2.5
        size_t k = std::stoul(e.name);
        if (d.size() <= k) { d = std::string(k + 1 - d.size(), '0') + d; }
        d.insert(d.size() - k, ".");
      }
      return e.v < 0 ? (Tex() || Ascii() ? "-" : "−") + d : d;
    }
    if (e.IsVar()) { return Letter(e.name); }
    if (e.op == "sub") { return Indices(e); }
    if (e.op == "…") { return Sym("…"); }
    if (e.op == "of") {
      std::string s;
      //for (const Ex& x : e.a) { s += (s.empty() ? "" : ", ") + Write(x); }
      for (const std::string& x : Corners(e.a, false)) { s += (s.empty() ? "" : ", ") + x; }
      return Fn(e.name) + "(" + s + ")";
    }
    if (e.op == "neg") { return std::string(Tex() || Ascii() ? "-" : "−") + In(e.a[0], JUXT_PREC); }
    if (e.op == "^") {
      std::string b = PrecOf(e.a[0]) < ATOM_PREC || (e.a[0].IsNum() && e.a[0].v < 0) ? Group(Write(e.a[0])) : Write(e.a[0]);
      if (Tex()) { return b + "^{" + Write(e.a[1]) + "}"; }
      if (st == Style::Text) {  //n², 2ⁿ
        //std::string x = e.a[1].IsNum() ? std::to_string(e.a[1].v) : e.a[1].IsVar() ? e.a[1].name : "", sup;
        std::string x = Write(e.a[1]), sup;  //2ⁿ⁺¹, 2²ⁿ: an exponent of letters, digits and + − written raised
        std::string plain;
        for (size_t k = 0; k < x.size(); k++) {
          if (x[k] == ' ') { continue; }
          if (x.compare(k, 3, "−") == 0) { plain += '-'; k += 2; continue; }
          plain += x[k];
        }
        bool fits = PrecOf(e.a[1]) >= JUXT_PREC || e.a[1].op == "+" || e.a[1].op == "−";
        for (char c : plain) { if (std::string u = SuperOf(c); fits && !u.empty() && c != '(' && c != ')') { sup += u; } else { sup.clear(); break; } }
        x = plain;
        if (!x.empty() && !sup.empty()) { return b + sup; }
      }
      return b + "^" + In(e.a[1], ATOM_PREC);
    }
    if (e.op == "·") { return Product(e); }
    if (e.op == "/" && Tex()) { return "\\frac{" + Write(e.a[0]) + "}{" + Write(e.a[1]) + "}"; }
    //if (e.op == "/" && PrecOf(e.a[0]) == ATOM_PREC && PrecOf(e.a[1]) == ATOM_PREC && !(e.a[0].IsNum() && e.a[0].v < 0)) { return Write(e.a[0]) + "/" + Write(e.a[1]); }  //1/2, n/2
    auto tight = [&](const Ex& x) { return PrecOf(x) == ATOM_PREC || (x.op == "^" && PrecOf(x.a[0]) == ATOM_PREC && st == Style::Text && Write(x).find('^') == std::string::npos); };
    if (e.op == "/" && tight(e.a[0]) && tight(e.a[1]) && !(e.a[0].IsNum() && e.a[0].v < 0)) { return Write(e.a[0]) + "/" + Write(e.a[1]); }  //1/2, n/2, 9/10ⁿ
    if (e.op == "Σ") {
      std::string lim = "_{" + Letter(e.name) + "=" + Write(e.a[0]) + "}^{" + Write(e.a[1]) + "} ";
      if (e.a[1].IsVar() && e.a[1].name == "#" + e.name && e.a[0] == Ex::Num(1)) { lim = "_" + Letter(e.name) + " "; }  //over all j
      return (Tex() ? "\\sum" : Ascii() ? "sum" : Sym("Σ")) + lim + In(e.a[2], JUXT_PREC);
    }
    if (e.op == "vec" || e.op == "row") {
      std::string s;
      //for (const Ex& x : e.a) { s += (s.empty() ? "" : Tex() ? " & " : " ") + Write(x); }
      for (const std::string& x : Corners(e.a, false)) { s += (s.empty() ? "" : Tex() ? " & " : " ") + x; }
      if (e.op == "row") { return s; }
      return Tex() ? "\\begin{pmatrix} " + s + " \\end{pmatrix}" : "(" + s + ")";
    }
    if (e.op == "mat") {
      std::string s;
      if (e.a.size() == 1 && e.a[0].op == "fam" && !e.a[0].a[1].IsNum()) {  //[a_{ij}]: by its general entry, its size not a number
        const Ex& r = e.a[0].a[2];
        if (r.op == "row" && r.a.size() == 1 && r.a[0].op == "fam" && !r.a[0].a[1].IsNum()) {
          std::string x = Write(r.a[0].a[2]);
          return Tex() ? "\\left[" + x + "\\right]" : "[" + x + "]";
        }
      }
      //for (const Ex& r : e.a) { s += (s.empty() ? "" : Tex() ? " \\\\ " : " | ") + Write(r); }
      for (const std::string& r : Corners(e.a, true)) { s += (s.empty() ? "" : Tex() ? " \\\\ " : " | ") + r; }
      return Tex() ? "\\begin{bmatrix} " + s + " \\end{bmatrix}" : "[" + s + "]";
    }
    if (e.op == "abs") { return Tex() ? "\\left|" + Write(e.a[0]) + "\\right|" : "|" + Write(e.a[0]) + "|"; }
    if (e.op[0] == '\\') {  //a told command, as the user writes it: \dsum{i=0, n, 2i + 1}
      std::string s;
      //for (const Ex& x : e.a) { s += (s.empty() ? "" : ", ") + (x.op == "=" ? Write(x.a[0]) + "=" + Write(x.a[1]) : Write(x)); }
      if (HasFam(e.a)) { for (const std::string& x : Corners(e.a, false)) { s += (s.empty() ? "" : ", ") + x; } return e.op + "{" + s + "}"; }
      for (const Ex& x : e.a) { s += (s.empty() ? "" : ", ") + (x.op == "=" ? Write(x.a[0]) + "=" + Write(x.a[1]) : Write(x)); }
      return e.op + "{" + s + "}";
    }
    if (e.a.size() == 2) {  //a + b, a ⊕ b, a = b: what's on the right is grouped at the same binding (a − (b + c))
      int p = PrecOf(e);
      const Form* f = notation.Head(e.op);
      bool right = f && f->kind == "right";
      return In(e.a[0], right ? p + 1 : p) + " " + Sym(e.op) + " " + In(e.a[1], right ? p : p + 1);
    }
    std::string s;
    for (const Ex& x : e.a) { s += (s.empty() ? "" : ", ") + Write(x); }
    return e.op + "(" + s + ")";
  }
};
inline std::string WriteEx(const Ex& e, Style st) { MathWriter w{st}; return w.Write(e); }

/******************** TOLD NOTATIONS ***********************/
/* A notation told by its meaning: lhs = rhs, lhs a new symbol or command over letters (x ⊕ y, \dsum{x=a, N, f(x)}).
   lhs's letters are the pattern's (metas); a function letter applied to letters bound to a sum's index (f(x))
   matches any expression in that index. fold: written back the user's way (the meaning is a structure, a sum);
   an arithmetic definition (⊕) is only worked out */
struct UserForm { Ex lhs, rhs; std::set<std::string> metas; bool fold = false; };
inline std::vector<UserForm> userForms;  //refreshed from what's been told (Math::Forms)

inline void LettersOf(const Ex& e, std::set<std::string>& out) {
  //if (e.IsVar() || e.op == "of" || e.op == "Σ") { out.insert(e.name); }
  std::string base;
  std::vector<Ex> idx;
  if (Indexed(e, base, idx)) { out.insert(base); }  //a₁, aᵢ: a's parts are the pattern's
  else if (e.IsVar() || e.op == "of" || e.op == "Σ") { out.insert(e.name); }
  for (const Ex& x : e.a) { LettersOf(x, out); }
}
inline Ex SubstVar(const Ex& e, const std::string& v, const Ex& by) {
  if (e.IsVar()) { return e.name == v ? by : e; }
  if ((e.op == "Σ" || e.op == "fam") && e.name == v) { return e; }  //bound here
  Ex r = e;
  for (Ex& x : r.a) { x = SubstVar(x, v, by); }
  if (r.op == "sub") { return SubEx(r.name, r.a); }  //aᵢ, i = 1: a₁
  return r;
}
struct Binding {
  std::map<std::string, Ex> v;                                            //a letter => what it matched
  std::map<std::string, std::pair<std::vector<std::string>, Ex>> fn;     //a function letter => its parameters, body
  std::map<std::string, std::map<std::vector<long long>, Ex>> seq;        //an indexed letter => its parts by index: (a₁ … aₙ) matched (1 2 3)
  std::map<std::string, std::pair<std::vector<std::string>, Ex>> seqFn;  //... or its general part, in its indices: (a₁ … aₙ) matched (x₁ … xₘ)
  std::set<std::string> idx;  //the pattern's family indices here (aᵢ with i one: the general part)
  bool any = false;  //a law's plain letters match anything; a definition's only numbers (x ⊕ y on numbers)
  std::set<std::string> lits;     //letters that only take numerals (Data/algebra.txt: where c is a numeral)
  std::set<std::string> nonlits;  //... that never do (where a, b are not numerals)
};
//Is t a numeral: 3, 2.5, −4, 1/2 (Rewrite.h Lit, for matching)
inline bool NumeralEx(const Ex& t) {
  if (t.IsNum()) { return true; }
  return (t.op == "/" && t.a.size() == 2 && t.a[0].IsNum() && t.a[1].IsNum()) || (t.op == "neg" && t.a.size() == 1 && t.a[0].IsNum());
}
//Is op commutative and associative where t is (Rewrite.h IsBag): its operands then match in any order
inline std::function<bool(const std::string&, const Ex&)> bagOp;
/* Sizes that a match says are equal (the n of (a₁ … aₙ) + (b₁ … bₙ) is u's and v's size: they're one), for proofs
   about any structures of a kind (Algebra.h Generic): #u and #v are one size from then on */
inline std::map<std::string, std::string> sizeEq;
inline std::string SizeRep(std::string n) { while (sizeEq.contains(n) && sizeEq.at(n) != n) { n = sizeEq.at(n); } return n; }
inline bool SameSize(const Ex& a, const Ex& b) {
  if (a == b) { return true; }
  if (!a.IsVar() || !b.IsVar() || !a.name.starts_with("#") || !b.name.starts_with("#")) { return false; }
  std::string x = SizeRep(a.name), y = SizeRep(b.name);
  if (x != y) { sizeEq[y] = x; }
  return true;
}
//Can a pattern's letter stand for t? A letter of a told kind (u: a vector) for that kind; a law's for anything; a definition's for numbers
inline bool Fits(const std::string& meta, const Ex& t, const Binding& b) {
  std::string k = KindLetter(meta), tk = ExKind(t);
  if (!k.empty()) { return tk == k || tk.empty(); }
  return b.any || tk == "number" || meta.starts_with("#");
}
inline Ex Inst(const Ex& p, const std::set<std::string>& metas, const Binding& b);
inline bool MatchParts(const std::vector<Ex>& ps, const std::vector<Ex>& ts, const std::set<std::string>& metas, Binding& b);
inline Ex Rebind(const Ex& e, const std::string& from, const std::string& to);
inline bool Match(const Ex& p, const Ex& t, const std::set<std::string>& metas, Binding& b) {
  std::string base;
  std::vector<Ex> pi;
  if (Indexed(p, base, pi) && metas.contains(base)) {  //aᵢ: a part of what a stands for
    std::vector<long long> key;
    bool nums = true;
    for (const Ex& x : pi) { Ex y = FoldNum(x); if (y.IsNum()) { key.push_back(y.v); } else { nums = false; } }
    if (b.seqFn.contains(base)) { return Inst(p, metas, b) == t; }
    if (nums) {
      auto& m = b.seq[base];
      if (auto it = m.find(key); it != m.end()) { return it->second == t; }
      if (!b.any && !Fits(base, t, b)) { return false; }
      m[key] = t;
      return true;
    }
    std::vector<std::string> ps;
    for (const Ex& x : pi) { if (!x.IsVar() || !b.idx.contains(x.name)) { return false; } ps.push_back(x.name); }
    if (b.seq.contains(base)) { return false; }
    b.seqFn[base] = {ps, t};
    return true;
  }
  if (p.IsVar() && metas.contains(p.name)) {
    //if (auto it = b.v.find(p.name); it != b.v.end()) { return it->second == t; }
    if (auto it = b.v.find(p.name); it != b.v.end()) { return it->second == t || SameSize(it->second, t); }
    if (b.lits.contains(p.name) && !NumeralEx(t)) { return false; }
    if (b.nonlits.contains(p.name) && NumeralEx(t)) { return false; }
    if (!Fits(p.name, t, b)) { return false; }
    b.v[p.name] = t;
    return true;
  }
  if (HasFam(p.a) || HasFam(t.a)) {  //(a₁ … aₙ): parts of any number
    if (p.op != t.op || p.name != t.name) { return false; }
    return MatchParts(p.a, t.a, metas, b);
  }
  if (p.op == "of" && metas.contains(p.name)) {  //f(x): any expression in what x stands for
    if (b.fn.contains(p.name)) { return Inst(p, metas, b) == t; }
    std::vector<std::string> params;
    for (const Ex& x : p.a) {
      if (!x.IsVar() || !b.v.contains(x.name) || !b.v.at(x.name).IsVar()) { return false; }
      params.push_back(b.v.at(x.name).name);
    }
    b.fn[p.name] = {params, t};
    return true;
  }
  if (p.op != t.op || p.a.size() != t.a.size() || (p.IsNum() && p.v != t.v)) { return false; }
  if (p.op == "Σ") {  //the index first: bound to the other's
    if (metas.contains(p.name)) {
      if (b.v.contains(p.name) && !(b.v.at(p.name) == Ex::Var(t.name))) { return false; }
      b.v[p.name] = Ex::Var(t.name);
    }
    else if (p.name != t.name) { return false; }
  }
  else if (p.name != t.name && !(p.op == "of" && metas.contains(p.name))) { return false; }
  if (p.a.size() == 2 && (!b.lits.empty() || !b.nonlits.empty()) && p.op != "Σ" && bagOp && bagOp(p.op, t)) {  //x + c against 1 + n: operands in any order (only where a letter takes numerals: else the plain order, as the rules were written)
    Binding keep = b;
    if (Match(p.a[0], t.a[0], metas, b) && Match(p.a[1], t.a[1], metas, b)) { return true; }
    std::vector<Ex> xs;
    std::function<void(const Ex&)> ops = [&](const Ex& x) { if (x.op == t.op && x.a.size() == 2) { ops(x.a[0]); ops(x.a[1]); } else { xs.push_back(x); } };
    ops(t);
    for (size_t i = 0; i < xs.size(); i++) {  //one operand for one side, the rest for the other
      Ex rest;
      bool any = false;
      for (size_t k = 0; k < xs.size(); k++) { if (k != i) { rest = any ? Ex::Op(t.op, {rest, xs[k]}) : xs[k]; any = true; } }
      for (int s = 0; s < 2; s++) {
        b = keep;
        if (Match(p.a[s], xs[i], metas, b) && Match(p.a[1 - s], rest, metas, b)) { return true; }
      }
    }
    b = keep;
    return false;
  }
  for (size_t k = 0; k < p.a.size(); k++) { if (!Match(p.a[k], t.a[k], metas, b)) { return false; } }
  return true;
}
/* Parts against parts: a family against the parts there are (its end: their number; each part: the general one at
   its index), or against a family (its general part, the index renamed) */
inline bool MatchParts(const std::vector<Ex>& ps, const std::vector<Ex>& ts, const std::set<std::string>& metas, Binding& b) {
  if (ps.size() != 1 || ps[0].op != "fam") {
    if (ps.size() != ts.size()) { return false; }
    for (size_t k = 0; k < ps.size(); k++) { if (!Match(ps[k], ts[k], metas, b)) { return false; } }
    return true;
  }
  const Ex& f = ps[0];
  if (ts.size() == 1 && ts[0].op == "fam") {
    const Ex& g = ts[0];
    if (!Match(f.a[0], g.a[0], metas, b) || !Match(f.a[1], g.a[1], metas, b)) { return false; }
    bool had = b.idx.contains(f.name);
    b.idx.insert(f.name);
    Ex gb = g.a[2];
    if (g.name != f.name) {  //g's index named as f's; an index inside g already named so moves aside first (i => j over a j)
      std::set<std::string> used;
      LettersIn(gb, used);
      if (used.contains(f.name)) { gb = Rebind(gb, f.name, FreshIndex({gb, f.a[2], Ex::Var(f.name), Ex::Var(g.name)})); }
    }
    bool ok = Match(f.a[2], SubstVar(gb, g.name, Ex::Var(f.name)), metas, b);
    if (!had) { b.idx.erase(f.name); }
    return ok;
  }
  if (HasFam(ts)) { return false; }
  Ex lo = FoldNum(Inst(f.a[0], metas, b));
  if (!lo.IsNum() || !Match(f.a[1], Ex::Num(lo.v + ts.size() - 1), metas, b)) { return false; }
  for (size_t k = 0; k < ts.size(); k++) { if (!Match(FoldNum(SubstVar(f.a[2], f.name, Ex::Num(lo.v + k))), ts[k], metas, b)) { return false; } }
  return true;
}
//Indices bound in e (a family's, a sum's) named from renamed to: they mean the same, and from is free for another
inline Ex Rebind(const Ex& e, const std::string& from, const std::string& to) {
  Ex r = e;
  if ((r.op == "fam" || r.op == "Σ") && r.name == from) {
    r.name = to;
    r.a.back() = SubstVar(r.a.back(), from, Ex::Var(to));
  }
  for (Ex& x : r.a) { x = Rebind(x, from, to); }
  return r;
}
//Does e use an indexed letter whose parts were matched one by one (so a sum over it is its terms)?
inline bool UsesSeq(const Ex& e, const Binding& b) {
  std::string base;
  std::vector<Ex> idx;
  if (Indexed(e, base, idx) && b.seq.contains(base)) { return true; }
  for (const Ex& x : e.a) { if (UsesSeq(x, b)) { return true; } }
  return false;
}
inline Ex Inst(const Ex& p, const std::set<std::string>& metas, const Binding& b) {
  std::string base;
  std::vector<Ex> pi;
  if (Indexed(p, base, pi) && (b.seq.contains(base) || b.seqFn.contains(base))) {  //aᵢ: the part matched there
    std::vector<Ex> ii;
    for (const Ex& x : pi) { ii.push_back(FoldNum(Inst(x, metas, b))); }
    if (auto it = b.seqFn.find(base); it != b.seqFn.end()) {
      Ex r = it->second.second;
      std::map<std::string, Ex> to;
      for (size_t k = 0; k < it->second.first.size() && k < ii.size(); k++) { to[it->second.first[k]] = ii[k]; }
      for (auto& [v, x] : to) { r = SubstVar(r, v, Ex::Var("‹" + v + "›")); }  //at once: i => j and j => i don't step on each other
      for (auto& [v, x] : to) { r = SubstVar(r, "‹" + v + "›", x); }
      return FoldNum(r);
    }
    std::vector<long long> key;
    for (const Ex& x : ii) { if (!x.IsNum()) { return SubEx(base, ii); } key.push_back(x.v); }
    auto& m = b.seq.at(base);
    if (auto it = m.find(key); it != m.end()) { return it->second; }
    return SubEx(base, ii);
  }
  if (p.IsVar() && b.v.contains(p.name)) { return b.v.at(p.name); }
  if ((p.op == "Σ") && b.seq.size() && UsesSeq(p.a[2], b)) {  //a₁b₁ + … over parts matched one by one: the terms themselves
    Ex lo = FoldNum(Inst(p.a[0], metas, b)), hi = FoldNum(Inst(p.a[1], metas, b));
    if (lo.IsNum() && hi.IsNum() && hi.v >= lo.v && hi.v - lo.v < 10000) {
      Ex sum;
      for (long long k = lo.v; k <= hi.v; k++) {
        Ex term = Inst(FoldNum(SubstVar(p.a[2], p.name, Ex::Num(k))), metas, b);
        sum = k == lo.v ? term : Ex::Op("+", {sum, term});
      }
      return sum;
    }
  }
  if (p.op == "of" && b.fn.contains(p.name)) {
    auto& [params, body] = b.fn.at(p.name);
    Ex r = body;
    for (size_t k = 0; k < params.size() && k < p.a.size(); k++) { r = SubstVar(r, params[k], Inst(p.a[k], metas, b)); }
    return r;
  }
  Ex r = p;
  if (r.op == "Σ" && b.v.contains(r.name) && b.v.at(r.name).IsVar()) { r.name = b.v.at(r.name).name; }
  else if ((r.op == "Σ" || r.op == "fam") && r.a.size() == 3) {  //the pattern's own index: renamed if what's put in uses its letter (k[a_{ij}] in [Σ_j a_{ij}b_{jk}]: k isn't the column)
    std::set<std::string> in;
    for (auto& [m, x] : b.v) { LettersIn(x, in); }
    for (auto& [m, f] : b.fn) { std::set<std::string> l; LettersIn(f.second, l); for (const std::string& q : f.first) { l.erase(q); } in.insert(l.begin(), l.end()); }
    for (auto& [m, f] : b.seqFn) { std::set<std::string> l; LettersIn(f.second, l); for (const std::string& q : f.first) { l.erase(q); } in.insert(l.begin(), l.end()); }
    if (in.contains(r.name)) {
      std::string to = r.name;
      while (in.contains(to)) { to += "′"; }
      r.a[2] = SubstVar(r.a[2], r.name, Ex::Var(to));
      r.name = to;
    }
  }
  //for (Ex& x : r.a) { x = Inst(x, metas, b); }
  if (r.op == "fam") {  //a family's ends first: whole numbers make it its parts (in its container: Unfamily)
    r.a[0] = FoldNum(Inst(r.a[0], metas, b));
    r.a[1] = FoldNum(Inst(r.a[1], metas, b));
    if (r.a[0].IsNum() && r.a[1].IsNum() && b.seq.size()) {
      Ex g = Ex::Op("famparts", {});
      for (long long k = r.a[0].v; k <= r.a[1].v && k - r.a[0].v < 10000; k++) { g.a.push_back(Inst(FoldNum(SubstVar(r.a[2], r.name, Ex::Num(k))), metas, b)); }
      return g;
    }
    r.a[2] = Inst(r.a[2], metas, b);
    return r;
  }
  std::vector<Ex> parts;
  for (const Ex& x : r.a) {
    Ex y = Inst(x, metas, b);
    if (y.op == "famparts") { for (Ex& z : y.a) { parts.push_back(z); } } else { parts.push_back(y); }
  }
  r.a = parts;
  if (r.op == "sub") { return SubEx(r.name, r.a); }
  return r;
}
//e written the user's way where a told notation's meaning has its shape (a sum => \dsum{i=1, n, i})
inline Ex Fold(const Ex& e) {
  Ex r = e;
  for (Ex& x : r.a) { x = Fold(x); }
  for (const UserForm& f : userForms) {
    if (!f.fold) { continue; }
    Binding b;
    if (Match(f.rhs, r, f.metas, b)) { return Inst(f.lhs, f.metas, b); }
  }
  return r;
}
//A told symbol or command worked out by its definition (a ⊕ b => a + b + 1); false if it wasn't told
inline bool Expand(const Ex& e, Ex& out) {
  for (const UserForm& f : userForms) {
    //if (f.lhs.op != e.op || f.lhs.a.size() != e.a.size()) { continue; }
    if (f.lhs.op != e.op || f.lhs.name != e.name || (f.lhs.a.size() != e.a.size() && !HasFam(f.lhs.a))) { continue; }
    Binding b;
    if (Match(f.lhs, e, f.metas, b)) {
      out = Inst(f.rhs, f.metas, b);
      if (std::getenv("TAI_TRACE")) {  //FOR TESTING
        std::cerr << "expand " << WriteEx(e, Style::Ascii) << " => " << WriteEx(out, Style::Ascii) << "\n";
        for (auto& [m, x] : b.v) { std::cerr << "   v " << m << " = " << WriteEx(x, Style::Ascii) << "\n"; }
        for (auto& [m, x] : b.seqFn) { std::cerr << "   seqFn " << m << "("; for (auto& q : x.first) std::cerr << q << ","; std::cerr << ") = " << WriteEx(x.second, Style::Ascii) << "\n"; }
      }
      return true;
    }
  }
  return false;
}
