#ifndef PHYSICS_ENGINE_HPP
#define PHYSICS_ENGINE_HPP

/*
Program: YouKnowBall
Deskripsi: Definisi kelas PhysicsEngine untuk simulasi fisika 2D biliar dan pencatatan ShotResult
Penulis: Kelompok 9 - DPBO
*/

#include <array>
#include <SFML/System/Vector2.hpp>
#include "Table.hpp"
#include "Ball.hpp"
#include "GameStructs.hpp"

class PhysicsEngine {
public:
    struct CollisionSoundEvent {
        bool isBallCollision;
        float intensity;
        int ballA;
        int ballB;
        float impactSpeed;
        float substepOffsetSeconds;
        float posX;
        int surfaceId;
    };

    struct PocketSoundEvent {
        int pocketId;
        float entrySpeed;
        float posX;
        float substepOffsetSeconds;
    };

private:
    float frictionCoefficient;
    float restitution;
    float stopThreshold;
    float substepDuration;
    float currentSubstepOffset;

    ShotResult currentResult;
    bool firstContactRecorded;
    std::array<bool, 16> breakCushionTouched;
    std::vector<PocketEntry> pocketEntries;
    std::vector<PocketSoundEvent> pocketSoundEvents;
    std::vector<CollisionSoundEvent> collisionEvents;
    std::array<std::array<float, 16>, 16> ballPairSoundCooldown;
    std::array<float, 16> cushionSoundCooldown;
    std::array<int, 16> lastCushionSurface;
    void advanceBall(const Table& table, Ball& ball, float seconds);
    void recordCushion(int number);
    void recordBallCollisionSound(int ballA, int ballB, float normalApproachSpeed, float posX);
    void recordCushionCollisionSound(int ballNum, float normalApproachSpeed, float posX, int surfaceId);
    void captureBall(Ball& ball, const PocketData& pocket, sf::Vector2f direction);

public:
    PhysicsEngine();

    void beginShot();
    void applyCueImpulse(Ball& cueBall, const sf::Vector2f& impulse);
    void update(Table& table, float deltaTime);

    void resolveBallCollisions(Table& table);
    void resolveCushionCollisions(Table& table);
    void detectPocketedBalls(Table& table);

    bool areAllBallsStopped(const Table& table) const;
    ShotResult getShotResult() const;
    std::vector<PocketEntry> takePocketEntries();
    std::vector<PocketSoundEvent> takePocketSoundEvents();
    std::vector<CollisionSoundEvent> takeCollisionEvents();
};

#endif // PHYSICS_ENGINE_HPP
