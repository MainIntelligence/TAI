#pragma once
#include <algorithm>
#include <concepts>
#include <functional>
#include <map>
#include <memory>
#include <optional>
#include <unordered_map>
#include <vector>

/******************** UNDO ***********************/
/* What a stretch of thinking did to the mind, kept as its inverse: the operations that put it back. A correction
   (TAI.h CORRECTIONS) undoes what was done since the misread sentence, newest first, instead of keeping a copy of
   the whole mind from before each sentence (the dictionary and the situation grow without bound; the change one
   sentence makes doesn't).
     Bank<T>     a vector of what the mind knows (facts, referents, concepts, senses): each element's value from
                 before the stretch, kept the first time it's touched (any non-const access), and the size it had:
                 undone by cutting back what was added and putting back what was changed
     LogMap<M>   a map, the same by key (the dictionary's spellings): its old value or that it wasn't there
     Watch(x)    anything else (counters, small maps): its old value, kept only if it changed
   Ops is one stretch's (a sentence heard and the thinking after it, until the next): Open begins noting into it,
   Close stops and drops what came back to what it was (touched, not changed: a review that weighed every fact
   again). Copies of a bank (a world thought about hypothetically) are never noted: only the mind's own (Note).
   PROBLEM: elements are kept whole: a fact one counter of which changed keeps all of it
   PROBLEM: a watched map is kept whole when it changes (the motives learned); a LogMap would keep the keys */
struct Rec {
  virtual ~Rec() = default;
  virtual void Undo() = 0;
  virtual bool Compact(bool open) = 0;  //drops what's unchanged (open: still noting, so what's watched stays); true when nothing's left
  virtual size_t Count() const = 0;  //values kept
};

struct Ops {
  std::vector<std::unique_ptr<Rec>> recs;
  int serial = 0;
  void Undo() { for (int i = (int)recs.size() - 1; i >= 0; i--) { recs[i]->Undo(); } recs.clear(); }
  void Compact(bool open = false) { std::erase_if(recs, [&](const std::unique_ptr<Rec>& r) { return r->Compact(open); }); }
  size_t Count() const { size_t n = 0; for (const auto& r : recs) { n += r->Count(); } return n; }
};
inline Ops* noting = nullptr;  //where what's done is noted (nullptr: nowhere)
inline int noteSerial = 0;
inline std::vector<std::function<std::unique_ptr<Rec>()>> watched;  //what Open keeps the value of (Watch)

template <class T> bool Same(const T& a, const T& b) {
  if constexpr (std::equality_comparable<T>) { return a == b; }
  else { return false; }
}

//x's value now, to put back
template <class T> struct Kept : Rec {
  T* at;
  T old;
  explicit Kept(T* p) : at(p), old(*p) {}
  void Undo() override { *at = old; }
  bool Compact(bool open) override { return !open && Same(*at, old); }
  size_t Count() const override { return 1; }
};
//x is kept from each Open on (the mind's own state; registered once)
template <class T> void Watch(T& x) { watched.push_back([p = &x]() -> std::unique_ptr<Rec> { return std::make_unique<Kept<T>>(p); }); }

inline void Open(Ops& o) {
  o.serial = ++noteSerial;
  noting = &o;
  for (auto& w : watched) { o.recs.push_back(w()); }
}
inline void Close() {
  if (noting) { noting->Compact(); }
  noting = nullptr;
}
//Ops a stretch noted that belongs to the one before it (b): put after b's, undone before them
inline void Append(Ops& b, Ops& a) { for (auto& r : a.recs) { b.recs.push_back(std::move(r)); } a.recs.clear(); }

template <class T> struct Bank {
  std::vector<T> v;
  bool logs = false;  //the mind's own: noted (Note)
  struct R : Rec {
    Bank* b;
    size_t n0;  //its size before
    std::unordered_map<size_t, T> old;  //index => value before
    std::vector<bool> kept;             //index => in old (a quick look: elements are touched often)
    R(Bank* x, size_t n) : b(x), n0(n), kept(n) {}
    void Undo() override {
      b->v.resize(n0);
      for (auto& [i, x] : old) { if (i < b->v.size()) { b->v[i] = std::move(x); } }
      old.clear();
    }
    bool Compact(bool open) override {
      std::erase_if(old, [&](const auto& kv) {
        bool same = kv.first < b->v.size() && Same(b->v[kv.first], kv.second);
        if (same) { kept[kv.first] = false; }  //touched again later: kept again then (still as it was)
        return same;
      });
      return old.empty() && b->v.size() == n0;
    }
    size_t Count() const override { return old.size() + (b->v.size() > n0 ? 1 : 0); }
  };
  R* rec = nullptr;
  int serial = -1;

  Bank() = default;
  Bank(std::initializer_list<T> l) : v(l) {}
  Bank(const Bank& o) : v(o.v) {}  //a copy isn't the mind's own
  Bank(Bank&& o) noexcept : v(std::move(o.v)) {}
  Bank& operator=(const Bank& o) { if (this != &o) { TouchFrom(0); v = o.v; } return *this; }
  Bank& operator=(Bank&& o) { if (this != &o) { TouchFrom(0); v = std::move(o.v); } return *this; }
  bool operator==(const Bank& o) const { return v == o.v; }
  Bank& operator=(const std::vector<T>& x) { TouchFrom(0); v = x; return *this; }

  /******************** NOTING ***********************/
  R* Rec_() {
    if (!logs || !noting) { return nullptr; }
    if (serial != noting->serial || !rec) {
      auto r = std::make_unique<R>(this, v.size());
      rec = r.get();
      noting->recs.push_back(std::move(r));
      serial = noting->serial;
    }
    return rec;
  }
  void Touch(size_t i) {
    if (!logs || !noting) { return; }
    R* r = Rec_();
    if (i < r->n0 && i < v.size() && !r->kept[i]) { r->kept[i] = true; r->old.emplace(i, v[i]); }
  }
  void TouchFrom(size_t i) { if (R* r = Rec_()) { for (size_t k = i; k < std::min(v.size(), r->n0); k++) { if (!r->kept[k]) { r->kept[k] = true; r->old.emplace(k, v[k]); } } } }

  /******************** ACCESS ***********************/
  size_t size() const { return v.size(); }
  bool empty() const { return v.empty(); }
  void reserve(size_t n) { v.reserve(n); }
  const T& operator[](size_t i) const { return v[i]; }
  T& operator[](size_t i) { Touch(i); return v[i]; }
  const T& back() const { return v.back(); }
  T& back() { Touch(v.size() - 1); return v.back(); }
  const T& front() const { return v.front(); }
  T& front() { Touch(0); return v.front(); }
  const T* begin() const { return v.data(); }
  const T* end() const { return v.data() + v.size(); }
  T* begin() { TouchFrom(0); return v.data(); }  //iterated to change: each kept (Close drops the unchanged)
  T* end() { return v.data() + v.size(); }
  const T* data() const { return v.data(); }
  T* data() { TouchFrom(0); return v.data(); }
  operator const std::vector<T>&() const { return v; }
  const std::vector<T>& Vec() const { return v; }

  /******************** CHANGES ***********************/
  void push_back(const T& x) { Rec_(); v.push_back(x); }
  void push_back(T&& x) { Rec_(); v.push_back(std::move(x)); }
  template <class... A> T& emplace_back(A&&... a) { Rec_(); return v.emplace_back(std::forward<A>(a)...); }
  void pop_back() { TouchFrom(v.size() - 1); v.pop_back(); }
  void resize(size_t n) { TouchFrom(n); v.resize(n); }
  void clear() { TouchFrom(0); v.clear(); }
  T* erase(const T* p) { size_t i = p - v.data(); TouchFrom(i); v.erase(v.begin() + i); return v.data() + i; }
  T* erase(const T* a, const T* b) { size_t i = a - v.data(), j = b - v.data(); TouchFrom(i); v.erase(v.begin() + i, v.begin() + j); return v.data() + i; }
  T* insert(const T* p, const T& x) { size_t i = p - v.data(); TouchFrom(i); v.insert(v.begin() + i, x); return v.data() + i; }
  template <class It> T* insert(const T* p, It a, It b) { size_t i = p - v.data(); TouchFrom(i); v.insert(v.begin() + i, a, b); return v.data() + i; }
  template <class It> void assign(It a, It b) { TouchFrom(0); v.assign(a, b); }
};
template <class T, class F> size_t erase_if(Bank<T>& b, F f) {
  size_t n = b.size();
  b.erase(std::remove_if(b.begin(), b.end(), f), b.end());
  return n - b.size();
}
template <class T, class U> size_t erase(Bank<T>& b, const U& x) { return erase_if(b, [&](const T& y) { return y == x; }); }

//A map noted by key (as Bank): the value a key had, or that it had none
template <class M> struct LogMap {
  using K = typename M::key_type;
  using V = typename M::mapped_type;
  M m;
  bool logs = false;
  struct R : Rec {
    LogMap* b;
    std::map<K, std::optional<V>> old;
    std::optional<M> whole;  //replaced whole (cleared, assigned): all of it as it was then
    explicit R(LogMap* x) : b(x) {}
    void Undo() override {
      if (whole) { b->m = std::move(*whole); }
      for (auto& [k, o] : old) { if (o) { b->m[k] = std::move(*o); } else { b->m.erase(k); } }
      old.clear();
    }
    bool Compact(bool open) override {
      if (whole) { return !open && Same(b->m, *whole) && old.empty(); }
      std::erase_if(old, [&](const auto& kv) { auto it = b->m.find(kv.first); return kv.second ? it != b->m.end() && Same(it->second, *kv.second) : it == b->m.end(); });
      return old.empty();
    }
    size_t Count() const override { return old.size() + (whole ? whole->size() : 0); }
  };
  R* rec = nullptr;
  int serial = -1;

  LogMap() = default;
  LogMap(const LogMap& o) : m(o.m) {}
  LogMap& operator=(const LogMap& o) { if (this != &o) { Whole(); m = o.m; } return *this; }
  bool operator==(const LogMap& o) const { return m == o.m; }
  R* Rec_() {
    if (!logs || !noting) { return nullptr; }
    if (serial != noting->serial || !rec) {
      auto r = std::make_unique<R>(this);
      rec = r.get();
      noting->recs.push_back(std::move(r));
      serial = noting->serial;
    }
    return rec;
  }
  void Touch(const K& k) {
    R* r = Rec_();
    if (!r || r->whole || r->old.contains(k)) { return; }
    auto it = m.find(k);
    r->old.emplace(k, it == m.end() ? std::nullopt : std::optional<V>(it->second));
  }
  void Whole() { if (R* r = Rec_(); r && !r->whole) { r->whole = m; } }

  auto find(const K& k) const { return m.find(k); }
  auto end() const { return m.end(); }
  auto begin() const { return m.begin(); }
  size_t size() const { return m.size(); }
  bool contains(const K& k) const { return m.contains(k); }
  V& operator[](const K& k) { Touch(k); return m[k]; }
  size_t erase(const K& k) { Touch(k); return m.erase(k); }
  void clear() { Whole(); m.clear(); }
};
