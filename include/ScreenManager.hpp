#ifndef SCREEN_MANAGER_HPP
#define SCREEN_MANAGER_HPP

/*
Program: YouKnowBall
Deskripsi: Definisi kelas ScreenManager untuk mengelola navigasi layar dan visual antarmuka
Penulis: Kelompok 9 - DPBO
*/

#include <array>
#include <vector>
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

    MatchConfig setupConfig;
    std::array<sf::String, 2> setupNames;
    Table previewTable;
    sf::String setupError;
    int focusedControl = 0;
    int pressedControl = -1;

    void beginSetup(GameType mode);
    void handleMenuEvent(const sf::Event& event, sf::Vector2f mouse);
    void activateControl(int control);
    void drawMenu(sf::RenderTarget& target);
    void drawSetup(sf::RenderTarget& target);
#ifdef YKB_DEBUG
    bool debugOverlay = false;
    bool handleDebugKey(sf::Keyboard::Key key);
    void drawDebugOverlay(sf::RenderTarget& target) const;
#endif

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
