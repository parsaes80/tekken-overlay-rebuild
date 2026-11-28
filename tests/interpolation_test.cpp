// InterpolationHistory: blends only consecutive ticks, restarts on gaps, jumps and source changes.

#include <cmath>
#include <cstdio>

#include "BusinessLayer/InterpolationHistory.h"

namespace {

namespace History = Tekken8Overlay::BusinessLayer::InterpolationHistory;
using T8SDK::FRotator;
using T8SDK::FVector;

int g_failures = 0;

void Check(bool ok, const char* what)
{
    std::printf("%s %s\n", ok ? "PASS" : "FAIL", what);
    g_failures += !ok;
}

bool Near(double a, double b) { return std::fabs(a - b) < 1e-6; }

FVector SampleX(History::Track& track, uint32_t tick, float alpha, double x, double yaw = 0.0)
{
    FVector location { x, 0, 0 };
    FRotator rotation { 0, yaw, 0 };
    History::Sample(track, { tick, alpha }, location, rotation);
    return location;
}

History::Transform Bone(double x)
{
    History::Transform t {};
    t.Rotation[3] = 1.0;
    t.Translation[0] = x;
    t.Scale[0] = t.Scale[1] = t.Scale[2] = 1.0;
    return t;
}

} // namespace

int main()
{
    {
        History::Track track;
        Check(Near(SampleX(track, 1, 0.5f, 10).X, 10), "first sample shows the real position");
        Check(Near(SampleX(track, 2, 0.5f, 20).X, 15), "next tick blends previous and latest by alpha");
        Check(Near(SampleX(track, 2, 0.25f, 99).X, 12.5), "same tick keeps its endpoints, only alpha moves");
        Check(Near(SampleX(track, 4, 0.5f, 40).X, 40), "a skipped tick restarts without blending");
        Check(Near(SampleX(track, 5, 0.5f, 40 + 250).X, 290), "a 2.5 m jump in one tick is not blended");
        Check(Near(SampleX(track, 6, 0.5f, 300).X, 295), "blending resumes after the jump");
    }
    {
        History::Track track;
        SampleX(track, 1, 0.5f, 0, 0);
        FVector location { 0, 0, 0 };
        FRotator rotation { 0, 90, 0 };
        History::Sample(track, { 2, 0.5f }, location, rotation);
        Check(Near(rotation.Yaw, 90), "a 90 degree turn in one tick is not blended");
        rotation = { 0, 100, 0 };
        History::Sample(track, { 3, 0.5f }, location, rotation);
        Check(std::fabs(rotation.Yaw - 95) < 1e-3, "a 10 degree turn is blended");
    }
    {
        History::Pose pose;
        int mesh = 0, otherMesh = 0, animation = 0;
        History::Transform bones[2] = { Bone(0), Bone(100) };
        Check(!History::UpdatePose(pose, bones, 2, &mesh, &animation, true, { 1, 0.5f }), "first pose is recorded, not blended");
        bones[0] = Bone(10);
        bones[1] = Bone(110);
        Check(History::UpdatePose(pose, bones, 2, &mesh, &animation, true, { 2, 0.5f }) && Near(bones[0].Translation[0], 5)
                  && Near(bones[1].Translation[0], 105),
              "next tick blends every bone");
        History::Transform late[2] = { Bone(-50), Bone(-50) };
        Check(!History::UpdatePose(pose, late, 2, &mesh, &animation, true, { 1, 0.5f }) && Near(late[0].Translation[0], -50),
              "a late pose from an older tick is left alone");
        History::Transform swapped[2] = { Bone(500), Bone(500) };
        Check(!History::UpdatePose(pose, swapped, 2, &otherMesh, &animation, true, { 3, 0.5f })
                  && Near(swapped[0].Translation[0], 500),
              "a new mesh restarts without blending");
        History::Transform three[3] = { Bone(1), Bone(2), Bone(3) };
        Check(!History::UpdatePose(pose, three, 3, &otherMesh, &animation, true, { 4, 0.5f }),
              "a bone count change restarts without blending");
        History::Transform stale[3] = { Bone(9), Bone(9), Bone(9) };
        Check(!History::UpdatePose(pose, stale, 3, &otherMesh, &animation, false, { 5, 0.5f }) && pose.Tick == 4,
              "an unevaluated pose is not recorded as a new tick");
        Check(!History::UpdatePose(pose, stale, 3, &otherMesh, &animation, true, { 0, 0.5f }), "tick 0 never blends");
    }
    std::puts(g_failures ? "SOME TESTS FAILED" : "ALL TESTS PASSED");
    return g_failures ? 1 : 0;
}
