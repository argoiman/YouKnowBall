/*
Program: YouKnowBall
Deskripsi: Implementasi pembacaan dan penyimpanan AppSettings serta MatchRecord dalam format TXT lokal
Penulis: Kelompok 9 - DPBO
*/

#include "StorageManager.hpp"
#include <algorithm>
#include <cerrno>
#include <cmath>
#include <cstdio>
#include <fstream>
#include <iomanip>
#include <sstream>

#ifdef _WIN32
#include <direct.h>
#include <sys/stat.h>
#else
#include <sys/stat.h>
#include <sys/types.h>
#endif

namespace {

bool fileExists(const std::string& path) {
    struct stat info {};
    return stat(path.c_str(), &info) == 0 && (info.st_mode & S_IFREG) != 0;
}

bool ensureParentDirectory(const std::string& filePath) {
    const std::size_t slash = filePath.find_last_of("/\\");
    if (slash == std::string::npos) {
        return true;
    }
    const std::string dir = filePath.substr(0, slash);
    if (dir.empty()) {
        return true;
    }

    std::string current;
    for (std::size_t i = 0; i < dir.size(); ++i) {
        const char ch = dir[i];
        current.push_back(ch);
        if (ch == '/' || ch == '\\' || i + 1 == dir.size()) {
            if (current.size() == 2 && current[1] == ':') continue;
            if (current.size() == 3 && current[1] == ':' && (current[2] == '\\' || current[2] == '/')) continue;
#ifdef _WIN32
            const int rc = _mkdir(current.c_str());
#else
            const int rc = mkdir(current.c_str(), 0755);
#endif
            if (rc != 0 && errno != EEXIST) {
                struct stat st {};
                if (stat(current.c_str(), &st) != 0 || !(st.st_mode & S_IFDIR)) {
                    return false;
                }
            }
        }
    }
    return true;
}

std::string trim(const std::string& s) {
    std::size_t start = 0;
    while (start < s.size() && (s[start] == ' ' || s[start] == '\t' || s[start] == '\r' || s[start] == '\n')) {
        ++start;
    }
    std::size_t end = s.size();
    while (end > start && (s[end - 1] == ' ' || s[end - 1] == '\t' || s[end - 1] == '\r' || s[end - 1] == '\n')) {
        --end;
    }
    return s.substr(start, end - start);
}

std::string escapeField(const std::string& raw) {
    std::string out;
    out.reserve(raw.size());
    for (char c : raw) {
        if (c == '\\') out += "\\\\";
        else if (c == '|') out += "\\p";
        else if (c == '\n') out += "\\n";
        else if (c == '\r') continue;
        else out.push_back(c);
    }
    return out;
}

std::string unescapeField(const std::string& escaped) {
    std::string out;
    out.reserve(escaped.size());
    for (std::size_t i = 0; i < escaped.size(); ++i) {
        if (escaped[i] == '\\' && i + 1 < escaped.size()) {
            const char next = escaped[++i];
            if (next == 'p') out.push_back('|');
            else if (next == 'n') out.push_back(' ');
            else out.push_back(next);
        } else {
            out.push_back(escaped[i]);
        }
    }
    return out;
}

std::vector<std::string> splitPipeLine(const std::string& line) {
    std::vector<std::string> parts;
    std::string current;
    for (std::size_t i = 0; i < line.size(); ++i) {
        if (line[i] == '|') {
            parts.push_back(unescapeField(current));
            current.clear();
        } else {
            current.push_back(line[i]);
        }
    }
    parts.push_back(unescapeField(current));
    return parts;
}

bool parseIntStrict(const std::string& s, int& out) {
    if (s.empty()) return false;
    std::istringstream iss(s);
    int v = 0;
    char extra = 0;
    if (!(iss >> v) || (iss >> extra)) return false;
    out = v;
    return true;
}

bool parseFloatStrict(const std::string& s, float& out) {
    if (s.empty()) return false;
    std::istringstream iss(s);
    float v = 0.0f;
    char extra = 0;
    if (!(iss >> v) || (iss >> extra) || !std::isfinite(v)) return false;
    out = v;
    return true;
}

AppSettings sanitizeSettings(AppSettings s) {
    s.musicVolume = std::max(0.0f, std::min(100.0f, s.musicVolume));
    s.sfxVolume = std::max(0.0f, std::min(100.0f, s.sfxVolume));
    s.mouseSensitivity = std::max(0.2f, std::min(2.5f, s.mouseSensitivity));
    if (s.windowSize.x < 640 || s.windowSize.x > 7680 || s.windowSize.y < 360 || s.windowSize.y > 4320) {
        s.windowSize = sf::Vector2u(1280, 720);
    }
    return s;
}

} // namespace

StorageManager::StorageManager(const std::string& settingsPath, const std::string& historyPath)
    : settingsFilePath(settingsPath),
      historyFilePath(historyPath),
      lastHistoryReadFailed(false) {
}

void StorageManager::setFilePaths(const std::string& settingsPath, const std::string& historyPath) {
    settingsFilePath = settingsPath;
    historyFilePath = historyPath;
}

const std::string& StorageManager::getSettingsFilePath() const {
    return settingsFilePath;
}

const std::string& StorageManager::getHistoryFilePath() const {
    return historyFilePath;
}

bool StorageManager::loadSettings(AppSettings& settings) {
    settings = AppSettings();
    lastErrorMessage.clear();

    if (!fileExists(settingsFilePath)) {
        cachedSettings = settings;
        return false;
    }

    std::ifstream in(settingsFilePath.c_str());
    if (!in.is_open()) {
        lastErrorMessage = "File pengaturan tidak dapat dibuka.";
        cachedSettings = settings;
        return false;
    }

    AppSettings parsed;
    int validKeys = 0;
    int malformedLines = 0;
    std::string line;
    while (std::getline(in, line)) {
        const std::string cleaned = trim(line);
        if (cleaned.empty() || cleaned[0] == '#') continue;
        const std::size_t eq = cleaned.find('=');
        if (eq == std::string::npos) {
            ++malformedLines;
            continue;
        }
        const std::string key = trim(cleaned.substr(0, eq));
        const std::string val = trim(cleaned.substr(eq + 1));

        float fVal = 0.0f;
        int iVal = 0;
        if (key == "musicVolume" && parseFloatStrict(val, fVal)) {
            parsed.musicVolume = fVal;
            ++validKeys;
        } else if (key == "sfxVolume" && parseFloatStrict(val, fVal)) {
            parsed.sfxVolume = fVal;
            ++validKeys;
        } else if (key == "mouseSensitivity" && parseFloatStrict(val, fVal)) {
            parsed.mouseSensitivity = fVal;
            ++validKeys;
        } else if (key == "displayMode") {
            if (val == "FULLSCREEN" || val == "1") {
                parsed.displayMode = DisplayMode::FULLSCREEN;
                ++validKeys;
            } else if (val == "WINDOWED" || val == "0") {
                parsed.displayMode = DisplayMode::WINDOWED;
                ++validKeys;
            } else {
                ++malformedLines;
            }
        } else if (key == "windowWidth" && parseIntStrict(val, iVal) && iVal >= 640) {
            parsed.windowSize.x = static_cast<unsigned int>(iVal);
            ++validKeys;
        } else if (key == "windowHeight" && parseIntStrict(val, iVal) && iVal >= 360) {
            parsed.windowSize.y = static_cast<unsigned int>(iVal);
            ++validKeys;
        } else {
            ++malformedLines;
        }
    }

    if (validKeys == 0 || malformedLines > 0) {
        if (validKeys == 0) {
            lastErrorMessage = "Format file pengaturan tidak valid; memakai nilai default.";
            settings = AppSettings();
            cachedSettings = settings;
            return false;
        }
    }

    settings = sanitizeSettings(parsed);
    cachedSettings = settings;
    return true;
}

bool StorageManager::saveSettings(const AppSettings& settings) {
    lastErrorMessage.clear();
    const AppSettings clean = sanitizeSettings(settings);
    if (!ensureParentDirectory(settingsFilePath)) {
        lastErrorMessage = "Folder penyimpanan pengaturan tidak dapat dibuat.";
        return false;
    }

    std::ofstream out(settingsFilePath.c_str(), std::ios::trunc);
    if (!out.is_open()) {
        lastErrorMessage = "Gagal membuka file pengaturan untuk ditulis.";
        return false;
    }

    out << "# YouKnowBall AppSettings v1\n";
    out << "musicVolume=" << std::fixed << std::setprecision(1) << clean.musicVolume << "\n";
    out << "sfxVolume=" << std::fixed << std::setprecision(1) << clean.sfxVolume << "\n";
    out << "mouseSensitivity=" << std::fixed << std::setprecision(2) << clean.mouseSensitivity << "\n";
    out << "displayMode=" << (clean.displayMode == DisplayMode::FULLSCREEN ? "FULLSCREEN" : "WINDOWED") << "\n";
    out << "windowWidth=" << clean.windowSize.x << "\n";
    out << "windowHeight=" << clean.windowSize.y << "\n";
    out.flush();
    if (!out.good()) {
        lastErrorMessage = "Gagal menulis data pengaturan ke disk.";
        return false;
    }

    cachedSettings = clean;
    return true;
}

bool StorageManager::saveMatchRecord(const MatchRecord& record) {
    lastErrorMessage.clear();
    if (!ensureParentDirectory(historyFilePath)) {
        lastErrorMessage = "Folder penyimpanan riwayat tidak dapat dibuat.";
        return false;
    }

    const std::vector<MatchRecord> existing = loadMatchHistory();
    if (lastHistoryReadFailed) {
        lastErrorMessage = "File riwayat rusak sehingga catatan baru tidak ditulis.";
        return false;
    }

    // Prevent duplicate records with the same matchId.
    for (const auto& item : existing) {
        if (record.matchId > 0 && item.matchId == record.matchId) {
            return true;
        }
    }

    int assignedId = record.matchId;
    if (assignedId <= 0) {
        assignedId = 1;
        for (const auto& item : existing) {
            if (item.matchId >= assignedId) {
                assignedId = item.matchId + 1;
            }
        }
    }

    const bool writeHeader = !fileExists(historyFilePath) || existing.empty();
    std::ofstream out(historyFilePath.c_str(), writeHeader ? std::ios::trunc : std::ios::app);
    if (!out.is_open()) {
        lastErrorMessage = "Gagal membuka file riwayat untuk menyimpan pertandingan.";
        return false;
    }

    if (writeHeader) {
        out << "# YouKnowBall MatchHistory v1\n";
    }

    out << assignedId << '|'
        << escapeField(record.dateTime) << '|'
        << (record.gameType == GameType::EIGHT_BALL ? "8BALL" : "9BALL") << '|'
        << (record.opponentType == OpponentType::BOT ? "BOT" : "LOCAL") << '|'
        << escapeField(record.playerNames[0]) << '|'
        << escapeField(record.playerNames[1]) << '|'
        << escapeField(record.winnerName) << '|'
        << escapeField(record.winReason) << '|'
        << record.pocketedCounts[0] << '|'
        << record.pocketedCounts[1] << '|'
        << record.foulCounts[0] << '|'
        << record.foulCounts[1] << '|'
        << record.shotCounts[0] << '|'
        << record.shotCounts[1] << '|'
        << std::fixed << std::setprecision(1) << record.activeDurationSeconds << '|'
        << record.timeLimitSeconds << '\n';

    out.flush();
    if (!out.good()) {
        lastErrorMessage = "Gagal menulis catatan pertandingan ke file riwayat.";
        return false;
    }

    MatchRecord stored = record;
    stored.matchId = assignedId;
    historyRecords.push_back(stored);
    return true;
}

std::vector<MatchRecord> StorageManager::loadMatchHistory() const {
    historyRecords.clear();
    lastHistoryReadFailed = false;
    lastErrorMessage.clear();

    if (!fileExists(historyFilePath)) {
        return historyRecords;
    }

    std::ifstream in(historyFilePath.c_str());
    if (!in.is_open()) {
        lastHistoryReadFailed = true;
        lastErrorMessage = "File riwayat pertandingan tidak dapat dibuka.";
        return historyRecords;
    }

    std::string line;
    int badLines = 0;
    int nonEmptyLines = 0;
    while (std::getline(in, line)) {
        const std::string cleaned = trim(line);
        if (cleaned.empty() || cleaned[0] == '#') continue;
        ++nonEmptyLines;

        const std::vector<std::string> fields = splitPipeLine(cleaned);
        if (fields.size() != 16) {
            ++badLines;
            continue;
        }

        MatchRecord rec;
        int id = 0, p0 = 0, p1 = 0, f0 = 0, f1 = 0, s0 = 0, s1 = 0, tLim = 0;
        float dur = 0.0f;
        const bool modeOk = (fields[2] == "8BALL" || fields[2] == "9BALL");
        const bool oppOk = (fields[3] == "LOCAL" || fields[3] == "BOT");
        if (!modeOk || !oppOk ||
            !parseIntStrict(fields[0], id) ||
            !parseIntStrict(fields[8], p0) || !parseIntStrict(fields[9], p1) ||
            !parseIntStrict(fields[10], f0) || !parseIntStrict(fields[11], f1) ||
            !parseIntStrict(fields[12], s0) || !parseIntStrict(fields[13], s1) ||
            !parseFloatStrict(fields[14], dur) || !parseIntStrict(fields[15], tLim) ||
            id <= 0 || dur < 0.0f || tLim < 0) {
            ++badLines;
            continue;
        }

        rec.matchId = id;
        rec.dateTime = fields[1];
        rec.gameType = (fields[2] == "8BALL") ? GameType::EIGHT_BALL : GameType::NINE_BALL;
        rec.opponentType = (fields[3] == "BOT") ? OpponentType::BOT : OpponentType::LOCAL_PLAYER;
        rec.playerNames[0] = fields[4];
        rec.playerNames[1] = fields[5];
        rec.winnerName = fields[6];
        rec.winReason = fields[7];
        rec.pocketedCounts = {{p0, p1}};
        rec.foulCounts = {{f0, f1}};
        rec.shotCounts = {{s0, s1}};
        rec.activeDurationSeconds = dur;
        rec.timeLimitSeconds = tLim;
        historyRecords.push_back(rec);
    }

    if (in.bad() || (nonEmptyLines > 0 && badLines > 0 && historyRecords.empty())) {
        lastHistoryReadFailed = true;
        lastErrorMessage = "Format data riwayat pertandingan rusak atau tidak dikenali.";
        historyRecords.clear();
        return historyRecords;
    }

    // Show most recent match first.
    std::reverse(historyRecords.begin(), historyRecords.end());
    return historyRecords;
}

bool StorageManager::didLastHistoryReadFail() const {
    return lastHistoryReadFailed;
}

const std::string& StorageManager::getLastErrorMessage() const {
    return lastErrorMessage;
}

int StorageManager::nextMatchId() const {
    const std::vector<MatchRecord> existing = loadMatchHistory();
    int maxId = 0;
    for (const auto& rec : existing) {
        if (rec.matchId > maxId) maxId = rec.matchId;
    }
    return maxId + 1;
}
