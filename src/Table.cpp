/*
Program: YouKnowBall
Deskripsi: Implementasi pengelolaan meja, susunan bola, pocket, dan validasi posisi
Penulis: Kelompok 9 - DPBO
*/

#include "Table.hpp"
#include "TableGeometry.hpp"
#include <cmath>

Table::Table()
    : playingArea(TableGeometry::PLAYING_AREA_X,
                  TableGeometry::PLAYING_AREA_Y,
                  TableGeometry::PLAYING_AREA_WIDTH,
                  TableGeometry::PLAYING_AREA_HEIGHT) {
    initialize(GameType::EIGHT_BALL);
}

void Table::initialize(GameType gameType) {
    playingArea = sf::FloatRect(TableGeometry::PLAYING_AREA_X,
                                TableGeometry::PLAYING_AREA_Y,
                                TableGeometry::PLAYING_AREA_WIDTH,
                                TableGeometry::PLAYING_AREA_HEIGHT);

    using namespace TableGeometry;
    const float l = playingArea.left, t = playingArea.top;
    const float r = l + playingArea.width, bottom = t + playingArea.height;
    const float m = (l + r) * 0.5f;
    const float c = CORNER_CUT, s = SIDE_HALF_MOUTH;
    const float diagonal = std::sqrt(0.5f);

    pockets.clear();
    cushions.clear();
    auto addPocket = [&](sf::Vector2f a, sf::Vector2f b, sf::Vector2f outward) {
        pockets.emplace_back(static_cast<int>(pockets.size()), (a + b) * 0.5f + outward * JAW_DEPTH,
                             CAPTURE_RADIUS);
        auto& pocket = pockets.back();
        pocket.mouthA = a;
        pocket.mouthB = b;
        pocket.outward = outward;
    };
    addPocket({l, t+c}, {l+c, t}, {-diagonal, -diagonal});
    addPocket({m-s, t}, {m+s, t}, {0, -1});
    addPocket({r-c, t}, {r, t+c}, {diagonal, -diagonal});
    addPocket({l, bottom-c}, {l+c, bottom}, {-diagonal, diagonal});
    addPocket({m-s, bottom}, {m+s, bottom}, {0, 1});
    addPocket({r-c, bottom}, {r, bottom-c}, {diagonal, diagonal});

    cushions = {
        {pockets[0].mouthB, pockets[1].mouthA, {0, 1}},
        {pockets[1].mouthB, pockets[2].mouthA, {0, 1}},
        {pockets[2].mouthB, pockets[5].mouthB, {-1, 0}},
        {pockets[3].mouthB, pockets[4].mouthA, {0, -1}},
        {pockets[4].mouthB, pockets[5].mouthA, {0, -1}},
        {pockets[0].mouthA, pockets[3].mouthA, {1, 0}},
    };
    for (const auto& pocket : pockets) {
        const auto span = pocket.mouthB - pocket.mouthA;
        const auto across = span / std::sqrt(dot(span, span));
        const auto depth = pocket.outward * JAW_DEPTH;
        cushions.push_back({pocket.mouthA, pocket.mouthA + depth, across});
        cushions.push_back({pocket.mouthB, pocket.mouthB + depth, -across});
    }

    resetBalls(gameType);
}

void Table::resetBalls(GameType gameType) {
    balls.clear();

    const float r = TableGeometry::BALL_RADIUS;
    const float spacing = 2.0f * r + 0.05f; // Jarak aman antar pusat bola untuk mencegah tumpang tindih
    const float dx = spacing * (std::sqrt(3.0f) * 0.5f);
    const float apexX = TableGeometry::FOOT_SPOT_X;
    const float apexY = TableGeometry::FOOT_SPOT_Y;

    // Bola putih (cue ball) ditempatkan pada head spot
    balls.emplace_back(0, sf::Vector2f(TableGeometry::HEAD_SPOT_X, TableGeometry::HEAD_SPOT_Y), r);

    // Tiap slot berisi nomor, baris, dan offset vertikal setengah diameter.

    if (gameType == GameType::EIGHT_BALL) {
        // Susunan segitiga 15 bola 8-Ball:
        // Baris 0: Bola 1 (Apex, solid)
        // Baris 1: Bola 9 (stripe), Bola 2 (solid)
        // Baris 2: Bola 3 (solid), Bola 8 (pusat), Bola 10 (stripe)
        // Baris 3: Bola 11 (stripe), Bola 4 (solid), Bola 12 (stripe), Bola 5 (solid)
        // Baris 4: Bola 7 (solid, sudut), Bola 13 (stripe), Bola 6 (solid), Bola 14 (stripe), Bola 15 (stripe, sudut)
        const float slots[][3] = {
            { 1,  0,  0.0f },
            { 9,  1, -0.5f }, { 2,  1,  0.5f },
            { 3,  2, -1.0f }, { 8,  2,  0.0f }, { 10, 2,  1.0f },
            { 11, 3, -1.5f }, { 4,  3, -0.5f }, { 12, 3,  0.5f }, { 5,  3,  1.5f },
            { 7,  4, -2.0f }, { 13, 4, -1.0f }, { 6,  4,  0.0f }, { 14, 4,  1.0f }, { 15, 4,  2.0f }
        };

        for (const auto& slot : slots) {
            float posX = apexX + slot[1] * dx;
            float posY = apexY + slot[2] * spacing;
            balls.emplace_back(static_cast<int>(slot[0]), sf::Vector2f(posX, posY), r);
        }
    } else if (gameType == GameType::NINE_BALL) {
        // Susunan intan 9-Ball:
        // Baris 0: Bola 1 pada apex (foot spot)
        // Baris 1: Bola 2, Bola 3
        // Baris 2: Bola 4, Bola 9 (pusat intan), Bola 5
        // Baris 3: Bola 6, Bola 7
        // Baris 4: Bola 8 pada ujung belakang
        const float slots[][3] = {
            { 1, 0,  0.0f },
            { 2, 1, -0.5f }, { 3, 1,  0.5f },
            { 4, 2, -1.0f }, { 9, 2,  0.0f }, { 5, 2,  1.0f },
            { 6, 3, -0.5f }, { 7, 3,  0.5f },
            { 8, 4,  0.0f }
        };

        for (const auto& slot : slots) {
            float posX = apexX + slot[1] * dx;
            float posY = apexY + slot[2] * spacing;
            balls.emplace_back(static_cast<int>(slot[0]), sf::Vector2f(posX, posY), r);
        }
    }
}

Ball* Table::getBall(int ballNumber) {
    for (auto& b : balls) {
        if (b.getNumber() == ballNumber) {
            return &b;
        }
    }
    return nullptr;
}

const Ball* Table::getBall(int ballNumber) const {
    for (const auto& b : balls) {
        if (b.getNumber() == ballNumber) {
            return &b;
        }
    }
    return nullptr;
}

std::vector<Ball>& Table::getBalls() {
    return balls;
}

const std::vector<Ball>& Table::getBalls() const {
    return balls;
}

const std::vector<PocketData>& Table::getPockets() const {
    return pockets;
}

const std::vector<TableGeometry::CushionSegment>& Table::getCushions() const {
    return cushions;
}

bool Table::isInsidePlayableArea(const sf::Vector2f& position) const {
    return position.x >= playingArea.left &&
           position.x <= playingArea.left + playingArea.width &&
           position.y >= playingArea.top &&
           position.y <= playingArea.top + playingArea.height;
}

bool Table::canPlaceCueBall(const sf::Vector2f& position) const {
    const float r = TableGeometry::BALL_RADIUS;

    // 1. Memeriksa batas meja (cue ball berada utuh di dalam cushion)
    if (position.x - r < playingArea.left ||
        position.x + r > playingArea.left + playingArea.width ||
        position.y - r < playingArea.top ||
        position.y + r > playingArea.top + playingArea.height) {
        return false;
    }

    // 2. Memeriksa overlap dengan bola aktif lain (selain cue ball sendiri)
    for (const auto& b : balls) {
        if (b.getNumber() == 0 || b.isPocketed()) {
            continue;
        }
        float dx = position.x - b.getPosition().x;
        float dy = position.y - b.getPosition().y;
        float distSq = dx * dx + dy * dy;
        float minDist = r + b.getRadius();
        if (distSq < minDist * minDist) {
            return false;
        }
    }

    // Pusat cue ball tidak boleh sudah berada di sisi lubang dari mulut pocket.
    for (const auto& p : pockets) {
        const auto span = p.mouthB - p.mouthA;
        const float across = TableGeometry::dot(position - p.mouthA, span);
        if (TableGeometry::dot(position - p.mouthA, p.outward) >= 0 &&
            across >= 0 && across <= TableGeometry::dot(span, span)) {
            return false;
        }
    }

    return true;
}

void Table::setCueBallPosition(const sf::Vector2f& position) {
    if (!canPlaceCueBall(position)) {
        return;
    }
    Ball* cueBall = getBall(0);
    if (cueBall != nullptr) {
        cueBall->setPosition(position);
        cueBall->setVelocity(sf::Vector2f(0.0f, 0.0f));
        cueBall->setPocketed(false);
    }
}

void Table::respotBall(int ballNumber) {
    Ball* b = getBall(ballNumber);
    if (b == nullptr) {
        return;
    }

    const float r = b->getRadius();
    const float step = 2.0f * r + 1.0f;

    auto isSpotFree = [&](const sf::Vector2f& candidate) -> bool {
        if (candidate.x - r < playingArea.left ||
            candidate.x + r > playingArea.left + playingArea.width ||
            candidate.y - r < playingArea.top ||
            candidate.y + r > playingArea.top + playingArea.height) {
            return false;
        }
        for (const auto& other : balls) {
            if (other.getNumber() == ballNumber || other.isPocketed()) {
                continue;
            }
            const float dx = candidate.x - other.getPosition().x;
            const float dy = candidate.y - other.getPosition().y;
            const float minDist = r + other.getRadius();
            if (dx * dx + dy * dy < minDist * minDist) {
                return false;
            }
        }
        return true;
    };

    sf::Vector2f spotPos(TableGeometry::FOOT_SPOT_X, TableGeometry::FOOT_SPOT_Y);
    while (!isSpotFree(spotPos) && spotPos.x + r <= playingArea.left + playingArea.width) {
        spotPos.x += step;
    }

    if (!isSpotFree(spotPos)) {
        spotPos = sf::Vector2f(TableGeometry::FOOT_SPOT_X - step, TableGeometry::FOOT_SPOT_Y);
        while (!isSpotFree(spotPos) && spotPos.x - r >= playingArea.left) {
            spotPos.x -= step;
        }
    }

    if (!isSpotFree(spotPos)) {
        spotPos = sf::Vector2f(TableGeometry::HEAD_SPOT_X, TableGeometry::HEAD_SPOT_Y);
    }

    b->setPosition(spotPos);
    b->setPocketed(false);
    b->stop();
}

bool Table::areAllBallsStopped() const {
    for (const auto& b : balls) {
        if (!b.isPocketed() && b.isMoving()) {
            return false;
        }
    }
    return true;
}
