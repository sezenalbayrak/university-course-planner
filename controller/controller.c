/* controller.c
   Implements the main loop and turns user actions into model calls.
   Only uses the View interface: no ncurses in this file. */
#include <stdio.h>
#include <string.h>
  
#include "controller.h"
#include "storage.h"

/* Screen opened by each dashboard row (the last row, quit, has none). */
static const Screens MENU_SCREENS[] = { SCREEN_CATALOGUE, SCREEN_TIMETABLES, SCREEN_GENERATOR, SCREEN_HISTORY, SCREEN_ADMIN, SCREEN_SETTINGS };

/* Rebuilds the list of courses shown on the catalogue screen from the
   current filter and sort order, and keeps the cursor inside the list. */
static void renewCatalogueList(AppState *appState){
    appState->visibleCourses = filterCatalogue(&appState->catalogue, &appState->filter);
    sortCourseList(&appState->catalogue, &appState->visibleCourses, appState->sortField);

    if (appState->selectedRow >= appState->visibleCourses.courseCount){
        appState->selectedRow = appState->visibleCourses.courseCount-1;
    }

    if (appState->selectedRow < 0){
        appState->selectedRow = 0;
    }
}

/* Loads the catalogue, the student and the settings from the data files
   and puts the state into its starting position (dashboard, first row,
   no filter). Returns false if the catalogue or the student file
   cannot be loaded. */
bool initApp(AppState *appState) {
    AppState emptyState = {0};
    *appState = emptyState;

    loadSettings(&appState->settings, SETTINGS_FILE);
    bool isCatalogueLoaded = loadCatalogue(&appState->catalogue, CATALOGUE_FILE);
    bool isStudentLoaded = loadStudent(&appState->student, STUDENT_FILE);

    if (isCatalogueLoaded == false || isStudentLoaded == false){
        return false;
    }

    appState->currentScreen = SCREEN_DASHBOARD;
    appState->running = true;
    appState->adminMode = false;
    appState->menuRow = 0;

    appState->filter.courseType = -1;
    appState->sortField = appState->settings.defaultSort;
    appState->selectedRow = 0;
    
    renewCatalogueList(appState);

    appState->detailCourse = -1;

    appState->preferences.earliestStart = 9*60;
    appState->preferences.latestEnd = 17*60;

    strcpy(appState->message, "Welcome! Use the arrow keys and Enter.");

    return true;
}

/* Handles an action on the dashboard: move through the menu,
   open the selected screen, or quit on the last row. */
static void handleDashboard(AppState *appState, Action action, const View *view) {
    if (action == ACTION_UP){
        if (appState->menuRow > 0){
            appState->menuRow--;
        }
    }

    else if (action == ACTION_DOWN){
        if (appState->menuRow < MENU_ITEM_COUNT-1){
            appState->menuRow++;
        }
    }

    else if (action == ACTION_SELECT){
        if (appState->menuRow == MENU_ITEM_COUNT-1){
            appState->running = false;
        }
        else{
            Screens target  = MENU_SCREENS[appState->menuRow];
            if (target == SCREEN_ADMIN && !appState->adminMode){
                char password[20];
                view->askText("Admin password: ", password, sizeof(password));
                if (strcmp(password, ADMIN_PASSWORD) != 0){
                    snprintf(appState->message, sizeof(appState->message), "Wrong password.");
                    return;
                }
                appState->adminMode = true;
                appState->adminInGroups = false;
            }
            appState->currentScreen = target;
        }
    }
}

/* Saves the catalogue, the student and the settings to the data files.
   Returns false if any of the files cannot be written. */
bool saveAppData(const AppState *appState) {
    bool savedCatalogue = saveCatalogue(&appState->catalogue, CATALOGUE_FILE);
    bool savedStudent = saveStudent(&appState->student, STUDENT_FILE);
    bool savedSettings = saveSettings(&appState->settings, SETTINGS_FILE);

    if (savedCatalogue && savedStudent && savedSettings){
        return true;
    }
    return false;
}

/* Runs the application with the given view until the user quits:
   draw, get an action, handle it, repeat. Saves the data before
   returning. Returns false if the view cannot start. */
bool runApp(AppState *appState, const View *view) {
    if (!(view->init())){
        return false;
    }

    while (appState->running){
        view->draw(appState);
        Action action = view->getAction();
        handleAction(appState, action, view);
    }
    view->shutdown();
    saveAppData(appState);
    return true;
}

/* Handles an action on the catalogue screen: move the cursor, search,
   change the type filter, the "only available" switch or the sort order,
   and open the details of the selected course. */
static void handleCatalogue(AppState *appState, Action action, const View *view) {
    if (action == ACTION_UP){
        if (appState->selectedRow > 0){
            appState->selectedRow--;
        }
    }
    else if (action == ACTION_DOWN){
        if (appState->selectedRow < appState->visibleCourses.courseCount-1){
            appState->selectedRow++;
        }
    }
    else if (action == ACTION_SELECT){
        if (appState->visibleCourses.courseCount > 0){
            appState->detailCourse = appState->visibleCourses.courseNumbers[appState->selectedRow];
            appState->selectedGroup = 0;
            appState->chosenLab = -1;
            appState->chosenLecture = -1;
            appState->currentScreen = SCREEN_COURSE_DETAILS;
        }
    }
    else if (action == ACTION_SEARCH){
        view->askText("Search code or name (empty to clear): ", appState->filter.search, sizeof(appState->filter.search));
        appState->selectedRow = 0;
        renewCatalogueList(appState);
    }
    else if (action == ACTION_FILTER){
        if (appState->filter.courseType == -1){
            appState->filter.courseType = COURSE_MANDATORY;
        }
        else if (appState->filter.courseType == COURSE_MANDATORY){
            appState->filter.courseType = COURSE_ELECTIVE;
        }
        else{
            appState->filter.courseType = -1;
        }
        appState->selectedRow = 0;
        renewCatalogueList(appState);
    }
    else if (action == ACTION_TOGGLE_AVAILABLE){
        appState->filter.onlyAvailable = !appState->filter.onlyAvailable;
        appState->selectedRow = 0;
        renewCatalogueList(appState);
    }
    else if (action == ACTION_SORT){
        if (appState->sortField == SORT_BY_CODE){
            appState->sortField = SORT_BY_NAME;
        }
        else if (appState->sortField == SORT_BY_NAME){
            appState->sortField = SORT_BY_ECTS;
        }
        else{
            appState->sortField = SORT_BY_CODE;
        }
        renewCatalogueList(appState);
    }
    else if (action == ACTION_BACK){
        appState->currentScreen = SCREEN_DASHBOARD;
    }
}

static void doRegister(AppState *appState, const Course *course, int lectureNumber, int labNumber) {
    bool control = registerCourse(&appState->student, &appState->catalogue, course->code, lectureNumber, labNumber);

    if (control == true){
        snprintf(appState->message, sizeof(appState->message), "Registered %s (%s).", course->code, course->groups[lectureNumber].name);
        renewCatalogueList(appState);
        if (appState->settings.autoSave){
            saveAppData(appState);
        }
    }
    else{
        snprintf(appState->message, sizeof(appState->message), "Registration failed.");
    }
}

/* Handles an action on the course details screen: move between groups,
   choose a lecture or lab group, register, drop, or go back. */
static void handleDetails(AppState *appState, Action action, const View *view) {
    const Course *course = &appState->catalogue.courses[appState->detailCourse]; /* index'teki dersin adresi. */

    if (action == ACTION_UP){
        if (appState->selectedGroup > 0){
            appState->selectedGroup--;
        }
    }

    if (action == ACTION_DOWN){
        if (appState->selectedGroup < course->groupCount-1){
            appState->selectedGroup++;
        }
    }

    if (action == ACTION_SELECT){
        if (course->groups[appState->selectedGroup].type == GROUP_LECTURE){
            appState->chosenLecture = appState->selectedGroup;
        }
        else if (course->groups[appState->selectedGroup].type == GROUP_LAB){
            appState->chosenLab = appState->selectedGroup;
        }
    }
    else if (action == ACTION_BACK){
        appState->currentScreen = SCREEN_CATALOGUE;
    }
    else if (action == ACTION_REGISTER){
        if (isRegistered(&appState->student, course->code)){
            snprintf(appState->message, sizeof(appState->message), "You are already registered for %s.", course->code);
            return;
        }

        if (appState->chosenLecture == -1){
            snprintf(appState->message, sizeof(appState->message), "Choose a lecture group first: move with Up/Down and press Enter.");
            return;
        }

        if (courseHasLab(course) && appState->chosenLab == -1){
            snprintf(appState->message, sizeof(appState->message), "This course has a lab: choose a lab group too.");
            return;
        }

        RegistrationCheck report = checkRegistration(&appState->student, &appState->catalogue, course, appState->chosenLecture, appState->chosenLab);
        if (canRegister(&report)){
            doRegister(appState, course, appState->chosenLecture, appState->chosenLab);
            return;
        }
        else{
            if (!(report.prereqOk)){
                for (int i = 0; i < course->prereqCount; i++){
                    if (!(hasPassedCourse(&appState->student, course->prereq[i]))){
                        snprintf(appState->message, sizeof(appState->message), "Missing prerequisite: %s", course->prereq[i]);
                        return;
                    }
                }
            }
            else if (!(report.ectsOk)){
                snprintf(appState->message, sizeof(appState->message), "ECTS limit: %d + %d would exceed your limit of %d.", getRegisteredEcts(&appState->student, &appState->catalogue), course->ects, getEctsLimit(&appState->student));
                return;
            }
            /* Full group or time conflict: suggest another group of the same type */
            else if (!report.quotaOk || !report.noConflictOk){
                const Group *problemGroup = &course->groups[appState->chosenLecture];
                GroupType groupType = GROUP_LECTURE;
                int current = appState->chosenLecture;
                int other = appState->chosenLab;

                if (isGroupFull(problemGroup) || findConflictingCourse(&appState->student, &appState->catalogue, problemGroup) != NULL){
                    groupType = GROUP_LECTURE;
                    current = appState->chosenLecture;
                    other = appState->chosenLab;
                }
                else{
                    problemGroup = &course->groups[appState->chosenLab];
                    groupType = GROUP_LAB;
                    current = appState->chosenLab;
                    other = appState->chosenLecture;
                }

                char reason[80];
                const Course *conflict = findConflictingCourse(&appState->student, &appState->catalogue, problemGroup);
                if(conflict == NULL){ /* Çakışma yok, sorun kontenjan. */
                    snprintf(reason, sizeof(reason), "%s is full", problemGroup->name);
                }
                else{
                    snprintf(reason, sizeof(reason), "%s conflicts with %s", problemGroup->name, conflict->code);
                }

                int alt = findAlternativeGroup(&appState->student, &appState->catalogue, course, groupType, current, other);
                if (alt == -1){
                    snprintf(appState->message, sizeof(appState->message), "%s and no other group fits your timetable.", reason);
                    return;
                }

                char question[120];
                snprintf(question, sizeof(question), "%s. Register in %s instead?", reason, course->groups[alt].name);
                if (view->confirm(question)){
                    if (groupType == GROUP_LECTURE){
                        appState->chosenLecture = alt;
                    }
                    else{
                        appState->chosenLab = alt;
                    }
                    doRegister(appState, course, appState->chosenLecture, appState->chosenLab);
                }
                else{
                    snprintf(appState->message, sizeof(appState->message), "Registration cancelled.");
                }
            }
        }
    }
    else if (action == ACTION_DROP){
        if (!isRegistered(&appState->student, course->code)){
            snprintf(appState->message, sizeof(appState->message), "You are not registered for %s.", course->code);
            return;
        }
        if (appState->settings.confirmDrop){
            char question[60];
            snprintf(question, sizeof(question), "Drop %s?", course->code);
            if (!view->confirm(question)){
                snprintf(appState->message, sizeof(appState->message), "Drop cancelled.");
                return;
            }
        }

        bool isDropped = dropCourse(&appState->student, &appState->catalogue, course->code);

        if (isDropped){
            snprintf(appState->message, sizeof(appState->message), "Dropped %s.", course->code);
            appState->chosenLecture = -1;
            appState->chosenLab = -1;
            renewCatalogueList(appState);
            if (appState->settings.autoSave){
                saveAppData(appState);
            }
        }
        else{
            snprintf(appState->message, sizeof(appState->message), "Could not drop %s.", course->code);
        }
    }
}

/* Handles an action on the weekly timetable: go back to the dashboard. */
static void handleTimetable(AppState *appState, Action action) {
    if (action == ACTION_BACK){
        appState->currentScreen = SCREEN_DASHBOARD;
    }
    else if (action == ACTION_EXPORT){
        if (exportTimetable(&appState->student, &appState->catalogue, EXPORT_FILE)){
            snprintf(appState->message, sizeof(appState->message), "Timetable exported to %s.", EXPORT_FILE);
        }
        else{
            snprintf(appState->message, sizeof(appState->message), "Could not write %s.", EXPORT_FILE);
        }
    }
}

/* Handles an action on the schedule generator: move through the course
   and preference list, toggle a course or a preference, generate and
   rank timetables, and browse the results. */
static void handleGenerator(AppState *appState, Action action) {
    if (action == ACTION_SELECT){
        int row = appState->generatorRow;
        int courseCount = appState->catalogue.courseCount;

        if (row < courseCount){
            appState->planned[row] = !appState->planned[row];
        }
        else{
            int which = row-courseCount;

            switch(which) {
                case 0:
                    appState->preferences.avoidMorning = !appState->preferences.avoidMorning;
                    break;
                case 1:
                    appState->preferences.minimizeGaps = !appState->preferences.minimizeGaps;
                    break;
                case 2:
                    appState->preferences.maximizeFreeDays = !appState->preferences.maximizeFreeDays;
                    break;
                case 3:
                    appState->preferences.keepFridayFree = !appState->preferences.keepFridayFree;
                    break;
            }
        }
    }
    
    if (action == ACTION_GENERATE){
        appState->planCount = 0;

        for (int i = 0; i < appState->catalogue.courseCount; i++){
            if (appState->planned[i]){
                if (appState->planCount == MAX_PLAN_COURSES){
                    snprintf(appState->message, sizeof(appState->message), "At most %d courses can be planned.", MAX_PLAN_COURSES);
                    return;
                }
                appState->planCourses[appState->planCount] = i;
                appState->planCount++;
            }
        }

        if (appState->planCount == 0){
            snprintf(appState->message, sizeof(appState->message), "Choose at least one course with Enter.");
            return;
        }

        const Course *courses[MAX_PLAN_COURSES];
        for (int j = 0; j < appState->planCount; j++){
            courses[j] = &appState->catalogue.courses[appState->planCourses[j]];
        }

        generateSchedules(courses, appState->planCount, &appState->schedules);
        rankSchedules(courses, appState->planCount, &appState->schedules, &appState->preferences);
        appState->shownSchedule =  0;
        
        if (appState->schedules.scheduleCount == 0){
            snprintf(appState->message, sizeof(appState->message), "No conflict-free timetable for these courses.");
        }
        else{
            snprintf(appState->message, sizeof(appState->message), "Found %d timetables. Best score: %d", appState->schedules.scheduleCount, appState->schedules.schedules[0].score);
        }
    }

    if (action == ACTION_UP){
        if (appState->generatorRow > 0){
            appState->generatorRow--;
        }
    }

    if (action == ACTION_DOWN){
        if (appState->generatorRow < appState->catalogue.courseCount+4-1){
            appState->generatorRow++;
        }
    }

    if (action == ACTION_LEFT){
        if (appState->shownSchedule > 0){
            appState->shownSchedule--;
        }
    }

    if (action == ACTION_RIGHT){
        if (appState->shownSchedule < appState->schedules.scheduleCount-1){
            appState->shownSchedule++;
        }
    }

    if (action == ACTION_BACK){
        appState->currentScreen = SCREEN_DASHBOARD;
    }
}

/* Handles an action on the academic history screen: go back. */
static void handleHistory(AppState *appState, Action action) {
    if (action == ACTION_BACK){
        appState->currentScreen = SCREEN_DASHBOARD;
    }
}

/* Handles an action on the settings screen: move between settings,
   change the highlighted one and save the settings file at once. */
static void handleSettings(AppState *appState, Action action) {
    if (action == ACTION_SELECT){
        switch(appState->settingsRow){
            case 0:
                appState->settings.colorsEnabled = !appState->settings.colorsEnabled;
                break;
            case 1:
                appState->settings.showAsciiArt = !appState->settings.showAsciiArt;
                break;
            case 2:
                if (appState->settings.defaultSort == SORT_BY_CODE){
                    appState->settings.defaultSort = SORT_BY_NAME;
                }
                else if (appState->settings.defaultSort == SORT_BY_NAME){
                    appState->settings.defaultSort = SORT_BY_ECTS;
                }
                else{
                    appState->settings.defaultSort = SORT_BY_CODE;
                }
                appState->sortField = appState->settings.defaultSort;
                renewCatalogueList(appState);
                break;
            case 3:
                appState->settings.confirmDrop = !appState->settings.confirmDrop;
                break;
            case 4:
                appState->settings.autoSave = !appState->settings.autoSave;
                break;
        }

        if (saveSettings(&appState->settings, SETTINGS_FILE)){
            snprintf(appState->message, sizeof(appState->message), "Settings saved.");
        }
        else{
            snprintf(appState->message, sizeof(appState->message), "Could not write %s.", SETTINGS_FILE);
        }
    }

    if (action == ACTION_UP){
        if (appState->settingsRow > 0){
            appState->settingsRow--;
        }
    }

    if (action == ACTION_DOWN){
        if (appState->settingsRow < SETTINGS_COUNT-1){
            appState->settingsRow++;
        }
    }

    if (action == ACTION_BACK){
        appState->currentScreen = SCREEN_DASHBOARD;
    }
}

/* Asks a question and reads a whole number into out.
   Returns false if the user cancels or types something that is not a number. */
static bool askNumber(const View *view, const char *question, int *out) {
    char text[12];

    if (!view->askText(question, text, sizeof(text))){
        return false;
    }

    return sscanf(text, "%d", out) == 1;
}

/* Called after admin changes the catalogue: refreshes the catalogue list,
   forgets generator results (course numbers may have shifted) and saves
   if auto-save is on. */
static void catalogueChanged(AppState *appState) {
    renewCatalogueList(appState);

    for (int i = 0; i < appState->catalogue.courseCount; i++){
        appState->planned[i] = false;
    }
    appState->schedules.scheduleCount = 0;
    appState->planCount = 0;

    if (appState->settings.autoSave){
        saveAppData(appState);
    }
}

/* Handles an action in admin mode. On the course level: move, open a
   course's groups, add or delete a course. On the group level: move, add a
   group, change a quota, delete a group. */
static void handleAdmin(AppState *appState, Action action, const View *view) {
    if (appState->adminInGroups == false){ /* Dersler seviyesi */
        if (action == ACTION_UP){
            if (appState->adminRow > 0){
                appState->adminRow--;
            }
        }

        if (action == ACTION_DOWN){
            if (appState->adminRow < appState->catalogue.courseCount-1){
                appState->adminRow++;
            }
        }

        if (action == ACTION_SELECT){
            if (appState->catalogue.courseCount > 0){
                appState->adminInGroups = true;
                appState->adminGroupRow = 0;
            }
        }

        if (action == ACTION_ADD){
            Course newCourse = {0};

            /* Code: must not be empty or already used. */
            if (!view->askText("Course code: ", newCourse.code, sizeof(newCourse.code))){
                snprintf(appState->message, sizeof(appState->message), "Cancelled.");
                return;
            }

            if (findCourseByCode(&appState->catalogue, newCourse.code) != NULL){
                snprintf(appState->message, sizeof(appState->message), "Course %s already exists.", newCourse.code);
                return;
            }

            /* Name: */
            if (!view->askText("Course name: ", newCourse.name, sizeof(newCourse.name))){
                snprintf(appState->message, sizeof(appState->message), "Cancelled.");
                return;
            }

            /* ECTS: a number from 1 to 30 */
            int ects;
            if (!askNumber(view, "ECTS (1-30): ", &ects) || ects < 1 || ects > 30){
                snprintf(appState->message, sizeof(appState->message), "ECTS must be a number from 1 to 30.");
                return;
            }

            /* Type: m or e */
            char type[4];
            view->askText("Type (m = mandatory, e = elective): ", type, sizeof(type));

            if (type[0] == 'm'){
                newCourse.type = COURSE_MANDATORY;
            }
            else if (type[0] == 'e'){
                newCourse.type = COURSE_ELECTIVE;
            }
            else{
                snprintf(appState->message, sizeof(appState->message), "Type must be m or e.");
                return;
            }

            /* Teacher: may be left empty */
            view->askText("Teacher (empty if unknown): ", newCourse.teacher, sizeof(newCourse.teacher));

            /* Add it and put the cursor on it*/
            if (addCourse(&appState->catalogue, &newCourse)){
                appState->adminRow = appState->catalogue.courseCount-1;
                catalogueChanged(appState);
                snprintf(appState->message, sizeof(appState->message), "Added %s. Press Enter to add its groups.", newCourse.code);
            }
            else{
                snprintf(appState->message, sizeof(appState->message), "Could not add the course (catalogue is full).");
            }
        }

        if (action == ACTION_DELETE){
            if (appState->catalogue.courseCount == 0){
                return;
            }

            const Course *course = &appState->catalogue.courses[appState->adminRow];

            /* Keep a copy of the code: after removing, the pointer shows the next code */
            char code[CODE_LENGTH];
            strcpy(code, course->code);

            bool registered = isRegistered(&appState->student, code);

            /* Ask first, and warn id the student will lose the course */
            char question[100];
            if (registered){
                snprintf(question, sizeof(question), "Delete %s? The student is registered and will be dropped.", code);
            }
            else{
                snprintf(question, sizeof(question), "Delete %s and all its groups?", code);
            }

            if (!view->confirm(question)){
                snprintf(appState->message, sizeof(appState->message), "Cancelled.");
                return;
            }

            /* Drop the student's registration first, then remove the course */
            if (registered){
                dropCourse(&appState->student, &appState->catalogue, code);
            }
            removeCourse(&appState->catalogue, code);

            /* Keep the cursor inside the list */
            if (appState->adminRow >= appState->catalogue.courseCount && appState->adminRow > 0){
                appState->adminRow--;
            }

            catalogueChanged(appState);
            snprintf(appState->message, sizeof(appState->message), "Deleted %s.", code);
        }

        if (action == ACTION_BACK){
            appState->adminMode = false;
            appState->currentScreen = SCREEN_DASHBOARD;
        }
    }
    else{
        Course *course = &appState->catalogue.courses[appState->adminRow];

        if (action == ACTION_UP){
            if (appState->adminGroupRow > 0){
                appState->adminGroupRow--;
            }
        }

        if (action == ACTION_DOWN){
            if (appState->adminGroupRow < course->groupCount-1){
                appState->adminGroupRow++;
            }
        }

        if (action == ACTION_BACK){
            appState->adminInGroups = false;
        }

        if (action == ACTION_ADD){
            Group newGroup = {0};

            /* Name: */
            if (!view->askText("Group name: (e.g. L3): ", newGroup.name, sizeof(newGroup.name))){
                snprintf(appState->message, sizeof(appState->message), "Cancelled.");
                return;
            }

            /* Type: l or b */
            char type[4];
            view->askText("Type (l = lecture, b = lab): ", type, sizeof(type));
            if (type[0] == 'l'){
                newGroup.type = GROUP_LECTURE;
            }
            else if (type[0] == 'b'){
                newGroup.type = GROUP_LAB;
            }
            else{
                snprintf(appState->message, sizeof(appState->message), "Type must be l or b.");
                return;
            }

            /* Quota: */
            int quota;
            if (!askNumber(view, "Quota: ", &quota) || quota < 1){
                snprintf(appState->message, sizeof(appState->message), "Quota must be a positive number.");
                return;
            }
            newGroup.quota = quota;

            /* Day: */
            char dayText[8];
            view->askText("Day (MON-FRI): ", dayText, sizeof(dayText));
            int day = dayFromString(dayText);
            if (day == -1){
                snprintf(appState->message, sizeof(appState->message), "Day must be MON, TUE, WED, THU or FRI.");
                return;
            }

            /* Start and end time */
            char timeText[8];
            view->askText("Start time (HH:MM): ", timeText, sizeof(timeText));
            int start = parseTime(timeText);
            view->askText("End time (HH:MM): ", timeText, sizeof(timeText));
            int end = parseTime(timeText);
            if (start == -1 || end == -1 || end <= start){
                snprintf(appState->message, sizeof(appState->message), "Times must be HH:MM and end after start.");
                return;
            }

            /* Put the one time slot into the group */
            newGroup.timeSlots[0].day = day;
            newGroup.timeSlots[0].startTime = start;
            newGroup.timeSlots[0].endTime = end;
            newGroup.timeSlotCount = 1;

            /* Add it */
            if (addGroup(course, &newGroup)){
                appState->adminGroupRow = course->groupCount-1;
                catalogueChanged(appState);
                snprintf(appState->message, sizeof(appState->message), "Added group %s to %s.", newGroup.name, course->code);
            }
            else{
                snprintf(appState->message, sizeof(appState->message), "Could not add the group (at most %d grups).", MAX_GROUPS);
            }
        }

        if (action == ACTION_EDIT){
            if (course->groupCount == 0){
                return;
            }

            Group *group = &course->groups[appState->adminGroupRow];

            char question[60];
            snprintf(question, sizeof(question), "New quota for %s (now %d, %d registered): ", group->name, group->quota, group->stuCount);
            int quota;
            if (!askNumber(view, question, &quota) || quota < 1){
                snprintf(appState->message, sizeof(appState->message), "Quota must be a positive number.");
                return;
            }

            setGroupQuota(course, appState->adminGroupRow, quota);
            catalogueChanged(appState);
            snprintf(appState->message, sizeof(appState->message), "Quota of %s is now %d.", group->name, quota);
        }

        if (action == ACTION_DELETE){
            if (course->groupCount == 0){
                return;
            }

            char groupName[40];
            strcpy(groupName, course->groups[appState->adminGroupRow].name);

            bool registered = isRegistered(&appState->student, course->code);

            char question[100];
            if (registered){
                snprintf(question, sizeof(question), "Delete %s of %s? The student is registered for %s and will be dropped.", groupName, course->code, course->code);
            }
            else{
                snprintf(question, sizeof(question), "Delete %s of %s?", groupName, course->code);
            }

            if (!view->confirm(question)){
                snprintf(appState->message, sizeof(appState->message), "Cancelled.");
                return;
            }

            if (registered){
                dropCourse(&appState->student, &appState->catalogue, course->code);
            }
            removeGroup(course, appState->adminGroupRow);

            if (appState->adminGroupRow >= course->groupCount && appState->adminGroupRow > 0){
                appState->adminGroupRow--;
            }

            catalogueChanged(appState);
            snprintf(appState->message, sizeof(appState->message), "Deleted %s.", groupName);
        }
    }
}

/* Changes the state according to one user action on the current screen.
   May ask the view for text or a yes/no answer (search, confirm drop). */
void handleAction(AppState *appState, const Action action, const View *view) {
    if (action != ACTION_NONE){
        appState->message[0] = '\0';
    }

    if (action == ACTION_QUIT){
        appState->running = false;
        return;
    }

    if (appState->currentScreen == SCREEN_DASHBOARD){
        handleDashboard(appState, action, view);
    }
    else if (appState->currentScreen == SCREEN_CATALOGUE){
        handleCatalogue(appState, action, view);
    }
    else if (appState->currentScreen == SCREEN_COURSE_DETAILS){
        handleDetails(appState, action, view);
    }
    else if (appState->currentScreen == SCREEN_TIMETABLES){
        handleTimetable(appState, action);
    }
    else if (appState->currentScreen == SCREEN_GENERATOR){
        handleGenerator(appState, action);
    }
    else if (appState->currentScreen == SCREEN_HISTORY){
        handleHistory(appState, action);
    }
    else if (appState->currentScreen == SCREEN_SETTINGS){
        handleSettings(appState, action);
    }
    else if (appState->currentScreen == SCREEN_ADMIN){
        handleAdmin(appState, action, view);
    }
}