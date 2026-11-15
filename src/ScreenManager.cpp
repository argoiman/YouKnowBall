/*
Program: YouKnowBall
Deskripsi: Implementasi visual rendering meja, bola, prediksi ganda putih proporsional, power gauge 15 bar, dan HUD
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

namespace RenderHelpers {

    // Palet warna resmi Modern Pool Club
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

    void drawThickLine(sf::RenderTarget& target, const sf::Vector2f& p1, const sf::Vector2f& p2,
                       float thickness, const sf::Color& color) {
        sf::Vector2f diff = p2 - p1;
        float length = std::sqrt(diff.x * diff.x + diff.y * diff.y);
        if (length < 0.001f) {
            return;
        }

        float angleDeg = std::atan2(diff.y, diff.x) * 180.0f / 3.14159265f;
        sf::RectangleShape line(sf::Vector2f(length, thickness));
        line.setOrigin(0.0f, thickness * 0.5f);
        line.setPosition(p1);
        line.setRotation(angleDeg);
        line.setFillColor(color);
        target.draw(line);
    }

    void drawTableFrame(sf::RenderTarget& target) {
        sf::RectangleShape outerFrame(sf::Vector2f(
            TableGeometry::PLAYING_AREA_WIDTH + 2.0f * (TableGeometry::RAIL_THICKNESS + 8.0f),
            TableGeometry::PLAYING_AREA_HEIGHT + 2.0f * (TableGeometry::RAIL_THICKNESS + 8.0f)
        ));
        outerFrame.setPosition(
            TableGeometry::PLAYING_AREA_X - TableGeometry::RAIL_THICKNESS - 8.0f,
            TableGeometry::PLAYING_AREA_Y - TableGeometry::RAIL_THICKNESS - 8.0f
        );
        outerFrame.setFillColor(COLOR_WOOD_OUTER);
        target.draw(outerFrame);

        sf::RectangleShape woodRail(sf::Vector2f(1028.0f, 548.0f));
        woodRail.setPosition(126.0f, 106.0f);
        woodRail.setFillColor(COLOR_WOOD_RAIL);
        woodRail.setOutlineThickness(1.0f);
        woodRail.setOutlineColor(COLOR_WOOD_INNER);
        target.draw(woodRail);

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
        sf::RectangleShape felt(sf::Vector2f(TableGeometry::PLAYING_AREA_WIDTH, TableGeometry::PLAYING_AREA_HEIGHT));
        felt.setPosition(TableGeometry::PLAYING_AREA_X, TableGeometry::PLAYING_AREA_Y);
        felt.setFillColor(COLOR_FELT);
        target.draw(felt);
    }

    void drawTableMarkings(sf::RenderTarget& target) {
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

        sf::CircleShape headSpot(3.0f);
        headSpot.setOrigin(3.0f, 3.0f);
        headSpot.setPosition(TableGeometry::HEAD_SPOT_X, TableGeometry::HEAD_SPOT_Y);
        headSpot.setFillColor(COLOR_SPOT);
        target.draw(headSpot);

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

        const float longXs[] = { 280.0f, 400.0f, 520.0f, 760.0f, 880.0f, 1000.0f };
        for (float px : longXs) {
            drawDiamond(px, 117.0f);
            drawDiamond(px, 643.0f);
        }

        const float shortYs[] = { 260.0f, 380.0f, 500.0f };
        for (float py : shortYs) {
            drawDiamond(137.0f, py);
            drawDiamond(1143.0f, py);
        }
    }

    void drawPockets(sf::RenderTarget& target, const std::vector<PocketData>& pockets) {
        for (const auto& p : pockets) {
            sf::CircleShape plate(p.captureRadius + 2.0f);
            plate.setOrigin(p.captureRadius + 2.0f, p.captureRadius + 2.0f);
            plate.setPosition(p.centerPosition);
            plate.setFillColor(COLOR_POCKET_PLATE);
            target.draw(plate);

            sf::CircleShape hole(p.captureRadius - 1.0f);
            hole.setOrigin(p.captureRadius - 1.0f, p.captureRadius - 1.0f);
            hole.setPosition(p.centerPosition);
            hole.setFillColor(COLOR_POCKET_HOLE);
            target.draw(hole);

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

        std::vector<sf::Vector2f> pts = cue.predictTrajectory(table);
        if (pts.size() < 2) {
            return;
        }

        const sf::Vector2f startCenter = pts[0];
        const sf::Vector2f ghostCenter = pts[1];
        const float ballR = cueBall->getRadius();

        // Garis bidik putus-putus putih dari bola putih ke ghost ball
        sf::Vector2f delta = ghostCenter - startCenter;
        float totalDist = std::sqrt(delta.x * delta.x + delta.y * delta.y);
        if (totalDist > ballR + 4.0f) {
            sf::Vector2f dir = delta / totalDist;
            float currentDist = ballR + 4.0f;
            const float dashLen = 9.0f;
            const float gapLen = 6.0f;

            while (currentDist < totalDist) {
                float d2 = std::min(currentDist + dashLen, totalDist);
                sf::Vector2f p1 = startCenter + dir * currentDist;
                sf::Vector2f p2 = startCenter + dir * d2;
                drawThickLine(target, p1, p2, 2.0f, sf::Color(255, 255, 255, 205));
                currentDist += (dashLen + gapLen);
            }
        }

        // Retikel ghost ball putih di titik tumbukan pertama bola putih
        sf::CircleShape ghostBall(ballR);
        ghostBall.setOrigin(ballR, ballR);
        ghostBall.setPosition(ghostCenter);
        ghostBall.setFillColor(sf::Color(255, 255, 255, 25));
        ghostBall.setOutlineThickness(1.5f);
        ghostBall.setOutlineColor(sf::Color(255, 255, 255, 190));
        target.draw(ghostBall);

        drawThickLine(target,
                      sf::Vector2f(ghostCenter.x - 3.5f, ghostCenter.y),
                      sf::Vector2f(ghostCenter.x + 3.5f, ghostCenter.y),
                      1.5f, sf::Color(255, 255, 255, 190));
        drawThickLine(target,
                      sf::Vector2f(ghostCenter.x, ghostCenter.y - 3.5f),
                      sf::Vector2f(ghostCenter.x, ghostCenter.y + 3.5f),
                      1.5f, sf::Color(255, 255, 255, 190));

        // Garis prediksi kedua (arah gerak bola tertubruk): putih proporsional (1.8 px)
        if (pts.size() >= 4) {
            drawThickLine(target, pts[2], pts[3], 1.8f, sf::Color(255, 255, 255, 220));

            sf::CircleShape targetTip(2.4f);
            targetTip.setOrigin(2.4f, 2.4f);
            targetTip.setPosition(pts[3]);
            targetTip.setFillColor(sf::Color(255, 255, 255, 220));
            target.draw(targetTip);
        }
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

        drawTaperedSegment(0.0f, 8.0f, 2.5f, 2.7f, sf::Color(75, 185, 235));
        drawTaperedSegment(8.0f, 175.0f, 2.7f, 3.6f, sf::Color(225, 205, 175));
        drawTaperedSegment(175.0f, 181.0f, 3.6f, 3.7f, sf::Color(190, 190, 195));
        drawTaperedSegment(181.0f, 268.0f, 3.7f, 4.8f, sf::Color(45, 30, 24));
        drawTaperedSegment(268.0f, 274.0f, 4.8f, 4.8f, sf::Color(20, 20, 20));
    }

    void drawHeaderHUD(sf::RenderTarget& target, const MatchSession& session,
                       const sf::Font& fontBold, const sf::Font& fontRegular) {
        sf::RectangleShape bar(sf::Vector2f(960.0f, 56.0f));
        bar.setPosition(160.0f, 42.0f);
        bar.setFillColor(sf::Color(16, 23, 20, 235));
        bar.setOutlineThickness(1.0f);
        bar.setOutlineColor(sf::Color(42, 58, 50));
        target.draw(bar);

        sf::Text title;
        title.setFont(fontBold);
        title.setString("YouKnowBall");
        title.setCharacterSize(22);
        title.setFillColor(sf::Color(240, 232, 215));
        title.setPosition(185.0f, 54.0f);
        target.draw(title);

        sf::RectangleShape badge(sf::Vector2f(86.0f, 30.0f));
        badge.setPosition(345.0f, 55.0f);
        badge.setFillColor(sf::Color(18, 32, 38));
        badge.setOutlineThickness(1.5f);
        badge.setOutlineColor(sf::Color(118, 203, 229));
        target.draw(badge);

        GameType mode = session.getConfig().gameType;
        sf::Text badgeText;
        badgeText.setFont(fontBold);
        badgeText.setCharacterSize(13);
        badgeText.setString(mode == GameType::EIGHT_BALL ? "8-BALL" : "9-BALL");
        badgeText.setFillColor(sf::Color(118, 203, 229));

        sf::FloatRect bBounds = badgeText.getLocalBounds();
        badgeText.setOrigin(bBounds.left + bBounds.width * 0.5f, bBounds.top + bBounds.height * 0.5f);
        badgeText.setPosition(388.0f, 70.0f);
        target.draw(badgeText);

        // Indikator mode responsif di pojok kanan atas HUD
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

    void drawPowerBar(sf::RenderTarget& target, const Cue& cue, const sf::Font& fontBold) {
        const float barX = 1170.0f;
        const float barY = 245.0f;
        const float barWidth = 36.0f;
        const float barHeight = 270.0f;

        sf::Text pwrTitle;
        pwrTitle.setFont(fontBold);
        pwrTitle.setString("PWR");
        pwrTitle.setCharacterSize(14);
        pwrTitle.setFillColor(sf::Color(212, 168, 79));
        sf::FloatRect pBounds = pwrTitle.getLocalBounds();
        pwrTitle.setPosition(
            barX + (barWidth - pBounds.width) * 0.5f - pBounds.left,
            barY - 24.0f
        );
        target.draw(pwrTitle);

        const int segments = 15;
        const float gap = 3.0f;
        const float segmentHeight = (barHeight - gap * (segments - 1)) / static_cast<float>(segments);

        float power = cue.getPower();
        int activeBars = static_cast<int>(std::ceil((power / 100.0f) * segments));
        if (power <= 0.0f) {
            activeBars = 0;
        }

        for (int i = 0; i < segments; ++i) {
            sf::Color baseColor;
            if (i < 5) {
                baseColor = sf::Color(46, 204, 113);     // Hijau (1-5)
            } else if (i < 10) {
                baseColor = sf::Color(241, 196, 15);     // Kuning (6-10)
            } else if (i < 13) {
                baseColor = sf::Color(230, 126, 34);     // Oranye (11-13)
            } else {
                baseColor = sf::Color(231, 76, 60);      // Merah (14-15)
            }

            bool isLit = (i < activeBars);
            if (!isLit) {
                baseColor.r = static_cast<sf::Uint8>(baseColor.r * 0.25f);
                baseColor.g = static_cast<sf::Uint8>(baseColor.g * 0.25f);
                baseColor.b = static_cast<sf::Uint8>(baseColor.b * 0.25f);
                baseColor.a = 200;
            }

            sf::RectangleShape segment(sf::Vector2f(barWidth, segmentHeight));
            float segY = barY + barHeight - static_cast<float>(i + 1) * segmentHeight - static_cast<float>(i) * gap;
            segment.setPosition(barX, segY);
            segment.setFillColor(baseColor);
            segment.setOutlineThickness(1.0f);
            segment.setOutlineColor(isLit ? sf::Color(255, 255, 255, 160) : sf::Color(35, 48, 42));
            target.draw(segment);
        }

        std::ostringstream ss;
        ss << static_cast<int>(std::round(power)) << "%";

        sf::Text powerText;
        powerText.setFont(fontBold);
        powerText.setString(ss.str());
        powerText.setCharacterSize(16);
        powerText.setFillColor(sf::Color(240, 232, 215));

        sf::FloatRect textBounds = powerText.getLocalBounds();
        powerText.setPosition(
            barX + (barWidth - textBounds.width) * 0.5f - textBounds.left,
            barY + barHeight + 10.0f
        );
        target.draw(powerText);
    }

} // namespace RenderHelpers

ScreenManager::ScreenManager(MatchSession& session)
    : matchSession(session),
      currentScreen(ScreenType::GAME),
      previousScreen(ScreenType::MAIN_MENU),
      mousePosition(0, 0),
      currentViewport(0.0f, 0.0f, 1.0f, 1.0f),
      fontsLoaded(false) {

    const std::vector<std::string> assetRoots = {
        "assets/",
        "../assets/",
        "../../assets/"
    };

    for (int i = 0; i < 16; ++i) {
        const std::string name = "ball_" + std::string(i < 10 ? "0" : "") + std::to_string(i) + ".png";
        bool loaded = false;
        for (const auto& root : assetRoots) {
            if (ballTextures[i].loadFromFile(root + "balls/" + name)) {
                loaded = true;
                break;
            }
        }
        if (!loaded) {
            throw std::runtime_error("Gagal memuat sprite bola: " + name);
        }
        ballTextures[i].setSmooth(true);
    }

    for (const auto& root : assetRoots) {
        if (fontBold.loadFromFile(root + "fonts/SourceSans3-Bold.ttf")) {
            if (!fontRegular.loadFromFile(root + "fonts/SourceSans3-Regular.ttf")) {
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
    mousePosition = sf::Vector2i(
        static_cast<int>(logicalMousePosition.x),
        static_cast<int>(logicalMousePosition.y)
    );

    if (currentScreen == ScreenType::GAME) {
        matchSession.handleInputEvent(event, logicalMousePosition);
    }
}

void ScreenManager::update(float deltaTime) {
    if (currentScreen == ScreenType::GAME) {
        matchSession.update(deltaTime);
    }
}

void ScreenManager::render(sf::RenderTarget& target) {
    sf::View view(sf::FloatRect(0.0f, 0.0f, 1280.0f, 720.0f));
    view.setViewport(currentViewport);
    target.setView(view);

    RenderHelpers::drawTableFrame(target);
    RenderHelpers::drawFeltSurface(target);
    RenderHelpers::drawTableMarkings(target);
    RenderHelpers::drawDiamonds(target);
    RenderHelpers::drawPockets(target, matchSession.getTable().getPockets());
    RenderHelpers::drawBalls(target, matchSession.getTable().getBalls(), ballTextures);

    if (matchSession.getState() == MatchState::AIMING ||
        matchSession.getState() == MatchState::POWER_SETTING) {
        RenderHelpers::drawAimGuideline(target, matchSession.getTable(), matchSession.getCue());
        RenderHelpers::drawCueStick(target, matchSession.getTable(), matchSession.getCue());
    }

    RenderHelpers::drawHeaderHUD(target, matchSession, fontBold, fontRegular);
    RenderHelpers::drawPowerBar(target, matchSession.getCue(), fontBold);
}

void ScreenManager::setViewport(const sf::FloatRect& viewport) {
    currentViewport = viewport;
}

void ScreenManager::openMatchSetup() {
    setScreen(ScreenType::MATCH_SETUP);
}

void ScreenManager::openSettings() {
    setScreen(ScreenType::SETTINGS);
}

void ScreenManager::openHistory() {
    setScreen(ScreenType::HISTORY);
}

void ScreenManager::openHowToPlay() {
    setScreen(ScreenType::HOW_TO_PLAY);
}
