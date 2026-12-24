#pragma once
#include <vector>
#include "../Primitive.h"
#include "Object.h"

/****** UTILITY CLASSES - EFRAME, EDFRAME:
  Defines how data is structured and loaded from an embedding
**************************************************************/
struct EFrame {
  int no;
  ind_t * ind;
  
  EFrame(bv_t* ed) {
    no = *reinterpret_cast<uint16_t*>(ed);
    ind = reinterpret_cast<ind_t*>(ed + 2);
  }
  
  int Total() { return no; }
  int Index(int i) { return *(ind + i); }
  int DataSize() { return *(ind + no); }
  int EmbedSize() { return 2 + (no + 1)*2; }
};

struct EDFrame : public EFrame {
  bv_t * data;
  
  EDFrame(bv_t *ed) : EFrame(ed) {
    data = ed + EFrame::EmbedSize();
  }
  bv_t * Get(int i) { return data + Index(i); }
  int EmbedSize() { return EFrame::EmbedSize() + EFrame::DataSize(); }

};

/******* CORE CLASSES - OFrame, Function, Frame:
  Defines how objects, functions, and Frames are loaded from embeddings
  gives functions for SM to interact with embedded data
************************/
struct OFrame : public EFrame {
  int16_t * types;
  std::vector<bv_t> od; //The objects
  
  OFrame(bv_t* ed) : EFrame(ed) {
    types = &int16(ed + EFrame::EmbedSize()); 
    od.insert(od.begin(), DataSize(), 0);
  }
  
  int EmbedSize() { return EFrame::EmbedSize() + 2*Total(); }
  bv_t *Get(int i) { return &od[Index(i)]; }
  //Bytes from object i to the next one (covers all of an array)
  int Size(int i) { return Index(i + 1) - Index(i); }
  Object GetObject(int i) { 
    return Object(*(types + i), Get(i));
  }
};

struct Function : public OFrame {
  op_t * exec;
  
  Function(bv_t *ed) : OFrame(ed) {
    exec = reinterpret_cast<op_t *>(ed + OFrame::EmbedSize());
  }
};

//A function's embedding read in place (no memory for its objects, unlike Function)
//  the VM decodes these once, and gives each call its locals from one big stack
struct EFunction : public EFrame {
  int16_t * types;
  op_t * exec;

  EFunction(bv_t *ed) : EFrame(ed) {
    types = &int16(ed + EFrame::EmbedSize());
    exec = reinterpret_cast<op_t *>(ed + EFrame::EmbedSize() + 2*Total());
  }
};

struct Frame {
  // EDFrame subs; //subframes
  EDFrame ff;
  OFrame of;
  bv_t * exec;
  
  //Function main;
  
  Frame(bv_t *ed) : ff(ed), of(ed + ff.EmbedSize()),
    exec{ed + ff.EmbedSize() + of.EmbedSize()}  {}
  
  bv_t* GetFuncPointer(int i) { return ff.Get(i); }
  Function GetFunction(int i) { return Function(ff.Get(i)); }
  Object GetObject(int i) { return of.GetObject(i); }
};
