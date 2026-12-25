#pragma once
#include <functional>
#include <ranges>
#include "Code.h"
#include "Sheets.h"

/******************** ADDRESSES ***********************/
/* A page's links are from where it is: ../a?b#c on http://x.org/d/e/f is http://x.org/d/a?b#c. As browsers work it out
   (the URL standard). PROBLEM: a name in other letters than English's (é.org) is left as it is, not made xn-- */
struct Address {
  std::string how, who, path, ask, at;   //http, x.org:80, /d/e, ?b, #c
  bool host = false, flat = false;       //has a //; its path isn't parts (mailto:)
  static bool Known(const std::string& h) { return h == "http" || h == "https" || h == "ftp" || h == "file" || h == "ws" || h == "wss"; }
  static std::string Way(const std::string& s) {  //http: at its start, "" if none
    size_t i = 0;
    while (i < s.size() && (std::isalnum((unsigned char)s[i]) || (i && std::strchr("+-.", s[i])))) { i++; }
    return i && i < s.size() && s[i] == ':' && Markup::Alpha(s[0]) ? Markup::Lower(s.substr(0, i)) : "";
  }
  static std::string Coded(const std::string& s, const char* no) {  //what can't be in it, as %20
    std::string o;
    for (unsigned char c : s) { if (c <= 0x20 || c >= 0x7F || std::strchr(no, c)) { char b[4]; std::snprintf(b, sizeof b, "%%%02X", c); o += b; } else { o += char(c); } }
    return o;
  }
  static std::string Decoded(const std::string& s) {
    std::string o;
    for (size_t i = 0; i < s.size(); i++) { if (s[i] == '%' && i + 2 < s.size() && std::isxdigit((unsigned char)s[i + 1]) && std::isxdigit((unsigned char)s[i + 2])) { o += char(std::stoi(s.substr(i + 1, 2), nullptr, 16)); i += 2; } else { o += s[i]; } }
    return o;
  }
  static std::string Straight(const std::string& p, bool known) {  //. and .. worked out
    std::vector<std::string> v;
    size_t i = 1;
    for (;;) {
      size_t e = i;
      while (e < p.size() && p[e] != '/') { e++; }
      const std::string s = p.substr(std::min(i, p.size()), e - i), l = Markup::Lower(s);
      const bool last = e >= p.size(), one = l == "." || l == "%2e", two = l == ".." || l == ".%2e" || l == "%2e." || l == "%2e%2e";
      if (two) { if (!v.empty()) { v.pop_back(); } }
      if (one || two) { if (last) { v.push_back(""); } } else { v.push_back(s); }
      if (last) { break; }
      i = e + 1;
    }
    std::string o;
    for (const std::string& s : v) { o += "/" + s; }
    return o;
  }
  static Address Cut(std::string s) {  //one whole, or what's there of one
    Address a;
    a.how = Way(s);
    if (!a.how.empty()) { s = s.substr(a.how.size() + 1); }
    if (const size_t h = s.find('#'); h != std::string::npos) { a.at = s.substr(h); s.resize(h); }
    if (const size_t q = s.find('?'); q != std::string::npos) { a.ask = s.substr(q); s.resize(q); }
    a.path = s;
    return a;
  }
  void Who() {  //a host at the path's start: //x.org/
    size_t i = 2;
    if (Known(how) && how != "file") { while (i < path.size() && path[i] == '/') { i++; } }
    const size_t e = std::min(path.find('/', i), path.size());
    who = path.substr(i, e - i);
    path = path.substr(e);
    host = true;
    if (Known(how)) {
      const size_t at_ = who.rfind('@');
      std::string h = Decoded(at_ == std::string::npos ? who : who.substr(at_ + 1));
      h = Markup::Lower(h);
      const std::string port = how == "http" || how == "ws" ? ":80" : how == "https" || how == "wss" ? ":443" : how == "ftp" ? ":21" : "";
      if (h.ends_with(':')) { h.pop_back(); }
      if (!port.empty() && h.ends_with(port)) { h.resize(h.size() - port.size()); }
      who = (at_ == std::string::npos ? "" : who.substr(0, at_ + 1)) + h;
    }
  }
  std::string Str() const { return how + ":" + (host ? "//" + who : "") + path + ask + at; }
  static std::string Join(const std::string& base, std::string s) {
    while (!s.empty() && (unsigned char)s.back() <= 0x20) { s.pop_back(); }
    size_t b = 0;
    while (b < s.size() && (unsigned char)s[b] <= 0x20) { b++; }
    s = s.substr(b);
    std::erase_if(s, [](char c) { return c == '\t' || c == '\n' || c == '\r'; });
    Address a = Cut(s), f = base.empty() ? Address() : Cut(base);
    if (!f.how.empty() && f.path.starts_with("//")) { f.Who(); }
    if (a.how.empty() && f.how.empty()) { return s; }  //nowhere to go from
    const std::string how = a.how.empty() ? f.how : a.how;
    const bool known = Known(how);
    if (known) { for (char& c : a.path) { if (c == '\\') { c = '/'; } } }
    if (!a.how.empty() && known && a.how == f.how && f.host && !a.path.starts_with("//")) { a.how.clear(); }  //http:x, as if x
    if (!a.how.empty()) {
      if (a.path.starts_with("//") || (known && how != "file")) { if (!a.path.starts_with("//")) { a.path = (a.path.starts_with("/") ? "/" : "//") + a.path; } a.Who(); }
      else if (known) { a.host = true; if (!a.path.starts_with("/")) { a.path = "/" + a.path; } }
      else { a.flat = !a.path.starts_with("/"); }
    }
    else if (f.path.empty() || f.path[0] == '/' || f.host) {
      a.how = how;
      if (a.path.starts_with("//")) { a.Who(); }
      else {
        a.host = f.host;
        a.who = f.who;
        if (a.path.empty()) { a.path = f.path; if (a.ask.empty() && s.substr(0, s.find('#')).find('?') == std::string::npos) { a.ask = f.ask; } }
        else if (a.path[0] != '/') { a.path = f.path.substr(0, f.path.rfind('/') + 1) + a.path; if (a.path[0] != '/') { a.path = "/" + a.path; } }
      }
    }
    else { return s.starts_with("#") ? f.how + ":" + f.path + f.ask + s : s; }  //from mailto:x nothing can be reached
    if (known && a.path.empty()) { a.path = "/"; }
    if (a.flat) { a.path = Bare(a.path); }
    else { if (!a.path.empty()) { a.path = Straight(a.path, known); } a.path = Coded(a.path, "\"#<>?`{}^|"); }
    a.ask = Coded(a.ask, known ? "\"#<>'" : "\"#<>");
    if (a.at.size() > 1) { a.at = "#" + Coded(a.at.substr(1), "\"<>`"); }
    return a.Str();
  }
  static std::string Bare(const std::string& s) { std::string o; for (unsigned char c : s) { if (c < 0x20 || c >= 0x7F) { char b[4]; std::snprintf(b, sizeof b, "%%%02X", c); o += b; } else { o += char(c); } } return o; }
};

/******************** WEB PAGES ***********************/
/* What a page marked up with tags means, a style sheet too, and both written back (Tai::ReadCode/WriteCode go here for a
   language whose blocks are marked by tags, and for a style language). A page's tree (Markup.h) is made a term by rows
   (Data/code/HTML.txt, element: TAG ATTRIBUTES = MEANING, what's in it after the slots): web-page(page-title("A"),
   page-heading(1, "A"), text-paragraph("see ", link-to("b.html", "this"))). An element with no row is other-part(NAME, ...).
   Spaces are as they'd be shown. What no row has is a mark beside the meaning: attributes, comments, the doctype.
   PAGE: what one gives a reader: its title, text as shown, headings, links */
struct PageLang {
  struct Row {
    std::string tag;
    struct Want { std::string name, val, slot; };  //val: only with this (lower case); slot: what it's called in the meaning
    std::vector<Want> attrs;
    uint32_t head = 0;
    std::vector<std::string> args;   //numbers and slots
  };
  std::string name, err;
  Markup m;
  std::vector<Row> rows;
  std::map<std::string, std::vector<int>> of;  //tag => its rows
  std::vector<CodeMark> marks;
  bool style = false;                //a style sheet, not a page

  bool Fail(const std::string& e) { if (err.empty()) { err = e; } return false; }
  static uint32_t C(const std::string& k) { return CodeLang::Concept(k); }
  static uint32_t Sym(const std::string& s) { return MkSym(syms.Get(s)); }
  static uint32_t App(uint32_t h, const std::vector<uint32_t>& a) { return a.empty() ? h : MkApp(h, a); }
  static std::string Quote(const std::string& s) { std::string o = "\""; for (char c : s) { if (c == '"' || c == '\\') { o += '\\'; } if (c == '\n') { o += "\\n"; } else if (c == '\t') { o += "\\t"; } else { o += c; } } return o + '"'; }
  static uint32_t Q(const std::string& s) { return Sym(Quote(s)); }
  static bool IsText(uint32_t t) { return CodeLang::Raw(t).starts_with('"'); }
  static std::string Text(uint32_t t) {
    const std::string q = CodeLang::Raw(t);
    if (!q.starts_with('"')) { return q; }
    std::string o;
    for (size_t i = 1; i + 1 < q.size(); i++) { if (q[i] == '\\' && i + 2 < q.size()) { i++; o += q[i] == 'n' ? '\n' : q[i] == 't' ? '\t' : q[i]; } else { o += q[i]; } }
    return o;
  }
  static uint32_t Head(uint32_t t) { return CodeLang::HeadOf(t); }
  static std::vector<uint32_t> Args(uint32_t t) { const Term x = terms.Get(t); return x.k == TK::App ? std::vector<uint32_t>(x.args.begin() + 1, x.args.end()) : std::vector<uint32_t>(); }
  static bool Is(uint32_t t, const char* k) { return CodeLang::Is(Head(t), k); }

  /******************** LOADING ***********************/
  bool ReadRow(const std::string& l) {  //a href=U = link-to(U)
    const size_t eq = l.rfind(" = ");
    if (eq == std::string::npos) { return Fail("needs element: TAG ATTRIBUTES = MEANING: " + l); }
    Row r;
    std::stringstream w(l.substr(0, eq));
    w >> r.tag;
    std::set<std::string> slots;
    for (std::string x; w >> x;) {
      const size_t e = x.find('=');
      Row::Want a{x.substr(0, e)};
      if (e != std::string::npos) { const std::string v = x.substr(e + 1); if (v.starts_with('"')) { a.val = v.substr(1, v.size() - 2); } else { a.slot = v; slots.insert(v); } }
      r.attrs.push_back(a);
    }
    std::string s = CodeLang::Trim(l.substr(eq + 3));
    const size_t p = s.find('(');
    if (p != std::string::npos) { std::stringstream a(s.substr(p + 1, s.size() - p - 2)); for (std::string x; std::getline(a, x, ',');) { x = CodeLang::Trim(x); r.args.push_back(x); slots.erase(x); } s.resize(p); }
    r.head = C(s);
    if (!r.head) { return Fail("no concept " + s + " under computing"); }
    if (!slots.empty()) { return Fail("a slot isn't in both its form and its meaning: " + l); }
    of[r.tag].push_back(rows.size());
    rows.push_back(r);
    return true;
  }
  bool Load(const std::string& dir, uint32_t lang) {
    name = tree.Name(lang);
    style = tree.IsAnc(lang, CORE(style_language));
    if (style) { return C("style-rule") || Fail("the dictionary has nothing of style sheets"); }
    std::vector<std::string> ls;
    if (!m.Load(dir, name, &ls)) { m.plain = true; m.err.clear(); }  //one only told of: tags, and what's between them
    for (const std::string& l : ls) { if (!ReadRow(l)) { return false; } }
    return true;
  }

  /******************** SPACES AS SHOWN ***********************/
  /* Runs of spaces are one, none where a line starts or ends; how: what an element does to the line it's in. Each text's own
     as shown goes in clean; say (if given) is told of every piece in order: a text, a line's end, a gap in a row */
  enum Way { NOT, LINE, WITHIN, THING, BREAK, CELL, ASIDE };  //ASIDE: in the line, apart from what's beside it (a menu's items); not shown; on lines of its own; in the line; in it as one thing (a picture); ends the line; a table's cell
  struct Clean { std::vector<std::string> text; std::vector<int> got; };
  Way Usual(int n) const {
    const Markup::Node& x = m.ns[n];
    if (x.kind) { return m.In("drawing", x.s) ? THING : x.kind == 's' && m.In("drawing not shown", x.s) ? NOT : WITHIN; }
    if (m.In("not shown", x.s)) { return NOT; }
    if (m.In("break", x.s)) { return BREAK; }
    if (m.In("cell", x.s)) { return CELL; }
    return m.In("own line", x.s) ? LINE : m.In("one thing", x.s) ? THING : WITHIN;
  }
  bool Kept(int n) const { for (int a = m.ns[n].up; a > 0; a = m.ns[a].up) { if (!m.ns[a].kind && (m.In("spaces kept", m.ns[a].s) || m.In("as it is", m.ns[a].s))) { return true; } } return false; }
  void Spaces(int top, Clean& c, const std::function<Way(int)>& way, const std::function<bool(int)>& seen = {}, const std::function<void(const std::string&, Way)>& say = {}) const {
    c.text.assign(m.ns.size(), "");
    bool gap = true;  //a space here wouldn't be shown
    int last = -1;    //the text the line ends in so far
    auto end = [&] { if (last >= 0 && c.text[last].ends_with(' ')) { c.text[last].pop_back(); } last = -1; gap = true; };
    std::function<void(int, bool)> go = [&](int n, bool kept) {
      const Markup::Node& x = m.ns[n];
      if (x.k == Markup::Node::COMMENT) { return; }
      if (x.k == Markup::Node::TEXT) {
        if (seen && !seen(n)) { return; }
        std::string& o = c.text[n];
        if (kept) { o = x.s; if (!o.empty()) { gap = false; last = -1; } }
        else {
          for (char ch : x.s) { const bool sp = Markup::Space(ch); if (sp && gap) { continue; } o += sp ? ' ' : ch; gap = sp; }
          if (!o.empty()) { last = n; }
        }
        c.got.push_back(n);
        return;
      }
      const Way w = n == top ? LINE : way(n);
      if (w == NOT) { return; }
      if (w == BREAK || w == LINE || w == CELL) { end(); c.got.push_back(-1 - w); }
      if (w == THING && x.in.empty()) { gap = false; last = -1; return; }
      if (w == THING || w == ASIDE) { c.got.push_back(-1 - ASIDE); }
      const bool k = kept || (!x.kind && m.In("spaces kept", x.s));
      for (int i : x.in) { go(i, k); }
      if (w == LINE || w == CELL) { end(); c.got.push_back(-1 - w); }
      if (w == THING || w == ASIDE) { c.got.push_back(-1 - ASIDE); }
      if (w == THING) { gap = false; last = -1; }
    };
    go(top, false);
    end();
    if (say) { for (int n : c.got) { if (n < 0) { say("", Way(-1 - n)); } else if (!c.text[n].empty()) { say(c.text[n], WITHIN); } } }
  }

  /******************** A PAGE'S MEANING ***********************/
  Clean shown;
  void Mark(const std::string& where, const std::string& what, const std::string& val) { marks.push_back({where, what, val}); }
  static std::string Down(const std::string& where, int k) { return where.empty() ? std::to_string(k) : where + "." + std::to_string(k); }
  bool Through(int n) const {  //put back by the reader if it isn't written: what's in it is as if in what's round it
    const Markup::Node& x = m.ns[n];
    if (x.k != Markup::Node::ELEMENT || x.kind) { return false; }
    if (m.In("whole", x.s) || ((m.In("head", x.s) || m.In("body", x.s)) && x.up > 0 && m.ns[x.up].up == 0)) { return true; }
    if (x.s != m.One("rows") || !x.attrs.empty() || x.in.empty()) { return false; }
    bool row = false;
    for (int c : x.in) { if (m.ns[c].k == Markup::Node::ELEMENT) { row = m.In("row", m.ns[c].s); break; } }
    const int b = Sheets::Before(m, n);
    return row && !(b >= 0 && m.ns[b].s == x.s);
  }
  const Row* RowOf(int n) const {
    const auto it = of.find(m.ns[n].s);
    if (it == of.end() || m.ns[n].kind == 'm' || (m.ns[n].kind && !m.In("drawing", m.ns[n].s))) { if (it == of.end() || !m.In("formula", m.ns[n].s)) { return nullptr; } }
    for (int r : it->second) { if (std::ranges::all_of(rows[r].attrs, [&](const Row::Want& w) { const std::string* v = m.ns[n].Attr(w.name); return v && (w.val.empty() || Markup::Lower(*v) == w.val); })) { return &rows[r]; } }
    return nullptr;
  }
  void Parts(int n, const std::string& where, std::vector<uint32_t>& out, int& count, std::string& text, bool raw) {
    auto flush = [&] { if (!text.empty()) { out.push_back(Q(text)); text.clear(); count++; } };
    for (int c : m.ns[n].in) {
      const Markup::Node& x = m.ns[c];
      if (x.k == Markup::Node::TEXT) { text += raw ? x.s : shown.text[c]; continue; }
      if (x.k == Markup::Node::COMMENT) { Mark(Down(where, count + !text.empty()), "comment", x.s); continue; }
      if (Through(c)) {
        for (const auto& [a, v] : x.attrs) { if (m.In("whole", x.s) && m.In("told in language", a)) { flush(); out.push_back(MkApp(C("in-language"), {Q(v)})); } else { Mark(m.In("rows", x.s) ? Down(where, count) : x.s, a, v); } }
        Parts(c, where, out, count, text, false);
        continue;
      }
      flush();
      out.push_back(Mean(c, Down(where, count)));
      count++;
    }
  }
  uint32_t Mean(int n, const std::string& where) {
    const Markup::Node& x = m.ns[n];
    const Row* r = RowOf(n);
    std::vector<uint32_t> a;
    if (!r) { a.push_back(Q(x.s)); }
    else { for (const std::string& s : r->args) { const auto w = std::ranges::find(r->attrs, s, &Row::Want::slot); a.push_back(w == r->attrs.end() ? Sym(s) : Q(*x.Attr(w->name))); } }
    for (const auto& [k, v] : x.attrs) {
      if (r && std::ranges::any_of(r->attrs, [&](const Row::Want& w) { return w.name == k; })) { continue; }
      if (m.In("told in language", k) && !m.In("alone", x.s)) { a.push_back(MkApp(C("in-language"), {Q(v)})); } else { Mark(where, k, v); }
    }
    const bool raw = !x.kind && (m.In("as it is", x.s) || m.In("words only", x.s) || m.In("to the end", x.s));
    if (r && CodeLang::Is(r->head, "looks-given")) {  //its rules, if they're read whole
      Sheets s;
      std::string css;
      for (int c : x.in) { css += m.ns[c].s; }
      s.Read(css);
      std::vector<uint32_t> rs;
      for (const Sheets::Rule& q : s.rules) { rs.push_back(MeanRule(q)); }
      if (!s.left) { a.insert(a.end(), rs.begin(), rs.end()); return App(r->head, a); }
    }
    int count = 0;
    std::string text;
    Parts(n, where, a, count, text, raw);
    if (!text.empty()) { a.push_back(Q(text)); }
    return App(r ? r->head : C("other-part"), a);
  }
  Program Read(const std::string& text) {
    Program p;
    p.lang = name;
    marks.clear();
    if (style) {
      Sheets s;
      s.Read(text);
      std::vector<uint32_t> a;
      for (const Sheets::Rule& r : s.rules) { a.push_back(MeanRule(r)); }
      if (s.left) { marks.push_back({"", "left out", std::to_string(s.left)}); }
      p.term = MkApp(C("style-sheet"), a);
      p.marks = marks;
      return p;
    }
    m.Read(text);
    if (!m.plain && (m.old || Markup::Lower(CodeLang::Trim(m.doctype)) != "html")) { Mark("", "doctype", m.doctype); }
    shown = {};
    Spaces(0, shown, [&](int n) { return Usual(n) == NOT ? LINE : Usual(n); });
    std::vector<uint32_t> a;
    int count = 0;
    std::string left;
    //what isn't shown doesn't end a line for what is: read again without it
    Clean seen;
    Spaces(0, seen, [&](int n) { return Usual(n); });
    for (int n : seen.got) { if (n >= 0) { shown.text[n] = seen.text[n]; } }
    Parts(0, "", a, count, left, false);
    if (!left.empty()) { a.push_back(Q(left)); }
    p.term = MkApp(C("web-page"), a);
    p.marks = marks;
    return p;
  }

  /******************** A STYLE SHEET'S MEANING ***********************/
  static uint32_t MeanOne(const Sheets::One& o) {
    using O = Sheets::One;
    switch (o.k) {
      case O::ANY: return C("any-element");
      case O::SELF: return C("itself-chosen");
      case O::TAG: return MkApp(C("every-element"), {Q(o.s)});
      case O::ID: return MkApp(C("called-by"), {Q(o.s)});
      case O::CLASS: return MkApp(C("of-class"), {Q(o.s)});
      case O::PIECE: return MkApp(C("piece-of-it"), o.v.empty() ? std::vector<uint32_t>{Q(o.s)} : std::vector<uint32_t>{Q(o.s), Q(o.v)});
      case O::ATTR: return MkApp(C("with-attribute"), o.op.empty() ? std::vector<uint32_t>{Q(o.s)} : std::vector<uint32_t>{Q(o.s), Q(o.op + (o.loose ? "i" : "")), Q(o.v)});
      case O::STATE: break;
    }
    std::vector<uint32_t> a = {Q(o.s)};
    if (!o.v.empty()) { a.push_back(Q(o.v)); }
    for (const Sheets::Sel& s : o.in) { a.push_back(MeanSel(s)); }
    return MkApp(C("in-state"), a);
  }
  static uint32_t MeanSel(const Sheets::Sel& s) {
    uint32_t t = 0;
    for (int i = 0; i < s.all.size(); i++) {
      std::vector<uint32_t> a;
      for (const Sheets::One& o : s.all[i]) { a.push_back(MeanOne(o)); }
      const uint32_t x = a.size() == 1 ? a[0] : MkApp(C("both-chosen"), a);
      const char h = s.how[i];
      const uint32_t k = C(h == '>' ? "right-inside" : h == '+' ? "right-after" : h == '~' ? "later-beside" : "inside-of");
      t = i ? MkApp(k, {x, t}) : h == ' ' ? x : MkApp(k, {x});
    }
    return t;
  }
  static uint32_t MeanRule(const Sheets::Rule& r) {
    std::vector<uint32_t> a;
    if (!r.at.empty()) { if (r.at != "media" || !r.block) { a.push_back(Q(r.at)); } a.push_back(Q(r.when)); }
    else { std::vector<uint32_t> s; for (const Sheets::Sel& x : r.of) { s.push_back(MeanSel(x)); } a.push_back(s.size() == 1 ? s[0] : MkApp(C("any-chosen"), s)); }
    for (const Sheets::Look& l : r.looks) { a.push_back(MkApp(C(l.firm ? "look-firmly" : "look-as"), {Q(l.name), Q(l.val)})); }
    for (const Sheets::Rule& x : r.in) { a.push_back(MeanRule(x)); }
    return MkApp(C(r.at.empty() ? "style-rule" : !r.block ? "style-line" : r.at == "media" ? "only-when-shown" : "style-block"), a);
  }

  /******************** WRITING ***********************/
  std::string out;
  int drawn = 0;  //in how many drawings
  std::map<std::string, std::vector<const CodeMark*>> had;
  static std::string Safe(const std::string& s, bool attr) {
    std::string o;
    for (size_t i = 0; i < s.size(); i++) {
      const char c = s[i];
      if (c == '&') { o += "&amp;"; }
      else if (c == '<' && !attr) { o += "&lt;"; }
      else if (c == '>' && !attr) { o += "&gt;"; }
      else if (c == '"' && attr) { o += "&quot;"; }
      else if (s.compare(i, 2, "\xC2\xA0") == 0) { o += "&nbsp;"; i++; }
      else { o += c; }
    }
    return o;
  }
  static std::string Attr(const std::string& n, const std::string& v) { return " " + n + (v.empty() ? "" : "=\"" + Safe(v, true) + "\""); }
  void Line(int in) { while (out.ends_with(' ')) { out.pop_back(); } if (!out.empty() && !out.ends_with('\n')) { out += '\n'; } out += std::string(std::min(in, 20) * 2, ' '); }
  void Notes(const std::string& where) { if (const auto it = had.find(where); it != had.end()) { for (const CodeMark* k : it->second) { if (k->what == "comment") { out += "<!--" + k->val + "-->"; } } } }
  bool WriteParts(const std::vector<uint32_t>& a, size_t from, const std::string& where, int in, bool kept, const std::string& raw, bool lines) {
    int count = 0;
    for (size_t i = from; i < a.size(); i++, count++) {
      const std::string w = Down(where, count);
      Notes(w);
      if (IsText(a[i])) { const std::string s = Text(a[i]); out += !raw.empty() && !m.In("words only", raw) ? s : Safe(s, false); continue; }
      if (!raw.empty()) { return Fail("there's more than text in " + raw); }
      if (!WriteOne(a[i], w, in, kept, lines)) { return false; }
    }
    Notes(Down(where, count));
    return true;
  }
  bool WriteOne(uint32_t t, const std::string& where, int in, bool kept, bool lines) {
    const std::vector<uint32_t> a = Args(t);
    std::string tag, attrs;
    size_t at = 0;
    if (Is(t, "other-part")) { if (a.empty() || !IsText(a[0])) { return Fail("a part with no name"); } tag = Text(a[0]); at = 1; }
    for (const Row& r : rows) {
      if (!tag.empty()) { break; }
      if (r.head != Head(t) || a.size() < r.args.size()) { continue; }
      std::string s;
      bool ok = true;
      for (const Row::Want& w : r.attrs) { if (w.slot.empty()) { s += Attr(w.name, w.val); continue; } const uint32_t v = a[std::ranges::find(r.args, w.slot) - r.args.begin()]; ok &= IsText(v); s += Attr(w.name, Text(v)); }
      for (int i = 0; i < r.args.size(); i++) { ok &= std::ranges::any_of(r.attrs, [&](const Row::Want& w) { return w.slot == r.args[i]; }) || CodeLang::Raw(a[i]) == r.args[i]; }
      if (ok) { tag = r.tag; attrs = s; at = r.args.size(); }
    }
    if (tag.empty()) { return Fail("I have no way to say " + TermStr(Head(t)) + " in " + name); }
    if (at < a.size() && Is(a[at], "in-language")) { attrs += Attr(m.One("told in language"), Text(Args(a[at])[0])); at++; }
    if (const auto it = had.find(where); it != had.end()) { for (const CodeMark* k : it->second) { if (k->what != "comment") { attrs += Attr(k->what, k->val); } } }
    const bool own = !kept && !drawn && (lines || m.plain || m.In("own line", tag) || m.In("cell", tag)), alone = !drawn && m.In("alone", tag);
    if (own && !m.plain) { Line(in); }
    out += "<" + tag + attrs + ">";
    if (alone) { if (own && at == a.size()) { out += "\n"; } return at == a.size() || Fail(tag + " can't have anything in it"); }
    const bool draws = m.In("drawing", tag) || m.In("formula", tag), open = m.In("to the end", tag), raw = !drawn && (m.In("as it is", tag) || m.In("words only", tag) || open), css = Is(t, "looks-given") && at < a.size() && !IsText(a[at]);
    drawn += draws;
    if (css) { out += "\n"; for (size_t i = at; i < a.size(); i++) { if (!WriteRule(a[i], in + 1)) { return false; } } }
    else {
      if ((m.In("first newline dropped", tag) || m.In("newline dropped too", tag)) && at < a.size() && Text(a[at]).starts_with('\n')) { out += "\n"; }
      if (!WriteParts(a, at, where, in + 1, kept || m.In("spaces kept", tag), raw ? tag : "", false)) { return false; }
    }
    drawn -= draws;
    if (open) { return true; }  //it has no end
    if (own && !m.plain && out.ends_with('\n') && !raw && !m.In("spaces kept", tag)) { Line(in); }
    out += "</" + tag + ">";
    if (own && !m.plain) { out += "\n"; }
    return true;
  }
  //How a rule, or what one chooses, is written
  bool WriteSel(uint32_t t, std::string& o) {
    const std::vector<uint32_t> a = Args(t);
    auto text = [&](int i) { return i < a.size() ? Text(a[i]) : ""; };
    auto list = [&](int from, const char* by) { for (int i = from; i < a.size(); i++) { if (i > from) { o += by; } if (!WriteSel(a[i], o)) { return false; } } return true; };
    if (Is(t, "any-element")) { o += "*"; return true; }
    if (Is(t, "itself-chosen")) { o += "&"; return true; }
    if (Is(t, "every-element")) { o += Sheets::Escaped(text(0)); return true; }
    if (Is(t, "called-by")) { o += "#" + Sheets::Escaped(text(0)); return true; }
    if (Is(t, "of-class")) { o += "." + Sheets::Escaped(text(0)); return true; }
    if (Is(t, "piece-of-it")) { o += "::" + text(0) + (a.size() > 1 ? "(" + text(1) + ")" : ""); return true; }
    if (Is(t, "with-attribute")) {
      std::string op = text(1), v;
      const bool loose = op.ends_with('i');
      if (loose) { op.pop_back(); }
      for (char c : text(2)) { if (c == '"' || c == '\\') { v += '\\'; } if (c == '\n') { v += "\\a "; } else { v += c; } }
      o += "[" + Sheets::Escaped(text(0)) + (op.empty() ? "" : op + "\"" + v + "\"" + (loose ? " i" : "")) + "]";
      return true;
    }
    if (Is(t, "in-state")) { o += ":" + Sheets::Escaped(text(0)); if (a.size() == 1) { return true; } o += "("; if (IsText(a[1])) { o += text(1); } else if (!list(1, ", ")) { return false; } o += ")"; return true; }
    if (Is(t, "both-chosen")) { return list(0, ""); }
    if (Is(t, "any-chosen")) { return list(0, ", "); }
    const char* how = Is(t, "inside-of") ? " " : Is(t, "right-inside") ? " > " : Is(t, "right-after") ? " + " : Is(t, "later-beside") ? " ~ " : nullptr;
    if (!how || a.empty()) { return Fail("I have no way to choose by " + TermStr(t)); }
    if (a.size() == 1) { o += std::string(how).substr(1); return WriteSel(a[0], o); }
    if (!WriteSel(a[1], o)) { return false; }
    o += how;
    return WriteSel(a[0], o);
  }
  bool WriteRule(uint32_t t, int in) {
    const std::vector<uint32_t> a = Args(t);
    const std::string pad(in * 2, ' ');
    if (Is(t, "look-as") || Is(t, "look-firmly")) { if (a.size() != 2) { return Fail("a look needs a name and a value"); } out += pad + (Text(a[0]).starts_with("--") ? Text(a[0]) : Sheets::Escaped(Text(a[0]))) + ": " + Text(a[1]) + (Is(t, "look-firmly") ? " !important" : "") + ";\n"; return true; }
    auto when = [&](int i) { return i < a.size() && !Text(a[i]).empty() ? " " + Text(a[i]) : ""; };
    size_t at = 0;
    if (Is(t, "style-line")) { out += pad + "@" + when(0).substr(1) + when(1) + ";\n"; return true; }
    if (Is(t, "only-when-shown")) { out += pad + "@media" + when(0); at = 1; }
    else if (Is(t, "style-block") && a.size() > 1) { out += pad + "@" + when(0).substr(1) + when(1); at = 2; }
    else if (Is(t, "style-rule") && !a.empty()) { std::string s; if (!WriteSel(a[0], s)) { return false; } out += pad + s; at = 1; }
    else { return Fail("I have no way to say " + TermStr(Head(t)) + " in a style sheet"); }
    out += " {\n";
    for (; at < a.size(); at++) { if (!WriteRule(a[at], in + 1)) { return false; } }
    out += pad + "}\n";
    return true;
  }
  std::string Write(const Program& p) {
    out.clear();
    had.clear();
    if (style) {
      if (!Is(p.term, "style-sheet")) { Fail("it isn't a style sheet"); return ""; }
      for (uint32_t r : Args(p.term)) { if (!WriteRule(r, 0)) { return ""; } }
      return out.empty() ? "\n" : out;
    }
    if (!Is(p.term, "web-page")) { Fail("it isn't a page"); return ""; }
    for (const CodeMark& k : p.marks) { had[k.where].push_back(&k); }
    std::vector<uint32_t> a = Args(p.term);
    std::map<std::string, std::string> at;   //the page's own three: written if there's something to say of them
    std::string type = m.plain ? "" : "html";
    for (const CodeMark& k : p.marks) { if (k.where.empty()) { type = k.val; } else if (!std::isdigit((unsigned char)k.where[0])) { at[k.where] += Attr(k.what, k.val); } }
    had.erase("");
    if (!type.empty()) { out += "<!doctype " + CodeLang::Trim(type) + ">\n"; }
    const std::string whole = m.One("whole"), head = m.One("head"), body = m.One("body");
    size_t from = 0;
    if (!a.empty() && Is(a[0], "in-language")) { at[whole] = Attr(m.One("told in language"), Text(Args(a[0])[0])) + at[whole]; from = 1; }
    if (!at[whole].empty()) { out += "<" + whole + at[whole] + ">\n"; }
    if (!at[head].empty()) { out += "<" + head + at[head] + ">\n"; }
    //what belongs to the head first, a line each; then the body
    size_t n = from;
    auto in = [&](uint32_t t, const char* g) { if (IsText(t) || m.plain) { return false; } if (Is(t, "other-part")) { return m.In(g, Text(Args(t)[0])); } return std::ranges::any_of(rows, [&](const Row& r) { return r.head == Head(t) && m.In(g, r.tag); }); };
    auto inhead = [&](uint32_t t) { return in(t, "in head") && (!in(t, "unscripted") || std::ranges::all_of(Args(t), [&](uint32_t x) { return in(x, "in head"); })); };
    while (n < a.size() && inhead(a[n])) { n++; }
    const bool told = n < a.size() && in(a[n], "in head");  //it would be taken for the head's
    int count = 0;
    for (size_t i = from; i < a.size(); i++, count++) {
      if (i == n && (told || !at[body].empty() || !at[head].empty())) { out += "<" + body + at[body] + ">\n"; at[body].clear(); }
      const std::string w = std::to_string(count);
      Notes(w);
      if (IsText(a[i])) { out += Safe(Text(a[i]), false); }
      else if (!WriteOne(a[i], w, 0, false, i < n)) { return ""; }
    }
    if (n == a.size() && !at[body].empty()) { out += "<" + body + at[body] + ">\n"; }
    Notes(std::to_string(count));
    if (!out.ends_with('\n')) { out += '\n'; }
    return out;
  }

  /******************** WHAT A PAGE GIVES ***********************/
  struct Page {
    std::string title, language, about, address;  //address: what its links go from
    struct Heading { int level; std::string text; };
    struct Link { std::string text, url; };
    struct Picture { std::string text, url; };
    std::vector<Heading> headings;
    std::vector<Link> links;
    std::vector<Picture> pictures;
    std::string text;                 //as shown: a line for each thing on lines of its own, a tab between a row's cells
    std::vector<std::string> unread;  //style sheets it goes by that weren't here to read: what they'd hide is given
    std::string err;
  };
  static bool IsOne(const std::string& v, std::initializer_list<const char*> of_) { return std::ranges::any_of(of_, [&](const char* x) { return v == x; }); }
  Page Gives(const std::string& text, const std::string& address, const std::string& from) {
    Page g;
    m.Read(text);
    auto key = [&](const Row* r) { return r ? tree.Name(tree.senses[terms.Get(r->head).s].node) : std::string(); };
    std::vector<const Row*> row(m.ns.size(), nullptr);
    std::vector<std::string> what(m.ns.size());
    std::vector<int> order;  //as they stand in the page: a node made later can be before one made sooner
    std::vector<int> todo = {0};
    while (!todo.empty()) { const int n = todo.back(); todo.pop_back(); order.push_back(n); for (int c : m.ns[n].in | std::views::reverse) { todo.push_back(c); } }
    for (int n : order) { if (n && m.ns[n].k == Markup::Node::ELEMENT) { row[n] = RowOf(n); what[n] = key(row[n]); } }
    auto slot = [&](int n, int i) { const auto w = std::ranges::find(row[n]->attrs, row[n]->args[i], &Row::Want::slot); return w == row[n]->attrs.end() ? row[n]->args[i] : *m.ns[n].Attr(w->name); };
    g.address = address;
    for (int n : order) { if (what[n] == "addresses-from") { g.address = Address::Join(address, slot(n, 0)); break; } }
    //its style sheets, in their order: in it, or files beside it
    static const std::set<std::string> NAMES = {"display", "visibility", "float", "position", "white-space"};
    std::vector<Sheets> sheets;
    for (int n : order) {
      const std::string* media = n ? m.ns[n].Attr("media") : nullptr;
      if (media && !Sheets::Shown(*media)) { continue; }
      if (what[n] == "looks-given") { sheets.emplace_back(); std::string css; for (int c : m.ns[n].in) { css += m.ns[c].s; } sheets.back().Read(css); }
      if (what[n] != "looks-from") { continue; }
      const std::string u = Address::Decoded(slot(n, 0).substr(0, slot(n, 0).find_first_of("?#")));
      std::ifstream f;
      //only a file beside the page, or in a folder there: never up or away
      if (!from.empty() && !u.empty() && u[0] != '/' && u.find(':') == std::string::npos && u.find('\\') == std::string::npos && ("/" + u + "/").find("/../") == std::string::npos) { f.open(from + "/" + u); }
      if (!f.is_open()) { g.unread.push_back(slot(n, 0)); continue; }
      std::stringstream ss;
      ss << f.rdbuf();
      sheets.emplace_back();
      sheets.back().Read(ss.str());
    }
    Sheets::Sheet sheet;
    Sheets::tries = 0;
    for (const Sheets& s : sheets) { sheet.Add(s.rules, NAMES); }
    //how each element is laid out, from the top down
    std::vector<Way> way(m.ns.size(), WITHIN);
    std::vector<char> seen(m.ns.size(), 1), across(m.ns.size(), 0), off(m.ns.size(), 0);  //shown at all; its parts laid out side by side; not laid out
    for (int n : order) {
      const int up = std::max(0, m.ns[n].up);
      off[n] = off[up];
      seen[n] = seen[up];
      if (!n || m.ns[n].k != Markup::Node::ELEMENT) { continue; }
      way[n] = Usual(n);
      auto l = sheet.Of(m, n);
      const std::string d = l["display"].substr(0, l["display"].find(' '));
      if (d == "none") { way[n] = NOT; }
      else if (m.ns[n].Attr("hidden") && d.empty()) { way[n] = NOT; }
      else if (way[n] == BREAK || m.ns[n].kind) { }
      else if (IsOne(d, {"block", "flex", "grid", "list-item", "table", "flow-root", "table-row", "table-caption", "-webkit-box"})) { way[n] = LINE; }
      else if (d == "table-cell") { way[n] = CELL; }
      else if (IsOne(d, {"inline", "contents"})) { way[n] = Usual(n) == THING ? THING : Usual(n) == WITHIN || d == "contents" ? WITHIN : ASIDE; }
      else if (IsOne(d, {"inline-block", "inline-flex", "inline-grid", "inline-table"})) { way[n] = THING; }
      if ((way[n] == WITHIN || way[n] == THING || way[n] == ASIDE) && d != "contents" && !m.ns[n].kind && (across[up] || IsOne(l["float"], {"left", "right"}) || IsOne(l["position"], {"absolute", "fixed"}))) { way[n] = LINE; }
      if (d == "contents") { across[n] = across[up]; } else { across[n] = d.ends_with("flex") || d.ends_with("grid"); }
      if (const std::string v = l["visibility"]; v == "hidden" || v == "collapse") { seen[n] = 0; } else if (v == "visible") { seen[n] = 1; }
      off[n] |= way[n] == NOT;
    }
    Clean all;
    std::string line;
    int cell = 0;
    auto end = [&] { while (line.ends_with('\t') || line.ends_with(' ')) { line.pop_back(); } if (!line.empty()) { g.text += line + "\n"; } line.clear(); };
    Spaces(0, all, [&](int n) { return way[n]; }, [&](int n) { return seen[n]; }, [&](const std::string& s, Way w) {
      if (w == CELL) { if (++cell % 2 == 1 && !line.empty() && !line.ends_with('\t')) { line += '\t'; } return; }
      if (w == ASIDE) { if (!line.empty() && !Markup::Space(line.back())) { line += ' '; } return; }
      if (w != WITHIN) { end(); return; }
      line += s.substr(line.ends_with(' ') && s[0] == ' ');
    });
    end();
    auto said = [&](int top) {  //what one element holds, in a line
      std::string s;
      std::function<void(int)> go = [&](int n) {
        const Markup::Node& x = m.ns[n];
        if (x.k == Markup::Node::TEXT) { if (seen[n] && !off[n]) { s += all.text[n]; } return; }
        if (x.k == Markup::Node::COMMENT || off[n]) { return; }
        const bool apart = n != top && way[n] != WITHIN;
        if (apart) { s += ' '; }
        for (int c : x.in) { go(c); }
        if (apart) { s += ' '; }
      };
      go(top);
      return CodeLang::Trim(Sheets::Tidy(s));
    };
    auto called = [&](int n) {  //in words, or by the pictures in it, or what it's told to be called
      std::string s = said(n);
      std::function<void(int)> go = [&](int k) { if (what[k] == "picture-of" && row[k]->args.size() > 1 && !off[k]) { s += (s.empty() ? "" : " ") + slot(k, 1); } if (m.ns[k].kind == 's' && m.In("drawing named by", m.ns[k].s) && !m.ns[k].in.empty() && !off[m.ns[k].up]) { s += (s.empty() ? "" : " ") + m.ns[m.ns[k].in[0]].s; } for (int c : m.ns[k].in) { go(c); } };
      if (s.empty()) { go(n); }
      for (const std::string& a : m.Group("named by")) { if (const std::string* v = s.empty() ? m.ns[n].Attr(a) : nullptr) { s = *v; } }
      return CodeLang::Trim(s);
    };
    for (int n : order) {
      if (!n || m.ns[n].k != Markup::Node::ELEMENT) { continue; }
      if (const std::string* l = m.ns[n].Attr(m.One("told in language")); l && g.language.empty() && m.In("whole", m.ns[n].s)) { g.language = *l; }
      auto inside = [&] { std::string s; for (int c : m.ns[n].in) { s += m.ns[c].s; } std::string o; for (char c : s) { if (!Markup::Space(c)) { o += c; } else if (!o.empty() && o.back() != ' ') { o += ' '; } } return CodeLang::Trim(o); };
      if (what[n] == "page-title" && g.title.empty()) { g.title = inside(); }
      if (what[n] == "page-description" && g.about.empty()) { g.about = CodeLang::Trim(slot(n, 0)); }
      if (off[n]) { continue; }
      if (what[n] == "page-heading") { if (const std::string s = called(n); !s.empty()) { g.headings.push_back({std::atoi(row[n]->args[0].c_str()), s}); } }
      if (what[n] == "link-to" && seen[n]) { g.links.push_back({called(n), Address::Join(g.address, slot(n, 0))}); }
      if (what[n] == "picture-of" && seen[n]) { g.pictures.push_back({row[n]->args.size() > 1 ? CodeLang::Trim(slot(n, 1)) : "", Address::Join(g.address, slot(n, 0))}); }
    }
    return g;
  }
};

