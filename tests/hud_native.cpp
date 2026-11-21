#include "ScreenManager.hpp"
#include <iostream>

int main() {
    MatchSession session;
    session.startMatch(MatchConfig());
    ScreenManager screen(session);
    screen.setScreen(ScreenType::GAME);
    sf::RenderWindow window(sf::VideoMode(1280, 720), "YouKnowBall - uji HUD", sf::Style::Titlebar);
    window.setFramerateLimit(60);
    sf::Texture texture;
    if (!texture.create(1280, 720)) return 1;
    auto capture = [&](const char* name) {
        for (int i = 0; i < 8; ++i) {
            sf::Event event;
            while (window.pollEvent(event)) {}
            window.clear(sf::Color(16, 25, 21));
            screen.render(window);
            window.display();
        }
        texture.update(window);
        auto image = texture.copyToImage();
        image.saveToFile(std::string("build/evidence/") + name + ".png");
        return image;
    };
    const auto blank = capture("hud_8_initial");
    auto& table = const_cast<Table&>(session.getTable()); // Fixture visual, bukan alur aturan.
    auto& player = const_cast<Player&>(session.getPlayer(0));
    player.setBallGroup(BallGroup::SOLID);
    const_cast<Player&>(session.getPlayer(1)).setBallGroup(BallGroup::STRIPE);
    const auto assigned = capture("hud_8_assigned");
    table.getBall(0)->setPocketed(true);
    table.getBall(15)->setPocketed(true);
    table.getBall(3)->setPocketed(true);
    const auto filled = capture("hud_8_pocketed");
    const auto white = [](sf::Color c) { return c.r > 195 && c.g > 195 && c.b > 190; };
    auto bright = [&](const sf::Image& im, unsigned x, unsigned y) {
        unsigned count = 0;
        for (unsigned dx = 0; dx < 22; ++dx)
            for (unsigned dy = 0; dy < 22; ++dy) count += white(im.getPixel(x + dx, y + dy));
        return count;
    };
    auto icon = [](const sf::Image& im, unsigned x, unsigned y) {
        return im.getPixel(x, y) != sf::Color(18, 31, 26);
    };
    for (unsigned i = 0; i < 7; ++i) {
        if (!icon(assigned, 283 + 29 * i, 70) || !icon(assigned, 837 + 29 * i, 70)) return 1;
    }
    if (icon(blank, 457, 70) || icon(blank, 1011, 70) ||
        icon(filled, 341, 70) || icon(filled, 1011, 70)) return 1;
    if (bright(blank, 49, 187) != 0 || bright(filled, 49, 187) < 12 ||
        bright(filled, 49, 214) < 12 || bright(filled, 49, 241) != 0 ||
        bright(filled, 49, 187) >= bright(filled, 49, 214)) {
        std::cerr << "FAIL tray kiri tidak berisi dua bola bernomor saja\n";
        return 1;
    }
    table.respotBall(3);
    const auto respot = capture("hud_8_respot");
    if (bright(respot, 49, 187) != bright(filled, 49, 214) || bright(respot, 49, 214) != 0 ||
        !icon(respot, 341, 70) || icon(respot, 1011, 70)) return 1;
    session.setGameMode(GameType::NINE_BALL);
    const auto first = capture("hud_9_initial");
    table.getBall(1)->setPocketed(true);
    table.getBall(2)->setPocketed(true);
    const auto next = capture("hud_9_pocketed");
    table.respotBall(2);
    const auto nineRespot = capture("hud_9_respot");
    for (unsigned i = 0; i < 9; ++i) {
        const auto x = 536 + 26 * i;
        const sf::Color bg(16, 25, 21);
        if (first.getPixel(x, 58) == bg || (next.getPixel(x, 58) == bg) != (i < 2) ||
            (nineRespot.getPixel(x, 58) == bg) != (i == 0)) {
            std::cerr << "FAIL ikon bersama 9-Ball tidak mengikuti pocket dan respot\n";
            return 1;
        }
    }
    if (bright(next, 49, 214) < 12) return 1;
    window.close();
    std::cout << "PASS HUD native: 7 ikon per kelompok, 9 ikon bersama, pocket/respot, tray tanpa scratch\n";
}
