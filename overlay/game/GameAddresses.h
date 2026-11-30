#pragma once
// The game functions and variables the overlay uses, found by byte pattern.

#include <cstdint>

#include "core/Memory.h"

namespace overlay {

struct GameAddresses {
    // Without these two the overlay reports "Game changed" and unloads.
    Descriptor GEngine;     // UEngine** (static)
    Descriptor FPSVariable; // float**  (static)

    Descriptor GObjects;
    Descriptor AppendString;
    Descriptor GameModeTick;
    Descriptor TekkenTick;
    Descriptor FightStart;
    Descriptor Players; // static; Player1/2 at *(*S+0x30/0x38)
    Descriptor InputLagGetter;
    Descriptor CalculateProjectionMatrixGivenView;
    Descriptor ApplyViewMode;
    Descriptor DoUpdateCamera;
    Descriptor SetActorLocationAndRotation;
    Descriptor PerformAnimationProcessing;
    Descriptor RunMatchmakingState;
    Descriptor StaticLoadObject;

    // StructWithDynamicOffsets: UGameViewportClient field offsets used by ShowFlags.
    Descriptor ViewModeIndexOffset;
    Descriptor EngineShowFlagsOffset;

    bool CoreResolved() const { return GEngine.Resolved && FPSVariable.Resolved; }
};

// Finds everything, logs what is missing, and updates PatternsCache.yaml.
GameAddresses ResolveGameAddresses();

} // namespace overlay
