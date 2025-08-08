#include <fstream>
#include <iostream>
#include <string>
#include <vector>
#include <sstream> // For parsing lines

// Include the header where KernelRepWarp is defined
// If KernelRepWarp is in trace_parser.h
#include "trace_parser.h"

// If KernelRepWarp is in a new header like data_structures.h
// #include "data_structures.h"

#include <boost/archive/binary_oarchive.hpp>
#include <boost/serialization/vector.hpp>

int main(int argc, char* argv[]) {
    if (argc != 3) {
        std::cerr << "Usage: " << argv[0] << " <input_txt_file> <output_boost_bin_file>" << std::endl;
        return 1;
    }

    std::string input_txt_path = argv[1];
    std::string output_bin_path = argv[2];

    std::vector<KernelRepWarp> representative_warps;

    // 1. Read from plain text file
    std::ifstream txt_file(input_txt_path);
    if (!txt_file.is_open()) {
        std::cerr << "Error: Could not open input text file: " << input_txt_path << std::endl;
        return 1;
    }

    std::string line;
    int line_num = 0;
    while (std::getline(txt_file, line)) {
        line_num++;
        if (line.empty()) continue;

        std::stringstream ss(line);
        int kernelNum, repWarpIdx;

        if (ss >> kernelNum >> repWarpIdx) {
            representative_warps.push_back({kernelNum, repWarpIdx});
        } else {
            std::cerr << "Warning: Skipping malformed line " << line_num << " in " << input_txt_path << ": " << line << std::endl;
        }
    }
    txt_file.close();

    std::cout << "Successfully parsed " << representative_warps.size() << " KernelRepWarp entries from text file." << std::endl;

    // 2. Write to Boost binary file
    std::ofstream ofs(output_bin_path, std::ios::binary);
    if (!ofs.is_open()) {
        std::cerr << "Error: Could not open output Boost binary file: " << output_bin_path << std::endl;
        return 1;
    }

    boost::archive::binary_oarchive oa(ofs);
    oa << representative_warps; // Serialize the vector of KernelRepWarp objects

    ofs.close();

    std::cout << "Successfully serialized data to Boost binary file: " << output_bin_path << std::endl;

    return 0;
}