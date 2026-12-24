
#pragma once
#include <cctype>

/*T can inherit this, and obtain some simple methods for parsing
  T must implement:
    Text(): returning an indexable string/char*
    I(): returning a working index into its string/char*
*/
template <typename T>
struct BasicParser {
  
  auto& ti() { return static_cast<T*>(this)->I(); }
  const auto& ti() const { return static_cast<const T*>(this)->I(); }
  decltype(auto) text() const { return static_cast<const T*>(this)->Text(); }

  char CV() const {
    return text()[ti()];
  }
  char VAt(const int s) const {
    return text()[ti() + s];
  }

  bool Is(const char v, int s = 0) const { return VAt(s) == v; }
  bool Not(const char v, int s = 0) const { return VAt(s) != v; }
  
  bool IsEof() const { return CV() == '\0'; }
  bool IsComment() const {
   return Is('/') && (Is('/', 1) || Is('*', 1));
  }
  void SkipComments () {
    if (IsComment()) { (ti())++;
      if (Is('/')) { 
        while (!IsEof() && Not('\n')) { (ti())++;}
        if (!IsEof()) { (ti())++; }
      } else if (Is('*')) { (ti())++;
        while (!IsEof() && !(Is('*') && Is('/', 1))) { (ti())++;}
        if (!IsEof()) { (ti()) += 2; }
      }
    }
  }
  
  bool IsSpace() const { return Is(' ') || Is('\t') || Is('\n') || Is('\r'); }
  void SkipSpace() {
    while (!IsEof() && IsSpace()) { (ti())++; }
  }

  void SkipDispensables() { 
   while (!IsEof() && (IsComment() || IsSpace())) {
    SkipComments();
    SkipSpace();
   }
  }
  
  auto Mark() const { return ti(); }

  bool IsLetter() const { return !IsEof() && std::isalpha(static_cast<unsigned char>(CV())); }
  void SkipLetters() { while(IsLetter()) { (ti())++; } }
  void SkipName() { while(IsLetter() || IsDigit() || Is('_')) { (ti())++; } }
  bool IsDigit() const { return !IsEof() && std::isdigit(static_cast<unsigned char>(CV())); }
  void SkipDigits() { while(IsDigit()) { (ti())++; } }
  
  bool IsNonAlphaNumSym() { 
    return !IsEof() && !(IsLetter() || IsDigit() || IsSpace());
  }
  void SkipNonAlphaNumSyms() {
    while(IsNonAlphaNumSym()) { (ti())++; }
  }
  bool IsOpSym() {
    return !IsEof() && !(IsLetter() || IsDigit() || IsSpace() || Is(';') || Is('_') || IsQuote());
  }
  void SkipOpSyms() { while(IsOpSym()) { (ti())++; } }
  
  bool IsQuote() const { return Is('"') || Is('\''); }
  //Skip a quoted literal ("..." or '...') including both quotes, \ escapes the next char
  //  (stops at the end of the line if it isn't closed)
  void SkipQuoted() {
    char q = CV(); (ti())++;
    while (!IsEof() && Not(q) && Not('\n')) {
      if (Is('\\') && !Is('\0', 1)) { (ti())++; }
      (ti())++;
    }
    if (Is(q)) { (ti())++; }
  }
  
  bool IsNonAlphaNum() const { return !IsEof() && !(IsLetter() || IsDigit()); }
  void SkipNonAlphaNums() { while(IsNonAlphaNum()) { (ti())++; } }

};
