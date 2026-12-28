#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <fstream>
#include <iostream>
#include <string>
#include <vector>
#include <cstdlib>
#include <map>
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <mmsystem.h>

using Features = std::vector<std::vector<double>>;
const double pi = std::acos(-1.0);

Features features(const std::string& path) {
    std::ifstream file(path, std::ios::binary);
    char header[12], id[4];
    if (!file.read(header, 12)) return {};
    std::uint32_t size = 0, rate = 0;
    std::vector<std::int16_t> s;
    while (file.read(id, 4) && file.read(reinterpret_cast<char*>(&size), 4)) {
        auto next = file.tellg() + std::streamoff(size + size % 2);
        if (std::memcmp(id, "fmt ", 4) == 0) {
            file.seekg(4, std::ios::cur);
            file.read(reinterpret_cast<char*>(&rate), 4);
        } else if (std::memcmp(id, "data", 4) == 0) {
            s.resize(size / 2);
            file.read(reinterpret_cast<char*>(s.data()), s.size() * 2);
        }
        file.seekg(next);
    }
    if (rate == 0 || s.size() < rate / 50) return {};

    // Trim silence
    std::size_t frame = rate / 50;
    std::vector<double> loud;
    for (std::size_t i = 0; i + frame <= s.size(); i += frame) {
        double sum = 0;
        for (std::size_t j = i; j < i + frame; ++j) sum += double(s[j]) * s[j];
        loud.push_back(std::sqrt(sum / frame));
    }
    double limit = 0.1 * *std::max_element(loud.begin(), loud.end());
    std::size_t first = 0, last = loud.size() - 1;
    while (loud[first] < limit) ++first;
    while (loud[last] < limit) --last;

    const int N = 512, bands = 26;
    double topMel = 2595 * std::log10(1 + (rate / 2.0) / 700);
    std::vector<int> edge(bands + 2);
    for (int i = 0; i < bands + 2; ++i) {
        double mel = topMel * i / (bands + 1);
        edge[i] = int((N + 1) * 700 * (std::pow(10, mel / 2595) - 1) / rate);
    }

    Features result;
    std::size_t width = rate / 40, hop = rate / 100;
    for (std::size_t i = first * frame; i + width <= (last + 1) * frame; i += hop) {
        std::vector<double> power(N / 2 + 1), energy(bands), numbers(12);
        for (int k = 0; k <= N / 2; ++k) {
            double re = 0, im = 0;
            for (std::size_t n = 0; n < width; ++n) {
                double x = s[i + n] * (0.54 - 0.46 * std::cos(2 * pi * n / (width - 1)));
                re += x * std::cos(2 * pi * k * n / N);
                im -= x * std::sin(2 * pi * k * n / N);
            }
            power[k] = (re * re + im * im) / N;
        }
        for (int b = 0; b < bands; ++b) {
            double sum = 0;
            for (int k = edge[b]; k < edge[b + 1]; ++k)
                sum += power[k] * (k - edge[b]) / (edge[b + 1] - edge[b]);
            for (int k = edge[b + 1]; k < edge[b + 2]; ++k)
                sum += power[k] * (edge[b + 2] - k) / (edge[b + 2] - edge[b + 1]);
            energy[b] = std::log(sum + 1e-10);
        }
        // Skip number 0, which mostly measures loudness
        for (int c = 1; c <= 12; ++c)
            for (int b = 0; b < bands; ++b)
                numbers[c - 1] += energy[b] * std::cos(pi * c * (b + 0.5) / bands);
        result.push_back(numbers);
    }

    // Subtract the average, to reduce microphone and room effects
    for (int c = 0; c < 12; ++c) {
        double mean = 0;
        for (auto& row : result) mean += row[c] / result.size();
        for (auto& row : result) row[c] -= mean;
    }
    return result;
}

// Dynamic time warping: smaller means more similar
double distance(const Features& a, const Features& b) {
    std::vector<std::vector<double>> d(a.size() + 1,
        std::vector<double>(b.size() + 1, 1e18));
    d[0][0] = 0;
    for (std::size_t i = 1; i <= a.size(); ++i)
        for (std::size_t j = 1; j <= b.size(); ++j) {
            double cost = 0;
            for (int c = 0; c < 12; ++c)
                cost += std::pow(a[i - 1][c] - b[j - 1][c], 2);
            d[i][j] = std::sqrt(cost)
                + std::min({d[i - 1][j], d[i][j - 1], d[i - 1][j - 1]});
        }
    return d[a.size()][b.size()] / (a.size() + b.size());
}
void speak(const std::string& guess) {
    std::map<std::string, std::string> sentences = {
        {"water", "I need water"}, {"help", "Help me"},
        {"thanks", "Thank you"}, {"hungry", "I am hungry"},
        {"family", "Call my family"}};
    if (!sentences.count(guess)) return;

    std::string command = "powershell -NoProfile -Command \""
        "Add-Type -AssemblyName System.Speech; "
        "(New-Object System.Speech.Synthesis.SpeechSynthesizer)"
        ".Speak('" + sentences[guess] + "')\"";
    std::system(command.c_str());
}
void live(const std::vector<std::string>& phrases) {
    std::string line;
    mciSendStringA("open new type waveaudio alias mic", NULL, 0, NULL);
    mciSendStringA("set mic bitspersample 16 channels 1 samplespersec 16000 "
                   "bytespersec 32000 alignment 2", NULL, 0, NULL);
    std::cout << "Press Enter, speak, then press Enter again";
    std::getline(std::cin, line);
    mciSendStringA("record mic", NULL, 0, NULL);
    std::getline(std::cin, line);
    mciSendStringA("stop mic", NULL, 0, NULL);
    mciSendStringA("save mic recordings\\live.wav", NULL, 0, NULL);
    mciSendStringA("close mic", NULL, 0, NULL);

    Features test = features("recordings/live.wav");
    if (test.empty()) { std::cout << "No audio\n"; return; }

    std::string guess = "not sure";
    double best = 1e18;
    for (const auto& phrase : phrases)
        for (int take = 1; take <= 3; ++take) {
            Features example = features("recordings/" + phrase + "_" + std::to_string(take) + ".wav");
            if (example.empty()) continue;
            double d = distance(test, example);
            if (d < best) { best = d; guess = phrase; }
        }
    if (best > 14) guess = "not sure";
    std::cout << "I heard: " << guess << " (distance " << best << ")\n";
    speak(guess);
}
int main(int argc, char* argv[]) {
    std::vector<std::string> phrases = {"water", "help", "thanks", "hungry", "family"};
        if (argc > 1) { live(phrases); return 0; }

    for (const auto& actual : phrases) {
        Features test = features("recordings/" + actual + "_4.wav");
                
        if (test.empty()) continue;

        std::string guess = "nothing";
        double best = 1e18;
        for (const auto& phrase : phrases)
            for (int take = 1; take <= 3; ++take) {
                Features example = features("recordings/" + phrase + "_" + std::to_string(take) + ".wav");
                if (example.empty()) continue;
                double d = distance(test, example);
                if (d < best) { best = d; guess = phrase; }
            }
                    // Too far from every example
        if (best > 14) guess = "not sure";
        std::cout << actual << "_4 -> " << guess << " (distance " << best << ")\n";
            speak(guess);
    }
}