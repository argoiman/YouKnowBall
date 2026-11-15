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
#include "GameStructs.hpp"
#include "MatchSession.hpp"

class ScreenManager;

class GameApp {
private:
    sf::RenderWindow window;
    bool running;
    sf::Clock frameClock;

    MatchSession matchSession;
    std::unique_ptr<ScreenManager> screenManager;
    AppSettings currentSettings;

    sf::Vector2f mapEventToLogicalCoords(const sf::Event& event) const;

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
