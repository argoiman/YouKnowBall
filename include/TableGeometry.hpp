#ifndef TABLE_GEOMETRY_HPP
#define TABLE_GEOMETRY_HPP

/*
Program: YouKnowBall
Deskripsi: Konstanta geometri meja, area bermain, dan radius bola
Penulis: Kelompok 9 - DPBO
*/

#include <SFML/Graphics/Rect.hpp>
#include <SFML/System/Vector2.hpp>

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
