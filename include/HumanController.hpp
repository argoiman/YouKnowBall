#ifndef HUMAN_CONTROLLER_HPP
#define HUMAN_CONTROLLER_HPP

/*
Program: YouKnowBall
Deskripsi: Mengelola input pemain manusia, arah bidikan, kekuatan tembakan, dan pembuatan ShotCommand.
Penulis: Kelompok 9 - DPBO
*/

#include "PlayerController.hpp"
#include "Cue.hpp"
#include "Table.hpp"

#include <SFML/Window/Event.hpp>
#include <SFML/System/Vector2.hpp>

class HumanController : public PlayerController {
private:
    // Objek Cue dan Table yang digunakan dalam permainan
    Cue* cue;
    Table* table;

    // Status proses input pemain
    bool isDragging;
    bool isSettingPower;
    bool shotCommandReady;

    // Posisi mouse saat melakukan drag
    sf::Vector2f dragStartPosition;
    sf::Vector2f currentMousePosition;

    // Arah bidikan dan kekuatan tembakan
    sf::Vector2f currentDirection;
    float dragSensitivity;
    float currentPower;

    // Menyimpan perintah tembakan sementara
    ShotCommand pendingShot;

public:
    // Menghubungkan HumanController dengan Cue dan Table
    HumanController(Cue* cue, Table* table);

    // Mengolah input mouse dan keyboard
    void handleEvent(
        const sf::Event& event,
        const sf::Vector2f& logicalMousePosition
    );

    // Memperbarui kondisi input pemain
    void update(float deltaTime);

    // Memeriksa ketersediaan perintah tembakan
    bool hasShotCommand() const;

    // Mengambil perintah tembakan
    ShotCommand consumeShotCommand();

    // Membatalkan input atau perintah tembakan
    void cancelPendingInput();

    // Mengatur objek Cue yang digunakan
    void setCue(Cue* cue);
};

#endif

