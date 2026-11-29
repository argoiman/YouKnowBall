#ifndef POCKET_DATA_HPP
#define POCKET_DATA_HPP

/*
Program: YouKnowBall
Deskripsi: Struct penyimpan informasi posisi dan area tangkap satu pocket
Penulis: Kelompok 9 - DPBO
*/

#include <SFML/System/Vector2.hpp>

struct PocketData {
    int pocketID{0};
    sf::Vector2f centerPosition{0.0f, 0.0f};
    float captureRadius{0.0f};
    sf::Vector2f mouthA;
    sf::Vector2f mouthB;
    sf::Vector2f outward;
    float shelfDepth{0.0f};
    float shelfCurve{0.0f};
    sf::Vector2f jawA;
    sf::Vector2f jawB;
    sf::Vector2f jawBackA;
    sf::Vector2f jawBackB;
    float holeRadius{0.0f};
    float rimRadius{0.0f};
    float backDepth{0.0f};
    bool isSide{false};

    PocketData() = default;
    PocketData(int id, const sf::Vector2f& center, float radius)
        : pocketID(id), centerPosition(center), captureRadius(radius) {}
};

struct PocketEntry {
    int ballNumber;
    int pocketID;
    sf::Vector2f position;
    sf::Vector2f direction;
};

#endif // POCKET_DATA_HPP
