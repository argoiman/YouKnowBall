#include "ScreenManager.hpp"
#include <SFML/Graphics.hpp>
#include <iostream>
#include <string>

int main() {
    MatchSession session;
    session.startMatch(MatchConfig());
    ScreenManager screen(session);
    screen.setScreen(ScreenType::GAME);
    sf::RenderWindow window(sf::VideoMode(1280, 720), "YouKnowBall - uji pocket", sf::Style::Titlebar);
    window.setFramerateLimit(60);
    sf::Texture capture;
    if (!capture.create(1280, 720)) return 1;
    auto event = [&](sf::Event::EventType type, float x, float y) {
        sf::Event e{};
        e.type = type;
        e.mouseButton.button = sf::Mouse::Left;
        screen.handleEvent(e, {x, y});
    };
    auto frame = [&] {
        sf::Event e;
        while (window.pollEvent(e)) if (e.type == sf::Event::Closed) window.close();
        if (!window.isOpen()) return false;
        screen.update(1.0f / 60.0f);
        window.clear(sf::Color(16, 25, 21));
        screen.render(window);
        window.display();
        return true;
    };
    auto save = [&](const std::string& name) {
        capture.update(window);
        return capture.copyToImage().saveToFile("build/evidence/" + name + ".png");
    };
    for (int i = 0; i < 8; ++i) if (!frame()) return 1;
    if (!save("pocket_8ball_initial")) return 1;
    event(sf::Event::MouseButtonPressed, 640, 140);
    event(sf::Event::MouseButtonReleased, 640, 140);
    event(sf::Event::MouseButtonPressed, 1188, 398);
    event(sf::Event::MouseButtonReleased, 1188, 398);
    bool approach = false;
    int elapsed = -1;
    for (int i = 0; i < 160; ++i) {
        if (!frame()) return 1;
        const auto* cue = session.getTable().getBall(0);
        if (!approach && cue->getPosition().y > 140 && cue->getPosition().y < 158) {
            approach = save("pocket_01_approach");
        }
        if (elapsed < 0 && session.getLastShotResult().cueBallPocketed) elapsed = 0;
        if (elapsed >= 0) {
            if ((elapsed == 0 || elapsed == 5 || elapsed == 10 || elapsed == 18) &&
                !save("pocket_after_" + std::to_string(elapsed))) return 1;
            if (++elapsed > 18) break;
        }
    }
    window.close();
    if (!approach || elapsed <= 18 || session.getState() != MatchState::AIMING) return 1;
    std::cout << "PASS native SFML 1280x720: aim, power, approach, scratch, recovery, sequence\n";
}
