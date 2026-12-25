#pragma once
#include <chrono>
#include <condition_variable>
#include <cstdint>
#include <deque>
#include <filesystem>
#include <fstream>
#include <functional>
#include <iostream>
#include <memory>
#include <mutex>
#include <string>
#include <thread>
#include <vector>

/******************** WAITING ELSEWHERE ***********************/
/* The mind is one thread: its concepts, meanings and situation belong to it alone, and it never waits. What has to wait (the
   network, the disk, someone typing) is an errand, done on a thread of its own that touches nothing of the mind: it's
   given copies, and gives back what the mind is to do with what came, which the mind does when it next looks (Take).
     Bell      rung when something has come, for a mind with nothing left to think about
     Errands   a line of errands, done one after another in the order given
     Ears      what's said to it, line by line, heard on a thread of its own */
struct Bell {
  std::mutex m;
  std::condition_variable c;
  bool rung = false;
  void Ring() { { std::lock_guard<std::mutex> l(m); rung = true; } c.notify_all(); }
  //Until it's rung, at most ms: was it? (only when there's nothing else to do)
  bool Wait(int64_t ms) {
    std::unique_lock<std::mutex> l(m);
    c.wait_for(l, std::chrono::milliseconds(ms), [&]() { return rung; });
    return std::exchange(rung, false);
  }
};

struct Errands {
  using Then = std::function<void()>;    //what the mind does with what came, on its own thread
  using Work = std::function<Then()>;
  struct Box {
    std::mutex m;
    std::condition_variable c;
    std::deque<Work> todo;
    std::deque<Then> done;
    int going = 0;                       //not back yet
    bool started = false;
  };
  std::shared_ptr<Box> box = std::make_shared<Box>();
  std::shared_ptr<Bell> bell;
  bool finishes = false;                 //what's begun is finished before the program ends (writing), or left (asking)
  bool byHand = false;                   //the tests: done only when told to (Go), on this thread

  explicit Errands(std::shared_ptr<Bell> b, bool f) : bell(std::move(b)), finishes(f) {}
  Errands(const Errands&) = delete;
  Errands& operator=(const Errands&) = delete;
  ~Errands() { if (finishes) { Finish(); } }

  void Do(Work w) {
    std::unique_lock<std::mutex> l(box->m);
    box->todo.push_back(std::move(w));
    box->going++;
    if (byHand) { return; }
    if (!box->started) { box->started = true; std::thread(Run, box, bell).detach(); }  //holds the box itself: may outlast the mind
    l.unlock();
    box->c.notify_all();
  }
  static void Run(std::shared_ptr<Box> b, std::shared_ptr<Bell> bell) {
    for (;;) {
      std::unique_lock<std::mutex> l(b->m);
      b->c.wait(l, [&]() { return !b->todo.empty(); });
      Work w = std::move(b->todo.front());
      b->todo.pop_front();
      l.unlock();
      Then t;
      try { t = w(); } catch (const std::exception& e) { std::cerr << "an errand failed: " << e.what() << "\n"; }
      l.lock();
      b->done.push_back(std::move(t));
      b->going--;
      l.unlock();
      b->c.notify_all();
      bell->Ring();
    }
  }
  void Go() {  //byHand: all that's waiting, now
    for (;;) {
      Work w;
      { std::lock_guard<std::mutex> l(box->m); if (box->todo.empty()) { return; } w = std::move(box->todo.front()); box->todo.pop_front(); }
      Then t = w();
      std::lock_guard<std::mutex> l(box->m);
      box->done.push_back(std::move(t));
      box->going--;
    }
  }
  bool Busy() { std::lock_guard<std::mutex> l(box->m); return box->going > 0 || !box->done.empty(); }
  //What came back, dealt with (on the mind's thread). How many
  int Take() {
    int n = 0;
    for (;; n++) {
      Then t;
      { std::lock_guard<std::mutex> l(box->m); if (box->done.empty()) { return n; } t = std::move(box->done.front()); box->done.pop_front(); }
      if (t) { t(); }
    }
  }
  //Waits for all of them: only when there's nothing left but them (the program ending, a file about to be read again)
  void Finish() {
    if (byHand) { Go(); }
    { std::unique_lock<std::mutex> l(box->m); box->c.wait(l, [&]() { return box->going == 0; }); }
    Take();
  }
};

//Writes a file whole or not at all (a new one takes its place), or adds to it. "" or why not
inline std::string WriteFile(const std::string& path, const std::string& text, bool add = false) {
  std::error_code ec;
  std::filesystem::create_directories(std::filesystem::path(path).parent_path(), ec);
  const std::string to = add ? path : path + ".new";
  std::ofstream o(to, add ? std::ios::binary | std::ios::app : std::ios::binary);
  o.write(text.data(), text.size());
  o.close();
  if (!o) { return "can't write " + path; }
  if (!add) { std::filesystem::rename(to, path, ec); }
  return ec ? "can't write " + path : "";
}

struct Ears {
  struct Felt1 { std::string what; double strength = 0; };
  struct Box { std::mutex m; std::deque<std::string> lines; std::deque<Felt1> felt; bool over = false; };
  std::shared_ptr<Box> box = std::make_shared<Box>();
  std::shared_ptr<Bell> bell;
  explicit Ears(std::shared_ptr<Bell> b) : bell(std::move(b)) {}
  //From any thread
  void Hear(const std::string& line) { { std::lock_guard<std::mutex> l(box->m); box->lines.push_back(line); } bell->Ring(); }
  void Over() { { std::lock_guard<std::mutex> l(box->m); box->over = true; } bell->Ring(); }
  //Something happened that no one said, how strongly (0 to 1): from any thread
  void Sense(const std::string& what, double strength) { { std::lock_guard<std::mutex> l(box->m); box->felt.push_back({what, strength}); } bell->Ring(); }
  bool Felt(std::string& what) {
    std::lock_guard<std::mutex> l(box->m);
    if (box->felt.empty()) { return false; }
    what = std::move(box->felt.front().what);
    box->felt.pop_front();
    return true;
  }
  double Loudest() const { std::lock_guard<std::mutex> l(box->m); double d = 0; for (const Felt1& f : box->felt) { d = std::max(d, f.strength); } return d; }
  size_t Lines() const { std::lock_guard<std::mutex> l(box->m); return box->lines.size(); }
  //Listens to in till it ends. in must outlast the program (std::cin)
  void Listen(std::istream& in) {
    std::thread([b = box, r = bell, &in]() {
      Ears e(r);
      e.box = b;
      for (std::string l; std::getline(in, l);) { e.Hear(l); }
      e.Over();
    }).detach();
  }
  bool Next(std::string& line) {
    std::lock_guard<std::mutex> l(box->m);
    if (box->lines.empty()) { return false; }
    line = std::move(box->lines.front());
    box->lines.pop_front();
    return true;
  }
  bool Done() { std::lock_guard<std::mutex> l(box->m); return box->over && box->lines.empty(); }
};
