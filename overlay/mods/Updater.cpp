#include "mods/Updater.h"

#include <windows.h>

#include <imgui.h>
#include <objbase.h>
#include <shellapi.h>

#include "core/Log.h"
#include "core/SettingsFile.h"
#include "menu/Widgets.h"
#include "update/Http.h"
#include "update/PublicKey.h"

namespace overlay {

namespace {

constexpr uint64_t NoticeMilliseconds = 12000;

void OpenInBrowser(const std::string& url)
{
    std::thread([url] {
        CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED | COINIT_DISABLE_OLE1DDE);
        const std::wstring wide(url.begin(), url.end());
        ShellExecuteW(nullptr, L"open", wide.c_str(), nullptr, nullptr, SW_SHOWNORMAL);
        CoUninitialize();
    }).detach();
}

} // namespace

Updater::Updater(std::wstring gameDirectory)
    : m_client(std::move(gameDirectory), update::CurrentVersion(), update::ReleasesUrl, update::ReleaseKey,
               [this](const std::string& url, const update::Sink& sink, std::string& error) {
                   return update::HttpGet(url, sink, error, &m_cancel);
               })
{
}

Updater::~Updater()
{
    m_cancel = true;
    if (m_worker.joinable())
        m_worker.join();
}

void Updater::Load(const YAML::Node& section)
{
    m_checkAtStartup = Get(section, "CheckAtStartup", true);
}

void Updater::Save(YAML::Node section) const
{
    section["CheckAtStartup"] = m_checkAtStartup;
}

void Updater::Start()
{
    std::lock_guard lock(m_mutex);
    if (std::optional<std::string> failed = m_client.TakeFailedVersion()) {
        LOG_F(WARNING, "[update] version %s did not load and was rolled back", failed->c_str());
        m_failedVersion = *failed;
        Notify("The update to Tekken Overlay " + *failed + " could not be loaded, so the previous version was restored.");
    }
    if (std::optional<std::string> staged = m_client.StagedVersion()) {
        if (update::IsValidVersion(*staged) && update::CompareVersions(*staged, m_client.CurrentVersion()) > 0) {
            m_release.Version = *staged;
            m_state = State::Ready;
            return;
        }
        m_client.DiscardStaged(); // older than what is installed now
    }
    if (m_checkAtStartup) {
        m_state = State::Checking;
        Launch([this] { CheckJob(true); });
    }
}

void Updater::Launch(std::function<void()> job)
{
    if (m_worker.joinable())
        m_worker.join(); // it has set its final state and is returning
    m_cancel = false;
    m_worker = std::thread(std::move(job));
}

void Updater::Notify(std::string text)
{
    m_notice = std::move(text);
    m_noticeShownAt = 0;
}

void Updater::CheckJob(bool automatic)
{
    update::CheckResult result = m_client.Check();
    const std::optional<std::string> staged = m_client.StagedVersion();
    std::lock_guard lock(m_mutex);
    m_error.clear();
    switch (result.Kind) {
    case update::CheckResult::UpToDate:
        m_state = State::UpToDate;
        break;
    case update::CheckResult::NoUpdateInfo:
        m_state = State::NoUpdateInfo;
        break;
    case update::CheckResult::Failed:
        LOG_F(WARNING, "[update] check failed: %s", result.Error.c_str());
        m_state = State::Failed;
        m_error = "Couldn't check for updates: " + result.Error;
        break;
    case update::CheckResult::Available:
        LOG_F(INFO, "[update] version %s is available", result.Release.Version.c_str());
        m_release = std::move(result.Release);
        m_state = staged == m_release.Version ? State::Ready : State::Available;
        if (automatic && m_state == State::Available && m_release.Version != m_failedVersion)
            Notify("Tekken Overlay " + m_release.Version + " is available. Open the menu (F1) to update.");
        break;
    }
}

void Updater::DownloadJob()
{
    update::Manifest release;
    {
        std::lock_guard lock(m_mutex);
        release = m_release;
    }
    m_done = 0;
    m_total = 0;
    std::string error;
    const bool ok = m_client.Download(release, [this](uint64_t done, uint64_t total) {
        m_done = done;
        m_total = total;
        return !m_cancel;
    }, error);
    std::lock_guard lock(m_mutex);
    if (ok) {
        LOG_F(INFO, "[update] version %s downloaded; it is installed at the next game start", release.Version.c_str());
        m_state = State::Ready;
    } else if (m_cancel) {
        m_state = State::Available;
    } else {
        LOG_F(WARNING, "[update] download failed: %s", error.c_str());
        m_state = State::Failed;
        m_error = "Couldn't download the update: " + error;
    }
}

void Updater::DrawSettings()
{
    std::lock_guard lock(m_mutex);
    ImGui::Text("Installed version: %s", m_client.CurrentVersion().c_str());
    ImGui::Checkbox("Check for Updates When the Game Starts", &m_checkAtStartup);
    HelpMarker("Asks GitHub once per game start whether a newer version is out.\n"
               "Nothing is downloaded until you click Download and Install.");

    switch (m_state) {
    case State::Idle:
        break;
    case State::Checking:
        ImGui::TextUnformatted("Checking for updates...");
        break;
    case State::UpToDate:
        ImGui::TextUnformatted("You have the latest version.");
        break;
    case State::NoUpdateInfo:
        ImGui::TextWrapped("The latest release can't be installed automatically. Download it from the releases page.");
        if (ImGui::Button("Open Releases Page"))
            OpenInBrowser(update::ReleasesUrl);
        break;
    case State::Available:
        ImGui::Text("Version %s is available.", m_release.Version.c_str());
        if (m_release.Version == m_failedVersion)
            ImGui::TextWrapped("It could not be loaded last time, so installing it again may fail the same way.");
        if (ImGui::Button("Download and Install")) {
            m_state = State::Downloading;
            Launch([this] { DownloadJob(); });
        }
        ImGui::SameLine();
        if (ImGui::Button("Release Notes"))
            OpenInBrowser(m_client.ReleasePage(m_release.Tag));
        break;
    case State::Downloading: {
        const double done = static_cast<double>(m_done) / (1 << 20), total = static_cast<double>(m_total) / (1 << 20);
        char label[64];
        std::snprintf(label, sizeof label, "%.1f / %.1f MB", done, total);
        ImGui::ProgressBar(total > 0 ? static_cast<float>(done / total) : 0.0f, ImVec2(ImGui::GetFontSize() * 16, 0), label);
        ImGui::SameLine();
        if (ImGui::Button("Cancel"))
            m_cancel = true;
        break;
    }
    case State::Ready:
        ImGui::TextWrapped("Version %s is downloaded. Restart the game to finish updating.", m_release.Version.c_str());
        break;
    case State::Failed:
        ImGui::TextWrapped("%s", m_error.c_str());
        break;
    }
    if (!m_failedVersion.empty() && m_state != State::Available)
        ImGui::TextWrapped("The update to %s could not be loaded, so the previous version was restored.",
                           m_failedVersion.c_str());

    if (m_state != State::Checking && m_state != State::Downloading && m_state != State::Ready) {
        if (ImGui::Button("Check Now")) {
            m_state = State::Checking;
            Launch([this] { CheckJob(false); });
        }
    }
}

void Updater::DrawNotice(bool menuVisible)
{
    std::lock_guard lock(m_mutex);
    if (m_notice.empty())
        return;
    const uint64_t now = GetTickCount64();
    if (!m_noticeShownAt)
        m_noticeShownAt = now;
    if (menuVisible || now - m_noticeShownAt > NoticeMilliseconds) {
        m_notice.clear();
        return;
    }
    const ImGuiIO& io = ImGui::GetIO();
    ImGui::SetNextWindowPos(ImVec2(io.DisplaySize.x - ImGui::GetFontSize(), ImGui::GetFontSize()), ImGuiCond_Always,
                            ImVec2(1.0f, 0.0f));
    ImGui::SetNextWindowBgAlpha(0.85f);
    constexpr ImGuiWindowFlags flags = ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_AlwaysAutoResize
                                       | ImGuiWindowFlags_NoInputs | ImGuiWindowFlags_NoNav
                                       | ImGuiWindowFlags_NoFocusOnAppearing | ImGuiWindowFlags_NoSavedSettings;
    if (ImGui::Begin("##UpdateNotice", nullptr, flags))
        ImGui::TextUnformatted(m_notice.c_str());
    ImGui::End();
}

void Updater::PreviewAvailable(const std::string& version)
{
    std::lock_guard lock(m_mutex);
    m_release.Version = version;
    m_release.Tag = "v" + version;
    m_state = State::Available;
    Notify("Tekken Overlay " + version + " is available. Open the menu (F1) to update.");
}

} // namespace overlay
