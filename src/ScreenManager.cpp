/*
Program: YouKnowBall
Deskripsi: Implementasi visual rendering meja, bola, prediksi ganda, power gauge 15 bar, HUD, dan status pertandingan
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
        quad.setPoint(0, a);
        quad.setPoint(1, b);
        quad.setPoint(2, c);
        quad.setPoint(3, d);
        quad.setFillColor(color);
        target.draw(quad);
    }

    void drawCushions(sf::RenderTarget& target, const Table& table) {
        for (const auto& edge : table.getCushions()) {
            const auto offset = -edge.inward * 6.0f;
            const bool lit = edge.inward.x > 0 || edge.inward.y > 0;
            const auto face = lit ? COLOR_CUSHION_TOP : COLOR_CUSHION_BOTTOM;
            const sf::Color shoulder = lit ? sf::Color(39, 105, 74) : sf::Color(29, 87, 61);
            const sf::Vertex strip[] = {
                {edge.start, face}, {edge.start + offset, shoulder},
                {edge.end, face}, {edge.end + offset, shoulder}
            };
            target.draw(strip, 4, sf::TriangleStrip);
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

#if defined(YKB_DEBUG) && defined(YKB_TEST_POCKET_MS)
    constexpr float POCKET_ANIMATION_TIME = YKB_TEST_POCKET_MS / 1000.0f;
#else
    constexpr float POCKET_ANIMATION_TIME = 0.20f;
#endif

    void drawPockets(sf::RenderTarget& target, const std::vector<PocketData>& pockets) {
        for (const auto& p : pockets) {
            const auto depth = p.outward * TableGeometry::JAW_DEPTH;
            const auto a = p.mouthA + depth;
            const auto b = p.mouthB + depth;
            const auto halfSpan = (p.mouthB - p.mouthA) * 0.5f;
            constexpr int segments = 40;
            sf::Vertex well[segments + 2];
            well[0] = {p.centerPosition + p.outward * 3.0f, sf::Color(3, 6, 5)};
            for (int i = 0; i <= segments; ++i) {
                const float angle = 6.2831853f * i / segments;
                well[i + 1] = {p.centerPosition + halfSpan * std::cos(angle) + depth * std::sin(angle),
                               COLOR_POCKET_PLATE};
            }
            target.draw(well, segments + 2, sf::TriangleFan);
            const sf::Vertex throat[] = {
                {p.mouthA, sf::Color(29, 43, 35)}, {a, COLOR_POCKET_HOLE},
                {p.mouthB, sf::Color(29, 43, 35)}, {b, COLOR_POCKET_HOLE}
            };
            target.draw(throat, 4, sf::TriangleStrip);
        }
    }

    void drawPocketLips(sf::RenderTarget& target, const std::vector<PocketData>& pockets) {
        for (const auto& p : pockets) {
            const auto inner = p.outward * 2.5f;
            drawQuad(target, p.mouthA, p.mouthB, p.mouthB + inner, p.mouthA + inner, sf::Color(36, 62, 48));
            drawThickLine(target, p.mouthA, p.mouthB, 1.0f, sf::Color(73, 104, 84));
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
    const sf::Color CONTROL(29, 49, 40);
    const sf::Color CONTROL_EDGE(107, 137, 124);
    constexpr int LOCAL = 0, BOT = 1, NAME1 = 2, NAME2 = 3;
    constexpr int FIRST_TIMER = 4, BACK = 8, START = 9;
    constexpr int TIME_OPTIONS[] = {0, 15, 30, 60};
    const sf::FloatRect MODE_BUTTONS[] = {{148, 316, 368, 68}, {148, 401, 368, 68}};
    const sf::FloatRect SETUP_CONTROLS[] = {
        {148, 186, 241, 52}, {403, 186, 250, 52},
        {148, 300, 241, 49}, {403, 300, 250, 49},
        {148, 410, 139, 48}, {298, 410, 112, 48},
        {421, 410, 112, 48}, {544, 410, 109, 48},
        {148, 592, 160, 50}, {433, 592, 220, 50}
    };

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

    std::string trimmedName(const sf::String& value) {
        auto space = [](sf::Uint32 c) {
            return c == 32 || c == 0xA0 || (c >= 0x2000 && c <= 0x200A) || c == 0x202F || c == 0x3000;
        };
        std::size_t first = 0, last = value.getSize();
        while (first < last && space(value[first])) ++first;
        while (last > first && space(value[last - 1])) --last;
        const auto encoded = value.substring(first, last - first).toUtf8();
        return std::string(encoded.begin(), encoded.end());
    }

    void control(sf::RenderTarget& target, const sf::Font& font, sf::FloatRect rect,
                 const sf::String& title, sf::Vector2i mouse, bool focused, bool pressed,
                 bool selected = false, bool primary = false, bool enabled = true,
                 bool alignLeft = false, bool placeholder = false) {
        const bool hovered = enabled && rect.contains(float(mouse.x), float(mouse.y));
        const auto edge = focused || selected ? ICE : CONTROL_EDGE;
        fillRect(target, rect, edge);
        const float border = focused ? 3.0f : 1.0f;
        rect.left += border;
        rect.top += border;
        rect.width -= 2 * border;
        rect.height -= 2 * border;
        sf::Color interior = CONTROL;
        if (!enabled) interior = PANEL;
        else if (primary) interior = pressed ? sf::Color(142, 212, 231) : hovered ? sf::Color(179, 232, 244) : ICE;
        else if (pressed) interior = sf::Color(48, 77, 66);
        else if (selected || hovered) interior = sf::Color(41, 65, 55);
        fillRect(target, rect, interior);
        const auto ink = !enabled || placeholder ? MUTED : primary ? sf::Color(16, 29, 25) : INK;
        label(target, font, title, 21, alignLeft ? rect.left + 12 : rect.left + rect.width * 0.5f,
              rect.top + (rect.height - 29.0f) * 0.5f, ink, !alignLeft, rect.width - 24);
    }

    void drawRackPreview(sf::RenderTarget& target, const Table& table, sf::Vector2f apex,
                         float scale, const std::array<sf::Texture, 16>& textures) {
        const sf::Vector2f foot{TableGeometry::FOOT_SPOT_X, TableGeometry::FOOT_SPOT_Y};
        for (const auto& ball : table.getBalls()) {
            if (ball.getNumber() == 0) continue;
            drawBallSprite(target, textures[ball.getNumber()], apex + (ball.getPosition() - foot) * scale,
                           ball.getRadius() * 2 * scale);
        }
    }

    void drawHeaderHUD(sf::RenderTarget& target, const MatchSession& session,
                       const sf::Font& bold, const sf::Font& regular,
                       const std::array<sf::Texture, 16>& textures) {
        const auto& table = session.getTable();
        const auto& config = session.getConfig();
        const bool eight = config.gameType == GameType::EIGHT_BALL;
        const bool finished = session.getState() == MatchState::FINISHED;

        for (int index = 0; index < 2; ++index) {
            const float x = index == 0 ? 208.0f : 762.0f;
            const auto& player = session.getPlayer(index);
            const bool active = !finished && (index == session.getActivePlayerIndex());
            const bool isWinner = finished && (index == session.getWinnerIndex());

            fillRect(target, {x, 14, 310, 83}, PANEL);
            fillRect(target, {x, 14, 310, 2},
                     isWinner ? COLOR_DIAMOND : (active ? ICE : sf::Color(75, 100, 87)));
            label(target, bold, utf8(player.getName()), 23, x + 14, 20, INK, false, 221);
            if (isWinner) {
                label(target, bold, "Menang", 16, x + 244, 26, COLOR_DIAMOND);
            } else if (active) {
                label(target, regular, "Giliran", 16, x + 250, 26, ICE);
            }

            if (!eight) continue;
            const auto group = player.getBallGroup();
            if (group == BallGroup::NONE) {
                label(target, regular, "Belum ditentukan", 17, x + 14, 56, MUTED);
                continue;
            }

            const bool solid = group == BallGroup::SOLID;
            label(target, regular, solid ? "Polos" : "Garis", 16, x + 14, 57, MUTED);
            const int first = solid ? 1 : 9;
            bool anyRemaining = false;
            for (int num = first; num < first + 7; ++num) {
                const auto* ball = table.getBall(num);
                if (ball && !ball->isPocketed()) {
                    drawBallSprite(target, textures[num], {x + 75 + 29.0f * (num - first), 70}, 23);
                    anyRemaining = true;
                }
            }
            if (!anyRemaining) {
                const auto* eightBall = table.getBall(8);
                if (eightBall && !eightBall->isPocketed()) {
                    drawBallSprite(target, textures[8], {x + 75, 70}, 23);
                }
            }
        }

        label(target, bold, modeName(config.gameType), 22, 640, 14, INK, true);
        if (!eight) {
            bool anyRemaining = false;
            for (int num = 1; num <= 9; ++num) {
                const auto* ball = table.getBall(num);
                if (ball && !ball->isPocketed()) {
                    drawBallSprite(target, textures[num], {536 + 26.0f * (num - 1), 58}, 23);
                    anyRemaining = true;
                }
            }
            if (!anyRemaining) label(target, regular, "Tidak ada bola tersisa", 16, 640, 46, MUTED, true);
        } else {
            label(target, regular, "YouKnowBall", 16, 640, 49, MUTED, true);
        }

        if (config.unlimitedTime) {
            label(target, regular, "Tanpa batas", 14, 640, 77, MUTED, true);
        } else {
            const int sec = std::max(0, static_cast<int>(std::ceil(session.getRemainingShotTime())));
            const MatchState st = session.getState();
            const bool urgent = (sec <= 5) &&
                (st == MatchState::AIMING || st == MatchState::POWER_SETTING || st == MatchState::BALL_IN_HAND);
            const sf::Color timeColor = urgent ? sf::Color(231, 76, 60) : INK;
            label(target, bold, "Waktu: " + std::to_string(sec) + " dtk", 15, 640, 76, timeColor, true);
        }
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

    void drawMatchStatusBar(sf::RenderTarget& target, const MatchSession& session,
                            const sf::Font& bold, const sf::Font& regular) {
        fillRect(target, {160, 672, 960, 36}, PANEL);
        fillRect(target, {160, 672, 960, 2}, sf::Color(75, 100, 87));

        std::string phaseTag = "Siap";
        sf::Color tagColor = ICE;
        switch (session.getState()) {
            case MatchState::AIMING:
                phaseTag = session.isBotTurn() ? "Bot Easy" : "Membidik";
                break;
            case MatchState::POWER_SETTING:
                phaseTag = "Power";
                tagColor = COLOR_DIAMOND;
                break;
            case MatchState::BALL_IN_HAND:
                phaseTag = "Ball-in-Hand";
                tagColor = sf::Color(46, 204, 113);
                break;
            case MatchState::SIMULATING:
                phaseTag = "Simulasi";
                tagColor = MUTED;
                break;
            case MatchState::PAUSED:
                phaseTag = "Jeda (Esc)";
                tagColor = COLOR_DIAMOND;
                break;
            case MatchState::FINISHED:
                phaseTag = "Selesai";
                tagColor = COLOR_DIAMOND;
                break;
            default:
                break;
        }

        label(target, bold, phaseTag, 16, 174, 680, tagColor);
        label(target, regular, utf8(session.getStatusBannerText()), 16, 290, 680, INK, false, 650.0f);
        label(target, regular,
              session.getState() == MatchState::FINISHED ? "R Rematch   M Menu" : "Esc Jeda   R Ulang",
              15, 955, 681, MUTED, false, 152.0f);
    }

    void drawBallInHandPreview(sf::RenderTarget& target, const Table& table,
                               const sf::Texture& cueTexture, sf::Vector2i mouse) {
        const sf::Vector2f pos(static_cast<float>(mouse.x), static_cast<float>(mouse.y));
        const bool valid = table.canPlaceCueBall(pos);
        drawBallSprite(target, cueTexture, pos, TableGeometry::BALL_DIAMETER,
                       valid ? sf::Color(255, 255, 255, 185) : sf::Color(235, 95, 95, 170));

        sf::CircleShape ring(TableGeometry::BALL_RADIUS + 2.0f);
        ring.setOrigin(TableGeometry::BALL_RADIUS + 2.0f, TableGeometry::BALL_RADIUS + 2.0f);
        ring.setPosition(pos);
        ring.setFillColor(sf::Color::Transparent);
        ring.setOutlineThickness(1.5f);
        ring.setOutlineColor(valid ? ICE : sf::Color(231, 76, 60));
        target.draw(ring);
    }

} // namespace RenderHelpers

ScreenManager::ScreenManager(MatchSession& session)
    : matchSession(session),
      currentScreen(ScreenType::MAIN_MENU),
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
    focusedControl = 0;
    pressedControl = -1;
    pocketAnimations.clear();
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
        if (event.type == sf::Event::KeyPressed) {
            if (event.key.code == sf::Keyboard::Escape) {
                if (matchSession.getState() == MatchState::PAUSED) {
                    matchSession.resumeMatch();
                } else if (matchSession.getState() != MatchState::FINISHED) {
                    matchSession.pauseMatch();
                }
                return;
            }
            if (event.key.code == sf::Keyboard::R) {
                matchSession.restartMatch();
                pocketAnimations.clear();
                return;
            }
            if (event.key.code == sf::Keyboard::M && matchSession.getState() == MatchState::FINISHED) {
                setScreen(ScreenType::MAIN_MENU);
                return;
            }
#ifdef YKB_DEBUG
            if (handleDebugKey(event.key.code)) return;
#endif
        }
        matchSession.handleInputEvent(event, logicalMousePosition);
    } else if (currentScreen == ScreenType::MAIN_MENU || currentScreen == ScreenType::MATCH_SETUP) {
        handleMenuEvent(event, logicalMousePosition);
    }
}

void ScreenManager::beginSetup(GameType mode) {
    setupConfig = MatchConfig();
    setupConfig.gameType = mode;
    setupConfig.timeLimitSeconds = 60;
    setupNames = {};
    setupError.clear();
    previewTable.resetBalls(mode);
    setScreen(ScreenType::MATCH_SETUP);
}

#ifdef YKB_DEBUG
bool ScreenManager::handleDebugKey(sf::Keyboard::Key key) {
    switch (key) {
        case sf::Keyboard::F1: debugOverlay = !debugOverlay; return true;
        case sf::Keyboard::F2:
            if (debugOverlay) matchSession.applyDebugGroups();
            return true;
        case sf::Keyboard::R: matchSession.restartMatch(); break;
        case sf::Keyboard::Num8:
        case sf::Keyboard::Numpad8: matchSession.setGameMode(GameType::EIGHT_BALL); break;
        case sf::Keyboard::Num9:
        case sf::Keyboard::Numpad9: matchSession.setGameMode(GameType::NINE_BALL); break;
        default: return false;
    }
    pocketAnimations.clear();
    return true;
}

void ScreenManager::drawDebugOverlay(sf::RenderTarget& target) const {
    using namespace RenderHelpers;
    fillRect(target, {160, 672, 960, 36}, PANEL);
    const bool eight = matchSession.getConfig().gameType == GameType::EIGHT_BALL;
    label(target, fontBold, "Debug", 17, 174, 679, ICE);
    label(target, fontRegular, eight ? "F1 Tutup   R Reset   8 / 9 Ganti mode   F2 Uji kelompok" :
          "F1 Tutup   R Reset   8 / 9 Ganti mode", 16, 242, 680, INK);
}
#endif

void ScreenManager::activateControl(int id) {
    using namespace RenderHelpers;
    if (currentScreen == ScreenType::MAIN_MENU) {
        beginSetup(id == 0 ? GameType::EIGHT_BALL : GameType::NINE_BALL);
        return;
    }
    if (id == LOCAL || id == BOT) {
        setupConfig.opponentType = id == LOCAL ? OpponentType::LOCAL_PLAYER : OpponentType::BOT;
        if (id == BOT) setupConfig.playerNames[1] = "Bot Easy";
        setupError.clear();
    } else if (id >= FIRST_TIMER && id < BACK) {
        setupConfig.timeLimitSeconds = TIME_OPTIONS[id - FIRST_TIMER];
        setupConfig.unlimitedTime = setupConfig.timeLimitSeconds == 0;
    } else if (id == BACK) {
        setScreen(ScreenType::MAIN_MENU);
    } else if (id == START) {
        const int requiredNames = (setupConfig.opponentType == OpponentType::BOT) ? 1 : 2;
        for (int i = 0; i < requiredNames; ++i) {
            setupConfig.playerNames[i] = trimmedName(setupNames[i]);
            if (setupConfig.playerNames[i].empty()) {
                setupError = i == 0 ? "Isi nama pemain 1." : "Isi nama pemain 2.";
                focusedControl = NAME1 + i;
                return;
            }
        }
        if (setupConfig.opponentType == OpponentType::BOT) {
            setupConfig.playerNames[1] = "Bot Easy";
        }
        if (matchSession.startMatch(setupConfig)) setScreen(ScreenType::GAME);
        else setupError = "Pertandingan tidak dapat dimulai.";
    }
}

void ScreenManager::handleMenuEvent(const sf::Event& event, sf::Vector2f mouse) {
    using namespace RenderHelpers;
    const bool menu = currentScreen == ScreenType::MAIN_MENU;
    const bool bot = !menu && setupConfig.opponentType == OpponentType::BOT;
    const int count = menu ? 2 : START + 1;
    auto enabled = [bot](int id) { return !bot || id != NAME2; };
    const auto* bounds = menu ? MODE_BUTTONS : SETUP_CONTROLS;
    if (event.type == sf::Event::LostFocus) pressedControl = -1;
    if ((event.type == sf::Event::MouseButtonPressed || event.type == sf::Event::MouseButtonReleased) &&
        event.mouseButton.button == sf::Mouse::Left) {
        int hit = -1;
        for (int i = 0; i < count; ++i) {
            if (enabled(i) && bounds[i].contains(mouse)) { hit = i; break; }
        }
        if (event.type == sf::Event::MouseButtonPressed) {
            pressedControl = hit;
            focusedControl = hit;
        } else {
            const bool activate = hit >= 0 && hit == pressedControl;
            pressedControl = -1;
            if (activate) activateControl(hit);
        }
    } else if (event.type == sf::Event::KeyPressed) {
        const auto key = event.key.code;
        if (key == sf::Keyboard::Escape && !menu) {
            setScreen(ScreenType::MAIN_MENU);
        } else if (key == sf::Keyboard::Tab) {
            const int step = event.key.shift ? -1 : 1;
            do {
                focusedControl = focusedControl < 0 ? (step > 0 ? 0 : count - 1) :
                    (focusedControl + step + count) % count;
            } while (!enabled(focusedControl));
        } else if (focusedControl >= 0 && enabled(focusedControl)) {
            const bool field = !menu && (focusedControl == NAME1 || focusedControl == NAME2);
            if (key == sf::Keyboard::Return && field) {
                focusedControl = focusedControl == NAME1 && !bot ? NAME2 : FIRST_TIMER;
            } else if (key == sf::Keyboard::Return || (key == sf::Keyboard::Space && !field)) {
                activateControl(focusedControl);
            }
        }
    } else if (event.type == sf::Event::TextEntered && !menu &&
               (focusedControl == NAME1 || focusedControl == NAME2) && enabled(focusedControl)) {
        auto& name = setupNames[focusedControl - NAME1];
        const auto c = event.text.unicode;
        if (c == 8 && !name.isEmpty()) name.erase(name.getSize() - 1, 1);
        else if (c >= 32 && (c < 127 || c >= 160) && c <= 0x10FFFF &&
                 (c < 0xD800 || c > 0xDFFF) && fontRegular.getGlyph(c, 21, false).advance > 0 &&
                 name.getSize() < 18) name += sf::String(c);
        setupError.clear();
    }
}

void ScreenManager::drawMenu(sf::RenderTarget& target) {
    using namespace RenderHelpers;
    // Kayu, kain, dan bola asli menjadi ilustrasi menu.
    fillRect(target, {643, 109, 637, 502}, COLOR_WOOD_OUTER);
    fillRect(target, {657, 122, 623, 476}, COLOR_WOOD_RAIL);
    fillRect(target, {684, 148, 596, 424}, COLOR_FELT);
    fillRect(target, {678, 148, 6, 424}, COLOR_CUSHION_TOP);
    const auto& balls = previewTable;
    drawRackPreview(target, balls, {958, 346}, 1.72f, ballTextures);
    drawBallSprite(target, ballTextures[0], {799, 346}, 52);
    label(target, fontBold, "YouKnowBall", 68, 144, 167);
    label(target, fontRegular, "Biliar 2D", 24, 150, 251, MUTED);
    control(target, fontBold, MODE_BUTTONS[0], "Main 8-Ball", mousePosition,
            focusedControl == 0, pressedControl == 0, false, true);
    control(target, fontBold, MODE_BUTTONS[1], "Main 9-Ball", mousePosition,
            focusedControl == 1, pressedControl == 1);
}

void ScreenManager::drawSetup(sf::RenderTarget& target) {
    using namespace RenderHelpers;
    const bool bot = setupConfig.opponentType == OpponentType::BOT;
    const bool eight = setupConfig.gameType == GameType::EIGHT_BALL;
    label(target, fontBold, "Pengaturan pertandingan", 42, 148, 56);
    label(target, fontBold, modeName(setupConfig.gameType), 27, 150, 113, ICE);
    label(target, fontRegular, "Lawan", 20, 148, 153, INK);
    auto drawControl = [&](int id, const sf::String& text, bool selected = false, bool primary = false,
                           bool enabled = true, bool field = false, bool placeholder = false) {
        control(target, field ? fontRegular : fontBold, SETUP_CONTROLS[id], text, mousePosition,
                focusedControl == id, pressedControl == id, selected, primary, enabled, field, placeholder);
    };
    drawControl(LOCAL, bot ? "Pemain Lokal" : "> Pemain Lokal", !bot);
    drawControl(BOT, bot ? "> Bot Easy" : "Bot Easy", bot);
    label(target, fontRegular, "Nama pemain 1", 20, 148, 264);
    label(target, fontRegular, bot ? "Lawan" : "Nama pemain 2", 20, 403, 264);
    drawControl(NAME1, setupNames[0].isEmpty() && focusedControl != NAME1 ? sf::String("Isi nama") : setupNames[0],
                false, false, true, true, setupNames[0].isEmpty());
    drawControl(NAME2, bot ? sf::String("Bot Easy") : setupNames[1].isEmpty() && focusedControl != NAME2 ?
                sf::String("Isi nama") : setupNames[1], false, false, !bot, true, setupNames[1].isEmpty());
    label(target, fontRegular, "Batas waktu per pukulan", 20, 148, 375);
    for (int i = 0; i < 4; ++i) {
        const int seconds = TIME_OPTIONS[i];
        const bool selected = seconds == 0 ? setupConfig.unlimitedTime :
            !setupConfig.unlimitedTime && setupConfig.timeLimitSeconds == seconds;
        const auto text = seconds == 0 ? std::string("Tanpa batas") : std::to_string(seconds) + " detik";
        drawControl(FIRST_TIMER + i, selected ? "> " + text : text, selected);
    }
    if (!setupError.isEmpty()) {
        label(target, fontRegular, setupError, 20, 148, 492, sf::Color(231, 76, 60));
    }
    drawControl(BACK, "Kembali");
    drawControl(START, "Mulai", false, true, true);

    fillRect(target, {729, 144, 405, 498}, PANEL);
    fillRect(target, {729, 144, 405, 5}, COLOR_WOOD_RAIL);
    label(target, fontBold, eight ? "Susunan 8-Ball" : "Susunan 9-Ball", 27, 758, 173);
    fillRect(target, {758, 229, 347, 242}, COLOR_WOOD_RAIL);
    fillRect(target, {771, 242, 321, 216}, COLOR_FELT);
    drawRackPreview(target, previewTable, {861, 350}, 1.51f, ballTextures);
    label(target, fontRegular, "Klik dan tahan di meja untuk membidik.", 18, 758, 494, INK);
    label(target, fontRegular, "Atur power di bar kanan, lalu lepas.", 18, 758, 523, INK);
    label(target, fontRegular, "Space membatalkan power.", 18, 758, 552, MUTED);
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

    if (currentScreen == ScreenType::MAIN_MENU) { drawMenu(target); return; }
    if (currentScreen == ScreenType::MATCH_SETUP) { drawSetup(target); return; }

    RenderHelpers::drawTableFrame(target);
    RenderHelpers::drawFeltSurface(target);
    RenderHelpers::drawTableMarkings(target);
    RenderHelpers::drawDiamonds(target);
    RenderHelpers::drawPockets(target, matchSession.getTable().getPockets());
    for (const auto& animation : pocketAnimations) {
        const auto& entry = animation.entry;
        if (entry.ballNumber < 0 || entry.ballNumber >= 16) continue;
        const float t = animation.elapsed / RenderHelpers::POCKET_ANIMATION_TIME;
        const auto& pocket = matchSession.getTable().getPockets().at(entry.pocketID);
        // Bola meneruskan arah masuk sebelum tenggelam di balik bibir dan jaw.
        const float travel = t * (2.0f - t);
        const float sink = std::max(0.0f, (t - 0.20f) / 0.80f);
        const auto center = entry.position + (entry.direction * 5.0f + pocket.outward * 15.0f) * travel;
        const auto shade = static_cast<sf::Uint8>(255.0f - 165.0f * sink);
        const auto alpha = static_cast<sf::Uint8>(255.0f * (1.0f - sink * sink));
        RenderHelpers::drawBallSprite(target, ballTextures[entry.ballNumber], center,
            TableGeometry::BALL_DIAMETER * (1.0f - 0.62f * sink), sf::Color(shade, shade, shade, alpha));
    }
    RenderHelpers::drawPocketLips(target, matchSession.getTable().getPockets());
    RenderHelpers::drawCushions(target, matchSession.getTable());
    RenderHelpers::drawBalls(target, matchSession.getTable().getBalls(), ballTextures);

    if (matchSession.getState() == MatchState::BALL_IN_HAND && !matchSession.isBotTurn()) {
        RenderHelpers::drawBallInHandPreview(target, matchSession.getTable(), ballTextures[0], mousePosition);
    }

    if ((matchSession.getState() == MatchState::AIMING ||
         matchSession.getState() == MatchState::POWER_SETTING) &&
        !matchSession.isBotTurn()) {
        RenderHelpers::drawAimGuideline(target, matchSession.getTable(), matchSession.getCue());
        RenderHelpers::drawCueStick(target, matchSession.getTable(), matchSession.getCue());
    }

    RenderHelpers::drawHeaderHUD(target, matchSession, fontBold, fontRegular, ballTextures);
    RenderHelpers::drawPocketTray(target, matchSession, fontBold, ballTextures);
    RenderHelpers::drawPowerBar(target, matchSession.getCue(), fontBold);
    RenderHelpers::drawMatchStatusBar(target, matchSession, fontBold, fontRegular);
#ifdef YKB_DEBUG
    if (debugOverlay) drawDebugOverlay(target);
#endif
}

void ScreenManager::setViewport(const sf::FloatRect& viewport) {
    currentViewport = viewport;
}

void ScreenManager::openMatchSetup() {
    beginSetup(setupConfig.gameType);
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
