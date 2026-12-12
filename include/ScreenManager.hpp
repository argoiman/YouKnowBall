#ifndef SCREEN_MANAGER_HPP
#define SCREEN_MANAGER_HPP

/*
Program: YouKnowBall
Deskripsi: Definisi kelas ScreenManager untuk mengelola navigasi layar, modal, dan tampilan antarmuka
Penulis: Kelompok 9 - DPBO
*/

#include <array>
#include <functional>
#include <string>
#include <vector>
#include <SFML/Graphics.hpp>
#include "GameTypes.hpp"
#include "GameStructs.hpp"
#include "MatchSession.hpp"

class StorageManager;
class AudioManager;

class ScreenManager {
public:
    using ApplySettingsCallback = std::function<bool(const AppSettings&, std::string&)>;
    using ExitCallback = std::function<void()>;

private:
    enum class PauseModal {
        NONE,
        CONFIRM_RESTART,
        CONFIRM_MAIN_MENU
    };

    MatchSession& matchSession;
    StorageManager* storageManager;
    AudioManager* audioManager;
    const AppSettings* activeSettings;
    ApplySettingsCallback onApplySettings;
    ExitCallback onRequestExit;

    ScreenType currentScreen;
    ScreenType previousScreen;
    ScreenType settingsReturnScreen;
    PauseModal pauseModal;
    sf::Vector2i mousePosition;
    sf::FloatRect currentViewport;

    std::array<sf::Texture, 16> ballTextures;
    sf::Texture cornerCavityTexture;
    sf::Texture cornerRimTexture;
    sf::Texture sideCavityTexture;
    sf::Texture sideRimTexture;
    sf::Texture diamondSeparatorTexture;
    sf::Font fontBold;
    sf::Font fontRegular;
    bool fontsLoaded;

    struct PocketAnimation {
        PocketEntry entry;
        float elapsed;
    };
    std::vector<PocketAnimation> pocketAnimations;

    // State Match Setup
    MatchConfig setupConfig;
    std::array<sf::String, 2> setupNames;
    Table previewTable;
    sf::String setupError;
    int focusedControl = 0;
    int pressedControl = -1;

    // State Match History & Detail
    std::vector<MatchRecord> historyEntries;
    bool historyReadFailed = false;
    std::string historyErrorText;
    int historyScrollOffset = 0;
    int historySelectedIndex = -1;
    int historyDetailIndex = -1;

    // State App Settings (draft terpisah sampai Simpan ditekan)
    AppSettings settingsDraft;
    int activeSettingsSlider = -1;
    std::string settingsStatusMessage;
    bool settingsStatusIsError = false;

    // State How to Play (0=Kontrol, 1=8-Ball, 2=9-Ball)
    int helpTabIndex = 0;

    // Guard agar klik yang menutup modal tidak bocor ke layar di belakangnya
    bool swallowNextMouseRelease = false;

    void beginSetup(GameType mode);
    void refreshHistoryData();
    void openSettingsFrom(ScreenType origin);
    void openPauseMenu();
    void resumeFromPause();
    void syncMusicForScreen() const;

    void handleMainMenuEvent(const sf::Event& event, sf::Vector2f mouse, bool inBounds);
    void handleSetupEvent(const sf::Event& event, sf::Vector2f mouse, bool inBounds);
    void handleGameEvent(const sf::Event& event, sf::Vector2f mouse, bool inBounds);
    void handlePauseEvent(const sf::Event& event, sf::Vector2f mouse, bool inBounds);
    void handleResultEvent(const sf::Event& event, sf::Vector2f mouse, bool inBounds);
    void handleHistoryEvent(const sf::Event& event, sf::Vector2f mouse, bool inBounds);
    void handleSettingsEvent(const sf::Event& event, sf::Vector2f mouse, bool inBounds);
    void handleHowToPlayEvent(const sf::Event& event, sf::Vector2f mouse, bool inBounds);
    void handleExitConfirmEvent(const sf::Event& event, sf::Vector2f mouse, bool inBounds);

    void activateSetupControl(int control);
    void updateSettingsSliderFromMouse(int sliderIndex, float mouseX);

    void drawMainMenu(sf::RenderTarget& target);
    void drawSetup(sf::RenderTarget& target);
    void drawGameplayScene(sf::RenderTarget& target, bool interactiveOverlays);
    void drawPauseOverlay(sf::RenderTarget& target);
    void drawResultOverlay(sf::RenderTarget& target);
    void drawHistory(sf::RenderTarget& target);
    void drawHistoryDetail(sf::RenderTarget& target);
    void drawSettings(sf::RenderTarget& target);
    void drawHowToPlay(sf::RenderTarget& target);
    void drawExitConfirmOverlay(sf::RenderTarget& target);

#ifdef YKB_DEBUG
    bool debugOverlay = false;
    bool debugScenarioModalOpen = false;
    int debugSelectedScenario = 0;
    int debugPressedControl = -1;
    bool handleDebugKey(sf::Keyboard::Key key);
    void handleDebugScenarioEvent(const sf::Event& event, sf::Vector2f mouse, bool inBounds);
    void drawDebugOverlay(sf::RenderTarget& target) const;
    void drawDebugScenarioModal(sf::RenderTarget& target) const;
#endif

public:
    explicit ScreenManager(MatchSession& session);

    void configureServices(StorageManager* storage,
                           AudioManager* audio,
                           const AppSettings* settings,
                           ApplySettingsCallback applySettingsCb,
                           ExitCallback exitCb);

    // Baseline methods sesuai spesifikasi v04 README
    void setScreen(ScreenType screen);
    ScreenType getCurrentScreen() const;
    void handleEvent(const sf::Event& event, const sf::Vector2f& logicalMousePosition);
    void update(float deltaTime);
    void render(sf::RenderTarget& target);
    void setViewport(const sf::FloatRect& viewport);
    void openMatchSetup();
    void openSettings();
    void openHistory();
    void openHowToPlay();
};

#endif // SCREEN_MANAGER_HPP
