/* app_state.h
   Everything the application knows at a given moment.
   The controller changes it; the view only reads it to draw.
   No ncurses here. */
#ifndef APP_STATE_H
#define APP_STATE_H

#include "course.h"
#include "student.h"
#include "settings.h"
#include "scheduler.h"

#define CATALOGUE_FILE "data/catalogue.txt"
#define STUDENT_FILE "data/student.txt"
#define SETTINGS_FILE "data/settings.txt"

#define MENU_ITEM_COUNT 7
#define SETTINGS_COUNT 5

#define ADMIN_PASSWORD "admin"

#define EXPORT_FILE "timetable.txt"

typedef enum { SCREEN_DASHBOARD, SCREEN_CATALOGUE, SCREEN_COURSE_DETAILS, SCREEN_TIMETABLES, SCREEN_GENERATOR, SCREEN_HISTORY, SCREEN_ADMIN, SCREEN_SETTINGS} Screens;

/* Whole application state. Kept outside the view so that switching
   views (text <-> GUI) does not lose any data. */
typedef struct {
    /* --- Data loaded from files --- */
    Catalogue catalogue;
    Student student;
    Settings settings;
    /* --- Navigation --- */
    Screens currentScreen;
    bool running;
    bool adminMode;
    int menuRow; /* highlighted item on the dashboard menu */
    int settingsRow;
    /* --- Catalogue screen --- */
    CourseFilter filter;
    SortField sortField;
    CourseList visibleCourses;
    int selectedRow;
    /* --- Course details screen --- */
    int detailCourse; /* Dersin index'i */
    int selectedGroup;
    int chosenLecture;
    int chosenLab;
    /* --- Schedule generator --- */
    Preferences preferences;
    ScheduleList schedules;
    int shownSchedule;
    bool planned[MAX_COURSES_IN_CATALOGUE]; /* Enter ile sürekli değişiyor. */
    int generatorRow;
    int planCourses[MAX_PLAN_COURSES]; /* Plana dahil olan derslerin (son ekran kaydı) katalog index'i */
    int planCount;
    /* --- Feedback --- */
    char message[100];
    /* --- Admin screen --- */
    int adminRow;
    bool adminInGroups; /* false = dersler seviyesi, true = gruplar seviyesi */
    int adminGroupRow;
} AppState;

#endif
