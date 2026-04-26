#include <iostream>
#include <fstream>
#include <sstream>
#include <string>
#include "types.h"

// Simple utility to convert a CSV to our binary format
void convert_csv_to_bin(const std::string& csv_path, const std::string& bin_path) {
    std::ifstream csv_file(csv_path);
    std::ofstream bin_file(bin_path, std::ios::binary);

    if (!csv_file || !bin_file) {
        std::cerr << "Failed to open files: " << csv_path << " or " << bin_path << std::endl;
        return;
    }

    std::string line;
    // Skip header if it exists
    std::getline(csv_file, line); 

    while (std::getline(csv_file, line)) {
        if (line.empty()) continue;
        
        std::stringstream ss(line);
        std::string token;
        TickEvent tick{};

        // Parsing logic assuming CSV format: timestamp_ns, ticker_id, bid, ask, bid_size, ask_size
        std::getline(ss, token, ','); tick.timestamp_ns = std::stoll(token);
        std::getline(ss, token, ','); tick.ticker_id = std::stoul(token);
        std::getline(ss, token, ','); tick.bid = std::stod(token);
        std::getline(ss, token, ','); tick.ask = std::stod(token);
        std::getline(ss, token, ','); tick.bid_size = std::stoul(token);
        std::getline(ss, token, ','); tick.ask_size = std::stoul(token);

        // Write the raw struct to binary file
        bin_file.write(reinterpret_cast<const char*>(&tick), sizeof(TickEvent));
    }
    std::cout << "Binary conversion complete." << std::endl;
}

// The missing main function required for the executable
int main(int argc, char* argv[]) {
    if (argc != 3) {
        std::cerr << "Usage: " << argv[0] << " <input_csv_path> <output_bin_path>\n";
        return 1;
    }
    
    std::cout << "Converting " << argv[1] << " to " << argv[2] << "...\n";
    convert_csv_to_bin(argv[1], argv[2]);
    return 0;
}