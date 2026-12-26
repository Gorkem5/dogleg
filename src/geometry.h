#pragma once

#include <algorithm>
#include <cmath>

#include "model.h"

namespace dogleg {

constexpr double kPi = 3.14159265358979323846;

inline double dist(const Point& a, const Point& b) { return std::hypot(b.x - a.x, b.y - a.y); }

// compass bearing a -> b in degrees, 0 = north (+y), clockwise, range [0, 360)
inline double bearing(const Point& a, const Point& b) {
    double deg = std::atan2(b.x - a.x, b.y - a.y) * 180.0 / kPi;
    if (deg < 0) deg += 360.0;
    return deg;
}

// how much you have to turn between two bearings, 0..180
inline double turnAngle(double bearingIn, double bearingOut) {
    double d = std::fabs(bearingOut - bearingIn);
    if (d > 180.0) d = 360.0 - d;
    return d;
}

inline double cross(const Point& o, const Point& a, const Point& b) {
    return (a.x - o.x) * (b.y - o.y) - (a.y - o.y) * (b.x - o.x);
}

// shortest distance from p to the segment a-b
inline double pointSegmentDist(const Point& p, const Point& a, const Point& b) {
    double dx = b.x - a.x, dy = b.y - a.y;
    double len2 = dx * dx + dy * dy;
    if (len2 == 0) return dist(p, a);
    double t = ((p.x - a.x) * dx + (p.y - a.y) * dy) / len2;
    t = std::max(0.0, std::min(1.0, t));
    return dist(p, Point{a.x + t * dx, a.y + t * dy});
}

// proper crossing of segments a-b and c-d (touching end points does not count)
inline bool segmentsCross(const Point& a, const Point& b, const Point& c, const Point& d) {
    double d1 = cross(a, b, c);
    double d2 = cross(a, b, d);
    double d3 = cross(c, d, a);
    double d4 = cross(c, d, b);
    return ((d1 > 0 && d2 < 0) || (d1 < 0 && d2 > 0)) && ((d3 > 0 && d4 < 0) || (d3 < 0 && d4 > 0));
}

}  // namespace dogleg
