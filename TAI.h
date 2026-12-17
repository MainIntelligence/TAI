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
#include "World.h"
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
  std::string dir = "Data";  //types.txt, dict.bin, irregular.txt
  std::string err;           //why the last call failed

  /******************** SETUP ***********************/
  //Loads types.txt, dict.bin and irregular.txt from a data directory
  bool Load(const std::string& data = "Data") {
    dir = data;
    std::stringstream cap;
    auto* old = std::cerr.rdbuf(cap.rdbuf());  //loaders log to std::cerr: keep it in err as well
    bool ok = lex.Load(dir);
    persona.Load(dir);  //this mind's traits (World.h PERSONALITY)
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
     PROBLEM: what it was told (episodes) isn't kept between sessions, only what it learned from them */
  std::string MindDir() const { return dir + "/mind"; }
  bool Remember() {
    std::error_code ec;
    std::filesystem::create_directories(MindDir(), ec);
    if (!tree.Save(MindDir() + "/dict.bin")) { return Fail(false, "can't write " + MindDir() + "/dict.bin"); }
    std::ofstream o(MindDir() + "/experience.txt");
    o << world.ExperienceStr();
    return Fail((bool)o, "can't write " + MindDir() + "/experience.txt");
  }
  bool Recall() {
    namespace fs = std::filesystem;
    std::error_code ec;
    std::string mine = MindDir() + "/dict.bin", base = dir + "/dict.bin";
    if (fs::exists(mine, ec)) {
      if (fs::last_write_time(base, ec) > fs::last_write_time(mine, ec)) { std::cerr << "the dictionary changed since this mind saved: starting from it\n"; }
      else if (!tree.Load(mine)) { return Fail(false, "can't read " + mine); }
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
  /* Misunderstood, it's told so: "when I said he was tall, I meant he was kind" (or "by ..., I meant ...", or "I meant
     ..." for the last thing they said). Each thing heard is journaled with the mind as it was before it (dictionary,
     situation, working context); a correction finds what they said (their latest words containing it), goes back
     to before it, and hears it again with what they meant, then everything heard after: whatever the misreading
     did (facts, conclusions, feelings, motives learned, kinds taught) is undone. It says I see.
     PROBLEM: a correction is recognized by its words, not parsed; only the last JOURNAL_MAX things heard can be
     corrected; its own thoughts since (inner speech) stay as they were */
  static constexpr int JOURNAL_MAX = 24;
  struct Heard1 { std::string who, text; bool learn; TypeTree tree; World world; Context context; };
  std::deque<Heard1> journal;
  std::string corrected;  //what it says having been corrected
  size_t replyFrom = 0;   //replies from here on are to what was said after the correction
  static std::string Lower0(std::string s) { for (char& c : s) { c = (char)std::tolower((unsigned char)c); } return s; }
  static std::string Trim0(std::string s) {
    while (!s.empty() && (std::isspace((unsigned char)s.back()) || s.back() == '.' || s.back() == '!' || s.back() == '"' || s.back() == '\'' || s.back() == ',')) { s.pop_back(); }
    size_t a = 0;
    while (a < s.size() && (std::isspace((unsigned char)s[a]) || s[a] == '"' || s[a] == '\'')) { a++; }
    return s.substr(a);
  }
  //Is text a correction? was: what they said ("" the last thing), meant: what they meant
  static bool Meant(const std::string& text, std::string& was, std::string& meant) {
    static const std::regex said(R"(^\s*(?:no,?\s*)?(?:when i said|by)\s+(.+?),?\s+i meant\s+(.+)$)", std::regex::icase);
    static const std::regex bare(R"(^\s*(?:no,?\s*)?i meant\s+(.+)$)", std::regex::icase);
    std::smatch m;
    if (std::regex_match(text, m, said)) { was = Trim0(m[1]); meant = Trim0(m[2]); return !was.empty() && !meant.empty(); }
    if (std::regex_match(text, m, bare)) { was = ""; meant = Trim0(m[1]); return !meant.empty(); }
    return false;
  }
  //Text heard from who a correction? Then it's done: back to before what they said, heard again as meant
  bool Corrected(const std::string& who, const std::string& text) {
    std::string was, meant;
    if (!Meant(text, was, meant)) { return false; }
    int at = -1;
    size_t pos = 0, len = 0;
    for (int i = (int)journal.size() - 1; i >= 0 && at < 0; i--) {
      if (journal[i].who != who) { continue; }
      std::string t = journal[i].text;
      if (was.empty()) {  //I meant ...: the last sentence they said
        size_t end = t.find_last_not_of(" \t\n.!?\"'");  //its last word, before the end marks
        if (end == std::string::npos) { continue; }
        size_t cut = t.find_last_of(".!?", end);
        pos = t.find_first_not_of(" \t\n\"'", cut == std::string::npos ? 0 : cut + 1);
        len = end + 1 - pos;
        at = i;
      } else if (size_t p = Lower0(t).find(Lower0(was)); p != std::string::npos) { pos = p; len = was.size(); at = i; }
    }
    if (at < 0) { corrected = "I don't remember you saying that."; replyFrom = world.replies.size(); return true; }
    std::vector<Heard1> after(journal.begin() + at + 1, journal.end());
    Heard1 e = journal[at];
    tree = e.tree;
    world = e.world;
    context = e.context;
    journal.resize(at);
    std::string fixed = e.text.substr(0, pos) + meant + e.text.substr(pos + len);
    Hear(e.who, fixed, e.learn);
    for (const Heard1& h : after) { Hear(h.who, h.text, h.learn); }
    corrected = "I see.";
    replyFrom = world.replies.size();
    return true;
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
    return Fail(wtypes.Load(dir + "/types.txt"), "can't load " + dir + "/types.txt");
  }
  bool LoadIrregular() { return Fail(lex.LoadIrregular(dir + "/irregular.txt"), "can't load " + dir + "/irregular.txt"); }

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
  std::vector<Reading> Understand(const std::string& text, bool learn = false, bool verbose = false) {
    std::vector<Reading> rs;
    /*for (const std::vector<std::string>& toks : Sentences(text)) {  //split at . ! ?
      if (curious) { for (int i = 0; i < toks.size(); i++) { if (!KnownWord(toks[i]) && (i == 0 || !std::isupper((unsigned char)toks[i][0]))) { LookUp(toks[i]); } } }
      rs.push_back(::Read(toks, verbose, learn));
      if (rs.back().full) { world.heard = rs.back().toks; world.Absorb(rs.back().terms[0]); NoteLetters(rs.back().terms[0]); }
    }*/
    Heard h = ::Hear(text);  //no sentence marks: the parse finds where each ends (Parser.h SEGMENTING)
    World::musing = [this]() { return Musing(); };  //what are you thinking about? (THINKING)
    World::math = [this](uint32_t t) { Math m(world); m.style = mathStyle; return m.Prove(t); };  //proofs (Math.h), said in mathStyle
    World::lookup = nullptr;  //reasoning looks words up only while reading (PREDICTION: hungry, a need to eat)
    if (curious) { World::lookup = [this](const std::string& w) { return LookUp(w); }; }
    if (curious) {  //look up first: unknown words would be read as guesses when finding the sentences
      std::vector<std::string> nouns;
      for (int i = 0; i < h.toks.size(); i++) {
        if ((KnownWord(h.toks[i]) && !Unlooked(h.toks[i])) || (i > 0 && std::isupper((unsigned char)h.toks[i][0]))) { continue; }
        if (Bare(h.toks, i) && wordnet.Proper(Lower(h.toks[i]))) {  //john: someone (the john: a kind), read as a name
          h.toks[i][0] = std::toupper((unsigned char)h.toks[i][0]);
          continue;
        }
        uint32_t n = LookUp(h.toks[i]);
        if (n && !defining && tree.Branch(n) == "noun") { nouns.push_back(h.toks[i]); }
      }
      for (const std::string& w : nouns) { ReadDefinition(w); }  //what a pig is, before the story goes on
    }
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
    while (!h.Done()) {  //one at a time: what one teaches, the next can use
      rs.push_back(::Read(h.Next(), verbose, learn));
      if (rs.back().full) { world.heard = rs.back().toks; world.Absorb(rs.back().terms[0]); NoteLetters(rs.back().terms[0]); }
    }
    return rs;
  }
  //Where the sentences of text end, found by the parse (no punctuation needed: speech has none): each one's words
  std::vector<std::string> Segment(const std::string& text) {
    std::vector<std::string> out;
    for (Heard h = ::Hear(text); !h.Done();) {
      std::string s;
      for (const std::string& w : h.Next()) { s += (s.empty() ? "" : " ") + w; }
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
    for (const Reading& r : Understand(text, learn, verbose)) { out += (out.empty() ? "" : "\n") + r.text; }
    return out;
  }

  /******************** LOOKING UP (WordNet.h) ***********************/
  /* A reader that meets a word it doesn't know can look it up. curious: Understand looks up each unknown word in
     WordNet first (a capital mid-sentence is a name: not looked up. PROBLEM: speech has no capitals).
     LookUp learns the word as its most common part of speech (by WordNet's tagged counts): a noun goes under the
     nearest of its hypernyms the tree knows, with the one-word hypernyms between (pig => swine => ungulate =>
     placental => mammal => vertebrate => chordate => animal); a verb likewise under a known verb, typed by its
     frames (somebody ----s something: transitive); adjectives and adverbs under their branch. Irregular forms come
     from WordNet's lists (Lexicon.h: built => build). Aspects (material, purpose) are slot keys, never parents.
     PROBLEM: the first (most used) sense only; homographs WordNet lists (bat: animal, club) aren't all learned */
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
  bool Unlooked(const std::string& tok) {
    std::string base = Lower(tok);
    if (looked.contains(base)) { return false; }
    bool any = false;
    for (const LexItem& li : lex.Lookup(tok)) {
      uint32_t s = Parser::HeadSense(li.term);
      if (!s) { continue; }
      if (!tree.nodes[tree.senses[s].node].props.contains("wordnet")) { return false; }  //made by hand
      any = true;
    }
    return any;
  }
  //Does the parser know tok (some reading that isn't a guess)?
  bool KnownWord(const std::string& tok) {
    if (std::isdigit((unsigned char)tok[0]) || tok == "?") { return true; }
    for (const LexItem& li : lex.Lookup(tok)) { if (TermStr(li.term).find('*') == std::string::npos) { return true; } }
    return false;
  }
  //Concepts word names in branch (noun, action, adjective, adverb)
  std::vector<uint32_t> InBranch(const std::string& word, const std::string& branch) {
    std::vector<uint32_t> out;
    for (uint32_t s : tree.SensesOf(word)) {
      uint32_t n = tree.senses[s].node;
      if (tree.Branch(n) != branch || tree.senses[s].types.empty()) { continue; }
      if (branch == "noun" && Concept("aspect") && tree.IsAnc(n, Concept("aspect"))) { continue; }  //material, purpose: slot keys
      out.push_back(n);
    }
    return out;
  }
  //A verb's types from its frames: transitive (8-11, 14-21: ----s something / somebody), intransitive (1-7)
  static std::string VerbTypes(const Synset& s) {
    bool trans = s.Frame(8, 11) || s.Frame(14, 21), intrans = s.Frame(1, 7) || s.frames.empty();
    return trans && intrans ? "action.trans, action.intrans" : trans ? "action.trans" : "action.intrans";
  }
  //Learns s (base: the word) under the nearest hypernym the tree knows in branch, with the one-word ones between
  uint32_t LearnSynset(const std::string& base, const Synset& s, const std::string& branch, float w = 1) {
    char pos = s.pos;
    std::vector<Synset> chain;  //nearest first
    uint32_t anchor = 0;
    Synset cur = s;
    static const std::set<std::string> top = {"entity", "physical_entity", "abstraction", "abstract_entity", "object", "physical_object", "whole", "unit"};
    for (int d = 0; d < 20 && !anchor && !cur.hypers.empty(); d++) {
      Synset h = wordnet.Read(cur.hypers[0], pos);
      if (std::ranges::any_of(h.words, [&](const std::string& w) { return top.contains(w); })) { break; }  //WordNet's top: the tree's thing
      for (const std::string& w : h.words) { if (uint32_t n = SameSense(w, h, branch)) { anchor = n; break; } }
      if (!anchor) { chain.push_back(h); }
      cur = h;
    }
    if (!anchor) { anchor = Concept(branch == "noun" ? "thing" : "action"); }
    uint32_t p = anchor;
    for (int i = (int)chain.size() - 1; i >= 0; i--) {
      auto w = std::ranges::find_if(chain[i].words, [&](const std::string& x) { return x.find('_') == std::string::npos && x.find('-') == std::string::npos && x != base; });
      if (w == chain[i].words.end()) { continue; }  //even-toed_ungulate: no one word for it, skipped
      std::string e;
      if (uint32_t n = tree.Define(*w, p, branch == "noun" ? "thing" : VerbTypes(chain[i]), e)) { p = n; Mark(n, chain[i]); }
    }
    err.clear();
    uint32_t n = tree.Define(base, p, Weighted(branch == "noun" ? "thing" : VerbTypes(s), w), err);
    if (n) { Mark(n, s); }
    return n;
  }
  /* Which WordNet sense a concept learned from it is: its own property wordnet n2083346 (part of speech, offset).
     Homographs stay apart: wolf goes under canine the animal (canid), not canine the tooth */
  static std::string SynsetId(const Synset& s) { return std::string(1, s.pos == 's' ? 'a' : s.pos) + std::to_string(s.off); }
  void Mark(uint32_t n, const Synset& s) { tree.nodes[n].props["wordnet"].words = {SynsetId(s)}; }
  //The concept word names in branch that is synset s: one learned as s, or one made by hand (no wordnet mark)
  uint32_t SameSense(const std::string& word, const Synset& s, const std::string& branch) {
    for (uint32_t n : InBranch(word, branch)) {
      auto it = tree.nodes[n].props.find("wordnet");
      if (it == tree.nodes[n].props.end() || it->second.Has(SynsetId(s))) { return n; }
    }
    return 0;
  }
  /* Learns word from WordNet (above), as its most common part of speech. Returns the new concept, 0 if WordNet
     doesn't have it or the tree knows it already as that */
  /* Every part of speech the word is used as (WordNet's tagged counts), most used first, each weighted by its
     share of use: pack (verb 5, noun 3), canine (noun and adjective, neither counted: both). One never seen in use
     when another was is left out (straw the verb). Returns the most used one's concept */
  uint32_t LookUp(const std::string& word) {
    std::string low = Lower(word);
    looked.insert(low);
    struct Part { Synset s; std::string base; int tagged = 0; };
    std::vector<Part> parts;
    int most = 0;
    for (char pos : {'n', 'v', 'a', 'r'}) {
      Part p;
      p.s = wordnet.First(low, pos, &p.base, &p.tagged);
      if (!p.s.off) { continue; }
      if (pos == 'n' && near) { p.s = Fitting(p.base, p.s); }
      parts.push_back(p);
      most = std::max(most, p.tagged);
    }
    std::ranges::stable_sort(parts, [](const Part& a, const Part& b) { return a.tagged > b.tagged; });
    uint32_t first = 0;
    for (int i = 0; i < parts.size(); i++) {
      if (i > 0 && parts[i].tagged == 0 && most > 0) { continue; }
      float w = (parts[i].tagged + 1.0f) / (most + 1.0f);  //+1: unseen isn't impossible
      uint32_t n = LearnPart(parts[i].base, parts[i].s, std::max(w, 0.2f));
      if (!first && i == 0) { first = n; }
    }
    return first;
  }
  //Learns one part of speech of a word (base form) from its first synset, at weight w among its others
  uint32_t LearnPart(const std::string& best, Synset pick, float w) {
    std::string branch = pick.pos == 'n' ? "noun" : pick.pos == 'v' ? "action" : pick.pos == 'r' ? "adverb" : "adjective";
    if (SameSense(best, pick, branch)) { return 0; }  //known as that
    if (pick.pos == 'v') {  //its frames from all its senses: blow (exhale) and blow (a house down)
      for (long o : wordnet.Offsets(best, 'v')) { for (int f : wordnet.Read(o, 'v').frames) { pick.frames.push_back(f); } }
    }
    if (pick.pos == 'n' || pick.pos == 'v') { return LearnSynset(best, pick, branch, w); }
    return Define(best, branch, Weighted(branch, w));
  }
  //action.trans, action.intrans at 0.5 => action.trans@0.5, action.intrans@0.5
  static std::string Weighted(const std::string& types, float w) {
    if (w >= 0.99f) { return types; }
    char buf[16];
    std::snprintf(buf, sizeof buf, "@%.2g", w);
    std::string out;
    for (const std::string& t : SplitTrim(types, ',')) { out += (out.empty() ? "" : ", ") + t + buf; }
    return out;
  }
  //What WordNet says word means (its most used sense's gloss), "" if it isn't there
  std::string Gloss(const std::string& word) { return wordnet.Gloss(Lower(word)); }
  //Correct WordNet (a line of Data/wordnet.fix: first beef n 2, gloss, link, unlink, result die v dead), kept; false if unread
  bool Correct(const std::string& line) { return wordnet.Correct(line); }
  //He or she: 'm', 'f', 0 for word as WordNet defines it (a name: John; a kind: queen)
  char SexOf(const std::string& word, bool name) { return wordnet.Sex(Lower(word), name); }

  /******************** READING DEFINITIONS (WordNet glosses) ***********************/
  /* A word looked up comes with what it means: its gloss, read as a sentence about its kind, believed as a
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

  /* The sense of a noun that fits near best: the one whose nearest known kind is an ancestor of near, the deepest
     such (a brother is a male: male the person, not male the animal, since brother is under person); else first */
  Synset Fitting(const std::string& base, const Synset& first) {
    Synset best = first;
    int depth = -1;
    std::vector<long> offs = wordnet.Offsets(base, 'n');
    for (int i = 0; i < offs.size() && i < 4; i++) {
      Synset s = wordnet.Read(offs[i], 'n');
      uint32_t a = AnchorOf(s, "noun");
      if (!a || !tree.IsAnc(near, a)) { continue; }
      int d = 0;
      for (uint32_t n = a; n; n = tree.nodes[n].parent) { d++; }
      if (d > depth) { depth = d; best = s; }
    }
    return best;
  }
  //The nearest of s's hypernyms the tree knows in branch (0: none), learning nothing
  uint32_t AnchorOf(const Synset& s, const std::string& branch) {
    Synset cur = s;
    for (int d = 0; d < 20 && !cur.hypers.empty(); d++) {
      Synset h = wordnet.Read(cur.hypers[0], s.pos);
      for (const std::string& w : h.words) { if (uint32_t n = SameSense(w, h, branch)) { return n; } }
      cur = h;
    }
    return 0;
  }

  //The sentence a noun's definition makes, "" if WordNet has no noun for word
  std::string Definition(const std::string& word) {
    std::string base;
    Synset s = wordnet.First(Lower(word), 'n', &base);
    return Definition(base, s);
  }
  //The sentence synset s's gloss makes about word base (its sense: a concept's own, by its wordnet mark)
  std::string Definition(const std::string& base, const Synset& s) {
    if (!s.off || base.find('_') != std::string::npos) { return ""; }
    std::string g = s.gloss.substr(0, s.gloss.find(';'));
    for (size_t a = g.find('('); a != std::string::npos; a = g.find('(')) {  //(of animals): asides
      size_t b = g.find(')', a);
      g.erase(a, b == std::string::npos ? std::string::npos : b - a + 1);
    }
    for (const char* x : {"e.g.", "etc.", "i.e."}) { for (size_t a = g.find(x); a != std::string::npos; a = g.find(x)) { g.erase(a, std::strlen(x)); } }
    std::string d;
    for (const std::string& w : SplitTrim(g, ' ')) { if (!w.empty()) { d += (d.empty() ? "" : " ") + w; } }
    if (d.empty()) { return ""; }
    for (const char* any : {"any of various ", "any of several ", "any of numerous ", "any of a number of ", "any of many ", "any of the ", "any of "}) {
      if (d.starts_with(any)) { return Speaker::Inflect(base, Speaker::PLURAL) + " are " + d.substr(std::strlen(any)); }
    }
    bool det = d.starts_with("a ") || d.starts_with("an ") || d.starts_with("the ");
    return Speaker::Article(base) + " " + base + " is " + (det ? "" : Speaker::Article(d) + " ") + d;
  }
  //Reads word's definition from WordNet (as said by it). false: none, or it didn't parse whole
  bool ReadDefinition(const std::string& word, std::string d = "") {
    if (d.empty()) { d = Definition(word); }
    if (d.empty()) { return false; }
    uint32_t src = Source("WordNet");
    world.ents[src].reference = true;  //no one a pronoun in the story could mean (World::Pronoun)
    if (world.ents[src].trust == TRUST_PERSON) { world.ents[src].trust = TRUST_REFERENCE; }
    defining++;
    uint32_t was = near;
    near = 0;
    for (uint32_t n : InBranch(Lower(word), "noun")) { near = n; }
    if (std::string base; wordnet.First(Lower(word), 'n', &base).off) { for (uint32_t n : InBranch(base, "noun")) { near = n; } }
    std::vector<Reading> rs = Hear("WordNet", d);
    if (std::getenv("TAI_DEF")) { for (const Reading& r : rs) { std::cerr << "  def " << word << ": " << r.text << "\n"; } }  //FOR TESTING
    near = was;
    defining--;
    return rs.size() == 1 && rs[0].full;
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
    if (Corrected(who, text)) { return {}; }  //when I said ..., I meant ... (CORRECTIONS)
    journal.push_back({who, text, learn, tree, world, context});  //what it was like before: to go back to if misunderstood
    if (journal.size() > JOURNAL_MAX) { journal.pop_front(); }
    uint32_t was = world.speaker;
    world.speaker = who.empty() ? SPEAKER : world.Named(MkSym(syms.Get(who + "*")));
    if (!world.ents[world.speaker].reference && world.speaker != SELF) { world.listener = world.speaker; }  //whoever spoke last is who it answers (World.h LISTENER), not WordNet
    std::vector<Reading> rs = Understand(text, learn);
    world.speaker = was;
    return rs;
  }
  //Text with speakers marked: "[John] the dog ran. [Mary] the dog didn't run." Unmarked text is the speaker's (@2)
  std::vector<Reading> Converse(const std::string& text, bool learn = false) {
    std::vector<Reading> out;
    std::string who;
    auto mark = [&](size_t from) {  //[John]: a name, letters only (not [a_{ij}], [1 2 | 3 4], [AB]: math)
      for (size_t o = text.find('[', from); o != std::string::npos; o = text.find('[', o + 1)) {
        size_t c = text.find(']', o);
        if (c == std::string::npos) { return std::string::npos; }
        std::string n = text.substr(o + 1, c - o - 1);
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
        for (Reading& r : Hear(who, part, learn)) { out.push_back(r); }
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
  void SetTrust(const std::string& who, Sure t) { world.ents[Source(who)].trust = t; }
  uint32_t Source(const std::string& who) { return who.empty() ? SPEAKER : who == "me" ? SELF : world.Named(MkSym(syms.Get(who + "*"))); }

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
    size_t from = world.replies.size();
    world.BeginTurn();  //what praise in this text is for: what was said since (World.h SHARING)
    //Converse(text);
    bool waiting = !world.wanted.empty();  //it asked something: a bare answer (a hammer, yes) is meant
    std::vector<Reading> rs = Converse(text);
    std::vector<std::string> out;
    if (!corrected.empty()) { out.push_back(corrected); corrected.clear(); from = replyFrom; }  //understood again (CORRECTIONS): what's said after it answered as usual
    for (const Reading& r : rs) {
      if (Meaningful(r, waiting)) { continue; }
      world.replies.resize(std::min(from, world.replies.size()));  //what came with it was likely misheard too: not answered
      return {NOT_UNDERSTOOD};
    }
    Wondered();  //why the story's acts were done, thought while reading (World.h OUTCOMES)
    for (size_t i = from; i < world.replies.size(); i++) {
      Speaker sp;
      bool ok;
      if (std::string q; World::IsQuoted(world.replies[i].second, q)) { out.push_back(q); continue; }  //a proof, said
      //out.push_back(sp.Say(world.replies[i].second, ok));
      out.push_back(sp.Say(world.Trim(world.replies[i].second), ok));  //as much as they want said (World.h LISTENER)
    }
    return out;
  }

  /* Acts asked why of while reading (World.h OUTCOMES: Anticipate), as inner speech: "Why did the wolf come to the first
     house? The wolf probably wanted to eat the first pig." (or only the question, when nothing it knows answers it) */
  size_t whysThought = 0;
  void Wondered() {
    for (; whysThought < world.whys.size(); whysThought++) {
      auto [act, answer] = world.whys[whysThought];
      std::vector<bool> said(world.ents.size(), true);
      uint32_t q = MkApp(World::Word("why", "adverb"), {MkApp(MkSym(syms.Get("QUESTION")), {world.Speakable(act, said)})});
      std::string s = SayTerm(q);
      auto ex = world.Explain(act);
      if (!ex.empty() && ex[0].second >= World::CLEAR_P) { s += " " + SayTerm(world.Speakable(World::Probably(ex[0].first->claim), said)); }
      else if (uint32_t u = world.Unclear(act, act)) { s += " " + Unend(SayTerm(World::Arg(u, 2))) + "."; }  //maybe this, maybe that
      Thinks(s, answer ? answer : act);
    }
  }
  /* Does a reading say something: a statement, question, command or interjection (yes), or a bare answer when this
     mind is waiting for one? "x is a number x(y+1)" segments as x + is a number x(y+1)?: x alone says nothing */
  static constexpr const char* NOT_UNDERSTOOD = "I don't understand what you're trying to say.";
  static bool Meaningful(const Reading& r, bool waiting) {
    if (r.terms.size() == 1 && World::Because(r.terms[0]) != r.terms[0]) { return true; }  //because he is kind: an answer to why (World.h MOTIVES)
    if (!r.full || r.terms.size() != 1) { return false; }
    uint32_t t = r.terms[0];
    if (Speaker::IsClause(t) || waiting || World::Praise(t)) { return true; }  //good job: praise (World.h SHARING)
    uint32_t h = World::T(t).k == TK::App ? World::Head(t) : t;
    std::string n = World::T(h).k == TK::Sym ? World::Name(h) : "";
    return n == "QUESTION" || n == "COMMAND" || Speaker::Branch(h) == "interjection" || Speaker::Branch(h) == "conjunction";
  }

  /* Its personality now (World.h PERSONALITY): each trait as "humor -0.7 (serious..funny)", in the situation it's in
     (math, story, help, talk) with what the listener asked */
  std::vector<std::string> Personality() const {
    std::vector<std::string> out;
    uint32_t p = World::Concept("personality");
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
    for (const auto& h : world.hyps) { if (std::ranges::find(acts, h.act) == acts.end()) { acts.push_back(h.act); } }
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
  /* Time passes without anything said (World.h FORGETTING): n moments, in which what isn't important or used fades;
     what fell under recall is forgotten (its episode; what it taught stays) */
  void Pass(int n) { world.Pass(n); FadeThoughts(); }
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
    uint32_t n = World::Concept(trait), p = World::Concept("personality");
    if (!n || !p || tree.nodes[n].parent != p) { return Fail(false, trait + " is not a personality trait"); }
    persona.base[trait] = std::clamp(v, -1.0, 1.0);
    return true;
  }

  /* How much whoever it talks to wants said (World.h LISTENER): 1 as told nothing, less after "you are pedantic",
     more after "you are vague"; what's optional (a proof's citations) is said by it */
  float Detail() const { return world.Detail(); }

  /* This mind's own opinions (World.h OPINIONS: what it predicted or chose while thinking), each said as sure as it
     is, with its confidence range: "The wolf was probably hungry. (0.42..1)" */
  std::vector<std::string> Opinions() {
    std::vector<std::string> out;
    for (const Fact* f : world.Opinions()) {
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
      macros += (macros.empty() ? "" : ", ") + n + ": ['\\\\operatorname{" + n + "}\\\\left\\\\{#1\\\\right\\\\}', 1]";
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
      if (f.Heard() || f.generic || f.why.empty()) { continue; }
      uint32_t t = f.sure.Believed() ? f.term : f.sure.Doubted() ? World::Denied(f.term) : f.reasoned > 0 ? World::Probably(f.term) : 0;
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
      while (nm.ends_with("*")) { nm.pop_back(); }
      if (!nm.empty() && Lower(nm) == Lower(what)) { ok = world.MeasureRef(id, scale, r); }
    }
    if (!ok) { for (uint32_t n : InBranch(Lower(what), "noun")) { ok = World::Measure(n, scale, r); } }
    if (!ok) { return ""; }
    return QtyStr(r.lo, r.dim) + ".." + QtyStr(r.typ, r.dim) + ".." + QtyStr(r.hi, r.dim);
  }
  /* Goals held (World.h GOALS), as said, with how each turned out so far: "The wolf wanted to eat the first pig.
     (open)", met or failed. who: a referent's name or kind (wolf), "" for everyone's */
  std::vector<std::string> Goals(const std::string& who = "") {
    std::vector<std::string> out;
    std::vector<bool> said(world.ents.size(), true);
    for (const World::Goal& g : world.Goals()) {
      const Entity& e = world.ents[g.owner];
      std::string nm = e.name ? World::Name(e.name) : e.kind ? tree.Name(e.kind) : "";
      while (nm.ends_with("*")) { nm.pop_back(); }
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
  void Forget() { World old; if (recalled) { old = world; } context.Clear(); world.Clear(); KeepExperience(old); journal.clear(); branches.clear(); thoughts.clear(); thoughtTerms.clear(); thoughtAt.clear(); whysThought = 0; said.clear(); asking.clear(); thought.clear(); sumLook.clear(); letterKinds.clear(); }  //sums read: Math.h SUMS; letters told: Notation.h LETTER KINDS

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
  std::string Thinks(const std::string& s, uint32_t t = 0) { thoughts.push_back(s); thoughtTerms.push_back(t); thoughtAt.push_back(world.now); return s; }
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
        bool phrase = World::RefId(np) || World::T(np).k == TK::App;  //the wolf, a zorp: not a name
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
      if (nm && u == nm) { return World::Word("you", "pronoun"); }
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
      return (n && tree.Branch(n) == "noun") || (!nm.empty() && nm.back() == '*' && std::isupper((unsigned char)nm[0])) ? t : 0;
    }
    if (x.args.size() == 2 && World::BranchOf(x.args[0]) == "determiner") { return t; }  //the wolf, a zorp
    for (size_t i = 1; i < x.args.size(); i++) { if (uint32_t r = Topic(x.args[i])) { return r; } }
    return 0;
  }
  std::string SayTerm(uint32_t t) { Speaker sp; bool ok; return sp.Say(t, ok); }
  //One step of thought: what was thought (or said to someone), "" if there's nothing to do
  std::string Step() {
    world.Pass();  //a moment of thought: memories fade (World.h FORGETTING)
    FadeThoughts();
    if (!branches.empty()) {  //a question: answered
      Branch b = branches.back();
      branches.pop_back();
      std::string out;
      for (const std::string& r : Reply(b.question)) { out += (out.empty() ? "" : " ") + r; }
      return Thinks(out.empty() ? "I do not know." : out);
    }
    //The root goals in turn: help first, unless praise has made learning weigh more (World.h SHARING: goalWeight)
    bool learnFirst = world.goalWeight[ROOTS[0]] > world.goalWeight[ROOTS[1]];
    if (learnFirst) { if (std::string k = Learn(); !k.empty()) { return k; } }
    if (std::string h = Help(); !h.empty()) { return h; }
    if (!learnFirst) { if (std::string k = Learn(); !k.empty()) { return k; } }
    return Explore();
  }
  //Help: the one talking with a need, chosen for (CHOOSING); "" if none
  std::string Help() {
    for (int id = FIRST_THING - 1; id < world.ents.size(); id++) {  //help: the one talking (@2) with a need
      if (id < SPEAKER || id == SELF) { continue; }
      for (const Fact& f : world.facts) {
        if (!f.sure.Believed() || World::Name(World::Head(f.term)) != "PRESENT" || f.generic) { continue; }
        uint32_t c = World::Arg(f.term, 1);
        if (tree.Name(World::NodeOf(World::Head(c))) != "being" || World::Arity(c) != 2 || World::RefId(World::Arg(c, 1)) != id) { continue; }
        if (World::AimsOf(World::Arg(c, 2)).empty() || !thought.insert("need " + TermStr(f.term)).second) { continue; }
        uint32_t q = MkApp(MkSym(syms.Get("QUESTION")), {MkApp(World::Word("should", ""), {MkApp(World::Word("doing", "action"), {World::Ref(id), World::Word("what", "")})})});
        if (uint32_t r = world.ShouldQ(q); r && r != World::DontKnow()) { return Tells(SayTerm(r), r, ROOTS[1]); }  //advice: said to them
      }
    }
    return "";
  }
  //Learn: what it wonders (asked, if worth it) and what it concluded (told, if they'd want it); "" if nothing
  std::string Learn() {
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
      if (!thought.insert("ask " + s).second) { continue; }
      //if (std::string a = SelfAnswer(s); !a.empty()) { return Thinks(a, 0); }  //easy: no one need be asked
      if (!world.hard.contains(qs[i])) { if (std::string a = SelfAnswer(s); !a.empty()) { return Thinks(a, 0); } }  //easy: no one need be asked (a guess isn't easy)
      if (world.Worth("ask " + s, ws[i])) { asking.push_back(s); return Tells(s, qs[i], ROOTS[0]); }
      return Thinks(s, qs[i]);  //wondered, not asked: not worth their while
    }
    std::vector<bool> said1(world.ents.size(), true);
    for (const Fact& f : world.facts) {  //conclusions they'd want to hear, told (World.h SHARING)
      if (f.Heard() || f.generic || f.why.empty()) { continue; }
      uint32_t t = f.sure.Believed() ? f.term : f.sure.Doubted() ? World::Denied(f.term) : f.reasoned > 0 ? World::Probably(f.term) : 0;
      if (!t || world.TheirOwn(f.term)) { continue; }
      //if (!t || world.TheirOwn(f.term) || world.Offends(f.term)) { continue; }
      uint32_t sp = world.Tactful(world.Speakable(t, said1));  //withheld, softened or plain (World.h PERSONALITY)
      if (!sp) { continue; }
      std::string s = SayTerm(sp);
      if (!thought.insert("tell " + s).second) { continue; }
      float sure = f.sure.Believed() || f.sure.Doubted() ? 1.0f : 0.7f;
      if (world.Worth("tell " + s, world.Interest(f) * sure)) { return Tells(s, f.term, ROOTS[0]); }
    }
    return "";
  }
  //Explore: how stories turned out, definitions of kinds met on the way up; "" if nothing
  std::string Explore() {
    for (int id = FIRST_THING; id < world.ents.size(); id++) {  //how the stories turned out
      if (!world.ents[id].kind || !thought.insert("predict " + std::to_string(id)).second) { continue; }
      if (uint32_t r = world.Predict(id)) { return Thinks("I think " + Lower1(SayTerm(r)), r); }
    }
    std::vector<uint32_t> near;  //kinds met only on the way up: those above what was told of first (canine, with wolf)
    for (int id = FIRST_THING; id < world.ents.size(); id++) {
      if (!world.ents[id].kind || world.ents[id].hidden) { continue; }
      for (uint32_t a : tree.Lineage(world.ents[id].kind)) { if (std::ranges::find(near, a) == near.end()) { near.push_back(a); } }
    }
    for (uint32_t n = 1; n < tree.nodes.size(); n++) { if (std::ranges::find(near, n) == near.end()) { near.push_back(n); } }
    for (uint32_t n : near) {
      const Node& nd = tree.nodes[n];
      auto mark = nd.props.find("wordnet");
      if (!nd.live || tree.Branch(n) != "noun" || mark == nd.props.end() || mark->second.words.empty()) { continue; }
      std::string w = tree.Name(n);
      if (looked.contains(w) || !thought.insert("define " + w).second) { continue; }
      looked.insert(w);
      const std::string& id = mark->second.words[0];  //n02083346: the sense it was learned as
      std::string d = id.size() > 1 && id[0] == 'n' ? Definition(w, wordnet.Read(std::atol(id.c_str() + 1), 'n')) : "";
      if (d.empty() || !ReadDefinition(w, d)) { continue; }
      return Thinks("I looked up " + Speaker::Article(w) + " " + w + ": " + d + ".", World::AKind(n));
    }
    return "";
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
      out += (out.empty() ? "" : " ") + (World::IsQuoted(world.replies[i].second, q2) ? q2 : sp.Say(world.replies[i].second, ok));
    }
    world.replies.resize(from);
    return out;
  }
  static std::string Lower1(std::string s) { if (!s.empty() && !(s.size() > 1 && s[0] == 'I' && s[1] == ' ')) { s[0] = std::tolower((unsigned char)s[0]); } return s; }

  /******************** SPEAKING ***********************/
  /* Meaning => canonical text (Speak.h): the shortest wording that reads back, in the current context, to the same
     meaning. exact: false if no wording tried did (the fullest one is returned) */
  std::string Say(uint32_t term, bool* exact = nullptr) {
    Speaker sp;
    bool ok;
    std::string s = sp.Say(term, ok);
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
        if (!ok) { all = false; why += (why.empty() ? "" : "; ") + err; }
      } else {
        Speaker sp;
        for (uint32_t t : r.terms) { s += (s.empty() ? "?? " : " | ") + sp.Piece(t); }
        all = false;
        why += (why.empty() ? "" : "; ") + std::string("not a full parse: ") + r.text;
      }
      out += (out.empty() ? "" : " ") + s;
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
