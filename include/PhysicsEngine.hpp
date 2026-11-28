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
private:
    float frictionCoefficient;
    float restitution;
    float stopThreshold;
    float substepDuration;

    ShotResult currentResult;
    bool firstContactRecorded;
    std::array<bool, 16> breakCushionTouched;
    std::vector<PocketEntry> pocketEntries;
    void advanceBall(const Table& table, Ball& ball, float seconds);
    void recordCushion(int number);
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
};

#endif // PHYSICS_ENGINE_HPP
