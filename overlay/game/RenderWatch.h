#pragma once
// render-diag: logs render console variables and post-process volumes once a second, and every change to them,
// and the materials that can overflow: thin translucent ones and stage materials with large parameters.

#include <chrono>
#include <map>
#include <set>
#include <string>

namespace overlay {

class GameThread;

class RenderWatch {
public:
    explicit RenderWatch(GameThread& gameThread);
    ~RenderWatch();

    static std::string DescribeVolume(void* volume); // its level, enabled byte, override bytes, priority, weight

private:
    void Check(); // game thread
    void ScanMaterials();

    GameThread& m_gameThread;
    int m_connection;
    std::chrono::steady_clock::time_point m_last;
    std::map<std::string, std::string> m_variables;
    std::map<void*, std::string> m_volumes;
    std::set<void*> m_materials;
    bool m_first = true;
};

} // namespace overlay
