#ifndef GAME_APP_HPP
#define GAME_APP_HPP

/*
Program: YouKnowBall
Deskripsi: Definisi kelas GameApp untuk mengelola siklus hidup, window SFML, dan loop aplikasi
Penulis: Kelompok 9 - DPBO
*/

#include <memory>
#include <SFML/Graphics.hpp>
#include "GameTypes.hpp"
#include "Table.hpp"
#include "Cue.hpp"
#include "HumanController.hpp"

class ScreenManager;

#ifndef APP_SETTINGS_STRUCT_DEFINED
#define APP_SETTINGS_STRUCT_DEFINED
struct AppSettings {
    float musicVolume{70.0f};
    float sfxVolume{85.0f};
    float mouseSensitivity{1.0f};
    DisplayMode displayMode{DisplayMode::WINDOWED};
    sf::Vector2u windowSize{1280, 720};
};
#endif

class GameApp {
private:
    sf::RenderWindow window;
    bool running;
    sf::Clock frameClock;

    // Technical wiring Stage 1: GameApp memiliki Table, Cue, dan ScreenManager
    Table table;
    Cue cue;
    HumanController humanController;
    std::unique_ptr<ScreenManager> screenManager;
    AppSettings currentSettings;

public:
    GameApp();
    ~GameApp();

    bool initialize();
    void run();
    void processEvents();
    void update(float deltaTime);
    void render();
    void applyDisplaySettings(const AppSettings& settings);
    void shutdown();
};

#endif // GAME_APP_HPP
