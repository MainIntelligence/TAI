#pragma once
#include <vector>
#include <unordered_map>
#include "../typing.h"
#include "Object.h"
#include "../Primitive.h"

//Append the raw bytes of v to dv (keeps multi-byte values intact in the embedding)
template <typename T>
void EmbedValue(std::vector<bv_t>& dv, const T& v) {
  const bv_t* pv = reinterpret_cast<const bv_t*>(&v);
  dv.insert(dv.end(), pv, pv + sizeof(T));
}

struct DIFrame {
  std::vector<ind_t> ind {0};
  bool overflow = false; //data grew past what ind_t indices can reach
  
  void push_size(int sz) { 
    if (ind.back() + sz > UINT16_MAX) { overflow = true; }
    ind.push_back(ind.back() + sz);
  }
  
  void insert(int len) { push_size(len); }
  void pad(int l) { 
    if (ind.back() + l > UINT16_MAX) { overflow = true; }
    ind.back() += l;
  }
  ind_t end() { return ind[ind.size() - 1]; }

  void Embed(std::vector<bv_t>& dv) {
    //format read by EFrame: uint16 count, then (count + 1) ind_t indices
    EmbedValue(dv, uint16_t(ind.size() - 1));
    for (ind_t v : ind) { EmbedValue(dv, v); }
  }
};

struct DDFrame : public DIFrame {
  std::vector<bv_t> dat;
  
  bv_t* data(int i) { return &dat[ind[i]]; }
  bv_t * end() { return dat.data() + dat.size(); }
  
  void insert(bv_t * data, int len) {
    dat.insert(dat.end(), data, data + len);
    ind.push_back(dat.size());
  }
  void insert(int len, int v = 0) {
    dat.insert(dat.end(), len, v);
    ind.push_back(dat.size());
  }
  void pad(int l, int v = 0) { 
    dat.insert(dat.end(), l, v);
    ind.back() += l;
  }
  
  void Embed(std::vector<bv_t>& dv) {
    DIFrame::Embed(dv);
    dv.insert(dv.end(), dat.begin(), dat.end());
  }
};

//format: {size, type codes, object data, data...}
//  size not needed while stack is in a vector

// make it an array with "code |= -1;" if (code & -1 != 0) { isArray == true; }
//the compiler uses these words to make internal data structures

struct DOFrame : public DIFrame {
  std::vector<ty_t> tcodes;
   
  //this will have an opcode, literals will be inserted onto the stack for operation
  //count: number of elements (for arrays)
  //esz: bytes per element (0: from the type code, structs need it given)
  void push_type(ty_t tcode, int count = 1, int esz = 0) { 
    tcodes.push_back(tcode);
    const int sz = (esz != 0 ? esz : data_size(tcode)) * count;
    //check for memory alignment
    int sh = align_diff(tcode, DIFrame::end());
    DIFrame::pad(sh);
    DIFrame::push_size(sz);
  }
  
  //get an Object structure for the i-th object
  //Object GetObject(int i) { return Object(tcodes[i], DIndexedData::data(i)); }
  
  //void pmodify(int i, int v) { GetObject(i).mod(v); }
  
  void Embed(std::vector<bv_t>& dv) {
    DIFrame::Embed(dv);
    for (ty_t tc : tcodes) { EmbedValue(dv, tc); }
    //Object data isn't to be embedded (initialized in code).
  }
};

struct DFunction : public DOFrame {
  std::vector<op_t> code; //op_t words (opcodes and operands)
  
  template <typename... T>
  void push_op(op_t op, T ... args) {
    code.push_back(op);

    ([&](const auto& arg) {
        static_assert(sizeof(arg) % sizeof(op_t) == 0, "operands must be whole op_t words");
        const op_t* pv = reinterpret_cast<const op_t*>(&arg);
        code.insert(code.end(), pv, pv + sizeof(arg) / sizeof(op_t));
    }(args), ...);
  }
  //Object GetLocal(int i) { return DOFrame::GetObject(i); }
  void Embed(std::vector<bv_t>& dv) {
    DOFrame::Embed(dv);
    for (op_t c : code) { EmbedValue(dv, c); }
  }
};

struct DFrame {
  DDFrame ff;
  DOFrame of;
  DFunction mainf;
  
  void Embed(std::vector<bv_t>& dv) {
    ff.Embed(dv);
    of.Embed(dv);
    mainf.Embed(dv);
  }
};