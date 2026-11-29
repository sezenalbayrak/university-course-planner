# University Course Registration & Timetable Planner

A text-mode application written in C using ncurses, designed with the
Model–View–Controller (MVC) pattern. Students can browse courses, register
for lecture and lab groups, detect schedule conflicts automatically and
generate conflict-free timetables.

Project 1 for the Human Computer Interaction course.

## Features (planned)
- [ ] Dashboard with academic summary
- [ ] Course catalog (search, filter, sort)
- [ ] Course details with lecture/lab groups
- [ ] Registration checks (ECTS limit, capacity, prerequisite, time conflict, duplicate, group selection)
- [ ] Alternative group suggestions on conflict
- [ ] Weekly timetable with colors
- [ ] Automatic schedule generator (backtracking) with preferences
- [ ] Academic history & GPA (configurable grading system)
- [ ] Admin mode (manage courses, groups, capacities, prerequisites)
- [ ] Settings, saving & loading data

## Architecture
| Folder        | Responsibility                                   |
|---------------|--------------------------------------------------|
| `model/`      | Data structures and logic (no ncurses)           |
| `controller/` | Application flow, connects model and view        |
| `view/`       | ncurses user interface                           |
| `data/`       | Text files for saved data                        |
| `tests/`      | Model tests that run without the user interface  |

## Build & Run
Requirements: a C compiler (gcc/clang), make and ncurses.

```bash
make        # build the program
make run    # build and run
make clean  # remove compiled files
make test   # run model tests (no ncurses needed)
```