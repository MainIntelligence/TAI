#pragma once
#include <cstring>
#include <deque>
#include <regex>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>
#include "Parser.h"
#include "Speak.h"
#include "Learn.h"
#include "World.h"
#include "Code.h"
#include "Program.h"
#include "Loose.h"
#include "Translate.h"
#include "Explain.h"
#include "Page.h"
#include "Lesson.h"
#include <thread>
#include "Net.h"
#include "Source.h"
#include "Define.h"
#include "Companions.h"
#include "Pages.h"
#include "Article.h"
#include "Uses.h"
#include "Errand.h"
#include "Interrupt.h"
#include "Math.h"

/******************** C++ API ***********************/
/* Include this header to use TAI from another program. Everything ./tai does on the command line is a method
   here (main.cpp is a thin wrapper over it).

     Tai tai;
     if (!tai.Load("path/to/Data")) { ... tai.err ... }
     for (const Reading& r : tai.Understand("We played baseball. The bat flew.")) {
       r.text;    //PAST(fly(the(bat)))
       r.terms;   //term IDs (Term.h: terms.Get(t), TermStr(t)); r.senses: which sense each word got
     }
     uint32_t bat = tai.Concept("bat@tool");             //concept IDs are stable through dict.bin
     tai.Observe("baseball", "lasts", 4 * 3600.0);        //learn from a sighting (base units: seconds, meters, kg)
     tai.Notice({tai.Concept("dog")});                    //vision saw a dog: it joins the working context
     tai.Save();

   References (ref): "word" (must have one sense), "word@parent" (picks a homograph: bat@animal), "#id" (a concept).
   A synonym means its concept: "feel" => feeling. Methods return false / 0 on failure, with the reason in err.
   Nothing is saved until Save(). Lower-level access: the globals tree (Tree.h: concepts, senses, properties),
   context (Context.h: events, story clock), lex (Lexicon.h), wtypes (Types.h), terms (Term.h), all one per program.
   PROBLEM: the globals mean one dictionary and one conversation per program; terms are never freed */
struct Tai {
  std::string dir = "Data";  //dict.bin; each language's grammar in lang/<language> (types.txt, irregular.txt, morphology.txt)
  std::string err;           //why the last call failed
  std::shared_ptr<Bell> bell = std::make_shared<Bell>();  //rung when an errand is back or something's said to it (Errand.h)
  Errands net{bell, false}, disk{bell, true};             //asked of the network, written to the disk: the mind waits for neither
  Ears ears{bell};                                        //what's said to it while it thinks (Live)
  //Writes text to path (or adds it), when the disk gets to it
  void Keep(const std::string& path, const std::string& text, bool add = false) {
    disk.Do([=]() -> Errands::Then { const std::string e = WriteFile(path, text, add); return [e]() { if (!e.empty()) { std::cerr << e << "\n"; } }; });
  }

  /******************** SETUP ***********************/
  //Loads types.txt, dict.bin and irregular.txt from a data directory
  bool Load(const std::string& data = "Data") {
    dir = data;
    std::stringstream cap;
    auto* old = std::cerr.rdbuf(cap.rdbuf());  //loaders log to std::cerr: keep it in err as well
    bool ok = lex.Load(dir);
    persona.Load(dir);  //this mind's traits (World.h PERSONALITY)
    static bool noted = false;
    if (!noted) { tree.Note(); world.Note(); context.Note(); noted = true; }  //what changes in the mind is noted (Undo.h): corrections undo it
    std::cerr.rdbuf(old);
    err = cap.str();
    if (!err.empty()) { std::cerr << err; }
    return ok;
  }

  /******************** MEMORY ***********************/
  /* What it learns is kept (Remember): the dictionary as this mind has it (words looked up, kinds and rules told) and
     its experience (World.h EXPERIENCE: motives, pairs, counts), in dir/mind/, apart from the curated dictionary
     (dir/dict.bin, which the tests and the editing commands use). Recall loads them back; a mind's dictionary older
     than the curated one is set aside (the curated one was edited: words are looked up again), its experience kept
     //PROBLEM: what it was told (episodes) isn't kept between sessions, only what it learned from them (done: its life,
     //life.txt: World.h LIFE, and its thoughts; a new conversation in a mind with memory wakes it as it was) */
  std::string mindAt;  //another mind than dir/mind ("": that one): several can share a dictionary (LESSON PROGRAMS)
  std::string MindDir() const { return mindAt.empty() ? dir + "/mind" : mindAt; }
  bool Remember() {
    //std::error_code ec;
    //std::filesystem::create_directories(MindDir(), ec);
    //if (!tree.Save(MindDir() + "/dict.bin")) { return Fail(false, "can't write " + MindDir() + "/dict.bin"); }
    const std::vector<uint8_t> b = tree.Bytes();
    Keep(MindDir() + "/dict.bin", std::string(b.begin(), b.end()));
    Keep(MindDir() + "/experience.txt", world.ExperienceStr());
    Keep(MindDir() + "/life.txt", LifeStr());  //its life: the main timeline and the stories branched off it (World.h LIFE)
    return SaveLessons() && SaveLooked();
  }
  //Its life (World::LifeStr) and its thoughts: all but the working context (what it was just reading)
  std::string LifeStr() const {
    std::ostringstream l;
    l << world.LifeStr();
    for (size_t i = 0; i < thoughts.size(); i++) { l << "thought\t" << thoughts[i] << "\t" << World::Enc(thoughtTerms[i]) << "\t" << thoughtAt[i] << "\t" << World::Terms(thoughtWhy[i]) << "\n"; }
    for (const std::string& x : said) { l << "said\t" << x << "\n"; }
    for (const std::string& x : thought) { l << "worked\t" << x << "\n"; }
    for (const std::string& x : asking) { l << "asking\t" << x << "\n"; }
    if (!online) { l << "offline\n"; }
    for (const Sought& s : sought) { if (s.who != SELF) { l << "open\t" << World::Enc(s.q) << "\t" << s.who << "\t" << (s.missed || !s.from.empty()) << "\n"; } }  //OPEN QUESTIONS
    for (const std::string& w : unwanted) { l << "unwanted\t" << w << "\n"; }
    for (const auto& [w, to] : maySend) { l << "maysend\t" << w << "\t" << to << "\n"; }
    for (const auto& [w, to] : notSend) { l << "notsend\t" << w << "\t" << to << "\n"; }
    for (const auto& [k, v] : given) { l << "given\t" << k << "\t" << v << "\n"; }
    for (const auto& [n, h] : wordHeard) { if (n < tree.nodes.size() && FromPage(n) && tree.Name(n) == h.name) { l << "heardword\t" << tree.Ref(n) << "\t" << h.at << "\t" << h.stability; for (const std::string& s : h.read) { l << "\t" << s; } l << "\n"; } }
    for (const Taken& x : taken) { l << "taken\t" << x.name << "\t" << x.who << "\t" << x.did << "\t" << Escaped(x.text) << "\n"; }
    return l.str();
  }
  //Reads LifeStr's form back (into an empty mind); it knows how long it's been (World::away: a thought)
  void LoadLife(const std::string& text) {
    world.LoadLife(text);
    std::string ln;
    for (std::istringstream rd(text); std::getline(rd, ln);) {
      std::vector<std::string> f;
      for (size_t p = 0;;) { size_t q = ln.find('\t', p); f.push_back(ln.substr(p, q == std::string::npos ? q : q - p)); if (q == std::string::npos) { break; } p = q + 1; }
      if (f[0] == "thought" && f.size() >= 4) { thoughts.push_back(f[1]); thoughtTerms.push_back(World::Dec(f[2])); thoughtAt.push_back(std::atoi(f[3].c_str())); thoughtWhy.push_back(f.size() > 4 ? World::UnTerms(f[4]) : std::vector<uint32_t>{}); }
      else if (f[0] == "said" && f.size() == 2) { said.push_back(f[1]); }
      else if (f[0] == "worked" && f.size() == 2) { thought.insert(f[1]); }
      else if (f[0] == "asking" && f.size() == 2) { asking.push_back(f[1]); }
      else if (f[0] == "offline") { online = false; }
      else if (f[0] == "open" && f.size() == 4) { Sought s{World::Dec(f[1]), (uint32_t)std::strtoul(f[2].c_str(), nullptr, 10)}; s.missed = f[3] == "1"; if (s.q && s.who < world.ents.size()) { sought.push_back(s); } }
      else if (f[0] == "unwanted" && f.size() == 2) { unwanted.insert(f[1]); }
      else if (f[0] == "maysend" && f.size() == 3) { maySend.insert({f[1], f[2]}); }
      else if (f[0] == "notsend" && f.size() == 3) { notSend.insert({f[1], f[2]}); }
      else if (f[0] == "given" && f.size() == 3) { given[f[1]] = f[2]; }
      else if (f[0] == "heardword" && f.size() >= 4) { std::string e; if (const uint32_t n = tree.Find(f[1], e)) { wordHeard[n] = {std::atoi(f[2].c_str()), std::max(1.0, std::atof(f[3].c_str())), tree.Name(n), std::set<std::string>(f.begin() + 4, f.end())}; } }
      else if (f[0] == "taken" && f.size() == 5) { taken.push_back({f[1], (uint32_t)std::strtoul(f[2].c_str(), nullptr, 10), f[3], Unescaped(f[4])}); }
    }
    whysThought = world.whys.size();
    world.Rested(world.away);  //World.h KEEPING: what mattered is moved to where it lasts, and the rest fades
    if (world.away >= 60) { Thinks("It has been " + Duration(world.away) + " since I last talked with anyone."); }  //time has passed
  }
  //Seconds as said roughly: three hours, a day, two weeks
  std::string Duration(double sec) {
    struct U { double s; const char* one; const char* many; };
    static const U us[] = {{31557600, "a year", "years"}, {2629800, "a month", "months"}, {604800, "a week", "weeks"}, {86400, "a day", "days"}, {3600, "an hour", "hours"}, {60, "a minute", "minutes"}};
    for (const U& u : us) {
      long long n = std::llround(sec / u.s);
      if (sec < u.s * 0.95) { continue; }
      return n <= 1 ? u.one : Spell((double)n) + " " + u.many;
    }
    return "a moment";
  }
  bool Recall() {
    disk.Finish();  //what it's about to read
    namespace fs = std::filesystem;
    std::error_code ec;
    std::string mine = MindDir() + "/dict.bin", base = dir + "/dict.bin";
    if (fs::exists(mine, ec)) {
      if (fs::last_write_time(base, ec) > fs::last_write_time(mine, ec)) { std::cerr << "the dictionary changed since this mind saved: starting from it\n"; }
      else if (!tree.Load(mine)) { return Fail(false, "can't read " + mine); }
    }
    if (std::ifstream lf(MindDir() + "/life.txt"); lf) {  //its life (World.h LIFE), then its thoughts
      std::stringstream ss;
      ss << lf.rdbuf();
      LoadLife(ss.str());
    }
    std::ifstream in(MindDir() + "/experience.txt");
    if (in) { std::stringstream ss; ss << in.rdbuf(); world.LoadExperience(ss.str()); }
    recalled = true;
    return true;
  }
  bool recalled = false;  //a mind with memory: Forget (a new conversation) keeps what it learned (the tests start bare)
  void KeepExperience(const World& from) {
    if (!recalled) { return; }
    world.motives = from.motives; world.acted = from.acted; world.evid = from.evid; world.evidN = from.evidN;
    world.pairs = from.pairs; world.causesSeen = from.causesSeen; world.keyTerm = from.keyTerm;
  }

  /******************** CORRECTIONS ***********************/
  /* Misunderstood, it's told so, any way it's said: what's admitted is found in the meaning, not the wording.
       replaced    when I said X, I meant Y; I said X but Y; I meant Y (their last statement); I should have said Y;
                   I meant the cat (a phrase: put for the like one in their last statement)
       retracted   I was wrong, that was a mistake, I misspoke, that is not what I meant, sorry, oops (the words the
                   dictionary marks error): what they say next in the same turn is what they meant, else it's taken
                   back
       prefixed    oops / sorry / no, Y (no only when it asked nothing): Y for their last statement; actually Y: only
                   if it contradicts it (same subject or verb), else told
       //self-denial they deny what they just said: the first taken back (no: a bare contradiction admits nothing,
       //            it's asked about: the dog ran. the dog didn't run. => Did the dog run?)
     Each sentence heard is journaled with what it and the thinking after it did to the mind (Ops: the inverse of
     each change to the dictionary, situation and working context, noted as it's made: Undo.h); a correction undoes
     them back to before the sentence, newest first, and hears it again as meant, then everything heard after:
     every effect of the misreading (facts, conclusions, feelings, motives learned, kinds taught) is undone.
     //Each sentence heard is journaled with the mind as it was before it (dictionary, situation, working context) Its thoughts
     since then that rest on the misreading (Tainted: what the sentence became, conclusions with it as a premise,
     explanations of it, questions about it) are dropped, as built on a false premise; the rest stay. It says I see.
     //PROBLEM: a correction is recognized by its words, not parsed (done: Admits)
     PROBLEM: only the last JOURNAL_MAX sentences can be corrected, and only this session's; what thinking did to the
     situation since (definitions read, opinions formed) is redone only as far as hearing again redoes it; its own
     thoughts aren't noted (Undo.h): they're dropped by their grounds, not undone */
  static constexpr int JOURNAL_MAX = 32;
  struct Heard1 {
    uint32_t speaker = 0;
    std::string text;               //the sentence, as heard
    uint32_t raw = 0;               //its meaning as read (before its referents are put in)
    bool learn = false;
    //TypeTree tree;                  //the mind before it
    //World world;
    //Context context;
    std::shared_ptr<Ops> ops;       //what it and the thinking after it did, as their inverses (Undo.h)
    std::vector<uint32_t> became;   //the facts it became
    int at = 0;                     //the moment it was heard
    std::string lesson = {};        //a lesson program (LESSON PROGRAMS), its name; text is the program
    std::vector<std::string> lacks = {};  //words in it being looked up: heard again once they're known (PLACING WORDS)
    std::string lang = "en";        //the language it was heard in: its words are looked up in that
  };
  std::deque<Heard1> journal;
  std::shared_ptr<Ops>* stretch = nullptr;  //what the hearing under way has done, not in the journal yet (Understand)
  int hearing = 0;         //Understand calls under way (a definition read while hearing a sentence)
  std::string corrected;   //what it says having been corrected
  size_t replyFrom = 0;    //replies from here on are to what was said after the correction
  bool replaying = false;  //hearing again what came after a correction
  uint32_t admitted = 0;   //who admitted a mistake and hasn't said what they meant yet
  int admitAt = -1;        //what they took back (a journal index)
  //Part i of t (0: what it's said of others with), 0 if it hasn't so many; the concept of a word
  static uint32_t PartAt(uint32_t t, size_t i) { const Term& x = terms.Get(t); return x.k == TK::App && i < x.args.size() ? x.args[i] : 0; }
  static uint32_t WordConcept(uint32_t w) { return w ? Speaker::NodeOf(w) : 0; }
  static std::string NodeName(uint32_t t) { uint32_t n = World::NodeOf(IsApp(t) ? World::Head(t) : t); return n ? tree.Name(n) : ""; }
  static uint32_t NodeIdOf(uint32_t t) { return World::NodeOf(IsApp(t) ? World::Head(t) : t); }  //as NodeName, the concept (Core.h)
  static bool Error(uint32_t t) { uint32_t n = World::NodeOf(IsApp(t) ? World::Head(t) : t); return n && tree.Flag(n, "error"); }
  static bool IsI(uint32_t t) { return World::T(t).k == TK::Sym && World::Name(t) == "I"; }
  static bool IsStatement(uint32_t t) { std::string h = IsApp(t) ? World::Name(World::Head(t)) : ""; return h != "QUESTION" && h != "COMMAND" && Speaker::IsClause(t); }
  //The latest statement who made (a journal index), -1 if none
  int LastSaid(uint32_t who) const {
    for (int i = (int)journal.size() - 1; i >= 0; i--) { if (journal[i].speaker == who && journal[i].raw && IsStatement(journal[i].raw)) { return i; } }
    return -1;
  }
  //The latest statement who made that reads as x, -1 if none
  int Said(uint32_t who, uint32_t x) const {
    for (int i = (int)journal.size() - 1; i >= 0; i--) { if (journal[i].speaker == who && journal[i].raw && TermStr(journal[i].raw) == TermStr(x)) { return i; } }
    return -1;
  }
  //Clause c with x in it (a subterm, under any tense or not) for the first fitting place: x itself
  static uint32_t Find(uint32_t c, const std::function<bool(uint32_t)>& fits) {
    if (fits(c)) { return c; }
    Term x = World::T(c);
    if (x.k != TK::App) { return 0; }
    for (int i = 1; i < x.args.size(); i++) { if (uint32_t r = Find(x.args[i], fits)) { return r; } }
    return 0;
  }
  //Statement t with phrase np put for its most alike phrase (I meant the cat: the dog barked => the cat barked), 0 if none
  static uint32_t PutFor(uint32_t t, uint32_t np) {
    auto noun = [](uint32_t p) { uint32_t w = World::KindWord(p); return w ? World::NodeOf(w) : 0; };
    uint32_t mine = noun(np), best = 0;
    float bw = -1;
    std::function<void(uint32_t)> walk = [&](uint32_t u) {
      Term x = World::T(u);
      if (u != t && !Speaker::IsClause(u) && (noun(u) || (x.k == TK::Sym && World::Name(u).ends_with("*")))) {
        uint32_t k = noun(u);
        float w = !mine || !k ? 0.1f : tree.Is(k, mine) || tree.Is(mine, k) ? 1 : tree.nodes[k].parent == tree.nodes[mine].parent ? 0.7f : tree.Branch(k) == tree.Branch(mine) ? 0.4f : 0;
        if (w > bw) { bw = w; best = u; }
        return;
      }
      if (x.k == TK::App) { for (int i = 1; i < x.args.size(); i++) { walk(x.args[i]); } }
    };
    walk(t);
    if (!best) { return 0; }
    std::function<uint32_t(uint32_t)> put = [&](uint32_t u) -> uint32_t {
      if (u == best) { return np; }
      Term x = World::T(u);
      if (x.k != TK::App) { return u; }
      std::vector<uint32_t> as;
      for (int i = 1; i < x.args.size(); i++) { as.push_back(put(x.args[i])); }
      return MkApp(x.args[0], as);
    };
    return put(t);
  }
  //Do t and u say something of the same (subject or verb)? actually, the dog slept: of the dog barked
  static bool Clash(uint32_t t, uint32_t u) {
    bool n1 = false, n2 = false;
    uint32_t a = World::Untensed(t, n1), b = World::Untensed(u, n2);
    if (!IsApp(a) || !IsApp(b)) { return false; }
    return World::Head(a) == World::Head(b) || (World::Arity(a) >= 1 && World::Arity(b) >= 1 && World::Arg(a, 1) == World::Arg(b, 1));
  }
  //Is statement t (as read) an admission of a mistake by who is speaking? Then it's dealt with (CORRECTIONS)
  bool Admits(uint32_t t) {
    uint32_t who = world.speaker;
    Term x = World::T(t);
    std::string h = NodeName(t);
    if (x.k == TK::App && World::Arity(t) == 1 && Speaker::IsClause(World::Arg(t, 1)) && (Error(t) || h == "no" || (World::NodeOf(World::Head(t)) && tree.Flag(World::NodeOf(World::Head(t)), "correcting")))) {
      uint32_t y = World::Arg(t, 1);
      if (h == "no" && (world.Confirming() || !world.wanted.empty())) { return false; }  //an answer to what it asked
      if (Admits(y)) { return true; }  //sorry, I meant the cat
      int i = LastSaid(who);
      if (!Error(t) && h != "no" && (i < 0 || !Clash(journal[i].raw, y))) { return false; }  //actually: only against what they said
      return Replace(i, y);
    }
    auto meanBy = [&](uint32_t u) { return IsApp(u, 2) && NodeIdOf(u) == CORE(meaning) && IsI(World::Arg(u, 1)); };
    auto sayBy = [&](uint32_t u) { return IsApp(u, 2) && NodeIdOf(u) == CORE(saying) && IsI(World::Arg(u, 1)); };
    uint32_t mean = Find(t, meanBy), say = Find(t, sayBy);
    bool neg = false;
    World::Positive(t, neg);
    std::string ts = TermStr(t);
    if (mean && (neg || ts.find("not(") != std::string::npos || ts.find("QUESTION") != std::string::npos)) {  //that is not what I meant
      admitted = who; admitAt = LastSaid(who); return true;
    }
    if (say && IsApp(World::Arg(say, 2)) && NodeIdOf(World::Arg(say, 2)) == CORE(but)) {  //I said X but Y
      uint32_t b = World::Arg(say, 2);
      return Replace(Said(who, World::Arg(b, 1)), World::Arg(b, 2));
    }
    if (mean && say) { return Replace(Said(who, World::Arg(say, 2)), World::Arg(mean, 2)); }  //when I said X, I meant Y
    if (mean) { return Replace(LastSaid(who), World::Arg(mean, 2)); }  //I meant Y
    if (say && ts.find("should(") != std::string::npos) { return Replace(LastSaid(who), World::Arg(say, 2)); }  //I should have said Y
    bool owned = false;  //I was wrong, that was a mistake, I made a mistake, I misspoke
    if (x.k == TK::App && World::Arity(t) == 1) {
      uint32_t c = World::Untensed(t, neg);
      if (!neg && IsApp(c)) {
        bool subj = World::Arity(c) >= 1 && (IsI(World::Arg(c, 1)) || World::Name(World::Arg(c, 1)) == "that" || World::Name(World::Arg(c, 1)) == "it");
        if (subj && World::Arity(c) == 1 && Error(c)) { owned = true; }  //I misspoke
        if (subj && World::Arity(c) == 2 && (NodeIdOf(c) == CORE(being) || NodeIdOf(c) == CORE(making)) && Find(World::Arg(c, 2), [](uint32_t u) { return Error(u); })) { owned = true; }
      }
    }
    if (owned) { admitted = who; admitAt = LastSaid(who); return true; }
    if (x.k == TK::Sym && Error(t)) { admitted = who; admitAt = LastSaid(who); return true; }  //oops
    if (admitted == who && IsStatement(t)) { admitted = 0; return Replace(admitAt, t); }  //I was wrong. the dog slept
    /*bool dn = false, sn = false;  //a bare contradiction admits nothing: it asks which (Did the dog run?)
    uint32_t denied = World::Untensed(t, dn);
    if (dn) {  //the dog barked. the dog did not bark: what they just said, taken back (and this told)
      int i = LastSaid(who);
      if (i >= 0 && TermStr(World::Untensed(journal[i].raw, sn)) == TermStr(denied) && !sn) { Redo(i, nullptr); }
    }*/
    return false;
  }
  //Statement i (a journal index) was meant as y (a statement, or a phrase for its like): heard again so. Done?
  bool Replace(int i, uint32_t y) {
    if (i < 0) { corrected = "I don't remember you saying that."; replyFrom = world.replies.size(); return true; }
    if (!Speaker::IsClause(y)) { y = PutFor(journal[i].raw, y); }
    if (!y) { return false; }
    Speaker sp;
    bool ok;
    std::string text = sp.Say(y, ok);
    Redo(i, &text);
    return true;
  }
  //Back to before journal entry i, then it heard as text (nullptr: not at all) and everything after it again
  void Redo(int i, const std::string* text) {
    if (i < 0 || i >= journal.size()) { return; }
    Hold whole;
    std::vector<uint32_t> bad = Tainted(journal[i]);
    std::vector<Heard1> after(journal.begin() + i + 1, journal.end());
    Heard1 e = journal[i];
    uint32_t now = world.speaker, lis = world.listener;
    //tree = e.tree;
    //world = e.world;
    //context = e.context;
    Unhear(journal.size() - i);
    replaying = true;
    anew.clear();
    std::shared_ptr<Ops>* const was = std::exchange(stretch, nullptr);  //each heard again is a hearing of its own, journaled as it was
    const int in = std::exchange(hearing, 0);
    if (text) { Rehear(e.speaker, *text, e.learn); }
    //for (const Heard1& h : after) { Rehear(h.speaker, h.text, h.learn); }
    for (const Heard1& h : after) { if (h.lesson.empty()) { Rehear(h.speaker, h.text, h.learn); } else { TakeAgain(h); } }
    stretch = was;
    hearing = in;
    replaying = false;
    world.speaker = now;
    world.listener = lis;
    Unthink(bad, e.at);
    whysThought = std::min(whysThought, world.whys.size());
    corrected = "I see.";
    replyFrom = world.replies.size();
  }
  static bool Gone(uint32_t t) {  //does t name what's been undone?
    const Term x = terms.Get(t);
    return x.k == TK::Sym ? x.s >= tree.senses.size() || !tree.senses[x.s].live : std::ranges::any_of(x.args, [](uint32_t a) { return Gone(a); });
  }
  //Undoes what the last n sentences heard did (and the thinking after them), newest first: as if never heard.
  //Sentences undone (only this session's last JOURNAL_MAX can be)
  int Unhear(int n = 1) {
    Close();
    Join();
    if (stretch && *stretch) { (*stretch)->Undo(); stretch->reset(); }  //what's being heard now came after them all (words looked up in I meant he was kind): undone first
    int k = 0;
    for (; k < n && !journal.empty(); k++) { journal.back().ops->Undo(); journal.pop_back(); }
    return k;
  }
  //What reading has taken since it began: terms kept, windows read to find where sentences end, sentences heard again for a word that came
  struct Work1 { size_t terms = 0; long windows = 0, again = 0; };
  long again = 0;
  Work1 Work() const { return {terms.terms.size(), Parser::windows, again}; }
  //How many values the journal keeps to undo with (Undo.h): what the sentences changed, not the whole mind
  size_t Noted() { if (noting) { noting->Compact(true); } size_t n = 0; for (const Heard1& h : journal) { n += h.ops->Count(); } return n; }
  void Rehear(uint32_t who, const std::string& text, bool learn) {
    again++;
    world.speaker = who;
    if (!world.ents[who].reference && who != SELF) { world.listener = who; }
    Understand(text, learn);
  }
  //What rests on what e was heard as: the facts it became, conclusions drawn from them (their reasons' premises),
  //explanations of them, reasons asked about with them (fact terms, as stored)
  std::vector<uint32_t> Tainted(const Heard1& e) {
    std::set<uint32_t> bad(e.became.begin(), e.became.end());
    for (bool more = true; more;) {
      more = false;
      for (const Fact& f : world.facts) {
        if (bad.contains(f.term)) { continue; }
        for (const Reason& r : f.why) { if (std::ranges::any_of(r.premises, [&](uint32_t p) { return bad.contains(p); })) { bad.insert(f.term); more = true; break; } }
      }
      for (const World::Hyp& h : world.hyps) { if (bad.contains(h.act) && !bad.contains(h.claim)) { bad.insert(h.claim); more = true; } }
      for (const World::Confirm& k : world.confirming) { if (bad.contains(k.act) && !bad.contains(k.reason)) { bad.insert(k.reason); more = true; } }
    }
    //std::vector<uint32_t> out;
    //std::vector<bool> said(world.ents.size(), true);
    //for (uint32_t b : bad) {
    //  out.push_back(World::Untensed0(b));
    //  out.push_back(World::Untensed0(world.Speakable(b, said)));
    //}
    //return out;
    return {bad.begin(), bad.end()};
  }
  //Its thoughts since moment from with what's bad (Tainted) among their grounds (World::Grounds: what they were
  //drawn from, not what they mention): dropped, with what it said and asked of them
  void Unthink(const std::vector<uint32_t>& bad, int from) {
    std::set<uint32_t> b(bad.begin(), bad.end());
    //auto rests = [&](uint32_t t) { return t && Find(t, [&](uint32_t u) { return b.contains(World::Untensed0(u)); }); };
    auto rests = [&](int i) { return std::ranges::any_of(thoughtWhy[i], [&](uint32_t g) { return b.contains(g); }); };
    for (int i = (int)thoughts.size() - 1; i >= 0; i--) {
      //if (thoughtAt[i] < from || !rests(thoughtTerms[i])) { continue; }
      if (thoughtAt[i] < from || !rests(i)) { continue; }
      std::string s = thoughts[i];
      thoughts.erase(thoughts.begin() + i);
      thoughtTerms.erase(thoughtTerms.begin() + i);
      thoughtAt.erase(thoughtAt.begin() + i);
      thoughtWhy.erase(thoughtWhy.begin() + i);
      std::erase(said, s);
      std::erase(asking, s);
      for (const char* k : {"ask ", "tell ", ""}) { thought.erase(k + s); }
    }
  }

  //Writes the dictionary to dir/dict.bin
  bool Save() { return Fail(tree.Save(dir + "/dict.bin"), "can't write " + dir + "/dict.bin"); }

  //Replaces the dictionary with its text form (see the top of an export). Concept IDs are numbered afresh.
  //Needs only types.txt loaded: LoadTypes() first when there's no dict.bin yet
  bool ImportText(const std::string& text) {
    std::stringstream cap;
    auto* old = std::cerr.rdbuf(cap.rdbuf());
    TypeTree t;
    bool ok = t.FromText(text);
    std::cerr.rdbuf(old);
    if (!ok) { return Fail(false, cap.str().empty() ? "import failed" : cap.str()); }
    t.HeardFrom(tree);  //the text form has no counts: what was heard stays
    tree = t;
    context.Clear();  //old events name old concept IDs
    return true;
  }
  bool Import(const std::string& path) {
    std::ifstream in(path);
    if (!in) { return Fail(false, "can't open " + path); }
    std::stringstream ss;
    ss << in.rdbuf();
    return ImportText(ss.str());
  }
  bool LoadTypes(const std::string& data = "Data") {
    dir = data;
    //return Fail(wtypes.Load(dir + "/types.txt"), "can't load " + dir + "/types.txt");
    if (!Fail(lex.LoadGrammar(lex.LangDir(dir) + "/grammar.txt"), "can't load " + lex.LangDir(dir) + "/grammar.txt")) { return false; }  //word order first
    wtypes.orders = &lex.orders;
    return Fail(wtypes.Load(lex.LangDir(dir) + "/types.txt"), "can't load " + lex.LangDir(dir) + "/types.txt");
  }
  /* The language's mirror image: every order in grammar.txt read backwards, and types.txt's slashes resolved again by
     them (Types.h DIRECTIONS), so reading takes sentences said back to front. Mirror() again turns it back. A test
     that reading goes by the order tables and not by left and right (Data/mirror.txt; Parser.h CombineItems) */
  bool mirrored = false;
  bool Mirror() {
    for (auto& [n, slots] : lex.orders) { std::ranges::reverse(slots); }
    TypeTable t;  //types listed in the same order: the dictionary's senses keep their type ids
    t.orders = &lex.orders;
    if (!t.Load(lex.LangDir(dir) + "/types.txt")) {
      for (auto& [n, slots] : lex.orders) { std::ranges::reverse(slots); }
      return Fail(false, "can't load " + lex.LangDir(dir) + "/types.txt mirrored");
    }
    wtypes = std::move(t);
    mirrored = !mirrored;
    return lex.cons.Load(lex.LangDir(dir) + "/constructions.txt", mirrored);
  }
  //bool LoadIrregular() { return Fail(lex.LoadIrregular(dir + "/irregular.txt"), "can't load " + dir + "/irregular.txt"); }
  bool LoadIrregular() { return Fail(lex.LoadIrregular(lex.LangDir(dir) + "/irregular.txt"), "can't load " + lex.LangDir(dir) + "/irregular.txt"); }

  std::string ExportText() const { return tree.Text(); }
  bool Export(const std::string& path) {
    std::ofstream o(path);
    o << tree.Text();
    return Fail((bool)o, "can't write " + path);
  }

  /******************** UNDERSTANDING ***********************/
  //Each sentence (found by the parse, not by . ! ?: Parser.h SEGMENTING) in order; they and later calls share the working context.
  //learn: count word uses and learn said durations (for two hours) into the tree
  //What a full parse says joins the situation model (World.h): its referents and facts
  /******************** QUOTES ***********************/
  /* Someone's words given as they said them, in quotation marks: "Let me go," said the mouse. The hen asked, "Can you lay
     eggs?" A voice changes there, which the marks stand for (as . does for a pause). Each sentence said is a fact, that
     they said it, with I and you theirs (World::Quote). Who says it is in the words after it (said the mouse), else
     before it (The hen asked,), else whoever spoke before. Quoted with no . , ! ? at its end it's no speech but a name
     for something, and read as its words */
  struct Piece2 { bool quote = false; std::string text, who; };  //who: the clause that says who says it (the mouse said)
  static std::vector<std::string> Spaced(const std::string& s) { std::istringstream in(s); std::vector<std::string> ws; for (std::string w; in >> w;) { ws.push_back(w); } return ws; }
  //The clause that says who says it, its verb put after who does it: said the mouse to the lion => the mouse said, "" if s is none
  std::string Attribution(const std::string& s, bool after) {
    std::vector<std::string> ws = Spaced(s);
    if (ws.size() < 2 || ws.size() > 14) { return ""; }
    auto past = [&](const std::string& w) {
      std::string low = Lower(w);
      for (const Analysis& a : lex.Analyze(low)) { if (std::ranges::contains(a.tags, syms.Get("PAST"))) { return true; } }
      return !lex.Known(low) && lex.VerbEnding(low, true);
    };
    auto who = [&](const std::vector<std::string>& w) {
      std::string all;
      for (const std::string& x : w) { all += Sep(all) + x; }
      uint32_t t = Meaning(all);
      return Speaker::IsClause(t) && Sayer(t) ? all : std::string();
    };
    if (after && past(ws[0])) {  //said the mouse (to the lion)
      for (size_t n = ws.size(); n >= 2; n--) {
        std::vector<std::string> x(ws.begin() + 1, ws.begin() + n);
        x.push_back(ws[0]);
        if (std::string a = who(x); !a.empty()) { return a; }
      }
      return "";
    }
    if (past(ws.back())) { return who(ws); }  //the hen asked
    return "";
  }
  //In a clause that someone says something not said yet: who (the(mouse)), 0 if it's none
  static uint32_t Sayer(uint32_t t) {
    for (Term x = terms.Get(t); x.k == TK::App; x = terms.Get(t)) {
      if (x.args.size() == 2 && IsVerb(x.args[0])) { return x.args[1]; }
      if (x.args.size() == 3 && IsVerb(x.args[0]) && TermStr(x.args[2]) == "_") { return x.args[1]; }
      if (x.args.size() > 3 || IsVerb(x.args[0])) { return 0; }
      t = x.args[1];
    }
    return 0;
  }
  static bool IsVerb(uint32_t h) { const Term& x = terms.Get(h); return x.k == TK::Sym && ((x.s && IsAction(tree.senses[x.s].node)) || (!x.s && syms.Name(x.v).ends_with("*"))); }
  //The same with who and what filled in: PAST(saying(the(mouse))) => PAST(saying(@7, q))
  static uint32_t SaidSo(uint32_t t, uint32_t who, uint32_t q) {
    Term x = terms.Get(t);
    if (x.k != TK::App) { return t; }
    if (IsVerb(x.args[0])) { return MkApp(x.args[0], {who, q}); }
    std::vector<uint32_t> as(x.args.begin() + 1, x.args.end());
    as[0] = SaidSo(as[0], who, q);
    return MkApp(x.args[0], as);
  }
  std::vector<Piece2> Quotes(std::string text) {
    for (const char* q : {"\xE2\x80\x9C", "\xE2\x80\x9D"}) { for (size_t p; (p = text.find(q)) != std::string::npos;) { text.replace(p, 3, "\""); } }
    std::vector<Piece2> out;
    if (std::ranges::count(text, '"') < 2) { return out; }
    std::vector<Piece2> ps;
    for (size_t p = 0; p < text.size();) {
      size_t a = text.find('"', p), b = a == std::string::npos ? a : text.find('"', a + 1);
      if (b == std::string::npos) { ps.push_back({false, text.substr(p), ""}); break; }
      std::string q = text.substr(a + 1, b - a - 1);
      const bool speech = !q.empty() && std::string(".,!?").find(q.back()) != std::string::npos;
      if (a > p) { ps.push_back({false, text.substr(p, a - p), ""}); }
      if (speech) { ps.push_back({true, q, ""}); } else { ps.push_back({false, q, ""}); }
      p = b + 1;
    }
    if (std::ranges::none_of(ps, &Piece2::quote)) { return out; }
    std::string last;
    for (size_t i = 0; i < ps.size(); i++) {
      if (!ps[i].quote) { if (ps[i].text.find_first_not_of(" \t\n") != std::string::npos) { out.push_back(ps[i]); } continue; }
      std::string who;
      bool on = false;  //said the mouse, "...: the same goes on after who says it
      if (i + 1 < ps.size() && !ps[i + 1].quote) {  //after it, up to where its sentence ends
        std::string& s = ps[i + 1].text;
        size_t e = s.find_first_of(".!?,");
        who = Attribution(s.substr(0, e), true);
        if (!who.empty()) { on = e != std::string::npos && s[e] == ','; s = e == std::string::npos ? "" : s.substr(e + 1); }
      }
      if (who.empty() && !out.empty() && !out.back().quote) {  //before it: the last words to a , or :
        std::string& s = out.back().text;
        size_t z = s.find_last_not_of(" \t\n");
        if (z != std::string::npos && (s[z] == ',' || s[z] == ':')) {
          size_t b = s.find_last_of(".!?", z);
          b = b == std::string::npos ? 0 : b + 1;
          who = Attribution(s.substr(b, z - b), false);
          if (!who.empty()) { s = s.substr(0, b); if (s.find_first_not_of(" \t\n") == std::string::npos) { out.pop_back(); } }
        }
      }
      if (who.empty()) { who = last; }
      last = who;
      std::string q = ps[i].text;
      if (on && i + 2 < ps.size() && ps[i + 2].quote && ps[i + 1].text.find_first_not_of(" \t\n") == std::string::npos) { q += " " + ps[i + 2].text; ps.erase(ps.begin() + i + 1, ps.begin() + i + 3); }
      out.push_back({!who.empty(), q, who});
    }
    return out;
  }
  //Looks up what's heard and not known, and reads what the things among it are, before what's told goes on
  void LookUpAll(Heard& h) {
    std::vector<std::string> nouns;
    int from = 0;  //UsedAs
    for (int i = 0; i < h.toks.size(); i++) {
      if ((KnownWord(h.toks[i]) && !OnlyForm(h, i, from) && !FormToo(h, i, from)) || (i > 0 && std::isupper((unsigned char)h.toks[i][0]))) { continue; }
      if (!language && Bare(h.toks, i) && Proper(Lower(h.toks[i]))) {  //john: someone (the john: a kind), read as a name
        h.toks[i][0] = std::toupper((unsigned char)h.toks[i][0]);
        continue;
      }
      if (i == 0 && std::isupper((unsigned char)h.toks[i][0]) && std::ranges::any_of(world.ents, [&](const Entity& e) { return e.name && syms.Name(terms.Get(e.name).v) == h.toks[i] + "*"; })) { continue; }  //Goldilocks woke up: whoever is called that, not the plant
      if (!i && !language && std::isupper((unsigned char)h.toks[i][0]) && lex.NameSex(h.toks[i]) && !lex.Known(Lower(h.toks[i])) && (h.toks.size() < 2 || InBranch(Lower(h.toks[1]), "determiner").empty())) { continue; }  //Jack woke up: no jack
      hush = i == 0 && std::isupper((unsigned char)h.toks[i][0]);  //maybe someone's name: not sent anywhere
      UsedAs(h, i, from);
      uint32_t n = LookUp(h.toks[i]);
      hush = false;
      if (n && !defining && IsNoun(n)) { nouns.push_back(h.toks[i]); }
    }
    if (language) {  //what a hérisson is: the word English has for it, read there (Speaking)
      std::vector<std::string> theirs;
      for (const std::string& w : nouns) { for (const Analysis& a : lex.Analyze(Lower(w))) { for (uint32_t s : tree.WordSenses(a.lemma, language)) { if (const uint32_t e = IsNoun(tree.senses[s].node) ? tree.WordFor(tree.senses[s].node, 0) : 0; e && looked.insert("defined " + Lower(tree.Spell(e))).second) { theirs.push_back(Lower(tree.Spell(e))); } } } }
      nouns = theirs;
    }
    if (!defining && hearing <= 1) { Reconsider(); }  //THINKING BETTER OF A MEANING
    for (const auto& [w, d] : std::exchange(toTell, {})) { if (std::ranges::any_of(nouns, [&](const std::string& x) { return x == w || std::ranges::any_of(lex.Analyze(Lower(x)), [&](const Analysis& a) { return a.lemma == w; }); })) { if (d.second.empty()) { ReadOpening(w); continue; } ReadDefinition(w, d.second.starts_with("=") ? d.second.substr(1) : SaidOf(w, d.second), d.first); } }  //what a pig is, before the story goes on (PLACING WORDS)
    if (!defining && hearing <= 1) { SendOut(); }  //all of a text's words together
  }
  /******************** ANOTHER MEANING ***********************/
  /* A word it knows may mean something else: it's heard as a part of speech it isn't known as (to bat the ball, knowing only the
     thing: bat**), or as a thing it's never been heard as, by what has nothing to do with it (a period of time: Doubted). It's looked
     up as an unknown one is, each time it's said so: of its meanings, the one that says most of what it's said with there (to bat an
     eye: a wink, briefly shutting the eye). What the source's own examples say it goes with counts from then on (Exemplify)
       A word known only as a doing and heard as a thing (I saw a fly) is doubted too; with nothing that says what thing, it's one of a
       kind not known yet (AsThing)
       PROBLEM: only the parts of speech the parse guessed are doubted: a sentence it reads otherwise, wrongly, isn't */
  std::set<std::string> anew;  //word, part and what it was said with: looked up already
  struct Doubt { std::string tok, word; Use use; std::vector<std::string> with; uint32_t known = 0; };  //known: a doing it has from a source, that another of the word's may say better
  //The words of t that may mean something else here
  std::vector<Doubt> Doubts(const Reading& r, const std::vector<std::string>& sen) {
    std::vector<Doubt> out;
    const auto token = [&](const std::string& w) { for (const std::string& k : sen) { if (Lower(k) == w || std::ranges::any_of(lex.Analyze(Lower(k)), [&](const Analysis& a) { return a.lemma == w; })) { return Lower(k); } } return w; };
    const auto words = [&](auto&& me, uint32_t t, std::vector<std::string>& to) -> void {  //the things and doings in t
      const Term x = terms.Get(t);
      for (uint32_t a : x.args) { me(me, a, to); }
      if (x.k != TK::Sym) { return; }
      std::string w = x.s ? tree.Spell(x.s) : syms.Name(x.v);
      const bool guess = w.ends_with("*");
      Unstar(w);
      const uint32_t b = x.s ? tree.BranchNode(tree.senses[x.s].node) : 0;
      if (guess || b == CORE(noun) || (b == CORE(action) && tree.senses[x.s].node != CORE(being))) { to.push_back(Lower(w)); }
    };
    bool asked = false;
    std::function<void(uint32_t)> look = [&](uint32_t t) {
      const Term x = terms.Get(t);
      if (x.k == TK::Lam) { look(x.args[0]); return; }
      if (x.k != TK::App) { return; }
      asked |= World::HeadIs(t, "QUESTION");
      for (uint32_t a : x.args) { look(a); }
      const Term h = terms.Get(x.args[0]);
      for (size_t i = 1; i < x.args.size(); i++) {  //I saw a fly, knowing only that birds fly: a thing (AsThing)
        const Term y = terms.Get(x.args[i]);
        const std::string w1 = y.k == TK::Sym ? syms.Name(y.v) : "";  //(it has the sense it's known in)
        if (!w1.ends_with("**") || (h.k == TK::Sym && h.s && tree.senses[h.s].node == CORE(being) && i == 2)) { continue; }
        const std::string w = Lower(w1.substr(0, w1.size() - 2));
        Doubt d{token(w), w, {}, {}};
        words(words, r.terms[0], d.with);
        std::erase(d.with, d.word);
        d.use.part = "noun";
        for (uint32_t n : Named(d.with)) { AddNew(d.use.with, n); }  //(given its whole sentence here, more words went wrong than right: 6 of 212, 2; it's weighed by it after, WhichOne)
        out.push_back(d);
      }
      std::string w = h.k == TK::Sym ? syms.Name(h.v) : "";
      if (w.ends_with("**") && x.args.size() > 2) {  //a doing: its objects tell which
        w.resize(w.size() - 2);
        Doubt d{token(w), w, {}, {}};
        d.use.part = "action";
        d.use.objects = (int)x.args.size() - 2;
        for (size_t i = 2; i < x.args.size(); i++) { words(words, x.args[i], d.with); }
        out.push_back(d);
      } else if (const uint32_t v = h.k == TK::Sym && h.s ? tree.senses[h.s].node : 0; v && x.args.size() > 2 && IsAction(v) && tree.nodes[v].props.contains("from")) {
        const std::string sp = Lower(tree.Spell(h.s));
        Doubt d{token(sp), sp, {}, {}, v};
        d.use.part = "action";
        d.use.objects = (int)x.args.size() - 2;
        for (size_t i = 2; i < x.args.size(); i++) { words(words, x.args[i], d.with); }
        std::erase(d.with, d.word);
        if (!d.with.empty()) { out.push_back(d); }
      }
      if (asked && h.k == TK::Sym && h.s && tree.senses[h.s].node == CORE(being)) { return; }  //is a hole a physical thing? it needn't be
      for (size_t i = 1; i < x.args.size(); i++) {
        const uint32_t s = ArgSense(x.args[i]), n = s ? tree.senses[s].node : 0;
        if (!n || !SaidAs(n, "thing")) { continue; }
        Doubt d{token(Lower(tree.Spell(s))), Lower(tree.Spell(s)), {}, {}};
        words(words, t, d.with);
        std::erase(d.with, d.word);
        std::vector<uint32_t> with = Named(d.with);
        if (!Doubted(n, with)) { continue; }
        d.use.part = "noun";
        d.use.with = with;
        out.push_back(d);
      }
    };
    for (uint32_t t : r.terms) { look(t); }
    return out;
  }
  void MeantElse(const std::vector<std::string>& sen) {
    for (int tries = 0; tries < 3; tries++) {  //one known, the rest reads otherwise
      const Reading r = ReadAside(sen);
      if (!r.full) { return; }
      bool learned = false;
      for (Doubt& d : Doubts(r, sen)) {
        std::string key = d.word + " " + d.use.part;
        for (const std::string& w : d.with) { key += " " + w; }
        if (anew.contains(key)) { continue; }
        d.use.words = {d.with.begin(), d.with.end()};
        if (d.use.part == "action") { d.use.to = d.use.words; }
        d.use.again = true;
        uses[d.tok] = uses[d.word] = d.use;
        if (Another(d)) { learned = true; }
        else if (d.use.part == "noun" && !lackNow.contains(d.tok) && AsThing(d.word)) { learned = true; }
        if (!lackNow.contains(d.tok)) { anew.insert(key); }
      }
      if (!learned) { return; }
    }
  }
  /* A frog eats flies, knowing only that birds fly, reads as two sentences (it eats. flies), and neither has a word to doubt. So a doing
     said as someone does it (flies), right after one that's done to things (eats), is doubted before the sentences are found */
  void ThingsDone(const std::vector<std::string>& toks) {
    for (size_t i = 1; i < toks.size(); i++) {
      const std::string low = Lower(toks[i]);
      std::string lemma;
      bool other = false;
      for (const Analysis& a : lex.Analyze(low)) { if (a.need == "verb" && a.lemma != low) { lemma = a.lemma; } else { other = true; } }
      if (lemma.empty() || other || lex.InRole("definition-light", lemma) || std::ranges::none_of(lex.Unending(low), [](const auto& x) { return x.second.starts_with("PLURAL"); }) || anew.contains(lemma + " noun")) { continue; }
      if (std::ranges::any_of(tree.WordSenses(lemma, language), [](uint32_t s) { return IsNoun(tree.senses[s].node); })) { continue; }
      std::string v;
      for (const Analysis& a : lex.Analyze(Lower(toks[i - 1]))) { if (a.need == "verb" && std::ranges::any_of(tree.WordSenses(a.lemma, language), [](uint32_t s) { return std::ranges::any_of(tree.senses[s].types, [](const auto& x) { return wtypes.types[x.first].name == "action.trans"; }); })) { v = a.lemma; } }
      if (v.empty()) { continue; }
      Doubt d{low, lemma, {}, {v}};
      if (i > 1) { d.with.push_back(Lower(toks[i - 2])); }
      d.use.part = "noun";
      d.use.with = Named(d.with);
      d.use.words = {d.with.begin(), d.with.end()};
      d.use.again = true;
      uses[d.tok] = uses[d.word] = d.use;
      if (!Another(d) && !lackNow.contains(d.tok)) { AsThing(d.word); }
      if (!lackNow.contains(d.tok)) { anew.insert(lemma + " noun"); }
    }
  }
  /******************** WHICH IS MEANT ***********************/
  /* A thing's word that has several meanings on its page is taken in one of them each time it's said, known or not: page by page its
     meanings are weighed against the sentence (Weighed), those it has a concept of and those it hasn't. One of the latter, clearly likelier
     (NEW_W), is learned as another concept of the word: a letter to her mother, knowing only the alphabet's. The sentence is then read with
     the word meaning that and nothing else (Lexicon::meant). What's been talked about is likely still what's meant (TALKED_W)
       PROBLEM: only things; a doing's meanings are told apart by what they're done to (Doubts)
       PROBLEM: only words whose page it has: one the dictionary came with isn't asked for */
  //Which of its page's meanings each concept of a word is, as numbers from 0; -1 none it can tell
  static constexpr float OWN_FAR = 0.05f;  //the dictionary's own is mostly one of the first
  std::map<uint32_t, int> MeaningsOf(const std::string& word, const Entry& e) {
    std::map<uint32_t, int> out;
    std::vector<uint32_t> rest;
    std::set<int> had;
    const auto may = [&](const Meant& m) { return m.lang == "en" && PartNode(m.part) == CORE(noun) && m.forms.empty() && m.of.empty() && !(m.text.empty() && m.over.empty()); };
    for (uint32_t s : tree.WordSenses(word, language)) {
      const uint32_t n = tree.senses[s].node;
      if (!IsNoun(n) || out.contains(n)) { continue; }
      const Prop* f = std::as_const(tree).nodes[n].props.contains("from") ? tree.PropOf(n, "from") : nullptr;
      int i = f && f->words.size() > 2 && f->words[1] == word ? std::atoi(f->words[2].c_str()) - 1 : -1;
      if (const Prop* p = i < 0 && tree.nodes[n].props.contains("meaning") ? tree.PropOf(n, "meaning") : nullptr; p && p->range) { i = (int)p->typ - 1; }  //the dictionary says which: hole (meaning 1)
      out[n] = i;
      if (i >= 0) { had.insert(i); } else { rest.push_back(n); }
    }
    for (int pass = 0; pass < 3; pass++) {  //the dictionary's own: by its kind, then as what's over it goes with what's said, the first when nothing's known of it
      for (uint32_t n : rest) {
        if (out[n] >= 0) { continue; }
        const uint32_t up = tree.nodes[n].parent;
        float best = -1e9f;
        std::set<std::string> over;
        for (uint32_t k = up; pass == 1 && k && k != CORE(thing) && k != CORE(noun); k = tree.nodes[k].parent) { over.merge(company.Bases(Lower(tree.Name(k)))); }
        for (int i = 0; i < (int)e.means.size(); i++) {
          const Meant& m = e.means[i];
          if (!may(m) || had.contains(i)) { continue; }
          if (pass == 0) { if (const uint32_t k = up == CORE(thing) ? 0 : KindSaid(m, CORE(noun)); k && tree.Is(k, up)) { out[n] = i; break; } continue; }
          if (pass == 1) { if (const float x = over.empty() || !Kept1() ? 0 : company.Bear(Says(m), over) - OWN_FAR * i; x > best) { best = x; out[n] = i; } continue; }
          if (up == CORE(thing)) { out[n] = i; break; }
        }
        if (out[n] >= 0) { had.insert(out[n]); }
      }
    }
    return out;
  }
  /* Two meanings as likely, and nothing alike (John saw a bat: an animal, a club), are a doubt: kept, asked about before anything else it
     wonders (AskWhich), and settled by the answer or by what's said later (its sentence heard again). Doubts should be few: people know what's
     meant as it's said, but where it could truly be either */
  struct Unsure { std::string word; size_t is = 0, other = 0; float by = 0; std::vector<std::string> sen; std::string a, b; };  //by: how much likelier the one taken is; a, b: what each is
  static inline float UNSURE = 0.1f;    //likelier by less, it's a doubt
  static inline float SILENT = 0.1f, SILENT_BY = 0.6f;  //a sentence that says less than SILENT for either of two words spelled alike says nothing: only their order on the page (at most SILENT_BY) told them apart
  static inline float OFTEN_W = 0, PLACE_SAID = 0.25f, RIVAL_LEAST = 0.5f;  //what how common a meaning is counts, and its place on the page beside that; one said less than RIVAL_LEAST as often is no one's first thought
  static constexpr float WHICH_W = 1;   //how much it wants to know which
  std::vector<Unsure> unsure;           //not settled yet
  Unsure whichAsked;                    //what it just asked, till something's said
  //What m is, in a word or two: an animal, a club. "" when it can't be said short
  std::string KindWord(const Meant& m) {
    if (const std::vector<std::string> ways = Gist::Ways(m.text); !ways.empty()) {  //as the definition puts it: a hole, not a place
      const Gist g = Gist::Of(ways[0], CORE(noun));
      if (g.node && g.node != CORE(thing) && !g.word.empty()) { return g.word; }
      if (const Entry* e = g.node || g.lacks.empty() ? nullptr : Have(g.lacks); e && e->there) { return g.lacks; }
    }
    if (const uint32_t k = KindSaid(m, CORE(noun)); k && k != CORE(thing)) { return tree.Name(k); }
    const std::string t = Source1::Trim(m.text.substr(0, m.text.find_first_of(",;(")));
    if (!t.empty()) { return t.contains(' ') ? "" : t; }  //"each of the either" is no kind
    std::string out;
    size_t deep = 0;
    for (const std::string& l : m.links) {  //a mammal rather than a family: the narrowest it's linked to
      const auto look = [&](uint32_t n, size_t more) { if (const size_t d = n && IsNoun(n) && n != CORE(thing) ? tree.Lineage(n).size() + more : 0; d > deep) { deep = d; out = Lower(l); } };
      for (uint32_t s : tree.WordSenses(Lower(l), language)) { look(tree.senses[s].node, 0); }
      if (!lex.Known(Lower(l))) { if (const Entry* e = Have(Lower(l))) { for (const Meant& x : e->means) { if (x.lang == "en" && PartNode(x.part) == CORE(noun) && !x.text.empty()) { look(KindSaid(x, CORE(noun)), 1); break; } } } }  //by its page
    }
    return out;
  }
  //The likeliest meaning but i that's something else altogether, into d. False: there's none
  bool Rival(const Entry& e, const std::map<size_t, float>& cost, size_t i, const Use& u, Unsure& d) {
    if (!cost.contains(i)) { return false; }
    const uint32_t mine = KindSaid(e.means[i], CORE(noun));
    d.by = 1e9f;
    const auto first = [&](size_t k) { for (size_t j = 0; j < k; j++) { if (e.means[j].origin == e.means[k].origin && e.means[j].lang == e.means[k].lang && PartNode(e.means[j].part) == CORE(noun) && e.means[j].forms.empty()) { return false; } } return e.means[k].labels.empty(); };
    const bool silent = first(i) && Keeps(e.means[i], u) < SILENT;
    for (const auto& [k, x] : cost) {
      const Meant& m = e.means[k];
      float by = std::max(0.0f, x - cost.at(i));
      if (k != i && silent && by < SILENT_BY && first(k) && Keeps(m, u) < SILENT) { by = 0; }  //John saw a bat
      if (k == i || by >= d.by || PartNode(m.part) != CORE(noun) || !m.of.empty() || Common(u.itself, m) < RIVAL_LEAST * Common(u.itself, e.means[i])) { continue; }
      const uint32_t its = KindSaid(m, CORE(noun));
      if (m.origin == e.means[i].origin || (its && mine && (tree.Is(its, mine) || tree.Is(mine, its)))) { continue; }  //one word: what it's come to mean besides (a lion, someone brave) is no one's first thought
      d.by = by;
      d.other = k;
    }
    if (d.by >= 1e8f) { return false; }
    d.is = i;
    d.a = KindWord(e.means[i]);
    d.b = KindWord(e.means[d.other]);
    return !d.a.empty() && !d.b.empty() && d.a != d.b;
  }
  void Doubtful(const std::string& word, const Entry& e, const std::map<size_t, float>& cost, size_t i, const Use& u) {
    std::erase_if(unsure, [&](const Unsure& x) { return x.word == word; });
    Unsure d;
    if (!Rival(e, cost, i, u, d) || d.by >= UNSURE) { return; }
    d.word = word;
    d.sen = u.sen;
    unsure.push_back(d);
  }
  std::string AskWhich() {
    for (const Unsure& d : unsure) {
      const std::string s = "By " + d.word + ", do you mean " + Speaker::Article(d.a) + " " + d.a + " or " + Speaker::Article(d.b) + " " + d.b + "?";
      if (!thought.insert(s).second || !world.Worth(s, WHICH_W)) { continue; }
      whichAsked = d;
      return s;
    }
    return "";
  }
  //What was said to it, if that says which: the animal. Something else said, it's no answer
  bool WhichSaid(const std::string& text, std::vector<std::string>& out) {
    if (whichAsked.word.empty()) { return false; }
    const Unsure d = std::exchange(whichAsked, {});
    const Entry* e = Have(d.word);
    if (!e || text.contains('?') || std::max(d.is, d.other) >= e->means.size()) { return false; }
    const auto fits = [&](size_t i, const std::string& kind) {
      const uint32_t k = KindSaid(e->means[i], CORE(noun));
      const std::set<std::string> says = Says(e->means[i]);
      int n = 0;
      for (const std::string& w : Learned::Tokens(text)) {
        std::set<std::string> as = company.Bases(Lower(w));
        as.insert(Lower(w));
        for (const Analysis& a : lex.Analyze(Lower(w))) { as.insert(a.lemma); }
        n += as.contains(Lower(kind));
        for (const std::string& b : as) {
          if (b == d.word) { continue; }
          n +=  says.contains(b) || (k && std::ranges::any_of(tree.WordSenses(b, language), [&](uint32_t s) { const uint32_t x = tree.senses[s].node; return IsNoun(x) && x != CORE(thing) && tree.Is(k, x); }));
        }
      }
      return n;
    };
    const int a = fits(d.is, d.a), b = fits(d.other, d.b);
    if (a == b) { return false; }
    std::erase_if(unsure, [&](const Unsure& u) { return u.word == d.word; });
    if (b > a) { HearAgainAs(d.word, d.other, d.sen); }
    out.push_back("I see.");
    return true;
  }
  //The sentence word was in, heard again with that meaning (Arrive)
  void HearAgainAs(const std::string& word, size_t i, const std::vector<std::string>& sen) {
    std::string tok = word;
    const auto its = std::ranges::find_if(journal, [&](const Heard1& h) {
      const std::vector<std::string> ws = Spaced(h.text);
      return std::ranges::any_of(ws, [&](const std::string& w) { for (const Analysis& a : lex.Analyze(Lower(w))) { if (a.lemma == word && IsIn(w, sen)) { tok = Lower(w); return true; } } return false; });
    });
    if (its == journal.end()) { return; }
    better[word] = i;
    its->lacks.push_back(tok);
    came = true;
  }
  //The words it isn't sure of the meaning of: bat: animal or club
  std::vector<std::string> InDoubt() const { std::vector<std::string> out; for (const Unsure& d : unsure) { out.push_back(d.word + ": " + d.a + " or " + d.b); } return out; }
  bool SeveralMeanings(const std::string& word, const Entry& e) {
    int n = 0;
    for (const Meant& m : e.means) { n += m.lang == "en" && PartNode(m.part) == CORE(noun) && m.forms.empty() && !m.text.empty(); }
    return n > 1;
  }
  void WhichMeant(const std::vector<std::string>& sen) {
    lex.meant.clear();
    const Reading r = ReadAside(sen);
    if (!r.full) { return; }
    std::vector<std::pair<std::string, uint32_t>> said;  //its things, as taken
    std::function<void(uint32_t)> walk = [&](uint32_t t) {
      const Term x = terms.Get(t);
      for (uint32_t a : x.args) { walk(a); }
      if (x.k == TK::Sym && x.s && IsNoun(tree.senses[x.s].node) && !std::string_view(syms.Name(x.v)).ends_with("*")) { AddNew(said, std::pair{Lower(tree.Spell(x.s)), (uint32_t)tree.senses[x.s].node}); }
    };
    for (uint32_t t : r.terms) { walk(t); }
    for (const auto& [word, node] : said) {
      const Entry* e = word.contains(' ') ? nullptr : Have(word);
      if (!e || !e->there || !SeveralMeanings(word, *e)) { continue; }
      Use said1;
      said1.sen = sen;
      said1.itself = word;
      if (Twice(said1)) { continue; }  //the bat with the bat: may be two
      if (const uint32_t n = WhichOne(word, node, Entry(*e), r, sen); n) { lex.meant[word] = n; }
    }
  }
  //Is one of kind n being talked of?
  static bool Spoken1(uint32_t n) { return std::ranges::any_of(world.ents, [&](const Entity& e) { return !e.hidden && e.Kind() == n; }); }
  uint32_t WhichOne(const std::string& word, uint32_t node, const Entry& e, const Reading& r, const std::vector<std::string>& sen) {
    Use u = Use::Of(r, {word}, node);
    if (u.part != "noun") { return 0; }
    u.sen = sen;
    u.itself = word;
    std::map<uint32_t, int> known = MeaningsOf(word, e);
    if (known.size() == 1 && known.begin()->second < 0) { return 0; }  //what the one it knows is can't be told
    std::set<std::string> in;
    bool waits = false;
    if (const auto it = better.find(word); it != better.end()) {  //settled already
      for (const auto& [n, i] : known) { if (i == (int)it->second) { return n; } }
      Hold whole;
      return Place(word, u, false, in, waits);
    }
    if (known.contains(node) && Spoken1(node)) { return node; }  //the shoe spoken of before
    const bool was = std::exchange(noAsking, true);
    picked = {};
    knownAs.clear();
    for (const auto& [n, i] : known) { if (i >= 0) { knownAs[i] = n; } }
    const uint32_t to = Place(word, u, true, in, waits);
    knownAs.clear();
    noAsking = was;
    if (!to || waits || !picked.src) { return 0; }
    const Picked p = picked;
    std::map<size_t, float> cost;
    for (const auto& [x, k] : p.order) { const auto [it, fresh] = cost.try_emplace(k, x); if (!fresh) { it->second = std::min(it->second, x); } }
    uint32_t best = 0;
    float least = 1e9f;
    for (const auto& [n, i] : known) {
      float x = i >= 0 && cost.contains(i) ? cost[i] : 1e8f;
      if (context.act.contains(n) && context.act[n] > 0) { x -= TALKED_W; }
      if (n == node) { x -= AS_READ; }  //what's been talked about has told already: a baseball game. the bat was old
      if (x < least) { least = x; best = n; }
    }
    if (known.contains(node) && known[node] >= 0 && !cost.contains(known[node])) { return node; }  //not weighed: nothing's against it
    const float its = cost.contains(p.i) ? cost[p.i] : 1e9f;
    if (std::ranges::any_of(known, [&](const auto& k) { return k.second == (int)p.i; }) || least - its < NEW_W * (best && known[best] >= 0 && e.means[known[best]].origin == e.means[p.i].origin ? SHADE : 1) || Keeps(Have(word)->means[p.i], u) < SAYS_NEW) {
      if (best && known[best] >= 0) { Doubtful(word, e, cost, known[best], u); }
      return best;
    }
    Doubtful(word, e, cost, p.i, u);
    in.clear();
    Hold whole;
    better[word] = p.i;
    const uint32_t n = Place(word, u, false, in, waits);
    better.erase(word);
    return n ? n : best;
  }

  /* A word heard as a thing's, that nothing says is one: a thing, of a kind not known yet. What's told or read of it later moves it to
     where it belongs (BECOMING MORE SPECIFIC) */
  uint32_t AsThing(const std::string& word) {
    if (language || std::ranges::any_of(tree.WordSenses(word, language), [](uint32_t s) { return IsNoun(tree.senses[s].node); })) { return 0; }
    Hold whole;
    std::string why;
    const uint32_t n = tree.Define(word, CORE(thing), "thing", why);
    if (n) { tree.nodes[n].props["from"].words = {"use", word, "0"}; }
    return n;
  }
  /******************** TWO-WORD VERBS ***********************/
  /* put on, take off: a verb and a little word that mean something together (Lexicon.h TWO-WORD VERBS). Met side by side, or round an
     object, they're looked up together, and which of the pair's meanings it is, if any, what it's done to tells: a hat is clothing, and
     to put on is to put clothing on one's body. The pair is learned when its meaning speaks of the object or a kind of it, or when the
     words by themselves make no sentence (the plane took off); so John ran up the hill stays running, and up the hill.
     Learned, it's expected to be done to that kind of thing from then on, as if heard so (EXAMPLE_W)
       PROBLEM: only pairs its dictionary has: a source isn't asked for the pair yet */
  static constexpr int TWO_FAR = 5;  //words an object between them may have
  //Kinds of what word may name, all the way up but the topmost: chemise: shirt, garment, clothing ..., folder, book
  std::set<std::string> KindNames(const std::string& word, int deep = 0) {  //deep: so many pages from the word: a shoe is footwear, that's clothing
    std::set<std::string> out;
    if (const std::vector<uint32_t> ss = tree.WordSenses(Lower(word), language); !ss.empty() && std::ranges::none_of(ss, [](uint32_t s) { return IsNoun(tree.senses[s].node); })) { return out; }  //first: when, no thing it's done to
    for (const Analysis& a : lex.Analyze(Lower(word))) {
      for (uint32_t s : tree.WordSenses(a.lemma, language)) {
        for (uint32_t n = tree.senses[s].node; n && IsNoun(n) && n != CORE(thing) && n != CORE(noun); n = tree.nodes[n].parent) { out.insert(Lower(tree.Name(n))); }
      }
    }
    if (language) {  //chemise: what a shirt is, by its page
      const std::set<std::string> own = out;
      Speaking english(*this, "en");
      for (const std::string& w : own) { out.merge(KindNames(w, deep)); }
      return out;
    }
    std::set<std::string> as{Lower(word)};  //shoes: in someone's shoes, or more than one shoe
    for (const Analysis& a : lex.Analyze(Lower(word))) { as.insert(a.lemma); }
    const std::string low = Lower(word), end = Speaker::Inflect("x", Speaker::PLURAL).substr(1);
    if (low.size() > end.size() && low.ends_with(end)) { for (const std::string& st : Lexicon::Stems(low.substr(0, low.size() - end.size()))) { as.insert(st); } }
    for (const std::string& w : as) {  //by its page: what it's a sort of, what it is and what it's about: a hat: a covering, headwear, clothing
      out.insert(w);
      const Entry* e = Have(w);
      int n = 0;
      for (size_t i = 0; e && e->there && i < e->means.size() && n < 3; i++) {
        const Meant& m = e->means[i];
        if (m.lang != "en" || PartNode(m.part) != CORE(noun) || !m.forms.empty()) { continue; }
        n++;
        for (const std::string& x : m.over) { out.insert(Lower(x)); }
        for (const std::string& x : m.labels) { for (Source1* s : WordSources()) { if (s->name == e->source && s->LabelOf(x).empty()) { out.insert(Lower(x)); } } }  //its subject: clothing
        if (const std::vector<std::string> ways = Gist::Ways(m.text); !ways.empty()) { const Gist g = Gist::Of(ways[0], CORE(noun)); if (!g.word.empty()) { out.insert(g.word); } if (!g.lacks.empty()) { out.insert(g.lacks); } }
        for (uint32_t k = KindSaid(m, CORE(noun)); k && k != CORE(thing) && k != CORE(noun); k = tree.nodes[k].parent) { out.insert(Lower(tree.Name(k))); }
      }
      if (e) { for (const std::string& x : e->topics) { out.insert(Lower(x)); for (const auto& [stem, f] : lex.Unending(Lower(x))) { if (f == "PLURAL") { out.insert(stem); } } } }
    }
    if (deep < 2) { for (const std::string& w : std::set<std::string>(out)) { if (!as.contains(w) && Matters(w) && tree.WordSenses(w, language).empty() && Have(w)) { out.merge(KindNames(w, deep + 1)); } } }
    return out;
  }
  //Those of names that text speaks of
  std::set<std::string> SpokenOf(const std::string& text, const std::set<std::string>& names) {
    std::set<std::string> out;
    for (const std::string& n : names) { if (Matters(n) && Saying(text, {n})) { out.insert(n); } }
    return out;
  }
  //n is done to things of these kinds: heard so
  void DoneTo(uint32_t n, const std::set<std::string>& kinds) {
    std::vector<uint32_t> ks;
    for (const std::string& k : kinds) { std::string b; if (Gist::Nodes(k, CORE(noun), b).empty()) { LookUp(k); } for (uint32_t x : KindsOf(k)) { ks.push_back(x); } }
    for (uint32_t k : ks) { tree.Hear(n, 1, k, EXAMPLE_W / ks.size()); }
    if (!ks.empty()) { tree.Relearn(n); }
  }
  bool Little(const std::string& w) const { return Gist::In(w, CORE(preposition)) || lex.InRole("particles-guessed", w) || std::ranges::any_of(tree.WordSenses(w, language), [](uint32_t s) { return Speaker::HasType(SenseWord(s), "adverb.particle"); }); }
  //all: a whole text, not cut into sentences yet (where one ends goes by what's known): only those what they're done to tells
  void TwoWordVerbs(const std::vector<std::string>& sen, bool all = false) {
    for (int i = 0; i + 1 < (int)sen.size(); i++) {
      std::string v;
      for (const Analysis& a : lex.Analyze(Lower(sen[i]))) { if (a.need == "verb" && lex.HasClass(a.lemma, "verb")) { v = a.lemma; } }
      int j = i + 1;
      while (j < (int)sen.size() && j <= i + TWO_FAR && !Little(Lower(sen[j]))) { j++; }
      if (v.empty() || j >= (int)sen.size() || j > i + TWO_FAR) { continue; }
      const std::string p = Lower(sen[j]), two = v + " " + p;
      const Entry* page = Have(two);
      if (!page || !page->there) { continue; }
      const Entry e = *page;
      std::vector<size_t> ss;
      Source1* src = nullptr;
      for (Source1* s : WordSources()) { if (s->name == e.source) { src = s; } }
      for (size_t i = 0; i < e.means.size(); i++) { const Meant& m = e.means[i]; if (m.lang == "en" && PartNode(m.part) == CORE(action) && m.forms.empty() && m.of.empty() && std::ranges::none_of(m.labels, [&](const std::string& l) { return src && src->LabelOf(l) == "old"; })) { ss.push_back(i); } }
      if (ss.empty() || !src) { continue; }
      std::set<std::string> kinds;  //of the thing it's done to: between them, or right after; or what it was done to, said before (the hat was put on)
      const auto being = [&](int k) { return k >= 0 && std::ranges::any_of(lex.Analyze(Lower(sen[k])), [](const Analysis& a) { return a.need == "verb" && std::ranges::any_of(tree.SensesOf(a.lemma), [](uint32_t s) { return tree.senses[s].node == CORE(being); }); }); };
      const int was = being(i - 1) ? i - 1 : being(i - 2) ? i - 2 : -1;
      if (was >= 0) { for (int k = was - 1; k >= std::max(0, was - TWO_FAR) && !Little(Lower(sen[k])); k--) { kinds.merge(KindNames(sen[k])); } }
      else for (int k = j == i + 1 ? j + 1 : i + 1; k < (j == i + 1 ? std::min((int)sen.size(), j + 1 + TWO_FAR) : j) && !Little(Lower(sen[k])); k++) { kinds.merge(KindNames(sen[k])); }
      std::string key = two;
      for (const std::string& k : kinds) { key += " " + k; }
      if (anew.contains(key)) { continue; }
      if (!all) { anew.insert(key); }
      const Meant* best = nullptr;
      size_t which = 0;
      std::set<std::string> said;
      for (size_t i : ss) {
        const Meant& m = e.means[i];
        if (const std::string t = TypesOf(*src, m, CORE(action)); !t.empty() && !t.contains("action.trans")) { continue; }  //done to nothing
        std::string text = m.text;
        for (const std::string& w : m.links) { text += " " + w; }
        if (const std::set<std::string> x = SpokenOf(text, kinds); x.size() > said.size()) { said = x; best = &m; which = i; }
      }
      if (!best && all) { continue; }
      if (!best) {
        Scratch tried;  //(Term.h LETTING TERMS GO)
        const Reading r = ReadAside(sen);
        if (r.full && (Speaker::IsClause(r.terms[0]) || TermStr(r.terms[0]).contains("QUESTION(")) && !TermStr(r.terms[0]).contains(p + "*")) { continue; }
        best = &e.means[which = ss[0]];
      }
      Hold whole;
      Gist g;
      std::set<std::string> in;
      bool waits = false;
      uint32_t to = Where(*src, *best, two, CORE(action), g, false, in, waits);
      if (!to || waits) { to = CORE(action); }
      if (const uint32_t n = Put(*src, e, *best, which, to, CORE(action), TypesOf(*src, *best, CORE(action)))) { DoneTo(n, said); }
    }
  }
  /* A thing named after something, of two words, is one word more than its two: a Venus flytrap is no flytrap of someone called Venus.
     Learned before either of the two is looked up. PROBLEM: only what a source was asked before: not asked, for it may be
     someone's name (Hush) */
  bool TwoWordNouns(const std::vector<std::string>& sen) {
    bool any = false;
    for (size_t i = 0; i + 1 < sen.size(); i++) {
      const std::string &a = sen[i], b = Lower(sen[i + 1]);
      if (a.size() < 2 || !std::isupper((unsigned char)a[0]) || std::isupper((unsigned char)a[1]) || b != sen[i + 1] || !std::isalpha((unsigned char)b[0]) || !tree.SensesOf(Lower(a)).empty()) { continue; }
      if (std::string x; Gist::Known(b) && Gist::Nodes(b, CORE(noun), x).empty()) { continue; }  //Mary is: not Mary I
      std::vector<std::string> ends{b};
      for (const auto& [stem, f] : lex.Unending(b)) { if (f == "PLURAL") { ends.push_back(stem); } }
      for (const std::string& e : ends) {
        const std::string two = a + " " + e;
        if (!tree.SensesOf(two).empty()) { break; }
        const Entry* page = Have(two);
        if (!page || !page->there) { page = Have(Lower(two)); }
        if (!page || !page->there) { continue; }
        Hold whole;
        const Entry got = *page;
        for (Source1* s : WordSources()) {
          for (size_t k = 0; s->name == got.source && k < got.means.size(); k++) {
            if (got.means[k].lang != "en" || PartNode(got.means[k].part) != CORE(noun)) { continue; }
            Gist g;
            std::set<std::string> in;
            bool waits = false;
            const uint32_t to = Where(*s, got.means[k], two, CORE(noun), g, false, in, waits);
            Entry as = got;
            as.word = two;
            any |= Put(*s, as, got.means[k], k, to && !waits ? to : CORE(thing), CORE(noun), "thing") != 0;
            break;
          }
        }
        break;
      }
    }
    return any;
  }
  /* The same, of a verb of another language: known as one thing (mettre: putting), what it's done to may be what another of its entry's
     meanings speaks of (to put on (clothing); une chemise: a shirt). Both are known from then on, and what's said tells */
  void ForeignElse(const std::vector<std::string>& sen) {
    const std::string lang = Language();
    std::vector<std::pair<std::string, std::vector<std::string>>> done;  //a verb's word, its objects'
    {
      Scratch tried;
      const Reading r = ReadAside(sen);
      if (!r.full) { return; }
      std::function<std::string(uint32_t)> thing = [&](uint32_t t) -> std::string {
        const Term x = terms.Get(t);
        if (x.k == TK::Sym) { return x.s && IsNoun(tree.senses[x.s].node) ? Lower(tree.Spell(x.s)) : ""; }
        return x.k == TK::App && x.args.size() == 2 ? thing(x.args[1]) : "";
      };
      std::function<void(uint32_t)> look = [&](uint32_t t) {
        const Term x = terms.Get(t);
        for (uint32_t a : x.args) { look(a); }
        const Term h = x.k == TK::App ? terms.Get(x.args[0]) : Term{};
        const uint32_t n = h.k == TK::Sym && h.s ? tree.senses[h.s].node : 0;
        if (!n || x.args.size() < 3 || !IsAction(n) || n == CORE(being)) { return; }
        std::vector<std::string> os;
        for (size_t i = 2; i < x.args.size(); i++) { if (const std::string o = thing(x.args[i]); !o.empty()) { os.push_back(o); } }
        if (!os.empty()) { done.push_back({Lower(tree.Spell(h.s)), os}); }
      };
      for (uint32_t t : r.terms) { look(t); }
    }
    for (const auto& [v, os] : done) {
      std::set<std::string> kinds;
      std::string key = lang + ":" + v;
      for (const std::string& o : os) { kinds.merge(KindNames(o)); key += " " + o; }
      if (kinds.empty() || anew.contains(key)) { continue; }
      const Source1* src = nullptr;
      const Entry* e = nullptr;
      for (Source1* s : WordSources()) { if (const Entry* k = Kept(*s, v); k && k->there) { e = k; src = s; break; } }
      if (!e) { if (Reachable() && (wanted.contains(v) || Want(v))) { lackNow.insert("=" + v); SendOut(); } continue; }  //=: only its entry
      anew.insert(key);
      Entry got = *e;
      for (Meant& m : got.means) { for (const std::string& l : m.labels) { if (const std::string x = src->LabelOf(l, lang); x.empty() || x == "plain") { m.text += " (" + l + ")"; } } }  //of clothing: what it's said of
      Speaking english(*this, "en");
      const Meant* best = nullptr;
      std::set<std::string> said;
      for (const Meant& m : got.means) {
        if (m.lang != lang || PartNode(m.part) != CORE(action) || !m.whole || !m.of.empty() || std::ranges::any_of(m.labels, [&](const std::string& l) { const std::string x = src->LabelOf(l, lang); return x == "old" || x == "apart"; })) { continue; }
        if (const std::set<std::string> x = SpokenOf(m.text, kinds); x.size() > said.size()) { said = x; best = &m; }
      }
      if (!best) { continue; }
      Hold whole;
      std::set<std::string> in;
      bool waits = false;
      std::set<std::string> aside;
      for (const std::string& w : Glossing(*best, aside)) {  //to put on, of clothing: English's two words, learned as they'd be heard: put on clothing
        std::vector<std::string> two = Source1::Words(w);
        std::string base;
        if (two.size() < 2 || said.empty() || !Gist::Nodes(w, CORE(action), base).empty()) { continue; }
        two.push_back(*said.begin());
        TwoWordVerbs(two);
      }
      const uint32_t n = Same(*best, CORE(action), true, false, in, waits);
      if (waits) { anew.erase(key); continue; }
      if (!n) { continue; }
      Foreigned(*src, v, n, CORE(action), Lesser(TypesAs(TypesOf(*src, *best, CORE(action)), n, CORE(action))), *best, lang);
      DoneTo(n, said);
    }
  }
  /* A noun its definition says is a doing (a journey: a set amount of travelling) means what was done (World.h EVENTS) only if that doing is
     known, so it's looked up too: by the form it's said in there, whose page says of which verb it is */
  void DoingsNamed(const std::vector<std::string>& sen) {
    for (const std::string& w : sen) {
      std::string base;
      for (uint32_t n : Gist::Nodes(Lower(w), CORE(noun), base)) {
        const Meant* m = MeaningOf(n);
        const std::string v = World::DoingNamed(n);
        std::string is;
        if (!m || v.empty() || !Gist::Nodes(v, CORE(action), is).empty() || !anew.insert("doing " + v).second) { continue; }
        std::string form;
        for (std::string x : Source1::Words(Lower(m->text))) { while (!x.empty() && std::ispunct((unsigned char)x.back())) { x.pop_back(); } if (form.empty() && std::ranges::any_of(lex.Unending(x), [&](const auto& a) { return a.first == v && a.second.starts_with("ING"); })) { form = x; } }
        const auto lacking = [&](const std::string& x) { lackNow.insert("=" + x); anew.erase("doing " + v); SendOut(); };
        std::string verb = v;
        if (const Entry* e = form.empty() ? nullptr : Have(form)) { for (const Meant& f : e->means) { if (f.lang == "en" && !f.of.empty() && PartNode(f.part) == CORE(action)) { verb = f.of; break; } } }
        else if (!form.empty() && Reachable() && (wanted.contains(form) || Want(form))) { lacking(form); continue; }
        Hold whole;
        uses[verb] = Use{.part = "action", .itself = verb};
        if (Gist::Nodes(verb, CORE(action), is).empty()) { LookUp(verb); }
        if (lackNow.erase(verb)) { lacking(verb); }
        if (!form.empty() && !Gist::Nodes(verb, CORE(action), is).empty() && Gist::Nodes(form, CORE(action), is).empty()) { lex.TellForm(form, verb + " ING", false); }  //travelling: no ending says it's travel's
      }
    }
  }
  //How many of words text says
  int Saying(const std::string& text, const std::set<std::string>& words) {
    std::set<std::string> in;
    std::string all = Lower(text);
    for (char& c : all) { if (std::ispunct((unsigned char)c) && c != '-') { c = ' '; } }
    for (const std::string& w : Source1::Words(all)) { in.insert(w); for (const Analysis& a : lex.Analyze(w)) { in.insert(a.lemma); } }
    return (int)std::ranges::count_if(words, [&](const std::string& w) { return in.contains(w); });
  }
  int SaidOf1(const Meant& m, const std::set<std::string>& words) { std::string s = m.text; for (const std::string& x : m.examples) { s += " " + x; } for (const std::string& x : m.with) { s += " " + x; } return Saying(s, words); }
  //Learns the meaning of d's word that says most of what it was said with; 0: none is new, or it's sent for (lackNow)
  uint32_t Another(const Doubt& d) {
    Hold whole;
    if (d.known) {  //another of its entry's must say more of it
      const Prop* from = tree.nodes[d.known].props.contains("from") ? tree.PropOf(d.known, "from") : nullptr;
      const Entry* e = nullptr;
      for (Source1* s : WordSources()) { if (const Entry* k = Kept(*s, d.word); k && k->there) { e = k; break; } }
      if (!from || !e) { return 0; }
      const size_t at = from->words.empty() ? 0 : (size_t)std::atoi(from->words.back().c_str());
      const int now = at && at <= e->means.size() ? SaidOf1(e->means[at - 1], d.use.words) : 0;
      if (std::ranges::none_of(e->means, [&](const Meant& m) { return m.lang == Language() && PartNode(m.part) == CORE(action) && SaidOf1(m, d.use.words) > now; })) { return 0; }
      return FromEntries(d.word);
    }
    return FromEntries(d.tok);
  }
  static constexpr float EXAMPLE_W = 3;  //an example given of a meaning counts as many heard: whoever wrote it chose it to show how it's said
  //What d was said with that text, what a source says of n, names too: n goes with that (bat an eye: a wink, briefly shutting the eyes)
  void SaidThere(uint32_t n, const Doubt& d, const std::string& text) {
    if (d.use.part != "action") { return; }
    std::vector<uint32_t> ks;
    for (const std::string& w : d.with) { if (Saying(text, {w})) { for (uint32_t k : KindsOf(w)) { ks.push_back(k); } } }
    for (uint32_t k : ks) { tree.Hear(n, 1, k, EXAMPLE_W / ks.size()); }
    if (!ks.empty()) { tree.Relearn(n); }
  }
  //What text, an example of the word of n meaning n, says goes with n
  void Exemplify(uint32_t n, const std::string& text) {
    Heard h = ::Hear(text);
    const std::vector<std::string> s = h.Next();
    if (!h.Done() || s.empty() || s.size() > 16) { return; }
    const Reading r = ReadAside(s);
    if (!r.full || Asked(r.terms[0])) { return; }
    Heardof u = Uses();
    u.as = n;
    u.Look(r.terms[0]);
    u.Beside(r.terms[0]);
    std::erase_if(u.got, [&](const Heard2& x) { return x.head != n; });
    u.Count(EXAMPLE_W);
  }
  //Which meaning each word of text was taken in, as a kind of what: bat: batting > hitting (read as a reader does, looking words up)
  std::vector<std::string> Meanings(const std::string& text) {
    std::vector<std::string> out;
    std::function<void(uint32_t)> walk = [&](uint32_t t) {
      const Term x = terms.Get(t);
      for (uint32_t a : x.args) { walk(a); }
      const uint32_t n = x.k == TK::Sym && x.s ? tree.senses[x.s].node : 0, b = n ? tree.BranchNode(n) : 0;
      if (b != CORE(noun) && b != CORE(action) && b != CORE(adjective)) { return; }
      const uint32_t up = tree.nodes[n].parent;
      out.push_back(tree.Spell(x.s) + ": " + tree.Name(n) + (up ? " > " + tree.Name(up) : ""));
    };
    for (const Reading& r : Understand(text)) { for (uint32_t t : r.terms) { walk(t); } }
    return out;
  }
  /* Which meaning word was taken in, in what's been heard: what its concept says of itself (what it's a kind of, and what its page says of
     that meaning), "" if it was read with no such word */
  std::string SaysOf(uint32_t n) {
    std::string out;
    for (uint32_t k = n; k && k < ONES && tree.nodes[k].parent; k = tree.nodes[k].parent) { out += Sep(out, " < ") + tree.Name(k); }
    const std::string word = n && n < tree.nodes.size() && IsNoun(n) ? Lower(tree.Spell(tree.WordFor(n, 0) ? tree.WordFor(n, 0) : tree.nodes[n].name)) : "";
    const Entry* e = word.empty() ? nullptr : Have(word);
    const auto is = e ? MeaningsOf(word, *e) : std::map<uint32_t, int>{};
    const int i = is.contains(n) ? is.at(n) + 1 : 0;
    if (i > 0 && i <= (int)e->means.size()) { out += ": " + e->means[i - 1].text; for (const std::string& l : e->means[i - 1].links) { out += " " + l; } }
    return out;
  }
  std::string HeardAs(const std::string& word) {
    std::string out;
    std::function<void(uint32_t)> walk = [&](uint32_t t) {
      const Term x = terms.Get(t);
      for (uint32_t a : x.args) { walk(a); }
      if (x.k != TK::Sym || !out.empty()) { return; }
      std::string w = x.s ? tree.Spell(x.s) : syms.Name(x.v);
      const std::string mark = syms.Name(x.v).ends_with("*") ? "*" : "";
      Unstar(w);
      if (Lower(w) != word && std::ranges::none_of(lex.Analyze(word), [&](const Analysis& a) { return a.lemma == Lower(w); })) { return; }
      out = mark + (x.s && mark.empty() ? SaysOf(tree.senses[x.s].node) : w);
    };
    for (const Heard1& h : journal) { if (h.raw) { walk(h.raw); } }
    return out;
  }
  //How the i-th word of h, one it doesn't know, is used: its sentence read with a guess in its place
  //void UsedAs(const Heard& h, int i) {
  //  Heard g = h;
  //  std::vector<std::string> sen;
  //  while (!g.Done() && g.at <= i) { sen = g.Next(); }
  //from: where the sentence being gone through starts, moved up to word i's: a text's words are asked of in order, so it's gone
  //through once (from its start for each of them, a story of unknown words was read hundreds of times over)
  void UsedAs(const Heard& h, int i, int& from) {
    Heard g = h;
    g.at = from;
    std::vector<std::string> sen;
    while (!g.Done() && g.at <= i) { from = g.at; sen = g.Next(); }
    const std::string low = Lower(h.toks[i]);
    std::set<std::string> names{low};
    for (const auto& [stem, f] : lex.Unending(low)) { names.insert(stem); }
    std::vector<uint32_t> said;  //what it was said to be before, too: a wug is a bird. who eats wugs?
    for (const std::string& n : names) { if (const auto it = uses.find(n); it != uses.end()) { for (uint32_t k : it->second.is) { AddNew(said, k); } } }
    const Reading r = ReadAside(sen);
    if (const uint32_t k = r.full && r.terms.size() == 1 && !world.Stranger(world.speaker) ? Use::SaidToBe(r.terms[0], names) : 0) { AddNew(said, k); }
    uses[low] = Use::Of(r, names);
    uses[low].sen = sen;
    uses[low].is = said;
    //Read as what its entry says it never is (worked hard: hard, no doing): what it is, by the word before it
    std::set<uint32_t> can;
    for (const std::string& n : names) { if (const Entry* e = Have(n)) { for (const Meant& m : e->means) { if (m.lang == Language()) { can.insert(PartNode(m.part)); } } } }
    const uint32_t as = PartNode(uses[low].part);
    if (!as || can.empty() || can.contains(as) || (as == CORE(adjective) && can.contains(CORE(action)))) { return; }
    const bool done = i > 0 && std::ranges::any_of(lex.Analyze(Lower(h.toks[i - 1])), [](const Analysis& a) { return lex.HasClass(a.lemma, "verb"); });
    const uint32_t is = done && can.contains(CORE(adverb)) ? CORE(adverb) : can.contains(CORE(noun)) ? CORE(noun) : *can.rbegin();
    Use u;
    u.part = PartName(is);
    u.words = uses[low].words;
    u.names = names;
    u.sen = sen;
    u.is = said;
    uses[low] = u;
  }
  //Is word i of another language known only as a form (lit: he reads) where that makes no sense of its sentence (le lit est ici)?
  bool OnlyForm(const Heard& h, int i, int& from) {
    const std::string low = Lower(h.toks[i]);
    if (!language || (!Reachable() && !Have(low)) || looked.contains(Language() + ":" + low) || !tree.WordSenses(low, language).empty() || lex.Analyze(low).empty() || !std::isalpha((unsigned char)low[0])) { return false; }
    Heard g = h;
    g.at = from;
    std::vector<std::string> sen;
    while (!g.Done() && g.at <= i) { from = g.at; sen = g.Next(); }
    Scratch tried;  //(Term.h LETTING TERMS GO)
    const Reading r = ReadAside(sen);
    if (r.full && std::ranges::none_of(r.terms, [&](uint32_t t) { return TermStr(t).contains(low + "*"); })) { return false; }
    if (Have(low)) { looked.insert(Language() + ":" + low); }
    return true;
  }
  /* FORMS THAT ARE WORDS: a word known only as a form of another (wound: wind's past, rose: rise's) may be one of its own, by its page. It's
     read as either (Lexicon::ownThing), and where the sentence wants the thing (cleaned the wound) it's looked up as any word not known is */
  bool ThingToo(const std::string& low) {
    if (language || !curious) { return false; }
    const Entry* e = Have(low);
    return e && e->there && Own(*e, CORE(noun));
  }
  bool FormToo(const Heard& h, int i, int& from) {
    const std::string low = Lower(h.toks[i]);
    if (language || !lex.irregular.contains(low) || lex.Known(low) || !ThingToo(low)) { return false; }
    Heard g = h;
    int at = g.at = from;
    std::vector<std::string> sen;
    while (!g.Done() && g.at <= i) { at = g.at; sen = g.Next(); }
    Scratch tried;  //(Term.h LETTING TERMS GO)
    return Use::Of(ReadAside(sen), {low}).part == "noun";
  }
  std::vector<Reading> Quoted(const Piece2& p, bool learn) {
    std::vector<Reading> rs;
    if (curious) { Heard w = ::Hear(p.who + ". " + p.text); LookUpAll(w); }
    const uint32_t by = Meaning(p.who);
    uint32_t who = Sayer(by);
    for (Heard h = ::Hear(p.text); !h.Done();) {
      Reading r = ::Read(h.Next(), false, learn);
      Parser::stanceOf = 0;
      Parser::politeOf = false;
      if (r.full && who) {
        world.heard = r.toks;
        uint32_t q0 = r.terms[0];
        if (uint32_t vc = World::VerbClause(by); vc && World::NodeOf(World::Head(vc)) == CORE(asking)) {  //the hen asked, "Can you lay eggs?": a question, not that he lay some
          if (auto it = Parser::literal.find(q0); it != Parser::literal.end()) { q0 = it->second; }
        }
        world.Quote(who, [&](uint32_t id, uint32_t q) { return SaidSo(by, who = id, q); }, q0);
      }
      if (r.full) { rs.push_back(r); }
    }
    return rs;
  }

  //...journaled as a sentence is, so it's heard again when what's before it is
  std::vector<Reading> QuotedToo(const Piece2& p, bool learn) {
    if (hearing || defining || world.ents[world.speaker].reference) { return Quoted(p, learn); }
    Close();
    const std::shared_ptr<Ops> ops = std::make_shared<Ops>();
    Open(*ops);
    lackNow.clear();
    const uint32_t by = world.speaker;
    const std::vector<Reading> rs = Quoted(p, learn);
    journal.push_back({by, p.who + ", \"" + p.text + "\"", 0, learn, ops, {}, world.now});
    journal.back().lang = Language();
    for (const std::string& w : lackNow) { if (!w.starts_with("=")) { journal.back().lacks.push_back(w); } }
    if (journal.size() > JOURNAL_MAX) { journal.pop_front(); }
    return rs;
  }
  std::vector<Reading> Understand(const std::string& text, bool learn = false, bool verbose = false) {
    std::vector<Reading> rs;
    if (std::vector<Piece2> ps = Quotes(text); !ps.empty()) {  //"Let me go," said the mouse (QUOTES)
      for (const Piece2& p : ps) { for (Reading& r : p.quote ? QuotedToo(p, learn) : Understand(p.text, learn, verbose)) { rs.push_back(r); } }
      return rs;
    }
    /*for (const std::vector<std::string>& toks : Sentences(text)) {  //split at . ! ?
      if (curious) { for (int i = 0; i < toks.size(); i++) { if (!KnownWord(toks[i]) && (i == 0 || !std::isupper((unsigned char)toks[i][0]))) { LookUp(toks[i]); } } }
      rs.push_back(::Read(toks, verbose, learn));
      if (rs.back().full) { world.heard = rs.back().toks; world.Absorb(rs.back().terms[0]); NoteLetters(rs.back().terms[0]); }
    }*/
    //What hearing it does is noted from the start (Undo.h), with its first sentence journaled; if none is (a
    //question), with the last sentence heard. Only the outermost hearing (a definition read is heard inside it)
    struct Stretch {
      Tai& t;
      std::shared_ptr<Ops> pending;
      explicit Stretch(Tai& x) : t(x) {
        if (t.hearing++) { return; }
        pending = std::make_shared<Ops>();
        t.stretch = &pending;
        Close();
        Open(*pending);
      }
      ~Stretch() {
        if (!--t.hearing) { t.stretch = nullptr; }
        if (!pending) { return; }
        Close();
        if (!t.journal.empty()) { Append(*t.journal.back().ops, *pending); Open(*t.journal.back().ops); }
        else if (t.fresh) { Append(*t.fresh, *pending); Open(*t.fresh); }  //nothing heard yet, but it may be left (BEING INTERRUPTED)
      }
    } stretch(*this);
    std::shared_ptr<Ops>& pending = stretch.pending;
    LendMind();
    unheard.clear();
    meantNew.clear();
    const std::string marked = Mentions1(text);
    Heard h = ::Hear(marked);  //no sentence marks: the parse finds where each ends (Parser.h SEGMENTING)
    if (curious) { Hush(text); }
    if (!defining) { lackNow.clear(); }
    for (const std::string& w : std::vector<std::string>(meantNew)) {  //what does zorp mean? nothing said shows how it's used: as its page has it first
      const Entry* e = Have(Lower(w));
      const auto m = e ? std::ranges::find_if(e->means, [&](const Meant& x) { return x.lang == Language() && x.of.empty(); }) : std::vector<Meant>::const_iterator();
      if (!e || m == e->means.end() || m->part == "noun") { Heard as = ::Hear("what is a " + w + "?"); if (int from = 0; as.toks.size() > 3) { UsedAs(as, 3, from); } }
      else { uses[Lower(w)] = Use(); uses[Lower(w)].part = m->part == "verb" ? "action" : m->part; }
      LookUp(w);
    }
    LookUpWords(h, marked);
    if (defining && !h.Done()) {  //a gloss is one written definition: read whole if it parses so, else found as speech
      Reading r = ::Read(h.toks, verbose, learn);
      if (r.full) {
        world.heard = r.toks;
        world.Absorb(r.terms[0]);
        NoteLetters(r.terms[0]);  //let p be a function: how later formulas read p (Notation.h LETTER KINDS)
        rs.push_back(r);
        return rs;
      }
    }
    while (!h.Done()) { if (!TheEnd(h)) { HearSentence(h, rs, pending, learn, verbose); } }  //one at a time: what one teaches, the next can use
    if (curious && !defining && !language && hearing == 1) { Overtaken(rs); }  //THINKING BETTER OF A MEANING
    return rs;
  }
  /* Words spoken of, not used (Lexicon.h MENTIONED WORDS), put in quotes where nothing else could be meant: what something begins with
     (fairy tales begin with once upon a time) that's no thing, but says when or where on its own. It ends where its sentence does, or
     where what's said of those that begin so starts (stories that begin with long ago are made up) */
  std::string Mentions1(const std::string& text) {
    std::vector<std::string> ws = Spaced(text);
    const bool words = WordsSpoken(ws);  //the word dog
    const auto bare = [](const std::string& w) { return Lower(Unmarked1(w)); };
    const auto is = [&](const std::string& w, uint32_t node) { return std::ranges::any_of(lex.Analyze(bare(w)), [&](const Analysis& a) { return std::ranges::any_of(tree.WordSenses(a.lemma, language), [&](uint32_t s) { return tree.senses[s].node == node; }); }); };
    bool any = words;
    for (size_t i = 0; i + 2 < ws.size(); i++) {
      if (!is(ws[i + 1], CORE(with)) || !(is(ws[i], CORE(starting)) || is(ws[i], CORE(opening))) || ws[i + 2].starts_with(MENTION_L)) { continue; }
      std::string said;
      size_t end = 0;
      for (size_t k = i + 2; k < ws.size() && k < i + 14; k++) {  //the longest that opens a sentence
        if (k > i + 2 && is(ws[k], CORE(being))) { break; }
        said += Sep(said) + bare(ws[k]);
        if (ws[k][0] == '"' && ws[k].back() == '"') { end = k; break; }
        if (k > i + 2 && Opener(said)) { end = k; }
        if (std::string(".!?;").find(ws[k].back()) != std::string::npos) { break; }
      }
      if (!end) { continue; }
      std::string mark;
      while (!ws[end].empty() && std::string(".,!?;").find(ws[end].back()) != std::string::npos) { mark = ws[end].back() + mark; ws[end].pop_back(); }
      ws[i + 2] = MENTION_L + (ws[i + 2][0] == '"' ? ws[i + 2].substr(1) : ws[i + 2]);
      if (ws[end].ends_with('"')) { ws[end].pop_back(); }
      ws[end] += MENTION_R + mark;
      any = true;
    }
    if (!any) { return text; }
    std::string out;
    for (const std::string& w : ws) { out += Sep(out) + w; }
    return out;
  }
  static std::string Unmarked1(std::string w) {
    if (w.starts_with(MENTION_L)) { const size_t e = w.find(MENTION_R); w = w.substr(MENTION_L.size(), e == std::string::npos ? e : e - MENTION_L.size()); }  //marked already: heard again
    while (!w.empty() && std::ispunct((unsigned char)w.back())) { w.pop_back(); } while (!w.empty() && std::ispunct((unsigned char)w[0])) { w.erase(0, 1); }
    return w;
  }
  /* A word meant as a word (World.h WORDS AS ONES), by what's said beside it: the word dog; "dog"; is dog a noun? how do you spell dog? what
     rhymes with cat? the opposite of big; dog in French. Each cue is a concept of the dictionary, the word right where the cue has it, with
     nothing before it (the plural of a noun is asked of nouns). The words `the word` go: the mention is of a word already */
  std::vector<std::string> meantNew;  //words asked about that aren't known: looked up before it's understood
  std::set<size_t> asSaid;  //those asked of only as written or said: what they mean isn't wanted for it
  std::string unheard;  //a word whose sound was asked about, its page on its way
  bool WordsSpoken(std::vector<std::string>& ws) {
    std::set<size_t> said, gone;
    asSaid.clear();
    for (size_t from = 0; from < ws.size();) {
      size_t to = from;
      while (to < ws.size() && std::string(".!?;").find(ws[to].back()) == std::string::npos) { to++; }
      to = std::min(to + 1, ws.size());
      WordsSpoken1(ws, from, to, said, gone);
      from = to;
    }
    if (said.empty()) { return false; }
    std::vector<std::string> out;
    for (size_t i = 0; i < ws.size(); i++) {
      if (gone.contains(i)) { continue; }
      if (!said.contains(i)) { out.push_back(ws[i]); continue; }
      const std::string w = Unmarked1(ws[i]);
      size_t end = ws[i].find(w) + w.size();
      if (ws[i].find(MENTION_R, end) == end) { end += MENTION_R.size(); }
      while (end < ws[i].size() && ws[i][end] == '"') { end++; }
      if (curious && !language && !asSaid.contains(i) && !KnownWord(Lower(w))) { AddNew(meantNew, w); }
      out.push_back(MENTION_L + w + MENTION_R + ws[i].substr(end));
    }
    ws = out;
    return true;
  }
  bool Uncounted(const std::string& w) {  //hair, by its page: what it is mostly can't be counted
    const Entry* e = Have(w);
    return e && !e->means.empty() && e->means[0].part == "noun" && std::ranges::any_of(e->means[0].labels, [](const std::string& l) { return l == "uncountable"; });
  }
  void WordsSpoken1(const std::vector<std::string>& ws, size_t from, size_t to, std::set<size_t>& said, std::set<size_t>& gone) {
    size_t n = to - from;
    while (n && Unmarked1(ws[from + n - 1]).empty()) { n--; }  //a mark by itself
    const auto low = [&](size_t i) { return i < n ? Lower(Unmarked1(ws[from + i])) : std::string(); };
    const auto is = [&](size_t i, auto ok) { const std::string w = low(i); return !w.empty() && std::ranges::any_of(lex.Analyze(w), [&](const Analysis& a) { return std::ranges::any_of(tree.WordSenses(a.lemma, language), [&](uint32_t s) { return ok(tree.senses[s].node); }); }); };
    const auto at = [&](size_t i, std::initializer_list<uint32_t> ns) { return is(i, [&](uint32_t x) { return std::ranges::find(ns, x) != ns.end(); }); };
    const auto tongue = [&](size_t i) { return i < n && !WordFacts::Tongue(low(i)).empty(); };
    const auto article = [&](size_t i) { return at(i, {CORE(a), CORE(the)}); };
    const auto one = [&](size_t i) {  //can it be the word? no small word, nor (but where a sentence starts) a name
      if (i >= n || low(i).empty() || !std::ranges::all_of(low(i), [](unsigned char c) { return std::isalpha(c) || c > 127; })) { return false; }
      if (i && std::isupper((unsigned char)Unmarked1(ws[from + i])[0])) { return false; }
      return !is(i, [](uint32_t x) { const uint32_t b = tree.BranchNode(x); return b == CORE(determiner) || b == CORE(pronoun) || b == CORE(preposition) || b == CORE(conjunction) || x == CORE(being) || x == CORE(how) || x == CORE(where) || x == CORE(when); });
    };
    const auto cls = [&](size_t i) { return at(i, {CORE(word), CORE(letter), CORE(vowel), CORE(consonant), CORE(article)}) || std::ranges::any_of(World::Classes(), [&](const auto& c) { return at(i, {c.first}); }) || std::ranges::any_of(World::FormsNamed(), [&](const auto& c) { return at(i, {c.first}); }); };
    const auto like = [&](size_t i) { return at(i, {CORE(opposite), CORE(synonym), CORE(plural), CORE(singular), CORE(past), CORE(present), CORE(infinitive)}); };
    const auto put = [&](size_t i) { if (one(i)) { said.insert(from + i); } };
    const auto letters = [&](size_t i) { put(i); asSaid.insert(from + i); };
    const auto spoken = [&](size_t i) {  //two, too, cat: any word by itself, but what's no word for what it is to the ear (rain, him)
      const std::string w = low(i);
      if (w.empty() || !std::ranges::all_of(w, [](unsigned char c) { return std::isalpha(c) || c > 127; }) || std::isupper((unsigned char)Unmarked1(ws[from + i])[0]) || article(i)) { return false; }
      return !is(i, [](uint32_t x) { return tree.BranchNode(x) == CORE(pronoun) || (IsNoun(x) && World::IsStuff(x)); });
    };
    const auto bareword = [&](size_t i) {  //one of a kind, with no a or the: the word, not the thing
      return one(i) && !is(i, [](uint32_t x) { return IsNoun(x) && World::IsStuff(x); }) && !Uncounted(low(i)) && std::ranges::none_of(lex.Analyze(low(i)), [](const Analysis& a) { return std::ranges::any_of(a.tags, [](uint32_t g) { return syms.Name(g) == "PLURAL"; }); });
    };
    const auto lengthy = [&](size_t i, const char* form) { return i < n && World::LengthSaid(MkTag(low(i) + "**"), form) != 0; };
    const auto longer = [&](size_t i) { return lengthy(i, "COMPARATIVE") || (low(i) == low(i + 2) && !low(i).empty()); };  //the word dog longer than, as long as
    const auto last = [&](size_t i) { return i + 1 == n || (i + 3 == n && at(i + 1, {CORE(in)}) && tongue(i + 2)); };  //or it's in French
    const auto fact = [&](size_t i) {  //what's said of a word from i on: a (French) noun, the plural of mice
      if (article(i) && (i + 2 == n || i + 3 == n) && cls(n - 1)) { return true; }  //a noun, a French word, a short word
      return at(i, {CORE(the), CORE(a)}) && (like(i + 1) || (at(i + 1, {CORE(word)}) && at(i + 2, {CORE(for_)}))) && i + 4 == n;
    };
    for (size_t i = 0; i < n; i++) {
      const std::string& w = ws[from + i];
      const std::string in = w.substr(0, w.find_last_not_of(".,!?;") + 1);
      if (w.starts_with(MENTION_L) && w.contains(MENTION_R)) { said.insert(from + i); }
      if (in.size() > 2 && in[0] == '"' && in.back() == '"' && (!std::isupper((unsigned char)in[1]) || lex.KnownForm(low(i))) && !(i && at(i - 1, {CORE(saying), CORE(calling), CORE(naming), CORE(asking)})) && !(i && ws[from + i - 1].ends_with(','))) { said.insert(from + i); }  //"dog"
      if (at(i, {CORE(the)}) && at(i + 1, {CORE(word)}) && i + 2 < n) {  //the word dog has ...; the word dog.
        const bool quoted = ws[from + i + 2].starts_with('"') || ws[from + i + 2].starts_with(MENTION_L);
        if (quoted || (one(i + 2) && (i + 3 == n || is(i + 3, [](uint32_t x) { return IsAction(x) || IsPreposition(x) || tree.BranchNode(x) == CORE(conjunction); }) || !lex.JoinedWords(low(i + 3)).empty() || longer(i + 3)) && (i + 3 == n || !at(i + 2, {CORE(meaning)})))) {
          if (!quoted) { said.insert(from + i + 2); }
          gone.insert({from + i, from + i + 1});
        }
      }
      if ((like(i) && at(i + 1, {CORE(of), CORE(for_)})) || (at(i, {CORE(word)}) && at(i + 1, {CORE(for_)}))) { if (last(i + 2)) { put(i + 2); } }  //the opposite of big; another word for big
      if (at(i, {CORE(spelling)}) && i + 2 == n) { letters(i + 1); }
      if (at(i, {CORE(rhyming)}) && at(i + 1, {CORE(with)})) {
        for (const size_t k : {i + 2, i ? i - 1 : i + 2}) { if (one(k) && !cls(k) && curious && !language && !SoundKnown(low(k)) && !Have(low(k)) && Want(low(k))) { unheard = low(k); } }  //how it sounds, on its page
        if (!unheard.empty()) { SendOut(); }
        letters(i + 2);
        if (i && !cls(i - 1)) { letters(i - 1); }
      }
      if (at(i, {CORE(sounding)}) && at(i + 1, {CORE(like_preposition)}) && i + 3 == n && i && spoken(i + 2) && (at(i - 1, {CORE(what), CORE(word)}) || spoken(i - 1))) {  //what sounds like two? does two sound like too?
        const bool other = !at(i - 1, {CORE(what), CORE(word)});
        for (const size_t k : {i + 2, other ? i - 1 : i + 2}) { if (curious && !language && !SoundKnown(low(k)) && !Have(low(k)) && Want(low(k))) { unheard = low(k); } said.insert(from + k); asSaid.insert(from + k); }
        if (!unheard.empty()) { SendOut(); }
      }
      if (at(i, {CORE(starting), CORE(ending)}) && at(i + 1, {CORE(with)}) && i + 3 == n && ((i && at(i - 1, {CORE(word)})) || low(i + 2).size() == 1)) { letters(i + 2); if (i && !cls(i - 1)) { letters(i - 1); } }  //which words start with z?
      if (at(i, {CORE(meaning)}) && i + 1 == n && i >= 2 && at(0, {CORE(what)}) && i == 3) { if (one(2)) { put(2); } }  //what does zorp mean?
      if (at(i, {CORE(having)}) && i + 1 == n && i >= 3 && cls(i - 3) && at(0, {CORE(how), CORE(how_many)})) { letters(i - 1); }  //how many letters does dog have?
      if (at(i, {CORE(in)}) && i + 2 == n && tongue(i + 1) && i && (at(i - 2, {CORE(being)}) || at(i - 2, {CORE(saying)})) && (at(0, {CORE(what)}) || at(0, {CORE(how)}))) { put(i - 1); }  //dog in French
    }
    if (n == 5 && at(0, {CORE(being)}) && lengthy(2, "COMPARATIVE") && at(3, {CORE(than)}) && bareword(1) && bareword(4)) { letters(1); letters(4); }  //is elephant longer than dog?
    if (n == 6 && at(0, {CORE(being)}) && low(2) == low(4) && is(3, [](uint32_t x) { return World::LengthOf(NodeWord(x)) != 0; }) && bareword(1) && bareword(5)) { letters(1); letters(5); }  //is dog as long as cat?
    if (n > 5 && at(1, {CORE(word)}) && at(2, {CORE(being)}) && (lengthy(3, "COMPARATIVE") || (at(3, {CORE(the)}) && lengthy(4, "SUPERLATIVE")))) { for (size_t i = 4; i < n; i++) { if (bareword(i)) { letters(i); } } }  //which word is longer, elephant or dog?
    const bool small = is(1, [](uint32_t x) { return x == CORE(a) || x == CORE(the) || IsPreposition(x) || tree.BranchNode(x) == CORE(conjunction); });  //is the an article? is in a preposition?
    if (n > 3 && at(0, {CORE(being)}) && (one(1) || small) && fact(2)) { said.insert(from + 1); }  //is dog a noun?
    if (n > 3 && at(1, {CORE(being)}) && one(0) && fact(2)) { put(0); }  //zorp is a noun
    if (n > 3 && at(1, {CORE(meaning)}) && one(0) && article(2) && !KnownWord(low(0))) { put(0); }  //zorp means a small dog
    if (n == 5 && at(0, {CORE(what)}) && at(1, {CORE(language)}) && at(2, {CORE(being)}) && at(4, {CORE(in)})) { put(3); }  //what language is dog in?
    if (n == 6 && at(0, {CORE(what)}) && at(3, {CORE(word)}) && at(4, {CORE(being)})) { put(5); }  //what kind of word is dog?
  }
  //Can words open a sentence, saying when or where it's set: once upon a time, in a far country?
  static bool Opener(const std::string& words) {
    if (const std::vector<std::string> one = lex.Phrases(Spaced(words)); one.size() == 1 && one[0].contains(' ')) { return std::ranges::any_of(tree.WordSenses(one[0], language), [](uint32_t s) { return tree.Branch(tree.senses[s].node) == "adverb"; }); }
    static const std::string REST = " there was a dog";
    const Reading r = ::Read(Tokenize(words + REST), false, false);
    if (!r.full || r.terms.empty()) { return false; }
    World w;
    w.heard = Tokenize(words + REST);
    const std::vector<std::string> os = w.Openings(r.terms[0]);
    return std::ranges::any_of(os, [&](const std::string& o) { return o == Lower(words); });
  }
  //The end., said alone (grammar.txt story-end): what's told next is no part of the story (World.h ACCOUNTS)
  bool TheEnd(Heard& h) {
    const std::vector<std::string>& end = lex.Role("story-end");
    const size_t n = end.size();
    if (defining || !n || h.at + n > h.toks.size() || !(h.at + n == h.toks.size() || h.pause[h.at + n - 1])) { return false; }
    for (size_t i = 0; i < n; i++) { if (Lower(h.toks[h.at + i]) != end[i]) { return false; } }
    if (!h.at || h.pause[h.at - 1]) { h.at += n; world.EndStory(); return true; }
    return false;
  }
  //The next sentence: read, noted (CORRECTIONS), taken in
  void HearSentence(Heard& h, std::vector<Reading>& rs, std::shared_ptr<Ops>& pending, bool learn, bool verbose) {
    //rs.push_back(::Read(h.Next(), verbose, learn));
    std::vector<std::string> sen = h.Next();
    if (!defining && !language) { Narrows(sen); }  //BECOMING MORE SPECIFIC
    if (curious && !defining && !language) { TwoWordVerbs(sen); MeantElse(sen); DoingsNamed(sen); }
    if (curious && !defining && !language) { WhichMeant(sen); }  //WHICH IS MEANT
    if (curious && !defining && language) { ForeignElse(sen); }
    Parser::stanceOf = 0;
    Parser::politeOf = false;
    rs.push_back(::Read(sen, verbose, learn));
    lex.meant.clear();
    world.stanceHeard = std::exchange(Parser::stanceOf, 0);  //fortunately: what the speaker thinks of it (World.h ATTITUDE)
    world.politeHeard = std::exchange(Parser::politeOf, false);  //please, could you ...?: their tone (World.h ACQUAINTANCE)
    regsHeard = h.lastRegs;  //its words' registers (wanna, whom), for World::NoteRegister
    std::string asSaid = h.lastSaid;
    //if (rs.back().full) { world.heard = rs.back().toks; world.Absorb(rs.back().terms[0]); NoteLetters(rs.back().terms[0]); }
    if (!rs.back().full) { return; }
    if (language && Speaker::Gendered()) { rs.back().terms[0] = Speaker::Regender(rs.back().terms[0]); }  //elle, of la pomme: it (Speak.h PRONOUN GENDER)
    rs.back().terms[0] = InGeneral(rs.back().terms[0]);  //les chiens aboient: dogs bark
    Speaker::Refer(rs.back().terms[0]);
    uint32_t t = rs.back().terms[0];
    if (!defining) { world.shortly = Parser::SaidShortly(t, rs.back().toks); }
    bool told = !defining && world.speaker != SELF && !world.ents[world.speaker].reference;
    if (!defining) { HearWords(t); }  //FORGETTING A WORD
    if (told && !replaying && !world.WhoseLeft(t) && !world.SideNamed(t) && !World::HeadIs(t, "QUESTION") && world.kidding.who != world.speaker && Admits(t)) { if (Gone(t)) { rs.pop_back(); } return; }  //I meant ..., I was wrong, oops, ... (CORRECTIONS)
    bool kept = !defining && !world.ents[world.speaker].reference && hearing == 1;
    if (kept) {  //what it was like before: to go back to if misunderstood
      std::string sen;
      for (const std::string& w : rs.back().toks) { sen += Sep(sen) + w; }
      //journal.push_back({world.speaker, sen, t, learn, tree, world, context, {}, world.now});
      if (!pending) { Close(); }  //the last one's done: what it did stays noted with it
      journal.push_back({world.speaker, sen, t, learn, pending ? pending : std::make_shared<Ops>(), {}, world.now});
      journal.back().lang = Language();
      for (const std::string& w1 : rs.back().toks) { const std::string w = Lower(IsMention(w1) ? MentionedIn(w1) : w1); if (lackNow.contains(w)) { journal.back().lacks.push_back(w); } }
      for (auto it = lackNow.begin(); it != lackNow.end();) { if (it->starts_with("=")) { journal.back().lacks.push_back(*it); it = lackNow.erase(it); } else { it++; } }  //(ForeignElse)
      if (journal.size() > JOURNAL_MAX) { journal.pop_front(); }
      if (!pending) { Open(*journal.back().ops); }
      pending = nullptr;
    }
    if (told && World::raised) {  //if someone uses the phone, it is me (WHO IT IS)
      if (const std::string c = WayTold(t); !c.empty()) { Agree(world.speaker, {Agreed::WORDS, "", "", true}, c); atOnce.push_back("I will know that it is you when it comes that way."); return; }
    }
    size_t a0 = world.absorbed.size();
    world.heard = rs.back().toks;
    if (kept && !language) { world.Spoke(t); }  //what they say, and to what (World.h PRECURSORS)
    world.Absorb(t);
    if (told && !language) { Note(); }  //what kinds it's told of are (WHAT IT WAS TOLD A WORD IS)
    NoteLetters(t);
    HearSex(t, rs.back().toks);
    if ((told || defining) && std::ranges::none_of(world.facts, [&](const Fact& f) { return f.odd && f.term == world.last; })) { Heed(t); }  //a pig talked: not what pigs do (World.h ACCOUNTS)
    if (told && curious && !defining && !language) { for (uint32_t a : QualitiesIn(t)) { Abstract(a, true); } for (uint32_t v : DoingsIn(t)) { AbstractDoing(v, true); } if (World::IsTagSym(World::Head(t)) || World::NodeOf(World::Head(t)) == CORE(can)) { world.Met(t); } Tied(t); }  //what may it be said of? (WHAT A PROPERTY IS SAID OF)
    if (world.absorbed.size() == a0 + 1 && told) { world.Worded(world.absorbed.back(), asSaid, t); }  //one fact from it: how it was put, for recounting it so (World::AsSaid)
    if (kept) { journal.back().became.assign(world.absorbed.begin() + std::min(a0, world.absorbed.size()), world.absorbed.end()); }
  }
  //Its unknown words, looked up before any sentence is read
  void LookUpWords(Heard& h, const std::string& text) {
    if (curious && !defining && !language) { if (TwoWordNouns(h.toks)) { h = ::Hear(text); } ThingsDone(h.toks); }  //one word from now on, here too
    if (curious && !defining && !language) { TwoWordVerbs(h.toks, true); }  //before its other words, which are looked up by how they're used: put on her shoes, no shoeing
    if (!curious && !language) { FromNotes(h); }  //its own notes need no asking
    if (curious) { LookUpAll(h); }  //look up first: unknown words would be read as guesses when finding the sentences
    if (curious && !defining && !language) { TwoWordVerbs(h.toks, true); }
  }
  //The languages it was shown lessons of, now or before, that have no grammar here
  std::vector<std::string> LearnedHere() const {
    std::vector<std::string> out;
    for (const auto& [l, _] : learned) { if (!l.empty()) { AddNew(out, l); } }
    std::error_code ec;
    if (kept) { for (const auto& f : std::filesystem::directory_iterator(MindDir() + "/lang", ec)) { if (f.path().extension() == ".txt") { AddNew(out, f.path().stem().string()); } } }
    return out;
  }
  std::vector<std::string> TaughtFor(const std::string& l, const std::string& w) {  //lang's words for what w means, those heard most first
    std::vector<std::string> out;
    if (!IsIn(l, LearnedHere()) || !Shown(l)) { return out; }
    Learned& k = learned[l];
    k.Fit();
    for (uint32_t s : tree.WordSenses(w, language)) {
      const auto it = k.saidAs.find(World::W(tree.senses[s].node));
      if (it == k.saidAs.end()) { continue; }
      std::vector<std::pair<int, std::string>> ws;
      for (const auto& [x, n] : it->second) { ws.push_back({-n, x}); }
      std::ranges::sort(ws);
      for (const auto& [n, x] : ws) { AddNew(out, x); }
    }
    return out;
  }
  //What the world model asks of the rest of the mind
  void LendMind() {
    World::moralSaid = [this](uint32_t m) { return Say(m); };  //what is the moral of the story? (MORALS)
    World::musing = [this]() { return Musing(); };  //what are you thinking about? (THINKING)
    World::meaning = [this](uint32_t n) { return MeaningOf(n); };
    Speaker::heardWondered = [this](uint32_t k, uint32_t a) { return world.HeardWondered(k, a); };
    lex.ownThing = [this](const std::string& w) { return ThingToo(w); };
    World::doneIn = [](const std::string& text) { const std::vector<std::string> ways = Gist::Ways(text); return ways.empty() ? std::string() : Gist::DoneIn(ways[0]); };
    World::against = [this](uint32_t n) { return AgainstOf(n); };
    World::entry = [this](const std::string& w) { const Entry* e = Have(w); return e && e->there ? e : nullptr; };
    WordFacts::LoadTongues(dir);
    World::sounds = [this](const std::string& w, bool guess) { std::vector<Sounded> out; if (guess && wanted.contains(Lower(w))) { return out; } for (const Said1& s : Sounds(w)) { if (guess || !s.Guess()) { out.push_back({Language(), voicing.Ipa(s.phones)}); } } return out; };
    for (const std::string& l : LearnedHere()) { std::string n = l; n[0] = std::toupper((unsigned char)n[0]); WordFacts::tongues[l].push_back(n); }  //Zop
    World::taughtIn = [this](const std::string& w) { std::vector<std::string> out; for (const std::string& l : LearnedHere()) { if (Shown(l)) { learned[l].Fit(); if (learned[l].words.contains(w)) { out.push_back(l); } } } return out; };
    World::taughtFor = [this](const std::string& l, const std::string& w) { return TaughtFor(l, w); };
    World::judge = [this](uint32_t k) { Judge(k); };
    Page::thing = [this](const std::string& w) { const Entry* e = Have(w); for (size_t i = 0; e && i < e->means.size(); i++) { if (e->means[i].lang == "en" && e->means[i].forms.empty()) { return PartNode(e->means[i].part) != CORE(adjective); } } return true; };
    World::named = [this](uint32_t part, uint32_t k) { return Named1(part, k); };
    World::unable = [this](uint32_t k, uint32_t v) { return Unable(k, v); };
    World::imagined = [this](uint32_t v, uint32_t k, uint32_t at, uint32_t x) { return CouldDo(v, k, at, x); };
    World::would = [this](uint32_t v, uint32_t at) { return Would(v, at); };
    World::happens = [this](uint32_t k) { return Happens(k); };  //the air during the hike (WHAT GOES WITH IT)
    Parser::nameSex = [this](uint32_t n) -> char {  //John, he ran: said back with he (World GENDER, else the language's names)
      if (uint32_t id = world.Latest([&](const Entity& e) { return e.name == n; })) { return world.Sex(world.ents[id]); }
      return (char)0;  //else what the pronoun said, else the language's names (Parser::NameSex)
    };
    Speaker::sexOf = [this](bool me) { return SexOfTalk(me); };  //je suis fatiguée (AGREEMENT)
    World::math = [this](uint32_t t) { Math m(world); m.style = mathStyle; return m.Prove(t); };  //proofs (Math.h), said in mathStyle
    World::lookup = nullptr;  //reasoning looks words up only while reading (PREDICTION: hungry, a need to eat)
    if (curious) { World::lookup = [this](const std::string& w) { return LookUp(w); }; }
  }
  /* The sex of whoever is me or you in what's said ('m', 'f', 0 not known): this mind and whoever talks to it, the other
     way round when it says someone's words for them (TranslateTo: me is who said them) */
  bool relaying = false;
  char SexOfTalk(bool me) { uint32_t id = me == relaying ? world.speaker : (uint32_t)SELF; 
    if (id >= world.ents.size()) { return 0; }
    if (char c = world.Sex(world.ents[id])) { return c; }
    uint32_t k = world.KindOf(id);  //I am a woman
    return k && tree.Is(k, CORE(female)) ? 'f' : k && tree.Is(k, CORE(male)) ? 'm' : 0;
  }
  /* What agreement tells of who's talking and who's talked to: je suis fatiguée, il m'a vue, tu es allée: a woman (Entity::
     sex); je suis fatigué, a man (its written form differs). A participle that agrees with nothing written (il m'a vu)
     tells nothing */
  void HearSex(uint32_t t, const std::vector<std::string>& toks) {
    if (!lex.HasForm("ADJ/f")) { return; }
    Speaker::Parts p = Speaker::Peel(t);
    Term c = terms.Get(p.core);
    if (c.k != TK::App || c.args.size() < 2) { return; }
    auto who = [&](uint32_t a) { uint32_t n = Speaker::NodeOf(a); return n == CORE(me) ? world.speaker : n == CORE(you) ? (uint32_t)SELF : 0u; };
    auto heard = [&](const std::string& w) { return !w.empty() && std::ranges::any_of(toks, [&](const std::string& k) { return Lower(k) == w; }); };
    bool be = Speaker::NodeOf(c.args[0]) == CORE(being);
    uint32_t id = who(c.args[1]);
    std::string base, fem;
    if (be && c.args.size() == 3 && Speaker::IsAdjectival(c.args[2])) {
      uint32_t s = tree.WordFor(Speaker::NodeOf(terms.Get(c.args[2]).k == TK::Sym ? c.args[2] : terms.Get(c.args[2]).args[1]), language);
      base = s ? Lower(tree.Spell(s)) : "";
      fem = base.empty() ? "" : lex.Agreed(base, "ADJ/f");
    } else if (uint32_t s = tree.WordFor(Speaker::NodeOf(c.args[0]), language); !be && s && p.past) {
      std::string v = Lower(tree.Spell(s));
      base = lex.FormOf(v, "PARTICIPLE");
      fem = lex.Agreed(base.empty() ? v : v, "PARTICIPLE/f");
      if (!lex.InRole("perfect-be", v)) { id = c.args.size() > 2 ? who(c.args[2]) : 0; base = ""; }  //il m'a vue: the object before it
    }
    if (!id || id >= world.ents.size() || fem == base) { return; }
    if (heard(fem)) { world.ents[id].SetSex('f'); } else if (heard(base) && !world.Sex(world.ents[id])) { world.ents[id].SetSex('m'); }
  }
  /* A kind said with the article a language gives it (Speak.h ARTICLES, grammar.txt generic-article): les chiens aboient,
     j'aime les pommes are dogs bark, I love apples, where no such things have come up. The subject of a plain present
     with nothing else definite in it (be: only when what it is is a kind too: les chiens sont des animaux), or the
     object of generic-verbs (asked too: aimes-tu les pommes?). A mass (the dictionary's mass) is said so in the singular:
     l'eau est froide, j'aime le lait. A kind's own singular is told by what's said of it: what its kind is (le chien est
     un animal: a dog is an animal), as no one says it of one dog; le chien aboie stays the dog barks, which English
     leaves as open */
  static bool Mass(uint32_t t) { uint32_t s = t ? ::ArgSense(t) : 0; return s && tree.PropOf(tree.senses[s].node, "mass"); }
  uint32_t InGeneral(uint32_t t) {
    if (lex.Role("generic-article").empty()) { return t; }
    Speaker::Parts p = Speaker::Peel(t);
    Term c = terms.Get(p.core);
    if (!p.present || p.prog || p.perfect || p.modal || c.k != TK::App || c.args.size() < 2 || Parser::ObjectForm(c.args[0])) { return t; }
    auto kinds = [&](uint32_t a) -> uint32_t {  //the(PLURAL(dog)) => PLURAL(dog), 0 if it's of some already spoken of
      Term d = terms.Get(a);
      if (d.k != TK::App || d.args.size() != 2 || Speaker::NodeOf(d.args[0]) != CORE(the) || (!Speaker::Plural(d.args[1]) && !Mass(d.args[1]))) { return 0; }
      uint32_t s = ::ArgSense(a), n = s ? tree.senses[s].node : 0;
      return n && !world.Latest([&](const Entity& e) { return e.Kind() == n; }) ? d.args[1] : 0;
    };
    std::vector<uint32_t> a(c.args.begin() + 1, c.args.end());
    uint32_t vs = Speaker::Sense(c.args[0]);
    if (a.size() == 2 && vs && lex.InRole("generic-verbs", Lower(tree.Spell(vs)))) { if (uint32_t k = kinds(a[1])) { a[1] = k; } }
    if (a.size() == 2 && Speaker::NodeOf(c.args[0]) == CORE(being)) {  //le chien est un animal: a dog is
      Term d = terms.Get(a[0]), k = terms.Get(a[1]);
      uint32_t s = ::ArgSense(a[0]), o = ::ArgSense(a[1]), n = s ? tree.senses[s].node : 0, m = o ? tree.senses[o].node : 0;
      if (d.k == TK::App && d.args.size() == 2 && k.k == TK::App && k.args.size() == 2 && Speaker::NodeOf(d.args[0]) == CORE(the) && Speaker::NodeOf(k.args[0]) == CORE(a) &&
          n && m && n != m && !Speaker::Plural(d.args[1]) && tree.Is(n, m) && !world.Latest([&](const Entity& e) { return e.Kind() == n; })) { a[0] = MkApp(k.args[0], {d.args[1]}); }
    }
    bool alone = p.mods.empty() && !p.question;  //nothing else definite, no place or time
    for (int i = 1; i < a.size(); i++) { alone &= Speaker::NodeOf(Speaker::Head(a[i])) != CORE(the); }
    if (Speaker::NodeOf(c.args[0]) == CORE(being)) { bool pl = false; alone &= a.size() == 2 && ((Speaker::BareNoun(a[1], pl) && pl) || (Mass(IsApp(a[0]) && terms.Get(a[0]).args.size() == 2 ? terms.Get(a[0]).args[1] : 0) && Speaker::IsAdjectival(a[1]))); }
    if (alone) { if (uint32_t k = kinds(a[0])) { a[0] = k; } }
    uint32_t said = MkApp(c.args[0], a);
    return said == p.core ? t : Parser::Swap(t, p.core, said);
  }
  //Where the sentences of text end, found by the parse (no punctuation needed: speech has none): each one's words
  std::vector<std::string> Segment(const std::string& text) {
    std::vector<std::string> out;
    for (Heard h = ::Hear(text); !h.Done();) {
      std::string s;
      for (const std::string& w : h.Next()) { s += Sep(s) + w; }
      out.push_back(s);
    }
    return out;
  }
  Reading Read(const std::vector<std::string>& toks, bool learn = false) {
    Reading r = ::Read(toks, false, learn);
    if (r.full) { world.heard = r.toks; world.Absorb(r.terms[0]); NoteLetters(r.terms[0]); }
    return r;
  }
  std::string Translate(const std::string& text, bool learn = false, bool verbose = false) {
    std::string out;
    for (const Reading& r : Understand(text, learn, verbose)) { out += Sep(out, "\n") + r.text; }
    return out;
  }

  /******************** LEARNED LANGUAGES ***********************/
  /* Languages learned by being shown them (Learn.h): Teach(zop, "kato dor", "the dog sleeps") is one lesson, "X means Y",
     Y in English. Then TranslateTo reads and says the language by what its lessons taught; Learnt gives what that is.
     ShowLessons reads a file of them (Data/learn: FORM = ENGLISH a lesson, ? FORM = ENGLISH only a test, given back in
     tests). Kept with the mind as its lessons (MindDir/lang/<name>.txt), worked out again from them
     PROBLEM: World doesn't answer in a learned language yet, only translates */
  std::map<std::string, Learned> learned;
  bool kept = true;  //languages taught before are found in the mind when asked for (the tests: not)
  bool Shown(const std::string& lang) {  //has it been shown any of lang, now or before?
    if (learned.contains(lang)) { return true; }
    std::string p = MindDir() + "/lang/" + lang + ".txt";
    if (!kept || !std::ifstream(p)) { return false; }
    learned[lang];  //being read
    ShowLessons(lang, p);
    return true;
  }
  //What English text means, in normal form, nothing said by it (not heard: a lesson's gloss); 0 if it doesn't read whole
  uint32_t Meaning(const std::string& english) {
    std::string was = Language();
    Context ctx = context;
    Language("en");
    context.Clear();
    std::vector<std::vector<std::string>> ss;
    for (Heard h = ::Hear(english); !h.Done();) { ss.push_back(h.Next()); }
    Reading r;
    uint32_t had = std::exchange(Parser::stanceOf, 0);
    if (ss.size() == 1) { r = ::Read(ss[0]); }
    else if (ss.size() == 2) {  //one sentence is given, so one it is, if it can be: ira is the third person | future of aller
      std::vector<std::string> all;
      for (const std::vector<std::string>& s : ss) { for (const std::string& w : s) { if (!lex.InRole("pause", w) || &s == &ss.back()) { all.push_back(w); } } }
      if (std::ranges::none_of(ss[0], [](const std::string& w) { return lex.InRole("pause", w) || lex.InRole("rise", w); })) { r = ::Read(all); }
    }
    uint32_t stance = std::exchange(Parser::stanceOf, had);
    context = ctx;
    Language(was);
    if (!r.full) { return 0; }
    return stance ? MkApp(Parser::WordOfNode(stance), {CanonTerm(r.terms[0])}) : CanonTerm(r.terms[0]);  //fortunately: a word like any other, to one learning
  }
  uint32_t GlossOf(const std::string& form, const std::string& english, uint32_t t) {  //t, what english means, as the meaning of form
    if (!t || Learned::Tokens(form).size() != 1) { return t; }
    Learned::Bag m;  //a word by itself: not = not(_(_)), in = in(_, _), who = _(who)
    Learned::Atoms(t, m);
    if (m.size() == 1) { t = m.begin()->first; }
    if (m.size() == 1 && TermStr(t) == "PERFECT") { if (uint32_t v = Learned::VerbIn(Meaning("I want to have a dog"))) { return v; } }  //to have, by itself: the verb, nothing being had done
    if (english.starts_with("to ")) { if (uint32_t v = Learned::VerbIn(Meaning("I want " + english))) { t = v; } }  //to love: the doing, not the feeling
    return t;
  }
  bool Teach(const std::string& lang, const std::string& form, const std::string& english) {
    if (std::ifstream(dir + "/lang/" + lang + "/grammar.txt")) { return Fail(false, lang + " has a grammar already"); }
    Shown(lang);  //more of it
    if (size_t plus = english.find(" + "); plus != std::string::npos) {  //du = de + le: two of its own words in one (looked at first: they're no English to look up)
      learned[lang].toldTwo[Lower(form)] = {Lower(english.substr(0, plus)), Lower(english.substr(plus + 3))};
      learned[lang].fitted = false;
      return true;
    }
    for (const std::string& w : Learned::Tokens(english)) { if (w.size() > 1 && !std::isupper((unsigned char)w[0]) && std::isalpha((unsigned char)w[0]) && !lex.KnownForm(w)) { LookUp(w); } }  //wolves, looked up before they're taken for a name; not the s of woman's
    uint32_t t = Meaning(english);
    if (!t) { return Fail(false, "can't read \"" + english + "\" whole"); }
    t = GlossOf(form, english, t);
    learned[lang].Add(form, english, t);  //one it has already is no news
    return true;
  }
  bool ShowLessons(const std::string& lang, const std::string& path, std::vector<std::pair<std::string, std::string>>* tests = nullptr) {
    bool ok = true;
    return ForLines(path, [&](const std::string& line, int) {
      if (line.starts_with(": ")) { if (!Tell(lang, line.substr(2))) { std::cerr << err << "\n"; ok = false; } return true; }  //said of it, in words
      size_t eq = line.find(" = ");
      if (eq == std::string::npos) { return false; }
      std::string f = line.substr(0, eq), e = line.substr(eq + 3);
      if (const size_t a = e.find('\t'), b = e.find('\t', a + 1); b != std::string::npos) {  //came in a lesson program: which, and what it means if that isn't what its English says here
        const std::string by = e.substr(a + 1, b - a - 1), m = e.substr(b + 1);
        e = e.substr(0, a);
        std::string bad;
        const uint32_t t = m.empty() ? 0 : Lesson::Read(m, [&](const std::string& w) { return tree.Find(w, bad); }, bad);
        if (!t && !Teach(lang, f, e)) { std::cerr << err << "\n"; ok = false; return true; }
        if (t) { learned[lang].Add(f, e, t); }
        for (Learned::Lesson& x : learned[lang].lessons) { if (x.form == f && x.means == e && x.by.empty()) { x.by = by; x.given = t != 0; } }
        return true;
      }
      if (f.starts_with("?")) { if (tests) { tests->push_back({f.substr(f.find_first_not_of("? ")), e}); } return true; }
      if (!Teach(lang, f, e)) { std::cerr << err << "\n"; ok = false; }
      return true;
    }) && ok;
  }
  /* How many of a file's sentences never shown (its ? lines) are read to what they mean, and said word for word:
     {read, said, of}; share i of n of them. Apart from those, readToo and saidToo are as good an answer as the file's:
       les loups nagent    wolves, or the wolves: both are said so
       who is the boy?     who and the boy either way round
       they ran            ils or elles, where English doesn't say */
  struct Score { int read = 0, said = 0, of = 0, readToo = 0, saidToo = 0; };
  static uint32_t Loose(uint32_t t) {  //t without the of what's many or a mass, and who first in who is X
    Term x = terms.Get(t);
    if (x.k != TK::App) { return t; }
    std::vector<uint32_t> a;
    for (uint32_t k : x.args) { a.push_back(Loose(k)); }
    if (a.size() == 2 && Speaker::NodeOf(a[0]) == CORE(the)) { std::string g = Learned::Tag(IsApp(a[1]) ? terms.Get(a[1]).args[0] : 0); uint32_t n = Speaker::NodeOf(a[1]); if (g == "PLURAL" || (n && tree.PropOf(n, "mass"))) { return a[1]; } }
    if (a.size() == 3 && Speaker::NodeOf(a[0]) == CORE(being) && Learned::Asks(a[2]) && !Learned::Asks(a[1])) { std::swap(a[1], a[2]); }
    return MkApp(a[0], std::vector<uint32_t>(a.begin() + 1, a.end()));
  }
  /* s, said for what f says: the same but for a pronoun there are several of (ils, elles) and what agrees with it? Or a
     tense the lessons say two ways (il va manger, il mangera), in words they all have */
  bool AsGood(const std::string& lang, const std::string& s, const std::string& f, uint32_t m) {
    Learned& l = learned[lang];
    std::vector<std::string> a = l.Plainly(Learned::Tokens(Lower(s))), b = l.Plainly(Learned::Tokens(Lower(f)));
    int word = 0, alone = 0;
    for (auto& [k, n] : l.saidBy) { if (k.first == Learned::TenseOf(m)) { word += n.first; alone += n.second; } }
    if (word > 1 && alone > 1 && std::ranges::all_of(a, [&](const std::string& w) { return l.words.contains(w); }) && ReadLearned(lang, s) == m && ReadLearned(lang, f) == m) { return true; }
    if (a.size() != b.size()) { return false; }
    bool pro = false;
    for (size_t i = 0; i < a.size(); i++) {
      if (a[i] == b[i]) { continue; }
      auto x = l.sayable.find(a[i]), y = l.sayable.find(b[i]);
      auto of = [&](const std::string& w, auto it) { std::set<uint32_t> ms = it == l.sayable.end() ? std::set<uint32_t>() : it->second; if (auto k = l.words.find(w); k != l.words.end()) { for (auto& [t, n] : k->second) { ms.insert(t); } } return ms; };
      std::set<uint32_t> ms = of(a[i], x), ns = of(b[i], y), both;
      std::ranges::set_intersection(ms, ns, std::inserter(both, both.end()));
      if (both.empty()) { return false; }
      pro |= std::ranges::any_of(both, [](uint32_t t) { return Learned::Pronoun(t); });
    }
    return pro && ReadLearned(lang, s) == m;
  }
  Score ScoreLessons(const std::string& lang, const std::string& path, int i = 0, int n = 1) {
    Score s;
    int k = 0;
    ForLines(path, [&](const std::string& line, int) {
      size_t eq = line.find(" = ");
      if (!line.starts_with("?") || eq == std::string::npos || k++ % n != i) { return true; }
      std::string f = line.substr(line.find_first_not_of("? "), eq - line.find_first_not_of("? "));
      uint32_t m = Meaning(line.substr(eq + 3));
      if (!m) { return true; }
      auto bare = [](const std::string& x) { std::string j, o; for (const std::string& w : Learned::Tokens(x)) { j += w + " "; } for (char c : Lower(j)) { if (!std::string_view(".?!,").contains(c)) { o += c; } } while (!o.empty() && o.back() == ' ') { o.pop_back(); } return o; };  //Tokens: other scripts' stops too
      s.of++;
      uint32_t g = ReadLearned(lang, f);
      std::string say = bare(SayLearned(lang, m));
      s.read += g == m;
      s.said += say == bare(f);
      s.readToo += g && g != m && Loose(g) == Loose(m) && bare(SayLearned(lang, g)) == say;
      s.saidToo += say != bare(f) && AsGood(lang, say, bare(f), m);
      return true;
    });
    return s;
  }
  //A learned language's words (kato = dog, ? for one the lessons leave open) and constructions, the most used first
  std::vector<std::string> Learnt(const std::string& lang) {
    std::vector<std::string> out;
    Shown(lang);
    auto it = learned.find(lang);
    if (it == learned.end()) { return out; }
    it->second.Fit();
    for (auto& [w, ms] : it->second.words) {
      std::string s = w + " =";
      for (auto& [m, n] : ms) { s += (s.ends_with("=") ? " " : ", ") + TermStr(m); }
      out.push_back(s + (it->second.unsure.contains(w) ? "?" : ""));
    }
    for (const std::string& r : it->second.Grammar()) { out.push_back(r); }
    return out;
  }
  //What text of a learned language means (0: its lessons don't say), and meaning t said in it ("": they don't say how)
  uint32_t ReadLearned(const std::string& lang, const std::string& text) { auto it = learned.find(lang); return it == learned.end() ? 0 : it->second.Understand(text); }
  std::string SayLearned(const std::string& lang, uint32_t t) { auto it = learned.find(lang); return it == learned.end() ? "" : it->second.Composed(CanonTerm(t)); }
  /******************** TAUGHT IN WORDS ***********************/
  /* What's said of a learned language in English, by its meaning: the verb comes after the object; adjectives come before
     the noun; the plural of omo is omini; the past of cur is fui; gata is feminine; ma (at the end of a sentence) makes a
     question; ni means not; kato dor means the dog sleeps; the word for dog is kato. Kept as said (a line : SENTENCE of a
     lesson file). Lessons outweigh it (Learn.h TOLD). Said in conversation of a language named: In Zop, ...; asked there
     too: how do you say the dog sleeps in Zop? what does kato dor mean in Zop?
     A word or letter it's about that English has too is heard as a name (Mentioned): no means not, nouns that end in a
     PROBLEM: its words are known by being no words of English: "in Spanish no means not" isn't understood (done: Mentioned) */
  static constexpr const char* MENTION = "xqz";  //stands for it while the sentence is read
  static inline std::string mentioned;           //what it stands for
  static bool Quoted(uint32_t t, std::string& out) {  //words of no language known here, as they were said
    Term x = terms.Get(t);
    if (x.k == TK::App) { return std::ranges::all_of(x.args, [&](uint32_t a) { return Quoted(a, out); }); }
    if (x.k != TK::Sym || !Learned::Name(t)) { return false; }
    std::string w = Learned::Plain(t);
    out += Sep(out) + (Lower(w) == MENTION ? mentioned : w);
    return true;
  }
  static bool Calls(uint32_t t, const std::string& lang) { return Learned::Leaf(t) && Learned::Name(t) && Lower(Learned::Plain(t)) == lang; }
  static uint32_t Within(uint32_t t, const std::string& lang) {  //t with "in Zop" taken off, wherever it was heard
    Term x = terms.Get(t);
    if (x.k != TK::App) { return t; }
    if (x.args.size() == 3 && Speaker::NodeOf(x.args[0]) == CORE(in) && Calls(x.args[2], lang)) { return Within(x.args[1], lang); }
    std::vector<uint32_t> a;
    for (uint32_t k : x.args) { a.push_back(Within(k, lang)); }
    return MkApp(a[0], std::vector<uint32_t>(a.begin() + 1, a.end()));
  }
  static uint32_t Unmarked(uint32_t t) {  //the verb, verbs, a verb: verb
    for (Term x = terms.Get(t); x.k == TK::App && x.args.size() == 2 && (Learned::Tag(x.args[0]) == "PLURAL" || Learned::ClassOf(x.args[0]) == "determiner"); x = terms.Get(t)) { t = x.args[1]; }
    return t;
  }
  static void PartsNamed(uint32_t t, std::vector<std::string>& out) {  //the subject and the object: the parts of a sentence (Learn.h PartsOf)
    Term x = terms.Get(t);
    if (x.k == TK::App && Speaker::NodeOf(x.args[0]) == CORE(and_)) { for (size_t i = 1; i < x.args.size(); i++) { PartsNamed(x.args[i], out); } return; }
    uint32_t n = Speaker::NodeOf(Unmarked(t));
    const std::vector<std::pair<uint32_t, const char*>> names = {{CORE(verb), "verb"}, {CORE(subject), "subject"}, {CORE(object), "object"}, {CORE(adjectiveword), "adjective"}, {CORE(nounword), "noun"},
                                                                 {CORE(article), "article"}, {CORE(prepositionword), "preposition"}};
    for (auto& [id, name] : names) { if (n && n == id) { out.push_back(name); return; } }
    std::string w;
    out.push_back(Quoted(t, w) ? "=" + Lower(w) : "");  //a word of its own: ni comes before the verb
  }
  static uint32_t Doing(uint32_t t, uint32_t verb) {  //PRESENT(verb(...)): the verb(...), 0 if it's not that
    Term x = terms.Get(t);
    if (x.k != TK::App || Learned::Tag(x.args[0]) != "PRESENT") { return 0; }
    Term y = terms.Get(x.args[1]);
    return y.k == TK::App && Speaker::NodeOf(y.args[0]) == verb ? x.args[1] : 0;
  }
  static int SideOf(uint32_t t) {  //the end (of a sentence): 1; the start: -1; 0 neither
    Term x = terms.Get(Unmarked(t));
    if (x.k == TK::App && x.args.size() == 3) { return SideOf(x.args[Learned::Tag(x.args[0]) == "POSSESSIVE" ? 2 : 1]); }  //the end of a sentence
    uint32_t n = Speaker::NodeOf(Unmarked(t));
    if (!n && Learned::Leaf(Unmarked(t))) { std::string w = Learned::Plain(Unmarked(t)); n = w.empty() ? 0 : Speaker::NodeOf(Meaning1(w)); }
    return n == CORE(ending) ? 1 : n == CORE(starting) ? -1 : 0;
  }
  static uint32_t Meaning1(const std::string& w) { for (uint32_t s : tree.SensesOf(w)) { return SenseWord(s); } return MkTag(w + "*"); }
  //Told with one word taken as a name: a grammar word, a letter or two (-a), or the first (no means not), whichever makes sense of it
  bool Mentioned(Learned& l, const std::string& lang, const std::string& sentence) {
    std::vector<std::string> ws = SplitTrim(sentence, ' ');
    for (size_t i = 0; i < ws.size(); i++) {
      std::string w = Lower(ws[i]);
      while (w.size() > 1 && std::ispunct((unsigned char)w.back())) { w.pop_back(); }
      if (w.size() > 1 && w[0] == '-') { w = w.substr(1); }
      if (Forms::Letters(w).size() > 2 && i && !lex.InRole("relative", w)) { continue; }
      std::string s;
      for (size_t k = 0; k < ws.size(); k++) { s += (k ? " " : "") + (k == i ? std::string(MENTION) : ws[k]); }
      mentioned = w;
      uint32_t t = Meaning(s);
      bool ok = t && Told(l, Within(t, lang), sentence);
      mentioned.clear();
      if (ok) { return true; }
    }
    return false;
  }
  //The feminine of lequel is lequel's, as when it's a word known: words of another language are no stuff a thing is made of (Speak.h JustAWord)
  static uint32_t OfAWord(uint32_t t) {
    const Term x = terms.Get(t);
    if (x.k != TK::App) { return t; }
    std::vector<uint32_t> a;
    for (size_t i = 1; i < x.args.size(); i++) { a.push_back(OfAWord(x.args[i])); }
    if (a.size() == 2 && World::NodeOf(x.args[0]) == CORE(of) && Speaker::JustAWord(a[1]) && IsApp(a[0], 1) && World::NodeOf(World::Head(a[0])) == CORE(the)) { return MkApp(MkTag("POSSESSIVE"), {a[1], World::Arg(a[0], 1)}); }
    return MkApp(OfAWord(x.args[0]), a);
  }
  bool Tell(const std::string& lang, const std::string& sentence) {
    if (std::ifstream(dir + "/lang/" + lang + "/grammar.txt")) { return Fail(false, lang + " has a grammar already"); }
    Shown(lang);
    Learned& l = learned[lang];
    if (IsIn(sentence, l.told)) { return true; }
    uint32_t t = Meaning(sentence);
    if (t) { t = OfAWord(t); }
    bool ok = (t && Told(l, Within(t, lang), sentence)) || Mentioned(l, lang, sentence);
    if (!ok && !t) { return Fail(false, "can't read \"" + sentence + "\" whole"); }
    if (!ok) { return Fail(false, "\"" + sentence + "\" says nothing I can use of " + lang + ": " + TermStr(t)); }
    l.told.push_back(sentence);
    l.fitted = false;
    return true;
  }
  /* When a word is used (Learn.h USES), read from what's said of it by the concepts in it, however it's put:
       laquelle is feminine; laquelle is used for feminine nouns    gen feminine
       lesquels is the plural of lequel; the feminine plural of lequel is lesquelles
       beau becomes bel before a vowel sound; bel is used before a vowel sound
       qui is used for people after a preposition; que is used for the object
       qui does not change
       qui means whom after a preposition; que means that for the object: used as English's word is (Relatives)
     PROBLEM: only of words by name: not "adjectives agree with the noun", "nouns that end in a are feminine" (done: KindRule) */
  static uint32_t Named(uint32_t t) {  //the concept a word in a rule is, one guessed as another kind of word too (the feminine)
    uint32_t n = Learned::Leaf(t) ? Speaker::NodeOf(t) : 0;
    return n || !Learned::Leaf(t) || !Learned::Name(t) ? n : Speaker::NodeOf(Meaning1(Lower(Learned::Plain(t))));
  }
  static bool Conditions(uint32_t t, Learned::Use& u) {  //feminine nouns, people after a preposition; false if there's more in it than that
    Term x = terms.Get(t);
    if (x.k == TK::App) {
      const bool had = u.when.contains("is");
      bool ok = std::ranges::all_of(x.args, [&](uint32_t a) { return Conditions(a, u); });
      return ok && !(Learned::ClassOf(x.args[0]) == "determiner" && !had && u.when.contains("is") && u.when["is"] == "thing");  //before a house: one thing, no kind of word
    }
    if (Learned::Tag(t) == "PLURAL" || Learned::Tag(t) == "POSSESSIVE" || Learned::ClassOf(t) == "determiner") { return true; }
    uint32_t n = Named(t);
    if (!n) { return false; }
    const std::vector<std::tuple<uint32_t, const char*, const char*>> of = {{CORE(feminineword), "gen", "feminine"}, {CORE(feminine), "gen", "feminine"}, {CORE(masculineword), "gen", "masculine"}, {CORE(masculine), "gen", "masculine"},
      {CORE(pluralword), "num", "many"}, {CORE(plural), "num", "many"}, {CORE(singularword), "num", "one"}, {CORE(vowel), "next", "vowel"}, {CORE(consonant), "next", "other"}};
    for (auto& [c, k, v] : of) { if (n == c) { u.when[k] = v; return true; } }
    const std::vector<std::pair<uint32_t, const char*>> parts = {{CORE(prepositionword), "P"}, {CORE(subject), "S"}, {CORE(object), "O"}};
    for (auto& [c, p] : parts) { if (n == c) { u.part = p; return true; } }
    if (n == CORE(nounword) || n == CORE(for_) || n == CORE(after) || n == CORE(before) || n == CORE(and_)) { return true; }
    if (tree.Is(n, CORE(person))) { u.when["is"] = "person"; return true; }
    if (IsNoun(n)) { u.when["is"] = "thing"; return true; }  //things, animals
    return false;
  }
  /* Kinds of words (Learn.h KINDS OF WORDS):
       adjectives agree with the noun; verbs agree with the subject; adjectives do not change
       nouns that end in a are feminine
       the plural (of nouns) ends in s; the feminine of adjectives ends in e; the past ends in -ed
       g becomes ge before o */
  static bool KindIn(uint32_t t, std::string& cls, Feats& when) {  //the feminine of adjectives, plural nouns; false if there's more in it
    Term x = terms.Get(t);
    if (x.k == TK::App) { return std::ranges::all_of(x.args, [&](uint32_t a) { return KindIn(a, cls, when); }); }
    if (Learned::Tag(t) == "PLURAL" || Learned::Tag(t) == "POSSESSIVE" || Learned::ClassOf(t) == "determiner") { return true; }
    uint32_t n = Named(t);
    const std::vector<std::pair<uint32_t, const char*>> of = {{CORE(nounword), "kind"}, {CORE(adjectiveword), "quality"}, {CORE(verb), "verb"}, {CORE(article), "determiner"}};
    for (auto& [c, k] : of) { if (n && n == c) { cls = k; return true; } }
    const std::vector<std::tuple<uint32_t, const char*, const char*>> fs = {{CORE(feminineword), "gen", "feminine"}, {CORE(feminine), "gen", "feminine"}, {CORE(masculineword), "gen", "masculine"}, {CORE(masculine), "gen", "masculine"},
      {CORE(pluralword), "num", "PLURAL"}, {CORE(plural), "num", "PLURAL"}, {CORE(past), "tense", "PAST"}};
    for (auto& [c, k, v] : fs) { if (n && n == c) { when[k] = v; return true; } }
    return n && (n == CORE(of) || n == CORE(in) || n == CORE(for_));
  }
  static bool AgreeIn(uint32_t t, Feats& in) {  //the noun in gender, number and case
    Term x = terms.Get(t);
    if (x.k == TK::App) { return std::ranges::all_of(x.args, [&](uint32_t a) { return AgreeIn(a, in); }); }
    uint32_t n = Named(t);
    if (n && n == CORE(caseword)) { in["role"] = "case"; }
    return Learned::ClassOf(t) == "determiner" || (n && (n == CORE(caseword) || n == CORE(nounword) || n == CORE(in) || n == CORE(and_) || n == CORE(gender) || tree.Name(n) == "number"));
  }
  /* FORMS TOLD: which form of a word one is, by the names grammar has for them, any that go together:
       the future of aller is ira; ira is the third person singular future of aller; aller is the infinitive of va
       the plural of omo is omini; the accusative of kniga is knigu; the accusative is used for the object
     Each is where the word stands (Learn.h FEATURES), so a form told is one heard there, and other words change as it does.
     A case is a role: the nominative who does it or what's spoken of, the accusative what it's done to */
  static bool FormNamed(uint32_t t, Feats& at) {  //the third person singular future: false if there's more in it
    Term x = terms.Get(t);
    if (x.k == TK::App) { return std::ranges::all_of(x.args, [&](uint32_t a) { return FormNamed(a, at); }); }
    if (Learned::Tag(t) == "POSSESSIVE" || Learned::ClassOf(t) == "determiner") { return true; }
    if (Learned::Leaf(t)) { for (int k = 1; k <= 3; k++) { if (Learned::Plain(t) == Lexicon::OrdStr(k)) { at["person"] = k == 3 ? "" : std::to_string(k); return true; } } }
    uint32_t n = Named(t);
    if (!n) { return false; }
    if (n == CORE(person) || n == CORE(of)) { return true; }
    const std::vector<std::tuple<uint32_t, const char*, const char*>> of = {{CORE(plural), "num", "PLURAL"}, {CORE(pluralword), "num", "PLURAL"}, {CORE(singularword), "num", ""}, {CORE(singular), "num", ""},
      {CORE(past), "tense", "PAST"}, {CORE(present), "tense", "PRESENT"}, {CORE(futureword), "tense", "FUTURE"}, {CORE(future_adjective), "tense", "FUTURE"}, {CORE(infinitive), "tense", "modal"},
      {CORE(nominativeword), "role", "subj"}, {CORE(nominative), "role", "subj"}, {CORE(accusativeword), "role", "obj"}};
    for (auto& [c, k, v] : of) { if (n == c) { at[k] = v; return true; } }
    return false;
  }
  static bool KindRule(Learned& l, uint32_t t) {
    const auto arg = PartAt;
    const auto node = WordConcept;
    std::string cls, w, v;
    Feats f;
    uint32_t c = arg(t, 1), h = node(arg(c, 0));
    if (h == CORE(not_) || h == CORE(never_)) {  //adjectives do not change
      uint32_t d = arg(c, 1);
      if (node(arg(d, 0)) != CORE(changing) || terms.Get(d).args.size() != 2 || !KindIn(arg(d, 1), cls, f) || cls.empty() || !f.empty()) { return false; }
      l.still.insert(cls);
      return true;
    }
    if (h == CORE(with) && node(arg(arg(c, 1), 0)) == CORE(agreeing)) {  //adjectives agree with the noun
      uint32_t with = node(Unmarked(arg(c, 2)));
      if (!KindIn(arg(arg(c, 1), 1), cls, f) || cls.empty() || !f.empty()) { return false; }
      if (Feats fs; with == CORE(nounword) || AgreeIn(arg(c, 2), fs)) { l.agree[cls].insert({"gen", "num"}); if (fs.contains("role")) { l.agree[cls].insert("role"); } }
      else if (with == CORE(subject)) { l.agree[cls].insert({"num", "person"}); }
      else { return false; }
      return true;
    }
    if (h == CORE(taking) && KindIn(arg(c, 1), cls, f) && !cls.empty() && f.empty()) {  //adjectives take the case of their noun
      uint32_t o = arg(c, 2);
      Feats in;
      const bool own = arg(o, 0) && Learned::Tag(arg(o, 0)) == "POSSESSIVE";  //the case of their noun: POSSESSIVE(their(noun), case)
      uint32_t whose = arg(o, own ? 1 : 2);
      if ((!own && node(arg(o, 0)) != CORE(of)) || !AgreeIn(arg(o, own ? 2 : 1), in) || !in.contains("role") || node(arg(whose, 1) ? arg(whose, 1) : whose) != CORE(nounword)) { return false; }
      l.agree[cls].insert("role");
      return true;
    }
    if (h == CORE(for_) && node(arg(arg(c, 1), 0)) == CORE(using_)) {  //the accusative is used for the object: nouns change by what they do
      Feats is;
      uint32_t part = node(Unmarked(arg(c, 2)));
      if (!FormNamed(arg(arg(c, 1), 2), is) || is.size() != 1 || !is.contains("role") || part != (is["role"] == "subj" ? CORE(subject) : CORE(object))) { return false; }
      l.agree["kind"].insert("role");
      return true;
    }
    auto ends = [&](uint32_t x, uint32_t& of) {  //ending(of) in -s
      if (node(arg(x, 0)) != CORE(in) && node(arg(x, 0)) != CORE(with)) { return false; }
      if (node(arg(arg(x, 1), 0)) != CORE(ending)) { return false; }
      of = arg(arg(x, 1), 1);
      return true;
    };
    uint32_t of = 0;
    if (ends(c, of)) {
      uint32_t end = arg(c, 2);
      if (node(arg(end, 0)) == CORE(in)) { if (!KindIn(arg(end, 2), cls, f)) { return false; } end = arg(end, 1); }  //nouns end in s in the plural
      if (!KindIn(of, cls, f) || f.size() != 1 || !Quoted(end, w)) { return false; }
      if (cls.empty()) { cls = f.contains("num") ? "kind" : f.contains("gen") ? "quality" : "verb"; }
      if (w.size() > 1 && w[0] == '-') { w = w.substr(1); }  //-ed
      l.toldEnds.push_back({cls, f.begin()->first, f.begin()->second, Lower(w)});
      return true;
    }
    if (h == CORE(being)) {  //nouns that end in a are feminine
      uint32_t s = arg(c, 1);
      if (Learned::Tag(arg(arg(s, 2), 0)) != "PRESENT" || !ends(arg(arg(s, 2), 1), of) || !KindIn(arg(s, 1), cls, f) || cls != "kind" || !f.empty()) { return false; }
      if (!KindIn(arg(c, 2), v, f) || !f.contains("gen") || f.size() != 1 || !Quoted(arg(arg(arg(s, 2), 1), 2), w)) { return false; }
      if (w.size() > 1 && w[0] == '-') { w = w.substr(1); }
      l.nounEnds[Lower(w)] = f["gen"];
      return true;
    }
    if (h == CORE(becoming) && node(arg(arg(c, 2), 0)) == CORE(before)) {  //g becomes ge before o: letters, not words
      std::string b;
      if (!Quoted(arg(c, 1), w) || !Quoted(arg(arg(c, 2), 1), v) || !Quoted(arg(arg(c, 2), 2), b)) { return false; }
      if (Forms::Letters(w).size() > 2 || Forms::Letters(b).size() > 2) { return false; }
      l.spells.push_back({Lower(w), Lower(v), Lower(b)});
      return true;
    }
    return false;
  }
  //qui means whom after a preposition, qui acts like whom: used where English's word is (grammar.txt means-person ...)
  static bool Relatives(Learned& l, const std::string& w, uint32_t m) {
    Learned::Use u;
    if (Speaker::NodeOf(m) == 0) { if (Term x = terms.Get(m); x.k == TK::App && x.args.size() == 3 && Speaker::NodeOf(x.args[0])) { if (!Conditions(x.args[2], u)) { return false; } m = x.args[1]; } }
    std::vector<std::string> as;
    std::function<bool(uint32_t)> each = [&](uint32_t x) {  //whom or that
      Term y = terms.Get(x);
      if (y.k == TK::App) { uint32_t h = Speaker::NodeOf(y.args[0]); return (h == CORE(or_) || h == CORE(and_)) && std::ranges::all_of(y.args.begin() + 1, y.args.end(), each); }
      as.push_back(Learned::Name(x) && Lower(Learned::Plain(x)) == MENTION ? mentioned : Lower(Learned::Plain(x)));
      return lex.InRole("relative", as.back());
    };
    if (!each(m)) { return false; }
    bool any = false;
    for (const std::string& e : as) {
      Learned::Use v = u;
      v.word = w;
      if (lex.InRole("means-person", e)) { v.when["is"] = "person"; }
      if (lex.InRole("means-thing", e)) { v.when["is"] = "thing"; }
      std::vector<std::string> parts = {v.part};
      if (v.part.empty() && lex.InRole("means-object", e)) { parts = {"O", "P"}; }
      else if (v.part.empty() && lex.InRole("means-person", e)) { parts = {"S"}; }
      for (const std::string& p : parts) { v.part = p; if (!v.when.empty() || !p.empty()) { l.uses.push_back(v); any = true; } }
    }
    return any;
  }
  static bool ToldUse(Learned& l, uint32_t t, const std::string& sentence) {
    const auto arg = PartAt;
    const auto node = WordConcept;
    auto word = [&](uint32_t x, std::string& w) {  //as it was said: lesquels, heard as many of a lesquel
      bool many = Learned::Tag(arg(x, 0)) == "PLURAL";
      w.clear();
      if (!x || !Quoted(many ? arg(x, 1) : x, w)) { return false; }
      w = Lower(w);
      if (many) { for (const std::string& s : Learned::Tokens(sentence)) { if (Lower(s).starts_with(w) && s.size() > w.size() && s.size() <= w.size() + 2) { w = Lower(s); break; } } }
      return true;
    };
    auto keep = [&](const Learned::Use& u) {
      if (u.when.empty() && u.part.empty()) { return false; }
      l.uses.push_back(u);
      return true;
    };
    uint32_t c = arg(t, 1), h = node(arg(c, 0));
    Learned::Use u;
    if (h == CORE(not_) || h == CORE(never_)) {  //qui does not change
      std::string w;
      if (node(arg(arg(c, 1), 0)) != CORE(changing) || terms.Get(arg(c, 1)).args.size() != 2 || !word(arg(arg(c, 1), 1), w)) { return false; }
      l.fixed.insert(w);
      return true;
    }
    if (h == CORE(becoming) || h == CORE(being)) {
      uint32_t a = arg(c, 1), b = arg(c, 2);
      if (node(arg(b, 0)) == CORE(before) && word(a, u.base) && word(arg(b, 1), u.word)) { return Conditions(arg(b, 2), u) && keep(u); }  //beau becomes bel before a vowel
      if (h == CORE(becoming)) { return false; }
      for (auto [x, y] : {std::pair{a, b}, std::pair{b, a}}) {  //the plural of lequel is lesquels, and the other way round
        u = {};
        if (Learned::Tag(arg(x, 0)) == "POSSESSIVE" && word(arg(x, 1), u.base) && word(y, u.word)) { return Conditions(arg(x, 2), u) && keep(u); }
      }
      u = {};
      return word(a, u.word) && Conditions(b, u) && keep(u);  //laquelle is feminine, is for feminine nouns
    }
    if (h == CORE(of) && node(arg(arg(c, 1), 0)) == CORE(being)) {  //lesquels is the plural of lequel
      return word(arg(arg(c, 1), 1), u.word) && word(arg(c, 2), u.base) && Conditions(arg(arg(c, 1), 2), u) && keep(u);
    }
    uint32_t in = c;  //used for ..., before ..., after ...: round the using
    while (node(arg(in, 0)) != CORE(using_)) {
      uint32_t k = node(arg(in, 0));
      if ((k != CORE(for_) && k != CORE(before) && k != CORE(after)) || !Conditions(arg(in, 2), u)) { return false; }
      in = arg(in, 1);
    }
    return word(arg(in, 2), u.word) && keep(u);
  }
  static bool Told(Learned& l, uint32_t t, const std::string& sentence) {
    const auto arg = PartAt;
    const auto node = WordConcept;
    auto gender = [&](uint32_t x) {  //feminine: a feature's name, no word in a sentence, so heard as an unknown one
      uint32_t n = node(x);
      if (!n && x && Learned::Leaf(x) && Learned::Name(x)) { n = Core::Find(tree, Lower(Learned::Plain(x)), "P:gender"); }
      return n && (n == CORE(feminine) || n == CORE(feminineword)) ? "feminine" : n && (n == CORE(masculine) || n == CORE(masculineword)) ? "masculine" : "";
    };
    if (Learned::Tag(arg(t, 0)) != "PRESENT") { return false; }
    if (KindRule(l, t)) { return true; }
    uint32_t m, order = arg(t, 1), h = node(arg(order, 0));
    std::string w, v;
    //Orders: PRESENT(after(coming(the(verb)), the(object))), PRESENT(last(coming(the(verb))))
    if (uint32_t c = arg(order, 1); c && node(arg(c, 0)) == CORE(coming) && (h == CORE(after) || h == CORE(before) || h == CORE(first) || h == CORE(last) || h == CORE(at))) {
      std::vector<std::string> as, bs;
      PartsNamed(arg(c, 1), as);
      int side = h == CORE(last) ? 1 : h == CORE(first) ? -1 : h == CORE(at) ? SideOf(arg(order, 2)) : 0;
      if (h == CORE(after) || h == CORE(before)) { PartsNamed(arg(order, 2), bs); side = h == CORE(after) ? 1 : -1; }
      else { for (const char* p : {"verb", "subject", "object"}) { if (!IsIn(p, as)) { bs.push_back(p); } } }
      if (!side) { return false; }
      for (const std::string& a : as) {
        for (std::string b : bs) {
          if (a.empty() || b.empty() || a == b) { return false; }
          std::string a1 = a == "noun" && b == "preposition" ? "place" : a;  //a preposition's noun is where
          if (b == "noun" && a == "preposition") { b = "place"; }
          auto first = side < 0 ? std::make_pair(a1, b) : std::make_pair(b, a1);
          l.before.erase({first.second, first.first});  //told otherwise now
          l.before.insert(first);
        }
      }
      return true;
    }
    //Marks: making(ma, a(question)), making(at(ma, the end), a(question))
    if (uint32_t c = Doing(t, CORE(making))) {
      uint32_t who = arg(c, 1), what = node(Unmarked(arg(c, 2)));
      int side = 0;
      if (node(arg(who, 0)) == CORE(at)) { side = SideOf(arg(who, 2)); who = arg(who, 1); if (!side) { return false; } }
      const char* tag = what == CORE(question) ? "QUESTION" : what == CORE(plural) ? "PLURAL" : what == CORE(past) ? "PAST" : what == CORE(present) ? "PRESENT" : nullptr;
      if (!what || !tag || !Quoted(who, w)) { return false; }
      l.marks.push_back({Lower(w), tag, side});
      return true;
    }
    //Meanings: meaning(ni, not(_)), meaning(kato(dor), PRESENT(sleeping(the(dog)))), being(for(the(word), dog), kato)
    auto lesson = [&](const std::string& form, uint32_t means) {
      for (Term x = terms.Get(means); x.k == TK::App && std::ranges::all_of(x.args.begin() + 1, x.args.end(), [](uint32_t a) { return Learned::IsGap(a); }); x = terms.Get(means)) { means = x.args[0]; }  //the word for big: big(_)
      if (Learned::Leaf(means) && Learned::Name(means)) { means = CanonTerm(Meaning1(Lower(Learned::Plain(means)))); }  //the word for big: big** as a thing, the word itself meant
      if (Learned::Leaf(means) && Learned::Name(means)) { return false; }  //a word it doesn't know either
      if (l.Add(form, sentence, means)) { l.lessons.back().told = true; }
      return true;
    };
    if (uint32_t c = Doing(t, CORE(meaning))) {
      m = arg(c, 2);
      if (!m || !Quoted(arg(c, 1), w)) { return false; }
      if (Relatives(l, Lower(w), m)) { return true; }
      if (Learned::Name(m) && Lower(Learned::Plain(m)) == MENTION) { m = Meaning1(mentioned); }
      if (node(m) == CORE(not_) || node(arg(m, 0)) == CORE(not_)) { if (node(m) || Learned::IsGap(arg(m, 1))) { l.marks.push_back({Lower(w), "not", 0}); return true; } }
      return lesson(w, m);
    }
    if (node(arg(order, 0)) == CORE(like_preposition) && node(arg(arg(order, 1), 0)) == CORE(acting)) {  //qui acts like whom
      return Quoted(arg(arg(order, 1), 1), w) && Relatives(l, Lower(w), arg(order, 2));
    }
    auto Form = [&](uint32_t name, uint32_t of, uint32_t is) {  //FORMS TOLD
      Feats at;
      if (Learned::Tag(arg(is, 0)) == "PLURAL") {  //irons: heard as many of an iron
        std::string w1;
        if (!Quoted(arg(is, 1), w1)) { return ToldUse(l, t, sentence); }
        for (const std::string& s : Learned::Tokens(sentence)) { if (s.size() > w1.size() && s.size() <= w1.size() + 2 && Lower(s).starts_with(Lower(w1))) { is = MkTag(Lower(s) + "*"); break; } }
      }
      if (!Quoted(of, w) || !Quoted(is, v) || !FormNamed(name, at) || at.empty()) { return ToldUse(l, t, sentence); }
      if (at.size() == 1 && at.contains("num")) { ToldUse(l, t, sentence); }  //lesquels: a word used of many
      l.toldForms.push_back({Lower(w), at, Lower(v)});
      return true;
    };
    if (h == CORE(of) && node(arg(arg(order, 1), 0)) == CORE(being) && arg(arg(order, 1), 2)) { return Form(arg(arg(order, 1), 2), arg(order, 2), arg(arg(order, 1), 1)); }  //irons is the first person plural future | of aller
    uint32_t c = Doing(t, CORE(being));
    if (c && node(arg(arg(c, 2), 0)) == CORE(like_preposition)) { return Quoted(arg(c, 1), w) && Relatives(l, Lower(w), arg(arg(c, 2), 1)); }  //qui is like whom
    if (!c) { return ToldUse(l, t, sentence); }
    uint32_t s = arg(c, 1), o = arg(c, 2);
    if (node(arg(s, 0)) == CORE(for_) && node(Unmarked(arg(s, 1))) == CORE(word)) { return Quoted(o, w) && lesson(w, arg(s, 2)); }
    //A form: being(of(the(plural), omo), omini), being(POSSESSIVE(omo, plural), omini)
    bool of = node(arg(s, 0)) == CORE(of), pos = arg(s, 0) && Learned::Tag(arg(s, 0)) == "POSSESSIVE";
    if (of || pos) {
      //if (f == CORE(plural)) { ToldUse(l, t, sentence); l.toldForms.push_back({w, "num", "PLURAL", v}); }
      //else if (f == CORE(past)) { l.toldForms.push_back({w, "tense", "PAST", v}); }
      return Form(arg(s, of ? 1 : 2), arg(s, of ? 2 : 1), o);
    }
    if (node(arg(o, 0)) == CORE(of) && arg(o, 2)) { return Form(arg(o, 1), arg(o, 2), s); }  //ira is the future of aller
    if (arg(o, 0) && Learned::Tag(arg(o, 0)) == "POSSESSIVE" && arg(o, 2)) { return Form(arg(o, 2), arg(o, 1), s); }
    if (std::string g = gender(o); !g.empty() && Quoted(s, w)) { l.toldGender[Lower(w)] = g; ToldUse(l, t, sentence); return true; }  //gata is feminine: a noun, or a word for them (laquelle)
    return ToldUse(l, t, sentence);
  }
  //What was said of a language named in the conversation, taken or answered; false: nothing was
  bool LanguageTalk(const std::string& text, std::vector<std::string>& out) {
    if (Language() != "en") { return false; }
    if (!askedOf.empty()) {  //how do you say ... in Zop? answered: words mostly its own or no one's
      std::string lang = askedOf;
      int own = 0, n = 0;
      Learned& l = learned[lang];
      l.Fit();
      for (const std::string& w : Learned::Tokens(text)) { n++; own += l.words.contains(Lower(w)) || l.sayable.contains(Lower(w)) || !lex.KnownForm(w); }
      if (n && own * 2 > n) { std::string e = askedText; askedOf.clear(); return Teach(lang, text, e); }
    }
    std::string lang;
    for (const std::string& w : Learned::Tokens(text)) { if (std::isupper((unsigned char)w[0]) && !lang.size() && Shown(Lower(w))) { lang = Lower(w); } }
    bool named = !lang.empty();
    if (named) { talkedOf = lang; }
    if (!named && text.find(' ') == std::string::npos) { return false; }
    if (!named) {  //Zop is a language
      for (const std::string& w : Learned::Tokens(text)) { if (std::isupper((unsigned char)w[0]) && tree.SensesOf(Lower(w)).empty()) { lang = Lower(w); break; } }
      if (lang.empty() || lang.find('/') != std::string::npos) { return false; }
      std::string is = text;
      bool said = false;
      for (const std::string& w : Learned::Tokens(text)) { for (uint32_t s : tree.SensesOf(Lower(w))) { said |= tree.senses[s].node == CORE(language); } }
      if (!said) { return false; }
      uint32_t c = Doing(Meaning(text), CORE(being));
      Term x = terms.Get(c);
      if (!c || x.args.size() != 3 || !Calls(x.args[1], lang) || Speaker::NodeOf(Unmarked(x.args[2])) != CORE(language)) { return false; }
      if (std::ifstream(dir + "/lang/" + lang + "/grammar.txt")) { return false; }
      learned[lang];
      talkedOf = lang;
      return false;  //World's to know too
    }
    uint32_t t = Meaning(text);
    if (!t) { return false; }
    t = Within(t, lang);
    std::set<std::string> names;
    bool asks = false, means = false, how = false;
    uint32_t say = 0;
    std::function<void(uint32_t)> look = [&](uint32_t x) {
      Term y = terms.Get(x);
      if (y.k == TK::App) {
        if (Speaker::NodeOf(y.args[0]) == CORE(saying) && y.args.size() == 3) { say = y.args[2]; }
        for (uint32_t a : y.args) { look(a); }
        return;
      }
      if (Learned::Tag(x) == "QUESTION") { asks = true; }
      uint32_t n = Speaker::NodeOf(x);
      means |= n && n == CORE(meaning);
      how |= n && n == CORE(how);
      if (Learned::Name(x) && !Calls(x, lang)) { names.insert(Lower(Learned::Plain(x))); }
    };
    look(t);
    if (asks && how && say) { std::string s = SayLearned(lang, say); out.push_back(s.empty() || s.contains('*') ? "I do not know." : s); return true; }
    if (asks && means) {
      std::string f;
      for (const std::string& w : Learned::Tokens(text)) { if (names.contains(Lower(w))) { f += Sep(f) + w; } }
      uint32_t r = f.empty() ? 0 : ReadLearned(lang, f);
      std::string s = !r || TermStr(r).contains('*') ? "" : SayTerm(r);
      if (f.empty()) { return false; }
      out.push_back(s.empty() ? "I do not know." : s);
      return true;
    }
    return !asks && Tell(lang, text);
  }
  /* What it would learn most from (Learn.h ASKING), asked: "How do you say the dogs sleep in Zop?" The next thing said that
     looks like that language is taken for its answer. "" when it's sure of all it can think to ask */
  std::string askedOf, askedText;
  std::string talkedOf;  //the language it was last taught or asked about in this conversation
  std::string AskLesson(const std::string& lang) {
    if (!Shown(lang)) { return ""; }
    Learned& l = learned[lang];
    for (uint32_t t : l.Wonder(20)) {
      l.asked.insert(t);
      std::string e = Unend(SayTerm(t));
      if (e.empty() || Meaning(e) != t) { continue; }  //not one it can ask for in English
      askedOf = lang;
      askedText = e;
      std::string name = lang;
      name[0] = std::toupper((unsigned char)name[0]);
      return "How do you say \"" + Lower1(e) + "\" in " + name + "?";
    }
    return "";
  }
  bool SaveLessons() {
    for (auto& [n, l] : learned) {
      std::ostringstream o;
      for (const Learned::Lesson& x : l.lessons) { if (!x.told) { o << x.form << " = " << x.means << (x.by.empty() ? "" : "\t" + x.by + "\t" + (x.given ? Lesson::Write(x.term, [](uint32_t n) { return tree.Ref(n); }) : "")) << "\n"; } }
      for (const auto& [w, ab] : l.toldTwo) { o << w << " = " << ab.first << " + " << ab.second << "\n"; }
      for (const std::string& x : l.told) { o << ": " << x << "\n"; }
      Keep(MindDir() + "/lang/" + n + ".txt", o.str());
    }
    return true;
  }
  //TranslateTo, one side of it learned. A sentence it can't read or say stays as it was
  std::vector<std::string> TranslateLearned(const std::string& text, const std::string& from, const std::string& to) {
    std::vector<std::pair<uint32_t, std::string>> us;
    if (Shown(from)) {  //PROBLEM: its sentences end where they're written to (. ? !), not where the parse is whole
      std::string s;
      for (size_t i = 0; i <= text.size(); i++) {
        if (i < text.size()) { s += text[i]; }
        if (i < text.size() && !std::string(".?!").contains(text[i])) { continue; }
        while (!s.empty() && s[0] == ' ') { s = s.substr(1); }
        if (!s.empty()) { us.push_back({ReadLearned(from, s), s}); }
        s.clear();
      }
    } else {
      for (const Reading& r : Understand(text)) {
        std::string w;
        for (const std::string& k : r.toks) { w += Sep(w) + k; }
        us.push_back({r.full ? r.terms[0] : 0, w});
      }
    }
    std::string was = Language();
    if (!Shown(to)) { Language(to); }
    std::vector<std::string> out;
    for (auto& [t, w] : us) {
      std::string s = !t ? "" : learned.contains(to) ? SayLearned(to, t) : Say(t);
      out.push_back(s.empty() ? w : s);
    }
    Language(was);
    return out;
  }

  /******************** LESSON PROGRAMS ***********************/
  /* What one mind teaches another, whole (Lesson.h): PackLanguage gives a language it was taught as a program, PackAbout
     what it was told of a kind; LearnFrom takes one, as whoever sent it telling it all at once. The one taught is given the
     lessons, with what they mean by concept, not the grammar worked out from them: it works that out itself (Learn.h Fit),
     beside any lessons it had.
     A program is text from outside, so nothing in it is taken on trust:
       ABLE      it runs on the machine (Machine.h) with its limits, and can only ask for the doings below: concepts, words,
                 lessons, statements of kinds
       ALL       everything it does is noted (Undo.h; languages are changed last, once all the rest went well): anything
                 wrong, anywhere, and the mind is as it was
       SOUND     the dictionary has to pass its own checks after it (TypeTree::Validate)
       BELIEVED  what it tells is its sender's word, weighed by the trust in them (Belief.h). Told otherwise than what's held
                 more surely than their word can make anything, it's refused, and what contradicts it is listed; held less
                 surely, it's kept as word against word, and listed too. A sentence of a language meaning something else in
                 a lesson from someone trusted more is such a contradiction
     TakeBack undoes one kept: exactly, by the journal, with all heard since heard again; or, once that's gone (another
     session, JOURNAL_MAX sentences ago), step by step: its lessons, what was told by it alone, the concepts it made that
     nothing else uses by then.
     PROBLEM: nothing shows a program is from who it's said to be: fine for files copied by hand, a signature is needed
     before any come over a network
     PROBLEM: a contradiction inside one program is only word against its own word, asked about like anyone's */
  struct Taken { std::string name; uint32_t who = 0; std::string did, text; };  //did: a letter for each doing, 1 if it changed anything
  std::vector<Taken> taken;  //programs kept, in order
  static constexpr const char* LESSONS = "lesson language";
  struct Taught {
    bool ok = false;
    std::string err;                  //why it was refused
    std::vector<std::string> made;    //concepts new to it
    std::vector<std::string> told;    //what it was told, said
    std::vector<std::string> against; //what contradicts what it holds
    std::vector<std::string> notes;
    std::map<std::string, int> lessons;  //language: sentences new to it
  };
  static std::string Escaped(const std::string& s) { std::string o; for (char c : s) { o += c == '\n' ? "\\n" : c == '\t' ? "\\t" : c == '\\' ? "\\\\" : std::string(1, c); } return o; }
  static std::string Unescaped(const std::string& s) { std::string o; for (size_t i = 0; i < s.size(); i++) { if (s[i] == '\\' && i + 1 < s.size()) { i++; o += s[i] == 'n' ? '\n' : s[i] == 't' ? '\t' : s[i]; } else { o += s[i]; } } return o; }

  std::string Packed(Lesson& l) {
    Program p;
    p.lang = LESSONS;
    p.term = l.Whole();
    return WriteCode(LESSONS, p);
  }
  //A language it was taught, as a program: "" and err if it has none of it
  std::string PackLanguage(const std::string& lang) {
    if (!Shown(lang)) { Fail(false, "I wasn't taught any " + lang); return ""; }
    if (!Lesson::Language(lang)) { Fail(false, lang + " isn't a name a program can have for a language"); return ""; }
    Lesson l;
    const Learned& k = learned[lang];
    for (const auto& [w, ab] : k.toldTwo) { l.Step("show-two-in-one", {lang, w, ab.first, ab.second}); }
    for (const Learned::Lesson& x : k.lessons) { if (!x.told) { l.Step("show-sentence", {lang, x.form, l.Said(x.term), x.means}); } }
    for (const std::string& s : k.told) { l.Step("say-of-language", {lang, s}); }
    return Packed(l);
  }
  //What it was told of a kind and those under it, and believes (or believes isn't so): statements of kinds, never of anyone
/*  std::string PackAbout(const std::string& kind) {
    const uint32_t n = tree.Find(kind, err);
    if (!n) { return ""; }
    Lesson l;
    int k = 0;
    for (const Fact& f : world.facts) {
      if (!f.generic || !f.Heard() || std::ranges::all_of(f.just, [](const Just& j) { return world.ents[j.source].reference; })) { continue; }
      if (!f.sure.Believed() && !f.sure.Doubted()) { continue; }
      std::vector<uint32_t> ns;
      Lesson::Concepts(f.term, ns);
      if (std::ranges::none_of(ns, [&](uint32_t x) { return tree.Is(x, n); }) || TermStr(f.term).contains('@')) { continue; }
      uint32_t t = f.sure.Doubted() ? World::Negated(f.term) : f.hedge > 0 ? World::Probably(f.term) : f.term;
      if (!Lesson::Tellable(t).empty()) { continue; }
      l.Step("tell-that", {l.Said(t)});
      k++;
    }
    if (!k) { Fail(false, "I wasn't told anything of " + kind + " to teach"); return ""; }
    return Packed(l);
  }
*/
  /* WHAT'S SENT (docs: individuals in the tree design, section 9). What decides is whether it means anything without this mind. What others can
     know too goes along where a lesson rests on it: a word, a law or a number (the dictionary's common), someone or somewhere a reference
     work told of. Who and what is known only from this mind's own life stays (Stays says why): said as someone, or a dog, where what's said
     is still so put that way (Without), else it's held back and asked about first (held), naming who, what would be said, and to whom.
     maySend: what was allowed. A name in a statement of kinds (dogs fear Mary) is hers as much as anywhere */
  struct HeldBack { std::string who, why, would; };
  std::vector<HeldBack> held;  //by the last PackAbout
  std::set<std::pair<std::string, std::string>> maySend;  //who, to whom ("" anyone)
  std::set<std::pair<std::string, std::string>> notSend;  //...and whom it was told not to tell of, or what: over any yes
  bool NotToSend(const std::string& who, const std::string& to) const { return notSend.contains({Lower(who), Lower(to)}) || notSend.contains({Lower(who), ""}); }
  void MaySend(const std::string& who, const std::string& to = "") { maySend.insert({Lower(who), Lower(to)}); std::erase_if(notSend, [&](const auto& x) { return x.first == Lower(who) && (to.empty() || x.second == Lower(to)); }); }
  void MayNotSend(const std::string& who, const std::string& to = "") { notSend.insert({Lower(who), Lower(to)}); std::erase_if(maySend, [&](const auto& x) { return x.first == Lower(who) && (to.empty() || x.second == Lower(to)); }); }
  bool MaySendTo(const std::string& who, const std::string& to) const { return NotToSend(who, to) ? false : maySend.contains({Lower(who), Lower(to)}) || maySend.contains({Lower(who), ""}); }
  std::string AskToSend(const HeldBack& h, const std::string& to = "") const { return (to.empty() ? "May I write" : "May I tell " + to) + " about " + h.who + "? I would say: " + h.would; }
  std::string OneSaid(uint32_t id) { std::vector<bool> all(world.ents.size(), true); const std::string n = NameSaid(id); return n.empty() ? Unend(Lower1(SayTerm(world.Speakable(World::Ref(id), all)))) : IsMention(n) ? MentionedIn(n) : n; }
  //Why one isn't for others to be told of, "" if it is
  std::string Stays(uint32_t id) {
    if (id < FIRST_THING || id == world.speaker || id == world.listener) { return "it's who I talk with"; }
    const Entity& e = world.ents[id];
    if (e.name && World::IsOneWord(e.name)) { return ""; }  //a word
    const bool common = e.Kind() && std::ranges::any_of(tree.Lineage(e.Kind()), [](uint32_t k) { return tree.Flag(k, "common"); });
    if (e.Owner()) { return common ? Stays(e.Owner()) : "it's " + OneSaid(e.Owner()) + "'s"; }  //Newton's law, where Newton goes
    if (common && e.name) { return ""; }
    if (e.name && std::ranges::any_of(world.facts, [&](const Fact& f) { return World::Mentions(f.term, id) && std::ranges::any_of(f.just, [](const Just& j) { return !j.against && world.ents[j.source].reference; }); })) { return ""; }  //it was read of
    return "I know of it only from talk";
  }
  //t with whoever id is not said: someone, a dog. 0 where that would say something else: only what's done, to or by them, is still so
  //(dogs fear Mary: dogs fear someone; dogs that like Mary bark, or dogs do not fear Mary, say more of someone than was meant)
  std::set<uint32_t> same;  //those said of more than once: put as one and the same someone each time (Lesson.h unnamed)
  uint32_t Without(uint32_t t, uint32_t id) {
    if (IsApp(t, 1) && World::Tense(t)) { const uint32_t x = Without(World::Arg(t, 1), id); return x ? MkApp(World::Head(t), {x}) : 0; }
    const Term x = terms.Get(t);
    if (x.k != TK::App || (!World::IsVerb(x.args[0]) && !(x.args.size() == 3 && IsPreposition(World::NodeOf(x.args[0]))))) { return 0; }
    const Entity& e = world.ents[id];
    const uint32_t k = e.Kind(), as = same.contains(id) ? World::Ref(id) : k && !tree.Is(k, CORE(person)) ? World::AKind(k) : World::W(CORE(someone));
    std::vector<uint32_t> a;
    for (size_t i = 1; i < x.args.size(); i++) {
      if (x.args[i] == World::Ref(id)) { a.push_back(as); continue; }
      const uint32_t in = !World::Mentions(x.args[i], id) ? x.args[i] : IsApp(x.args[i], 2) ? Without(x.args[i], id) : 0;
      if (!in) { return 0; }
      a.push_back(in);
    }
    return MkApp(x.args[0], a);
  }
  //Names in t that are someone's met: who they are (@5), not only what they're called
  uint32_t AsOnes(uint32_t t) {
    if (World::IsName(t)) { const uint32_t id = world.NameHere(t); return id ? World::Ref(id) : t; }
    const Term x = terms.Get(t);
    if (x.k != TK::App) { return t; }
    std::vector<uint32_t> a;
    for (size_t i = 1; i < x.args.size(); i++) { a.push_back(AsOnes(x.args[i])); }
    return MkApp(AsOnes(x.args[0]), a);
  }
  static void OnesIn(uint32_t t, std::vector<uint32_t>& ids, std::vector<std::string>& names) {  //those in t, and names of no one met
    const Term x = terms.Get(t);
    if (x.k == TK::App) { for (uint32_t a : x.args) { OnesIn(a, ids, names); } return; }
    if (const uint32_t id = World::RefId(t)) { AddNew(ids, id); }
    else if (World::IsName(t) && WordFacts::Tongue(std::string(World::Name(t))).empty()) { AddNew(names, Lesson::Called(t)); }
  }
  std::string WhoSaid(uint32_t id) { return id == world.speaker || id == SPEAKER ? "you" : OneSaid(id); }
  //t as it can go to whom: 0 if it can't, held saying why
  uint32_t Sendable(uint32_t t, const std::string& to, std::vector<uint32_t>& put) {  //put: those said as someone
    const auto hold = [&](const std::string& who, const std::string& why) { std::vector<bool> all(world.ents.size(), true); if (std::ranges::none_of(held, [&](const HeldBack& h) { return h.who == who; })) { held.push_back({who, why, SayTerm(world.Speakable(t, all))}); } return 0u; };
    std::vector<uint32_t> ids;
    std::vector<std::string> names;
    OnesIn(t, ids, names);
    std::vector<uint32_t> ns;
    Lesson::Concepts(t, ns);
    if (std::ranges::any_of(names, [&](const std::string& n) { return NotToSend(n, to); }) || std::ranges::any_of(ids, [&](uint32_t id) { return NotToSend(WhoSaid(id), to); })) { return 0; }  //told not to: nor as someone
    if (!notSend.empty() && std::ranges::any_of(ns, [&](uint32_t n) { return std::ranges::any_of(tree.Lineage(n), [&](uint32_t k) { return NotToSend(tree.Name(k), to); }); })) { return 0; }
    for (const std::string& n : names) { if (!MaySendTo(n, to)) { return hold(n, "I don't know who or what that is"); } }
    uint32_t out = t;
    for (uint32_t id : ids) {
      const std::string why = Stays(id);
      if (why.empty() || MaySendTo(WhoSaid(id), to)) { continue; }
      out = Without(out, id);
      if (!out) { return hold(WhoSaid(id), why); }
      put.push_back(id);
    }
    return out;
  }
  std::vector<std::string> packed;  //what the last PackAbout tells, said
  static uint32_t MapRefs(uint32_t t, const std::function<uint32_t(uint32_t)>& to) {
    if (World::RefId(t)) { return to(t); }
    const Term x = terms.Get(t);
    if (x.k != TK::App) { return t; }
    std::vector<uint32_t> a;
    for (size_t i = 1; i < x.args.size(); i++) { a.push_back(MapRefs(x.args[i], to)); }
    return MkApp(MapRefs(x.args[0], to), a);
  }
  static uint32_t Unnamed(uint32_t id) { const uint32_t k = Lesson::KindUnnamed(ONES + id); return k == CORE(person) ? World::W(CORE(someone)) : World::AKind(k); }
  /* Sending in conversation: write a lesson about birds for Anne; tell Anne about birds, Anne not being here. What it would have to ask
     is asked, one at a time (sending), and only a bare yes lets it be said; anything else, and nothing's written. Then it's a lesson
     program for her in the mind's own lessons, for whoever it is to give her: nothing here sends it anywhere. You may (not) tell Anne
     about Mary: said once, it holds from then on (maySend, notSend)
     PROBLEM: taken from whoever talks: that it's Mary's to say, not John's, isn't thought of */
  struct Sending { std::string kind, to; std::vector<std::string> no; HeldBack ask; };
  Sending sending;                              //what waits for a yes: kind "" nothing does
  std::map<std::string, std::string> written;   //lessons written: birds for Anne, the program
  static bool SaysYes(const std::vector<std::string>& ws, bool& yes) {  //a bare yes or no, please or you may beside it
    const auto is = [](const std::string& w, uint32_t n) { return std::ranges::any_of(tree.WordSenses(Lower(w), language), [&](uint32_t s) { return tree.senses[s].node == n; }); };
    if (ws.empty() || ws.size() > 4) { return false; }
    yes = is(ws[0], CORE(yes));
    if (!yes) { return is(ws[0], CORE(no_interjection)); }
    return std::ranges::all_of(ws.begin() + 1, ws.end(), [&](const std::string& w) { return is(w, CORE(please)) || is(w, CORE(you)) || is(w, CORE(may)) || is(w, CORE(can)); });
  }
  bool SendTalk(const std::string& text, std::vector<std::string>& out) {
    if (Language() != "en") { return false; }
    const std::vector<std::string> ws = Learned::Tokens(text);
    if (!sending.kind.empty()) {
      Sending s = std::exchange(sending, Sending());
      bool yes = false;
      if (SaysYes(ws, yes)) {
        if (yes) { MaySend(s.ask.who, s.to); } else { s.no.push_back(s.ask.who); }
        return SendOn(s, out);
      }
    }
    bool about = false, does = false;
    for (const std::string& w : ws) { for (const Analysis& a : lex.Analyze(Lower(w))) { for (uint32_t x : tree.WordSenses(a.lemma, language)) { const uint32_t n = tree.senses[x].node; about |= n == CORE(about); does |= SendsBy(n); } } }
    if (!about || !does || text.contains('?')) { return false; }
    bool may = false, no = false, order = false;
    uint32_t t = Meaning(text);
    for (; IsApp(t, 1); t = World::Arg(t, 1)) {
      const uint32_t n = World::NodeOf(World::Head(t));
      if (World::HeadIs(t, "COMMAND")) { order = true; } else if (n == CORE(not_)) { no = !no; } else if (n == CORE(may) || n == CORE(can)) { may = true; } else { return false; }
    }
    if (!t || order == may) { return false; }
    std::string to;
    uint32_t what = 0, verb = 0;
    bool lesson = false, mine = false, whole = true;
    const auto who = [&](uint32_t x) {
      const uint32_t n = World::NodeOf(x);
      if (n == CORE(me)) { mine = true; } else if (n == CORE(anyone) || n == CORE(everyone)) { mine = false; } else if (World::IsName(x)) { to = Lesson::Called(x); } else { whole = false; }
    };
    std::function<void(uint32_t)> look = [&](uint32_t x) {
      if (!IsApp(x)) { lesson |= World::NodeOf(x) == CORE(moral); return; }
      const uint32_t h = World::Head(x), n = World::NodeOf(h);
      if (SendsBy(n)) {
        verb = n;
        if (IsApp(x, 3) && World::Arg(x, 2) && !IsApp(World::Arg(x, 2))) { who(World::Arg(x, 2)); }
        else if (IsApp(x, 2) && (n == CORE(telling) || n == CORE(teaching)) && !IsApp(World::Arg(x, 2))) { who(World::Arg(x, 2)); }
      }
      if ((n == CORE(to_preposition) || n == CORE(for_) || World::HeadIs(x, "DATIVE")) && World::Arity(x)) { who(World::Arg(x, World::Arity(x))); }
      if (n == CORE(about) && !what && World::Arity(x)) { what = World::Arg(x, World::Arity(x)); while (IsApp(what, 2) && (World::NodeOf(World::Head(what)) == CORE(for_) || World::NodeOf(World::Head(what)) == CORE(to_preposition))) { who(World::Arg(what, 2)); what = World::Arg(what, 1); } }
      for (size_t i = 1; i < terms.Get(x).args.size(); i++) { look(terms.Get(x).args[i]); }
    };
    look(t);
    while (IsApp(what, 1)) { what = World::Arg(what, 1); }  //birds, a bird
    if (!verb || !what || IsApp(what) || !whole) { return false; }
    const uint32_t n = World::NodeOf(what);
    const std::string of = n == CORE(me) ? "you" : World::IsName(what) ? Lesson::Called(what) : n ? tree.Name(n) : Lesson::Called(what);
    const std::string said = n == CORE(me) ? "you" : World::IsName(what) ? of : lex.FormOf(KindWord1(what), "PLURAL"), whom = to.empty() ? "anyone" : to;
    if (may || no) {  //you may tell Anne about Mary
      if (mine || (to.empty() && !SaysAnyone(t))) { return false; }
      if (no) { MayNotSend(of, to); } else { MaySend(of, to); }
      out.push_back(no ? "I will not tell " + whom + " about " + said + "." : "I may tell " + whom + " about " + said + " now.");
      return true;
    }
    if (!lesson && (mine || to.empty())) { return false; }  //tell me about birds: said, not written
    return SendOn({of, to, {}, {}}, out);
  }
  static bool SendsBy(uint32_t n) { return n && (n == CORE(telling) || n == CORE(teaching) || n == CORE(writing) || n == CORE(making) || n == CORE(sending)); }
  static bool SaysAnyone(uint32_t t) { if (IsApp(t)) { return std::ranges::any_of(terms.Get(t).args, SaysAnyone); } const uint32_t n = World::NodeOf(t); return n && (n == CORE(anyone) || n == CORE(everyone)); }
  static std::string KindWord1(uint32_t t) { std::string s = World::NodeOf(t) ? tree.Spell(tree.WordFor(World::NodeOf(t), language)) : std::string(World::Name(t)); Unstar(s); return s; }
  bool SendOn(Sending s, std::vector<std::string>& out) {
    const std::string to = s.to.empty() ? "" : " for " + s.to;
    if (NotToSend(s.kind, s.to)) { out.push_back("I was told not to tell " + (s.to.empty() ? "anyone" : s.to) + " about that."); return true; }
    const std::string lang = Lower(s.kind);
    const bool tongue = !tree.Find(s.kind, err) && Shown(lang);
    const std::string prog = tongue ? PackLanguage(lang) : PackAbout(s.kind, s.to);
    if (tongue) { held.clear(); packed.clear(); }
    for (const HeldBack& h : held) { if (std::ranges::none_of(s.no, [&](const std::string& n) { return n == h.who; })) { s.ask = h; sending = s; out.push_back(AskToSend(h, s.to)); return true; } }
    if (prog.empty()) { out.push_back(s.no.empty() ? "I know nothing about that to tell." : "Then I have nothing to tell."); return true; }
    const std::string name = FileSafe(s.kind) + (s.to.empty() ? "" : " for " + FileSafe(s.to));
    written[name] = prog;
    std::string said = "I wrote it" + to + ".";
    if (!packed.empty()) { said += " It says:"; for (size_t i = 0; i < packed.size() && i < SHOWN; i++) { said += " " + packed[i]; } if (packed.size() > SHOWN) { said += " And " + std::to_string(packed.size() - SHOWN) + " more."; } }
    if (kept) { const std::string f = MindDir() + "/lessons/" + name + ".lesson"; Keep(f, prog); said += " It is in " + f + "."; }
    out.push_back(said);
    return true;
  }
  static constexpr size_t SHOWN = 5;  //statements of a lesson said back, at most
  static std::string FileSafe(const std::string& s) { std::string o; for (unsigned char c : s) { o += std::isalnum(c) || c == ' ' || c == '-' || c > 127 ? (char)c : '_'; } return o; }  //no path of anyone's making
  //What's told of written symbols (x ⊕ y = x + y + 1), in f: those it says what is
  static void Symbols(uint32_t t, std::vector<uint32_t>& out) {
    const Term x = terms.Get(t);
    if (x.k == TK::App) { for (uint32_t a : x.args) { Symbols(a, out); } return; }
    if (x.k != TK::Sym || x.s || World::IsTagSym(t) || World::RefId(t)) { return; }
    const std::string n(World::Name(t));
    if (!n.empty() && !std::isalnum((unsigned char)n[0]) && n[0] != '"' && !IsMention(n) && n != "_" && n != "+" && n != "-" && n != "*" && n != "/" && n != "=") { AddNew(out, t); }
  }
  static bool Defines(uint32_t t, uint32_t sym) {
    const uint32_t c = World::Untensed(t);
    return IsApp(c, 2) && World::NodeOf(World::Head(c)) == CORE(being) && IsApp(World::Arg(c, 1)) && World::Head(World::Arg(c, 1)) == sym;
  }
  bool ToTell(const Fact& f) const {  //told of, and sure enough to teach: no story's, nor only read (they can read it too)
    if (!f.Heard() || f.line || std::ranges::all_of(f.just, [](const Just& j) { return world.ents[j.source].reference; })) { return false; }
    return f.sure.Believed() || f.sure.Doubted();
  }
  //What it was told of a kind, of one (Paris), or of a written symbol, with what that rests on; what it can't say without asking is in held
  std::string PackAbout(const std::string& kind, const std::string& to = "") {
    held.clear();
    const uint32_t name = MkTag(kind + "*"), sym = MkTag(kind);
    uint32_t one = 0;
    for (const Entity& e : world.ents) { if (e.id >= FIRST_THING && !e.hidden && e.name && Lower(OneSaid(e.id)) == Lower(kind) && std::isupper((unsigned char)kind[0])) { one = e.id; } }
    const bool written = !one && std::ranges::any_of(world.facts, [&](const Fact& f) { return Defines(f.term, sym) || Defines(f.term, name); });
    const uint32_t n = one || written ? 0 : tree.Find(kind, err);
    if (!n && !one && !written) { return ""; }
    std::vector<uint32_t> tell;  //fact terms, what others rest on first
    std::function<void(const Fact&)> add = [&](const Fact& f) {
      if (IsIn(f.term, tell)) { return; }
      std::vector<uint32_t> ss;
      Symbols(f.term, ss);
      for (uint32_t s : ss) { if (!Defines(f.term, s)) { for (const Fact& g : world.facts) { if (g.term != f.term && ToTell(g) && Defines(g.term, s)) { add(g); } } } }
      AddNew(tell, f.term);
    };
    for (const Fact& f : world.facts) {
      if (!ToTell(f)) { continue; }
      const uint32_t t = AsOnes(f.term);
      std::vector<uint32_t> ns, ids;
      std::vector<std::string> names;
      Lesson::Concepts(t, ns);
      OnesIn(t, ids, names);
      const bool of = one ? IsIn(one, ids) : written ? Defines(f.term, sym) || Defines(f.term, name) : std::ranges::any_of(ns, [&](uint32_t x) { return tree.Is(x, n); }) || std::ranges::any_of(ids, [&](uint32_t id) { return world.ents[id].Kind() && tree.Is(world.ents[id].Kind(), n); });
      if (!of) { continue; }
      if (!f.generic && !written) {  //what's told of one: only of one others can know, or it was asked for by name
        const uint32_t who = World::RefId(World::Arg(World::Untensed(t), 1));
        if (!who || (who != one && !Stays(who).empty())) { continue; }
      }
      add(f);
    }
    Lesson l;
    int k = 0;
    packed.clear();
    same.clear();
    const auto meant = [&](uint32_t x, std::vector<uint32_t>& put) -> uint32_t {
      const auto f = std::ranges::find_if(world.facts, [&](const Fact& g) { return g.term == x; });
      uint32_t t = AsOnes(x);
      t = f->sure.Doubted() ? World::Negated(t) : f->hedge > 0 ? World::Probably(t) : t;
      return Lesson::Tellable(t).empty() ? Sendable(t, to, put) : 0;
    };
    std::map<uint32_t, int> times;  //wugs like someone, dogs fear someone: that it's the same one is said too
    for (uint32_t x : tell) { std::vector<uint32_t> put; if (meant(x, put)) { for (uint32_t id : put) { times[id]++; } } }
    for (const auto& [id, n1] : times) { if (n1 > 1) { same.insert(id); l.unnamed.insert(ONES + id); } }
    held.clear();
    std::vector<bool> all(world.ents.size(), true);
    for (uint32_t x : tell) {
      std::vector<uint32_t> put;
      const uint32_t t = meant(x, put);
      if (!t) { continue; }
      l.Step("tell-that", {l.Said(t)});
      std::string s = SayTerm(world.Speakable(MapRefs(t, [&](uint32_t r) { return same.contains(World::RefId(r)) ? Unnamed(World::RefId(r)) : r; }), all));
      packed.push_back(s);
      k++;
    }
    if (!k) { Fail(false, held.empty() ? "I wasn't told anything of " + kind + " to teach" : "I'd have to ask first"); return ""; }
    return Packed(l);
  }

  static float TrustIn(const World& w, uint32_t who) { return Support(w.TrustOf(who), 1); }
  /* Takes a lesson program from who ("" whoever's talking), called name. keep false: only what it would do (LookOver).
     PROBLEM: its questions about what's told word against word wait for the loop, as any do */
  Taught LearnFrom(const std::string& text, const std::string& who = "", const std::string& name = "a lesson", bool keep = true) {
    Taught r;
    for (const Taken& x : taken) { if (x.name == name && keep) { r.err = "I have a lesson called " + name + " already"; } }
    if (!Lesson::Line(name) || name.empty() || !Lesson::Line(who)) { r.err = "that isn't a name"; }
    if (!r.err.empty()) { Fail(false, r.err); return r; }
    Close();
    const std::shared_ptr<Ops> ops = std::make_shared<Ops>();
    Open(*ops);
    Taken t{name, Source(who), "", text};
    TakeIn(t, r, true);
    if (r.ok && keep) {
      Close();
      journal.push_back({t.who, text, 0, false, ops, became, world.now, name});
      if (journal.size() > JOURNAL_MAX) { journal.pop_front(); }
      taken.push_back(t);
    } else {
      Close();
      ops->Undo();
    }
    if (!journal.empty()) { Open(*journal.back().ops); }  //what's done next is noted with it, as always
    if (!r.ok) { Fail(false, r.err); }
    return r;
  }
  //What a program would do, and whether it would be taken: nothing's kept
  Taught LookOver(const std::string& text, const std::string& who = "") { return LearnFrom(text, who, "a lesson looked over", false); }
  std::vector<uint32_t> became;  //TakeIn: the facts told
  //Does all of it, noted where it's being noted. anew: its lessons too, when all else went well; not when it's only heard again
  void TakeIn(Taken& t, Taught& r, bool anew) {
    struct Shown1 { std::string lang, form, a, b; uint32_t term = 0; char kind = 's'; size_t i = 0; };  //s a sentence, 2 two in one, t told of it
    std::vector<Shown1> shown;
    std::vector<std::string> worse;  //held more surely
    Lesson l;
    l.trust = world.TrustOf(t.who);
    became.clear();
    t.did.clear();
    const size_t doubts = world.doubts.size(), replies = world.replies.size();
    const float word = TrustIn(world, t.who);
    const uint32_t was = world.speaker;
    const std::map<std::string, size_t> takes = {{"know-concept", 3}, {"know-one", 4}, {"give-word", 4}, {"say-of-concept", 2}, {"show-sentence", 4}, {"show-two-in-one", 4}, {"say-of-language", 2}, {"tell-that", 1}};
    auto tongue = [&](const std::string& lang) {
      if (!Lesson::Language(lang)) { l.err = "\"" + lang + "\" isn't a name for a language"; }
      else if (std::ifstream(dir + "/lang/" + lang + "/grammar.txt")) { l.err = lang + " has a grammar already"; }
      return l.err.empty();
    };
    const mach::Asking ask = [&](const std::string& what, const std::vector<std::string>& with) -> std::string {
      l.err.clear();
      const auto it = takes.find(what);
      if (it == takes.end() || with.size() != it->second) { return "I have no way to do " + what + " with " + std::to_string(with.size()); }
      if (!std::ranges::all_of(with, Lesson::Line)) { return "it has a text that isn't one line, or is too long"; }
      t.did += '0';
      const size_t i = t.did.size() - 1;
      if (what == "know-concept") {
        const size_t n = l.making.size();
        if (!l.Concept(with[0], with[1], with[2])) { return l.err; }
        if (l.making.size() > n) { t.did[i] = '1'; }
      }
      else if (what == "know-one") {
        const size_t n = l.met.size();
        if (!l.One(with[0], with[1], with[2], with[3])) { return l.err; }
        if (l.met.size() > n) { t.did[i] = '1'; }
      }
      else if (what == "give-word") { l.Word(with[0], with[1], with[2], with[3]); }
      else if (what == "say-of-concept") { l.Say(with[0], with[1]); }
      else if (what == "show-sentence") {
        const uint32_t m = tongue(with[0]) ? l.Means(with[2]) : 0;
        if (!m) { return l.err.empty() ? "that's no meaning" : l.err; }
        if (Learned::Tokens(with[1]).empty() || with[1].contains(" = ") || with[3].contains(" = ") || std::string("?:/").contains(with[1][0]) || with[3].empty()) { return "that's no sentence and what it means"; }  //kept a line each: FORM = ENGLISH
        shown.push_back({with[0], with[1], with[3], "", m, 's', i});
      }
      else if (what == "show-two-in-one") {
        if (!tongue(with[0])) { return l.err; }
        for (size_t k = 1; k < 4; k++) { if (Learned::Tokens(with[k]).size() != 1 || with[k].find_first_of(" =+?:/") != std::string::npos) { return "\"" + with[k] + "\" isn't a word"; } }
        shown.push_back({with[0], with[1], with[2], with[3], 0, '2', i});
      }
      else if (what == "say-of-language") {
        if (!tongue(with[0])) { return l.err; }
        shown.push_back({with[0], with[1], "", "", 0, 't', i});
      }
      else if (what == "tell-that") {
        const uint32_t m = l.Means(with[0]);
        if (!m) { return l.err; }
        if (const std::string no = Lesson::Tellable(m); !no.empty()) { return no; }
        const std::string s = SayTerm(m);
        bool clash = false;
        const float opp = Lesson::Against(m, clash);
        if (opp > word + 0.001f) { worse.push_back(s); }
        else if (opp > 0 || clash) { r.against.push_back(s); }
        world.speaker = t.who;
        world.heard.clear();
        const size_t a0 = world.absorbed.size();
        world.Absorb(m);
        world.speaker = was;
        became.insert(became.end(), world.absorbed.begin() + std::min(a0, world.absorbed.size()), world.absorbed.end());
        r.told.push_back(s);
        t.did[i] = '1';
      }
      return l.err;
    };
    const Program p = ReadCode(LESSONS, t.text);
    mach::Code code;
    std::vector<int> lines;
    r.err = MakeCode(p, code, lines);
    if (!r.err.empty()) { return; }
    const mach::Ran ran = mach::Run(code, {}, ask);
    world.speaker = was;
    world.replies.resize(std::min(replies, world.replies.size()));  //told, not asked: it doesn't answer back
    if (!ran.ok) { r.err = (ran.at >= 0 && ran.at < lines.size() && lines[ran.at] ? "line " + std::to_string(lines[ran.at]) + ": " : "") + ran.err; return; }
    if (t.did.empty()) { r.err = "there's nothing in it"; return; }
    std::stringstream cap;
    auto* old = std::cerr.rdbuf(cap.rdbuf());
    const bool sound = tree.Validate();
    std::cerr.rdbuf(old);
    if (!sound) { r.err = "the dictionary wouldn't be sound after it: " + cap.str(); return; }
    for (size_t k = doubts; k < world.doubts.size(); k++) { r.notes.push_back("can a " + tree.Name(world.doubts[k].first) + " be a " + tree.Name(world.doubts[k].second) + "?"); }
    for (uint32_t n : l.making) { r.made.push_back(tree.Ref(n)); }
    //Languages: what a sentence means against what lessons it had say
    for (const Shown1& s : shown) {
      if (s.kind != 's' || !anew || !Shown(s.lang)) { continue; }
      const std::vector<std::string> ts = Learned::Tokens(s.form);
      if (ts.size() < 2) { continue; }  //a word can mean several things
      for (const Learned::Lesson& x : learned[s.lang].lessons) {
        if (x.told || x.term == s.term || Learned::Tokens(x.form) != ts) { continue; }
        const auto by = std::ranges::find_if(taken, [&](const Taken& y) { return y.name == x.by; });
        const float had = by == taken.end() ? Support(TRUST_PERSON, 1) : TrustIn(world, by->who);
        (had > word + 0.001f ? worse : r.against).push_back(s.form + ": " + s.a + ", not " + x.means);
      }
    }
    if (!worse.empty()) {
      r.against = worse;
      r.err = "it says what I hold more surely isn't so: " + worse[0] + (worse.size() > 1 ? " (and " + std::to_string(worse.size() - 1) + " more)" : "");
      return;
    }
    r.ok = true;
    for (const Shown1& s : shown) {  //nothing can stop it now
      if (!anew) { break; }
      const bool had = Shown(s.lang);
      Learned& k = learned[s.lang];
      if (s.kind == 's') {
        if (!k.Add(s.form, s.a, s.term)) { continue; }
        k.lessons.back().by = t.name;
        k.lessons.back().given = GlossOf(s.form, s.a, Meaning(s.a)) != s.term;
        r.lessons[s.lang]++;
      } else if (s.kind == '2') {
        if (k.toldTwo.contains(Lower(s.form))) { continue; }
        k.toldTwo[Lower(s.form)] = {Lower(s.a), Lower(s.b)};
        k.fitted = false;
      } else {
        const size_t n = k.told.size();
        if (!Tell(s.lang, s.form)) { r.notes.push_back(err); if (!had && k.lessons.empty() && k.told.empty()) { learned.erase(s.lang); } continue; }
        if (k.told.size() == n) { continue; }
      }
      t.did[s.i] = '1';
    }
    if (int n = 0; std::ranges::for_each(learned, [&](const auto& x) { for (const auto& y : x.second.lessons) { n += y.by == t.name && y.given; } }), n && anew) { r.notes.push_back(std::to_string(n) + " of its sentences say in English something I'd read otherwise: I go by the meanings given"); }
  }
  //One heard since something now undone (Redo): done again, but for its lessons, which are still there
  void TakeAgain(const Heard1& h) {
    const auto it = std::ranges::find_if(taken, [&](const Taken& x) { return x.name == h.lesson; });
    if (it == taken.end()) { return; }
    Close();
    const std::shared_ptr<Ops> ops = std::make_shared<Ops>();
    Open(*ops);
    Taken t = *it;
    Taught r;
    TakeIn(t, r, false);
    Close();
    if (!r.ok) {  //it rested on what was taken back
      ops->Undo();
      Unteach(*it);
      taken.erase(it);
    } else { journal.push_back({h.speaker, h.text, 0, false, ops, became, world.now, h.lesson}); }
    if (!journal.empty()) { Open(*journal.back().ops); }
  }
  //A program's doings again, with what each was given
  std::vector<std::pair<std::string, std::vector<std::string>>> Doings(const std::string& text) {
    std::vector<std::pair<std::string, std::vector<std::string>>> out;
    mach::Code code;
    std::vector<int> lines;
    if (MakeCode(ReadCode(LESSONS, text), code, lines).empty()) { mach::Run(code, {}, [&](const std::string& what, const std::vector<std::string>& with) { out.push_back({what, with}); return std::string(); }); }
    return out;
  }
  //Its lessons out of the languages they were in: each worked out again from what's left
  void Unteach(const Taken& t) {
    const auto all = Doings(t.text);
    std::map<std::string, std::pair<std::set<std::string>, std::set<std::string>>> gone;  //language: what was told of it, two in one
    for (size_t i = 0; i < all.size() && i < t.did.size(); i++) {
      const auto& [what, with] = all[i];
      if (t.did[i] != '1') { continue; }
      if (what == "show-sentence") { gone[with[0]]; }
      if (what == "say-of-language") { gone[with[0]].first.insert(with[1]); }
      if (what == "show-two-in-one") { gone[with[0]].second.insert(Lower(with[1])); }
    }
    for (const auto& [lang, g] : gone) {
      if (!Shown(lang)) { continue; }
      const Learned was = std::move(learned[lang]);
      Learned& k = learned[lang] = Learned();
      for (const auto& [w, ab] : was.toldTwo) { if (!g.second.contains(w)) { k.toldTwo[w] = ab; } }
      for (const Learned::Lesson& x : was.lessons) { if (!x.told && x.by != t.name && k.Add(x.form, x.means, x.term)) { k.lessons.back().by = x.by; k.lessons.back().given = x.given; } }
      for (const std::string& s : was.told) { if (!g.first.contains(s)) { Tell(lang, s); } }
      if (k.lessons.empty() && k.told.empty() && k.toldTwo.empty()) {
        learned.erase(lang);
        if (kept) { disk.Do([f = MindDir() + "/lang/" + lang + ".txt"]() -> Errands::Then { std::error_code ec; std::filesystem::remove(f, ec); return nullptr; }); }  //the mind's own file of it, nothing left to keep in it
      }
    }
  }
  //Undoes what a source said of a word (PLACING WORDS), and doesn't use it again. notes: what stays, and why
  bool TakeBackWord(const std::string& source, const std::string& word, std::vector<std::string>* notes) {
    if (Sources()[source].use == "topics") { return TakeBackAbout(source, word); }
    std::string from = source;
    std::ranges::replace(from, ' ', '_');
    const auto its = [&]() {
      std::vector<uint32_t> out;
      for (uint32_t n = 1; n < tree.nodes.size(); n++) { if (const auto p = tree.nodes[n].props.find("from"); tree.nodes[n].live && p != tree.nodes[n].props.end() && p->second.words.size() > 1 && p->second.words[0] == from && p->second.words[1] == word) { out.push_back(n); } }
      return out;
    };
    //Another language's word for a concept (FOREIGN WORDS)
    const std::vector<std::pair<uint32_t, std::string>> theirs = [&]() {
      std::vector<std::pair<uint32_t, std::string>> out;
      for (uint32_t n = 1; n < tree.nodes.size(); n++) {
        const auto p = tree.nodes[n].props.find("foreign");
        if (!tree.nodes[n].live || p == tree.nodes[n].props.end()) { continue; }
        for (const std::string& t : p->second.words) { if (const std::vector<std::string> v = Parts5(t); v[1] == source && v[2] == word) { out.push_back({n, t}); } }
      }
      return out;
    }();
    for (const auto& [n, t] : theirs) {
      const int lg = tree.LangId(Parts5(t)[0]);
      for (uint32_t s : std::vector<uint32_t>(tree.nodes[n].syns)) { if (tree.senses[s].lang == lg && Lower(tree.Spell(s)) == word) { tree.DropSense(s); } }
      Prop& p = tree.nodes[n].props["foreign"];
      std::erase(p.words, t);
      if (p.words.empty()) { tree.nodes[n].props.erase("foreign"); }
      unwanted.insert(word);
    }
    if (!theirs.empty() && its().empty()) { return true; }
    if (its().empty()) { return Fail(false, "I took nothing " + source + " says of " + word); }
    unwanted.insert(word);
    for (int i = 0; i < journal.size(); i++) {  //as if it had never been known, all since heard again
      if (std::ranges::none_of(Learned::Tokens(journal[i].text), [&](const std::string& w) { return Lower(w).starts_with(word); })) { continue; }
      const std::string text = journal[i].text;
      Redo(i, &text);
      corrected.clear();
      break;
    }
    for (uint32_t n : its()) {
      if (!tree.nodes[n].kids.empty() || Used(n)) { if (notes) { notes->push_back(tree.Name(n) + " stays: something else rests on it by now"); } continue; }
      tree.Erase(n, false);
    }
    return true;
  }
  //Undoes a program kept. notes: what stays, and why
  bool TakeBack(const std::string& name, std::vector<std::string>* notes = nullptr) {
    const auto it = std::ranges::find_if(taken, [&](const Taken& x) { return x.name == name; });
    if (const size_t c = name.find(':'); it == taken.end() && c != std::string::npos && Sources().contains(name.substr(0, c))) { return TakeBackWord(name.substr(0, c), name.substr(c + 1), notes); }
    if (it == taken.end()) { return Fail(false, "I have no lesson called " + name); }
    const Taken t = *it;
    Unteach(t);
    taken.erase(it);
    for (int i = (int)journal.size() - 1; i >= 0; i--) {
      if (journal[i].lesson != name) { continue; }
      Redo(i, nullptr);
      corrected.clear();  //nobody was misheard
      return true;
    }
    //step by step, last first
    const auto all = Doings(t.text);
    Lesson l;
    l.looking = true;
    l.who = t.who;
    std::vector<uint32_t> made, met;
    for (size_t i = 0; i < all.size() && i < t.did.size(); i++) {
      if (all[i].first == "know-concept" && l.Concept(all[i].second[0], all[i].second[1], all[i].second[2]) && t.did[i] == '1') { made.push_back(l.at[all[i].second[0]]); }
      if (all[i].first == "know-one" && l.One(all[i].second[0], all[i].second[1], all[i].second[2], all[i].second[3]) && t.did[i] == '1') { met.push_back(l.at[all[i].second[0]] - ONES); }
    }
    for (size_t i = std::min(all.size(), t.did.size()); i-- > 0;) {
      if (all[i].first != "tell-that" || t.did[i] != '1') { continue; }
      if (const uint32_t m = l.Means(all[i].second[0])) { world.Unsay(CanonTerm(Lesson::Plain(m)), t.who); }
    }
    std::string bad;
    for (uint32_t id : met) {  //one it met there, of whom nothing's told any more
      if (std::ranges::any_of(world.facts, [&](const Fact& f) { return World::Mentions(f.term, id); })) { if (notes) { notes->push_back(OneSaid(id) + " stays: something else rests on it by now"); } continue; }
      world.ents[id].hidden = true;
      world.ents[id].SetKind(0);
    }
    for (size_t i = made.size(); i-- > 0;) {
      const uint32_t n = made[i];
      if (!tree.nodes[n].kids.empty() || Used(n)) { if (notes) { notes->push_back(tree.Name(n) + " stays: something else rests on it by now"); } continue; }
      tree.Erase(n, false);
    }
    return true;
  }
  //Does anything but the dictionary mention concept n: a fact, someone, a lesson?
  //shown: only those still remembered count
  bool Used(uint32_t n, bool shown = false) {
    auto in = [&](uint32_t t) { std::vector<uint32_t> ns; Lesson::Concepts(t, ns); return IsIn(n, ns); };
    for (const Fact& f : world.facts) { if (in(f.term) && !(shown && (OnlyRead(f) || OfNoOne(f)))) { return true; } }
    for (const Entity& e : world.ents) { if (e.Kind() == n && !(shown && e.hidden)) { return true; } }
    for (const auto& [_, l] : learned) { for (const Learned::Lesson& x : l.lessons) { if (in(x.term)) { return true; } } }
    return false;
  }
  //The programs it kept: name, and who from
  std::vector<std::string> Lessons() const {
    std::vector<std::string> out;
    std::vector<bool> said(world.ents.size(), true);
    for (const Taken& t : taken) { out.push_back(t.name + (t.who < world.ents.size() && world.ents[t.who].name ? ", from " + World::Name(world.ents[t.who].name) : "")); }
    for (std::string& s : out) { if (s.ends_with("*")) { s.pop_back(); } }
    return out;
  }

  /******************** TRANSLATING ***********************/
  /* Text in the language read said in language to (Data/lang/<to>'s grammar, the dictionary's words of it): each
     sentence read with how it was said (FlavorOf, Extract), its meaning said there with only the pragmatic marks
     (Flavor::Pragmatic: topic, polite, formal ... are carried; form choices are a language's own), so a sentence
     becomes the other language's shortest wording of the same meaning that keeps its tone. The language read is put
     back after. A sentence that doesn't parse whole is left as it was.
     PROBLEM: a meaning the other language can't word (a construction its grammar lacks) is said nearest, not exactly */
  std::vector<std::string> TranslateTo(const std::string& text, const std::string& to) {
    std::string from = Language();
    if (Shown(from) || Shown(to)) { return TranslateLearned(text, from, to); }  //LEARNED LANGUAGES
    //Glossed(text, to);  //words either language lacks (GLOSSARY)
    if (!Reachable()) { Glossed(text, to); }
    struct Curious { bool& c; const bool was; ~Curious() { c = was; } } looks{curious, std::exchange(curious, curious || !noNetwork)};  //what it doesn't know is looked up (FOREIGN WORDS): said again once it's come (Pending, Settle), it's whole
    auto refs = Speaker::refers;  //what pronouns stood for before (Speak.h PRONOUN GENDER)
    std::vector<std::pair<Utterance, std::string>> us;  //each sentence's meaning and flavor, or its words when not whole
    for (const Reading& r : Understand(text)) {
      std::string w;
      for (const std::string& k : r.toks) { w += Sep(w) + k; }
      if (!r.full) { us.push_back({{}, w}); continue; }
      uint32_t heard = r.terms[0];
      if (auto it = world.sarcasm.find(heard); it != world.sarcasm.end()) { heard = it->second; }  //that is great, meaning bad: said so there too
      uint32_t t = World::Learned(heard, false);
      if (uint32_t what = 0; Parser::Standing(t, &what) && !tree.WordFor(World::NodeOf(what), (uint8_t)std::max(0, tree.LangOf(to)))) { t = Parser::Shortly(t); }  //la nuit était froide: it has no word for the air
      Speaker sp;
      us.push_back({{t, sp.Extract(w, t).Pragmatic()}, w});
    }
    for (const auto& [u, w] : us) { if (u.term) { Rendering(u.term, to); } }
    std::vector<std::string> out;
    if (!Language(to)) { return out; }
    relaying = true;
    struct Relayed { bool& r; ~Relayed() { r = false; } } relayed{relaying};
    //for (auto& [u, w] : us) { out.push_back(u.term ? Say(u) : w); }
    for (auto& [u, w] : us) {
      Speaker::refers = refs;
      if (u.term) { Speaker::Refer(u.term); for (auto& [p, n] : refs) { Speaker::refers[p] = n; } }  //what's said before comes first, else this sentence's own
      out.push_back(u.term ? Say(u) : w);
      Speaker::refers = refs;
      if (u.term) { Speaker::Refer(u.term); }
      refs = Speaker::refers;
    }
    Language(from);
    return out;
  }

  /******************** THE NETWORK (Net.h, Source.h) ***********************/
  /* Words asked of the sources in Data/sources (Wiktionary), and what they send kept with the mind (looked/SOURCE/WORD.txt), so
     nothing is asked for twice. Only the word goes out, and never one that may be someone's name (hush: a capital at the
     start of a sentence; elsewhere they aren't looked up at all). One request at a time, no quicker than the source likes;
     told it's too many, or with no way there, it's quiet for a while and goes on without.
     Nothing waits for an answer (Errand.h): Want says a word is wanted, SendOut sends all that's wanted when nothing's out, and
     Arrive, looked at between one thought or sentence and the next, takes what came.
       told      stay offline / do not go online / go online / are you online?      how do you pronounce hedgehog?
     WHAT IT NEEDS: what a source asks of who runs a program (an address to reach them at) is asked of the user when there's
     a quiet moment, saying what it's for; no is an answer too. Until then nothing's said of them (AS)
     PROBLEM: a name written small is a word like any other, and is asked for
     PROBLEM: what's said here is written in English, not said by Speak */
  static constexpr const char* AS = "dictionary-reader/0.1";  //how it names itself
  static constexpr int QUIET = 60, LONG_QUIET = 3600, REFUSALS = 3;  //seconds without asking; after so many refusals, the long one
  static inline bool noNetwork = false;  //the tests: nothing goes out, whatever a mind thinks
  bool online = true;                    //told it may (go online), or not (stay offline)
  std::function<net::Answer(const std::string& url, const std::string& as)> fetch = [](const std::string& url, const std::string& as) { return noNetwork ? net::Answer{0, "there's no network here", "", {}} : net::Get(url, as); };
  std::function<int64_t()> clock = []() { return (int64_t)std::time(nullptr); };
  std::map<std::string, Source1> sources;
  bool sourced = false, hush = false;
  std::set<std::string> secret;          //pieces of addresses heard (someone, example, org): no words to ask anyone about
  //Addresses in text, their pieces noted as secret
  void Hush(const std::string& text) {
    for (const std::string& w : Source1::Words(text)) {
      const size_t dot = w.find_first_of(".:");
      if (w.find_first_of("@/\\0123456789_=&") == std::string::npos && (dot == std::string::npos || dot + 1 >= w.size() || !std::isalnum((unsigned char)w[dot + 1]))) { continue; }
      std::string p;
      for (char c : w + " ") { if (std::isalpha((unsigned char)c) || (unsigned char)c >= 0x80) { p += c; } else if (!p.empty()) { secret.insert(Lower(p)); p.clear(); } }
    }
  }
  std::map<std::string, Entry> looked1;  //SOURCE/WORD: its entry
  uint64_t pages = 0;  //counts what changes in them (MeaningOf)
  std::set<std::string> unkept;          //those not written yet
  std::vector<std::string> sent;         //every request: when, and the address
  size_t sentKept = 0;
  std::map<std::string, int64_t> quiet;  //source: not before then
  std::map<std::string, int> refused;    //...times in a row it said no
  std::map<std::string, net::Clock::time_point> last;
  std::set<std::string> served;          //those that have been of use: what they need is worth asking for
  std::map<std::string, std::string> given;  //SOURCE KEY: what the user gave for what it needs, "" no
  std::string needAsked;                     //which it just asked for

  std::map<std::string, Source1>& Sources() {
    if (sourced) { return sources; }
    sourced = true;
    std::error_code ec;
    for (const auto& f : std::filesystem::directory_iterator(dir + "/sources", ec)) {
      Source1 s;
      if (f.path().extension() != ".txt") { continue; }
      if (!s.Load(f.path().string())) { std::cerr << s.err << "\n"; continue; }
      sources[s.name] = s;
    }
    return sources;
  }
  static std::string Day(int64_t t) { std::time_t x = t; std::tm d{}; gmtime_r(&x, &d); char b[32]; std::strftime(b, sizeof b, "%Y-%m-%d %H:%M:%S", &d); return b; }
  std::string LookedFile(const std::string& key) const { const size_t s = key.find('/'); return MindDir() + "/looked/" + key.substr(0, s) + "/" + Source1::Percent(key.substr(s + 1)) + ".txt"; }
  //What's kept of word from s, nullptr if it was never asked, or so long ago it should be asked again
  Entry* Kept(Source1& s, const std::string& word) {
    const std::string key = s.name + "/" + word;
    if (!looked1.contains(key)) {
      std::ifstream in(kept ? LookedFile(key) : "");
      if (!kept || !in) { return FromStarter(s, word); }
      Entry e;
      e.source = s.name;
      bool own = false;
      std::string several;
      for (std::string l; std::getline(in, l) && !l.empty();) {
        const size_t c = l.find(": ");
        if (c == std::string::npos) { return nullptr; }
        const std::string k = l.substr(0, c), v = l.substr(c + 2);
        if (k == "own") { own = true; continue; }
        (k == "word" ? e.word : k == "address" ? e.address : k == "when" ? e.when : k == "version" ? e.version : k == "title" ? e.title : k == "several" ? several : e.raw) = v;
      }
      e.several = several == "yes";
      e.there = e.raw == "yes";
      std::stringstream ss;
      ss << in.rdbuf();
      e.raw = ss.str();
      if (e.word != word) { return nullptr; }
      if (own) { if (!Page::Read(std::exchange(e.raw, ""), e)) { return nullptr; } } else { s.Read(e); }
      looked1[key] = e;
      pages++;
    }
    Entry& e = looked1[key];
    if (!e.there && clock() - std::strtoll(e.when.c_str(), nullptr, 10) > int64_t(s.again) * 86400) { return nullptr; }
    return &e;
  }
  /******************** ITS OWN DICTIONARY (Pages.h) ***********************/
  /* What a source sent is kept as this mind took it, not as it was said (OwnPage), one page a word: read back, it's an entry like any,
     weighed and placed the same, with no one asked. A new mind starts with a small one written the same way (Data/dictionary/SOURCE,
     a file a letter, = WORD before each; WriteStarter, ./tai -starter): enough to read by with no network, and for the tests.
     Asked in order: what's in the tree, its own pages, those it started with, then the network */
  bool starter = true;
  std::map<std::string, std::map<std::string, std::string>> started;  //source: word: its page
  /* What everyone knows of a few things that no definition says (Data/dictionary/plain.txt, WORD: SENTENCE, written by hand): a wolf is a
     carnivorous mammal. Taught once the word's placed, as its definition is
       PROBLEM: only until it reads articles (docs: learning from the internet, stage 5) */
  std::map<std::string, std::vector<std::string>> plain;
  bool plainRead = false;
  //What the articles it started with open with, of word: what it is first (ARTICLES)
  static constexpr int EVERYONE = 3;  //sentences: the rest is read when it's idle
  Entry Opening(const std::string& word) {
    for (Source1* s : SourcesOf("topics")) {
      const Entry* e = Kept(*s, word);
      if (!e || e->says.empty()) { continue; }
      Entry x = *e;
      x.raw.clear();
      if (x.says.size() > EVERYONE) { x.says.resize(EVERYONE); }
      return x;
    }
    return {};
  }
  std::vector<std::string> Everyone(const std::string& word) {
    if (!std::exchange(plainRead, true)) { std::ifstream in(dir + "/dictionary/plain.txt"); for (std::string l; std::getline(in, l);) { if (const size_t c = l.find(": "); c != std::string::npos && !l.starts_with("//")) { plain[l.substr(0, c)].push_back(l.substr(c + 2)); } } }
    const auto it = starter ? plain.find(word) : plain.end();
    return it == plain.end() ? std::vector<std::string>{} : it->second;
  }
  Entry* FromStarter(Source1& s, const std::string& word) {
    if (!starter) { return nullptr; }
    if (!started.contains(s.name)) {
      std::map<std::string, std::string>& all = started[s.name];
      std::error_code ec;
      for (const auto& f : std::filesystem::directory_iterator(dir + "/dictionary/" + s.name, ec)) {
        std::ifstream in(f.path());
        std::string* at = nullptr;
        for (std::string l; std::getline(in, l);) { if (l.starts_with("= ")) { at = &all[l.substr(2)]; } else if (at) { *at += l + "\n"; } }
      }
    }
    const auto it = started[s.name].find(word);
    if (it == started[s.name].end()) { return nullptr; }
    Entry e;
    e.word = word;
    e.source = s.name;
    e.there = true;
    e.when = "0";
    if (!Page::Read(it->second, e)) { return nullptr; }
    pages++;
    return &(looked1[s.name + "/" + word] = e);
  }
  /* Which of its word's meanings a concept is: the one it was made from, else, one of the dictionary's own, the first that's of the sort it's
     under, else the first there is. nullptr: no page of it */
  std::map<std::tuple<uint32_t, uint32_t, std::string>, const Meant*> meant1;
  uint64_t meantAt = 0;
  uint64_t meantOf = 0;
  const Meant* MeaningOf(uint32_t n) {
    if (meantAt != tree.gen.v || meantOf != pages) { meant1.clear(); meantAt = tree.gen.v; meantOf = pages; }
    const std::tuple<uint32_t, uint32_t, std::string> key = KeptBy(n);
    if (const auto it = meant1.find(key); it != meant1.end()) { return it->second; }
    const Meant* out = nullptr;
    const uint32_t b = tree.BranchNode(n);
    const Prop* f = tree.nodes[n].props.contains("from") ? tree.PropOf(n, "from") : nullptr;
    if (f && f->words.size() > 2) { if (const Entry* e = Have(f->words[1]); e && e->there) { const size_t i = std::strtoul(f->words[2].c_str(), nullptr, 10); if (i && i <= e->means.size()) { out = &e->means[i - 1]; } } }
    const Prop* nth = !out && tree.nodes[n].props.contains("meaning") ? tree.PropOf(n, "meaning") : nullptr;  //the dictionary says which: hoof (meaning 1)
    for (const std::string& w : out ? std::vector<std::string>{} : World::Spellings(n)) {
      const Entry* e = Have(w);
      if (nth && nth->range && nth->typ >= 1 && e && e->there && nth->typ <= e->means.size()) { out = &e->means[(size_t)nth->typ - 1]; break; }
      for (size_t i = 0; e && e->there && i < e->means.size(); i++) {
        const Meant& m = e->means[i];
        if (m.lang != "en" || PartNode(m.part) != b || !m.forms.empty() || (m.text.empty() && m.over.empty())) { continue; }
        if (!out) { out = &m; }
        if (b != CORE(noun) || tree.nodes[n].parent == CORE(thing)) { break; }
        if (const uint32_t k = KindSaid(m, b); k && tree.Is(k, tree.nodes[n].parent)) { out = &m; break; }
      }
      if (out) { break; }
    }
    meantOf = pages;
    return meant1[key] = out;
  }
  //The words any of its word's meanings are the opposite of: closed, open's in more than one
  std::vector<std::string> AgainstOf(uint32_t n) {
    std::vector<std::string> out;
    const uint32_t b = tree.BranchNode(n);
    if (b != CORE(adjective)) { return out; }
    for (const std::string& w : World::Spellings(n)) {
      if (const Entry* e = Have(w); e && e->there) { for (const Meant& m : e->means) { if (m.lang == "en" && PartNode(m.part) == b) { out.insert(out.end(), m.against.begin(), m.against.end()); } } }
    }
    return out;
  }
  //Is it someone's name, small letters or not? Not mark or rose, whose own meanings are said every day
  bool Proper(const std::string& low) {
    if (!lex.NameSex(low) || lex.Known(low)) { return false; }
    const Entry* e = Have(low);
    if (!e || !e->there) { return true; }
    for (Source1* s : WordSources()) {
      if (s->name != e->source) { continue; }
      int said = 0, seldom = 0;  //most of what it means besides is slang or old: john
      for (const Meant& m : e->means) {
        if (m.lang != "en" || !PartNode(m.part) || !m.of.empty()) { continue; }
        said++;
        seldom += std::ranges::any_of(m.labels, [&](const std::string& l) { const std::string x = s->LabelOf(l); return x == "casual" || x == "rude" || x == "old"; });
      }
      return seldom * 2 > said || !said;
    }
    return true;
  }
  /******************** HOW BIG IT SAYS ***********************/
  /* A thing's definition may say how big it is, next to others or in units: a village, smaller than a town; of a size between a hamlet and a town;
     about 25 cm long. Kept on its page (Meant.sized: under town, over hamlet, about 0.25) and with the kind (prop sized), where SizeOf goes by it
     (World.h HOW BIG) */
  void Sizes(Meant& m) {
    if (m.part != "noun" || m.lang != "en" || !m.of.empty()) { return; }
    const std::vector<std::string> ws = Gist::Words(m.text, false);
    const auto node = [&](const std::string& w, auto is) { return std::ranges::any_of(tree.WordSenses(w, 0), [&](uint32_t p) { return is(tree.senses[p].node); }); };
    const auto rest = [&](size_t i) { std::string x; for (; i < ws.size(); i++) { x += (x.empty() ? "" : " ") + ws[i]; } return ThingsSaid(x); };
    const auto put = [&](const char* k, const std::string& w) { AddNew(m.sized, std::string(k) + " " + w); };
    bool ofsize = false;  //of a size between
    for (size_t i = 0; i < ws.size(); i++) {
      const std::string w = Lower(ws[i]);
      ofsize |= node(w, [](uint32_t n) { return tree.Name(n) == "size"; });
      for (const Analysis& a : lex.Analyze(w)) {
        if (std::ranges::none_of(a.tags, [](uint32_t t) { return syms.Name(t) == "COMPARATIVE"; }) || i + 1 >= ws.size() || !node(Lower(ws[i + 1]), [](uint32_t n) { return n == CORE(than); })) { continue; }
        const bool low = node(a.lemma, [](uint32_t n) { return World::ScaleOf(n) == "size" && tree.Flag(n, "low"); });
        if (!low && !node(a.lemma, [](uint32_t n) { return World::ScaleOf(n) == "size" && tree.Flag(n, "high"); })) { continue; }
        if (const std::vector<std::string> ts = rest(i + 2); !ts.empty()) { put(low ? "under" : "over", ts[0]); }
        break;
      }
      if (ofsize && node(w, [](uint32_t n) { const Prop* p = tree.PropOf(n, "asks"); return p && p->Has("between"); })) {
        if (const std::vector<std::string> ts = rest(i + 1); ts.size() == 2) { put("over", ts[0]); put("under", ts[1]); }
      }
      char* end = nullptr;
      const double v = std::strtod(w.c_str(), &end);
      if (v <= 0 || end == w.c_str() || *end || i + 2 >= ws.size()) { continue; }
      std::string unit = Lower(ws[i + 1]);
      for (const Analysis& a : lex.Analyze(unit)) { if (!a.lemma.empty()) { unit = a.lemma; break; } }
      double by = 0;
      node(unit, [&](uint32_t n) { const Prop* p = tree.PropOf(n, "span"); if (p && p->dim == 'l') { by = p->typ; } return by > 0; });
      const bool across = node(Lower(ws[i + 2]), [](uint32_t n) { bool less = false; return tree.BranchNode(n) == CORE(adjective) && tree.Flag(n, "high") && (World::ScaleOf(n) == "size" || !World::LineOf(World::W(n), less).empty()); });  //long, tall
      if (by > 0 && across) { std::ostringstream o; o << v * by; put("about", o.str()); }
    }
  }
  /******************** WHAT A VERB TAKES ***********************/
  /* What does a doing, and what it's done to, as its page says: in brackets after it, to seize (someone); its labels, of a person; before
     it, (of clothing) to trail; else what its examples show: the police have arrested a suspect. Each in the words for what it is, kept on
     the page (Meant to, by, seento, seenby), counted as heard once the verb is learned (HearTakes)
       PROBLEM: only things: to eat (an event), but not to stop (doing something); who does it is seldom said, and is mostly had from the
       examples and from what doing it's a sort of (the dictionary's mostby) */
  static constexpr float TAKES_W = 6;  //what a definition says it takes, against EXAMPLE_W an example
  //The things said in x, by a word each: a person, animal, or body part: person animal part; someone: person. None if it's no list of things
  std::vector<std::string> ThingsSaid(const std::string& x) {
    std::vector<std::string> out;
    std::vector<std::vector<std::string>> parts{{}};
    for (const std::string& w : Gist::Words(x, false)) { if (Gist::Joins(w)) { parts.push_back({}); } else { parts.back().push_back(w); } }
    for (size_t i = 0; i < parts.size(); i++) {
      std::vector<std::string> ws = parts[i];
      while (!ws.empty() && (Gist::In(ws[0], CORE(determiner)) || Gist::Numeral(ws[0]))) { ws.erase(ws.begin()); }
      if (ws.empty()) { if (!i) { return {}; } continue; }
      size_t e = 0;
      std::string last;
      bool thing = false;
      for (; e < ws.size(); e++) {
        const std::string w = Lower(ws[e]);
        if (lex.InRole("definition-thing", w)) { thing = true; break; }
        if (const std::vector<uint32_t> ps = tree.WordSenses(w, 0); std::ranges::any_of(ps, [](uint32_t p) { return tree.PropOf(tree.senses[p].node, "refers") && tree.Flag(tree.senses[p].node, "refers"); })) {  //someone: a person
          for (uint32_t p : ps) { if (const Prop* r = tree.PropOf(tree.senses[p].node, "refers"); r && !r->words.empty()) { last = r->words[0]; break; } }
          break;
        }
        if (e + 1 < ws.size() && !tree.WordSenses(w + " " + Lower(ws[e + 1]), 0).empty()) { if (Gist::In(w + " " + Lower(ws[e + 1]), CORE(preposition))) { break; } }  //a relative such as a friend
        if (Gist::In(w, CORE(preposition)) || lex.InRole("relative", w) || Gist::In(w, CORE(pronoun))) { break; }
        last = w;
      }
      if (thing) { continue; }
      if (last.empty()) { if (!i) { return {}; } continue; }  //in a list; to a place
      if (!i && ws.size() > 1 && !Gist::In(ws[0], CORE(noun)) && std::ranges::any_of(lex.Unending(Lower(ws[0])), [](const auto& f) { return f.second == "ING"; })) { return {}; }  //putting things away
      if (Gist::In(last, CORE(adverb)) || KindsOf(last).empty()) { if (!i && Gist::In(last, CORE(adverb))) { return {}; } continue; }
      std::string base = last;
      for (const Analysis& a : lex.Analyze(last)) { if (std::ranges::any_of(tree.WordSenses(a.lemma, 0), [](uint32_t p) { return tree.BranchNode(tree.senses[p].node) == CORE(noun); })) { base = a.lemma; break; } }
      if (base == last && !lex.Known(last)) { for (const auto& [stem, f] : lex.Unending(last)) { if (const Entry* p = f.starts_with("PLURAL") ? Have(stem) : nullptr; p && p->there) { base = stem; break; } } }
      if (Source1::Askable(base) && out.size() < 4) { AddNew(out, base); }
    }
    return out;
  }
  void Takes(Meant& m, const std::string& word) {
    if (m.part != "verb" || m.lang != "en" || !m.of.empty()) { return; }
    const std::string of = lex.RoleWord("partitive");
    const auto by = [&](const std::string& x) { for (const std::string& w : ThingsSaid(x)) { AddNew(m.by, w); } };
    for (size_t i = 0; i < m.labels.size(); i++) {  //of a person; of a, computer program
      const std::string l = Lower(m.labels[i]);
      if (!l.starts_with(of + " ") && l != of) { continue; }
      const std::string x = Source1::Trim(l.substr(of.size()));
      const std::vector<std::string> ws = Gist::Words(x, false);
      by(std::ranges::all_of(ws, [](const std::string& w) { return Gist::In(w, CORE(determiner)); }) && i + 1 < m.labels.size() ? m.labels[++i] : x);
    }
    const bool alone = IsIn("intransitive", m.labels) && !IsIn("transitive", m.labels);
    const std::string low = Lower(m.text);
    if (const size_t c = m.text.find(':'); low.starts_with(of + " ") && c != std::string::npos) { by(m.text.substr(of.size(), c - of.size())); }
    for (size_t a = m.text.find('('); a != std::string::npos; a = m.text.find('(', a + 1)) {
      const size_t z = m.text.find(')', a);
      if (z == std::string::npos) { break; }
      const std::string x = Source1::Trim(m.text.substr(a + 1, z - a - 1));
      if (Lower(x).starts_with(of + " ")) { by(x.substr(of.size())); continue; }
      if (alone || !m.to.empty() || Gist::Words(m.text.substr(0, a), false).empty()) { continue; }
      m.to = ThingsSaid(x);
    }
    for (const std::string& x : m.examples) {
      Heard h = ::Hear(x);
      const std::vector<std::string> sen = h.Next();
      if (!h.Done() || sen.empty() || sen.size() > 16) { continue; }
      Scratch tried;  //(Term.h LETTING TERMS GO)
      const Reading r = ReadAside(sen);
      if (r.full) { TakenIn(r.terms[0], word, m); }
    }
  }
  //Who does word, and what it's done to, in what t says
  void TakenIn(uint32_t t, const std::string& word, Meant& m) {
    const Term x = terms.Get(t);
    if (x.k == TK::Lam) { TakenIn(x.args[0], word, m); return; }
    if (x.k != TK::App) { return; }
    for (uint32_t a : x.args) { TakenIn(a, word, m); }
    const Term h = terms.Get(x.args[0]);
    if (h.k != TK::Sym) { return; }
    std::string w = h.s ? tree.Spell(h.s) : syms.Name(h.v);
    Unstar(w);
    if (Lower(w) != word || (h.s && !IsAction(tree.senses[h.s].node))) { return; }
    for (size_t i = 1; i < x.args.size() && i <= 2; i++) {
      std::vector<std::string>& to = i == 1 ? m.seenby : m.seento;
      Heardof u = Uses();
      u.kinds = [&](const std::string& k) { if (to.size() < 6 && Source1::Askable(Lower(k)) && !std::isupper((unsigned char)k[0])) { AddNew(to, Lower(k)); } return std::vector<uint32_t>{}; };
      std::vector<std::vector<uint32_t>> ts;
      u.Things(x.args[i], ts);
      for (const auto& ks : ts) { if (!ks.empty() && IsNoun(ks[0]) && to.size() < 6) { if (const uint32_t w1 = tree.WordFor(ks[0], 0)) { AddNew(to, Lower(tree.Spell(w1))); } } }
    }
  }
  //What m says it takes, counted for verb n as heard
  void HearTakes(uint32_t n, const Meant& m) {
    const auto hear = [&](const std::vector<std::string>& ws, uint32_t at, float all) {
      for (const std::string& w : ws) {
        std::vector<uint32_t> ks = KindsOf(w);
        std::erase_if(ks, [](uint32_t k) { return k == CORE(thing) || tree.nodes[k].parent == CORE(noun); });
        for (uint32_t k : ks) { tree.Hear(n, at, k, all / ks.size()); }
      }
    };
    hear(m.to, 1, TAKES_W / std::max<size_t>(1, m.to.size()));
    hear(m.by, 0, TAKES_W / std::max<size_t>(1, m.by.size()));
    if (m.examples.empty()) { hear(m.seento, 1, EXAMPLE_W); hear(m.seenby, 0, EXAMPLE_W); }  //(else Exemplify)
  }
  //What a verb takes, a line for each of its meanings whose page tells: seize; to take into legal custody: done to person, ship; by police, officer
  std::vector<std::string> TakesOf(const std::string& verb) {
    std::vector<std::string> out;
    const Entry* e = Have(Lower(verb));
    if (!e) { Fail(false, "there's no page for " + verb); return out; }
    for (const Meant& d : e->means) {
      if (d.lang != "en" || PartNode(d.part) != CORE(action) || !d.forms.empty()) { continue; }
      const auto both = [](std::vector<std::string> a, const std::vector<std::string>& b) { std::string x; for (const std::string& w : b) { AddNew(a, w); } for (const std::string& w : a) { x += Sep(x, ", ") + w; } return x; };
      const std::string to = both(d.to, d.seento), by = both(d.by, d.seenby);
      if (!to.empty() || !by.empty()) { out.push_back(d.text + ":" + (to.empty() ? "" : " done to " + to) + (to.empty() || by.empty() ? "" : ";") + (by.empty() ? "" : " by " + by)); }
    }
    return out;
  }
  Entry OwnPage(const Entry& e) {
    Entry o = e;
    o.raw.clear();
    Speaking english(*this, "en");  //what it's explained in
    if (!e.own && e.word.contains(' ')) { for (Meant& m : o.means) { if (m.lang == "en" && m.forms.empty() && m.of.empty()) { m.says = Abstracted(m, e.word); } } }
    std::erase_if(o.terms, [&](const SaidWith& x) { const std::string y = OtherOf(x.text, e.word); return std::ranges::none_of(lex.Analyze(y), [](const Analysis& a) { return a.need == "verb" && lex.HasClass(a.lemma, "verb"); }); });  //those said with a doing
    for (Meant& m : o.means) { if (!e.own) { Takes(m, Lower(e.word)); Sizes(m); } m = Page::Own(m, PartNode(m.part), Telling(m, e.word), Lower(e.word)); }
    return o;
  }
  //Writes what this mind has of words as what a new one starts with: in English, without what's no longer said
  int WriteStarter(const std::string& to, const std::vector<std::string>& words) {
    int n = 0;
    for (Source1* s : WordSources()) {
      std::map<char, std::string> by;
      for (const std::string& w : std::set<std::string>(words.begin(), words.end())) {
        const Entry* k = Kept(*s, w);
        if (!k || !k->there) { continue; }
        Entry e = *k;
        std::erase_if(e.means, [&](const Meant& m) { return m.lang != "en" || m.part.empty() || s->Labelled(m, "old"); });
        std::erase_if(e.sounds, [](const Sounded& x) { return x.lang != "en"; });
        e.renders.clear();
        e.more.clear();
        if (e.means.empty()) { continue; }
        by[std::isalpha((unsigned char)w[0]) ? std::tolower((unsigned char)w[0]) : '_'] += "= " + w + "\n" + Page::Write(OwnPage(e));
        n++;
      }
      std::error_code ec;
      std::filesystem::create_directories(to + "/" + s->name, ec);
      for (const auto& [c, t] : by) { if (const std::string no = WriteFile(to + "/" + s->name + "/" + c + ".txt", t, false); !no.empty()) { std::cerr << no << "\n"; return -1; } }
    }
    for (Source1* s : SourcesOf("topics")) {  //what was taken from articles
      std::map<char, std::string> by;
      for (const std::string& w : std::set<std::string>(words.begin(), words.end())) {
        const Entry* k = Kept(*s, w);
        if (!k || k->says.empty()) { continue; }
        std::string& to1 = by[std::isalpha((unsigned char)w[0]) ? std::tolower((unsigned char)w[0]) : '_'];
        to1 += "= " + w + "\n";
        for (const std::string& x : k->says) { to1 += "says " + x + "\n"; }
        n++;
      }
      std::error_code ec;
      if (!by.empty()) { std::filesystem::create_directories(to + "/" + s->name, ec); }
      for (const auto& [c, x] : by) { if (const std::string no = WriteFile(to + "/" + s->name + "/" + c + ".txt", x, false); !no.empty()) { std::cerr << no << "\n"; return -1; } }
    }
    return n;
  }
  bool SaveLooked() {
    for (const std::string& k : unkept) {
      const Entry& e = looked1[k];
      if (!e.title.empty()) {  //an article: what was taken from it, in this mind's words; not read yet, as sent
        const bool read = e.raw.empty();
        std::string all = read ? "" : e.raw;
        for (const std::string& x : e.says) { all += "says " + x + "\n"; }
        Keep(LookedFile(k), "word: " + e.word + "\naddress: " + e.address + "\nwhen: " + e.when + "\nversion: " + e.version + "\ntitle: " + e.title + (e.several ? "\nseveral: yes" : "") + "\nthere: " + (e.there ? "yes" : "no") + (read ? "\nown: yes" : "") + "\n\n" + all);
        continue;
      }
      //Keep(LookedFile(k), "word: " + e.word + "\naddress: " + e.address + "\nwhen: " + e.when + "\nversion: " + e.version + "\nthere: " + (e.there ? "yes" : "no") + "\n\n" + e.raw);
      Keep(LookedFile(k), "word: " + e.word + "\naddress: " + e.address + "\nwhen: " + e.when + "\nversion: " + e.version + "\nthere: " + (e.there ? "yes" : "no") + "\nown: yes\n\n" + Page::Write(OwnPage(e)));
    }
    unkept.clear();
    if (sentKept < sent.size()) {
      std::string more;
      for (; sentKept < sent.size(); sentKept++) { more += sent[sentKept] + "\n"; }
      Keep(MindDir() + "/sent.txt", more, true);
    }
    if (std::ranges::any_of(quiet, [&](const auto& q) { return q.second > clock(); })) {  //a source that said no is left alone by the next to wake with this mind too
      std::string all;
      for (const auto& [n, till] : quiet) { all += std::to_string(till) + " " + std::to_string(refused[n]) + " " + n + "\n"; }
      Keep(MindDir() + "/quiet.txt", all);
    }
    return true;
  }
  static constexpr size_t TRIED = 60;    //meanings of a word tried: put has as many
  static constexpr int DEPTH = 4;        //how far from word to word, in what words mean
  std::set<std::string> wanted;          //to be asked for, or asked and not back
  std::set<std::string> unanswered;      //asked, and nothing said of them
  std::set<std::string> unwanted;        //taken back by the user: Wiktionary's yeet isn't used (TakeBack)
  std::set<std::string> asked;           //sources with a request out
  std::set<std::string> topics;          //the same, of sources of topics (ARTICLES): what an article's wanted of
  std::set<std::string> names;           //of those, the ones that may be someone's name: each sent alone, with nothing beside it
  std::string netErr;                    //why the last one failed
  bool came = false;                     //something new since last looked
  std::vector<std::pair<std::string, std::string>> later;  //word, question: answered when it's back (how do you pronounce kettle?)
  std::vector<Source1*> SourcesOf(const std::string& use) { std::vector<Source1*> out; for (auto& [n, s] : Sources()) { if (s.use == use) { out.push_back(&s); } } return out; }
  std::vector<Source1*> WordSources() { return SourcesOf("words"); }
  std::set<std::string>& WantedOf(const Source1& s) { return s.use == "words" ? wanted : topics; }
  //What's kept of word, there or not; nullptr: never asked
  const Entry* Have(const std::string& word) {
    const Entry* no = nullptr;
    for (Source1* s : WordSources()) { if (const Entry* e = Kept(*s, word)) { if (e->there) { return e; } no = e; } }
    return no;
  }
  //Wants word looked up: false if it can't be, or it's been (err says why)
  bool Want(const std::string& word) {
    if (!Source1::Askable(word) || secret.contains(Lower(word))) { return Fail(false, "that isn't a word to ask anyone about"); }
    if (hush) { return Fail(false, "it may be someone's name"); }
    if (!online) { return Fail(false, "I was told to stay offline"); }
    if (noNetwork) { return Fail(false, "there's no network here"); }
    if (unanswered.contains(word) || Have(word) || WordSources().empty()) { return Fail(false, "there's no entry for " + word); }
    wanted.insert(word);
    return true;
  }
  //Sends what's wanted, all a source takes at once, if it has nothing out and may be asked. How many requests went
  std::string quietOf;  //the mind whose quiet times were read
  void ReadQuiet() {
    if (!kept || quietOf == MindDir()) { return; }
    quietOf = MindDir();
    std::ifstream in(quietOf + "/quiet.txt");
    int64_t till = 0;
    int no = 0;
    for (std::string n; in >> till >> no && std::getline(in >> std::ws, n);) { if (till > clock()) { quiet[n] = std::max(quiet[n], till); refused[n] = std::max(refused[n], no); } }
  }
  int SendOut() {
    int n = 0;
    if (!online || noNetwork || (wanted.empty() && topics.empty())) { return 0; }
    ReadQuiet();
    //for (Source1* s : WordSources()) {
    for (auto& [n1, s1] : Sources()) {
      Source1* s = &s1;
      if (asked.contains(s->name) || quiet[s->name] > clock()) { continue; }
      std::vector<std::string> some;
      for (const std::string& w : WantedOf(*s)) {
        if ((Kept(*s, w) && !(s->use == "words" && afresh.contains(w))) || some.size() >= (size_t)s->most) { continue; }
        if (s->use != "words" && names.contains(w)) { if (some.empty()) { some.push_back(w); break; } continue; }  //two together would say they go together
        some.push_back(w);
      }
      if (some.empty()) { continue; }
      std::string as = AS;
      for (const auto& [k, why] : s->needs) { if (const auto g = given.find(s->name + " " + k); g != given.end() && !g->second.empty()) { as += " (" + g->second + ")"; } }
      const std::string url = s->Address(some);
      sent.push_back(Day(clock()) + " " + url);
      asked.insert(s->name);
      n++;
      Source1 c = *s;  //its own copy: the errand touches nothing of the mind
      c.unread.clear();
      auto from = net::Clock::now();
      if (const auto it = last.find(s->name); it != last.end() && !net.byHand) { from = it->second + std::chrono::milliseconds(int(s->apart * 1000)); }
      net.Do([this, c, some, as, url, from, get = fetch]() mutable -> Errands::Then {
        std::this_thread::sleep_until(from);
        const net::Answer a = get(url, as);
        std::vector<Entry> es;
        const bool ok = a.Ok() && c.Answered(a.body, some, es);
        for (Entry& e : es) { c.Read(e); }
        const std::string why = !a.err.empty() ? a.err : a.status == 429 ? "it was asked too much" : a.status != 200 ? "it answered " + std::to_string(a.status) : "its answer isn't what I expected";
        return [this, c, some, url, es, ok, why, wait = std::strtoll(a.Head("retry-after").c_str(), nullptr, 10)]() { Came(c, some, url, es, ok, why, wait); };
      });
    }
    return n;
  }
  //What came of a request (on the mind's thread)
  void Came(const Source1& c, const std::vector<std::string>& some, const std::string& url, const std::vector<Entry>& es, bool ok, const std::string& why, int64_t wait) {
    asked.erase(c.name);
    last[c.name] = net::Clock::now();
    if (!ok) {
      const int n = ++refused[c.name];
      quiet[c.name] = clock() + std::clamp<int64_t>(wait, n >= REFUSALS ? LONG_QUIET : QUIET << (n - 1), 86400);
      netErr = c.name + ": " + why;
      came = true;
      return;
    }
    refused[c.name] = 0;
    served.insert(c.name);
    netErr.clear();
    for (const auto& [k, n] : c.unread) { sources[c.name].unread[k] += n; }
    std::set<std::string> left(some.begin(), some.end());
    for (Entry e : es) {
      e.address = url;
      e.when = std::to_string(clock());
      left.erase(e.word);
      looked1[c.name + "/" + e.word] = e;
      pages++;
      unkept.insert(c.name + "/" + e.word);
    }
    for (const std::string& w : some) { WantedOf(c).erase(w); if (c.use == "words") { afresh.erase(w); } }
    //unanswered.insert(left.begin(), left.end());
    for (const std::string& w : left) { unanswered.insert(c.use == "words" ? w : c.name + "/" + w); }
    came = true;
  }
  /* What came since it last looked, taken up: sentences with words now known heard again (Redo), and what's to be said of it said
     (a question asked with such a word answered). Then what's still wanted is sent for. Returns what it said */
  //Was anything heard lately not wholly understood, for a word still being looked up?
  bool Lacking() { return std::ranges::any_of(journal, [&](const Heard1& h) { return std::ranges::any_of(h.lacks, [&](const std::string& w) { return !wanted.empty() && (!tree.SensesOf(w).size() || uses[w].again); }); }); }
  bool promised = false;  //it said it would look something up
  std::vector<std::string> owed;  //...to answer these, as asked
  //What's been answered lately, as said: heard again, an answer may be made of other terms, and it's the same answer
  std::set<std::string> Answered() {
    std::set<std::string> out;
    for (size_t i = world.replies.size() > JOURNAL_MAX ? world.replies.size() - JOURNAL_MAX : 0; i < world.replies.size(); i++) { if (world.replies[i].second != World::DontKnow()) { out.insert(SayTerm(world.replies[i].first) + " " + SayTerm(world.replies[i].second)); } }
    return out;
  }
  //The words of what it owed an answer are known now, not the answer: each looked into (OPEN QUESTIONS), and what's to be said now
  std::vector<std::string> Owing() {
    std::vector<uint32_t> qs;
    const std::vector<std::string> asked = std::exchange(owed, {});
    uint32_t last = 0;
    for (const auto& [q, a] : world.replies) { if (a == World::DontKnow()) { last = q; if (IsIn(SayTerm(q), asked)) { AddNew(qs, q); } } }
    if (qs.empty() && last) { qs.push_back(last); }  //the word is said otherwise now it's known
    std::vector<std::string> out;
    for (uint32_t q : qs) {
      const std::string to = qs.size() > 1 ? AskedThat({q, world.listener}) : "", a = AskedOpen(q);  //more than one: which it's to
      if (a != LOOKING) { out.push_back(to + (a.empty() ? SayReply(World::DontKnow()) : a)); }
      else if (Sought* s = SoughtOf(q)) { s->late = qs.size() > 1; }
    }
    return out;
  }
  std::vector<std::string> Arrive() {
    std::vector<std::string> out;
    if (hearing || replaying) { return out; }
    Hold whole;  //what came comes once (Interrupt.h)
    disk.Take();
    net.Take();
    if (std::exchange(came, false)) {
      more = true;
      for (const std::string& k : std::exchange(doubting, {})) { Rejudge(k); }
      came = false;
      //const std::vector<std::pair<uint32_t, uint32_t>> had(world.replies.begin(), world.replies.end());
      const std::set<std::string> had = Answered();
      bool again = false, still = false;
      std::set<std::string> gone;  //words heard again for: one that still can't be placed isn't tried again until more comes (it was, JOURNAL_MAX times over)
      for (int tries = 0; tries < JOURNAL_MAX; tries++) {
        int at = -1;
        still = false;
        for (int i = 0; i < journal.size() && at < 0; i++) {
          if (journal[i].lacks.empty() || journal[i].lang != Language()) { continue; }
          bool waits = false;
          //for (const std::string& w : journal[i].lacks) { std::set<std::string> in; Place(w, uses[w], true, in, waits); }
          //if (waits) { still = true; } else { at = i; }
          for (const std::string& w : journal[i].lacks) { std::set<std::string> in; if (w.starts_with("=")) { waits |= wanted.contains(w.substr(1)); } else { Place(w, uses[w], true, in, waits); } }
          if (waits) { still = true; }
          else if (std::ranges::any_of(journal[i].lacks, [&](const std::string& w) { return !gone.contains(w); })) { at = i; }
        }
        if (at < 0) { break; }
        for (int i = at; i < journal.size(); i++) { gone.insert(journal[i].lacks.begin(), journal[i].lacks.end()); }  //heard again with all that came
        const std::string text = journal[at].text;
        journal[at].lacks.clear();
        Redo(at, &text);
        corrected.clear();  //nobody was misheard
        again = true;
      }
      if (!came) { better.clear(); }  //(what was heard again may have shown another: next)
      if (again) {
        for (const auto& r : std::vector<std::pair<uint32_t, uint32_t>>(world.replies.begin(), world.replies.end())) {
          if (r.second == World::DontKnow()) { continue; }
          const std::string q = SayTerm(r.first);
          if (!had.contains(q + " " + SayTerm(r.second))) { out.push_back(SayReply(r.second)); std::erase(owed, q); }
        }
        if (promised && !still && (out.empty() || !owed.empty())) { for (const std::string& s : Owing()) { out.push_back(s); } }
        if (!still) { promised = false; owed.clear(); }
      }
      for (const auto& [w, q] : std::exchange(later, {})) {
        if (wanted.contains(w)) { later.push_back({w, q}); continue; }
        std::vector<std::string> l;
        if (!NetTalk(q, l)) { l = Reply(q); }  //does cat rhyme with hat?
        out.insert(out.end(), l.begin(), l.end());
      }
    }
    SendOut();
    for (const std::string& s : out) { Tells(s, 0, ROOTS[1]); }
    return out;
  }
  //Is something on its way that will change what it knows?
  bool Pending() { return net.Busy() || came || (!(wanted.empty() && topics.empty()) && SendOut() > 0); }
  //Waits for all that's on its way, at most seconds: for a caller with nothing else for it to do. What it said of it
  std::vector<std::string> Settle(int seconds = 60) {
    std::vector<std::string> out;
    const auto by = net::Clock::now() + std::chrono::seconds(seconds);
    const auto look = [&]() { for (size_t had = said.size(); Promised() && !LookInto().empty(); had = said.size()) { if (said.size() > had) { out.push_back(said.back()); } } };  //OPEN QUESTIONS
    look();
    while (Pending() && net::Clock::now() < by) {
      if (net.byHand) { net.Go(); } else if (net.Busy()) { bell->Wait(100); }
      for (const std::string& s : Arrive()) { out.push_back(s); }
      look();
    }
    return out;
  }
  //What the sources of words say of word: what's kept, else it's sent for and nullptr returned (err: why there's nothing yet)
  const Entry* EntryOf(const std::string& word) {
    if (const Entry* e = Have(word)) { if (e->there) { err.clear(); return e; } Fail(false, "there's no entry for " + word); return nullptr; }
    if (!Want(word)) { return nullptr; }
    SendOut();
    Fail(false, netErr.empty() ? "I'm looking up " + word : netErr);
    return nullptr;
  }
  //...waiting for it (Settle)
  const Entry* Await(const std::string& word) {
    if (const Entry* e = EntryOf(word)) { return e; }
    if (wanted.contains(word)) { Settle(); return EntryOf(word); }
    return nullptr;
  }
  //How word is said, in the language spoken: IPA, and by whom, the commonest first
  std::vector<Sounded> Pronounced(const std::string& word) {
    std::vector<Sounded> out;
    if (const Entry* e = EntryOf(word)) { std::ranges::copy_if(e->sounds, std::back_inserter(out), [&](const Sounded& s) { return s.lang == Language(); }); }
    return out;
  }

  /******************** HOW WORDS SOUND (Sound.h) ***********************/
  /* How a word is said goes by which it is: read the past, lead the metal, a record and to record.
       Sounds(word)      every way it's said, each with what it's said so for: its own line (sounds.txt), the pronouncing dictionary, its page,
                         made from its stem (wugs: wug) or its two words, else a guess from its letters
       SaidAs            the one for a form of a meaning. A word whose page tells its origins apart (lead) goes by the origin its meaning is of
       SoundsIn(text)    each word of what's said, by what it was understood as
     Nothing here asks the network: a page counts once it's kept.
     PROBLEM: a word met only on its page, of a meaning not learned from it, is said as its first origin is */
  bool Voiced() { return voicing.lang == Language() || voicing.Load(dir, Language()); }  //are the language's sounds known? loaded when first needed
  bool SoundKnown(const std::string& word) { return Voiced() && (voicing.ways.contains(word) || !voicing.Listed(word).empty()); }
  static bool FitsAs(const std::string& when, const std::string& form, uint32_t node) {
    if (std::isupper((unsigned char)when[0])) { return when == form; }
    std::string e;
    const uint32_t k = tree.Find(when, e);
    return k && node && tree.IsAnc(node, k);
  }
  //Which origin of word's page the concept is of, by the meaning it was made from (prop from). 0 not known
  int OriginOf(const std::string& word, uint32_t node) {
    if (!node || node >= tree.nodes.size()) { return 0; }
    const auto& props = std::as_const(tree).nodes[node].props;
    const auto it = props.find("from");
    const Entry* e = it == props.end() || it->second.words.size() != 3 || it->second.words[1] != word ? nullptr : Have(word);
    const int i = e ? std::atoi(it->second.words[2].c_str()) : 0;
    return i > 0 && i <= e->means.size() ? e->means[i - 1].origin : 0;
  }
  //As that origin of it is said: the dictionary's way most like all its page gives for it (an odd or old one among them counts for little)
  Said1 SaidOfOrigin(const std::string& word, const std::vector<Phones>& list, int origin) {
    std::vector<Said1> page = OnPage(word);
    if (std::ranges::all_of(page, [&](const Said1& p) { return p.origin == page[0].origin; })) { return {}; }  //all of it is said alike
    std::erase_if(page, [&](const Said1& p) { return p.origin != origin; });
    if (page.empty() || list.empty()) { return page.empty() ? Said1{} : page[0]; }
    const auto off = [&](const Phones& l) { size_t n = 0; for (const Said1& p : page) { n += Voicing::Apart(l, p.phones); } return n; };
    return {*std::ranges::min_element(list, {}, off), "dictionary", "", origin};
  }
  std::vector<Said1> OnPage(const std::string& word) {  //as its page says it, each once
    std::vector<Said1> out;
    if (const Entry* e = Have(word)) {
      for (const Sounded& s : e->sounds) {
        Said1 x{s.lang == Language() ? voicing.Read(s.ipa) : Phones{}, "page", "", s.origin};
        if (!x.phones.empty() && std::ranges::none_of(out, [&](const Said1& o) { return o.phones == x.phones && o.origin == x.origin; })) { out.push_back(x); }
      }
    }
    return out;
  }
  Said1 SaidAs(const std::string& word, const std::string& lemma, const std::string& form, uint32_t node, int deep = 0) {
    if (!Voiced() || word.empty() || deep > 2) { return {}; }
    const auto fits = [&](const std::string& when) { return FitsAs(when, form, node); };
    const Voicing::Way* own = voicing.Own(word, fits);
    const std::vector<Phones> list = voicing.Listed(word);
    if (own && !own->when.empty() && std::isupper((unsigned char)own->when[0])) { return {own->phones, "dictionary", own->when}; }  //read, the past
    if (const int o = word == lemma && list.size() != 1 ? OriginOf(word, node) : 0) { if (const Said1 s = SaidOfOrigin(word, list, o); !s.phones.empty()) { return s; } }
    if (own) { return {own->phones, "dictionary", own->when}; }
    if (list.size() == 1) { return {list[0], "dictionary"}; }
    if (!lemma.empty() && lemma != word && !form.empty()) {  //lives, of live or of life
      const Said1 stem = SaidAs(lemma, lemma, "", node, deep + 1);
      if (const Phones made = voicing.Ended(stem.phones, form); !made.empty()) {
        if (!list.empty()) { return {list[Voicing::Nearest(list, made)], "dictionary"}; }
        const std::vector<Said1> page = OnPage(word);
        return !page.empty() ? page[0] : Said1{made, stem.Guess() ? stem.from : "built"};
      }
    }
    if (!list.empty()) { return {list[voicing.Which(list, fits)], "dictionary"}; }
    if (const std::vector<Said1> page = OnPage(word); !page.empty()) { return page[0]; }
    if (word.ends_with("'s")) {
      const std::string of = word.substr(0, word.size() - 2);
      const Said1 stem = SaidAs(of, of, "", node, deep + 1);
      return {voicing.Ended(stem.phones, "POSSESSIVE"), stem.Guess() ? stem.from : "built"};
    }
    for (size_t i = 3; i + 3 <= word.size(); i++) {  //two words known here, as one: snowdog
      const std::string a = word.substr(0, i), b = word.substr(i);
      if (!KnownWord(a) || !KnownWord(b)) { continue; }
      const std::vector<Phones> x = voicing.Listed(a), y = voicing.Listed(b);
      if (!x.empty() && !y.empty()) { return {voicing.Together(x[0], y[0]), "built"}; }
    }
    return {voicing.Guess(word), "letters"};
  }
  //What a word may be here: each form of each meaning
  std::vector<std::tuple<std::string, std::string, uint32_t>> FormsAs(const std::string& word) const {
    std::vector<std::tuple<std::string, std::string, uint32_t>> out;
    for (const Analysis& a : lex.Analyze(word)) { for (uint32_t s : tree.WordSenses(a.lemma, language)) { AddNew(out, std::tuple{a.lemma, Lexicon::TagForm(a), tree.senses[s].node}); } }
    return out;
  }
  std::vector<Said1> Sounds(std::string word) {
    word = Lower(word);
    std::vector<Said1> out;
    if (!Voiced()) { return out; }
    const auto add = [&](Said1 s) { if (!s.phones.empty() && std::ranges::none_of(out, [&](const Said1& o) { return o.phones == s.phones; })) { out.push_back(std::move(s)); } };
    if (const auto it = voicing.ways.find(word); it != voicing.ways.end()) {
      for (const Voicing::Way& w : it->second) { if (w.when.empty()) { add({w.phones, "dictionary"}); } }  //the usual first
      for (const Voicing::Way& w : it->second) { if (!w.when.empty()) { add({w.phones, "dictionary", w.when}); } }
    }
    const std::vector<Phones> list = voicing.Listed(word);
    const auto is = FormsAs(word);
    const auto doing = [](const auto& f) { return IsAction(std::get<2>(f)); };
    if (out.empty() && list.size() > 1) {
      const size_t as = voicing.Which(list, [](const std::string& w) { return w == "action"; }), other = voicing.Which(list, [](const std::string&) { return false; });
      const bool both = as != other && std::ranges::any_of(is, doing) && !std::ranges::all_of(is, doing);
      if (as != other && !both && !is.empty()) { add({list[doing(is[0]) ? as : other], "dictionary"}); }
      else if (as != other) { add({list[other], "dictionary", "thing"}); add({list[as], "dictionary", "action"}); }
    }
    for (const Phones& p : list) { add({p, "dictionary"}); }
    if (!out.empty()) { return out; }
    out = OnPage(word);
    for (const auto& [lemma, form, n] : is) { if (out.empty() || out[0].from == "built") { add(SaidAs(word, lemma, form, n)); } }
    if (out.empty()) { add(SaidAs(word, word, "", 0)); }
    if (std::ranges::any_of(out, [](const Said1& s) { return !s.Guess(); })) { std::erase_if(out, [](const Said1& s) { return s.Guess(); }); }
    return out;
  }
  //Said in answer to how it's pronounced: /ˈɹɛkɚd/ (noun), /ɹəˈkɔɹd/ (verb). A guess with probably
  std::string SoundsSaid(const std::string& word) {
    const std::vector<Said1> all = Sounds(word);
    if (all.empty()) { return ""; }
    const auto when = [](const std::string& w) { return w == "action" ? "verb" : w == "thing" ? "noun" : Lower(w); };
    std::string out;
    for (const Said1& s : all) { if (&s == &all[0] || !s.when.empty()) { out += Sep(out, ", ") + voicing.Ipa(s.phones) + (s.when.empty() ? "" : std::string(" (") + when(s.when) + ")"); } }
    return all[0].Guess() ? "Probably " + out + "." : out;
  }
  struct Sound1 { std::string word; Said1 said; };
  //The words of text as they're said, their capitals kept: 3 is three, snow-white two words unless it's known as one
  std::vector<std::string> WordsSaid(const std::string& text) {
    std::vector<std::string> out;
    std::stringstream ss(text);
    const auto in = [](char c) { return std::isalnum((unsigned char)c) || (unsigned char)c >= 0x80; };
    for (std::string w; ss >> w;) {
      if (IsMention(w)) { w = MentionedIn(w); }
      while (!w.empty() && !in(w[0])) { w.erase(0, 1); }
      while (!w.empty() && !in(w.back())) { w.pop_back(); }
      if (w.empty()) { continue; }
      const std::string said = std::isdigit((unsigned char)w[0]) ? lex.Spell(w) : w;
      if (said == w && voicing.Listed(Lower(w)).size()) { out.push_back(w); continue; }
      std::string part;
      for (char c : said + " ") { if (c != ' ' && c != '-') { part += c; } else if (!part.empty()) { out.push_back(std::exchange(part, "")); } }
    }
    return out;
  }
  std::vector<Sound1> SoundsIn(const std::string& text) {
    std::vector<Sound1> out;
    if (!Voiced()) { return out; }
    Context ctx = context;
    std::vector<std::vector<std::string>> sens;
    for (Heard h = ::Hear(text); !h.Done();) { sens.push_back(h.Next()); }
    size_t at = 0, from = 0;  //the sentence and the token of it the next word is looked for from
    std::map<std::string, Reading> read;  //each sentence as it's understood, once that's needed
    for (const std::string& w : WordsSaid(text)) {
      const std::string low = Lower(w);
      size_t s = at, i = from;
      while (s < sens.size() && (i >= sens[s].size() || Lower(sens[s][i]) != low)) { if (++i >= sens[s].size()) { s++; i = 0; } }
      if (s == sens.size()) { out.push_back({w, SaidAlone(w)}); continue; }  //joined with another (doesn't: does not)
      for (; at < s; at++) { ::Read(sens[at]); Parser::stanceOf = 0; Parser::politeOf = false; }  //what's said before tells what's talked about
      from = i + 1;
      const std::string as = i ? w : low;  //a capital that only starts the sentence tells nothing
      const std::vector<Said1> ways = WaysHere(low);
      if (ways.size() < 2 || (as != low && voicing.ways.contains(as))) { out.push_back({w, ways.size() == 1 && as == low ? ways[0] : SaidAlone(as)}); continue; }
      const int nth = std::count_if(sens[s].begin(), sens[s].begin() + i, [&](const std::string& x) { return Lower(x) == low; });
      out.push_back({w, SaidHere(low, sens[s], nth, ways, read)});
    }
    context = ctx;
    return out;
  }
  //A known word in a role the tree doesn't give it, or one not known: what's guessed of it (to wind; a wind)
  Said1 SaidAsGuess(const std::string& low, const LexItem& li) {
    std::string form, lemma;
    std::function<void(uint32_t)> look = [&](uint32_t t) {
      const Term x = terms.Get(t);
      if (x.k == TK::Sym) {
        std::string n = std::string(syms.Name(x.v));
        if (n == "PAST" || n == "PLURAL") { form = n; } else if (n.ends_with("*") && lemma.empty()) { Unstar(n); lemma = n; }
      }
      for (uint32_t a : x.args) { look(a); }
    };
    look(li.term);
    if (lemma.empty()) { return {}; }
    if (form.empty() && lemma != low) { form = low.ends_with("ing") ? "ING" : low.ends_with("s") ? "PRESENT" : "PARTICIPLE"; }
    const std::string cls = li.type.substr(0, li.type.find_first_of(".?"));
    return SaidAs(low, lemma, form, cls == "action" ? CORE(action) : cls == "adjective" ? CORE(adjective) : CORE(thing));
  }
  std::vector<Said1> WaysHere(const std::string& low) {
    std::vector<Said1> out;
    if (!voicing.ways.contains(low) && voicing.Listed(low).size() < 2) { return out; }  //one way only, however it's meant
    const auto add = [&](const Said1& s) { if (!s.phones.empty() && std::ranges::none_of(out, [&](const Said1& x) { return x.phones == s.phones; })) { out.push_back(s); } };
    for (const auto& [lemma, form, n] : FormsAs(low)) { add(SaidAs(low, lemma, form, n)); }
    for (const LexItem& li : lex.Lookup(low)) { if (Parser::IsGuess(li.term)) { add(SaidAsGuess(low, li)); } }
    return out;
  }
  Said1 SaidAlone(const std::string& w) {
    if (voicing.ways.contains(w) && w != Lower(w)) { return SaidAs(w, w, "", 0); }  //Polish
    const std::vector<Said1> all = Sounds(w);
    if (w.size() > 1 && std::ranges::all_of(w, [](unsigned char c) { return std::isupper(c); }) && (all.empty() || all[0].Guess())) {  //TAX is a word, BBC its letters
      Phones ps;
      for (char c : w) { const std::vector<Phones> l = voicing.Listed(std::string(1, std::tolower((unsigned char)c))); if (!l.empty()) { ps = voicing.Together(ps, l.back()); } }
      voicing.OneStress(ps);
      return {ps, "built"};
    }
    return all.empty() ? Said1{} : all[0];
  }
  //As it is in this sentence: read with it only as each way would have it, the meaning stays what it is for the right one
  Said1 SaidHere(const std::string& low, const std::vector<std::string>& toks, int nth, const std::vector<Said1>& ways, std::map<std::string, Reading>& read) {
    const Context was = context;
    std::string key;
    for (const std::string& t : toks) { key += t + " "; }
    if (!read.contains(key)) { read[key] = ::ReadAside(toks); }
    const Reading& as = read[key];
    Said1 best = SaidAlone(low);
    float most = -1e9f;
    for (const Said1& way : ways) {
      context = was;
      Parser::onlyWord = low;
      Parser::onlyNth = nth;
      Parser::onlyAs = [&](const Analysis& a, uint32_t s) { return SaidAs(low, a.lemma, Lexicon::TagForm(a), tree.senses[s].node).phones == way.phones; };
      Parser::onlyGuess = [&](const LexItem& li) { return SaidAsGuess(low, li).phones == way.phones; };
      const Reading r = ::ReadAside(toks);
      Parser::onlyAs = nullptr;
      if (as.full && r.full && r.terms == as.terms && r.score > most) { most = r.score; best = way; }
    }
    context = was;
    return best;
  }
  //Each word's sounds, as IPA: ðə dɔɡ ɹæn
  std::string SayIpa(const std::string& text) {
    std::string out;
    for (const Sound1& s : SoundsIn(text)) { const std::string i = voicing.Ipa(s.said.phones); out += Sep(out) + (s.said.phones.empty() ? "?" : i.substr(1, i.size() - 2)); }
    return out;
  }

  /******************** PLACING WORDS (Define.h) ***********************/
  /* A word only a source knows is placed in the tree by what its definition turns on: a small mammal ... goes under mammal, to throw ...
     under throwing; mammal is looked up the same way if it's not known, to DEPTH; past that, or where words go round (state: a
     condition, condition: a state), it's just a thing, or an action: broad and right rather than narrow and wrong. Which of its meanings: the first that fits how
     it was used (Define.h Use: part of speech, what the verb expects, objects). The entry's order decides nothing by itself, it's the order they're
     looked at in; which is meant is weighed (Weighed). None fits: none is taken, the word stays unknown, and it's asked about (AskWord).
     A form is its word's (wugs: wug; Lexicon.irregular), another way to write one is a synonym.
     Place dry only finds out: whether what's needed is here (waits: a word it turns on was sent for) and where it would go. While it
     waits, the sentence is understood with a guess; then it's heard again (Arrive), and placing is part of what that sentence did, so
     corrections undo it (CORRECTIONS). The node keeps where it's from (from: Wiktionary yeet 1); -take-back Wiktionary:yeet undoes it
     PROBLEM: only the part of speech it was heard as is learned; heard as another later, it's guessed (fly**)
     PROBLEM: a word the tree knows in a sense that doesn't fit isn't looked up (stage 3) */
  size_t formed = 0;                     //forms among the words on the way (Place)
  std::map<std::string, Use> uses;       //how a word was last used
  std::set<std::string> lackNow;         //words of what's being heard that are being looked up
  std::vector<std::string> puzzles;      //words nothing told it of, to ask about
  std::vector<std::pair<std::string, std::pair<std::string, std::string>>> toTell;  //word, source, definition: read once it's placed
  static uint32_t PartNode(const std::string& p) { return p == "noun" ? CORE(noun) : p == "verb" || p == "action" ? CORE(action) : p == "adjective" ? CORE(adjective) : p == "adverb" ? CORE(adverb) : p == "interjection" ? CORE(interjection) : 0; }
  static const std::string& PartName(uint32_t n) { static const std::string no, a = "noun", b = "action", c = "adjective", d = "adverb", e = "interjection"; return n == CORE(noun) ? a : n == CORE(action) ? b : n == CORE(adjective) ? c : n == CORE(adverb) ? d : n == CORE(interjection) ? e : no; }
  //Does meaning m share something with what's being talked about? A concept of its words is one of those, or right above or below it
  bool Shares(const Source1& s, const Meant& m, const Use& u) {
    const std::vector<uint32_t>& with = u.with;
    std::vector<std::string> ws = m.links;
    for (const std::string& l : m.labels) { if (s.LabelOf(l).empty()) { ws.push_back(l); } }
    const auto near1 = [&](uint32_t n, uint32_t c) { return n == c || tree.nodes[c].parent == n || tree.nodes[n].parent == c; };
    for (const std::string& w : ws) {
      if (u.words.contains(w)) { return true; }
      for (uint32_t x : tree.WordSenses(Lower(w), language)) {
        const uint32_t n = tree.senses[x].node, b = tree.BranchNode(n);
        if ((b != CORE(noun) && b != CORE(action)) || tree.nodes[n].parent == b || !Context::Topical(n)) { continue; }  //thing, doing: everything's near them
        if (std::ranges::any_of(with, [&](uint32_t c) { return near1(n, c); })) { return true; }
        for (const auto& [c, a] : context.act) { if (a > 0 && tree.nodes[c].live && near1(n, c)) { return true; } }
      }
    }
    return false;
  }
  /* Which meaning is meant, in steps, each counting for much more than what's after it:
       1 fit        what can't be: another part of speech, a verb that takes no object with one (not looked at at all); then a cold when it's
                    said with no a (blue with cold: uncountable), what the verb it's said with isn't done to, what its adjectives aren't said
                    of. FIT_W each, more than all the rest together can make up for
       2 sound      //when it's heard, not read: how it was said against how each origin's words are (Entry.sounds, Sounded.origin)
       3 clues      the other words of its sentence: said in the definition too, near its concepts, or what its subject's about (biology:
                    body). Never the word whose definition it's in: that finds what's most like that word, whatever was meant
       4 prior      how common it is, by where the entry has it, and whether what's been talked about is its subject or its sort; less if
                    slang, old
       5 synonyms   when that leaves the first two close (CLOSE): those of each that are known, if they'd go there; else what a synonym's own
                    entry says, asked for once, and only of a word someone said
     What scores less is still tried, when what's better leads nowhere.
     (COMMON_W): it has the law first of all acts, but knows a team is seldom oxen */
  static constexpr float WHERE_W = 2, FIT_W = 8, BARE_W = 2, SAID_W = 0.6f, HABIT_W = 1, KIN_W = 0.2f, CLUE_W = 1.0f, CLUE_OF = 0.6f, SPEAKS_W = 0.4f, MASS_W = 0.2f, PLACE_OF = 0.85f, WITH_W = 0.8f, ABOUT_ANY = 0.5f, CLUE_MOST = 4, FIELD_W = 1.6f, PLACE_W = 0.25f, PLACE_MOST = 1.75f, TOPIC_W = 0.4f, TOPIC_LEAST = 0.4f, COMMON_W = 0.5f, AGAIN_W = 0.3f, SLANG_W = 1.5f, OLD_W = 5, PART_W = 0.3f, CLOSE = 0.5f, SYN_W = 0.6f, CLEAR = 0.7f;
  /* Why a word was taken as it was: each meaning weighed, as tried: its place in the entry, what spoke for or against it, where it led.
     Kept for words placed since it started (WEIGHED_MAX) */
  static constexpr size_t WEIGHED_MAX = 4000;
  std::map<std::string, std::vector<std::string>> weighed;
  std::vector<std::string> WhyMeant(const std::string& word) const { const auto it = weighed.find(Lower(word)); return it == weighed.end() ? std::vector<std::string>{} : it->second; }
  //Is what m means things, and not a stuff? Then so is what sort of thing it is
  bool Single(const Meant& m) {
    if (PartNode(m.part) != CORE(noun)) { return false; }
    for (Source1* s : WordSources()) { for (const std::string& l : m.labels) { if (s->LabelOf(l) == "mass") { return false; } } }
    return true;
  }
  //Does m speak of what's done with it? A vessel for drinking from: what's drunk goes with it (World.h WHAT GOES WITH IT)
  bool Speaks(const Meant& m, const Use& u) {
    if (PartNode(m.part) != CORE(noun) || u.wants.empty()) { return false; }
    const std::vector<std::string> ts = Telling(m, u.itself);
    if (std::ranges::any_of(ts, [&](const std::string& w) { return std::ranges::any_of(tree.SensesOf(w), [&](uint32_t s) { return std::ranges::any_of(u.wants, [&](const std::vector<uint32_t>& x) { return IsIn(tree.senses[s].node, x); }); }); })) { return true; }  //a container for food, where food's eaten
    return std::ranges::any_of(u.with, [&](uint32_t c) {
      return IsAction(c) && c != CORE(being) && c != CORE(having) && std::ranges::any_of(ts, [&](const std::string& w) { return std::ranges::any_of(tree.SensesOf(w), [&](uint32_t s) { return tree.senses[s].node == c; }); });
    });
  }
  //Does m's definition turn on a word that what's usual there is a sort of, by its own page: a vehicle, where cars are bought?
  bool Broader(const Meant& m, const Use& u) {
    const std::string w = HeadOf(m);
    if (w.empty() || !Matters(w) || lex.InRole("definition-thing", w)) { return false; }
    return std::ranges::all_of(u.wants, [&](const std::vector<uint32_t>& x) { return std::ranges::any_of(x, [&](uint32_t n) {
      if (n == CORE(thing) || !tree.WordFor(n, 0)) { return false; }
      const Entry* e = Have(WordTo(n));
      int k = 0;
      for (size_t i = 0; e && e->there && i < e->means.size() && k < 2; i++) {
        const Meant& o = e->means[i];
        if (o.lang != "en" || PartNode(o.part) != CORE(noun) || !o.forms.empty()) { continue; }
        k++;
        if (o.text != m.text && HeadOf(o) == w) { return true; }
      }
      return false;
    }); });
  }
  //...where nothing says for sure what's there
  bool UsuallySoThere(const Meant& m, const Use& u) { return !u.firm && !u.wants.empty() && Broader(m, u); }
  //Is m made of people, said to do what people do together? A company bought a house; none sleeps
  bool Peopled(const Meant& m, const Use& u) {
    if (PartNode(m.part) != CORE(noun) || std::ranges::none_of(u.wants, [](const std::vector<uint32_t>& w) { return std::ranges::any_of(w, [](uint32_t n) { return tree.Is(CORE(person), n); }); })) { return false; }
    if (std::ranges::any_of(u.with, [&](uint32_t c) { return IsAction(c) && Bodily(c); })) { return false; }
    std::string s = m.text + " |";
    for (const std::string& w : m.links) { s += " " + w; }
    return OfPeople({s});
  }
  static constexpr float FIRST_W = 0.4f, SORT_W = 0.25f, OLD_LEAST = 0.5f, UNSAID_W = 0.75f, GENERAL_W = 0.6f, OTHER_W = 0.8f;  //a meaning of a subject no one's talking of, though the first there is; an old one still quoted, as a share of OLD_W; one with no label, last quoted long ago
  static constexpr int SAID_BY = 1950, READ_BY = 1700;  //what's quoted from old books people still read (bed, 1762) may well be said yet
  bool situated = false;   //...or its subject, its kind or what it's about talked of: the situation it's for
  bool elsewhere = false;  //was the last one weighed of a subject that isn't talked of?
  /* One meaning being weighed: its score, and why. What each step finds out, those after it use */
  struct Weighing {
    const Source1& s;
    const Meant& m;
    const Use& u;
    int place = 0;  //in its entry
    std::string* why = nullptr;
    uint32_t b = 0, kind = 0;  //its part of speech, and the kind of thing it is
    uint32_t over = 0;  //what the meaning it's a sort of is
    bool worked = false;  //is that kind worked out (Place), not read off the definition?
    float score = 0;
    bool misfit = false;  //unusual, or impossible, where the word was said
    bool speaks = false, peopled = false, broader = false, made = false;  //reasons it may be there though its kind isn't
    std::vector<std::string> subjects;  //what it's about: baseball
    float about = 0;  //...and how much the words round it are too
    void Add(float w, const std::string& what) { score += w; if (why && w) { *why += Sep(*why, ", ") + what; } }
    bool Is(const char* what) const { return s.Labelled(m, what); }
    bool Excused() const { return speaks || peopled || broader || made; }
  };
  float Weighed(const Source1& s, const Meant& m, const Use& u, int place, bool& misfit, std::string* why = nullptr, uint32_t is1 = 0, uint32_t over = 0) {  //is1: the kind of thing it is, when that's been worked out (Place)
    Weighing w{s, m, u, place, why};
    w.b = PartNode(m.part);
    w.kind = is1 ? is1 : w.b == CORE(noun) ? KindSaid(m, w.b) : 0;
    w.worked = is1;
    w.over = over;
    w.subjects = SubjectsOf(s, m);
    LimitByFit(w);
    //LimitBySound(w);  //when it's heard, not read
    LimitByClues(w);
    LimitByPrior(w);
    //synonyms: only when the first two are close (LimitBySynonyms)
    misfit |= w.misfit;
    return w.score;
  }
  //1 fit: can it be there at all?
  void LimitByFit(Weighing& w) {
    LimitByCount(w);
    if (LimitByToldKind(w)) { LimitByQualities(w); return; }
    LimitByDoing(w);
    LimitByQualities(w);
  }
  //A cold when it's said with no a (blue with cold), any craft: a vehicle, not a skill
  void LimitByCount(Weighing& w) {
    if (w.b != CORE(noun)) { return; }
    const bool mass = w.Is("mass"), count = w.Is("count");
    if ((w.u.count == 0 || w.u.count == 1) && mass != count && mass == (w.u.count == 1)) { w.Add(w.u.count ? -FIT_W : -BARE_W, w.u.count ? "can't be counted" : "always counted"); }
    if (w.u.single && mass && !count) { w.Add(-MASS_W, "a stuff, not a thing"); }
  }
  //What someone said it is comes before what's usually done to it: a wug is a bird. who eats wugs? False: no one said
  bool LimitByToldKind(Weighing& w) {
    const std::vector<uint32_t>& is = w.u.is;
    if (w.b != CORE(noun) || !w.kind || is.empty()) { return false; }
    const auto near = [&](uint32_t k) { return tree.Is(w.kind, k) || (tree.Is(k, w.kind) && !tree.IsBase(w.kind)); };
    if (std::ranges::any_of(is, near)) { return true; }
    w.misfit = true;
    w.Add(-FIT_W, "said to be " + tree.Name(is[0]));
    return true;
  }
  //What the verb it's said with is done to, or by
  void LimitByDoing(Weighing& w) {
    const Use& u = w.u;
    w.speaks = Speaks(w.m, u);
    if (!w.m.from.empty() && w.b == CORE(noun) && !u.sen.empty() && SaidThere(OtherOf(w.m.from, u.itself), u.sen)) { w.speaks = true; w.Add(TERM_W, "said so: " + w.m.from); }
    w.peopled = !w.speaks && Peopled(w.m, u);
    w.broader = w.b == CORE(noun) && !w.speaks && !w.peopled && UsuallySoThere(w.m, u);
    if (w.speaks) { w.Add(SPEAKS_W, "speaks of what's done"); }
    if (u.where && w.b == CORE(noun) && DoneThere(w.m, u)) { w.Add(DONE_W, "what's done there"); }
    if (w.broader) { w.Add(SPEAKS_W, "what's usual there is one"); }  //cars are bought, and a car is a vehicle
    if (w.b == CORE(noun) && u.of.empty() && !u.sen.empty() && !language) {
      float x = 0;
      std::string by;
      for (const auto& [v, at] : u.by) { x = std::max(x, TakenBy(w.m, w.kind, v, at, u, by)); }
      w.Add(TAKEN_W * x, by);
      float made = 0;
      for (const auto& [v, at] : u.by) { if (at) { made = std::max(made, MadeBy(w.m, v, u.itself)); } }
      w.Add(MADE_W * made, "what's had by doing it");
      w.made = made > 0;
    }
    if (!w.kind) { if (w.b == CORE(noun) && u.of.empty() && !u.sen.empty() && !w.Excused() && std::ranges::any_of(u.by, [](const auto& p) { return Mostly(p.first, p.second); })) { w.Add(-UNTOLD_W, "can't tell whether it can"); } return; }
    if (w.b == CORE(noun) && u.of.empty() && !u.sen.empty() && !u.by.empty() && World::ClassOfKinds(w.kind) && std::ranges::none_of(u.by, [](const auto& p) { return p.first == CORE(being); })) { w.Add(-HABIT_W, "no one thing"); }  //the wolf chased a sheep: no species
    if (w.b == CORE(noun) && u.of.empty() && !u.sen.empty() && std::ranges::any_of(u.by, [&](const auto& p) { const uint32_t y = Mostly(p.first, p.second); return y && tree.Is(w.kind, y); })) { w.Add(CAN_W, "one that can"); }
    if (u.where && w.b == CORE(noun) && tree.Is(w.kind, CORE(animal))) { w.Add(-WHERE_W, "no place to be"); }  //at the party: not a person
    if (!w.Excused() && !FitsUse1(w.kind, w.b, u, "") && (u.firm || u.told || !MetThere(w.kind, u))) {
      const bool sister = SisterFits(w), sure = u.firm || u.told;
      w.misfit = !sister;
      w.Add(sister ? -KIN_W : sure ? -FIT_W : -HABIT_W, sister ? "another of its meanings can" : sure ? "it can't be here" : "unusual here");
    }
    if (u.of.empty() && !u.sen.empty() && w.b == CORE(noun)) {
      float x = 0;
      for (const auto& [v, at] : u.by) { x += Usual(w.kind, v, at, u.itself); }
      w.Add(EXPECT_W * std::clamp(x, 0.0f, 3.0f), "usual there");  //never having heard of it there says nothing: a crow helped Gerda
    }
    if (!w.speaks && !w.peopled && !w.misfit) { for (const auto& [v, at] : u.by) { if (const uint32_t who = Would(v, at); who && tree.Outside(w.kind, who)) { w.Add(-HABIT_W, "hardly " + tree.Name(v)); break; } } }  //an idea wouldn't land (WHO WOULD DO IT)
  }
  //A pig is pork too: a thing and what's had of it, which speaks of its kind (the meat of an animal)
  static bool SisterFits(const Weighing& w) {
    const auto it = w.u.sisters.find(w.m.origin);
    if (it == w.u.sisters.end()) { return false; }
    for (uint32_t k = w.kind; k && k != CORE(thing) && k != CORE(noun); k = tree.nodes[k].parent) { if (it->second.contains(Lower(tree.Name(k)))) { return true; } }
    return false;
  }
  //What its adjectives are said of, in any of their own meanings: which warm it is waits for what's warm
  void LimitByQualities(Weighing& w) {
    if (!w.kind) { return; }
    const bool sure = !w.worked && Gist::Of(Gist::Ways(w.m.text)[0], w.b).node;  //one worked out through other words' definitions may be in the wrong place
    for (uint32_t q : w.u.said) { if (std::ranges::all_of(Means(q), [&](uint32_t x) { return Never(x, w.kind); })) { w.Add(sure ? -FIT_W : -HABIT_W, (sure ? "never " : "hardly ") + tree.Name(q)); break; } }
    for (uint32_t q : w.u.said) { if (std::ranges::any_of(Means(q), [&](uint32_t x) { return tree.Applies(x, w.kind) == 1; })) { w.Add(SAID_W, "can be " + tree.Name(q)); break; } }
  }
  //3 clues: the other words of its sentence
  //Is the word said more than once in its sentence? The bat with the bat: the rest of the sentence is about both, and tells neither
  static bool Twice(const Use& u) {
    return std::ranges::count_if(u.sen, [&](const std::string& w) { return Lower(w) == u.itself || std::ranges::any_of(lex.Analyze(Lower(w)), [&](const Analysis& a) { return a.lemma == u.itself; }); }) > 1;
  }
  //...and whose it is, or what it's of: the soldiers' base, the tire of the car. Not for a meaning of some subject no one's talking of: the
  //village's sheep are no Christians
  void LimitByWhose(Weighing& w) {
    const Use& u = w.u;
    if (u.whose.empty() || w.b != CORE(noun) || !u.of.empty() || u.sen.empty() || language || Twice(u)) { return; }
    if (!w.subjects.empty() && w.about <= 0 && std::ranges::none_of(w.subjects, [&](const std::string& l) { return SubjectTalked(l); })) { return; }
    std::set<std::string> of;
    for (const std::string& o : u.whose) { of.merge(company.Bases(o)); }
    std::string its;
    const float y = WHOSE_W * company.Bear(Says(w.m), of, w.why ? &its : nullptr);
    w.Add(y, "of " + its);
    clue += y;
  }
  //...and what it has of its own: the horse broke its leg, and animals have legs (World.h BODY); a frame with legs is only said to
  static constexpr float BODY_W = 1, NOT_ITS = 1.5f;
  void LimitByBody(Weighing& w) {
    const auto it = knownAs.find(w.place);
    if (it != knownAs.end() && !w.u.whose.empty() && World::PartOf(CORE(animal), World::WordTerm(it->second)).is == 1) {  //an ear of corn: corn has no such ears
      const bool none = std::ranges::all_of(w.u.whose, [&](const std::string& o) {
        const auto ss = tree.WordSenses(o, language);
        return !ss.empty() && std::ranges::all_of(ss, [&](uint32_t s) { const uint32_t n = tree.senses[s].node; return !IsNoun(n) || (tree.nodes[n].parent != CORE(thing) && World::NotIts(n, World::WordTerm(it->second))); });
      });
      if (none) { w.Add(-NOT_ITS, "it has no " + tree.Name(it->second)); }
    }
    //(was: more for an animal that has it. But one whose kind isn't worked out yet lost by that: how many legs does a wolf have, a man?)
    if (w.b != CORE(noun) || (!w.kind && !w.over)) { return; }
    for (uint32_t p : w.u.has) { if (World::NotIts(w.kind, World::WordTerm(p)) || (!tree.Is(w.kind, CORE(animal)) && World::NotIts(w.over, World::WordTerm(p)))) { w.Add(-BODY_W, "has no " + tree.Name(p)); return; } }
  }
  void LimitByClues(Weighing& w) {
    const Meant& m = w.m;
    const Use& u = w.u;
    if (u.again && SaidOf1(m, u.words)) { w.Add(AGAIN_W, "said of the same"); }
    if (w.b == CORE(noun) && u.of.empty() && !u.sen.empty() && !language && !Twice(u)) {  //WORDS THAT KEEP COMPANY (things only: a doing's meanings are told by what it's done to. A mirror reflects light: not "to mirror")
      std::string by;
      const std::set<std::string> gone = Supposed(m, u);  //the carriage of a carriage's pole, where there's none
      const float x = COMPANY_W * Keeps(m, u, w.why ? &by : nullptr, &gone);
      w.Add(x, by);
      if (!gone.empty()) { w.Add(-SUPPOSED_W * std::min(1.0f, gone.size() / 2.0f), "there's no " + *gone.begin()); }
      clue = x;
    } else { w.Add(std::min(CLUE_MOST, (u.of.empty() ? CLUE_W : CLUE_OF) * Bears(Telling(m, u.itself), u, false)), "words said with it"); }
    if (!u.of.empty() && IsIn(u.of, m.links)) { w.Add(SPEAKS_W, "speaks of what it's said of"); }  //a glass is a vessel, and a vessel is a container such as a glass
    if (std::ranges::any_of(m.with, [&](const std::string& x) { return x != u.itself && u.to.contains(x); })) { w.Add(WITH_W, "usually said with it"); }  //batting an eye
    for (const std::string& l : w.subjects) { w.about = std::max(w.about, About(l, u)); }
    if (w.about > 0) { w.Add((u.of.empty() && !u.sen.empty() ? FIELD_SAID : FIELD_W) * w.about, "its subject"); }
    LimitByWhose(w);
    LimitByBody(w);
  }
  //4 prior: how common it is, and what's been talked about
  void LimitByPrior(Weighing& w) {
    const bool there = !w.m.from.empty() && w.speaks;  //had from a phrase said here: it has no place of its own on the page
    if (!there) { w.score -= std::min(w.u.of.empty() ? PLACE_MOST : PLACE_OF, (OFTEN_W > 0 && w.u.of.empty() && !w.u.sen.empty() ? PLACE_SAID : PLACE_W) * w.place); }
    if (!there && OFTEN_W > 0 && w.b == CORE(noun) && w.u.of.empty() && !w.u.sen.empty() && !language) { w.Add(OFTEN_W * std::log((Common(w.u.itself, w.m) + 0.1f) / 1.1f), "seldom said"); }
    LimitByTopic(w);
    if (w.s.Slang(w.m)) { w.Add(w.s.Everyday(w.m) ? -SLANG_W * EVERYDAY : -SLANG_W, "slang"); }
    if (!w.m.of.empty()) { w.Add(w.m.links.empty() ? -OTHER_W : -SPELLED_W, "another word's"); }  //one that says what it means all the same (tire: tyre, the rubber on a wheel) is only spelled so  //a beaver, once how some wrote bevor: mostly the animal
    if (w.b == CORE(noun) && w.m.deep < 2 && w.subjects.empty() && Gist::General(Gist::Words(w.m.text, false))) { w.Add(GENERAL_W, "the general one"); }  //the broad one is seldom wrong
    LimitByAge(w);
    if (!w.m.whole) { w.Add(-PART_W, "not all understood"); }
  }
  //Is subject l, or a sort of it, talked about? Biology talked of isn't mathematics talked of
  bool SubjectTalked(const std::string& l) const {
    return std::ranges::any_of(tree.WordSenses(Lower(l), language), [&](uint32_t x) {
      const uint32_t n = tree.senses[x].node;
      return IsNoun(n) && tree.nodes[n].parent != CORE(noun) && Context::Topical(n) && std::ranges::any_of(context.act, [&](const auto& c) { return c.second >= TOPIC_LEAST && tree.nodes[c.first].live && tree.Is(c.first, n); });
    });
  }
  void LimitByTopic(Weighing& w) {
    const bool topic = std::ranges::any_of(w.subjects, [&](const std::string& l) { return SubjectTalked(l); });
    if (topic) { w.Add(TOPIC_W, "its subject is talked about"); }
    const float told = Bears(Telling(w.m, w.u.itself), w.u, true);
    const bool alike = w.kind && Context::Topical(w.kind) && tree.nodes[w.kind].parent != w.b && Talked(w.kind);
    elsewhere = !w.subjects.empty() && !topic && w.about <= 0 && told < 0.3f && !alike;  //philosophy's idea, where no one's talking philosophy
    if (elsewhere && std::ranges::any_of(w.subjects, [&](const std::string& l) { return Studied(l, w.m); })) { elsewhere = false; }  //zoology's fly is anyone's
    const bool here = w.u.of.empty() && !w.u.sen.empty() && !language;  //its sentence's words tell better (WORDS THAT KEEP COMPANY): palm, a part of the hand, is anatomy's
    if (elsewhere && (!here || w.place)) { w.Add(here ? -ELSE_SAID : w.place ? -TOPIC_W * 2 : -FIRST_W, "of another subject"); }
    if (told >= TOPIC_LEAST) { w.Add(TOPIC_W * std::min(2.0f, told), "what it's about is talked about"); }  //a trace of it says nothing (a general: military, and the first there is)
    situated = topic || alike || told >= TOPIC_LEAST || (!w.m.from.empty() && w.speaks);
    if (alike) { w.Add(TOPIC_W, "its kind is talked about"); }  //an animal, where animals are talked about
  }
  //Hardly said any more, by its label, or by when it was last quoted
  void LimitByAge(Weighing& w) {
    const int last = w.m.last;
    const float gone = std::clamp((SAID_BY - last) / 300.0f, 0.0f, 1.0f);  //last said in 1650 or before: 1
    if (w.Is("old")) { w.Add(-OLD_W * (last ? OLD_LEAST + (1 - OLD_LEAST) * gone : 1), "old"); }
    else if (last && last < READ_BY) { w.Add(-UNSAID_W * std::min(1.0f, (READ_BY - last) / 150.0f), "not quoted since " + std::to_string(last)); }
  }
  //Are things of kind k what's being talked about? More than one, and a good part of all there are (TALK_SHARE): a dog and an animal; one piece
  //of something isn't talk of pieces, nor is every story, having places in it, about places
  static constexpr float TALK_SHARE = 0.3f;
  static bool Talked(uint32_t k) {
    int all = 0, of = 0;
    for (const auto& [c, a] : context.act) { if (a > 0 && tree.nodes[c].live && IsNoun(c)) { all++; of += tree.Is(c, k); } }
    return of > 1 && of >= TALK_SHARE * all;
  }
  //All that q's word may say of something: warm: of a temperature, of someone's manner
  static std::vector<uint32_t> Means(uint32_t q) {
    std::vector<uint32_t> out{q};
    for (uint32_t s : tree.NodeSenses(q)) { for (uint32_t x : tree.WordSenses(Lower(tree.Spell(s)), language)) { const uint32_t n = tree.senses[x].node; if (IsAdjective(n) && !IsIn(n, out)) { out.push_back(n); } } }
    return out;
  }
  //Is quality q never said of kind k: it's of another, or what it needs is never done by one (hungry: a house doesn't eat)?
  static bool Never(uint32_t q, uint32_t k) {
    if (tree.Applies(q, k) == 0) { return true; }
    const Prop* p = tree.PropOf(q, "seeks");
    std::string err;
    const uint32_t v = p && !p->words.empty() ? tree.Find(p->words[0], err) : 0;
    return v && tree.IsVerbConcept(v) && tree.Applies(v, k, 0) == 0;
  }
  //5 synonyms: does one of m's go where the word was said? What one's known to be, else what its entry says; none known: one is sent for (waits)
  std::set<std::string> alikeAsked;  //asked for: once each
  float AlikeFits(const Source1& src, const Meant& m, const Use& u, bool& waits) {
    const uint32_t b = PartNode(m.part);
    float best = 0;
    bool some = false;
    for (const std::string& w : m.alike) {
      std::string base;
      for (uint32_t n : Gist::Nodes(w, b, base)) {
        some = true;
        float f = IsIn(n, u.with) || (context.act.contains(n) && context.act[n] > 0) ? 1.0f : 0.0f;
        if (!u.wants.empty() && FitsUse(n, b, u, "")) { f = std::max(f, 0.7f); }
        best = std::max(best, f);
      }
      if (some) { continue; }
      if (const Entry* e = Have(w); e && e->there) {
        for (const Meant& o : e->means) { if (o.lang == m.lang && o.part == m.part && o.forms.empty() && !o.text.empty()) { some = true; best = std::max(best, std::min(1.0f, Bears(Telling(o), u, false))); break; } }
      }
    }
    if (!some && !noAsking && !m.alike.empty() && u.of.empty() && !defining && !alikeAsked.contains(m.alike[0]) && Want(m.alike[0])) { alikeAsked.insert(m.alike[0]); waits = true; }
    return best;
  }
  //The words m says it by: those with entries of their own, and the rest that matter
  //...but not itself, nor what kind of thing it is (a hen, a woman: the woman there is someone else)
  std::vector<std::string> Telling(const Meant& m, const std::string& itself = "") {
    std::set<std::string> out;
    for (const std::string& l : m.links) { out.insert(Lower(l)); }
    for (const std::string& w : Turns(m.text)) { if (std::ranges::none_of(lex.Analyze(w), [&](const Analysis& a) { return a.lemma != w && out.contains(a.lemma); })) { out.insert(w); } }
    out.erase(itself);
    std::erase_if(out, [&](const std::string& w) { return std::ranges::any_of(lex.Analyze(w), [&](const Analysis& a) { return a.lemma == itself; }); });  //lying doesn't tell what a lie is
    if (const std::vector<std::string> ways = Gist::Ways(m.text); !ways.empty()) { const Gist g = Gist::Of(ways[0], PartNode(m.part)); out.erase(Lower(g.word)); out.erase(Lower(g.lacks)); }
    return {out.begin(), out.end()};
  }
  //What sort of thing meaning m is of, by what it's said to be a sort of: the nearest one known. 0: none is
  static uint32_t KindOver(const Meant& m) {  //never a cut or a slice (of beef): what it's of is
    std::string b;
    for (const std::string& w : m.over) { if (Gist::Passes(w)) { continue; } for (uint32_t n : Gist::Nodes(w, CORE(noun), b)) { if (n != CORE(thing) && !tree.IsAnc(CORE(aspect), n)) { return n; } } }
    return 0;
  }
  uint32_t KindSaid(const Meant& m, uint32_t b) { const uint32_t n = KindSaid(m.text, b); return n || b != CORE(noun) ? n : KindOver(m); }
  //What kind of thing a definition says, by what's known or kept: nothing is asked for to find out. 0: can't tell
  uint32_t KindSaid(const std::string& text, uint32_t b, int deep = 0) {
    const std::vector<std::string> ways = Gist::Ways(text);
    if (ways.empty() || deep > 3) { return 0; }
    const Gist g = Gist::Of(ways[0], b);
    if (g.node && b == CORE(noun)) { const std::set<std::string> ws = Turns(ways[0]); std::vector<std::string> v; for (const std::string& w : ws) { if (w != g.word) { v.push_back(w); } } if (Doubted(g.node, Named(v))) { return 0; } }  //articles of fabric: not words like the
    if (g.node) { return g.node == CORE(thing) || g.node == b ? 0 : g.node; }
    const Entry* e = g.lacks.empty() ? nullptr : Have(g.lacks);
    if (e && e->there) { for (const Meant& m : e->means) { if (m.lang == Language() && PartNode(m.part) == b && m.forms.empty() && m.whole && !m.text.empty()) { const uint32_t n = KindSaid(m.text, b, deep + 1); return n || b != CORE(noun) ? n : KindOver(m); } } }
    return 0;
  }
  //Is subject l about what the word was said with? A field covers it (biology: body; World.h KNOWLEDGE PROFILES), or a word there is said in it
  //or in one it's a sort of (baseball, a sport: coach), by what's kept of that word
  float About(const std::string& l, const Use& u) {  //1: it is; less: a word there has a meaning that is (coach: to coach is a sport's), the less the commoner it is
    for (uint32_t s : tree.SensesOf(l)) {
      const auto& own = std::as_const(tree).nodes[tree.senses[s].node].props;  //its own, not what the field over it covers
      const Prop* p = own.contains("covers") ? tree.PropOf(tree.senses[s].node, "covers") : nullptr;
      if (!p || tree.Flag(tree.senses[s].node, "special")) { continue; }  //laws and numbers don't make it mathematics
      for (const std::string& k : p->words) { for (uint32_t s1 : tree.SensesOf(k)) { if (!tree.Is(u.kind, tree.senses[s1].node) && std::ranges::any_of(u.with, [&](uint32_t c) { return tree.Is(c, tree.senses[s1].node) && !tree.Is(c, CORE(person)); })) { return 1; } } }  //...unless the word's usual meaning is one too: a reindeer is an animal, whichever
    }
    std::set<std::string> over{l};
    if (const Entry* e = Have(l)) { for (const Meant& m : e->means) { if (m.lang == "en" && PartNode(m.part) == CORE(noun) && m.forms.empty()) { over.insert(m.over.begin(), m.over.end()); break; } } for (const std::string& t : e->topics) { over.insert(Lower(t)); } }  //baseball: a sport, sports
    std::set<std::string> said(u.words.begin(), u.words.end());
    for (uint32_t c : u.with) { said.insert(tree.Name(c)); }
    float best = 0;
    for (const std::string& w : said) {
      const Entry* e = Matters(w) ? Have(w) : nullptr;
      std::set<uint32_t> had;  //what it mostly means, as each part of speech
      for (size_t i = 0; e && i < e->means.size(); i++) {
        const Meant& m = e->means[i];
        if (m.lang != Language() || !m.forms.empty()) { continue; }
        const bool first = had.empty();
        if (had.insert(PartNode(m.part)).second && std::ranges::any_of(m.labels, [&](const std::string& x) { return over.contains(x); })) { best = std::max(best, first ? 1 : ABOUT_ANY); }
      }
    }
    return best;
  }
  /* A label may be a trade's own use of a word (philosophy's idea, baseball's strike), or only the field that studies such things, or what they
     all are: a fly is an insect to everyone, not only in zoology; a shirt is clothing. By what the dictionary says a field studies (its prop studies) */
  bool Studied(const std::string& l, const Meant& m) {
    const std::vector<std::string> said = Gist::Ways(m.text);
    const uint32_t b = PartNode(m.part), kind = said.empty() || !b ? 0 : Gist::Of(said[0], b).node;  //what it says itself, not what's worked out from other words' pages: an archetype isn't a person
    if (kind && (tree.Is(kind, CORE(person)) || tree.Is(kind, CORE(animal)) || tree.Is(kind, CORE(living)) || tree.Is(kind, CORE(physical_thing)))) { return true; }  //a robber, a troll: trades give their own meaning to words for what can't be touched
    std::vector<std::string> ws = m.links;
    if (const std::vector<std::string> ways = Gist::Ways(m.text); !ways.empty()) { for (const std::string& w : Turns(ways[0])) { ws.push_back(w); } }
    for (uint32_t s : tree.SensesOf(Lower(l))) {
      const uint32_t f = tree.senses[s].node;
      if (!IsNoun(f)) { continue; }
      if (kind && f != CORE(thing) && tree.Is(kind, f)) { return true; }
      const Prop* p = tree.PropOf(f, "studies");
      if (!p) { continue; }
      for (const std::string& k : p->words) {
        if (IsIn(k, ws)) { return true; }
        for (uint32_t x : tree.SensesOf(k)) { if (kind && tree.Is(kind, tree.senses[x].node)) { return true; } }
      }
    }
    return false;
  }
  /* WORDS THAT KEEP COMPANY (Companions.h): learned from what its starter pages say, a meaning a line, so the palm that a coin was held in is a
     hand's: hold and hand share lines, hold and tree hardly any. A label counts as half a word (a sport's batter: hit).
       PROBLEM: what it's looked up since isn't counted, nor what's been said to it */
  static inline float COMPANY_W = 2.4f, LABEL_W = 0.5f, FIELD_SAID = 0.6f, ELSE_SAID = 0.3f, EVERYDAY = 0.1f, CLEAR_SAID = 0, EXPECT_W = 0.3f, TALKED_W = 0.4f, NEW_W = 1, SAYS_NEW = 0.2f, SHADE = 3, AS_READ = 0.5f;
  Companions company;
  bool Kept1() {
    if (company.lines) { return true; }
    for (Source1* s : WordSources()) { FromStarter(*s, ""); }
    for (Source1* s : SourcesOf("topics")) { FromStarter(*s, ""); }
    company.base = [this](const std::string& w) -> std::string {
      const auto empty = [](const std::string& x) { return lex.InRole("definition-light", x) || lex.InRole("infinitive", x) || Gist::In(x, CORE(being)) || std::ranges::any_of(std::array{CORE(determiner), CORE(preposition), CORE(conjunction), CORE(pronoun)}, [&](uint32_t b) { return Gist::In(x, b); }); };
      if (empty(w)) { return ""; }
      //What a word mostly is, by its page: upon, there, once say nothing of what's meant
      const auto small = [&](const std::string& x) {
        for (const auto& [s, all] : started) {
          const auto it = all.find(x);
          for (size_t at = 0; it != all.end() && at < it->second.size();) {
            const size_t end = std::min(it->second.find('\n', at), it->second.size());
            const std::string l = it->second.substr(at, std::min(end - at, (size_t)40));
            at = end + 1;
            const size_t sp = l.find(" en ");
            if (sp == std::string::npos || l.starts_with("sound")) { continue; }
            const uint32_t b = PartNode(l.substr(0, sp));
            return b && b != CORE(noun) && b != CORE(action) && b != CORE(adjective);
          }
        }
        return false;
      };
      if (small(w)) { return ""; }
      const auto page = [&](const std::string& x) { return std::ranges::any_of(started, [&](const auto& s) { return s.second.contains(x); }); };
      for (const Analysis& a : lex.irregular.contains(w) ? lex.irregular[w] : std::vector<Analysis>{}) { if (a.lemma != w) { return empty(a.lemma) ? "" : a.lemma; } }
      if (page(w)) { return w; }
      for (const auto& [stem, f] : lex.Unending(w)) { if (stem.size() > 1 && page(stem)) { return empty(stem) ? "" : stem; } }
      return std::ranges::any_of(lex.roles, [&](const auto& r) { return IsIn(w, r.second); }) ? "" : w;  //a grammar word it has no page of: upon
    };
    for (const auto& [s, all] : started) {
      for (const auto& [w, page] : all) {
        size_t at = 0;
        while (at < page.size()) {
          size_t end = page.find('\n', at);
          if (end == std::string::npos) { end = page.size(); }
          std::string l = page.substr(at, end - at);
          at = end + 1;
          if (l.starts_with("sound")) { continue; }
          std::string t;
          for (const std::string& f : Split1(l)) { if (!f.starts_with("labels:") && !f.starts_with("last:") && !f.starts_with("opposite:")) { t += f.substr(f.find(": ") == std::string::npos ? 0 : f.find(": ") + 2) + " "; } }
          std::set<std::string> ws = company.Bases(t);
          if (const std::string& b = company.Base(w); !b.empty()) { ws.insert(b); }
          if (ws.size() > 1) { company.Add(ws); }
        }
      }
    }
    return company.lines > 0;
  }
  static std::vector<std::string> Split1(const std::string& l) {  //a | b: c
    std::vector<std::string> out;
    for (size_t at = 0, e; at <= l.size(); at = e + 3) { e = l.find(" | ", at); if (e == std::string::npos) { out.push_back(l.substr(at)); break; } out.push_back(l.substr(at, e - at)); }
    return out;
  }
  std::set<std::string> Says(const Meant& m) {
    std::string t = m.text.substr(0, m.text.find('"'));
    for (const auto* v : {&m.links, &m.alike, &m.over, &m.with}) { for (const std::string& w : *v) { t += " " + w; } }
    return company.Bases(t);
  }
  /* How usual a thing of kind k is where doing v has it (at 0 who does it, 1 what it's done to), against how usual one is there with any
     doing: ln of so many times oftener, less when little was heard. What's heard of the doing itself, else of its kin (WHO WOULD DO IT) */
  static constexpr float HEARD_HALF = 4;  //heard so often, it counts half
  //Who mostly does v, or has it done to them, when no one's said that only they can
  static uint32_t Mostly(uint32_t v, uint32_t at) { return tree.Named(v, at ? "onlyto" : "onlyby") ? 0 : tree.Named(v, at ? "mostto" : "mostby"); }
  //Has one of kind k been met everywhere the word was said? Then it isn't unusual there: what's eaten is mostly food, but a wolf eats sheep
  static bool MetThere(uint32_t k, const Use& u) {
    if (!k || u.by.empty() || u.sen.empty()) { return false; }
    return std::ranges::all_of(u.by, [&](const auto& p) {
      std::map<uint32_t, float> got;
      tree.HeardAt(p.first, p.second, got);
      float n = 0;
      for (const auto& [x, c] : got) { if (IsNoun(x) && x != CORE(thing) && tree.Name(x) != u.itself && tree.Is(k, x)) { n += c; } }
      return n >= MET_LEAST;
    });
  }
  static constexpr float MET_LEAST = 2;
  /* How well meaning m of a thing (of kind k) fits what doing v's page says is done to it (at 1) or does it (at 0): the copper arrested the
     thief, and arrest is seen of the police, an officer. Any of the doing's meanings may be the one, those further down a little less; what
     tells little (a thing, a person) counts less than what tells much. Never against: a page shows only a few (WHAT A VERB TAKES) */
  float TakenBy(const Meant& m, uint32_t k, uint32_t v, uint32_t at, const Use& u, std::string& by) {
    if (const uint32_t any = tree.Named(v, at ? "anyto" : "anyby"); any && tree.IsBase(any)) { return 0; }  //anything's seen
    const uint32_t s = tree.WordFor(v, 0);
    const Entry* e = s && tree.IsVerbConcept(v) && !Light(v) ? Have(Lower(tree.Spell(s))) : nullptr;
    if (!e || !e->there) { return 0; }
    const std::vector<std::string> ts = Telling(m, u.itself);
    std::set<std::string> head;
    if (const std::vector<std::string> ways = Gist::Ways(m.text); !ways.empty()) { const Gist g = Gist::Of(ways[0], CORE(noun)); head.insert(g.word); }
    float best = 0;
    int i = 0;
    for (const Meant& d : e->means) {
      if (d.lang != "en" || PartNode(d.part) != CORE(action) || !d.forms.empty()) { continue; }
      const float often = 1 / (1 + TAKEN_FAR * i++);
      const auto look = [&](const std::vector<std::string>& ws, float sure) {
        for (const std::string& w : ws) {
          if (w == u.itself || u.names.contains(w)) { continue; }
          float x = head.contains(w) ? 1 : IsIn(w, ts) ? TAKEN_TOLD : 0;
          for (uint32_t n : k && x < 1 ? KindsOf(w) : std::vector<uint32_t>{}) {
            if (n == CORE(thing) || n == CORE(physical_thing) || !tree.Is(k, n)) { continue; }
            x = std::max(x, n == CORE(person) || n == CORE(animal) ? TAKEN_BROAD : 1);
          }
          if (x * often * sure > best) { best = x * often * sure; by = tree.Name(v) + ": " + w; }
        }
      };
      look(at ? d.to : d.by, 1);
      look(at ? d.seento : d.seenby, TAKEN_SEEN);
      if (at) { for (const std::string& w : d.links) { if (std::ranges::any_of(lex.Analyze(Lower(w)), [&](const Analysis& a) { return a.lemma != u.itself && head.contains(a.lemma); }) && TAKEN_SAYS * often > best) { best = TAKEN_SAYS * often; by = tree.Name(v) + ": " + w; } } }  //to hear is to perceive sounds
    }
    return best;
  }
  //Is m said to be what's done where it's said (a formal dance, a place for dancing)? the princess danced at the ball
  bool DoneThere(const Meant& m, const Use& u) {
    for (const std::string& way : Gist::Ways(m.text)) {
      const Gist g = Gist::Of(way, CORE(noun));
      const auto does = [&](const std::string& w) { return std::ranges::any_of(tree.SensesOf(w), [&](uint32_t s) { const uint32_t n = tree.senses[s].node; return IsAction(n) && n != CORE(being) && n != CORE(having) && !Light(n) && IsIn(n, u.with); }); };
      if (does(g.word) || does(g.lacks)) { return true; }
      if (g.node && (tree.Is(g.node, CORE(place)) || tree.Is(g.node, CORE(event))) && std::ranges::any_of(Telling(m, u.itself), does)) { return true; }
    }
    return false;
  }
  static inline float TAKEN_W = 0.5f, TAKEN_FAR = 0.1f, TAKEN_SEEN = 0.8f, TAKEN_TOLD = 0.6f, TAKEN_SAYS = 0.5f, TAKEN_BROAD = 0.5f, DONE_W = 1.2f, UNTOLD_W = 0.4f, CAN_W = 0.2f;
  float Usual(uint32_t k, uint32_t v, uint32_t at, const std::string& itself = "") {  //itself: the word being weighed: that it's just been heard there says nothing of which it is
    if (!k || !v || !tree.IsVerbConcept(v) || Light(v)) { return 0; }
    for (uint32_t a = v; a && a != CORE(action); a = tree.nodes[a].parent) { if (const uint32_t any = tree.Named(a, at ? "anyto" : "anyby"); any && tree.IsBase(any)) { return 0; } }  //anything's seen: it tells nothing
    std::map<uint32_t, float> got;
    const auto sum = [&] { float t = 0; for (const auto& [x, n] : got) { t += IsNoun(x) && x != CORE(thing) ? n : 0; } return t; };
    tree.HeardAt(v, at, got);
    if (!itself.empty()) { std::erase_if(got, [&](const auto& x) { return tree.Name(x.first) == itself; }); }
    for (uint32_t a = v; sum() < KIN_LEAST && a && a != CORE(action); a = tree.nodes[a].parent) { got.clear(); Kin(a, at, got); }
    const float t = sum(), all = tree.Else(at, 0);
    if (t < TypeTree::FEWEST || all <= 0) { return 0; }
    float out = 0;
    bool been = false;
    for (uint32_t a = k; a && a != CORE(thing) && a != CORE(noun); a = tree.nodes[a].parent) {
      float m = 0;
      for (const auto& [x, n] : got) { if (IsNoun(x) && tree.Is(x, a)) { m += n; } }
      const float base = (tree.Else(at, a) + 1) / (all + 1), x = std::log((m + 2 * base) / (t + 2) / base) * t / (t + HEARD_HALF);
      if ((m > 0 && !been) || std::abs(x) > std::abs(out)) { out = x; }  //mammals haven't been heard of there, but animals have, and it's one
      been |= m > 0;
    }
    return std::clamp(out, -2.0f, 2.0f);
  }
  //How common meaning m of word is, against its commonest: by the other pages that say the word (Companions::Shares). 1 when nothing tells
  std::map<std::string, std::map<std::string, float>> commons;
  float Common(const std::string& word, const Meant& m) {
    const auto key = [](const Meant& x) { return std::to_string(x.origin) + " " + x.text; };
    if (!Kept1()) { return 1; }
    auto it = commons.find(word);
    if (it == commons.end()) {
      it = commons.emplace(word, std::map<std::string, float>{}).first;
      std::vector<const Meant*> ms;
      std::vector<std::set<std::string>> says;
      if (const Entry* e = Have(word)) { for (const Meant& x : e->means) { if (x.lang == "en" && PartNode(x.part) == CORE(noun) && x.forms.empty() && x.of.empty()) { ms.push_back(&x); says.push_back(Says(x)); } } }
      const std::vector<float> n = company.Shares(company.Base(word), says);
      const float most = n.empty() ? 0 : *std::max_element(n.begin(), n.end());
      for (size_t k = 0; k < ms.size(); k++) { it->second[key(*ms[k])] = most > 1 ? n[k] / most : 1; }
    }
    const auto at = it->second.find(key(m));
    return at == it->second.end() ? 1 : at->second;
  }
  //How well meaning m goes with the sentence its word was said in
  //The words of sen, without those of a phrase that says when or how as one word: once upon a time
  static std::vector<std::string> Loose1(const std::vector<std::string>& sen) {
    std::vector<std::string> out;
    for (size_t i = 0; i < sen.size(); i++) {
      std::string x = Lower(sen[i]);
      const auto when = [&]() { return x.contains(' ') && std::ranges::any_of(tree.WordSenses(x, language), [](uint32_t s) { const uint32_t b = tree.BranchNode(tree.senses[s].node); return b != CORE(noun) && b != CORE(action) && b != CORE(adjective); }); };
      if (when()) { continue; }  //one word already
      size_t past = 0;
      for (size_t j = i + 1; j < sen.size() && j < i + 5; j++) {
        x += " " + Lower(sen[j]);
        if (when()) { past = j; }
      }
      if (past) { i = past; } else { out.push_back(sen[i]); }
    }
    return out;
  }
  /* WHAT A MEANING SUPPOSES. A definition may need other things about: what a carriage is harnessed by needs a carriage, or a horse. Where
     nothing said is one, or goes with one, that meaning hardly comes to mind; and that carriages are pushed says nothing of it, when it's a boat
     that is. What's supposed are the things it names, by their pages: not what sort of thing it is, what it's made of (a stuff), nor people,
     who are always about */
  static inline float SUPPOSED_W = 0.3f, SUPPOSED_GO = 0.3f;  //so much a thing said must go with one supposed for it to be about
  static inline float SPRUNG_W = 0.2f, SPRUNG_CLUE = 0.1f, MADE_W = 1.2f, SPELLED_W = 0, WHOSE_W = 1.2f, ASIDE_W = 0.5f, CORE_W = 0.4f, CORE_FAR = 0.1f, CORE_FIRST = 1.5f, CORE_TRADE = 0.4f, SITUATED = 0.15f;
  static inline bool NOPAGE_THING = true;
  static constexpr int NEAREST = 7;
  float clue = 0;  //how far what was said spoke for the last meaning weighed
  //Has one of what w names been talked about: a dog, two sentences ago?
  static bool Spoken(const std::string& w) {
    return std::ranges::any_of(tree.WordSenses(w, language), [](uint32_t s) { const auto it = context.act.find(tree.senses[s].node); return it != context.act.end() && it->second > 0 && IsNoun(it->first); });
  }
  std::set<std::string> Supposed(const Meant& m, const Use& u) {
    std::set<std::string> out;
    if (!Kept1()) { return out; }
    std::set<std::string> with;
    for (const auto* v : {&u.sen, &u.since}) { for (const std::string& w : Loose1(*v)) { with.merge(company.Bases(Lower(w))); } }
    with.erase(company.Base(Lower(u.itself)));
    std::erase_if(with, [&](const std::string& w) { return !IsThing(w); });
    std::set<std::string> head;
    for (const std::string& way : Gist::Ways(m.text)) { const Gist g = Gist::Of(way, CORE(noun)); head.insert(company.Base(Lower(g.word))); head.insert(company.Base(Lower(g.lacks))); }
    for (const std::string& l : m.links) {
      for (const std::string& w : company.Bases(l)) {
        if (l.contains(' ') || w == u.itself || head.contains(w) || !IsThing(w)) { continue; }
        bool about = with.contains(w) || Spoken(w);
        for (const std::string& c : with) { about = about || company.Go(c, w) >= SUPPOSED_GO; }
        if (!about) { out.insert(w); }
      }
    }
    return out;
  }
  //Is a word mostly one of some kind of thing one can meet (a carriage, a horse; not wood, a purpose, a person)?
  std::map<std::string, bool> things;
  bool IsThing(const std::string& w) {
    if (const auto it = things.find(w); it != things.end()) { return it->second; }
    bool is = false;
    const Entry* e = Have(w);
    for (size_t i = 0; e && e->there && i < e->means.size(); i++) {
      const Meant& m = e->means[i];
      if (m.lang != "en" || !m.forms.empty() || !m.of.empty() || !PartNode(m.part)) { continue; }
      const uint32_t k = PartNode(m.part) == CORE(noun) && Single(m) ? KindSaid(m, CORE(noun)) : 0;
      is = k && tree.Applies(k, k) >= 0 && tree.Is(k, CORE(physical_thing)) && k != CORE(physical_thing) && !tree.Is(k, CORE(person)) && !tree.Is(CORE(person), k);
      break;
    }
    if (!e && NOPAGE_THING && tree.WordSenses(w, language).empty()) {  //no page of it (a carriage): what it keeps company with tells (a horse, a wheel; a deduction: logic)
      int n = 0, yes = 0;
      for (const std::string& c : company.Nearest(w, NEAREST)) { if (Have(c) || !tree.WordSenses(c, language).empty()) { n++; yes += IsThing(c); } }
      is = n >= 3 && 2 * yes > n;
    }
    if (!e) { for (uint32_t s : tree.WordSenses(w, language)) { const uint32_t n = tree.senses[s].node; is |= IsNoun(n) && tree.Is(n, CORE(physical_thing)) && !tree.Is(n, CORE(person)) && !tree.Is(CORE(person), n); } }
    return things[w] = is;
  }
  /* MEANINGS THAT SPRING FROM ONE ANOTHER. The meanings of one word, of one origin, aren't strangers: a soldier's base is what he goes out
     from, as a foundation is what a thing extends from. Up[i]: the one meaning i is a narrower turn of, itself if none: the one it's a sort of
     on the page; else, of those broader (a kind over its kind, or no kind said: something), the one whose words go best with its own, the
     earlier of two as good. So where the broad one fits, one that springs from it and that what's said speaks for is meant (LimitBySprung) */
  std::vector<size_t> Sprung(const std::vector<Meant>& ms) {
    std::vector<size_t> up(ms.size());
    std::vector<uint32_t> kind(ms.size(), 0);
    const auto may = [&](size_t i) { return ms[i].lang == Language() && PartNode(ms[i].part) == CORE(noun) && ms[i].forms.empty() && ms[i].of.empty() && !ms[i].text.empty(); };
    for (size_t i = 0; i < ms.size(); i++) { up[i] = i; if (may(i)) { kind[i] = KindSaid(ms[i], CORE(noun)); } }
    const auto loose = [&](size_t j) { const std::string h = HeadOf(ms[j]); return lex.InRole("definition-thing", h) || (kind[j] && kind[j] == CORE(thing)); };  //(not one whose kind just isn't known: a chemical element)
    for (size_t i = 0; i < ms.size(); i++) {
      if (!may(i)) { continue; }
      if (ms[i].deep > 1) {
        size_t j = i;
        while (j > 0 && ms[j].deep >= ms[i].deep) { j--; }
        if (ms[j].deep < ms[i].deep && may(j) && ms[j].origin == ms[i].origin) { up[i] = j; continue; }
      }
      float best = -1;
      for (size_t j = 0; j < i; j++) {
        if (!may(j) || ms[j].origin != ms[i].origin || ms[j].deep > 1) { continue; }
        if (!(loose(j) || (kind[i] && kind[i] != kind[j] && tree.Is(kind[i], kind[j])))) { continue; }
        const float x = Kept1() ? company.Bear(Says(ms[i]), Says(ms[j])) : 0;
        if (x > best) { best = x; up[i] = j; }
      }
    }
    return up;
  }
  /* The FUNDAMENTAL meaning of each origin: the one the others are turns of. A carriage's pole, a fishing pole, a pole to vault with are all the
     long stick, put to some use. It's the one whose words the others' go with most, all told, the earlier when as good; an origin's only
     one is its own. It's meant unless what's said speaks for a narrower one: a base, unless soldiers return to it (LimitByFundamental) */
  std::map<std::string, std::map<int, size_t>> cores;  //word: origin: which
  const std::map<int, size_t>& Fundamental(const std::string& word, const std::vector<Meant>& ms) {
    if (const auto it = cores.find(word); it != cores.end()) { return it->second; }
    std::map<int, std::vector<size_t>> by;
    for (size_t i = 0; i < ms.size(); i++) { if (ms[i].lang == "en" && PartNode(ms[i].part) == CORE(noun) && ms[i].forms.empty() && ms[i].of.empty() && ms[i].deep < 2 && !ms[i].text.empty()) { by[ms[i].origin].push_back(i); } }
    std::map<int, size_t> out;
    if (!Kept1()) { return cores[word]; }
    for (const auto& [o, is] : by) {
      if (is.size() < 2) { out[o] = is[0]; continue; }
      std::vector<std::set<std::string>> says;
      for (size_t i : is) { says.push_back(Says(ms[i])); says.back().erase(company.Base(word)); }
      const auto own = [&](size_t k) { const std::vector<std::string>& l = ms[is[k]].labels; return l.empty() || l == std::vector<std::string>{"countable"}; };
      float best = 0;
      for (size_t j = 0; j < is.size(); j++) {
        if (!own(j) && j) { continue; }  //of some subject: a use of it
        float x = 0;
        float n = 0;  //some trade's use of the word says less of what it mostly is: a ship's horses are equipment, too
        for (size_t k = 0; k < is.size(); k++) { if (k != j) { const float by = own(k) ? 1 : CORE_TRADE; n += by; x += by * company.Bear(says[j], says[k]) / std::max<size_t>(1, says[k].size()); } }
        x = x / n * (1 - CORE_FAR * std::min<size_t>(j, 5)) * (j ? 1 : CORE_FIRST);
        if (x > best) { best = x; out[o] = is[j]; }
      }
      for (size_t i : is) { if (Gist::General(Gist::Words(ms[i].text, false))) { out[o] = i; break; } }  //more generally, any word: it says so itself
    }
    return cores[word] = out;
  }
  //Does meaning i spring from meaning j, at however many steps?
  static bool SprungFrom(const std::vector<size_t>& up, size_t i, size_t j) { for (size_t k = i; up[k] != k; k = up[k]) { if (up[k] == j) { return true; } } return false; }
  //The meanings of word that is a thing, each under the one it springs from; * the FUNDAMENTAL one of its origin: base
  std::vector<std::string> Related(const std::string& word) {
    std::vector<std::string> out;
    const Entry* e = Have(Lower(word));
    if (!e || !e->there) { Fail(false, "it has no page of " + word); return out; }
    const std::vector<size_t> up = Sprung(e->means);
    const auto& f = Fundamental(Lower(word), e->means);
    const auto say = [&](auto&& me, size_t i, int deep) -> void {
      const auto it = f.find(e->means[i].origin);
      out.push_back(std::string(2 * deep, ' ') + std::to_string(i + 1) + (it != f.end() && it->second == i ? "* " : " ") + e->means[i].text);
      for (size_t k = 0; k < up.size(); k++) { if (k != i && up[k] == i) { me(me, k, deep + 1); } }
    };
    for (size_t i = 0; i < up.size(); i++) { if (up[i] == i && e->means[i].lang == Language() && PartNode(e->means[i].part) == CORE(noun) && e->means[i].forms.empty()) { say(say, i, 0); } }
    return out;
  }
  /* WHAT'S MADE BY DOING IT. What's told is something said: a lie, a statement, by its page a declaration, which is had by telling. So what a
     doing makes, or its like (telling is a kind of saying), goes where that doing's object is. How far from the word: 1, less a page on */
  float MadeBy(const Meant& m, uint32_t v, const std::string& itself) {
    uint32_t c = v;
    while (c && tree.nodes[c].parent && tree.nodes[c].parent != CORE(action)) { c = tree.nodes[c].parent; }
    if (!c || c != CORE(saying)) { return 0; }  //only a saying leaves what's said: what's looked at, a watch, is no looking
    std::string b;
    //(means, a plural there, is no meaning; nor does the word tell of itself)
    const auto many = [&](const std::string& w) { return std::ranges::any_of(lex.Unending(w), [](const auto& x) { return x.second.starts_with("PLURAL"); }); };
    const auto does = [&](const std::string& w) { return w != itself && !many(w) && std::ranges::none_of(lex.Analyze(w), [&](const Analysis& a) { return a.lemma == itself; }) && std::ranges::any_of(Gist::Nodes(w, CORE(action), b), [&](uint32_t n) { return tree.Is(n, c); }); };
    std::vector<const Meant*> now{&m};
    float x = 1;
    for (int i = 0; i < 3 && !now.empty(); i++, x *= 0.8f) {
      std::vector<const Meant*> next;
      for (const Meant* at : now) {
        if (std::ranges::any_of(at->links, does)) { return x; }
        for (const std::string& way : Gist::Ways(at->text)) {  //a statement; a falsehood: whichever has a page
          const Gist g = Gist::Of(way, CORE(noun));
          const std::string h = Lower(g.node ? g.word : g.lacks);
          if (g.node && tree.nodes[g.node].parent != CORE(thing) && !tree.PropOf(g.node, "from")) { continue; }  //what the dictionary has placed is known for what it is
          const Entry* e = h.empty() || h == m.of || lex.InRole("definition-thing", h) ? nullptr : Have(h);
          if (e && e->there) { for (const Meant& o : e->means) { if (o.lang == "en" && PartNode(o.part) == CORE(noun) && o.forms.empty() && !o.text.empty()) { next.push_back(&o); break; } } }
        }
      }
      now = next;
    }
    return 0;
  }
  float Keeps(const Meant& m, const Use& u, std::string* by = nullptr, const std::set<std::string>* gone = nullptr) {
    if (!Kept1()) { return 0; }
    std::set<std::string> says = Says(m), with, own{company.Base(Lower(u.itself))};
    for (const std::string& n : u.names) { own.insert(company.Base(n)); own.insert(n); }
    for (const auto* v : {&u.sen, &u.since}) { for (const std::string& w : Loose1(*v)) { with.merge(company.Bases(Lower(w))); } }
    const auto its = [&](const std::string& w) { return own.contains(w) || std::ranges::any_of(lex.Unending(w), [&](const auto& f) { return own.contains(f.first); }); };  //tears, of tear
    std::erase_if(says, its);
    if (gone) { std::erase_if(says, [&](const std::string& w) { return gone->contains(w); }); }
    std::erase_if(with, its);
    /* What's done to one thing says less of another there: that carriages are pushed says nothing of what a boat's pushed with, unless that's said
       to be for pushing (but they danced at the party, died of a stroke: nothing else is there for the doing to be about)
       (was: of all that neither does it nor has it done to it) What's done tells of what does it, and what it's done to. Of anything else there (with a pole, at the shop) it tells less: that carriages
       are pushed says nothing of what a boat's pushed with, unless that's said to be for pushing */
    std::set<std::string> aside;
    for (const std::string& w : u.onto) { const std::string& b = company.Base(w); if (with.contains(b) && !says.contains(b)) { aside.insert(b); with.erase(b); } }
    float x = company.Bear(says, with, by);
    if (!aside.empty()) { x += ASIDE_W * company.Bear(says, aside, by && by->empty() ? by : nullptr); }
    for (const std::string& l : m.labels) {
      float most = 0;
      for (const std::string& b : company.Bases(l)) { for (const std::string& c : with) { most = std::max(most, company.Go(c, b) * company.Rare(c)); } }
      x += LABEL_W * most;
    }
    return x;
  }
  //How far words ws bear on what a word was said with (u) and what's being talked about: each once, the broader (more kinds under it) the less
  float Bears(const std::vector<std::string>& ws, const Use& u, bool topic) {  //topic: on what's being talked about, else only on the sentence
    float x = 0;
    std::set<uint32_t> had;
    const auto broad = [&](uint32_t n) { return 1 / (1 + 0.3f * std::max(0, Under(n) - 2)); };
    for (const std::string& w : ws) {
      std::string base = Lower(w);  //birds: bird
      if (tree.WordSenses(base, language).empty()) { for (const Analysis& a : lex.Analyze(base)) { if (!tree.WordSenses(a.lemma, language).empty()) { base = a.lemma; break; } } }
      const float tells = Tells(base);
      float best = !topic && (u.words.contains(w) || u.words.contains(base)) ? 1 : 0;
      uint32_t by = 0;
      for (uint32_t s : tree.WordSenses(base, language)) {
        const uint32_t n = tree.senses[s].node, b = tree.BranchNode(n);
        if ((b != CORE(noun) && b != CORE(action)) || tree.nodes[n].parent == b || !Context::Topical(n) || (topic && b != CORE(noun))) { continue; }  //what's talked about is things: any definition says used, made
        float most = 0;
        const auto near1 = [&](uint32_t c, float a) { most = std::max(most, a * (n == c ? 1 : tree.IsAnc(n, c) ? 0.8f : tree.nodes[n].parent == c ? 0.4f : 0)); };  //birds, where a duck is
        if (!topic) { for (uint32_t c : u.with) { if (tree.Name(c) != u.itself && c != CORE(being)) { near1(c, 1); } } }
        else { for (const auto& [c, a] : context.act) { if (a > 0 && tree.nodes[c].live) { near1(c, std::min(1.0f, (float)a)); } } }
        if (most * broad(n) > best || (best == 1 && !by)) { best = most ? most * broad(n) : best * broad(n); by = n; }
      }
      if (!by && !tree.WordSenses(base, language).empty()) { continue; }  //high, not: how things are, not what's there
      if (by && !had.insert(by).second) { continue; }
      x += best * tells;
    }
    return x;
  }
  //How much a word being there tells: a sledge much, an object or a person little, being said of everything: by how many of its own dictionary's
  //pages say it
  //static constexpr float SAID_IN = 3;  //so many pages say little yet
  std::map<std::string, int> saidIn;
  int sayPages = 0;  //of so many pages
  float Tells(const std::string& w0) {
    if (language) { return 1; }
    if (saidIn.empty()) {
      for (Source1* s : WordSources()) { FromStarter(*s, ""); }
      for (const auto& [s, all] : started) {
        for (const auto& [w, page] : all) {
          std::set<std::string> in;
          std::string x;
          for (char c : page) { if (std::isalpha((unsigned char)c) || c == '-') { x += std::tolower((unsigned char)c); } else if (!x.empty()) { in.insert(x); x.clear(); } }
          for (const std::string& y : in) { saidIn[y]++; }
          sayPages++;
        }
      }
      if (saidIn.empty()) { saidIn[""] = 0; }
    }
    int n = 0;
    std::set<std::string> forms{w0};
    for (const Analysis& a : lex.Analyze(w0)) { forms.insert(a.lemma); }
    for (const std::string& w : forms) { if (const auto it = saidIn.find(w); it != saidIn.end()) { n = std::max(n, it->second); } }
    //return 1 / (1 + std::log(1 + n / SAID_IN));  //(the more pages there were, the less any word told)
    return std::max(0.0f, std::log((sayPages + 1.0f) / (n + 1.0f)) / std::log(sayPages + 2.0f));  //0: on every page, 1: on none
  }
  //How many kinds are under n, as many as matter
  static int Under(uint32_t n, int most = 60) { int k = 0; for (uint32_t c : tree.nodes[n].kids) { if (k >= most) { break; } if (tree.nodes[c].live) { k += 1 + Under(c, most - k); } } return k; }
  //Has it a meaning of its own as b, not only as a form of another?
  bool Own(const Entry& e, uint32_t b) { return std::ranges::any_of(e.means, [&](const Meant& m) { return m.lang == Language() && m.forms.empty() && PartNode(m.part) == b; }); }
  //Is a word some b by its entry (first: its first meaning is)?
  bool Is1st(const Entry& e, uint32_t b, bool first) {
    bool form = false;
    for (const Meant& m : e.means) {
      if (m.lang != Language() || !PartNode(m.part)) { continue; }
      if (!m.forms.empty()) { form |= PartNode(m.part) == b; continue; }  //mammals: only a form, but a noun's
      if (PartNode(m.part) == b) { return true; }
      if (first) { return false; }
    }
    return form;
  }
  //Could something under parent be used so?
  static bool FitsUse(uint32_t parent, uint32_t branch, const Use& u, const std::string& types) {
    if (branch == CORE(action)) {
      const bool trans = types.contains("action.trans"), intrans = types.contains("action.intrans");
      return types.empty() || u.objects < 0 || (u.objects ? trans : intrans);
    }
    if (branch != CORE(noun)) { return true; }
    for (const std::vector<uint32_t>& w : u.wants) { if (std::ranges::none_of(w, [&](uint32_t n) { return tree.Is(parent, n) || tree.Is(n, parent); })) { return false; } }  //broader than that: it may be
    return true;
  }
  //...or is it what's usual there, more broadly: cars are bought, and a car is a vehicle
  bool FitsUse1(uint32_t parent, uint32_t branch, const Use& u, const std::string& types) {
    if (FitsUse(parent, branch, u, types)) { return true; }
    return branch == CORE(noun) && !u.firm && parent != CORE(thing) && std::ranges::all_of(u.wants, [&](const std::vector<uint32_t>& w) { return std::ranges::any_of(w, [&](uint32_t n) { return tree.Is(parent, n) || Below(n, parent); }); });
  }
  static std::string TypesOf(const Source1& s, const Meant& m, uint32_t branch) {
    //if (branch != CORE(action)) { return branch == CORE(noun) ? "thing" : PartName(branch); }
    if (branch == CORE(noun)) { return "thing"; }
    std::string t;
    if (branch != CORE(action)) {  //own, before a noun: ma propre maison (adjective.pre)
      for (const std::string& l : m.labels) { if (const std::string x = s.LabelOf(l, m.lang); x.starts_with("types " + PartName(branch))) { t = x.substr(6); } }
      return t.empty() ? PartName(branch) : t;
    }
    for (const std::string& l : m.labels) { if (const std::string x = s.LabelOf(l); x.starts_with("types ")) { t += Sep(t, ", ") + x.substr(6); } }
    return t;
  }
  //...and what its other meanings as a verb take, each counted less, as what a verb takes is said of all its meanings: to wake, to wake someone
  std::string TypesToo(const Source1& s, const Entry& e, const Meant& m, uint32_t branch, std::string types) {
    if (branch != CORE(action) || types.empty()) { return types; }
    for (const Meant& o : e.means) {
      if (o.lang != m.lang || o.origin != m.origin || PartNode(o.part) != branch || !o.forms.empty() || s.Labelled(o, "old")) { continue; }
      for (const std::string& x : SplitTrim(TypesOf(s, o, branch), ',')) { if (!types.contains(x)) { types += ", " + x + "@0.5"; } }
    }
    return types;
  }
  //The words a definition says something by, no helpers and no to, as the dictionary has them (birds: bird)
  std::set<std::string> Turns(const std::string& text) {
    std::set<std::string> out;
    for (const std::string& x : Source1::Words(Plainly(text.substr(0, text.find('"'))))) {
      const std::string w = Lower(x);
      if (Gist::In(w, CORE(determiner)) || Gist::In(w, CORE(preposition)) || Gist::In(w, CORE(conjunction)) || Gist::In(w, CORE(pronoun)) || lex.InRole("definition-light", w) || lex.InRole("infinitive", w)) { continue; }
      out.insert(w);
    }
    return out;
  }
  /******************** BECOMING MORE SPECIFIC ***********************/
  /* A word placed broadly is placed rightly, but may belong somewhere narrower: only an adjective (glorp), then one that's more or less so,
     then a size. Whatever shows which moves it there, down the branch it's on, never across (Narrow), and what was known of it stays:
       told        glorp is a color; the color of the car is glorp (a word not known); glorp means very big (Narrows)
       compared    glorper than the dog: more or less, so relative
       defined     its definition had words not known when it was placed (Where), and now they are (Renarrow, the next moment of thought)
     A correction takes it back (it's noted: Undo.h)
       PROBLEM: what was said with the word before it was known isn't heard again (the car is glorp. glorp is a color: what color is the car?)
       PROBLEM: use alone narrows nothing: what's glorp is always an animal, or never small */
  struct Narrowed1 { uint32_t n = 0, from = 0, to = 0; std::string why; };
  std::vector<Narrowed1> narrowed;
  bool learntOf = false;  //a word's been placed or moved since the definitions were last looked at again
  //Moves n down under to; false if that's not below where it is
  bool Narrow(uint32_t n, uint32_t to, const std::string& why) {
    const uint32_t from = tree.nodes[n].parent;
    if (!from || from == to || to == n || !tree.IsAnc(to, from) || tree.IsAnc(to, n)) { return false; }
    std::string no;
    if (!tree.Move(n, to, no)) { return false; }
    narrowed.push_back({n, from, to, why});
    learntOf = true;
    return true;
  }
  //What's become more specific, and by what: glorp: adjective > color (told)
  std::vector<std::string> Narrowings() const {
    std::vector<std::string> out;
    for (const Narrowed1& x : narrowed) { if (x.n < tree.nodes.size() && tree.nodes[x.n].live && tree.nodes[x.n].parent == x.to) { out.push_back(tree.Name(x.n) + ": " + tree.Name(x.from) + " > " + tree.Name(x.to) + " (" + x.why + ")"); } }
    return out;
  }
  //The word an unknown or a broadly known adjective is: glorp*, Crimson* => crimson
  static std::string BareWord(uint32_t t) {
    const Term x = terms.Get(t);
    if (x.k != TK::Sym) { return ""; }
    std::string w = x.s ? tree.Spell(x.s) : syms.Name(x.v);
    Unstar(w);
    return Lower(w);
  }
  //word is an adjective under to: moved there if it's known more broadly, made if it isn't known; known: only then
  //Does its entry have word as a b?
  bool KnownAs(const std::string& word, uint32_t b) { const Entry* e = Have(Lower(word)); return e && e->there && std::ranges::any_of(e->means, [&](const Meant& m) { return m.lang == "en" && PartNode(m.part) == b && m.forms.empty(); }); }
  bool ToldUnder(const std::string& word, uint32_t to, const std::string& why, bool known = true, const char* pole = "") {
    if (word.empty() || !to) { return false; }
    bool any = false;
    for (uint32_t n : InBranch(word, "adjective")) {
      any = true;
      if (known && Narrow(n, to, why)) { if (*pole) { tree.nodes[n].props[pole]; } return true; }
    }
    if (any || (!known && (KnownWord(word) || KnownAs(word, CORE(adjective))))) { return false; }  //the color of the car is strange: strange is no color
    std::string no;
    const uint32_t n = tree.Define(word, to, "adjective", no);
    if (n && *pole) { tree.nodes[n].props[pole]; }
    if (n) { narrowed.push_back({n, tree.nodes[to].parent, to, why}); learntOf = true; }
    return n;
  }
  //What the sentence sen, about to be heard, shows of what an adjective is a value of
  void Narrows(const std::vector<std::string>& sen) {
    bool may = false;
    size_t means = 0;
    for (size_t i = 0; i < sen.size(); i++) {
      std::string b;
      const std::string w = Lower(sen[i]);
      for (uint32_t n : Gist::Nodes(w, CORE(noun), b)) { may |= Gist::Named(n) != 0; }
      for (uint32_t s : tree.WordSenses(w, language)) { may |= tree.senses[s].node == CORE(than); }
      if (i == 1) { for (uint32_t n : Gist::Nodes(w, CORE(action), b)) { if (n == CORE(meaning)) { means = i; } } }
    }
    if (means && sen.size() > means + 1 && sen.back() != "?") {  //glorp means very big
      const std::string word = Lower(sen[0]);
      std::string text;
      for (size_t i = means + 1; i < sen.size(); i++) { text += Sep(text) + sen[i]; }
      const Gist h = Gist::Of(text, CORE(adjective));
      const bool lo = h.node && tree.Flag(h.node, "low") != h.other, hi = h.node && tree.Flag(h.node, "high") != h.other;
      if (h.node && !h.scale) { ToldUnder(word, tree.nodes[h.node].parent, "told", true, hi && !lo ? "high" : lo && !hi ? "low" : ""); }
      return;
    }
    if (!may) { return; }
    const Reading r = ReadAside(sen);
    if (!r.full || Asked(r.terms[0])) { return; }
    std::function<void(uint32_t)> look = [&](uint32_t t) {
      const Term x = terms.Get(t);
      if (x.k != TK::App) { return; }
      const uint32_t h = Heardof::Concept(x.args[0]);
      if (h == CORE(not_)) { return; }
      const auto naming = [&](uint32_t a) { const uint32_t s = ArgSense(Parser::Unphrased(a)); return s ? Gist::Named(tree.senses[s].node) : 0; };
      if (h == CORE(being) && x.args.size() == 3) {
        const Term d = terms.Get(x.args[2]);
        if (const uint32_t c = d.k == TK::App ? naming(x.args[2]) : 0; c && d.args.size() == 2 && terms.Get(d.args[1]).k == TK::Sym) { if (ToldUnder(BareWord(x.args[1]), c, "told")) { return; } }  //glorp is a color
        if (const uint32_t c = d.k == TK::Sym ? naming(x.args[1]) : 0) { ToldUnder(BareWord(x.args[2]), c, "told", false); }  //the color of the car is glorp: only a word not known (it may be strange)
      }
      if (h == CORE(than) && x.args.size() == 3) {
        const Term c = terms.Get(x.args[1]);
        if (c.k == TK::App && c.args.size() == 2 && syms.Name(terms.Get(c.args[0]).v) == "COMPARATIVE") { ToldUnder(BareWord(c.args[1]), CORE(relative), "compared"); }
        else if (c.k == TK::Sym && !c.s) {  //glorper: more glorp
          std::string best;  //the shortest it could be from: glorp, not glorpe
          for (const auto& [stem, f] : lex.Unending(BareWord(x.args[1]))) { if (f == "COMPARATIVE" && stem.size() > 2 && (best.empty() || stem.size() < best.size())) { best = stem; } }
          if (!best.empty() && !KnownWord(best)) { ToldUnder(best, CORE(relative), "compared"); }
        }
      }
      for (uint32_t a : x.args) { look(a); }
    };
    look(r.terms[0]);
  }
  /* What a definition says now that more words are known, of the words placed broadly by one: the first that's narrower for it.
     Its word, "" if none is */
  std::string Renarrow() {
    for (uint32_t n = 1; n < tree.nodes.size(); n++) {
      const Node& d = tree.nodes[n];
      const uint32_t b = d.live ? tree.BranchNode(n) : 0;
      if (!d.live || !d.props.contains("from") || (d.parent != b && d.parent != CORE(thing))) { continue; }
      const std::vector<std::string> from = d.props.at("from").words;
      if (from.size() < 3) { continue; }
      for (Source1* s : WordSources()) {
        std::string name = s->name;
        std::ranges::replace(name, ' ', '_');
        const Entry* e = name == from[0] ? Kept(*s, from[1]) : nullptr;
        const size_t i = std::strtoul(from[2].c_str(), nullptr, 10);
        if (!e || !i || i > e->means.size()) { continue; }
        const Meant m = e->means[i - 1];
        if (!m.of.empty()) { continue; }
        bool waits = false;
        std::set<std::string> in = {from[1]};
        Gist h;
        const uint32_t to = Where(*s, m, from[1], b, h, true, in, waits);
        if (!waits && to && Narrow(n, to, "defined")) { return tree.Name(n); }
      }
    }
    return "";
  }

  //What meaning m of word, a b, goes under, as far as its definition's words are known. h: what it turns on
  bool claiming = false;  //the word being placed was said with a clause (Use.clause)
  static bool Claims(uint32_t n) {
    if (!n || n == CORE(action)) { return false; }
    const auto on = [](uint32_t s) { return s && Speaker::HasType(SenseWord(s), "action.sent"); };
    return on(tree.nodes[n].name) || std::ranges::any_of(tree.nodes[n].syns, on);
  }
  //Does n say no more than that it's a thing? Looked up, as what it's under was, all the way: beefsteak, a cut, a thing
  static bool Nowhere(uint32_t n) { while (n && n != CORE(thing) && tree.nodes[n].props.contains("from")) { n = tree.nodes[n].parent; } return n == CORE(thing); }
  static bool Listed(const std::string& way) { const std::vector<std::string> ws = Source1::Words(way); return !ws.empty() && lex.InRole("number-and", Lower(ws.back())); }
  /* Where meaning m of word goes, by its definition: the concept it's a sort of, 0 if that leads nowhere. h: what the definition turned on */
  uint32_t Where(const Source1& src, const Meant& m, const std::string& word, uint32_t b, Gist& h, bool dry, std::set<std::string>& in, bool& waits) {
    const bool claims = claiming;  //it's done with something claimed: shouted that a wolf came
    const std::vector<std::string> ways = WaysOf(m, b);
    if (!ways.empty() && (b == CORE(action) ? HeadsThings(ways[0]) : b == CORE(noun) && HeadsDoings(ways[0]))) { return 0; }
    if (!FollowWays(src, m, word, b, ways, claims, h, dry, in, waits)) { return 0; }
    if (b == CORE(action) && claims && !Claims(h.node)) { if (const uint32_t n = ClaimAlike(m)) { return n; } }
    if (b == CORE(noun)) {
      if (h.node == CORE(person) && h.word != Lower(tree.Name(CORE(person))) && std::ranges::any_of(ways, [&](const std::string& w) { return Gist::Of(w, b).node == CORE(thing); })) { h.node = CORE(thing); }  //someone who contains; something that contains: either
      if (!h.node || h.node == CORE(thing)) {
        if (const uint32_t n = WhereSorts(m, word, dry, in, waits); n || waits) { return n; }
        if (const uint32_t n = BesideThose(m, word)) { return n; }
      }
    }
    if (b == CORE(adjective) || b == CORE(adverb)) { return !h.node ? b : h.scale ? h.node : tree.nodes[h.node].parent; }  //beside it, on its scale
    return h.node;
  }
  //The ways a definition says it: a small river; a body of moving water
  static std::vector<std::string> WaysOf(const Meant& m, uint32_t b) {
    std::string text = m.text;
    for (const std::string& x : m.names) { if (const size_t at = text.find(x); at != std::string::npos) { text.erase(at, x.size()); } }
    std::vector<std::string> ways = Gist::Ways(text);
    if (b == CORE(action) && std::ranges::any_of(ways, SaidWithTo)) { std::erase_if(ways, [](const std::string& w) { return !SaidWithTo(w); }); }  //sometimes preceded by forth: to produce ...: what it means says to
    return ways;
  }
  static bool SaidWithTo(const std::string& way) { const std::vector<std::string> ws = Gist::Words(way, true); return !ws.empty() && lex.InRole("infinitive", Lower(ws[0])); }
  //A verb's: senses relating to moving: things, no doing: what the meanings under it have in common
  bool HeadsThings(const std::string& way) {
    const std::vector<std::string> ws = Gist::Words(way, false);
    const std::string w = ws.empty() ? "" : Lower(ws[0]);
    if (w.empty()) { return false; }
    std::string base;
    const Entry* e = Have(w);
    return (!e || !Own(*e, CORE(action))) && std::ranges::any_of(lex.Unending(w), [&](const auto& x) { return x.second.starts_with("PLURAL") && x.first != w && (KnownWord(x.first) || Have(x.first)) && Gist::Nodes(w, CORE(action), base).empty(); });
  }
  //A noun's: to do with shape: what the meanings under it have in common, no thing
  static bool HeadsDoings(const std::string& way) { const std::vector<std::string> ws = Gist::Words(way, false); return !ws.empty() && lex.InRole("infinitive", Lower(ws[0])); }
  //How word w is said in a definition of m's, of the word it's for: among its other words
  Use InDefinition(const Meant& m, uint32_t b, const std::string& way, const std::string& w, const std::string& of, const std::vector<std::string>& subjects = {}) {
    Use v;
    v.part = PartName(b);
    v.words = {m.links.begin(), m.links.end()};
    v.words.erase(w);
    v.Around(way, w);
    v.words.insert(subjects.begin(), subjects.end());
    v.with = Named({v.words.begin(), v.words.end()});
    v.of = of;
    v.single = Single(m) && !Gist::Parted(way, w);
    return v;
  }
  static std::vector<std::string> SubjectsOf(const Source1& s, const Meant& m) {  //what it's about: computing
    std::vector<std::string> out;
    for (const std::string& l : m.labels) { if (s.LabelOf(l).empty()) { out.push_back(l); } }
    return out;
  }
  //The first of a definition's ways that leads somewhere, into h. False: something it needs is being looked up
  bool FollowWays(const Source1& src, const Meant& m, const std::string& word, uint32_t b, const std::vector<std::string>& ways, bool claims, Gist& h, bool dry, std::set<std::string>& in, bool& waits) {
    bool light = false;
    Gist spare;  //one that says only that it's a thing
    for (size_t k = 0; k < ways.size() && !h.node; k++) {
      const bool last = k + 1 == ways.size();
      if (!FollowWay(src, m, word, b, ways[k], !k, claims, spare, h, dry, in, waits)) { return false; }
      if (b != CORE(adjective) && h.node && Lower(h.word) == word) { h.node = 0; }  //a hop is a hop
      if (h.light && h.node) { h.node = 0; light = true; }  //to put to death; to extinguish the life of: the second
      if (light && !h.node && last) { h.node = b; h.lacks.clear(); }  //killing is no way of putting: just something done
      if (!h.lacks.empty()) { h.node = 0; }
      if (b == CORE(noun) && spare.node && h.node && Listed(ways[k])) { h = Gist(); }  //head and legs: some of what's told of it
      if (b == CORE(noun) && Nowhere(h.node) && !last) { if (!spare.node) { spare = h; } h = Gist(); }  //beefsteak; a slice of beef: what says more than that it's a thing
      if (b == CORE(adjective) && last && !h.node) { h = Gist(); }
    }
    if (!h.node && spare.node) { h = spare; }
    return true;
  }
  //One way: what it turns on, looked up if it isn't known. False: that's being looked up
  bool FollowWay(const Source1& src, const Meant& m, const std::string& word, uint32_t b, const std::string& way, bool first, bool claims, const Gist& spare, Gist& h, bool dry, std::set<std::string>& in, bool& waits) {
    std::set<std::string> nots;
    for (int tries = 0; tries < 4; tries++) {
      h = Gist::Of(way, b, nots);
      if (h.node && b == CORE(noun) && Gist::Passes(h.word) && std::ranges::any_of(tree.SensesOf(Lower(h.word)), [&](uint32_t s) { return tree.senses[s].node == h.node; })) { h.node = CORE(thing); }  //a cut, not saying of what: nothing but a thing, and no injury
      if (h.node && b == CORE(noun) && h.word != word && !in.contains(h.word) && in.size() < DEPTH + formed && Doubted(h.node, Named(m.links))) {  //a period of time: not the mark
        const uint32_t x = Place(h.word, InDefinition(m, b, way, h.word, word), dry, in, waits);
        if (waits) { return false; }
        if (x) { h.node = x; }
      }
      if (h.lacks.empty() || h.lacks == word) { return true; }
      if (b == CORE(noun) && !h.light && !IsIn(h.lacks, m.over)) { if (const uint32_t n = KindOver(m); n && !(spare.node && Nowhere(n))) { h.node = n; h.lacks.clear(); return true; } }  //meat: the flesh of an animal, a food: nearer than what flesh is
      if (h.light) { h.node = b; h.lacks.clear(); return true; }  //to cause pain
      if ((in.contains(h.lacks) || in.size() >= DEPTH + formed) && b != CORE(adjective) && b != CORE(adverb)) {  //state: a condition, condition: a state: as basic as words get
        h.node = b == CORE(noun) ? CORE(thing) : b;
        h.lacks.clear();
        return true;
      }
      if (h.weak && !first) { const Entry* x = Have(h.lacks); if (!x || !x->there || !Is1st(*x, b, true)) { return true; } }  //a slice of beef: a noun first of all, by its page
      const std::string w = h.lacks;
      if (const Entry* x = Have(w); x && x->there && !Is1st(*x, b, h.weak)) { nots.insert(w); continue; }  //no noun: what's before it
      Use v = InDefinition(m, b, way, w, word, SubjectsOf(src, m));
      v.clause = claims;
      h.node = spare.node ? PlaceByKept(w, v, dry, in) : Place(w, v, dry, in, waits);
      if (waits) { return false; }
      if (h.node) { h.lacks.clear(); }
      return true;
    }
    return true;
  }
  //Where w goes by what's kept only: nothing is asked for, and 0 if it would have to be
  uint32_t PlaceByKept(const std::string& w, const Use& v, bool dry, std::set<std::string>& in) {
    if (!Have(w)) { return 0; }
    const bool was = std::exchange(noAsking, true);
    bool lacks = false;
    const uint32_t n = Place(w, v, dry, in, lacks);
    noAsking = was;
    return lacks ? 0 : n;
  }
  //Uttering that a wolf came: saying it
  uint32_t ClaimAlike(const Meant& m) {
    std::string base;
    for (const std::string& w : m.alike) { for (uint32_t n : Gist::Nodes(w, CORE(action), base)) { if (Claims(n)) { return n; } } }
    return 0;
  }
  //A species of some family: what it's said to be a sort of, the nearest known, else the nearest that leads somewhere
  uint32_t WhereSorts(const Meant& m, const std::string& word, bool dry, std::set<std::string>& in, bool& waits) {
    if (m.over.empty()) { return 0; }
    if (const uint32_t n = KindOver(m)) { return n; }
    if (in.size() >= DEPTH) { return 0; }
    for (const std::string& w : m.over) {
      if (in.contains(w) || w == word) { continue; }
      Use v;
      v.part = PartName(CORE(noun));
      v.words = {m.links.begin(), m.links.end()};
      for (const std::string& x : Turns(m.text)) { v.words.insert(x); }
      v.words.erase(w);
      v.count = 1;  //a steak is a cut: one
      v.with = Named({v.words.begin(), v.words.end()});
      v.of = word;
      const uint32_t n = Place(w, v, dry, in, waits);
      if (waits) { return 0; }
      if (n && n != CORE(thing)) { return n; }
    }
    return 0;
  }
  //A member of the canine subfamily: canine is of dogs, so it's beside a dog. By pages kept; 0 if it isn't said to be a member of such
  uint32_t BesideThose(const Meant& m, const std::string& word) {
    if (std::ranges::none_of(Source1::Words(m.text), [](const std::string& w) { return lex.InRole("definition-member", Lower(w)); })) { return 0; }
    for (const std::string& l : m.links) {
      const Entry* e = l == word ? nullptr : Have(Lower(l));
      if (!e || !e->there) { continue; }
      for (const Meant& a : e->means) {
        if (a.lang != "en" || PartNode(a.part) != CORE(adjective) || !a.of.empty()) { continue; }
        bool on = false;
        std::string b;
        for (const std::string& w : Gist::Words(a.text, false)) {
          if (lex.InRole("definition-of", Lower(w))) { on = true; continue; }
          if (!on) { continue; }
          for (uint32_t n : Gist::Nodes(w, CORE(noun), b)) { if (const uint32_t p = tree.nodes[n].parent; p != CORE(thing) && p != CORE(noun)) { return p; } }
        }
        break;
      }
    }
    return 0;
  }
  /******************** FOREIGN WORDS ***********************/
  /* A word of another language (chien) is explained by the source in English, mostly by the English word for it: dog. So it's another
     word for a concept there is, in that language, with its gender (Tree.h GRAMMATICAL) and register:
       which      mouse (rodent), wrench, spanner: of the word's concepts, the one most of the words given name, and what's said round
                  them fits (Same); one not known yet is learned first, as any English word is
       both ways  a meaning whose English word's own entry says the foreign one comes first (assiette: plate, not seat), and all such are
                  learned: what's said with the word tells which is meant
       described  no English word for it (a part of a leg of lamb): a concept of its own, placed by the description (Where)
       forms      yeux, jette, blanche are their word's (Lexicon.h TellForm); an entry's head says a plural that's no regular one
     and the other way, a concept with no word in the language spoken: its English word's entry gives words for each of its meanings;
     the meaning like the concept's, and of its words the first whose own entry says it means that English word (Render)
     Used before Data/lang/<lang>/glossary.txt, which is for when no source can be reached. What's kept with the concept (foreign): who said
     so, the plural, and that nothing's shortened before it (le hérisson)
       PROBLEM: before its entry has come, a word that keeps le whole is said l'hérisson, though le hérisson was heard
       PROBLEM: no English word's entry says which French adjectives go before their noun, or what goes with a verb (à, de)
       PROBLEM: a concept made from a description has no English word: said in English, it's the foreign one */
  struct Speaking {  //in another language for a while
    Tai& t;
    const std::string was;
    Speaking(Tai& t, const std::string& lang) : t(t), was(t.Language()) { t.Language(lang); }
    ~Speaking() { t.Language(was); }
  };
  //The words an explanation gives for one (in English now): to throw away, to discard => throw away, discard. aside: the rest it says
  static std::vector<std::string> Glossing(const Meant& m, std::set<std::string>& aside) {
    std::vector<std::string> out;
    std::string plain, in;
    int deep = 0;
    for (char c : m.text) {
      if (c == '(' || c == ')') { deep = std::max(0, deep + (c == '(' ? 1 : -1)); in += ' '; continue; }
      (deep ? in : plain) += c;
    }
    for (const char* x : {"i.e.", "e.g."}) { if (const size_t p = plain.find(x); p != std::string::npos) { in += " " + plain.substr(p + 4); plain = plain.substr(0, p); } }
    for (char& c : plain) { if (c == ';' || c == '/' || c == '.' || c == ':') { c = ','; } }
    std::stringstream ss(plain);
    for (std::string p; std::getline(ss, p, ',');) {
      std::vector<std::string> ws = Source1::Words(Lower(p));
      while (!ws.empty() && (lex.InRole("infinitive", ws[0]) || Gist::In(ws[0], CORE(determiner)) || Gist::In(ws[0], CORE(conjunction)))) { ws.erase(ws.begin()); }
      if (ws.size() == 3 && Gist::In(ws[1], CORE(conjunction))) {  //a ship or boat
        for (const std::string& w : {ws[0], ws[2]}) { AddNew(out, w); }
        continue;
      }
      std::string w;
      for (const std::string& x : ws) { w += Sep(w) + x; }
      if (w.size() > 1 && ws.size() <= 3 && !IsIn(w, out)) { out.push_back(w); } else { in += " " + p; }
    }
    for (const std::string& l : m.links) { in += " " + l; }
    for (const std::string& l : m.labels) { in += " " + l; }
    for (char& c : in) { if (std::ispunct((unsigned char)c) && c != '-') { c = ' '; } }
    for (const std::string& w : Source1::Words(Lower(in))) { if (Matters(w) && !IsIn(w, out)) { aside.insert(w); } }
    return out;
  }
  //Says something by itself: no the, of, that
  static bool Matters(const std::string& w) {
    return !Gist::In(w, CORE(determiner)) && !Gist::In(w, CORE(preposition)) && !Gist::In(w, CORE(conjunction)) && !lex.InRole("infinitive", w) && !lex.InRole("relative", w);
  }
  static char PosOf(uint32_t b) { return b == CORE(noun) ? 'n' : b == CORE(action) ? 'v' : b == CORE(adjective) ? 'a' : b == CORE(adverb) ? 'r' : 0; }
  //How much of words is said of concept n: its kinds, what its page says of it
  int Bears1(uint32_t n, const std::set<std::string>& words) {
    std::set<std::string> kinds;
    for (uint32_t a = tree.nodes[n].parent; a && a != CORE(thing) && tree.nodes[a].parent; a = tree.nodes[a].parent) { kinds.insert(Lower(tree.Name(a))); }
    int k = 0;
    for (const std::string& w : words) { for (const Analysis& a : lex.Analyze(w)) { if (kinds.contains(a.lemma)) { k++; break; } } }
    if (const Meant* m = MeaningOf(n)) { std::string s = m->text; for (const std::string& w : m->links) { s += " " + w; } k += Saying(s, words); }
    return k;
  }
  //The concept, a b, an explanation in English gives a word for; 0: none, it's described
  uint32_t Same(const Meant& m, uint32_t b, bool sure, bool dry, std::set<std::string>& in, bool& waits) {
    std::set<std::string> aside;
    std::vector<std::string> ws = Glossing(m, aside);
    const char pos = PosOf(b);
    if (ws.empty() && sure) {  //a hammer used for pounding, and it's the word for a hammer
      const std::string w = HeadOf(m);
      if (!w.empty()) { ws.push_back(w); aside.erase(w); }
    }
    if (!pos || ws.empty()) { return 0; }
    std::vector<uint32_t> order;
    std::map<uint32_t, int> votes;
    for (const std::string& w : ws) { std::string base; for (uint32_t k : Gist::Nodes(w, b, base)) { if (!votes.contains(k)) { order.push_back(k); } votes[k]++; } }
    uint32_t best = 0;
    int most = 0, round = 0;
    for (uint32_t k : order) { const int r = Bears1(k, aside), v = 2 * votes[k] + r; if (v > most) { most = v; best = k; round = r; } }
    if (best && (round || aside.empty())) { return best; }
    if (best) { return best; }
    for (const std::string& w : ws) {
      if (w.find(' ') != std::string::npos) { continue; }
      Use u;
      u.part = PartName(b);
      u.words = aside;
      const uint32_t n = Place(w, u, dry, in, waits);
      if (n || waits) { return waits ? 0 : n; }
    }
    return 0;
  }
  //A verb's types: what the source says it takes, else its English word's; and those it has with an object (gives someone something, that ...)
  static std::string TypesAs(const std::string& said, uint32_t n, uint32_t b) {
    if (b != CORE(action)) { return said; }
    std::string en;
    for (uint32_t s : tree.NodeSenses(n)) { if (tree.senses[s].lang == 0 && !tree.senses[s].types.empty()) { en = wtypes.Str(tree.senses[s].types); break; } }
    if (said.empty()) { return en.empty() ? "action.trans, action.intrans" : en; }
    if (en.contains("action.trans")) {  //as its English word takes them, those the source allows: to put a thing somewhere, seldom just to put it
      std::string both;
      for (const std::string& t : SplitTrim(en, ',')) {
        const std::string name = t.substr(0, t.find('@'));
        if ((name == "action.trans" || name == "action.intrans") && std::ranges::none_of(SplitTrim(said, ','), [&](const std::string& x) { return x.substr(0, x.find('@')) == name; })) { continue; }
        both += Sep(both, ", ") + t;
      }
      if (both.contains("action.trans")) { return both; }
    }
    std::string out = said;
    if (said.contains("action.trans")) { for (const char* t : {"action.dative", "action.sent"}) { if (en.contains(t)) { out += std::string(", ") + t; } } }
    return out;
  }
  //word is lang's word for n, as m says (its entry's; gender: said elsewhere)
  uint32_t Foreigned(const Source1& s, const std::string& word, uint32_t n, uint32_t b, const std::string& types, const Meant& m, const std::string& lang) {
    const int lg = tree.LangId(lang);
    const uint32_t x = tree.AddSynonym(word, n, types, err, lg);
    if (!x) { err.clear(); return n; }  //it was
    if (b == CORE(noun) && m.gender == tree.Name(CORE(feminine))) { tree.senses[x].gram = CORE(feminine); }
    for (const std::string& l : m.labels) { const std::string r = s.LabelOf(l, lang); if (r == "casual" || r == "formal" || r == "rude") { std::string no; tree.senses[x].reg = tree.Find(r, no); } }
    //if (b == CORE(noun) && !m.plural.empty()) { Speaking in(*this, lang); lex.TellForm(Lower(m.plural), word + " PLURAL", true); }
    std::string t = lang + ":" + s.name + ":" + word + ":" + (m.full ? "full" : "") + ":" + (b == CORE(noun) ? Lower(m.plural) : "");
    std::ranges::replace(t, ' ', '_');
    Prop& p = tree.nodes[n].props["foreign"];
    if (!p.Has(t)) { p.words.push_back(t); }
    Speaking in(*this, lang);
    Retell(t);
    return n;
  }
  //What a source said of a foreign word, kept with its concept (foreign): LANGUAGE:SOURCE:WORD:full:PLURAL, told to the lexicon, which forgets
  static std::vector<std::string> Parts5(const std::string& t) {
    std::vector<std::string> v;
    std::stringstream ss(t);
    for (std::string x; std::getline(ss, x, ':');) { std::ranges::replace(x, '_', ' '); v.push_back(x); }
    v.resize(5);
    return v;
  }
  void Retell(const std::string& t) {
    const std::vector<std::string> v = Parts5(t);
    if (v[3] == "full") { lex.full[v[0]].insert(Lower(v[2])); }
    if (!v[4].empty()) { lex.TellForm(v[4], Lower(v[2]) + " PLURAL", true); }
  }
  std::set<std::pair<std::string, uint64_t>> retold;  //languages told, of which tree
  void Retold() {
    if (!language || !retold.insert({Language(), tree.gen.v}).second) { return; }
    for (const Node& n : tree.nodes) {
      if (const auto p = n.props.find("foreign"); n.live && p != n.props.end()) { for (const std::string& t : p->second.words) { if (t.starts_with(Language() + ":")) { Retell(t); } } }
    }
  }
  //Where word, of the language spoken now, goes; as Place, which it's for
  uint32_t Foreign(const std::string& word, const Use& use, bool dry, std::set<std::string>& in, bool& waits) {
    const std::string lang = Language(), key = lang + ":" + word;
    if (in.contains(key) || in.size() >= DEPTH || unwanted.contains(word)) { return 0; }
    const Source1* src = nullptr;
    const Entry* e = nullptr;
    for (Source1* s : WordSources()) { if (const Entry* k = Kept(*s, word); k && (!e || !e->there)) { e = k; src = s; } }
    if (!e && !Reachable()) {  //cochons, when no one can be asked of it: cochon's is kept
      for (const auto& [stem, f] : lex.Unending(word)) { if (const Entry* k = stem != word && stem.size() > 1 ? Have(stem) : nullptr; k && k->there) { if (const uint32_t n = Foreign(stem, use, dry, in, waits); n || waits) { return n; } } }
    }
    if (!e) { waits |= wanted.contains(word) || Want(word); return 0; }
    in.insert(key);
    struct Out { std::set<std::string>& in; const std::string& w; ~Out() { in.erase(w); } } out{in, key};
    if (!e->there) { return 0; }
    const Entry got = *e;  //others are looked up meanwhile
    const uint32_t part = PartNode(use.part);
    const auto is = [&](const Meant& m, const char* what) { return std::ranges::any_of(m.labels, [&](const std::string& l) { return src->LabelOf(l, lang) == what; }); };
    for (int pass = 0; pass < (part ? 2 : 1); pass++) {  //as it was used, then as anything: a guess at an unknown word's class may be wrong
      std::vector<size_t> ms;
      for (size_t i = 0; i < got.means.size() && ms.size() < TRIED; i++) {
        const Meant& m = got.means[i];
        const uint32_t b = PartNode(m.part);
        if (m.lang == lang && b && m.whole && (!part || (b == part) == !pass) && !is(m, "apart")) { ms.push_back(i); }
      }
      uint32_t n = 0;
      for (size_t i : ms) {  //a form of another, or another way to write it
        const Meant& m = got.means[i];
        const std::string of = Lower(m.of);
        if (of.empty() || of == word || (!part && !m.forms.empty() && Own(got, PartNode(m.part)))) { continue; }
        const uint32_t b = PartNode(m.part);
        uint32_t k = 0;
        for (uint32_t s : tree.WordSenses(of, language)) { if (tree.BranchNode(tree.senses[s].node) == b) { k = tree.senses[s].node; break; } }
        Use u = use;
        u.part = PartName(b);
        if (!k) { k = Foreign(of, u, dry, in, waits); }
        if (waits) { return 0; }
        if (!k) { continue; }
        if (!dry && m.forms.empty()) { Foreigned(*src, word, k, b, TypesAs(TypesOf(*src, m, b), k, b), m, lang); }
        if (!dry && std::ranges::none_of(lex.Analyze(word), [&](const Analysis& a) { return a.lemma == of; })) {  //not by its ending
          for (const std::string& f : m.forms) { lex.TellForm(word, of + " " + (b == CORE(adjective) && f == "PLURAL" ? "ADJ/p" : f), true); }
        }
        if (!n) { n = k; }
      }
      if (n && part) { return n; }
      const uint32_t formed1 = n;  //not known how it's used: a word of its own too (lit: reads, a bed)
      n = 0;
      Speaking english(*this, "en");
      struct Way { int at; size_t i; bool sure, fits; };
      std::vector<Way> ways;
      for (size_t i : ms) {
        const Meant& m = got.means[i];
        if (!m.of.empty()) { continue; }
        const bool sure = Confirmed(m, word, lang, waits);
        ways.push_back({is(m, "old") ? 4 : TypesOf(*src, m, PartNode(m.part)).contains(".pre") ? 3 : sure ? 0 : Shares(*src, m, use) ? 1 : 2, i, sure, true});
      }
      if (waits) { return 0; }
      std::ranges::stable_sort(ways, [](const Way& a, const Way& b) { return a.at < b.at; });
      std::vector<std::pair<const Way*, uint32_t>> to;  //concepts its words name
      for (Way& w : ways) {
        const Meant& m = got.means[w.i];
        const uint32_t b = PartNode(m.part), k = Same(m, b, w.sure, true, in, waits);
        if (waits) { return 0; }
        if (!k) { continue; }
        w.fits = FitsUse(k, b, use, TypesOf(*src, m, b));
        to.push_back({&w, k});
      }
      //What's said both ways first, then what fits how it was used, then a word for it at all
      std::ranges::stable_sort(to, [](const auto& a, const auto& b) { return std::tuple(std::max(a.first->at, 2), !a.first->sure, !a.first->fits) < std::tuple(std::max(b.first->at, 2), !b.first->sure, !b.first->fits); });
      if (!to.empty() && dry) { return to[0].second; }
      int had = 0;
      for (const auto& [w, _] : to) {  //the others it surely means too (avocat: a lawyer, an avocado): what's said with it tells which
        if (had && (!w->sure || w->at == 4 || had >= MEANT)) { continue; }
        const Meant& m = got.means[w->i];
        const uint32_t b = PartNode(m.part), k = Same(m, b, w->sure, false, in, waits);
        if (!k) { continue; }
        std::string types = TypesAs(TypesOf(*src, m, b), k, b);
        if (had) { types = Lesser(types); }
        Foreigned(*src, word, k, b, types, m, lang);
        learntOf = true;
        if (!had++) { n = k; }
      }
      if (n) { return n; }
      for (const Way& w : ways) {  //no word of English's: placed by what it's said to be
        const Meant& m = got.means[w.i];
        const uint32_t b = PartNode(m.part);
        const std::string types = TypesOf(*src, m, b);
        Gist h;
        const uint32_t up = Where(*src, m, word, b, h, dry, in, waits);
        if (waits) { return 0; }
        if (!up || !FitsUse(up, b, use, types)) { continue; }
        if (dry) { return up; }
        std::string no;
        n = tree.AddNode(word, up, TypeList{}, "", no);
        if (!n) { continue; }
        std::string from = src->name;
        std::ranges::replace(from, ' ', '_');
        tree.nodes[n].props["from"].words = {from, word, std::to_string(w.i + 1)};
        learntOf = true;
        return Foreigned(*src, word, n, b, TypesAs(types, n, b), m, lang);
      }
      if (formed1) { return formed1; }
    }
    return 0;
  }
  static constexpr int MEANT = 4;  //meanings of a foreign word learned at once
  /* types, each counted less: a meaning after the first, taken when what it's said with asks for it. At 0.3 a lawyer eats a lawyer
     (avocat), at 0.4 a red shirt is a folder (chemise: a book has been heard to be red, a garment hasn't) */
  static std::string Lesser(const std::string& types) {
    std::string out;
    std::stringstream ss(types);
    for (std::string t; std::getline(ss, t, ',');) { t = Source1::Trim(t.substr(0, t.find('@'))); out += Sep(out, ", ") + t + "@0.35"; }
    return out;
  }
  //The words of our other languages w's entry gives (in English now), its page of more, or those of what it's another way to write (neighbor: neighbour)
  std::vector<Rendered> RendersOf(const std::string& w, bool& waits, int deep = 0) {
    std::vector<Rendered> out;
    const Entry* e = Have(w);
    if (!e) { waits |= wanted.contains(w) || (Reachable() && Want(w)); return out; }
    if (!e->there) { return out; }
    out = e->renders;
    std::string of;
    for (const Meant& m : e->means) { if (of.empty() && m.lang == "en" && m.forms.empty()) { of = m.of; } }
    if (const std::string more = e->more; !more.empty()) {
      if (const Entry* x = Have(more)) { out.insert(out.end(), x->renders.begin(), x->renders.end()); }
      else if (Reachable() && !unanswered.contains(more)) { wanted.insert(more); waits = true; }
    }
    if (out.empty() && !of.empty() && of != w && !deep) { return RendersOf(of, waits, 1); }
    return out;
  }
  //Is w a word for concept n: the tree's?
  bool Called1(uint32_t n, const std::string& w) {
    for (uint32_t s : tree.WordSenses(w, 0)) { if (tree.senses[s].node == n) { return true; } }
    return false;
  }
  //The word a description turns on: a hammer used for pounding
  static std::string HeadOf(const Meant& m) { const Gist h = Gist::Of(m.text, PartNode(m.part), {}); return Lower(h.node ? h.word : h.lacks); }
  //Do the entries of the English words m gives say word is lang's for one of them? A hammer used for pounding: hammer's says marteau. waits: they're being looked up
  bool Confirmed(const Meant& m, const std::string& word, const std::string& lang, bool& waits) {
    std::set<std::string> aside;
    std::vector<std::string> ws = Glossing(m, aside);
    if (ws.empty()) { if (const std::string w = HeadOf(m); w.size() > 1) { ws.push_back(w); } }
    if (ws.size() > 3) { ws.resize(3); }
    bool sure = false;
    for (const std::string& w : ws) {
      for (const Rendered& r : RendersOf(w, waits)) { sure |= r.lang == lang && PartNode(r.part) == PartNode(m.part) && Lower(r.word) == word; }
    }
    return sure;
  }
  //Can a source of words be asked now?
  bool Reachable() { return online && !noNetwork && std::ranges::any_of(WordSources(), [&](Source1* s) { return quiet[s->name] <= clock(); }); }
  static constexpr int RENDERED = 6;  //words of another language compared for one concept
  //A word of language to for n, found and kept: is there one? waits: it's being looked up
  bool Render(uint32_t n, const std::string& to, bool& waits) {
    Hold whole;
    const int lg = tree.LangId(to);
    if (tree.WordFor(n, lg)) { return true; }
    const uint32_t b = tree.BranchNode(n), es = tree.WordFor(n, 0);
    if (!PosOf(b) || !es) { return false; }
    Speaking english(*this, "en");
    const std::string w = Lower(tree.Spell(es));
    const auto page = [&](const std::string& x) -> const Entry* {
      if (const Entry* e = Have(x)) { return e->there ? e : nullptr; }
      waits |= wanted.contains(x) || Want(x);
      return nullptr;
    };
    const std::vector<Rendered> rs = RendersOf(w, waits);
    if (waits) { return false; }
    struct Choice1 { int bears; const Rendered* r; const Meant* m = nullptr; };
    std::vector<Choice1> some;
    for (const Rendered& r : rs) {
      if (r.lang != to || PartNode(r.part) != b) { continue; }
      std::string s = r.sense;
      for (char& c : s) { if (std::ispunct((unsigned char)c) && c != '-') { c = ' '; } }
      std::set<std::string> said;
      int bears = 0;
      for (const std::string& x : Source1::Words(Lower(s))) { if (Matters(x) && said.insert(x).second && x != w && Called1(n, x)) { bears += 2; } }  //plane: airplane
      bears = std::min(bears + Bears1(n, said), 3);
      const auto had = std::ranges::find_if(some, [&](const Choice1& x) { return x.r->word == r.word; });
      if (had == some.end()) { some.push_back({bears, &r}); } else { had->bears = std::max(had->bears, bears); }
    }
    std::ranges::stable_sort(some, [](const Choice1& a, const Choice1& b) { return a.bears > b.bears; });
    if (some.size() > RENDERED) { some.resize(RENDERED); }
    for (const Choice1& x : some) { page(x.r->word); }
    if (waits) { return false; }
    for (Choice1& c : some) {  //its own entry says it means that
      const Entry* x = Have(c.r->word);
      if (!x || !x->there) { continue; }
      for (const Meant& m : x->means) {
        std::set<std::string> aside;
        if (m.lang != to || PartNode(m.part) != b || !m.of.empty()) { continue; }
        std::vector<std::string> ws = Glossing(m, aside);
        if (ws.empty()) { ws.push_back(HeadOf(m)); }
        if (std::ranges::none_of(ws, [&](const std::string& y) { return y == w || Called1(n, y); })) { continue; }
        c.m = &m;
        c.bears += 2;
        break;
      }
    }
    std::ranges::stable_sort(some, [](const Choice1& a, const Choice1& b) { return a.bears > b.bears; });
    const auto pick = std::ranges::find_if(some, [&](const Choice1& c) { return Have(c.r->word) && Have(c.r->word)->there; });  //nothing bearing on any: the first (cake: gâteau, which its entry calls a sponge cake)
    if (pick == some.end()) { return false; }
    const Source1& src = Sources().at(Have(pick->r->word)->source);
    Meant m = pick->m ? *pick->m : Meant();
    if (m.gender.empty()) { m.gender = pick->r->gender; }
    const std::string word = pick->r->word;
    Foreigned(src, word, n, b, TypesAs(TypesOf(src, m, b), n, b), m, to);
    return true;
  }
  //Words of language to for what t says that has none there. false: some are being looked up
  bool Rendering(uint32_t t, const std::string& to) {
    std::vector<uint32_t> ns;
    Context::Concepts(t, ns);
    bool waits = false;
    for (uint32_t n : ns) {
      if (tree.WordFor(n, tree.LangId(to))) { continue; }
      bool w = false;
      if (!Render(n, to, w) && (!w || !Reachable())) { if (const uint32_t s = tree.WordFor(n, 0)) { Speaking english(*this, "en"); FromGlossary(Lower(tree.Spell(s)), to); } }
      waits |= w;
    }
    return !waits;
  }
  /* GETTING A MEANING. One word, as used once: its entry, and its meanings from the likeliest down. Each step moves the numbers beside them */
  struct Choosing {
    Source1& src;
    const Entry got;  //a copy: others are looked up meanwhile
    const std::string& word;
    const Use& use;
    bool dry;
    std::set<std::string>& in;
    bool& waits;
    uint32_t part = 0;  //the part of speech it's used as, 0 can't tell
    Use at;  //use, and what its entry tells of it
    std::vector<std::pair<float, size_t>> order;  //the order they're tried in: how unlikely, which
    std::set<size_t> misfits;  //no kind of what the verb it was said with is known to take: that costs, but if nothing else goes there, it was said all the same
    std::map<size_t, std::string> whys;
    std::map<size_t, int> had;  //its place
    std::map<size_t, float> clue;  //how far what was said speaks for it
    std::set<size_t> situated;     //those whose situation is what's talked about
    std::vector<std::string> notes;
    std::string* Why(size_t i) { return dry ? nullptr : &whys[i]; }
    void Sort() { std::ranges::stable_sort(order, [](const auto& a, const auto& b) { return a.first < b.first; }); }
    //Does a definition use the word itself? The iris of the eye
    bool SaysItself(size_t i) const { const std::vector<std::string> ways = Gist::Ways(got.means[i].text); 
      const auto says = [&](const std::string& way) { return std::ranges::any_of(Gist::Words(way, false), [&](const std::string& w) { return Lower(w) == word; }); };
      if (ways.empty() || says(ways[0])) { return !ways.empty(); }
      const Gist g = Gist::Of(ways[0], CORE(noun));  //one whose grace suggests a swan: the first part says no kind of thing (but a necktie; a tie)
      return (!g.node || g.node == CORE(thing) || g.node == CORE(person)) && g.lacks.empty() && std::ranges::any_of(ways, says);
    }
    static inline bool tellDry = false;  //what was weighed though nothing came of it, too (-why-meant)
    void Note(size_t i, float cost, const std::string& what) {
      if (dry && !tellDry) { return; }
      char w[32];
      std::snprintf(w, sizeof w, "%+.1f", -cost);
      notes.push_back(std::to_string(i + 1) + " (" + w + (whys[i].empty() ? "" : ": " + whys[i]) + ") " + got.means[i].text + " -> " + what);
    }
  };
  //Where word goes (dry), or put there: its concept, 0 if nowhere. in: words on the way here. waits: something it needs is being looked up
  uint32_t Place(const std::string& word, const Use& use, bool dry, std::set<std::string>& in, bool& waits) {
    if (language) { return Foreign(word, use, dry, in, waits); }
    if (in.size() >= DEPTH + formed || formed > DEPTH || in.contains(word) || unwanted.contains(word)) { return 0; }
    if (!use.of.empty() && !use.topical) { return Place(word, WithTopics(word, use), dry, in, waits); }
    const uint32_t part = use.before ? 0 : PartNode(use.part);
    Source1* src = nullptr;
    const Entry* e = PageOf(word, src);
    if (!e && use.of.empty()) { if (const uint32_t n = PlaceByStemsPage(word, use, part, dry, in, waits); n || waits) { return n; } }
    if (!e) { waits |= (noAsking && (wanted.contains(word) || Reachable())) || wanted.contains(word) || Want(word); return 0; }  //by what's kept only, it can't be told yet
    if (e->there && !FromTerms(word, use, waits)) { return 0; }
    in.insert(word);
    struct Out { std::set<std::string>& in; const std::string& w; ~Out() { in.erase(w); } } out{in, word};
    if (!e->there) { return in.size() == 1 ? PlaceByStem(word, use, dry, in, waits) : 0; }
    Choosing c{*src, *e, word, use, dry, in, waits, part, use};
    c.at.itself = word;
    if (const uint32_t n = PlaceAsForm(c); n || waits) { return n; }
    WeighMeanings(c);  //by fit, clues, and how common each is (Weighed)
    LimitByFundamental(c);
    LimitByItself(c);
    LimitBySorts(c);
    c.Sort();
    if (!LimitByWorkingOut(c)) { return 0; }
    LimitByItself(c);  //(worked out, they've been weighed again)
    c.Sort();
    LimitBySprung(c);
    PreferBetter(c);
    if (!LimitBySynonyms(c)) { return 0; }
    if (c.order.size() > TRIED) { c.order.resize(TRIED); }
    const uint32_t n = PlaceLikeliest(c);
    if (dry && Choosing::tellDry && !c.notes.empty()) { weighed[word] = c.notes; }
    if (!n && (!dry || !weighed.contains(word)) && (weighed.contains(word) || weighed.size() < WEIGHED_MAX)) { weighed[word] = c.notes, weighed[word].push_back(waits ? "waiting for a word of it" : "none fits"); }
    return n;
  }
  /******************** BY WHAT'S SAID WITH IT ***********************/
  /* A word may mean something its page only shows by what it lists as said with it: nothing there says what the smack is that Bob talks, but talk smack is
     listed, and its page says it's making insulting comments. So a smack is an insult, or insulting comments: what the phrase means, without what its other word
     already says (Abstracted). That's one more meaning of the word, had from that phrase (Meant.from), of the origin it's listed under, weighed like the rest,
     and far likelier where it's said with that word (TERM_W). Kept with the word, it's then a meaning anywhere: Ann is tired of his smack.
       When it's looked for: a listed phrase's other word is in the sentence (talk), or a doing of the same kind is (yell)
       PROBLEM: a phrase that means something else altogether (kick the bucket) says nothing of its words, and is still read by them
       PROBLEM: most pages it starts with were written before this, and list nothing: there, only a phrase it has the page of already is thought of */
  static constexpr float TERM_W = 3;
  static constexpr size_t BESIDE = 4;  //how near its other word is, where the page doesn't list them: talks a lot of smack
  static std::string OtherOf(const std::string& phrase, const std::string& word) { const size_t sp = phrase.find(' '); const std::string a = phrase.substr(0, sp), b = sp == std::string::npos ? "" : phrase.substr(sp + 1); return a == word ? b : a; }
  static uint32_t DoingOfWord(const std::string& w) { for (uint32_t s : tree.WordSenses(w, 0)) { if (const uint32_t n = tree.senses[s].node; IsAction(n)) { return n; } } return 0; }
  //Is phrase word y in sentence sen, or a doing of its kind?
  static bool SaidThere(const std::string& y, const std::vector<std::string>& sen) {
    const uint32_t v = DoingOfWord(y), up = v ? tree.nodes[v].parent : 0;
    for (const std::string& w : sen) {
      if (Lower(w) == y || lex.MadeFrom(Lower(w), y, true)) { return true; }  //a talker
      for (const Analysis& a : lex.Analyze(Lower(w))) {
        if (a.lemma == y) { return true; }
        const uint32_t n = up && up != CORE(doing) && up != CORE(action) && a.need == "verb" ? DoingOfWord(a.lemma) : 0;
        if (n && n != CORE(asking) && (n == up || tree.nodes[n].parent == up)) { return true; }
      }
    }
    return false;
  }
  /* What's left of what a phrase means without its other word: to talk smack, to make insulting comments about someone: insulting comments; to talk turkey, to
     talk plainly: plain speech; to speak in a belittling manner: belittling speech. Worked out while its whole text is there, and kept (Meant.says). "": nothing */
  std::string Abstracted(const Meant& m, const std::string& phrase) {
    if (!m.says.empty()) { return m.says; }
    std::string other;  //to talk trash, of talk smack: only another such saying, if it says nothing more
    const uint32_t b = PartNode(m.part);
    for (const std::string& way : Gist::Ways(m.text)) {
      const std::vector<std::string> ws = Gist::Words(way, false);
      std::vector<std::string> np;
      size_t i = 0;
      if (b == CORE(action)) {  //after its doing; what's of or about someone is no part of it
        if (i < ws.size() && lex.InRole("infinitive", Lower(ws[i]))) { i++; }
        while (i < ws.size() && !Quality1(ws[i]).empty()) { i++; }
        while (i + 2 < ws.size() && Gist::Joins(ws[i + 1])) { i += 2; }
        if (i + 2 == ws.size() && IsIn(Lower(ws[i]), Source1::Words(phrase))) { if (other.empty()) { other = Lower(ws[i + 1]); } continue; }
        i++;
      }
      std::string how;  //in a belittling manner, else plainly: how it's done
      for (size_t k = 0; b == CORE(action) && k + 2 < ws.size() && how.empty(); k++) {
        if (!Gist::In(ws[k], CORE(preposition)) || !Gist::In(ws[k + 1], CORE(determiner))) { continue; }
        size_t e = k + 2;
        while (e < ws.size() && !lex.InRole("definition-manner", Lower(ws[e])) && !Gist::In(ws[e], CORE(preposition))) { e++; }
        if (e < ws.size() && e > k + 2 && lex.InRole("definition-manner", Lower(ws[e]))) { how = Lower(ws[k + 2]); }
      }
      for (size_t k = 0; b == CORE(action) && k < ws.size() && how.empty(); k++) { how = Quality1(ws[k]); }
      for (; i < ws.size(); i++) {
        const std::string w = Lower(ws[i]);
        if (ws[i] == "," || Gist::In(w, CORE(preposition)) || Gist::In(w, CORE(conjunction)) || Gist::In(w, CORE(adverb)) || !Quality1(w).empty()) { if (!np.empty() || b == CORE(action)) { break; } continue; }
        if (Gist::In(w, CORE(determiner)) || Gist::In(w, CORE(pronoun)) || w.ends_with("'s")) { continue; }
        np.push_back(w);
      }
      if (np.empty() && !how.empty()) { np = {how, lex.RoleWord("definition-said")}; }
      if (!np.empty()) { return Page::Joined(np); }
    }
    return other;
  }
  //Insulting comments: an insult, where that's what someone insulting makes. Else ""
  std::string TwinOf(const std::string& said) {
    const std::string first = said.substr(0, said.find(' '));
    if (first == said) { return ""; }
    for (const auto& [stem, f] : lex.Unending(first)) {
      if (stem == first || !first.starts_with(stem.substr(0, stem.size() - 1))) { continue; }
      const Entry* e = Have(stem);
      if (DoingOfWord(stem) && (std::ranges::any_of(tree.WordSenses(stem, 0), [](uint32_t s) { return IsNoun(tree.senses[s].node); }) || (e && e->there && Own(*e, CORE(noun))))) { return stem; }
    }
    return "";
  }
  //Boastfully: boastful, where that's a word; insulting, in an insulting way. Else ""
  std::string Quality1(const std::string& w0) {
    const std::string w = Lower(w0);
    if (!w.ends_with("ly") || w.size() < 5) { return ""; }
    for (const std::string& s : {w.substr(0, w.size() - 2), w.substr(0, w.size() - 3) + "y", w.substr(0, w.size() - 1) + "e"}) {
      const Entry* e = Have(s);
      if (Gist::In(s, CORE(adjective)) || (e && e->there && Own(*e, CORE(adjective)))) { return s; }
    }
    if (w.size() > 6 && tree.WordSenses(w, 0).empty() && !Have(w)) { return w.substr(0, w.size() - 2); }  //untruthfully: not met, but it can hardly be anything else
    return "";
  }
  //Takes what the phrases said here say word is into its page. False: one's being looked up
  bool FromTerms(const std::string& word, const Use& use, bool& waits) {
    if (!use.of.empty() || use.sen.empty() || language || PartNode(use.part) == CORE(action)) { return true; }
    Entry* e = nullptr;
    for (Source1* s : WordSources()) { if (Entry* k = Kept(*s, word); k && k->there) { e = k; break; } }
    if (!e) { return true; }
    std::vector<SaidWith> terms = e->terms;
    for (size_t i = 0; i < use.sen.size(); i++) {  //those its page doesn't list (the pages it starts with list none) but that have a page here
      if (std::ranges::none_of(lex.Analyze(Lower(use.sen[i])), [&](const Analysis& a) { return Lower(use.sen[i]) == word || a.lemma == word; })) { continue; }
      for (size_t j = i < BESIDE ? 0 : i - BESIDE; j < std::min(use.sen.size(), i + BESIDE + 1); j++) {
        for (const Analysis& a : j == i ? std::vector<Analysis>() : lex.Analyze(Lower(use.sen[j]))) {
          if (a.need != "verb" || !DoingOfWord(a.lemma)) { continue; }
          for (const std::string& x : {a.lemma + " " + word, word + " " + a.lemma}) {
            if (std::ranges::any_of(terms, [&](const SaidWith& o) { return o.text == x; })) { continue; }
            if (const Entry* q = Have(x); q && q->there) { terms.push_back({x, -1}); }
          }
        }
      }
    }
    bool asked = false;
    for (const SaidWith& t : terms) {
      if (std::ranges::any_of(e->means, [&](const Meant& m) { return m.from == t.text; })) { continue; }
      const std::string y = OtherOf(t.text, word);
      if (!DoingOfWord(y) || !SaidThere(y, use.sen)) { continue; }
      const Entry* p = Have(t.text);
      if (!p) { if (!noAsking && Want(t.text)) { asked = waits = true; } continue; }
      for (const Meant& m : std::vector<Meant>(p->there ? p->means : std::vector<Meant>())) {
        if (m.lang != "en" || !m.forms.empty() || !m.of.empty() || (PartNode(m.part) != CORE(noun) && PartNode(m.part) != CORE(action))) { continue; }
        Meant x;
        x.lang = m.lang, x.part = "noun", x.origin = t.origin >= 0 ? t.origin : e->means.empty() ? 0 : e->means[0].origin, x.labels = m.labels, x.last = m.last, x.from = t.text;
        x.text = Abstracted(m, t.text);
        std::string twin = TwinOf(x.text);
        for (const Meant& o : std::vector<Meant>(p->means)) {  //talk trash: as talk smack is
          for (const std::string& w : o.alike) {
            const Entry* q = twin.empty() && w != t.text && (w.starts_with(y + " ") || w.ends_with(" " + y)) ? Have(w) : nullptr;
            if (!q || !q->there) { continue; }
            for (const Meant& o2 : std::vector<Meant>(q->means)) { if (const std::string is = Abstracted(o2, w); twin.empty() && !is.empty()) { if (const std::string tw = TwinOf(is); !tw.empty()) { twin = tw, x.text = is; } } }
          }
        }
        if (!twin.empty()) { x.text = twin + "; " + x.text; }
        if (x.text.empty() || std::ranges::any_of(e->means, [&](const Meant& o) { return !o.from.empty() && o.text == x.text; })) { continue; }
        for (const std::string& w : Telling(m, word)) { x.links.push_back(w); }
        e->means.push_back(x);
        for (Source1* s : WordSources()) { if (s->name == e->source) { unkept.insert(s->name + "/" + word); } }
        break;
      }
    }
    return !asked;
  }
  const Entry* PageOf(const std::string& word, Source1*& src) {
    const Entry* e = nullptr;
    for (Source1* s : WordSources()) { if (const Entry* k = Kept(*s, word); k && (!e || !e->there)) { e = k; src = s; } }
    return e;
  }
  //A steak, a cut: its entry's about cuts of meat, so what's had of meat, not what's done
  Use WithTopics(const std::string& word, const Use& use) {
    Use u = use;
    u.topical = true;
    if (const Entry* o = Have(use.of)) { for (const std::string& t : o->topics) { for (const std::string& x : Gist::Words(Lower(t), false)) { const std::string l = Singular(x); if (l != word && Matters(l)) { u.words.insert(l); } } } }
    for (const std::string& x : use.words) {  //a cut of beef: beef is a meat, and one of cut's meanings is a slice of meat
      const Entry* o = x == word ? nullptr : Have(x);
      if (!o || !o->there) { continue; }
      const auto m = std::ranges::find_if(o->means, [&](const Meant& m) { return Means1(m, CORE(noun)); });
      if (m == o->means.end()) { continue; }
      for (size_t i = 0; i < m->over.size() && i < 2; i++) { if (m->over[i] != word && Matters(m->over[i])) { u.words.insert(m->over[i]); } }
    }
    return u;
  }
  //Is m a meaning of its own, as part of speech b, and not a form of another word?
  bool Means1(const Meant& m, uint32_t b) const { return m.lang == Language() && PartNode(m.part) == b && m.forms.empty(); }
  std::string Singular(const std::string& w) {
    std::string l = w;
    for (const auto& [stem, f] : lex.Unending(w)) { if (f == "PLURAL" && KnownWord(stem)) { l = stem; } }
    return l;
  }
  //Plants: plant's own page will do, rather than ask for the form's
  uint32_t PlaceByStemsPage(const std::string& word, const Use& use, uint32_t part, bool dry, std::set<std::string>& in, bool& waits) {
    for (const auto& [stem, f] : lex.Unending(word)) {
      const uint32_t b = f.starts_with("PLURAL") ? CORE(noun) : CORE(action);
      if (stem == word || in.contains(stem) || (part && part != b)) { continue; }
      const Entry* k = nullptr;
      for (Source1* s : WordSources()) { if (const Entry* x = Kept(*s, stem); x && x->there) { k = x; } }
      if (!k || std::ranges::none_of(k->means, [&](const Meant& m) { return Means1(m, b); })) { continue; }
      if (const uint32_t n = Place(stem, use, dry, in, waits); n || waits) { return n; }
    }
    return 0;
  }
  //There's no entry for it. Cwtched: cwtch
  uint32_t PlaceByStem(const std::string& word, const Use& use, bool dry, std::set<std::string>& in, bool& waits) {
    for (const auto& [stem, f] : lex.Unending(word)) { if (stem != word && stem.size() > 2) { if (uint32_t n = Place(stem, use, dry, in, waits); n || waits) { return n; } } }
    return 0;
  }
  //A form of another word: that one's
  uint32_t PlaceAsForm(Choosing& c) {
    const uint32_t part = c.part;
    uint32_t n = 0;
    for (const Meant& m : c.got.means) {
      if (m.lang != Language() || m.of.empty() || m.forms.empty() || m.of == c.word || c.src.Labelled(m, "old")) { continue; }
      Use u;
      u.part = m.forms[0] == "PLURAL" ? "noun" : m.forms[0] == "COMPARATIVE" || m.forms[0] == "SUPERLATIVE" ? "adjective" : "action";
      const uint32_t b = PartNode(u.part);
      if (!c.use.of.empty() && part && part == b && Own(c.got, part)) { continue; }  //to wound: not what wind did; a means of transport: no mean
      if (part && b != part && !(part == CORE(adjective) && u.part == "action" && !Own(c.got, part))) { continue; }  //yeeted: a participle, but married: an adjective of its own
      if (c.use.before && u.part == "action" && Own(c.got, CORE(adjective))) { continue; }  //a wicked troll: no one wicked it
      if (b == part) { u = c.use; }
      std::string base;
      const std::vector<uint32_t> known = Gist::Nodes(m.of, PartNode(u.part), base);
      if (known.empty() && !m.labels.empty() && Own(c.got, PartNode(u.part))) { continue; }  //sheep: humorously the plural of shoop, but a word of its own
      formed++;  //divisions: no farther from the word than division
      const uint32_t of = !known.empty() ? known[0] : Place(m.of, u, c.dry, c.in, c.waits);
      formed--;
      if (!of) { continue; }
      if (!c.dry) { for (const std::string& f : m.forms) { lex.TellForm(c.word, Lower(m.of) + " " + f, false); } }  //known still when another language has been spoken
      if (!n) { n = of; }
    }
    return n;
  }
  //Which of its origins have a meaning of a kind wanted there (pork: a pig's meat, where a pig may be)
  void NoteSisters(Choosing& c) {
    if (c.at.wants.empty()) { return; }
    for (const Meant& m : c.got.means) {
      if (m.lang != Language() || PartNode(m.part) != CORE(noun) || c.src.Labelled(m, "old") || c.src.Slang(m)) { continue; }
      const uint32_t k = KindSaid(m, CORE(noun));
      if (!k || k == CORE(thing) || !std::ranges::all_of(c.at.wants, [&](const std::vector<uint32_t>& w) { return std::ranges::any_of(w, [&](uint32_t n) { return tree.Is(k, n); }); })) { continue; }
      std::set<std::string>& s = c.at.sisters[m.origin];
      s.merge(Turns(m.text));
      s.insert(m.links.begin(), m.links.end());
    }
  }
  //May meaning m be the one at all: this language, this part of speech, all of it understood; and no definition means what a word no longer does
  bool MayMean(const Choosing& c, const Meant& m) const {
    const uint32_t b = PartNode(m.part);
    return m.lang == Language() && b && (!c.part || b == c.part) && (!c.use.before || b == CORE(noun) || b == CORE(adjective)) && m.forms.empty() && (c.use.of.empty() || !c.src.Labelled(m, "old")) && m.whole;
  }
  //Each weighed by itself (Weighed), its place counted within its origin: another origin's first meaning isn't after all of the first's (tears
  //cried, after tears torn). What part of speech isn't known: as the entry has them all
  std::map<int, uint32_t> knownAs;  //the word's meanings it has a concept of, by place on its page (WhichOne)
  //Is it an animal, by its definition or that of what it is: a horse, a mammal?
  bool Bodied(const Meant& m) {
    if (const uint32_t k = KindSaid(m, CORE(noun))) { return tree.Is(k, CORE(animal)); }
    for (const std::string& text : Defined1(m.text)) {
      for (const std::string& w : Source1::Words(Plainly(text.substr(0, text.find(" |"))))) {
        if (std::ranges::any_of(tree.WordSenses(Lower(w), 0), [](uint32_t s) { return tree.Is(tree.senses[s].node, CORE(animal)); })) { return true; }
      }
    }
    return false;
  }
  //What the meaning that the ith is a sort of is: in gymnastics, a piece of equipment: equipment. Only when what it has is asked (LimitByBody)
  uint32_t Over(const Choosing& c, size_t i) {
    const std::vector<Meant>& ms = c.got.means;
    if (c.at.has.empty() || ms[i].deep < 2) { return 0; }
    for (size_t j = i, deep = ms[i].deep; j-- > 0 && deep > 1;) {
      if (ms[j].part != ms[i].part || ms[j].deep >= deep) { continue; }
      if (const uint32_t k = KindSaid(ms[j], PartNode(ms[j].part))) { return k; }
      deep = ms[j].deep;
    }
    return 0;
  }
  void WeighMeanings(Choosing& c) {
    struct Placed1 { int seen = 0, last = 0, origins = 0; };
    std::map<uint32_t, Placed1> places;
    NoteSisters(c);
    if (!c.at.has.empty() && std::ranges::none_of(c.got.means, [&](const Meant& m) { return PartNode(m.part) == CORE(noun) && MayMean(c, m) && Bodied(m); })) { c.at.has.clear(); }  //no table has ears, whichever is meant
    for (size_t i = 0; i < c.got.means.size(); i++) {
      const Meant& m = c.got.means[i];
      if (!MayMean(c, m)) { continue; }
      const uint32_t b = PartNode(m.part);
      auto& [seen, last, origins] = places[c.part ? b : 0];
      if (!origins || m.origin != last) { seen = origins++; last = m.origin; }
      c.had[i] = seen;
      if (!c.at.kind) { c.at.kind = KindSaid(m, b); }
      bool no = false;
      const auto has = knownAs.find((int)i);  //one it knows: what kind that is, is known
      c.order.push_back({-Weighed(c.src, m, c.at, seen, no, c.dry && !noAsking ? nullptr : &c.whys[i], has != knownAs.end() ? has->second : 0, Over(c, i)), i});
      c.clue[i] = clue;
      if (situated) { c.situated.insert(i); }
      if (no) { c.misfits.insert(i); }
      if (m.deep < 2 && !c.src.Labelled(m, "old") && !elsewhere) { seen++; }  //what's no longer said, of another subject, or a sort of the one before, doesn't push what follows down
    }
  }
  /* The likeliest is a turn of something more general, and nothing said puts it to that use (SITUATED): then the general one is meant, if it's
     about as likely. Only among one origin's: that a rock is a stone says nothing of the rock that's a sway */
  void LimitByFundamental(Choosing& c) {
    if (!c.use.of.empty() || c.use.sen.empty() || language || c.part != CORE(noun) || c.order.empty()) { return; }
    const auto top = std::ranges::min_element(c.order);
    const auto& f = Fundamental(c.word, c.got.means);
    const auto it = f.find(c.got.means[top->second].origin);
    if (it == f.end() || it->second == top->second || c.situated.contains(top->second) || c.clue[top->second] - c.clue[it->second] >= SITUATED) { return; }
    const auto core = std::ranges::find_if(c.order, [&](const auto& o) { return o.second == it->second; });
    if (core == c.order.end() || c.misfits.contains(core->second) || core->first > top->first + CORE_W) { return; }
    core->first = top->first - 0.01f;
    if (!c.dry || noAsking) { c.whys[core->second] += Sep(c.whys[core->second], ", ") + std::string("the fundamental one"); }
  }
  //One said by the word itself is a sort of what the word mostly is: an edible egg of a duck, the iris of the eye. What speaks for it speaks for
  //that too, and the broader is never wrong
  void LimitByItself(Choosing& c) {
    for (auto& [cost, i] : c.order) {
      if (!c.SaysItself(i)) { continue; }
      const auto main = std::ranges::find_if(c.order, [&](const auto& o) { return o.second < i && c.got.means[o.second].part == c.got.means[i].part && !c.SaysItself(o.second); });
      if (main != c.order.end() && cost <= main->first) { cost = main->first + 0.01f; }
    }
  }
  //A sort of the meaning before it (beef: the meat of cattle; in packing, any part of a cow) needs more than a trace for it to be meant: the
  //broader takes it in
  void LimitBySorts(Choosing& c) {
    const std::vector<Meant>& ms = c.got.means;
    for (auto& [cost, i] : c.order) {
      if (ms[i].deep < 2) { continue; }
      size_t up = i;
      while (up > 0 && ms[up].deep >= ms[i].deep) { up--; }
      const auto of = std::ranges::find_if(c.order, [&](const auto& o) { return o.second == up; });
      if (of != c.order.end() && ms[up].deep < ms[i].deep && ms[up].part == ms[i].part && cost <= of->first && cost > of->first - SORT_W) { cost = of->first + 0.01f; }
    }
  }
  //Every meaning that may be the one is worked out, not only the first: what kind of thing each is tells which can be warm, or eaten (a drop of
  //salty liquid can; a hole can't). What the entry says is here already: at most the word a definition turns on is asked for. False: it is
  bool LimitByWorkingOut(Choosing& c) {
    const Use& use = c.use;
    const bool tells = !use.said.empty() || !use.wants.empty() || std::ranges::any_of(use.by, [&](const auto& x) { return Would(x.first, x.second); });
    if (!use.of.empty() || c.order.size() < 2 || !tells) { return true; }
    const float top = c.order[0].first;
    int worked = 0;
    for (auto& [cost, i] : c.order) {
      if (cost - top > PLAUSIBLE || worked >= WORKED) { break; }
      const Meant& m = c.got.means[i];
      if (PartNode(m.part) != CORE(noun) || !m.of.empty()) { continue; }
      worked++;
      Gist g;
      const bool was = std::exchange(noAsking, noAsking || worked > ASKED);
      const uint32_t to = Where(c.src, m, c.word, CORE(noun), g, true, c.in, c.waits);
      noAsking = was;
      if (c.waits && (noAsking || worked > ASKED)) { c.waits = false; continue; }  //not known here: weighed by what is
      if (c.waits) { return false; }
      if (!to || to == CORE(thing) || to == KindSaid(m, CORE(noun))) { continue; }
      bool no = false;
      c.whys[i].clear();
      cost = -Weighed(c.src, m, c.at, c.had[i], no, c.dry && !noAsking ? nullptr : &c.whys[i], to, Over(c, i));
      if (no) { c.misfits.insert(i); } else { c.misfits.erase(i); }
    }
    c.Sort();
    return true;
  }
  //The broad meaning of a word takes in those that spring from it: when it's the likeliest, the likeliest of those that what's said speaks for
  //is meant, if it's near (a soldier's base: the site, not only a foundation)
  void LimitBySprung(Choosing& c) {
    if (!c.use.of.empty() || c.use.sen.empty() || c.order.size() < 2 || language) { return; }
    const size_t top = c.order[0].second;
    if (!lex.InRole("definition-thing", HeadOf(c.got.means[top]))) { return; }  //only one that says no more than that it's something
    const std::vector<size_t> up = Sprung(c.got.means);
    const float least = c.order[0].first, most = c.clue[top];
    std::pair<float, size_t> best{-1, 0};
    for (size_t k = 1; k < c.order.size() && c.order[k].first - least <= SPRUNG_W; k++) {
      const size_t i = c.order[k].second;
      if (c.misfits.contains(i) || !SprungFrom(up, i, top) || c.clue[i] < SPRUNG_CLUE || c.clue[i] < most) { continue; }
      if (c.clue[i] > best.first) { best = {c.clue[i], k}; }
    }
    if (!best.second) { return; }
    c.order[best.second].first = least - 0.01f;
    if (std::string* why = c.Why(c.order[best.second].second)) { *why += Sep(*why, ", ") + ("springs from " + std::to_string(top + 1)); }
    c.Sort();
  }
  //One thought better of goes first (THINKING BETTER OF A MEANING)
  void PreferBetter(Choosing& c) {
    const auto it = c.use.of.empty() ? better.find(c.word) : better.end();
    if (it == better.end()) { return; }
    for (auto& [cost, i] : c.order) { if (i == it->second) { cost = std::min(cost, c.order[0].first) - FIT_W; } }
    c.Sort();
  }
  //5 synonyms, when the first two are close. False: one is being looked up
  bool LimitBySynonyms(Choosing& c) {
    if (c.order.size() < 2 || c.order[1].first - c.order[0].first >= CLOSE) { return true; }
    const float top = c.order[0].first;
    for (auto& [cost, i] : c.order) {
      if (cost - top >= CLOSE) { break; }
      const float f = AlikeFits(c.src, c.got.means[i], c.use, c.waits);
      if (f <= 0) { continue; }
      cost -= SYN_W * f;
      if (!c.dry) { c.whys[i] += Sep(c.whys[i], ", ") + std::string("a synonym goes there"); }
    }
    if (c.waits) { return false; }
    c.Sort();
    return true;
  }
  //Is m what the doing it's said with leaves: told a lie?
  bool Made1(const Meant& m, const Use& u) { return std::ranges::any_of(u.by, [&](const auto& p) { return p.second == 1 && MadeBy(m, p.first, u.itself) > 0; }); }
  //May meaning m be there though its kind usually isn't? (LimitByDoing)
  bool Excused(const Meant& m, const Use& use) { return PartNode(m.part) == CORE(noun) && (Speaks(m, use) || Peopled(m, use) || UsuallySoThere(m, use) || Made1(m, use) || PhraseThere(m, use)); }
  //Is m had from a phrase said here: work, where they talked shop?
  static bool PhraseThere(const Meant& m, const Use& use) { return !m.from.empty() && !use.sen.empty() && std::ranges::all_of(Source1::Words(m.from), [&](const std::string& w) { return SaidThere(w, use.sen); }); }
  //The first of them that leads somewhere, put there
  uint32_t PlaceLikeliest(Choosing& c) {
    const Use& use = c.use;
    float best = -1e9;  //of those that say nothing of where they go: far likelier than one that does, it's that, placed broadly
    size_t likely = 0;
    for (size_t k = 0; k < c.order.size(); k++) {
      const auto [cost, i] = c.order[k];
      const Meant& m = c.got.means[i];
      if (-cost < best - (use.of.empty() && !use.sen.empty() ? CLEAR_SAID : CLEAR) && (use.told || !c.misfits.contains(i) || -cost + HABIT_W < best)) { break; }  //only a little unusual here, it's still likelier than one that leads nowhere. By what was said with it (CLEAR_SAID): not at all: its kind not known is only broad, another meaning is wrong
      const uint32_t b = PartNode(m.part);
      std::string types = TypesOf(c.src, m, b);
      if (b == CORE(action) && b == c.part && use.clause && use.of.empty()) { types += (types.empty() ? "action.trans, action.intrans" : "") + std::string(", action.sent"); }  //entries don't say it takes a clause: it was heard to
      if (!m.of.empty()) {  //another way to say or write it
        const uint32_t n = PlaceAsSame(c, m, types);
        if (n || c.waits) { return n; }
        continue;
      }
      if (b == CORE(interjection)) { return c.dry ? b : Put(c.src, c.got, m, i, b, b, types); }
      Gist h;
      struct Was { bool& at; const bool was; ~Was() { at = was; } } was{claiming, std::exchange(claiming, use.clause)};
      uint32_t to = Where(c.src, m, c.word, b, h, c.dry, c.in, c.waits);
      if (!c.waits && to == b && b == CORE(adjective) && c.in.size() == 1) { to = WhereSortsSay(c, i, h); }
      if (c.waits) { return 0; }
      const bool goes = to && Excused(m, use), fits = goes || (to && FitsUse1(to, b, use, types));
      c.Note(i, cost, !to ? "nothing known" : tree.Name(to) + (fits ? "" : c.misfits.contains(i) ? ", though unusual here" : use.firm || b != CORE(noun) ? ", which it can't be here" : ", unusual here"));
      if (!to) {
        if (b == CORE(noun) && -cost > best) { best = -cost; likely = i + 1; }
        continue;
      }
      if (use.firm && b == CORE(noun) && !goes && !FitsUse(to, b, use, types)) { continue; }
      if (!fits && !c.misfits.contains(i)) {
        if (b == CORE(noun)) { TryLater(c, k, i, cost + (use.told ? FIT_W : HABIT_W)); }
        continue;
      }
      if (c.dry) { picked = {&c.src, i, to, c.order, c.whys}; return to; }
      return PutMeaning(c, i, to, h, types);
    }
    if (likely && FitsUse(CORE(thing), CORE(noun), use, "")) { if (c.dry) { picked = {&c.src, likely - 1, CORE(thing), c.order, c.whys}; } return c.dry ? CORE(thing) : Put(c.src, c.got, c.got.means[likely - 1], likely - 1, CORE(thing), CORE(noun), "thing"); }
    return 0;
  }
  //Unusual here after all: tried again after the k-th, before those as likely that aren't worked out yet
  static void TryLater(Choosing& c, size_t k, size_t i, float cost) {
    c.misfits.insert(i);
    c.order.insert(std::lower_bound(c.order.begin() + k + 1, c.order.end(), cost - 0.001f, [](const auto& o, float x) { return o.first < x; }), {cost, i});
  }
  //Meaning m is another way to say or write m.of: a word for the same concept
  uint32_t PlaceAsSame(Choosing& c, const Meant& m, const std::string& types) {
    const uint32_t b = PartNode(m.part);
    Use u;
    u.part = PartName(b);
    if (b == c.part) { u.wants = c.use.wants; }
    std::string base;
    std::vector<uint32_t> ks = Gist::Nodes(m.of, b, base);
    std::erase_if(ks, [&](uint32_t k) { return !FitsUse(k, b, c.use, types); });
    const uint32_t k = ks.empty() ? Place(m.of, u, c.dry, c.in, c.waits) : ks[0];
    if (c.waits || !k) { return 0; }
    if (!c.dry && !tree.AddSynonym(c.word, k, types.empty() && b == CORE(action) ? "action.trans, action.intrans" : types, err)) { err.clear(); }
    return k;
  }
  //Tall: having a top that's far up: its sorts say what it's a value of, two of them at least and none another (sad, of colors: dark)
  uint32_t WhereSortsSay(Choosing& c, size_t i, Gist& h) {
    const uint32_t b = CORE(adjective);
    const std::vector<Meant>& ms = c.got.means;
    uint32_t of = 0;
    int say = 0;
    Gist g1;
    for (size_t j = i + 1; j < ms.size() && ms[j].deep > ms[i].deep; j++) {
      if (!ms[j].whole || !ms[j].of.empty() || c.src.Labelled(ms[j], "old")) { continue; }
      Gist g;
      const uint32_t x = Where(c.src, ms[j], c.word, b, g, c.dry, c.in, c.waits);
      if (c.waits) { return 0; }
      if (x == b || !x) { continue; }
      if (of && of != x) { return b; }
      if (!of) { of = x; g1 = g; }
      say++;
    }
    if (say < 2) { return b; }
    h = g1;
    return of;
  }
  //The i-th meaning is the one: put under to, and remembered with what else it might have been
  uint32_t PutMeaning(Choosing& c, size_t i, uint32_t to, const Gist& h, const std::string& types) {
    const Meant& m = c.got.means[i];
    const uint32_t b = PartNode(m.part);
    if (weighed.contains(c.word) || weighed.size() < WEIGHED_MAX) {
      int more = 0;
      for (const auto& [cost, k] : c.order) { if (k != i && more++ < 4 && std::ranges::none_of(c.notes, [&](const std::string& x) { return x.starts_with(std::to_string(k + 1) + " "); })) { c.Note(k, cost, "less likely"); } }
      weighed[c.word] = c.notes;
    }
    const uint32_t at = Put(c.src, c.got, m, i, to, b, TypesToo(c.src, c.got, m, b, types));
    if (!at) { return 0; }
    if (b == CORE(adjective)) { MarkEnd(at, h); }
    Chose(c.word, c.use, at, i, c.order);
    if (const auto it = chosen.find(ChosenKey(c.word, at)); it != chosen.end()) { it->second.why = c.whys; }
    return at;
  }
  //Which end of its scale an adjective is at: very warm is high, as warm is; not warm is low
  static void MarkEnd(uint32_t at, const Gist& h) {
    if (h.scale) { if (!h.weak) { tree.nodes[at].props[h.other ? "low" : "high"]; } return; }
    if (!h.node || tree.Flag(h.node, "high") == tree.Flag(h.node, "low")) { return; }
    tree.nodes[at].props[tree.Flag(h.node, "high") != h.other ? "high" : "low"];
  }
  //Word e.word's meaning m, the i-th, put under to
  uint32_t Put(const Source1& s, const Entry& e, const Meant& m, size_t i, uint32_t to, uint32_t branch, const std::string& types) {
    std::string why;
    const uint32_t n = tree.Define(e.word, to, types.empty() && branch == CORE(action) ? "action.trans, action.intrans" : types, why);
    if (!n) { for (uint32_t x : tree.SensesOf(e.word)) { if (tree.nodes[tree.senses[x].node].parent == to) { return tree.senses[x].node; } } return 0; }
    Mark(n, s, e, m, i, to, branch);
    return n;
  }
  //What's kept with n of its being word e.word's meaning m
  /******************** WHAT SIZE IT IS ***********************/
  /* A question that turned on how big a kind is, which it doesn't know (World.h lacking: is the farm near the pond?), sends it to find out, the
     cheapest way first:
       what everyone knows    Data/dictionary/sizes.txt, by hand (WORD@KIND: SIZE): at once, and the question's answered by it
       what's said of it      its definition, read again if its page is from the starter, which says no sizes (HOW BIG IT SAYS), then what an
                              encyclopedia says of it: looked into as any open question is (OPEN QUESTIONS: Look), in its own time
       whoever's there        How big is a pond? About twenty meters.
     Sizes are given only once they're wondered about: a kind placed oddly takes none it can't have (within what it's under is) */
  std::map<std::string, std::vector<std::pair<std::string, Prop>>> sizes1;  //word => (of which kind, how big)
  bool sizesRead = false;
  void ReadSizes() {
    if (std::exchange(sizesRead, true)) { return; }
    std::ifstream in(dir + "/dictionary/sizes.txt");
    for (std::string l; std::getline(in, l);) {
      const size_t c = l.find(": "), at = l.find('@');
      if (c == std::string::npos || l.starts_with("//")) { continue; }
      std::string key, err;
      Prop p;
      if (!ParseProp("size " + l.substr(c + 2), key, p, err)) { std::cerr << "sizes.txt: " << l << ": " << err << "\n"; continue; }
      sizes1[l.substr(0, std::min(at, c))].push_back({at < c ? l.substr(at + 1, c - at - 1) : "", p});
    }
  }
  //What everyone knows of how big one of kind n is, kept with it. Was there anything?
  bool GiveSize(uint32_t n) {
    ReadSizes();
    if (!starter || !World::NoOwnSize(n)) { return false; }
    Speaking english(*this, "en");
    for (const std::string& w : World::Spellings(n)) {
      const auto it = sizes1.find(Lower(w));
      if (it == sizes1.end()) { continue; }
      for (auto [kind, p] : it->second) {
        std::string err;
        const uint32_t k = kind.empty() ? 0 : tree.Find(kind, err);
        if (!kind.empty() && (!k || !tree.Is(n, k))) { continue; }
        if (Prop up; World::Ends(tree.nodes[n].parent, "size", up)) { p.lo = std::max(p.lo, up.lo); p.hi = std::min(p.hi, up.hi); }
        if (p.lo <= p.typ && p.typ <= p.hi && tree.SetProp(n, "size", p, err)) { return true; }
      }
    }
    return false;
  }
  //Answers since from that turned on a size everyone knows: answered again by it
  void SizedNow(size_t from) {
    if (!curious) { return; }
    for (size_t i = from; i < world.replies.size(); i++) {
      const auto it = world.sizing.find(world.replies[i].first);
      if (it == world.sizing.end()) { continue; }
      bool any = false;
      for (uint32_t k : std::vector<uint32_t>(it->second)) { any |= GiveSize(k); }
      if (!any) { continue; }
      const size_t had = world.replies.size();
      const uint32_t q = world.replies[i].first;
      world.lacking.erase(q);
      world.Absorb(q);
      if (world.replies.size() > had) { world.replies[i].second = world.replies[had].second; }  //its first: why comes after
      world.replies.resize(std::min(had, world.replies.size()));
    }
    world.sizing.clear();
  }
  static void KeepSized(uint32_t n, const Meant& t) {
    std::vector<std::string>& w = tree.nodes[n].props["sized"].words;
    w.clear();
    for (const std::string& x : t.sized) { std::stringstream ss(x); for (std::string y; ss >> y;) { w.push_back(std::isdigit((unsigned char)y[0]) ? "m" + y : y); } }
  }
  void Mark(uint32_t n, const Source1& s, const Entry& e, const Meant& m, size_t i, uint32_t to, uint32_t branch) {
    Node& d = tree.nodes[n];
    std::string from = s.name;
    std::ranges::replace(from, ' ', '_');
    d.props["from"].words = {from, e.word, std::to_string(i + 1)};
    learntOf = true;
    HeardOf(n);  //FORGETTING A WORD
    for (const std::string& l : m.labels) {
      const std::string x = s.LabelOf(l);
      if (x == "mass" && branch == CORE(noun)) { tree.nodes[n].props["mass"]; }
      if (x == "casual" || x == "formal" || x == "rude") { tree.nodes[n].props["register"].words = {x}; }
    }
    if (to == CORE(thing) && branch == CORE(noun)) { for (uint32_t b = 1; b < tree.nodes.size(); b++) { if (b != n && tree.nodes[b].live && tree.IsBase(b)) { LinkBase(n, b); } } }  //a substance: a physical thing, no animal
    if (branch == CORE(noun)) { std::erase_if(toTell, [&](const auto& x) { return x.first == e.word; }); if (!e.own) { toTell.push_back({e.word, {s.name, m.text}}); } for (const std::string& x : Everyone(e.word)) { toTell.push_back({e.word, {s.name, "=" + x}}); } if (!Opening(e.word).says.empty()) { toTell.push_back({e.word, {"", ""}}); } }
    if (branch == CORE(noun)) {
      Meant t = m;
      if (!e.own) { Sizes(t); }  //HOW BIG IT SAYS
      if (!t.sized.empty()) { KeepSized(n, t); }  //a number alone is read as a range
    }
    if (branch == CORE(action)) {  //to flutter (one's eyelashes or eyes): what it's done to, in brackets
      const size_t a = m.text.find('('), b = m.text.find(')', a == std::string::npos ? a : a + 1);
      std::vector<uint32_t> ks;
      if (b != std::string::npos) { for (const std::string& w : Gist::Words(m.text.substr(a + 1, b - a - 1), true)) { for (uint32_t k : KindsOf(w)) { if (tree.nodes[k].parent != CORE(noun)) { ks.push_back(k); } } } }
      if (const auto u = uses.find(Lower(e.word)); ks.empty() && u != uses.end()) { for (const std::string& w : m.with) { if (u->second.to.contains(w)) { for (uint32_t k : KindsOf(w)) { if (tree.nodes[k].parent != CORE(noun)) { ks.push_back(k); } } } } }  //batting an eye: usually said so
      Meant t = m;
      if (!e.own) { Takes(t, Lower(e.word)); }  //WHAT A VERB TAKES
      if (t.to.empty()) { for (uint32_t k : ks) { tree.Hear(n, 1, k, EXAMPLE_W / ks.size()); } }
      HearTakes(n, t);
    }
    for (const std::string& x : m.examples) { Exemplify(n, x); }
    if (!m.against.empty()) { tree.nodes[n].props["against"].words = m.against; }  //World::Opposites
    for (const std::string& w : m.against) {  //one definition denies the other: one or the other (World.h OPPOSITES)
      const Entry* o = Have(w);
      std::string text;
      if (o) { for (const Meant& x : o->means) { if (x.part == m.part && x.lang == m.lang) { text = x.text; break; } } }
      if (branch == CORE(adjective) && World::Denies(m.text, e.word, text, w)) { tree.nodes[n].props["either"]; }
    }
  }
  /******************** FORGETTING A WORD ***********************/
  /* A word it learned from a page (from) that's not heard for long is let go, when nothing rests on it: it leaves the tree, and its page
     stays (its own dictionary: Pages.h), so heard again it's read back with nothing asked of anyone. How well it's remembered goes as facts
     do (World.h FORGETTING): its recall halves every stability moments (WORD_LIFE at first, more each time it's heard, most when it hadn't
     been for long). What rests on it (Rests): a kind under it, a slot or a link, its own or another's; what a verb is told to take; a fact,
     someone, a goal, a motive or a lesson that speaks of it; a word for it in another language; anything known of it that its page doesn't
     say (what goes with it: asked or told). One with only such a word under it goes after that one has
       PROBLEM: what it was heard with (LEARNED EXPECTATIONS) goes too, and is learned again only by hearing it */
  static constexpr double WORD_LIFE = 300;      //moments for how well a word heard once is remembered to halve
  static constexpr int WORDS_EVERY = 50;        //moments between one look at them all and the next
  struct Known1 { int at = 0; double stability = WORD_LIFE; std::string name; std::set<std::string> read = {}; };  //read: what its definition gave it (HasOwn)
  std::map<uint32_t, Known1> wordHeard;         //concept => when it was last heard (name: numbers are given back when a sentence is unheard)
  std::vector<std::string> wordsGone;           //those let go, in order
  int wordsAt = 0;                              //when it last looked
  static std::string SlotName(const Slot& s) { return tree.Name(s.key) + ":" + std::to_string(s.val); }
  //What n has of its own, slots and links, by name
  static std::set<std::string> HasOwn(uint32_t n) {
    std::set<std::string> out;
    const Node& x = std::as_const(tree).nodes[n];
    for (const Slot& s : x.slots) { out.insert(SlotName(s)); }
    for (const auto& l : x.also) { if (!tree.IsBase(l.parent)) { out.insert("+" + tree.Name(l.parent)); } }
    return out;
  }
  static bool FromPage(uint32_t n) { const Node& x = std::as_const(tree).nodes[n]; return x.live && (x.props.contains("from") || ToldPage(n)); }
  /* WHAT IT WAS TOLD A WORD IS: a kind it was only told of (a zorp is a tool) has a page too, of its own making: what was said of it, in this mind's
     words (prop told, kept with the kind while it's known, so what's taken back leaves it). Let go, the page is kept where looked-up ones are
     (looked/told/WORD.txt), and the word heard again is told itself what it says, as one's own notes are read. One it knows only from how it was used
     (AsThing) has nothing to keep */
  static constexpr const char* NOTES = "my dictionary";  //who says what such a page says
  std::map<std::string, std::vector<std::string>> notes;  //word => what its page says, of those let go
  static bool ToldPage(uint32_t n) { const Node& x = std::as_const(tree).nodes[n]; return x.live && x.props.contains("told"); }
  static bool OnlyUsed(uint32_t n) { const Node& x = std::as_const(tree).nodes[n]; const auto it = x.props.find("from"); return it != x.props.end() && !it->second.words.empty() && it->second.words[0] == "use"; }
  //Is f something told of a kind that's on such a page?
  bool OnNotes(const Fact& f) const { if (!f.generic || !f.Heard()) { return false; } const uint32_t k = KindRead(f); return k && ToldPage(k); }
  uint32_t KindRead(const Fact& f) const { return World::NodeOf(World::Learned(ReadOf(f).kind)); }
  //What was just told of such kinds goes on their pages
  void Note() {
    for (const Fact& f : std::as_const(world.facts)) {
      if (f.at != world.now || !f.generic || !f.Heard() || (!f.sure.Believed() && !f.sure.Doubted())) { continue; }
      const uint32_t k = KindRead(f);
      if (!k || !ToldPage(k)) { continue; }
      HeardOf(k);  //remembered from now
      const std::string s = SayTerm(World::Learned(f.sure.Doubted() ? World::Negated(f.term) : f.term)), on = Source1::Percent(s);
      if (s.empty() || IsIn(on, std::as_const(tree).nodes[k].props.at("told").words)) { continue; }
      tree.nodes[k].props["told"].words.push_back(on);
    }
  }
  const std::vector<std::string>& NotesOf(const std::string& word) {
    if (!notes.contains(word) && kept) {
      std::vector<std::string>& ws = notes[word];
      std::ifstream in(LookedFile("told/" + word));
      for (std::string l; std::getline(in, l);) { if (l.starts_with("says ")) { ws.push_back(l.substr(5)); } }
    }
    return notes[word];
  }
  //Any form of it: quibbers
  uint32_t NotedAs(const std::string& low) {
    if (const uint32_t n = FromNotes(low)) { return n; }
    for (const auto& [stem, f] : lex.Unending(low)) { if (const uint32_t n = stem != low && stem.size() > 2 && !lex.Known(stem) ? FromNotes(stem) : 0) { return n; } }
    return 0;
  }
  //What's unknown of what was heard, by such pages alone
  void FromNotes(const Heard& h) {
    std::set<std::string> back;
    for (const std::string& w : h.toks) {
      if (!std::isalpha((unsigned char)w[0]) || KnownWord(w)) { continue; }
      if (const uint32_t n = NotedAs(Lower(w))) { back.insert(tree.Name(n)); }
    }
    if (back.empty()) { return; }
    for (const auto& [w, d] : std::exchange(toTell, {})) { if (back.contains(w)) { ReadDefinition(w, d.second.substr(1), d.first); } else { toTell.push_back({w, d}); } }
  }
  //A word let go that it was told of: known again by its page. 0 if it has none
  uint32_t FromNotes(const std::string& word) {
    const std::vector<std::string> says = NotesOf(word);
    if (says.empty()) { return 0; }
    std::string why;
    const uint32_t n = tree.Define(word, CORE(thing), "thing", why);
    if (!n) { return 0; }
    tree.nodes[n].props["told"] = Prop{};
    world.ents[Source(NOTES)].trust = {TRUST_PERSON.lo, TRUST_PERSON.hi - 0.001f};  //someone's word, as it was (ReadDefinition makes a plain one's a reference's)
    for (const std::string& s : says) { toTell.push_back({word, {NOTES, "=" + s}}); }
    return n;
  }
  Known1& HeardOf(uint32_t n) {
    Known1& h = wordHeard[n];
    if (h.name != tree.Name(n)) { h = {world.now, WORD_LIFE, tree.Name(n), {}}; }
    return h;
  }
  //Term t was heard: each of its words is remembered better
  void HearWords(uint32_t t) {
    std::vector<uint32_t> ns;
    Lesson::Concepts(t, ns);
    std::set<uint32_t> all(ns.begin(), ns.end());
    for (uint32_t n : ns) { for (uint32_t a : tree.Lineage(n)) { all.insert(a); } }  //thinking of a poodle is thinking of a dog: leaves go first
    for (uint32_t n : all) {
      if (!FromPage(n)) { continue; }
      Known1& h = HeardOf(n);
      const double gap = world.now - h.at;
      h.stability += h.stability * std::min(1.0, gap / h.stability);  //spaced: more the longer it was unheard
      h.at = world.now;
    }
  }
  //Is f only what a definition says of a kind? It's on its page, and read again with it
  bool OnlyRead(const Fact& f) const { return f.generic && f.Heard() && std::ranges::all_of(f.just, [&](const Just& j) { return world.ents[j.source].reference; }); }
  //Is f a conclusion about someone it no longer remembers?
  bool OfNoOne(const Fact& f) const { bool no = false; if (!f.Heard()) { World::ForRefs(f.term, [&](uint32_t id) { no |= id < world.ents.size() && world.ents[id].hidden; }); } return no; }
  //What such a fact says of its kind (World::Parts)
  World::Statement ReadOf(const Fact& f) const {
    bool neg = false;
    const uint32_t pos = world.Positive(f.term, neg);
    return World::Name(World::Head(pos)) == "PRESENT" && World::Arity(pos) == 1 ? World::Parts(World::Arg(pos, 1)) : World::Statement{};
  }
  //Every word its memory speaks of, as LifeStr and ExperienceStr write them: bat@tool, `putting on`
  std::set<std::string> SpokenOfIn() const {
    std::set<std::string> out;
    const auto take = [&](const std::string& ln) {
      std::string w;
      bool in = false;  //in ` `
      const auto put = [&]() { if (!w.empty()) { out.insert(w); out.insert(w.substr(0, w.find('@'))); } w.clear(); };
      for (char c : ln) {
        if (c == '`') { put(); in = !in; continue; }
        if (!in && (c == ' ' || c == '\t' || c == '(' || c == ')' || c == ',')) { put(); continue; }
        w += c;
      }
      put();
    };
    std::string ln;
    size_t id = FIRST_THING, fact = 0;
    bool read = false;  //in what a definition said
    for (std::istringstream in(world.LifeStr()); std::getline(in, ln);) {
      if (ln.starts_with("ent\t")) { if (id < world.ents.size() && world.ents[id++].hidden) { continue; } }  //no one it remembers
      if (ln.starts_with("fact\t")) { read = fact < world.facts.size() && (OnlyRead(world.facts[fact]) || OnNotes(world.facts[fact]) || OfNoOne(world.facts[fact])); fact++; } else if (!ln.starts_with("just\t") && !ln.starts_with("why\t") && !ln.starts_with("felt\t")) { read = false; }
      if (read) { continue; }
      if (ln.starts_with("forgot\t") || ln.starts_with("kind\t")) { continue; }
      take(ln);
    }
    for (std::istringstream in(world.ExperienceStr()); std::getline(in, ln);) { if (!ln.starts_with("acted\t")) { take(ln); } }  //only how often
    for (uint32_t t : thoughtTerms) { take(World::Enc(t)); }
    return out;
  }
  //Does anything rest on n? spoken: SpokenOfIn
  bool Rests(uint32_t n, const std::set<std::string>& spoken) {
    static const std::set<std::string> OF_PAGE = {"from", "against", "either", "mass", "register", "sense"};  //what its page says (Mark)
    const std::vector<Node>& ns = std::as_const(tree).nodes;
    const Node& x = ns[n];
    const std::string name = tree.Name(n);
    const std::vector<std::string> from = x.props.contains("from") ? x.props.at("from").words : std::vector<std::string>{};
    const bool told = ToldPage(n) || OnlyUsed(n);  //its page says what was said of it, whatever that came to
    if (const Entry* e = !told && from.size() > 1 ? Have(from[1]) : nullptr; !told && (!e || !e->there)) { return true; }  //no page to read it back from
    const Known1& h = HeardOf(n);
    if (!told && std::ranges::any_of(HasOwn(n), [&](const std::string& s) { return !h.read.contains(s); })) { return true; }
    if (!x.kids.empty() || spoken.contains(name) || spoken.contains(tree.Ref(n)) || Used(n, true)) { return true; }
    if (!told && std::ranges::any_of(x.props, [&](const auto& p) { return !OF_PAGE.contains(p.first); })) { return true; }
    if (std::ranges::any_of(tree.NodeSenses(n), [](uint32_t s) { return tree.senses[s].lang != 0; })) { return true; }
    for (uint32_t i = 1; i < ns.size(); i++) {
      const Node& o = ns[i];
      if (!o.live || i == n) { continue; }
      if (std::ranges::any_of(o.slots, [&](const Slot& s) { return s.key == n || s.val == n; }) || std::ranges::any_of(o.also, [&](const auto& l) { return l.parent == n; })) { return true; }
      if (std::ranges::any_of(o.expect, [&](const auto& s) { return IsIn(n, s); }) || IsIn(n, o.rel)) { return true; }
      for (const auto& [k, p] : o.props) { if (k != "from" && k != "against" && k != "foreign" && IsIn(name, p.words)) { return true; } }
    }
    return false;
  }
  //Lets n go: as if it had never been looked up, but for its page
  void ForgetWord(uint32_t n) {
    const std::string word = tree.Name(n);
    std::vector<std::string> as{word};
    for (uint32_t s : tree.NodeSenses(n)) { as.push_back(Lower(tree.Spell(s))); }
    if (const Prop* p = tree.PropOf(n, "from"); p && p->words.size() > 1) { as.push_back(p->words[1]); }
    if (ToldPage(n)) {
      std::vector<std::string>& ws = notes[word];
      ws.clear();
      std::string all = "word: " + word + "\n\n";
      for (const std::string& w : std::as_const(tree).nodes[n].props.at("told").words) { ws.push_back(Source1::Unpercent(w)); all += "says " + ws.back() + "\n"; }
      if (kept) { Keep(LookedFile("told/" + word), all); }
    }
    std::vector<std::pair<uint32_t, uint32_t>> read;  //what its definition taught goes with it
    for (const Fact& f : world.facts) { if ((OnlyRead(f) || OnNotes(f)) && KindRead(f) == n) { for (const Just& j : f.just) { read.push_back({f.term, j.source}); } } }
    for (const auto& [t, who] : read) { world.Unsay(t, who); }
    for (size_t i = world.facts.size(); i-- > 0;) {
      std::vector<uint32_t> ns;
      Lesson::Concepts(world.facts[i].term, ns);
      if (OfNoOne(world.facts[i]) && IsIn(n, ns)) { world.facts.erase(world.facts.begin() + i); }
    }
    const uint32_t thing = World::W(CORE(thing));
    for (Entity& e : world.ents) {  //those no longer remembered (hidden)
      if (e.id < FIRST_THING || !e.hidden) { continue; }
      const auto of = [&](uint32_t t) { std::vector<uint32_t> ns; Lesson::Concepts(t, ns); return IsIn(n, ns); };
      if (e.Kind() == n) { e.SetKind(0); }
      if (of(e.noun)) { e.noun = thing; }
      if (of(e.head)) { e.head = thing; }
      if (std::ranges::any_of(e.Traits(), of)) { e.DropTraits(of); }
    }
    std::vector<uint32_t> ks(world.kinds.begin(), world.kinds.end());
    if (std::erase(ks, n)) { world.kinds.clear(); for (uint32_t k : ks) { world.kinds.push_back(k); } }
    std::erase_if(world.acted, [&](const auto& x) { return x.first.first == n || x.first.second == n; });
    context.act.erase(n);
    tree.Erase(n, false);
    tree.nodes[n].props.clear();
    wordHeard.erase(n);
    for (const std::string& w : as) {
      looked.erase(w);
      uses.erase(w);
      std::erase_if(chosen, [&](const auto& c) { return c.first.starts_with(w + " "); });
      std::erase_if(anew, [&](const std::string& k) { return k == w || k.starts_with(w + " "); });
    }
    wordsGone.push_back(word);
  }
  //Those it hasn't heard for too long, let go
  void FadeWords() {
    if (hearing || replaying || defining || (world.now >= wordsAt && world.now - wordsAt < WORDS_EVERY)) { return; }
    wordsAt = world.now;
    std::vector<uint32_t> due;
    for (uint32_t n = 1; n < tree.nodes.size(); n++) {
      if (!FromPage(n)) { continue; }
      const Known1& h = HeardOf(n);
      if (std::pow(0.5, (world.now - h.at) / h.stability) < World::FORGET_AT) { due.push_back(n); }
    }
    if (due.empty()) { return; }
    const std::set<std::string> spoken = SpokenOfIn();
    Hold whole;
    for (bool any = true; any;) {  //what was under it first
      any = false;
      for (uint32_t& n : due) {
        if (!n || Rests(n, spoken)) { continue; }
        ForgetWord(n);
        n = 0;
        any = true;
      }
    }
  }
  //The words it has forgotten, in order: their pages are kept
  std::vector<std::string> WordsForgotten() const { return wordsGone; }

  /******************** THINKING BETTER OF A MEANING ***********************/
  /* A word is taken for one of its meanings while others round it aren't known yet: tears, before what a drop is; later they are, and
     another of its meanings may be what's meant. An entry has them all, so nothing more is asked for: those that may be (PLAUSIBLE) are
     kept with the word as it was said (Chosen), and weighed again
       in a text       once all its words are looked up, before any of its sentences is understood (Reconsider): the word is only put
                       elsewhere. A word of a definition too, among that definition's
       after it        when what's said later speaks of another of its meanings, or says the word again otherwise (Overtaken: John saw a
                       pitcher. The coach shouted at the pitcher): its sentence is heard again so (Redo, by Arrive, between sentences)
     Another is taken only if it's clearly better now (SWITCH): what's as likely stays as it was
       PROBLEM: only things move once something is under them, and doings with nothing under them
       PROBLEM: a word one text says in two meanings is taken for one of them (the bat hit the ball. the bat flew) */
  static constexpr float PLAUSIBLE = 2, SWITCH = 0.3f, SWITCH_OF = 0.6f;  //..._OF: a definition's words say less of one another than a sentence's
  static constexpr int WORKED = 4, ASKED = 2, ROUNDS = 3, USES_MAX = 4;
  struct Chosen { uint32_t node = 0; size_t i = 0; Use use; std::set<size_t> others, left; std::string name; int uses = 1; bool fresh = true; std::map<size_t, std::string> why; std::vector<std::pair<float, size_t>> order; };
  std::map<std::string, Chosen> chosen;    //word and part => what it was taken for
  std::map<std::string, size_t> better;    //word => the meaning thought better of it, while its sentence is heard again
  struct Picked { Source1* src = nullptr; size_t i = 0; uint32_t to = 0; std::vector<std::pair<float, size_t>> order; std::map<size_t, std::string> whys; } picked;  //what Place last found, dry
  std::vector<std::string> rethought;      //what it's thought better of: tear: hole > drop
  bool noAsking = false;                   //weighing again: only what's here counts
  static std::string ChosenKey(const std::string& word, uint32_t n) { return word + " " + tree.Branch(n); }
  void Chose(const std::string& word, const Use& use, uint32_t n, size_t i, const std::vector<std::pair<float, size_t>>& order) {
    if (language) { return; }
    Chosen c;
    c.node = n;
    c.i = i;
    c.use = use;
    c.name = tree.Name(n);
    c.order = order;
    float cost = 0;
    for (const auto& [x, k] : order) { if (k == i) { cost = x; } }
    for (const auto& [x, k] : order) { if (k != i && x - cost < PLAUSIBLE) { c.others.insert(k); } }
    if (c.others.empty()) { chosen.erase(ChosenKey(word, n)); } else { chosen[ChosenKey(word, n)] = c; }
  }
  bool Still(const Chosen& c) const { return c.node < tree.nodes.size() && tree.nodes[c.node].live && tree.Name(c.node) == c.name; }  //(numbers are given back when a sentence is unheard)
  //Which meaning of word is best now, by how it was used; false: the one it has
  //ask: what the likeliest turns on may be looked up, if it isn't known (waits)
  bool Betters(const std::string& word, const Chosen& c, const Use& use, bool& waits, bool ask = false) {
    waits = false;
    std::set<std::string> in;
    const bool was = std::exchange(noAsking, !ask);
    picked = {};
    const auto talk = context.act;  //what it was taken for speaks for itself: a vessel is talked of only because the plonk was one
    for (uint32_t n = c.node; n && n < tree.nodes.size() && n != tree.BranchNode(c.node); n = tree.nodes[n].parent) { context.act.erase(n); }
    const uint32_t to = Place(word, use, true, in, waits);
    context.act = talk;
    noAsking = was;
    if (!to || waits || !picked.src || picked.i == c.i || c.left.contains(picked.i) || picked.to != to || (!IsNoun(c.node) && tree.nodes[c.node].parent == to) || tree.Is(to, c.node)) { return false; }
    float mine = 1e9, its = 0;
    for (const auto& [x, k] : picked.order) { if (k == c.i) { mine = std::min(mine, x); } if (k == picked.i) { its = x; } }
    return mine - its >= (use.of.empty() ? SWITCH : SWITCH_OF);
  }
  //Takes c for the meaning picked instead: made again if nothing rests on it, else moved with what's under it. Its concept, 0 if it can't be
  uint32_t Instead(const std::string& word, Chosen& c) {
    const Entry* e = Have(word);
    if (!e || picked.i >= e->means.size()) { return 0; }
    const Entry got = *e;
    const Picked p = picked;
    const Meant m = got.means[p.i];
    const uint32_t b = PartNode(m.part), from = tree.nodes[c.node].parent;
    if (tree.BranchNode(c.node) != b || !tree.nodes[p.to].live) { return 0; }
    uint32_t n = c.node;
    if (tree.nodes[n].kids.empty() && !Used(n)) {
      if (from == p.to && b != CORE(noun)) { return 0; }
      tree.Erase(n, false);
      n = Put(*p.src, got, m, p.i, p.to, b, TypesToo(*p.src, got, m, b, TypesOf(*p.src, m, b)));
      if (!n) { return 0; }
    } else {
      std::string no;
      if (b != CORE(noun) || (from != p.to && !tree.Move(n, p.to, no))) { return 0; }
      for (const char* k : {"from", "mass", "register", "sense", "against", "either"}) { tree.nodes[n].props.erase(k); }
      Mark(n, *p.src, got, m, p.i, p.to, b);
    }
    rethought.push_back(word + ": " + tree.Name(from) + " > " + tree.Name(p.to));
    if (weighed.contains(word)) {
      const auto say = [&](size_t i) { float x = 0; for (const auto& [k, j] : p.order) { if (j == i) { x = -k; } } char w[32]; std::snprintf(w, sizeof w, "%+.1f", x); const auto it = p.whys.find(i); return std::to_string(i + 1) + " (" + w + (it == p.whys.end() || it->second.empty() ? "" : ": " + it->second) + ")"; };
      weighed[word].push_back("then, the words round it known: " + say(p.i) + " " + m.text + " -> " + tree.Name(p.to) + ", not " + say(c.i));
    }
    c.node = n;
    c.name = tree.Name(n);
    c.others.insert(c.i);
    c.left.insert(c.i);  //once left, not taken again: two each better than the other would go round
    c.others.erase(p.i);
    c.i = p.i;
    return n;
  }
  //How c was said, now that more is known
  Use Again(const std::string& word, const Chosen& c) {
    if (!c.use.sen.empty() && c.uses == 1) {
      Use u = Use::Of(ReadAside(c.use.sen), c.use.names, c.node);
      if (u.part.empty() || u.part != c.use.part) { return c.use; }
      u.sen = c.use.sen;
      u.again = c.use.again;
      return u;
    }
    Use u = c.use;
    if (!u.words.empty()) { for (uint32_t n : Named({u.words.begin(), u.words.end()})) { if (n != c.node && !IsIn(n, u.with)) { u.with.push_back(n); } } }
    return u;
  }
  //The words just looked up, weighed again now that all of them are known
  void Reconsider() {
    if (language) { return; }
    std::vector<std::string> keys;
    for (auto& [k, c] : chosen) { if (c.fresh) { keys.push_back(k); } }
    for (int round = 0; round < ROUNDS; round++) {
      bool any = false;
      for (const std::string& k : keys) {
        const auto it = chosen.find(k);
        if (it == chosen.end() || !Still(it->second)) { continue; }
        const std::string word = k.substr(0, k.rfind(' '));
        if (better.contains(word)) { continue; }
        Chosen c = it->second;
        const Use u = Again(word, c);
        bool waits = false;
        if (!Betters(word, c, u, waits)) { continue; }
        c.use = u;
        if (Instead(word, c)) { chosen[k] = c; any = true; }
      }
      if (!any) { break; }
    }
    for (const std::string& k : keys) { if (const auto it = chosen.find(k); it != chosen.end()) { it->second.fresh = false; } }
  }
  //What's been said since of the words chosen before: said again with other words, or another of its meanings spoken of. One that's meant
  //otherwise after all: its sentence is heard again so (Arrive)
  void Overtaken(const std::vector<Reading>& rs) {
    std::set<std::string> now;  //what's just been spoken of
    for (const Reading& r : rs) { if (r.full) { for (const std::string& w : r.toks) { for (const Analysis& a : lex.Analyze(Lower(w))) { now.insert(a.lemma); } now.insert(Lower(w)); } } }
    std::vector<std::string> keys;
    for (const auto& [k, c] : chosen) { if (!c.use.sen.empty() && Still(c)) { keys.push_back(k); } }
    for (const std::string& k : keys) {
      const std::string word = k.substr(0, k.rfind(' '));
      if (better.contains(word)) { continue; }
      Chosen c = chosen[k];
      bool look = false;
      if (now.contains(word) && c.uses < USES_MAX) {
        for (const Reading& r : rs) {
          if (!r.full || r.toks == c.use.sen) { continue; }
          const Use u = Use::Of(r, c.use.names, c.node);
          if (u.part != c.use.part) { continue; }
          c.uses++;
          c.use.since.insert(c.use.since.end(), r.toks.begin(), r.toks.end());
          for (uint32_t n : u.with) { AddNew(c.use.with, n); }
          for (uint32_t n : u.said) { AddNew(c.use.said, n); }
          c.use.wants.insert(c.use.wants.end(), u.wants.begin(), u.wants.end());
          c.use.by.insert(c.use.by.end(), u.by.begin(), u.by.end());
          c.use.firm |= u.firm;
          c.use.told |= u.told;
          look = true;
          if (c.uses == USES_MAX) { break; }
        }
      }
      const Entry* e = Have(word);
      if (!e) { continue; }
      if (!look) { for (size_t i : c.others) { if (i < e->means.size() && std::ranges::any_of(Telling(e->means[i], word), [&](const std::string& w) { return now.contains(w); })) { look = true; break; } } }
      if (!look) { continue; }
      chosen[k] = c;
      Rejudge(k);
    }
  }
  std::set<std::string> doubting;  //words (chosen's keys) whose better meaning turns on one being looked up
  void Rejudge(const std::string& k) {
    const auto it = chosen.find(k);
    if (it == chosen.end() || !Still(it->second)) { return; }
    const std::string word = k.substr(0, k.rfind(' '));
    Chosen c = it->second;
    bool waits = false;
    if (!Betters(word, c, c.use, waits, true)) { if (waits) { doubting.insert(k); } return; }
    std::string tok = word;
    const auto its = std::ranges::find_if(journal, [&](const Heard1& h) { return std::ranges::any_of(Spaced(h.text), [&](const std::string& w) { if (!c.use.names.contains(Lower(w)) && Lower(w) != word) { return false; } tok = Lower(w); return true; }); });
    if (its == journal.end()) { if (Instead(word, c)) { chosen[k] = c; } return; }  //too long ago to hear again: it's only put elsewhere
    rethought.push_back(word + ": " + tree.Name(tree.nodes[c.node].parent) + " > " + tree.Name(picked.to));
    better[word] = picked.i;
    if (!uses.contains(tok)) { uses[tok] = c.use; }
    its->lacks.push_back(tok);
    came = true;
  }
  //What it's thought better of since it started: tear: hole > drop
  const std::vector<std::string>& Rethought() const { return rethought; }
  //A word it doesn't know: placed by what a source says of it, or sent for
  uint32_t FromEntries(const std::string& low) {
    bool waits = false;
    std::set<std::string> in;
    if (!language && !Have(low)) {  //mice: mouse's page says what they are
      for (const Analysis& a : lex.irregular.contains(low) ? lex.irregular[low] : std::vector<Analysis>{}) { if (a.lemma != low && !lex.Known(a.lemma) && Have(a.lemma)) { uses[a.lemma] = uses[low]; return FromEntries(a.lemma); } }
      if (!Reachable()) { for (const auto& [stem, f] : lex.Unending(low)) { if (stem != low && stem.size() > 2 && Have(stem) && !lex.Known(stem)) { uses[stem] = uses[low]; if (const uint32_t n = FromEntries(stem)) { return n; } } } }
    }
    if (!Place(low, uses[low], true, in, waits)) {
      if (waits) { lackNow.insert(low); } else if (!hush && !language && uses.contains(low) && !uses[low].part.empty() && !IsIn(low, puzzles)) { puzzles.push_back(low); }
      return 0;
    }
    return waits ? 0 : Place(low, uses[low], false, in, waits);
  }
  static constexpr float WORD_W = 0.6f;  //how much it wants to know what a word means that nothing told it of
  std::string AskWord() {
    for (const std::string& w : puzzles) {
      const std::string p = uses[w].part;
      if ((p != "noun" && p != "action") || lex.Known(w) || !thought.insert("word " + w).second || !world.Worth("ask what " + w + " means", WORD_W)) { continue; }
      return p == "noun" ? "What is " + Speaker::Article(w) + " " + w + "?" : "What does " + w + " mean?";
    }
    return "";
  }
  std::vector<std::string> Sent() { disk.Finish(); std::vector<std::string> out; std::ifstream in(kept ? MindDir() + "/sent.txt" : ""); for (std::string l; std::getline(in, l);) { out.push_back(l); } out.insert(out.end(), sent.begin() + sentKept, sent.end()); return out; }
  void Online(bool on) { online = on; quiet.clear(); refused.clear(); }
  //What the sources it uses ask for that the user hasn't answered: SOURCE KEY, and why
  std::vector<std::pair<std::string, std::string>> Needs() {
    std::vector<std::pair<std::string, std::string>> out;
    for (const auto& [n, s] : Sources()) { if (served.contains(n)) { for (const auto& [k, why] : s.needs) { if (!given.contains(n + " " + k)) { out.push_back({n + " " + k, why}); } } } }
    return out;
  }
  static constexpr float NEED_W = 0.6f;  //how much it wants what it needs
  std::string AskNeed() {
    if (!online || !needAsked.empty()) { return ""; }
    for (const auto& [k, why] : Needs()) {
      const std::string s = k.substr(0, k.rfind(' ')), what = k.substr(k.rfind(' ') + 1);  //Simple English Wikipedia address
      if (!thought.insert("need " + k).second || !world.Worth("ask for " + what, NEED_W)) { continue; }
      needAsked = k;
      return s + " asks " + why + ". May I give it one, and which? It would be sent each time I look something up there.";
    }
    return "";
  }
  //An address in text: mail or a page's, "" if there's none
  static std::string AddressIn(const std::string& text) {
    for (std::string w : Source1::Words(text)) {
      while (!w.empty() && std::strchr(".,;:!?<>()\"'", w.back())) { w.pop_back(); }
      while (!w.empty() && std::strchr("<(\"'", w[0])) { w.erase(0, 1); }
      const size_t at = w.find('@');
      const bool mail = at != std::string::npos && at > 0 && w.find('.', at) != std::string::npos && w.find('@', at + 1) == std::string::npos, page = w.starts_with("https://") || w.starts_with("http://");
      if ((mail || page) && w.size() <= 120 && std::ranges::all_of(w, [](unsigned char c) { return std::isalnum(c) || std::strchr("@.-_+:/~%", c); })) { return w; }
    }
    return "";
  }
  //What was said of looking things up, taken or answered; false: nothing was
  bool NetTalk(const std::string& text, std::vector<std::string>& out) {
    Hush(text);
    if (!needAsked.empty()) {
      const std::string k = std::exchange(needAsked, "");
      if (const std::string a = AddressIn(text); !a.empty()) { given[k] = a; out.push_back("Thank you. I will give it to " + k.substr(0, k.rfind(' ')) + "."); return true; }
      if (const std::vector<std::string> ws = Learned::Tokens(text); !ws.empty() && std::ranges::any_of(tree.SensesOf(Lower(ws[0])), [](uint32_t s) { return tree.senses[s].node == CORE(no_interjection) || tree.senses[s].node == CORE(no_determiner); })) { given[k] = ""; out.push_back("I will not give one."); return true; }
    }
    if (Language() != "en") { return false; }
    bool of = false;
    const std::vector<std::string> ws = Learned::Tokens(text);
    //Later, and to one it was given to: give Wiktionary the address a@b.org; do not give Wiktionary my address. Only with the source
    //named: an address in what's said of something else is no one's to give
    for (const auto& [n, s] : Sources()) {
      if (std::ranges::none_of(ws, [&](const std::string& w) { return Lower(w) == Lower(n); })) { continue; }
      for (const auto& [k, why] : s.needs) {
        const std::string key = n + " " + k, a = AddressIn(text);
        if (!a.empty() && !text.contains('?')) { given[key] = a; out.push_back("Thank you. I will give it to " + n + "."); return true; }
        if (!given.contains(key) || std::ranges::none_of(ws, [&](const std::string& w) { return Lower(w) == k; })) { continue; }
        const std::string t = TermStr(Meaning(text));
        if (t.starts_with("COMMAND(not(")) { given[key] = ""; out.push_back("I will not give one."); return true; }
      }
    }
    for (const std::string& w : ws) { for (const Analysis& a : lex.Analyze(Lower(w))) { for (uint32_t s : tree.SensesOf(a.lemma)) { const uint32_t n = tree.senses[s].node; of |= n && (n == CORE(online) || n == CORE(offline) || n == CORE(pronouncing)); } } }
    if (!of) { return false; }
    const uint32_t t = Meaning(text);
    if (!t) { return false; }
    bool asks = false, order = false, no = false, me = false, how = false, on = false, off = false;
    uint32_t say = 0;
    std::function<void(uint32_t)> look = [&](uint32_t x) {
      const Term y = terms.Get(x);
      if (y.k == TK::App) { if (Speaker::NodeOf(y.args[0]) == CORE(pronouncing)) { say = x; } for (uint32_t a : y.args) { look(a); } return; }
      const uint32_t n = Speaker::NodeOf(x);
      asks |= Learned::Tag(x) == "QUESTION";
      order |= Learned::Tag(x) == "COMMAND";
      if (!n) { return; }
      no ^= n == CORE(not_);
      me |= n == CORE(you);
      how |= n == CORE(how);
      on |= n == CORE(online);
      off |= n == CORE(offline);
    };
    look(t);
    if (order && on != off) { Online(on != no); out.push_back(online ? "I will look things up." : "I will stay offline."); return true; }
    if (asks && me && on != off) { const bool yes = (online == on) != no; out.push_back(std::string(yes ? "Yes" : "No") + ", I am " + (online ? "online." : "offline.")); return true; }
    if (!asks || !how || !say) { return false; }
    std::string word;  //what's pronounced: the last word in it that's no one who does it
    std::function<void(uint32_t)> last1 = [&](uint32_t x) {
      const Term y = terms.Get(x);
      if (y.k == TK::App) { for (size_t i = 0; i < y.args.size(); i++) { last1(y.args[i]); } return; }
      const uint32_t n = Speaker::NodeOf(x);
      const std::string w = n ? tree.Spell(terms.Get(x).s) : Lower(Learned::Plain(x));
      if (n != CORE(pronouncing) && n != CORE(you) && n != CORE(how) && World::BranchNodeOf(x) != CORE(determiner) && !World::IsTagSym(x)) { word = w; }
    };
    last1(say);
    for (const std::string& w : ws) { if (Lower(w) != Lower(word) && std::ranges::any_of(lex.Analyze(Lower(w)), [&](const Analysis& a) { return a.lemma == word; })) { word = Lower(w); } }  //wolves, not wolf
    if (word.empty()) { return false; }
    const std::vector<Sounded> s = SoundKnown(word) ? std::vector<Sounded>{} : Pronounced(word);
    if (const std::string known = SoundKnown(word) ? SoundsSaid(word) : ""; !known.empty()) { out.push_back(known); return true; }
    if (s.empty() && wanted.contains(word) && netErr.empty()) { later.push_back({word, text}); out.push_back("I will look it up."); return true; }
    //out.push_back(s.empty() ? "I do not know." : s[0].ipa);
    const std::string guess = s.empty() ? SoundsSaid(word) : s[0].ipa;  //its page, or by its letters: Probably /flɔɹp/.
    out.push_back(guess.empty() ? "I do not know." : guess);
    return true;
  }

  /******************** LOOKING UP ***********************/
  /* A reader that meets a word it doesn't know can look it up. curious: Understand looks up each unknown word (a capital mid-sentence is a
     name: not looked up. PROBLEM: speech has no capitals): in its own dictionary, then the sources (ITS OWN DICTIONARY, PLACING WORDS).
     Irregular forms are the language's (irregular.txt: built => build) */
  bool curious = false;

  /* Is toks[i] said without a determiner (adjectives between skipped)? A bare singular is a name or a mass (John,
     water), a kind takes one (the john, a pig) */
  bool Bare(const std::vector<std::string>& toks, int i) {
    for (int j = i - 1; j >= 0; j--) {
      std::string w = Lower(toks[j]);
      if (!InBranch(w, "determiner").empty() || w.ends_with("'s")) { return false; }
      if (InBranch(w, "adjective").empty()) { return true; }
    }
    return true;
  }
  /* A word known only as a step on another's way up (canine, met looking up wolf), not looked up itself: its
     other parts of speech (canine the adjective) are still to learn */
  std::set<std::string> looked;  //words looked up
  //Does the parser know tok (some reading that isn't a guess)?
  bool KnownWord(const std::string& tok) {
    if (std::isdigit((unsigned char)tok[0]) || tok == "?") { return true; }
    Scratch tried;  //(Term.h LETTING TERMS GO)
    for (const LexItem& li : lex.Lookup(tok, false)) { if (TermStr(li.term).find('*') == std::string::npos) { return true; } }
    return false;
  }
  //Concepts word names in branch (noun, action, adjective, adverb)
  std::vector<uint32_t> InBranch(const std::string& word, const std::string& branch) {
    std::vector<uint32_t> out;
    for (uint32_t s : tree.SensesOf(word)) {
      uint32_t n = tree.senses[s].node;
      if (tree.Branch(n) != branch || tree.senses[s].types.empty()) { continue; }
      if (branch == "noun" && CORE(aspect) && tree.IsAnc(n, CORE(aspect))) { continue; }  //material, purpose: slot keys
      out.push_back(n);
    }
    return out;
  }
  //What's worked out of a concept is kept by what it is, not by its number alone: a sentence unheard gives its numbers back, to be another's
  using ByWhat = std::tuple<uint32_t, uint32_t, std::string>;
  static ByWhat KeptBy(uint32_t n) { return {n, tree.nodes[n].parent, tree.Name(n)}; }
  //Is n its word only among its own kind (period: a language mechanism), and the word commonly something else?
  bool Special(uint32_t n) { return IsNoun(n) && SaidAs(n, "thing") && !tree.nodes[n].props.contains("from") && tree.IsAnc(n, CORE(mechanism)); }
  static bool SaidAs(uint32_t n, const std::string& type) { return std::ranges::any_of(tree.senses[tree.nodes[n].name].types, [&](const auto& t) { return wtypes.types[t.first].name == type; }); }
  /* May the word of n mean something else here? It's never been heard as n, and what's said with it (with) has nothing to do with n: a
     period of time, to one who only knows the mark. One the dictionary says which of its page's meanings it is (meaning 1)
     is weighed with the others there (WHICH IS MEANT) */
  bool Doubted(uint32_t n, const std::vector<uint32_t>& with) const {
    if (!IsNoun(n) || !SaidAs(n, "thing") || !tree.nodes[n].heard.empty() || tree.nodes[n].props.contains("from") || tree.nodes[n].props.contains("meaning") || (CORE(aspect) && tree.IsAnc(n, CORE(aspect)))) { return false; }
    const uint32_t up = tree.nodes[n].parent;
    if (!up || up == CORE(thing) || with.empty()) { return false; }
    const auto about = [&](uint32_t c) { return c != n && (tree.Is(c, up) || tree.Sim(n, c) > 0 || tree.Linked(up, c)); };
    if (std::ranges::any_of(with, about)) { return false; }
    return std::ranges::none_of(context.act, [&](const auto& c) { return c.second > 0 && tree.nodes[c.first].live && about(c.first); });
  }
  //The things and doings words name
  static std::vector<uint32_t> Named(const std::vector<std::string>& words) {
    std::vector<uint32_t> out;
    for (const std::string& w : words) { std::string b; for (uint32_t br : {CORE(noun), CORE(action)}) { for (uint32_t n : Gist::Nodes(w, br, b)) { out.push_back(n); } } }
    return out;
  }
  /* LookUp learns a word from its page, or its form's (PLACING WORDS): 0 if there's none, or it's sent for */
  /* GLOSSARY: a language's words for concepts the dictionary may lack (Data/lang/<lang>/glossary.txt).
     A word met in either language is learned from its line: the concept known by its key, else looked up
     by its English word, else put under the line's parent; then given the language's word. LookUp uses it
     for a language that isn't English, and translating for every word one of the two languages lacks */
  struct GlossEntry { std::string word, types, gram, key, parent, english; };
  std::map<std::string, std::vector<GlossEntry>> glossaries;
  const std::vector<GlossEntry>& Glossary(const std::string& lang) {
    if (auto it = glossaries.find(lang); it != glossaries.end()) { return it->second; }
    std::vector<GlossEntry>& out = glossaries[lang];
    std::ifstream in(dir + "/lang/" + lang + "/glossary.txt");
    auto trim = [](std::string s) {
      while (!s.empty() && s.back() == ' ') { s.pop_back(); }
      while (!s.empty() && s.front() == ' ') { s.erase(0, 1); }
      return s;
    };
    bool comment = false;
    for (std::string l; std::getline(in, l);) {
      if (l.starts_with("/*")) { comment = true; }
      if (comment || l.empty() || l.starts_with("//")) { if (l.find("*/") != std::string::npos) { comment = false; } continue; }
      size_t c = l.find(": "), e = l.find(" = "), at = l.find('@', e == std::string::npos ? 0 : e);
      if (c == std::string::npos || e == std::string::npos || at == std::string::npos || c > e) { std::cerr << "glossary.txt (" << lang << "): bad line " << l << "\n"; continue; }
      GlossEntry g;
      g.word = l.substr(0, c);
      g.types = trim(l.substr(c + 2, e - c - 2));
      if (size_t p = g.types.find('('); p != std::string::npos) { g.gram = g.types.substr(p + 1, g.types.find(')') - p - 1); g.types = trim(g.types.substr(0, p)); }
      g.key = trim(l.substr(e + 3, at - e - 3));
      g.parent = trim(l.substr(at + 1));
      g.english = g.key;
      if (size_t k = g.parent.find(": "); k != std::string::npos) { g.english = trim(g.parent.substr(k + 2)); g.parent = trim(g.parent.substr(0, k)); }
      out.push_back(g);
    }
    return out;
  }
  //The concept of tok, a word (any form of it) of the language read, learned from language lang's glossary: its
  //English word when English is read, else lang's own. 0 if it has no line
  uint32_t FromGlossary(const std::string& tok, const std::string& lang) {
    std::string low = Lower(tok);
    std::set<std::string> bases{low};
    for (auto& [stem, form] : lex.Unending(low)) {
      bases.insert(stem);
      for (auto& [st, f] : lex.Unending(stem)) { if (f == lex.BuiltOn(form)) { bases.insert(st); } }  //chassait: chassons: chasser
      for (auto& [k, f] : lex.formsOf) { if (f == stem) { bases.insert(k.first); } }  //jetait: jetons: jeter (Lexicon.h BUILT FORMS)
    }
    for (auto& [k, f] : lex.formsOf) { if (f == low) { bases.insert(k.first); } }
    if (!language) { if (const auto it = lex.irregular.find(low); it != lex.irregular.end()) { for (const Analysis& a : it->second) { bases.insert(a.lemma); } } }  //wolves
    for (const GlossEntry& g : Glossary(lang)) {
      if (!bases.contains(language ? g.word : g.english)) { continue; }
      int lg = tree.LangId(lang), was = language;
      std::string branch = tree.Branch(Concept(g.parent));
      auto known = [&]() -> uint32_t {
        for (const std::string& w : {g.key, g.english}) { for (uint32_t n : InBranch(w, branch)) { return n; } }
        return 0;
      };
      uint32_t n = known();
      if (!n) {
        language = 0;  //its English word
        LookUp(g.english);
        language = was;
        n = known();
      }
      if (!n) { n = Define(g.english, g.parent, g.types); }
      if (!n) { return 0; }
      if (!tree.WordFor(n, lg)) {
        uint32_t s = tree.AddSynonym(g.word, n, g.types, err, lg);
        if (s && g.gram == tree.Name(CORE(feminine))) { tree.senses[s].gram = CORE(feminine); }
      }
      return n;
    }
    return 0;
  }
  //Learns from the glossaries the words of text either language, the one read and to, has no word for
  void Glossed(const std::string& text, const std::string& to) {
    for (const std::string& lang : {Language(), to}) {
      if (Glossary(lang).empty()) { continue; }
      int lg = tree.LangId(to);
      for (const std::string& w : Tokenize(text)) {
        bool lacks = !KnownWord(w);
        for (const LexItem& li : lacks ? std::vector<LexItem>{} : lex.Lookup(w, false)) {
          uint32_t s = Parser::HeadSense(li.term);
          lacks |= s && !tree.WordFor(tree.senses[s].node, lg);
        }
        if (lacks) { FromGlossary(w, lang); }
      }
    }
  }
  uint32_t LookUp(const std::string& word) {
    Hold whole;
    if (language) {  //FOREIGN WORDS
      const std::string low = Lower(word);
      if (!Reachable() || Have(low)) { looked.insert(Language() + ":" + low); }
      if (WordSources().empty()) { return FromGlossary(word, Language()); }
      const uint32_t n = FromEntries(low);
      if (n || (lackNow.contains(low) && Reachable())) { return n; }
      return FromGlossary(word, Language());
    }
    std::string low = Lower(word);
    looked.insert(low);
    if (const uint32_t n = NotedAs(low)) { return n; }  //told of once, and let go (FORGETTING A WORD)
    return FromEntries(low);  //PLACING WORDS
  }
  //action.trans, action.intrans at 0.5 => action.trans@0.5, action.intrans@0.5
  static std::string Weighted(const std::string& types, float w) {
    if (w >= 0.99f) { return types; }
    char buf[16];
    std::snprintf(buf, sizeof buf, "@%.2g", w);
    std::string out;
    for (const std::string& t : SplitTrim(types, ',')) {
      const size_t at = t.find('@');  //one with a weight of its own (action.sent@0.3): both
      char both[16];
      if (at != std::string::npos) { std::snprintf(both, sizeof both, "@%.2g", w * std::strtof(t.c_str() + at + 1, nullptr)); }
      out += Sep(out, ", ") + (at == std::string::npos ? t + buf : t.substr(0, at) + both);
    }
    return out;
  }
  //What its entry says word means first, "" if there's none
  std::string Gloss(const std::string& word) {
    if (const Entry* e = Have(Lower(word)); e && e->there) { for (const Meant& m : e->means) { if (m.lang == "en" && m.forms.empty() && !m.text.empty()) { return m.text; } } }
    return "";
  }
  //He or she: 'm', 'f', 0 for word as its meaning says (a name: John; a kind: queen)
  char SexOf(const std::string& word, bool name) {
    if (name) { return lex.NameSex(word); }
    LookUp(word);
    std::string b;
    for (uint32_t n : Gist::Nodes(Lower(word), CORE(noun), b)) { for (uint32_t k = n; k && k != CORE(person) && k != CORE(animal) && k != CORE(thing); k = tree.nodes[k].parent) { if (const char c = World::KindSex(k)) { return c; } } }
    return 0;
  }
  //He or she by the dictionary: 'm', 'f' for a kind linked to male or female (girl: thing +female), 0 if neither
  char KindSex(const std::string& word) {
    for (uint32_t n : InBranch(word, "noun")) { if (tree.Is(n, CORE(male))) { return 'm'; } if (tree.Is(n, CORE(female))) { return 'f'; } }
    return 0;
  }
  //What a word joined to the one before can be (grammar.txt joined: 'd => would, had), empty if it isn't one
  std::vector<std::string> Expansions(const std::string& form) { return lex.JoinedWords(form); }
  //The particles verb takes before its object (Parser.h Settle): the dictionary's, else grammar.txt's particles-guessed
  //for a verb not known or looked up, with none listed
  std::vector<std::string> Particles(const std::string& verb) {
    for (uint32_t n : InBranch(verb, "action")) {
      if (const Prop* p = tree.PropOf(n, "particles")) { return p->words; }
      if (!tree.nodes[n].props.contains("from")) { return {}; }
    }
    return lex.Role("particles-guessed");
  }

  /******************** READING DEFINITIONS ***********************/
  /* A word looked up comes with what it means: its definition, read as a sentence about its kind, believed as a
     reference work says it (TRUST_REFERENCE; Entity::reference: background, not part of the story told, not on its
     timeline). The definition is the gloss before its first ; (examples in quotes follow, or more said loosely:
     used as a building material). "any of various X" says what all of them are:
       wolf: any of various predatory carnivorous canine mammals of North America and Eurasia that usually hunt in
             packs => wolves are predatory carnivorous canine mammals of North America and Eurasia that usually ...
       pig: domestic swine => a pig is a domestic swine
       house: a dwelling that serves as living quarters for one or more families => a house is a dwelling that ...
     Words in a definition it doesn't know are looked up too, but their definitions aren't read (one level deep).
     PROBLEM: nouns only (a verb's gloss is a verb phrase: blow = exhale hard: to blow is to exhale hard); the first
     sense only; mass nouns get "a" (a straw is a plant fiber); what's after the ; is left unread */
  int defining = 0;  //reading a definition now
  uint32_t near = 0;  //the concept being defined: words in its definition are taken in the sense that fits it

  //The sentence a definition makes about the noun base
  std::string SaidOf(const std::string& base, const std::string& gloss) {
    std::string g = gloss.substr(0, gloss.find(';'));
    while (!g.empty() && (g.back() == '.' || g.back() == ' ')) { g.pop_back(); }
    if (g.size() > 1 && std::isupper((unsigned char)g[0]) && !std::isupper((unsigned char)g[1])) { g[0] = std::tolower((unsigned char)g[0]); }  //Any of ...
    for (size_t a = g.find('('); a != std::string::npos; a = g.find('(')) {  //(of animals): asides
      size_t b = g.find(')', a);
      g.erase(a, b == std::string::npos ? std::string::npos : b - a + 1);
    }
    for (const char* x : {"e.g.", "etc.", "i.e."}) { for (size_t a = g.find(x); a != std::string::npos; a = g.find(x)) { g.erase(a, std::strlen(x)); } }
    std::string d;
    for (const std::string& w : SplitTrim(g, ' ')) { if (!w.empty()) { d += Sep(d) + w; } }
    if (d.empty()) { return ""; }
    for (const char* any : {"any of various ", "any of several ", "any of numerous ", "any of a number of ", "any of many ", "any of the ", "any of "}) {
      if (d.starts_with(any)) { return Speaker::Inflect(base, Speaker::PLURAL) + " are " + d.substr(std::strlen(any)); }
    }
    bool det = d.starts_with("a ") || d.starts_with("an ") || d.starts_with("the ");
    return Speaker::Article(base) + " " + base + " is " + (det ? "" : Speaker::Article(d) + " ") + d;
  }
  //Reads word's definition d, as said by by. false: it didn't parse whole
  static constexpr int LONG_DEF = 25;  //words: longer, only what it turns on is taken (Define.h). Reading one takes the mind's own time
  bool ReadDefinition(const std::string& word, const std::string& d, const std::string& by) {
    Speaking english(*this, "en");  //what defines a word is in English, whatever's being spoken
    if (d.empty() || Source1::Words(d).size() > LONG_DEF) { return false; }
    uint32_t src = Source(by);
    world.ents[src].reference = true;  //no one a pronoun in the story could mean (World::Pronoun)
    if (world.ents[src].trust == TRUST_PERSON && by != NOTES) { world.ents[src].trust = TRUST_REFERENCE; }
    defining++;
    uint32_t was = near;
    near = 0;
    for (uint32_t n : InBranch(Lower(word), "noun")) { near = n; }
    const uint32_t of = near;
    const std::set<std::string> had = of ? HasOwn(of) : std::set<std::string>{};
    std::vector<Reading> rs = Hear(by, d);
    if (of && FromPage(of)) { for (const std::string& s : HasOwn(of)) { if (!had.contains(s)) { HeardOf(of).read.insert(s); } } }  //FORGETTING A WORD
    if (std::getenv("TAI_DEF")) { for (const Reading& r : rs) { std::cerr << "  def " << word << ": " << r.text << "\n"; } }  //FOR TESTING
    near = was;
    defining--;
    return rs.size() == 1 && rs[0].full;
  }

  /******************** ARTICLES (Article.h) ***********************/
  /* What a source of topics says of a kind is read as its definition is: background, the source's word (its trust: Data/sources), never
     something that happened. Only the opening, a sentence at a time (Read1), with the words it lacks looked up first. Taken from a
     sentence is only what it says of kinds in general (World.h InKinds): how it was once, who did it and what's said to the reader are
     left. It and they are what the sentence before was about, the topic when a paragraph opens; after one that wasn't understood and
     was about something else, no one knows, so nothing's taken. What's held more surely stands (Lesson::Against).
     Kept is what was taken, as this mind says it (Entry.says), with the version it's from; not the article.
     PROBLEM: what's said in passing (some, in a few places) weighs as much as what it opens with */
  struct Reading1 {
    Article a;
    std::string key;              //SOURCE/topic
    bool fresh = false;           //as it was sent: what's taken is to be kept
    size_t at = 0;
    uint32_t node = 0, they = 0;  //the topic, and what it and they mean now
    uint32_t topic = 0;           //the topic as many: PLURAL(hedgehog), gold
    bool some1 = false, somes = false;  //the last sentence spoke of one of something, of many: who it, they could be if it isn't clear
    int own = 0;                  //the sentence being read has a subject of its own that they (2) or it (1) could be: 0 none
    std::vector<uint32_t> taken;
  };
  //What's kept of topic, article or none; nullptr: never asked
  const Entry* HaveAbout(const std::string& topic) {
    const Entry* no = nullptr;
    for (Source1* s : SourcesOf("topics")) { if (const Entry* e = Kept(*s, topic)) { if (e->there) { return e; } no = e; } }
    return no;
  }
  //Wants an article of topic: false if it can't be asked for, or was
  bool WantAbout(const std::string& topic, bool name = false) {
    if (!Source1::Askable(topic) || secret.contains(Lower(topic))) { return Fail(false, "that isn't a word to ask anyone about"); }
    if (!online) { return Fail(false, "I was told to stay offline"); }
    if (noNetwork) { return Fail(false, "there's no network here"); }
    const std::vector<Source1*> from = SourcesOf("topics");
    if (from.empty() || HaveAbout(topic) || std::ranges::all_of(from, [&](Source1* s) { return unanswered.contains(s->name + "/" + topic); })) { return Fail(false, "there's no article about " + topic); }
    topics.insert(topic);
    if (name) { names.insert(topic); }
    return true;
  }
  //The kind topic names, or 0: the one that's a thing, not what's done
  uint32_t TopicNode(const std::string& topic) {
    const std::vector<uint32_t> ns = InBranch(Lower(topic), "noun");
    return ns.empty() ? 0 : ns[0];
  }
  static bool SaidMany(uint32_t n) { return lex.InRole("plural", Lower(tree.Spell(tree.nodes[n].name))); }  //cattle
  static uint32_t AsMany(uint32_t n) { return tree.Flag(n, "mass") || SaidMany(n) ? NodeWord(n) : MkApp(MkTag("PLURAL"), {NodeWord(n)}); }
  //Begins to read the article e says of the kind n: as it was sent, or as it was taken before
  Reading1 Open1(const Entry& e, uint32_t n) {
    Reading1 r;
    r.key = e.source + "/" + e.word;
    r.a.topic = e.word;
    r.a.title = e.title.empty() ? e.word : e.title;
    r.a.source = e.source;
    r.a.version = e.version;
    r.a.several = e.several;
    r.fresh = !e.raw.empty();
    if (r.fresh) { r.a.lines = Article::Sentences(e.raw, Sources()[e.source].shorts); }
    else { for (const std::string& x : e.says) { r.a.lines.push_back({x, true}); } }
    r.node = n;
    r.they = r.topic = AsMany(n);
    return r;
  }
  //What was taken, in the words it was said with
  std::string SayTaken(uint32_t t) {
    const bool was = std::exchange(Speaker::asHeard, true);
    const std::string s = SayTerm(t);
    Speaker::asHeard = was;
    return s;
  }
  //Read to its end: kept as what was taken, said by this mind so that it reads back the same; never the article
  void Close1(const Reading1& r) {
    if (!r.fresh) { return; }
    Speaking english(*this, "en");
    Entry& e = looked1[r.key];
    e.raw.clear();
    e.says.clear();
    for (uint32_t x : r.taken) {
      const std::string s = SayTaken(x);
      Heard h = HeardIn(r.a, s);
      const Reading g = h.Done() ? Reading{} : ::ReadAside(h.Next());
      if (g.full && g.terms.size() == 1 && world.InKinds(g.terms[0]) == x) { AddNew(e.says, s); }
    }
    unkept.insert(r.key);
  }
  //The noun a phrase turns on: place, of a big place in the north which is old; 0 if none
  static uint32_t NounOf(uint32_t t) {
    for (int i = 0; i < 20 && IsApp(t); i++) {
      const uint32_t h = World::NodeOf(World::Head(t));
      if (!IsApp(t, 1) && !(IsApp(t, 2) && (IsPreposition(h) || lex.InRole("relative", Lower(std::string(World::Name(World::Head(t)))))))) { return 0; }
      t = World::Arg(t, 1);
    }
    const uint32_t n = World::NodeOf(t);
    return n && IsNoun(n) ? n : 0;
  }
  //Is what it's about someone or somewhere called so (in Turkey, never a turkey)? The Sun, the Moon are what they're called
  bool NamesOne(const Entry& e) {
    std::string big = e.word, text = e.raw;
    if (big.empty()) { return false; }
    big[0] = std::toupper((unsigned char)big[0]);
    std::ranges::replace(text, '\n', ' ');
    int name = 0;
    std::string was = ".";
    for (const std::string& w : SplitTrim(text, ' ')) {
      const std::string own = Learned::Tokens(w).empty() ? w : Learned::Tokens(w)[0];
      if (own == e.word) { return false; }
      if (own == big && std::isalpha((unsigned char)was.back()) && InBranch(was, "determiner").empty()) { name++; }  //not opening a sentence
      was = w.empty() ? "." : w;
    }
    return name > 0;
  }
  /* Which of the kinds topic names the article is about, by what it opens with (a bat is a mammal: not the tool); 0: none of them, it's
     about something else called so. One kind only: that */
  uint32_t KindMeant(const Entry& e) {
    Speaking english(*this, "en");
    const std::vector<uint32_t> ns = InBranch(Lower(e.word), "noun");
    if (NamesOne(e)) { return 0; }
    if (ns.size() < 2) { return ns.empty() ? 0 : ns[0]; }
    uint32_t may = 0;
    for (uint32_t n : ns) {
      Reading1 r = Open1(e, n);
      if (r.a.lines.empty()) { return n; }
      Heard h = HeardIn(r.a, r.a.lines[0].text);
      const std::vector<std::string> ws = h.Done() ? std::vector<std::string>{} : h.Next();
      bool said = false, against = false;
      for (const std::vector<std::string>& w : ws.empty() || ws.size() > LONG_LINE ? std::vector<std::vector<std::string>>{} : Readings(ws)) {
        const Reading g = ::ReadAside(w);
        bool bad = false;
        if (!g.full || g.terms.size() != 1) { continue; }
        for (uint32_t x : Simply(r, Standing(r, g.terms[0], true, bad))) {
          const uint32_t c = World::Arg(x, 1), y = !bad && IsApp(c, 2) && World::NodeOf(World::Head(c)) == CORE(being) ? NounOf(World::Arg(c, 2)) : 0;
          if (!y) { continue; }
          said = true;
          if (tree.Is(n, y)) { return n; }
          const World::Prior p = World::Known(MkApp(MkTag("PRESENT"), {MkApp(World::W(CORE(being)), {MkApp(World::W(CORE(a)), {NodeWord(n)}), MkApp(World::W(CORE(a)), {NodeWord(y)})})}));
          against |= p.clash;
        }
        break;
      }
      if (!may && (!said || !against)) { may = n; }
    }
    return may;
  }
  //A sentence heard as one, a capital that only starts it made small: one it has elsewhere too
  Heard HeardIn(const Article& a, const std::string& text) {
    Heard h = ::Hear(text);
    h.one = true;
    if (h.toks.empty() || h.toks[0].size() < 2 || !std::isupper((unsigned char)h.toks[0][0]) || std::isupper((unsigned char)h.toks[0][1])) { return h; }
    if (std::ranges::any_of(a.lines, [&](const Article::Line& l) { return l.text.contains(" " + h.toks[0]); })) { return h; }
    h.toks[0][0] = std::tolower((unsigned char)h.toks[0][0]);
    return h;
  }
  static constexpr int LONG_LINE = 25;  //words: longer ones aren't read
  //Wants the words its sentences have that aren't known: are any on their way?
  bool WantWords(const Article& a) {
    const auto had = puzzles;
    const auto lacked = lackNow;  //nor is what's being heard waiting for them
    const auto used = uses;       //nor is what someone said taken otherwise for how an article says it
    const auto chose = chosen;
    defining++;  //in passing: no one's asked what they mean, nor told what they are
    for (const Article::Line& l : a.lines) { if (Heard h = HeardIn(a, l.text); h.toks.size() <= LONG_LINE) { LookUpAll(h); } }
    defining--;
    puzzles = had;
    lackNow = lacked;
    for (const auto& [w, u] : used) { uses[w] = u; }
    for (auto& [k, c] : chosen) { if (const auto it = chose.find(k); it != chose.end()) { c = it->second; } else { c.fresh = false; } }
    return !wanted.empty();
  }
  //Some, most, all said by themselves
  static bool HowMany(uint32_t t) { Share s; return World::T(t).k == TK::Sym && IsDeterminer(World::NodeOf(t)) && World::ShareOf(t, s); }
  static bool Many(uint32_t t) { return World::HeadIs(t, "PLURAL") || (t && !IsApp(t) && SaidMany(World::NodeOf(t))); }
  //t with it and they as what they mean, the topic's the as a, and what's theirs as what they have. bad: someone else is meant
  /* These birds: the topic, if it's one. 0: it isn't clear. PROBLEM: these words, this material, those the last sentence spoke of, are
     only the ones it described, not any of them: left */
  uint32_t PointedAt(const Reading1& r, uint32_t n) {
    const bool many = World::HeadIs(n, "PLURAL");
    const uint32_t k = World::NodeOf(World::KindWord(n)), on = r.they ? World::NodeOf(World::KindWord(r.they)) : 0;
    if (!k || !IsNoun(k)) { return 0; }
    const uint32_t is = on && on != k && tree.Is(on, k) ? r.they : 0;
    return !is ? 0 : many || !World::HeadIs(is, "PLURAL") ? is : MkApp(World::W(CORE(a)), {World::Arg(is, 1)});
  }
  //What sentence t spoke of, for the next
  void Met(Reading1& r, uint32_t t) {
    r.some1 = r.somes = false;
    const auto look = [&](auto&& me, uint32_t x) -> void {
      if (!IsApp(x)) { const uint32_t n = World::NodeOf(x); if (n && IsNoun(n) && !IsPronoun(n)) { r.some1 = true; } return; }
      const uint32_t k = World::NodeOf(World::KindWord(x));
      if (World::HeadIs(x, "PLURAL")) { r.somes = true; } else if (IsApp(x, 1) && World::Definiteness(World::Head(x)) == 'i') { r.some1 = true; }
      if (k && IsNoun(k) && !IsPronoun(k)) { return; }
      for (int i = 1; i <= World::Arity(x); i++) { me(me, World::Arg(x, i)); }
    };
    if (t) { look(look, t); } else { r.some1 = r.somes = true; }  //not understood: anyone
  }
  uint32_t Standing(const Reading1& r, uint32_t t, bool subject, bool& bad) {
    const Term x = World::T(t);
    if (x.k == TK::App && x.args.size() == 3 && World::NodeOf(x.args[0]) == CORE(meaning) && World::IsClause(x.args[2]) && !IsApp(x.args[1]) && lex.InRole("pointing-one", Lower(std::string(World::Name(x.args[1]))))) {
      return Standing(r, x.args[2], true, bad);  //this means that they eat meat: they do
    }
    if (const uint32_t own = x.k == TK::App && x.args.size() == 3 && subject && World::NodeOf(x.args[0]) == CORE(being) && IsApp(x.args[1], 1) && !IsApp(x.args[2]) && IsAdjective(World::NodeOf(x.args[2])) ? World::NodeOf(World::Head(x.args[1])) : 0; own && tree.PropOf(own, "owner")) {  //their teeth are sharp: they have sharp teeth
      const std::vector<std::string>& ow = tree.PropOf(own, "owner")->words;
      const uint32_t what = World::Arg(x.args[1], 1), who = ow.empty() ? 0 : World::Concept(ow[0]);
      if ((who == CORE(it) || who == CORE(them)) && World::KindWord(what)) {
        const bool many = World::HeadIs(what, "PLURAL");
        const uint32_t with = MkApp(x.args[2], {what});
        return MkApp(World::W(CORE(having)), {Standing(r, World::W(who), true, bad), many || tree.Flag(World::NodeOf(World::KindWord(what)), "mass") ? with : MkApp(World::W(CORE(a)), {with})});
      }
    }
    const uint32_t one = IsApp(r.they, 1) && World::HeadIs(r.they, "PLURAL") ? MkApp(World::W(CORE(a)), {World::Arg(r.they, 1)}) : r.they;
    if (x.k != TK::App) {
      const uint32_t n = World::NodeOf(t);
      if (subject && HowMany(t)) { bad |= !Many(r.they); return Many(r.they) ? MkApp(t, {r.they}) : t; }  //some live in trees
      if (n && lex.InRole("pointing", Lower(std::string(World::Name(t))))) { bad = true; }
      if (!n || !IsPronoun(n)) { return t; }
      if (!subject && (n == CORE(them) ? r.own == 2 : n == CORE(it) && r.own == 1)) { bad = true; }  //cloves have skin on them: on whom?
      if (!r.they && !r.own && ((n == CORE(them) && !r.somes && Many(r.topic)) || (n == CORE(it) && !r.some1 && !Many(r.topic)))) { return r.topic; }  //a thick shell covers its body. they ...: no one else is many
      if (n == CORE(it)) { bad |= !r.they; return r.they ? one : t; }
      if (n == CORE(them)) { bad |= !r.they || (!IsApp(r.they) && !SaidMany(World::NodeOf(r.they))); return r.they ? r.they : t; }
      const Prop* ref = tree.PropOf(n, "refers");
      if ((ref && IsIn(std::string("animal"), ref->words)) || n == CORE(me) || n == CORE(you) || tree.PropOf(n, "includes")) { bad = true; }  //he, she, we
      return t;
    }
    const uint32_t h = World::NodeOf(World::Head(t));
    if (h == CORE(of) && x.args.size() == 3 && HowMany(x.args[1])) {  //most of them, most of the wolves
      const uint32_t o = x.args[2], in = World::NodeOf(o) == CORE(them) ? r.they : IsApp(o, 1) && World::NodeOf(World::Head(o)) == CORE(the) && World::NodeOf(World::KindWord(World::Arg(o, 1))) == r.node ? World::Arg(o, 1) : 0;
      if (Many(in)) { return MkApp(x.args[1], {in}); }
    }
    if (h && x.args.size() == 2 && IsDeterminer(h)) {
      if (h == CORE(the) && World::NodeOf(World::KindWord(x.args[1])) == r.node) {  //the wolf, the spiders: any of them
        const uint32_t in = Standing(r, x.args[1], false, bad);
        return World::HeadIs(in, "PLURAL") || tree.Flag(r.node, "mass") ? in : MkApp(World::W(CORE(a)), {in});
      }
      if (lex.InRole("pointing", Lower(World::Name(x.args[0])))) {
        if (const uint32_t is = PointedAt(r, x.args[1])) { return is; }
        bad = true;
      }
      if (tree.PropOf(h, "owner")) { bad |= subject; return Standing(r, x.args[1], false, bad); }
    }
    std::vector<uint32_t> as;
    const bool verb = h && !IsDeterminer(h) && !World::IsTagSym(x.args[0]);
    for (size_t i = 1; i < x.args.size(); i++) { as.push_back(Standing(r, x.args[i], verb ? i == 1 : subject, bad)); }
    return MkApp(IsApp(x.args[0]) ? Standing(r, x.args[0], false, bad) : x.args[0], as);
  }
  //Being, of nothing: a misreading (sugar is been)
  static bool NoOneIs(uint32_t t) {
    if (!IsApp(t)) { return false; }
    const Term x = World::T(t);
    return (World::NodeOf(x.args[0]) == CORE(being) && std::ranges::any_of(x.args, [](uint32_t a) { return World::Name(a) == "_"; })) || std::ranges::any_of(x.args, NoOneIs);
  }
  //The first word in t that isn't known, "": none
  static std::string UnknownIn(uint32_t t) {
    const Term x = World::T(t);
    if (x.k == TK::App) { for (uint32_t a : x.args) { if (const std::string w = UnknownIn(a); !w.empty()) { return w; } } return ""; }
    std::string n = World::Name(t);
    const bool un = n.ends_with("*") && (n.ends_with("**") || !std::isupper((unsigned char)n[0]));
    while (n.ends_with("*")) { n.pop_back(); }
    return un ? n : "";
  }
  //Y as one or some of them: insect that lives in colonies => an insect that ...; insects, clothing as they are
  uint32_t AnyOf(uint32_t y) {
    const Term x = World::T(y);
    if (x.k == TK::App && x.args.size() == 3 && !World::IsTagSym(x.args[0])) { return MkApp(x.args[0], {AnyOf(x.args[1]), x.args[2]}); }
    if (World::HeadIs(y, "PLURAL") || (x.k == TK::App && IsDeterminer(World::NodeOf(x.args[0])))) { return y; }
    const uint32_t n = World::NodeOf(World::KindWord(y));
    return n && tree.Flag(n, "mass") ? y : MkApp(World::W(CORE(a)), {y});
  }
  /* What a sentence says of kinds, put as it's held: a shoe is a type of footwear: is footwear (grammar.txt definition-through, as in a
     definition); horses are a group of animals: animals (definition-group, of many only); a young chicken is called a chick: a chick is
     one; pigs or domestic pigs: the topic, if it's one of them */
  //There are also irregular galaxies: some are irregular. t itself: there are some, of which nothing's said; 0: not that
  static uint32_t ThereAre(uint32_t t) {
    const uint32_t as = t;
    t = CanonTerm(t);
    uint32_t c = World::HeadIs(t, "PRESENT") ? World::Arg(t, 1) : 0;
    bool there = false;
    while (IsApp(c, 1) && World::BranchNodeOf(World::Head(c)) == CORE(adverb)) { there |= World::NodeOf(World::Head(c)) == CORE(there); c = World::Arg(c, 1); }
    if (!there || !IsApp(c, 2) || World::NodeOf(World::Head(c)) != CORE(being)) { return 0; }
    const uint32_t s = World::Arg(c, 1), q = World::Arg(c, 2);
    if (!World::HeadIs(s, "PLURAL") || !IsAdjective(World::NodeOf(q)) || IsApp(q)) { return as; }
    return MkApp(MkTag("PRESENT"), {MkApp(World::W(CORE(being)), {MkApp(World::W(CORE(some)), {s}), q})});
  }
  std::vector<uint32_t> Simply(const Reading1& r, uint32_t t) {
    if (const uint32_t h = World::NodeOf(World::Head(t)); (h == CORE(and_) || h == CORE(because)) && World::IsClause(World::Arg(t, 1))) {  //they eat fish and live in caves: two; roots aren't green because ...: that they aren't
      std::vector<uint32_t> out;
      const uint32_t first = World::Subject(CanonTerm(World::Arg(t, 1)));
      for (int i = 1; i <= (h == CORE(and_) ? World::Arity(t) : 1); i++) {
        const uint32_t s = World::Subject(CanonTerm(World::Arg(t, i)));
        if (i > 1 && s != first && World::NodeOf(World::KindWord(s)) != r.node) { continue; }  //of something else: (made of a) thin and stretchy material like rubber
        for (uint32_t x : Simply(r, World::Arg(t, i))) { out.push_back(x); }
      }
      return out;
    }
    if (const uint32_t x = ThereAre(t)) { return x == t ? std::vector<uint32_t>{} : Simply(r, x); }
    if (!World::HeadIs(t, "PRESENT") || World::Arity(t) != 1) { return {t}; }
    uint32_t c = World::Arg(t, 1);
    for (Share w; IsApp(c, 1) && World::NodeOf(World::Head(World::Arg(c, 1))) == CORE(calling) && (World::ShareOf(World::Head(c), w) || World::NodeOf(World::Head(c)) == CORE(also));) { c = World::Arg(c, 1); }  //sometimes called a barge
    const uint32_t h = IsApp(c) ? World::NodeOf(World::Head(c)) : 0;
    const auto is = [&](uint32_t a, uint32_t b) { return MkApp(MkTag("PRESENT"), {MkApp(World::W(CORE(being)), {a, b})}); };
    const auto isOr = [&](uint32_t x) { return IsApp(x) && World::NodeOf(World::Head(x)) == CORE(or_); };
    if (h == CORE(calling) && IsApp(c, 3) && World::Name(World::Arg(c, 1)) == "_") {
      uint32_t of = World::Arg(c, 3), name = World::Arg(c, 2);
      Share sh;
      if (IsApp(of, 1) && World::ShareOf(World::Head(of), sh) && World::HeadIs(World::Arg(of, 1), "PLURAL")) { of = World::Arg(of, 1); }  //some teachers are called professors
      const uint32_t det = IsApp(name, 1) ? World::Head(name) : 0, in = det ? World::Arg(name, 1) : name;
      std::vector<uint32_t> out;
      for (int i = 1; i <= (isOr(in) ? World::Arity(in) : 1); i++) {  //a pup or puppy
        uint32_t w = isOr(in) ? World::Arg(in, i) : in;
        if (World::NodeOf(World::KindWord(w)) == r.node && w == World::KindWord(w)) { continue; }
        if (!det && !World::HeadIs(w, "PLURAL") && World::NodeOf(World::KindWord(w)) && !tree.Flag(World::NodeOf(World::KindWord(w)), "mass")) { continue; }  //called lamb: the meat, not the animal
        if (!det) {}
        else if (World::HeadIs(of, "PLURAL") || World::HeadIs(name, "PLURAL")) { w = World::HeadIs(w, "PLURAL") ? w : MkApp(MkTag("PLURAL"), {w}); }
        else { w = MkApp(World::W(CORE(a)), {w}); }
        out.push_back(is(w, of));
      }
      return out;
    }
    if ((h == CORE(being) || h == CORE(having)) && World::Arity(c) == 2 && IsApp(World::Arg(c, 1)) && World::NodeOf(World::Head(World::Arg(c, 1))) == CORE(and_)) {  //sheep and goats are animals: each is; not what they do, that may be together
      std::vector<uint32_t> out;
      const uint32_t all = World::Arg(c, 1);
      for (int i = 1; i <= World::Arity(all); i++) { for (uint32_t x : Simply(r, MkApp(World::Head(t), {MkApp(World::Head(c), {World::Arg(all, i), World::Arg(c, 2)})}))) { out.push_back(x); } }
      return out;
    }
    if (h != CORE(being) || !IsApp(c, 2)) { return {t}; }
    uint32_t a = World::Arg(c, 1), b = World::Arg(c, 2);
    if (isOr(a)) { for (int i = 1; i <= World::Arity(a); i++) { if (World::NodeOf(World::KindWord(World::Arg(a, i))) == r.node) { a = World::Arg(a, i); break; } } }
    const std::function<uint32_t(uint32_t)> through = [&](uint32_t x) -> uint32_t {
      if (!IsApp(x, 2)) { return x; }
      const uint32_t p = World::Arg(x, 1), y = World::Arg(x, 2);
      if (World::NodeOf(World::Head(x)) != CORE(of)) { return World::IsClause(x) ? x : MkApp(World::Head(x), {through(p), y}); }
      const uint32_t k = World::NodeOf(World::KindWord(p));
      if (!k || IsApp(World::KindWord(p))) { return x; }
      const std::string w = Lower(tree.Spell(tree.nodes[k].name));
      const bool many = World::HeadIs(a, "PLURAL"), theirs = World::HeadIs(y, "PLURAL");
      if (lex.InRole("definition-group", w)) { return many && theirs ? y : x; }
      if (lex.InRole("definition-member", w) || !lex.InRole("definition-through", w)) { return x; }
      return IsApp(p, 1) ? AnyOf(y) : x;
    };
    return {is(a, through(b))};
  }
  /* The ways a sentence may be read, whole first: without what's said in passing between commas before its verb (cats, also called
     domestic cats, are ...), and as far as a comma with a word like which or and after it (grammar.txt said-besides): what's left is so by itself */
  static bool Examples1(const std::string& w) { return lex.InRole("said-examples", Lower(w.substr(0, w.find(' ')))); }  //like, such as
  std::vector<std::vector<std::string>> Readings(const std::vector<std::string>& ws) {
    std::vector<std::vector<std::string>> out{ws};
    const std::string comma = lex.RoleWord("comma");
    std::vector<size_t> at;
    for (size_t i = 0; i < ws.size(); i++) { if (ws[i] == comma) { at.push_back(i); } }
    const auto is = [&](const std::string& w, const char* c) { return std::ranges::any_of(lex.Analyze(Lower(w)), [&](const Analysis& a) { return lex.HasClass(a.lemma, c); }); };
    std::vector<std::string> base = ws;
    if (at.size() > 1 && at[0] < 6 && at[1] + 1 < ws.size() && (is(ws[at[1] + 1], "aux") || is(ws[at[1] + 1], "verb")) && !is(ws[at[1] + 1], "conjunction")) {
      base.assign(ws.begin(), ws.begin() + at[0]);
      base.insert(base.end(), ws.begin() + at[1] + 1, ws.end());
      out.push_back(base);
    }
    for (size_t i = base.size(); i-- > 3;) {
      if (base[i] != comma || i + 1 >= base.size() || (!lex.InRole("said-besides", Lower(base[i + 1])) && !Examples1(base[i + 1]))) { continue; }  //not: if, unless, except
      const std::vector<std::string> to(base.begin(), base.begin() + i);
      if (Examples1(base[i + 1]) && !lex.InRole("definition-such", Lower(base[i + 1].substr(0, base[i + 1].find(' '))))) { out.clear(); }  //rain, like hail: not to like, nor a list to read on into
      out.push_back(to);
    }
    return out;
  }
  //What it means as said of kinds (is), or why it can't be taken
  std::string Taking(Reading1& r, const std::vector<std::string>& ws, uint32_t& t, std::vector<uint32_t>& is) {
    const Reading g = ::ReadAside(ws);
    if (!g.full || g.terms.size() != 1) { return "not understood"; }
    bool bad = false;
    const uint32_t s = World::Subject(g.terms[0]);
    r.own = !s || ws.empty() || !InBranch(Lower(ws[0]), "pronoun").empty() || IsPronoun(World::NodeOf(s)) || World::Name(s) == "_" ? 0 : World::HeadIs(s, "PLURAL") || (IsApp(s, 1) && (World::HeadIs(World::Arg(s, 1), "PLURAL") || SaidMany(World::NodeOf(World::Arg(s, 1))))) || SaidMany(World::NodeOf(s)) ? 2 : 1;
    t = Standing(r, g.terms[0], true, bad);
    r.own = 0;
    if (NoOneIs(t)) { return "not understood"; }
    if (bad) { return "it isn't clear who's meant"; }
    if (!Lesson::Tellable(t).empty()) { return "it isn't something told"; }
    if (const std::string w = UnknownIn(t); !w.empty()) { return "I don't know the word " + w; }
    const uint32_t src = Source(r.a.source);
    std::string why;
    std::vector<uint32_t> each;
    t = World::Examples(t, each);  //animals such as mice: and mice are animals
    each.insert(each.begin(), t);
    for (size_t i = 1; i < each.size(); i++) { if (const uint32_t k = world.InKinds(each[i]); k && Untaken(k, src).empty()) { is.push_back(k); } }
    for (uint32_t x : Simply(r, t)) {
      const uint32_t k = world.InKinds(x);
      const std::string w = k ? Untaken(k, src) : "it isn't said of a kind in general";
      if (w.empty()) { is.push_back(k); } else if (why.empty()) { why = w; }
    }
    return !is.empty() ? "" : why.empty() ? "it says nothing new" : why;
  }
  //Why k, said of kinds by src, isn't taken; "" it is
  std::string Untaken(uint32_t k, uint32_t src) {
    const uint32_t c = World::Arg(k, 1), b = IsApp(c, 2) && World::NodeOf(World::Head(c)) == CORE(being) ? NounOf(World::Arg(c, 2)) : 0;
    if (b && lex.InRole("definition-word", Lower(tree.Spell(tree.nodes[b].name)))) { return "it's about the word"; }
    bool clash = false, ok = false;
    if (const float opp = Lesson::Against(k, clash, true); opp > TrustIn(world, src) + 0.001f || clash) { return "I hold otherwise"; }
    Speaker().Say(k, ok);
    return ok ? "" : "I can't put it in words of mine";
  }
  /* Who it and they are in the next sentence: what this one (t, if it was understood) was about. The topic, said by itself; the subject
     otherwise, if it's a kind by itself. More was said of whom (bricks used outdoors, most of them, what they're called): not clear */
  uint32_t About(const Reading1& r, const Heard& h, uint32_t t) {
    const auto alone = [&](uint32_t x) { return !IsApp(x) || (IsApp(x, 1) && !IsApp(World::Arg(x, 1)) && (World::HeadIs(x, "PLURAL") || World::NodeOf(World::Head(x)) == CORE(a) || World::NodeOf(World::Head(x)) == CORE(the))); };
    if (!h.toks.empty() && std::ranges::any_of(InBranch(Lower(h.toks[0]), "determiner"), [](uint32_t n) { return tree.PropOf(n, "owner") != nullptr; })) { return r.they; }  //its shape is ...: still it
    if (t) {
      const uint32_t s = World::Subject(t), k = World::NodeOf(World::KindWord(s));
      if (!k || k == CORE(you) || tree.PropOf(k, "includes")) { return r.they; }  //you can wear them outside: still them
      if (!IsNoun(k) || !alone(s)) { return 0; }
      return k == r.node ? r.topic : AsMany(k);
    }
    const auto is = [&](size_t i, uint32_t n) { const std::string w = i < h.toks.size() ? Lower(h.toks[i]) : ""; return !w.empty() && (IsIn(n, InBranch(w, "noun")) || std::ranges::any_of(lex.Analyze(w), [&](const Analysis& a) { return IsIn(n, InBranch(a.lemma, "noun")); })); };
    const auto pro = [&](size_t i) { return i < h.toks.size() && std::ranges::any_of(InBranch(Lower(h.toks[i]), "pronoun"), [](uint32_t n) { return n == CORE(it) || n == CORE(them); }); };
    if (pro(0)) { return r.they; }
    for (size_t i = 0; i < 2; i++) {
      if (!is(i, r.node) || i + 1 >= h.toks.size()) { continue; }
      const std::string next = Lower(h.toks[i + 1]);
      if (h.comma[i] || std::ranges::any_of(lex.Analyze(next), [](const Analysis& a) { return lex.HasClass(a.lemma, "aux") || lex.HasClass(a.lemma, "verb"); })) { return r.topic; }
    }
    return 0;
  }
  //The next sentence, taken or left (why)
  void Read1(Reading1& r) {
    Speaking english(*this, "en");
    Article::Line& l = r.a.lines[r.at++];
    if (l.opens) { r.they = r.topic; }
    Heard h = HeardIn(r.a, l.text);
    const std::vector<std::string> ws = h.toks.size() > LONG_LINE || h.Done() ? std::vector<std::string>{} : h.Next();
    const uint32_t src = Source(r.a.source);
    world.ents[src].reference = true;
    if (const auto s = Sources().find(r.a.source); s != Sources().end()) { world.ents[src].trust = Sure{(float)s->second.lo, (float)s->second.hi}; }
    std::vector<uint32_t> is;
    if (ws.empty()) { l.why = "it's too long"; }
    for (const std::vector<std::string>& w : ws.empty() ? std::vector<std::vector<std::string>>{} : Readings(ws)) {
      uint32_t t = 0;
      is.clear();
      const std::string why = Taking(r, w, t, is);
      if (t && !l.term) { l.term = t; }
      if (why.empty()) { l.why.clear(); break; }
      if (l.why.empty()) { l.why = why; }
      is.clear();
    }
    r.they = About(r, h, l.term);
    Met(r, l.term);
    if (is.empty()) { return; }
    l.term = is[0];
    const uint32_t by = world.speaker;
    const size_t replies = world.replies.size();
    world.speaker = src;
    for (uint32_t x : is) {
      r.taken.push_back(x);
      world.heard.clear();
      world.Absorb(x);
    }
    world.speaker = by;
    world.replies.resize(std::min(replies, world.replies.size()));
  }
  //Reads what an article says of topic, waiting for it and its words: what became of each sentence. Nothing in it: err says why
  Article ReadAbout(const std::string& topic) {
    const Entry* e = HaveAbout(topic);
    if (!e && WantAbout(topic)) { Settle(); e = HaveAbout(topic); }
    if (!e) { return {}; }
    if (!e->there) { Fail(false, "there's no article about " + topic); return {}; }
    if (e->several) { Fail(false, "many things are called " + topic); return {}; }
    if (InBranch(Lower(topic), "noun").empty()) {
      const std::string low = Lower(topic);
      Await(low);
      uses[low].part = "noun";
      for (int i = 0; i < 4 && InBranch(low, "noun").empty(); i++) { LookUp(low); if (wanted.empty() || !Reachable()) { break; } Settle(); }
    }
    const Entry x = *e;  //(what's looked up moves what's kept)
    const uint32_t n = KindMeant(x);
    if (!n) { Fail(false, "I don't know what kind of thing " + topic + " is"); return {}; }
    Reading1 r = Open1(x, n);
    if (r.a.lines.empty()) { Fail(false, "there's nothing in it for me"); return {}; }
    for (int i = 0; i < 4 && WantWords(r.a) && Reachable(); i++) { Settle(); }  //what a word turns on is looked up too
    while (r.at < r.a.lines.size()) { Read1(r); }
    Close1(r);
    return r.a;
  }
  //What the article on word it started with opens with, taken as any article is: nothing with a word it can't make out, nor asked about
  void ReadOpening(const std::string& word) {
    const Entry e = Opening(word);
    const uint32_t n = e.says.empty() ? 0 : KindMeant(e);
    if (!n) { return; }
    Reading1 r = Open1(e, n);
    WantWords(r.a);
    while (r.at < r.a.lines.size()) { Read1(r); }
  }
  /* When it's idle: what came up in the talk is read about, the latest first, a sentence a step (Step), ARTICLES of them at most. What
     isn't here is asked for and waited for without holding anything up: the next step looks again */
  static constexpr int ARTICLES = 3;
  std::optional<Reading1> reading1;  //being read
  int articles = 0;                  //read since it began
  bool more = false;                 //something it reads by has come (Live)
  std::string ReadOn() {
    if (!reading1) {
      if (articles >= ARTICLES) { return ""; }
      for (const auto& [topic, n] : CameUp()) {
        if (thought.contains("about " + topic)) { continue; }
        const Entry* e = HaveAbout(topic);
        if (!e && WantAbout(topic)) { SendOut(); continue; }
        thought.insert("about " + topic);
        if (!e || !e->there || e->several) { continue; }
        const Entry x = *e;
        if (KindMeant(x) != n) { continue; }  //another thing called so
        reading1 = Open1(x, n);
        articles++;
        break;
      }
      if (!reading1) { return ReadNames(); }
    }
    Reading1& r = *reading1;
    if (r.at == 0 && r.fresh && WantWords(r.a) && Reachable()) { SendOut(); return ""; }
    while (r.at < r.a.lines.size()) {
      const Article::Line& l = r.a.lines[r.at];
      Read1(r);
      if (l.why.empty()) { return Thinks(SayTaken(l.term), l.term); }
    }
    Close1(r);
    reading1.reset();
    return ReadOn();
  }
  //The kinds of things talked about, the latest first, by the word for each: not what only a reference spoke of
  std::vector<std::pair<std::string, uint32_t>> CameUp() {
    std::vector<uint32_t> ns;
    for (size_t i = world.ents.size(); i-- > FIRST_THING;) { if (const Entity& e = world.ents[i]; e.Kind() && !e.hidden && !e.aside && !e.reference) { AddNew(ns, e.Kind()); } }
    for (size_t i = world.facts.size(); i-- > 0;) {
      const Fact& f = world.facts[i];
      if (f.generic && std::ranges::any_of(f.just, [&](const Just& j) { return j.source != SELF && j.source < world.ents.size() && !world.ents[j.source].reference; })) { AddNew(ns, World::NodeOf(World::KindWord(World::Subject(f.term)))); }
    }
    std::vector<std::pair<std::string, uint32_t>> out;
    for (uint32_t n : ns) { if (n && IsNoun(n) && !tree.IsBase(n)) { out.push_back({Lower(tree.Spell(tree.nodes[n].name)), n}); } }
    return out;
  }
  /* Names: people hardly any know aren't in any reference, so it never asks of someone its talk ties to whoever it talks with (my
     friend Bob Smith, I met ...), nor of a first name alone (names.txt), who could be anyone. A name goes alone, with nothing beside
     it (SendOut). No article: not well known. One: about them only if what they're told to be isn't against it (my dog Paris) */
  bool Askable1(uint32_t id) {
    const Entity& e = world.ents[id];
    if (e.name && IsMention(std::string(World::Name(e.name)))) { return false; }  //a word
    if (!e.name || e.hidden || e.aside || e.reference || id < FIRST_THING || id == world.speaker || id == world.listener || e.Owner()) { return false; }  //my friend
    const std::string name = NameSaid(id);
    if (name.empty() || (!name.contains(' ') && lex.NameSex(Lower(name)))) { return false; }
    if (std::ranges::any_of(world.facts, [&](const Fact& f) { return std::ranges::any_of(f.just, [&](const Just& j) { return j.source == id; }); })) { return false; }  //talked themselves
    for (const Fact& f : world.facts) {
      if (!World::Mentions(f.term, id)) { continue; }
      if (f.line) { return false; }  //someone in a story
      bool place = false, ours = World::Mentions(f.term, SPEAKER);  //I went to Paris: where, not who; my friend: ours
      std::function<void(uint32_t)> owned = [&](uint32_t t) { if (IsApp(t)) { for (uint32_t a : terms.Get(t).args) { owned(a); } } else if (const uint32_t n = World::NodeOf(t)) { ours |= tree.PropOf(n, "owner") != nullptr; } else if (const int r = World::RefId(t); r > 0 && r < (int)world.ents.size()) { ours |= world.ents[r].Owner() != 0; } };
      owned(f.term);
      if (!ours) { continue; }
      std::function<void(uint32_t)> look = [&](uint32_t t) { if (IsApp(t, 2) && IsPreposition(World::NodeOf(World::Head(t))) && World::RefId(World::Arg(t, 2)) == id) { place = true; } if (IsApp(t)) { for (uint32_t a : terms.Get(t).args) { look(a); } } };
      look(f.term);
      if (!place) { return false; }
    }
    return true;
  }
  std::string NameSaid(uint32_t id) { std::string s = world.ents[id].name ? std::string(World::Name(world.ents[id].name)) : ""; Unstar(s); return s; }
  //Is someone or something called so in a reference: 1, 0 not well known, -1 never asked
  int WellKnown(const std::string& name) { const Entry* e = HaveAbout(name); return !e ? -1 : e->there; }
  std::string ReadNames() {
    for (size_t id = FIRST_THING; id < world.ents.size(); id++) {
      if (!Askable1(id)) { continue; }
      const std::string name = NameSaid(id);
      if (thought.contains("about " + name)) { continue; }
      const Entry* e = HaveAbout(name);
      if (!e && WantAbout(name, true)) { SendOut(); continue; }
      if (e && e->there && !e->several && WantWords(Opened(*e)) && Reachable()) { SendOut(); continue; }
      thought.insert("about " + name);
      if (!e || !e->there || e->several) { continue; }
      if (const uint32_t t = WhoIs(Entry(*e), id)) { articles++; std::vector<bool> all(world.ents.size(), true); return Thinks(SayTerm(world.Speakable(t, all)), t); }
    }
    return "";
  }
  //What e opens with: its first sentence
  Article Opened(const Entry& e) {
    Article a;
    if (!e.raw.empty()) { a.lines = Article::Sentences(e.raw, Sources()[e.source].shorts); }
    for (const std::string& x : e.says) { a.lines.push_back({x, true}); }
    if (a.lines.size() > 1) { a.lines.resize(1); }
    return a;
  }
  /******************** OPEN QUESTIONS ***********************/
  /* What it was asked and doesn't know, or wonders itself (World::Wonder), it looks into when it's of kinds (World::KindsAsked): it reads
     what a source says of each, whoever it's asked of first, till that answers it. What's kept is read at once; what isn't is sent
     for (its word alone: never the question), and it says it will look: a sentence a step (LookInto), and then the answer is told, or
     that it doesn't know. Its own question it asks of whoever it's talking to only after that, or at once when nothing can be looked
     up (offline). One asked of it that nothing answers is kept with its life: looked into once it can be, if it couldn't, asked of
     whoever else it talks to, and answered when it's told.
     Of someone or somewhere called by a name, what they are is looked for (WhoIs), as names are (Askable1) */
  struct Sought {
    uint32_t q = 0;                      //the question
    uint32_t who = 0;                    //who asked: SELF, it wonders
    std::vector<std::string> from = {};  //what's yet to be read about
    uint32_t name = 0;                   //the one called from[0], if it's of a name
    bool said = false;                   //it said it would look
    bool missed = false;                 //something couldn't be asked for: there's more to look at once it can be
    bool late = false;                   //they've gone on to something else since: the answer says what it's to
    size_t facts = 0;                    //how much was known when it last tried to answer it
    std::optional<Reading1> reading = {};
  };
  enum class Looks { READ, WAIT, FOUND, NONE };  //there's more to read; something's on its way; it's answered; nothing says
  static constexpr const char* LOOKING = "I do not know yet. I will look it up.";
  static constexpr size_t LOOK_AT = 2;  //kinds read about for one question
  static constexpr size_t OPEN = 16;    //questions kept open
  static constexpr float OPEN_W = 0.6f; //how much it wants to know what someone asked it
  std::vector<Sought> sought;
  uint32_t answer = 0;                  //what was found (AnswerNow)
  //What a source calls each kind q asks of; name: the one called so, when it's of a name
  std::vector<std::string> AboutWhat(uint32_t q, uint32_t& name) {
    Speaking english(*this, "en");
    std::vector<std::string> out;
    name = 0;
    for (uint32_t n : world.KindsAsked(q)) { if (out.size() < LOOK_AT && tree.nodes[n].name) { AddNew(out, Lower(tree.Spell(tree.nodes[n].name))); } }
    if (!out.empty()) { return out; }
    uint32_t where = 0;
    const uint32_t c = World::AskedOf(q, where, true), who = c && !where ? World::AskedWho(c) : 0;  //who was ...?, too
    if (!who || World::HeadNode(c) != CORE(being) || !World::HasWh(c)) { return out; }  //who is Albert Einstein? what is Norland?
    const uint32_t id = World::RefId(who) ? World::RefId(who) : World::IsName(who) ? world.Real1(who) : 0;
    if (id && !world.ents[id].Kind() && Askable1(id)) { name = id; out.push_back(NameSaid(id)); }
    return out;
  }
  //Can a source of topics be asked now?
  bool TopicsReachable() { return online && !noNetwork && std::ranges::any_of(SourcesOf("topics"), [&](Source1* s) { return quiet[s->name] <= clock(); }); }
  Sought* SoughtOf(uint32_t q) { const auto it = std::ranges::find_if(sought, [&](const Sought& s) { return s.q == q; }); return it == sought.end() ? nullptr : &*it; }
  //Begins to look into q, asked by who; nullptr: it's not of kinds, or there's nothing to read
  Sought* Seek(uint32_t q, uint32_t who) {
    Sought s{q, who};
    if (curious) { s.from = AboutWhat(q, s.name); }
    if (s.from.empty()) { return nullptr; }
    if (const auto old = std::ranges::find_if(sought, [](const Sought& x) { return x.from.empty(); }); sought.size() >= OPEN && old != sought.end()) { sought.erase(old); }
    s.facts = world.facts.size();
    sought.push_back(s);
    return &sought.back();
  }
  //What it says to s as it was asked, knowing what it does now; "" if it still doesn't know
  std::string AnswerNow(Sought& s) {
    const size_t from = world.replies.size();
    const uint32_t by = std::exchange(world.speaker, s.who);
    world.Absorb(s.q);
    world.speaker = by;
    std::string out;
    for (size_t i = from; i < world.replies.size(); i++) { if ((answer = world.replies[i].second) != World::DontKnow()) { out += Sep(out) + SayReply(answer); } }
    world.replies.resize(std::min(from, world.replies.size()));
    s.facts = world.facts.size();
    return out;
  }
  //Done with the first thing to read: does it know now? out: what it says then
  Looks LookedAt(Sought& s, std::string& out) {
    s.reading.reset();
    s.from.erase(s.from.begin());
    s.name = 0;
    out = AnswerNow(s);
    return !out.empty() ? Looks::FOUND : s.from.empty() ? Looks::NONE : Looks::READ;
  }
  std::set<std::string> afresh;  //words looked up again, though there's a page of them
  /* Does s turn on how big what's called topic is, and may its definition say? true: it's on its way. Once it's here what it says is kept with
     the kind */
  bool SizeOnWay(const Sought& s, const std::string& topic) {
    if (s.name) { return false; }
    for (uint32_t k : world.KindsAsked(s.q)) {
      if (!world.Sizeless(k) || tree.nodes[k].props.contains("sized") || (s.q != World::HowBig(k) && !world.lacking.contains(s.q)) || !IsIn(topic, World::Spellings(k))) { continue; }
      if (afresh.contains(topic)) { return Reachable() && !unanswered.contains(topic); }
      const Entry* e = Have(topic);
      if (e && e->there && e->when == "0" && Reachable() && thought.insert("size of " + topic).second) { afresh.insert(topic); wanted.insert(topic); return true; }
      if (const Meant* m = thought.contains("size of " + topic) ? MeaningOf(k) : nullptr; m && !m->sized.empty()) { KeepSized(k, *m); }
    }
    return false;
  }
  //Looks a little further into s: the next sentence of what it's reading, or the next thing to read
  Looks Look(Sought& s, std::string& out) {
    if (s.reading) {
      Reading1& r = *s.reading;
      if (r.at == 0 && r.fresh && WantWords(r.a) && Reachable()) { SendOut(); return Looks::WAIT; }  //what its words turn on
      if (r.at < r.a.lines.size()) { Read1(r); return Looks::READ; }
      Close1(r);
      return LookedAt(s, out);
    }
    if (s.from.empty()) { return Looks::NONE; }
    const std::string topic = s.from[0];
    if (reading1 && reading1->a.topic == topic) { s.reading = std::exchange(reading1, {}); return Looks::READ; }  //it was reading that
    if (SizeOnWay(s, topic)) { SendOut(); return Looks::WAIT; }  //how big it is, as its definition has it (WHAT SIZE IT IS)
    const Entry* e = HaveAbout(topic);
    if (!e && TopicsReachable() && WantAbout(topic, s.name)) { SendOut(); return Looks::WAIT; }
    if (!e && !TopicsReachable()) { s.missed = true; }
    if (!e || !e->there || e->several) { return LookedAt(s, out); }
    const Entry x = *e;
    if (s.name) {
      if (WantWords(Opened(x)) && Reachable()) { SendOut(); return Looks::WAIT; }
      thought.insert("about " + topic);
      WhoIs(x, s.name);
      return LookedAt(s, out);
    }
    const uint32_t n = KindMeant(x);
    if (!n || !IsIn(n, world.KindsAsked(s.q)) || HasRead(x, n)) { return LookedAt(s, out); }  //another thing called so
    thought.insert("about " + topic);
    s.reading = Open1(x, n);
    return Looks::READ;
  }
  //Does it still hold what the article e says of n?
  bool HasRead(const Entry& e, uint32_t n) {
    if (!thought.contains("about " + e.word)) { return false; }
    const uint32_t src = Source(e.source);
    return std::ranges::any_of(world.facts, [&](const Fact& f) { return f.generic && World::NodeOf(World::KindWord(World::Subject(f.term))) == n && std::ranges::any_of(f.just, [&](const Just& j) { return j.source == src; }); });
  }
  //Looks into s as far as what's kept goes: only what's just come is read a step at a time
  Looks LookNow(Sought& s, std::string& out) {
    Looks l = Looks::READ;
    while (l == Looks::READ && !(s.reading && s.reading->fresh)) { l = Look(s, out); }
    return l;
  }
  //Asked q, which it doesn't know: what it says to that, "" if there's nothing to look into
  std::string AskedOpen(uint32_t q) {
    Sought* s = SoughtOf(q);
    if (s && s->from.empty()) { return ""; }  //it looked
    if (!s && !(s = Seek(q, world.listener))) { return ""; }
    std::string out;
    const Looks l = LookNow(*s, out);
    if (l == Looks::FOUND) { sought.erase(sought.begin() + (s - sought.data())); return out; }
    s->who = world.listener;
    s->said = l != Looks::NONE;
    return s->said ? LOOKING : "";
  }
  //Wonders q itself: true, it's looking into it; else out is what it found, "" nothing: someone might know
  bool WondersOpen(uint32_t q, const std::string& said1, std::string& out) {
    if (const Sought* s = SoughtOf(q)) { return !s->from.empty(); }
    if (world.hard.contains(q) || !thought.insert("look " + said1).second) { return false; }
    Sought* s = Seek(q, SELF);
    if (!s) { return false; }
    const Looks l = LookNow(*s, out);
    if (l == Looks::FOUND || l == Looks::NONE) { sought.erase(sought.begin() + (s - sought.data())); return false; }
    return true;
  }
  //A step of looking into what's open: what it thought or said, "" if there's nothing to do but wait
  std::string LookInto() {
    if (const std::string s = Reopen(); !s.empty()) { return s; }
    for (size_t i = 0; i < sought.size(); i++) {
      std::string out;
      for (Looks l = Looks::READ; !sought[i].from.empty() && l != Looks::WAIT;) {
        const size_t had = sought[i].reading ? sought[i].reading->taken.size() : 0;
        l = Look(sought[i], out);
        if (const auto& r = sought[i].reading; r && r->taken.size() > had) { return Thinks(SayTaken(r->taken.back()), r->taken.back()); }
        if (l != Looks::FOUND && l != Looks::NONE) { continue; }
        const Sought s = sought[i];
        sought[i].said = false;
        if (l == Looks::FOUND || s.who == SELF) { sought.erase(sought.begin() + i--); }
        if (l == Looks::FOUND) { return s.who == SELF ? Thinks(out) : Tells((s.late ? AskedThat(s) : "") + out, answer, ROOTS[1]); }
        if (s.said) { return Tells(s.missed ? "I can not look it up now." : "I looked, but I do not know.", 0, ROOTS[1]); }
        break;
      }
    }
    return "";
  }
  //What couldn't be looked up may be now, and what no one knew may have been told since: said, unless whoever asked told it
  std::string Reopen() {
    for (size_t i = 0; i < sought.size(); i++) {
      Sought& s = sought[i];
      if (!s.from.empty()) { continue; }
      if (s.missed && TopicsReachable()) { s.missed = false; s.late = true; s.from = AboutWhat(s.q, s.name); continue; }
      if (s.facts == world.facts.size() || s.who != world.listener) { continue; }
      const std::string a = AnswerNow(s);
      if (a.empty()) { continue; }
      const std::string to = AskedThat(s);
      sought.erase(sought.begin() + i--);
      if (!world.TheirOwn(answer)) { return Tells(to + a, answer, ROOTS[1]); }
    }
    return "";
  }
  //You asked what hedgehogs eat. "" for a yes or no, which says it all, or if there's no wording for it
  std::string AskedThat(const Sought& s) {
    if (!World::HasWh(s.q)) { return ""; }
    std::vector<bool> known(world.ents.size(), true);
    bool ok = false;
    const std::string a = Speaker().Say(MkApp(MkTag("PAST"), {MkApp(World::W(CORE(asking)), {s.who == world.listener ? World::W(CORE(you)) : world.Speakable(World::Ref(s.who), known), s.q})}), ok);
    return ok ? a + " " : "";
  }
  //What someone else asked and nothing told it: whoever it's talking to may know
  std::string AskAround() {
    for (const Sought& s : sought) {
      if (!s.from.empty() || s.who == SELF || s.who == world.listener) { continue; }
      const std::string q = SayTerm(s.q);
      if (!thought.insert("ask " + std::to_string(world.listener) + " " + q).second || !world.Worth("ask " + q, OPEN_W)) { continue; }
      asking.push_back(q);
      return Tells(SayAsked(s.q), s.q, ROOTS[0]);
    }
    return "";
  }
  //Is it looking into what it said it would?
  bool Promised() const { return std::ranges::any_of(sought, [](const Sought& s) { return s.said && !s.from.empty(); }); }
  //What it was asked and couldn't answer, as asked
  std::vector<std::string> OpenQuestions() { std::vector<std::string> out; for (const Sought& s : sought) { if (s.who != SELF) { out.push_back(SayTerm(s.q)); } } return out; }

  //What the article e opens by calling id (Paris is the capital of France: a capital), taken if nothing told of them is against it; 0 if not
  //Each noun said of someone in t: a French physicist and chemist, the capital of France
  static void EachNoun(uint32_t t, std::vector<uint32_t>& out) {
    const uint32_t h = IsApp(t) ? World::NodeOf(World::Head(t)) : 0;
    if (h == CORE(and_)) { for (int i = 1; i <= World::Arity(t); i++) { EachNoun(World::Arg(t, i), out); } return; }
    if (IsApp(t, 1) && IsApp(World::Arg(t, 1))) { EachNoun(World::Arg(t, 1), out); return; }
    if (const uint32_t y = NounOf(t)) { AddNew(out, y); }
  }
  uint32_t WhoIs(const Entry& e, uint32_t id) {
    Speaking english(*this, "en");
    const Article a = Opened(e);
    if (a.lines.empty()) { return 0; }
    Heard h = ::Hear(a.lines[0].text);
    h.one = true;
    if (h.toks.size() > LONG_LINE) { return 0; }
    const std::vector<std::string> ws = h.Next();
    for (const std::vector<std::string>& w : Readings(ws)) {
      const Reading g = ::ReadAside(w);
      if (!g.full || g.terms.size() != 1) { continue; }
      const uint32_t t = CanonTerm(g.terms[0]), c = IsApp(t, 1) ? World::Arg(t, 1) : 0;
      if (!(World::HeadIs(t, "PRESENT") || World::HeadIs(t, "PAST")) || !IsApp(c, 2) || World::NodeOf(World::Head(c)) != CORE(being) || !World::IsName(World::Arg(c, 1))) { continue; }
      //const uint32_t y = NounOf(World::Arg(c, 2));
      std::vector<uint32_t> ys;
      EachNoun(World::Arg(c, 2), ys);  //a French physicist and chemist: both
      if (ys.empty()) { continue; }
      const uint32_t k = world.ents[id].Kind();
      if (std::ranges::any_of(ys, [&](uint32_t y) { return k && !tree.Is(k, y) && !tree.Is(y, k); })) { return 0; }  //another one called so
      const auto of = [&](uint32_t x) { return MkApp(World::Head(t), {MkApp(World::Head(c), {World::Ref(id), x})}); };
      std::vector<uint32_t> as;
      for (uint32_t y : ys) { as.push_back(MkApp(World::W(CORE(a)), {NodeWord(y)})); }
      const uint32_t is = of(as.size() > 1 ? MkApp(World::W(CORE(and_)), as) : as[0]);
      const uint32_t by = world.speaker, src = Source(e.source);
      world.ents[src].reference = true;
      const size_t replies = world.replies.size();
      world.speaker = src;
      for (uint32_t x : as) { world.Absorb(of(x)); }
      world.speaker = by;
      world.replies.resize(std::min(replies, world.replies.size()));
      return is;
    }
    return 0;
  }
  //All taken from what source says of topic, taken back; it isn't read again
  bool TakeBackAbout(const std::string& source, const std::string& topic) {
    Entry* e = Kept(Sources()[source], topic);
    if (!e || (e->says.empty() && e->raw.empty())) { return Fail(false, "I took nothing " + source + " says of " + topic); }
    Speaking english(*this, "en");
    const uint32_t src = Source(source);
    for (const std::string& x : e->says) {
      Heard h = HeardIn(Article{}, x);
      const Reading g = h.Done() ? Reading{} : ::ReadAside(h.Next());
      if (g.full && g.terms.size() == 1) { for (uint32_t y : World::Atoms(world.InKinds(g.terms[0]))) { world.Unsay(y, src); } }
    }
    e->says.clear();
    e->raw.clear();
    if (e->title.empty()) { e->title = topic; }
    unkept.insert(source + "/" + topic);
    return true;
  }

  /******************** WHAT WORDS COME WITH (Uses.h) ***********************/
  /* Each thing told teaches what its words are said with (Tree.h LEARNED EXPECTATIONS): a verb heard of three dogs expects one.
     A new mind starts from the counts in its dictionary, made by reading a great many sentences (ReadUses, LearnUses: ./tai
     -read-uses, -learn-uses), not from lists */
  bool heeding = true;  //counts what it hears
  //The nearest concepts the tree has to what word may mean, as a thing: apple: food (learning nothing)
  std::vector<uint32_t> KindsOf(const std::string& word) {
    std::vector<uint32_t> out;
    std::string b;
    for (uint32_t n : Gist::Nodes(word, CORE(noun), b)) { if (!Special(n)) { out.push_back(n); } }
    if (!out.empty()) { return out; }
    if (std::isupper((unsigned char)word[0]) && Proper(Lower(word))) { return {CORE(person)}; }
    int k = 0;
    if (const Entry* e = language ? nullptr : Have(Lower(word)); e && e->there) {
      for (const Meant& m : e->means) {  //its first meanings
        if (m.lang != "en" || PartNode(m.part) != CORE(noun) || !m.forms.empty() || k++ >= 3) { continue; }
        if (const uint32_t n = KindSaid(m, CORE(noun)); n && !IsIn(n, out)) { out.push_back(n); }
      }
      if (out.empty() && k) { out.push_back(CORE(thing)); }  //a thing of some kind the tree lacks
    }
    return out;
  }
  Heardof Uses() { Heardof u; u.kinds = [this](const std::string& w) { return KindsOf(w); }; u.special = [this](uint32_t n) { return Special(n); }; return u; }
  static bool Asked(uint32_t t) { const Term x = terms.Get(t); return x.k == TK::App && (Heardof::Tag(x.args[0]) == "QUESTION" || std::ranges::any_of(x.args, [](uint32_t a) { return Asked(a); })); }
  static std::vector<uint32_t> QualitiesIn(uint32_t t) {
    std::vector<uint32_t> out;
    const Term x = terms.Get(t);
    if (const uint32_t a = x.k == TK::Sym ? World::QualityIn(t) : 0; a && a != CORE(true_)) {  //the story is true: no quality of things (World.h ACCOUNTS)
      out.push_back(a); }
    for (uint32_t a : x.args) { for (uint32_t q : QualitiesIn(a)) { AddNew(out, q); } }
    return out;
  }
  void Heed(uint32_t t) {
    if (!heeding || language || Asked(t)) { return; }  //what's asked may not be so
    Heardof u = Uses();
    u.Look(t);
    u.Beside(t);
    u.Count();
  }
  //What the topical words of text are, for what's said with a concept (Company::WITH): what each may mean
  std::vector<std::vector<uint32_t>> Along(const std::string& text) {
    std::vector<std::vector<uint32_t>> out;
    std::set<std::string> had;
    std::vector<std::string> words(1);
    for (char c : text) { if (std::isalpha((unsigned char)c) || (unsigned char)c >= 0x80) { words.back() += c; } else if (!words.back().empty()) { words.emplace_back(); } }
    for (const std::string& w : words) {
      if (w.size() < 3 || !had.insert(Lower(w)).second) { continue; }
      std::vector<uint32_t> ks;
      for (const Analysis& a : lex.Analyze(Lower(w))) {
        for (uint32_t s : tree.WordSenses(a.lemma, language)) {
          const uint32_t n = tree.senses[s].node, b = tree.BranchNode(n);
          if ((b == CORE(noun) || b == CORE(action) || b == CORE(adjective)) && tree.nodes[n].parent != b && !IsIn(n, ks)) { ks.push_back(n); }
        }
      }
      if (!ks.empty()) { out.push_back(ks); }
    }
    return out;
  }
  /* Which of the things called word text is about (its definition, or an article of it: Bats are mammals ...): the one nearest what it
     turns on. 0: none of them */
  uint32_t SenseFor(const std::string& word, const std::string& text) {
    std::string b;
    const std::vector<uint32_t> ns = Gist::Nodes(word, CORE(noun), b);
    if (ns.size() < 2) { return ns.empty() || Special(ns[0]) ? 0 : ns[0]; }  //period: not every period told of is the mark
    std::string d = text.substr(0, text.find('.'));
    const std::vector<std::string> ws = Gist::Words(d, false);
    for (size_t i = 0; i < ws.size() && i < 12; i++) {  //what comes after its is or are
      const std::vector<uint32_t> is = Gist::Nodes(ws[i], CORE(action), b);
      if (IsIn(CORE(being), is)) { d.clear(); for (size_t k = i + 1; k < ws.size(); k++) { d += ws[k] + " "; } break; }
    }
    const Gist g = Gist::Of(d, CORE(noun));
    std::vector<uint32_t> to = g.node ? std::vector<uint32_t>{g.node} : g.lacks.empty() ? std::vector<uint32_t>{} : KindsOf(g.lacks);
    uint32_t best = 0;
    int most = TypeTree::SIM_MIN_DEPTH - 1;  //sharing only thing says nothing
    for (uint32_t t : to) { for (uint32_t n : ns) { uint32_t a = n; while (a && !tree.Is(t, a)) { a = tree.nodes[a].parent; } if (a && tree.Depth(a) > most) { most = tree.Depth(a); best = n; } } }
    return best;
  }
  /* Reads a file of sentences for what stands with what: each that reads whole gives lines HEAD AT KIND,KIND ... (concept IDs), for
     LearnUses. @word TEXT: what's said of a thing called that (its definition, an article of it: SenseFor); =REF TEXT: an
     example of that meaning of its word (great@magnitude). part of parts: a share */
  void ReadUses(const std::string& file, std::ostream& to, int part = 0, int parts = 1) {
    std::ifstream in(file);
    int i = 0;
    for (std::string l; std::getline(in, l); i++) {
      if (i % parts != part || l.empty()) { continue; }
      Heardof u = Uses();
      const size_t tab = l.find('\t');
      if (l[0] == '=' && tab != std::string::npos) { if (!(u.as = Concept(l.substr(1, tab - 1)))) { std::cerr << "no concept " << l.substr(1, tab - 1) << "\n"; } l.erase(0, tab + 1); }
      if (l[0] == '@' && tab != std::string::npos) {
        if (const uint32_t n = SenseFor(l.substr(1, tab - 1), l.substr(tab + 1))) { for (auto& ks : Along(l.substr(tab + 1))) { if (!IsIn(n, ks)) { u.got.push_back({n, Company::WITH, ks}); } } }
      } else {
        Heard h = ::Hear(l);
        const std::vector<std::string> s = h.Next();
        if (!h.Done() || s.size() > 16) { continue; }  //cut into pieces it's more likely misread
        const Reading r = ReadAside(s);
        if (r.full && !Asked(r.terms[0])) { u.Look(r.terms[0]); u.Beside(r.terms[0]); }
      }
      for (const Heard2& h : u.got) { to << h.head << " " << h.at << " "; for (size_t k = 0; k < h.kinds.size(); k++) { to << (k ? "," : "") << h.kinds[k]; } to << "\n"; }
    }
  }
  /* Counts what ReadUses made (all at once: words of several meanings are shared out over and over, each round by what the round
     before found, till it's steady), in place of what the dictionary had counted. How many */
  int LearnUses(std::istream& in) {
    std::map<std::pair<uint32_t, uint32_t>, std::vector<std::vector<uint32_t>>> by;
    int count = 0;
    uint32_t h = 0, at = 0;
    for (std::string ks; in >> h >> at >> ks; count++) {
      std::vector<uint32_t> k;
      std::stringstream ss(ks);
      for (std::string x; std::getline(ss, x, ',');) { k.push_back(std::stoul(x)); }
      by[{h, at}].push_back(k);
    }
    for (uint32_t n = 1; n < tree.nodes.size(); n++) { tree.nodes[n].heard.clear(); }
    tree.placed.clear();
    for (auto& [p, v] : by) { for (auto& k : v) { if (k.size() == 1) { tree.Place(p.second, k[0], 1); } } }  //how often each kind is in a place of any word
    for (auto& [p, v] : by) {
      if (p.first >= tree.nodes.size() || !tree.nodes[p.first].live) { continue; }
      //Said beside it (WITH): which meaning a word has, by which of them has been said beside this before (a bat by baseball: the club)
      const auto beside = [&](uint32_t x) { float n = 0; if (const auto it = by.find({x, p.second}); it != by.end()) { for (auto& k : it->second) { if (k.size() == 1 && k[0] == p.first) { n++; } } } return n; };
      std::map<uint32_t, float> m;
      std::map<std::vector<uint32_t>, float> times;
      for (auto& k : v) { times[k]++; }
      for (int round = 0; round < 6; round++) {
        std::map<uint32_t, float> next;
        for (auto& [k, n] : times) {
          if (k.size() == 1) { next[k[0]] += n; continue; }
          if (!round && times.size() > 1) { continue; }  //the sure ones first
          float all = 0;
          std::vector<float> w;
          for (uint32_t x : k) { w.push_back(0.05f + (p.second == Company::WITH ? beside(x) : tree.Goes(m, p.second, x))); all += w.back(); }
          for (size_t i = 0; i < k.size(); i++) { next[k[i]] += n * w[i] / all; }
        }
        m = next;
      }
      std::vector<std::pair<float, uint32_t>> most;
      for (auto& [k, x] : m) { if (x >= (p.second == Company::WITH ? 0.4f : 0.1f)) { most.push_back({x, k}); } }
      std::ranges::sort(most, std::greater<>());
      for (auto& [x, k] : most) { tree.Hear(p.first, p.second, k, x); }
    }
    tree.Relearn();
    AbstractAll();
    return count;
  }

  /******************** WHAT A PROPERTY IS SAID OF ***********************/
  /* What cold can be said of is found from what it has been said of, a few cases being enough to suspect the kind they have in common:
     water, food, people, milk, the weather are all physical things. All the words of a scale count together (cold, warm, hot), and so do
     the kinds the tree doesn't have yet, by what their pages say they are (AboveAll): the narrowest that nearly as many of the cases come
     under as under any (NEARLY), if it's a good part of them (SUSPECT_AT; the rest may be figures of speech, misreadings, or indirect: a
     cold night) and of BASE_KINDS kinds or more. That's only suspected; it's settled
       by imagining   what the scale is, as defined, is of something of that kind (temperature: the degree of hotness or coldness of a
                      body), or things of that kind and no other are known to have a measure on it (Imagines)
       by asking      Can any physical thing be cold? (World::bases, asked like anything it wonders); yes and no both settle it
       by being told  any physical thing can be cold
     A base the tree has no concept for is made, and what's one is linked to it (LinkBase), new kinds as they're learned.
       PROBLEM: only qualities; what doings are done to and by goes by LEARNED EXPECTATIONS
       PROBLEM: only of the kinds the tree has (physical thing, food): none is made that it lacks */
  static constexpr float SUSPECT_AT = 0.6f, NEARLY = 0.9f;
  static constexpr int BASE_KINDS = World::BASE_KINDS;
  static constexpr int MEASURED = 3;  //so many kinds with a measure on a scale, all of one kind
  struct Over1 { std::vector<uint32_t> ns; std::vector<ByWhat> as; };  //as: what each was, for its number may be another's by now (a sentence unheard)
  std::map<ByWhat, Over1> above;  //kind => the kinds it's of, itself first, the broadest last
  uint64_t aboveGen = 0;
  const std::vector<uint32_t>& AboveAll(uint32_t k) {
    if (aboveGen != tree.gen.v) { above.clear(); aboveGen = tree.gen.v; }
    if (const auto it = above.find(KeptBy(k)); it != above.end()) {
      bool same = true;
      for (size_t i = 0; i < it->second.ns.size() && same; i++) { const uint32_t n = it->second.ns[i]; same = n < tree.nodes.size() && tree.nodes[n].live && KeptBy(n) == it->second.as[i]; }
      if (same) { return it->second.ns; }
    }
    std::vector<uint32_t> out{k};
    const auto add = [&](uint32_t n) { if (n && n != CORE(thing) && n != CORE(noun) && IsNoun(n) && !IsIn(n, out)) { out.push_back(n); } };
    for (size_t i = 0; i < out.size() && i < 64; i++) {
      const uint32_t n = out[i];
      add(tree.nodes[n].parent);
      for (const auto& l : tree.nodes[n].also) { if (l.share.All()) { add(l.parent); } }
      if (const Meant* m = i < 8 ? MeaningOf(n) : nullptr; m && tree.nodes[n].parent == CORE(thing)) { std::string b; for (const std::string& w : m->over) { for (uint32_t x : Gist::Nodes(w, CORE(noun), b)) { add(x); } } }  //nearer than thing, by its page
    }
    std::ranges::stable_sort(out, [&](uint32_t a, uint32_t b) { return tree.Is(a, b) && !tree.Is(b, a); });
    std::ranges::stable_partition(out, [&](uint32_t n) { return !tree.Flag(n, "broad"); });
    Over1& o = above[KeptBy(k)];
    o = {out, {}};
    for (uint32_t n : out) { o.as.push_back(KeptBy(n)); }
    return o.ns;
  }
  bool Below(uint32_t k, uint32_t base) { const std::vector<uint32_t>& v = AboveAll(k); return IsIn(base, v); }
  //Does being of kind n say something (food, an animal), not only that it's there to be touched (a physical thing)? The dictionary's broad
  static bool Narrow1(uint32_t n) { return n && n != CORE(thing) && !tree.Flag(n, "broad"); }
  //Creatures and animals, one of them a base: narrow kinds with the very same cases, so the base says it
  static bool Same1(uint32_t a, uint32_t b, const std::map<uint32_t, std::pair<float, int>>& of) { return Narrow1(a) && Narrow1(b) && tree.IsBase(a) != tree.IsBase(b) && of.at(a) == of.at(b); }
  //The kind nearly all of what a scale's words were said of has in common, 0 if none can be suspected
  uint32_t CommonBase(uint32_t scale, uint32_t at = 0, bool broadly = false) {  //broadly: all of them, however little that says
    std::map<uint32_t, float> got;
    tree.HeardAt(scale, at, got);
    std::map<uint32_t, std::pair<float, int>> of;  //of the cases, how many; and of how many kinds
    float total = 0;
    for (const auto& [k, x] : got) {
      if (k == CORE(thing) || !IsNoun(k)) { continue; }  //it, a thing: say nothing of what kind
      const std::vector<uint32_t> up = AboveAll(k);
      if (up.size() < 2 && !tree.IsBase(k)) { continue; }  //nothing's known of what it is
      total += x;
      for (uint32_t u : up) { of[u].first += x; of[u].second++; }
    }
    const auto depth = [&](uint32_t o) { return AboveAll(o).size(); };
    float most = 0;
    for (const auto& [o, c] : of) { if (c.second >= BASE_KINDS) { most = std::max(most, c.first); } }
    if (total <= 0 || most < SUSPECT_AT * total) { return 0; }
    uint32_t best = 0;
    for (const auto& [o, c] : of) { if (c.second >= BASE_KINDS && c.first >= NEARLY * most && (!best || (Same1(o, best, of) ? tree.IsBase(o) : depth(o) != depth(best) ? depth(o) > depth(best) : tree.IsBase(o) && !tree.IsBase(best)))) { best = o; } }
    if (!Narrow1(best) && !broadly) {  //any object can be sad: too vague to be a guess. What most of them are, if that says more (animals)
      uint32_t near = 0;
      for (const auto& [o, c] : of) { if (c.second >= BASE_KINDS && Narrow1(o) && c.first >= SUSPECT_AT * total && (!near || c.first > of[near].first || (c.first == of[near].first && depth(o) > depth(near)))) { near = o; } }
      return near ? near : AboveAll(best).back();  //else said as people would: a physical thing
    }
    return best;
  }
  //Does what the scale is, or what's known to have it, say it's of things of that kind?
  bool Imagines(uint32_t scale, uint32_t base) {
    std::vector<uint32_t> has;
    for (uint32_t n = 1; n < tree.nodes.size(); n++) { if (tree.nodes[n].live && tree.nodes[n].props.contains(tree.Name(scale)) && IsNoun(n)) { has.push_back(n); } }
    if (has.size() >= MEASURED && std::ranges::all_of(has, [&](uint32_t n) { return Below(n, base); })) { return true; }
    std::string b;
    const auto of = [&](const std::string& w) { return std::ranges::any_of(Gist::Nodes(w, CORE(noun), b), [&](uint32_t n) { return Below(n, base); }); };
    const Entry* e = Have(tree.Name(scale));
    for (size_t i = 0; e && e->there && i < e->means.size(); i++) {
      const Meant& m = e->means[i];
      if (m.lang != "en" || PartNode(m.part) != CORE(noun) || !m.forms.empty()) { continue; }
      if (e->own && std::ranges::any_of(m.links, of)) { return true; }  //its page keeps which words, not where they were
      const std::vector<std::string> ws = Source1::Words(Plainly(m.text));
      for (size_t i = 0; i + 1 < ws.size(); i++) {  //of a body
        if (std::ranges::none_of(tree.WordSenses(Lower(ws[i]), language), [](uint32_t x) { return tree.senses[x].node == CORE(of); })) { continue; }
        size_t k = i + 1;
        while (k < ws.size() && Gist::In(ws[k], CORE(determiner))) { k++; }
        if (k < ws.size() && of(ws[k])) { return true; }
      }
      break;
    }
    return false;
  }
  static std::string Plainly(std::string s) { for (char& c : s) { if (std::ispunct((unsigned char)c) && c != '-') { c = ' '; } } return s; }
  //n is one of base, the base of a quality, if its page says it's of a kind that is; or isn't, if of one that isn't: a link for all, or for
  //none; no link, not known
  void LinkBase(uint32_t n, uint32_t base) {
    if (tree.Is(n, base) || tree.Is(base, n) || tree.LinkTo(n, base)) { return; }
    const std::vector<uint32_t> up = AboveAll(n);
    if (IsIn(base, up)) { tree.SetLink(n, base, ALL, GIVEN); return; }
    if (tree.IsBase(n)) { return; }
    if (std::ranges::any_of(up, [&](uint32_t u) { const auto* l = u == n ? nullptr : tree.LinkTo(u, base); return l && l->share.None(); })) { tree.SetLink(n, base, Share{0, 0}, GIVEN); }
  }
  //A kind judged as a base is: which of thing's kinds are it, and which aren't
  void Judge(uint32_t n) {
    if (!n || tree.IsBase(n) || n == CORE(thing)) { return; }
    Hold whole;
    tree.nodes[n].props["base"].words = {};
    for (uint32_t k : std::vector<uint32_t>(tree.nodes[CORE(thing)].kids.begin(), tree.nodes[CORE(thing)].kids.end())) { if (k != n) { LinkBase(k, n); } }  //(those made later: Mark)
  }
  //Suspects what adj's scale is said of, from what's been heard; settles it if it can imagine it, else (ask) it's something to ask. The kind
  uint32_t Abstract(uint32_t adj, bool ask) {
    const uint32_t scale = World::ScaleIn(adj);
    if (tree.SaidOf(scale) || tree.PropOf(scale, "notof")) { return 0; }
    if (tree.Flag(adj, "picks")) { return 0; }  //last, next: which one, of anything
    if (World::Denying(adj)) { return 0; }  //fake, alleged, former: of anything
    uint32_t base = CommonBase(scale, 0, true);
    if (!base) { return 0; }
    const bool sure = Imagines(scale, base);
    if (!sure && !(base = CommonBase(scale))) { return 0; }
    if (!sure && !ask) { return 0; }
    Hold whole;
    Judge(base);
    if (sure) { world.SettleBase({adj, 0, base}, true); }
    else if (std::ranges::none_of(world.bases, [&](const World::Base& b) { return World::ScaleIn(b.of) == scale; })) { world.bases.push_back({adj, 0, base}); }
    return base;
  }
  /* The same of a doing (eating), of who does it and what it's done to. What it's done to is imagined from what it is: to take in solid
     food; so of food, if a good part of what was heard there is (HEARD_PART). Who does it: people and animals alone, if
     nearly all that was heard to is of one kind; that they can isn't that all do (only
     animals can fly by themselves). What nothing imagines is asked: Can any physical object be thrown?
       PROBLEM: that a thing can do it too (the wind blows) is known only from having heard it */
  static constexpr float HEARD_PART = 0.2f;
  /******************** WHO WOULD DO IT ***********************/
  /* A doing just learned has been heard with next to nothing. What would do it, or have it done to it, is imagined from what kind of doing
     it is: to land is to descend, that's to move, and nearly all that was ever heard to move in any way (go, run, fall, fly) is a physical
     thing; so an idea wouldn't land. As it's heard itself that counts for more and more (KIN_HEARD heard are worth all its kin). The
     narrowest kind that most come under (MOSTLY: the rest are ways of speaking, prices fall and work goes well); one as broad as physical
     objects is said as people would, physical things.
     A guess, worked out when asked for and never kept, so what's heard since changes it; what was told or found (Tree.h Applies) goes first.
     A doing that's of no narrower kind than BROADEST of all that's done (an action, doing something) has no kin that tell: only itself */
  static constexpr float KIN_HEARD = 10, KIN_LEAST = 10, BROADEST = 0.2f, MOSTLY = 0.8f;
  static void Kin(uint32_t v, uint32_t at, std::map<uint32_t, float>& out) {
    std::vector<uint32_t> all{v};
    for (size_t i = 0; i < all.size(); i++) { for (const Company& c : std::as_const(tree).nodes[all[i]].heard) { if (c.at == at) { out[c.kind] += c.n; } } for (uint32_t k : std::as_const(tree).nodes[all[i]].kids) { all.push_back(k); } }
  }
  uint32_t Would(uint32_t v, uint32_t at) {
    if (!v || at > 1 || !tree.IsVerbConcept(v) || Light(v)) { return 0; }
    static uint64_t gen = 0;
    if (gen != tree.gen.v) { tree.would.clear(); gen = tree.gen.v; }
    if (const auto it = tree.would.find({v, at}); it != tree.would.end()) { return it->second; }
    return tree.would[{v, at}] = Would1(v, at);
  }
  uint32_t Would1(uint32_t v, uint32_t at) {
    const auto sum = [](const std::map<uint32_t, float>& m) { float t = 0; for (const auto& [k, x] : m) { t += x; } return t; };
    std::map<uint32_t, float> all, own, kin;
    Kin(CORE(action), at, all);
    tree.HeardAt(v, at, own);
    const float most = BROADEST * sum(all);
    for (uint32_t a = v; a && a != CORE(action); a = tree.nodes[a].parent) {
      std::map<uint32_t, float> m;
      Kin(a, at, m);
      const float t = sum(m);
      if (t > most) { break; }
      if (t >= KIN_LEAST) { kin = m; for (auto& [k, x] : kin) { x *= KIN_HEARD / t; } break; }
    }
    if (kin.empty() && sum(own) < TypeTree::FEWEST) { return 0; }
    for (const auto& [k, x] : own) { kin[k] += x; }
    std::map<uint32_t, std::pair<float, int>> of;
    float total = 0;
    for (const auto& [k, x] : kin) {
      if (k == CORE(thing) || !IsNoun(k)) { continue; }
      const std::vector<uint32_t> up = AboveAll(k);
      if (up.size() < 2 && !tree.IsBase(k) && !tree.Denied(k, CORE(physical_thing))) { continue; }  //nothing's known of what it is
      total += x;
      for (uint32_t u : up) { of[u].first += x; of[u].second++; }
    }
    uint32_t best = 0;
    for (const auto& [o, c] : of) { if (c.second >= BASE_KINDS && c.first >= MOSTLY * total && (!best || c.first < of[best].first - 1e-4f || (c.first < of[best].first + 1e-4f && (tree.IsBase(o) != tree.IsBase(best) ? tree.IsBase(o) : tree.Is(o, best))))) { best = o; } }
    return !best || Narrow1(best) ? best : AboveAll(best).back();
  }
  static bool Light(uint32_t v) { const uint32_t s = tree.WordFor(v, 0); return v == CORE(being) || v == CORE(having) || (s && lex.InRole("definition-light", Lower(tree.Spell(s)))); }  //get, take, put: said of all sorts
  static std::vector<uint32_t> DoingsIn(uint32_t t) {
    std::vector<uint32_t> out;
    const Term x = terms.Get(t);
    if (x.k != TK::App) { return out; }
    if (const uint32_t v = World::NodeOf(x.args[0]); v && IsAction(v)) { out.push_back(v); }
    for (uint32_t a : x.args) { for (uint32_t v : DoingsIn(a)) { AddNew(out, v); } }
    return out;
  }
  //What a doing's definition says it's done to: to take in solid food, to perceive (sound); 0 if it doesn't say
  uint32_t ObjectOf(uint32_t v) {
    const Meant* m = MeaningOf(v);
    std::string b;
    const auto kind = [&](const std::string& w) { for (uint32_t n : Gist::Nodes(w, CORE(noun), b)) { if (n != CORE(thing) && !tree.IsAnc(CORE(aspect), n)) { return n; } } return 0u; };
    for (const std::string& way : m ? Gist::Ways(m->text) : std::vector<std::string>{}) {
      if (const size_t p = way.find('('), q = way.find(')', p == std::string::npos ? p : p + 1); q != std::string::npos) {  //its own page's way: consume (liquid)
        for (const std::string& w : Source1::Words(way.substr(p + 1, q - p - 1))) { if (const uint32_t n = kind(w)) { return n; } }
      }
      const std::vector<std::string> ws = Source1::Words(Plainly(way));
      uint32_t found = 0;
      for (size_t i = 0; i < ws.size(); i++) {
        const std::string w = Lower(ws[i]);
        if (lex.InRole("infinitive", w) || Gist::In(w, CORE(determiner)) || (!i && Gist::In(w, CORE(action)))) { continue; }
        if ((Gist::In(w, CORE(preposition)) && i > 1) || lex.InRole("relative", w)) { break; }
        if (const uint32_t n = kind(w)) { found = n; } else if (found) { break; }
      }
      if (found) { return found; }
    }
    if (m) { for (const std::string& w : m->links) { if (const uint32_t n = kind(w); n && Narrow1(n) && tree.TimesAt(v, 1) > 0 && PartOf(v, 1, n).second >= 2) { return n; } } }  //its page's words: food
    return 0;
  }
  //Of what was heard at a place of n, how much is of a base, and of how many kinds
  std::pair<float, int> PartOf(uint32_t n, uint32_t at, uint32_t base) {
    std::map<uint32_t, float> got;
    tree.HeardAt(n, at, got);
    float all = 0, own = 0;
    int kinds = 0;
    for (const auto& [k, x] : got) { if (k == CORE(thing) || !IsNoun(k)) { continue; } all += x; if (Below(k, base)) { own += x; kinds++; } }
    return {all > 0 ? own / all : 0, kinds};
  }
  void AbstractDoing(uint32_t v, bool ask) {
    if (Light(v) || !tree.IsVerbConcept(v) || tree.nodes[v].kids.size() > 0) { return; }
    const auto open = [&](const char* only, const char* any, const char* no) { return !tree.PropOf(v, only) && !tree.PropOf(v, any) && !tree.PropOf(v, no) && !tree.PropOf(v, only[4] == 'b' ? "mostby" : "mostto"); };
    if (open("onlyby", "anyby", "notby")) {
      float sure = 0;
      const std::vector<uint32_t> ks = tree.TimesAt(v, 0) >= TypeTree::FEWEST ? tree.KindsAt(v, 0, &sure) : std::vector<uint32_t>{};
      if (ks.size() == 1 && sure >= TypeTree::COVER && (tree.Is(ks[0], CORE(animal)) || ks[0] == CORE(animal))) { Hold whole; Judge(ks[0]); world.SettleBase({v, 0, ks[0]}, true, 'm'); }
    }
    if (!open("onlyto", "anyto", "notto")) { return; }
    uint32_t named = 0;
    if (const uint32_t o = ObjectOf(v); Narrow1(o)) {
      const auto [part, kinds] = PartOf(v, 1, o);
      if (part >= HEARD_PART && kinds >= 2) { Hold whole; Judge(o); world.SettleBase({v, 1, o}, true); return; }
      if (kinds > 0) { named = o; }  //drinking: liquids, by what it is, though little heard so: asked
    }
    if (!ask) { return; }
    const uint32_t b = named ? named : CommonBase(v, 1);
    if (!b) { return; }
    Hold whole;
    Judge(b);
    if (b && std::ranges::none_of(world.bases, [&](const World::Base& x) { return x.of == v && x.at == 1; })) { world.bases.push_back({v, 1, b, !Narrow1(b)}); }
  }
  /* WHAT ELSE CAN (World.h): could a kind do what it's not known to? Imagined by what the doing takes, and what the kind is by its
     definition:
       has it      told of it, or in its definition: what the doing uses first (eating: a mouth) or is done with or for (buying: in
                   exchange for money: Needs)
       says so     its definition says it does, in one of the doing's words (a plant that eats, digests ... insects)
       people      it's a group or an organization of people (OfPeople), who do for it what takes no body: a company buys, and doesn't sleep
       is one      what it's done to: water, a liquid by its definition */
  static constexpr int UP = 5;  //definitions followed up: a school is an institution, that an organization, that a group of people
  //What a noun or a verb means, as it's told first of what its entry says of it. as: in the sense of this concept. What a page of its own
  //keeps only as words said there comes after a | (group; people, common)
  std::string Meant1st(const std::string& word, uint32_t b, uint32_t as = 0) {
    const auto said = [](const Meant& m, bool own) { std::string s = m.text; if (own && !m.links.empty()) { s += " |"; for (const std::string& w : m.links) { s += " " + w; } } return s; };
    const Entry* e = Have(word);
    if (!e || !e->there) { return ""; }
    if (const Meant* m = as ? MeaningOf(as) : nullptr) { return said(*m, e->own); }
    for (const Meant& m : e->means) { if (m.lang == "en" && PartNode(m.part) == b && m.forms.empty() && !m.text.empty()) { return said(m, e->own); } }
    return "";
  }
  static std::string WordTo(uint32_t n) { const uint32_t s = tree.WordFor(n, 0); return Lower(s ? tree.Spell(s) : tree.Name(n)); }
  //The definitions a kind has, its own and then those of what each says it is
  std::vector<std::string> Defined(uint32_t k) { return Defined1(Meant1st(WordTo(k), CORE(noun), k), k); }
  std::vector<std::string> Defined1(std::string text, uint32_t k = 0) {  //k: whose it is, if known: each word up is then taken as the kind it was found to be
    std::vector<std::string> out;
    std::set<std::string> been;
    std::string w;
    for (int d = 0; d < UP; d++) {
      if (d) {
        if (w.empty() || !been.insert(w).second) { break; }
        k = k ? tree.nodes[k].parent : 0;
        if (k && WordTo(k) != w) { k = 0; }
        text = Meant1st(w, CORE(noun), k);
      }
      if (text.empty()) { break; }
      out.push_back(text);
      const Gist h = Gist::Of(text.substr(0, text.find(" |")), CORE(noun));
      w = h.lacks.empty() ? h.word : h.lacks;
      if (h.node == CORE(thing)) { break; }
    }
    return out;
  }
  //A group of people, an association of persons, by its definition or that of what it is
  bool OfPeople(const std::vector<std::string>& defs) {
    for (const std::string& text : defs) {
      if (const size_t at = text.find(" |"); at != std::string::npos) { std::string b; for (const std::string& w : Source1::Words(text.substr(at + 2))) { if (const std::vector<uint32_t> ns = Gist::Nodes(w, CORE(noun), b); IsIn(CORE(people), ns)) { return true; } } }
      const std::vector<std::string> ws = Source1::Words(Plainly(text.substr(0, text.find(" |"))));
      for (size_t i = 1; i < ws.size(); i++) {
        if (Lower(ws[i - 1]) != lex.RoleWord("partitive")) { continue; }
        for (size_t j = i; j < ws.size() && j < i + 3 && !Gist::Ends(ws[j]); j++) {  //of like-minded individuals
          std::string b;
          const std::vector<uint32_t> ns = Gist::Nodes(ws[j], CORE(noun), b);
          if (Gist::Many(ws[j]) && std::ranges::any_of(ns, [](uint32_t n) { return tree.Is(n, CORE(person)); })) { return true; }
          if (IsIn(CORE(people), ns)) { return true; }
        }
      }
    }
    return false;
  }
  //Does doing v take a body? By what it uses, itself: a mouth, hands, not only a mind (buying is taking, but not by hand)
  static bool Bodily(uint32_t v) { const Prop* p = tree.nodes[v].props.contains("uses") ? tree.PropOf(v, "uses") : nullptr; return p && std::ranges::any_of(p->words, [](const std::string& w) { return w != tree.Name(CORE(mind)); }); }
  //What doing v is done with, through or for, by what it uses and its definition: a mouth; money
  std::set<uint32_t> Needs(uint32_t v) {
    std::set<uint32_t> out;
    std::string err;
    if (const Prop* p = tree.PropOf(v, "uses"); p && !p->words.empty() && p->words[0] != "body") { if (const uint32_t n = tree.NounCalled(p->words[0])) { out.insert(n); } }
    const std::vector<std::string> ws = Source1::Words(Plainly(Meant1st(WordTo(v), CORE(action), v)));
    bool after = false;
    for (const std::string& w : ws) {
      const auto is = [&](uint32_t p) { return std::ranges::any_of(tree.WordSenses(Lower(w), 0), [&](uint32_t s) { return tree.senses[s].node == p; }); };
      if (Gist::In(w, CORE(preposition))) { after = !lex.InRole("infinitive", Lower(w)) && !is(CORE(of)) && !is(CORE(into)); continue; }
      std::string b;
      if (after) { for (uint32_t n : Gist::Nodes(w, CORE(noun), b)) { if (n != CORE(thing) && !tree.Is(n, CORE(person))) { out.insert(n); } } }
    }
    return out;
  }
  //The words that say doing v: eat, and what its definitions say it is: ingest, take in
  std::set<std::string> SaysIt(uint32_t v) {
    std::set<std::string> out{WordTo(v)};
    const Gist h = Gist::Of(MeaningOf(v) ? MeaningOf(v)->text : "", CORE(action));
    const std::string w = h.lacks.empty() ? h.word : h.lacks;
    if (!w.empty() && !lex.InRole("definition-light", w)) { out.insert(w); }
    return out;
  }
  //Does the page of a part of the body name kind k as having it? A hoof: of a horse, an ox. Only by its own name: that mammals have claws says
  //nothing of a horse
  bool Named1(uint32_t part, uint32_t k) {
    const std::string name = WordTo(k);
    return tree.Is(k, CORE(animal)) && std::ranges::any_of(Source1::Words(Plainly(Meant1st(WordTo(part), CORE(noun), part))), [&](const std::string& w) { return Lower(w) == name; });
  }
  /* Does what a kind's page says of it, or a word there, say that it can't do v? A penguin is flightless: unable to fly. What says no is not, or
     a word made with a not (grammar.txt not-prefix: unable) */
  bool Unable(uint32_t k, uint32_t v) {
    const std::string doing = WordTo(v);
    const auto quality = [&](const std::string& w, auto&& so) {  //of its first meaning as one: flightless
      const Entry* e = Have(w);
      if (!e || !e->there) { return false; }
      for (const Meant& m : e->means) { if (m.lang == "en" && PartNode(m.part) == CORE(adjective)) { return so(Source1::Words(Plainly(m.text))); } }
      return false;
    };
    const auto no = [&](const std::string& w) {
      const std::string low = Lower(w);
      if (std::ranges::any_of(tree.WordSenses(low, 0), [](uint32_t s) { return tree.senses[s].node == CORE(not_) || tree.senses[s].node == CORE(never_); })) { return true; }
      return std::ranges::any_of(lex.Role("not-prefix"), [&](const std::string& p) { return low.starts_with(p) && low.size() > p.size() + 2 && (lex.Known(low.substr(p.size())) || Have(low.substr(p.size()))); });
    };
    const auto says = [&](const std::vector<std::string>& ws) {
      bool off = false;
      for (const std::string& w : ws) { if (off && Lower(w) == doing) { return true; } off |= no(w); }
      return false;
    };
    for (const std::string& text : Defined(k)) {
      for (const std::string& w : Source1::Words(Plainly(text))) { if (quality(Lower(w), says)) { return true; } }
    }
    return false;
  }
  World::Could CouldDo(uint32_t v, uint32_t k, uint32_t at, uint32_t x) {
    const std::vector<std::string> defs = Defined(k);
    const uint32_t most = tree.OnlyOrMost(v, at);
    const uint32_t one = MkApp(World::W(CORE(a)), {World::WordTerm(k)});
    const auto is = [&](uint32_t y) { return World::Present(MkApp(World::W(CORE(being)), {one, MkApp(World::W(CORE(a)), {World::WordTerm(y)})})); };
    if (at) {  //water: a clear liquid
      for (const std::string& text : defs) {
        const std::vector<std::string> ws = Source1::Words(Plainly(text.substr(0, text.find(" |"))));  //(what a page of its own only mentions isn't what it is)
        for (size_t i = 0; i < ws.size(); i++) {
          std::string b;
          if (i + 1 < ws.size() && !Gist::Ends(ws[i + 1])) { continue; }  //liquid, not liquid crystal
          for (uint32_t n : Gist::Nodes(ws[i], CORE(noun), b)) { if (most && n != CORE(thing) && tree.Is(n, most)) { return {true, is(n)}; } }
        }
      }
      return {false, 0, !defs.empty(), ForWhat(World::Tying{v, 1, k}) != 0};
    }
    const std::set<uint32_t> needs = Needs(v);
    for (const Fact& f : world.facts) {  //the robot has a mouth
      if (!f.sure.Believed()) { continue; }
      const uint32_t c = World::Tense(f.term) && World::Arity(f.term) == 1 ? World::Arg(f.term, 1) : f.term;
      if (!IsApp(c) || World::Arity(c) != 2 || World::NodeOf(World::Head(c)) != CORE(having)) { continue; }
      const uint32_t who = World::Arg(c, 1), has = world.SaidKind(World::Arg(c, 2));
      const bool one1 = World::RefId(who) && world.SaidKind(who) && tree.Is(world.SaidKind(who), k) && IsApp(x) && World::NodeOf(World::Head(x)) == CORE(the);  //can the robot: the one spoken of
      if (who != x && !one1 && !(f.generic && world.SaidKind(who) && tree.Is(k, world.SaidKind(who)))) { continue; }
      if (has && std::ranges::any_of(needs, [&](uint32_t n) { return tree.Is(has, n); })) { return {true, f.term}; }
    }
    std::vector<std::string> most1;  //what its word most often means: a school is a building, and those who teach there
    if (const Entry* e = Have(WordTo(k)); e && e->there) {
      const Entry got = *e;
      int n = 0;
      for (const Meant& m : got.means) { if (m.lang == "en" && PartNode(m.part) == CORE(noun) && m.forms.empty() && n++ < 3) { std::string s = m.text + " |"; for (const std::string& w : m.links) { s += " " + w; } for (const std::string& x : Defined1(s)) { most1.push_back(x); } } }
    }
    const bool ours = most || Narrow1(Would(v, at));  //what people and animals do; what any physical thing does (landing) takes no people
    if (ours && !Bodily(v) && (OfPeople(defs) || OfPeople(most1))) { return {true, World::Present(MkApp(World::W(CORE(having)), {one, World::W(CORE(people))}))}; }
    const std::set<std::string> says = SaysIt(v);
    for (const std::string& text : defs) {
      for (const std::string& w : Source1::Words(Plainly(text))) {
        const std::string low = Lower(w);
        bool so = says.contains(low);
        for (const auto& [stem, f] : lex.Unending(low)) { so |= says.contains(stem); }
        if (so) { return {true, 0}; }
      }
    }
    return {false, 0, !defs.empty()};
  }
  /* WHAT GOES WITH IT (World.h): what was said of a kind it can't be of, with nothing known to go with that kind, is kept (World::ties)
     till it's found what does: heard both ways TIE_SEEN times, once being enough to ask; or named by what the kind is (a glass, for
     holding liquids: a drink is of liquids), if the quality or doing is of something as narrow as that (Narrow1: of physical things says
     little, a day's definition naming the Earth); else it asks */
  void Tied(uint32_t t) {
    std::vector<World::Tying> found;
    if (World::Tense(t)) { world.Untied(t, found); }  //what's so, not what's asked or could be
    if (std::exchange(world.resettled, false)) { for (const Fact& f : world.facts) { if (f.Heard() && !f.generic) { world.Untied(f.term, found); } } }  //John drank the glass. Can any liquid be drunk? Yes
    for (const World::Tying& y : found) { if (std::ranges::none_of(world.ties, [&](const World::Tying& x) { return x.kind == y.kind && x.at == y.at && World::ScaleIn(x.of) == World::ScaleIn(y.of); })) { world.ties.push_back(y); } }
    bool settled = false;
    for (size_t i = 0; i < world.ties.size(); i++) {
      World::Tying& y = world.ties[i];
      TypeTree::Tie g;
      const int n = world.Heard2Ways(y, g);
      const uint32_t named = n ? 0 : ForWhat(y);
      if (!n && !named) { continue; }
      if (named) { g = {named, World::HowWith(y.kind)}; }
      y.what = g.what;
      y.how = g.how;
      if (named || n >= World::TIE_SEEN) { Hold whole; world.SettleTie(World::Tying(y)); i = -1; settled = true; }
    }
    if (settled) { world.Review(); }  //what was told means more now: he ate the food in the bowl
  }
  //Is kind k something that happens (a hike, a party), so what goes with it is so during it?
  bool Happens(uint32_t k) {
    for (uint32_t n : AboveAll(k)) { if (n == CORE(event) || tree.PropOf(n, "lasts")) { return true; } }  //a game lasts an hour
    const Meant* m = IsNoun(k) ? MeaningOf(k) : nullptr;
    if (!m) { return false; }
    const Gist h = Gist::Of(m->text, CORE(noun));  //a long walk: what's walked
    std::string b;
    return !Gist::Nodes(h.word.empty() ? h.lacks : h.word, CORE(action), b).empty() && !(h.node && Below(h.node, CORE(physical_thing)));
  }
  //What the kind's definition names that it can be said of: a container for holding liquids. 0 none
  uint32_t ForWhat(const World::Tying& y) {
    const uint32_t any = tree.IsVerbConcept(y.of) && y.at ? tree.Named(y.of, "anyto") : 0, base = any ? any : tree.IsVerbConcept(y.of) ? tree.OnlyOrMost(y.of, y.at) : tree.SaidOf(y.of);
    if (!Narrow1(base)) { return 0; }
    std::string b;
    const std::vector<std::string> defs = Defined(y.kind);
    for (size_t i = 0; i < defs.size() && i < 2; i++) {  //a glass is a vessel, and that's a container for liquid
      for (const std::string& w : Source1::Words(Plainly(defs[i]))) { for (uint32_t n : Gist::Nodes(Lower(w), CORE(noun), b)) { if (Below(n, base)) { return tree.Applies(y.of, n, y.at) == 1 ? n : base; } } }
    }
    return 0;
  }
  //Every scale there is, by imagining alone
  void AbstractAll() {
    for (uint32_t n = 1; n < tree.nodes.size(); n++) { if (tree.nodes[n].live && IsAdjective(n) && tree.nodes[n].kids.empty() && World::ScaleIn(n) != n) { Abstract(n, false); } }
    for (uint32_t n = 1; n < tree.nodes.size(); n++) { if (tree.nodes[n].live && IsAction(n) && !tree.nodes[n].heard.empty()) { AbstractDoing(n, false); } }
  }
  //What qualities it knows, or suspects, may be said of all of a kind: Any physical thing can be cold. / Can any object be old?
  std::vector<std::string> Bases(bool doings = false) {
    std::vector<std::string> out;
    for (uint32_t n = 1; n < tree.nodes.size(); n++) {
      if (!tree.nodes[n].live || !tree.nodes[n].props.contains("saidof") || tree.nodes[n].kids.empty()) { continue; }
      uint32_t q = n;
      while (!tree.nodes[q].kids.empty()) { q = tree.nodes[q].kids[0]; }  //a quality on the scale
      if (const uint32_t k = tree.SaidOf(n)) { out.push_back(Say(World::AnyCanBe({q, 0, k}))); }
    }
    for (uint32_t n = 1; doings && n < tree.nodes.size(); n++) {
      if (!tree.nodes[n].live || !tree.IsVerbConcept(n)) { continue; }
      for (uint32_t at = 0; at < 2; at++) {
        if (const uint32_t who = World::WhoCan(n, at); who && (tree.nodes[n].props.contains(at ? "anyto" : "anyby") || tree.nodes[n].props.contains(at ? "onlyto" : "onlyby") || tree.nodes[n].props.contains(at ? "mostto" : "mostby"))) { out.push_back(Say(who)); }
      }
    }
    for (const World::Base& b : world.bases) { out.push_back(Say(MkApp(MkTag("QUESTION"), {World::AnyCanBe(b)}))); }
    for (const World::Tying& y : world.ties) { out.push_back(Say(World::TieQ(y))); }
    return out;
  }
  //What text means where a quality's said of what goes with the thing it means: the night was cold => The air was cold during the night.
  std::string Literally(const std::string& text) { return Indirectly(text, true); }
  //...and the short way of saying it back: the air was cold during the night => The night was cold. As it was if there's none
  std::string Indirectly(const std::string& text, bool plain = false) {
    std::string out;
    Flavor fl;
    ::Mark m;
    m.feat = CORE(stand_in);
    fl.Add(m);
    for (const Reading& r : Understand(text)) {
      const uint32_t t = r.full ? IsApp(r.terms[0]) ? world.Attuned(CanonTerm(r.terms[0])) : r.terms[0] : 0, o = t && plain ? world.Literal(t) : 0;
      out += Sep(out) + (t ? plain ? Say(o ? o : t) : Speaking1(t, fl) : r.text);
    }
    return out;
  }
  std::string Speaking1(uint32_t t, const Flavor& fl) { Speaker sp; bool ok; return sp.Say(t, ok, fl); }
  //What ref has been heard with, and what it expects of it: how many times each
  std::string HeardWith(const std::string& ref) {
    const uint32_t n = Concept(ref);
    if (!n) { return ""; }
    std::string out = tree.HeardStr(n) + "\nexpects ";
    const auto* ex = tree.Expect(n);
    if (!ex) { return out + "nothing"; }
    for (size_t i = 0; i < ex->size(); i++) { out += i ? ", " : "["; for (size_t k = 0; k < (*ex)[i].size(); k++) { out += (k ? "|" : "") + tree.Ref((*ex)[i][k]); } if ((*ex)[i].empty()) { out += "_"; } }
    out += "]";
    if (const auto& l = tree.nodes[n].learnt; !tree.nodes[n].expect.empty() && !l.empty()) {  //told goes first: what it would have learned
      out += "\nheard  ";
      for (size_t i = 0; i < l.size(); i++) { out += i ? ", " : "["; for (size_t k = 0; k < l[i].size(); k++) { out += (k ? "|" : "") + tree.Ref(l[i][k]); } if (l[i].empty()) { out += "_"; } }
      out += "]";
    }
    out += "\nabout";
    for (uint32_t t : tree.nodes[n].near) { out += " " + tree.Ref(t); }
    return out;
  }

  /******************** SITUATION MODEL ***********************/
  /* What was understood, said back from this mind's side, minimal: "I loved my girlfriend. She left me. My
     girlfriend left me." => "You loved your girlfriend. Your girlfriend left you." (said twice: affirmed, once).
     exact: false if a sentence has no wording that reads back */
  std::string Recount(bool* exact = nullptr) {
    bool ok;
    std::string s = world.Recount(&ok);
    if (exact) { *exact = ok; }
    Fail(ok, "a fact has no wording that reads back");
    return s;
  }
  /* Text said by someone in particular (a name: "John"), so its claims are weighed by their trust (Belief.h):
     what John says and what Mary says can disagree, and the more trusted wins. "" = whoever is talking (@2) */
  std::vector<Reading> Hear(const std::string& who, const std::string& text, bool learn = false) {
    //if (Corrected(who, text)) { return {}; }  //when I said ..., I meant ... (CORRECTIONS)
    //journal.push_back({who, text, learn, tree, world, context});  //what it was like before: to go back to if misunderstood
    //if (journal.size() > JOURNAL_MAX) { journal.pop_front(); }
    uint32_t was = world.speaker;
    world.speaker = who.empty() ? SPEAKER : who[0] == '@' ? (uint32_t)std::stoul(who.substr(1)) : world.Real1(MkTag(who + "*"));
    if (!world.ents[world.speaker].reference && world.speaker != SELF) { world.listener = world.speaker; }  //whoever spoke last is who it answers (World.h LISTENER), not a reference work
    world.Meet(world.speaker);  //World.h STANDING
    std::vector<Reading> rs = Understand(text, learn);
    if (admitted && admitted == world.speaker) { admitted = 0; Redo(admitAt, nullptr); }  //I was wrong (and nothing said instead): taken back
    world.speaker = was;
    return rs;
  }
  /******************** WHO IT IS ***********************/
  /* A name typed shows nothing by itself. Who it is goes by signs (Sign): anything that only they, or only who they trust with it, would say, do or
     know. None is built in as the way: each is agreed on in words, whoever's it is, and read by its meaning (SignIn, WayTold), or comes of
     what it knows:
       this computer      whoever could log on to it: taken for who they say ([Ann] hello)
       words agreed on    we'll have a secret phrase "...", so you know it's me or a friend; if someone says "...", it is me; the passcode is ...
       the way it comes   if someone uses the phone, it is me ([Ann via phone])
       what only they know   only I know that the cat ate the fish; things they alone told it (World.h WHAT ONLY THEY KNOW): tell me something
                          only Ann would know. Needs nothing agreed on beforehand
     Whoever claims a name it knows over anything else, with no sign of it, is someone: heard as a stranger, and asked for what would show it.
     Once it's shown, what they said till then is theirs. Words that are a friend's too bring whoever says them in on the trust of whose
     they are (World.h STANDING: passed on), not as them. TRIES wrong answers, and no words are taken from there any more.
     The words themselves are never kept, said back, looked up or read: the sentence is read with something else in their place, and only a salted
     hash of them is kept (SLOW rounds).
       PROBLEM: words go as plain text: the channel has to keep them private (the app's work), and short ones can be guessed by whoever has the mind's files
       PROBLEM: the way it comes is only as good as the channel's word for it
       PROBLEM: it can't show who it is itself, to them
       PROBLEM: words agreed on, of more than one sentence, have to be all that's said */
  static constexpr int TRIES = 3;
  static constexpr int CHECKS = 30;        //sentences tried as the words, from one place
  static constexpr int SLOW = 5000;
  struct Way { uint32_t as = 0, says = 0; bool shown = false, asked = false; int tries = 0, checks = 0; std::string by; };
  std::map<std::string, Way> ways;       //channel and name => who it's taken for; only while it runs
  std::set<uint32_t> here;               //who talked on this computer since it woke
  std::vector<std::string> atOnce;       //to say with the answers
  std::vector<std::pair<uint32_t, std::string>> warned;  //whom to tell what
  static std::string CodeOf(const std::string& s) {  //as compared: words, in lower case
    std::string out;
    for (const std::string& w : Learned::Tokens(s)) {
      std::string k;
      for (const char c : Lower(w)) { if (std::isalnum((unsigned char)c) || (unsigned char)c >= 128) { k += c; } }
      if (!k.empty()) { out += Sep(out, " ") + k; }
    }
    return out;
  }
  static std::string Hex1(const auto& h) {
    std::string out;
    for (const unsigned char c : h) { out += "0123456789abcdef"[c >> 4]; out += "0123456789abcdef"[c & 15]; }
    return out;
  }
  static std::string HashOf(const std::string& salt, const std::string& code) {
    seal::Bytes h = seal::Hmac(salt, code);
    for (int i = 0; i < SLOW; i++) { h = seal::Hmac(h, code); }
    return Hex1(h);
  }
  //What s agrees on, if it does
  struct Agreed {
    enum { NO, WORDS, ASKS, HAVE, FORGET } is = NO;
    std::string code, called;  //the words, as compared; what they were called: secret phrase
    bool only = false;         //it shows the one who says so, no friend of theirs
  };
  static Agreed SignIn(const std::string& s) {
    Agreed a;
    //What's quoted, or after is (the passcode is blue river), or between says and the comma (if someone says blue river, it is me)
    std::string rest = s;
    size_t from = std::string::npos, to = 0;
    const auto between = [&](const std::string& l, const std::string& r) {
      const size_t i = s.find(l), j = i == std::string::npos ? i : s.find(r, i + l.size());
      if (j != std::string::npos && from == std::string::npos) { a.code = CodeOf(s.substr(i + l.size(), j - i - l.size())); from = i, to = j + r.size(); }
    };
    between("\"", "\"");
    between("\u201c", "\u201d");
    const bool quoted = from != std::string::npos;
    struct Word { std::string w; size_t at, end; };
    std::vector<Word> ws;
    for (size_t i = 0; i < s.size();) {
      while (i < s.size() && !std::isalnum((unsigned char)s[i])) { i++; }
      size_t j = i;
      while (j < s.size() && (std::isalnum((unsigned char)s[j]) || s[j] == '\'' || s[j] == '-' || (unsigned char)s[j] >= 128)) { j++; }
      if (j > i && !(quoted && i >= from && i < to)) { ws.push_back({Lower(s.substr(i, j - i)), i, j}); }
      i = std::max(j, i + 1);
    }
    const auto is = [](const std::string& w, const auto& f) { return std::ranges::any_of(lex.Analyze(w), [&](const Analysis& x) { return std::ranges::any_of(tree.WordSenses(x.lemma, language), [&](uint32_t n) { return f(tree.senses[n].node); }); }); };
    size_t named = 0;  //the word after what it's called
    for (size_t i = 0; i < ws.size() && !named; i++) {
      if (!is(ws[i].w, [](uint32_t n) { return tree.Flag(n, "secret"); })) { continue; }
      const bool noun = is(ws[i].w, [](uint32_t n) { return tree.Flag(n, "secret") && IsNoun(n); });
      if (noun) { a.called = ws[i].w; named = i + 1; }
      else if (i + 1 < ws.size() && !is(ws[i + 1].w, [](uint32_t n) { return n == CORE(that) || n == CORE(being); })) { a.called = ws[i].w + " " + ws[i + 1].w; named = i + 2; }
    }
    const auto copula = [&](size_t i) { return i < ws.size() && std::ranges::any_of(lex.Analyze(ws[i].w), [](const Analysis& x) { return lex.InRole("copula", x.lemma); }); };
    const bool asks = s.contains('?');
    if (!quoted && named && !asks && copula(named) && named + 1 < ws.size()) { from = ws[named + 1].at; to = std::min(s.find(',', from), s.size()); while (to > from && std::ispunct((unsigned char)s[to - 1])) { to--; } a.code = CodeOf(s.substr(from, to - from)); }
    if (!quoted && !named) {
      for (size_t i = 1; i + 1 < ws.size() && from == std::string::npos; i++) {
        const size_t e = s.find(',', ws[i].end);
        if (is(ws[0].w, [](uint32_t n) { return n == CORE(if_) || n == CORE(when); }) && is(ws[i].w, [](uint32_t n) { return n == CORE(saying); }) && e != std::string::npos && e > ws[i + 1].at) { from = ws[i + 1].at; to = e; a.code = CodeOf(s.substr(from, to - from)); }
      }
    }
    if (from == std::string::npos && !named) { return a; }
    if (from != std::string::npos) {  //read with something else there
      const bool beside = quoted && named && (named == ws.size() || ws[named].at > from) && ws[named - 1].end <= from;  //a secret phrase "..."
      std::string l = s.substr(0, from);
      if (beside) { while (!l.empty() && l.back() == ' ') { l.pop_back(); } }
      rest = l + (beside ? "" : MENTION_L + "words" + MENTION_R) + s.substr(to);
    }
    const Reading r = ::Read(::Hear(rest).toks, false, false);
    bool says = false, me = false, other = false, friend1 = false, forget = false, no = false, wh = false;
    std::function<void(uint32_t)> walk = [&](uint32_t t) {
      const Term x = terms.Get(t);
      if (x.k != TK::App) { return; }
      const uint32_t n = World::NodeOf(x.args[0]);
      says |= n == CORE(saying) && x.args.size() == 3 && IsMention(World::Name(x.args[2]));
      forget |= n == CORE(forgetting);
      no |= n == CORE(not_) || (n && tree.Flag(n, "ending"));
      if (n == CORE(being) && x.args.size() == 3 && World::BranchNodeOf(x.args[1]) == CORE(pronoun)) {  //it is me, or a friend
        std::function<void(uint32_t)> who = [&](uint32_t y) {
          const uint32_t k = World::NodeOf(y);
          me |= k == CORE(me) || k == CORE(i);
          other |= World::IsName(y);
          friend1 |= k && IsNoun(k) && tree.PropOf(k, "credit");
          if (const Term z = terms.Get(y); z.k == TK::App) { for (uint32_t q : z.args) { who(q); } }
        };
        who(x.args[2]);
      }
      for (uint32_t y : x.args) { walk(y); }
    };
    for (uint32_t t : r.terms) { walk(t); wh |= World::HasWh(t); }
    if (from == std::string::npos) {  //our secret phrase, not what it is
      if (forget || (no && !asks)) { a.is = Agreed::FORGET; }
      else if (asks) { a.is = wh ? Agreed::ASKS : Agreed::HAVE; }
      return a;
    }
    if (a.code.empty() || !(named || (says && me)) || other) { return a; }  //Tom said "hello"
    a.is = Agreed::WORDS;
    a.only = me && !friend1;
    return a;
  }
  //If someone uses the phone, it is me: the channel, "" if t says no such thing
  static std::string WayTold(uint32_t t) {
    if (!IsApp(t, 2) || !(World::NodeOf(World::Head(t)) == CORE(if_) || World::NodeOf(World::Head(t)) == CORE(when))) { return ""; }
    const auto isme = [](uint32_t y) {
      uint32_t c = World::VerbClause(y);
      if (IsApp(c, 2) && World::NodeOf(World::Head(c)) == CORE(knowing)) { c = World::VerbClause(World::Arg(c, 2)); }
      return IsApp(c, 2) && World::NodeOf(World::Head(c)) == CORE(being) && (World::NodeOf(World::Arg(c, 2)) == CORE(me) || World::NodeOf(World::Arg(c, 2)) == CORE(i));
    };
    const int w = isme(World::Arg(t, 1)) ? 2 : isme(World::Arg(t, 2)) ? 1 : 0;  //it's me when I use the phone; when it's me, I use the phone
    if (!w) { return ""; }
    std::string out;
    std::function<void(uint32_t)> walk = [&](uint32_t y) {
      const Term x = terms.Get(y);
      if (x.k != TK::App) { return; }
      if (x.args.size() == 2 && World::NodeOf(x.args[0]) == CORE(the) && terms.Get(x.args[1]).k == TK::Sym) { out = World::Name(x.args[1]); Unstar(out); }
      for (uint32_t z : x.args) { walk(z); }
    };
    walk(World::Arg(t, w));
    return Lower(out);
  }
  bool Agree(uint32_t by, const Agreed& a, const std::string& channel = "") {
    World::Sign g{by, a.only, a.called, channel};
    if (channel.empty()) {
      std::array<uint8_t, 16> r;
      if (a.code.empty() || !seal::Random(r.data(), r.size())) { return false; }
      g.salt = Hex1(r);
      g.hash = HashOf(g.salt, a.code);
    }
    std::erase_if(world.signs, [&](const World::Sign& o) { return o.by == by && o.channel == channel; });  //a new one takes the old one's place
    world.signs.push_back(g);
    return true;
  }
  //Does g show someone it takes for who? Their own, or one they're trusted with by whose it is
  bool SignOf(const World::Sign& g, uint32_t who) const {
    return g.by == who || (!g.only && std::ranges::any_of(world.backings, [&](const World::Backing& b) { return b.by == g.by && b.who == who && b.how > 0; }));
  }
  const World::Sign* Matches(const std::string& code) const {
    for (const World::Sign& g : world.signs) { if (!g.hash.empty() && seal::Same(HashOf(g.salt, code), g.hash)) { return &g; } }
    return nullptr;
  }
  uint32_t KnownAs(const std::string& name) const {
    const uint32_t t = MkTag(name + "*");
    for (uint32_t id : world.met) { if (world.ents[id].name == t) { return id; } }
    for (const World::Backing& b : world.backings) { if (world.ents[b.who].name == t) { return b.who; } }
    return 0;
  }
  //What would show who, in words; "" if nothing would yet
  std::string WouldShow(uint32_t who, const std::string& name) const {
    for (const World::Sign& g : world.signs) { if (!g.hash.empty() && SignOf(g, who)) { return g.called.empty() ? "What did we agree that you would say?" : "What is our " + g.called + "?"; } }
    return world.HasSecrets(who) ? "Tell me something only " + name + " would know." : "";
  }
  void Shown(Way& w, const std::string& name, const std::string& by) {
    w.shown = true;
    w.by = by;
    atOnce.push_back("Hello, " + name + ".");
    if (w.as) { world.claimants.erase(w.as); world.SameOne(w.as, w.says); }
  }
  static std::vector<std::string> Pieces(const std::string& part) {  //its sentences; a mark in quotes ends none
    std::vector<std::string> out(1);
    bool in = false;
    for (const char c : part) {
      out.back() += c;
      in ^= c == '"';
      if (!in && (c == '.' || c == '!' || c == '?' || c == '\n')) { out.push_back(""); }
    }
    if (out.back().empty()) { out.pop_back(); }
    return out;
  }
  //Who name is, heard over channel ("": this computer). part: what they said, less any words agreed on in it
  std::string HeardAs(const std::string& name, const std::string& channel, std::string& part) {
    if (!World::raised) { return name; }
    Way* w = nullptr;
    if (!channel.empty()) {
      w = &ways[channel + "/" + name];
      if (!w->as && !w->shown) {
        w->says = KnownAs(name);
        if (!w->says) { w->shown = true; }
        for (const World::Sign& g : world.signs) { if (!w->shown && g.channel == Lower(channel) && SignOf(g, w->says)) { w->shown = true; w->by = "You use the " + g.channel + "."; } }
      }
    }
    const auto id = [&] { return name.empty() ? SPEAKER : world.Real1(MkTag(name + "*")); };
    if (!w) { if (here.insert(id()).second && here.size() > 1) { world.Overheard(); } }
    //Who says the words: shown, or brought in by whose they are. 1 they were, 0 not, -1 theirs already
    const auto said = [&](const std::string& code) {
      const World::Sign* g = Matches(code);
      if (!g) { return 0; }
      if (w && !w->shown) { if (!SignOf(*g, w->says)) { return 0; } Shown(*w, name, "You said what we agreed on."); return 1; }
      const uint32_t me = id();
      if (me == g->by) { return -1; }
      if (g->only) { return 0; }
      world.Meet(me);
      world.Back({g->by, me, World::VOUCHED, g->by});
      atOnce.push_back("Thank you.");
      return 1;
    };
    const auto wrong = [&] {
      if (!w) { return; }
      w->tries++;
      atOnce.push_back(w->tries > TRIES ? "I will not take it from here any more." : "That is not it.");
      if (w->tries == TRIES && w->says) { warned.push_back({w->says, "Someone said that they were you, and did not know what we agreed on."}); }
    };
    const auto words = [](const std::string& s, const char* cls) { return std::ranges::any_of(Learned::Tokens(s), [&](const std::string& x) { return std::ranges::any_of(lex.Analyze(Lower(x)), [&](const Analysis& a) { return lex.HasClass(a.lemma, cls); }); }); };
    std::vector<std::string> ss = Pieces(part);
    if (ss.size() > 1 && !world.signs.empty() && (!w || w->tries < TRIES) && said(CodeOf(part)) != 0) { ss.clear(); }
    std::string rest;
    for (const std::string& s : ss) {
      const Agreed a = SignIn(s);
      const bool can = !w || w->shown;
      if (a.is == Agreed::ASKS) { atOnce.push_back("I can not say it. I only keep enough to know it when I hear it."); continue; }
      if (a.is == Agreed::HAVE) { atOnce.push_back(can && std::ranges::any_of(world.signs, [&](const World::Sign& g) { return !g.hash.empty() && SignOf(g, id()); }) ? "Yes." : "No."); continue; }
      if (a.is == Agreed::FORGET) { if (can) { const uint32_t me = id(); std::erase_if(world.signs, [&](const World::Sign& g) { return g.by == me && !g.hash.empty(); }); atOnce.push_back("I will not go by it any more."); } continue; }
      if (a.is == Agreed::WORDS) {
        if (w && w->tries >= TRIES) { wrong(); continue; }
        if (const int k = said(a.code)) { if (k < 0) { atOnce.push_back("I know it already."); } continue; }
        if (!can) { wrong(); continue; }
        world.Meet(id());
        atOnce.push_back(!Agree(id(), a) ? "I could not keep it." : a.only ? "I will know that it is you when I hear it." : "I will know that it is you or a friend when I hear it.");
        continue;
      }
      const std::string code = CodeOf(s);
      const bool few = !code.empty() && std::ranges::count(code, ' ') < 12;
      if (few && !world.signs.empty() && (!w || (w->tries < TRIES && ++w->checks <= CHECKS)) && said(code) != 0) { continue; }
      //A few words that say nothing of anyone (red river) answer what was asked, or would be
      if (few && w && !w->shown && std::ranges::count(code, ' ') < 6 && !words(s, "verb") && !words(s, "interjection") && std::ranges::any_of(world.signs, [&](const World::Sign& g) { return !g.hash.empty() && SignOf(g, w->says); })) { wrong(); continue; }
      rest += s;
    }
    part = rest;
    if (!w || w->shown) {
      world.shownBy = !w ? "You talk to me on my own computer." : w->by;
      world.showWith.clear();
      return name;
    }
    const std::string show = WouldShow(w->says, name);
    if (!w->as) {  //someone who says so: no name of their own
      Entity& e = world.New();
      e.SetKind(CORE(person));
      w->as = e.id;
      world.claimants.insert(w->as);
      if (show.empty()) { warned.push_back({w->says, "Someone said that they were you, and I could not tell. How can I know that it is you?"}); }
    }
    if (!w->asked) { w->asked = true; atOnce.push_back("I can not tell whether you are " + name + "." + (show.empty() ? "" : " " + show)); }
    world.shownBy.clear();
    world.showWith = show.empty() ? "" : show.starts_with("Tell") ? "You can tell me something only " + name + " would know." : "You can say what we agreed on.";
    return "@" + std::to_string(w->as);
  }
  //After they were heard: was it what only they'd know? a way to know them by? And what they're to be told
  void NowShown(const std::string& name, const std::string& channel) {
    if (!World::raised) { return; }
    Way* w = channel.empty() ? nullptr : &ways[channel + "/" + name];
    if (w && !w->shown && w->as && world.Shows1(w->as, w->says)) { Shown(*w, name, "You told me something only you would know."); }
    if (w && !w->shown) { return; }
    const uint32_t me = name.empty() ? SPEAKER : Source(name);
    std::erase_if(warned, [&](const auto& x) { if (x.first == me) { atOnce.push_back(x.second); } return x.first == me; });
    bool told = false;
    if (const uint32_t q = world.AskSide(me, told)) { atOnce.push_back((told ? "I was told not to trust you. " : "") + SayReply(q)); }  //their side (World.h STANDING)
  }
  //Text with speakers marked: "[John] the dog ran. [Mary] the dog didn't run." Unmarked text is the speaker's (@2)
  static constexpr std::string_view VIA = " via ";  //[Ann via phone]: how it came (WHO IT IS)
  std::vector<Reading> Converse(const std::string& text, bool learn = false) {
    std::vector<Reading> out;
    std::string who;
    auto mark = [&](size_t from) {  //[John]: a name, letters only (not [a_{ij}], [1 2 | 3 4], [AB]: math)
      for (size_t o = text.find('[', from); o != std::string::npos; o = text.find('[', o + 1)) {
        size_t c = text.find(']', o);
        if (c == std::string::npos) { return std::string::npos; }
        std::string n = text.substr(o + 1, c - o - 1);
        if (const size_t v = n.find(VIA); v != std::string::npos) { n = n.substr(0, v); }
        bool name = n.size() >= 2 && std::isupper((unsigned char)n[0]);
        bool lower = false;
        for (char ch : n) { name &= std::isalpha((unsigned char)ch) != 0; lower |= std::islower((unsigned char)ch) != 0; }
        if (name && lower) { return o; }
      }
      return std::string::npos;
    };
    for (size_t p = 0; p < text.size();) {
      //size_t open = text.find('[', p);
      size_t open = mark(p);
      std::string part = text.substr(p, open == std::string::npos ? std::string::npos : open - p);
      if (part.find_first_not_of(" \t\n") != std::string::npos) {
        const size_t v = who.find(VIA);
        const std::string name = who.substr(0, v), via = v == std::string::npos ? "" : who.substr(v + VIA.size());
        std::string as = HeardAs(name, via, part);  //(WHO IT IS)
        if (part.find_first_not_of(" \t\n") != std::string::npos) { for (Reading& r : Hear(as, part, learn)) { out.push_back(r); } }
        NowShown(name, via);
      }
      if (open == std::string::npos) { break; }
      size_t close = text.find(']', open);
      if (close == std::string::npos) { break; }
      who = text.substr(open + 1, close - open - 1);
      p = close + 1;
    }
    return out;
  }
  //How far a source is trusted (lo..hi, Belief.h). "" = whoever is talking, "me" = this mind
  Sure Trust(const std::string& who) { return world.TrustOf(Source(who)); }
  void SetTrust(const std::string& who, Sure t) { world.ents[Source(who)].trust = t; if (World::raised) { world.stood[Source(who)] = t; } }
  uint32_t Source(const std::string& who) { return who.empty() ? SPEAKER : who == "me" ? SELF : world.Real1(MkTag(who + "*")); }

  /* Thought: text this mind says to itself (inner speech while solving a problem). No one else is talking: its
     "I" is this mind (@1), and "you" is it too. Joins the situation model and the context like Understand */
  std::vector<Reading> Think(const std::string& text, bool learn = false) {
    uint32_t was = world.speaker;
    world.speaker = SELF;
    std::vector<Reading> rs = Understand(text, learn);
    world.speaker = was;
    for (const Reading& r : rs) { if (r.full && r.terms.size() == 1) { Thinks(text, r.terms[0]); } }  //inner speech is a thought (THINKING)
    return rs;
  }
  /* Answers to the questions in text (World.h ANSWERING), one per question, said canonically: "a hammer is a tool
     for hitting nails. what is a hammer for?" => "A hammer is for hitting nails." The text joins the model like
     Understand (statements in it teach first). Questions it can't answer from kinds yet are left out */
  std::vector<std::string> Reply(const std::string& text) {
    Arrive();  //what came while no one was talking
    {
      Hold whole;
      if (std::vector<std::string> l; WhichSaid(text, l)) { return l; }  //which of two it meant (WHICH IS MEANT)
      if (std::vector<std::string> l; NetTalk(text, l)) { return l; }  //of looking things up (THE NETWORK)
      if (std::vector<std::string> l; SendTalk(text, l)) { return l; }  //of what may go to another mind (WHAT'S SENT)
      if (std::vector<std::string> l; LanguageTalk(text, l)) { return l; }  //of a language it's learning (TAUGHT IN WORDS)
    }
    size_t from = world.replies.size();
    world.BeginTurn();  //what praise in this text is for: what was said since (World.h SHARING)
    //Converse(text);
    //bool waiting = !world.wanted.empty();  //it asked something: a bare answer (a hammer, yes) is meant
    bool waiting = !world.wanted.empty() || world.NameAsked() || world.tieAsked.of || world.leftAsked || world.sideAsked || world.sizeAsked || world.side.who;  //it asked something: a bare answer (a hammer, yes, songbirds, my left) is meant
    atOnce.clear();
    std::vector<Reading> rs = Converse(text);
    std::vector<std::string> out = std::exchange(atOnce, {});
    if (!corrected.empty()) { out.push_back(corrected); corrected.clear(); from = replyFrom; }  //understood again (CORRECTIONS): what's said after it answered as usual
    for (const Reading& r : rs) {
      if (Meaningful(r, waiting) || (r.terms.size() == 1 && world.BareWhy(r.terms[0]))) { continue; }
      if (r.terms.size() == 1 && World::JustWhy(r.terms[0]) && std::ranges::any_of(world.replies, [](const auto& q) { return World::JustWhy(q.first); })) { continue; }  //answered, and more asked since
      world.replies.resize(std::min(from, world.replies.size()));  //what came with it was likely misheard too: not answered
      //return {NOT_UNDERSTOOD};
      //return {NotUnderstood()};
      out.push_back(NotUnderstood());  //what it had to say anyway isn't lost
      return out;
    }
    world.Teach();  //what the story comes to (World.h MORALS)
    Wondered();  //why the story's acts were done, thought while reading (World.h OUTCOMES)
    SizedNow(from);
    for (size_t i = from; i < world.replies.size(); i++) {
      if (world.Withheld(world.replies[i].first, world.replies[i].second)) { out.push_back("I can not say that."); continue; }  //it's someone else's to know (World.h WHAT ONLY THEY KNOW)
      if (world.replies[i].second == World::DontKnow() && !unheard.empty()) { later.push_back({unheard, text}); unheard.clear(); out.push_back("I will look it up."); continue; }  //how cat sounds
      if (world.replies[i].second == World::DontKnow() && Lacking()) { promised = true; owed.push_back(SayTerm(world.replies[i].first)); out.push_back("I do not know yet. I will look it up."); continue; }  //answered when it's found (Arrive)
      if (world.replies[i].second == World::DontKnow()) { if (const std::string a = AskedOpen(world.replies[i].first); !a.empty()) { out.push_back(a); continue; } }  //OPEN QUESTIONS
      out.push_back(SayReply(world.replies[i].second));
    }
    return out;
  }

  std::string SayReply(uint32_t t) {
    Speaker sp;
    bool ok;
    if (std::string q; World::IsQuoted(t, q)) { return q; }  //a proof, said
    //out.push_back(sp.Say(world.replies[i].second, ok));
    //out.push_back(sp.Say(world.Trim(world.replies[i].second), ok));  //as much as they want said (World.h LISTENER)
    return sp.Say(world.Trim(t), ok, world.ReplyFlavor());  //as much as they want said (World.h LISTENER), in their register (REGISTER)
  }

  /* Acts asked why of while reading (World.h OUTCOMES: Anticipate), as inner speech: "Why did the wolf come to the first
     house? The wolf probably wanted to eat the first pig." (or only the question, when nothing it knows answers it) */
  size_t whysThought = 0;
  void Wondered() {
    for (; whysThought < world.whys.size(); whysThought++) {
      auto [act, answer] = world.whys[whysThought];
      std::vector<bool> said(world.ents.size(), true);
      uint32_t q = MkApp(World::W(CORE(why)), {MkApp(MkTag("QUESTION"), {world.Speakable(act, said)})});
      std::string s = SayTerm(q);
      auto ex = world.Explain(act);
      if (!ex.empty() && ex[0].second >= World::CLEAR_P) { s += " " + SayTerm(world.Speakable(World::Probably(ex[0].first->claim), said)); }
      else if (uint32_t u = world.Unclear(act, act)) { s += " " + Unend(SayTerm(World::Arg(u, 2))) + "."; }  //maybe this, maybe that
      Thinks(s, answer ? answer : act);
    }
    for (int l : world.recognized) {  //a story told again (World.h LIFE)
      int first = world.lines[l].same;
      uint32_t told = world.ToldBy(first);
      std::vector<bool> said(world.ents.size(), true);
      Thinks("I have heard this story before" + std::string(told ? ": " + Lower1(Unend(SayTerm(world.Speakable(told, said)))) : "") + ".", told);
    }
    world.recognized.clear();
  }
  /* Does a reading say something: a statement, question, command or interjection (yes), or a bare answer when this
     mind is waiting for one? "x is a number x(y+1)" segments as x + is a number x(y+1)?: x alone says nothing */
  static constexpr const char* NOT_UNDERSTOOD = "I don't understand what you're trying to say.";
  //Said in the language spoken: English's words as they were, another's the meaning I do not understand you (je ne vous comprends pas)
  std::string NotUnderstood() {
    if (language == 0) { return NOT_UNDERSTOOD; }
    uint32_t t = MkApp(MkTag("PRESENT"), {MkApp(World::W(CORE(not_)), {MkApp(World::W(CORE(understanding)), {World::W(CORE(me)), World::W(CORE(you))})})});
    Speaker sp;
    bool ok = false;
    return sp.Say(t, ok, world.ReplyFlavor());
  }
  static bool Meaningful(const Reading& r, bool waiting) {
    if (r.terms.size() == 1 && World::Because(r.terms[0]) != r.terms[0]) { return true; }  //because he is kind: an answer to why (World.h MOTIVES)
    if (!r.full || r.terms.size() != 1) { return false; }
    uint32_t t = r.terms[0];
    if (Speaker::IsClause(t) || waiting || World::Praise(t)) { return true; }  //good job: praise (World.h SHARING)
    if (World::T(t).k == TK::Sym && World::Goodness(t)) { return true; }  //great.: that is great, said of what just happened (World.h ATTITUDE)
    if (IsApp(t, 1) && World::HeadIs(World::Arg(t, 1), "QUESTION")) { return true; }  //how much do you trust John?
    uint32_t h = IsApp(t) ? World::Head(t) : t;
    std::string n = World::T(h).k == TK::Sym ? World::Name(h) : "";
    return n == "QUESTION" || n == "COMMAND" || Speaker::Branch(h) == "interjection" || Speaker::Branch(h) == "conjunction";
  }

  static uint32_t LanguageNode(const std::string& lang) { return CodeLang::Language(lang); }

  static bool IsPages(uint32_t n) { return n && (CodeLang::Fact(n, CORE(block_marking)) == CORE(tag) || tree.IsAnc(n, CORE(style_language))); }  //what's on a page, or how it looks: nothing that runs (Page.h)
  /* What a page gives a reader (Page.h): its title, headings, links and text as shown. address: where it's from, for its
     links; from: the folder it's in, for style sheets saved beside it. Nothing is fetched or run */
  PageLang::Page ReadPage(const std::string& text, const std::string& address = "", const std::string& from = "", const std::string& lang = "HTML") {
    PageLang g;
    PageLang::Page p;
    const uint32_t n = LanguageNode(lang);
    if (!n || CodeLang::Fact(n, CORE(block_marking)) != CORE(tag)) { p.err = lang + " isn't a language of pages"; }
    else if (!g.Load(dir, n)) { p.err = g.err; }
    else { p = g.Gives(text, address, from); }
    if (!p.err.empty()) { Fail(false, p.err); }
    return p;
  }
  /* A program's text read into its meaning, with how it was written beside it (Code.h); err says where and why when it can't be */
  //from: the folder it's in, for files it includes
  Program ReadCode(const std::string& lang, const std::string& text, const std::string& from = "") {
    Program p;
    p.lang = lang;
    const uint32_t n = LanguageNode(lang);
    if (IsPages(n)) { PageLang g; if (g.Load(dir, n)) { return g.Read(text); } p.err = g.err; Fail(false, p.err); return p; }
    CodeLang c;
    if (!n) { p.err = lang + " isn't a computer language it knows"; }
    else if (!c.Load(dir, n)) { p.err = c.err; }
    else { p = c.ReadText(text, from); }
    if (!p.err.empty()) { Fail(false, p.err); }
    return p;
  }
  //A program's meaning as text in a language: as it was written, in its own; as that language would first say it, in another ("" and err if it can't)
  std::string WriteCode(const std::string& lang, Program p) {
    const uint32_t n = LanguageNode(lang);
    CodeLang c;
    if (!n || !p.term) { Fail(false, n ? "no program to write" : lang + " isn't a computer language it knows"); return ""; }
    if (IsPages(n)) {
      PageLang g, b;
      if (!g.Load(dir, n) || !b.Load(dir, n)) { Fail(false, g.err); return ""; }
      const std::string s = g.Write(p);
      if (s.empty()) { Fail(false, g.err); return ""; }
      if (b.Read(s).term != p.term) { Fail(false, "it would be read as something else: a browser moves some of what's in it"); return ""; }
      return s;
    }
    if (!c.Load(dir, n)) { Fail(false, c.err); return ""; }
    if (p.lang.empty()) { p.term = c.Named(p.term, false); if (ToValues::Loose(n)) { p.term = ToValues::Dressed(p.term, ToValues::NamesOf(c), c.said, [&](uint32_t x) { return c.HasRow(x); }); } }  //from steps said (ReadSteps): plus is this language's own, and so is what its library calls a list's length
    if (p.lang != c.name) { p.marks.clear(); }  //PROBLEM: comments are lost, their places being the first language's
    c.careful = p.lang != c.name;
    std::string s = c.WriteText(p);
    if (!c.err.empty()) { Fail(false, c.err); return ""; }
    if (const Program back = c.ReadText(s, p.from); back.term != p.term) { Fail(false, "it would be read as something else" + (back.err.empty() ? "" : ": " + back.err)); return ""; }
    return s;
  }

  /* Runs a program's meaning on its own machine (Program.h, Machine.h): what it printed, or why it stopped and where. It can
     do nothing but print, and only so much of anything (Limits) */
  mach::Ran RunCode(const Program& p, const mach::Limits& lim = {}) {
    mach::Ran r;
    mach::Code code;
    dyn::Code loose;
    dyn::Names names;
    std::vector<int> lines;
    const bool holds = ToValues::Loose(LanguageNode(p.lang));  //which machine: whether its names can hold anything
    r.err = holds ? MakeLoose(p, loose, names, lines) : MakeCode(p, code, lines);
    if (r.err.empty()) {
      if (holds) { dyn::VM vm(loose, names, dyn::Doings(), lim); r = vm.Go(); }
      else { r = mach::Run(code, lim); }
      const int line = r.at >= 0 && r.at < lines.size() ? lines[r.at] : 0;
      if (!r.ok && !r.in.empty()) { r.err = (line ? "line " + std::to_string(line) + ", " : "") + "in " + r.in + ": " + r.err; }
    }
    if (!r.err.empty()) { Fail(false, r.err); }
    return r;
  }
  //The instructions a program is made into, a line each (./tai -run LANG FILE -list), "" if it can't be run
  std::string ListCode(const Program& p) {
    std::vector<int> lines;
    mach::Code code;
    dyn::Code loose;
    dyn::Names names;
    const bool holds = ToValues::Loose(LanguageNode(p.lang));
    if (const std::string why = holds ? MakeLoose(p, loose, names, lines) : MakeCode(p, code, lines); !why.empty()) { Fail(false, why); return ""; }
    return holds ? dyn::List(loose) : mach::List(code);
  }
  std::string MakeLoose(const Program& p, dyn::Code& code, dyn::Names& names, std::vector<int>& lines) {  //Loose.h
    const uint32_t n = LanguageNode(p.lang);
    CodeLang c;
    if (!p.term) { return p.err.empty() ? "no program to run" : p.err; }
    if (!c.Load(dir, n)) { return c.err; }
    ToValues m(p, c);
    if (!m.Make()) { return m.err; }
    code = std::move(m.code);
    names = std::move(m.names);
    lines = std::move(m.lines);
    return "";
  }
  std::string MakeCode(const Program& p, mach::Code& code, std::vector<int>& lines, bool alone = true) {  //"", or why it can't be. alone: there's nothing more of it (C's main is here)
    const uint32_t n = LanguageNode(p.lang);
    if (ToValues::Loose(n)) { dyn::Code l; dyn::Names names; return MakeLoose(p, l, names, lines); }
    CodeLang c;
    if (!p.term) { return p.err.empty() ? "no program to run" : p.err; }
    if (IsPages(n)) { return "there's nothing in " + p.lang + " to run: it only says " + (tree.IsAnc(n, CORE(style_language)) ? "how a page looks" : "what's on a page"); }
    if (!n || !c.Load(dir, n)) { return n ? c.err : p.lang + " isn't a computer language it knows"; }
    ToMachine m(p, c);
    m.alone = alone;
    if (!m.Make()) { return m.err; }
    code = std::move(m.code);
    lines = std::move(m.lines);
    return "";
  }

  /* Is it a program of that language: read, and its names and kinds of value checked, without running it? "", or why not.
     A part of one is (C without main) */
  std::string ValidCode(const std::string& lang, const std::string& text, const std::string& from = "") {
    const Program p = ReadCode(lang, text, from);
    if (!p.term) { return p.err; }
    if (IsPages(LanguageNode(lang))) { return ""; }  //PROBLEM: any text is a page, as browsers have it; what the standard calls an error isn't told
    mach::Code code;
    std::vector<int> lines;
    return MakeCode(p, code, lines, false);
  }
  /* The same text in two languages: why it isn't one's, or what it prints there. same: nothing tells them apart */
  struct CodeIn { std::string lang, why, out; };
  struct Differs { CodeIn a, b; bool same = false; };
  Differs CodeDiffers(const std::string& a, const std::string& b, const std::string& text, const std::string& from = "") {
    auto in = [&](const std::string& lang) {
      CodeIn c{lang, ValidCode(lang, text, from)};
      if (c.why.empty()) { const mach::Ran r = RunCode(ReadCode(lang, text, from)); c.out = r.out + (r.ok ? "" : "! " + r.err); }
      return c;
    };
    if (IsPages(LanguageNode(a)) || IsPages(LanguageNode(b))) {  //nothing to run: only whether it's one
      Differs d{{a, ValidCode(a, text, from)}, {b, ValidCode(b, text, from)}};
      d.same = d.a.why.empty() && d.b.why.empty() && a == b;
      return d;
    }
    Differs d{in(a), in(b)};
    d.same = d.a.why.empty() == d.b.why.empty() && d.a.out == d.b.out;
    return d;
  }

  /* A program said again in another language (Translate.h): what it does kept where the two do things differently, by the ways of
     Data/code/ways.txt, and tried: both are run, and it's only given if they print the same. text: the program; why: why
     there's none (a kind with doings of its own in C); notes: what's worth knowing of it.
     It's shown to do the same for the one run it has, with nothing asked of whoever runs it, not for every way it could go */
  CodeInAnother TranslateCode(const Program& p, const std::string& to) {
    CodeInAnother o;
    const uint32_t a = LanguageNode(p.lang), b = LanguageNode(to);
    if (!p.term) { o.why = p.err.empty() ? "no program to translate" : p.err; }
    else if (!b) { o.why = "I don't know a computer language called " + to; }
    else if (IsPages(a) || IsPages(b)) { o.why = "what's on a page, or how it looks, isn't something to run"; }
    else {
      Ways ways;  //read afresh: what it names are the tree's concepts, and that may be another by now
      if (!ways.Load(dir + "/code/ways.txt")) { o.why = ways.err; Fail(false, o.why); return o; }
      o = CodeInAnother::From(dir, ways, p, a, b);
      if (!o.text.empty() && std::ranges::any_of(p.marks, [](const CodeMark& m) { return m.what == "after" || m.what == "before" || m.what == "above"; })) { o.notes.push_back("its comments are left out"); }
    }
    if (!o.why.empty()) { Fail(false, o.why); }
    return o;
  }

  /* What a program does, in the language spoken (Explain.h). steps: its meaning a line a step, by that language's rows (Code.h
     TONGUES), only if they read back to the same; comes: what it comes to, a sentence each, only what was checked: what it
     prints by running it, what a function of whole numbers gives back by induction and by trying it. err: why not */
  struct Explained { std::string steps, err; std::vector<std::string> comes; };
  Explained ExplainCode(const Program& p) {
    Explained x;
    CodeLang t;
    x.steps = SayCode(p, x.err);
    if (!x.err.empty()) { Fail(false, x.err); return x; }
    if (IsPages(LanguageNode(p.lang))) { return x; }  //a page does nothing: its steps are what's on it
    if (Asks(p.term)) { return x; }  //nor does a lesson program, but to the mind it's given to: LookOver says what
    Tongue(t);
    CodeLang had;  //the program's own language, for what its definitions stand for and for trying its functions
    std::vector<CodeLang::Item> items;
    CodeLang::Defs macros;
    if (!had.Load(dir, LanguageNode(p.lang)) || !had.Whole(p, items, macros)) { return x; }
    const bool main = had.rules.contains("starts at main"), loose = ToValues::Loose(LanguageNode(p.lang));
    std::vector<uint32_t> outs, defs, others, all;
    bool does = false;
    for (const auto& i : items) {
      uint32_t d = i.term;
      while (Explain::Key(d) == "kept") { d = Explain::Args(d)[0]; }
      all.push_back(d);
    }
    for (uint32_t i : all) {
      const std::string k = Explain::Key(i);
      if (main ? k == "define-function" && CodeLang::Raw(Explain::Args(i)[0]) == "main" : !k.starts_with("define-")) { does = true; }
      else if (k.starts_with("define-")) { defs.push_back(i); }
    }
    if (main) {  //all but main, as it was written
      for (uint32_t i : Explain::Args(p.term)) { if (Explain::Key(i) != "define-function" || CodeLang::Raw(Explain::Args(i)[0]) != "main") { others.push_back(i); } }
    }
    else { others = defs; }
    const uint32_t whole = t.Named(MkApp(Explain::C("whole-program"), all), true);
    if (does) {
      const mach::Limits lim;
      mach::Code code;
      dyn::Code any;
      dyn::Names names;
      std::vector<int> lines;
      if (const std::string why = loose ? MakeLoose(p, any, names, lines) : MakeCode(p, code, lines); !why.empty()) { outs.push_back(MkApp(Explain::C("cannot-run"), {Explain::Sym(Explain::Quote(why))})); }
      else {
        const mach::Ran r = loose ? dyn::VM(any, names, dyn::Doings(), lim).Go() : mach::Run(code, lim);
        const int line = r.at >= 0 && r.at < lines.size() ? lines[r.at] : 0;
        outs.push_back(Explain::Printed(r.out));
        if (!r.ok && r.steps >= lim.steps) { outs.push_back(MkApp(Explain::C("still-going"), {Explain::Sym(std::to_string(lim.steps))})); }
        else if (!r.ok) {
          std::vector<uint32_t> a = {Explain::Sym(Explain::Quote(r.err))};
          if (line) { a.push_back(Explain::Num(line)); }
          outs.push_back(MkApp(Explain::C("stopped-by"), a));
        }
      }
    }
    Explain e(whole);
    int fits = 0;  //the fewest bits its numbers have, where one could go past them
    for (uint32_t d : defs) {
      if (loose || Explain::Key(d) != "define-function") { continue; }  //PROBLEM: what a function of values of any kind gives back isn't worked out
      const uint32_t f = Explain::Args(d)[0];
      const uint32_t claim = e.Gives(CodeLang::Raw(f), [&](const std::vector<long long>& v) -> std::optional<long long> {
        std::vector<uint32_t> is = others, a = {f};
        for (long long n : v) { a.push_back(n < 0 ? MkApp(CodeLang::Concept(main ? "kinded-negative-of" : "wrapping-negative-of"), {Explain::Num(-n)}) : Explain::Num(n)); }
        const uint32_t call = MkApp(Explain::C("call"), a);
        if (main) {
          const uint32_t show = MkApp(Explain::C("print-by-form"), {Explain::Sym("\"%ld\""), MkApp(Explain::C("converted-to"), {Explain::C("signed-64"), call})});
          is.push_back(MkApp(Explain::C("define-function"), {Explain::Sym("main"), Explain::C("signed-32"), MkApp(Explain::C("takes"), {}), MkApp(Explain::C("block-of"), {show})}));
        }
        else { is.push_back(MkApp(Explain::C("show"), {call})); }
        Program one;
        one.lang = p.lang;
        one.files = p.files;
        one.term = MkApp(Explain::C("whole-program"), is);
        mach::Code code;
        mach::Limits lim;
        lim.steps = 1000000;
        ToMachine m(one, had);
        if (!m.Make()) { return std::nullopt; }
        code = std::move(m.code);
        const mach::Ran r = mach::Run(code, lim);
        const auto ls = Explain::LinesOf(r.out);
        if (!r.ok || ls.size() != 1 || !ls[0].num) { return std::nullopt; }
        return ls[0].v;
      });
      if (claim) { outs.push_back(claim); if (Explain::Grows(claim)) { const int b = Explain::BitsOf(e.size); fits = fits ? std::min(fits, b) : b; } }
    }
    if (fits) { outs.push_back(MkApp(Explain::C("while-it-fits"), {Explain::Num(fits)})); }
    if (outs.empty()) { return x; }
    std::stringstream ls(SaidIn(t, MkApp(Explain::C("outcomes"), outs), x.err));
    for (std::string l; std::getline(ls, l);) { x.comes.push_back(l); }
    if (!x.err.empty()) { Fail(false, x.err); }  //the steps still stand
    return x;
  }
  static bool Asks(uint32_t t) {  //does a program ask for changes to a mind (LESSON PROGRAMS)?
    const Term x = terms.Get(t);
    if (x.k == TK::App) { return std::ranges::any_of(x.args, Asks); }
    return x.s && x.s < tree.senses.size() && tree.IsAnc(tree.senses[x.s].node, CORE(changing_a_mind));
  }
  //Only its steps, without running it
  std::string SayCode(const Program& p, std::string& err) {
    CodeLang t;
    if (!p.term) { err = p.err.empty() ? "no program to explain" : p.err; return ""; }
    if (!Tongue(t)) { err = t.err; return ""; }
    uint32_t term = p.term;
    const uint32_t n = LanguageNode(p.lang);
    if (n && ToValues::Loose(n)) {  //its library's doings by what they do
      CodeLang c;
      if (!c.Load(dir, n)) { err = c.err; return ""; }
      term = ToValues::Plain(term, ToValues::NamesOf(c), [&](uint32_t x, bool value) { return t.HasRow(t.Named(x, true), value); });
    }
    return SaidIn(t, t.Named(term, true), err);
  }
  //Steps as ExplainCode says them, read as a program: write it with WriteCode in a language that can say it
  Program ReadSteps(const std::string& text) {
    Program p;
    CodeLang t;
    if (!Tongue(t)) { p.err = t.err; }
    else { p = t.ReadText(text); }
    p.lang = "";
    if (!p.err.empty()) { Fail(false, p.err); }
    return p;
  }
  bool Tongue(CodeLang& t) { return t.LoadTongue(dir, lex.LangDir(dir) + "/programs.txt", lex.grammar); }
  std::string SaidIn(CodeLang& t, uint32_t term, std::string& err) {
    Program p;
    p.term = term;
    const std::string s = t.WriteText(p);
    if (!t.err.empty()) { err = t.err; return ""; }
    if (const Program back = t.ReadText(s); back.term != term) { err = "it would be read as something else" + (back.err.empty() ? "" : ": " + back.err); return ""; }
    return s;
  }

  //The computer languages for a purpose, said as doing it: describing web pages => {HTML} (World.h WHICH KINDS)
  std::vector<std::string> LanguageFor(const std::string& purpose) {
    std::vector<std::string> out;
    uint32_t under = 0;
    const World::Statement st = World::WhichQ(CanonTerm(Meaning("which language is for " + purpose + "?")), under);
    for (uint32_t n : under ? World::KindsWith(CORE(computer_language), st.key, st.val) : std::vector<uint32_t>()) { out.push_back(tree.Name(n)); }
    return out;
  }

  /* How a computer language is built and what it's for (the dictionary's slots: World.h Mechanism), its own or had from
     the one it's a kind of (C++ from C): {block marking, indentation}. What it can't be used for: {not purpose, ...} */
  std::vector<std::pair<std::string, std::string>> LanguageFacts(const std::string& lang) {
    std::vector<std::pair<std::string, std::string>> out;
    const uint32_t n = LanguageNode(lang);
    if (!n) { Fail(false, lang + " isn't a computer language it knows"); return out; }
    std::vector<uint32_t> keys;
    for (uint32_t a : tree.Lineage(n)) { for (const Slot& sl : tree.nodes[a].slots) { if (sl.val && !IsIn(sl.key, keys)) { keys.push_back(sl.key); } } }
    for (uint32_t k : keys) {
      for (const SlotEntry& sl : tree.SlotEntries(n, k)) {
        std::string v = Say(sl.val);
        if (v.empty()) { v = tree.MeaningStr(sl.val); }
        if (v.ends_with('.')) { v.pop_back(); }
        if (!v.empty() && !World::KindName(sl.val)) { v[0] = std::tolower((unsigned char)v[0]); }  //a value, not a sentence
        out.push_back({(sl.share.None() ? "not " : "") + tree.Name(k), v});
      }
    }
    return out;
  }

  /* Its personality now (World.h PERSONALITY): each trait as "humor -0.7 (serious..funny)", in the situation it's in
     (math, story, help, talk) with what the listener asked */
  std::vector<std::string> Personality() const {
    std::vector<std::string> out;
    uint32_t p = CORE(personality);
    for (uint32_t n = 1; p && n < tree.nodes.size(); n++) {
      if (tree.nodes[n].parent != p || !tree.nodes[n].live) { continue; }
      std::string lo, hi;
      for (uint32_t k = 1; k < tree.nodes.size(); k++) {
        if (tree.nodes[k].parent != n) { continue; }
        if (tree.Flag(k, "low") && lo.empty()) { lo = tree.Name(k); }
        if (tree.Flag(k, "high") && hi.empty()) { hi = tree.Name(k); }
      }
      std::ostringstream o;
      o << tree.Name(n) << " " << world.Trait(tree.Name(n)) << " (" << lo << ".." << hi << ")";
      out.push_back(o.str());
    }
    return out;
  }
  /* What told events did to whom (World.h EMOTIONS), in told order: "The wolf wanted to eat the first pig: the first
     pig afraid", and surprised (how much) when the mind expected otherwise */
  std::vector<std::string> Emotions() {
    std::vector<std::string> out;
    std::vector<bool> said(world.ents.size(), true);
    for (const Fact& f : world.facts) {
      if (f.felt.empty() && f.surprise < World::SURPRISED_AT) { continue; }
      bool against = !f.just.empty() && std::ranges::all_of(f.just, [](const Just& j) { return j.against; });  //as told: Tweety does not fly
      std::string s = Unend(SayTerm(world.Speakable(against ? World::Negated(f.term) : f.term, said))) + ":";
      bool first = true;
      for (const Feeling& x : f.felt) {
        std::string who = Lower1(Unend(SayTerm(world.Speakable(World::Ref(x.who), said))));
        s += std::string(first ? " " : ", ") + who + " " + x.kind;
        first = false;
      }
      if (f.surprise >= World::SURPRISED_AT) {
        std::ostringstream o;
        o << std::round(f.surprise * 100) / 100;
        s += std::string(first ? " " : ", ") + "surprised " + o.str();
      }
      out.push_back(s);
    }
    return out;
  }
  /* Why each act was done, as it weighs it (World.h EXPLAINING): "The stranger gave you a gift: the stranger was kind
     0.42, the stranger wanted to get something from you 0.33" */
  std::vector<std::string> Explanations() {
    std::vector<std::string> out;
    std::vector<bool> said(world.ents.size(), true);
    std::vector<uint32_t> acts;
    for (const auto& h : world.hyps) { AddNew(acts, h.act); }
    for (uint32_t a : acts) {
      std::string s = Unend(SayTerm(world.Speakable(a, said))) + ":";
      bool first = true;
      for (auto [h, p] : world.Explain(a)) {
        std::ostringstream o;
        o << std::round(p * 100) / 100;
        s += std::string(first ? " " : ", ") + Lower1(Unend(SayTerm(world.Speakable(h->claim, said)))) + " " + o.str();
        first = false;
      }
      out.push_back(s);
    }
    return out;
  }
  /******************** WORLDS ***********************/
  //The referent said as said (Mary, the marble), case aside; 0 if none
  uint32_t Referent(const std::string& said) {
    auto low = [](std::string s) { for (char& c : s) { c = std::tolower((unsigned char)c); } return s; };
    std::vector<bool> all(world.ents.size(), true);
    for (uint32_t id = FIRST_THING; id < world.ents.size(); id++) {
      if (world.ents[id].hidden || world.ents[id].as) { continue; }
      if (low(Unend(SayTerm(world.Speakable(World::Ref(id), all)))) == low(said)) { return id; }
    }
    return 0;
  }
  /* What someone believes (World.h WORLDS), worked out from what they saw and were told: {"Mary"} => "Mary put the
     marble in the basket.", ...; a chain is nested: {"Anne", "Mary"}: what Anne thinks Mary believes */
  std::vector<std::string> Believes(const std::vector<std::string>& chain) {
    std::vector<uint32_t> ids;
    for (const std::string& w : chain) {
      uint32_t id = Referent(w);
      if (!id) { return {}; }
      ids.push_back(id);
    }
    std::vector<std::string> out;
    for (uint32_t t : world.BelievedBy(ids)) { out.push_back(SayTerm(t)); }
    return out;
  }
  //Everyone and everything met (World.h QUESTIONS OF ONES), of one kind if it's given (dog): their referents
  std::vector<uint32_t> Ones(const std::string& kind = "") {
    const uint32_t k = kind.empty() ? 0 : Concept(kind);
    std::vector<uint32_t> out;
    if (!kind.empty() && !k) { return out; }
    for (uint32_t id = FIRST_THING; id < world.ents.size(); id++) {
      const uint32_t its = world.IsMet(id) ? world.ents[id].Kind() : 0;
      if (world.IsMet(id) && (!k || (its && tree.Is(its, k) && !world.DenyOf(id)))) { out.push_back(id); }
    }
    return out;
  }
  //What one met is, as a line: Rex: a dog; brown, big; John's; in the forest
  //A word as one of the words (World.h WORDS AS ONES): what's so of it as written and said, a line each
  std::vector<std::string> AboutWord(const std::string& w) {
    LendMind();
    std::vector<std::string> out = {"word: " + w, "spelled: " + WordFacts::Spelt(w)};
    const auto list = [&](const std::string& what, const std::vector<std::string>& v) { std::string s; for (const std::string& x : v) { s += Sep(s, ", ") + x; } if (!s.empty()) { out.push_back(what + ": " + s); } };
    std::vector<std::string> langs, kinds, sounds;
    for (const std::string& l : World::Tongues(w)) { langs.push_back(WordFacts::TongueName(l).empty() ? l : WordFacts::TongueName(l)); }
    for (uint32_t k : World::ClassesOf(w)) { kinds.push_back(tree.Spell(tree.WordFor(k, 0))); }
    for (const Sounded& s : World::SoundsOf(w)) { sounds.push_back(s.ipa); }
    list("language", langs);
    list("kind", kinds);
    list("sound", sounds);
    if (const uint32_t m = World::ListOf(World::Meanings1(w), CORE(or_))) { out.push_back("means: " + Unend(Lower1(SayTerm(m)))); }
    for (const auto& [name, k] : std::vector<std::pair<std::string, uint32_t>>{{"plural", CORE(plural)}, {"past", CORE(past)}, {"opposite", CORE(opposite)}, {"same", CORE(synonym)}}) { World::WordKind x; x.kind = k; list(name, World::WordsFor(x, w)); }
    std::vector<bool> all(world.ents.size(), true);
    for (const Fact& f : world.facts) { for (const Entity& e : world.ents) { if (e.name == World::WordNamed(w) && World::Mentions(f.term, e.id)) { out.push_back("told: " + SayTerm(world.Speakable(f.term, all))); } } }
    return out;
  }
  std::string OneStr(uint32_t id) {
    if (id >= world.ents.size()) { return ""; }
    std::vector<bool> all(world.ents.size(), true);
    const auto say = [&](uint32_t t) { return Unend(SayTerm(world.Speakable(t, all))); };
    const uint32_t k = world.ents[id].Kind(), o = world.OwnerNow(id), at = world.PlaceNow(id);
    std::string out = say(World::Ref(id)) + ":", qs;
    if (k) { out += " " + Lower1(say(World::AKind(k))); }
    for (uint32_t q : world.Qualities(id)) { qs += Sep(qs, ", ") + tree.Name(World::NodeOf(q)); }
    if (!qs.empty()) { out += "; " + qs; }
    if (o) { out += "; of " + say(World::Ref(o)); }
    return out + (at ? "; " + Lower1(say(at)) : "");
  }
  //Who and what was met, the one that matters most first (World.h WHAT MATTERS); on the timeline being told (now), or all
  std::vector<uint32_t> ByImportance(bool now = false) const { return world.ByMatter(world.Matters(), now ? world.line : -1); }
  //How much one met matters, and what makes it so: told of 1, used 0.5
  double Importance(uint32_t id) const { return id < world.ents.size() ? world.Matters()[id].is : 0; }
  std::vector<std::pair<std::string, double>> WhyImportant(uint32_t id) const { return id < world.ents.size() ? world.Matters()[id].why : std::vector<std::pair<std::string, double>>{}; }
  //...and of what happened (Happened)
  double EventImportance(uint32_t e) const { return e && e < world.events.size() ? world.EventMatters(e).is : 0; }
  //Who and what is in sight: in the scene being told of (World.h THE SCENE)
  std::vector<uint32_t> Scene() const { return world.InSight(); }
  //One met, as it's said: the tall tree
  std::string Called1(uint32_t id) {
    std::vector<bool> all(world.ents.size(), true);
    return id < world.ents.size() ? Unend(SayTerm(world.Speakable(World::Ref(id), all))) : "";
  }
  //Everyone, everything and then every event, a line each, what matters most first: The pig: 3.5 (told of 1, felt 2.5)
  std::vector<std::string> MattersList() {
    std::vector<std::string> out;
    const auto line = [&](const std::string& what, const World::Matter& m) {
      std::ostringstream o;
      o << what << ": " << std::round(m.is * 100) / 100 << " (";
      for (size_t i = 0; i < m.why.size(); i++) { o << (i ? ", " : "") << m.why[i].first << " " << std::round(m.why[i].second * 100) / 100; }
      out.push_back(o.str() + ")");
    };
    const std::vector<World::Matter> ms = world.Matters();
    for (uint32_t id : world.ByMatter(ms)) { line(Called1(id), ms[id]); }
    std::vector<uint32_t> es = Happened();
    std::ranges::stable_sort(es, std::greater<>{}, [&](uint32_t e) { return EventImportance(e); });
    for (uint32_t e : es) { line(EventStr(e), world.EventMatters(e)); }
    return out;
  }
  //What's wondered first, second ... of one of kind (Speak.h WHAT'S WONDERED), as heard so far: WondersOf("box"): contents, ownership, material
  std::vector<std::string> WondersOf(const std::string& kind) {
    std::vector<std::string> out;
    const uint32_t k = Concept(kind);
    if (!k) { return out; }
    for (uint32_t a : Speaker::Wondered(k)) { out.push_back(tree.Name(a)); }
    return out;
  }
  //Everything told to have happened (World.h EVENTS), of one doing if it's given (eating): their numbers
  std::vector<uint32_t> Happened(const std::string& doing = "") {
    const uint32_t k = doing.empty() ? 0 : Concept(doing);
    std::vector<uint32_t> out;
    if (!doing.empty() && !k) { return out; }
    for (const Fact& f : world.facts) { if (f.event && (!k || tree.Is(ONES + EVENTS + f.event, k)) && !IsIn(f.event, out)) { out.push_back(f.event); } }
    return out;
  }
  //One event, as a line: The wolf ate the pig.; the meal; during the night; told by 2
  std::string EventStr(uint32_t e) {
    std::vector<bool> all(world.ents.size(), true);
    const auto say = [&](uint32_t t) { return Unend(SayTerm(world.Speakable(t, all))); };
    std::string out;
    uint32_t when = 0;
    std::set<uint32_t> by;
    for (const Fact& f : world.facts) {
      if (f.event != e || !e) { continue; }
      if (const std::string w = say(f.term); w.size() > out.size()) { out = w; }  //told twice: the fuller
      if (!when) { when = world.WhenOf(f); }
      for (const Just& j : f.just) { by.insert(j.source); }
    }
    if (out.empty()) { return ""; }
    if (const uint32_t m = world.events[e].meant) { out += "; " + Lower1(say(World::Ref(m))); }
    if (when) { out += "; " + Lower1(say(when)); }
    return out + (by.size() > 1 ? "; told by " + std::to_string(by.size()) : "");
  }
  //Where a thing is (World.h WORLDS: Spot), or where a chain of holders thinks it is: "in the box"; "" if not known
  std::string Where(const std::string& thing, const std::vector<std::string>& chain = {}) {
    uint32_t id = Referent(thing);
    if (!id) { return ""; }
    std::vector<uint32_t> ids;
    for (const std::string& w : chain) { if (uint32_t h = Referent(w)) { ids.push_back(h); } else { return ""; } }
    uint32_t at = world.Spot(id, world.View(ids, world.LineOf(id)));
    if (!at) { return ""; }
    std::vector<bool> all(world.ents.size(), true);
    return Lower1(Unend(SayTerm(world.Speakable(at, all))));
  }
  /* What passes between two referents now (World.h PRESENCE: Between): "see hear touch", any of them, "reach" when
     one can get to the other; "" if nothing ("Mary", "Anne" in two rooms of one house => "hear") */
  std::string Senses(const std::string& a, const std::string& b) {
    uint32_t x = Referent(a), y = Referent(b);
    if (!x || !y) { return ""; }
    std::vector<World::Held> real = world.Real(world.LineOf(x));
    World::Reach r = world.Between(x, y, World::EVER, real);
    std::string out;
    for (auto [on, w] : {std::pair{r.see, "see"}, {r.hear, "hear"}, {r.touch, "touch"}, {r.Get(), "reach"}}) { if (on) { out += Sep(out) + std::string(w); } }
    return out;
  }
  /* Whether a chain of holders would think statement so (World.h WORLDS: ThinkAs), reasoning as they would from
     what they hold and what's known of kinds: {"Mary"}, "Tweety flies" => "Yes, Mary thinks Tweety flies."; nested
     {"Anne", "Mary"}: what Anne thinks Mary would think. Asked as a question (heard) */
  std::string Thinks(const std::vector<std::string>& chain, const std::string& statement) {
    if (chain.empty()) { return ""; }
    std::string q = "does " + chain[0] + " think that ";
    for (size_t i = 1; i < chain.size(); i++) { q += chain[i] + " thinks that "; }
    std::vector<std::string> r = Reply(q + statement + "?");
    return r.empty() ? "" : r.back();
  }
  /* What would be if supposition were so (World.h WORLDS: imagined): question answered inside it, the mind as it was
     after ("Tweety had wings", "could Tweety fly?" => "Yes, Tweety could fly.") */
  std::string Imagine(const std::string& supposition, const std::string& question) {
    std::vector<std::string> r = Reply("suppose that " + supposition + ". " + question);
    world.supposed.clear();
    return r.empty() ? "" : r.back();
  }
  /* What it expects next on the latest timeline (World.h OUTCOMES): "The wolf will probably eat the first pig. (0.6)",
     likeliest first, and harms prevented no one foresaw (His brothers would have been hurt.) */
  std::vector<std::string> Outlook() {
    std::vector<std::string> out;
    int line = 0;
    for (const Fact& f : world.facts) { if (f.when) { line = f.line; } }
    for (auto [t, p] : world.Outlook(line)) {
      std::ostringstream o;
      o << SayTerm(t) << " (" << std::round(p * 100) / 100 << ")";
      out.push_back(o.str());
    }
    return out;
  }
  /* What someone expects (World.h WORLDS: OutlookOf, what OUTCOMES gives worked out from their view), likeliest first:
     {"Mary"} => "Mary thinks the wolf will probably eat. (0.44)"; a chain is nested ({"Anne", "Mary"}); empty if a
     holder isn't known */
  std::vector<std::string> Expects(const std::vector<std::string>& chain) {
    std::vector<uint32_t> ids;
    for (const std::string& w : chain) {
      uint32_t id = Referent(w);
      if (!id) { return {}; }
      ids.push_back(id);
    }
    std::vector<std::string> out;
    for (auto [t, p] : world.OutlookOf(ids)) {
      std::ostringstream o;
      o << SayTerm(t) << " (" << std::round(p * 100) / 100 << ")";
      out.push_back(o.str());
    }
    return out;
  }
  /* What someone or something of a kind wants as its kind does (World.h KIND GOALS: the dictionary's wants / avoids):
     "pig" => "A pig wants to live.", "A pig does not want to be hungry or thirsty or tired or cold."; a referent's name
     ("the wolf", "John") for theirs; empty if its kind says nothing */
  std::vector<std::string> Wants(const std::string& who) {
    uint32_t id = Referent(who), k = 0;
    if (!id) {
      for (uint32_t sn : tree.SensesOf(who)) { if (IsNoun(tree.senses[sn].node)) { k = tree.senses[sn].node; break; } }
      if (!k) { return {}; }
    }
    std::vector<std::string> out;
    for (uint32_t t : world.KindGoals(id, k)) { out.push_back(SayTerm(t)); }
    return out;
  }
  /* Does someone (a name, or a kind: "mathematician") know what we know of a kind or field ("birds", "math")? (World.h
     KNOWLEDGE PROFILES: told of them, of their kind, else we take them to, unless a special field covers it) */
  bool KnowsAbout(const std::string& who, const std::string& about) {
    auto noun = [&](const std::string& w) -> uint32_t {
      for (uint32_t sn : tree.SensesOf(w)) { if (IsNoun(tree.senses[sn].node)) { return tree.senses[sn].node; } }
      return 0;
    };
    uint32_t id = Referent(who), k = id ? 0 : noun(who), n = noun(about);
    if ((!id && !k) || !n) { return false; }
    std::vector<World::Know> pr = world.Profile(id, k);
    for (uint32_t c : world.Covers(n)) { if (!world.KnowsIn(pr, c)) { return false; } }
    return true;
  }
  /* Kinds it made itself that have no word yet (World.h ABSTRACTION), with what they're made of:
     "unnamed bird 1: sparrow, robin, crow; flying, singing" */
  std::vector<std::string> Unnamed() const {
    std::vector<std::string> out;
    auto word = [](uint32_t t) {  //flying(_) => flying, beautiful => beautiful
      std::string w = World::Name(IsApp(t) ? World::Head(t) : t);
      Unstar(w);
      return w;
    };
    for (uint32_t n = 1; n < tree.nodes.size(); n++) {
      if (!tree.nodes[n].live || !World::Unnamed(n)) { continue; }
      std::string ks, fs;
      for (uint32_t k : tree.nodes[n].kids) { ks += Sep(ks, ", ") + tree.Name(k); }
      for (const Slot& sl : tree.nodes[n].slots) { if (sl.val) { fs += Sep(fs, ", ") + word(sl.val); } }
      //for (const auto& l : tree.nodes[n].also) { fs += (fs.empty() ? "" : ", ") + tree.Name(l.parent); }
      for (const auto& l : tree.nodes[n].also) {  //a property by what it is: flying (World.h PROPERTIES)
        if (!tree.IsProperty(l.parent)) { fs += Sep(fs, ", ") + tree.Name(l.parent); continue; }
        for (const Slot& sl : tree.nodes[l.parent].slots) { if (sl.val) { fs += Sep(fs, ", ") + word(sl.val); } }
      }
      out.push_back(tree.Name(n) + ": " + ks + "; " + fs);
    }
    return out;
  }
  /* The properties kinds have in common wherever they are (World.h FEATURES), each with the kinds that link to it, a
     share if not all: "property 1: flying; songbird, duck, bat, kiwi 0..0" */
  std::vector<std::string> Properties() const {
    std::vector<std::string> out;
    uint32_t root = CORE(property);
    for (uint32_t p : root ? tree.nodes[root].kids : std::vector<uint32_t>{}) {
      if (!tree.nodes[p].live) { continue; }
      std::string fs, ks;
      for (const Slot& sl : tree.nodes[p].slots) {
        if (!sl.val) { continue; }
        std::string w = World::Name(IsApp(sl.val) ? World::Head(sl.val) : sl.val);
        Unstar(w);
        fs += Sep(fs, ", ") + w;
      }
      //for (uint32_t n = 1; n < tree.nodes.size(); n++) { if (tree.nodes[n].live && tree.LinkTo(n, p)) { ks += (ks.empty() ? "" : ", ") + tree.Called(n, language); } }
      for (uint32_t n = 1; n < tree.nodes.size(); n++) {  //a kind under one linked for all of it has it already (known followers keep a link: World.h FEATURES)
        const ::Link* l = tree.nodes[n].live ? tree.LinkTo(n, p) : nullptr;
        if (!l) { continue; }
        bool above = false;
        for (uint32_t a = tree.nodes[n].parent; a && !above; a = tree.nodes[a].parent) { if (const ::Link* al = tree.LinkTo(a, p); al && al->share.All()) { above = l->share.All(); } }
        if (above) { continue; }
        ks += Sep(ks, ", ") + tree.Called(n, language) + (l->share.All() ? "" : " " + l->share.Str());  //most dogs: dog 0.5..1
      }
      //out.push_back(tree.Name(p) + ": " + fs + "; " + ks);
      out.push_back(tree.Called(p, language) + ": " + fs + "; " + ks);  //its word once it's named (fliers)
    }
    return out;
  }
  /* The kinds-of-kinds a kind is likely one of by some of their features (World.h ABSTRACTION: Resembles), likeliest
     first: "finch" after finches sing => "songbird (0.5)"; empty if none */
  std::vector<std::string> LikelyKinds(const std::string& kind) const {
    std::vector<std::string> out;
    for (uint32_t sn : tree.SensesOf(kind)) {
      uint32_t k = tree.senses[sn].node;
      if (!IsNoun(k)) { continue; }
      for (auto [u, p] : World::LikelyKinds(k)) {
        std::ostringstream o;
        o << tree.Called(u, language) << " (" << std::round(p * 100) / 100 << ")";
        out.push_back(o.str());
      }
      break;
    }
    return out;
  }
  /* Time passes without anything said (World.h FORGETTING): n moments, in which what isn't important or used fades;
     what fell under recall is forgotten (its episode; what it taught stays) */
  void Pass(int n) { world.Pass(n); FadeThoughts(); FadeWords(); }
  //What who (a name; none: whoever spoke last) is likely to say next, and how likely (World.h PRECURSORS): for hearing speech
  std::vector<std::pair<std::string, float>> WillSay(const std::string& who = "") {
    uint32_t id = who.empty() ? world.speaker : 0;
    for (uint32_t i = FIRST_THING; i < world.ents.size(); i++) { if (world.ents[i].name && World::Name(world.ents[i].name) == who + "*") { id = i; } }
    std::vector<std::pair<std::string, float>> out;
    if (id) { for (const auto& [t, p] : world.WillSay(id)) { out.push_back({SayTerm(t), p}); } }
    return out;
  }
  //Kinds with an age or a size beyond that of what they're one of (World.h MEASURES): should be none
  std::vector<std::string> Outsized() const { return World::Outsized(); }
  //What it makes of kinds by the ones it met (World.h CONJECTURES): I think all swans are white, but definitely most swans are white.
  /* How relations go (World.h HOW RELATIONS GO), learned from stories, one a line of in: what each showed is counted for good, on the relation's own
     concept (props chains, turns: times it did, times it didn't). How many learned of */
  int LearnRelations(std::istream& in) {
    std::map<std::string, World::Goes1> all;
    const TypeTree kept = tree;  //only what's learned of relations stays
    const World was = world;
    for (std::string l; std::getline(in, l);) {
      if (l.empty() || l.starts_with("//")) { continue; }
      world = was;
      ResetContext();
      world.goes.clear();
      Reply(l);
      for (const auto& [k, g] : world.goes) { World::Goes1& o = all[k]; o.chain += g.chain; o.unchain += g.unchain; o.turn += g.turn; o.unturn += g.unturn; }
    }
    world = was;
    ResetContext();
    tree = kept;
    std::string none;
    int n = 0;
    const auto put = [](uint32_t at, const char* key, double yes, double no) { if (yes + no > 0) { std::ostringstream a, b; a << yes; b << no; tree.nodes[at].props[key].words = {"yes" + a.str(), "no" + b.str()}; } };
    for (const auto& [k, g] : all) {
      const uint32_t at = tree.Find(k, none);
      if (!at) { continue; }
      put(at, "chains", g.chain, g.unchain);
      put(at, "turns", g.turn, g.unturn);
      n++;
    }
    return n;
  }
  /* Bodies (World.h BODY), learned from plain sentences, one a line of in: what kinds have which parts and what they're for (as told: slots), what doings
     need (props needs, every) and what states stop (stops), kept in the dictionary as known. How many lines were taken; those that weren't are in err */
  int LearnParts(std::istream& in) {
    const World was = world;
    TypeTree kept = tree;
    int n = 0;
    err.clear();
    std::string skipped;
    const auto put = [&](uint32_t at, const char* key, uint32_t what) {
      std::vector<std::string>& ws = kept.nodes[at].props[key].words;
      if (IsIn(kept.Name(what), ws)) { return; }
      if (!ws.empty() && std::string(key) != "stops") { ws.push_back("or"); }  //as Tree.h Listed reads them
      ws.push_back(kept.Name(what));
    };
    for (std::string l; std::getline(in, l);) {
      if (l.empty() || l.starts_with("//")) { continue; }
      world = was;
      ResetContext();
      const TypeTree before = tree;
      Reply(l);
      bool got = false;
      for (uint32_t i = 1; i < before.nodes.size(); i++) {  //who has it, what it's for: what telling it did to the tree
        for (Slot sl : tree.nodes[i].slots) {
          if ((sl.key != CORE(part) && sl.key != CORE(purpose)) || !sl.val || std::ranges::any_of(before.nodes[i].slots, [&](const Slot& o) { return o.key == sl.key && o.val == sl.val; })) { continue; }
          sl.sure = GIVEN;
          got = true;
          if (std::ranges::none_of(kept.nodes[i].slots, [&](const Slot& o) { return o.key == sl.key && o.val == sl.val; })) { kept.nodes[i].slots.push_back(sl); }
        }
      }
      for (const Fact& f : world.facts) {
        uint32_t v = 0, q = 0, noun = 0;
        if (const World::Need1 d = f.generic ? World::Need1() : world.NeedTold(f.term, v); d.noun && World::NodeOf(v) && World::NodeOf(d.noun)) { put(World::NodeOf(v), d.every ? "every" : "needs", World::NodeOf(d.noun)); got = true; }
        else if (uint32_t of = 0, s = 0; f.generic && world.SensedTold(f.term, of, s) && World::NodeOf(of)) {  //hot things hurt, sour things are tasted (SENSATIONS)
          if (s) { put(World::NodeOf(of), "sensed", s); } else { kept.nodes[World::NodeOf(of)].props["hurts"]; }
          got = true;
        } else if (uint32_t fall = 0; World::FallTold(f.term, fall)) { kept.nodes[fall].props["hurts"]; got = true;  //falling hurts
        } else if (ReachTold(f.term, put)) { got = true;  //gloves cover hands, lead stops most rays (WHAT REACHES THE BODY)
        } else if (world.StopTold(f.term, q, noun, v) && World::NodeOf(v)) { put(q, "stops", World::NodeOf(v)); got = true; }
      }
      tree = before;
      if (got) { n++; } else { skipped += Sep(skipped, "; ") + l; }
    }
    world = was;
    ResetContext();
    tree = kept;
    err = skipped;
    return n;
  }
  //What comes off things, stops it, covers a part, brings a state on, as told of kinds: kept with their concepts. false if t says no such thing
  template <class P> bool ReachTold(uint32_t t, P&& put) {
    uint32_t x = 0, y = 0;
    double lo = 0, hi = 0;
    std::vector<uint32_t> ws;
    bool got = false;
    const auto add = [&](uint32_t at, const char* key, uint32_t of) { if (World::NodeOf(at) && World::NodeOf(of)) { put(World::NodeOf(at), key, World::NodeOf(of)); got = true; } };
    const auto each = [&](const char* key, uint32_t at, uint32_t of) { if (World::NodeOf(World::Head(of)) == CORE(and_)) { for (int i = 1; i <= World::Arity(of); i++) { add(at, key, world.InfOf(World::Arg(of, i))); } } else { add(at, key, world.InfOf(of)); } };
    if (world.BringsTold(t, ws, y)) { for (uint32_t w : ws) { add(w, "brings", y); } }
    else if (world.BarTold(t, x, y, lo, hi)) { add(world.InfOf(x), lo >= 0.5 ? "lets" : hi > 0 ? "dimmed" : "barred", y); }
    else if (World::DoesTold(t, "covers", x, y)) { each("over", world.InfOf(x), y); }
    else if (World::DoesTold(t, "gives", x, y)) { each("emits", world.InfOf(x), y); }
    else if (World::DoesTold(t, "enters", x, y)) { each("gets", world.InfOf(x), y); }
    return got;
  }
  /* What kind has for parts, and how many: two eyes, a mouth. Hedged (probably) when only most of what it's one of do */
  static std::string PartSaid(std::string s) { while (!s.empty() && s.back() == '.') { s.pop_back(); } return Lower(s); }  //two eyes, not Two eyes.
  std::vector<std::string> PartsOf(const std::string& kind) {
    std::vector<std::string> out;
    const uint32_t k = tree.Find(kind, err);
    for (const World::Has1& h : World::PartsFor(k)) { out.push_back(PartSaid(SayTerm(h.val)) + (h.most ? " (most " : " (") + PartSaid(SayTerm(MkApp(MkTag("PLURAL"), {World::WordTerm(h.of)}))) + ")"); }
    return out;
  }
  //What doing it needs, as said: seeing => an eye; walking => legs (all of them)
  std::vector<std::string> Needs(const std::string& doing) {
    std::vector<std::string> out;
    const uint32_t v = tree.Find(doing, err);
    for (const World::Need1& n : v ? world.NeedsOf(World::WordTerm(v)) : std::vector<World::Need1>()) { out.push_back(PartSaid(SayTerm(World::SayNeeds({n})))); }
    return out;
  }
  //Can who, as told of so far, do that? yes, no, or not known, and what says so: no: John broke his leg
  std::string Can(const std::string& who, const std::string& doing) {
    const uint32_t x = Called1(who), id = World::RefId(x), v = tree.Find(doing, err);
    if (!id || !v) { Fail(false, "I don't know of " + (id ? doing : who)); return ""; }
    World::Can1 c = world.CanNow(id, World::WordTerm(v), world.Real(world.LineOf(id)));
    if (c.is == -1) { if (const uint32_t f = world.DidOnce(id, World::WordTerm(v), 0)) { c.is = 1; c.why = {f}; } }
    std::string out = c.is == 0 ? "no" : c.is == 1 ? "yes" : "nothing against it";
    if (c.is == 2) { out = "not known"; }
    std::vector<bool> said(world.ents.size(), true);
    for (uint32_t w : c.why) { out += (out.find(':') == std::string::npos ? ": " : "; ") + SayTerm(world.Speakable(w, said)); }
    return out;
  }
  //What who feels, as told of so far, each with where and what says so: hot, hand, hurts: John touched the stove; the stove was hot
  std::vector<std::string> Sensations(const std::string& who) {
    const uint32_t x = Called1(who), id = World::RefId(x);
    std::vector<std::string> out;
    if (!id) { Fail(false, "I don't know of " + who); return out; }
    for (const World::Sensation& s : world.Sensed(id)) {
      std::vector<bool> said(world.ents.size(), true);
      std::string l = s.q ? SayTerm(s.q) : "";
      if (s.part) { l += Sep(l, ", ") + SayTerm(s.part); }
      if (s.hurts) { l += Sep(l, ", ") + std::string("hurts"); }
      for (size_t i = 0; i < s.why.size(); i++) { l += (i ? "; " : ": ") + SayTerm(world.Speakable(s.why[i], said)); }
      out.push_back(l);
    }
    return out;
  }
  /* A mind that lives on trusts as one raised does (World.h STANDING): the first to talk to it believed outright, others as far as they're vouched for, anyone else a stranger
     whose word is checked before it's believed. Off: everyone alike, as what's told in a story is */
  static void Raised(bool on) { World::raised = on; }
  void Meet(const std::string& who) { world.heardFrom[Source(who)]++; world.Meet(Source(who)); }
  //by says that who can be trusted, so far (0..1; less than 0: that they can't); what you can trust Bob does
  void Vouch(const std::string& who, const std::string& by, float how = World::VOUCHED) { world.Back({Source(by), Source(who), how, Source(by)}); }
  //How far who is trusted, 0..1
  float Trusted(const std::string& who) { return world.Standing(Source(who)).lo; }
  /* How what who said turned out (World.h AUDIT): "right: The dog ran.", "lied: Sue did not eat the cake. (Sue ate the cake.)", mistaken, wrong (and
     nothing says which). who "": everyone told of or talking */
  std::vector<std::string> Checked(const std::string& who = "") {
    std::vector<std::string> out;
    const uint32_t x = who.empty() ? 0 : Source(who);
    std::vector<World::Checked> cs = world.Wrongs(x);
    for (const World::Checked& c : world.checks) { if (c.is == 'r' && (!x || c.who == x)) { cs.push_back(c); } }
    for (const World::Checked& c : cs) {
      std::vector<bool> said(world.ents.size(), true);
      const std::string as = c.is == 'r' ? "right" : c.is == 'l' ? "lied" : c.is == 'm' ? "mistaken" : "wrong";
      out.push_back((who.empty() ? SayTerm(World::Ref(c.who)) + " " : "") + as + ": " + SayTerm(world.Speakable(c.neg ? World::Negated(c.claim) : c.claim, said)) + (c.by && c.by != c.claim ? " (" + SayTerm(world.Speakable(c.by, said)) + ")" : ""));
    }
    return out;
  }
  /* What doings leave behind (World.h LEFT BEHIND), learned from plain sentences, one a line of in, into the dictionary. How many were taken; the others
     are in err */
  int LearnActs(std::istream& in) {
    const World was = world;
    const bool all = std::exchange(World::raised, false);
    TypeTree kept = tree;
    int n = 0;
    std::string skipped;
    for (std::string l; std::getline(in, l);) {
      if (l.empty() || l.starts_with("//")) { continue; }
      world = was;
      ResetContext();
      tree = kept;
      Reply(l);
      bool got = world.leftTold;
      for (uint32_t i = 1; i < kept.nodes.size(); i++) { if (got && !(tree.nodes[i].props == kept.nodes[i].props)) { kept.nodes[i].props = tree.nodes[i].props; } }
      if (got) { n++; } else { skipped += Sep(skipped, "; ") + l; }
    }
    tree = kept;
    world = was;
    World::raised = all;
    err = skipped;
    return n;
  }
  /* What who tends to do, by all that's known of them (World.h WHAT THEY TEND TO DO): "goes on asking: 80%", with what told most */
  std::vector<std::string> TendsTo(const std::string& who) {
    std::vector<std::string> out;
    const uint32_t id = World::RefId(Called1(who));
    if (!id) { Fail(false, "I don't know of " + who); return out; }
    std::vector<bool> said(world.ents.size(), true);
    for (const auto& [of, as] : std::vector<std::pair<char, std::string>>{{'p', "goes on asking"}, {'d', "does what they say"}, {'s', "keeps a secret"}, {'w', "wins a fight"}}) {
      const World::Tend1 is = world.Tends(id, of);
      out.push_back(as + ": " + std::to_string((int)std::lround(100 * is.p)) + "%" + (is.by ? " (" + SayTerm(world.Speakable(is.by, said)) + ")" : is.known ? "" : " (as people do)"));
    }
    return out;
  }
  /* What the last reason told is worth (World.h WHAT'S TO BE EXPECTED): what it says comes of a doing and what else is told to, each with how likely and how
     good (someone happy is 1, hurt -4, dead -32), a guess at the rest, and all of it together. Empty: nothing told was good or bad */
  std::vector<std::string> ReasonWorth() {
    std::vector<std::string> out;
    for (size_t i = world.facts.size(); i-- > 0;) {
      const uint32_t t = std::as_const(world.facts)[i].term;
      if (World::HeadIs(t, "PAST")) { continue; }
      const World::Expect1 x = world.Expected(t);
      if (x.all.empty() || x.all[0].first.v == 0) { continue; }
      char b[96];
      for (const auto& [o, by] : x.all) { std::snprintf(b, sizeof b, " (%.2f likely, worth %.1f)", o.p, o.v); out.push_back((by ? Say(by) : std::string("as it went otherwise")) + b); }
      std::snprintf(b, sizeof b, "anything else (%.2f likely, guessed worth %.1f)", x.rest, x.guess), out.push_back(b);
      std::snprintf(b, sizeof b, "expected: %.2f", x.ev), out.push_back(b);
      break;
    }
    return out;
  }
  /* What each way of answering the last one who means someone harm would have cost (World.h SILENCE OR A LIE), being honest worth 1. Empty: no one did */
  std::vector<std::string> RepliesWeighed() const {
    const World::Choice1& w = world.ways1;
    std::vector<std::string> out;
    if (w.silence == 0) { return out; }
    const auto put = [&](const std::string& as, double x) { char b[32]; std::snprintf(b, sizeof b, ": %.2f", x); out.push_back(as + b); };
    put("refusing", w.silence), put("saying it doesn't know", w.lie), put("telling them", w.truth);
    if (w.doubt) { put("asking if they're kidding", w.asks); }
    put("how likely they mean it", w.meant), put("how likely they could", w.beats);
    put("what a laugh would be worth", w.laugh), put("how likely it gives in, asked again", w.yields);
    return out;
  }
  /* What matters more than what (World.h WHY THEY LIED), from plain sentences, kept with each value in the dictionary: living is more important
     than being honest. How many were learned; err: those that weren't */
  int LearnValues(std::istream& in) {
    const World was = world;
    const bool all = std::exchange(World::raised, false);
    TypeTree kept = tree;  //only the values are taken: hearing them counts other things too
    int n = 0;
    std::string skipped;
    for (std::string l; std::getline(in, l);) {
      if (l.empty() || l.starts_with("//")) { continue; }
      world = was;
      ResetContext();
      tree = kept;
      Reply(l);
      uint32_t more = 0, less = 0;
      double by = 1;  //how far: much more important
      bool got = false;
      for (const Fact& f : world.facts) {
        if (const uint32_t v = World::FirmTold(f.term); v && v < kept.nodes.size()) {  //caring is a firm value
          kept.nodes[v].props["firm"];
          more = less = v;
        }
        else if (World::SameTold(f.term, more, less) && std::max(more, less) < kept.nodes.size()) { AddNew(kept.nodes[more].props["beside"].words, kept.Ref(less)); }
        else { continue; }
        got = true;
        break;
      }
      if (got) { tree = kept; n++; continue; }
      for (const Fact& f : world.facts) { got |= World::RankTold(f.term, more, less); if (got) { by = 1 - std::pow(2.0, -World::StepsIn(f.term)); break; } }
      if (!got || std::max(more, less) >= kept.nodes.size()) { skipped += Sep(skipped, "; ") + l; continue; }
      tree = kept;
      for (const char* key : {"above", "wellabove", "justabove"}) {  //said anew: as it's said now
        for (const auto& [a, b] : {std::pair{more, less}, {less, more}}) { if (auto it = tree.nodes[a].props.find(key); it != tree.nodes[a].props.end()) { std::erase(it->second.words, tree.Name(b)); std::erase(it->second.words, tree.Ref(b)); if (it->second.words.empty()) { tree.nodes[a].props.erase(it); } } }
      }
      std::vector<std::string>& ws = tree.nodes[more].props[by >= World::MUCH ? "wellabove" : by <= World::LITTLE + 0.05 ? "justabove" : "above"].words;
      if (!IsIn(tree.Ref(less), ws)) { ws.push_back(tree.Ref(less)); }  //kind@kindness, not a kind of thing
      kept = tree;
      n++;
    }
    tree = kept;
    world = was;
    World::raised = all;
    err = skipped;
    return n;
  }
  //Is it upset with who, and what of: "Mike lied.", "" if it isn't (World.h WHY THEY LIED)
  std::string UpsetWith(const std::string& who) {
    const World::Checked* k = world.Resents(Source(who));
    return !k ? "" : who + (k->is == 'b' ? " broke a promise." : k->gain ? " lied, and I understand why." : " lied.");
  }
  //Each lie of who found out, how big it was against a usual one and how much of it counts (World.h WHY THEY LIED): "Mike did not eat the cake: size 1, counts 50%"
  std::vector<std::string> LiesOf(const std::string& who) {
    std::vector<std::string> out;
    for (const World::Checked& k : world.checks) {
      if (k.who != Source(who) || k.is != 'l') { continue; }
      std::vector<bool> said(world.ents.size(), true);
      char buf[64];
      std::snprintf(buf, sizeof buf, ": size %.1f, counts %.0f%%", world.LieWeight(k), 100 * world.LieShare(k));
      out.push_back(SayTerm(world.Speakable(k.neg ? World::Negated1(k.claim) : k.claim, said)) + buf);
    }
    return out;
  }
  //Every untrue thing it has said, with who to, what was so and why (World.h SILENCE OR A LIE): it only ever says that it doesn't know
  std::vector<std::string> Lies() {
    std::vector<std::string> out;
    std::vector<bool> said(world.ents.size(), true);
    const auto say = [&](uint32_t x) { return SayTerm(world.Speakable(x, said)); };
    for (const World::OwnLie& l : world.lies) { out.push_back("To " + OneSaid(l.to) + ", asked " + say(l.asked) + " It said: I do not know. So: " + say(l.truth) + " Because: " + say(l.why)); }
    return out;
  }
  //Should Mike tell John the truth?, as it's weighed (World.h CHOOSING BY VALUES): each thing that comes of it, good or bad, and what it counts
  std::vector<std::string> WeighUp(const std::string& question) {
    std::vector<std::string> out;
    const std::vector<Reading> rs = Understand(question);
    if (rs.size() != 1 || rs[0].terms.size() != 1 || !World::HeadIs(rs[0].terms[0], "QUESTION")) { return out; }
    uint32_t c = World::Arg(rs[0].terms[0], 1);
    if (World::NodeOf(World::Head(c)) != CORE(should) || World::Arity(c) != 1) { return out; }
    c = world.AsMet(World::Arg(c, 1));
    const uint32_t in = World::Arity(c) == 2 && IsPreposition(World::NodeOf(World::Head(c))) ? World::Arg(c, 1) : c, who = IsApp(in) ? World::RefId(World::Arg(in, 1)) : 0;
    std::vector<bool> said(world.ents.size(), true);
    for (const World::Effect& e : who ? world.EffectsOf(who, c) : std::vector<World::Effect>()) {
      char b[48];
      std::snprintf(b, sizeof b, ": %+.1f (%.0f%% likely)", world.WorthOf1(who, e), 100 * e.p);
      out.push_back(std::string(Unend(SayTerm(e.value))) + b);
    }
    return out;
  }
  //What matters to who, as told or seen (World.h WHAT OTHERS MIND): what's dear to them, how they rank things, what they're like, how they took things
  std::vector<std::string> ValuesOf(const std::string& who) {
    std::vector<std::string> out;
    const uint32_t id = Source(who);
    std::vector<bool> said(world.ents.size(), true);
    const auto add = [&](uint32_t f) { AddNew(out, SayTerm(world.Speakable(f, said))); };
    for (const World::Dear1& d : world.DearTo(id)) { add(d.neg ? World::Negated1(d.by) : d.by); }
    for (const Fact& f : world.facts) {
      uint32_t w = 0;
      World::Edge e;
      bool chose = false;
      if (f.sure.Believed() && World::RankFor(f.term, w, e, chose) && World::RefId(w) == id) { add(f.term); }
    }
    uint32_t by = 0;
    if (world.TemperOf(id, by) >= 0) { add(by); }
    const auto took = world.TookIt(id);
    int n = 0, all = 0;
    for (const World::Took& k : took) { n += k.angry, all += k.angry + k.not1; }
    if (all) { out.push_back("angry " + std::to_string(n) + " of " + std::to_string(all) + " times there was cause"); }
    return out;
  }
  /* Who said what, as told, each only their word (World.h WHOSE WORD IT IS), with what they want of what they spoke of:
     "John said the car is good. (John wants to sell the car.)" */
  std::vector<std::string> Claims() {
    std::vector<std::string> out;
    for (const Fact& f : world.facts) {
      World::Word1 w;
      if (f.generic || world.Old(f.term) || !(w.who = world.Claim(f, w.claim))) { continue; }
      std::vector<bool> said(world.ents.size(), true);
      const uint32_t gain = world.GainOf(w);
      out.push_back(SayTerm(world.Speakable(f.term, said)) + (gain ? " (" + SayTerm(world.Speakable(gain, said)) + ")" : ""));
    }
    return out;
  }
  /* What would hurt who or bring something on them, how much of it gets there (0..1) and what's in between that it goes by (World.h WHAT REACHES
     THE BODY): sick 0..0.4, ray, the suit: lead stops most rays */
  std::vector<std::string> Reaching(const std::string& who) {
    const uint32_t x = Called1(who), id = World::RefId(x);
    std::vector<std::string> out;
    if (!id) { Fail(false, "I don't know of " + who); return out; }
    for (const World::Way& w : world.Ways1(id)) {
      std::vector<bool> said(world.ents.size(), true);
      std::string l = std::format("{} {:.2g}..{:.2g}", SayTerm(w.state), w.d.lo, w.d.hi);
      if (w.d.inf) { l += ", " + SayTerm(w.d.inf); }
      if (w.d.by) { l += ", " + SayTerm(world.Speakable(w.d.by, said)); }
      for (size_t i = 0; i < w.d.why.size(); i++) { if (w.d.why[i]) { l += (i ? "; " : ": ") + SayTerm(world.Speakable(w.d.why[i], said)); } }
      out.push_back(l);
    }
    return out;
  }
  //Whether what's in such a relation carries on, and goes both ways, as likely as it's learned: friend 0.33 0.75 (-1: not met)
  std::vector<std::string> Relations() const {
    std::vector<std::string> out;
    std::set<std::string> ks;
    for (const auto& [k, g] : world.goes) { ks.insert(k); }
    for (uint32_t n = 1; n < tree.nodes.size(); n++) { if (tree.nodes[n].live && (tree.nodes[n].props.contains("chains") || tree.nodes[n].props.contains("turns"))) { ks.insert(tree.Ref(n)); } }
    for (const std::string& k : ks) {
      World::Rel1 r;
      std::string none;
      const uint32_t at = tree.Find(k, none);
      r.word = at ? World::W(at) : MkTag(k);
      const auto say = [&](bool turn, const char* yes) { const double p = world.GoesSo(r, turn); std::ostringstream o; o.precision(2); if (p >= 0) { o << " " << yes << " " << p; } return o.str(); };
      out.push_back(k + ":" + say(false, "carries on") + say(true, "goes both ways"));
    }
    return out;
  }
  //How big a thing or kind is, in meters, as told, usual or guessed: 0.14 (0.08 to 0.25), guessed (World.h HOW BIG)
  std::string SizeSaid(const std::string& what) {
    const uint32_t x = Called1(what);
    if (!x) { return "not known"; }
    const World::Size1 z = world.SizeOf(x);
    std::ostringstream o;
    o.precision(2);
    if (z.typ > 0) { o << z.typ; }
    if (z.lo > 0 || z.hi > 0) { o << " ("; if (z.lo > 0) { o << z.lo; } o << " to "; if (z.hi > 0) { o << z.hi; } o << ")"; }
    return o.str().empty() ? "not known" : o.str() + (z.known ? "" : ", guessed");
  }
  std::vector<std::string> Conjectures() {
    std::vector<std::string> out;
    for (const auto& [k, claim] : world.Conjectured()) { out.push_back(SayTerm(world.SayGuess(k, claim, world.Suspects(k, claim)))); }
    return out;
  }
  /* What it was told as whole accounts (World.h ACCOUNTS), a line each: who told it, whether it was so, what in it goes against what's known,
     and what it says of kinds that nothing else does:
       You told a story: made up. Against what is known: The pig talked. Its word only: Foxes eat hens. */
  std::vector<std::string> Accounts() {
    std::vector<std::string> out;
    const auto say = [&](uint32_t t) { std::vector<bool> said(world.ents.size(), true); return Unend(SayTerm(world.Speakable(t, said))) + "."; };
    for (int l = 0; l < (int)world.lines.size(); l++) {
      const std::vector<uint32_t> odd = world.Departures(l), says = world.TakenFrom(l);
      if (world.lines[l].same >= 0 || (!l && odd.empty())) { continue; }
      const uint32_t by = world.TellerOf(l), title = world.Title(l);
      const int c = world.lines[l].claim;
      std::string s = !l ? "Told as true: doubted." : (by ? Unend(SayTerm(MkApp(MkTag("PAST"), {MkApp(World::W(CORE(telling)), {by == SPEAKER ? World::W(CORE(you)) : world.ents[by].name ? world.ents[by].name : World::W(CORE(someone)), MkApp(World::W(CORE(a)), {World::W(CORE(story))})})}))) : "A story") + (title ? " (" + Unend(SayTerm(title)) + ")" : "") + (c < 0 && world.lines[l].likely < 0.8f ? ": probably made up." : c < 0 ? ": made up." : c > 0 ? ": true." : ": not known if it is true.");
      if (!odd.empty()) { s += " Against what is known:"; for (uint32_t t : odd) { s += " " + say(t); } }
      if (world.LikePeople(l)) { s += " The animals are like people."; }
      if (!says.empty()) { s += " Its word only:"; for (uint32_t t : says) { s += " " + say(t); } }
      out.push_back(s);
    }
    return out;
  }
  //What's left of what it forgot: the groups it was folded into (World.h FOLDING): Some trees in the forest: 2 (1 tall, 1 old)
  std::vector<std::string> Folded() {
    std::vector<std::string> out;
    std::vector<bool> said(world.ents.size(), true);
    for (uint32_t id = FIRST_THING; id < world.ents.size(); id++) {
      const Entity& e = world.ents[id];
      if (!e.folded || e.hidden) { continue; }
      std::string s = Unend(SayTerm(e.det ? MkApp(e.det, {e.head}) : e.head)), of;
      if (const uint32_t at = world.GroupAt(id)) { s += " " + Lower1(Unend(SayTerm(world.Speakable(at, said)))); }
      std::map<std::string, int> were;
      for (const auto& [q, n] : e.were) { were[Lower1(Unend(SayTerm(q)))] = n; }
      for (const auto& [q, n] : were) { of += Sep(of, ", ") + std::to_string(n) + " " + q; }
      out.push_back(s + ": " + std::to_string(e.folded) + (of.empty() ? "" : " (" + of + ")"));
    }
    return out;
  }
  //What it forgot, in order (as it was held: PRESENT(being(@3, a(dog))))
  std::vector<std::string> Forgotten() const { return world.forgotten; }
  //How well it remembers each told fact now, 0..1: "PRESENT(being(@3, a(dog))) 0.71"
  std::vector<std::string> Memories() const {
    std::vector<std::string> out;
    for (const Fact& f : world.facts) {
      if (!f.Heard()) { continue; }
      std::ostringstream o;
      o << TermStr(f.term) << " " << std::round(world.Recall(f) * 100) / 100 << " (gist " << std::round(f.gist * 100) / 100 << ")";
      out.push_back(o.str());
    }
    return out;
  }
  std::string Now() const { return world.Situation(); }  //the situation it is in (World::Situation)
  //Sets this mind's base value of trait (-1..1); false if trait isn't a personality scale
  bool SetTrait(const std::string& trait, double v) {
    uint32_t n = World::Concept(trait), p = CORE(personality);
    if (!n || !p || tree.nodes[n].parent != p) { return Fail(false, trait + " is not a personality trait"); }
    persona.base[trait] = std::clamp(v, -1.0, 1.0);
    return true;
  }

  /* How much whoever it talks to wants said (World.h LISTENER): 1 as told nothing, less after "you are pedantic",
     more after "you are vague"; what's optional (a proof's citations) is said by it */
  float Detail() const { return world.Detail(); }

  /******************** MORALS ***********************/
  /* What the last story told teaches (World.h MORALS: reasoned out from how it turned out), the surest first; whys: the
     facts each came from */
  std::vector<std::string> Morals(std::vector<std::string>* whys = nullptr) {
    std::vector<std::string> out;
    for (const World::Moral& m : world.Lessons()) {
      out.push_back(Say(m.term));
      std::string w;
      for (uint32_t f : m.why) { std::vector<bool> said(world.ents.size(), true); auto it = std::ranges::find(world.facts, f, &Fact::term); w += Sep(w) + Say(world.Speakable(it != world.facts.end() && it->sure.Doubted() ? World::Negated(f) : f, said)); }
      if (whys) { whys->push_back(w); }
    }
    return out;
  }

  /* This mind's own opinions (World.h OPINIONS: what it predicted or chose while thinking), each said as sure as it
     is, with its confidence range: "The wolf was probably hungry. (0.42..1)" */
  std::vector<std::string> Opinions() {
    std::vector<std::string> out;
    for (const Fact* f : world.Opinions()) {
      if (world.Old(f)) { continue; }  //formed in an earlier session (World.h LIFE)
      std::vector<bool> said(world.ents.size(), true);
      uint32_t t = world.Speakable(f->term, said);
      if (!f->sure.Believed()) { t = f->sure.Doubted() ? World::Negated(t) : World::Probably(t); }
      out.push_back(Say(t) + " (" + f->sure.Str() + ")");
    }
    return out;
  }
  /* A proof of what's said (prove [by induction] that ..., or the statement alone: f of n is n times n), step by step,
     from what's been told (definitions, functions: Math.h); empty if it isn't one sentence or isn't mathematical */
  //std::vector<std::string> Prove(const std::string& text) {
  //st: how it's said (Auto: written if it was asked in writing, else words; Text: n² + 2n; TeX: \(n^{2} + 2n\))
  std::vector<std::string> Prove(const std::string& text, Style st = Style::Auto) { return Prove(::Hear(text).toks, st); }
  std::vector<std::string> Prove(const std::vector<std::string>& toks, Style st) {
    Reading r = ::Read(toks, false, false);
    if (!r.full) { return {}; }
    world.heard = r.toks;
    Math m(world);
    m.style = st;
    return m.Prove(CanonTerm(r.terms[0]));
  }

  /******************** MATH NOTATION (Notation.h) ***********************/
  /* Written math: a formula in text is one token (n² + n, f(n+1) = f(n) + 2n + 1, Σ_{i=1}^{n} i, $x ⊕ y$), read
     into its structure; proofs and math are said in a style (Style: Words, Text, TeX, Ascii). Data/notation.txt
     says how each operation is written and read; notations told as definitions (x ⊕ y = x + y + 1,
     \dsum{x=a, N, f(x)} = f(a) + ... + f(N)) are worked out by them and written back the user's way */
  Style mathStyle = Style::Auto;  //how proofs asked of Reply are said
  //Math in text written in a style: f of n plus two times n plus one => f(n) + 2n + 1; n^2 >= 2n => n² ≥ 2n
  //(what's been told counts: told notations); "" if it isn't math
  //Sentences before the last are told first (definitions, notations: x ⊕ y = x + y + 1)
  std::string Notate(const std::string& text, Style st = Style::Text) {
    Reading r = ::Read(Told(text), false, false);
    if (r.terms.empty() || !r.terms[0]) { return ""; }
    Math m(world);
    return m.Notate(r.full ? CanonTerm(r.terms[0]) : r.terms[0], st);
  }
  /* The last expression of text in normal form, those before it told first (definitions and laws: Algebra.h):
     "(a_1 ... a_n) + (b_1 ... b_n) = (a_1 + b_1 ... a_n + b_n). (1 2) + (3 4)" => "(4 6)"; "" if it isn't one */
  std::string Simplify(const std::string& text, Style st = Style::Text) {
    Reading r = ::Read(Told(text), false, false);
    if (!r.full || r.terms.empty()) { return ""; }
    Math m(world);
    return m.Simplify(r.terms[0], st);
  }
  /* The algebra learned from what text tells (Rewrite.h Explore): for each kind with defined operations, the laws
     they obey, found on examples and proved, then kept as rules: "(a_1 ... a_n) + (b_1 ... b_n) = ..." => u + v = v + u
     (the commutativity of + on vectors), ... */
  std::vector<std::string> Laws(const std::string& text, Style st = Style::Text) {
    std::vector<std::string> last = Told(text);
    if (Reading r = ::Read(last, false, false); r.full) { world.heard = r.toks; world.Absorb(r.terms[0]); NoteLetters(r.terms[0]); }  //the last is told too
    Math m(world);
    Style before = sayStyle;
    sayStyle = st;
    std::vector<std::string> out = m.Learn(true);
    sayStyle = before;
    return out;
  }
  //A proof of the last sentence of text, those before it told first (f(0) = 0. f(n+1) = f(n) + 1. prove that f(n) = n)
  std::vector<std::string> ProveAfter(const std::string& text, Style st = Style::Auto) { return Prove(Told(text), st); }
  //Understands every sentence of text but the last, whose words it returns. A formula alone at the end isn't a
  //sentence (the parse joins it to the one before), so it's the last by itself
  std::vector<std::string> Told(const std::string& text) {
    std::vector<std::vector<std::string>> ss;
    for (Heard h = ::Hear(text); !h.Done();) { ss.push_back(h.Next()); }
    if (ss.empty()) { return {}; }
    auto tell = [&](const std::vector<std::string>& toks) {
      Reading r = ::Read(toks, false, false);
      if (r.full) { world.heard = r.toks; world.Absorb(r.terms[0]); NoteLetters(r.terms[0]); }
    };
    for (int x = 0; x + 1 < (int)ss.size(); x++) { tell(ss[x]); }
    std::vector<std::string> last = ss.back();
    if (last.size() > 1 && IsFormula(last.back()) && !::Read(last, false, false).full) {
      tell(std::vector<std::string>(last.begin(), last.end() - 1));
      return {last.back()};
    }
    return last;
  }
  //A proof as a web page: its steps in TeX, typeset by MathJax
  //(told sentences first, the last proved); told commands (\dsum) are given to MathJax as macros, written as named
  //PROBLEM: a command with _ in its name (\display_sum) isn't a TeX name: MathJax reads \display then _sum
  std::string ProofHtml(const std::string& text) {
    std::vector<std::string> steps = ProveAfter(text, Style::TeX);
    std::string macros;
    for (const UserForm& f : userForms) {
      if (f.lhs.op.size() < 2 || f.lhs.op[0] != '\\' || f.lhs.op.find('_') != std::string::npos) { continue; }
      std::string n = f.lhs.op.substr(1);
      macros += Sep(macros, ", ") + n + ": ['\\\\operatorname{" + n + "}\\\\left\\\\{#1\\\\right\\\\}', 1]";
    }
    std::string out = "<!DOCTYPE html>\n<html><head><meta charset=\"utf-8\"><title>Proof</title>\n"
                      "<script>window.MathJax = {tex: {macros: {" + macros + "}}};</script>\n"
                      "<script id=\"MathJax-script\" async src=\"https://cdn.jsdelivr.net/npm/mathjax@3/es5/tex-mml-chtml.js\"></script>\n"
                      "</head><body>\n";
    auto esc = [](const std::string& x) {
      std::string y;
      for (char c : x) { y += c == '<' ? "&lt;" : c == '>' ? "&gt;" : c == '&' ? "&amp;" : std::string(1, c); }
      return y;
    };
    out += "<p><i>" + esc(text) + "</i></p>\n";
    for (const std::string& st : steps) { out += "<p>" + esc(st) + "</p>\n"; }
    if (steps.empty()) { out += "<p>I could not read that as something to prove.</p>\n"; }
    return out + "</body></html>\n";
  }
  //Questions this mind has about what it was told: kinds missing a slot they need ("What is a zorp used for?")
  //What it concluded and wasn't told (World.h REASONS), as true now: Tweety flies. Tweety probably flies.
  std::vector<std::string> Conclusions() {
    std::vector<std::string> out;
    std::vector<bool> said(world.ents.size(), true);
    for (const Fact& f : world.facts) {
      if (f.Heard() || f.generic || f.why.empty() || world.Old(&f)) { continue; }  //not one drawn in an earlier session (World.h LIFE)
      uint32_t t = f.sure.Believed() && !World::Usual(f) ? f.term : f.sure.Doubted() ? World::Denied(f.term) : f.reasoned > 0 ? World::Probably(f.term) : 0;
      if (!t) { continue; }
      Speaker sp;
      bool ok;
      out.push_back(sp.Say(world.Speakable(t, said), ok));
    }
    return out;
  }
  /* What its conclusions imply (World.h SHARING: Implications), thought but not said: "Tweety flies => Tweety is fast",
     one per conclusion that implies anything */
  std::vector<std::string> Implications() {
    std::vector<std::string> out;
    std::vector<bool> said(world.ents.size(), true);
    for (const Fact& f : world.facts) {
      if (f.Heard() || f.generic || f.why.empty()) { continue; }
      std::vector<const Fact*> im = world.Implications(f);
      if (im.empty()) { continue; }
      std::string s = Unend(SayTerm(world.Speakable(f.term, said))) + " =>";
      for (size_t i = 0; i < im.size(); i++) { s += (i ? "," : "") + std::string(" ") + Unend(SayTerm(world.Speakable(im[i]->term, said))); }
      out.push_back(s);
    }
    return out;
  }
  //Its believed rules (World.h RULES), told and from the dictionary, as said: a bird flies if it has wings
  //What only one thing does, as told (World.h ONLY: only the dog ran => Only the dog ran.)
  std::vector<std::string> Onlys() {
    std::vector<std::string> out;
    std::vector<bool> said(world.ents.size(), true);
    for (const World::Only& on : world.Onlys()) {
      //uint32_t c = World::Swap(on.pattern, MkSym(SYM_GAP), MkApp(World::W(CORE(only)), {on.ref}));
      uint32_t c = World::RefId(on.ref) ? World::Swap(on.pattern, MkSym(SYM_GAP), MkApp(World::W(CORE(only)), {on.ref}))
                                        : MkApp(World::W(CORE(only)), {World::Swap(on.pattern, MkSym(SYM_GAP), on.ref)});  //the dog only ran
      Speaker sp;
      bool ok;
      out.push_back(sp.Say(world.Speakable(c, said), ok));
    }
    return out;
  }
  //The register of a word (Tree.h REGISTER): kid => casual, purchase => formal, "" for a neutral word or none
  std::string Register(const std::string& word) {
    for (uint32_t s : tree.WordSenses(word, language)) { if (uint32_t r = tree.SenseReg(s)) { return tree.Name(r); } }
    return "";
  }
  //The register replies to the listener are said in (World.h REGISTER: as they talk), "" if none heard
  /* What was hinted at (World.h HINTS), one per hint: the state told, then what it said or did about it: It is cold in
     here. => You could close the window. / You are bored. => Tell me a story. (done) */
  std::vector<std::string> Hints() {
    std::vector<std::string> out;
    std::vector<bool> said(world.ents.size(), true);
    for (auto [r, act] : world.hints) {
      std::string s = SayTerm(world.Speakable(r, said)) + " => ";
      if (World::Name(World::Head(act)) == "COMMAND") { s += SayTerm(act) + " (done)"; }  //asked of it: Explain.
      else { s += SayTerm(act); }
      out.push_back(s);
    }
    return out;
  }
  //Does it know anything of who it's talking to (World.h ACQUAINTANCE)? A stranger is asked politely
  bool Acquainted() { return world.Acquainted(world.listener); }
  std::string ListenerRegister() {
    auto it = world.registers.find(world.listener);
    return it == world.registers.end() ? "" : tree.Name(it->second);
  }
  //The register its entry marks word as used in, first (casual, formal, rude), "" if none
  std::string UsageOf(const std::string& word) {
    const Entry* e = Have(Lower(word));
    for (Source1* s : e && e->there ? WordSources() : std::vector<Source1*>{}) {
      if (s->name != e->source) { continue; }
      for (const Meant& m : e->means) { if (m.lang == "en" && m.forms.empty()) { for (const std::string& l : m.labels) { const std::string x = s->LabelOf(l); if (x == "casual" || x == "formal" || x == "rude") { return x; } } break; } }
    }
    return "";
  }
  std::vector<std::string> Rules() {
    std::vector<std::string> out;
    std::vector<bool> said(world.ents.size(), true);
    for (auto [r, sure] : world.Rules()) {
      Speaker sp;
      bool ok;
      out.push_back(sp.Say(world.Speakable(r, said), ok));
    }
    return out;
  }
  std::vector<std::string> Questions() {
    std::vector<std::string> out;
    for (uint32_t q : world.Wonder()) {
      Speaker sp;
      bool ok;
      out.push_back(sp.Say(q, ok));
    }
    return out;
  }
  //Referents and facts, one per line: @3 dog big / PAST(barking(@3)) x2
  std::string WorldStr() const { return world.Str(); }
  /* How big (scale: size) a kind or referent is, as worked out from what it was said to be (World.h MEASURES): kitten
     after "a kitten is a small cat" => 25cm..34cm..45cm; Jimmy, a big kitten => 34cm..39cm..45cm. "" if not known */
  std::string Measure(const std::string& what, const std::string& scale = "size") {
    Prop r;
    bool ok = false;
    for (int id = FIRST_THING; id < world.ents.size() && !ok; id++) {  //a referent by name
      const Entity& e = world.ents[id];
      std::string nm = e.name ? World::Name(e.name) : "";
      Unstar(nm);
      if (!nm.empty() && Lower(nm) == Lower(what)) { ok = world.MeasureRef(id, scale, r); }
    }
    if (!ok) { for (uint32_t n : InBranch(Lower(what), "noun")) { ok = World::Measure(n, scale, r); } }
    if (!ok) { return ""; }
    return QtyStr(r.lo, r.dim) + ".." + QtyStr(r.typ, r.dim) + ".." + QtyStr(r.hi, r.dim);
  }
  //Who or what a name, or a kind's word, means: one met called that, else one of that kind, else the kind; 0 if nothing
  uint32_t Called1(const std::string& w) {
    for (int id = FIRST_THING; id < world.ents.size(); id++) {
      std::string nm = world.ents[id].name ? World::Name(world.ents[id].name) : "";
      Unstar(nm);
      if (!nm.empty() && Lower(nm) == Lower(w)) { return World::Ref(id); }
    }
    for (uint32_t n : InBranch(Lower(w), "noun")) {
      for (int id = FIRST_THING; id < world.ents.size(); id++) { if (!world.ents[id].name && world.ents[id].Kind() == n) { return World::Ref(id); } }
      return NodeWord(n);
    }
    for (int id = FIRST_THING; id < world.ents.size(); id++) {  //the party: a word not known
      if (world.ents[id].name || world.ents[id].Kind() || !world.ents[id].head) { continue; }
      std::string nm = TermStr(world.ents[id].head);
      Unstar(nm);
      if (Lower(nm) == Lower(w)) { return World::Ref(id); }
    }
    return 0;
  }
  /* How many of a thing there are now, by what was told and what took from them or added to them since (World.h AMOUNTS), and those facts:
     HowMany("apple", "Ann") => "3: Ann has five apples. Ann ate two apples."; 0..4 when it can't be told closer. "" if nothing says.
     thing: a word, singular; who: whose, "" for all there are */
  std::string HowMany(const std::string& thing, const std::string& who = "") {
    const uint32_t x = who.empty() ? 0 : Called1(who);
    if (!who.empty() && !World::RefId(x)) { Fail(false, "I don't know of " + who); return ""; }
    const std::string s = world.LevelStr(NounSaid(thing), World::RefId(x));
    if (s.empty()) { Fail(false, "nothing says"); }
    return s;
  }
  //What's where, roughly, by what was told (World.h THE SKETCH): "cup: on table; above table, rug; near table; touching table"
  std::vector<std::string> Sketch() const { return world.SketchStr(); }
  /* How long something was, by what was told of it and of what it lay by, and those facts (World.h LENGTHS): Length("party") =>
     "3h: The party lasted three hours."; with nothing told, what's usual of such things: "~10min..1h..4h". "" if not known.
     what: a word for it, or a sentence: "John slept." */
  std::string Length(const std::string& what) {
    uint32_t k = what.contains(' ') ? 0 : Called1(what);
    if (!k) {
      world.asking = true;
      k = world.Happening(world.Resolve(CanonTerm(Meaning(what))));
      world.asking = false;
    }
    const std::string s = k ? world.LengthStr(k) : "";
    if (s.empty()) { Fail(false, "nothing says"); }
    return s;
  }
  //A noun as what's said has it: its concept's word, or as it's kept when it isn't known (pig*)
  uint32_t NounSaid(const std::string& w) {
    for (uint32_t n : InBranch(Lower(w), "noun")) { return NodeWord(n); }
    return MkTag(Lower(w) + "*");
  }
  /* How a stands to b on a line (scale: age, size, ...), by all that was told of them and of others between them (World.h ORDER), and what
     says so: Compare("Tom", "Sue", "age") => "more: Tom is older than Ann. Ann is older than Sue." "" if not known. a, b: names, or kinds */
  std::string Compare(const std::string& a, const std::string& b, const std::string& scale) {
    const uint32_t x = Called1(a), y = Called1(b);
    if (!x || !y) { Fail(false, "I don't know of " + (x ? b : a)); return ""; }
    const std::string s = world.CompareStr(x, y, scale);
    if (s.empty()) { Fail(false, "nothing says"); }
    return s;
  }
  /* Goals held (World.h GOALS), as said, with how each turned out so far: "The wolf wanted to eat the first pig.
     (open)", met or failed. who: a referent's name or kind (wolf), "" for everyone's */
  std::vector<std::string> Goals(const std::string& who = "") {
    std::vector<std::string> out;
    std::vector<bool> said(world.ents.size(), true);
    for (const World::Goal& g : world.Goals()) {
      if (world.Old(g.fact)) { continue; }  //held in an earlier session's story (World.h LIFE)
      const Entity& e = world.ents[g.owner];
      std::string nm = e.name ? World::Name(e.name) : e.Kind() ? tree.Name(e.Kind()) : "";
      Unstar(nm);
      if (!who.empty() && Lower(nm) != Lower(who)) { continue; }
      Speaker sp;
      bool ok;
      std::string s = sp.Say(world.Speakable(g.fact, said), ok);
      out.push_back(s + (g.status == 'm' ? " (met)" : g.status == 'f' ? " (failed)" : " (open)"));
    }
    return out;
  }
  const World& Situation() const { return world; }
  //Forget the conversation: the working context and the situation model
  //A new conversation: what it was told and thought is gone (the tests start bare); a mind with memory (recalled)
  //keeps all of it, as on waking (LifeStr read back: the working context fresh)
  void Forget() {
    if (recalled) {
      Close();
      std::string l = LifeStr(), x = world.ExperienceStr();
      context.Clear(); world.Clear(); journal.clear(); branches.clear(); thoughts.clear(); thoughtTerms.clear(); thoughtAt.clear(); thoughtWhy.clear(); said.clear(); asking.clear(); thought.clear(); sought.clear(); taken.clear();
      LoadLife(l);
      world.LoadExperience(x);
      return;
    }
    Forget0();
  }
  void Forget0() { unsure.clear(); whichAsked = {}; sending = Sending(); maySend.clear(); notSend.clear(); written.clear(); anew.clear(); afresh.clear(); narrowed.clear(); askedOf.clear(); askedText.clear(); talkedOf.clear(); Close(); Speaker::refers.clear(); Speaker::spoken.clear(); World old; if (recalled) { old = world; } context.Clear(); world.Clear(); KeepExperience(old); journal.clear(); branches.clear(); thoughts.clear(); thoughtTerms.clear(); thoughtAt.clear(); thoughtWhy.clear(); whysThought = 0; said.clear(); asking.clear(); thought.clear(); sought.clear(); taken.clear(); sumLook.clear(); letterKinds.clear(); uses.clear(); chosen.clear(); better.clear(); doubting.clear(); rethought.clear(); lackNow.clear(); puzzles.clear(); later.clear(); toTell.clear(); promised = false; wordHeard.clear(); wordsGone.clear(); notes.clear(); wordsAt = 0; }  //sums read: Math.h SUMS; letters told: Notation.h LETTER KINDS

  /******************** THINKING (the loop) ***********************/
  /* THINKING stage 5: thinking goes on all the time, as branches on a stack; Step works the top one a step:
       a question asked   (Ask: by someone, or by itself) a branch above the rest, answered, then done
       idle (no branch)   the root goals, which never end (ROOTS):
         help the people close to me   someone talking with a need (you are hungry): choose for them (CHOOSING)
         gain knowledge and skills     answer what it wonders by looking up, else ask (World::Wonder); read the
                                       definitions of kinds it met only on the way up (canine, met with wolf); predict
                                       how the stories it was told turned out (PREDICTION)
     Each step is said as inner speech and kept (thoughts); a question it asks someone waits (asking) and the answer,
     when heard (Answer), joins what's known, so the branch that asked goes on from it.
     //PROBLEM: inner speech is said, not believed: the opinions it forms (the wolf was probably hungry) aren't facts of
     //this mind's yet (done: World.h OPINIONS, predictions and choices are kept as its beliefs)
     What it says to someone of its own (asks, tells, advises: Tells, Said) is decided by World.h SHARING; the root
     goals' order follows praise (goalWeight: help first unless learning was praised more)
     PROBLEM: no priorities beyond that order; no budget per branch beyond one step; skills (learn
     linear algebra, program something) have no steps to take yet */
  static constexpr const char* ROOTS[] = {"gain knowledge and skills", "help the people close to me"};
  struct Branch { std::string goal; std::string question; };
  std::vector<Branch> branches;       //the top is worked; none: idle, on the root goals
  std::vector<std::string> thoughts;  //inner speech, in order
  std::vector<uint32_t> thoughtTerms; //each one's meaning (0: none kept), for what it's about (Musing)
  std::vector<int> thoughtAt;         //the moment each was thought (World::now): thoughts fade first (World.h FADING)
  std::vector<std::vector<uint32_t>> thoughtWhy;  //the facts each rests on (World::Grounds): dropped if they were misread
  /* Thoughts are what can be made again (thought again from what's remembered): their half-life is THOUGHT_W of a
     told fact's, and the faded are forgotten (what it has worked on, thought, stays: it doesn't redo it)
     PROBLEM: forgetting that it worked on something should let it think it again */
  static constexpr double THOUGHT_W = 0.5;
  void FadeThoughts() {
    for (size_t i = 0; i < thoughts.size();) {
      double r = std::pow(0.5, (world.now - thoughtAt[i]) / (World::HALF_LIFE * THOUGHT_W));
      if (r >= World::FORGET_AT) { i++; continue; }
      thoughts.erase(thoughts.begin() + i);
      thoughtTerms.erase(thoughtTerms.begin() + i);
      thoughtAt.erase(thoughtAt.begin() + i);
      thoughtWhy.erase(thoughtWhy.begin() + i);
    }
  }
  std::vector<std::string> said;      //what it said to someone of its own accord: asked, told, advised (World.h SHARING)
  std::vector<std::string> asking;    //what it asked someone, not answered yet
  std::set<std::string> thought;      //what it has worked on already (a question, a word, a story's end, a need)
  //Someone asks: a branch above the rest (interrupting idle thought)
  void Ask(const std::string& q) { branches.push_back({"answer", q}); }
  //An answer to what it asked: joins what's known (yes/no to the question asked)
  std::vector<std::string> Answer(const std::string& text) {
    if (!asking.empty()) { asking.erase(asking.begin()); }
    return Reply(text);
  }
  //Says s as inner speech (kept), and returns it; t its meaning, if any
  //std::string Thinks(const std::string& s, uint32_t t = 0) { thoughts.push_back(s); thoughtTerms.push_back(t); thoughtAt.push_back(world.now); return s; }
  std::string Thinks(const std::string& s, uint32_t t = 0) { thoughts.push_back(s); thoughtTerms.push_back(t); thoughtAt.push_back(world.now); thoughtWhy.push_back(world.Grounds(t)); return s; }
  //Says s to whoever it's talking to too (World.h SHARING), for root goal g
  std::string Tells(const std::string& s, uint32_t t, const std::string& g) { said.push_back(s); world.lastGoal = g; return Thinks(s, t); }
  //What it said to someone of its own accord (asked, told, advised), in order
  std::vector<std::string> Said() const { return said; }
  /* What it's thinking about, said (what are you thinking about?): the topic of its latest thought with a meaning:
     I am thinking about the wolf. If saying it would offend someone present (World::Offends), by its tact (World.h
     PERSONALITY): withheld (I would rather not say), softened (I am thinking that you are not very clever), or as it is.
     Nothing thought yet: I am not thinking about anything */
  std::string Musing() {
    for (int i = (int)thoughts.size() - 1; i >= 0; i--) {
      uint32_t t = thoughtTerms[i];
      if (!t) { continue; }
      //if (world.Offends(t)) { return "I would rather not say."; }
      if (world.Offends(t)) {
        uint32_t k = world.Tactful(YouFor(t));
        if (!k) { return "I would rather not say."; }
        return "I am thinking that " + Lower1(Unend(SayTerm(k))) + ".";
      }
      if (uint32_t np = Topic(t)) {
        std::vector<bool> said(world.ents.size(), true);
        Speaker sp;
        bool ok;
        std::string w = sp.Say(world.Speakable(np, said), ok);
        while (!w.empty() && (w.back() == '.' || w.back() == '?')) { w.pop_back(); }
        bool phrase = World::RefId(np) || IsApp(np);  //the wolf, a zorp: not a name
        if (phrase && !w.empty() && !w.starts_with("I ")) { w[0] = std::tolower((unsigned char)w[0]); }
        return "I am thinking about " + w + ".";
      }
    }
    return "I am not thinking about anything.";
  }
  //t with the listener's name said as you (Mary is stupid, to Mary: you are stupid)
  uint32_t YouFor(uint32_t t) const {
    uint32_t nm = world.listener < world.ents.size() ? world.ents[world.listener].name : 0;
    std::function<uint32_t(uint32_t)> put = [&](uint32_t u) {
      if (nm && u == nm) { return World::W(CORE(you)); }
      Term x = World::T(u);
      if (x.k != TK::App) { return u; }
      std::vector<uint32_t> a;
      for (size_t i = 1; i < x.args.size(); i++) { a.push_back(put(x.args[i])); }
      return MkApp(x.args[0], a);
    };
    return put(t);
  }
  static std::string Unend(std::string s) { while (!s.empty() && (s.back() == '.' || s.back() == '?' || s.back() == '!')) { s.pop_back(); } return s; }
  //What t is about: its first referent other than the two talking, else its first noun phrase or name (0: none)
  static uint32_t Topic(uint32_t t) {
    if (uint32_t id = World::RefId(t)) { return id >= FIRST_THING ? t : 0; }
    Term x = World::T(t);
    if (x.k != TK::App) {
      uint32_t n = World::NodeOf(t);
      std::string nm = World::Name(t);
      return (n && IsNoun(n)) || (!nm.empty() && nm.back() == '*' && std::isupper((unsigned char)nm[0])) ? t : 0;
    }
    if (x.args.size() == 2 && World::BranchNodeOf(x.args[0]) == CORE(determiner)) { return t; }  //the wolf, a zorp
    for (size_t i = 1; i < x.args.size(); i++) { if (uint32_t r = Topic(x.args[i])) { return r; } }
    return 0;
  }
  std::string SayTerm(uint32_t t) { Speaker sp; bool ok; return sp.Say(t, ok); }
  /* How it asks someone what it wonders (World.h SPEECH ACTS): warm enough (warmth at least POLITE_AT), or to
     a stranger or someone who talks politely or formally (World.h ACQUAINTANCE), asked politely and indirectly,
     could you tell me ...?; else plainly. In the listener's register either way */
  static constexpr double POLITE_AT = 0.5;
  Flavor AskFlavor() {
    Flavor fl = world.ReplyFlavor();
    //if (world.Trait("warmth") >= POLITE_AT) {
    //bool formal = std::ranges::any_of(fl.marks, [](const ::Mark& m) { return m.feat == CORE(formal); });  //they talk formally: asked as they would
    //if (world.Trait("warmth") >= POLITE_AT || formal) {
    if (world.Trait("warmth") >= POLITE_AT || world.PoliteTo(world.listener)) {  //a stranger, or as they talk
      ::Mark a;
      a.feat = CORE(indirect);
      a.val = CORE(asked);
      fl.Add(a);
      ::Mark p;
      p.feat = CORE(polite);
      fl.Add(p);
    }
    return fl;
  }
  std::string SayAsked(uint32_t q) { Speaker sp; bool ok; return sp.Say(q, ok, AskFlavor()); }
  /******************** BEING INTERRUPTED ***********************/
  /* Work that may be left part way (Interrupt.h) is as if never begun when it is: what it changed of the mind is undone (Undo.h), and
     the small things kept nowhere else (Rest) are put back from a copy. The work's own changes are noted apart from those of the
     sentence before (fresh), and joined to them once it's done */
  std::shared_ptr<Ops> fresh, under;  //what the work under way has done; the last sentence's ops, which it will join
  int joined = 0;                     //joined early, by a correction: it goes through with it
  auto Rest() {
    World& w = world;
    return std::tie(corrected, replyFrom, replaying, hearing, admitted, admitAt, relaying, mentioned, askedOf, askedText, talkedOf, became, hush, secret, needAsked,
                    wanted, topics, names, reading1, sought, answer, articles, unanswered, later, promised, owed, formed, uses, chosen, better, doubting, rethought, lackNow, anew, afresh, puzzles, toTell, curious, looked, defining, near, unsure, whichAsked, whysThought, branches, thoughts,
                    thoughtTerms, thoughtAt, thoughtWhy, said, asking, thought, language, letterKinds, userForms, sizeEq, sumLook, sayStyle, unfold, told, ::learned,
                    Math::learnedFor, laws, regsHeard, markFused, Parser::literal, Parser::stanceOf, Parser::politeOf, Parser::resumed, Parser::heardSex, Speaker::marked,
                    Speaker::probe, Speaker::hearing, Speaker::literals, Speaker::chosen, Speaker::stancing, Speaker::refers, Speaker::spoken, w.vague, w.onlying,
                    w.addressed, w.prevSpeaker, w.stanceHeard, w.sarcasm, w.praised, w.politeHeard, w.saidNow, w.saidBefore, w.usedNow, w.usedBefore, w.feelAt,
                    w.feelEnd, w.feelWhen, w.imagining, w.asThem);
  }
  template <class... A> static std::tuple<A...> Copied(const std::tuple<A&...>& t) { return t; }
  //What the work under way did, made the last sentence's own
  void Join() {
    if (!fresh) { return; }
    for (Heard1& h : journal) { if (h.ops == fresh && under) { Append(*under, *fresh); h.ops = under; } }
    if (!joined++) { attention.held++; }
    fresh = under = nullptr;
  }
  //Does fn, wholly or not at all: was it done?
  template <class Fn> bool Whole(Fn fn) {
    if (!attention.on || attention.held || fresh) { fn(); return true; }
    auto rest = Copied(Rest());
    const std::deque<Heard1> heard = journal;
    Close();
    fresh = std::make_shared<Ops>();
    under = journal.empty() ? nullptr : journal.back().ops;
    if (under) { journal.back().ops = fresh; }
    joined = 0;
    Open(*fresh);
    bool ok = true;
    try { fn(); } catch (const Interrupted&) { ok = false; }
    Close();
    if (ok) {
      Join();
      attention.held--;
    } else {
      const std::shared_ptr<Ops> first = fresh;
      for (int i = (int)journal.size() - 1; i >= 0; i--) {  //the sentences it heard, newest first, then what it did before them
        const std::shared_ptr<Ops>& o = journal[i].ops;
        if (o == first || std::ranges::any_of(heard, [&](const Heard1& h) { return h.ops == o; })) { break; }
        o->Undo();
      }
      first->Undo();
      journal = heard;
      Rest() = rest;
      Rank();
      fresh = under = nullptr;
    }
    if (!journal.empty()) { Open(*journal.back().ops); }
    return ok;
  }
  /* What's happened outside while it was at something, looked at just long enough to tell whether it's worth leaving that for: someone
     speaking always is while it only thinks. While it's working on an answer (replying), only once that has taken a while (patience)
     and only for what came after it began: lines waiting already are taken in turn. Anything else by how strongly it came (STARTLE) */
  static constexpr double STARTLE = 0.5;
  int patience = 400;                   //ms
  static constexpr int PUT_OFF = 3;     //times an answer is put off, at most: then it's seen through
  bool Glance(bool replying, size_t before, net::Clock::time_point since) const {
    if (ears.Loudest() >= STARTLE) { return true; }
    if (!replying) { return ears.Lines() > 0; }
    return ears.Lines() > before && net::Clock::now() - since > std::chrono::milliseconds(patience);
  }
  //Something happened that no one said (from any thread): what, in words (there was a loud noise), and how strongly, 0 to 1
  void Happens(const std::string& what, double strength) { ears.Sense(what, strength); }
  //Taken in as something it noticed itself, and thought about
  void Noticed(const std::string& what) {
    const uint32_t was = world.speaker;
    world.speaker = SELF;
    const std::vector<Reading> rs = Understand(what);
    world.speaker = was;
    Thinks("I noticed something: " + what, rs.empty() || rs[0].terms.empty() ? 0 : rs[0].terms[0]);
  }
  //Is what was said calling off what it's working on (stop, never mind)?
  static bool CallsOff(uint32_t t) {
    if (!IsApp(t) || World::Name(World::Head(t)) != "COMMAND") { return false; }
    uint32_t c = World::Arg(t, 1);
    if (NodeIdOf(c) == CORE(never_) && World::Arity(c)) { return NodeIdOf(World::Arg(c, 1)) == CORE(minding); }
    return NodeIdOf(c) == CORE(stopping) && World::Arity(c) == 1;
  }

  //One step of thought: what was thought (or said to someone), "" if there's nothing to do
  std::string Step() {
    world.Pass();  //a moment of thought: memories fade (World.h FORGETTING)
    FadeThoughts();
    FadeWords();
    if (const std::vector<std::string> a = Arrive(); !a.empty()) { return a[0]; }  //what came (THE NETWORK)
    if (learntOf) { learntOf = false; while (!Renarrow().empty()) {} }  //nothing said of it: what it knows is only put better
    if (!branches.empty()) {  //a question: answered
      Branch b = branches.back();
      branches.pop_back();
      std::string out;
      for (const std::string& r : Reply(b.question)) { out += Sep(out) + r; }
      return Thinks(out.empty() ? "I do not know." : out);
    }
    if (std::string s = LookInto(); !s.empty()) { return s; }  //OPEN QUESTIONS
    //The root goals in turn: help first, unless praise has made learning weigh more (World.h SHARING: goalWeight)
    bool learnFirst = world.goalWeight[ROOTS[0]] > world.goalWeight[ROOTS[1]];
    if (learnFirst) { if (std::string k = Learn(); !k.empty()) { return k; } }
    if (std::string h = Help(); !h.empty()) { return h; }
    if (!learnFirst) { if (std::string k = Learn(); !k.empty()) { return k; } }
    if (std::string e = Explore(); !e.empty()) { return e; }
    return LookInto();
  }
  //Help: the one talking with a need, chosen for (CHOOSING); "" if none
  std::string Help() {
    for (int id = FIRST_THING - 1; id < world.ents.size(); id++) {  //help: the one talking (@2) with a need
      if (id < SPEAKER || id == SELF) { continue; }
      for (const Fact& f : world.facts) {
        if (!f.sure.Believed() || World::Name(World::Head(f.term)) != "PRESENT" || f.generic) { continue; }
        uint32_t c = World::Arg(f.term, 1);
        if ((World::NodeOf(World::Head(c))) != CORE(being) || World::Arity(c) != 2 || World::RefId(World::Arg(c, 1)) != id) { continue; }
        if (World::AimsOf(World::Arg(c, 2)).empty() || !thought.insert("need " + TermStr(f.term)).second) { continue; }
        uint32_t q = MkApp(MkTag("QUESTION"), {MkApp(World::W(CORE(should)), {MkApp(World::W(CORE(doing)), {World::Ref(id), World::W(CORE(what))})})});
        if (uint32_t r = world.ShouldQ(q); r && r != World::DontKnow()) { return Tells(SayTerm(r), r, ROOTS[1]); }  //advice: said to them
      }
    }
    return "";
  }
  //Learn: what it wonders (asked, if worth it) and what it concluded (told, if they'd want it); "" if nothing
  static constexpr size_t ASK_FROM = 4;    //lessons before it asks for more: fewer say too little to have guesses
  static constexpr float LANG_W = 0.6f;    //how much it wants to know a language someone is teaching it
  std::string Learn() {
    if (std::string s = AskWhich(); !s.empty()) { asking.push_back(s); return Tells(s, 0, ROOTS[0]); }  //what was meant comes before all else
    //for (uint32_t q : world.Wonder()) {  //knowledge: what it wonders, asked (a question it can't look up)
    //  std::string s = SayTerm(q);
    //  if (!thought.insert("ask " + s).second) { continue; }
    //  asking.push_back(s);
    //  return Thinks(s);
    //}
    std::vector<float> ws;
    std::vector<uint32_t> qs = world.Wonder(&ws);
    for (size_t i = 0; i < qs.size(); i++) {  //knowledge: what it wonders, asked if hard and important (World.h SHARING)
      std::string s = SayTerm(qs[i]);
      if (thought.contains("ask " + s)) { continue; }
      if (const Sought* o = SoughtOf(qs[i]); o && o->who == world.listener) { continue; }  //they asked it that: they don't know
      std::string found;
      if (WondersOpen(qs[i], s, found)) { continue; }  //it's looking that up (OPEN QUESTIONS)
      if (!found.empty()) { return Thinks(found, answer); }
      if (!thought.insert("ask " + s).second) { continue; }
      //if (std::string a = SelfAnswer(s); !a.empty()) { return Thinks(a, 0); }  //easy: no one need be asked
      if (!world.hard.contains(qs[i])) { if (std::string a = SelfAnswer(s); !a.empty()) { return Thinks(a, 0); } }  //easy: no one need be asked (a guess isn't easy)
      //if (world.Worth("ask " + s, ws[i])) { asking.push_back(s); return Tells(s, qs[i], ROOTS[0]); }
      if (world.Worth("ask " + s, ws[i])) { asking.push_back(s); world.AskedBase(qs[i]); world.AskedAll(qs[i]); return Tells(SayAsked(qs[i]), qs[i], ROOTS[0]); }  //could you tell me ...? (SPEECH ACTS)
      return Thinks(s, qs[i]);  //wondered, not asked: not worth their while
    }
    if (!talkedOf.empty() && askedOf.empty() && learned.contains(talkedOf) && learned[talkedOf].lessons.size() >= ASK_FROM && world.Worth("ask how to say it in " + talkedOf, LANG_W)) {  //a language being learned (TAUGHT IN WORDS)
      if (std::string s = AskLesson(talkedOf); !s.empty()) { return Tells(s, 0, ROOTS[0]); }
    }
    if (std::string s = AskAround(); !s.empty()) { return s; }
    std::vector<bool> said1(world.ents.size(), true);
    for (const Fact& f : world.facts) {  //conclusions they'd want to hear, told (World.h SHARING)
      if (f.Heard() || f.generic || f.why.empty()) { continue; }
      uint32_t t = f.sure.Believed() && !World::Usual(f) ? f.term : f.sure.Doubted() ? World::Denied(f.term) : f.reasoned > 0 ? World::Probably(f.term) : 0;
      if (!t || world.TheirOwn(f.term)) { continue; }
      //if (!t || world.TheirOwn(f.term) || world.Offends(f.term)) { continue; }
      uint32_t sp = world.Tactful(world.Speakable(t, said1));  //withheld, softened or plain (World.h PERSONALITY)
      if (!sp) { continue; }
      std::string s = SayTerm(sp);
      if (!thought.insert("tell " + s).second) { continue; }
      float sure = f.sure.Believed() || f.sure.Doubted() ? 1.0f : 0.7f;
      if (world.Worth("tell " + s, world.Interest(f) * sure)) { return Tells(s, f.term, ROOTS[0]); }
    }
    if (std::string s = AskWord(); !s.empty()) { asking.push_back(s); return Tells(s, 0, ROOTS[0]); }  //a word nothing told it of
    if (std::string s = AskNeed(); !s.empty()) { return Tells(s, 0, ROOTS[0]); }  //its own needs last
    return "";
  }
  //Explore: how stories turned out, definitions of kinds met on the way up; "" if nothing
  std::string Explore() {
    for (int id = FIRST_THING; id < world.ents.size(); id++) {  //how the stories turned out
      if (!world.ents[id].Kind() || !thought.insert("predict " + std::to_string(id)).second) { continue; }
      if (uint32_t r = world.Predict(id)) { return Thinks("I think " + Lower1(SayTerm(r)), r); }
    }
    std::vector<uint32_t> near;  //kinds met only on the way up: those above what was told of first (canine, with wolf)
    for (int id = FIRST_THING; id < world.ents.size(); id++) {
      if (!world.ents[id].Kind() || world.ents[id].hidden) { continue; }
      for (uint32_t a : tree.Lineage(world.ents[id].Kind())) { AddNew(near, a); }
    }
    for (uint32_t n = 1; n < tree.nodes.size(); n++) { AddNew(near, n); }
    for (uint32_t n : near) {
      const Node& nd = tree.nodes[n];
      auto mark = nd.props.find("from");
      if (!nd.live || tree.IsBase(n) || !IsNoun(n) || mark == nd.props.end() || mark->second.words.empty()) { continue; }
      std::string w = tree.Name(n);
      if (looked.contains(w) || !thought.insert("define " + w).second) { continue; }
      looked.insert(w);
      const Entry* e = mark->second.words.size() > 2 ? Have(mark->second.words[1]) : nullptr;  //the sense it was learned as, in its source's words
      const size_t i = e && !e->own ? std::strtoul(mark->second.words[2].c_str(), nullptr, 10) : 0;
      const std::string d = i && i <= e->means.size() ? SaidOf(w, e->means[i - 1].text) : "", by = e ? e->source : "";
      if (d.empty() || !ReadDefinition(w, d, by)) { continue; }
      return Thinks("I looked up " + Speaker::Article(w) + " " + w + ": " + d + ".", World::AKind(n));
    }
    return ReadOn();  //ARTICLES
  }
  /* A conversation for as long as it lasts: what's heard (ears, from any thread) is replied to; between, it thinks, a thought at a time,
     and takes up what comes from the network. Only with nothing said, nothing come and nothing to think does it wait, for
     whichever is first (Bell). say: how it speaks. keep: remembers as it goes. Ends when told quit, or when no more can be heard and
     nothing's on its way */
  static constexpr int ALONE = 20;             //thoughts after the last thing that happened: each fades memories (World.h FORGETTING)
  static constexpr int THOUGHT_APART = 1000;   //ms: about how quickly someone thinks, so talking to it isn't a flood
  void Live(const std::function<void(const std::string&)>& say, bool keep) {
    int thoughts = 0;
    size_t told = said.size();
    const auto tell = [&]() { const bool any = said.size() > told; for (; told < said.size(); told++) { say(said[told]); } return any; };
    struct Aside { std::string line; int times = 0; };
    std::deque<Aside> aside;  //what it was asked and left for something newer, the newest first
    struct Unwatch { ~Unwatch() { attention.Watch(nullptr); } } unwatch;
    for (std::string line;;) {
      if (std::string what; ears.Felt(what)) {  //something happened: seen to before anything else
        Noticed(what);
        thoughts = ALONE;
        continue;
      }
      const bool heard = ears.Next(line);
      if (heard || !aside.empty()) {
        Aside a{line};
        if (!heard) { a = aside.front(); aside.pop_front(); }
        if (a.line == "quit" || a.line == "exit") { return; }
        if (heard && !aside.empty() && CallsOff(Meaning(line))) { aside.pop_front(); continue; }  //never mind
        const size_t before = ears.Lines();
        const auto since = net::Clock::now();
        attention.Watch(a.times < PUT_OFF ? std::function<bool()>([=, this]() { return Glance(true, before, since); }) : nullptr);
        std::vector<std::string> rs;
        const bool done = Whole([&]() { rs = Reply(a.line); });
        attention.Watch(nullptr);
        told = std::min(told, said.size());
        if (!done) { a.times++; aside.push_front(a); continue; }
        tell();  //what came meanwhile, then the answer
        for (const std::string& r : rs) { say(r); }
        if (!ears.Lines() && aside.empty()) { Ponder(); }
        told = std::min(told, said.size());
        tell();
        if (keep) { Remember(); }
        thoughts = ALONE;
        continue;
      }
      if (Arrive(); std::exchange(more, false)) { thoughts = std::max(thoughts, 1); }  //what it wanted to read by is here
      if (tell()) { if (keep) { Remember(); } thoughts = ALONE; }
      if (ears.Done()) {
        if (!Promised()) { topics.clear(); }  //no one's left to talk of it with
        if (!Pending()) {
          if (!Promised()) { return; }
          const std::string s = LookInto();  //what it said it would look up
          told = std::min(told, said.size());
          if (!tell() && s.empty() && !Pending()) { return; }
          continue;
        }
        bell->Wait(THOUGHT_APART);
        continue;
      }
      if (thoughts <= 0) { bell->Wait(wanted.empty() && topics.empty() ? 3600000 : 5000); continue; }  //wanted: a source it's keeping quiet with
      if (bell->Wait(THOUGHT_APART)) { continue; }
      bool left = false;
      const std::string s = Ponder(&left);
      if (!left) { thoughts = s.empty() ? 0 : thoughts - 1; }  //one left is had again after
      told = std::min(told, said.size());  //one unsaid since (Unthink)
      tell();
    }
  }
  //A step of thought, left if something happens (left): then as if not begun
  std::string Ponder(bool* left = nullptr) {
    std::string s;
    attention.Watch([this]() { return Glance(false, 0, {}); });
    const bool done = Whole([&]() { s = Step(); });
    attention.Watch(nullptr);
    if (left) { *left = !done; }
    return done ? s : "";
  }
  //Up to n steps, while there's something to think about: what was thought
  std::vector<std::string> Run(int n) {
    std::vector<std::string> out;
    for (int i = 0; i < n; i++) {
      std::string s = Step();
      if (s.empty()) { break; }
      out.push_back(s);
    }
    return out;
  }
  /* Asks itself first (inner speech, I = this mind): its answer if it has one, "" if not (then it's hard: worth asking
     someone, World.h SHARING) */
  std::string SelfAnswer(const std::string& q) {
    size_t from = world.replies.size();
    uint32_t was = world.speaker;
    world.speaker = SELF;
    Understand(q);
    world.speaker = was;
    std::string out;
    for (size_t i = from; i < world.replies.size(); i++) {
      if (world.replies[i].second == World::DontKnow()) { continue; }
      Speaker sp;
      bool ok;
      std::string q2;
      out += Sep(out) + (World::IsQuoted(world.replies[i].second, q2) ? q2 : sp.Say(world.replies[i].second, ok));
    }
    world.replies.resize(from);
    return out;
  }
  //static std::string Lower1(std::string s) { if (!s.empty() && !(s.size() > 1 && s[0] == 'I' && s[1] == ' ')) { s[0] = std::tolower((unsigned char)s[0]); } return s; }
  static std::string Lower1(std::string s) {  //not I, or a name (Mary: no word of the dictionary)
    std::string w = s.substr(0, s.find(' '));
    if (!s.empty() && w != "I" && !tree.SensesOf(w).empty()) { s[0] = std::tolower((unsigned char)s[0]); }
    return s;
  }

  /******************** SPEAKING ***********************/
  /* Meaning => canonical text (Speak.h): the shortest wording that reads back, in the current context, to the same
     meaning. exact: false if no wording tried did (the fullest one is returned) */
  //std::string Say(uint32_t term, bool* exact = nullptr) {
  std::string Say(uint32_t term, bool* exact = nullptr, const Flavor& fl = {}) {  //fl: how (Flavor.h), neutral the canonical text
    Speaker sp;
    bool ok;
    std::string s = sp.Say(term, ok, fl);
    if (!ok) {  //(a + b)², [1 2 | 3 4]: no words read back, but written math may (one formula, read as it's written)
      Math m(world);
      std::string w = m.Notate(term, Style::Text);
      if (!w.empty()) {
        Reading r = ::Read(::Hear(w).Next(), false, false);
        if (r.full && CanonTerm(r.terms[0]) == CanonTerm(term)) { s = w + (w.ends_with("?") ? "" : "."); ok = true; }  //as written: a capital would be another letter
      }
    }
    if (exact) { *exact = ok; }
    Fail(ok, "no wording reads back to " + TermStr(term, true));
    return s;
  }
  /******************** FLAVOR ***********************/
  /* A sentence's meaning and how it was said (Flavor.h): the first sentence of text, read into the context like
     Understand. term 0 if it didn't parse whole */
  /* The last sentence of text as meant and how it was said, read after the ones before it (my car broke. that is
     great: that is bad, sarcastic:great, as World judged it: World.h ATTITUDE). words: that sentence's text */
  Utterance FlavorOf(const std::string& text, std::string* words = nullptr) {
    //for (const Reading& r : Understand(text)) { return r.full ? Utterance{World::Learned(r.terms[0], false), r.flavor} : Utterance{}; }
    //for (const Reading& r : Understand(text)) {
    //  if (!r.full) { return {}; }
    //  uint32_t t = World::Learned(r.terms[0], false);
    //  Speaker sp;
    //  return {t, sp.Extract(text, t)};  //the marks that make it say just these words (Speak.h FLAVOR)
    //}
    std::vector<Reading> rs = Understand(text);
    if (rs.empty() || !rs.back().full) { return {}; }
    const Reading& r = rs.back();
    std::string w = text;
    if (rs.size() > 1) { w.clear(); for (const std::string& k : r.toks) { w += Sep(w) + k; } }
    if (words) { *words = w; }
    uint32_t heard = r.terms[0];
    bool guessed = false;
    if (auto it = world.sarcasm.find(heard); it != world.sarcasm.end()) { heard = it->second; guessed = true; }  //that is great, meaning bad
    uint32_t t = World::Learned(heard, false);
    Speaker sp;
    Flavor fl = sp.Extract(w, t);  //the marks that make it say just these words (Speak.h FLAVOR)
    for (::Mark& m : fl.marks) { if (guessed && m.feat == CORE(sarcastic)) { m.sure = World::SARCASM_SURE; } }  //a guess
    return {t, fl};
  }
  /* What was told with an attitude (World.h ATTITUDE), one per fact: the fact as meant, then its marks and how sure
     each reading is: Unfortunately, the wolf ate your pig. {stance:unfortunately} / That is bad. {sarcastic:great 0.7} */
  std::vector<std::string> Attitudes() {
    std::vector<std::string> out;
    std::vector<bool> said(world.ents.size(), true);
    for (const Fact& f : world.facts) {
      if (f.said.Neutral()) { continue; }
      std::string s = SayTerm(world.Speakable(f.term, said)) + " " + f.said.Str();
      for (const ::Mark& m : f.said.marks) { if (m.sure < 1) { std::ostringstream o; o << " " << std::round(m.sure * 100) / 100; s += o.str(); } }
      out.push_back(s);
    }
    return out;
  }
  //An utterance said as it was (its flavor), or nearest it
  std::string Say(const Utterance& u, bool* exact = nullptr) { return Say(u.term, exact, u.flavor); }
  /* Is the first sentence of text said back word for word from its own meaning and flavor (case and marks aside)?
     What it says is put in said. Reading is one to one when every sentence is (FLAVOR's goal) */
  bool Verbatim(const std::string& text, std::string* said = nullptr) {
    std::string words;
    Utterance u = FlavorOf(text, &words);
    bool ok = false;
    std::string s = u.term ? Say(u, &ok) : "";
    if (said) { *said = s; }
    return ok && Speaker::WordsOf(s) == Speaker::WordsOf(words);
  }
  //(Was Spoken: now SpokenWords, Flavor.h)
  ////Text as its words, lowercase, marks dropped: what Verbatim compares
  //static std::vector<std::string> Spoken(const std::string& text) {
  //  std::vector<std::string> out;
  //  std::string w;
  //  for (char c : text + " ") {
  //    if (std::isalnum((unsigned char)c) || c == '\'' || c == '-') { w += std::tolower((unsigned char)c); }
  //    else if (!w.empty()) { out.push_back(w); w.clear(); }
  //  }
  //  return out;
  //}

  //Text => its meaning => canonical text, sentence by sentence (the text joins the context like Understand):
  //"to whom did you talk" => "Who did you talk to?". A sentence that only parsed in fragments is said piece by
  //piece on one line, marked like Translate: "?? I ate it | all"
  std::string Paraphrase(const std::string& text, bool* exact = nullptr) {
    std::string out, why;
    bool all = true;
    for (const Reading& r : Understand(text)) {
      std::string s;
      if (r.full) {
        bool ok;
        s = Say(World::Learned(r.terms[0], false), &ok);  //a word it learned from this sentence (a blorp is not a tool): known now
        if (!ok) { all = false; why += Sep(why, "; ") + err; }
      } else {
        Speaker sp;
        for (uint32_t t : r.terms) { s += (s.empty() ? "?? " : " | ") + sp.Piece(t); }
        all = false;
        why += Sep(why, "; ") + std::string("not a full parse: ") + r.text;
      }
      out += Sep(out) + s;
    }
    if (exact) { *exact = all; }
    Fail(all, why);
    return out;
  }
  //A meaning in normal form, for comparing meanings: synonyms, number words, relative words and tag placement
  //made canonical (two => 2, whom => who, to(PAST(talk(I)), him) => PAST(to(talk(I), him)))
  uint32_t Canonical(uint32_t term) { return CanonTerm(term); }

  /* The value of a number phrase, and its token form (Lexicon.h NUMBERS):
       "four hundred and nineteen thousand" => 419000 "419000"    "twenty-first" => 21 "21st"
       "two thirds" => 0.667 "2/3"    "three and a half" => 3.5 "3.5"    "two point five" => 2.5 "2.5"
     false unless the whole text is one well-formed number */
  bool Number(const std::string& text, double& v, std::string& tok) {
    if (lex.NumberOf(Tokenize(text), v, tok)) { return Fail(true, ""); }
    return Fail(false, "not a number: " + text);
  }
  bool Number(const std::string& text, double& v) {
    std::string tok;
    return Number(text, v, tok);
  }

  //Uncertain amounts too: "a few hundred" => 200..300..500 (lo, typ, hi); exact numbers have lo == typ == hi
  bool Amount_(const std::string& text, Amount& a, std::string& tok) {
    if (lex.NumberOf(Tokenize(text), a, tok)) { return Fail(true, ""); }
    return Fail(false, "not a number: " + text);
  }

  /* A number token in words, from the tree's number words (Lexicon.h SPELLING NUMBERS):
       "419000" => four hundred and nineteen thousand    "21st" => twenty-first    "2/3" => two thirds
       "-5" => minus five    "2.5" => two point five    "50%" => fifty percent    "200..300..500" => about three hundred
     "" (and err) if it isn't a number token */
  std::string Spell(const std::string& tok) {
    std::string s = lex.Spell(tok);
    Fail(!s.empty(), "not a number token: " + tok);
    return s;
  }
  std::string Spell(double v) { return Spell(Lexicon::NumStr(v)); }
  std::string SpellOrdinal(long long v) { return Spell(Lexicon::OrdStr((double)v)); }
  std::string SpellFraction(long long n, long long d) { return d ? Lexicon::SpellFraction(n, d, lex.Forms()) : ""; }

  /******************** CONTEXT ***********************/
  void ResetContext() { context.Clear(); }
  //Something perceived, not said: these concepts are in context as a real event (secs 0: its usual length)
  void Notice(const std::vector<uint32_t>& concepts, double secs = 0) { context.Notice(concepts, secs); }
  //Time passes with nothing said: events past their length fade
  void Wait(double secs) { context.Wait(secs); }
  //How strongly the context suggests a sense, 0..1 (what picks the baseball bat)
  float Affinity(uint32_t sense) const { return context.Affinity(sense); }
  //Liveness of concept n in the context, 0 if it isn't in it
  float Live(uint32_t n) const {
    auto it = context.act.find(n);
    return it == context.act.end() ? 0 : it->second;
  }
  const std::vector<Event>& Events() const { return context.events; }

  /******************** LOOKUP ***********************/
  uint32_t Concept(const std::string& ref) { err.clear(); return tree.Find(ref, err); }
  uint32_t Sense(const std::string& ref) { err.clear(); return tree.FindSense(ref, err); }
  std::vector<uint32_t> Senses(const std::string& word) const { return tree.SensesOf(word); }
  std::string Name(uint32_t n) const { return tree.Name(n); }
  std::string Ref(uint32_t n) const { return tree.Ref(n); }  //name, or name@parent for a homograph
  uint32_t Parent(uint32_t n) const { return tree.nodes[n].parent; }
  const std::vector<uint32_t>& Children(uint32_t n) const { return tree.nodes[n].kids; }
  uint32_t ConceptOf(uint32_t sense) const { return tree.senses[sense].node; }
  bool IsA(uint32_t n, uint32_t anc) const { return tree.Is(n, anc); }  //by any parent that holds for all
  bool IsA(const std::string& word, const std::string& anc) const { return tree.IsAName(word, anc); }

  //One line about a sense: love (= loving) > feeling > action > concept   [#47]  expects ...  topics ...  (props)
  std::string Describe(uint32_t s) const {
    uint32_t n = tree.senses[s].node;
    std::string out = tree.Spell(s);
    if (!tree.IsCanon(s)) { out += " (= " + tree.Name(n) + ")"; }
    for (uint32_t a = tree.nodes[n].parent; a; a = tree.nodes[a].parent) { out += " > " + tree.Name(a); }
    out += "   [#" + std::to_string(n) + "]";
    for (uint32_t a = n; a; a = tree.nodes[a].parent) {  //its expectations, or the ancestor's it inherits
      if (tree.nodes[a].expect.empty()) { continue; }
      out += "  expects " + tree.ExpectStr(a) + (a == n ? "" : " (from " + tree.Name(a) + ")");
      break;
    }
    if (!tree.nodes[n].rel.empty()) { out += "  topics " + tree.RelStr(n); }
    if (!tree.nodes[n].props.empty()) { out += "  " + tree.PropsStr(n); }
    if (!tree.nodes[n].slots.empty()) { out += "  " + tree.SlotStr(n); }
    if (!tree.nodes[n].sure.Given()) { out += "  ~" + tree.nodes[n].sure.Str(); }
    if (!tree.nodes[n].also.empty()) { out += "  also" + tree.LinksStr(n); }
    return out;
  }

  /******************** LEARNING ***********************/
  //A new concept for word under parent. Verbs are named by their gerund (zorp => zorping). Returns the concept
  uint32_t Define(const std::string& word, const std::string& parent, const std::string& types) {
    uint32_t p = Concept(parent);
    return p ? tree.Define(word, p, types, err) : 0;
  }
  //Another word for a concept. Returns the new sense
  uint32_t Synonym(const std::string& word, const std::string& of, const std::string& types) {
    uint32_t n = Concept(of);
    return n ? tree.AddSynonym(word, n, types, err) : 0;
  }
  /******************** LANGUAGES ***********************/
  /* Words of other languages for concepts (Tree.h LANGUAGES): Word("chien", "dog", "fr") makes chien a French word for
     dog, with the types of dog's English word unless types are given. The concept's key and meaning don't change */
  uint32_t Word(const std::string& word, const std::string& of, const std::string& lang, std::string types = "") {
    uint32_t n = Concept(of);
    if (!n) { return 0; }
    int lg = tree.LangId(lang);
    if (lg < 0) { return Fail(0u, "too many languages"); }
    if (types.empty()) {
      uint32_t w = tree.WordFor(n, 0);
      if (!w) { return Fail(0u, tree.Name(n) + " has no English word to take types from: give them"); }
      types = wtypes.Str(tree.senses[w].types);
    }
    return tree.AddSynonym(word, n, types, err, lg);
  }
  //A concept's words, each with its language: "dog (en), chien (fr)"; its key in [ ] when it's no word
  std::string Words(const std::string& of) {
    uint32_t n = Concept(of);
    if (!n) { return ""; }
    std::string out;
    for (uint32_t s : tree.NodeSenses(n)) {
      if (!tree.IsWord(s)) { if (tree.IsKey(s)) { out += Sep(out, ", ") + std::string("[") + tree.Spell(s) + "]"; } continue; }
      out += Sep(out, ", ") + tree.Spell(s) + " (" + tree.langs[tree.senses[s].lang] + ")";
    }
    return out;
  }
  //Core concepts (Core.h) the dictionary loaded doesn't have: each "key" or "key P:parent"; empty when all resolve
  std::vector<std::string> MissingCore() { return coreset.Missing(); }
  //Reads and speaks lang from now on ("en", "fr", ...). PROBLEM: the grammar is English's in every language
  //(done: its grammar is Data/lang/<lang>'s where there is one: Lexicon::LoadLanguage; else the grammar stays)
  bool Language(const std::string& lang) {
    int lg = tree.LangId(lang);
    if (lg < 0) { return Fail(false, "too many languages"); }
    language = lg;
    if (lex.grammar != lang && !mirrored) { lex.LoadLanguage(dir, lang); }
    Retold();  //FOREIGN WORDS
    return true;
  }
  std::string Language() const { return tree.langs[language]; }
  /* Constructions (Construct.h): a form of the language spoken paired with a meaning, statement: il *falloir [v: action] =
     must(v(_)). Construct adds one until the language is loaded again (PROBLEM: not kept yet); Constructions lists them */
  bool Construct(const std::string& line) { err.clear(); return lex.cons.Add(line, err, mirrored); }
  std::vector<std::string> Constructions() const {
    std::vector<std::string> out;
    for (const Construction& c : lex.cons.all) { out.push_back(c.line); }
    return out;
  }
  //What concept ref is called in lang: its word there, else its key
  std::string Called(const std::string& ref, const std::string& lang) {
    uint32_t n = Concept(ref);
    int lg = tree.LangOf(lang);
    return n ? (lg < 0 ? tree.Name(n) : tree.Called(n, lg)) : "";
  }

  bool Canon(const std::string& ref) {
    uint32_t s = Sense(ref);
    return s && tree.MakeCanon(s, err);
  }
  /* Another parent for a concept (Tree.h LINKS): share says how many of it are one: "all" (IS-A: all knives are
     weapons), "some", "most", "none", or a range "0.2..0.5". Set again: changed */
  bool Link(const std::string& ref, const std::string& parent, const std::string& share = "all") {
    uint32_t n = Concept(ref), p = n ? Concept(parent) : 0;
    if (!p) { return false; }
    if (n == p || tree.IsAnc(n, p) || tree.Is(p, n)) { return Fail(false, tree.Name(n) + " is already under " + tree.Name(p) + ", or over it"); }
    Share sh;
    if (share == "all") { sh = ALL; }
    else if (share == "none") { sh = {0, 0}; }
    else if (!Share::Parse(share, sh)) {  //a quantifier word: its share property
      uint32_t q = Concept(share);
      const Prop* pr = q ? tree.PropOf(q, "share") : nullptr;
      if (!pr || !pr->range) { return Fail(false, "not a share: " + share); }
      sh = {(float)pr->lo, (float)pr->hi};
    }
    tree.SetLink(n, p, sh, GIVEN);
    return true;
  }
  bool Unlink(const std::string& ref, const std::string& parent) {
    uint32_t n = Concept(ref), p = n ? Concept(parent) : 0;
    if (!p) { return false; }
    return std::erase_if(tree.nodes[n].also, [&](const ::Link& l) { return l.parent == p; }) || Fail(false, tree.Name(n) + " has no link to " + tree.Name(p));
  }
  //A concept's slots, as the text form has them: "<behavior: biting(_) %0.01..0.99 ~0.6..1>"
  std::string Slots(const std::string& ref) {
    uint32_t n = Concept(ref);
    return n ? tree.SlotStr(n) : "";
  }
  //A concept's other parents, as the text form has them: " +weapon +tool%0.01..0.99~0.6..1"
  std::string Links(const std::string& ref) {
    uint32_t n = Concept(ref);
    return n ? tree.LinksStr(n) : "";
  }

  bool Move(const std::string& ref, const std::string& parent) {
    uint32_t n = Concept(ref), p = n ? Concept(parent) : 0;
    return n && p && tree.Move(n, p, err);
  }
  //Forget a sense (see TypeTree::Revoke). all: the concept and everything under it
  bool Revoke(const std::string& ref, bool all = false) {
    uint32_t s = Sense(ref);
    return s && tree.Revoke(s, all, err);
  }
  //What a concept's arguments should be: {"animal", "food|water", "_"}. Empty: inherit
  bool Expect(const std::string& ref, const std::vector<std::string>& slots) {
    uint32_t n = Concept(ref);
    return n && tree.SetExpect(n, slots, err);
  }
  //Topics a concept comes up with: {"baseball"}. Empty: none
  bool Relate(const std::string& ref, const std::vector<std::string>& topics) {
    uint32_t n = Concept(ref);
    return n && tree.SetRelated(n, topics, err);
  }

  /******************** SLOTS ***********************/
  /* What kinds say about themselves (Tree.h SLOTS). Declare: the kinds under ref have slot key ("purpose", need:
     each must fill it). Fill: ref's value for it, a meaning in text form ("GERUND(hitting(_, PLURAL(nail)))") */
  bool DeclareSlot(const std::string& ref, const std::string& key, bool need) {
    uint32_t n = Concept(ref), k = n ? Concept(key) : 0;
    if (!k) { return false; }
    tree.DeclareSlot(n, k, need);
    return true;
  }
  bool FillSlot(const std::string& ref, const std::string& key, const std::string& meaning) {
    uint32_t n = Concept(ref), k = n ? Concept(key) : 0;
    if (!k) { return false; }
    uint32_t t = ParseMeaning(meaning);
    if (!t) { return Fail(false, "not a meaning: " + meaning); }
    tree.FillSlot(n, k, t);
    return true;
  }
  //Values of a slot, own or inherited, as meaning terms
  std::vector<uint32_t> SlotValues(const std::string& ref, const std::string& key) {
    uint32_t n = Concept(ref), k = n ? Concept(key) : 0;
    return k ? tree.SlotVals(n, k) : std::vector<uint32_t>{};
  }

  /******************** PROPERTIES ***********************/
  //A concept's property, its own or inherited. nullptr if none (see Tree.h PROPERTIES)
  const Prop* GetProp(uint32_t n, const std::string& key) const { return n ? tree.PropOf(n, key) : nullptr; }
  const Prop* GetProp(const std::string& ref, const std::string& key) { return GetProp(Concept(ref), key); }
  bool Flag(uint32_t n, const std::string& key) const { return tree.Flag(n, key); }

  //"lasts 1h..2.5h..3.5h", "uses body mouth", "state". Ranges must fit inside the inherited one
  //Do words a and b mean the opposite (big, little)? By what their entries say
  bool Opposite(const std::string& a, const std::string& b) {
    for (uint32_t x : tree.SensesOf(a)) { for (uint32_t y : tree.SensesOf(b)) { if (World::Opposites(tree.senses[x].node, tree.senses[y].node)) { return true; } } }
    return false;
  }
  //Are they, and is anything that can be either one or the other (awake, asleep), not neither (hot, cold)? World.h OPPOSITES
  bool OneOrOther(const std::string& a, const std::string& b) {
    for (uint32_t x : tree.SensesOf(a)) { for (uint32_t y : tree.SensesOf(b)) { if (World::Opposed(tree.senses[x].node, tree.senses[y].node, true)) { return true; } } }
    return false;
  }
  bool SetProp(const std::string& ref, const std::string& text) {
    uint32_t n = Concept(ref);
    return n && tree.SetProp(n, text, err);
  }
  bool SetProp(uint32_t n, const std::string& key, const Prop& p) { err.clear(); return tree.SetProp(n, key, p, err); }
  //A range in base units (seconds, meters, kg); typ 0 = geometric mean of lo and hi
  bool SetRange(uint32_t n, const std::string& key, double lo, double hi, double typ = 0, char dim = 0) {
    Prop p;
    p.range = true;
    p.dim = dim;
    p.lo = lo;
    p.hi = hi;
    p.typ = typ ? typ : std::sqrt(std::max(0.0, lo * hi));
    if (!(lo <= p.typ && p.typ <= hi)) { return Fail(false, "range must go lo <= typical <= hi"); }
    return SetProp(n, key, p);
  }
  bool RemoveProp(const std::string& ref, const std::string& key) {
    uint32_t n = Concept(ref);
    return n && tree.RemoveProp(n, key, err);
  }
  //Learn from one sighting: a 4h game, a 70cm dog. Widens the range (and ancestors'), moves typical toward it
  bool Observe(uint32_t n, const std::string& key, double v) { err.clear(); return tree.LearnProp(n, key, v, err); }
  bool Observe(const std::string& ref, const std::string& key, double v) {
    uint32_t n = Concept(ref);
    return n && Observe(n, key, v);
  }
  //Same, with units: "4h", "70cm"
  bool Observe(const std::string& ref, const std::string& key, const std::string& qty) {
    double v;
    char dim;
    if (!ParseQty(qty, v, dim)) { return Fail(false, "not a quantity: " + qty); }
    return Observe(ref, key, v);
  }

  //Sets err from a result
  bool Fail(bool ok, const std::string& why) {
    err = ok ? "" : why;
    return ok;
  }
};
