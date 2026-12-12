/*
Program: YouKnowBall
Deskripsi: Implementasi evaluasi aturan pertandingan 8-Ball dan 9-Ball sesuai baseline proyek
Penulis: Kelompok 9 - DPBO
*/

#include "GameRules.hpp"
#include <algorithm>
#include <limits>

GameRules::GameRules(GameType type)
    : gameType(type),
      tableOpen(true),
      chosenPocketId(-1) {
}

void GameRules::reset(GameType type) {
    gameType = type;
    tableOpen = true;
    chosenPocketId = -1;
}

void GameRules::setGameType(GameType type) {
    gameType = type;
}

GameType GameRules::getGameType() const {
    return gameType;
}

void GameRules::setTableOpen(bool open) {
    tableOpen = open;
}

bool GameRules::isTableOpen() const {
    return tableOpen;
}

void GameRules::setChosenPocketId(int pocketId) {
    chosenPocketId = pocketId;
}

int GameRules::getChosenPocketId() const {
    return chosenPocketId;
}

bool GameRules::isSolidBall(int ballNumber) {
    return ballNumber >= 1 && ballNumber <= 7;
}

bool GameRules::isStripeBall(int ballNumber) {
    return ballNumber >= 9 && ballNumber <= 15;
}

BallGroup GameRules::getBallGroup(int ballNumber) {
    if (isSolidBall(ballNumber)) {
        return BallGroup::SOLID;
    }
    if (isStripeBall(ballNumber)) {
        return BallGroup::STRIPE;
    }
    return BallGroup::NONE;
}

std::vector<int> GameRules::computeLegalTargets(GameType mode,
                                                const Table& table,
                                                const Player& activePlayer,
                                                bool isOpen) {
    std::vector<int> targets;

    if (mode == GameType::NINE_BALL) {
        int lowest = std::numeric_limits<int>::max();
        for (const auto& ball : table.getBalls()) {
            int n = ball.getNumber();
            if (n > 0 && !ball.isPocketed() && n < lowest) {
                lowest = n;
            }
        }
        if (lowest != std::numeric_limits<int>::max()) {
            targets.push_back(lowest);
        }
        return targets;
    }

    BallGroup group = activePlayer.getBallGroup();
    if (isOpen || group == BallGroup::NONE) {
        for (const auto& ball : table.getBalls()) {
            int n = ball.getNumber();
            if (n >= 1 && n <= 15 && n != 8 && !ball.isPocketed()) {
                targets.push_back(n);
            }
        }
        if (targets.empty()) {
            const Ball* b8 = table.getBall(8);
            if (b8 && !b8->isPocketed()) {
                targets.push_back(8);
            }
        }
        return targets;
    }

    for (const auto& ball : table.getBalls()) {
        int n = ball.getNumber();
        if (n <= 0 || n == 8 || ball.isPocketed()) {
            continue;
        }
        if (group == BallGroup::SOLID && isSolidBall(n)) {
            targets.push_back(n);
        } else if (group == BallGroup::STRIPE && isStripeBall(n)) {
            targets.push_back(n);
        }
    }

    if (targets.empty()) {
        const Ball* b8 = table.getBall(8);
        if (b8 && !b8->isPocketed()) {
            targets.push_back(8);
        }
    }

    return targets;
}

int GameRules::getLowestActiveBall(const Table& table) const {
    int lowest = std::numeric_limits<int>::max();
    for (const auto& ball : table.getBalls()) {
        int n = ball.getNumber();
        if (n > 0 && !ball.isPocketed() && n < lowest) {
            lowest = n;
        }
    }
    return (lowest == std::numeric_limits<int>::max()) ? 0 : lowest;
}

bool GameRules::isLegalFirstContact(GameType mode,
                                    const ShotStartState& startState,
                                    const ShotResult& result,
                                    const Player& shooter) const {
    if (result.firstHitBallNumber <= 0) {
        return false;
    }

    if (!startState.legalTargets.empty()) {
        return std::find(startState.legalTargets.begin(),
                         startState.legalTargets.end(),
                         result.firstHitBallNumber) != startState.legalTargets.end();
    }

    if (mode == GameType::NINE_BALL) {
        if (startState.isBreakShot) {
            return result.firstHitBallNumber == 1;
        }
        return result.firstHitBallNumber >= 1 && result.firstHitBallNumber <= 9;
    }

    if (startState.isBreakShot) {
        return result.firstHitBallNumber >= 1 && result.firstHitBallNumber <= 15;
    }

    BallGroup group = shooter.getBallGroup();
    if (startState.tableOpen || group == BallGroup::NONE) {
        return isSolidBall(result.firstHitBallNumber) || isStripeBall(result.firstHitBallNumber);
    }

    return getBallGroup(result.firstHitBallNumber) == group || result.firstHitBallNumber == 8;
}

bool GameRules::isFoul(const ShotResult& result,
                       const ShotStartState& startState,
                       GameType mode,
                       const Player& shooter) const {
    if (result.cueBallPocketed) {
        return true;
    }

    if (!isLegalFirstContact(mode, startState, result, shooter)) {
        return true;
    }

    const bool anyPocketed = !result.pocketedBallNumbers.empty();
    if (startState.isBreakShot) {
        if (!anyPocketed && result.numberedBallsHitCushionOnBreak < 4) {
            return true;
        }
    } else if (!anyPocketed && !result.cushionAfterFirstContact) {
        return true;
    }

    return false;
}

BallGroup GameRules::determineGroup(const ShotResult& result) const {
    if (result.cueBallPocketed) {
        return BallGroup::NONE;
    }

    bool hasSolid = false;
    bool hasStripe = false;

    for (int num : result.pocketedBallNumbers) {
        if (num == 8) {
            return BallGroup::NONE;
        }
        if (isSolidBall(num)) {
            hasSolid = true;
        } else if (isStripeBall(num)) {
            hasStripe = true;
        }
    }

    if (hasSolid && !hasStripe) {
        return BallGroup::SOLID;
    }
    if (hasStripe && !hasSolid) {
        return BallGroup::STRIPE;
    }
    return BallGroup::NONE;
}

bool GameRules::isEightBallWin(const ShotResult& result,
                               const Player& shooter,
                               const Table& table) const {
    const bool eightPocketed = (std::find(result.pocketedBallNumbers.begin(),
                                          result.pocketedBallNumbers.end(),
                                          8) != result.pocketedBallNumbers.end());
    if (!eightPocketed || result.cueBallPocketed) {
        return false;
    }

    if (result.firstHitBallNumber != 8) {
        return false;
    }

    const BallGroup group = shooter.getBallGroup();
    if (group == BallGroup::NONE) {
        return false;
    }

    for (const auto& ball : table.getBalls()) {
        if (ball.isPocketed()) {
            continue;
        }
        if (getBallGroup(ball.getNumber()) == group) {
            return false;
        }
    }

    return true;
}

bool GameRules::isNineBallWin(const ShotResult& result,
                              const Table& table) const {
    const bool ninePocketed = (std::find(result.pocketedBallNumbers.begin(),
                                         result.pocketedBallNumbers.end(),
                                         9) != result.pocketedBallNumbers.end());
    if (!ninePocketed || result.cueBallPocketed || result.firstHitBallNumber <= 0) {
        return false;
    }

    const int lowestRemaining = getLowestActiveBall(table);
    if (lowestRemaining > 0 && result.firstHitBallNumber > lowestRemaining) {
        return false;
    }

    return true;
}

bool GameRules::requiresBallInHand(const RuleOutcome& outcome) const {
    return outcome.ballInHand && !outcome.matchFinished;
}

RuleOutcome GameRules::evaluateShot(GameType mode,
                                    const ShotStartState& startState,
                                    const ShotResult& result,
                                    const Table& table,
                                    const Player& shooter,
                                    const Player& opponent) const {
    (void)opponent;

    RuleOutcome outcome;
    const int activeIdx = startState.activePlayerIndex;
    const int opponentIdx = 1 - activeIdx;
    const bool legalContact = isLegalFirstContact(mode, startState, result, shooter);
    const bool foul = isFoul(result, startState, mode, shooter);

    auto classifyStandardFoul = [&]() -> FoulType {
        if (result.cueBallPocketed) {
            return FoulType::SCRATCH;
        }
        if (!legalContact) {
            return FoulType::WRONG_BALL_FIRST;
        }
        return FoulType::NO_CUSHION;
    };

    const bool ballEightPocketed = (std::find(result.pocketedBallNumbers.begin(),
                                              result.pocketedBallNumbers.end(),
                                              8) != result.pocketedBallNumbers.end());
    const bool ballNinePocketed = (std::find(result.pocketedBallNumbers.begin(),
                                             result.pocketedBallNumbers.end(),
                                             9) != result.pocketedBallNumbers.end());

    if (mode == GameType::EIGHT_BALL) {
        if (ballEightPocketed) {
            if (startState.isBreakShot) {
                outcome.ballsToSpot.push_back(8);
                if (foul) {
                    outcome.isFoul = true;
                    outcome.foulType = classifyStandardFoul();
                    outcome.retainTurn = false;
                    outcome.ballInHand = true;
                    if (result.cueBallPocketed) {
                        outcome.ballsToSpot.push_back(0);
                    }
                } else {
                    outcome.isFoul = false;
                    outcome.retainTurn = true;
                    outcome.ballInHand = false;
                }
                return outcome;
            }

            const bool eightWasLegalTarget =
                (shooter.getBallGroup() != BallGroup::NONE) &&
                (startState.legalTargets.empty() ||
                 std::find(startState.legalTargets.begin(),
                           startState.legalTargets.end(),
                           8) != startState.legalTargets.end());

            bool ownGroupRemaining = false;
            const BallGroup shooterGroup = shooter.getBallGroup();
            if (shooterGroup != BallGroup::NONE) {
                for (const auto& ball : table.getBalls()) {
                    if (!ball.isPocketed() && getBallGroup(ball.getNumber()) == shooterGroup) {
                        ownGroupRemaining = true;
                        break;
                    }
                }
            }

            if (!foul && eightWasLegalTarget && isEightBallWin(result, shooter, table)) {
                outcome.isFoul = false;
                outcome.matchFinished = true;
                outcome.winnerIndex = activeIdx;
                outcome.retainTurn = false;
                outcome.ballInHand = false;
                return outcome;
            }

            outcome.isFoul = true;
            if (result.cueBallPocketed) {
                outcome.foulType = FoulType::SCRATCH;
            } else if (!eightWasLegalTarget || ownGroupRemaining) {
                outcome.foulType = FoulType::POCKETED_8_EARLY;
            } else if (!legalContact || result.firstHitBallNumber != 8) {
                outcome.foulType = FoulType::WRONG_BALL_FIRST;
            } else {
                outcome.foulType = classifyStandardFoul();
            }
            outcome.matchFinished = true;
            outcome.winnerIndex = opponentIdx;
            outcome.retainTurn = false;
            outcome.ballInHand = false;
            return outcome;
        }

        if (foul) {
            outcome.isFoul = true;
            outcome.foulType = classifyStandardFoul();
            outcome.retainTurn = false;
            outcome.ballInHand = true;
            if (result.cueBallPocketed) {
                outcome.ballsToSpot.push_back(0);
            }
            return outcome;
        }

        bool retain = false;
        const BallGroup ownGroup = shooter.getBallGroup();
        if (startState.tableOpen || ownGroup == BallGroup::NONE) {
            for (int num : result.pocketedBallNumbers) {
                if (isSolidBall(num) || isStripeBall(num)) {
                    retain = true;
                    break;
                }
            }
        } else {
            for (int num : result.pocketedBallNumbers) {
                if (getBallGroup(num) == ownGroup) {
                    retain = true;
                    break;
                }
            }
        }

        outcome.isFoul = false;
        outcome.retainTurn = retain;
        outcome.ballInHand = false;
        return outcome;
    }

    // Mode 9-Ball
    if (foul) {
        outcome.isFoul = true;
        outcome.foulType = classifyStandardFoul();
        outcome.retainTurn = false;
        outcome.ballInHand = true;
        if (result.cueBallPocketed) {
            outcome.ballsToSpot.push_back(0);
        }
        if (ballNinePocketed) {
            outcome.ballsToSpot.push_back(9);
        }
        return outcome;
    }

    if (ballNinePocketed) {
        if (startState.isBreakShot) {
            outcome.isFoul = false;
            outcome.matchFinished = false;
            outcome.retainTurn = true;
            outcome.ballInHand = false;
            outcome.ballsToSpot.push_back(9);
            return outcome;
        }

        if (legalContact && isNineBallWin(result, table)) {
            outcome.isFoul = false;
            outcome.matchFinished = true;
            outcome.winnerIndex = activeIdx;
            outcome.retainTurn = false;
            outcome.ballInHand = false;
            return outcome;
        }
    }

    outcome.isFoul = false;
    outcome.retainTurn = !result.pocketedBallNumbers.empty();
    outcome.ballInHand = false;
    return outcome;
}
