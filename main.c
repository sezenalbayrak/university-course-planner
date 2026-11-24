#include <ncurses.h>

int main(void)
{
    initscr();              /* Start ncurses mode */
    cbreak();               /* Read keys immediately, without waiting for Enter */
    noecho();               /* Do not print pressed keys on the screen */
    keypad(stdscr, TRUE);   /* Enable arrow keys and function keys */
    curs_set(0);            /* Hide the cursor */

    mvprintw(2, 4, "University Course Planner");
    mvprintw(4, 4, "ncurses is working! Press any key to exit.");
    refresh();              /* Draw the changes on the real screen */

    getch();                /* Wait for a key press */
    endwin();               /* Leave ncurses mode and restore the terminal */
    return 0;
}