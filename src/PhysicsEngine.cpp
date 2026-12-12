/*
Program: YouKnowBall
Deskripsi: Implementasi simulasi fisika bola biliar terkalibrasi (rolling resistance, tumbukan elastis, cushion, pocket)
Penulis: Kelompok 9 - DPBO
*/

#include "PhysicsEngine.hpp"
#include "TableGeometry.hpp"
#include <algorithm>
#include <cmath>

namespace {
constexpr float cushionRestitution = 0.88f;
constexpr float contactSlop = 0.005f;
constexpr float minBallSoundSpeed = 20.0f;
constexpr float maxBallSoundSpeed = 1450.0f;
constexpr float minCushionSoundSpeed = 22.0f;
constexpr float maxCushionSoundSpeed = 1350.0f;
constexpr float ballPairCooldownSeconds = 0.018f;
constexpr float cushionSameSurfaceCooldown = 0.022f;
constexpr float cushionOtherSurfaceMinGap = 0.008f;

float mapImpactIntensity(float speed, float minSpeed, float maxSpeed) {
    const float u = std::max(0.0f, std::min(1.0f, (speed - minSpeed) / (maxSpeed - minSpeed)));
    // Kurva respons halus penuh hingga kecepatan break (1450 px/s) tanpa jenuh dini di 800 px/s.
    const float k = 2.8f;
    return (1.0f - std::exp(-k * u)) / (1.0f - std::exp(-k));
}
}

PhysicsEngine::PhysicsEngine()
    : frictionCoefficient(0.30f),
      restitution(0.97f),
      stopThreshold(3.0f),
      substepDuration(1.0f / 960.0f),
      substepAccumulator(0.0f),
      currentSubstepOffset(0.0f),
      firstContactRecorded(false) {
    breakCushionTouched.fill(false);
    cushionSoundCooldown.fill(0.0f);
    lastCushionSurface.fill(-1);
    for (std::size_t i = 0; i < 16; ++i) {
        ballPairSoundCooldown[i].fill(0.0f);
    }
}

void PhysicsEngine::beginShot() {
    currentResult = ShotResult();
    pocketEntries.clear();
    pocketSoundEvents.clear();
    collisionEvents.clear();
    substepAccumulator = 0.0f;
    currentSubstepOffset = 0.0f;
    firstContactRecorded = false;
    breakCushionTouched.fill(false);
    cushionSoundCooldown.fill(0.0f);
    lastCushionSurface.fill(-1);
    for (std::size_t i = 0; i < 16; ++i) {
        ballPairSoundCooldown[i].fill(0.0f);
    }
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

    // Substep tetap 1/960 dtk (tepat 16 substep per frame 60 Hz) agar simulasi
    // tetap konsisten dan deterministik meski waktu frame OS bervariasi.
    constexpr float fixedSubstep = 1.0f / 960.0f;
    constexpr int maxSubstepsPerFrame = 48;
    substepDuration = fixedSubstep;
    substepAccumulator += deltaTime;

    int substeps = static_cast<int>(substepAccumulator / fixedSubstep);
    if (substeps > maxSubstepsPerFrame) {
        substeps = maxSubstepsPerFrame;
        substepAccumulator = 0.0f;
    } else {
        substepAccumulator -= static_cast<float>(substeps) * fixedSubstep;
    }

    if (substeps <= 0) {
        return;
    }

    // Rolling resistance meja biliar standar (~0.30 m/s^2 pada skala 378 px/m)
    const float rollingDecel = 85.0f;
    const float dragFactor = std::exp(-frictionCoefficient * fixedSubstep);

    for (int step = 0; step < substeps; ++step) {
        currentSubstepOffset = static_cast<float>(step) * fixedSubstep;
        for (std::size_t i = 0; i < 16; ++i) {
            if (cushionSoundCooldown[i] > 0.0f) {
                cushionSoundCooldown[i] = std::max(0.0f, cushionSoundCooldown[i] - fixedSubstep);
                if (cushionSoundCooldown[i] <= 0.0f) {
                    lastCushionSurface[i] = -1;
                }
            }
            for (std::size_t j = i + 1; j < 16; ++j) {
                if (ballPairSoundCooldown[i][j] > 0.0f) {
                    ballPairSoundCooldown[i][j] = std::max(0.0f, ballPairSoundCooldown[i][j] - fixedSubstep);
                }
            }
        }

        std::vector<Ball>& balls = table.getBalls();

        // Urutkan kontak meja dan jatuh menurut waktu di dalam substep.
        for (auto& ball : balls) {
            if (ball.isPocketed() || !ball.isMoving()) {
                continue;
            }

            advanceBall(table, ball, fixedSubstep);
            if (ball.isPocketed()) continue;

            sf::Vector2f vel = ball.getVelocity() * dragFactor;
            float speedSq = vel.x * vel.x + vel.y * vel.y;

            if (speedSq > 0.0001f) {
                float speed = std::sqrt(speedSq);
                float newSpeed = speed - rollingDecel * fixedSubstep;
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

        // Enam iterasi menyelesaikan kontak berantai di rack.
        for (int iter = 0; iter < 6; ++iter) {
            resolveBallCollisions(table);
        }

        // Koreksi tumbukan antarbola juga dapat mendorong bola ke cushion.
        resolveCushionCollisions(table);
        detectPocketedBalls(table);
    }
}

void PhysicsEngine::advanceBall(const Table& table, Ball& ball, float seconds) {
    using namespace TableGeometry;
    // Beberapa kontak dalam satu substep mungkin terjadi di antara dua jaw.
    for (int contact = 0; contact < 4 && seconds > 0.f; ++contact) {
        const auto start = ball.getPosition();
        const auto velocity = ball.getVelocity();
        const auto motion = velocity * seconds;
        float time = 1.f;
        sf::Vector2f normal;
        const CushionSegment* hit = nullptr;
        int hitSurfaceId = -1;
        const PocketData* drop = nullptr;
        const auto& cushions = table.getCushions();
        for (std::size_t ci = 0; ci < cushions.size(); ++ci) {
            if (sweepCushion(cushions[ci], start, motion, ball.getRadius(), time, normal)) {
                hit = &cushions[ci];
                hitSurfaceId = static_cast<int>(ci);
            }
        }
        for (const auto& pocket : table.getPockets()) {
            float dropTime = time;
            if (sweepDrop(pocket, start, motion, ball.getRadius(), dropTime) && (!hit || dropTime < time)) {
                time = dropTime;
                drop = &pocket;
            }
        }
        ball.setPosition(start + motion * time);
        if (drop) {
            captureBall(ball, *drop, unit(velocity));
            return;
        }
        if (!hit) return;
        const float normalSpeed = -dot(velocity, normal);
        ball.setPosition(ball.getPosition() + normal * contactSlop);
        ball.setVelocity(velocity - normal * ((1.f + cushionRestitution) * dot(velocity, normal)));
        if (hit->countsAsCushion) recordCushion(ball.getNumber());
        recordCushionCollisionSound(ball.getNumber(), normalSpeed, ball.getPosition().x, hitSurfaceId);
        seconds *= 1.f - time;
    }
}

void PhysicsEngine::recordBallCollisionSound(int ballA, int ballB, float normalApproachSpeed, float posX) {
    if (normalApproachSpeed < minBallSoundSpeed) {
        return;
    }
    const int lo = std::max(0, std::min(15, std::min(ballA, ballB)));
    const int hi = std::max(0, std::min(15, std::max(ballA, ballB)));
    if (lo < hi && ballPairSoundCooldown[lo][hi] > 0.0f) {
        return;
    }
    if (lo < hi) {
        ballPairSoundCooldown[lo][hi] = ballPairCooldownSeconds;
    }
    const float intensity = mapImpactIntensity(normalApproachSpeed, minBallSoundSpeed, maxBallSoundSpeed);
    collisionEvents.push_back({true, intensity, lo, hi, normalApproachSpeed, currentSubstepOffset, posX, -1});
}

void PhysicsEngine::recordCushionCollisionSound(int ballNum, float normalApproachSpeed, float posX, int surfaceId) {
    if (normalApproachSpeed < minCushionSoundSpeed) {
        return;
    }
    const int idx = std::max(0, std::min(15, ballNum));
    if (cushionSoundCooldown[idx] > 0.0f) {
        const bool sameSurface = (surfaceId >= 0 && lastCushionSurface[idx] == surfaceId);
        const float elapsedSinceHit = cushionSameSurfaceCooldown - cushionSoundCooldown[idx];
        // Segmen cushion/jaw berbeda langsung diterima setelah celah anti-duplikat sudut 8 ms.
        if (sameSurface || elapsedSinceHit < cushionOtherSurfaceMinGap) {
            return;
        }
    }
    cushionSoundCooldown[idx] = cushionSameSurfaceCooldown;
    lastCushionSurface[idx] = surfaceId;
    const float intensity = mapImpactIntensity(normalApproachSpeed, minCushionSoundSpeed, maxCushionSoundSpeed);
    collisionEvents.push_back({false, intensity, idx, -1, normalApproachSpeed, currentSubstepOffset, posX, surfaceId});
}

void PhysicsEngine::recordCushion(int number) {
    if (firstContactRecorded) currentResult.cushionAfterFirstContact = true;
    if (number >= 1 && number <= 15 && !breakCushionTouched[number]) {
        breakCushionTouched[number] = true;
        ++currentResult.numberedBallsHitCushionOnBreak;
    }
}

void PhysicsEngine::resolveCushionCollisions(Table& table) {
    using namespace TableGeometry;

    for (auto& ball : table.getBalls()) {
        if (ball.isPocketed()) {
            continue;
        }

        sf::Vector2f pos = ball.getPosition();
        sf::Vector2f vel = ball.getVelocity();
        const float r = ball.getRadius();
        const auto& cushions = table.getCushions();
        for (std::size_t ci = 0; ci < cushions.size(); ++ci) {
            const auto& segment = cushions[ci];
            const auto nearest = closestPoint(segment, pos);
            const auto offset = pos - nearest;
            const float squared = dot(offset, offset);
            if (squared >= r * r) continue;
            sf::Vector2f normal = segment.inward;
            float distance = dot(offset, normal);
            if (nearest == segment.start || nearest == segment.end) {
                distance = std::sqrt(squared);
                if (distance > 0.0001f) normal = offset / distance;
            }
            pos += normal * (r - distance + contactSlop);
            const float approaching = dot(vel, normal);
            if (approaching < 0.0f) {
                vel -= normal * ((1.0f + cushionRestitution) * approaching);
                if (segment.countsAsCushion) recordCushion(ball.getNumber());
                recordCushionCollisionSound(ball.getNumber(), -approaching, pos.x, static_cast<int>(ci));
            }
        }

        ball.setPosition(pos);
        ball.setVelocity(vel);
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
            recordBallCollisionSound(ballA.getNumber(), ballB.getNumber(), -velAlongNormal, (posA.x + posB.x) * 0.5f);
        }
    }
}

void PhysicsEngine::captureBall(Ball& ball, const PocketData& pocket, sf::Vector2f direction) {
    const int number = ball.getNumber();
    const sf::Vector2f vel = ball.getVelocity();
    const float entrySpeed = std::sqrt(vel.x * vel.x + vel.y * vel.y);
    pocketEntries.push_back({number, pocket.pocketID, ball.getPosition(), direction});
    pocketSoundEvents.push_back({pocket.pocketID, entrySpeed, ball.getPosition().x, currentSubstepOffset});
    ball.setPocketed(true);
    ball.stop();
    if (number == 0) {
        currentResult.cueBallPocketed = true;
    } else if (std::find(currentResult.pocketedBallNumbers.begin(), currentResult.pocketedBallNumbers.end(),
                         number) == currentResult.pocketedBallNumbers.end()) {
        currentResult.pocketedBallNumbers.push_back(number);
    }
}

void PhysicsEngine::detectPocketedBalls(Table& table) {
    for (auto& ball : table.getBalls()) {
        if (ball.isPocketed()) continue;
        const auto position = ball.getPosition();
        const auto velocity = ball.getVelocity();
        const bool moving = ball.isMoving();
        const auto direction = moving ? TableGeometry::unit(velocity) : sf::Vector2f();
        for (const auto& pocket : table.getPockets()) {
            if (!TableGeometry::inMouth(pocket, position)) continue;
            if (moving) {
                float time = 0.f;
                if (TableGeometry::sweepDrop(pocket, position, direction, ball.getRadius(), time)) {
                    captureBall(ball, pocket, direction);
                    break;
                }
            }
            if (TableGeometry::isInsideDropZone(pocket, position, ball.getRadius())) {
                const auto entryDir = (moving && TableGeometry::dot(direction, pocket.outward) > 0.f)
                                          ? direction
                                          : pocket.outward;
                captureBall(ball, pocket, entryDir);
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

std::vector<PhysicsEngine::PocketSoundEvent> PhysicsEngine::takePocketSoundEvents() {
    std::vector<PocketSoundEvent> events;
    events.swap(pocketSoundEvents);
    return events;
}

std::vector<PhysicsEngine::CollisionSoundEvent> PhysicsEngine::takeCollisionEvents() {
    std::vector<CollisionSoundEvent> events;
    events.swap(collisionEvents);
    return events;
}
