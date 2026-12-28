#pragma once
#include "Source.h"

/******************** ARTICLES ***********************/
/* What a source of topics (Source.h, for: topics) says of a thing: the opening of its article, as sentences. Nothing here knows what
   they mean (TAI.h ARTICLES) */
struct Article {
  struct Line {
    std::string text;        //as written, its asides left out
    bool opens = false;      //the first of its paragraph
    uint32_t term = 0;       //what it was taken to mean
    std::string why;         //why it wasn't believed; "" it was
  };
  std::string topic, title, source, version;
  bool several = false;      //many things are called so
  std::vector<Line> lines;
  int Taken() const { return std::ranges::count_if(lines, [](const Line& l) { return l.why.empty(); }); }

  //Without what's in brackets, one space between words
  static std::string Tidy(const std::string& s) {
    std::string o;
    int deep = 0;
    for (char c : s) {
      if (c == '(' || c == '[') { deep++; continue; }
      if ((c == ')' || c == ']') && deep) { deep--; continue; }
      if (deep) { continue; }
      if (std::isspace((unsigned char)c)) { c = ' '; }
      if (c == ' ' && (o.empty() || o.back() == ' ')) { continue; }
      if (std::strchr(",.;:", c) && !o.empty() && o.back() == ' ') { o.pop_back(); }
      o += c;
    }
    return Source1::Trim(o);
  }
  /* The sentences of a text as written: they end at a point, unless it's after a letter alone, a word said short (short: Dr) or what
     follows isn't the start of one. A line that ends without one is a heading, or a note (For the character, see ...) */
  static std::vector<Line> Sentences(const std::string& text, const std::set<std::string>& shorts) {
    std::vector<Line> out;
    std::stringstream ss(text);
    for (std::string p; std::getline(ss, p);) {
      const std::string t = Tidy(p);
      bool opens = true;
      for (size_t i = 0, from = 0; i < t.size(); i++) {
        if (std::strchr(":;", t[i]) && i + 1 < t.size() && t[i + 1] == ' ') {  //two said together: each by itself
          out.push_back({t.substr(from, i - from) + ".", std::exchange(opens, false)});
          from = i + 2;
          continue;
        }
        if (!std::strchr(".!?", t[i])) { continue; }
        size_t e = i + 1;
        while (e < t.size() && (t[e] == '"' || t[e] == '\'')) { e++; }
        if (e < t.size() && (t[e] != ' ' || e + 1 >= t.size() || (!std::isupper((unsigned char)t[e + 1]) && t[e + 1] != '"'))) { continue; }
        const size_t w = t.find_last_of(" .", i ? i - 1 : 0), b = t.rfind(' ', i);
        const std::string last = t.substr(w == std::string::npos ? 0 : w + 1, i - (w == std::string::npos ? 0 : w + 1)), whole = t.substr(b == std::string::npos ? 0 : b + 1, i - (b == std::string::npos ? 0 : b + 1));
        if (t[i] == '.' && e < t.size() && ((last.size() == 1 && std::isalpha((unsigned char)last[0])) || shorts.contains(whole))) { continue; }
        out.push_back({t.substr(from, e - from), std::exchange(opens, false)});
        from = std::min(t.size(), e + 1);
      }
    }
    return out;
  }
};
