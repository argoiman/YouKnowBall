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

    // Radius dan ketebalan pembatas
    constexpr float BALL_RADIUS = 15.0f;
    constexpr float BALL_DIAMETER = 2.0f * BALL_RADIUS;
    constexpr float CAPTURE_RADIUS = 23.0f;
    constexpr float RAIL_THICKNESS = 32.0f;
    constexpr float CORNER_CUT = 42.0f;
    constexpr float SIDE_HALF_MOUTH = 31.0f;
    constexpr float JAW_DEPTH = 19.0f;
    constexpr float DROP_DEPTH = 2.0f;

    struct CushionSegment {
        sf::Vector2f start;
        sf::Vector2f end;
        sf::Vector2f inward;
    };

    inline sf::Vector2f mouthCenter(const PocketData& pocket) {
        return (pocket.mouthA + pocket.mouthB) * 0.5f;
    }

    inline float dot(const sf::Vector2f& a, const sf::Vector2f& b) {
        return a.x * b.x + a.y * b.y;
    }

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
