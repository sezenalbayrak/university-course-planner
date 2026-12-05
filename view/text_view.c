/* text_view.c
   Draws the application with ncurses and turns key presses into actions.
   This is the only file that uses ncurses. */
#include <ncurses.h>
#include <string.h>
#include "text_view.h"

static const char *MENU_LABELS[MENU_ITEM_COUNT] = { "Course Catalogue", "Weekly Timetable", "Schedule Generator", "Academic History", "Admin Mode", "Settings", "Save and Quit" };

static const char *SCREEN_TITLES[8] = { "Dashboard", "Course Catalogue", "Course Details", "Weekly Timetable", "Schedule Generator", "Academic History", "Admin Mode", "Settings" };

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

/* Draws the whole screen from the state: title, the current screen's
   content, and the message line at the bottom. */
static void textDraw(const AppState *appState) {
    erase();

    attron(A_BOLD);   
    mvprintw(0, 2, "University Course Planner - %s", SCREEN_TITLES[appState->currentScreen]);
    attroff(A_BOLD);

    if (appState->currentScreen == SCREEN_DASHBOARD){
        for (int i = 0; i < MENU_ITEM_COUNT; i++){
            if (i == appState->menuRow){
                attron(A_REVERSE);
            }
            mvprintw(2+i, 4, "%s", MENU_LABELS[i]);
            attroff(A_REVERSE);
        }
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