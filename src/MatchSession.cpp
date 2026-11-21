/*
Program: YouKnowBall
Deskripsi: Implementasi koordinator sesi pertandingan (AIMING -> POWER_SETTING -> SIMULATING) Minggu ke-11
Penulis: Kelompok 9 - DPBO
*/

#include "MatchSession.hpp"
#include "HumanController.hpp"
#include "TableGeometry.hpp"

MatchSession::MatchSession()
    : state(MatchState::SETUP),
      previousStateBeforePause(MatchState::AIMING),
      currentPlayerIndex(0),
      remainingShotTime(30.0f),
      activeDuration(0.0f),
      isResultSaved(false) {
}

bool MatchSession::startMatch(const MatchConfig& cfg) {
    // Belum ada pengendali Bot Easy; jangan menggantikannya dengan pemain manusia.
    if (cfg.opponentType != OpponentType::LOCAL_PLAYER) return false;
    config = cfg;
    players[0] = Player(cfg.playerNames[0].empty() ? "Player 1" : cfg.playerNames[0]);
    players[1] = Player(cfg.playerNames[1].empty() ? "Player 2" : cfg.playerNames[1]);

    controllers[0] = std::unique_ptr<PlayerController>(new HumanController(&cue, &table));
    controllers[1] = std::unique_ptr<PlayerController>(new HumanController(&cue, &table));

    table.initialize(config.gameType);
    cue.reset();
    physics.beginShot();

    currentPlayerIndex = 0;
    remainingShotTime = static_cast<float>(config.timeLimitSeconds);
    activeDuration = 0.0f;
    isResultSaved = false;
    previousStateBeforePause = MatchState::AIMING;
    shotStartState = ShotStartState();
    lastShotResult = ShotResult();
    state = MatchState::AIMING;
    return true;
}

void MatchSession::handleInputEvent(const sf::Event& event, const sf::Vector2f& logicalMousePosition) {
    if (state != MatchState::AIMING && state != MatchState::POWER_SETTING) {
        return;
    }

    auto* human = dynamic_cast<HumanController*>(controllers[currentPlayerIndex].get());
    if (human) {
        human->handleEvent(event, logicalMousePosition);
        state = human->isSettingPower() ? MatchState::POWER_SETTING : MatchState::AIMING;
    }
}

void MatchSession::update(float deltaTime) {
    if (state == MatchState::PAUSED || state == MatchState::FINISHED || state == MatchState::SETUP) {
        return;
    }

    activeDuration += deltaTime;

    if (state == MatchState::AIMING || state == MatchState::POWER_SETTING) {
        PlayerController* ctrl = controllers[currentPlayerIndex].get();
        if (ctrl) {
            ctrl->update(deltaTime);
            if (ctrl->hasShotCommand()) {
                ShotCommand cmd = ctrl->consumeShotCommand();
                submitShot(cmd);
            }
        }
    } else if (state == MatchState::SIMULATING) {
        physics.update(table, deltaTime);

        if (physics.areAllBallsStopped(table)) {
            lastShotResult = physics.getShotResult();

            for (int num : lastShotResult.pocketedBallNumbers) {
                if (num > 0) {
                    players[currentPlayerIndex].addPocketedBall(num);
                }
            }

            // Minggu ke-11: auto-respot cue ball ke head spot saat scratch (belum aturan 8/9-Ball)
            if (lastShotResult.cueBallPocketed) {
                players[currentPlayerIndex].addFoul();
                restoreCueBallAfterScratch();
            }

            if (controllers[currentPlayerIndex]) {
                controllers[currentPlayerIndex]->cancelPendingInput();
            }
            state = MatchState::AIMING;
        }
    }
}

void MatchSession::submitShot(const ShotCommand& command) {
    if (!command.isValid || command.power <= 0.0f) {
        return;
    }
    if (state != MatchState::AIMING && state != MatchState::POWER_SETTING) {
        return;
    }

    Ball* cueBall = table.getBall(0);
    if (!cueBall || cueBall->isPocketed()) {
        return;
    }

    // 1. Ambil snapshot ShotStartState tepat satu kali sebelum impuls
    shotStartState = ShotStartState();
    shotStartState.activePlayerIndex = currentPlayerIndex;
    shotStartState.tableOpen = true;
    shotStartState.isBreakShot = (activeDuration < 1.0f);

    // 2. Cue menghitung impuls dari arah dan power
    cue.setAimDirection(command.direction);
    cue.setPower(command.power);
    sf::Vector2f impulse = cue.calculateImpulse();

    // 3. PhysicsEngine memulai pencatatan kejadian dan memberi impuls
    physics.beginShot();
    physics.applyCueImpulse(*cueBall, impulse);

    cue.setPower(0.0f);
    state = MatchState::SIMULATING;
}

void MatchSession::restoreCueBallAfterScratch() {
    Ball* cueBall = table.getBall(0);
    if (!cueBall) {
        return;
    }

    sf::Vector2f spotPos(TableGeometry::HEAD_SPOT_X, TableGeometry::HEAD_SPOT_Y);
    const float r = cueBall->getRadius();

    // Geser sedikit ke kiri di dalam kitchen jika head spot terhalang bola lain
    bool blocked = true;
    while (blocked) {
        blocked = false;
        for (const auto& other : table.getBalls()) {
            if (other.getNumber() == 0 || other.isPocketed()) {
                continue;
            }
            float dx = spotPos.x - other.getPosition().x;
            float dy = spotPos.y - other.getPosition().y;
            float minDist = r + other.getRadius() + 1.0f;
            if (dx * dx + dy * dy < minDist * minDist) {
                blocked = true;
                spotPos.x -= (r + other.getRadius() + 2.0f);
                break;
            }
        }
        if (spotPos.x - r < TableGeometry::PLAYING_AREA_X) {
            spotPos = sf::Vector2f(TableGeometry::HEAD_SPOT_X, TableGeometry::HEAD_SPOT_Y);
            break;
        }
    }

    cueBall->setPocketed(false);
    cueBall->stop();
    cueBall->setPosition(spotPos);
}

void MatchSession::beginBallInHand() {
    state = MatchState::BALL_IN_HAND;
}

bool MatchSession::placeCueBall(const sf::Vector2f& position) {
    if (!table.canPlaceCueBall(position)) {
        return false;
    }
    table.setCueBallPosition(position);
    state = MatchState::AIMING;
    return true;
}

void MatchSession::pauseMatch() {
    if (state != MatchState::PAUSED && state != MatchState::FINISHED) {
        previousStateBeforePause = state;
        if (controllers[currentPlayerIndex]) {
            controllers[currentPlayerIndex]->cancelPendingInput();
        }
        state = MatchState::PAUSED;
    }
}

void MatchSession::resumeMatch() {
    if (state == MatchState::PAUSED) {
        state = previousStateBeforePause;
    }
}

void MatchSession::restartMatch() {
    startMatch(config);
}

void MatchSession::switchTurn() {
    if (controllers[currentPlayerIndex]) {
        controllers[currentPlayerIndex]->cancelPendingInput();
    }
    currentPlayerIndex = 1 - currentPlayerIndex;
    remainingShotTime = static_cast<float>(config.timeLimitSeconds);
    state = MatchState::AIMING;
}

void MatchSession::handleTimeout() {
    auto* human = dynamic_cast<HumanController*>(controllers[currentPlayerIndex].get());
    if (human && human->isSettingPower() && human->getCurrentPower() >= 2.0f) {
        ShotCommand cmd(cue.getAimDirection(), human->getCurrentPower());
        human->cancelPendingInput();
        submitShot(cmd);
    } else {
        switchTurn();
    }
}

void MatchSession::finishMatch(int /*winnerIndex*/) {
    state = MatchState::FINISHED;
}

int MatchSession::getActivePlayerIndex() const {
    return currentPlayerIndex;
}

MatchState MatchSession::getState() const {
    return state;
}

const Player& MatchSession::getActivePlayer() const {
    return players[currentPlayerIndex];
}

const MatchConfig& MatchSession::getConfig() const {
    return config;
}

void MatchSession::setGameMode(GameType mode) {
    config.gameType = mode;
    startMatch(config);
}

const Table& MatchSession::getTable() const {
    return table;
}

const Cue& MatchSession::getCue() const {
    return cue;
}

const Player& MatchSession::getPlayer(int index) const {
    return players[(index == 1) ? 1 : 0];
}

const ShotResult& MatchSession::getLastShotResult() const {
    return lastShotResult;
}

std::vector<PocketEntry> MatchSession::takePocketEntries() {
    return physics.takePocketEntries();
}

bool MatchSession::isSettingPower() const {
    return state == MatchState::POWER_SETTING;
}

#ifdef YKB_DEBUG
void MatchSession::applyDebugGroups() {
    // Fixture tampilan; penetapan kelompok pertandingan tetap milik GameRules.
    if (config.gameType != GameType::EIGHT_BALL || state != MatchState::AIMING ||
        players[0].getBallGroup() != BallGroup::NONE || players[1].getBallGroup() != BallGroup::NONE) return;
    players[0].setBallGroup(BallGroup::SOLID);
    players[1].setBallGroup(BallGroup::STRIPE);
}
#endif
