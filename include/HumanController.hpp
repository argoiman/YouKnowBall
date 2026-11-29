#ifndef HUMAN_CONTROLLER_HPP
#define HUMAN_CONTROLLER_HPP

/*
Program: YouKnowBall
Deskripsi: Implementasi kontrol pemain manusia berbasis mouse dan keyboard sesuai kontrak baseline
Penulis: Kelompok 9 - DPBO
*/

#include <SFML/Window/Event.hpp>
#include <SFML/System/Vector2.hpp>
#include "PlayerController.hpp"
#include "Cue.hpp"
#include "Table.hpp"

class HumanController : public PlayerController {
private:
    enum class DragMode {
        NONE,
        AIM_TABLE,
        AIM_STICK,
        POWER_BAR
    };

    Cue* cue;
    const Table* table;

    bool isDragging;
    DragMode dragMode;
    sf::Vector2f dragStartPosition;
    sf::Vector2f currentMousePosition;
    float dragSensitivity;
    float lastPointerAngle;
    sf::Vector2f currentDirection;
    float currentPower;

    bool shotCommandReady;
    ShotCommand pendingShot;

    bool isPointOnCueStick(const sf::Vector2f& pos, const sf::Vector2f& cueBallPos) const;

public:
    HumanController(Cue* cue = nullptr, const Table* table = nullptr);

    void handleEvent(const sf::Event& event, const sf::Vector2f& logicalMousePosition);
    void update(float deltaTime) override;
    bool hasShotCommand() const override;
    ShotCommand consumeShotCommand() override;
    void cancelPendingInput() override;
    void setCue(Cue* cue);

    // Technical wiring helper untuk integrasi dengan MatchSession & HUD
    void setTable(const Table* table);
    void setSensitivity(float sensitivity);
    bool isSettingPower() const;
    float getCurrentPower() const;
};

#endif // HUMAN_CONTROLLER_HPP
