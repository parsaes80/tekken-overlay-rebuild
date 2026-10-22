#pragma once
// Tekken8Overlay::Tekken8Overlay: the composition root (ctor 0x180038170,
// FinishInitializingOverlay 0x18003bd80, dtor 0x18003aad0).

#include <windows.h>

#include <memory>
#include <vector>

#include "BusinessLayer/Mods.h"
#include "BusinessLayer/SettingsManager.h"
#include "DataAccess/D3D12RenderingEventDispatcher.h"
#include "DataAccess/GameAddresses.h"
#include "DataAccess/Gateways.h"
#include "DataAccess/WindowProcedureHandler.h"
#include "View/MainWindow.h"

namespace Tekken8Overlay {

class Tekken8Overlay {
public:
    explicit Tekken8Overlay(HMODULE module);
    ~Tekken8Overlay();

private:
    void OnD3D12Initialized(TekkenOverlayCommon::DataAccess::D3D12RenderingEventDispatcher& dispatcher);
    void FinishInitializingOverlay();
    void OnD3D12Uninitialized();
    void RenderFrame();
    void SaveAllSettings();

    HMODULE m_module;
    DataAccess::GameAddresses m_addresses;
    std::shared_ptr<TekkenOverlayCommon::BusinessLayer::SettingsManager> m_settings;
    std::shared_ptr<DataAccess::UnrealEngineGateway> m_engine;
    std::shared_ptr<DataAccess::TekkenGateway> m_tekken;
    std::shared_ptr<TekkenOverlayCommon::DataAccess::D3D12RenderingEventDispatcher> m_dispatcher;
    std::shared_ptr<TekkenOverlayCommon::DataAccess::WindowProcedureHandler> m_windowProcedure;
    std::shared_ptr<TekkenOverlayCommon::View::MainWindow> m_mainWindow;
    std::vector<std::shared_ptr<TekkenOverlayCommon::BusinessLayer::ModBase>> m_mods;
    std::shared_ptr<BusinessLayer::DefaultFontChanger> m_fontChanger;
    std::shared_ptr<BusinessLayer::Credits> m_credits;
    int m_waitConnection = 0;
    bool m_imguiReady = false;
};

} // namespace Tekken8Overlay
