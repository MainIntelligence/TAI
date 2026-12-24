#pragma once
#include "../Primitive.h"
#include "../typing.h"

struct Object {
  ty_t ty;
  bv_t* p;
  Object(ty_t code, bv_t* data) : ty{code}, p{data} {}
  
  //Pointer arithmetic (for arrays)
  void next() { p += prim_size(ty); }
  void prev() { p -= prim_size(ty); }
  void next(int shift) { p += shift * prim_size(ty); }
  void prev(int shift) { p -= shift * prim_size(ty); }
  
  intptr_t Bigify() { return MakeBig(ty, p); }
  //changing the value, must reinterpret an unsigned value as signed for this to work
  void mod(intptr_t v) { modify(ty, p, v); }
};
