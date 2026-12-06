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
static void handleDashboard(AppState *appState, Action action) {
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
            appState->currentScreen = MENU_SCREENS[appState->menuRow];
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
        handleDashboard(appState, action);
    }
    else if (appState->currentScreen == SCREEN_CATALOGUE){
        handleCatalogue(appState, action, view);
    }
    else{
        if (action == ACTION_BACK){
            appState->currentScreen = SCREEN_DASHBOARD;
        }
    }
}

