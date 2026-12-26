#include <fstream>
#include <iostream>

#include "parser.h"

int main(int argc, char** argv) {
    if (argc < 2) {
        std::cerr << "usage: dogleg <file.course>\n";
        return 2;
    }
    std::ifstream f(argv[1]);
    if (!f) {
        std::cerr << "dogleg: cannot open " << argv[1] << "\n";
        return 2;
    }
    auto res = dogleg::parseEvent(f);
    for (auto& e : res.errors) std::cerr << argv[1] << ":" << e.line << ": " << e.msg << "\n";
    if (!res.ok()) return 1;

    std::cout << res.event.name << ": " << res.event.controls.size() << " controls, "
              << res.event.courses.size() << " courses\n";
    return 0;
}
