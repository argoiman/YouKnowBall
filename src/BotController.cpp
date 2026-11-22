/*
Program: YouKnowBall
Deskripsi: Implementasi heuristik Bot Easy (pemilihan target legal, titik mulut pocket, arah, dan power)
Penulis: Kelompok 9 - DPBO
*/

#include "BotController.hpp"
#include "TableGeometry.hpp"
#include <algorithm>
#include <cmath>
#include <limits>
#include <vector>

BotController::BotController(const Table* tbl, const Player* bot, GameType mode)
    : targetBallNumber(0),
      targetPocketId(-1),
      candidateDirection(1.0f, 0.0f),
      candidatePower(45.0f),
      isThinking(false),
      table(tbl),
      botPlayer(bot),
      rules(nullptr),
      gameType(mode),
      thinkTimer(0.0f),
      thinkDuration(0.75f),
      shotCommandReady(false) {
}

void BotController::setContext(const Table* tbl, const Player* bot, GameType mode) {
    table = tbl;
    botPlayer = bot;
    gameType = mode;
}

void BotController::setRules(const GameRules* gameRules) {
    rules = gameRules;
}

bool BotController::isBotThinking() const {
    return isThinking;
}

bool BotController::isPathClear(const Table& tbl,
                                const sf::Vector2f& from,
                                const sf::Vector2f& to,
                                int ignoreBallA,
                                int ignoreBallB,
                                float clearanceRadius) const {
    const sf::Vector2f seg = to - from;
    const float lenSq = seg.x * seg.x + seg.y * seg.y;
    if (lenSq < 0.0001f) {
        return true;
    }

    const float len = std::sqrt(lenSq);
    const sf::Vector2f dir = seg / len;

    for (const auto& ball : tbl.getBalls()) {
        const int num = ball.getNumber();
        if (ball.isPocketed() || num == ignoreBallA || num == ignoreBallB) {
            continue;
        }

        const sf::Vector2f rel = ball.getPosition() - from;
        const float proj = rel.x * dir.x + rel.y * dir.y;
        if (proj <= 0.0f || proj >= len) {
            continue;
        }

        const float perpSq = (rel.x * rel.x + rel.y * rel.y) - proj * proj;
        const float minClear = clearanceRadius + ball.getRadius() * 0.92f;
        if (perpSq < minClear * minClear) {
            return false;
        }
    }

    return true;
}

ShotCommand BotController::chooseShot(const Table& tbl, const Player& bot, GameType mode) const {
    const Ball* cueBall = tbl.getBall(0);
    if (!cueBall || cueBall->isPocketed()) {
        return ShotCommand();
    }

    const bool isOpen = (rules != nullptr) ? rules->isTableOpen() : (bot.getBallGroup() == BallGroup::NONE);
    const std::vector<int> legalTargets = GameRules::computeLegalTargets(mode, tbl, bot, isOpen);
    if (legalTargets.empty()) {
        return ShotCommand();
    }

    const sf::Vector2f cuePos = cueBall->getPosition();
    const float cueR = cueBall->getRadius();

    // Deteksi kondisi awal break (seluruh object ball masih aktif di area rack)
    int activeObjects = 0;
    for (const auto& b : tbl.getBalls()) {
        if (b.getNumber() > 0 && !b.isPocketed()) {
            ++activeObjects;
        }
    }
    const int expectedRackCount = (mode == GameType::EIGHT_BALL) ? 15 : 9;
    if (activeObjects == expectedRackCount &&
        std::abs(cuePos.x - TableGeometry::HEAD_SPOT_X) < 2.0f &&
        std::abs(cuePos.y - TableGeometry::HEAD_SPOT_Y) < 2.0f) {
        const Ball* apex = tbl.getBall(1);
        if (apex && !apex->isPocketed()) {
            sf::Vector2f breakDir = apex->getPosition() - cuePos;
            const float len = std::sqrt(breakDir.x * breakDir.x + breakDir.y * breakDir.y);
            if (len > 0.001f) {
                return ShotCommand(breakDir / len, 86.0f);
            }
        }
    }

    float bestScore = -std::numeric_limits<float>::max();
    sf::Vector2f bestDir(1.0f, 0.0f);
    float bestPower = 48.0f;
    bool foundCandidate = false;

    const auto& pockets = tbl.getPockets();
    for (int targetNum : legalTargets) {
        const Ball* target = tbl.getBall(targetNum);
        if (!target || target->isPocketed()) {
            continue;
        }

        const sf::Vector2f targetPos = target->getPosition();
        const float targetR = target->getRadius();

        for (const auto& pocket : pockets) {
            // Memakai titik tengah mulut pocket sesuai handoff geometri Minggu 12
            const sf::Vector2f aimPocket = TableGeometry::mouthCenter(pocket);
            sf::Vector2f toPocket = aimPocket - targetPos;
            const float distToPocket = std::sqrt(toPocket.x * toPocket.x + toPocket.y * toPocket.y);
            if (distToPocket < 1.0f) {
                continue;
            }
            const sf::Vector2f dirToPocket = toPocket / distToPocket;

            const sf::Vector2f ghostPos = targetPos - dirToPocket * (cueR + targetR);
            sf::Vector2f toGhost = ghostPos - cuePos;
            const float distToGhost = std::sqrt(toGhost.x * toGhost.x + toGhost.y * toGhost.y);
            if (distToGhost < 1.0f) {
                continue;
            }
            const sf::Vector2f dirToGhost = toGhost / distToGhost;

            const float alignment = dirToGhost.x * dirToPocket.x + dirToGhost.y * dirToPocket.y;
            if (alignment <= 0.22f) {
                continue;
            }

            const bool cueClear = isPathClear(tbl, cuePos, ghostPos, 0, targetNum, cueR);
            const bool objectClear = isPathClear(tbl, targetPos, aimPocket, 0, targetNum, targetR);

            float score = alignment * 140.0f - (distToGhost + distToPocket) * 0.12f;
            if (!cueClear) {
                score -= 95.0f;
            }
            if (!objectClear) {
                score -= 75.0f;
            }

            if (score > bestScore) {
                bestScore = score;
                bestDir = dirToGhost;
                const float totalDist = distToGhost + distToPocket;
                const float rawPower = 34.0f + (totalDist / 900.0f) * 34.0f + (1.0f - alignment) * 14.0f;
                bestPower = std::max(30.0f, std::min(74.0f, rawPower));
                foundCandidate = true;
            }
        }
    }

    // Fallback: arahkan langsung ke bola legal terdekat jika tidak ada sudut pocket bersih
    if (!foundCandidate) {
        float nearestDistSq = std::numeric_limits<float>::max();
        for (int targetNum : legalTargets) {
            const Ball* target = tbl.getBall(targetNum);
            if (!target || target->isPocketed()) {
                continue;
            }
            sf::Vector2f diff = target->getPosition() - cuePos;
            const float distSq = diff.x * diff.x + diff.y * diff.y;
            if (distSq > 1.0f && distSq < nearestDistSq) {
                nearestDistSq = distSq;
                bestDir = diff / std::sqrt(distSq);
                bestPower = 48.0f;
                foundCandidate = true;
            }
        }
    }

    if (!foundCandidate) {
        return ShotCommand(sf::Vector2f(1.0f, 0.0f), 40.0f);
    }

    // Sedikit deviasi sudut khas Bot Easy agar permainan tetap natural
    const float jitter = (static_cast<float>((legalTargets.front() * 37) % 11) - 5.0f) * 0.0045f;
    const float cs = std::cos(jitter);
    const float sn = std::sin(jitter);
    sf::Vector2f finalDir(bestDir.x * cs - bestDir.y * sn, bestDir.x * sn + bestDir.y * cs);
    const float norm = std::sqrt(finalDir.x * finalDir.x + finalDir.y * finalDir.y);
    if (norm > 0.0001f) {
        finalDir /= norm;
    }

    return ShotCommand(finalDir, bestPower);
}

sf::Vector2f BotController::chooseBallInHandPosition(const Table& tbl, const Player& bot, GameType mode) const {
    const bool isOpen = (rules != nullptr) ? rules->isTableOpen() : (bot.getBallGroup() == BallGroup::NONE);
    const std::vector<int> legalTargets = GameRules::computeLegalTargets(mode, tbl, bot, isOpen);

    if (!legalTargets.empty()) {
        const Ball* target = tbl.getBall(legalTargets.front());
        if (target && !target->isPocketed()) {
            const sf::Vector2f targetPos = target->getPosition();
            for (const auto& pocket : tbl.getPockets()) {
                const sf::Vector2f aimPocket = TableGeometry::mouthCenter(pocket);
                sf::Vector2f toPocket = aimPocket - targetPos;
                const float len = std::sqrt(toPocket.x * toPocket.x + toPocket.y * toPocket.y);
                if (len < 1.0f) {
                    continue;
                }
                const sf::Vector2f dir = toPocket / len;
                const sf::Vector2f candidate = targetPos - dir * 95.0f;
                if (tbl.canPlaceCueBall(candidate)) {
                    return candidate;
                }
            }
        }
    }

    const sf::Vector2f headSpot(TableGeometry::HEAD_SPOT_X, TableGeometry::HEAD_SPOT_Y);
    if (tbl.canPlaceCueBall(headSpot)) {
        return headSpot;
    }

    for (float x = TableGeometry::PLAYING_AREA_X + 60.0f;
         x <= TableGeometry::PLAYING_AREA_X + TableGeometry::PLAYING_AREA_WIDTH - 60.0f;
         x += 40.0f) {
        for (float y = TableGeometry::PLAYING_AREA_Y + 60.0f;
             y <= TableGeometry::PLAYING_AREA_Y + TableGeometry::PLAYING_AREA_HEIGHT - 60.0f;
             y += 40.0f) {
            sf::Vector2f candidate(x, y);
            if (tbl.canPlaceCueBall(candidate)) {
                return candidate;
            }
        }
    }

    return headSpot;
}

void BotController::update(float deltaTime) {
    if (shotCommandReady || !table || !botPlayer) {
        return;
    }

    if (!isThinking) {
        isThinking = true;
        thinkTimer = 0.0f;
    }

    thinkTimer += deltaTime;
    if (thinkTimer >= thinkDuration) {
        pendingShot = chooseShot(*table, *botPlayer, gameType);
        candidateDirection = pendingShot.direction;
        candidatePower = pendingShot.power;
        shotCommandReady = pendingShot.isValid;
        isThinking = false;
    }
}

bool BotController::hasShotCommand() const {
    return shotCommandReady;
}

ShotCommand BotController::consumeShotCommand() {
    if (!shotCommandReady) {
        return ShotCommand();
    }
    ShotCommand cmd = pendingShot;
    shotCommandReady = false;
    pendingShot = ShotCommand();
    isThinking = false;
    thinkTimer = 0.0f;
    return cmd;
}

void BotController::cancelPendingInput() {
    isThinking = false;
    thinkTimer = 0.0f;
    shotCommandReady = false;
    pendingShot = ShotCommand();
}
