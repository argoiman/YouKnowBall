/*
Program: YouKnowBall
Deskripsi: Implementasi pengelolaan input pemain manusia, pengaturan arah bidikan, kekuatan tembakan, dan pembuatan ShotCommand.
Penulis: Kelompok 9 - DPBO
*/

#include "HumanController.hpp"
#include <algorithm>

// Constructor untuk menghubungkan HumanController dengan Cue dan Table
HumanController::HumanController(Cue* c, Table* t)
    : cue(c),
      table(t),
      isDragging(false),
      isSettingPower(false),
      shotCommandReady(false),
      dragStartPosition(0.0f, 0.0f),
      currentMousePosition(0.0f, 0.0f),
      currentDirection(1.0f, 0.0f),
      dragSensitivity(100.0f / 270.0f),
      currentPower(0.0f) {
}

// Mengolah input mouse dan keyboard dari pemain
void HumanController::handleEvent(
    const sf::Event& event,
    const sf::Vector2f& logicalMousePosition
) {
    // Mengatur arah bidikan ketika mouse bergerak
    if (event.type == sf::Event::MouseMoved) {

        currentMousePosition = logicalMousePosition;

        // Jika sedang mengatur power, perbarui nilai power
        if (isSettingPower && isDragging) {

            const float barBottom = 515.0f;

            currentPower = (barBottom - currentMousePosition.y)
                           * dragSensitivity;

            currentPower = std::max(0.0f,
                         std::min(100.0f, currentPower));

            if (cue) {
                cue->setPower(currentPower);
            }
        }

        // Jika tidak sedang mengatur power, perbarui arah bidikan
        else if (!shotCommandReady && cue && table) {

            const Ball* cueBall = table->getBall(0);

            if (cueBall && !cueBall->isPocketed()) {

                currentDirection = logicalMousePosition
                                   - cueBall->getPosition();

                cue->setAimDirection(currentDirection);
            }
        }
    }

    // Mouse kiri ditekan untuk memulai pengaturan power
    else if (event.type == sf::Event::MouseButtonPressed) {

        if (event.mouseButton.button == sf::Mouse::Left) {

            float x = logicalMousePosition.x;
            float y = logicalMousePosition.y;

            // Memeriksa apakah mouse berada di area power bar
            if (x >= 1165.0f && x <= 1210.0f &&
                y >= 245.0f && y <= 515.0f &&
                !shotCommandReady) {

                isDragging = true;
                isSettingPower = true;

                dragStartPosition = logicalMousePosition;
                currentMousePosition = logicalMousePosition;

                // Menghitung power berdasarkan posisi pada power bar
                const float barBottom = 515.0f;

                currentPower = (barBottom - y) * dragSensitivity;

                currentPower = std::max(0.0f,
                             std::min(100.0f, currentPower));

                if (cue) {
                    cue->setPower(currentPower);
                }
            }
        }
    }

    // Mouse kiri dilepaskan untuk menghasilkan ShotCommand
    else if (event.type == sf::Event::MouseButtonReleased) {

        if (event.mouseButton.button == sf::Mouse::Left) {

            if (isSettingPower && cue && currentPower > 0.0f) {

                pendingShot = ShotCommand(
                    cue->getAimDirection(),
                    currentPower
                );

                shotCommandReady = true;
            }

            isDragging = false;
            isSettingPower = false;
        }
    }

    // Tombol Space digunakan untuk membatalkan pengaturan power
    else if (event.type == sf::Event::KeyPressed) {

        if (event.key.code == sf::Keyboard::Space) {

            if (isSettingPower || shotCommandReady) {
                cancelPendingInput();
            }
        }
    }
}

// Memperbarui kondisi input pemain setiap frame
void HumanController::update(float deltaTime) {
    // Belum memerlukan pembaruan tambahan pada tahap ini
    (void)deltaTime;
}

// Memeriksa apakah ShotCommand sudah tersedia
bool HumanController::hasShotCommand() const {
    return shotCommandReady;
}

// Mengambil ShotCommand yang sudah dibuat
ShotCommand HumanController::consumeShotCommand() {

    if (!shotCommandReady) {
        return ShotCommand();
    }

    ShotCommand command = pendingShot;

    shotCommandReady = false;
    pendingShot = ShotCommand();

    currentPower = 0.0f;

    if (cue) {
        cue->setPower(0.0f);
    }

    return command;
}

// Membatalkan pengaturan power atau perintah tembakan
void HumanController::cancelPendingInput() {

    isDragging = false;
    isSettingPower = false;
    shotCommandReady = false;

    currentPower = 0.0f;

    pendingShot = ShotCommand();

    if (cue) {
        cue->setPower(0.0f);
    }
}

// Mengatur atau mengganti objek Cue yang digunakan
void HumanController::setCue(Cue* c) {
    cue = c;
}

