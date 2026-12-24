#include "SM.h"

//Usage: mivm [Binary]  (Binary defaults to SMData.bin)
int main(int argc, char* argv[]) {
  if (argc > 2) {
    std::cerr << "Usage: mivm [Binary]" << std::endl;
    return 1;
  }
  SM sm(argc == 2 ? argv[1] : BinaryName);
  sm.main();
  return sm.failed ? 1 : 0;
}
