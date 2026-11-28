#ifndef AUDIO_MANAGER_HPP
#define AUDIO_MANAGER_HPP

/*
Program: YouKnowBall
Deskripsi: Definisi kelas AudioManager untuk pengelolaan volume musik dan SFX sesuai kontrak baseline
Penulis: Kelompok 9 - DPBO
*/

#include "GameTypes.hpp"
#include "GameStructs.hpp"

class AudioManager {
private:
    float musicVolume;
    float sfxVolume;
    bool initialized;
    bool assetsAvailable;

public:
    AudioManager();

    // Kontrak baseline README v04
    bool initialize();
    void playMusic();
    void stopMusic();
    void setMusicVolume(float volume);
    void setSfxVolume(float volume);
    void playSfx(SoundType sound);
    void applySettings(const AppSettings& settings);

    float getMusicVolume() const;
    float getSfxVolume() const;
    bool hasAudioAssets() const;
};

#endif // AUDIO_MANAGER_HPP
