#include "../src/analyze.h"
#include "../src/parser.h"
#include "testing.h"

using namespace dogleg;

static int countRule(const CourseReport& c, const std::string& rule) {
    int n = 0;
    for (auto& f : c.findings)
        if (f.rule == rule) ++n;
    return n;
}

TEST(dogleg_when_going_back_the_way_you_came) {
    // north 200 m then back south-ish
    auto p = parseEventString(
        "start S 0 0\ncontrol 1 0 200\ncontrol 2 20 20\nfinish F 300 0\n"
        "course A\nrun S 1 2 F\n");
    CHECK(p.ok());
    auto rep = analyze(p.event, Settings{});
    CHECK(countRule(rep.courses[0], "dogleg") == 1);
}

TEST(right_angle_is_not_a_dogleg) {
    auto p = parseEventString("start S 0 0\ncontrol 1 0 200\nfinish F 200 200\ncourse A\nrun S 1 F\n");
    auto rep = analyze(p.event, Settings{});
    CHECK(countRule(rep.courses[0], "dogleg") == 0);
}

TEST(dogleg_threshold_is_configurable) {
    auto p = parseEventString("start S 0 0\ncontrol 1 0 200\nfinish F 200 200\ncourse A\nrun S 1 F\n");
    Settings s;
    s.doglegTurn = 80;
    auto rep = analyze(p.event, s);
    CHECK(countRule(rep.courses[0], "dogleg") == 1);
}

TEST(straight_run_needs_three_legs) {
    // four legs heading east with small wobble
    auto p = parseEventString(
        "start S 0 0\ncontrol 1 200 10\ncontrol 2 400 0\ncontrol 3 600 20\nfinish F 800 0\n"
        "course A\nrun S 1 2 3 F\n");
    auto rep = analyze(p.event, Settings{});
    CHECK(countRule(rep.courses[0], "straight-run") == 1);

    auto q = parseEventString(
        "start S 0 0\ncontrol 1 200 10\nfinish F 200 400\ncourse A\nrun S 1 F\n");
    auto rep2 = analyze(q.event, Settings{});
    CHECK(countRule(rep2.courses[0], "straight-run") == 0);
}

TEST(turn_across_north_is_small) {
    // bearings 355 and 5 only differ by 10 degrees
    auto p = parseEventString(
        "start S 0 0\ncontrol 1 -20 200\ncontrol 2 -10 400\ncontrol 3 10 600\nfinish F 0 800\n"
        "course A\nrun S 1 2 3 F\n");
    auto rep = analyze(p.event, Settings{});
    CHECK(countRule(rep.courses[0], "straight-run") == 1);
    CHECK(countRule(rep.courses[0], "dogleg") == 0);
}
