#ifndef SCHEDULER_H
#define SCHEDULER_H

#include "course.h"

#define MAX_PLAN_COURSES 8
#define MAX_SCHEDULES 20
#define PENALTY_MORNING 5
#define PENALTY_LATE 5
#define PENALTY_GAP_HOUR 2
#define PENALTY_BUSY_DAY 4
#define PENALTY_FRIDAY 20

/* One possible timetable: the chosen lecture and lab group for each planned course.
   Index i refers to the i-th course in the list given to the scheduler.
   A lab group of -1 means the course has no lab. */
typedef struct {
    int lectureGroups[MAX_PLAN_COURSES];
    int labGroups[MAX_PLAN_COURSES];
    int score;
} Schedule;

/* All conflict-free timetables found by the scheduler (at most MAX_SCHEDULES). */
typedef struct {
    Schedule schedules[MAX_SCHEDULES]; /* Found timetables. */
    int scheduleCount;
} ScheduleList;

/* The student's wishes for generated timetables. Times are minutes since midnight. */
typedef struct {
    bool avoidMorning;
    bool minimizeGaps;
    bool maximizeFreeDays;
    bool keepFridayFree;
    int earliestStart;
    int latestEnd;
} Preferences;

/* Numbers that describe one timetable. Shown on the "Generated Schedules" screen
   and used to calculate the preference score. */
typedef struct {
    int freeDays;
    int gapMinutes;
    int morningClasses;
    int lateClasses;
    bool hasFridayClass;
} ScheduleStats;

/* Finds conflict-free timetables for the given courses using backtracking.
   Full groups are skipped. Stops after MAX_SCHEDULES timetables.
   Returns the number of timetables found. */
int generateSchedules(const Course *courses[], int courseCount, ScheduleList *result);

/* Calculates free days, gaps between classes, morning classes and late classes
   for one timetable. Used for display and for the preference score. */
ScheduleStats computeStats(const Schedule *schedule, const Course *courses[], int courseCount, const Preferences *preference);

/* Calculates a 0-100 score for a timetable based on the student's preferences.
   Starts from 100 and subtracts a penalty for each unwanted property. */
int scoreSchedule(const ScheduleStats *scheduleStats, const Preferences *preferences);

/* Scores every timetable in the list using the preferences
   and sorts the list from the highest score to the lowest. */
void rankSchedules(const Course *courses[], int courseCount, ScheduleList *scheduleList, const Preferences *preferences);

#endif