#pragma once
#include <vector>
#include <iostream>
#include <fstream>
#include <filesystem>
#include <memory>
#include "typing.h"
const char* BinaryName = "SMData.bin";

struct EmbeddedData {
  std::unique_ptr<bv_t[]> dbin = nullptr;
  
  EmbeddedData(const char* fname = BinaryName) {
    std::uintmax_t binsz = 0;
    
    try {
      binsz = std::filesystem::file_size(fname);
    } catch (const std::filesystem::filesystem_error& e) {
        std::cerr << "Error: " << e.what() << '\n';
        return;
    }
    if (binsz == 0) {
        std::cerr << "Error: File is empty or size could not be determined.\n";
        return;
    }
    //read file data into buffer
    std::ifstream infile(fname, std::ios::in | std::ios::binary);
    if (!infile) {
      std::cerr << "Error opening file for reading" << std::endl;
      return;
    }
    
    dbin = std::make_unique<bv_t[]>(binsz + 16);
    infile.read(dbin.get(), binsz);
    infile.close();
  }
  
  //A binary already in memory (mirun compiles straight into one)
  EmbeddedData(const std::vector<bv_t>& data) {
    if (data.empty()) {
      std::cerr << "Error: no binary data\n";
      return;
    }
    dbin = std::make_unique<bv_t[]>(data.size() + 16);
    std::copy(data.begin(), data.end(), dbin.get());
  }
  
  bv_t * Data() { return dbin.get(); }
  
};

