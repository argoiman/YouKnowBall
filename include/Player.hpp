#ifndef PLAYER_HPP
#define PLAYER_HPP

/*
Program: YouKnowBall
Deskripsi: Definisi kelas Player untuk menyimpan identitas, kelompok bola, dan statistik pemain
Penulis: Kelompok 9 - DPBO
*/

#include <string>
#include "GameTypes.hpp"

class Player {
private:
    std::string name;
    BallGroup ballGroup;
    int shotCount;
    int foulCount;
    int pocketedBallCount;

public:
    explicit Player(const std::string& name = "Player");

    void setName(const std::string& name);
    const std::string& getName() const;

    void setBallGroup(BallGroup group);
    BallGroup getBallGroup() const;

    void addPocketedBall(int ballNumber);
    void addFoul();
    void addShot();

    int getPocketedCount() const;
    int getFoulCount() const;
    int getShotCount() const;

    void resetStats();
};

#endif // PLAYER_HPP
