/* main.c
   Entry point: creates the application state, loads the data and
   runs the planner with the text (ncurses) view. */
#include <ncurses.h>
#include <stdio.h>
#include "controller.h"
#include "text_view.h"

static AppState appState;

int main(void)
{
    bool init = initApp(&appState);
    if (init == false){
        printf("Could not load the data files. Run the program from the project folder (make run).\n");
        return 1;
    }

    /* Run with the text view until the user quits */
    bool run = runApp(&appState, &TEXT_VIEW);
    if (run == false){
        printf("Could not start the text interface.\n");
        return 1;
    }

    return 0;
}