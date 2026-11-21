#include "PhysicsEngine.hpp"
#include "TableGeometry.hpp"
#include <algorithm>
#include <cmath>
#include <iostream>

namespace {
int failures = 0;
void check(bool ok, const char* description) {
    std::cout << (ok ? "PASS " : "FAIL ") << description << '\n';
    failures += !ok;
}

Ball& placeBall(Table& table, int number, sf::Vector2f position, sf::Vector2f velocity) {
    table.getBalls().emplace_back(number, position, TableGeometry::BALL_RADIUS);
    table.getBalls().back().setVelocity(velocity);
    return table.getBalls().back();
}

void step(PhysicsEngine& physics, Table& table, int frames, float dt = 1.0f / 60.0f) {
    for (int i = 0; i < frames; ++i) physics.update(table, dt);
}
}

int main() {
    Table table;
    PhysicsEngine physics;
    auto clear = [&] { table.getBalls().clear(); physics.beginShot(); };

    clear();
    auto& near = placeBall(table, 1, {640, 157}, {0, 0});
    step(physics, table, 1);
    check(!near.isPocketed(), "bola diam dekat bibir tidak tertangkap");

    clear();
    auto& side = placeBall(table, 1, {640, 203}, {0, -400});
    step(physics, table, 8);
    check(!side.isPocketed(), "belum melewati mulut pocket tengah");
    step(physics, table, 12);
    check(side.isPocketed() && side.getPosition().y < 140.0f, "bola melewati bukaan sebelum event");
    step(physics, table, 30);
    check(physics.getShotResult().pocketedBallNumbers == std::vector<int>{1}, "event object ball tepat sekali");
    const auto entries = physics.takePocketEntries();
    check(entries.size() == 1 && entries[0].ballNumber == 1 && entries[0].pocketID == 1 &&
          entries[0].position.y < 140 && physics.takePocketEntries().empty() &&
          physics.getShotResult().pocketedBallNumbers == std::vector<int>{1}, "event visual sekali dan tidak mengubah ShotResult");

    clear();
    auto& fast = placeBall(table, 0, {640, 210}, {0, -1550});
    step(physics, table, 2, 0.05f);
    check(fast.isPocketed() && fast.getPosition().y < 140 && physics.getShotResult().cueBallPocketed &&
          physics.getShotResult().pocketedBallNumbers.empty(), "scratch cepat hanya mencatat cueBallPocketed");

    clear();
    auto& corner = placeBall(table, 8, {226, 206}, {-420, -420});
    step(physics, table, 18);
    const auto p = corner.getPosition();
    check(corner.isPocketed() && (p.x - 160) + (p.y - 140) < 43, "sudut: melewati garis antarkedua jaw");

    clear();
    auto& shortRail = placeBall(table, 7, {189, 290}, {-480, 0});
    step(physics, table, 9);
    check(!shortRail.isPocketed() && shortRail.getVelocity().x > 0, "pantulan rail pendek");

    clear();
    auto& miss = placeBall(table, 4, {688, 196}, {0, -400});
    step(physics, table, 14);
    check(!miss.isPocketed() && miss.getVelocity().y > 0 && miss.getPosition().y > 155, "meleset dari mulut: pantulan rail panjang");

    clear();
    auto& jaw = placeBall(table, 6, {664, 194}, {0, -460});
    step(physics, table, 12);
    check(!jaw.isPocketed() && jaw.getVelocity().x < -15 && jaw.getVelocity().y > 0, "jaw membelokkan bola, bukan pantulan dinding lurus");
    step(physics, table, 360);
    check(!jaw.isPocketed() && !jaw.isMoving() && table.isInsidePlayableArea(jaw.getPosition()), "bola jaw kembali ke meja tanpa terjebak");

    clear();
    placeBall(table, 0, {400, 257}, {0, -550});
    placeBall(table, 2, {400, 204}, {0, 0});
    step(physics, table, 30);
    auto result = physics.getShotResult();
    check(result.firstHitBallNumber == 2 && result.cushionAfterFirstContact &&
          result.numberedBallsHitCushionOnBreak == 1, "kontrak kontak pertama dan cushion tetap berlaku");
    physics.beginShot();
    check(physics.getShotResult().firstHitBallNumber == 0 && !physics.getShotResult().cueBallPocketed &&
          physics.getShotResult().pocketedBallNumbers.empty(), "beginShot mereset fakta pukulan");
    for (const auto& pocket : table.getPockets()) {
        clear();
        const auto mouth = TableGeometry::mouthCenter(pocket);
        auto& ball = placeBall(table, 3, mouth - pocket.outward * 60.0f, pocket.outward * 1450.0f);
        step(physics, table, 5, 0.033f);
        const auto events = physics.takePocketEntries();
        check(ball.isPocketed() && events.size() == 1 && events[0].pocketID == pocket.pocketID,
              "masuk cepat dari garis tengah mulut");
    }
    bool contained = true;
    for (const auto& pocket : table.getPockets()) {
        const auto mouth = TableGeometry::mouthCenter(pocket);
        const sf::Vector2f across{-pocket.outward.y, pocket.outward.x};
        for (int offset = -45; offset <= 45; offset += 3) {
            for (int angle = -2; angle <= 2; ++angle) {
                clear();
                auto& ball = placeBall(table, 5, mouth - pocket.outward * 72.0f + across * float(offset),
                    pocket.outward * 1150.0f + across * (180.0f * angle));
                step(physics, table, 180, 0.033f);
                if (!ball.isPocketed() && (!table.isInsidePlayableArea(ball.getPosition()) || ball.isMoving())) {
                    contained = false;
                    std::cout << "pocket=" << pocket.pocketID << " offset=" << offset << " angle=" << angle
                              << " pos=" << ball.getPosition().x << ',' << ball.getPosition().y << '\n';
                }
            }
        }
    }
    check(contained, "930 trajektori jaw selesai di meja atau pocket");
    return failures == 0 ? 0 : 1;
}
