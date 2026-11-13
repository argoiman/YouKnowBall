/*
Program: YouKnowBall
Deskripsi: Implementasi pengelolaan arah dan kekuatan cue
Penulis: Kelompok 9 - DPBO
*/

#include "Cue.hpp"
#include <cmath>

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

void Cue::reset() {
    angleRadians = 0.0f;
    pullDistance = 0.0f;
    power = 0.0f;
    aimDirection = sf::Vector2f(1.0f, 0.0f);
}
