#include "../src/analyze.h"
#include "../src/parser.h"
#include "testing.h"

using namespace dogleg;

static int countRule(const std::vector<Finding>& v, const std::string& rule) {
    int n = 0;
    for (auto& f : v)
        if (f.rule == rule) ++n;
    return n;
}

static const char* kClose = R"(
start S 0 0
finish F 500 0
control 1 100 0
control 2 120 0
control 3 300 0
course A
run S 1 2 3 F
)";

TEST(close_controls_are_flagged) {
    auto p = parseEventString(kClose);
    auto rep = analyze(p.event, Settings{});
    CHECK(countRule(rep.eventFindings, "spacing") == 1);
}

TEST(min_gap_setting_overrides_terrain) {
    auto p = parseEventString(kClose);
    Settings s;
    s.minGap = 10;
    auto rep = analyze(p.event, s);
    CHECK(countRule(rep.eventFindings, "spacing") == 0);
}

TEST(sprint_terrain_allows_closer_controls) {
    auto p = parseEventString(std::string("terrain sprint\n") + kClose);
    auto rep = analyze(p.event, Settings{});
    CHECK(countRule(rep.eventFindings, "spacing") == 0);
}

TEST(duplicate_code_same_place_is_warning_elsewhere_is_error) {
    auto p = parseEventString("control 1 0 0\ncontrol 1 0 0\ncontrol 2 50 50\ncontrol 2 90 90\n");
    auto rep = analyze(p.event, Settings{});
    int warn = 0, err = 0;
    for (auto& f : rep.eventFindings) {
        if (f.rule != "duplicate") continue;
        if (f.sev == Severity::Error) ++err;
        else ++warn;
    }
    CHECK(warn == 1);
    CHECK(err == 1);
}

TEST(unused_control_is_info) {
    auto p = parseEventString("start S 0 0\nfinish F 100 0\ncontrol 9 50 50\ncourse A\nrun S F\n");
    auto rep = analyze(p.event, Settings{});
    CHECK(countRule(rep.eventFindings, "unused") == 1);
}

TEST(zero_length_leg_is_error) {
    auto p = parseEventString("start S 0 0\nfinish F 100 0\ncontrol 1 100 0\ncourse A\nrun S 1 F\n");
    auto rep = analyze(p.event, Settings{});
    CHECK(countRule(rep.courses[0].findings, "zero-leg") == 1);
}
