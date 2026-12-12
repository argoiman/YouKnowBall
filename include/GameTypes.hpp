#ifndef GAME_TYPES_HPP
#define GAME_TYPES_HPP

/*
Program: YouKnowBall
Deskripsi: Definisi enumerasi pendukung permainan biliar
Penulis: Kelompok 9 - DPBO
*/

enum class GameType {
    EIGHT_BALL,
    NINE_BALL
};

enum class OpponentType {
    LOCAL_PLAYER,
    BOT
};

enum class DisplayMode {
    WINDOWED,
    FULLSCREEN
};

enum class ScreenType {
    MAIN_MENU,
    MATCH_SETUP,
    GAME,
    PAUSE,
    RESULT,
    HISTORY,
    SETTINGS,
    HOW_TO_PLAY,
    EXIT_CONFIRM
};

enum class MatchState {
    SETUP,
    WAITING,
    AIMING,
    POWER_SETTING,
    BALL_IN_HAND,
    SIMULATING,
    PAUSED,
    FINISHED
};

enum class BallGroup {
    NONE,
    SOLID,
    STRIPE
};

enum class FoulType {
    NONE,
    SCRATCH,
    WRONG_BALL_FIRST,
    NO_CUSHION,
    POCKETED_8_EARLY
};

enum class SoundType {
    BALL_COLLISION,
    CUSHION_HIT,
    BALL_POCKETED,
    CUE_HIT,
    UI_CLICK,
    UI_CHANGE,
    PLAYER_TURN
};

#endif // GAME_TYPES_HPP
