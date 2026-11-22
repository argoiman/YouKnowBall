#ifndef BOT_CONTROLLER_HPP
#define BOT_CONTROLLER_HPP

/*
Program: YouKnowBall
Deskripsi: Implementasi pengendali Bot Easy berbasis heuristik sederhana sesuai kontrak baseline
Penulis: Kelompok 9 - DPBO
*/

#include <SFML/System/Vector2.hpp>
#include "PlayerController.hpp"
#include "Table.hpp"
#include "Player.hpp"
#include "GameRules.hpp"
#include "GameTypes.hpp"

class BotController : public PlayerController {
private:
    int targetBallNumber;
    int targetPocketId;
    sf::Vector2f candidateDirection;
    float candidatePower;
    bool isThinking;

    const Table* table;
    const Player* botPlayer;
    const GameRules* rules;
    GameType gameType;

    float thinkTimer;
    float thinkDuration;
    bool shotCommandReady;
    ShotCommand pendingShot;

    bool isPathClear(const Table& tbl,
                     const sf::Vector2f& from,
                     const sf::Vector2f& to,
                     int ignoreBallA,
                     int ignoreBallB,
                     float clearanceRadius) const;

public:
    BotController(const Table* table = nullptr,
                  const Player* bot = nullptr,
                  GameType gameType = GameType::EIGHT_BALL);

    void update(float deltaTime) override;
    ShotCommand chooseShot(const Table& table, const Player& bot, GameType gameType) const;
    bool hasShotCommand() const override;
    ShotCommand consumeShotCommand() override;
    void cancelPendingInput() override;
    void setContext(const Table* table, const Player* bot, GameType gameType);

    void setRules(const GameRules* gameRules);
    sf::Vector2f chooseBallInHandPosition(const Table& table, const Player& bot, GameType gameType) const;
    bool isBotThinking() const;
};

#endif // BOT_CONTROLLER_HPP
