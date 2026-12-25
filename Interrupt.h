#pragma once
#include <chrono>
#include <functional>

/******************** BEING INTERRUPTED ***********************/
/* Thinking is one thing at a time, on the mind's own thread, but what happens outside doesn't wait for it: someone speaks, something
   crashes. So long work (reading, proving, weighing what follows from what, finding words) looks up now and then (Poll), and asks
   whether what's happened is worth leaving it for (look: TAI.h Glance). If so it's left there and then (Interrupted, thrown up to where
   the thought began: Tai::Whole), what it had half done is undone (Undo.h), so the mind is as it was before the thought, and the thought
   is had again once what happened has been seen to.
     Hold      for as long as it lives nothing is left half done: what can't be undone (what came from the network, a correction)
   A mind with nothing watching (look unset) only ever tests one bool.
   PROBLEM: a thought left is begun again from its start, not from where it was; what it worked out on the way is lost, but for what's
   kept by the way (Math.h worked) */
struct Interrupted {};
struct Attention {
  std::function<bool()> look;  //has something happened worth leaving this for?
  bool on = false;             //look is asked
  int held = 0;                //not now
  long polls = 0;              //times looked, since Watch: tests leave a thought at its nth
  void Watch(std::function<bool()> f) { look = std::move(f); on = bool(look); polls = 0; }
  void Poll() {
    if (!on || held) { return; }
    polls++;
    if (look()) { throw Interrupted{}; }
  }
};
inline Attention attention;
struct Hold {
  Hold() { attention.held++; }
  ~Hold() { attention.held--; }
  Hold(const Hold&) = delete;
  Hold& operator=(const Hold&) = delete;
};
