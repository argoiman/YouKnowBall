/*
Program: YouKnowBall
Deskripsi: Implementasi data dasar dan status fisik satu bola
Penulis: Kelompok 9 - DPBO
*/

#include "Ball.hpp"

Ball::Ball(int number, const sf::Vector2f& position, float radius)
    : number(number),
      position(position),
      velocity(0.0f, 0.0f),
      radius(radius),
      pocketed(false) {
}

void Ball::setPosition(const sf::Vector2f& pos) {
    position = pos;
}

const sf::Vector2f& Ball::getPosition() const {
    return position;
}

void Ball::setVelocity(const sf::Vector2f& vel) {
    velocity = vel;
}

const sf::Vector2f& Ball::getVelocity() const {
    return velocity;
}

void Ball::stop() {
    velocity = sf::Vector2f(0.0f, 0.0f);
}

bool Ball::isMoving() const {
    return (velocity.x * velocity.x + velocity.y * velocity.y) > 0.0001f;
}

void Ball::setPocketed(bool p) {
    pocketed = p;
}

bool Ball::isPocketed() const {
    return pocketed;
}

int Ball::getNumber() const {
    return number;
}

float Ball::getRadius() const {
    return radius;
}

void Ball::applyImpulse(const sf::Vector2f& impulse) {
    velocity += impulse;
}

void Ball::updatePosition(float deltaTime) {
    position += velocity * deltaTime;
}
