/*
Program: YouKnowBall
Deskripsi: Implementasi koordinator sesi pertandingan, aturan 8-Ball/9-Ball, giliran, timer, dan ball-in-hand
Penulis: Kelompok 9 - DPBO
*/

#include "MatchSession.hpp"
#include "HumanController.hpp"
#include "BotController.hpp"
#include "TableGeometry.hpp"
#include <algorithm>
#include <cmath>
#include <sstream>

MatchSession::MatchSession()
    : state(MatchState::SETUP),
      previousStateBeforePause(MatchState::AIMING),
      currentPlayerIndex(0),
      winnerPlayerIndex(-1),
      remainingShotTime(30.0f),
      activeDuration(0.0f),
      isResultSaved(false),
      isBreakShot(true) {
}

bool MatchSession::startMatch(const MatchConfig& cfg) {
    config = cfg;
    if (config.timeLimitSeconds <= 0) {
        config.unlimitedTime = true;
    }

    players[0] = Player(cfg.playerNames[0].empty() ? "Player 1" : cfg.playerNames[0]);
    if (cfg.opponentType == OpponentType::BOT) {
        players[1] = Player("Bot Easy");
    } else {
        players[1] = Player(cfg.playerNames[1].empty() ? "Player 2" : cfg.playerNames[1]);
    }

    rules.reset(config.gameType);
    table.initialize(config.gameType);
    cue.reset();
    physics.beginShot();

    controllers[0] = std::unique_ptr<PlayerController>(new HumanController(&cue, &table));
    if (cfg.opponentType == OpponentType::BOT) {
        auto* botCtrl = new BotController(&table, &players[1], config.gameType);
        botCtrl->setRules(&rules);
        controllers[1] = std::unique_ptr<PlayerController>(botCtrl);
    } else {
        controllers[1] = std::unique_ptr<PlayerController>(new HumanController(&cue, &table));
    }

    currentPlayerIndex = 0;
    winnerPlayerIndex = -1;
    remainingShotTime = static_cast<float>(config.timeLimitSeconds);
    activeDuration = 0.0f;
    isResultSaved = false;
    isBreakShot = true;
    previousStateBeforePause = MatchState::AIMING;
    shotStartState = ShotStartState();
    lastShotResult = ShotResult();
    lastRuleOutcome = RuleOutcome();
    statusBannerText = "Break shot: " + players[0].getName();
    state = MatchState::AIMING;
    return true;
}

void MatchSession::handleInputEvent(const sf::Event& event, const sf::Vector2f& logicalMousePosition) {
    if (state == MatchState::PAUSED || state == MatchState::FINISHED || state == MatchState::SETUP) {
        return;
    }

    if (isBotTurn()) {
        return;
    }

    if (state == MatchState::BALL_IN_HAND) {
        if (event.type == sf::Event::MouseButtonPressed &&
            event.mouseButton.button == sf::Mouse::Left) {
            if (placeCueBall(logicalMousePosition)) {
                statusBannerText = "Cue ball ditempatkan: giliran " + players[currentPlayerIndex].getName();
            } else {
                statusBannerText = "Posisi cue ball tidak valid, pilih area meja yang kosong.";
            }
        }
        return;
    }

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

    // Timer berjalan hanya saat giliran aktif (AIMING, POWER_SETTING, BALL_IN_HAND), berhenti saat SIMULATING/PAUSED
    if (!config.unlimitedTime && config.timeLimitSeconds > 0 &&
        (state == MatchState::AIMING || state == MatchState::POWER_SETTING || state == MatchState::BALL_IN_HAND)) {
        remainingShotTime -= deltaTime;
        if (remainingShotTime <= 0.0f) {
            remainingShotTime = 0.0f;
            handleTimeout();
            return;
        }
    }

    if (state == MatchState::BALL_IN_HAND) {
        auto* bot = dynamic_cast<BotController*>(controllers[currentPlayerIndex].get());
        if (bot) {
            const sf::Vector2f pos = bot->chooseBallInHandPosition(table, players[currentPlayerIndex], config.gameType);
            if (!placeCueBall(pos)) {
                restoreCueBallAfterScratch();
                state = MatchState::AIMING;
            }
            statusBannerText = "Bot Easy menempatkan cue ball.";
        }
        return;
    }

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
            const int shooterIdx = shotStartState.activePlayerIndex;
            const int opponentIdx = 1 - shooterIdx;

            lastRuleOutcome = rules.evaluateShot(config.gameType,
                                                 shotStartState,
                                                 lastShotResult,
                                                 table,
                                                 players[shooterIdx],
                                                 players[opponentIdx]);

            // Hitung bola masuk yang tidak di-respot kembali ke meja
            for (int num : lastShotResult.pocketedBallNumbers) {
                if (num > 0 &&
                    std::find(lastRuleOutcome.ballsToSpot.begin(),
                              lastRuleOutcome.ballsToSpot.end(),
                              num) == lastRuleOutcome.ballsToSpot.end()) {
                    players[shooterIdx].addPocketedBall(num);
                }
            }

            // Penentuan kelompok Solid/Stripe pada 8-Ball ketika meja masih terbuka
            if (config.gameType == GameType::EIGHT_BALL &&
                !lastRuleOutcome.isFoul &&
                !lastRuleOutcome.matchFinished &&
                !shotStartState.isBreakShot &&
                shotStartState.tableOpen) {
                const BallGroup assigned = rules.determineGroup(lastShotResult);
                if (assigned != BallGroup::NONE) {
                    players[shooterIdx].setBallGroup(assigned);
                    players[opponentIdx].setBallGroup(
                        assigned == BallGroup::SOLID ? BallGroup::STRIPE : BallGroup::SOLID);
                    rules.setTableOpen(false);
                }
            }

            // Respot object ball yang harus dikembalikan (misal bola 8/9 saat break atau bola 9 saat foul)
            for (int ballNum : lastRuleOutcome.ballsToSpot) {
                if (ballNum > 0) {
                    table.respotBall(ballNum);
                }
            }

            if (lastRuleOutcome.isFoul) {
                players[shooterIdx].addFoul();
            }

            isBreakShot = false;

            if (controllers[shooterIdx]) {
                controllers[shooterIdx]->cancelPendingInput();
            }

            if (lastRuleOutcome.matchFinished) {
                updateStatusBannerAfterShot();
                finishMatch(lastRuleOutcome.winnerIndex);
                return;
            }

            if (lastRuleOutcome.retainTurn) {
                remainingShotTime = static_cast<float>(config.timeLimitSeconds);
                state = MatchState::AIMING;
                updateStatusBannerAfterShot();
            } else {
                switchTurn();
                if (rules.requiresBallInHand(lastRuleOutcome)) {
                    beginBallInHand();
                }
                updateStatusBannerAfterShot();
            }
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
    shotStartState.tableOpen = rules.isTableOpen();
    shotStartState.isBreakShot = isBreakShot;
    shotStartState.legalTargets = GameRules::computeLegalTargets(
        config.gameType, table, players[currentPlayerIndex], rules.isTableOpen());

    // 2. Cue menghitung impuls dari arah dan power
    cue.setAimDirection(command.direction);
    cue.setPower(command.power);
    const sf::Vector2f impulse = cue.calculateImpulse();

    // 3. PhysicsEngine memulai pencatatan kejadian dan memberi impuls
    players[currentPlayerIndex].addShot();
    physics.beginShot();
    physics.applyCueImpulse(*cueBall, impulse);

    cue.setPower(0.0f);
    state = MatchState::SIMULATING;
    statusBannerText = "Simulasi pukulan: " + players[currentPlayerIndex].getName();
}

void MatchSession::updateStatusBannerAfterShot() {
    if (lastRuleOutcome.matchFinished) {
        const int winIdx = (lastRuleOutcome.winnerIndex == 1) ? 1 : 0;
        statusBannerText = "Pertandingan selesai! Pemenang: " + players[winIdx].getName();
        if (lastRuleOutcome.foulType == FoulType::POCKETED_8_EARLY ||
            (config.gameType == GameType::EIGHT_BALL && lastRuleOutcome.isFoul)) {
            statusBannerText += " (lawan foul pada bola 8)";
        }
        return;
    }

    std::ostringstream ss;
    if (lastRuleOutcome.isFoul) {
        ss << "FOUL (";
        switch (lastRuleOutcome.foulType) {
            case FoulType::SCRATCH:
                ss << "Scratch";
                break;
            case FoulType::WRONG_BALL_FIRST:
                ss << "Kontak pertama salah";
                break;
            case FoulType::NO_CUSHION:
                ss << "Tidak menyentuh cushion";
                break;
            default:
                ss << "Pelanggaran";
                break;
        }
        ss << ") - Ball-in-Hand untuk " << players[currentPlayerIndex].getName();
    } else if (lastRuleOutcome.retainTurn) {
        ss << players[currentPlayerIndex].getName() << " melanjutkan giliran";
        if (config.gameType == GameType::EIGHT_BALL && !rules.isTableOpen()) {
            const BallGroup g = players[currentPlayerIndex].getBallGroup();
            if (g == BallGroup::SOLID) ss << " (Polos)";
            else if (g == BallGroup::STRIPE) ss << " (Garis)";
        }
    } else {
        ss << "Giliran " << players[currentPlayerIndex].getName();
    }
    statusBannerText = ss.str();
}

void MatchSession::restoreCueBallAfterScratch() {
    Ball* cueBall = table.getBall(0);
    if (!cueBall) {
        return;
    }

    sf::Vector2f spotPos(TableGeometry::HEAD_SPOT_X, TableGeometry::HEAD_SPOT_Y);
    const float r = cueBall->getRadius();

    bool blocked = true;
    while (blocked) {
        blocked = false;
        for (const auto& other : table.getBalls()) {
            if (other.getNumber() == 0 || other.isPocketed()) {
                continue;
            }
            const float dx = spotPos.x - other.getPosition().x;
            const float dy = spotPos.y - other.getPosition().y;
            const float minDist = r + other.getRadius() + 1.0f;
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
    if (controllers[currentPlayerIndex]) {
        controllers[currentPlayerIndex]->cancelPendingInput();
    }
    state = MatchState::BALL_IN_HAND;
}

bool MatchSession::placeCueBall(const sf::Vector2f& position) {
    if (state != MatchState::BALL_IN_HAND) {
        return false;
    }
    if (!table.canPlaceCueBall(position)) {
        return false;
    }
    table.setCueBallPosition(position);
    state = MatchState::AIMING;
    return true;
}

void MatchSession::pauseMatch() {
    if (state != MatchState::PAUSED && state != MatchState::FINISHED && state != MatchState::SETUP) {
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
    if (controllers[currentPlayerIndex]) {
        controllers[currentPlayerIndex]->cancelPendingInput();
    }
    remainingShotTime = static_cast<float>(config.timeLimitSeconds);
    state = MatchState::AIMING;
}

void MatchSession::handleTimeout() {
    if (state == MatchState::BALL_IN_HAND) {
        restoreCueBallAfterScratch();
        switchTurn();
        statusBannerText = "Waktu habis saat ball-in-hand: giliran " + players[currentPlayerIndex].getName();
        return;
    }

    auto* human = dynamic_cast<HumanController*>(controllers[currentPlayerIndex].get());
    if (human && human->isSettingPower()) {
        const float power = std::max(2.0f, human->getCurrentPower());
        ShotCommand cmd(cue.getAimDirection(), power);
        human->cancelPendingInput();
        submitShot(cmd);
    } else {
        switchTurn();
        statusBannerText = "Waktu habis: giliran berpindah ke " + players[currentPlayerIndex].getName();
    }
}

void MatchSession::finishMatch(int winnerIndex) {
    winnerPlayerIndex = (winnerIndex == 1) ? 1 : 0;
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

const GameRules& MatchSession::getRules() const {
    return rules;
}

const ShotResult& MatchSession::getLastShotResult() const {
    return lastShotResult;
}

const RuleOutcome& MatchSession::getLastRuleOutcome() const {
    return lastRuleOutcome;
}

float MatchSession::getRemainingShotTime() const {
    return remainingShotTime;
}

int MatchSession::getWinnerIndex() const {
    return winnerPlayerIndex;
}

const std::string& MatchSession::getStatusBannerText() const {
    return statusBannerText;
}

std::vector<PocketEntry> MatchSession::takePocketEntries() {
    return physics.takePocketEntries();
}

bool MatchSession::isSettingPower() const {
    return state == MatchState::POWER_SETTING;
}

bool MatchSession::isBotTurn() const {
    return config.opponentType == OpponentType::BOT && currentPlayerIndex == 1;
}

#ifdef YKB_DEBUG
void MatchSession::applyDebugGroups() {
    if (config.gameType != GameType::EIGHT_BALL || state != MatchState::AIMING ||
        players[0].getBallGroup() != BallGroup::NONE || players[1].getBallGroup() != BallGroup::NONE) {
        return;
    }
    players[0].setBallGroup(BallGroup::SOLID);
    players[1].setBallGroup(BallGroup::STRIPE);
    rules.setTableOpen(false);
}
#endif
