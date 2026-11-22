#ifndef GAME_RULES_HPP
#define GAME_RULES_HPP

/*
Program: YouKnowBall
Deskripsi: Evaluasi aturan permainan 8-Ball dan 9-Ball berdasarkan ShotStartState dan ShotResult
Penulis: Kelompok 9 - DPBO
*/

#include <vector>
#include "GameTypes.hpp"
#include "GameStructs.hpp"
#include "Table.hpp"
#include "Player.hpp"

class GameRules {
private:
    GameType gameType;
    bool tableOpen;
    int chosenPocketId;

public:
    explicit GameRules(GameType type = GameType::EIGHT_BALL);

    void reset(GameType type);
    void setGameType(GameType type);
    GameType getGameType() const;

    void setTableOpen(bool open);
    bool isTableOpen() const;

    void setChosenPocketId(int pocketId);
    int getChosenPocketId() const;

    static bool isSolidBall(int ballNumber);
    static bool isStripeBall(int ballNumber);
    static BallGroup getBallGroup(int ballNumber);
    static std::vector<int> computeLegalTargets(GameType gameType,
                                                const Table& table,
                                                const Player& activePlayer,
                                                bool tableOpen);

    RuleOutcome evaluateShot(GameType gameType,
                             const ShotStartState& startState,
                             const ShotResult& result,
                             const Table& table,
                             const Player& shooter,
                             const Player& opponent) const;

    bool isLegalFirstContact(GameType gameType,
                             const ShotStartState& startState,
                             const ShotResult& result,
                             const Player& shooter) const;

    bool isFoul(const ShotResult& result,
                const ShotStartState& startState,
                GameType gameType,
                const Player& shooter) const;

    BallGroup determineGroup(const ShotResult& result) const;

    int getLowestActiveBall(const Table& table) const;

    bool isEightBallWin(const ShotResult& result,
                        const Player& shooter,
                        const Table& table) const;

    bool isNineBallWin(const ShotResult& result,
                       const Table& table) const;

    bool requiresBallInHand(const RuleOutcome& outcome) const;
};

#endif // GAME_RULES_HPP
