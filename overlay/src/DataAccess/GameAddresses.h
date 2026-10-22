#pragma once
// The descriptor table the original builds in its static initialisers (0x180032a70-0x180037f50)
// and resolves in FUN_180038790. Patterns are the original hard-coded strings.

#include <cstdint>

#include "DataAccess/Memory.h"

namespace Tekken8Overlay::DataAccess {

struct GameAddresses {
    // Core: if either fails the original shows "Game changed, now the Overlay has to be
    // updated." and unloads itself.
    TekkenOverlayCommon::DataAccess::Descriptor GEngine;     // UEngine** (static)
    TekkenOverlayCommon::DataAccess::Descriptor FPSVariable; // float**  (static)

    TekkenOverlayCommon::DataAccess::Descriptor GObjects;
    TekkenOverlayCommon::DataAccess::Descriptor AppendString;
    TekkenOverlayCommon::DataAccess::Descriptor GameModeTick;
    TekkenOverlayCommon::DataAccess::Descriptor TekkenTick;
    TekkenOverlayCommon::DataAccess::Descriptor FightStart;
    TekkenOverlayCommon::DataAccess::Descriptor Players; // static; Player1/2 at *(*S+0x30/0x38)
    TekkenOverlayCommon::DataAccess::Descriptor InputLagGetter;
    TekkenOverlayCommon::DataAccess::Descriptor CalculateProjectionMatrixGivenView;
    TekkenOverlayCommon::DataAccess::Descriptor ApplyViewMode;
    TekkenOverlayCommon::DataAccess::Descriptor DoUpdateCamera;
    TekkenOverlayCommon::DataAccess::Descriptor SetActorLocationAndRotation;
    TekkenOverlayCommon::DataAccess::Descriptor PerformAnimationProcessing;
    TekkenOverlayCommon::DataAccess::Descriptor StaticLoadObject;

    // StructWithDynamicOffsets: UGameViewportClient field offsets used by EngineFlags.
    TekkenOverlayCommon::DataAccess::Descriptor ViewModeIndexOffset;
    TekkenOverlayCommon::DataAccess::Descriptor EngineShowFlagsOffset;

    bool CoreResolved() const { return GEngine.Resolved && FPSVariable.Resolved; }
};

// Resolves everything, logs "Couldn't find byte pattern: ..." warnings for failures, then
// writes PatternsCache.yaml.
GameAddresses ResolveGameAddresses();

} // namespace Tekken8Overlay::DataAccess
