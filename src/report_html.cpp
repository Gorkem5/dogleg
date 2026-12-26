#include <algorithm>
#include <cstdio>
#include <set>

#include "report.h"

namespace dogleg {

static std::string esc(const std::string& s) {
    std::string out;
    for (char ch : s) {
        switch (ch) {
            case '&': out += "&amp;"; break;
            case '<': out += "&lt;"; break;
            case '>': out += "&gt;"; break;
            case '"': out += "&quot;"; break;
            case '\'': out += "&#39;"; break;
            default: out += ch;
        }
    }
    return out;
}

static std::string num(double v, const char* f = "%.1f") {
    char buf[64];
    std::snprintf(buf, sizeof buf, f, v);
    return buf;
}

static const char* kCss = R"(
body { font-family: system-ui, sans-serif; max-width: 62rem; margin: 2rem auto; padding: 0 1rem; color: #222; }
h1 { font-size: 1.5rem; } h2 { font-size: 1.2rem; margin-top: 2.5rem; border-bottom: 1px solid #ccc; }
table { border-collapse: collapse; font-size: 0.9rem; } td, th { padding: 2px 10px; text-align: right; }
th { border-bottom: 1px solid #888; } td.l, th.l { text-align: left; }
tr.bad td { background: #fde8e4; }
.sev-warning { color: #b3410a; } .sev-error { color: #b00020; font-weight: bold; } .sev-info { color: #555; }
ul.findings { padding-left: 1.2rem; } .meta { color: #555; }
svg { border: 1px solid #ccc; background: #fbfbf6; max-width: 100%; height: auto; }
.leg { stroke: #b0189a; stroke-width: 2; fill: none; opacity: 0.85; }
.leg.bad { stroke: #d6420f; stroke-width: 3; stroke-dasharray: 6 3; }
.ctl { stroke: #b0189a; stroke-width: 2; fill: none; } .other { fill: #aaa; }
.lbl { font-size: 11px; fill: #7a0f6b; } .lbl-other { font-size: 9px; fill: #888; }
.obst { stroke: #222; stroke-width: 3; fill: none; stroke-linecap: round; }
)";

namespace {
struct View {
    double minx, miny, maxx, maxy;
    double scale;
    double margin;
    double width, height;
    double X(double x) const { return margin + (x - minx) * scale; }
    double Y(double y) const { return margin + (maxy - y) * scale; }
};

View makeView(const Event& ev) {
    View v{};
    bool first = true;
    auto add = [&](const Point& p) {
        if (first) {
            v.minx = v.maxx = p.x;
            v.miny = v.maxy = p.y;
            first = false;
        }
        v.minx = std::min(v.minx, p.x);
        v.maxx = std::max(v.maxx, p.x);
        v.miny = std::min(v.miny, p.y);
        v.maxy = std::max(v.maxy, p.y);
    };
    for (auto& c : ev.controls) add(c.pos);
    for (auto& o : ev.obstacles)
        for (auto& p : o.pts) add(p);
    v.margin = 30;
    // extents can be 0 (everything on one line), and very tall maps should not get huge
    double w = std::max(v.maxx - v.minx, 1.0);
    double h = std::max(v.maxy - v.miny, 1.0);
    v.scale = std::min((800 - 2 * v.margin) / w, (1000 - 2 * v.margin) / h);
    v.width = w * v.scale + 2 * v.margin;
    v.height = h * v.scale + 2 * v.margin;
    return v;
}

// legs that have a warning or error attached
std::set<int> badLegsOf(const CourseReport& cr) {
    std::set<int> bad;
    for (auto& f : cr.findings)
        if (f.leg > 0 && f.sev != Severity::Info) bad.insert(f.leg);
    return bad;
}

void drawMap(const Event& ev, const CourseReport& cr, const View& v, std::ostream& out) {
    std::set<int> badLegs = badLegsOf(cr);
    std::set<std::string> inCourse(cr.course->codes.begin(), cr.course->codes.end());

    out << "<svg viewBox=\"0 0 " << num(v.width) << " " << num(v.height) << "\" width=\"" << num(v.width)
        << "\" role=\"img\" aria-label=\"map of " << esc(cr.course->name) << "\">\n";

    for (auto& o : ev.obstacles) {
        out << "<polyline class=\"obst\" points=\"";
        for (auto& p : o.pts) out << num(v.X(p.x)) << "," << num(v.Y(p.y)) << " ";
        out << "\"><title>" << esc(o.name) << "</title></polyline>\n";
    }
    // controls from other courses, small and grey
    for (auto& c : ev.controls) {
        if (inCourse.count(c.code)) continue;
        out << "<circle class=\"other\" cx=\"" << num(v.X(c.pos.x)) << "\" cy=\"" << num(v.Y(c.pos.y))
            << "\" r=\"2.5\"/><text class=\"lbl-other\" x=\"" << num(v.X(c.pos.x) + 4) << "\" y=\""
            << num(v.Y(c.pos.y) - 4) << "\">" << esc(c.code) << "</text>\n";
    }
    for (auto& l : cr.legs) {
        out << "<line class=\"leg" << (badLegs.count(l.number) ? " bad" : "") << "\" x1=\""
            << num(v.X(l.from->pos.x)) << "\" y1=\"" << num(v.Y(l.from->pos.y)) << "\" x2=\""
            << num(v.X(l.to->pos.x)) << "\" y2=\"" << num(v.Y(l.to->pos.y)) << "\"><title>leg " << l.number
            << ": " << num(l.length, "%.0f") << " m</title></line>\n";
    }
    for (auto& l : cr.legs) {
        const Control* c = l.to;
        double x = v.X(c->pos.x), y = v.Y(c->pos.y);
        if (c->kind == Kind::Finish) {
            out << "<circle class=\"ctl\" cx=\"" << num(x) << "\" cy=\"" << num(y) << "\" r=\"6\"/>"
                << "<circle class=\"ctl\" cx=\"" << num(x) << "\" cy=\"" << num(y) << "\" r=\"9\"/>\n";
        } else {
            out << "<circle class=\"ctl\" cx=\"" << num(x) << "\" cy=\"" << num(y) << "\" r=\"8\"/>"
                << "<text class=\"lbl\" x=\"" << num(x + 10) << "\" y=\"" << num(y - 8) << "\">" << esc(c->code)
                << "</text>\n";
        }
    }
    if (!cr.legs.empty()) {
        const Control* s = cr.legs[0].from;
        double x = v.X(s->pos.x), y = v.Y(s->pos.y);
        out << "<polygon class=\"ctl\" points=\"" << num(x) << "," << num(y - 10) << " " << num(x - 9) << ","
            << num(y + 6) << " " << num(x + 9) << "," << num(y + 6) << "\"/>\n";
    }
    out << "</svg>\n";
}
}  // namespace

void renderHtml(const Report& rep, std::ostream& out) {
    const Event& ev = *rep.event;
    View v = makeView(ev);

    out << "<!DOCTYPE html>\n<html lang=\"en\">\n<head>\n<meta charset=\"utf-8\">\n<title>dogleg: "
        << esc(ev.name.empty() ? "course report" : ev.name) << "</title>\n<style>" << kCss
        << "</style>\n</head>\n<body>\n";
    out << "<h1>" << esc(ev.name.empty() ? "(unnamed event)" : ev.name) << "</h1>\n";
    out << "<p class=\"meta\">" << ev.controls.size() << " controls, " << ev.courses.size() << " courses, "
        << ev.obstacles.size() << " obstacles</p>\n";

    if (!rep.eventFindings.empty()) {
        out << "<ul class=\"findings\">\n";
        for (auto& f : rep.eventFindings)
            out << "<li class=\"sev-" << severityName(f.sev) << "\">" << severityName(f.sev) << " [" << esc(f.rule)
                << "] " << esc(f.text) << "</li>\n";
        out << "</ul>\n";
    }

    for (auto& cr : rep.courses) {
        out << "<h2>" << esc(cr.course->name);
        if (!cr.course->klass.empty()) out << " (" << esc(cr.course->klass) << ")";
        out << "</h2>\n";
        out << "<p>" << cr.legs.size() << " legs, " << num(cr.length / 1000.0, "%.2f") << " km, climb "
            << num(cr.climb, "%.0f") << " m, terrain " << esc(cr.terrain) << "<br>legs: shortest "
            << num(cr.shortestLeg, "%.0f") << " m, longest " << num(cr.longestLeg, "%.0f") << " m, mean "
            << num(cr.meanLeg, "%.0f") << " m<br>estimated winning time <b>" << num(cr.estMinutes, "%.0f")
            << " min</b> (pace " << num(cr.pace) << " min/km)";
        if (cr.course->winnerMinutes > 0) out << ", target " << num(cr.course->winnerMinutes, "%.0f") << " min";
        out << "</p>\n";

        drawMap(ev, cr, v, out);

        out << "<p class=\"meta\">purple: legs, red dashed: legs with warnings, grey: controls of other courses, "
               "thick black: obstacles</p>\n";
        std::set<int> badLegs = badLegsOf(cr);

        out << "<table>\n<tr><th>leg</th><th class=\"l\">from</th><th class=\"l\">to</th><th>length</th>"
               "<th>bearing</th><th>climb</th></tr>\n";
        for (auto& l : cr.legs) {
            out << "<tr" << (badLegs.count(l.number) ? " class=\"bad\"" : "") << "><td>" << l.number
                << "</td><td class=\"l\">" << esc(l.from->code) << "</td><td class=\"l\">" << esc(l.to->code)
                << "</td><td>" << num(l.length, "%.0f") << " m</td><td>" << num(l.bearing, "%.0f") << "</td><td>"
                << (l.hasElevation ? num(l.climb, "%.0f") + " m" : std::string("-")) << "</td></tr>\n";
        }
        out << "</table>\n";

        if (cr.findings.empty()) {
            out << "<p>No findings.</p>\n";
        } else {
            out << "<ul class=\"findings\">\n";
            for (auto& f : cr.findings) {
                out << "<li class=\"sev-" << severityName(f.sev) << "\">" << severityName(f.sev) << " ["
                    << esc(f.rule) << "] ";
                if (f.leg > 0) out << "leg " << f.leg << ": ";
                out << esc(f.text) << "</li>\n";
            }
            out << "</ul>\n";
        }
    }

    if (!rep.load.empty()) {
        out << "<h2>Control load</h2>\n<table>\n<tr><th class=\"l\">control</th><th>courses</th>"
               "<th class=\"l\">used by</th></tr>\n";
        for (auto& cl : rep.load) {
            out << "<tr><td class=\"l\">" << esc(cl.control->code) << "</td><td>" << cl.courses.size()
                << "</td><td class=\"l\">";
            for (size_t i = 0; i < cl.courses.size(); ++i) out << (i ? ", " : "") << esc(cl.courses[i]);
            out << "</td></tr>\n";
        }
        out << "</table>\n";
    }
    out << "</body>\n</html>\n";
}

}  // namespace dogleg
