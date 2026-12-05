#ifndef AUDIO_MANAGER_HPP
#define AUDIO_MANAGER_HPP

/*
Program: YouKnowBall
Deskripsi: Definisi kelas AudioManager untuk mengelola musik latar, efek suara gameplay/UI, rolling kontinu, dan panning spasial berbasis SFML 2.4.2 Audio
Penulis: Kelompok 9 - DPBO
*/

#include <array>
#include <cstddef>
#include <string>
#include <vector>
#include <SFML/Audio.hpp>
#include "GameTypes.hpp"
#include "GameStructs.hpp"

class AudioManager {
public:
    enum class MusicTrack {
        NONE,
        MAIN_MENU,
        GAMEPLAY
    };

    struct RollingSnapshot {
        int movingBallCount = 0;
        float rmsSpeed = 0.0f;
        float maxSpeed = 0.0f;
        float primaryPosX = 640.0f;
        float spreadRatio = 0.0f;
        float secondaryPosX = 640.0f;
    };

private:
    static constexpr std::size_t SOUND_TYPE_COUNT = 7;
    static constexpr std::size_t SOUND_POOL_SIZE = 20;
    static constexpr std::size_t ROLLING_VOICE_COUNT = 2;

    enum class FadeState {
        IDLE,
        FADING_OUT,
        FADING_IN
    };

    struct SoundSlot {
        sf::Sound sound;
        SoundType type;
        float baseGain;
        float intensityFactor;
        float priority;
        float startedAt;
    };

    struct ScheduledSfx {
        SoundType type;
        float intensity;
        float tablePosX;
        float triggerTime;
    };

    struct RollingVoice {
        sf::Sound sound;
        float smoothedGain;
        float smoothedPan;
        float smoothedPitch;
        float loopStartOffset;
    };

    float musicVolume;
    float sfxVolume;
    bool initialized;
    bool musicAvailable;
    bool sfxAvailable;
    bool rollingAvailable;
    bool rollingPaused;
    bool rollingActiveDemand;
    std::string customAssetRoot;
    std::string mainMenuMusicPath;
    std::string gameplayMusicPath;

    // Buffer dideklarasikan lebih awal dari soundPool dan rollingVoices agar lifetime buffer selalu lebih panjang.
    std::array<std::vector<sf::SoundBuffer>, SOUND_TYPE_COUNT> sfxBuffers;
    std::vector<sf::SoundBuffer> softCueBuffers;
    std::vector<sf::SoundBuffer> softBallBuffers;
    std::vector<sf::SoundBuffer> softPocketBuffers;
    sf::SoundBuffer rollingBuffer;

    std::array<std::size_t, SOUND_TYPE_COUNT> lastVariationIndex;
    std::array<std::size_t, SOUND_TYPE_COUNT> sfxPlayCounts;
    std::array<SoundSlot, SOUND_POOL_SIZE> soundPool;
    std::array<RollingVoice, ROLLING_VOICE_COUNT> rollingVoices;
    std::vector<ScheduledSfx> pendingSfx;

    sf::Music music;
    MusicTrack activeTrack;
    MusicTrack targetTrack;
    FadeState fadeState;
    float fadeFactor;
    float elapsedClock;
    unsigned int rngState;

    std::size_t rollingStartCount;
    std::size_t voiceStealCount;
    float lastPlayedPan;

    static std::size_t toIndex(SoundType type);
    static bool isSpatialGameplaySfx(SoundType type);
    static float computeTablePan(float tablePosX);
    static float trackBaseGain(MusicTrack track);
    static float categoryBaseGain(SoundType type);
    static std::size_t categoryVoiceLimit(SoundType type);
    static float computeIntensityFactor(SoundType type, float intensity);

    std::string resolveAudioBaseDir() const;
    bool openAndStartTrack(MusicTrack track, float initialFade);
    void applyMusicGain();
    void applyActiveSfxVolumes();
    void applyRollingVolumes();
    void dispatchSfx(SoundType sound, float intensity, float tablePosX);
    std::size_t pickVariation(std::size_t typeIdx, std::size_t count);

public:
    AudioManager();
    ~AudioManager();

    AudioManager(const AudioManager&) = delete;
    AudioManager& operator=(const AudioManager&) = delete;

    // Kontrak baseline README v04
    bool initialize();
    void playMusic();
    void stopMusic();
    void setMusicVolume(float volume);
    void setSfxVolume(float volume);
    void playSfx(SoundType sound);
    void applySettings(const AppSettings& settings);

    // Integrasi konteks musik, intensitas tumbukan, penjadwalan mikro, rolling kontinu, dan panning spasial
    void setAssetRoot(const std::string& rootPath);
    void setMusicContext(MusicTrack track);
    void playSfx(SoundType sound, float intensity);
    void playSfxAt(SoundType sound, float intensity, float tablePosX, float delaySeconds = 0.0f);
    void updateRolling(const RollingSnapshot& snapshot, float deltaTime);
    void setRollingPaused(bool paused);
    void stopRolling();
    void clearPendingGameplaySfx();
    void update(float deltaTime);
    void shutdown();

    float getMusicVolume() const;
    float getSfxVolume() const;
    float getEffectiveMusicVolume() const;
    float getMusicOffsetSeconds() const;
    bool hasAudioAssets() const;
    bool isMusicPlaying() const;
    MusicTrack getActiveTrack() const;
    MusicTrack getTargetTrack() const;
    std::size_t getActiveSfxCount() const;
    std::size_t getSfxPlayCount(SoundType sound) const;
    bool isRollingActive() const;
    bool isRollingPaused() const;
    float getRollingEffectiveVolume() const;
    float getRollingPan() const;
    std::size_t getRollingStartCount() const;
    std::size_t getPendingSfxCount() const;
    std::size_t getVoiceStealCount() const;
    float getLastPlayedPan() const;
    void resetDiagnostics();
};

#endif // AUDIO_MANAGER_HPP
