/*
Program: YouKnowBall
Deskripsi: Titik masuk utama aplikasi game biliar YouKnowBall
Penulis: Kelompok 9 - DPBO
*/

#ifdef _WIN32
#include <windows.h>
#endif

#include "GameApp.hpp"
#include <iostream>

int main(int argc, char* argv[]) {
    (void)argc;
    (void)argv;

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
    if (!app.initialize()) {
        std::cerr << "Inisialisasi aplikasi YouKnowBall gagal." << std::endl;
        return 1;
    }

    app.run();
    return 0;
}
