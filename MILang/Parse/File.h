#pragma once
#include <string>
#include <fstream>
#include <sstream>
#include <iostream>

struct File {
  const char * name;
  
  File(const char *fname): name{fname} {}

  std::string GetString() {
    std::ifstream file(name, std::ios::binary);
    if (!file) {
      std::cerr << "Couldn't open text file" << std::endl;
      return {};
    }

    // Read the entire stream into a string efficiently
    std::ostringstream ss;
    ss << file.rdbuf();
    return ss.str();
  }

  void Write(const char * buffer, int sz) {
    std::ofstream outFile(name, std::ios::out | std::ios::binary);

    if (!outFile) {
        std::cerr << "Error opening file for writing!" << std::endl;
        return;
    }

    outFile.write(buffer, sz);

    outFile.close();
  }
};