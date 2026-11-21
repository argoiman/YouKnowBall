#include "ScreenManager.hpp"
#include <iostream>
#include <stdexcept>

namespace {
void check(bool ok, const char* message) {
    if (!ok) throw std::runtime_error(message);
}
}

int main() try {
    MatchSession session;
    MatchConfig config;
    config.playerNames = {{"Uji satu", "Uji dua"}};
    config.timeLimitSeconds = 15;
    check(session.startMatch(config), "start");
    ScreenManager screen(session);
    screen.setScreen(ScreenType::GAME);
    auto key = [&](sf::Keyboard::Key code) {
        sf::Event event{};
        event.type = sf::Event::KeyPressed;
        event.key.code = code;
        screen.handleEvent(event, {});
        event.type = sf::Event::KeyReleased;
        screen.handleEvent(event, {});
    };
    auto power = [&](sf::Event::EventType type) {
        sf::Event event{};
        event.type = type;
        event.mouseButton.button = sf::Mouse::Left;
        screen.handleEvent(event, {1188, 398});
    };
    auto clean = [&](GameType mode, std::size_t count) {
        check(session.getConfig().gameType == mode && session.getTable().getBalls().size() == count, "rack/mode");
        check(session.getConfig().playerNames == config.playerNames && session.getConfig().timeLimitSeconds == 15, "config preserved");
        check(session.getState() == MatchState::AIMING && !session.isSettingPower() && session.getCue().getPower() == 0, "clean input");
        check(session.getActivePlayerIndex() == 0 && session.getPlayer(0).getBallGroup() == BallGroup::NONE &&
              session.getPlayer(1).getBallGroup() == BallGroup::NONE && session.getPlayer(0).getFoulCount() == 0, "clean players");
        check(!session.getLastShotResult().cueBallPocketed && session.getLastShotResult().pocketedBallNumbers.empty() &&
              session.takePocketEntries().empty(), "clean results and entries");
        for (const auto& ball : session.getTable().getBalls()) check(!ball.isPocketed() && !ball.isMoving(), "clean balls");
    };
#ifdef YKB_DEBUG
    key(sf::Keyboard::F2);
    clean(GameType::EIGHT_BALL, 16);
    key(sf::Keyboard::F1);
    key(sf::Keyboard::F2);
    check(session.getPlayer(0).getBallGroup() == BallGroup::SOLID && session.getPlayer(1).getBallGroup() == BallGroup::STRIPE, "fixture groups");
    power(sf::Event::MouseButtonPressed);
    check(session.isSettingPower(), "power drag started");
    key(sf::Keyboard::R);
    power(sf::Event::MouseButtonReleased);
    screen.update(1.0f / 60);
    clean(GameType::EIGHT_BALL, 16);
    power(sf::Event::MouseButtonPressed);
    power(sf::Event::MouseButtonReleased);
    key(sf::Keyboard::Num9);
    screen.update(1.0f / 60);
    clean(GameType::NINE_BALL, 10);
    power(sf::Event::MouseButtonPressed);
    power(sf::Event::MouseButtonReleased);
    screen.update(1.0f / 60);
    check(session.getState() == MatchState::SIMULATING, "shot started");
    key(sf::Keyboard::Num8);
    clean(GameType::EIGHT_BALL, 16);
    key(sf::Keyboard::R);
    clean(GameType::EIGHT_BALL, 16);
    std::cout << "PASS debug fixture, reset during drag, mode switch with pending and active shot\n";
#else
    key(sf::Keyboard::F1);
    key(sf::Keyboard::F2);
    key(sf::Keyboard::Num9);
    clean(GameType::EIGHT_BALL, 16);
    power(sf::Event::MouseButtonPressed);
    key(sf::Keyboard::R);
    check(session.isSettingPower(), "R disabled in release");
    std::cout << "PASS release ignores debug shortcuts\n";
#endif
    return 0;
} catch (const std::exception& e) {
    std::cerr << "FAIL " << e.what() << '\n';
    return 1;
}
