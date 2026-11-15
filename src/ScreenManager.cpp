/*
Program: YouKnowBall
Deskripsi: Implementasi visual rendering meja, bola, pocket, cue, HUD, dan loop antarmuka
Penulis: Kelompok 9 - DPBO
*/

#include "ScreenManager.hpp"
#include "TableGeometry.hpp"
#include <cmath>
#include <algorithm>
#include <vector>
#include <string>
#include <sstream>
#include <stdexcept>
#include <iostream>

namespace RenderHelpers {

    // Palet warna resmi Modern Pool Club
    const sf::Color COLOR_BG(16, 25, 21);
    const sf::Color COLOR_WOOD_OUTER(65, 36, 21);
    const sf::Color COLOR_WOOD_RAIL(109, 64, 40);
    const sf::Color COLOR_WOOD_INNER(126, 79, 50);
    const sf::Color COLOR_FELT(27, 104, 74);
    const sf::Color COLOR_CUSHION_TOP(24, 88, 62);
    const sf::Color COLOR_CUSHION_BOTTOM(19, 70, 49);
    const sf::Color COLOR_DIAMOND(212, 168, 79);
    const sf::Color COLOR_POCKET_PLATE(36, 45, 40);
    const sf::Color COLOR_POCKET_HOLE(11, 15, 13);
    const sf::Color COLOR_HEAD_LINE(255, 255, 255, 35);
    const sf::Color COLOR_SPOT(255, 255, 255, 55);

    void drawTableFrame(sf::RenderTarget& target) {
        // Bingkai terluar meja (outer bevel)
        sf::RectangleShape outerFrame(sf::Vector2f(TableGeometry::PLAYING_AREA_WIDTH + 2.0f * (TableGeometry::RAIL_THICKNESS + 8.0f), TableGeometry::PLAYING_AREA_HEIGHT + 2.0f * (TableGeometry::RAIL_THICKNESS + 8.0f)));
        outerFrame.setPosition(TableGeometry::PLAYING_AREA_X - TableGeometry::RAIL_THICKNESS - 8.0f, TableGeometry::PLAYING_AREA_Y - TableGeometry::RAIL_THICKNESS - 8.0f);
        outerFrame.setFillColor(COLOR_WOOD_OUTER);
        target.draw(outerFrame);

        // Badan bantalan kayu hangat (wood rails)
        sf::RectangleShape woodRail(sf::Vector2f(1028.0f, 548.0f));
        woodRail.setPosition(126.0f, 106.0f);
        woodRail.setFillColor(COLOR_WOOD_RAIL);
        woodRail.setOutlineThickness(1.0f);
        woodRail.setOutlineColor(COLOR_WOOD_INNER);
        target.draw(woodRail);

        // Profil bantalan dalam (cushion rubber edges)
        sf::RectangleShape topCushion(sf::Vector2f(TableGeometry::PLAYING_AREA_WIDTH, 6.0f));
        topCushion.setPosition(TableGeometry::PLAYING_AREA_X, TableGeometry::PLAYING_AREA_Y - 6.0f);
        topCushion.setFillColor(COLOR_CUSHION_TOP);
        target.draw(topCushion);

        sf::RectangleShape bottomCushion(sf::Vector2f(TableGeometry::PLAYING_AREA_WIDTH, 6.0f));
        bottomCushion.setPosition(TableGeometry::PLAYING_AREA_X, TableGeometry::PLAYING_AREA_Y + TableGeometry::PLAYING_AREA_HEIGHT);
        bottomCushion.setFillColor(COLOR_CUSHION_BOTTOM);
        target.draw(bottomCushion);

        sf::RectangleShape leftCushion(sf::Vector2f(6.0f, TableGeometry::PLAYING_AREA_HEIGHT));
        leftCushion.setPosition(TableGeometry::PLAYING_AREA_X - 6.0f, TableGeometry::PLAYING_AREA_Y);
        leftCushion.setFillColor(COLOR_CUSHION_TOP);
        target.draw(leftCushion);

        sf::RectangleShape rightCushion(sf::Vector2f(6.0f, TableGeometry::PLAYING_AREA_HEIGHT));
        rightCushion.setPosition(TableGeometry::PLAYING_AREA_X + TableGeometry::PLAYING_AREA_WIDTH, TableGeometry::PLAYING_AREA_Y);
        rightCushion.setFillColor(COLOR_CUSHION_BOTTOM);
        target.draw(rightCushion);
    }

    void drawFeltSurface(sf::RenderTarget& target) {
        // Karpet felt hijau (playing area 960 x 480 tepat di 160, 140)
        sf::RectangleShape felt(sf::Vector2f(TableGeometry::PLAYING_AREA_WIDTH, TableGeometry::PLAYING_AREA_HEIGHT));
        felt.setPosition(TableGeometry::PLAYING_AREA_X, TableGeometry::PLAYING_AREA_Y);
        felt.setFillColor(COLOR_FELT);
        target.draw(felt);
    }

    void drawTableMarkings(sf::RenderTarget& target) {
        // Head string (garis putus-putus vertikal pada head spot x = 400)
        const float x = TableGeometry::HEAD_SPOT_X;
        const float startY = TableGeometry::PLAYING_AREA_Y;
        const float endY = TableGeometry::PLAYING_AREA_Y + TableGeometry::PLAYING_AREA_HEIGHT;
        const float dashLen = 8.0f;
        const float gapLen = 6.0f;

        for (float y = startY + 4.0f; y < endY - 4.0f; y += (dashLen + gapLen)) {
            sf::RectangleShape dash(sf::Vector2f(1.5f, dashLen));
            dash.setPosition(x - 0.75f, y);
            dash.setFillColor(COLOR_HEAD_LINE);
            target.draw(dash);
        }

        // Head Spot
        sf::CircleShape headSpot(3.0f);
        headSpot.setOrigin(3.0f, 3.0f);
        headSpot.setPosition(TableGeometry::HEAD_SPOT_X, TableGeometry::HEAD_SPOT_Y);
        headSpot.setFillColor(COLOR_SPOT);
        target.draw(headSpot);

        // Foot Spot
        sf::CircleShape footSpot(3.0f);
        footSpot.setOrigin(3.0f, 3.0f);
        footSpot.setPosition(TableGeometry::FOOT_SPOT_X, TableGeometry::FOOT_SPOT_Y);
        footSpot.setFillColor(COLOR_SPOT);
        target.draw(footSpot);
    }

    void drawDiamonds(sf::RenderTarget& target) {
        auto drawDiamond = [&](float x, float y) {
            sf::ConvexShape d(4);
            d.setPoint(0, sf::Vector2f(0.0f, -3.0f));
            d.setPoint(1, sf::Vector2f(2.5f, 0.0f));
            d.setPoint(2, sf::Vector2f(0.0f, 3.0f));
            d.setPoint(3, sf::Vector2f(-2.5f, 0.0f));
            d.setPosition(x, y);
            d.setFillColor(COLOR_DIAMOND);
            target.draw(d);
        };

        // Long rails (atas y = 117, bawah y = 643): 6 titik per rail
        const float longXs[] = { 280.0f, 400.0f, 520.0f, 760.0f, 880.0f, 1000.0f };
        for (float px : longXs) {
            drawDiamond(px, 117.0f);
            drawDiamond(px, 643.0f);
        }

        // Short rails (kiri x = 137, kanan x = 1143): 3 titik per rail
        const float shortYs[] = { 260.0f, 380.0f, 500.0f };
        for (float py : shortYs) {
            drawDiamond(137.0f, py);
            drawDiamond(1143.0f, py);
        }
    }

    void drawPockets(sf::RenderTarget& target, const std::vector<PocketData>& pockets) {
        for (const auto& p : pockets) {
            // Plat braket luar pocket
            sf::CircleShape plate(p.captureRadius + 2.0f);
            plate.setOrigin(p.captureRadius + 2.0f, p.captureRadius + 2.0f);
            plate.setPosition(p.centerPosition);
            plate.setFillColor(COLOR_POCKET_PLATE);
            target.draw(plate);

            // Lubang pocket dalam (aperture hitam pekat)
            sf::CircleShape hole(p.captureRadius - 1.0f);
            hole.setOrigin(p.captureRadius - 1.0f, p.captureRadius - 1.0f);
            hole.setPosition(p.centerPosition);
            hole.setFillColor(COLOR_POCKET_HOLE);
            target.draw(hole);

            // Bayangan kedalaman rongga pocket
            sf::CircleShape shadow(p.captureRadius - 7.0f);
            shadow.setOrigin(p.captureRadius - 7.0f, p.captureRadius - 7.0f);
            shadow.setPosition(p.centerPosition);
            shadow.setFillColor(sf::Color(5, 7, 6));
            target.draw(shadow);
        }
    }

    void drawBalls(sf::RenderTarget& target, const std::vector<Ball>& balls,
                   const std::array<sf::Texture, 16>& textures) {
        for (const auto& ball : balls) {
            if (ball.isPocketed()) continue;
            const int number = ball.getNumber();
            if (number < 0 || number >= 16) continue;
            sf::Sprite sprite(textures[number]);
            sprite.setOrigin(64.0f, 64.0f);
            // Diameter lingkaran pada aset adalah 112, sisanya padding transparan.
            const float scale = ball.getRadius() * 2.0f / 112.0f;
            sprite.setScale(scale, scale);
            sprite.setPosition(ball.getPosition());
            target.draw(sprite);
        }
    }

    void drawAimGuideline(sf::RenderTarget& target, const Table& table, const Cue& cue) {
        const Ball* cueBall = table.getBall(0);
        if (!cueBall || cueBall->isPocketed()) {
            return;
        }

        sf::Vector2f dir = cue.getAimDirection();
        float lenSq = dir.x * dir.x + dir.y * dir.y;
        if (lenSq < 0.0001f) {
            dir = sf::Vector2f(1.0f, 0.0f);
        } else {
            dir = dir / std::sqrt(lenSq);
        }

        const sf::Vector2f cuePos = cueBall->getPosition();
        const float ballR = cueBall->getRadius();
        const float startDist = ballR + 4.0f;
        const float guideLen = 100.0f;
        const sf::Vector2f start = cuePos + dir * startDist;
        const sf::Vector2f end = cuePos + dir * (startDist + guideLen);

        // Garis bidikan putus-putus kolinear
        const float dashLen = 8.0f;
        const float gapLen = 6.0f;
        float currentDist = 0.0f;

        while (currentDist < guideLen) {
            float d1 = currentDist;
            float d2 = std::min(currentDist + dashLen, guideLen);
            sf::Vector2f p1 = start + dir * d1;
            sf::Vector2f p2 = start + dir * d2;

            sf::Vertex line[] = {
                sf::Vertex(p1, sf::Color(245, 245, 245, 190)),
                sf::Vertex(p2, sf::Color(245, 245, 245, 190))
            };
            target.draw(line, 2, sf::Lines);

            currentDist += (dashLen + gapLen);
        }

        // Retikel ghost ball di ujung garis bidikan
        sf::CircleShape ghostBall(ballR);
        ghostBall.setOrigin(ballR, ballR);
        ghostBall.setPosition(end);
        ghostBall.setFillColor(sf::Color::Transparent);
        ghostBall.setOutlineThickness(1.0f);
        ghostBall.setOutlineColor(sf::Color(245, 245, 245, 120));
        target.draw(ghostBall);

        // Crosshair kecil di pusat ghost ball
        sf::Vertex crossH[] = {
            sf::Vertex(sf::Vector2f(end.x - 3.0f, end.y), sf::Color(245, 245, 245, 120)),
            sf::Vertex(sf::Vector2f(end.x + 3.0f, end.y), sf::Color(245, 245, 245, 120))
        };
        sf::Vertex crossV[] = {
            sf::Vertex(sf::Vector2f(end.x, end.y - 3.0f), sf::Color(245, 245, 245, 120)),
            sf::Vertex(sf::Vector2f(end.x, end.y + 3.0f), sf::Color(245, 245, 245, 120))
        };
        target.draw(crossH, 2, sf::Lines);
        target.draw(crossV, 2, sf::Lines);
    }

    void drawCueStick(sf::RenderTarget& target, const Table& table, const Cue& cue) {
        const Ball* cueBall = table.getBall(0);
        if (!cueBall || cueBall->isPocketed()) {
            return;
        }

        sf::Vector2f dir = cue.getAimDirection();
        float lenSq = dir.x * dir.x + dir.y * dir.y;
        if (lenSq < 0.0001f) {
            dir = sf::Vector2f(1.0f, 0.0f);
        } else {
            dir = dir / std::sqrt(lenSq);
        }
        const sf::Vector2f normal(-dir.y, dir.x);

        // Gap dari bola putih ke ujung stik (tip menghadap bola putih)
        const float baseGap = 12.0f;
        const float pullOffset = (cue.getPower() / 100.0f) * 40.0f;
        const float totalGap = cueBall->getRadius() + baseGap + pullOffset;

        const sf::Vector2f tipPos = cueBall->getPosition() - dir * totalGap;

        auto drawTaperedSegment = [&](float s1, float s2, float w1, float w2, const sf::Color& col) {
            sf::Vector2f c1 = tipPos - dir * s1;
            sf::Vector2f c2 = tipPos - dir * s2;

            sf::ConvexShape quad(4);
            quad.setPoint(0, c1 + normal * w1);
            quad.setPoint(1, c1 - normal * w1);
            quad.setPoint(2, c2 - normal * w2);
            quad.setPoint(3, c2 + normal * w2);
            quad.setFillColor(col);
            target.draw(quad);
        };

        // Segmen 1: Ujung tip cyan/ferrule (panjang 8px)
        drawTaperedSegment(0.0f, 8.0f, 2.5f, 2.7f, sf::Color(75, 185, 235));

        // Segmen 2: Batang kayu maple terang (panjang 167px)
        drawTaperedSegment(8.0f, 175.0f, 2.7f, 3.6f, sf::Color(225, 205, 175));

        // Segmen 3: Cincin sambungan metalik (panjang 6px)
        drawTaperedSegment(175.0f, 181.0f, 3.6f, 3.7f, sf::Color(190, 190, 195));

        // Segmen 4: Gagang kayu gelap / grip (panjang 87px)
        drawTaperedSegment(181.0f, 268.0f, 3.7f, 4.8f, sf::Color(45, 30, 24));

        // Segmen 5: Bantalan karet ujung belakang stik (panjang 6px)
        drawTaperedSegment(268.0f, 274.0f, 4.8f, 4.8f, sf::Color(20, 20, 20));
    }

    void drawHeaderHUD(sf::RenderTarget& target, GameType mode, const sf::Font& fontBold, const sf::Font& fontRegular) {
        // Kontainer panel atas (HUD restrained)
        sf::RectangleShape bar(sf::Vector2f(960.0f, 56.0f));
        bar.setPosition(160.0f, 42.0f);
        bar.setFillColor(sf::Color(16, 23, 20, 235));
        bar.setOutlineThickness(1.0f);
        bar.setOutlineColor(sf::Color(42, 58, 50));
        target.draw(bar);

        // Judul game "YouKnowBall"
        sf::Text title;
        title.setFont(fontBold);
        title.setString("YouKnowBall");
        title.setCharacterSize(22);
        title.setFillColor(sf::Color(240, 232, 215)); // Cream
        title.setPosition(185.0f, 54.0f);
        target.draw(title);

        // Badge Pill Mode
        sf::RectangleShape badge(sf::Vector2f(86.0f, 30.0f));
        badge.setPosition(345.0f, 55.0f);

        sf::Text badgeText;
        badgeText.setFont(fontBold);
        badgeText.setCharacterSize(13);

        if (mode == GameType::EIGHT_BALL) {
            badge.setFillColor(sf::Color(18, 32, 38));
            badge.setOutlineThickness(1.5f);
            badge.setOutlineColor(sf::Color(118, 203, 229));
            badgeText.setString("8-BALL");
            badgeText.setFillColor(sf::Color(118, 203, 229));
        } else {
            badge.setFillColor(sf::Color(18, 32, 38));
            badge.setOutlineThickness(1.5f);
            badge.setOutlineColor(sf::Color(118, 203, 229));
            badgeText.setString("9-BALL");
            badgeText.setFillColor(sf::Color(118, 203, 229));
        }
        target.draw(badge);

        sf::FloatRect bBounds = badgeText.getLocalBounds();
        badgeText.setOrigin(bBounds.left + bBounds.width * 0.5f, bBounds.top + bBounds.height * 0.5f);
        badgeText.setPosition(388.0f, 70.0f);
        target.draw(badgeText);

        // Indikator mode ringkas & bersih di sebelah kanan
        sf::Text modeInfo;
        modeInfo.setFont(fontRegular);
        if (mode == GameType::EIGHT_BALL) {
            modeInfo.setString("8-Ball (Tekan 9 untuk 9-Ball)");
        } else {
            modeInfo.setString("9-Ball (Tekan 8 untuk 8-Ball)");
        }
        modeInfo.setCharacterSize(13);
        modeInfo.setFillColor(sf::Color(158, 181, 173));
        sf::FloatRect mBounds = modeInfo.getLocalBounds();
        modeInfo.setPosition(1100.0f - mBounds.width, 60.0f);
        target.draw(modeInfo);
    }
	
	void drawPowerBar(sf::RenderTarget& target, const Cue& cue,
                  const sf::Font& font) {

	    const float barX = 1170.0f;
	    const float barY = 245.0f;
	    const float barWidth = 36.0f;
	    const float barHeight = 270.0f;
	
	    // Membuat gradasi warna dari hijau ke merah
	    const int segments = 30;
	    const float segmentHeight = barHeight / segments;
	
	    for (int i = 0; i < segments; i++) {
	
	        float ratio = static_cast<float>(i) / (segments - 1);
	
	        sf::Color color;
	
	        if (ratio < 0.33f) {
	            float t = ratio / 0.33f;
	
	            color = sf::Color(
	                0,
	                static_cast<sf::Uint8>(190 + 40 * t),
	                70
	            );
	        }
	        else if (ratio < 0.66f) {
	            float t = (ratio - 0.33f) / 0.33f;
	
	            color = sf::Color(
	                255,
	                static_cast<sf::Uint8>(230 - 90 * t),
	                0
	            );
	        }
	        else {
	            float t = (ratio - 0.66f) / 0.34f;
	
	            color = sf::Color(
	                255,
	                static_cast<sf::Uint8>(140 - 140 * t),
	                0
	            );
	        }
	
	        sf::RectangleShape segment(
	            sf::Vector2f(barWidth, segmentHeight + 0.5f)
	        );
	
	        // Segmen pertama berada di bagian bawah.
	        segment.setPosition(
	            barX,
	            barY + barHeight - (i + 1) * segmentHeight
	        );
	
	        segment.setFillColor(color);
	        target.draw(segment);
	    }
	
	    // Garis tepi power bar
	    sf::RectangleShape outline(
	        sf::Vector2f(barWidth, barHeight)
	    );
	
	    outline.setPosition(barX, barY);
	    outline.setFillColor(sf::Color::Transparent);
	    outline.setOutlineThickness(2.0f);
	    outline.setOutlineColor(sf::Color::White);
	
	    target.draw(outline);
	
	    // Penanda putih sesuai nilai power
	    float power = cue.getPower();
	
	    float markerY = barY + barHeight -
	                    (power / 100.0f) * barHeight;
	
	    sf::RectangleShape marker(
	        sf::Vector2f(barWidth + 14.0f, 5.0f)
	    );
	
	    marker.setPosition(barX - 7.0f, markerY - 2.5f);
	    marker.setFillColor(sf::Color::White);
	
	    target.draw(marker);
	
	    // Menampilkan persentase power
	    std::stringstream ss;
	    ss << static_cast<int>(power) << "%";
	
	    sf::Text powerText;
	    powerText.setFont(font);
	    powerText.setString(ss.str());
	    powerText.setCharacterSize(20);
	    powerText.setFillColor(sf::Color::White);
	
	    sf::FloatRect textBounds = powerText.getLocalBounds();
	
	    powerText.setPosition(
	        barX + (barWidth - textBounds.width) / 2.0f
	            - textBounds.left,
	        barY + barHeight + 10.0f
	    );
	
	    target.draw(powerText);
	}
} // namespace RenderHelpers

ScreenManager::ScreenManager(Table& tbl, Cue& c, HumanController& controller)
    : table(tbl),
      cue(c),
      humanController(controller),
      currentScreen(ScreenType::GAME),
      previousScreen(ScreenType::MAIN_MENU),
      mousePosition(0, 0),
	  powerBarDragging(false),
      currentViewport(0.0f, 0.0f, 1.0f, 1.0f),
      currentMode(GameType::EIGHT_BALL),
      fontsLoaded(false) {

    for (int i = 0; i < 16; ++i) {
        const std::string name = "ball_" + std::string(i < 10 ? "0" : "") + std::to_string(i) + ".png";
        if (!ballTextures[i].loadFromFile("assets/balls/" + name)) {
            throw std::runtime_error("Gagal memuat sprite bola: " + name);
        }
        ballTextures[i].setSmooth(true);
        // Bilinear tanpa mipmap menjaga angka tetap tajam pada diameter gameplay.
    }

    // Jalur pencarian aset font
    const std::vector<std::string> fontSearchPaths = {
        "assets/fonts/",
        "../assets/fonts/",
        "../../assets/fonts/"
    };

    for (const auto& path : fontSearchPaths) {
        if (fontBold.loadFromFile(path + "SourceSans3-Bold.ttf")) {
            if (!fontRegular.loadFromFile(path + "SourceSans3-Regular.ttf")) {
                fontRegular = fontBold;
            }
            fontsLoaded = true;
            break;
        }
    }

    if (!fontsLoaded) {
        throw std::runtime_error("ScreenManager: gagal memuat aset font.");
    }
}

void ScreenManager::setScreen(ScreenType screen) {
    previousScreen = currentScreen;
    currentScreen = screen;
}

ScreenType ScreenManager::getCurrentScreen() const {
    return currentScreen;
}

void ScreenManager::handleEvent(const sf::Event& event, const sf::Vector2f& logicalMousePosition) {
    // Menyimpan posisi mouse dalam koordinat logis game
    mousePosition = sf::Vector2i(
        static_cast<int>(logicalMousePosition.x),
        static_cast<int>(logicalMousePosition.y)
    );

    // Mengganti mode permainan
    if (event.type == sf::Event::KeyPressed) {
        if (event.key.code == sf::Keyboard::Num8) {
            currentMode = GameType::EIGHT_BALL;
            table.initialize(GameType::EIGHT_BALL);

            cue.setPower(0.0f);
            humanController.cancelPendingInput();
        }
        else if (event.key.code == sf::Keyboard::Num9) {
            currentMode = GameType::NINE_BALL;
            table.initialize(GameType::NINE_BALL);

            cue.setPower(0.0f);
            humanController.cancelPendingInput();
        }
    }
    
    // Input permainan diteruskan ke Human
    if (currentScreen == ScreenType::GAME) {
        humanController.handleEvent(event, logicalMousePosition);
    }
}

void ScreenManager::update(float deltaTime) {
    // Membatasi delta time agar gerakan tetap stabil
    if (deltaTime > 0.05f) {
        deltaTime = 0.05f;
    }

    std::vector<Ball>& balls = table.getBalls();

    const float left = TableGeometry::PLAYING_AREA_X;
    const float right = left + TableGeometry::PLAYING_AREA_WIDTH;
    const float top = TableGeometry::PLAYING_AREA_Y;
    const float bottom = top + TableGeometry::PLAYING_AREA_HEIGHT;

    // 1. Memperbarui posisi dan kecepatan setiap bola
    for (auto& ball : balls) {
        if (ball.isPocketed()) {
            continue;
        }

        ball.updatePosition(deltaTime);
        sf::Vector2f velocity = ball.getVelocity();

        // Gesekan agar bola melambat secara bertahap
        const float friction = std::pow(0.985f, deltaTime * 60.0f);
        velocity *= friction;

        // Menghentikan bola ketika kecepatannya sangat kecil
        float speedSquared =
            velocity.x * velocity.x +
            velocity.y * velocity.y;

        if (speedSquared < 64.0f) {
            velocity = sf::Vector2f(0.0f, 0.0f);
        }

        ball.setVelocity(velocity);

        // 2. Pantulan pada bantalan meja
        sf::Vector2f position = ball.getPosition();
        const float radius = ball.getRadius();

        if (position.x - radius < left) {
            position.x = left + radius;
            velocity.x = std::abs(velocity.x) * 0.85f;
        }
        else if (position.x + radius > right) {
            position.x = right - radius;
            velocity.x = -std::abs(velocity.x) * 0.85f;
        }

        if (position.y - radius < top) {
            position.y = top + radius;
            velocity.y = std::abs(velocity.y) * 0.85f;
        }
        else if (position.y + radius > bottom) {
            position.y = bottom - radius;
            velocity.y = -std::abs(velocity.y) * 0.85f;
        }

        ball.setPosition(position);
        ball.setVelocity(velocity);

        // 3. Memeriksa apakah bola masuk pocket
        for (const auto& pocket : table.getPockets()) {

            float dx = position.x - pocket.centerPosition.x;
            float dy = position.y - pocket.centerPosition.y;
            float distanceSquared = dx * dx + dy * dy;

            if (distanceSquared <
                pocket.captureRadius * pocket.captureRadius) {

                ball.setPocketed(true);
                ball.stop();
                break;
            }
        }
    }

    // 4. Memeriksa tabrakan antarbola
    for (std::size_t i = 0; i < balls.size(); i++) {

        Ball& ballA = balls[i];

        if (ballA.isPocketed()) {
            continue;
        }

        for (std::size_t j = i + 1; j < balls.size(); j++) {

            Ball& ballB = balls[j];

            if (ballB.isPocketed()) {
                continue;
            }

            sf::Vector2f posA = ballA.getPosition();
            sf::Vector2f posB = ballB.getPosition();
            sf::Vector2f difference = posB - posA;

            float distanceSquared =
                difference.x * difference.x +
                difference.y * difference.y;

            float minDistance = ballA.getRadius() + ballB.getRadius();

            if (distanceSquared >= minDistance * minDistance) {
                continue;
            }

            float distance = std::sqrt(distanceSquared);

            if (distance < 0.0001f) {
                continue;
            }

            // Arah normal tabrakan
            sf::Vector2f normal = difference / distance;

            // Memisahkan bola yang saling bertumpuk
            float overlap = minDistance - distance;

            posA -= normal * (overlap * 0.5f);
            posB += normal * (overlap * 0.5f);

            ballA.setPosition(posA);
            ballB.setPosition(posB);

            // Menghitung kecepatan relatif
            sf::Vector2f relativeVelocity =
                ballB.getVelocity() - ballA.getVelocity();

            float velocityAlongNormal =
                relativeVelocity.x * normal.x +
                relativeVelocity.y * normal.y;

            if (velocityAlongNormal > 0.0f) {
                continue;
            }

            // Impuls tabrakan
            const float restitution = 0.95f;

            float impulseStrength =
                -(1.0f + restitution) *
                velocityAlongNormal / 2.0f;

            sf::Vector2f impulse =
                normal * impulseStrength;

            ballA.setVelocity(
                ballA.getVelocity() - impulse
            );

            ballB.setVelocity(
                ballB.getVelocity() + impulse
            );
        }
    }
}

void ScreenManager::render(sf::RenderTarget& target) {
    // Terapkan view 1280x720 dengan letterbox viewport
    sf::View view(sf::FloatRect(0.0f, 0.0f, 1280.0f, 720.0f));
    view.setViewport(currentViewport);
    target.setView(view);

    // Render komponen arena biliar Modern Pool Club
    RenderHelpers::drawTableFrame(target);
    RenderHelpers::drawFeltSurface(target);
    RenderHelpers::drawTableMarkings(target);
    RenderHelpers::drawDiamonds(target);
    RenderHelpers::drawPockets(target, table.getPockets());
    RenderHelpers::drawBalls(target, table.getBalls(), ballTextures);
    RenderHelpers::drawAimGuideline(target, table, cue);
    RenderHelpers::drawCueStick(target, table, cue);
    RenderHelpers::drawHeaderHUD(target, currentMode, fontBold, fontRegular);
    
    // Render power bar
    RenderHelpers::drawPowerBar(target, cue, fontRegular);
}

void ScreenManager::setViewport(const sf::FloatRect& viewport) {
    currentViewport = viewport;
}

// Halaman selain arena belum diimplementasikan pada tahap ini.
