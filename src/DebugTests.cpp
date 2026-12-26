#include "DebugTests.h"
#include "Ball.h"
#include "StringInstrument.h"

#include <array>
#include <cmath>
#include <sstream>
#include <random>

namespace {
void record(TestReport &report, const std::string &name, bool passed, const std::string &detail = {})
{
    std::ostringstream line;
    line << (passed ? "[PASS] " : "[FAIL] ") << name;
    if (!detail.empty()) line << " — " << detail;
    report.lines.push_back(line.str());
    if (passed) ++report.passed;
    else ++report.failed;
}

bool closeTo(double a, double b, double tolerance = 1e-9)
{
    return std::abs(a - b) <= tolerance;
}
}

TestReport runWarmupTests(const std::vector<int> &visibleBallIds)
{
    TestReport report;

    const std::array<int, 5> sampleArray{{2, 4, 6, 8, 10}};
    int arraySum = 0;
    for (int value : sampleArray) arraySum += value;
    record(report, "Array bounds and values", sampleArray.size() == 5 && arraySum == 30,
           "five initialized entries; sum = 30");

    // Stop intentionally clears the live vector. Treat that documented
    // stopped state as valid; whenever balls are present, require exactly the
    // ten unique IDs 0 through 9.
    bool validBallSet = visibleBallIds.empty() || visibleBallIds.size() == 10;
    if (!visibleBallIds.empty() && validBallSet) {
        std::array<bool, 10> seen{};
        for (int id : visibleBallIds) {
            if (id < 0 || id >= 10 || seen[static_cast<size_t>(id)]) {
                validBallSet = false;
                break;
            }
            seen[static_cast<size_t>(id)] = true;
        }
        for (bool present : seen) validBallSet = validBallSet && present;
    }
    const std::string ballDetail = visibleBallIds.empty()
        ? "stopped state is empty by design; active state uses IDs 0–9"
        : "checks the live canvas objects, not a hard-coded count";
    record(report, "Ball set state (stopped or IDs 0–9)", validBallSet, ballDetail);

    const BallBounds bounds{0, 0, 300, 200};
    Ball freeBall(0, bounds, 100, 80, 3, -2);
    const bool noCollision = !freeBall.moveAndReportCollision() &&
                             freeBall.x() == 103 && freeBall.y() == 78 &&
                             freeBall.isInsideBounds();
    record(report, "Ball movement between walls", noCollision,
           "position and velocity are updated normally");

    Ball rightWallBall(1, bounds, 249, 80, 3, 0);
    const bool rightImpact = rightWallBall.moveAndReportCollision() &&
                             rightWallBall.x() == 250 && rightWallBall.vx() == -3 &&
                             rightWallBall.isInsideBounds();
    const bool leavesWall = !rightWallBall.moveAndReportCollision() &&
                            rightWallBall.x() == 247;
    record(report, "Right-wall bounce and separation", rightImpact && leavesWall,
           "impact is reported once; the ball moves inward on the next frame");

    Ball bottomWallBall(2, bounds, 100, 149, 0, 4);
    const bool bottomImpact = bottomWallBall.moveAndReportCollision() &&
                              bottomWallBall.y() == 150 && bottomWallBall.vy() == -4 &&
                              bottomWallBall.isInsideBounds();
    record(report, "Bottom-wall bounce", bottomImpact,
           "the ball is clamped inside and its vertical velocity reverses");

    Ball topLeftBall(3, bounds, 1, 1, -3, -2);
    const bool topLeftImpact = topLeftBall.moveAndReportCollision() &&
                               topLeftBall.x() == 0 && topLeftBall.y() == 0 &&
                               topLeftBall.vx() == 3 && topLeftBall.vy() == 2 &&
                               topLeftBall.isInsideBounds();
    record(report, "Top-left corner bounce", topLeftImpact,
           "both velocity components reverse at a corner impact");

    // Stress the same movement routine over many frames, with the same fixed
    // seed used by the demo, to catch any ball escaping the legal canvas area.
    std::mt19937 randomGenerator(380);
    const BallBounds stressBounds{0, 0, 1200, 700};
    std::vector<Ball> stressBalls;
    for (int id = 0; id < 10; ++id)
        stressBalls.emplace_back(id, stressBounds, randomGenerator);
    bool allRemainInside = true;
    for (int frame = 0; frame < 10000; ++frame) {
        for (Ball &ball : stressBalls) {
            ball.moveAndReportCollision();
            allRemainInside = allRemainInside && ball.isInsideBounds();
        }
    }
    record(report, "Ten-ball boundary stress (10,000 frames)", allRemainInside,
           "every ball remains inside the legal rectangle");

    StringInstrument pluck(1.0, 8);
    bool initiallySilent = true;
    for (int i = 0; i < pluck.length(); ++i)
        initiallySilent = initiallySilent && closeTo(pluck.sampleAt(i), 0.0);
    pluck.pluck();
    const bool pluckPattern = pluck.length() == 8 &&
        closeTo(pluck.sampleAt(0), +0.05) && closeTo(pluck.sampleAt(3), +0.05) &&
        closeTo(pluck.sampleAt(4), -0.05) && closeTo(pluck.sampleAt(7), -0.05);
    const bool firstRead = closeTo(pluck.nextSample(), +0.05) &&
                           closeTo(pluck.sampleAt(0), +0.05 * 0.995);
    record(report, "Karplus–Strong pluck and decay", initiallySilent && pluckPattern && firstRead,
           "silent buffer → +0.05/-0.05 excitation → 0.995 averaging decay");

    const double f0 = collisionVoiceFrequency(220.0, 0);
    const double f9 = collisionVoiceFrequency(220.0, 9);
    record(report, "Per-ball pitch assignment", closeTo(f0, 220.0) &&
           closeTo(f9, 220.0 * std::pow(2.0, 9.0 / 12.0)),
           "each ball receives its own semitone-shifted plucked-string voice");

    return report;
}
