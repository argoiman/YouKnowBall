/*
Program: YouKnowBall
Deskripsi: Implementasi pengelolaan identitas, kelompok bola, dan statistik pemain
Penulis: Kelompok 9 - DPBO
*/

#include "Player.hpp"

Player::Player(const std::string& playerName)
    : name(playerName),
      ballGroup(BallGroup::NONE),
      shotCount(0),
      foulCount(0),
      pocketedBallCount(0) {
}

void Player::setName(const std::string& playerName) {
    name = playerName;
}

const std::string& Player::getName() const {
    return name;
}

void Player::setBallGroup(BallGroup group) {
    ballGroup = group;
}

BallGroup Player::getBallGroup() const {
    return ballGroup;
}

void Player::addPocketedBall(int ballNumber) {
    if (ballNumber > 0) {
        ++pocketedBallCount;
    }
}

void Player::addFoul() {
    ++foulCount;
}

void Player::addShot() {
    ++shotCount;
}

int Player::getPocketedCount() const {
    return pocketedBallCount;
}

int Player::getFoulCount() const {
    return foulCount;
}

int Player::getShotCount() const {
    return shotCount;
}

void Player::resetStats() {
    ballGroup = BallGroup::NONE;
    shotCount = 0;
    foulCount = 0;
    pocketedBallCount = 0;
}
