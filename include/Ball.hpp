#ifndef BALL_HPP
#define BALL_HPP

/*
Program: YouKnowBall
Deskripsi: Definisi kelas Ball untuk menyimpan keadaan fisik satu bola
Penulis: Kelompok 9 - DPBO
*/

#include <SFML/System/Vector2.hpp>

class Ball {
private:
    int number;
    sf::Vector2f position;
    sf::Vector2f velocity;
    float radius;
    bool pocketed;

public:
    Ball(int number, const sf::Vector2f& position, float radius);

    void setPosition(const sf::Vector2f& position);
    const sf::Vector2f& getPosition() const;

    void setVelocity(const sf::Vector2f& velocity);
    const sf::Vector2f& getVelocity() const;

    // Baseline methods untuk fisika gerak (dideklarasikan sesuai kontrak baseline)
    void applyImpulse(const sf::Vector2f& impulse);
    void updatePosition(float deltaTime);

    void stop();
    bool isMoving() const;

    void setPocketed(bool pocketed);
    bool isPocketed() const;

    int getNumber() const;
    float getRadius() const;
};

#endif // BALL_HPP
