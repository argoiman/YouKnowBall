#ifndef MATCH_SESSION_HPP
#define MATCH_SESSION_HPP

/*
Program: YouKnowBall
Deskripsi: Definisi kelas MatchSession sebagai koordinator satu sesi pertandingan
Penulis: Kelompok 9 - DPBO
*/

#include <array>
#include <cstdint>
#include <memory>
#include <string>
#include <vector>
#include <SFML/Window/Event.hpp>
#include <SFML/System/Vector2.hpp>
#include "GameTypes.hpp"
#include "GameStructs.hpp"
#include "Table.hpp"
#include "Cue.hpp"
#include "PhysicsEngine.hpp"
#include "GameRules.hpp"
#include "Player.hpp"
#include "PlayerController.hpp"

class StorageManager;
class AudioManager;

class MatchSession {
private:
    enum class BotPreparationStage {
    	NONE,
    	AIMING,
    	POWERING,
        STRIKING
    };
    
	MatchConfig config;
    MatchState state;
    MatchState previousStateBeforePause;
    std::array<Player, 2> players;
    std::array<std::unique_ptr<PlayerController>, 2> controllers;
    int currentPlayerIndex;
    int winnerPlayerIndex;
    float remainingShotTime;
    float activeDuration;
    bool isResultSaved;
    bool isBreakShot;
    float mouseSensitivity;
    
	// Pengaturan animasi persiapan tembakan Bot Easy
    ShotCommand pendingBotShot;
    BotPreparationStage botPreparationStage;
    float botPreparationTimer;
    float botAimDuration;
    float botPowerDuration;
    float botStrikeDuration;
    sf::Vector2f botStartDirection;
    float botStartPower;

    StorageManager* storageManager;
    AudioManager* audioManager;
    std::vector<PocketEntry> pendingPocketEntries;
    MatchRecord lastMatchRecord;
    bool lastRecordSaveAttempted;
    bool lastRecordSaveSucceeded;
    std::string lastRecordSaveError;

    Table table;
    Cue cue;
    PhysicsEngine physics;
    GameRules rules;
    ShotStartState shotStartState;
    ShotResult lastShotResult;
    RuleOutcome lastRuleOutcome;
    std::string statusBannerText;
#ifdef YKB_DEBUG
    int activeDebugScenarioIndex;
    std::string debugDiagLogPath;
    float debugShotDtMin;
    float debugShotDtMax;
    int debugShotFrames;
    ShotCommand debugLastSubmittedShot;
    sf::Vector2f debugLastImpulse;
    std::string debugStartBallSnapshot;
    void appendDebugShotLog() const;
#endif

    void restoreCueBallAfterScratch();
    void updateStatusBannerAfterShot();
    std::string buildWinReasonText() const;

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

    // Accessor & technical wiring untuk UI, aturan, penyimpanan, audio, dan integrasi
    void setStorageManager(StorageManager* storage);
    void setAudioManager(AudioManager* audio);
    void setMouseSensitivity(float sensitivity);
    void abortMatch();
    bool rematch();
    void handleInputEvent(const sf::Event& event, const sf::Vector2f& logicalMousePosition);
    void setGameMode(GameType mode);
    const Table& getTable() const;
    const Cue& getCue() const;
    const Player& getPlayer(int index) const;
    const GameRules& getRules() const;
    const ShotResult& getLastShotResult() const;
    const RuleOutcome& getLastRuleOutcome() const;
    float getRemainingShotTime() const;
    float getActiveDuration() const;
    int getWinnerIndex() const;
    const std::string& getStatusBannerText() const;
    const MatchRecord& getLastMatchRecord() const;
    bool isResultSavedToStorage() const;
    bool didLastRecordSaveFail() const;
    const std::string& getLastRecordSaveError() const;
    std::vector<PocketEntry> takePocketEntries();
    bool isSettingPower() const;
    bool isBotTurn() const;
    bool isBotPreparingShot() const;
    bool isBreakShotActive() const;

    // Kontrol seed rack untuk reproduksibilitas pengujian simulasi
    void setFixedRackSeed(std::uint32_t seed);
    void clearFixedRackSeed();
    bool hasFixedRackSeed() const;
    std::uint32_t getFixedRackSeed() const;
    std::uint32_t getLastRackSeed() const;

#ifdef YKB_DEBUG
    struct DebugScenarioInfo {
        const char* id;
        const char* title;
        const char* summary;
        const char* aimHint;
        const char* powerHint;
        GameType mode;
        bool syntheticBreak;
    };

    void applyDebugGroups();
    void cancelActiveInput();
    static int getDebugScenarioCount();
    static DebugScenarioInfo getDebugScenarioInfo(int index);
    bool loadDebugScenario(int index);
    bool reloadDebugScenario();
    int getActiveDebugScenarioIndex() const;
    std::string getActiveDebugScenarioId() const;
    void setDebugDiagLogPath(const std::string& path);
#endif
};

#endif // MATCH_SESSION_HPP
