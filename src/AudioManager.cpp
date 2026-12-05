/*
Program: YouKnowBall
Deskripsi: Implementasi AudioManager berbasis SFML 2.4.2 Audio untuk BGM loop, SFX gameplay/UI, rolling kontinu, dan panning spasial
Penulis: Kelompok 9 - DPBO
*/

#include "AudioManager.hpp"
#include <algorithm>
#include <cmath>
#include <fstream>

namespace {
constexpr float FADE_OUT_DURATION = 0.35f;
constexpr float FADE_IN_DURATION = 0.40f;
constexpr float TABLE_CENTER_X = 640.0f;
constexpr float TABLE_HALF_WIDTH = 480.0f;
constexpr float MAX_STEREO_PAN = 0.32f;
constexpr float ROLLING_BASE_GAIN = 0.48f;
constexpr float MIN_STEAL_AGE_SECONDS = 0.025f;
constexpr float MAX_SCHEDULE_DELAY_SECONDS = 0.030f;

bool fileReadable(const std::string& path) {
    std::ifstream f(path.c_str(), std::ios::binary);
    return f.good();
}

float clamp01(float v) {
    return std::max(0.0f, std::min(1.0f, v));
}

float clampVolume(float v) {
    return std::max(0.0f, std::min(100.0f, v));
}

void configureSpatialPosition(sf::Sound& sound, float pan, bool spatial) {
    sound.setRelativeToListener(true);
    sound.setMinDistance(5.0f);
    sound.setAttenuation(0.0f);
    if (!spatial) {
        sound.setPosition(0.0f, 0.0f, 0.0f);
        return;
    }
    const float clampedPan = std::max(-0.65f, std::min(0.65f, pan));
    const float z = -std::sqrt(std::max(0.05f, 1.0f - clampedPan * clampedPan));
    sound.setPosition(clampedPan, 0.0f, z);
}
} // namespace

AudioManager::AudioManager()
    : musicVolume(25.0f),
      sfxVolume(75.0f),
      initialized(false),
      musicAvailable(false),
      sfxAvailable(false),
      rollingAvailable(false),
      rollingPaused(false),
      rollingActiveDemand(false),
      activeTrack(MusicTrack::NONE),
      targetTrack(MusicTrack::NONE),
      fadeState(FadeState::IDLE),
      fadeFactor(0.0f),
      elapsedClock(0.0f),
      rngState(0x9E3779B9u),
      rollingStartCount(0),
      voiceStealCount(0),
      lastPlayedPan(0.0f) {
    lastVariationIndex.fill(0);
    sfxPlayCounts.fill(0);
    for (std::size_t i = 0; i < SOUND_POOL_SIZE; ++i) {
        soundPool[i].type = SoundType::UI_CLICK;
        soundPool[i].baseGain = 1.0f;
        soundPool[i].intensityFactor = 1.0f;
        soundPool[i].priority = 0.0f;
        soundPool[i].startedAt = 0.0f;
    }
    for (std::size_t i = 0; i < ROLLING_VOICE_COUNT; ++i) {
        rollingVoices[i].smoothedGain = 0.0f;
        rollingVoices[i].smoothedPan = 0.0f;
        rollingVoices[i].smoothedPitch = 1.0f;
        rollingVoices[i].loopStartOffset = (i == 0) ? 0.0f : 1.58f;
    }
}

AudioManager::~AudioManager() {
    shutdown();
}

std::size_t AudioManager::toIndex(SoundType type) {
    switch (type) {
        case SoundType::BALL_COLLISION: return 0;
        case SoundType::CUSHION_HIT:    return 1;
        case SoundType::BALL_POCKETED:  return 2;
        case SoundType::CUE_HIT:        return 3;
        case SoundType::UI_CLICK:       return 4;
        case SoundType::UI_CHANGE:      return 5;
        case SoundType::PLAYER_TURN:    return 6;
    }
    return 4;
}

bool AudioManager::isSpatialGameplaySfx(SoundType type) {
    return type == SoundType::CUE_HIT ||
           type == SoundType::BALL_COLLISION ||
           type == SoundType::CUSHION_HIT ||
           type == SoundType::BALL_POCKETED;
}

float AudioManager::computeTablePan(float tablePosX) {
    const float norm = std::max(-1.0f, std::min(1.0f, (tablePosX - TABLE_CENTER_X) / TABLE_HALF_WIDTH));
    return norm * MAX_STEREO_PAN;
}

float AudioManager::trackBaseGain(MusicTrack track) {
    // Tetap mempertahankan keseimbangan BGM yang telah disetujui pengguna.
    if (track == MusicTrack::MAIN_MENU) return 0.605f;
    if (track == MusicTrack::GAMEPLAY) return 0.682f;
    return 0.0f;
}

float AudioManager::categoryBaseGain(SoundType type) {
    // Gameplay SFX memakai gain penuh (dikalibrasi offline +4 dB dengan headroom < -1.6 dBFS);
    // SFX UI dan giliran dipertahankan persis seperti versi yang telah disetujui.
    switch (type) {
        case SoundType::CUE_HIT:        return 1.000f;
        case SoundType::BALL_COLLISION: return 1.000f;
        case SoundType::BALL_POCKETED:  return 1.000f;
        case SoundType::CUSHION_HIT:    return 0.950f;
        case SoundType::UI_CHANGE:      return 0.972f;
        case SoundType::UI_CLICK:       return 0.675f;
        case SoundType::PLAYER_TURN:    return 0.648f;
    }
    return 0.810f;
}

std::size_t AudioManager::categoryVoiceLimit(SoundType type) {
    switch (type) {
        case SoundType::BALL_COLLISION: return 8;
        case SoundType::CUSHION_HIT:    return 5;
        case SoundType::BALL_POCKETED:  return 4;
        case SoundType::CUE_HIT:        return 2;
        case SoundType::UI_CLICK:       return 2;
        case SoundType::UI_CHANGE:      return 2;
        case SoundType::PLAYER_TURN:    return 1;
    }
    return 2;
}

float AudioManager::computeIntensityFactor(SoundType type, float intensity) {
    const float x = clamp01(intensity);
    switch (type) {
        case SoundType::CUE_HIT:
            return 0.24f + 0.76f * std::pow(x, 1.25f);
        case SoundType::BALL_COLLISION:
            return 0.14f + 0.86f * std::pow(x, 1.28f);
        case SoundType::CUSHION_HIT:
            return 0.16f + 0.84f * std::pow(x, 1.25f);
        case SoundType::BALL_POCKETED:
            return 0.48f + 0.52f * std::pow(x, 1.10f);
        case SoundType::UI_CLICK:
        case SoundType::UI_CHANGE:
        case SoundType::PLAYER_TURN:
            return 1.0f;
    }
    return 1.0f;
}

void AudioManager::setAssetRoot(const std::string& rootPath) {
    customAssetRoot = rootPath;
}

std::string AudioManager::resolveAudioBaseDir() const {
    if (!customAssetRoot.empty()) {
        std::string root = customAssetRoot;
        if (!root.empty() && root.back() != '/' && root.back() != '\\') {
            root.push_back('/');
        }
        return root;
    }

    const std::vector<std::string> candidates = {
        "assets/audio/",
        "../assets/audio/",
        "../../assets/audio/"
    };
    for (std::size_t i = 0; i < candidates.size(); ++i) {
        if (fileReadable(candidates[i] + "music/main_menu.ogg") ||
            fileReadable(candidates[i] + "sfx/ball_shoot_1.wav")) {
            return candidates[i];
        }
    }
    return "assets/audio/";
}

bool AudioManager::initialize() {
    shutdown();

    sf::Listener::setPosition(0.0f, 0.0f, 0.0f);
    sf::Listener::setDirection(0.0f, 0.0f, -1.0f);
    sf::Listener::setUpVector(0.0f, 1.0f, 0.0f);

    const std::string base = resolveAudioBaseDir();
    mainMenuMusicPath = base + "music/main_menu.ogg";
    gameplayMusicPath = base + "music/gameplay.ogg";

    const bool hasMenuMusic = fileReadable(mainMenuMusicPath);
    const bool hasGameMusic = fileReadable(gameplayMusicPath);
    musicAvailable = hasMenuMusic || hasGameMusic;

    auto loadIntoVector = [&](std::vector<sf::SoundBuffer>& target, const std::vector<std::string>& filenames) {
        target.clear();
        for (std::size_t i = 0; i < filenames.size(); ++i) {
            const std::string fullPath = base + "sfx/" + filenames[i];
            if (!fileReadable(fullPath)) {
                continue;
            }
            sf::SoundBuffer buffer;
            if (buffer.loadFromFile(fullPath)) {
                target.push_back(buffer);
            }
        }
    };

    auto loadVariations = [&](SoundType type, const std::vector<std::string>& filenames) {
        std::vector<sf::SoundBuffer>& target = sfxBuffers[toIndex(type)];
        loadIntoVector(target, filenames);
        if (!target.empty()) {
            sfxAvailable = true;
        }
    };

    loadVariations(SoundType::CUE_HIT, {
        "ball_shoot_1.wav",
        "ball_shoot_2.wav",
        "ball_shoot_3.wav",
        "ball_shoot_4.wav"
    });
    loadIntoVector(softCueBuffers, {
        "ball_shoot_soft_1.wav",
        "ball_shoot_soft_2.wav"
    });

    loadVariations(SoundType::BALL_COLLISION, {
        "ball_collide_ball_1.wav",
        "ball_collide_ball_2.wav",
        "ball_collide_ball_3.wav",
        "ball_collide_ball_4.wav",
        "ball_collide_ball_5.wav"
    });
    loadIntoVector(softBallBuffers, {
        "ball_collide_ball_soft_1.wav",
        "ball_collide_ball_soft_2.wav"
    });

    loadVariations(SoundType::CUSHION_HIT, {
        "ball_collide_wall_1.wav",
        "ball_collide_wall_2.wav",
        "ball_collide_wall_3.wav"
    });
    loadVariations(SoundType::BALL_POCKETED, {
        "ball_dropped_in_hole.wav"
    });
    loadIntoVector(softPocketBuffers, {
        "ball_dropped_in_hole_soft.wav"
    });

    loadVariations(SoundType::UI_CLICK, {
        "menu_click_button.wav"
    });
    loadVariations(SoundType::UI_CHANGE, {
        "ui_change_1.wav",
        "ui_change_2.wav"
    });
    loadVariations(SoundType::PLAYER_TURN, {
        "player_turn.wav"
    });

    const std::string rollPath = base + "sfx/ball_roll_felt.wav";
    if (fileReadable(rollPath) && rollingBuffer.loadFromFile(rollPath)) {
        rollingAvailable = true;
        sfxAvailable = true;
        for (std::size_t i = 0; i < ROLLING_VOICE_COUNT; ++i) {
            rollingVoices[i].sound.setBuffer(rollingBuffer);
            rollingVoices[i].sound.setLoop(true);
            rollingVoices[i].sound.setVolume(0.0f);
            configureSpatialPosition(rollingVoices[i].sound, 0.0f, true);
        }
    }

    initialized = true;
    return musicAvailable || sfxAvailable;
}

bool AudioManager::openAndStartTrack(MusicTrack track, float initialFade) {
    if (track == MusicTrack::NONE) {
        music.stop();
        activeTrack = MusicTrack::NONE;
        fadeFactor = 0.0f;
        fadeState = FadeState::IDLE;
        return true;
    }

    const std::string& path = (track == MusicTrack::MAIN_MENU) ? mainMenuMusicPath : gameplayMusicPath;
    if (!fileReadable(path) || !music.openFromFile(path)) {
        activeTrack = MusicTrack::NONE;
        fadeFactor = 0.0f;
        fadeState = FadeState::IDLE;
        return false;
    }

    music.setLoop(true);
    music.setRelativeToListener(true);
    music.setPosition(0.0f, 0.0f, 0.0f);
    activeTrack = track;
    fadeFactor = clamp01(initialFade);
    applyMusicGain();
    music.play();
    return true;
}

void AudioManager::applyMusicGain() {
    if (activeTrack == MusicTrack::NONE) {
        return;
    }
    const float effective = clampVolume(musicVolume * trackBaseGain(activeTrack) * fadeFactor);
    music.setVolume(effective);
}

void AudioManager::applyActiveSfxVolumes() {
    for (std::size_t i = 0; i < SOUND_POOL_SIZE; ++i) {
        if (soundPool[i].sound.getStatus() == sf::Sound::Playing) {
            const float effective = clampVolume(sfxVolume * soundPool[i].baseGain * soundPool[i].intensityFactor);
            soundPool[i].sound.setVolume(effective);
        }
    }
    applyRollingVolumes();
}

void AudioManager::applyRollingVolumes() {
    if (!rollingAvailable) {
        return;
    }
    for (std::size_t i = 0; i < ROLLING_VOICE_COUNT; ++i) {
        const float vol = (sfxVolume <= 0.0f || rollingPaused)
                              ? 0.0f
                              : clampVolume(sfxVolume * ROLLING_BASE_GAIN * rollingVoices[i].smoothedGain);
        rollingVoices[i].sound.setVolume(vol);
    }
}

std::size_t AudioManager::pickVariation(std::size_t typeIdx, std::size_t count) {
    if (count <= 1) {
        return 0;
    }

    rngState ^= rngState << 13;
    rngState ^= rngState >> 17;
    rngState ^= rngState << 5;

    std::size_t idx = static_cast<std::size_t>(rngState % count);
    if (idx == lastVariationIndex[typeIdx]) {
        idx = (idx + 1) % count;
    }
    lastVariationIndex[typeIdx] = idx;
    return idx;
}

void AudioManager::setMusicContext(MusicTrack desired) {
    if (!initialized) {
        return;
    }

    if (desired == targetTrack) {
        if (desired != MusicTrack::NONE && activeTrack == desired &&
            music.getStatus() != sf::SoundSource::Playing) {
            music.play();
        }
        return;
    }

    targetTrack = desired;

    if (activeTrack == MusicTrack::NONE) {
        if (desired == MusicTrack::NONE) {
            fadeState = FadeState::IDLE;
            fadeFactor = 0.0f;
            return;
        }
        if (openAndStartTrack(desired, 0.0f)) {
            fadeState = FadeState::FADING_IN;
        }
        return;
    }

    if (desired == activeTrack) {
        fadeState = (fadeFactor < 1.0f) ? FadeState::FADING_IN : FadeState::IDLE;
        return;
    }

    fadeState = FadeState::FADING_OUT;
}

void AudioManager::playMusic() {
    if (!initialized) {
        return;
    }
    setMusicContext(activeTrack == MusicTrack::NONE ? MusicTrack::MAIN_MENU : activeTrack);
}

void AudioManager::stopMusic() {
    music.stop();
    activeTrack = MusicTrack::NONE;
    targetTrack = MusicTrack::NONE;
    fadeState = FadeState::IDLE;
    fadeFactor = 0.0f;
}

void AudioManager::setMusicVolume(float volume) {
    musicVolume = clampVolume(volume);
    applyMusicGain();
}

void AudioManager::setSfxVolume(float volume) {
    sfxVolume = clampVolume(volume);
    applyActiveSfxVolumes();
}

void AudioManager::playSfx(SoundType sound) {
    playSfxAt(sound, 1.0f, TABLE_CENTER_X, 0.0f);
}

void AudioManager::playSfx(SoundType sound, float intensity) {
    playSfxAt(sound, intensity, TABLE_CENTER_X, 0.0f);
}

void AudioManager::playSfxAt(SoundType sound, float intensity, float tablePosX, float delaySeconds) {
    if (!initialized || !sfxAvailable || sfxVolume <= 0.0f) {
        return;
    }
    if (delaySeconds <= 0.0005f) {
        dispatchSfx(sound, intensity, tablePosX);
        return;
    }
    const float clampedDelay = std::min(MAX_SCHEDULE_DELAY_SECONDS, delaySeconds);
    if (pendingSfx.size() < 24) {
        pendingSfx.push_back({sound, clamp01(intensity), tablePosX, elapsedClock + clampedDelay});
    }
}

void AudioManager::dispatchSfx(SoundType sound, float intensity, float tablePosX) {
    if (!initialized || !sfxAvailable || sfxVolume <= 0.0f) {
        return;
    }

    const std::size_t typeIdx = toIndex(sound);
    const float clampedIntensity = clamp01(intensity);

    const std::vector<sf::SoundBuffer>* bank = &sfxBuffers[typeIdx];
    if (sound == SoundType::CUE_HIT && clampedIntensity < 0.30f && !softCueBuffers.empty()) {
        bank = &softCueBuffers;
    } else if (sound == SoundType::BALL_COLLISION && clampedIntensity < 0.25f && !softBallBuffers.empty()) {
        bank = &softBallBuffers;
    } else if (sound == SoundType::BALL_POCKETED && clampedIntensity < 0.32f && !softPocketBuffers.empty()) {
        bank = &softPocketBuffers;
    }

    if (bank->empty()) {
        return;
    }

    const float baseGain = categoryBaseGain(sound);
    const float intensityFactor = computeIntensityFactor(sound, clampedIntensity);
    const float rawVol = clampVolume(sfxVolume * baseGain * intensityFactor);
    if (rawVol <= 0.1f) {
        return;
    }

    const float priority = baseGain * intensityFactor +
                           ((sound == SoundType::CUE_HIT || sound == SoundType::BALL_POCKETED) ? 0.30f : 0.0f);
    const std::size_t catLimit = categoryVoiceLimit(sound);

    std::size_t freeSlot = SOUND_POOL_SIZE;
    std::size_t catActiveCount = 0;
    std::size_t weakestAgedCatSlot = SOUND_POOL_SIZE;
    float weakestAgedCatPriority = 1e9f;
    std::size_t oldestCatSlot = SOUND_POOL_SIZE;
    float oldestCatTime = 1e9f;

    std::size_t weakestAnySlot = SOUND_POOL_SIZE;
    float weakestAnyScore = 1e9f;

    for (std::size_t i = 0; i < SOUND_POOL_SIZE; ++i) {
        const bool playing = (soundPool[i].sound.getStatus() == sf::Sound::Playing);
        if (!playing) {
            if (freeSlot == SOUND_POOL_SIZE) {
                freeSlot = i;
            }
            continue;
        }

        const float age = elapsedClock - soundPool[i].startedAt;
        if (soundPool[i].type == sound) {
            ++catActiveCount;
            if (age >= MIN_STEAL_AGE_SECONDS && soundPool[i].priority < weakestAgedCatPriority) {
                weakestAgedCatPriority = soundPool[i].priority;
                weakestAgedCatSlot = i;
            }
            if (soundPool[i].startedAt < oldestCatTime) {
                oldestCatTime = soundPool[i].startedAt;
                oldestCatSlot = i;
            }
        }

        const float agePenalty = std::min(0.45f, age * 0.8f);
        const float freshProtection = (age < MIN_STEAL_AGE_SECONDS) ? 1.5f : 0.0f;
        const float score = soundPool[i].priority + freshProtection - agePenalty;
        if (score < weakestAnyScore) {
            weakestAnyScore = score;
            weakestAnySlot = i;
        }
    }

    std::size_t chosen = SOUND_POOL_SIZE;
    bool stoleVoice = false;
    if (catActiveCount >= catLimit) {
        const bool discreteEvent = (sound != SoundType::BALL_COLLISION && sound != SoundType::CUSHION_HIT);
        if (discreteEvent && oldestCatSlot < SOUND_POOL_SIZE) {
            chosen = oldestCatSlot;
            stoleVoice = true;
        } else if (weakestAgedCatSlot < SOUND_POOL_SIZE && priority > weakestAgedCatPriority + 0.04f) {
            chosen = weakestAgedCatSlot;
            stoleVoice = true;
        } else if (oldestCatSlot < SOUND_POOL_SIZE && (elapsedClock - oldestCatTime) >= 0.065f) {
            chosen = oldestCatSlot;
            stoleVoice = true;
        } else {
            return;
        }
    } else if (freeSlot < SOUND_POOL_SIZE) {
        chosen = freeSlot;
    } else if (weakestAnySlot < SOUND_POOL_SIZE && priority > weakestAnyScore) {
        chosen = weakestAnySlot;
        stoleVoice = true;
    } else {
        return;
    }

    if (stoleVoice) {
        ++voiceStealCount;
    }

    // Skala headroom polifoni khusus tumpukan tumbukan bola bersamaan saat break agar mix 100% BGM+SFX < -1 dBFS.
    float polyHeadroom = 1.0f;
    if (sound == SoundType::BALL_COLLISION && catActiveCount >= 1) {
        polyHeadroom = 1.0f / std::sqrt(1.0f + 0.85f * static_cast<float>(catActiveCount));
    }
    const float adjustedIntensity = intensityFactor * polyHeadroom;
    const float finalVol = clampVolume(sfxVolume * baseGain * adjustedIntensity);

    const std::size_t varIdx = pickVariation(typeIdx, bank->size());
    SoundSlot& slot = soundPool[chosen];
    slot.sound.stop();
    slot.sound.setBuffer((*bank)[varIdx]);
    slot.type = sound;
    slot.baseGain = baseGain;
    slot.intensityFactor = adjustedIntensity;
    slot.priority = priority;
    slot.startedAt = elapsedClock;

    float pitch = 1.0f;
    if (sound == SoundType::BALL_COLLISION || sound == SoundType::CUSHION_HIT) {
        rngState ^= rngState << 13;
        rngState ^= rngState >> 17;
        rngState ^= rngState << 5;
        const float jitter = (static_cast<float>(rngState & 0xFFu) / 255.0f - 0.5f) * 0.03f;
        pitch = (0.98f + 0.04f * clampedIntensity) + jitter;
    } else if (sound == SoundType::CUE_HIT) {
        rngState ^= rngState << 13;
        rngState ^= rngState >> 17;
        rngState ^= rngState << 5;
        const float jitter = (static_cast<float>(rngState & 0xFFu) / 255.0f - 0.5f) * 0.02f;
        pitch = (0.98f + 0.03f * clampedIntensity) + jitter;
    } else if (sound == SoundType::BALL_POCKETED) {
        pitch = 0.97f + 0.06f * clampedIntensity;
    }

    const bool spatial = isSpatialGameplaySfx(sound);
    const float pan = spatial ? computeTablePan(tablePosX) : 0.0f;
    configureSpatialPosition(slot.sound, pan, spatial);
    lastPlayedPan = pan;

    slot.sound.setPitch(pitch);
    slot.sound.setVolume(finalVol);
    slot.sound.play();
    ++sfxPlayCounts[typeIdx];
}

void AudioManager::updateRolling(const RollingSnapshot& snapshot, float deltaTime) {
    if (!initialized || !rollingAvailable || deltaTime <= 0.0f) {
        return;
    }
    if (rollingPaused) {
        return;
    }

    const float dt = std::min(deltaTime, 0.05f);

    // Hysteresis sederhana agar bola di dekat ambang berhenti tidak hidup-mati berulang kali.
    if (rollingActiveDemand) {
        if (snapshot.movingBallCount <= 0 || snapshot.maxSpeed < 10.0f) {
            rollingActiveDemand = false;
        }
    } else {
        if (snapshot.movingBallCount > 0 && snapshot.maxSpeed >= 16.0f) {
            rollingActiveDemand = true;
        }
    }

    float targetPrimary = 0.0f;
    float targetSecondary = 0.0f;
    float targetPitch = 0.94f;
    float targetPrimaryPan = rollingVoices[0].smoothedPan;
    float targetSecondaryPan = rollingVoices[1].smoothedPan;

    if (rollingActiveDemand && sfxVolume > 0.0f) {
        const float speedNorm = clamp01((snapshot.rmsSpeed - 12.0f) / 1100.0f);
        const float extraBalls = static_cast<float>(std::max(0, snapshot.movingBallCount - 1));
        const float multiBallBoost = std::min(1.42f, 1.0f + 0.14f * std::sqrt(extraBalls));
        targetPrimary = std::min(1.35f, (0.14f + 0.86f * std::pow(speedNorm, 0.80f)) * multiBallBoost);
        targetPitch = 0.88f + 0.24f * speedNorm;
        targetPrimaryPan = computeTablePan(snapshot.primaryPosX);

        if (snapshot.movingBallCount >= 2 && snapshot.spreadRatio > 0.10f) {
            targetSecondary = targetPrimary * 0.45f * clamp01(snapshot.spreadRatio);
            targetSecondaryPan = computeTablePan(snapshot.secondaryPosX);
        }
    }

    const float targets[ROLLING_VOICE_COUNT] = {targetPrimary, targetSecondary};
    const float pans[ROLLING_VOICE_COUNT] = {targetPrimaryPan, targetSecondaryPan};
    const float pitches[ROLLING_VOICE_COUNT] = {targetPitch, targetPitch * 0.97f};

    for (std::size_t i = 0; i < ROLLING_VOICE_COUNT; ++i) {
        RollingVoice& voice = rollingVoices[i];
        const float target = targets[i];
        const float tau = (target > voice.smoothedGain)
                              ? 0.050f
                              : (snapshot.movingBallCount == 0 ? 0.035f : 0.085f);
        const float alpha = 1.0f - std::exp(-dt / tau);
        voice.smoothedGain += (target - voice.smoothedGain) * alpha;

        const float panAlpha = 1.0f - std::exp(-dt / 0.045f);
        voice.smoothedPan += (pans[i] - voice.smoothedPan) * panAlpha;
        voice.smoothedPitch += (pitches[i] - voice.smoothedPitch) * panAlpha;

        const sf::Sound::Status st = voice.sound.getStatus();
        if (voice.smoothedGain > 0.010f && sfxVolume > 0.0f) {
            configureSpatialPosition(voice.sound, voice.smoothedPan, true);
            voice.sound.setPitch(voice.smoothedPitch);
            voice.sound.setVolume(clampVolume(sfxVolume * ROLLING_BASE_GAIN * voice.smoothedGain));
            if (st != sf::Sound::Playing) {
                if (st == sf::Sound::Stopped) {
                    voice.sound.setPlayingOffset(sf::seconds(voice.loopStartOffset));
                }
                voice.sound.play();
                ++rollingStartCount;
            }
        } else if (voice.smoothedGain < 0.004f || sfxVolume <= 0.0f) {
            voice.smoothedGain = (sfxVolume <= 0.0f) ? 0.0f : voice.smoothedGain;
            if (st != sf::Sound::Stopped) {
                voice.sound.stop();
            }
            voice.sound.setVolume(0.0f);
        } else {
            voice.sound.setVolume(clampVolume(sfxVolume * ROLLING_BASE_GAIN * voice.smoothedGain));
        }
    }
}

void AudioManager::setRollingPaused(bool paused) {
    if (!initialized || !rollingAvailable || rollingPaused == paused) {
        return;
    }
    rollingPaused = paused;
    for (std::size_t i = 0; i < ROLLING_VOICE_COUNT; ++i) {
        if (paused) {
            if (rollingVoices[i].sound.getStatus() == sf::Sound::Playing) {
                rollingVoices[i].sound.pause();
            }
        } else {
            if (rollingVoices[i].sound.getStatus() == sf::Sound::Paused && sfxVolume > 0.0f) {
                applyRollingVolumes();
                rollingVoices[i].sound.play();
            }
        }
    }
}

void AudioManager::stopRolling() {
    rollingPaused = false;
    rollingActiveDemand = false;
    for (std::size_t i = 0; i < ROLLING_VOICE_COUNT; ++i) {
        rollingVoices[i].smoothedGain = 0.0f;
        rollingVoices[i].smoothedPan = 0.0f;
        rollingVoices[i].smoothedPitch = 1.0f;
        if (rollingVoices[i].sound.getStatus() != sf::Sound::Stopped) {
            rollingVoices[i].sound.stop();
        }
        rollingVoices[i].sound.setVolume(0.0f);
    }
}

void AudioManager::clearPendingGameplaySfx() {
    pendingSfx.clear();
}

void AudioManager::update(float deltaTime) {
    if (!initialized || deltaTime <= 0.0f) {
        return;
    }

    const float dt = std::min(deltaTime, 0.05f);
    elapsedClock += dt;

    if (!pendingSfx.empty()) {
        std::vector<ScheduledSfx> remaining;
        remaining.reserve(pendingSfx.size());
        for (std::size_t i = 0; i < pendingSfx.size(); ++i) {
            if (pendingSfx[i].triggerTime <= elapsedClock) {
                dispatchSfx(pendingSfx[i].type, pendingSfx[i].intensity, pendingSfx[i].tablePosX);
            } else {
                remaining.push_back(pendingSfx[i]);
            }
        }
        pendingSfx.swap(remaining);
    }

    // Selesaikan fade-out rolling dengan halus jika simulasi sudah berhenti (misal bola terakhir masuk/berhenti).
    if (rollingAvailable && !rollingPaused && !rollingActiveDemand) {
        const float fadeAlpha = 1.0f - std::exp(-dt / 0.035f);
        for (std::size_t i = 0; i < ROLLING_VOICE_COUNT; ++i) {
            RollingVoice& voice = rollingVoices[i];
            if (voice.sound.getStatus() != sf::Sound::Stopped || voice.smoothedGain > 0.0f) {
                voice.smoothedGain *= (1.0f - fadeAlpha);
                if (voice.smoothedGain < 0.004f || sfxVolume <= 0.0f) {
                    voice.smoothedGain = 0.0f;
                    if (voice.sound.getStatus() != sf::Sound::Stopped) {
                        voice.sound.stop();
                    }
                    voice.sound.setVolume(0.0f);
                } else {
                    voice.sound.setVolume(clampVolume(sfxVolume * ROLLING_BASE_GAIN * voice.smoothedGain));
                }
            }
        }
    }

    if (fadeState == FadeState::FADING_OUT) {
        fadeFactor -= dt / FADE_OUT_DURATION;
        if (fadeFactor <= 0.0f) {
            fadeFactor = 0.0f;
            music.stop();
            activeTrack = MusicTrack::NONE;

            if (targetTrack != MusicTrack::NONE && openAndStartTrack(targetTrack, 0.0f)) {
                fadeState = FadeState::FADING_IN;
            } else {
                fadeState = FadeState::IDLE;
            }
        } else {
            applyMusicGain();
        }
    } else if (fadeState == FadeState::FADING_IN) {
        fadeFactor += dt / FADE_IN_DURATION;
        if (fadeFactor >= 1.0f) {
            fadeFactor = 1.0f;
            fadeState = FadeState::IDLE;
        }
        applyMusicGain();
    }
}

void AudioManager::applySettings(const AppSettings& settings) {
    setMusicVolume(settings.musicVolume);
    setSfxVolume(settings.sfxVolume);
}

void AudioManager::shutdown() {
    music.stop();
    activeTrack = MusicTrack::NONE;
    targetTrack = MusicTrack::NONE;
    fadeState = FadeState::IDLE;
    fadeFactor = 0.0f;
    pendingSfx.clear();
    stopRolling();

    for (std::size_t i = 0; i < ROLLING_VOICE_COUNT; ++i) {
        rollingVoices[i].sound.stop();
        rollingVoices[i].sound.resetBuffer();
    }
    for (std::size_t i = 0; i < SOUND_POOL_SIZE; ++i) {
        soundPool[i].sound.stop();
        soundPool[i].sound.resetBuffer();
    }
    for (std::size_t i = 0; i < SOUND_TYPE_COUNT; ++i) {
        sfxBuffers[i].clear();
    }
    softCueBuffers.clear();
    softBallBuffers.clear();
    softPocketBuffers.clear();
    rollingAvailable = false;
    musicAvailable = false;
    sfxAvailable = false;
    initialized = false;
}

float AudioManager::getMusicVolume() const {
    return musicVolume;
}

float AudioManager::getSfxVolume() const {
    return sfxVolume;
}

float AudioManager::getEffectiveMusicVolume() const {
    if (activeTrack == MusicTrack::NONE) {
        return 0.0f;
    }
    return music.getVolume();
}

float AudioManager::getMusicOffsetSeconds() const {
    if (activeTrack == MusicTrack::NONE) {
        return 0.0f;
    }
    return music.getPlayingOffset().asSeconds();
}

bool AudioManager::hasAudioAssets() const {
    return musicAvailable || sfxAvailable;
}

bool AudioManager::isMusicPlaying() const {
    return activeTrack != MusicTrack::NONE && music.getStatus() == sf::SoundSource::Playing;
}

AudioManager::MusicTrack AudioManager::getActiveTrack() const {
    return activeTrack;
}

AudioManager::MusicTrack AudioManager::getTargetTrack() const {
    return targetTrack;
}

std::size_t AudioManager::getActiveSfxCount() const {
    std::size_t count = 0;
    for (std::size_t i = 0; i < SOUND_POOL_SIZE; ++i) {
        if (soundPool[i].sound.getStatus() == sf::Sound::Playing) {
            ++count;
        }
    }
    return count;
}

std::size_t AudioManager::getSfxPlayCount(SoundType sound) const {
    return sfxPlayCounts[toIndex(sound)];
}

bool AudioManager::isRollingActive() const {
    for (std::size_t i = 0; i < ROLLING_VOICE_COUNT; ++i) {
        if (rollingVoices[i].sound.getStatus() == sf::Sound::Playing) {
            return true;
        }
    }
    return false;
}

bool AudioManager::isRollingPaused() const {
    return rollingPaused;
}

float AudioManager::getRollingEffectiveVolume() const {
    float maxVol = 0.0f;
    for (std::size_t i = 0; i < ROLLING_VOICE_COUNT; ++i) {
        if (rollingVoices[i].sound.getStatus() == sf::Sound::Playing) {
            maxVol = std::max(maxVol, rollingVoices[i].sound.getVolume());
        }
    }
    return maxVol;
}

float AudioManager::getRollingPan() const {
    return rollingVoices[0].smoothedPan;
}

std::size_t AudioManager::getRollingStartCount() const {
    return rollingStartCount;
}

std::size_t AudioManager::getPendingSfxCount() const {
    return pendingSfx.size();
}

std::size_t AudioManager::getVoiceStealCount() const {
    return voiceStealCount;
}

float AudioManager::getLastPlayedPan() const {
    return lastPlayedPan;
}

void AudioManager::resetDiagnostics() {
    sfxPlayCounts.fill(0);
    rollingStartCount = 0;
    voiceStealCount = 0;
}
