#include <cstdint>
#include <cstring>
#include <fstream>
#include <iostream>
#include <vector>

int main() {
    std::ifstream file("recordings/water_1.wav", std::ios::binary);
    char header[12];
    if (!file.read(header, 12) || std::memcmp(header, "RIFF", 4) != 0
        || std::memcmp(header + 8, "WAVE", 4) != 0) {
        std::cout << "Could not open a WAV file\n";
        return 1;
    }

    char id[4];
    std::uint32_t size = 0, rate = 0;
    std::vector<std::int16_t> samples;

    // A WAV file is a list of labelled chunks
    while (file.read(id, 4) && file.read(reinterpret_cast<char*>(&size), 4)) {
        auto next = file.tellg() + std::streamoff(size + size % 2);
        if (std::memcmp(id, "fmt ", 4) == 0) {
            file.seekg(4, std::ios::cur);
            file.read(reinterpret_cast<char*>(&rate), 4);
        } else if (std::memcmp(id, "data", 4) == 0) {
            samples.resize(size / 2);
            file.read(reinterpret_cast<char*>(samples.data()), samples.size() * 2);
        }
        file.seekg(next);
    }

    if (rate == 0 || samples.empty()) {
        std::cout << "No audio found\n";
        return 1;
    }
    std::cout << "Sample rate: " << rate << " Hz\n";
    std::cout << "Length: " << double(samples.size()) / rate << " seconds\n";
}