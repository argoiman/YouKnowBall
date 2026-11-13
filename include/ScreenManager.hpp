#ifndef SCREEN_MANAGER_HPP
#define SCREEN_MANAGER_HPP

/*
Program: YouKnowBall
Deskripsi: Definisi kelas ScreenManager untuk mengelola navigasi layar dan visual antarmuka
Penulis: Kelompok 9 - DPBO
*/

#include <SFML/Graphics.hpp>
#include <array>
#include "GameTypes.hpp"
#include "Table.hpp"
#include "Cue.hpp"

class ScreenManager {
private:
    Table& table;
    Cue& cue;
    ScreenType currentScreen;
    ScreenType previousScreen;
    sf::Vector2i mousePosition;
    sf::FloatRect currentViewport;
    GameType currentMode;

    std::array<sf::Texture, 16> ballTextures;
    sf::Font fontBold;
    sf::Font fontRegular;
    bool fontsLoaded;

public:
    // Constructor injection sesuai persetujuan master untuk technical wiring Stage 1
    ScreenManager(Table& table, Cue& cue);

    // Baseline methods sesuai spesifikasi v04 readmeFinal.md
    void setScreen(ScreenType screen);
    ScreenType getCurrentScreen() const;
    void handleEvent(const sf::Event& event);
    void update(float deltaTime);
    void render(sf::RenderTarget& target);
    void setViewport(const sf::FloatRect& viewport);
    void openMatchSetup();
    void openSettings();
    void openHistory();
    void openHowToPlay();
};

#endif // SCREEN_MANAGER_HPP
