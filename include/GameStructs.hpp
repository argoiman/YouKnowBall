#ifndef GAME_STRUCTS_HPP
#define GAME_STRUCTS_HPP

/*
Program: YouKnowBall
Deskripsi: Definisi 7 struct kontrak data lintas modul (bersama PocketData membentuk 8 struct baseline)
Penulis: Kelompok 9 - DPBO
*/

#include <array>
#include <string>
#include <vector>
#include <SFML/System/Vector2.hpp>
#include "GameTypes.hpp"
#include "PocketData.hpp"
#include "ShotCommand.hpp"

struct MatchConfig {
    GameType gameType = GameType::EIGHT_BALL;
    OpponentType opponentType = OpponentType::LOCAL_PLAYER;
    std::array<std::string, 2> playerNames{{"Player 1", "Player 2"}};
    int timeLimitSeconds = 30;
    bool unlimitedTime = false;
};

#ifndef APP_SETTINGS_STRUCT_DEFINED
#define APP_SETTINGS_STRUCT_DEFINED
struct AppSettings {
    float musicVolume = 25.0f;
    float sfxVolume = 75.0f;
    float mouseSensitivity = 1.0f;
    DisplayMode displayMode = DisplayMode::WINDOWED;
    sf::Vector2u windowSize{1280, 720};
};
#endif

struct MatchRecord {
    int matchId = 0;
    std::string dateTime;
    GameType gameType = GameType::EIGHT_BALL;
    OpponentType opponentType = OpponentType::LOCAL_PLAYER;
    std::array<std::string, 2> playerNames{{"Player 1", "Player 2"}};
    std::string winnerName;
    std::string winReason;
    std::array<int, 2> pocketedCounts{{0, 0}};
    std::array<int, 2> foulCounts{{0, 0}};
    std::array<int, 2> shotCounts{{0, 0}};
    float activeDurationSeconds = 0.0f;
    int timeLimitSeconds = 30;
};

struct ShotStartState {
    std::vector<int> legalTargets;
    bool tableOpen = true;
    int activePlayerIndex = 0;
    bool isBreakShot = false;
};

struct ShotResult {
    int firstHitBallNumber = 0;
    std::vector<int> pocketedBallNumbers;
    bool cueBallPocketed = false;
    bool cushionAfterFirstContact = false;
    int numberedBallsHitCushionOnBreak = 0;
};

struct RuleOutcome {
    bool isFoul = false;
    FoulType foulType = FoulType::NONE;
    bool retainTurn = false;
    bool ballInHand = false;
    bool matchFinished = false;
    int winnerIndex = -1;
    std::vector<int> ballsToSpot;
};

#endif // GAME_STRUCTS_HPP
