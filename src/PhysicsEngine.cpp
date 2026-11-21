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
    pocketEntries.clear();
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

        // Koreksi tumbukan antarbola juga dapat mendorong bola ke cushion.
        resolveCushionCollisions(table);
        detectPocketedBalls(table);
    }
}

void PhysicsEngine::resolveCushionCollisions(Table& table) {
    using TableGeometry::dot;
    const float cushionRestitution = 0.84f;

    for (auto& ball : table.getBalls()) {
        if (ball.isPocketed()) {
            continue;
        }

        sf::Vector2f pos = ball.getPosition();
        sf::Vector2f vel = ball.getVelocity();
        const float r = ball.getRadius();
        bool hitCushion = false;

        for (const auto& segment : table.getCushions()) {
            const auto edge = segment.end - segment.start;
            const float u = dot(pos - segment.start, edge) / dot(edge, edge);
            sf::Vector2f normal = segment.inward;
            float distance;
            if (u >= 0.0f && u <= 1.0f) {
                distance = dot(pos - segment.start, normal);
                if (distance <= -r || distance >= r) continue;
            } else {
                const auto offset = pos - (u < 0.0f ? segment.start : segment.end);
                const float squared = dot(offset, offset);
                if (squared >= r * r) continue;
                distance = std::sqrt(squared);
                if (distance > 0.0001f) normal = offset / distance;
            }
            pos += normal * (r - distance);
            const float approaching = dot(vel, normal);
            if (approaching < 0.0f) {
                vel -= normal * ((1.0f + cushionRestitution) * approaching);
                hitCushion = true;
            }
        }

        ball.setPosition(pos);
        ball.setVelocity(vel);
        if (hitCushion) {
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
    using namespace TableGeometry;
    const std::vector<PocketData>& pockets = table.getPockets();

    for (auto& ball : table.getBalls()) {
        if (ball.isPocketed()) {
            continue;
        }

        const sf::Vector2f pos = ball.getPosition();
        for (const auto& pocket : pockets) {
            const auto span = pocket.mouthB - pocket.mouthA;
            const float width = std::sqrt(dot(span, span));
            const float across = dot(pos - pocket.mouthA, span) / width;
            const float depth = dot(pos - pocket.mouthA, pocket.outward);
            const float radius = ball.getRadius();
            const float outwardSpeed = dot(ball.getVelocity(), pocket.outward);
            // Gesekan dapat menghentikan bola tepat setelah pusatnya melewati bibir.
            const float dropDepth = ball.isMoving() ? DROP_DEPTH : 0.01f;
            if (depth >= dropDepth && depth <= JAW_DEPTH && outwardSpeed >= 0.0f &&
                across >= radius - 0.01f && across <= width - radius + 0.01f) {
                auto direction = ball.getVelocity();
                const float speed = std::sqrt(dot(direction, direction));
                direction = speed > 0.01f ? direction / speed : pocket.outward;
                pocketEntries.push_back({ball.getNumber(), pocket.pocketID, pos, direction});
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

std::vector<PocketEntry> PhysicsEngine::takePocketEntries() {
    std::vector<PocketEntry> entries;
    entries.swap(pocketEntries);
    return entries;
}
