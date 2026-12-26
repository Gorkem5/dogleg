#include "../src/geometry.h"
#include "testing.h"

using namespace dogleg;

TEST(bearing_cardinal) {
    Point o{0, 0};
    CHECK_NEAR(bearing(o, {0, 10}), 0.0, 1e-9);
    CHECK_NEAR(bearing(o, {10, 0}), 90.0, 1e-9);
    CHECK_NEAR(bearing(o, {0, -10}), 180.0, 1e-9);
    CHECK_NEAR(bearing(o, {-10, 0}), 270.0, 1e-9);
}

TEST(turn_angle_wraps) {
    CHECK_NEAR(turnAngle(350, 10), 20.0, 1e-9);
    CHECK_NEAR(turnAngle(10, 350), 20.0, 1e-9);
    CHECK_NEAR(turnAngle(0, 180), 180.0, 1e-9);
    CHECK_NEAR(turnAngle(90, 90), 0.0, 1e-9);
}

TEST(point_segment_distance) {
    Point a{0, 0}, b{10, 0};
    CHECK_NEAR(pointSegmentDist({5, 3}, a, b), 3.0, 1e-9);
    CHECK_NEAR(pointSegmentDist({-4, 3}, a, b), 5.0, 1e-9);  // beyond the end
    CHECK_NEAR(pointSegmentDist({3, 4}, a, a), 5.0, 1e-9);   // degenerate segment
}

TEST(segments_cross) {
    CHECK(segmentsCross({0, 0}, {10, 10}, {0, 10}, {10, 0}));
    CHECK(!segmentsCross({0, 0}, {10, 0}, {0, 5}, {10, 5}));
    // sharing an end point is not a crossing
    CHECK(!segmentsCross({0, 0}, {10, 0}, {10, 0}, {10, 10}));
}
