#ifndef SCREEN_MANAGER_HPP
#define SCREEN_MANAGER_HPP

/*
Program: YouKnowBall
Deskripsi: Definisi kelas ScreenManager untuk mengelola navigasi layar dan visual antarmuka
Penulis: Kelompok 9 - DPBO
*/

#include <array>
#include <SFML/Graphics.hpp>
#include "GameTypes.hpp"
#include "MatchSession.hpp"

class ScreenManager {
private:
    MatchSession& matchSession;
    ScreenType currentScreen;
    ScreenType previousScreen;
    sf::Vector2i mousePosition;
    sf::FloatRect currentViewport;

    std::array<sf::Texture, 16> ballTextures;
    sf::Font fontBold;
    sf::Font fontRegular;
    bool fontsLoaded;

    struct PocketAnimation {
        PocketEntry entry;
        float elapsed;
    };
    std::vector<PocketAnimation> pocketAnimations;

public:
    explicit ScreenManager(MatchSession& session);

    // Baseline methods sesuai spesifikasi v04 accPanduanReadme.md
    void setScreen(ScreenType screen);
    ScreenType getCurrentScreen() const;
    void handleEvent(const sf::Event& event, const sf::Vector2f& logicalMousePosition);
    void update(float deltaTime);
    void render(sf::RenderTarget& target);
    void setViewport(const sf::FloatRect& viewport);
    void openMatchSetup();
    void openSettings();
    void openHistory();
    void openHowToPlay();
};

#endif // SCREEN_MANAGER_HPP
