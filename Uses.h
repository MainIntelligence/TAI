#pragma once
#include "Define.h"

/******************** WHAT WAS HEARD WITH WHAT ***********************/
/* From a meaning, what stood in each place of each word (Tree.h LEARNED EXPECTATIONS): ate(the(dog), an(apple*)) is eating heard with
   a dog in its first place and an apple in its second; with(hit(he, it), a(stick)) hitting with a stick; big(dog) and the dog is big,
   big said of a dog; of(a(period*), time) a period of time.
     What a thing is, when all that's heard is a word: a pronoun stands for what it refers to (he: an animal, the dictionary's refers;
     I, you: a person), or for itself (it rains); a word it doesn't know, what someone who looks it up would find (kinds); a word of
     several meanings is shared out among them, by how well each goes with what's been heard there before (Share), a little to each at
     first, more surely as more's heard. A name is a person, if kinds says so; else nothing's known, and nothing's counted
       PROBLEM: the verb's own meanings aren't shared out: it's the one the reading took */
struct Heard2 {
  uint32_t head = 0;             //the concept something stood beside
  uint32_t at = 0;               //Company: which place
  std::vector<uint32_t> kinds;   //what stood there: one of these
};
struct Heardof {
  std::function<std::vector<uint32_t>(const std::string&)> kinds;  //a word the tree doesn't know: the nearest concepts it does
  std::vector<Heard2> got;
  std::function<bool(uint32_t)> special;  //a concept that's its word only among its own kind (the period that's a mark in programs): not what's usually meant by it
  uint32_t as = 0;                       //its word means this here: an example of one meaning (great@magnitude: five is greater than three)
  bool Same(uint32_t n) const { return as && n != as && tree.BranchNode(n) == tree.BranchNode(as) && std::ranges::any_of(tree.senses, [&](const Sense& s) { return s.live && s.node == n && std::ranges::any_of(tree.senses, [&](const Sense& o) { return o.live && o.node == as && o.sym == s.sym && o.lang == s.lang; }); }); }
  bool unsaid = false;  //in a command, till its verb

  static std::string Tag(uint32_t t) { const Term x = terms.Get(t); return x.k == TK::Sym && !x.s ? syms.Name(x.v) : ""; }
  static uint32_t Concept(uint32_t t) { const Term x = terms.Get(t); return x.k == TK::Sym ? Context::NodeOf(x.s) : 0; }
  static bool Prep(uint32_t b) { return b == CORE(preposition) || b == CORE(adverb); }  //down the road: an adverb's too
  //Every thing a noun phrase is of: the dog, my old dog, two dogs, a dog and a cat, a dog in the garden
  void Things(uint32_t t, std::vector<std::vector<uint32_t>>& out) const {
    if (Parser::Numeric(t)) { std::string err; if (const uint32_t n = tree.Find("number@thing", err)) { out.push_back({n}); } return; }
    const Term x = terms.Get(t);
    if (x.k == TK::Lam) { Things(x.args[0], out); return; }
    if (x.k == TK::Sym) {
      if (const uint32_t n = Context::NodeOf(x.s)) {
        const uint32_t b = tree.BranchNode(n);
        if (b == CORE(noun)) {
          std::vector<uint32_t> ks;
          for (uint32_t s : tree.WordSenses(tree.Spell(x.s), language)) { const uint32_t k = tree.senses[s].node; if (tree.BranchNode(k) == b && std::ranges::find(ks, k) == ks.end()) { ks.push_back(k); } }
          if (ks.empty()) { ks.push_back(n); }
          if (special && kinds && std::ranges::any_of(ks, [&](uint32_t k) { return k != as && special(k); })) { ks = kinds(tree.Spell(x.s)); if (ks.empty()) { return; } }
          out.push_back(ks);
        } else if (b == CORE(pronoun)) {
          std::string err;
          if (n == CORE(me) || n == CORE(you)) { out.push_back({CORE(person)}); return; }
          if (const Prop* p = tree.PropOf(n, "refers")) { if (const uint32_t k = p->words.empty() ? 0 : tree.Find(p->words[0], err)) { out.push_back({k}); } return; }
          if (tree.PropOf(n, "describes")) { out.push_back({n}); }  //it
        }
        return;
      }
      std::string w = syms.Name(x.v);
      if (!w.ends_with("*") || !kinds) { return; }
      while (w.ends_with("*")) { w.pop_back(); }
      if (const std::vector<uint32_t> ks = kinds(w); !ks.empty()) { out.push_back(ks); }
      return;
    }
    if (x.k != TK::App || x.args.size() < 2) { return; }
    const uint32_t h = Concept(x.args[0]), b = h ? tree.BranchNode(h) : 0;
    const std::string tag = Tag(x.args[0]);
    if (b == CORE(conjunction)) { for (size_t i = 1; i < x.args.size(); i++) { Things(x.args[i], out); } return; }
    if (Prep(b) && x.args.size() == 3) { Things(x.args[1], out); return; }
    if (b == CORE(action) || (x.args.size() > 2 && tag != "APPOS")) { return; }  //what someone did: no thing
    if (!tag.empty() && tag != "PLURAL" && tag != "APPOS" && !tag.ends_with("*")) { return; }
    if (tag == "APPOS") { Things(x.args[1], out); return; }
    Things(x.args.back(), out);
  }
  void Add(uint32_t head, uint32_t at, uint32_t t) {
    std::vector<std::vector<uint32_t>> ts;
    Things(t, ts);
    if (Same(head)) { head = as; }
    if (special && head != as && special(head)) { return; }
    for (std::vector<uint32_t>& k : ts) { if (std::ranges::find(k, as) != k.end()) { k = {as}; } got.push_back({head, at, k}); }
  }
  //The verb of a clause, under its tense and what's said of it: PAST(with(hit(he, it), ...)): hitting
  static uint32_t Doing(uint32_t t) {
    const Term x = terms.Get(t);
    if (x.k != TK::App) { return 0; }
    const uint32_t h = Concept(x.args[0]), b = h ? tree.BranchNode(h) : 0;
    if (b == CORE(action)) { return h; }
    if (x.args.size() == 2 && (!Tag(x.args[0]).empty() || b == CORE(adverb))) { return Tag(x.args[0]).ends_with("*") ? 0 : Doing(x.args[1]); }
    return Prep(b) ? Doing(x.args[1]) : 0;
  }
  void Look(uint32_t t) {
    const Term x = terms.Get(t);
    if (x.k == TK::Lam) { Look(x.args[0]); return; }
    if (x.k != TK::App) { return; }
    const uint32_t h = Concept(x.args[0]), b = h ? tree.BranchNode(h) : 0;
    const bool told = std::exchange(unsaid, false), in = Tag(x.args[0]) == "COMMAND" || (told && b != CORE(action));
    for (uint32_t a : x.args) { unsaid = in; Look(a); }
    unsaid = false;
    if (b == CORE(action)) {
      uint32_t q = h == CORE(being) && x.args.size() == 3 ? x.args[2] : 0, other = 0;
      if (const Term c = terms.Get(q); q && c.k == TK::App && c.args.size() == 3 && Concept(c.args[0]) == CORE(than)) { q = c.args[1]; other = c.args[2]; }  //five is greater than three: both are great, more or less
      const uint32_t adj = q ? Parser::AdjSense(q) : 0;
      if (adj) { Add(Context::NodeOf(adj), 0, x.args[1]); if (other) { Add(Context::NodeOf(adj), 0, other); } return; }
      if (h == CORE(being)) { return; }  //what's what: anything
      const bool you = told && Concept(x.args[1]) == CORE(you);  //a command's you wasn't said
      for (size_t i = you ? 2 : 1; i < x.args.size() && i <= 3; i++) { Add(h, (uint32_t)i - 1, x.args[i]); }
      //hit the ball with a bat, read as a ball with a bat: as likely how it was hit, so counted of the hitting too (what a verb is really done with adds up)
      if (x.args.size() > 2) {
        for (Term o = terms.Get(x.args.back()); o.k == TK::App && o.args.size() == 3; o = terms.Get(o.args[1])) {
          const uint32_t p = Concept(o.args[0]);
          if (!p || !Prep(tree.BranchNode(p)) || p == CORE(of)) { break; }
          Add(h, Company::BY + p, o.args[2]);
        }
      }
      return;
    }
    if (const uint32_t adj = x.args.size() == 2 ? Parser::AdjSense(x.args[0]) : 0) { Add(Context::NodeOf(adj), 0, x.args[1]); return; }
    if (Prep(b) && x.args.size() == 3) {
      Add(h, 1, x.args[2]);
      if (const uint32_t v = Doing(x.args[1])) { Add(v, Company::BY + h, x.args[2]); return; }
      std::vector<std::vector<uint32_t>> ts;
      Things(x.args[1], ts);
      if (ts.size() == 1 && ts[0].size() == 1 && Known(x.args[1])) { Add(ts[0][0], Company::BY + h, x.args[2]); }  //a period of time
    }
  }
  /* What a thing was spoken of with: the other things, doings and qualities of the same sentence (we hit the ball with a bat), for
     which topics go together. Of a thing only when there's no doubt which it is */
  void Beside(uint32_t t) {
    std::vector<std::vector<uint32_t>> all;
    std::function<void(uint32_t)> walk = [&](uint32_t y) {
      const Term x = terms.Get(y);
      for (uint32_t a : x.args) { walk(a); }
      const uint32_t n = x.k == TK::Sym ? Context::NodeOf(x.s) : 0, b = n ? tree.BranchNode(n) : 0;
      if (!n || (b != CORE(noun) && b != CORE(action) && b != CORE(adjective)) || tree.nodes[n].parent == b || n == CORE(being)) { return; }
      if (b == CORE(noun)) { Things(y, all); return; }
      all.push_back({n});
    };
    walk(t);
    for (std::vector<uint32_t>& k : all) { if (as && std::ranges::find(k, as) != k.end()) { k = {as}; } }
    std::ranges::sort(all);
    all.erase(std::unique(all.begin(), all.end()), all.end());
    for (const auto& h : all) {
      if (h.size() != 1 || (special && h[0] != as && special(h[0])) || tree.BranchNode(h[0]) != CORE(noun)) { continue; }
      for (const auto& k : all) { if (std::ranges::find(k, h[0]) == k.end()) { got.push_back({h[0], Company::WITH, k}); } }
    }
  }
  //Is what t is of a word the tree has, not only the kind of thing it is?
  static bool Known(uint32_t t) { const uint32_t s = ArgSense(t); return s && tree.BranchNode(tree.senses[s].node) == CORE(noun); }

  /******************** COUNTING ***********************/
  //One thing heard, shared out among what it may be
  static void Share(const Heard2& h, std::vector<std::pair<uint32_t, float>>& out) {
    out.clear();
    if (h.kinds.size() == 1) { out.push_back({h.kinds[0], 1}); return; }
    std::map<uint32_t, float> m;
    tree.HeardAt(h.head, h.at, m);
    float all = 0;
    for (uint32_t k : h.kinds) { const float w = 0.05f + tree.Goes(m, h.at, k); out.push_back({k, w}); all += w; }
    for (auto& [k, w] : out) { w /= all; }
  }
  //What's been collected, counted: what each concept in it expects now
  void Count(float times = 1) {
    std::set<uint32_t> heads;
    std::vector<std::pair<uint32_t, float>> ws;
    for (const Heard2& h : got) { Share(h, ws); for (auto& [k, w] : ws) { if (w > 0.02f) { tree.Hear(h.head, h.at, k, w * times); } } heads.insert(h.head); }
    for (uint32_t h : heads) {
      tree.Relearn(h);
      for (uint32_t a = tree.nodes[h].parent; a && tree.senses[tree.nodes[a].name].types.empty() && !tree.IsVerbConcept(a) && tree.nodes[a].parent; a = tree.nodes[a].parent) { tree.Relearn(a); }  //its class
    }
    got.clear();
  }
};
