#include <sstream>

#include "../src/analyze.h"
#include "../src/parser.h"
#include "../src/report.h"
#include "testing.h"

using namespace dogleg;

static std::string htmlFor(const std::string& text) {
    auto p = parseEventString(text);
    CHECK(p.ok());
    auto rep = analyze(p.event, Settings{});
    std::ostringstream os;
    renderHtml(rep, os);
    return os.str();
}

static const char* kSimple = R"(
event Nightrun <b>2026</b> & friends
start S 0 0
control 1 300 200
finish F 600 0
course A "quoted" <i>
winner 5
run S 1 F
)";

TEST(html_has_svg_and_tables) {
    std::string h = htmlFor(kSimple);
    CHECK(h.find("<svg") != std::string::npos);
    CHECK(h.find("</svg>") != std::string::npos);
    CHECK(h.find("<table>") != std::string::npos);
    CHECK(h.rfind("</html>") != std::string::npos);
}

TEST(html_escapes_names) {
    std::string h = htmlFor(kSimple);
    CHECK(h.find("<b>2026</b>") == std::string::npos);
    CHECK(h.find("&lt;b&gt;2026&lt;/b&gt; &amp; friends") != std::string::npos);
    CHECK(h.find("&quot;quoted&quot; &lt;i&gt;") != std::string::npos);
}

TEST(html_straight_vertical_course_has_sane_numbers) {
    // ("info" is a legit word in the output, so look for inf as a number)
    auto bad = [](const std::string& h) {
        return h.find("nan") != std::string::npos || h.find("inf\"") != std::string::npos ||
               h.find("inf,") != std::string::npos || h.find("inf ") != std::string::npos;
    };
    CHECK(!bad(htmlFor("start S 100 0\nfinish F 100 500\ncourse A\nrun S F\n")));
    CHECK(!bad(htmlFor("start S 0 0\nfinish F 500 0\ncourse A\nrun S F\n")));
}

TEST(html_marks_bad_legs) {
    // leg 1 is a 180 degree dog-leg turn
    std::string h = htmlFor(
        "start S 0 0\ncontrol 1 0 300\ncontrol 2 10 20\nfinish F 400 0\n"
        "course A\nrun S 1 2 F\n");
    CHECK(h.find("class=\"leg bad\"") != std::string::npos);
    CHECK(h.find("<tr class=\"bad\">") != std::string::npos);
}
