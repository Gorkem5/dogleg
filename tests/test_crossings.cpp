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

// a square with the diagonals walked: legs 1 and 3 cross
static const char* kBowtie = R"(
start S 0 0
control 1 200 200
control 2 200 0
control 3 0 200
finish F 100 400
course A
run S 1 2 3 F
)";

TEST(crossing_legs_are_found) {
    auto p = parseEventString(kBowtie);
    CHECK(p.ok());
    auto rep = analyze(p.event, Settings{});
    // S->1 and 2->3 cross
    CHECK(countRule(rep.courses[0], "crossing") == 1);
    // one crossing is not above the limit
    for (auto& f : rep.courses[0].findings)
        if (f.rule == "crossing") CHECK(f.sev == Severity::Info);
}

TEST(too_many_crossings_warns) {
    auto p = parseEventString(kBowtie);
    Settings s;
    s.maxCrossings = 0;
    auto rep = analyze(p.event, s);
    bool warned = false;
    for (auto& f : rep.courses[0].findings)
        if (f.rule == "crossing" && f.sev == Severity::Warning) warned = true;
    CHECK(warned);
}

TEST(adjacent_legs_do_not_cross) {
    auto p = parseEventString("start S 0 0\ncontrol 1 100 0\nfinish F 100 100\ncourse A\nrun S 1 F\n");
    auto rep = analyze(p.event, Settings{});
    CHECK(countRule(rep.courses[0], "crossing") == 0);
}

TEST(leg_through_obstacle_is_flagged) {
    auto p = parseEventString(
        "start S 0 0\nfinish F 100 0\nobstacle cliff 50 -20 50 20\ncourse A\nrun S F\n");
    auto rep = analyze(p.event, Settings{});
    CHECK(countRule(rep.courses[0], "obstacle") == 1);
    for (auto& f : rep.courses[0].findings)
        if (f.rule == "obstacle") CHECK(f.leg == 1);
}

TEST(leg_beside_obstacle_is_fine) {
    auto p = parseEventString(
        "start S 0 0\nfinish F 100 0\nobstacle cliff 50 10 50 40\ncourse A\nrun S F\n");
    auto rep = analyze(p.event, Settings{});
    CHECK(countRule(rep.courses[0], "obstacle") == 0);
}

TEST(leg_ending_on_obstacle_is_not_reported_yet) {
    // documents current behaviour, see TODO in checkCrossings
    auto p = parseEventString(
        "start S 0 0\nfinish F 100 0\nobstacle cliff 100 -20 100 20\ncourse A\nrun S F\n");
    auto rep = analyze(p.event, Settings{});
    CHECK(countRule(rep.courses[0], "obstacle") == 0);
}

TEST(crossing_message_names_the_controls) {
    auto p = parseEventString(kBowtie);
    auto rep = analyze(p.event, Settings{});
    for (auto& f : rep.courses[0].findings)
        if (f.rule == "crossing") {
            CHECK(f.text.find("2-3") != std::string::npos);
            CHECK(f.text.find("S-1") != std::string::npos);
        }
}

TEST(obstacle_polyline_all_segments_checked) {
    auto p = parseEventString(
        "start S 0 0\nfinish F 100 0\nobstacle fence 20 40 20 20 80 20 80 -20\ncourse A\nrun S F\n");
    auto rep = analyze(p.event, Settings{});
    // only the last segment (80,20)-(80,-20) is in the way
    CHECK(countRule(rep.courses[0], "obstacle") == 1);
}
