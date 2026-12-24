#include <iostream>
#include <string>
#include "Parse/Compiler.h"
#include "EmbeddedData.h" //BinaryName

//Usage: milc [-O0] Filename [Output]
//  Output defaults to SMData.bin (what the VM loads), -O0 turns off the Optimizer
int main(int argc, char* argv[]) {
  int a = 1;
  bool optimize = true;
  if (a < argc && std::string(argv[a]) == "-O0") { optimize = false; a++; }
  if (argc - a < 1 || argc - a > 2) {
    std::cerr << "Usage: milc [-O0] Filename [Output]" << std::endl;
    return 1;
  }
  Compiler comp(argv[a]);
  comp.optimize = optimize;
  if (!comp.Compile()) { return 1; }
  comp.WriteTo(argc - a == 2 ? argv[a + 1] : BinaryName);
  return 0;
}
