#ifndef STORAGE_MANAGER_HPP
#define STORAGE_MANAGER_HPP

/*
Program: YouKnowBall
Deskripsi: Definisi kelas StorageManager untuk membaca dan menyimpan pengaturan serta riwayat pertandingan lokal (TXT)
Penulis: Kelompok 9 - DPBO
*/

#include <string>
#include <vector>
#include "GameStructs.hpp"

class StorageManager {
private:
    std::string settingsFilePath;
    std::string historyFilePath;
    AppSettings cachedSettings;
    mutable std::vector<MatchRecord> historyRecords;
    mutable bool lastHistoryReadFailed;
    mutable std::string lastErrorMessage;

public:
    explicit StorageManager(const std::string& settingsPath = "data/settings.txt",
                            const std::string& historyPath = "data/history.txt");

    void setFilePaths(const std::string& settingsPath, const std::string& historyPath);
    const std::string& getSettingsFilePath() const;
    const std::string& getHistoryFilePath() const;

    // Kontrak baseline README v04
    bool loadSettings(AppSettings& settings);
    bool saveSettings(const AppSettings& settings);
    bool saveMatchRecord(const MatchRecord& record);
    std::vector<MatchRecord> loadMatchHistory() const;

    bool didLastHistoryReadFail() const;
    const std::string& getLastErrorMessage() const;
    int nextMatchId() const;
};

#endif // STORAGE_MANAGER_HPP
