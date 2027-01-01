#pragma once
#include <algorithm>
#include "Notation.h"
#include "Rewrite.h"
#include <cmath>
#include <functional>
#include <iostream>
#include <map>
#include <set>
#include <sstream>
#include <string>
#include <unordered_map>
#include <vector>
#include "Tree.h"
#include "Construct.h"

/******************** LEXICON ***********************/
/* Data/dict.bin       the dictionary as an IS-A type tree (binary), see Tree.h
   A language's grammar is data in Data/lang/<language> (en: English), read by Lexicon::Load:
     types.txt         word types (thing, action.trans, determiner, ...), see Types.h
     irregular.txt     irregular inflections (was => be PAST)
     morphology.txt    word endings, one table for reading and writing (MORPHOLOGY), a / an, guessing unknown words
     grammar.txt       grammar words by role (GRAMMAR WORDS): person and number, relatives, verbs' finite forms
   PROBLEM: one grammar is read at a time (grammar); words of another language need its types.txt alongside
   The lexicon turns a token into every (category, meaning) it can have */

//One reading of a surface form: lemma + inflection
struct Analysis {
  std::string lemma;
  std::vector<uint32_t> tags;  //wrapping tags, innermost first
  uint32_t swap = 0;           //category atom replacing S (Sb bare, Sing -ing, Sen participle), 0 = none
  std::string need;            //word class needed: "verb", "nonverb", "thing", "adjective", or "" (any)
  bool operator<(const Analysis& o) const { return std::tie(lemma, tags, swap, need) < std::tie(o.lemma, o.tags, o.swap, o.need); }
};

struct LexItem {
  uint32_t cat = 0, term = 0;
  float weight = 1;
  std::string type;
};

/* MENTIONED WORDS: words spoken of, not used (fairy tales begin with “once upon a time”): one token, and one symbol in a meaning, the words in
   curly quotes, _ for spaces. Which words are is worked out where it matters (TAI.h Mentions1), since a voice has no quotes */
inline const std::string MENTION_L = "\xE2\x80\x9C", MENTION_R = "\xE2\x80\x9D";
inline bool IsMention(const std::string& w) { return w.size() > 6 && w.starts_with(MENTION_L) && w.ends_with(MENTION_R); }
inline std::string MentionOf(std::string words) { std::ranges::replace(words, ' ', '_'); return MENTION_L + words + MENTION_R; }
//The words of a mention: “once_upon_a_time” => once upon a time
inline std::string MentionedIn(const std::string& w) { std::string s = w.substr(MENTION_L.size(), w.size() - MENTION_L.size() - MENTION_R.size()); std::ranges::replace(s, '_', ' '); return s; }
//A formula token ($...$, Token.h) and what it means: Math.h reads it (an expression: NP; a relation: S)
inline bool IsFormula(const std::string& tok) { return tok.size() > 2 && tok.front() == '$' && tok.back() == '$'; }
inline std::function<void(const std::string&, std::vector<LexItem>&)> formulaItems;
constexpr float UNKNOWN_W = 0.1f;  //weight of the guessed sense for a word not in the lexicon
constexpr float GUESS_VERB_W = 0.5f;
  static constexpr float GUESS_SENT_W = 0.5f;  //fewer verbs take a clause
constexpr float ROLE_W = 0.5f;         //a known word in a role the tree doesn't give it (fly as a thing), relative to an unknown word
constexpr float GUESS_WHOLE_W = 0.3f;  //an unknown -s word kept whole (news), relative to as a plural
constexpr float GUESS_CAPITAL_W = 0.3f; //a word with a capital as many of a thing (Wugs), not a name: less than a verb that doesn't agree costs
constexpr float GUESS_PAST_W = 0.03f;  //a past form as a thing (the accused): hardly ever (fell into the water and jumped: not two things)
constexpr float GUESS_MOD_W = 0.3f;   //a bare unknown word describing a thing (net profit), relative to as a thing  //a bare unknown word as a verb, relative to as a thing

inline bool IsVerbClass(const std::string& cls) { return cls == "action" || cls == "aux"; }

inline bool ClassFits(const std::string& need, const std::string& cls) {
  if (need.empty()) { return true; }
  if (need == "verb") { return IsVerbClass(cls); }
  if (need == "nonverb") { return !IsVerbClass(cls); }
  if (need == "determiner" && cls == "relative") { return true; }  //laquelle: lequel agrees so too
  if (need == "determiner" && cls == "wh") { return true; }  //quelle: quel agrees as a determiner does (French; no English word has the need)
  return need == cls;
}

/******************** INFLECTION TAGS ***********************/
//Turns tag names into an Analysis. BARE, PARTICIPLE and ING change the category instead of wrapping
/* A form may be qualified (FORM/QUALIFIER: PRESENT/3p, ADJ/f, PARTICIPLE/fp): a person or an agreement, written
   by its own endings and irregular forms (Speak.h AGREEMENT) and read as the plain form: what a meaning keeps.
   Agreement forms of words that aren't verbs or nouns (ADJ adjective, DET determiner) wrap nothing */
inline std::string FormBase(const std::string& tag) { return tag.substr(0, tag.find('/')); }
inline bool AddTag(Analysis& a, const std::string& qtag) {
  std::string need, tag = FormBase(qtag);
  if (tag == "ADJ" || tag == "DET") {  //grande: grand, la: le
    need = tag == "ADJ" ? "adjective" : "determiner";
    if (!a.need.empty() && a.need != need) { return false; }
    a.need = need;
    return true;
  }
  if (tag == "PLURAL") { need = "thing"; }
  //else if (tag == "PRESENT" || tag == "PAST" || tag == "BARE" || tag == "PARTICIPLE" || tag == "ING") { need = "verb"; }
  else if (tag == "PRESENT" || tag == "PAST" || tag == "BARE" || tag == "PARTICIPLE" || tag == "ING" || tag == "IMPERFECT" || tag == "IMPERATIVE" || tag == "FUTURE" || tag == "CONDITIONAL" || tag == "SUBJUNCTIVE") { need = "verb"; }
  else if (tag == "COMPARATIVE" || tag == "SUPERLATIVE") { need = "adjective"; }
  else { return false; }
  if (!a.need.empty() && a.need != need) { return false; }
  a.need = need;
  if (tag == "BARE") { a.swap = CAT_SB; }
  else if (tag == "PARTICIPLE") { a.swap = CAT_SEN; }
  else if (tag == "ING") { a.swap = CAT_SING; }
  else if (tag == "IMPERATIVE") { a.swap = CAT_SB; }  //mange, mangez: a bare verb, as a command is
  else if (tag == "IMPERFECT") { a.tags.push_back(syms.Get("PROGRESSIVE")); a.tags.push_back(syms.Get("PAST")); }  //il courait: he was running (states: Parser.h Settle)
  else if (tag == "SUBJUNCTIVE") { a.tags.push_back(syms.Get("PRESENT")); }  //il faut que tu manges: read as the present, never said
  else { a.tags.push_back(syms.Get(tag)); }
  return true;
}

inline Analysis Tagged(const std::string& lemma, const std::string& tag) {
  Analysis a{lemma};
  AddTag(a, tag);
  return a;
}

//Stem of an unknown word once a suffix is removed: zorpping => zorp. Doubled l/s/f/z are usually part of the word (kill, pass)
inline std::string GuessStem(const std::string& low, int suflen) {
  std::string base = low.substr(0, low.size() - suflen);
  int n = base.size();
  if (n > 2 && base[n - 1] == base[n - 2] && !std::string("aeioulsfz").contains(base[n - 1])) { base.pop_back(); }
  return base;
}

struct Lexicon {
  std::unordered_map<std::string, std::vector<Analysis>> irregular;  //key: lowercase form

  bool Load(const std::string& dir) {
    wordKnown = [this](const std::string& w) {  //formulas (Notation.h Weak): AB isn't a word, is is
      for (const Analysis& a : Analyze(Lower(w))) { if (!tree.SensesOf(a.lemma).empty()) { return true; } }
      return irregular.contains(Lower(w));
    };
    LoadNames(LangDir(dir) + "/names.txt");
    //return wtypes.Load(dir + "/types.txt") && tree.Load(dir + "/dict.bin") && LoadIrregular(dir + "/irregular.txt") && notation.Load(dir + "/notation.txt") && LoadAlgebra(dir + "/algebra.txt");  //algebra.txt is written math: after notation
    std::string g = LangDir(dir);  //the grammar: per language
    //word order first: types.txt's slashes take their directions from grammar.txt's orders (Types.h DIRECTIONS)
    if (!LoadGrammar(g + "/grammar.txt")) { return false; }
    wtypes.orders = &orders;
    stressMark = RoleWord("stress");
    return wtypes.Load(g + "/types.txt") && tree.Load(dir + "/dict.bin") && LoadIrregular(g + "/irregular.txt") && LoadMorphology(g + "/morphology.txt") && cons.Load(g + "/constructions.txt") &&
           notation.Load(dir + "/notation.txt") && LoadAlgebra(dir + "/algebra.txt");  //algebra.txt is written math: after notation
  }
  Constructions cons;  //forms with a meaning of their own (Construct.h)
  std::string grammar = "en";  //the language whose grammar is read and written: Data/lang/<grammar>
  std::string LangDir(const std::string& dir) const { return dir + "/lang/" + grammar; }
  /* A language's file, else English's: types.txt is shared (the dictionary keeps word types by their place in it),
     its slashes' directions coming from the language's own orders (Types.h DIRECTIONS) */
  std::string LangFile(const std::string& dir, const std::string& file) const {
    std::string p = LangDir(dir) + "/" + file;
    if (std::ifstream(p)) { return p; }
    return dir + "/lang/en/" + file;
  }
  /* Reads and writes language lang from now on (Data/lang/<lang>): its grammar words and orders, word types in its
     directions, irregular forms and endings; the dictionary stays (words are senses in a language). false (and the
     grammar as it was) if it has none */
  bool LoadLanguage(const std::string& dir, const std::string& lang) {
    std::string was = grammar;
    grammar = lang;
    if (!std::ifstream(LangDir(dir) + "/grammar.txt")) { grammar = was; return false; }
    irregular.clear();
    irregularOf.clear();
    formsOf.clear();
    TypeTable t;  //listed in the same order as every language's (the dictionary's senses keep their type ids)
    if (!LoadGrammar(LangDir(dir) + "/grammar.txt")) { grammar = was; return false; }
    t.orders = &orders;
    if (!t.Load(LangFile(dir, "types.txt")) || !LoadIrregular(LangFile(dir, "irregular.txt")) || !LoadMorphology(LangFile(dir, "morphology.txt"))) {
      std::cerr << "can't load language " << lang << "\n";
      return false;
    }
    if (t.types.size() != wtypes.types.size()) { std::cerr << "language " << lang << ": types.txt lists other types\n"; return false; }
    wtypes = std::move(t);
    stressMark = RoleWord("stress");
    for (const Told1& x : told[lang]) { AddForm(x.form, x.reading, x.say); }
    return cons.Load(LangDir(dir) + "/constructions.txt");
  }

  bool KnownForm(const std::string& w) { return std::ranges::any_of(Analyze(Lower(w)), [&](const Analysis& a) { return Known(a.lemma); }); }  //a word of the language read, in any form
  //A word we can parse: some live tree node with types
  bool Known(const std::string& lemma) const {
    //for (uint32_t s : tree.SensesOf(lemma)) { if (!tree.senses[s].types.empty()) { return true; } }
    if (cons.heads.contains(lemma) || cons.fixed.contains(lemma)) { return true; }  //CONSTRUCTIONS: never guessed
    return !tree.WordSenses(lemma, language).empty();  //a word of the language read (Tree.h LANGUAGES)
  }

  //form: lemma TAG TAG; lemma TAG
  std::set<std::tuple<std::string, std::vector<uint32_t>, uint32_t>> irregularOf;  //lemma, tags, swap: the forms listed (a regular ending doesn't make them)
  std::map<std::pair<std::string, std::string>, std::string> formsOf;  //lemma, qualified form => the form listed (le, DET/f: la)
  /******************** NAMES ***********************/
  //First names and who usually has them (names.txt): 'm', 'f'
  std::map<std::string, char> names;
  bool LoadNames(const std::string& path) {
    return ForLines(path, [&](const std::string& line, int) {
      const size_t c = line.find(':');
      if (c == std::string::npos) { return false; }
      for (const std::string& w : SplitTrim(line.substr(c + 1), ' ')) { if (!w.empty()) { names[Lower(w)] = line[0]; } }
      return true;
    });
  }
  char NameSex(const std::string& name) const { const auto it = names.find(Lower(name)); return it == names.end() ? 0 : it->second; }
  bool LoadIrregular(const std::string& path) {
    return ForLines(path, [&](const std::string& line, int) {
      size_t colon = line.find(':', 1);
      if (colon == std::string::npos) { return false; }
      std::string form = Lower(line.substr(0, colon));
      for (const std::string& reading : SplitTrim(line.substr(colon + 1), ';')) {
        if (!AddForm(form, reading)) { return false; }
      }
      return true;
    });
  }
  /* Forms told while it runs (TAI.h FOREIGN WORDS: yeux: œil PLURAL), by language: a language's grammar read again (LoadLanguage)
     has them still. A noun's plural is kept with its concept (Tai::Retold); another form is known again when it's met, as what a
     source said of it is kept */
  struct Told1 { std::string form, reading; bool say; auto operator<=>(const Told1&) const = default; };
  std::map<std::string, std::vector<Told1>> told;
  //say: it's what's said for it too, else only read
  void TellForm(const std::string& form, const std::string& reading, bool say) {
    std::vector<Told1>& t = told[grammar];
    if (IsIn(Told1{form, reading, say}, t) && irregular.contains(form)) { return; }
    if (AddForm(form, reading, say) && !IsIn(Told1{form, reading, say}, t)) { t.push_back({form, reading, say}); }
  }
  //form as LEMMA TAG TAG says
  bool AddForm(const std::string& form, const std::string& reading, bool say = true) {
    std::stringstream ss(reading);
    Analysis a;
    ss >> a.lemma;
    a.lemma = Lower(a.lemma);
    std::string tag;
    //while (ss >> tag) { if (!AddTag(a, tag)) { return false; } }
    while (ss >> tag) {
      if (!AddTag(a, tag)) { return false; }
      if (!say) { continue; }
      if (tag.find('/') == std::string::npos) { formsOf.insert({{a.lemma, tag}, form}); }  //vu: voir PARTICIPLE, what others are built on (BUILT FORMS)
      if (size_t sl = tag.find('/'); sl != std::string::npos) {  //suis: être PRESENT/1: a finite form by person; la: le DET/f
        formsOf[{a.lemma, tag}] = form;
        if (FormBase(tag) == "PRESENT" || FormBase(tag) == "PAST" || FormBase(tag) == "FUTURE" || FormBase(tag) == "IMPERFECT") { finites.push_back({a.lemma, FormBase(tag), tag.substr(sl + 1), form}); }
      }
    }
    //A lemma the tree doesn't know (revoked, or not learned yet) is kept but finds nothing. Typos: see RunTreeTests
    std::vector<Analysis>& as = irregular[form];
    if (say || std::ranges::none_of(as, [&](const Analysis& x) { return !(a < x) && !(x < a); })) { as.push_back(a); }
    if (say && form != a.lemma) { irregularOf.insert({a.lemma, a.tags, a.swap}); }  //run: run PRESENT is the word itself, runs still regular
    return true;
  }

  /******************** GRAMMAR WORDS ***********************/
  /* What the code needs of a language's words, by role (grammar.txt): ROLE: WORDS (first: I me; relative: that which
     who), and verbs' finite forms by person (finite be PRESENT 1: am), spoken and heard from the same lines */
  std::map<std::string, std::vector<std::string>> roles;
  //struct Finite { std::string verb, tense; char person = '*'; std::string form; };
  /* person: 1 2 3 first, second, third singular; 1p 2p 3p plural; * the persons not listed for the verb and tense
     (English lists 1 and 3 for be: are is *) */
  struct Finite { std::string verb, tense, person = "*", form; };
  std::vector<Finite> finites;
  /* A modal a language has no word of its own for, only another's form (grammar.txt modal MODAL WHEN: VERB FORM: modal
     could: pouvoir IMPERFECT, il pouvait nager), read and said. when: PAST or FUTURE, the modal in that tense (il devait
     manger: he had to eat); asked, said so in a question (pourrais-tu ...?). VERB -: the clause's own verb takes the form
     (would: il mangerait) */
  struct ModalForm { std::string modal, when, verb, form; };
  std::vector<ModalForm> modals;
  const ModalForm* ModalSaid(const std::string& modal, const std::string& when, bool asked) const {
    for (int k = asked ? 0 : 1; k < 2; k++) {
      for (const ModalForm& m : modals) { if (m.modal == modal && m.when == (k ? when : "asked")) { return &m; } }
    }
    return nullptr;
  }
  //The form a finite analysis' tags stand for: CONDITIONAL, IMPERFECT ... "" if none
  static std::string TagForm(const Analysis& a) {
    if (a.tags.size() == 2 && syms.Name(a.tags[0]) == "PROGRESSIVE" && syms.Name(a.tags[1]) == "PAST") { return "IMPERFECT"; }
    if (a.swap) { return a.swap == CAT_SING ? "ING" : a.swap == CAT_SEN ? "PARTICIPLE" : "BARE"; }
    return a.tags.size() == 1 ? syms.Name(a.tags[0]) : "";
  }
  //The modals lemma's form says (pouvait: could), the first listed
  void ModalItems(std::vector<LexItem>& items, const WordType& wt, const Analysis& a, float w) {
    std::string f = TagForm(a), err;
    for (const ModalForm& m : modals) {
      if (m.verb != a.lemma || m.form != f) { continue; }
      uint32_t n = tree.Find(m.modal, err), s = n ? tree.nodes[n].name : 0;
      if (!s) { return; }
      size_t from = items.size();
      AddSenses(items, wt, tree.senses[s].sym, s, Analysis{a.lemma}, w);
      if (m.when != "PAST" && m.when != "FUTURE") { return; }
      std::function<uint32_t(uint32_t)> in = [&](uint32_t t) -> uint32_t {  //must(x) => PAST(must(x))
        Term x = terms.Get(t);
        if (x.k == TK::Lam) { return MkLam(x.v, in(x.args[0])); }
        if (x.k != TK::App) { return t; }
        Term h = terms.Get(x.args[0]);
        if (h.k == TK::Sym && h.s == s) { return MkApp(MkTag(m.when), {t}); }
        std::vector<uint32_t> as;
        for (int i = 1; i < x.args.size(); i++) { as.push_back(in(x.args[i])); }
        return MkApp(x.args[0], as);
      };
      for (size_t i = from; i < items.size(); i++) { items[i].term = in(items[i].term); }
      return;
    }
  }
  std::map<std::string, std::vector<std::string>> orders;  //word order (Speak.h WORD ORDER): order statement: pre subject group ...
  std::map<std::string, std::string> afterForm;            //after perfect: PARTICIPLE
  std::map<std::string, std::vector<std::string>> joined;   //joined 's: has is (words joined to the one before: JOINED)
  struct Fused { std::string form, reg; std::vector<std::string> words; };
  std::vector<Fused> fused;  //fused gonna casual: going to (words said as one in a register: FUSED)
  std::map<std::string, std::string> registered;  //register formal: whom (grammar words of a register: FUSED)
  bool helping = false;  //only as a helper: he's eaten, not he's a book
  bool joining = false;  //looking up a joined form's own senses
  std::map<std::string, std::string> elideOf;  //elided l': le la => le: l' (SOUNDS)
  std::map<std::string, std::string> elidedWord;  //l': le (the first word listed: what's heard)
  std::vector<std::pair<std::string, std::vector<std::string>>> contracted;  //contracted au: à le (SOUNDS)
  bool LoadGrammar(const std::string& path) {
    elideOf.clear();
    elidedWord.clear();
    contracted.clear();
    joined.clear();
    fused.clear();
    registered.clear();
    roles.clear();
    finites.clear();
    modals.clear();
    orders.clear();
    afterForm.clear();
    return ForLines(path, [&](const std::string& line, int) {
      size_t colon = line.find(':');
      if (colon == std::string::npos) { return false; }
      std::stringstream hs(line.substr(0, colon)), ws(line.substr(colon + 1));
      std::string role;
      hs >> role;
      if (role == "joined") {  //joined 'd: would had
        std::string form;
        if (!(hs >> form)) { return false; }
        std::vector<std::string>& r = joined[Lower(form)];
        for (std::string w; ws >> w;) { r.push_back(Lower(w)); }
        return !r.empty();
      }
      if (role == "elided" || role == "contracted") {  //elided l': le la; contracted au: à le
        std::string form;
        if (!(hs >> form)) { return false; }
        form = Lower(form);
        std::vector<std::string> words;
        for (std::string w; ws >> w;) { words.push_back(Lower(w)); }
        if (words.empty()) { return false; }
        if (role == "contracted") { contracted.push_back({form, words}); return true; }
        elidedWord[form] = words[0];
        for (const std::string& w : words) { elideOf[w] = form; }
        return true;
      }
      if (role == "register") {  //register formal: whom
        std::string reg;
        if (!(hs >> reg)) { return false; }
        bool any = false;
        for (std::string w; ws >> w; any = true) { registered[Lower(w)] = reg; }
        return any;
      }
      if (role == "fused") {  //fused gonna casual: going to
        Fused f;
        if (!(hs >> f.form >> f.reg)) { return false; }
        f.form = Lower(f.form);
        if (f.reg == "-") { f.reg.clear(); }  //cannot: only how it's written
        for (std::string w; ws >> w;) { f.words.push_back(Lower(w)); }
        if (f.words.empty()) { return false; }
        fused.push_back(f);
        return true;
      }
      if (role == "order" || role == "after") {
        std::string name;
        if (!(hs >> name)) { return false; }
        std::vector<std::string> slots;
        for (std::string w; ws >> w;) { slots.push_back(w); }
        if (slots.empty()) { return false; }
        if (role == "order") { orders[name] = slots; } else { afterForm[name] = slots[0]; }
        return true;
      }
      if (role == "modal") {  //modal must PAST: devoir IMPERFECT
        ModalForm m;
        if (!(hs >> m.modal) || !(ws >> m.verb >> m.form)) { return false; }
        hs >> m.when;
        modals.push_back(m);
        return true;
      }
      if (role == "finite") {
        Finite f;
        std::string p;
        //if (!(hs >> f.verb >> f.tense >> p) || p.size() != 1 || !(ws >> f.form)) { return false; }
        //f.person = p[0];
        if (!(hs >> f.verb >> f.tense >> p) || p.empty() || !(ws >> f.form)) { return false; }
        f.person = p;
        finites.push_back(f);
        return true;
      }
      std::vector<std::string>& r = roles[role];
      for (std::string w; ws >> w;) { r.push_back(Lower(w)); }
      return !r.empty();
    });
  }
  const std::vector<std::string>& Role(const std::string& role) const {
    static const std::vector<std::string> none;
    auto it = roles.find(role);
    return it == roles.end() ? none : it->second;
  }
  //The slots of word order name, empty (and an error said once) if the grammar has none
  //Has the language an order by that name (a construction it says: French has no cleft order yet)?
  bool HasOrder(const std::string& name) const { return orders.contains(name); }
  const std::vector<std::string>& Order(const std::string& name) const {
    static const std::vector<std::string> none;
    auto it = orders.find(name);
    if (it != orders.end()) { return it->second; }
    static std::set<std::string> said;
    if (said.insert(name).second) { std::cerr << "grammar.txt: no order " << name << "\n"; }
    return none;
  }
  //The forms a verb's dictionary word is (grammar.txt base-forms: PRESENT BARE in English)
  std::vector<std::string> BaseForms() const {
    const auto& r = Role("base-forms");
    if (r.empty()) { return {"PRESENT", "BARE"}; }
    std::vector<std::string> out;
    for (std::string f : r) { for (char& c : f) { c = std::toupper((unsigned char)c); } out.push_back(f); }  //roles are read lowercase
    return out;
  }
  bool InRole(const std::string& role, const std::string& w) const { const auto& r = Role(role); return IsIn(Lower(w), r); }
  std::string RoleWord(const std::string& role) const { const auto& r = Role(role); return r.empty() ? "" : r[0]; }  //the one said
  /******************** SOUNDS ***********************/
  /* Words said otherwise beside others (grammar.txt): elided FORM: WORDS, each word said as FORM before a word starting
     with an elide-before letter (le homme => l'homme, ce arbre => cet arbre); contracted FORM: WORDS, the words said as
     one always (à le => au, de le => du). Written by Speak (Finish), heard back as the words (Token.h PushWord) */
  std::map<std::string, std::set<std::string>> full;  //by language, words nothing's shortened before, as told (TAI.h FOREIGN WORDS): le hérisson, les hérissons
  bool ElidesBefore(const std::string& w) const {
    std::string low = Lower(w);
    if (const auto it = full.find(grammar); it != full.end() && !it->second.empty() && (it->second.contains(low) || std::ranges::any_of(Unending(low), [&](const auto& a) { return it->second.contains(a.first); }))) { return false; }
    for (const std::string& b : Role("elide-before")) { if (low.starts_with(b)) { return true; } }
    //return false;
    return InRole("elide-before-word", low);  //y: n'y (not le yaourt)
  }
  std::string Sounds(const std::string& s) const {
    if (elideOf.empty() && contracted.empty()) { return s; }
    std::vector<std::string> ws;
    std::stringstream ss(s);
    for (std::string w; ss >> w;) { ws.push_back(w); }
    for (size_t i = 0; i + 1 < ws.size(); i++) {  //l'homme, n'a, cet arbre
      auto it = elideOf.find(Lower(ws[i]));
      if (it == elideOf.end() || !ElidesBefore(ws[i + 1])) { continue; }
      if (std::ranges::any_of(contracted, [&](auto& c) { return c.second.size() == 2 && c.second[0] == Lower(ws[i]) && c.second[1] == Lower(ws[i + 1]); })) { continue; }  //ce est: c'est, not cet est
      std::string f = it->second;
      if (std::isupper((unsigned char)ws[i][0])) { f[0] = std::toupper((unsigned char)f[0]); }
      if (f.ends_with("'")) { ws[i + 1] = f + ws[i + 1]; ws.erase(ws.begin() + i); i--; } else { ws[i] = f; }
    }
    for (const auto& [form, words] : contracted) {  //au, du
      for (size_t i = 0; i + words.size() <= ws.size(); i++) {
        bool all = true;
        for (size_t k = 0; k < words.size() && all; k++) { all = Lower(ws[i + k]) == words[k]; }
        if (!all) { continue; }
        std::string f = form;
        if (std::isupper((unsigned char)ws[i][0])) { f[0] = std::toupper((unsigned char)f[0]); }
        ws[i] = f;
        ws.erase(ws.begin() + i + 1, ws.begin() + i + words.size());
      }
    }
    std::string out;
    for (const std::string& w : ws) { out += Sep(out) + w; }
    return out;
  }
  const std::vector<std::string>* ContractedWords(const std::string& form) const {
    for (const auto& [f, ws] : contracted) { if (f == Lower(form)) { return &ws; } }
    return nullptr;
  }

  /******************** JOINED ***********************/
  /* Words said joined to the word before them (grammar.txt joined FORM: WORDS): I'm, he's, they'd. Heard as every word
     the form can be (Lookup; Agree), the parse picking (he's gone: has; he's happy: is; I'd gone: had; I'd go: would),
     a tie going to the one listed first (JOINED_W: it's eaten, has; the apple's eaten, is: an apple doesn't eat);
     a form with one word is that word (Token.h PushWord). Said (Speak.h FLAVOR joined) only with a word before it and
     one after it in its clause: not is he happy? (asked: nothing before), not yes, he is (nothing after) */
  const std::vector<std::string>& JoinedWords(const std::string& form) const {
    static const std::vector<std::string> none;
    auto it = joined.find(Lower(form));
    return it == joined.end() ? none : it->second;
  }
  /* FUSED: words said as one in a register (grammar.txt fused FORM REGISTER: WORDS: gonna casual: going to; ain't
     casual: is not, and am not, are not on lines after): heard as the first line's words (Token.h PushWord), said so
     where the words come together in a clause marked with the register (Speak.h REGISTER, Fuse) */
  //The register a word heard is in by the grammar (register formal: whom), or as a fused form (wanna: casual), "" if none
  std::string RegisterOf(const std::string& w) const {
    if (auto it = registered.find(Lower(w)); it != registered.end()) { return it->second; }
    const Fused* f = FusedForm(w);
    return f ? f->reg : "";
  }
  const Fused* FusedForm(const std::string& form) const {
    for (const Fused& f : fused) { if (f.form == Lower(form)) { return &f; } }
    return nullptr;
  }
  //The form w is said as joined (is => 's, would => 'd), "" if none
  std::string JoinedForm(const std::string& w) const {
    for (auto& [f, ws] : joined) { if (IsIn(Lower(w), ws)) { return f; } }
    return "";
  }
  //verb's form in tense for person ('1', '3', else the others), "" if the table doesn't give one
  //std::string FiniteOf(const std::string& verb, const std::string& tense, char person) const {
  //  for (const Finite& f : finites) { if (f.verb == verb && f.tense == tense && f.person == person) { return f.form; } }
  //  if (person != '*') { return FiniteOf(verb, tense, '*'); }
  //  return "";
  //}
  std::string FiniteOf(const std::string& verb, const std::string& tense, const std::string& person) const {
    for (const Finite& f : finites) { if (f.verb == verb && f.tense == tense && f.person == person) { return f.form; } }
    if (person != "*") { return FiniteOf(verb, tense, "*"); }
    return "";
  }
  //The persons form w agrees with, as listed: {1}, {3}, {*}, {1, 3} (was); none if it isn't a listed form
  //std::string PersonsOf(const std::string& w) const {
  //  std::string out;
  //  for (const Finite& f : finites) { if (f.form == Lower(w) && out.find(f.person) == std::string::npos) { out += f.person; } }
  //  return out;
  //}
  std::vector<std::string> PersonsOf(const std::string& w) const {
    std::vector<std::string> out;
    for (const Finite& f : finites) { if (f.form == Lower(w) && !IsIn(f.person, out)) { out.push_back(f.person); } }
    return out;
  }
  //The persons a regular present form w is for by the endings (mangeons: 1p; mange: 1 3), none if no ending says
  std::vector<std::string> EndingPersons(const std::string& w) {
    std::vector<std::string> out;
    for (auto& [stem, f] : Unending(Lower(w))) {
      if (FormBase(f) != "PRESENT" || f.find('/') == std::string::npos || stem.size() < 2) { continue; }
      Analysis a = Tagged(stem, f);
      if (!HasClass(stem, a.need)) { continue; }
      std::string p = f.substr(f.find('/') + 1);
      AddNew(out, p);
    }
    return out;
  }
  //Is there an ending or a listed form for form (a qualified one: PRESENT/3p)?
  bool HasForm(const std::string& form) const {
    for (const Ending& e : endings) { if (IsIn(form, e.forms)) { return true; } }
    return false;
  }
  //w in form, a qualified one: its listed form (le DET/f: la), else by the endings, else w (Speak.h AGREEMENT)
  std::string Agreed(const std::string& w, const std::string& form) const {
    //if (auto it = formsOf.find({Lower(w), form}); it != formsOf.end()) { return it->second; }
    //return Inflect(w, form);
    if (!HasForm(form) && !formsOf.contains({Lower(w), form})) { return w; }  //a language without it (English: loved)
    return FormOf(w, form);
  }
  /* BUILT FORMS: a form made from another of the word's forms (morphology.txt built IMPERFECT: PRESENT/1p; courons =>
     courait), so the endings for it go on that form. FormOf writes any form of a word, listed, built or regular; Built
     reads one back to its word: every ending off, the other form found, and written again to check (cours: courir's
     IMPERATIVE; manges isn't manger's: mange is) */
  std::map<std::string, std::string> builtOn;
  std::string BuiltOn(const std::string& form) const {
    auto it = builtOn.find(form);
    if (it != builtOn.end()) { return it->second; }
    it = builtOn.find(FormBase(form));
    return it == builtOn.end() ? "" : it->second;
  }
  std::string FormOf(const std::string& w, const std::string& form) const {
    if (auto it = formsOf.find({Lower(w), form}); it != formsOf.end()) { return it->second; }
    std::string on = BuiltOn(form);
    return Inflect(on.empty() ? w : FormOf(w, on), form);
  }
  //The words low is a built form of, with the form
  std::vector<std::pair<std::string, std::string>> Built(const std::string& low) const {
    std::vector<std::pair<std::string, std::string>> out;
    if (builtOn.empty()) { return out; }
    for (auto& [other, form] : Unending(low)) {
      std::string on = BuiltOn(form);
      if (on.empty()) { continue; }
      std::vector<std::string> words;  //those whose form on is other
      for (auto& [k, f] : formsOf) { if (f == other && k.second == on) { words.push_back(k.first); } }
      for (auto& [stem, f] : Unending(other)) { if (f == on && stem.size() >= 2) { words.push_back(stem); } }
      for (const std::string& w : words) {
        if (Known(w) && FormOf(w, form) == low && !IsIn(std::pair{w, form}, out)) { out.push_back({w, form}); }
      }
    }
    return out;
  }
  //Is low the form form of a verb it's read as (mangez: PRESENT/2p)?
  bool IsForm(const std::string& low, const std::string& form) {
    for (const Analysis& a : Analyze(low)) { if (HasClass(a.lemma, "verb") && FormOf(a.lemma, form) == low) { return true; } }
    return false;
  }
  //Is low a participle agreeing with something feminine (vue, vues)?
  bool FeminineParticiple(const std::string& low) const {
    for (auto& [w, f] : Built(low)) { if (f == "PARTICIPLE/f" || f == "PARTICIPLE/fp") { return true; } }
    for (auto& [k, f] : formsOf) { if (f == low && (k.second == "PARTICIPLE/f" || k.second == "PARTICIPLE/fp")) { return true; } }
    return false;
  }
  //A verb's present forms (hunt: hunt hunts; be: am is are): the word, its PRESENT ending, irregular and finite forms
  std::vector<std::string> PresentForms(const std::string& v) const {
    std::vector<std::string> out{v, Inflect(v, "PRESENT")};
    for (const Ending& e : endings) {  //mange, manges, mangeons ... (morphology.txt PRESENT/1 ...)
      for (const std::string& f : e.forms) { if (f.starts_with("PRESENT/")) { out.push_back(Inflect(v, f)); } }
    }
    for (const Finite& f : finites) { if (f.verb == v && f.tense == "PRESENT") { out.push_back(f.form); } }
    for (auto& [form, as] : irregular) {
      for (const Analysis& a : as) { if (a.lemma == v && a.tags.size() == 1 && syms.Name(a.tags[0]) == "PRESENT") { out.push_back(form); } }
    }
    return out;
  }
  //Is w a third person singular present form (runs, goes, not kiss)? A known verb's, else a guessed one's
  bool ThirdSingular(const std::string& w) {
    std::string low = Lower(w);
    for (auto& [stem, f] : Unending(low)) {
      if (f != "PRESENT" || stem.size() < 2) { continue; }
      Analysis a = Tagged(stem, f);
      if (HasClass(stem, a.need)) { return true; }
    }
    return !Known(low) && !SStem(low).empty();
  }

  /******************** MORPHOLOGY ***********************/
  /* Word endings are the language's data (morphology.txt): rules FORMS ENDS OFF ON, one table for both ways. Writing
     (Inflect): the first rule for the form whose ENDS fits. Reading (Analyze): every rule backwards (ON off, OFF
     back on), kept when the dictionary has the stem as a word of the class the form needs */
  struct Ending { std::vector<std::string> forms; std::string ends, off, on; };
  std::vector<Ending> endings;
  struct GuessRule { std::vector<std::string> forms; int min = 0; std::string ending, put; };  //UNKNOWN WORDS
  std::vector<GuessRule> guesses;
  std::vector<std::string> nots;          //endings that aren't an -s form (bus, glass)
  std::string silent, silentKeep;         //the letter a guessed stem of one syllable lost, and what it ends in if not (morphology.txt silent)
  std::string keepDouble;                 //letters a guessed stem keeps doubled
  bool capitalNames = false;              //a capital marks a name
  std::vector<Ending> ordEndings;         //spelled ordinals (four => fourth), written only (NUMBERS)
  static inline std::vector<std::pair<std::string, std::string>> ordDigits;  //21 => st: digits a numeral ends in, suffix
  std::vector<std::pair<std::string, std::vector<std::string>>> articles;  //a / an by the next word's beginning
  std::string vowels = "aeiou";
  /* WORDS FROM DOINGS: a noun made from a verb names its doing (arrival, movement) or who does it (dancer), by its ending (morphology.txt
     doing, doer). Not kept as what a word means, only tried against what was told of: after John arrived, the arrival is his */
  struct FromDoing { bool who = false; std::string ending, put; };
  std::vector<FromDoing> fromDoing;
  //Are a and b one verb, either of them maybe only guessed from a form of it: arrive, arriv; run, runn?
  static bool SameVerb(std::string a, std::string b) {
    const auto bare = [](std::string& w) { if (w.size() > 3 && w.back() == 'e') { w.pop_back(); } };
    bare(a);
    bare(b);
    const auto doubled = [](const std::string& l, const std::string& s) { return l.size() == s.size() + 1 && l.starts_with(s) && l.back() == s.back(); };
    return a.size() > 1 && b.size() > 1 && (a == b || doubled(a, b) || doubled(b, a));
  }
  //Is noun made from verb, as its doing, or with who its doer?
  bool MadeFrom(const std::string& noun, const std::string& verb, bool who) const {
    return std::ranges::any_of(fromDoing, [&](const FromDoing& d) {
      return d.who == who && noun.size() > d.ending.size() + 1 && noun.ends_with(d.ending) && SameVerb(noun.substr(0, noun.size() - d.ending.size()) + d.put, verb);
    });
  }
  bool LoadMorphology(const std::string& path) {
    endings.clear();
    builtOn.clear();
    articles.clear();
    guesses.clear();
    ordEndings.clear();
    ordDigits.clear();
    nots.clear();
    fromDoing.clear();
    keepDouble.clear();
    silent.clear();
    silentKeep.clear();
    capitalNames = false;
    return ForLines(path, [&](const std::string& line, int) {
      std::stringstream ss(line);
      std::string a;
      ss >> a;
      if (a == "vowels") { return (bool)(ss >> vowels); }
      if (a == "guess") {
        GuessRule g;
        std::string fs;
        if (!(ss >> fs >> g.min >> g.ending >> g.put)) { return false; }
        g.forms = SplitTrim(fs, ',');
        if (g.put == "-") { g.put.clear(); }
        guesses.push_back(g);
        return true;
      }
      if (a == "built") {  //built IMPERFECT PRESENT/1p (BUILT FORMS)
        std::string f, on;
        if (!(ss >> f >> on)) { return false; }
        builtOn[f] = on;
        return true;
      }
      if (a == "nots") { for (std::string e; ss >> e;) { nots.push_back(e); } return true; }
      if (a == "silent") { return (bool)(ss >> silent >> silentKeep); }
      if (a == "undouble") { return (bool)(ss >> keepDouble); }
      if (a == "doing" || a == "doer") {  //WORDS FROM DOINGS
        FromDoing d{a == "doer"};
        if (!(ss >> d.ending >> d.put)) { return false; }
        if (d.put == "-") { d.put.clear(); }
        fromDoing.push_back(d);
        return true;
      }
      if (a == "ordinal") {
        Ending e{{"ORDINAL"}};
        if (!(ss >> e.ends >> e.off >> e.on)) { return false; }
        if (e.off == "-") { e.off.clear(); }
        if (e.on == "-") { e.on.clear(); }
        ordEndings.push_back(e);
        return true;
      }
      if (a == "digits") {
        std::pair<std::string, std::string> d;
        if (!(ss >> d.first >> d.second)) { return false; }
        if (d.first == "*") { d.first.clear(); }
        ordDigits.push_back(d);
        return true;
      }
      if (a == "names") { std::string c; ss >> c; capitalNames = c == "capital"; return true; }
      if (a == "article") {
        std::string w, p;
        std::vector<std::string> ps;
        if (!(ss >> w)) { return false; }
        while (ss >> p) { ps.push_back(p); }
        articles.push_back({w, ps});
        return !ps.empty();
      }
      Ending e;
      e.forms = SplitTrim(a, ',');
      if (!(ss >> e.ends >> e.off >> e.on)) { return false; }
      if (e.off == "-") { e.off.clear(); }
      if (e.on == "-") { e.on.clear(); }  //nothing put on (French PLURAL s - -: fils)
      endings.push_back(e);
      return true;
    });
  }
  bool Vowel(char c) const { return vowels.find(c) != std::string::npos; }
  int Syllables(const std::string& w) const {
    int n = 0;
    for (int i = 0; i < w.size(); i++) { if (Vowel(w[i]) && (i == 0 || !Vowel(w[i - 1]))) { n++; } }
    return n;
  }
  //Doubles its last letter before an ending: stop, run (one syllable, consonant vowel consonant, not w x y)
  bool Doubles(const std::string& w) const {
    int n = w.size();
    return n >= 3 && !Vowel(w[n - 1]) && !std::string("wxy").contains(w[n - 1]) && Vowel(w[n - 2]) && !Vowel(w[n - 3]) && Syllables(w) == 1;
  }
  //Does w end the way ends says (letters, C consonant, V vowel, *, double)?
  bool Ends(const std::string& w, const std::string& ends) const {
    if (ends == "*") { return true; }
    if (ends == "double") { return Doubles(w); }
    if (w.size() < ends.size()) { return false; }
    for (int i = 0; i < ends.size(); i++) {
      char c = w[w.size() - ends.size() + i], p = ends[i];
      if (p == 'C' ? (Vowel(c) || !std::isalpha((unsigned char)c)) : p == 'V' ? !Vowel(c) : c != p) { return false; }
    }
    return true;
  }
  //Too long for -er and -est: three syllables, or two not ending in a weak one (y, er, ow, le): beautiful, careful; not happy, clever
  bool LongAdjective(const std::string& w) const {
    if (w.find(' ') != std::string::npos) { return true; }
    int n = 0;
    bool was = false;
    for (int i = 0; i < w.size(); i++) {
      bool v = std::string("aeiouy").find(tolower(w[i])) != std::string::npos && !(i + 1 == w.size() && w[i] == 'e');
      n += v && !was;
      was = v;
    }
    bool weak = w.ends_with("y") || w.ends_with("er") || w.ends_with("ow") || w.ends_with("le") || w.ends_with("id") || w.ends_with("et");
    return n > 2 || (n == 2 && !weak);
  }
  //w in form (a tag: PAST, PARTICIPLE, ING, PRESENT, PLURAL, COMPARATIVE, SUPERLATIVE) by the endings; w if none fits
  std::string Inflect(const std::string& w, const std::string& form) const { return Inflect(w, form, endings); }
  std::string Inflect(const std::string& w, const std::string& form, const std::vector<Ending>& endings) const {
    for (const Ending& e : endings) {
      if (!IsIn(form, e.forms) || !Ends(w, e.ends) || !w.ends_with(e.off)) { continue; }
      std::string stem = w.substr(0, w.size() - e.off.size()), on = e.on;
      if (on.starts_with("@")) { on = std::string(1, stem.empty() ? ' ' : stem.back()) + on.substr(1); }
      return stem + on;
    }
    return w;
  }
  //a or an before next (an apple, an hour, a unit), by the article rules
  std::string Article(const std::string& next) const {
    std::string w = Lower(next);
    for (auto& [a, ps] : articles) {
      for (const std::string& p : ps) {
        if (p == "*" || (p == "V" && !w.empty() && Vowel(w[0])) || (p != "V" && w.starts_with(p))) { return a; }
      }
    }
    return articles.empty() ? "a" : articles.back().first;
  }
  //Stems low could be in form by the endings read backwards: lov+ed => love (e - d), flies => fly, running => run
  std::vector<std::pair<std::string, std::string>> Unending(const std::string& low) const {
    std::vector<std::pair<std::string, std::string>> out;
    for (const Ending& e : endings) {
      std::string on = e.on;
      bool dbl = on.starts_with("@");
      if (dbl) { on = on.substr(1); }
      if (low.size() <= on.size() + (dbl ? 1 : 0) || !low.ends_with(on)) { continue; }
      std::string stem = low.substr(0, low.size() - on.size());
      if (dbl) {
        if (stem.size() < 2 || stem.back() != stem[stem.size() - 2]) { continue; }
        stem.pop_back();
      }
      stem += e.off;
      //if (on.empty() && !dbl && !Ends(stem, e.ends)) { continue; }  //nothing put on (PLURAL s - -: fils): read only where it was written
      if (!Ends(stem, e.ends)) { continue; }  //read only where it was written: tines aren't tins, nor fils fil + s
      for (const std::string& f : e.forms) {
        std::pair<std::string, std::string> p{stem, f};
        AddNew(out, p);
      }
    }
    return out;
  }

  bool HasClass(const std::string& lemma, const std::string& need) {
    if (cons.Heads(lemma, [&](const std::string& cls) { return ClassFits(need, cls); })) { return true; }  //falloir (CONSTRUCTIONS)
    if (pairing && need == "verb" && Twos().of.contains(lemma)) { return true; }  //turned into (TWO-WORD VERBS)
    for (uint32_t s : tree.WordSenses(lemma, language)) {
      for (auto [ti, wt] : tree.senses[s].types) { if (ClassFits(need, wtypes.types[ti].cls) || (need == "verb" && !modals.empty() && wtypes.types[ti].cls == "modal")) { return true; } }  //pouvait: a modal's form (ModalForm)
    }
    return false;
  }

  //Possible stems once a suffix is removed: lov+e, cri => cry, dy => die, runn => run (the old rules: Unending reads morphology.txt now)
  static std::vector<std::string> Stems(const std::string& base) {
    std::vector<std::string> out{base, base + "e"};
    int n = base.size();
    if (n > 1 && base[n - 1] == 'i') { out.push_back(base.substr(0, n - 1) + "y"); }
    if (n > 1 && base[n - 1] == 'y') { out.push_back(base.substr(0, n - 1) + "ie"); }  //dy+ing => die
    if (n > 2 && base[n - 1] == base[n - 2] && !std::string("aeiou").contains(base[n - 1])) { out.push_back(base.substr(0, n - 1)); }
    return out;
  }

  std::vector<Analysis> Analyze(const std::string& low) {
    std::set<Analysis> out;
    //for (const std::string& w : JoinedWords(low)) { for (const Analysis& a : Analyze(w)) { out.insert(a); } }  //'d: would, had (JOINED)
    bool listed = false;  //irregular.txt lists this form as its own lemma (be, read): it gives all verb readings
    if (irregular.count(low)) {
      for (const Analysis& a : irregular[low]) {
        out.insert(a);
        if (a.lemma == low) { listed = true; }
      }
    }
    if (Known(low) || (pairing && Twos().of.contains(low))) {  //turn, known only in turn into (TWO-WORD VERBS)
      out.insert({low, {}, 0, "nonverb"});
      //A verb's base form is finite present (I love) or bare (to love, do love, love me!)
      //if (!listed) { out.insert(Tagged(low, "PRESENT")); out.insert(Tagged(low, "BARE")); }
      if (!listed) { for (const std::string& f : BaseForms()) { out.insert(Tagged(low, f)); } }  //grammar.txt base-forms (French: the infinitive, manger, is only bare)
    }
    /*static const std::vector<std::pair<std::string, std::string>> rules = {
      {"s", "PLURAL"}, {"es", "PLURAL"}, {"s", "PRESENT"}, {"es", "PRESENT"},
      {"ed", "PAST"}, {"ed", "PARTICIPLE"}, {"ing", "ING"}, {"er", "COMPARATIVE"}, {"est", "SUPERLATIVE"}};
    for (auto& [suf, tag] : rules) {
      if (low.size() <= suf.size() + 1 || !low.ends_with(suf)) { continue; }
      for (const std::string& stem : Stems(low.substr(0, low.size() - suf.size()))) {
        Analysis a = Tagged(stem, tag);
        if (HasClass(stem, a.need)) { out.insert(a); }
      }
    }*/
    for (auto& [stem, tag] : Unending(low)) {  //the language's endings, read backwards (morphology.txt)
      if (stem.size() < 2) { continue; }
      Analysis a = Tagged(stem, tag);
      if (irregularOf.contains({a.lemma, a.tags, a.swap})) { continue; }  //be has was: bed isn't be+d
      if (!BuiltOn(tag).empty()) { continue; }  //its stem is another form, not a word (Built)
      if (tag.find('/') != std::string::npos && formsOf.contains({stem, tag}) && formsOf.at({stem, tag}) != low) { continue; }  //listed otherwise (FUTURE/1: serai, not êtrai)
      if (HasClass(stem, a.need)) { out.insert(a); }
    }
    for (auto& [w, tag] : Built(low)) {  //courait, vue, mange! (BUILT FORMS)
      Analysis a = Tagged(w, tag);
      if (HasClass(w, a.need)) { out.insert(a); }
    }
    return {out.begin(), out.end()};
  }

  /******************** NUMBERS ***********************/
  /* Number phrases become one token before parsing, from the number words in the tree and spelling rules:
       cardinal   four hundred and nineteen thousand => 419000     twenty-one => 21     a hundred => 100
       ordinal    four hundred and nineteenth => 419th            twenty-first => 21st  (the last word is ordinal)
       fraction   two thirds => 2/3   one fifth => 0.2   three and a half => 3.5   half an hour => 0.5 hour
       decimal    two point five => 2.5   point zero five => 0.05 (digit words after point)
       negative   minus five => -5   negative two thirds => -2/3 (a word with the negates flag, before a number)
       ratio      fifty percent => 50% (= 0.5): a multiplier with the ratio flag applies to the whole number before it
       uncertain  a few hundred => 200..300..500 (lo..typical..hi): amount words have ranges (a few: value 2..3..5)
       plural     hundreds => 200..400..900, dozens of => 24..48..108: a plural multiplier is an uncertain count
                  (the plural property, inherited from number) times it. hundreds of thousands multiplies on
       of a       half a dozen => 6, a quarter of a million => 250000
       range      two to three => 2..3, between five and ten, from 5 to 10, 5-10 => 5..10 (typical: the middle).
                  A multiplier or ratio at the end of a range applies to both ends when that keeps it rising:
                  two to three hundred => 200..300, ten to fifteen percent => 10%..15%, but five to three hundred => 5..300.
                  Ends must rise (five to two dogs isn't a range)
       approx     about fifty => 45..55, at least five => 5..7.5..15: a word with an approx factor range scales the number
     Cardinals: each number word has a value; a multiplier multiplies the group so far (four hundred), needing a
     smaller number before it; a scale also closes the group into the total (thousand, million), and scales shrink.
     Small words add: a tens word may take a unit after it (twenty one). "and" joins after a multiplier, "a" means
     one before a multiplier (a hundred). Amount words (a few, several) start a group: a few thousand.
     Ordinals: the number's ordinal property (first, second, fifth, twelfth), else -y => -ieth (twentieth), else +th.
     Denominators: the number's fraction property (half halves, quarter quarters fourth fourths: singular, plural
     pairs), else its ordinal and ordinal+s (third thirds). Two has no ordinal denominator, so "a second" isn't 1/2.
     One takes the singular (one fifth, a third), other numerators the plural (two fifths): twenty third is 23rd.
     A fraction absorbs a following "a"/"an" or "of a"/"of an" (half an hour, a quarter of an hour). Uncertain
     amounts absorb "of" before a bare noun (a couple of dogs => a couple(PLURAL(dog)), not before the: of the dogs).
     Benefit of the doubt: a run of number words splits into the fewest well-formed numbers that leave no malformed
     word behind, and informal runs like that mean "or": one thousand two thousand dollars => 1000 or 2000 dollars.
     Single words stay words: two => two(...), a few => a few(...), first => 1st (Lookup), half alone stays half */
  struct NumWord {
    bool is = false;            //a cardinal or ordinal form exists
    Amount v;                   //its value (a range for amount words)
    bool mult = false, scale = false, ratio = false, plural = false, counts = false;  //counts: under number
    Amount count;               //plural multipliers: the uncertain count (hundreds: 2..4..9 hundreds)
  };
  struct NumForm {
    NumWord card, ord;          //cardinal (four), ordinal (fourth)
    double den = 0;             //denominator it names (third => 3), 0 if none
    bool plural = false;        //thirds
    bool neg = false;           //minus, negative
    bool approx = false;        //about, at least: scales the number after it by factor
    Amount factor;
    std::string symbol;         //ratio words: % for percent
  };
  struct NumForms {
    std::unordered_map<std::string, NumForm> f;
    std::vector<std::string> multi;                  //spellings with spaces: a few, a couple
    std::map<double, std::string> words;             //value => cardinal word (for spelling out): 19 => nineteen
    std::map<double, std::string, std::greater<>> scales;  //1000000 => million, 1000 => thousand
    std::string hundred, negword = "minus";
    std::map<std::string, std::string> ordinals;    //four => fourth
    std::map<double, std::pair<std::string, std::string>> dens;  //4 => quarter, quarters
    std::map<std::string, std::vector<std::string>> roles;        //the language's grammar words (grammar.txt): number-and: and
    std::function<std::string(const std::string&)> ordinal, plural;  //four => fourth, third => thirds (morphology.txt)
    bool Is(const char* role, const std::string& w) const {
      auto it = roles.find(role);
      return it != roles.end() && IsIn(w, it->second);
    }
    std::string W(const char* role) const { auto it = roles.find(role); return it == roles.end() || it->second.empty() ? "" : it->second[0]; }
    const NumForm* Get(const std::string& w) const {
      auto it = f.find(w);
      return it == f.end() ? nullptr : &it->second;
    }
  };

  //Ordinal spelling by rule: four => fourth, twenty => twentieth (irregular ones are properties)
  std::string OrdinalSpell(const std::string& w) const { return Inflect(w, "ORDINAL", ordEndings); }  //morphology.txt ordinal
  static std::string OrdinalSpellOld(const std::string& w) {  //the old English rule
    if (w.ends_with("y")) { return w.substr(0, w.size() - 1) + "ieth"; }
    return w + "th";
  }

  //Every number word form, from the tree's properties (concepts under number get ordinals and denominators)
  NumForms Forms() const {
    NumForms nf;
    auto& f = nf.f;
    nf.roles = roles;
    nf.ordinal = [this](const std::string& w) { return OrdinalSpell(w); };
    nf.plural = [this](const std::string& w) { return Inflect(w, "PLURAL"); };
    std::string err;
    uint32_t number = tree.Find("number@determiner", err);
    for (uint32_t n = 1; n < tree.nodes.size(); n++) {
      if (!tree.nodes[n].live) { continue; }
      const auto& props = tree.nodes[n].props;
      if (tree.Flag(n, "negates") && props.count("negates")) {
        for (uint32_t s : tree.NodeSenses(n)) { if (tree.senses[s].lang == language) { f[Lower(tree.Spell(s))].neg = true; } }  //the language's words (Tree.h LANGUAGES)
        nf.negword = Lower(tree.Called(n, language));
      }
      if (auto ap = props.find("approx"); ap != props.end() && ap->second.range) {
        for (uint32_t s : tree.NodeSenses(n)) {
          if (tree.senses[s].lang != language) { continue; }
          std::string sp = Lower(tree.Spell(s));
          f[sp].approx = true;
          f[sp].factor = {ap->second.lo, ap->second.typ, ap->second.hi};
          if (sp.find(' ') != std::string::npos) { nf.multi.push_back(sp); }
        }
      }
      auto it = props.find("value");
      if (it == props.end() || !it->second.range) { continue; }
      NumWord x;
      x.is = true;
      x.v = {it->second.lo, it->second.typ, it->second.hi};
      x.mult = tree.Flag(n, "multiplier");
      x.scale = tree.Flag(n, "scale");
      x.ratio = tree.Flag(n, "ratio");
      x.counts = number && tree.IsAnc(n, number);
      //std::string name = Lower(tree.Name(n));
      std::string name = Lower(tree.Called(n, language));  //said in the language spoken: deux
      for (uint32_t s : tree.NodeSenses(n)) {
        if (tree.senses[s].lang != language) { continue; }
        std::string sp = Lower(tree.Spell(s));
        f[sp].card = x;
        if (sp.find(' ') != std::string::npos) { nf.multi.push_back(sp); }
        if (auto sy = props.find("symbol"); sy != props.end() && !sy->second.words.empty()) { f[sp].symbol = sy->second.words[0]; }
      }
      if (!x.counts || !x.v.Exact() || x.ratio) { continue; }  //ordinals, plurals and spelling: exact numbers only
      double v = x.v.typ;
      if (x.scale) { nf.scales[v] = name; }
      else if (x.mult && v == 100) { nf.hundred = name; }
      else if (!x.mult && !nf.words.count(v)) { nf.words[v] = name; }
      auto op = props.find("ordinal");
      std::string ord = op != props.end() && !op->second.words.empty() ? op->second.words[0] : OrdinalSpell(name);
      f[ord].ord = x;
      nf.ordinals[name] = ord;
      if (x.mult) {  //hundreds, dozens: an uncertain count of them
        NumWord p = x;
        p.plural = true;
        const Prop* c = tree.PropOf(n, "plural");
        p.count = c && c->range ? Amount{c->lo, c->typ, c->hi} : Amount{2, 4, 9};
        f[Inflect(name, "PLURAL")].card = p;
      }
      if (v < 2) { continue; }  //no zeroths or firsts as fractions
      auto fp = props.find("fraction");
      std::vector<std::string> dw;
      if (fp != props.end()) { dw = fp->second.words; } else { dw = {ord, Inflect(ord, "PLURAL")}; }
      for (int i = 0; i < dw.size(); i++) { f[dw[i]].den = v; f[dw[i]].plural = i % 2 == 1; }
      if (dw.size() >= 2 && !nf.dens.count(v)) { nf.dens[v] = {dw[0], dw[1]}; }
    }
    std::ranges::sort(nf.multi, [](const std::string& a, const std::string& b) { return a.size() > b.size(); });
    return nf;
  }

  //static bool IsA_(const std::string& w) { return w == "a" || w == "an"; }

  //A plain number written in digits (5, 2.5): it can join number words (minus 5, 2 thousand)
  static bool Digits(const std::string& w, double& v) {
    return !w.empty() && (std::isdigit((unsigned char)w[0]) || (w[0] == '.' && w.size() > 1)) && w.find('/') == std::string::npos &&
           w.back() != '%' && NumberToken(w, v);
  }

  /* Cardinal (or, with the last word ordinal, ordinal) number in w[i..j). false unless it's exactly one */
  static bool Cardinal(const std::vector<std::string>& w, int i, int j, const NumForms& nf, Amount& val, bool& ordinal) {
    Amount total, cur;
    double lastscale = HUGE_VAL;
    int small = 0;  //last word: 0 a multiplier or nothing, 1 a unit, teen or amount, 2 a tens word
    bool aftermult = false, afterplural = false, of = false;
    int words = 0;
    ordinal = false;
    auto form = [&](int k, NumWord& x, bool& ord) {
      const NumForm* nf_ = nf.Get(w[k]);
      if (double d; !nf_ && Digits(w[k], d)) {  //2 thousand, 1.5 million: digits act as one group
        x = NumWord{};
        x.is = true;
        x.v = Amount::Of(d);
        x.counts = true;
        ord = false;
        return true;
      }
      if (!nf_) { return false; }
      if (nf_->card.is && !nf_->card.ratio) { x = nf_->card; ord = false; return true; }
      if (nf_->ord.is && k == j - 1) { x = nf_->ord; ord = true; return true; }
      return false;
    };
    for (int k = i; k < j; k++) {
      NumWord x;
      bool ord = false;
      if (nf.Is("number-and", w[k])) {
        if (!aftermult || afterplural || k + 1 >= j || !form(k + 1, x, ord) || x.mult) { return false; }
        continue;
      }
      if (nf.Is("number-of", w[k])) {  //hundreds of thousands
        if (!afterplural || k + 1 >= j || !form(k + 1, x, ord) || !x.plural) { return false; }
        of = true;
        continue;
      }
      if (nf.Is("number-a", w[k])) {  //a hundred
        if (k != i || k + 1 >= j || !form(k + 1, x, ord) || !x.mult || x.plural) { return false; }
        cur = Amount::Of(1);
        small = 1;
        words++;
        continue;
      }
      if (!form(k, x, ord)) { return false; }
      if (afterplural && !of) { return false; }  //hundreds ends the number, or goes on with of
      if (x.plural) {
        if (of) { if (x.v.typ == lastscale) { return false; } cur = cur * x.v; }  //hundreds of thousands
        else if (cur.typ != 0 || total.typ != 0) { return false; }  //two hundreds
        else { cur = x.count * x.v; }
        if (x.scale) { total = total + cur; cur = {}; lastscale = x.v.typ; }
        afterplural = true;
        of = false;
        aftermult = true;
        small = 0;
      } else if (x.mult) {
        if (ord && k == i) { cur = Amount::Of(1); }                //the hundredth: one hundred implied
        if (cur.typ <= 0 || cur.typ >= x.v.typ) { return false; }   //four hundred, not hundred alone or four hundred hundred
        if (x.scale) {
          if (x.v.typ >= lastscale) { return false; }               //thousand after million, not thousand after thousand
          total = total + cur * x.v;
          cur = {};
          lastscale = x.v.typ;
        } else {
          cur = cur * x.v;
        }
        small = 0;
        aftermult = true;
      } else if (!x.v.Exact()) {  //a few, several: only to start a group (a few thousand)
        if (cur.typ != 0 || small) { return false; }
        cur = x.v;
        small = 1;
        aftermult = false;
      } else {
        double v = x.v.typ;
        bool tens = v >= 20 && v < 100 && std::fmod(v, 10) == 0 && !Digits(w[k], v);
        if (small == 1 || (small == 2 && v >= 10)) { return false; }  //twenty one, not twenty twelve or one two
        cur = cur + x.v;
        small = tens ? 2 : 1;
        aftermult = false;
      }
      ordinal = ord;
      words++;
    }
    val = total + cur;
    return words > 0 && !of;
  }

  static long long Gcd(long long a, long long b) { return b ? Gcd(b, a % b) : std::llabs(a); }

  //n/d as a token: a decimal when it ends (0.25, 3.5), else a reduced fraction (2/3, 11/3)
  static std::string FracStr(double n, double d) {
    long long a = std::llround(n), b = std::llround(d), g = Gcd(a, b);
    if (g) { a /= g; b /= g; }
    long long r = b;
    while (r % 2 == 0) { r /= 2; }
    while (r % 5 == 0) { r /= 5; }
    char buf[48];
    if (r == 1) { std::snprintf(buf, sizeof buf, "%.12g", (double)a / b); } else { std::snprintf(buf, sizeof buf, "%lld/%lld", a, b); }
    return buf;
  }

  //1st 2nd 3rd 4th 11th 12th 13th 21st 419th
  static std::string OrdStr(double v) {
    long long x = std::llround(v);
    long long a = std::llabs(x);
    //const char* suf = (a % 100 >= 11 && a % 100 <= 13) ? "th" : a % 10 == 1 ? "st" : a % 10 == 2 ? "nd" : a % 10 == 3 ? "rd" : "th";
    std::string ds = std::to_string(a), suf;
    size_t best = 0;
    bool found = false;
    for (auto& [d, s] : ordDigits) {  //morphology.txt digits: the longest the numeral ends in
      if (ds.ends_with(d) && (!found || d.size() > best)) { suf = s; best = d.size(); found = true; }
    }
    return std::to_string(x) + suf;
  }

  static std::string NumStr(double v) {
    char buf[32];
    std::snprintf(buf, sizeof buf, v == std::floor(v) && std::abs(v) < 1e15 ? "%.0f" : "%.12g", v);
    return buf;
  }

  //An amount as a token: 419, or lo..typ..hi when uncertain
  static std::string AmountStr(const Amount& a) {
    if (a.Exact()) { return NumStr(a.typ); }
    if (std::abs(a.typ - (a.lo + a.hi) / 2) < 1e-9 * std::max(1.0, std::abs(a.typ))) { return NumStr(a.lo) + ".." + NumStr(a.hi); }  //a plain range
    return NumStr(a.lo) + ".." + NumStr(a.typ) + ".." + NumStr(a.hi);
  }

  /* w[i..j) as exactly one number of any kind: its value and its token (419, 21st, 2/3, 2.5, -5, 50%, 200..300..500).
     Lowercase words. ordfirst: right after a determiner (the one hundredth dog) an ordinal beats a fraction (1/100).
     kind: 1 exact count (419, 2/3), 2 ordinal, 3 uncertain amount */
  static bool Number(const std::vector<std::string>& w, int i, int j, const NumForms& nf, Amount& val, std::string& tok, bool ordfirst, int& kind) {
    if (j <= i) { return false; }
    bool ord;
    kind = 1;
    //Range: [from] a to b, between a and b
    bool between = nf.Is("range-between", w[i]), from = nf.Is("range-from", w[i]);
    for (int p = i + 1 + (between || from); p < j - 1; p++) {
      if (!nf.Is(between ? "range-and" : "range-to", w[p])) { continue; }
      if (Range(w, i + (between || from), p, j, nf, val, tok)) { kind = 3; return true; }
    }
    if (between || from) { return false; }
    //Approximation: about <number>
    if (const NumForm* x = nf.Get(w[i]); x && x->approx && j - i >= 2) {
      if (!Number(w, i + 1, j, nf, val, tok, false, kind) || kind == 2) { return false; }
      val = val * x->factor;
      tok = AmountStr(val);
      kind = 3;
      return true;
    }
    //Negative: minus <number>
    if (const NumForm* x = nf.Get(w[i]); x && x->neg && j - i >= 2) {
      if (!Number(w, i + 1, j, nf, val, tok, false, kind) || kind == 2 || tok.starts_with("-")) { return false; }
      val = -val;
      if (tok.find("..") != std::string::npos) { tok = AmountStr(val); } else { tok = "-" + tok; }
      return true;
    }
    //Ratio: <number> percent
    if (const NumForm* x = nf.Get(w[j - 1]); x && x->card.ratio && j - i >= 2) {
      for (int k = i; k < j - 1; k++) { if (const NumForm* y = nf.Get(w[k]); y && y->card.ratio) { return false; } }  //once
      if (!Number(w, i, j - 1, nf, val, tok, false, kind) || kind == 2) { return false; }
      tok = x->symbol.empty() ? AmountStr(val * x->card.v) : (tok + x->symbol);
      val = val * x->card.v;
      return true;
    }
    if (ordfirst && Cardinal(w, i, j, nf, val, ord) && ord) {
      tok = OrdStr(val.typ);
      kind = 2;
      return true;
    }
    //Decimal: [cardinal] point digit...
    for (int p = i; p < j; p++) {
      if (!nf.Is("number-point", w[p])) { continue; }
      std::string digits;
      for (int k = p + 1; k < j; k++) {
        const NumForm* x = nf.Get(w[k]);
        if (!x || !x->card.is || !x->card.v.Exact() || x->card.v.typ < 0 || x->card.v.typ > 9 || x->card.mult) { return false; }
        digits += char('0' + (int)x->card.v.typ);
      }
      Amount whole;
      if (digits.empty() || (p > i && (!Cardinal(w, i, p, nf, whole, ord) || ord || !whole.Exact()))) { return false; }
      tok = NumStr(whole.typ) + "." + digits;
      val = Amount::Of(std::strtod(tok.c_str(), nullptr));
      return true;
    }
    //Times a multiplier after a fraction with its article: half a dozen, a quarter of a million
    if (const NumForm* m = nf.Get(w[j - 1]); m && m->card.mult && !m->card.plural && !m->card.ratio && j - i >= 3 && nf.Is("number-a", w[j - 2])) {
      Amount fr;
      std::string ft;
      int fk;
      if (Number(w, i, j - 1, nf, fr, ft, false, fk) && fk == 1) {
        val = fr * m->card.v;
        tok = AmountStr(val);
        return true;
      }
    }
    //Fraction: [numerator | whole and numerator] denominator [of] [a|an]
    int k = j;
    bool absorbed = false;
    if (k - 1 > i && nf.Is("number-a", w[k - 1])) {
      k--;
      absorbed = true;
      if (k - 1 > i && nf.Is("number-of", w[k - 1])) { k--; }
    }
    const NumForm* dn = nf.Get(w[k - 1]);
    if (dn && dn->den > 0) {
      double d = dn->den;
      Amount n = Amount::Of(1), whole;
      bool ok = false;
      if (k - 1 == i) {
        ok = absorbed;  //half an hour; half alone stays a word
      } else if (k - 1 == i + 1 && nf.Is("number-a", w[i])) {
        ok = true;      //a third
      } else {
        for (int q = i + 1; q < k - 1 && !ok; q++) {  //three and a half, one and two thirds
          if (!nf.Is("number-and", w[q]) || !Cardinal(w, i, q, nf, whole, ord) || ord) { continue; }
          if (q + 1 == k - 2 && nf.Is("number-a", w[q + 1])) { n = Amount::Of(1); ok = true; }
          else if (Cardinal(w, q + 1, k - 1, nf, n, ord) && !ord) { ok = true; }
        }
        if (!ok) { whole = {}; ok = Cardinal(w, i, k - 1, nf, n, ord) && !ord; }
      }
      if (ok && n.Exact() && whole.Exact() && (n.typ == 1) == !dn->plural) {  //one fifth, two fifths
        val = Amount::Of(whole.typ + n.typ / d);
        tok = FracStr(whole.typ * d + n.typ, d);
        return true;
      }
      if (absorbed) { return false; }
    }
    //Cardinal or ordinal
    if (!Cardinal(w, i, j, nf, val, ord)) { return false; }
    kind = ord ? 2 : val.Exact() ? 1 : 3;
    tok = ord ? OrdStr(val.typ) : AmountStr(val);
    return true;
  }

  /* A range w[i..p) to w[p+1..j): its ends must be numbers that rise. A multiplier or ratio ending the range spreads
     to a bare first end when that keeps it rising: two to three hundred => 200..300 */
  static bool Range(const std::vector<std::string>& w, int i, int p, int j, const NumForms& nf, Amount& val, std::string& tok) {
    Amount a, b;
    std::string at, bt;
    int ak, bk;
    if (!Number(w, i, p, nf, a, at, false, ak) || ak == 2 || !Number(w, p + 1, j, nf, b, bt, false, bk) || bk == 2) { return false; }
    const NumForm* m = nf.Get(w[j - 1]);
    if (m && (m->card.mult || m->card.ratio) && !m->card.plural) {
      bool bare = true;
      for (int k = i; k < p; k++) { if (const NumForm* y = nf.Get(w[k]); y && (y->card.mult || y->card.ratio)) { bare = false; } }
      std::vector<std::string> spread(w.begin() + i, w.begin() + p);
      spread.push_back(w[j - 1]);
      Amount s;
      std::string st;
      int sk;
      if (bare && Number(spread, 0, spread.size(), nf, s, st, false, sk) && sk != 2 && s.typ < b.typ) { a = s; at = st; }
    }
    if (a.hi >= b.lo || a.typ >= b.typ) { return false; }
    val = {a.lo, (a.typ + b.typ) / 2, b.hi};
    bool simple = a.Exact() && b.Exact() && at.find("..") == std::string::npos && bt.find("..") == std::string::npos;
    tok = simple ? at + ".." + bt : AmountStr(val);  //10%..15%, 2/3..3/4, or lo..typ..hi
    return true;
  }

  //Lowercase words, hyphens split (twenty-one; 5-10 => 5 to 10), amount words with spaces joined (a few)
  static std::vector<std::string> NumWords(const std::vector<std::string>& toks, const NumForms& nf, std::vector<std::string>* orig = nullptr) {
    std::vector<std::string> t, o;
    for (const std::string& tok : toks) {
      std::vector<std::string> parts;
      std::stringstream ss(tok);
      for (std::string p; std::getline(ss, p, '-');) { parts.push_back(p); }
      double d;
      bool digits = parts.size() == 2 && Digits(parts[0], d) && Digits(parts[1], d);
      if (digits) { t.insert(t.end(), {parts[0], nf.W("range-to"), parts[1]}); o.insert(o.end(), {parts[0], nf.W("range-to"), parts[1]}); continue; }
      bool num = parts.size() > 1 && std::ranges::all_of(parts, [&](const std::string& p) { return nf.Get(Lower(p)) != nullptr; });
      if (num) { for (auto& p : parts) { t.push_back(Lower(p)); o.push_back(p); } } else { t.push_back(Lower(tok)); o.push_back(tok); }
    }
    std::vector<std::string> out, oout;
    auto numeric = [&](const std::string& p) {
      double d;
      const NumForm* x = nf.Get(p);
      return Digits(p, d) || (x && (x->card.is || x->ord.is));
    };
    for (int i = 0; i < t.size();) {
      bool joined = false;
      for (const std::string& m : nf.multi) {  //a few, a couple
        //per cent is percent only after a unitless amount (100 per cent); after units it's per (2 cents per cent)
        if (const NumForm* x = nf.Get(m); x && x->card.ratio && (out.empty() || !numeric(out.back()))) { continue; }
        std::stringstream ss(m);
        std::vector<std::string> mw;
        for (std::string x; ss >> x;) { mw.push_back(x); }
        if (i + mw.size() > t.size() || !std::equal(mw.begin(), mw.end(), t.begin() + i)) { continue; }
        out.push_back(m);
        std::string oj;
        for (int k = 0; k < mw.size(); k++) { oj += (k ? " " : "") + o[i + k]; }
        oout.push_back(oj);
        i += mw.size();
        joined = true;
        break;
      }
      if (!joined) { out.push_back(t[i]); oout.push_back(o[i]); i++; }
    }
    if (orig) { *orig = oout; }
    return out;
  }

  //The value of a whole word list as one number (four hundred and nineteen => 419). false if it isn't one
  bool NumberOf(const std::vector<std::string>& words, Amount& val, std::string& tok) const {
    NumForms nf = Forms();
    std::vector<std::string> w = NumWords(words, nf);
    int kind;
    return Number(w, 0, w.size(), nf, val, tok, false, kind);
  }
  bool NumberOf(const std::vector<std::string>& words, double& val, std::string& tok) const {
    Amount a;
    if (!NumberOf(words, a, tok)) { return false; }
    val = a.typ;
    return true;
  }

  /* Two numbers in a row mean "or" only when the second is the next one up at the first's last place: two three
     days, one thousand two thousand dollars, twenty thirty. Otherwise they belong to different phrases, likely
     different sentences (divisible by two | four is even): speech has no period between them */
  static double Value(const std::string& w, const NumForms& nf) {  //an exact number piece's value (-1: none)
    double v = -1;
    if (Digits(w, v)) { return v; }
    const NumForm* x = nf.Get(Lower(w));
    return x && x->card.is && x->card.v.Exact() ? x->card.v.typ : -1;
  }
  static bool Consecutive(double x, double y) {
    if (x <= 0 || x != std::floor(x)) { return false; }
    double step = 1;
    while (std::fmod(x, step * 10) == 0) { step *= 10; }
    return y - x == step;
  }
  //Tokens with number phrases joined: {four, hundred, and, nineteen, dogs} => {419, dogs}. Splits twenty-one
  std::vector<std::string> Numbers(const std::vector<std::string>& toks) const {
    NumForms nf = Forms();
    std::vector<std::string> t;
    std::vector<std::string> low = NumWords(toks, nf, &t);
    auto isnum = [&](const std::string& p) {
      double d;
      //return nf.Get(p) || Digits(p, d) || p == "and" || p == "point" || p == "of" || IsA_(p) || p == "to" || p == "from" || p == "between";
      return nf.Get(p) || Digits(p, d) || nf.Is("number-and", p) || nf.Is("number-point", p) || nf.Is("number-of", p) || nf.Is("number-a", p) ||
             nf.Is("range-to", p) || nf.Is("range-from", p) || nf.Is("range-between", p);
    };
    auto det = [&](int i) {  //a determiner that isn't a number: the, my, this
      if (i < 0 || nf.Get(low[i])) { return false; }
      for (uint32_t s : tree.SensesOf(low[i])) { if (IsDeterminer(tree.senses[s].node)) { return true; } }
      return false;
    };
    /* Fewest pieces, from the end: a joined phrase costs 1, a single number word 1, a malformed single one
       (a multiplier alone: thousand) MALFORMED, any other word 0. Ties keep the longer phrase first */
    constexpr int MALFORMED = 10, MAXLEN = 40;
    int n = t.size();
    std::vector<int> cost(n + 1, 0), next(n + 1, 0), kind(n + 1, 0);
    std::vector<std::string> piece(n + 1);
    for (int i = n - 1; i >= 0; i--) {
      cost[i] = 1 << 30;
      if (isnum(low[i])) {
        for (int j = std::min(n, i + MAXLEN); j >= i + 2; j--) {
          if (!isnum(low[j - 1]) || 1 + cost[j] >= cost[i]) { continue; }
          Amount v;
          std::string tok;
          int k;
          if (Number(low, i, j, nf, v, tok, det(i - 1), k)) { cost[i] = 1 + cost[j]; next[i] = j; piece[i] = tok; kind[i] = k; }
        }
      }
      const NumForm* x = nf.Get(low[i]);
      double dg;
      bool digits = Digits(low[i], dg);
      int single = digits ? 1 : !x || (!x->card.is && !x->ord.is) ? 0 : (x->card.mult && !x->card.plural) || x->card.ratio ? MALFORMED : 1;
      if (single + cost[i + 1] < cost[i]) {
        cost[i] = single + cost[i + 1];
        next[i] = i + 1;
        piece[i] = t[i];
        bool exact = digits || (x && x->card.is && x->card.counts && x->card.v.Exact() && !x->card.mult);
        kind[i] = exact ? 1 : x && x->card.is && (!x->card.v.Exact() || x->card.plural) ? 3 : 0;
        if (x && x->card.plural) { piece[i] = AmountStr(x->card.count * x->card.v); }  //hundreds => 200..400..900
      }
    }
    std::vector<std::string> out;
    int prevkind = 0;
    for (int i = 0; i < n; i = next[i]) {
      //if (kind[i] == 1 && prevkind == 1) { out.push_back("or"); }  //one thousand two thousand: 1000 or 2000
      if (kind[i] == 1 && prevkind == 1 && Consecutive(Value(out.back(), nf), Value(piece[i], nf))) { out.push_back(nf.W("number-or")); }  //one thousand two thousand: 1000 or 2000
      if (nf.Is("number-of", low[i]) && prevkind == 3 && next[i] < n && !det(next[i]) && !nf.Get(low[next[i]])) { prevkind = 0; continue; }  //a couple of dogs
      out.push_back(piece[i]);
      prevkind = kind[i];
    }
    return out;
  }

  //Is mw an adverb of how far that starts as a thing does (a little, a lot; not no longer)?
  bool HowFar1(const std::vector<std::string>& mw) const {
    std::string w;
    for (const std::string& x : mw) { w += Sep(w, " ") + x; }
    const auto of = [](const std::string& x, uint32_t what) { return std::ranges::any_of(tree.WordSenses(x, language), [&](uint32_t s) { const uint32_t n = tree.senses[s].node; return tree.BranchNode(n) == what && (what != CORE(adverb) || tree.PropOf(n, "degree")); }); };
    return of(w, CORE(adverb)) && of(mw[0], CORE(determiner));
  }
  //Can w go on with a thing begun: mouse, brown, of?
  bool Goes(const std::string& w) const {
    Lexicon& me = const_cast<Lexicon&>(*this);  //(Analyze only remembers what it looked up)
    const auto as = me.Analyze(w);
    if (!w.empty() && std::isalpha((unsigned char)w[0]) && std::ranges::none_of(as, [&](const Analysis& a) { return !tree.WordSenses(a.lemma, language).empty(); })) { return true; }  //not known: most likely a thing
    return std::ranges::any_of(as, [&](const Analysis& a) { return std::ranges::any_of(tree.WordSenses(a.lemma, language), [&](uint32_t s) { const uint32_t n = tree.senses[s].node, b = tree.BranchNode(n); return b == CORE(noun) || b == CORE(adjective) || n == CORE(of); }); });
  }
  /* Tokens with the tree's multi-word spellings joined: {how, much, wood} => {how much, wood}. Longest first.
     Number and approximation words are left to Numbers (per cent joins only after a number) */
  std::vector<std::string> Phrases(const std::vector<std::string>& toks) const {
    NumForms nf = Forms();
    std::vector<std::vector<std::string>> multi;
    for (uint32_t s = 1; s < tree.senses.size(); s++) {
      if (!tree.nodes[tree.senses[s].node].live) { continue; }
      std::string sp = Lower(tree.Spell(s));
      if (sp.find(' ') == std::string::npos || nf.Get(sp) || Doing(s)) { continue; }  //put on: apart (TWO-WORD VERBS)
      std::stringstream ss(sp);
      std::vector<std::string> mw;
      for (std::string x; ss >> x;) { mw.push_back(x); }
      multi.push_back(mw);
    }
    std::ranges::sort(multi, [](auto& a, auto& b) { return a.size() > b.size(); });
    std::vector<std::string> out;
    for (int i = 0; i < toks.size();) {
      bool joined = false;
      for (auto& mw : multi) {
        if (i + mw.size() > toks.size()) { continue; }
        bool same = true;
        for (int k = 0; k + 1 < mw.size() && same; k++) { same = Lower(toks[i + k]) == mw[k]; }
        const std::string last = Lower(toks[i + mw.size() - 1]);
        if (!same || (last != mw.back() && last != Lower(Inflect(mw.back(), "PLURAL")))) { continue; }  //web pages, as web page
        if (i + mw.size() < toks.size() && HowFar1(mw) && Goes(Lower(toks[i + mw.size()]))) { continue; }  //a little mouse, a lot of dogs: not a little
        std::string j;
        for (int k = 0; k < mw.size(); k++) { j += (k ? " " : "") + toks[i + k]; }
        out.push_back(j);
        i += mw.size();
        joined = true;
        break;
      }
      if (!joined) { out.push_back(toks[i++]); }
    }
    return out;
  }

  //An ordinal token: first, nineteenth, 21st => its value. -1 if not one
  double OrdinalOf(const std::string& tok) const {
    std::string low = Lower(tok);
    size_t d = low.starts_with("-") ? 1 : 0;
    while (d < low.size() && std::isdigit((unsigned char)low[d])) { d++; }
    if (d && d + 2 == low.size()) {
      double v = std::strtod(low.c_str(), nullptr);
      if (OrdStr(v) == low) { return v; }
    }
    //NumForms nf = Forms();
    static NumForms nf;  //asked of every noun phrase that may be a time: made again only when there's another word or language
    static std::tuple<uint64_t, size_t, size_t, uint32_t, int> of;
    if (const std::tuple<uint64_t, size_t, size_t, uint32_t, int> now{tree.gen.v, tree.nodes.size(), tree.senses.size(), language, cons.gen}; nf.f.empty() || of != now) { nf = Forms(); of = now; }
    const NumForm* x = nf.Get(low);
    return x && x->ord.is ? x->ord.v.typ : -1;
  }

  /******************** SPELLING NUMBERS ***********************/
  /* Numbers back to words, from the same tree data (so new words spell too):
       419 => four hundred and nineteen      419000 => four hundred and nineteen thousand    -5 => minus five
       21st => twenty-first                  2/3 => two thirds    0.2 => zero point two     1/5 => one fifth
       3.5 => three point five               50% => fifty percent    200..300..500 => about three hundred
     "and" goes before the last part under 100 when something comes before it (two thousand and five) */
  static std::string Below100(long long r, const NumForms& nf) {
    if (auto it = nf.words.find(r); it != nf.words.end()) { return it->second; }
    auto t = nf.words.find(r / 10 * 10), u = nf.words.find(r % 10);
    if (t == nf.words.end() || u == nf.words.end()) { return std::to_string(r); }
    return t->second + "-" + u->second;
  }

  static std::string Below1000(long long g, const NumForms& nf) {
    if (g < 100 || nf.hundred.empty()) { return Below100(g, nf); }
    std::string out = Below100(g / 100, nf) + " " + nf.hundred;
    if (g % 100) { out += " and " + Below100(g % 100, nf); }
    return out;
  }

  static std::string SpellInt(long long v, const NumForms& nf) {
    if (v < 0) { return nf.negword + " " + SpellInt(-v, nf); }
    if (v == 0) { return nf.words.count(0) ? nf.words.at(0) : "0"; }
    std::vector<std::string> parts;
    long long rest = v;
    for (auto& [sv, name] : nf.scales) {
      long long s = (long long)sv;
      if (rest < s) { continue; }
      long long q = rest / s;
      parts.push_back((q >= 1000 ? SpellInt(q, nf) : Below1000(q, nf)) + " " + name);
      rest %= s;
    }
    if (rest >= 1000) { parts.push_back(std::to_string(rest)); rest = 0; }  //no scale word big enough
    if (rest) { parts.push_back((!parts.empty() && rest < 100 ? nf.W("number-and") + " " : "") + Below1000(rest, nf)); }
    std::string out;
    for (int i = 0; i < parts.size(); i++) { out += (i ? " " : "") + parts[i]; }
    return out;
  }

  static std::string SpellOrdinal(long long v, const NumForms& nf) {
    std::string s = SpellInt(v, nf);
    std::string one = (nf.words.count(1) ? nf.words.at(1) : "1") + " ";
    size_t ol = one.size();
    if (s.starts_with(one) && s.find(' ', ol) == std::string::npos && (nf.hundred == s.substr(ol) || std::ranges::any_of(nf.scales, [&](auto& x) { return x.second == s.substr(ol); }))) {
      s = s.substr(ol);  //100th => hundredth: "one hundredth" alone reads as 1/100
    }
    size_t cut = s.find_last_of(" -");
    std::string head = cut == std::string::npos ? "" : s.substr(0, cut + 1), last = cut == std::string::npos ? s : s.substr(cut + 1);
    auto it = nf.ordinals.find(last);
    return head + (it != nf.ordinals.end() ? it->second : nf.ordinal ? nf.ordinal(last) : last);
  }

  static std::string SpellFraction(long long n, long long d, const NumForms& nf) {
    if (d < 0) { n = -n; d = -d; }
    if (n < 0) { return nf.negword + " " + SpellFraction(-n, d, nf); }
    long long g = Gcd(n, d);
    if (g) { n /= g; d /= g; }
    if (d == 1) { return SpellInt(n, nf); }
    long long whole = n / d, r = n % d;
    auto den = [&](bool plural) {
      if (auto it = nf.dens.find(d); it != nf.dens.end()) { return plural ? it->second.second : it->second.first; }
      return plural && nf.plural ? nf.plural(SpellOrdinal(d, nf)) : SpellOrdinal(d, nf);
    };
    std::string one = nf.words.count(1) ? nf.words.at(1) : "1";
    std::string frac = r == 1 ? (whole ? nf.W("number-a") : one) + " " + den(false) : SpellInt(r, nf) + " " + den(true);
    return whole ? SpellInt(whole, nf) + " " + nf.W("number-and") + " " + frac : frac;
  }

  //Any number token in words: 419, -5, 21st, 2/3, 2.5, 50%, 200..300..500. "" if it isn't one
  std::string Spell(const std::string& tok) const {
    NumForms nf = Forms();
    std::string pct;
    for (auto& [w, x] : nf.f) { if (x.symbol == "%" && (pct.empty() || w.size() < pct.size())) { pct = w; } }  //percent, not per cent
    if (tok.size() > 1 && tok.back() == '%' && !pct.empty()) {
      std::string s = Spell(tok.substr(0, tok.size() - 1));
      return s.empty() ? "" : s + " " + pct;
    }
    if (size_t d1 = tok.find(".."); d1 != std::string::npos) {
      Amount a;
      if (!AmountToken(tok, a)) { return ""; }
      size_t d2 = tok.find("..", d1 + 2);
      //if (d2 == std::string::npos) { return Spell(tok.substr(0, d1)) + " to " + Spell(tok.substr(d1 + 2)); }  //2..3: two to three
      if (d2 == std::string::npos) { return Spell(tok.substr(0, d1)) + " " + RoleWord("range-to") + " " + Spell(tok.substr(d1 + 2)); }  //2..3: two to three (grammar.txt range-to)
      return "about " + Spell(NumStr(a.typ));
    }
    if (double o = OrdinalOf(tok); o != -1 && std::isdigit((unsigned char)tok[tok.starts_with("-") ? 1 : 0])) { return SpellOrdinal(std::llround(o), nf); }
    if (size_t sl = tok.find('/'); sl != std::string::npos) {
      double a, b;
      char dim;
      if (!ParseQty(tok.substr(0, sl), a, dim) || !ParseQty(tok.substr(sl + 1), b, dim) || b == 0) { return ""; }
      return SpellFraction(std::llround(a), std::llround(b), nf);
    }
    double v;
    if (!NumberToken(tok, v)) { return ""; }
    if (size_t dot = tok.find('.'); dot != std::string::npos) {  //digits after the point one by one
      //std::string out = SpellInt(std::llround(std::trunc(v)), nf) + " point";
      std::string out = SpellInt(std::llround(std::trunc(v)), nf) + " " + RoleWord("number-point");  //grammar.txt
      if (v < 0 && std::trunc(v) == 0) { out = nf.negword + " " + out; }
      for (char c : tok.substr(dot + 1)) { out += " " + SpellInt(c - '0', nf); }
      return out;
    }
    return SpellInt(std::llround(v), nf);
  }

  /******************** TWO-WORD VERBS ***********************/
  /* A verb and a little word that mean something together (put on: not putting, wearing). It's a concept whose word has a space in it,
     a verb's word otherwise: any form of its first word (puts, putting, was put) has its categories too, each wanting the little word
     as well, right after it (put on a hat) or after its object (put a hat on, APART_W). So the parse has both, the words' own meanings
     and theirs together, and what's said with them tells. Learned from a source when met: TAI.h TWO-WORD VERBS */
  static constexpr float APART_W = 0.8f;
  bool pairing = false;  //looking a word up for the parse: a verb known only in a pair has its forms (elsewhere it's a word not known yet, to be looked up)
  struct TwoWords {
    std::map<std::string, std::vector<std::pair<std::string, uint32_t>>> of;  //put => on, its sense
    std::set<std::string> after;                                              //on
  };
  static bool Doing(uint32_t s) { return std::ranges::any_of(tree.senses[s].types, [](const auto& t) { return IsVerbClass(wtypes.types[t.first].cls); }); }
  const TwoWords& Twos() const {
    static TwoWords two;
    static std::tuple<uint64_t, size_t, uint32_t> of{~0ull, 0, 0};
    if (const std::tuple<uint64_t, size_t, uint32_t> now{tree.gen.v, tree.senses.size(), language}; of != now) {
      two = {};
      of = now;
      for (uint32_t s = 1; s < tree.senses.size(); s++) {
        if (tree.senses[s].lang != language || tree.senses[s].types.empty()) { continue; }
        const std::string w = Lower(tree.Spell(s));
        const size_t sp = w.find(' ');
        if (sp == std::string::npos || w.find(' ', sp + 1) != std::string::npos || !Doing(s)) { continue; }
        two.of[w.substr(0, sp)].push_back({w.substr(sp + 1), s});
        two.after.insert(w.substr(sp + 1));
      }
    }
    return two;
  }
  void TwoItems(std::vector<LexItem>& items, const Analysis& a) {
    const auto it = Twos().of.find(a.lemma);
    if (it == Twos().of.end()) { return; }
    const std::vector<std::pair<std::string, uint32_t>> ps = it->second;
    for (const auto& [p, s] : ps) {
      if (!tree.senses[s].live || !tree.nodes[tree.senses[s].node].live) { continue; }
      const uint32_t pc = Constructions::WordCat(p);
      for (auto [ti, w] : tree.senses[s].types) {
        if (!IsVerbClass(wtypes.types[ti].cls) || !ClassFits(a.need, wtypes.types[ti].cls)) { continue; }
        const size_t from = items.size();
        AddSenses(items, wtypes.types[ti], tree.senses[s].sym, s, a, w);
        for (size_t k = from, n = items.size(); k < n; k++) {
          const LexItem x = items[k];
          const uint32_t v = FreshVar();
          items[k] = {cats.Func(x.cat, dirs.obj, pc), MkLam(v, x.term), x.weight, x.type};
          const Cat c = cats.Get(x.cat);
          if (!c.IsFunc() || c.left != dirs.obj || c.arg != CAT_NP) { continue; }
          const uint32_t o = FreshVar(), v2 = FreshVar();
          items.push_back({cats.Func(cats.Func(c.res, dirs.obj, pc), dirs.obj, CAT_NP), MkLam(o, MkLam(v2, Norm(MkApp(x.term, {MkVar(o)})))), x.weight * APART_W, x.type});
        }
      }
    }
  }

  /******************** LOOKUP ***********************/
  //Items for every category + template of type wt, with the analysis' inflection applied.
  //sense: the word's sense ID in the tree (0 for guessed words), carried into the term
  /* FORMS BY MEANING: one word, two doings, each its own past (the dictionary's past PAST PARTICIPLE on the doing: lying, past lied lied; reclining,
     past lay lain). The forms both have (lie, lies, lying) go by where it is (Parser.h PLACED) */
  static bool FormOfIt(const std::string& tok, const Analysis& a, uint32_t node) {
    const Prop* p = node && tree.IsVerbConcept(node) ? tree.PropOf(node, "past") : nullptr;
    const std::string low = Lower(tok);
    if (!p || low == a.lemma) { return true; }
    const bool past = a.swap == CAT_SEN || (!a.swap && a.tags.size() == 1 && syms.Name(a.tags[0]) == "PAST");
    return !past || IsIn(low, p->words);
  }
  void AddSenses(std::vector<LexItem>& items, const WordType& wt, uint32_t wsym, uint32_t sense, const Analysis& a, float w) {
    for (const TypeSense& ts : wt.senses) {
      uint32_t cat = a.swap ? SwapResult(ts.cat, CAT_S, a.swap) : ts.cat;
      if (a.swap && cat == ts.cat) { continue; }  //no S to turn into a bare/-ing/participle form
      items.push_back({cat, Instantiate(ts.tmpl, wsym, sense, a.tags), w * ts.weight, wt.name});
      if (!a.swap && !a.tags.empty() && HasOrder("verb-inverted")) { Inverted(items, cat, items.back().term, w * ts.weight * INVERT_W, wt.name); }
    }
  }
  /* INVERTED VERBS: a language that asks by saying a full verb before its subject (grammar.txt order verb-inverted: veux-tu
     une pomme?, où va le chien?, que mange le chien?): a finite verb with its subject first after it, then its objects:
     S\NP => Sq/NP, (S\NP)/NP => (Sq/NP)/NP, its meaning asked. Rarer than its statement (INVERT_W) */
  static constexpr float INVERT_W = 0.2f;
  void Inverted(std::vector<LexItem>& items, uint32_t cat, uint32_t term, float w, const std::string& type) const {
    std::vector<uint32_t> args;  //its objects, outermost first
    uint32_t c = cat;
    if (cat == CAT_VPMOD || cats.Get(cat).IsMod()) { return; }
    for (Cat x = cats.Get(c); c != CAT_VP; x = cats.Get(c)) {
      if (!x.IsFunc() || x.left != dirs.obj) { return; }
      args.push_back(x.arg);
      c = x.res;
    }
    uint32_t sv = FreshVar(), t = term, q = CAT_SQ;
    std::vector<uint32_t> vs;
    for (size_t i = 0; i < args.size(); i++) { vs.push_back(FreshVar()); t = MkApp(t, {MkVar(vs[i])}); }
    t = MkApp(MkTag("QUESTION"), {MkApp(t, {MkVar(sv)})});
    for (int i = (int)args.size() - 1; i >= 0; i--) { t = MkLam(vs[i], t); }
    for (int i = (int)args.size() - 1; i >= 0; i--) { q = cats.Func(q, dirs.obj, args[i]); }
    items.push_back({cats.Func(q, dirs.avp, CAT_NP), Norm(MkLam(sv, t)), w, type});
  }
  void AddType(std::vector<LexItem>& items, const std::string& type, uint32_t wsym, const Analysis& a, float w, uint32_t sense = 0) {
    int ti = wtypes.Find(type);
    if (ti >= 0) { AddSenses(items, wtypes.types[ti], wsym, sense, a, w); }
  }

  //What constructions make of a word (Construct.h): the senses hanging on it, and the category only it fills
  void ConsItems(const std::string& tok, std::vector<LexItem>& items) {
    if (cons.heads.empty() && cons.fixed.empty() && Twos().after.empty()) { return; }
    std::set<std::string> filled;
    for (const Analysis& a : Analyze(Lower(tok))) {
      if (auto it = cons.heads.find(a.lemma); it != cons.heads.end()) {
        for (int i : it->second) {
          const Construction& c = cons.all[i];
          if (!ClassFits(a.need, c.type.cls) || (!c.forms.empty() && !c.forms.contains(TagForm(a)))) { continue; }
          size_t from = items.size();
          AddSenses(items, c.type, syms.Get(a.lemma), 0, a, 1);
          for (size_t k = from; k < items.size(); k++) { items[k].term = Constructions::Words(items[k].term); }
        }
      }
      if ((cons.fixed.contains(a.lemma) || Twos().after.contains(a.lemma)) && filled.insert(a.lemma).second) { items.push_back({Constructions::WordCat(a.lemma), MkTag(a.lemma), 1, "fixed"}); }
    }
  }
  //A row read as a sentence of the language, to see what it means word by word (Parser.h IDIOMS): its slots, its verb in the present
  bool RowItems(const std::string& tok, std::vector<LexItem>& items) {
    if (tok[0] == 2) {
      std::string v = tok.substr(1);
      for (uint32_t s : tree.WordSenses(v, language)) {
        for (auto [ti, w] : tree.senses[s].types) { if (ClassFits("verb", wtypes.types[ti].cls)) { AddSenses(items, wtypes.types[ti], tree.senses[s].sym, s, Tagged(v, "PRESENT"), w); } }
      }
      return true;
    }
    if (tok[0] != 1) { return false; }
    size_t c = tok.find(':');
    uint32_t s = Constructions::SlotSym(tok.substr(1, c - 1));
    std::string kind = tok.substr(c + 1);
    if (kind == "action") { uint32_t v = FreshVar(); s = MkLam(v, MkApp(s, {MkVar(v)})); }
    items.push_back({Constructions::CatOf(kind), s, 1, "slot"});
    return true;
  }
  //Every (category, meaning) a token can have: each sense of each reading (homographs give several)
  //PROBLEM: the parser keeps one item per category per span, so two same-category homographs (bat the animal,
  //bat the club) are decided by order here. Needs context: what the verb expects of its arguments
  static constexpr float JOINED_IS = 0.1f;  //is, joined, with a thing or a quality after it: the woman's book is hers, though the woman's a teacher is one; the man's small cat is beautiful
  static constexpr float ALONE_W = 0.3f;   //the oldest, with no noun after it
  static constexpr float JOINED_W = 0.9f;  //each later word a joined form can be is this much less likely (a tie goes to the first)
  //pairs: with what the word is in a two-word verb; without, whether the word itself is known can be told
  std::function<bool(const Analysis&, uint32_t)> only;  //the next word looked up is only what this lets it be: a form of a sense (Parser::onlyAs)
  std::map<std::string, uint32_t> meant;  //in the sentence being read, what a word that may be several things is (TAI.h WHICH IS MEANT): its concept
  std::function<bool(const std::string&)> ownThing;  //is this form of another word a thing by itself too, as far as can be told: a wound, a rose (TAI.h FORMS THAT ARE WORDS)?
  std::vector<LexItem> Lookup(const std::string& tok, bool pairs = true) {
    std::vector<LexItem> items;
    if (!tok.empty() && RowItems(tok, items)) { return items; }
    if (const std::vector<std::string>& ws = JoinedWords(tok); !ws.empty() && !joining) {  //'s: has, is (grammar.txt order: JOINED)
      joining = true;
      items = Lookup(tok);  //its own senses ('s the possessive)
      float w = 1;
      for (const std::string& f : ws) {
        helping = true;
        std::vector<LexItem> is = Lookup(f);
        helping = false;
        if (is.empty()) { is = Lookup(f); }  //never a helper
        for (LexItem li : is) { li.weight *= w * (li.type == "aux.be" && (CatStr(li.cat).ends_with("NP") || CatStr(li.cat).ends_with("ADJ")) ? JOINED_IS : 1); items.push_back(li); }
        w *= JOINED_W;
      }
      joining = false;
      return items;
    }
    if (IsMention(tok)) { items.push_back({CAT_NP, MkTag(tok), 1, "mention"}); return items; }
    if (IsFormula(tok)) {  //$n² + n$: read whole (Math.h: an expression, or a statement)
      if (formulaItems) { formulaItems(tok.substr(1, tok.size() - 2), items); }
      return items;
    }
    std::vector<LexItem> two;  //put on (TWO-WORD VERBS)
    pairing = pairs;
    const std::vector<Analysis> as = Analyze(Lower(tok));
    pairing = false;
    for (const Analysis& a : as) {
      if (pairs) { TwoItems(two, a); }
      for (uint32_t s : tree.WordSenses(a.lemma, language)) {  //words of the language read (Tree.h LANGUAGES)
        if (only && !only(a, s)) { continue; }
        if (!FormOfIt(tok, a, tree.senses[s].node)) { continue; }  //lay is no form of saying what isn't so
        if (const auto it = meant.empty() ? meant.end() : meant.find(a.lemma); it != meant.end() && tree.senses[s].node != it->second && tree.BranchNode(tree.senses[s].node) == tree.BranchNode(it->second)) { continue; }
        const Sense& x = tree.senses[s];
        for (auto [ti, w] : x.types) {
          if (helping && IsVerbClass(wtypes.types[ti].cls) && wtypes.types[ti].cls != "aux" && wtypes.types[ti].cls != "copula") { continue; }  //the woman's book: her book, not that she has one
          if (ClassFits(a.need, wtypes.types[ti].cls)) { AddSenses(items, wtypes.types[ti], x.sym, s, a, w); }
          else if (wtypes.types[ti].cls == "modal" && a.need == "verb" && !a.swap && a.tags.size() == 1 && InRole("modal-forms", syms.Name(a.tags[0]))) {
            AddSenses(items, wtypes.types[ti], x.sym, s, Analysis{a.lemma}, w);  //va, peut: a modal agreeing with its subject, its tense the modal's own (grammar.txt modal-forms)
          }
          else if (wtypes.types[ti].cls == "modal" && a.need == "verb" && a.swap && InRole("modal-forms", TagForm(a))) { AddSenses(items, wtypes.types[ti], x.sym, s, a, w); }  //il va devoir manger
          else if (wtypes.types[ti].cls == "modal" && a.need == "verb" && !a.swap) { ModalItems(items, wtypes.types[ti], a, w); }  //pouvait, devrait
        }
      }
    }
    for (const Analysis& a : as) {  //the oldest; two years younger
      const std::string_view tag = a.tags.size() == 1 ? syms.Name(a.tags[0]) : "";
      const bool most = tag == "SUPERLATIVE";
      if (!most && tag != "COMPARATIVE") { continue; }
      for (uint32_t s : tree.WordSenses(a.lemma, language)) {
        const auto is = [&](const char* type) { return std::ranges::any_of(tree.senses[s].types, [&](const auto& t) { return wtypes.types[t.first].name == type; }); };
        if (!most && is("determiner") && (tree.senses[s].node == CORE(many) || tree.senses[s].node == CORE(few))) { AddType(items, "adjective.count", tree.senses[s].sym, a, 1, s); }  //more apples, fewer
        if (is("adjective")) { AddType(items, "adverb.than", tree.senses[s].sym, a, ALONE_W, s); }  //slept longer, swam fastest
        if (is("adjective") && (most || !is("adjective.measure"))) { AddType(items, most ? "adjective.alone" : "adjective.more", tree.senses[s].sym, a, most ? ALONE_W : 1, s); }
      }
    }
    ConsItems(tok, items);
    if (double v = OrdinalOf(tok); v >= 0) {  //first, nineteenth, 21st => 1st, 19th, 21st (beside any other senses: second)
      std::string o = OrdStr(v);
      AddType(items, "ordinal", syms.Get(o), {o}, 1);
    }
    if (items.empty()) { Guess(tok, items); } else { SwitchRoles(tok, items); }  //turned, known only in turn into: guessed by itself
    items.insert(items.end(), two.begin(), two.end());
    if (tok.size() == 1 && std::isupper((unsigned char)tok[0]) && tok != "I" && !items.empty() && items.back().type != "name?") {  //let A be a matrix: a letter too (A dog: the article, if it parses so)
      items.push_back({CAT_NP, MkTag(tok + "*"), UNKNOWN_W, "name?"});
    }
    return items;
  }

  /******************** UNKNOWN WORDS ***********************/
  /* The stem of an unknown word ending in -s (a plural noun or a verb's he/she form): zorps => zorp, blarches => blarch,
     flies => fly. "" if it doesn't look like one: bus, glass, this (-ss, -us, -is) */
  //A guessed stem of low in form by the guess rules (morphology.txt): zorps => zorp (PRESENT), zorping => zorp (ING); ""
  std::string GuessOf(const std::string& low, const std::string& form) const {
    if (form == "PRESENT" || form == "PLURAL") { for (const std::string& e : nots) { if (low.ends_with(e)) { return ""; } } }
    for (const GuessRule& g : guesses) {
      if (!IsIn(form, g.forms) || (int)low.size() < g.min || !low.ends_with(g.ending)) { continue; }
      return low.substr(0, low.size() - g.ending.size()) + g.put;
    }
    return "";
  }
  //Does low end like a guessed verb form (-ing, -ed), long enough or not (Running: not a name)?
  bool VerbEnding(const std::string& low, bool longEnough) const {
    for (const GuessRule& g : guesses) {
      bool verb = IsIn("ING", g.forms) || IsIn("PAST", g.forms);
      if (verb && low.ends_with(g.ending) && (!longEnough || (int)low.size() >= g.min)) { return true; }
    }
    return false;
  }
  std::string SStem(const std::string& w) const { return GuessOf(w, "PRESENT"); }  //data now (guess rules)
  static std::string SStemOld(const std::string& w) {  //the old English rule, before morphology.txt
    int n = w.size();
    if (n < 4 || !w.ends_with("s") || w.ends_with("ss") || w.ends_with("us") || w.ends_with("is")) { return ""; }
    if (w.ends_with("ies") && n > 4) { return w.substr(0, n - 3) + "y"; }
    for (const char* e : {"ches", "shes", "xes", "zes", "sses"}) { if (w.ends_with(e)) { return w.substr(0, n - 2); } }
    return w.substr(0, n - 1);
  }

  //woke, grew: a listed form of a word not known is that word's (wake*, grow*), not a new one; lay is lie's, and lay*'s own
  void GuessIrregular(const std::string& low, std::vector<LexItem>& items) {
    auto it = irregular.find(low);
    if (it == irregular.end()) { return; }
    for (const Analysis& x : it->second) {
      if (Known(x.lemma)) { continue; }
      if (std::ranges::contains(x.tags, syms.Get("PLURAL"))) { AddType(items, "thing", syms.Get(x.lemma + "*"), x, UNKNOWN_W); continue; }
      for (const char* t : {"action.trans", "action.intrans"}) { AddType(items, t, syms.Get(x.lemma + "*"), x, UNKNOWN_W); }
    }
  }
  /* Default rules for words not in the lexicon, from their spelling. A guessed word prints with a * (chuck*): its type
     is a guess, not something the tree knows. Number tokens are read by rule, not guessed, so they get no star */
  void Guess(const std::string& tok, std::vector<LexItem>& items) {
    std::string low = Lower(tok);
    if (Amount a; AmountToken(low, a)) {
      AddType(items, "numeral", syms.Get(low), {low}, 1);  //2 hours => 2(PLURAL(hour)), the 2 dogs, I counted 419
      return;
    }
    GuessIrregular(low, items);
    if (!items.empty() && ownThing && ownThing(low)) { GuessNouns(low, items, "*", 1); }  //a wound, knowing neither it nor to wind
    if (!items.empty()) { return; }
    //if (low.size() > 4 && low.ends_with("ly")) {  //quickly
    for (const GuessRule& g : guesses) {  //a word type guessed whole by its ending (guess adverb 5 ly: quickly)
      if (g.forms.size() != 1 || wtypes.Find(g.forms[0]) < 0 || (int)low.size() < g.min || !low.ends_with(g.ending)) { continue; }
      AddType(items, g.forms[0], syms.Get(low + "*"), {low}, UNKNOWN_W);
      return;
    }
    if (low.size() == 1 && std::isalpha((unsigned char)low[0])) {  //x, y, n: a letter names one thing (a variable), it isn't a kind
      //items.push_back({CAT_NP, MkSym(syms.Get(low + "*")), UNKNOWN_W, "name?"});
      items.push_back({CAT_NP, MkTag(tok + "*"), UNKNOWN_W, "name?"});  //A, B: matrices' letters keep their case
      return;
    }
    //PROBLEM: a capital marks a name, which speech won't have (the user means to add speech: don't lean on spelling cues)
    bool cap = std::isupper((unsigned char)tok[0]);
    //if (cap && !low.ends_with("ing") && !low.ends_with("ed")) {  //a name: John
    if (capitalNames && cap && !VerbEnding(low, false)) {  //a name: John
      //items.push_back({CAT_NP, MkSym(syms.Get(tok + "*")), UNKNOWN_W, "name?"});
      AddType(items, "name", syms.Get(tok + "*"), {tok}, UNKNOWN_W);  //and after a noun phrase: my kitten Jimmy
      if (const std::string one = GuessOf(low, "PLURAL"); !one.empty()) {  //or a sentence's first word: Wugs swim (a verb for many says so)
        AddType(items, "thing", syms.Get(one + (Known(one) ? "**" : "*")), Tagged(one, "PLURAL"), UNKNOWN_W * GUESS_CAPITAL_W);
      }
      return;
    }
    GuessVerbs(low, items, "*", 1);
    GuessNouns(low, items, "*", 1);
    //if (!low.ends_with("ing") && !low.ends_with("ed") && SStem(low).empty()) {
    if (!VerbEnding(low, false) && SStem(low).empty() && GuessOf(low, "PLURAL").empty()) {
      AddType(items, "adjective", syms.Get(low + "*"), {low}, UNKNOWN_W * GUESS_MOD_W);  //our net* profit*: a describing word
    } else if (std::string g = GuessOf(low, "ADJ/p"); !g.empty()) {  //les chiens zorpus: an adjective agreeing (morphology.txt guess ADJ/p)
      AddType(items, "adjective", syms.Get(g + "*"), {g}, UNKNOWN_W * GUESS_MOD_W);
    }
  }

  /* A word as a thing, by its spelling: zorps => PLURAL(zorp*) (or zorps* whole, less likely: news), zorp => zorp*.
     -ing and -ed words are verbs first: as things they're kept whole, less likely. mark: * unknown, ** a known word
     used in a role the tree doesn't give it. w scales the weights.
     A known verb used as a thing names its own act, like sleep (sleeping) does in the tree: I love the runs =>
     PLURAL(run**) with run**'s sense the concept running. Other meanings of the spelling (a run: an enclosure) are
     homographs the tree has to be told about; then context picks between them */
  void GuessNouns(const std::string& low, std::vector<LexItem>& items, const std::string& mark, float w) {
    auto sym = [&](const std::string& x) { return syms.Get(x + (Known(x) ? "**" : mark)); };  //dogged: dog is known => dog**
    //std::string stem = SStem(low);
    std::string stem = GuessOf(low, "PLURAL");  //a language may end a plural as no verb form (French -s)
    if (!stem.empty()) {
      AddType(items, "thing", sym(stem), Tagged(stem, "PLURAL"), UNKNOWN_W * w, ActOf(stem));
      items.push_back({CAT_N, MkSym(sym(low)), UNKNOWN_W * GUESS_WHOLE_W * w, "thing?"});
      return;
    }
    //bool verbish = (low.size() > 5 && low.ends_with("ing")) || (low.size() > 4 && low.ends_with("ed"));
    bool verbish = VerbEnding(low, true);
    const bool past = GuessOf(low, "ING").empty() && (!GuessOf(low, "PAST").empty() || std::ranges::any_of(Unending(low), [&](const auto& u) { return u.second == "PAST" && HasClass(u.first, "action"); }));
    AddType(items, "thing", sym(low), {low}, UNKNOWN_W * (past ? GUESS_PAST_W : verbish ? GUESS_WHOLE_W : 1) * w, ActOf(low));
  }

  //The sense of a verb spelled lemma (run => the run of running), 0 if the tree has no verb by that spelling
  uint32_t ActOf(const std::string& lemma) const {
    for (uint32_t s : tree.WordSenses(lemma, language)) {
      for (auto [ti, w] : tree.senses[s].types) { if (IsVerbClass(wtypes.types[ti].cls)) { return s; } }
    }
    return 0;
  }

  /* A word as a verb, by its spelling: zorping => zorp* -ing, zorped => PAST/PARTICIPLE, zorps => PRESENT (she zorps),
     zorp => bare or PRESENT. A bare word is a thing first (GUESS_VERB_W) */
  void GuessVerbs(const std::string& low, std::vector<LexItem>& items, const std::string& mark, float w) {
    auto sym = [&](const std::string& x) { return syms.Get(x + (Known(x) ? "**" : mark)); };  //dogged: dog is known => dog**
    auto both = [&](const std::string& stem, const char* tag, float wt) {
      AddType(items, "action.trans", sym(stem), Tagged(stem, tag), wt * w);
      AddType(items, "action.intrans", sym(stem), Tagged(stem, tag), wt * w);
      if (!Known(stem) && stem != low) { AddType(items, "action.sent", sym(stem), Tagged(stem, tag), wt * w * GUESS_SENT_W); }  //the girl zorped that a bear was coming; only one with a verb's ending: ira is the future of aller
    };
    if (std::string g = GuessOf(low, "ING"); !g.empty()) {  //zorping => "is zorping", or GERUND(zorp*(_)) by the parser
      both(Stem(low, g), "ING", UNKNOWN_W);
      return;
    }
    if (std::string g = GuessOf(low, "PAST"); !g.empty()) {  //zorped => PAST(zorp*(...)) or "has zorped"
      std::string stem = Stem(low, g);
      both(stem, "PAST", UNKNOWN_W);
      both(stem, "PARTICIPLE", UNKNOWN_W);
      return;
    }
    if (std::string stem = SStem(low); !stem.empty()) {
      both(stem, "PRESENT", UNKNOWN_W * GUESS_VERB_W);
      return;
    }
    both(low, "BARE", UNKNOWN_W * GUESS_VERB_W);  //could a woodchuck chuck* wood
    both(low, "PRESENT", UNKNOWN_W * GUESS_VERB_W);
  }

  //A guessed stem once a suffix is removed, preferring one the tree knows: dogged => dog, loved => love, zorpped => zorp
  std::string Stem(const std::string& low, int suflen) const {
    for (const std::string& st : Stems(low.substr(0, low.size() - suflen))) { if (Known(st)) { return st; } }
    return GuessStem(low, suflen);
  }
  //As Stem, from a guess rule's stem (GuessOf): a known word the endings read back to (loved => love), else the guess with
  //its doubled last letter undone unless the language keeps it (zorpped => zorp, filled => fill)
  std::string Stem(const std::string& low, const std::string& guess) const {
    for (auto& [st, f] : Unending(low)) { if (st.size() >= 2 && Known(st)) { return st; } }
    std::string base = guess;
    int n = base.size();
    if (n > 2 && base[n - 1] == base[n - 2] && keepDouble.find(base[n - 1]) == std::string::npos) { base.pop_back(); }
    else if (!silent.empty() && n > 1 && n + 1 < (int)low.size()) {
      const auto vowel = [&](char c) { return vowels.find(c) != std::string::npos; };
      if (!vowel(base[n - 1]) && vowel(base[n - 2]) && silentKeep.find(base[n - 1]) == std::string::npos && std::none_of(base.begin(), base.end() - 2, vowel)) { base += silent; }
    }
    return base;
  }

  /* A known word used in a role the tree doesn't give it: a verb as a thing (the flies ran => PLURAL(fly**)) or a thing
     as a verb (they dogged me => PAST(dog**(they, me))). Marked ** (a word we know, in a role we don't), and less likely
     than any reading the tree gives (ROLE_W), so the sentence has to need it. Function words never switch */
  void SwitchRoles(const std::string& tok, std::vector<LexItem>& items) {
    bool noun = false, verb = false;
    for (const LexItem& li : items) {
      std::string cls = li.type.substr(0, li.type.find('.'));
      if (cls == "thing" || cls == "name") { noun = true; }
      else if (cls == "action") { verb = true; }
      else if (cls != "adjective" && cls != "adverb") { return; }  //the, of, could, two: closed classes keep their roles
    }
    std::string low = Lower(tok);
    GuessIrregular(low, items);
    if (irregular.count(low) && !Known(low) && !noun && ownThing && ownThing(low)) { GuessNouns(low, items, "*", 1); }  //the nurse cleaned the wound
    if (irregular.count(low) && !Known(low)) { return; }  //ran, geese: an irregular form keeps the role it inflects
    if (!noun) { GuessNouns(low, items, "**", ROLE_W); }
    if (!verb) { GuessVerbs(low, items, "**", ROLE_W); }
  }
};

inline Lexicon lex;
