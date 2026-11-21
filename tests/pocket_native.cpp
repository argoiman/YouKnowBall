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
#ifdef YKB_DEBUG
    const auto initial = capture.copyToImage();
#endif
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
    if (!approach || elapsed <= 18 || session.getState() != MatchState::AIMING) return 1;
    std::cout << "PASS native SFML 1280x720: aim, power, approach, scratch, recovery, sequence\n";

    // Posisi awal dikendalikan fixture, lintasan dan event tetap dari simulasi asli.
    auto& table = const_cast<Table&>(session.getTable());
    for (int id = 0; id < 6; ++id) {
        session.restartMatch();
        screen.setScreen(ScreenType::GAME);
        const auto& pocket = table.getPockets().at(id);
        const auto mouth = TableGeometry::mouthCenter(pocket);
        auto& balls = table.getBalls();
        balls.clear();
        balls.emplace_back(0, mouth - pocket.outward * 89.0f, 15.0f);
        balls.emplace_back(3, mouth - pocket.outward * 47.0f, 15.0f);
        session.submitShot(ShotCommand(pocket.outward, 34.0f));
        bool captured = false;
        int age = 0;
        for (int i = 0; i < 150; ++i) {
            if (!frame()) return 1;
            if (!balls[1].isPocketed()) continue;
            if (age == 0) {
                if (TableGeometry::dot(balls[1].getPosition() - mouth, pocket.outward) <= 0 ||
                    !save("sink_" + std::to_string(id) + "_0")) return 1;
            }
            if (age == 5 && !save("sink_" + std::to_string(id) + "_5")) return 1;
            if (age == 20) {
                captured = save("sink_" + std::to_string(id) + "_20");
                break;
            }
            ++age;
        }
        if (!captured || session.getLastShotResult().pocketedBallNumbers != std::vector<int>{3}) {
            std::cerr << "FAIL pocket " << id << '\n';
            return 1;
        }
    }
    std::cout << "PASS enam pocket native: satu pot, tiga frame per pocket\n";
#ifdef YKB_DEBUG
    session.restartMatch();
    screen.setScreen(ScreenType::GAME);
    session.submitShot(ShotCommand({1, -1}, 45.0f));
    for (int i = 0; i < 160 && !session.getLastShotResult().cueBallPocketed; ++i) {
        if (!frame()) return 1;
    }
    if (!session.getLastShotResult().cueBallPocketed || !save("sink_reset_before")) return 1;
    sf::Event reset{};
    reset.type = sf::Event::KeyPressed;
    reset.key.code = sf::Keyboard::R;
    screen.handleEvent(reset, {});
    for (int i = 0; i < 4; ++i) if (!frame()) return 1;
    if (!save("sink_reset_after")) return 1;
    const auto after = capture.copyToImage();
    for (unsigned y = 104; y < 160; ++y) {
        for (unsigned x = 610; x < 670; ++x) {
            if (initial.getPixel(x, y) != after.getPixel(x, y)) {
                std::cerr << "FAIL animasi pocket tertinggal setelah reset\n";
                return 1;
            }
        }
    }
    if (session.getLastShotResult().cueBallPocketed || session.getPlayer(0).getFoulCount() != 0) return 1;
    std::cout << "PASS reset saat animasi aktif: piksel sama dengan rack awal, hasil dan foul bersih\n";
#endif
    window.close();
}
