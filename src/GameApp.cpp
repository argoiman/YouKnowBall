/*
Program: YouKnowBall
Deskripsi: Implementasi siklus hidup aplikasi, penanganan event window, pemetaan koordinat 16:9, dan koordinasi layanan
Penulis: Kelompok 9 - DPBO
*/

#include "GameApp.hpp"
#include "ScreenManager.hpp"
#include <algorithm>
#include <iostream>

GameApp::GameApp()
    : running(false),
      activeDisplayMode(DisplayMode::WINDOWED),
      lastWindowedSize(1280, 720)
#ifdef YKB_DEBUG
      , debugQaDataDir("data_qa"),
      debugHasFixedSeed(false),
      debugFixedSeed(202601u)
#endif
{
}

GameApp::~GameApp() = default;

void GameApp::createWindowForMode(DisplayMode mode, sf::Vector2u windowedSize) {
#ifdef YKB_DEBUG
    const char* windowTitle = "YouKnowBall [DEBUG QA]";
#else
    const char* windowTitle = "YouKnowBall";
#endif
    if (mode == DisplayMode::FULLSCREEN) {
        sf::VideoMode desktop = sf::VideoMode::getDesktopMode();
        if (desktop.width < 640 || desktop.height < 360) {
            desktop = sf::VideoMode(1280, 720);
        }
        window.create(desktop, windowTitle, sf::Style::Fullscreen);
        activeDisplayMode = DisplayMode::FULLSCREEN;
    } else {
        const unsigned int w = std::max(640u, windowedSize.x);
        const unsigned int h = std::max(360u, windowedSize.y);
        window.create(sf::VideoMode(w, h), windowTitle, sf::Style::Default);
        activeDisplayMode = DisplayMode::WINDOWED;
        lastWindowedSize = sf::Vector2u(w, h);
    }
    window.setFramerateLimit(60);
#ifdef YKB_DEBUG
    window.setKeyRepeatEnabled(false);
#endif
    updateViewportForCurrentWindow();
}

void GameApp::updateViewportForCurrentWindow() {
    sf::Vector2u sz = window.getSize();
    float w = static_cast<float>(sz.x);
    float h = static_cast<float>(sz.y);

    if (h <= 0.0f) {
        h = 1.0f;
    }

    const float targetRatio = 1280.0f / 720.0f;
    const float currentRatio = w / h;

    float viewX = 0.0f;
    float viewY = 0.0f;
    float viewWidth = 1.0f;
    float viewHeight = 1.0f;

    if (currentRatio > targetRatio) {
        viewWidth = targetRatio / currentRatio;
        viewX = (1.0f - viewWidth) * 0.5f;
    } else if (currentRatio < targetRatio) {
        viewHeight = currentRatio / targetRatio;
        viewY = (1.0f - viewHeight) * 0.5f;
    }

    sf::FloatRect letterboxViewport(viewX, viewY, viewWidth, viewHeight);
    sf::View view(sf::FloatRect(0.0f, 0.0f, 1280.0f, 720.0f));
    view.setViewport(letterboxViewport);
    window.setView(view);

    if (screenManager) {
        screenManager->setViewport(letterboxViewport);
    }
}

bool GameApp::initialize() {
#ifdef YKB_DEBUG
    const std::string qaDir = debugQaDataDir.empty() ? "data_qa" : debugQaDataDir;
    storageManager.setFilePaths(qaDir + "/settings.txt", qaDir + "/history.txt");
    if (debugHasFixedSeed) {
        matchSession.setFixedRackSeed(debugFixedSeed);
    }
    if (!debugDiagLogPath.empty()) {
        matchSession.setDebugDiagLogPath(debugDiagLogPath);
    }
#endif
    storageManager.loadSettings(currentSettings);
    lastWindowedSize = currentSettings.windowSize;
    audioManager.initialize();
    audioManager.applySettings(currentSettings);

    matchSession.setStorageManager(&storageManager);
    matchSession.setAudioManager(&audioManager);
    matchSession.setMouseSensitivity(currentSettings.mouseSensitivity);

    createWindowForMode(currentSettings.displayMode, lastWindowedSize);

    try {
        screenManager = std::unique_ptr<ScreenManager>(new ScreenManager(matchSession));
    } catch (const std::exception& e) {
        std::cerr << "GameApp::initialize gagal: " << e.what() << std::endl;
        return false;
    }

    screenManager->configureServices(
        &storageManager,
        &audioManager,
        &currentSettings,
        [this](const AppSettings& updated, std::string& errorOut) {
            return applyAndSaveSettings(updated, errorOut);
        },
        [this]() {
            shutdown();
        }
    );

    updateViewportForCurrentWindow();
    audioManager.setMusicContext(AudioManager::MusicTrack::MAIN_MENU);
    running = true;
    return true;
}

void GameApp::run() {
    frameClock.restart();

    while (running && window.isOpen()) {
        float deltaTime = frameClock.restart().asSeconds();
        if (deltaTime > 0.05f) {
            deltaTime = 0.05f;
        }

        processEvents();
        update(deltaTime);
        if (running && window.isOpen()) {
            render();
        }
    }

    shutdown();
}

sf::Vector2f GameApp::mapEventToLogicalCoords(const sf::Event& event) const {
    sf::Vector2i pixelPosition(0, 0);

    if (event.type == sf::Event::MouseMoved) {
        pixelPosition = sf::Vector2i(event.mouseMove.x, event.mouseMove.y);
    } else if (event.type == sf::Event::MouseButtonPressed ||
               event.type == sf::Event::MouseButtonReleased) {
        pixelPosition = sf::Vector2i(event.mouseButton.x, event.mouseButton.y);
    } else if (event.type == sf::Event::MouseWheelScrolled) {
        pixelPosition = sf::Vector2i(event.mouseWheelScroll.x, event.mouseWheelScroll.y);
    } else {
        pixelPosition = sf::Mouse::getPosition(window);
    }

    return window.mapPixelToCoords(pixelPosition);
}

void GameApp::processEvents() {
    sf::Event event;

    while (window.pollEvent(event)) {
        if (event.type == sf::Event::Closed) {
            // Menutup jendela tidak menyimpan pertandingan yang belum selesai.
            shutdown();
            return;
        } else if (event.type == sf::Event::Resized) {
            if (activeDisplayMode == DisplayMode::WINDOWED &&
                event.size.width >= 320 && event.size.height >= 180) {
                lastWindowedSize = sf::Vector2u(event.size.width, event.size.height);
                currentSettings.windowSize = lastWindowedSize;
            }
            updateViewportForCurrentWindow();
        } else if (screenManager) {
            sf::Vector2f logicalMousePosition = mapEventToLogicalCoords(event);
            screenManager->handleEvent(event, logicalMousePosition);
        }
    }
}

void GameApp::update(float deltaTime) {
    audioManager.update(deltaTime);
    if (screenManager) {
        screenManager->update(deltaTime);
    }
}

void GameApp::render() {
    window.clear(sf::Color(16, 25, 21));

    if (screenManager) {
        screenManager->render(window);
    }

    window.display();
}

void GameApp::applyDisplaySettings(const AppSettings& settings) {
    const DisplayMode previousMode = activeDisplayMode;
    if (previousMode == DisplayMode::WINDOWED && window.isOpen()) {
        const sf::Vector2u currentSz = window.getSize();
        if (currentSz.x >= 640 && currentSz.y >= 360) {
            lastWindowedSize = currentSz;
        }
    }

    currentSettings = settings;
    currentSettings.windowSize = lastWindowedSize;
    audioManager.applySettings(currentSettings);
    matchSession.setMouseSensitivity(currentSettings.mouseSensitivity);

    if (window.isOpen() && currentSettings.displayMode != previousMode) {
        createWindowForMode(currentSettings.displayMode, lastWindowedSize);
    } else if (window.isOpen()) {
        updateViewportForCurrentWindow();
    }
}

bool GameApp::applyAndSaveSettings(const AppSettings& settings, std::string& errorOut) {
    errorOut.clear();
    applyDisplaySettings(settings);
    if (!storageManager.saveSettings(currentSettings)) {
        errorOut = storageManager.getLastErrorMessage();
        return false;
    }
    return true;
}

void GameApp::shutdown() {
    running = false;
    audioManager.shutdown();
    if (window.isOpen()) {
        window.close();
    }
}

const AppSettings& GameApp::getCurrentSettings() const {
    return currentSettings;
}

StorageManager& GameApp::getStorageManager() {
    return storageManager;
}

AudioManager& GameApp::getAudioManager() {
    return audioManager;
}

#ifdef YKB_DEBUG
void GameApp::configureDebugQa(const std::string& qaDataDir,
                               bool useFixedSeed,
                               std::uint32_t fixedSeed,
                               const std::string& diagLogPath) {
    if (!qaDataDir.empty()) {
        debugQaDataDir = qaDataDir;
    }
    debugHasFixedSeed = useFixedSeed;
    debugFixedSeed = fixedSeed;
    debugDiagLogPath = diagLogPath;
}
#endif
