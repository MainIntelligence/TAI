#pragma once
#include <fstream>
#include <iostream>
#include <map>
#include <sstream>
#include <string>

/******************** PERSONALITY (data) ***********************/
/* This mind's traits as read from Data/personality.txt: a value per trait (a personality scale in the dictionary:
   humor, warmth, ...), -1..1, and per situation how much it moves each. World.h PERSONALITY says how they're used */
struct Persona {
  std::map<std::string, double> base;                                 //trait => value
  std::map<std::string, std::map<std::string, double>> shifts;        //situation => trait => shift
  //Reads dir/personality.txt; a missing file leaves every trait at 0
  bool Load(const std::string& dir) {
    base.clear();
    shifts.clear();
    std::ifstream in(dir + "/personality.txt");
    if (!in) { return true; }
    std::string line;
    int n = 0;
    while (std::getline(in, line)) {
      n++;
      if (line.empty() || line.starts_with("//")) { continue; }
      std::istringstream ls(line);
      std::string kind, a, b;
      double v = 0;
      ls >> kind;
      if (kind == "trait" && (ls >> a >> v)) { base[a] = v; continue; }
      if (kind == "situation" && (ls >> a >> b >> v)) { shifts[a][b] = v; continue; }
      std::cerr << "personality.txt:" << n << ": can't read: " << line << "\n";
    }
    return true;
  }
};
inline Persona persona;  //this mind's (TAI.h Load)
