/*
Program: YouKnowBall
Deskripsi: Implementasi Mode Bidik Ganda (meja/batang stik), drag PWR 15 bar, dan pembatalan via Space
Penulis: Kelompok 9 - DPBO
*/

#include "HumanController.hpp"
#include "TableGeometry.hpp"
#include <algorithm>
#include <cmath>

HumanController::HumanController(Cue* c, const Table* t)
    : cue(c),
      table(t),
      isDragging(false),
      dragMode(DragMode::NONE),
      dragStartPosition(0.0f, 0.0f),
      currentMousePosition(0.0f, 0.0f),
      dragSensitivity(1.0f),
      currentDirection(1.0f, 0.0f),
      currentPower(0.0f),
      shotCommandReady(false) {
}

bool HumanController::isPointOnCueStick(const sf::Vector2f& pos, const sf::Vector2f& cueBallPos) const {
    if (!cue) {
        return false;
    }
    sf::Vector2f dir = cue->getAimDirection();
    float lenSq = dir.x * dir.x + dir.y * dir.y;
    if (lenSq < 0.0001f) {
        dir = sf::Vector2f(1.0f, 0.0f);
    } else {
        dir /= std::sqrt(lenSq);
    }

    // Batang stik berada di belakang cue ball sejauh 27 px hingga 305 px
    sf::Vector2f rel = pos - cueBallPos;
    float proj = rel.x * dir.x + rel.y * dir.y;
    if (proj > -20.0f || proj < -315.0f) {
        return false;
    }

    float perp = std::abs(rel.x * (-dir.y) + rel.y * dir.x);
    return perp <= 18.0f;
}

void HumanController::handleEvent(const sf::Event& event, const sf::Vector2f& logicalMousePosition) {
    if (event.type == sf::Event::MouseMoved) {
        currentMousePosition = logicalMousePosition;

        if (!isDragging || shotCommandReady || !cue || !table) {
            return;
        }

        const Ball* cueBall = table->getBall(0);
        if (!cueBall || cueBall->isPocketed()) {
            return;
        }

        if (dragMode == DragMode::AIM_TABLE) {
            sf::Vector2f dir = logicalMousePosition - cueBall->getPosition();
            float lenSq = dir.x * dir.x + dir.y * dir.y;
            if (lenSq > 1.0f) {
                currentDirection = dir / std::sqrt(lenSq);
                cue->setAimDirection(currentDirection);
            }
        } else if (dragMode == DragMode::AIM_STICK) {
            // Penyetelan sudut halus dari belakang bola (arah berlawanan posisi mouse ke cue ball)
            sf::Vector2f dir = cueBall->getPosition() - logicalMousePosition;
            float lenSq = dir.x * dir.x + dir.y * dir.y;
            if (lenSq > 1.0f) {
                currentDirection = dir / std::sqrt(lenSq);
                cue->setAimDirection(currentDirection);
            }
        } else if (dragMode == DragMode::POWER_BAR) {
            // Arah dikunci selama power diatur; tarik ke bawah dari titik klik atau posisi bar
            const float barTop = 245.0f;
            const float barBottom = 515.0f;
            const float barHeight = barBottom - barTop;

            float clampedY = std::max(barTop, std::min(barBottom, logicalMousePosition.y));
            float rawPercent = ((barBottom - clampedY) / barHeight) * 100.0f * dragSensitivity;
            currentPower = std::max(0.0f, std::min(100.0f, rawPercent));
            cue->setPower(currentPower);
        }
    } else if (event.type == sf::Event::MouseButtonPressed) {
        if (event.mouseButton.button == sf::Mouse::Left && !shotCommandReady && cue && table) {
            float x = logicalMousePosition.x;
            float y = logicalMousePosition.y;

            // 1. Cek area Power Gauge 15 bar di sisi kanan meja (x: 1160..1215, y: 245..515)
            if (x >= 1160.0f && x <= 1215.0f && y >= 245.0f && y <= 515.0f) {
                isDragging = true;
                dragMode = DragMode::POWER_BAR;
                dragStartPosition = logicalMousePosition;
                currentMousePosition = logicalMousePosition;

                const float barBottom = 515.0f;
                const float barHeight = 270.0f;
                float rawPercent = ((barBottom - y) / barHeight) * 100.0f * dragSensitivity;
                currentPower = std::max(0.0f, std::min(100.0f, rawPercent));
                cue->setPower(currentPower);
                return;
            }

            const Ball* cueBall = table->getBall(0);
            if (!cueBall || cueBall->isPocketed()) {
                return;
            }

            // 2. Cek klik-tahan pada batang stik (fine-tune dari belakang bola)
            if (isPointOnCueStick(logicalMousePosition, cueBall->getPosition())) {
                isDragging = true;
                dragMode = DragMode::AIM_STICK;
                dragStartPosition = logicalMousePosition;
                currentMousePosition = logicalMousePosition;
                return;
            }

            // 3. Cek klik-tahan di dalam area meja (bidik langsung ke titik kursor)
            if (table->isInsidePlayableArea(logicalMousePosition)) {
                isDragging = true;
                dragMode = DragMode::AIM_TABLE;
                dragStartPosition = logicalMousePosition;
                currentMousePosition = logicalMousePosition;

                sf::Vector2f dir = logicalMousePosition - cueBall->getPosition();
                float lenSq = dir.x * dir.x + dir.y * dir.y;
                if (lenSq > 1.0f) {
                    currentDirection = dir / std::sqrt(lenSq);
                    cue->setAimDirection(currentDirection);
                }
            }
        }
    } else if (event.type == sf::Event::MouseButtonReleased) {
        if (event.mouseButton.button == sf::Mouse::Left && isDragging) {
            if (dragMode == DragMode::POWER_BAR && cue && currentPower >= 2.0f) {
                pendingShot = ShotCommand(cue->getAimDirection(), currentPower);
                shotCommandReady = true;
            } else if (dragMode == DragMode::POWER_BAR && cue) {
                currentPower = 0.0f;
                cue->setPower(0.0f);
            }

            isDragging = false;
            dragMode = DragMode::NONE;
        }
    } else if (event.type == sf::Event::KeyPressed) {
        if (event.key.code == sf::Keyboard::Space) {
            if (dragMode == DragMode::POWER_BAR || currentPower > 0.0f || shotCommandReady) {
                cancelPendingInput();
            }
        }
    }
}

void HumanController::update(float deltaTime) {
    (void)deltaTime;
}

bool HumanController::hasShotCommand() const {
    return shotCommandReady;
}

ShotCommand HumanController::consumeShotCommand() {
    if (!shotCommandReady) {
        return ShotCommand();
    }
    ShotCommand cmd = pendingShot;
    shotCommandReady = false;
    pendingShot = ShotCommand();
    currentPower = 0.0f;
    if (cue) {
        cue->setPower(0.0f);
    }
    return cmd;
}

void HumanController::cancelPendingInput() {
    isDragging = false;
    dragMode = DragMode::NONE;
    shotCommandReady = false;
    currentPower = 0.0f;
    pendingShot = ShotCommand();
    if (cue) {
        cue->setPower(0.0f);
    }
}

void HumanController::setCue(Cue* c) {
    cue = c;
}

void HumanController::setTable(const Table* t) {
    table = t;
}

void HumanController::setSensitivity(float sensitivity) {
    dragSensitivity = std::max(0.2f, std::min(3.0f, sensitivity));
}

bool HumanController::isSettingPower() const {
    return isDragging && dragMode == DragMode::POWER_BAR;
}

float HumanController::getCurrentPower() const {
    return currentPower;
}
