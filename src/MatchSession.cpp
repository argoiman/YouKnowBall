/*
Program: YouKnowBall
Deskripsi: Implementasi koordinator sesi pertandingan, aturan 8-Ball/9-Ball, giliran, timer, dan ball-in-hand
Penulis: Kelompok 9 - DPBO
*/

#include "MatchSession.hpp"
#include "HumanController.hpp"
#include "BotController.hpp"
#include "StorageManager.hpp"
#include "AudioManager.hpp"
#include "TableGeometry.hpp"
#include <algorithm>
#include <cmath>
#include <ctime>
#include <iomanip>
#include <sstream>

namespace {
std::string currentLocalTimestamp() {
    const std::time_t now = std::time(nullptr);
    std::tm localTm {};
    if (const std::tm* tmPtr = std::localtime(&now)) {
        localTm = *tmPtr;
    }
    std::ostringstream oss;
    oss << std::setfill('0')
        << (localTm.tm_year + 1900) << '-'
        << std::setw(2) << (localTm.tm_mon + 1) << '-'
        << std::setw(2) << localTm.tm_mday << ' '
        << std::setw(2) << localTm.tm_hour << ':'
        << std::setw(2) << localTm.tm_min;
    return oss.str();
}
}

MatchSession::MatchSession()
    : state(MatchState::SETUP),
      previousStateBeforePause(MatchState::AIMING),
      currentPlayerIndex(0),
      winnerPlayerIndex(-1),
      remainingShotTime(30.0f),
      activeDuration(0.0f),
      isResultSaved(false),
      isBreakShot(true),
      mouseSensitivity(1.0f),
      pendingBotShot(),
      botPreparationStage(BotPreparationStage::NONE),
      botPreparationTimer(0.0f),
      botAimDuration(0.8f),
      botPowerDuration(0.6f),
      botStrikeDuration(0.16f),
      botStartDirection(1.0f, 0.0f),
      botStartPower(0.0f),
      storageManager(nullptr),
      audioManager(nullptr),
      lastRecordSaveAttempted(false),
      lastRecordSaveSucceeded(false) {
}

bool MatchSession::startMatch(const MatchConfig& cfg) {
    config = cfg;
    if (config.timeLimitSeconds <= 0) {
        config.unlimitedTime = true;
        config.timeLimitSeconds = 0;
    }

    players[0] = Player(cfg.playerNames[0].empty() ? "Player 1" : cfg.playerNames[0]);
    if (cfg.opponentType == OpponentType::BOT) {
        players[1] = Player("Bot Easy");
    } else {
        players[1] = Player(cfg.playerNames[1].empty() ? "Player 2" : cfg.playerNames[1]);
    }
    config.playerNames[0] = players[0].getName();
    config.playerNames[1] = players[1].getName();

    rules.reset(config.gameType);
    table.initialize(config.gameType);
    cue.reset();
    physics.beginShot();

    auto* human0 = new HumanController(&cue, &table);
    human0->setSensitivity(mouseSensitivity);
    controllers[0] = std::unique_ptr<PlayerController>(human0);
    if (cfg.opponentType == OpponentType::BOT) {
        auto* botCtrl = new BotController(&table, &players[1], config.gameType);
        botCtrl->setRules(&rules);
        controllers[1] = std::unique_ptr<PlayerController>(botCtrl);
    } else {
        auto* human1 = new HumanController(&cue, &table);
        human1->setSensitivity(mouseSensitivity);
        controllers[1] = std::unique_ptr<PlayerController>(human1);
    }

    currentPlayerIndex = 0;
    winnerPlayerIndex = -1;
    remainingShotTime = static_cast<float>(config.timeLimitSeconds);
    activeDuration = 0.0f;
    isResultSaved = false;
    lastRecordSaveAttempted = false;
    lastRecordSaveSucceeded = false;
    lastRecordSaveError.clear();
    lastMatchRecord = MatchRecord();
    isBreakShot = true;
	previousStateBeforePause = MatchState::AIMING;

	// Reset animasi persiapan tembakan bot
	pendingBotShot = ShotCommand();
	botPreparationStage = BotPreparationStage::NONE;
	botPreparationTimer = 0.0f;
	botStartDirection = sf::Vector2f(1.0f, 0.0f);
	botStartPower = 0.0f;

	shotStartState = ShotStartState();
    lastShotResult = ShotResult();
    lastRuleOutcome = RuleOutcome();
    pendingPocketEntries.clear();
    if (audioManager) {
        audioManager->clearPendingGameplaySfx();
        audioManager->stopRolling();
    }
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
		
		    // Jika bot sedang melakukan persiapan tembakan
		    if (botPreparationStage != BotPreparationStage::NONE) {
		        botPreparationTimer += deltaTime;
		
		        // Tahap 1: Bot mengatur arah cue stick
		        if (botPreparationStage == BotPreparationStage::AIMING) {
		
		            float progress = std::min(
		                botPreparationTimer / botAimDuration, 1.0f
		            );
		
		            sf::Vector2f targetDirection = pendingBotShot.direction;
		
		            // Interpolasi arah dari posisi awal ke arah target
		            sf::Vector2f direction =
		                botStartDirection * (1.0f - progress) +
		                targetDirection * progress;
		
		            // Normalisasi arah agar panjang vektor tetap 1
		            float length = std::sqrt(
		                direction.x * direction.x +
		                direction.y * direction.y
		            );
		
		            if (length > 0.0001f) {
		                direction.x /= length;
		                direction.y /= length;
		            }
		
		            cue.setAimDirection(direction);
		
		            // Jika animasi arah selesai, lanjut ke pengaturan power
		            if (progress >= 1.0f) {
		                botPreparationStage = BotPreparationStage::POWERING;
		                botPreparationTimer = 0.0f;
		                botStartPower = cue.getPower();
		            }
		        }
		
		        // Tahap 2: Bot menarik cue stick sesuai power
		        else if (botPreparationStage == BotPreparationStage::POWERING) {
		
		            float progress = std::min(
		                botPreparationTimer / botPowerDuration, 1.0f
		            );
		
		            float currentPower = botStartPower +
		                (pendingBotShot.power - botStartPower) * progress;
		
		            cue.setPower(currentPower);
		
		            // Jika power sudah sesuai, lanjutkan gerakan cue ke depan.
		            if (progress >= 1.0f) {
		                botPreparationStage = BotPreparationStage::STRIKING;
		                botPreparationTimer = 0.0f;
		            }
		        }
		
		        // Tahap 3: Cue bergerak maju untuk memukul cue ball.
		        else if (botPreparationStage == BotPreparationStage::STRIKING) {
		
		            float progress = std::min(
		                botPreparationTimer / botStrikeDuration, 1.0f
		            );
		
		            float currentPower = pendingBotShot.power * (1.0f - progress);
		            cue.setPower(currentPower);
		
		            if (progress >= 1.0f) {
		                ShotCommand finalShot = pendingBotShot;
		
		                botPreparationStage = BotPreparationStage::NONE;
		                botPreparationTimer = 0.0f;
		
		                submitShot(finalShot);
		            }
		        }
		    }
		
		    // Jika belum ada animasi, jalankan controller seperti biasa
		    else {
		        PlayerController* ctrl = controllers[currentPlayerIndex].get();
		
		        if (ctrl) {
		            ctrl->update(deltaTime);
		
		            if (ctrl->hasShotCommand()) {
		                ShotCommand cmd = ctrl->consumeShotCommand();
		
		                // Jika yang bermain adalah bot, mulai animasi persiapan
		                if (isBotTurn() && cmd.isValid) {
		                    pendingBotShot = cmd;
		
		                    botStartDirection = cue.getAimDirection();
		                    botStartPower = cue.getPower();
		
		                    botPreparationTimer = 0.0f;
		                    botPreparationStage = BotPreparationStage::AIMING;
		                }
		
		                // Jika pemain manusia, langsung gunakan mekanisme lama
		                else {
		                    submitShot(cmd);
		                }
		            }
		        }
		    }
		
		} else if (state == MatchState::SIMULATING) {
        physics.update(table, deltaTime);

        if (audioManager) {
            const auto impacts = physics.takeCollisionEvents();
            if (impacts.size() == 1) {
                const auto& ev = impacts[0];
                const float speedNorm = ev.isBallCollision
                    ? std::max(0.0f, std::min(1.0f, (ev.impactSpeed - 20.0f) / 1430.0f))
                    : std::max(0.0f, std::min(1.0f, (ev.impactSpeed - 22.0f) / 1328.0f));
                audioManager->playSfxAt(
                    ev.isBallCollision ? SoundType::BALL_COLLISION : SoundType::CUSHION_HIT,
                    speedNorm, ev.posX, 0.0f);
            } else if (!impacts.empty()) {
                std::vector<std::size_t> order(impacts.size());
                float minOffset = impacts[0].substepOffsetSeconds;
                for (std::size_t i = 0; i < impacts.size(); ++i) {
                    order[i] = i;
                    minOffset = std::min(minOffset, impacts[i].substepOffsetSeconds);
                }
                std::sort(order.begin(), order.end(), [&](std::size_t a, std::size_t b) {
                    const float diff = impacts[a].substepOffsetSeconds - impacts[b].substepOffsetSeconds;
                    if (std::abs(diff) > 0.0001f) return diff < 0.0f;
                    return impacts[a].impactSpeed > impacts[b].impactSpeed;
                });

                int ballBurstIndex = 0;
                for (std::size_t oi = 0; oi < order.size(); ++oi) {
                    const auto& ev = impacts[order[oi]];
                    const float speedNorm = ev.isBallCollision
                        ? std::max(0.0f, std::min(1.0f, (ev.impactSpeed - 20.0f) / 1430.0f))
                        : std::max(0.0f, std::min(1.0f, (ev.impactSpeed - 22.0f) / 1328.0f));
                    float delay = std::max(0.0f, ev.substepOffsetSeconds - minOffset);
                    if (ev.isBallCollision) {
                        if (ballBurstIndex >= 10) {
                            continue;
                        }
                        delay = std::min(0.026f, delay + static_cast<float>(ballBurstIndex) * 0.0034f);
                        ++ballBurstIndex;
                    }
                    audioManager->playSfxAt(
                        ev.isBallCollision ? SoundType::BALL_COLLISION : SoundType::CUSHION_HIT,
                        speedNorm, ev.posX, delay);
                }
            }
        } else {
            physics.takeCollisionEvents();
        }

        const auto newPockets = physics.takePocketEntries();
        const auto pocketSounds = physics.takePocketSoundEvents();
        for (std::size_t i = 0; i < newPockets.size(); ++i) {
            pendingPocketEntries.push_back(newPockets[i]);
            if (audioManager) {
                float pocketIntensity = 0.65f;
                float pocketPosX = newPockets[i].position.x;
                if (i < pocketSounds.size()) {
                    pocketIntensity = std::max(0.0f, std::min(1.0f, (pocketSounds[i].entrySpeed - 60.0f) / 1290.0f));
                    pocketPosX = pocketSounds[i].posX;
                }
                audioManager->playSfxAt(SoundType::BALL_POCKETED, pocketIntensity, pocketPosX, 0.0f);
            }
        }

        if (audioManager) {
            AudioManager::RollingSnapshot rollSnap;
            const auto& balls = table.getBalls();
            float sumSpeedSq = 0.0f;
            float weightSum = 0.0f;
            float weightedX = 0.0f;
            float leftWeight = 0.0f, leftX = 0.0f;
            float rightWeight = 0.0f, rightX = 0.0f;
            float minX = 1e9f, maxX = -1e9f;

            for (std::size_t i = 0; i < balls.size(); ++i) {
                if (balls[i].isPocketed() || !balls[i].isMoving()) {
                    continue;
                }
                const sf::Vector2f v = balls[i].getVelocity();
                const float spd = std::sqrt(v.x * v.x + v.y * v.y);
                if (spd < 4.0f) {
                    continue;
                }
                const float bx = balls[i].getPosition().x;
                ++rollSnap.movingBallCount;
                sumSpeedSq += spd * spd;
                rollSnap.maxSpeed = std::max(rollSnap.maxSpeed, spd);
                weightSum += spd;
                weightedX += bx * spd;
                minX = std::min(minX, bx);
                maxX = std::max(maxX, bx);
                if (bx < 640.0f) {
                    leftWeight += spd;
                    leftX += bx * spd;
                } else {
                    rightWeight += spd;
                    rightX += bx * spd;
                }
            }

            if (rollSnap.movingBallCount > 0 && weightSum > 0.001f) {
                rollSnap.rmsSpeed = std::sqrt(sumSpeedSq / static_cast<float>(rollSnap.movingBallCount));
                rollSnap.primaryPosX = weightedX / weightSum;
                if (rollSnap.movingBallCount >= 2) {
                    rollSnap.spreadRatio = std::max(0.0f, std::min(1.0f, (maxX - minX) / 560.0f));
                    if (leftWeight > 0.001f && rightWeight > 0.001f) {
                        rollSnap.secondaryPosX = (rollSnap.primaryPosX < 640.0f)
                            ? (rightX / rightWeight)
                            : (leftX / leftWeight);
                    } else {
                        rollSnap.secondaryPosX = (rollSnap.primaryPosX < 640.0f) ? maxX : minX;
                    }
                }
            }
            audioManager->updateRolling(rollSnap, deltaTime);
        }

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

    if (audioManager) {
        const float intensity = std::max(0.0f, std::min(1.0f, command.power / 100.0f));
        audioManager->playSfxAt(SoundType::CUE_HIT, intensity, cueBall->getPosition().x, 0.0f);
    }

    cue.setPower(0.0f);
    state = MatchState::SIMULATING;
    statusBannerText = "Simulasi pukulan: " + players[currentPlayerIndex].getName();
}

void MatchSession::updateStatusBannerAfterShot() {
    if (lastRuleOutcome.matchFinished) {
        const int winIdx = (lastRuleOutcome.winnerIndex == 1) ? 1 : 0;
        if (lastRuleOutcome.foulType == FoulType::POCKETED_8_EARLY ||
            (config.gameType == GameType::EIGHT_BALL && lastRuleOutcome.isFoul)) {
            statusBannerText = players[winIdx].getName() + " menang, lawan foul pada bola 8";
        } else {
            statusBannerText = "Pertandingan selesai, pemenang " + players[winIdx].getName();
        }
        return;
    }

    std::ostringstream ss;
    if (lastRuleOutcome.isFoul) {
        switch (lastRuleOutcome.foulType) {
            case FoulType::SCRATCH:
                ss << "Foul Scratch, Ball-in-Hand untuk ";
                break;
            case FoulType::WRONG_BALL_FIRST:
                ss << "Foul kontak pertama salah, Ball-in-Hand untuk ";
                break;
            case FoulType::NO_CUSHION:
                ss << "Foul tidak menyentuh bantalan, Ball-in-Hand untuk ";
                break;
            default:
                ss << "Foul pelanggaran, Ball-in-Hand untuk ";
                break;
        }
        ss << players[currentPlayerIndex].getName();
    } else if (lastRuleOutcome.retainTurn) {
        ss << players[currentPlayerIndex].getName() << " melanjutkan giliran";
        if (config.gameType == GameType::EIGHT_BALL && !rules.isTableOpen()) {
            const BallGroup g = players[currentPlayerIndex].getBallGroup();
            if (g == BallGroup::SOLID) ss << ", Bola Polos";
            else if (g == BallGroup::STRIPE) ss << ", Bola Bergaris";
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
        // Drag power yang dibatalkan saat jeda mengembalikan pemain ke fase membidik saat dilanjutkan.
        previousStateBeforePause = (state == MatchState::POWER_SETTING) ? MatchState::AIMING : state;
        if (controllers[currentPlayerIndex]) {
            controllers[currentPlayerIndex]->cancelPendingInput();
        }
        if (audioManager) {
            audioManager->setRollingPaused(true);
        }
        state = MatchState::PAUSED;
    }
}

void MatchSession::resumeMatch() {
    if (state == MatchState::PAUSED) {
        state = previousStateBeforePause;
        if (audioManager) {
            audioManager->setRollingPaused(false);
        }
    }
}

void MatchSession::restartMatch() {
    startMatch(config);
}

void MatchSession::abortMatch() {
    for (auto& ctrl : controllers) {
        if (ctrl) ctrl->cancelPendingInput();
    }
    pendingBotShot = ShotCommand();
    botPreparationStage = BotPreparationStage::NONE;
    botPreparationTimer = 0.0f;
    pendingPocketEntries.clear();
    if (audioManager) {
        audioManager->clearPendingGameplaySfx();
        audioManager->stopRolling();
    }
    physics.beginShot();
    cue.reset();
    state = MatchState::SETUP;
    previousStateBeforePause = MatchState::AIMING;
}

bool MatchSession::rematch() {
    return startMatch(config);
}

void MatchSession::setStorageManager(StorageManager* storage) {
    storageManager = storage;
}

void MatchSession::setAudioManager(AudioManager* audio) {
    audioManager = audio;
}

void MatchSession::setMouseSensitivity(float sensitivity) {
    mouseSensitivity = std::max(0.2f, std::min(2.5f, sensitivity));
    for (auto& ctrl : controllers) {
        auto* human = dynamic_cast<HumanController*>(ctrl.get());
        if (human) {
            human->setSensitivity(mouseSensitivity);
        }
    }
}

void MatchSession::switchTurn() {
    const int previousPlayer = currentPlayerIndex;
    if (controllers[currentPlayerIndex]) {
        controllers[currentPlayerIndex]->cancelPendingInput();
    }
    currentPlayerIndex = 1 - currentPlayerIndex;
    if (controllers[currentPlayerIndex]) {
        controllers[currentPlayerIndex]->cancelPendingInput();
    }
    remainingShotTime = static_cast<float>(config.timeLimitSeconds);
    state = MatchState::AIMING;
    if (audioManager && currentPlayerIndex != previousPlayer) {
        audioManager->playSfx(SoundType::PLAYER_TURN, 1.0f);
    }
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

std::string MatchSession::buildWinReasonText() const {
    if (config.gameType == GameType::EIGHT_BALL) {
        if (lastRuleOutcome.isFoul) {
            if (lastRuleOutcome.foulType == FoulType::SCRATCH) {
                return "Lawan melakukan scratch saat bola 8 masuk";
            }
            if (lastRuleOutcome.foulType == FoulType::POCKETED_8_EARLY) {
                return "Lawan memasukkan bola 8 terlalu dini";
            }
            return "Lawan melakukan pelanggaran pada bola 8";
        }
        return "Bola 8 masuk secara sah";
    }
    return "Bola 9 masuk secara sah";
}

void MatchSession::finishMatch(int winnerIndex) {
    winnerPlayerIndex = (winnerIndex == 1) ? 1 : 0;
    state = MatchState::FINISHED;
    if (audioManager) {
        audioManager->clearPendingGameplaySfx();
        audioManager->stopRolling();
    }

    for (auto& ctrl : controllers) {
        if (ctrl) ctrl->cancelPendingInput();
    }

    if (!lastRecordSaveAttempted) {
        lastRecordSaveAttempted = true;
        lastMatchRecord = MatchRecord();
        lastMatchRecord.matchId = storageManager ? storageManager->nextMatchId() : 1;
        lastMatchRecord.dateTime = currentLocalTimestamp();
        lastMatchRecord.gameType = config.gameType;
        lastMatchRecord.opponentType = config.opponentType;
        lastMatchRecord.playerNames = {{players[0].getName(), players[1].getName()}};
        lastMatchRecord.winnerName = players[winnerPlayerIndex].getName();
        lastMatchRecord.winReason = buildWinReasonText();
        lastMatchRecord.pocketedCounts = {{players[0].getPocketedCount(), players[1].getPocketedCount()}};
        lastMatchRecord.foulCounts = {{players[0].getFoulCount(), players[1].getFoulCount()}};
        lastMatchRecord.shotCounts = {{players[0].getShotCount(), players[1].getShotCount()}};
        lastMatchRecord.activeDurationSeconds = activeDuration;
        lastMatchRecord.timeLimitSeconds = config.unlimitedTime ? 0 : config.timeLimitSeconds;

        if (storageManager != nullptr && !isResultSaved) {
            if (storageManager->saveMatchRecord(lastMatchRecord)) {
                isResultSaved = true;
                lastRecordSaveSucceeded = true;
                lastRecordSaveError.clear();
            } else {
                isResultSaved = false;
                lastRecordSaveSucceeded = false;
                lastRecordSaveError = storageManager->getLastErrorMessage();
            }
        }
    }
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

float MatchSession::getActiveDuration() const {
    return activeDuration;
}

int MatchSession::getWinnerIndex() const {
    return winnerPlayerIndex;
}

const std::string& MatchSession::getStatusBannerText() const {
    return statusBannerText;
}

const MatchRecord& MatchSession::getLastMatchRecord() const {
    return lastMatchRecord;
}

bool MatchSession::isResultSavedToStorage() const {
    return isResultSaved;
}

bool MatchSession::didLastRecordSaveFail() const {
    return lastRecordSaveAttempted && storageManager != nullptr && !lastRecordSaveSucceeded;
}

const std::string& MatchSession::getLastRecordSaveError() const {
    return lastRecordSaveError;
}

std::vector<PocketEntry> MatchSession::takePocketEntries() {
    std::vector<PocketEntry> entries;
    entries.swap(pendingPocketEntries);
    return entries;
}

bool MatchSession::isSettingPower() const {
    return state == MatchState::POWER_SETTING;
}

bool MatchSession::isBotTurn() const {
    return config.opponentType == OpponentType::BOT && currentPlayerIndex == 1;
}

bool MatchSession::isBotPreparingShot() const {
    return botPreparationStage != BotPreparationStage::NONE;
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
