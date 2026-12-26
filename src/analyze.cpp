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

static void checkTurns(CourseReport& r, const Settings& s) {
    const auto& L = r.legs;
    // dog-leg: you come into the control and go almost straight back out
    for (size_t i = 0; i + 1 < L.size(); ++i) {
        if (L[i].length < 1 || L[i + 1].length < 1) continue;
        double turn = turnAngle(L[i].bearing, L[i + 1].bearing);
        if (turn >= s.doglegTurn) {
            Finding f;
            f.rule = "dogleg";
            f.leg = L[i + 1].number;
            f.text = "sharp turn at control " + L[i].to->code + ": in on " + fmt("%.0f", L[i].bearing) +
                     " out on " + fmt("%.0f", L[i + 1].bearing) + " (turn " + fmt("%.0f deg)", turn);
            r.findings.push_back(f);
        }
    }

    // runs of legs that all point roughly the same way, boring and gives away the direction
    size_t i = 0;
    while (i + 1 < L.size()) {
        size_t j = i;
        while (j + 1 < L.size() && L[j].length >= 1 && L[j + 1].length >= 1 &&
               turnAngle(L[j].bearing, L[j + 1].bearing) < s.runTurn)
            ++j;
        size_t n = j - i + 1;
        if (n >= static_cast<size_t>(s.runLegs)) {
            Finding f;
            f.sev = Severity::Info;
            f.rule = "straight-run";
            f.leg = L[i].number;
            f.text = std::to_string(n) + " legs in a row (" + std::to_string(L[i].number) + "-" +
                     std::to_string(L[j].number) + ") head in nearly the same direction";
            r.findings.push_back(f);
        }
        i = j + 1;
    }
}

static void checkCrossings(const Event& ev, CourseReport& r, const Settings& s) {
    const auto& L = r.legs;
    int crossings = 0;
    for (size_t i = 0; i < L.size(); ++i) {
        for (size_t j = i + 2; j < L.size(); ++j) {
            if (segmentsCross(L[i].from->pos, L[i].to->pos, L[j].from->pos, L[j].to->pos)) {
                ++crossings;
                Finding f;
                f.sev = Severity::Info;
                f.rule = "crossing";
                f.leg = L[j].number;
                f.text = "leg " + L[j].from->code + "-" + L[j].to->code + " crosses leg " +
                         std::to_string(L[i].number) + " (" + L[i].from->code + "-" + L[i].to->code + ")";
                r.findings.push_back(f);
            }
        }
    }
    if (crossings > s.maxCrossings) {
        Finding f;
        f.rule = "crossing";
        f.text = std::to_string(crossings) + " leg crossings (more than " + std::to_string(s.maxCrossings) +
                 "), runners will meet a lot of traffic";
        r.findings.push_back(f);
    }

    // legs that go straight through something nobody can cross
    // TODO: a leg that only touches an obstacle (control on the fence line) is not caught,
    // segmentsCross is strict on purpose
    for (auto& l : L) {
        for (auto& ob : ev.obstacles) {
            for (size_t k = 0; k + 1 < ob.pts.size(); ++k) {
                if (segmentsCross(l.from->pos, l.to->pos, ob.pts[k], ob.pts[k + 1])) {
                    Finding f;
                    f.rule = "obstacle";
                    f.leg = l.number;
                    f.text = "straight line from " + l.from->code + " to " + l.to->code + " crosses obstacle '" +
                             ob.name + "'";
                    r.findings.push_back(f);
                    break;  // one finding per obstacle is enough
                }
            }
        }
    }
}

static std::string usersOf(const Event& ev, const std::string& code) {
    std::string out;
    for (auto& c : ev.courses) {
        for (auto& k : c.codes) {
            if (k == code) {
                if (!out.empty()) out += ", ";
                out += c.name;
                break;
            }
        }
    }
    return out;
}

static void checkNearControls(const Event& ev, CourseReport& r, const Settings& s) {
    for (auto& l : r.legs) {
        for (auto& c : ev.controls) {
            if (c.kind != Kind::Control) continue;
            if (c.code == l.from->code || c.code == l.to->code) continue;
            double d = pointSegmentDist(c.pos, l.from->pos, l.to->pos);
            if (d < s.nearLeg) {
                Finding f;
                f.rule = "near-control";
                f.leg = l.number;
                f.text = "passes " + fmt("%.0f m", d) + " from control " + c.code + " (used by " +
                         usersOf(ev, c.code) + ")";
                r.findings.push_back(f);
            }
        }
    }
}

static std::vector<ControlLoad> computeLoad(const Event& ev) {
    std::vector<ControlLoad> out;
    for (auto& c : ev.controls) {
        if (c.kind != Kind::Control) continue;
        bool seen = false;
        for (auto& o : out)
            if (o.control->code == c.code) seen = true;
        if (seen) continue;  // duplicate definition
        ControlLoad cl;
        cl.control = &c;
        for (auto& course : ev.courses) {
            for (auto& k : course.codes) {
                if (k == c.code) {
                    cl.courses.push_back(course.name);
                    break;
                }
            }
        }
        if (cl.courses.size() >= 2) out.push_back(cl);
    }
    std::stable_sort(out.begin(), out.end(),
                     [](const ControlLoad& a, const ControlLoad& b) { return a.courses.size() > b.courses.size(); });
    return out;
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
        if (leg.length < 1.0) {
            Finding f;
            f.sev = Severity::Error;
            f.rule = "zero-leg";
            f.leg = leg.number;
            f.text = "leg from " + leg.from->code + " to " + leg.to->code + " has no length";
            r.findings.push_back(f);
        }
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

    checkTurns(r, s);
    checkCrossings(ev, r, s);
    checkNearControls(ev, r, s);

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

static double minGapFor(const std::string& terrain, const Settings& s) {
    if (s.minGap > 0) return s.minGap;
    if (terrain == "sprint") return 15;
    if (terrain == "park") return 20;
    return 30;
}

static void checkSpacing(const Event& ev, const Settings& s, std::vector<Finding>& out) {
    // TODO: courses can override the terrain, we only look at the event default here
    double gap = minGapFor(ev.terrain, s);
    const auto& cs = ev.controls;

    for (size_t i = 0; i < cs.size(); ++i) {
        for (size_t j = i + 1; j < cs.size(); ++j) {
            double d = dist(cs[i].pos, cs[j].pos);
            if (cs[i].code == cs[j].code) {
                Finding f;
                f.rule = "duplicate";
                if (d > 0.5) {
                    f.sev = Severity::Error;
                    f.text = "code " + cs[i].code + " is defined twice at different places (lines " +
                             std::to_string(cs[i].line) + " and " + std::to_string(cs[j].line) + ", " +
                             fmt("%.0f m apart)", d);
                } else {
                    f.text = "code " + cs[i].code + " is defined twice (lines " + std::to_string(cs[i].line) +
                             " and " + std::to_string(cs[j].line) + ")";
                }
                out.push_back(f);
                continue;
            }
            // start and finish are allowed to sit close to things
            if (cs[i].kind != Kind::Control || cs[j].kind != Kind::Control) continue;
            if (d < gap) {
                Finding f;
                f.rule = "spacing";
                f.text = "controls " + cs[i].code + " and " + cs[j].code + " are only " + fmt("%.0f m apart", d) +
                         " (minimum " + fmt("%.0f m)", gap);
                out.push_back(f);
            }
        }
    }

    for (auto& c : cs) {
        bool used = false;
        for (auto& course : ev.courses)
            for (auto& code : course.codes)
                if (code == c.code) used = true;
        if (!used) {
            Finding f;
            f.sev = Severity::Info;
            f.rule = "unused";
            f.text = "control " + c.code + " is not used by any course";
            out.push_back(f);
        }
    }
}

Report analyze(const Event& ev, const Settings& s) {
    Report rep;
    rep.event = &ev;
    checkSpacing(ev, s, rep.eventFindings);
    rep.load = computeLoad(ev);
    for (auto& c : ev.courses) rep.courses.push_back(analyzeCourse(ev, c, s));
    return rep;
}

}  // namespace dogleg
