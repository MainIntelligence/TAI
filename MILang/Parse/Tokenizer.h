#pragma once
#include <string>
#include <vector>
#include "BasicParser.h"
#include "TokenIdent.h"
#include <iostream>

template <typename T>
struct Range {
  T begin;
  T end;
};

bool Unrecognized(const char * sym) {
  return NotAnOp(sym);
}

//Removes from argument until its a recognized symbol
std::string Partition(std::string& conc) {
  std::string ns;
  ns.push_back(conc.back());
  conc.pop_back();
  while (conc.size() > 1 && Unrecognized(conc.data())) {
    ns.insert(ns.begin(), conc.back());
    conc.pop_back();
  }
  return ns;
}

struct Tokenizer : public BasicParser<Tokenizer> {
  const char * text;
  std::vector<Range<int>> tokeni;
  int i = 0;

  int& I() { return i; }
  const int& I() const { return i; }
  const char * Text() const { return text; }

  Tokenizer(const char* txt) : text{txt} {}
  void setText(const char* txt) { text = txt; }

  /*Gives us a vector of ranges for each symbol in order, ignoring 
    whitespace & comments. 
    Note: operator symbols put side by side unseparated may register as one 
         single token -should separate unique functional tokens during iteration
  */
  
  void Tokenize(int i0, int ie){  i = i0;
    SkipDispensables();
    while (i < ie) {
      int begin = Mark();
      //Pass meaningful characters
      if(IsLetter() || Is('_')) { SkipName(); }
      else if (IsDigit()) { SkipDigits(); }
      else if (IsQuote()) { SkipQuoted(); } //string or char literal, one token
      else if (IsOpSym()) { SkipOpSyms(); 
        std::string s (&text[begin], Mark() - begin);
        while (s.size() > 1 && Unrecognized(s.data())) {
          std::string ns = Partition(s);
          tokeni.push_back(Range<int>{begin, begin + (int)s.size()});
          begin += (int)s.size();
          s = ns;
        }
      }
      else { i++; } //semicolons (always a token by themselves)
      
      tokeni.push_back({begin, Mark()});
      SkipDispensables();
    }
  }
  int totalTokens() { return tokeni.size(); }
  std::string getToken(int i) { 
    Range<int> range = tokeni[i];
    return std::string(&text[range.begin], range.end - range.begin);
  }
};
