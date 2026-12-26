#pragma once

#include <string>
#include <vector>

#include "model.h"

namespace dogleg {

struct Settings {
    double climbFactor = 10.0;     // 1 m of climb counts as this many metres of running
    double timeTolerance = 0.15;   // allowed difference between estimate and target
    double paceForest = 11.0;      // winner minutes per effort-km
    double pacePark = 7.0;
    double paceSprint = 5.0;
    double doglegTurn = 150;       // direction change at a control that counts as a dog-leg
    double runTurn = 20;           // legs that change direction less than this form a "run"
    int runLegs = 3;               // ...and this many legs in a row get reported
    double nearLeg = 20;           // a leg passing closer than this to another control is risky
    int maxCrossings = 3;         // more leg crossings than this in one course is a warning
    double minGap = 0;          // min distance between controls, 0 = by terrain
};

enum class Severity { Info, Warning, Error };

struct Finding {
    Severity sev = Severity::Warning;
    std::string rule;   // short id, e.g. "time", "spacing"
    std::string text;
    int leg = -1;       // 1-based leg number when the finding is about one leg
};

struct Leg {
    int number = 0;  // 1-based
    const Control* from = nullptr;
    const Control* to = nullptr;
    double length = 0;
    double bearing = 0;
    double climb = 0;    // metres up, 0 if elevation is missing
    bool hasElevation = false;
};

struct CourseReport {
    const Course* course = nullptr;
    std::string terrain;
    std::vector<Leg> legs;
    double length = 0;
    double climb = 0;
    double shortestLeg = 0;
    double longestLeg = 0;
    double meanLeg = 0;
    double pace = 0;
    double estMinutes = 0;
    std::vector<Finding> findings;
};

struct ControlLoad {
    const Control* control = nullptr;
    std::vector<std::string> courses;  // names of courses that visit it
};

struct Report {
    const Event* event = nullptr;
    std::vector<ControlLoad> load;     // only controls used by 2+ courses, busiest first
    std::vector<CourseReport> courses;
    std::vector<Finding> eventFindings;
};

Report analyze(const Event& ev, const Settings& s);

const char* severityName(Severity s);

}  // namespace dogleg
