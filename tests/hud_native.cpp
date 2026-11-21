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
    table.getBall(0)->setPocketed(true);
    table.getBall(15)->setPocketed(true);
    table.getBall(3)->setPocketed(true);
    auto& player = const_cast<Player&>(session.getPlayer(0));
    player.setBallGroup(BallGroup::SOLID);
    const auto filled = capture("hud_8_pocketed");
    const auto white = [](sf::Color c) { return c.r > 195 && c.g > 195 && c.b > 190; };
    auto bright = [&](const sf::Image& im, unsigned x, unsigned y) {
        unsigned count = 0;
        for (unsigned dx = 0; dx < 22; ++dx)
            for (unsigned dy = 0; dy < 22; ++dy) count += white(im.getPixel(x + dx, y + dy));
        return count;
    };
    if (bright(blank, 49, 187) != 0 || bright(filled, 49, 187) < 12 ||
        bright(filled, 49, 214) < 12 || bright(filled, 49, 241) != 0 ||
        bright(filled, 49, 187) >= bright(filled, 49, 214)) {
        std::cerr << "FAIL tray kiri tidak berisi dua bola bernomor saja\n";
        return 1;
    }
    table.respotBall(3);
    const auto respot = capture("hud_8_respot");
    if (bright(respot, 49, 187) != bright(filled, 49, 214) || bright(respot, 49, 214) != 0) return 1;
    session.setGameMode(GameType::NINE_BALL);
    const auto first = capture("hud_9_initial");
    table.getBall(1)->setPocketed(true);
    table.getBall(2)->setPocketed(true);
    const auto next = capture("hud_9_target_3");
    if (first.getPixel(630, 58) == next.getPixel(630, 58) || bright(next, 49, 214) < 12) return 1;
    window.close();
    std::cout << "PASS native HUD: tray urut tanpa scratch, respot, kelompok 8-Ball dan target 9-Ball\n";
}
