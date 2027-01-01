#pragma once
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <string>
#include <vector>

/******************** CONFIDENCE ***********************/
/* How sure the mind is of a belief, as a range lo..hi in 0..1 (Dempster-Shafer belief and plausibility):
     lo   how much the evidence supports it          (belief)
     hi   how much the evidence leaves possible      (1 - support for the opposite)
   0..1 nothing known either way, 1..1 certain, 0..0 certainly not, 0.6..1 told by someone fairly trusted.
   hi - lo is how much is still unknown; it narrows as evidence comes in, whichever way it goes.
   Evidence: each source that said it (or said the opposite) supports it by its trust. A source's trust is a range too
   (this mind 0.9..1, a person 0.6..0.9 until it learns better); only its sure part (lo) counts as support.
   Saying it again adds a little (REPEAT_W), not as much as another source would: repeating isn't independent.
   Independent sources add up: support = 1 - (1 - s1)(1 - s2)...
   For and against combine by Yager's rule: where they conflict, the conflict becomes ignorance, not a verdict.
   Word against word settles nothing: what isn't disproved stays plausible (hi >= its support), however many deny
   it. Only proof settles a disagreement (World.h PROOF): it overrules denials that don't refute it */
struct Sure {
  float lo = 0, hi = 1;

  bool Given() const { return lo >= 1; }
  bool Believed() const { return lo >= DECIDE; }  //more supported than not: said as true
  bool Doubted() const { return hi <= DECIDE; }   //more against than for: said as false
  bool operator==(const Sure&) const = default;

  std::string Str() const {
    char b[32];
    std::snprintf(b, sizeof b, "%g..%g", std::round(lo * 100) / 100, std::round(hi * 100) / 100);
    return b;
  }
  static bool Parse(const std::string& s, Sure& out) {  //0.6..1
    size_t d = s.find("..");
    if (d == std::string::npos) { return false; }
    char* e;
    out.lo = std::strtof(s.c_str(), &e);
    out.hi = std::strtof(s.c_str() + d + 2, nullptr);
    return out.lo >= 0 && out.lo <= out.hi && out.hi <= 1;
  }

  static constexpr float DECIDE = 0.5f;
};

inline constexpr Sure TRUST_SELF{0.9f, 1};      //this mind's own thoughts
inline constexpr Sure TRUST_PERSON{0.6f, 0.9f};  //someone talking to it, until it learns how far to trust them
inline constexpr Sure TRUST_PARENT{0.99f, 1};    //the first who talk to a mind that lives on (World.h STANDING); not 1: what's given needs no one's word
inline constexpr Sure TRUST_STRANGER{0.3f, 0.95f};  //whoever comes after them: heard, and audited
inline constexpr Sure TRUST_REFERENCE{0.8f, 0.95f};  //a reference work looked in (Wiktionary): edited, mostly right
inline constexpr Sure TRUST_ACCUSER{0.25f, 0.9f};    //whoever alleges it (an alleged thief): unknown, with a reason to say so
inline constexpr Sure GIVEN{1, 1};              //the dictionary as entered by hand: well accepted, source forgotten
constexpr float REPEAT_W = 0.25f;               //a source saying it again: counts as this much of another source
constexpr float CONFLICT_ASK = 0.25f;           //conflict above this is a contradiction worth asking about
constexpr float MERGE_AT = 0.5f;                //a generic belief this supported (lo) joins the dictionary
constexpr float TRUST_LOSS = 0.9f;              //a source outweighed in a contradiction: its trust scales by this

//Support from one source with trust t that said it n times: 1 - (1 - t)^(1 + REPEAT_W (n - 1))
inline float Support(const Sure& trust, int n) {
  return 1 - std::pow(1 - trust.lo, 1 + REPEAT_W * (std::max(n, 1) - 1));
}

//Independent supports together: 1 - (1 - a)(1 - b)
inline float Together(float a, float b) { return 1 - (1 - a) * (1 - b); }

/* Yager's rule for support f for a belief and a against it (each from its own evidence):
     conflict k = f a, left unknown     lo = f (1 - a)     hi = 1 - a (1 - f)
   (Dempster's rule divides by 1 - k, handing the conflict to the stronger side: a majority of denials would make
   a claim false. Here two people disagreeing just means it isn't known) */
inline Sure Combine(float f, float a) {
  return {f * (1 - a), 1 - a * (1 - f)};
}
inline float Conflict(float f, float a) { return f * a; }

/******************** SHARE ***********************/
/* How many of a kind something holds for, a range lo..hi of the fraction of its members (not how sure we are of
   it: that's Sure). From the words that say it (their share property in the dictionary):
     all dogs are animals, a dog is an animal   1..1       (a plain generic classifies: all)
     most dogs, usually                          0.5..1
     some dogs, sometimes, can                   0.01..0.99 (there are some; not said to be all)
     no dog, never                               0..0
   A parent link that holds for all members is IS-A: the kind inherits what the parent says (slots, expectations).
   One that holds for some isn't: some dogs are tools doesn't make every dog need a purpose */
struct Share {
  float lo = 1, hi = 1;

  float Mid() const { return (lo + hi) / 2; }  //a typical fraction: all 1, most 0.75
  bool All() const { return lo >= 1; }
  bool None() const { return hi <= 0; }
  bool Some() const { return lo > 0 && !All(); }  //there are some, and it isn't said to be all
  bool operator==(const Share&) const = default;
  std::string Str() const {
    char b[32];
    std::snprintf(b, sizeof b, "%g..%g", std::round(lo * 100) / 100, std::round(hi * 100) / 100);
    return b;
  }
  static bool Parse(const std::string& s, Share& out) {
    Sure t;
    if (!Sure::Parse(s, t)) { return false; }
    out = {t.lo, t.hi};
    return true;
  }
};
inline constexpr Share ALL{1, 1};
