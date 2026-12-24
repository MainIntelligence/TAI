#pragma once
#include "Choice.h"

/******************** PARTS OF A WORD ***********************/
/* A verb may be a small clause itself: Swahili a-li-ki-soma, he did it read; who does it, when and what to each have a part,
   and so there are thousands of forms, few of them ever heard. As a sentence is composed of words, such a word is of parts:
   what's left of it always is its stem, and what's before and after is cut in parts that each go by few things. Which order
   they come in is found by trying: the likeliest to say most forms heard with the fewest different parts. Then how each is
   said is a Choice (na, but li if PAST), so what it's not to hold for all is said by its conditions: hu- whoever does it,
   ku- of one verb. Used only where nearly all that was heard comes out right so (Forms.h, a kind of word with too many
   forms to know each).
   In Inuktitut the whole clause is in it: taku-lauq-nngit-t-ara, see did not I it. There who and whom are one part (A),
   what's wanted (V: -juma-) and not (N) have parts of their own, and a part may be said by the letter before it: a link (L),
   j after a vowel and t after another (taku-j-uq, sini-k-t-uq), q or p or v when asked */
struct Parts {
  using Str = std::u32string;
  struct Item { uint32_t word = 0; Str s; Feats at; int n = 1; Str left, right; bool cut = false; };
  std::map<uint32_t, Str> stem;
  std::vector<Choice> before, after;
  std::set<uint32_t> odd;  //words not made so: each of their forms is its own
  bool on = false;
  std::string who;  //the orders chosen, before and after the stem: A in one, who and whom are one part
  float right = 0;  //of the forms heard, how many come out right
  static constexpr float RIGHT = 0.93f, MISS = 8, ENTRY = 6, SLOT = 40, MOST_OF = 0.6f;  //bits a form wrong costs, and each part known
  static constexpr int WORDS = 4, ROUNDS = 4;

  static Str To(const std::string& s) {
    Str out;
    for (size_t i = 0; i < s.size();) {
      const unsigned char c = s[i];
      const int n = c < 0x80 ? 1 : c < 0xE0 ? 2 : c < 0xF0 ? 3 : 4;
      char32_t v = n == 1 ? c : c & (0xFF >> (n + 1));
      for (int k = 1; k < n && i + k < s.size(); k++) { v = v << 6 | ((unsigned char)s[i + k] & 0x3F); }
      out += v;
      i += n;
    }
    return out;
  }
  static std::string From(const Str& s) {
    std::string out;
    for (char32_t c : s) {
      if (c < 0x80) { out += (char)c; }
      else if (c < 0x800) { out += {(char)(0xC0 | c >> 6), (char)(0x80 | (c & 0x3F))}; }
      else if (c < 0x10000) { out += {(char)(0xE0 | c >> 12), (char)(0x80 | (c >> 6 & 0x3F)), (char)(0x80 | (c & 0x3F))}; }
      else { out += {(char)(0xF0 | c >> 18), (char)(0x80 | (c >> 12 & 0x3F)), (char)(0x80 | (c >> 6 & 0x3F)), (char)(0x80 | (c & 0x3F))}; }
    }
    return out;
  }
  static const std::string& Of(const Feats& f, const std::string& k) { return Choice::Of(f, k); }

  /******************** THE STEM ***********************/
  //The longest that nearly all of a word's forms have
  static Str Common(const std::vector<const Item*>& of) {
    std::map<Str, int> n;
    int all = 0;
    std::set<Str> seen;
    for (const Item* i : of) {  //each form once: nunue, hanunui are few beside the others, but as good
      if (!seen.insert(i->s).second) { continue; }
      all++;
      std::set<Str> in;
      for (size_t a = 0; a < i->s.size(); a++) { for (size_t k = 1; a + k <= i->s.size(); k++) { in.insert(i->s.substr(a, k)); } }
      for (const Str& x : in) { n[x]++; }
    }
    Str best;
    for (auto& [x, k] : n) { if (k == all && x.size() > best.size()) { best = x; } }  //all: nunue is one of few, and tells that nunua's a is no stem's
    if (best.empty()) { for (auto& [x, k] : n) { if (k * 12 >= all * 11 && x.size() > best.size()) { best = x; } } }
    return best;
  }
  static void Cut(Item& i, const Str& st) {
    const size_t at = st.empty() ? Str::npos : i.s.rfind(st);
    i.cut = at != Str::npos;
    if (i.cut) { i.left = i.s.substr(0, at); i.right = i.s.substr(at + st.size()); }
  }

  /******************** THE PARTS ***********************/
  using Key = std::pair<std::string, std::string>;
  static const std::u32string& Vowels() { static const std::u32string v = U"aeiouyàâäáãåæèéêëìíîïòóôöõœùúûüıāēīōū"; return v; }
  static std::string Letter(char32_t c) { return !c ? "" : Vowels().contains(c) ? "vowel" : From(Str(1, c)); }  //what a part after it goes by
  static Key KeyOf(const Feats& f, char what, char32_t by = 0) {  //who and when may each be otherwise in a not
    if (what == 'A') { return {Of(f, "@S") + "/" + Of(f, "@O"), Of(f, "@M")}; }  //takujara: I and it, one part
    if (what == 'V') { return {Of(f, "@V"), ""}; }
    if (what == 'N') { return {Of(f, "@N"), ""}; }
    if (what == 'L') { return {Letter(by), Of(f, "@M")}; }
    return what == 'S' ? Key{Of(f, "@S"), Of(f, "@N")} : what == 'T' ? Key{Of(f, "@T"), Of(f, "@N")} : Key{Of(f, "@O"), Of(f, "@I")};
  }
  using Table = std::vector<std::map<Key, Str>>;
  //Item's side, taking off all parts but the kth: what the kth would be, if the others fit
  static bool Left(const Str& s, const std::vector<Str>& parts, size_t k, Str& out) {
    size_t a = 0, b = s.size();
    for (size_t i = 0; i < k; i++) { if (s.compare(a, parts[i].size(), parts[i])) { return false; } a += parts[i].size(); }
    for (size_t i = parts.size(); --i > k;) { const size_t z = parts[i].size(); if (b < a + z || s.compare(b - z, z, parts[i])) { return false; } b -= z; }
    if (a > b) { return false; }
    out = s.substr(a, b - a);
    return true;
  }
  static Str Edge(const std::map<Str, int>& of, bool front, float most = MOST_OF) {  //the longest that most begin (end) with
    std::map<Str, int> n;
    int all = 0;
    for (auto& [s, k] : of) { all += k; for (size_t z = 0; z <= s.size(); z++) { n[front ? s.substr(0, z) : s.substr(s.size() - z)] += k; } }
    Str best;
    for (auto& [s, k] : n) { if (k > all * most && s.size() > best.size()) { best = s; } }
    return best;
  }
  static float Try(const std::vector<Item>& items, bool side, const std::string& order, Table& t) {  //side: after the stem
    const size_t K = order.size();
    t.assign(K, {});
    auto str = [&](const Item& i) -> const Str& { return side ? i.right : i.left; };
    const bool link = order.contains('L');
    auto last = [&](const Item& i, const Str& s, size_t a) -> char32_t { return a ? s[a - 1] : !side || i.s.size() == i.right.size() + i.left.size() ? 0 : i.s[i.s.size() - i.right.size() - 1]; };  //the letter before
    for (size_t k : {size_t(0), K - 1}) {
      if (k >= K || (k == 0 && K == 1)) { continue; }
      std::map<Key, std::map<Str, int>> by;
      for (const Item& i : items) { if (i.cut) { by[KeyOf(i.at, order[k])][str(i)] += i.n; } }
      for (auto& [key, of] : by) { t[k][key] = Edge(of, k == 0, link ? 0.95f : MOST_OF); }
    }
    std::vector<Str> parts(K);
    auto fill = [&](const Item& i) {
      char32_t by = last(i, {}, 0);
      for (size_t k = 0; k < K; k++) { auto it = t[k].find(KeyOf(i.at, order[k], by)); parts[k] = it == t[k].end() ? Str() : it->second; if (!parts[k].empty()) { by = parts[k].back(); } }
    };
    auto before = [&](const Item& i, size_t k) { for (size_t j = k; j-- > 0;) { if (!parts[j].empty()) { return parts[j].back(); } } return last(i, {}, 0); };
    for (int r = 0; r < ROUNDS; r++) {
      for (size_t j = 0; j < K; j++) {
        const size_t k = K > 2 ? (j + 1) % K : j;  //the middle first: nothing's known of it yet
        std::map<Key, std::map<Str, int>> by;
        for (const Item& i : items) { Str x; if (i.cut) { fill(i); if (Left(str(i), parts, k, x)) { by[KeyOf(i.at, order[k], before(i, k))][x] += i.n; } } }
        for (auto& [key, of] : by) { t[k][key] = std::ranges::max_element(of, {}, [](const auto& p) { return p.second; })->first; }
      }
    }
    float cost = SLOT * K;
    for (const Item& i : items) { if (i.cut) { fill(i); Str x; for (const Str& p : parts) { x += p; } cost += x == str(i) ? 0 : MISS; } }
    for (auto& m : t) { for (auto& [key, s] : m) { cost += ENTRY * !s.empty(); } }
    return cost;
  }
  //What a part goes by: who, whom, when, not; the letter by it (m-soma, mw-ona) and, of a word like no other, the word
  static Feats Ways(const Feats& f, uint32_t w, const Str& st, bool side) {
    Feats o;
    for (const char* k : {"@S", "@O", "@I", "@T", "@N", "@R", "@M", "@V"}) { if (const std::string& v = Of(f, k); !v.empty()) { o[k] = v; } }
    for (const char* k : {"@O", "@I"}) { if (!Of(f, k).empty()) { o[std::string(k) + " any"] = "is there"; } }  //whoever that is: kisome, inunue
    if (!st.empty()) { Beside(o, side ? st.back() : st.front(), side); }
    if (w) { o["w"] = std::to_string(w); }
    return o;
  }
  static void Beside(Feats& f, char32_t c, bool side) {  //what's by it: a vowel or not; before it, which letter
    f["by"] = Vowels().contains(c) ? "vowel" : "other";
    if (side) { f["lt"] = Vowels().contains(c) ? "" : From(Str(1, c)); }
  }
  std::vector<Str> Said(const std::vector<Choice>& cs, Feats f, bool side) const {  //after the stem each may go by the last letter said
    std::vector<Str> out;
    for (const Choice& c : cs) { out.push_back(To(c.Most(f))); if (side && !out.back().empty()) { Beside(f, out.back().back(), side); } }
    return out;
  }
  /* A form cut anew in as many parts, all at once: each as it's thought to be there, or one heard elsewhere in its place
     (the oftener the likelier), or a new one, the shorter the likelier. So hu- (reads, whoever does) can take the place
     of who and leave when empty, though either change alone makes nothing right */
  using Heard = std::vector<std::map<Str, int>>;
  static constexpr float AS_THOUGHT = 0.7f, NEW = 6, LETTER = 2;  //bits
  static std::vector<Str> Recut(const Str& s, const std::vector<Str>& think, const Heard& heard, int all) {
    const size_t K = think.size(), n = s.size();
    std::vector<std::vector<float>> least(K + 1, std::vector<float>(n + 1, 1e9f));
    std::vector<std::vector<size_t>> from(K + 1, std::vector<size_t>(n + 1, 0));
    least[0][0] = 0;
    for (size_t k = 0; k < K; k++) {
      for (size_t a = 0; a <= n; a++) {
        if (least[k][a] >= 1e9f) { continue; }
        for (size_t b = a; b <= n; b++) {
          const Str x = s.substr(a, b - a);
          auto h = heard[k].find(x);
          float c = x == think[k] ? AS_THOUGHT : 1 + (h == heard[k].end() ? NEW + LETTER * x.size() : std::min(NEW, std::log2((float)all / h->second)));
          if (least[k][a] + c < least[k + 1][b]) { least[k + 1][b] = least[k][a] + c; from[k + 1][b] = a; }
        }
      }
    }
    std::vector<Str> out(K);
    for (size_t k = K, b = n; k-- > 0;) { const size_t a = from[k + 1][b]; out[k] = s.substr(a, b - a); b = a; }
    return out;
  }
  int Rights(const std::vector<Item>& items, bool side) const {
    int ok = 0;
    for (const Item& i : items) {
      if (!i.cut) { continue; }
      Str x;
      for (const Str& p : Said(side ? after : before, Ways(i.at, i.word, stem.at(i.word), side), side)) { x += p; }
      ok += x == (side ? i.right : i.left) ? i.n : 0;
    }
    return ok;
  }
  static constexpr size_t CLEAR = 3;  //a stem so long is likely cut right
  void Refine(const std::vector<Item>& items, bool side, bool clear = false) {  //clear: by those stems only, no word having its own way
    std::vector<Choice>& cs = side ? after : before;
    if (cs.empty()) { return; }
    std::vector<Choice> best = cs;
    int most = Rights(items, side);
    for (int r = 0; r < ROUNDS; r++) {
      Heard heard(cs.size());
      int all = 0;
      std::vector<std::vector<Str>> think;
      for (const Item& i : items) {
        const bool use = i.cut && (!clear || stem[i.word].size() >= CLEAR);
        think.push_back(use ? Said(cs, clear ? Ways(i.at, 0, {}, side) : Ways(i.at, i.word, stem[i.word], side), side) : std::vector<Str>());
        if (use) { all++; for (size_t k = 0; k < cs.size(); k++) { heard[k][think.back()[k]]++; } }
      }
      std::vector<Choice> next(cs.size());
      for (size_t n = 0; n < items.size(); n++) {
        const Item& i = items[n];
        if (think[n].empty()) { continue; }
        Feats f = clear ? Ways(i.at, 0, {}, side) : Ways(i.at, i.word, stem[i.word], side);
        const std::vector<Str> is = Recut(side ? i.right : i.left, think[n], heard, all);
        for (size_t k = 0; k < cs.size(); k++) { for (int m = 0; m < std::min(i.n, 3); m++) { next[k].seen.push_back({f, From(is[k])}); } if (side && !is[k].empty()) { Beside(f, is[k].back(), side); } }
      }
      for (Choice& c : next) { c.Fit(); }
      cs = next;
      if (int ok = Rights(items, side); ok > most) { most = ok; best = cs; }
    }
    cs = best;
  }
  //Of a word's stems it might have, how well the parts known go with one: a form all right 2, but for one part 1
  int Suits(const std::vector<Item*>& of, const Str& st) const {
    int n = 0;
    for (const Item* i : of) {
      Item x = *i;
      Cut(x, st);
      if (!x.cut) { continue; }
      int off = 0;
      for (bool side : {false, true}) {
        const std::vector<Str> ps = Said(side ? after : before, Ways(i->at, i->word, st, side), side);
        const Str& s = side ? x.right : x.left;
        Str all, y;
        for (const Str& p : ps) { all += p; }
        if (all == s) { continue; }
        bool one = false;
        for (size_t k = 0; k < ps.size(); k++) { one = one || Left(s, ps, k, y); }
        off += one ? 1 : 2;
      }
      n += off == 0 ? 2 : off == 1;
    }
    return n;
  }
  void Learn(std::vector<Item> items) {
    on = false;
    who.clear();
    odd.clear();
    right = 0;
    stem.clear();
    before.clear();
    after.clear();
    std::map<uint32_t, std::vector<Item*>> of;
    for (Item& i : items) { of[i.word].push_back(&i); }
    if ((int)of.size() < WORDS) { return; }
    for (auto& [w, is] : of) {
      stem[w] = Common({is.begin(), is.end()});
      for (Item* i : is) { Cut(*i, stem[w]); }
    }
    for (bool side : {false, true}) {
      float least = 1e9f;
      Table top;
      std::string best;
      for (const char* o : {"", "S", "T", "O", "ST", "TS", "SO", "OS", "TO", "OT", "STO", "SOT", "TSO", "TOS", "OST", "OTS", "LA", "TLA", "TNLA", "VTLA", "VTNLA"}) {
        if (!side && std::string(o).contains('L')) { continue; }  //PROBLEM: a link before the stem would go by the letter after it
        Table t;
        std::vector<Item> known;  //short stems may be cut wrong
        for (const Item& i : items) { if (stem[i.word].size() > 1) { known.push_back(i); } }
        if (float c = Try(known, side, o, t); c < least) { least = c; top = t; best = o; }
      }
      std::vector<Choice>& cs = side ? after : before;
      who += best + "|";
      cs.assign(best.size(), {});
      for (size_t k = 0; k < best.size(); k++) {
        for (const Item& i : items) {
          if (!i.cut || stem[i.word].size() < CLEAR) { continue; }
          std::vector<Str> parts;
          char32_t by = side ? stem[i.word].back() : 0;
          Feats f = Ways(i.at, 0, {}, side);
          for (size_t j = 0; j < best.size(); j++) {
            auto it = top[j].find(KeyOf(i.at, best[j], by));
            parts.push_back(it == top[j].end() ? Str() : it->second);
            if (!parts[j].empty()) { by = parts[j].back(); if (side && j < k) { Beside(f, by, side); } }
          }
          Str x;
          if (Left(side ? i.right : i.left, parts, k, x)) { cs[k].seen.push_back({f, From(x)}); }
        }
        cs[k].Fit();
      }
      Refine(items, side, true);
    }
    //Each word's stem as what clear ones' parts leave of it: l of kula, alila, hali; lal of analala
    for (auto& [w, is] : of) {
      std::set<Str> may;
      for (const Item* i : is) { for (size_t a = 0; a < i->s.size(); a++) { for (size_t k = 1; k <= 8 && a + k <= i->s.size(); k++) { may.insert(i->s.substr(a, k)); } } }
      std::set<Str> forms;
      for (const Item* i : is) { forms.insert(i->s); }
      std::erase_if(may, [&](const Str& x) { return std::ranges::count_if(forms, [&](const Str& f) { return f.contains(x); }) * 12 < (long)forms.size() * 11; });  //in nearly all: p of alimpa, aliwapa, not mp
      Str best = stem[w];
      int most = Suits(is, best);
      for (const Str& s : may) { if (int n = Suits(is, s); n > most || (n == most && s.size() > best.size() && best.size() < CLEAR)) { most = n; best = s; } }
      stem[w] = best;
      for (Item* i : is) { Cut(*i, best); }
    }
    Refine(items, false);
    Refine(items, true);
    int all = 0, ok = 0;
    odd.clear();
    for (auto& [w, is] : of) {  //to be: ni, yuko, alikuwa
      int n = 0, y = 0;
      for (const Item* i : is) { n += i->n; y += Form(w, i->at) == i->s ? i->n : 0; }
      if (y * 3 < n * 2) { odd.insert(w); } else { all += n; ok += y; }
    }
    if ((int)(of.size() - odd.size()) < WORDS || odd.size() * 3 > of.size()) { return; }
    right = all ? (float)ok / all : 0;
    on = right >= RIGHT;
    for (Choice* c : All()) { c->seen.clear(); }
  }
  std::vector<Choice*> All() { std::vector<Choice*> out; for (Choice& c : before) { out.push_back(&c); } for (Choice& c : after) { out.push_back(&c); } return out; }
  Str Form(uint32_t w, const Feats& f) const {
    auto st = stem.find(w);
    if (st == stem.end()) { return {}; }
    Str s;
    for (const Str& p : Said(before, Ways(f, w, st->second, false), false)) { s += p; }
    s += st->second;
    for (const Str& p : Said(after, Ways(f, w, st->second, true), true)) { s += p; }
    return s;
  }
  void Lines(std::vector<std::string>& out) const {  //in words: part 1: a; wa if ...
    static const std::map<std::string, std::string> names = {{"@S", "who"}, {"@O", "whom"}, {"@I", "to whom"}, {"@T", "when"}, {"@N", "neg"}, {"@R", "inrel"}, {"@M", "asked"}, {"@V", "inside"}, {"lt", "after"}, {"by", "beside a"}};
    std::string s;
    for (auto& [w, x] : stem) { s += " " + From(x); }
    out.push_back("  made of parts, " + std::to_string(before.size()) + " before the stem and " + std::to_string(after.size()) + " after (" + std::to_string((int)(right * 100)) + "% of those heard come out right); stems:" + s);
    int k = 0;
    for (const std::vector<Choice>* cs : {&before, &after}) {
      for (const Choice& c : *cs) {
        std::vector<std::string> ls;
        c.Lines(ls, "  part " + std::to_string(++k));
        for (std::string& l : ls) { for (auto& [a, b] : names) { for (size_t p; (p = l.find(a + " ")) != std::string::npos && a[0] == '@';) { l.replace(p, a.size(), b); } } out.push_back(l); }
      }
    }
  }
};
