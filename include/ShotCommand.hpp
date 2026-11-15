#ifndef SHOT_COMMAND_HPP
#define SHOT_COMMAND_HPP

/*
Program: YouKnowBall
Deskripsi: Struct untuk menyimpan perintah pukulan pemain atau Bot
Penulis: Kelompok 9 - DPBO
*/

#include <SFML/System/Vector2.hpp>

struct ShotCommand {
    sf::Vector2f direction;
    float power;
    bool isValid;

    ShotCommand()
        : direction(1.0f, 0.0f),
          power(0.0f),
          isValid(false) {
    }

    ShotCommand(const sf::Vector2f& dir, float p)
        : direction(dir),
          power(p),
          isValid(true) {
    }
};

#endif // SHOT_COMMAND_HPP

