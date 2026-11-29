#pragma once
// Drives the Nvidia DLSS plugin that ships with the game. Game thread, except Status.

#include <mutex>
#include <string>
#include <vector>

namespace overlay {

class Dlss {
public:
    static bool IsSupported(); // false on other GPUs, GTX cards and outdated drivers
    void Apply(int quality, bool restart); // 0 DLAA, 1 Quality, 2 Balanced, 3 Performance
    void Restore();
    std::string Status(); // one line for the menu

private:
    struct SavedVariable {
        std::wstring Name;
        float Value;
    };
    std::vector<SavedVariable> m_saved; // the game's values before DLSS was turned on
    float m_screenPercentage = 0.0f;    // what the plugin chose
    std::mutex m_statusMutex;
    std::string m_status = "DLSS will start in the next frame.";
};

} // namespace overlay
