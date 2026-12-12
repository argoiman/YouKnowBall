/*
Program: YouKnowBall
Deskripsi: Titik masuk utama aplikasi game biliar YouKnowBall
Penulis: Kelompok 9 - DPBO
*/

#ifdef _WIN32
#include <windows.h>
#endif

#include "GameApp.hpp"
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <iostream>
#include <string>

int main(int argc, char* argv[]) {
#ifdef _WIN32
    // Pastikan working directory mengarah ke direktori executable agar pemuatan aset font selalu berhasil
    char exePath[MAX_PATH];
    DWORD len = GetModuleFileNameA(NULL, exePath, MAX_PATH);
    if (len > 0 && len < MAX_PATH) {
        char* lastSlash = strrchr(exePath, '\\');
        if (!lastSlash) {
            lastSlash = strrchr(exePath, '/');
        }
        if (lastSlash) {
            *lastSlash = '\0';
            SetCurrentDirectoryA(exePath);
        }
    }
#endif

    GameApp app;
#ifdef YKB_DEBUG
    std::string qaDir = "data_qa";
    std::string diagLogPath;
    bool useFixedSeed = false;
    std::uint32_t fixedSeed = 202601u;
    for (int i = 1; i < argc; ++i) {
        if (std::strcmp(argv[i], "--qa-dir") == 0 && i + 1 < argc) {
            qaDir = argv[++i];
        } else if (std::strcmp(argv[i], "--seed") == 0 && i + 1 < argc) {
            const unsigned long parsed = std::strtoul(argv[++i], nullptr, 10);
            useFixedSeed = true;
            fixedSeed = static_cast<std::uint32_t>(parsed);
        } else if (std::strcmp(argv[i], "--diag-log") == 0 && i + 1 < argc) {
            diagLogPath = argv[++i];
        }
    }
    app.configureDebugQa(qaDir, useFixedSeed, fixedSeed, diagLogPath);
#else
    (void)argc;
    (void)argv;
#endif

    if (!app.initialize()) {
        std::cerr << "Inisialisasi aplikasi YouKnowBall gagal." << std::endl;
        return 1;
    }

    app.run();
    return 0;
}
