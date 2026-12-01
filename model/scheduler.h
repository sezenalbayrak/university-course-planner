#ifndef SCHEDULER_H
#define SCHEDULER_H

#include "course.h"

#define MAX_PLAN_COURSES 8
#define MAX_SCHEDULES 20

/* One possible timetable: the chosen lecture and lab group for each planned course.
   Index i refers to the i-th course in the list given to the scheduler.
   A lab group of -1 means the course has no lab. */
typedef struct {
    int lectureGroups[MAX_PLAN_COURSES];
    int labGroups[MAX_PLAN_COURSES];
} Schedule;

/* All conflict-free timetables found by the scheduler (at most MAX_SCHEDULES). */
typedef struct {
    Schedule schedules[MAX_SCHEDULES]; /* Found timetables. */
    int scheduleCount;
} ScheduleList;

/* Finds conflict-free timetables for the given courses using backtracking.
   Full groups are skipped. Stops after MAX_SCHEDULES timetables.
   Returns the number of timetables found. */
int generateSchedules(const Course *courses[], int courseCount, ScheduleList *result);

#endif