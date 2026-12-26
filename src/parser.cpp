#include "parser.h"

#include <cmath>
#include <cstdlib>
#include <sstream>

namespace dogleg {

static std::string trim(const std::string& s) {
    size_t a = s.find_first_not_of(" \t\r\n");
    if (a == std::string::npos) return "";
    size_t b = s.find_last_not_of(" \t\r\n");
    return s.substr(a, b - a + 1);
}

static std::vector<std::string> splitWords(const std::string& s) {
    std::istringstream is(s);
    std::vector<std::string> out;
    std::string w;
    while (is >> w) out.push_back(w);
    return out;
}

static bool toNumber(const std::string& s, double& out) {
    if (s.empty()) return false;
    char* end = nullptr;
    out = std::strtod(s.c_str(), &end);
    return end && *end == '\0' && std::isfinite(out);
}

static std::string restOfLine(const std::string& line, const std::string& keyword) {
    return trim(line.substr(line.find(keyword) + keyword.size()));
}

ParseResult parseEvent(std::istream& in) {
    ParseResult res;
    Event& ev = res.event;
    auto err = [&](int line, const std::string& m) { res.errors.push_back({line, m}); };

    std::string raw;
    int lineNo = 0;
    Course* cur = nullptr;  // course block we are inside, if any

    while (std::getline(in, raw)) {
        ++lineNo;
        std::string line = raw;
        size_t hash = line.find('#');
        if (hash != std::string::npos) line = line.substr(0, hash);
        line = trim(line);
        if (line.empty()) continue;

        auto w = splitWords(line);
        const std::string& kw = w[0];

        // these lines are event level, so they end the current course block
        if (kw == "event" || kw == "start" || kw == "control" || kw == "finish" || kw == "obstacle") cur = nullptr;

        if (kw == "event") {
            ev.name = restOfLine(line, "event");
        } else if (kw == "terrain") {
            if (w.size() != 2 || (w[1] != "forest" && w[1] != "park" && w[1] != "sprint")) {
                err(lineNo, "terrain must be forest, park or sprint");
                continue;
            }
            if (cur) cur->terrain = w[1];
            else ev.terrain = w[1];
        } else if (kw == "start" || kw == "control" || kw == "finish") {
            if (w.size() < 4) {
                err(lineNo, kw + " needs: code x y [z=elevation]");
                continue;
            }
            Control c;
            c.line = lineNo;
            c.code = w[1];
            c.kind = kw == "start" ? Kind::Start : kw == "finish" ? Kind::Finish : Kind::Control;
            if (!toNumber(w[2], c.pos.x) || !toNumber(w[3], c.pos.y)) {
                err(lineNo, "bad coordinates for " + c.code);
                continue;
            }
            bool bad = false;
            for (size_t i = 4; i < w.size(); ++i) {
                if (w[i].rfind("z=", 0) == 0) {
                    double z;
                    if (!toNumber(w[i].substr(2), z)) {
                        err(lineNo, "bad elevation '" + w[i] + "'");
                        bad = true;
                    } else {
                        c.z = z;
                    }
                } else {
                    err(lineNo, "unexpected '" + w[i] + "'");
                    bad = true;
                }
            }
            if (bad) continue;
            // duplicate codes are kept on purpose (find() returns the first one),
            // the analyzer reports them
            ev.controls.push_back(c);
        } else if (kw == "obstacle") {
            // obstacle name x y x y ...
            if (w.size() < 6 || (w.size() - 2) % 2 != 0) {
                err(lineNo, "obstacle needs a name and at least two x y pairs");
                continue;
            }
            Obstacle o;
            o.name = w[1];
            o.line = lineNo;
            bool bad = false;
            for (size_t i = 2; i + 1 < w.size(); i += 2) {
                Point p;
                if (!toNumber(w[i], p.x) || !toNumber(w[i + 1], p.y)) {
                    bad = true;
                    break;
                }
                o.pts.push_back(p);
            }
            if (bad) {
                err(lineNo, "bad coordinate in obstacle " + o.name);
                continue;
            }
            ev.obstacles.push_back(o);
        } else if (kw == "course") {
            Course c;
            c.name = restOfLine(line, "course");
            c.line = lineNo;
            if (c.name.empty()) {
                err(lineNo, "course needs a name");
                continue;
            }
            ev.courses.push_back(c);
            cur = &ev.courses.back();
        } else if (kw == "class" || kw == "winner" || kw == "pace" || kw == "run") {
            if (!cur) {
                err(lineNo, "'" + kw + "' outside of a course block");
                continue;
            }
            if (kw == "class") {
                cur->klass = restOfLine(line, "class");
            } else if (kw == "winner") {
                double m;
                if (w.size() != 2 || !toNumber(w[1], m) || m <= 0) {
                    err(lineNo, "winner needs a number of minutes");
                    continue;
                }
                cur->winnerMinutes = m;
            } else if (kw == "pace") {
                double p;
                if (w.size() != 2 || !toNumber(w[1], p) || p <= 0) {
                    err(lineNo, "pace needs minutes per km");
                    continue;
                }
                cur->pace = p;
            } else {
                for (size_t i = 1; i < w.size(); ++i) cur->codes.push_back(w[i]);
            }
        } else {
            err(lineNo, "unknown keyword '" + kw + "'");
        }
    }

    // courses must refer to known controls, start with a start and end with a finish
    for (auto& c : ev.courses) {
        if (c.codes.size() < 2) {
            err(c.line, "course '" + c.name + "' needs at least a start and a finish");
            continue;
        }
        for (size_t i = 0; i < c.codes.size(); ++i) {
            const Control* k = ev.find(c.codes[i]);
            if (!k) {
                err(c.line, "course '" + c.name + "' uses unknown control " + c.codes[i]);
                continue;
            }
            if (i == 0 && k->kind != Kind::Start)
                err(c.line, "course '" + c.name + "' does not begin at a start");
            if (i + 1 == c.codes.size() && k->kind != Kind::Finish)
                err(c.line, "course '" + c.name + "' does not end at a finish");
        }
    }
    return res;
}

ParseResult parseEventString(const std::string& text) {
    std::istringstream is(text);
    return parseEvent(is);
}

}  // namespace dogleg
