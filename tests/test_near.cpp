#include "../src/analyze.h"
#include "../src/parser.h"
#include "testing.h"

using namespace dogleg;

static const char* kTwoCourses = R"(
start S 0 0
finish F 600 0
control 1 200 0
control 2 400 0
control 7 300 8     # sits next to the 1-2 leg
course A
run S 1 2 F
course B
run S 7 F
)";

TEST(leg_near_foreign_control) {
    auto p = parseEventString(kTwoCourses);
    CHECK(p.ok());
    auto rep = analyze(p.event, Settings{});
    int n = 0;
    for (auto& f : rep.courses[0].findings) {
        if (f.rule != "near-control") continue;
        ++n;
        CHECK(f.text.find("control 7") != std::string::npos);
        CHECK(f.text.find("B") != std::string::npos);  // who uses it
    }
    // S->1 is 200 m long and 7 is 100 m past its end, only leg 2 (1-2) is affected
    CHECK(n == 1);
}

TEST(own_end_points_never_count_as_near) {
    auto p = parseEventString("start S 0 0\nfinish F 100 0\ncontrol 1 50 0\ncourse A\nrun S 1 F\n");
    auto rep = analyze(p.event, Settings{});
    for (auto& f : rep.courses[0].findings) CHECK(f.rule != "near-control");
}

TEST(near_leg_distance_is_setting) {
    auto p = parseEventString(kTwoCourses);
    Settings s;
    s.nearLeg = 5;
    auto rep = analyze(p.event, s);
    for (auto& f : rep.courses[0].findings) CHECK(f.rule != "near-control");
}

TEST(load_counts_courses_per_control) {
    auto p = parseEventString(kTwoCourses);
    auto rep = analyze(p.event, Settings{});
    // S and F are not controls, 1/2/7 are each used by one course only
    CHECK(rep.load.empty());

    auto q = parseEventString(
        "start S 0 0\nfinish F 100 0\ncontrol 1 50 50\ncontrol 2 80 80\n"
        "course A\nrun S 1 2 F\ncourse B\nrun S 1 F\ncourse C\nrun S 1 2 F\n");
    auto rep2 = analyze(q.event, Settings{});
    CHECK(rep2.load.size() == 2);
    CHECK(rep2.load[0].control->code == "1");
    CHECK(rep2.load[0].courses.size() == 3);
    CHECK(rep2.load[1].courses.size() == 2);
}
