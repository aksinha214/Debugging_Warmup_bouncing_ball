#pragma once

#include <random>

struct BallBounds
{
    int x = 0;
    int y = 0;
    int width = 0;
    int height = 0;
};

// One ball. Coordinates describe its top-left corner, matching the original
// Tone Matrix Studio / Stanford CS106 Ball implementation.
class Ball
{
public:
    static constexpr int Diameter = 50;

    Ball(int id, const BallBounds &bounds, std::mt19937 &randomGenerator);
    // Deterministic constructor used by the test suite and debugger exercises.
    Ball(int id, const BallBounds &bounds, int x, int y, int vx, int vy);

    // Move once, clamp to the legal rectangle, reverse the component that hit
    // a wall, and return true exactly on the frame of a wall impact.
    bool moveAndReportCollision();

    int id() const { return m_id; }
    int x() const { return m_x; }
    int y() const { return m_y; }
    int vx() const { return m_vx; }
    int vy() const { return m_vy; }
    const BallBounds &bounds() const { return m_bounds; }
    bool isInsideBounds() const;

private:
    int m_id = 0;
    int m_x = 0;
    int m_y = 0;
    int m_vx = 0;
    int m_vy = 0;
    BallBounds m_bounds;
};
