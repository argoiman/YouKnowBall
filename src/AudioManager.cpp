/*
Program: YouKnowBall
Deskripsi: Implementasi baseline AudioManager untuk menerima dan menyimpan pengaturan volume (aset audio penuh dijadwalkan Minggu 14)
Penulis: Kelompok 9 - DPBO
*/

#include "AudioManager.hpp"
#include <algorithm>

AudioManager::AudioManager()
    : musicVolume(70.0f),
      sfxVolume(85.0f),
      initialized(false),
      assetsAvailable(false) {
}

bool AudioManager::initialize() {
    initialized = true;
    // Aset musik dan efek suara belum dibundel pada Minggu 13; pengaturan volume tetap disimpan.
    assetsAvailable = false;
    return true;
}

void AudioManager::playMusic() {
    if (!initialized || !assetsAvailable) return;
}

void AudioManager::stopMusic() {
    if (!initialized || !assetsAvailable) return;
}

void AudioManager::setMusicVolume(float volume) {
    musicVolume = std::max(0.0f, std::min(100.0f, volume));
}

void AudioManager::setSfxVolume(float volume) {
    sfxVolume = std::max(0.0f, std::min(100.0f, volume));
}

void AudioManager::playSfx(SoundType sound) {
    (void)sound;
    if (!initialized || !assetsAvailable) return;
}

void AudioManager::applySettings(const AppSettings& settings) {
    setMusicVolume(settings.musicVolume);
    setSfxVolume(settings.sfxVolume);
}

float AudioManager::getMusicVolume() const {
    return musicVolume;
}

float AudioManager::getSfxVolume() const {
    return sfxVolume;
}

bool AudioManager::hasAudioAssets() const {
    return assetsAvailable;
}
