// Native test for the bone blend (TLerp, QuatInterp). Build: c++ -std=c++20 -Ioverlay/src tests/transform_math_test.cpp
#include <algorithm>
#include <cmath>
#include <cstdio>
#include "BusinessLayer/TransformMath.h"
#include "DataAccess/UnrealMath.h"

using namespace Tekken8Overlay::BusinessLayer::TransformMath;
static int failures = 0;
static void check(bool ok, const char* what) { std::printf("%s %s\n", ok ? "PASS" : "FAIL", what); failures += !ok; }
static bool near(double a, double b, double eps = 1e-9) { return std::fabs(a - b) < eps; }
static Transform make(double angleZ, double tx, double scale) {
    Transform t {};
    t.Rotation[2] = std::sin(angleZ / 2); t.Rotation[3] = std::cos(angleZ / 2);
    t.Translation[0] = tx; t.Scale[0] = t.Scale[1] = t.Scale[2] = scale;
    return t;
}

int main() {
    const double pi = 3.14159265358979323846;
    Transform a = make(0, 0, 1), b = make(pi / 2, 10, 2), out;

    TLerp(a, b, 0.0f, out);
    check(near(out.Translation[0], 0) && near(out.Rotation[3], 1), "alpha 0 returns A");
    TLerp(a, b, 1.0f, out);
    check(near(out.Translation[0], 10) && near(out.Rotation[2], std::sin(pi / 4)), "alpha 1 returns B");

    TLerp(a, b, 0.5f, out);
    check(near(out.Translation[0], 5) && near(out.Scale[0], 1.5), "translation and scale lerp linearly");
    const double halfAngle = 2 * std::atan2(out.Rotation[2], out.Rotation[3]);
    check(near(halfAngle, pi / 4, 1e-9), "halfway between 0 and 90 deg about Z is 45 deg");
    const double len = std::sqrt(out.Rotation[0]*out.Rotation[0] + out.Rotation[1]*out.Rotation[1] + out.Rotation[2]*out.Rotation[2] + out.Rotation[3]*out.Rotation[3]);
    check(near(len, 1), "blended quaternion is normalised");

    // Same orientation encoded as -q must not spin through 180+ degrees.
    Transform bNeg = b;
    for (double& c : bNeg.Rotation) c = -c;
    TLerp(a, bNeg, 0.5f, out);
    const double angleNeg = 2 * std::atan2(std::fabs(out.Rotation[2]), std::fabs(out.Rotation[3]));
    check(near(angleNeg, pi / 4, 1e-9), "q / -q double cover takes the short path");

    // ---- native KismetMathLibrary VLerp / RLerp (DataAccess/UnrealMath.h) ----
    using namespace T8SDK;
    auto angleNear = [](double a, double b, double eps) { return std::fabs(UnrealMath::NormalizeAxis(a - b)) < eps; };
    auto rotNear = [&](const FRotator& a, const FRotator& b, double eps) {
        return angleNear(a.Pitch, b.Pitch, eps) && angleNear(a.Yaw, b.Yaw, eps) && angleNear(a.Roll, b.Roll, eps);
    };

    const FVector va { 0, 10, -4 }, vb { 10, 30, 4 };
    const FVector vm = VLerp(va, vb, 0.25f);
    check(near(vm.X, 2.5) && near(vm.Y, 15) && near(vm.Z, -2), "VLerp = A + alpha * (B - A)");
    check(near(VLerp(va, vb, 0.f).X, 0) && near(VLerp(va, vb, 1.f).Y, 30), "VLerp endpoints");

    double worstAsin = 0;
    for (int i = -1000; i <= 1000; ++i) {
        const double x = i / 1000.0;
        worstAsin = std::max(worstAsin, std::fabs(UnrealMath::FastAsin(x) - std::asin(x)));
    }
    check(worstAsin < 1e-4, "FastAsin within 1e-4 rad of asin on [-1, 1]");

    bool roundTrip = true;
    for (double pitch : { -80.0, -30.0, 0.0, 45.0, 85.0 })
        for (double yaw : { -170.0, -90.0, 0.0, 33.0, 179.0 })
            for (double roll : { -120.0, 0.0, 15.0, 160.0 }) {
                const FRotator r { pitch, yaw, roll };
                roundTrip = roundTrip && rotNear(UnrealMath::ToRotator(UnrealMath::ToQuat(r)), r, 1e-3);
            }
    check(roundTrip, "Rotator -> Quat -> Rotator round trip (non-singular, 1e-3 deg)");

    const FRotator ra { 10, 20, 30 }, rb { -20, 60, -10 };
    check(rotNear(RLerp(ra, rb, 0.f, true), ra, 1e-3) && rotNear(RLerp(ra, rb, 1.f, true), rb, 1e-3),
          "RLerp(shortest) endpoints");

    const FRotator wrapped = RLerp(FRotator { 0, 170, 0 }, FRotator { 0, -170, 0 }, 0.5f, true);
    check(angleNear(wrapped.Yaw, 180, 1e-3) && angleNear(wrapped.Pitch, 0, 1e-3) && angleNear(wrapped.Roll, 0, 1e-3),
          "RLerp(shortest) 170 -> -170 goes through 180, not 0");

    // Midpoint must equal the slerp of the two orientations (compare as quaternions, up to sign).
    const FQuat qa = UnrealMath::ToQuat(ra), qb = UnrealMath::ToQuat(rb);
    const FQuat qs = UnrealMath::Slerp(qa, qb, 0.5), qm = UnrealMath::ToQuat(RLerp(ra, rb, 0.5f, true));
    const double dot = std::fabs(qs.X * qm.X + qs.Y * qm.Y + qs.Z * qm.Z + qs.W * qm.W);
    check(near(dot, 1.0, 1e-6), "RLerp(shortest) midpoint equals FQuat::Slerp");

    const FRotator lin = RLerp(FRotator { 0, 170, 0 }, FRotator { 0, -170, 0 }, 0.5f, false);
    check(near(lin.Yaw, 0), "RLerp(not shortest) is per-component linear (170 -> -170 passes 0)");

    std::printf("%s\n", failures ? "SOME TESTS FAILED" : "ALL TESTS PASSED");
    return failures;
}
