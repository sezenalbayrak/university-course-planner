/* view.h
   The contract between the controller and any view (text or GUI).
   The controller only talks to the view through what is declared here,
   so a new view can be added without changing the controller or the model. */
#ifndef VIEW_H
#define VIEW_H

#include "app_state.h"

/* Everything the user can ask the application to do.
   The view turns keys / clicks into one of these; the controller decides
   what it means on the current screen. */
typedef enum {
    ACTION_NONE,             /* unknown key or window resize: just redraw */
    ACTION_UP,               /* move the cursor up */
    ACTION_DOWN,             /* move the cursor down */
    ACTION_LEFT,             /* previous item (schedule, day) */
    ACTION_RIGHT,            /* next item (schedule, day) */
    ACTION_SELECT,           /* Enter: open or apply the selected item */
    ACTION_BACK,             /* return to the previous screen */
    ACTION_QUIT,             /* save and exit */
    ACTION_SEARCH,           /* type a search text (catalogue) */
    ACTION_FILTER,           /* cycle course type: all -> mandatory -> elective */
    ACTION_TOGGLE_AVAILABLE, /* show only courses with free places on/off */
    ACTION_SORT,             /* cycle sort order: code -> name -> ECTS */
    ACTION_REGISTER,         /* register for the selected group */
    ACTION_DROP,             /* drop the selected course */
    ACTION_GENERATE,         /* run the schedule generator */
    ACTION_ADD,              /* admin: add a course or group */
    ACTION_EDIT,             /* admin: edit the selected item */
    ACTION_DELETE,           /* admin: delete the selected item */
    ACTION_EXPORT,           /* export the timetable to a text file */
    ACTION_HELP              /* show the key list */
} Action;

typedef struct {
    /* Prepares the interface. Returns false if it cannot start. */
    bool (*init)(void);
    /* Closes the interface and restores the terminal. */
    void (*shutdown)(void);
    /* Draws the current screen. Only reads the state. */
    void (*draw)(const AppState *appState);
    /* Waits for the user and returns what they asked for. */
    Action (*getAction)(void);
    /* Shows a question and reads text into out (at most size-1 characters).
       Returns false if the user cancels. */
    bool (*askText)(const char *question, char *out, int size);
    /* Asks a yes/no question. Returns true for yes. */
    bool (*confirm)(const char *question);
} View;


#endif
