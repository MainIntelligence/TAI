#pragma once
#include <string>
#include <unordered_map>
#include "typing.h"


template <typename T>
T& cast(bv_t *p) { return *reinterpret_cast<T*>(p); }

inline uint8_t& uint8(bv_t *p) { return cast<uint8_t>(p); }
inline int8_t& int8(bv_t *p) { return cast<int8_t>(p); }
inline uint16_t& uint16(bv_t *p) { return cast<uint16_t>(p); }
inline int16_t& int16(bv_t *p) { return cast<int16_t>(p); }
inline uint32_t& uint32(bv_t *p) { return cast<uint32_t>(p); }
inline int32_t& int32(bv_t *p) { return cast<int32_t>(p); }
inline uint64_t& uint64(bv_t *p) { return cast<uint64_t>(p); }
inline int64_t& int64(bv_t *p) { return cast<int64_t>(p); }


const ty_t PRIMITIVE_BITS = 7;

template <typename T>
bool is_aligned(const void* p) noexcept {
  auto ip = reinterpret_cast<std::uintptr_t>(p);
  return (ip & (alignof(T) - 1)) == 0;
}

template <typename T>
int align_diff(const void* p) noexcept {
    uintptr_t ip = reinterpret_cast<uintptr_t>(p);
    int mod = ip & (alignof(T) - 1);
    return (mod == 0) ? 0 : (alignof(T) - mod);
}

ty_t prim_code (ty_t tcode) { return tcode & PRIMITIVE_BITS; }

//POINTER TYPE CODES: bits 3-5 hold the pointer depth (char* is 1, char** is 2, max 7)
//  the primitive bits then give the type pointed to (at the end of the chain)
const ty_t POINTER_BITS = 0x38;
const ty_t POINTER_ONE = 0x08;
int PointerDepth (ty_t tcode) { return (tcode & POINTER_BITS) >> 3; }
bool isPointer (ty_t tcode) { return PointerDepth(tcode) != 0; }
ty_t make_pointer (ty_t tcode) { return tcode + POINTER_ONE; } //check depth < 7 first
ty_t deref_type (ty_t tcode) { return tcode - POINTER_ONE; }   //check isPointer first

//size_code 0 => 8 bytes, 1 => 4, 2 => 2, 3 => 1 (pointers are 8 bytes)
ty_t size_code(ty_t tcode) { return isPointer(tcode) ? 0 : prim_code(tcode) >> 1; }
ty_t prim_size (ty_t tcode) { return 1 << (3 - size_code(tcode)); }

//Type names to their type codes (int/uint are 64 bit)
std::unordered_map<std::string, ty_t> tymap {
 {"int", 0}, {"int64", 0}, {"uint", 1}, {"uint64", 1},
 {"int32", 2}, {"uint32", 3}, {"int16", 4}, {"uint16", 5},
 {"char", 6}, {"uchar", 7}
};

bool isUnsigned (ty_t tcode) { return (tcode & 1) != 0; }
bool isSigned (ty_t tcode) { return (tcode & 1) == 0; }

//ARRAY TYPE CODES: the sign bit flags an array, the rest is its element type
//  the length isn't in the type code: the compiler knows it, and the object's
//  size (from the frame's indices) covers it
const ty_t ARRAY_FLAG = INT16_MIN;

bool isArray (ty_t tcode) { return (tcode & ARRAY_FLAG) != 0; }
ty_t make_array(ty_t tcode) { return tcode | ARRAY_FLAG; }
ty_t elem_type(ty_t tcode) { return tcode & ~ARRAY_FLAG; }

//STRUCT TYPE CODES: bit 6 flags a struct, bits 7-14 hold its index in the compiler's
//  struct table (max 256 structs). The primitive bits are 0. Only the compiler knows
//  a struct's size and members: the VM just sees memory and addresses
const ty_t STRUCT_FLAG = 0x40;
const ty_t STRUCT_BITS = 0x7F80;
const int MAX_STRUCTS = 256;

bool isStruct (ty_t tcode) { return !isPointer(tcode) && (tcode & STRUCT_FLAG) != 0; }
int StructIndex (ty_t tcode) { return (tcode & STRUCT_BITS) >> 7; }
ty_t make_struct (int index) { return STRUCT_FLAG | (index << 7); }

//LOADP/STOP/INCP/DECP OPERANDS: bits 0-5 are the value's type code (a primitive, or a
//  pointer depth: only its size matters), bits 6-15 a byte offset added to the address
//  (struct members and constant indexes need no extra instruction)
const int MEMOP_SHIFT = 6;
const ty_t MEMOP_TYPE = 0x3F;
const int MAX_MEMOP_OFF = 1023;
ty_t value_code (ty_t tcode) { return isPointer(tcode) ? POINTER_ONE : prim_code(tcode); }

//Bytes for one object of type tcode (one element of an array)
int data_size (ty_t tcode) { return prim_size(elem_type(tcode)); }

int bytesize(ty_t code) { return data_size(code); }
intptr_t MakeSigned(ty_t t, bv_t *dv) {
  switch (size_code(t)) {
    case 0: return int64(dv);
    case 1: return int32(dv);
    case 2: return int16(dv);
    default: return int8(dv);
  }
}
intptr_t MakeUnsigned(ty_t t, bv_t *dv) {
  switch (size_code(t)) {
    case 0: return uint64(dv);
    case 1: return uint32(dv);
    case 2: return uint16(dv);
    default: return uint8(dv);
  }
}
intptr_t MakeBig(ty_t t, bv_t *dv) {
  if (isSigned(t)) { return MakeSigned(t, dv); }
  return MakeUnsigned(t, dv);
}

void modify(ty_t ty, bv_t *p, intptr_t v) {
  switch(size_code(ty)) {
    case 0: int64(p) = v; break;
    case 1: int32(p) = v; break;
    case 2: int16(p) = v; break;
    default: *p = v; break;
  }
}

uintptr_t align_mask(ty_t tcode) {
  switch (size_code(tcode)) { 
    case 0: return 7;  //  bitshift right, 000
    case 1: return 3;  //  001
    case 2: return 1;  //  010
    default: return 0; //  (011)
  }
}
uintptr_t align_diff(ty_t tcode, const void *p) {
  uintptr_t ip = reinterpret_cast<uintptr_t>(p);
  int mod = ip & align_mask(tcode);
  return (mod == 0) ? 0 : (prim_size(tcode) - mod);
}
uintptr_t align_diff(ty_t tcode, int iv) {
  int mod = iv & align_mask(tcode);
  return (mod == 0) ? 0 : (prim_size(tcode) - mod);
}

