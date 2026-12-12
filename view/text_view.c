/* text_view.c
   Draws the application with ncurses and turns key presses into actions.
   This is the only file that uses ncurses. */
#include <ncurses.h>
#include <string.h>
#include "text_view.h"

static const char *MENU_LABELS[MENU_ITEM_COUNT] = { "Course Catalogue", "Weekly Timetable", "Schedule Generator", "Academic History", "Admin Mode", "Settings", "Save and Quit" };

static const char *SCREEN_TITLES[8] = { "Dashboard", "Course Catalogue", "Course Details", "Weekly Timetable", "Schedule Generator", "Academic History", "Admin Mode", "Settings" };

static const char *SORT_NAMES[3] = { "Code", "Name", "ECTS" };

static const char *COURSE_TYPE_NAMES[2] = { "Mandatory", "Elective" };

static const char *PREFERENCE_LABELS[4] = { "Avoid morning classes", "Minimize gaps", "Maximize free days", "Keep Friday free" };

static const char *SETTING_LABELS[5] = { "Colors in timetable and history", "ASCII art on the start screen", "Default catalogue sort order", "Ask before dropping a course", "Save automatically after each change" };

#define TIMETABLE_FIRST_HOUR 8 /* İlk satırın sabiti */
#define TIMETABLE_HOURS 11 /* Satır sayısı */
#define TIMETABLE_DAYS 5 /* Sütun sayısı */

#define LOGO_LINES 5
static const char *LOGO[LOGO_LINES] = {
    "  ____                            ____  _",
    " / ___|___  _   _ _ __ ___  ___  |  _ \\| | __ _ _ __  _ __   ___ _ __",
    "| |   / _ \\| | | | '__/ __|/ _ \\ | |_) | |/ _` | '_ \\| '_ \\ / _ \\ '__|",
    "| |__| (_) | |_| | |  \\__ \\  __/ |  __/| | (_| | | | | | | |  __/ |",
    " \\____\\___/ \\__,_|_|  |___/\\___| |_|   |_|\\__,_|_| |_|_| |_|\\___|_|",
};

#define COURSE_COLORS 6
#define CONFLICT_COLOR 7

/* Starts ncurses: no line buffering, no echo, arrow keys on,
   cursor hidden, colours if the terminal supports them. */
static bool textInit(void) {
    initscr();              /* Start ncurses mode */
    cbreak();               /* Read keys immediately, without waiting for Enter */
    noecho();               /* Do not print pressed keys on the screen */
    keypad(stdscr, TRUE);   /* Enable arrow keys and function keys */
    curs_set(0);            /* Hide the cursor */

    if (has_colors()){
        start_color();
        init_pair(1, COLOR_BLACK, COLOR_CYAN);
        init_pair(2, COLOR_BLACK, COLOR_GREEN);
        init_pair(3, COLOR_BLACK, COLOR_YELLOW);
        init_pair(4, COLOR_BLACK, COLOR_MAGENTA);
        init_pair(5, COLOR_BLACK, COLOR_BLUE);
        init_pair(6, COLOR_BLACK, COLOR_WHITE);
        init_pair(CONFLICT_COLOR, COLOR_WHITE, COLOR_RED);
    }
    return true;
}

static void textShutdown(void) {
    endwin();
}

static Action textGetAction(void) {
    int key = getch();

    switch (key){
        case KEY_UP: return ACTION_UP;
        case KEY_DOWN: return ACTION_DOWN;
        case KEY_LEFT: return ACTION_LEFT;
        case KEY_RIGHT: return ACTION_RIGHT;
        case KEY_ENTER: case '\n': return ACTION_SELECT;
        case 'b': case 27: return ACTION_BACK;
        case 'q': return ACTION_QUIT;
        case '/': return ACTION_SEARCH;
        case 'f': return ACTION_FILTER;
        case 'a': return ACTION_TOGGLE_AVAILABLE;
        case 's': return ACTION_SORT;
        case 'r': return ACTION_REGISTER;
        case 'd': return ACTION_DROP;
        case 'g': return ACTION_GENERATE;
        case 'n': return ACTION_ADD;
        case 'e': return ACTION_EDIT;
        case 'x': return ACTION_DELETE;
        case 'p': return ACTION_EXPORT;
        case '?': return ACTION_HELP;
        default: return ACTION_NONE;
    }
}

/* Draws the dashboard menu, the selected row highlighted. */
static void drawDashboard(const AppState *appState) {
    int top = 2;

    if (appState->settings.showAsciiArt){
        attron(A_BOLD);
        for (int j = 0; j < LOGO_LINES; j++){
            mvprintw(1+j, 2, "%s", LOGO[j]);
        }
        attroff(A_BOLD);
        top = 1+LOGO_LINES+1;
    }

    for (int i = 0; i < MENU_ITEM_COUNT; i++){
            if (i == appState->menuRow){
                attron(A_REVERSE);
            }
            mvprintw(top+i, 4, "%s", MENU_LABELS[i]);
            attroff(A_REVERSE);
    }

    mvprintw(top, 30, "Student:  %s", appState->student.name);
    mvprintw(top+1, 30, "Semester: %s", appState->student.semester);
    mvprintw(top+2, 30, "Courses:  %d registered, %d / %d ECTS", appState->student.registrationCount, getRegisteredEcts(&appState->student, &appState->catalogue), getEctsLimit(&appState->student));
    mvprintw(top+3, 30, "GPA:      %.2f", calculateGpa(&appState->student));
}

/* Draws the catalogue screen: the current search / filter / sort
   settings, a table of the visible courses with the selected row
   highlighted, and a key help line. */
static void drawCatalogue(const AppState *appState) {
    mvprintw(1, 2, "Search: %s   Type: %s   Only available: %s   Sort: %s", appState->filter.search, appState->filter.courseType == -1 ? "All" : COURSE_TYPE_NAMES[appState->filter.courseType], appState->filter.onlyAvailable == true ? "on" : "off", SORT_NAMES[appState->sortField]);
    attron(A_BOLD);
    mvprintw(3, 2, "%-8s %-34s %4s  %-10s %s", "CODE", "NAME", "ECTS", "TYPE", "STATUS");
    attroff(A_BOLD);

    if (appState->visibleCourses.courseCount == 0){
        mvprintw(4, 2, "No courses match. Press / to change the search or f / a to change the filters.");
    }
    else{
        for (int i = 0; i < appState->visibleCourses.courseCount; i++){
            const Course *course = &appState->catalogue.courses[appState->visibleCourses.courseNumbers[i]];
            if (i == appState->selectedRow){
                attron(A_REVERSE);
            }
            mvprintw(4+i, 2, "%-8s %-34s %4d  %-10s %s", course->code, course->name, course->ects, COURSE_TYPE_NAMES[course->type], courseHasFreePlace(course) ? "Open" : "Full");
            attroff(A_REVERSE);
        }
    }
    mvprintw(LINES-2, 2, "%d courses   [/] search  [f] type  [a] available  [s] sort  [Enter] details  [b] back", appState->visibleCourses.courseCount);
}

/* Draws the course details screen: course information, prerequisites
   (passed or missing), registration status, and a table of all groups
   with their places and times. */
static void drawDetails(const AppState *appState) {
        const Course *course = &appState->catalogue.courses[appState->detailCourse];

        attron(A_BOLD);
        mvprintw(2, 2, "%s  %s", course->code, course->name);
        attroff(A_BOLD);

        mvprintw(3, 2, "Teacher: %s   ECTS: %d   Type: %s", course->teacher, course->ects, COURSE_TYPE_NAMES[course->type]);

        mvprintw(4, 2, "Prerequisites: ");
        if(course->prereqCount == 0){
            printw("none");
        }
        else{
            for (int i = 0; i < course->prereqCount; i++){
                printw("%s (%s)", course->prereq[i], hasPassedCourse(&appState->student, course->prereq[i]) ? "passed" : "missing");
            }
        }

        mvprintw(5, 2, "Status: %-16s Your ECTS: %d / %d", isRegistered(&appState->student, course->code) ? "registered" : "not registered", getRegisteredEcts(&appState->student, &appState->catalogue), getEctsLimit(&appState->student));

        mvprintw(7, 2, "    %-12s  %-8s  %-8s  %s", "GROUP", "TYPE", "PLACES", "TIMES");
        for (int i = 0; i < course->groupCount; i++){
            const Group *group = &course->groups[i];

            char places[12];
            if (isGroupFull(group)){
                snprintf(places, sizeof(places), "FULL");
            }
            else{
                snprintf(places, sizeof(places), "%d/%d", group->stuCount, group->quota);
            }

            if (i == appState->selectedGroup){
                attron(A_REVERSE);
            }

            mvprintw(8+i, 2, "%s %-12s  %-8s  %-8s  ", (i == appState->chosenLecture || i == appState->chosenLab) ? "[x]" : "[ ]", group->name, group->type == GROUP_LECTURE ? "Lecture" : "Lab", places);

            for (int j = 0; j < group->timeSlotCount; j++){
                char start[TIME_TEXT_LENGTH];
                char end[TIME_TEXT_LENGTH];
                formatTime(group->timeSlots[j].startTime, start);
                formatTime(group->timeSlots[j].endTime, end);
                printw("%s %s-%s  ", dayToString(group->timeSlots[j].day), start, end);
            }

            attroff(A_REVERSE);

            mvprintw(LINES-2, 2, "[Up/Down] move  [Enter] choose group  [r] register  [d] drop  [b] back");
        }
}

/* Marks every hour of a group's time slots in the grid with the course code.
   count[day][hour] says how many courses use that cell (2 or more = conflict). */
static void markGroup(const Group *group, const char *code, const char *codes[TIMETABLE_DAYS][TIMETABLE_HOURS], int count[TIMETABLE_DAYS][TIMETABLE_HOURS], int registrationIndex, int owner[TIMETABLE_DAYS][TIMETABLE_HOURS]) {
    for (int j = 0; j < group->timeSlotCount; j++){
        TimeSlot slot = group->timeSlots[j]; /* Fonksiyona 2 boyutlu dizi verince içindekileri değiştirebilir, & gereksiz.*/
        int hour = slot.startTime;
        
        while (hour < slot.endTime){
            int row = hour/60-TIMETABLE_FIRST_HOUR;
            if (row >= 0 && row < TIMETABLE_HOURS){
                codes[slot.day][row] = code;
                count[slot.day][row]++;
                owner[slot.day][row] = registrationIndex;
            }
            hour += 60;
        }
    }
}

/* Draws the weekly timetable of the registered courses: one column per
   day, one row per hour. Cells used by two courses show CONFLICT. */
static void drawTimeTable(const AppState *appState) {
    const char *codes[TIMETABLE_DAYS][TIMETABLE_HOURS] = {0};
    int count[TIMETABLE_DAYS][TIMETABLE_HOURS] = {0};
    int owner[TIMETABLE_DAYS][TIMETABLE_HOURS] = {0}; /* Her hücrede, o hücreyi kullanan kaydın index'i */

    for (int i = 0; i < appState->student.registrationCount; i++){
        const Registration *reg = &appState->student.registrations[i];
        const Course *course = findCourseByCode(&appState->catalogue, reg->courseCode);
        if (course == NULL){
            continue; /* Katalogda yok, atla */
        }
        markGroup(&course->groups[reg->lectureGroup], course->code, codes, count, i, owner);
        if (reg->labGroup != -1){
            markGroup(&course->groups[reg->labGroup], course->code, codes, count, i, owner);
        }
    }

    /* Share the terminal width between the five days */
    int colWidth = (COLS-9) / TIMETABLE_DAYS; 

    /* Day names */
    for (int d = 0; d < TIMETABLE_DAYS; d++){
        mvprintw(2, 9+d*colWidth, "%s", dayToString(d));
    }

    /* Colours are used only if the terminal supports them and the user wants them */
    bool useColors = has_colors() && appState->settings.colorsEnabled;

    /* One row per hour: the time, then each day's cell */
    for (int h = 0; h < TIMETABLE_HOURS; h++){
        int y = 3+h;
        mvprintw(y, 2, "%02d:00", TIMETABLE_FIRST_HOUR+h);
        for (int d = 0; d < TIMETABLE_DAYS; d++){
            int x = 9+d*colWidth;
            int pair;
            const char *text;
            if (count[d][h] > 1){
                pair = CONFLICT_COLOR;
                text = "CONFLICT";
            }
            else if (count[d][h] == 1){
                pair = owner[d][h]%COURSE_COLORS+1;
                text = codes[d][h];
            }
            else{
                continue;
            }

            if (useColors){
                attron(COLOR_PAIR(pair));
            }
            mvprintw(y, x, "%-*s", colWidth-1, text);
            if (useColors){
                attroff(COLOR_PAIR(pair));
            }
        }
    }

    /* Summary and keys */
    mvprintw(LINES-2, 2, "Registered: %d / %d ECTS     [p] export  [b] back", getRegisteredEcts(&appState->student, &appState->catalogue), getEctsLimit(&appState->student));
}

/* Draws one line per time slot of a group, starting at row y: the course
   code and group name on the first line, only the time on the others.
   Returns the next free row. */
static int drawGroupLines(int y, int x, const char *code, const Group *group) {
    for (int i = 0; i < group->timeSlotCount; i++){
        char start[TIME_TEXT_LENGTH];
        char end[TIME_TEXT_LENGTH];
        formatTime(group->timeSlots[i].startTime, start);
        formatTime(group->timeSlots[i].endTime, end);

        if (i == 0){
            mvprintw(y, x, "%-8s %-10.10s %s %s-%s", code, group->name, dayToString(group->timeSlots[i].day), start, end);
        }
        else{
            mvprintw(y, x, "%-8s %-10.10s %s %s-%s", "", "", dayToString(group->timeSlots[i].day), start, end);
        }
        y++;
    }
    return y;
}

/* Draws the schedule generator: the list of courses and preferences on
   the left, and the selected generated timetable on the right. */
static void drawGenerator(const AppState *appState) {
    mvprintw(1, 2, "Choose courses and preferences, then press g.");

    attron(A_BOLD);
    mvprintw(3, 2, "COURSES");
    attroff(A_BOLD);

    for (int i = 0; i < appState->catalogue.courseCount; i++){
        int y = 4+i;
        if (i == appState->generatorRow){
            attron(A_REVERSE);
        }
        mvprintw(y, 2, "%s %-8s %-24.24s", appState->planned[i] ? "[x]" : "[ ]", appState->catalogue.courses[i].code, appState->catalogue.courses[i].name);
        attroff(A_REVERSE);
    }

    attron(A_BOLD);
    mvprintw(4+appState->catalogue.courseCount+1, 2, "PREFERENCES");
    attroff(A_BOLD);

    bool values[4] = { appState->preferences.avoidMorning, appState->preferences.minimizeGaps, appState->preferences.maximizeFreeDays, appState->preferences.keepFridayFree};

    for (int j = 0; j < 4; j++){
        int y = 4+appState->catalogue.courseCount+2+j;
        int row = appState->catalogue.courseCount+j;

        if (row == appState->generatorRow){
            attron(A_REVERSE);
        }
        mvprintw(y, 2, "%s %s", values[j] ? "[x]" : "[ ]", PREFERENCE_LABELS[j]);
        attroff(A_REVERSE);
    }

    mvprintw(LINES-2, 2, "[Up/Down] move  [Enter] toggle  [g] generate  [Left/Right] browse  [b] back");

    if (appState->schedules.scheduleCount == 0){
        return;
    }

    int x = 42;
    const Schedule *schedule = &appState->schedules.schedules[appState->shownSchedule];
    const Course *courses[MAX_PLAN_COURSES];

    for (int k = 0; k < appState->planCount; k++){
        courses[k] = &appState->catalogue.courses[appState->planCourses[k]];
    }

    ScheduleStats stats = computeStats(schedule, courses, appState->planCount, &appState->preferences);

    attron(A_BOLD);
    mvprintw(3, x, "RESULT: timetable %d of %d   score %d", appState->shownSchedule+1, appState->schedules.scheduleCount, schedule->score);
    attroff(A_BOLD);

    mvprintw(4, x, "Free days: %d   Gaps: %d min   Friday: %s", stats.freeDays, stats.gapMinutes, stats.hasFridayClass ? "yes" : "no");

    mvprintw(5, x, "Morning: %d   Late: %d", stats.morningClasses, stats.lateClasses);

    int y=7;
    for (int i = 0; i < appState->planCount; i++){
        int lecture = schedule->lectureGroups[i];
        y = drawGroupLines(y, x, courses[i]->code, &courses[i]->groups[lecture]);

        if (schedule->labGroups[i] != -1){
            y = drawGroupLines(y, x, courses[i]->code, &courses[i]->groups[schedule->labGroups[i]]);
        }
    }
}

/* Draws the academic history: student information, GPA, earned ECTS,
   and one row per past course with its grade; failed courses stand out. */
static void drawHistory(const AppState *appState) {
    mvprintw(1, 2, "%s - %s - %s", appState->student.name, appState->student.department, appState->student.semester);

    int earned = 0;
    for (int i = 0; i < appState->student.previousCoursesCount; i++){
        if (appState->student.previousCourses[i].grade >= PASSING_GRADE){
            earned += appState->student.previousCourses[i].ects;
        }
    }

    mvprintw(2, 2, "GPA: %.2f     Earned ECTS: %d     ECTS limit this semester: %d", calculateGpa(&appState->student), earned, getEctsLimit(&appState->student));

    attron(A_BOLD);
    mvprintw(4, 2, "%-8s %-32.32s %4s  %5s  %-6s  %s", "CODE", "NAME", "ECTS", "GRADE", "LETTER", "RESULT");
    attroff(A_BOLD);

    bool useColors = has_colors() && appState->settings.colorsEnabled;
    for (int j = 0; j < appState->student.previousCoursesCount; j++){
        const AcademicRecord *record = &appState->student.previousCourses[j];
        bool failed = record->grade < PASSING_GRADE;

        if (failed && useColors){
            attron(COLOR_PAIR(CONFLICT_COLOR));
        }

        mvprintw(5+j, 2, "%-8s %-32.32s %4d  %5.2f  %-6s  %s", record->courseCode, record->courseName, record->ects, record->grade, gradeToLetter(record->grade), failed ? "FAILED" : "passed");

        if (failed && useColors){
            attroff(COLOR_PAIR(CONFLICT_COLOR));
        }
    }

    mvprintw(LINES-2, 2, "[b] back");
}

/* Draws the settings screen: one row per setting with its current value. */
static void drawSettings(const AppState *appState) {
    const char *values[SETTINGS_COUNT] = {
        appState->settings.colorsEnabled ? "on" : "off",
        appState->settings.showAsciiArt ? "on" : "off",
        SORT_NAMES[appState->settings.defaultSort],
        appState->settings.confirmDrop ? "on" : "off",
        appState->settings.autoSave ? "on" : "off"
    };

    for (int i = 0; i < SETTINGS_COUNT; i++){
        if (i == appState->settingsRow){
            attron(A_REVERSE);
        }
        mvprintw(2+i, 2, "%-40s %s", SETTING_LABELS[i], values[i]);
        attroff(A_REVERSE);
    }

    mvprintw(LINES-2, 2, "[Up/Down] move  [Enter] change  [b] back");
}

/* Draws admin mode: either the list of courses or the groups of the
   chosen course, with the keys for changing them. */
static void drawAdmin(const AppState *appState) {
    mvprintw(1, 2, "ADMIN MODE: changes affect the catalogue for every student.");

    if (!appState->adminInGroups){
        attron(A_BOLD);
        mvprintw(3, 2, "%-8s %-34s %4s  %-10s %s", "CODE", "NAME", "ECTS", "TYPE", "GROUPS");
        attroff(A_BOLD);

        for (int i = 0; i < appState->catalogue.courseCount; i++){
            if (i == appState->adminRow){
                attron(A_REVERSE);
            }
            mvprintw(4+i, 2, "%-8s %-34s %4d  %-10s %d", appState->catalogue.courses[i].code, appState->catalogue.courses[i].name, appState->catalogue.courses[i].ects, COURSE_TYPE_NAMES[appState->catalogue.courses[i].type], appState->catalogue.courses[i].groupCount);
            attroff(A_REVERSE);
        }
        mvprintw(LINES-2, 2, "[Enter] groups  [n] new course  [x] delete course  [b] leave admin");
    }

    if (appState->adminInGroups){
        const Course *course = &appState->catalogue.courses[appState->adminRow];

        attron(A_BOLD);
        mvprintw(3, 2, "%s  %s", course->code, course->name);
        attroff(A_BOLD);

        attron(A_BOLD);
        mvprintw(5, 2, "%-12s  %-8s  %-8s  %s", "GROUP", "TYPE", "PLACES", "TIMES");
        attroff(A_BOLD);
        for (int i = 0; i < course->groupCount; i++){
            const Group *group = &course->groups[i];

            char places[12];
            if (isGroupFull(group)){
                snprintf(places, sizeof(places), "FULL");
            }
            else{
                snprintf(places, sizeof(places), "%d/%d", group->stuCount, group->quota);
            }

            if (i == appState->adminGroupRow){
                attron(A_REVERSE);
            }

            mvprintw(5+i, 2, "%-12s  %-8s  %-8s  ", group->name, group->type == GROUP_LECTURE ? "Lecture" : "Lab", places);

            for (int j = 0; j < group->timeSlotCount; j++){
                char start[TIME_TEXT_LENGTH];
                char end[TIME_TEXT_LENGTH];
                formatTime(group->timeSlots[j].startTime, start);
                formatTime(group->timeSlots[j].endTime, end);
                printw("%s %s-%s  ", dayToString(group->timeSlots[j].day), start, end);
            }

            attroff(A_REVERSE);
        }
        mvprintw(LINES-2, 2, "[n] new group  [e] change quota  [x] delete group  [b] back to courses");
    }
}

/* Draws the whole screen from the state: title, the current screen's
   content, and the message line at the bottom. */
static void textDraw(const AppState *appState) {
    erase();

    attron(A_BOLD);   
    mvprintw(0, 2, "University Course Planner - %s", SCREEN_TITLES[appState->currentScreen]);
    attroff(A_BOLD);

    if (appState->currentScreen == SCREEN_DASHBOARD){
        drawDashboard(appState);
    }
    else if (appState->currentScreen == SCREEN_CATALOGUE){
        drawCatalogue(appState);
    }
    else if (appState->currentScreen == SCREEN_COURSE_DETAILS){
        drawDetails(appState);
    }
    else if (appState->currentScreen == SCREEN_TIMETABLES){
        drawTimeTable(appState);
    }
    else if (appState->currentScreen == SCREEN_GENERATOR){
        drawGenerator(appState);
    }
    else if (appState->currentScreen == SCREEN_HISTORY){
        drawHistory(appState);
    }
    else if (appState->currentScreen == SCREEN_SETTINGS){
        drawSettings(appState);
    }
    else if (appState->currentScreen == SCREEN_ADMIN){
        drawAdmin(appState);
    }
    else{
        mvprintw(2, 4, "This screen is not ready yet. Press b to go back.");
    }
    mvprintw(LINES-1, 2, "%s", appState->message);
    refresh();
}

static bool textAskText(const char *question, char *out, int size) {
    move(LINES-1, 0);
    clrtoeol();

    mvprintw(LINES-1, 2, "%s", question);

    echo();
    curs_set(1);

    getnstr(out, size-1);

    noecho();
    curs_set(0);

    return out[0] != '\0';
}

static bool textConfirm(const char *question) {
    move(LINES-1, 0);
    clrtoeol();

    mvprintw(LINES-1, 2, "%s (y/n)", question);

    refresh();

    int key = getch();

    return key == 'y' || key == 'Y';
}

const View TEXT_VIEW = {
    .init = textInit,
    .shutdown = textShutdown,
    .draw = textDraw,
    .getAction = textGetAction,
    .askText = textAskText,
    .confirm = textConfirm
};