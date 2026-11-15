/*
Program: YouKnowBall
Deskripsi: Implementasi siklus hidup aplikasi, penanganan event window, dan loop utama
Penulis: Kelompok 9 - DPBO
*/

#include "GameApp.hpp"
#include "ScreenManager.hpp"
#include <iostream>

GameApp::GameApp()
    : running(false),
	humanController(&cue, &table){
}

GameApp::~GameApp() = default;

bool GameApp::initialize() {
    // Pengaturan display awal: Windowed 1280x720 rasio 16:9
    currentSettings.displayMode = DisplayMode::WINDOWED;
    currentSettings.windowSize = sf::Vector2u(1280, 720);

    sf::Uint32 style = sf::Style::Default;
    window.create(sf::VideoMode(currentSettings.windowSize.x, currentSettings.windowSize.y),
                  "YouKnowBall",
                  style);
    window.setFramerateLimit(60);

    // Siapkan meja dengan rack awal 8-Ball
    table.initialize(GameType::EIGHT_BALL);

    // Buat ScreenManager dengan constructor injection Table & Cue
    try {
        screenManager = std::unique_ptr<ScreenManager>(new ScreenManager(table, cue, humanController));
    } catch (const std::exception& e) {
        std::cerr << "GameApp::initialize gagal: " << e.what() << std::endl;
        return false;
    }

    // Terapkan pengaturan display dan letterbox viewport
    applyDisplaySettings(currentSettings);

    running = true;
    return true;
}

void GameApp::run() {
    frameClock.restart();

    while (running && window.isOpen()) {
        float deltaTime = frameClock.restart().asSeconds();
        processEvents();
        update(deltaTime);
        if (running && window.isOpen()) {
            render();
        }
    }

    shutdown();
}

void GameApp::processEvents() {
    sf::Event event;

    while (window.pollEvent(event)) {
        if (event.type == sf::Event::Closed) {
            running = false;
            window.close();
        }
        else if (event.type == sf::Event::Resized) {
            applyDisplaySettings(currentSettings);
        }
        else {
            if (screenManager) {
                sf::Vector2i pixelPosition(0, 0);

                // Mengambil posisi mouse saat bergerak
                if (event.type == sf::Event::MouseMoved) {
                    pixelPosition = sf::Vector2i(
                        event.mouseMove.x,
                        event.mouseMove.y
                    );
                }
                // Mengambil posisi mouse saat tombol ditekan atau dilepaskan
                else if (event.type == sf::Event::MouseButtonPressed ||
                         event.type == sf::Event::MouseButtonReleased) {
                    pixelPosition = sf::Vector2i(
                        event.mouseButton.x,
                        event.mouseButton.y
                    );
                }
                // Mengambil posisi mouse untuk event lainnya
                else {
                    pixelPosition = sf::Mouse::getPosition(window);
                }

                // Mengubah koordinat pixel menjadi koordinat logis game
                sf::Vector2f logicalMousePosition =
                    window.mapPixelToCoords(pixelPosition);

                // Meneruskan event dan posisi mouse ke ScreenManager
                screenManager->handleEvent(event, logicalMousePosition);
            }
        }
    }
}

void GameApp::update(float deltaTime) {
    if (screenManager) {
        screenManager->update(deltaTime);
    }
}

void GameApp::render() {
    // Bersihkan layar dengan latar gelap Modern Pool Club
    window.clear(sf::Color(16, 25, 21));

    if (screenManager) {
        screenManager->render(window);
    }

    window.display();
}

void GameApp::applyDisplaySettings(const AppSettings& settings) {
    currentSettings = settings;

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

void GameApp::shutdown() {
    running = false;
    if (window.isOpen()) {
        window.close();
    }
}
