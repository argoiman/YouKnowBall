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

    PocketData() = default;
    PocketData(int id, const sf::Vector2f& center, float radius)
        : pocketID(id), centerPosition(center), captureRadius(radius) {}
};

#endif // POCKET_DATA_HPP
