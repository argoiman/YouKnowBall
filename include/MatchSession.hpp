#ifndef MATCH_SESSION_HPP
#define MATCH_SESSION_HPP

/*
Program: YouKnowBall
Deskripsi: Definisi kelas MatchSession sebagai koordinator satu sesi pertandingan
Penulis: Kelompok 9 - DPBO
*/

#include <array>
#include <memory>
#include <SFML/Window/Event.hpp>
#include <SFML/System/Vector2.hpp>
#include "GameTypes.hpp"
#include "GameStructs.hpp"
#include "Table.hpp"
#include "Cue.hpp"
#include "PhysicsEngine.hpp"
#include "Player.hpp"
#include "PlayerController.hpp"

class MatchSession {
private:
    MatchConfig config;
    MatchState state;
    MatchState previousStateBeforePause;
    std::array<Player, 2> players;
    std::array<std::unique_ptr<PlayerController>, 2> controllers;
    int currentPlayerIndex;
    float remainingShotTime;
    float activeDuration;
    bool isResultSaved;

    Table table;
    Cue cue;
    PhysicsEngine physics;
    ShotStartState shotStartState;
    ShotResult lastShotResult;

    void restoreCueBallAfterScratch();

public:
    MatchSession();

    // Baseline methods sesuai spesifikasi v04 accPanduanReadme.md
    bool startMatch(const MatchConfig& config);
    void update(float deltaTime);
    void submitShot(const ShotCommand& command);
    void beginBallInHand();
    bool placeCueBall(const sf::Vector2f& position);
    void pauseMatch();
    void resumeMatch();
    void restartMatch();
    void switchTurn();
    void handleTimeout();
    void finishMatch(int winnerIndex);

    int getActivePlayerIndex() const;
    MatchState getState() const;
    const Player& getActivePlayer() const;
    const MatchConfig& getConfig() const;

    // Technical wiring untuk meneruskan input UI & merender arena Minggu ke-11
    void handleInputEvent(const sf::Event& event, const sf::Vector2f& logicalMousePosition);
    void setGameMode(GameType mode);
    const Table& getTable() const;
    const Cue& getCue() const;
    const Player& getPlayer(int index) const;
    const ShotResult& getLastShotResult() const;
    std::vector<PocketEntry> takePocketEntries();
    bool isSettingPower() const;
#ifdef YKB_DEBUG
    void applyDebugGroups();
#endif
};

#endif // MATCH_SESSION_HPP
