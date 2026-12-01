#include "scheduler.h"

static bool conflictsWithPlaced(const Course *courses[], const Schedule *partial, int placedCount, const Group *candidate) {
    for (int i = 0; i < placedCount; i++){
        int lectureNumber = partial->lectureGroups[i];
        const Group *lectureGroup = &courses[i]->groups[lectureNumber];

        if (groupsConflict(lectureGroup, candidate)){
            return true;
        }

        int labNumber = partial->labGroups[i];
        if (labNumber != -1){
            const Group *labGroup = &courses[i]->groups[labNumber];
            if (groupsConflict(labGroup, candidate) != 0){
                return true;
            }
        }
    }
    return false;
}

static void placeCourse(const Course *courses[], int courseCount, int index, Schedule *current, ScheduleList *result) {
    if (result->scheduleCount >= MAX_SCHEDULES){
        return;
    }

    if (index == courseCount){
        result->schedules[result->scheduleCount] = *current;
        result->scheduleCount++;
        return;
    }

    const Course *course = courses[index];

    bool hasLab = courseHasLab(course);

    for (int lec = 0; lec < course->groupCount; lec++){
        const Group *lectureGroup = &course->groups[lec];
        
        if (lectureGroup->type != GROUP_LECTURE){
            continue;
        }

        if (isGroupFull(lectureGroup)){
            continue;
        }

        if (conflictsWithPlaced(courses, current, index, lectureGroup)){
            continue;
        }

        if (hasLab == false){
            current->lectureGroups[index] = lec;
            current->labGroups[index] = -1;
            placeCourse(courses, courseCount, index + 1, current, result);
            continue;
        }

        for (int lab = 0; lab < course->groupCount; lab++){
            const Group *labGroup = &course->groups[lab];

            if (labGroup->type != GROUP_LAB){
                continue;
            }

            if (isGroupFull(labGroup)){
                continue;
            }

            if (groupsConflict(lectureGroup, labGroup)){
                continue;
            }

            if (conflictsWithPlaced(courses, current, index, labGroup)){
                continue;
            }

            current->lectureGroups[index] = lec;
            current->labGroups[index] = lab;
            placeCourse(courses, courseCount, index + 1, current, result);
        }
    }
}

/* Finds conflict-free timetables for the given courses using backtracking.
   Full groups are skipped. Stops after MAX_SCHEDULES timetables.
   Returns the number of timetables found. */
int generateSchedules(const Course *courses[], int courseCount, ScheduleList *result) {
    result->scheduleCount = 0;

    if (courseCount > MAX_PLAN_COURSES){
        return 0;
    }

    Schedule current = {0};
    placeCourse(courses, courseCount, 0, &current, result);
    return result->scheduleCount;
}