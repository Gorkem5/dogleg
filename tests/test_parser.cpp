#include "../src/parser.h"
#include "testing.h"

using namespace dogleg;

static const char* kSmall = R"(
event Test Event
terrain park
start S 0 0 z=10
finish F 100 0
control 1 50 50   # comment after
course Short
class M10
winner 20
run S 1 F
)";

TEST(parse_small_event) {
    auto r = parseEventString(kSmall);
    CHECK(r.ok());
    CHECK(r.event.name == "Test Event");
    CHECK(r.event.terrain == "park");
    CHECK(r.event.controls.size() == 3);
    CHECK(r.event.controls[0].z.has_value());
    CHECK_NEAR(*r.event.controls[0].z, 10.0, 1e-9);
    CHECK(!r.event.controls[1].z.has_value());
    CHECK(r.event.courses.size() == 1);
    CHECK(r.event.courses[0].codes.size() == 3);
    CHECK_NEAR(r.event.courses[0].winnerMinutes, 20.0, 1e-9);
}

TEST(parse_reports_line_numbers) {
    auto r = parseEventString("start S 0 0\nbogus 1 2\ncontrol 1 x 3\n");
    CHECK(r.errors.size() == 2);
    CHECK(r.errors[0].line == 2);
    CHECK(r.errors[1].line == 3);
}

TEST(parse_unknown_control_in_course) {
    auto r = parseEventString("start S 0 0\nfinish F 10 10\ncourse A\nrun S 99 F\n");
    CHECK(!r.ok());
    CHECK(r.errors[0].msg.find("99") != std::string::npos);
}

TEST(parse_course_must_start_and_finish) {
    auto r = parseEventString("start S 0 0\nfinish F 10 10\ncontrol 1 5 5\ncourse A\nrun 1 F S\n");
    CHECK(r.errors.size() == 2);
}

TEST(parse_obstacle) {
    auto r = parseEventString("obstacle lake 0 0 10 10 20 0\n");
    CHECK(r.ok());
    CHECK(r.event.obstacles.size() == 1);
    CHECK(r.event.obstacles[0].pts.size() == 3);
    auto bad = parseEventString("obstacle lake 0 0 10\n");
    CHECK(!bad.ok());
}

TEST(parse_rejects_nan_and_bad_z) {
    auto r = parseEventString("control 1 nan 3\ncontrol 2 inf 3\ncontrol 3 1 2 z=abc\n");
    CHECK(r.errors.size() == 3);
}

TEST(parse_class_outside_course) {
    auto r = parseEventString("class M21\n");
    CHECK(r.errors.size() == 1);
}

TEST(terrain_after_controls_is_event_level) {
    // regression for #18
    auto r = parseEventString(
        "start S 0 0\nfinish F 10 10\ncourse A\nrun S F\ncourse B\nrun S F\n"
        "control 1 5 5\nterrain sprint\n");
    CHECK(r.ok());
    CHECK(r.event.terrain == "sprint");
    CHECK(r.event.courses[0].terrain.empty());
    CHECK(r.event.courses[1].terrain.empty());
}

TEST(terrain_inside_course_block_is_course_level) {
    auto r = parseEventString("start S 0 0\nfinish F 10 10\ncourse A\nterrain park\nrun S F\n");
    CHECK(r.ok());
    CHECK(r.event.terrain == "forest");
    CHECK(r.event.courses[0].terrain == "park");
}

TEST(parse_run_can_span_lines) {
    auto r = parseEventString(
        "start S 0 0\nfinish F 10 10\ncontrol 1 5 5\ncontrol 2 6 6\n"
        "course A\nrun S 1\nrun 2 F\n");
    CHECK(r.ok());
    CHECK(r.event.courses[0].codes.size() == 4);
}
