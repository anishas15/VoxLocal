#include <cstdint>
#include <cstring>
#include <fstream>
#include <iostream>
#include <vector>
#include <algorithm>
#include <cmath>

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

    std::size_t frame = rate / 50;  // 20 ms
    std::vector<double> loudness;
    for (std::size_t i = 0; i + frame <= samples.size(); i += frame) {
        double sum = 0;
        for (std::size_t j = i; j < i + frame; ++j)
            sum += double(samples[j]) * samples[j];
        loudness.push_back(std::sqrt(sum / frame));
    }
    if (loudness.empty()) return 1;

    // Anything under 10% of the loudest slice counts as silence
    double limit = 0.1 * *std::max_element(loudness.begin(), loudness.end());
    std::size_t first = 0, last = loudness.size() - 1;
    while (loudness[first] < limit) ++first;
    while (loudness[last] < limit) --last;

    std::cout << "Speech from " << first * 0.02 << " to "
              << (last + 1) * 0.02 << " seconds\n";

    std::size_t width = rate / 40;  // 25 ms
    std::size_t hop = rate / 100;   // 10 ms
    std::size_t begin = first * frame, end = (last + 1) * frame;
    const double pi = std::acos(-1.0);
    std::vector<std::vector<double>> slices;

    for (std::size_t i = begin; i + width <= end; i += hop) {
        std::vector<double> slice(width);
        for (std::size_t n = 0; n < width; ++n) {
            double fade = 0.54 - 0.46 * std::cos(2 * pi * n / (width - 1));
            slice[n] = samples[i + n] * fade;
        }
        slices.push_back(slice);
    }

    std::cout << "Slices: " << slices.size() << "\n";
        const int N = 512;
    std::vector<std::vector<double>> spectra;

    for (const auto& slice : slices) {
        std::vector<double> power(N / 2 + 1);
        for (int k = 0; k <= N / 2; ++k) {
            double re = 0, im = 0;
            for (std::size_t n = 0; n < slice.size(); ++n) {
                double angle = 2 * pi * k * n / N;
                re += slice[n] * std::cos(angle);
                im -= slice[n] * std::sin(angle);
            }
            power[k] = (re * re + im * im) / N;
        }
        spectra.push_back(power);
    }
    if (spectra.empty()) return 1;

    const auto& middle = spectra[spectra.size() / 2];
    auto peak = std::max_element(middle.begin(), middle.end()) - middle.begin();
    std::cout << "Strongest frequency in the middle slice: "
              << peak * rate / N << " Hz\n";
}