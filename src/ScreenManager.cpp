/*
Program: YouKnowBall
Deskripsi: Implementasi visual rendering meja, bola, prediksi ganda, power gauge 15 bar, HUD, dan status pertandingan
Penulis: Kelompok 9 - DPBO
*/

#include "ScreenManager.hpp"
#include "StorageManager.hpp"
#include "AudioManager.hpp"
#include "TableGeometry.hpp"
#include <cmath>
#include <algorithm>
#include <iomanip>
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
    const sf::Color COLOR_DIAMOND(212, 168, 79);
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
        using namespace TableGeometry;
        constexpr float pi = 3.14159265f;
        constexpr int cornerSteps = 20;

        const float x0 = PLAYING_AREA_X - OUTER_FRAME_INSET;
        const float y0 = PLAYING_AREA_Y - OUTER_FRAME_INSET;
        const float x1 = PLAYING_AREA_X + PLAYING_AREA_WIDTH + OUTER_FRAME_INSET;
        const float y1 = PLAYING_AREA_Y + PLAYING_AREA_HEIGHT + OUTER_FRAME_INSET;
        const float rOuter = OUTER_CORNER_RADIUS;

        auto roundedRing = [&](float inset, sf::Color color) {
            const float rx0 = x0 + inset, ry0 = y0 + inset;
            const float rx1 = x1 - inset, ry1 = y1 - inset;
            const float rad = std::max(1.f, rOuter - inset);
            const sf::Vector2f centers[4] = {
                {rx0 + rad, ry0 + rad},
                {rx1 - rad, ry0 + rad},
                {rx1 - rad, ry1 - rad},
                {rx0 + rad, ry1 - rad}
            };
            const float startAngles[4] = {pi, 1.5f * pi, 0.f, 0.5f * pi};
            std::vector<sf::Vertex> pts;
            pts.reserve(4 * (cornerSteps + 1) + 1);
            for (int c = 0; c < 4; ++c) {
                for (int i = 0; i <= cornerSteps; ++i) {
                    const float a = startAngles[c] + (0.5f * pi) * (static_cast<float>(i) / cornerSteps);
                    pts.push_back({centers[c] + sf::Vector2f(std::cos(a), std::sin(a)) * rad, color});
                }
            }
            pts.push_back(pts.front());
            return pts;
        };

        auto drawRingBand = [&](const std::vector<sf::Vertex>& outer, const std::vector<sf::Vertex>& inner) {
            sf::VertexArray strip(sf::TriangleStrip, outer.size() * 2);
            for (std::size_t i = 0; i < outer.size(); ++i) {
                strip[2 * i] = outer[i];
                strip[2 * i + 1] = inner[i];
            }
            target.draw(strip);
        };

        // Soft 1.5 px outer anti-aliased edge around the rounded mahogany frame.
        const auto aaOuter = roundedRing(-1.2f, sf::Color(62, 34, 19, 0));
        const auto edgeOuter = roundedRing(0.0f, sf::Color(58, 32, 18));
        const auto bevelCrest = roundedRing(4.0f, sf::Color(122, 74, 46));
        const auto railMid = roundedRing(14.0f, COLOR_WOOD_RAIL);
        const auto railInner = roundedRing(22.0f, sf::Color(86, 50, 30));
        const auto seamInner = roundedRing(24.5f, sf::Color(50, 29, 17));

        // Fill solid interior behind felt and corner castings so no dark background leaks.
        sf::VertexArray baseFill(sf::TriangleFan);
        baseFill.append({{(x0 + x1) * 0.5f, (y0 + y1) * 0.5f}, COLOR_WOOD_RAIL});
        for (const auto& v : railMid) baseFill.append(v);
        target.draw(baseFill);

        drawRingBand(aaOuter, edgeOuter);
        drawRingBand(edgeOuter, bevelCrest);
        drawRingBand(bevelCrest, railMid);
        drawRingBand(railMid, railInner);
        drawRingBand(railInner, seamInner);
    }

    struct CushionVisual {
        sf::Vector2f m0, m1;
        sf::Vector2f j0, j1;
        sf::Vector2f inward;
    };

    std::array<CushionVisual, 6> buildCushionVisuals(const Table& table) {
        const auto& p = table.getPockets();
        return {{
            {p[0].mouthB, p[1].mouthA, p[0].jawBackB, p[1].jawBackA, {0.f, 1.f}},
            {p[1].mouthB, p[2].mouthA, p[1].jawBackB, p[2].jawBackA, {0.f, 1.f}},
            {p[2].mouthB, p[5].mouthB, p[2].jawBackB, p[5].jawBackB, {-1.f, 0.f}},
            {p[5].mouthA, p[4].mouthB, p[5].jawBackA, p[4].jawBackB, {0.f, -1.f}},
            {p[4].mouthA, p[3].mouthB, p[4].jawBackA, p[3].jawBackB, {0.f, -1.f}},
            {p[3].mouthA, p[0].mouthA, p[3].jawBackA, p[0].jawBackA, {1.f, 0.f}},
        }};
    }

    void drawQuad(sf::RenderTarget& target, sf::Vector2f p0, sf::Vector2f p1,
                  sf::Vector2f p2, sf::Vector2f p3,
                  sf::Color c0, sf::Color c1, sf::Color c2, sf::Color c3) {
        const sf::Vertex quad[] = {{p0, c0}, {p1, c1}, {p3, c3}, {p2, c2}};
        target.draw(quad, 4, sf::TriangleStrip);
    }

    sf::Vector2f intersectLines(sf::Vector2f p1, sf::Vector2f d1, sf::Vector2f p2, sf::Vector2f d2) {
        const float det = d1.x * d2.y - d1.y * d2.x;
        if (std::abs(det) < 0.00001f) return p1;
        const float t = ((p2.x - p1.x) * d2.y - (p2.y - p1.y) * d2.x) / det;
        return p1 + d1 * t;
    }

    void drawCushionShadows(sf::RenderTarget& target, const Table& table) {
        using namespace TableGeometry;
        const sf::Color dark(7, 26, 19, 108);
        const sf::Color clear(7, 26, 19, 0);
        for (const auto& c : buildCushionVisuals(table)) {
            const auto off = c.inward * FELT_SHADOW_WIDTH;
            drawQuad(target, c.m0, c.m1, c.m1 + off, c.m0 + off, dark, dark, clear, clear);

            auto jawShadow = [&](sf::Vector2f mouth, sf::Vector2f back, sf::Vector2f awayFrom) {
                const auto dir = unit(back - mouth);
                sf::Vector2f n(-dir.y, dir.x);
                if (dot(n, awayFrom - mouth) > 0.f) n = -n;
                const auto jOff = n * 5.2f;
                drawQuad(target, mouth, back, back + jOff, mouth + jOff,
                         sf::Color(7, 26, 19, 96), sf::Color(7, 26, 19, 70), clear, clear);
                // Smooth fan connecting straight rail shadow to jaw shadow around the knuckle.
                sf::VertexArray fan(sf::TriangleFan);
                fan.append({mouth, dark});
                const float a0 = std::atan2(c.inward.y, c.inward.x);
                float a1 = std::atan2(n.y, n.x);
                float delta = a1 - a0;
                while (delta > 3.14159265f) delta -= 6.2831853f;
                while (delta < -3.14159265f) delta += 6.2831853f;
                for (int i = 0; i <= 6; ++i) {
                    const float f = static_cast<float>(i) / 6.f;
                    const float a = a0 + delta * f;
                    const float r = FELT_SHADOW_WIDTH * (1.f - f) + 5.2f * f;
                    fan.append({mouth + sf::Vector2f(std::cos(a), std::sin(a)) * r, clear});
                }
                target.draw(fan);
            };
            jawShadow(c.m0, c.j0, c.m1);
            jawShadow(c.m1, c.j1, c.m0);
        }
    }

    void drawCushions(sf::RenderTarget& target, const Table& table) {
        using namespace TableGeometry;
        for (const auto& c : buildCushionVisuals(table)) {
            const auto dirMain = unit(c.m1 - c.m0);
            const auto dirJ0 = unit(c.j0 - c.m0);
            const auto dirJ1 = unit(c.j1 - c.m1);
            const auto nMain = -c.inward;

            auto inwardNormal = [&](sf::Vector2f a, sf::Vector2f b, sf::Vector2f toward) {
                const auto e = unit(b - a);
                sf::Vector2f n(-e.y, e.x);
                return dot(n, toward) >= 0.f ? n : -n;
            };
            const auto nJ0 = inwardNormal(c.m0, c.j0, dirMain);
            const auto nJ1 = inwardNormal(c.m1, c.j1, -dirMain);

            const auto r0 = intersectLines(c.m0 + nMain * CUSHION_BEVEL, dirMain,
                                           c.m0 + nJ0 * (CUSHION_BEVEL * 0.85f), dirJ0);
            const auto r1 = intersectLines(c.m1 + nMain * CUSHION_BEVEL, dirMain,
                                           c.m1 + nJ1 * (CUSHION_BEVEL * 0.85f), dirJ1);
            const auto j0r = intersectLines(c.j0, dirMain, r0, dirJ0);
            const auto j1r = intersectLines(c.j1, dirMain, r1, dirJ1);

            const bool lit = (c.inward.x * 0.35f + c.inward.y * 0.65f) > 0.f;
            const sf::Color noseDark(15, 58, 42);
            const sf::Color bevelCrest = lit ? sf::Color(37, 114, 80) : sf::Color(30, 99, 69);
            const sf::Color topRidge = lit ? sf::Color(48, 138, 97) : sf::Color(40, 123, 86);
            const sf::Color topBack = lit ? sf::Color(28, 98, 69) : sf::Color(25, 90, 63);
            const sf::Color seamEdge(17, 64, 46);

            // Inner angled cushion nose and both tapered jaw faces.
            drawQuad(target, c.m0, c.m1, r1, r0, noseDark, noseDark, bevelCrest, bevelCrest);
            drawQuad(target, c.m0, r0, j0r, c.j0, noseDark, bevelCrest, bevelCrest, noseDark);
            drawQuad(target, c.m1, c.j1, j1r, r1, noseDark, noseDark, bevelCrest, bevelCrest);

            // Raised cushion top surface fading subtly toward the wooden rail seam.
            drawQuad(target, r0, r1, j1r, j0r, topRidge, topRidge, topBack, topBack);

            // Subtle dark groove along the wood-cushion contact seam.
            const auto seamOff = -nMain * 1.4f;
            drawQuad(target, c.j0, c.j1, c.j1 + seamOff, c.j0 + seamOff,
                     seamEdge, seamEdge, sf::Color(seamEdge.r, seamEdge.g, seamEdge.b, 0),
                     sf::Color(seamEdge.r, seamEdge.g, seamEdge.b, 0));

            // Crisp specular ridge highlight separating top deck from angled nose bevel.
            const sf::Color hi(158, 224, 192, 64);
            drawThickLine(target, r0, r1, 1.3f, hi);
            drawThickLine(target, j0r, r0, 1.2f, sf::Color(158, 224, 192, 48));
            drawThickLine(target, r1, j1r, 1.2f, sf::Color(158, 224, 192, 48));

            // 1 px soft anti-alias feather along the diagonal jaw noses.
            const sf::Color jawFade(noseDark.r, noseDark.g, noseDark.b, 0);
            drawQuad(target, c.m0, c.j0, c.j0 - nJ0 * 1.1f, c.m0 - nJ0 * 1.1f,
                     noseDark, noseDark, jawFade, jawFade);
            drawQuad(target, c.m1, c.j1, c.j1 - nJ1 * 1.1f, c.m1 - nJ1 * 1.1f,
                     noseDark, noseDark, jawFade, jawFade);
        }
    }

    void drawFeltSurface(sf::RenderTarget& target) {
        using namespace TableGeometry;
        sf::RectangleShape felt(sf::Vector2f(PLAYING_AREA_WIDTH + 2.f * CUSHION_WIDTH,
                                             PLAYING_AREA_HEIGHT + 2.f * CUSHION_WIDTH));
        felt.setPosition(PLAYING_AREA_X - CUSHION_WIDTH, PLAYING_AREA_Y - CUSHION_WIDTH);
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
            drawDiamond(px, 112.0f);
            drawDiamond(px, 648.0f);
        }

        const float shortYs[] = { 260.0f, 380.0f, 500.0f };
        for (float py : shortYs) {
            drawDiamond(132.0f, py);
            drawDiamond(1148.0f, py);
        }
    }

#if defined(YKB_DEBUG) && defined(YKB_TEST_POCKET_MS)
    constexpr float POCKET_ANIMATION_TIME = YKB_TEST_POCKET_MS / 1000.0f;
#else
    constexpr float POCKET_ANIMATION_TIME = 0.28f;
#endif

    // Generate 2x-resolution canonical pocket cavity and metallic rim textures (4x supersampled).
    void buildPocketTexturePair(sf::Texture& cavityTex, sf::Texture& rimTex, bool side) {
        using namespace TableGeometry;
        constexpr int texSize = 128;
        constexpr float logicalHalf = 32.0f;
        constexpr float pi = 3.14159265f;

        const float holeR = side ? SIDE_HOLE_RADIUS : CORNER_HOLE_RADIUS;
        const float rimR = holeR + (side ? SIDE_RIM_WIDTH : CORNER_RIM_WIDTH);
        const sf::Vector2f outDir = side ? sf::Vector2f(0.f, -1.f)
                                         : sf::Vector2f(-0.70710678f, -0.70710678f);
        const float seamOffset = side ? (SIDE_POCKET_OFFSET - CUSHION_WIDTH)
                                      : (CORNER_POCKET_OFFSET - CUSHION_WIDTH);

        sf::Image cavityImg, rimImg;
        cavityImg.create(texSize, texSize, sf::Color::Transparent);
        rimImg.create(texSize, texSize, sf::Color::Transparent);

        auto clamp01 = [](float v) { return std::max(0.f, std::min(1.f, v)); };
        auto toByte = [&](float v) { return static_cast<sf::Uint8>(std::round(clamp01(v) * 255.f)); };

        for (int py = 0; py < texSize; ++py) {
            for (int px = 0; px < texSize; ++px) {
                float cr = 0.f, cg = 0.f, cb = 0.f, ca = 0.f;
                float rr = 0.f, rg = 0.f, rb = 0.f, ra = 0.f;

                // 2x2 subpixel supersampling per 2x texel (effective 4x AA at 1280x720).
                for (int sy = 0; sy < 2; ++sy) {
                    for (int sx = 0; sx < 2; ++sx) {
                        const float lx = ((px + (sx + 0.5f) * 0.5f) / texSize - 0.5f) * (2.f * logicalHalf);
                        const float ly = ((py + (sy + 0.5f) * 0.5f) / texSize - 0.5f) * (2.f * logicalHalf);
                        const float dist = std::sqrt(lx * lx + ly * ly);

                        // Wood-side mask: rim sits cleanly on the wood rail and stops at the cushion seam.
                        float woodMask = 0.f;
                        if (side) {
                            woodMask = clamp01((seamOffset - ly + 0.5f) / 1.0f);
                        } else {
                            const float edgeDist = std::min(lx - seamOffset, ly - seamOffset);
                            woodMask = clamp01((0.5f - edgeDist) / 1.0f);
                        }

                        // 1. Circular cavity layer: deep matte bottom, recessed leather wall, subtle felt lip shadow.
                        if (dist <= holeR + 0.6f) {
                            const float holeA = clamp01(0.5f - (dist - holeR));
                            const float hr = clamp01(dist / holeR);
                            const float backProj = clamp01((lx * outDir.x + ly * outDir.y) / holeR);
                            const float wallLit = std::pow(hr, 2.2f) * (0.22f + 0.78f * backProj);
                            const float lipDark = 1.f - 0.35f * clamp01((hr - 0.89f) / 0.11f);
                            const float hrCol = (5.f + 28.f * wallLit) * lipDark / 255.f;
                            const float hgCol = (7.f + 22.f * wallLit) * lipDark / 255.f;
                            const float hbCol = (7.f + 19.f * wallLit) * lipDark / 255.f;
                            cr += hrCol * holeA;
                            cg += hgCol * holeA;
                            cb += hbCol * holeA;
                            ca += holeA;
                        } else if (dist < holeR + 2.4f && woodMask < 0.99f) {
                            const float lipA = clamp01(1.f - (dist - holeR) / 2.2f) * (1.f - woodMask) * 0.30f;
                            cr += (8.f / 255.f) * lipA;
                            cg += (28.f / 255.f) * lipA;
                            cb += (20.f / 255.f) * lipA;
                            ca += lipA;
                        }

                        // 2. Outer metallic rim layer: brushed satin pewter arc + dark wood recess groove.
                        if (woodMask > 0.001f && dist >= holeR - 0.8f && dist <= rimR + 1.8f) {
                            float sR = 0.f, sG = 0.f, sB = 0.f, sA = 0.f;

                            // Outer recessed wood groove around rim perimeter.
                            const float grooveA = clamp01(1.f - std::abs(dist - (rimR + 0.45f)) / 1.05f)
                                                  * woodMask * 0.68f;
                            if (grooveA > 0.f) {
                                sR = 30.f / 255.f;
                                sG = 18.f / 255.f;
                                sB = 12.f / 255.f;
                                sA = grooveA;
                            }

                            // Brushed satin metallic rim body with rounded bevel sheen.
                            const float rimIn = clamp01((dist - (holeR - 0.35f)) / 0.7f);
                            const float rimOut = clamp01(((rimR + 0.35f) - dist) / 0.7f);
                            const float rimA = rimIn * rimOut * woodMask;
                            if (rimA > 0.001f) {
                                const float tr = clamp01((dist - holeR) / (rimR - holeR));
                                const float profile = std::sin(tr * pi);
                                const float symLit = 0.5f + 0.5f * ((lx * outDir.x + ly * outDir.y) / (dist + 0.0001f));
                                const float lum = (126.f + 62.f * profile + 16.f * symLit * profile) / 255.f;
                                const float mR = lum * 0.97f;
                                const float mG = lum * 0.98f;
                                const float mB = lum * 0.94f;
                                const float outA = rimA + sA * (1.f - rimA);
                                if (outA > 0.0001f) {
                                    sR = (mR * rimA + sR * sA * (1.f - rimA)) / outA;
                                    sG = (mG * rimA + sG * sA * (1.f - rimA)) / outA;
                                    sB = (mB * rimA + sB * sA * (1.f - rimA)) / outA;
                                    sA = outA;
                                }
                            }
                            rr += sR * sA;
                            rg += sG * sA;
                            rb += sB * sA;
                            ra += sA;
                        }
                    }
                }

                if (ca > 0.001f) {
                    cavityImg.setPixel(px, py, sf::Color(toByte(cr / ca), toByte(cg / ca),
                                                         toByte(cb / ca), toByte(ca * 0.25f)));
                }
                if (ra > 0.001f) {
                    rimImg.setPixel(px, py, sf::Color(toByte(rr / ra), toByte(rg / ra),
                                                      toByte(rb / ra), toByte(ra * 0.25f)));
                }
            }
        }

        cavityTex.loadFromImage(cavityImg);
        cavityTex.setSmooth(true);
        rimTex.loadFromImage(rimImg);
        rimTex.setSmooth(true);
    }

    void drawPocketLayer(sf::RenderTarget& target, const std::vector<PocketData>& pockets,
                         const sf::Texture& cornerTex, const sf::Texture& sideTex) {
        constexpr float halfTex = 64.0f;
        for (const auto& p : pockets) {
            sf::Sprite sprite(p.isSide ? sideTex : cornerTex);
            sprite.setOrigin(halfTex, halfTex);
            sprite.setPosition(p.centerPosition);
            if (p.isSide) {
                sprite.setScale(0.5f, p.outward.y < 0.f ? 0.5f : -0.5f);
            } else {
                sprite.setScale(p.outward.x < 0.f ? 0.5f : -0.5f,
                                p.outward.y < 0.f ? 0.5f : -0.5f);
            }
            target.draw(sprite);
        }
    }

    void drawSinkingBall(sf::RenderTarget& target, const sf::Texture& texture,
                         const PocketData& pocket, const PocketEntry& entry, float t) {
        using namespace TableGeometry;
        const float clampedT = std::max(0.f, std::min(1.f, t));
        const float easeOut = 1.f - (1.f - clampedT) * (1.f - clampedT);
        const float sink = clampedT * clampedT * (3.f - 2.f * clampedT);

        // Glide smoothly from actual entry point along momentum into the circular hole center.
        const auto targetCenter = pocket.centerPosition + pocket.outward * 2.5f;
        const auto momentumPos = entry.position + entry.direction * (14.f * clampedT);
        const auto blendPos = entry.position + (targetCenter - entry.position) * easeOut;
        const auto center = momentumPos * (1.f - easeOut) + blendPos * easeOut;

        const float half = 64.f * BALL_DIAMETER / 112.f * (1.f - 0.58f * sink);
        const auto shade = static_cast<sf::Uint8>(255.f - 180.f * sink);
        const float fadeT = std::max(0.f, (clampedT - 0.62f) / 0.38f);
        const auto alpha = static_cast<sf::Uint8>(255.f * (1.f - fadeT * fadeT));
        const sf::Color tint(shade, shade, shade, alpha);

        // Clip ball quad to a shrinking circular aperture centered on the pocket well so it drops under the slate lip.
        const float reveal = std::max(0.f, 1.f - clampedT / 0.35f) * BALL_RADIUS;
        const float clipRadius = pocket.holeRadius + reveal;
        const std::array<sf::Vector2f, 4> square{{
            center + sf::Vector2f(-half, -half),
            center + sf::Vector2f(half, -half),
            center + sf::Vector2f(half, half),
            center + sf::Vector2f(-half, half)
        }};
        std::vector<sf::Vector2f> polygon(square.begin(), square.end());
        constexpr int clipSides = 20;
        constexpr float twoPi = 6.2831853f;
        for (int i = 0; i < clipSides && polygon.size() >= 3; ++i) {
            const float a = twoPi * static_cast<float>(i) / clipSides;
            const sf::Vector2f inward(-std::cos(a), -std::sin(a));
            const sf::Vector2f onCircle = pocket.centerPosition - inward * clipRadius;
            std::vector<sf::Vector2f> clipped;
            auto previous = polygon.back();
            float d0 = dot(previous - onCircle, inward);
            for (const auto point : polygon) {
                const float d1 = dot(point - onCircle, inward);
                if ((d0 >= 0.f) != (d1 >= 0.f)) {
                    clipped.push_back(previous + (point - previous) * (d0 / (d0 - d1)));
                }
                if (d1 >= 0.f) clipped.push_back(point);
                previous = point;
                d0 = d1;
            }
            polygon.swap(clipped);
        }
        if (polygon.size() < 3) return;

        sf::VertexArray mesh(sf::TriangleFan);
        const float texScale = 64.f / half;
        for (const auto point : polygon) {
            mesh.append({point, tint, (point - square[0]) * texScale});
        }
        target.draw(mesh, sf::RenderStates(&texture));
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
        const bool endsAtPocket = std::any_of(table.getPockets().begin(), table.getPockets().end(),
            [&](const PocketData& pocket) {
                using namespace TableGeometry;
                return inMouth(pocket, ghostCenter) &&
                    std::abs(dot(ghostCenter - mouthCenter(pocket), pocket.outward) -
                             shelfDepthAt(pocket, ghostCenter)) < 0.05f;
            });

        // Garis bidik putus-putus putih dari bola putih ke ghost ball
        sf::Vector2f delta = ghostCenter - startCenter;
        float totalDist = std::sqrt(delta.x * delta.x + delta.y * delta.y);
        if (totalDist > ballR + 4.0f) {
            sf::Vector2f dir = delta / totalDist;
            if (endsAtPocket) totalDist -= ballR * 0.6f;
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

        if (endsAtPocket) return;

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

    const sf::Color BG_DARK(16, 25, 21);
    const sf::Color INK(240, 232, 215);
    const sf::Color DARK_INK(14, 26, 22);
    const sf::Color MUTED(168, 191, 182);
    const sf::Color MUTED_DIM(126, 146, 138);
    const sf::Color ICE(118, 203, 229);
    const sf::Color ICE_HOVER(156, 221, 240);
    const sf::Color ICE_PRESSED(94, 182, 209);
    const sf::Color PANEL(21, 34, 28);
    const sf::Color PANEL_ELEVATED(25, 41, 34);
    const sf::Color CONTROL(29, 48, 40);
    const sf::Color CONTROL_HOVER(40, 66, 55);
    const sf::Color CONTROL_PRESSED(48, 78, 65);
    const sf::Color CONTROL_SELECTED(34, 58, 50);
    const sf::Color CONTROL_DISABLED(19, 30, 25);
    const sf::Color CONTROL_EDGE(86, 114, 102);
    const sf::Color EDGE_SUBTLE(48, 72, 62);
    const sf::Color DANGER_TEXT(242, 132, 120);
    const sf::Color DANGER_FILL(138, 48, 43);
    const sf::Color DANGER_HOVER(166, 58, 52);
    const sf::Color DANGER_PRESSED(116, 40, 36);
    const sf::Color DANGER_EDGE(232, 118, 108);
    const sf::Color SUCCESS_TEXT(116, 214, 158);
    const sf::Color SCRIM(8, 14, 12, 188);

    // Hitbox Main Menu (6 kontrol)
    constexpr int MENU_PLAY_8 = 0;
    constexpr int MENU_PLAY_9 = 1;
    constexpr int MENU_HISTORY = 2;
    constexpr int MENU_SETTINGS = 3;
    constexpr int MENU_HOW_TO_PLAY = 4;
    constexpr int MENU_EXIT = 5;
    constexpr int MENU_COUNT = 6;
    const sf::FloatRect MAIN_MENU_RECTS[MENU_COUNT] = {
        {92.0f, 218.0f, 372.0f, 64.0f},
        {92.0f, 294.0f, 372.0f, 64.0f},
        {92.0f, 404.0f, 372.0f, 48.0f},
        {92.0f, 462.0f, 372.0f, 48.0f},
        {92.0f, 520.0f, 372.0f, 48.0f},
        {92.0f, 578.0f, 372.0f, 48.0f}
    };

    // Hitbox Match Setup (10 kontrol)
    constexpr int SETUP_LOCAL = 0;
    constexpr int SETUP_BOT = 1;
    constexpr int SETUP_NAME1 = 2;
    constexpr int SETUP_NAME2 = 3;
    constexpr int SETUP_FIRST_TIMER = 4;
    constexpr int SETUP_BACK = 8;
    constexpr int SETUP_START = 9;
    constexpr int SETUP_COUNT = 10;
    constexpr int TIME_OPTIONS[4] = {0, 15, 30, 60};
    const sf::FloatRect SETUP_CONTROLS[SETUP_COUNT] = {
        {96.0f, 188.0f, 260.0f, 50.0f},
        {372.0f, 188.0f, 264.0f, 50.0f},
        {96.0f, 292.0f, 260.0f, 48.0f},
        {372.0f, 292.0f, 264.0f, 48.0f},
        {96.0f, 396.0f, 152.0f, 48.0f},
        {260.0f, 396.0f, 118.0f, 48.0f},
        {390.0f, 396.0f, 118.0f, 48.0f},
        {520.0f, 396.0f, 116.0f, 48.0f},
        {96.0f, 588.0f, 176.0f, 52.0f},
        {416.0f, 588.0f, 220.0f, 52.0f}
    };

    // Hitbox HUD Jeda di pojok kanan atas
    const sf::FloatRect GAME_PAUSE_BUTTON{1114.0f, 34.0f, 110.0f, 44.0f};
    constexpr int GAME_PAUSE_ID = 100;

    // Hitbox Pause Menu & konfirmasi (y >= 172 agar lubang tengah atas tetap terbuka di bawah scrim)
    const sf::FloatRect PAUSE_PANEL{440.0f, 172.0f, 400.0f, 384.0f};
    const sf::FloatRect PAUSE_BUTTONS[4] = {
        {476.0f, 278.0f, 328.0f, 50.0f},
        {476.0f, 340.0f, 328.0f, 50.0f},
        {476.0f, 402.0f, 328.0f, 50.0f},
        {476.0f, 464.0f, 328.0f, 50.0f}
    };
    const sf::FloatRect PAUSE_CONFIRM_PANEL{410.0f, 224.0f, 460.0f, 264.0f};
    const sf::FloatRect PAUSE_CONFIRM_BUTTONS[2] = {
        {444.0f, 406.0f, 186.0f, 50.0f},
        {648.0f, 406.0f, 188.0f, 50.0f}
    };

    // Hitbox Results Modal
    const sf::FloatRect RESULT_PANEL{310.0f, 108.0f, 660.0f, 504.0f};
    const sf::FloatRect RESULT_BUTTONS[2] = {
        {346.0f, 524.0f, 282.0f, 52.0f},
        {652.0f, 524.0f, 282.0f, 52.0f}
    };

    // Hitbox History & Detail
    constexpr int HISTORY_VISIBLE_ROWS = 7;
    const sf::FloatRect HISTORY_BACK_BTN{1032.0f, 54.0f, 152.0f, 48.0f};
    const sf::FloatRect HISTORY_EMPTY_CTA{500.0f, 384.0f, 280.0f, 50.0f};
    const sf::FloatRect HISTORY_RETRY_BTN{516.0f, 400.0f, 248.0f, 50.0f};
    const sf::FloatRect HISTORY_DETAIL_TOP_BACK{968.0f, 56.0f, 216.0f, 48.0f};
    const sf::FloatRect HISTORY_DETAIL_BOTTOM_BACK{96.0f, 616.0f, 232.0f, 50.0f};

    sf::FloatRect historyRowRect(int visibleRow) {
        return {96.0f, 190.0f + static_cast<float>(visibleRow) * 68.0f, 1064.0f, 60.0f};
    }

    // Hitbox Settings (terpakai bersama dari Main Menu dan Pause)
    constexpr int SET_WINDOWED = 0;
    constexpr int SET_FULLSCREEN = 1;
    constexpr int SET_MUSIC = 2;
    constexpr int SET_SFX = 3;
    constexpr int SET_SENS = 4;
    constexpr int SET_CANCEL = 5;
    constexpr int SET_SAVE = 6;
    constexpr int SET_COUNT = 7;
    const sf::FloatRect SETTINGS_PANEL{260.0f, 72.0f, 760.0f, 576.0f};
    const sf::FloatRect SETTINGS_RECTS[SET_COUNT] = {
        {548.0f, 196.0f, 206.0f, 46.0f},
        {770.0f, 196.0f, 206.0f, 46.0f},
        {548.0f, 266.0f, 356.0f, 36.0f},
        {548.0f, 328.0f, 356.0f, 36.0f},
        {548.0f, 414.0f, 356.0f, 36.0f},
        {304.0f, 562.0f, 180.0f, 50.0f},
        {756.0f, 562.0f, 220.0f, 50.0f}
    };

    // Hitbox How to Play (3 tab + Kembali)
    constexpr int HELP_TAB_COUNT = 3;
    constexpr int HELP_BACK_ID = 3;
    const sf::FloatRect HELP_RECTS[4] = {
        {96.0f, 114.0f, 180.0f, 46.0f},
        {288.0f, 114.0f, 180.0f, 46.0f},
        {480.0f, 114.0f, 180.0f, 46.0f},
        {1032.0f, 52.0f, 152.0f, 48.0f}
    };

    // Hitbox Exit Confirmation
    const sf::FloatRect EXIT_PANEL{420.0f, 240.0f, 440.0f, 240.0f};
    const sf::FloatRect EXIT_BUTTONS[2] = {
        {454.0f, 398.0f, 178.0f, 50.0f},
        {648.0f, 398.0f, 178.0f, 50.0f}
    };

    void fillRect(sf::RenderTarget& target, sf::FloatRect rect, sf::Color color) {
        sf::RectangleShape shape({rect.width, rect.height});
        shape.setPosition(rect.left, rect.top);
        shape.setFillColor(color);
        target.draw(shape);
    }

    void drawPanelBox(sf::RenderTarget& target, sf::FloatRect rect,
                      sf::Color topAccent = EDGE_SUBTLE, float topBarHeight = 2.0f) {
        fillRect(target, rect, EDGE_SUBTLE);
        fillRect(target, {rect.left + 1.0f, rect.top + 1.0f, rect.width - 2.0f, rect.height - 2.0f}, PANEL);
        if (topBarHeight > 0.0f) {
            fillRect(target, {rect.left, rect.top, rect.width, topBarHeight}, topAccent);
        }
    }

    void label(sf::RenderTarget& target, const sf::Font& font, const sf::String& value,
               unsigned size, float x, float y, sf::Color color = INK, bool centered = false,
               float maxWidth = 0.0f) {
        sf::Text text(value, font, size);
        auto bounds = text.getLocalBounds();
        while (maxWidth > 0.0f && bounds.width > maxWidth && size > 12) {
            text.setCharacterSize(--size);
            bounds = text.getLocalBounds();
        }
        if (centered) {
            text.setOrigin(bounds.left + bounds.width * 0.5f, 0.0f);
        }
        text.setPosition(x, y);
        text.setFillColor(color);
        target.draw(text);
    }

    void labelRight(sf::RenderTarget& target, const sf::Font& font, const sf::String& value,
                    unsigned size, float rightX, float y, sf::Color color = INK,
                    float maxWidth = 0.0f) {
        sf::Text text(value, font, size);
        auto bounds = text.getLocalBounds();
        while (maxWidth > 0.0f && bounds.width > maxWidth && size > 12) {
            text.setCharacterSize(--size);
            bounds = text.getLocalBounds();
        }
        text.setOrigin(bounds.left + bounds.width, 0.0f);
        text.setPosition(rightX, y);
        text.setFillColor(color);
        target.draw(text);
    }

    void labelWrapped(sf::RenderTarget& target, const sf::Font& font, const sf::String& value,
                      unsigned size, float x, float y, float maxWidth, float lineStep,
                      sf::Color color = MUTED) {
        std::string raw = value.toAnsiString();
        std::istringstream iss(raw);
        std::string word;
        std::string line;
        float curY = y;

        auto flushLine = [&](const std::string& content) {
            if (!content.empty()) {
                label(target, font, sf::String::fromUtf8(content.begin(), content.end()),
                      size, x, curY, color);
                curY += lineStep;
            }
        };

        while (iss >> word) {
            const std::string candidate = line.empty() ? word : (line + " " + word);
            sf::Text probe(sf::String::fromUtf8(candidate.begin(), candidate.end()), font, size);
            if (probe.getLocalBounds().width > maxWidth && !line.empty()) {
                flushLine(line);
                line = word;
            } else {
                line = candidate;
            }
        }
        flushLine(line);
    }

    // Sprite pemisah diamond kuningan untuk pemisah grafis antar metadata antarmuka.
    void buildDiamondSeparatorTexture(sf::Texture& tex) {
        constexpr int sz = 32;
        sf::Image img;
        img.create(sz, sz, sf::Color::Transparent);
        const float half = sz * 0.5f;
        const float r = 10.5f;
        for (int y = 0; y < sz; ++y) {
            for (int x = 0; x < sz; ++x) {
                float cov = 0.0f;
                float litAcc = 0.0f;
                for (int sy = 0; sy < 2; ++sy) {
                    for (int sx = 0; sx < 2; ++sx) {
                        const float px = (x + (sx + 0.5f) * 0.5f) - half;
                        const float py = (y + (sy + 0.5f) * 0.5f) - half;
                        const float d = std::abs(px) + std::abs(py);
                        const float a = std::max(0.0f, std::min(1.0f, (r - d) * 0.85f + 0.5f));
                        if (a > 0.0f) {
                            cov += a;
                            const float bevel = std::max(0.0f, std::min(1.0f, 0.65f - (px + py) / (2.2f * r)));
                            litAcc += bevel * a;
                        }
                    }
                }
                if (cov > 0.001f) {
                    const float b = litAcc / cov;
                    const sf::Uint8 cr = static_cast<sf::Uint8>(std::min(255.0f, 184.0f + 56.0f * b));
                    const sf::Uint8 cg = static_cast<sf::Uint8>(std::min(255.0f, 140.0f + 54.0f * b));
                    const sf::Uint8 cb = static_cast<sf::Uint8>(std::min(255.0f, 64.0f + 36.0f * b));
                    const sf::Uint8 ca = static_cast<sf::Uint8>(std::min(255.0f, (cov * 0.25f) * 255.0f));
                    img.setPixel(x, y, sf::Color(cr, cg, cb, ca));
                }
            }
        }
        tex.loadFromImage(img);
        tex.setSmooth(true);
    }

    void drawMetaRowWithSprite(sf::RenderTarget& target, const sf::Font& font,
                               const sf::Texture& sepTex, const std::vector<sf::String>& items,
                               unsigned fontSize, float centerX, float y, sf::Color color,
                               float maxWidth = 0.0f) {
        if (items.empty()) return;
        const float sepSize = 9.0f;
        const float gap = 14.0f;

        auto measureRow = [&](unsigned sz) {
            float total = 0.0f;
            for (std::size_t i = 0; i < items.size(); ++i) {
                sf::Text t(items[i], font, sz);
                total += t.getLocalBounds().width;
                if (i + 1 < items.size()) {
                    total += gap * 2.0f + sepSize;
                }
            }
            return total;
        };

        unsigned sz = fontSize;
        float totalW = measureRow(sz);
        while (maxWidth > 0.0f && totalW > maxWidth && sz > 12) {
            --sz;
            totalW = measureRow(sz);
        }

        float curX = centerX - totalW * 0.5f;
        const float midY = y + static_cast<float>(sz) * 0.62f;
        for (std::size_t i = 0; i < items.size(); ++i) {
            sf::Text t(items[i], font, sz);
            const auto b = t.getLocalBounds();
            t.setPosition(curX - b.left, y);
            t.setFillColor(color);
            target.draw(t);
            curX += b.width;

            if (i + 1 < items.size()) {
                curX += gap;
                sf::Sprite sep(sepTex);
                const auto ts = sepTex.getSize();
                sep.setOrigin(ts.x * 0.5f, ts.y * 0.5f);
                sep.setPosition(curX + sepSize * 0.5f, midY);
                sep.setScale(sepSize / static_cast<float>(ts.x), sepSize / static_cast<float>(ts.y));
                target.draw(sep);
                curX += sepSize + gap;
            }
        }
    }

    const char* modeName(GameType mode) {
        return mode == GameType::EIGHT_BALL ? "8-Ball" : "9-Ball";
    }

    const char* opponentName(OpponentType type) {
        return type == OpponentType::BOT ? "Bot Easy" : "Pemain Lokal";
    }

    std::string formatDuration(float seconds) {
        const int total = std::max(0, static_cast<int>(std::round(seconds)));
        const int mins = total / 60;
        const int secs = total % 60;
        std::ostringstream oss;
        oss << std::setw(2) << std::setfill('0') << mins << ":"
            << std::setw(2) << std::setfill('0') << secs;
        return oss.str();
    }

    std::string formatSensitivity(float value) {
        std::ostringstream oss;
        oss << std::fixed << std::setprecision(2) << value << "x";
        return oss.str();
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

    enum class ButtonStyle {
        SECONDARY,
        PRIMARY,
        DANGER
    };

    void drawControlButton(sf::RenderTarget& target, const sf::Font& font, sf::FloatRect rect,
                           const sf::String& title, sf::Vector2i mouse, bool focused, bool pressed,
                           bool selected = false, ButtonStyle style = ButtonStyle::SECONDARY,
                           bool enabled = true, bool alignLeft = false, bool placeholder = false,
                           bool showCaret = false, unsigned fontSize = 19,
                           float leftPadding = 16.0f) {
        const bool hovered = enabled && rect.contains(static_cast<float>(mouse.x), static_cast<float>(mouse.y));
        sf::Color edge = CONTROL_EDGE;
        if (!enabled) {
            edge = sf::Color(54, 70, 63);
        } else if (focused) {
            edge = ICE;
        } else if (selected) {
            edge = ICE;
        } else if (style == ButtonStyle::DANGER) {
            edge = hovered ? sf::Color(246, 146, 136) : DANGER_EDGE;
        } else if (style == ButtonStyle::PRIMARY) {
            edge = hovered ? ICE_HOVER : ICE;
        } else if (hovered) {
            edge = sf::Color(126, 164, 150);
        }

        fillRect(target, rect, edge);
        const float border = focused ? 3.0f : 1.0f;
        sf::FloatRect inner{
            rect.left + border,
            rect.top + border,
            rect.width - 2.0f * border,
            rect.height - 2.0f * border
        };

        sf::Color interior = CONTROL;
        if (!enabled) {
            interior = CONTROL_DISABLED;
        } else if (style == ButtonStyle::PRIMARY) {
            interior = pressed ? ICE_PRESSED : (hovered ? ICE_HOVER : ICE);
        } else if (style == ButtonStyle::DANGER) {
            interior = pressed ? DANGER_PRESSED : (hovered ? DANGER_HOVER : DANGER_FILL);
        } else if (pressed) {
            interior = CONTROL_PRESSED;
        } else if (selected) {
            interior = hovered ? CONTROL_HOVER : CONTROL_SELECTED;
        } else if (hovered) {
            interior = CONTROL_HOVER;
        }
        fillRect(target, inner, interior);

        // Penanda aktif non-warna berupa bilah kiri agar status terpilih mudah dibedakan.
        if (selected && enabled && style == ButtonStyle::SECONDARY) {
            fillRect(target, {inner.left, inner.top, 4.0f, inner.height}, ICE);
        }

        sf::Color ink = INK;
        if (!enabled) {
            ink = MUTED_DIM;
        } else if (placeholder) {
            ink = MUTED;
        } else if (style == ButtonStyle::PRIMARY) {
            ink = DARK_INK;
        }

        const float padX = alignLeft ? (selected && style == ButtonStyle::SECONDARY ? leftPadding + 6.0f : leftPadding) : 14.0f;
        const float textX = alignLeft ? (inner.left + padX) : (inner.left + inner.width * 0.5f);
        const float textY = inner.top + (inner.height - static_cast<float>(fontSize) * 1.32f) * 0.5f;
        label(target, font, title, fontSize, textX, textY, ink, !alignLeft, inner.width - padX - 14.0f);

        if (showCaret && enabled && focused) {
            sf::Text probe(placeholder ? sf::String() : title, font, fontSize);
            const float caretX = std::min(inner.left + inner.width - 10.0f,
                                          inner.left + padX + probe.getLocalBounds().width + 3.0f);
            fillRect(target, {caretX, inner.top + 10.0f, 2.0f, inner.height - 20.0f}, ICE);
        }
    }

    void drawMenuVectorIcon(sf::RenderTarget& target, int iconIndex, sf::Vector2f origin, sf::Color color) {
        if (iconIndex == MENU_HISTORY) {
            fillRect(target, {origin.x, origin.y + 1.0f, 16.0f, 2.0f}, color);
            fillRect(target, {origin.x, origin.y + 7.0f, 16.0f, 2.0f}, color);
            fillRect(target, {origin.x, origin.y + 13.0f, 11.0f, 2.0f}, color);
        } else if (iconIndex == MENU_SETTINGS) {
            fillRect(target, {origin.x, origin.y + 2.0f, 16.0f, 2.0f}, color);
            fillRect(target, {origin.x + 10.0f, origin.y, 4.0f, 6.0f}, color);
            fillRect(target, {origin.x, origin.y + 8.0f, 16.0f, 2.0f}, color);
            fillRect(target, {origin.x + 3.0f, origin.y + 6.0f, 4.0f, 6.0f}, color);
            fillRect(target, {origin.x, origin.y + 14.0f, 16.0f, 2.0f}, color);
            fillRect(target, {origin.x + 9.0f, origin.y + 12.0f, 4.0f, 6.0f}, color);
        } else if (iconIndex == MENU_HOW_TO_PLAY) {
            fillRect(target, {origin.x, origin.y + 1.0f, 7.0f, 14.0f}, sf::Color::Transparent);
            sf::RectangleShape leftPage({7.0f, 13.0f});
            leftPage.setPosition(origin.x, origin.y + 1.0f);
            leftPage.setFillColor(sf::Color::Transparent);
            leftPage.setOutlineThickness(1.5f);
            leftPage.setOutlineColor(color);
            target.draw(leftPage);
            sf::RectangleShape rightPage({7.0f, 13.0f});
            rightPage.setPosition(origin.x + 8.0f, origin.y + 1.0f);
            rightPage.setFillColor(sf::Color::Transparent);
            rightPage.setOutlineThickness(1.5f);
            rightPage.setOutlineColor(color);
            target.draw(rightPage);
        } else if (iconIndex == MENU_EXIT) {
            sf::RectangleShape frame({9.0f, 14.0f});
            frame.setPosition(origin.x, origin.y + 1.0f);
            frame.setFillColor(sf::Color::Transparent);
            frame.setOutlineThickness(1.5f);
            frame.setOutlineColor(color);
            target.draw(frame);
            fillRect(target, {origin.x + 7.0f, origin.y + 7.0f, 8.0f, 2.0f}, color);
            drawThickLine(target, {origin.x + 12.0f, origin.y + 4.0f}, {origin.x + 16.0f, origin.y + 8.0f}, 1.8f, color);
            drawThickLine(target, {origin.x + 12.0f, origin.y + 12.0f}, {origin.x + 16.0f, origin.y + 8.0f}, 1.8f, color);
        }
    }

    void drawSliderControl(sf::RenderTarget& target, sf::FloatRect hitbox, float normalized,
                           sf::Vector2i mouse, bool focused, bool dragging) {
        const float clamped = std::max(0.0f, std::min(1.0f, normalized));
        const bool hovered = hitbox.contains(static_cast<float>(mouse.x), static_cast<float>(mouse.y));
        const float trackX = hitbox.left + 8.0f;
        const float trackW = hitbox.width - 16.0f;
        const float trackY = hitbox.top + hitbox.height * 0.5f - 3.0f;

        if (focused) {
            sf::RectangleShape focusBox({hitbox.width, hitbox.height});
            focusBox.setPosition(hitbox.left, hitbox.top);
            focusBox.setFillColor(sf::Color(118, 203, 229, 22));
            focusBox.setOutlineThickness(2.0f);
            focusBox.setOutlineColor(ICE);
            target.draw(focusBox);
        }

        fillRect(target, {trackX, trackY, trackW, 6.0f}, sf::Color(44, 66, 56));
        fillRect(target, {trackX, trackY, trackW * clamped, 6.0f}, ICE);

        const float knobX = trackX + trackW * clamped;
        const float knobY = hitbox.top + hitbox.height * 0.5f;
        const float radius = (dragging || hovered) ? 10.0f : 8.5f;
        sf::CircleShape knob(radius);
        knob.setOrigin(radius, radius);
        knob.setPosition(knobX, knobY);
        knob.setFillColor(dragging ? ICE_HOVER : INK);
        knob.setOutlineThickness(2.5f);
        knob.setOutlineColor(ICE);
        target.draw(knob);
    }

    void drawRackPreview(sf::RenderTarget& target, const Table& table, sf::Vector2f apex,
                         float scale, const std::array<sf::Texture, 16>& textures) {
        const sf::Vector2f foot{TableGeometry::FOOT_SPOT_X, TableGeometry::FOOT_SPOT_Y};
        for (const auto& ball : table.getBalls()) {
            if (ball.getNumber() == 0) continue;
            drawBallSprite(target, textures[ball.getNumber()], apex + (ball.getPosition() - foot) * scale,
                           ball.getRadius() * 2.0f * scale);
        }
    }

    void drawMainMenuTableShowcase(sf::RenderTarget& target, const Table& previewTable,
                                   const std::array<sf::Texture, 16>& ballTextures,
                                   const sf::Texture& cornerCavityTex, const sf::Texture& cornerRimTex,
                                   const sf::Texture& sideCavityTex, const sf::Texture& sideRimTex) {
        // Bagian meja biliar nyata dengan bingkai mahoni, bantalan bevel, rongga pocket sirkular, dan rack 8-Ball.
        const float x0 = 568.0f;
        const float y0 = 84.0f;
        const float w = 740.0f;
        const float h = 552.0f;

        fillRect(target, {x0, y0, w, h}, COLOR_WOOD_OUTER);
        fillRect(target, {x0 + 5.0f, y0 + 5.0f, w - 5.0f, h - 10.0f}, COLOR_WOOD_RAIL);
        fillRect(target, {x0 + 24.0f, y0 + 24.0f, w - 24.0f, h - 48.0f}, sf::Color(50, 29, 17));
        fillRect(target, {x0 + 28.0f, y0 + 28.0f, w - 28.0f, h - 56.0f}, COLOR_FELT);

        // Bantalan bevel kiri, atas, dan bawah di sisi meja yang terlihat.
        const float fx = x0 + 28.0f;
        const float fy = y0 + 28.0f;
        const float fb = y0 + h - 28.0f;
        const float cushDepth = 18.0f;

        auto drawShowcaseCushion = [&](sf::Vector2f p0, sf::Vector2f p1, sf::Vector2f j0, sf::Vector2f j1) {
            sf::ConvexShape body(4);
            body.setPoint(0, j0);
            body.setPoint(1, j1);
            body.setPoint(2, p1);
            body.setPoint(3, p0);
            body.setFillColor(COLOR_CUSHION_TOP);
            target.draw(body);
            drawThickLine(target, p0, p1, 2.2f, sf::Color(44, 134, 96));
        };

        drawShowcaseCushion({fx + cushDepth, fy + 48.0f}, {fx + cushDepth, fb - 48.0f},
                            {fx, fy + 26.0f}, {fx, fb - 26.0f});
        drawShowcaseCushion({fx + 48.0f, fy + cushDepth}, {1018.0f, fy + cushDepth},
                            {fx + 26.0f, fy}, {1030.0f, fy});
        drawShowcaseCushion({1092.0f, fy + cushDepth}, {1290.0f, fy + cushDepth},
                            {1080.0f, fy}, {1290.0f, fy});
        drawShowcaseCushion({fx + 48.0f, fb - cushDepth}, {1018.0f, fb - cushDepth},
                            {fx + 26.0f, fb}, {1030.0f, fb});
        drawShowcaseCushion({1092.0f, fb - cushDepth}, {1290.0f, fb - cushDepth},
                            {1080.0f, fb}, {1290.0f, fb});

        // Garis head string halus.
        for (float y = fy + cushDepth + 14.0f; y < fb - cushDepth - 12.0f; y += 16.0f) {
            fillRect(target, {786.0f, y, 2.0f, 8.0f}, sf::Color(255, 255, 255, 28));
        }

        // Diamond kuningan pada rail kayu.
        auto drawMiniDiamond = [&](sf::Vector2f pos) {
            sf::ConvexShape d(4);
            d.setPoint(0, {pos.x, pos.y - 3.5f});
            d.setPoint(1, {pos.x + 3.5f, pos.y});
            d.setPoint(2, {pos.x, pos.y + 3.5f});
            d.setPoint(3, {pos.x - 3.5f, pos.y});
            d.setFillColor(COLOR_DIAMOND);
            target.draw(d);
        };
        const float railMidX = x0 + 14.0f;
        const float railTopY = y0 + 14.0f;
        const float railBotY = y0 + h - 14.0f;
        drawMiniDiamond({railMidX, 232.0f});
        drawMiniDiamond({railMidX, 360.0f});
        drawMiniDiamond({railMidX, 488.0f});
        for (float dx : {718.0f, 838.0f, 958.0f, 1168.0f}) {
            drawMiniDiamond({dx, railTopY});
            drawMiniDiamond({dx, railBotY});
        }

        // Pocket sirkular nyata memakai tekstur perbaikan pocket Minggu 13.
        auto stampPocket = [&](const sf::Texture& tex, sf::Vector2f center, float sx, float sy) {
            sf::Sprite sprite(tex);
            sprite.setOrigin(64.0f, 64.0f);
            sprite.setPosition(center);
            sprite.setScale(sx, sy);
            target.draw(sprite);
        };
        const sf::Vector2f tl{fx + 10.0f, fy + 10.0f};
        const sf::Vector2f bl{fx + 10.0f, fb - 10.0f};
        const sf::Vector2f tm{1055.0f, fy - 1.0f};
        const sf::Vector2f bm{1055.0f, fb + 1.0f};

        stampPocket(cornerCavityTex, tl, 0.5f, 0.5f);
        stampPocket(cornerCavityTex, bl, 0.5f, -0.5f);
        stampPocket(sideCavityTex, tm, 0.5f, 0.5f);
        stampPocket(sideCavityTex, bm, 0.5f, -0.5f);
        stampPocket(cornerRimTex, tl, 0.5f, 0.5f);
        stampPocket(cornerRimTex, bl, 0.5f, -0.5f);
        stampPocket(sideRimTex, tm, 0.5f, 0.5f);
        stampPocket(sideRimTex, bm, 0.5f, -0.5f);

        // Garis bidik halus, bola putih, stik biliar, dan rack 8-Ball.
        const sf::Vector2f cuePos{786.0f, 360.0f};
        const sf::Vector2f rackApex{1002.0f, 360.0f};
        for (float x = cuePos.x + 28.0f; x < rackApex.x - 24.0f; x += 14.0f) {
            fillRect(target, {x, 359.0f, 7.0f, 2.0f}, sf::Color(255, 255, 255, 110));
        }

        drawRackPreview(target, previewTable, rackApex, 1.48f, ballTextures);
        drawBallSprite(target, ballTextures[0], cuePos, 44.0f);

        // Stik biliar di belakang bola putih.
        const sf::Vector2f tip{cuePos.x - 32.0f, cuePos.y};
        fillRect(target, {tip.x - 8.0f, tip.y - 3.0f, 8.0f, 6.0f}, sf::Color(75, 185, 235));
        fillRect(target, {tip.x - 148.0f, tip.y - 3.5f, 140.0f, 7.0f}, sf::Color(225, 205, 175));
        fillRect(target, {tip.x - 154.0f, tip.y - 3.8f, 6.0f, 7.6f}, sf::Color(190, 190, 195));
        fillRect(target, {tip.x - 224.0f, tip.y - 4.5f, 70.0f, 9.0f}, sf::Color(45, 30, 24));
    }

    void drawHeaderHUD(sf::RenderTarget& target, const MatchSession& session,
                       const sf::Font& bold, const sf::Font& regular,
                       const std::array<sf::Texture, 16>& textures,
                       sf::Vector2i mouse, bool pausePressed, bool interactive) {
        const auto& table = session.getTable();
        const auto& config = session.getConfig();
        const bool eight = config.gameType == GameType::EIGHT_BALL;
        const bool finished = session.getState() == MatchState::FINISHED;

        for (int index = 0; index < 2; ++index) {
            const float x = index == 0 ? 208.0f : 762.0f;
            const auto& player = session.getPlayer(index);
            const bool active = !finished && (index == session.getActivePlayerIndex());
            const bool isWinner = finished && (index == session.getWinnerIndex());

            fillRect(target, {x, 14.0f, 310.0f, 83.0f}, PANEL);
            fillRect(target, {x, 14.0f, 310.0f, 2.0f},
                     isWinner ? COLOR_DIAMOND : (active ? ICE : sf::Color(75, 100, 87)));
            label(target, bold, utf8(player.getName()), 23, x + 14.0f, 20.0f, INK, false, 221.0f);
            if (isWinner) {
                label(target, bold, "Menang", 16, x + 244.0f, 26.0f, COLOR_DIAMOND);
            } else if (active) {
                label(target, regular, "Giliran", 16, x + 250.0f, 26.0f, ICE);
            }

            if (!eight) continue;
            const auto group = player.getBallGroup();
            if (group == BallGroup::NONE) {
                label(target, regular, "Belum ditentukan", 17, x + 14.0f, 56.0f, MUTED);
                continue;
            }

            const bool solid = group == BallGroup::SOLID;
            label(target, regular, solid ? "Polos" : "Garis", 16, x + 14.0f, 57.0f, MUTED);
            const int first = solid ? 1 : 9;
            bool anyRemaining = false;
            for (int num = first; num < first + 7; ++num) {
                const auto* ball = table.getBall(num);
                if (ball && !ball->isPocketed()) {
                    drawBallSprite(target, textures[num], {x + 75.0f + 29.0f * (num - first), 70.0f}, 23.0f);
                    anyRemaining = true;
                }
            }
            if (!anyRemaining) {
                const auto* eightBall = table.getBall(8);
                if (eightBall && !eightBall->isPocketed()) {
                    drawBallSprite(target, textures[8], {x + 75.0f, 70.0f}, 23.0f);
                }
            }
        }

        label(target, bold, modeName(config.gameType), 22, 640.0f, 14.0f, INK, true);
        if (!eight) {
            const int lowestBall = session.getRules().getLowestActiveBall(table);
            bool anyRemaining = false;
            for (int num = 1; num <= 9; ++num) {
                const auto* ball = table.getBall(num);
                if (ball && !ball->isPocketed()) {
                    const sf::Vector2f pos{536.0f + 26.0f * (num - 1), 58.0f};
                    if (num == lowestBall && !finished) {
                        sf::CircleShape ring(13.5f);
                        ring.setOrigin(13.5f, 13.5f);
                        ring.setPosition(pos);
                        ring.setFillColor(sf::Color::Transparent);
                        ring.setOutlineThickness(2.0f);
                        ring.setOutlineColor(ICE);
                        target.draw(ring);
                    }
                    drawBallSprite(target, textures[num], pos, 23.0f);
                    anyRemaining = true;
                }
            }
            if (!anyRemaining) {
                label(target, regular, "Tidak ada bola tersisa", 16, 640.0f, 46.0f, MUTED, true);
            }
        } else {
            label(target, regular, "YouKnowBall", 16, 640.0f, 49.0f, MUTED, true);
        }

        if (config.unlimitedTime) {
            label(target, regular, "Tanpa batas", 14, 640.0f, 77.0f, MUTED, true);
        } else {
            const int sec = std::max(0, static_cast<int>(std::ceil(session.getRemainingShotTime())));
            const MatchState st = session.getState();
            const bool urgent = (sec <= 5) &&
                (st == MatchState::AIMING || st == MatchState::POWER_SETTING || st == MatchState::BALL_IN_HAND);
            const sf::Color timeColor = urgent ? DANGER_TEXT : INK;
            label(target, bold, "Waktu: " + std::to_string(sec) + " dtk", 15, 640.0f, 76.0f, timeColor, true);
        }

        // Tombol Jeda di margin kanan atas yang bebas dari lintasan meja dan power bar.
        if (!finished) {
            const sf::Vector2i btnMouse = interactive ? mouse : sf::Vector2i(-1000, -1000);
            const bool hovered = interactive && GAME_PAUSE_BUTTON.contains(
                static_cast<float>(btnMouse.x), static_cast<float>(btnMouse.y));
            fillRect(target, GAME_PAUSE_BUTTON, hovered ? ICE : CONTROL_EDGE);
            fillRect(target, {GAME_PAUSE_BUTTON.left + 1.0f, GAME_PAUSE_BUTTON.top + 1.0f,
                              GAME_PAUSE_BUTTON.width - 2.0f, GAME_PAUSE_BUTTON.height - 2.0f},
                     pausePressed ? CONTROL_PRESSED : (hovered ? CONTROL_HOVER : CONTROL));

            // Ikon dua garis vertikal jeda.
            const sf::Color iconCol = hovered ? ICE : INK;
            fillRect(target, {GAME_PAUSE_BUTTON.left + 18.0f, GAME_PAUSE_BUTTON.top + 14.0f, 4.0f, 16.0f}, iconCol);
            fillRect(target, {GAME_PAUSE_BUTTON.left + 26.0f, GAME_PAUSE_BUTTON.top + 14.0f, 4.0f, 16.0f}, iconCol);
            label(target, bold, "Jeda", 17, GAME_PAUSE_BUTTON.left + 44.0f, GAME_PAUSE_BUTTON.top + 11.0f, INK);
        }
    }

    void drawPocketTray(sf::RenderTarget& target, const MatchSession& session, const sf::Font& font,
                        const std::array<sf::Texture, 16>& textures) {
        fillRect(target, {35.0f, 151.0f, 50.0f, 457.0f}, sf::Color(65, 36, 21));
        fillRect(target, {39.0f, 178.0f, 42.0f, 426.0f}, sf::Color(11, 15, 13));
        label(target, font, "Masuk", 14, 60.0f, 152.0f, INK, true);
        int count = 0;
        const int last = session.getConfig().gameType == GameType::EIGHT_BALL ? 15 : 9;
        for (int num = 1; num <= last; ++num) {
            const auto* ball = session.getTable().getBall(num);
            if (ball && ball->isPocketed()) {
                drawBallSprite(target, textures[num], {60.0f, 198.0f + 27.0f * count++}, 23.0f);
            }
        }
        if (count == 0) fillRect(target, {53.0f, 196.0f, 14.0f, 2.0f}, sf::Color(112, 138, 126));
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
                baseColor = sf::Color(46, 204, 113);
            } else if (i < 10) {
                baseColor = sf::Color(241, 196, 15);
            } else if (i < 13) {
                baseColor = sf::Color(230, 126, 34);
            } else {
                baseColor = sf::Color(231, 76, 60);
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
        fillRect(target, {160.0f, 672.0f, 960.0f, 36.0f}, PANEL);
        fillRect(target, {160.0f, 672.0f, 960.0f, 2.0f}, sf::Color(75, 100, 87));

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
                tagColor = SUCCESS_TEXT;
                break;
            case MatchState::SIMULATING:
                phaseTag = "Simulasi";
                tagColor = MUTED;
                break;
            case MatchState::PAUSED:
                phaseTag = "Dijeda";
                tagColor = COLOR_DIAMOND;
                break;
            case MatchState::FINISHED:
                phaseTag = "Selesai";
                tagColor = COLOR_DIAMOND;
                break;
            default:
                break;
        }

        label(target, bold, phaseTag, 16, 174.0f, 680.0f, tagColor);
        label(target, regular, utf8(session.getStatusBannerText()), 16, 290.0f, 680.0f, INK, false, 600.0f);
#ifdef YKB_DEBUG
        const char* hintText = (session.getState() == MatchState::FINISHED)
                                   ? "F1 Debug   F2 Skenario   F4 Ulang"
                                   : "F1 Debug   F2 Skenario   Esc Jeda";
#else
        const char* hintText = (session.getState() == MatchState::FINISHED)
                                   ? "Pertandingan selesai"
                                   : "Esc Jeda   Space Batal power";
#endif
        labelRight(target, regular, hintText, 14, 1106.0f, 681.0f, MUTED, 260.0f);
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
        ring.setOutlineColor(valid ? ICE : DANGER_TEXT);
        target.draw(ring);
    }

} // namespace RenderHelpers

ScreenManager::ScreenManager(MatchSession& session)
    : matchSession(session),
      storageManager(nullptr),
      audioManager(nullptr),
      activeSettings(nullptr),
      currentScreen(ScreenType::MAIN_MENU),
      previousScreen(ScreenType::MAIN_MENU),
      settingsReturnScreen(ScreenType::MAIN_MENU),
      pauseModal(PauseModal::NONE),
      mousePosition(-1000, -1000),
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

    RenderHelpers::buildPocketTexturePair(cornerCavityTexture, cornerRimTexture, false);
    RenderHelpers::buildPocketTexturePair(sideCavityTexture, sideRimTexture, true);
    RenderHelpers::buildDiamondSeparatorTexture(diamondSeparatorTexture);
    previewTable.setFixedRackSeed(202601u);
    previewTable.resetBalls(GameType::EIGHT_BALL);
}

void ScreenManager::configureServices(StorageManager* storage,
                                      AudioManager* audio,
                                      const AppSettings* settings,
                                      ApplySettingsCallback applySettingsCb,
                                      ExitCallback exitCb) {
    storageManager = storage;
    audioManager = audio;
    activeSettings = settings;
    onApplySettings = std::move(applySettingsCb);
    onRequestExit = std::move(exitCb);
    if (activeSettings) {
        settingsDraft = *activeSettings;
    }
    syncMusicForScreen();
}

void ScreenManager::syncMusicForScreen() const {
    if (!audioManager) {
        return;
    }
    const bool inGameplayContext =
        (currentScreen == ScreenType::GAME) ||
        (currentScreen == ScreenType::PAUSE) ||
        (currentScreen == ScreenType::RESULT) ||
        (currentScreen == ScreenType::SETTINGS && settingsReturnScreen == ScreenType::PAUSE);

    audioManager->setMusicContext(inGameplayContext
                                      ? AudioManager::MusicTrack::GAMEPLAY
                                      : AudioManager::MusicTrack::MAIN_MENU);
}

void ScreenManager::setScreen(ScreenType screen) {
    previousScreen = currentScreen;
    currentScreen = screen;
    focusedControl = 0;
    pressedControl = -1;
    activeSettingsSlider = -1;
    pauseModal = PauseModal::NONE;
#ifdef YKB_DEBUG
    debugScenarioModalOpen = false;
    debugPressedControl = -1;
#endif

    if (screen != ScreenType::PAUSE && screen != ScreenType::RESULT) {
        pocketAnimations.clear();
    }

    if (screen == ScreenType::MAIN_MENU) {
        previewTable.resetBalls(GameType::EIGHT_BALL);
    } else if (screen == ScreenType::HISTORY) {
        refreshHistoryData();
    } else if (screen == ScreenType::SETTINGS) {
        settingsReturnScreen = (previousScreen == ScreenType::PAUSE)
                                   ? ScreenType::PAUSE
                                   : ScreenType::MAIN_MENU;
        settingsDraft = activeSettings ? *activeSettings : AppSettings();
        settingsStatusMessage.clear();
        settingsStatusIsError = false;
    } else if (screen == ScreenType::HOW_TO_PLAY) {
        helpTabIndex = 0;
    }

    syncMusicForScreen();
}

ScreenType ScreenManager::getCurrentScreen() const {
    return currentScreen;
}

void ScreenManager::beginSetup(GameType mode) {
    setupConfig = MatchConfig();
    setupConfig.gameType = mode;
    setupConfig.timeLimitSeconds = 30;
    setupConfig.unlimitedTime = false;
    setupNames = {};
    setupError.clear();
    previewTable.resetBalls(mode);
    setScreen(ScreenType::MATCH_SETUP);
}

void ScreenManager::refreshHistoryData() {
    historyEntries.clear();
    historyReadFailed = false;
    historyErrorText.clear();
    historyScrollOffset = 0;
    historySelectedIndex = -1;
    historyDetailIndex = -1;

    if (!storageManager) {
        return;
    }

    historyEntries = storageManager->loadMatchHistory();
    historyReadFailed = storageManager->didLastHistoryReadFail();
    historyErrorText = storageManager->getLastErrorMessage();
    if (!historyEntries.empty()) {
        historySelectedIndex = 0;
    }
}

void ScreenManager::openSettingsFrom(ScreenType origin) {
    settingsReturnScreen = origin;
    settingsDraft = activeSettings ? *activeSettings : AppSettings();
    settingsStatusMessage.clear();
    settingsStatusIsError = false;
    activeSettingsSlider = -1;
    previousScreen = currentScreen;
    currentScreen = ScreenType::SETTINGS;
    focusedControl = 0;
    pressedControl = -1;
    syncMusicForScreen();
}

void ScreenManager::openPauseMenu() {
    if (matchSession.getState() == MatchState::FINISHED) {
        return;
    }
    matchSession.pauseMatch();
    previousScreen = currentScreen;
    currentScreen = ScreenType::PAUSE;
    pauseModal = PauseModal::NONE;
    focusedControl = 0;
    pressedControl = -1;
    syncMusicForScreen();
}

void ScreenManager::resumeFromPause() {
    matchSession.resumeMatch();
    previousScreen = currentScreen;
    currentScreen = ScreenType::GAME;
    pauseModal = PauseModal::NONE;
    focusedControl = 0;
    pressedControl = -1;
    syncMusicForScreen();
}

void ScreenManager::handleEvent(const sf::Event& event, const sf::Vector2f& logicalMousePosition) {
    const bool inBounds = (logicalMousePosition.x >= 0.0f && logicalMousePosition.x <= 1280.0f &&
                           logicalMousePosition.y >= 0.0f && logicalMousePosition.y <= 720.0f);

    if (event.type == sf::Event::MouseMoved ||
        event.type == sf::Event::MouseButtonPressed ||
        event.type == sf::Event::MouseButtonReleased ||
        event.type == sf::Event::MouseWheelScrolled) {
        if (inBounds) {
            mousePosition = sf::Vector2i(
                static_cast<int>(logicalMousePosition.x),
                static_cast<int>(logicalMousePosition.y)
            );
        } else {
            mousePosition = sf::Vector2i(-1000, -1000);
        }
    }

    if (event.type == sf::Event::LostFocus) {
        pressedControl = -1;
        activeSettingsSlider = -1;
        swallowNextMouseRelease = false;
#ifdef YKB_DEBUG
        debugPressedControl = -1;
#endif
        if (currentScreen == ScreenType::GAME) {
            matchSession.handleInputEvent(event, logicalMousePosition);
        }
        return;
    }

    if (swallowNextMouseRelease &&
        event.type == sf::Event::MouseButtonReleased &&
        event.mouseButton.button == sf::Mouse::Left) {
        swallowNextMouseRelease = false;
        pressedControl = -1;
        activeSettingsSlider = -1;
        return;
    }
    if (event.type == sf::Event::MouseButtonPressed && event.mouseButton.button == sf::Mouse::Left) {
        swallowNextMouseRelease = false;
    }

    switch (currentScreen) {
        case ScreenType::MAIN_MENU:
            handleMainMenuEvent(event, logicalMousePosition, inBounds);
            break;
        case ScreenType::MATCH_SETUP:
            handleSetupEvent(event, logicalMousePosition, inBounds);
            break;
        case ScreenType::GAME:
            handleGameEvent(event, logicalMousePosition, inBounds);
            break;
        case ScreenType::PAUSE:
            handlePauseEvent(event, logicalMousePosition, inBounds);
            break;
        case ScreenType::RESULT:
            handleResultEvent(event, logicalMousePosition, inBounds);
            break;
        case ScreenType::HISTORY:
            handleHistoryEvent(event, logicalMousePosition, inBounds);
            break;
        case ScreenType::SETTINGS:
            handleSettingsEvent(event, logicalMousePosition, inBounds);
            break;
        case ScreenType::HOW_TO_PLAY:
            handleHowToPlayEvent(event, logicalMousePosition, inBounds);
            break;
        case ScreenType::EXIT_CONFIRM:
            handleExitConfirmEvent(event, logicalMousePosition, inBounds);
            break;
    }
}

void ScreenManager::handleMainMenuEvent(const sf::Event& event, sf::Vector2f mouse, bool inBounds) {
    using namespace RenderHelpers;

    auto activate = [&](int id) {
        if (audioManager) audioManager->playSfx(SoundType::UI_CLICK);
        switch (id) {
            case MENU_PLAY_8:
                beginSetup(GameType::EIGHT_BALL);
                break;
            case MENU_PLAY_9:
                beginSetup(GameType::NINE_BALL);
                break;
            case MENU_HISTORY:
                openHistory();
                break;
            case MENU_SETTINGS:
                openSettingsFrom(ScreenType::MAIN_MENU);
                break;
            case MENU_HOW_TO_PLAY:
                openHowToPlay();
                break;
            case MENU_EXIT:
                setScreen(ScreenType::EXIT_CONFIRM);
                break;
            default:
                break;
        }
    };

    if ((event.type == sf::Event::MouseButtonPressed || event.type == sf::Event::MouseButtonReleased) &&
        event.mouseButton.button == sf::Mouse::Left) {
        int hit = -1;
        if (inBounds) {
            for (int i = 0; i < MENU_COUNT; ++i) {
                if (MAIN_MENU_RECTS[i].contains(mouse)) {
                    hit = i;
                    break;
                }
            }
        }
        if (event.type == sf::Event::MouseButtonPressed) {
            pressedControl = hit;
            if (hit >= 0) focusedControl = hit;
        } else {
            const bool fire = (hit >= 0 && hit == pressedControl);
            pressedControl = -1;
            if (fire) activate(hit);
        }
    } else if (event.type == sf::Event::KeyPressed) {
        const auto key = event.key.code;
        if (key == sf::Keyboard::Escape) {
            setScreen(ScreenType::EXIT_CONFIRM);
        } else if (key == sf::Keyboard::Tab || key == sf::Keyboard::Down || key == sf::Keyboard::Up) {
            const int step = (key == sf::Keyboard::Up || (key == sf::Keyboard::Tab && event.key.shift)) ? -1 : 1;
            focusedControl = (focusedControl + step + MENU_COUNT) % MENU_COUNT;
        } else if (key == sf::Keyboard::Return || key == sf::Keyboard::Space) {
            if (focusedControl >= 0 && focusedControl < MENU_COUNT) {
                activate(focusedControl);
            }
        }
    }
}

void ScreenManager::activateSetupControl(int id) {
    using namespace RenderHelpers;

    if (id == SETUP_LOCAL || id == SETUP_BOT) {
        const OpponentType nextOpponent = (id == SETUP_LOCAL) ? OpponentType::LOCAL_PLAYER : OpponentType::BOT;
        if (nextOpponent != setupConfig.opponentType) {
            if (audioManager) audioManager->playSfx(SoundType::UI_CHANGE);
            setupConfig.opponentType = nextOpponent;
        }
        if (id == SETUP_BOT) {
            setupConfig.playerNames[1] = "Bot Easy";
        }
        setupError.clear();
    } else if (id >= SETUP_FIRST_TIMER && id < SETUP_BACK) {
        const int nextTime = TIME_OPTIONS[id - SETUP_FIRST_TIMER];
        const bool nextUnlimited = (nextTime == 0);
        if (nextTime != setupConfig.timeLimitSeconds || nextUnlimited != setupConfig.unlimitedTime) {
            if (audioManager) audioManager->playSfx(SoundType::UI_CHANGE);
            setupConfig.timeLimitSeconds = nextTime;
            setupConfig.unlimitedTime = nextUnlimited;
        }
    } else if (id == SETUP_BACK) {
        if (audioManager) audioManager->playSfx(SoundType::UI_CLICK);
        setScreen(ScreenType::MAIN_MENU);
    } else if (id == SETUP_START) {
        if (audioManager) audioManager->playSfx(SoundType::UI_CLICK);
        const int requiredNames = (setupConfig.opponentType == OpponentType::BOT) ? 1 : 2;
        for (int i = 0; i < requiredNames; ++i) {
            setupConfig.playerNames[i] = trimmedName(setupNames[i]);
            if (setupConfig.playerNames[i].empty()) {
                setupError = (i == 0) ? "Isi nama pemain 1." : "Isi nama pemain 2.";
                focusedControl = SETUP_NAME1 + i;
                return;
            }
        }
        if (setupConfig.opponentType == OpponentType::BOT) {
            setupConfig.playerNames[1] = "Bot Easy";
        }
        if (matchSession.startMatch(setupConfig)) {
            setScreen(ScreenType::GAME);
        } else {
            setupError = "Pertandingan tidak dapat dimulai.";
        }
    }
}

void ScreenManager::handleSetupEvent(const sf::Event& event, sf::Vector2f mouse, bool inBounds) {
    using namespace RenderHelpers;
    const bool bot = (setupConfig.opponentType == OpponentType::BOT);
    auto enabled = [bot](int id) { return !bot || id != SETUP_NAME2; };

    if ((event.type == sf::Event::MouseButtonPressed || event.type == sf::Event::MouseButtonReleased) &&
        event.mouseButton.button == sf::Mouse::Left) {
        int hit = -1;
        if (inBounds) {
            for (int i = 0; i < SETUP_COUNT; ++i) {
                if (enabled(i) && SETUP_CONTROLS[i].contains(mouse)) {
                    hit = i;
                    break;
                }
            }
        }
        if (event.type == sf::Event::MouseButtonPressed) {
            pressedControl = hit;
            focusedControl = hit;
        } else {
            const bool fire = (hit >= 0 && hit == pressedControl);
            pressedControl = -1;
            if (fire && hit != SETUP_NAME1 && hit != SETUP_NAME2) {
                activateSetupControl(hit);
            }
        }
    } else if (event.type == sf::Event::KeyPressed) {
        const auto key = event.key.code;
        if (key == sf::Keyboard::Escape) {
            setScreen(ScreenType::MAIN_MENU);
        } else if (key == sf::Keyboard::Tab) {
            const int step = event.key.shift ? -1 : 1;
            do {
                focusedControl = (focusedControl < 0)
                    ? (step > 0 ? 0 : SETUP_COUNT - 1)
                    : (focusedControl + step + SETUP_COUNT) % SETUP_COUNT;
            } while (!enabled(focusedControl));
        } else if (focusedControl >= 0 && enabled(focusedControl)) {
            const bool isField = (focusedControl == SETUP_NAME1 || focusedControl == SETUP_NAME2);
            if (key == sf::Keyboard::Return && isField) {
                focusedControl = (focusedControl == SETUP_NAME1 && !bot) ? SETUP_NAME2 : SETUP_FIRST_TIMER;
            } else if (key == sf::Keyboard::Return || (key == sf::Keyboard::Space && !isField)) {
                activateSetupControl(focusedControl);
            }
        }
    } else if (event.type == sf::Event::TextEntered &&
               (focusedControl == SETUP_NAME1 || focusedControl == SETUP_NAME2) &&
               enabled(focusedControl)) {
        auto& name = setupNames[focusedControl - SETUP_NAME1];
        const auto c = event.text.unicode;
        if (c == 8 && !name.isEmpty()) {
            name.erase(name.getSize() - 1, 1);
        } else if (c >= 32 && (c < 127 || c >= 160) && c <= 0x10FFFF &&
                   (c < 0xD800 || c > 0xDFFF) &&
                   fontRegular.getGlyph(c, 19, false).advance > 0 &&
                   name.getSize() < 18) {
            name += sf::String(c);
        }
        setupError.clear();
    }
}

void ScreenManager::handleGameEvent(const sf::Event& event, sf::Vector2f mouse, bool inBounds) {
    using namespace RenderHelpers;

#ifdef YKB_DEBUG
    if (debugScenarioModalOpen) {
        handleDebugScenarioEvent(event, mouse, inBounds);
        return;
    }
#endif

    if (event.type == sf::Event::KeyPressed) {
        if (event.key.code == sf::Keyboard::Escape) {
            if (matchSession.getState() != MatchState::FINISHED) {
                openPauseMenu();
            }
            return;
        }
#ifdef YKB_DEBUG
        if (handleDebugKey(event.key.code)) {
            return;
        }
#endif
    }

    if (event.type == sf::Event::MouseButtonPressed && event.mouseButton.button == sf::Mouse::Left) {
        if (!inBounds) {
            return;
        }
        if (matchSession.getState() != MatchState::FINISHED && GAME_PAUSE_BUTTON.contains(mouse)) {
            pressedControl = GAME_PAUSE_ID;
            return;
        }
    } else if (event.type == sf::Event::MouseButtonReleased && event.mouseButton.button == sf::Mouse::Left) {
        if (pressedControl == GAME_PAUSE_ID) {
            pressedControl = -1;
            if (inBounds && GAME_PAUSE_BUTTON.contains(mouse) &&
                matchSession.getState() != MatchState::FINISHED) {
                if (audioManager) audioManager->playSfx(SoundType::UI_CLICK);
                openPauseMenu();
            }
            return;
        }
        if (!inBounds && !matchSession.isSettingPower()) {
            return;
        }
    } else if (event.type == sf::Event::MouseMoved && !inBounds && !matchSession.isSettingPower()) {
        return;
    }

    matchSession.handleInputEvent(event, mouse);
}

void ScreenManager::handlePauseEvent(const sf::Event& event, sf::Vector2f mouse, bool inBounds) {
    using namespace RenderHelpers;

    if (pauseModal != PauseModal::NONE) {
        auto activateConfirm = [&](int id) {
            if (audioManager) audioManager->playSfx(SoundType::UI_CLICK);
            if (id == 0) {
                pauseModal = PauseModal::NONE;
                focusedControl = 0;
                pressedControl = -1;
            } else if (pauseModal == PauseModal::CONFIRM_RESTART) {
                matchSession.restartMatch();
                pocketAnimations.clear();
                pauseModal = PauseModal::NONE;
                previousScreen = currentScreen;
                currentScreen = ScreenType::GAME;
                focusedControl = 0;
                pressedControl = -1;
            } else if (pauseModal == PauseModal::CONFIRM_MAIN_MENU) {
                matchSession.abortMatch();
                setScreen(ScreenType::MAIN_MENU);
            }
        };

        if ((event.type == sf::Event::MouseButtonPressed || event.type == sf::Event::MouseButtonReleased) &&
            event.mouseButton.button == sf::Mouse::Left) {
            int hit = -1;
            if (inBounds) {
                for (int i = 0; i < 2; ++i) {
                    if (PAUSE_CONFIRM_BUTTONS[i].contains(mouse)) {
                        hit = i;
                        break;
                    }
                }
            }
            if (event.type == sf::Event::MouseButtonPressed) {
                pressedControl = hit;
                if (hit >= 0) focusedControl = hit;
            } else {
                const bool fire = (hit >= 0 && hit == pressedControl);
                pressedControl = -1;
                if (fire) activateConfirm(hit);
            }
        } else if (event.type == sf::Event::KeyPressed) {
            const auto key = event.key.code;
            if (key == sf::Keyboard::Escape) {
                pauseModal = PauseModal::NONE;
                focusedControl = 0;
                pressedControl = -1;
            } else if (key == sf::Keyboard::Tab || key == sf::Keyboard::Left || key == sf::Keyboard::Right) {
                focusedControl = (focusedControl + 1) % 2;
            } else if (key == sf::Keyboard::Return || key == sf::Keyboard::Space) {
                activateConfirm(focusedControl % 2);
            }
        }
        return;
    }

    auto activatePause = [&](int id) {
        if (audioManager) audioManager->playSfx(SoundType::UI_CLICK);
        switch (id) {
            case 0:
                resumeFromPause();
                break;
            case 1:
                openSettingsFrom(ScreenType::PAUSE);
                break;
            case 2:
                pauseModal = PauseModal::CONFIRM_RESTART;
                focusedControl = 0;
                pressedControl = -1;
                break;
            case 3:
                pauseModal = PauseModal::CONFIRM_MAIN_MENU;
                focusedControl = 0;
                pressedControl = -1;
                break;
            default:
                break;
        }
    };

    if ((event.type == sf::Event::MouseButtonPressed || event.type == sf::Event::MouseButtonReleased) &&
        event.mouseButton.button == sf::Mouse::Left) {
        int hit = -1;
        if (inBounds) {
            for (int i = 0; i < 4; ++i) {
                if (PAUSE_BUTTONS[i].contains(mouse)) {
                    hit = i;
                    break;
                }
            }
        }
        if (event.type == sf::Event::MouseButtonPressed) {
            pressedControl = hit;
            if (hit >= 0) focusedControl = hit;
        } else {
            const bool fire = (hit >= 0 && hit == pressedControl);
            pressedControl = -1;
            if (fire) activatePause(hit);
        }
    } else if (event.type == sf::Event::KeyPressed) {
        const auto key = event.key.code;
        if (key == sf::Keyboard::Escape) {
            resumeFromPause();
        } else if (key == sf::Keyboard::Tab || key == sf::Keyboard::Down || key == sf::Keyboard::Up) {
            const int step = (key == sf::Keyboard::Up || (key == sf::Keyboard::Tab && event.key.shift)) ? -1 : 1;
            focusedControl = (focusedControl + step + 4) % 4;
        } else if (key == sf::Keyboard::Return || key == sf::Keyboard::Space) {
            activatePause(focusedControl % 4);
        }
    }
}

void ScreenManager::handleResultEvent(const sf::Event& event, sf::Vector2f mouse, bool inBounds) {
    using namespace RenderHelpers;

#ifdef YKB_DEBUG
    if (debugScenarioModalOpen) {
        handleDebugScenarioEvent(event, mouse, inBounds);
        return;
    }
    if (event.type == sf::Event::KeyPressed) {
        if (event.key.code == sf::Keyboard::F2) {
            debugScenarioModalOpen = true;
            debugPressedControl = -1;
            const int activeIdx = matchSession.getActiveDebugScenarioIndex();
            if (activeIdx >= 0) {
                debugSelectedScenario = activeIdx;
            }
            return;
        }
        if (event.key.code == sf::Keyboard::F4) {
            if (matchSession.reloadDebugScenario()) {
                pocketAnimations.clear();
                setScreen(ScreenType::GAME);
            }
            return;
        }
    }
#endif

    auto activateResult = [&](int id) {
        if (audioManager) audioManager->playSfx(SoundType::UI_CLICK);
        if (id == 0) {
            if (matchSession.rematch()) {
                setScreen(ScreenType::GAME);
            }
        } else {
            setScreen(ScreenType::MAIN_MENU);
        }
    };

    if ((event.type == sf::Event::MouseButtonPressed || event.type == sf::Event::MouseButtonReleased) &&
        event.mouseButton.button == sf::Mouse::Left) {
        int hit = -1;
        if (inBounds) {
            for (int i = 0; i < 2; ++i) {
                if (RESULT_BUTTONS[i].contains(mouse)) {
                    hit = i;
                    break;
                }
            }
        }
        if (event.type == sf::Event::MouseButtonPressed) {
            pressedControl = hit;
            if (hit >= 0) focusedControl = hit;
        } else {
            const bool fire = (hit >= 0 && hit == pressedControl);
            pressedControl = -1;
            if (fire) activateResult(hit);
        }
    } else if (event.type == sf::Event::KeyPressed) {
        const auto key = event.key.code;
        if (key == sf::Keyboard::Escape) {
            setScreen(ScreenType::MAIN_MENU);
        } else if (key == sf::Keyboard::Tab || key == sf::Keyboard::Left || key == sf::Keyboard::Right) {
            focusedControl = (focusedControl + 1) % 2;
        } else if (key == sf::Keyboard::Return || key == sf::Keyboard::Space) {
            activateResult(focusedControl % 2);
        }
    }
}

void ScreenManager::handleHistoryEvent(const sf::Event& event, sf::Vector2f mouse, bool inBounds) {
    using namespace RenderHelpers;

    if (historyDetailIndex >= 0) {
        if ((event.type == sf::Event::MouseButtonPressed || event.type == sf::Event::MouseButtonReleased) &&
            event.mouseButton.button == sf::Mouse::Left) {
            int hit = -1;
            if (inBounds) {
                if (HISTORY_DETAIL_TOP_BACK.contains(mouse)) hit = 0;
                else if (HISTORY_DETAIL_BOTTOM_BACK.contains(mouse)) hit = 1;
            }
            if (event.type == sf::Event::MouseButtonPressed) {
                pressedControl = hit;
                if (hit >= 0) focusedControl = hit;
            } else {
                const bool fire = (hit >= 0 && hit == pressedControl);
                pressedControl = -1;
                if (fire) {
                    if (audioManager) audioManager->playSfx(SoundType::UI_CLICK);
                    historyDetailIndex = -1;
                    focusedControl = 0;
                }
            }
        } else if (event.type == sf::Event::KeyPressed) {
            const auto key = event.key.code;
            if (key == sf::Keyboard::Escape || key == sf::Keyboard::BackSpace ||
                key == sf::Keyboard::Return || key == sf::Keyboard::Space) {
                historyDetailIndex = -1;
                focusedControl = 0;
            }
        }
        return;
    }

    const int total = static_cast<int>(historyEntries.size());
    const int maxScroll = std::max(0, total - HISTORY_VISIBLE_ROWS);

    if (event.type == sf::Event::MouseWheelScrolled && inBounds && maxScroll > 0) {
        const int delta = (event.mouseWheelScroll.delta > 0.0f) ? -1 : 1;
        historyScrollOffset = std::max(0, std::min(maxScroll, historyScrollOffset + delta));
        return;
    }

    if ((event.type == sf::Event::MouseButtonPressed || event.type == sf::Event::MouseButtonReleased) &&
        event.mouseButton.button == sf::Mouse::Left) {
        int hit = -1;
        if (inBounds) {
            if (HISTORY_BACK_BTN.contains(mouse)) {
                hit = 0;
            } else if (historyReadFailed && HISTORY_RETRY_BTN.contains(mouse)) {
                hit = 1;
            } else if (!historyReadFailed && historyEntries.empty() && HISTORY_EMPTY_CTA.contains(mouse)) {
                hit = 2;
            } else if (!historyReadFailed && !historyEntries.empty()) {
                for (int r = 0; r < HISTORY_VISIBLE_ROWS; ++r) {
                    const int idx = historyScrollOffset + r;
                    if (idx >= total) break;
                    if (historyRowRect(r).contains(mouse)) {
                        hit = 10 + idx;
                        break;
                    }
                }
            }
        }
        if (event.type == sf::Event::MouseButtonPressed) {
            pressedControl = hit;
            if (hit >= 10) {
                historySelectedIndex = hit - 10;
            }
        } else {
            const bool fire = (hit >= 0 && hit == pressedControl);
            pressedControl = -1;
            if (fire) {
                if (audioManager) audioManager->playSfx(SoundType::UI_CLICK);
                if (hit == 0) {
                    setScreen(ScreenType::MAIN_MENU);
                } else if (hit == 1) {
                    refreshHistoryData();
                } else if (hit == 2) {
                    beginSetup(GameType::EIGHT_BALL);
                } else if (hit >= 10) {
                    historySelectedIndex = hit - 10;
                    historyDetailIndex = hit - 10;
                    focusedControl = 0;
                }
            }
        }
    } else if (event.type == sf::Event::KeyPressed) {
        const auto key = event.key.code;
        if (key == sf::Keyboard::Escape) {
            setScreen(ScreenType::MAIN_MENU);
        } else if (!historyReadFailed && !historyEntries.empty()) {
            if (key == sf::Keyboard::Down) {
                historySelectedIndex = std::min(total - 1, historySelectedIndex + 1);
                if (historySelectedIndex >= historyScrollOffset + HISTORY_VISIBLE_ROWS) {
                    historyScrollOffset = historySelectedIndex - HISTORY_VISIBLE_ROWS + 1;
                }
            } else if (key == sf::Keyboard::Up) {
                historySelectedIndex = std::max(0, historySelectedIndex - 1);
                if (historySelectedIndex < historyScrollOffset) {
                    historyScrollOffset = historySelectedIndex;
                }
            } else if (key == sf::Keyboard::Return || key == sf::Keyboard::Space) {
                if (historySelectedIndex >= 0 && historySelectedIndex < total) {
                    historyDetailIndex = historySelectedIndex;
                    focusedControl = 0;
                }
            }
        } else if (historyReadFailed && (key == sf::Keyboard::Return || key == sf::Keyboard::Space)) {
            refreshHistoryData();
        }
    }
}

void ScreenManager::updateSettingsSliderFromMouse(int sliderIndex, float mouseX) {
    using namespace RenderHelpers;
    if (sliderIndex < SET_MUSIC || sliderIndex > SET_SENS) {
        return;
    }
    const sf::FloatRect& box = SETTINGS_RECTS[sliderIndex];
    const float trackX = box.left + 8.0f;
    const float trackW = box.width - 16.0f;
    const float t = std::max(0.0f, std::min(1.0f, (mouseX - trackX) / trackW));

    if (sliderIndex == SET_MUSIC) {
        settingsDraft.musicVolume = std::round(t * 100.0f);
        if (audioManager) {
            audioManager->setMusicVolume(settingsDraft.musicVolume);
        }
    } else if (sliderIndex == SET_SFX) {
        settingsDraft.sfxVolume = std::round(t * 100.0f);
        if (audioManager) {
            audioManager->setSfxVolume(settingsDraft.sfxVolume);
        }
    } else if (sliderIndex == SET_SENS) {
        const float raw = 0.20f + t * (2.50f - 0.20f);
        settingsDraft.mouseSensitivity = std::round(raw * 20.0f) / 20.0f;
    }
    settingsStatusMessage.clear();
    settingsStatusIsError = false;
}

void ScreenManager::handleSettingsEvent(const sf::Event& event, sf::Vector2f mouse, bool inBounds) {
    using namespace RenderHelpers;

    auto closeWithoutSaving = [&]() {
        if (activeSettings) {
            settingsDraft = *activeSettings;
            if (audioManager) {
                audioManager->applySettings(*activeSettings);
            }
        }
        activeSettingsSlider = -1;
        previousScreen = currentScreen;
        currentScreen = settingsReturnScreen;
        focusedControl = 0;
        pressedControl = -1;
        syncMusicForScreen();
    };

    auto commitAndClose = [&]() {
        if (audioManager) audioManager->playSfx(SoundType::UI_CLICK);
        std::string error;
        bool ok = true;
        if (onApplySettings) {
            ok = onApplySettings(settingsDraft, error);
        } else {
            if (audioManager) audioManager->applySettings(settingsDraft);
            matchSession.setMouseSensitivity(settingsDraft.mouseSensitivity);
        }
        if (!ok) {
            settingsStatusMessage = error.empty() ? "Gagal menyimpan pengaturan ke file lokal." : error;
            settingsStatusIsError = true;
            return;
        }
        settingsStatusMessage.clear();
        settingsStatusIsError = false;
        activeSettingsSlider = -1;
        previousScreen = currentScreen;
        currentScreen = settingsReturnScreen;
        focusedControl = 0;
        pressedControl = -1;
        syncMusicForScreen();
    };

    if (event.type == sf::Event::MouseMoved && activeSettingsSlider >= 0) {
        updateSettingsSliderFromMouse(activeSettingsSlider, mouse.x);
        return;
    }

    if ((event.type == sf::Event::MouseButtonPressed || event.type == sf::Event::MouseButtonReleased) &&
        event.mouseButton.button == sf::Mouse::Left) {
        int hit = -1;
        if (inBounds) {
            for (int i = 0; i < SET_COUNT; ++i) {
                if (SETTINGS_RECTS[i].contains(mouse)) {
                    hit = i;
                    break;
                }
            }
        }
        if (event.type == sf::Event::MouseButtonPressed) {
            pressedControl = hit;
            if (hit >= 0) focusedControl = hit;
            if (hit >= SET_MUSIC && hit <= SET_SENS) {
                activeSettingsSlider = hit;
                updateSettingsSliderFromMouse(hit, mouse.x);
            }
        } else {
            if (activeSettingsSlider >= 0) {
                const int releasedSlider = activeSettingsSlider;
                activeSettingsSlider = -1;
                pressedControl = -1;
                if (releasedSlider == SET_SFX && audioManager) {
                    audioManager->playSfx(SoundType::UI_CHANGE);
                }
                return;
            }
            const bool fire = (hit >= 0 && hit == pressedControl);
            pressedControl = -1;
            if (fire) {
                if (hit == SET_WINDOWED) {
                    if (settingsDraft.displayMode != DisplayMode::WINDOWED) {
                        if (audioManager) audioManager->playSfx(SoundType::UI_CHANGE);
                        settingsDraft.displayMode = DisplayMode::WINDOWED;
                    }
                } else if (hit == SET_FULLSCREEN) {
                    if (settingsDraft.displayMode != DisplayMode::FULLSCREEN) {
                        if (audioManager) audioManager->playSfx(SoundType::UI_CHANGE);
                        settingsDraft.displayMode = DisplayMode::FULLSCREEN;
                    }
                } else if (hit == SET_CANCEL) {
                    if (audioManager) audioManager->playSfx(SoundType::UI_CLICK);
                    closeWithoutSaving();
                } else if (hit == SET_SAVE) {
                    commitAndClose();
                }
            }
        }
    } else if (event.type == sf::Event::KeyPressed) {
        const auto key = event.key.code;
        if (key == sf::Keyboard::Escape) {
            closeWithoutSaving();
        } else if (key == sf::Keyboard::Tab || key == sf::Keyboard::Down || key == sf::Keyboard::Up) {
            const int step = (key == sf::Keyboard::Up || (key == sf::Keyboard::Tab && event.key.shift)) ? -1 : 1;
            focusedControl = (focusedControl + step + SET_COUNT) % SET_COUNT;
        } else if (key == sf::Keyboard::Left || key == sf::Keyboard::Right) {
            const float dir = (key == sf::Keyboard::Right) ? 1.0f : -1.0f;
            if (focusedControl == SET_MUSIC) {
                settingsDraft.musicVolume = std::max(0.0f, std::min(100.0f, settingsDraft.musicVolume + 5.0f * dir));
                if (audioManager) audioManager->setMusicVolume(settingsDraft.musicVolume);
            } else if (focusedControl == SET_SFX) {
                settingsDraft.sfxVolume = std::max(0.0f, std::min(100.0f, settingsDraft.sfxVolume + 5.0f * dir));
                if (audioManager) {
                    audioManager->setSfxVolume(settingsDraft.sfxVolume);
                    audioManager->playSfx(SoundType::UI_CHANGE);
                }
            } else if (focusedControl == SET_SENS) {
                settingsDraft.mouseSensitivity = std::max(0.20f, std::min(2.50f, settingsDraft.mouseSensitivity + 0.10f * dir));
                settingsDraft.mouseSensitivity = std::round(settingsDraft.mouseSensitivity * 20.0f) / 20.0f;
            } else if (focusedControl == SET_WINDOWED || focusedControl == SET_FULLSCREEN) {
                focusedControl = (focusedControl == SET_WINDOWED) ? SET_FULLSCREEN : SET_WINDOWED;
            } else if (focusedControl == SET_CANCEL || focusedControl == SET_SAVE) {
                focusedControl = (focusedControl == SET_CANCEL) ? SET_SAVE : SET_CANCEL;
            }
        } else if (key == sf::Keyboard::Return || key == sf::Keyboard::Space) {
            if (focusedControl == SET_WINDOWED) {
                if (settingsDraft.displayMode != DisplayMode::WINDOWED) {
                    if (audioManager) audioManager->playSfx(SoundType::UI_CHANGE);
                    settingsDraft.displayMode = DisplayMode::WINDOWED;
                }
            } else if (focusedControl == SET_FULLSCREEN) {
                if (settingsDraft.displayMode != DisplayMode::FULLSCREEN) {
                    if (audioManager) audioManager->playSfx(SoundType::UI_CHANGE);
                    settingsDraft.displayMode = DisplayMode::FULLSCREEN;
                }
            } else if (focusedControl == SET_CANCEL) {
                if (audioManager) audioManager->playSfx(SoundType::UI_CLICK);
                closeWithoutSaving();
            } else if (focusedControl == SET_SAVE) {
                commitAndClose();
            }
        }
    }
}

void ScreenManager::handleHowToPlayEvent(const sf::Event& event, sf::Vector2f mouse, bool inBounds) {
    using namespace RenderHelpers;

    auto activateHelp = [&](int id) {
        if (id >= 0 && id < HELP_TAB_COUNT) {
            if (helpTabIndex != id) {
                if (audioManager) audioManager->playSfx(SoundType::UI_CHANGE);
                helpTabIndex = id;
            }
        } else if (id == HELP_BACK_ID) {
            if (audioManager) audioManager->playSfx(SoundType::UI_CLICK);
            setScreen(ScreenType::MAIN_MENU);
        }
    };

    if ((event.type == sf::Event::MouseButtonPressed || event.type == sf::Event::MouseButtonReleased) &&
        event.mouseButton.button == sf::Mouse::Left) {
        int hit = -1;
        if (inBounds) {
            for (int i = 0; i < 4; ++i) {
                if (HELP_RECTS[i].contains(mouse)) {
                    hit = i;
                    break;
                }
            }
        }
        if (event.type == sf::Event::MouseButtonPressed) {
            pressedControl = hit;
            if (hit >= 0) focusedControl = hit;
        } else {
            const bool fire = (hit >= 0 && hit == pressedControl);
            pressedControl = -1;
            if (fire) activateHelp(hit);
        }
    } else if (event.type == sf::Event::KeyPressed) {
        const auto key = event.key.code;
        if (key == sf::Keyboard::Escape) {
            if (audioManager) audioManager->playSfx(SoundType::UI_CLICK);
            setScreen(ScreenType::MAIN_MENU);
        } else if (key == sf::Keyboard::Left) {
            helpTabIndex = (helpTabIndex + HELP_TAB_COUNT - 1) % HELP_TAB_COUNT;
            focusedControl = helpTabIndex;
            if (audioManager) audioManager->playSfx(SoundType::UI_CHANGE);
        } else if (key == sf::Keyboard::Right) {
            helpTabIndex = (helpTabIndex + 1) % HELP_TAB_COUNT;
            focusedControl = helpTabIndex;
            if (audioManager) audioManager->playSfx(SoundType::UI_CHANGE);
        } else if (key == sf::Keyboard::Tab) {
            const int step = event.key.shift ? -1 : 1;
            focusedControl = (focusedControl + step + 4) % 4;
        } else if (key == sf::Keyboard::Return || key == sf::Keyboard::Space) {
            activateHelp(focusedControl % 4);
        }
    }
}

void ScreenManager::handleExitConfirmEvent(const sf::Event& event, sf::Vector2f mouse, bool inBounds) {
    using namespace RenderHelpers;

    auto activateExit = [&](int id) {
        if (audioManager) audioManager->playSfx(SoundType::UI_CLICK);
        if (id == 0) {
            setScreen(ScreenType::MAIN_MENU);
        } else if (onRequestExit) {
            onRequestExit();
        }
    };

    if ((event.type == sf::Event::MouseButtonPressed || event.type == sf::Event::MouseButtonReleased) &&
        event.mouseButton.button == sf::Mouse::Left) {
        int hit = -1;
        if (inBounds) {
            for (int i = 0; i < 2; ++i) {
                if (EXIT_BUTTONS[i].contains(mouse)) {
                    hit = i;
                    break;
                }
            }
        }
        if (event.type == sf::Event::MouseButtonPressed) {
            pressedControl = hit;
            if (hit >= 0) focusedControl = hit;
        } else {
            const bool fire = (hit >= 0 && hit == pressedControl);
            pressedControl = -1;
            if (fire) activateExit(hit);
        }
    } else if (event.type == sf::Event::KeyPressed) {
        const auto key = event.key.code;
        if (key == sf::Keyboard::Escape) {
            setScreen(ScreenType::MAIN_MENU);
        } else if (key == sf::Keyboard::Tab || key == sf::Keyboard::Left || key == sf::Keyboard::Right) {
            focusedControl = (focusedControl + 1) % 2;
        } else if (key == sf::Keyboard::Return || key == sf::Keyboard::Space) {
            activateExit(focusedControl % 2);
        }
    }
}

#ifdef YKB_DEBUG
namespace {

constexpr int DEBUG_SCENARIO_COUNT = 12;
constexpr int DBG_SEED_RANDOM = 12;
constexpr int DBG_SEED_202601 = 13;
constexpr int DBG_SEED_202602 = 14;
constexpr int DBG_SEED_202603 = 15;
constexpr int DBG_SEED_MINUS  = 16;
constexpr int DBG_SEED_PLUS   = 17;
constexpr int DBG_BTN_LOAD    = 18;
constexpr int DBG_BTN_RELOAD  = 19;
constexpr int DBG_BTN_CLOSE   = 20;
constexpr int DBG_CTRL_COUNT  = 21;

const sf::FloatRect DBG_MODAL_PANEL{132.0f, 62.0f, 1016.0f, 596.0f};
const sf::FloatRect DBG_INFO_CARD{752.0f, 136.0f, 370.0f, 214.0f};

sf::FloatRect debugControlRect(int id) {
    if (id >= 0 && id < DEBUG_SCENARIO_COUNT) {
        return {158.0f, 136.0f + static_cast<float>(id) * 41.0f, 572.0f, 38.0f};
    }
    if (id >= DBG_SEED_RANDOM && id <= DBG_SEED_202602) {
        const int col = id - DBG_SEED_RANDOM;
        return {752.0f + static_cast<float>(col) * 126.0f, 408.0f, 118.0f, 34.0f};
    }
    if (id >= DBG_SEED_202603 && id <= DBG_SEED_PLUS) {
        const int col = id - DBG_SEED_202603;
        return {752.0f + static_cast<float>(col) * 126.0f, 448.0f, 118.0f, 34.0f};
    }
    if (id == DBG_BTN_LOAD)   return {752.0f, 504.0f, 370.0f, 40.0f};
    if (id == DBG_BTN_RELOAD) return {752.0f, 552.0f, 180.0f, 40.0f};
    if (id == DBG_BTN_CLOSE)  return {942.0f, 552.0f, 180.0f, 40.0f};
    return {};
}

const char* debugStateName(MatchState st) {
    switch (st) {
        case MatchState::SETUP: return "SETUP";
        case MatchState::AIMING: return "AIMING";
        case MatchState::POWER_SETTING: return "POWER";
        case MatchState::SIMULATING: return "SIM";
        case MatchState::BALL_IN_HAND: return "BIH";
        case MatchState::PAUSED: return "PAUSED";
        case MatchState::FINISHED: return "FINISHED";
        default: return "-";
    }
}

const char* debugGroupName(GameType mode, BallGroup g, bool open) {
    if (mode == GameType::NINE_BALL) return "9-Ball";
    if (open || g == BallGroup::NONE) return "Terbuka";
    return (g == BallGroup::SOLID) ? "Polos" : "Garis";
}

} // namespace

bool ScreenManager::handleDebugKey(sf::Keyboard::Key key) {
    switch (key) {
        case sf::Keyboard::F1:
            debugOverlay = !debugOverlay;
            return true;
        case sf::Keyboard::F2: {
            matchSession.cancelActiveInput();
            debugScenarioModalOpen = true;
            debugPressedControl = -1;
            const int activeIdx = matchSession.getActiveDebugScenarioIndex();
            if (activeIdx >= 0) {
                debugSelectedScenario = activeIdx;
            }
            return true;
        }
        case sf::Keyboard::F3:
            matchSession.applyDebugGroups();
            return true;
        case sf::Keyboard::F4:
            if (matchSession.reloadDebugScenario()) {
                pocketAnimations.clear();
            }
            return true;
        case sf::Keyboard::R:
            matchSession.restartMatch();
            break;
        case sf::Keyboard::Num8:
        case sf::Keyboard::Numpad8:
            matchSession.setGameMode(GameType::EIGHT_BALL);
            break;
        case sf::Keyboard::Num9:
        case sf::Keyboard::Numpad9:
            matchSession.setGameMode(GameType::NINE_BALL);
            break;
        default:
            return false;
    }
    pocketAnimations.clear();
    return true;
}

void ScreenManager::handleDebugScenarioEvent(const sf::Event& event, sf::Vector2f mouse, bool inBounds) {
    auto closeModal = [&](bool fromMouse) {
        debugScenarioModalOpen = false;
        debugPressedControl = -1;
        if (fromMouse) {
            swallowNextMouseRelease = true;
        }
    };

    auto loadSelected = [&](int index, bool fromMouse) {
        if (matchSession.loadDebugScenario(index)) {
            debugSelectedScenario = index;
            pocketAnimations.clear();
            if (currentScreen != ScreenType::GAME) {
                previousScreen = currentScreen;
                currentScreen = ScreenType::GAME;
                focusedControl = 0;
                pressedControl = -1;
                syncMusicForScreen();
            }
            closeModal(fromMouse);
        }
    };

    auto activateDebugControl = [&](int id) {
        if (id >= 0 && id < DEBUG_SCENARIO_COUNT) {
            if (audioManager) audioManager->playSfx(SoundType::UI_CHANGE);
            debugSelectedScenario = id;
            return;
        }
        if (id == DBG_SEED_RANDOM) {
            if (audioManager) audioManager->playSfx(SoundType::UI_CHANGE);
            matchSession.clearFixedRackSeed();
        } else if (id == DBG_SEED_202601) {
            if (audioManager) audioManager->playSfx(SoundType::UI_CHANGE);
            matchSession.setFixedRackSeed(202601u);
        } else if (id == DBG_SEED_202602) {
            if (audioManager) audioManager->playSfx(SoundType::UI_CHANGE);
            matchSession.setFixedRackSeed(202602u);
        } else if (id == DBG_SEED_202603) {
            if (audioManager) audioManager->playSfx(SoundType::UI_CHANGE);
            matchSession.setFixedRackSeed(202603u);
        } else if (id == DBG_SEED_MINUS) {
            if (audioManager) audioManager->playSfx(SoundType::UI_CHANGE);
            const std::uint32_t cur = matchSession.hasFixedRackSeed()
                                          ? matchSession.getFixedRackSeed()
                                          : matchSession.getLastRackSeed();
            matchSession.setFixedRackSeed((cur > 1u) ? (cur - 1u) : 1u);
        } else if (id == DBG_SEED_PLUS) {
            if (audioManager) audioManager->playSfx(SoundType::UI_CHANGE);
            const std::uint32_t cur = matchSession.hasFixedRackSeed()
                                          ? matchSession.getFixedRackSeed()
                                          : matchSession.getLastRackSeed();
            matchSession.setFixedRackSeed(cur + 1u);
        } else if (id == DBG_BTN_LOAD) {
            if (audioManager) audioManager->playSfx(SoundType::UI_CLICK);
            loadSelected(debugSelectedScenario, true);
        } else if (id == DBG_BTN_RELOAD) {
            if (audioManager) audioManager->playSfx(SoundType::UI_CLICK);
            const int targetIdx = (matchSession.getActiveDebugScenarioIndex() >= 0)
                                      ? matchSession.getActiveDebugScenarioIndex()
                                      : debugSelectedScenario;
            loadSelected(targetIdx, true);
        } else if (id == DBG_BTN_CLOSE) {
            if (audioManager) audioManager->playSfx(SoundType::UI_CLICK);
            closeModal(true);
        }
    };

    if ((event.type == sf::Event::MouseButtonPressed || event.type == sf::Event::MouseButtonReleased) &&
        event.mouseButton.button == sf::Mouse::Left) {
        int hit = -1;
        if (inBounds) {
            for (int i = 0; i < DBG_CTRL_COUNT; ++i) {
                if (debugControlRect(i).contains(mouse)) {
                    hit = i;
                    break;
                }
            }
        }
        if (event.type == sf::Event::MouseButtonPressed) {
            debugPressedControl = hit;
            if (hit >= 0 && hit < DEBUG_SCENARIO_COUNT) {
                debugSelectedScenario = hit;
            }
        } else {
            const bool fire = (hit >= 0 && hit == debugPressedControl);
            debugPressedControl = -1;
            if (fire) {
                activateDebugControl(hit);
            }
        }
    } else if (event.type == sf::Event::KeyPressed) {
        const auto key = event.key.code;
        if (key == sf::Keyboard::Escape || key == sf::Keyboard::F2) {
            closeModal(false);
        } else if (key == sf::Keyboard::Up) {
            debugSelectedScenario = (debugSelectedScenario + DEBUG_SCENARIO_COUNT - 1) % DEBUG_SCENARIO_COUNT;
        } else if (key == sf::Keyboard::Down) {
            debugSelectedScenario = (debugSelectedScenario + 1) % DEBUG_SCENARIO_COUNT;
        } else if (key == sf::Keyboard::Return || key == sf::Keyboard::Space) {
            if (audioManager) audioManager->playSfx(SoundType::UI_CLICK);
            loadSelected(debugSelectedScenario, false);
        } else if (key == sf::Keyboard::F4) {
            const int targetIdx = (matchSession.getActiveDebugScenarioIndex() >= 0)
                                      ? matchSession.getActiveDebugScenarioIndex()
                                      : debugSelectedScenario;
            loadSelected(targetIdx, false);
        }
    }
}

void ScreenManager::drawDebugOverlay(sf::RenderTarget& target) const {
    using namespace RenderHelpers;
    using namespace TableGeometry;
    const auto& table = matchSession.getTable();
    for (const auto& edge : table.getCushions()) {
        drawThickLine(target, edge.start, edge.end, 1.f, edge.countsAsCushion ? sf::Color::Cyan : sf::Color(170, 150, 120));
        if (!edge.countsAsCushion) continue;
        sf::CircleShape tip(2.f);
        tip.setOrigin(2.f, 2.f);
        tip.setFillColor(sf::Color::Cyan);
        tip.setPosition(edge.start); target.draw(tip);
        tip.setPosition(edge.end); target.draw(tip);
    }
    for (const auto& pocket : table.getPockets()) {
        drawThickLine(target, pocket.mouthA, pocket.mouthB, 1.f, sf::Color::Yellow);
        for (int i = 0; i < SHELF_STEPS; ++i) {
            drawThickLine(target, shelfPoint(pocket, float(i) / SHELF_STEPS),
                          shelfPoint(pocket, float(i + 1) / SHELF_STEPS), 1.5f, sf::Color::Magenta);
        }
        sf::CircleShape centerDot(2.f);
        centerDot.setOrigin(2.f, 2.f);
        centerDot.setFillColor(sf::Color(220, 180, 120));
        centerDot.setPosition(pocket.centerPosition);
        target.draw(centerDot);
    }
    for (const auto& ball : table.getBalls()) {
        if (ball.isPocketed()) continue;
        const float radius = ball.getRadius();
        sf::CircleShape outline(radius);
        outline.setOrigin(radius, radius);
        outline.setPosition(ball.getPosition());
        outline.setFillColor(sf::Color::Transparent);
        outline.setOutlineThickness(1.f);
        outline.setOutlineColor(sf::Color(210, 233, 232, 130));
        target.draw(outline);
        drawThickLine(target, ball.getPosition(), ball.getPosition() + ball.getVelocity() * 0.055f,
                      1.f, sf::Color::White);
    }

    // Panel telemetri ringkas di sudut kiri atas (bebas dari kartu HUD, bingkai kayu, dan tray)
    const sf::FloatRect infoBox{10.0f, 12.0f, 188.0f, 82.0f};
    fillRect(target, infoBox, PANEL);
    fillRect(target, {infoBox.left, infoBox.top, infoBox.width, 2.0f}, ICE);

    const auto mode = matchSession.getConfig().gameType;
    const int activeIdx = matchSession.getActivePlayerIndex();
    const auto& activePlayer = matchSession.getActivePlayer();
    const std::string line1 = "QA: " + matchSession.getActiveDebugScenarioId() +
                              "  " + debugStateName(matchSession.getState());
    const std::string line2 = std::string(modeName(mode)) + "  P" + std::to_string(activeIdx + 1) +
                              " " + debugGroupName(mode, activePlayer.getBallGroup(), matchSession.getRules().isTableOpen());
    const std::string line3 = std::string("Break: ") + (matchSession.isBreakShotActive() ? "Ya" : "Tidak") +
                              "  Seed: " + std::to_string(matchSession.getLastRackSeed());
    const std::string line4 = std::string("Mode seed: ") +
                              (matchSession.hasFixedRackSeed() ? "Tetap" : "Acak");

    label(target, fontBold, utf8(line1), 13, 18.0f, 17.0f, ICE, false, 174.0f);
    label(target, fontRegular, utf8(line2), 13, 18.0f, 35.0f, INK, false, 174.0f);
    label(target, fontRegular, utf8(line3), 12, 18.0f, 53.0f, MUTED, false, 174.0f);
    label(target, fontRegular, utf8(line4), 12, 18.0f, 70.0f, MUTED, false, 174.0f);

    fillRect(target, {160, 672, 960, 36}, PANEL);
    label(target, fontBold, "Debug QA", 16, 174, 680, ICE);
    label(target, fontRegular,
          "F1 Tutup   F2 Skenario   F4 Ulang   R Reset   8/9 Mode   F3 Kelompok",
          15, 260, 681, INK);
}

void ScreenManager::drawDebugScenarioModal(sf::RenderTarget& target) const {
    using namespace RenderHelpers;

    fillRect(target, {0.0f, 0.0f, 1280.0f, 720.0f}, sf::Color(8, 14, 12, 206));
    drawPanelBox(target, DBG_MODAL_PANEL, ICE, 3.0f);

    label(target, fontBold, "Debug QA: Pemilihan Skenario dan Seed Rack", 24, 158.0f, 80.0f, INK);
    const std::string storageNote = storageManager
                                        ? ("Penyimpanan terisolasi: " + storageManager->getHistoryFilePath())
                                        : "Penyimpanan terisolasi: data_qa/history.txt";
    label(target, fontRegular, utf8(storageNote), 14, 158.0f, 110.0f, MUTED, false, 700.0f);
    const std::string activeBadge = "Aktif: " + matchSession.getActiveDebugScenarioId();
    labelRight(target, fontBold, utf8(activeBadge), 15, 1122.0f, 86.0f, COLOR_DIAMOND, 240.0f);
    fillRect(target, {158.0f, 130.0f, 964.0f, 1.0f}, EDGE_SUBTLE);

    // Daftar 12 skenario QA di sisi kiri
    const int activeIdx = matchSession.getActiveDebugScenarioIndex();
    for (int i = 0; i < DEBUG_SCENARIO_COUNT; ++i) {
        const sf::FloatRect r = debugControlRect(i);
        const auto info = MatchSession::getDebugScenarioInfo(i);
        const bool selected = (i == debugSelectedScenario);
        const bool hovered = r.contains(static_cast<float>(mousePosition.x), static_cast<float>(mousePosition.y));
        const bool pressed = (debugPressedControl == i);

        const sf::Color edge = selected ? ICE : (hovered ? ICE : CONTROL_EDGE);
        fillRect(target, r, edge);
        const float b = selected ? 2.0f : 1.0f;
        sf::Color bg = selected ? CONTROL_SELECTED : (pressed ? CONTROL_PRESSED : (hovered ? CONTROL_HOVER : CONTROL));
        fillRect(target, {r.left + b, r.top + b, r.width - 2.0f * b, r.height - 2.0f * b}, bg);

        label(target, fontBold, info.id, 15, r.left + 12.0f, r.top + 9.0f,
              selected ? ICE : COLOR_DIAMOND);
        label(target, fontRegular, utf8(info.title), 15, r.left + 74.0f, r.top + 9.0f,
              INK, false, 412.0f);
        const std::string modeTag = (info.mode == GameType::EIGHT_BALL) ? "8-Ball" : "9-Ball";
        labelRight(target, fontBold, modeTag, 13, r.left + r.width - 14.0f, r.top + 10.0f,
                   (i == activeIdx) ? SUCCESS_TEXT : MUTED, 64.0f);
    }

    // Panel detail skenario terpilih di sisi kanan atas
    const auto sel = MatchSession::getDebugScenarioInfo(debugSelectedScenario);
    drawPanelBox(target, DBG_INFO_CARD, EDGE_SUBTLE, 1.0f);
    fillRect(target, {DBG_INFO_CARD.left, DBG_INFO_CARD.top, DBG_INFO_CARD.width, 3.0f},
             sel.syntheticBreak ? COLOR_DIAMOND : ICE);
    label(target, fontBold, std::string(sel.id) + "  " + modeName(sel.mode), 18,
          DBG_INFO_CARD.left + 14.0f, DBG_INFO_CARD.top + 12.0f, ICE, false, 342.0f);
    label(target, fontBold, utf8(sel.title), 15,
          DBG_INFO_CARD.left + 14.0f, DBG_INFO_CARD.top + 38.0f, INK, false, 342.0f);
    labelWrapped(target, fontRegular, utf8(sel.summary), 14,
                 DBG_INFO_CARD.left + 14.0f, DBG_INFO_CARD.top + 62.0f, 342.0f, 19.0f, MUTED);

    label(target, fontBold, "Titik Bidik:", 13, DBG_INFO_CARD.left + 14.0f, DBG_INFO_CARD.top + 124.0f, COLOR_DIAMOND);
    label(target, fontRegular, utf8(sel.aimHint), 14, DBG_INFO_CARD.left + 92.0f, DBG_INFO_CARD.top + 123.0f, INK, false, 264.0f);
    label(target, fontBold, "Rentang PWR:", 13, DBG_INFO_CARD.left + 14.0f, DBG_INFO_CARD.top + 148.0f, COLOR_DIAMOND);
    label(target, fontRegular, utf8(sel.powerHint), 14, DBG_INFO_CARD.left + 104.0f, DBG_INFO_CARD.top + 147.0f, INK, false, 252.0f);
    if (sel.syntheticBreak) {
        label(target, fontBold, "Catatan: susunan break sintetis untuk pengujian aturan.", 13,
              DBG_INFO_CARD.left + 14.0f, DBG_INFO_CARD.top + 178.0f, COLOR_DIAMOND, false, 342.0f);
    } else {
        label(target, fontRegular, "Pukulan dieksekusi melalui fisika dan aturan sebenarnya.", 13,
              DBG_INFO_CARD.left + 14.0f, DBG_INFO_CARD.top + 178.0f, MUTED, false, 342.0f);
    }

    // Bagian kontrol Fixed Seed untuk uji variasi break
    const bool fixed = matchSession.hasFixedRackSeed();
    const std::string seedHeader = fixed
                                       ? ("Seed Rack: Tetap " + std::to_string(matchSession.getFixedRackSeed()))
                                       : "Seed Rack: Acak";
    label(target, fontBold, seedHeader, 16, 752.0f, 364.0f, INK, false, 250.0f);
    labelRight(target, fontRegular, "Terakhir: " + std::to_string(matchSession.getLastRackSeed()),
               13, 1122.0f, 367.0f, MUTED, 140.0f);

    const std::uint32_t curFixed = matchSession.getFixedRackSeed();
    const char* seedLabels[6] = {"Acak", "202601", "202602", "202603", "Seed -1", "Seed +1"};
    const bool seedSelected[6] = {
        !fixed,
        fixed && curFixed == 202601u,
        fixed && curFixed == 202602u,
        fixed && curFixed == 202603u,
        false,
        false
    };
    for (int i = 0; i < 6; ++i) {
        const int id = DBG_SEED_RANDOM + i;
        drawControlButton(target, fontBold, debugControlRect(id), seedLabels[i], mousePosition,
                          false, debugPressedControl == id, seedSelected[i],
                          ButtonStyle::SECONDARY, true, false, false, false, 14);
    }

    // Tiga tombol aksi utama
    drawControlButton(target, fontBold, debugControlRect(DBG_BTN_LOAD), "Muat Skenario", mousePosition,
                      false, debugPressedControl == DBG_BTN_LOAD, false,
                      ButtonStyle::PRIMARY, true, false, false, false, 17);
    drawControlButton(target, fontBold, debugControlRect(DBG_BTN_RELOAD), "Ulang Skenario", mousePosition,
                      false, debugPressedControl == DBG_BTN_RELOAD, false,
                      ButtonStyle::SECONDARY, true, false, false, false, 16);
    drawControlButton(target, fontBold, debugControlRect(DBG_BTN_CLOSE), "Tutup", mousePosition,
                      false, debugPressedControl == DBG_BTN_CLOSE, false,
                      ButtonStyle::SECONDARY, true, false, false, false, 16);

    label(target, fontRegular, "Atas/Bawah pilih   Enter muat   Esc/F2 tutup",
          13, 937.0f, 608.0f, MUTED, true);
}
#endif

void ScreenManager::drawMainMenu(sf::RenderTarget& target) {
    using namespace RenderHelpers;

    drawMainMenuTableShowcase(target, previewTable, ballTextures,
                              cornerCavityTexture, cornerRimTexture,
                              sideCavityTexture, sideRimTexture);

    label(target, fontBold, "YouKnowBall", 60, 92.0f, 76.0f, INK);
    label(target, fontRegular, "Biliar 2D", 21, 94.0f, 148.0f, MUTED);
    fillRect(target, {92.0f, 186.0f, 64.0f, 3.0f}, COLOR_DIAMOND);

    // Dua tombol mode utama dengan deskripsi singkat dan bola penanda.
    auto drawModeCard = [&](int id, const char* title, const char* subtitle, int ballNum, bool primary) {
        const sf::FloatRect& rect = MAIN_MENU_RECTS[id];
        const bool hovered = (currentScreen == ScreenType::MAIN_MENU) &&
                             rect.contains(static_cast<float>(mousePosition.x), static_cast<float>(mousePosition.y));
        const bool focused = (currentScreen == ScreenType::MAIN_MENU) && (focusedControl == id);
        const bool pressed = (currentScreen == ScreenType::MAIN_MENU) && (pressedControl == id);

        sf::Color edge = focused ? ICE : (primary ? (hovered ? ICE_HOVER : ICE) : (hovered ? ICE : CONTROL_EDGE));
        fillRect(target, rect, edge);
        const float b = focused ? 3.0f : 1.0f;
        sf::FloatRect inner{rect.left + b, rect.top + b, rect.width - 2.0f * b, rect.height - 2.0f * b};

        sf::Color bg = primary
            ? (pressed ? ICE_PRESSED : (hovered ? ICE_HOVER : ICE))
            : (pressed ? CONTROL_PRESSED : (hovered ? CONTROL_HOVER : CONTROL));
        fillRect(target, inner, bg);

        const sf::Color titleColor = primary ? DARK_INK : INK;
        const sf::Color subColor = primary ? sf::Color(24, 48, 42) : MUTED;
        label(target, fontBold, title, 21, inner.left + 18.0f, inner.top + 9.0f, titleColor);
        label(target, fontRegular, subtitle, 14, inner.left + 18.0f, inner.top + 36.0f, subColor);
        drawBallSprite(target, ballTextures[ballNum], {inner.left + inner.width - 30.0f, inner.top + inner.height * 0.5f}, 30.0f);
    };

    drawModeCard(MENU_PLAY_8, "Main 8-Ball", "15 bola, kelompok polos dan garis", 8, true);
    drawModeCard(MENU_PLAY_9, "Main 9-Ball", "9 bola, sentuh nomor terkecil dahulu", 9, false);

    fillRect(target, {92.0f, 382.0f, 372.0f, 1.0f}, EDGE_SUBTLE);

    const char* navLabels[4] = {
        "Riwayat Pertandingan",
        "Pengaturan",
        "Cara Bermain",
        "Keluar"
    };
    const sf::Vector2i menuMouse = (currentScreen == ScreenType::MAIN_MENU)
                                       ? mousePosition
                                       : sf::Vector2i(-1000, -1000);
    for (int i = 0; i < 4; ++i) {
        const int id = MENU_HISTORY + i;
        const sf::FloatRect& r = MAIN_MENU_RECTS[id];
        const bool isExit = (id == MENU_EXIT);
        const bool hovered = r.contains(static_cast<float>(menuMouse.x), static_cast<float>(menuMouse.y));
        drawControlButton(target, fontBold, r, navLabels[i], menuMouse,
                          currentScreen == ScreenType::MAIN_MENU && focusedControl == id,
                          currentScreen == ScreenType::MAIN_MENU && pressedControl == id,
                          false,
                          (isExit && hovered) ? ButtonStyle::DANGER : ButtonStyle::SECONDARY,
                          true, true, false, false, 18, 46.0f);
        const sf::Color iconCol = (isExit && hovered) ? INK : (hovered ? ICE : MUTED);
        drawMenuVectorIcon(target, id, {r.left + 18.0f, r.top + 16.0f}, iconCol);
    }

    label(target, fontRegular, "Panah atau Tab navigasi   Enter pilih   Esc keluar", 14, 92.0f, 654.0f, MUTED);
}

void ScreenManager::drawSetup(sf::RenderTarget& target) {
    using namespace RenderHelpers;
    const bool bot = (setupConfig.opponentType == OpponentType::BOT);
    const bool eight = (setupConfig.gameType == GameType::EIGHT_BALL);

    drawBallSprite(target, ballTextures[eight ? 8 : 9], {112.0f, 64.0f}, 30.0f);
    label(target, fontBold, eight ? "Mode 8-Ball" : "Mode 9-Ball", 20, 136.0f, 51.0f, ICE);
    label(target, fontBold, "Pengaturan Pertandingan", 36, 96.0f, 80.0f, INK);
    fillRect(target, {96.0f, 136.0f, 1088.0f, 1.0f}, EDGE_SUBTLE);

    auto drawSetupCtrl = [&](int id, const sf::String& text, bool selected = false,
                             ButtonStyle style = ButtonStyle::SECONDARY, bool enabled = true,
                             bool field = false, bool placeholder = false) {
        drawControlButton(target, field ? fontRegular : fontBold, SETUP_CONTROLS[id], text,
                          mousePosition, focusedControl == id, pressedControl == id,
                          selected, style, enabled, field, placeholder, field && focusedControl == id,
                          field ? 19 : 18, 14.0f);
    };

    label(target, fontRegular, "Lawan", 18, 96.0f, 158.0f, MUTED);
    drawSetupCtrl(SETUP_LOCAL, "Pemain Lokal", !bot);
    drawSetupCtrl(SETUP_BOT, "Bot Easy", bot);

    label(target, fontRegular, "Nama Pemain 1", 18, 96.0f, 262.0f, MUTED);
    label(target, fontRegular, bot ? "Lawan Otomatis" : "Nama Pemain 2", 18, 372.0f, 262.0f, MUTED);

    const bool p1Placeholder = setupNames[0].isEmpty() && focusedControl != SETUP_NAME1;
    drawSetupCtrl(SETUP_NAME1,
                  p1Placeholder ? sf::String("Isi nama pemain 1") : setupNames[0],
                  false, ButtonStyle::SECONDARY, true, true, p1Placeholder);

    const bool p2Placeholder = !bot && setupNames[1].isEmpty() && focusedControl != SETUP_NAME2;
    drawSetupCtrl(SETUP_NAME2,
                  bot ? sf::String("Bot Easy") : (p2Placeholder ? sf::String("Isi nama pemain 2") : setupNames[1]),
                  false, ButtonStyle::SECONDARY, !bot, true, p2Placeholder);

    label(target, fontRegular, "Batas Waktu per Pukulan", 18, 96.0f, 366.0f, MUTED);
    for (int i = 0; i < 4; ++i) {
        const int seconds = TIME_OPTIONS[i];
        const bool selected = (seconds == 0)
                                  ? setupConfig.unlimitedTime
                                  : (!setupConfig.unlimitedTime && setupConfig.timeLimitSeconds == seconds);
        const std::string text = (seconds == 0) ? "Tanpa batas" : (std::to_string(seconds) + " detik");
        drawSetupCtrl(SETUP_FIRST_TIMER + i, text, selected);
    }

    if (!setupError.isEmpty()) {
        label(target, fontBold, setupError, 18, 96.0f, 470.0f, DANGER_TEXT);
    } else {
        label(target, fontRegular,
              bot ? "Bot Easy bermain otomatis mengikuti aturan meja yang sama."
                  : "Kedua pemain bergantian menggunakan mouse pada perangkat ini.",
              16, 96.0f, 472.0f, MUTED);
    }

    drawSetupCtrl(SETUP_BACK, "Kembali");
    drawSetupCtrl(SETUP_START, "Mulai Pertandingan", false, ButtonStyle::PRIMARY);

    // Panel pratinjau rack kanan.
    drawPanelBox(target, {696.0f, 160.0f, 488.0f, 480.0f}, COLOR_WOOD_RAIL, 4.0f);
    label(target, fontBold, eight ? "Susunan 8-Ball" : "Susunan 9-Ball", 24, 724.0f, 184.0f, INK);
    fillRect(target, {724.0f, 228.0f, 432.0f, 220.0f}, COLOR_WOOD_RAIL);
    fillRect(target, {736.0f, 240.0f, 408.0f, 196.0f}, COLOR_FELT);
    for (float y = 250.0f; y < 426.0f; y += 14.0f) {
        fillRect(target, {834.0f, y, 2.0f, 7.0f}, sf::Color(255, 255, 255, 32));
    }
    drawBallSprite(target, ballTextures[0], {806.0f, 338.0f}, 33.0f);
    drawRackPreview(target, previewTable, {944.0f, 338.0f}, 1.15f, ballTextures);

    fillRect(target, {724.0f, 468.0f, 432.0f, 1.0f}, EDGE_SUBTLE);
    label(target, fontBold, "Panduan Kontrol", 17, 724.0f, 484.0f, ICE);
    label(target, fontRegular, "Arahkan mouse di meja untuk membidik.", 16, 724.0f, 514.0f, INK);
    label(target, fontRegular, "Tarik bar PWR di kanan, lalu lepas untuk memukul.", 16, 724.0f, 540.0f, INK);
    label(target, fontRegular, "Tekan Space untuk batal power, Esc untuk jeda.", 16, 724.0f, 566.0f, MUTED);
    label(target, fontRegular,
          eight ? "Tujuan: habiskan kelompok bola Anda, lalu masukkan bola 8."
                : "Tujuan: sentuh nomor terkecil, lalu masukkan bola 9 secara sah.",
          15, 724.0f, 600.0f, COLOR_DIAMOND, false, 432.0f);
}

void ScreenManager::drawGameplayScene(sf::RenderTarget& target, bool interactiveOverlays) {
    RenderHelpers::drawTableFrame(target);
    RenderHelpers::drawFeltSurface(target);
    RenderHelpers::drawTableMarkings(target);
    RenderHelpers::drawDiamonds(target);
    RenderHelpers::drawCushionShadows(target, matchSession.getTable());
    RenderHelpers::drawCushions(target, matchSession.getTable());
    RenderHelpers::drawPocketLayer(target, matchSession.getTable().getPockets(),
                                   cornerCavityTexture, sideCavityTexture);
    for (const auto& animation : pocketAnimations) {
        const auto& entry = animation.entry;
        if (entry.ballNumber < 0 || entry.ballNumber >= 16) continue;
        const float t = animation.elapsed / RenderHelpers::POCKET_ANIMATION_TIME;
        const auto& pocket = matchSession.getTable().getPockets().at(entry.pocketID);
        RenderHelpers::drawSinkingBall(target, ballTextures[entry.ballNumber], pocket, entry, t);
    }
    RenderHelpers::drawPocketLayer(target, matchSession.getTable().getPockets(),
                                   cornerRimTexture, sideRimTexture);
    RenderHelpers::drawBalls(target, matchSession.getTable().getBalls(), ballTextures);

    if (interactiveOverlays &&
        matchSession.getState() == MatchState::BALL_IN_HAND && !matchSession.isBotTurn()) {
        RenderHelpers::drawBallInHandPreview(target, matchSession.getTable(), ballTextures[0], mousePosition);
    }

    if ((matchSession.getState() == MatchState::AIMING ||
     matchSession.getState() == MatchState::POWER_SETTING) &&
    (!matchSession.isBotTurn() || matchSession.isBotPreparingShot())) {
    RenderHelpers::drawAimGuideline(target, matchSession.getTable(), matchSession.getCue());
    RenderHelpers::drawCueStick(target, matchSession.getTable(), matchSession.getCue());
	}

    RenderHelpers::drawHeaderHUD(target, matchSession, fontBold, fontRegular, ballTextures,
                                 mousePosition, pressedControl == RenderHelpers::GAME_PAUSE_ID,
                                 interactiveOverlays);
    RenderHelpers::drawPocketTray(target, matchSession, fontBold, ballTextures);
    RenderHelpers::drawPowerBar(target, matchSession.getCue(), fontBold);
    RenderHelpers::drawMatchStatusBar(target, matchSession, fontBold, fontRegular);
#ifdef YKB_DEBUG
    if (interactiveOverlays && debugOverlay) {
        drawDebugOverlay(target);
    }
    if (interactiveOverlays && debugScenarioModalOpen) {
        drawDebugScenarioModal(target);
    }
#endif
}

void ScreenManager::drawPauseOverlay(sf::RenderTarget& target) {
    using namespace RenderHelpers;

    drawGameplayScene(target, false);
    fillRect(target, {0.0f, 0.0f, 1280.0f, 720.0f}, SCRIM);

    if (pauseModal != PauseModal::NONE) {
        const bool isRestart = (pauseModal == PauseModal::CONFIRM_RESTART);
        drawPanelBox(target, PAUSE_CONFIRM_PANEL, DANGER_EDGE, 3.0f);
        label(target, fontBold,
              isRestart ? "Mulai Ulang Pertandingan?" : "Kembali ke Menu Utama?",
              26, 640.0f, 252.0f, INK, true);
        label(target, fontRegular,
              isRestart ? "Posisi bola dan skor sesi ini akan direset."
                        : "Pertandingan yang sedang berjalan akan dihentikan.",
              17, 640.0f, 304.0f, MUTED, true, 408.0f);
        label(target, fontRegular,
              "Hasil sesi ini tidak disimpan ke riwayat.",
              16, 640.0f, 334.0f, MUTED, true, 408.0f);

        drawControlButton(target, fontBold, PAUSE_CONFIRM_BUTTONS[0], "Batal", mousePosition,
                          focusedControl == 0, pressedControl == 0, false, ButtonStyle::SECONDARY);
        drawControlButton(target, fontBold, PAUSE_CONFIRM_BUTTONS[1],
                          isRestart ? "Ya, Mulai Ulang" : "Ya, ke Menu Utama",
                          mousePosition, focusedControl == 1, pressedControl == 1,
                          false, ButtonStyle::DANGER, true, false, false, false, 17);
        return;
    }

    drawPanelBox(target, PAUSE_PANEL, ICE, 3.0f);
    label(target, fontBold, "Permainan Dijeda", 28, 640.0f, 198.0f, INK, true);

    const std::string matchup = matchSession.getPlayer(0).getName() +
                                " vs " + matchSession.getPlayer(1).getName();
    drawMetaRowWithSprite(target, fontRegular, diamondSeparatorTexture,
                          {sf::String(modeName(matchSession.getConfig().gameType)), utf8(matchup)},
                          16, 640.0f, 236.0f, MUTED, 352.0f);

    const char* labels[4] = {"Lanjutkan", "Pengaturan", "Mulai Ulang", "Menu Utama"};
    for (int i = 0; i < 4; ++i) {
        drawControlButton(target, fontBold, PAUSE_BUTTONS[i], labels[i], mousePosition,
                          focusedControl == i, pressedControl == i, false,
                          (i == 0) ? ButtonStyle::PRIMARY : ButtonStyle::SECONDARY);
    }

    label(target, fontRegular, "Tekan Esc untuk melanjutkan", 14, 640.0f, 526.0f, MUTED, true);
}

void ScreenManager::drawResultOverlay(sf::RenderTarget& target) {
    using namespace RenderHelpers;

    drawGameplayScene(target, false);
    fillRect(target, {0.0f, 0.0f, 1280.0f, 720.0f}, sf::Color(8, 14, 12, 196));
    drawPanelBox(target, RESULT_PANEL, COLOR_DIAMOND, 4.0f);

    const MatchRecord& rec = matchSession.getLastMatchRecord();
    const bool eight = (rec.gameType == GameType::EIGHT_BALL);
    const int winnerIdx = matchSession.getWinnerIndex();

    drawMetaRowWithSprite(target, fontRegular, diamondSeparatorTexture,
                          {sf::String(modeName(rec.gameType)),
                           sf::String(opponentName(rec.opponentType)),
                           sf::String("Durasi " + formatDuration(rec.activeDurationSeconds))},
                          16, 640.0f, 132.0f, MUTED, 588.0f);

    const std::string winnerTitle = (rec.winnerName.empty() ? "Pertandingan Selesai" : (rec.winnerName + " Menang"));
    label(target, fontBold, utf8(winnerTitle), 34, 640.0f, 162.0f, COLOR_DIAMOND, true, 588.0f);
    label(target, fontRegular, utf8(rec.winReason), 18, 640.0f, 208.0f, INK, true, 588.0f);

    fillRect(target, {346.0f, 248.0f, 588.0f, 1.0f}, EDGE_SUBTLE);

    // Tabel statistik dua pemain.
    label(target, fontBold, "Pemain", 15, 356.0f, 264.0f, MUTED);
    label(target, fontBold, eight ? "Kelompok" : "Status", 15, 578.0f, 264.0f, MUTED);
    label(target, fontBold, "Masuk", 15, 712.0f, 264.0f, MUTED, true);
    label(target, fontBold, "Foul", 15, 796.0f, 264.0f, MUTED, true);
    label(target, fontBold, "Pukulan", 15, 886.0f, 264.0f, MUTED, true);
    fillRect(target, {346.0f, 292.0f, 588.0f, 1.0f}, EDGE_SUBTLE);

    for (int i = 0; i < 2; ++i) {
        const float rowY = 304.0f + static_cast<float>(i) * 56.0f;
        const bool isWinner = (i == winnerIdx);
        if (isWinner) {
            fillRect(target, {346.0f, rowY, 588.0f, 48.0f}, PANEL_ELEVATED);
            fillRect(target, {346.0f, rowY, 4.0f, 48.0f}, COLOR_DIAMOND);
        }

        const std::string& pName = rec.playerNames[i].empty()
                                       ? matchSession.getPlayer(i).getName()
                                       : rec.playerNames[i];
        label(target, fontBold, utf8(pName), 19, 358.0f, rowY + 11.0f, isWinner ? INK : MUTED, false, 208.0f);

        std::string col2 = "-";
        if (eight) {
            const BallGroup g = matchSession.getPlayer(i).getBallGroup();
            if (g == BallGroup::SOLID) col2 = "Bola Polos";
            else if (g == BallGroup::STRIPE) col2 = "Bola Bergaris";
        } else {
            col2 = isWinner ? "Pemenang" : "Lawan";
        }
        label(target, fontRegular, col2, 16, 578.0f, rowY + 13.0f, isWinner ? ICE : MUTED);
        label(target, fontBold, std::to_string(rec.pocketedCounts[i]), 19, 712.0f, rowY + 11.0f, INK, true);
        label(target, fontBold, std::to_string(rec.foulCounts[i]), 19, 796.0f, rowY + 11.0f,
              rec.foulCounts[i] > 0 ? DANGER_TEXT : INK, true);
        label(target, fontBold, std::to_string(rec.shotCounts[i]), 19, 886.0f, rowY + 11.0f, INK, true);
    }

    fillRect(target, {346.0f, 424.0f, 588.0f, 1.0f}, EDGE_SUBTLE);

    if (matchSession.didLastRecordSaveFail()) {
        const std::string err = "Gagal menyimpan riwayat: " + matchSession.getLastRecordSaveError();
        label(target, fontRegular, utf8(err), 16, 640.0f, 444.0f, DANGER_TEXT, true, 588.0f);
    } else if (matchSession.isResultSavedToStorage()) {
        label(target, fontRegular, "Hasil pertandingan tersimpan ke riwayat lokal.", 16, 640.0f, 444.0f, SUCCESS_TEXT, true);
    } else {
        label(target, fontRegular, "Sesi selesai tanpa penyimpanan riwayat aktif.", 16, 640.0f, 444.0f, MUTED, true);
    }

    drawControlButton(target, fontBold, RESULT_BUTTONS[0], "Tanding Ulang", mousePosition,
                      focusedControl == 0, pressedControl == 0, false, ButtonStyle::PRIMARY);
    drawControlButton(target, fontBold, RESULT_BUTTONS[1], "Menu Utama", mousePosition,
                      focusedControl == 1, pressedControl == 1, false, ButtonStyle::SECONDARY);
#ifdef YKB_DEBUG
    if (debugScenarioModalOpen) {
        drawDebugScenarioModal(target);
    }
#endif
}

void ScreenManager::drawHistory(sf::RenderTarget& target) {
    using namespace RenderHelpers;

    if (historyDetailIndex >= 0 && historyDetailIndex < static_cast<int>(historyEntries.size())) {
        drawHistoryDetail(target);
        return;
    }

    label(target, fontBold, "Riwayat Pertandingan", 36, 96.0f, 46.0f, INK);
    if (historyReadFailed) {
        label(target, fontRegular, "Gagal membaca berkas riwayat lokal.", 17, 96.0f, 94.0f, DANGER_TEXT);
    } else if (historyEntries.empty()) {
        label(target, fontRegular, "Belum ada pertandingan selesai yang tercatat.", 17, 96.0f, 94.0f, MUTED);
    } else {
        const std::string sub = std::to_string(historyEntries.size()) +
                                " pertandingan tercatat, terbaru di atas. Pilih baris untuk melihat detail.";
        label(target, fontRegular, sub, 17, 96.0f, 94.0f, MUTED);
    }

    drawControlButton(target, fontBold, HISTORY_BACK_BTN, "Kembali", mousePosition,
                      focusedControl == 0 && historyEntries.empty(), pressedControl == 0);
    fillRect(target, {96.0f, 134.0f, 1088.0f, 1.0f}, EDGE_SUBTLE);

    if (historyReadFailed) {
        drawPanelBox(target, {320.0f, 224.0f, 640.0f, 256.0f}, DANGER_EDGE, 3.0f);
        label(target, fontBold, "Gagal Membaca Riwayat", 26, 640.0f, 258.0f, DANGER_TEXT, true);
        label(target, fontRegular, utf8(historyErrorText), 17, 640.0f, 304.0f, INK, true, 576.0f);
        label(target, fontRegular, "Periksa berkas data/history.txt lalu coba muat ulang.", 16, 640.0f, 338.0f, MUTED, true);
        drawControlButton(target, fontBold, HISTORY_RETRY_BTN, "Muat Ulang", mousePosition,
                          true, pressedControl == 1, false, ButtonStyle::PRIMARY);
        return;
    }

    if (historyEntries.empty()) {
        drawPanelBox(target, {340.0f, 232.0f, 600.0f, 236.0f}, ICE, 3.0f);
        label(target, fontBold, "Belum Ada Pertandingan", 25, 640.0f, 276.0f, INK, true);
        label(target, fontRegular, "Selesaikan satu pertandingan 8-Ball atau 9-Ball untuk mencatat hasil di sini.",
              17, 640.0f, 318.0f, MUTED, true, 536.0f);
        drawControlButton(target, fontBold, HISTORY_EMPTY_CTA, "Main 8-Ball Sekarang", mousePosition,
                          false, pressedControl == 2, false, ButtonStyle::PRIMARY);
        return;
    }

    // Header tabel terbuka tanpa tumpukan kartu berat.
    label(target, fontBold, "Waktu", 15, 114.0f, 152.0f, MUTED);
    label(target, fontBold, "Mode", 15, 290.0f, 152.0f, MUTED);
    label(target, fontBold, "Pertandingan", 15, 386.0f, 152.0f, MUTED);
    label(target, fontBold, "Pemenang", 15, 728.0f, 152.0f, MUTED);
    label(target, fontBold, "Durasi", 15, 948.0f, 152.0f, MUTED);
    label(target, fontBold, "Detail", 15, 1068.0f, 152.0f, MUTED);
    fillRect(target, {96.0f, 180.0f, 1064.0f, 1.0f}, EDGE_SUBTLE);

    const int total = static_cast<int>(historyEntries.size());
    const int shownCount = std::min(HISTORY_VISIBLE_ROWS, total - historyScrollOffset);
    for (int r = 0; r < shownCount; ++r) {
        const int idx = historyScrollOffset + r;
        const MatchRecord& rec = historyEntries[idx];
        const sf::FloatRect row = historyRowRect(r);
        const bool hovered = row.contains(static_cast<float>(mousePosition.x), static_cast<float>(mousePosition.y));
        const bool selected = (idx == historySelectedIndex);
        const bool pressed = (pressedControl == 10 + idx);

        fillRect(target, row, selected || hovered ? ICE : EDGE_SUBTLE);
        fillRect(target, {row.left + 1.0f, row.top + 1.0f, row.width - 2.0f, row.height - 2.0f},
                 pressed ? CONTROL_PRESSED : (hovered ? CONTROL_HOVER : (selected ? CONTROL_SELECTED : PANEL)));
        if (selected) {
            fillRect(target, {row.left + 1.0f, row.top + 1.0f, 4.0f, row.height - 2.0f}, ICE);
        }

        const float textY = row.top + 18.0f;
        label(target, fontRegular, utf8(rec.dateTime), 15, 114.0f, textY + 1.0f, MUTED, false, 162.0f);
        label(target, fontBold, modeName(rec.gameType), 17, 290.0f, textY, ICE);
        const std::string matchup = rec.playerNames[0] + " vs " + rec.playerNames[1];
        label(target, fontRegular, utf8(matchup), 18, 386.0f, textY - 1.0f, INK, false, 324.0f);
        label(target, fontBold, utf8(rec.winnerName), 18, 728.0f, textY - 1.0f, COLOR_DIAMOND, false, 206.0f);
        label(target, fontRegular, formatDuration(rec.activeDurationSeconds), 17, 948.0f, textY, INK);
        label(target, fontBold, "Lihat", 16, 1068.0f, textY, hovered || selected ? ICE : MUTED);
    }

    // Scrollbar tipis saat catatan lebih dari 7.
    if (total > HISTORY_VISIBLE_ROWS) {
        const float trackTop = 190.0f;
        const float trackH = static_cast<float>(HISTORY_VISIBLE_ROWS) * 68.0f - 8.0f;
        fillRect(target, {1174.0f, trackTop, 10.0f, trackH}, PANEL);
        const float thumbH = std::max(36.0f, trackH * (static_cast<float>(HISTORY_VISIBLE_ROWS) / static_cast<float>(total)));
        const int maxScroll = total - HISTORY_VISIBLE_ROWS;
        const float ratio = static_cast<float>(historyScrollOffset) / static_cast<float>(maxScroll);
        const float thumbY = trackTop + ratio * (trackH - thumbH);
        fillRect(target, {1174.0f, thumbY, 10.0f, thumbH}, ICE);
    }

    const int firstShown = historyScrollOffset + 1;
    const int lastShown = historyScrollOffset + shownCount;
    const std::string footer = "Menampilkan " + std::to_string(firstShown) + "-" + std::to_string(lastShown) +
                               " dari " + std::to_string(total) +
                               " pertandingan. Gunakan roda mouse atau panah atas/bawah.";
    label(target, fontRegular, footer, 14, 96.0f, 676.0f, MUTED);
}

void ScreenManager::drawHistoryDetail(sf::RenderTarget& target) {
    using namespace RenderHelpers;

    const MatchRecord& rec = historyEntries[historyDetailIndex];

    label(target, fontRegular, "Riwayat Pertandingan / Sesi #" + std::to_string(rec.matchId), 16, 96.0f, 48.0f, MUTED);
    const std::string matchup = rec.playerNames[0] + " vs " + rec.playerNames[1];
    label(target, fontBold, utf8(matchup), 34, 96.0f, 76.0f, INK, false, 848.0f);
    drawControlButton(target, fontBold, HISTORY_DETAIL_TOP_BACK, "Kembali ke Riwayat", mousePosition,
                      focusedControl == 0, pressedControl == 0, false, ButtonStyle::SECONDARY, true, false, false, false, 17);
    fillRect(target, {96.0f, 134.0f, 1088.0f, 1.0f}, EDGE_SUBTLE);

    // Pita pemenang & alasan kemenangan.
    drawPanelBox(target, {96.0f, 158.0f, 1088.0f, 112.0f}, EDGE_SUBTLE, 1.0f);
    fillRect(target, {96.0f, 158.0f, 5.0f, 112.0f}, COLOR_DIAMOND);
    label(target, fontRegular, "Pemenang", 15, 126.0f, 176.0f, MUTED);
    label(target, fontBold, utf8(rec.winnerName), 30, 126.0f, 200.0f, COLOR_DIAMOND, false, 490.0f);
    fillRect(target, {640.0f, 178.0f, 1.0f, 72.0f}, EDGE_SUBTLE);
    label(target, fontRegular, "Alasan Kemenangan", 15, 668.0f, 176.0f, MUTED);
    label(target, fontBold, utf8(rec.winReason), 20, 668.0f, 208.0f, INK, false, 488.0f);

    // Metadata ringkas dalam 5 kolom sejajar tanpa tanda kurung.
    const char* metaLabels[5] = {"Mode", "Lawan", "Waktu Tercatat", "Durasi", "Batas Waktu"};
    const std::string limitStr = (rec.timeLimitSeconds <= 0)
                                     ? "Tanpa batas"
                                     : (std::to_string(rec.timeLimitSeconds) + " detik");
    const std::string metaValues[5] = {
        modeName(rec.gameType),
        opponentName(rec.opponentType),
        rec.dateTime,
        formatDuration(rec.activeDurationSeconds),
        limitStr
    };
    const float colXs[5] = {96.0f, 266.0f, 476.0f, 774.0f, 956.0f};
    const float colWs[5] = {150.0f, 190.0f, 278.0f, 162.0f, 224.0f};
    for (int i = 0; i < 5; ++i) {
        if (i > 0) {
            fillRect(target, {colXs[i] - 18.0f, 300.0f, 1.0f, 56.0f}, EDGE_SUBTLE);
        }
        label(target, fontRegular, metaLabels[i], 15, colXs[i], 298.0f, MUTED);
        label(target, fontBold, utf8(metaValues[i]), 19, colXs[i], 326.0f, INK, false, colWs[i]);
    }

    fillRect(target, {96.0f, 378.0f, 1088.0f, 1.0f}, EDGE_SUBTLE);

    // Tabel statistik dua pemain.
    label(target, fontBold, "Statistik Pemain", 20, 96.0f, 396.0f, INK);
    label(target, fontBold, "Pemain", 15, 114.0f, 434.0f, MUTED);
    label(target, fontBold, "Hasil", 15, 492.0f, 434.0f, MUTED);
    label(target, fontBold, "Bola Masuk", 15, 720.0f, 434.0f, MUTED, true);
    label(target, fontBold, "Foul", 15, 886.0f, 434.0f, MUTED, true);
    label(target, fontBold, "Total Pukulan", 15, 1068.0f, 434.0f, MUTED, true);
    fillRect(target, {96.0f, 462.0f, 1088.0f, 1.0f}, EDGE_SUBTLE);

    for (int i = 0; i < 2; ++i) {
        const float rowY = 472.0f + static_cast<float>(i) * 60.0f;
        const bool isWinner = (rec.playerNames[i] == rec.winnerName);
        fillRect(target, {96.0f, rowY, 1088.0f, 52.0f}, isWinner ? PANEL_ELEVATED : PANEL);
        if (isWinner) {
            fillRect(target, {96.0f, rowY, 4.0f, 52.0f}, COLOR_DIAMOND);
        }
        label(target, fontBold, utf8(rec.playerNames[i]), 19, 114.0f, rowY + 13.0f, INK, false, 360.0f);
        label(target, fontBold, isWinner ? "Menang" : "Kalah", 17, 492.0f, rowY + 14.0f,
              isWinner ? COLOR_DIAMOND : MUTED);
        label(target, fontBold, std::to_string(rec.pocketedCounts[i]), 19, 720.0f, rowY + 13.0f, INK, true);
        label(target, fontBold, std::to_string(rec.foulCounts[i]), 19, 886.0f, rowY + 13.0f,
              rec.foulCounts[i] > 0 ? DANGER_TEXT : INK, true);
        label(target, fontBold, std::to_string(rec.shotCounts[i]), 19, 1068.0f, rowY + 13.0f, INK, true);
    }

    drawControlButton(target, fontBold, HISTORY_DETAIL_BOTTOM_BACK, "Kembali ke Riwayat", mousePosition,
                      focusedControl == 1, pressedControl == 1);
}

void ScreenManager::drawSettings(sf::RenderTarget& target) {
    using namespace RenderHelpers;

    if (settingsReturnScreen == ScreenType::PAUSE) {
        drawGameplayScene(target, false);
        fillRect(target, {0.0f, 0.0f, 1280.0f, 720.0f}, SCRIM);
    }

    drawPanelBox(target, SETTINGS_PANEL, ICE, 3.0f);

    label(target, fontBold, "Pengaturan Aplikasi", 30, 304.0f, 98.0f, INK);
    label(target, fontRegular,
          settingsReturnScreen == ScreenType::PAUSE
              ? "Perubahan disimpan langsung. Permainan tetap dijeda sampai Anda memilih Lanjutkan."
              : "Atur mode tampilan, volume audio, dan sensitivitas mouse.",
          15, 304.0f, 138.0f, MUTED, false, 672.0f);
    fillRect(target, {304.0f, 174.0f, 672.0f, 1.0f}, EDGE_SUBTLE);

    // Mode tampilan
    label(target, fontBold, "Mode Tampilan", 18, 304.0f, 207.0f, INK);
    const bool isWindowed = (settingsDraft.displayMode == DisplayMode::WINDOWED);
    drawControlButton(target, fontBold, SETTINGS_RECTS[SET_WINDOWED], "Jendela", mousePosition,
                      focusedControl == SET_WINDOWED, pressedControl == SET_WINDOWED, isWindowed,
                      ButtonStyle::SECONDARY, true, false, false, false, 18);
    drawControlButton(target, fontBold, SETTINGS_RECTS[SET_FULLSCREEN], "Layar Penuh", mousePosition,
                      focusedControl == SET_FULLSCREEN, pressedControl == SET_FULLSCREEN, !isWindowed,
                      ButtonStyle::SECONDARY, true, false, false, false, 18);

    // Volume Musik
    label(target, fontBold, "Volume Musik", 18, 304.0f, 272.0f, INK);
    drawSliderControl(target, SETTINGS_RECTS[SET_MUSIC], settingsDraft.musicVolume / 100.0f,
                      mousePosition, focusedControl == SET_MUSIC, activeSettingsSlider == SET_MUSIC);
    labelRight(target, fontBold, std::to_string(static_cast<int>(std::round(settingsDraft.musicVolume))) + "%",
               18, 976.0f, 272.0f, ICE);

    // Volume Efek Suara
    label(target, fontBold, "Volume Efek Suara", 18, 304.0f, 334.0f, INK);
    drawSliderControl(target, SETTINGS_RECTS[SET_SFX], settingsDraft.sfxVolume / 100.0f,
                      mousePosition, focusedControl == SET_SFX, activeSettingsSlider == SET_SFX);
    labelRight(target, fontBold, std::to_string(static_cast<int>(std::round(settingsDraft.sfxVolume))) + "%",
               18, 976.0f, 334.0f, ICE);

    const bool hasAudio = (audioManager && audioManager->hasAudioAssets());
    if (!hasAudio) {
        label(target, fontRegular,
              "Aset audio tidak ditemukan. Pengaturan volume tetap disimpan.",
              14, 304.0f, 376.0f, MUTED, false, 672.0f);
    }

    // Sensitivitas Mouse
    label(target, fontBold, "Sensitivitas Mouse", 18, 304.0f, 412.0f, INK);
    label(target, fontRegular, "Mengatur kecepatan gerak bidikan mouse", 14, 304.0f, 438.0f, MUTED);
    const float sensNorm = (settingsDraft.mouseSensitivity - 0.20f) / (2.50f - 0.20f);
    drawSliderControl(target, SETTINGS_RECTS[SET_SENS], sensNorm,
                      mousePosition, focusedControl == SET_SENS, activeSettingsSlider == SET_SENS);
    labelRight(target, fontBold, formatSensitivity(settingsDraft.mouseSensitivity), 18, 976.0f, 420.0f, ICE);

    fillRect(target, {304.0f, 482.0f, 672.0f, 1.0f}, EDGE_SUBTLE);

    if (!settingsStatusMessage.empty()) {
        label(target, fontBold, utf8(settingsStatusMessage), 16, 304.0f, 500.0f,
              settingsStatusIsError ? DANGER_TEXT : SUCCESS_TEXT, false, 672.0f);
    } else {
        const std::string settingsPath = storageManager ? storageManager->getSettingsFilePath() : "data/settings.txt";
        label(target, fontRegular,
              utf8("Tekan Simpan untuk menerapkan dan menulis pengaturan ke " + settingsPath + "."),
              15, 304.0f, 502.0f, MUTED, false, 672.0f);
    }

    drawControlButton(target, fontBold, SETTINGS_RECTS[SET_CANCEL], "Batal", mousePosition,
                      focusedControl == SET_CANCEL, pressedControl == SET_CANCEL);
    drawControlButton(target, fontBold, SETTINGS_RECTS[SET_SAVE], "Simpan", mousePosition,
                      focusedControl == SET_SAVE, pressedControl == SET_SAVE, false, ButtonStyle::PRIMARY);
}

void ScreenManager::drawHowToPlay(sf::RenderTarget& target) {
    using namespace RenderHelpers;

    label(target, fontBold, "Cara Bermain", 36, 96.0f, 44.0f, INK);
    drawControlButton(target, fontBold, HELP_RECTS[HELP_BACK_ID], "Kembali", mousePosition,
                      focusedControl == HELP_BACK_ID, pressedControl == HELP_BACK_ID);

    const char* tabNames[HELP_TAB_COUNT] = {"Kontrol", "8-Ball", "9-Ball"};
    for (int i = 0; i < HELP_TAB_COUNT; ++i) {
        const bool selected = (helpTabIndex == i);
        drawControlButton(target, fontBold, HELP_RECTS[i], tabNames[i], mousePosition,
                          focusedControl == i, pressedControl == i, selected,
                          ButtonStyle::SECONDARY, true, false, false, false, 18);
        if (selected) {
            fillRect(target, {HELP_RECTS[i].left, HELP_RECTS[i].top + HELP_RECTS[i].height - 3.0f,
                              HELP_RECTS[i].width, 3.0f}, ICE);
        }
    }
    fillRect(target, {96.0f, 162.0f, 1088.0f, 1.0f}, EDGE_SUBTLE);

    auto drawStepRow = [&](int num, const char* heading, const char* body, float x, float y, float width) {
        fillRect(target, {x, y + 2.0f, 28.0f, 28.0f}, CONTROL_SELECTED);
        fillRect(target, {x, y + 2.0f, 3.0f, 28.0f}, ICE);
        label(target, fontBold, std::to_string(num), 16, x + 15.0f, y + 5.0f, ICE, true);
        label(target, fontBold, heading, 18, x + 40.0f, y, INK, false, width - 40.0f);
        labelWrapped(target, fontRegular, body, 15, x + 40.0f, y + 26.0f, width - 40.0f, 21.0f, MUTED);
    };

    if (helpTabIndex == 0) {
        // Diagram visual kontrol biliar memakai aset asli meja, bola, dan power bar.
        drawPanelBox(target, {96.0f, 186.0f, 516.0f, 474.0f}, COLOR_WOOD_RAIL, 4.0f);
        label(target, fontBold, "Alur Bidik dan Power Bar", 20, 122.0f, 206.0f, INK);

        // Mini meja biliar
        const sf::FloatRect miniWood{122.0f, 246.0f, 392.0f, 250.0f};
        fillRect(target, miniWood, COLOR_WOOD_RAIL);
        fillRect(target, {miniWood.left + 14.0f, miniWood.top + 14.0f,
                          miniWood.width - 28.0f, miniWood.height - 28.0f}, COLOR_FELT);
        // Dua pocket kanan memakai tekstur rongga dan rim perbaikan Minggu 13.
        auto stampMiniPocket = [&](sf::Vector2f c, float sy) {
            sf::Sprite cav(cornerCavityTexture);
            cav.setOrigin(64.0f, 64.0f);
            cav.setPosition(c);
            cav.setScale(-0.38f, sy);
            target.draw(cav);
            sf::Sprite rim(cornerRimTexture);
            rim.setOrigin(64.0f, 64.0f);
            rim.setPosition(c);
            rim.setScale(-0.38f, sy);
            target.draw(rim);
        };
        stampMiniPocket({miniWood.left + miniWood.width - 15.0f, miniWood.top + 15.0f}, 0.38f);
        stampMiniPocket({miniWood.left + miniWood.width - 15.0f, miniWood.top + miniWood.height - 15.0f}, -0.38f);

        // Stik, bola putih, garis bidik, bola target
        const sf::Vector2f cuePos{262.0f, 392.0f};
        const sf::Vector2f objPos{404.0f, 326.0f};
        const sf::Vector2f ghostPos{377.0f, 339.0f};

        drawThickLine(target, {164.0f, 438.0f}, {238.0f, 403.0f}, 6.0f, sf::Color(225, 205, 175));
        drawThickLine(target, {236.0f, 404.0f}, {244.0f, 400.0f}, 5.5f, sf::Color(75, 185, 235));
        for (int s = 0; s < 8; ++s) {
            const float t0 = static_cast<float>(s) / 8.0f;
            const float t1 = t0 + 0.06f;
            const sf::Vector2f a = cuePos + (ghostPos - cuePos) * t0;
            const sf::Vector2f b = cuePos + (ghostPos - cuePos) * std::min(1.0f, t1);
            drawThickLine(target, a, b, 2.0f, sf::Color(255, 255, 255, 190));
        }
        drawThickLine(target, objPos, {474.0f, 286.0f}, 2.5f, ICE);

        sf::CircleShape ghost(14.0f);
        ghost.setOrigin(14.0f, 14.0f);
        ghost.setPosition(ghostPos);
        ghost.setFillColor(sf::Color(255, 255, 255, 24));
        ghost.setOutlineThickness(1.5f);
        ghost.setOutlineColor(sf::Color(255, 255, 255, 170));
        target.draw(ghost);

        drawBallSprite(target, ballTextures[0], cuePos, 28.0f);
        drawBallSprite(target, ballTextures[1], objPos, 28.0f);

        // Miniatur 15-bar PWR di samping kanan mini meja.
        label(target, fontBold, "PWR", 13, 558.0f, 246.0f, COLOR_DIAMOND, true);
        for (int i = 0; i < 12; ++i) {
            sf::Color col = (i < 4) ? sf::Color(46, 204, 113)
                                    : ((i < 8) ? sf::Color(241, 196, 15) : sf::Color(230, 126, 34));
            const bool lit = (i < 8);
            if (!lit) {
                col.r = static_cast<sf::Uint8>(col.r * 0.28f);
                col.g = static_cast<sf::Uint8>(col.g * 0.28f);
                col.b = static_cast<sf::Uint8>(col.b * 0.28f);
            }
            const float segY = 472.0f - static_cast<float>(i + 1) * 16.5f;
            fillRect(target, {542.0f, segY, 32.0f, 13.0f}, col);
        }
        label(target, fontBold, "67%", 14, 558.0f, 480.0f, INK, true);

        fillRect(target, {122.0f, 520.0f, 464.0f, 1.0f}, EDGE_SUBTLE);
        label(target, fontBold, "Pintasan Saat Bertanding", 16, 122.0f, 536.0f, ICE);
        label(target, fontRegular, "Mouse di meja: arahkan stik dan garis prediksi pantulan.", 15, 122.0f, 566.0f, INK);
        label(target, fontRegular, "Space: batalkan tarikan power sebelum bola dipukul.", 15, 122.0f, 592.0f, INK);
        label(target, fontRegular, "Esc atau tombol Jeda: jeda permainan dan buka pengaturan.", 15, 122.0f, 618.0f, MUTED);

        // 5 langkah kontrol di sisi kanan.
        drawStepRow(1, "Arahkan Bidikan",
                    "Gerakkan atau klik dan tahan di area meja untuk mengarahkan bola putih dan garis prediksi.",
                    646.0f, 192.0f, 536.0f);
        drawStepRow(2, "Atur Kekuatan pada Bar PWR",
                    "Klik dan tahan bar PWR di sisi kanan meja, lalu geser mouse untuk menyesuaikan persentase tenaga.",
                    646.0f, 286.0f, 536.0f);
        drawStepRow(3, "Lepas Tombol untuk Memukul",
                    "Lepaskan tombol kiri mouse saat kekuatan sesuai. Tekan Space sebelum melepas untuk membatalkan.",
                    646.0f, 380.0f, 536.0f);
        drawStepRow(4, "Penempatan Ball-in-Hand",
                    "Saat lawan melakukan foul, klik ruang hijau yang kosong pada meja untuk meletakkan bola putih.",
                    646.0f, 474.0f, 536.0f);
        drawStepRow(5, "Menu Jeda dan Pengaturan",
                    "Tekan Esc atau klik tombol Jeda di sudut kanan atas untuk membuka jeda, pengaturan, atau mulai ulang.",
                    646.0f, 568.0f, 536.0f);
    } else if (helpTabIndex == 1) {
        // Pita visual bola 8-Ball
        drawPanelBox(target, {96.0f, 184.0f, 1088.0f, 114.0f}, EDGE_SUBTLE, 1.0f);
        label(target, fontBold, "Bola Polos", 16, 124.0f, 200.0f, INK);
        for (int n = 1; n <= 7; ++n) {
            drawBallSprite(target, ballTextures[n], {140.0f + static_cast<float>(n - 1) * 44.0f, 256.0f}, 34.0f);
        }
        fillRect(target, {474.0f, 204.0f, 1.0f, 74.0f}, EDGE_SUBTLE);
        label(target, fontBold, "Bola Penentu", 16, 640.0f, 200.0f, COLOR_DIAMOND, true);
        drawBallSprite(target, ballTextures[8], {640.0f, 256.0f}, 38.0f);
        fillRect(target, {806.0f, 204.0f, 1.0f, 74.0f}, EDGE_SUBTLE);
        label(target, fontBold, "Bola Bergaris", 16, 838.0f, 200.0f, INK);
        for (int n = 9; n <= 15; ++n) {
            drawBallSprite(target, ballTextures[n], {856.0f + static_cast<float>(n - 9) * 44.0f, 256.0f}, 34.0f);
        }

        label(target, fontBold, "Tujuan dan Alur 8-Ball", 20, 96.0f, 322.0f, ICE);
        drawStepRow(1, "Break Shot",
                    "Pukulan pembuka sah bila minimal empat bola bernomor menyentuh bantalan atau ada bola yang masuk.",
                    96.0f, 362.0f, 520.0f);
        drawStepRow(2, "Penentuan Kelompok",
                    "Setelah break, meja terbuka. Bola sah pertama dari satu jenis saja menetapkan kelompok Bola Polos atau Bola Bergaris.",
                    96.0f, 444.0f, 520.0f);
        drawStepRow(3, "Pukulan Penentu Bola 8",
                    "Setelah semua bola kelompok Anda habis, masukkan bola 8 dengan kontak pertama pada bola 8 tanpa foul.",
                    96.0f, 526.0f, 520.0f);
        drawStepRow(4, "Melanjutkan Giliran",
                    "Pemain mempertahankan giliran selama memasukkan bola kelompoknya secara sah tanpa pelanggaran.",
                    96.0f, 604.0f, 520.0f);

        label(target, fontBold, "Foul dan Kekalahan Langsung", 20, 660.0f, 322.0f, COLOR_DIAMOND);
        drawStepRow(1, "Foul Memberi Ball-in-Hand",
                    "Bola putih masuk lubang, kontak pertama bukan bola target, atau tidak ada bola menyentuh bantalan.",
                    660.0f, 362.0f, 524.0f);
        drawStepRow(2, "Waktu Pukulan Habis",
                    "Jika batas waktu habis saat membidik, giliran berpindah ke lawan; saat menarik bar PWR, pukulan dilepas otomatis.",
                    660.0f, 444.0f, 524.0f);
        drawStepRow(3, "Bola 8 Masuk Saat Break",
                    "Bola 8 dikembalikan ke foot spot. Tanpa foul pemukul lanjut; bila foul lawan mendapat Ball-in-Hand.",
                    660.0f, 526.0f, 524.0f);
        drawStepRow(4, "Kalah Langsung",
                    "Memasukkan bola 8 sebelum kelompok habis, atau scratch ketika memasukkan bola 8, langsung kalah.",
                    660.0f, 604.0f, 524.0f);
    } else {
        // Pita visual urutan bola 9-Ball
        drawPanelBox(target, {96.0f, 184.0f, 1088.0f, 114.0f}, EDGE_SUBTLE, 1.0f);
        label(target, fontBold, "Urutan Target 9-Ball: Sentuh Nomor Terkecil Terlebih Dahulu", 17, 124.0f, 200.0f, INK);
        for (int n = 1; n <= 9; ++n) {
            const sf::Vector2f pos{160.0f + static_cast<float>(n - 1) * 114.0f, 256.0f};
            if (n == 1 || n == 9) {
                sf::CircleShape ring(22.0f);
                ring.setOrigin(22.0f, 22.0f);
                ring.setPosition(pos);
                ring.setFillColor(sf::Color::Transparent);
                ring.setOutlineThickness(2.2f);
                ring.setOutlineColor(n == 1 ? ICE : COLOR_DIAMOND);
                target.draw(ring);
            }
            drawBallSprite(target, ballTextures[n], pos, 36.0f);
        }

        label(target, fontBold, "Tujuan dan Alur 9-Ball", 20, 96.0f, 322.0f, ICE);
        drawStepRow(1, "Formasi 9 Bola",
                    "Permainan memakai bola 1 sampai 9 berbentuk belah ketupat dengan bola 1 di ujung depan dan bola 9 di tengah.",
                    96.0f, 362.0f, 520.0f);
        drawStepRow(2, "Kontak Pertama Terkecil",
                    "Bola putih wajib menyentuh bola bernomor terkecil yang masih berada di meja pada setiap pukulan.",
                    96.0f, 444.0f, 520.0f);
        drawStepRow(3, "Kemenangan Sah",
                    "Pemain yang memasukkan bola 9 secara sah setelah kontak pertama yang benar langsung memenangkan laga.",
                    96.0f, 526.0f, 520.0f);
        drawStepRow(4, "Melanjutkan Giliran",
                    "Selama kontak pertama sah dan minimal satu bola bernomor masuk tanpa foul, pemain terus bermain.",
                    96.0f, 604.0f, 520.0f);

        label(target, fontBold, "Foul dan Pengembalian Bola", 20, 660.0f, 322.0f, COLOR_DIAMOND);
        drawStepRow(1, "Foul Memberi Ball-in-Hand",
                    "Scratch, kontak pertama bukan nomor terkecil, atau tidak ada bola menyentuh bantalan memberi lawan Ball-in-Hand.",
                    660.0f, 362.0f, 524.0f);
        drawStepRow(2, "Waktu Pukulan Habis",
                    "Saat batas waktu habis ketika membidik, giliran berpindah ke lawan; saat menarik bar PWR, pukulan dilepas otomatis.",
                    660.0f, 444.0f, 524.0f);
        drawStepRow(3, "Bola 9 Masuk Saat Foul",
                    "Jika bola 9 masuk pada pukulan yang melanggar aturan, bola 9 dikembalikan ke foot spot dan laga berlanjut.",
                    660.0f, 526.0f, 524.0f);
        drawStepRow(4, "Bola 9 Saat Break Shot",
                    "Jika bola 9 masuk pada break shot yang sah, bola 9 dikembalikan ke foot spot dan pemukul tetap mendapat giliran.",
                    660.0f, 604.0f, 524.0f);
    }
}

void ScreenManager::drawExitConfirmOverlay(sf::RenderTarget& target) {
    using namespace RenderHelpers;

    drawMainMenu(target);
    fillRect(target, {0.0f, 0.0f, 1280.0f, 720.0f}, SCRIM);
    drawPanelBox(target, EXIT_PANEL, DANGER_EDGE, 3.0f);

    label(target, fontBold, "Keluar dari YouKnowBall?", 26, 640.0f, 274.0f, INK, true);
    label(target, fontRegular, "Aplikasi desktop akan ditutup.", 17, 640.0f, 322.0f, MUTED, true);

    drawControlButton(target, fontBold, EXIT_BUTTONS[0], "Batal", mousePosition,
                      focusedControl == 0, pressedControl == 0);
    drawControlButton(target, fontBold, EXIT_BUTTONS[1], "Keluar", mousePosition,
                      focusedControl == 1, pressedControl == 1, false, ButtonStyle::DANGER);
}

void ScreenManager::update(float deltaTime) {
    if (currentScreen == ScreenType::GAME) {
        if (matchSession.getState() == MatchState::PAUSED) {
            return;
        }
#ifdef YKB_DEBUG
        if (debugScenarioModalOpen) {
            return;
        }
#endif

        for (auto& animation : pocketAnimations) {
            animation.elapsed += deltaTime;
        }
        pocketAnimations.erase(std::remove_if(pocketAnimations.begin(), pocketAnimations.end(),
            [](const PocketAnimation& animation) {
                return animation.elapsed >= RenderHelpers::POCKET_ANIMATION_TIME;
            }), pocketAnimations.end());

        matchSession.update(deltaTime);

        for (const auto& entry : matchSession.takePocketEntries()) {
            pocketAnimations.push_back({entry, 0.0f});
        }

        // Respot dan penempatan ball-in-hand mengutamakan sprite bola yang aktif.
        pocketAnimations.erase(std::remove_if(pocketAnimations.begin(), pocketAnimations.end(),
            [&](const PocketAnimation& animation) {
                const auto* ball = matchSession.getTable().getBall(animation.entry.ballNumber);
                return !ball || !ball->isPocketed();
            }), pocketAnimations.end());

        // Tampilkan hasil setelah animasi bola terakhir turun ke lubang selesai.
        if (matchSession.getState() == MatchState::FINISHED && pocketAnimations.empty()) {
            previousScreen = currentScreen;
            currentScreen = ScreenType::RESULT;
            focusedControl = 0;
            pressedControl = -1;
        }
    }
}

void ScreenManager::render(sf::RenderTarget& target) {
    sf::View view(sf::FloatRect(0.0f, 0.0f, 1280.0f, 720.0f));
    view.setViewport(currentViewport);
    target.setView(view);

    switch (currentScreen) {
        case ScreenType::MAIN_MENU:
            drawMainMenu(target);
            break;
        case ScreenType::MATCH_SETUP:
            drawSetup(target);
            break;
        case ScreenType::GAME:
            drawGameplayScene(target, true);
            break;
        case ScreenType::PAUSE:
            drawPauseOverlay(target);
            break;
        case ScreenType::RESULT:
            drawResultOverlay(target);
            break;
        case ScreenType::HISTORY:
            drawHistory(target);
            break;
        case ScreenType::SETTINGS:
            drawSettings(target);
            break;
        case ScreenType::HOW_TO_PLAY:
            drawHowToPlay(target);
            break;
        case ScreenType::EXIT_CONFIRM:
            drawExitConfirmOverlay(target);
            break;
    }
}

void ScreenManager::setViewport(const sf::FloatRect& viewport) {
    currentViewport = viewport;
}

void ScreenManager::openMatchSetup() {
    beginSetup(setupConfig.gameType);
}

void ScreenManager::openSettings() {
    openSettingsFrom(currentScreen == ScreenType::PAUSE ? ScreenType::PAUSE : ScreenType::MAIN_MENU);
}

void ScreenManager::openHistory() {
    setScreen(ScreenType::HISTORY);
}

void ScreenManager::openHowToPlay() {
    setScreen(ScreenType::HOW_TO_PLAY);
}
