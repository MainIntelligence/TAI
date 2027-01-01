#pragma once
#include <functional>
#include <map>
#include <set>
#include <string>
#include <vector>
#include "Parser.h"

/******************** SPEAKING ***********************/
/* Meaning => canonical text: the one way the system says a meaning, however it was first said.
     we walked for a couple of hours  =>  We walked for a couple of hours.
     to whom did you talk             =>  Who did you talk to?
     the apple which you ate          =>  the apple that you ate
   Canonical text is
     minimal       the shortest wording tried that means the same thing (that is dropped when it isn't needed)
     unambiguous   it reads back, in the current context, to exactly the meaning given (a round trip through
                   the parser), so neither the system nor a listener can take it another way
   Fixed choices: active voice unless the doer is unknown (she was loved), no pied-piping (the man whose dog ran, not
   the man the dog of whom ran; who did you talk to, not to whom did you talk), canonical words (afterwards => then, whom => who, what sort of => what kind of),
   numbers up to ten in words and larger ones in digits, time adverbs (then, later, meanwhile) first.
   Candidates differ in the optional words (complementizer that, relative that); each is parsed back and the shortest
   whose meaning matches wins. If none matches, the fullest one is given and exact is false.
   Those are the choices with no flavor wanted; a flavor (Flavor.h) makes them where it marks them (Speaker FLAVOR:
   the ball was hit by the dog, to whom did you talk, I saw 5-10 dogs), and Extract reads a sentence's flavor back as
   the fewest marks that make Say give just its words */

//Meaning in a normal form, for comparing two meanings: synonyms => their concept's name sense, number words =>
//their value (two => 2), relative words => that, and tense, modal and negation tags moved out past modifiers:
//to(PAST(talk(I)), him) => PAST(to(talk(I), him)), the form "I talked to him" also gets when read other ways
inline uint32_t CanonTerm(uint32_t t);
inline uint32_t Existential(uint32_t t);

struct Speaker {
  /* Candidate choices: THAT the complementizer, REL the relative that, POSS the X of Y said as Y's X (shorter),
     VOICE a known doer said with by (the ball was hit by the dog): only when no active wording reads back, SHIFT the
     recipient first (gave Mary a book: shorter than to Mary, unless it doesn't read back: gave it to Mary) */
  enum : int { THAT = 1, REL = 2, POSS = 4, VOICE = 8, SHIFT = 16 };
  static constexpr int OPTS = 32;  //every combination
                                               //(the man the dog of whom ran: only when stranding doesn't read back)
  int opt = THAT | REL;
  uint32_t gap = 0;                  //the term a relative clause or question leaves out (said elsewhere or not at all)

  /******************** FLAVOR ***********************/
  /* How it's to be said (Flavor.h): the marks wanted, by the term they're on (key 0: the whole utterance), set by Say
     from a flavor's paths. Each choice Speak can make asks Marked where it makes it (only where the choice would
     change what's said), so Extract can find which choices a sentence made:
       own-word      a symbol said as its own sense, not its concept's word (afterwards, what sort of, which)
       that-said     a sentence argument with that (Complement)
       contracted    not joined to the word before (doesn't)
       uninverted    a yes-no question by the rise alone (you love me?)
       demoted       (pragmatic) a doer said with by, the clause passive (the ball was hit by the dog)
       spelled / digits / dashed   a number in words / digits / a range with a dash (NumText)
       of-phrase     the x of y kept (not y's x)
       early-adverb  a modifier before the verb (she is happily zorping)
       floated       a quantifier after what it counts (the dogs all ran)
       piped         a preposition's phrase moved with the question or relative word (to whom did you talk, the
                     house in which I lived, the cover of which book did you read, the man the dog of whom ran)
       to-phrase     the recipient kept after, with to (gave a book to Mary), where SHIFT would put it first
       early-particle  a particle before the object (took down the book)
       stand-in      what a thing's air, contents ... are like said of it (the night was cold; Parser.h STANDING FOR)
       number-run    numbers one after another for either (one thousand two thousand dogs: or(1000(...), 2000(...)))
     Speak makes only the form choices the language has (grammar.txt form-choices); pragmatic marks are any language's
     PROBLEM: marks are found by term, so a part said twice (the(dog) in the dog that ate) shares them */
  static inline std::map<uint32_t, std::vector<uint32_t>> marked;
  static inline std::vector<std::pair<uint32_t, uint32_t>>* probe = nullptr;  //Extract: the choices asked about
  //Is feature feat (a flavor concept) wanted on term t (0: the whole utterance)? Recorded as a choice point when probing
  static bool Marked(uint32_t t, uint32_t feat) {
    if (!feat) { return false; }
    if (lex.InRole("always", tree.Name(feat))) { return true; }  //no other way in this language (grammar.txt always)
    if (CORE(form_flavor) && tree.IsAnc(feat, CORE(form_flavor)) && !lex.InRole("form-choices", tree.Name(feat))) { return false; }  //not a choice this language has
    if (probe && std::ranges::find(*probe, std::pair{t, feat}) == probe->end()) { probe->push_back({t, feat}); }
    auto it = marked.find(t);
    return it != marked.end() && IsIn(feat, it->second);
  }
  //A flavor's marks by the terms of t they're on (a mark on all of it: on 0 and on t)
  static std::map<uint32_t, std::vector<uint32_t>> Resolve(uint32_t t, const Flavor& fl) {
    std::map<uint32_t, std::vector<uint32_t>> out;
    for (const Mark& m : fl.marks) {
      uint32_t f = m.val ? m.val : m.feat;  //indirect:asked: the way is the choice Speak makes (SPEECH ACTS)
      if (m.at.empty()) { out[0].push_back(f); out[t].push_back(f); continue; }
      if (uint32_t x = At(t, m.at)) { out[x].push_back(f); }
    }
    return out;
  }
  const Context* ctx = &context;     //the context the round trip is read in

  /******************** TERMS ***********************/
  static Term T(uint32_t t) { return terms.Get(t); }
  static bool IsTag(uint32_t t, const char* tag) { Term x = T(t); return x.k == TK::Sym && !x.s && syms.Name(x.v) == tag; }
  static bool IsGap(uint32_t t) { Term x = T(t); return x.k == TK::Sym && x.v == SYM_GAP; }
  static uint32_t Head(uint32_t t) { Term x = T(t); return x.k == TK::App ? x.args[0] : t; }
  static uint32_t Arg(uint32_t t, int i) { Term x = T(t); return x.k == TK::App && i + 1 < x.args.size() ? x.args[i + 1] : 0; }
  static int Arity(uint32_t t) { Term x = T(t); return x.k == TK::App ? x.args.size() - 1 : 0; }
  static uint32_t Sense(uint32_t t) { Term x = T(t); return x.k == TK::Sym ? x.s : 0; }
  static uint32_t NodeOf(uint32_t t) { uint32_t s = Sense(t); return s ? tree.senses[s].node : 0; }
  static std::string Branch(uint32_t t) { uint32_t n = NodeOf(t); return n ? tree.Branch(n) : ""; }
  static uint32_t BranchNode(uint32_t t) { uint32_t n = NodeOf(t); return n ? tree.BranchNode(n) : 0; }  //compared with CORE(noun) (Core.h)
  static bool Flag(uint32_t t, const char* f) { uint32_t n = NodeOf(t); return n && tree.Flag(n, f); }

  //The sense has a type whose name starts with prefix (action.objbare, wh, relative)
  static bool HasType(uint32_t t, const std::string& prefix) {
    uint32_t s = Sense(t);
    if (!s) { return false; }
    for (uint32_t x : tree.NodeSenses(tree.senses[s].node)) {
      for (auto [ti, w] : tree.senses[x].types) { if (wtypes.types[ti].name.starts_with(prefix)) { return true; } }
    }
    return false;
  }
  static bool IsClass(uint32_t t, const std::string& cls) {
    uint32_t s = Sense(t);
    if (!s) { return false; }
    for (auto [ti, w] : tree.senses[s].types) { if (wtypes.types[ti].cls == cls) { return true; } }
    return false;
  }

  //A number or ordinal token: 419, 2..3, 21st
  static bool IsNumber(uint32_t t) {
    Term x = T(t);
    if (x.k != TK::Sym || x.s) { return false; }
    Amount a;
    return AmountToken(syms.Name(x.v), a) || lex.OrdinalOf(syms.Name(x.v)) >= 0;
  }

  static bool ClauseTag(uint32_t t) {
    for (const char* g : {"PAST", "PRESENT", "FUTURE", "PERFECT", "PROGRESSIVE", "PROSPECTIVE", "QUESTION", "COMMAND"}) { if (IsTag(t, g)) { return true; } }
    return false;
  }

  //A complete noun phrase, as a guessed verb's argument: a pronoun, a name, a determiner phrase (not a bare noun:
  //net*(profit*) is a describing word on a thing)
  static bool FullNP(uint32_t t) {
    Term x = T(t);
    if (x.k == TK::Sym) {
      if (x.s) { return BranchNode(t) == CORE(pronoun); }
      std::string w = syms.Name(x.v);
      return IsNumber(t) || (!w.empty() && std::isupper((unsigned char)w[0]));
    }
    uint32_t h = Head(t);
    return IsTag(h, "PLURAL") || IsTag(h, "POSSESSIVE") || IsTag(h, "GERUND") || (BranchNode(h) == CORE(determiner) && Arity(t) == 1) ||
           IsClass(h, "relative") || IsNumber(h) || (Sense(h) && BranchNode(h) == CORE(conjunction));
  }

  //of(the(x), y): the x of y, the same as y's x
  static bool OfThe(uint32_t t) {
    Term x = T(t);
    if (x.k != TK::App || x.args.size() != 3 || NodeOf(x.args[0]) != CORE(of) || BranchNode(x.args[0]) != CORE(preposition)) { return false; }
    uint32_t a = x.args[1];
    if (!(Arity(a) == 1 && Sense(Head(a)) && NodeOf(Head(a)) == CORE(the) && !IsClause(x.args[2]) && IsNP(x.args[2]))) { return false; }
    uint32_t y = x.args[2];  //a bare noun isn't an owner: the house of bricks (what it's made of), not the bricks' house
    if (Postmodified(y)) { return false; }  //the cover of the book she wrote, not the book she wrote's cover
    //if (JustAWord(y)) { return false; }  //the house of straw: of the stuff, not of someone called Straw
    //return !(IsApp(y) && IsTag(Head(y), "PLURAL")) && !(T(y).k == TK::Sym && BranchNode(y) == CORE(noun));
    const OfY o = AsOf(y);
    if (!o.owns) { return false; }
    const uint32_t w = OfWhat(KindSaid(Arg(a, 0)), o);  //the picture of John: what it shows, not whose it is
    return !w || w == CORE(ownership);
  }
  /******************** WHAT'S WONDERED ***********************/
  /* Of one thing we wonder some things before others: of a box what's in it, of a house whose it is, then what it's made of (that there's
     furniture in it goes without saying), of a story what it's about. x of y tells the first of these that y can be and that isn't known
     already: a box of wood has wood in it, a house of wood is made of it, my house of brick is made of brick, being mine already. The order is
     the dictionary's (wonders, on thing and on what differs from it: aspects), changed by what's known of the kind:
       what it's for goes first (serves: anything told to be for holding things is wondered of for what's in it)
       what y would only say again is said of nothing (all windows are made of glass: a window of glass), so it's looked for last
       what people ask and tell of a kind moves up (heardWondered: World.h WHAT'S ASKED OF A KIND), the order it began with counting as if
         each place in it had been heard of ORDER_W times more than the next */
  static constexpr int ORDER_W = 2;
  static inline std::function<int(uint32_t, uint32_t)> heardWondered;  //how many of kind k aspect a was asked or told of
  static std::vector<uint32_t> Wondered(uint32_t k) {
    std::vector<uint32_t> out;
    const Prop* p = tree.PropOf(k ? k : CORE(thing), "wonders");
    if (!p) { p = tree.PropOf(CORE(thing), "wonders"); }
    std::string err;
    for (const std::string& w : p ? p->words : std::vector<std::string>{}) { if (const uint32_t n = tree.Find(w, err)) { out.push_back(n); } }
    std::ranges::stable_partition(out, [&](uint32_t a) { return Serves(k, a); });
    if (!k || !heardWondered) { return out; }
    std::vector<std::pair<int, uint32_t>> by;
    for (size_t i = 0; i < out.size(); i++) { by.push_back({ORDER_W * (int)(out.size() - i) + heardWondered(k, out[i]), out[i]}); }
    std::ranges::stable_sort(by, std::greater<>{}, &std::pair<int, uint32_t>::first);
    for (size_t i = 0; i < out.size(); i++) { out[i] = by[i].second; }
    return out;
  }
  //Is k for something that aspect a is what matters of: holding things, what's in it?
  static bool Serves(uint32_t k, uint32_t a) {
    const Prop* p = k ? tree.PropOf(a, "serves") : nullptr;
    std::string err;
    return p && std::ranges::any_of(tree.SlotEntries(k, CORE(purpose)), [&](const SlotEntry& s) {
      uint32_t v = s.val;
      while (IsApp(v) && IsTagHead(Head(v)) && Arity(v) == 1) { v = Arg(v, 0); }
      const uint32_t does = IsApp(v) ? NodeOf(Head(v)) : 0;
      return does && std::ranges::any_of(p->words, [&](const std::string& w) { const uint32_t n = tree.Find(w, err); return n && tree.Is(does, n); });
    });
  }
  static bool IsTagHead(uint32_t h) { const Term x = T(h); return x.k == TK::Sym && !x.s; }
  //y, as what x is said to be of
  struct OfY {
    uint32_t n = 0;     //its kind, 0 not known
    bool owns = false;  //it may be someone, or something with x as its own
    bool one = false;   //it's one in particular: the cat, John
    bool many = false;
  };
  static OfY AsOf(uint32_t y) {
    OfY o;
    const bool many = IsApp(y) && IsTag(Head(y), "PLURAL"), bare = T(y).k == TK::Sym && BranchNode(y) == CORE(noun);
    o.owns = !many && !bare && !JustAWord(y);
    o.one = (T(y).k == TK::Sym && o.owns) || (IsApp(y) && (IsTag(Head(y), "POSSESSIVE") || NodeOf(Head(y)) == CORE(the) || (NodeOf(Head(y)) && tree.PropOf(NodeOf(Head(y)), "owner"))));
    while (IsApp(y) && (Arity(y) == 1 || IsTag(Head(y), "POSSESSIVE"))) { o.many |= IsTag(Head(y), "PLURAL"); y = Arg(y, Arity(y) - 1); }
    o.n = T(y).k == TK::Sym && IsNoun(NodeOf(y)) ? NodeOf(y) : 0;
    return o;
  }
  //The kind a noun phrase names: my(old(house))
  static uint32_t KindSaid(uint32_t t) { while (IsApp(t) && Arity(t) == 1) { t = Arg(t, 0); } return T(t).k == TK::Sym && IsNoun(NodeOf(t)) ? NodeOf(t) : 0; }
  static bool Alive(uint32_t k) { return k && (tree.Is(k, CORE(person)) || tree.Is(k, CORE(animal))); }
  static bool IsStuff(uint32_t n) { return IsNoun(n) && (tree.PropOf(n, "mass") || tree.Is(n, CORE(material)) || tree.Is(n, CORE(substance))) && !tree.Is(n, CORE(animal)); }
  //Can y be aspect a of a k: what it's made of, what's in it?
  static bool CanBeOf(uint32_t a, uint32_t k, const OfY& y) {
    if (a == CORE(ownership)) { return y.owns; }
    if (a == CORE(theme)) { return true; }
    if (Alive(k) || (k && tree.Outside(k, CORE(physical_thing)))) { return false; }  //the king of dogs, the color of straw
    if (a == CORE(material)) { return !y.one && (!y.n || (IsStuff(y.n) ? !tree.Is(y.n, CORE(liquid)) : k && y.many && tree.Is(y.n, CORE(physical_thing)) && !tree.Is(y.n, CORE(animal)))); }  //a wall of books; no glass is made of water
    if (a == CORE(contents)) { return k && (y.n ? (IsStuff(y.n) || tree.Is(y.n, CORE(physical_thing))) && !(y.one && Alive(y.n)) : !y.one); }  //the box of the girl: hers
    return false;
  }
  //Does everyone know it of all of kind k: windows are made of glass?
  static bool GoesWithoutSaying(uint32_t k, uint32_t a, const OfY& y) {
    return k && y.n && std::ranges::any_of(tree.SlotEntries(k, a), [&](const SlotEntry& s) { return s.share.lo >= TypeTree::DEFAULT_LO && KindSaid(s.val) && tree.Is(y.n, KindSaid(s.val)); });
  }
  //What y says of the k it's of (an aspect), had being known already; 0 nothing it can be
  static uint32_t OfWhat(uint32_t k, const OfY& y, const std::vector<uint32_t>& had = {}) {
    uint32_t known = 0;
    for (uint32_t a : Wondered(k)) {
      if (IsIn(a, had) || !CanBeOf(a, k, y)) { continue; }
      if (!GoesWithoutSaying(k, a, y)) { return a; }
      if (!known) { known = a; }
    }
    return known;
  }
  /* Is y a word not known, with nothing that makes it someone's name: no capital, and not a first name anyone has (names.txt)? Hardly
     anyone is called Straw, so after of it's what a thing is made of, holds or is about. Someone met by that name is World's to know */
  static bool JustAWord(uint32_t y) {
    const Term x = T(y);
    std::string w = x.k == TK::Sym && !x.s ? syms.Name(x.v) : "";
    if (!w.ends_with("*")) { return false; }
    Unstar(w);
    return w.size() > 1 && std::ranges::all_of(w, [](unsigned char c) { return c >= 0x80 || std::islower(c) || c == '-'; }) && !lex.NameSex(w);
  }
  //Does a noun phrase end in what's said after its noun: a relative (the book she wrote) or a phrase (the dog in the house)?
  static bool Postmodified(uint32_t t) {
    Term x = T(t);
    if (x.k == TK::Sym && IsMention(syms.Name(x.v))) { return true; }  //the opposite of “big”
    if (x.k != TK::App) { return false; }
    uint32_t h = x.args[0];
    if (x.args.size() == 3 && (IsClass(h, "relative") || BranchNode(h) == CORE(preposition))) { return true; }
    return false;
  }

  //A noun phrase: a pronoun, a name, a determiner phrase, a plural
  static bool IsNP(uint32_t t) {
    Term x = T(t);
    if (x.k == TK::Sym) { return x.s ? BranchNode(t) == CORE(pronoun) || BranchNode(t) == CORE(noun) : !x.s; }
    uint32_t h = Head(t);
    return IsTag(h, "PLURAL") || IsTag(h, "POSSESSIVE") || IsTag(h, "GERUND") || BranchNode(h) == CORE(determiner) || IsClass(h, "relative");
  }

  //Longer, said of a doing: COMPARATIVE(long)
  static bool HowMuchSo(uint32_t h) { return IsApp(h) && T(h).args.size() == 2 && IsTag(Head(h), "COMPARATIVE"); }
  //Something with a verb: a tagged clause, a verb (or modal) applied to its arguments, a modifier on one
  static bool IsClause(uint32_t t) {
    Term x = T(t);
    if (x.k != TK::App) { return false; }
    uint32_t h = x.args[0];
    if (ClauseTag(h)) { return true; }
    std::string b = Branch(h);
    if (b == "action") { return true; }
    if ((b == "adverb" || b == "preposition" || b == "conjunction" || b == "interjection") && x.args.size() >= 2) { return IsClause(x.args[1]); }
    if (b == "noun" && x.args.size() == 2 && HasType(x.args[0], "adverb")) { return IsClause(x.args[1]); }  //the bears came home
    if (HowMuchSo(h)) { return x.args.size() == 2 && IsClause(x.args[1]); }  //slept longer
    if (!Sense(h) && T(h).k == TK::Sym && syms.Name(T(h).v).starts_with("=") && syms.Name(T(h).v).size() > 1) { return true; }  //il faut (CONSTRUCTIONS)
    if (!Sense(h) && T(h).k == TK::Sym && !IsTag(h, "PLURAL") && !IsTag(h, "POSSESSIVE") && !IsTag(h, "GERUND") && !IsTag(h, "APPOS") && !IsNumber(h)) {
      if (x.args.size() == 2 && IsClause(x.args[1])) { return true; }  //a guessed adverb on a clause: happily*(zorp*(she))
      return x.args.size() >= 3 || (x.args.size() == 2 && FullNP(x.args[1]));  //a guessed verb: chuck*(a(woodchuck*), wood*)
    }
    return false;
  }

  /******************** WORDS ***********************/
  //A verb concept's spelling: its first sense used as a verb (loving => love)
  static std::string VerbLemma(uint32_t n) {
    for (uint32_t s : tree.NodeSenses(n)) {
      if (tree.senses[s].lang != language) { continue; }  //the language spoken (Tree.h LANGUAGES)
      for (auto [ti, w] : tree.senses[s].types) {
        const std::string& c = wtypes.types[ti].cls;
        if (c == "action" || c == "aux" || c == "modal") { return Lower(tree.Spell(s)); }
      }
    }
    return tree.Called(n, language);
  }

  static inline bool asHeard = false;  //each word as it was said, not its concept's: beaver, not bevor (TAI.h ARTICLES)
  //The canonical word for a symbol: its concept's name (whom => who, afterwards => then), verbs by their lemma.
  //Guessed words lose their *
  static std::string Word(uint32_t t) {
    Term x = T(t);
    if (x.k != TK::Sym) { return ""; }
    if (!x.s) {
      if (x.v == SYM_GAP) { return ""; }  //a missing word stays unsaid: I want to
      std::string w = syms.Name(x.v);
      if (IsMention(w)) { return MENTION_L + MentionedIn(w) + MENTION_R; }  //(Lexicon.h MENTIONED WORDS)
      if (w.starts_with("=") && w.size() > 1) { return w.substr(1); }  //a construction's own word (CONSTRUCTIONS)
      Unstar(w);  //zorp* (unknown), fly** (known, in a role the tree doesn't give it)
      return w;
    }
    uint32_t n = tree.senses[x.s].node;
    //return tree.BranchNode(n) == CORE(action) ? VerbLemma(n) : tree.Name(n);
    //return tree.BranchNode(n) == CORE(action) ? VerbLemma(n) : tree.Called(n, language);  //its word in the language spoken, not its key
    std::string w = IsAction(n) ? VerbLemma(n) : tree.Called(n, language);  //its word in the language spoken, not its key
    if (chosen.contains(t)) { return Lower(tree.Spell(x.s)); }  //kindly, picked so (SPEECH ACTS)
    //if (uint32_t o = Ironic(t, n)) { return tree.Called(o, language); }  //that is bad, sarcastically: that is great (ATTITUDE)
    if (uint32_t o = Ironic(t, n)) { return HeardCalled(o); }  //that is bad, sarcastically: that is great (ATTITUDE); what a lovely day
    if (uint32_t r = Register(t, n)) { return Lower(tree.Spell(tree.WordIn(n, language, r))); }  //kid: child, casual (REGISTER)
    std::string own = Lower(tree.Spell(x.s));
    //if (own != w && tree.senses[x.s].lang == language && Marked(t, CORE(own_word))) { return own; }  //afterwards, as said (FLAVOR)
    if (own != w && tree.senses[x.s].lang == language && !tree.senses[x.s].reg && ((asHeard && IsNoun(n)) || Marked(t, CORE(own_word)))) { return own; }  //afterwards, as said (FLAVOR)
    return w;
  }
  /******************** SPEECH ACTS ***********************/
  /* An act said as another (Parser.h SPEECH ACTS reads them back; the flavor indirect, its value the way): what to say
     for t, a command or question, by its marks:
       COMMAND(X) asked      can you X? (polite: could; willing: will, would; pleasing: can you please X?)
       Q asked               can you tell me Q? (the same modals)
       COMMAND(X) wanted     I want you to X
       Q wanted              I want to know Q
       Q wondered            I wonder Q
       COMMAND(X) minded     do you mind X-ing? (willing: would you mind ...?)
     Each only where its words were heard (hearing), so Extract's search stays small */
  static inline std::set<uint32_t> literals;  //what Literal made: said as it is, never made indirect again
  static inline std::set<uint32_t> chosen;    //words Speak picked in a register itself (would you kindly sit?): said as spelled
  uint32_t Literal(uint32_t t) { uint32_t l = Literalize(t); if (l != t) { literals.insert(l); } return l; }
  uint32_t Literalize(uint32_t t) {
    if (uint32_t what = 0, s = Parser::Standing(t, &what); s && (MarkedWhole(CORE(stand_in)) || (!(hearing && HeardWord(Word(what))) && Marked(s, CORE(stand_in))))) { return Parser::Swap(t, s, Parser::StandIn(s)); }  //the night was cold: its air (Parser.h STANDING FOR)
    bool cmd = IsTag(Head(t), "COMMAND") && Arity(t) == 1, q = IsTag(Head(t), "QUESTION") && Arity(t) == 1;
    if ((!cmd && !q) || literals.contains(t)) { return t; }
    uint32_t me = WordOf(CORE(me)), you = WordOf(CORE(you));
    auto heard = [&](uint32_t n) { return HeardWord(Word(WordOf(n))); };
    //bool askCue = heard(CORE(can)) || heard(CORE(could)) || heard(CORE(would)) || HeardWord(G("future"));
    bool askCue = heard(CORE(can)) || heard(CORE(could)) || heard(CORE(would)) || HeardWord(G("future")) || HeardModal();
    if (askCue && Marked(t, CORE(asked))) {
      bool polite = Marked(t, CORE(polite)), willing = Marked(t, CORE(willing));
      uint32_t c = cmd ? Arg(t, 0) : MkApp(WordOf(CORE(telling)), {you, t, MkApp(Dative(), {me})});  //tell(you, Q, to(me))
      //if (Marked(t, CORE(pleasing))) { c = MkApp(WordOf(CORE(please)), {c}); }  //can you please sit?
      if (Marked(t, CORE(pleasing))) {  //can you please sit?, would you kindly sit? (its register asked of the request's own term)
        uint32_t pw = WordOf(CORE(please));
        if (uint32_t r = Register(t, CORE(please))) { uint32_t s = tree.WordIn(CORE(please), language, r); pw = SenseWord(s); chosen.insert(pw); }
        c = MkApp(pw, {c});
      }
      uint32_t m = willing && !polite ? MkApp(MkTag("FUTURE"), {c}) : MkApp(WordOf(willing ? CORE(would) : polite ? CORE(could) : CORE(can)), {c});
      return MkApp(MkTag("QUESTION"), {m});
    }
    if (cmd && heard(CORE(minding)) && Marked(t, CORE(minded))) {  //would you mind closing the door? (do you mind ...?)
      uint32_t c = Parser::Swap(Arg(t, 0), you, MkSym(SYM_GAP));
      uint32_t m = MkApp(WordOf(CORE(minding)), {you, MkApp(MkTag("GERUND"), {c})});
      m = Marked(t, CORE(willing)) ? MkApp(WordOf(CORE(would)), {m}) : MkApp(MkTag("PRESENT"), {m});
      return MkApp(MkTag("QUESTION"), {m});
    }
    if (heard(CORE(wanting)) && Marked(t, CORE(wanted))) {
      uint32_t c = cmd ? MkApp(WordOf(CORE(wanting)), {me, you, Arg(t, 0)}) : MkApp(WordOf(CORE(wanting)), {me, MkApp(WordOf(CORE(knowing)), {me, t})});
      return MkApp(MkTag("PRESENT"), {c});
    }
    if (q && heard(CORE(wondering)) && Marked(t, CORE(wondered))) { return MkApp(MkTag("PRESENT"), {MkApp(WordOf(CORE(wondering)), {me, t})}); }
    return t;
  }
  //The language's dative preposition (to), as a word
  static uint32_t Dative() {
    std::string dw = G("dative");
    for (uint32_t s : dw.empty() ? std::vector<uint32_t>{} : tree.WordSenses(dw, language)) {
      if (IsPreposition(tree.senses[s].node)) { return MkWord(syms.Get(dw), s); }
    }
    return MkTag(dw);
  }
  /******************** ATTITUDE ***********************/
  /* The speaker's stance on what they say (flavor stance, its value a stance adverb: stance:fortunately; Parser's
     Settle takes it off, World keeps it on the fact): said first, grammar.txt stance-first (fortunately, the dog
     ran). Offered only where its word was heard, so Extract's search stays small */
  //The other pole of an evaluative word's scale under goodness (bad: good; stupid: clever), 0 if it has none
  static uint32_t Opposite(uint32_t n) {
    if (uint32_t o = n ? OppositeProp(n) : 0) { return o; }  //loving: hating (the dictionary's opposite)
    if (!n || !CORE(goodness) || !tree.IsAnc(n, CORE(goodness))) { return 0; }
    bool high = tree.Flag(n, "high");
    if (!high && !tree.Flag(n, "low")) { return 0; }
    uint32_t sc = tree.nodes[n].parent;
    for (uint32_t k = 1; k < tree.nodes.size(); k++) {
      if (tree.nodes[k].parent == sc && tree.nodes[k].live && tree.Flag(k, high ? "low" : "high")) { return k; }
    }
    return 0;
  }
  /* Sarcasm (flavor sarcastic, its value the praise said: sarcastic:great; World.h ATTITUDE guesses it): a low word
     on an evaluative scale said as the high word marked, where it was heard. The words read back to the literal
     meaning (that is great), so SayMarked takes that as this one (Unironic) */
  //The concept n's opposite prop names (loving: hating), 0 if none
  static uint32_t OppositeProp(uint32_t n) {
    const Prop* p = tree.PropOf(n, "opposite");
    if (!p || p->words.empty()) { return 0; }
    std::string err;
    return tree.Find(p->words[0], err);
  }
  static uint32_t Ironic(uint32_t t, uint32_t n) {
    for (uint32_t k = 1; n && k < tree.nodes.size(); k++) {  //hating, said as loving (I just love waiting): what names n its opposite
      if (tree.nodes[k].live && OppositeProp(k) == n && !HeardCalled(k).empty() && (Marked(t, k) || MarkedWhole(k))) { return k; }
    }
    if (!n || !tree.Flag(n, "low") || !Opposite(n)) { return 0; }
    uint32_t sc = tree.nodes[n].parent;
    for (uint32_t k = 1; k < tree.nodes.size(); k++) {
      if (tree.nodes[k].parent != sc || !tree.nodes[k].live || !tree.Flag(k, "high")) { continue; }
      //if (HeardWord(Lower(tree.Called(k, language))) && (Marked(t, k) || MarkedWhole(k))) { return k; }
      if (!HeardCalled(k).empty() && (Marked(t, k) || MarkedWhole(k))) { return k; }  //lovely: wonderful's
    }
    return 0;
  }
  //A reading of an adjective alone (great.) as what it says: that is great (World::Sarcastic reads it so)
  static uint32_t Unelided(uint32_t t) {
    if (T(t).k != TK::Sym || BranchNode(t) != CORE(adjective)) { return t; }
    return MkApp(MkTag("PRESENT"), {MkApp(WordOf(CORE(being)), {WordOf(CORE(that_something)), t})});
  }
  //The word of concept n heard (wonderful: lovely, if that was said), "" if none of its words was (any, when not hearing)
  static std::string HeardCalled(uint32_t n) {
    std::string w = Lower(tree.Called(n, language));
    if (!hearing || HeardWord(w)) { return w; }
    for (uint32_t s : tree.nodes[n].syns) {
      if (tree.IsWord(s) && tree.senses[s].lang == language && HeardWord(Lower(tree.Spell(s)))) { return Lower(tree.Spell(s)); }
    }
    return "";
  }
  //t as it reads when said sarcastically: each low word marked so as its praise (that is bad => that is great)
  static uint32_t Unironic(uint32_t t) {
    Term x = T(t);
    if (x.k == TK::Sym) {
      uint32_t n = x.s ? tree.senses[x.s].node : 0;
      if (uint32_t k = n ? Ironic(t, n) : 0) { return WordOf(k); }
      return t;
    }
    if (x.k != TK::App) { return t; }
    std::vector<uint32_t> a;
    for (size_t i = 1; i < x.args.size(); i++) { a.push_back(Unironic(x.args[i])); }
    //return MkApp(x.args[0], a);
    return MkApp(Unironic(x.args[0]), a);  //a bad day: the adjective's the head
  }
  static inline std::set<uint32_t> stancing;  //clauses being said with their stance (said inside without it)
  bool Stanced(uint32_t t, std::string& out) {
    if (stancing.contains(t) || !IsClause(t) || IsTag(Head(t), "QUESTION") || IsTag(Head(t), "COMMAND")) { return false; }
    uint32_t sa = CORE(stance_adverb);
    if (!sa) { return false; }
    for (uint32_t k = 1; k < tree.nodes.size(); k++) {
      if (tree.nodes[k].parent != sa || !tree.nodes[k].live) { continue; }
      std::string w = tree.Called(k, language);
      if (w.empty() || !HeardWord(Lower(w)) || !Marked(t, k)) { continue; }
      stancing.insert(t);
      if (Marked(t, CORE(mid_stance))) {  //the dog luckily ran: where mid adverbs go
        uint32_t m = MkApp(WordOf(k), {t});
        stancing.insert(m);
        out = Sentence(m);
        stancing.erase(m);
        stancing.erase(t);
        return true;
      }
      std::string c = Sentence(t);
      stancing.erase(t);
      out = Order("stance-first", {{"stance", w}, {"clause", c}});
      return true;
    }
    return false;
  }
  /******************** POLITENESS ***********************/
  /* A command marked polite is said with the dictionary's please (adverb.polite: Parser.h Settle takes it off), the
     register's word for it if one's marked on the clause (kindly: formal); before the command (grammar.txt polite-first:
     please do not run), or after it with the form mark trailing (sit, please: polite-last). Offered only where please's
     words were heard */
  std::string Please(uint32_t t) {
    uint32_t n = CORE(please);
    std::vector<std::string> ws;
    for (uint32_t s : tree.NodeSenses(n)) { if (tree.IsWord(s) && tree.senses[s].lang == language) { ws.push_back(Lower(tree.Spell(s))); } }
    if (std::ranges::none_of(ws, [&](const std::string& w) { return HeardWord(w); }) || !Marked(t, CORE(polite))) { return ""; }
    if (uint32_t r = Register(t, n)) { return Lower(tree.Spell(tree.WordIn(n, language, r))); }  //kindly sit
    return tree.Called(n, language);
  }
  /******************** REGISTER ***********************/
  //Clause words said as one in the register marked on t (Lexicon.h FUSED: I want to go => I wanna go, casual)
  std::string Fuse(uint32_t t, const std::string& out) {
    for (const Lexicon::Fused& f : lex.fused) {
      std::string words;
      for (const std::string& w : f.words) { words += Sep(words) + w; }
      std::string padded = " " + out + " ";
      size_t at = padded.find(" " + words + " ");
      if (f.reg.empty() || at == std::string::npos || !HeardWord(f.form)) { continue; }
      std::string err;
      uint32_t r = tree.Find(f.reg, err);
      if (!r || !Marked(t, r)) { continue; }
      padded.replace(at + 1, words.size(), f.form);
      return Fuse(t, padded.substr(1, padded.size() - 2));
    }
    return out;
  }
  /* A concept said in a register (Tree.h REGISTER: the dictionary's words with one, = kid: thing (casual)): the
     register marked on its term, or on the whole utterance (a reply in the listener's register: World.h LISTENER),
     where the concept has a word of it in the language spoken. A pragmatic mark, so carried into another language
     (its word of that register there, else its neutral one) */
  static bool MarkedWhole(uint32_t feat) { auto it = marked.find(0); return it != marked.end() && IsIn(feat, it->second); }
  //The register t (a word for concept n) is to be said in, 0 neutral
  static uint32_t Register(uint32_t t, uint32_t n) {
    std::vector<uint32_t> regs;
    std::vector<uint32_t> ws = tree.nodes[n].syns;
    ws.push_back(tree.nodes[n].name);
    for (uint32_t s : ws) {
      uint32_t r = tree.SenseReg(s);
      if (r && tree.senses[s].lang == language && tree.IsWord(s) && !IsIn(r, regs)) { regs.push_back(r); }
    }
    for (uint32_t r : regs) { if (Marked(t, r)) { return r; } }
    for (uint32_t r : regs) { if (MarkedWhole(r)) { return r; } }
    //Who's addressed kept at a distance (deferent: a stranger) is you said formally where the language has the word (vous; English has none)
    if ((n == CORE(you) || (n == CORE(please) && tree.WordIn(CORE(you), language, CORE(formal)))) && IsIn(CORE(formal), regs) && (Marked(t, CORE(deferent)) || MarkedWhole(CORE(deferent)))) { return CORE(formal); }
    return 0;
  }

  //Pronouns: the name is the object form (me), the subject property the subject form (I)
  //static std::string Pronoun(uint32_t t, bool subject) {
  //  uint32_t n = NodeOf(t);
  //  if (subject && n) {
  //    const Prop* p = tree.PropOf(n, "subject");
  //    if (p && !p->words.empty()) { return p->words[0]; }
  //  }
  //  return Word(t);
  //}
  /* A language's case forms (Tree.h GRAMMATICAL): the nominative before the verb (je), the disjunctive elsewhere (avec
     moi), else the nominative (avec elle); the plain word (me) is an object said before its verb (Clause: clitic) */
  static std::string Pronoun(uint32_t t, bool subject) {
    uint32_t n = NodeOf(t);
    if (n && Feminine(t) && n != CORE(her_pronoun)) { if (std::string w = TypedWord(n, "pronoun", true); !w.empty()) { return w; } }  //la pomme: elle (PRONOUN GENDER)
    if (n && !Register(t, n)) {  //vous, formal: the register's word in every place
      uint32_t nom = tree.WordWith(n, language, CORE(nominative)), dis = tree.WordWith(n, language, CORE(disjunctive));
      if (subject && nom) { return Lower(tree.Spell(nom)); }
      if (!subject && (dis || nom)) { return Lower(tree.Spell(dis ? dis : nom)); }
    }
    if (subject && n) {
      const Prop* p = tree.PropOf(n, "subject");
      if (p && !p->words.empty() && !tree.WordSenses(p->words[0], language).empty()) { return p->words[0]; }  //the language's word (I)
    }
    return Word(t);
  }

  //Concept n's word of just the type type in the language spoken (lui: pronoun.dative), of register reg, the feminine
  //one if fem (elle, la for it), "" if none
  static std::string TypedWord(uint32_t n, const std::string& type, bool fem, uint32_t reg = 0) {
    for (uint32_t s : n ? tree.NodeSenses(n) : std::vector<uint32_t>{}) {
      const auto& x = tree.senses[s];
      if (x.lang != language || !tree.IsWord(s) || tree.SenseReg(s) != reg || (x.gram == CORE(feminine)) != fem) { continue; }
      for (auto [ti, w] : x.types) { if (wtypes.types[ti].name == type) { return Lower(tree.Spell(s)); } }
    }
    return "";
  }
  /* PRONOUN GENDER: a language whose things have a gender says it by the noun it stands for (la pomme: elle est rouge,
     je l'ai mangée; les femmes: elles): refers, a pronoun's concept => that noun phrase, the last one said it can stand
     for (Refer), a subject over what's beside it. English says it either way, so what's read of such a language is put
     right the same way (Regender: elle, of the apple, is it, not her) */
  static inline std::map<uint32_t, uint32_t> refers;
  static bool Gendered() { return tree.WordWith(CORE(it), language, CORE(feminine)) != 0; }
  //The noun phrases in t, a clause's subject last
  static void Nouns(uint32_t t, std::vector<uint32_t>& out) {
    Term x = T(t);
    if (IsNP(t) && !IsClause(t) && Parser::Dislocatable(t)) { out.push_back(t); }
    if (x.k != TK::App) { return; }
    for (int i = x.args.size() - 1; i >= 1; i--) { Nouns(x.args[i], out); }
  }
  static inline std::vector<uint32_t> spoken;  //the noun phrases of one thing said, the last (a subject) at the end
  static void Refer(uint32_t t) {
    std::vector<uint32_t> ns;
    Nouns(t, ns);
    for (uint32_t n : ns) {
      uint32_t p = Parser::Resumptive(n);
      if (p == CORE(it) || p == CORE(them)) { refers[p] = n; }
      if (p != CORE(them)) { spoken.push_back(n); }
    }
    if (spoken.size() > 16) { spoken.erase(spoken.begin(), spoken.end() - 16); }
  }
  //What pronoun t, a word of a gendered language, stands for as English has it: it, him or her by the last thing said of
  //its gender (il: le garçon, him; la pomme, elle: it). An animal is either: as read. t if nothing said fits it
  static uint32_t Regendered(uint32_t t) {
    uint32_t n = NodeOf(t);
    if (n != CORE(it) && n != CORE(him) && n != CORE(her_pronoun)) { return t; }
    bool fem = n == CORE(her_pronoun) || tree.senses[Sense(t)].gram == CORE(feminine);
    for (int i = (int)spoken.size() - 1; i >= 0; i--) {
      uint32_t s = ::ArgSense(spoken[i]), p = Parser::Resumptive(spoken[i]);
      if (!s || !p || Feminine(spoken[i]) != fem) { continue; }
      if (p == CORE(it) && tree.Is(tree.senses[s].node, CORE(animal))) { return t; }  //le chien, il: he or it
      return p == n ? t : WordOf(p);
    }
    return t;
  }
  //t, read in a gendered language, with its pronouns as English has them (Regendered), where their verb takes what they'd be (il pleut stays it)
  static uint32_t Regender(uint32_t t) {
    Term x = T(t);
    if (x.k != TK::App) { return t; }
    std::vector<uint32_t> a;
    for (int i = 1; i < x.args.size(); i++) {
      uint32_t u = x.args[i], r = T(u).k == TK::Sym ? Regendered(u) : Regender(u);
      if (r != u && T(u).k == TK::Sym && Sense(x.args[0]) && !tree.Fits(Sense(x.args[0]), i - 1, Sense(r))) { r = u; }
      a.push_back(r);
    }
    return MkApp(x.args[0], a);
  }

  //The language's word for a grammatical role (grammar.txt, Lexicon.h GRAMMAR WORDS): G("negation") => not
  static std::string G(const char* role) { return lex.RoleWord(role); }

  /******************** MORPHOLOGY ***********************/
  enum Form { BASE, PAST, PART, ING, S3, PLURAL };

  //The old English rules, before morphology.txt (Lexicon.h MORPHOLOGY): kept for reference
  static bool Vowel(char c) { return std::string("aeiou").contains(c); }
  static int Syllables(const std::string& w) {
    int n = 0;
    for (int i = 0; i < w.size(); i++) { if (Vowel(w[i]) && (i == 0 || !Vowel(w[i - 1]))) { n++; } }
    return n;
  }
  //Doubles its last letter before -ed and -ing: stop, run (one syllable, consonant-vowel-consonant)
  static bool Doubles(const std::string& w) {
    int n = w.size();
    return n >= 3 && !Vowel(w[n - 1]) && !std::string("wxy").contains(w[n - 1]) && Vowel(w[n - 2]) && !Vowel(w[n - 3]) && Syllables(w) == 1;
  }

  //An irregular form from irregular.txt (ate, seen, has). "" if none
  static std::string Irregular(const std::string& lemma, Form f) {
    std::string best;
    for (auto& [form, as] : lex.irregular) {
      if (form.starts_with("'") || (form == lemma && f != PAST && f != PART)) { continue; }  //hit, let, read: same in the past
      for (const Analysis& a : as) {
        if (a.lemma != lemma) { continue; }
        bool ok = (f == PAST && a.swap == 0 && a.tags.size() == 1 && syms.Name(a.tags[0]) == "PAST") || (f == PART && a.swap == CAT_SEN) ||
                  (f == ING && a.swap == CAT_SING) || (f == S3 && a.swap == 0 && a.tags.size() == 1 && syms.Name(a.tags[0]) == "PRESENT") ||
                  (f == PLURAL && a.tags.size() == 1 && syms.Name(a.tags[0]) == "PLURAL");
        if (ok && (best.empty() || form.size() < best.size())) { best = form; }
      }
    }
    return best;
  }

  //The form irregular.txt lists for a word with only that tag: good COMPARATIVE => better. "" if none
  static std::string Tagged1(const std::string& lemma, std::string_view tag) {
    for (auto& [form, as] : lex.irregular) {
      if (std::ranges::any_of(as, [&](const Analysis& a) { return a.lemma == lemma && !a.swap && a.tags.size() == 1 && syms.Name(a.tags[0]) == tag; }) && form != G("fewer-mass")) { return form; }  //fewer; less is of what isn't counted
    }
    return "";
  }

  //A word in a form: love PAST => loved, run ING => running, dog PLURAL => dogs, go S3 => goes
  static std::string Inflect(const std::string& w, Form f) {
    if (f == BASE || w.empty()) { return w; }
    static const char* tags[] = {"", "PAST", "PARTICIPLE", "ING", "PRESENT", "PLURAL"};  //by Form
    if (std::string irr = Irregular(w, f); !irr.empty()) {  //of two listed, the first: lied, lay
      const auto it = f == PAST || f == PART ? lex.formsOf.find({w, tags[f]}) : lex.formsOf.end();
      return it != lex.formsOf.end() ? it->second : irr;
    }
    return lex.Inflect(w, tags[f]);  //the language's endings (Lexicon.h MORPHOLOGY, morphology.txt)
    //int n = w.size();
    //bool cy = n > 1 && w[n - 1] == 'y' && !Vowel(w[n - 2]);
    //switch (f) {
    //  case PAST: case PART:
    //    if (w.ends_with("e")) { return w + "d"; }
    //    if (cy) { return w.substr(0, n - 1) + "ied"; }
    //    return Doubles(w) ? w + w.back() + "ed" : w + "ed";
    //  case ING:
    //    if (w.ends_with("ie")) { return w.substr(0, n - 2) + "ying"; }
    //    if (w.ends_with("e") && !w.ends_with("ee") && !w.ends_with("ye") && !w.ends_with("oe") && n > 2) { return w.substr(0, n - 1) + "ing"; }
    //    return Doubles(w) ? w + w.back() + "ing" : w + "ing";
    //  case S3: case PLURAL:
    //    if (w.ends_with("s") || w.ends_with("x") || w.ends_with("z") || w.ends_with("ch") || w.ends_with("sh") || (n > 1 && w[n - 1] == 'o' && !Vowel(w[n - 2]))) { return w + "es"; }
    //    if (cy) { return w.substr(0, n - 1) + "ies"; }
    //    return w + "s";
    //  default: return w;
    //}
  }

  //a or an, by the sound of the next word: an apple, an hour, a unit, a one
  static std::string Article(const std::string& next) {
    if (next.empty()) { return "a"; }
    return lex.Article(next);  //morphology.txt article rules
    //std::string w = Lower(next);
    //for (const char* p : {"hour", "honest", "honor", "heir"}) { if (w.starts_with(p)) { return "an"; } }
    //for (const char* p : {"uni", "use", "usu", "one", "eu", "ui"}) { if (w.starts_with(p)) { return "a"; } }
    //return Vowel(w[0]) ? "an" : "a";
  }

  //big => bigger, biggest; happy => happier; large => larger
  static std::string Degree(const std::string& w, const std::string& suf) {
    if (const std::string f = Tagged1(w, suf == "er" ? "COMPARATIVE" : "SUPERLATIVE"); !f.empty()) { return f; }  //better, best, more
    const char* role = suf == "er" ? "more" : "most";
    if (!G(role).empty() && lex.LongAdjective(w)) { return Join({std::string(G(role)), w}); }  //the most beautiful (grammar.txt)
    return lex.Inflect(w, suf == "er" ? "COMPARATIVE" : "SUPERLATIVE");  //morphology.txt
    //int n = w.size();
    //if (w.ends_with("e")) { return w + suf.substr(1); }
    //if (n > 1 && w[n - 1] == 'y' && !Vowel(w[n - 2])) { return w.substr(0, n - 1) + "i" + suf; }
    //return Doubles(w) ? w + w.back() + suf : w + suf;
  }

  //Pluralizes the last word of a phrase: big dog => big dogs
  static std::string PluralLast(const std::string& s) {
    size_t sp = s.find_last_of(' ');
    if (sp == std::string::npos) { return Inflect(s, PLURAL); }
    return s.substr(0, sp + 1) + Inflect(s.substr(sp + 1), PLURAL);
  }

  enum Person { FIRST, THIRD, OTHER };  //I am / she is / you, we, they are

  static bool Plural(uint32_t t) {
    Term x = T(t);
    if (x.k == TK::Sym) {
      if (!x.s) { double v; return NumberToken(syms.Name(x.v), v) && v != 1; }
      std::string w = Word(t);
      //return w == "us" || w == "them" || w == "you" || w == "people";
      return lex.InRole("plural", w) || lex.InRole("second", w);  //grammar.txt
    }
    uint32_t h = x.args[0];
    if (IsTag(h, "PLURAL")) { return true; }
    if (IsTag(h, "POSSESSIVE") && x.args.size() == 3) { return Plural(x.args[2]); }
    if (Sense(h) && NodeOf(h) == CORE(and_)) { return true; }
    if (Sense(h) && NodeOf(h) == CORE(or_) && x.args.size() == 3) { return Plural(x.args[2]); }
    if (IsClass(h, "relative")) { return Plural(x.args[1]); }
    if (x.args.size() == 2) {
      if (BranchNode(h) == CORE(preposition)) { return Plural(x.args[1]); }
      return Plural(x.args[1]) || (T(h).k == TK::Sym && Plural(h) && !Sense(h));
    }
    if (x.args.size() == 3 && BranchNode(h) == CORE(preposition)) { return Plural(x.args[1]); }
    return false;
  }
  static Person PersonOf(uint32_t t) {
    if (T(t).k == TK::Sym && !T(t).s) { double v; if (NumberToken(syms.Name(T(t).v), v)) { return THIRD; } }  //four is even: a number named
    //if (T(t).k == TK::Sym && Word(t) == "me") { return FIRST; }
    if (T(t).k == TK::Sym && lex.InRole("first", Word(t))) { return FIRST; }  //grammar.txt
    return Plural(t) ? OTHER : THIRD;
  }

  //A verb in a tense, agreeing with its subject. be and have have their own forms
  static std::string Finite(const std::string& v, bool past, Person p) { return Finite(v, past, std::string(p == FIRST ? "1" : p == THIRD ? "3" : "*")); }
  //static std::string Finite(const std::string& v, bool past, Person p) {
  //  //if (v == "be") { return past ? (p == OTHER ? "were" : "was") : (p == FIRST ? "am" : p == THIRD ? "is" : "are"); }
  //  if (std::string f = lex.FiniteOf(v, past ? "PAST" : "PRESENT", p == FIRST ? '1' : p == THIRD ? '3' : '*'); !f.empty()) { return f; }  //grammar.txt finite forms
  //  if (past) { return Inflect(v, PAST); }
  //  return p == THIRD ? Inflect(v, S3) : v;
  //}
  //By person key (1 2 3 1p 2p 3p: PersonKey): the listed form, else the language's endings for it (PRESENT/3p), else English's
  static std::string Finite(const std::string& v, bool past, const std::string& key) {
    std::string tense = past ? "PAST" : "PRESENT";
    if (std::string f = lex.FiniteOf(v, tense, key); !f.empty()) { return f; }  //grammar.txt finite forms, irregular.txt PRESENT/1
    if (lex.HasForm(tense + "/" + key)) { return lex.Inflect(v, tense + "/" + key); }  //mangeons (morphology.txt)
    if (past) { return Inflect(v, PAST); }
    return key == "3" ? Inflect(v, S3) : v;
  }
  //The past going on or lasting (il courait, il était), where the language has it (morphology.txt built IMPERFECT)
  static bool HasImperfect() { return !lex.BuiltOn("IMPERFECT").empty(); }
  static std::string Imperfect(const std::string& v, const std::string& key) { return lex.FormOf(v, "IMPERFECT/" + key); }
  //A subject's person and number (1 2 3 singular, 1p 2p 3p plural) by the language's words (grammar.txt first,
  //second, first-plural, second-plural) and its number
  static std::string PersonKey(uint32_t t) {
    if (T(t).k == TK::Sym && !T(t).s) { double v; if (NumberToken(syms.Name(T(t).v), v)) { return "3"; } }
    if (T(t).k == TK::Sym) {
      std::string w = Pronoun(t, true);
      if (lex.InRole("first-plural", w)) { return "1p"; }
      if (lex.InRole("second-plural", w)) { return "2p"; }
      if (lex.InRole("first", w)) { return "1"; }
      if (lex.InRole("second", w)) { return "2"; }
    }
    return Plural(t) ? "3p" : "3";
  }

  /******************** NUMBERS ***********************/
  /* A number token as said: up to ten in words, others in digits; ranges with to; amounts by their words (a few
     hundred). style (FLAVOR): 0 as usual, 'w' in words (four hundred and nineteen), 'd' in digits (3 hours); dash:
     a range with a dash (5-10) */
  static std::string NumText(const std::string& tok, char style = 0, bool dash = false) {
    Amount a;
    if (!AmountToken(tok, a)) { return tok; }
    if (a.Exact()) {
      double v = a.typ;
      if (style == 'd') { return tok; }
      if (style == 'w') { if (std::string s = lex.Spell(tok); !s.empty()) { return s; } }
      if (tok.find('%') != std::string::npos) { return tok; }
      if (v == std::floor(v) && std::abs(v) <= 10 && tok.find('/') == std::string::npos) { return lex.Spell(tok); }
      for (int d = 2; d <= 10; d++) {  //small fractions in words: two thirds, one fifth (not 0.2)
        double n = v * d;
        if (std::abs(n - std::round(n)) < 1e-9 && std::abs(v) < 10) { return Lexicon::SpellFraction(std::llround(n), d, lex.Forms()); }
      }
      return tok;
    }
    Lexicon::NumForms nf = lex.Forms();
    auto same = [&](const Amount& b) { return std::abs(b.lo - a.lo) < 1e-9 && std::abs(b.typ - a.typ) < 1e-9 && std::abs(b.hi - a.hi) < 1e-9; };
    //An approximation of a round number: about 50 (45..55), at least five (5..7.5..15)
    std::string approx;
    for (auto& [w, f] : nf.f) {
      if (!f.approx) { continue; }
      for (double base : {a.lo, a.typ, a.hi}) {
        if (base == 0 || !same(Amount::Of(base) * f.factor)) { continue; }
        std::string s = w + " " + NumText(NumStr(base), style);
        if (approx.empty() || s.size() < approx.size()) { approx = s; }  //about 50, not approximately 50
      }
    }
    if (!approx.empty()) { return approx; }
    size_t d1 = tok.find(".."), d2 = tok.find("..", d1 + 2);
    //if (d2 == std::string::npos) { return NumText(tok.substr(0, d1)) + " to " + NumText(tok.substr(d1 + 2)); }
    if (d2 == std::string::npos && dash) { return NumText(tok.substr(0, d1), style) + "-" + NumText(tok.substr(d1 + 2), style); }  //5-10
    if (d2 == std::string::npos) { return NumText(tok.substr(0, d1), style) + " to " + NumText(tok.substr(d1 + 2), style); }
    //An uncertain amount: an amount word, times a multiplier (a few hundred), or a plural multiplier (hundreds)
    for (auto& [w, f] : nf.f) {
      if (f.card.is && f.card.plural && same(f.card.count * f.card.v)) { return w; }
      if (!f.card.is || f.card.v.Exact() || f.card.plural) { continue; }
      if (same(f.card.v)) { return w; }
      for (auto& [m, g] : nf.f) {
        if (g.card.is && g.card.mult && !g.card.plural && !g.card.ratio && same(f.card.v * g.card.v)) { return w + " " + m; }
      }
    }
    return "between " + NumText(NumStr(a.lo), style) + " and " + NumText(NumStr(a.hi), style);
  }
  //Number token tok (the term t) as its marks say: in words, in digits, a range with a dash, where that changes it
  static std::string NumSaid(uint32_t t, const std::string& tok) {
    std::string usual = NumText(tok);
    bool range = tok.find("..") != std::string::npos && tok.find("..", tok.find("..") + 2) == std::string::npos;
    bool dash = range && Marked(t, CORE(dashed));
    char style = 0;
    if (NumText(tok, 'w', dash) != NumText(tok, 0, dash) && Marked(t, CORE(spelled))) { style = 'w'; }
    else if (NumText(tok, 'd', dash) != NumText(tok, 0, dash) && Marked(t, CORE(digits))) { style = 'd'; }
    return style || dash ? NumText(tok, style, dash) : usual;
  }
  static std::string NumStr(double v) { return Lexicon::NumStr(v); }

  /******************** NOUN PHRASES ***********************/
  //Join words, skipping empty parts (a gap says nothing)
  static std::string Join(std::initializer_list<std::string> parts) {
    std::string out;
    for (const std::string& p : parts) { if (!p.empty()) { out += Sep(out) + p; } }
    return out;
  }

  /******************** CONTRAST AND EMPHASIS ***********************/
  /* What a clause's argument is set against (FLAVOR pragmatic marks, carried into another language; Parser.h Settle):
       contrast on a noun phrase     its head word stressed: the *dog* hit the ball (written stress: grammar.txt stress,
                                     markdown's *; speech's is pitch and length)
       contrast on an adjective's    the adjective stressed: the *big* dog ran (big(dog), not the(big(dog)))
       phrase
       emphasis on a noun phrase     even the dog ran (order emphasized: the dictionary's even, adverb.focus)
       emphasis on a clause          the dog *did* hit the ball: its first verb word stressed, do for a lone verb;
                                     form mark unstressed: the dog did hit the ball; form mark worded: even, where a
                                     mid adverb goes (the dog even ran, the dog did not even run)
     only the dog ran isn't flavor: only says the others didn't (content, only(the(dog)): World.h ONLY)
     Offered on a clause's arguments only (Clause: arguing), so the search for how it was said stays small */
  std::set<uint32_t> stress;     //words said stressed (their terms)
  std::set<uint32_t> arguing;    //noun phrases that are a clause's arguments: contrast and emphasis are asked of these
  std::set<uint32_t> contrasting;  //being said contrasted: not again inside
  /* The words heard, while Extract finds how they were said: a choice whose cue isn't among them isn't offered
     (contrast: a stressed word; even: its word; emphatic do: stress or do). 0 when saying */
  static inline const std::vector<std::string>* hearing = nullptr;  //the words heard while extracting (static: Word asks it too)
  bool HeardStress() const {
    if (!hearing) { return true; }
    return std::ranges::any_of(*hearing, [](const std::string& w) { return !stressMark.empty() && w.starts_with(stressMark); });
  }
  //static bool HeardWord(const std::string& w) { return !hearing || std::ranges::find(*hearing, w) != hearing->end(); }
  //Was a form of a modal's verb heard, where another's form says it (grammar.txt modal: pourrais-tu, pouvez-vous)?
  static bool HeardModal() {
    if (!hearing || lex.modals.empty()) { return false; }
    for (const std::string& h : *hearing) {
      for (const Analysis& a : lex.Analyze(h)) { for (const Lexicon::ModalForm& m : lex.modals) { if (m.verb == a.lemma) { return true; } } }
    }
    return false;
  }
  static bool HeardWord(const std::string& w) {
    if (!hearing || std::ranges::find(*hearing, w) != hearing->end()) { return true; }
    if (w.find(' ') == std::string::npos) {
      for (const char* f : {"ADJ/f", "ADJ/p", "ADJ/fp"}) { if (std::string g = lex.Agreed(w, f); g != w && std::ranges::find(*hearing, g) != hearing->end()) { return true; } }  //bonne: bon (AGREEMENT)
      return false;
    }
    std::string all = " ";  //a phrase (s'il te plaît), its words as they sound together
    for (const std::string& h : *hearing) { all += h + " "; }
    return all.contains(" " + w + " ") || all.contains(" " + lex.Sounds(w) + " ");
  }
  bool HeardSupport() const {  //do, does, did
    if (!hearing) { return true; }
    for (bool past : {false, true}) { for (Person p : {FIRST, THIRD, OTHER}) { if (HeardWord(Finite(G("support"), past, p))) { return true; } } }
    return false;
  }
  //w stressed if t is (written *w*: grammar.txt stress)
  std::string Stress(uint32_t t, const std::string& w) const { return stress.contains(t) && !w.empty() ? Stressed(w) : w; }
  static std::string Stressed(const std::string& w) { std::string m = G("stress"); return m.empty() ? w : m + w + m; }
  static std::string StressLast(const std::string& s) {
    size_t sp = s.rfind(' ');
    return sp == std::string::npos ? Stressed(s) : s.substr(0, sp + 1) + Stressed(s.substr(sp + 1));
  }
  //The word a noun phrase's stress falls on: its noun (the big dog: dog; the dog that ran: dog; the dog's bone: bone)
  static uint32_t HeadWord(uint32_t t) {
    Term x = T(t);
    if (x.k == TK::Sym) { return t; }
    if (x.k != TK::App || x.args.size() < 2) { return 0; }
    if (IsTag(x.args[0], "POSSESSIVE") && x.args.size() == 3) { return HeadWord(x.args[2]); }
    if (IsTag(x.args[0], "QUESTION") || IsClause(t)) { return 0; }
    return HeadWord(x.args[1]);
  }
  bool Contrasted(uint32_t t, bool subject, std::string& out) {
    if (!arguing.contains(t) || contrasting.contains(t) || !IsNP(t) || IsClause(t)) { return false; }
    struct Guard { std::set<uint32_t>& s; uint32_t t; Guard(std::set<uint32_t>& s, uint32_t t) : s(s), t(t) { s.insert(t); } ~Guard() { s.erase(t); } };
    if (HeardWord(Word(WordOf(CORE(even_focus)))) && Marked(t, CORE(emphasis_flavor))) {  //even the dog ran
      Guard g(contrasting, t);
      out = Order("emphasized", {{"marker", Word(WordOf(CORE(even_focus)))}, {"phrase", NP(t, subject)}});
      return true;
    }
    uint32_t hw = HeadWord(t);
    if (hw && HeardStress() && Marked(t, CORE(contrast_flavor))) {  //the *dog* ran
      Guard g(contrasting, t), gs(stress, hw);
      out = NP(t, subject);
      return true;
    }
    return false;
  }

  std::string NP(uint32_t t, bool subject = false) {
    if (t == gap) { return ""; }
    if (std::string w; sayWritten && sayWritten(t, false, w)) { return w; }  //n² + n: written math as it's written (Notation.h)
    if (std::string w; Contrasted(t, subject, w)) { return w; }  //the *dog* ran, even the dog ran
    Term x = T(t);
    if (x.k == TK::Sym) {
      if (x.v == SYM_GAP) { return ""; }  //left unsaid, as it was (I want to)
      if (!x.s) {
        std::string w = syms.Name(x.v);
        if (double o = lex.OrdinalOf(w); o > 0 && o <= 10 && o == std::floor(o)) { return lex.Spell(w); }
        Amount a;
        //if (AmountToken(w, a)) { return NumText(w); }
        if (AmountToken(w, a)) { return NumSaid(t, w); }  //as its marks say (FLAVOR)
        return Word(t);
      }
      //if (BranchNode(t) == CORE(pronoun)) { return Pronoun(t, subject); }
      if (BranchNode(t) == CORE(pronoun)) { return Stress(t, Pronoun(t, subject)); }
      if (const Prop* v = tree.PropOf(NodeOf(t), "value"); v && v->range && v->lo == v->hi && NodeOf(t) != CORE(a)) { return NumText(NumStr(v->typ)); }
      //return Word(t);
      return Stress(t, Word(t));
    }
    uint32_t h = x.args[0];
    int n = x.args.size() - 1;
    //if (IsTag(h, "PLURAL") && n == 1) { return PluralLast(NP(x.args[1])); }
    if (IsTag(h, "PLURAL") && n == 1 && !determined && !G("bare-plural").empty()) {  //des chiens (grammar.txt bare-plural)
      determined = true;
      std::string w = NP(t, subject);
      determined = false;
      return Join({G("bare-plural"), w});
    }
    if (IsTag(h, "PLURAL") && n == 1) {  //dogs: stressed after its ending (the *dogs* ran)
      if (!stress.contains(x.args[1])) { return PluralLast(NP(x.args[1])); }
      stress.erase(x.args[1]);
      std::string w = PluralLast(NP(x.args[1]));
      stress.insert(x.args[1]);
      return StressLast(w);
    }
    if (IsTag(h, "COMPARATIVE") && n == 1) { return Degree(NP(x.args[1]), "er"); }
    if (IsTag(h, "SUPERLATIVE") && n == 1) { return Degree(NP(x.args[1]), "est"); }
    if (IsTag(h, "GERUND") && n == 1) {
      const Term y = T(x.args[1]);
      if (y.k == TK::App && y.args.size() > 2 && Sense(y.args[0]) && BranchNode(y.args[0]) == CORE(conjunction)) { return Joined(y, [&](uint32_t a) { return VP(a, GER); }); }  //running, eating and sleeping
      return VP(x.args[1], GER);
    }
    if (IsTag(h, "APPOS") && n == 2) { return Order("appositive", {{"noun", NP(x.args[1], subject)}, {"name", NP(x.args[2])}}); }  //my kitten Jimmy
    if (IsTag(h, "POSSESSIVE") && n == 2) {
      if (t == gap) { return ""; }
      //std::string o = NP(x.args[1]);
      //return Join({o.ends_with("s") && Plural(x.args[1]) ? o + "'" : o + "'s", NP(x.args[2])});
      if (G("possessive").empty()) {  //le livre de Marie: a language with no ending for it says of (read back so: CanonTerm)
        uint32_t the = MkApp(WordOf(CORE(the)), {x.args[2]});
        return Order("infix", {{"left", NP(the)}, {"head", G("partitive")}, {"right", NP(x.args[1])}});
      }
      if (const uint32_t own = OwnWord(x.args[1])) { return NP(MkApp(own, {x.args[2]})); }  //her shoes, not her's
      return Order("possessive", {{"owner", Owner(x.args[1])}, {"possessed", NP(x.args[2])}});
    }
    if (IsTag(h, "QUESTION") && n == 1) { return Embedded(t); }
    if (IsApp(h) && IsTag(Head(h), "ATTRIBUTIVE") && n == 1) { return Order("attributive", {{"participle", syms.Name(T(Arg(h, 0)).v)}, {"head", NP(x.args[1])}}); }  //broken leg
    if (IsClass(h, "relative") && n == 2) { if (const std::string w = AttributeSaid(x.args[1], x.args[2]); !w.empty()) { return w; } }
    if (IsClass(h, "relative") && n == 2) { return Relative(x.args[1], x.args[2], h); }
    if (Sense(h) && BranchNode(h) == CORE(conjunction) && n == 2 && Word(h) == G("number-or")) {  //one thousand two thousand dogs (FLAVOR number-run)
      uint32_t a = x.args[1], b = x.args[2];
      if (IsApp(a) && IsApp(b) && Arity(a) == 1 && Arity(b) == 1 && IsNumber(Head(a)) && IsNumber(Head(b)) && Arg(a, 0) == Arg(b, 0) &&
          Marked(t, CORE(number_run))) {
        return Join({lex.Spell(syms.Name(T(Head(a)).v)), lex.Spell(syms.Name(T(Head(b)).v)), NP(Arg(a, 0))});
      }
    }
    if (NodeOf(h) == CORE(in_order_to) && n == 2) { return Order("conjoined", {{"left", Clause(x.args[1], DECL)}, {"right", Clause(x.args[2], TO)}}); }  //came to eat the pig
    if (const std::string w = OneNoun(x, subject); !w.empty()) { return w; }
    if (Sense(h) && BranchNode(h) == CORE(conjunction) && n > 2) {  //John, Mary and Anne: the last two joined by the word, the rest by pauses
      auto each = [&](uint32_t a) { return IsClause(a) ? Clause(a, DECL) : NP(a, subject); };
      std::string left = each(x.args[1]);
      for (int i = 2; i < n; i++) { left += G("comma") + " " + each(x.args[i]); }
      return Order("conjoined", {{"left", left}, {"conjunction", Word(h)}, {"right", each(x.args[n])}});
    }
    if (Sense(h) && BranchNode(h) == CORE(conjunction) && n == 2) {
      if (IsClause(x.args[1])) { return Order("conjoined", {{"left", Clause(x.args[1], DECL)}, {"conjunction", Word(h)}, {"right", Clause(x.args[2], DECL)}}); }
      return Order("conjoined", {{"left", NP(x.args[1], subject)}, {"conjunction", Word(h)}, {"right", NP(x.args[2], subject)}});
    }
    if (IsClause(t)) { return Complement(t); }
    //if ((opt & POSS) && OfThe(t) && x.args[2] != gap && !Contains(x.args[2], gap)) {  //the cover of the book => the book's cover
    if ((opt & POSS) && !G("possessive").empty() && OfThe(t) && x.args[2] != gap && !Contains(x.args[2], gap) && !Marked(t, CORE(of_phrase))) {  //the cover of the book => the book's cover, unless kept (FLAVOR)
      //std::string o = NP(x.args[2]);
      //return Join({o.ends_with("s") && Plural(x.args[2]) ? o + "'" : o + "'s", NP(Arg(x.args[1], 0))});
      return Order("possessive", {{"owner", Owner(x.args[2])}, {"possessed", NP(Arg(x.args[1], 0))}});
    }
    if ((BranchNode(h) == CORE(operator_) || BranchNode(h) == CORE(preposition)) && n == 2) {  //x plus y (Math.h), the dog in the house
      const std::string left = NP(x.args[1], subject);
      const bool equal = HasType(h, "preposition.than") && HasType(h, "adverb.equal");  //as big as the cat: the first as could be left out and still be understood, but no one says it so
      return Order("infix", {{"left", equal ? Join({Word(h), left}) : left}, {"head", Word(h)}, {"right", NP(x.args[2])}});
    }
    if (BranchNode(h) == CORE(preposition) && n == 1) { return Order("prepositional", {{"head", Word(h)}, {"object", NP(x.args[1])}}); }  //(gave it) to the dog
    if (n == 1 && HasType(h, "adjective.measure") && Context::Quantity(x.args[1], *std::make_unique<Amount>())) {  //four years old
      return Order("measure", {{"amount", NP(x.args[1])}, {"adjective", NP(h)}});
    }
    if (n == 1 && IsApp(h) && Arity(h) == 1 && IsTag(Head(h), "COMPARATIVE") && NodeOf(terms.Get(h).args[1]) == CORE(few) && !IsTag(IsApp(x.args[1]) ? Head(x.args[1]) : x.args[1], "PLURAL") && !G("fewer-mass").empty()) {
      return Join({std::string(G("fewer-mass")), NP(x.args[1])});  //less water, fewer apples
    }
    if (n == 1 && IsApp(h) && Arity(h) == 1 && IsTag(Head(h), "COMPARATIVE") && (HasType(x.args[1], "adverb.amount") || Context::Quantity(x.args[1], *std::make_unique<Amount>()))) { return Order("measure", {{"amount", NP(x.args[1])}, {"adjective", NP(h)}}); }  //two years older, much older
    if (n == 1) { return ModifiedNP(t, x, h, subject); }  //determiners, numbers, ordinals, adjectives, question words: the dog, two dogs, big dog, which dog
    return TermStr(t, true);
  }
  //Things in a row, each as said: the last two joined by the word, the rest by pauses
  template <class F> std::string Joined(const Term& x, F each) {
    const int n = x.args.size() - 1;
    std::string left = each(x.args[1]);
    for (int i = 2; i < n; i++) { left += G("comma") + " " + each(x.args[i]); }
    return Order("conjoined", {{"left", left}, {"conjunction", Word(x.args[0])}, {"right", each(x.args[n])}});
  }
  //and(in(they live, houses), in(they live, trees)): they live in houses and in trees, the clause said once. "" if it isn't that
  std::string OneClause(const Term& x) {
    const int n = x.args.size() - 1;
    for (int i = 1; i <= n; i++) {
      const uint32_t a = x.args[i];
      if (!IsApp(a, 2) || BranchNode(Head(a)) != CORE(preposition) || !IsClause(Arg(a, 0)) || Arg(a, 0) != Arg(x.args[1], 0)) { return ""; }
    }
    const std::string first = Sentence(x.args[1]);
    if (!first.ends_with(" " + Mod(x.args[1]))) { return ""; }
    return Joined(x, [&](uint32_t a) { return a == x.args[1] ? first : Mod(a); });
  }
  //or(red(house), yellow(house), brown(house)): a red, yellow or brown house, the noun said once. "" if it isn't that, or the noun goes first
  std::string OneNoun(const Term& x, bool subject) {
    const int n = x.args.size() - 1;
    if (n < 2 || !Sense(x.args[0]) || BranchNode(x.args[0]) != CORE(conjunction)) { return ""; }
    for (int i = 1; i <= n; i++) {
      if (!IsApp(x.args[i], 1) || BranchNode(Head(x.args[i])) != CORE(adjective) || Arg(x.args[i], 0) != Arg(x.args[1], 0)) { return ""; }
    }
    const uint32_t last = x.args[n];
    if (!NP(last, subject).starts_with(NP(Head(last)) + " ")) { return ""; }
    return Joined(x, [&](uint32_t a) { return a == last ? NP(a, subject) : NP(Head(a)); });
  }
  /* A leg that is broken => a broken leg, the dog that is sleeping => the sleeping dog: the participle on the noun, inside all that's round it;
     "" if it can't be put so, or it was said the long way (FLAVOR that-said) */
  std::string AttributeSaid(uint32_t n, uint32_t clause) {
    if (!lex.HasOrder("attributive") || n == gap || !IsApp(clause) || T(Head(clause)).k != TK::Sym || Arity(clause) != 1 || Marked(clause, CORE(that_said))) { return ""; }
    uint32_t c = Arg(clause, 0);
    const bool fell = IsTag(Head(clause), "PAST") && IsApp(c) && Arity(c) == 1 && Sense(Head(c)) && lex.FormOf(Word(Head(c)), "PARTICIPLE") != lex.FormOf(Word(Head(c)), "PAST");  //the tree that fell: the fallen tree
    if (!fell && !IsTag(Head(clause), "PRESENT")) { return ""; }
    const bool going = IsApp(c) && IsTag(Head(c), "PROGRESSIVE") && Arity(c) == 1;
    if (going) { c = Arg(c, 0); }
    if (!IsApp(c) || T(Head(c)).k != TK::Sym || Arg(c, Arity(c) - 1) != n) { return ""; }
    if (Sense(Head(c)) ? BranchNode(Head(c)) != CORE(action) : !syms.Name(T(Head(c)).v).ends_with("*")) { return ""; }
    if (going || fell ? Arity(c) != 1 : Arity(c) != 2 || T(Arg(c, 0)).v != SYM_GAP) { return ""; }
    const std::string said = Word(Head(c)), verb = said.substr(0, said.find('*')), word = lex.FormOf(verb, going ? "ING" : "PARTICIPLE");
    if (verb.contains(' ') || word.empty()) { return ""; }
    std::vector<uint32_t> up;  //down to the noun itself
    uint32_t in = n;
    while (IsApp(in) && (Arity(in) == 1 || (Arity(in) == 2 && IsTag(Head(in), "POSSESSIVE")))) { up.push_back(in); in = Arg(in, Arity(in) - 1); }
    if (T(in).k != TK::Sym || BranchNode(in) == CORE(pronoun) || (T(in).k == TK::Sym && !Sense(in) && std::isupper((unsigned char)syms.Name(T(in).v)[0]))) { return ""; }
    uint32_t out = MkApp(MkApp(MkTag("ATTRIBUTIVE"), {MkTag(word)}), {in});
    for (size_t i = up.size(); i-- > 0;) {
      const Term y = T(up[i]);
      std::vector<uint32_t> as(y.args.begin() + 1, y.args.end());
      as.back() = out;
      out = MkApp(Head(up[i]), as);
    }
    return NP(out);
  }
  //A noun phrase with a word on it
  std::string ModifiedNP(uint32_t t, const Term& x, uint32_t h, bool subject) {
    std::string mod = IsApp(h) ? NP(h) : NP(h);
    if (IsClass(h, "negation")) { mod = G("negation"); }
    bool pron = T(x.args[1]).k == TK::Sym && BranchNode(x.args[1]) == CORE(pronoun);
    if (HasType(h, "determiner.float") && (pron || Marked(t, CORE(floated)))) {  //(the dogs all ran: FLAVOR)
      return Order("floated", {{"pronoun", NP(x.args[1], subject)}, {"quantifier", NP(h)}});  //it all, we both: a quantifier goes after a pronoun (not all it)
    }
    //std::string rest = NP(x.args[1]);
    bool adj = BranchNode(h) == CORE(adjective) || (IsApp(h) && BranchNode(Head(h)) == CORE(adverb));  //big, very(big)
    if (T(h).k == TK::Sym && !Sense(h) && syms.Name(T(h).v).ends_with("*") && std::islower((unsigned char)syms.Name(T(h).v)[0]) && lex.HasForm("ADJ/f")) { adj = true; }  //le chien zorpu: a guessed one
    bool was = determined;
    determined = BranchNode(h) == CORE(determiner) || IsNumber(h) || (adj && was);  //les chiens noirs: no des under a determiner
    std::string rest = NP(x.args[1]);
    determined = was;
    if (std::string agr = AgreeOf(x.args[1]); !agr.empty() && T(h).k == TK::Sym) {  //la maison, les grandes maisons (AGREEMENT)
      if (adj) { mod = lex.Agreed(mod, "ADJ/" + agr); }
      else if (BranchNode(h) == CORE(determiner)) { mod = lex.Agreed(mod, "DET/" + agr); }
    } else if (std::string agr = AgreeOf(x.args[1]); !agr.empty() && adj) {  //très grande
      std::string inner = NP(Arg(h, 0));
      if (size_t at = mod.rfind(inner); at != std::string::npos && at + inner.size() == mod.size()) { mod = mod.substr(0, at) + lex.Agreed(inner, "ADJ/" + agr); }
    }
    if (!rest.empty()) {  //hundreds of dogs, a lot of dogs: plural multipliers and words flagged of take of before a noun
      Lexicon::NumForms nf = lex.Forms();
      const Lexicon::NumForm* f = nf.Get(mod);
      if ((f && f->card.plural) || Flag(h, "of")) { mod += " " + G("partitive"); }
    }
    if (IsNumber(h) && mod == "one half" && !rest.empty() && !Plural(x.args[1])) {  //half an hour
      return Order("half", {{"article", Article(rest)}, {"noun", rest}});
    }
    //if (Sense(h) && NodeOf(h) == CORE(a)) { mod = Article(rest); }
    if (Sense(h) && NodeOf(h) == CORE(a) && !lex.articles.empty()) { mod = Article(rest); }  //a / an (morphology.txt article; French: un, une by agreement)
    if (BranchNode(h) == CORE(adjective) && T(h).k == TK::Sym && HeardStress() && Marked(t, CORE(contrast_flavor))) { mod = Stressed(mod); }  //the *big* dog: big set against another
    if (adj && T(x.args[1]).k == TK::Sym && HasType(x.args[1], "pronoun.open")) { return Join({rest, mod}); }  //someone small
    if (adj && !PreAdjective(h)) { return Order("described", {{"adjective", mod}, {"head", rest}}); }  //le chien noir (grammar.txt described)
    return Order("modified", {{"modifier", mod}, {"head", rest}});
  }

  /******************** AGREEMENT ***********************/
  /* Words on a noun take its gender and number where the language says so (Tree.h GRAMMATICAL: = [fr] maison: thing
     (feminine)): determiners (le DET/f: la, irregular.txt), adjectives and participles (morphology.txt ADJ/f, ADJ/p,
     PARTICIPLE/fp). A qualifier f, p or fp; masculine singular is the word itself. A language without them (English)
     lists no such forms, so its words stay as they are */
  bool determined = false;  //saying what a determiner or number is on: no bare-plural word (les chiens, deux chiens)
  //Is noun phrase t's head feminine in the language spoken?
  static inline std::function<char(bool)> sexOf;  //the sex of whoever is me (true) or you in what's said, 0 not known: World's (set by Tai)
  static bool Feminine(uint32_t t) {
    Term x = T(t);
    if (x.k == TK::Sym) {
      uint32_t n = NodeOf(t);
      if (!n) { return false; }
      if (n == CORE(her_pronoun)) { return true; }
      if ((n == CORE(me) || n == CORE(you)) && sexOf) { return sexOf(n == CORE(me)) == 'f'; }  //je suis fatiguée, il t'a vue
      if (auto it = refers.find(n); it != refers.end() && it->second != t && Gendered()) { return Feminine(it->second); }  //it, of the apple (PRONOUN GENDER)
      uint32_t s = tree.WordFor(n, language);
      return s && tree.senses[s].gram == CORE(feminine);
    }
    if (IsTag(x.args.empty() ? 0 : x.args[0], "POSSESSIVE") && x.args.size() == 3) { return Feminine(x.args[2]); }  //la maison du chien
    return x.k == TK::App && x.args.size() >= 2 && Feminine(x.args[1]);  //the(PLURAL(house)), big(house), that(house, ...)
  }
  //An adjective, or one under a degree word (heureux, très heureux)?
  static bool IsAdjectival(uint32_t t) {
    if (T(t).k == TK::Sym) { return BranchNode(t) == CORE(adjective); }
    return IsApp(t, 1) && BranchNode(Head(t)) == CORE(adverb) && T(Arg(t, 0)).k == TK::Sym && BranchNode(Arg(t, 0)) == CORE(adjective);
  }
  //static std::string AgreeOf(uint32_t t) { return std::string(Feminine(t) ? "f" : "") + (Plural(t) ? "p" : ""); }
  static std::string AgreeOf(uint32_t t) {
    bool pl = NodeOf(t) == CORE(you) ? false : NodeOf(t) == CORE(us) || Plural(t);  //you: one listener (tu es fatigué, vous êtes fatigué)
    return std::string(Feminine(t) ? "f" : "") + (pl ? "p" : "");
  }
  //Has concept n's word in the language spoken word type type?
  static bool SaidAs(uint32_t n, const std::string& type) {
    uint32_t s = n ? tree.WordFor(n, language) : 0;
    if (!s) { return false; }
    for (auto [ti, w] : tree.senses[s].types) { if (wtypes.types[ti].name == type) { return true; } }
    return false;
  }
  //Is adjective h said before its noun where most go after (French grand: types.txt adjective.pre)?
  static bool PreAdjective(uint32_t h) {
    if (IsApp(h)) { return Arity(h) == 1 && PreAdjective(Arg(h, 0)); }  //très grand (Speak's Arg counts from 0)
    return SaidAs(NodeOf(h), "adjective.pre");
  }

  //The determiner for what a pronoun owns (she: her), 0 if t is no pronoun
  static uint32_t OwnWord(uint32_t t) {
    const Term x = terms.Get(t);
    const uint32_t p = x.k == TK::Sym && x.s ? tree.senses[x.s].node : 0;
    if (!p || !IsPronoun(p)) { return 0; }
    for (uint32_t d : tree.nodes[CORE(determiner)].kids) {
      const Prop* o = tree.PropOf(d, "owner");
      if (o && !o->words.empty() && Core::Find(tree, o->words[0], "") == p) { return Parser::WordOfNode(d); }
    }
    return 0;
  }
  //An owner as said before what it has: the dog's, the dogs' (grammar.txt possessive, possessive-after-s)
  std::string Owner(uint32_t t) {
    std::string o = NP(t), mark = G("possessive"), after = G("possessive-after-s");
    if (!after.empty() && !mark.empty() && Plural(t) && o.ends_with(mark.back())) { return o + after; }  //a plural ending as the mark does
    return o + mark;
  }

  //A predicate after be: happy, not happy, very big, a dog
  std::string Pred(uint32_t t) { return NP(t); }

  /******************** WORD ORDER ***********************/
  /* A phrase's parts put in the language's order (grammar.txt: order NAME: SLOTS). Parts are named by slot; a slot with
     no part given is the role word of that name (infinitive: to), else nothing; empty parts are left out. With no
     such order the parts go as given */
  using Slots = std::vector<std::pair<std::string, std::string>>;
  static std::vector<std::string> Ordered(const char* name, const Slots& parts) {
    std::vector<std::string> out;
    const std::vector<std::string>& slots = lex.Order(name);
    for (const std::string& s : slots) {
      auto it = std::ranges::find_if(parts, [&](auto& p) { return p.first == s; });
      std::string w = it != parts.end() ? it->second : lex.RoleWord(s);
      if (!w.empty()) { out.push_back(w); }
    }
    if (slots.empty()) { for (auto& [k, v] : parts) { if (!v.empty()) { out.push_back(v); } } }
    return out;
  }
  static std::string Order(const char* name, const Slots& parts) {
    std::string out;
    //for (const std::string& w : Ordered(name, parts)) { out = Join({out, w}); }
    for (const std::string& w : Ordered(name, parts)) { out = lex.InRole("comma", w) && !out.empty() ? out + w : Join({out, w}); }  //a comma against the word before
    return out;
  }
  //A form tag of the grammar (BARE, PARTICIPLE, ING, PAST) as Inflect's
  static Form FormOf(const std::string& tag) {
    if (tag == "PARTICIPLE") { return PART; }
    if (tag == "ING") { return ING; }
    if (tag == "PAST") { return PAST; }
    if (tag == "PRESENT") { return S3; }
    if (tag == "PLURAL") { return PLURAL; }
    return BASE;
  }

  /******************** CLAUSES ***********************/
  enum Mode { DECL, QUEST, TO, BARE, GER, COMMAND };  //GER: the -ing verb phrase

  struct Parts {
    bool past = false, present = false, future = false, perfect = false, prog = false, prosp = false, question = false, command = false, neg = false;
    uint32_t modal = 0, whadv = 0, core = 0;
    uint32_t would = 0;          //would on having to (would(must(x)): she would have to eat), modal the must
    uint32_t negt = 0;           //the negated part, not(...): where a contraction is marked (FLAVOR)
    std::vector<uint32_t> mods;  //modifier terms around the clause, outermost first
    int over = 0;                //how many of them are over the not: it really did not run, not it did not really run
  };

  //Peels tags, modals, negation and modifiers off a clause down to its verb
  static Parts Peel(uint32_t t) {
    Parts p;
    while (IsApp(t)) {
      Term x = T(t);
      uint32_t h = x.args[0];
      int n = x.args.size() - 1;
      if (n == 1 && ClauseTag(h)) {
        std::string g = syms.Name(T(h).v);
        if (g == "PAST") { p.past = true; } else if (g == "PRESENT") { p.present = true; } else if (g == "FUTURE") { p.future = true; }
        else if (g == "PERFECT") { p.perfect = true; } else if (g == "PROGRESSIVE") { p.prog = true; } else if (g == "QUESTION") { p.question = true; }
        else if (g == "COMMAND") { p.command = true; } else if (g == "PROSPECTIVE") { p.prosp = true; }
        t = x.args[1];
        continue;
      }
      if (n == 1 && IsClass(h, "modal") && IsClause(x.args[1])) { if (p.modal && NodeOf(p.modal) == CORE(would) && NodeOf(h) == CORE(must)) { p.would = p.modal; } p.modal = h; t = x.args[1]; continue; }
      if (n == 1 && IsClass(h, "negation") && IsClause(x.args[1])) { p.neg = true; p.negt = t; p.over = p.mods.size(); t = x.args[1]; continue; }
      if (n == 1 && HasType(h, "adverb.wh") && IsClause(x.args[1])) { p.whadv = h; t = x.args[1]; continue; }
      std::string b = Branch(h);
      bool guessed = !Sense(h) && T(h).k == TK::Sym && !ClauseTag(h) && n == 1;  //happily*(...)
      if (n >= 1 && (b == "adverb" || b == "preposition" || guessed || HowMuchSo(h)) && IsClause(x.args[1]) && !IsClass(h, "relative")) {
        p.mods.push_back(t);
        t = x.args[1];
        continue;
      }
      break;
    }
    p.core = t;
    return p;
  }

  //The subject of a clause (0 if it has none)
  static uint32_t SubjectOf(uint32_t t) {
    Parts p = Peel(t);
    return Arity(p.core) >= 1 ? Arg(p.core, 0) : 0;
  }

  /* The preposition phrase whose object is w, inside t: the phrase pied-piping takes along with w (to(talk(you),
     whom), of(the(cover), which(book))), 0 if none */
  static uint32_t PipeOf(uint32_t t, uint32_t w) {
    Term x = T(t);
    if (x.k != TK::App) { return 0; }
    if (x.args.size() == 3 && BranchNode(x.args[0]) == CORE(preposition) && x.args[2] == w) { return t; }
    for (int i = 1; i < x.args.size(); i++) { if (uint32_t p = PipeOf(x.args[i], w)) { return p; } }
    return 0;
  }
  //Phrase pp said moved to the front, with what stands for its object (whom, which book, which): to whom, the cover of which
  std::string PipeText(uint32_t pp, const std::string& obj) {
    if (IsClause(Arg(pp, 0))) { return Order("prepositional", {{"head", Word(Head(pp))}, {"object", obj}}); }
    return Order("infix", {{"left", NP(Arg(pp, 0))}, {"head", Word(Head(pp))}, {"right", obj}});
  }

  //A modifier as said after (or before) its clause: in the house, quickly, two hours later
  std::string Mod(uint32_t m) {
    Term x = T(m);
    uint32_t h = x.args[0];
    if (HowMuchSo(h)) { return NP(h); }
    if (BranchNode(h) == CORE(preposition) || IsClass(h, "preposition")) {
      std::string o = x.args.size() > 2 ? NP(x.args[2]) : "";
      if (x.args.size() > 2 && NodeOf(h) == CORE(on_place) && Parser::TimePhrase(x.args[2])) { return o; }  //it broke one day
      return Order("prepositional", {{"head", Word(h)}, {"object", o}});
    }
    if (x.args.size() > 2) { return Order("later", {{"amount", NP(x.args[2])}, {"adverb", Word(h)}}); }  //two hours later
    return Word(h);
  }
  static bool Mid(uint32_t m) {  //how often, how likely: before the verb (always, sometimes, probably)
    uint32_t h = Head(m);
    return BranchNode(h) == CORE(adverb) && T(m).args.size() == 2 && (HasType(h, "adverb.freq") || HasType(h, "adverb.focus") || HasType(h, "adverb.polite") || HasType(h, "adverb.stance") || Flag(h, "mid"));  //the dog only ran, can you please sit?
  }
  static bool Fronted(uint32_t m) {  //time adverbs go first: then, later, meanwhile
    uint32_t h = Head(m);
    return BranchNode(h) == CORE(adverb) && (Flag(h, "after") || Flag(h, "during") || tree.PropOf(NodeOf(h), "gap"));
  }

  //The verb's arguments after its subject: objects, to-verbs, sentences
  std::string Complements(uint32_t verb, const std::vector<uint32_t>& args, uint32_t subj, bool passive) {
    std::string out;
    bool weak = !args.empty() && T(args[0]).k == TK::Sym && BranchNode(args[0]) == CORE(pronoun);  //gave it to Mary, never gave Mary it
    bool asked = !args.empty() && IsTag(Head(args[0]), "QUESTION");  //tell me what a hammer is for: an embedded question shifts too
    bool phrased = !args.empty() && IsApp(args[0], 2) && BranchNode(Head(args[0])) == CORE(preposition) && IsNP(Arg(args[0], 0));  //tell me the story about the wolf
    if (uint32_t to = args.size() == 2 && !passive && !weak && HasType(verb, "action.shift") && (IsNP(args[0]) || asked || phrased) && args[0] != gap ? args[1] : 0;
        to && Arity(to) == 1 && Sense(Head(to)) && Word(Head(to)) == G("dative") && IsNP(Arg(to, 0)) && Arg(to, 0) != gap && !Contains(to, gap) &&
        (opt & SHIFT) && !Marked(to, CORE(to_phrase))) {  //gave Mary a book (types.txt action.shift; FLAVOR to-phrase keeps to)
      return Join({NP(Arg(to, 0)), asked ? Embedded(args[0]) : NP(args[0])});
    }
    for (int i = 0; i < args.size(); i++) {
      uint32_t a = args[i];
      std::string s;
      Parts aq = IsClause(a) ? Peel(a) : Parts{};
      if (aq.question || aq.whadv) {
        s = Embedded(a);
      } else if (IsClause(a)) {
        uint32_t as = SubjectOf(a);
        uint32_t obj = i > 0 ? args[i - 1] : (passive ? subj : 0);
        Parts ap = Peel(a);
        bool tensed = ap.past || ap.present || ap.future || ap.modal;  //I said I ate: a sentence, not control
        if (as && as == subj && !passive && !tensed) { s = VP(a, TO); }  //want to eat
        else if (as && obj && as == obj && !tensed) {                    //make him eat, want him to go, see him running
          bool ing = Peel(a).prog && HasType(verb, "action.objing");
          s = ing ? VP(a, GER) : HasType(verb, "action.objbare") && !passive ? VP(a, BARE) : VP(a, TO);
        } else {
          s = Complement(a);
        }
      } else if (i > 0 && IsApp(a, 1) && Arg(a, 0) == args[i - 1] && BranchNode(Head(a)) == CORE(adjective) && HasType(verb, "action.objadj")) {  //made the text red
        s = NP(Head(a));
      } else if (subj && args.size() == 1 && NodeOf(verb) == CORE(being) && IsAdjectival(a)) {  //elle est heureuse: a predicate agrees with its subject (AGREEMENT)
        s = NP(a);
        std::string agr = AgreeOf(subj), last = NP(IsApp(a) ? Arg(a, 0) : a);
        if (!agr.empty() && s.ends_with(last)) { s = s.substr(0, s.size() - last.size()) + lex.Agreed(last, "ADJ/" + agr); }
      } else {
        //s = NP(a);
        s = ArgNP(a, false);
      }
      out = Join({out, s});
    }
    return out;
  }

  //A sentence as a verb's argument: (that) she ran
  std::string Complement(uint32_t t) {
    std::string c = Clause(t, DECL);
    //return (opt & THAT) && !c.empty() ? "that " + c : c;
    //return (opt & THAT) && !c.empty() ? Order("that-clause", {{"clause", c}}) : c;
    return !c.empty() && ((opt & THAT) || Marked(t, CORE(that_said))) ? Order("that-clause", {{"clause", c}}) : c;  //I think that she is happy (FLAVOR)
  }

  //A verb phrase without its subject: to eat the apple, eat it, eating it
  std::string VP(uint32_t t, Mode m) { return Clause(t, m); }

  /* Any clause. DECL: she ate it. QUEST: did she eat it (inverted). TO/BARE/ING: verb phrases without the subject.
     COMMAND: eat it. The gap, when it's an argument here, is left unsaid */
  //Does slot a come right before slot b in word order name (grammar.txt)? A word joined to the one before needs it
  static bool Adjacent(const std::string& name, const std::string& a, const std::string& b) {
    const std::vector<std::string>& o = lex.Order(name);
    for (int i = 0; i + 1 < o.size(); i++) { if (o[i] == a) { return o[i + 1] == b; } }
    return false;
  }
  /******************** INFORMATION STRUCTURE ***********************/
  /* What a clause says first or stresses (FLAVOR phase 2: pragmatic marks, carried into another language; English's
     wording of them its form marks), the meaning the same (Parser.h INFORMATION STRUCTURE reads each back to it):
       focus on an argument          it was the dog that hit the ball (order cleft)
         with pseudo-cleft           what the dog hit was the ball (order pseudo-cleft)
       topic on an object or phrase  that book I read, to him I will talk (order fronted: the rest with a gap)
         with as-for                 as for the ball, the dog hit it (order as-for: Parser::Resumptive's pronoun)
       denied, a cleft denies its be  it was not the dog that hit the ball (the clause said undenied: relAs)
       topic with dislocated         the dog, it ran (order dislocated: the topic, a comma, the clause with a pronoun)
     Only a plain tensed statement is restructured (not asked or under a modal); a cleft not in the future */
  std::set<uint32_t> structuring;  //clauses being said restructured: not again inside
  uint32_t relAs = 0;              //a relative's clause said for another (a denied cleft's, undenied): its marks are that one's
  static uint32_t WordOf(uint32_t n) { uint32_t s = tree.nodes[n].name; return SenseWord(s); }
  bool Structured(uint32_t t, std::string& out) {
    if (structuring.contains(t)) { return false; }
    Parts p = Peel(t);
    Term c = T(p.core);
    //if (p.question && !AskedWh(t) && (p.past || p.present) && !p.neg && !p.modal && c.k == TK::App && IsClause(p.core)) {  //was it the dog that hit the ball?
    if (p.question && !AskedWh(t) && (p.past || p.present) && !p.modal && c.k == TK::App && IsClause(p.core)) {  //was it the dog that hit the ball?
      for (int i = 1; i < c.args.size(); i++) {
        uint32_t x = c.args[i];
        if (x == gap || IsGap(x) || !IsNP(x) || IsClause(x) || Contains(x, gap) || !Marked(x, CORE(focus_flavor))) { continue; }
        if (!lex.HasOrder(p.neg ? "cleft-question-negated" : "cleft-question")) { return false; }  //a language without it asks plainly
        uint32_t in = Untag(t, "QUESTION");
        uint32_t pos = p.neg ? Parser::Swap(in, p.negt, Arg(p.negt, 0)) : in;  //wasn't it the dog that hit the ball?: the relative undenied
        structuring.insert(in);
        structuring.insert(pos);
        std::string be = Finite(G("copula"), p.past, THIRD);
        const char* order = "cleft-question";
        if (p.neg && Marked(p.negt, CORE(contracted))) { be = ContractNot(be); }
        else if (p.neg) { order = "cleft-question-negated"; }  //was it not the dog that ...?
        uint32_t oldAs = relAs;
        relAs = in;
        out = Order(order, {{"be", be}, {"it", Word(WordOf(CORE(it)))}, {"focus", Relative(x, pos)}});
        relAs = oldAs;
        structuring.erase(in);
        structuring.erase(pos);
        return true;
      }
      return false;
    }
    //great.: what just happened judged by the word alone (form mark elided); what a lovely day: it is one, exclaimed (ATTITUDE)
    if (p.present && !p.question && !p.neg && !p.modal && !p.command && p.mods.empty() && c.k == TK::App && c.args.size() == 3 && NodeOf(c.args[0]) == CORE(being) && T(c.args[1]).k == TK::Sym) {
      uint32_t sb = NodeOf(c.args[1]), o = c.args[2];
      if (sb == CORE(that_something) && T(o).k == TK::Sym && BranchNode(o) == CORE(adjective) && Marked(t, CORE(elided))) { out = Word(o); return true; }
      if (sb == CORE(it) && Parser::IsIndefinite(o) && Marked(o, CORE(exclaimed))) {
        out = Order("exclaimed", {{"exclaim", Word(WordOf(CORE(what)))}, {"object", NP(o)}});
        return true;
      }
    }
    //if (p.question || p.neg || p.modal || p.command || p.whadv || !(p.past || p.present || p.future) || c.k != TK::App || !IsClause(p.core)) { return false; }
    if (p.question || p.modal || p.command || p.whadv || !(p.past || p.present || p.future) || c.k != TK::App || !IsClause(p.core)) { return false; }
    uint32_t subj = c.args.size() > 1 ? c.args[1] : 0;
    std::string be = Finite(G("copula"), p.past && G("cleft-tense") != "present", THIRD);
    //Denied, a cleft denies its be and says the clause plainly: it was not the dog that hit the ball (wasn't: contracted)
    uint32_t pos = p.neg ? Parser::Swap(t, p.negt, Arg(p.negt, 0)) : t;
    if (p.neg) { be = Marked(p.negt, CORE(contracted)) ? ContractNot(be) : Order("group", {{"first", be}, {"negation", G("negation")}, {"negation-after", G("negation-after")}}); }  //was not; n'est pas
    struct Guard { std::set<uint32_t>& s; uint32_t t; Guard(std::set<uint32_t>& s, uint32_t t) : s(s), t(t) { s.insert(t); } ~Guard() { s.erase(t); } };
    for (int i = 1; i < c.args.size(); i++) {
      uint32_t x = c.args[i];
      bool pp = IsApp(x, 1) && BranchNode(Head(x)) == CORE(preposition);  //to(her): to her John gave a book
      if (x == gap || IsGap(x) || (!IsNP(x) && !pp) || IsClause(x) || Contains(x, gap)) { continue; }
      if (pp && !Marked(x, CORE(topic_flavor))) { continue; }
      if (pp) {
        Guard g(structuring, t);
        std::string topic = Join({Word(Head(x)), NP(Arg(x, 0))});
        uint32_t old = gap;
        gap = x;
        out = Order("fronted", {{"topic", topic}, {"clause", Clause(t, DECL)}});
        gap = old;
        return true;
      }
      if ((p.past || p.present) && Marked(x, CORE(focus_flavor)) && lex.HasOrder(Marked(x, CORE(pseudo_cleft)) ? "pseudo-cleft" : "cleft")) {  //it was: a cleft's be takes the clause's tense (a language without the order says the focus plainly)
        Guard g(structuring, t), gp(structuring, pos);
        if (Marked(x, CORE(pseudo_cleft))) {  //what the dog hit was the ball
          out = Order("pseudo-cleft", {{"clause", Embedded(Parser::Swap(pos, x, WordOf(CORE(what))))}, {"be", be}, {"focus", NP(x)}});
        } else {
          uint32_t oldAs = relAs;
          relAs = t;  //the relative goes by the clause's marks (that-said), said undenied
          out = Order("cleft", {{"it", G("presentative").empty() ? Word(WordOf(CORE(it))) : G("presentative")}, {"be", be}, {"focus", Relative(x, pos)}});
          relAs = oldAs;
        }
        return true;
      }
      if (p.neg && Marked(x, CORE(focus_flavor))) { return false; }  //it will not be the dog that ...: no cleft in the future
      if (Marked(x, CORE(topic_flavor))) {
        Guard g(structuring, t);
        if (Marked(x, CORE(as_for_flavor)) && lex.HasOrder("as-for")) {  //as for the ball, the dog hit it
          uint32_t pr = Parser::Resumptive(x);
          if (!pr) { continue; }
          out = Order("as-for", {{"marker", Word(WordOf(CORE(as_for)))}, {"topic", NP(x)}, {"clause", Clause(Parser::Swap(t, x, WordOf(pr)), DECL)}});
          return true;
        }
        if (Marked(x, CORE(dislocated))) {  //the dog, it ran: said first, then taken up by a pronoun
          uint32_t pr = Parser::Resumptive(x);
          if (!pr) { continue; }
          out = Order("dislocated", {{"topic", NP(x)}, {"clause", Clause(Parser::Swap(t, x, WordOf(pr)), DECL)}});
          return true;
        }
        if (x == subj) { continue; }  //said first already
        std::string topic = NP(x);
        uint32_t old = gap;
        gap = x;
        out = Order("fronted", {{"topic", topic}, {"clause", Clause(t, DECL)}});
        gap = old;
        return true;
      }
    }
    for (uint32_t m : p.mods) {  //to him I will talk
      if (m == gap || T(m).args.size() != 3 || !Marked(m, CORE(topic_flavor))) { continue; }
      Guard g(structuring, t);
      std::string topic = Mod(m);
      uint32_t old = gap;
      gap = m;
      out = Order("fronted", {{"topic", topic}, {"clause", Clause(t, DECL)}});
      gap = old;
      return true;
    }
    return false;
  }
  /******************** CONSTRUCTIONS ***********************/
  /* What a construction says as one piece (Construct.h), said by its row: its * word in the clause's tense, with its not,
     asked as any verb is, after the row's first part; the rest as it stands, its slots filled (il ne fallait pas manger, is it
     necessary to eat?). A not on the need is only said by a whole one; one on what's done goes on the verb of one that
     isn't (il ne faut pas manger). false if none says t, or what's done to something says it better (the apple must be eaten) */
  bool Constructed(uint32_t t, Mode mode, std::string& out) {
    if (lex.cons.all.empty()) { return false; }
    Parts p = Peel(t);
    if (p.perfect || p.prog || p.command || p.whadv || p.would || !IsApp(p.core)) { return false; }
    if (Arity(p.core) > 1 && IsGap(Arg(p.core, 0)) && IsNP(Arg(p.core, 1))) { return false; }
    bool denied = NeedDenied(p) || (p.neg && !p.modal), inner = p.neg && !denied;
    auto said = [&](bool no) {  //what's meant, its phrases inside its modal
      uint32_t act = no ? MkApp(Head(p.negt), {p.core}) : p.core;
      for (int i = (int)p.mods.size() - 1; i >= 0; i--) {
        std::vector<uint32_t> a = {act};
        for (int k = 1; k < Arity(p.mods[i]); k++) { a.push_back(Arg(p.mods[i], k)); }
        act = MkApp(Head(p.mods[i]), a);
      }
      return p.modal ? MkApp(p.modal, {act}) : act;
    };
    for (const Construction& c : lex.cons.all) {
      if (c.read || c.result != "statement" || (denied && !c.whole) || c.parts.size() < 2 || !c.parts[1].head) { continue; }
      bool lift = inner && !c.whole;
      Parser::Bound b;
      if (!Parser::Fills(c.meaning, said(inner && !lift), b)) { continue; }
      auto part = [&](const Construction::Part& q) -> std::string {
        if (q.slot.empty()) { return q.word; }
        uint32_t v = b.slot.at(q.slot);
        return q.kind == "action" ? Clause(v, BARE) : q.kind == "clause" ? Join({G("complementizer"), Clause(v, DECL)}) : NP(v);
      };
      uint32_t subj = c.parts[0].slot.empty() ? MkTag("=" + c.parts[0].word) : b.slot.at(c.parts[0].slot);
      uint32_t g = MkApp(MkTag("=" + c.parts[1].word), {subj});
      if (denied || lift) { g = MkApp(Head(p.negt), {g}); }
      g = MkApp(MkTag(p.past ? "PAST" : p.future ? "FUTURE" : "PRESENT"), {g});
      if (p.question) { g = MkApp(MkTag("QUESTION"), {g}); }
      out = Clause(g, mode);
      for (int i = 2; i < c.parts.size(); i++) { out = Join({out, part(c.parts[i])}); }
      return true;
    }
    return false;
  }
  //bool Needed(uint32_t t, Mode mode, std::string& out) {
  //  Parts p = Peel(t);
  //  if (!p.modal || NodeOf(p.modal) != CORE(must) || Arity(p.core) < 1 || !IsGap(Arg(p.core, 0)) || p.whadv || !lex.HasOrder("needed")) { return false; }
  //  if (Arity(p.core) > 1 && IsNP(Arg(p.core, 1))) { return false; }
  //  bool denied = NeedDenied(p), inside = lex.InRole("needed-verb", G("copula")) ? false : p.neg && !denied;  //il ne faut pas manger: the verb's not is what's done's
  //  uint32_t act = p.core;
  //  if (p.neg && !denied && !inside) { act = MkApp(Head(p.negt), {act}); }
  //  for (int i = (int)p.mods.size() - 1; i >= 0; i--) {
  //    std::vector<uint32_t> a = {act};
  //    for (int k = 1; k < Arity(p.mods[i]); k++) { a.push_back(Arg(p.mods[i], k)); }
  //    act = MkApp(Head(p.mods[i]), a);
  //  }
  //  std::string v = G(denied ? "needed-denied-verb" : "needed-verb");
  //  std::string be = p.future ? (lex.ModalSaid(tree.Name(CORE(must)), "FUTURE", false) ? lex.FormOf(v, "FUTURE/3") : Join({G("future"), v})) : p.past && HasImperfect() ? Imperfect(v, "3") : Finite(v, p.past, "3");
  //  bool no = denied || inside, ask = p.question || mode == QUEST;
  //  std::string it = G("needed-it");
  //  out = Order(ask ? "needed-question" : denied ? "needed-denied" : "needed",
  //              {{"it", it}, {"be", be}, {"negation", no ? G("negation") : ""}, {"negation-after", no ? G("negation-after") : ""}, {"needed", G("needed")},
  //               {"to", G("needed-to")}, {"marker", ask ? Marker() : ""}, {"comps", Clause(act, TO)}});
  //  return true;
  //}
  //Is a modal's not on it (he doesn't have to), not on what's done (he must not)?
  static bool NeedDenied(const Parts& p) { return p.neg && p.modal && p.negt && Peel(Arg(p.negt, 0)).modal; }

  std::string Clause(uint32_t t, Mode mode) {
    if (std::string s; (mode == DECL || mode == QUEST) && Structured(t, s)) { return s; }
    if (std::string s; (mode == DECL || mode == QUEST) && Constructed(t, mode, s)) { return s; }
    Parts p = Peel(t);
    if (p.command && mode == DECL) { mode = COMMAND; }
    bool there0 = NodeOf(Head(p.core)) == CORE(existing) && Arity(p.core) == 1;
    std::string lem0 = there0 && !G("existential-verb").empty() ? G("existential-verb") : Word(Head(p.core));
    bool imperf = p.past && !p.modal && !p.future && (mode == DECL || mode == QUEST) && HasImperfect() && (p.prog || p.perfect || p.prosp || there0 || lex.InRole("imperfect-states", lem0));  //il courait, il était heureux, il avait mangé
    //Having to (OBLIGATION), where must has no form for it: he had to eat, he does not have to eat, il n'a pas à manger
    const std::string mkey = p.modal && NodeOf(p.modal) ? tree.Name(NodeOf(p.modal)) : "", mwhen = p.past ? "PAST" : p.future ? "FUTURE" : "";
    const Lexicon::ModalForm* msaid = p.modal ? lex.ModalSaid(mkey, mwhen, p.question || mode == QUEST) : nullptr;
    bool obliged = p.modal && NodeOf(p.modal) == CORE(must) && !G("obliged").empty() && (NeedDenied(p) || p.would || (!mwhen.empty() && !msaid) || (p.prosp && lex.InRole("unmarked", Word(p.modal))));  //is going to have to
    if (p.prosp) { msaid = nullptr; }  //il va devoir manger
    const Lexicon::ModalForm* wsaid = p.would ? lex.ModalSaid(tree.Name(CORE(would)), "", false) : nullptr;  //il aurait à manger
    if (obliged && !p.past && !p.future && !p.would) { p.present = true; }
    if (obliged && p.past) { imperf = HasImperfect(); }
    if (imperf) { p.prog = false; }
    bool general = p.present && !p.prog && !p.perfect;  //what's always so (ARTICLES)
    if (p.past && !imperf && !p.perfect && !p.modal && (mode == DECL || mode == QUEST) && G("past-said") == "perfect" && !G("perfect").empty()) {  //past-said names a slot of order verbs
      p.past = false;  //il a couru: the past said as the perfect (grammar.txt past-said; read back: Parser.h Settle)
      p.present = p.perfect = true;
    }
    bool wasDet = determined;
    determined = false;  //a clause's own noun phrases (les chiens qui voient des chats)
    struct Restore { bool& d; bool v; ~Restore() { d = v; } } restore{determined, wasDet};
    if (std::string w; mode == DECL && p.present && !p.neg && p.mods.empty() && !p.modal && sayWritten && sayWritten(p.core, true, w)) { return w; }  //n ≥ 3
    if (mode == GER) { p.prog = false; }  //see him running: the -ing form says it
    if (p.question && mode == DECL && !p.whadv) { mode = QUEST; }
    Term c = T(p.core);
    bool vp = mode == TO || mode == BARE || mode == GER;  //asked for a verb phrase: the core is a verb (plan*(_))
    if (c.k != TK::App || (!IsClause(p.core) && !vp)) { return NP(p.core); }
    uint32_t verb = c.args[0];
    std::vector<uint32_t> args(c.args.begin() + 1, c.args.end());
    for (uint32_t a : args) { arguing.insert(a); }  //what contrast and emphasis are asked of
    uint32_t subj = args.empty() ? 0 : args[0];
    bool passive = subj && IsGap(subj) && args.size() >= 2 && (mode == DECL || mode == QUEST);  //eating apples: no subject, not passive
    uint32_t doer = 0;  //VOICE: the ball was hit by the dog
    //if ((opt & VOICE) && !passive && subj && args.size() >= 2 && (mode == DECL || mode == QUEST) && IsNP(args[1]) && !IsClause(args[1]) && args[1] != gap && subj != gap) {
    if (!passive && subj && args.size() >= 2 && (mode == DECL || mode == QUEST) && NodeOf(verb) != CORE(being) && IsNP(args[1]) && !IsClause(args[1]) && args[1] != gap && subj != gap &&
        (Marked(subj, CORE(demoted)) || (opt & VOICE))) {  //the doer demoted (FLAVOR), or no active wording reads back
      passive = true;
      doer = subj;
    }
    std::vector<uint32_t> rest_;  //the arguments after the subject
    if (passive && !doer && args.size() == 3 && HasType(verb, "action.ditrans") && !HasType(verb, "action.shift") && !IsClause(args[2])) {  //the dog is called Rex: call(_, Rex, the(dog)), what it's called first
      subj = args[2];
      rest_ = {args[1]};
    }
    else if (passive) { subj = args[1]; rest_.assign(args.begin() + 2, args.end()); }
    else if (!args.empty()) { rest_.assign(args.begin() + 1, args.end()); }
    /* CLITICS: a verb's pronouns said before it (grammar.txt order group: clitic; je t'aime, je le lui donne), in the
       order of clitic-order: its object (types.txt pronoun.clitic), its recipient (pronoun.dative: to(him), a third
       argument, or the to-phrase of a verb in dative-verbs), and there (y) of a language's there is. After a command,
       by hyphens, in clitic-order-after (donne-le-moi) */
    //A denial around the verb where English has it in what follows: ils n'étaient pas heureux (be(they, not(happy))), je n'ai pas
    //de chien (no dog), in a language whose not is said around it (grammar.txt negation-after)
    LiftDenial(p, verb, subj, rest_, there0);
    std::string clitic, cliticAfter;
    uint32_t before = 0;  //an object said before its verb, which a perfect's participle agrees with (je l'ai vue, la pomme que j'ai mangée)
    std::vector<uint32_t> cliticMods;  //the phrases said so
    SayClitics(p, mode, there0, lem0, rest_, clitic, cliticAfter, before, cliticMods);
    std::string lemma = Sense(verb) ? Word(verb) : Word(verb);
    bool there = NodeOf(verb) && (NodeOf(verb)) == CORE(existing) && args.size() == 1;  //there were three pigs
    if (there) { lemma = G("copula"); }
    if (there && !G("existential-verb").empty()) { lemma = lem0; }  //il y a
    std::string little;  //put on: said put, its little word after it or its object (Lexicon.h TWO-WORD VERBS)
    if (const size_t sp = lemma.find(' '); sp != std::string::npos && lex.Twos().after.contains(lemma.substr(sp + 1))) { little = lemma.substr(sp + 1); lemma = lemma.substr(0, sp); }
    bool be = lemma == G("copula");
    //Verb group: its words in the grammar's order (order verbs: modal perfect progressive passive verb)
    bool finite = mode == DECL || mode == QUEST;
    auto grp = VerbGroup(p, lemma, finite, passive, obliged, msaid, wsaid);
    bool tensed = p.past || p.present;
    //bool inv = mode == QUEST;
    const auto& qo = lex.Order("question");
    bool inv = mode == QUEST && (qo.empty() || IsIn("aux", qo));  //asked by the rise alone where the question order has no aux (French)
    //do-support: a plain tensed verb (not be) asked or negated
    //if (finite && tensed && grp.size() == 1 && !be && (inv || p.neg)) { grp.insert(grp.begin(), {G("support"), "support"}); }
    std::string evenW = Word(WordOf(CORE(even_focus)));
    bool byWord = mode == DECL && !p.question && HeardWord(evenW) && Marked(t, CORE(emphasis_flavor)) && Marked(t, CORE(worded));  //the dog even ran
    //bool emph = mode == DECL && tensed && !p.neg && !p.question && (HeardStress() || HeardSupport()) && Marked(t, CORE(emphasis_flavor));  //the dog *did* hit the ball
    bool emph = !byWord && mode == DECL && tensed && !p.neg && !p.question && (HeardStress() || HeardSupport()) && Marked(t, CORE(emphasis_flavor));  //the dog *did* hit the ball
    //bool lone = grp.size() == 1 && !be;
    bool lone = (grp.size() == 1 && !be) || (!grp.empty() && grp[0].second == "obliged");
    //if (finite && tensed && lone && (inv || p.neg || emph)) { grp.insert(grp.begin(), {G("support"), "support"}); }
    if (finite && tensed && lone && (inv || p.neg || emph) && !G("support").empty()) { grp.insert(grp.begin(), {G("support"), "support"}); }  //none in French
    //Person per = subj ? PersonOf(subj) : THIRD;
    std::string per = subj ? PersonKey(subj) : "3";
    if (there && !G("existential-verb").empty()) { per = "3"; }  //il y a deux chiens
    bool formalYou = subj && NodeOf(subj) == CORE(you) && Register(subj, CORE(you)) == CORE(formal);
    std::vector<std::string> w;
    bool reduced = passive && finite && !tensed && !p.modal && !p.future && !p.perfect && !p.prog && !p.neg;  //clay baked by the sun
    for (int i = 0; i < grp.size(); i++) {
      auto [v, k] = grp[i];
      std::string f;
      if (i == 0 && reduced) { continue; }  //the be of a passive with no tense: a reduced relative says only the participle
      if (i == 0) {
        if (k == "support") { f = Finite(v, p.past, per); }
        //else if (k == "modal") { f = v; }
        else if (k == "obliged" && wsaid && finite) { f = lex.FormOf(v, wsaid->form + "/" + per); }
        else if (msaid && !obliged && finite) { f = lex.FormOf(v, msaid->form + "/" + per); }
        else if (k == "modal") { f = lex.InRole("unmarked", v) || !finite ? v : Finite(v, p.past, per); }  //can; peut, va (French modals agree)
        else if (mode == COMMAND && !lex.BuiltOn("IMPERATIVE").empty()) { f = lex.FormOf(v, formalYou ? "IMPERATIVE/2p" : "IMPERATIVE"); }  //mange, mangez
        else if (mode == TO || mode == BARE || mode == COMMAND) { f = v; }
        else if (mode == GER) { f = Inflect(v, ING); }
        else if (imperf) { f = Imperfect(v, per); }  //il courait
        else if (p.future) { f = lex.FormOf(v, "FUTURE/" + per); }  //il mangera: a language with no word for will
        else if (tensed) { f = Finite(v, p.past, per); }
        else { f = v; }
      } else {
        auto af = lex.afterForm.find(grp[i - 1].second);  //after perfect: PARTICIPLE
        f = Inflect(v, af == lex.afterForm.end() ? BASE : FormOf(af->second));
        std::string agr = subj ? AgreeOf(subj) : "";
        bool copula = grp[i - 1].first == G("copula");
        if (!copula && k == "verb" && grp[i - 1].second == "perfect") { agr = before ? AgreeOf(before) : ""; copula = true; }  //je l'ai vue: with the object before it
        if (af != lex.afterForm.end() && af->second == "PARTICIPLE" && copula && !agr.empty()) {  //elle est allée (AGREEMENT)
          if (std::string a = lex.Agreed(v, "PARTICIPLE/" + agr); a != v) { f = a; }  //none where the language has no such form (English: loved)
        }
      }
      if (const Prop* x = k == "verb" ? tree.PropOf(NodeOf(Head(p.core)), "past") : nullptr; x && x->words.size() == 2) {  //lied, lay: by which is meant (Lexicon.h FORMS BY MEANING)
        if (i == 0 && f == Inflect(v, PAST)) { f = x->words[0]; } else if (i && f == Inflect(v, PART)) { f = x->words[1]; }
      }
      w.push_back(f);
    }
    if (emph && !w.empty() && !(lone && Marked(t, CORE(unstressed)))) { w[0] = Stressed(w[0]); }  //(the dog did hit the ball: unstressed)
    const bool itFirst = !little.empty() && !passive && !rest_.empty() && rest_[0] != gap && T(rest_[0]).k == TK::Sym && BranchNode(rest_[0]) == CORE(pronoun);  //put it on
    if (!little.empty() && !itFirst && !w.empty()) { w.back() += " " + little; }
    std::string pre, post, mid;
    bool likely = false;  //how likely (probably, possibly: flag mid), not how often
    std::string early;  //a particle before the object (took down the book: FLAVOR early-particle)
    SayMods(p, rest_, cliticMods, pre, mid, post, early, likely);
    if (byWord) { mid = Join({mid, evenW}); likely = false; }  //the dog even ran, the dog did not even run: as a mid adverb
    std::string please = mode == COMMAND ? Please(t) : "";  //please sit (POLITENESS)
    bool trailing = !please.empty() && Marked(t, CORE(trailing));
    //if (!please.empty() && !trailing) { mid = Join({please, mid}); }
    //Where not and a mid adverb go (grammar.txt order group ...): after the first auxiliary, before a lone verb
    const char* gorder = GroupOrder(p, mode, finite, likely, be, w.size());
    if (!cliticAfter.empty() && !w.empty()) { w[0] += "-" + cliticAfter; }  //donne-le-moi
    if (!clitic.empty() && w.size() > 1 && (grp[0].second == "obliged" || (grp[0].second == "modal" && !obliged))) { w[1] = Join({clitic, w[1]}); clitic = ""; }  //il peut le manger
    for (int i = 0; obliged && i + 1 < w.size(); i++) { if (grp[i].second == "obliged") { w[i + 1] = Join({G("obliged-to"), w[i + 1]}); break; } }  //has to eat
    for (int i = 0; p.prosp && i + 1 < w.size(); i++) { if (grp[i].second == "prospective") { w[i + 1] = Join({G("prospective-to"), i ? "" : clitic, w[i + 1]}); if (!i) { clitic = ""; } break; } }  //is going to eat, va le manger
    std::string rest;
    for (int i = 1; i < w.size(); i++) { rest = Join({rest, w[i]}); }
    //w = Ordered(gorder, {{"first", w.empty() ? "" : w[0]}, {"rest", rest}, {"negation", p.neg ? G("negation") : ""}, {"mid", mid}});
    w = Ordered(gorder, {{"first", w.empty() ? "" : w[0]}, {"rest", rest}, {"negation", p.neg ? G("negation") : ""}, {"mid", mid},
                         {"negation-after", p.neg ? G("negation-after") : ""}, {"clitic", clitic}});  //ne ... pas, je t'aime (French)
    for (int i = 1; p.neg && i < w.size(); i++) {  //doesn't: not joined to the word before it (FLAVOR)
      if (w[i] != G("negation") || i != 1 || !Marked(p.negt, CORE(contracted))) { continue; }
      w[0] = ContractNot(w[0]);
      w.erase(w.begin() + 1);
    }
    if (be && !p.neg && rest_.size() == 1 && IsApp(rest_[0], 1) && IsClass(Head(rest_[0]), "negation") && !w.empty() &&
        Marked(rest_[0], CORE(contracted))) {  //the dog wasn't big: be(the(dog), not(big)) (FLAVOR)
      w[0] = ContractNot(w[0]);
      rest_[0] = Arg(rest_[0], 0);
    }
    ArtScope arts(*this, general, p.neg, lemma);
    std::string comps = Complements(verb, rest_, subj, passive);
    if (itFirst) { const std::string it = NP(rest_[0]); comps = comps.starts_with(it) ? Join({it, little, comps.substr(it.size())}) : Join({comps, little}); }
    if (!early.empty()) { comps = Join({early, comps}); }
    if (doer) { comps = Order("by", {{"comps", comps}, {"doer", NP(doer)}}); }
    //std::string s = subj && mode != COMMAND ? NP(subj, true) : "";
    if (there) { art.verb = lemma; }
    std::string s = subj && mode != COMMAND ? ArgNP(subj, !there) : "";
    if (!s.empty() && NodeOf(subj) == CORE(it) && be && rest_.size() == 1 && !G("presentative").empty() && rest_[0] != gap && IsNP(rest_[0]) && !IsClause(rest_[0]) && !IsAdjectival(rest_[0]) &&
        BranchNode(Head(rest_[0])) != CORE(preposition)) { s = G("presentative"); }  //c'est un chien
    if (mode == QUEST && asking && !s.empty() && be && NodeOf(subj) == CORE(it) && NodeOf(gap) == CORE(what) && !G("presentative").empty()) { s = G("presentative"); }  //qu'est-ce que c'est?
    if (!inv && !s.empty() && !w.empty() && (w.size() > 1 || !comps.empty() || !post.empty()) && Adjacent("statement", "subject", "group") &&
        !lex.JoinedForm(w[0]).empty() && Marked(t, CORE(joined))) {  //he's gone: a word before it and one after (Lexicon.h JOINED)
      s += lex.JoinedForm(w[0]);
      w.erase(w.begin());
    }
    std::string group;
    for (int i = (inv ? 1 : 0); i < w.size(); i++) { group = Join({group, w[i]}); }
    std::string aux = inv && !w.empty() ? w[0] : "";
    Slots parts = {{"pre", pre}, {"aux", aux}, {"subject", s}, {"group", group}, {"comps", comps}, {"post", post}};
    if (mode == QUEST) { parts.push_back({"marker", Marker()}); }  //est-ce que
    std::string out;
    if (mode == TO) { out = Order("to", parts); }
    else if (mode == COMMAND && trailing) { out = Order("polite-last", {{"clause", Order("verb-phrase", parts)}, {"please", please}}); }  //sit, please
    else if (mode == COMMAND && !please.empty()) { out = Order("polite-first", {{"please", please}, {"clause", Order("verb-phrase", parts)}}); }  //please do not run
    else if (mode == BARE || mode == GER || mode == COMMAND) { out = Order("verb-phrase", parts); }
    else if (there && mode == QUEST) { out = Order("there-question", parts); }
    else if (there) { out = Order("there", parts); }
    else if (mode == QUEST && be && asking && s.size() && s != G("presentative") && comps.empty() && lex.HasOrder("question-be")) {  //où est le chien?, qui est-elle?
      out = Order("question-be", parts);
      if (lex.InRole("hyphen-subject", s) && out.ends_with(" " + s)) { out[out.size() - s.size() - 1] = '-'; }
    }
    else if (inv || mode == QUEST) { out = Order("question", parts); }
    else { out = Order("statement", parts); }
    if (p.whadv) { out = Order("wh-adverb", {{"wh", Word(p.whadv)}, {"clause", Asked(Strip(t, p.whadv))}}); }
    return Fuse(t, out);
  }
  void LiftDenial(Parts& p, uint32_t verb, uint32_t& subj, std::vector<uint32_t>& rest_, bool there0) {
    if (!p.neg && !G("negation-after").empty() && !G("partitive-article").empty() && Arity(p.core) >= 1) {
      auto lift = [&](uint32_t& u) {
        if (!IsApp(u) || Arity(u) != 1 || u == gap) { return; }
        bool no = NodeOf(Head(u)) == CORE(no_determiner);
        if (!no && !(IsClass(Head(u), "negation") && (there0 || NodeOf(verb) == CORE(being)))) { return; }
        p.neg = true;
        u = Arg(u, 0);
        bool plural = false;
        if (no && BareNoun(u, plural) && !plural) { u = MkApp(WordOf(CORE(a)), {u}); }  //a counted thing (de chien), as after any denial
      };
      if (there0) { lift(subj); } else if (!rest_.empty()) { lift(rest_[0]); }
    }
  }
  //CLITICS, taken from what follows the verb (rest_)
  void SayClitics(const Parts& p, Mode mode, bool there0, const std::string& lem0, std::vector<uint32_t>& rest_, std::string& clitic, std::string& cliticAfter, uint32_t& before, std::vector<uint32_t>& cliticMods) {
    std::vector<std::pair<std::string, std::string>> cl;  //before the verb, after a command
    const auto& go = lex.Order("group");
    bool has = IsIn("clitic", go);
    auto after = [&](const std::string& w) {
      const auto& ca = lex.Role("clitic-after");
      for (int k = 0; k + 1 < ca.size(); k += 2) { if (ca[k] == w) { return ca[k + 1]; } }
      return w;
    };
    auto said = [&](uint32_t o, const char* type) -> std::string {
      if (!has || o == gap || T(o).k != TK::Sym || !T(o).s || BranchNode(o) != CORE(pronoun)) { return ""; }
      uint32_t r = Register(o, NodeOf(o));
      std::string w = NodeOf(o) != CORE(her_pronoun) && Feminine(o) ? TypedWord(NodeOf(o), type, true, r) : "";
      return w.empty() ? TypedWord(NodeOf(o), type, false, r) : w;
    };
    auto toWhom = [&](uint32_t u) { return Arity(u) >= 1 && BranchNode(Head(u)) == CORE(preposition) && Word(Head(u)) == G("dative"); };
    if (has && !rest_.empty() && rest_[0] == gap && !IsClause(rest_[0])) { before = gap; }
    if (!rest_.empty()) {
      if (std::string w = said(rest_[0], "pronoun.clitic"); !w.empty()) {
        cl.push_back({w, after(w)});
        before = rest_[0];
        rest_.erase(rest_.begin());
      }
    }
    bool person = !cl.empty() && lex.InRole("clitic-persons", cl[0].first);  //il me présente à lui
    for (int i = 0; i < rest_.size() && !person; i++) {
      if (!toWhom(rest_[i]) || Arity(rest_[i]) != 1) { continue; }
      std::string w = said(Arg(rest_[i], 0), "pronoun.dative");
      if (w.empty()) { continue; }
      cl.push_back({w, after(w)});
      rest_.erase(rest_.begin() + i);
      break;
    }
    for (uint32_t m : p.mods) {
      if (!lex.InRole("dative-verbs", lem0) || m == gap || !toWhom(m) || Arity(m) != 2) { continue; }
      std::string w = said(Arg(m, 1), "pronoun.dative");
      if (w.empty()) { continue; }
      cl.push_back({w, after(w)});
      cliticMods.push_back(m);
      break;
    }
    if (there0 && has && !G("existential-clitic").empty()) { cl.push_back({G("existential-clitic"), G("existential-clitic")}); }
    auto joined = [&](const char* role, bool later, const char* sep) {
      std::string out;
      for (const std::string& o : lex.Role(role)) { for (auto& [b, a] : cl) { if (b == o) { out += (out.empty() ? "" : sep) + (later ? a : b); } } }
      return out;
    };
    if (mode == COMMAND && !p.neg) { cliticAfter = joined("clitic-order-after", true, "-"); } else { clitic = joined("clitic-order", false, " "); }
  }
  //The verb and its helpers, unbent, in the grammar's order (order verbs: modal perfect progressive passive verb)
  std::vector<std::pair<std::string, std::string>> VerbGroup(const Parts& p, const std::string& lemma, bool finite, bool passive, bool obliged, const Lexicon::ModalForm* msaid, const Lexicon::ModalForm* wsaid) {
    std::vector<std::pair<std::string, std::string>> grp;  //word, kind (a slot of order verbs, or support)
    if (p.prosp && !G("prospective").empty()) {  //is going to eat, va manger (Parser.h PROSPECT)
      if (finite && !G("prospective-be").empty()) { grp.push_back({G("prospective-be"), "progressive"}); }
      grp.push_back({G("prospective"), "prospective"});
    }
    for (const std::string& k : lex.Order("verbs")) {
      if (k == "modal" && p.modal && obliged) {
        if (p.future) { grp.push_back({G("future"), k}); }
        if (p.would && !wsaid) { grp.push_back({Word(p.would), k}); }
        grp.push_back({G("obliged"), "obliged"});
      }
      else if (k == "modal" && msaid) { if (msaid->verb != "-") { grp.push_back({msaid->verb, k}); } }  //il pourrait nager, il mangerait (grammar.txt modal)
      else if (k == "modal" && p.modal) { grp.push_back({Word(p.modal), k}); }
      else if (k == "modal" && p.future && !G("future").empty()) { grp.push_back({G("future"), k}); }
      //else if (k == "perfect" && p.perfect) { grp.push_back({G("perfect"), k}); }
      else if (k == "perfect" && p.perfect) { grp.push_back({lex.InRole("perfect-be", lemma) ? G("copula") : G("perfect"), k}); }  //elle est allée (grammar.txt perfect-be)
      else if (k == "progressive" && p.prog) { grp.push_back({G("progressive"), k}); }
      else if (k == "passive" && passive) { grp.push_back({G("passive"), k}); }
      else if (k == "verb") { grp.push_back({lemma, k}); }
    }
    return grp;
  }
  //Adverbs and phrases: before the clause, in the middle of its verbs, after it
  void SayMods(const Parts& p, const std::vector<uint32_t>& rest_, const std::vector<uint32_t>& cliticMods, std::string& pre, std::string& mid, std::string& post, std::string& early, bool& likely) {
    std::string before;  //post without its last
    for (int i = p.mods.size() - 1; i >= 0; i--) {
      if (IsIn(p.mods[i], cliticMods)) { continue; }  //je lui parle
      if (p.mods[i] == gap) { continue; }  //moved to the front with what it asks (to whom did you talk: FLAVOR piped)
      if (T(p.mods[i]).args.size() == 2 && HasType(Head(p.mods[i]), "adverb.particle") && !rest_.empty() && IsNP(rest_.back()) && rest_.back() != gap &&
          Marked(p.mods[i], CORE(early_particle))) { early = Join({early, Mod(p.mods[i])}); continue; }
      bool word = T(p.mods[i]).args.size() == 2;  //a bare adverb (happily), not a phrase (in the house)
      if (Fronted(p.mods[i])) { pre = Join({Mod(p.mods[i]), pre}); }
      else if (Mid(p.mods[i])) { mid = Join({Mod(p.mods[i]), mid}); likely |= i < p.over && !HasType(Head(p.mods[i]), "adverb.freq"); }
      else if (word && Marked(p.mods[i], CORE(early_adverb))) { mid = Join({Mod(p.mods[i]), mid}); }  //she is happily zorping (FLAVOR)
      else if (word && HasType(Head(p.mods[i]), "adverb.beside")) {  //swims just like a fish; else he just ran
        const bool phrase = i + 1 < (int)p.mods.size() && T(p.mods[i + 1]).args.size() == 3 && !post.empty();
        if (phrase) { post = Join({before, Mod(p.mods[i]), Mod(p.mods[i + 1])}); } else { mid = Join({Mod(p.mods[i]), mid}); }
      }
      else { before = post; post = Join({post, Mod(p.mods[i])}); }
    }
  }
  //Which of the group's orders it goes by
  const char* GroupOrder(const Parts& p, Mode mode, bool finite, bool likely, bool be, size_t words) {
    const char* gorder = "group";
    if (finite && likely && p.neg && be && lex.HasOrder("group-likely-be")) { gorder = "group-likely-be"; }  //was probably not
    else if (p.neg && mode == COMMAND) { gorder = "group-command-negated"; }
    else if (finite && likely && p.neg && !be) { gorder = "group-likely"; }
    else if (!finite && p.neg) { gorder = "group-nonfinite-negated"; }
    else if (!p.neg && !be && words == 1) { gorder = "group-one"; }
    return gorder;
  }
    //The old English order, before grammar.txt (WORD ORDER):
    ////Verb group: [modal|will] [have] [be -ing] [be -en] verb
    //std::vector<std::pair<std::string, int>> grp;  //word, kind: 0 modal, 1 have, 2 be(progressive), 3 be(passive), 4 verb
    //if (p.modal) { grp.push_back({Word(p.modal), 0}); } else if (p.future) { grp.push_back({G("future"), 0}); }  //grammar.txt
    //if (p.perfect) { grp.push_back({G("perfect"), 1}); }
    //if (p.prog) { grp.push_back({G("progressive"), 2}); }
    //if (passive) { grp.push_back({G("passive"), 3}); }
    //grp.push_back({lemma, 4});
    //bool finite = mode == DECL || mode == QUEST;
    //bool tensed = p.past || p.present;
    //bool inv = mode == QUEST;
    ////do-support: a plain tensed verb (not be) asked or negated
    //if (finite && tensed && grp.size() == 1 && !be && (inv || p.neg)) { grp.insert(grp.begin(), {G("support"), 0}); }
    //Person per = subj ? PersonOf(subj) : THIRD;
    //std::vector<std::string> w;
    //bool reduced = passive && finite && !tensed && !p.modal && !p.future && !p.perfect && !p.prog && !p.neg;  //clay baked by the sun
    //for (int i = 0; i < grp.size(); i++) {
    //  auto [v, k] = grp[i];
    //  std::string f;
    //  if (i == 0 && reduced) { continue; }  //the be of a passive with no tense: a reduced relative says only the participle
    //  if (i == 0) {
    //    if (k == 0) { f = v == G("support") ? Finite(v, p.past, per) : v; }
    //    else if (mode == TO || mode == BARE || mode == COMMAND) { f = v; }
    //    else if (mode == GER) { f = Inflect(v, ING); }
    //    else if (tensed) { f = Finite(v, p.past, per); }
    //    else { f = v; }
    //  } else {
    //    int pk = grp[i - 1].second;
    //    f = pk == 0 ? v : pk == 1 ? Inflect(v, PART) : pk == 2 ? Inflect(v, ING) : Inflect(v, PART);
    //  }
    //  w.push_back(f);
    //}
    //if (p.neg && mode == COMMAND) { w.insert(w.begin(), {G("support"), G("negation")}); }  //do not eat it
    //else if (p.neg) { w.insert(w.begin() + (finite ? 1 : 0), G("negation")); }
    //std::string comps = Complements(verb, rest, subj, passive);
    //if (doer) { comps = Join({comps, G("agent"), NP(doer)}); }
    //std::string pre, post, mid;
    //bool likely = false;  //how likely (probably, possibly: flag mid), not how often
    //for (int i = p.mods.size() - 1; i >= 0; i--) {
    //  if (Fronted(p.mods[i])) { pre = Join({Mod(p.mods[i]), pre}); }
    //  else if (Mid(p.mods[i])) { mid = Join({Mod(p.mods[i]), mid}); likely |= !HasType(Head(p.mods[i]), "adverb.freq"); }
    //  else { post = Join({post, Mod(p.mods[i])}); }
    //}
    //if (!mid.empty()) {  //after the first auxiliary (is, does not, can), else before the verb: a dog always barks
    //  int at = be || w.size() > 1 ? 1 : 0;
    //  if (likely && p.neg && !be && finite) { at = 0; }  //the wolf probably did not eat it (did not probably)
    //  else if (at < w.size() && w[at] == G("negation")) { at++; }
    //  w.insert(w.begin() + std::min<int>(at, w.size()), mid);
    //}
    //std::string group;
    //for (int i = (inv ? 1 : 0); i < w.size(); i++) { group = Join({group, w[i]}); }
    //std::string s = subj && mode != COMMAND ? NP(subj, true) : "";
    //std::string out;
    //if (mode == TO) { out = Join({G("infinitive"), group, comps, post}); }
    //else if (mode == BARE || mode == GER || mode == COMMAND) { out = Join({group, comps, post}); }
    //else if (there && inv) { out = Join({pre, w[0], G("existential"), group, s, comps, post}); }
    //else if (there) { out = Join({pre, G("existential"), group, s, comps, post}); }
    //else if (inv) { out = Join({pre, w[0], s, group, comps, post}); }
    //else { out = Join({pre, s, group, comps, post}); }
    //if (p.whadv) { out = Join({Word(p.whadv), Clause(Strip(t, p.whadv), QUEST)}); }
    //return out;

  //t without the adverb.wh wrapper h: where(QUESTION(x)) => QUESTION(x)
  static uint32_t Strip(uint32_t t, uint32_t h) {
    Term x = T(t);
    if (x.k != TK::App) { return t; }
    if (x.args[0] == h) { return x.args[1]; }
    std::vector<uint32_t> a(x.args.begin() + 1, x.args.end());
    a[0] = Strip(a[0], h);
    return MkApp(x.args[0], a);
  }

  /******************** QUESTIONS AND RELATIVES ***********************/
  //The question phrase in a meaning: what, which(dog), how much(wood). 0 if none
  static uint32_t FindWh(uint32_t t) {
    Term x = T(t);
    if (x.k == TK::Sym) { return HasType(t, "wh") ? t : 0; }
    if (x.k != TK::App) { return 0; }
    if (Arity(t) == 1 && (HasType(x.args[0], "wh.det") || HasType(x.args[0], "wh.degree"))) { return t; }  //which dog, how big
    for (int i = 1; i < x.args.size(); i++) { if (uint32_t w = FindWh(x.args[i])) { return w; } }
    return 0;
  }
  static bool Contains(uint32_t t, uint32_t part) {
    if (t == part) { return true; }
    for (uint32_t a : T(t).args) { if (Contains(a, part)) { return true; } }
    return false;
  }

  //A role's words as one phrase (grammar.txt embedded-what: ce que)
  static std::string RolePhrase(const char* role) {
    std::string out;
    for (const std::string& w : lex.Role(role)) { out += Sep(out) + w; }
    return out;
  }
  //The dictionary's word that makes a statement a question (question.marker: est-ce que), "" if the language has none
  static std::string Marker() {
    if (uint32_t q = tree.nodes[CORE(grammar_question)].live ? CORE(grammar_question) : 0) { return TypedWord(q, "question.marker", false); }
    return "";
  }
  bool asking = false;  //saying what a question word asks (où est le chien?: order question-be)
  std::string Asked(uint32_t t) {
    bool was = asking;
    asking = true;
    std::string s = Clause(t, QUEST);
    asking = was;
    return s;
  }

  /******************** ARTICLES ***********************/
  /* What English says with no article (dogs, water), where the language spoken has one for it (grammar.txt
     generic-article, partitive-article):
       a kind in general         le with the noun: the subject of a present (les chiens aboient, l'eau est froide), the
                                 object of generic-verbs (j'aime les pommes)
       some of a mass            de with le: je bois de l'eau
       none, after a denial      de alone, for a too: je ne mange pas de pommes, il n'y a pas de chien
     The words read back to the noun with its article, so what was said for what is kept (articled) and the round trip
     takes one for the other (SayMarked) */
  std::vector<std::pair<uint32_t, uint32_t>> articled;  //a noun phrase meant => as said
  struct Art { bool general = false, neg = false; std::string verb; } art;
  struct ArtScope {
    Speaker& s;
    Art was;
    ArtScope(Speaker& sp, bool general, bool neg, const std::string& verb) : s(sp), was(sp.art) { s.art = {general, neg, verb}; }
    ~ArtScope() { s.art = was; }
  };
  //Is t a noun with nothing saying how much of it (water, cold water), or more than one of it (dogs, big dogs: plural)?
  static bool BareNoun(uint32_t t, bool& plural) {
    if (T(t).k == TK::Sym) { return Sense(t) && BranchNode(t) == CORE(noun) && !Plural(t); }
    if (Arity(t) != 1) { return false; }
    if (IsTag(Head(t), "PLURAL")) { bool p = false; plural = true; return BareNoun(Arg(t, 0), p); }
    return IsAdjectival(Head(t)) && BareNoun(Arg(t, 0), plural);
  }
  std::string ArgNP(uint32_t t, bool subject) {
    bool plural = false;
    std::string gen = G("generic-article"), part = G("partitive-article");
    if (gen.empty() || t == gap) { return NP(t, subject); }
    uint32_t the = MkApp(WordOf(CORE(the)), {t});
    auto as = [&](uint32_t said) { if (!IsIn(std::pair{t, said}, articled)) { articled.push_back({t, said}); } };
    bool denied = !subject && art.neg && art.verb != G("copula");
    if (denied && Arity(t) == 1 && NodeOf(Head(t)) == CORE(a)) {  //je ne mange pas de pomme
      as(Arg(t, 0));
      determined = true;
      std::string w = NP(Arg(t, 0));
      determined = false;
      return Join({part, w});
    }
    if (!BareNoun(t, plural)) { return NP(t, subject); }
    if ((subject && art.general) || (!subject && lex.InRole("generic-verbs", art.verb))) { as(the); return NP(the); }
    if (denied) {
      determined = true;
      std::string w = NP(t);
      determined = false;
      return Join({part, w});
    }
    return plural ? NP(t, subject) : Join({part, NP(the)});
  }

  //A question: who ate it (subject: no inversion), what did you eat (the rest asked with a gap)
  std::string Question(uint32_t t) {
    Parts p = Peel(t);
    if (p.whadv) { return Clause(t, DECL); }
    uint32_t w = AskedWh(t);
    if (!w && (Marked(0, CORE(uninverted)))) { return Clause(Untag(t, "QUESTION"), DECL); }  //you love me? (FLAVOR)
    if (!w) { return Clause(t, QUEST); }
    if (SubjectOf(t) && Contains(SubjectOf(t), w)) { return Clause(Untag(t, "QUESTION"), DECL); }  //who ate it, the cover of which book is red
    if (Term c = T(p.core); lex.HasOrder("question-what") && p.present && !p.neg && !p.modal && c.k == TK::App && c.args.size() == 3 && NodeOf(c.args[0]) == CORE(being) && c.args[2] == w &&
        NodeOf(w) == CORE(what) && BranchNode(c.args[1]) != CORE(pronoun)) {  //qu'est-ce qu'un marteau?
      return Order("wh-question", {{"wh", Word(w)}, {"clause", Order("question-what", {{"marker", Marker()}, {"subject", NP(c.args[1], true)}})}});
    }
    //std::string front = NP(w);
    std::string front = T(w).k == TK::Sym && PipeOf(t, w) == 0 ? Word(w) : NP(w);  //que, not quoi (de quoi)
    uint32_t old = gap;
    gap = w;
    if (uint32_t pp = PipeOf(t, w); pp && Marked(pp, CORE(piped))) { front = PipeText(pp, front); gap = pp; }  //to whom did you talk (FLAVOR)
    std::string out = Order("wh-question", {{"wh", front}, {"clause", Asked(t)}});
    gap = old;
    return out;
  }
  //FindWh, but not inside a nested question: the one this question asks
  static uint32_t FindWhOut(uint32_t t) {
    Term x = T(t);
    if (x.k == TK::Sym) { return HasType(t, "wh") && !HasType(t, "adverb.wh") ? t : 0; }
    if (x.k != TK::App || IsTag(x.args[0], "QUESTION")) { return 0; }
    if (Arity(t) == 1 && (HasType(x.args[0], "wh.det") || HasType(x.args[0], "wh.degree"))) { return t; }  //which dog, how big
    for (int i = 1; i < x.args.size(); i++) { if (uint32_t w = FindWhOut(x.args[i])) { return w; } }
    return 0;
  }
  //The question phrase a question asks: searched below its own QUESTION tag
  static uint32_t AskedWh(uint32_t t) {
    Term x = T(t);
    if (x.k == TK::App && IsTag(x.args[0], "QUESTION")) { return FindWhOut(x.args[1]); }
    if (x.k == TK::App && (ClauseTag(x.args[0]) || IsClass(x.args[0], "modal"))) { return AskedWh(x.args[1]); }
    if (uint32_t w = FindWhOut(t)) { return w; }
    if (x.k == TK::App && x.args.size() >= 2 && (BranchNode(x.args[0]) == CORE(preposition) || BranchNode(x.args[0]) == CORE(adverb))) { return AskedWh(x.args[1]); }  //what did the dog see in the house?
    return 0;
  }

  //t without its tag g: QUESTION(PAST(x)) => PAST(x)
  static uint32_t Untag(uint32_t t, const char* g) {
    Term x = T(t);
    if (x.k != TK::App) { return t; }
    if (IsTag(x.args[0], g)) { return x.args[1]; }
    std::vector<uint32_t> a(x.args.begin() + 1, x.args.end());
    if (!a.empty() && (ClauseTag(x.args[0]) || IsClass(x.args[0], "modal"))) { a[0] = Untag(a[0], g); return MkApp(x.args[0], a); }
    return t;
  }

  //An embedded question: (I know) what you ate, who ate it, where you went
  std::string Embedded(uint32_t t) {  //t may carry its QUESTION tag
    Parts p = Peel(t);
    if (p.whadv) { t = Strip(t, p.whadv); }
    t = Untag(t, "QUESTION");
    uint32_t w = FindWhOut(t);
    if (p.whadv) { return Order("embedded", {{"wh", Word(p.whadv)}, {"clause", Clause(t, DECL)}}); }
    if (!w) { return Order("if-question", {{"clause", Clause(t, DECL)}}); }
    std::string what = NodeOf(w) == CORE(what) ? RolePhrase("embedded-what") : "", whats = what.empty() ? "" : RolePhrase("embedded-what-subject");
    if (SubjectOf(t) == w && !whats.empty()) { return Clause(Parser::Swap(t, w, MkTag(whats)), DECL); }  //je sais ce qui a mangé la pomme
    if (SubjectOf(t) && Contains(SubjectOf(t), w)) { return Clause(t, DECL); }
    std::string front = !what.empty() && !PipeOf(t, w) ? what : NP(w);  //je sais ce que tu as mangé
    uint32_t old = gap;
    gap = w;
    std::string out = Order("embedded", {{"wh", front}, {"clause", Clause(t, DECL)}});
    gap = old;
    return out;
  }

  //A relative clause: the dog that ate it, the apple (that) you ate, the man whose dog ran
  std::string Relative(uint32_t n, uint32_t clause, uint32_t relw = 0) {  //relw: the relative word as read (which)
    std::string head = NP(n);
    uint32_t old = gap;
    std::string out;
    std::function<uint32_t(uint32_t)> poss = [&](uint32_t t) -> uint32_t {  //POSSESSIVE(n, x) inside
      Term x = T(t);
      if (x.k == TK::App && IsTag(x.args[0], "POSSESSIVE") && x.args.size() == 3 && x.args[1] == n) { return t; }
      for (int i = 1; i < x.args.size(); i++) { if (uint32_t r = poss(x.args[i])) { return r; } }
      return 0;
    };
    std::function<uint32_t(uint32_t)> ofthe = [&](uint32_t t) -> uint32_t {  //of(the(x), n): the same as n's x
      Term x = T(t);
      if (OfThe(t) && x.args[2] == n) { return t; }
      for (int i = 1; i < x.args.size(); i++) { if (uint32_t r = ofthe(x.args[i])) { return r; } }
      return 0;
    };
    std::string rel = (opt & REL) || SubjectOf(clause) == n ? G("relative") : "";  //that, or nothing
    if (rel.empty() && Marked(relAs ? relAs : clause, CORE(that_said))) { rel = G("relative"); }  //the ball that the dog hit, kept (FLAVOR that-said)
    if (relw && Word(relw) != G("relative") && Marked(relw, CORE(own_word))) { rel = Word(relw); }  //the apple which you ate (FLAVOR)
    if (rel.empty() || (SubjectOf(clause) != n && rel == G("relative"))) { if (std::string ro = G("relative-object"); !ro.empty()) { rel = ro; } }  //la pomme que j'ai mangée: never left out
    if (uint32_t pp = PipeOf(clause, n); pp && Marked(pp, CORE(piped))) {  //the house in which I lived, the man the dog of whom ran (FLAVOR)
      gap = pp;
      std::string rw = relw && Sense(relw) ? Lower(tree.Spell(Sense(relw))) : G("relative");  //the relative word as read: in which, of whom
      if (std::string pw = G("relative-piped"); !pw.empty()) {  //la maison dans laquelle, l'homme à qui (grammar.txt relative-piped)
        uint32_t hs = ArgSense(n), k = hs ? tree.senses[hs].node : 0;
        //rw = k && CORE(person) && tree.Is(k, CORE(person)) ? G("relative-piped-person") : lex.Agreed(pw, "DET/" + AgreeOf(n));
        //if (AgreeOf(n).empty()) { rw = pw; }  //made l'homme avec lequel of a man, though la femme avec qui
        rw = k && CORE(person) && tree.Is(k, CORE(person)) ? G("relative-piped-person") : AgreeOf(n).empty() ? pw : lex.Agreed(pw, "DET/" + AgreeOf(n));
      }
      out = Order("relative", {{"head", head}, {"relative", PipeText(pp, rw)}, {"clause", Clause(clause, DECL)}});
    } else if (uint32_t ps = poss(clause)) {
      gap = ps;
      out = Order("relative-of", {{"head", head}, {"owner", NP(G("possessive").empty() ? MkApp(WordOf(CORE(the)), {Arg(ps, 1)}) : Arg(ps, 1))}, {"clause", Clause(clause, DECL)}});  //l'homme dont le chien a couru
    } else if (uint32_t of = ofthe(clause)) {  //the man the dog of whom ran => the man whose dog ran
      gap = of;
      out = Order("relative-of", {{"head", head}, {"owner", NP(G("possessive").empty() ? Arg(of, 0) : Arg(Arg(of, 0), 0))}, {"clause", Clause(clause, DECL)}});
    } else {
      gap = n;
      //bool subj = SubjectOf(clause) == n;
      //out = Order("relative", {{"head", head}, {"relative", (opt & REL) || subj ? G("relative") : ""}, {"clause", Clause(clause, DECL)}});
      out = Order("relative", {{"head", head}, {"relative", rel}, {"clause", Clause(clause, DECL)}});
    }
    gap = old;
    return out;
  }

  /******************** SENTENCES ***********************/
  //A whole meaning as a sentence (no capital or end mark)
  std::string Sentence(uint32_t t) {
    while (T(t).k == TK::Lam) { t = Norm(MkApp(t, {MkSym(SYM_GAP)})); }  //a verb phrase still waiting for its subject
    if (IsTag(Head(t), "VOCATIVE") && Arity(t) == 2) {  //yes, sir; John, sit down (form mark early-address: who first)
      bool early = Marked(t, CORE(early_address));
      return Order(early ? "address-first" : "address-last", {{"utterance", Sentence(Literal(Arg(t, 0)))}, {"address", NP(Arg(t, 1))}});
    }
    if (uint32_t l = Literal(t); l != t) { return Sentence(l); }  //can you sit? (SPEECH ACTS)
    if (std::string s; Stanced(t, s)) { return s; }  //fortunately, the dog ran (ATTITUDE)
    Term x = T(t);
    if (x.k == TK::App) {
      uint32_t h = x.args[0];
      int n = x.args.size() - 1;
      if (NodeOf(h) == CORE(in_order_to) && n == 2) { return Join({Sentence(x.args[1]), Clause(x.args[2], TO)}); }  //came to eat the pig
      if (BranchNode(h) == CORE(conjunction) && n >= 2) { if (const std::string s = OneClause(x); !s.empty()) { return s; } }  //in houses, in trees and in water
      if (BranchNode(h) == CORE(conjunction) && n == 2 && IsClause(x.args[1]) && IsClause(x.args[2])) {
        return Join({Sentence(x.args[1]), Word(h), IsClass(h, "conjunction") ? Sentence(x.args[2]) : Clause(x.args[2], DECL)});
      }
      if (BranchNode(h) == CORE(conjunction) && n == 1 && IsClause(x.args[1])) { return Join({Word(h), Sentence(x.args[1])}); }  //but he was kind: said on from the last
      if (BranchNode(h) == CORE(interjection)) { return n ? Word(h) + ", " + Sentence(x.args[1]) : Word(h); }  //yes, a hammer is a tool
      if (n == 2 && Sense(h) && IsTag(Head(x.args[1]), "QUESTION") && IsClause(x.args[2])) {  //what happened after the cat ran?
        return Join({Sentence(x.args[1]), Word(h), Clause(x.args[2], DECL)});
      }
      if (IsTag(h, "QUESTION") || Peel(t).question) { return Question(t); }
    }
    if (IsClause(t)) {
      Parts p = Peel(t);
      bool tenseless = !p.past && !p.present && !p.future && !p.modal && !p.command && !p.question;
      if (tenseless && p.mods.empty() && IsGap(SubjectOf(t))) { return VP(t, GER); }  //eating apples: no one, no time
      return Clause(t, DECL);
    }
    return NP(t);
  }

  //Capital first letter, end mark (a rise or a pause: grammar.txt)
  static std::string Finish(std::string s, bool question) {
    if (s.empty()) { return s; }
    s = lex.Sounds(s);  //l'homme, au (grammar.txt elided, contracted)
    //s[0] = std::toupper((unsigned char)s[0]);
    //for (char& c : s) { if (std::isalnum((unsigned char)c)) { c = std::toupper((unsigned char)c); break; } }  //*He* ran
    for (size_t i = 0; i < s.size(); i++) { if (std::isalnum((unsigned char)s[i]) || (unsigned char)s[i] >= 0xC0) { Capital(s, i); break; } }  //*He* ran, À qui (Sym.h)
    //return s + (question ? "?" : ".");
    std::string out;  //the mark where the grammar says (grammar.txt order asked / told: rise, pause), written against its sentence
    for (const std::string& w : Ordered(question ? "asked" : "told", {{"sentence", s}})) { out += w; }
    return out;
  }
  static bool Asks(uint32_t t) {
    Parts p = Peel(t);
    if (!p.question && !p.whadv && T(t).k == TK::App && T(t).args.size() == 3 && (NodeOf(T(t).args[0]) == CORE(if_) || NodeOf(T(t).args[0]) == CORE(because) || NodeOf(T(t).args[0]) == CORE(when))) { return Asks(T(t).args[1]); }  //does a bird fly if it has wings? did he give it because ...?
    return p.question || p.whadv;
  }

  //The meaning text reads back to, in the context (one sentence)
  uint32_t ReadBack(const std::string& text, bool& full) const {
    //std::vector<std::string> toks = lex.Phrases(lex.Numbers(Tokenize(text)));
    std::vector<std::string> toks = Tokenize(text, true);  //commas kept: a pause the reading weighs (sit down, John)
    std::erase_if(toks, [](const std::string& w) { return w == "." || w == "!"; });
    toks = lex.Phrases(lex.Numbers(toks));
    Scratch tried;  //(Term.h LETTING TERMS GO)
    Parser pr;
    pr.base = ctx;
    Result r = pr.Parse(toks);
    full = r.Full();
    //if (fl) { *fl = full ? Extract(toks, r.pieces[0]) : Flavor{}; }  //how it reads (FLAVOR phase 0)
    tried.Keep(r.pieces);
    tried.End();
    return r.pieces.empty() ? 0 : r.pieces[0];
  }

  //A fragment of a meaning that didn't parse whole, as said (no candidates: there's no whole meaning to read back)
  std::string Piece(uint32_t t) {
    opt = 0;
    gap = 0;
    return Sentence(t);
  }

  //(Phase 0: candidates ranked by the flavor each read back to)
  ///* The canonical text for a meaning: the shortest candidate that reads back to it. exact: one did. With a flavor
  //   (Flavor.h: how it's to be said), the one that reads back to it, or nearest it (fewest marks apart), shortest
  //   among those: neutral is the canonical text, and the first candidate reading back with no marks ends the search */
  //std::string Say(uint32_t t, bool& exact, const Flavor& want_fl = {}) {
  //  t = Existential(t);  //there was a dog: said with there (Clause)
  //  std::string want = TermStr(CanonTerm(t), true);
  //  std::vector<std::string> cands;
  //  for (int o = 0; o < 16; o++) {
  //    opt = o;
  //    gap = 0;
  //    std::string s = Finish(Sentence(t), Asks(t) || IsTag(Head(t), "QUESTION"));
  //    if (std::find(cands.begin(), cands.end(), s) == cands.end()) { cands.push_back(s); }
  //  }
  //  //Shortest first, but active voice before passive: a passive with by only when no active wording reads back
  //  std::ranges::stable_sort(cands, [&](const std::string& a, const std::string& b) {
  //    bool pa = a.find(" by ") != std::string::npos, pb = b.find(" by ") != std::string::npos;
  //    if (pa != pb) { return !pa; }
  //    return a.size() < b.size();
  //  });
  //  std::string best;  //the nearest the flavor wanted, so far (FLAVOR)
  //  int off = -1;
  //  for (const std::string& s : cands) {
  //    bool full;
  //    Flavor fl;
  //    uint32_t back = ReadBack(s, full, &fl);
  //    std::string hit;
  //    if (full && TermStr(CanonTerm(back), true) == want) { hit = s; }
  //    std::string low = s;  //X is even: the capital is ours (Finish), not a name's
  //    low[0] = std::tolower((unsigned char)low[0]);
  //    if (hit.empty() && low != s) {
  //      back = ReadBack(low, full, &fl);
  //      bool formula = Strong(low.substr(0, low.find(' ')));  //f(n + 1) = 1: math keeps its letters' case (Notation.h)
  //      if (full && TermStr(CanonTerm(back), true) == want) { hit = formula ? low : s; }
  //    }
  //    if (hit.empty()) { continue; }
  //    int m = fl.Mismatch(want_fl);
  //    if (off < 0 || m < off) { best = hit; off = m; }
  //    if (!m) { break; }
  //  }
  //  if (off >= 0) { exact = true; return best; }
  //  exact = false;
  //  return cands.front();  //none reads back: the shortest
  //}
  //Every wording tried for t, with the marks wanted (marked): shortest first, active before a passive with by
  std::vector<std::string> Cands(uint32_t t) {
    attention.Poll();  //Interrupt.h
    t = Existential(t);  //there was a dog: said with there (Clause)
    std::vector<std::string> cands;
    for (int o = 0; o < OPTS; o++) {
      opt = o;
      gap = 0;
      uint32_t said = Literal(IsTag(Head(t), "VOCATIVE") ? Arg(t, 0) : t);  //sit down, John: as what's said to them; can you sit? (SPEECH ACTS)
      std::string s = Finish(Sentence(t), Asks(said) || IsTag(Head(said), "QUESTION"));
      if (std::find(cands.begin(), cands.end(), s) == cands.end()) { cands.push_back(s); }
    }
    //Shortest first, but active voice before passive: a passive with by only when no active wording reads back
    std::ranges::stable_sort(cands, [&](const std::string& a, const std::string& b) {
      bool pa = a.find(" by ") != std::string::npos, pb = b.find(" by ") != std::string::npos;
      if (pa != pb) { return !pa; }
      return a.size() < b.size();
    });
    return cands;
  }
  /* t with the pronouns and determiners the language spoken has one word for (il: it, him; son: his, her, its) made
     one, for comparing what a wording reads back to: which it is isn't said */
  static uint32_t SameSaid(uint32_t t) {
    Term x = T(t);
    if (x.k == TK::Sym) {
      uint32_t n = NodeOf(t), b = n ? tree.BranchNode(n) : 0;
      if (!b || (b != CORE(pronoun) && b != CORE(determiner))) { return t; }
      uint32_t s = tree.WordFor(n, language), low = n;
      for (uint32_t o : s ? tree.WordSenses(Lower(tree.Spell(s)), language) : std::vector<uint32_t>{}) {
        uint32_t on = tree.senses[o].node;
        if (tree.BranchNode(on) == b && on < low && !HasType(t, "relative")) { low = on; }
      }
      return low == n ? t : WordOf(low);
    }
    if (x.k != TK::App) { return t; }
    std::vector<uint32_t> a;
    for (int i = 1; i < x.args.size(); i++) { a.push_back(SameSaid(x.args[i])); }
    return MkApp(SameSaid(x.args[0]), a);
  }
  //The first of Cands that reads back to t, with the marks wanted. exact: one did (else the shortest)
  std::string SayMarked(uint32_t t, bool& exact) {
    std::string want = TermStr(CanonTerm(Existential(t)), true);
    uint32_t iro = Unironic(t);  //said sarcastically: it reads as the praise (ATTITUDE)
    std::string want2 = iro != t ? TermStr(CanonTerm(Existential(iro)), true) : want;
    articled.clear();
    std::vector<std::string> cands = Cands(t);
    uint32_t arts = Existential(t);  //as said with the language's articles (ARTICLES)
    for (auto& [meant, said] : articled) { arts = Parser::Swap(arts, meant, said); }
    std::string want3 = TermStr(SameSaid(CanonTerm(arts)), true);
    bool same = Gendered();
    for (const std::string& s : cands) {
      bool full;
      uint32_t back = Unelided(ReadBack(s, full));
      if (full && (TermStr(CanonTerm(back), true) == want || TermStr(CanonTerm(back), true) == want2)) { exact = true; return s; }
      if (full && same && TermStr(SameSaid(CanonTerm(back)), true) == want3) { exact = true; return s; }
      std::string low = s;  //X is even: the capital is ours (Finish), not a name's
      low[0] = std::tolower((unsigned char)low[0]);
      if (low == s) { continue; }
      back = ReadBack(low, full);
      bool formula = Strong(low.substr(0, low.find(' ')));  //f(n + 1) = 1: math keeps its letters' case (Notation.h)
      if (full && TermStr(CanonTerm(back), true) == want) { exact = true; return formula ? low : s; }
    }
    exact = false;
    return cands.front();  //none reads back: the shortest
  }
  /* The canonical text for a meaning: the shortest candidate that reads back to it. exact: one did. With a flavor
     (Flavor.h: how it's to be said), its choices made where it marks them (FLAVOR); if no wording with them reads
     back, the canonical one */
  std::string Say(uint32_t t, bool& exact, const Flavor& want_fl = {}) {
    Scratch tried;  //every wording's terms: only the words are wanted (Term.h LETTING TERMS GO)
    auto was = marked;
    marked = Resolve(t, want_fl);
    std::string s = SayMarked(t, exact);
    if (!exact && !want_fl.Neutral()) { marked.clear(); s = SayMarked(t, exact); }
    marked = was;
    return s;
  }

  /* How text was said, as the flavor of t, its meaning (read in the context): the fewest marks that make Say give just
     its words (SpokenWords). The choices are those Speak asks about saying t (Marked, probed), and those a choice opens
     (passive: its by). Every set of up to EXHAUSTIVE marks is tried; past that, the nearest set found (fewest words
     apart: WordDistance) grows a mark at a time, the one bringing it nearest, while that helps. Neutral if none does
     (Tai::Verbatim then says so)
     //PROBLEM: Extract's search tries up to MAX_MARKS of MAX_CHOICES choices (done: exhaustive to EXHAUSTIVE, then
     //greedy by word distance; a choice still has to bring the words nearer by itself to be found past that) */
  //static constexpr int MAX_MARKS = 3;
  static constexpr int EXHAUSTIVE = 2;
  static constexpr int MAX_CHOICES = 64;
  //Words apart: the fewest insertions, deletions and replacements of words making a into b (Levenshtein)
  static int WordDistance(const std::vector<std::string>& a, const std::vector<std::string>& b) {
    std::vector<int> row(b.size() + 1);
    for (int j = 0; j <= b.size(); j++) { row[j] = j; }
    for (int i = 1; i <= a.size(); i++) {
      int diag = row[0];
      row[0] = i;
      for (int j = 1; j <= b.size(); j++) {
        int up = row[j];
        row[j] = std::min({row[j] + 1, row[j - 1] + 1, diag + (a[i - 1] == b[j - 1] ? 0 : 1)});
        diag = up;
      }
    }
    return row[b.size()];
  }
  /* The words of text to compare a wording with: as spoken, or, in a language whose words change their sounds together
     (c'est, l'homme, du: Lexicon.h SOUNDS), taken apart as they're read, so the text may be either */
  static std::vector<std::string> WordsOf(const std::string& text) {
    if (lex.elideOf.empty()) { return SpokenWords(text); }
    std::string s;
    for (const std::string& w : Tokenize(text)) { s += w + " "; }
    return SpokenWords(s);
  }
  Flavor Extract(const std::string& text, uint32_t t) {
    Scratch tried;  //(Term.h LETTING TERMS GO)
    auto was = marked;
    std::vector<std::string> heard = WordsOf(text);
    hearing = &heard;  //choices only where their cue was heard (CONTRAST AND EMPHASIS)
    struct Unhear { const std::vector<std::string>*& h; ~Unhear() { h = nullptr; } } unhear{hearing};
    using Choice = std::pair<uint32_t, uint32_t>;  //the term, the feature
    std::vector<Choice> pts;
    std::map<std::vector<Choice>, std::vector<std::string>> memo;  //what each set of marks gives: the openings pass makes each single one's
    auto gen = [&](const std::vector<Choice>& ms, bool rec) {
      marked.clear();
      for (auto [x, f] : ms) { marked[x].push_back(f); }  //set either way: SayMarked says by them after
      if (auto it = memo.find(ms); it != memo.end() && !rec) { return it->second; }
      std::vector<Choice> got;
      probe = rec ? &got : nullptr;
      std::vector<std::string> cs = Cands(t);
      probe = nullptr;
      //for (const Choice& c : got) { if (std::ranges::find(pts, c) == pts.end() && pts.size() < MAX_CHOICES) { pts.push_back(c); } }
      for (const Choice& c : got) {  //only on the meaning's own terms: one Speak made up (can you please sit?: its please) can't carry a mark
        std::vector<uint8_t> at;
        if (c.first && c.first != t && !PathTo(t, c.first, at)) { continue; }
        if (!IsIn(c, pts) && pts.size() < MAX_CHOICES) { pts.push_back(c); }
      }
      memo[ms] = cs;
      return cs;
    };
    gen({}, true);
    std::vector<int> opener(pts.size(), -1);  //the choice that opened each (focus opens pseudo-cleft), -1 none
    for (int i = 0; i < pts.size(); i++) {  //choices a choice opens
      int had = pts.size();
      gen({pts[i]}, true);
      for (int j = had; j < pts.size(); j++) { opener.push_back(i); }
    }
    std::vector<Choice> cur, best, near;  //near: the set whose wordings come nearest the words heard
    int nearD = 1 << 30;
    bool found = false;
    auto apart = [&](const std::vector<std::string>& cs) {  //how far what Say would give is: its first candidate, shortest (no parse)
      //int d = 1 << 30;
      //for (const std::string& c : cs) { d = std::min(d, WordDistance(WordsOf(c), heard)); }
      //return d;
      return cs.empty() ? 1 << 30 : WordDistance(WordsOf(cs.front()), heard);
    };
    std::function<void(int, int)> pick = [&](int from, int left) {  //every set of left more choices after from
      if (found) { return; }
      if (!left) {
        std::vector<std::string> cs = gen(cur, false);
        if (int d = apart(cs); d < nearD) { nearD = d; near = cur; }
        if (std::ranges::none_of(cs, [&](const std::string& c) { return WordsOf(c) == heard; })) { return; }
        bool ok;
        std::string w = SayMarked(t, ok);  //said so only if it's the one Say gives: shorter ones don't read back
        if (ok && WordsOf(w) == heard) { found = true; best = cur; }
        return;
      }
      for (int i = from; i < pts.size() && !found; i++) {
        cur.push_back(pts[i]);
        pick(i + 1, left - 1);
        cur.pop_back();
      }
    };
    //for (int k = 0; k <= MAX_MARKS && !found; k++) { pick(0, k); }
    //for (int k = 0; k <= EXHAUSTIVE && !found; k++) { pick(0, k); }
    /* Every set of up to EXHAUSTIVE (two) marks, but pairs only of choices that bring the words nearer alone (useful),
       or of a choice and one it opens: each clause offers topic and focus on every noun phrase (INFORMATION STRUCTURE),
       too many to pair blindly */
    pick(0, 0);
    int d0 = nearD;
    std::vector<bool> useful(pts.size());
    for (int i = 0; i < pts.size() && !found; i++) {
      cur = {pts[i]};
      int before = nearD;
      auto nb = near;
      nearD = 1 << 30;
      pick(0, 0);  //its own distance (nearD), kept as the nearest only if nearer than the best so far
      useful[i] = nearD < d0;
      if (nearD >= before) { nearD = before; near = nb; }
    }
    for (int i = 0; i < pts.size() && !found; i++) {
      for (int j = i + 1; j < pts.size() && !found && EXHAUSTIVE >= 2; j++) {
        if (!(useful[i] && useful[j]) && opener[j] != i) { continue; }
        cur = {pts[i], pts[j]};
        pick(0, 0);
      }
    }
    cur = near;
    std::set<std::pair<std::vector<Choice>, int>> probed;  //choices opened in a context, looked for once
    while (!found && nearD > 0 && cur.size() < pts.size()) {  //more marks: the one bringing the words nearest, while one does
      int bestD = nearD;
      if (int had = pts.size(), by = cur.empty() ? -1 : std::ranges::find(pts, cur.back()) - pts.begin(); !cur.empty()) {  //what those made open together (asked and pleasing: please's register)
        gen(cur, true);
        for (int j = had; j < pts.size(); j++) { opener.push_back(by); }
      }
      //Choice add{0, 0};
      //for (const Choice& c : pts) {
      //  if (std::ranges::find(cur, c) != cur.end()) { continue; }
      //  cur.push_back(c);
      //  if (int d = apart(gen(cur, false)); d < bestD) { bestD = d; add = c; }
      //  cur.pop_back();
      //}
      //if (!add.second) { break; }
      //cur.push_back(add);
      std::vector<Choice> add;  //a choice, or one with a choice it opens (emphasis and worded: the dog didn't even run)
      auto has = [&](const Choice& c) { return IsIn(c, cur); };
      auto opened = [&](int k) { return opener[k] >= 0 && has(pts[opener[k]]); };  //opened by a choice made already
      for (int i = 0, n = pts.size(); i < n; i++) {  //what a choice opened by those made opens beside them (would you kindly sit?: asked, please, then its register)
        if (has(pts[i]) || !opened(i) || probed.contains({cur, i})) { continue; }
        probed.insert({cur, i});
        int had = pts.size();
        cur.push_back(pts[i]);
        gen(cur, true);
        cur.pop_back();
        for (int j = had; j < pts.size(); j++) { opener.push_back(i); }
      }
      for (int i = 0; i < pts.size(); i++) {
        if (has(pts[i])) { continue; }
        for (int j = -1; j < (int)pts.size(); j++) {
          //if (j >= 0 && (opener[j] != i || has(pts[j]))) { continue; }
          if (j >= 0 && (has(pts[j]) || j == i || !(opener[j] == i || opened(j)))) { continue; }  //would you please sit?: asked and please, then polite and willing
          std::vector<Choice> more = {pts[i]};
          if (j >= 0) { more.push_back(pts[j]); }
          cur.insert(cur.end(), more.begin(), more.end());
          if (int d = apart(gen(cur, false)); d < bestD) { bestD = d; add = more; }
          cur.resize(cur.size() - more.size());
        }
      }
      if (add.empty()) { break; }
      cur.insert(cur.end(), add.begin(), add.end());
      nearD = bestD;

      if (!nearD) { pick(0, 0); }  //as near as can be: said so by Say itself?
    }
    //if (getenv("TAI_DEBUG")) { for (auto [x, f] : pts) { std::cerr << "choice " << TermStr(x) << " " << tree.Name(f) << "\n"; } for (auto [x, f] : near) { std::cerr << "near " << tree.Name(f) << " d" << nearD << "\n"; } std::cerr << "found " << found << " heard " << heard.size() << "\n"; for (auto [x, f] : best) { std::cerr << "best " << tree.Name(f) << "\n"; } }  //FOR TESTING
    marked = was;
    Flavor fl;
    for (auto [x, f] : best) {
      Mark m;
      m.feat = f;
      if (uint32_t up = tree.nodes[f].parent; up && up != CORE(pragmatic) && up != CORE(form_flavor) && tree.IsAnc(up, CORE(flavor))) { m.feat = up; m.val = f; }  //indirect:asked
      if (CORE(stance_adverb) && tree.nodes[f].parent == CORE(stance_adverb)) { m.feat = CORE(stance); m.val = f; }  //stance:fortunately (ATTITUDE)
      if (CORE(goodness) && tree.IsAnc(f, CORE(goodness)) && tree.Flag(f, "high")) { m.feat = CORE(sarcastic); m.val = f; }  //sarcastic:great
      if (tree.PropOf(f, "opposite")) { m.feat = CORE(sarcastic); m.val = f; }  //sarcastic:loving (I just love waiting)
      if (x && x != t && !PathTo(t, x, m.at)) { continue; }
      fl.Add(m);
    }
    return fl;
  }
};

/******************** CANONICAL MEANING ***********************/
//There were three pigs: there(PAST(be(_, X))) => PAST(existing(X)), anywhere in t
inline uint32_t Existential(uint32_t t) {
  Term x = terms.Get(t);
  if (x.k != TK::App) { return t; }
  if (x.args.size() == 2 && Speaker::NodeOf(x.args[0]) == CORE(there)) {
    Term c = terms.Get(x.args[1]);
    if (c.k == TK::App && c.args.size() == 2 && Speaker::ClauseTag(c.args[0])) {
      Term b = terms.Get(c.args[1]);
      std::string err;
      uint32_t ex = tree.Find("existing", err);
      if (ex && b.k == TK::App && b.args.size() == 3 && Speaker::NodeOf(b.args[0]) == CORE(being) && Speaker::IsGap(b.args[1])) {
        return MkApp(c.args[0], {MkApp(NodeWord(ex), {Existential(b.args[2])})});
      }
    }
  }
  std::vector<uint32_t> a;
  for (int i = 1; i < x.args.size(); i++) { a.push_back(Existential(x.args[i])); }
  return MkApp(x.args[0], a);
}

inline uint32_t CanonTerm(uint32_t t) {
  t = Existential(t);
  Term x = terms.Get(t);
  if (x.k == TK::Sym) {
    if (!x.s) { return t; }
    uint32_t n = tree.senses[x.s].node;
    //Number words => their value (two => 2), so digits and words mean the same
    std::string err;
    uint32_t number = tree.Find("number@determiner", err);
    if (number && tree.IsAnc(n, number)) {
      const Prop* v = tree.PropOf(n, "value");
      if (v && v->range && v->lo == v->hi) { return MkTag(Lexicon::NumStr(v->typ)); }
      if (v && v->range) { return MkTag(Lexicon::AmountStr({v->lo, v->typ, v->hi})); }
    }
    uint32_t c = tree.nodes[n].name;  //synonyms => the concept's name sense
    return AsMany(SenseWord(c), t);  //another girl stays another
  }
  if (x.k != TK::App) { return t; }
  std::vector<uint32_t> a;
  for (int i = 1; i < x.args.size(); i++) { a.push_back(CanonTerm(x.args[i])); }
  uint32_t h = CanonTerm(x.args[0]);
  //Relative words all mean that: the man who I saw = the man that I saw
  if (Speaker::IsClass(x.args[0], "relative") && a.size() == 2) {
    std::string rw = lex.RoleWord("relative");  //grammar.txt
    for (uint32_t s : tree.WordSenses(rw, language)) {
      for (auto [ti, w] : tree.senses[s].types) { if (wtypes.types[ti].cls == "relative") { h = CanonTerm(MkWord(syms.Get(rw), s)); } }
    }
  }
  //The x of y = y's x, when x has the: the dog of the man = the man's dog (a picture of the dog isn't the dog's picture)
  if (a.size() == 2 && Speaker::OfThe(MkApp(x.args[0], {x.args[1], x.args[2]}))) {
    Term th = terms.Get(a[0]);
    return MkApp(MkTag("POSSESSIVE"), {a[1], th.args[1]});
  }
  //A negated predicate is a negated statement: being(x, not(y)) => not(being(x, y)) (the dog is not big). The same
  //for how often: being(a(dog), sometimes(a(tool))) => sometimes(being(a(dog), a(tool)))
  if (a.size() == 2 && (Speaker::NodeOf(h)) == CORE(being)) {
    Term p = terms.Get(a[1]);
    if (p.k == TK::App && p.args.size() == 2 && (Speaker::IsClass(p.args[0], "negation") || Speaker::HasType(p.args[0], "adverb.freq"))) {
      return MkApp(p.args[0], {MkApp(h, {a[0], p.args[1]})});
    }
  }
  //Tags (and modals, not) on a modified clause move out past the modifier: in(PAST(x), y) => PAST(in(x, y))
  std::string b = Speaker::Branch(x.args[0]);
  //A place that's a thing's name too (home(PAST(run(John))): ran home), as an adverb
  if (a.size() == 1 && b == "noun" && Speaker::IsClause(a[0])) { b = "adverb"; }
  if (!a.empty() && (b == "preposition" || b == "adverb") && !Speaker::IsClass(x.args[0], "negation") && !Speaker::HasType(x.args[0], "adverb.wh")) {
    Term in = terms.Get(a[0]);
    if (in.k == TK::App && in.args.size() == 2) {
      uint32_t ih = in.args[0];
      bool lift = Speaker::ClauseTag(ih) && !Speaker::IsTag(ih, "COMMAND");  //QUESTION too: for(QUESTION(x), what)
      lift = lift || Speaker::IsClass(ih, "modal") || (Speaker::IsClass(ih, "negation") && Speaker::IsClause(in.args[1]));
      lift = lift || (a.size() == 2 && Speaker::HasType(ih, "adverb.wh"));  //at(how(QUESTION(x)), the(end)): how did ... at the end?
      if (lift && Speaker::IsClause(in.args[1])) {
        a[0] = in.args[1];
        return MkApp(ih, {CanonTerm(MkApp(h, a))});
      }
    }
  }
  return MkApp(h, a);
}

//Do two utterances mean the same (their terms in normal form), and, withFlavor, say it the same way (Flavor.h)?
inline bool Same(const Utterance& a, const Utterance& b, bool withFlavor) {
  return CanonTerm(a.term) == CanonTerm(b.term) && (!withFlavor || a.flavor == b.flavor);
}
//What Speaker remembers terms by (Term.h LETTING TERMS GO)
inline const bool HOLD_SPEAKER = (terms.holders.push_back([](const TermMap::Visit& f) {
  for (auto& [p, t] : Speaker::refers) { t = f(t); }
  for (uint32_t& t : Speaker::spoken) { t = f(t); }
  if (Speaker::probe) { for (auto& [t, x] : *Speaker::probe) { t = f(t); } }
}), terms.forgets.push_back([](uint32_t at) {
  for (auto* s : {&Speaker::literals, &Speaker::chosen, &Speaker::stancing}) { s->erase(s->lower_bound(at), s->end()); }
}), true);
