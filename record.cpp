#include <windows.h>
#include <mmsystem.h>
#include <iostream>
#include <string>

bool send(const std::string& command) {
    MCIERROR error = mciSendStringA(command.c_str(), NULL, 0, NULL);
    if (error) {
        char message[256];
        mciGetErrorStringA(error, message, sizeof(message));
        std::cout << "Error: " << message << "\n";
    }
    return error == 0;
}

int main() {
    std::string name, line;
    std::cout << "File name (e.g. water_1): ";
    std::getline(std::cin, name);

    if (!send("open new type waveaudio alias mic")) return 1;
    if (!send("set mic bitspersample 16 channels 1 samplespersec 16000 "
              "bytespersec 32000 alignment 2")) return 1;

    std::cout << "Press Enter to start";
    std::getline(std::cin, line);
    if (!send("record mic")) return 1;

    std::cout << "Recording... speak, then press Enter to stop";
    std::getline(std::cin, line);
    send("stop mic");
    if (send("save mic recordings\\" + name + ".wav"))
        std::cout << "Saved!\n";
    send("close mic");
}