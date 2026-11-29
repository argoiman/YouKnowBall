#ifndef TABLE_GEOMETRY_HPP
#define TABLE_GEOMETRY_HPP

/*
Program: YouKnowBall
Deskripsi: Konstanta geometri meja, area bermain, dan radius bola
Penulis: Kelompok 9 - DPBO
*/

#include <SFML/Graphics/Rect.hpp>
#include <SFML/System/Vector2.hpp>
#include "PocketData.hpp"

namespace TableGeometry {
    // Area bermain meja biliar (playingArea)
    constexpr float PLAYING_AREA_X = 160.0f;
    constexpr float PLAYING_AREA_Y = 140.0f;
    constexpr float PLAYING_AREA_WIDTH = 960.0f;
    constexpr float PLAYING_AREA_HEIGHT = 480.0f;

    // Radius bola dan ukuran konstruksi meja (satuan piksel logis 1280x720)
    constexpr float BALL_RADIUS = 15.0f;
    constexpr float BALL_DIAMETER = 2.0f * BALL_RADIUS;
    constexpr float CAPTURE_RADIUS = 22.8f;
    constexpr float RAIL_THICKNESS = 32.0f;
    constexpr float OUTER_FRAME_INSET = RAIL_THICKNESS + 8.0f;
    constexpr float OUTER_CORNER_RADIUS = 32.0f;

    // Cushion, jaw, dan bukaan pocket (corner ~144 deg, side ~117 deg)
    constexpr float CUSHION_WIDTH = 16.0f;
    constexpr float CUSHION_BEVEL = 4.5f;
    constexpr float FELT_SHADOW_WIDTH = 7.0f;
    constexpr float CORNER_CUT = 38.5f;
    constexpr float SIDE_HALF_MOUTH = 30.0f;

    // Pusat rongga sirkular, radius lubang, dan bingkai rim logam
    constexpr float CORNER_POCKET_OFFSET = 8.0f;
    constexpr float SIDE_POCKET_OFFSET = 15.2f;
    constexpr float CORNER_HOLE_RADIUS = 22.8f;
    constexpr float CORNER_RIM_WIDTH = 3.2f;
    constexpr float SIDE_HOLE_RADIUS = 19.8f;
    constexpr float SIDE_RIM_WIDTH = 2.7f;

    // Kedalaman shelf hingga batas jatuh di tengah mulut
    constexpr float CORNER_SHELF_DEPTH = 15.74f;
    constexpr float SIDE_SHELF_DEPTH = 4.0f;
    constexpr float SIDE_SHELF_CURVE = 2.0f;

    constexpr int SHELF_STEPS = 12;
    constexpr int LINER_STEPS = 16;

    struct CushionSegment {
        sf::Vector2f start;
        sf::Vector2f end;
        sf::Vector2f inward;
        bool countsAsCushion{true};

        CushionSegment() = default;
        CushionSegment(const sf::Vector2f& s, const sf::Vector2f& e,
                       const sf::Vector2f& in, bool counts = true)
            : start(s), end(e), inward(in), countsAsCushion(counts) {}
    };

    inline sf::Vector2f mouthCenter(const PocketData& pocket) {
        return (pocket.mouthA + pocket.mouthB) * 0.5f;
    }

    inline float dot(const sf::Vector2f& a, const sf::Vector2f& b) {
        return a.x * b.x + a.y * b.y;
    }

    sf::Vector2f unit(sf::Vector2f v);
    sf::Vector2f closestPoint(const CushionSegment& edge, sf::Vector2f point);
    sf::Vector2f shelfPoint(const PocketData& pocket, float fraction);
    sf::Vector2f linerPoint(const PocketData& pocket, int step);
    sf::Vector2f dropCenter(const PocketData& pocket);
    float shelfDepthAt(const PocketData& pocket, sf::Vector2f point);
    bool inMouth(const PocketData& pocket, sf::Vector2f point);
    bool isInsideDropZone(const PocketData& pocket, sf::Vector2f point, float radius);

    bool sweepCushion(const CushionSegment& edge, sf::Vector2f start, sf::Vector2f motion,
                      float radius, float& time, sf::Vector2f& normal);
    bool sweepDrop(const PocketData& pocket, sf::Vector2f start, sf::Vector2f motion,
                   float radius, float& time);

    // Titik spot meja
    constexpr float HEAD_SPOT_X = PLAYING_AREA_X + PLAYING_AREA_WIDTH * 0.25f; // 400.0f
    constexpr float HEAD_SPOT_Y = PLAYING_AREA_Y + PLAYING_AREA_HEIGHT * 0.5f; // 380.0f
    constexpr float FOOT_SPOT_X = PLAYING_AREA_X + PLAYING_AREA_WIDTH * 0.75f; // 880.0f
    constexpr float FOOT_SPOT_Y = PLAYING_AREA_Y + PLAYING_AREA_HEIGHT * 0.5f; // 380.0f

    inline sf::FloatRect getPlayingArea() {
        return sf::FloatRect(PLAYING_AREA_X, PLAYING_AREA_Y, PLAYING_AREA_WIDTH, PLAYING_AREA_HEIGHT);
    }
}

#endif // TABLE_GEOMETRY_HPP
