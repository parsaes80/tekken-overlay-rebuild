// EngineFlags settings: only flags the user changed are saved and applied; old files keep only "off" flags.

#include <cstdio>

#include <yaml-cpp/yaml.h>

#include "BusinessLayer/Mods.h"
#include "DataAccess/Gateways.h"

namespace {

int g_failures = 0;

void Check(bool ok, const char* what)
{
    std::printf("%s %s\n", ok ? "PASS" : "FAIL", what);
    g_failures += !ok;
}

void StubGameModeTick(void*, float) {}

YAML::Node SaveOf(const Tekken8Overlay::BusinessLayer::EngineFlags& flags)
{
    YAML::Node section(YAML::NodeType::Map); // owns its storage, like a section of the loaded file
    flags.Save(section);
    return section;
}

} // namespace

int main()
{
    using Tekken8Overlay::BusinessLayer::EngineFlags;
    Tekken8Overlay::DataAccess::UnrealEngineGateway engine(reinterpret_cast<void*>(&StubGameModeTick));
    {
        // Old format: every flag stored, mostly true (as written before this change).
        YAML::Node old = YAML::Load("ViewModeIndex: 3\nOnScreenDebug: true\nShaderPrint: true\nMotionBlur: false\nBloom: true\n");
        EngineFlags flags(engine, nullptr, 0, 0);
        flags.Load(old);
        const YAML::Node saved = SaveOf(flags);
        Check(saved["Format"] && saved["Format"].as<int>() == 2, "saves the new format marker");
        Check(!saved["OnScreenDebug"] && !saved["ShaderPrint"] && !saved["Bloom"], "old 'true' flags are dropped");
        Check(saved["MotionBlur"] && !saved["MotionBlur"].as<bool>(), "old 'false' flags are kept");
        Check(!saved["ViewModeIndex"], "an old default view mode is not kept");
    }
    {
        // New format: whatever is stored was chosen by the user, true or false.
        YAML::Node current = YAML::Load("Format: 2\nViewModeIndex: 2\nShaderPrint: true\nMotionBlur: false\n");
        EngineFlags flags(engine, nullptr, 0, 0);
        flags.Load(current);
        const YAML::Node saved = SaveOf(flags);
        Check(saved["ShaderPrint"] && saved["ShaderPrint"].as<bool>(), "a flag the user turned on is kept");
        Check(saved["MotionBlur"] && !saved["MotionBlur"].as<bool>(), "a flag the user turned off is kept");
        Check(saved["ViewModeIndex"] && saved["ViewModeIndex"].as<int>() == 2, "a chosen view mode is kept");
        Check(!saved["Bloom"], "untouched flags are not written");
    }
    {
        // Saving into the existing section removes stale keys from the old format.
        YAML::Node section = YAML::Load("ViewModeIndex: 3\nOnScreenDebug: true\nMotionBlur: false\n");
        EngineFlags flags(engine, nullptr, 0, 0);
        flags.Load(section);
        flags.Save(section);
        Check(!section["OnScreenDebug"] && !section["ViewModeIndex"] && section["MotionBlur"], "stale keys are removed from the file");
    }
    std::puts(g_failures ? "SOME TESTS FAILED" : "ALL TESTS PASSED");
    return g_failures ? 1 : 0;
}
