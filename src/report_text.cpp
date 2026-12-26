#include <cstdio>

#include "report.h"

namespace dogleg {

static void printFinding(const Finding& f, std::ostream& out) {
    out << "  " << severityName(f.sev) << " [" << f.rule << "] ";
    if (f.leg > 0) out << "leg " << f.leg << ": ";
    out << f.text << "\n";
}

void renderText(const Report& rep, std::ostream& out) {
    char buf[256];
    const Event& ev = *rep.event;
    out << "dogleg report: " << (ev.name.empty() ? "(unnamed event)" : ev.name) << "\n";
    out << ev.controls.size() << " controls, " << ev.courses.size() << " courses, "
        << ev.obstacles.size() << " obstacles\n";

    for (auto& f : rep.eventFindings) printFinding(f, out);

    for (auto& cr : rep.courses) {
        out << "\n== " << cr.course->name;
        if (!cr.course->klass.empty()) out << " (" << cr.course->klass << ")";
        out << " ==\n";

        std::snprintf(buf, sizeof buf, "%d legs, %.2f km, climb %.0f m, terrain %s", (int)cr.legs.size(),
                      cr.length / 1000.0, cr.climb, cr.terrain.c_str());
        out << buf << "\n";
        int noElev = 0;
        for (auto& l : cr.legs)
            if (!l.hasElevation) ++noElev;
        if (noElev > 0) out << "note: " << noElev << " leg(s) without elevation, climb is a lower bound\n";
        std::snprintf(buf, sizeof buf, "legs: shortest %.0f m, longest %.0f m, mean %.0f m", cr.shortestLeg,
                      cr.longestLeg, cr.meanLeg);
        out << buf << "\n";
        std::snprintf(buf, sizeof buf, "estimated winning time %.0f min (pace %.1f min/km)", cr.estMinutes, cr.pace);
        out << buf;
        if (cr.course->winnerMinutes > 0) out << ", target " << cr.course->winnerMinutes << " min";
        out << "\n\n";

        out << "  leg  from  to    length  bearing  climb\n";
        for (auto& l : cr.legs) {
            std::snprintf(buf, sizeof buf, "  %3d  %-5s %-5s %5.0f m  %5.0f  ", l.number, l.from->code.c_str(),
                          l.to->code.c_str(), l.length, l.bearing);
            std::string line = buf;
            if (l.hasElevation) {
                std::snprintf(buf, sizeof buf, "%4.0f m", l.climb);
                line += buf;
            } else {
                line += "     -";
            }
            out << line << "\n";
        }

        if (cr.findings.empty()) {
            out << "\n  no findings\n";
        } else {
            out << "\n";
            for (auto& f : cr.findings) printFinding(f, out);
        }
    }

    if (!rep.load.empty()) {
        out << "\n== control load (controls shared by 2+ courses) ==\n";
        for (auto& cl : rep.load) {
            out << "  " << cl.control->code << "  x" << cl.courses.size() << "  ";
            for (size_t i = 0; i < cl.courses.size(); ++i) out << (i ? ", " : "") << cl.courses[i];
            out << "\n";
        }
    }
}

}  // namespace dogleg
