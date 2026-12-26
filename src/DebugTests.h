#pragma once

#include <string>
#include <vector>

struct TestReport
{
    int passed = 0;
    int failed = 0;
    std::vector<std::string> lines;
    bool allPassed() const { return failed == 0 && passed > 0; }
};

TestReport runWarmupTests(const std::vector<int> &visibleBallIds);
