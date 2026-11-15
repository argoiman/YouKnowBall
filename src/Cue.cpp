/*
Program: YouKnowBall
Deskripsi: Implementasi pengelolaan arah, kekuatan cue, impuls terkalibrasi, dan prediksi lintasan
Penulis: Kelompok 9 - DPBO
*/

#include "Cue.hpp"
#include "Table.hpp"
#include "Ball.hpp"
#include "TableGeometry.hpp"
#include <cmath>
#include <limits>

Cue::Cue()
    : angleRadians(0.0f),
      pullDistance(0.0f),
      maxPullDistance(100.0f),
      power(0.0f),
      aimDirection(1.0f, 0.0f),
      aimLineLength(100.0f) {
}

void Cue::setAimDirection(const sf::Vector2f& direction) {
    float lengthSq = direction.x * direction.x + direction.y * direction.y;
    if (lengthSq > 0.000001f) {
        float length = std::sqrt(lengthSq);
        aimDirection = direction / length;
        angleRadians = std::atan2(aimDirection.y, aimDirection.x);
    }
}

const sf::Vector2f& Cue::getAimDirection() const {
    return aimDirection;
}

void Cue::setPower(float p) {
    if (p < 0.0f) {
        power = 0.0f;
    } else if (p > 100.0f) {
        power = 100.0f;
    } else {
        power = p;
    }
    pullDistance = (power / 100.0f) * maxPullDistance;
}

float Cue::getPower() const {
    return power;
}

sf::Vector2f Cue::calculateImpulse() const {
    if (power <= 0.0f) {
        return sf::Vector2f(0.0f, 0.0f);
    }
    // Skala meja 9-foot (960x480 px = 2.54x1.27 m -> ~378 px/m)
    // 100% power = 1550 px/s (~4.1 m/s break shot realistis)
    const float maxLaunchSpeed = 1550.0f;
    const float speed = (power / 100.0f) * maxLaunchSpeed;
    return aimDirection * speed;
}

std::vector<sf::Vector2f> Cue::predictTrajectory(const Table& table) const {
    std::vector<sf::Vector2f> points;

    const Ball* cueBall = table.getBall(0);
    if (!cueBall || cueBall->isPocketed()) {
        return points;
    }

    sf::Vector2f dir = aimDirection;
    float lenSq = dir.x * dir.x + dir.y * dir.y;
    if (lenSq < 0.000001f) {
        dir = sf::Vector2f(1.0f, 0.0f);
    } else {
        dir /= std::sqrt(lenSq);
    }

    const sf::Vector2f startPos = cueBall->getPosition();
    const float cueRadius = cueBall->getRadius();

    // 1. Cari jarak terdekat ke cushion
    const float minX = TableGeometry::PLAYING_AREA_X + cueRadius;
    const float maxX = TableGeometry::PLAYING_AREA_X + TableGeometry::PLAYING_AREA_WIDTH - cueRadius;
    const float minY = TableGeometry::PLAYING_AREA_Y + cueRadius;
    const float maxY = TableGeometry::PLAYING_AREA_Y + TableGeometry::PLAYING_AREA_HEIGHT - cueRadius;

    float bestDist = std::numeric_limits<float>::max();

    if (dir.x > 0.0001f) {
        float tx = (maxX - startPos.x) / dir.x;
        if (tx >= 0.0f && tx < bestDist) bestDist = tx;
    } else if (dir.x < -0.0001f) {
        float tx = (minX - startPos.x) / dir.x;
        if (tx >= 0.0f && tx < bestDist) bestDist = tx;
    }

    if (dir.y > 0.0001f) {
        float ty = (maxY - startPos.y) / dir.y;
        if (ty >= 0.0f && ty < bestDist) bestDist = ty;
    } else if (dir.y < -0.0001f) {
        float ty = (minY - startPos.y) / dir.y;
        if (ty >= 0.0f && ty < bestDist) bestDist = ty;
    }

    // 2. Cari tumbukan pertama dengan object ball aktif
    const Ball* hitBall = nullptr;
    for (const auto& ball : table.getBalls()) {
        if (ball.getNumber() == 0 || ball.isPocketed()) {
            continue;
        }

        sf::Vector2f toBall = ball.getPosition() - startPos;
        float proj = toBall.x * dir.x + toBall.y * dir.y;
        if (proj <= 0.0f) {
            continue;
        }

        float distSq = toBall.x * toBall.x + toBall.y * toBall.y;
        float perpSq = distSq - proj * proj;
        float combinedRadius = cueRadius + ball.getRadius();
        float combinedRadiusSq = combinedRadius * combinedRadius;

        if (perpSq >= combinedRadiusSq) {
            continue;
        }

        float thc = std::sqrt(combinedRadiusSq - perpSq);
        float tHit = proj - thc;
        if (tHit >= 0.0f && tHit < bestDist) {
            bestDist = tHit;
            hitBall = &ball;
        }
    }

    if (bestDist == std::numeric_limits<float>::max()) {
        bestDist = aimLineLength;
    }

    sf::Vector2f ghostPos = startPos + dir * bestDist;
    points.push_back(startPos);
    points.push_back(ghostPos);

    // 3. Prediksi pendek arah gerak bola sasaran (46 px dari pusat bola sasaran)
    if (hitBall != nullptr) {
        sf::Vector2f targetPos = hitBall->getPosition();
        sf::Vector2f normal = targetPos - ghostPos;
        float nLenSq = normal.x * normal.x + normal.y * normal.y;
        if (nLenSq > 0.000001f) {
            normal /= std::sqrt(nLenSq);
            points.push_back(targetPos);
            points.push_back(targetPos + normal * 46.0f);
        }
    }

    return points;
}

void Cue::reset() {
    angleRadians = 0.0f;
    pullDistance = 0.0f;
    power = 0.0f;
    aimDirection = sf::Vector2f(1.0f, 0.0f);
}
