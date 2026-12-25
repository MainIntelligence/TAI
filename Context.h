#pragma once
#include <algorithm>
#include <cmath>
#include <string>
#include <unordered_map>
#include "Tree.h"

/******************** WORKING CONTEXT ***********************/
/* What the conversation is about, as a timeline of events. Concepts are in context while an event they belong
   to is live. Working context rules over verb expectations when picking a homograph's sense: after "we played
   baseball", "the bat flew" is the baseball bat (it slipped from someone's grip), though flying expects an animal.
   Events (one per verb that a sentence says happened, with the concepts of its arguments):
     Story time  each event starts at the story clock, which then moves on by its typical duration (lasts).
                 Events joined by "while" start together. States (feeling, being: flag "state") don't move it
     Duration    the verb's lasts, or the object's when that's an event itself (play baseball: a game's length)
     Liveness    soft, 0..1: 1 while elapsed <= typical, falling to LIVE_AT_HI at the longest, then fast to 0.
                 Times CONFLICT_LIVE when the same agent starts an event needing the same thing (uses: body mouth):
                 we played baseball, then I slept: the game must be over. 0 when ended outright (the game ended)
     Not real    questions, commands, the future and "not" happen to nobody: they don't move the clock, conflict
                 or end anything, but their concepts are topics while they last
   Affinity(sense)  how much the context supports a sense: sum of live concepts' liveness * TypeTree::Sim, at most 1
   The parser adds CTX_W * Affinity to each homograph sense, which outweighs MISFIT_PEN.
   Words of the sentence being parsed count too when they're unambiguous (the bat hit the ball: ball => baseball).
   PROBLEM: pronouns should be resolved to referents from here, then judged like nouns (todo.txt)
   Time words, by property of the word's concept (Data: then, later, meanwhile, for):
     after       then, afterwards: the event follows the previous one, which is over
     gap a..b    later: the clock jumps before the event (two hours later: by the amount, else typical gap)
     during      meanwhile: the event happens alongside the previous one
     duration    for: with an amount (for two hours) the event lasts exactly that, and -learn teaches it to the tree
   Amounts: a number's value (two: value 2, a: value 1, or digits) times a unit's span (hour: span 1h)
   PROBLEM: "after the game", "during the game", "until", "at noon" aren't read yet */
constexpr float CTX_MIN = 0.05f;        //events below this liveness leave the context (kept in past)
constexpr float CTX_W = 3.0f;           //score for a fully supported sense. > MISFIT_PEN (1), so context beats expectations
constexpr float CTX_DOING_W = 0.5f;     //...for a doing's: < MISFIT_PEN, what it's done to tells which better than what was done before (batted the ball. she didn't bat an eye)
constexpr float LIVE_AT_HI = 0.2f;      //liveness at an event's longest duration
constexpr float CONFLICT_LIVE = 0.1f;   //an event that something incompatible followed: almost surely over
constexpr double DEFAULT_LO = 60, DEFAULT_TYP = 300, DEFAULT_HI = 3600;  //1min..5min..1h for an action with no lasts in its tree

struct Event {
  uint32_t verb = 0;               //action concept, 0 = words with no verb (a fragment: "the bat")
  uint32_t agent = 0;              //subject's concept (who is busy doing it)
  uint32_t target = 0;             //last argument's concept: what an ending verb ends (the game ended, we finished the game)
  std::vector<uint32_t> concepts;  //the verb and everything mentioned with it
  double start = 0, lo = DEFAULT_LO, typ = DEFAULT_TYP, hi = DEFAULT_HI;  //story seconds
  bool real = true, state = false;
  bool fixed = false;              //duration was said (for two hours), not guessed
  uint32_t source = 0;             //concept its duration came from (the verb, or an event noun: baseball)
  uint32_t id = 0;                 //1, 2, ... in the order events were placed
  float cut = 1;                   //1, CONFLICT_LIVE once something incompatible followed, 0 once ended outright
  bool operator==(const Event&) const = default;

  float Live(double now) const {
    double e = now - start;
    float f = e <= typ ? 1.0f
            : e < hi   ? 1.0f - (1.0f - LIVE_AT_HI) * float((e - typ) / (hi - typ))
                       : LIVE_AT_HI * (float)std::exp(-3 * (e - hi) / std::max(hi, 1.0));  //gone by ~2x the longest
    return f * cut;
  }

  std::string Str(double now) const {
    std::string out = verb ? tree.Name(verb) : "mention";
    out += "(";
    for (int i = 0; i < concepts.size(); i++) {
      if (concepts[i] == verb) { continue; }
      out += (out.back() == '(' ? "" : ", ") + tree.Ref(concepts[i]);
    }
    char buf[96];
    std::snprintf(buf, sizeof buf, ") at %s for %s, live %.2f%s", QtyStr(start, 't').c_str(), QtyStr(typ, 't').c_str(), Live(now), real ? "" : " (not real)");
    return out + buf;
  }
};

struct Context {
  Bank<Event> events;                       //live events, in story order (noted: Undo.h)
  Bank<Event> past;                         //events that left the context (episodic memory)
  double now = 0;                           //story clock, seconds since the conversation began
  uint32_t nextid = 1;
  std::vector<uint32_t> last;               //IDs of the most recently placed events (what "then" follows)
  double laststart = 0;                     //when they started (what "meanwhile" joins)
  std::unordered_map<uint32_t, float> act;  //concept ID => liveness of the most live event it's in

  void Clear() { *this = Context{}; }
  bool operator==(const Context&) const = default;
  //The mind's own context: what changes in it is noted (Undo.h), so a correction puts it back
  void Note() { events.logs = past.logs = true; Watch(now); Watch(nextid); Watch(last); Watch(laststart); Watch(act); }

  //Topics are content words and pronouns: the, to, and say nothing about what the talk is about
  static bool Topical(uint32_t n) {
    std::string br = tree.Branch(n);
    return br == "noun" || br == "action" || br == "adjective" || br == "adverb" || br == "pronoun";
  }

  //Raise concept n to at least a (the parser's sentence-local additions)
  void Touch(uint32_t n, float a) {
    float& x = act[n];
    x = std::max(x, a);
  }

  /******************** EVENTS FROM TERMS ***********************/
  static uint32_t NodeOf(uint32_t sense) { return sense && tree.senses[sense].live ? tree.senses[sense].node : 0; }

  //Topical concepts anywhere in a term
  static void Concepts(uint32_t t, std::vector<uint32_t>& out) {
    Term x = terms.Get(t);
    if (x.k == TK::Sym && NodeOf(x.s) && Topical(NodeOf(x.s))) { out.push_back(NodeOf(x.s)); }
    for (uint32_t a : x.args) { Concepts(a, out); }
  }

  //The concept a term is about (the(bat) => bat, GERUND(play(_)) => playing). Same walk as the parser's ArgSense
  static uint32_t About(uint32_t t) {
    Term x = terms.Get(t);
    if (x.k == TK::Sym) { return NodeOf(x.s); }
    if (x.k == TK::Lam) { return About(x.args[0]); }
    if (x.k != TK::App) { return 0; }
    Term f = terms.Get(x.args[0]);
    if (f.k == TK::Sym && NodeOf(f.s)) {
      std::string br = tree.Branch(NodeOf(f.s));
      if (br != "determiner" && br != "adjective" && br != "adverb" && br != "grammar") { return NodeOf(f.s); }
    } else if (f.k != TK::Sym) {
      return About(x.args[0]);
    }
    return About(x.args.back());
  }

  struct Draft {
    Event e;
    int slot;            //events with the same slot happen at once (while)
    double gap = 0;      //clock jump before it (later)
    bool after = false;  //then: the previous events are over
    bool during = false; //meanwhile: alongside the previous events
  };

  /* Seconds in an amount: two(PLURAL(hour)) => 7200, an(hour) => 3600, 0.5(hour) => 1800,
     a few(PLURAL(hour)) => 2h..3h..5h. Numbers have a value property (or are number tokens), units a span.
     false if t isn't an amount */
  static bool Quantity(uint32_t t, Amount& v) {
    Term x = terms.Get(t);
    if (x.k == TK::Sym) {
      const Prop* sp = NodeOf(x.s) ? tree.PropOf(NodeOf(x.s), "span") : nullptr;
      if (sp && sp->range) { v = {sp->lo, sp->typ, sp->hi}; return true; }
      return false;
    }
    if (x.k != TK::App || x.args.size() != 2) { return false; }
    Term h = terms.Get(x.args[0]);
    if (h.k != TK::Sym) { return false; }
    Amount n = Amount::Of(1);
    if (NodeOf(h.s)) {
      const Prop* val = tree.PropOf(NodeOf(h.s), "value");
      if (val && val->range) { n = {val->lo, val->typ, val->hi}; }
    } else if (!h.s && AmountToken(syms.Name(h.v), n)) {
      //number tokens: 2 hours, 0.5 hour, 2/3 hour, 200..300..500 years
    }
    if (!Quantity(x.args[1], v)) { return false; }
    v = n * v;
    return true;
  }

  //A verb application becomes an event. Its arguments' concepts (nested verbs included: want(I, eat(I))) join it
  static Event FromVerb(const Term& x, uint32_t verb, bool real) {
    Event e;
    e.verb = verb;
    e.source = verb;
    e.real = real;
    e.concepts.push_back(verb);
    for (int i = 1; i < x.args.size(); i++) { Concepts(x.args[i], e.concepts); }
    if (x.args.size() > 1) { e.agent = About(x.args[1]); }
    e.target = About(x.args.back());
    e.state = tree.Flag(verb, "state");
    const Prop* d = tree.PropOf(verb, "lasts");
    uint32_t obj = x.args.size() > 2 ? About(x.args[2]) : 0;
    if (obj && tree.BranchNode(obj) == CORE(noun) && tree.PropOf(obj, "lasts")) { d = tree.PropOf(obj, "lasts"); e.source = obj; }  //play baseball: a game long
    if (d && d->range) { e.lo = d->lo; e.typ = d->typ; e.hi = d->hi; }
    return e;
  }

  /* Collects events from term t into out. Returns the concepts it found that belong to no event, for the caller
     to give to events it has (to(PAST(go(we)), the(cave)): cave joins going). real: the events happened */
  static std::vector<uint32_t> Extract(uint32_t t, bool real, std::vector<Draft>& out, int& slot) {
    Term x = terms.Get(t);
    std::vector<uint32_t> loose;
    if (x.k == TK::Sym) {
      if (NodeOf(x.s) && Topical(NodeOf(x.s))) { loose.push_back(NodeOf(x.s)); }
      return loose;
    }
    if (x.k == TK::Lam) { return Extract(x.args[0], real, out, slot); }
    if (x.k != TK::App) { return loose; }
    Term h = terms.Get(x.args[0]);
    uint32_t hn = h.k == TK::Sym ? NodeOf(h.s) : 0;
    if (hn && tree.BranchNode(hn) == CORE(action)) {
      out.push_back({FromVerb(x, hn, real), slot++});
      return loose;
    }
    std::string name = h.k == TK::Sym ? syms.Name(h.v) : "";
    //bool hypo = name == "QUESTION" || name == "COMMAND" || name == "FUTURE" || Lower(name) == "not";
    //bool together = Lower(name) == "while";
    bool hypo = name == "QUESTION" || name == "COMMAND" || name == "FUTURE" || (hn && hn == CORE(not_));  //by concept, not word
    bool together = hn && hn == CORE(while_);
    int first = out.size(), slot0 = slot;
    std::vector<uint32_t> plain;  //arguments that held no event (the amount in for two hours)
    bool timing = hn && Timing(hn);
    if (hn && Topical(hn) && !timing) { loose.push_back(hn); }  //adverbs, adjectives: join the event they modify
    for (int i = h.k == TK::Sym ? 1 : 0; i < x.args.size(); i++) {
      int before = out.size();
      std::vector<uint32_t> c = Extract(x.args[i], real && !hypo, out, slot);
      if (out.size() == before) { plain.push_back(x.args[i]); }
      Amount q;
      if (timing && out.size() == before && Quantity(x.args[i], q)) { continue; }  //two hours: timing, not a topic
      loose.insert(loose.end(), c.begin(), c.end());
    }
    if (out.size() == first) { return loose; }
    if (hn) {  //time words: then, later, meanwhile, for two hours
      Amount amount;
      bool has = false;
      for (uint32_t a : plain) { if (Quantity(a, amount)) { has = true; break; } }
      if (has && tree.Flag(hn, "duration")) {  //for two hours: exactly; for a few hours: 2h..3h..5h
        for (int i = first; i < out.size(); i++) { Event& e = out[i].e; e.lo = amount.lo; e.typ = amount.typ; e.hi = amount.hi; e.fixed = amount.Exact(); }
      }
      if (const Prop* g = tree.PropOf(hn, "gap"); g && g->range) { out[first].gap += has ? amount.typ : g->typ; }
      if (tree.Flag(hn, "after")) { out[first].after = true; }
      if (tree.Flag(hn, "during")) { out[first].during = true; }
    }
    if (together) {  //I ate while we played: both at once
      for (int i = first; i < out.size(); i++) { out[i].slot = slot0; }
      slot = slot0 + 1;
    }
    for (int i = first; i < out.size(); i++) { out[i].e.concepts.insert(out[i].e.concepts.end(), loose.begin(), loose.end()); }
    return {};
  }

  //A time word: its job is to place events, it isn't a topic
  static bool Timing(uint32_t n) {
    return tree.Flag(n, "after") || tree.Flag(n, "during") || tree.Flag(n, "duration") || tree.PropOf(n, "gap");
  }

  /******************** TIMELINE ***********************/
  //Is one agent part of the other? (we includes I: property includes on us)
  static bool SameAgent(uint32_t a, uint32_t b) {
    if (!a || !b) { return false; }
    if (a == b) { return true; }
    const Prop* ia = tree.PropOf(a, "includes");
    const Prop* ib = tree.PropOf(b, "includes");
    return (ia && ia->Has(tree.Name(b))) || (ib && ib->Has(tree.Name(a)));
  }

  //Do two actions need the same thing (uses: body mouth hands mind)? Then one agent can't do both at once
  static bool Clash(uint32_t a, uint32_t b) {
    const Prop* ua = a ? tree.PropOf(a, "uses") : nullptr;
    const Prop* ub = b ? tree.PropOf(b, "uses") : nullptr;
    if (!ua || !ub) { return false; }
    for (const std::string& w : ua->words) { if (ub->Has(w)) { return true; } }
    return false;
  }

  //A new real event: earlier events it rules out are cut
  void Settle(const Event& e) {
    bool ends = e.verb && tree.Flag(e.verb, "ends");
    for (Event& o : events) {
      if (!o.real || o.cut == 0) { continue; }
      if (ends && e.target) {  //the game ended / we finished the game / we stopped playing
        bool hit = o.verb && tree.IsAnc(o.verb, e.target);
        for (uint32_t c : o.concepts) { hit |= c != o.agent && tree.IsAnc(c, e.target); }
        if (hit) { o.cut = 0; continue; }
      }
      if (!e.state && !o.state && SameAgent(e.agent, o.agent) && Clash(e.verb, o.verb)) { o.cut = std::min(o.cut, CONFLICT_LIVE); }
    }
  }

  //Puts a sentence's events on the timeline: each slot starts at the clock, which moves on by its longest typical
  void Place(std::vector<Draft>& drafts) {
    for (int i = 0; i < drafts.size();) {
      int j = i;
      double step = 0, start = now;
      bool real = false;
      for (int k = i; k < drafts.size() && drafts[k].slot == drafts[i].slot; k++) {
        const Draft& d = drafts[k];
        real |= d.e.real;
        now += d.gap;  //later: time passes first
        start = now;
        if (d.during) { start = laststart; }
        if (d.after && d.e.real) {  //then: what came before is done
          for (Event& o : events) { if (std::ranges::find(last, o.id) != last.end()) { o.cut = 0; } }
        }
      }
      if (real) { last.clear(); }
      for (; j < drafts.size() && drafts[j].slot == drafts[i].slot; j++) {
        Event& e = drafts[j].e;
        e.start = start;
        e.id = nextid++;
        if (e.real) { last.push_back(e.id); }
        if (e.real) { Settle(e); }
        if (e.real && e.verb && e.target && tree.Flag(e.verb, "ends")) {  //an ended thing isn't a topic anymore
          std::erase_if(e.concepts, [&](uint32_t c) { return (c != e.agent || c == e.target) && tree.IsAnc(c, e.target); });
        }
        if (e.real && !e.state) { step = std::max(step, start + e.typ - now); }
      }
      for (int k = i; k < j; k++) { events.push_back(drafts[k].e); }
      if (real) { laststart = start; }
      now += std::max(step, 0.0);
      i = j;
    }
  }

  //Recomputes concept activations from live events; events that faded out move to past
  void Refresh() {
    act.clear();
    std::vector<Event> keep;
    for (Event& e : events) {
      float l = e.Live(now);
      if (l < CTX_MIN) { past.push_back(e); continue; }
      for (uint32_t c : e.concepts) { if (tree.nodes[c].live) { Touch(c, l); } }
      keep.push_back(e);
    }
    events = keep;
  }

  /* A sentence was understood: its events go on the timeline, and the context is what is still live.
     learn: said durations (we played baseball for 3 hours) teach the tree (TypeTree::LearnProp on lasts) */
  void Observe(const std::vector<uint32_t>& pieces, bool learn = false) {
    std::vector<Draft> drafts;
    int slot = 0;
    for (uint32_t p : pieces) {
      std::vector<uint32_t> loose = Extract(p, true, drafts, slot);
      if (loose.empty()) { continue; }
      Draft d{Event{}, slot++};  //words with no verb: topics for a moment
      d.e.real = false;
      d.e.concepts = loose;
      drafts.push_back(d);
    }
    Place(drafts);
    if (learn) {
      std::string err;
      for (const Draft& d : drafts) { if (d.e.real && d.e.fixed && d.e.source) { tree.LearnProp(d.e.source, "lasts", d.e.typ, err); } }
    }
    Refresh();
  }

  /* The context a sentence should be read in: this one, after the sentence's own time words act
     ("five hours later the bat flew": the game is over before the bat is picked). Its events aren't added */
  Context Before(const std::vector<uint32_t>& pieces) const {
    Context c = *this;
    std::vector<Draft> ds;
    int slot = 0;
    for (uint32_t p : pieces) { Extract(p, true, ds, slot); }
    if (ds.empty() || (!ds[0].gap && !ds[0].after)) { return c; }
    c.now += ds[0].gap;
    if (ds[0].after && ds[0].e.real) {
      for (Event& o : c.events) { if (std::ranges::find(c.last, o.id) != c.last.end()) { o.cut = 0; } }
    }
    c.Refresh();
    return c;
  }

  //Did Before change anything? (then the sentence is parsed again in it)
  bool Differs(const Context& o) const { return o.now != now || o.act != act; }

  /* Something perceived rather than said (vision saw a dog, audio heard a bat): a real event with these concepts,
     starting now and lasting the given seconds (0: the first concept's lasts, else the default) */
  void Notice(const std::vector<uint32_t>& concepts, double secs = 0) {
    if (concepts.empty()) { return; }
    Draft d{Event{}, 0};
    d.e.concepts = concepts;
    d.e.verb = tree.BranchNode(concepts[0]) == CORE(action) ? concepts[0] : 0;
    d.e.source = concepts[0];
    const Prop* l = tree.PropOf(concepts[0], "lasts");
    if (secs > 0) { d.e.lo = d.e.typ = d.e.hi = secs; d.e.fixed = true; }
    else if (l && l->range) { d.e.lo = l->lo; d.e.typ = l->typ; d.e.hi = l->hi; }
    std::vector<Draft> ds{d};
    Place(ds);
    Refresh();
  }

  //The story clock moves on with nothing said (the program's own sense of passing time)
  void Wait(double secs) {
    now += secs;
    Refresh();
  }

  float Affinity(uint32_t s) const {
    if (!s || !tree.senses[s].live) { return 0; }
    uint32_t n = tree.senses[s].node;
    float sum = 0;
    for (auto [c, a] : act) {
      if (!tree.nodes[c].live) { continue; }
      sum += a * tree.Sim(n, c);
    }
    return std::min(sum, 1.0f);
  }

  //One line per live event
  std::string Str() const {
    std::string out;
    for (const Event& e : events) { out += (out.empty() ? "" : "\n           ") + e.Str(now); }
    return out;
  }
};

inline Context context;  //the conversation so far (one per run: stdin lines share it)
