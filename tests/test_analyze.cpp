#include "../src/analyze.h"
#include "../src/parser.h"
#include "testing.h"

using namespace dogleg;

// 3-4-5 triangle legs make the numbers easy
static const char* kTri = R"(
event Tri
start S 0 0 z=100
control 1 300 400 z=120
finish F 300 1000 z=110
course A
winner 10
pace 10
run S 1 F
)";

TEST(leg_lengths_and_totals) {
    auto p = parseEventString(kTri);
    CHECK(p.ok());
    auto rep = analyze(p.event, Settings{});
    CHECK(rep.courses.size() == 1);
    auto& c = rep.courses[0];
    CHECK(c.legs.size() == 2);
    CHECK_NEAR(c.legs[0].length, 500.0, 1e-9);
    CHECK_NEAR(c.legs[1].length, 600.0, 1e-9);
    CHECK_NEAR(c.length, 1100.0, 1e-9);
    CHECK_NEAR(c.shortestLeg, 500.0, 1e-9);
    CHECK_NEAR(c.longestLeg, 600.0, 1e-9);
    CHECK_NEAR(c.meanLeg, 550.0, 1e-9);
}

TEST(climb_only_counts_ups) {
    auto p = parseEventString(kTri);
    auto rep = analyze(p.event, Settings{});
    auto& c = rep.courses[0];
    CHECK_NEAR(c.legs[0].climb, 20.0, 1e-9);
    CHECK_NEAR(c.legs[1].climb, 0.0, 1e-9);  // 120 -> 110 is a descent
    CHECK_NEAR(c.climb, 20.0, 1e-9);
}

TEST(missing_elevation_is_not_zero_climb_data) {
    auto p = parseEventString("start S 0 0\nfinish F 0 100\ncourse A\nrun S F\n");
    auto rep = analyze(p.event, Settings{});
    CHECK(!rep.courses[0].legs[0].hasElevation);
}

TEST(time_estimate_uses_climb_factor) {
    auto p = parseEventString(kTri);
    Settings s;
    s.climbFactor = 10.0;
    auto rep = analyze(p.event, s);
    // (1100 + 10*20) m = 1.3 km at 10 min/km
    CHECK_NEAR(rep.courses[0].estMinutes, 13.0, 1e-9);
    // 30% over a 10 min target -> a time finding
    bool found = false;
    for (auto& f : rep.courses[0].findings)
        if (f.rule == "time" && f.sev == Severity::Warning) found = true;
    CHECK(found);
}

TEST(time_within_tolerance_is_quiet) {
    auto p = parseEventString(kTri);
    Settings s;
    s.climbFactor = 0;  // 1.1 km * 10 = 11 min vs 10
    auto rep = analyze(p.event, s);
    CHECK(rep.courses[0].findings.empty());
}
