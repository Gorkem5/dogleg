#include "analyze.h"

#include <algorithm>
#include <cmath>
#include <cstdio>

#include "geometry.h"

namespace dogleg {

const char* severityName(Severity s) {
    switch (s) {
        case Severity::Info: return "info";
        case Severity::Warning: return "warning";
        case Severity::Error: return "error";
    }
    return "?";
}

static std::string fmt(const char* f, double a) {
    char buf[128];
    std::snprintf(buf, sizeof buf, f, a);
    return buf;
}

static std::string fmt2(const char* f, double a, double b) {
    char buf[160];
    std::snprintf(buf, sizeof buf, f, a, b);
    return buf;
}

static double terrainPace(const std::string& terrain, const Settings& s) {
    if (terrain == "sprint") return s.paceSprint;
    if (terrain == "park") return s.pacePark;
    return s.paceForest;
}

static CourseReport analyzeCourse(const Event& ev, const Course& c, const Settings& s) {
    CourseReport r;
    r.course = &c;
    r.terrain = c.terrain.empty() ? ev.terrain : c.terrain;

    for (size_t i = 0; i + 1 < c.codes.size(); ++i) {
        Leg leg;
        leg.number = static_cast<int>(i) + 1;
        leg.from = ev.find(c.codes[i]);
        leg.to = ev.find(c.codes[i + 1]);
        if (!leg.from || !leg.to) continue;  // parser already complained
        leg.length = dist(leg.from->pos, leg.to->pos);
        leg.bearing = bearing(leg.from->pos, leg.to->pos);
        if (leg.from->z && leg.to->z) {
            leg.hasElevation = true;
            leg.climb = std::max(0.0, *leg.to->z - *leg.from->z);
        }
        r.legs.push_back(leg);
    }

    if (!r.legs.empty()) {
        r.shortestLeg = r.legs[0].length;
        r.longestLeg = r.legs[0].length;
        for (auto& l : r.legs) {
            r.length += l.length;
            r.climb += l.climb;
            r.shortestLeg = std::min(r.shortestLeg, l.length);
            r.longestLeg = std::max(r.longestLeg, l.length);
        }
        r.meanLeg = r.length / r.legs.size();
    }

    r.pace = c.pace > 0 ? c.pace : terrainPace(r.terrain, s);
    double effortKm = (r.length + s.climbFactor * r.climb) / 1000.0;
    r.estMinutes = effortKm * r.pace;

    if (c.winnerMinutes > 0) {
        double diff = (r.estMinutes - c.winnerMinutes) / c.winnerMinutes;
        if (std::fabs(diff) > s.timeTolerance) {
            Finding f;
            f.rule = "time";
            f.text = fmt2("estimated winning time %.0f min is %.0f%% ", r.estMinutes, std::fabs(diff) * 100) +
                     (diff > 0 ? "over" : "under") + " the target of " + fmt("%.0f min", c.winnerMinutes);
            r.findings.push_back(f);
        }
    } else {
        Finding f;
        f.sev = Severity::Info;
        f.rule = "time";
        f.text = "no target winning time given, nothing to compare the estimate with";
        r.findings.push_back(f);
    }
    return r;
}

Report analyze(const Event& ev, const Settings& s) {
    Report rep;
    rep.event = &ev;
    for (auto& c : ev.courses) rep.courses.push_back(analyzeCourse(ev, c, s));
    return rep;
}

}  // namespace dogleg
