#include "Ball.h"

#include <algorithm>
#include <cstdlib>
#include <stdexcept>

Ball::Ball(int id, const BallBounds &bounds, std::mt19937 &randomGenerator)
    : m_id(id), m_bounds(bounds)
{
    if (bounds.width < Diameter || bounds.height < Diameter) {
        throw std::invalid_argument("The ball area must be at least one ball wide and high.");
    }
    const int maxX = bounds.x + bounds.width - Diameter;
    const int maxY = bounds.y + bounds.height - Diameter;

    std::uniform_int_distribution<int> xPosition(bounds.x, maxX);
    std::uniform_int_distribution<int> yPosition(bounds.y, maxY);
    std::uniform_int_distribution<int> velocity(-5, 5);

    m_x = xPosition(randomGenerator);
    m_y = yPosition(randomGenerator);
    m_vx = velocity(randomGenerator);
    m_vy = velocity(randomGenerator);

    // Keep every ball moving, even if the random generator returns (0, 0).
    if (m_vx == 0 && m_vy == 0) m_vx = 1;
}

Ball::Ball(int id, const BallBounds &bounds, int x, int y, int vx, int vy)
    : m_id(id), m_x(x), m_y(y), m_vx(vx), m_vy(vy), m_bounds(bounds)
{
}

bool Ball::moveAndReportCollision()
{
    // This is the clamped wall-bounce behaviour used by the working project.
    // Keeping top-left coordinates and a 50 px diameter also matches Ball.cpp
    // from the Tone Matrix Studio project.
    m_x += m_vx;
    m_y += m_vy;
    bool collided = false;

    const int left = m_bounds.x;
    const int top = m_bounds.y;
    const int right = m_bounds.x + m_bounds.width - Diameter;
    const int bottom = m_bounds.y + m_bounds.height - Diameter;

    if (m_x < left) {
        m_x = left;
        m_vx = std::abs(m_vx);
        collided = true;
    } else if (m_x > right) {
        m_x = right;
        m_vx = -std::abs(m_vx);
        collided = true;
    }

    if (m_y < top) {
        m_y = top;
        m_vy = std::abs(m_vy);
        collided = true;
    } else if (m_y > bottom) {
        m_y = bottom;
        m_vy = -std::abs(m_vy);
        collided = true;
    }

    return collided;
}

bool Ball::isInsideBounds() const
{
    const int right = m_bounds.x + m_bounds.width - Diameter;
    const int bottom = m_bounds.y + m_bounds.height - Diameter;
    return m_x >= m_bounds.x && m_y >= m_bounds.y && m_x <= right && m_y <= bottom;
}
