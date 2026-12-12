#ifndef TABLE_HPP
#define TABLE_HPP

/*
Program: YouKnowBall
Deskripsi: Definisi kelas Table untuk mengelola geometri meja, bola, dan pocket
Penulis: Kelompok 9 - DPBO
*/

#include <cstdint>
#include <vector>
#include <SFML/Graphics/Rect.hpp>
#include <SFML/System/Vector2.hpp>

#include "GameTypes.hpp"
#include "PocketData.hpp"
#include "Ball.hpp"
#include "TableGeometry.hpp"

class Table {
private:
    sf::FloatRect playingArea;
    std::vector<Ball> balls;
    std::vector<PocketData> pockets;
    std::vector<TableGeometry::CushionSegment> cushions;
    bool fixedRackSeedEnabled;
    std::uint32_t fixedRackSeed;
    std::uint32_t lastRackSeed;

    bool validateRackLayout(GameType gameType) const;
    void buildNominalRack(GameType gameType);

public:
    Table();

    void initialize(GameType gameType);

    Ball* getBall(int ballNumber);
    const Ball* getBall(int ballNumber) const;

    std::vector<Ball>& getBalls();
    const std::vector<Ball>& getBalls() const;

    const std::vector<PocketData>& getPockets() const;
    const std::vector<TableGeometry::CushionSegment>& getCushions() const;

    bool isInsidePlayableArea(const sf::Vector2f& position) const;
    bool canPlaceCueBall(const sf::Vector2f& position) const;
    void setCueBallPosition(const sf::Vector2f& position);

    void resetBalls(GameType gameType);
    void resetBalls(GameType gameType, std::uint32_t seed);
    void setFixedRackSeed(std::uint32_t seed);
    void clearFixedRackSeed();
    bool hasFixedRackSeed() const;
    std::uint32_t getFixedRackSeed() const;
    std::uint32_t getLastRackSeed() const;

    void respotBall(int ballNumber);
    bool areAllBallsStopped() const;
};

#endif // TABLE_HPP
