#include <cstdlib>
#include <cstring>
#include <fstream>
#include <iostream>

#include "analyze.h"
#include "parser.h"
#include "report.h"

static void usage() {
    std::cerr << "usage: dogleg [options] <file.course>\n"
                 "  --course NAME        only report this course\n"
                 "  --climb-factor N     metres of running per metre of climb (default 10)\n"
                 "  --min-gap N          minimum distance between controls in m (default by terrain)\n"
                 "  --format text|html   report format (default text)\n"
                 "  --strict             exit with 3 if there are warnings or errors\n"
                 "  -o FILE              write the report to FILE instead of stdout\n";
}

int main(int argc, char** argv) {
    dogleg::Settings settings;
    std::string path, outPath, only, format = "text";
    bool strict = false;

    for (int i = 1; i < argc; ++i) {
        std::string a = argv[i];
        auto need = [&](const char* what) -> const char* {
            if (i + 1 >= argc) {
                std::cerr << "dogleg: " << what << " needs a value\n";
                std::exit(2);
            }
            return argv[++i];
        };
        if (a == "--course") only = need("--course");
        else if (a == "--climb-factor") {
            const char* v = need("--climb-factor");
            char* end = nullptr;
            double d = std::strtod(v, &end);
            if (*end != '\0' || !(d >= 0)) {
                std::cerr << "dogleg: bad --climb-factor '" << v << "'\n";
                return 2;
            }
            settings.climbFactor = d;
        }
        else if (a == "--min-gap") {
            const char* v = need("--min-gap");
            char* end = nullptr;
            double d = std::strtod(v, &end);
            if (*end != '\0' || !(d > 0)) {
                std::cerr << "dogleg: bad --min-gap '" << v << "'\n";
                return 2;
            }
            settings.minGap = d;
        }
        else if (a == "--format") {
            format = need("--format");
            if (format != "text" && format != "html") {
                std::cerr << "dogleg: --format must be text or html\n";
                return 2;
            }
        }
        else if (a == "--strict") strict = true;
        else if (a == "-o") outPath = need("-o");
        else if (a == "-h" || a == "--help") { usage(); return 0; }
        else if (!a.empty() && a[0] == '-') {
            std::cerr << "dogleg: unknown option " << a << "\n";
            usage();
            return 2;
        } else path = a;
    }
    if (path.empty()) {
        usage();
        return 2;
    }

    std::ifstream f(path);
    if (!f) {
        std::cerr << "dogleg: cannot open " << path << "\n";
        return 2;
    }
    auto res = dogleg::parseEvent(f);
    for (auto& e : res.errors) std::cerr << path << ":" << e.line << ": " << e.msg << "\n";
    if (!res.ok()) return 1;

    auto report = dogleg::analyze(res.event, settings);

    // analyse everything (unused controls etc. need all courses), only filter what we print
    if (!only.empty()) {
        auto& cs = report.courses;
        for (size_t i = 0; i < cs.size();) {
            if (cs[i].course->name != only) cs.erase(cs.begin() + i);
            else ++i;
        }
        if (cs.empty()) {
            std::cerr << "dogleg: no course called '" << only << "'\n";
            return 2;
        }
        // keep the load rows that involve this course
        auto& ld = report.load;
        for (size_t i = 0; i < ld.size();) {
            bool involved = false;
            for (auto& n : ld[i].courses)
                if (n == only) involved = true;
            if (!involved) ld.erase(ld.begin() + i);
            else ++i;
        }
    }

    auto render = [&](std::ostream& os) {
        if (format == "html") dogleg::renderHtml(report, os);
        else dogleg::renderText(report, os);
    };
    if (outPath.empty()) {
        render(std::cout);
    } else {
        std::ofstream out(outPath);
        if (!out) {
            std::cerr << "dogleg: cannot write " << outPath << "\n";
            return 2;
        }
        render(out);
    }

    if (strict) {
        auto serious = [](const std::vector<dogleg::Finding>& v) {
            for (auto& f : v)
                if (f.sev != dogleg::Severity::Info) return true;
            return false;
        };
        bool any = serious(report.eventFindings);
        for (auto& c : report.courses) any = any || serious(c.findings);
        if (any) return 3;
    }
    return 0;
}
