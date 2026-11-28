#ifndef GAME_APP_HPP
#define GAME_APP_HPP

/*
Program: YouKnowBall
Deskripsi: Definisi kelas GameApp untuk mengelola siklus hidup, window SFML, dan loop aplikasi
Penulis: Kelompok 9 - DPBO
*/

#include <memory>
#include <string>
#include <SFML/Graphics.hpp>
#include "GameTypes.hpp"
#include "GameStructs.hpp"
#include "MatchSession.hpp"
#include "StorageManager.hpp"
#include "AudioManager.hpp"

class ScreenManager;

class GameApp {
private:
    sf::RenderWindow window;
    bool running;
    sf::Clock frameClock;

    StorageManager storageManager;
    AudioManager audioManager;
    MatchSession matchSession;
    std::unique_ptr<ScreenManager> screenManager;
    AppSettings currentSettings;
    DisplayMode activeDisplayMode;
    sf::Vector2u lastWindowedSize;

    sf::Vector2f mapEventToLogicalCoords(const sf::Event& event) const;
    void createWindowForMode(DisplayMode mode, sf::Vector2u windowedSize);
    void updateViewportForCurrentWindow();

public:
    GameApp();
    ~GameApp();

    bool initialize();
    void run();
    void processEvents();
    void update(float deltaTime);
    void render();
    void applyDisplaySettings(const AppSettings& settings);
    bool applyAndSaveSettings(const AppSettings& settings, std::string& errorOut);
    void shutdown();

    const AppSettings& getCurrentSettings() const;
    StorageManager& getStorageManager();
    AudioManager& getAudioManager();
};

#endif // GAME_APP_HPP
