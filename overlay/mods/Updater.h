#pragma once
// Checks GitHub for a newer release and downloads it when asked; see update/Client.h for how it is installed.

#include <atomic>
#include <cstdint>
#include <functional>
#include <mutex>
#include <string>
#include <thread>

#include "mods/Mod.h"
#include "update/Client.h"

namespace overlay {

class Updater : public Mod {
public:
    explicit Updater(std::wstring gameDirectory);
    ~Updater() override;
    const char* SettingsKey() const override { return "TekkenOverlay::Updater"; }
    void Load(const YAML::Node& section) override;
    void Save(YAML::Node section) const override;
    void Start(); // after Load
    void DrawSettings() override;
    void DrawNotice(bool menuVisible); // every frame

    void PreviewAvailable(const std::string& version); // for tests/ui_preview.cpp

private:
    enum class State { Idle, Checking, UpToDate, NoUpdateInfo, Available, Downloading, Ready, Failed };

    void Launch(std::function<void()> job); // with m_mutex held, the previous job finished
    void CheckJob(bool automatic);
    void DownloadJob();
    void Notify(std::string text); // with m_mutex held

    update::Client m_client;
    bool m_checkAtStartup = true;
    std::mutex m_mutex;
    State m_state = State::Idle;
    update::Manifest m_release;
    std::string m_error;
    std::string m_failedVersion;
    std::string m_notice;
    uint64_t m_noticeShownAt = 0;
    std::atomic<uint64_t> m_done { 0 };
    std::atomic<uint64_t> m_total { 0 };
    std::atomic<bool> m_cancel { false };
    std::thread m_worker;
};

} // namespace overlay
