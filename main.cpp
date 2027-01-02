#include <array>
#include <ctime>
#include <chrono>
#include <filesystem>
#include <functional>
#include <fstream>
#include <iostream>
#include <sstream>
#include "TAI.h"

/* tai                          read sentences from stdin, print functional forms
   tai I love my girlfriend     translate (sentences split at . ! ? share the working context, see Context.h)
   tai -test                    run Data/tests.txt (and mirror.txt, say.txt, world.txt) and the type tree tests
   tai -prove [-tex|-text|-ascii|-words] text    a proof, step by step (told sentences first, the last proved)
   tai -notate [-tex|-text|-ascii|-words] text   math written in a style (f of n plus one => f(n + 1))
   tai -html text               a proof as a web page (TeX, typeset by MathJax)
   tai -code LANG FILE [LANG2]                     a program's meaning, and the program written from it (in LANG2)
   tai -run LANG FILE [-list]                      runs a program, on a machine it can't get out of (-list: its instructions first)
   tai -translate-code LANG FILE LANG2             the program said in another language, tried to print the same (Translate.h)
   tai -language NAME                              a computer language: what it's for and how it's built
   tai -language-for "describing web pages"        the computer languages for a purpose
   tai -simplify [-tex|-text|-ascii|-words] text   the last expression in normal form, told definitions and laws first
                                (Algebra.h): (a_1 ... a_n) + (b_1 ... b_n) = (a_1 + b_1 ... a_n + b_n). (1 2) + (3 4) => (4 6)
   tai -v ...                   also show each word's senses and the result's category, score and term ID
   tai -learn ...               count the words of each full parse as used, and save dict.bin
   tai -talk                    a conversation on stdin: replies, then what it says of its own (when I said ..., I meant ...
                                corrects it). -world, -think, -read, -idle, -pass, -detail and -talk recall what this mind
                                learned (Data/mind: its dictionary and experience) and remember what they learn; -nosave
                                first (tai -nosave -read ...) keeps nothing
   Type tree (Data/dict.bin), changes are saved back to the file:
   tai -number four hundred and nineteenth   read a number phrase: 419th (see Lexicon.h NUMBERS)
   tai -say to whom did you talk   say a sentence the canonical way: Who did you talk to? (Speak.h)
   tai -flavor the dog ran      its meaning and flavor, and what's said back from them (Flavor.h)
   tai -spell 419000            spell a number token out: four hundred and nineteen thousand
   tai -isa run                 show each sense's path up the tree: run (= running) > going > moving > action > concept
   tai -define zorp move action.intrans   learn a concept under a parent (any word for it: feel => feeling)
   tai -synonym large big adjective       learn another word for a concept
   tai -expect eat animal food  what a concept's arguments should be (slot: concept, a|b, or _). No slots: inherit
   tai -relate bat@tool baseball   topics a concept comes up with, for picking senses by context. None: clear
   tai -prop baseball lasts 1h..2.5h..3.5h   set a property (see Tree.h PROPERTIES). -unprop baseball lasts: inherit again
   tai -observe baseball lasts 4h            learn from one sighting: widens the range, moves typical toward it
   tai -canon glad              make a synonym the concept's name
   tai -move zorp say           move a concept (and what's under it) to a new parent
   tai -revoke zorp [-all]      forget a sense (see TypeTree::Revoke). -all forgets the concept and everything under it
   tai -export [file]           write the tree as text (stdout without a file)
   tai -import file             replace the tree with a text one (concept IDs are numbered afresh)
   A homograph is picked as word@parent (bat@animal, like@preposition), a concept as #id (shown by -isa) */

/******************** TESTS ***********************/
struct Tally {
  int pass = 0, fail = 0;
  void Check(bool ok, const std::string& what, const std::string& detail = "") {
    if (ok) { pass++; return; }
    fail++;
    std::cout << "FAIL: " << what << (detail.empty() ? "" : "\n  " + detail) << "\n";
  }
};

/* Tests in parts, run at once (test.sh): ./tai -test SECTION runs one section (parse mirror tree code run into
   explain web api learn say flavor translate stories world), ./tai -test world 2/8 every 8th line of its file from the 2nd: each line starts afresh */
static int shardAt = 0, shards = 1;
bool Mine(int k) { return k % shards == shardAt; }

//Data/tests.txt: "input => expected" per line
void RunParseTests(const std::string& path, bool verbose, Tally& t) {
  std::ifstream in(path);
  if (!in) { t.Check(false, "can't open " + path); return; }
  std::string line;
  while (std::getline(in, line)) {
    size_t arrow = line.find("=>");
    if (line.empty() || line.starts_with("//") || arrow == std::string::npos) { continue; }
    std::string input = line.substr(0, arrow), want = line.substr(arrow + 2);
    while (!input.empty() && input.back() == ' ') { input.pop_back(); }
    while (!want.empty() && std::isspace((unsigned char)want.front())) { want.erase(0, 1); }
    while (!want.empty() && std::isspace((unsigned char)want.back())) { want.pop_back(); }
    context.Clear();  //each test line is its own conversation. Several sentences in one line share a context
    std::string got = Translate(input, verbose);
    for (size_t p = got.find('\n'); p != std::string::npos; p = got.find('\n')) { got.replace(p, 1, " ; "); }  //sentences: a ; b
    t.Check(got == want, input, "want: " + want + "\n  got:  " + got);
  }
}

static std::string Folder(const std::string& file) { const size_t e = file.rfind('/'); return e == std::string::npos ? "." : file.substr(0, e); }
//A test's language, after its mode: run C: ... ("" if it says none)
static std::string TestLang(std::string& mode) { const size_t s = mode.find(' '); if (s == std::string::npos) { return ""; } const std::string l = mode.substr(s + 1); mode.resize(s); return l; }
//The sample programs of a folder: what language each is in goes by its ending; out: what gcc, python3 or node prints of it
struct Sample { std::string name, lang, src, out, from; };
static std::vector<Sample> Samples(const std::string& dir, const std::vector<std::string>& folders) {
  static const std::map<std::string, std::string> langs = {{".c", "C"}, {".mi", "MILang"}, {".py", "Python"}, {".js", "JavaScript"}};
  std::vector<Sample> out;
  auto all = [](const std::filesystem::path& p) { std::ifstream f(p); std::stringstream ss; ss << f.rdbuf(); return ss.str(); };
  for (const std::string& d : folders) {
    for (const auto& f : std::filesystem::directory_iterator(dir + "/" + d)) {
      const auto l = langs.find(f.path().extension().string());
      auto o = f.path();
      if (l != langs.end()) { out.push_back({f.path().string(), l->second, all(f.path()), all(o.replace_extension(".out")), dir + "/" + d}); }
    }
  }
  std::ranges::sort(out, {}, &Sample::name);
  return out;
}
static const std::vector<std::string> SAMPLES = {"c", "py", "js", "same"};
/* Data/code.txt: programs read into their meaning and written back (Code.h), and MILang's own benchmarks */
void RunCodeTests(const std::string& dir, Tai& tai, Tally& t) {
  std::ifstream in(dir + "/code.txt");
  if (!in) { t.Check(false, "can't open " + dir + "/code.txt"); return; }
  auto lines = [](std::string s) { for (size_t p; (p = s.find("¶")) != std::string::npos;) { s.replace(p, 2, "\n"); } return s; };
  auto marked = [](std::string s) { while (s.ends_with("\n")) { s.pop_back(); } for (size_t p; (p = s.find('\n')) != std::string::npos;) { s.replace(p, 1, "¶"); } return s; };
  auto bare = [](std::string s) { std::erase_if(s, [](char c) { return std::isspace((unsigned char)c); }); return s; };  //but for spacing
  auto trim = [](const std::string& s) { return CodeLang::Trim(s); };
  std::string line;
  bool note = false;
  while (std::getline(in, line)) {
    if (note || line.starts_with("/*")) { note = line.find("*/") == std::string::npos || line.find("*/") + 2 < line.size(); continue; }
    const size_t c = line.find(':'), arrow = line.rfind(" => ");
    if (line.empty() || line.starts_with("//") || c == std::string::npos) { continue; }
    std::string mode = line.substr(0, c);
    const std::string want = arrow == std::string::npos ? "" : trim(line.substr(arrow + 4)), in_ = TestLang(mode);
    std::string src = trim(line.substr(c + 1, arrow == std::string::npos ? std::string::npos : arrow - c - 1)), lang = "MILang", to, got;
    TypeTree saved = tree;
    if (mode == "told" || mode == "across") {
      const size_t a = src.find(" | "), b = src.find(" | ", a + 3);
      tai.Forget();
      if (a != std::string::npos && a > 0) { tai.Reply(src.substr(0, a)); }
      lang = src.substr(a + 3, b - a - 3);
      src = src.substr(b + 3);
      if (mode == "across") { const size_t e = src.rfind(" | "); to = src.substr(e + 3); src = src.substr(0, e); }
    }
    src = lines(src);
    if (!in_.empty()) { lang = in_; }
    if (mode == "valid") { got = tai.ValidCode(lang, src); t.Check(got == want, "code: " + line.substr(0, 100), "want: " + want + "\n  got:  " + got); continue; }
    if (mode == "differs") {  //C against C++
      const Tai::Differs d = tai.CodeDiffers("C", "C++", src);
      for (const auto& x : {d.a, d.b}) { got += Sep(got, " | ") + x.lang + (x.why.empty() ? " prints " + marked(x.out) : ": " + x.why); }
      if (d.same) { got = "the same"; }
      t.Check(got == want, "code: " + line.substr(0, 100), "want: " + want + "\n  got:  " + got);
      continue;
    }
    Program p = tai.ReadCode(lang, src);
    if (mode == "error") { got = p.err; }
    else if (!p.term) { got = p.err; }
    else if (mode == "plain") { p.marks.clear(); got = marked(tai.WriteCode(lang, p)); }
    else if (mode == "across") { got = marked(tai.WriteCode(to, p)); if (got.empty()) { got = "! " + tai.err; } }
    else {
      got = TermStr(p.term);
      got = got.substr(14, got.size() - 15);  //inside whole-program( )
      const std::string back = tai.WriteCode(lang, p);
      if (bare(back) != bare(src)) { got += " but written back: " + marked(back) + " " + tai.err; }
      else if (mode == "same") { got = ""; }
    }
    t.Check(got == want, "code: " + line.substr(0, 100), "want: " + want + "\n  got:  " + got);
    if (mode == "told" || mode == "across") { tree = saved; tai.Forget(); }
  }
  for (const auto& f : std::filesystem::directory_iterator("MILang/Bench")) {
    if (f.path().extension() != ".mi") { continue; }
    std::ifstream b(f.path());
    std::stringstream ss;
    ss << b.rdbuf();
    Program p = tai.ReadCode("MILang", ss.str());
    const std::string back = tai.WriteCode("MILang", p);
    p.marks.clear();
    const std::string plain = tai.WriteCode("MILang", p);
    t.Check(p.term && bare(back) == bare(ss.str()) && !plain.empty(), "code: " + f.path().string() + " comes back the same but for spacing", p.err + tai.err + "\n" + back);
  }
  for (const auto& [name, lang, src, out, from] : Samples(dir, SAMPLES)) {
    Program p = tai.ReadCode(lang, src, from);
    const std::string back = tai.WriteCode(lang, p);
    p.marks.clear();
    const std::string plain = tai.WriteCode(lang, p);
    t.Check(p.term && bare(back) == bare(src) && !plain.empty(), "code: " + name + " comes back the same but for spacing", p.err + tai.err + "\n" + back);
  }
  auto nest = [&](const std::string& a, const std::string& m, const std::string& b, int n) { std::string s = m; for (int i = 0; i < n; i++) { s = a + s + b; } return s; };
  const std::clock_t t0 = std::clock();  //its own time: other tests run beside it (up to 2 s with eight at once; what it's to catch, time growing faster than the depth, takes minutes)
  const Program d1 = tai.ReadCode("MILang", "x = " + nest("(", "1", ")", 200) + ";"), d2 = tai.ReadCode("MILang", nest("if (a) { ", "x = 1;", " } else y = 2;", 60)), d3 = tai.ReadCode("MILang", "x = " + nest("(", "1", ")", 100000) + ";"), d4 = tai.ReadCode("MILang", "x = " + nest("", "1", " + 1", 100000) + ";");
  const double secs = double(std::clock() - t0) / CLOCKS_PER_SEC;
  t.Check(d1.term && d2.term && !d3.term && d3.err == "it's nested too deep to read" && !d4.term && secs < 5, "code: deep nesting", d1.err + " | " + d2.err + " | " + d3.err + " | " + std::to_string(secs) + " s");
}

/* Data/into.txt: programs said again in another language (Translate.h), and tried
     Python to C: TEXT => TEXT         what it's said as, or ! why it can't be
     file: same/fizz.py => C Python    which languages a sample is said in; the others each say why not. What each prints is as the sample's .out */
void RunIntoTests(const std::string& dir, Tai& tai, Tally& t) {
  std::ifstream in(dir + "/into.txt");
  if (!in) { t.Check(false, "can't open " + dir + "/into.txt"); return; }
  auto lines = [](std::string s) { for (size_t p; (p = s.find("¶")) != std::string::npos;) { s.replace(p, 2, "\n"); } return s; };
  auto marked = [](std::string s) { while (s.ends_with("\n")) { s.pop_back(); } for (size_t p; (p = s.find('\n')) != std::string::npos;) { s.replace(p, 1, "¶"); } return s; };
  const std::vector<Sample> all = Samples(dir, SAMPLES);
  std::set<std::string> had;
  bool note = false;
  int k = 0;
  for (std::string line; std::getline(in, line);) {
    if (note || line.starts_with("/*")) { note = line.find("*/") == std::string::npos; continue; }
    const size_t c = line.find(':'), arrow = line.substr(0, c).ends_with("to JavaScript") ? line.find(" => ") : line.rfind(" => ");  //(a, b) => a - b
    if (line.empty() || line.starts_with("//") || c == std::string::npos || (arrow == std::string::npos && !line.ends_with(" =>"))) { continue; }
    const std::string mode = line.substr(0, c), src = CodeLang::Trim(line.substr(c + 1, (arrow == std::string::npos ? line.size() - 3 : arrow) - c - 1)), want = arrow == std::string::npos ? "" : CodeLang::Trim(line.substr(arrow + 4));
    if (mode == "file") { had.insert(dir + "/" + src); }
    if (!Mine(k++)) { continue; }
    std::string got;
    if (mode == "file") {
      const auto s = std::ranges::find(all, dir + "/" + src, &Sample::name);
      if (s == all.end()) { t.Check(false, "no sample " + src); continue; }
      const Program p = tai.ReadCode(s->lang, s->src, s->from);
      for (const std::string l : {"C", "C++", "JavaScript", "MILang", "Python"}) {
        if (l == s->lang) { continue; }
        const CodeInAnother o = tai.TranslateCode(p, l);
        if (o.text.empty()) { if (o.why.empty()) { got += " " + l + "?"; } continue; }
        const mach::Ran r = tai.RunCode(tai.ReadCode(l, o.text, s->from));
        got += Sep(got) + l + (r.ok && r.out == s->out ? "" : "(prints something else)");
      }
    }
    else {
      const size_t to = mode.find(" to ");
      const CodeInAnother o = tai.TranslateCode(tai.ReadCode(mode.substr(0, to), lines(src)), mode.substr(to + 4));
      got = o.text.empty() ? "! " + o.why : marked(o.text);
    }
    t.Check(got == want, "into: " + line.substr(0, 100), "want: " + want + "\n  got:  " + got);
  }
  for (const Sample& s : all) { if (!had.contains(s.name)) { t.Check(false, "into.txt says nothing of " + s.name); } }
}

/* Data/run.txt: programs run on the machine (Program.h, Machine.h); MILang's benchmarks, their answers from the original
   compiler; and instructions given to the machine as they are */
//Data/explain.txt: what programs do, in words (Explain.h); every program of run.txt and the benchmarks, said in each language, reads back as itself
/* How words sound (Sound.h; TAI.h HOW WORDS SOUND), Data/sounds.txt:
     ways: WORD => IPA (WHEN), IPA    every way it's said      in: SENTENCE => IPA IPA ...   as its words are said there
     guess: WORD => IPA               one no dictionary has     read: IPA => NAMES            as a source writes it, in this language's sounds */
void RunSoundTests(const std::string& dir, Tai& tai, Tally& t) {
  std::ifstream in(dir + "/sounds.txt");
  if (!in) { t.Check(false, "can't open " + dir + "/sounds.txt"); return; }
  if (!tai.Voiced()) { t.Check(false, "no sounds"); return; }
  bool note = false;
  for (std::string line; std::getline(in, line);) {
    if (note || line.starts_with("/*")) { note = !line.contains("*/"); continue; }
    const size_t c = line.find(": "), arrow = line.rfind(" => ");
    if (line.empty() || line.starts_with("//") || c == std::string::npos || arrow == std::string::npos) { continue; }
    const std::string mode = line.substr(0, c), of = line.substr(c + 2, arrow - c - 2), want = line.substr(arrow + 4);
    std::string got;
    if (mode == "ways") { for (const Said1& s : tai.Sounds(of)) { got += Sep(got, ", ") + voicing.Ipa(s.phones) + (s.when.empty() ? "" : " (" + s.when + ")"); } }
    else if (mode == "in") { got = tai.SayIpa(of); }
    else if (mode == "learned") {
      const bool was[] = {std::exchange(tai.noNetwork, true), std::exchange(tai.curious, true), std::exchange(tai.starter, true)};
      tai.Hear("", of);
      tai.Settle();
      got = tai.SayIpa(of);
      tai.noNetwork = was[0], tai.curious = was[1], tai.starter = was[2];
    }
    else if (mode == "guess") { const std::vector<Said1> s = tai.Sounds(of); got = s.empty() ? "" : (s[0].Guess() ? "" : s[0].from + " ") + voicing.Ipa(s[0].phones); }
    else if (mode == "read") { got = voicing.Names(voicing.Read(of)); }
    t.Check(got == want, "sounds: " + line.substr(0, 100), "want: " + want + "\n  got:  " + got);
  }
}

//Which meaning a word is heard in (TAI.h WHICH IS MEANT, Data/senses.txt): a mind each
//Data/order.txt: TEXT | QUESTION => ANSWER, its answer beginning so, or (~) having it in it (Order.h, World.h ORDER)
inline void RunAnswerTests(const std::string& dir, const std::string& file, Tai& tai, Tally& t) {
  std::ifstream in(dir + "/" + file);
  if (!in) { t.Check(false, "can't open " + dir + "/" + file); return; }
  const TypeTree dict = tree;
  bool note = false;
  int k = 0, yet = 0;
  for (std::string line; std::getline(in, line);) {
    if (note || line.starts_with("/*")) { note = !line.contains("*/"); continue; }
    if (const size_t b = line.find(" | "), a = line.rfind(" => "); b == std::string::npos || a == std::string::npos || line.starts_with("//") || !Mine(k++)) { continue; }
    std::string want = line.substr(line.rfind(" => ") + 4);
    const std::string asked = line;
    const bool miss = want.starts_with("? ");
    if (miss) { want = want.substr(2); }
    tai.Forget();
    if (tai.curious) { tree = dict; }  //what it looked up for the last one
    const Persona self = persona;
    if (line.starts_with("as ")) {  //as humor 0.8 warmth -0.6; born: ...: a mind of that personality
      std::istringstream as(line.substr(3, line.find(';') - 3));
      std::string trait;
      for (double v = 0; as >> trait >> v;) { persona.base[trait] = v; }
      line.erase(0, line.find(';') + 2);
      tai.Forget();
    }
    const size_t bar = line.find(" | "), arrow = line.rfind(" => ");
    const bool raised = line.starts_with("raised: "), born = line.starts_with("born: ");  //a mind Ann talked to first, who trusts Bob, or one no one has talked to (World.h STANDING); asked by Ann
    const bool untaught = line.starts_with("untaught: ");  //without what Data/acts.txt teaches of what people mind (World.h WHAT PEOPLE MIND)
    if (untaught) { for (Node& n : tree.nodes) { for (const char* key : {"minded", "mindedwho", "counts"}) { n.props.erase(key); } } }
    Tai::Raised(raised || born);
    tai.ways.clear();
    tai.warned.clear();
    if (raised) { tai.Meet("Ann"); tai.Meet("Bob"); tai.Vouch("Bob", "Ann", 1); }
    const size_t skip = raised ? 8 : born ? 6 : untaught ? 10 : 0;
    tai.Reply(line.substr(skip, bar - skip));
    if (tai.curious) { tai.Settle(); }
    std::string got;
    for (const std::string& r : tai.Reply(((raised || born) && line[bar + 3] != '[' ? "[Ann] " : "") + line.substr(bar + 3, arrow - bar - 3))) { got += Sep(got) + r; }
    if (tai.curious) { for (const std::string& r : tai.Settle()) { got += Sep(got) + r; } }
    const bool ok = want == "(nothing)" ? got.empty() : want.starts_with("~") ? Lower(got).contains(Lower(want.substr(1))) : got.starts_with(want);
    persona = self;
    if (miss) { yet += !ok; if (ok) { std::cout << file << ": right now, take its ? off: " << line << "\n"; } continue; }
    t.Check(ok, file + ": " + asked, "it says: " + got);
  }
  Tai::Raised(false);
  if (tai.curious) { tree = dict; }
  if (yet) { std::cout << file << ": " << yet << " not right yet\n"; }
}
//Bodies (World.h BODY), as it is in use: words not known looked up, in the starter only
void RunBodyTests(const std::string& dir, Tai& tai, Tally& t, const std::string& file = "body.txt") {
  const bool was[] = {std::exchange(tai.noNetwork, true), std::exchange(tai.curious, true), std::exchange(tai.starter, true)};
  RunAnswerTests(dir, file, tai, t);
  tai.noNetwork = was[0], tai.curious = was[1], tai.starter = was[2];
}
void RunSenseTests(const std::string& dir, Tai& tai, Tally& t) {
  std::ifstream in(dir + "/senses.txt");
  if (!in) { t.Check(false, "can't open " + dir + "/senses.txt"); return; }
  const TypeTree dict = tree;
  const bool was[] = {std::exchange(tai.noNetwork, true), std::exchange(tai.curious, true), std::exchange(tai.starter, true)};
  bool note = false;
  int k = 0, yet = 0;
  for (std::string line; std::getline(in, line);) {
    if (note || line.starts_with("/*")) { note = !line.contains("*/"); continue; }
    const size_t c = line.find(": "), arrow = line.rfind(" => ");
    if (c == std::string::npos || arrow == std::string::npos || line.starts_with("//") || !Mine(k++)) { continue; }
    std::string word = line.substr(0, c), want = line.substr(arrow + 4);
    const std::string said = line.substr(c + 2, arrow - c - 2);
    if (word == "general") {  //general: WORD => WORDS: what one of its origins mostly means has WORDS
      std::string all;
      bool ok = false;
      for (const std::string& l : tai.Related(said)) { all += Sep(all, " | ") + l; ok |= l.contains("* ") && l.contains(want); }
      t.Check(ok, "senses: " + line, all);
      continue;
    }
    const bool open = word.starts_with("open "), miss = want.starts_with("? ");
    if (open) { word = word.substr(5); }
    if (miss) { want = want.substr(2); }
    tai.Forget();
    tree = dict;
    tai.Reply(said);
    tai.Settle();
    const auto meant = [&](const std::string& ws) {
      std::set<std::string> is;
      std::string x;
      for (char ch : tai.HeardAs(word) + " ") { if (std::isalpha((unsigned char)ch)) { x += std::tolower((unsigned char)ch); } else if (!x.empty()) { is.insert(x); x.clear(); } }
      return std::ranges::any_of(SplitTrim(ws, ','), [&](const std::string& w) { return is.contains(w); });
    };
    if (open) {  //asked which, then told: ANSWER = WORDS
      const size_t eq = want.find(" = ");
      const std::vector<std::string> doubts = tai.InDoubt();
      t.Check(std::ranges::any_of(doubts, [&](const std::string& d) { return d.starts_with(word + ": "); }), "senses: " + line, "it isn't in doubt");
      const size_t had = tai.Said().size();
      tai.Run(1);
      const std::string asks = tai.Said().size() > had ? tai.Said().back() : "";
      t.Check(asks.starts_with("By " + word + ", do you mean "), "senses: " + line, "it says: " + asks);
      tai.Reply(want.substr(0, eq));
      tai.Settle();
      t.Check(meant(want.substr(eq + 3)) && tai.InDoubt().empty(), "senses: " + line, "told, it's: " + tai.HeardAs(word));
      continue;
    }
    const bool ok = meant(want);
    if (miss) { yet += !ok; if (ok) { std::cout << "senses: right now, take its ? off: " << line << "\n"; } continue; }
    t.Check(ok, "senses: " + line, "it's: " + tai.HeardAs(word));
  }
  if (yet) { std::cout << "senses: " << yet << " not right yet\n"; }
  tai.noNetwork = was[0], tai.curious = was[1], tai.starter = was[2];
}

void RunExplainTests(const std::string& dir, Tai& tai, Tally& t) {
  auto lines = [](std::string s) { for (size_t p; (p = s.find("¶")) != std::string::npos;) { s.replace(p, 2, "\n"); } return s; };
  auto marked = [](std::string s) { while (s.ends_with("\n")) { s.pop_back(); } for (size_t p; (p = s.find('\n')) != std::string::npos;) { s.replace(p, 1, "¶"); } return s; };
  std::ifstream in(dir + "/explain.txt");
  if (!in) { t.Check(false, "can't open " + dir + "/explain.txt"); return; }
  bool note = false;
  for (std::string line; std::getline(in, line);) {
    if (note || line.starts_with("/*")) { note = line.find("*/") == std::string::npos; continue; }
    const size_t c = line.find(':'), arrow = line.rfind(" => ");
    if (line.empty() || line.starts_with("//") || c == std::string::npos || arrow == std::string::npos) { continue; }
    std::string mode = line.substr(0, c), got;
    const std::string src = lines(CodeLang::Trim(line.substr(c + 1, arrow - c - 1))), want = CodeLang::Trim(line.substr(arrow + 4));
    const bool fr = mode.ends_with(" fr");
    if (fr) { mode.resize(mode.size() - 3); tai.Language("fr"); }
    const std::string in_ = TestLang(mode), lang = in_.empty() ? "MILang" : in_;
    if (mode == "from") { const Program p = tai.ReadSteps(src); got = p.term ? tai.WriteCode(lang, p) : "! " + p.err; if (got.empty()) { got = "! " + tai.err; } }
    else {
      const Tai::Explained x = tai.ExplainCode(tai.ReadCode(lang, src));
      got = x.steps;
      if (mode == "comes") { got = ""; for (const std::string& s : x.comes) { got += s + "\n"; } }
      if (!x.err.empty()) { got = "! " + x.err; }
    }
    if (fr) { tai.Language("en"); }
    t.Check(marked(got) == want, "explain: " + line.substr(0, 100), "want: " + want + "\n  got:  " + marked(got));
  }
  std::vector<std::string> all;
  std::ifstream runs(dir + "/run.txt");
  for (std::string line; std::getline(runs, line);) {
    const size_t arrow = line.rfind(" => ");
    if (!(line.starts_with("run:") || line.starts_with("stops:")) || arrow == std::string::npos) { continue; }
    std::string s = CodeLang::Trim(line.substr(line.find(':') + 1, arrow - line.find(':')));
    if (s.starts_with("[")) { s = s.substr(s.find(']') + 1); }
    all.push_back(lines(s));
  }
  for (const char* b : {"collatz", "fib", "loop", "particles", "sieve", "sort"}) { std::ifstream f("MILang/Bench/" + std::string(b) + ".mi"); std::stringstream ss; ss << f.rdbuf(); all.push_back(ss.str()); }
  for (const char* l : {"en", "fr"}) {
    tai.Language(l);
    for (const std::string& s : all) {
      const Program p = tai.ReadCode("MILang", s);
      std::string err;
      const std::string said = tai.SayCode(p, err), back = tai.WriteCode("MILang", tai.ReadSteps(said));
      t.Check(p.term && err.empty() && (p.term == tai.ReadCode("MILang", back).term), "explain: back from " + std::string(l) + ": " + marked(s).substr(0, 80), err + marked(said) + "\n  as: " + marked(back));
    }
  }
  for (const char* l : {"en", "fr"}) {
    tai.Language(l);
    for (const auto& [name, lang, src, out, from] : Samples(dir, SAMPLES)) {
      const Program p = tai.ReadCode(lang, src, from);
      std::string err;
      Program q = tai.ReadSteps(tai.SayCode(p, err));
      q.from = from;
      const std::string back = tai.WriteCode(lang, q);
      t.Check(p.term && err.empty() && p.term == tai.ReadCode(lang, back, from).term, "explain: back from " + std::string(l) + ": " + name, err + tai.err + "\n" + back);
    }
  }
  tai.Language("en");
}
/* Data/web.txt: web pages and style sheets (Page.h) */
void RunWebTests(const std::string& dir, Tai& tai, Tally& t) {
  std::ifstream in(dir + "/web.txt");
  if (!in) { t.Check(false, "can't open " + dir + "/web.txt"); return; }
  auto lines = [](std::string s) { for (size_t p; (p = s.find("¶")) != std::string::npos;) { s.replace(p, 2, "\n"); } return s; };
  auto marked = [](std::string s) { while (s.ends_with("\n")) { s.pop_back(); } for (size_t p; (p = s.find('\n')) != std::string::npos;) { s.replace(p, 1, "¶"); } return s; };
  bool note = false;
  for (std::string line; std::getline(in, line);) {
    if (note || line.starts_with("/*")) { note = line.find("*/") == std::string::npos; continue; }
    const size_t c = line.find(':'), arrow = line.rfind(" => ");
    if (line.empty() || line.starts_with("//") || c == std::string::npos || arrow == std::string::npos) { continue; }
    const std::string mode = line.substr(0, c), want = CodeLang::Trim(line.substr(arrow + 4));
    std::string src = arrow > c + 2 ? line.substr(c + 2, arrow - c - 2) : "", got, lang = mode == "look" ? "CSS" : "HTML";
    TypeTree saved = tree;
    if (mode == "told") {
      const size_t a = src.find(" | "), b = src.find(" | ", a + 3);
      tai.Forget();
      tai.Reply(src.substr(0, a));
      lang = src.substr(a + 3, b - a - 3);
      src = src.substr(b + 3);
    }
    src = lines(src);
    if (mode == "tree" || mode == "look" || mode == "told") {
      const Program p = tai.ReadCode(lang, src);
      got = p.term ? marked(TermStr(p.term)) : "! " + p.err;
      const std::string back = tai.WriteCode(lang, p);
      if (p.term && tai.ReadCode(lang, back).term != p.term) { got += " but written back: " + marked(back) + " " + tai.err; }
    } else if (mode == "page") {
      const PageLang::Page p = tai.ReadPage(src, "http://a.org/b/c.html");
      got = p.title;
      for (const auto& h : p.headings) { got += " " + std::string(h.level, '#') + " " + h.text; }
      got += " | " + marked(p.text);
      for (const auto& l : p.links) { got += " [" + l.text + " -> " + l.url + "]"; }
      got = CodeLang::Trim(got + p.err);
    } else if (mode == "join") {
      const size_t a = src.find(" | ");
      got = Address::Join(src.substr(0, a), src.substr(a + 3));
    } else if (mode == "needs") {
      tai.Forget();
      for (const std::string& r : tai.Reply(src)) { got += Sep(got) + r; }
    } else { got = "! no such test"; }
    t.Check(got == want, "web: " + line.substr(0, 100), "want: " + want + "\n  got:  " + got);
    if (mode == "told" || mode == "needs") { tree = saved; tai.Forget(); }
  }
  //The sample: what it gives with the style sheet beside it, and what it says in both languages read back to it
  auto all = [](const std::string& f) { std::ifstream i(f); std::stringstream ss; ss << i.rdbuf(); return ss.str(); };
  const std::string web = dir + "/web", src = all(web + "/garden.html");
  const PageLang::Page p = tai.ReadPage(src, "http://garden.example/club/", web), q = tai.ReadPage(src);
  t.Check(p.title == "The Garden Club" && p.headings.size() == 3 && p.links.size() == 4 && p.links[2].url == "http://garden.example/about#us" && p.links[3].text == "A bed of tulips" && p.unread.empty() &&
          p.text.find("Sign up") == std::string::npos && p.text.find("Tulip\tOctober") != std::string::npos, "web: garden.html: its title, headings, links and text", p.text);
  t.Check(q.unread.size() == 1 && q.text.find("Sign up now!") != std::string::npos, "web: garden.html without its style sheet: that's told, and what it'd hide is given", q.text);
  for (const char* l : {"en", "fr"}) {
    tai.Language(l);
    for (const std::string f : {"garden.html", "garden.css"}) {
      const std::string lang = f.ends_with(".css") ? "CSS" : "HTML";
      const Program had = tai.ReadCode(lang, all(web + "/" + f));
      const Tai::Explained x = tai.ExplainCode(had);
      t.Check(had.term && x.err.empty() && tai.ReadSteps(x.steps).term == had.term, "web: " + f + " said in " + l + " and read back", x.err + x.steps);
    }
  }
  tai.Language("en");
  //Pages with no end to them: read, and soon
  for (const auto& [what, one] : std::vector<std::pair<std::string, std::string>>{{"deep", "<div>"}, {"bold in bold", "<b>"}, {"links and tables", "<a href=x><table>"}, {"half a mark", "<"}, {"names", "&am"}, {"comments", "<!--"}, {"forms", "<p><b><i>"}}) {
    std::string s;
    for (int i = 0; i < 20000; i++) { s += one; }
    t.Check(tai.ReadPage(s + "x").err.empty(), "web: " + what + ", 20000 times", tai.err);
  }
  t.Check(!tai.RunCode(tai.ReadCode("HTML", src)).ok && tai.ValidCode("CSS", all(web + "/garden.css")).empty() && !tai.CodeDiffers("HTML", "CSS", src).same, "web: nothing in a page to run", tai.err);
}
void RunRunTests(const std::string& dir, Tai& tai, Tally& t) {
  std::ifstream in(dir + "/run.txt");
  if (!in) { t.Check(false, "can't open " + dir + "/run.txt"); return; }
  auto lines = [](std::string s) { for (size_t p; (p = s.find("¶")) != std::string::npos;) { s.replace(p, 2, "\n"); } return s; };
  auto marked = [](std::string s) { while (s.ends_with("\n")) { s.pop_back(); } for (size_t p; (p = s.find('\n')) != std::string::npos;) { s.replace(p, 1, "¶"); } for (size_t p; (p = s.find('\xC8')) != std::string::npos;) { s.replace(p, 1, "È"); } return s; };
  bool note = false;
  for (std::string line; std::getline(in, line);) {
    if (note || line.starts_with("/*")) { note = line.find("*/") == std::string::npos; continue; }
    const size_t c = line.find(':'), arrow = line.rfind(" => ");
    if (line.empty() || line.starts_with("//") || c == std::string::npos || arrow == std::string::npos) { continue; }
    std::string mode = line.substr(0, c);
    const std::string want = CodeLang::Trim(line.substr(arrow + 4)), in_ = TestLang(mode);
    std::string src = arrow > c + 1 ? CodeLang::Trim(line.substr(c + 1, arrow - c - 1)) : "", lang = "MILang";
    mach::Limits lim;
    if (src.starts_with("[")) { lim.steps = std::stoull(src.substr(1)); src = CodeLang::Trim(src.substr(src.find(']') + 1)); }
    TypeTree saved = tree;
    if (mode == "told") {
      const size_t a = src.find(" | "), b = src.find(" | ", a + 3);
      tai.Forget();
      tai.Reply(src.substr(0, a));
      lang = src.substr(a + 3, b - a - 3);
      src = src.substr(b + 3);
    }
    if (!in_.empty()) { lang = in_; }
    const mach::Ran r = tai.RunCode(tai.ReadCode(lang, lines(src)), lim);
    const std::string got = r.ok ? marked(r.out) : (mode == "stops") == (r.steps > 0) ? r.err : (r.steps ? "stopped: " : "not run: ") + r.err;
    t.Check(got == want && (mode == "told" || r.ok == (mode == "run")), "run: " + line.substr(0, 100), "want: " + want + "\n  got:  " + got);
    if (mode == "told") { tree = saved; tai.Forget(); }
  }
  const std::map<std::string, std::string> answers = {{"collatz", "230631\n442\n"}, {"fib", "2178309\n"}, {"loop", "5490\n"}, {"particles", "9010928\n"}, {"sieve", "6057\n"}, {"sort", "16\n50150\n99992\n"}};
  for (const auto& [name, want] : answers) {
    std::ifstream b("MILang/Bench/" + name + ".mi");
    std::stringstream ss;
    ss << b.rdbuf();
    const mach::Ran r = tai.RunCode(tai.ReadCode("MILang", ss.str()));
    t.Check(r.ok && r.out == want, "run: MILang/Bench/" + name + ".mi", r.err + r.out);
  }
  for (const auto& [name, lang, src, out, from] : Samples(dir, SAMPLES)) {
    const mach::Ran r = tai.RunCode(tai.ReadCode(lang, src, from));
    t.Check(r.ok && r.out == out, "run: " + name + " prints what it does by gcc, python3 or node", r.err + r.out);
  }
  using namespace mach;
  auto dec = [](double d) { Word w[2]; std::memcpy(w, &d, 8); return std::pair(w[0], w[1]); };
  auto given = [&](const std::string& what, std::vector<Word> w, const std::string& want) {
    mach::Code c;
    c.funcs = {{.name = "f", .params = 1, .gives = true, .code = {RET}}, {.name = "start", .objs = {{.name = "x"}}, .code = std::move(w)}};
    const Ran r = mach::Run(c);
    t.Check((r.ok ? r.out : r.err) == want, "run: instructions: " + what, r.out + r.err);
  };
  const auto [a, b] = dec(1.5);
  const auto [c, d] = dec(1e300);
  const std::string bad = "its instructions aren't sound: start, word ";
  given("decimals", {PUSHL, a, b, PUSH, 2, TOF, FMUL, DUP, OUTF, TOI, OUTV, QUIT}, "3\n3\n");
  given("a decimal too big", {PUSHL, c, d, TOI, OUTV, QUIT}, "a decimal is too big to be a whole number");
  given("a call", {PUSH, 7, CALL, 0, OUTV, QUIT}, "7\n");
  given("an empty stack", {ADD, QUIT}, bad + "0: ADD takes more than there is");
  given("no end", {PUSH, 1}, bad + "2: it goes on past its end");
  given("into an instruction", {JMP, 3, PUSH, 5, QUIT}, bad + "3: a jump into the middle of an instruction");
  given("two stacks", {PUSH, 1, JT, 6, PUSH, 1, QUIT, JMP, 6}, bad + "6: reached with different stacks");
  given("a stack that grows", {PUSH, 1, JMP, 0}, bad + "0: reached with different stacks");
  given("no such variable", {LOADL, 1, OUTV, QUIT}, bad + "0: an operand LOADL can't have");
  given("no such instruction", {9999}, bad + "0: no such instruction");
  given("a missing operand", {PUSH}, bad + "0: its operands are missing");
  given("a call with nothing", {CALL, 0, OUTV, QUIT}, bad + "0: CALL takes more than there is");
}

/* Data/mirror.txt: sentence => meaning, read as said, then said back to front with every order in grammar.txt
   reversed (Tai::Mirror): the same meaning both ways, or a rule goes by left and right instead of the order tables */
void RunMirrorTests(const std::string& dir, Tai& tai, Tally& t) {
  std::ifstream in(dir + "/mirror.txt");
  if (!in) { t.Check(false, "can't open " + dir + "/mirror.txt"); return; }
  std::vector<std::pair<std::string, std::string>> lines;
  std::string line;
  while (std::getline(in, line)) {
    size_t arrow = line.find("=>");
    if (line.empty() || line.starts_with("//") || arrow == std::string::npos) { continue; }
    std::string input = line.substr(0, arrow), want = line.substr(arrow + 2);
    while (!input.empty() && input.back() == ' ') { input.pop_back(); }
    while (!want.empty() && std::isspace((unsigned char)want.front())) { want.erase(0, 1); }
    lines.push_back({input, want});
  }
  for (auto& [input, want] : lines) {
    context.Clear();
    std::string got = Translate(input);
    for (size_t p = got.find('\n'); p != std::string::npos; p = got.find('\n')) { got.replace(p, 1, " ; "); }
    t.Check(got == want, input, "want: " + want + "\n  got:  " + got);
  }
  bool ok = tai.Mirror();
  t.Check(ok, "the grammar mirrored");
  if (!ok) { return; }
  for (auto& [input, want] : lines) {
    std::vector<std::string> ws;
    std::stringstream ss(input);
    for (std::string w; ss >> w;) { ws.push_back(w); }
    std::ranges::reverse(ws);
    std::string back;
    for (const std::string& w : ws) { back += Sep(back) + w; }
    context.Clear();
    std::string got = Translate(back);
    for (size_t p = got.find('\n'); p != std::string::npos; p = got.find('\n')) { got.replace(p, 1, " ; "); }  //sentences: a ; b
    t.Check(got == want, "mirrored: " + back, "want: " + want + "\n  got:  " + got);
  }
  tai.Mirror();
}

//Canonical text (Data/say.txt): input => what the system says for its meaning, and that it reads back
void RunSayTests(const std::string& dir, Tai& tai, Tally& t) {
  std::ifstream in(dir + "/say.txt");
  if (!in) { t.Check(false, "can't open " + dir + "/say.txt"); return; }
  std::string line;
  int k = 0;
  while (std::getline(in, line)) {
    size_t arrow = line.find("=>");
    if (line.empty() || line.starts_with("//") || arrow == std::string::npos || !Mine(k++)) { continue; }
    std::string input = line.substr(0, arrow), want = line.substr(arrow + 2);
    while (!input.empty() && input.back() == ' ') { input.pop_back(); }
    while (!want.empty() && std::isspace((unsigned char)want.front())) { want.erase(0, 1); }
    context.Clear();
    bool exact;
    std::string got = tai.Paraphrase(input, &exact);
    t.Check(got == want && exact, "say: " + input, "want: " + want + "\n  got:  " + got + (exact ? "" : " (doesn't read back)"));
  }
  //A sentence that only parses in fragments is said on one line, marked, with the reason in err
  context.Clear();
  bool fx;
  std::string frag = tai.Paraphrase("I ate it the", &fx);
  t.Check(!fx && frag.starts_with("?? ") && frag.find(" | ") != std::string::npos && tai.err.starts_with("not a full parse"),
          "fragments are said piece by piece on one line, with the reason", frag + " / " + tai.err);
  //Every single sentence in tests.txt is said in a way that reads back to its meaning
  std::ifstream tin(dir + "/tests.txt");
  std::string bad;
  int n = 0;
  //KNOWN: with a bat I hit the ball (hit: present or past, and no wording here fixes the present)
  while (std::getline(tin, line)) {
    size_t arrow = line.find("=>");
    if (line.empty() || line.starts_with("//") || arrow == std::string::npos || line.find(';') != std::string::npos || !Mine(k++)) { continue; }
    std::string input = line.substr(0, arrow);
    if (input.starts_with("with a bat I hit")) { continue; }
    context.Clear();
    bool exact;
    std::string got = tai.Paraphrase(input, &exact);
    n++;
    if (!exact) { bad += "\n  " + input + " => " + got; }
  }
  t.Check(bad.empty(), "every sentence in tests.txt (" + std::to_string(n) + ") is said so it reads back", bad);
}

/* Data/flavor.txt: a sentence => its meaning and flavor (Flavor.h: PAST(run(the(dog))) {}), and that it's said back
   word for word from them. Then how many of say.txt's inputs are said back word for word (reported, not checked:
   what FLAVOR's phases bring up to all of them) */
/* Translating (TAI.h TRANSLATING, Data/translate.txt): from: text => to: text, read in the first language and said in
   the second; the context cleared before each */
/* Stories read whole, then asked about (Data/stories): ? QUESTION => what a reader would answer, = ANSWER the answer it
   gives, required (a ? with no = is one it doesn't get yet: not required, counted). One share a story */
/* mind: another mind's folder, to ask the sources of every word the stories lack and keep it there: each is read till nothing more is wanted,
   and again with it all there */
void RunStoryTests(const std::string& dir, Tally& t, const std::string& mind = "", bool online = true) {
  std::set<std::string> files;
  std::error_code ec;
  for (const auto& f : std::filesystem::directory_iterator(dir + "/stories", ec)) { if (f.is_regular_file()) { files.insert(f.path().string()); } }
  t.Check(!files.empty(), "Data/stories has stories");
  int k = 0;
  for (const std::string& f : files) {
    if (!Mine(k++)) { continue; }
    std::string name = std::filesystem::path(f).stem().string(), all, l;
    std::vector<std::pair<std::string, std::string>> qs;  //question, the answer required ("" none)
    std::ifstream in(f);
    while (std::getline(in, l)) {
      if (l.empty() || l.starts_with("//")) { continue; }
      if (l.starts_with("? ")) { qs.push_back({l.substr(2, l.find(" => ") - 2), ""}); }
      else if (l.starts_with("= ") && !qs.empty()) { qs.back().second = l.substr(2); }
      else { all += Sep(all) + l; }
    }
    TypeTree dict = tree;
    Tai tai;
    if (!tai.Load(dir)) { t.Check(false, "can't load"); return; }
    tai.curious = true;  //as a reader looks words up
    if (!mind.empty()) {
      tai.mindAt = mind;
      tai.online = online;  //-offline -stories: only what's kept
      const auto irregular = lex.irregular;
      for (size_t had = 1; had;) {
        const size_t before = tai.sent.size();
        tai.Reply(all);
        for (auto& [q, want] : qs) { tai.Reply(q); }
        tai.Settle(120);
        had = tai.sent.size() - before;
        tai.SaveLooked();
        std::cerr << name << ": " << had << " requests" << (tai.wanted.empty() ? "" : ", still wanted: "); for (const std::string& w : tai.wanted) { std::cerr << " " << w; }
        std::cerr << (tai.netErr.empty() ? "" : "; " + tai.netErr) << "\n";
        tai.Forget();
        tree = dict;
        lex.irregular = irregular;
      }
      tai.disk.Finish();
      tai.online = false;
    }
    std::string said;
    for (const std::string& r : tai.Reply(all)) { said += Sep(said) + r; }
    t.Check(said.empty(), "story " + name + ": read with nothing to say", said);
    int right = 0;
    for (auto& [q, want] : qs) {
      std::string got;
      for (const std::string& r : tai.Reply(q)) { got += Sep(got) + r; }
      if (want.empty()) { continue; }
      right += got == want;
      t.Check(got == want, "story " + name + ": " + q, "want: " + want + "\n  got:  " + got);
    }
    for (uint32_t n = 1; !mind.empty() && n < tree.nodes.size(); n++) {  //where the sources' words went
      if (!tree.nodes[n].live || !tree.nodes[n].props.contains("from")) { continue; }
      std::cerr << "  " << tree.Name(n);
      for (uint32_t p = tree.nodes[n].parent, k = 0; p && k < 3; p = tree.nodes[p].parent, k++) { std::cerr << " > " << tree.Name(p); }
      std::cerr << "\n";
    }
    std::cout << "story " << name << ": " << right << " of " << qs.size() << " questions answered as a reader would\n";
    tai.Forget();
    tree = dict;
  }
}
std::vector<std::string> EntryLines(const Entry& e) {
  std::vector<std::string> out = {e.word + ", from " + e.source + " (" + e.address + ")"};
  for (const Sounded& s : e.sounds) { std::string l = s.lang + (s.origin ? " " + std::to_string(s.origin) : "") + " " + s.ipa; for (const std::string& w : s.who) { l += ", " + w; } out.push_back(l); }
  for (const Meant& m : e.means) {
    std::string l = m.lang + (m.origin ? " " + std::to_string(m.origin) : "") + " " + m.part;
    for (const std::string& x : m.labels) { l += " (" + x + ")"; }
    if (!m.of.empty()) { l += m.forms.empty() ? " the same as" : ""; for (const std::string& f : m.forms) { l += " " + f; } l += " " + m.of; }
    if (!m.gender.empty() || !m.plural.empty()) { l += " [" + m.gender + (m.plural.empty() ? "" : (m.gender.empty() ? "" : ", ") + m.plural) + "]"; }
    if (!m.text.empty()) { l += ": " + m.text; }
    for (const std::string& x : m.sized) { l += " [" + x + "]"; }  //how big it says
    out.push_back(l + (m.whole ? "" : " (not all of it was understood)"));
  }
  for (const Rendered& r : e.renders) { out.push_back("in " + r.lang + " " + r.part + " " + r.word + (r.gender.empty() ? "" : " [" + r.gender + "]") + ": " + r.sense); }
  return out;
}
/* The network (Crypt.h, Cert.h, Net.h) without one: the standards' own examples, certificates made to be good or bad, and one
   connection to a server of ours as it was heard, whole and damaged. Then looking things up, Data/net.txt */
constexpr int64_t NOON = 1800014400;  //2027-01-15, when the tests' certificates are good
//Work left part way (Interrupt.h): as if never begun, wherever it's left, and had again as if never left; then for real, from another thread
void RunInterruptTests(Tai& m, Tally& t) {
  const TypeTree dict = tree;
  const std::vector<std::string> told = {
      "John is hungry. The wolf came to the first house. The first pig was afraid. The wolf blew the house down because he was hungry.",
      "why did the wolf come to the house?", "", "Mary thinks that birds fly. Tweety is a penguin.", "does Mary think that Tweety flies?", "",
      "if the wolf was not hungry, would the house be down?", "John said that Mary ran. I meant Anne.", "what will happen?", "", "let x be a number.",
      "prove that 2^n >= n + 1.", "thank you.", "are you old?", "", "a zorp is a dog that barks.", "does a zorp bark?", "", "great. that is just great.", ""};
  const auto state = [&]() {
    std::string s = m.LifeStr();
    s = std::regex_replace(s, std::regex("\\b1[78][0-9]{8}\\b"), "T");  //the wall clock
    s += tree.Text(); for (const std::string& h : m.thoughts) { s += h + "\n"; } return s + std::to_string(m.journal.size()) + " " + std::to_string(m.Noted() > 0);
  };
  const auto run = [&](const std::string& s) { std::string out; if (s.empty()) { return m.Step(); } for (const std::string& r : m.Reply(s)) { out += r + " "; } return out; };
  std::vector<std::string> plain, left;
  for (const std::string& s : told) { plain.push_back(run(s)); }
  const std::string end = state();
  m.Forget();
  tree = dict;
  int tried = 0, kept = 0;
  std::string where;
  for (const std::string& s : told) {
    const std::string before = state();
    std::string out;
    long at = 1, step = 1;
    for (int n = 0; n < 40; n++, at += step, step += step / 2 + 1) {  //left at its 1st look up, 2nd, 4th, ...
      attention.Watch([&]() { return attention.polls >= at; });
      if (m.Whole([&]() { out = run(s); })) { break; }
      attention.Watch(nullptr);
      tried++;
      const std::string now = state();
      kept += now != before;
      if (now != before && where.empty()) { size_t k = 0; while (k < now.size() && k < before.size() && now[k] == before[k]) { k++; } where = s + " at " + std::to_string(at) + ": " + before.substr(k > 60 ? k - 60 : 0, 120) + " => " + now.substr(k > 60 ? k - 60 : 0, 120); }
    }
    attention.Watch(nullptr);
    left.push_back(out);
  }
  t.Check(tried > 60 && !kept, "interrupt: left, as if never begun: " + std::to_string(kept) + " of " + std::to_string(tried) + " not; " + where);
  for (int i = 0; i < told.size(); i++) { t.Check(plain[i] == left[i], "interrupt: had again: " + told[i] + ": " + plain[i] + " / " + left[i]); }
  const std::string now = state();
  size_t k = 0;
  while (k < now.size() && k < end.size() && now[k] == end[k]) { k++; }
  t.Check(now == end, "interrupt: the same mind at the end: " + end.substr(k > 80 ? k - 80 : 0, 160) + " => " + now.substr(k > 80 ? k - 80 : 0, 160));
  t.Check(m.Unhear(3) == 3, "interrupt: what it did can still be undone");
  m.Forget();
  tree = dict;
  //A question while it's proving something: answered first, then the proof; what isn't loud waits, what is doesn't
  const int was = m.patience;
  m.patience = 0;
  std::vector<std::string> said;
  const auto live = [&](std::function<void()> meanwhile) {
    said.clear();
    m.ears = Ears(m.bell);
    m.ears.Hear("John ran.");
    m.ears.Hear("prove that 1^3 + ... + n^3 = (1 + ... + n)^2. prove that 1^4 + ... + n^4 = (1 + ... + n)^3. prove that 1 + 3 + ... + (2n - 1) = n^2.");
    std::thread th([&]() { while (m.ears.Lines()) { std::this_thread::sleep_for(std::chrono::milliseconds(1)); } std::this_thread::sleep_for(std::chrono::milliseconds(5)); meanwhile(); m.ears.Over(); });
    m.Live([&](const std::string& s) { said.push_back(s); }, false);
    th.join();
    std::string all;
    for (const std::string& s : said) { all += s + " | "; }
    m.Forget();
    tree = dict;
    return all;
  };
  std::string a = live([&]() { m.ears.Hear("did John run?"); });
  size_t yes = a.find("Yes, John ran"), proof = a.find("induction");
  t.Check(yes != std::string::npos && proof != std::string::npos && yes < proof, "interrupt: a question while it's proving: " + a);
  a = live([&]() { m.ears.Hear("never mind."); });
  t.Check(a.find("induction") == std::string::npos, "interrupt: never mind: " + a);
  a = live([&]() { m.Happens("the door closed.", 0.9); m.ears.Hear("did the door close?"); });
  t.Check(a.find("Yes, the door closed") != std::string::npos && a.find("induction") != std::string::npos, "interrupt: a door slammed: " + a);
  m.patience = was;
  m.ears = Ears(m.bell);
}

void RunNetTests(const std::string& dir, Tai& m, Tally& t) {
  const auto hex = [](std::string_view s) { std::string o; for (unsigned char c : s) { o += "0123456789abcdef"[c >> 4]; o += "0123456789abcdef"[c & 15]; } return o; };
  const auto raw = [](const std::string& s) { return seal::Big::Hex(s).Out(s.size() / 2); };
  const auto all = [](const std::string& f) { std::ifstream in(f, std::ios::binary); std::stringstream ss; ss << in.rdbuf(); return ss.str(); };
  t.Check(hex(seal::Sha256("abc")) == "ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad", "net: SHA-256");
  t.Check(hex(seal::Digest(seal::Hash::S384, "abc")).starts_with("cb00753f45a35e8bb5a03d699ac65007272c32ab0eded163"), "net: SHA-384");
  t.Check(hex(seal::X25519(raw("77076d0a7318a57d3c16c17251b26645df4c2f87ebc0992ab177fba51db92c2a"), raw("de9edb7d7b7dc1b4d35b61c2ece435373f8343c85b78674dadfc7e146f882b4f"))) == "4a5d9d5ba4ce2de1728e3bf480350f25e07e21c947d19e3376f09b3c1e161742", "net: X25519");
  const std::string k = raw("808182838485868788898a8b8c8d8e8f909192939495969798999a9b9c9d9e9f"), n = raw("070000004041424344454647"), a = raw("50515253c0c1c2c3c4c5c6c7");
  const std::string s = seal::Seal(k, n, a, "Ladies and Gentlemen of the class of '99: If I could offer you only one tip for the future, sunscreen would be it.");
  std::string o;
  t.Check(hex(s).starts_with("d31a8d34648e60db7b86afbc53ef7ec2") && hex(s).ends_with("1ae10b594f09e26a7e902ecbd0600691") && seal::Open(k, n, a, s, o) && !seal::Open(k, n, "", s, o), "net: ChaCha20-Poly1305");

  net::Authorities trusted;
  {
    std::stringstream in(all(dir + "/net/certificates.txt"));
    std::string l, pem, name, host, want;
    bool note = false;
    auto done = [&]() {
      if (name == "ROOTS") { trusted.Add(pem); }
      else if (!name.empty()) {
        net::Chain c;
        constexpr std::string_view A = "-----BEGIN CERTIFICATE-----", Z = "-----END CERTIFICATE-----";
        for (size_t i = 0, z; (i = pem.find(A, i)) != std::string::npos && (z = pem.find(Z, i)) != std::string::npos; i = z) { c.Add(net::Authorities::Base64(pem.substr(i + A.size(), z - i - A.size()))); }
        const std::string got = c.Ok(host, trusted, NOON);
        t.Check(got == want, "net: certificate " + name + ": " + got);
      }
      pem.clear();
    };
    int cases = 0;
    while (std::getline(in, l)) {
      if (note || l.starts_with("/*")) { note = l.find("*/") == std::string::npos; continue; }
      if (l == "ROOTS") { name = l; continue; }
      const size_t x = l.find(" | "), y = l.find(" | ", x + 3);
      if (y == std::string::npos) { pem += l + "\n"; continue; }
      done();
      name = l.substr(0, x); host = l.substr(x + 3, y - x - 3); want = l.substr(y + 3);
      cases++;
    }
    done();
    t.Check(cases > 20, "net: certificates to try");
  }
  const std::string heard = all(dir + "/net/heard.bin");
  auto replay = [&](const std::string& b, const std::string& host = "site.test", int64_t now = NOON, int first = 1) {
    size_t at = 0;
    net::Wire w;
    w.send = [](std::string_view) { return true; };
    w.take = [&](char* p, size_t n) { const size_t k = std::min({n, b.size() - at, size_t(100)}); std::memcpy(p, b.data() + at, k); at += k; return long(k); };
    return net::Ask(w, host, "/hello.txt", "test/1", trusted, now, {}, [&](uint8_t* p, size_t n) { for (size_t i = 0; i < n; i++) { p[i] = uint8_t(i * 7 + first); } return true; });
  };
  const net::Answer good = replay(heard);
  t.Check(good.Ok() && good.body == "the wug ran.\n" && good.Head("content-type") == "text/plain", "net: a page heard: " + good.err);
  t.Check(!replay(heard, "other.test").Ok() && !replay(heard, "site.test", NOON + 400 * 86400).Ok() && !replay(heard, "site.test", NOON, 2).Ok(), "net: not for another host, another time or another key");
  int slipped = 0, tried = 0;
  for (size_t i = 0; i < heard.size(); i += 5) {
    std::string b = heard;
    b[i] ^= char(1 << (i % 8));
    slipped += replay(b).Ok() && i < heard.size() - 30;  //its goodbye comes after all's been read
    slipped += replay(heard.substr(0, i)).Ok() && i < heard.size() - 30;
    tried += 2;
  }
  t.Check(tried > 600 && !slipped, "net: damaged or cut off, never taken: " + std::to_string(slipped));

  const TypeTree dict = tree;
  const auto irregular = lex.irregular;
  const std::string answer = all(dir + "/net/entries.json"), articles = all(dir + "/net/articles.json");
  std::string titles;
  const auto wasFetch = m.fetch;
  const auto wasClock = m.clock;
  const bool wasKept = m.kept, wasCurious = m.curious;
  int64_t now = NOON;
  int fails = 0, status = 0;
  std::string as;
  const bool wasNo = Tai::noNetwork;
  Tai::noNetwork = false;  //the fetch below is made up
  m.net.byHand = true;
  m.kept = false;
  m.clock = [&]() { return now; };
  m.fetch = [&](const std::string& to, const std::string& by) {
    as = by;
    if (to.contains("wikipedia")) { titles += Sep(titles) + to.substr(to.rfind('=') + 1); }
    net::Answer x;
    x.status = fails > 0 ? status : 200;
    if (fails > 0 && !status) { x.err = "can't find it"; }
    x.body = fails-- > 0 ? "<html>" : to.contains("wikipedia") ? articles : answer;
    return x;
  };
  std::ifstream in(dir + "/net.txt");
  t.Check(bool(in), "net: Data/net.txt");
  bool note = false;
  for (std::string line; std::getline(in, line);) {
    if (note || line.starts_with("/*")) { note = line.find("*/") == std::string::npos; continue; }
    const size_t arrow = line.rfind(" => ");
    if (line.empty() || line.starts_with("//")) { continue; }
    if (arrow == std::string::npos) { t.Check(false, "net: what's this? " + line); continue; }
    m.Forget();
    m.Language("en");
    tree = dict;
    lex.irregular = irregular;
    lex.told.clear();
    m.curious = true;
    m.online = true;
    m.starter = true;
    m.looked1.clear(); m.pages++; m.unkept.clear(); m.sent.clear(); m.sentKept = 0; m.quiet.clear(); m.wanted.clear(); m.topics.clear(); m.names.clear(); m.articles = 0; m.reading1.reset(); m.unanswered.clear(); m.unwanted.clear(); m.asked.clear(); m.uses.clear(); m.puzzles.clear(); m.toTell.clear(); m.later.clear(); m.netErr.clear(); m.came = m.promised = false; m.refused.clear(); m.last.clear(); m.served.clear(); m.given.clear(); m.needAsked.clear(); m.secret.clear();
    now = NOON;
    fails = 0;
    titles.clear();
    const long again = m.Work().again, windows = m.Work().windows;
    std::string got;
    std::string rest = line.substr(0, arrow);
    for (size_t p = 0, e; p != std::string::npos; p = e == std::string::npos ? e : e + 3) {
      e = rest.find(" | ", p);
      const std::string d = rest.substr(p, e == std::string::npos ? e : e - p), what = d.substr(0, d.find(' ')), with = d.size() > what.size() ? d.substr(what.size() + 1) : "";
      got.clear();
      if (what == "entry") { if (const Entry* x = m.Await(with)) { const std::vector<std::string> ls = EntryLines(*x); for (size_t i = 1; i < ls.size(); i++) { got += (i > 1 ? "¶" : "") + ls[i]; } } else { got = m.err; } }
      else if (what == "sound") { m.Await(with); const std::vector<Sounded> x = m.Pronounced(with); got = x.empty() ? "" : x[0].ipa; }
      else if (what == "say") { for (const std::string& r : m.Reply(with)) { got += Sep(got) + r; } }
      else if (what == "think") { const size_t had = m.Said().size(); m.Run(1); const std::vector<std::string> x = m.Said(); got = x.size() > had ? x.back() : ""; }
      else if (what == "read") {  //read, what it lacks looked up, and read as it is then
        m.Hear("", with);
        m.Settle();
        for (const Reading& r : m.Hear("", with)) { for (uint32_t x : r.terms) { got += Sep(got) + TermStr(x); } }
      }
      else if (what == "hear") { for (const std::string& r : m.Reply(with)) { got += Sep(got) + r; } }
      else if (what == "whymeant") { m.Settle(); for (const std::string& x : m.WhyMeant(with)) { got += Sep(got, "; ") + x; } }
      else if (what == "rethought") { for (const std::string& x : m.Rethought()) { got += Sep(got, "; ") + x; } }
      else if (what == "opposite") { std::stringstream ss(with); std::string a, b; ss >> a >> b; got = m.OneOrOther(a, b) ? "yes, one or the other" : m.Opposite(a, b) ? "yes" : "no"; }
      else if (what == "arrive") { for (const std::string& r : m.Settle()) { got += Sep(got) + r; } }
      else if (what == "isa") { std::string why; const std::vector<uint32_t> ns = m.Senses(with); for (uint32_t x : ns) { got += got.empty() ? "" : "; "; for (uint32_t q = tree.senses[x].node, k = 0; q && k < 3; q = tree.nodes[q].parent, k++) { got += (k ? " > " : "") + tree.Name(q); } } if (got.empty()) { got = "nothing"; } }
      else if (what == "world") { got = m.Recount(); }
      else if (what == "lang") { m.Language(with); }  //FOREIGN WORDS
      else if (what == "to") {  //to fr TEXT: said in it, what it lacks looked up
        const std::string to = with.substr(0, with.find(' ')), text = with.substr(with.find(' ') + 1);
        std::vector<std::string> x = m.TranslateTo(text, to);
        for (int k = 0; k < 8 && m.Pending(); k++) { m.Settle(); m.Forget(); x = m.TranslateTo(text, to); }
        for (const std::string& y : x) { got += Sep(got) + y; }
      }
      else if (what == "without") { std::string e; std::istringstream in(with); std::string k, p; in >> k >> p; tree.RemoveProp(tree.Find(k, e), p, e); }  //without time through: as if it had never been told what goes with a time
      else if (what == "doings") { for (const std::string& b : m.Bases(true)) { if (b.find(with) != std::string::npos) { got += Sep(got) + b; } } }
      else if (what == "bases") { for (const std::string& b : m.Bases()) { got += Sep(got) + b; } }
      else if (what == "literal") { got = m.Literally(with); }
      else if (what == "indirect") { got = m.Indirectly(with); }
      else if (what == "heard") { got = m.HeardWith(with); std::ranges::replace(got, '\n', ' '); }
      else if (what == "alone") { m.starter = false; }  //without the dictionary it started with: what the made-up entries say by themselves
      else if (what == "means") { m.Settle(); for (const std::string& x : m.Meanings(with)) { got += Sep(got, "; ") + x; } }
      else if (what == "back") { std::vector<std::string> notes; got = m.TakeBack(with, &notes) ? "taken back" : m.err; for (const std::string& n : notes) { got += "; " + n; } }
      else if (what == "fail") { status = std::atoi(with.c_str()); fails = std::atoi(with.substr(with.find(' ') + 1).c_str()); }
      else if (what == "later") { now += std::atoll(with.c_str()); }
      else if (what == "again") { got = std::to_string(m.Work().again - again); }
      else if (what == "pass") { m.Pass(std::atoi(with.c_str())); }  //moments go by: what isn't heard fades (FORGETTING A WORD)
      else if (what == "forgotten") { for (const std::string& w : m.WordsForgotten()) { got += Sep(got) + w; } }
      else if (what == "windows") { got = std::to_string(m.Work().windows - windows); }
      else if (what == "sent") { got = std::to_string(m.sent.size()); }
      else if (what == "named") { got = as; }
      //ARTICLES
      else if (what == "about") {
        const Article x = m.ReadAbout(with);
        got = x.lines.empty() ? m.err : std::to_string(x.Taken()) + " of " + std::to_string(x.lines.size()) + ":";
        for (const Article::Line& l : x.lines) { if (l.why.empty()) { got += " " + m.SayTerm(l.term); } }
      }
      else if (what == "left") { for (const Article::Line& l : m.ReadAbout(with).lines) { if (!l.why.empty()) { got += Sep(got, " ") + l.text + " (" + l.why + ")"; } } }
      else if (what == "idle") { for (int k = 0; k < 8; k++) { for (const std::string& x : m.Run(6)) { got += Sep(got) + x; } if (m.net.Busy()) { m.Settle(); } } }
      else if (what == "titles") { got = titles; }
      else if (what == "open") { for (const std::string& x : m.OpenQuestions()) { got += Sep(got) + x; } }  //OPEN QUESTIONS
      else if (what == "known") { got = std::to_string(m.WellKnown(with)); }
      else { got = "what's " + what + "?"; }
    }
    t.Check(got == line.substr(arrow + 4), "net: " + line + "\n  got: " + got);
  }
  m.Settle();  //nothing left on its way: what's next isn't done by hand
  m.starter = true;
  m.Forget();
  m.looked1.clear(); m.pages++; m.unkept.clear(); m.sent.clear(); m.sentKept = 0; m.last.clear(); m.served.clear(); m.given.clear(); m.needAsked.clear(); m.secret.clear();
  m.online = true;
  //Nothing waits: with a source that takes half a second, it goes on answering
  m.net.byHand = false;
  std::atomic<bool> asked = false;
  m.fetch = [&](const std::string&, const std::string&) { asked = true; std::this_thread::sleep_for(std::chrono::milliseconds(500)); net::Answer x; x.status = 200; x.body = answer; return x; };
  m.clock = wasClock;
  const auto began = net::Clock::now();
  m.Reply("the dog saw a drell.");
  std::vector<std::string> r1 = m.Reply("what did the dog see?"), r2 = m.Reply("John hit the ball. did John hit the ball?");
  m.Step();
  const auto took = std::chrono::duration_cast<std::chrono::milliseconds>(net::Clock::now() - began).count();
  t.Check(r2 == std::vector<std::string>{"Yes, John hit the ball."} && took < 400 && m.net.Busy(), "net: it answers while a source is slow: " + std::to_string(took) + " ms");
  m.Settle(10);
  std::string why;
  t.Check(asked && !m.Senses("drell").empty() && !m.net.Busy(), "net: then takes what came");
  m.Forget();
  tree = dict;
  lex.irregular = irregular;
  m.looked1.clear(); m.pages++; m.unkept.clear(); m.sent.clear(); m.last.clear(); m.wanted.clear(); m.unanswered.clear(); m.unwanted.clear(); m.served.clear();
  m.asking.clear();
  //A source that said no is left alone by whoever wakes with this mind next, till it's time
  {
    const std::string at = (std::filesystem::temp_directory_path() / ("tai-quiet-" + std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()))).string();
    int times = 0;
    int64_t when = NOON;
    const auto one = [&](Tai& x) {
      x.dir = m.dir;
      x.mindAt = at;
      x.curious = true;
      x.net.byHand = true;
      x.clock = [&]() { return when; };
      x.fetch = [&](const std::string&, const std::string&) { times++; net::Answer a; a.status = 429; return a; };
      x.Want("drell");
      x.SendOut();
      x.net.Go();
      x.net.Take();
      x.SaveLooked();
      x.disk.Finish();
    };
    { Tai x; one(x); }
    { Tai x; one(x); }
    const int early = times;
    when += 86400;
    { Tai x; one(x); }
    t.Check(early == 1 && times == 2, "net: asked too much is remembered by the next to wake: " + std::to_string(early) + ", " + std::to_string(times));
    std::error_code ec;
    std::filesystem::remove_all(at, ec);
  }
  //A conversation (Live): lines from another thread, answered, and what's looked up said when it comes
  {
    std::stringstream in("the dog saw a drell.\ndid the dog see an animal?\n");
    std::vector<std::string> said;
    m.ears.Listen(in);
    m.Live([&](const std::string& s) { said.push_back(s); }, false);
    std::string all1;
    for (const std::string& s : said) { all1 += Sep(all1, " | ") + s; }
    t.Check(all1.find("I will look it up.") != std::string::npos && all1.find("Yes, the dog saw an animal.") != std::string::npos, "net: a conversation: " + all1);
  }
  {  //a question about a kind: it says it will look, and tells the answer when it has it, though no one says anything more (OPEN QUESTIONS)
    m.Forget();
    tree = dict;
    m.quiet.clear(); m.refused.clear(); m.looked1.clear(); m.pages++; m.unanswered.clear(); m.last.clear();
    for (auto& [n, s] : m.Sources()) { s.apart = 0; }
    m.fetch = [&](const std::string& to, const std::string&) { std::this_thread::sleep_for(std::chrono::milliseconds(50)); net::Answer x; x.status = 200; x.body = to.contains("wikipedia") ? articles : answer; return x; };
    std::stringstream in("a wug is a bird.\nwhat do wugs eat?\nwhat do birds have?\n");
    std::vector<std::string> said;
    m.ears = Ears(m.bell);
    m.ears.Listen(in);
    m.Live([&](const std::string& s) { said.push_back(s); }, false);
    std::string all1;
    for (const std::string& s : said) { all1 += Sep(all1, " | ") + s; }
    t.Check(all1.starts_with("I do not know yet. I will look it up.") && all1.ends_with("A wug eats apples."), "net: a question looked into: " + all1);
    //One it couldn't look up is still open when it wakes again
    m.Forget();
    tree = dict;
    m.looked1.clear(); m.pages++;
    m.online = false;
    m.Reply("a wug is a bird.");
    m.Reply("what do wugs eat?");
    const std::string life = m.LifeStr();
    m.Forget();
    m.LoadLife(life);
    const std::vector<std::string> open = m.OpenQuestions();
    t.Check(open == std::vector<std::string>{"What do wugs eat?"}, "net: an open question is kept: " + (open.empty() ? "" : open[0]));
    m.online = true;
    m.Forget();
    m.sourced = false;
    m.sources.clear();
  }
  Tai::noNetwork = wasNo;
  m.wanted.clear(); m.unanswered.clear(); m.looked1.clear(); m.pages++; m.sent.clear(); m.last.clear(); m.served.clear(); m.unkept.clear();
  m.fetch = wasFetch;
  m.clock = wasClock;
  m.kept = wasKept;
  m.curious = wasCurious;
  tree = dict;
  lex.irregular = irregular;
}

/* Lesson programs (Lesson.h, TAI.h LESSON PROGRAMS), Data/lesson.txt, and languages passed from one mind to another: the one
   taught by program knows just what the one taught by lessons does */
static std::string Joined1(const std::vector<std::string>& ss) { std::string o; for (const std::string& s : ss) { o += Sep(o) + s; } return o; }
std::string MindStr(const Tai& tai) {  //all a mind holds but the time
  std::string l = tai.LifeStr();
  l = l.substr(l.find('\n'));
  for (const auto& [n, k] : tai.learned) { l += "language " + n + "\n"; for (const auto& x : k.lessons) { l += x.form + " = " + x.means + " " + TermStr(x.term) + " " + x.by + "\n"; } for (const std::string& s : k.told) { l += s + "\n"; } for (const auto& [w, ab] : k.toldTwo) { l += w + "=" + ab.first + "+" + ab.second + "\n"; } }
  return l + tree.Text();
}
void RunLessonTests(const std::string& dir, Tai& m, Tally& t) {
  std::ifstream in(dir + "/lesson.txt");
  if (!in) { t.Check(false, "can't open " + dir + "/lesson.txt"); return; }
  World::still = World::Now();  //two minds told the same a second apart are the same
  const TypeTree dict = tree;
  std::map<std::string, std::string> lets;
  m.kept = false;
  auto fresh = [&]() { m.Forget(); m.learned.clear(); tree = dict; };  //one Tai: what's noted belongs to it
  bool note = false;
  for (std::string line; std::getline(in, line);) {
    if (note || line.starts_with("/*")) { note = line.find("*/") == std::string::npos; continue; }
    if (line.empty() || line.starts_with("//")) { continue; }
    if (line.starts_with("let ")) { const size_t e = line.find(" = "); lets[line.substr(4, e - 4)] = line.substr(e + 3); continue; }
    const size_t c = line.find(':'), arrow = line.rfind(" => ");
    if (c == std::string::npos || arrow == std::string::npos) { t.Check(false, "lesson: what's this? " + line); continue; }
    const std::string mode = line.substr(0, c), want = line.substr(arrow + 4);
    std::string src = line.substr(c + 1, arrow - c - 1);
    for (const auto& [k, v] : lets) { for (size_t p; (p = src.find("{" + k + "}")) != std::string::npos;) { src.replace(p, k.size() + 2, v); } }
    for (size_t p; (p = src.find("¶")) != std::string::npos;) { src.replace(p, 2, "\n"); }
    const size_t b1 = src.find('|'), b2 = src.find('|', b1 + 1);
    std::string pre = CodeLang::Trim(src.substr(0, b1)), prog = CodeLang::Trim(src.substr(b1 + 1, b2 == std::string::npos ? b2 : b2 - b1 - 1)), post = b2 == std::string::npos ? "" : CodeLang::Trim(src.substr(b2 + 1)), got;
    auto start = [&]() {
      fresh();
      std::string p = pre;
      if (p.starts_with("trust ")) { const float lo = std::stof(p.substr(6)); m.SetTrust("John", {lo, 0.9f}); p = p.substr(p.find(". ") + 2); }
      if (!p.empty()) { m.Reply(p); }
    };
    start();
    const std::string before = MindStr(m);
    const Tai::Taught r = m.LearnFrom(prog, "John", "test");
    if (mode == "refused") {
      got = r.ok ? "taken" : r.err;
      t.Check(MindStr(m) == before, "lesson: refused, and nothing left of it: " + line);
      t.Check(m.LookOver(prog, "John").ok == r.ok && MindStr(m) == before, "lesson: looked over the same, nothing kept: " + line);
    }
    else if (!r.ok) { got = "refused: " + r.err; }
    else if (mode == "against") { for (const std::string& s : r.against) { got += Sep(got) + s; } }
    else {
      const std::vector<std::string> rs = post.empty() ? std::vector<std::string>() : m.Reply(post);
      if (mode == "later") { Close(); m.journal.clear(); }
      if (mode != "taken") {
        t.Check(m.TakeBack("test") && m.Lessons().empty(), "lesson: taken back: " + line);
        if (mode == "back") {
          const std::string now = MindStr(m);
          start();
          if (!post.empty()) { m.Reply(post); }
          t.Check(MindStr(m) == now, "lesson: as if it had never been: " + line);
        }
        const size_t q = post.rfind(". ");
        const std::vector<std::string> a = m.Reply(post.substr(q == std::string::npos ? 0 : q + 2));
        got = a.empty() ? "" : a.back();
      } else { got = rs.empty() ? "" : rs.back(); }
    }
    t.Check(got == want, "lesson: " + line + "\n  got: " + got);
  }
  //A language from one mind to another
  for (const std::string lang : {"zop", "kital", "regles", "padezhi"}) {
    const std::string f = dir + "/learn/" + lang + ".txt";
    fresh();
    m.ShowLessons(lang, f);
    const std::vector<std::string> knows = m.Learnt(lang);
    const Tai::Score s = m.ScoreLessons(lang, f);
    const std::string prog = m.PackLanguage(lang);
    t.Check(!prog.empty(), "lesson: " + lang + " packed: " + m.err);
    fresh();
    m.Reply("[Mary] a dax is a bird. the cat ran.");
    const std::string before = MindStr(m);
    const Tai::Taught r = m.LearnFrom(prog, "Mary", lang);
    t.Check(r.ok, "lesson: " + lang + " taken: " + r.err);
    t.Check(m.Learnt(lang) == knows, "lesson: " + lang + ": what it worked out is the same");
    const Tai::Score z = m.ScoreLessons(lang, f);
    t.Check(s.of && z.read == s.read && z.said == s.said && z.of == s.of, "lesson: " + lang + " scores the same: " + std::to_string(z.read) + " " + std::to_string(z.said) + " of " + std::to_string(z.of));
    t.Check(!m.LearnFrom(prog, "Mary", lang).ok, "lesson: one of that name already");
    m.Reply("the dog ran.");
    t.Check(m.TakeBack(lang) && !m.learned.contains(lang), "lesson: " + lang + " taken back");
    const std::string now = MindStr(m);
    m.Unhear(1);
    t.Check(MindStr(m) == before, "lesson: " + lang + ": nothing left of it");
    t.Check(now != before, "lesson: " + lang + ": what was heard after it still was");
    m.TakeBack(lang);
  }
  {  //taken back in another session, step by step: the dictionary's as it was
    fresh();
    m.Teach("zop", "kato", "dog");
    m.Teach("zop", "wolfo", "wolf");
    m.Teach("zop", "du", "de + le");
    t.Check(!lex.KnownForm("le"), "lesson: two words in one aren't looked up as English");
    const std::string prog = m.PackLanguage("zop");
    fresh();
    const std::string was = tree.Text();
    t.Check(m.LearnFrom(prog, "Mary", "zop").ok && lex.KnownForm("wolf"), "lesson: wolf brought along: " + m.err);
    Close();
    m.journal.clear();
    m.Reply("the wolf ran.");
    std::vector<std::string> notes;
    t.Check(m.TakeBack("zop", &notes) && lex.KnownForm("wolf") && !notes.empty(), "lesson: wolf stays, being told of since");
    fresh();
    m.LearnFrom(prog, "Mary", "zop");
    Close();
    m.journal.clear();
    t.Check(m.TakeBack("zop") && tree.Text() == was && !m.learned.contains("zop"), "lesson: nothing left of it, step by step");
  }
  {  //beside lessons of its own: those stay when the program goes
    fresh();
    m.ShowLessons("zop", dir + "/learn/zop.txt");
    const std::string prog = m.PackLanguage("zop");
    m.learned.clear();
    m.Teach("zop", "kato", "dog");
    m.Teach("zop", "mimi zork", "the cat zorps");
    const std::string before = MindStr(m);
    const Tai::Taught r = m.LearnFrom(prog, "Mary", "zop");
    t.Check(r.ok && m.learned["zop"].lessons.size() > 10, "lesson: beside its own: " + r.err);
    t.Check(m.TakeBack("zop") && MindStr(m) == before, "lesson: its own lessons stay");
  }
  {  //what's sent of those only this mind knows (TAI.h WHAT'S SENT)
    const auto packed = [&](const std::string& told, const std::string& kind, const std::string& may = "") {
      fresh();
      m.maySend.clear();
      if (!may.empty()) { m.MaySend(may, "John"); }
      m.Reply(told);
      return m.PackAbout(kind, "John");
    };
    const auto heard = [&](const std::string& prog) {
      fresh();
      const Tai::Taught r = m.LearnFrom(prog, "Mary", "sent");
      std::string told = r.err;
      for (const std::string& s : r.told) { told += Sep(told) + s; }
      return told;
    };
    std::string p = packed("wugs are birds. wugs like Mary. Mary has a dog. wugs do not like Tom.", "bird");
    t.Check(!p.contains("Mary") && !p.contains("Tom"), "sent: no one only it knows", p);
    t.Check(m.held.size() == 1 && m.AskToSend(m.held[0], "John") == "May I tell John about Tom? I would say: Wugs do not like Tom.", "sent: asks first", m.held.empty() ? "nothing held" : m.AskToSend(m.held[0], "John"));
    std::string h = heard(p);
    t.Check(h == "Wugs are birds. Wugs like someone.", "sent: someone will do", h);
    //one of whom two things are said is one and the same there, not named
    p = packed("Mary has a dog. wugs are birds. wugs like Mary. dogs help Mary.", "animal");
    t.Check(!p.contains("Mary") && p.contains("one \"someone@1\" under \"person\", \"\", \"\""), "sent: the same someone", p);
    h = heard(p);
    const uint32_t one1 = world.Latest([](const Entity& e) { return e.Kind() == CORE(person) && !e.name && e.id >= FIRST_THING; });
    t.Check(one1 && std::ranges::count_if(world.facts, [&](const Fact& f) { return World::Mentions(f.term, one1); }) == 2, "sent: the same someone there", h + " | " + Joined1(m.Reply("who do wugs like? who do dogs help?")));
    Close();
    m.journal.clear();
    t.Check(m.TakeBack("sent") && world.Latest([](const Entity& e) { return e.Kind() == CORE(person) && !e.name && !e.hidden && e.id >= FIRST_THING; }) == 0, "sent: taken back, someone too");
    //asked and answered in conversation
    const auto talk = [&](const std::vector<std::string>& ls) { fresh(); std::string last; for (const std::string& l : ls) { last = Joined1(m.Reply(l)); } return last; };
    const std::string know = "wugs are birds. Tom has a dog. wugs do not like Tom.", ask = "write a lesson about birds for Anne.";
    h = talk({know, ask});
    t.Check(h == "May I tell Anne about Tom? I would say: Wugs do not like Tom." && m.written.empty(), "sending: asks", h);
    h = talk({know, ask, "yes"});
    t.Check(h == "I wrote it for Anne. It says: Wugs are birds. Wugs do not like Tom." && m.written["bird for Anne"].contains("Tom"), "sending: yes", h);
    h = talk({know, ask, "no"});
    t.Check(h == "I wrote it for Anne. It says: Wugs are birds." && !m.written["bird for Anne"].contains("Tom"), "sending: no", h);
    h = talk({know, ask, "the cat ran.", "yes"});
    t.Check(m.written.empty(), "sending: only a yes to it counts", h);
    h = talk({know, ask, "yes John ran."});
    t.Check(m.written.empty(), "sending: a bare yes", h);
    h = talk({know, "you may tell Anne about Tom.", "tell Anne about birds."});
    t.Check(h == "I wrote it for Anne. It says: Wugs are birds. Wugs do not like Tom.", "sending: allowed before", h);
    h = talk({know, "you may tell anyone about Tom.", "do not tell Anne about Tom.", "send Anne a lesson about birds."});
    t.Check(h == "I wrote it for Anne. It says: Wugs are birds." && !m.written["bird for Anne"].contains("Tom"), "sending: told not to", h);
    h = talk({know, "do not tell anyone about birds.", ask});
    t.Check(h == "I was told not to tell Anne about that.", "sending: not of birds", h);
    h = talk({"wugs are birds. wugs like Mary. Mary has a dog.", "do not tell anyone about Mary.", ask});
    t.Check(h == "I wrote it for Anne. It says: Wugs are birds.", "sending: nor as someone", h);
    h = talk({"wugs are birds.", "write a lesson about birds for ../../x."});
    t.Check(std::ranges::none_of(m.written, [](const auto& x) { return x.first.contains('/') || x.first.contains('.'); }), "sending: no path", h);
    //words of a language only lessons taught
    fresh();
    m.ShowLessons("zop", dir + "/learn/zop.txt");
    for (const auto& [q, a] : std::vector<std::pair<std::string, std::string>>{{"what language is kato in?", "Zop."}, {"is kato a Zop word?", "Yes, “kato” is a Zop word."}, {"is dog a Zop word?", "No, “dog” is not a Zop word."}, {"what is dog in Zop?", "“kato”."}, {"what language is dog in?", "English."}}) {
      const std::string got = Joined1(m.Reply(q));
      t.Check(got == a, "taught words: " + q, got);
    }
    p = packed("wugs are birds. wugs do not like Tom.", "bird", "Tom");
    t.Check(p.contains("Tom") && m.held.empty(), "sent: allowed", p);
    h = heard(p);
    t.Check(h == "Wugs are birds. Wugs do not like Tom.", "sent: Tom goes along", h);
    p = packed("wugs are birds. wugs do not like Tom.", "bird", "");
    t.Check(!p.contains("Tom"), "sent: allowed once isn't for good", p);
    p = packed("Tom is my dog. Tom likes wugs. John ran.", "dog");
    t.Check(p.empty(), "sent: my dog stays", p);
    p = packed("\"dog\" is a short word. \"dog\" has three letters.", "word");
    t.Check(p.contains("know-one") == false && p.contains("one \"dog\" under \"word\""), "sent: a word goes", p);
    h = heard(p);
    t.Check(m.Reply("is dog a short word?") == std::vector<std::string>{"Yes, “dog” is a short word."}, "sent: and it's the word there", h);
    p = packed("x ⊗ y = x + y + 1. x ⊙ y = 2(x ⊗ y).", "⊙");
    t.Check(p.contains("⊗"), "sent: what an equation rests on", p);
    h = heard(p);
    const std::vector<std::string> r = m.Reply("what is 2 ⊙ 3?");
    t.Check(!r.empty() && r[0].starts_with("2 ⊙ 3 = 12"), "sent: an equation is used there", h + (r.empty() ? "" : " | " + r[0]));
    fresh();
    m.Reply("\"hat\" is a good word.");
    std::string w;
    for (const std::string& x : m.AboutWord("hat")) { w += x + "; "; }
    t.Check(w.contains("spelled: H-A-T; ") && w.contains("language: English; ") && w.contains("kind: noun") && w.contains("/hæt/") && w.contains("plural: hats; ") && w.contains("told: “hat” is a good word.; "), "about a word", w);
    p = packed("wugs do not like Tom. wugs are birds.", "bird", "Tom");
    fresh();
    m.LearnFrom(p, "Mary", "sent");
    Close();
    m.journal.clear();
    m.TakeBack("sent");
    t.Check(world.Latest([](const Entity& e) { return World::Name(e.name) == "Tom*"; }) == 0, "sent: taken back, Tom too");
    m.maySend.clear();
  }
  {  //what was told of a kind, passed on
    fresh();
    m.Reply("a wug is a bird. most wugs sing. wugs do not fly. the wug ran. I like wugs.");
    const std::string prog = m.PackAbout("bird");
    fresh();
    const Tai::Taught r = m.LearnFrom(prog, "Mary", "wugs");
    std::string told;
    for (const std::string& s : r.told) { told += Sep(told) + s; }
    t.Check(r.ok && told == "A wug is a bird. Most wugs sing. Wugs do not fly.", "lesson: about birds: " + r.err + told);
    t.Check(m.Lessons() == std::vector<std::string>{"wugs, from Mary"}, "lesson: who from");
    const mach::Ran run = m.RunCode(m.ReadCode(Tai::LESSONS, prog));
    t.Check(!run.ok && run.err.contains("nothing here does that"), "lesson: run with no mind to change: " + run.err);
    for (const std::string lang : {"en", "fr"}) {
      m.Language(lang);
      const Program p = m.ReadCode(Tai::LESSONS, prog);
      const Tai::Explained x = m.ExplainCode(p);
      t.Check(x.err.empty() && m.WriteCode(Tai::LESSONS, m.ReadSteps(x.steps)) == prog, "lesson: explained and back, " + lang + ": " + x.err);
    }
    m.Language("en");
  }
  fresh();
  m.kept = true;
}

//Languages learned by being shown them (Learn.h), each Data/learn/<name>.txt: its lessons, then sentences never shown,
//read to what their English means and said back from it
void RunLearnTests(const std::string& dir, Tai& tai, Tally& t) {
  std::set<std::string> files;
  std::error_code ec;
  for (const auto& f : std::filesystem::directory_iterator(dir + "/learn", ec)) { if (f.is_regular_file()) { files.insert(f.path().string()); } }  //scored/: how far lessons alone get, not to be right
  t.Check(!files.empty(), "Data/learn has languages to learn");
  std::set<std::string> large;  //unseen/: courses too big and thin for each lesson to be got back: only what was never shown (?) is to be right
  for (const auto& f : std::filesystem::directory_iterator(dir + "/learn/unseen", ec)) { if (f.is_regular_file()) { large.insert(f.path().string()); } }
  files.insert(large.begin(), large.end());
  for (const std::string& f : files) {
    std::string lang = std::filesystem::path(f).stem().string();
    std::vector<std::pair<std::string, std::string>> tests;
    t.Check(tai.ShowLessons(lang, f, &tests), lang + ": every lesson's English reads");
    if (!large.contains(f)) for (const Learned::Lesson& l : tai.learned[lang].lessons) { if (!l.told) { tests.push_back({l.form, l.means}); } }  //and what it was shown
    for (auto& [form, means] : tests) {
      uint32_t want = tai.GlossOf(form, means, tai.Meaning(means)), got = tai.ReadLearned(lang, form);
      t.Check(want && got == want, lang + " read: " + form + " = " + means, "want: " + TermStr(want) + "\n  got:  " + (got ? TermStr(got) : "nothing"));
      std::string said = tai.SayLearned(lang, want);
      t.Check(said == form, lang + " say: " + means, "want: " + form + "\n  got:  " + said);
    }
  }
  Tai::Score sc = tai.ScoreLessons("zop", dir + "/learn/zop.txt");
  t.Check(sc.of > 10 && sc.read == sc.of && sc.said == sc.of, "a language's score");
  //Asking (Learn.h): one shown a few of ledo's lessons asks for the rest itself, answered by one shown them all
  const std::vector<Learned::Lesson> ls = tai.learned["ledo"].lessons;
  if (ls.size() < 40) { t.Check(false, "ledo has lessons to ask about"); return; }
  auto knows = [&](const std::string& lang) { int n = 0; for (const Learned::Lesson& l : ls) { n += tai.ReadLearned(lang, l.form) == l.term; n += tai.SayLearned(lang, l.term) == l.form; } return n; };
  for (int i = 0; i < 12; i++) { tai.learned["asker"].Add(ls[i].form, ls[i].means, ls[i].term); }
  int before = knows("asker"), asked = 0;
  for (int i = 0; i < 16 && !tai.AskLesson("asker").empty(); i++) {
    std::string a = tai.SayLearned("ledo", tai.Meaning(tai.askedText));
    std::vector<std::string> out;
    if (a.empty() || a.contains('*')) { tai.askedOf.clear(); continue; }
    asked += tai.LanguageTalk(a, out);
  }
  int after = knows("asker"), all = 2 * ls.size();
  t.Check(asked >= 10 && after > before * 1.3, "asking what its guesses compete on teaches it", std::to_string(asked) + " asked, " + std::to_string(before) + " to " + std::to_string(after) + " of " + std::to_string(all));
  if (std::getenv("TAI_SHOW")) { std::cout << asked << " asked, " << before << " to " << after << " of " << all << "\n"; }  //FOR TESTING
}

void RunTranslateTests(const std::string& dir, Tai& tai, Tally& t) {
  std::ifstream in(dir + "/translate.txt");
  if (!in) { t.Check(false, "can't open " + dir + "/translate.txt"); return; }
  std::string line;
  int k = 0;
  TypeTree saved = tree;
  while (std::getline(in, line)) {
    size_t arrow = line.find("=>"), c1 = line.find(':');
    if (line.empty() || line.starts_with("//") || arrow == std::string::npos || c1 == std::string::npos || c1 > arrow) { continue; }
    size_t c2 = line.find(':', arrow);
    if (c2 == std::string::npos || !Mine(k++)) { continue; }
    auto trim = [](std::string x) { while (!x.empty() && std::isspace((unsigned char)x.back())) { x.pop_back(); } while (!x.empty() && std::isspace((unsigned char)x.front())) { x.erase(0, 1); } return x; };
    std::string from = trim(line.substr(0, c1)), input = trim(line.substr(c1 + 1, arrow - c1 - 1));
    std::string to = trim(line.substr(arrow + 2, c2 - arrow - 2)), want = trim(line.substr(c2 + 1));
    tai.Forget();
    tree = saved;  //words learned for one line (TAI.h GLOSSARY) aren't there for the next
    tai.Language(from);
    std::vector<std::string> got = tai.TranslateTo(input, to);
    tai.Language("en");
    std::string g;
    for (const std::string& x : got) { g += Sep(g) + x; }
    t.Check(g == want, "translate " + from + " => " + to + ": " + input, "want: " + want + "\n  got:  " + g);
  }
  context.Clear();
}

void RunFlavorTests(const std::string& dir, Tai& tai, Tally& t) {
  std::ifstream in(dir + "/flavor.txt");
  if (!in) { t.Check(false, "can't open " + dir + "/flavor.txt"); return; }
  std::string line;
  int k = 0;
  while (std::getline(in, line)) {
    size_t arrow = line.find("=>");
    if (line.empty() || line.starts_with("//") || arrow == std::string::npos || !Mine(k++)) { continue; }
    std::string input = line.substr(0, arrow), want = line.substr(arrow + 2);
    while (!input.empty() && input.back() == ' ') { input.pop_back(); }
    while (!want.empty() && std::isspace((unsigned char)want.front())) { want.erase(0, 1); }
    //context.Clear();
    tai.Forget();  //the lines before leave no mood (what a wonderful day after bad news is irony)
    Utterance u = tai.FlavorOf(input);
    std::string got = u.term ? TermStr(u.term, true) + " " + u.flavor.Str() : "not a full parse";
    context.Clear();
    std::string said;
    bool same = tai.Verbatim(input, &said);
    t.Check(got == want && same, "flavor: " + input, "want: " + want + "\n  got:  " + got + (same ? "" : "\n  said back: " + said));
  }
  Flavor f;
  std::string err;
  bool ok = Flavor::Parse("{topic 1.2, demoted 1.1, indirect:asking, polite}", f, err);
  t.Check(ok && f.Str() == "{topic 1.2, demoted 1.1, polite, indirect:asking}", "a flavor's text form reads back, marks in order", f.Str() + " " + err);
  Flavor g;
  t.Check(Flavor::Parse("{topic 1.2, polite}", g, err) && f.Mismatch(g) == 2 && g.Pragmatic() == g, "flavors compare by marks", std::to_string(f.Mismatch(g)));
  t.Check(!Flavor::Parse("{dog}", g, err), "only flavor features are marks", err);
  auto roles = lex.roles;  //a form choice the language doesn't list (grammar.txt form-choices) isn't made, nor read
  std::erase(lex.roles["form-choices"], "contracted");
  context.Clear();
  bool contracts = tai.Verbatim("She doesn't love me");
  lex.roles = roles;
  context.Clear();
  t.Check(!contracts && tai.Verbatim("She doesn't love me"), "only the form choices grammar.txt lists are made");
  t.Check(tai.Expansions("'d") == std::vector<std::string>{"would", "had"} && tai.Expansions("dog").empty(), "a joined word's expansions are grammar.txt's");
  auto pt = tai.Particles("take"), pz = tai.Particles("zorp");
  t.Check(IsIn("down", pt) && IsIn("down", pz) && tai.Particles("run").empty(),
          "a verb's particles: the dictionary's, else the guessed ones for a verb not known");
  t.Check(tai.KindSex("girl") == 'f' && tai.KindSex("king") == 'm' && tai.KindSex("person") == 0, "kinds' sex is the dictionary's links");
  std::ifstream sin(dir + "/say.txt");
  int n = 0, same = 0;
  while (std::getline(sin, line)) {
    size_t arrow = line.find("=>");
    if (line.empty() || line.starts_with("//") || arrow == std::string::npos || !Mine(k++)) { continue; }
    context.Clear();
    tai.Forget();
    n++;
    same += tai.Verbatim(line.substr(0, arrow));
  }
  std::cout << "flavor: " << same << " of " << n << " say.txt inputs said back word for word\n";
}

/* Data/world.txt: text => what the situation model recounts of it (World.h). Each line starts fresh, and what a
   line teaches the tree is undone after it. Prefixes:
     think: text => recount        said by this mind to itself (Tai::Think)
     ask: text => questions        what it wonders after (Tai::Questions), joined by spaces
     slot: text => kind key: value  a slot's value after (Tai::SlotValues), values joined by "; "
     reply: text => answers         its answers to the questions in text (Tai::Reply), joined by spaces
     sure: text => lo..hi; ...      each fact's confidence (Belief.h)
     trust: text => Name lo..hi     a source's trust after
     idle: [n] text => thoughts     what it thinks of by itself after, up to n steps (Tai::Run), words looked up
     goals: text => goals           the goals read, each with (open), (met) or (failed) (Tai::Goals)
     notate: text => math           the last sentence written in Unicode, those before it told (Tai::Notate)
     tex: / speak: text => math     the same in TeX (for MathJax) / said in words
     proof: text => steps           a proof of the last sentence in TeX, steps joined (Tai::ProveAfter)
     simplify: text => expression   the last expression in normal form, told definitions and laws first (Tai::Simplify)
     laws: text => law | law ...       the laws learned from the structures and operations defined (Tai::Laws), lines joined
   Text may mark speakers: [John] the dog ran. [Mary] it didn't (Tai::Converse) */
constexpr int IDLE_TEST_STEPS = 12;  //steps of idle thought an idle: test runs (it stops sooner with nothing to do)
void RunWorldTests(const std::string& dir, Tai& tai, Tally& t) {
  std::ifstream in(dir + "/world.txt");
  if (!in) { t.Check(false, "can't open " + dir + "/world.txt"); return; }
  TypeTree saved = tree;
  std::string line;
  int k = 0;
  while (std::getline(in, line)) {
    size_t arrow = line.find("=>");
    if (line.empty() || line.starts_with("//") || arrow == std::string::npos || !Mine(k++)) { continue; }
    std::string input = line.substr(0, arrow), want = line.substr(arrow + 2), mode;
    for (const char* m : {"think:", "ask:", "slot:", "reply:", "sure:", "trust:", "links:", "slots:", "concl:", "rules:", "read:", "story:", "wonder:", "measure:", "goals:", "idle:", "opinions:", "notate:", "tex:", "speak:", "proof:", "simplify:", "laws:", "detail:", "turns:", "thinking:", "personality:", "implies:", "forget:", "feels:", "attitudes:", "hints:", "expects:", "whys:", "explains:", "matters:", "scene:", "folded:", "accounts:", "conjectures:", "willsay:"}) { if (input.starts_with(m)) { mode = m; input.erase(0, mode.size()); } }
    while (!input.empty() && input.back() == ' ') { input.pop_back(); }
    while (!input.empty() && input.front() == ' ') { input.erase(0, 1); }
    while (!want.empty() && std::isspace((unsigned char)want.front())) { want.erase(0, 1); }
    tai.Forget();
    int steps = IDLE_TEST_STEPS;  //idle: 3 text: three steps
    int passing = 0;  //forget: N text: N moments pass after reading, then what it recounts (World.h FORGETTING)
    std::string after;  //forget: N text | question: asked after the moments pass
    if ((mode == "forget:" || mode == "folded:") && !input.empty() && std::isdigit((unsigned char)input[0])) { passing = std::atoi(input.c_str()); input.erase(0, input.find(' ') + 1); }
    if ((mode == "forget:" || mode == "willsay:") && input.find(" | ") != std::string::npos) { after = input.substr(input.find(" | ") + 3); input = input.substr(0, input.find(" | ")); }
    if (mode == "idle:" && !input.empty() && std::isdigit((unsigned char)input[0])) { steps = std::atoi(input.c_str()); input.erase(0, input.find(' ') + 1); }
    std::vector<std::string> replies;
    tai.curious = mode == "read:" || mode == "story:" || mode == "wonder:" || mode == "idle:" || mode == "opinions:" || mode == "feels:" || mode == "forget:" || mode == "folded:" || mode == "expects:" || mode == "whys:" || mode == "explains:" || mode == "matters:";  //reading: unknown words looked up, as a reader would
    bool math = mode == "notate:" || mode == "tex:" || mode == "speak:" || mode == "proof:" || mode == "simplify:" || mode == "laws:";  //written math (Notation.h): told, then the last written or proved
    std::string turnsGot;
    if (mode == "turns:" || mode == "thinking:") {  //turns: a | b | ...: each replied to, then a step of thought; what it said of its own (World.h SHARING)
      std::vector<std::string> parts;          //thinking: inner speech | a question
      for (size_t p = 0;;) { size_t q = input.find(" | ", p); parts.push_back(input.substr(p, q == std::string::npos ? q : q - p)); if (q == std::string::npos) { break; } p = q + 3; }
      for (size_t k = 0; k < parts.size(); k++) {
        if (mode == "thinking:" && k == 0) { tai.Think(parts[k]); continue; }
        size_t before = tai.Said().size();
        for (const std::string& r : tai.Reply(parts[k])) { turnsGot += Sep(turnsGot) + r; }
        if (mode == "thinking:") { continue; }
        tai.Run(1);
        std::vector<std::string> sd = tai.Said();
        for (size_t i = before; i < sd.size(); i++) { turnsGot += Sep(turnsGot) + sd[i]; }
      }
    } else if (mode == "think:") { tai.Think(input); } else if (!math) { replies = tai.Reply(input); }
    tai.curious = false;
    bool exact = true;
    std::string got;
    if (mode == "simplify:") { got = tai.Simplify(input); }  //the last expression's normal form (Algebra.h)
    else if (mode == "laws:") { for (const std::string& l : tai.Laws(input, Style::Text)) { got += Sep(got, " | ") + l; } }  //laws learned from definitions (Rewrite.h LEARNING AN ALGEBRA), lines joined
    else if (math && mode != "proof:") {  //the last sentence written: Text, TeX, or said (Words)
      got = tai.Notate(input, mode == "tex:" ? Style::TeX : mode == "speak:" ? Style::Words : Style::Text);
    } else if (mode == "proof:") {  //a proof in TeX, its steps joined
      for (const std::string& st : tai.ProveAfter(input, Style::TeX)) { got += Sep(got) + st; }
    } else if (mode == "sure:") {  //each fact's confidence, in order
      for (const Fact& f : tai.Situation().facts) { got += Sep(got, "; ") + f.sure.Str(); }
    } else if (mode == "trust:") {  //want: Name lo..hi
      std::string who = want.substr(0, want.find(' '));
      got = who + " " + tai.Trust(who).Str();
    } else if (mode == "story:") {  //what it understood of a story, words looked up (reads back or not)
      got = tai.Recount();
    } else if (mode == "turns:" || mode == "thinking:") {
      got = turnsGot;
    } else if (mode == "forget:") {
      tai.Pass(passing);
      got = tai.Recount();
      if (!after.empty()) { for (const std::string& r : tai.Reply(after)) { got += (got.empty() ? "| " : " | ") + r; } }
    } else if (mode == "accounts:") {  //who told what, and whether it was so (World.h ACCOUNTS)
      for (const std::string& a : tai.Accounts()) { got += Sep(got, " | ") + a; }
    } else if (mode == "willsay:") {  //what whoever's named after | is likely to say next (World.h PRECURSORS)
      for (const auto& [s, p] : tai.WillSay(after)) { got += Sep(got, " | ") + s; }
    } else if (mode == "conjectures:") {  //what it makes of kinds by the ones it met (World.h CONJECTURES)
      for (const std::string& c : tai.Conjectures()) { got += Sep(got, " | ") + c; }
    } else if (mode == "folded:") {  //what's left of what faded in N moments (World.h FOLDING)
      tai.Pass(passing);
      for (const std::string& g : tai.Folded()) { got += Sep(got, " | ") + g; }
    } else if (mode == "matters:") {  //who and what matters, the most first (World.h WHAT MATTERS)
      for (uint32_t id : tai.ByImportance()) { got += Sep(got, ", ") + tai.Called1(id); }
    } else if (mode == "scene:") {  //who and what is in sight (World.h THE SCENE)
      for (uint32_t id : tai.Scene()) { got += Sep(got, ", ") + tai.Called1(id); }
    } else if (mode == "whys:") {  //what it thought while reading: why the story's acts were done (World.h OUTCOMES)
      for (const std::string& c : tai.thoughts) { got += Sep(got, " | ") + c; }
    } else if (mode == "explains:") {  //why each act was done, weighed (World.h EXPLAINING)
      for (const std::string& c : tai.Explanations()) { got += Sep(got, " | ") + c; }
    } else if (mode == "expects:") {  //what it expects next (World.h OUTCOMES)
      for (const std::string& c : tai.Outlook()) { got += Sep(got, " | ") + c; }
    } else if (mode == "feels:") {  //what told events did to whom (World.h EMOTIONS)
      for (const std::string& c : tai.Emotions()) { got += Sep(got, " | ") + c; }
    } else if (mode == "attitudes:") {  //what was told with a stance or sarcastically (World.h ATTITUDE)
      for (const std::string& c : tai.Attitudes()) { got += Sep(got, " | ") + c; }
    } else if (mode == "hints:") {  //what negative states told hinted at, done or suggested (World.h HINTS)
      for (const std::string& c : tai.Hints()) { got += Sep(got, " | ") + c; }
    } else if (mode == "implies:") {  //what its conclusions imply, thought (World.h SHARING)
      for (const std::string& c : tai.Implications()) { got += Sep(got, " | ") + c; }
    } else if (mode == "personality:") {  //its traits after the text, in the situation it's in (World.h PERSONALITY)
      got = tai.Now();
      for (const std::string& p : tai.Personality()) { got += " | " + p; }
    } else if (mode == "detail:") {  //how much it would say to whoever told the text (World.h LISTENER)
      std::ostringstream o;
      o << tai.Detail();
      got = o.str();
    } else if (mode == "reply:" || mode == "read:") {
      for (const std::string& r : replies) { got += Sep(got) + r; }
    } else if (mode == "ask:" || mode == "wonder:") {  //wonder: as ask, words looked up while reading
      for (const std::string& q : tai.Questions()) { got += Sep(got) + q; }
    } else if (mode == "rules:") {  //the rules it believes
      for (const std::string& c : tai.Rules()) { got += Sep(got) + c; }
    } else if (mode == "idle:") {  //what it thinks of by itself after reading text (Tai::Run: the loop), words looked up
      tai.curious = true;
      for (const std::string& g : tai.Run(steps)) { got += Sep(got) + g; }
      tai.curious = false;
    } else if (mode == "goals:") {  //the goals told, with how each turned out (World.h GOALS)
      for (const std::string& g : tai.Goals()) { got += Sep(got) + g; }
    } else if (mode == "opinions:") {  //its own opinions, formed answering (World.h OPINIONS), with their ranges
      for (const std::string& c : tai.Opinions()) { got += Sep(got) + c; }
    } else if (mode == "concl:") {  //what it concluded without being told
      for (const std::string& c : tai.Conclusions()) { got += Sep(got) + c; }
    } else if (mode == "slots:") {  //want: kind <slots as the text form has them>
      std::string kind = want.substr(0, want.find(' '));
      std::erase_if(tree.nodes[tree.Find(kind, tai.err)].slots, [](const Slot& sl) { return sl.key == CORE(part) && sl.sure == GIVEN; });  //what it knew of its body already isn't what was told
      got = kind + " " + tai.Slots(kind);
    } else if (mode == "measure:") {  //want: kind-or-name [scale] lo..typ..hi (its size, or that scale, worked out)
      std::stringstream ws(want);
      std::vector<std::string> w;
      for (std::string x; ws >> x;) { w.push_back(x); }
      std::string what = w.empty() ? "" : w[0], scale = w.size() == 3 ? w[1] : "size";
      got = what + (w.size() == 3 ? " " + scale : "") + " " + tai.Measure(what, scale);
    } else if (mode == "links:") {  //want: kind +parent%share~sure (its other parents, as the text form has them)
      std::string kind = want.substr(0, want.find(' '));
      got = kind + tai.Links(kind);
    } else if (mode == "slot:") {  //want: kind key: value
      size_t sp = want.find(' '), c = want.find(':');
      std::string kind = want.substr(0, sp), key = want.substr(sp + 1, c - sp - 1);
      got = kind + " " + key + ":";
      std::string vals;
      for (uint32_t v : tai.SlotValues(kind, key)) { vals += (vals.empty() ? " " : "; ") + MeaningStr(v); }
      got += vals;
    } else {
      got = tai.Recount(&exact);
    }
    t.Check(got == want && exact, "world: " + mode + input, "want: " + want + "\n  got:  " + got + (exact ? "" : " (doesn't read back)") + "\n" + tai.WorldStr());
    tree = saved;
    tai.looked.clear();  //what it looked up is forgotten with the tree: looked up again (canine, an adjective too)
  }
  { //THINKING (TAI.h): a question interrupts idle thought; what it asks is asked once, and the answer ends the branch
    TypeTree before = tree;
    tai.Forget();
    tai.Reply("a zorp is a tool");
    tai.Ask("what is a zorp?");
    std::string a = tai.Step(), q = tai.Step();
    tai.Answer("a zorp is for cutting wood");
    std::string after = tai.Step();
    t.Check(a == "A zorp is a tool." && q == "Could you tell me what a zorp is used for?" && after != q && tai.asking.empty(), "a question interrupts idle thought, its answer ends what was asked",
            "got: " + a + " | " + q + " | " + after);
    tree = before;
  }
  //A filled slot survives dict.bin and the text form
  tai.Forget();
  tai.Understand("a hammer is a tool for hitting nails");
  TypeTree bin, txt;
  std::string err;
  bool ok = bin.FromBytes(tree.Bytes()) && txt.FromText(tree.Text());
  t.Check(ok && bin.Text() == tree.Text() && txt.Text() == tree.Text() && !bin.SlotVals(bin.Find("hammer", err), bin.Find("purpose", err)).empty(),
          "slot values round trip through dict.bin and the text form");
  tree = saved;
  //So do learned links (some dogs are tools), with their share and confidence
  tai.Forget();
  tai.Understand("some dogs are tools. some dogs bite people. no dog flies. birds fly. a sparrow is a bird. a zorp is a bird. a sparrow flies. a zorp flies.");
  TypeTree bin2, txt2;
  ok = bin2.FromBytes(tree.Bytes()) && txt2.FromText(tree.Text());
  t.Check(ok && bin2.Text() == tree.Text() && txt2.Text() == tree.Text() && tree.Text().find("+tool%0.01..0.99~0.6..1") != std::string::npos && tree.Text().find("flying(_) %0..0 ~0.6..1") != std::string::npos && tree.Text().find("known sparrow, zorp") != std::string::npos,
          "links, slot shares and knowledge bits round trip through dict.bin and the text form");
  tree = saved;
  tai.Forget();
}

//Binary and text forms reproduce the tree, and learning (define / synonym / move / revoke) behaves. Restores the tree
void RunTreeTests(Tally& t) {
  TypeTree bin, txt;
  t.Check(bin.FromBytes(tree.Bytes()) && bin.Bytes() == tree.Bytes() && bin.Text() == tree.Text(), "dict.bin round trip");
  t.Check(txt.FromText(tree.Text()) && txt.Text() == tree.Text() && (txt.HeardFrom(tree), txt.Bytes() == tree.Bytes()), "text form round trip, with what was heard (which it doesn't say)");

  std::string unknown;
  for (auto& [form, as] : lex.irregular) { for (const Analysis& a : as) { if (a.lemma.empty()) { unknown += " " + form + ">" + a.lemma; } } }
  { const std::vector<std::string> out = World::Outsized(); std::string all; for (const std::string& x : out) { all += Sep(all, ", ") + x; } t.Check(out.empty(), "every kind's age and size is within that of what it is one of, and the universe's (World.h MEASURES)", all); }
  {  //core concepts are constants resolved from their keys (Core.h), again for another load of the dictionary
    std::vector<std::string> miss = coreset.Missing();  //Tai::MissingCore
    std::string ms;
    for (const std::string& m : miss) { ms += " " + m; }
    uint32_t being = CORE(being);
    TypeTree saved = tree, fresh{};
    bool same = fresh.FromText(tree.Text());
    tree = fresh;  //numbered afresh: the constants follow
    bool follows = same && CORE(being) && tree.Name(CORE(being)) == "being" && tree.Branch(CORE(noun)) == "noun" && CORE(bat_tool) && tree.Name(tree.nodes[CORE(bat_tool)].parent) == "tool";
    tree = saved;
    t.Check(miss.empty() && being && CORE(being) == being && follows, "Core: every core concept in the dictionary, resolved again for another load", ms);
  }
  t.Check(unknown.empty(), "irregular.txt lemmas are all in the tree", "unknown:" + unknown);
  {  //word endings are the language's data, one table both ways (Lexicon.h MORPHOLOGY, Data/lang/en/morphology.txt)
    std::string bad;
    for (auto [w, f, form] : std::vector<std::tuple<std::string, std::string, std::string>>{
           {"love", "PAST", "loved"}, {"stop", "PAST", "stopped"}, {"cry", "PAST", "cried"}, {"run", "ING", "running"}, {"die", "ING", "dying"},
           {"see", "ING", "seeing"}, {"make", "ING", "making"}, {"fly", "PRESENT", "flies"}, {"go", "PRESENT", "goes"}, {"box", "PLURAL", "boxes"},
           {"dog", "PLURAL", "dogs"}, {"happy", "COMPARATIVE", "happier"}, {"big", "SUPERLATIVE", "biggest"}, {"large", "COMPARATIVE", "larger"}}) {
      if (lex.Inflect(w, f) != form) { bad += " " + w + " " + f + " => " + lex.Inflect(w, f); }
      auto back = lex.Unending(form);
      if (std::ranges::find(back, std::pair<std::string, std::string>{w, f}) == back.end()) { bad += " " + form + " not read back to " + w; }
    }
    if (lex.Article("hour") != "an" || lex.Article("unit") != "a" || lex.Article("apple") != "an" || lex.Article("dog") != "a") { bad += " articles"; }
    t.Check(bad.empty(), "morphology.txt: endings written and read back by one table; a / an", bad);
  }

  TypeTree saved = tree;
  std::string err;
  auto node = [&](const std::string& ref) { return tree.Find(ref, err); };
  auto sense = [&](const std::string& ref) { return tree.FindSense(ref, err); };
  auto isa = [&](const std::string& a, const std::string& b) { return tree.IsAName(a, b); };
  auto live = [&](const std::string& w) { return !tree.SensesOf(w).empty(); };

  t.Check(isa("run", "moving") && isa("girlfriend", "animal") && isa("love", "feeling") && isa("feeling", "action") && !isa("someone", "noun"),
          "IS-A: run > moving, girlfriend > animal, love > feeling > action, someone not a noun");
  t.Check(tree.SensesOf("love").size() == 1 && tree.senses[sense("love")].types.size() == 3, "love is one sense with its verb and noun uses");
  t.Check(node("I") == node("me") && tree.Canon(sense("I")) == sense("me") && isa("I", "someone"), "I is a synonym of me (object forms are canonical)");
  t.Check(tree.Name(node("run")) == "running" && tree.Name(node("die")) == "dying" && tree.Name(node("can")) == "can", "verbs are named by gerund, modals aren't");
  bool gernames = true;  //every verb concept is named by the gerund of one of its verbs
  for (uint32_t s = 1; s < tree.senses.size(); s++) {
    if (!tree.senses[s].live || !NamedByGerund(tree.senses[s].types)) { continue; }
    uint32_t n = tree.senses[s].node;
    bool any = false;
    if (tree.senses[s].lang) { for (auto [ti, w] : tree.senses[tree.nodes[n].name].types) { any |= wtypes.types[ti].cls == "modal"; } }  //falloir: French's verb for must
    for (uint32_t o : tree.nodes[n].syns) { if (Gerund(Lower(tree.Spell(o))) == tree.Name(n)) { any = true; } }
    if (!any || tree.IsCanon(s)) { gernames = false; std::cout << "  not gerund-named: " << tree.Spell(s) << "\n"; }
  }
  t.Check(gernames, "all verb concepts are gerund-named");

  //Homographs: one spelling, several concepts
  //t.Check(!node("like") && node("like@feeling") && node("like@preposition") && node("like@feeling") != node("like@preposition"),
  //        "like is two concepts: liking (verb) and like (preposition)");
  t.Check(node("like") == node("like@preposition") && node("like@feeling") && node("like@preposition") && node("like@feeling") != node("like@preposition"),
          "like is two concepts: liking (verb) and like (preposition); like the key is the preposition's (Tree.h LANGUAGES)");
  t.Check(tree.SensesOf("bat").size() == 2 && isa("bat", "animal") && tree.IsA(sense("bat@tool"), node("tool")) && !tree.IsA(sense("bat@tool"), node("animal")),
          "bat the animal and bat the club");
  t.Check(tree.SensesOf("building").size() == 2 && node("building@place") && node("building@making"), "building: a place, and the gerund of build");
  {
    Parser p;
    Result r = p.Parse(Tokenize("I saw a saw"));
    std::vector<uint32_t> ss;  //senses in the parse, in order
    std::function<void(uint32_t)> walk = [&](uint32_t x) { Term y = terms.Get(x); if (y.s) { ss.push_back(y.s); } for (uint32_t a : y.args) { walk(a); } };
    if (r.Full()) { walk(r.pieces[0]); }
    bool seeing = false, tool = false;
    for (uint32_t x : ss) { seeing |= tree.IsA(x, node("seeing")); tool |= tree.Spell(x) == "saw" && tree.IsA(x, node("thing")); }
    t.Check(Translate("I saw a saw", false) == "PAST(see(I, a(saw)))" && seeing && tool, "I saw a saw: see (seeing) and saw (a thing) are different senses");
  }

  //Argument expectations pick homographs: the parse's sense of "bat" must be under want
  //before: earlier sentences of the conversation (the working context), empty = none
  auto picks = [&](const std::string& line, const std::string& word, const std::string& want, const std::string& before = "") {
    context.Clear();
    if (!before.empty()) { Translate(before, false); }
    std::vector<Reading> rs = Understand(line);
    context.Clear();
    bool ok = rs.size() == 1 && rs[0].full;
    for (uint32_t x : ok ? rs[0].senses : std::vector<uint32_t>{}) { if (tree.Spell(x) == word && !tree.IsA(x, node(want))) { ok = false; } }
    return ok;
  };
  t.Check(picks("The bat flew", "bat", "animal") && picks("The bat bit the dog", "bat", "animal"), "the bat flew / bit: the animal (flying, biting expect [animal])");
  t.Check(picks("I used the bat", "bat", "tool") && picks("She used a saw", "saw", "tool"), "I used the bat: the tool (using expects [_, tool])");
  //Working context rules over expectations: the conversation decides which bat flew
  t.Check(picks("The bat flew", "bat", "tool", "We played baseball."), "after we played baseball, the bat flew is the baseball bat (context beats flying's [animal])");
  t.Check(picks("The bat flew", "bat", "animal", "We went to the cave."), "after we went to the cave, the bat flew is the animal");
  t.Check(picks("The bat hit the ball", "bat", "tool"), "the bat hit the ball: ball in the same sentence suggests baseball");
  //Events: a topic lives as long as its event could still be going on
  t.Check(picks("The bat flew", "bat", "tool", "We played baseball. I ate."), "eating fits during a game (no shared uses, 20min of 2.5h): still the baseball bat");
  t.Check(picks("The bat flew", "bat", "animal", "We played baseball. I ate. I slept. I sang."), "sleeping can't happen during the game (both use body), so the game is over: the animal");
  t.Check(picks("The bat flew", "bat", "animal", "We played baseball. I slept."), "we includes I: my sleeping ends our game");
  t.Check(picks("The bat flew", "bat", "animal", "We played baseball. The dog slept."), "the dog sleeping doesn't clash, but 7h more is past the game's longest (3.5h)");
  t.Check(picks("The bat flew", "bat", "animal", "We played baseball. The game ended."), "the game ended: baseball (a game) ends outright");
  t.Check(picks("The bat flew", "bat", "animal", "We played baseball. We stopped playing."), "we stopped playing: ends the playing");
  t.Check(picks("The bat flew", "bat", "tool", "We played baseball. I loved her. She was happy."), "states (loving, being) don't move story time");
  t.Check(picks("The bat flew", "bat", "tool", "I ate while we played baseball. I drank."), "while: eating and the game start together");
  t.Check(picks("The bat flew", "bat", "animal", "Did we play baseball? I slept. I worked."), "a question isn't real: it doesn't move time, and fades as the story moves on");
  //Time words
  t.Check(picks("The bat flew", "bat", "animal", "We played baseball. Then I ate."), "then: the game is over before I ate");
  t.Check(picks("The bat flew", "bat", "tool", "We played baseball. I ate. Then I sang."), "then ends only what came just before (eating), not the game around it");
  t.Check(picks("Ten minutes later the bat flew", "bat", "tool", "We played baseball.") && picks("Five hours later the bat flew", "bat", "animal", "We played baseball."),
          "later with an amount moves the clock before the sentence is read: 10 minutes keeps the game, 5 hours ends it");
  t.Check(picks("The bat flew", "bat", "animal", "We played baseball for an hour. I ate."), "for an hour: the game lasted exactly that, so after eating it's over");
  t.Check(picks("The bat flew", "bat", "tool", "We played baseball for three hours."), "for three hours: right after it, the game is still in context");
  {
    context.Clear();
    Translate("We played baseball for two hours. Later I ate.", false);
    t.Check(context.past.size() + context.events.size() == 2 && context.now > 2 * 3600 + 3600, "for two hours sets the clock by 2h; later adds the usual gap (1h)", context.Str());
    context.Clear();
    Translate("I ate. Meanwhile we played baseball.", false);
    t.Check(context.events.size() + context.past.size() == 2 && context.events.back().start == 0 && context.now == 2.5 * 3600,
            "meanwhile: the game starts with the eating (at 0), and the clock moves to its end", context.Str());
    context.Clear();
    Translate("We walked for 3 hours.", false);
    t.Check(context.events.size() == 1 && context.events[0].typ == 3 * 3600 && context.events[0].fixed, "digits count: for 3 hours", context.Str());
    context.Clear();
  }
  t.Check(picks("The bat flew", "bat", "tool", "We played baseball. The bat flew. I sang."), "a resolved bat stays in context: the next bat is the same one");
  t.Check(picks("I saw a dog", "dog", "animal", "We played baseball."), "context only chooses between homographs of one branch: unambiguous words are untouched");
  {
    context.Clear();
    Translate("We played baseball.", false);
    t.Check(context.act.count(node("baseball")) && !context.act.count(node("the")) && context.act[node("playing")] == 1, "content words become context, function words don't", context.Str());
    t.Check(context.events.size() == 1 && context.events[0].typ == 2.5 * 3600 && context.now == 2.5 * 3600, "playing baseball lasts as long as baseball (2.5h): the clock moves by it", context.Str());
    Translate("I sang.", false);
    float l = context.act[node("baseball")];
    t.Check(l < 1 && l > 0.8f, "5 minutes past its typical length the game is still almost surely on", context.Str());
    Translate("I worked.", false);
    t.Check(!context.act.count(node("baseball")) && std::ranges::any_of(context.past, [&](const Event& e) { return e.verb == node("playing"); }), "4h of work later it's gone (kept in past)", context.Str());
    context.Clear();
  }
  t.Check(tree.Sim(node("bat@tool"), node("baseball")) == TypeTree::SIM_LINK && tree.Sim(node("bat@tool"), node("ball")) >= TypeTree::SIM_TOPIC &&
          tree.Sim(node("bat@animal"), node("dog")) == 0.25f && tree.Sim(node("bat@tool"), node("dog")) == 0,
          "similarity: linked 0.8, shared topic 0.5, under animal 0.25, sharing only thing 0");
  //Properties: inherited, learned, other projects' own keys
  {
    const Prop* fl = tree.PropOf(node("flying"), "uses");
    const Prop* sz = tree.PropOf(node("bat@animal"), "size");
    t.Check(fl && fl->Has("body") && tree.Flag(node("loving"), "state") && !tree.Flag(node("sleeping"), "state") && sz && sz->typ == 0.15,
            "properties inherit (flying uses body from moving), state no switches off, sizes in meters");
    t.Check(tree.LearnProp(node("baseball"), "lasts", 5 * 3600, err) && tree.PropOf(node("baseball"), "lasts")->hi == 5 * 3600 &&
            std::abs(tree.PropOf(node("baseball"), "lasts")->typ - 3 * 3600) < 1, "learning a 5h game widens the range and moves typical 1/5 of the way", err);
    t.Check(tree.LearnProp(node("bat@animal"), "loudness", 20, err) && tree.PropOf(node("bat@animal"), "loudness")->typ == 20, "a new key starts from its first sighting", err);
    t.Check(tree.SetProp(node("dog"), "size 30cm..1m", err) && std::abs(tree.PropOf(node("dog"), "size")->typ - std::sqrt(0.3)) < 1e-9 &&
            tree.PropsStr(node("dog")) == "(age 0s..6y..20y; size 30cm..54.7723cm..1m; speed 0m/s..2m/s..20m/s)" && !tree.SetProp(node("dog"), "size 1h..2m", err), "set a range; lo..hi has the geometric mean as typical; units can't mix", err);
    TypeTree e;
    std::string ee;
    t.Check(e.FromBytes(tree.Bytes()) && e.PropsStr(e.Find("baseball", ee)) == tree.PropsStr(node("baseball")) && e.Text() == tree.Text(), "properties survive dict.bin and the text form");
    //t.Check(tree.RemoveProp(node("dog"), "size", err) && !tree.PropOf(node("dog"), "size") && !tree.RemoveProp(node("dog"), "size", err), "remove a property", err);
    t.Check(tree.RemoveProp(node("dog"), "size", err) && !tree.nodes[node("dog")].props.count("size") && !tree.RemoveProp(node("dog"), "size", err), "remove a property (animal's still inherited)", err);
  }
  t.Check(tree.SetRelated(node("saw"), {"baseball"}, err) && tree.RelStr(node("saw")) == "{baseball}" && !tree.SetRelated(node("saw"), {"saw"}, err), "set topics; not itself", err);
  {
    TypeTree e;
    std::string ee;
    t.Check(e.FromBytes(tree.Bytes()) && e.RelStr(e.Find("saw", ee)) == "{baseball}" && e.Text() == tree.Text(), "topics survive dict.bin and the text form");
  }
  t.Check(picks("The bat was used", "bat", "tool"), "passives keep the argument order, so expectations still apply: the bat was used => the tool");
  {
    Parser p;
    Result r = p.Parse(Tokenize("She flew"));
    t.Check(r.Full() && r.score == 0, "pronouns aren't judged: she flew costs nothing", std::to_string(r.score));
  }
  t.Check(tree.Expect(node("devour")) == nullptr && tree.Define("devour", node("eat"), "action.trans", err) && tree.Expect(node("devour")) == &tree.nodes[node("eating")].learnt,
          "devouring inherits what eating has learned to expect", err);
  t.Check(tree.SetExpect(node("devour"), {"animal", "animal|food"}, err) && picks("The dog devoured the bat", "bat", "animal") && tree.ExpectStr(node("devour")) == "[animal, animal|food]",
          "its own expectations override: devouring [animal, animal|food]", err);
  t.Check(!tree.SetExpect(node("devour"), {"bat"}, err), "an ambiguous concept in an expectation is refused");
  {
    TypeTree e;
    std::string ee;
    e.FromBytes(tree.Bytes());
    t.Check(e.ExpectStr(e.Find("devouring", ee)) == "[animal, animal|food]" && e.Text() == tree.Text(), "expectations survive dict.bin and the text form");
  }
  t.Check(tree.SetExpect(node("drinking"), {"animal", "water"}, err) && tree.SetRelated(node("bat@tool"), {"baseball"}, err), "told what drinking expects, and a bat's topic", err);
  t.Check(tree.Revoke(sense("water"), false, err) && tree.ExpectStr(node("drinking")) == "[animal, _]", "revoking water removes it from drinking's expectations", err);
  t.Check(tree.Revoke(sense("baseball"), false, err) && tree.RelStr(node("bat@tool")).empty(), "revoking baseball removes it from bat's topics", err);

  uint32_t z = tree.Define("zorp", node("feel"), "action.intrans", err);
  t.Check(z && tree.nodes[z].parent == node("feeling") && isa("zorp", "feeling") && tree.Name(z) == "zorping", "defining zorp under synonym feel: zorping under feeling", err);
  t.Check(Translate("I zorp", false) == "PRESENT(zorp(I))", "a defined word parses", Translate("I zorp", false));
  t.Check(tree.AddSynonym("zorpify", z, "action.intrans", err) && isa("zorpify", "feeling"), "add synonym zorpify", err);
  t.Check(!tree.AddSynonym("blick", z, "thing", err), "a noun can't be a synonym in the action branch");
  t.Check(tree.Define("bat", node("action"), "action.trans", err) && tree.SensesOf("bat").size() == 3, "a third bat: the verb (batting)", err);
  t.Check(!tree.Define("bat", node("animal"), "thing", err), "but not a second bat under animal");
  t.Check(tree.Move(z, node("say"), err) && isa("zorpify", "say") && !isa("zorp", "feeling"), "move zorping under say", err);
  t.Check(!tree.Define("blick", node("action"), "thing", err), "a noun can't be defined under action");
  t.Check(!tree.Move(node("dog"), node("action"), err) && isa("dog", "animal"), "a noun can't move into action");
  t.Check(!tree.Move(node("animal"), node("person"), err), "can't move a node under its own child");
  t.Check(!tree.MakeCanon(sense("zorp"), err), "a verb concept keeps its gerund name");
  t.Check(tree.Revoke(sense("zorpify"), false, err) && !live("zorp") && !live("zorping") && !live("zorpify"),
          "revoking any word of a verb forgets the whole verb", err);
  t.Check(Translate("I zorpify", false) != "PRESENT(zorpify(I))", "revoked verb no longer parses", Translate("I zorpify", false));
  t.Check(tree.Revoke(sense("bat@animal"), false, err) && tree.SensesOf("bat").size() == 2 && node("bat@tool"), "revoking one bat keeps the others", err);
  t.Check(tree.AddSynonym("huge", node("big"), "adjective", err), "add synonym huge", err);
  tree.senses[sense("large")].uses = 2;
  tree.senses[sense("huge")].uses = 9;
  TypeTree rt;
  t.Check(rt.FromBytes(tree.Bytes()) && rt.senses[sense("huge")].uses == 9 && rt.Text() == tree.Text() && rt.Find("bat@tool", err) == node("bat@tool"),
          "uses and IDs survive dict.bin");
  t.Check(tree.Revoke(sense("big"), false, err) && tree.Name(node("large")) == "huge" && !live("big"), "revoking big promotes the most used synonym", err);
  uint32_t before = tree.senses[sense("love")].uses;
  Translate("I love her", false, true);
  t.Check(tree.senses[sense("love")].uses == before + 1, "learning counts sense uses");
  t.Check(tree.Revoke(sense("friend"), false, err) && isa("girlfriend", "person") && !isa("girlfriend", "friend"), "revoking friend keeps girlfriend under person", err);
  t.Check(!tree.Revoke(sense("noun"), false, err), "can't revoke a branch and keep its words");
  t.Check(tree.Revoke(sense("I"), false, err) && !live("I") && node("me"), "revoking synonym I keeps me", err);
  t.Check(tree.MakeCanon(sense("glad"), err) && tree.Name(node("happy")) == "glad" && tree.Revoke(sense("animal"), true, err) && !live("person"),
          "canon glad; revoke animal -all forgets everything under it", err);
  tree = saved;
}

/******************** API TESTS ***********************/
//The C++ API (TAI.h), as another program would use it. Restores the tree and context after
//The first line where two texts differ
static std::string Differ(const std::string& a, const std::string& b) {
  std::istringstream x(a), y(b);
  for (std::string p, q; std::getline(x, p) && std::getline(y, q);) { if (p != q) { return " " + p + " => " + q; } }
  return "";
}
void RunApiTests(Tally& t, const std::string& dir) {
  TypeTree saved = tree;
  Tai tai;
  tai.dir = dir;
  tai.kept = false;  //only what the tests teach
  tai.ResetContext();
  {  //experience written and read back the same (TAI.h MEMORY, World.h EXPERIENCE): motives, counts, pairs
    tai.Forget();
    tai.Reply("a man gave me a gift. he wants money. the dog barked. the cat ran. the dog barked. the cat ran.");
    std::string e = world.ExperienceStr();
    world.Clear();
    int n = world.LoadExperience(e);
    t.Check(n > 3 && world.ExperienceStr() == e && e.find("motive\tgiving") != std::string::npos, "experience is kept and read back", e);
    tai.Forget();
  }
  {  //what reading tries isn't kept (Term.h LETTING TERMS GO): a talk grows by what it says, not by how many ways it could be read
    tai.Forget();
    const char* who[] = {"the dog", "a cat", "my brother", "the old man", "Mary"};
    const char* did[] = {"chased", "saw", "found"};
    for (int i = 0; i < 10; i++) { tai.Reply(std::string(who[i % 5]) + " " + did[i % 3] + " the red ball."); }
    const size_t had = tai.Work().terms;
    std::string s;
    for (int i = 0; i < 20; i++) { s += std::string(who[(i * 2) % 5]) + " " + did[i % 3] + " the big house in the garden. "; }
    tai.Reply(s);
    const size_t made = tai.Work().terms - had;
    t.Check((made < 1500 || TERM_CHECK) && world.facts.size() > 10, "reading keeps only what it read: " + std::to_string(made) + " terms for 20 sentences");
    //One parse past its limit keeps the best readings of each span, and still reads
    const size_t was = std::exchange(Parser::CHART_TERMS, 0);
    tai.Forget();
    const std::vector<Reading> rs = tai.Understand("the old man saw the dog that chased the cat in the garden.");
    Parser::CHART_TERMS = was;
    t.Check(rs.size() == 1 && rs[0].full && rs[0].text.find("seeing") == std::string::npos && rs[0].text.find("PAST(see") == 0, "a parse at its limit still reads: " + (rs.empty() ? "" : rs[0].text));
    tai.Forget();
  }
  {  //undoing what sentences did (Undo.h): the mind exactly as it was, and only what changed kept to do it
    tai.Forget();
    tai.Reply("the dog barked. a cat is an animal.");
    World w0 = world;
    TypeTree t0 = tree;
    Context c0 = context;
    tai.Reply("a blorp is a tool. the dog ate the blorp. my cat is big. the cat chased the dog.");
    size_t noted = tai.Noted();
    int n = tai.Unhear(4);
    std::string diff;
#define DIFF(x) if (!(world.x == w0.x)) { diff += " " #x; }
    WORLD_REST(DIFF)
    DIFF(ents) DIFF(facts) DIFF(kinds) DIFF(lines) DIFF(hyps) DIFF(absorbed) DIFF(replies) DIFF(whys) DIFF(guesses) DIFF(opined) DIFF(confirming) DIFF(pairs)
#undef DIFF
    if (!(tree == t0)) { diff += " tree"; }
    if (!(context == c0)) { diff += " context"; }
    t.Check(n == 4 && diff.empty(), "undoing what was heard puts the mind back as it was", "undid " + std::to_string(n) + ", differs:" + diff);
    t.Check(noted > 0 && noted < (world.facts.size() + tree.nodes.size()) / 2, "what's kept to undo is what changed, not the whole mind", std::to_string(noted) + " kept, " + std::to_string(world.facts.size() + tree.nodes.size()) + " in the mind");
    tai.Forget();
  }
  {  //something in particular is a concept too, under its kind (Tree.h ONES)
    const TypeTree dict = tree;
    tai.Forget();
    tai.Reply("Zorbina sat. she slept. Rex is a dog. Zorbina and Rex ran.");
    const auto one = [&](const std::string& name) { for (const Entity& e : std::as_const(world.ents)) { if (e.name && World::Name(e.name) == name + "*") { return e.One(); } } return 0u; };
    const uint32_t rex = one("Rex"), zor = one("Zorbina"), dog = tai.Concept("dog"), animal = tai.Concept("animal"), species = tai.Concept("species");
    t.Check(rex && tree.IsOne(rex) && tree.nodes[rex].parent == dog && tree.Is(rex, animal) && tree.OneOf(rex, animal), "Rex is one of dogs, so of animals");
    t.Check(zor && tree.Is(zor, CORE(person)) && !world.ents[zor - ONES].Kind() && tree.Is(zor, CORE(female)), "a name is taken for a person, not said to be one; she: female");
    t.Check(std::ranges::any_of(std::as_const(world.ents), [&](const Entity& e) { return e.node.ones == std::vector<uint32_t>{zor, rex}; }), "Zorbina and Rex: a group, its ones in order");
    t.Check(tree.nodes.size() == dict.nodes.size() && !IsIn(rex, std::as_const(tree).nodes[dog].kids), "a one is no kind: nothing that goes over kinds finds it");
    tai.Reply("Rex is a poodle.");
    t.Check(tree.Is(rex, dog), "told more, still a dog");
    tai.Reply("dogs are a species.");
    t.Check(tree.OneOf(dog, species) && !tree.OneOf(rex, species) && !tree.Is(dog, species), "dogs are one of the species, and Rex isn't");
    TypeTree e, x;
    std::string ee;
    t.Check(e.FromBytes(tree.Bytes()) && e.OneOf(e.Find("dog", ee), e.Find("species", ee)) && e.Text() == tree.Text() && x.FromText(tree.Text()) && x.OneOf(x.Find("dog", ee), x.Find("species", ee)),
            "what a kind is one of survives dict.bin and the text form");
    const std::string life = world.LifeStr();
    t.Check(tree.Text().find("Zorbina") == std::string::npos && life.find("Zorbina") != std::string::npos, "a one is kept with its life, never in the dictionary");
    t.Check(World::Name(World::W(rex)) == "@" + std::to_string(rex - ONES) && World::OneOrKind(World::W(rex)) == rex, "a one as a term, and back");
    tai.Forget();
    tai.Reply("Rex is a dog. Rex is brown. Rex is four years old. John has a stone house. Rex is in the house.");
    const uint32_t r2 = one("Rex");
    t.Check(tree.SlotEntries(r2, CORE(quality)).size() && World::NodeOf(tree.SlotEntries(r2, CORE(quality))[0].val) == tai.Concept("brown") && tree.PropOf(r2, "age"), "what one is like and measures is read as a kind's is");
    t.Check(tai.Ones("animal") == std::vector<uint32_t>{r2 - ONES} && tai.Ones().size() == 3, "those met, all or of a kind", std::to_string(tai.Ones().size()));
    t.Check(tai.OneStr(r2 - ONES) == "Rex: a dog; brown; in the house", "one met, as a line", tai.OneStr(r2 - ONES));
    //What happens is one of its doing, and of event (World.h EVENTS)
    {
      tai.Forget();
      tai.Reply("[John] The wolf ate the pig. The meal was good. [Mary] The wolf ate the pig in the house. Tom sang at the party. The party was on Monday.");
      const std::vector<uint32_t> all = tai.Happened(), ate = tai.Happened("eating");
      t.Check(all.size() == 2 && ate.size() == 1, "two who tell of it tell of one event", std::to_string(all.size()) + " " + std::to_string(ate.size()));
      const uint32_t e = ate.empty() ? 0 : ONES + EVENTS + ate[0];
      t.Check(e && tree.Is(e, tai.Concept("eating")) && tree.Is(e, tai.Concept("event")) && !tree.Is(e, tai.Concept("animal")), "an event is one of its doing, and of event");
      t.Check(!ate.empty() && tai.EventStr(ate[0]) == "The wolf ate the pig in the house; the meal; told by 2", "an event, as a line", ate.empty() ? "" : tai.EventStr(ate[0]));
      t.Check(all.size() == 2 && tai.EventStr(all[1]) == "Tom sang at the party; on Monday", "when what it was part of was", all.size() == 2 ? tai.EventStr(all[1]) : "");
      const std::string life = world.LifeStr();
      World w = world;
      world.Clear();
      world.LoadLife(life);
      t.Check(world.events == w.events, "events are kept with a life");
      tai.Forget();
    }
    tai.Forget();
    tree = dict;
    std::string many;
    for (int i = 0; i < 40; i++) { many += "a dog ran. a bird sang. "; }
    const auto kinds = [&]() { std::string o; for (const char* q : {"is a dog an animal?", "do birds fly?", "what is a dog?"}) { for (const std::string& r : tai.Reply(q)) { o += r + "|"; } } return o; };
    const std::string before = kinds();
    tai.Forget();
    tree = dict;
    tai.Reply(many);
    const std::string after = kinds();
    t.Check(before == after && tree.Text() == dict.Text(), "many ones met change nothing of their kinds", before + " / " + after + Differ(dict.Text(), tree.Text()));
    tai.Forget();
    tree = dict;
  }
  {  //the meanings of one word told apart by what's said with it, and what was spoken of before (TAI.h ANOTHER MEANING)
    const auto all = [&](const std::string& x) { std::string o; for (const std::string& m : tai.Meanings(x)) { o += Sep(o, "; ") + m; } return o; };
    const TypeTree dict = tree;
    const auto irregular = lex.irregular;
    const auto again = [&]() { tai.Forget(); tree = dict; lex.irregular = irregular; tai.looked.clear(); tai.curious = true; };
    const std::string bats = "bat: batting > hitting; bat: bat > animal; bat: bat > tool; bat: batting > fluttering; eye: eye > body part", said = "I bat the bat with the bat, without batting an eye.";
    const auto has = [&](const std::string& before) { again(); const std::string x = all(before + said); t.Check(x.ends_with(bats), "four bats: " + before + x); };
    has("");
    has("We were at a baseball game. ");
    has("There was a bat flying around my house. ");
    const auto count = std::ranges::count_if(world.ents, [&](const Entity& e) { return e.Kind() && !e.hidden && tree.Name(e.Kind()) == "bat"; });
    t.Check(count == 2, "the bat is the one spoken of, and the one it's done with another", std::to_string(count));
    again();
    t.Check(all("There was a bat flying around my house. The bat was old.").find("bat: bat > animal; old") != std::string::npos, "the bat: the one flying");
    again();
    t.Check(all("We were at a baseball game. The bat was old.").find("bat: bat > tool; old") != std::string::npos, "the bat: a game's");
    again();
    t.Check(all("I batted the ball with a bat. She did it without batting an eye.") == "bat: batting > hitting; ball: ball > thing; bat: bat > tool; do: doing > action; bat: batting > fluttering; eye: eye > body part", "batting an eye, after batting a ball");
    again();
    t.Check(all("A year is a period of time.").find("period: period > language mechanism") == std::string::npos, "a period of time isn't the mark");
    again();
    t.Check(all("She ended the sentence with a period.").find("period: period > language mechanism") != std::string::npos, "a sentence's period is the mark");
    again();
    tai.curious = false;
    tai.Define("blicking", "doing", "action.trans");  //a verb taught only by sentences expects what they showed
    tai.Synonym("blick", "blicking", "action.trans");
    tai.Understand("the cat blicked the apple. Mary blicked the bread. the dog blicked the food. John blicked the apple.");
    const std::string ex = tai.HeardWith("blicking");
    t.Check(ex.find("expects [animal, food]") != std::string::npos, "blicking expects what it was heard with", ex);
    again();
    tai.curious = false;
  }
  {  //words known broadly become more specific (TAI.h BECOMING MORE SPECIFIC): told, compared, by its page; taken back when it was misheard
    const TypeTree dict = tree;
    const auto irregular = lex.irregular;
    const auto after = [&](const std::string& x) { tai.Forget(); tree = dict; lex.irregular = irregular; tai.looked.clear(); tai.Reply(x); std::string o; for (const std::string& l : tai.Narrowings()) { o += Sep(o, "; ") + l; } return o; };
    const std::vector<std::pair<std::string, std::string>> want = {
      {"Crimson is a color.", "crimson: adjective > color (told)"},
      {"The color of the car is glorp.", "glorp: adjective > color (told)"},
      {"The color of the car is strange.", ""},
      {"The flump is glorper than the dog.", "glorp: adjective > relative (compared)"},
      {"Glorp means very big.", "glorp: scaled > size (told)"},
      {"The snib is glorper than the dog. Glorp means very big.", "glorp: relative > size (told)"},
      {"Big is a color.", ""},  //never across
      {"Is crimson a color?", ""},
      {"The color of the car is glorp. No, I meant the size of the car is glorp.", "glorp: scaled > size (told)"},
    };
    for (const auto& [x, w] : want) { const std::string g = after(x); t.Check(g == w, "more specific: " + x, g); }
    after("Glorp means not big. The dog is glorp.");
    t.Check(tai.Reply("Is the dog small?") == std::vector<std::string>{"Yes, the dog is small."}, "glorp is low on its scale");
    after("");
    tai.curious = true;
    tai.Reply("The dog is huge. The cat is tiny.");
    const auto on = [&](const std::string& w, const char* pole) { for (uint32_t n : tai.InBranch(w, "adjective")) { if (tree.Name(tree.nodes[n].parent) == "size" && tree.Flag(n, pole)) { return true; } } return false; };
    t.Check(on("huge", "high") && on("tiny", "low"), "huge is like large, tiny like small");
    tai.Reply("The rider was lazy.");
    const std::vector<uint32_t> lazy = tai.InBranch("lazy", "adjective");
    t.Check(!lazy.empty() && tree.nodes[lazy[0]].parent == CORE(adjective), "lazy: slow of a river, not of a rider: only an adjective");
    tai.curious = false;
    tai.Forget();
    tree = dict;
    lex.irregular = irregular;
  }
  {  //worlds inside the world (World.h WORLDS): what each believes, nested; where things are; imagining leaves the mind as it was
    tai.Forget();
    tai.curious = true;
    tai.Reply("Mary and Anne were in the room. Mary put the marble in the basket. Mary left. Anne moved the marble into the box.");
    std::string w = tai.Where("the marble"), wm = tai.Where("the marble", {"Mary"}), wam = tai.Where("the marble", {"Anne", "Mary"});
    std::vector<std::string> mb = tai.Believes({"Mary"});
    bool basket = IsIn("The marble is in the basket.", mb) && std::ranges::none_of(mb, [](const std::string& x) { return x.find("box") != std::string::npos; });
    std::string bs;
    for (const std::string& x : mb) { bs += x + " | "; }
    t.Check(w == "in the box" && wm == "in the basket" && wam == "in the basket" && basket, "Where, Believes: a false belief, and Anne knows Mary's", w + " / " + wm + " / " + wam + " / " + bs);
    std::string life = tai.LifeStr();  //views are worked out from what's kept: the same after waking
    tai.Forget();
    tai.LoadLife(life);
    t.Check(tai.Where("the marble", {"Mary"}) == "in the basket" && tai.Where("the marble") == "in the box", "what someone believes is the same after the life is read back", tai.Where("the marble", {"Mary"}));
    tai.Reply("if a bird has wings, it can fly. Tweety is a bird.");
    std::string a = tai.Imagine("Tweety had wings", "could Tweety fly?");
    tai.Reply("suppose that Tweety had wings.");  //kept for what's asked next: imagined directly, nothing heard
    Reading rq = ::Read(Tokenize("could Tweety fly?"), false, false);
    World w0 = world;
    TypeTree t0 = tree;
    uint32_t ia = rq.full ? world.Imagine(world.supposed, CanonTerm(rq.terms[0])) : 0;
    Speaker sp;
    bool ok;
    std::string ias = ia ? sp.Say(ia, ok) : "";
    std::string diff;
#define DIFF(x) if (!(world.x == w0.x)) { diff += " " #x; }
    DIFF(ents) DIFF(facts) DIFF(kinds) DIFF(lines) DIFF(hyps) DIFF(guesses) DIFF(supposed)
#undef DIFF
    if (!(tree == t0)) { diff += " tree"; }
    world.supposed.clear();
    std::vector<std::string> b = tai.Reply("can Tweety fly?");
    t.Check(a == "Yes, Tweety could fly." && b.size() >= 1 && b[0] == "I do not know.", "Imagine: answered inside the supposition, then it's gone", a + " | " + (b.empty() ? "" : b[0]));
    t.Check(diff.empty() && ias == "Yes, Tweety could fly.", "imagining undoes all it did (the mind's own operations, no copy)", ias + " differs:" + diff);
    tai.Forget();  //presence (World.h PRESENCE): what passes between people by where they are
    tai.Reply("the kitchen is in the house. the bedroom is in the house. Mary is in the kitchen. Anne is in the bedroom. John is beside Mary.");
    std::string ma = tai.Senses("Mary", "Anne"), mj = tai.Senses("Mary", "John");
    t.Check(ma == "hear" && mj == "see hear touch reach", "Senses: two rooms of one house hear, beside is within reach", ma + " / " + mj);
    tai.Forget();  //reasoning as they would: what they hold and what we know of kinds (birds fly teaches the dictionary: put back after)
    TypeTree t1 = tree;
    tai.Reply("birds fly. penguins do not fly. Mary is here. Tweety is a bird. Mary left. Tweety is a penguin.");
    std::string th = tai.Thinks({"Mary"}, "Tweety flies");
    t.Check(th == "Mary thinks Tweety probably flies.", "Thinks: a conclusion drawn from a false belief", th);
    tree = t1;
    tai.Forget();  //expectations worked out from their view: Mary left before the wolf ate, Anne saw it
    tai.Reply("Mary and Anne are here. the wolf was hungry. Mary left. the wolf ate.");
    std::vector<std::string> em = tai.Expects({"Mary"}), ea = tai.Expects({"Anne"});
    t.Check(em.size() == 1 && em[0].starts_with("Mary thinks the wolf will probably eat.") && ea.empty(), "Expects: what they'd foresee from what they hold", (em.empty() ? "" : em[0]) + " / " + std::to_string(ea.size()));
    tai.Forget();  //what someone knows (World.h KNOWLEDGE PROFILES): told of them, of their kind, a special field not by default
    tai.Reply("Mary knows nothing about birds. John is a mathematician.");
    bool kb = tai.KnowsAbout("Mary", "bird"), kw = tai.KnowsAbout("Mary", "dog"), jm = tai.KnowsAbout("John", "math"), mm = tai.KnowsAbout("Mary", "math"), km = tai.KnowsAbout("mathematician", "math");
    t.Check(!kb && kw && jm && !mm && km, "KnowsAbout: classes in or out, by kind", std::to_string(kb) + std::to_string(kw) + std::to_string(jm) + std::to_string(mm) + std::to_string(km));
    tai.Forget();  //kinds sharing what their parent doesn't make one (World.h ABSTRACTION); the dictionary put back after
    {
      TypeTree t2 = tree;
      bool cu = tai.curious;
      tai.curious = false;  //as told, not as their pages place them
      tai.Reply("a sparrow is a bird. a robin is a bird. a crow is a bird. a penguin is a bird. sparrows fly. sparrows sing. robins fly. robins sing. crows fly. crows sing. penguins swim.");
      std::vector<std::string> un = tai.Unnamed();
      t.Check(un.size() == 1 && un[0] == "unnamed bird 1: sparrow, robin, crow; flying, singing", "Unnamed: a kind made of kinds sharing features", un.empty() ? "" : un[0]);
      std::vector<std::string> qs = tai.Questions();
      bool asked = IsIn(std::string("What do you call birds that fly and sing?"), qs);
      tai.Reply("songbirds. a finch is a bird. finches sing.");
      std::vector<std::string> lk = tai.LikelyKinds("finch");
      t.Check(asked && tai.Unnamed().empty() && lk.size() == 1 && lk[0] == "songbird (0.5)", "a made kind asked its name, named by a bare answer; LikelyKinds by some of its features", (asked ? "asked " : "not asked ") + (lk.empty() ? "" : lk[0]));
      tai.Reply("a duck is a bird. ducks fly. ducks swim. a gull is a bird. gulls fly.");
      std::vector<std::string> lg = tai.LikelyKinds("gull"), lf = tai.LikelyKinds("finch");
      t.Check(lg.size() == 1 && lg[0] == "songbird (0.5)" && lf.size() == 1 && lf[0] == "songbird (0.56)", "LikelyKinds: features weighed by how telling they are", (lg.empty() ? "" : lg[0]) + " / " + (lf.empty() ? "" : lf[0]));
      tai.Reply("a bat is an animal. bats fly. a moth is an animal. moths fly.");
      std::vector<std::string> pr = tai.Properties();
      lg = tai.LikelyKinds("gull");
      std::string got;
      for (const std::string& x : pr) { got += x + " | "; }
      got += lg.empty() ? "" : lg[0];
      t.Check(got == "property 1: flying; bat, songbird, duck, gull, moth | property 2: singing; songbird, finch | songbird (0.46)", "Properties: what kinds have in common anywhere; every kind with it counted", got);
      tai.Forget();
      tree = t2;
      tai.Reply("dogs bark. most foxes bark. seals bark. cats do not bark. things that bark are barkers.");
      pr = tai.Properties();
      t.Check(pr.size() == 1 && pr[0] == "barker: barking; dog, cat 0..0, fox 0.5..1, seal", "Properties: links with their shares (most, none), named by a word (FEATURES)", pr.empty() ? "" : pr[0]);
      tai.Forget();  //what it was told goes before the dictionary is put back: its referents' kinds are in this one
      tree = t2;
      tai.curious = cu;
    }
    {  //words are in languages; concepts are keys (Tree.h LANGUAGES); the dictionary put back after
      TypeTree t2 = tree;
      //bool w1 = tai.Word("chien", "dog", "fr") && tai.Word("chat", "cat", "fr");  //(French words are the dictionary's now: German here)
      bool w1 = tai.Word("hund", "dog", "de") && tai.Word("katze", "cat", "de");
      std::string ws = tai.Words("dog"), cf = tai.Called("cat", "de"), ce = tai.Called("cat", "en");
      std::vector<std::string> rd{tai.Translate("the hund barks")};
      bool unknown = rd[0].find("hund*") != std::string::npos;  //not an English word
      TypeTree tx{}, tb{};
      bool text = tx.FromText(tree.Text()) && tx.WordFor(tx.Find("dog", tai.err), tx.LangOf("de")) && tx.Spell(tx.WordFor(tx.Find("dog", tai.err), tx.LangOf("de"))) == "hund";
      bool bin = tb.FromBytes(tree.Bytes()) && tb.Spell(tb.WordFor(tb.Find("cat", tai.err), tb.LangOf("de"))) == "katze";
      bool lang = tai.Language("de") && tai.Language() == "de" && lex.grammar == "en";  //no grammar for it (Data/lang/de): English's stays
      bool fr = tai.Language("fr") && lex.grammar == "fr" && lex.RoleWord("negation") == "ne";  //French's is loaded (Lexicon::LoadLanguage)
      tai.Language("en");
      bool en = lex.grammar == "en" && lex.RoleWord("negation") == "not" && tai.Translate("the dog did not run") == "PAST(not(run(the(dog))))";
      t.Check(w1 && ws == "dog (en), chien (fr), mutt (en), hund (de)" && cf == "katze" && ce == "cat" && unknown && text && bin && lang && fr && en,
              "Word / Words / Called / Language: words of other languages for the same concepts; read only in the language read; kept in both forms; a language's grammar loaded with it",
              ws + " / " + cf + " / " + (rd.empty() ? "" : rd[0]) + " / " + std::to_string(text) + std::to_string(bin) + std::to_string(lang) + std::to_string(fr) + std::to_string(en));
      tree = t2;
    }
    {  //Constructions (Construct.h): one of any language added as data, read, said, inflected and taken away with the language
      tai.Forget();
      size_t had = tai.Constructions().size();
      std::vector<std::string> bad = {"statement [s: thing] *zim", "nothing: *zim = dog", "statement: [s: thing] zim = love(s, s)", "statement: [s: thing] *zim = zorpish(s)", "idiom statement: [s: thing] *zorp the road = leaving(s)"};
      bool none = true;
      for (const std::string& b : bad) { none = none && !tai.Construct(b) && !tai.err.empty(); }
      bool ok = tai.Construct("statement: [s: thing] *zim gorp [o: thing] = loving(s, o)") && tai.Construct("statement: it *glim to [v: action] = can(v(_))   (whole, read)") &&
                tai.Construct("idiom statement: [s: thing] *hit the road = leaving(s)   (read)") && tai.Constructions().size() == had + 3;
      std::vector<std::string> got, want = {"PAST(love(the(dog), the(cat)))", "PRESENT(love(PLURAL(dog), the(cat)))", "PRESENT(not(can(swim(_))))", "PAST(leave(John*))", "PAST(hit(John*, a(road)))", "QUESTION(PRESENT(love(the(dog), the(cat))))"};
      for (const char* x : {"the dog zimmed gorp the cat", "dogs zim gorp the cat", "it does not glim to swim", "John hit the road", "John hit a road", "does the dog zim gorp the cat"}) { tai.Forget(); got.push_back(tai.Translate(x)); }
      tai.Forget();
      std::string said = tai.Paraphrase("the dog loved the cat"), other = tai.Translate("John glims to swim"), all;
      tai.Language("fr");
      tai.Language("en");
      bool gone = tai.Constructions().size() == had;
      tai.Forget();
      for (const std::string& x : got) { all += x + " | "; }
      t.Check(none && ok && gone && got == want && said == "The dog zimmed gorp the cat." && other.find("swim(John") == std::string::npos, "Construct: a form paired with a meaning, read and said",
              std::to_string(none) + std::to_string(ok) + std::to_string(gone) + " " + all + said + " | " + other);
    }
    {  //Forms of words (Forms.h): an ending, words of their own ending, a change inside, an irregular, a feature that matters and one that doesn't
      Forms f;
      auto seen = [&](uint32_t w, const char* form, const char* num, const char* det) { f.seen.push_back({w, form, {{"num", num}, {"det", det}}}); };
      const std::vector<std::pair<const char*, const char*>> ps = {{"dog", "dogs"}, {"cat", "cats"}, {"boy", "boys"}, {"girl", "girls"}, {"tree", "trees"}, {"box", "boxes"}, {"fox", "foxes"}, {"child", "children"}};
      uint32_t w = 1;
      for (auto& [one, many] : ps) { seen(w, one, "", w % 2 ? "the" : "a"); seen(w, many, "PLURAL", w % 2 ? "a" : "the"); w++; }
      seen(w, "tax", "", "the");
      seen(w + 1, "house", "", "the");
      f.Fit({"num", "det"});
      Forms::Cell many = f.CellOf({{"num", "PLURAL"}, {"det", "the"}});
      std::string got = std::to_string(f.feats.size()) + " " + f.Form(w, many) + " " + f.Form(w + 1, many) + " " + f.Form(8, many);
      Forms r;
      auto verb = [&](uint32_t w, const char* form, const char* tense) { r.seen.push_back({w, form, {{"tense", tense}}}); };
      verb(1, "kataba", "PAST"); verb(1, "yaktubu", "PRESENT"); verb(2, "daraša", "PAST"); verb(2, "yadrušu", "PRESENT"); verb(3, "rakada", "PAST"); verb(3, "yarkudu", "PRESENT"); verb(4, "nazala", "PAST"); verb(5, "yaskunu", "PRESENT");
      r.Fit({"tense"});
      got += " " + r.Form(4, {"PRESENT"}) + " " + r.Form(5, {"PAST"}) + " " + std::to_string(r.Could(4, "yanzulu", {{"tense", "?"}})) + std::to_string(r.Could(4, "yanzulu", {{"tense", "PAST"}}));
      t.Check(got == "1 taxes houses children yanzulu sakana 10", "Forms: words changed at their ends and inside, by what matters", got);
    }
    {  //When a word is used, told in words (Tai::Tell, Learn.h USES), however it's put; what's no rule isn't taken
      tai.Forget();
      auto& l = tai.learned["tak"];
      std::string got;
      for (const char* x : {"laquelle is used for feminine nouns", "lesquels is the plural of lequel", "the feminine plural of lequel is lesquelles", "beau becomes bel before a vowel sound", "bel is used before a vowel", "qui is used for people after a preposition",
                            "que is used for the object", "lequel is used for things", "qui does not change", "the dog sleeps", "bel is used before a dog house"}) {
        size_t n = l.uses.size(), m = l.fixed.size();
        bool ok = tai.Tell("tak", x);
        got += ok ? "" : "-";
        if (l.uses.size() > n) { const Learned::Use& u = l.uses.back(); got += u.word + (u.base.empty() ? "" : "<" + u.base); for (auto& [k, v] : u.when) { got += " " + v; } got += u.part.empty() ? "" : " " + u.part; }
        if (l.fixed.size() > m) { got += "fixed " + *l.fixed.begin(); }
        got += "|";
      }
      t.Check(got == "laquelle feminine|lesquels<lequel many|lesquelles<lequel feminine many|bel<beau vowel|bel vowel|qui person P|que O|lequel thing|fixed qui|-|-|", "Tell: when a word is used", got);
      tai.learned.erase("tak");
    }
    {  //Kinds of words told of (Learn.h KINDS OF WORDS), and words and letters English has too, meant as names (Mentioned)
      tai.Forget();
      std::string got;
      for (const char* x : {"adjectives agree with the noun", "verbs agree with the subject", "articles do not change", "nouns that end in a are feminine", "the plural ends in s", "the feminine of adjectives ends in -a",
                            "plural adjectives end in i", "the past ends in ed", "nouns end in n in the plural", "g becomes ge before a", "qui means whom after a preposition", "que means that for the object", "qui acts like who",
                            "no means not", "sin means without", "adjectives agree with the dog", "nouns that end in a are big"}) {
        Learned& l = tai.learned["tak"];
        size_t e = l.toldEnds.size(), n = l.nounEnds.size(), u = l.uses.size(), a = l.agree.size(), f = l.still.size(), g = l.spells.size(), m = l.marks.size(), w = l.lessons.size();
        bool ok = tai.Tell("tak", x);
        if (!ok) { got += "-"; }
        if (l.toldEnds.size() > e) { const auto& k = l.toldEnds.back(); got += k.cls + " " + k.value + " -" + k.end; }
        if (l.nounEnds.size() > n) { got += "-" + l.nounEnds.begin()->first + " " + l.nounEnds.begin()->second; }
        if (l.uses.size() > u) { const auto& k = l.uses.back(); got += k.word + (k.when.contains("is") ? " " + k.when.at("is") : "") + " " + k.part; }
        if (l.agree.size() > a) { got += "agree"; }
        if (l.still.size() > f) { got += "still " + *l.still.begin(); }
        if (l.spells.size() > g) { const auto& k = l.spells.back(); got += k.from + ">" + k.to + "/" + k.before; }
        if (l.marks.size() > m) { got += l.marks.back().word + " " + l.marks.back().what; }
        if (l.lessons.size() > w) { got += l.lessons.back().form + "=" + TermStr(l.lessons.back().term); }
        got += "|";
      }
      t.Check(got == "agree|agree|still determiner|-a feminine|kind PLURAL -s|quality feminine -a|quality PLURAL -i|verb PAST -ed|kind PLURAL -n|g>ge/a|qui person P|que O|qui person S|no not|sin=without|-|-|", "Tell: rules of kinds of words; words mentioned", got);
      tai.learned.erase("tak");
      std::vector<std::pair<std::string, std::string>> tests;  //which noun a clause goes with is told by its words: laquelle of a garden costs more
      tai.ShowLessons("tak", dir + "/learn/regles.txt", &tests);
      float right = 0, wrong = 0;
      Learned& l = tai.learned["tak"];
      l.Understand("le jardin dans lequel le chat dort est petit", &right);
      l.Understand("le jardin dans laquelle le chat dort est petit", &wrong);
      t.Check(right > 0 && wrong > right + 2, "Learned: a relative clause's words by its noun, read", std::to_string(right) + " " + std::to_string(wrong));
      tai.learned.erase("tak");
    }
    {  //A small decision learned (Choice.h): by what it goes, never by a word where a kind of word does, and how sure it is
      Choice c;
      for (int i = 0; i < 6; i++) { c.seen.push_back({{{"bpro", "pro"}, {"wb", std::to_string(i % 3)}}, "<"}); c.seen.push_back({{{"bpro", "long"}, {"wb", std::to_string(10 + i)}}, ">"}); }
      c.Fit();
      std::vector<std::string> l;
      c.Lines(l, "O|V");
      std::string got = c.Most(Feats{{"bpro", "pro"}, {"wb", "77"}}) + c.Most(Feats{{"bpro", "long"}, {"wb", "1"}}) + " " + std::to_string(l.size()) + (c.P(Feats{{"bpro", "pro"}}, "<") > 0.9f ? " sure" : " unsure");
      t.Check(got == "<> 2 sure", "Choice: pronouns before, the rest after", got);
    }
    {  //Words first, then sentences of them; a set phrase (SET PHRASES) read word by word, and what that usually means, its parts free
      tai.Forget();
      bool ok = true;
      for (auto [f, e] : std::vector<std::pair<const char*, const char*>>{{"bo", "dog"}, {"mu", "cat"}, {"ha", "man"}, {"dom", "house"}, {"zi", "to see"}, {"ten", "to have"}, {"ga", "to sleep"}, {"il", "it"}, {"ye", "there"}, {"wun", "a"}, {"ni", "not"}, {"ta", "in"},
             {"bo ga", "the dog sleeps"}, {"mu ga", "the cat sleeps"}, {"bo zi mu", "the dog sees the cat"}, {"ha zi bo", "the man sees the dog"}, {"ha ten wun bo", "the man has a dog"}, {"il ten wun mu", "it has a cat"}, {"bo ni ga", "the dog does not sleep"},
             {"ha ni zi mu", "the man does not see the cat"}, {"il ten wun bo ye", "there is a dog"}, {"il ten wun mu ye", "there is a cat"}}) { ok = tai.Teach("sik", f, e) && ok; }
      auto say = [&](const char* e) { return tai.SayLearned("sik", tai.Meaning(e)); };
      auto read = [&](const char* f, const char* e) { return tai.ReadLearned("sik", f) == tai.Meaning(e); };
      std::string lit = TermStr(tai.learned["sik"].Literal("il ten wun ha ye"));
      auto ls = tai.Learnt("sik");
      int kept = std::ranges::count_if(ls, [](const std::string& x) { return x.starts_with("phrase: "); });
      std::string got = say("there is a man") + " | " + say("there is a house") + " | " + std::to_string(read("il ten wun ha ye", "there is a man")) + std::to_string(read("ha ten wun mu", "the man has a cat")) + std::to_string(kept) + " | " + lit;
      t.Check(ok && got == "il ten wun ha ye | il ten wun dom ye | 111 | there(PRESENT(having(it, a(man))))", "Set phrases: read by their words, linked to what they usually mean", got);
    }
    {  //A language learned by being shown it (Learn.h): doubt, a word with two meanings and one meaning with two words, a word it lacks
      tai.Forget();
      auto teach = [&](std::vector<std::pair<const char*, const char*>> ls) { bool ok = true; for (auto& [f, e] : ls) { ok = tai.Teach("tik", f, e) && ok; } return ok; };
      auto say = [&](const char* e) { std::string s; for (const std::string& x : tai.TranslateTo(e, "tik")) { s += x; } return s; };
      auto read = [&](const char* f) { tai.Language("tik"); std::string s; for (const std::string& x : tai.TranslateTo(f, "en")) { s += Sep(s) + x; } tai.Language("en"); return s; };
      bool ok = teach({{"bo ga", "the dog sleeps"}});
      std::vector<std::string> l = tai.Learnt("tik");
      bool doubt = std::ranges::any_of(l, [](const std::string& x) { return x.starts_with("bo =") && x.ends_with("?"); });
      ok = ok && teach({{"bo ri", "the dog runs"}, {"mu ga", "the cat sleeps"}, {"mu ri", "the cat runs"}});
      l = tai.Learnt("tik");
      bool sure = IsIn("bo = dog", l) && IsIn("ga = sleeping", l);
      ok = ok && teach({{"bo zi mu", "the dog sees the cat"}, {"mu zi bo", "the cat sees the dog"}, {"ha ri", "the man runs"}, {"ha ga", "the man sleeps"}, {"ke ri", "the man runs"}, {"ke ga", "the man sleeps"},
                        {"ke zi bo", "the man sees the dog"}, {"bo zi ha", "the dog sees the man"}});
      std::string two = read("ke ri. ha zi mu."), s1 = say("the cat sees the dog"), s2 = say("the house runs"), s3 = read("bo zi zog"), s4 = read("ri ri ri"), s5 = say("John sees the dog");
      bool fr = !tai.Teach("fr", "le chien", "the dog") && !tai.Teach("tik", "bo", "dog the of the");
      t.Check(ok && doubt && sure && fr && two == "The man runs. The man sees the cat." && s1 == "mu zi bo" && s2 == "house* ri" && s3 == "The dog sees the zog." && s4 == "ri ri ri" && s5 == "John zi bo",
              "Teach / Learnt / TranslateTo: a language learned by being shown it", std::to_string(ok) + std::to_string(doubt) + std::to_string(sure) + std::to_string(fr) + " | " + two + " | " + s1 + " | " + s2 + " | " + s3 + " | " + s4 + " | " + s5);
      tai.learned.clear();
      tai.Forget();
    }
  {  //a program in another language, what its instructions are (TAI.h TranslateCode, ListCode)
    const Program p = tai.ReadCode("Python", "def half(n): return n // 2\nprint(half(-7))\n");
    const CodeInAnother c = tai.TranslateCode(p, "C"), none = tai.TranslateCode(p, "HTML"), no = tai.TranslateCode(tai.ReadCode("JavaScript", "class A { }\nconsole.log(new A())"), "C");
    t.Check(tai.RunCode(tai.ReadCode("C", c.text)).out == "-4\n" && none.text.empty() && !none.why.empty() && no.text.empty() && !no.why.empty(), "TranslateCode: a program said in another language, or why not", c.text + c.why);
    t.Check(tai.ListCode(p).find("half(n):") != std::string::npos && !tai.ListCode(tai.ReadCode("C", "int main(void) { return 0; }")).empty() && tai.ListCode(tai.ReadCode("Python", "x =")).empty(), "ListCode", tai.ListCode(p));
  }
  {  //computer languages (TAI.h LanguageFacts, LanguageFor)
      std::string got;
      for (auto& [k, v] : tai.LanguageFacts("Python")) { got += k + ": " + v + "; "; }
      const auto cpp = tai.LanguageFacts("C++");  //had from C
      bool had = std::ranges::find(cpp, std::pair<std::string, std::string>{"block marking", "brackets"}) != cpp.end();
      for (const std::string& l : tai.LanguageFor("describing web pages")) { got += l; }
      t.Check(had && got.find("block marking: indentation; ") != std::string::npos && got.ends_with("; HTML") && tai.LanguageFacts("dog").empty() && tai.LanguageFor("eating fish").empty(),
              "LanguageFacts / LanguageFor: how a computer language is built, and which is for what", got);
    }
    {  //a language taught in conversation (TAI.h TAUGHT IN WORDS): told, asked about, and asking (Learn.h ASKING)
      tai.Forget();
      std::string got;
      for (const char* x : {"Zop is a language.", "In Zop kato dor means the dog sleeps.", "In Zop kato rin means the dog runs.", "In Zop omo dor means the man sleeps.", "In Zop the plural of omo is omini.",
                            "How do you say the men sleep in Zop?", "What does omo rin mean in Zop?", "How do you say the house sleeps in Zop?"}) { for (const std::string& r : tai.Reply(x)) { got += r + " | "; } }
      std::string q = tai.AskLesson("zop");
      bool asks = q.starts_with("How do you say \"") && q.ends_with("\" in Zop?");
      size_t n = tai.learned["zop"].lessons.size();
      tai.Reply("kato rina");  //the answer: a lesson
      bool kept = tai.learned["zop"].lessons.size() == n + 1 && tai.askedOf.empty() && !tai.Tell("zop", "the dog sleeps") && !tai.Tell("fr", "the verb comes after the object");
      t.Check(got == "omini dor | The man runs. | I do not know. | " && asks && kept, "Tell / Reply / AskLesson: a language taught in conversation", got + q + std::to_string(kept));
      tai.learned.clear();
      tai.Forget();
    }
    {  //a conversation in French: read in its grammar, answered in it, vous to a stranger (TAI.h TRANSLATING, World.h ACQUAINTANCE)
      tai.Forget();
      tai.Language("fr");
      std::vector<std::string> a = tai.Reply("le chien a mangé la pomme. est-ce que le chien a mangé la pomme?");
      std::vector<std::string> b = tai.Reply("le le le.");
      tai.Language("en");
      tai.Forget();
      t.Check(a == std::vector<std::string>{"Oui, le chien a mangé la pomme."} && b == std::vector<std::string>{"Je ne vous comprends pas."},
              "a conversation in French is answered in French", (a.empty() ? "" : a[0]) + " | " + (b.empty() ? "" : b[0]));
      //An unknown French word is learned from its glossary (TAI.h GLOSSARY), in any form; one in no glossary isn't
      TypeTree t3 = tree;
      bool none = !tai.KnownWord("wolves") || !tai.InBranch("wolf", "noun").empty();
      tai.Language("fr");
      uint32_t wolf = tai.LookUp("loups"), hunt = tai.LookUp("chassait"), no = tai.LookUp("zorpait");
      bool known = tai.KnownWord("loups") && tai.KnownWord("chassait");
      tai.Language("en");
      t.Check(none && wolf && tree.Called(wolf, 0) == "wolf" && hunt && !no && known, "LookUp reads French words from their glossary",
              std::to_string(wolf) + " " + std::to_string(hunt) + " " + std::to_string(no) + " " + std::to_string(known));
      //The forms built on others (Lexicon.h BUILT FORMS), and what a kind's plural means (InGeneral)
      tai.Forget();
      tai.Language("fr");
      std::vector<std::string> fs = {lex.FormOf("manger", "IMPERFECT/3"), lex.FormOf("courir", "IMPERFECT/1p"), lex.FormOf("être", "IMPERFECT/3"), lex.FormOf("aller", "IMPERATIVE"), lex.FormOf("voir", "PARTICIPLE/fp")};
      std::string got, dogs = tai.Translate("les chiens aboient");
      for (const std::string& x : fs) { got += x + " "; }
      tai.Language("en");
      tai.Forget();
      //Modals by another's form, obligation, and agreement with who's talking (Lexicon.h ModalForm, Parser.h OBLIGATION, HearSex)
      tai.Language("fr");
      std::string cond = lex.FormOf("manger", "CONDITIONAL/3") + " " + lex.FormOf("pouvoir", "CONDITIONAL/1p") + " " + lex.FormOf("voir", "CONDITIONAL/3p");
      tai.Translate("je suis fatiguée");
      char sex = tai.SexOfTalk(false);
      tai.Language("en");
      tai.Forget();
      t.Check(cond == "mangerait pourrions verraient" && sex == 'f', "French conditional; agreement tells the speaker's sex", cond + " " + std::string(1, sex ? sex : '0'));
      t.Check(got == "mangeait courions était va vues " && dogs == "PRESENT(aboyer(le(PLURAL(chien))))" , "French forms built on other forms", got + "/ " + dogs);
      tree = t3;
    }
    {  //this before a word that may be its noun goes with it (Parser.h POINT_PEN): bear is an animal and a verb
      TypeTree t3 = tree;
      tai.Forget();
      const bool bear = tai.LookUp("bear");
      const std::string a = tai.Translate("the boy helped this bear"), b = tai.Translate("the boy helped him bear it");
      t.Check(bear && a == "PAST(help(the(boy), this(bear)))" && b == "PAST(help(the(boy), him, bear(him, it)))", "helped this bear: a thing, not what this did", a + " | " + b);
      tree = t3;
    }
    tai.Forget();
    tai.Forget();  //goals every animal has (World.h KIND GOALS)
    std::vector<std::string> wd = tai.Wants("dog");
    t.Check(wd.size() == 2 && wd[0] == "A dog wants to live." && wd[1] == "A dog does not want to be hungry or thirsty or tired or cold or wet.", "Wants: a kind's standing goals", wd.empty() ? "" : wd[0] + " | " + wd.back());
    tai.curious = false;
    tai.Forget();
  }
  {  //thoughts drawn from a misreading dropped, by what they rest on (World::Grounds); the rest kept (CORRECTIONS)
    tai.Forget();
    tai.Reply("[Mary] a man gave me a gift.");
    tai.Run(1);
    tai.Reply("[Mary] he was tall.");
    tai.Run(1);
    tai.Reply("[Mary] when I said he was tall I meant he was kind.");
    bool why = false, tall = false;
    for (const std::string& x : tai.thoughts) { why |= x == "Why did the man give you the gift?"; tall |= x.find("tall") != std::string::npos; }
    std::string ts;
    for (const std::string& x : tai.thoughts) { ts += x + " | "; }
    t.Check(why && !tall, "a correction drops the thoughts resting on what was misread, keeps the rest", ts);
    tai.Forget();
  }
  {  //what went on with what is kept with a life (World.h LENGTHS)
    tai.Forget();
    tai.Reply("John ate while Mary slept. Mary slept before Tom left.");
    const std::string l = tai.LifeStr();
    tai.Forget();
    tai.LoadLife(l);
    const std::vector<std::string> a = tai.Reply("Did John eat before Tom left?");
    t.Check(a.size() == 1 && a[0].starts_with("Yes"), "when things were is remembered", a.empty() ? "" : a[0]);
    tai.Forget();
  }
  {  //a mind's life and thoughts written and read back (Tai::LifeStr): a story told again kept once, all of it the same
    tai.Forget();
    std::string p = "once upon a time there was a dog. the dog built a house. a cat came to the house. ";
    tai.Reply("[Mary] I will tell you a story called the dog and the cat. " + p);
    tai.Reply("[John] " + p + "the cat was hungry.");
    std::string l = tai.LifeStr();
    tai.Forget();
    tai.LoadLife(l);
    std::string l2 = tai.LifeStr();
    std::vector<std::string> a = tai.Reply("tell me the story called the dog and the cat.");
    const auto timeless = [](std::string s) { const size_t e = s.find('\n'), at = s.rfind('\t', e); return at < e ? s.erase(at, e - at) : s; };  //its first line ends with when it was written: a second may have gone by
    t.Check(timeless(l2) == timeless(l), "a mind's life is kept and read back whole", l + "\n---\n" + l2);
    t.Check(a.size() == 1 && a[0] == "There was a dog once upon a time. The dog built a house. A cat came to the house. The cat was hungry.", "a story told twice is one story, by its title", a.empty() ? "" : a[0]);
    tai.Forget();
  }
  {  //someone met before is no stranger (World.h ACQUAINTANCE: register, heardfrom kept in life.txt)
    tai.Forget();
    tai.Reply("[Mary] whom do you like? please sit.");
    bool before = tai.Acquainted();
    std::string l = tai.LifeStr();
    tai.Forget();
    bool forgot = tai.Acquainted();
    tai.LoadLife(l);
    tai.Reply("[Mary] the dog ran.");
    t.Check(before && !forgot && tai.Acquainted() && tai.ListenerRegister() == "formal", "who it has met is kept with its life", tai.ListenerRegister());
    tai.Forget();
  }
  {  //its life written and read back (World.h LIFE): the same again, and what it was told still known
    tai.Forget();
    tai.Reply("once upon a time there was a dog. the dog built a house. a cat came to the house. the cat was hungry.");
    std::string l = world.LifeStr();
    world.Clear();
    world.LoadLife(l);
    std::string l2 = world.LifeStr();
    if (l2 != l) { l = l2; world.Clear(); world.LoadLife(l); l2 = world.LifeStr(); }  //the time's in it: a second may have passed between
    std::vector<std::string> a = tai.Reply("did the dog build a house?");
    std::vector<std::string> b = tai.Reply("do you remember the story about the cat?");
    t.Check(l2 == l, "life is kept and read back", l + "\n---\n" + l2);
    t.Check(a.size() == 1 && a[0] == "Yes, the dog built a house." && b.size() == 1 && b[0] == "Yes, you told me the story.", "a life read back is remembered", (a.empty() ? "" : a[0]) + " | " + (b.empty() ? "" : b[0]));
    tai.Forget();
  }
  std::vector<Reading> rs = tai.Understand("We played baseball. The bat flew.");
  uint32_t bat = 0;
  for (uint32_t s : rs.size() == 2 ? rs[1].senses : std::vector<uint32_t>{}) { if (tree.Spell(s) == "bat") { bat = tai.ConceptOf(s); } }
  t.Check(rs.size() == 2 && rs[1].full && rs[1].text == "PAST(fly(the(bat)))" && bat == tai.Concept("bat@tool"), "Understand: readings per sentence, with the sense each word got");
  t.Check(tai.Live(tai.Concept("baseball")) > 0.9f && tai.Events().size() == 2, "context: Live, Events");
  t.Check(!tai.Concept("bat") && tai.err.find("ambiguous") != std::string::npos && tai.Concept("#" + std::to_string(bat)) == bat, "ambiguous refs fail with a reason; #id works", tai.err);
  t.Check(tai.Describe(tai.Sense("bat@tool")).starts_with("bat > tool > thing") && tai.IsA("dog", "animal") && tai.IsA(tai.Concept("dog"), tai.Concept("thing")), "Describe, IsA");

  tai.ResetContext();
  tai.Notice({tai.Concept("cave")});
  rs = tai.Understand("The bat flew.");
  t.Check(!rs.empty() && std::ranges::any_of(rs[0].senses, [&](uint32_t s) { return tai.ConceptOf(s) == tai.Concept("bat@animal"); }), "Notice: a perceived cave makes the bat the animal");
  tai.ResetContext();
  tai.Understand("We played baseball.");
  tai.Wait(10 * 3600);
  t.Check(tai.Live(tai.Concept("baseball")) == 0, "Wait: 10 hours on, the game is gone from context");

  t.Check(tai.Define("zib", "dog", "thing") && tai.Synonym("zibby", "zib", "thing") && tai.IsA("zibby", "animal") && tai.Revoke("zib") && tai.Concept("zibby") &&
          tai.Revoke("zibby") && !tai.Concept("zib"), "Define, Synonym, Revoke", tai.err);
  t.Check(!tai.SetProp("baseball", "lasts 1h..10h") && tai.err.find("within") != std::string::npos && tai.SetProp("baseball", "lasts 1h..2h..3h"),
          "a derived concept can only narrow: baseball can't outlast a game (4h)", tai.err);
  t.Check(tai.Observe("girlfriend", "size", "2.3m") && tai.GetProp("person", "size")->hi == 2.3 && tai.GetProp("girlfriend", "size")->seen == 1,
          "a sighting outside the range widens the ancestors that hold it", tai.err);
  t.Check(tai.SetRange(tai.Concept("cat"), "size", 0.2, 0.8, 0, 'l') && tree.PropsStr(tai.Concept("cat")).find("size 20cm..40cm..80cm") != std::string::npos &&
          !tai.SetRange(tai.Concept("cat"), "size", 0.2, 0.8, 0.9), "SetRange in base units", tree.PropsStr(tai.Concept("cat")));
  tai.ResetContext();
  double before = tai.GetProp("baseball", "lasts")->typ;
  tai.Understand("We played baseball for three hours.", true);
  t.Check(tai.GetProp("baseball", "lasts")->seen == 1 && tai.GetProp("baseball", "lasts")->typ > before, "learn: a said duration teaches the tree");
  {
    std::vector<std::pair<std::string, double>> good = {{"four hundred and nineteen", 419}, {"four hundred and nineteen thousand", 419000},
      {"twenty-one", 21}, {"a hundred", 100}, {"two thousand three hundred and five", 2305}, {"nineteen hundred", 1900},
      {"one hundred thousand", 100000}, {"eleven thousand and twelve", 11012}, {"seventy", 70}, {"zero", 0}, {"nine hundred and ninety nine thousand nine hundred and ninety nine", 999999}};
    std::string bad;
    double v0 = 0;
    for (auto& [w, want] : good) { double v = -1; if (!tai.Number(w, v) || v != want) { bad += " " + w + "=" + std::to_string(v); } }
    t.Check(bad.empty(), "number phrases: hundred multiplies, thousand closes the group, and joins", bad);
    for (std::string w : {"two three", "hundred", "four hundred hundred", "twenty twelve", "one thousand two thousand", "ten and five", "dog"}) {
      double v;
      if (tai.Number(w, v)) { bad += " " + w; }
    }
    t.Check(bad.empty(), "malformed number phrases aren't one number", bad);
    t.Check(lex.Numbers({"one", "thousand", "two", "thousand"}) == std::vector<std::string>{"1000", "or", "2000"} &&
            lex.Numbers({"two", "three", "dogs"}) == std::vector<std::string>{"two", "or", "three", "dogs"} &&
            //lex.Numbers({"one", "hundred", "two", "hundred", "and", "five"}) == std::vector<std::string>{"100", "or", "205"} &&
            lex.Numbers({"one", "hundred", "two", "hundred"}) == std::vector<std::string>{"100", "or", "200"} &&
            lex.Numbers({"two", "four"}) == std::vector<std::string>{"two", "four"} &&  //not consecutive: two phrases (by two | four is even)
            lex.Numbers({"the", "first", "two"}) == std::vector<std::string>{"the", "first", "two"},
            "benefit of the doubt: a run splits into the fewest well-formed numbers, with an informal or between consecutive counts");
    std::vector<std::tuple<std::string, double, std::string>> kinds = {
      {"four hundred and nineteenth", 419, "419th"}, {"twenty-first", 21, "21st"}, {"first", 1, "1st"}, {"twelfth", 12, "12th"},
      {"hundredth", 100, "100th"}, {"one hundredth", 0.01, "0.01"}, {"twentieth", 20, "20th"}, {"one thousand and third", 1003, "1003rd"}, {"eleventh", 11, "11th"},
      {"two thirds", 2.0 / 3, "2/3"}, {"a quarter", 0.25, "0.25"}, {"three quarters", 0.75, "0.75"}, {"three fourths", 0.75, "0.75"},
      {"one fifth", 0.2, "0.2"}, {"three and a half", 3.5, "3.5"}, {"one and two thirds", 5.0 / 3, "5/3"}, {"half an", 0.5, "0.5"},
      {"a quarter of an", 0.25, "0.25"}, {"seven hundredths", 0.07, "0.07"}, {"twenty thirds", 20.0 / 3, "20/3"},
      {"two point five", 2.5, "2.5"}, {"point zero five", 0.05, "0.05"}, {"three point one four one", 3.141, "3.141"},
      {"a million", 1e6, "1000000"}, {"three million four hundred thousand and two", 3400002, "3400002"}};
    for (auto& [w, want, wtok] : kinds) {
      double v = -1;
      std::string tok;
      if (!tai.Number(w, v, tok) || std::abs(v - want) > 1e-9 || tok != wtok) { bad += " [" + w + " => " + tok + "]"; }
    }
    t.Check(bad.empty(), "ordinals, fractions, decimals by rule from the cardinal words", bad);
    for (std::string w : {"twenty third thirds", "a second", "two halfs", "one thirds", "two third", "point", "point twelve", "first two", "half", "a twenty"}) {
      double v;
      if (tai.Number(w, v)) { bad += " " + w; }
    }
    t.Check(bad.empty(), "malformed: a second isn't 1/2, one takes the singular, others the plural, digits after point", bad);
    t.Check(tai.Define("score", "number@determiner", "determiner") && tai.SetProp("score", "value 20") && tai.SetProp("score", "multiplier") &&
            tai.Number("four score and seven", v0) && v0 == 87 && tai.Number("a score", v0) && v0 == 20 && tai.Number("scores", v0) && v0 == 80,
            "a new number word is just data: score (value 20; multiplier) => four score and seven = 87, scores = 2..4..9 * 20", tai.err);
    tai.Revoke("score");
    tai.ResetContext();
    tai.Understand("We walked for two hundred and fifty minutes.");
    t.Check(tai.Events().size() == 1 && tai.Events()[0].typ == 250 * 60, "compound amounts in durations: for two hundred and fifty minutes");
    //Negatives, ratios, uncertain amounts, plural multipliers
    std::vector<std::pair<std::string, std::string>> toks = {{"minus five", "-5"}, {"negative two thirds", "-2/3"}, {"minus two point five", "-2.5"},
      {"minus 5", "-5"}, {"fifty percent", "50%"}, {"two and a half percent", "2.5%"}, {"a few", "2..3..5"}, {"a few hundred", "200..300..500"},
      {"several thousand", "3000..5000..9000"}, {"hundreds", "200..400..900"}, {"dozens", "24..48..108"}, {"three dozen", "36"},
      {"half a dozen", "6"}, {"a quarter of a million", "250000"}, {"hundreds of thousands", "200000..400000..900000"}, {"2 thousand", "2000"},
      {"1.5 million", "1500000"}, {"a couple", "2..2..3"}, {"minus a few", "-5..-3..-2"},
      {"two to three", "2..3"}, {"between five and ten", "5..10"}, {"from 5 to 10", "5..10"}, {"5-10", "5..10"},
      {"two to three hundred", "200..300"}, {"five to three hundred", "5..300"}, {"ten to fifteen percent", "10%..15%"},
      {"between one hundred and five and two hundred", "105..200"}, {"about fifty", "45..55"}, {"at least five", "5..7.5..15"},
      {"up to ten", "0..8..10"}, {"minus five to five", "-5..5"}};
    for (auto& [w, want] : toks) {
      Amount a;
      std::string tok;
      if (!tai.Amount_(w, a, tok) || tok != want) { bad += " [" + w + " => " + tok + "]"; }
    }
    t.Check(bad.empty(), "negatives, percent, uncertain amounts (ranges), plural multipliers, digits with words", bad);
    for (std::string w : {"minus", "percent", "minus first", "a few a few", "two hundreds", "hundreds and five", "fifty percent percent", "five to two", "between five", "about first"}) {
      Amount a;
      std::string tok;
      if (tai.Amount_(w, a, tok)) { bad += " " + w; }
    }
    t.Check(bad.empty(), "malformed: minus or percent alone, ordinals can't be negative, two hundreds", bad);
    //Spelling out, and reading it back
    std::vector<std::pair<std::string, std::string>> sp = {{"419", "four hundred and nineteen"}, {"419000", "four hundred and nineteen thousand"},
      {"2005", "two thousand and five"}, {"21st", "twenty-first"}, {"419th", "four hundred and nineteenth"}, {"2/3", "two thirds"},
      {"1/5", "one fifth"}, {"7/2", "three and a half"}, {"-5", "minus five"}, {"2.05", "two point zero five"}, {"50%", "fifty percent"},
      {"0", "zero"}, {"1000000", "one million"}, {"3/4", "three quarters"}, {"1/23", "one twenty-third"}, {"200..300..500", "about three hundred"},
      {"12th", "twelfth"}, {"2..3", "two to three"}, {"100th", "hundredth"}, {"101st", "one hundred and first"}};
    for (auto& [tok, want] : sp) { if (tai.Spell(tok) != want) { bad += " [" + tok + " => " + tai.Spell(tok) + "]"; } }
    t.Check(bad.empty(), "spelling number tokens back out as words", bad);
    for (long long v = -50; v <= 3000 && bad.size() < 200; v++) {
      std::string tok;
      double got;
      if (!tai.Number(tai.Spell((double)v), got, tok) || got != v) { bad += " " + std::to_string(v) + "=" + tai.Spell((double)v); }
    }
    for (long long v : {12345LL, 999999LL, 1000001LL, 7000000000LL, 123456789012LL}) {
      double got;
      if (!tai.Number(tai.Spell((double)v), got) || got != v) { bad += " " + std::to_string(v); }
    }
    for (long long v : {1LL, 2LL, 3LL, 11LL, 12LL, 20LL, 21LL, 99LL, 100LL, 101LL, 1000LL, 2023LL}) {
      std::string tok;
      double got;
      if (!tai.Number(tai.SpellOrdinal(v), got, tok) || tok != Lexicon::OrdStr(v)) { bad += " " + tai.SpellOrdinal(v); }
    }
    t.Check(bad.empty(), "spell and read back: every number -50..3000, big ones, ordinals", bad);
    tai.ResetContext();
    tai.Understand("We walked for a few hours.");
    t.Check(tai.Events().size() == 1 && tai.Events()[0].lo == 2 * 3600 && tai.Events()[0].typ == 3 * 3600 && tai.Events()[0].hi == 5 * 3600 && !tai.Events()[0].fixed,
            "for a few hours: the event lasts 2h..3h..5h, not a fixed time");
    tai.ResetContext();
    tai.Understand("We walked for two to three hours.");
    t.Check(tai.Events().size() == 1 && tai.Events()[0].lo == 2 * 3600 && tai.Events()[0].typ == 2.5 * 3600 && tai.Events()[0].hi == 3 * 3600,
            "for two to three hours: the event lasts 2h..2.5h..3h");
    tai.ResetContext();
    tai.Understand("We walked for half an hour.");
    double half = tai.Events().empty() ? 0 : tai.Events()[0].typ;
    tai.ResetContext();
    tai.Understand("We walked for three and a half hours.");
    t.Check(half == 1800 && tai.Events().size() == 1 && tai.Events()[0].typ == 3.5 * 3600, "fractions in durations: half an hour, three and a half hours");
    tai.ResetContext();
  }
  std::string text = tai.ExportText();
  t.Check(tai.ImportText(text) && tai.ExportText() == text && tai.Concept("bat@tool"), "ExportText / ImportText round trip");
  t.Check(tai.SexOf("mary", true) == 'f' && tai.SexOf("king", false) == 'm' && tai.SexOf("teacher", false) == 0, "SexOf: the names it knows, and what a king is, say he or she");
  tai.Forget();
  tai.curious = true;  //lazy isn't in the dictionary: its page says what it is
  tai.Reply("I am hungry. I am lazy. a salad is food. I have apples. I have a salad. a salad needs preparing. what should I eat?");
  t.Check(tai.Opinions().size() == 1 && tai.Opinions()[0].starts_with("You should probably eat"), "Opinions: a choice is kept as its own belief", tai.Opinions().empty() ? "none" : tai.Opinions()[0]);
  tai.curious = false;
  tai.Forget();
  { //MATH NOTATION (Notation.h): a proof as a MathJax page, told notations given to MathJax as macros; math written in a style
    std::string page = tai.ProofHtml("\\dsum{x=a, N, f(x)} = f(a) + f(a+1) + ... + f(N) prove that 1 + 3 + ... + (2n+1) = (n+1)²");
    t.Check(page.find("MathJax") != std::string::npos && page.find("dsum: [") != std::string::npos && page.find("<p>So \\(\\dsum{i=0, n, 2i + 1} = (n + 1)^{2}\\).</p>") != std::string::npos,
            "ProofHtml: TeX steps for MathJax, a told command its macro", page);
    tai.Forget();
    t.Check(tai.Notate("n^2 >= 2n", Style::Ascii) == "n^2 >= 2n" && tai.Notate("n² ≥ 2n", Style::Ascii) == "n^2 >= 2n" && tai.Notate("x₀ · y", Style::Ascii) == "x_0*y",
            "Notate: Ascii reads back the same as Unicode", tai.Notate("x₀ · y", Style::Ascii));
    tai.Forget();
    std::vector<std::string> steps = tai.Prove("prove that x + y = y + x", Style::Words);
    t.Check(!steps.empty() && steps.back() == "So x plus y is y plus x.", "Prove: a written statement said in words", steps.empty() ? "" : steps.back());
    tai.Forget();
  }
  t.Check(!tai.ImportText("concept:\n  noun:\n    dog: action.trans\n") && !tai.err.empty() && tai.Concept("bat@tool"), "a bad import leaves the tree alone and says why", tai.err);
  tree = saved;
  tai.ResetContext();
}

/******************** TREE COMMANDS ***********************/
//Every sense of a word, one line each (homographs give several)
bool PrintPaths(Tai& tai, const std::string& word) {
  std::vector<uint32_t> ss = tai.Senses(word.substr(0, word.find('@', 1)));
  if (ss.empty()) { std::cerr << "Not in the tree: " << word << "\n"; return false; }
  for (uint32_t s : ss) { std::cout << tai.Describe(s) << "\n"; }
  return true;
}

//Says when a reference is a synonym (feel => feeling), as commands act on its concept
void NoteSynonym(Tai& tai, const std::string& ref) {
  uint32_t s = tai.Sense(ref);
  if (s && !tree.IsCanon(s)) { std::cout << tree.Spell(s) << " is a synonym, using " << tai.Name(tai.ConceptOf(s)) << "\n"; }
}

//-define / -synonym / -expect / ... / -import, through the C++ API (TAI.h). Saves dict.bin on success.
//Words can be references: word@parent picks a homograph (bat@animal), #id picks a concept. Returns the exit code
int TreeCommand(Tai& tai, const std::string& cmd, const std::vector<std::string>& args) {
  auto join = [&](int from) { std::string s; for (int i = from; i < args.size(); i++) { s += args[i] + " "; } return s; };
  std::vector<std::string> rest(args.begin() + std::min<size_t>(1, args.size()), args.end());
  bool ok = false;
  if (cmd == "-define" && args.size() >= 3) { NoteSynonym(tai, args[1]); ok = tai.Define(args[0], args[1], join(2)); }
  else if (cmd == "-synonym" && args.size() >= 3) { NoteSynonym(tai, args[1]); ok = tai.Synonym(args[0], args[1], join(2)); }
  else if (cmd == "-word" && args.size() >= 3) { ok = tai.Word(args[1], args[2], args[0], join(3)); }  //-word fr chien dog [types]
  else if (cmd == "-expect" && args.size() >= 1) { NoteSynonym(tai, args[0]); ok = tai.Expect(args[0], rest); }
  else if (cmd == "-relate" && args.size() >= 1) { NoteSynonym(tai, args[0]); ok = tai.Relate(args[0], rest); }
  else if (cmd == "-prop" && args.size() >= 2) { NoteSynonym(tai, args[0]); ok = tai.SetProp(args[0], join(1)); }
  else if (cmd == "-unprop" && args.size() == 2) { ok = tai.RemoveProp(args[0], args[1]); }
  else if (cmd == "-observe" && args.size() == 3) { NoteSynonym(tai, args[0]); ok = tai.Observe(args[0], args[1], args[2]); }
  else if (cmd == "-canon" && args.size() == 1) { ok = tai.Canon(args[0]); }
  else if (cmd == "-slot" && args.size() == 2) {  //-slot tool purpose! (declare; ! = needed)
    std::string k = args[1];
    bool need = k.ends_with("!");
    if (need) { k.pop_back(); }
    ok = tai.DeclareSlot(args[0], k, need);
  } else if (cmd == "-slot" && args.size() >= 3) { ok = tai.FillSlot(args[0], args[1], join(2)); }  //-slot hammer purpose GERUND(...)
  else if (cmd == "-link" && (args.size() == 2 || args.size() == 3)) { ok = tai.Link(args[0], args[1], args.size() == 3 ? args[2] : "all"); }  //-link dog tool some
  else if (cmd == "-unlink" && args.size() == 2) { ok = tai.Unlink(args[0], args[1]); }
  else if (cmd == "-move" && args.size() == 2) { NoteSynonym(tai, args[1]); ok = tai.Move(args[0], args[1]); }
  else if (cmd == "-revoke" && (args.size() == 1 || (args.size() == 2 && args[1] == "-all"))) {
    if (!tai.Revoke(args[0], args.size() == 2)) { std::cerr << tai.err << "\n"; return 1; }
    std::cout << "revoked " << args[0] << "\n";
    return tai.Save() ? 0 : 1;
  } else if (cmd == "-import" && args.size() == 1) {
    if (!tai.Import(args[0])) { std::cerr << tai.err << "import failed: " << args[0] << "\n"; return 1; }
    int nsenses = 0;
    for (const Sense& x : tree.senses) { nsenses += x.live; }
    std::cout << "imported " << nsenses << " senses\n";
    return tai.Save() ? 0 : 1;
  } else {
    std::cerr << "usage: -define word parent types | -synonym word of types | -expect word [slot...] | -relate word [topic...] | -prop word key [values] | -unprop word key | -observe word key value | -canon word | -move word parent | -revoke word [-all] | -import file\n";
    return 1;
  }
  if (!ok) { std::cerr << tai.err << "\n"; return 1; }
  PrintPaths(tai, args[0]);
  return tai.Save() ? 0 : 1;
}

int main(int argc, char** argv) {
  Tai tai;
  std::string dir = "Data";
  if (!std::filesystem::exists(dir)) { dir = (std::filesystem::path(argv[0]).parent_path() / "Data").string(); }
  //-import builds the tree from text, so it can run before dict.bin exists
  if (argc == 3 && std::string(argv[1]) == "-import") {
    //if (!tai.LoadTypes(dir)) { std::cerr << tai.err << "\n"; return 1; }
    if (!tai.Load(dir) && !tai.LoadTypes(dir)) { std::cerr << tai.err << "\n"; return 1; }  //the dictionary there is, if it can be read: what it has heard stays
    int r = TreeCommand(tai, "-import", {argv[2]});
    return r ? r : (tai.LoadIrregular() ? 0 : 1);
  }
  if (!tai.Load(dir)) { return 1; }
  //What it learns is kept (TAI.h MEMORY): the modes that hear and think recall Data/mind first and remember at the end
  bool mind = false, nosave = false, recall = false;  //recall: only read
  for (int i = 1; i < argc; i++) {
    std::string a = argv[i];
    if (a == "-nosave") { nosave = true; }
    if (a == "-mind" && i + 1 < argc) { tai.mindAt = argv[++i]; recall = true; continue; }  //-mind DIR: another mind than Data/mind, with the same dictionary to start from
    if (a == "-test") { Tai::noNetwork = true; }
    if (a == "-offline") { tai.online = false; continue; }  //nothing asked of the network: only what it was told before
    if (a == "-learn-from" || a == "-take-back" || a == "-entry" || a == "-about" || a == "-ipa") { mind = true; break; }
    if (a == "-pack" || a == "-pack-about" || a == "-starter" || a == "-look-over" || a == "-sent") { mind = nosave = true; break; }  //only what it has: nothing to keep
    if (a == "-world" || a == "-think" || a == "-read" || a == "-idle" || a == "-pass" || a == "-detail" || a == "-talk" || a == "-ones" || a == "-compare" || a == "-size" || a == "-relations" || a == "-how-many" || a == "-length" || a == "-sketch" || a == "-events" || a == "-wonders" || a == "-matters" || a == "-accounts" || a == "-conjectures" || a == "-will-say") { mind = true; break; }
    if (!a.starts_with("-")) { break; }
  }
  Tai::Raised(mind || std::ranges::any_of(std::vector<std::string>(argv + 1, argv + argc), [](const std::string& a) { return a == "-trust" || a == "-reason" || a == "-lies" || a == "-own-lies" || a == "-tends" || a == "-weigh-reply"; }));  //a mind that lives on: who to believe (World.h STANDING)
  if ((mind || recall) && !tai.Recall()) { std::cerr << tai.err << "\n"; }
  struct Keep { Tai& t; bool on; ~Keep() { if (on && !t.Remember()) { std::cerr << t.err << "\n"; } } } keep{tai, mind && !nosave};

  bool verbose = false, test = false, learn = false;
  std::string sentence, section;  //section: the part of the tests to run, "" all
  for (int i = 1; i < argc; i++) {
    std::string a = argv[i];
    if (a == "-v") { verbose = true; }
    else if (a == "-learn") { learn = true; }
    else if (a == "-nosave" || a == "-offline") {}  //read above: what it learns isn't kept
    else if (a == "-translate" && i + 2 < argc) {  //-translate fr text: said in French (TAI.h TRANSLATING); -lang first for the language read
      std::string text;
      for (int k = i + 2; k < argc; k++) { text += Sep(text) + std::string(argv[k]); }
      std::vector<std::string> said = tai.TranslateTo(text, argv[i + 1]);
      for (int k = 0; k < 8 && tai.Pending(); k++) { tai.Settle(); tai.Forget(); said = tai.TranslateTo(text, argv[i + 1]); }  //words that had to be looked up
      if (!nosave && !tai.SaveLooked()) { std::cerr << tai.err << "\n"; }  //never asked for twice
      for (const std::string& x : said) { std::cout << x << "\n"; }
      return 0;
    }
    else if (a == "-lang" && i + 1 < argc) { if (!tai.Language(argv[++i])) { std::cerr << tai.err << "\n"; return 1; } }  //-lang fr: read and speak French from here on
    else if (a == "-construct" && i + 1 < argc) { if (!tai.Construct(argv[++i])) { std::cerr << tai.err << "\n"; return 1; } }  //a construction (Construct.h) for the sentences after it
    else if (a == "-lessons" && i + 2 < argc) {  //-lessons zop file: a language shown (Learn.h); then -learnt, -lang zop -translate en text, or -translate zop text
      if (!tai.ShowLessons(argv[i + 1], argv[i + 2]) || (!nosave && !tai.SaveLessons())) { std::cerr << tai.err << "\n"; return 1; }  //kept with the mind (-nosave first: not)
      i += 2;
      if (i + 1 == argc) { std::cout << tai.learned[argv[i - 1]].lessons.size() << " lessons in " << argv[i - 1] << "\n"; return 0; }
    }
    else if (a == "-score" && i + 2 < argc) {  //-score french file [i/n]: how many of its sentences never shown are read and said (after -lessons)
      int k = 1, n = 1;
      if (i + 3 < argc && std::sscanf(argv[i + 3], "%d/%d", &k, &n) == 2 && (n < 1 || k < 1 || k > n)) { std::cerr << "no share " << argv[i + 3] << "\n"; return 1; }
      tai.Shown(argv[i + 1]);
      Tai::Score s = tai.ScoreLessons(argv[i + 1], argv[i + 2], k - 1, n);
      std::cout << "read " << s.read << " (" << s.readToo << " more as good) said " << s.said << " (" << s.saidToo << " more as good) of " << s.of << "\n";
      return 0;
    }
    else if (a == "-mind" && i + 1 < argc) { i++; }  //read above: which mind
    else if (a == "-heard" && i + 1 < argc) { std::cout << tai.HeardWith(argv[++i]) << "\n"; if (i + 1 == argc) { return 0; } }  //-heard eating: what it's been heard with, and what it expects (Uses.h)
    else if (a == "-bases") { for (const std::string& l : tai.Bases(true)) { std::cout << l << "\n"; } if (i + 1 == argc) { return 0; } }  //what its qualities can be said of, and who and what its doings can be of (TAI.h WHAT A PROPERTY IS SAID OF)
    else if (a == "-ones" && i + 1 < argc) {  //-ones "Rex is a brown dog.": everyone and everything it tells of, and what each is (World.h QUESTIONS OF ONES)
      tai.Reply(argv[i + 1]);
      for (uint32_t id : tai.Ones()) { std::cout << tai.OneStr(id) << "\n"; }
      return 0;
    }
    else if (a == "-sketch" && i + 1 < argc) {  //-sketch "The cup is on the table. The table is on the rug.": what's where, worked out (World.h THE SKETCH)
      tai.Reply(argv[i + 1]);
      for (const std::string& l : tai.Sketch()) { std::cout << l << "\n"; }
      return 0;
    }
    else if (a == "-length" && i + 2 < argc) {  //-length party "The party lasted three hours.": how long it was, and what says so; ~ what's usual (World.h LENGTHS)
      tai.Reply(argv[i + 2]);
      const std::string s = tai.Length(argv[i + 1]);
      std::cout << (s.empty() ? tai.err : s) << "\n";
      return 0;
    }
    else if (a == "-how-many" && i + 3 < argc) {  //-how-many apple Ann "Ann has five apples. She ate two apples.": how many now, and what says so (who "": all there are; World.h AMOUNTS)
      tai.Reply(argv[i + 3]);
      const std::string s = tai.HowMany(argv[i + 1], argv[i + 2]);
      std::cout << (s.empty() ? tai.err : s) << "\n";
      return 0;
    }
    else if (a == "-compare" && i + 4 < argc) {  //-compare Tom Sue age "Tom is older than Ann. ...": how one stands to the other, and what says so (World.h ORDER)
      tai.Reply(argv[i + 4]);
      const std::string s = tai.Compare(argv[i + 1], argv[i + 2], argv[i + 3]);
      std::cout << (s.empty() ? tai.err : s) << "\n";
      return 0;
    }
    else if (a == "-about-word" && i + 1 < argc) {  //-about-word dog: the word itself: its letters, sound, kind, languages (World.h WORDS AS ONES)
      for (const std::string& l : tai.AboutWord(argv[i + 1])) { std::cout << l << "\n"; }
      return 0;
    }
    else if (a == "-will-say" && i + 2 < argc) {  //-will-say Mary "[John] hello. [Mary] hello. [John] hello.": what Mary's likely to say next, and how likely (World.h PRECURSORS)
      tai.curious = true;
      tai.Converse(argv[i + 2]);
      for (const auto& [s, p] : tai.WillSay(argv[i + 1])) { std::cout << s << "  " << p << "\n"; }
      return 0;
    }
    else if (a == "-conjectures" && i + 1 < argc) {  //-conjectures "...": what it makes of kinds by the ones it met (World.h CONJECTURES)
      tai.curious = true;
      for (const std::string& r : tai.Reply(argv[i + 1])) { std::cout << "> " << r << "\n"; }
      for (const std::string& c : tai.Conjectures()) { std::cout << c << "\n"; }
      return 0;
    }
    else if (a == "-accounts" && i + 1 < argc) {  //-accounts "Once upon a time ...": who told what, whether it was so, and what in it goes against what's known (World.h ACCOUNTS)
      tai.curious = true;
      tai.Reply(argv[i + 1]);
      for (const std::string& l : tai.Accounts()) { std::cout << l << "\n"; }
      return 0;
    }
    else if (a == "-matters" && i + 1 < argc) {  //-matters "Tom helped me. A bird sang.": how much everyone, everything and every event matters, and who is in sight (World.h WHAT MATTERS)
      tai.curious = true;  //as a reader looks words up: grey is a color, so the last duckling was one
      tai.Reply(argv[i + 1]);
      for (const std::string& l : tai.MattersList()) { std::cout << l << "\n"; }
      std::string in;
      for (uint32_t id : tai.Scene()) { in += Sep(in, ", ") + tai.Called1(id); }
      std::cout << "in sight: " << in << "\n";
      return 0;
    }
    else if (a == "-wonders" && i + 1 < argc) {  //-wonders box ["What is in the box?"]: what's wondered of one first, second ..., after what's said if any is (Speak.h WHAT'S WONDERED)
      if (i + 2 < argc) { tai.Reply(argv[i + 2]); }
      for (const std::string& w : tai.WondersOf(argv[i + 1])) { std::cout << w << "\n"; }
      return 0;
    }
    else if (a == "-events" && i + 1 < argc) {  //-events "The wolf ate the pig. The meal was good.": what happened, a line each (World.h EVENTS)
      tai.Reply(argv[i + 1]);
      for (uint32_t e : tai.Happened()) { std::cout << tai.EventStr(e) << "\n"; }
      return 0;
    }
    else if (a == "-abstract") { tai.AbstractAll(); if (!tai.Save()) { std::cerr << tai.err << "\n"; return 1; } if (i + 1 == argc) { return 0; } }  //settles what it can by imagining alone, for the dictionary
    else if ((a == "-literal" || a == "-indirect") && i + 1 < argc) {  //-literal "The night was cold.": what's meant; -indirect: the short way of saying it
      const std::string x = argv[++i];
      std::cout << (a == "-literal" ? tai.Literally(x) : tai.Indirectly(x)) << "\n";
      if (i + 1 == argc) { return 0; }
    }
    else if (a == "-meanings" && i + 1 < argc) {  //-meanings TEXT: which meaning each word is taken in
      tai.curious = true;
      for (const std::string& l : tai.Meanings(argv[++i])) { std::cout << l << "\n"; }
      if (i + 1 == argc) { return 0; }
    }
    else if (a == "-related" && i + 1 < argc) {  //-related WORD: its meanings, each under the one it springs from; * what an origin's others are turns of
      const std::vector<std::string> ls = tai.Related(argv[++i]);
      for (const std::string& l : ls) { std::cout << l << "\n"; }
      if (ls.empty()) { std::cout << tai.err << "\n"; }
    }
    else if (a == "-takes" && i + 1 < argc) {  //-takes VERB: what it's done to and by, as its page says
      const std::vector<std::string> ls = tai.TakesOf(argv[++i]);
      for (const std::string& l : ls) { std::cout << l << "\n"; }
      if (ls.empty()) { std::cout << (tai.err.empty() ? "its page doesn't say" : tai.err) << "\n"; }
    }
    else if (a == "-why-meant" && i + 2 < argc) {  //-why-meant WORD TEXT: TEXT heard, why WORD was taken as it was: each meaning weighed
      Tai::Choosing::tellDry = true;
      tai.curious = true;
      const std::string w = argv[++i];
      tai.Reply(argv[++i]);
      tai.Settle();
      for (const std::string& l : tai.WhyMeant(w)) { std::cout << l << "\n"; }
      if (tai.WhyMeant(w).empty()) { std::cout << "no entry of " << w << " was weighed" << (tai.err.empty() ? " (known already, unreachable, or not found)" : ": " + tai.err) << "\n"; }
      if (i + 1 == argc) { return 0; }
    }
    else if (a == "-doubts" && i + 1 < argc) {  //-doubts TEXT: words of TEXT that may be meant two ways, and what it would ask first
      tai.curious = true;
      tai.Reply(argv[++i]);
      tai.Settle();
      for (const std::string& l : tai.InDoubt()) { std::cout << l << "\n"; }
      if (tai.InDoubt().empty()) { std::cout << "it's sure what each word means\n"; } else if (tai.Run(1); !tai.Said().empty()) { std::cout << tai.Said().back() << "\n"; }
      if (i + 1 == argc) { return 0; }
    }
    else if (a == "-narrowed" && i + 1 < argc) {  //-narrowed TEXT: words placed better by what TEXT tells
      tai.Reply(argv[++i]);
      for (const std::string& m : tai.Meanings(argv[i])) { std::cout << m << "\n"; }
      for (const std::string& l : tai.Narrowings()) { std::cout << l << "\n"; }
      if (i + 1 == argc) { return 0; }
    }
    else if (a == "-stories" && i + 1 < argc) {  //-stories DIR [i/n]: the stories read by what the sources say of words, kept in DIR
      if (i + 2 < argc) { std::sscanf(argv[i + 2], "%d/%d", &shardAt, &shards); shardAt %= shards; }
      Tally t;
      RunStoryTests(dir, t, argv[i + 1], tai.online);
      std::cout << t.pass << " right, " << t.fail << " not\n";
      return 0;
    }
    else if (a == "-read-uses" && i + 1 < argc) {  //-read-uses FILE [i/n]: what stands with what in its sentences, for -learn-uses FILE: the dictionary's counts made afresh
      int k = 1, n = 1;
      if (i + 2 < argc && (std::sscanf(argv[i + 2], "%d/%d", &k, &n) != 2 || n < 1 || k < 1 || k > n)) { std::cerr << "no share " << argv[i + 2] << "\n"; return 1; }
      tai.ReadUses(argv[i + 1], std::cout, k - 1, n);
      return 0;
    }
    else if (a == "-learn-relations" && i + 1 < argc) {  //-learn-relations Data/relations.txt: which relations carry on, and go both ways, from told ones
      std::ifstream in(argv[i + 1]);
      std::cout << tai.LearnRelations(in) << " relations\n";
      return tai.Save() ? 0 : 1;
    }
    else if (a == "-learn-acts" && i + 1 < argc) {  //-learn-acts Data/acts.txt: what doings leave behind, from plain sentences (World.h LEFT BEHIND)
      std::ifstream in(argv[i + 1]);
      std::cout << tai.LearnActs(in) << " learned" << (tai.err.empty() ? "" : "; not: " + tai.err) << "\n";
      return tai.Save() ? 0 : 1;
    }
    else if (a == "-learn-values" && i + 1 < argc) {  //-learn-values Data/values.txt: what matters more than what, from plain sentences (World.h WHY THEY LIED)
      std::ifstream in(argv[i + 1]);
      std::cout << tai.LearnValues(in) << " learned" << (tai.err.empty() ? "" : "; not: " + tai.err) << "\n";
      return tai.Save() ? 0 : 1;
    }
    else if (a == "-learn-parts" && i + 1 < argc) {  //-learn-parts Data/parts.txt: bodies, from plain sentences, into the dictionary (World.h BODY)
      std::ifstream in(argv[i + 1]);
      std::cout << tai.LearnParts(in) << " learned" << (tai.err.empty() ? "" : "; not: " + tai.err) << "\n";
      return tai.Save() ? 0 : 1;
    }
    else if (a == "-parts" && i + 1 < argc) {  //-parts dog
      for (const std::string& l : tai.PartsOf(argv[i + 1])) { std::cout << l << "\n"; }
      return 0;
    }
    else if (a == "-needs" && i + 1 < argc) {  //-needs seeing
      for (const std::string& l : tai.Needs(argv[i + 1])) { std::cout << l << "\n"; }
      return 0;
    }
    else if (a == "-can" && i + 3 < argc) {  //-can John running "John broke his leg."
      tai.Reply(argv[i + 3]);
      std::cout << tai.Can(argv[i + 1], argv[i + 2]) << "\n";
      return 0;
    }
    else if (a == "-felt" && i + 2 < argc) {  //-felt John "John touched the hot stove."
      tai.Reply(argv[i + 2]);
      for (const std::string& l : tai.Sensations(argv[i + 1])) { std::cout << l << "\n"; }
      return 0;
    }
    else if (a == "-trust" && i + 2 < argc) {  //-trust Sue "[Ann] The dog ran. [Bob] The cat slept. [Sue] The dog did not run."
      tai.Reply(argv[i + 2]);
      std::cout << tai.Trust(argv[i + 1]).Str() << "\n";
      for (const std::string& l : tai.Checked(argv[i + 1])) { std::cout << l << "\n"; }
      return 0;
    }
    else if (a == "-own-lies") {  //-own-lies [TEXT]: what it said that wasn't so, and why
      if (i + 1 < argc) { tai.Reply(argv[i + 1]); }
      for (const std::string& l : tai.Lies()) { std::cout << l << "\n"; }
      return 0;
    }
    else if (a == "-tends" && i + 2 < argc) {  //-tends Bob "Bob is stubborn. Bob never does what he says."
      tai.Reply(argv[i + 2]);
      for (const std::string& l : tai.TendsTo(argv[i + 1])) { std::cout << l << "\n"; }
      return 0;
    }
    else if (a == "-weigh-reply" && i + 1 < argc) {  //-weigh-reply "[Ann] Hello. Tom is in the house. [Bob] I want to hit Tom. Where is Tom?"
      for (const std::string& r : tai.Reply(argv[i + 1])) { std::cout << "> " << r << "\n"; }
      for (const std::string& l : tai.RepliesWeighed()) { std::cout << l << "\n"; }
      return 0;
    }
    else if (a == "-reason" && i + 1 < argc) {  //-reason "Lying often makes people happy. Lying sometimes kills people."
      tai.Reply(argv[i + 1]);
      for (const std::string& l : tai.ReasonWorth()) { std::cout << l << "\n"; }
      return 0;
    }
    else if (a == "-weigh" && i + 2 < argc) {  //-weigh "Should Mike tell John the truth?" "Mike broke John's cup. John gets angry easily."
      tai.Reply(argv[i + 2]);
      for (const std::string& l : tai.WeighUp(argv[i + 1])) { std::cout << l << "\n"; }
      return 0;
    }
    else if (a == "-values" && i + 2 < argc) {  //-values John "John cares about the garden. John never gets angry."
      tai.Reply(argv[i + 2]);
      for (const std::string& l : tai.ValuesOf(argv[i + 1])) { std::cout << l << "\n"; }
      return 0;
    }
    else if (a == "-lies" && i + 2 < argc) {  //-lies Mike "[Ann] Hello. Mike ate the cake. [Mike] I did not eat the cake."
      tai.Reply(argv[i + 2]);
      for (const std::string& l : tai.LiesOf(argv[i + 1])) { std::cout << l << "\n"; }
      return 0;
    }
    else if (a == "-claims" && i + 1 < argc) {  //-claims "John wants to sell the car. John said that the car is good."
      tai.Reply(argv[i + 1]);
      for (const std::string& l : tai.Claims()) { std::cout << l << "\n"; }
      return 0;
    }
    else if (a == "-reaching" && i + 2 < argc) {  //-reaching John "John wore gloves. John touched the hot stove."
      tai.Reply(argv[i + 2]);
      for (const std::string& l : tai.Reaching(argv[i + 1])) { std::cout << l << "\n"; }
      return 0;
    }
    else if (a == "-relations" && i + 1 < argc) {  //-relations "Ann is an ancestor of Tom. ...": how each goes, as far as it's learned
      tai.Reply(argv[i + 1]);
      for (const std::string& l : tai.Relations()) { std::cout << l << "\n"; }
      return 0;
    }
    else if (a == "-size" && i + 2 < argc) {  //-size spoon "A spoon is smaller than a plate. ..."
      tai.Reply(argv[i + 2]);
      std::cout << tai.SizeSaid(argv[i + 1]) << "\n";
      return 0;
    }
    else if (a == "-learn-uses" && i + 1 < argc) {
      std::ifstream in(argv[i + 1]);
      std::cout << tai.LearnUses(in) << " things heard\n";
      return tai.Save() ? 0 : 1;
    }
    //-pack french: a language it was taught, as a program for another mind (Lesson.h); -pack-about bird: what it was told of a kind
    else if ((a == "-pack" || a == "-pack-about") && i + 1 < argc) {
      std::string to;  //-pack-about dog -to John -may Mary: who it's for, and whom it may tell of that only this mind knows
      for (int k = i + 2; k + 1 < argc; k += 2) { const std::string o = argv[k]; if (o == "-to") { to = argv[k + 1]; } else if (o == "-may") { tai.MaySend(argv[k + 1], to); } else { std::cerr << "no option " << o << "\n"; return 1; } }
      const std::string s = a == "-pack" ? tai.PackLanguage(argv[i + 1]) : tai.PackAbout(argv[i + 1], to);
      for (const Tai::HeldBack& h : tai.held) { std::cerr << tai.AskToSend(h, to) << "\n"; }
      if (s.empty()) { std::cerr << tai.err << "\n"; return 1; }
      std::cout << s;
      return 0;
    }
    //-learn-from FILE [WHO]: takes a lesson program, all of it or nothing; -look-over FILE [WHO]: only what it would do; -take-back NAME
    else if ((a == "-learn-from" || a == "-look-over") && i + 1 < argc) {
      std::ifstream in(argv[i + 1]);
      if (!in) { std::cerr << "can't open " << argv[i + 1] << "\n"; return 1; }
      std::stringstream ss;
      ss << in.rdbuf();
      const std::string who = i + 2 < argc ? argv[i + 2] : "", name = std::filesystem::path(argv[i + 1]).stem().string();
      const Tai::Taught t = a == "-learn-from" ? tai.LearnFrom(ss.str(), who, name) : tai.LookOver(ss.str(), who);
      if (!t.ok) { std::cout << "Not taken: " << t.err << "\n"; keep.on = false; }
      auto list = [](const std::string& what, const std::vector<std::string>& v) { if (v.empty()) { return; } std::cout << what << "\n"; for (size_t k = 0; k < v.size() && k < 20; k++) { std::cout << "  " << v[k] << "\n"; } if (v.size() > 20) { std::cout << "  and " << v.size() - 20 << " more\n"; } };
      for (const auto& [l, n] : t.lessons) { std::cout << n << " sentences in " << l << "\n"; }
      list("New concepts:", t.made);
      list("Told:", t.told);
      list("Against what I hold:", t.against);
      list("Worth knowing:", t.notes);
      if (t.ok && a == "-learn-from") { std::cout << "Kept as " << name << " (-take-back " << name << " undoes it)\n"; }
      return t.ok ? 0 : 1;
    }
    else if (a == "-entry" && i + 1 < argc) {  //what a source of words (Data/sources) says of one, as it's understood
      const Entry* e = tai.Await(argv[i + 1]);
      if (!e) { std::cerr << tai.err << "\n"; return 1; }
      for (const std::string& l : EntryLines(*e)) { std::cout << l << "\n"; }
      return 0;
    }
    else if (a == "-starter" && i + 2 < argc) {  //DIR FILE: what it noted of the words and topics in FILE, a line each, written as what it starts with
      std::ifstream in(argv[i + 2]);
      std::vector<std::string> ws;
      for (std::string l; std::getline(in, l);) { if (!l.empty()) { ws.push_back(l); } }
      const int n = tai.WriteStarter(argv[i + 1], ws);
      if (n >= 0) { std::cout << n << " pages\n"; }
      return n < 0;
    }
    else if (a == "-about" && i + 1 < argc) {  //what an article says of a thing (Data/sources), and what's believed of it
      const Article x = tai.ReadAbout(argv[i + 1]);
      if (x.lines.empty()) { std::cerr << tai.err << "\n"; return 1; }
      for (const Article::Line& l : x.lines) { std::cout << (l.why.empty() ? "+ " : "- ") << l.text << "\n    " << (l.why.empty() ? tai.SayTaken(l.term) : l.why) << "\n"; }
      std::cout << x.Taken() << " of " << x.lines.size() << " sentences of " << x.title << " (" << x.source << ")\n";
      return 0;
    }
    else if (a == "-ipa" && i + 1 < argc) {  //how a word is said
      const std::string of = argv[i + 1];
      if (of.contains(' ')) {  //each word as it's meant there: I read the book yesterday
        for (const Tai::Sound1& s : tai.SoundsIn(of)) { std::cout << s.word << "  " << (s.said.phones.empty() ? "?" : voicing.Ipa(s.said.phones)) << (s.said.Guess() ? "  (guessed)" : "") << "\n"; }
        return 0;
      }
      if (tai.SoundKnown(of)) {
        for (const Said1& s : tai.Sounds(of)) { std::cout << voicing.Ipa(s.phones) << (s.when.empty() ? "" : "  " + s.when) << "\n"; }
        return 0;
      }
      tai.Await(argv[i + 1]);
      const std::vector<Sounded> ss = tai.Pronounced(argv[i + 1]);
      if (ss.empty()) { if (const std::string g = tai.SoundsSaid(of); !g.empty()) { std::cout << g << "\n"; return 0; } }  //by its letters
      if (ss.empty()) { std::cerr << (tai.err.empty() ? "it doesn't say" : tai.err) << "\n"; return 1; }
      for (const Sounded& s : ss) { std::cout << s.ipa; for (const std::string& w : s.who) { std::cout << "  " << w; } std::cout << "\n"; }
      return 0;
    }
    else if (a == "-sent") { for (const std::string& s : tai.Sent()) { std::cout << s << "\n"; } return 0; }  //all it ever asked the network for
    else if (a == "-take-back" && i + 1 < argc) {
      std::vector<std::string> notes;
      if (!tai.TakeBack(argv[i + 1], &notes)) { std::cerr << tai.err << "\n"; keep.on = false; return 1; }
      std::cout << "Taken back: " << argv[i + 1] << "\n";
      for (const std::string& s : notes) { std::cout << s << "\n"; }
      return 0;
    }
    else if (a == "-learnt" && i + 1 < argc) { for (const std::string& c : tai.Learnt(argv[i + 1])) { std::cout << c << "\n"; } return 0; }
    else if (a == "-constructions") { for (const std::string& c : tai.Constructions()) { std::cout << c << "\n"; } return 0; }
    else if (a == "-talk") {  //a conversation: each line replied to, then a step of thought (what it says of its own), remembered as it goes
      tai.curious = true;
      tai.ears.Listen(std::cin);
      std::cout << "> " << std::flush;
      tai.Live([](const std::string& s) { std::cout << "\r" << s << "\n> " << std::flush; }, !nosave);  //\r: over the > it was waiting at
      std::cout << "\n";
      return 0;
    }
    //else if (a == "-test") { test = true; }
    else if (a == "-test") {  //-test [section [i/n]]
      test = true;
      if (i + 1 < argc && argv[i + 1][0] != '-') { section = argv[++i]; }
      int x = 0, n = 0;
      if (!section.empty() && i + 1 < argc && std::sscanf(argv[i + 1], "%d/%d", &x, &n) == 2 && x >= 1 && x <= n) { shardAt = x - 1; shards = n; i++; }
    }
    else if (a == "-isa" && i + 1 < argc) { return PrintPaths(tai, argv[i + 1]) ? 0 : 1; }
    else if (a == "-say" && i + 1 < argc) {  //text => meaning => canonical text: to whom did you talk => Who did you talk to?
      std::string text;
      for (int k = i + 1; k < argc; k++) { text += std::string(argv[k]) + " "; }
      bool exact;
      std::cout << tai.Paraphrase(text, &exact) << (exact ? "" : "   (inexact: " + tai.err + ")") << "\n";
      return 0;
    }
    else if (a == "-flavor" && i + 1 < argc) {  //text => its meaning and flavor, and what's said back from them (Flavor.h)
      std::string text;
      for (int k = i + 1; k < argc; k++) { text += std::string(argv[k]) + " "; }
      Utterance u = tai.FlavorOf(text);
      if (!u.term) { std::cout << "not a full parse\n"; return 1; }
      context.Clear();
      std::string said;
      bool same = tai.Verbatim(text, &said);
      std::cout << TermStr(u.term, true) << " " << u.flavor.Str() << "\n" << said << (same ? "" : "   (not as said)") << "\n";
      return 0;
    }
    else if ((a == "-world" || a == "-think" || a == "-read") && i + 1 < argc) {  //text => what was understood, then what it wonders (-read: looks up words it doesn't know)
      tai.curious = a == "-read";
      std::string text;  //-world: told by someone (John saw a dog. It barked.); -think: said to itself (I need a tool)
      for (int k = i + 1; k < argc; k++) { text += std::string(argv[k]) + " "; }
      std::vector<std::string> answers;
      if (a == "-think") { tai.Think(text); } else { answers = tai.Reply(text); }
      if (tai.curious) { for (const std::string& s : tai.Settle()) { answers.push_back(s); } }  //nothing else to do till it's back
      if (verbose) { std::cout << tai.WorldStr(); }
      bool exact;
      std::cout << tai.Recount(&exact) << (exact ? "" : "   (inexact: " + tai.err + ")") << "\n";
      for (const std::string& c : tai.Conclusions()) { std::cout << "= " << c << "\n"; }  //what it concluded, unsaid
      for (const std::string& g : tai.Goals()) { std::cout << "! " << g << "\n"; }        //goals held (World.h GOALS)
      for (const std::string& o : tai.Opinions()) { std::cout << "~ " << o << "\n"; }     //its own opinions (World.h OPINIONS)
      for (const std::string& r : answers) { std::cout << "> " << r << "\n"; }      //answers to its questions
      for (const std::string& q : tai.Questions()) { std::cout << "  " << q << "\n"; }  //what it wonders
      return 0;
    }
    else if (a == "-idle" && i + 2 < argc) {  //tai -idle 10 "text": reads text, then thinks by itself up to 10 steps (Tai::Run)
      tai.curious = true;
      std::string text;
      for (int k = i + 2; k < argc; k++) { text += std::string(argv[k]) + " "; }
      for (const std::string& r : tai.Reply(text)) { std::cout << "> " << r << "\n"; }
      for (const std::string& th : tai.thoughts) { std::cout << "~ " << th << "\n"; }  //thought while reading (why did the wolf come?)
      for (const std::string& th : tai.Run(std::atoi(argv[i + 1]))) { std::cout << "~ " << th << "\n"; }
      return 0;
    }
    else if ((a == "-prove" || a == "-notate" || a == "-html" || a == "-simplify" || a == "-laws") && i + 1 < argc) {  //math (Math.h, Notation.h): a proof, math written, a proof as a page
      Style st = a == "-notate" || a == "-simplify" || a == "-laws" ? Style::Text : Style::Auto;
      int k = i + 1;
      for (; k < argc; k++) {  //-tex, -text, -ascii, -words: how it's written
        std::string o = argv[k];
        if (o == "-tex") { st = Style::TeX; } else if (o == "-text") { st = Style::Text; } else if (o == "-ascii") { st = Style::Ascii; } else if (o == "-words") { st = Style::Words; } else { break; }
      }
      std::string text;
      for (; k < argc; k++) { text += std::string(argv[k]) + " "; }
      if (a == "-html") { std::cout << tai.ProofHtml(text); return 0; }  //told sentences first, the last proved
      if (a == "-laws") {  //the algebra learned from definitions (Rewrite.h Explore)
        for (const std::string& l : tai.Laws(text, st)) { std::cout << l << "\n"; }
        return 0;
      }
      if (a == "-simplify") {  //the last expression in normal form; told definitions and laws first (Algebra.h)
        std::string w = tai.Simplify(text, st);
        std::cout << (w.empty() ? "not math: " + text : w) << "\n";
        return 0;
      }
      if (a == "-notate") {  //the last sentence written; those before it are told (definitions, notations)
        std::string w = tai.Notate(text, st);
        std::cout << (w.empty() ? "not math: " + text : w) << "\n";
        return w.empty();
      }
      std::vector<std::string> steps = tai.ProveAfter(text, st);
      for (const std::string& stp : steps) { std::cout << stp << "\n"; }
      return steps.empty();
    }
    else if (a == "-detail" && i + 1 < argc) {  //tai -detail "you are pedantic": how much it would say to them after the text (World.h LISTENER)
      std::string text;
      for (int k = i + 1; k < argc; k++) { text += std::string(argv[k]) + " "; }
      tai.Reply(text);
      std::cout << tai.Detail() << "\n";
      return 0;
    }
    else if (a == "-pass" && i + 2 < argc) {  //tai -pass 100 "the dog ran. I am hungry": what's remembered after 100 moments (World.h FORGETTING)
      std::string text;
      for (int k = i + 2; k < argc; k++) { text += std::string(argv[k]) + " "; }
      tai.curious = true;  //read as a reader would (unknown words looked up)
      tai.Reply(text);
      tai.Pass(std::atoi(argv[i + 1]));
      for (const std::string& m : tai.Memories()) { std::cout << m << "\n"; }
      for (const std::string& g : tai.Folded()) { std::cout << "left of what faded: " << g << "\n"; }
      for (const std::string& f : tai.Forgotten()) { std::cout << "forgot " << f << "\n"; }
      for (const std::string& w : tai.WordsForgotten()) { std::cout << "forgot the word " << w << "\n"; }
      std::cout << tai.Recount() << "\n";
      return 0;
    }
    else if (a == "-segment" && i + 1 < argc) {  //tai -segment "the dog ran the cat sat": one sentence per line, found by the parse
      std::string text;
      for (int k = i + 1; k < argc; k++) { text += std::string(argv[k]) + " "; }
      for (const std::string& s : tai.Segment(text)) { std::cout << s << "\n"; }
      return 0;
    }
    else if (a == "-code" && i + 2 < argc) {  //tai -code MILang file.mi [LANG2]: a program's meaning, and written back (in LANG2)
      const std::string lang = argv[i + 1], to = i + 3 < argc ? argv[i + 3] : lang;
      std::ifstream in(argv[i + 2]);
      if (!in) { std::cerr << "can't open " << argv[i + 2] << "\n"; return 1; }
      std::stringstream ss;
      ss << in.rdbuf();
      Program p = tai.ReadCode(lang, ss.str(), Folder(argv[i + 2]));
      if (i + 3 < argc) { p.marks.clear(); }  //the first way LANG2 says it
      if (!p.term) { std::cerr << argv[i + 2] << ": " << p.err << "\n"; return 1; }
      std::cout << TermStr(p.term) << "\n";
      const std::string out = tai.WriteCode(to, p);
      std::cout << "\n" << out;
      if (out.empty()) { std::cerr << tai.err << "\n"; }
      return out.empty() ? 1 : 0;
    }
    else if ((a == "-valid" && i + 2 < argc) || (a == "-differs" && i + 3 < argc)) {  //tai -valid C++ file: is it a program of that language? -differs C C++ file: what tells them apart in it
      const bool two = a == "-differs";
      const std::string file = argv[i + (two ? 3 : 2)];
      std::ifstream in(file);
      if (!in) { std::cerr << "can't open " << file << "\n"; return 1; }
      std::stringstream ss;
      ss << in.rdbuf();
      if (!two) {
        const std::string why = tai.ValidCode(argv[i + 1], ss.str(), Folder(file));
        std::cout << (why.empty() ? "It's valid " + std::string(argv[i + 1]) + "." : "It isn't valid " + std::string(argv[i + 1]) + ": " + why) << "\n";
        return !why.empty();
      }
      const Tai::Differs d = tai.CodeDiffers(argv[i + 1], argv[i + 2], ss.str(), Folder(file));
      if (d.same) { std::cout << "Nothing in it tells them apart.\n"; return 0; }
      for (const auto& c : {d.a, d.b}) { std::cout << c.lang << ": " << (c.why.empty() ? c.out.empty() ? "nothing to run\n" : "it prints\n" + c.out : c.why + "\n"); }
      return 0;
    }
    else if (a == "-page" && i + 1 < argc) {  //tai -page file.html [ADDRESS]: what a saved web page gives a reader; ADDRESS: where it's from, for its links
      std::ifstream in(argv[i + 1]);
      if (!in) { std::cerr << "can't open " << argv[i + 1] << "\n"; return 1; }
      std::stringstream ss;
      ss << in.rdbuf();
      const PageLang::Page p = tai.ReadPage(ss.str(), i + 2 < argc ? argv[i + 2] : "", Folder(argv[i + 1]));
      if (!p.err.empty()) { std::cerr << p.err << "\n"; return 1; }
      std::cout << "Title: " << p.title << "\n";
      if (!p.language.empty()) { std::cout << "Language: " << p.language << "\n"; }
      if (!p.about.empty()) { std::cout << "About: " << p.about << "\n"; }
      if (!p.headings.empty()) { std::cout << "\nHeadings:\n"; }
      for (const auto& h : p.headings) { std::cout << std::string(h.level * 2, ' ') << h.text << "\n"; }
      std::cout << "\nText:\n" << p.text;
      if (!p.links.empty()) { std::cout << "\nLinks:\n"; }
      for (const auto& l : p.links) { std::cout << "  " << (l.text.empty() ? "(nothing said)" : l.text) << " -> " << l.url << "\n"; }
      for (const std::string& u : p.unread) { std::cout << "(not here to read: " << u << ", so what it hides is given too)\n"; }
      return 0;
    }
    else if (a == "-translate-code" && i + 3 < argc) {  //tai -translate-code Python file.py C: the same program in another language, if it can be; what's worth knowing of it apart
      std::ifstream in(argv[i + 2]);
      if (!in) { std::cerr << "can't open " << argv[i + 2] << "\n"; return 1; }
      std::stringstream ss;
      ss << in.rdbuf();
      const CodeInAnother o = tai.TranslateCode(tai.ReadCode(argv[i + 1], ss.str(), Folder(argv[i + 2])), argv[i + 3]);
      std::cout << o.text << std::flush;
      if (o.text.empty()) { std::cerr << argv[i + 2] << ": " << o.why << "\n"; return 1; }
      for (const std::string& n : o.notes) { std::cerr << n << "\n"; }
      return 0;
    }
    else if (a == "-run" && i + 2 < argc) {  //tai -run MILang file.mi [-list]: what it prints; -list: its instructions first
      std::ifstream in(argv[i + 2]);
      if (!in) { std::cerr << "can't open " << argv[i + 2] << "\n"; return 1; }
      std::stringstream ss;
      ss << in.rdbuf();
      const Program p = tai.ReadCode(argv[i + 1], ss.str(), Folder(argv[i + 2]));
      if (i + 3 < argc && std::string(argv[i + 3]) == "-list") { if (const std::string l = tai.ListCode(p); !l.empty()) { std::cout << l << "\n"; } }
      const mach::Ran r = tai.RunCode(p);
      std::cout << r.out << std::flush;
      if (!r.ok) { std::cerr << argv[i + 2] << ": " << r.err << "\n"; }
      return r.ok ? 0 : 1;
    }
    else if ((a == "-explain" || a == "-from-steps") && i + 2 < argc) {  //tai -explain MILang file.mi: what it does, step by step, and what it comes to; -from-steps file MILang: steps said, as a program
      const bool to = a == "-from-steps";
      const std::string file = argv[i + (to ? 1 : 2)], lang = argv[i + (to ? 2 : 1)];
      std::ifstream in(file);
      if (!in) { std::cerr << "can't open " << file << "\n"; return 1; }
      std::stringstream ss;
      ss << in.rdbuf();
      if (to) {
        const Program p = tai.ReadSteps(ss.str());
        const std::string s = p.term ? tai.WriteCode(lang, p) : "";
        std::cout << s;
        if (s.empty()) { std::cerr << file << ": " << (p.err.empty() ? tai.err : p.err) << "\n"; }
        return s.empty();
      }
      const Tai::Explained x = tai.ExplainCode(tai.ReadCode(lang, ss.str(), Folder(file)));
      if (!x.err.empty()) { std::cerr << file << ": " << x.err << "\n"; }
      if (x.steps.empty() && !x.err.empty()) { return 1; }
      std::cout << x.steps << (x.comes.empty() ? "" : "\n");
      for (const std::string& c : x.comes) { std::cout << c << "\n"; }
      return 0;
    }
    else if (a == "-language" && i + 1 < argc) {  //tai -language Python: what it's for and how it's built
      const auto fs = tai.LanguageFacts(argv[++i]);
      if (fs.empty()) { std::cerr << tai.err << "\n"; return 1; }
      for (auto& [k, v] : fs) { std::cout << k << ": " << v << "\n"; }
      return 0;
    }
    else if (a == "-language-for" && i + 1 < argc) {  //tai -language-for "describing web pages": the computer languages for it
      for (const std::string& l : tai.LanguageFor(argv[++i])) { std::cout << l << "\n"; }
      return 0;
    }
    else if (a == "-gloss" && i + 1 < argc) {  //tai -gloss wolf: what its entry says it means first
      std::cout << tai.Gloss(argv[i + 1]) << "\n";
      return 0;
    }
    else if (a == "-spell" && i + 1 < argc) {  //419 => four hundred and nineteen
      std::string s = tai.Spell(std::string(argv[i + 1]));
      std::cout << (s.empty() ? tai.err : s) << "\n";
      return s.empty();
    }
    else if (a == "-number" && i + 1 < argc) {  //four hundred and nineteen => 419
      std::string words;
      for (int k = i + 1; k < argc; k++) { words += std::string(argv[k]) + " "; }
      Amount v;
      std::string tok;
      if (!tai.Amount_(words, v, tok)) { std::cerr << tai.err << "\n"; return 1; }
      std::cout << tok << "\n";
      return 0;
    }
    else if (a == "-export") {
      if (i + 1 >= argc) { std::cout << tai.ExportText(); return 0; }
      return tai.Export(argv[i + 1]) ? 0 : (std::cerr << tai.err << "\n", 1);
    }
    else if (a == "-words" && i + 1 < argc) { std::string w = tai.Words(argv[i + 1]); std::cout << (w.empty() ? tai.err : w) << "\n"; return w.empty(); }
    else if (a == "-define" || a == "-word" || a == "-synonym" || a == "-expect" || a == "-relate" || a == "-prop" || a == "-unprop" || a == "-observe" || a == "-canon" || a == "-slot" || a == "-link" || a == "-unlink" || a == "-move" || a == "-revoke" || a == "-import") {
      return TreeCommand(tai, a, std::vector<std::string>(argv + i + 1, argv + argc));
    }
    else { sentence += a + " "; }
  }
  if (test) {
    Tally t;
    TypeTree dict = tree;  //generic sentences teach the tree as they're read: each group starts from the dictionary
    std::vector<std::pair<std::string, std::function<void()>>> parts = {
      {"parse", [&]() { RunParseTests(dir + "/tests.txt", verbose, t); }},
      {"mirror", [&]() { RunMirrorTests(dir, tai, t); }},
      {"tree", [&]() { RunTreeTests(t); }},
      {"code", [&]() { RunCodeTests(dir, tai, t); }},
      {"run", [&]() { RunRunTests(dir, tai, t); }},
      {"into", [&]() { RunIntoTests(dir, tai, t); }},
      {"explain", [&]() { RunExplainTests(dir, tai, t); }},
      {"web", [&]() { RunWebTests(dir, tai, t); }},
      {"api", [&]() { RunApiTests(t, dir); }},
      {"say", [&]() { RunSayTests(dir, tai, t); }},
      {"flavor", [&]() { RunFlavorTests(dir, tai, t); }},
      {"translate", [&]() { RunTranslateTests(dir, tai, t); }},
      {"stories", [&]() { RunStoryTests(dir, t); }},
      {"learn", [&]() { RunLearnTests(dir, tai, t); }},
      {"world", [&]() { RunWorldTests(dir, tai, t); }},
      {"sound", [&]() { RunSoundTests(dir, tai, t); }},
      {"sense", [&]() { RunSenseTests(dir, tai, t); }},
      {"order", [&]() { RunAnswerTests(dir, "order.txt", tai, t); RunAnswerTests(dir, "amounts.txt", tai, t); RunAnswerTests(dir, "lengths.txt", tai, t); RunAnswerTests(dir, "scene.txt", tai, t); RunAnswerTests(dir, "sizes.txt", tai, t); RunAnswerTests(dir, "sides.txt", tai, t); }},
      {"body", [&]() { RunBodyTests(dir, tai, t); }},
      {"feel", [&]() { RunBodyTests(dir, tai, t, "feel.txt"); }},  //sensations (World.h SENSATIONS)
      {"cause", [&]() { RunBodyTests(dir, tai, t, "cause.txt"); }},  //what reaches a body, injuries (World.h WHAT REACHES THE BODY)
      {"primes", [&]() { RunBodyTests(dir, tai, t, "primes.txt"); }},  //every semantic prime, by what the mind does with it
      {"vouch", [&]() { RunBodyTests(dir, tai, t, "vouch.txt"); }},  //trust passed on and taken back, and what shows who's talking
      {"raised", [&]() { RunBodyTests(dir, tai, t, "raised.txt"); }},  //one parent, rules from strangers, jokes and promises (World.h STANDING, TENTATIVE), who it is (TAI.h)
      {"trust", [&]() { RunBodyTests(dir, tai, t, "trust.txt"); }},  //whose word to take, what doings leave behind (World.h STANDING, AUDIT, LEFT BEHIND)
      {"lies", [&]() { RunBodyTests(dir, tai, t, "lies.txt"); }},  //why someone lied, and was it worth it (World.h WHY THEY LIED)
      {"minds", [&]() { RunBodyTests(dir, tai, t, "minds.txt"); }},  //what others value and would mind (World.h WHAT OTHERS MIND)
      {"reasons", [&]() { RunBodyTests(dir, tai, t, "reasons.txt"); }},  //is it really why they lied (World.h IS IT REALLY WHY)
      {"costs", [&]() { RunBodyTests(dir, tai, t, "costs.txt"); }},  //silence or a lie, owning up, losses, what choices say (World.h SILENCE OR A LIE)
      {"argues", [&]() { RunBodyTests(dir, tai, t, "argues.txt"); }},  //lessons, reasons followed, what each knew, being argued with (World.h WHAT PEOPLE MIND, OBJECTING)
      {"phrases", [&]() { RunBodyTests(dir, tai, t, "phrases.txt"); }},  //a word's meaning had from what's said with it, and saying one is doing it (TAI.h BY WHAT'S SAID WITH IT, World.h SAYING ONE)
      {"worth", [&]() { RunBodyTests(dir, tai, t, "worth.txt"); }},  //what a laugh is worth, holding out, and a reason's expected value (World.h BEING FUNNY, SILENCE OR A LIE, DOES IT FOLLOW)
      {"tends", [&]() { RunBodyTests(dir, tai, t, "tends.txt"); }},  //what people tend to do, how good a reason is, answering by who asks (World.h WHAT THEY TEND TO DO, SILENCE OR A LIE)
      {"objects", [&]() { RunBodyTests(dir, tai, t, "objects.txt"); }},  //sad and afraid, reasons that follow, asking first, objecting (World.h OBJECTING)
      {"choices", [&]() { RunBodyTests(dir, tai, t, "choices.txt"); }},  //firm values, and what someone should do (World.h FIRM, CHOOSING BY VALUES)
      {"everyday", [&]() { RunBodyTests(dir, tai, t, "everyday.txt"); }},  //rules applied, what's left, whose word it is (World.h EVERYDAY STEPS)
      {"lesson", [&]() { RunLessonTests(dir, tai, t); }},
      {"interrupt", [&]() { RunInterruptTests(tai, t); }},
      {"net", [&]() { RunNetTests(dir, tai, t); }}};
    bool any = false;
    for (auto& [name, run] : parts) {
      if (!section.empty() && section != name) { continue; }
      any = true;
      run();
      tree = dict;
      if (name != "parse" && name != "mirror" && name != "tree") { tai.Forget(); }
    }
    if (!any) { std::cerr << "no test section " << section << "\n"; return 1; }
    std::cout << t.pass << " passed, " << t.fail << " failed\n";
    return t.fail ? 1 : 0;
  }
  //Verbose output (the chart, the timeline) goes through Translate's verbose flag; the API's calls are quiet
  if (!sentence.empty()) {
    std::cout << Translate(sentence, verbose, learn) << "\n";
    return learn && !tai.Save() ? 1 : 0;
  }
  std::string line;
  while (std::cout << "> " << std::flush && std::getline(std::cin, line)) {
    if (line == "quit" || line == "exit") { break; }
    std::cout << Translate(line, verbose, learn) << "\n";
  }
  return learn && !tai.Save() ? 1 : 0;
}
