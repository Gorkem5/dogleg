# dogleg

Small offline tool for orienteering course setters. It reads a plain text file
with control coordinates, courses and a few obstacles, and tells you what is
wrong with the courses before you go out and hang flags: leg lengths, climb,
estimated winning time, controls too close together, dog-legs, crossing legs,
legs through cliffs, legs passing a control that belongs to someone else.

The report is plain text or a single HTML file with an SVG map per course.

## Build

Needs a C++17 compiler and CMake 3.16+. No other dependencies.

    cmake -S . -B build
    cmake --build build
    ctest --test-dir build

## Run

    build/dogleg examples/hallbacken.course
    build/dogleg --course "Yellow Short" examples/hallbacken.course
    build/dogleg --format html -o report.html examples/hallbacken.course
    build/dogleg --strict examples/clean.course     # exit code 3 on warnings/errors

Options:

    --course NAME        only report this course
    --climb-factor N     metres of running per metre of climb (default 10)
    --min-gap N          minimum distance between controls in m (default: 30 forest,
                         20 park, 15 sprint)
    --format text|html   report format (default text)
    --strict             exit with 3 if there are warnings or errors
    -o FILE              write the report to FILE instead of stdout

Exit codes: 0 ok, 1 the course file has errors, 2 bad command line, 3 findings (`--strict`).

## Example

Output for the short course of `examples/hallbacken.course` (shortened):

    == Yellow Short (M12) ==
    5 legs, 2.64 km, climb 24 m, terrain forest
    legs: shortest 259 m, longest 832 m, mean 529 m
    estimated winning time 32 min (pace 11.0 min/km), target 30 min

      leg  from  to    length  bearing  climb
        1  S1    44      832 m     29    16 m
        2  44    31      481 m    197     0 m
        ...

      warning [dogleg] leg 2: sharp turn at control 44: in on 29 out on 197 (turn 168 deg)
      info [crossing] leg 5: leg 46-F1 crosses leg 3 (31-32)

## File format

One statement per line, `#` starts a comment. Coordinates are metres (x east, y north),
`z=` is the elevation of the control in metres and is optional.

    event Hallbacken Club Champs 2026
    terrain forest                      # forest | park | sprint, event default

    start S1 120 150 z=84
    finish F1 160 110 z=82
    control 31 380 420 z=96

    obstacle cliff 900 380 960 560      # polyline, one word name, can't be crossed

    course Blue Long
    class M21
    winner 75                           # target winning time in minutes
    pace 11                             # optional, winner min per km, default by terrain
    terrain forest                      # optional, only for this course
    run S1 31 32 F1                     # can be split over several run lines

A `terrain` line directly inside a course block belongs to that course. Lines
for `event`, `start`, `control`, `finish` and `obstacle` end the block, so a
`terrain` after them is the event default again.

## What is checked

| rule | what |
| --- | --- |
| time | estimated winning time more than 15% away from `winner` |
| spacing | two controls closer than the minimum |
| duplicate | same code defined twice (error if at different places) |
| unused | control not used by any course (info) |
| zero-leg | a leg with no length (error) |
| dogleg | turn of 150 degrees or more at a control |
| straight-run | 3+ legs in a row that change direction less than 20 degrees (info) |
| crossing | non adjacent legs of one course crossing; warning above 3 |
| obstacle | straight line of a leg crosses an obstacle |
| near-control | a leg passes less than 20 m from a control that is not its own |

There is also a table of controls shared between courses.

Estimated time = (length + climb factor * climb) / 1000 * pace.

## Known limitations

- Climb only comes from the elevation of the controls, so it is a lower bound
  (a leg over a hill between two controls at the same height counts as flat).
- Legs are straight lines. There is no route choice, a leg that crosses a cliff is
  only flagged, nobody calculates the way around (see issue #10).
- Spacing uses the event terrain, not the terrain of a course (issue #21).
- A leg that just touches an obstacle (control on the fence line) is not flagged.
- Pace per terrain is a rough guess for elite winners; set `pace` per course.
- The HTML map is fitted into one box for the whole event, a small course on a big
  map will be small.

## License

MIT
