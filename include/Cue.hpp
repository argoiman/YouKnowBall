#ifndef CUE_HPP
#define CUE_HPP

/*
Program: YouKnowBall
Deskripsi: Definisi kelas Cue untuk mengelola arah bidikan dan kekuatan pukulan
Penulis: Kelompok 9 - DPBO
*/

#include <vector>
#include <SFML/System/Vector2.hpp>

class Table;

class Cue {
private:
    float angleRadians;
    float pullDistance;
    float maxPullDistance;
    float power;
    sf::Vector2f aimDirection;
    float aimLineLength;

public:
    Cue();

    void setAimDirection(const sf::Vector2f& direction);
    const sf::Vector2f& getAimDirection() const;

    void setPower(float power);
    float getPower() const;

    // Baseline methods untuk gameplay & fisika impuls/prediksi (dideklarasikan sesuai baseline)
    sf::Vector2f calculateImpulse() const;
    std::vector<sf::Vector2f> predictTrajectory(const Table& table) const;

    void reset();
};

#endif // CUE_HPP
