#ifndef GAME_APP_HPP
#define GAME_APP_HPP

/*
Program: YouKnowBall
Deskripsi: Definisi kelas GameApp untuk mengelola siklus hidup, window SFML, dan loop aplikasi
Penulis: Kelompok 9 - DPBO
*/

#include <cstdint>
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
#ifdef YKB_DEBUG
    std::string debugQaDataDir;
    std::string debugDiagLogPath;
    bool debugHasFixedSeed;
    std::uint32_t debugFixedSeed;
#endif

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
#ifdef YKB_DEBUG
    void configureDebugQa(const std::string& qaDataDir,
                          bool useFixedSeed,
                          std::uint32_t fixedSeed,
                          const std::string& diagLogPath = "");
#endif
};

#endif // GAME_APP_HPP
