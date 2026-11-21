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

    }

    void drawQuad(sf::RenderTarget& target, sf::Vector2f a, sf::Vector2f b,
                  sf::Vector2f c, sf::Vector2f d, sf::Color color) {
        sf::ConvexShape quad(4);
        quad.setPoint(0, a); quad.setPoint(1, b);
        quad.setPoint(2, c); quad.setPoint(3, d);
        quad.setFillColor(color);
        target.draw(quad);
    }

    void drawCushions(sf::RenderTarget& target, const Table& table) {
        for (const auto& edge : table.getCushions()) {
            const auto offset = -edge.inward * 6.0f;
            const bool lit = edge.inward.x > 0 || edge.inward.y > 0;
            drawQuad(target, edge.start, edge.end, edge.end + offset, edge.start + offset,
                     lit ? COLOR_CUSHION_TOP : COLOR_CUSHION_BOTTOM);
        }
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

    constexpr float POCKET_ANIMATION_TIME = 0.24f;

    void drawPockets(sf::RenderTarget& target, const std::vector<PocketData>& pockets) {
        for (const auto& p : pockets) {
            const auto depth = p.outward * TableGeometry::JAW_DEPTH;
            const auto a = p.mouthA + depth;
            const auto b = p.mouthB + depth;
            const auto halfSpan = (p.mouthB - p.mouthA) * 0.5f;
            sf::CircleShape hole(1.0f, 40);
            hole.setOrigin(1.0f, 1.0f);
            hole.setScale(std::sqrt(TableGeometry::dot(halfSpan, halfSpan)), 19.0f);
            hole.setRotation(std::atan2(halfSpan.y, halfSpan.x) * 180.0f / 3.14159265f);
            hole.setPosition(p.centerPosition);
            hole.setFillColor(COLOR_POCKET_HOLE);
            target.draw(hole);
            drawQuad(target, p.mouthA, p.mouthB, b, a, COLOR_POCKET_HOLE);
            const auto lip = p.outward * 5.0f;
            drawQuad(target, p.mouthA, p.mouthB, p.mouthB + lip, p.mouthA + lip, COLOR_POCKET_PLATE);
            drawThickLine(target, p.mouthA, p.mouthB, 1.0f, sf::Color(74, 99, 77));
        }
    }

    void drawBallSprite(sf::RenderTarget& target, const sf::Texture& texture, sf::Vector2f center,
                        float diameter, sf::Color color = sf::Color::White) {
        sf::Sprite sprite(texture);
        sprite.setOrigin(64.0f, 64.0f);
        const float scale = diameter / 112.0f;
        sprite.setScale(scale, scale);
        sprite.setPosition(center);
        sprite.setColor(color);
        target.draw(sprite);
    }

    void drawBalls(sf::RenderTarget& target, const std::vector<Ball>& balls,
                   const std::array<sf::Texture, 16>& textures) {
        for (const auto& ball : balls) {
            if (ball.isPocketed()) continue;
            const int number = ball.getNumber();
            if (number < 0 || number >= 16) continue;

            drawBallSprite(target, textures[number], ball.getPosition(), ball.getRadius() * 2.0f);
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

    const sf::Color INK(240, 232, 215);
    const sf::Color MUTED(168, 191, 182);
    const sf::Color ICE(118, 203, 229);
    const sf::Color PANEL(18, 31, 26);

    void fillRect(sf::RenderTarget& target, sf::FloatRect rect, sf::Color color) {
        sf::RectangleShape shape({rect.width, rect.height});
        shape.setPosition(rect.left, rect.top);
        shape.setFillColor(color);
        target.draw(shape);
    }

    void label(sf::RenderTarget& target, const sf::Font& font, const sf::String& value,
               unsigned size, float x, float y, sf::Color color = INK, bool centered = false,
               float maxWidth = 0.0f) {
        sf::Text text(value, font, size);
        auto bounds = text.getLocalBounds();
        while (maxWidth > 0 && bounds.width > maxWidth && size > 12) {
            text.setCharacterSize(--size);
            bounds = text.getLocalBounds();
        }
        if (centered) text.setOrigin(bounds.left + bounds.width * 0.5f, 0);
        text.setPosition(x, y);
        text.setFillColor(color);
        target.draw(text);
    }

    const char* modeName(GameType mode) {
        return mode == GameType::EIGHT_BALL ? "8-Ball" : "9-Ball";
    }

    sf::String utf8(const std::string& value) {
        return sf::String::fromUtf8(value.begin(), value.end());
    }

    void drawHeaderHUD(sf::RenderTarget& target, const MatchSession& session,
                       const sf::Font& bold, const sf::Font& regular,
                       const std::array<sf::Texture, 16>& textures) {
        const auto& table = session.getTable();
        const auto& config = session.getConfig();
        const bool eight = config.gameType == GameType::EIGHT_BALL;
        for (int index = 0; index < 2; ++index) {
            const float x = index == 0 ? 208.0f : 762.0f;
            const auto& player = session.getPlayer(index);
            const bool active = index == session.getActivePlayerIndex();
            fillRect(target, {x, 14, 310, 83}, PANEL);
            fillRect(target, {x, 14, 310, 2}, active ? ICE : sf::Color(75, 100, 87));
            label(target, bold, utf8(player.getName()), 23, x + 14, 20, INK, false, 221);
            if (active) label(target, regular, "Giliran", 16, x + 250, 26, ICE);
            if (!eight) {
                label(target, regular, "Bola masuk: " + std::to_string(player.getPocketedCount()),
                      17, x + 14, 57, MUTED);
                continue;
            }
            const auto group = player.getBallGroup();
            if (group == BallGroup::NONE) {
                label(target, regular, "Belum ditentukan", 17, x + 14, 56, MUTED);
                continue;
            }
            const bool solid = group == BallGroup::SOLID;
            label(target, regular, solid ? "Polos" : "Garis", 16, x + 14, 57, MUTED);
            const int first = solid ? 1 : 9;
            for (int num = first; num < first + 7; ++num) {
                const auto* ball = table.getBall(num);
                if (ball && !ball->isPocketed()) {
                    drawBallSprite(target, textures[num], {x + 75 + 29.0f * (num-first), 70}, 23);
                }
            }
        }
        label(target, bold, modeName(config.gameType), 22, 640, 14, INK, true);
        if (!eight) {
            for (int num = 1; num <= 9; ++num) {
                const auto* ball = table.getBall(num);
                if (ball && !ball->isPocketed()) {
                    label(target, regular, "Target", 15, 604, 46, MUTED, true);
                    drawBallSprite(target, textures[num], {640, 58}, 27);
                    break;
                }
            }
        } else {
            label(target, regular, "YouKnowBall", 16, 640, 49, MUTED, true);
        }
        const std::string time = config.unlimitedTime ? "Tanpa batas" :
            "Batas: " + std::to_string(config.timeLimitSeconds) + " detik";
        label(target, regular, time, 14, 640, 77, MUTED, true);
    }

    void drawPocketTray(sf::RenderTarget& target, const MatchSession& session, const sf::Font& font,
                        const std::array<sf::Texture, 16>& textures) {
        fillRect(target, {35, 151, 50, 457}, sf::Color(65, 36, 21));
        fillRect(target, {39, 178, 42, 426}, sf::Color(11, 15, 13));
        label(target, font, "Masuk", 14, 60, 152, INK, true);
        int count = 0;
        const int last = session.getConfig().gameType == GameType::EIGHT_BALL ? 15 : 9;
        for (int num = 1; num <= last; ++num) {
            const auto* ball = session.getTable().getBall(num);
            if (ball && ball->isPocketed()) {
                drawBallSprite(target, textures[num], {60, 198 + 27.0f * count++}, 23);
            }
        }
        if (count == 0) fillRect(target, {53, 196, 14, 2}, sf::Color(112, 138, 126));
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
        if (event.type == sf::Event::KeyPressed &&
            (event.key.code == sf::Keyboard::Num8 || event.key.code == sf::Keyboard::Num9 ||
             event.key.code == sf::Keyboard::R)) {
            pocketAnimations.clear();
        }
        matchSession.handleInputEvent(event, logicalMousePosition);
    }
}

void ScreenManager::update(float deltaTime) {
    if (currentScreen == ScreenType::GAME) {
        for (auto& animation : pocketAnimations) animation.elapsed += deltaTime;
        pocketAnimations.erase(std::remove_if(pocketAnimations.begin(), pocketAnimations.end(),
            [](const PocketAnimation& animation) {
                return animation.elapsed >= RenderHelpers::POCKET_ANIMATION_TIME;
            }), pocketAnimations.end());
        matchSession.update(deltaTime);
        for (const auto& entry : matchSession.takePocketEntries()) {
            pocketAnimations.push_back({entry, 0.0f});
        }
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
    RenderHelpers::drawCushions(target, matchSession.getTable());
    for (const auto& animation : pocketAnimations) {
        const auto& entry = animation.entry;
        if (entry.ballNumber < 0 || entry.ballNumber >= 16) continue;
        const float t = animation.elapsed / RenderHelpers::POCKET_ANIMATION_TIME;
        const auto& pocket = matchSession.getTable().getPockets().at(entry.pocketID);
        // Lanjutkan arah masuk, tidak menarik bola dari atas kain meja.
        const auto travel = entry.direction * 7.0f + pocket.outward * 10.0f;
        const auto shade = static_cast<sf::Uint8>(255.0f - 108.0f * t);
        const auto alpha = static_cast<sf::Uint8>(255.0f * (1.0f - t * t));
        RenderHelpers::drawBallSprite(target, ballTextures[entry.ballNumber], entry.position + travel * t,
            TableGeometry::BALL_DIAMETER * (1.0f - 0.62f * t), sf::Color(shade, shade, shade, alpha));
    }
    RenderHelpers::drawBalls(target, matchSession.getTable().getBalls(), ballTextures);

    if (matchSession.getState() == MatchState::AIMING ||
        matchSession.getState() == MatchState::POWER_SETTING) {
        RenderHelpers::drawAimGuideline(target, matchSession.getTable(), matchSession.getCue());
        RenderHelpers::drawCueStick(target, matchSession.getTable(), matchSession.getCue());
    }

    RenderHelpers::drawHeaderHUD(target, matchSession, fontBold, fontRegular, ballTextures);
    RenderHelpers::drawPocketTray(target, matchSession, fontBold, ballTextures);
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
