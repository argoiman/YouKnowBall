#ifndef PLAYER_CONTROLLER_HPP
#define PLAYER_CONTROLLER_HPP

/*
Program: YouKnowBall
Deskripsi: Abstract class sebagai dasar pengendali pemain
Penulis: Kelompok 9 - DPBO
*/

#include "ShotCommand.hpp"

class PlayerController {
public:
    virtual void update(float deltaTime) = 0;
    virtual bool hasShotCommand() const = 0;
    virtual ShotCommand consumeShotCommand() = 0;
    virtual void cancelPendingInput() = 0;
    virtual ~PlayerController() = default;
};

#endif // PLAYER_CONTROLLER_HPP

