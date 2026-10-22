#pragma once
// Bone blending used by Interpolation: UKismetMathLibrary::TLerp in QuatInterp mode.

#include <algorithm>
#include <cmath>

namespace Tekken8Overlay::BusinessLayer::TransformMath {

// UE5 FTransform (double): quaternion (x, y, z, w), translation and scale, each 4 doubles.
struct Transform {
    double Rotation[4];
    double Translation[4];
    double Scale[4];
};
static_assert(sizeof(Transform) == 0x60);

inline void NormalizeQuat(double q[4])
{
    const double size = q[0] * q[0] + q[1] * q[1] + q[2] * q[2] + q[3] * q[3];
    if (size >= 1e-8) {
        const double scale = 1.0 / std::sqrt(size);
        for (int i = 0; i < 4; ++i)
            q[i] *= scale;
    } else {
        q[0] = q[1] = q[2] = 0.0;
        q[3] = 1.0;
    }
}

// UKismetMathLibrary::TLerp(A, B, Alpha, ELerpInterpolationMode::QuatInterp), which the original
// calls per bone through ProcessEvent: normalise both rotations, then FTransform::Blend
// (FQuat::FastLerp + normalise, linear translation and scale). Done natively because animation
// runs on parallel worker threads and the original's ProcessEvent wrapper toggles a flag on the
// shared UFunction, which is not thread-safe.
inline void TLerp(const Transform& a, const Transform& b, float alpha, Transform& out)
{
    constexpr double ZeroAnimWeight = 0.00001;
    double qa[4] = { a.Rotation[0], a.Rotation[1], a.Rotation[2], a.Rotation[3] };
    double qb[4] = { b.Rotation[0], b.Rotation[1], b.Rotation[2], b.Rotation[3] };
    NormalizeQuat(qa);
    NormalizeQuat(qb);

    if (alpha <= ZeroAnimWeight) {
        out = a;
        std::copy(qa, qa + 4, out.Rotation);
        return;
    }
    if (alpha >= 1.0 - ZeroAnimWeight) {
        out = b;
        std::copy(qb, qb + 4, out.Rotation);
        return;
    }

    const double dot = qa[0] * qb[0] + qa[1] * qb[1] + qa[2] * qb[2] + qa[3] * qb[3];
    const double bias = dot >= 0.0 ? 1.0 : -1.0;
    for (int i = 0; i < 4; ++i)
        out.Rotation[i] = qb[i] * alpha + qa[i] * (bias * (1.0 - alpha));
    NormalizeQuat(out.Rotation);
    for (int i = 0; i < 3; ++i) {
        out.Translation[i] = a.Translation[i] + (b.Translation[i] - a.Translation[i]) * alpha;
        out.Scale[i] = a.Scale[i] + (b.Scale[i] - a.Scale[i]) * alpha;
    }
    out.Translation[3] = a.Translation[3];
    out.Scale[3] = a.Scale[3];
}


} // namespace Tekken8Overlay::BusinessLayer::TransformMath
