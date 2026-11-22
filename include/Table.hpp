#ifndef TABLE_HPP
#define TABLE_HPP

/*
Program: YouKnowBall
Deskripsi: Definisi kelas Table untuk mengelola geometri meja, bola, dan pocket
Penulis: Kelompok 9 - DPBO
*/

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
    void respotBall(int ballNumber);
    bool areAllBallsStopped() const;
};

#endif // TABLE_HPP
