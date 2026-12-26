#pragma once

#include <map>
#include <optional>
#include <string>
#include <vector>

namespace dogleg {

struct Point {
    double x = 0;
    double y = 0;
};

enum class Kind { Start, Control, Finish };

struct Control {
    std::string code;
    Kind kind = Kind::Control;
    Point pos;
    std::optional<double> z;  // elevation in metres, optional
    int line = 0;
};

struct Obstacle {
    std::string name;
    std::vector<Point> pts;
    int line = 0;
};

struct Course {
    std::string name;
    std::string klass;      // M21, W16, ...
    std::string terrain;    // empty = use event default
    double winnerMinutes = 0;  // 0 = not given
    double pace = 0;           // winner min per effort-km, 0 = terrain default
    std::vector<std::string> codes;
    int line = 0;
};

struct Event {
    std::string name;
    std::string terrain = "forest";
    std::vector<Control> controls;
    std::vector<Obstacle> obstacles;
    std::vector<Course> courses;

    const Control* find(const std::string& code) const {
        for (const auto& c : controls)
            if (c.code == code) return &c;
        return nullptr;
    }
};

struct ParseError {
    int line = 0;
    std::string msg;
};

}  // namespace dogleg
