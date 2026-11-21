#include "ScreenManager.hpp"
#include <iostream>
#include <stdexcept>

namespace {
void check(bool result, const char* message) {
    if (!result) throw std::runtime_error(message);
}
}

int main() {
    try {
        MatchSession session;
        ScreenManager screen(session);
        sf::RenderWindow window(sf::VideoMode(1280, 720), "YouKnowBall - uji setup", sf::Style::Titlebar);
        window.setFramerateLimit(60);
        auto click = [&](float x, float y) {
            sf::Event e{};
            e.type = sf::Event::MouseButtonPressed;
            e.mouseButton.button = sf::Mouse::Left;
            screen.handleEvent(e, {x, y});
            e.type = sf::Event::MouseButtonReleased;
            screen.handleEvent(e, {x, y});
        };
        auto key = [&](sf::Keyboard::Key code, bool shift = false) {
            sf::Event e{};
            e.type = sf::Event::KeyPressed;
            e.key.code = code;
            e.key.shift = shift;
            screen.handleEvent(e, {});
        };
        auto type = [&](const sf::String& text) {
            for (auto c : text) {
                sf::Event e{};
                e.type = sf::Event::TextEntered;
                e.text.unicode = c;
                screen.handleEvent(e, {});
            }
        };
        auto capture = [&](const char* name) {
            for (int i = 0; i < 8; ++i) {
                sf::Event e;
                while (window.pollEvent(e)) {}
                screen.update(1.0f / 60.0f);
                window.clear(sf::Color(16, 25, 21));
                screen.render(window);
                window.display();
            }
            sf::Texture image;
            check(image.create(1280, 720), "texture capture");
            image.update(window);
            check(image.copyToImage().saveToFile(std::string("build/evidence/") + name + ".png"), "capture");
        };
        check(screen.getCurrentScreen() == ScreenType::MAIN_MENU, "startup harus masuk Main Menu");
        MatchConfig bot;
        bot.opponentType = OpponentType::BOT;
        check(!session.startMatch(bot) && session.getState() == MatchState::SETUP,
              "sesi menolak Bot jika controller belum tersedia");
        capture("menu_initial");
        const int times[] = {0, 15, 30, 60};
        for (int i = 0; i < 4; ++i) {
            const bool eight = i % 2 == 0;
            click(270, eight ? 351 : 436);
            check(screen.getCurrentScreen() == ScreenType::MATCH_SETUP, "menu membuka setup mode yang dipilih");
            if (i == 0) {
                capture("setup_8_default");
                click(227, 617);
                check(screen.getCurrentScreen() == ScreenType::MAIN_MENU, "Kembali ke menu");
                key(sf::Keyboard::Tab);
                key(sf::Keyboard::Tab, true);
                key(sf::Keyboard::Return);
                check(screen.getCurrentScreen() == ScreenType::MATCH_SETUP, "setup terbuka lewat keyboard");
                click(508, 212);
                capture("setup_8_bot_unavailable");
                click(542, 617);
                check(screen.getCurrentScreen() == ScreenType::MATCH_SETUP && session.getState() == MatchState::SETUP,
                      "Bot tanpa controller tidak boleh mulai");
                click(265, 212);
                click(260, 324);
                type("   ");
                click(530, 324);
                type("Dewi");
                click(542, 617);
                check(screen.getCurrentScreen() == ScreenType::MATCH_SETUP, "nama kosong/spasi ditolak");
                capture("setup_8_invalid_name");
            }
            click(260, 324);
            type(sf::String(L"  R\u00E1pid  "));
            click(530, 324);
            if (i != 0) type("Dewi");
            if (i != 3) click(222 + 132.0f * i, 434);
            if (i == 1) capture("setup_9_custom");
            click(542, 617);
            check(screen.getCurrentScreen() == ScreenType::GAME, "nama valid membuka permainan");
            const auto& cfg = session.getConfig();
            check(cfg.gameType == (eight ? GameType::EIGHT_BALL : GameType::NINE_BALL), "mode disimpan");
            check(cfg.opponentType == OpponentType::LOCAL_PLAYER && cfg.playerNames[0] == u8"R\u00E1pid" &&
                  session.getPlayer(0).getName() == u8"R\u00E1pid" && session.getPlayer(1).getName() == "Dewi", "nama dan lawan tersimpan");
            check(cfg.unlimitedTime == (times[i] == 0) && (cfg.unlimitedTime || cfg.timeLimitSeconds == times[i]), "timer sesuai konfigurasi");
            check(session.getTable().getBalls().size() == (eight ? 16u : 10u), "rack mengikuti konfigurasi");
            click(640, 140);
            click(1188, 398);
            screen.update(1.0f / 60.0f);
            check(session.getState() == MatchState::SIMULATING, "pukulan dapat dimulai dari sesi menu");
            key(eight ? sf::Keyboard::Num9 : sf::Keyboard::Num8);
            key(sf::Keyboard::R);
            check(session.getConfig().gameType == (eight ? GameType::EIGHT_BALL : GameType::NINE_BALL) &&
                  session.getState() == MatchState::SIMULATING, "shortcut lama tidak mengganti mode atau reset pukulan");
            for (int frame = 0; frame < 90; ++frame) screen.update(1.0f / 60.0f);
            check(session.getState() == MatchState::AIMING && session.getLastShotResult().cueBallPocketed,
                  "sesi dapat menerima bidikan lagi setelah scratch");
            if (i == 1) capture("game_9_configured");
            if (i == 2) capture("game_8_configured");
            screen.setScreen(ScreenType::MAIN_MENU);
        }
        window.close();
        std::cout << "PASS Main Menu/Setup native: dua mode, keyboard, Kembali, nama UTF-8, Bot diblokir, empat timer, rack dan HUD\n";
    } catch (const std::exception& e) {
        std::cerr << "FAIL " << e.what() << '\n';
        return 1;
    }
}
