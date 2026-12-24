#include <iostream>
#include <string>
#include "Parse/Compiler.h"
#include "SM.h"

//Usage: mirun [-O0] Filename
//  Compiles the program and runs it straight away (no binary file is written),
//  -O0 turns off the Optimizer
int main(int argc, char* argv[]) {
  int a = 1;
  bool optimize = true;
  if (a < argc && std::string(argv[a]) == "-O0") { optimize = false; a++; }
  if (argc - a != 1) {
    std::cerr << "Usage: mirun [-O0] Filename" << std::endl;
    return 1;
  }
  std::vector<bv_t> binary;
  { //the compiler (tokens, AST) is freed before the program runs
    Compiler comp(argv[a]);
    comp.optimize = optimize;
    if (!comp.Compile()) { return 1; }
    binary = std::move(comp.bdata);
  }
  SM sm{EmbeddedData(binary)};
  sm.main();
  return sm.failed ? 1 : 0;
}
