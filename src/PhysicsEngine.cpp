/*
Program: YouKnowBall
Deskripsi: Implementasi simulasi fisika bola biliar terkalibrasi (rolling resistance, tumbukan elastis, cushion, pocket)
Penulis: Kelompok 9 - DPBO
*/

#include "PhysicsEngine.hpp"
#include "TableGeometry.hpp"
#include <algorithm>
#include <cmath>

PhysicsEngine::PhysicsEngine()
    : frictionCoefficient(0.55f),
      restitution(0.95f),
      stopThreshold(5.0f),
      substepDuration(1.0f / 960.0f),
      firstContactRecorded(false) {
    breakCushionTouched.fill(false);
}

void PhysicsEngine::beginShot() {
    currentResult = ShotResult();
    firstContactRecorded = false;
    breakCushionTouched.fill(false);
}

void PhysicsEngine::applyCueImpulse(Ball& cueBall, const sf::Vector2f& impulse) {
    cueBall.setPocketed(false);
    cueBall.stop();
    cueBall.applyImpulse(impulse);
}

void PhysicsEngine::update(Table& table, float deltaTime) {
    if (deltaTime <= 0.0f) {
        return;
    }
    if (deltaTime > 0.05f) {
        deltaTime = 0.05f;
    }

    const int substeps = 16;
    const float subDt = deltaTime / static_cast<float>(substeps);
    substepDuration = subDt;

    // Rolling resistance meja biliar standar (~0.30 m/s^2 pada skala 378 px/m)
    const float rollingDecel = 115.0f;
    const float dragFactor = std::exp(-frictionCoefficient * subDt);

    for (int step = 0; step < substeps; ++step) {
        std::vector<Ball>& balls = table.getBalls();

        // 1. Integrasi posisi dan perlambatan gesekan kain meja
        for (auto& ball : balls) {
            if (ball.isPocketed() || !ball.isMoving()) {
                continue;
            }

            ball.updatePosition(subDt);

            sf::Vector2f vel = ball.getVelocity() * dragFactor;
            float speedSq = vel.x * vel.x + vel.y * vel.y;

            if (speedSq > 0.0001f) {
                float speed = std::sqrt(speedSq);
                float newSpeed = speed - rollingDecel * subDt;
                if (newSpeed <= stopThreshold) {
                    ball.stop();
                } else {
                    vel *= (newSpeed / speed);
                    ball.setVelocity(vel);
                }
            } else {
                ball.stop();
            }
        }

        // 2. Pantulan terhadap cushion meja
        resolveCushionCollisions(table);

        // 3. Resolusi tumbukan antarbola (6 iterasi agar transfer momentum rack presisi)
        for (int iter = 0; iter < 6; ++iter) {
            resolveBallCollisions(table);
        }

        // 4. Deteksi bola masuk pocket
        detectPocketedBalls(table);
    }
}

void PhysicsEngine::resolveCushionCollisions(Table& table) {
    const float left = TableGeometry::PLAYING_AREA_X;
    const float right = left + TableGeometry::PLAYING_AREA_WIDTH;
    const float top = TableGeometry::PLAYING_AREA_Y;
    const float bottom = top + TableGeometry::PLAYING_AREA_HEIGHT;
    const float cushionRestitution = 0.84f;

    for (auto& ball : table.getBalls()) {
        if (ball.isPocketed()) {
            continue;
        }

        sf::Vector2f pos = ball.getPosition();
        sf::Vector2f vel = ball.getVelocity();
        const float r = ball.getRadius();
        bool hitCushion = false;

        if (pos.x - r < left) {
            pos.x = left + r;
            if (vel.x < 0.0f) {
                vel.x = -vel.x * cushionRestitution;
                hitCushion = true;
            }
        } else if (pos.x + r > right) {
            pos.x = right - r;
            if (vel.x > 0.0f) {
                vel.x = -vel.x * cushionRestitution;
                hitCushion = true;
            }
        }

        if (pos.y - r < top) {
            pos.y = top + r;
            if (vel.y < 0.0f) {
                vel.y = -vel.y * cushionRestitution;
                hitCushion = true;
            }
        } else if (pos.y + r > bottom) {
            pos.y = bottom - r;
            if (vel.y > 0.0f) {
                vel.y = -vel.y * cushionRestitution;
                hitCushion = true;
            }
        }

        if (hitCushion) {
            ball.setPosition(pos);
            ball.setVelocity(vel);

            if (firstContactRecorded) {
                currentResult.cushionAfterFirstContact = true;
            }

            int num = ball.getNumber();
            if (num >= 1 && num <= 15 && !breakCushionTouched[num]) {
                breakCushionTouched[num] = true;
                ++currentResult.numberedBallsHitCushionOnBreak;
            }
        }
    }
}

void PhysicsEngine::resolveBallCollisions(Table& table) {
    std::vector<Ball>& balls = table.getBalls();
    const std::size_t count = balls.size();

    for (std::size_t i = 0; i < count; ++i) {
        Ball& ballA = balls[i];
        if (ballA.isPocketed()) {
            continue;
        }

        for (std::size_t j = i + 1; j < count; ++j) {
            Ball& ballB = balls[j];
            if (ballB.isPocketed()) {
                continue;
            }

            sf::Vector2f posA = ballA.getPosition();
            sf::Vector2f posB = ballB.getPosition();
            sf::Vector2f diff = posB - posA;

            float distSq = diff.x * diff.x + diff.y * diff.y;
            float minDist = ballA.getRadius() + ballB.getRadius();

            if (distSq >= minDist * minDist) {
                continue;
            }

            // Catat bola pertama yang terkena cue ball (nomor 0)
            if (!firstContactRecorded) {
                if (ballA.getNumber() == 0 && ballB.getNumber() > 0) {
                    currentResult.firstHitBallNumber = ballB.getNumber();
                    firstContactRecorded = true;
                } else if (ballB.getNumber() == 0 && ballA.getNumber() > 0) {
                    currentResult.firstHitBallNumber = ballA.getNumber();
                    firstContactRecorded = true;
                }
            }

            float dist = std::sqrt(distSq);
            sf::Vector2f normal(1.0f, 0.0f);
            if (dist > 0.0001f) {
                normal = diff / dist;
            }

            // Koreksi posisi agar kedua bola tidak saling menembus
            float overlap = minDist - dist;
            posA -= normal * (overlap * 0.5f);
            posB += normal * (overlap * 0.5f);
            ballA.setPosition(posA);
            ballB.setPosition(posB);

            // Hitung impuls tumbukan elastis 2D (massa bola identik)
            sf::Vector2f relVel = ballB.getVelocity() - ballA.getVelocity();
            float velAlongNormal = relVel.x * normal.x + relVel.y * normal.y;

            if (velAlongNormal > 0.0f) {
                continue;
            }

            float impulseMag = -(1.0f + restitution) * velAlongNormal * 0.5f;
            sf::Vector2f impulse = normal * impulseMag;

            ballA.setVelocity(ballA.getVelocity() - impulse);
            ballB.setVelocity(ballB.getVelocity() + impulse);
        }
    }
}

void PhysicsEngine::detectPocketedBalls(Table& table) {
    const std::vector<PocketData>& pockets = table.getPockets();

    for (auto& ball : table.getBalls()) {
        if (ball.isPocketed()) {
            continue;
        }

        const sf::Vector2f pos = ball.getPosition();
        for (const auto& pocket : pockets) {
            float dx = pos.x - pocket.centerPosition.x;
            float dy = pos.y - pocket.centerPosition.y;
            float distSq = dx * dx + dy * dy;

            if (distSq <= pocket.captureRadius * pocket.captureRadius) {
                ball.setPocketed(true);
                ball.stop();

                int num = ball.getNumber();
                if (num == 0) {
                    currentResult.cueBallPocketed = true;
                } else {
                    if (std::find(currentResult.pocketedBallNumbers.begin(),
                                  currentResult.pocketedBallNumbers.end(),
                                  num) == currentResult.pocketedBallNumbers.end()) {
                        currentResult.pocketedBallNumbers.push_back(num);
                    }
                }
                break;
            }
        }
    }
}

bool PhysicsEngine::areAllBallsStopped(const Table& table) const {
    return table.areAllBallsStopped();
}

ShotResult PhysicsEngine::getShotResult() const {
    return currentResult;
}
