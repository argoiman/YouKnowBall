/*
Program: YouKnowBall
Deskripsi: Implementasi pengelolaan meja, susunan bola, pocket, dan validasi posisi
Penulis: Kelompok 9 - DPBO
*/

#include "Table.hpp"
#include "TableGeometry.hpp"
#include <algorithm>
#include <array>
#include <atomic>
#include <chrono>
#include <cmath>
#include <random>

namespace {

// Parameter variasi rack hasil kalibrasi simulasi break 8-Ball dan 9-Ball (100 percobaan/mode).
constexpr float RACK_BASE_GAP = 0.22f;
constexpr float RACK_GAP_VARIATION = 0.28f;
constexpr float RACK_JITTER_XY = 0.24f;
constexpr float RACK_MIN_SAFE_CLEARANCE = 0.02f;
constexpr int MAX_RACK_ATTEMPTS = 24;
constexpr int MAX_SEPARATION_PASSES = 12;

std::uint32_t mixSeed32(std::uint64_t x) {
    x += 0x9e3779b97f4a7c15ULL;
    x = (x ^ (x >> 30)) * 0xbf58476d1ce4e5b9ULL;
    x = (x ^ (x >> 27)) * 0x94d049bb133111ebULL;
    const std::uint32_t mixed = static_cast<std::uint32_t>(x ^ (x >> 31));
    return (mixed == 0u) ? 1u : mixed;
}

std::uint32_t generateRandomRackSeed() {
    static std::atomic<std::uint64_t> counter(1u);
    std::uint64_t entropy = counter.fetch_add(1u, std::memory_order_relaxed);
    const auto nowTicks = static_cast<std::uint64_t>(
        std::chrono::high_resolution_clock::now().time_since_epoch().count());
    entropy ^= nowTicks;
    try {
        std::random_device rd;
        entropy ^= (static_cast<std::uint64_t>(rd()) << 32) ^ static_cast<std::uint64_t>(rd());
    } catch (...) {
        // Fallback aman ke jam resolusi tinggi + counter jika random_device tidak tersedia.
    }
    return mixSeed32(entropy);
}

struct RackSlot {
    int number;
    int row;
    float colOffset;
};

} // namespace

Table::Table()
    : playingArea(TableGeometry::PLAYING_AREA_X,
                  TableGeometry::PLAYING_AREA_Y,
                  TableGeometry::PLAYING_AREA_WIDTH,
                  TableGeometry::PLAYING_AREA_HEIGHT),
      fixedRackSeedEnabled(false),
      fixedRackSeed(0u),
      lastRackSeed(0u) {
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

    auto rayCircleHit = [](sf::Vector2f origin, sf::Vector2f through, sf::Vector2f center, float radius) {
        const auto dir = unit(through - origin);
        const auto rel = origin - center;
        const float b = dot(rel, dir);
        const float disc = b * b - (dot(rel, rel) - radius * radius);
        if (disc <= 0.f) return through;
        return origin + dir * (-b - std::sqrt(disc));
    };

    auto addCornerPocket = [&](sf::Vector2f corner, sf::Vector2f mouthA, sf::Vector2f mouthB,
                               sf::Vector2f sign) {
        const sf::Vector2f center(corner.x + sign.x * CORNER_POCKET_OFFSET,
                                  corner.y + sign.y * CORNER_POCKET_OFFSET);
        const sf::Vector2f outward(sign.x * diagonal, sign.y * diagonal);
        const float holeR = CORNER_HOLE_RADIUS;
        const float rimR = holeR + CORNER_RIM_WIDTH;

        // Cushion back edges tuck cleanly beneath the metallic corner rim without wood gaps.
        const float tuckR = holeR + 2.2f;
        const float dy = CUSHION_WIDTH - CORNER_POCKET_OFFSET;
        const float along = std::sqrt(tuckR * tuckR - dy * dy);
        const sf::Vector2f jawBackA(corner.x + sign.x * CUSHION_WIDTH, center.y - sign.y * along);
        const sf::Vector2f jawBackB(center.x - sign.x * along, corner.y + sign.y * CUSHION_WIDTH);

        pockets.emplace_back(static_cast<int>(pockets.size()), center, holeR);
        auto& pocket = pockets.back();
        pocket.mouthA = mouthA;
        pocket.mouthB = mouthB;
        pocket.outward = outward;
        pocket.holeRadius = holeR;
        pocket.rimRadius = rimR;
        pocket.isSide = false;
        pocket.jawBackA = jawBackA;
        pocket.jawBackB = jawBackB;
        pocket.jawA = rayCircleHit(mouthA, jawBackA, center, holeR);
        pocket.jawB = rayCircleHit(mouthB, jawBackB, center, holeR);
        const auto mid = mouthCenter(pocket);
        pocket.shelfDepth = dot(center - mid, outward) - holeR;
        pocket.shelfCurve = 0.f;
        pocket.backDepth = holeR;
    };

    auto addSidePocket = [&](float railY, float signY) {
        const sf::Vector2f center(m, railY + signY * SIDE_POCKET_OFFSET);
        const sf::Vector2f outward(0.f, signY);
        const float holeR = SIDE_HOLE_RADIUS;
        const float rimR = holeR + SIDE_RIM_WIDTH;
        const float tuckR = holeR + 1.8f;
        const float dy = CUSHION_WIDTH - SIDE_POCKET_OFFSET;
        const float along = std::sqrt(tuckR * tuckR - dy * dy);
        const sf::Vector2f mouthA(m - s, railY);
        const sf::Vector2f mouthB(m + s, railY);
        const sf::Vector2f jawBackA(m - along, railY + signY * CUSHION_WIDTH);
        const sf::Vector2f jawBackB(m + along, railY + signY * CUSHION_WIDTH);

        pockets.emplace_back(static_cast<int>(pockets.size()), center, holeR);
        auto& pocket = pockets.back();
        pocket.mouthA = mouthA;
        pocket.mouthB = mouthB;
        pocket.outward = outward;
        pocket.holeRadius = holeR;
        pocket.rimRadius = rimR;
        pocket.isSide = true;
        pocket.jawBackA = jawBackA;
        pocket.jawBackB = jawBackB;
        pocket.jawA = rayCircleHit(mouthA, jawBackA, center, holeR);
        pocket.jawB = rayCircleHit(mouthB, jawBackB, center, holeR);
        pocket.shelfDepth = SIDE_SHELF_DEPTH;
        pocket.shelfCurve = SIDE_SHELF_CURVE;
        pocket.backDepth = holeR;
    };

    addCornerPocket({l, t}, {l, t + c}, {l + c, t}, {-1.f, -1.f});
    addSidePocket(t, -1.f);
    addCornerPocket({r, t}, {r - c, t}, {r, t + c}, {1.f, -1.f});
    addCornerPocket({l, bottom}, {l, bottom - c}, {l + c, bottom}, {-1.f, 1.f});
    addSidePocket(bottom, 1.f);
    addCornerPocket({r, bottom}, {r - c, bottom}, {r, bottom - c}, {1.f, 1.f});

    // Note: For right corners (ID 2, 5), mouthA is on horizontal rail and mouthB is on vertical rail.
    // Match jawBackA/jawBackB with mouthA/mouthB on right corners so each jaw connects to its own rail.
    for (int id : {2, 5}) {
        auto& p = pockets[id];
        std::swap(p.jawBackA, p.jawBackB);
        p.jawA = rayCircleHit(p.mouthA, p.jawBackA, p.centerPosition, p.holeRadius);
        p.jawB = rayCircleHit(p.mouthB, p.jawBackB, p.centerPosition, p.holeRadius);
    }

    cushions = {
        {pockets[0].mouthB, pockets[1].mouthA, {0, 1}},
        {pockets[1].mouthB, pockets[2].mouthA, {0, 1}},
        {pockets[2].mouthB, pockets[5].mouthB, {-1, 0}},
        {pockets[3].mouthB, pockets[4].mouthA, {0, -1}},
        {pockets[4].mouthB, pockets[5].mouthA, {0, -1}},
        {pockets[0].mouthA, pockets[3].mouthA, {1, 0}},
    };
    for (const auto& pocket : pockets) {
        const auto addEdge = [&](sf::Vector2f a, sf::Vector2f b, sf::Vector2f toward, bool cushion) {
            const auto edge = unit(b - a);
            const auto perpendicular = sf::Vector2f(-edge.y, edge.x);
            cushions.push_back({a, b, dot(perpendicular, toward) > 0.f ? perpendicular : -perpendicular, cushion});
        };
        const auto across = unit(pocket.mouthB - pocket.mouthA);
        addEdge(pocket.mouthA, pocket.jawA, across, true);
        addEdge(pocket.mouthB, pocket.jawB, -across, true);
        // Circular rear liner bounds the pocket cavity without counting as a cushion hit.
        for (int i = 0; i < LINER_STEPS; ++i) {
            addEdge(linerPoint(pocket, i), linerPoint(pocket, i + 1),
                    pocket.centerPosition - linerPoint(pocket, i), false);
        }
    }

    resetBalls(gameType);
}

bool Table::validateRackLayout(GameType gameType) const {
    using namespace TableGeometry;
    const std::size_t expectedCount = (gameType == GameType::EIGHT_BALL) ? 16u : 10u;
    if (balls.size() != expectedCount) {
        return false;
    }

    std::array<bool, 16> seen{};
    const float r = BALL_RADIUS;
    const float minDistSq = (2.0f * r + 0.01f) * (2.0f * r + 0.01f);

    for (std::size_t i = 0; i < balls.size(); ++i) {
        const Ball& b = balls[i];
        const int num = b.getNumber();
        const int maxNum = (gameType == GameType::EIGHT_BALL) ? 15 : 9;
        if (num < 0 || num > maxNum || seen[static_cast<std::size_t>(num)]) {
            return false;
        }
        seen[static_cast<std::size_t>(num)] = true;
        if (b.isPocketed() || b.isMoving()) {
            return false;
        }

        const sf::Vector2f p = b.getPosition();
        if (p.x - r < playingArea.left || p.x + r > playingArea.left + playingArea.width ||
            p.y - r < playingArea.top || p.y + r > playingArea.top + playingArea.height) {
            return false;
        }
        for (const auto& pocket : pockets) {
            if (inMouth(pocket, p)) {
                return false;
            }
        }
        for (const auto& edge : cushions) {
            if (!edge.countsAsCushion) continue;
            const auto rel = p - closestPoint(edge, p);
            if (dot(rel, rel) < r * r) {
                return false;
            }
        }
        for (std::size_t j = i + 1; j < balls.size(); ++j) {
            const sf::Vector2f d = p - balls[j].getPosition();
            if (d.x * d.x + d.y * d.y < minDistSq) {
                return false;
            }
        }
    }
    return true;
}

void Table::buildNominalRack(GameType gameType) {
    balls.clear();

    const float r = TableGeometry::BALL_RADIUS;
    const float spacing = 2.0f * r + 0.05f;
    const float dx = spacing * (std::sqrt(3.0f) * 0.5f);
    const float apexX = TableGeometry::FOOT_SPOT_X;
    const float apexY = TableGeometry::FOOT_SPOT_Y;

    balls.emplace_back(0, sf::Vector2f(TableGeometry::HEAD_SPOT_X, TableGeometry::HEAD_SPOT_Y), r);

    if (gameType == GameType::EIGHT_BALL) {
        const RackSlot slots[15] = {
            { 1, 0,  0.0f },
            { 9, 1, -0.5f }, {  2, 1,  0.5f },
            { 3, 2, -1.0f }, {  8, 2,  0.0f }, { 10, 2,  1.0f },
            {11, 3, -1.5f }, {  4, 3, -0.5f }, { 12, 3,  0.5f }, { 5, 3, 1.5f },
            { 7, 4, -2.0f }, { 13, 4, -1.0f }, {  6, 4,  0.0f }, {14, 4, 1.0f }, {15, 4, 2.0f }
        };
        for (std::size_t i = 0; i < 15; ++i) {
            balls.emplace_back(slots[i].number,
                               sf::Vector2f(apexX + slots[i].row * dx, apexY + slots[i].colOffset * spacing),
                               r);
        }
    } else if (gameType == GameType::NINE_BALL) {
        const RackSlot slots[9] = {
            { 1, 0,  0.0f },
            { 2, 1, -0.5f }, { 3, 1,  0.5f },
            { 4, 2, -1.0f }, { 9, 2,  0.0f }, { 5, 2, 1.0f },
            { 6, 3, -0.5f }, { 7, 3,  0.5f },
            { 8, 4,  0.0f }
        };
        for (std::size_t i = 0; i < 9; ++i) {
            balls.emplace_back(slots[i].number,
                               sf::Vector2f(apexX + slots[i].row * dx, apexY + slots[i].colOffset * spacing),
                               r);
        }
    }
}

void Table::resetBalls(GameType gameType) {
    const std::uint32_t seed = fixedRackSeedEnabled ? fixedRackSeed : generateRandomRackSeed();
    resetBalls(gameType, seed);
}

void Table::resetBalls(GameType gameType, std::uint32_t seed) {
    lastRackSeed = seed;

    const float r = TableGeometry::BALL_RADIUS;
    const float minSafeDist = 2.0f * r + RACK_MIN_SAFE_CLEARANCE;
    const float apexX = TableGeometry::FOOT_SPOT_X;
    const float apexY = TableGeometry::FOOT_SPOT_Y;

    std::mt19937 rng(seed);
    std::uniform_real_distribution<float> uGap(0.0f, RACK_GAP_VARIATION);
    std::uniform_real_distribution<float> uJitter(-RACK_JITTER_XY, RACK_JITTER_XY);

    RackSlot slots[15];
    std::size_t slotCount = 0;

    if (gameType == GameType::EIGHT_BALL) {
        const RackSlot base[15] = {
            { 1, 0,  0.0f },
            { 9, 1, -0.5f }, {  2, 1,  0.5f },
            { 3, 2, -1.0f }, {  8, 2,  0.0f }, { 10, 2,  1.0f },
            {11, 3, -1.5f }, {  4, 3, -0.5f }, { 12, 3,  0.5f }, { 5, 3, 1.5f },
            { 7, 4, -2.0f }, { 13, 4, -1.0f }, {  6, 4,  0.0f }, {14, 4, 1.0f }, {15, 4, 2.0f }
        };
        slotCount = 15;
        for (std::size_t i = 0; i < slotCount; ++i) {
            slots[i] = base[i];
        }

        // Acak nomor bola pada slot non-wajib: bola 1 tetap apex, bola 8 di tengah, sudut belakang 1 solid + 1 stripe.
        std::array<int, 6> solids = {{2, 3, 4, 5, 6, 7}};
        std::array<int, 7> stripes = {{9, 10, 11, 12, 13, 14, 15}};
        std::shuffle(solids.begin(), solids.end(), rng);
        std::shuffle(stripes.begin(), stripes.end(), rng);

        const bool solidAtTopCorner = (rng() & 1u) != 0u;
        const int cornerSolid = solids[5];
        const int cornerStripe = stripes[6];
        slots[10].number = solidAtTopCorner ? cornerSolid : cornerStripe;
        slots[14].number = solidAtTopCorner ? cornerStripe : cornerSolid;

        std::array<int, 11> remaining;
        for (std::size_t i = 0; i < 5; ++i) remaining[i] = solids[i];
        for (std::size_t i = 0; i < 6; ++i) remaining[5 + i] = stripes[i];
        std::shuffle(remaining.begin(), remaining.end(), rng);

        const std::size_t freeIdx[11] = {1, 2, 3, 5, 6, 7, 8, 9, 11, 12, 13};
        for (std::size_t i = 0; i < 11; ++i) {
            slots[freeIdx[i]].number = remaining[i];
        }
    } else if (gameType == GameType::NINE_BALL) {
        const RackSlot base[9] = {
            { 1, 0,  0.0f },
            { 2, 1, -0.5f }, { 3, 1,  0.5f },
            { 4, 2, -1.0f }, { 9, 2,  0.0f }, { 5, 2, 1.0f },
            { 6, 3, -0.5f }, { 7, 3,  0.5f },
            { 8, 4,  0.0f }
        };
        slotCount = 9;
        for (std::size_t i = 0; i < slotCount; ++i) {
            slots[i] = base[i];
        }

        // Bola 1 wajib di apex dan bola 9 di tengah intan; bola 2 sampai 8 diacak pada slot sisanya.
        std::array<int, 7> remaining = {{2, 3, 4, 5, 6, 7, 8}};
        std::shuffle(remaining.begin(), remaining.end(), rng);
        const std::size_t freeIdx[7] = {1, 2, 3, 5, 6, 7, 8};
        for (std::size_t i = 0; i < 7; ++i) {
            slots[freeIdx[i]].number = remaining[i];
        }
    } else {
        buildNominalRack(gameType);
        return;
    }

    // Urutan baris atas-bawah dibalik secara acak per seed agar solver tumbukan tidak bias ke satu sudut saja.
    const bool flipRowOrder = (rng() & 1u) != 0u;
    sf::Vector2f slotPos[15];

    for (int attempt = 0; attempt < MAX_RACK_ATTEMPTS; ++attempt) {
        const float globalGap = RACK_BASE_GAP + uGap(rng) * 0.5f;
        const float baseSpacing = 2.0f * r + globalGap;
        const float baseDx = baseSpacing * (std::sqrt(3.0f) * 0.5f);

        float rowOffsets[5] = {0.0f, 0.0f, 0.0f, 0.0f, 0.0f};
        for (int row = 1; row < 5; ++row) {
            rowOffsets[row] = rowOffsets[row - 1] + baseDx + uGap(rng) * 0.5f;
        }

        for (std::size_t i = 0; i < slotCount; ++i) {
            const float colSpacing = baseSpacing + uGap(rng) * 0.5f;
            slotPos[i].x = apexX + rowOffsets[slots[i].row] + uJitter(rng);
            slotPos[i].y = apexY + slots[i].colOffset * colSpacing + uJitter(rng);
        }

        // Koreksi pemisahan terbatas untuk menjamin tidak ada tumpang tindih antarbola setelah jitter.
        for (int pass = 0; pass < MAX_SEPARATION_PASSES; ++pass) {
            bool anyOverlap = false;
            for (std::size_t i = 0; i < slotCount; ++i) {
                for (std::size_t j = i + 1; j < slotCount; ++j) {
                    const sf::Vector2f diff = slotPos[j] - slotPos[i];
                    const float distSq = diff.x * diff.x + diff.y * diff.y;
                    if (distSq < minSafeDist * minSafeDist) {
                        anyOverlap = true;
                        const float dist = std::sqrt(std::max(1e-6f, distSq));
                        const sf::Vector2f normal = (dist > 0.0001f) ? (diff / dist) : sf::Vector2f(1.0f, 0.0f);
                        const float push = (minSafeDist - dist) * 0.52f;
                        slotPos[i] -= normal * push;
                        slotPos[j] += normal * push;
                    }
                }
            }
            if (!anyOverlap) {
                break;
            }
        }

        balls.clear();
        balls.emplace_back(0, sf::Vector2f(TableGeometry::HEAD_SPOT_X, TableGeometry::HEAD_SPOT_Y), r);

        for (int row = 0; row < 5; ++row) {
            std::size_t rowIndices[5];
            std::size_t rowCount = 0;
            for (std::size_t i = 0; i < slotCount; ++i) {
                if (slots[i].row == row) {
                    rowIndices[rowCount++] = i;
                }
            }
            if (flipRowOrder && rowCount > 1) {
                std::reverse(rowIndices, rowIndices + rowCount);
            }
            for (std::size_t k = 0; k < rowCount; ++k) {
                const std::size_t idx = rowIndices[k];
                balls.emplace_back(slots[idx].number, slotPos[idx], r);
            }
        }

        if (validateRackLayout(gameType)) {
            return;
        }
    }

    // Fallback deterministik yang selalu valid jika seluruh percobaan terbatas gagal.
    buildNominalRack(gameType);
}

void Table::setFixedRackSeed(std::uint32_t seed) {
    fixedRackSeedEnabled = true;
    fixedRackSeed = (seed == 0u) ? 1u : seed;
}

void Table::clearFixedRackSeed() {
    fixedRackSeedEnabled = false;
}

bool Table::hasFixedRackSeed() const {
    return fixedRackSeedEnabled;
}

std::uint32_t Table::getFixedRackSeed() const {
    return fixedRackSeed;
}

std::uint32_t Table::getLastRackSeed() const {
    return lastRackSeed;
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

    for (const auto& edge : cushions) {
        if (!edge.countsAsCushion) continue;
        const auto relative = position - TableGeometry::closestPoint(edge, position);
        if (TableGeometry::dot(relative, relative) < r * r) return false;
    }
    // Ball-in-hand hanya di bed, tidak di shelf atau rongga.
    for (const auto& p : pockets) {
        if (TableGeometry::inMouth(p, position)) return false;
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
